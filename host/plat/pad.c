// Host platform layer: plat/input, the PS2 pad library (libpad) under the game's cPS2PadDevice
// (notes/port/PLATFORM.md).
//
// TODO(plat/input): cPCPadDevice (XInput and keyboard) at cPadDevice_construct. Until then port 0 holds a digital pad
// (id 4, no analog mode, no pressure, no actuators) with no button pressed, and every other port is empty. So the
// game's pad state machine (cPS2PadDevice::sampleButtons) goes from open to read without mode changes, exactly as it
// would with a digital controller plugged in.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include <string.h>

enum { PAD_CALL_OK = 1, PAD_STATE_DISCONNECT = 0, PAD_STATE_STABLE = 6, PAD_REQ_COMPLETE = 0, PAD_ID_DIGITAL = 4 };
enum { PAD_DATA_SIZE = 32 };

static int Connected(int port, int slot)
{
    return port == 0 && slot == 0;
}

/** scePadInit(mode): starts the pad library. */
int scePadInit(int mode)
{
    (void)mode;
    return 1;
}

/** scePadPortOpen(port, slot, dmaBuffer) (func_003FF708 in the decomp): opens a port. */
int func_003FF708(int port, int slot, void* dmaBuffer)
{
    (void)port;
    (void)slot;
    (void)dmaBuffer;
    return PAD_CALL_OK;
}

/** scePadPortClose(port, slot). */
int scePadPortClose(int port, int slot)
{
    (void)port;
    (void)slot;
    return PAD_CALL_OK;
}

/** scePadGetState(port, slot): stable for the pad in port 0, disconnected elsewhere. */
int scePadGetState(int port, int slot)
{
    return Connected(port, slot) ? PAD_STATE_STABLE : PAD_STATE_DISCONNECT;
}

/** scePadGetReqState(port, slot): the last request completed. */
int scePadGetReqState(int port, int slot)
{
    (void)port;
    (void)slot;
    return PAD_REQ_COMPLETE;
}

/** scePadInfoMode(port, slot, term, offs): the current id (term 1) is digital; no extended id (term 2), no modes. */
int scePadInfoMode(int port, int slot, int term, int offs)
{
    (void)offs;
    if (!Connected(port, slot))
        return 0;
    return term == 1 ? PAD_ID_DIGITAL : 0;
}

/** scePadRead(port, slot, data): status 0, id 0x41 (digital, one word), no button pressed (active low). */
int scePadRead(int port, int slot, unsigned char* data)
{
    memset(data, 0, PAD_DATA_SIZE);
    if (!Connected(port, slot))
        return 0;
    data[1] = 0x41;
    data[2] = 0xFF;
    data[3] = 0xFF;
    memset(data + 4, 0x80, 4);      // the sticks centred, should anything read them
    return PAD_DATA_SIZE;
}

/** scePadInfoAct(port, slot, actno, term): no actuators. */
int scePadInfoAct(int port, int slot, int actno, int term)
{
    (void)port;
    (void)slot;
    (void)actno;
    (void)term;
    return 0;
}

/** scePadInfoPressMode(port, slot): no pressure-sensitive mode (0). */
int scePadInfoPressMode(int port, int slot)
{
    (void)port;
    (void)slot;
    return 0;
}

/** scePadSetMainMode / scePadEnterPressMode / scePadSetActAlign / scePadSetActDirect: accepted, no effect. */
int scePadSetMainMode(int port, int slot, int mode, int lock)
{
    (void)port;
    (void)slot;
    (void)mode;
    (void)lock;
    return PAD_CALL_OK;
}

int scePadEnterPressMode(int port, int slot)
{
    (void)port;
    (void)slot;
    return PAD_CALL_OK;
}

int scePadSetActAlign(int port, int slot, const unsigned char* data)
{
    (void)port;
    (void)slot;
    (void)data;
    return PAD_CALL_OK;
}

int scePadSetActDirect(int port, int slot, const unsigned char* data)
{
    (void)port;
    (void)slot;
    (void)data;
    return PAD_CALL_OK;
}

// ---- libusbkb ------------------------------------------------------------------------------------------------------

/**
 * sceUsbKbInit(maxConnect): fails (-1, as when the keyboard driver's RPC server can't be bound), so kbReader_init
 * reports no USB keyboard and the game runs without one. TODO(plat/input): the host keyboard behind cUsbKeyboard.
 */
int sceUsbKbInit(int* maxConnect)
{
    *maxConnect = 0;
    return -1;
}
