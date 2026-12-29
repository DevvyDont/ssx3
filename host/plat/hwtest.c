// tools/pc/hw_selftest.sh's program (round NOFAULT): hwmap.c and eedevices.c alone, without the game. Built only by
// that script (HW_SELFTEST_MAIN); an empty unit in every other build.
//
// "calls" and "watched": a sequence of register accesses, by eedevices.c's calls or at the registers' PS2 addresses
// under the watch; both must print the same values, and the watch must have counted the second's (so a count of 0 in a
// game run means something) and none of the first's.
// "touch ADDR": one write at ADDR, for a build or a run without the watch: it must end in the crash report.
#ifdef HW_SELFTEST_MAIN
#include "eekernel.h"
#include "hostlog.h"
#include "hwmap.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// volatile: the watch's handler changes them inside a plain load or store
static volatile uint64_t gNow = 1000000000ull;
static volatile int gInterrupts;

unsigned long long HostEeNowNs(void)
{
    return gNow += 250;             // lockstep's clock: each reading costs 250 ns, so the readings are compared too
}

void HostLog(const char* module, const char* fmt, ...)
{
    (void)module;
    (void)fmt;
}

void HostFatal(const char* module, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[%s] FATAL: ", module);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    exit(3);
}

void HostDmacInterrupt(int channel)
{
    (void)channel;
}

void HostRaiseInterrupt(void (*fn)(int), int arg)
{
    (void)fn;
    gInterrupts += 1 + arg;
}

static uint32_t Load(int direct, unsigned int a)
{
    return direct ? EeRegRead32(a) : *(volatile uint32_t*)(unsigned long)a;
}

static void Store(int direct, unsigned int a, uint32_t v)
{
    if (direct)
        EeRegWrite32(a, v);
    else
        *(volatile uint32_t*)(unsigned long)a = v;
}

enum { kOut = 64 };

/** The accesses: the library tick's (libtimer.c), D_STAT's and I_MASK's odd writes, a scratchpad DMA, the GS CSR. */
static int Sequence(int direct, uint32_t* out)
{
    static unsigned char mem[64] __attribute__((aligned(16)));
    int n = 0, k;
    memset(mem, 0x5A, sizeof mem);
    memset((void*)0x70000000ul, 0, sizeof mem);
    Store(direct, 0x10000800u, 0);
    Store(direct, 0x10000820u, 0x2580);
    Store(direct, 0x10000810u, 2 | 0x180);
    for (k = 0; k < 4; k++) {
        gNow += 16700000;
        out[n++] = HwTimersDue(gNow);
        out[n++] = Load(direct, 0x10000820u);
        out[n++] = Load(direct, 0x10000800u);
        Store(direct, 0x10000820u, 0x2580 + out[n - 2] - out[n - 1]);
        Store(direct, 0x10000800u, 0);
        Store(direct, 0x10000810u, HwRead32(0x10000810u) | 0x400);
        out[n++] = Load(direct, 0x10000810u);
        out[n++] = (uint32_t)HwTimersNextDue();
    }
    Store(direct, 0x1000E010u, 0x03000000u);        // D_STAT: the masks of channels 8 and 9 toggled on
    Store(direct, 0x1000F010u, 0x0Cu);
    Store(direct, 0x1000D410u, (uint32_t)(unsigned long)mem);
    Store(direct, 0x1000D480u, 0);
    Store(direct, 0x1000D420u, sizeof mem / 16);
    Store(direct, 0x1000D400u, 0x100);              // toSPR
    out[n++] = Load(direct, 0x1000D400u);
    out[n++] = Load(direct, 0x1000D420u);
    out[n++] = Load(direct, 0x1000E010u);
    Store(direct, 0x1000E010u, 0x02000200u);        // acknowledged, its mask off again
    out[n++] = Load(direct, 0x1000E010u);
    out[n++] = Load(direct, 0x1000F010u);
    out[n++] = (uint32_t)memcmp((void*)0x70000000ul, mem, sizeof mem);
    gNow += 50000000;
    out[n++] = Load(direct, 0x12001000u);
    Store(direct, 0x12001000u, 8);
    out[n++] = Load(direct, 0x12001000u);
    out[n++] = (uint32_t)gNow;
    out[n++] = (uint32_t)gInterrupts;
    return n;
}

int main(int argc, char** argv)
{
    uint32_t v[kOut];
    int n, i;
    if (argc > 2 && !strcmp(argv[1], "touch")) {
        *(volatile uint32_t*)strtoul(argv[2], NULL, 16) = 1;
        puts("touch: the write went through");
        return 0;
    }
    if (argc < 2 || (strcmp(argv[1], "calls") && strcmp(argv[1], "watched")))
        return 2;
    n = Sequence(!strcmp(argv[1], "calls"), v);
    printf("%d values:", n);
    for (i = 0; i < n; i++)
        printf(" %x", v[i]);
    puts("");
    return 0;
}
#else
typedef int HwSelftestUnused;
#endif
