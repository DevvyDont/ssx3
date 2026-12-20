// Host platform layer: plat/settings, the PC port's settings file (docs/port/SETTINGS.md). Never compiled by the PS2
// build.
//
// One INI file, settings.ini in the save folder (SaveFsRoot: %APPDATA%\SSX3 on Windows, SSX3_SAVE_DIR when set), or the
// file SSX3_SETTINGS names. The first run writes it with every key at its default and a comment per key. Sections are
// for the reader only (every key is unique). Each key can be overridden by an environment variable: SSX3_ and the key
// in upper case (SSX3_MSAA=1 for msaa). Read once, on first use, by any thread. Round O2: settings change while the
// game runs (the Graphics Options menu, plat/gfxsettings.h): each change calls the key's appliers.
#ifndef HOST_PLAT_SETTINGS_H
#define HOST_PLAT_SETTINGS_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * The value of setting @p key: a change made during this run (PlatSettingApply / PlatSettingSet: the menu, the
 * console's `set`), else the environment's SSX3_<KEY>, else the file's, else the built-in default (the keys are
 * listed in settings.c and SETTINGS.md). @return the text (never 0; "" for an empty value); unknown keys give ""
 */
const char* PlatSetting(const char* key);

/** PlatSetting as an integer; @p fallback when the value is empty or not a number. */
int PlatSettingInt(const char* key, int fallback);

/**
 * Round P1: sets @p key to @p value for this run and in the settings file: that key's line is changed in place (its
 * comments, the order, other and unknown keys stay; a key the file lacks is added to its section), and the file is
 * replaced atomically (a temporary file, then a rename: SaveFsWriteAtomic). Round O2: the key's appliers run
 * (PlatSettingsOnChange), and the value wins over an environment override for the rest of the run (the menu shows
 * and changes the effective value); the override wins again at the next start. Game thread.
 * @return 1, or 0 (an unknown key, a value with a line break, or the file cannot be written)
 */
int PlatSettingSet(const char* key, const char* value);

/**
 * Round O2: sets @p key to @p value for this run only (settings.ini unchanged) and calls its appliers
 * (PlatSettingsOnChange). PlatSettingSet is this and the file's write. @return 1, or 0 (an unknown key, a bad value)
 */
int PlatSettingApply(const char* key, const char* value);

/** Round O2: an applier: @p key changed to @p value (PlatSettingApply / PlatSettingSet), on the setter's thread. */
typedef void (*tPlatSettingChanged)(const char* key, const char* value, void* user);

/**
 * Round O2: registers @p fn for changes of @p key ("" for every key), with @p user. Appliers run in registration
 * order after the value is stored, so PlatSetting already gives the new value. @return 1, or 0 (the table is full)
 */
int PlatSettingsOnChange(const char* key, tPlatSettingChanged fn, void* user);

/** Round O2: a counter raised by every change during the run (PlatSettingApply / PlatSettingSet): poll it per frame. */
unsigned int PlatSettingsGeneration(void);

/**
 * Round C4: settings read live from the file. When the settings file changed since the last call (its time or size),
 * the values of the @p count keys @p keys are read from it again; each that changed is stored as a change made during
 * the run (PlatSettingsGeneration moves, its appliers run; an environment override still wins over it, a key the file
 * no longer names keeps its value). The first call only takes the file's time. Cheap enough to poll about once a
 * second (one stat when nothing changed). Game thread. @return the number of keys that changed
 */
int PlatSettingsReload(const char* const* keys, int count);

/** Round O2: @p key's built-in default ("" for an unknown key). */
const char* PlatSettingDefault(const char* key);

/** The settings file's path (after the first PlatSetting call; "" when it could not be placed). */
const char* PlatSettingsPath(void);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_SETTINGS_H */
