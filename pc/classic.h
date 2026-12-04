// pc/classic.h: the master switch `classic` (round M2; pc/README.md "Classic"). Host build only.
//
// settings.ini's `classic = 1` (SSX3_CLASSIC=1) puts every pc/ feature at its classic value, the PS2's behaviour,
// whatever the feature's own key says: the classic determinism gate (tools/port/classic_check.sh) sets it, so a new
// feature whose default is not classic needs no change there. Every pc/ feature that changes the game reads its
// setting through PcSettingOr. Excluded: display-only features with no effect on the game (the performance overlay,
// pc/options.cpp), which stay as set.
#ifndef PC_CLASSIC_H
#define PC_CLASSIC_H
#ifdef __cplusplus
extern "C" {
#endif
/** 1 when the setting `classic` is 1 (read once; logged when on), else 0. */
int PcClassic(void);
/**
 * A pc/ feature's setting: @p classicValue (the value that gives the PS2's behaviour) when PcClassic(), else the
 * setting @p key (PlatSetting: SSX3_<KEY>, settings.ini or its default). @return the text (never 0)
 */
const char* PcSettingOr(const char* key, const char* classicValue);
#ifdef __cplusplus
}
#endif
#endif /* PC_CLASSIC_H */
