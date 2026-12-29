// Host platform layer: the EE registers that must behave (plat/core). Boot scaffolding.
//
// Round NOFAULT: the registers' state is ordinary memory here (gRegs, gGsRegs), read and written by calls: EeRegRead32
// and EeRegWrite32 for the host's versions of the game's functions that use a register (libtimer.c), HwRead32 /
// HwWrite32 for the platform's own accesses. The PS2 addresses hold nothing; a development build watches them for an
// access nobody replaced yet (hwmap.c), which then behaves as the same access by a call.
//
// Each behaviour is the minimum an init or a poll of the game needs (docs/port/BOOT.md), from the EE User's Manual:
// - DMA channels: a write that sets CHCR.STR completes the transfer at once: STR clears, a normal-mode transfer
//   advances MADR and clears QWC, D_STAT.CIS is set, and when D_STAT.CIM is set the channel's DMAC handlers run at
//   the next scheduling point (eekernel.c). The scratchpad channels (fromSPR 8, toSPR 9) copy in normal mode; every
//   other channel's data (VIF, GIF, IPU, SIF) is dropped: the host has no VU, GS or IOP behind them (headless).
// - D_STAT: CIS / SIS / MEIS / BEIS are write-1-to-clear, the mask bits write-1-to-toggle. I_STAT and I_MASK the same.
//   D_ENABLEW is mirrored to D_ENABLER.
// - Timers 0-3: COUNT reads from the host clock (BUSCLK, /16, /256 or H-blank), MODE.EQUF / OVFF are
//   write-1-to-clear, and with MODE.CMPE a compare match raises INTC 9-12 (eekernel.c asks HwTimersDue).
// - GS CSR: the FIFO always reads empty, SIGNAL / FINISH / HSINT / VSINT / EDWINT are write-1-to-clear, and each
//   vblank (59.94 Hz host clock, read lazily: a poll loop makes no kernel call) sets VSINT and toggles FIELD.
// No VIF / GIF / GS command is interpreted. Every other register on these pages is plain memory (an idle status reads
// zero). The users move to EA's platform seams later; see hwmap.c.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "eekernel.h"
#include "hostlog.h"
#include "hwmap.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define REG(a) (*HwRegister(a))

#define CHCR_MOD(c) (((c) >> 2) & 3)
#define CHCR_STR 0x100u
#define D_CTRL 0x1000E000u
#define D_STAT 0x1000E010u
#define I_STAT 0x1000F000u
#define I_MASK 0x1000F010u
#define D_ENABLER 0x1000F520u
#define D_ENABLEW 0x1000F590u
#define GS_CSR 0x12001000u
#define GS_CSR_FIFO_EMPTY 0x4000u
#define GS_CSR_FIELD 0x2000u
#define GS_CSR_VSINT 0x8u
#define SPR_BASE 0x70000000u
#define SPR_SIZE 0x4000u

static uint32_t gRegs[HW_REGS_SIZE / 4];        // 0x10000000: timers, IPU, GIF, VIF, FIFOs, DMAC, INTC, SIF
static uint32_t gGsRegs[HW_GS_SIZE / 4];        // 0x12000000: the GS privileged registers

uint32_t* HwRegister(unsigned int addr)
{
    if (addr - HW_REGS_BASE < HW_REGS_SIZE)
        return &gRegs[(addr - HW_REGS_BASE) / 4];
    if (addr - HW_GS_BASE < HW_GS_SIZE)
        return &gGsRegs[(addr - HW_GS_BASE) / 4];
    HostFatal("hw", "%#x is not a hardware register", addr);
}

uint32_t HwRead32(unsigned int addr)
{
    return REG(addr);
}

void HwWrite32(unsigned int addr, uint32_t value)
{
    REG(addr) = value;
}

// ---- DMA -------------------------------------------------------------------------------------------------------

static const unsigned int kDmaChannel[10] = {
    0x10008000u, 0x10009000u, 0x1000A000u, 0x1000B000u, 0x1000B400u,     // VIF0, VIF1, GIF, fromIPU, toIPU
    0x1000C000u, 0x1000C400u, 0x1000C800u, 0x1000D000u, 0x1000D400u,     // SIF0, SIF1, SIF2, fromSPR, toSPR
};
static const char* const kDmaName[10] = { "VIF0", "VIF1", "GIF", "fromIPU", "toIPU",
                                          "SIF0", "SIF1", "SIF2", "fromSPR", "toSPR" };
static unsigned int gDmaLogged;     // channels whose first transfer was logged

static int DmaChannelAt(unsigned int base)
{
    int ch;
    for (ch = 0; ch < 10; ch++)
        if (kDmaChannel[ch] == base)
            return ch;
    return -1;
}

/** Copies @p n bytes between main memory and the scratchpad (its offsets wrap at 16 KB, as on the PS2). */
static void SprCopy(int toSpr, unsigned int madr, unsigned int sadr, unsigned int n)
{
    unsigned char* mem = (unsigned char*)(unsigned long)madr;
    unsigned int off = sadr & (SPR_SIZE - 16);
    while (n > 0) {
        unsigned int run = SPR_SIZE - off < n ? SPR_SIZE - off : n;
        unsigned char* spr = (unsigned char*)(unsigned long)(SPR_BASE + off);
        if (toSpr)
            memcpy(spr, mem, run);
        else
            memcpy(mem, spr, run);
        mem += run;
        n -= run;
        off = 0;
    }
}

/** The channel's DMAC handlers run (eekernel.c); then its D_STAT.CIS is cleared, as the EE kernel does. */
static void DmaInterrupt(int ch)
{
    HostDmacInterrupt(ch);
}

static void DmaComplete(int ch)
{
    unsigned int base = kDmaChannel[ch];
    uint32_t chcr = REG(base), madr = REG(base + 0x10), qwc = REG(base + 0x20) & 0xFFFF;
    uint32_t stat;

    if (!(gDmaLogged & (1u << ch))) {
        gDmaLogged |= 1u << ch;
        HostLog("dma", "first %s transfer (mode %u, %u qw)%s", kDmaName[ch], CHCR_MOD(chcr), qwc,
                ch >= 8 ? (CHCR_MOD(chcr) == 0 ? ": copied" : ": chain / interleave NOT copied (TODO)")
                        : ": dropped (headless)");
    }
    if (ch >= 8 && CHCR_MOD(chcr) == 0)
        SprCopy(ch == 9, madr, REG(base + 0x80), qwc * 16);
    if (CHCR_MOD(chcr) == 0) {
        REG(base + 0x10) = madr + qwc * 16;
        REG(base + 0x20) = 0;
    }
    REG(base) = chcr & ~CHCR_STR;
    stat = HwRead32(D_STAT) | (1u << ch);
    HwWrite32(D_STAT, stat);
    if (stat & (1u << (16 + ch)))
        HostRaiseInterrupt(DmaInterrupt, ch);
}

static void DmaWritten(unsigned int addr, const uint32_t* before)
{
    unsigned int reg = addr & ~0xFu;
    int ch = DmaChannelAt(reg & ~0xFFu);
    (void)before;
    if (ch >= 0 && reg == kDmaChannel[ch] && (REG(reg) & CHCR_STR))
        DmaComplete(ch);
}

int HwDmacEnable(int channel, int enable)
{
    uint32_t stat = HwRead32(D_STAT), bit = 1u << (16 + channel);
    int was = (stat & bit) != 0;
    HwWrite32(D_STAT, enable ? stat | bit : stat & ~bit);
    if (enable && !was && (stat & (1u << channel)))
        HostRaiseInterrupt(DmaInterrupt, channel);      // a completion that was pending while masked
    return was;
}

void HwDmacAcknowledge(int channel)
{
    HwWrite32(D_STAT, HwRead32(D_STAT) & ~(1u << channel));
}

/** Write-1-to-clear the low half, write-1-to-toggle the high half (D_STAT; I_STAT / I_MASK use one rule each). */
static void CtrlWritten(unsigned int addr, const uint32_t* before)
{
    unsigned int reg = addr & ~0xFu;
    uint32_t v = REG(reg), b = before[0];
    if (reg == D_STAT)
        REG(reg) = (b & ~v & 0xFFFFu) | ((b ^ v) & 0xFFFF0000u);
    else if (reg == I_STAT)
        REG(reg) = b & ~v;
    else if (reg == I_MASK)
        REG(reg) = b ^ v;
    else if (reg == D_ENABLEW)
        REG(D_ENABLER) = v;
}

// ---- timers ----------------------------------------------------------------------------------------------------

#define T_CUE 0x80u
#define T_CMPE 0x100u
#define T_ZRET 0x40u
#define T_EQUF 0x400u
#define T_OVFF 0x800u

typedef struct EeTimer {
    unsigned int base;      // COUNT; MODE +0x10, COMP +0x20
    uint32_t mode, comp;    // as last written
    uint64_t t0;            // host time at which the count was c0
    uint32_t c0;
    uint64_t next;          // host time of the next compare match (UINT64_MAX: none)
} EeTimer;

static EeTimer gTimers[4] = {
    { 0x10000000u, 0, 0, 0, 0, UINT64_MAX }, { 0x10000800u, 0, 0, 0, 0, UINT64_MAX },
    { 0x10001000u, 0, 0, 0, 0, UINT64_MAX }, { 0x10001800u, 0, 0, 0, 0, UINT64_MAX },
};

/** The EE clock (eekernel.c: SSX3_SPEED scales it). */
static uint64_t NowNs(void)
{
    return HostEeNowNs();
}

/** Counts per second: BUSCLK (147.456 MHz), BUSCLK / 16, BUSCLK / 256, or the NTSC H-blank. */
static uint64_t TimerHz(uint32_t mode)
{
    static const uint64_t hz[4] = { 147456000ull, 9216000ull, 576000ull, 15734ull };
    return hz[mode & 3];
}

static uint64_t TicksToNs(const EeTimer* t, uint64_t ticks)
{
    return ticks * 1000000000ull / TimerHz(t->mode);
}

static uint32_t TimerCount(const EeTimer* t, uint64_t now)
{
    uint64_t dt = now - t->t0, hz = TimerHz(t->mode), c;
    if (!(t->mode & T_CUE))
        return t->c0;
    c = t->c0 + dt / 1000000000ull * hz + dt % 1000000000ull * hz / 1000000000ull;
    if ((t->mode & T_ZRET) && t->comp)
        return (uint32_t)(c % (t->comp + 1));
    return (uint32_t)(c & 0xFFFF);
}

/** The next compare match from the count c0 at t0 (only with CUE and CMPE: a match without CMPE raises nothing). */
static void TimerPlan(EeTimer* t)
{
    uint32_t d;
    if ((t->mode & (T_CUE | T_CMPE)) != (T_CUE | T_CMPE)) {
        t->next = UINT64_MAX;
        return;
    }
    d = t->c0 <= t->comp ? t->comp - t->c0 : 0x10000 - t->c0 + t->comp;
    if (d == 0)
        d = (t->mode & T_ZRET) ? t->comp + 1 : 0x10000;
    t->next = t->t0 + TicksToNs(t, d);
}

static void TimersPrepare(unsigned int page)
{
    uint64_t now = NowNs();
    int i;
    for (i = 0; i < 4; i++)
        if ((gTimers[i].base & ~0xFFFu) == page)
            REG(gTimers[i].base) = TimerCount(&gTimers[i], now);
}

static void TimerWritten(unsigned int addr, const uint32_t* before)
{
    unsigned int reg = addr & ~0xFu;
    uint64_t now = NowNs();
    int i;
    for (i = 0; i < 4; i++) {
        EeTimer* t = &gTimers[i];
        uint32_t count;
        if (reg - t->base >= 0x40)
            continue;
        count = TimerCount(t, now);                 // with the settings before this write
        if (reg == t->base + 0x10) {
            uint32_t v = REG(reg), b = before[0];
            REG(reg) = (v & ~(T_EQUF | T_OVFF)) | (b & ~v & (T_EQUF | T_OVFF));
        } else if (reg == t->base) {
            count = REG(reg) & 0xFFFF;
        }
        t->mode = REG(t->base + 0x10);
        t->comp = REG(t->base + 0x20) & 0xFFFF;
        t->c0 = count;
        t->t0 = now;
        TimerPlan(t);
    }
}

unsigned int HwTimersDue(uint64_t nowNs)
{
    unsigned int due = 0;
    int i;
    for (i = 0; i < 4; i++) {
        EeTimer* t = &gTimers[i];
        if (t->next > nowNs)
            continue;
        HwWrite32(t->base + 0x10, HwRead32(t->base + 0x10) | T_EQUF);
        t->t0 = t->next;
        t->c0 = (t->mode & T_ZRET) ? 0 : t->comp;
        TimerPlan(t);
        if (t->next <= nowNs) {                     // fell behind (a long load): don't replay every match
            t->t0 = nowNs;
            TimerPlan(t);
        }
        due |= 1u << i;
    }
    return due;
}

uint64_t HwTimersNextDue(void)
{
    uint64_t next = UINT64_MAX;
    int i;
    for (i = 0; i < 4; i++)
        if (gTimers[i].next < next)
            next = gTimers[i].next;
    return next;
}

// ---- GS --------------------------------------------------------------------------------------------------------

#define VBLANK_NS 16683333ull
static uint64_t gGsField;           // vblanks seen by the CSR so far

/** Brings CSR up to the host clock: VSINT set and FIELD toggled per vblank since the last access. */
static void GsPrepare(unsigned int page)
{
    uint64_t field = NowNs() / VBLANK_NS;
    (void)page;
    if (field != gGsField) {
        REG(GS_CSR) = (REG(GS_CSR) ^ ((field - gGsField) & 1 ? GS_CSR_FIELD : 0)) | GS_CSR_VSINT;
        gGsField = field;
    }
}

static void GsWritten(unsigned int addr, const uint32_t* before)
{
    if ((addr & ~0xFu) != GS_CSR)
        return;
    REG(GS_CSR) = (before[0] & ~(REG(GS_CSR) & 0x1Fu)) | GS_CSR_FIFO_EMPTY;     // FLUSH / RESET (bits 8, 9) don't latch
    REG(GS_CSR + 4) = before[1];
}

// ---- a register access ----------------------------------------------------------------------------------------------

void EeRegPrepare(unsigned int addr)
{
    unsigned int page = addr & ~0xFFFu;
    if (page < 0x10002000u)
        TimersPrepare(page);
    else if (page == (GS_CSR & ~0xFFFu))
        GsPrepare(page);
}

void EeRegWritten(unsigned int addr, const uint32_t before[4])
{
    unsigned int page = addr & ~0xFFFu;
    if (page < 0x10002000u)
        TimerWritten(addr, before);
    else if (page >= 0x10008000u && page < 0x1000E000u)
        DmaWritten(addr, before);
    else if (page >= 0x1000E000u && page < 0x10010000u)
        CtrlWritten(addr, before);
    else if (page == (GS_CSR & ~0xFFFu))
        GsWritten(addr, before);
}

uint32_t EeRegRead32(unsigned int addr)
{
    EeRegPrepare(addr);
    return REG(addr);
}

void EeRegWrite32(unsigned int addr, uint32_t value)
{
    uint32_t before[4];
    EeRegPrepare(addr);
    memcpy(before, HwRegister(addr & ~0xFu), sizeof before);
    REG(addr) = value;
    EeRegWritten(addr, before);
}

// ---- names and start ------------------------------------------------------------------------------------------------

static const struct { unsigned int addr; const char* name; } kNames[] = {
    { 0x10000000u, "T0_COUNT" }, { 0x10000010u, "T0_MODE" }, { 0x10000020u, "T0_COMP" },
    { 0x10000800u, "T1_COUNT" }, { 0x10000810u, "T1_MODE" }, { 0x10000820u, "T1_COMP" },
    { 0x10001000u, "T2_COUNT" }, { 0x10001010u, "T2_MODE" }, { 0x10001020u, "T2_COMP" },
    { 0x10001800u, "T3_COUNT" }, { 0x10001810u, "T3_MODE" }, { 0x10001820u, "T3_COMP" },
    { 0x10003000u, "GIF_CTRL" }, { 0x10003010u, "GIF_MODE" }, { 0x10003020u, "GIF_STAT" },
    { 0x10003800u, "VIF0_STAT" }, { 0x10003810u, "VIF0_FBRST" }, { 0x10003820u, "VIF0_ERR" },
    { 0x10003C00u, "VIF1_STAT" }, { 0x10003C10u, "VIF1_FBRST" }, { 0x10003C20u, "VIF1_ERR" },
    { 0x10004000u, "VIF0_FIFO" }, { 0x10005000u, "VIF1_FIFO" }, { 0x10006000u, "GIF_FIFO" },
    { D_CTRL, "D_CTRL" }, { D_STAT, "D_STAT" }, { 0x1000E020u, "D_PCR" }, { 0x1000E030u, "D_SQWC" },
    { I_STAT, "I_STAT" }, { I_MASK, "I_MASK" }, { D_ENABLER, "D_ENABLER" }, { D_ENABLEW, "D_ENABLEW" },
    { 0x12000000u, "GS_PMODE" }, { 0x12000020u, "GS_SMODE2" }, { 0x12000070u, "GS_DISPFB1" },
    { 0x12000080u, "GS_DISPLAY1" }, { 0x12000090u, "GS_DISPFB2" }, { 0x120000A0u, "GS_DISPLAY2" },
    { 0x120000E0u, "GS_BGCOLOR" }, { GS_CSR, "GS_CSR" }, { 0x12001010u, "GS_IMR" }, { 0x12001040u, "GS_BUSDIR" },
};

const char* EeRegName(unsigned int addr, char buf[16])
{
    static const char* const kRegs[] = { "CHCR", "MADR", "QWC", "TADR", "ASR0", "ASR1", 0, 0, "SADR" };
    unsigned int off = addr & 0xFFu;
    int ch = DmaChannelAt(addr & ~0xFFu);
    size_t i;
    for (i = 0; i < sizeof kNames / sizeof kNames[0]; i++)
        if (kNames[i].addr == (addr & ~3u))
            return kNames[i].name;
    if (ch < 0 || (off & 0xC) || off / 0x10 >= sizeof kRegs / sizeof kRegs[0] || !kRegs[off / 0x10])
        return NULL;
    snprintf(buf, 16, "D%d_%s", ch, kRegs[off / 0x10]);
    return buf;
}

void EeDevicesInstall(void)
{
    REG(GS_CSR) = GS_CSR_FIFO_EMPTY;
    gGsField = NowNs() / VBLANK_NS;
}
