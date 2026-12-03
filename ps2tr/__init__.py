"""PS2 (R5900) -> readable C translation & verification toolkit."""
from __future__ import annotations

import json
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def load_config() -> dict:
    cfg_path = ROOT / "config.toml"
    if not cfg_path.exists():
        raise FileNotFoundError(
            f"Missing {cfg_path}. Copy config.example.toml to config.toml and fill in your local paths."
        )
    with open(cfg_path, "rb") as f:
        cfg = tomllib.load(f)
    for k in ("work", "memory", "src"):
        if k in cfg.get("paths", {}):
            cfg["paths"][k] = ROOT / cfg["paths"][k]
    return cfg


def load_opt_levels() -> dict[str, str]:
    """Return {ADDR8_UPPER: opt_flag} from symbols/opt_levels.json (with fallback to work/<ADDR>/last_diff.txt)."""
    opt_path = ROOT / "symbols" / "opt_levels.json"
    if opt_path.exists():
        data = json.loads(opt_path.read_text("utf-8"))
        return {k.upper(): v for k, v in data.items()}
    opts: dict[str, str] = {}
    work = ROOT / "work"
    if work.exists():
        for d in work.iterdir():
            if d.is_dir() and len(d.name) == 8:
                p = d / "last_diff.txt"
                if p.exists():
                    first = p.read_text("utf-8", errors="ignore").splitlines()[:1]
                    if first and first[0].startswith("best opt: "):
                        opts[d.name.upper()] = first[0].split("best opt: ", 1)[1].strip()
    return opts
