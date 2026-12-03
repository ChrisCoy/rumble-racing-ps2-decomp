"""Client for the PCSX2-MCP DebugServer (line-delimited JSON over TCP, default 127.0.0.1:21512).

Protocol: PCSX2-MCP DebugServer.cpp (same server the `pcsx2` MCP uses).
Numbers are sent as "0x.." strings (the server parses those exactly; JSON numbers are doubles).
"""
from __future__ import annotations

import json
import socket
import time


class PCSX2Error(RuntimeError):
    pass


class _Closed(PCSX2Error, ConnectionError):
    pass


# Doorbell: a conditional breakpoint `[DOORBELL] != 0` on an address the game executes every frame. Writing a
# non-zero word to DOORBELL makes the EE pause ITSELF on its own thread (like any breakpoint hit). The DebugServer's
# 'pause' (and set/remove_breakpoint while running, which pause internally) call VMManager from the socket thread
# instead, which races the EE/GS/VU threads and was seen to wedge the VM (paused=False, cycles frozen).
DOORBELL = 0x000F0040


class PCSX2:
    def __init__(self, host="127.0.0.1", port=21512, timeout=5.0):
        self.addr, self.timeout = (host, port), timeout
        self.reconnects = 0
        self._open()

    def _open(self):
        self.sock = socket.create_connection(self.addr, timeout=self.timeout)
        self.f = self.sock.makefile("rw", encoding="utf-8", newline="\n")

    def close(self):
        try:
            self.f.close()
            self.sock.close()
        except OSError:
            pass

    # The DebugServer sometimes never answers a request (seen on 'pause' during campaigns) although the
    # emulator is alive and a fresh connection works: reconnect and resend (commands are idempotent).
    def call(self, cmd: str, retries: int = 2, **params) -> dict:
        for attempt in range(retries + 1):
            try:
                return self._call(cmd, **params)
            except (TimeoutError, socket.timeout, ConnectionError, _Closed):
                if attempt == retries:
                    raise
                self.close()
                time.sleep(0.5)
                self._open()
                self.reconnects += 1

    def _call(self, cmd: str, **params) -> dict:
        self.f.write(json.dumps({"cmd": cmd, **params}) + "\n")
        self.f.flush()
        line = self.f.readline()
        if not line:
            raise _Closed("connection closed by PCSX2")
        r = json.loads(line)
        if not r.get("ok", False):
            raise PCSX2Error(f"{cmd} failed: {r}")
        return r

    # ---- state
    def status(self) -> dict:
        return self.call("status")["data"]

    def pause(self):
        # 'pause' can pause the VM but never answer (seen when the EE spins in the VIF1_STAT wait loop at
        # 0x101740). Send it with a short timeout; if no reply, reconnect and confirm via 'status'.
        self.sock.settimeout(3.0)
        try:
            self._call("pause")
            return
        except (TimeoutError, socket.timeout, ConnectionError):
            pass
        finally:
            try:
                self.sock.settimeout(self.timeout)
            except OSError:
                pass
        self.close(); time.sleep(0.3); self._open(); self.reconnects += 1
        if not self.wait_paused(5):
            self._call("pause")

    def resume(self):
        self.call("resume")

    def is_paused(self) -> bool:
        return bool(self.status()["paused"])

    def pc(self) -> int:
        return int(self.status()["pc"], 16)

    def wait_paused(self, timeout: float) -> bool:
        end = time.time() + timeout
        while time.time() < end:
            if self.is_paused():
                return True
            time.sleep(0.005)
        return False

    # ---- memory
    def read(self, addr: int, n: int) -> bytes:
        out = b""
        while n > 0:
            k = min(n, 32768)
            out += bytes.fromhex(self.call("read_memory", address=f"0x{addr:X}", length=k)["hex"])
            addr, n = addr + k, n - k
        return out

    def write(self, addr: int, data: bytes):
        for off in range(0, len(data), 2048):
            self.call("write_memory", address=f"0x{addr + off:X}", data=data[off:off + 2048].hex())

    # ---- registers (category 0=GPR 2=FPR; value = 128-bit hex string, big-endian word order as the server prints it)
    def regs(self, category: int) -> list[int]:
        d = self.call("read_registers", category=category)["data"]
        cat = next(v for k, v in d.items() if isinstance(v, dict) and "regs" in v and _is_cat(k, category))
        return [int(r["value"], 16) for r in cat["regs"]]

    def write_reg(self, category: int, index: int, value: int):
        self.call("write_register", category=category, index=index, value=f"0x{value:032X}")

    def set_pc(self, addr: int):
        self.call("set_pc", value=f"0x{addr:X}")

    # ---- breakpoints
    def bp_set(self, addr: int, temporary=True, condition: str | None = None):
        kw = {"condition": condition} if condition else {}
        self.call("set_breakpoint", address=f"0x{addr:X}", temporary=temporary, **kw)

    # ---- doorbell (see DOORBELL)
    def doorbell_install(self, addr: int):
        """Call while paused. `addr` must run every frame (drive.py uses its scePadRead stub)."""
        self.write(DOORBELL, bytes(4))
        self.bp_set(addr, temporary=False, condition=f"[0x{DOORBELL:X}]!=0")
        self.doorbell_addr = addr

    def ring(self, on: bool = True):
        self.write(DOORBELL, (1 if on else 0).to_bytes(4, "little"))

    def safe_pause(self, timeout: float = 10.0) -> bool:
        """Pause at the next doorbell hit (or any other breakpoint). Never sends 'pause'. Returns paused."""
        if self.is_paused():
            return True
        self.ring(True)
        try:
            return self.wait_paused(timeout)
        finally:
            self.ring(False)

    def bp_remove(self, addr: int):
        try:
            self.call("remove_breakpoint", address=f"0x{addr:X}")
        except PCSX2Error:
            pass


_CAT_NAMES = {0: "GPR", 1: "CP0", 2: "FPR", 3: "FCR", 4: "VU0F", 5: "VU0I", 6: "GSPRIV"}


def _is_cat(key: str, category: int) -> bool:
    return key.upper().startswith(_CAT_NAMES[category])
