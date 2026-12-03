"""Persistent agent memory: memory/state.json (machine), journal.md (log), NEXT.md (last/next step)."""
import json
import os
import time

from . import load_config

DEFAULT = {
    "phase": "INIT",
    "last_step": "none",
    "next_step": "run `agent.py init` then `agent.py loop`",
    "current": None,          # {"addr": "00100C80", "attempt": 2}
    "functions": {},          # key -> {name,status,best_score,attempts,signature,notes}
    "learned": [],            # global lessons (compiler flag quirks, idioms, struct layouts)
    "structs": {},            # name -> C definition text shared across functions
}


class Memory:
    def __init__(self):
        self.dir = load_config()["paths"]["memory"]
        self.dir.mkdir(parents=True, exist_ok=True)
        self.path = self.dir / "state.json"
        self.s = self._read_disk()
        self._snap = json.loads(json.dumps(self.s))  # what we loaded; save() writes back only our changes

    def _read_disk(self) -> dict:
        return json.loads(self.path.read_text("utf-8")) if self.path.exists() else json.loads(json.dumps(DEFAULT))

    def _lock(self, timeout: float = 60.0) -> str:
        lock = str(self.path) + ".lock"
        t0 = time.time()
        while True:
            try:
                os.close(os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY))
                return lock
            except FileExistsError:
                if time.time() - t0 > timeout:  # stale lock from a killed process
                    try:
                        os.remove(lock)
                    except OSError:
                        pass
                    t0 = time.time()
                time.sleep(0.05)

    def save(self):
        """Merge-on-save so several processes (parallel agents running `agent.py check`) don't lose updates:
        re-read the file under a lock and apply only the keys this process changed since it loaded."""
        lock = self._lock()
        try:
            disk = self._read_disk()
            for k, v in self.s["functions"].items():
                if self._snap["functions"].get(k) != v:
                    disk["functions"][k] = v
            for k in ("phase", "last_step", "next_step", "current"):
                if self.s.get(k) != self._snap.get(k):
                    disk[k] = self.s.get(k)
            for x in self.s.get("learned", []):
                if x not in disk.setdefault("learned", []):
                    disk["learned"].append(x)
            for k, v in self.s.get("structs", {}).items():
                if self._snap.get("structs", {}).get(k) != v:
                    disk.setdefault("structs", {})[k] = v
            tmp = self.path.with_suffix(f".{os.getpid()}.tmp")
            tmp.write_text(json.dumps(disk, indent=1), "utf-8")
            for _ in range(50):  # Windows: os.replace can transiently fail if a reader has the file open
                try:
                    os.replace(tmp, self.path)
                    break
                except PermissionError:
                    time.sleep(0.05)
            self.s = disk
            self._snap = json.loads(json.dumps(disk))
            self._write_next()
        finally:
            os.remove(lock)

    def log(self, msg: str):
        stamp = time.strftime("%Y-%m-%d %H:%M:%S")
        with open(self.dir / "journal.md", "a", encoding="utf-8") as f:
            f.write(f"- `{stamp}` {msg}\n")

    def step(self, last: str, next_: str, phase: str | None = None):
        self.s["last_step"], self.s["next_step"] = last, next_
        if phase:
            self.s["phase"] = phase
        self.log(last)
        self.save()

    def fn(self, key: str) -> dict:
        return self.s["functions"].setdefault(
            key, {"name": "", "status": "todo", "best_score": 0.0, "attempts": 0, "signature": "", "notes": []})

    def counts(self):
        c = {}
        for f in self.s["functions"].values():
            c[f["status"]] = c.get(f["status"], 0) + 1
        return c

    def _write_next(self):
        s = self.s
        lines = ["# AGENT MEMORY — read this first", "",
                 f"- **Phase:** {s['phase']}", f"- **Last step:** {s['last_step']}",
                 f"- **Next step:** {s['next_step']}", f"- **Current:** {s['current']}",
                 f"- **Counts:** {self.counts()}", "", "## Learned lessons"]
        lines += [f"- {x}" for x in s["learned"]] or ["- (none yet)"]
        (self.dir / "NEXT.md").write_text("\n".join(lines) + "\n", "utf-8")
