#ifndef SEG_KBREADER_H
#define SEG_KBREADER_H

// A USB keyboard's 0x8C-byte read buffer (sceUsbKbRead fills it), from the keyboard reader in seg/seg_2F41F8
// (kbReader_*). [U] kbReader_startRead / kbReader_finishRead compare the first two words with the last read's,
// kbReader_finishRead tests the key count, kbReader_translateKey / kbReader_isKeyDown read the key codes from +0xC,
// kbReader_getVirtualKey / kbReader_getKeyChar read the LED and modifier words; the reader keeps its ready flag at
// +0x88; kbReader_takeReadBuffer hands one to cUsbKeyboard_update (online/usbkeyboard.h), which copies the LED word's
// bit 0 into its slot flags. The first 0x88 bytes look like Sony libusbkb's USBKBDATA_t (LED, modifiers, count, key
// codes). Name ours.

#include "layout.h"

#ifndef __cplusplus
typedef struct sKbRead sKbRead;
#endif

struct sKbRead {
    unsigned led;                       /* 0x00: LED word (bit 0 Num Lock) */
    unsigned mkey;                      /* 0x04: modifier-key word */
    int len;                            /* 0x08: number of key codes */
    unsigned short keycode[62];         /* 0x0C: USB HID key codes */
    unsigned char ready;                /* 0x88: 1 when the buffer holds unread data */
};

CHECK_OFFSET(sKbRead, led, 0x00);
CHECK_OFFSET(sKbRead, mkey, 0x04);
CHECK_OFFSET(sKbRead, len, 0x08);
CHECK_OFFSET(sKbRead, keycode, 0x0C);
CHECK_OFFSET(sKbRead, ready, 0x88);
CHECK_SIZE(sKbRead, 0x8C);

#endif /* SEG_KBREADER_H */
