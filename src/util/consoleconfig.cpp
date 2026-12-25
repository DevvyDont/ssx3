#include "common.h"
#include "util/consoleconfig.h"
#include "main/ssxapp.h"
#include "bx/memnew.h"
#include "sce/libscf.h"

//100%
INCLUDE_ASM("util/consoleconfig", setTimeString__14cConsoleConfigPciiiii);
#ifdef SKIP_ASM
extern "C" void sprintf2(char* buf, const char* fmt, ...);
extern "C" void strncpy1(char* dst, const char* src, int size);
extern char str_pct_02d_pct_02d_pct_02d_AM[];
extern char str_pct_02d_pct_02d_pct_02d_PM[];

/**
 * Formats a time of day as "hh:mm:ss", in 24-hour or AM/PM form.
 *
 * kCTime_24HR prints the 24-hour time. kCTime_12HR adds " AM" before noon; from 12 on it adds " PM" and prints
 * hour % 13 - 12 as the hour, which gives 0 for 12 and negative values from 13 on. Any other mode copies an
 * uninitialised buffer. The text goes to @p dst through strncpy1(), a bounded copy of 16-bit units.
 *
 * @param dst   destination buffer
 * @param size  most units strncpy1() copies
 * @param hour  hour, 0-23
 * @param min   minutes
 * @param sec   seconds
 * @param mode  the time notation (eConsoleTimeFormat): kCTime_24HR for 24-hour time, kCTime_12HR for AM/PM
 */
void cConsoleConfig::setTimeString(char* dst, int size, int hour, int min, int sec, int mode)
{
    char buf[0x40];
    switch (mode) {
    case kCTime_24HR:
        sprintf2(buf, "%02d:%02d:%02d", hour, min, sec);
        break;
    case kCTime_12HR:
        if (hour < 12) {
            sprintf2(buf, str_pct_02d_pct_02d_pct_02d_AM, hour, min, sec);
        } else {
            sprintf2(buf, str_pct_02d_pct_02d_pct_02d_PM, hour % 13 - 12, min, sec);
        }
        break;
    }
    strncpy1(dst, buf, size);
}
#endif

//100%
INCLUDE_ASM("util/consoleconfig", setDateString__14cConsoleConfigPciiiii);
#ifdef SKIP_ASM
/**
 * Formats a date into @p dst, in one of three orders.
 *
 * kCDate_YYYYMMDD prints "yyyy:mm:dd" (str_pct_04d_pct_02d_pct_02d, year, month, day), kCDate_MMDDYYYY "mm:dd:yyyy" and
 * kCDate_DDMMYYYY "dd:mm:yyyy" (both str_pct_02d_pct_02d_pct_04d). Any other mode copies an uninitialised buffer. The
 * text goes to
 * @p dst through strncpy1(), a bounded copy of 16-bit units, as in cConsoleConfig::setTimeString.
 *
 * @param dst  destination buffer
 * @param size  most units strncpy1() copies
 * @param day  day of the month
 * @param month  month, 1-12
 * @param year  year
 * @param mode  the date order (eConsoleDateFormat): year, month or day first
 */
void cConsoleConfig::setDateString(char* dst, int size, int day, int month, int year, int mode)
{
    char buf[0x40];
    switch (mode) {
    case kCDate_YYYYMMDD:
        sprintf2(buf, "%04d:%02d:%02d", year, month, day);
        break;
    case kCDate_MMDDYYYY:
        sprintf2(buf, "%02d:%02d:%04d", month, day, year);
        break;
    case kCDate_DDMMYYYY:
        sprintf2(buf, "%02d:%02d:%04d", day, month, year);
        break;
    }
    strncpy1(dst, buf, size);
}
#endif
//100%
INCLUDE_ASM("util/consoleconfig", getTime__14cConsoleConfigPiN21);
#ifdef SKIP_ASM
extern "C" void updateDateTime__14cConsoleConfig(cConsoleConfig*);

/**
 * Brings the console clock up to date (cConsoleConfig::updateDateTime) and returns the time: hour (+0x8), minute (+0xC) and second
 * (+0x10).
 *
 * @param hour  receives the hour
 * @param minute  receives the minute
 * @param second  receives the second
 */
void cConsoleConfig::getTime(int *hour, int *minute, int *second)
{
    updateDateTime();
    *hour = (m_iHour);
    *minute = (m_iMinute);
    *second = (m_iSecond);
}
#endif
//100%
INCLUDE_ASM("util/consoleconfig", getDate__14cConsoleConfigPiN21);
#ifdef SKIP_ASM
/**
 * Brings the console clock up to date (cConsoleConfig::updateDateTime) and returns the date: day (+0x1C), month (+0x18) and year
 * (+0x14).
 *
 * @param day  receives the day of the month
 * @param month  receives the month
 * @param year  receives the year
 */
void cConsoleConfig::getDate(int *day, int *month, int *year)
{
    updateDateTime();
    *day = (m_iDay);
    *month = (m_iMonth);
    *year = (m_iYear);
}
#endif
//100%
INCLUDE_ASM("util/consoleconfig", isLeapYear__14cConsoleConfigi);
#ifdef SKIP_ASM
/**
 * Tells whether @p year is a Gregorian leap year: divisible by 4, and not by 100 unless also by 400.
 *
 * @param year  the year
 * @return 1 for a leap year, else 0
 */
int cConsoleConfig::isLeapYear(int year)
{
    int leap;

    leap = 0;
    if (!(year & 3)) {
        leap = 1;
        if ((year % 100) == 0) {
            leap = (year % 400) == 0;
        }
    }
    return leap;
}
#endif
//100%
INCLUDE_ASM("util/consoleconfig", numberOfDays__14cConsoleConfigii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns the number of days in @p month of @p year: 28 or 29 for February (isLeapYear), otherwise 31 or 30 by the
 * alternating rule shifted after July (31 for odd months up to 7 and even months from 8 on).
 *
 * @param month  month, 1-12
 * @param year  year, for February
 * @return days in that month
 */
int cConsoleConfig::numberOfDays(int month, int year)
{
    int m = month;
    if (month != cConsoleConfig::kFebruary) {
        if (m >= 8) m++;
        return (m & 1) ? 31 : 30;
    }
    m = isLeapYear(year);
    return m == 0 ? 28 : 29;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/consoleconfig", addDaysToDate__14cConsoleConfigPiN21i);
#ifdef SKIP_ASM
/**
 * Adds @p count days to the date @p day / @p month / @p year, carrying into the next month and year.
 *
 * Moves a month at a time (numberOfDays gives each month's length), restarting at day 1 and wrapping month 13 to 1 of
 * the next year. Does nothing for @p count <= 0.
 *
 * @param day  day of the month, updated
 * @param month  month, updated
 * @param year  year, updated
 * @param count  days to add
 */
void cConsoleConfig::addDaysToDate(int* day, int* month, int* year, int count)
{
    int dim;
    int newMonth;
    int cur;
    int rest;

    if (count > 0) {
        do {
            dim = numberOfDays(*month, *year);
            cur = *day;
            if (dim < cur + count) {
                rest = count - 1;
                *day = 1;
                count = rest - (dim - cur);
                newMonth = *month + 1;
                *month = newMonth;
                if (newMonth >= 13) {
                    *month = 1;
                    *year += 1;
                }
            } else {
                *day = cur + count;
                count = 0;
            }
        } while (count > 0);
    }
}
#endif
//100%
INCLUDE_ASM("util/consoleconfig", addSecondsToTime__14cConsoleConfigPiN21i);
#ifdef SKIP_ASM
/**
 * Adds @p add seconds to the time @p hour : @p min : @p sec and returns the whole days that overflowed.
 *
 * Converts to seconds, adds, splits off the days (86400 s each) and writes back hour, minute and second. Negative
 * totals are not handled.
 *
 * @param sec  seconds, updated
 * @param min  minutes, updated
 * @param hour  hours, updated
 * @param add  seconds to add
 * @return the number of days carried
 */
int cConsoleConfig::addSecondsToTime(int* sec, int* min, int* hour, int add)
{
    int total;
    int rem;
    int days;

    total = *hour * 3600 + *min * 0x3C + *sec + add;
    days = total / 86400;
    rem = total % 86400;
    *hour = (rem / 3600) % 24;
    *min = (rem / 60) % 60;
    *sec = rem % 60;
    return days;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("util/consoleconfig", updateDateTime__14cConsoleConfig);
#ifdef SKIP_ASM
/**
 * Advances the console clock by the whole seconds elapsed since the last advance.
 *
 * The elapsed seconds are (SSXApp + 0x18, the current tick - the start tick +0x20) / SSXApp + 0x10 (ticks per second).
 * When at least one has passed it sets the start tick to now (so the sub-second remainder is dropped and the clock
 * slowly falls behind), adds them to second/minute/hour (cConsoleConfig::addSecondsToTime on +0x10/+0xC/+0x8) and adds the carried days to
 * day/month/year (cConsoleConfig::addDaysToDate on +0x1C/+0x18/+0x14).
 */
void cConsoleConfig::updateDateTime()
{
    int rem;
    int now;
    int ticks;

    now = SSXApp->TimerTick;
    ticks = (now - m_iStartTick) / SSXApp->TimerHz;
    if (ticks != 0) {
        m_iStartTick = now;
        rem = addSecondsToTime(&m_iSecond, &m_iMinute, &m_iHour, ticks);
        if (rem != 0) {
            addDaysToDate(&m_iDay, &m_iMonth, &m_iYear, rem);
        }
    }
}
#endif

//100%
INCLUDE_ASM("util/consoleconfig", construct__14cConsoleConfig);
#ifdef SKIP_ASM
/**
 * Allocates and constructs the console configuration object.
 *
 * A new cPS2ConsoleConfig (0x38 bytes from cMemMan_alloc, named "cPS2ConsoleConfig"), whose constructor fills the
 * object from the console's system settings and clock. The app keeps the result in ConsoleConfig.
 *
 * @return the new console configuration object
 */
cConsoleConfig* cConsoleConfig::construct()
{
    return new ("cPS2ConsoleConfig", 0, 0) cPS2ConsoleConfig;
}
#endif

//100%
INCLUDE_ASM("util/consoleconfig", __17cPS2ConsoleConfig);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" int sceCdReadClock(unsigned char* clock);


/**
 * Constructs the PS2 console configuration object from the system settings and clock.
 *
 * Clears mTVAspect (kCTV_Aspect43). From the OSD configuration it stores 1 at +0x28 when
 * sceScfGetSpdif (config bit 0) returns kSpdifOn, else 0; kSndMode_Stereo at +0x2C; the language from sceScfGetLanguage
 * (kCLang_Japanese to kCLang_Portuguese, otherwise kCLang_English) at +0x30; sceScfGetDateFormat's eConsoleDateFormat
 * (else kCDate_YYYYMMDD) at +0x0 and sceScfGetTimeNotation's eConsoleTimeFormat (else kCTime_24HR) at +0x4. When
 * sceCdReadClock reads the real-time clock, sceScfGetLocalTimefromRTC converts it from Japan time to the console's time
 * zone and the BCD bytes give the hour, minute and second (+0x8 to +0x10) and the year (+ 2000), month and day (+0x14
 * to +0x1C); otherwise the date defaults to 2003-10-14 at 00:00:00. +0x20 takes the word at SSXApp+0x18.
 */
cPS2ConsoleConfig::cPS2ConsoleConfig()
{
    unsigned char clock[8];
    mTVAspect = kCTV_Aspect43;
    int osdSetting = sceScfGetSpdif();
    switch (osdSetting) {
    case kSpdifOn:
        m_bDigitalOut = 1;
        break;
    case kSpdifOff:
        m_bDigitalOut = 0;
        break;
    default:
        m_bDigitalOut = 0;
        break;
    }
    m_SoundMode = kSndMode_Stereo;
    switch (sceScfGetLanguage()) {
    case kCLang_Japanese:
        mLanguage = kCLang_Japanese;
        break;
    case kCLang_English:
        mLanguage = kCLang_English;
        break;
    case kCLang_French:
        mLanguage = kCLang_French;
        break;
    case kCLang_Spanish:
        mLanguage = kCLang_Spanish;
        break;
    case kCLang_German:
        mLanguage = kCLang_German;
        break;
    case kCLang_Italian:
        mLanguage = kCLang_Italian;
        break;
    case kCLang_Dutch:
        mLanguage = kCLang_Dutch;
        break;
    case kCLang_Portuguese:
        mLanguage = kCLang_Portuguese;
        break;
    default:
        mLanguage = kCLang_English;
        break;
    }
    osdSetting = sceScfGetDateFormat();
    switch (osdSetting) {
    case kCDate_YYYYMMDD:
        mDateFormat = kCDate_YYYYMMDD;
        break;
    case kCDate_MMDDYYYY:
        mDateFormat = osdSetting;
        break;
    case kCDate_DDMMYYYY:
        mDateFormat = osdSetting;
        break;
    default:
        mDateFormat = kCDate_YYYYMMDD;
        break;
    }
    osdSetting = sceScfGetTimeNotation();
    switch (osdSetting) {
    case kCTime_24HR:
        mTimeFormat = kCTime_24HR;
        break;
    case kCTime_12HR:
        mTimeFormat = kCTime_12HR;
        break;
    default:
        mTimeFormat = kCTime_24HR;
        break;
    }
    if (sceCdReadClock(clock) != 0) {
        sceScfGetLocalTimefromRTC(clock);
        m_iHour = (clock[3] & 0xF) + (clock[3] >> 4) * 10;
        m_iMinute = (clock[2] & 0xF) + (clock[2] >> 4) * 10;
        m_iSecond = (clock[1] & 0xF) + (clock[1] >> 4) * 10;
        m_iYear = (clock[7] & 0xF) + (clock[7] >> 4) * 10 + 2000;
        m_iMonth = (clock[6] & 0xF) + (clock[6] >> 4) * 10;
        m_iDay = (clock[5] & 0xF) + (clock[5] >> 4) * 10;
    } else {
        m_iYear = 2003;
        m_iMonth = 10;
        m_iDay = 14;
        m_iHour = 0;
        m_iMinute = 0;
        m_iSecond = 0;
    }
    m_iStartTick = SSXApp->TimerTick;
}
#endif
