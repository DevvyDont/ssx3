#include "common.h"
#include "eeasm.h"
#include "ealib/eaxadecf.h"
#include "ealib/mtdecf.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/mix.h"
#include "ealib/pathlib.h"
#include "libc.h"

#ifdef SKIP_ASM
struct E_6DE0 { int pad; int len:31; int flag:1; unsigned int val[6]; };

struct Q_6DE0 {
    int pad0[2];
    volatile unsigned int wr;
    volatile unsigned int rd;
    volatile unsigned int pos[6];
    volatile short ridx[6];
    volatile short cnt[6];
    volatile short size;
    short pad42;
    volatile short widx;
    short pad46;
    volatile int a;
    volatile int b;
    int pad50;
    int flag;
    char pad58[10];
    unsigned char n;
    char pad63[0x19];
    struct E_6DE0 e[1];
};

struct Ev_6DE0 { short type; short id; int val; };

struct G_6DE0 { int count; struct Ev_6DE0 ev[0x60]; struct Q_6DE0 *q[1]; };

extern struct G_6DE0 sndpps_6DE0 __asm__("sndpps");
unsigned int SNDPKTPLAYI_get(int id, int channel, int *len, int *flag);
void SNDPKTPLAYI_freeframes(int id, int channel, int frames);
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_initunpack16);
#ifdef SKIP_ASM
extern void SFILTER_unpackfinit_9268(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackfinit");
extern void SFILTER_unpacklfinit_9268(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpacklfinit");
extern void SFILTER_unpackpfinit_9268(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackpfinit");

/**
 * Registers the 16-bit PCM decoders as mixer filter factories for sample format 8 (row 0 of sndmix's
 * filterunpackinit / filterunpacksize tables).
 *
 * One-shot: SFILTER_unpackfinit (44-byte node); looped: SFILTER_unpacklfinit (48); packet-fed: SFILTER_unpackpfinit
 * (52). Called by MIX_create.
 */
void MIXI_initunpack16(void) {
    sndmix.filterunpackinit[0][0] = SFILTER_unpackfinit_9268;
    sndmix.filterunpacksize[0][0] = 44;
    sndmix.filterunpackinit[0][1] = SFILTER_unpacklfinit_9268;
    sndmix.filterunpacksize[0][1] = 0x30;
    sndmix.filterunpackinit[0][2] = SFILTER_unpackpfinit_9268;
    sndmix.filterunpacksize[0][2] = 52;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_initunpackxa);
#ifdef SKIP_ASM
extern void SFILTER_unpackxafinit_92B0(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackxafinit");
extern void SFILTER_unpackxalfinit_92B0(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackxalfinit");
extern void SFILTER_unpackxapfinit_92B0(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackxapfinit");

/**
 * Registers the EA-XA ADPCM decoders as mixer filter factories for sample format 10 (row 1 of sndmix's
 * filterunpackinit / filterunpacksize tables).
 *
 * One-shot: SFILTER_unpackxafinit (44-byte node); looped: SFILTER_unpackxalfinit (84); packet-fed:
 * SFILTER_unpackxapfinit (60). Called by MIX_create.
 */
void MIXI_initunpackxa(void) {
    sndmix.filterunpackinit[1][0] = SFILTER_unpackxafinit_92B0;
    sndmix.filterunpacksize[1][0] = 44;
    sndmix.filterunpacksize[1][1] = 84;
    sndmix.filterunpackinit[1][1] = SFILTER_unpackxalfinit_92B0;
    sndmix.filterunpackinit[1][2] = SFILTER_unpackxapfinit_92B0;
    sndmix.filterunpacksize[1][2] = 0x3C;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_initunpackmt);
#ifdef SKIP_ASM
extern void SFILTER_unpackmtfinit_9420(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackmtfinit");
extern void SFILTER_unpackmtlfinit_9618(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackmtlfinit");
extern void SFILTER_unpackmtpfinit_9960(SNDMIXVOICE *, UNPACKINITPARAMS *) __asm__("SFILTER_unpackmtpfinit");

/**
 * Registers the MicroTalk decoders as mixer filter factories for sample formats 4 and 22 (rows 2 and 3 of sndmix's
 * filterunpackinit / filterunpacksize tables, both the same).
 *
 * One-shot: SFILTER_unpackmtfinit (44-byte node); looped: SFILTER_unpackmtlfinit (48); packet-fed:
 * SFILTER_unpackmtpfinit (60). Called by MIX_create.
 */
void MIXI_initunpackmt(void) {
    sndmix.filterunpackinit[2][0] = SFILTER_unpackmtfinit_9420;
    sndmix.filterunpacksize[2][0] = 44;
    sndmix.filterunpackinit[2][2] = SFILTER_unpackmtpfinit_9960;
    sndmix.filterunpacksize[2][2] = 0x3C;
    sndmix.filterunpackinit[2][1] = SFILTER_unpackmtlfinit_9618;
    sndmix.filterunpacksize[2][1] = 0x30;
    sndmix.filterunpackinit[3][0] = SFILTER_unpackmtfinit_9420;
    sndmix.filterunpacksize[3][0] = 44;
    sndmix.filterunpackinit[3][2] = SFILTER_unpackmtpfinit_9960;
    sndmix.filterunpacksize[3][2] = 0x3C;
    sndmix.filterunpackinit[3][1] = SFILTER_unpackmtlfinit_9618;
    sndmix.filterunpacksize[3][1] = 0x30;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframemtf);
#ifdef SKIP_ASM
/**
 * Returns a one-shot MicroTalk decoder's position: the frames decoded so far (+0x20).
 *
 * SFILTER_unpackmtfinit installs it as the voice's get-frame function (read by MIX_getframe).
 *
 * @param node  the decoder node
 * @return the frame
 */
int SFILTER_unpackgetframemtf(UNPACKMTFSTATE* node) {
    return ((UNPACKMTFSTATE *)node)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtf);
#ifdef SKIP_ASM
extern void memset_9360(int *, int, int) __asm__("memset");

/**
 * Decodes frames of a one-shot MicroTalk sample into a float buffer (a filter node's process function).
 *
 * Once all frames (+0x1C) are decoded it returns -1, ending the voice. Otherwise it decodes up to @p count frames with
 * the decoder (+0x28; CMTBLKDecf_Decode), advances the position (+0x20) and zero-fills what the sample could not supply.
 *
 * @param node  the decoder node
 * @param count  the frames wanted
 * @param srcBuffer  unused (the source; decoders read their own data)
 * @param buffer  the float destination
 * @return 1, or -1 when the sample has ended
 */
int SFILTER_unpackmtf(UNPACKMTFSTATE* node, int count, int srcBuffer, int *buffer) {
    int *cursor;
    int temp_2;

    cursor = buffer;
    if ((unsigned int) (node->curframe) >= (unsigned int) (node->totalframes)) {
        return -1;
    }
    temp_2 = CMTBLKDecf_Decode(node->pDecoder, &cursor, count);
    node->curframe = (unsigned int) (node->curframe + temp_2);
    cursor = cursor + temp_2;
    if (temp_2 < count) {
        memset_9360(cursor, 0, (count -= temp_2) * 4);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtfrestore);
#ifdef SKIP_ASM
extern void CMTBLKDecf_operator_delete(struct CMTBLKDecf *);

/**
 * Release function of a one-shot MicroTalk node: destroys its decoder (+0x28) with CMTBLKDecf_operator_delete.
 *
 * @param node  the decoder node
 */
void SFILTER_unpackmtfrestore(UNPACKMTFSTATE* node) {
    struct CMTBLKDecf *decoder;

    decoder = ((UNPACKMTFSTATE *)node)->pDecoder;
    if (decoder != 0) {
        CMTBLKDecf_operator_delete(decoder);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtfinit);
#ifdef SKIP_ASM
extern void SFILTER_unpackmtfrestore_9420(void *) __asm__("SFILTER_unpackmtfrestore");
extern int CMTBLKDecf_CMTBLKDecf_9420(int) __asm__("CMTBLKDecf_CMTBLKDecf");
extern struct MTFSTATE CMTBLKDecf_GetState_9420(int) __asm__("CMTBLKDecf_GetState");
extern void CMTBLKDecf_SetState_9420(int, struct MTFSTATE *, int) __asm__("CMTBLKDecf_SetState");
extern void CMTBLKDecf_SetCodecVersion_9420(int, int) __asm__("CMTBLKDecf_SetCodecVersion");
extern int CMTBLKDecf_Feed_9420(int, int, int, int) __asm__("CMTBLKDecf_Feed");

/**
 * Sets up a one-shot MicroTalk decoder node (a filter factory).
 *
 * Installs the process (SFILTER_unpackmtf) and release (SFILTER_unpackmtfrestore) functions, stores the frame count (init +0x0C) and
 * codec version (init +0x24), registers SFILTER_unpackgetframemtf as get-frame (init +0x28), creates a 3432-byte decoder
 * (CMTBLKDecf_operator_new, CMTBLKDecf_CMTBLKDecf), resets its state (CMTBLKDecf_GetState / CMTBLKDecf_SetState), selects codec 0 for versions below
 * 3, else 1 (CMTBLKDecf_SetCodecVersion), and feeds it the whole sample (init +0x00; CMTBLKDecf_Feed).
 *
 * @param cfg  the init block from MIX_playinit
 */
void SFILTER_unpackmtfinit(struct UNPACKMTFSTATE *self, struct UNPACKINITPARAMS *cfg) {
    struct MTFSTATE newState;
    struct MTFSTATE curState;
    (*(void**)&self->sfn) = SFILTER_unpackmtf;
    self->totalframes = cfg->totalframes;
    self->curframe = 0;
    self->platformver = cfg->platformver;
    cfg->unpackgetframe = SFILTER_unpackgetframemtf;
    (self->sfn.restorefn) = SFILTER_unpackmtfrestore_9420;
    (*(int*)&self->pDecoder) = CMTBLKDecf_CMTBLKDecf_9420(CMTBLKDecf_operator_new(3432));
    curState = CMTBLKDecf_GetState_9420(((int)self->pDecoder));
    newState = curState;
    newState.doWholeInit = 1;
    CMTBLKDecf_SetState_9420(((int)self->pDecoder), &newState, 0);
    if (self->platformver < 3) {
        CMTBLKDecf_SetCodecVersion_9420(((int)self->pDecoder), 0);
    } else {
        CMTBLKDecf_SetCodecVersion_9420(((int)self->pDecoder), 1);
    }
    CMTBLKDecf_Feed_9420(((int)self->pDecoder), ((int)cfg->psample), ((int)self->totalframes) * 4, ((int)self->totalframes));
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframemtlf);
#ifdef SKIP_ASM
/**
 * Returns a looped MicroTalk decoder's position (+0x20). SFILTER_unpackmtlfinit installs it as the voice's get-frame function.
 *
 * @param node  the decoder node
 * @return the frame
 */
int SFILTER_unpackgetframemtlf(UNPACKMTLFSTATE* node) {
    return ((UNPACKMTLFSTATE *)node)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtlf);
#ifdef SKIP_ASM
extern void CMTBLKDecf_SetState_9520(struct CMTBLKDecf *, MTFSTATE *, int) __asm__("CMTBLKDecf_SetState");

/**
 * Decodes frames of a looped MicroTalk sample into a float buffer (a filter node's process function).
 *
 * Decodes with the decoder (+0x1C; CMTBLKDecf_Decode). When the decoder runs dry it loops: the position (+0x20) goes back
 * to the sustain start (+0x24), the decoder state is reset and it is fed the loop data (+0x2C) from sustain start to
 * sustain end (+0x28). Never ends on its own.
 *
 * @param node  the decoder node
 * @param count  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param buffer  the float destination
 * @return 1
 */
int SFILTER_unpackmtlf(UNPACKMTLFSTATE* node, int count, int srcBuffer, float *buffer) {
    MTFSTATE state;
    float *cursor;
    int n, loopLength;

    cursor = buffer;
    if (count > 0) {
        do {
            n = CMTBLKDecf_Decode(node->pDecoder, &cursor, count);
            count -= n;
            cursor += n;
            node->curframe = node->curframe + n;
            if (n < count) {
                node->curframe = node->loopstart;
                state.bufframes = 0;
                state.shiftreg = 0;
                state.doWholeInit = 1;
                CMTBLKDecf_SetState_9520(node->pDecoder, &state, 0);
                loopLength = (node->loopend - node->loopstart) + 1;
                CMTBLKDecf_Feed(node->pDecoder, node->ploop, loopLength * 4, loopLength);
            }
        } while (count > 0);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtlfrestore);
#ifdef SKIP_ASM
/**
 * Release function of a looped MicroTalk node: destroys its decoder (+0x1C) with CMTBLKDecf_operator_delete.
 *
 * @param node  the decoder node
 */
void SFILTER_unpackmtlfrestore(UNPACKMTLFSTATE* node) {
    struct CMTBLKDecf *decoder;

    decoder = ((UNPACKMTLFSTATE *)node)->pDecoder;
    if (decoder != 0) {
        CMTBLKDecf_operator_delete(decoder);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtlfinit);
#ifdef SKIP_ASM
extern void SFILTER_unpackmtlfrestore_9618(void *) __asm__("SFILTER_unpackmtlfrestore");
extern int CMTBLKDecf_CMTBLKDecf_9618(int) __asm__("CMTBLKDecf_CMTBLKDecf");
extern struct MTFSTATE CMTBLKDecf_GetState_9618(int) __asm__("CMTBLKDecf_GetState");
extern void CMTBLKDecf_SetState_9618(int, struct MTFSTATE *, int) __asm__("CMTBLKDecf_SetState");
extern int CMTBLKDecf_Feed_9618(int, int, int, int) __asm__("CMTBLKDecf_Feed");

/**
 * Sets up a looped MicroTalk decoder node (a filter factory).
 *
 * Installs the process (SFILTER_unpackmtlf) and release (SFILTER_unpackmtlfrestore) functions, keeps the loop data (init +0x04), sustain
 * start (+0x10) and end (+0x14), creates a 3432-byte decoder (CMTBLKDecf_operator_new, CMTBLKDecf_CMTBLKDecf), resets its state and feeds
 * it the sample (init +0x00) up to the sustain start; registers SFILTER_unpackgetframemtlf as get-frame (init +0x28).
 *
 * @param cfg  the init block from MIX_playinit
 */
void SFILTER_unpackmtlfinit(struct UNPACKMTLFSTATE *self, struct UNPACKINITPARAMS *cfg) {
    struct MTFSTATE newState;
    struct MTFSTATE curState;
    (*(void**)&self->sfn) = SFILTER_unpackmtlf;
    (self->sfn.restorefn) = SFILTER_unpackmtlfrestore_9618;
    (*(int*)&self->ploop) = ((int)cfg->ploopstart);
    self->curframe = 0;
    self->loopstart = cfg->sustainstart;
    self->loopend = cfg->sustainend;
    (*(int*)&self->pDecoder) = CMTBLKDecf_CMTBLKDecf_9618(CMTBLKDecf_operator_new(3432));
    curState = CMTBLKDecf_GetState_9618(((int)self->pDecoder));
    newState = curState;
    newState.doWholeInit = 1;
    CMTBLKDecf_SetState_9618(((int)self->pDecoder), &newState, 0);
    CMTBLKDecf_Feed_9618(((int)self->pDecoder), ((int)cfg->psample), self->loopstart * 4, self->loopstart);
    cfg->unpackgetframe = SFILTER_unpackgetframemtlf;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtpf);
#ifdef SKIP_ASM
extern int f_DE68_96F0(int, int *, int) __asm__("CMTBLKDecf_Decode");
extern MTFSTATE f_E078_96F0(int) __asm__("CMTBLKDecf_GetState");
extern void f_E0B8_96F0(int, MTFSTATE *, int) __asm__("CMTBLKDecf_SetState");
extern void f_E0D8_96F0(int, int) __asm__("CMTBLKDecf_SetCodecVersion");
extern void f_DDE8_96F0(int, int, int, int) __asm__("CMTBLKDecf_Feed");
extern void f_6210_96F0(int, int, int) __asm__("memset");

/**
 * Decodes MicroTalk audio fed from a packet player into a float buffer (a filter node's process function).
 *
 * First reports the frames played since the last call (+0x28) to the player (SNDPKTPLAYI_freeframes; instance +0x24, channel
 * +0x38). Then decodes (+0x34; CMTBLKDecf_Decode); when the decoder runs dry it takes the channel's next packet
 * (SNDPKTPLAYI_get): the decoder state is reset (kept across packets marked as continued), the codec picked from the
 * version (+0x30) and the packet fed in. Without a packet the rest is zero-filled once anything played, and decoding
 * stops.
 *
 * @param n  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param buf  the float destination
 * @return the frames decoded
 */
int SFILTER_unpackmtpf(UNPACKMTPFSTATE* self, int n, int srcBuffer, int buf) {
    MTFSTATE newState;
    MTFSTATE curState;
    int last;
    int total;
    int got;

    total = 0;
    if ((int)self->prevframesunpacked != 0) {
        SNDPKTPLAYI_freeframes(self->packetinstancehandle, self->samplechan, (int)self->prevframesunpacked);
        self->prevframesunpacked = 0;
    }
    while (n > 0) {
        got = f_DE68_96F0((int)self->pDecoder, &buf, n);
        self->curframe += got;
        total += got;
        buf += got * 4;
        *(int*)&self->prevframesunpacked += got;
        if (got < n) {
            n -= got;
            self->psample = (unsigned char*)SNDPKTPLAYI_get(self->packetinstancehandle, self->samplechan,
                                                            (char*)&self->totalframes, &last);
            if (self->psample != 0) {
                self->curframe = 0;
                if (self->platformver < 3) {
                    if (last == 0) {
                        curState = f_E078_96F0((int)self->pDecoder);
                        newState = curState;
                        newState.doWholeInit = 1;
                        f_E0B8_96F0((int)self->pDecoder, &newState, 0);
                    } else {
                        curState = f_E078_96F0((int)self->pDecoder);
                        newState = curState;
                        newState.doWholeInit = 0;
                        f_E0B8_96F0((int)self->pDecoder, &newState, 0);
                    }
                    f_E0D8_96F0((int)self->pDecoder, 0);
                } else {
                    if (last == 0) {
                        curState = f_E078_96F0((int)self->pDecoder);
                        newState = curState;
                        newState.bufframes = 0;
                        newState.doWholeInit = 1;
                    } else {
                        curState = f_E078_96F0((int)self->pDecoder);
                        newState = curState;
                        newState.doWholeInit = 0;
                    }
                    f_E0B8_96F0((int)self->pDecoder, &newState, 0);
                    f_E0D8_96F0((int)self->pDecoder, 1);
                }
                f_DDE8_96F0((int)self->pDecoder, (int)self->psample + 1, self->totalframes * 4, self->totalframes);
            } else {
                if (n > 0 && (int)self->prevframesunpacked != 0) {
                    f_6210_96F0(buf, 0, n * 4);
                }
                self->totalframes = 0;
                n = 0;
            }
        } else {
            n -= got;
        }
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtpfrestore);
#ifdef SKIP_ASM
/**
 * Release function of a packet-fed MicroTalk node: destroys its decoder (+0x34) with CMTBLKDecf_operator_delete.
 *
 * @param node  the decoder node
 */
void SFILTER_unpackmtpfrestore(UNPACKMTPFSTATE* node) {
    struct CMTBLKDecf *decoder;

    decoder = ((UNPACKMTPFSTATE *)node)->pDecoder;
    if (decoder != 0) {
        CMTBLKDecf_operator_delete(decoder);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtpfinit);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int SFILTER_unpackmtpf_9960(void* pstate, int frames, void* psrc, void* pdst, int req)
    __asm__("SFILTER_unpackmtpf");
extern void SFILTER_unpackmtpfrestore_9960(void* pstate) __asm__("SFILTER_unpackmtpfrestore");
extern void* CMTBLKDecf_operator_new_9960(int size) __asm__("CMTBLKDecf_operator_new");

/**
 * Sets up a packet-fed MicroTalk decoder node (a filter factory).
 *
 * Installs the process (SFILTER_unpackmtpf) and release (SFILTER_unpackmtpfrestore) functions, finds the voice's packet player instance
 * (SNDPKTPLAYI_voicetopackethandle of SNDDRV_getmastervoice of the voice, init +0x1C) and channel (SNDDRV_getsamplechan), keeps the codec version (init
 * +0x24) and frame count (init +0x0C) and creates a 3432-byte decoder (CMTBLKDecf_operator_new, CMTBLKDecf_CMTBLKDecf).
 *
 * @param node  the node
 * @param source  the init block from MIX_playinit
 */
void SFILTER_unpackmtpfinit(UNPACKMTPFSTATE* node, UNPACKINITPARAMS* source) {
    node->sfn.filterfn = SFILTER_unpackmtpf_9960;
    node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(source->voice));
    (node->samplechan) = SNDDRV_getsamplechan(source->voice);
    node->psample = 0;
    (node->curframe) = 0;
    node->platformver = source->platformver;
    node->totalframes = source->totalframes;
    node->sfn.restorefn = SFILTER_unpackmtpfrestore_9960;
    node->pDecoder = CMTBLKDecf_CMTBLKDecf(CMTBLKDecf_operator_new_9960(3432));
    node->prevframesunpacked = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackfgetframe);
#ifdef SKIP_ASM
/**
 * Returns a one-shot 16-bit PCM decoder's position (+0x20). SFILTER_unpackfinit installs it as the voice's get-frame
 * function.
 *
 * @param node  the decoder node
 * @return the frame
 */
int SFILTER_unpackfgetframe(UNPACKFSTATE* node) {
    return ((UNPACKFSTATE *)node)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackf);
#ifdef SKIP_ASM
/**
 * Converts frames of a one-shot 16-bit PCM sample to floats (a filter node's process function).
 *
 * Returns -1 once the position (curframe) has reached the frame count (totalframes). Otherwise it advances the position
 * and converts the samples (psample; MIXI_convert16ToFloat, when bits16 is set), zero-filling anything past the end.
 *
 * @param reader  the decoder node
 * @param n  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param buf  the float destination
 * @return 1, or -1 when the sample has ended
 */
int SFILTER_unpackf(struct UNPACKFSTATE *reader, unsigned int n, int srcBuffer, int *buf) {
    unsigned int pos = reader->curframe;
    unsigned int cap = reader->totalframes;
    if (pos >= cap) return -1;
    reader->curframe = pos + n;
    // ORIGINAL-PTR: sample data: psample is a byte pointer read as 16-bit samples when bits16 is set
    if (pos + n < cap) {
        if (reader->bits16) {
            MIXI_convert16ToFloat(n, ((short*)reader->psample) + pos, buf);
        }
    } else {
        unsigned int first = cap - pos;
        if (reader->bits16) {
            MIXI_convert16ToFloat(first, ((short*)reader->psample) + pos, buf);
        }
        memset(buf + first, 0, (n - first) * 4);
    }
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackfinit);
#ifdef SKIP_ASM
void SFILTER_unpackf_9AC8(void) __asm__("SFILTER_unpackf");

/**
 * Sets up a one-shot 16-bit PCM decoder node (a filter factory).
 *
 * Installs the process function SFILTER_unpackf and no release, keeps the sample (init +0x00), frame count (+0x0C) and
 * convert flag (+0x18), starts at frame 0 and registers SFILTER_unpackfgetframe as get-frame (init +0x28).
 *
 * @param node  the node
 * @param source  the init block from MIX_playinit
 */
void SFILTER_unpackfinit(UNPACKFSTATE* node, UNPACKINITPARAMS* source) {
    int dataPtr;
    *(void (**)(void))&node->sfn = SFILTER_unpackf_9AC8;
    dataPtr = (int)source->psample;
    node->curframe = 0;
    node->psample = (char*)dataPtr;
    node->totalframes = source->totalframes;
    node->bits16 = source->bits16;
    source->unpackgetframe = (void*)SFILTER_unpackfgetframe;
    node->sfn.restorefn = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpacklfgetframe);
#ifdef SKIP_ASM
/**
 * Returns a looped 16-bit PCM decoder's position (+0x20). SFILTER_unpacklfinit installs it as the voice's get-frame function.
 *
 * @param node  the decoder node
 * @return the frame
 */
int SFILTER_unpacklfgetframe(UNPACKLFSTATE* node) {
    return ((UNPACKLFSTATE *)node)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpacklf);
#ifdef SKIP_ASM
/**
 * Converts frames of a looped 16-bit PCM sample to floats (a filter node's process function).
 *
 * Converts runs from the position (curframe) up to the sustain end (sustainend), wrapping back to the sustain start
 * (sustainstart) (MIXI_convert16ToFloat, when bits16 is set). Never ends on its own.
 *
 * @param n  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param dst  the float destination
 * @return 1
 */
int SFILTER_unpacklf(struct UNPACKLFSTATE *self, int n, int srcBuffer, int *dst) {
    int runLength;
    while (n > 0) {
        runLength = self->sustainend - self->curframe + 1;
        if (n < runLength)
            runLength = n;
        // ORIGINAL-PTR: sample data: psample is a byte pointer read as 16-bit samples when bits16 is set
        if (self->bits16 != 0)
            MIXI_convert16ToFloat(runLength, ((short*)self->psample) + self->curframe, dst);
        dst += runLength;
        self->curframe = self->curframe + runLength;
        n -= runLength;
        if (self->sustainend < self->curframe)
            self->curframe = self->sustainstart;
    }
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpacklfinit);
#ifdef SKIP_ASM
/**
 * Sets up a looped 16-bit PCM decoder node (a filter factory).
 *
 * Installs the process function SFILTER_unpacklf, keeps the sample (init +0x00), sustain start (+0x10) and end (+0x14) and
 * convert flag (+0x18), starts at frame 0 and registers SFILTER_unpacklfgetframe as get-frame (init +0x28).
 *
 * @param node  the node
 * @param source  the init block from MIX_playinit
 */
void SFILTER_unpacklfinit(int *node, int *source) {
    node[0] = (int)SFILTER_unpacklf;
    node[7] = source[0];
    node[8] = 0;
    node[9] = source[4];
    node[10] = source[5];
    node[11] = source[6];
    source[10] = (int)SFILTER_unpacklfgetframe;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackpf);
#ifdef SKIP_ASM
extern void MIXI_convert16ToFloat_9C08(int, int, int *) __asm__("MIXI_convert16ToFloat");
extern void memset_9C08(int *, int, int) __asm__("memset");

/**
 * Converts 16-bit PCM audio fed from a packet player to floats (a filter node's process function).
 *
 * First reports the frames played since the last call (+0x2C) to the player (SNDPKTPLAYI_freeframes; instance +0x28, channel
 * +0x31). Then converts the current packet (+0x1C, position +0x24 of +0x20 frames; MIXI_convert16ToFloat when +0x30 is set),
 * fetching the channel's next packet (SNDPKTPLAYI_get) when it is used up. Without a packet the rest is zero-filled once
 * anything played.
 *
 * @param vvnode  the decoder node (UNPACKPFSTATE)
 * @param n  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param buf  the float destination
 * @return the frames produced since the report (0 when nothing was available)
 */
int SFILTER_unpackpf(char *vvnode, int n, int srcBuffer, int *buf) {
    UNPACKPFSTATE* vnode = (UNPACKPFSTATE*)vvnode;
    UNPACKPFSTATE* node = (UNPACKPFSTATE*)vnode;
    int blockLen, last;
    int runLength;
    if ((int)node->prevframesunpacked != 0) {
        SNDPKTPLAYI_freeframes(node->packetinstancehandle, node->samplechan, (int)node->prevframesunpacked);
        node->prevframesunpacked = 0;
    }
    while (n > 0) {
        if (node->curframe >= node->totalframes) {
            node->psample = (signed char*)SNDPKTPLAYI_get(
                    node->packetinstancehandle, node->samplechan, &blockLen, &last);
            if (node->psample == 0) {
                if ((int)node->prevframesunpacked != 0) {
                    memset_9C08(buf, 0, n * 4);
                }
                return (int)node->prevframesunpacked;
            }
            node->curframe = 0;
            node->totalframes = blockLen;
        }
        runLength = node->totalframes - node->curframe;
        if (n < runLength) runLength = n;
        if (node->bits16 != 0) {
            MIXI_convert16ToFloat_9C08(runLength, (int)node->psample + node->curframe * 2, buf);
        }
        buf += runLength;
        n -= runLength;
        node->curframe += runLength;
        *(int*)&node->prevframesunpacked += runLength;
    }
    return (int)node->prevframesunpacked;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackpfinit);
#ifdef SKIP_ASM
/**
 * Sets up a packet-fed 16-bit PCM decoder node (a filter factory).
 *
 * Installs the process function SFILTER_unpackpf, finds the voice's packet player instance (SNDPKTPLAYI_voicetopackethandle of SNDDRV_getmastervoice
 * of the voice, init +0x1C) and channel (SNDDRV_getsamplechan), keeps the convert flag (init +0x18) and marks the current
 * packet as used up.
 *
 * @param node  the node
 * @param source  the init block from MIX_playinit
 */
void SFILTER_unpackpfinit(UNPACKPFSTATE* node, UNPACKINITPARAMS* source) {
    (*(int**)&node->sfn) = (int*)&SFILTER_unpackpf;
    node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(source->voice));
    (node->samplechan) = SNDDRV_getsamplechan(source->voice);
    node->totalframes = -1;
    node->psample = 0;
    node->curframe = 0;
    node->bits16 = (*(unsigned char*)&source->bits16);
    node->prevframesunpacked = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_convert16ToFloatUnaligned);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Converts 16-bit samples to floats without alignment requirements (the scalar fallback of MIXI_convert16ToFloat).
 *
 * Converts the first n % 4 samples one at a time, then the rest four per pass in a hand-written lh / cvt.s.w loop.
 * MIXI_convert16ToFloat calls it for unaligned buffers and for the remainder after its 16-sample blocks.
 *
 * @param n  the number of samples
 * @param src  the 16-bit samples
 * @param dst  the float destination
 */
void MIXI_convert16ToFloatUnaligned(int n, short *src, float *dst) {
    float *out = dst;
    int remainder = n & 3;
    float *end = out + n;
    short *in = src;
    if (remainder != 0) {
        int count = remainder;
        do {
            *out++ = (float)*in++;
        } while (--count != 0);
    }
    if (n >= 4) {
        // PORT: PS2-only hand-written inner loop (4 int16 -> float per iteration), one inline asm block.
#if EE_INLINE_ASM
        __asm__ volatile(
            ".set noreorder\n\t"
            "move $4, %0\n\t"
            "move $5, %1\n\t"
            "move $6, %2\n"
            "1:\n\t"
            "lh $8, 0x0($4)\n\t"
            "lh $9, 0x2($4)\n\t"
            "lh $10, 0x4($4)\n\t"
            "lh $11, 0x6($4)\n\t"
            "mtc1 $8, $f0\n\t"
            "mtc1 $9, $f1\n\t"
            "mtc1 $10, $f2\n\t"
            "mtc1 $11, $f3\n\t"
            "addi $5, $5, 0x10\n\t"
            "cvt.s.w $f0, $f0\n\t"
            "cvt.s.w $f1, $f1\n\t"
            "cvt.s.w $f2, $f2\n\t"
            "cvt.s.w $f3, $f3\n\t"
            "swc1 $f0, -0x10($5)\n\t"
            "swc1 $f1, -0xC($5)\n\t"
            "swc1 $f2, -0x8($5)\n\t"
            "swc1 $f3, -0x4($5)\n\t"
            "bne $5, $6, 1b\n\t"
            "addi $4, $4, 0x8\n\t"
            ".set reorder\n"
            : : "r"(in), "r"(out), "r"(end)
            : "$4", "$5", "$6", "$8", "$9", "$10", "$11", "$f0", "$f1", "$f2", "$f3", "memory");
#else
        do {
            *out++ = (float)*in++;
        } while (out != end);
#endif /* EE_INLINE_ASM */
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_convert16ToFloat);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Converts 16-bit samples to floats.
 *
 * Uses an MMI / VU0 loop for 16 samples at a time when the source is 8-byte and the destination 16-byte aligned; the
 * remainder, or everything when unaligned, goes through MIXI_convert16ToFloatUnaligned. Called by the PCM decoders (SFILTER_unpackf,
 * SFILTER_unpacklf, SFILTER_unpackpf).
 *
 * @param n  the number of samples
 * @param src  the 16-bit samples
 * @param dst  the float destination
 */
// PORT: hand-written MMI/VU0 loop converting 16 int16 samples to floats per pass (ld + pextlh/psraw sign extension,
// qmtc2.ni/vitof0, sqc2; fixed $4-$6/$8-$11 with hand-interleaved pointer steps and a bgtzl loop: MMI has no gcc 2.95
// pattern); the C around it (alignment checks, the MIXI_convert16ToFloatUnaligned scalar fallback) is the compiler's. A port replaces
// the asm with `for (i = 0; i < n; i++) dst[i] = (float)src[i];`.
void MIXI_convert16ToFloat(int n, short *src, float *dst) {
    int rem;
    if (((int)src & 7) != 0 || ((int)dst & 0xF) != 0) {
        MIXI_convert16ToFloatUnaligned(n, src, dst);
        return;
    }
    rem = n & 0xF;
    if (rem != 0) {
        n &= 0x7FF0;
        MIXI_convert16ToFloatUnaligned(rem, src + n, dst + n);
        if (n <= 0) return;
    }
    /* PORT: the hand-written conversion loop (see above); n > 0 and a multiple of 16 here. */
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set noreorder\n\t"
        "move $4, %0\n\t"
        "move $5, %1\n\t"
        "move $6, %2\n"
        "1:\n\t"
        "ld $8, 0x0($5)\n\t"
        "ld $9, 0x8($5)\n\t"
        "ld $10, 0x10($5)\n\t"
        "ld $11, 0x18($5)\n\t"
        "pextlh $8, $8, $0\n\t"
        "pextlh $9, $9, $0\n\t"
        "pextlh $10, $10, $0\n\t"
        "pextlh $11, $11, $0\n\t"
        "psraw $8, $8, 16\n\t"
        "psraw $9, $9, 16\n\t"
        "psraw $10, $10, 16\n\t"
        "psraw $11, $11, 16\n\t"
        "qmtc2.ni $8, $vf1\n\t"
        "qmtc2.ni $9, $vf2\n\t"
        "qmtc2.ni $10, $vf3\n\t"
        "qmtc2.ni $11, $vf4\n\t"
        "vitof0.xyzw $vf1, $vf1\n\t"
        "vitof0.xyzw $vf2, $vf2\n\t"
        "vitof0.xyzw $vf3, $vf3\n\t"
        "vitof0.xyzw $vf4, $vf4\n\t"
        "sqc2 $vf1, 0x0($6)\n\t"
        "sqc2 $vf2, 0x10($6)\n\t"
        "addiu $4, $4, -0x10\n\t"
        "sqc2 $vf3, 0x20($6)\n\t"
        "addiu $5, $5, 0x20\n\t"
        "sqc2 $vf4, 0x30($6)\n\t"
        "bgtzl $4, 1b\n\t"
        "addiu $6, $6, 0x40\n\t"
        ".set reorder\n"
        : : "r"(n), "r"(src), "r"(dst)
        : "$4", "$5", "$6", "$8", "$9", "$10", "$11", "memory");
#else
    do {
        *dst++ = (float)*src++;
    } while (--n > 0);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxaf);
#ifdef SKIP_ASM
extern int CEAXABLKDecf_Decode_9F58(int, char **, int) __asm__("CEAXABLKDecf_Decode");
extern void memset_9F58(char *, int, int) __asm__("memset");

/**
 * Decodes frames of a one-shot EA-XA ADPCM sample into a float buffer (a filter node's process function).
 *
 * Returns -1 once the position (+0x28) has reached the frame count (+0x24). Otherwise it decodes up to @p count frames
 * (decoder +0x1C; CEAXABLKDecf_Decode), advances the position and zero-fills what the sample could not supply.
 *
 * @param node  the decoder node
 * @param count  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param buffer  the float destination
 * @return the frames written (always @p count), or -1 when the sample has ended
 */
int SFILTER_unpackxaf(UNPACKXAFSTATE* node, int count, int srcBuffer, int buffer) {
    char *cursor;
    char *zeroFrom;
    int n;
    cursor = (char *)buffer;
    if (node->curframe >= node->totalframes) {
        return -1;
    }
    n = CEAXABLKDecf_Decode_9F58((int)node->pDecoder, &cursor, count);
    node->curframe += n;
    cursor += n * 4;
    zeroFrom = cursor;
    if (n < count) {
        count = count - n;
        n += count;
        memset_9F58(zeroFrom, 0, count * 4);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframexaf);
#ifdef SKIP_ASM
/**
 * Returns a one-shot EA-XA decoder's position (+0x28). SFILTER_unpackxafinit installs it as the voice's get-frame function.
 *
 * @param node  the decoder node
 * @return the frame
 */
int SFILTER_unpackgetframexaf(UNPACKXAFSTATE* node) {
    return ((UNPACKXAFSTATE *)node)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxafrestore);
#ifdef SKIP_ASM
extern void CEAXABLKDecf_operator_delete(struct CEAXABLKDecf *);

/**
 * Release function of a one-shot EA-XA node: destroys its decoder (+0x1C) with CEAXABLKDecf_operator_delete.
 *
 * @param node  the decoder node
 */
void SFILTER_unpackxafrestore(UNPACKXAFSTATE* node) {
    struct CEAXABLKDecf *decoder;

    decoder = ((UNPACKXAFSTATE *)node)->pDecoder;
    if (decoder != 0) {
        CEAXABLKDecf_operator_delete(decoder);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxafinit);
#ifdef SKIP_ASM
extern char SFILTER_unpackxaf_A028[] __asm__("SFILTER_unpackxaf");
extern char SFILTER_unpackgetframexaf_A028[] __asm__("SFILTER_unpackgetframexaf");
extern char SFILTER_unpackxafrestore_A028[] __asm__("SFILTER_unpackxafrestore");
extern int CEAXABLKDecf_CEAXABLKDecf_A028(int) __asm__("CEAXABLKDecf_CEAXABLKDecf");
extern void CEAXABLKDecf_Feed_A028(int, int, int, int) __asm__("CEAXABLKDecf_Feed");

/**
 * Sets up a one-shot EA-XA ADPCM decoder node (a filter factory).
 *
 * Installs the process (SFILTER_unpackxaf) and release (SFILTER_unpackxafrestore) functions, keeps the sample (init +0x00) and frame
 * count (+0x0C), creates a 168-byte decoder (CEAXABLKDecf_operator_new, CEAXABLKDecf_CEAXABLKDecf), registers SFILTER_unpackgetframexaf as get-frame (init
 * +0x28) and feeds the decoder the whole sample (CEAXABLKDecf_Feed).
 *
 * @param node  the node
 * @param source  the init block from MIX_playinit
 */
void SFILTER_unpackxafinit(UNPACKXAFSTATE* node, UNPACKINITPARAMS* source) {
    int n;
    *(char**)&node->sfn = SFILTER_unpackxaf_A028;
    node->sfn.restorefn = (void (*)(void*))SFILTER_unpackxafrestore_A028;
    node->psample = (unsigned char*)((int)source->psample);
    node->totalframes = source->totalframes;
    node->curframe = 0;
    node->pDecoder = (struct CEAXABLKDecf*)CEAXABLKDecf_CEAXABLKDecf_A028(CEAXABLKDecf_operator_new(168));
    source->unpackgetframe = (void*)SFILTER_unpackgetframexaf_A028;
    n = node->totalframes;
    CEAXABLKDecf_Feed_A028((int)node->pDecoder, (int)node->psample, n * 4, n);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxalf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { float x, y; } V2_A0B8;
extern int CEAXABLKDecf_Decode_A0B8(int, int **, int) __asm__("CEAXABLKDecf_Decode");
extern int CEAXABLKDecf_Feed_A0B8(int, int, int, int) __asm__("CEAXABLKDecf_Feed");
extern V2_A0B8 CEAXABLKDecf_GetState_A0B8(int) __asm__("CEAXABLKDecf_GetState");
extern void CEAXABLKDecf_SetState_A0B8(int, V2_A0B8 *) __asm__("CEAXABLKDecf_SetState");

/**
 * Decodes frames of a looped EA-XA ADPCM sample into a float buffer (a filter node's process function).
 *
 * Codec versions below 3 (+0x30) work in 28-frame blocks of 15 bytes: the first call feeds the sample (+0x34) up to the
 * block before the sustain start (+0x44); whenever the decoder runs dry the position goes back to that block and the
 * blocks up to the sustain end (+0x48) are fed again. The first time round the decoder history is saved (+0x4C, +0x50);
 * later rounds restore it and decode the frames before the sustain start into a scratch buffer. Version 3 and up simply
 * refeed the loop data (+0x2C) from the sustain start (+0x24) to the end (+0x28).
 *
 * @param node  the decoder node
 * @param n  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param buf  the float destination
 * @return the frames decoded
 */
int SFILTER_unpackxalf(UNPACKXALFSTATE* node, int n, int srcBuffer, int *buf) {
    int used = 0;
    int got;
    int *dst = buf;
    V2_A0B8 history;
    struct { int hdr[2]; int samples[30]; } scratch;
    int *scratchCursor;

    if (node->platformver < 3) {
        int k;
        if (node->feddatabeforess == 0) {
            k = node->sustainstart / 0x1C;
            k = k * 0x1C;
            CEAXABLKDecf_Feed_A0B8((int)node->pDecoder, (int)node->psample, k * 4, k);
            node->feddatabeforess = 1;
        }
        while (n != 0) {
            got = CEAXABLKDecf_Decode_A0B8((int)node->pDecoder, &dst, n);
            dst += got;
            used += got;
            node->curframe += got;
            if (got < n) {
                int rem;
                int cnt;
                n -= got;
                rem = node->sustainstart % 0x1C;
                node->curframe = node->sustainstart - rem;
                cnt = node->sustainend - node->curframe + 1;
                CEAXABLKDecf_Feed_A0B8((int)node->pDecoder, (int)node->psample + (node->curframe / 0x1C) * 15, cnt * 4, cnt);
                if (node->startblockmet == 0) {
                    history = CEAXABLKDecf_GetState_A0B8((int)node->pDecoder);
                    node->sustainstarts1 = history.x;
                    node->sustainstarts2 = history.y;
                    got = CEAXABLKDecf_Decode_A0B8((int)node->pDecoder, &dst, n);
                    dst += got;
                    node->curframe += got;
                    node->startblockmet = 1;
                    used += got;
                    n -= got;
                } else {
                    history.x = node->sustainstarts1;
                    history.y = node->sustainstarts2;
                    CEAXABLKDecf_SetState_A0B8((int)node->pDecoder, &history);
                    scratchCursor = scratch.samples;
                    got = CEAXABLKDecf_Decode_A0B8((int)node->pDecoder, &scratchCursor, rem);
                    node->curframe += got;
                }
            } else {
                n -= got;
            }
        }
        return used;
    }
    while (n > 0) {
        got = CEAXABLKDecf_Decode_A0B8((int)node->pDecoder, &dst, n);
        dst += got;
        n -= got;
        node->curframe += got;
        used += got;
        if (got < n) {
            int cnt = node->loopend - node->loopstart + 1;
            node->curframe = node->loopstart;
            CEAXABLKDecf_Feed_A0B8((int)node->pDecoder, (int)node->ploop, cnt * 4, cnt);
        }
    }
    return used;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframexalf);
#ifdef SKIP_ASM
/**
 * Returns a looped EA-XA decoder's position (+0x20). SFILTER_unpackxalfinit installs it as the voice's get-frame function.
 *
 * @param node  the decoder node
 * @return the frame
 */
int SFILTER_unpackgetframexalf(UNPACKXALFSTATE* node) {
    return ((UNPACKXALFSTATE *)node)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxalfrestore);
#ifdef SKIP_ASM
/**
 * Release function of a looped EA-XA node: destroys its decoder (+0x1C) with CEAXABLKDecf_operator_delete.
 *
 * @param node  the decoder node
 */
void SFILTER_unpackxalfrestore(UNPACKXALFSTATE* node) {
    struct CEAXABLKDecf *decoder;

    decoder = ((UNPACKXALFSTATE *)node)->pDecoder;
    if (decoder != 0) {
        CEAXABLKDecf_operator_delete(decoder);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxalfinit);
#ifdef SKIP_ASM
extern char SFILTER_unpackxalf_A388[] __asm__("SFILTER_unpackxalf");
extern char SFILTER_unpackgetframexalf_A388[] __asm__("SFILTER_unpackgetframexalf");
extern char SFILTER_unpackxalfrestore_A388[] __asm__("SFILTER_unpackxalfrestore");
extern int CEAXABLKDecf_CEAXABLKDecf_A388(int) __asm__("CEAXABLKDecf_CEAXABLKDecf");
extern void CEAXABLKDecf_Feed_A388(int, int, int, int) __asm__("CEAXABLKDecf_Feed");

/**
 * Sets up a looped EA-XA ADPCM decoder node (a filter factory).
 *
 * Installs the process (SFILTER_unpackxalf) and release (SFILTER_unpackxalfrestore) functions, keeps the loop data (init +0x04), codec
 * version (+0x24), sustain start (+0x10) and end (+0x14), creates a 168-byte decoder (CEAXABLKDecf_operator_new, CEAXABLKDecf_CEAXABLKDecf) and
 * registers SFILTER_unpackgetframexalf as get-frame (init +0x28). Versions below 3 keep the sample and frame count for block-aligned
 * looping; later versions feed the sample up to the sustain start right away (CEAXABLKDecf_Feed).
 *
 * @param source  the init block from MIX_playinit
 */
void SFILTER_unpackxalfinit(int *self, int *source) {
    int n;

    self[0] = (int)SFILTER_unpackxalf_A388;
    self[1] = (int)SFILTER_unpackxalfrestore_A388;
    self[11] = source[1];
    self[8] = 0;
    self[12] = source[9];
    self[9] = source[4];
    self[10] = source[5];
    self[7] = CEAXABLKDecf_CEAXABLKDecf_A388(CEAXABLKDecf_operator_new(168));
    source[10] = (int)SFILTER_unpackgetframexalf_A388;
    if (self[12] < 3) {
        self[13] = source[0];
        self[14] = source[3];
        self[15] = 0;
        self[16] = 0;
        self[17] = source[4];
        self[18] = source[5];
    } else {
        n = self[9];
        CEAXABLKDecf_Feed_A388(self[7], source[0], n * 4, n);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxapf);
#ifdef SKIP_ASM
extern int CEAXABLKDecf_Decode_A460(void *, int **, int) __asm__("CEAXABLKDecf_Decode");
extern short *SNDPKTPLAYI_get_A460(int, int, int *, int *) __asm__("SNDPKTPLAYI_get");
extern void memset_A460(void *, int, int) __asm__("memset");

/**
 * Decodes EA-XA audio fed from a packet player into a float buffer (a filter node's process function).
 *
 * First reports the frames played since the last call (+0x34) to the player (SNDPKTPLAYI_freeframes; instance +0x30, channel
 * +0x38). Then decodes (+0x1C; CEAXABLKDecf_Decode); when the decoder runs dry it takes the channel's next packet
 * (SNDPKTPLAYI_get). For codec versions up to 2 (+0x2C) each packet starts with the two 16-bit history samples, loaded
 * with CEAXABLKDecf_SetState and skipped. Without a packet the rest is zero-filled once anything played, and decoding stops.
 *
 * @param n  the frames wanted
 * @param srcBuffer  unused (the source)
 * @param buf  the float destination
 * @return the frames decoded
 */
int SFILTER_unpackxapf(struct UNPACKXAPFSTATE *self, int n, int srcBuffer, int *buf) {
    int flag = 0;
    int done = 0;
    if (((int)self->prevframesunpacked)) {
        SNDPKTPLAYI_freeframes(self->packetinstancehandle, self->samplechan, ((int)self->prevframesunpacked));
        self->prevframesunpacked = 0;
    }
    while (n > 0) {
        int k = CEAXABLKDecf_Decode_A460(((void*)self->pDecoder), &buf, n);
        self->curframe += k;
        buf += k;
        done += k;
        (*(int*)&self->prevframesunpacked) += k;
        if (k < n) {
            int continued;
            short *packetSamples;
            n -= k;
            packetSamples = SNDPKTPLAYI_get_A460(self->packetinstancehandle, self->samplechan, &self->totalframes, &continued);
            (*(short**)&self->psample) = packetSamples;
            if (packetSamples) {
                if (self->platformver <= 2) flag = 1;
                if (flag) {
                    float history[2];
                    history[0] = packetSamples[0];
                    history[1] = packetSamples[1];
                    CEAXABLKDecf_SetState(((void*)self->pDecoder), history);
                    (*(short**)&self->psample) += 2;
                }
                self->curframe = 0;
                CEAXABLKDecf_Feed(
                        ((void*)self->pDecoder), ((short*)self->psample), self->totalframes * 4, self->totalframes);
            } else {
                if (n > 0 && ((int)self->prevframesunpacked)) memset_A460(buf, 0, n * 4);
                n = 0;
            }
        } else {
            n -= k;
        }
    }
    return done;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxapfrestore);
#ifdef SKIP_ASM
/**
 * Release function of a packet-fed EA-XA node: destroys its decoder (+0x1C) with CEAXABLKDecf_operator_delete.
 *
 * @param node  the decoder node
 */
void SFILTER_unpackxapfrestore(UNPACKXAPFSTATE* node) {
    struct CEAXABLKDecf *decoder;

    decoder = ((UNPACKXAPFSTATE *)node)->pDecoder;
    if (decoder != 0) {
        CEAXABLKDecf_operator_delete(decoder);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxapfinit);
#ifdef SKIP_ASM
extern void* CEAXABLKDecf_operator_new_A610(int size) __asm__("CEAXABLKDecf_operator_new");
extern int SFILTER_unpackxapf_A610(void* pstate, int frames, void* psrc, void* pdst, int req)
    __asm__("SFILTER_unpackxapf");
extern void SFILTER_unpackxapfrestore_A610(void* pstate) __asm__("SFILTER_unpackxapfrestore");

/**
 * Sets up a packet-fed EA-XA ADPCM decoder node (a filter factory).
 *
 * Installs the process (SFILTER_unpackxapf) and release (SFILTER_unpackxapfrestore) functions, finds the voice's packet player instance
 * (SNDPKTPLAYI_voicetopackethandle of SNDDRV_getmastervoice of the voice, init +0x1C) and channel (SNDDRV_getsamplechan), keeps the codec version (init
 * +0x24) and frame count (+0x0C) and creates a 168-byte decoder (CEAXABLKDecf_operator_new, CEAXABLKDecf_CEAXABLKDecf).
 *
 * @param node  the node
 * @param source  the init block from MIX_playinit
 */
void SFILTER_unpackxapfinit(UNPACKXAPFSTATE* node, UNPACKINITPARAMS* source) {
    node->sfn.filterfn = SFILTER_unpackxapf_A610;
    node->sfn.restorefn = SFILTER_unpackxapfrestore_A610;
    node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(source->voice));
    (node->samplechan) = SNDDRV_getsamplechan(source->voice);
    node->platformver = (int) (source->platformver);
    node->psample = 0;
    node->totalframes = (int) (source->totalframes);
    node->curframe = 0;
    node->prevframesunpacked = 0;
    node->pDecoder = CEAXABLKDecf_CEAXABLKDecf(CEAXABLKDecf_operator_new_A610(168));
}
#endif
