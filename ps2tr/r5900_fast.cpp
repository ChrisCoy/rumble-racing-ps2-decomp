// Fast bit-exact R5900 (PS2 EE) + COP1 + COP2/VU0 (macro & micro) interpreter backend for ps2tr.
// Matches ps2tr/r5900.py, ps2tr/vu0.py, and PCSX2 bit-for-bit across all EE/MMI/COP1/VU0 instructions.
//
// Build (MinGW-w64 x64):
//   g++ -O3 -shared -std=c++17 -fno-strict-aliasing -ffp-contract=off -frounding-math -msse2
//       -static -o ps2tr/r5900_fast.dll ps2tr/r5900_fast.cpp

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <xmmintrin.h>

#if defined(_WIN32)
#define PS2TR_EXPORT extern "C" __declspec(dllexport)
#else
#define PS2TR_EXPORT extern "C" __attribute__((visibility("default")))
#endif

static constexpr uint32_t RET_MAGIC = 0x0FFFFFF0u;
static constexpr uint32_t IO_LO = 0x10000000u;
static constexpr uint32_t IO_HI = 0x14000000u;
static constexpr uint32_t FMAX_BITS = 0x7F7FFFFFu;

// MXCSR: all exceptions masked (0x1F80), FTZ (0x8000), DAZ (0x0040)
// Rounding mode bits 14:13: 00 = nearest (0x0000), 11 = chop/toward-zero (0x6000)
static constexpr uint32_t MXCSR_CHOP    = 0xFFC0u;
static constexpr uint32_t MXCSR_NEAREST = 0x9FC0u;

static inline void compiler_barrier() {
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" ::: "memory");
#endif
}

static inline void set_mxcsr(uint32_t v) {
    compiler_barrier();
    _mm_setcsr(v);
    compiler_barrier();
}

static inline float u32_to_f32(uint32_t u) {
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}

static inline uint32_t f32_to_u32(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    return u;
}

// ---------------- R5900 / VU0 single-precision helpers ----------------
static inline double f_from_bits_dbl(uint32_t b) {
    uint32_t s = b >> 31;
    uint32_t e = (b >> 23) & 0xFFu;
    uint32_t m = b & 0x7FFFFFu;
    if (e == 0) return s ? -0.0 : 0.0;
    double v = std::ldexp(1.0 + static_cast<double>(m) / 8388608.0, static_cast<int>(e) - 127);
    return s ? -v : v;
}

static inline uint32_t f_to_bits_flags_dbl(double x, bool& ovf, bool& udf) {
    ovf = false;
    udf = false;
    if (x != x) x = 0.0;
    uint32_t sign = std::signbit(x) ? 0x80000000u : 0u;
    double ax = std::fabs(x);
    if (ax == 0.0) return sign;
    static const double F_OVF = std::ldexp(1.0, 128);
    static const double FMAX_D = f_from_bits_dbl(FMAX_BITS);
    static const double F_MIN_NORM = std::ldexp(1.0, -126);
    if (ax >= F_OVF) { ovf = true; return sign | FMAX_BITS; }
    if (ax >= FMAX_D) { return sign | FMAX_BITS; }
    if (ax < F_MIN_NORM) { udf = true; return sign; }
    // Round toward zero from double to float32 (MXCSR is already RZ, so cvtsd2ss chops!)
    float f = static_cast<float>(ax);
    uint32_t b = f32_to_u32(f);
    // Double-check against exact ax in case MXCSR wasn't RZ
    if (f_from_bits_dbl(b) > ax) b -= 1;
    return sign | b;
}

static inline uint32_t f_to_bits_nearest_dbl(double x) {
    if (x != x) x = 0.0;
    uint32_t sign = std::signbit(x) ? 0x80000000u : 0u;
    double ax = std::fabs(x);
    if (ax == 0.0) return sign;
    static const double FMAX_D = f_from_bits_dbl(FMAX_BITS);
    if (ax >= FMAX_D) return sign | FMAX_BITS;
    set_mxcsr(MXCSR_NEAREST);
    float f = static_cast<float>(ax);
    set_mxcsr(MXCSR_CHOP);
    uint32_t b = f32_to_u32(f);
    if ((b >> 23) == 0) return sign;
    return sign | (b > FMAX_BITS ? FMAX_BITS : b);
}

static inline double add_rz_dbl(double a, double b) {
    double s = a + b;
    if (s == 0.0 || s != s || std::isinf(s)) return s;
    // TwoSum in RN would be exact; in RZ we just use SSE2 float when exp<255 anyway,
    // and for exp==255 inputs compute with RN briefly to match Python TwoSum exactly.
    set_mxcsr(MXCSR_NEAREST);
    double sn = a + b;
    double bb = sn - a;
    double err = (a - (sn - bb)) + (b - bb);
    if (err != 0.0 && (err < 0.0) != (sn < 0.0)) {
        sn = std::nextafter(sn, 0.0);
    }
    set_mxcsr(MXCSR_CHOP);
    return sn;
}

static inline uint32_t fp_max(uint32_t a, uint32_t b) {
    int32_t sa = static_cast<int32_t>(a), sb = static_cast<int32_t>(b);
    return static_cast<uint32_t>((sa < 0 && sb < 0) ? std::min(sa, sb) : std::max(sa, sb));
}

static inline uint32_t fp_min(uint32_t a, uint32_t b) {
    int32_t sa = static_cast<int32_t>(a), sb = static_cast<int32_t>(b);
    return static_cast<uint32_t>((sa < 0 && sb < 0) ? std::max(sa, sb) : std::min(sa, sb));
}

// SSE2 RZ arithmetic helpers (caller guarantees MXCSR == MXCSR_CHOP)
static inline uint32_t sse_add_rz(uint32_t a, uint32_t b, bool& ovf, bool& udf) {
    if (__builtin_expect(((a & 0x7F800000u) == 0x7F800000u) || ((b & 0x7F800000u) == 0x7F800000u), 0)) {
        return f_to_bits_flags_dbl(add_rz_dbl(f_from_bits_dbl(a), f_from_bits_dbl(b)), ovf, udf);
    }
    __m128 va = _mm_set_ss(u32_to_f32(a));
    __m128 vb = _mm_set_ss(u32_to_f32(b));
    uint32_t r = f32_to_u32(_mm_cvtss_f32(_mm_add_ss(va, vb)));
    uint32_t ar = r & 0x7FFFFFFFu;
    ovf = false;
    udf = false;
    if (__builtin_expect(ar == FMAX_BITS || ar == 0u, 0)) {
        double d = static_cast<double>(f_from_bits_dbl(a)) + static_cast<double>(f_from_bits_dbl(b));
        double ad = std::fabs(d);
        static const double F_OVF = std::ldexp(1.0, 128);
        static const double F_MIN_NORM = std::ldexp(1.0, -126);
        if (ar == FMAX_BITS && ad >= F_OVF) ovf = true;
        else if (ar == 0u && ad > 0.0 && ad < F_MIN_NORM) udf = true;
    }
    return r;
}

static inline uint32_t sse_sub_rz(uint32_t a, uint32_t b, bool& ovf, bool& udf) {
    return sse_add_rz(a, b ^ 0x80000000u, ovf, udf);
}

static inline uint32_t sse_mul_rz(uint32_t a, uint32_t b, bool& ovf, bool& udf) {
    if (__builtin_expect(((a & 0x7F800000u) == 0x7F800000u) || ((b & 0x7F800000u) == 0x7F800000u), 0)) {
        return f_to_bits_flags_dbl(f_from_bits_dbl(a) * f_from_bits_dbl(b), ovf, udf);
    }
    __m128 va = _mm_set_ss(u32_to_f32(a));
    __m128 vb = _mm_set_ss(u32_to_f32(b));
    uint32_t r = f32_to_u32(_mm_cvtss_f32(_mm_mul_ss(va, vb)));
    uint32_t ar = r & 0x7FFFFFFFu;
    ovf = false;
    udf = false;
    if (__builtin_expect(ar == FMAX_BITS || ar == 0u, 0)) {
        double d = f_from_bits_dbl(a) * f_from_bits_dbl(b);
        double ad = std::fabs(d);
        static const double F_OVF = std::ldexp(1.0, 128);
        static const double F_MIN_NORM = std::ldexp(1.0, -126);
        if (ar == FMAX_BITS && ad >= F_OVF) ovf = true;
        else if (ar == 0u && ad > 0.0 && ad < F_MIN_NORM) udf = true;
    }
    return r;
}

static inline uint32_t sse_mul_rz_fast(uint32_t a, uint32_t b) {
    if (__builtin_expect(((a & 0x7F800000u) == 0x7F800000u) || ((b & 0x7F800000u) == 0x7F800000u), 0)) {
        bool o, u;
        return f_to_bits_flags_dbl(f_from_bits_dbl(a) * f_from_bits_dbl(b), o, u);
    }
    return f32_to_u32(_mm_cvtss_f32(_mm_mul_ss(_mm_set_ss(u32_to_f32(a)), _mm_set_ss(u32_to_f32(b)))));
}

static inline uint32_t sse_div_rz(uint32_t a, uint32_t b) {
    if (__builtin_expect(((a & 0x7F800000u) == 0x7F800000u) || ((b & 0x7F800000u) == 0x7F800000u), 0)) {
        bool o, u;
        return f_to_bits_flags_dbl(f_from_bits_dbl(a) / f_from_bits_dbl(b), o, u);
    }
    return f32_to_u32(_mm_cvtss_f32(_mm_div_ss(_mm_set_ss(u32_to_f32(a)), _mm_set_ss(u32_to_f32(b)))));
}

static inline uint32_t sse_sqrt_rz(uint32_t b) {
    uint32_t ab = b & 0x7FFFFFFFu;
    if (__builtin_expect((ab & 0x7F800000u) == 0x7F800000u, 0)) {
        bool o, u;
        return f_to_bits_flags_dbl(std::sqrt(f_from_bits_dbl(ab)), o, u);
    }
    return f32_to_u32(_mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(u32_to_f32(ab)))));
}

static inline uint32_t sse_div_rn(uint32_t a, uint32_t b) {
    if (__builtin_expect(((a & 0x7F800000u) == 0x7F800000u) || ((b & 0x7F800000u) == 0x7F800000u), 0)) {
        return f_to_bits_nearest_dbl(f_from_bits_dbl(a) / f_from_bits_dbl(b));
    }
    set_mxcsr(MXCSR_NEAREST);
    uint32_t r = f32_to_u32(_mm_cvtss_f32(_mm_div_ss(_mm_set_ss(u32_to_f32(a)), _mm_set_ss(u32_to_f32(b)))));
    set_mxcsr(MXCSR_CHOP);
    if ((r & 0x7FFFFFFFu) >= 0x7F800000u) r = (r & 0x80000000u) | FMAX_BITS;
    return r;
}

static inline uint32_t sse_sqrt_rn(uint32_t b) {
    uint32_t ab = b & 0x7FFFFFFFu;
    if (__builtin_expect((ab & 0x7F800000u) == 0x7F800000u, 0)) {
        return f_to_bits_nearest_dbl(std::sqrt(f_from_bits_dbl(ab)));
    }
    set_mxcsr(MXCSR_NEAREST);
    uint32_t r = f32_to_u32(_mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(u32_to_f32(ab)))));
    set_mxcsr(MXCSR_CHOP);
    if ((r & 0x7FFFFFFFu) >= 0x7F800000u) r = (r & 0x80000000u) | FMAX_BITS;
    return r;
}

// ---------------- C ABI structs ----------------
struct FastEvent {
    uint32_t kind;  // 1 = io(a=key, b=n, v_lo/v_hi=128-bit v), 2 = syscall(a=v1_s32, b=a0, c=a1, d=a2, e=a3)
    uint32_t a, b, c, d, e;
    uint64_t v_lo, v_hi;
};

struct WriteRun {
    uint32_t addr;
    uint32_t len;
};

struct ReadRec {
    uint32_t addr;
    uint8_t width;
    uint8_t mine;
    uint16_t pad;
};

struct IoEntry {
    uint32_t addr;
    uint32_t pad;
    uint64_t val_lo;
    uint64_t val_hi;
};

struct TraceEntryIn {
    uint32_t pc;
    int32_t func_id;   // index into Python's unique func name table
    uint8_t is_entry;  // 1 = 'e', 0 = 'n'
    uint8_t pad[3];
};

struct TraceEventOut {
    int32_t func_id;
    uint32_t site;
    uint32_t args[4];
    uint8_t has_args;
    uint8_t is_stk[4];
    uint8_t pad[3];
};

typedef int32_t (*DevReadFn)(uint32_t key, uint32_t n, uint64_t* out_lo, uint64_t* out_hi);
typedef int32_t (*DevWriteFn)(uint32_t is_handled, uint32_t key, uint32_t n, uint64_t v_lo, uint64_t v_hi);
// Lazy page fetch (difftest live capture, Memory.fetch): fill RAM page `page` (4 KB) in place; 0 = ok.
typedef int32_t (*FetchFn)(uint32_t page);

struct Ipu;          // native IPU model (ipu_native.h)
struct R5900Core;
static bool ipu_dev_read(Ipu* ipu, R5900Core& c, uint32_t key, uint32_t n, void* dst);
static bool ipu_dev_write(Ipu* ipu, R5900Core& c, uint32_t key, uint32_t n, uint64_t lo);
static void ipu_dev_other_dma(Ipu* ipu, uint32_t key, uint64_t lo);
static bool ipu_dev_init(Ipu* ipu, R5900Core& c, const uint64_t* hw);

static inline bool ipu_handles(uint32_t k) {
    return (k >= 0x10002000u && k < 0x10002040u) ||
           (k >= 0x10007000u && k < 0x10007020u) ||
           (k >= 0x1000B000u && k < 0x1000B040u) ||
           (k >= 0x1000B400u && k < 0x1000B440u) ||
           (k >= 0x1000E010u && k < 0x1000E014u) ||
           (k >= 0x1000D000u && k < 0x1000D090u) ||
           (k >= 0x1000D400u && k < 0x1000D490u);
}

static inline bool is_other_dma_chcr(uint32_t k) {
    return k == 0x10008000u || k == 0x10009000u || k == 0x1000A000u ||
           k == 0x1000C000u || k == 0x1000C400u || k == 0x1000C800u;
}

struct FastState {
    // CPU registers
    uint64_t gpr[64];   // gpr[2*i] = lo64, gpr[2*i+1] = hi64
    uint64_t hi[2];
    uint64_t lo[2];
    uint32_t fpr[32];
    uint32_t fcr31;
    uint32_t fpu_acc;   // raw f32 bits
    uint32_t sa;
    uint32_t pc;
    uint32_t entry;
    uint64_t icount;
    uint64_t max_insns;

    // VU0 registers
    uint32_t vf[128];   // vf[4*i + k]
    uint32_t vi[32];
    uint32_t vu_acc[4];
    uint32_t vu_q;
    uint32_t vu_mac;
    uint32_t vu_statusflag;
    uint32_t vu_clipflag;
    uint32_t pad0;
    uint64_t vu_cycle;
    uint64_t vu_icount;

    // Direct memory pointers
    uint8_t* ram;
    uint32_t ram_size;
    uint32_t extra_count;
    uint8_t* spr;
    uint8_t* vu_micro;
    uint8_t* vu_data;
    uint8_t* extra_ptr[16];
    uint32_t extra_base[16];
    uint32_t extra_len[16];

    // Lazy page presence (NULL if all present)
    uint8_t* present_map;  // 8192 bytes
    uint8_t* missing_map;  // 8192 bytes

    // Initial I/O map
    IoEntry* io_in;
    uint32_t io_in_count;

    // Optional IPU/DMA device callbacks (NULL if mem.dev is None)
    DevReadFn dev_read_cb;
    DevWriteFn dev_write_cb;
    uint8_t abort_on_ipu;  // 1 = return status=3 (NEED_IPU) if any IPU/other-DMA address is accessed
    uint8_t pad_ipu[7];

    // Options & tracking modes
    uint8_t strict_align;
    uint8_t track_reads;   // 1 = TrackMemory.reads
    uint8_t trace_mode;    // 0 = none, 1 = PC set, 2 = _Tracer (tree)
    uint8_t pad1;
    uint32_t own_lo;
    uint32_t own_hi;

    // _Tracer inputs (trace_mode == 2)
    TraceEntryIn* trace_entries;
    uint32_t trace_entry_count;
    uint32_t tracer_sp0;
    uint32_t tracer_ring_cap;
    uint32_t tracer_p1;
    uint32_t tracer_p2;
    int32_t tracer_last_func_id;
    int64_t tracer_n;
    int64_t tracer_last_n;

    // Outputs (buffers owned by C++ session; valid until next r5900_run call on same thread)
    int32_t status;        // 0 = OK, 1 = Budget, 2 = Unsupported
    uint32_t write_run_count;
    WriteRun* write_runs;
    uint32_t event_count;
    FastEvent* events;
    uint32_t io_out_count;
    IoEntry* io_out;
    uint32_t read_rec_count;
    ReadRec* read_recs;
    uint32_t pc_set_count;
    uint32_t* pc_set_out;
    uint32_t tracer_event_count;
    TraceEventOut* tracer_events_out;
    uint32_t tracer_ring_count;
    uint32_t* tracer_ring_out;
    char err_msg[256];

    // ---- appended fields (keep in step with ps2tr/r5900_fast.py _FastState)
    FetchFn fetch_cb;          // non-NULL: a page not in present_map is fetched (not marked missing)
    void* ipu_native;          // Ipu*: native IPU/DMA model (replaces dev_*_cb and abort_on_ipu)
    const uint64_t* ipu_hw;    // with ipu_native: build the IPU from these 22 HW regs at run start (IPU_HW_ORDER)
};

// ---------------- Per-thread reusable scratch buffers (zero alloc in steady state) ----------------
struct ThreadScratch {
    // RAM write dirty tracking (8192 pages x 512 bytes = 4 MB, zeroed lazily per touched page)
    uint8_t ram_w_pg[8192];
    uint16_t ram_w_pg_list[8192];
    uint32_t n_ram_w_pg = 0;
    uint8_t ram_w_bits[8192][512];

    uint8_t spr_w_bits[2048];
    bool spr_dirty = false;
    uint8_t vu_w_bits[512];
    bool vu_dirty = false;

    // TrackMemory.reads tracking (8192 RAM pages x 4096 bytes = 32 MB virtual, touched pages committed lazily)
    uint8_t ram_r_pg[8192];
    uint16_t ram_r_pg_list[8192];
    uint32_t n_ram_r_pg = 0;
    std::vector<uint8_t*> ram_r_pages;  // lazily allocated 4 KB pages
    uint8_t spr_r_bytes[16384];
    bool spr_r_dirty = false;

    // PC set coverage tracking (RAM 8192 pages x 128 bytes = 1 MB, lazily cleared)
    uint8_t pc_pg[8192];
    uint16_t pc_pg_list[8192];
    uint32_t n_pc_pg = 0;
    uint8_t pc_bits[8192][128];
    std::vector<uint32_t> pc_extra;

    // _Tracer hash table (open addressing, power-of-2)
    struct EntrySlot { uint32_t pc; int32_t func_id; uint8_t is_entry; };
    std::vector<EntrySlot> tr_ht;
    uint32_t tr_ht_mask = 0;
    std::vector<uint32_t> tr_ring;
    uint32_t tr_ring_pos = 0;
    uint32_t tr_ring_total = 0;

    // Output vectors
    std::vector<WriteRun> write_runs;
    std::vector<FastEvent> events;
    std::vector<IoEntry> io_map;
    std::vector<ReadRec> read_recs;
    std::vector<uint32_t> pc_set_out;
    std::vector<TraceEventOut> tr_events;
    std::vector<uint32_t> tr_ring_out;

    ThreadScratch() : ram_r_pages(8192, nullptr) {
        std::memset(ram_w_pg, 0, sizeof(ram_w_pg));
        std::memset(ram_r_pg, 0, sizeof(ram_r_pg));
        std::memset(pc_pg, 0, sizeof(pc_pg));
    }

    ~ThreadScratch() {
        for (uint8_t* p : ram_r_pages) delete[] p;
    }

    void reset_for_run() {
        for (uint32_t i = 0; i < n_ram_w_pg; ++i) ram_w_pg[ram_w_pg_list[i]] = 0;
        n_ram_w_pg = 0;
        if (spr_dirty) { std::memset(spr_w_bits, 0, sizeof(spr_w_bits)); spr_dirty = false; }
        if (vu_dirty)  { std::memset(vu_w_bits, 0, sizeof(vu_w_bits)); vu_dirty = false; }

        for (uint32_t i = 0; i < n_ram_r_pg; ++i) ram_r_pg[ram_r_pg_list[i]] = 0;
        n_ram_r_pg = 0;
        if (spr_r_dirty) { std::memset(spr_r_bytes, 0, sizeof(spr_r_bytes)); spr_r_dirty = false; }

        for (uint32_t i = 0; i < n_pc_pg; ++i) pc_pg[pc_pg_list[i]] = 0;
        n_pc_pg = 0;
        pc_extra.clear();

        write_runs.clear();
        events.clear();
        io_map.clear();
        read_recs.clear();
        pc_set_out.clear();
        tr_events.clear();
        tr_ring_out.clear();
        tr_ring_pos = 0;
        tr_ring_total = 0;
    }

    inline void mark_ram_write(uint32_t p, uint32_t n) {
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t a = p + i;
            uint32_t pg = a >> 12;
            if (!ram_w_pg[pg]) {
                ram_w_pg[pg] = 1;
                ram_w_pg_list[n_ram_w_pg++] = static_cast<uint16_t>(pg);
                std::memset(ram_w_bits[pg], 0, 512);
            }
            uint32_t o = a & 0xFFFu;
            ram_w_bits[pg][o >> 3] |= static_cast<uint8_t>(1u << (o & 7u));
        }
    }

    inline void mark_spr_write(uint32_t o, uint32_t n) {
        spr_dirty = true;
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t a = o + i;
            spr_w_bits[a >> 3] |= static_cast<uint8_t>(1u << (a & 7u));
        }
    }

    inline void mark_vu_write(uint32_t o, uint32_t n) {
        vu_dirty = true;
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t a = o + i;
            vu_w_bits[a >> 3] |= static_cast<uint8_t>(1u << (a & 7u));
        }
    }

    inline void mark_ram_read(uint32_t p, uint8_t n, bool mine) {
        uint32_t pg = p >> 12;
        if (!ram_r_pg[pg]) {
            ram_r_pg[pg] = 1;
            ram_r_pg_list[n_ram_r_pg++] = static_cast<uint16_t>(pg);
            if (!ram_r_pages[pg]) ram_r_pages[pg] = new uint8_t[4096];
            std::memset(ram_r_pages[pg], 0, 4096);
        }
        uint8_t& slot = ram_r_pages[pg][p & 0xFFFu];
        uint8_t cur_w = slot & 0x3Fu;
        uint8_t new_w = n > cur_w ? n : cur_w;
        slot = new_w | (slot & 0x80u) | (mine ? 0x80u : 0u);
    }

    inline void mark_spr_read(uint32_t o, uint8_t n, bool mine) {
        spr_r_dirty = true;
        uint8_t& slot = spr_r_bytes[o];
        uint8_t cur_w = slot & 0x3Fu;
        uint8_t new_w = n > cur_w ? n : cur_w;
        slot = new_w | (slot & 0x80u) | (mine ? 0x80u : 0u);
    }

    inline void mark_pc(uint32_t pc) {
        if (pc < 0x02000000u) {
            uint32_t pg = pc >> 12;
            if (!pc_pg[pg]) {
                pc_pg[pg] = 1;
                pc_pg_list[n_pc_pg++] = static_cast<uint16_t>(pg);
                std::memset(pc_bits[pg], 0, 128);
            }
            uint32_t wi = (pc & 0xFFFu) >> 2;
            pc_bits[pg][wi >> 3] |= static_cast<uint8_t>(1u << (wi & 7u));
        } else {
            pc_extra.push_back(pc);
        }
    }

    void emit_runs_from_bitmap(const uint8_t* bits, uint32_t nbytes_addr, uint32_t base_addr) {
        uint32_t i = 0;
        uint32_t nbit_bytes = nbytes_addr >> 3;
        while (i < nbit_bytes) {
            if (bits[i] == 0) { ++i; continue; }
            for (uint32_t b = 0; b < 8; ++b) {
                if (!(bits[i] & (1u << b))) continue;
                uint32_t start = (i << 3) | b;
                uint32_t end = start + 1;
                while (end < nbytes_addr && (bits[end >> 3] & (1u << (end & 7u)))) ++end;
                if (!write_runs.empty() && write_runs.back().addr + write_runs.back().len == base_addr + start) {
                    write_runs.back().len += (end - start);
                } else {
                    write_runs.push_back({base_addr + start, end - start});
                }
                i = end >> 3;
                b = (end & 7u) ? (end & 7u) - 1 : 7;
                if ((end & 7u) == 0) { --i; break; }
            }
            ++i;
        }
    }

    void finalize_outputs(FastState* st) {
        // Emit sorted RAM write runs
        std::sort(ram_w_pg_list, ram_w_pg_list + n_ram_w_pg);
        for (uint32_t k = 0; k < n_ram_w_pg; ++k) {
            uint32_t pg = ram_w_pg_list[k];
            emit_runs_from_bitmap(ram_w_bits[pg], 4096, pg << 12);
        }
        if (spr_dirty) emit_runs_from_bitmap(spr_w_bits, 16384, 0x70000000u);
        if (vu_dirty)  emit_runs_from_bitmap(vu_w_bits, 4096, 0x11004000u);

        st->write_run_count = static_cast<uint32_t>(write_runs.size());
        st->write_runs = write_runs.empty() ? nullptr : write_runs.data();
        st->event_count = static_cast<uint32_t>(events.size());
        st->events = events.empty() ? nullptr : events.data();
        st->io_out_count = static_cast<uint32_t>(io_map.size());
        st->io_out = io_map.empty() ? nullptr : io_map.data();

        if (st->track_reads) {
            for (uint32_t k = 0; k < n_ram_r_pg; ++k) {
                uint32_t pg = ram_r_pg_list[k];
                const uint8_t* p = ram_r_pages[pg];
                uint32_t base = pg << 12;
                for (uint32_t o = 0; o < 4096; ++o) {
                    uint8_t v = p[o];
                    if (v) read_recs.push_back({base + o, static_cast<uint8_t>(v & 0x3Fu), static_cast<uint8_t>(v >> 7), 0});
                }
            }
            if (spr_r_dirty) {
                for (uint32_t o = 0; o < 16384; ++o) {
                    uint8_t v = spr_r_bytes[o];
                    if (v) read_recs.push_back({0x70000000u + o, static_cast<uint8_t>(v & 0x3Fu), static_cast<uint8_t>(v >> 7), 0});
                }
            }
        }
        st->read_rec_count = static_cast<uint32_t>(read_recs.size());
        st->read_recs = read_recs.empty() ? nullptr : read_recs.data();

        if (st->trace_mode == 1) {
            for (uint32_t k = 0; k < n_pc_pg; ++k) {
                uint32_t pg = pc_pg_list[k];
                uint32_t base = pg << 12;
                for (uint32_t i = 0; i < 128; ++i) {
                    uint8_t m = pc_bits[pg][i];
                    if (!m) continue;
                    for (uint32_t b = 0; b < 8; ++b) {
                        if (m & (1u << b)) pc_set_out.push_back(base + (((i << 3) | b) << 2));
                    }
                }
            }
            if (!pc_extra.empty()) {
                std::sort(pc_extra.begin(), pc_extra.end());
                pc_extra.erase(std::unique(pc_extra.begin(), pc_extra.end()), pc_extra.end());
                pc_set_out.insert(pc_set_out.end(), pc_extra.begin(), pc_extra.end());
            }
        }
        st->pc_set_count = static_cast<uint32_t>(pc_set_out.size());
        st->pc_set_out = pc_set_out.empty() ? nullptr : pc_set_out.data();

        if (st->trace_mode == 2) {
            uint32_t cap = static_cast<uint32_t>(tr_ring.size());
            if (cap > 0) {
                uint32_t cnt = tr_ring_total < cap ? tr_ring_total : cap;
                tr_ring_out.resize(cnt);
                uint32_t start = tr_ring_total < cap ? 0 : tr_ring_pos;
                for (uint32_t i = 0; i < cnt; ++i) tr_ring_out[i] = tr_ring[(start + i) % cap];
            }
        }
        st->tracer_event_count = static_cast<uint32_t>(tr_events.size());
        st->tracer_events_out = tr_events.empty() ? nullptr : tr_events.data();
        st->tracer_ring_count = static_cast<uint32_t>(tr_ring_out.size());
        st->tracer_ring_out = tr_ring_out.empty() ? nullptr : tr_ring_out.data();
    }
};

static thread_local ThreadScratch g_scratch;

// ---------------- VU0 engine (exact match to ps2tr/vu0.py & PCSX2) ----------------
static constexpr int VU_PIPE_NONE = 0;
static constexpr int VU_PIPE_FMAC = 1;
static constexpr int VU_PIPE_FDIV = 2;
static constexpr int VU_PIPE_BRANCH = 3;

static constexpr uint32_t VU_FLAG_STATUS = 1u << 16;
static constexpr uint32_t VU_FLAG_MAC    = 1u << 17;
static constexpr uint32_t VU_FLAG_CLIP   = 1u << 18;

struct VuRegsInfo {
    int pipe = 0;
    uint32_t vf_w = 0, vf_wxyzw = 0;
    uint32_t vf_r0 = 0, vf_r0xyzw = 0;
    uint32_t vf_r1 = 0, vf_r1xyzw = 0;
    uint32_t flagreg = 0;
};

struct VuFmacEntry {
    uint64_t sCycle;
    uint32_t reg_u, xyzw_u, reg_l, xyzw_l;
    uint32_t flagreg, mac, status, clip;
};

struct VuFdivEntry {
    bool active = false;
    uint64_t sCycle = 0;
    uint32_t lat = 0;
    uint32_t q_bits = 0;
    uint32_t status = 0;
};

struct VuUpperWrite {
    uint8_t kind = 0;  // 0=none, 1=vf_mac, 2=acc_mac, 3=vf, 4=clip
    uint8_t r = 0;
    uint8_t dest = 0;
    uint8_t clear_unset = 1;
    uint32_t bits[4] = {};
    bool ovf[4] = {};
    bool udf[4] = {};
    uint32_t clip_val = 0;
};

struct R5900Core {
    FastState* s;
    ThreadScratch* sc;
    uint32_t saved_mxcsr = 0;
    uint32_t nnpc = 0;
    bool skip = false;
    bool failed = false;

    // VU0 micro pipeline state
    VuFmacEntry fmac_q[8];
    int fmac_head = 0, fmac_tail = 0;
    VuFdivEntry fdiv;
    int vi_bk_cycles = 0;
    uint32_t vi_bk_reg = 0;
    uint16_t vi_bk_val = 0;

    void set_err(int32_t code, const char* msg) {
        if (!failed) {
            failed = true;
            s->status = code;
            std::snprintf(s->err_msg, sizeof(s->err_msg), "%s", msg);
        }
    }

    void set_unsupported(const char* msg) {
        if (!failed) {
            failed = true;
            s->status = 2;
            std::snprintf(s->err_msg, sizeof(s->err_msg), "%s pc=%08X ra=%08X",
                          msg, s->pc, static_cast<uint32_t>(s->gpr[62]));
        }
    }

    // ---- GPR helpers
    inline uint64_t r64(uint32_t i) const { return s->gpr[i * 2]; }
    inline uint64_t r64h(uint32_t i) const { return s->gpr[i * 2 + 1]; }
    inline uint32_t r32(uint32_t i) const { return static_cast<uint32_t>(s->gpr[i * 2]); }
    inline int32_t rs32(uint32_t i) const { return static_cast<int32_t>(s->gpr[i * 2]); }
    inline int64_t rs64(uint32_t i) const { return static_cast<int64_t>(s->gpr[i * 2]); }

    inline void w64(uint32_t i, uint64_t v) { if (i) s->gpr[i * 2] = v; }
    inline void w32(uint32_t i, uint32_t v) { if (i) s->gpr[i * 2] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    inline void w128(uint32_t i, uint64_t lo, uint64_t hi) { if (i) { s->gpr[i * 2] = lo; s->gpr[i * 2 + 1] = hi; } }

    // ---- Memory helpers
    inline void touch_page(uint32_t p) {
        if (s->present_map) {
            uint32_t pg = p >> 12;
            if (!s->present_map[pg]) {
                if (s->fetch_cb) {
                    set_mxcsr(saved_mxcsr);
                    int32_t rc = s->fetch_cb(pg);
                    set_mxcsr(MXCSR_CHOP);
                    if (rc != 0) set_unsupported("page fetch failed");
                } else {
                    s->missing_map[pg] = 1;
                }
                s->present_map[pg] = 1;
            }
        }
    }

    void io_get128(uint32_t aligned_key, uint64_t& vlo, uint64_t& vhi) const {
        for (const auto& e : sc->io_map) {
            if (e.addr == aligned_key) { vlo = e.val_lo; vhi = e.val_hi; return; }
        }
        vlo = 0; vhi = 0;
    }

    void io_set128(uint32_t aligned_key, uint64_t vlo, uint64_t vhi) {
        for (auto& e : sc->io_map) {
            if (e.addr == aligned_key) { e.val_lo = vlo; e.val_hi = vhi; return; }
        }
        sc->io_map.push_back({aligned_key, 0u, vlo, vhi});
    }

    // Locate buffer: kind 0=unmapped, 1=ram, 2=spr, 3=vu_micro, 4=vu_data, 5=extra, 6=io
    inline int locate(uint32_t a, uint8_t*& ptr, uint32_t& off, uint32_t& key) {
        if (a >= 0x70000000u && a < 0x70004000u) {
            ptr = s->spr; off = a - 0x70000000u; key = a; return 2;
        }
        if (a >= 0x11000000u && a < 0x11001000u) {
            ptr = s->vu_micro; off = a - 0x11000000u; key = a; return 3;
        }
        if (a >= 0x11004000u && a < 0x11005000u) {
            ptr = s->vu_data; off = a - 0x11004000u; key = a; return 4;
        }
        for (uint32_t i = 0; i < s->extra_count; ++i) {
            uint32_t b = s->extra_base[i];
            if (a >= b && a - b < s->extra_len[i]) {
                ptr = s->extra_ptr[i]; off = a - b; key = a; return 5;
            }
        }
        uint32_t p;
        if (a >= 0x20000000u && a < 0x40000000u) {
            p = a & 0x0FFFFFFFu;
        } else if (a >= 0x80000000u) {
            p = a & 0x1FFFFFFFu;
            if (p >= 0x11000000u && p < 0x11001000u) { ptr = s->vu_micro; off = p - 0x11000000u; key = p; return 3; }
            if (p >= 0x11004000u && p < 0x11005000u) { ptr = s->vu_data; off = p - 0x11004000u; key = p; return 4; }
            for (uint32_t i = 0; i < s->extra_count; ++i) {
                uint32_t b = s->extra_base[i];
                if (p >= b && p - b < s->extra_len[i]) { ptr = s->extra_ptr[i]; off = p - b; key = p; return 5; }
            }
        } else {
            p = a;
        }
        if (p < s->ram_size) {
            touch_page(p);
            ptr = s->ram; off = p; key = p; return 1;
        }
        if (p >= IO_LO && p < IO_HI) {
            ptr = nullptr; off = p; key = p; return 6;
        }
        ptr = nullptr; off = a; key = a; return 0;
    }

    inline bool read_bytes(uint32_t a, uint32_t n, void* dst, bool is_fetch = false) {
        // Fast path: aligned RAM in [0, ram_size)
        if (__builtin_expect(a < s->ram_size && a + n <= s->ram_size, 1)) {
            touch_page(a);
            if (n > 1 && ((a + n - 1) >> 12) != (a >> 12)) touch_page(a + n - 1);
            if (__builtin_expect(s->track_reads && !is_fetch, 0)) {
                bool mine = (s->pc >= s->own_lo && s->pc < s->own_hi);
                sc->mark_ram_read(a, static_cast<uint8_t>(n), mine);
            }
            if (__builtin_expect(s->track_reads && is_fetch, 0)) {
                // TrackMemory in Python also records instruction fetches via mem.read(pc, 4)
                bool mine = (s->pc >= s->own_lo && s->pc < s->own_hi);
                sc->mark_ram_read(a, 4, mine);
            }
            std::memcpy(dst, s->ram + a, n);
            return true;
        }
        uint8_t* ptr = nullptr; uint32_t off = 0, key = 0;
        int kind = locate(a, ptr, off, key);
        if (kind == 1) {
            if (off + n > s->ram_size) {
                char buf[96]; std::snprintf(buf, sizeof(buf), "read past RAM %08X", a);
                set_unsupported(buf); return false;
            }
            if (n > 1 && ((off + n - 1) >> 12) != (off >> 12)) touch_page(off + n - 1);
            if (__builtin_expect(s->track_reads, 0)) {
                bool mine = (s->pc >= s->own_lo && s->pc < s->own_hi);
                sc->mark_ram_read(key, static_cast<uint8_t>(n), mine);
            }
            std::memcpy(dst, ptr + off, n);
            return true;
        }
        if (kind == 2) {
            if (__builtin_expect(s->track_reads, 0)) {
                bool mine = (s->pc >= s->own_lo && s->pc < s->own_hi);
                sc->mark_spr_read(off, static_cast<uint8_t>(n), mine);
            }
            std::memcpy(dst, ptr + off, n);
            return true;
        }
        if (kind >= 3 && kind <= 5) {
            std::memcpy(dst, ptr + off, n);
            return true;
        }
        if (kind == 6) {
            if (s->ipu_native && ipu_handles(key)) {
                uint8_t tmp[16] = {};
                if (!ipu_dev_read(static_cast<Ipu*>(s->ipu_native), *this, key, n, tmp)) return false;
                std::memcpy(dst, tmp, n <= 16 ? n : 16);
                return true;
            }
            if (s->abort_on_ipu && ipu_handles(key)) {
                set_err(3, "NEED_IPU");
                return false;
            }
            if (s->dev_read_cb && ipu_handles(key)) {
                uint64_t rlo = 0, rhi = 0;
                set_mxcsr(saved_mxcsr);
                int32_t rc = s->dev_read_cb(key, n, &rlo, &rhi);
                set_mxcsr(MXCSR_CHOP);
                if (rc != 0) { set_unsupported("IPU device read error"); return false; }
                uint64_t tmp[2] = {rlo, rhi};
                std::memcpy(dst, tmp, n <= 16 ? n : 16);
                return true;
            }
            uint64_t vlo = 0, vhi = 0;
            io_get128(key & ~3u, vlo, vhi);
            if (key >= 0x10008000u && key < 0x1000E000u && (key & 0x3FFu) == 0) vlo &= ~0x100ULL;
            uint32_t sh = 8u * (key & 3u);
            uint64_t rlo = sh ? ((vlo >> sh) | (vhi << (64u - sh))) : vlo;
            uint64_t rhi = sh ? (vhi >> sh) : vhi;
            uint64_t tmp[2] = {rlo, rhi};
            std::memcpy(dst, tmp, n <= 16 ? n : 16);
            return true;
        }
        char buf[96]; std::snprintf(buf, sizeof(buf), "read of unmapped address %08X", a);
        set_unsupported(buf);
        return false;
    }

    inline bool write_bytes(uint32_t a, uint32_t n, const void* src) {
        if (__builtin_expect(a < s->ram_size && a + n <= s->ram_size, 1)) {
            touch_page(a);
            if (n > 1 && ((a + n - 1) >> 12) != (a >> 12)) touch_page(a + n - 1);
            std::memcpy(s->ram + a, src, n);
            sc->mark_ram_write(a, n);
            return true;
        }
        uint8_t* ptr = nullptr; uint32_t off = 0, key = 0;
        int kind = locate(a, ptr, off, key);
        if (kind == 1) {
            if (off + n > s->ram_size) {
                char buf[96]; std::snprintf(buf, sizeof(buf), "write past RAM %08X", a);
                set_unsupported(buf); return false;
            }
            if (n > 1 && ((off + n - 1) >> 12) != (off >> 12)) touch_page(off + n - 1);
            std::memcpy(ptr + off, src, n);
            sc->mark_ram_write(key, n);
            return true;
        }
        if (kind == 2) {
            std::memcpy(ptr + off, src, n);
            sc->mark_spr_write(off, n);
            return true;
        }
        if (kind == 4) {
            std::memcpy(ptr + off, src, n);
            sc->mark_vu_write(off, n);
            return true;
        }
        if (kind == 3 || kind == 5) {
            std::memcpy(ptr + off, src, n);
            return true;
        }
        if (kind == 6) {
            if (!s->ipu_native && s->abort_on_ipu && (ipu_handles(key) || is_other_dma_chcr(key))) {
                set_err(3, "NEED_IPU");
                return false;
            }
            uint64_t tmp[2] = {0ULL, 0ULL};
            std::memcpy(tmp, src, n <= 16 ? n : 16);
            sc->events.push_back({1u, key, n, 0u, 0u, 0u, tmp[0], tmp[1]});
            if (s->ipu_native) {
                if (ipu_handles(key)) return ipu_dev_write(static_cast<Ipu*>(s->ipu_native), *this, key, n, tmp[0]);
                if (is_other_dma_chcr(key)) ipu_dev_other_dma(static_cast<Ipu*>(s->ipu_native), key, tmp[0]);
                io_set128(key & ~3u, tmp[0], tmp[1]);
                return true;
            }
            if (s->dev_write_cb) {
                if (ipu_handles(key)) {
                    set_mxcsr(saved_mxcsr);
                    int32_t rc = s->dev_write_cb(1u, key, n, tmp[0], tmp[1]);
                    set_mxcsr(MXCSR_CHOP);
                    if (rc != 0) { set_unsupported("IPU device write error"); return false; }
                    return true;
                }
                if (is_other_dma_chcr(key)) {
                    set_mxcsr(saved_mxcsr);
                    s->dev_write_cb(0u, key, n, tmp[0], tmp[1]);
                    set_mxcsr(MXCSR_CHOP);
                }
            }
            io_set128(key & ~3u, tmp[0], tmp[1]);
            return true;
        }
        char buf[96]; std::snprintf(buf, sizeof(buf), "write to unmapped address %08X", a);
        set_unsupported(buf);
        return false;
    }

    inline uint32_t read32(uint32_t a) { uint32_t v = 0; read_bytes(a, 4, &v); return v; }
    inline uint64_t read64(uint32_t a) { uint64_t v = 0; read_bytes(a, 8, &v); return v; }
    inline uint16_t read16(uint32_t a) { uint16_t v = 0; read_bytes(a, 2, &v); return v; }
    inline uint8_t  read8 (uint32_t a) { uint8_t  v = 0; read_bytes(a, 1, &v); return v; }

    inline void check_align(uint32_t a, uint32_t mask, const char* op) {
        if (__builtin_expect(s->strict_align && (a & mask), 0)) {
            char buf[96]; std::snprintf(buf, sizeof(buf), "unaligned %s at %08X", op, a);
            set_unsupported(buf);
        }
    }

    inline void do_branch(bool cond, uint32_t imm, bool likely) {
        if (cond) {
            nnpc = s->pc + 4u + (static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(imm))) << 2);
        } else if (likely) {
            skip = true;
        }
    }

    inline void set_lohi(int pipe, int32_t lo32, int32_t hi32) {
        s->lo[pipe] = static_cast<uint64_t>(static_cast<int64_t>(lo32));
        s->hi[pipe] = static_cast<uint64_t>(static_cast<int64_t>(hi32));
    }

    inline void do_div(int pipe, uint32_t a, uint32_t b, bool is_signed) {
        if (is_signed) {
            int32_t sa = static_cast<int32_t>(a), sb = static_cast<int32_t>(b);
            if (sb == 0) set_lohi(pipe, sa >= 0 ? -1 : 1, sa);
            else if (a == 0x80000000u && b == 0xFFFFFFFFu) set_lohi(pipe, static_cast<int32_t>(0x80000000u), 0);
            else set_lohi(pipe, sa / sb, sa % sb);
        } else {
            if (b == 0) set_lohi(pipe, -1, static_cast<int32_t>(a));
            else set_lohi(pipe, static_cast<int32_t>(a / b), static_cast<int32_t>(a % b));
        }
    }

    // ---------------- COP1 ----------------
    inline uint32_t fpu_store_rz(uint32_t b, bool ovf, bool udf) {
        if (ovf) {
            s->fcr31 |= 0x00008010u;
        } else {
            s->fcr31 &= ~0x00008000u;
            if (udf) s->fcr31 |= 0x00004008u;
            else s->fcr31 &= ~0x00004000u;
        }
        return b;
    }

    void exec_cop1(uint32_t ins, uint32_t rs, uint32_t rt, uint32_t rd, uint32_t sa, uint32_t fn, uint32_t imm) {
        uint32_t fs = rd, ft = rt, fd = sa;
        if (rs == 0) { w32(rt, s->fpr[fs]); return; }
        if (rs == 2) { w32(rt, fs >= 16 ? ((s->fcr31 & 0x0083C078u) | 0x01000001u) : 0x2E30u); return; }
        if (rs == 4) { s->fpr[fs] = r32(rt); return; }
        if (rs == 6) { if (fs == 31) s->fcr31 = r32(rt); return; }
        if (rs == 8) {
            bool c = (s->fcr31 & (1u << 23)) != 0;
            do_branch((rt & 1) ? c : !c, imm, (rt & 2) != 0);
            return;
        }
        if (rs == 20) {
            if (fn == 32) {
                int32_t iv = static_cast<int32_t>(s->fpr[fs]);
                // int32 -> float32 in RZ mode (matches Python f_to_bits(float(sx32(fpr[fs]))))
                float fv = _mm_cvtss_f32(_mm_cvtsi32_ss(_mm_setzero_ps(), iv));
                s->fpr[fd] = f32_to_u32(fv);
            } else {
                char buf[64]; std::snprintf(buf, sizeof(buf), "cop1.w fn 0x%x", fn);
                set_unsupported(buf);
            }
            return;
        }
        if (rs != 16) {
            char buf[64]; std::snprintf(buf, sizeof(buf), "cop1 rs 0x%x (%08X)", rs, ins);
            set_unsupported(buf);
            return;
        }
        uint32_t as = s->fpr[fs], at = s->fpr[ft];
        bool ovf = false, udf = false;
        switch (fn) {
            case 0: s->fpr[fd] = fpu_store_rz(sse_add_rz(as, at, ovf, udf), ovf, udf); break;
            case 1: s->fpr[fd] = fpu_store_rz(sse_sub_rz(as, at, ovf, udf), ovf, udf); break;
            case 2: s->fpr[fd] = fpu_store_rz(sse_mul_rz(as, at, ovf, udf), ovf, udf); break;
            case 3: // div.s (RN)
                s->fcr31 &= ~0x00030000u;
                if ((at & 0x7F800000u) == 0u) {
                    s->fcr31 |= ((as & 0x7F800000u) == 0u) ? 0x00020040u : 0x00010020u;
                    s->fpr[fd] = ((as ^ at) & 0x80000000u) | FMAX_BITS;
                } else {
                    s->fpr[fd] = sse_div_rn(as, at);
                }
                break;
            case 4: // sqrt.s (RN)
                s->fcr31 &= ~0x00030000u;
                if (at & 0x80000000u) s->fcr31 |= 0x00020040u;
                if ((at & 0x7F800000u) == 0u) s->fpr[fd] = 0u;
                else s->fpr[fd] = sse_sqrt_rn(at);
                break;
            case 5: s->fpr[fd] = as & 0x7FFFFFFFu; s->fcr31 &= ~0x0000C000u; break;
            case 6: s->fpr[fd] = as; break;
            case 7: s->fpr[fd] = as ^ 0x80000000u; s->fcr31 &= ~0x0000C000u; break;
            case 12: case 13: case 14: case 15: case 36: {
                if ((as & 0x7F800000u) >= 0x4F000000u) {
                    s->fpr[fd] = (as & 0x80000000u) ? 0x80000000u : 0x7FFFFFFFu;
                } else if (fn == 13 || fn == 36) {
                    float fv = u32_to_f32((as & 0x7F800000u) ? as : (as & 0x80000000u));
                    s->fpr[fd] = static_cast<uint32_t>(_mm_cvttss_si32(_mm_set_ss(fv)));
                } else {
                    double dv = f_from_bits_dbl(as);
                    double rv;
                    if (fn == 12) {
                        set_mxcsr(MXCSR_NEAREST);
                        rv = std::nearbyint(dv);
                        set_mxcsr(MXCSR_CHOP);
                    } else if (fn == 14) rv = std::ceil(dv);
                    else rv = std::floor(dv);
                    if (rv >= 2147483647.0) s->fpr[fd] = 0x7FFFFFFFu;
                    else if (rv <= -2147483648.0) s->fpr[fd] = 0x80000000u;
                    else s->fpr[fd] = static_cast<uint32_t>(static_cast<int32_t>(rv));
                }
                break;
            }
            case 22: // rsqrt.s (CHOP toward zero - PCSX2 x86/iFPU.cpp:1863 & PS2 silicon)
                s->fcr31 &= ~0x00030000u;
                if (at & 0x80000000u) s->fcr31 |= 0x00020040u;
                if ((at & 0x7F800000u) == 0u) {
                    s->fcr31 |= ((as & 0x7F800000u) == 0u) ? 0x00020040u : 0x00010020u;
                    s->fpr[fd] = (as & 0x80000000u) | FMAX_BITS;
                } else {
                    uint32_t q = sse_sqrt_rz(at);
                    s->fpr[fd] = sse_div_rz(as, q);
                }
                break;
            case 24: s->fpu_acc = fpu_store_rz(sse_add_rz(as, at, ovf, udf), ovf, udf); break;
            case 25: s->fpu_acc = fpu_store_rz(sse_sub_rz(as, at, ovf, udf), ovf, udf); break;
            case 26: s->fpu_acc = fpu_store_rz(sse_mul_rz(as, at, ovf, udf), ovf, udf); break;
            case 28: {
                uint32_t p = sse_mul_rz_fast(as, at);
                s->fpr[fd] = fpu_store_rz(sse_add_rz(s->fpu_acc, p, ovf, udf), ovf, udf);
                break;
            }
            case 29: {
                uint32_t p = sse_mul_rz_fast(as, at);
                s->fpr[fd] = fpu_store_rz(sse_sub_rz(s->fpu_acc, p, ovf, udf), ovf, udf);
                break;
            }
            case 30: {
                uint32_t p = sse_mul_rz_fast(as, at);
                s->fpu_acc = fpu_store_rz(sse_add_rz(s->fpu_acc, p, ovf, udf), ovf, udf);
                break;
            }
            case 31: {
                uint32_t p = sse_mul_rz_fast(as, at);
                s->fpu_acc = fpu_store_rz(sse_sub_rz(s->fpu_acc, p, ovf, udf), ovf, udf);
                break;
            }
            case 40: s->fpr[fd] = fp_max(as, at); s->fcr31 &= ~0x0000C000u; break;
            case 41: s->fpr[fd] = fp_min(as, at); s->fcr31 &= ~0x0000C000u; break;
            default:
                if (fn >= 48) {
                    bool res;
                    if (__builtin_expect(((as & 0x7F800000u) == 0x7F800000u) || ((at & 0x7F800000u) == 0x7F800000u), 0)) {
                        double da = f_from_bits_dbl(as), db = f_from_bits_dbl(at);
                        res = ((fn & 2) && da == db) || ((fn & 4) && da < db);
                    } else {
                        float fa = u32_to_f32((as & 0x7F800000u) ? as : (as & 0x80000000u));
                        float fb = u32_to_f32((at & 0x7F800000u) ? at : (at & 0x80000000u));
                        res = ((fn & 2) && fa == fb) || ((fn & 4) && fa < fb);
                    }
                    if (res) s->fcr31 |= (1u << 23); else s->fcr31 &= ~(1u << 23);
                } else {
                    char buf[64]; std::snprintf(buf, sizeof(buf), "cop1.s fn 0x%x", fn);
                    set_unsupported(buf);
                }
                break;
        }
    }

    // ---------------- VU0 ----------------
    inline void vu_vset(uint32_t r, uint32_t dest, const uint32_t vals[4]) {
        if (r == 0) return;
        uint32_t* dst = &s->vf[r * 4];
        if (dest & 8) dst[0] = vals[0];
        if (dest & 4) dst[1] = vals[1];
        if (dest & 2) dst[2] = vals[2];
        if (dest & 1) dst[3] = vals[3];
    }

    void vu_reset_regs() {
        std::memset(s->vf, 0, sizeof(s->vf));
        s->vf[3] = 0x3F800000u;
        std::memset(s->vi, 0, sizeof(s->vi));
        s->vi[20] = 0x3F800000u;
        s->vi[22] = 0x3F800000u;
        std::memset(s->vu_acc, 0, sizeof(s->vu_acc));
        s->vu_q = 0x3F800000u;
        s->vu_mac = s->vu_statusflag = s->vu_clipflag = 0;
        fmac_head = fmac_tail = 0;
        fdiv.active = false;
        vi_bk_cycles = 0;
    }

    static inline uint32_t vu_ftoi(uint32_t bits, int sc) {
        uint32_t u = bits;
        if (sc) {
            uint32_t scale = 0x3F800000u + (static_cast<uint32_t>(sc) << 23);
            u = sse_mul_rz_fast(bits, scale);
        }
        if ((u & 0x7F800000u) >= 0x4F000000u) {
            return (u & 0x80000000u) ? 0x80000000u : 0x7FFFFFFFu;
        }
        float fv = u32_to_f32((u & 0x7F800000u) ? u : (u & 0x80000000u));
        return static_cast<uint32_t>(_mm_cvttss_si32(_mm_set_ss(fv)));
    }

    static inline uint32_t vu_itof(uint32_t bits, int sc) {
        float fv = _mm_cvtss_f32(_mm_cvtsi32_ss(_mm_setzero_ps(), static_cast<int32_t>(bits)));
        uint32_t u = f32_to_u32(fv);
        if (sc) {
            uint32_t scale = 0x3F800000u - (static_cast<uint32_t>(sc) << 23);
            u = sse_mul_rz_fast(u, scale);
        }
        return u;
    }

    static inline uint32_t vu_clip_word(const uint32_t* fs_bits, uint32_t ft_w, uint32_t old_clip) {
        int32_t w = static_cast<int32_t>((ft_w & 0x7F800000u) ? (ft_w & 0x7FFFFFFFu) : 0x007FFFFFu);
        uint32_t fl = 0;
        for (int i = 0; i < 3; ++i) {
            uint32_t b = fs_bits[i];
            if (static_cast<int32_t>(b) > w) fl |= (1u << (2 * i));
            if (static_cast<int32_t>(b ^ 0x80000000u) > w) fl |= (2u << (2 * i));
        }
        return ((old_clip << 6) | fl) & 0xFFFFFFu;
    }

    inline void vu_update_mac_status(const uint32_t bits[4], const bool ovf[4], const bool udf[4],
                                     uint32_t dest, bool clear_unset) {
        uint32_t mac = clear_unset ? 0u : s->vu_mac;
        for (int i = 0; i < 4; ++i) {
            int sh = 3 - i;
            if (dest & (8u >> i)) {
                uint32_t v = bits[i];
                mac &= ~(0x1111u << sh);
                if (v & 0x80000000u) mac |= (0x0010u << sh);
                if (udf[i]) mac |= (0x0101u << sh);
                else if (ovf[i]) mac |= (0x1000u << sh);
                else if ((v & 0x7FFFFFFFu) == 0u) mac |= (0x0001u << sh);
            }
        }
        s->vu_mac = mac;
        uint32_t st = 0;
        if (mac & 0x000Fu) st |= 1u;
        if (mac & 0x00F0u) st |= 2u;
        if (mac & 0x0F00u) st |= 4u;
        if (mac & 0xF000u) st |= 8u;
        s->vu_statusflag = st;
    }

    inline void vu_sync_ms_macro() {
        uint32_t st = s->vu_statusflag & 0xFu;
        s->vi[16] = (s->vi[16] & 0xFC0u) | st | (st << 6);
        s->vi[17] = s->vu_mac;
    }

    inline void vu_backup_vi(uint32_t reg) {
        if (reg == 0 || reg >= 16) return;
        if (vi_bk_cycles > 0 && reg == vi_bk_reg) { vi_bk_cycles = 2; return; }
        vi_bk_cycles = 2;
        vi_bk_reg = reg;
        vi_bk_val = static_cast<uint16_t>(s->vi[reg]);
    }

    inline int16_t vu_read_branch_vi(uint32_t reg) const {
        if (vi_bk_cycles > 0 && reg == vi_bk_reg) return static_cast<int16_t>(vi_bk_val);
        return static_cast<int16_t>(s->vi[reg] & 0xFFFFu);
    }

    inline void vu_test_fmac_stall(uint32_t reg, uint32_t xyzw) {
        if (!reg || !xyzw) return;
        for (int idx = fmac_head; idx != fmac_tail; idx = (idx + 1) & 7) {
            const VuFmacEntry& e = fmac_q[idx];
            if ((s->vu_cycle - e.sCycle) < 4) {
                if ((e.reg_u == reg && (e.xyzw_u & xyzw)) || (e.reg_l == reg && (e.xyzw_l & xyzw))) {
                    uint64_t nxt = e.sCycle + 4;
                    if (nxt > s->vu_cycle) s->vu_cycle = nxt;
                }
            }
        }
    }

    inline void vu_flush_fmac_entry(const VuFmacEntry& e) {
        uint32_t fr = e.flagreg;
        if (fr & VU_FLAG_CLIP) s->vi[18] = e.clip;
        if (fr & VU_FLAG_STATUS) {
            if (fr & VU_FLAG_MAC) {
                s->vi[16] = (s->vi[16] & 0x30u) | (e.status & 0xFC0u) | (e.status & 0xFu);
                s->vi[17] = e.mac;
            } else {
                s->vi[16] = (s->vi[16] & 0x3Fu) | (e.status & 0xFC0u);
            }
        } else if (fr & VU_FLAG_MAC) {
            uint32_t st = e.status & 0xFu;
            s->vi[16] = (s->vi[16] & 0xFF0u) | st | (st << 6);
            s->vi[17] = e.mac;
        }
    }

    inline void vu_flush_ready_pipes() {
        while (fmac_head != fmac_tail && (s->vu_cycle - fmac_q[fmac_head].sCycle) >= 4) {
            vu_flush_fmac_entry(fmac_q[fmac_head]);
            fmac_head = (fmac_head + 1) & 7;
        }
        if (fdiv.active && (s->vu_cycle - fdiv.sCycle) >= fdiv.lat) {
            fdiv.active = false;
            s->vu_q = s->vi[22] = fdiv.q_bits;
            s->vi[16] = (s->vi[16] & 0xFCFu) | (fdiv.status & 0xC30u);
        }
    }

    inline void vu_flush_all_pipes() {
        if (fdiv.active) {
            fdiv.active = false;
            s->vu_q = s->vi[22] = fdiv.q_bits;
            s->vi[16] = (s->vi[16] & 0xFCFu) | (fdiv.status & 0xC30u);
            if ((s->vu_cycle - fdiv.sCycle) < fdiv.lat) s->vu_cycle = fdiv.sCycle + fdiv.lat;
        }
        while (fmac_head != fmac_tail) {
            const VuFmacEntry& e = fmac_q[fmac_head];
            vu_flush_fmac_entry(e);
            if ((s->vu_cycle - e.sCycle) < 4) s->vu_cycle = e.sCycle + 4;
            fmac_head = (fmac_head + 1) & 7;
        }
    }

    static inline VuRegsInfo vu_upper_regs(uint32_t ins) {
        VuRegsInfo r;
        uint32_t fn = ins & 63u;
        uint32_t dest = (ins >> 21) & 0xFu, ft = (ins >> 16) & 31u, fs = (ins >> 11) & 31u, fd = (ins >> 6) & 31u;
        if (fn < 0x3Cu) {
            if (fn < 0x1Cu) {
                uint32_t g = fn >> 2, bc = fn & 3u;
                r.pipe = VU_PIPE_FMAC; r.vf_w = fd; r.vf_wxyzw = dest;
                r.vf_r0 = fs; r.vf_r0xyzw = dest; r.vf_r1 = ft; r.vf_r1xyzw = 8u >> bc;
                r.flagreg = (g == 4 || g == 5) ? 0u : VU_FLAG_MAC;
                return r;
            }
            if (fn == 0x2Eu) {
                r.pipe = VU_PIPE_FMAC; r.vf_w = fd; r.vf_wxyzw = 0xEu;
                r.vf_r0 = fs; r.vf_r0xyzw = 0xEu; r.vf_r1 = ft; r.vf_r1xyzw = 0xEu;
                r.flagreg = VU_FLAG_MAC;
                return r;
            }
            if (fn == 0x1Du || fn == 0x1Fu) {
                r.pipe = VU_PIPE_FMAC; r.vf_w = fd; r.vf_wxyzw = dest; r.vf_r0 = fs; r.vf_r0xyzw = dest;
                return r;
            }
            if (fn == 0x2Bu || fn == 0x2Fu) {
                r.pipe = VU_PIPE_FMAC; r.vf_w = fd; r.vf_wxyzw = dest;
                r.vf_r0 = fs; r.vf_r0xyzw = dest; r.vf_r1 = ft; r.vf_r1xyzw = dest;
                return r;
            }
            if (fn == 0x28u || fn == 0x29u || fn == 0x2Au || fn == 0x2Cu || fn == 0x2Du) {
                r.pipe = VU_PIPE_FMAC; r.vf_w = fd; r.vf_wxyzw = dest;
                r.vf_r0 = fs; r.vf_r0xyzw = dest; r.vf_r1 = ft; r.vf_r1xyzw = dest;
                r.flagreg = VU_FLAG_MAC;
                return r;
            }
            if (fn <= 0x27u) {
                r.pipe = VU_PIPE_FMAC; r.vf_w = fd; r.vf_wxyzw = dest;
                r.vf_r0 = fs; r.vf_r0xyzw = dest; r.flagreg = VU_FLAG_MAC;
                return r;
            }
            return r;
        }
        uint32_t op2 = (fn & 3u) | (((ins >> 6) & 0x1Fu) << 2);
        if (op2 == 0x2Fu) return r;
        if (op2 < 0x10u || (op2 >= 0x18u && op2 <= 0x1Bu)) {
            r.pipe = VU_PIPE_FMAC; r.vf_wxyzw = dest;
            r.vf_r0 = fs; r.vf_r0xyzw = dest; r.vf_r1 = ft; r.vf_r1xyzw = 8u >> (op2 & 3u);
            r.flagreg = VU_FLAG_MAC;
            return r;
        }
        if ((op2 >= 0x10u && op2 <= 0x17u) || op2 == 0x1Du) {
            r.pipe = VU_PIPE_FMAC; r.vf_w = ft; r.vf_wxyzw = dest; r.vf_r0 = fs; r.vf_r0xyzw = dest;
            return r;
        }
        if (op2 == 0x1Fu) {
            r.pipe = VU_PIPE_FMAC; r.vf_r0 = fs; r.vf_r0xyzw = 0xEu; r.vf_r1 = ft; r.vf_r1xyzw = 1u;
            r.flagreg = VU_FLAG_CLIP;
            return r;
        }
        if (op2 == 0x2Eu) {
            r.pipe = VU_PIPE_FMAC; r.vf_wxyzw = 0xEu;
            r.vf_r0 = fs; r.vf_r0xyzw = 0xEu; r.vf_r1 = ft; r.vf_r1xyzw = 0xEu;
            r.flagreg = VU_FLAG_MAC;
            return r;
        }
        if (op2 == 0x28u || op2 == 0x29u || op2 == 0x2Au || op2 == 0x2Cu || op2 == 0x2Du) {
            r.pipe = VU_PIPE_FMAC; r.vf_wxyzw = dest;
            r.vf_r0 = fs; r.vf_r0xyzw = dest; r.vf_r1 = ft; r.vf_r1xyzw = dest;
            r.flagreg = VU_FLAG_MAC;
            return r;
        }
        r.pipe = VU_PIPE_FMAC; r.vf_wxyzw = dest; r.vf_r0 = fs; r.vf_r0xyzw = dest; r.flagreg = VU_FLAG_MAC;
        return r;
    }

    static inline VuRegsInfo vu_lower_regs(uint32_t ins) {
        VuRegsInfo r;
        uint32_t op = ins >> 25;
        uint32_t dest = (ins >> 21) & 0xFu, ft = (ins >> 16) & 31u, fs = (ins >> 11) & 31u;
        if (op == 0x40u) {
            uint32_t fn = ins & 63u;
            if (fn < 0x3Cu) return r;
            uint32_t op2 = (fn & 3u) | (((ins >> 6) & 0x1Fu) << 2);
            switch (op2) {
                case 0x30: r.pipe = VU_PIPE_FMAC; r.vf_w = ft; r.vf_wxyzw = dest; r.vf_r0 = fs; r.vf_r0xyzw = dest; break;
                case 0x31: {
                    uint32_t rxy = ((dest & 8u) >> 1) | ((dest & 4u) >> 1) | ((dest & 2u) >> 1) | ((dest & 1u) << 3);
                    r.pipe = VU_PIPE_FMAC; r.vf_w = ft; r.vf_wxyzw = dest; r.vf_r0 = fs; r.vf_r0xyzw = rxy;
                    break;
                }
                case 0x34: case 0x36: r.pipe = VU_PIPE_FMAC; r.vf_w = ft; r.vf_wxyzw = dest; break;
                case 0x35: case 0x37: r.pipe = VU_PIPE_FMAC; r.vf_r0 = fs; r.vf_r0xyzw = dest; break;
                case 0x38: case 0x3A:
                    r.pipe = VU_PIPE_FDIV;
                    r.vf_r0 = fs; r.vf_r0xyzw = 8u >> ((ins >> 21) & 3u);
                    r.vf_r1 = ft; r.vf_r1xyzw = 8u >> ((ins >> 23) & 3u);
                    break;
                case 0x39:
                    r.pipe = VU_PIPE_FDIV;
                    r.vf_r1 = ft; r.vf_r1xyzw = 8u >> ((ins >> 23) & 3u);
                    break;
                case 0x3B: r.pipe = VU_PIPE_FDIV; break;
                case 0x3C: r.pipe = VU_PIPE_FMAC; r.vf_r0 = fs; r.vf_r0xyzw = 8u >> ((ins >> 21) & 3u); break;
                case 0x3D: case 0x40: case 0x41: r.pipe = VU_PIPE_FMAC; r.vf_w = ft; r.vf_wxyzw = dest; break;
                case 0x42: case 0x43: r.pipe = VU_PIPE_FMAC; r.vf_r0 = fs; r.vf_r0xyzw = 8u >> ((ins >> 21) & 3u); break;
                default: break;
            }
            return r;
        }
        if (op == 0x00u) { r.pipe = VU_PIPE_FMAC; r.vf_w = ft; r.vf_wxyzw = dest; }
        else if (op == 0x01u) { r.pipe = VU_PIPE_FMAC; r.vf_r0 = fs; r.vf_r0xyzw = dest; }
        else if (op == 0x11u) { r.pipe = VU_PIPE_FMAC; r.flagreg = VU_FLAG_CLIP; }
        else if (op == 0x15u) { r.pipe = VU_PIPE_FMAC; r.flagreg = VU_FLAG_STATUS; }
        else if (op >= 0x28u && op <= 0x2Fu) { r.pipe = VU_PIPE_BRANCH; }
        return r;
    }

    VuUpperWrite vu_upper(uint32_t ins) {
        VuUpperWrite w;
        uint32_t fn = ins & 63u;
        uint32_t dest = (ins >> 21) & 0xFu, ft = (ins >> 16) & 31u, fs = (ins >> 11) & 31u, fd = (ins >> 6) & 31u;
        const uint32_t* Sb = &s->vf[fs * 4];
        const uint32_t* Tb = &s->vf[ft * 4];
        const uint32_t* Ab = s->vu_acc;
        uint32_t Ib = s->vi[21];
        uint32_t Qb = s->vu_q;

        if (fn < 0x3Cu) {
            if (fn < 0x1Cu) {
                uint32_t g = fn >> 2, bc = fn & 3u;
                uint32_t t = Tb[bc];
                if (g == 4) { w.kind = 3; w.r = fd; w.dest = dest; for (int i = 0; i < 4; ++i) w.bits[i] = fp_max(Sb[i], t); return w; }
                if (g == 5) { w.kind = 3; w.r = fd; w.dest = dest; for (int i = 0; i < 4; ++i) w.bits[i] = fp_min(Sb[i], t); return w; }
                w.kind = 1; w.r = fd; w.dest = dest; w.clear_unset = 1;
                for (int i = 0; i < 4; ++i) {
                    if (!(dest & (8u >> i))) continue;
                    if (g == 0) w.bits[i] = sse_add_rz(Sb[i], t, w.ovf[i], w.udf[i]);
                    else if (g == 1) w.bits[i] = sse_sub_rz(Sb[i], t, w.ovf[i], w.udf[i]);
                    else if (g == 2) w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], t), w.ovf[i], w.udf[i]);
                    else if (g == 3) w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], t), w.ovf[i], w.udf[i]);
                    else w.bits[i] = sse_mul_rz(Sb[i], t, w.ovf[i], w.udf[i]);
                }
                return w;
            }
            if (fn == 0x1Du) { w.kind = 3; w.r = fd; w.dest = dest; for (int i = 0; i < 4; ++i) w.bits[i] = fp_max(Sb[i], Ib); return w; }
            if (fn == 0x1Fu) { w.kind = 3; w.r = fd; w.dest = dest; for (int i = 0; i < 4; ++i) w.bits[i] = fp_min(Sb[i], Ib); return w; }
            if (fn == 0x2Bu) { w.kind = 3; w.r = fd; w.dest = dest; for (int i = 0; i < 4; ++i) w.bits[i] = fp_max(Sb[i], Tb[i]); return w; }
            if (fn == 0x2Fu) { w.kind = 3; w.r = fd; w.dest = dest; for (int i = 0; i < 4; ++i) w.bits[i] = fp_min(Sb[i], Tb[i]); return w; }
            if (fn == 0x2Eu) { // opmsub
                w.kind = 1; w.r = fd; w.dest = 0xEu; w.clear_unset = 0;
                w.bits[0] = sse_sub_rz(Ab[0], sse_mul_rz_fast(Sb[1], Tb[2]), w.ovf[0], w.udf[0]);
                w.bits[1] = sse_sub_rz(Ab[1], sse_mul_rz_fast(Sb[2], Tb[0]), w.ovf[1], w.udf[1]);
                w.bits[2] = sse_sub_rz(Ab[2], sse_mul_rz_fast(Sb[0], Tb[1]), w.ovf[2], w.udf[2]);
                return w;
            }
            w.kind = 1; w.r = fd; w.dest = dest; w.clear_unset = 1;
            for (int i = 0; i < 4; ++i) {
                if (!(dest & (8u >> i))) continue;
                switch (fn) {
                    case 0x1C: w.bits[i] = sse_mul_rz(Sb[i], Qb, w.ovf[i], w.udf[i]); break;
                    case 0x1E: w.bits[i] = sse_mul_rz(Sb[i], Ib, w.ovf[i], w.udf[i]); break;
                    case 0x20: w.bits[i] = sse_add_rz(Sb[i], Qb, w.ovf[i], w.udf[i]); break;
                    case 0x21: w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], Qb), w.ovf[i], w.udf[i]); break;
                    case 0x22: w.bits[i] = sse_add_rz(Sb[i], Ib, w.ovf[i], w.udf[i]); break;
                    case 0x23: w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], Ib), w.ovf[i], w.udf[i]); break;
                    case 0x24: w.bits[i] = sse_sub_rz(Sb[i], Qb, w.ovf[i], w.udf[i]); break;
                    case 0x25: w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], Qb), w.ovf[i], w.udf[i]); break;
                    case 0x26: w.bits[i] = sse_sub_rz(Sb[i], Ib, w.ovf[i], w.udf[i]); break;
                    case 0x27: w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], Ib), w.ovf[i], w.udf[i]); break;
                    case 0x28: w.bits[i] = sse_add_rz(Sb[i], Tb[i], w.ovf[i], w.udf[i]); break;
                    case 0x29: w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], Tb[i]), w.ovf[i], w.udf[i]); break;
                    case 0x2A: w.bits[i] = sse_mul_rz(Sb[i], Tb[i], w.ovf[i], w.udf[i]); break;
                    case 0x2C: w.bits[i] = sse_sub_rz(Sb[i], Tb[i], w.ovf[i], w.udf[i]); break;
                    case 0x2D: w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], Tb[i]), w.ovf[i], w.udf[i]); break;
                    default: {
                        char buf[64]; std::snprintf(buf, sizeof(buf), "VU upper op 0x%x", fn);
                        set_unsupported(buf); w.kind = 0; return w;
                    }
                }
            }
            return w;
        }
        uint32_t op2 = (fn & 3u) | (((ins >> 6) & 0x1Fu) << 2);
        if (op2 == 0x2Fu) return w;
        if (op2 < 0x10u) {
            uint32_t g = op2 >> 2, t = Tb[op2 & 3u];
            w.kind = 2; w.dest = dest; w.clear_unset = 1;
            for (int i = 0; i < 4; ++i) {
                if (!(dest & (8u >> i))) continue;
                if (g == 0) w.bits[i] = sse_add_rz(Sb[i], t, w.ovf[i], w.udf[i]);
                else if (g == 1) w.bits[i] = sse_sub_rz(Sb[i], t, w.ovf[i], w.udf[i]);
                else if (g == 2) w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], t), w.ovf[i], w.udf[i]);
                else w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], t), w.ovf[i], w.udf[i]);
            }
            return w;
        }
        if (op2 >= 0x10u && op2 <= 0x13u) {
            static const int scs[4] = {0, 4, 12, 15};
            int sc = scs[op2 - 0x10u];
            w.kind = 3; w.r = ft; w.dest = dest;
            for (int i = 0; i < 4; ++i) if (dest & (8u >> i)) w.bits[i] = vu_itof(Sb[i], sc);
            return w;
        }
        if (op2 >= 0x14u && op2 <= 0x17u) {
            static const int scs[4] = {0, 4, 12, 15};
            int sc = scs[op2 - 0x14u];
            w.kind = 3; w.r = ft; w.dest = dest;
            for (int i = 0; i < 4; ++i) if (dest & (8u >> i)) w.bits[i] = vu_ftoi(Sb[i], sc);
            return w;
        }
        if (op2 >= 0x18u && op2 <= 0x1Bu) {
            uint32_t t = Tb[op2 & 3u];
            w.kind = 2; w.dest = dest; w.clear_unset = 1;
            for (int i = 0; i < 4; ++i) if (dest & (8u >> i)) w.bits[i] = sse_mul_rz(Sb[i], t, w.ovf[i], w.udf[i]);
            return w;
        }
        if (op2 == 0x1Du) {
            w.kind = 3; w.r = ft; w.dest = dest;
            for (int i = 0; i < 4; ++i) w.bits[i] = Sb[i] & 0x7FFFFFFFu;
            return w;
        }
        if (op2 == 0x1Fu) {
            w.kind = 4; w.clip_val = vu_clip_word(Sb, Tb[3], s->vu_clipflag);
            return w;
        }
        if (op2 == 0x2Eu) { // opmula
            w.kind = 2; w.dest = 0xEu; w.clear_unset = 0;
            w.bits[0] = sse_mul_rz(Sb[1], Tb[2], w.ovf[0], w.udf[0]);
            w.bits[1] = sse_mul_rz(Sb[2], Tb[0], w.ovf[1], w.udf[1]);
            w.bits[2] = sse_mul_rz(Sb[0], Tb[1], w.ovf[2], w.udf[2]);
            return w;
        }
        w.kind = 2; w.dest = dest; w.clear_unset = 1;
        for (int i = 0; i < 4; ++i) {
            if (!(dest & (8u >> i))) continue;
            switch (op2) {
                case 0x1C: w.bits[i] = sse_mul_rz(Sb[i], Qb, w.ovf[i], w.udf[i]); break;
                case 0x1E: w.bits[i] = sse_mul_rz(Sb[i], Ib, w.ovf[i], w.udf[i]); break;
                case 0x20: w.bits[i] = sse_add_rz(Sb[i], Qb, w.ovf[i], w.udf[i]); break;
                case 0x21: w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], Qb), w.ovf[i], w.udf[i]); break;
                case 0x22: w.bits[i] = sse_add_rz(Sb[i], Ib, w.ovf[i], w.udf[i]); break;
                case 0x23: w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], Ib), w.ovf[i], w.udf[i]); break;
                case 0x24: w.bits[i] = sse_sub_rz(Sb[i], Qb, w.ovf[i], w.udf[i]); break;
                case 0x25: w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], Qb), w.ovf[i], w.udf[i]); break;
                case 0x26: w.bits[i] = sse_sub_rz(Sb[i], Ib, w.ovf[i], w.udf[i]); break;
                case 0x27: w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], Ib), w.ovf[i], w.udf[i]); break;
                case 0x28: w.bits[i] = sse_add_rz(Sb[i], Tb[i], w.ovf[i], w.udf[i]); break;
                case 0x29: w.bits[i] = sse_add_rz(Ab[i], sse_mul_rz_fast(Sb[i], Tb[i]), w.ovf[i], w.udf[i]); break;
                case 0x2A: w.bits[i] = sse_mul_rz(Sb[i], Tb[i], w.ovf[i], w.udf[i]); break;
                case 0x2C: w.bits[i] = sse_sub_rz(Sb[i], Tb[i], w.ovf[i], w.udf[i]); break;
                case 0x2D: w.bits[i] = sse_sub_rz(Ab[i], sse_mul_rz_fast(Sb[i], Tb[i]), w.ovf[i], w.udf[i]); break;
                default: {
                    char buf[64]; std::snprintf(buf, sizeof(buf), "VU upper special op 0x%x", op2);
                    set_unsupported(buf); w.kind = 0; return w;
                }
            }
        }
        return w;
    }

    inline void vu_apply(const VuUpperWrite& w, bool macro) {
        if (w.kind == 1) {
            vu_vset(w.r, w.dest, w.bits);
            vu_update_mac_status(w.bits, w.ovf, w.udf, w.dest, w.clear_unset != 0);
            if (macro) vu_sync_ms_macro();
        } else if (w.kind == 2) {
            for (int i = 0; i < 4; ++i) if (w.dest & (8u >> i)) s->vu_acc[i] = w.bits[i];
            vu_update_mac_status(w.bits, w.ovf, w.udf, w.dest, w.clear_unset != 0);
            if (macro) vu_sync_ms_macro();
        } else if (w.kind == 3) {
            vu_vset(w.r, w.dest, w.bits);
        } else if (w.kind == 4) {
            s->vu_clipflag = w.clip_val;
            if (macro) s->vi[18] = w.clip_val;
        }
    }

    inline void vu_fdiv_op(uint32_t op2, uint32_t fs_b, uint32_t ft_b, bool macro) {
        uint32_t fst = 0, q_bits = 0, lat = 7;
        if (op2 == 0x38u) {
            if ((ft_b & 0x7F800000u) == 0u) {
                fst = ((fs_b & 0x7F800000u) == 0u) ? 0x10u : 0x20u;
                q_bits = ((fs_b ^ ft_b) & 0x80000000u) | FMAX_BITS;
            } else {
                q_bits = sse_div_rz(fs_b, ft_b);
            }
        } else if (op2 == 0x39u) {
            if (ft_b & 0x80000000u) fst = 0x10u;
            if ((ft_b & 0x7F800000u) == 0u) q_bits = 0u;
            else q_bits = sse_sqrt_rz(ft_b);
        } else {
            lat = 13;
            if (ft_b & 0x80000000u) fst = 0x10u;
            if ((ft_b & 0x7F800000u) == 0u) {
                fst |= ((fs_b & 0x7F800000u) == 0u) ? 0x10u : 0x20u;
                q_bits = (fs_b & 0x80000000u) | FMAX_BITS;
            } else {
                uint32_t d = sse_sqrt_rz(ft_b);
                q_bits = sse_div_rz(fs_b, d);
            }
        }
        if (macro) {
            s->vu_q = s->vi[22] = q_bits;
            s->vi[16] = (s->vi[16] & 0x3CFu) | fst | (fst << 6);
        } else {
            fdiv = {true, s->vu_cycle, lat, q_bits, fst | (fst << 6)};
        }
    }

    bool vu_common_lower(uint32_t op2, uint32_t ins, bool macro) {
        uint32_t dest = (ins >> 21) & 0xFu, ft = (ins >> 16) & 31u, fs = (ins >> 11) & 31u;
        uint32_t it = ft & 0xFu, is_ = fs & 0xFu;
        switch (op2) {
            case 0x30: vu_vset(ft, dest, &s->vf[fs * 4]); return true;
            case 0x31: {
                const uint32_t* x = &s->vf[fs * 4];
                uint32_t r[4] = {x[1], x[2], x[3], x[0]};
                vu_vset(ft, dest, r);
                return true;
            }
            case 0x34: case 0x35: case 0x36: case 0x37: {
                uint32_t reg = (op2 == 0x34 || op2 == 0x36) ? is_ : it;
                if (!macro) vu_backup_vi(reg);
                if ((op2 == 0x36 || op2 == 0x37) && reg) s->vi[reg] = (s->vi[reg] - 1u) & 0xFFFFu;
                uint32_t a = (s->vi[reg] & 0xFFu) * 16u;
                uint32_t tmp[4];
                if (op2 == 0x34 || op2 == 0x36) {
                    std::memcpy(tmp, s->vu_data + a, 16);
                    vu_vset(ft, dest, tmp);
                } else {
                    std::memcpy(tmp, s->vu_data + a, 16);
                    for (int i = 0; i < 4; ++i) if (dest & (8u >> i)) tmp[i] = s->vf[fs * 4 + i];
                    std::memcpy(s->vu_data + a, tmp, 16);
                }
                if ((op2 == 0x34 || op2 == 0x35) && reg) s->vi[reg] = (s->vi[reg] + 1u) & 0xFFFFu;
                return true;
            }
            case 0x38: case 0x39: case 0x3A: {
                uint32_t fsf = (ins >> 21) & 3u, ftf = (ins >> 23) & 3u;
                vu_fdiv_op(op2, s->vf[fs * 4 + fsf], s->vf[ft * 4 + ftf], macro);
                return true;
            }
            case 0x3B:
                if (fdiv.active) {
                    fdiv.active = false;
                    s->vu_q = s->vi[22] = fdiv.q_bits;
                    s->vi[16] = (s->vi[16] & 0xFCFu) | (fdiv.status & 0xC30u);
                }
                return true;
            case 0x3C:
                if (it) {
                    if (!macro) vu_backup_vi(it);
                    s->vi[it] = s->vf[fs * 4 + ((ins >> 21) & 3u)] & 0xFFFFu;
                }
                return true;
            case 0x3D: {
                uint32_t v = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(s->vi[is_] & 0xFFFFu)));
                uint32_t arr[4] = {v, v, v, v};
                vu_vset(ft, dest, arr);
                return true;
            }
            case 0x3E: case 0x3F: {
                uint32_t a = (s->vi[is_] & 0xFFu) * 16u;
                if (op2 == 0x3E) {
                    if (it) {
                        uint32_t val = s->vi[it];
                        for (int i = 0; i < 4; ++i) {
                            if (dest & (8u >> i)) {
                                uint16_t h; std::memcpy(&h, s->vu_data + a + 4 * i, 2); val = h;
                            }
                        }
                        s->vi[it] = val;
                    }
                } else {
                    uint32_t wv = s->vi[it] & 0xFFFFu;
                    for (int i = 0; i < 4; ++i) if (dest & (8u >> i)) std::memcpy(s->vu_data + a + 4 * i, &wv, 4);
                }
                return true;
            }
            case 0x40: { // rnext
                if (ft) {
                    uint32_t r = s->vi[20];
                    uint32_t x = (r >> 4) & 1u, y = (r >> 22) & 1u;
                    r = (((r << 1) ^ (x ^ y)) & 0x7FFFFFu) | 0x3F800000u;
                    s->vi[20] = r;
                    uint32_t arr[4] = {r, r, r, r};
                    vu_vset(ft, dest, arr);
                }
                return true;
            }
            case 0x41: {
                uint32_t r = (s->vi[20] & 0x7FFFFFu) | 0x3F800000u;
                uint32_t arr[4] = {r, r, r, r};
                vu_vset(ft, dest, arr);
                return true;
            }
            case 0x42:
                s->vi[20] = (s->vf[fs * 4 + ((ins >> 21) & 3u)] & 0x7FFFFFu) | 0x3F800000u;
                return true;
            case 0x43:
                s->vi[20] = ((s->vi[20] ^ s->vf[fs * 4 + ((ins >> 21) & 3u)]) & 0x7FFFFFu) | 0x3F800000u;
                return true;
            default: return false;
        }
    }

    int32_t vu_lower(uint32_t ins, uint32_t pc) {
        uint32_t op = ins >> 25;
        uint32_t dest = (ins >> 21) & 0xFu, ft = (ins >> 16) & 31u, fs = (ins >> 11) & 31u;
        uint32_t it = ft & 0xFu, is_ = fs & 0xFu;
        int32_t imm11 = static_cast<int32_t>(ins & 0x7FFu);
        int32_t simm11 = (imm11 & 0x400) ? (imm11 - 0x800) : imm11;
        if (op == 0x40u) {
            uint32_t fn = ins & 63u;
            if (fn < 0x3Cu) {
                uint32_t id_ = (ins >> 6) & 0xFu;
                uint32_t a = s->vi[is_] & 0xFFFFu, b = s->vi[it] & 0xFFFFu;
                uint32_t v = 0, t = 0;
                if (fn == 0x30u) { v = a + b; t = id_; }
                else if (fn == 0x31u) { v = a - b; t = id_; }
                else if (fn == 0x32u) {
                    int32_t imm5 = static_cast<int32_t>((ins >> 6) & 31u);
                    if (imm5 & 16) imm5 -= 32;
                    v = static_cast<uint32_t>(static_cast<int32_t>(a) + imm5); t = it;
                }
                else if (fn == 0x34u) { v = a & b; t = id_; }
                else if (fn == 0x35u) { v = a | b; t = id_; }
                else { char buf[64]; std::snprintf(buf, sizeof(buf), "VU lower fn 0x%x", fn); set_unsupported(buf); return -1; }
                if (t) { vu_backup_vi(t); s->vi[t] = v & 0xFFFFu; }
                return -1;
            }
            uint32_t op2 = (fn & 3u) | (((ins >> 6) & 0x1Fu) << 2);
            if (vu_common_lower(op2, ins, false)) return -1;
            if (op2 == 0x64u || op2 == 0x68u || op2 == 0x69u || op2 == 0x6Cu || op2 >= 0x70u) {
                if (op2 == 0x69u && it) s->vi[it] = 0;
                return -1;
            }
            char buf[64]; std::snprintf(buf, sizeof(buf), "VU lower special 0x%x", op2);
            set_unsupported(buf);
            return -1;
        }
        if (op == 0x00u || op == 0x01u || op == 0x04u || op == 0x05u) {
            uint32_t base = (op == 0x01u) ? s->vi[it] : s->vi[is_];
            uint32_t a = ((base + static_cast<uint32_t>(simm11)) & 0xFFu) * 16u;
            if (op == 0x00u) {
                uint32_t tmp[4]; std::memcpy(tmp, s->vu_data + a, 16);
                vu_vset(ft, dest, tmp);
            } else if (op == 0x01u) {
                uint32_t tmp[4]; std::memcpy(tmp, s->vu_data + a, 16);
                for (int i = 0; i < 4; ++i) if (dest & (8u >> i)) tmp[i] = s->vf[fs * 4 + i];
                std::memcpy(s->vu_data + a, tmp, 16);
            } else if (op == 0x04u) {
                if (it) {
                    uint32_t val = s->vi[it];
                    for (int i = 0; i < 4; ++i) {
                        if (dest & (8u >> i)) { uint16_t h; std::memcpy(&h, s->vu_data + a + 4 * i, 2); val = h; }
                    }
                    s->vi[it] = val;
                }
            } else {
                uint32_t wv = s->vi[it] & 0xFFFFu;
                for (int i = 0; i < 4; ++i) if (dest & (8u >> i)) std::memcpy(s->vu_data + a + 4 * i, &wv, 4);
            }
            return -1;
        }
        if (op == 0x08u || op == 0x09u) {
            uint32_t imm15 = ((ins >> 10) & 0x7800u) | (ins & 0x7FFu);
            if (it) {
                vu_backup_vi(it);
                s->vi[it] = (op == 0x08u ? (s->vi[is_] + imm15) : (s->vi[is_] - imm15)) & 0xFFFFu;
            }
            return -1;
        }
        if (op >= 0x10u && op <= 0x1Cu) {
            uint32_t imm24 = ins & 0xFFFFFFu;
            uint32_t clip = s->vi[18] & 0xFFFFFFu;
            uint32_t mac = s->vi[17] & 0xFFFFu, st = s->vi[16] & 0xFFFu;
            uint32_t imm12 = ((ins >> 10) & 0x800u) | (ins & 0x7FFu);
            switch (op) {
                case 0x10: s->vi[1] = (clip == imm24) ? 1u : 0u; break;
                case 0x11: s->vu_clipflag = imm24; break;
                case 0x12: s->vi[1] = ((clip & imm24) != 0u) ? 1u : 0u; break;
                case 0x13: s->vi[1] = ((clip | imm24) == 0xFFFFFFu) ? 1u : 0u; break;
                case 0x14: if (it) s->vi[it] = (st == imm12) ? 1u : 0u; break;
                case 0x15: s->vu_statusflag = (imm12 & 0xFC0u) | (s->vu_statusflag & 0x3Fu); break;
                case 0x16: if (it) s->vi[it] = st & imm12; break;
                case 0x17: if (it) s->vi[it] = st | imm12; break;
                case 0x18: if (it) s->vi[it] = (mac == (s->vi[is_] & 0xFFFFu)) ? 1u : 0u; break;
                case 0x1A: if (it) s->vi[it] = mac & (s->vi[is_] & 0xFFFFu); break;
                case 0x1B: if (it) s->vi[it] = mac | (s->vi[is_] & 0xFFFFu); break;
                case 0x1C: if (it) s->vi[it] = clip & 0xFFFu; break;
                default: break;
            }
            return -1;
        }
        if (op == 0x20u || op == 0x21u) {
            if (op == 0x21u && it) s->vi[it] = (pc + 2u) & 0xFFFFu;
            return static_cast<int32_t>((static_cast<int32_t>(pc) + 1 + simm11) & 0x1FF);
        }
        if (op == 0x24u || op == 0x25u) {
            uint32_t tgt = s->vi[is_] & 0x1FFu;
            if (op == 0x25u && it) s->vi[it] = (pc + 2u) & 0xFFFFu;
            return static_cast<int32_t>(tgt);
        }
        if (op >= 0x28u && op <= 0x2Fu) {
            int16_t a = vu_read_branch_vi(is_), b = vu_read_branch_vi(it);
            bool cond = false;
            switch (op) {
                case 0x28: cond = (a == b); break;
                case 0x29: cond = (a != b); break;
                case 0x2C: cond = (a < 0); break;
                case 0x2D: cond = (a > 0); break;
                case 0x2E: cond = (a <= 0); break;
                case 0x2F: cond = (a >= 0); break;
                default: {
                    char buf[64]; std::snprintf(buf, sizeof(buf), "VU branch op 0x%x", op);
                    set_unsupported(buf); return -1;
                }
            }
            return cond ? static_cast<int32_t>((static_cast<int32_t>(pc) + 1 + simm11) & 0x1FF) : -1;
        }
        char buf[64]; std::snprintf(buf, sizeof(buf), "VU lower op 0x%x", op);
        set_unsupported(buf);
        return -1;
    }

    void vu_run_micro(uint32_t start) {
        uint32_t pc = start & 0x1FFu;
        int32_t branch_to = -1;
        bool end_after = false;
        s->vu_mac = s->vi[17] & 0xFFFFu;
        s->vu_statusflag = s->vi[16] & 0xFFFu;
        s->vu_clipflag = s->vi[18] & 0xFFFFFFu;
        s->vi[22] = s->vu_q;
        fmac_head = fmac_tail = 0;
        fdiv.active = false;
        vi_bk_cycles = 0;

        uint64_t n = 0;
        while (!failed) {
            if (++n > 200000) { set_unsupported("VU0 microprogram did not end"); return; }
            uint32_t lo, up;
            std::memcpy(&lo, s->vu_micro + pc * 8u, 4);
            std::memcpy(&up, s->vu_micro + pc * 8u + 4u, 4);
            s->vu_cycle += 1;
            uint64_t cycles_before = s->vu_cycle - 1;

            uint32_t up_code = up & 0x07FFFFFFu;
            VuRegsInfo ur = vu_upper_regs(up_code);
            if (ur.pipe == VU_PIPE_FMAC) {
                vu_test_fmac_stall(ur.vf_r0, ur.vf_r0xyzw);
                vu_test_fmac_stall(ur.vf_r1, ur.vf_r1xyzw);
            }

            bool is_i = (up & 0x80000000u) != 0;
            VuRegsInfo lr;
            if (!is_i) {
                lr = vu_lower_regs(lo);
                if (lr.pipe == VU_PIPE_FMAC) {
                    vu_test_fmac_stall(lr.vf_r0, lr.vf_r0xyzw);
                    vu_test_fmac_stall(lr.vf_r1, lr.vf_r1xyzw);
                } else if (lr.pipe == VU_PIPE_FDIV) {
                    vu_test_fmac_stall(lr.vf_r0, lr.vf_r0xyzw);
                    vu_test_fmac_stall(lr.vf_r1, lr.vf_r1xyzw);
                    if (fdiv.active) {
                        uint64_t nxt = fdiv.sCycle + fdiv.lat;
                        if (nxt > s->vu_cycle) s->vu_cycle = nxt;
                    }
                }
            }

            vu_flush_ready_pipes();
            if (vi_bk_cycles > 0) {
                uint64_t elapsed = s->vu_cycle - cycles_before;
                vi_bk_cycles = elapsed >= static_cast<uint64_t>(vi_bk_cycles) ? 0 : (vi_bk_cycles - static_cast<int>(elapsed));
            }

            VuUpperWrite uw = vu_upper(up_code);
            if (failed) return;
            int32_t tgt = -1;
            if (is_i) {
                s->vi[21] = lo;
            } else {
                bool discard = (ur.vf_w && lr.vf_w == ur.vf_w) || ((ur.flagreg & VU_FLAG_CLIP) && (lr.flagreg & VU_FLAG_CLIP));
                if (!discard) tgt = vu_lower(lo, pc);
                if (failed) return;
            }
            vu_apply(uw, false);

            if (ur.pipe == VU_PIPE_FMAC || lr.pipe == VU_PIPE_FMAC) {
                fmac_q[fmac_tail] = {
                    s->vu_cycle,
                    ur.pipe == VU_PIPE_FMAC ? ur.vf_w : 0u, ur.pipe == VU_PIPE_FMAC ? ur.vf_wxyzw : 0u,
                    lr.pipe == VU_PIPE_FMAC ? lr.vf_w : 0u, lr.pipe == VU_PIPE_FMAC ? lr.vf_wxyzw : 0u,
                    ur.flagreg | lr.flagreg, s->vu_mac, s->vu_statusflag, s->vu_clipflag
                };
                fmac_tail = (fmac_tail + 1) & 7;
            }

            if (end_after) {
                vi_bk_cycles = 0;
                vu_flush_all_pipes();
                s->vu_icount += n;
                return;
            }
            if (up & 0x40000000u) end_after = true;
            if (branch_to >= 0) { pc = static_cast<uint32_t>(branch_to) & 0x1FFu; branch_to = -1; }
            else pc = (pc + 1u) & 0x1FFu;
            if (tgt >= 0) branch_to = tgt;
        }
    }

    void exec_cop2(uint32_t ins, uint32_t rs, uint32_t rt, uint32_t rd, uint32_t fn) {
        s->vu_cycle += 1;
        if (!(rs & 0x10u)) {
            if (rs == 1) {
                uint64_t lo64 = static_cast<uint64_t>(s->vf[rd * 4]) | (static_cast<uint64_t>(s->vf[rd * 4 + 1]) << 32);
                uint64_t hi64 = static_cast<uint64_t>(s->vf[rd * 4 + 2]) | (static_cast<uint64_t>(s->vf[rd * 4 + 3]) << 32);
                w128(rt, lo64, hi64);
            } else if (rs == 5) {
                uint64_t lo64 = r64(rt), hi64 = r64h(rt);
                uint32_t vals[4] = {
                    static_cast<uint32_t>(lo64), static_cast<uint32_t>(lo64 >> 32),
                    static_cast<uint32_t>(hi64), static_cast<uint32_t>(hi64 >> 32)
                };
                vu_vset(rd, 0xFu, vals);
            } else if (rs == 2) { // cfc2
                if (rd == 20) w32(rt, s->vi[20] & 0x7FFFFFu);
                else if (rd == 22) w32(rt, s->vu_q);
                else if (rd < 16) w32(rt, s->vi[rd] & 0xFFFFu);
                else w32(rt, s->vi[rd]);
            } else if (rs == 6) { // ctc2
                uint32_t v = r32(rt);
                if (rd == 0 || rd == 17 || rd == 26 || rd == 29) {}
                else if (rd == 16) {
                    s->vi[16] = (s->vi[16] & 0x3Fu) | (v & 0xFC0u);
                    s->vu_statusflag = (s->vu_statusflag & 0x3Fu) | (v & 0xFC0u);
                } else if (rd == 18) {
                    s->vi[18] = s->vu_clipflag = v & 0xFFFFFFu;
                } else if (rd == 20) {
                    s->vi[20] = (v & 0x7FFFFFu) | 0x3F800000u;
                } else if (rd == 22) {
                    s->vu_q = s->vi[22] = v;
                } else if (rd == 27) {
                    s->vi[27] = v & 0xFFFFu;
                } else if (rd == 28) {
                    s->vi[28] = v & 0x0C0Cu;
                    if (v & 2u) vu_reset_regs();
                } else if (rd < 16) {
                    s->vi[rd] = v & 0xFFFFu;
                } else {
                    s->vi[rd] = v;
                }
            } else if (rs == 8) {
                do_branch((rt & 1u) == 0u, ins & 0xFFFFu, (rt & 2u) != 0u);
            } else {
                char buf[64]; std::snprintf(buf, sizeof(buf), "cop2 rs %u (%08X)", rs, ins);
                set_unsupported(buf);
            }
            return;
        }
        if (fn == 0x38u || fn == 0x39u) {
            uint32_t start = (fn == 0x38u) ? ((ins >> 6) & 0x7FFFu) : s->vi[27];
            vu_run_micro(start);
            return;
        }
        if (fn < 0x3Cu) {
            if (fn == 0x30u || fn == 0x31u || fn == 0x32u || fn == 0x34u || fn == 0x35u) {
                uint32_t it = (ins >> 16) & 0xFu, is_ = (ins >> 11) & 0xFu, id_ = (ins >> 6) & 0xFu;
                uint32_t a = s->vi[is_] & 0xFFFFu, b = s->vi[it] & 0xFFFFu;
                uint32_t v = 0, tgt = 0;
                if (fn == 0x32u) {
                    int32_t imm5 = static_cast<int32_t>((ins >> 6) & 31u);
                    if (imm5 & 16) imm5 -= 32;
                    v = static_cast<uint32_t>(static_cast<int32_t>(a) + imm5); tgt = it;
                } else if (fn == 0x30u) { v = a + b; tgt = id_; }
                else if (fn == 0x31u) { v = a - b; tgt = id_; }
                else if (fn == 0x34u) { v = a & b; tgt = id_; }
                else { v = a | b; tgt = id_; }
                if (tgt) s->vi[tgt] = v & 0xFFFFu;
                return;
            }
            VuUpperWrite w = vu_upper(ins);
            if (!failed) vu_apply(w, true);
            return;
        }
        uint32_t op2 = (fn & 3u) | (((ins >> 6) & 0x1Fu) << 2);
        if (op2 < 0x30u) {
            VuUpperWrite w = vu_upper(ins);
            if (!failed) vu_apply(w, true);
        } else if (!vu_common_lower(op2, ins, true)) {
            char buf[64]; std::snprintf(buf, sizeof(buf), "VU0 macro op 0x%x", op2);
            set_unsupported(buf);
        }
    }

    // ---------------- MMI helpers ----------------
    static inline int32_t sat32(int64_t v) { return v > 0x7FFFFFFFLL ? 0x7FFFFFFF : (v < -0x80000000LL ? static_cast<int32_t>(0x80000000u) : static_cast<int32_t>(v)); }
    static inline int16_t sat16(int32_t v) { return v > 0x7FFF ? 0x7FFF : (v < -0x8000 ? static_cast<int16_t>(0x8000) : static_cast<int16_t>(v)); }
    static inline int8_t  sat8 (int32_t v) { return v > 0x7F ? 0x7F : (v < -0x80 ? static_cast<int8_t>(0x80) : static_cast<int8_t>(v)); }

    void exec_mmi0(uint32_t sub, uint32_t rs, uint32_t rt, uint32_t rd) {
        uint8_t a[16], b[16], d[16];
        std::memcpy(a, &s->gpr[rs * 2], 16);
        std::memcpy(b, &s->gpr[rt * 2], 16);
        std::memset(d, 0, 16);
        auto* aw = reinterpret_cast<uint32_t*>(a); auto* bw = reinterpret_cast<uint32_t*>(b); auto* dw = reinterpret_cast<uint32_t*>(d);
        auto* asw = reinterpret_cast<int32_t*>(a); auto* bsw = reinterpret_cast<int32_t*>(b);
        auto* ah = reinterpret_cast<uint16_t*>(a); auto* bh = reinterpret_cast<uint16_t*>(b); auto* dh = reinterpret_cast<uint16_t*>(d);
        auto* ash = reinterpret_cast<int16_t*>(a); auto* bsh = reinterpret_cast<int16_t*>(b);
        auto* asb = reinterpret_cast<int8_t*>(a);  auto* bsb = reinterpret_cast<int8_t*>(b);
        switch (sub) {
            case 0: for (int i = 0; i < 4; ++i) dw[i] = aw[i] + bw[i]; break;
            case 1: for (int i = 0; i < 4; ++i) dw[i] = aw[i] - bw[i]; break;
            case 2: for (int i = 0; i < 4; ++i) dw[i] = asw[i] > bsw[i] ? 0xFFFFFFFFu : 0u; break;
            case 3: for (int i = 0; i < 4; ++i) dw[i] = asw[i] > bsw[i] ? aw[i] : bw[i]; break;
            case 4: for (int i = 0; i < 8; ++i) dh[i] = ah[i] + bh[i]; break;
            case 5: for (int i = 0; i < 8; ++i) dh[i] = ah[i] - bh[i]; break;
            case 6: for (int i = 0; i < 8; ++i) dh[i] = ash[i] > bsh[i] ? 0xFFFFu : 0u; break;
            case 7: for (int i = 0; i < 8; ++i) dh[i] = ash[i] > bsh[i] ? ah[i] : bh[i]; break;
            case 8: for (int i = 0; i < 16; ++i) d[i] = a[i] + b[i]; break;
            case 9: for (int i = 0; i < 16; ++i) d[i] = a[i] - b[i]; break;
            case 10: for (int i = 0; i < 16; ++i) d[i] = asb[i] > bsb[i] ? 0xFFu : 0u; break;
            case 16: for (int i = 0; i < 4; ++i) dw[i] = static_cast<uint32_t>(sat32(static_cast<int64_t>(asw[i]) + bsw[i])); break;
            case 17: for (int i = 0; i < 4; ++i) dw[i] = static_cast<uint32_t>(sat32(static_cast<int64_t>(asw[i]) - bsw[i])); break;
            case 18: dw[0]=bw[0]; dw[1]=aw[0]; dw[2]=bw[1]; dw[3]=aw[1]; break;
            case 19: dw[0]=bw[0]; dw[1]=bw[2]; dw[2]=aw[0]; dw[3]=aw[2]; break;
            case 20: for (int i = 0; i < 8; ++i) dh[i] = static_cast<uint16_t>(sat16(static_cast<int32_t>(ash[i]) + bsh[i])); break;
            case 21: for (int i = 0; i < 8; ++i) dh[i] = static_cast<uint16_t>(sat16(static_cast<int32_t>(ash[i]) - bsh[i])); break;
            case 22: for (int i = 0; i < 4; ++i) { dh[2*i]=bh[i]; dh[2*i+1]=ah[i]; } break;
            case 23: for (int i = 0; i < 4; ++i) { dh[i]=bh[2*i]; dh[4+i]=ah[2*i]; } break;
            case 24: for (int i = 0; i < 16; ++i) d[i] = static_cast<uint8_t>(sat8(static_cast<int32_t>(asb[i]) + bsb[i])); break;
            case 25: for (int i = 0; i < 16; ++i) d[i] = static_cast<uint8_t>(sat8(static_cast<int32_t>(asb[i]) - bsb[i])); break;
            case 26: for (int i = 0; i < 8; ++i) { d[2*i]=b[i]; d[2*i+1]=a[i]; } break;
            case 27: for (int i = 0; i < 8; ++i) { d[i]=b[2*i]; d[8+i]=a[2*i]; } break;
            case 30: for (int i = 0; i < 4; ++i) {
                uint32_t x = bw[i];
                dw[i] = ((x & 0x1Fu) << 3) | ((x & 0x3E0u) << 6) | ((x & 0x7C00u) << 9) | ((x & 0x8000u) << 16);
            } break;
            case 31: for (int i = 0; i < 4; ++i) {
                uint32_t x = bw[i];
                dw[i] = ((x >> 3) & 0x1Fu) | ((x >> 6) & 0x3E0u) | ((x >> 9) & 0x7C00u) | ((x >> 16) & 0x8000u);
            } break;
            default: { char buf[64]; std::snprintf(buf, sizeof(buf), "mmi0 %u", sub); set_unsupported(buf); return; }
        }
        if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
    }

    void exec_mmi1(uint32_t sub, uint32_t rs, uint32_t rt, uint32_t rd) {
        uint8_t a[16], b[16], d[16];
        std::memcpy(a, &s->gpr[rs * 2], 16);
        std::memcpy(b, &s->gpr[rt * 2], 16);
        std::memset(d, 0, 16);
        auto* aw = reinterpret_cast<uint32_t*>(a); auto* bw = reinterpret_cast<uint32_t*>(b); auto* dw = reinterpret_cast<uint32_t*>(d);
        auto* asw = reinterpret_cast<int32_t*>(a); auto* bsw = reinterpret_cast<int32_t*>(b);
        auto* ah = reinterpret_cast<uint16_t*>(a); auto* bh = reinterpret_cast<uint16_t*>(b); auto* dh = reinterpret_cast<uint16_t*>(d);
        auto* ash = reinterpret_cast<int16_t*>(a); auto* bsh = reinterpret_cast<int16_t*>(b);
        switch (sub) {
            case 1: for (int i = 0; i < 4; ++i) dw[i] = bw[i] == 0x80000000u ? 0x7FFFFFFFu : static_cast<uint32_t>(bsw[i] < 0 ? -bsw[i] : bsw[i]); break;
            case 2: for (int i = 0; i < 4; ++i) dw[i] = aw[i] == bw[i] ? 0xFFFFFFFFu : 0u; break;
            case 3: for (int i = 0; i < 4; ++i) dw[i] = asw[i] < bsw[i] ? aw[i] : bw[i]; break;
            case 4: for (int i = 0; i < 4; ++i) dh[i] = ah[i] - bh[i]; for (int i = 4; i < 8; ++i) dh[i] = ah[i] + bh[i]; break;
            case 5: for (int i = 0; i < 8; ++i) dh[i] = bh[i] == 0x8000u ? 0x7FFFu : static_cast<uint16_t>(bsh[i] < 0 ? -bsh[i] : bsh[i]); break;
            case 6: for (int i = 0; i < 8; ++i) dh[i] = ah[i] == bh[i] ? 0xFFFFu : 0u; break;
            case 7: for (int i = 0; i < 8; ++i) dh[i] = ash[i] < bsh[i] ? ah[i] : bh[i]; break;
            case 10: for (int i = 0; i < 16; ++i) d[i] = a[i] == b[i] ? 0xFFu : 0u; break;
            case 16: for (int i = 0; i < 4; ++i) { uint64_t t = static_cast<uint64_t>(aw[i]) + bw[i]; dw[i] = t > 0xFFFFFFFFULL ? 0xFFFFFFFFu : static_cast<uint32_t>(t); } break;
            case 17: for (int i = 0; i < 4; ++i) dw[i] = aw[i] > bw[i] ? (aw[i] - bw[i]) : 0u; break;
            case 18: dw[0]=bw[2]; dw[1]=aw[2]; dw[2]=bw[3]; dw[3]=aw[3]; break;
            case 20: for (int i = 0; i < 8; ++i) { uint32_t t = static_cast<uint32_t>(ah[i]) + bh[i]; dh[i] = t > 0xFFFFu ? 0xFFFFu : static_cast<uint16_t>(t); } break;
            case 21: for (int i = 0; i < 8; ++i) dh[i] = ah[i] > bh[i] ? (ah[i] - bh[i]) : 0u; break;
            case 22: for (int i = 0; i < 4; ++i) { dh[2*i]=bh[4+i]; dh[2*i+1]=ah[4+i]; } break;
            case 24: for (int i = 0; i < 16; ++i) { uint32_t t = static_cast<uint32_t>(a[i]) + b[i]; d[i] = t > 0xFFu ? 0xFFu : static_cast<uint8_t>(t); } break;
            case 25: for (int i = 0; i < 16; ++i) d[i] = a[i] > b[i] ? (a[i] - b[i]) : 0u; break;
            case 26: for (int i = 0; i < 8; ++i) { d[2*i]=b[8+i]; d[2*i+1]=a[8+i]; } break;
            case 27: { // qfsrv
                uint32_t sh = (s->sa & 0xFu) * 8u;
                uint64_t blo = r64(rt), bhi = r64h(rt), alo = r64(rs), ahi = r64h(rs);
                uint64_t rlo, rhi;
                if (sh == 0) { rlo = blo; rhi = bhi; }
                else if (sh < 64) { rlo = (blo >> sh) | (bhi << (64 - sh)); rhi = (bhi >> sh) | (alo << (64 - sh)); }
                else if (sh == 64) { rlo = bhi; rhi = alo; }
                else { rlo = (bhi >> (sh - 64)) | (alo << (128 - sh)); rhi = (alo >> (sh - 64)) | (ahi << (128 - sh)); }
                w128(rd, rlo, rhi);
                return;
            }
            default: { char buf[64]; std::snprintf(buf, sizeof(buf), "mmi1 %u", sub); set_unsupported(buf); return; }
        }
        if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
    }

    void exec_mmi2(uint32_t sub, uint32_t rs, uint32_t rt, uint32_t rd) {
        uint8_t a[16], b[16], d[16];
        std::memcpy(a, &s->gpr[rs * 2], 16);
        std::memcpy(b, &s->gpr[rt * 2], 16);
        std::memset(d, 0, 16);
        auto* aw = reinterpret_cast<uint32_t*>(a); auto* bw = reinterpret_cast<uint32_t*>(b); auto* dw = reinterpret_cast<uint32_t*>(d);
        auto* asw = reinterpret_cast<int32_t*>(a); auto* bsw = reinterpret_cast<int32_t*>(b);
        auto* ah = reinterpret_cast<uint16_t*>(a); auto* bh = reinterpret_cast<uint16_t*>(b); auto* dh = reinterpret_cast<uint16_t*>(d);
        auto* ash = reinterpret_cast<int16_t*>(a); auto* bsh = reinterpret_cast<int16_t*>(b);
        auto* lo32 = reinterpret_cast<uint32_t*>(s->lo); auto* hi32 = reinterpret_cast<uint32_t*>(s->hi);
        switch (sub) {
            case 0: { // pmaddw
                for (int dd = 0; dd < 2; ++dd) {
                    int ss = dd * 2;
                    int64_t tmp = static_cast<int64_t>(asw[ss]) * static_cast<int64_t>(bsw[ss]);
                    int64_t tmp2 = tmp + (static_cast<int64_t>(static_cast<int32_t>(hi32[ss])) << 32);
                    if (ss == 0 && ((bsw[ss] & 0x7FFFFFFF) == 0 || (bsw[ss] & 0x7FFFFFFF) == 0x7FFFFFFF) && asw[ss] != bsw[ss])
                        tmp2 += 0x70000000LL;
                    int32_t q = static_cast<int32_t>(tmp2 / 4294967295LL);
                    int32_t lv = static_cast<int32_t>(static_cast<uint32_t>(tmp)) + static_cast<int32_t>(lo32[ss]);
                    s->lo[dd] = static_cast<uint64_t>(static_cast<int64_t>(lv));
                    s->hi[dd] = static_cast<uint64_t>(static_cast<int64_t>(q));
                    dw[dd * 2] = static_cast<uint32_t>(lv);
                    dw[dd * 2 + 1] = static_cast<uint32_t>(q);
                }
                if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
                return;
            }
            case 2: case 3: { // psllvw / psrlvw
                uint64_t r0 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sub == 2 ? (bw[0] << (aw[0] & 31)) : (bw[0] >> (aw[0] & 31)))));
                uint64_t r1 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sub == 2 ? (bw[2] << (aw[2] & 31)) : (bw[2] >> (aw[2] & 31)))));
                w128(rd, r0, r1);
                return;
            }
            case 4: { // pmsubw
                for (int dd = 0; dd < 2; ++dd) {
                    int ss = dd * 2;
                    int64_t tmp = static_cast<int64_t>(asw[ss]) * static_cast<int64_t>(bsw[ss]);
                    int64_t tmp2 = (static_cast<int64_t>(static_cast<int32_t>(hi32[ss])) << 32) - tmp;
                    int32_t q = static_cast<int32_t>(tmp2 / 4294967295LL);
                    int32_t lv = static_cast<int32_t>(lo32[ss]) - static_cast<int32_t>(static_cast<uint32_t>(tmp));
                    s->lo[dd] = static_cast<uint64_t>(static_cast<int64_t>(lv));
                    s->hi[dd] = static_cast<uint64_t>(static_cast<int64_t>(q));
                    dw[dd * 2] = static_cast<uint32_t>(lv);
                    dw[dd * 2 + 1] = static_cast<uint32_t>(q);
                }
                if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
                return;
            }
            case 8: w128(rd, s->hi[0], s->hi[1]); return;
            case 9: w128(rd, s->lo[0], s->lo[1]); return;
            case 10: for (int i = 0; i < 4; ++i) { dh[2*i]=bh[i]; dh[2*i+1]=ah[4+i]; } break;
            case 12: { // pmultw
                uint64_t p0 = static_cast<uint64_t>(static_cast<int64_t>(asw[0]) * bsw[0]);
                uint64_t p1 = static_cast<uint64_t>(static_cast<int64_t>(asw[2]) * bsw[2]);
                set_lohi(0, static_cast<int32_t>(p0), static_cast<int32_t>(p0 >> 32));
                set_lohi(1, static_cast<int32_t>(p1), static_cast<int32_t>(p1 >> 32));
                w128(rd, p0, p1);
                return;
            }
            case 13: do_div(0, aw[0], bw[0], true); do_div(1, aw[2], bw[2], true); return;
            case 14: w128(rd, r64(rt), r64(rs)); return;
            case 16: case 20: case 28: { // pmaddh / pmsubh / pmulth
                int32_t p[8];
                for (int i = 0; i < 8; ++i) p[i] = static_cast<int32_t>(ash[i]) * static_cast<int32_t>(bsh[i]);
                uint32_t* dsts[8] = {&lo32[0], &lo32[1], &hi32[0], &hi32[1], &lo32[2], &lo32[3], &hi32[2], &hi32[3]};
                for (int i = 0; i < 8; ++i) {
                    if (sub == 28) *dsts[i] = static_cast<uint32_t>(p[i]);
                    else if (sub == 16) *dsts[i] += static_cast<uint32_t>(p[i]);
                    else *dsts[i] -= static_cast<uint32_t>(p[i]);
                }
                dw[0]=lo32[0]; dw[1]=hi32[0]; dw[2]=lo32[2]; dw[3]=hi32[2];
                break;
            }
            case 17: case 21: { // phmadh / phmsbh
                auto do_pair = [&](uint32_t* arr, int dd, int n) {
                    int32_t p1 = static_cast<int32_t>(ash[n+1]) * static_cast<int32_t>(bsh[n+1]);
                    int32_t p0 = static_cast<int32_t>(ash[n]) * static_cast<int32_t>(bsh[n]);
                    arr[dd] = static_cast<uint32_t>(sub == 17 ? (p1 + p0) : (p1 - p0));
                    arr[dd + 1] = sub == 17 ? static_cast<uint32_t>(p1) : ~static_cast<uint32_t>(p1);
                };
                do_pair(lo32, 0, 0); do_pair(hi32, 0, 2); do_pair(lo32, 2, 4); do_pair(hi32, 2, 6);
                dw[0]=lo32[0]; dw[1]=hi32[0]; dw[2]=lo32[2]; dw[3]=hi32[2];
                break;
            }
            case 18: w128(rd, r64(rs) & r64(rt), r64h(rs) & r64h(rt)); return;
            case 19: w128(rd, r64(rs) ^ r64(rt), r64h(rs) ^ r64h(rt)); return;
            case 26: dh[0]=bh[2]; dh[1]=bh[1]; dh[2]=bh[0]; dh[3]=bh[3]; dh[4]=bh[6]; dh[5]=bh[5]; dh[6]=bh[4]; dh[7]=bh[7]; break;
            case 27: dh[0]=bh[3]; dh[1]=bh[2]; dh[2]=bh[1]; dh[3]=bh[0]; dh[4]=bh[7]; dh[5]=bh[6]; dh[6]=bh[5]; dh[7]=bh[4]; break;
            case 29: { // pdivbw
                int16_t d16 = bsh[0];
                for (int i = 0; i < 4; ++i) {
                    if (aw[i] == 0x80000000u && bh[0] == 0xFFFFu) { lo32[i] = 0x80000000u; hi32[i] = 0u; }
                    else if (d16 != 0) { lo32[i] = static_cast<uint32_t>(asw[i] / d16); hi32[i] = static_cast<uint32_t>(asw[i] % d16); }
                    else { lo32[i] = asw[i] < 0 ? 1u : 0xFFFFFFFFu; hi32[i] = aw[i]; }
                }
                return;
            }
            case 30: dw[0]=bw[2]; dw[1]=bw[1]; dw[2]=bw[0]; dw[3]=bw[3]; break;
            case 31: dw[0]=bw[1]; dw[1]=bw[2]; dw[2]=bw[0]; dw[3]=bw[3]; break;
            default: { char buf[64]; std::snprintf(buf, sizeof(buf), "mmi2 %u", sub); set_unsupported(buf); return; }
        }
        if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
    }

    void exec_mmi3(uint32_t sub, uint32_t rs, uint32_t rt, uint32_t rd) {
        uint8_t a[16], b[16], d[16];
        std::memcpy(a, &s->gpr[rs * 2], 16);
        std::memcpy(b, &s->gpr[rt * 2], 16);
        std::memset(d, 0, 16);
        auto* aw = reinterpret_cast<uint32_t*>(a); auto* bw = reinterpret_cast<uint32_t*>(b); auto* dw = reinterpret_cast<uint32_t*>(d);
        auto* bsw = reinterpret_cast<int32_t*>(b);
        auto* ah = reinterpret_cast<uint16_t*>(a); auto* bh = reinterpret_cast<uint16_t*>(b); auto* dh = reinterpret_cast<uint16_t*>(d);
        auto* lo32 = reinterpret_cast<uint32_t*>(s->lo); auto* hi32 = reinterpret_cast<uint32_t*>(s->hi);
        switch (sub) {
            case 0: { // pmadduw
                uint64_t r0 = ((static_cast<uint64_t>(hi32[0]) << 32) | lo32[0]) + static_cast<uint64_t>(aw[0]) * bw[0];
                uint64_t r1 = ((static_cast<uint64_t>(hi32[2]) << 32) | lo32[2]) + static_cast<uint64_t>(aw[2]) * bw[2];
                set_lohi(0, static_cast<int32_t>(r0), static_cast<int32_t>(r0 >> 32));
                set_lohi(1, static_cast<int32_t>(r1), static_cast<int32_t>(r1 >> 32));
                w128(rd, r0, r1);
                return;
            }
            case 3: { // psravw
                uint64_t r0 = static_cast<uint64_t>(static_cast<int64_t>(bsw[0] >> (aw[0] & 31)));
                uint64_t r1 = static_cast<uint64_t>(static_cast<int64_t>(bsw[2] >> (aw[2] & 31)));
                w128(rd, r0, r1);
                return;
            }
            case 8: s->hi[0] = r64(rs); s->hi[1] = r64h(rs); return;
            case 9: s->lo[0] = r64(rs); s->lo[1] = r64h(rs); return;
            case 10: for (int i = 0; i < 4; ++i) { dh[2*i]=bh[2*i]; dh[2*i+1]=ah[2*i]; } break;
            case 12: { // pmultuw
                uint64_t p0 = static_cast<uint64_t>(aw[0]) * bw[0];
                uint64_t p1 = static_cast<uint64_t>(aw[2]) * bw[2];
                set_lohi(0, static_cast<int32_t>(p0), static_cast<int32_t>(p0 >> 32));
                set_lohi(1, static_cast<int32_t>(p1), static_cast<int32_t>(p1 >> 32));
                w128(rd, p0, p1);
                return;
            }
            case 13: do_div(0, aw[0], bw[0], false); do_div(1, aw[2], bw[2], false); return;
            case 14: w128(rd, r64h(rs), r64h(rt)); return;
            case 18: w128(rd, r64(rs) | r64(rt), r64h(rs) | r64h(rt)); return;
            case 19: w128(rd, ~(r64(rs) | r64(rt)), ~(r64h(rs) | r64h(rt))); return;
            case 26: dh[0]=bh[0]; dh[1]=bh[2]; dh[2]=bh[1]; dh[3]=bh[3]; dh[4]=bh[4]; dh[5]=bh[6]; dh[6]=bh[5]; dh[7]=bh[7]; break;
            case 27: dh[0]=dh[1]=dh[2]=dh[3]=bh[0]; dh[4]=dh[5]=dh[6]=dh[7]=bh[4]; break;
            case 30: dw[0]=bw[0]; dw[1]=bw[2]; dw[2]=bw[1]; dw[3]=bw[3]; break;
            default: { char buf[64]; std::snprintf(buf, sizeof(buf), "mmi3 %u", sub); set_unsupported(buf); return; }
        }
        if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
    }

    void exec_mmi(uint32_t rs, uint32_t rt, uint32_t rd, uint32_t sa, uint32_t fn) {
        switch (fn) {
            case 0: case 1: case 32: case 33: { // madd/maddu/madd1/maddu1
                int pipe = (fn >= 32) ? 1 : 0;
                uint64_t acc = (static_cast<uint64_t>(static_cast<uint32_t>(s->hi[pipe])) << 32) | static_cast<uint32_t>(s->lo[pipe]);
                uint64_t res = (fn == 0 || fn == 32)
                    ? static_cast<uint64_t>(static_cast<int64_t>(acc) + static_cast<int64_t>(rs32(rs)) * rs32(rt))
                    : (acc + static_cast<uint64_t>(r32(rs)) * r32(rt));
                set_lohi(pipe, static_cast<int32_t>(res), static_cast<int32_t>(res >> 32));
                w32(rd, static_cast<uint32_t>(res));
                break;
            }
            case 4: { // plzcw
                auto clsb = [](uint32_t v) -> uint32_t {
                    uint32_t sbit = v >> 31, n = 0;
                    for (int bit = 30; bit >= 0; --bit) { if (((v >> bit) & 1u) == sbit) ++n; else break; }
                    return n;
                };
                uint64_t v = r64(rs);
                w64(rd, static_cast<uint64_t>(clsb(static_cast<uint32_t>(v))) | (static_cast<uint64_t>(clsb(static_cast<uint32_t>(v >> 32))) << 32));
                break;
            }
            case 8: exec_mmi0(sa, rs, rt, rd); break;
            case 9: exec_mmi2(sa, rs, rt, rd); break;
            case 16: w64(rd, s->hi[1]); break;
            case 17: s->hi[1] = r64(rs); break;
            case 18: w64(rd, s->lo[1]); break;
            case 19: s->lo[1] = r64(rs); break;
            case 24: case 25: { // mult1 / multu1
                uint64_t p = (fn == 24)
                    ? static_cast<uint64_t>(static_cast<int64_t>(rs32(rs)) * rs32(rt))
                    : (static_cast<uint64_t>(r32(rs)) * r32(rt));
                set_lohi(1, static_cast<int32_t>(p), static_cast<int32_t>(p >> 32));
                w32(rd, static_cast<uint32_t>(p));
                break;
            }
            case 26: case 27: do_div(1, r32(rs), r32(rt), fn == 26); break;
            case 40: exec_mmi1(sa, rs, rt, rd); break;
            case 41: exec_mmi3(sa, rs, rt, rd); break;
            case 48: { // pmfhl
                auto* lo32 = reinterpret_cast<uint32_t*>(s->lo); auto* hi32 = reinterpret_cast<uint32_t*>(s->hi);
                uint8_t d[16];
                auto* dw = reinterpret_cast<uint32_t*>(d); auto* dh = reinterpret_cast<uint16_t*>(d); auto* dd = reinterpret_cast<uint64_t*>(d);
                if (sa == 0) { dw[0]=lo32[0]; dw[1]=hi32[0]; dw[2]=lo32[2]; dw[3]=hi32[2]; }
                else if (sa == 1) { dw[0]=lo32[1]; dw[1]=hi32[1]; dw[2]=lo32[3]; dw[3]=hi32[3]; }
                else if (sa == 2) {
                    for (int k = 0; k < 2; ++k) {
                        int idx = k * 2;
                        int64_t v64 = static_cast<int64_t>((static_cast<uint64_t>(hi32[idx]) << 32) | lo32[idx]);
                        if (v64 >= 0x7FFFFFFFLL) dd[k] = 0x7FFFFFFFULL;
                        else if (v64 <= -0x80000000LL) dd[k] = 0xFFFFFFFF80000000ULL;
                        else dd[k] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(lo32[idx])));
                    }
                } else if (sa == 3) {
                    auto* l16 = reinterpret_cast<uint16_t*>(s->lo); auto* h16 = reinterpret_cast<uint16_t*>(s->hi);
                    dh[0]=l16[0]; dh[1]=l16[2]; dh[2]=h16[0]; dh[3]=h16[2];
                    dh[4]=l16[4]; dh[5]=l16[6]; dh[6]=h16[4]; dh[7]=h16[6];
                } else if (sa == 4) {
                    auto cl = [](uint32_t u) -> uint16_t {
                        int32_t v = static_cast<int32_t>(u);
                        return v > 0x7FFF ? 0x7FFFu : (v < -0x8000 ? 0x8000u : static_cast<uint16_t>(v));
                    };
                    dh[0]=cl(lo32[0]); dh[1]=cl(lo32[1]); dh[2]=cl(hi32[0]); dh[3]=cl(hi32[1]);
                    dh[4]=cl(lo32[2]); dh[5]=cl(lo32[3]); dh[6]=cl(hi32[2]); dh[7]=cl(hi32[3]);
                } else { char buf[64]; std::snprintf(buf, sizeof(buf), "pmfhl.%u", sa); set_unsupported(buf); return; }
                if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
                break;
            }
            case 49: { // pmthl
                if (sa == 0) {
                    auto* a = reinterpret_cast<uint32_t*>(&s->gpr[rs * 2]);
                    auto* lo32 = reinterpret_cast<uint32_t*>(s->lo); auto* hi32 = reinterpret_cast<uint32_t*>(s->hi);
                    lo32[0] = a[0]; hi32[0] = a[1]; lo32[2] = a[2]; hi32[2] = a[3];
                }
                break;
            }
            case 52: case 54: case 55: { // psllh / psrlh / psrah
                uint32_t sh = sa & 0xFu;
                uint16_t b[8], d[8]; std::memcpy(b, &s->gpr[rt * 2], 16);
                if (fn == 52) for (int i = 0; i < 8; ++i) d[i] = static_cast<uint16_t>(b[i] << sh);
                else if (fn == 54) for (int i = 0; i < 8; ++i) d[i] = static_cast<uint16_t>(b[i] >> sh);
                else for (int i = 0; i < 8; ++i) d[i] = static_cast<uint16_t>(static_cast<int16_t>(b[i]) >> sh);
                if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
                break;
            }
            case 60: case 62: case 63: { // psllw / psrlw / psraw
                uint32_t sh = sa & 31u;
                uint32_t b[4], d[4]; std::memcpy(b, &s->gpr[rt * 2], 16);
                if (fn == 60) for (int i = 0; i < 4; ++i) d[i] = b[i] << sh;
                else if (fn == 62) for (int i = 0; i < 4; ++i) d[i] = b[i] >> sh;
                else for (int i = 0; i < 4; ++i) d[i] = static_cast<uint32_t>(static_cast<int32_t>(b[i]) >> sh);
                if (rd) std::memcpy(&s->gpr[rd * 2], d, 16);
                break;
            }
            default: {
                char buf[64]; std::snprintf(buf, sizeof(buf), "mmi fn 0x%x", fn);
                set_unsupported(buf);
                break;
            }
        }
    }

    // ---------------- SPECIAL ----------------
    void exec_special(uint32_t rs, uint32_t rt, uint32_t rd, uint32_t sa, uint32_t fn) {
        switch (fn) {
            case 0: w32(rd, r32(rt) << sa); break;
            case 2: w32(rd, r32(rt) >> sa); break;
            case 3: w32(rd, static_cast<uint32_t>(rs32(rt) >> sa)); break;
            case 4: w32(rd, r32(rt) << (r32(rs) & 31u)); break;
            case 6: w32(rd, r32(rt) >> (r32(rs) & 31u)); break;
            case 7: w32(rd, static_cast<uint32_t>(rs32(rt) >> (r32(rs) & 31u))); break;
            case 8: nnpc = r32(rs); break;
            case 9: { uint32_t t = r32(rs); w64(rd, s->pc + 8u); nnpc = t; break; }
            case 10: if (r64(rt) == 0) w64(rd, r64(rs)); break;
            case 11: if (r64(rt) != 0) w64(rd, r64(rs)); break;
            case 12:
                sc->events.push_back({2u, static_cast<uint32_t>(rs32(3)), r32(4), r32(5), r32(6), r32(7), 0ULL, 0ULL});
                w64(2, 0);
                break;
            case 13: { char buf[64]; std::snprintf(buf, sizeof(buf), "break at %08X", s->pc); set_unsupported(buf); break; }
            case 15: break; // sync
            case 16: w64(rd, s->hi[0]); break;
            case 17: s->hi[0] = r64(rs); break;
            case 18: w64(rd, s->lo[0]); break;
            case 19: s->lo[0] = r64(rs); break;
            case 20: w64(rd, r64(rt) << (r32(rs) & 63u)); break;
            case 22: w64(rd, r64(rt) >> (r32(rs) & 63u)); break;
            case 23: w64(rd, static_cast<uint64_t>(rs64(rt) >> (r32(rs) & 63u))); break;
            case 24: case 25: {
                uint64_t p = (fn == 24)
                    ? static_cast<uint64_t>(static_cast<int64_t>(rs32(rs)) * rs32(rt))
                    : (static_cast<uint64_t>(r32(rs)) * r32(rt));
                set_lohi(0, static_cast<int32_t>(p), static_cast<int32_t>(p >> 32));
                w32(rd, static_cast<uint32_t>(p));
                break;
            }
            case 26: case 27: do_div(0, r32(rs), r32(rt), fn == 26); break;
            case 28: case 29: case 30: case 31: set_unsupported("dmult/ddiv (not an R5900 instruction)"); break;
            case 32: case 33: w32(rd, r32(rs) + r32(rt)); break;
            case 34: case 35: w32(rd, r32(rs) - r32(rt)); break;
            case 36: w64(rd, r64(rs) & r64(rt)); break;
            case 37: w64(rd, r64(rs) | r64(rt)); break;
            case 38: w64(rd, r64(rs) ^ r64(rt)); break;
            case 39: w64(rd, ~(r64(rs) | r64(rt))); break;
            case 40: w64(rd, s->sa); break;
            case 41: s->sa = r32(rs) & 0xFu; break;
            case 42: w64(rd, rs64(rs) < rs64(rt) ? 1ULL : 0ULL); break;
            case 43: w64(rd, r64(rs) < r64(rt) ? 1ULL : 0ULL); break;
            case 44: case 45: w64(rd, r64(rs) + r64(rt)); break;
            case 46: case 47: w64(rd, r64(rs) - r64(rt)); break;
            case 48: case 49: case 50: case 51: case 54: break;
            case 52: if (r64(rs) == r64(rt)) set_unsupported("teq trap"); break;
            case 56: w64(rd, r64(rt) << sa); break;
            case 58: w64(rd, r64(rt) >> sa); break;
            case 59: w64(rd, static_cast<uint64_t>(rs64(rt) >> sa)); break;
            case 60: w64(rd, r64(rt) << (sa + 32u)); break;
            case 62: w64(rd, r64(rt) >> (sa + 32u)); break;
            case 63: w64(rd, static_cast<uint64_t>(rs64(rt) >> (sa + 32u))); break;
            default: {
                char buf[64]; std::snprintf(buf, sizeof(buf), "special fn 0x%x", fn);
                set_unsupported(buf);
                break;
            }
        }
    }

    // ---------------- Top-level instruction execute ----------------
    inline void exec_insn(uint32_t ins) {
        uint32_t op = ins >> 26;
        uint32_t rs = (ins >> 21) & 31u, rt = (ins >> 16) & 31u, rd = (ins >> 11) & 31u;
        uint32_t sa = (ins >> 6) & 31u, fn = ins & 63u, imm = ins & 0xFFFFu;
        int64_t simm = static_cast<int64_t>(static_cast<int16_t>(imm));
        switch (op) {
            case 0: exec_special(rs, rt, rd, sa, fn); break;
            case 1: { // REGIMM
                int64_t v = rs64(rs);
                bool cond = false;
                if (rt == 0 || rt == 2 || rt == 16 || rt == 18) cond = (v < 0);
                else if (rt == 1 || rt == 3 || rt == 17 || rt == 19) cond = (v >= 0);
                else if (rt == 0x18u) { s->sa = (r32(rs) ^ imm) & 15u; return; }
                else if (rt == 0x19u) { s->sa = ((r32(rs) ^ imm) & 7u) * 2u; return; }
                else { char buf[64]; std::snprintf(buf, sizeof(buf), "regimm 0x%x", rt); set_unsupported(buf); return; }
                if (rt >= 16) w64(31, s->pc + 8u);
                do_branch(cond, imm, rt == 2 || rt == 3 || rt == 18 || rt == 19);
                break;
            }
            case 2: case 3:
                if (op == 3) w64(31, s->pc + 8u);
                nnpc = ((s->pc + 4u) & 0xF0000000u) | ((ins & 0x03FFFFFFu) << 2);
                break;
            case 4:  do_branch(r64(rs) == r64(rt), imm, false); break;
            case 5:  do_branch(r64(rs) != r64(rt), imm, false); break;
            case 6:  do_branch(rs64(rs) <= 0, imm, false); break;
            case 7:  do_branch(rs64(rs) > 0, imm, false); break;
            case 8: case 9: w32(rt, r32(rs) + static_cast<uint32_t>(simm)); break;
            case 10: w64(rt, rs64(rs) < simm ? 1ULL : 0ULL); break;
            case 11: w64(rt, r64(rs) < static_cast<uint64_t>(simm) ? 1ULL : 0ULL); break;
            case 12: w64(rt, r64(rs) & imm); break;
            case 13: w64(rt, r64(rs) | imm); break;
            case 14: w64(rt, r64(rs) ^ imm); break;
            case 15: w32(rt, imm << 16); break;
            case 16: // COP0
                if (rs == 0) w64(rt, 0);
                else if (rs == 4 || (rs == 16 && (fn == 0x38u || fn == 0x39u))) {}
                else { char buf[64]; std::snprintf(buf, sizeof(buf), "cop0 %08X", ins); set_unsupported(buf); }
                break;
            case 17: exec_cop1(ins, rs, rt, rd, sa, fn, imm); break;
            case 18: exec_cop2(ins, rs, rt, rd, fn); break;
            case 20: do_branch(r64(rs) == r64(rt), imm, true); break;
            case 21: do_branch(r64(rs) != r64(rt), imm, true); break;
            case 22: do_branch(rs64(rs) <= 0, imm, true); break;
            case 23: do_branch(rs64(rs) > 0, imm, true); break;
            case 24: case 25: w64(rt, r64(rs) + static_cast<uint64_t>(simm)); break;
            case 26: { // ldl
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint64_t d = read64(a & ~7u); if (failed) return;
                uint32_t sh = (7u - (a & 7u)) * 8u;
                uint64_t mask = sh ? ((1ULL << sh) - 1ULL) : 0ULL;
                w64(rt, (r64(rt) & mask) | (d << sh));
                break;
            }
            case 27: { // ldr
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint64_t d = read64(a & ~7u); if (failed) return;
                uint32_t sh = (a & 7u) * 8u;
                uint64_t mask = ~(0xFFFFFFFFFFFFFFFFULL >> sh);
                w64(rt, (r64(rt) & mask) | (d >> sh));
                break;
            }
            case 28: exec_mmi(rs, rt, rd, sa, fn); break;
            case 30: { // lq
                uint32_t a = (r32(rs) + static_cast<uint32_t>(simm)) & ~15u;
                uint64_t tmp[2]; if (!read_bytes(a, 16, tmp)) return;
                w128(rt, tmp[0], tmp[1]);
                break;
            }
            case 31: { // sq
                uint32_t a = (r32(rs) + static_cast<uint32_t>(simm)) & ~15u;
                write_bytes(a, 16, &s->gpr[rt * 2]);
                break;
            }
            case 32: { uint8_t v = read8(r32(rs) + static_cast<uint32_t>(simm)); if (!failed) w64(rt, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int8_t>(v)))); break; }
            case 33: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 1u, "lh"); if (failed) return; uint16_t v = read16(a); if (!failed) w64(rt, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(v)))); break; }
            case 34: { // lwl
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint32_t d = read32(a & ~3u); if (failed) return;
                uint32_t sh = (3u - (a & 3u)) * 8u;
                uint32_t mask = sh ? ((1u << sh) - 1u) : 0u;
                w32(rt, (r32(rt) & mask) | (d << sh));
                break;
            }
            case 35: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 3u, "lw"); if (failed) return; uint32_t v = read32(a); if (!failed) w32(rt, v); break; }
            case 36: { uint8_t v = read8(r32(rs) + static_cast<uint32_t>(simm)); if (!failed) w64(rt, v); break; }
            case 37: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 1u, "lhu"); if (failed) return; uint16_t v = read16(a); if (!failed) w64(rt, v); break; }
            case 38: { // lwr (PCSX2: shift==0 sign-extends; shift>0 preserves bits 63..32)
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint32_t d = read32(a & ~3u); if (failed) return;
                uint32_t sh = (a & 3u) * 8u;
                if (sh == 0u) w32(rt, d);
                else {
                    uint32_t mask = ~(0xFFFFFFFFu >> sh);
                    uint32_t lo32 = (r32(rt) & mask) | (d >> sh);
                    w64(rt, (r64(rt) & 0xFFFFFFFF00000000ULL) | lo32);
                }
                break;
            }
            case 39: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 3u, "lwu"); if (failed) return; uint32_t v = read32(a); if (!failed) w64(rt, v); break; }
            case 40: { uint8_t v = static_cast<uint8_t>(r32(rt)); write_bytes(r32(rs) + static_cast<uint32_t>(simm), 1, &v); break; }
            case 41: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 1u, "sh"); if (failed) return; uint16_t v = static_cast<uint16_t>(r32(rt)); write_bytes(a, 2, &v); break; }
            case 42: { // swl
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint32_t wv = read32(a & ~3u); if (failed) return;
                uint32_t sh = (3u - (a & 3u)) * 8u; uint32_t m = 0xFFFFFFFFu >> sh;
                uint32_t nv = (wv & ~m) | (r32(rt) >> sh);
                write_bytes(a & ~3u, 4, &nv);
                break;
            }
            case 43: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 3u, "sw"); if (failed) return; uint32_t v = r32(rt); write_bytes(a, 4, &v); break; }
            case 44: { // sdl
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint64_t dv = read64(a & ~7u); if (failed) return;
                uint32_t sh = (7u - (a & 7u)) * 8u; uint64_t m = 0xFFFFFFFFFFFFFFFFULL >> sh;
                uint64_t nv = (dv & ~m) | (r64(rt) >> sh);
                write_bytes(a & ~7u, 8, &nv);
                break;
            }
            case 45: { // sdr
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint64_t dv = read64(a & ~7u); if (failed) return;
                uint32_t sh = (a & 7u) * 8u; uint64_t m = 0xFFFFFFFFFFFFFFFFULL << sh;
                uint64_t nv = (dv & ~m) | (r64(rt) << sh);
                write_bytes(a & ~7u, 8, &nv);
                break;
            }
            case 46: { // swr
                uint32_t a = r32(rs) + static_cast<uint32_t>(simm);
                uint32_t wv = read32(a & ~3u); if (failed) return;
                uint32_t sh = (a & 3u) * 8u; uint32_t m = 0xFFFFFFFFu << sh;
                uint32_t nv = (wv & ~m) | (r32(rt) << sh);
                write_bytes(a & ~3u, 4, &nv);
                break;
            }
            case 47: case 51: break; // cache, pref
            case 49: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 3u, "lwc1"); if (failed) return; uint32_t v = read32(a); if (!failed) s->fpr[rt] = v; break; }
            case 0x36: { // lqc2
                uint32_t a = (r32(rs) + static_cast<uint32_t>(simm)) & ~15u;
                uint32_t tmp[4]; if (!read_bytes(a, 16, tmp)) return;
                vu_vset(rt, 0xFu, tmp);
                break;
            }
            case 55: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 7u, "ld"); if (failed) return; uint64_t v = read64(a); if (!failed) w64(rt, v); break; }
            case 57: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 3u, "swc1"); if (failed) return; write_bytes(a, 4, &s->fpr[rt]); break; }
            case 0x3E: { // sqc2
                uint32_t a = (r32(rs) + static_cast<uint32_t>(simm)) & ~15u;
                write_bytes(a, 16, &s->vf[rt * 4]);
                break;
            }
            case 63: { uint32_t a = r32(rs) + static_cast<uint32_t>(simm); check_align(a, 7u, "sd"); if (failed) return; uint64_t v = r64(rt); write_bytes(a, 8, &v); break; }
            default: {
                char buf[64]; std::snprintf(buf, sizeof(buf), "opcode 0x%x at %08X (%08X)", op, s->pc, ins);
                set_unsupported(buf);
                break;
            }
        }
    }

    // ---------------- _Tracer helper ----------------
    void setup_tracer() {
        uint32_t sz = 1024;
        while (sz < s->trace_entry_count * 2u) sz <<= 1;
        sc->tr_ht.assign(sz, {0xFFFFFFFFu, -1, 0});
        sc->tr_ht_mask = sz - 1u;
        for (uint32_t i = 0; i < s->trace_entry_count; ++i) {
            uint32_t pc = s->trace_entries[i].pc;
            uint32_t h = (pc * 2654435761u >> 4) & sc->tr_ht_mask;
            while (sc->tr_ht[h].pc != 0xFFFFFFFFu) h = (h + 1u) & sc->tr_ht_mask;
            sc->tr_ht[h] = {pc, s->trace_entries[i].func_id, s->trace_entries[i].is_entry};
        }
        sc->tr_ring.assign(s->tracer_ring_cap ? s->tracer_ring_cap : 4096u, 0u);
    }

    inline void trace_tree_pc(uint32_t pc) {
        uint32_t h = (pc * 2654435761u >> 4) & sc->tr_ht_mask;
        while (sc->tr_ht[h].pc != 0xFFFFFFFFu) {
            if (sc->tr_ht[h].pc == pc) {
                int32_t fid = sc->tr_ht[h].func_id;
                bool is_e = sc->tr_ht[h].is_entry != 0;
                if (!(s->tracer_last_func_id == fid && (s->tracer_n - s->tracer_last_n) < 24)) {
                    TraceEventOut ev{};
                    ev.func_id = fid;
                    ev.site = s->tracer_p2;
                    ev.has_args = is_e ? 1 : 0;
                    if (is_e) {
                        uint32_t stk_lo = s->tracer_sp0 - 0x80000u;
                        uint32_t stk_hi = s->tracer_sp0 + 0x1000u;
                        for (int k = 0; k < 4; ++k) {
                            uint32_t v = r32(4u + k);
                            ev.args[k] = v;
                            ev.is_stk[k] = (v >= stk_lo && v < stk_hi) ? 1 : 0;
                        }
                    }
                    sc->tr_events.push_back(ev);
                    s->tracer_last_func_id = fid;
                }
                s->tracer_last_n = s->tracer_n;
                break;
            }
            h = (h + 1u) & sc->tr_ht_mask;
        }
        uint32_t cap = static_cast<uint32_t>(sc->tr_ring.size());
        if (cap) {
            sc->tr_ring[sc->tr_ring_pos] = pc;
            if (++sc->tr_ring_pos == cap) sc->tr_ring_pos = 0;
            sc->tr_ring_total++;
        }
        s->tracer_p2 = s->tracer_p1;
        s->tracer_p1 = pc;
        s->tracer_n += 1;
    }

    void run() {
        sc->reset_for_run();
        for (uint32_t i = 0; i < s->io_in_count; ++i) sc->io_map.push_back(s->io_in[i]);
        if (s->trace_mode == 2) setup_tracer();

        s->gpr[0] = s->gpr[1] = 0;
        s->gpr[62] = RET_MAGIC;
        s->gpr[63] = 0;
        s->vf[0] = s->vf[1] = s->vf[2] = 0u;
        s->vf[3] = 0x3F800000u;
        s->vi[0] = 0u;
        s->status = 0;
        s->err_msg[0] = '\0';

        // difftest.attach_hw: the IPU is built from the captured registers (its constructor DMA-reads the
        // buffered bitstream) before the call, after the tracking reset so those reads/missing pages count
        if (s->ipu_native && s->ipu_hw) {
            if (!ipu_dev_init(static_cast<Ipu*>(s->ipu_native), *this, s->ipu_hw)) {
                sc->finalize_outputs(s);
                return;
            }
        }

        uint32_t pc = s->entry;
        uint32_t npc = pc + 4u;
        uint8_t tmode = s->trace_mode;

        while (true) {
            if (__builtin_expect(pc == RET_MAGIC, 0)) {
                sc->finalize_outputs(s);
                return;
            }
            s->icount += 1;
            if (__builtin_expect(s->icount > s->max_insns, 0)) {
                char buf[96]; std::snprintf(buf, sizeof(buf), "instruction budget exceeded at %08X", pc);
                set_err(1, buf);
                sc->finalize_outputs(s);
                return;
            }
            s->pc = pc;
            uint32_t ins = 0;
            if (__builtin_expect(!read_bytes(pc, 4, &ins, true), 0)) {
                sc->finalize_outputs(s);
                return;
            }
            if (__builtin_expect(tmode != 0, 0)) {
                if (tmode == 1) sc->mark_pc(pc);
                else trace_tree_pc(pc);
            }
            nnpc = npc + 4u;
            skip = false;
            exec_insn(ins);
            if (__builtin_expect(failed, 0)) {
                sc->finalize_outputs(s);
                return;
            }
            if (skip) { pc = npc + 4u; npc = npc + 8u; }
            else { pc = npc; npc = nnpc; }
        }
    }
};

// ================================================================================
// Native IPU (port of ps2tr/ipu.py) + bridges used by R5900Core::read_bytes / write_bytes / run
// ================================================================================
#include "ipu_native.h"

void Ipu::mem_read16(uint32_t a, uint8_t* dst) { if (!c->read_bytes(a, 16, dst)) throw IpuMemFault{}; }
void Ipu::mem_write16(uint32_t a, const uint8_t* src) { if (!c->write_bytes(a, 16, src)) throw IpuMemFault{}; }

template <typename F>
static bool ipu_guarded(Ipu* ipu, R5900Core& c, F&& fn) {
    set_mxcsr(c.saved_mxcsr);          // the model's float math (IDCT, CSC) runs like Python: round-to-nearest
    bool ok = true;
    ipu->c = &c;
    try {
        fn();
    } catch (IpuVlcError& e) {         // escaped VLCError (unmodelled DMA tag): Python raises it out of the call
        c.set_err(4, e.msg.c_str());
        ok = false;
    } catch (IpuMemFault&) {           // unmapped DMA address: the core already holds Unsupported
        ok = false;
    } catch (IpuStarved&) {            // cannot happen (Starved is always caught in retry); be safe
        c.set_unsupported("IPU model: Starved escaped");
        ok = false;
    }
    set_mxcsr(MXCSR_CHOP);
    return ok && !c.failed;
}

static bool ipu_dev_read(Ipu* ipu, R5900Core& c, uint32_t key, uint32_t n, void* dst) {
    return ipu_guarded(ipu, c, [&] { ipu->read(key, n, static_cast<uint8_t*>(dst)); });
}
static bool ipu_dev_write(Ipu* ipu, R5900Core& c, uint32_t key, uint32_t n, uint64_t lo) {
    return ipu_guarded(ipu, c, [&] { ipu->write(key, n, lo); });
}
static void ipu_dev_other_dma(Ipu* ipu, uint32_t key, uint64_t lo) { ipu->other_dma(key, lo); }
static bool ipu_dev_init(Ipu* ipu, R5900Core& c, const uint64_t* hw) {
    return ipu_guarded(ipu, c, [&] { ipu->init(hw); });
}

// State exchange with a Python ps2tr.ipu.IPU object (Machine.call path: the Python object stays the owner)
struct IpuStateIO {
    uint64_t data, ctrl, cmd_word, dstat;
    uint64_t d3[3], d4[4], spr8[5], spr9[5];
    int64_t pending, bit;
    int64_t dc_pred[3];
    int32_t iq[128];
    int32_t vq[16];
    uint32_t th0, th1, d4_end;
    uint32_t buf_len, out_len, log_len;
};

PS2TR_EXPORT void r5900_ipu_set_idct_table(const double* c64) {
    for (int x = 0; x < 8; ++x) for (int u = 0; u < 8; ++u) g_ipu_idct_c[x][u] = c64[x * 8 + u];
    g_ipu_idct_set = true;
}
PS2TR_EXPORT int32_t r5900_ipu_ready() { return g_ipu_idct_set ? 1 : 0; }
PS2TR_EXPORT void* r5900_ipu_create() { return new Ipu(); }
PS2TR_EXPORT void r5900_ipu_destroy(void* p) { delete static_cast<Ipu*>(p); }
PS2TR_EXPORT void r5900_ipu_set(void* p, const IpuStateIO* io, const uint8_t* buf, const uint8_t* out) {
    Ipu* u = static_cast<Ipu*>(p);
    u->data = io->data; u->ctrl = io->ctrl; u->cmd_word = io->cmd_word; u->dstat = io->dstat;
    std::memcpy(u->d3, io->d3, sizeof(u->d3)); std::memcpy(u->d4, io->d4, sizeof(u->d4));
    std::memcpy(u->spr8, io->spr8, sizeof(u->spr8)); std::memcpy(u->spr9, io->spr9, sizeof(u->spr9));
    u->pending = io->pending; u->bit = io->bit;
    std::memcpy(u->dc_pred, io->dc_pred, sizeof(u->dc_pred));
    std::memcpy(u->iq, io->iq, sizeof(u->iq)); std::memcpy(u->vq, io->vq, sizeof(u->vq));
    u->th0 = io->th0; u->th1 = io->th1; u->d4_end = io->d4_end != 0;
    u->buf.assign(buf, buf + io->buf_len);
    u->out.assign(out, out + io->out_len);
    u->out_head = 0;
    u->log.clear();
}
PS2TR_EXPORT void r5900_ipu_get(void* p, IpuStateIO* io) {
    Ipu* u = static_cast<Ipu*>(p);
    io->data = u->data; io->ctrl = u->ctrl; io->cmd_word = u->cmd_word; io->dstat = u->dstat;
    std::memcpy(io->d3, u->d3, sizeof(u->d3)); std::memcpy(io->d4, u->d4, sizeof(u->d4));
    std::memcpy(io->spr8, u->spr8, sizeof(u->spr8)); std::memcpy(io->spr9, u->spr9, sizeof(u->spr9));
    io->pending = u->pending; io->bit = u->bit;
    std::memcpy(io->dc_pred, u->dc_pred, sizeof(u->dc_pred));
    std::memcpy(io->iq, u->iq, sizeof(u->iq)); std::memcpy(io->vq, u->vq, sizeof(u->vq));
    io->th0 = u->th0; io->th1 = u->th1; io->d4_end = u->d4_end ? 1 : 0;
    io->buf_len = static_cast<uint32_t>(u->buf.size());
    io->out_len = static_cast<uint32_t>(u->out_size());
    io->log_len = static_cast<uint32_t>(u->log.size());
}
PS2TR_EXPORT void r5900_ipu_get_data(void* p, uint8_t* buf, uint8_t* out, int64_t* log) {
    Ipu* u = static_cast<Ipu*>(p);
    if (buf && !u->buf.empty()) std::memcpy(buf, u->buf.data(), u->buf.size());
    if (out && u->out_size()) std::memcpy(out, u->out.data() + u->out_head, u->out_size());
    if (log && !u->log.empty()) std::memcpy(log, u->log.data(), u->log.size() * sizeof(int64_t));
}

struct MxcsrGuard {
    uint32_t saved;
    MxcsrGuard() : saved(_mm_getcsr()) { set_mxcsr(MXCSR_CHOP); }
    ~MxcsrGuard() { set_mxcsr(saved); }
};

PS2TR_EXPORT int32_t r5900_run(FastState* st) {
    MxcsrGuard guard;
    R5900Core core{};
    core.s = st;
    core.sc = &g_scratch;
    core.saved_mxcsr = guard.saved;
    core.run();
    return st->status;
}

// ================================================================================
// Persistent FastContext: O(dirty_pages) sparse copy-on-write RAM + C++ compare
// Powers replay, replayall, vary, and varyall with zero 32 MB copies per run!
// ================================================================================

static constexpr int32_t CTX_MATCH    = 0;
static constexpr int32_t CTX_MISMATCH = 1;
static constexpr int32_t CTX_ORIG_ERR = 2;
static constexpr int32_t CTX_C_ERR    = 3;
static constexpr int32_t CTX_NEED_IPU = 4;
static constexpr int32_t CTX_REJECTED = 5;

struct CtxMutation {
    uint8_t kind;   // 0 = mem ('m'), 1 = gpr ('r'), 2 = fpr ('f')
    uint8_t width;  // 1, 2, 4, 8 (for mem)
    uint16_t reg;   // reg idx (for gpr/fpr)
    uint32_t addr;  // key (for mem)
    uint64_t val;   // new value
};

struct CtxPairResult {
    int32_t verdict;        // CTX_MATCH / CTX_MISMATCH / CTX_ORIG_ERR / CTX_C_ERR / CTX_NEED_IPU / CTX_REJECTED
    uint32_t orig_v0_32;
    uint32_t c_v0_32;
    uint32_t orig_written;  // byte count written by orig
    uint32_t orig_events;   // event count of orig
    uint64_t orig_icount;
    uint64_t c_icount;
    uint8_t has_new_cov;
    uint8_t is_same;
    uint16_t pad;
    uint32_t read_rec_count;
    ReadRec* read_recs;
};

struct CtxBaseRegs {
    uint64_t gpr[64];
    uint64_t hi[2];
    uint64_t lo[2];
    uint32_t fpr[32];
    uint32_t fcr31;
    uint32_t vf[128];
    uint32_t vi[32];
    uint32_t vu_acc[4];
    uint32_t vu_q;
    uint32_t vu_mac;
    uint32_t vu_statusflag;
    uint32_t vu_clipflag;
    uint32_t has_hw;
};

static inline int syscall_arg_count(int32_t num) {
    int32_t a = num < 0 ? -num : num;
    switch (a) {
        case 0x02: case 0x10: case 0x12: return 3;
        case 0x11: case 0x13: case 0x22: case 0x29: case 0x2A: case 0x30: case 0x31:
        case 0x3D: case 0x47: case 0x48: case 0x77: case 0x79: return 2;
        case 0x14: case 0x15: case 0x16: case 0x17: case 0x20: case 0x21: case 0x25:
        case 0x2B: case 0x2C: case 0x33: case 0x34: case 0x37: case 0x38: case 0x40:
        case 0x41: case 0x42: case 0x43: case 0x44: case 0x45: case 0x64: case 0x71:
        case 0x76: case 0x7A: return 1;
        case 0x23: case 0x24: case 0x2F: case 0x32: case 0x3E: case 0x70: case 0x78: return 0;
        case 0x3C: return 4;
        default: return 4;
    }
}

struct FastContext {
    static constexpr uint32_t RAM_BYTES = 0x02000000u;
    static constexpr uint32_t NPAGES = 8192u;

    uint8_t* base_ram = nullptr;
    uint8_t* work_ram = nullptr;
    uint8_t base_spr[0x4000];
    uint8_t work_spr[0x4000];
    uint8_t base_vu_micro[0x1000];
    uint8_t work_vu_micro[0x1000];
    uint8_t base_vu_data[0x1000];
    uint8_t work_vu_data[0x1000];

    // Constant ELF .text overlay (loaded once per worker)
    uint32_t text_lo = 0, text_hi = 0;
    std::vector<uint8_t> text_blob;
    uint8_t text_present[NPAGES];

    // Sample page presence
    bool use_present = false;
    bool prev_was_full = false;
    uint8_t base_present[NPAGES];
    uint8_t work_present[NPAGES];
    uint8_t orig_missing[NPAGES];
    uint8_t c_missing[NPAGES];
    std::vector<uint16_t> prev_sample_pages;

    // Base registers of current sample
    CtxBaseRegs base_regs{};

    // Compiled C segments for current function
    uint32_t c_seg_count = 0;
    uint32_t c_seg_base[16] = {};
    uint32_t c_seg_len[16] = {};
    std::vector<uint8_t> c_seg_base_data[16];
    std::vector<uint8_t> c_seg_work_data[16];

    // Snapshot storage for orig run during pair comparison (only dirty pages!)
    int16_t orig_pg_idx[NPAGES];
    std::vector<uint16_t> orig_w_pages;
    std::vector<uint8_t> orig_snap_pages;   // orig_w_pages.size() * 4096
    std::vector<uint8_t> orig_w_bits;       // orig_w_pages.size() * 512
    uint8_t orig_spr_snap[0x4000];
    uint8_t orig_spr_bits[2048];
    bool orig_spr_dirty = false;
    uint8_t orig_vu_data_snap[0x1000];
    std::vector<FastEvent> orig_events;
    uint64_t orig_gpr[64];
    uint32_t orig_fpr[32];

    // Saved mutated bytes for O(1) undo in vary_case
    struct SavedMutByte { uint32_t addr; uint8_t orig_val; };
    std::vector<SavedMutByte> saved_muts;

    // Vary coverage state (for current sample's function bounds [f_lo, f_hi))
    uint32_t vary_f_lo = 0, vary_f_hi = 0;
    std::vector<uint8_t> cov_all_bits;  // 1 bit per instruction in [f_lo, f_hi)
    std::vector<uint8_t> cov_base_bits;
    uint64_t base_sig_hash = 0;
    uint64_t base_sig_icount = 0;
    uint32_t base_sig_v0 = 0;
    uint32_t base_sig_wbytes = 0;

    // Native IPU (samples with captured I/O registers): one model per side of the pair
    uint64_t hw_vals[22] = {};
    bool native_ipu = false;
    Ipu ipu_o, ipu_c;

    // Scratch used exclusively by this context (no global contention)
    ThreadScratch scratch;
    std::vector<ReadRec> base_reads_out;

    FastContext() {
        base_ram = new uint8_t[RAM_BYTES]();
        work_ram = new uint8_t[RAM_BYTES]();
        std::memset(base_spr, 0, sizeof(base_spr));
        std::memset(work_spr, 0, sizeof(work_spr));
        std::memset(base_vu_micro, 0, sizeof(base_vu_micro));
        std::memset(work_vu_micro, 0, sizeof(work_vu_micro));
        std::memset(base_vu_data, 0, sizeof(base_vu_data));
        std::memset(work_vu_data, 0, sizeof(work_vu_data));
        std::memset(text_present, 0, sizeof(text_present));
        std::memset(base_present, 0, sizeof(base_present));
        std::memset(work_present, 0, sizeof(work_present));
        std::memset(orig_missing, 0, sizeof(orig_missing));
        std::memset(c_missing, 0, sizeof(c_missing));
        std::fill_n(orig_pg_idx, NPAGES, static_cast<int16_t>(-1));
    }

    ~FastContext() {
        delete[] base_ram;
        delete[] work_ram;
    }

    void overlay_text_into_buffers() {
        if (text_blob.empty()) return;
        uint32_t p0 = text_lo >> 12;
        uint32_t p1 = (text_hi + 0xFFFu) >> 12;
        for (uint32_t pg = p0; pg < p1 && pg < NPAGES; ++pg) {
            uint32_t off = (pg - p0) << 12;
            if (off + 4096 <= text_blob.size()) {
                std::memcpy(base_ram + (pg << 12), text_blob.data() + off, 4096);
                std::memcpy(work_ram + (pg << 12), text_blob.data() + off, 4096);
            }
        }
    }

    void set_text(uint32_t lo, const uint8_t* data, uint32_t len) {
        text_lo = lo & ~0xFFFu;
        text_hi = text_lo + len;
        text_blob.assign(data, data + len);
        std::memset(text_present, 0, sizeof(text_present));
        uint32_t p0 = text_lo >> 12;
        uint32_t p1 = (text_hi + 0xFFFu) >> 12;
        for (uint32_t pg = p0; pg < p1 && pg < NPAGES; ++pg) text_present[pg] = 1;
        overlay_text_into_buffers();
    }

    void load_sample(const uint8_t* raw_ram, uint32_t raw_len,
                     const uint32_t* page_list, uint32_t npages,
                     const uint8_t* spr, const uint8_t* vu_micro, const uint8_t* vu_data,
                     const CtxBaseRegs* regs) {
        if (npages > 0) {
            if (prev_was_full) {
                std::memset(base_ram, 0, RAM_BYTES);
                std::memset(work_ram, 0, RAM_BYTES);
                overlay_text_into_buffers();
                prev_was_full = false;
            } else {
                // Zero only pages touched by the previous lazy sample, restoring text if overlapped
                uint32_t tp0 = text_lo >> 12;
                for (uint16_t pg : prev_sample_pages) {
                    if (text_present[pg]) {
                        uint32_t off = (static_cast<uint32_t>(pg) - tp0) << 12;
                        std::memcpy(base_ram + (pg << 12), text_blob.data() + off, 4096);
                        std::memcpy(work_ram + (pg << 12), text_blob.data() + off, 4096);
                    } else {
                        std::memset(base_ram + (pg << 12), 0, 4096);
                        std::memset(work_ram + (pg << 12), 0, 4096);
                    }
                }
            }
            prev_sample_pages.clear();
            std::memcpy(base_present, text_present, NPAGES);
            prev_sample_pages.reserve(npages);
            for (uint32_t i = 0; i < npages; ++i) {
                uint32_t pg = page_list[i];
                if (pg < NPAGES && ((i + 1) << 12) <= raw_len) {
                    std::memcpy(base_ram + (pg << 12), raw_ram + (i << 12), 4096);
                    std::memcpy(work_ram + (pg << 12), raw_ram + (i << 12), 4096);
                    base_present[pg] = 1;
                    prev_sample_pages.push_back(static_cast<uint16_t>(pg));
                }
            }
            std::memcpy(work_present, base_present, NPAGES);
            use_present = true;
        } else {
            uint32_t n = raw_len < RAM_BYTES ? raw_len : RAM_BYTES;
            std::memcpy(base_ram, raw_ram, n);
            std::memcpy(work_ram, raw_ram, n);
            if (n < RAM_BYTES) {
                std::memset(base_ram + n, 0, RAM_BYTES - n);
                std::memset(work_ram + n, 0, RAM_BYTES - n);
            }
            prev_sample_pages.clear();
            prev_was_full = true;
            use_present = false;
        }
        std::memcpy(base_spr, spr, 0x4000);
        std::memcpy(work_spr, spr, 0x4000);
        if (vu_micro) { std::memcpy(base_vu_micro, vu_micro, 0x1000); std::memcpy(work_vu_micro, vu_micro, 0x1000); }
        else { std::memset(base_vu_micro, 0, 0x1000); std::memset(work_vu_micro, 0, 0x1000); }
        if (vu_data) { std::memcpy(base_vu_data, vu_data, 0x1000); std::memcpy(work_vu_data, vu_data, 0x1000); }
        else { std::memset(base_vu_data, 0, 0x1000); std::memset(work_vu_data, 0, 0x1000); }
        base_regs = *regs;
    }

    void set_c_segs(uint32_t count, const uint32_t* bases, const uint8_t* const* ptrs, const uint32_t* lens) {
        c_seg_count = count < 16 ? count : 16;
        for (uint32_t i = 0; i < c_seg_count; ++i) {
            c_seg_base[i] = bases[i];
            c_seg_len[i] = lens[i];
            c_seg_base_data[i].assign(ptrs[i], ptrs[i] + lens[i]);
            c_seg_work_data[i].resize(lens[i]);
        }
    }

    void init_fast_state(FastState& st, uint32_t entry, bool with_c_segs,
                         uint64_t max_insns, uint8_t strict_align,
                         uint8_t* miss_buf, uint8_t track_reads, uint8_t trace_mode, Ipu* ipu) {
        std::memset(&st, 0, sizeof(st));
        std::memcpy(st.gpr, base_regs.gpr, sizeof(st.gpr));
        st.hi[0] = base_regs.hi[0]; st.hi[1] = base_regs.hi[1];
        st.lo[0] = base_regs.lo[0]; st.lo[1] = base_regs.lo[1];
        std::memcpy(st.fpr, base_regs.fpr, sizeof(st.fpr));
        st.fcr31 = base_regs.fcr31;
        st.entry = entry;
        st.max_insns = max_insns;
        std::memcpy(st.vf, base_regs.vf, sizeof(st.vf));
        std::memcpy(st.vi, base_regs.vi, sizeof(st.vi));
        std::memcpy(st.vu_acc, base_regs.vu_acc, sizeof(st.vu_acc));
        st.vu_q = base_regs.vu_q;
        st.vu_mac = base_regs.vu_mac;
        st.vu_statusflag = base_regs.vu_statusflag;
        st.vu_clipflag = base_regs.vu_clipflag;
        st.ram = work_ram;
        st.ram_size = RAM_BYTES;
        st.spr = work_spr;
        st.vu_micro = work_vu_micro;
        st.vu_data = work_vu_data;
        if (with_c_segs) {
            st.extra_count = c_seg_count;
            for (uint32_t i = 0; i < c_seg_count; ++i) {
                std::memcpy(c_seg_work_data[i].data(), c_seg_base_data[i].data(), c_seg_len[i]);
                st.extra_ptr[i] = c_seg_work_data[i].data();
                st.extra_base[i] = c_seg_base[i];
                st.extra_len[i] = c_seg_len[i];
            }
        }
        if (use_present) {
            std::memset(miss_buf, 0, NPAGES);
            st.present_map = work_present;
            st.missing_map = miss_buf;
        }
        if (base_regs.has_hw && native_ipu) {
            st.ipu_native = ipu;
            st.ipu_hw = hw_vals;
        } else {
            st.abort_on_ipu = base_regs.has_hw ? 1 : 0;
        }
        st.strict_align = strict_align;
        st.track_reads = track_reads;
        st.trace_mode = trace_mode;
        st.own_lo = vary_f_lo;
        st.own_hi = vary_f_hi;
    }

    inline void restore_work_from_scratch(uint8_t* miss_buf) {
        for (uint32_t i = 0; i < scratch.n_ram_w_pg; ++i) {
            uint32_t pg = scratch.ram_w_pg_list[i];
            std::memcpy(work_ram + (pg << 12), base_ram + (pg << 12), 4096);
        }
        if (scratch.spr_dirty) std::memcpy(work_spr, base_spr, 0x4000);
        // VU0 microprograms may modify vu_data even without EE writes, so always restore 4 KB (100 ns)
        std::memcpy(work_vu_data, base_vu_data, 0x1000);
        if (use_present) {
            // Restore work_present from base_present (only where missing_map was set)
            for (uint32_t pg = 0; pg < NPAGES; ++pg) {
                if (miss_buf[pg]) work_present[pg] = 0;
            }
        }
    }

    void apply_muts_to_work(const CtxMutation* muts, uint32_t nmuts, FastState& st, bool save_orig) {
        if (save_orig) saved_muts.clear();
        for (uint32_t i = 0; i < nmuts; ++i) {
            const CtxMutation& m = muts[i];
            if (m.kind == 0) {
                uint8_t* buf = (m.addr >= 0x70000000u) ? (work_spr + (m.addr - 0x70000000u)) : (work_ram + m.addr);
                for (uint32_t k = 0; k < m.width; ++k) {
                    if (save_orig) saved_muts.push_back({m.addr + k, buf[k]});
                    buf[k] = static_cast<uint8_t>((m.val >> (8u * k)) & 0xFFu);
                }
            } else if (m.kind == 1) {
                if (m.reg < 32) {
                    st.gpr[m.reg * 2] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(m.val)));
                }
            } else if (m.kind == 2) {
                if (m.reg < 32) st.fpr[m.reg] = static_cast<uint32_t>(m.val);
            }
        }
    }

    void undo_muts_from_work() {
        for (int i = static_cast<int>(saved_muts.size()) - 1; i >= 0; --i) {
            uint32_t a = saved_muts[i].addr;
            if (a >= 0x70000000u) work_spr[a - 0x70000000u] = saved_muts[i].orig_val;
            else work_ram[a] = saved_muts[i].orig_val;
        }
    }

    void snapshot_orig(const FastState& st) {
        std::memcpy(orig_gpr, st.gpr, sizeof(orig_gpr));
        std::memcpy(orig_fpr, st.fpr, sizeof(orig_fpr));
        std::memcpy(orig_vu_data_snap, work_vu_data, 0x1000);
        orig_events = scratch.events;

        orig_w_pages.clear();
        orig_snap_pages.resize(static_cast<size_t>(scratch.n_ram_w_pg) * 4096u);
        orig_w_bits.resize(static_cast<size_t>(scratch.n_ram_w_pg) * 512u);
        for (uint32_t i = 0; i < scratch.n_ram_w_pg; ++i) {
            uint16_t pg = scratch.ram_w_pg_list[i];
            orig_pg_idx[pg] = static_cast<int16_t>(i);
            orig_w_pages.push_back(pg);
            std::memcpy(orig_snap_pages.data() + static_cast<size_t>(i) * 4096u, work_ram + (static_cast<uint32_t>(pg) << 12), 4096);
            std::memcpy(orig_w_bits.data() + static_cast<size_t>(i) * 512u, scratch.ram_w_bits[pg], 512);
        }
        orig_spr_dirty = scratch.spr_dirty;
        if (orig_spr_dirty) {
            std::memcpy(orig_spr_snap, work_spr, 0x4000);
            std::memcpy(orig_spr_bits, scratch.spr_w_bits, 2048);
        }
    }

    void clear_orig_pg_idx() {
        for (uint16_t pg : orig_w_pages) orig_pg_idx[pg] = -1;
    }

    uint64_t compute_written_sig(uint32_t& out_wbytes) {
        // Order-independent hash over sorted written addresses + bytes (FNV-1a 64-bit)
        uint64_t h = 14695981039346656037ULL;
        uint32_t total = 0;
        for (const auto& run : scratch.write_runs) {
            total += run.len;
            uint32_t a = run.addr;
            const uint8_t* p = nullptr;
            if (a < RAM_BYTES) p = work_ram + a;
            else if (a >= 0x70000000u && a < 0x70004000u) p = work_spr + (a - 0x70000000u);
            else if (a >= 0x11004000u && a < 0x11005000u) p = work_vu_data + (a - 0x11004000u);
            for (uint32_t i = 0; i < run.len; ++i) {
                uint32_t k = a + i;
                h ^= k; h *= 1099511628211ULL;
                h ^= p ? p[i] : 0u; h *= 1099511628211ULL;
            }
        }
        out_wbytes = total;
        return h;
    }

    bool compare_orig_vs_c(const FastState& st_c, uint32_t sp0, uint32_t ret_kind,
                           const CtxMutation* muts, uint32_t nmuts) {
        // 1. Return register
        if (ret_kind == 0) {
            if ((orig_gpr[4] & 0xFFFFFFFFULL) != (st_c.gpr[4] & 0xFFFFFFFFULL)) return false;
        } else if (ret_kind == 1) {
            if (orig_gpr[4] != st_c.gpr[4]) return false;
        } else if (ret_kind == 2) {
            if (orig_fpr[0] != st_c.fpr[0]) return false;
        }
        // 2. Callee-saved GPRs (full 128-bit)
        static const uint32_t CALLEE[11] = {16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30};
        for (uint32_t r : CALLEE) {
            if (orig_gpr[r * 2] != st_c.gpr[r * 2] || orig_gpr[r * 2 + 1] != st_c.gpr[r * 2 + 1]) return false;
        }
        // 3. Callee-saved FPRs
        for (uint32_t r = 20; r <= 30; ++r) {
            if (orig_fpr[r] != st_c.fpr[r]) return false;
        }
        // 4. VU0 data memory (4 KB)
        if (std::memcmp(orig_vu_data_snap, work_vu_data, 0x1000) != 0) return false;

        // 5. Written RAM bytes outside dead stack [sp0 - 0x10000, sp0)
        int64_t lo_stack = static_cast<int64_t>(sp0) - 0x10000LL;
        int64_t hi_stack = static_cast<int64_t>(sp0);

        auto get_mut_byte = [&](uint32_t addr, uint8_t base_v) -> uint8_t {
            uint8_t v = base_v;
            for (uint32_t i = 0; i < nmuts; ++i) {
                if (muts[i].kind == 0 && addr >= muts[i].addr && addr < muts[i].addr + muts[i].width) {
                    v = static_cast<uint8_t>((muts[i].val >> (8u * (addr - muts[i].addr))) & 0xFFu);
                }
            }
            return v;
        };

        // Check all pages written by orig
        for (size_t idx = 0; idx < orig_w_pages.size(); ++idx) {
            uint32_t pg = orig_w_pages[idx];
            const uint8_t* ob = orig_w_bits.data() + idx * 512u;
            const uint8_t* op = orig_snap_pages.data() + idx * 4096u;
            const uint8_t* cp = work_ram + (pg << 12);
            const uint8_t* cb = scratch.ram_w_pg[pg] ? scratch.ram_w_bits[pg] : nullptr;
            uint32_t base_a = pg << 12;
            for (uint32_t i = 0; i < 512; ++i) {
                uint8_t m = ob[i] | (cb ? cb[i] : 0u);
                if (!m) continue;
                for (uint32_t b = 0; b < 8; ++b) {
                    if (!(m & (1u << b))) continue;
                    uint32_t o = (i << 3) | b;
                    int64_t addr = static_cast<int64_t>(base_a + o);
                    if (addr >= lo_stack && addr < hi_stack) continue;
                    if (op[o] != cp[o]) return false;
                }
            }
        }
        // Check pages written ONLY by C (not by orig)
        for (uint32_t k = 0; k < scratch.n_ram_w_pg; ++k) {
            uint32_t pg = scratch.ram_w_pg_list[k];
            if (orig_pg_idx[pg] >= 0) continue;  // already checked above
            const uint8_t* cb = scratch.ram_w_bits[pg];
            const uint8_t* bp = base_ram + (pg << 12);
            const uint8_t* cp = work_ram + (pg << 12);
            uint32_t base_a = pg << 12;
            for (uint32_t i = 0; i < 512; ++i) {
                uint8_t m = cb[i];
                if (!m) continue;
                for (uint32_t b = 0; b < 8; ++b) {
                    if (!(m & (1u << b))) continue;
                    uint32_t o = (i << 3) | b;
                    uint32_t addr = base_a + o;
                    int64_t saddr = static_cast<int64_t>(addr);
                    if (saddr >= lo_stack && saddr < hi_stack) continue;
                    uint8_t ov = nmuts ? get_mut_byte(addr, bp[o]) : bp[o];
                    if (ov != cp[o]) return false;
                }
            }
        }
        // Check SPR writes
        if (orig_spr_dirty || scratch.spr_dirty) {
            for (uint32_t i = 0; i < 2048; ++i) {
                uint8_t m = (orig_spr_dirty ? orig_spr_bits[i] : 0u) | (scratch.spr_dirty ? scratch.spr_w_bits[i] : 0u);
                if (!m) continue;
                for (uint32_t b = 0; b < 8; ++b) {
                    if (!(m & (1u << b))) continue;
                    uint32_t o = (i << 3) | b;
                    uint8_t ov = orig_spr_dirty ? orig_spr_snap[o] : (nmuts ? get_mut_byte(0x70000000u + o, base_spr[o]) : base_spr[o]);
                    if (ov != work_spr[o]) return false;
                }
            }
        }

        // 6. Events (I/O + syscall normalized)
        if (orig_events.size() != scratch.events.size()) return false;
        auto is_stk_ptr = [&](uint64_t v_lo, uint64_t v_hi) -> bool {
            if (v_hi != 0) return false;
            int64_t p = static_cast<int64_t>(v_lo & 0x0FFFFFFFULL);
            return p >= lo_stack && p < hi_stack;
        };
        for (size_t i = 0; i < orig_events.size(); ++i) {
            const FastEvent& eo = orig_events[i];
            const FastEvent& ec = scratch.events[i];
            if (eo.kind != ec.kind || eo.a != ec.a) return false;
            if (eo.kind == 1) {
                if (eo.b != ec.b) return false;
                bool so = is_stk_ptr(eo.v_lo, eo.v_hi), sc_ = is_stk_ptr(ec.v_lo, ec.v_hi);
                if (so != sc_) return false;
                if (!so && (eo.v_lo != ec.v_lo || eo.v_hi != ec.v_hi)) return false;
            } else {
                int na = syscall_arg_count(static_cast<int32_t>(eo.a));
                uint32_t ao[4] = {eo.b, eo.c, eo.d, eo.e};
                uint32_t ac[4] = {ec.b, ec.c, ec.d, ec.e};
                for (int j = 0; j < na; ++j) {
                    bool so = is_stk_ptr(ao[j], 0), sc_ = is_stk_ptr(ac[j], 0);
                    if (so != sc_) return false;
                    if (!so && ao[j] != ac[j]) return false;
                }
            }
        }

        // 7. IPU/DMA end state (difftest.compare: dev.summary())
        if (base_regs.has_hw && native_ipu && !ipu_o.same_summary(ipu_c)) return false;

        // 8. Stray missing pages touched by C that orig never touched
        if (use_present) {
            int64_t stk_pg_lo = (static_cast<int64_t>(sp0) - 0x10000LL) >> 12;
            int64_t stk_pg_hi = static_cast<int64_t>(sp0) >> 12;
            for (uint32_t pg = 0; pg < NPAGES; ++pg) {
                if (c_missing[pg] && !orig_missing[pg]) {
                    if (!(static_cast<int64_t>(pg) >= stk_pg_lo && static_cast<int64_t>(pg) <= stk_pg_hi)) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    void run_pair(uint32_t orig_entry, uint32_t c_entry, uint32_t ret_kind,
                  uint64_t max_insns, uint8_t strict_align,
                  const CtxMutation* muts, uint32_t nmuts,
                  bool is_vary, uint8_t strict_missing, uint8_t run_c,
                  CtxPairResult* out) {
        std::memset(out, 0, sizeof(*out));
        MxcsrGuard guard;
        R5900Core core{};
        core.sc = &scratch;
        core.saved_mxcsr = guard.saved;

        // ---- Run original ----
        FastState st_o;
        init_fast_state(st_o, orig_entry, false, max_insns, strict_align, orig_missing, 0, is_vary ? 1 : 0, &ipu_o);
        if (nmuts) apply_muts_to_work(muts, nmuts, st_o, true);
        uint32_t sp0 = static_cast<uint32_t>(st_o.gpr[29 * 2]);
        core.s = &st_o;
        core.run();
        out->orig_icount = st_o.icount;
        out->orig_v0_32 = static_cast<uint32_t>(st_o.gpr[4]);
        out->orig_events = static_cast<uint32_t>(scratch.events.size());

        if (st_o.status == 3) {
            restore_work_from_scratch(orig_missing);
            if (nmuts) undo_muts_from_work();
            out->verdict = CTX_NEED_IPU;
            return;
        }
        if (st_o.status != 0) {
            restore_work_from_scratch(orig_missing);
            if (nmuts) undo_muts_from_work();
            out->verdict = is_vary ? CTX_REJECTED : CTX_ORIG_ERR;
            return;
        }
        if (is_vary && strict_missing && use_present) {
            int64_t stk_pg_lo = (static_cast<int64_t>(sp0) - 0x10000LL) >> 12;
            int64_t stk_pg_hi = static_cast<int64_t>(sp0) >> 12;
            for (uint32_t pg = 0; pg < NPAGES; ++pg) {
                if (orig_missing[pg] && !(static_cast<int64_t>(pg) >= stk_pg_lo && static_cast<int64_t>(pg) <= stk_pg_hi)) {
                    restore_work_from_scratch(orig_missing);
                    if (nmuts) undo_muts_from_work();
                    out->verdict = CTX_REJECTED;
                    return;
                }
            }
        }

        uint32_t orig_wbytes = 0;
        uint64_t sig_h = 0;
        if (is_vary) {
            sig_h = compute_written_sig(orig_wbytes);
            out->is_same = (st_o.icount == base_sig_icount && out->orig_v0_32 == base_sig_v0 &&
                            orig_wbytes == base_sig_wbytes && sig_h == base_sig_hash) ? 1 : 0;
            // Check new coverage in [vary_f_lo, vary_f_hi)
            bool new_c = false;
            for (uint32_t pc : scratch.pc_set_out) {
                if (pc >= vary_f_lo && pc < vary_f_hi) {
                    uint32_t idx = (pc - vary_f_lo) >> 2;
                    uint8_t bit = static_cast<uint8_t>(1u << (idx & 7u));
                    if (!(cov_all_bits[idx >> 3] & bit)) {
                        cov_all_bits[idx >> 3] |= bit;
                        new_c = true;
                    }
                }
            }
            out->has_new_cov = new_c ? 1 : 0;
        } else {
            for (const auto& r : scratch.write_runs) orig_wbytes += r.len;
        }
        out->orig_written = orig_wbytes;

        if (!run_c) {
            restore_work_from_scratch(orig_missing);
            if (nmuts) undo_muts_from_work();
            out->verdict = CTX_MATCH;
            return;
        }

        snapshot_orig(st_o);
        restore_work_from_scratch(orig_missing);

        // ---- Run C ----
        FastState st_c;
        init_fast_state(st_c, c_entry, true, max_insns, strict_align, c_missing, 0, 0, &ipu_c);
        if (nmuts) apply_muts_to_work(muts, nmuts, st_c, false);
        core.s = &st_c;
        core.run();
        out->c_icount = st_c.icount;
        out->c_v0_32 = static_cast<uint32_t>(st_c.gpr[4]);

        int32_t verdict;
        if (st_c.status == 3) verdict = CTX_NEED_IPU;
        else if (st_c.status != 0) verdict = CTX_C_ERR;
        else verdict = compare_orig_vs_c(st_c, sp0, ret_kind, muts, nmuts) ? CTX_MATCH : CTX_MISMATCH;

        clear_orig_pg_idx();
        restore_work_from_scratch(c_missing);
        if (nmuts) undo_muts_from_work();
        out->verdict = verdict;
    }

    void run_vary_base(uint32_t orig_entry, uint32_t f_lo, uint32_t f_hi,
                       uint64_t max_insns, uint8_t strict_align, uint8_t reset_cov,
                       CtxPairResult* out) {
        std::memset(out, 0, sizeof(*out));
        vary_f_lo = f_lo;
        vary_f_hi = f_hi;
        uint32_t n_insns = (f_hi > f_lo) ? ((f_hi - f_lo) >> 2) : 1u;
        size_t nbytes = (n_insns + 7u) >> 3;
        if (reset_cov || cov_all_bits.size() != nbytes) {
            cov_all_bits.assign(nbytes, 0);
            cov_base_bits.assign(nbytes, 0);
        }

        MxcsrGuard guard;
        R5900Core core{};
        core.sc = &scratch;
        core.saved_mxcsr = guard.saved;

        FastState st_o;
        init_fast_state(st_o, orig_entry, false, max_insns, strict_align, orig_missing, 1, 1, &ipu_o);
        core.s = &st_o;
        core.run();

        out->orig_icount = st_o.icount;
        out->orig_v0_32 = static_cast<uint32_t>(st_o.gpr[4]);

        if (st_o.status == 3) {
            restore_work_from_scratch(orig_missing);
            out->verdict = CTX_NEED_IPU;
            return;
        }
        if (st_o.status != 0) {
            restore_work_from_scratch(orig_missing);
            out->verdict = CTX_ORIG_ERR;
            return;
        }

        base_sig_icount = st_o.icount;
        base_sig_v0 = out->orig_v0_32;
        base_sig_hash = compute_written_sig(base_sig_wbytes);

        for (uint32_t pc : scratch.pc_set_out) {
            if (pc >= f_lo && pc < f_hi) {
                uint32_t idx = (pc - f_lo) >> 2;
                uint8_t bit = static_cast<uint8_t>(1u << (idx & 7u));
                cov_base_bits[idx >> 3] |= bit;
                cov_all_bits[idx >> 3] |= bit;
            }
        }
        base_reads_out = scratch.read_recs;
        out->read_rec_count = static_cast<uint32_t>(base_reads_out.size());
        out->read_recs = base_reads_out.empty() ? nullptr : base_reads_out.data();
        restore_work_from_scratch(orig_missing);
        out->verdict = CTX_MATCH;
    }
};

PS2TR_EXPORT void* r5900_ctx_create() { return new FastContext(); }
PS2TR_EXPORT void  r5900_ctx_destroy(void* p) { delete static_cast<FastContext*>(p); }
PS2TR_EXPORT void  r5900_ctx_set_text(void* p, uint32_t lo, const uint8_t* data, uint32_t len) {
    static_cast<FastContext*>(p)->set_text(lo, data, len);
}
PS2TR_EXPORT void  r5900_ctx_load_sample(void* p, const uint8_t* raw_ram, uint32_t raw_len,
                                         const uint32_t* page_list, uint32_t npages,
                                         const uint8_t* spr, const uint8_t* vu_micro, const uint8_t* vu_data,
                                         const CtxBaseRegs* regs) {
    static_cast<FastContext*>(p)->load_sample(raw_ram, raw_len, page_list, npages, spr, vu_micro, vu_data, regs);
}
PS2TR_EXPORT void  r5900_ctx_set_hw(void* p, const uint64_t* vals, uint32_t native) {
    auto* ctx = static_cast<FastContext*>(p);
    if (vals) std::memcpy(ctx->hw_vals, vals, sizeof(ctx->hw_vals));
    ctx->native_ipu = native != 0 && g_ipu_idct_set;
}
PS2TR_EXPORT void  r5900_ctx_set_c_segs(void* p, uint32_t count, const uint32_t* bases,
                                        const uint8_t* const* ptrs, const uint32_t* lens) {
    static_cast<FastContext*>(p)->set_c_segs(count, bases, ptrs, lens);
}
PS2TR_EXPORT void  r5900_ctx_replay_pair(void* p, uint32_t orig_entry, uint32_t c_entry, uint32_t ret_kind,
                                         uint64_t max_insns, uint8_t strict_align, CtxPairResult* out) {
    static_cast<FastContext*>(p)->run_pair(orig_entry, c_entry, ret_kind, max_insns, strict_align,
                                           nullptr, 0, false, 0, 1, out);
}
PS2TR_EXPORT void  r5900_ctx_vary_base(void* p, uint32_t orig_entry, uint32_t f_lo, uint32_t f_hi,
                                       uint64_t max_insns, uint8_t strict_align, uint8_t reset_cov,
                                       CtxPairResult* out) {
    static_cast<FastContext*>(p)->run_vary_base(orig_entry, f_lo, f_hi, max_insns, strict_align, reset_cov, out);
}
PS2TR_EXPORT void  r5900_ctx_vary_case(void* p, const CtxMutation* muts, uint32_t nmuts,
                                       uint32_t orig_entry, uint32_t c_entry, uint32_t ret_kind,
                                       uint64_t max_insns, uint8_t strict_align, uint8_t strict_missing,
                                       uint8_t run_c, CtxPairResult* out) {
    static_cast<FastContext*>(p)->run_pair(orig_entry, c_entry, ret_kind, max_insns, strict_align,
                                           muts, nmuts, true, strict_missing, run_c, out);
}
PS2TR_EXPORT uint64_t r5900_ctx_read_base(void* p, uint32_t addr, uint32_t width) {
    auto* ctx = static_cast<FastContext*>(p);
    uint64_t v = 0;
    if (addr >= 0x70000000u && addr + width <= 0x70004000u)
        std::memcpy(&v, ctx->base_spr + (addr - 0x70000000u), width);
    else if (addr + width <= FastContext::RAM_BYTES)
        std::memcpy(&v, ctx->base_ram + addr, width);
    return v;
}
PS2TR_EXPORT uint32_t r5900_ctx_get_cov(void* p, uint8_t which_all, uint32_t* out_pcs, uint32_t cap) {
    auto* ctx = static_cast<FastContext*>(p);
    const auto& bits = which_all ? ctx->cov_all_bits : ctx->cov_base_bits;
    uint32_t n_insns = (ctx->vary_f_hi > ctx->vary_f_lo) ? ((ctx->vary_f_hi - ctx->vary_f_lo) >> 2) : 0u;
    uint32_t cnt = 0;
    for (uint32_t i = 0; i < n_insns; ++i) {
        if (bits[i >> 3] & (1u << (i & 7u))) {
            if (cnt < cap) out_pcs[cnt] = ctx->vary_f_lo + (i << 2);
            ++cnt;
        }
    }
    return cnt;
}
