"""Optional C++ fast interpreter backend (ps2tr/r5900_fast.dll) loaded via ctypes.

Provides 100% bit-exact equivalence with ps2tr/r5900.py + ps2tr/vu0.py at ~50-200x higher speed.
Automatically supports normal Memory, TrackMemory (difftest vary), coverage PC sets, and _Tracer (difftest tree).
Set PS2TR_PY_ONLY=1 in the environment to force the pure-Python reference interpreter.
Also native: Memory.fetch (difftest live capture pulls pages from PCSX2 through a callback) and the IPU/DMA model
(ps2tr/ipu_native.h, a port of ps2tr/ipu.py); PS2TR_IPU_PY=1 keeps the Python IPU (called back per register access).
"""
from __future__ import annotations

import ctypes
import os
import shutil
import subprocess
from pathlib import Path

_DIR = Path(__file__).resolve().parent
_CPP = _DIR / "r5900_fast.cpp"
_SRCS = (_CPP, _DIR / "ipu_native.h", _DIR / "ipu_tables.h")   # rebuild when any is newer than the DLL
_DLL = _DIR / ("r5900_fast.dll" if os.name == "nt" else "r5900_fast.so")


class _FastEvent(ctypes.Structure):
    _fields_ = [
        ("kind", ctypes.c_uint32),
        ("a", ctypes.c_uint32),
        ("b", ctypes.c_uint32),
        ("c", ctypes.c_uint32),
        ("d", ctypes.c_uint32),
        ("e", ctypes.c_uint32),
        ("v_lo", ctypes.c_uint64),
        ("v_hi", ctypes.c_uint64),
    ]


class _WriteRun(ctypes.Structure):
    _fields_ = [("addr", ctypes.c_uint32), ("len", ctypes.c_uint32)]


class _ReadRec(ctypes.Structure):
    _fields_ = [
        ("addr", ctypes.c_uint32),
        ("width", ctypes.c_uint8),
        ("mine", ctypes.c_uint8),
        ("pad", ctypes.c_uint16),
    ]


class _IoEntry(ctypes.Structure):
    _fields_ = [
        ("addr", ctypes.c_uint32),
        ("pad", ctypes.c_uint32),
        ("val_lo", ctypes.c_uint64),
        ("val_hi", ctypes.c_uint64),
    ]


class _TraceEntryIn(ctypes.Structure):
    _fields_ = [
        ("pc", ctypes.c_uint32),
        ("func_id", ctypes.c_int32),
        ("is_entry", ctypes.c_uint8),
        ("pad", ctypes.c_uint8 * 3),
    ]


class _TraceEventOut(ctypes.Structure):
    _fields_ = [
        ("func_id", ctypes.c_int32),
        ("site", ctypes.c_uint32),
        ("args", ctypes.c_uint32 * 4),
        ("has_args", ctypes.c_uint8),
        ("is_stk", ctypes.c_uint8 * 4),
        ("pad", ctypes.c_uint8 * 3),
    ]


_DEV_READ_CB = ctypes.CFUNCTYPE(
    ctypes.c_int32, ctypes.c_uint32, ctypes.c_uint32,
    ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64),
)
_DEV_WRITE_CB = ctypes.CFUNCTYPE(
    ctypes.c_int32, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
    ctypes.c_uint64, ctypes.c_uint64,
)


_FETCH_CB = ctypes.CFUNCTYPE(ctypes.c_int32, ctypes.c_uint32)


class _IpuStateIO(ctypes.Structure):
    _fields_ = [
        ("data", ctypes.c_uint64), ("ctrl", ctypes.c_uint64), ("cmd_word", ctypes.c_uint64), ("dstat", ctypes.c_uint64),
        ("d3", ctypes.c_uint64 * 3), ("d4", ctypes.c_uint64 * 4),
        ("spr8", ctypes.c_uint64 * 5), ("spr9", ctypes.c_uint64 * 5),
        ("pending", ctypes.c_int64), ("bit", ctypes.c_int64),
        ("dc_pred", ctypes.c_int64 * 3),
        ("iq", ctypes.c_int32 * 128), ("vq", ctypes.c_int32 * 16),
        ("th0", ctypes.c_uint32), ("th1", ctypes.c_uint32), ("d4_end", ctypes.c_uint32),
        ("buf_len", ctypes.c_uint32), ("out_len", ctypes.c_uint32), ("log_len", ctypes.c_uint32),
    ]


# order of the 22 captured I/O registers handed to the native IPU (ipu_native.h IPU_HW_ORDER)
IPU_HW_ORDER = [0x10002000, 0x10002010, 0x10002020, 0x10002030,
                0x1000B000, 0x1000B010, 0x1000B020,
                0x1000B400, 0x1000B410, 0x1000B420, 0x1000B430,
                0x1000E010,
                0x1000D000, 0x1000D010, 0x1000D020, 0x1000D030, 0x1000D080,
                0x1000D400, 0x1000D410, 0x1000D420, 0x1000D430, 0x1000D480]


class _FastState(ctypes.Structure):
    _fields_ = [
        ("gpr", ctypes.c_uint64 * 64),
        ("hi", ctypes.c_uint64 * 2),
        ("lo", ctypes.c_uint64 * 2),
        ("fpr", ctypes.c_uint32 * 32),
        ("fcr31", ctypes.c_uint32),
        ("fpu_acc", ctypes.c_uint32),
        ("sa", ctypes.c_uint32),
        ("pc", ctypes.c_uint32),
        ("entry", ctypes.c_uint32),
        ("icount", ctypes.c_uint64),
        ("max_insns", ctypes.c_uint64),

        ("vf", ctypes.c_uint32 * 128),
        ("vi", ctypes.c_uint32 * 32),
        ("vu_acc", ctypes.c_uint32 * 4),
        ("vu_q", ctypes.c_uint32),
        ("vu_mac", ctypes.c_uint32),
        ("vu_statusflag", ctypes.c_uint32),
        ("vu_clipflag", ctypes.c_uint32),
        ("pad0", ctypes.c_uint32),
        ("vu_cycle", ctypes.c_uint64),
        ("vu_icount", ctypes.c_uint64),

        ("ram", ctypes.POINTER(ctypes.c_uint8)),
        ("ram_size", ctypes.c_uint32),
        ("extra_count", ctypes.c_uint32),
        ("spr", ctypes.POINTER(ctypes.c_uint8)),
        ("vu_micro", ctypes.POINTER(ctypes.c_uint8)),
        ("vu_data", ctypes.POINTER(ctypes.c_uint8)),
        ("extra_ptr", ctypes.POINTER(ctypes.c_uint8) * 16),
        ("extra_base", ctypes.c_uint32 * 16),
        ("extra_len", ctypes.c_uint32 * 16),

        ("present_map", ctypes.POINTER(ctypes.c_uint8)),
        ("missing_map", ctypes.POINTER(ctypes.c_uint8)),

        ("io_in", ctypes.POINTER(_IoEntry)),
        ("io_in_count", ctypes.c_uint32),

        ("dev_read_cb", _DEV_READ_CB),
        ("dev_write_cb", _DEV_WRITE_CB),
        ("abort_on_ipu", ctypes.c_uint8),
        ("pad_ipu", ctypes.c_uint8 * 7),

        ("strict_align", ctypes.c_uint8),
        ("track_reads", ctypes.c_uint8),
        ("trace_mode", ctypes.c_uint8),
        ("pad1", ctypes.c_uint8),
        ("own_lo", ctypes.c_uint32),
        ("own_hi", ctypes.c_uint32),

        ("trace_entries", ctypes.POINTER(_TraceEntryIn)),
        ("trace_entry_count", ctypes.c_uint32),
        ("tracer_sp0", ctypes.c_uint32),
        ("tracer_ring_cap", ctypes.c_uint32),
        ("tracer_p1", ctypes.c_uint32),
        ("tracer_p2", ctypes.c_uint32),
        ("tracer_last_func_id", ctypes.c_int32),
        ("tracer_n", ctypes.c_int64),
        ("tracer_last_n", ctypes.c_int64),

        ("status", ctypes.c_int32),
        ("write_run_count", ctypes.c_uint32),
        ("write_runs", ctypes.POINTER(_WriteRun)),
        ("event_count", ctypes.c_uint32),
        ("events", ctypes.POINTER(_FastEvent)),
        ("io_out_count", ctypes.c_uint32),
        ("io_out", ctypes.POINTER(_IoEntry)),
        ("read_rec_count", ctypes.c_uint32),
        ("read_recs", ctypes.POINTER(_ReadRec)),
        ("pc_set_count", ctypes.c_uint32),
        ("pc_set_out", ctypes.POINTER(ctypes.c_uint32)),
        ("tracer_event_count", ctypes.c_uint32),
        ("tracer_events_out", ctypes.POINTER(_TraceEventOut)),
        ("tracer_ring_count", ctypes.c_uint32),
        ("tracer_ring_out", ctypes.POINTER(ctypes.c_uint32)),
        ("err_msg", ctypes.c_char * 256),
        # appended fields (r5900_fast.cpp FastState)
        ("fetch_cb", _FETCH_CB),
        ("ipu_native", ctypes.c_void_p),
        ("ipu_hw", ctypes.POINTER(ctypes.c_uint64)),
    ]


_LIB = None
_TRIED_LOAD = False
_TRACER_CACHE: dict[int, tuple[object, object, list[str], dict[str, int]]] = {}


def _stale() -> bool:
    if not _DLL.exists():
        return True
    t = _DLL.stat().st_mtime
    return any(p.exists() and p.stat().st_mtime > t for p in _SRCS)


def build_dll(force: bool = False) -> Path:
    if not force and not _stale():
        return _DLL
    cxx = shutil.which("g++") or (
        r"C:\ProgramData\mingw64\mingw64\bin\g++.exe"
        if Path(r"C:\ProgramData\mingw64\mingw64\bin\g++.exe").exists() else None
    )
    if not cxx:
        raise RuntimeError("g++ not found; cannot build r5900_fast")
    cmd = [
        cxx, "-O3", "-shared", "-std=c++17",
        "-fno-strict-aliasing", "-ffp-contract=off", "-frounding-math", "-msse2",
    ]
    if os.name == "nt":
        cmd += ["-static"]
    else:
        cmd += ["-fPIC"]
    # build to a private temp name, then swap in (parallel pool workers may race here;
    # on Windows the swap fails if another process already has the old DLL loaded)
    tmp = _DLL.with_name(f"{_DLL.stem}.{os.getpid()}.tmp{_DLL.suffix}")
    cmd += ["-o", str(tmp), str(_CPP)]
    try:
        subprocess.run(cmd, check=True)
        os.replace(tmp, _DLL)
    finally:
        tmp.unlink(missing_ok=True)
    return _DLL


def _load_lib():
    global _LIB, _TRIED_LOAD
    if _TRIED_LOAD:
        return _LIB
    _TRIED_LOAD = True
    if _stale():
        try:
            build_dll()
        except Exception as e:
            if not _DLL.exists():
                return None
            import sys
            print(f"[r5900_fast] WARNING: {_CPP.name} is newer than {_DLL.name} and rebuild failed "
                  f"({e}); using the STALE DLL. Rebuild: python -c \"from ps2tr.r5900_fast import "
                  f"build_dll; build_dll(True)\"", file=sys.stderr)
    try:
        lib = ctypes.CDLL(str(_DLL))
        lib.r5900_run.argtypes = [ctypes.POINTER(_FastState)]
        lib.r5900_run.restype = ctypes.c_int32
        lib.r5900_ctx_create.argtypes = []
        lib.r5900_ctx_create.restype = ctypes.c_void_p
        lib.r5900_ctx_destroy.argtypes = [ctypes.c_void_p]
        lib.r5900_ctx_destroy.restype = None
        lib.r5900_ctx_set_text.argtypes = [
            ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint8), ctypes.c_uint32,
        ]
        lib.r5900_ctx_set_text.restype = None
        lib.r5900_ctx_load_sample.argtypes = [
            ctypes.c_void_p,
            ctypes.POINTER(ctypes.c_uint8), ctypes.c_uint32,
            ctypes.POINTER(ctypes.c_uint32), ctypes.c_uint32,
            ctypes.POINTER(ctypes.c_uint8),
            ctypes.POINTER(ctypes.c_uint8),
            ctypes.POINTER(ctypes.c_uint8),
            ctypes.POINTER(_CtxBaseRegs),
        ]
        lib.r5900_ctx_load_sample.restype = None
        lib.r5900_ctx_set_c_segs.argtypes = [
            ctypes.c_void_p, ctypes.c_uint32,
            ctypes.POINTER(ctypes.c_uint32),
            ctypes.POINTER(ctypes.POINTER(ctypes.c_uint8)),
            ctypes.POINTER(ctypes.c_uint32),
        ]
        lib.r5900_ctx_set_c_segs.restype = None
        lib.r5900_ctx_replay_pair.argtypes = [
            ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
            ctypes.c_uint64, ctypes.c_uint8, ctypes.POINTER(_CtxPairResult),
        ]
        lib.r5900_ctx_replay_pair.restype = None
        lib.r5900_ctx_vary_base.argtypes = [
            ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
            ctypes.c_uint64, ctypes.c_uint8, ctypes.c_uint8, ctypes.POINTER(_CtxPairResult),
        ]
        lib.r5900_ctx_vary_base.restype = None
        lib.r5900_ctx_vary_case.argtypes = [
            ctypes.c_void_p, ctypes.POINTER(_CtxMutation), ctypes.c_uint32,
            ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32,
            ctypes.c_uint64, ctypes.c_uint8, ctypes.c_uint8, ctypes.c_uint8,
            ctypes.POINTER(_CtxPairResult),
        ]
        lib.r5900_ctx_vary_case.restype = None
        lib.r5900_ctx_read_base.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32]
        lib.r5900_ctx_read_base.restype = ctypes.c_uint64
        lib.r5900_ctx_get_cov.argtypes = [
            ctypes.c_void_p, ctypes.c_uint8, ctypes.POINTER(ctypes.c_uint32), ctypes.c_uint32,
        ]
        lib.r5900_ctx_get_cov.restype = ctypes.c_uint32
        lib.r5900_ctx_set_hw.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64), ctypes.c_uint32]
        lib.r5900_ctx_set_hw.restype = None
        lib.r5900_ipu_set_idct_table.argtypes = [ctypes.POINTER(ctypes.c_double)]
        lib.r5900_ipu_set_idct_table.restype = None
        lib.r5900_ipu_ready.argtypes = []
        lib.r5900_ipu_ready.restype = ctypes.c_int32
        lib.r5900_ipu_create.argtypes = []
        lib.r5900_ipu_create.restype = ctypes.c_void_p
        lib.r5900_ipu_destroy.argtypes = [ctypes.c_void_p]
        lib.r5900_ipu_destroy.restype = None
        lib.r5900_ipu_set.argtypes = [ctypes.c_void_p, ctypes.POINTER(_IpuStateIO), ctypes.c_char_p, ctypes.c_char_p]
        lib.r5900_ipu_set.restype = None
        lib.r5900_ipu_get.argtypes = [ctypes.c_void_p, ctypes.POINTER(_IpuStateIO)]
        lib.r5900_ipu_get.restype = None
        lib.r5900_ipu_get_data.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p]
        lib.r5900_ipu_get_data.restype = None
        # the IDCT basis comes from THIS Python's math.cos (ps2tr/ipu.py _C): no libm differences possible
        from . import ipu as _ipu
        tbl = (ctypes.c_double * 64)(*[_ipu._C[x][u] for x in range(8) for u in range(8)])
        lib.r5900_ipu_set_idct_table(tbl)
        _LIB = lib
    except Exception:
        _LIB = None
    return _LIB


def _compile_tracer_entries(entries: dict):
    key = id(entries)
    cached = _TRACER_CACHE.get(key)
    if cached is not None and cached[0] is entries:
        return cached[1], cached[2], cached[3]
    names: list[str] = []
    name_to_id: dict[str, int] = {}
    arr = (_TraceEntryIn * len(entries))()
    for i, (pc, (name, kind)) in enumerate(entries.items()):
        fid = name_to_id.get(name)
        if fid is None:
            fid = len(names)
            name_to_id[name] = fid
            names.append(name)
        arr[i].pc = pc & 0xFFFFFFFF
        arr[i].func_id = fid
        arr[i].is_entry = 1 if kind == "e" else 0
    if len(_TRACER_CACHE) >= 4:
        _TRACER_CACHE.clear()
    _TRACER_CACHE[key] = (entries, arr, names, name_to_id)
    return arr, names, name_to_id


class _CtxMutation(ctypes.Structure):
    _fields_ = [
        ("kind", ctypes.c_uint8),
        ("width", ctypes.c_uint8),
        ("reg", ctypes.c_uint16),
        ("addr", ctypes.c_uint32),
        ("val", ctypes.c_uint64),
    ]


class _CtxPairResult(ctypes.Structure):
    _fields_ = [
        ("verdict", ctypes.c_int32),
        ("orig_v0_32", ctypes.c_uint32),
        ("c_v0_32", ctypes.c_uint32),
        ("orig_written", ctypes.c_uint32),
        ("orig_events", ctypes.c_uint32),
        ("orig_icount", ctypes.c_uint64),
        ("c_icount", ctypes.c_uint64),
        ("has_new_cov", ctypes.c_uint8),
        ("is_same", ctypes.c_uint8),
        ("pad", ctypes.c_uint16),
        ("read_rec_count", ctypes.c_uint32),
        ("read_recs", ctypes.POINTER(_ReadRec)),
    ]


class _CtxBaseRegs(ctypes.Structure):
    _fields_ = [
        ("gpr", ctypes.c_uint64 * 64),
        ("hi", ctypes.c_uint64 * 2),
        ("lo", ctypes.c_uint64 * 2),
        ("fpr", ctypes.c_uint32 * 32),
        ("fcr31", ctypes.c_uint32),
        ("vf", ctypes.c_uint32 * 128),
        ("vi", ctypes.c_uint32 * 32),
        ("vu_acc", ctypes.c_uint32 * 4),
        ("vu_q", ctypes.c_uint32),
        ("vu_mac", ctypes.c_uint32),
        ("vu_statusflag", ctypes.c_uint32),
        ("vu_clipflag", ctypes.c_uint32),
        ("has_hw", ctypes.c_uint32),
    ]


CTX_MATCH = 0
CTX_MISMATCH = 1
CTX_ORIG_ERR = 2
CTX_C_ERR = 3
CTX_NEED_IPU = 4
CTX_REJECTED = 5

RET_KIND_MAP = {"int": 0, "int64": 1, "float": 2, "void": 3}


class FastContext:
    """Persistent C++ worker context with O(dirty_pages) copy-on-write RAM resets and in-C++ comparison."""

    def __init__(self):
        self._lib = _load_lib()
        if self._lib is None:
            raise RuntimeError("r5900_fast DLL not available")
        self._ptr = self._lib.r5900_ctx_create()

    def __del__(self):
        ptr = getattr(self, "_ptr", None)
        if ptr and getattr(self, "_lib", None):
            self._lib.r5900_ctx_destroy(ptr)
            self._ptr = None

    def set_text(self, lo: int, blob: bytes):
        arr = (ctypes.c_uint8 * len(blob)).from_buffer_copy(blob)
        self._lib.r5900_ctx_set_text(self._ptr, lo & 0xFFFFFFFF, arr, len(blob))

    def set_c_segs(self, segs: dict[int, bytes]):
        n = len(segs)
        bases = (ctypes.c_uint32 * n)()
        ptrs = (ctypes.POINTER(ctypes.c_uint8) * n)()
        lens = (ctypes.c_uint32 * n)()
        pins = []
        for i, (va, data) in enumerate(segs.items()):
            buf = (ctypes.c_uint8 * len(data)).from_buffer_copy(data)
            pins.append(buf)
            bases[i] = va & 0xFFFFFFFF
            ptrs[i] = buf
            lens[i] = len(data)
        self._lib.r5900_ctx_set_c_segs(self._ptr, n, bases, ptrs, lens)

    def load_sample_sparse(self, st: dict, raw_ram: bytes, spr: bytes):
        """Load sample registers + sparse RAM pages (or full 32 MB) directly into C++ base_ram & work_ram."""
        M32, M64, M128 = 0xFFFFFFFF, (1 << 64) - 1, (1 << 128) - 1
        regs = _CtxBaseRegs()
        g = [v & M128 for v in st["gpr"]]
        for i in range(min(32, len(g))):
            regs.gpr[i * 2] = g[i] & M64
            regs.gpr[i * 2 + 1] = (g[i] >> 64) & M64
        regs.gpr[0] = regs.gpr[1] = 0
        if len(g) >= 35:
            regs.hi[0], regs.hi[1] = g[33] & M64, (g[33] >> 64) & M64
            regs.lo[0], regs.lo[1] = g[34] & M64, (g[34] >> 64) & M64
        elif len(g) == 34:
            regs.hi[0], regs.hi[1] = g[32] & M64, (g[32] >> 64) & M64
            regs.lo[0], regs.lo[1] = g[33] & M64, (g[33] >> 64) & M64
        for i, v in enumerate(st["fpr"][:32]):
            regs.fpr[i] = v & M32
        if st.get("fcr") and len(st["fcr"]) > 31:
            regs.fcr31 = st["fcr"][31] & M32
        regs.vf[3] = 0x3F800000
        if st.get("vu0f"):
            for i, v in enumerate(st["vu0f"][:32]):
                b = i * 4
                regs.vf[b] = v & M32
                regs.vf[b + 1] = (v >> 32) & M32
                regs.vf[b + 2] = (v >> 64) & M32
                regs.vf[b + 3] = (v >> 96) & M32
            regs.vf[0] = regs.vf[1] = regs.vf[2] = 0
            regs.vf[3] = 0x3F800000
            if len(st["vu0f"]) > 32:
                acc = st["vu0f"][32]
                for k in range(4):
                    regs.vu_acc[k] = (acc >> (32 * k)) & M32
        regs.vi[20] = 0x3F800000
        regs.vi[22] = 0x3F800000
        regs.vu_q = 0x3F800000
        if st.get("vu0i"):
            for i, v in enumerate(st["vu0i"][:32]):
                regs.vi[i] = v & M32
            regs.vi[0] = 0
            regs.vi[20] = (regs.vi[20] & 0x7FFFFF) | 0x3F800000
            if len(st["vu0i"]) > 22:
                regs.vu_q = regs.vi[22] = st["vu0i"][22] & M32
            regs.vu_statusflag = regs.vi[16] & 0xFFF
            regs.vu_mac = regs.vi[17] & 0xFFFF
            regs.vu_clipflag = regs.vi[18] & 0xFFFFFF
        regs.has_hw = 1 if st.get("hw") else 0
        if regs.has_hw:
            hw = {int(k, 16): int(v) for k, v in st["hw"].items()}
            vals = (ctypes.c_uint64 * len(IPU_HW_ORDER))(*[hw.get(a, 0) & 0xFFFFFFFFFFFFFFFF for a in IPU_HW_ORDER])
            self._lib.r5900_ctx_set_hw(self._ptr, vals, 1 if native_ipu_enabled() else 0)

        raw_ptr = ctypes.cast(ctypes.c_char_p(raw_ram), ctypes.POINTER(ctypes.c_uint8))
        spr_ptr = ctypes.cast(ctypes.c_char_p(spr), ctypes.POINTER(ctypes.c_uint8))
        pages = st.get("page_list")
        if pages is not None:
            pg_arr = (ctypes.c_uint32 * len(pages))(*pages)
            npages = len(pages)
        else:
            pg_arr = None
            npages = 0
        mic_b = bytes.fromhex(st["vu0_micro"]) if st.get("vu0_micro") else None
        dat_b = bytes.fromhex(st["vu0_data"]) if st.get("vu0_data") else None
        mic_ptr = ctypes.cast(ctypes.c_char_p(mic_b), ctypes.POINTER(ctypes.c_uint8)) if mic_b and len(mic_b) == 0x1000 else None
        dat_ptr = ctypes.cast(ctypes.c_char_p(dat_b), ctypes.POINTER(ctypes.c_uint8)) if dat_b and len(dat_b) == 0x1000 else None
        self._lib.r5900_ctx_load_sample(
            self._ptr, raw_ptr, len(raw_ram), pg_arr, npages, spr_ptr, mic_ptr, dat_ptr, ctypes.byref(regs),
        )

    def replay_pair(self, orig_entry: int, c_entry: int, ret_kind: str, max_insns: int, strict_align: bool = True):
        res = _CtxPairResult()
        self._lib.r5900_ctx_replay_pair(
            self._ptr, orig_entry & 0xFFFFFFFF, c_entry & 0xFFFFFFFF,
            RET_KIND_MAP.get(ret_kind, 0), max_insns, 1 if strict_align else 0, ctypes.byref(res),
        )
        return res

    def vary_base(self, orig_entry: int, f_lo: int, f_hi: int, max_insns: int,
                  strict_align: bool = True, reset_cov: bool = False):
        res = _CtxPairResult()
        self._lib.r5900_ctx_vary_base(
            self._ptr, orig_entry & 0xFFFFFFFF, f_lo & 0xFFFFFFFF, f_hi & 0xFFFFFFFF,
            max_insns, 1 if strict_align else 0, 1 if reset_cov else 0, ctypes.byref(res),
        )
        reads: dict[int, list] = {}
        if res.verdict == CTX_MATCH and res.read_rec_count:
            rptr = res.read_recs
            for i in range(res.read_rec_count):
                r = rptr[i]
                reads[r.addr] = [r.width, bool(r.mine)]
        return res, reads

    def vary_case(self, muts: list[tuple], orig_entry: int, c_entry: int, ret_kind: str,
                  max_insns: int, strict_align: bool = True, strict_missing: bool = False, run_c: bool = True):
        n = len(muts)
        arr = (_CtxMutation * n)() if n else None
        for i, mu in enumerate(muts):
            if mu[0] == "m":
                arr[i].kind = 0
                arr[i].addr = mu[1] & 0xFFFFFFFF
                arr[i].width = mu[2]
                arr[i].val = mu[4] & 0xFFFFFFFFFFFFFFFF
            elif mu[0] == "r":
                arr[i].kind = 1
                arr[i].reg = mu[1]
                arr[i].val = mu[3] & 0xFFFFFFFF
            else:
                arr[i].kind = 2
                arr[i].reg = mu[1]
                arr[i].val = mu[3] & 0xFFFFFFFF
        res = _CtxPairResult()
        self._lib.r5900_ctx_vary_case(
            self._ptr, arr, n, orig_entry & 0xFFFFFFFF, c_entry & 0xFFFFFFFF,
            RET_KIND_MAP.get(ret_kind, 0), max_insns,
            1 if strict_align else 0, 1 if strict_missing else 0, 1 if run_c else 0,
            ctypes.byref(res),
        )
        return res

    def read_base(self, addr: int, width: int) -> int:
        return int(self._lib.r5900_ctx_read_base(self._ptr, addr & 0xFFFFFFFF, width))

    def get_cov(self, which_all: bool = True) -> set[int]:
        n = self._lib.r5900_ctx_get_cov(self._ptr, 1 if which_all else 0, None, 0)
        if not n:
            return set()
        buf = (ctypes.c_uint32 * n)()
        self._lib.r5900_ctx_get_cov(self._ptr, 1 if which_all else 0, buf, n)
        return {buf[i] for i in range(n)}


def native_ipu_enabled() -> bool:
    return os.environ.get("PS2TR_IPU_PY") != "1"


def _is_model_ipu(dev) -> bool:
    t = type(dev)
    return t.__name__ == "IPU" and t.__module__ == "ps2tr.ipu"


def _ipu_push(lib, dev):
    """Copy a Python ps2tr.ipu.IPU into a new native model; returns its handle."""
    M64 = (1 << 64) - 1
    io = _IpuStateIO()
    io.data, io.ctrl, io.cmd_word, io.dstat = dev.data & M64, dev.ctrl & M64, dev.cmd_word & M64, dev.dstat & M64
    for i in range(3):
        io.d3[i] = dev.d3[i] & M64
    for i in range(4):
        io.d4[i] = dev.d4[i] & M64
    for i in range(5):
        io.spr8[i] = dev.spr_ch[0x1000D000][i] & M64
        io.spr9[i] = dev.spr_ch[0x1000D400][i] & M64
    io.pending = -1 if dev.pending is None else dev.pending
    io.bit = dev.bit
    for i in range(3):
        io.dc_pred[i] = dev.dc_pred[i]
    for t in range(2):
        for k in range(64):
            io.iq[t * 64 + k] = dev.iq[t][k]
    for k in range(16):
        io.vq[k] = dev.vq[k]
    io.th0, io.th1 = dev.th
    io.d4_end = 1 if dev.d4_end else 0
    buf, out = bytes(dev.buf), bytes(dev.out)
    io.buf_len, io.out_len = len(buf), len(out)
    ptr = lib.r5900_ipu_create()
    lib.r5900_ipu_set(ptr, ctypes.byref(io), buf, out)
    return ptr


def _ipu_pull(lib, ptr, dev):
    """Copy the native model's state back into the Python ps2tr.ipu.IPU (and append its command log)."""
    io = _IpuStateIO()
    lib.r5900_ipu_get(ptr, ctypes.byref(io))
    buf = (ctypes.c_uint8 * max(1, io.buf_len))()
    out = (ctypes.c_uint8 * max(1, io.out_len))()
    log = (ctypes.c_int64 * max(1, io.log_len))()
    lib.r5900_ipu_get_data(ptr, buf, out, log)
    dev.data, dev.ctrl, dev.cmd_word, dev.dstat = io.data, io.ctrl, io.cmd_word, io.dstat
    dev.d3 = [io.d3[i] for i in range(3)]
    dev.d4 = [io.d4[i] for i in range(4)]
    dev.spr_ch = {0x1000D000: [io.spr8[i] for i in range(5)], 0x1000D400: [io.spr9[i] for i in range(5)]}
    dev.pending = None if io.pending < 0 else io.pending
    dev.bit = io.bit
    dev.dc_pred = [io.dc_pred[i] for i in range(3)]
    dev.iq = [[io.iq[t * 64 + k] for k in range(64)] for t in range(2)]
    dev.vq = [io.vq[k] for k in range(16)]
    dev.th = (io.th0, io.th1)
    dev.d4_end = bool(io.d4_end)
    dev.buf = bytearray(bytes(buf)[:io.buf_len])
    dev.out = bytearray(bytes(out)[:io.out_len])
    for i in range(0, io.log_len, 2):
        dev.log.append((log[i], None if log[i + 1] < 0 else log[i + 1]))


def run_fast(m, entry: int, max_insns: int) -> bool:
    """Attempt to execute Machine.call() using the C++ fast backend.
    Returns True if executed natively, False if caller should fall back to pure Python."""
    if os.environ.get("PS2TR_PY_ONLY") == "1":
        return False
    mem = m.mem
    if m.hooks:
        return False
    # Check Memory type (standard Memory or TrackMemory only)
    from .r5900 import Budget, Memory, Unsupported, f_from_bits, f_to_bits, M32, M64, sx32
    is_track = hasattr(mem, "reads") and hasattr(mem, "own")
    if type(mem) is not Memory and not is_track:
        return False
    tr = m.trace
    if tr is None:
        trace_mode = 0
    elif isinstance(tr, set):
        trace_mode = 1
    elif hasattr(tr, "entries") and hasattr(tr, "ring") and hasattr(tr, "events") and hasattr(tr, "sp0"):
        trace_mode = 2
    else:
        return False
    lib = _load_lib()
    if lib is None:
        return False

    # Collect extra regions (excluding VU0 micro/data which have dedicated pointers)
    vu = m.vu
    extras = []
    for base, buf in mem.extra:
        if buf is vu.micro or buf is vu.data:
            continue
        extras.append((base, buf))
    if len(extras) > 16:
        return False

    st = _FastState()
    pins = []  # keep ctypes buffer views alive across the FFI call

    # Pack registers
    for i in range(32):
        g = m.gpr[i]
        st.gpr[i * 2] = g & M64
        st.gpr[i * 2 + 1] = (g >> 64) & M64
    st.hi[0] = m.hi & M64
    st.hi[1] = (m.hi >> 64) & M64
    st.lo[0] = m.lo & M64
    st.lo[1] = (m.lo >> 64) & M64
    for i in range(32):
        st.fpr[i] = m.fpr[i] & M32
    st.fcr31 = m.fcr31 & M32
    st.fpu_acc = f_to_bits(m.acc)
    st.sa = m.sa & 0xF
    st.pc = m.pc & M32
    st.entry = entry & M32
    st.icount = m.icount
    st.max_insns = max_insns

    # Pack VU0 state
    for i in range(32):
        vf_i = vu.vf[i]
        b = i * 4
        st.vf[b] = vf_i[0] & M32
        st.vf[b + 1] = vf_i[1] & M32
        st.vf[b + 2] = vf_i[2] & M32
        st.vf[b + 3] = vf_i[3] & M32
    for i in range(32):
        st.vi[i] = vu.vi[i] & M32
    for k in range(4):
        st.vu_acc[k] = vu.acc[k] & M32
    st.vu_q = vu.q & M32
    st.vu_mac = vu.mac & 0xFFFF
    st.vu_statusflag = vu.statusflag & 0xFFF
    st.vu_clipflag = vu.clipflag & 0xFFFFFF
    st.vu_cycle = vu.cycle
    st.vu_icount = vu.icount

    # Zero-copy memory bindings
    ram_arr = (ctypes.c_uint8 * len(mem.ram)).from_buffer(mem.ram)
    spr_arr = (ctypes.c_uint8 * len(mem.spr)).from_buffer(mem.spr)
    mic_arr = (ctypes.c_uint8 * len(vu.micro)).from_buffer(vu.micro)
    dat_arr = (ctypes.c_uint8 * len(vu.data)).from_buffer(vu.data)
    pins.extend((ram_arr, spr_arr, mic_arr, dat_arr))
    st.ram = ram_arr
    st.ram_size = len(mem.ram)
    st.spr = spr_arr
    st.vu_micro = mic_arr
    st.vu_data = dat_arr
    st.extra_count = len(extras)
    for i, (base, buf) in enumerate(extras):
        arr = (ctypes.c_uint8 * len(buf)).from_buffer(buf)
        pins.append(arr)
        st.extra_ptr[i] = arr
        st.extra_base[i] = base & M32
        st.extra_len[i] = len(buf)

    pres_arr = miss_arr = None
    if mem.present is not None:
        pres_arr = (ctypes.c_uint8 * 8192)()
        miss_arr = (ctypes.c_uint8 * 8192)()
        for pg in mem.present:
            if 0 <= pg < 8192:
                pres_arr[pg] = 1
        pins.extend((pres_arr, miss_arr))
        st.present_map = pres_arr
        st.missing_map = miss_arr

    if mem.io:
        io_arr = (_IoEntry * len(mem.io))()
        for i, (k, v) in enumerate(mem.io.items()):
            io_arr[i].addr = k & M32
            io_arr[i].val_lo = v & M64
            io_arr[i].val_hi = (v >> 64) & M64
        pins.append(io_arr)
        st.io_in = io_arr
        st.io_in_count = len(mem.io)

    dev_exc = [None]
    if mem.fetch is not None and mem.present is not None:
        fetch = mem.fetch

        def _on_fetch(pg):      # Memory._page with a fetch function
            try:
                data = fetch(pg << 12, 0x1000)
                mem.ram[pg << 12:(pg + 1) << 12] = data
                mem.fetched[pg] = bytes(data)
                mem.present.add(pg)
                return 0
            except Exception as e:
                dev_exc[0] = e
                return 1

        fcb = _FETCH_CB(_on_fetch)
        pins.append(fcb)
        st.fetch_cb = fcb

    ipu_ptr = None
    if mem.dev is not None and native_ipu_enabled() and _is_model_ipu(mem.dev) and lib.r5900_ipu_ready():
        ipu_ptr = _ipu_push(lib, mem.dev)
        st.ipu_native = ipu_ptr
    elif mem.dev is not None:
        dev = mem.dev

        def _on_dev_read(key, n, out_lo, out_hi):
            try:
                v = dev.read(key, n)
                out_lo[0] = v & M64
                out_hi[0] = (v >> 64) & M64
                return 0
            except Exception as e:
                dev_exc[0] = e
                return 1

        def _on_dev_write(is_handled, key, n, vlo, vhi):
            try:
                v = vlo | (vhi << 64)
                if is_handled:
                    dev.write(key, n, v)
                else:
                    dev.other_dma(key, v)
                return 0
            except Exception as e:
                dev_exc[0] = e
                return 1

        rcb = _DEV_READ_CB(_on_dev_read)
        wcb = _DEV_WRITE_CB(_on_dev_write)
        pins.extend((rcb, wcb))
        st.dev_read_cb = rcb
        st.dev_write_cb = wcb

    st.strict_align = 1 if mem.strict_align else 0
    if is_track:
        st.track_reads = 1
        st.own_lo = mem.own[0] & M32
        st.own_hi = mem.own[1] & M32
    st.trace_mode = trace_mode

    tr_names = None
    if trace_mode == 2:
        tr_arr, tr_names, name_to_id = _compile_tracer_entries(tr.entries)
        pins.append(tr_arr)
        st.trace_entries = tr_arr
        st.trace_entry_count = len(tr_arr)
        st.tracer_sp0 = tr.sp0 & M32
        st.tracer_ring_cap = tr.ring.maxlen or 4096
        st.tracer_p1 = tr.p1 & M32
        st.tracer_p2 = tr.p2 & M32
        st.tracer_n = tr.n
        st.tracer_last_n = tr.last_n
        st.tracer_last_func_id = name_to_id.get(tr.events[-1][0], -1) if tr.events else -1

    # Execute natively!
    try:
        status = lib.r5900_run(ctypes.byref(st))
    finally:
        if ipu_ptr is not None:
            _ipu_pull(lib, ipu_ptr, mem.dev)
            lib.r5900_ipu_destroy(ipu_ptr)

    # Unpack registers
    for i in range(32):
        m.gpr[i] = st.gpr[i * 2] | (st.gpr[i * 2 + 1] << 64)
    m.hi = st.hi[0] | (st.hi[1] << 64)
    m.lo = st.lo[0] | (st.lo[1] << 64)
    for i in range(32):
        m.fpr[i] = st.fpr[i]
    m.fcr31 = st.fcr31
    m.acc = f_from_bits(st.fpu_acc)
    m.sa = st.sa
    m.pc = st.pc
    m.icount = st.icount

    # Unpack VU0 state
    for i in range(32):
        b = i * 4
        vu.vf[i] = [st.vf[b], st.vf[b + 1], st.vf[b + 2], st.vf[b + 3]]
    for i in range(32):
        vu.vi[i] = st.vi[i]
    vu.acc = [st.vu_acc[0], st.vu_acc[1], st.vu_acc[2], st.vu_acc[3]]
    vu.q = st.vu_q
    vu.mac = st.vu_mac
    vu.statusflag = st.vu_statusflag
    vu.clipflag = st.vu_clipflag
    vu.cycle = st.vu_cycle
    vu.icount = st.vu_icount

    # Unpack missing pages
    if miss_arr is not None:
        mb = bytes(miss_arr)
        idx = mb.find(b"\x01")
        while idx != -1:
            mem.missing.add(idx)
            mem.present.add(idx)
            idx = mb.find(b"\x01", idx + 1)

    # Unpack written byte runs
    if st.write_run_count:
        w = mem.written
        runs = st.write_runs
        for i in range(st.write_run_count):
            a0 = runs[i].addr
            w.update(range(a0, a0 + runs[i].len))

    # Unpack events and I/O map
    if st.event_count:
        ev_ptr = st.events
        for i in range(st.event_count):
            ev = ev_ptr[i]
            if ev.kind == 1:
                mem.events.append(("io", ev.a, ev.b, ev.v_lo | (ev.v_hi << 64)))
            else:
                mem.events.append(("syscall", sx32(ev.a), ev.b, ev.c, ev.d, ev.e))
    if st.io_out_count:
        io_ptr = st.io_out
        for i in range(st.io_out_count):
            e = io_ptr[i]
            mem.io[e.addr] = e.val_lo | (e.val_hi << 64)

    # Unpack TrackMemory reads
    if is_track and st.read_rec_count:
        reads = mem.reads
        rptr = st.read_recs
        for i in range(st.read_rec_count):
            rec = rptr[i]
            k, wv, mn = rec.addr, rec.width, bool(rec.mine)
            e = reads.get(k)
            if e is None:
                reads[k] = [wv, mn]
            else:
                if wv > e[0]:
                    e[0] = wv
                if mn:
                    e[1] = True

    # Unpack trace outputs
    if trace_mode == 1 and st.pc_set_count:
        pcs = st.pc_set_out
        tr.update(pcs[i] for i in range(st.pc_set_count))
    elif trace_mode == 2:
        if st.tracer_event_count:
            te_ptr = st.tracer_events_out
            for i in range(st.tracer_event_count):
                te = te_ptr[i]
                if te.has_args:
                    args = tuple("<stk>" if te.is_stk[k] else te.args[k] for k in range(4))
                else:
                    args = None
                tr.events.append((tr_names[te.func_id], args, te.site))
        if st.tracer_ring_count:
            rp = st.tracer_ring_out
            tr.ring.extend(rp[i] for i in range(st.tracer_ring_count))
        tr.p1 = st.tracer_p1
        tr.p2 = st.tracer_p2
        tr.n = st.tracer_n
        tr.last_n = st.tracer_last_n

    if dev_exc[0] is not None:
        raise dev_exc[0]
    if status == 1:
        raise Budget(st.err_msg.decode("utf-8", "replace"))
    if status == 2:
        raise Unsupported(st.err_msg.decode("utf-8", "replace"))
    if status == 4:
        from .ipu import VLCError
        raise VLCError(st.err_msg.decode("utf-8", "replace"))
    return True
