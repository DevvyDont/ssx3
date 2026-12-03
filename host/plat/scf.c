// Host platform layer: plat/misc, the console's system configuration (libscf) (notes/port/PLATFORM.md).
//
// The game's cPS2ConsoleConfig reads the console's OSD settings through libscf; here they are fixed North American
// defaults (the disc is NTSC-U) and the clock conversions use the host's time zone. TODO(plat/misc): language, date
// and time format from the OS locale (cPCConsoleConfig, PLATFORM.md).
//
// The PS2's real-time clock keeps Japan time (UTC+9); sceCdReadClock (cdvd.c) returns it so, and the two converters
// below turn it into UTC or the host's local time, as libscf does with the console's time zone setting.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#ifdef _WIN32
#define _POSIX_THREAD_SAFE_FUNCTIONS 200112L   // mingw time.h: gmtime_r / localtime_r
#endif
#include <time.h>

#ifdef _WIN32
#define timegm _mkgmtime     // the UCRT's name for it
#endif

enum { SCF_SPDIF_OFF = 1, SCF_LANG_ENGLISH = 1, SCF_DATE_MMDDYYYY = 1, SCF_TIME_12HOUR = 1 };

/** sceScfGetSpdif: the optical output setting: off. */
int sceScfGetSpdif(void)
{
    return SCF_SPDIF_OFF;
}

/** sceScfGetLanguage: English. */
int sceScfGetLanguage(void)
{
    return SCF_LANG_ENGLISH;
}

/** sceScfGetDateFormat: month / day / year. */
int sceScfGetDateFormat(void)
{
    return SCF_DATE_MMDDYYYY;
}

/** sceScfGetTimeNotation: 12-hour. */
int sceScfGetTimeNotation(void)
{
    return SCF_TIME_12HOUR;
}

static int FromBcd(unsigned char v)
{
    return (v >> 4) * 10 + (v & 15);
}

static unsigned char ToBcd(int v)
{
    return (unsigned char)(((v / 10) << 4) | (v % 10));
}

/** The UTC time of an sceCdCLOCK record {stat, second, minute, hour, pad, day, month, year} that holds Japan time. */
static time_t ClockToUtc(const unsigned char* clock)
{
    struct tm tm = { 0 };
    tm.tm_sec = FromBcd(clock[1]);
    tm.tm_min = FromBcd(clock[2]);
    tm.tm_hour = FromBcd(clock[3]);
    tm.tm_mday = FromBcd(clock[5]);
    tm.tm_mon = FromBcd(clock[6] & 0x1F) - 1;
    tm.tm_year = FromBcd(clock[7]) + 100;
    return timegm(&tm) - 9 * 3600;
}

static void TmToClock(const struct tm* tm, unsigned char* clock)
{
    clock[1] = ToBcd(tm->tm_sec);
    clock[2] = ToBcd(tm->tm_min);
    clock[3] = ToBcd(tm->tm_hour);
    clock[5] = ToBcd(tm->tm_mday);
    clock[6] = ToBcd(tm->tm_mon + 1);
    clock[7] = ToBcd(tm->tm_year % 100);
}

/** sceScfGetGMTfromRTC(clock): converts a Japan-time clock record to UTC, in place. */
void sceScfGetGMTfromRTC(unsigned char* clock)
{
    time_t t = ClockToUtc(clock);
    struct tm tm;
    gmtime_r(&t, &tm);
    TmToClock(&tm, clock);
}

/** sceScfGetLocalTimefromRTC(clock): converts a Japan-time clock record to the host's local time, in place. */
void sceScfGetLocalTimefromRTC(unsigned char* clock)
{
    time_t t = ClockToUtc(clock);
    struct tm tm;
    localtime_r(&t, &tm);
    TmToClock(&tm, clock);
}
