"""Drive the ORIGINAL game headless with scripted / random controller input.

The DebugServer has no pad input, so scePadRead (0x0010EBF0) is replaced in RAM with a stub that copies 32 bytes
from a mailbox at 0x000F0000 (unused RAM between the EE kernel and the ELF). Writing the mailbox = pressing buttons.

  python drive.py launch            # (run in background) start PCSX2 headless + patch pad; stays alive
  python drive.py press CROSS --hold 0.3 [--times 1 --gap 0.5]
  python drive.py hold CROSS,RIGHT   # keep buttons held (until next pad/press/release)
  python drive.py stick --lx 255     # analog: 0=left/up, 128=center, 255=right/down
  python drive.py release
  python drive.py shot out.png       # capture the PCSX2 window only
  python drive.py kill
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from ps2tr import load_config
from ps2tr.pcsx2 import PCSX2
MAILBOX = 0x000F0000
SCE_PAD_READ = 0x0010EBF0
# lui t0,0x000F; addiu t1,zero,32; loop: lbu t2,0(t0); addiu t1,-1; sb t2,0(a2); addiu t0,1; bnez t1,loop;
# addiu a2,1; jr ra; addiu v0,zero,32
PAD_STUB = [0x3C08000F, 0x24090020, 0x910A0000, 0x2529FFFF, 0xA0CA0000, 0x25080001, 0x1520FFFB, 0x24C60001,
            0x03E00008, 0x24020020]
# button bits in the 16-bit active-low word (byte2 | byte3<<8)
BTN = {"SELECT": 0, "L3": 1, "R3": 2, "START": 3, "UP": 4, "RIGHT": 5, "DOWN": 6, "LEFT": 7,
       "L2": 8, "R2": 9, "L1": 10, "R1": 11, "TRIANGLE": 12, "CIRCLE": 13, "CROSS": 14, "SQUARE": 15}


def pad_bytes(buttons: set[str], rx=128, ry=128, lx=128, ly=128) -> bytes:
    word = 0xFFFF
    for b in buttons:
        word &= ~(1 << BTN[b])
    pressure = [0xFF if b in buttons else 0 for b in ("RIGHT", "LEFT", "UP", "DOWN", "TRIANGLE", "CIRCLE",
                                                       "CROSS", "SQUARE", "L1", "R1", "L2", "R2")]
    d = bytes([0x00, 0x79, word & 0xFF, word >> 8, rx, ry, lx, ly] + pressure)
    return d.ljust(32, b"\0")


def connect(retries=40, delay=1.0) -> PCSX2:
    cfg = load_config()["pcsx2"]
    for _ in range(retries):
        try:
            c = PCSX2(cfg["host"], int(cfg["port"]), timeout=10.0); c.status(); return c
        except Exception:
            time.sleep(delay)
    raise SystemExit("DebugServer not reachable")


def patch_pad(c: PCSX2):
    c.write(MAILBOX, pad_bytes(set()))
    c.write(SCE_PAD_READ, b"".join(w.to_bytes(4, "little") for w in PAD_STUB))


ELF_ENTRY = 0x00100008   # e_entry of SLUS_201.74 (crt0 _start)


def launch(elf: str | None = None, keep_alive=True, on_paused=None, start_paused=False):
    """start_paused ("entry stop"): pause once while the BIOS still runs (the ELF is not loaded yet), set a temporary
    breakpoint on the ELF entry point, resume, and do the pad patch / doorbell / on_paused at that entry stop, before
    any game instruction ran (the old pc-poll + 'pause' landed somewhere in the game's init: boot code was missed).
    [UI] StartPaused=true in PCSX2.ini does not help: this DebugServer build only listens once the VM has run
    (11-21: VM shown "Paused", port 21512 refused for 90 s)."""
    import boot_check
    cfg = load_config()
    p2 = cfg["pcsx2"]
    elf = os.path.normpath(elf or cfg["inputs"]["elf"])
    subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
    proc = subprocess.Popen([os.path.normpath(p2["exe"]), "-nogui", "-elf", elf, "--", os.path.normpath(p2["disc"])])
    stop = threading.Event()
    # visible by default (PS2_HEADLESS=1 hides it); message boxes are always auto-ignored + logged
    threading.Thread(target=boot_check.hide_windows_forever,
                     args=(proc.pid, stop, os.environ.get("PS2_HEADLESS", "1") != "0"), daemon=True).start()
    c = connect(400, 0.1) if start_paused else connect()   # entry stop: catch the BIOS phase (~1-2 s long)
    at_entry = False
    if start_paused:
        pc0 = c.pc()
        if not 0x00100000 <= pc0 < 0x02000000:
            c.pause(); c.wait_paused(5)   # the one server-thread 'pause' of the session (BIOS / kernel code)
            pc0 = c.pc()
            if not 0x00100000 <= pc0 < 0x02000000:
                c.bp_set(ELF_ENTRY, temporary=True)
                c.resume()
                at_entry = c.wait_paused(60) and c.pc() == ELF_ENTRY
                print(f"boot pause at pc={pc0:08X}: ELF entry stop "
                      f"{'OK' if at_entry else 'MISSED pc=%08X' % c.pc()}", flush=True)
                if not at_entry and c.is_paused():
                    c.bp_remove(ELF_ENTRY)
            else:
                print(f"boot pause landed in the ELF already (pc={pc0:08X})", flush=True)
        elif pc0 == ELF_ENTRY:   # seen 2/9 launches: first contact right at the entry -> pause there
            c.pause(); c.wait_paused(5)
            at_entry = c.pc() == ELF_ENTRY
            print(f"first contact at the ELF entry: pause {'at entry OK' if at_entry else 'landed at %08X' % c.pc()}",
                  flush=True)
        else:
            print(f"ELF already running at first contact (pc={pc0:08X}): old boot pause", flush=True)
    if not c.is_paused():
        t0 = time.time()
        while time.time() - t0 < 60:  # patch as soon as the game ELF runs (before the pad is first read)
            try:
                if 0x00100000 <= c.pc() < 0x02000000:
                    break
            except Exception:
                pass
            time.sleep(0.2)
        c.pause(); c.wait_paused(5)   # one 'pause' from the server thread at boot; later pauses use the doorbell
    patch_pad(c)
    c.doorbell_install(SCE_PAD_READ)
    if on_paused is not None:   # e.g. arm breakpoints for boot-time code: safe here, the EE is paused
        on_paused(c)
    c.resume()
    print("launched + pad patched", flush=True)
    if keep_alive:
        try:
            proc.wait()
        finally:
            stop.set()
    return proc, stop, c


_SHOT_LOCK = threading.Lock()


def _f8_shot(path: str) -> str | None:
    """Fallback when PrintWindow returns black (e.g. monitor asleep / DWM suspended):
    trigger PCSX2's built-in F8 GS screenshot and move it to `path`."""
    import ctypes, shutil
    from PIL import Image
    snaps = Path(os.environ.get("USERPROFILE", "")) / "Documents" / "PCSX2" / "snaps"
    if not snaps.exists():
        return None
    before = set(snaps.glob("*.png"))
    # Find pcsx2-qt.exe PIDs
    tl = subprocess.run(["tasklist", "/FI", "IMAGENAME eq pcsx2-qt.exe", "/FO", "CSV", "/NH"],
                        capture_output=True, text=True).stdout
    pids = set()
    for line in tl.splitlines():
        parts = [x.strip('"') for x in line.split('","')]
        if len(parts) >= 2 and parts[1].isdigit():
            pids.add(int(parts[1]))
    if not pids:
        return None
    user32 = ctypes.windll.user32
    hwnds = []
    proto = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
    def cb(h, _):
        p = ctypes.c_uint32()
        user32.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value in pids and user32.IsWindowVisible(h):
            hwnds.append(h)
        return True
    user32.EnumWindows(proto(cb), 0)
    if not hwnds:
        return None
    for h in hwnds:
        user32.PostMessageW(h, 0x0100, 0x77, 0)
        time.sleep(0.05)
        user32.PostMessageW(h, 0x0101, 0x77, 0)
    # PCSX2 can take 7-12s to encode a high-res PNG (e.g. 1568x1176 animated menu).
    # Wait until the file finishes writing and decodes cleanly before replacing `path`.
    deadline = time.time() + 20.0
    last_sz: dict[Path, int] = {}
    while time.time() < deadline:
        time.sleep(0.2)
        new = sorted(set(snaps.glob("*.png")) - before)
        if not new:
            continue
        src = new[-1]
        try:
            sz = src.stat().st_size
        except OSError:
            continue
        if sz <= 1000:
            continue
        prev = last_sz.get(src)
        last_sz[src] = sz
        if prev != sz:
            continue  # still being written by PCSX2
        tmp = Path(os.path.abspath(path) + ".f8tmp")
        try:
            shutil.copy2(src, tmp)
            with Image.open(tmp) as im:
                im.load()
                g = im.convert("RGB").resize((64, 48))
                pixels = getattr(g, "get_flattened_data", g.getdata)()
                lit = sum(1 for r, gr, b in pixels if r + gr + b > 60) / (64 * 48)
            os.replace(tmp, path)
            try:
                src.unlink()
            except OSError:
                pass
            return f"window capture: {os.path.abspath(path)} lit={round(lit, 3)} (f8)"
        except Exception:
            try:
                tmp.unlink()
            except OSError:
                pass
    return None


def shot(path: str) -> str:
    ps1 = ROOT / "work" / "_winshot.ps1"
    import boot_check
    # DPI-aware capture: with Windows scaling > 100% (e.g. monitors switched on: 125%) a DPI-unaware PowerShell gets a
    # scaled-down window rect, and PrintWindow then keeps only the top-left part of the real-size image
    # (picture shifted/cut off -> nav refs never match). Physical pixels make the capture independent of scaling.
    text = (boot_check.WINSHOT_PS1.replace(
        "public class W {", "public class W { [DllImport(\"user32.dll\")] public static extern bool SetProcessDPIAware();", 1)
        .replace("$p = Get-Process", "[W]::SetProcessDPIAware() | Out-Null\n$p = Get-Process", 1))
    with _SHOT_LOCK:
        if not ps1.exists() or ps1.read_text() != text:   # two threads may shoot at once: only write when it changed
            ps1.write_text(text)
        out = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(ps1),
                              os.path.abspath(path)], capture_output=True, text=True)
        res = out.stdout.strip() or out.stderr.strip()
        if "lit=0" in res and "lit=0." not in res:
            fb = _f8_shot(path)
            if fb:
                return fb
        return res


def main() -> int:
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("launch").add_argument("--elf")
    p = sub.add_parser("press"); p.add_argument("buttons"); p.add_argument("--hold", type=float, default=0.25)
    p.add_argument("--times", type=int, default=1); p.add_argument("--gap", type=float, default=0.5)
    h = sub.add_parser("hold"); h.add_argument("buttons")
    s = sub.add_parser("stick")
    for k in ("lx", "ly", "rx", "ry"):
        s.add_argument("--" + k, type=int, default=128)
    s.add_argument("--buttons", default="")
    sub.add_parser("release")
    sh = sub.add_parser("shot"); sh.add_argument("path")
    sub.add_parser("kill")
    a = ap.parse_args()
    if a.cmd == "launch":
        launch(a.elf)
        return 0
    if a.cmd == "kill":
        subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
        return 0
    if a.cmd == "shot":
        print(shot(a.path)); return 0
    c = connect(5)
    names = lambda s: {x.strip().upper() for x in s.split(",") if x.strip()}  # noqa: E731
    if a.cmd == "press":
        for i in range(a.times):
            c.write(MAILBOX, pad_bytes(names(a.buttons))); time.sleep(a.hold)
            c.write(MAILBOX, pad_bytes(set()))
            if i + 1 < a.times:
                time.sleep(a.gap)
    elif a.cmd == "hold":
        c.write(MAILBOX, pad_bytes(names(a.buttons)))
    elif a.cmd == "stick":
        c.write(MAILBOX, pad_bytes(names(a.buttons), a.rx, a.ry, a.lx, a.ly))
    elif a.cmd == "release":
        c.write(MAILBOX, pad_bytes(set()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
