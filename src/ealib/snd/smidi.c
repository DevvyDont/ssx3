#include "common.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "ealib/smidi.h"

#ifdef SKIP_ASM
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void SNDSYS_add100hzclient(void (*client)(void));
int SND3dpos(int, int, int);
extern void iSNDcalcpitch_8790(int, int) __asm__("iSNDcalcpitch");
int SNDpitchmult(int soundHandle, int pitchMult);
int SNDstop(int soundHandle);
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midigetseqindex);
#ifdef SKIP_ASM
typedef struct { char pad[0x10]; int key; char pad2[0x5C]; } E_8D98;
extern E_8D98 sndms_8D98[] __asm__("sndms");

/**
 * Returns the sequence slot for a sequence handle.
 *
 * The slot is the low 5 bits (below 16) and the slot's handle (+0x10) must equal the argument.
 *
 * @param seqHandle  the sequence handle
 * @return the slot, or -8
 */
int SNDI_midigetseqindex(int seqHandle) {
    int idx;
    int handleValue = seqHandle;
    if (handleValue < 0)
        return -8;
    idx = handleValue & 0x1F;
    if (idx < 0x10)
        return (sndms_8D98[idx].key ^ handleValue) == 0 ? idx : -8;
    return -8;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiupdatefade);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* sndms: the MIDI sequence player (16 songs, then 24 voices, also D_0050A820). These offset-named views of
   smidi.h's SNDMIDISTATE / SNDSEQINSTANCE / SNDMIDIPARTIAL / SNDMIDICHAN stay for SNDI_midiparsenoteon, whose
   body is frozen (a marked fake match); every other function uses the smidi.h types through typed aliases. */
struct sA120Chan {                  /* 4 bytes, one per MIDI channel (sA120Song.f30[]) */
    unsigned int b00 : 10;
    unsigned int b10 : 7;           /* volume */
    unsigned int b17 : 7;
    int b24 : 8;                    /* program */
};
struct sA120Song {                  /* 0x70, sndms.f000[] */
    int f00;
    unsigned int f04;
    unsigned char *f08;             /* read position */
    unsigned char *f0C;             /* loop start */
    int f10;                        /* handle (sequence number | index) */
    int f14;                        /* volume, 16.16 */
    int f18;                        /* volume step */
    int f1C;                        /* volume target */
    unsigned short f20;
    unsigned short f22;
    unsigned short f24;             /* tempo, percent */
    unsigned char f26;
    unsigned char f27;              /* ticks to the next event */
    signed char f28;                /* state */
    char pad29[0x2C - 0x29];
    short f2C;
    short f2E;
    struct sA120Chan f30[16];
};
struct sA120Voice {                 /* 8 bytes, sndms.f700[] (also D_0050A820) */
    int f00;                        /* voice id */
    signed char f04;                /* owning song */
    signed char f05;                /* channel */
    signed char f06;
    signed char f07;
};
struct sA120 {
    struct sA120Song f000[16];
    struct sA120Voice f700[24];
    int f7C0;                       /* sequence counter */
};
extern struct sA120 sndms_8F78 __asm__("sndms");
extern struct sA120Voice D_0050A820[];  /* sndms.f700 */
extern int f_85F0_8DE8(int, int) __asm__("SNDvol");

/**
 * Steps a sequence's volume fade and applies it to its playing notes.
 *
 * Adds the step (fadepertick) to the volume (progvol) and stops at the target (fadetargetvol). Below 0 the sequence is
 * stopped (SNDseqstop) and it returns 1; otherwise every note voice of the sequence gets channel volume * sequence
 * volume / 128 through SNDvol.
 *
 * Sequences live in sndms (smidi.h: 16 SNDSEQINSTANCE records, then the 24 SNDMIDIPARTIAL note voices, also
 * D_0050A820).
 *
 * @param id  the sequence slot
 * @return 1 when the fade stopped the sequence, else 0
 */
int SNDI_midiupdatefade(int id) {
    SNDSEQINSTANCE *seqInst = &sndms.ssi[id];
    SNDMIDIPARTIAL *voiceSlot;
    int i;
    seqInst->progvol = seqInst->progvol + seqInst->fadepertick;
    if (seqInst->fadepertick < 0) {
        if (!(seqInst->fadetargetvol < seqInst->progvol)) {
            seqInst->progvol = seqInst->fadetargetvol;
            seqInst->fadepertick = 0;
        }
    } else {
        if (!(seqInst->progvol < seqInst->fadetargetvol)) {
            seqInst->progvol = seqInst->fadetargetvol;
            seqInst->fadepertick = 0;
        }
    }
    if (seqInst->progvol < 0) {
        SNDseqstop(seqInst->seqhandle);
        return 1;
    }
    i = 23;
    voiceSlot = sndms.smp;
    do {
        if (voiceSlot->seqindex == id && voiceSlot->shandle >= 0) {
            f_85F0_8DE8(voiceSlot->shandle,
                        (unsigned int)(seqInst->smc[voiceSlot->channel].vol * (seqInst->progvol >> 16)) >> 7);
        }
        i--;
        voiceSlot++;
    } while (i >= 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiseqover);
#ifdef SKIP_ASM
extern SNDMIDIPARTIAL D_0050A820_8EE8[] __asm__("D_0050A820");

/**
 * Tells whether all of a sequence's notes have finished.
 *
 * Looks for a note voice of the slot whose handle is still live (SNDVOICEI_get).
 *
 * @param seqIndex  the sequence slot
 * @return 1 when none is playing, else 0
 */
int SNDI_midiseqover(int seqIndex) {
    int i;
    int isOver = 1;
    for (i = 0; i < 0x18; i++) {
        if (D_0050A820_8EE8[i].seqindex == seqIndex && D_0050A820_8EE8[i].shandle >= 0
            && SNDVOICEI_get(D_0050A820_8EE8[i].shandle) >= 0) {
            isOver = 0;
            break;
        }
    }
    return isOver;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiparsenoteon);
#ifdef SKIP_ASM
struct sSongHandle_8F78 { int id; };
extern int sndmidilastpartial;              /* last voice slot handed out */
extern int SNDVOICEI_get_8F78(int) __asm__("SNDVOICEI_get");
extern void SNDplaysetdef_8F78(struct SNDPLAYOPTS *) __asm__("SNDplaysetdef");
extern int SNDBANK_play_8F78(int, int, struct SNDPLAYOPTS *) __asm__("SNDBANK_play");

/**
 * Plays a MIDI note-on: picks a free note voice and plays the channel's patch.
 *
 * Searches the 24 note voices round-robin from sndmidilastpartial for one whose sound has ended; with none it only skips the
 * velocity byte. Otherwise it fills play options from SNDplaysetdef defaults: volume = channel volume * sequence volume
 * / 128, velocity from the stream, azimuth = channel pan + the sequence's base azimuth, pitch multiplier and bend from
 * the sequence and channel, and plays through SNDBANK_play from the drum bank (+0x2E, key as patch, key 0x3C) on
 * channel 9 or the channel's program from the main bank (+0x2C). The voice remembers sequence, channel, key and
 * velocity.
 *
 * Sequences live in sndms (16 records of 0x70 bytes: +0x08 read position, +0x0C loop start, +0x10 handle, +0x14
 * volume 16.16, +0x18 fade step, +0x1C fade target, +0x20 base azimuth, +0x22 pitch multiplier, +0x24 tempo percent,
 * +0x27 ticks to wait, +0x28 state, +0x2C/+0x2E bank handles, +0x30 sixteen channel words); D_0050A820 holds 24 note
 * voices (handle, sequence, channel, key, velocity).
 *
 * @param seqSlot  the sequence slot
 * @param midiChan  the MIDI channel state
 * @param ch  the MIDI channel
 * @param key  the key
 */
void SNDI_midiparsenoteon(struct sSongHandle_8F78 seqSlot, struct sA120Chan *midiChan, int ch, int key) {
    struct SNDPLAYOPTS parm;
    struct sA120Song *seqInst = &sndms_8F78.f000[seqSlot.id];
    struct sA120Voice *voiceSlot = 0;
    int found = 0;
    int i, end;
    int bankHandle, patchNum;
    struct sA120Chan cc;
    unsigned short azimuth;
    unsigned char chanBend;

    end = sndmidilastpartial + 25;
    i = ++sndmidilastpartial;
    for (; i < end; i++) {
        sndmidilastpartial = i % 24;
        voiceSlot = &D_0050A820[sndmidilastpartial];
        if (SNDVOICEI_get_8F78(voiceSlot->f00) < 0) {
            found = 1;
            break;
        }
    }
    if (found) {
        SNDplaysetdef_8F78(&parm);
        cc = *midiChan;
        parm.vol = (unsigned int)(cc.b10 * (seqInst->f14 >> 16)) >> 7;
        parm.velocity = *seqInst->f08;
        azimuth = cc.b00 << 6;
        chanBend = cc.b17; /* FAKEMATCH: early read, see header */
        azimuth += seqInst->f20;
        parm.azimuth = azimuth;
        parm.pitchmult = seqInst->f22;
        parm.bend = chanBend;
        if (ch == 9 && seqInst->f2E >= 0) {
            bankHandle = seqInst->f2E;
            patchNum = key;
            parm.keynum = 0x3C;
        } else {
            patchNum = midiChan->b24;
            bankHandle = seqInst->f2C;
            parm.keynum = key;
        }
        voiceSlot->f00 = SNDBANK_play_8F78(bankHandle, patchNum, &parm);
        voiceSlot->f07 = *seqInst->f08++;
        if (voiceSlot->f00 >= 0) {
            voiceSlot->f04 = seqSlot.id;
            voiceSlot->f05 = ch;
            voiceSlot->f06 = key;
        }
    } else {
        seqInst->f08++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiparsenoteoff);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Plays a MIDI note-off: releases the matching note voice.
 *
 * Skips the velocity byte (advances the sequence read position psongpos) and releases the first note voice of the
 * sequence with that channel and key that is still sounding (SNDrelease), marking it released.
 *
 * @param ch  the sequence slot
 * @param midiChannel  the MIDI channel
 * @param keyNum  the key
 */
void SNDI_midiparsenoteoff(int ch, int midiChannel, int keyNum) {
    SNDMIDIPARTIAL *voiceSlot;
    SNDSEQINSTANCE *seqInst = sndms.ssi;
    int i;

    seqInst[ch].psongpos++;
    voiceSlot = sndms.smp;
    for (i = 0; i < 0x18; i++, voiceSlot++) {
        if (voiceSlot->seqindex == ch && voiceSlot->channel == midiChannel && voiceSlot->key == keyNum
            && voiceSlot->velocity >= 0) {
            SNDrelease(voiceSlot->shandle);
            voiceSlot->velocity = -1;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiparsecontrol);
#ifdef SKIP_ASM
struct Ch_91E0 {
    char pad00[0x8];
    unsigned char *p8;
    unsigned char *pC;
    char pad10[0x16 - 0x10];
    short f16;
    char pad18[0x20 - 0x18];
    unsigned short f20;
    char pad22[0x26 - 0x22];
    unsigned char f26;
    char pad27[0x70 - 0x27];
};
struct V_91E0 {
    int h;
    signed char ch;
    signed char x;
    char pad[2];
};
struct G_91E0 {
    struct Ch_91E0 ch[16];
    struct V_91E0 v[24];
};
struct Bits_91E0 {
    unsigned int a : 10;
    unsigned int b : 7;
};
extern struct G_91E0 sndms_91E0 __asm__("sndms");
extern void SNDvol_view(int, unsigned int) __asm__("SNDvol");
extern int SNDI_pantoazimuth_91E0(int v) __asm__("SNDI_pantoazimuth");

/**
 * Handles a MIDI control change for a sequence channel.
 *
 * Controller 20 marks the loop start (+0x0C) after the value byte; 30 loops back to it, the value byte giving the
 * repeat count (0x7F or more means forever); 7 sets the channel volume and reapplies it to the channel's notes (channel
 * volume * sequence volume / 128 through SNDvol); 10 sets the channel pan (SNDI_pantoazimuth) and repositions the
 * channel's notes with SND3dpos (pan + base azimuth, elevation 0). Other controllers skip their value byte.
 *
 * @param seqIndex  the sequence slot
 * @param bits  the MIDI channel state
 * @param x  the MIDI channel
 * @param cmd  the controller number
 */
void SNDI_midiparsecontrol(int seqIndex, struct Bits_91E0 *bits, int x, int cmd) {
    struct V_91E0 *voiceSlot = (struct V_91E0 *)&sndms_91E0;
    struct Ch_91E0 *seqInst = (struct Ch_91E0 *)((char *)voiceSlot + seqIndex * 0x70);
    unsigned char *readPos;
    int i;

    if (cmd == 20) {
        unsigned char *loopStart = seqInst->p8 + 1;
        seqInst->p8 = loopStart;
        seqInst->pC = loopStart;
        return;
    } else if (cmd == 30) {
        if (seqInst->f26 >= 0x7F) {
            seqInst->f26 = *seqInst->p8;
        }
        if (seqInst->f26 != 0) {
            seqInst->f26--;
            seqInst->p8 = seqInst->pC;
            return;
        }
    } else if (cmd == 7) {
        readPos = seqInst->p8;
        voiceSlot = (struct V_91E0 *)((char *)voiceSlot + 0x700);
        i = 23;
        bits->b = *readPos;
        seqInst->p8 = readPos + 1;
        do {
            if (voiceSlot->ch == seqIndex && voiceSlot->x == x) {
                SNDvol_view(voiceSlot->h, (unsigned int)(bits->b * seqInst->f16) >> 7);
            }
            i--;
            voiceSlot++;
        } while (i >= 0);
        return;
    } else if (cmd == 10) {
        voiceSlot = (struct V_91E0 *)((char *)voiceSlot + 0x700);
        i = 23;
        bits->a = SNDI_pantoazimuth_91E0(*seqInst->p8++) >> 6;
        do {
            if (voiceSlot->ch == seqIndex && voiceSlot->x == x) {
                int azimuthValue = ((*(unsigned int *)bits & 0x3FF) << 6) + seqInst->f20;
                SND3dpos(voiceSlot->h, (unsigned short)azimuthValue, 0);
            }
            i--;
            voiceSlot++;
        } while (i >= 0);
        return;
    }
    seqInst->p8++;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiparsepitchbend);
#ifdef SKIP_ASM

/**
 * Handles a MIDI pitch bend for a sequence channel.
 *
 * Combines the next stream byte (high) with the data byte (low) and stores value / 128 (so only the high byte) as the
 * channel bend, then bends each of the channel's notes with SNDpitchbend.
 *
 * @param seqIndex  the sequence slot
 * @param midiChan  the MIDI channel state
 * @param channel  the MIDI channel
 * @param data  the low data byte
 */
void SNDI_midiparsepitchbend(int seqIndex, SNDMIDICHAN *midiChan, int channel, int data) {
    SNDSEQINSTANCE *seqInst = &sndms.ssi[seqIndex];
    int value, i;
    SNDMIDIPARTIAL *partial = &sndms.smp[0];
    i = 23;
    value = (*seqInst->psongpos++ << 7) + data;
    midiChan->bend = value / 128;
    do {
        i -= 1;
        if (partial->seqindex == seqIndex && partial->channel == channel) {
            SNDpitchbend(partial->shandle, midiChan->bend);
        }
        partial += 1;
    } while (i >= 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiprocesstick);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void f8F78_94B0(int, SNDMIDICHAN *, int, int) __asm__("SNDI_midiparsenoteon");
extern void f91E0_94B0(int, SNDMIDICHAN *, int, int) __asm__("SNDI_midiparsecontrol");

/**
 * Runs one tick of a sequence: waits out the delay, then parses events until the next delay.
 *
 * Events are three bytes (ticks to wait after it, status, first data byte). An end of track (status 0xF0-0xFF, data 47)
 * stops the sequence (SNDseqstop) once all notes are over (SNDI_midiseqover), otherwise it waits on it. Status 0x90
 * goes to SNDI_midiparsenoteon, 0x80 to SNDI_midiparsenoteoff, 0xB0 to SNDI_midiparsecontrol, 0xE0 to SNDI_midiparsepitchbend and 0xC0 sets the channel
 * program; parsing stops at a nonzero delay or when the sequence leaves state 3.
 *
 * @param seqIndex  the sequence slot
 */
void SNDI_midiprocesstick(int seqIndex) {
    SNDSEQINSTANCE *seqInst = &sndms.ssi[seqIndex];
    unsigned char ev, statusByte, dataByte;
    unsigned char *readPos;
    int hi, lo;

    readPos = seqInst->psongpos;
    readPos++;
    seqInst->psongpos = readPos;
    seqInst->nextevent--;
    hi = *readPos & 0xF0;
    seqInst->psongpos = readPos + 1;
    dataByte = readPos[1];
    seqInst->psongpos = readPos - 1;
    if (hi == 0xF0 && dataByte == 47) {
        if (SNDI_midiseqover(seqIndex) != 0) SNDseqstop(seqInst->seqhandle);
        return;
    }
    if (seqInst->nextevent != 0) return;
    for (;;) {
        SNDMIDICHAN *midiChan;
        ev = *seqInst->psongpos++;
        statusByte = *seqInst->psongpos++;
        dataByte = *seqInst->psongpos++;
        hi = statusByte & 0xF0;
        lo = statusByte & 0xF;
        midiChan = &seqInst->smc[lo];
        switch (hi) {
        case 144:
            f8F78_94B0(seqIndex, midiChan, lo, dataByte);
            break;
        case 0x80:
            SNDI_midiparsenoteoff(seqIndex, lo, dataByte);
            break;
        case 176:
            f91E0_94B0(seqIndex, midiChan, lo, dataByte);
            break;
        case 0xE0:
            SNDI_midiparsepitchbend(seqIndex, midiChan, lo, dataByte);
            break;
        case 0xC0:
            midiChan->patch = dataByte;
            break;
        case 0xF0:
            if (dataByte == 47) {
                if (SNDI_midiseqover(seqIndex) != 0) {
                    SNDseqstop(seqInst->seqhandle);
                } else {
                    ev = 1;
                    seqInst->psongpos -= 3;
                    seqInst->nextevent++;
                }
            }
            break;
        }
        if (ev != 0) break;
        if (seqInst->status != 3) break;
    }
    seqInst->nextevent = ev;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiserver);
#ifdef SKIP_ASM

/**
 * Runs the sequencer at 100 Hz: fades and ticks every playing sequence.
 *
 * For each sequence in state 3 whose fade (SNDI_midiupdatefade, only while a step is set) did not stop it, advances its tick
 * counter and runs SNDI_midiprocesstick until the processed ticks catch up with counter * tempo percent (tempo) / 100.
 */
void SNDI_midiserver(void) {
    int i;
    SNDSEQINSTANCE *seqInst;
    signed char st;
    unsigned int lim;
    int tickCount;
    for (i = 0; i < 16; i++) {
        seqInst = &sndms.ssi[i];
        st = seqInst->status;
        if (st == kSNDSEQ_Playing && (seqInst->fadepertick == 0 || SNDI_midiupdatefade(i) == 0)) {
            tickCount = seqInst->servertick;
            lim = (unsigned int)(tickCount * seqInst->tempo) / 100u;
            seqInst->servertick = tickCount + 1;
            if (lim >= seqInst->miditick && seqInst->status == st) {
                do {
                    SNDI_midiprocesstick(i);
                    seqInst->miditick++;
                } while (lim >= seqInst->miditick && seqInst->status == kSNDSEQ_Playing);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDmidiinit);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern SNDMIDIPARTIAL D_0050A820_97D8[] __asm__("D_0050A820");
/**
 * Starts the MIDI sequencer: clears all sequences and note voices and adds its 100 Hz client.
 *
 * In the critical section: frees the 24 note voices and the 16 sequence slots, adds SNDI_midiserver as a 100 Hz client
 * and installs SNDmidirestore as the sequencer shutdown hook (the sound driver state sndgs +0x1E8).
 *
 * @return 0
 */
int SNDmidiinit(void) {
    int i;

    SNDSYS_entercritical();
    for (i = 0; i < 24; i++) {
        D_0050A820_97D8[i].channel = -1;
        D_0050A820_97D8[i].key = 0;
        D_0050A820_97D8[i].velocity = 0;
        D_0050A820_97D8[i].shandle = -1;
    }
    for (i = 0; i < 16; i++) {
        SNDSEQINSTANCE *seqInst = &sndms.ssi[i];
        seqInst->seqhandle = -1;
        seqInst->status = 0;
    }
    SNDSYS_add100hzclient(SNDI_midiserver);
    sndgs.midirestore = (void (*)(void))SNDmidirestore;
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smidi", SNDmidirestore);
#ifdef SKIP_ASM
extern void SNDSYS_remove100hzclient_9880(void (*)(void)) __asm__("SNDSYS_remove100hzclient");

/**
 * Shuts the MIDI sequencer down: stops all sequences and removes its 100 Hz client.
 *
 * In the critical section: SNDmidistopall, then SNDSYS_remove100hzclient(SNDI_midiserver), and clears the shutdown hook D_0050AAD0.
 *
 * @return 0
 */
int SNDmidirestore(void) {
    SNDSYS_entercritical();
    SNDmidistopall();
    SNDSYS_remove100hzclient_9880(SNDI_midiserver);
    sndgs.midirestore = 0;
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDmidistopall);
#ifdef SKIP_ASM

/**
 * Stops all 16 sequences (SNDseqstop on each slot's handle) inside the critical section.
 *
 * @return 0
 */
int SNDmidistopall(void) {
    int i;

    SNDSYS_entercritical();
    for (i = 0; i < 16; i++) {
        SNDseqstop(sndms.ssi[i].seqhandle);
    }
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDseqstop);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Stops a sequence and its notes.
 *
 * Fails with -1 when the slot is free (state 0). Otherwise stops every note voice of the sequence (SNDstop),
 * frees them, clears the slot handle and sets state 2.
 *
 * @param seqHandle  the sequence handle
 * @return 0, -1 when not active, or -8 for an invalid handle
 */
int SNDseqstop(int seqHandle) {
    int ch = SNDI_midigetseqindex(seqHandle);
    SNDSEQINSTANCE *seqInst;
    SNDMIDIPARTIAL *voiceSlot;
    int i;

    if (ch < 0) return ch;
    seqInst = &sndms.ssi[ch];
    if (seqInst->status != 0) {
        voiceSlot = sndms.smp;
        for (i = 0; i < 24; i++, voiceSlot++) {
            if (voiceSlot->seqindex == ch) {
                if (voiceSlot->shandle >= 0) SNDstop(voiceSlot->shandle);
                voiceSlot->channel = -1;
                voiceSlot->key = 0;
                voiceSlot->velocity = 0;
                voiceSlot->shandle = -1;
            }
        }
        seqInst->seqhandle = -1;
        seqInst->status = 2;
        return 0;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDMIDI_play);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* sndms: the MIDI sequence player (smidi.h). */

/**
 * Starts playing a MIDI sequence in a free sequence slot.
 *
 * Skips an "MD" header (8 bytes) or a "MIDx" tag (4 bytes), bumps the handle counter (lasthandle by 0x20) and takes the
 * first free slot: volume from the options' vol, base azimuth, pitch multiplier and tempo (tempomult * 100 >> 12, in
 * percent), the two banks, state 3 (playing) and default channels (volume 0x7F, bend 0x40, no program).
 *
 * Sequences live in sndms (smidi.h: 16 SNDSEQINSTANCE records, then the 24 SNDMIDIPARTIAL note voices, also
 * D_0050A820).
 *
 * @param hdr  the play options
 * @param data  the sequence data
 * @param bankHandle  the bank for normal channels
 * @param drumBankHandle  the bank for channel 9 (drums)
 * @return the sequence handle, or -9 when all slots are busy
 */
int SNDMIDI_play(SNDPLAYOPTS *hdr, unsigned char *data, int bankHandle, int drumBankHandle) {
    int ret = -9;
    SNDSEQINSTANCE *seqInst;
    int i;
    int j;
    if (*(short *)data == kSNDMIDI_TagMD) {
        data += 8;
    } else if (*(int *)data == kSNDMIDI_TagMIDx) {
        data += 4;
    }
    sndms.lasthandle += 0x20;
    if (sndms.lasthandle < 0) sndms.lasthandle = 0;
    for (i = 0; i < 16; i++) {
        seqInst = &sndms.ssi[i];
        if (seqInst->seqhandle < 0) {
            seqInst->miditick = 0;
            seqInst->servertick = 0;
            seqInst->tempo = (hdr->tempomult * 100) >> 12;
            seqInst->seqhandle = sndms.lasthandle | i;
            seqInst->psongpos = data;
            seqInst->bhandle = bankHandle;
            seqInst->drumbhandle = drumBankHandle;
            seqInst->numrepeats = 0xFF;
            seqInst->nextevent = 1;
            seqInst->fadepertick = 0;
            seqInst->prepeatpos = 0;
            seqInst->progvol = hdr->vol << 16;
            seqInst->status = 3;
            seqInst->azimuth = hdr->azimuth;
            seqInst->pitchmult = hdr->pitchmult;
            for (j = 0; j < 16; j++) {
                SNDMIDICHAN *midiChan = &seqInst->smc[j];
                midiChan->azimuth10 = 0;
                midiChan->vol = 0x7F;
                midiChan->bend = 0x40;
                midiChan->patch = -1;
            }
            ret = seqInst->seqhandle;
            break;
        }
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDMIDI_pitchmult);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Sets a playing sequence's pitch multiplier.
 *
 * Stores it (pitchmult; new notes copy it) and passes it to every playing note voice with SNDpitchmult. Fails with -1
 * when the value changes and the sequence is not playing.
 *
 * @param seqHandle  the sequence handle
 * @param pitchMult  the pitch multiplier (0x1000 = 1.0)
 * @return 0, -1, or -8 for an invalid handle
 */
int SNDMIDI_pitchmult(int seqHandle, int pitchMult) {
    int result = -1;
    int ch = SNDI_midigetseqindex(seqHandle);
    SNDSEQINSTANCE *seqInst;
    SNDMIDIPARTIAL *voiceSlot;
    int i;

    if (ch < 0) return ch;
    seqInst = &sndms.ssi[ch];
    if (pitchMult != seqInst->pitchmult) {
        if (seqInst->status != kSNDSEQ_Playing) goto out;
        seqInst->pitchmult = pitchMult;
        voiceSlot = sndms.smp;
        for (i = 23; i >= 0; i--, voiceSlot++) {
            if (voiceSlot->seqindex == ch && voiceSlot->shandle >= 0) SNDpitchmult(voiceSlot->shandle, pitchMult);
        }
    }
    result = 0;
out:
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDMIDI_azimuth);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern void SND3dpos_9C20(int, unsigned short, int) __asm__("SND3dpos");


/**
 * Sets a playing sequence's base azimuth.
 *
 * Stores it (azimuth) and repositions every playing note with SND3dpos at base + the note channel's pan (elevation
 * 0). Fails with -1 when the value changes and the sequence is not playing.
 *
 * @param seqHandle  the sequence handle
 * @param azimuth  the azimuth
 * @return 0, -1, or -8 for an invalid handle
 */
int SNDMIDI_azimuth(int seqHandle, int azimuth) {
    int result = -1;
    int ch = SNDI_midigetseqindex(seqHandle);
    SNDSEQINSTANCE *seqInst;
    SNDMIDIPARTIAL *voiceSlot;
    int i;

    if (ch < 0) return ch;
    seqInst = &sndms.ssi[ch];
    if (azimuth != seqInst->azimuth) {
        if (seqInst->status != kSNDSEQ_Playing) goto out;
        seqInst->azimuth = azimuth;
        voiceSlot = sndms.smp;
        for (i = 23; i >= 0; i--, voiceSlot++) {
            if (voiceSlot->seqindex == ch && voiceSlot->shandle >= 0) {
                azimuth = seqInst->azimuth + (seqInst->smc[voiceSlot->channel].azimuth10 << 6);
                SND3dpos_9C20(voiceSlot->shandle, azimuth, 0);
            }
        }
    }
    result = 0;
out:
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDseqpause);
#ifdef SKIP_ASM
extern signed char SNDseqstatus();

/**
 * Pauses a sequence: stops its notes and sets state 5.
 *
 * Only a playing sequence (state 3) changes. Runs in the critical section.
 *
 * @param seqHandle  the sequence handle
 * @return the new status from SNDseqstatus, or -8 for an invalid handle
 */
int SNDseqpause(int seqHandle) {
    int status, seqIndex, i;

    SNDMIDIPARTIAL *voiceSlot;
    SNDSEQINSTANCE *seqInst;

    SNDSYS_entercritical();
    seqIndex = SNDI_midigetseqindex(seqHandle);
    if (seqIndex < 0) {
        SNDSYS_leavecritical();
        return seqIndex;
    }
    seqInst = &sndms.ssi[seqIndex];
    if (seqInst->status == kSNDSEQ_Playing) {
        voiceSlot = sndms.smp;
        seqInst->status = kSNDSEQ_Paused;
        i = 23;
        do {
            i--;
            if (voiceSlot->seqindex == seqIndex) {
                if (voiceSlot->shandle >= 0) SNDstop(voiceSlot->shandle);
            }
            voiceSlot++;
        } while (i >= 0);
    }
    status = SNDseqstatus(seqHandle);
    SNDSYS_leavecritical();
    return status;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDseqresume);
#ifdef SKIP_ASM
extern int SNDI_midigetseqindex(int);
extern int SNDseqstatus_9DC8(int) __asm__("SNDseqstatus");

/**
 * Resumes a paused sequence (state 5 back to 3).
 *
 * Runs in the critical section. Notes stopped by the pause are not restarted.
 *
 * @param seqHandle  the sequence handle
 * @return the new status from SNDseqstatus, or -8 for an invalid handle
 */
int SNDseqresume(int seqHandle) {
    int seqindex;
    int status;
    SNDSEQINSTANCE *pssi;

    SNDSYS_entercritical();
    seqindex = SNDI_midigetseqindex(seqHandle);
    if (seqindex < 0) {
        SNDSYS_leavecritical();
        return seqindex;
    }
    pssi = &sndms.ssi[seqindex];
    if (pssi->status == kSNDSEQ_Paused) {
        pssi->status = kSNDSEQ_Playing;
    }
    status = SNDseqstatus_9DC8(seqHandle);
    SNDSYS_leavecritical();
    return status;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDseqvol);
#ifdef SKIP_ASM
extern int SNDI_midigetseqindex_9E48(int seqHandle) __asm__("SNDI_midigetseqindex");

/**
 * Sets a playing sequence's volume immediately, cancelling its fade.
 *
 * Finds the sequence with SNDI_midigetseqindex. Clears the fade step and, when the volume changes, stores it
 * (16.16) and updates every note (channel volume * volume / 128 through SNDvol); a change on a sequence that is
 * not playing fails with -1.
 *
 * @param seqHandle  the sequence handle
 * @param vol  the volume (0..127)
 * @return 0, -1, or -8 for an invalid handle
 */
int SNDseqvol(int seqHandle, int vol) {
    int ret = 0;
    int idx = SNDI_midigetseqindex_9E48(seqHandle);
    if (idx < 0) {
        return idx;
    }
    {
        int key = vol << 16;
        SNDSEQINSTANCE *seqInst = &sndms.ssi[idx];
        seqInst->fadepertick = 0;
        if (seqInst->progvol != key) {
            if (seqInst->status == kSNDSEQ_Playing) {
                SNDMIDIPARTIAL *voiceSlot;
                int i;
                seqInst->progvol = key;
                voiceSlot = sndms.smp;
                i = 23;
                do {
                    if (voiceSlot->seqindex == idx) {
                        int voiceHandle = voiceSlot->shandle;
                        if (voiceHandle >= 0) {
                            SNDvol_view(voiceHandle, (unsigned int)(seqInst->smc[voiceSlot->channel].vol * vol) >> 7);
                        }
                    }
                    i -= 1;
                    voiceSlot++;
                } while (i >= 0);
            } else {
                ret = -1;
            }
        }
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDseqautovol);
#ifdef SKIP_ASM

/**
 * Fades a playing sequence's volume to a target over a number of 100 Hz ticks.
 *
 * Sets the target (fadetargetvol) and the per-tick step (fadepertick) from the current volume; SNDI_midiupdatefade
 * applies it. A time of 0 or less counts as 1; a sequence that is not playing is left alone.
 *
 * @param seqHandle  the sequence handle
 * @param fadeTicks  the fade time in ticks
 * @param targetVol  the target volume (0..127)
 * @return 0, or -8 for an invalid handle
 */
int SNDseqautovol(int seqHandle, int fadeTicks, int targetVol) {
    int seqIndex;
    SNDSEQINSTANCE *seqInst;
    int targetFixed;
    seqIndex = SNDI_midigetseqindex(seqHandle);
    if (seqIndex < 0) return seqIndex;
    seqInst = &sndms.ssi[seqIndex];
    if (seqInst->status == kSNDSEQ_Playing) {
        if (fadeTicks <= 0) fadeTicks = 1;
        targetFixed = targetVol << 16;
        seqInst->fadetargetvol = targetFixed;
        seqInst->fadepertick = (targetFixed - seqInst->progvol) / fadeTicks;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDseqstatus);
#ifdef SKIP_ASM
signed char SNDI_midigetseqindex_9FC8(int seqHandle) __asm__("SNDI_midigetseqindex");

/**
 * Returns a sequence's status.
 *
 * Finds the sequence with SNDI_midigetseqindex. The state byte (status): 3 playing, 5 paused, 2 stopped; a
 * playing sequence with a fade step set reports 6.
 *
 * @param seqHandle  the sequence handle
 * @return the status, or -8 for an invalid handle
 */
signed char SNDseqstatus(int seqHandle) {
    signed char var_5;
    SNDSEQINSTANCE *temp_2;

    var_5 = SNDI_midigetseqindex_9FC8(seqHandle);
    if (var_5 >= 0) {
        temp_2 = &sndms.ssi[var_5];
        var_5 = temp_2->status;
        if (var_5 == kSNDSEQ_Playing) {
            var_5 = (temp_2->fadepertick != 0) ? kSNDSEQ_Fading : var_5;
        }
    }
    return var_5;
}
#endif
