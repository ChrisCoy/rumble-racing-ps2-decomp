// Native IPU / DMA ch3,4,8,9 model: a line-by-line C++ port of ps2tr/ipu.py (the Python file is the reference;
// keep both in step). Included by r5900_fast.cpp after R5900Core. Bit-exact with the Python model, including:
//   * Python's float sum() (Neumaier-compensated since 3.12) in the IDCT, and the IDCT basis table taken from
//     Python's own math.cos at load time (r5900_ipu_set_idct_table), so libm differences cannot leak in;
//   * Python's evaluation order where a register read has side effects (IPU_CMD reads DATA before BUSY);
//   * Python's unbounded ints in the DMA address registers (kept as uint64; masks match two's complement).
// Float work runs with the caller's MXCSR (round-to-nearest), never the R5900 core's chop mode.

#include <stdexcept>
#include <string>

struct IpuVlc { int32_t val; int32_t len; };
struct IpuDct { int32_t run; int32_t level; int32_t len; };
#include "ipu_tables.h"

static double g_ipu_idct_c[8][8];
static bool g_ipu_idct_set = false;

struct IpuStarved {};
struct IpuVlcError { std::string msg; };   // ps2tr.ipu.VLCError
struct IpuMemFault {};                     // the core already recorded Unsupported (unmapped DMA address)

static constexpr uint32_t IPU_CMD_ = 0x10002000u, IPU_CTRL_ = 0x10002010u, IPU_BP_ = 0x10002020u, IPU_TOP_ = 0x10002030u;
static constexpr uint32_t IPU_OUT_ = 0x10007000u, IPU_IN_ = 0x10007010u;
static constexpr uint32_t IPU_D3 = 0x1000B000u, IPU_D4 = 0x1000B400u, IPU_DSTAT = 0x1000E010u;
static constexpr uint32_t IPU_D8 = 0x1000D000u, IPU_D9 = 0x1000D400u;
static constexpr uint64_t IPU_STR = 0x100u;
static constexpr uint64_t IPU_CTRL_RW = 0x07F30000u;
static constexpr uint64_t IPU_ECD = 1u << 14, IPU_SCD = 1u << 15;
static constexpr uint64_t IPU_M32 = 0xFFFFFFFFull;
typedef unsigned __int128 u128;

// HW register order of r5900_ctx_set_hw / FastState.ipu_hw (matches ps2tr/r5900_fast.py IPU_HW_ORDER)
static const uint32_t IPU_HW_ORDER[22] = {
    IPU_CMD_, IPU_CTRL_, IPU_BP_, IPU_TOP_,
    IPU_D3, IPU_D3 + 0x10, IPU_D3 + 0x20,
    IPU_D4, IPU_D4 + 0x10, IPU_D4 + 0x20, IPU_D4 + 0x30,
    IPU_DSTAT,
    IPU_D8, IPU_D8 + 0x10, IPU_D8 + 0x20, IPU_D8 + 0x30, IPU_D8 + 0x80,
    IPU_D9, IPU_D9 + 0x10, IPU_D9 + 0x20, IPU_D9 + 0x30, IPU_D9 + 0x80,
};

// Python's sum() over floats (CPython >= 3.12: Neumaier compensation; the int start 0 adds exactly)
static inline double py_fsum(const double* xs, int n) {
    double f = 0.0, c = 0.0;
    for (int i = 0; i < n; ++i) {
        double x = xs[i];
        double t = f + x;
        if (std::fabs(f) >= std::fabs(x)) c += (f - t) + x;
        else c += (x - t) + f;
        f = t;
    }
    if (c != 0.0 && std::isfinite(c)) f += c;
    return f;
}

static void ipu_idct(const int64_t* blk, int64_t* out) {
    double tmp[64];
    for (int i = 0; i < 64; ++i) tmp[i] = 0.0;
    for (int v = 0; v < 8; ++v) {
        const int64_t* row = blk + v * 8;
        bool any = false;
        for (int u = 0; u < 8; ++u) if (row[u]) { any = true; break; }
        if (!any) continue;
        for (int x = 0; x < 8; ++x) {
            double terms[8]; int nt = 0;
            for (int u = 0; u < 8; ++u) if (row[u]) terms[nt++] = g_ipu_idct_c[x][u] * static_cast<double>(row[u]);
            tmp[v * 8 + x] = py_fsum(terms, nt);
        }
    }
    for (int x = 0; x < 8; ++x) {
        double col[8];
        for (int v = 0; v < 8; ++v) col[v] = tmp[v * 8 + x];
        for (int y = 0; y < 8; ++y) {
            double terms[8];
            for (int v = 0; v < 8; ++v) terms[v] = g_ipu_idct_c[y][v] * col[v];
            out[y * 8 + x] = static_cast<int64_t>(std::floor(py_fsum(terms, 8) + 0.5));
        }
    }
}

static uint32_t ipu_crc32(const uint8_t* p, size_t n) {   // zlib.crc32
    static uint32_t table[256];
    static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        init = true;
    }
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) c = table[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static inline uint64_t ld64(const uint8_t* p) { uint64_t v; std::memcpy(&v, p, 8); return v; }

struct Ipu {
    R5900Core* c = nullptr;
    uint64_t data = 0, ctrl = 0, cmd_word = 0, dstat = 0;
    uint64_t d3[3] = {}, d4[4] = {};
    uint64_t spr8[5] = {}, spr9[5] = {};
    bool d4_end = false;
    int32_t iq[2][64] = {};
    int32_t vq[16] = {};
    uint32_t th0 = 0, th1 = 0;
    int64_t dc_pred[3] = {};
    int64_t pending = -1;              // -1 = None
    std::vector<uint8_t> buf;
    int64_t bit = 0;
    std::vector<uint8_t> out;          // live bytes are out[out_head:]
    size_t out_head = 0;
    std::vector<int64_t> log;          // (command word, data or -1) pairs

    // ------------------------------------------------------------ helpers
    size_t out_size() const { return out.size() - out_head; }
    void out_drop(size_t n) {
        out_head += std::min(n, out_size());
        if (out_head == out.size()) { out.clear(); out_head = 0; }
        else if (out_head >= 4096) { out.erase(out.begin(), out.begin() + static_cast<long>(out_head)); out_head = 0; }
    }
    void buf_drop_front(size_t n) { buf.erase(buf.begin(), buf.begin() + static_cast<long>(std::min(n, buf.size()))); }

    static uint32_t phys(uint64_t a) {
        return (a & 0x80000000ull) ? (0x70000000u | static_cast<uint32_t>(a & 0x3FF0u))
                                   : static_cast<uint32_t>(a & 0x0FFFFFF0u);
    }
    void mem_read16(uint32_t a, uint8_t* dst);           // defined after R5900Core is complete
    void mem_write16(uint32_t a, const uint8_t* src);
    void dma_read(uint64_t a, uint8_t* dst) { mem_read16(phys(a), dst); }

    int idp() const { return static_cast<int>((ctrl >> 16) & 3); }

    // ------------------------------------------------------------ init (IPU.__init__)
    void init(const uint64_t* hw) {
        auto g = [&](uint32_t a) -> uint64_t {
            for (int i = 0; i < 22; ++i) if (IPU_HW_ORDER[i] == a) return hw[i];
            return 0;
        };
        data = g(IPU_CMD_) & IPU_M32;
        ctrl = g(IPU_CTRL_) & (IPU_CTRL_RW | 0x3F00u | IPU_ECD | IPU_SCD);
        uint64_t bp = g(IPU_BP_);
        d3[0] = g(IPU_D3); d3[1] = g(IPU_D3 + 0x10); d3[2] = g(IPU_D3 + 0x20) & 0xFFFF;
        d4[0] = g(IPU_D4); d4[1] = g(IPU_D4 + 0x10); d4[2] = g(IPU_D4 + 0x20) & 0xFFFF; d4[3] = g(IPU_D4 + 0x30);
        dstat = g(IPU_DSTAT);
        uint64_t* chs[2] = {spr8, spr9};
        uint32_t bases[2] = {IPU_D8, IPU_D9};
        for (int k = 0; k < 2; ++k) {
            uint32_t b = bases[k];
            chs[k][0] = g(b); chs[k][1] = g(b + 0x10); chs[k][2] = g(b + 0x20) & 0xFFFF;
            chs[k][3] = g(b + 0x30); chs[k][4] = g(b + 0x80);
        }
        uint64_t tag_id = (d4[0] >> 28) & 7, tag_irq = d4[0] >> 31;
        d4_end = ((d4[0] >> 2) & 3) == 0 || tag_id == 0 || tag_id == 7 || (tag_irq && (d4[0] & 0x80));
        for (int i = 0; i < 64; ++i) { iq[0][i] = IPU_DEFAULT_INTRA[i]; iq[1][i] = 16; }
        for (int i = 0; i < 16; ++i) vq[i] = 0;
        th0 = th1 = 0;
        for (int i = 0; i < 3; ++i) dc_pred[i] = int64_t(1) << (7 + idp());
        pending = -1;
        cmd_word = 0;
        out.assign(16 * ((g(IPU_CTRL_) >> 4) & 0xF), 0);
        out_head = 0;
        log.clear();
        int64_t n = static_cast<int64_t>(((bp >> 16) & 3) + ((bp >> 8) & 0xF));
        buf.clear();
        uint64_t start = d4[1] - static_cast<uint64_t>(16 * n);
        for (int64_t k = 0; k < n; ++k) {
            uint8_t q[16];
            dma_read(start + static_cast<uint64_t>(16 * k), q);
            buf.insert(buf.end(), q, q + 16);
        }
        bit = n ? static_cast<int64_t>(bp & 0x7F) : 0;
    }

    // ------------------------------------------------------------ DMA
    bool ch4_next(uint8_t* q) {
        uint64_t* d = d4;
        while (d[0] & IPU_STR) {
            if (d[2] > 0) {
                dma_read(d[1], q);
                d[1] = (d[1] + 16) & IPU_M32;
                d[2] -= 1;
                return true;
            }
            if (((d[0] >> 2) & 3) == 0 || d4_end) {
                d[0] &= ~IPU_STR;
                dstat |= 1u << 4;
                return false;
            }
            uint8_t t[16];
            dma_read(d[3], t);
            uint64_t lo = ld64(t);
            uint64_t qwc = lo & 0xFFFF, tid = (lo >> 28) & 7, irq = (lo >> 31) & 1, addr = (lo >> 32) & IPU_M32;
            d[0] = (d[0] & 0xFFFF) | (((lo >> 16) & 0xFFFF) << 16);
            if (tid == 0) { uint64_t n3 = d[3] + 16; d[1] = addr; d[3] = n3; d4_end = true; }
            else if (tid == 1) { d[1] = d[3] + 16; d[3] = d[1] + 16 * qwc; }
            else if (tid == 2) { uint64_t n1 = d[3] + 16; d[1] = n1; d[3] = addr; }
            else if (tid == 3 || tid == 4) { uint64_t n3 = d[3] + 16; d[1] = addr; d[3] = n3; }
            else if (tid == 7) { d[1] = d[3] + 16; d4_end = true; }
            else throw IpuVlcError{"toIPU DMA tag id " + std::to_string(tid) + " (call/ret) not modelled"};
            if (irq && (d[0] & 0x80)) d4_end = true;
            d[2] = qwc;
        }
        return false;
    }

    void pump_out() {
        uint64_t* d = d3;
        while ((d[0] & IPU_STR) && d[2] > 0 && out_size() >= 16) {
            uint8_t q[16];
            std::memcpy(q, out.data() + out_head, 16);
            out_drop(16);
            mem_write16(phys(d[1]), q);
            d[1] = (d[1] + 16) & IPU_M32;
            d[2] -= 1;
        }
        if ((d[0] & IPU_STR) && d[2] == 0) {
            d[0] &= ~IPU_STR;
            dstat |= 1u << 3;
        }
    }

    void topup() {
        while (buf.size() / 16 < 10) {
            uint8_t q[16];
            if (!ch4_next(q)) break;
            buf.insert(buf.end(), q, q + 16);
        }
    }

    // ------------------------------------------------------------ bit reader
    int64_t avail() const { return static_cast<int64_t>(buf.size()) * 8 - bit; }

    void need(int64_t n) {
        while (avail() < n) {
            uint8_t q[16];
            if (!ch4_next(q)) throw IpuStarved{};
            buf.insert(buf.end(), q, q + 16);
        }
    }

    uint64_t peek_raw(int64_t n) const {             // Python slicing semantics (short slices included)
        int64_t b0 = bit >> 3, b1 = (bit + n + 7) >> 3;
        int64_t len = static_cast<int64_t>(buf.size());
        int64_t e = std::min(b1, len);
        uint64_t v = 0;
        for (int64_t k = b0; k < e; ++k) v = (v << 8) | buf[static_cast<size_t>(k)];
        int64_t sh = (b1 << 3) - bit - n;
        uint64_t r = (sh >= 64) ? 0 : (v >> sh);
        return n >= 64 ? r : (r & ((uint64_t(1) << n) - 1));
    }
    uint64_t peek(int64_t n) { need(n); return peek_raw(n); }
    void skip(int64_t n) { need(n); bit += n; }
    uint64_t get(int64_t n) { uint64_t v = peek(n); bit += n; return v; }

    // ------------------------------------------------------------ registers
    bool busy() { retry(); return pending >= 0 || out_size() > 128; }

    uint64_t bp_reg() const {
        uint64_t q = buf.size() / 16;
        uint64_t fp = std::min<uint64_t>(2, q);
        return (static_cast<uint64_t>(bit) & 0x7F) | (std::min<uint64_t>(8, q - fp) << 8) | (fp << 16);
    }

    uint64_t* spr_ch(uint32_t base) {
        uint32_t cb = (base & ~0xFFFu) | (base & 0x400u);
        return cb == IPU_D9 ? spr9 : spr8;
    }
    static int spr_idx(uint32_t base) {
        switch (base & 0xF0) { case 0: return 0; case 0x10: return 1; case 0x20: return 2; case 0x30: return 3; case 0x80: return 4; }
        return -1;
    }

    u128 reg(uint32_t base) {
        if (base == IPU_CMD_) {
            uint64_t d = data;                        // Python evaluates self.data before self.busy()
            bool b = busy();
            return static_cast<u128>(d | (static_cast<uint64_t>(b) << 63));
        }
        if (base == IPU_CTRL_) {
            bool b = busy();
            uint64_t ifc = (bp_reg() >> 8) & 0xF;
            return static_cast<u128>(ctrl | ifc | (std::min<uint64_t>(8, out_size() / 16) << 4) |
                                     (static_cast<uint64_t>(b) << 31));
        }
        if (base == IPU_BP_) { retry(); return bp_reg(); }
        if (base == IPU_TOP_) {
            if (busy()) return static_cast<u128>(uint64_t(1) << 63);
            topup();
            if (avail() >= 32) return peek_raw(32);
            int64_t n = avail();
            uint64_t v = n > 0 ? (peek_raw(n) << (32 - n)) : 0;
            return static_cast<u128>(v | (uint64_t(1) << 63));
        }
        if (base == IPU_OUT_) {
            uint8_t q[16] = {};
            size_t k = std::min<size_t>(16, out_size());
            if (k) std::memcpy(q, out.data() + out_head, k);
            out_drop(16);
            retry();
            u128 v = 0;
            for (int i = 15; i >= 0; --i) v = (v << 8) | q[i];
            return v;
        }
        if (base == IPU_D3 || base == IPU_D3 + 0x10 || base == IPU_D3 + 0x20) return d3[(base - IPU_D3) >> 4];
        if (base >= IPU_D4 && base <= IPU_D4 + 0x30 && !(base & 0xF)) return d4[(base - IPU_D4) >> 4];
        if (base == IPU_DSTAT) return dstat;
        if ((base >= IPU_D8 && base < IPU_D8 + 0x90) || (base >= IPU_D9 && base < IPU_D9 + 0x90)) {
            int i = spr_idx(base);
            return i >= 0 ? spr_ch(base)[i] : 0;
        }
        return 0;
    }

    void read(uint32_t key, uint32_t n, uint8_t* dst) {
        uint32_t base = key & ~0xFu;
        u128 v = reg(base) >> (8u * (key - base));
        for (uint32_t i = 0; i < n && i < 16; ++i) dst[i] = static_cast<uint8_t>(v >> (8u * i));
    }

    void write(uint32_t key, uint32_t n, uint64_t lo) {
        uint32_t base = key & ~0xFu, off = key & 0xFu;
        if (off) return;
        uint64_t v = n >= 8 ? lo : (lo & IPU_M32);   // Python: v &= M64 if n >= 8 else M32 (sq loses the high half)
        if (base == IPU_CMD_) {
            cmd_word = v & IPU_M32;
            ctrl &= ~(IPU_ECD | IPU_SCD);
            pending = static_cast<int64_t>(v & IPU_M32);
            retry();
        } else if (base == IPU_CTRL_) {
            if (v & (1u << 30)) { buf.clear(); bit = 0; pending = -1; out.clear(); out_head = 0; ctrl = 0; }
            ctrl = (ctrl & ~IPU_CTRL_RW) | (v & IPU_CTRL_RW);
        } else if (base == IPU_IN_) {
            uint8_t q[16] = {};
            std::memcpy(q, &v, 8);
            buf.insert(buf.end(), q, q + 16);
            retry();
        } else if (base >= IPU_D3 && base < IPU_D3 + 0x30) {
            uint32_t i = (base - IPU_D3) >> 4;
            d3[i] = v & (i == 2 ? 0xFFFFull : IPU_M32);
            pump_out();
        } else if (base >= IPU_D4 && base < IPU_D4 + 0x40) {
            uint32_t i = (base - IPU_D4) >> 4;
            d4[i] = v & (i == 2 ? 0xFFFFull : IPU_M32);
            if (i == 0 && (v & IPU_STR)) d4_end = ((v >> 2) & 3) == 0;
            topup();
            retry();
        } else if (base == IPU_DSTAT) {
            dstat &= ~(v & 0x3FFull);
            dstat ^= v & 0x63FF0000ull;
        } else if ((base >= IPU_D8 && base < IPU_D8 + 0x90) || (base >= IPU_D9 && base < IPU_D9 + 0x90)) {
            uint64_t* ch = spr_ch(base);
            int i = spr_idx(base);
            if (i >= 0) {
                ch[i] = v & (i == 2 ? 0xFFFFull : i == 4 ? 0x3FF0ull : IPU_M32);
                if (i == 0 && (v & IPU_STR)) spr_dma(ch == spr9, ch);
            }
        }
    }

    void spr_dma(bool to_spr, uint64_t* ch) {
        bool chain = ((ch[0] >> 2) & 3) == 1;
        bool end = !chain;
        for (int it = 0; it < 100000; ++it) {
            uint64_t cnt = ch[2];
            for (uint64_t k = 0; k < cnt; ++k) {
                uint32_t sa = 0x70000000u | static_cast<uint32_t>(ch[4] & 0x3FF0u);
                uint8_t q[16];
                if (to_spr) { dma_read(ch[1], q); mem_write16(sa, q); }
                else { uint32_t dst = phys(ch[1]); mem_read16(sa, q); mem_write16(dst, q); }
                ch[1] = (ch[1] + 16) & IPU_M32;
                ch[4] = (ch[4] + 16) & 0x3FF0u;
            }
            ch[2] = 0;
            if (end) break;
            uint8_t t[16];
            uint64_t lo;
            uint64_t qwc, tid, irq, addr;
            if (to_spr) {
                dma_read(ch[3], t);
                if (ch[0] & 0x40) {
                    mem_write16(0x70000000u | static_cast<uint32_t>(ch[4] & 0x3FF0u), t);
                    ch[4] = (ch[4] + 16) & 0x3FF0u;
                }
                lo = ld64(t);
                qwc = lo & 0xFFFF; tid = (lo >> 28) & 7; irq = (lo >> 31) & 1; addr = (lo >> 32) & IPU_M32;
                if (tid == 0) { uint64_t n3 = ch[3] + 16; ch[1] = addr; ch[3] = n3; end = true; }
                else if (tid == 1) { ch[1] = ch[3] + 16; ch[3] = ch[1] + 16 * qwc; }
                else if (tid == 2) { uint64_t n1 = ch[3] + 16; ch[1] = n1; ch[3] = addr; }
                else if (tid == 3 || tid == 4) { uint64_t n3 = ch[3] + 16; ch[1] = addr; ch[3] = n3; }
                else if (tid == 7) { ch[1] = ch[3] + 16; end = true; }
                else throw IpuVlcError{"toSPR DMA tag id " + std::to_string(tid) + " not modelled"};
            } else {
                mem_read16(0x70000000u | static_cast<uint32_t>(ch[4] & 0x3FF0u), t);
                ch[4] = (ch[4] + 16) & 0x3FF0u;
                lo = ld64(t);
                qwc = lo & 0xFFFF; tid = (lo >> 28) & 7; irq = (lo >> 31) & 1; addr = (lo >> 32) & IPU_M32;
                ch[1] = addr;
                end = tid == 7;
            }
            if (irq && (ch[0] & 0x80)) end = true;
            ch[0] = (ch[0] & 0xFFFF) | (((lo >> 16) & 0xFFFF) << 16);
            ch[2] = qwc;
        }
        ch[0] &= ~IPU_STR;
        dstat |= uint64_t(1) << (to_spr ? 9 : 8);
    }

    // ------------------------------------------------------------ commands
    void retry() {
        if (pending < 0) { pump_out(); return; }
        int64_t bit0 = bit;
        int64_t pred0[3] = {dc_pred[0], dc_pred[1], dc_pred[2]};
        bool has_data = false;
        uint64_t dat = 0, ctrl_set = 0;
        std::vector<uint8_t> o;
        try {
            exec(static_cast<uint64_t>(pending), has_data, dat, o, ctrl_set);
        } catch (IpuStarved&) {
            bit = bit0;
            std::memcpy(dc_pred, pred0, sizeof(pred0));
            return;
        } catch (IpuVlcError&) {
            std::memcpy(dc_pred, pred0, sizeof(pred0));
            has_data = true; dat = 0; o.clear(); ctrl_set = IPU_ECD;
        }
        log.push_back(pending);
        log.push_back(has_data ? static_cast<int64_t>(dat) : -1);
        if ((static_cast<uint64_t>(pending) >> 28) == 2) ctrl &= ~0x3F00ull;
        pending = -1;
        if (has_data) data = dat & IPU_M32;
        ctrl |= ctrl_set;
        out.insert(out.end(), o.begin(), o.end());
        int64_t k = bit >> 7;
        if (k) { buf_drop_front(static_cast<size_t>(16 * k)); bit -= 128 * k; }
        topup();
        pump_out();
    }

    void exec(uint64_t v, bool& has_data, uint64_t& dat, std::vector<uint8_t>& o, uint64_t& ctrl_set) {
        uint64_t op = v >> 28, fb = v & 0x3F;
        if (op == 0) { buf.clear(); bit = static_cast<int64_t>(v & 0x7F); return; }   // BCLR
        if (op == 9) { th0 = v & 0x1FF; th1 = (v >> 16) & 0x1FF; return; }            // SETTH
        skip(static_cast<int64_t>(fb));
        if (op == 4) { has_data = true; dat = peek(32); return; }                       // FDEC
        if (op == 3) { has_data = true; dat = vdec((v >> 26) & 3); return; }            // VDEC
        if (op == 5) {                                                                   // SETIQ
            int32_t m[64];
            for (int k = 0; k < 64; ++k) m[IPU_ZIGZAG[k]] = static_cast<int32_t>(get(8));
            std::memcpy(iq[(v >> 27) & 1], m, sizeof(m));
            return;
        }
        if (op == 6) {                                                                   // SETVQ
            int32_t q[16];
            for (int k = 0; k < 16; ++k) q[k] = static_cast<int32_t>(get(16));
            std::memcpy(vq, q, sizeof(q));
            return;
        }
        if (op == 2) { bdec(v, o, ctrl_set); return; }
        if (op == 7) { csc(v, o); return; }
        throw IpuVlcError{"IPU command " + std::to_string(op) + " not modelled"};
    }

    // ---- VDEC
    uint64_t pct() const { uint64_t p = (ctrl >> 24) & 7; return p ? p : 1; }

    IpuVlc mb_type() {
        uint64_t p = pct();
        if (p == 1) {
            uint64_t c2 = peek(2);
            return c2 >= 2 ? IpuVlc{1, 1} : c2 == 1 ? IpuVlc{17, 2} : IpuVlc{-1, 0};
        }
        if (p == 2) {
            uint64_t c6 = peek(6);
            return c6 >= 8 ? PMBtab0[c6 >> 3] : c6 == 0 ? IpuVlc{-1, 0} : PMBtab1[c6];
        }
        if (p == 3) {
            uint64_t c6 = peek(6);
            return c6 >= 8 ? BMBtab0[c6 >> 2] : c6 == 0 ? IpuVlc{-1, 0} : BMBtab1[c6];
        }
        return peek(1) ? IpuVlc{1, 1} : IpuVlc{-1, 0};
    }

    uint64_t vdec(uint64_t tbl) {
        if (tbl == 0) {
            uint64_t c = peek(11);
            IpuVlc e;
            if (c >= 1024) e = {1, 1};
            else if (c >= 128) e = MBAtab1[c >> 6];
            else if (c >= 24) e = MBAtab2[c - 24];
            else if (c == 8) { bit += 11; return 0x23 | (11u << 16); }
            else if (c == 15 && (ctrl & (1u << 23))) { bit += 11; return 0x22 | (11u << 16); }
            else return 0;
            if (e.val < 0) return 0;
            bit += e.len;
            return static_cast<uint64_t>(e.val) | (static_cast<uint64_t>(e.len) << 16);
        }
        if (tbl == 1) {
            IpuVlc e = mb_type();
            if (e.val < 0 || e.len == 0) return 0;
            bit += e.len;
            return static_cast<uint64_t>(e.val) | (static_cast<uint64_t>(e.len) << 16);
        }
        if (tbl == 2) {
            if (peek(1)) { bit += 1; return 1u << 16; }
            need(10);
            bit += 1;
            uint64_t c = peek(9);
            IpuVlc e;
            if (c >= 64) e = MVtab0[c >> 6];
            else if (c >= 24) e = MVtab1[c >> 3];
            else if (c >= 12) e = MVtab2[c - 12];
            else { bit -= 1; return 0; }
            if (e.val < 0) { bit -= 1; return 0; }
            bit += e.len;
            int64_t val = e.val;
            if (get(1)) val = -val;
            return (static_cast<uint64_t>(val) & 0xFFFF) | (static_cast<uint64_t>(e.len + 1) << 16);
        }
        if (!peek(1)) { bit += 1; return 1u << 16; }
        uint64_t c = get(2);
        return ((c & 1) ? 0xFFFFull : 1ull) | (2u << 16);
    }

    // ---- BDEC
    int64_t cbp_code() {
        uint64_t c = peek(9);
        IpuVlc e;
        if (c >= 128) e = CBPtab0[c >> 4];
        else if (c >= 8) e = CBPtab1[c >> 1];
        else if (c >= 1) e = CBPtab2[c];
        else throw IpuVlcError{"coded_block_pattern"};
        if (e.val < 0) throw IpuVlcError{"coded_block_pattern"};
        bit += e.len;
        return e.val;
    }

    int64_t dc_diff(bool chroma) {
        uint64_t c = peek(5);
        IpuVlc e;
        if (!chroma) e = c < 31 ? DClumtab0[c] : DClumtab1[peek(9) - 0x1F0];
        else e = c < 31 ? DCchromtab0[c] : DCchromtab1[peek(10) - 0x3E0];
        if (e.val < 0) throw IpuVlcError{"dct_dc_size"};
        bit += e.len;
        if (e.val == 0) return 0;
        int64_t d = static_cast<int64_t>(get(e.val));
        if (!(d & (int64_t(1) << (e.val - 1)))) d -= (int64_t(1) << e.val) - 1;
        return d;
    }

    IpuDct dct_tab(bool first, bool b15) {
        uint64_t code = peek(16);
        if (code >= 16384 && !b15) return (first ? DCTtabfirst : DCTtabnext)[(code >> 12) - 4];
        if (code >= 1024) return (b15 ? DCTtab0a : DCTtab0)[(code >> 8) - 4];
        if (code >= 512) return (b15 ? DCTtab1a : DCTtab1)[(code >> 6) - 8];
        if (code >= 256) return DCTtab2[(code >> 4) - 16];
        if (code >= 128) return DCTtab3[(code >> 3) - 16];
        if (code >= 64) return DCTtab4[(code >> 2) - 16];
        if (code >= 32) return DCTtab5[(code >> 1) - 16];
        if (code >= 16) return DCTtab6[code - 16];
        throw IpuVlcError{"dct_coefficient"};
    }

    void block(int comp, bool intra, int64_t qscale, int64_t* blk) {
        bool mpeg1 = (ctrl & (1u << 23)) != 0;
        const int32_t* scan = ((ctrl & (1u << 20)) && !mpeg1) ? IPU_ALTERNATE : IPU_ZIGZAG;
        bool b15 = intra && (ctrl & (1u << 21)) && !mpeg1;
        const int32_t* w = iq[intra ? 0 : 1];
        for (int k = 0; k < 64; ++k) blk[k] = 0;
        int64_t i = 0;
        if (intra) {
            int cc = comp < 4 ? 0 : comp - 3;
            dc_pred[cc] += dc_diff(cc != 0);
            blk[0] = dc_pred[cc] * (int64_t(1) << (3 - (mpeg1 ? 0 : idp())));
            i = 1;
        }
        bool first = !intra;
        while (true) {
            IpuDct t = dct_tab(first, b15);
            first = false;
            bit += t.len;
            if (t.run == 64) break;
            int64_t val;
            bool sign;
            if (t.run == 65) {
                i += static_cast<int64_t>(get(6));
                if (mpeg1) {
                    val = static_cast<int64_t>(get(8));
                    if (val == 0) val = static_cast<int64_t>(get(8));
                    else if (val == 128) val = static_cast<int64_t>(get(8)) - 256;
                    else if (val > 128) val -= 256;
                } else {
                    val = static_cast<int64_t>(get(12));
                    if (!(val & 2047)) throw IpuVlcError{"escape level 0"};
                    if (val >= 2048) val -= 4096;
                }
                sign = val < 0;
                if (val < 0) val = -val;
            } else {
                i += t.run;
                val = t.level;
                sign = get(1) != 0;
            }
            if (i >= 64) throw IpuVlcError{"run past 64"};
            int j = scan[i];
            if (mpeg1) {
                val = intra ? (val * qscale * w[j]) >> 3 : (((val << 1) + 1) * qscale * w[j]) >> 4;
                if (val) val = (val - 1) | 1;
            } else {
                val = intra ? (val * qscale * w[j]) >> 4 : (((val << 1) + 1) * qscale * w[j]) >> 5;
            }
            blk[j] = sign ? -val : val;
            i += 1;
        }
        if (!mpeg1) {
            int64_t s = 0;
            for (int k = 0; k < 64; ++k) {
                blk[k] = std::max<int64_t>(-2048, std::min<int64_t>(2047, blk[k]));
                s += blk[k];
            }
            if (!(s & 1)) blk[63] ^= 1;
        } else {
            for (int k = 0; k < 64; ++k) blk[k] = std::max<int64_t>(-2048, std::min<int64_t>(2047, blk[k]));
        }
    }

    void bdec(uint64_t v, std::vector<uint8_t>& o, uint64_t& ctrl_set) {
        uint64_t mbi = (v >> 27) & 1, dcr = (v >> 26) & 1, dt = (v >> 25) & 1, qsc = (v >> 16) & 0x1F;
        bool mpeg1 = (ctrl & (1u << 23)) != 0;
        if (dcr) for (int i = 0; i < 3; ++i) dc_pred[i] = int64_t(1) << (7 + (mpeg1 ? 0 : idp()));
        int64_t qscale = mpeg1 ? static_cast<int64_t>(qsc)
                               : ((ctrl & (1u << 22)) ? IPU_NONLINEAR_Q[qsc] : static_cast<int64_t>(qsc << 1));
        int64_t cbp = mbi ? 0x3F : cbp_code();
        int64_t y[16][16] = {};
        int64_t cb[64] = {}, cr[64] = {};
        for (int comp = 0; comp < 6; ++comp) {
            if (!(cbp & (int64_t(1) << (5 - comp)))) continue;
            int64_t blk[64], pix[64];
            block(comp, mbi != 0, qscale, blk);
            ipu_idct(blk, pix);
            for (int k = 0; k < 64; ++k)
                pix[k] = mbi ? std::max<int64_t>(0, std::min<int64_t>(255, pix[k]))
                             : std::max<int64_t>(-256, std::min<int64_t>(255, pix[k]));
            if (comp < 4) {
                int x0 = 8 * (comp & 1);
                for (int r = 0; r < 8; ++r) {
                    int row = dt ? (2 * r + (comp >> 1)) : (r + 8 * (comp >> 1));
                    for (int k = 0; k < 8; ++k) y[row][x0 + k] = pix[8 * r + k];
                }
            } else {
                std::memcpy(comp == 4 ? cb : cr, pix, sizeof(pix));
            }
        }
        o.resize(768);
        size_t p = 0;
        auto put = [&](int64_t val) { uint16_t u = static_cast<uint16_t>(val & 0xFFFF); o[p++] = u & 0xFF; o[p++] = u >> 8; };
        for (int r = 0; r < 16; ++r) for (int k = 0; k < 16; ++k) put(y[r][k]);
        for (int k = 0; k < 64; ++k) put(cb[k]);
        for (int k = 0; k < 64; ++k) put(cr[k]);
        ctrl_set = !mbi ? static_cast<uint64_t>((cbp & 0x3F) << 8) : (0x3Fu << 8);
    }

    // ---- CSC (RAW8 macroblocks -> RGB32 / RGB16)
    void csc(uint64_t v, std::vector<uint8_t>& o) {
        uint64_t ofm = (v >> 27) & 1, mbc = v & 0x7FF;
        if (bit & 7) throw IpuVlcError{"CSC input not byte aligned"};
        need(static_cast<int64_t>(mbc * 384 * 8));
        o.reserve(mbc * (ofm ? 512 : 1024));
        for (uint64_t mb = 0; mb < mbc; ++mb) {
            size_t b0 = static_cast<size_t>(bit >> 3);
            const uint8_t* raw = buf.data() + b0;
            uint8_t rawc[384];
            std::memcpy(rawc, raw, 384);
            bit += 384 * 8;
            for (int py = 0; py < 16; ++py) {
                for (int px = 0; px < 16; ++px) {
                    int64_t yy = rawc[py * 16 + px];
                    int ci = (py >> 1) * 8 + (px >> 1);
                    int64_t u = static_cast<int64_t>(rawc[256 + ci]) - 128, w = static_cast<int64_t>(rawc[320 + ci]) - 128;
                    double lum = 1.164 * static_cast<double>(std::max<int64_t>(0, yy - 16));
                    int64_t r = std::max<int64_t>(0, std::min<int64_t>(255, static_cast<int64_t>(lum + 1.596 * static_cast<double>(w))));
                    int64_t g = std::max<int64_t>(0, std::min<int64_t>(255, static_cast<int64_t>(lum - 0.391 * static_cast<double>(u) - 0.813 * static_cast<double>(w))));
                    int64_t b = std::max<int64_t>(0, std::min<int64_t>(255, static_cast<int64_t>(lum + 2.018 * static_cast<double>(u))));
                    int64_t a;
                    if (r < th0 && g < th0 && b < th0) { r = g = b = a = 0; }
                    else a = (r < th1 && g < th1 && b < th1) ? 0x40 : 0x80;
                    if (ofm) {
                        uint64_t px16 = static_cast<uint64_t>((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | (a ? 0x8000 : 0));
                        o.push_back(static_cast<uint8_t>(px16 & 0xFF));
                        o.push_back(static_cast<uint8_t>((px16 >> 8) & 0xFF));
                    } else {
                        o.push_back(static_cast<uint8_t>(r)); o.push_back(static_cast<uint8_t>(g));
                        o.push_back(static_cast<uint8_t>(b)); o.push_back(static_cast<uint8_t>(a));
                    }
                }
            }
            int64_t k = bit >> 7;
            if (k) { buf_drop_front(static_cast<size_t>(16 * k)); bit -= 128 * k; }
        }
    }

    void other_dma(uint32_t key, uint64_t v) {
        int ch = -1;
        switch (key) {
            case 0x10008000u: ch = 0; break; case 0x10009000u: ch = 1; break; case 0x1000A000u: ch = 2; break;
            case 0x1000C000u: ch = 5; break; case 0x1000C400u: ch = 6; break; case 0x1000C800u: ch = 7; break;
        }
        if (ch >= 0 && (v & IPU_STR)) dstat |= uint64_t(1) << ch;
    }

    // summary() as compared by difftest.compare (crc32 of buf, len(out))
    bool same_summary(const Ipu& o) const {
        if (cmd_word != o.cmd_word || data != o.data || ctrl != o.ctrl || bp_reg() != o.bp_reg()) return false;
        if (std::memcmp(d3, o.d3, sizeof(d3)) || std::memcmp(d4, o.d4, sizeof(d4))) return false;
        if (out_size() != o.out_size() || pending != o.pending) return false;
        if (std::memcmp(dc_pred, o.dc_pred, sizeof(dc_pred))) return false;
        return ipu_crc32(buf.data(), buf.size()) == ipu_crc32(o.buf.data(), o.buf.size());
    }
};
