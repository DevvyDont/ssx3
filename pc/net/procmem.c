// pc/net/procmem.c: the process's memory, for the online gates (round N3D; notes/online/ROLLBACK.md section 14). Host
// build only. A 32-bit client's address space is the limit a rendered client met (the rollback ring's full copies); the
// line says how much of it a session used and how high its addresses went (a large-address-aware exe may use 4 GB).
#ifdef _WIN32
#define PSAPI_VERSION 2
#include <windows.h>
#include <psapi.h>
#endif
#include <stdio.h>
#include <string.h>

#include "procmem.h"

#ifdef _WIN32

void PcProcMemLine(char* buf, int cap)
{
    PROCESS_MEMORY_COUNTERS_EX pmc;
    MEMORY_BASIC_INFORMATION mi;
    unsigned long long used = 0, top = 0, a = 0x10000;
    memset(&pmc, 0, sizeof pmc);
    pmc.cb = sizeof pmc;
    K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof pmc);
    // the address space: every region not free (reserved or committed), and the highest one's end
    while (a < 0x100000000ull && VirtualQuery((void*)(unsigned long)a, &mi, sizeof mi)) {
        unsigned long long end = (unsigned long long)(unsigned long)mi.BaseAddress + mi.RegionSize;
        if (mi.State != MEM_FREE) {
            used += mi.RegionSize;
            top = end;
        }
        if (end <= a)
            break;
        a = end;
    }
    snprintf(buf, (size_t)cap, "peak working set %.1f MB, peak private %.1f MB (now %.1f MB), address space in use "
             "%.1f MB, its top %#llx", pmc.PeakWorkingSetSize / 1048576.0, pmc.PeakPagefileUsage / 1048576.0,
             pmc.PrivateUsage / 1048576.0, used / 1048576.0, top);
}

#else

/** A "Name:   N kB" line of /proc/self/status, in MB (-1: not there). */
static double StatusMB(const char* text, const char* name)
{
    const char* p = strstr(text, name);
    unsigned long kb;
    return p && sscanf(p + strlen(name), " %lu", &kb) == 1 ? kb / 1024.0 : -1.0;
}

void PcProcMemLine(char* buf, int cap)
{
    char text[4096];
    size_t n = 0;
    FILE* f = fopen("/proc/self/status", "r");
    if (f) {
        n = fread(text, 1, sizeof text - 1, f);
        fclose(f);
    }
    text[n] = 0;
    snprintf(buf, (size_t)cap, "peak working set %.1f MB (VmHWM), address space %.1f MB at most (VmPeak, now %.1f MB)",
             StatusMB(text, "VmHWM:"), StatusMB(text, "VmPeak:"), StatusMB(text, "VmSize:"));
}

#endif
