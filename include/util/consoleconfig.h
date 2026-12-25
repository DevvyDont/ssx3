#ifndef UTIL_CONSOLECONFIG_H
#define UTIL_CONSOLECONFIG_H
#pragma interface

// cConsoleConfig: the console's system settings and clock - the OSD date/time format, the wall clock (hour .. day,
// advanced from the app timer by updateDateTime), the TV aspect, digital sound out, the sound mode and the system
// language. One object, made by the static cConsoleConfig::construct (cConsoleConfig_construct:
// `cMemMan_alloc(0x38, "cPS2ConsoleConfig", 0, 0)` + the cPS2ConsoleConfig ctor) and kept as SSXApp->ConsoleConfig
// (0x9C, main/ssxapp.h). cPS2ConsoleConfig (below) is the PS2 implementation: its ctor fills every member from
// sceScf* / sceCdReadClock and adds no members.
// No EA path in the preview (the preview has no console-config code); On Tour compiles the class in its util unit
// (z:/main/game/source/util/all_in_one_util.cpp), and retail keeps the methods in unit util/consoleconfig
// (0x002C6F78..0x002C7478) and the destructors in seg/seg_1D3510, so the header goes under util/.
//
// Size 0x38: [R] cConsoleConfig_construct allocates 0x38; [O] On Tour cConsoleConfig and cPSPConsoleConfig are 0x38.
// Base classes: none. cConsoleConfig declares the first virtual (its destructor: vtable cConsoleConfig_vtbl, 1 slot =
// cConsoleConfig__cConsoleConfig), so its vptr follows its data (g++ 2.95): 0x34.
//
// Real C++ classes (`#pragma interface`: no unit emits their vtables; the equates bind g++'s names to the retail
// tables). Evidence tags:
//   [R] the constructor cPS2ConsoleConfig_cPS2ConsoleConfig (src/util/consoleconfig.cpp: stores every word 0x00..0x34),
//       the destructors _$_17cPS2ConsoleConfig / cConsoleConfig__cConsoleConfig (store the vtable at
//       0x34) and the 0x38 allocation;
//   [U] how retail code uses the field (getTime / getDate / updateDateTime; cBEOptionInterface::defaultGame reads
//       SSXApp->ConsoleConfig + 0x24);
//   [O] SSX On Tour's DWARF (class cConsoleConfig): member names, types and order, and the same offsets (On Tour's
//       bool m_bDigitalOut is a word too). Enums are ints.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"              // __builtin_delete (the destructor's delete)

struct cConsoleConfig {
    // The OSD date order (mDateFormat). [O] On Tour's enum eConsoleDateFormat, names and values; [U] setDateString
    // prints year, month, day for kCDate_YYYYMMDD, month first for kCDate_MMDDYYYY and day first for kCDate_DDMMYYYY.
    enum eConsoleDateFormat { kCDate_YYYYMMDD = 0, kCDate_MMDDYYYY = 1, kCDate_DDMMYYYY = 2 };
    // The OSD time notation (mTimeFormat). [O] On Tour's enum eConsoleTimeFormat, names and values; [U] setTimeString
    // prints the 24-hour time for kCTime_24HR and adds AM / PM for kCTime_12HR.
    enum eConsoleTimeFormat { kCTime_24HR = 0, kCTime_12HR = 1 };

    int mDateFormat;                // 0x00 [O] eConsoleDateFormat; [R] ctor: sceScfGetDateFormat 0..2, else 0
    int mTimeFormat;                // 0x04 [O] eConsoleTimeFormat; [R] ctor: sceScfGetTimeNotation 0/1, else 0
    int m_iHour;                    // 0x08 [O]; [R] ctor: RTC hour (BCD) or 0; [U] getTime, updateDateTime
                                    //      (addSecondsToTime's hour)
    int m_iMinute;                  // 0x0C [O]; [R] ctor: RTC minute or 0; [U] getTime, updateDateTime
    int m_iSecond;                  // 0x10 [O]; [R] ctor: RTC second or 0; [U] getTime, updateDateTime
    int m_iYear;                    // 0x14 [O]; [R] ctor: RTC year + 2000 or 2003; [U] getDate, updateDateTime
                                    //      (addDaysToDate's year)
    int m_iMonth;                   // 0x18 [O]; [R] ctor: RTC month or 10; [U] getDate, updateDateTime
    // The one month numberOfDays treats apart (months count from 1; name ours). [U] numberOfDays gives month 2 28 or
    // 29 days by isLeapYear.
    enum { kFebruary = 2 };
    int m_iDay;                     // 0x1C [O]; [R] ctor: RTC day or 14; [U] getDate, updateDateTime
    int m_iStartTick;               // 0x20 [O]; [R] ctor: SSXApp->TimerTick (0x18); [U] updateDateTime: elapsed ticks
                                    //      are measured from it, and it is reset to now
    int mTVAspect;                  // 0x24 [O] eConsoleTVAspect; [R] ctor 0; [U] cBEOptionInterface::defaultGame (1 -> 2,
                                    //      2 -> 1 widescreen modes)

    // The TV aspect ratio (mTVAspect). [O] On Tour's enum eConsoleTVAspect, names and values; [U]
    // cBEOptionInterface::defaultGame sets the anamorphic widescreen option for kCTV_AspectAnimorphic and 16:9 for
    // kCTV_Aspect169.
    enum eConsoleTVAspect { kCTV_Aspect43 = 0, kCTV_AspectAnimorphic = 1, kCTV_Aspect169 = 2 };

    int m_bDigitalOut;              // 0x28 [O] bool (a word); [R] ctor: 1 when sceScfGetSpdif returns 0, else 0
    int m_SoundMode;                // 0x2C [O] eConsoleSoundMode; [R] ctor 1
    // The sound mode (m_SoundMode). [O] On Tour's enum eConsoleSoundMode, names and values; [R] the PS2 ctor stores
    // kSndMode_Stereo.
    enum eConsoleSoundMode { kSndMode_Mono = 0, kSndMode_Stereo = 1, kSndMode_Surround = 2 };
    int mLanguage;                  // 0x30 [O] eConsoleLanguage; [R] ctor: sceScfGetLanguage 0..7, else 1
    // The system language (mLanguage). [O] On Tour's enum eConsoleLanguage, names and values; [U] the PS2 ctor keeps
    // sceScfGetLanguage's 0..7 as they are (the PS2 OSD's order: Japanese, English, French, Spanish, German, Italian,
    // Dutch, Portuguese) and falls back to kCLang_English.
    enum eConsoleLanguage {
        kCLang_Japanese = 0, kCLang_English = 1, kCLang_French = 2, kCLang_Spanish = 3, kCLang_German = 4,
        kCLang_Italian = 5, kCLang_Dutch = 6, kCLang_Portuguese = 7, kCLang_Chinese = 8, kCLang_Korean = 9
    };
    //   vptr 0x34 [R] cPS2ConsoleConfig_vtbl (ctor), cConsoleConfig_vtbl (cConsoleConfig's, stored by both
    //       destructors); slot 1 = destructor

    // [O] static cConsoleConfig* construct() (cMemMan_alloc + the cPS2ConsoleConfig ctor).
    static cConsoleConfig* construct() __asm__("cConsoleConfig_construct");
    // [O] cConsoleConfig() and ~cConsoleConfig() (On Tour's ctor is inline). The destructor is inline here: [R]
    // ~cPS2ConsoleConfig stores cConsoleConfig_vtbl itself; retail's out-of-line copy cConsoleConfig__cConsoleConfig
    // (util/all_in_one_util) stays a C function.
    cConsoleConfig() {}
    virtual ~cConsoleConfig() {}    // 1

    // Methods bound to their retail symbols by asm labels.
    void setTimeString(char* dst, int size, int hour, int min, int sec, int mode)
        __asm__("cConsoleConfig_setTimeString");
    void setDateString(char* dst, int size, int day, int month, int year, int mode)
        __asm__("cConsoleConfig_setDateString");
    void getTime(int *hour, int *minute, int *second) __asm__("cConsoleConfig_getTime");
    void getDate(int *day, int *month, int *year) __asm__("cConsoleConfig_getDate");
    int isLeapYear(int year) __asm__("cConsoleConfig_isLeapYear");
    int numberOfDays(int month, int year) __asm__("cConsoleConfig_numberOfDays");
    void addDaysToDate(int* day, int* month, int* year, int count) __asm__("cConsoleConfig_addDaysToDate");
    int addSecondsToTime(int* sec, int* min, int* hour, int add) __asm__("cConsoleConfig_addSecondsToTime");
    void updateDateTime() __asm__("cConsoleConfig_updateDateTime");
};

CHECK_OFFSET(cConsoleConfig, mDateFormat, 0x00);
CHECK_OFFSET(cConsoleConfig, mTimeFormat, 0x04);
CHECK_OFFSET(cConsoleConfig, m_iHour, 0x08);
CHECK_OFFSET(cConsoleConfig, m_iMinute, 0x0C);
CHECK_OFFSET(cConsoleConfig, m_iSecond, 0x10);
CHECK_OFFSET(cConsoleConfig, m_iYear, 0x14);
CHECK_OFFSET(cConsoleConfig, m_iMonth, 0x18);
CHECK_OFFSET(cConsoleConfig, m_iDay, 0x1C);
CHECK_OFFSET(cConsoleConfig, m_iStartTick, 0x20);
CHECK_OFFSET(cConsoleConfig, mTVAspect, 0x24);
CHECK_OFFSET(cConsoleConfig, m_bDigitalOut, 0x28);
CHECK_OFFSET(cConsoleConfig, m_SoundMode, 0x2C);
CHECK_OFFSET(cConsoleConfig, mLanguage, 0x30);
CHECK_SIZE(cConsoleConfig, 0x38);
RETAIL_VTABLE_ALIAS("_vt$14cConsoleConfig", "cConsoleConfig_vtbl")

// cPS2ConsoleConfig: the PS2 cConsoleConfig. Adds no members ([R] its ctor stores nothing past 0x34 and the
// allocation is cConsoleConfig's 0x38; [O] On Tour's cPSPConsoleConfig is 0x38 with no members). Vtable
// cPS2ConsoleConfig_vtbl (0x00486798, 1 slot = _$_17cPS2ConsoleConfig).
struct cPS2ConsoleConfig : public cConsoleConfig {
    // What sceScfGetSpdif reports for the OSD's digital (optical) audio output setting (names ours). [U] the ctor sets
    // m_bDigitalOut for kSpdifOn and clears it for kSpdifOff or anything else.
    enum eSpdif { kSpdifOn = 0, kSpdifOff = 1 };

    // Methods bound to their retail symbols by asm labels.
    cPS2ConsoleConfig() __asm__("cPS2ConsoleConfig_cPS2ConsoleConfig");
    ~cPS2ConsoleConfig();           // 1 (_$_17cPS2ConsoleConfig)
};
RETAIL_VTABLE_ALIAS("_vt$17cPS2ConsoleConfig", "cPS2ConsoleConfig_vtbl")

CHECK_SIZE(cPS2ConsoleConfig, 0x38);

extern void* cConsoleConfig_vtbl[];

#endif /* UTIL_CONSOLECONFIG_H */
