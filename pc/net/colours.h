// pc/net/colours.h: the online players' colours, one per slot P1-P6 (round N3H; notes/online/RACE.md section 13).
// Host build only. The same table on every machine: a player has one colour wherever it is shown (the overhead
// nametags, the course-progress widget's arrows, the online UI: notes/online/UX1.md).
#ifndef PC_NET_COLOURS_H
#define PC_NET_COLOURS_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * The colour of slot @p slot (0 .. 5: P1 .. P6) as 0..255 red, green and blue.
 * @param slot the slot (out of range: white)
 * @param rgb  receives the three channels
 */
void PcNetSlotColour(int slot, unsigned char rgb[3]);

#ifdef __cplusplus
}
#endif
#endif // PC_NET_COLOURS_H
