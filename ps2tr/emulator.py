"""Start / stop the custom PCSX2 (Qt, with DebugServer) with the game, and park it at a safe point."""
import socket
import subprocess
import time
from pathlib import Path

from . import ROOT, load_config
from .pcsx2 import PCSX2

PIDFILE = ROOT / "work" / "pcsx2.pid"


def _port_open(host, port) -> bool:
    try:
        socket.create_connection((host, port), 0.5).close()
        return True
    except OSError:
        return False


def _cfg():
    c = load_config()["pcsx2"]
    return c, c.get("host", "127.0.0.1"), int(c.get("port", 21512))


def _startup_error(since: float) -> str:
    """PCSX2 shows startup failures in a modal box (invisible to us); they are also in emulog.txt."""
    log = Path.home() / "Documents" / "PCSX2" / "logs" / "emulog.txt"
    try:
        if log.stat().st_mtime < since - 2:
            return ""
        for line in log.read_text("utf-8", "replace").splitlines():
            if "ReportErrorAsync" in line or "Startup Error" in line:
                return line.split("] ", 1)[-1][:300]
    except OSError:
        pass
    return ""


def running() -> bool:
    _, host, port = _cfg()
    return _port_open(host, port)


def launch(log=print) -> None:
    """Idempotent: reuse a running emulator, otherwise start it and wait for the DebugServer."""
    c, host, port = _cfg()
    if _port_open(host, port):
        log("PCSX2 DebugServer already up; reusing it")
    else:
        exe, disc = Path(c["exe"]), Path(c["disc"])
        for p in (exe, disc):
            if not p.exists():
                raise FileNotFoundError(p)
        cmd = [str(exe), "-batch"]
        if c.get("nogui", False):
            cmd.append("-nogui")
        if c.get("savestate"):
            cmd += ["-statefile", str(c["savestate"])]
        cmd += ["--", str(disc)]   # `-disc` means a physical drive; image files are positional
        log("launching: " + " ".join(cmd))
        kw = dict(cwd=str(exe.parent), stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        # Detach so the emulator survives this process (the caller's job object would otherwise kill it on exit).
        flags = subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP
        try:
            proc = subprocess.Popen(cmd, creationflags=flags | subprocess.CREATE_BREAKAWAY_FROM_JOB, **kw)
        except OSError:  # job does not allow breakaway
            proc = subprocess.Popen(cmd, creationflags=flags, **kw)
        t0 = time.time()
        PIDFILE.parent.mkdir(parents=True, exist_ok=True)
        PIDFILE.write_text(str(proc.pid))
        end = time.time() + float(c.get("startup_timeout", 180))
        while not _port_open(host, port):
            err = _startup_error(t0)
            if err:
                subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"], capture_output=True)
                raise RuntimeError("PCSX2 startup error: " + err)
            if proc.poll() is not None:
                raise RuntimeError(f"PCSX2 exited early with code {proc.returncode} (check BIOS / game path / data dir)")
            if time.time() > end:
                raise TimeoutError("DebugServer did not come up (is this the PCSX2-MCP build?)")
            time.sleep(1)
        log(f"DebugServer is up; letting the game boot for {c.get('boot_wait', 40)}s")
        time.sleep(float(c.get("boot_wait", 40)))
    park(log)


def park(log=print) -> int:
    """Pause the emulator while the PC is inside game code (not BIOS/kernel/interrupt), return that PC."""
    c, host, port = _cfg()
    lo, hi = 0x00100000, int(str(c.get("game_code_end", "0x001E0000")), 0)
    pc = PCSX2(host, port)
    try:
        for _ in range(400):
            pc.pause()
            cur = pc.pc()
            if lo <= cur < hi:
                log(f"paused in game code at 0x{cur:08X} (safe point)")
                return cur
            pc.resume()
            time.sleep(0.02 + (_ % 7) * 0.01)
        raise RuntimeError("could not catch the CPU inside game code; set pcsx2.savestate or load a gameplay state")
    finally:
        pc.close()


def stop(log=print) -> None:
    """Close only the emulator we started."""
    if PIDFILE.exists():
        pid = PIDFILE.read_text().strip()
        subprocess.run(["taskkill", "/PID", pid, "/T", "/F"], capture_output=True)
        PIDFILE.unlink()
        log(f"stopped PCSX2 (pid {pid})")
    else:
        log("no PCSX2 started by the agent (nothing to stop)")


def relaunch(log=print) -> None:
    """Force-close a crashed/hung PCSX2 and start a fresh parked instance."""
    c, host, port = _cfg()
    if PIDFILE.exists():
        stop(log)
    exe_name = Path(c["exe"]).name
    subprocess.run(["taskkill", "/IM", exe_name, "/T", "/F"], capture_output=True)
    end = time.time() + 5.0
    while _port_open(host, port) and time.time() < end:
        time.sleep(0.2)
    launch(log)


