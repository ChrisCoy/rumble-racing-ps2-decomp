"""Boot an ELF in PCSX2 (with the game disc for IOP modules/data), sample the EE periodically and
print a heuristic, symbolized backtrace. Optionally saves a capture of the PCSX2 window only.

    python boot_check.py work/SLUS_201.74.accepted --seconds 30 --linked work/obj/_linked.elf --shot out.png

Compare against the original ELF (no --linked) to see whether a rebuild reaches the same frame loop.
Note: the original ELF parks in VSync (0x00109820) called from sceGsSyncV at the memory-card prompt.
"""
import argparse
import bisect
import hashlib
import os
import subprocess
import sys
import time
from pathlib import Path

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from ps2tr import load_config
from ps2tr.pcsx2 import PCSX2
WINSHOT_PS1 = r"""
param([string]$out)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class W { [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
 public struct RECT { public int L,T,R,B; } }
"@
$p = Get-Process pcsx2-qt | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1
if (-not $p) { Write-Output "no pcsx2 window"; exit 1 }
$r = New-Object W+RECT; [W]::GetWindowRect($p.MainWindowHandle, [ref]$r) | Out-Null
$bmp = New-Object System.Drawing.Bitmap ([Math]::Max(1,$r.R-$r.L)), ([Math]::Max(1,$r.B-$r.T))
$g = [System.Drawing.Graphics]::FromImage($bmp); $dc = $g.GetHdc()
[W]::PrintWindow($p.MainWindowHandle, $dc, 2) | Out-Null; $g.ReleaseHdc($dc)
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$lit = 0; $n = 0
for ($y = [int]($bmp.Height * 0.15); $y -lt $bmp.Height - 4; $y += 8) { for ($x = 8; $x -lt $bmp.Width - 8; $x += 8) {
  $c = $bmp.GetPixel($x, $y); $n++; if (($c.R + $c.G + $c.B) -gt 60) { $lit++ } } }
Write-Output ("window capture: $out lit=" + [Math]::Round($lit / [Math]::Max(1,$n), 3))
"""


class Symbols:
    """Address -> name map from the original function CSV plus (optionally) the linked C segment."""

    def __init__(self, csv_path: Path, linked: Path | None):
        pairs = []
        for line in csv_path.read_text().splitlines()[1:]:
            parts = line.split(",")
            if len(parts) >= 2 and parts[1].startswith("0x"):
                pairs.append((int(parts[1], 16), parts[0]))
        if linked and linked.exists():
            with open(linked, "rb") as f:
                st = ELFFile(f).get_section_by_name(".symtab")
                for s in st.iter_symbols():
                    if s.name.startswith("func_") and s["st_info"]["type"] == "STT_FUNC":
                        pairs.append((s["st_value"], "C:" + s.name))
        pairs.sort()
        self.addrs = [a for a, _ in pairs]
        self.names = [n for _, n in pairs]

    def name(self, addr: int) -> str:
        i = bisect.bisect_right(self.addrs, addr) - 1
        return f"{self.names[i]}+0x{addr - self.addrs[i]:X}" if i >= 0 else "?"


def hide_windows_forever(pid: int, stop, move: bool = True) -> None:
    """Headless mode: PCSX2-qt has no real headless switch (-nogui still opens the render window and assert
    dialogs), so keep moving every top-level window of the process off-screen. Off-screen (not hidden) windows
    still render, so PrintWindow can capture the game image for the visual oracle."""
    import ctypes
    from ctypes import wintypes
    user32 = ctypes.windll.user32
    proto = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

    def cb(hwnd, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            cls = ctypes.create_unicode_buffer(64)
            user32.GetClassNameW(hwnd, cls, 64)
            if cls.value == "#32770" and hwnd not in handled:  # message box (e.g. PCSX2 assertion): log + Ignore
                handled.add(hwnd)
                title = ctypes.create_unicode_buffer(256); user32.GetWindowTextW(hwnd, title, 256)
                texts = []
                def child(ch, _):
                    b = ctypes.create_unicode_buffer(1024); user32.GetWindowTextW(ch, b, 1024)
                    if b.value:
                        texts.append(b.value)
                    return True
                user32.EnumChildWindows(hwnd, proto(child), 0)
                with open(ROOT / "work" / "pcsx2_dialogs.log", "a", encoding="utf-8") as f:
                    f.write(f"{time.strftime('%H:%M:%S')} [{title.value}] {' | '.join(texts)}\n")
                user32.PostMessageW(hwnd, 0x0111, 5, 0)  # WM_COMMAND IDIGNORE
                return True
            if not move:  # visible mode: keep the render window on-screen at the reference size (1934x1053)
                r = wintypes.RECT(); user32.GetWindowRect(hwnd, ctypes.byref(r))
                w, h = r.right - r.left, r.bottom - r.top
                if w > 300 and h > 200 and (r.left, r.top, w, h) != (0, 0, 1280, 760):
                    user32.SetWindowPos(hwnd, 0, 0, 0, 1280, 760, 0x0004 | 0x0010)
                return True
            if user32.IsIconic(hwnd):  # minimized windows do not render: restore without activating (SW_SHOWNOACTIVATE)
                user32.ShowWindow(hwnd, 4)
            r = wintypes.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(r))
            w, h = r.right - r.left, r.bottom - r.top
            if r.left > -15000 or (w > 300 and (w, h) != (2061, 978)):
                # off-screen at a fixed size: the screen-classifier references (work/nav_ref) were captured at 2061x978
                user32.SetWindowPos(hwnd, 0, -20000, -20000, 2061, 978, 0x0004 | 0x0010)
        return True
    handled: set = set()
    enum_cb = proto(cb)
    while not stop.is_set():
        user32.EnumWindows(enum_cb, 0)
        stop.wait(0.2)


def in_code(a: int) -> bool:
    return 0x00100000 <= a < 0x001E0000 or 0x00250000 <= a < 0x00400000


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("--seconds", type=int, default=30)
    ap.add_argument("--interval", type=float, default=4.0)
    ap.add_argument("--linked", help="linked C ELF (work/obj/_linked.elf) for C symbol names")
    ap.add_argument("--nodisc", action="store_true")
    ap.add_argument("--shot", help="save a capture of the PCSX2 window (only that window) to this PNG")
    ap.add_argument("--stack-words", type=int, default=96)
    ap.add_argument("--show", action="store_true", help="show the PCSX2 window (default: headless/hidden)")
    a = ap.parse_args()

    cfg = load_config()
    p2 = cfg["pcsx2"]
    syms = Symbols(Path(cfg["inputs"]["functions_csv"]), Path(a.linked) if a.linked else None)
    elf = os.path.normpath(os.path.abspath(a.elf))  # PCSX2 rejects forward-slash absolute paths
    show = a.show
    cmd = [os.path.normpath(p2["exe"]), "-batch" if show else "-nogui", "-elf", elf]
    if not a.nodisc:
        cmd += ["--", os.path.normpath(p2["disc"])]  # disc supplies cdrom0: modules and data
    subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
    proc = subprocess.Popen(cmd)
    import threading
    stop = threading.Event()
    if not show:
        threading.Thread(target=hide_windows_forever, args=(proc.pid, stop), daemon=True).start()
    c = None
    try:
        for _ in range(40):
            try:
                c = PCSX2(p2["host"], int(p2["port"])); c.status(); break
            except Exception:
                c = None; time.sleep(1)
        if c is None:
            print("DebugServer never came up"); return 2
        t0 = time.time(); last = None
        while time.time() - t0 < a.seconds:
            time.sleep(a.interval)
            try:
                c.pause(); c.wait_paused(3)
                pc = c.pc(); g = [r & 0xFFFFFFFF for r in c.regs(0)]
                sp = g[29]
                ram = hashlib.md5(c.read(0x001E0000, 0x60000)).hexdigest()[:8]
                stack = c.read(sp, 4 * a.stack_words) if 0x00100000 <= sp < 0x02000000 else b""
                c.resume()
            except Exception as e:
                print("sample error:", e); continue
            print(f"{time.time()-t0:5.1f}s pc={pc:08X} [{syms.name(pc)}] ra={g[31]:08X} [{syms.name(g[31])}] sp={sp:08X} ram={ram}", flush=True)
            last = (sp, stack)
        if last and last[1]:
            sp, stack = last
            print("heuristic backtrace (code addresses found on the stack, innermost first):")
            for i in range(0, len(stack), 4):
                w = int.from_bytes(stack[i:i + 4], "little")
                if in_code(w) and w % 4 == 0:
                    print(f"  sp+0x{i:03X}: {w:08X}  {syms.name(w - 8)} (ret site)")
        if a.shot:
            import drive
            print(drive.shot(a.shot))
    finally:
        stop.set()
        proc.kill()
        subprocess.run(["taskkill", "/F", "/IM", "pcsx2-qt.exe"], capture_output=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
