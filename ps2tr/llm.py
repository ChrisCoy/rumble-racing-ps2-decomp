"""Pluggable candidate generators.

backend "manual":   the loop writes work/<addr>/prompt.md and pauses; an external agent writes candidate.c.
backend "opencode": runs `opencode run -m <provider/model>` (free OpenCode Zen models work without a key).
backend "gemini":   Gemini API (needs GEMINI_API_KEY and google-genai).
Models come from config.toml [llm]; override per run with `agent.py loop --backend X --model Y`.
"""
import json
import os
import random
import re
import shutil
import subprocess
import tempfile
import time
from pathlib import Path

ONE_SHOT = ("Follow the task in the attached file exactly. Do NOT use any tools and do NOT edit files. "
            "Reply with ONLY the complete C source in a single ```c fenced block.")


def extract_c(text: str) -> str:
    m = re.findall(r"```(?:c|C|cpp)?[ \t]*\r?\n(.*?)```", text, re.S)
    if not m:
        raise ValueError("model reply contained no fenced C block:\n" + text[:500])
    return max(m, key=len).strip() + "\n"


def _run_cmd_raw(cmd: list[str], cwd: str, timeout: int, label: str) -> tuple[int, str, str]:
    """Run an LLM CLI command and kill its entire process tree on timeout."""
    p = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                         encoding="utf-8", errors="replace", stdin=subprocess.DEVNULL)
    try:
        out, err = p.communicate(timeout=timeout)
    except subprocess.TimeoutExpired:
        if os.name == "nt":
            subprocess.run(["taskkill", "/PID", str(p.pid), "/T", "/F"], capture_output=True)
        else:
            p.kill()
        try:
            p.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            for stream in (p.stdout, p.stderr):
                if stream:
                    stream.close()
            p.kill()
            p.wait(timeout=2)
        raise TimeoutError(f"{label} timed out after {timeout}s")
    return p.returncode, out, err


def _run_cmd(cmd: list[str], cwd: str, timeout: int, label: str) -> str:
    rc, out, err = _run_cmd_raw(cmd, cwd, timeout, label)
    if rc != 0:
        raise RuntimeError(f"{label} failed ({rc}): {(err or out)[-800:]}")
    return out


def _opencode(prompt: str, model: str, timeout: int) -> str:
    exe = shutil.which("opencode.cmd") or shutil.which("opencode")
    if not exe:
        raise RuntimeError("opencode not found on PATH (npm i -g opencode-ai)")
    with tempfile.TemporaryDirectory(prefix="oc_task_", ignore_cleanup_errors=True) as d:   # neutral cwd: the model cannot touch the repo
        pf = Path(d) / "task.md"
        pf.write_text(prompt, "utf-8")
        cmd = [exe, "run", "--standalone", "-m", model, "-f", str(pf), ONE_SHOT]
        return _run_cmd(cmd, d, timeout, "opencode")


def _agy(prompt: str, model: str, timeout: int) -> str:
    exe = shutil.which("agy")
    if not exe:
        raise RuntimeError("agy not found on PATH")
    with tempfile.TemporaryDirectory(prefix="agy_task_", ignore_cleanup_errors=True) as d:   # neutral cwd
        if len(prompt) < 28000:                                  # inline (Windows cmdline limit ~32K)
            msg = prompt + "\n\n" + ONE_SHOT.replace("in the attached file", "above")
            extra = []
        else:                                                    # long prompt: read ./task.md inside isolated temp dir
            (Path(d) / "task.md").write_text(prompt, "utf-8")
            msg = ("Read ./task.md completely using your file-read tool (if truncated, read the remaining lines with StartLine), "
                   "then follow the task in task.md exactly. "
                   "Do NOT edit or write any files and do NOT run commands. "
                   "Reply with ONLY the complete C source in a single ```c fenced block.")
            extra = ["--dangerously-skip-permissions"]
        cmd = [exe, "--output-format", "json", "--disable-slash-commands", "-p", msg, "--model", model, *extra]
        rc, out, err = _run_cmd_raw(cmd, d, timeout, "agy")
    data = None
    if out.strip().startswith("{"):
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = None
    if rc != 0 or (data is not None and data.get("status") not in (None, "SUCCESS")):
        emsg = (data or {}).get("error") or err or out
        if len(emsg) > 800:
            emsg = emsg[:500] + " ... " + emsg[-300:]
        raise RuntimeError(f"agy failed ({rc}): {emsg.strip()}")
    if data is not None:
        resp = data.get("response") or ""
        if not resp.strip():
            raise RuntimeError("agy returned empty response")
        return resp
    return out


def agy_enabled_mcps() -> list[str]:
    """Return names of globally enabled MCP servers in ~/.gemini/config/mcp_config.json."""
    cfg = Path.home() / ".gemini" / "config" / "mcp_config.json"
    if not cfg.exists():
        return []
    try:
        servers = json.loads(cfg.read_text("utf-8")).get("mcpServers", {})
        return [name for name, spec in servers.items() if isinstance(spec, dict) and not spec.get("disabled")]
    except Exception:
        return []


def generate(backend: str, prompt: str, model: str | None = None, timeout: int = 600) -> str | None:
    if backend == "manual":
        return None
    if backend == "opencode":
        return extract_c(_opencode(prompt, model or "opencode/big-pickle", timeout))
    if backend == "agy":
        return extract_c(_agy(prompt, model or "gemini-4-hydrogen-medium", timeout))
    if backend == "gemini":
        from google import genai  # lazy
        client = genai.Client(api_key=os.environ["GEMINI_API_KEY"])
        r = client.models.generate_content(model=model or "gemini-2.5-pro", contents=prompt)
        return extract_c(r.text)
    raise ValueError(f"unknown backend {backend}")


def generate_with_retry(backend: str, prompt: str, model: str | None = None, timeout: int = 600,
                        max_retries: int = 5, on_retry=None) -> str | None:
    """Call generate() with jittered exponential backoff on transient failures."""
    for r_try in range(max_retries + 1):
        try:
            return generate(backend, prompt, model, timeout)
        except Exception as e:
            if r_try >= max_retries:
                raise
            wait = min(60.0, 5.0 * (2 ** r_try)) * random.uniform(0.8, 1.2)
            if on_retry is not None:
                on_retry(r_try + 1, max_retries, wait, e)
            time.sleep(wait)
