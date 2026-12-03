#!/usr/bin/env python
"""PS2 -> readable C translation agent.  Run with the venv python:

  .venv\\Scripts\\python agent.py init                 # index functions, create memory
  .venv\\Scripts\\python agent.py status               # show memory (last/next step, counts)
  .venv\\Scripts\\python agent.py next                 # pick next function, write its dossier + prompt
  .venv\\Scripts\\python agent.py check [ADDR] [FILE]  # compile+link+compare candidate, update memory
  .venv\\Scripts\\python agent.py validate [--behavior] [--workers N] [--max N]  # validate pending candidates
  .venv\\Scripts\\python agent.py loop [--backend manual|gemini|opencode|agy] [--workers N] [--max N]
  .venv\\Scripts\\python agent.py note "lesson..."     # add a global lesson to memory
"""
import argparse
import concurrent.futures
import os
import re
import shutil
import sys
import threading
import time
from pathlib import Path

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, load_config
from ps2tr import behavior as behavior_mod
from ps2tr import binary, compare, compiler, llm, names
from ps2tr.memory import Memory

CFG = load_config()
WORK, SRC = CFG["paths"]["work"], CFG["paths"]["src"]
PROMPT_HEADER = (ROOT / "tools" / "prompts" / "translate.md").read_text("utf-8") if (ROOT / "tools" / "prompts" / "translate.md").exists() else ""
_PRINT_LOCK = threading.Lock()


# ---------------------------------------------------------------- helpers
def fdir(key):
    d = WORK / key
    d.mkdir(parents=True, exist_ok=True)
    return d


def signature_of(src: str, key: str) -> str:
    m = re.search(rf"^[A-Za-z_][\w \t\*]*\bfunc_{key}\s*\([^)]*\)", src, re.M)
    return m.group(0).strip() if m else ""


def ghidra_c(key):
    p = WORK / "ghidra" / f"{key}.c"
    return p.read_text("utf-8", "replace") if p.exists() else ""


def fmt_asm(fn):
    return "\n".join(f"{i.addr:08X}:  {i.word:08x}  {i.text()}" for i in binary.original_insns(fn))


def _unresolved_count(mem: Memory, fn: binary.Func) -> int:
    return sum(1 for c in set(binary.callees(fn))
               if mem.s["functions"].get(f"{c:08X}", {}).get("status") != "accepted")


def _pending_functions(mem: Memory) -> list[binary.Func]:
    funcs = binary.functions()
    pending = [fn for fn in funcs.values()
               if fn.size >= 8 and mem.s["functions"].get(fn.key, {}).get("status", "todo") not in ("accepted", "stuck")]
    for fn in pending:
        binary.callees(fn)  # warm disassembly cache once
    pending.sort(key=lambda fn: (_unresolved_count(mem, fn), fn.size, fn.start))
    return pending


def _has_fresh_candidate(key: str) -> bool:
    d = WORK / key
    cand = names.source_path(key)
    if not cand.exists():
        return False
    lc = d / "last_check.txt"
    return not lc.exists() or cand.stat().st_mtime > lc.stat().st_mtime


def pick_next(mem):
    funcs = binary.functions()
    best = None
    for addr, fn in funcs.items():
        st = mem.s["functions"].get(fn.key, {}).get("status", "todo")
        if st in ("accepted", "stuck") or fn.size < 8:
            continue
        k = (_unresolved_count(mem, fn), fn.size)
        if best is None or k < best[0]:
            best = (k, fn)
    return best[1] if best else None


def build_prompt(mem, fn) -> str:
    key, st = fn.key, mem.fn(fn.key)
    d = fdir(key)
    parts = [PROMPT_HEADER, f"\n# TARGET: func_{key}  (original name: {fn.name}, {fn.size // 4} instructions, address 0x{fn.start:08X})\n"]
    callees = sorted(set(binary.callees(fn)))
    sigs = [f"extern {mem.s['functions'].get(f'{c:08X}', {}).get('signature')};" for c in callees
            if mem.s["functions"].get(f"{c:08X}", {}).get("signature")]
    unk = [f"func_{c:08X}" for c in callees if not mem.s["functions"].get(f"{c:08X}", {}).get("signature")]
    if sigs:
        parts.append("## Known callee prototypes (already translated)\n```c\n" + "\n".join(sigs) + "\n```\n")
    if unk:
        parts.append("## Unknown callees (declare your own `extern` prototype, name `func_XXXXXXXX`): " + ", ".join(unk) + "\n")
    if mem.s["structs"]:
        parts.append("## Shared structs\n```c\n" + "\n\n".join(mem.s["structs"].values()) + "\n```\n")
    if mem.s["learned"]:
        parts.append("## Lessons learned so far\n" + "\n".join(f"- {x}" for x in mem.s["learned"]) + "\n")
    parts.append("## Original disassembly (R5900)\n```\n" + fmt_asm(fn) + "\n```\n")
    g = ghidra_c(key)
    if g:
        parts.append("## Ghidra decompiler output (noisy hint; rewrite it readable)\n```c\n" + g + "\n```\n")
    best = d / "best.c"
    if best.exists():
        parts.append(f"## Previous best attempt (score {st['best_score']:.3f}) \n```c\n{best.read_text('utf-8')}\n```\n")
        if (d / "last_diff.txt").exists():
            parts.append("## Diff vs original (best attempt)\n```diff\n" + (d / "last_diff.txt").read_text("utf-8")[:6000] + "\n```\n")
    elif (d / "last_diff.txt").exists():
        parts.append("## Previous compile error\n```\n" + (d / "last_diff.txt").read_text("utf-8")[:3000] + "\n```\n")
    if (d / "last_behavior.txt").exists():
        parts.append("## " + (d / "last_behavior.txt").read_text("utf-8") + "\n")
    if st["notes"]:
        parts.append("## Notes\n" + "\n".join(f"- {n}" for n in st["notes"][-8:]) + "\n")
    parts.append(f"\nWrite the complete C file to `work/{key}/candidate.c`. Define `func_{key}` FIRST in the file.\n")
    text = "\n".join(parts)
    (d / "prompt.md").write_text(text, "utf-8")
    return text


def _compile_and_score(fn: binary.Func, cand: Path) -> tuple[list[str], tuple | None]:
    """Compile candidate across configured opt levels and compare against original."""
    d, name = fdir(fn.key), f"func_{fn.key}"
    orig = binary.original_insns(fn)
    best = None
    logs = []
    for opt in CFG["compiler"]["opt_levels"]:
        r = compiler.build(cand, name, fn.start, opt, d / "build")
        if not r.ok:
            logs.append(f"[{opt}] BUILD FAILED\n{r.log[:1500]}")
            continue
        sc = compare.compare(orig, r.code, r.symbol_addr)
        logs.append(f"[{opt}] total={sc.total:.3f} exact={sc.exact:.3f} regless={sc.regless:.3f} "
                    f"mnem={sc.mnemonic:.3f} insns {sc.n_cand}/{sc.n_orig}{' IDENTICAL' if sc.identical else ''}")
        if best is None or sc.total > best[0].total:
            best = (sc, opt)
    return logs, best


def _finalize_check(mem: Memory, fn: binary.Func, cand: Path, logs: list[str], best, behavior: bool = False) -> dict:
    """Update memory/best/diff and optionally run live PCSX2 behavior check."""
    key, st, d = fn.key, mem.fn(fn.key), fdir(fn.key)
    st["name"] = fn.name
    st["attempts"] += 1
    if best is None:
        (d / "last_check.txt").write_text("\n".join(logs), "utf-8")
        (d / "last_diff.txt").write_text("\n".join(logs), "utf-8")
        st["notes"].append(f"attempt {st['attempts']}: did not compile")
        return {"ok": False, "score": 0.0, "log": logs}
    sc, opt = best
    if sc.total > st["best_score"] or not (d / "best.c").exists():
        st["best_score"] = round(sc.total, 4)
        st["best_opt"] = opt
        shutil.copy(cand, d / "best.c")
        (d / "last_diff.txt").write_text(f"best opt: {opt}\n{sc.diff}", "utf-8")
    pcfg = CFG.get("pcsx2", {})
    beh = None
    if behavior and not sc.identical:
        if st.get("skip_behavior") or st.get("behavior") == "crashed":
            logs.append("[behavior] skipped (previously crashed PCSX2)")
        else:
            beh = behavior_mod.test_function(fn, cand, opt, d / "build", slot=st["attempts"])
            if beh.status == "crashed":
                st["skip_behavior"] = True
                st["behavior"] = "crashed"
                logs.append(f"[behavior] skipped (crashed): {beh.detail}")
                st["notes"].append(beh.detail[:160])
            else:
                st["behavior"] = beh.status
                logs.append(f"[behavior] {beh.status} {beh.n_ok}/{beh.n_total} {beh.detail}")
                if beh.mismatches:
                    (d / "last_behavior.txt").write_text(
                        "BEHAVIOUR MISMATCHES (real PCSX2 execution, original vs candidate, latest attempt):\n"
                        + "\n".join(beh.mismatches[:8]), "utf-8")
                    st["notes"].append("behaviour mismatch: " + beh.mismatches[0][:160])
    (d / "last_check.txt").write_text("\n".join(logs), "utf-8")
    accepted = sc.identical or sc.total >= CFG["compare"]["accept_score"]
    if beh is not None and beh.status != "crashed":
        if beh.status == "pass" and (d / "last_behavior.txt").exists():
            (d / "last_behavior.txt").unlink()
        if beh.status == "fail":
            accepted = False
        elif beh.status == "pass" and sc.total >= pcfg.get("behavior_min_score", 0.5):
            accepted = True
    st["notes"].append(f"attempt {st['attempts']}: score {sc.total:.3f} ({opt})")
    if accepted:
        shutil.copy(cand, SRC / f"{key}.c")
        st["status"] = "accepted"
        st["signature"] = signature_of(cand.read_text("utf-8"), key)
    return {"ok": accepted, "score": sc.total, "log": logs}


def check(mem, fn, cand: Path, behavior: bool = False) -> dict:
    logs, best = _compile_and_score(fn, cand)
    return _finalize_check(mem, fn, cand, logs, best, behavior=behavior)


def _apply_check_outcome(mem: Memory, key: str, res: dict) -> str:
    st = mem.fn(key)
    if res["ok"]:
        mem.step(f"func_{key} ACCEPTED (score {res['score']:.3f})", "run `agent.py next`")
        return "accepted"
    if st["attempts"] >= CFG["compare"]["max_attempts_per_function"]:
        st["status"] = "stuck"
        mem.step(f"func_{key} STUCK after {st['attempts']} attempts (best {st['best_score']})", "run `agent.py next`")
        return "stuck"
    st["status"] = "in_progress"
    mem.step(f"func_{key} attempt {st['attempts']} scored {res['score']:.3f}",
             f"improve work/{key}/candidate.c using work/{key}/last_diff.txt, then `agent.py check {key}`")
    return "retry"


def _shutdown_abort(ex: concurrent.futures.ThreadPoolExecutor, futures: list, mem: Memory, msg: str, code: int):
    for f in futures:
        f.cancel()
    ex.shutdown(wait=False, cancel_futures=True)
    mem.step(msg, "re-run loop to resume")
    sys.stdout.flush()
    sys.stderr.flush()
    os._exit(code)


# ---------------------------------------------------------------- parallel batch translate & validate
def _translate_worker(fn: binary.Func, prompt_text: str, cand: Path, backend: str, model: str | None,
                      timeout: int, max_retries: int, start_delay: float) -> tuple:
    if start_delay > 0:
        time.sleep(start_delay)
    t0 = time.time()
    retry_msgs = []

    def on_retry(attempt: int, total: int, wait: float, err: Exception):
        msg = f"LLM backend {backend} error for func_{fn.key} (retry {attempt}/{total} in {wait:.1f}s): {str(err)[:240]}"
        retry_msgs.append(msg)
        with _PRINT_LOCK:
            print(msg, flush=True)

    try:
        code = llm.generate_with_retry(backend, prompt_text, model, timeout, max_retries, on_retry=on_retry)
        cand.write_text(code, "utf-8")
        return fn, time.time() - t0, retry_msgs, None
    except Exception as e:
        return fn, time.time() - t0, retry_msgs, e


def _batch_translate(mem: Memory, backend: str, model: str | None, workers: int, limit: int = 0) -> int:
    """Translate all pending functions without validation in parallel, writing candidate.c files."""
    pending = _pending_functions(mem)
    fresh_count = sum(1 for fn in pending if _has_fresh_candidate(fn.key))
    targets = [fn for fn in pending if not _has_fresh_candidate(fn.key)]
    if limit > 0:
        targets = targets[:max(0, limit - fresh_count)]
    if not targets:
        return 0

    mem.s["current"] = None
    mem.save()
    print(f"[translate] starting {len(targets)} functions with {workers} workers "
          f"(backend={backend}, model={model or 'default'}, skipped {fresh_count} already awaiting check)", flush=True)

    timeout = int(CFG.get("llm", {}).get("timeout", 600))
    max_retries = int(CFG.get("llm", {}).get("retries", 5))
    tasks = [(fn, build_prompt(mem, fn), fdir(fn.key) / "candidate.c") for fn in targets]

    ok_count = err_count = consecutive_errors = 0
    t0 = time.time()
    ex = concurrent.futures.ThreadPoolExecutor(max_workers=workers)
    futs = []
    try:
        for idx, (fn, prompt_text, cand) in enumerate(tasks):
            delay = (idx * 0.15) if idx < workers else 0.0
            futs.append(ex.submit(_translate_worker, fn, prompt_text, cand, backend, model, timeout, max_retries, delay))
        for fut in concurrent.futures.as_completed(futs):
            fn, dt, retry_msgs, err = fut.result()
            for m in retry_msgs:
                mem.log(m)
            if err is not None:
                err_count += 1
                consecutive_errors += 1
                msg = f"LLM backend {backend} failed for func_{fn.key}: {str(err)[:240]}"
                with _PRINT_LOCK:
                    print(f"[translate {ok_count + err_count}/{len(tasks)} | err={err_count}] {msg}", flush=True)
                mem.log(msg)
                if consecutive_errors >= max(8, min(workers, 15)):
                    print("LLM_ERROR", err, flush=True)
                    _shutdown_abort(ex, futs, mem, msg, 11)
            else:
                ok_count += 1
                consecutive_errors = 0
                with _PRINT_LOCK:
                    print(f"[translate {ok_count + err_count}/{len(tasks)} | ok={ok_count} err={err_count} | {dt:.1f}s] "
                          f"func_{fn.key} -> work/{fn.key}/candidate.c", flush=True)
        ex.shutdown(wait=True)
    except KeyboardInterrupt:
        print("\nInterrupted during translation; candidate.c files already written are preserved.", flush=True)
        _shutdown_abort(ex, futs, mem, f"parallel translate interrupted ({ok_count} written, {err_count} errors)", 130)

    print(f"[translate] complete in {time.time() - t0:.1f}s: {ok_count} translated, {err_count} LLM errors", flush=True)
    return ok_count


def _compile_worker(fn: binary.Func, cand: Path) -> tuple:
    try:
        logs, best = _compile_and_score(fn, cand)
        return fn, cand, logs, best
    except Exception as e:
        return fn, cand, [f"[compile] ERROR: {e}"], None


def _batch_validate(mem: Memory, use_behavior: bool, workers: int, limit: int = 0) -> int:
    """Validate all pending functions that have a fresh candidate.c (parallel compile + serialized PCSX2)."""
    pending = _pending_functions(mem)
    targets = [fn for fn in pending if _has_fresh_candidate(fn.key)]
    if limit > 0:
        targets = targets[:limit]
    if not targets:
        return 0

    if use_behavior and CFG.get("pcsx2", {}).get("auto_launch", True):
        from ps2tr import emulator
        emulator.launch()

    binary.image()
    compile_workers = max(1, workers)
    print(f"[validate] checking {len(targets)} candidates (compile workers={compile_workers}, behavior={use_behavior})", flush=True)

    counts = {"accepted": 0, "retry": 0, "stuck": 0}
    done = 0
    t0 = time.time()
    ex = concurrent.futures.ThreadPoolExecutor(max_workers=compile_workers)
    futs = []
    try:
        for fn in targets:
            futs.append(ex.submit(_compile_worker, fn, names.source_path(fn.key)))
        for fut in concurrent.futures.as_completed(futs):
            fn, cand, logs, best = fut.result()
            res = _finalize_check(mem, fn, cand, logs, best, behavior=use_behavior)
            outcome = _apply_check_outcome(mem, fn.key, res)
            counts[outcome] += 1
            done += 1
            with _PRINT_LOCK:
                print(f"[validate {done}/{len(targets)} | acc={counts['accepted']} retry={counts['retry']} stuck={counts['stuck']}] "
                      f"func_{fn.key} {outcome.upper()} (score {res['score']:.3f})", flush=True)
        ex.shutdown(wait=True)
    except KeyboardInterrupt:
        print("\nInterrupted during validation; validated state saved.", flush=True)
        _shutdown_abort(ex, futs, mem, f"validation interrupted ({done}/{len(targets)} checked)", 130)

    print(f"[validate] complete in {time.time() - t0:.1f}s: {counts}", flush=True)
    return done


# ---------------------------------------------------------------- commands
def cmd_init(a):
    mem = Memory()
    funcs = binary.functions()
    mem.s["functions"] = {k: v for k, v in mem.s["functions"].items() if int(k, 16) in funcs}  # drop stale entries
    for f in funcs.values():
        e = mem.fn(f.key)
        e["name"] = f.name
    mem.step(f"init: indexed {len(funcs)} functions from original ELF",
             "run `agent.py loop` (or `next` + write candidate.c + `check`)", phase="TRANSLATING")
    print(f"indexed {len(funcs)} functions")


def cmd_status(a):
    print((Memory().dir / "NEXT.md").read_text("utf-8") if (CFG["paths"]["memory"] / "NEXT.md").exists() else "no memory; run init")


def cmd_next(a):
    mem = Memory()
    fn = pick_next(mem)
    if not fn:
        print("nothing left")
        return
    mem.s["current"] = {"addr": fn.key, "attempt": mem.fn(fn.key)["attempts"]}
    build_prompt(mem, fn)
    mem.step(f"selected func_{fn.key} ({fn.name}, {fn.size // 4} insns); prompt at work/{fn.key}/prompt.md",
             f"write work/{fn.key}/candidate.c then run `agent.py check {fn.key}`")
    print(f"work/{fn.key}/prompt.md")


def cmd_check(a):
    mem = Memory()
    key = (a.addr or (mem.s["current"] or {}).get("addr") or "").upper()
    fn = binary.functions().get(int(key, 16)) if key else None
    if not fn:
        sys.exit("unknown/missing function address")
    cand = Path(a.file) if a.file else names.source_path(key)
    res = check(mem, fn, cand, behavior=a.behavior or CFG.get("pcsx2", {}).get("enabled", False))
    st = mem.fn(key)
    print("\n".join(res["log"]))
    _apply_check_outcome(mem, key, res)
    print("ACCEPTED" if res["ok"] else f"not accepted (best {st['best_score']})")


def cmd_validate(a):
    mem = Memory()
    use_behavior = bool(a.behavior or CFG.get("pcsx2", {}).get("enabled", False))
    workers = max(1, int(a.workers or CFG.get("llm", {}).get("workers", 8)))
    _batch_validate(mem, use_behavior, workers, limit=a.max)
    if not _pending_functions(mem):
        mem.step("all functions processed", "done", phase="DONE")
        print("DONE")


def cmd_loop(a):
    use_behavior = bool(a.behavior or CFG.get("pcsx2", {}).get("enabled", False))
    mem = Memory()
    done = 0
    backend = a.backend or CFG.get("llm", {}).get("backend", "manual")
    model = a.model or CFG.get("llm", {}).get("model")
    workers = 1 if backend == "manual" else max(1, int(a.workers or CFG.get("llm", {}).get("workers", 1)))
    if backend == "manual" and a.workers and a.workers > 1:
        print("[loop] backend=manual does not support parallel workers; running sequentially", flush=True)

    if workers > 1:
        if backend == "agy":
            mcps = llm.agy_enabled_mcps()
            if mcps:
                print(f"[loop] WARNING: global MCP server(s) {mcps} enabled; parallel agy workers can race on shared MCP schemas "
                      f"(run `agy mcp disable {mcps[0]}` first if you see toolbox schema errors)", flush=True)
        round_num = 0
        while a.max == 0 or done < a.max:
            round_num += 1
            remaining = (a.max - done) if a.max > 0 else 0
            print(f"[loop] === Round {round_num} ===", flush=True)
            translated = _batch_translate(mem, backend, model, workers, limit=remaining)
            if a.translate_only:
                print("[loop] --translate-only set; skipping validation. Run `agent.py validate` when ready.", flush=True)
                return
            validated = _batch_validate(mem, use_behavior, workers, limit=remaining)
            done += validated
            mem = Memory()
            if not _pending_functions(mem):
                mem.step("all functions processed", "done", phase="DONE")
                print("DONE")
                return
            if a.first_pass_only or (a.max > 0 and done >= a.max) or (translated == 0 and validated == 0):
                return
        return

    if use_behavior and CFG.get("pcsx2", {}).get("auto_launch", True):
        from ps2tr import emulator
        emulator.launch()
    while a.max == 0 or done < a.max:
        cur = mem.s["current"]
        fn = binary.functions().get(int(cur["addr"], 16)) if cur else None
        if fn is None or mem.fn(fn.key)["status"] in ("accepted", "stuck"):
            fn = pick_next(mem)
            if not fn:
                mem.step("all functions processed", "done", phase="DONE")
                print("DONE")
                return
            mem.s["current"] = {"addr": fn.key, "attempt": mem.fn(fn.key)["attempts"]}
            mem.save()
        key, d = fn.key, fdir(fn.key)
        cand = names.source_path(fn.key)
        text = build_prompt(mem, fn)
        if backend != "manual":
            max_retries = int(CFG.get("llm", {}).get("retries", 5))
            timeout = int(CFG.get("llm", {}).get("timeout", 600))

            def on_retry(attempt: int, total: int, wait: float, err: Exception):
                msg = f"LLM backend {backend} error for func_{key} (retry {attempt}/{total} in {wait:.1f}s): {str(err)[:240]}"
                print(msg, flush=True)
                mem.log(msg)

            try:
                code = llm.generate_with_retry(backend, text, model, timeout, max_retries, on_retry=on_retry)
            except Exception as e:
                mem.step(f"LLM backend {backend} failed for func_{key} after {max_retries} retries: {str(e)[:200]}",
                         "re-run loop to resume")
                print("LLM_ERROR", e)
                sys.exit(11)
            cand.write_text(code, "utf-8")
        elif not cand.exists() or (d / "last_check.txt").exists() and cand.stat().st_mtime <= (d / "last_check.txt").stat().st_mtime:
            mem.step(f"awaiting candidate for func_{key}", f"write work/{key}/candidate.c (prompt: work/{key}/prompt.md) and re-run loop")
            print(f"AWAITING_CANDIDATE work/{key}/prompt.md")
            sys.exit(10)
        res = check(mem, fn, cand, behavior=use_behavior)
        st = mem.fn(key)
        print("\n".join(res["log"]))
        _apply_check_outcome(mem, key, res)
        print("ACCEPTED" if res["ok"] else f"not accepted (best {st['best_score']})")
        done += 1


def cmd_pcsx2(a):
    from ps2tr.pcsx2 import PCSX2
    from ps2tr import emulator
    if a.what == "launch":
        return emulator.launch()
    if a.what == "stop":
        return emulator.stop()
    p = CFG.get("pcsx2", {})
    pc = PCSX2(p.get("host", "127.0.0.1"), int(p.get("port", 21512)))
    try:
        print("status:", pc.status())
        if a.what == "probe":
            base = int(str(p["scratch_base"]), 0)
            data = pc.read(base, 0x130000)
            print(f"scratch 0x{base:X}..0x{base + 0x130000:X}:", "ALL ZERO (ok)" if not any(data) else
                  "NOT EMPTY - choose another pcsx2.scratch_base in config.toml")
    finally:
        pc.close()


def cmd_note(a):
    mem = Memory()
    mem.s["learned"].append(a.text)
    mem.step(f"lesson recorded: {a.text}", mem.s["next_step"])


def main():
    p = argparse.ArgumentParser()
    sp = p.add_subparsers(dest="cmd", required=True)
    sp.add_parser("init").set_defaults(f=cmd_init)
    sp.add_parser("status").set_defaults(f=cmd_status)
    sp.add_parser("next").set_defaults(f=cmd_next)
    c = sp.add_parser("check"); c.add_argument("addr", nargs="?"); c.add_argument("file", nargs="?"); c.add_argument("--behavior", action="store_true"); c.set_defaults(f=cmd_check)
    v = sp.add_parser("validate"); v.add_argument("--behavior", action="store_true"); v.add_argument("--workers", type=int, default=None); v.add_argument("--max", type=int, default=0); v.set_defaults(f=cmd_validate)
    l = sp.add_parser("loop"); l.add_argument("--backend", default=None); l.add_argument("--model", default=None); l.add_argument("--behavior", action="store_true"); l.add_argument("--max", type=int, default=0); l.add_argument("--workers", type=int, default=None); l.add_argument("--first-pass-only", action="store_true"); l.add_argument("--translate-only", action="store_true"); l.set_defaults(f=cmd_loop)
    pp = sp.add_parser("pcsx2"); pp.add_argument("what", choices=["status", "probe", "launch", "stop"]); pp.set_defaults(f=cmd_pcsx2)
    n = sp.add_parser("note"); n.add_argument("text"); n.set_defaults(f=cmd_note)
    a = p.parse_args()
    a.f(a)


if __name__ == "__main__":
    main()
