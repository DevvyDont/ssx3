#include "common.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "ealib/smidi.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midigetseqindex);
#ifdef SKIP_ASM
// Returns the sequence slot for a sequence handle.
int SNDI_midigetseqindex(int seqHandle) {
    int idx;
    int handleValue = seqHandle;
    if (handleValue < 0)
        return -8;
    idx = handleValue & 0x1F;
    if (idx < 0x10)
        return (sndms.ssi[idx].seqhandle ^ handleValue) == 0 ? idx : -8;
    return -8;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiupdatefade);
#ifdef SKIP_ASM
// Steps a sequence's volume fade and applies it to its playing notes.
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
            SNDvol(voiceSlot->shandle,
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
// Tells whether all of a sequence's notes have finished.
int SNDI_midiseqover(int seqIndex) {
    int i;
    int isOver = 1;
    SNDMIDIPARTIAL *partials = sndms.smp;

    for (i = 0; i < 0x18; i++) {
        if (partials[i].seqindex == seqIndex && partials[i].shandle >= 0
            && SNDVOICEI_get(partials[i].shandle) >= 0) {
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
// Plays a MIDI note-on: picks a free note voice and plays the channel's patch.
void SNDI_midiparsenoteon(int seqIndex, SNDMIDICHAN *midiChan, int ch, int key) {
    SNDPLAYOPTS parm;
    SNDSEQINSTANCE *seqInst = &sndms.ssi[seqIndex];
    SNDMIDIPARTIAL *voiceSlot = 0;
    int found = 0;
    int i, end;
    int bankHandle, patchNum;
    SNDMIDICHAN cc;
    unsigned short azimuth;
    unsigned char chanBend;

    end = sndmidilastpartial + 25;
    i = ++sndmidilastpartial;
    for (; i < end; i++) {
        sndmidilastpartial = i % 24;
        voiceSlot = &sndms.smp[sndmidilastpartial];
        if (SNDVOICEI_get(voiceSlot->shandle) < 0) {
            found = 1;
            break;
        }
    }
    if (found) {
        SNDplaysetdef(&parm);
        cc = *midiChan;
        parm.vol = (unsigned int)(cc.vol * (seqInst->progvol >> 16)) >> 7;
        parm.velocity = *seqInst->psongpos;
        azimuth = cc.azimuth10 << 6;
        chanBend = cc.bend;     // FAKEMATCH: read early
        azimuth += seqInst->azimuth;
        parm.azimuth = azimuth;
        parm.pitchmult = seqInst->pitchmult;
        parm.bend = chanBend;
        if (ch == 9 && seqInst->drumbhandle >= 0) {
            bankHandle = seqInst->drumbhandle;
            patchNum = key;
            parm.keynum = 0x3C;
        } else {
            patchNum = midiChan->patch;
            bankHandle = seqInst->bhandle;
            parm.keynum = key;
        }
        voiceSlot->shandle = SNDBANK_play(bankHandle, patchNum, &parm);
        voiceSlot->velocity = *seqInst->psongpos++;
        if (voiceSlot->shandle >= 0) {
            voiceSlot->seqindex = seqIndex;
            voiceSlot->channel = ch;
            voiceSlot->key = key;
        }
    } else {
        seqInst->psongpos++;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiparsenoteoff);
#ifdef SKIP_ASM
// Plays a MIDI note-off: releases the matching note voice.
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
// Handles a MIDI control change for a sequence channel.
void SNDI_midiparsecontrol(int seqIndex, SNDMIDICHAN *midiChan, int channel, int control) {
    void *cursor = &sndms;              // one variable for the state, then its partials: the match
    SNDSEQINSTANCE *seqInst = &((SNDMIDISTATE *)cursor)->ssi[seqIndex];
    unsigned char *readPos;
    int i;

    if (control == kMIDICONTROL_REPEATSTART) {
        unsigned char *loopStart = seqInst->psongpos + 1;
        seqInst->psongpos = loopStart;
        seqInst->prepeatpos = loopStart;
        return;
    } else if (control == kMIDICONTROL_REPEAT) {
        if (seqInst->numrepeats >= 0x7F) {
            seqInst->numrepeats = *seqInst->psongpos;
        }
        if (seqInst->numrepeats != 0) {
            seqInst->numrepeats--;
            seqInst->psongpos = seqInst->prepeatpos;
            return;
        }
    } else if (control == kMIDICONTROL_VOLUME) {
        readPos = seqInst->psongpos;
        cursor = ((SNDMIDISTATE *)cursor)->smp;
        i = 23;
        midiChan->vol = *readPos;
        seqInst->psongpos = readPos + 1;
        do {
            if (((SNDMIDIPARTIAL *)cursor)->seqindex == seqIndex && ((SNDMIDIPARTIAL *)cursor)->channel == channel) {
                SNDvol(((SNDMIDIPARTIAL *)cursor)->shandle,
                       (unsigned int)(midiChan->vol * (seqInst->progvol >> 16)) >> 7);
            }
            i--;
            cursor = (SNDMIDIPARTIAL *)cursor + 1;
        } while (i >= 0);
        return;
    } else if (control == kMIDICONTROL_PAN) {
        cursor = ((SNDMIDISTATE *)cursor)->smp;
        i = 23;
        midiChan->azimuth10 = SNDI_pantoazimuth(*seqInst->psongpos++) >> 6;
        do {
            if (((SNDMIDIPARTIAL *)cursor)->seqindex == seqIndex && ((SNDMIDIPARTIAL *)cursor)->channel == channel) {
                int azimuth = (midiChan->azimuth10 << 6) + seqInst->azimuth;
                SND3dpos(((SNDMIDIPARTIAL *)cursor)->shandle, (unsigned short)azimuth, 0);
            }
            i--;
            cursor = (SNDMIDIPARTIAL *)cursor + 1;
        } while (i >= 0);
        return;
    }
    seqInst->psongpos++;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiparsepitchbend);
#ifdef SKIP_ASM
// Handles a MIDI pitch bend for a sequence channel.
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
// Runs one tick of a sequence: waits out the delay, then parses events until the next delay.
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
    if (hi == kMIDI_SYSTEM && dataByte == kMIDIMETA_END) {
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
        case kMIDI_NOTEON:
            SNDI_midiparsenoteon(seqIndex, midiChan, lo, dataByte);
            break;
        case kMIDI_NOTEOFF:
            SNDI_midiparsenoteoff(seqIndex, lo, dataByte);
            break;
        case kMIDI_CONTROL:
            SNDI_midiparsecontrol(seqIndex, midiChan, lo, dataByte);
            break;
        case kMIDI_PITCHBEND:
            SNDI_midiparsepitchbend(seqIndex, midiChan, lo, dataByte);
            break;
        case kMIDI_PROGRAM:
            midiChan->patch = dataByte;
            break;
        case kMIDI_SYSTEM:
            if (dataByte == kMIDIMETA_END) {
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
        if (seqInst->status != kSNDSEQ_Playing) break;
    }
    seqInst->nextevent = ev;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smidi", SNDI_midiserver);
#ifdef SKIP_ASM
// Runs the sequencer at 100 Hz: fades and ticks every playing sequence. For each sequence in state 3 whose fade
// (SNDI_midiupdatefade, only while a step is set) did not stop it, advances its tick counter and runs
// SNDI_midiprocesstick until the processed ticks catch up with counter * tempo percent (tempo) / 100.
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
// Starts the MIDI sequencer: clears all sequences and note voices and adds its 100 Hz client.
int SNDmidiinit(void) {
    int i;
    SNDMIDIPARTIAL *partials;

    SNDSYS_entercritical();
    partials = sndms.smp;
    for (i = 0; i < 24; i++) {
        partials[i].channel = -1;
        partials[i].key = 0;
        partials[i].velocity = 0;
        partials[i].shandle = -1;
    }
    for (i = 0; i < 16; i++) {
        SNDSEQINSTANCE *seqInst = &sndms.ssi[i];
        seqInst->seqhandle = -1;
        seqInst->status = 0;
    }
    SNDSYS_add100hzclient(SNDI_midiserver);
    sndgs.midirestore = SNDmidirestore;
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smidi", SNDmidirestore);
#ifdef SKIP_ASM
// Shuts the MIDI sequencer down: stops all sequences and removes its 100 Hz client.
int SNDmidirestore(void) {
    SNDSYS_entercritical();
    SNDmidistopall();
    SNDSYS_remove100hzclient(SNDI_midiserver);
    sndgs.midirestore = 0;
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDmidistopall);
#ifdef SKIP_ASM
// Stops all 16 sequences (SNDseqstop on each slot's handle) inside the critical section.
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
// Stops a sequence and its notes.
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
        seqInst->status = kSNDSEQ_Stopped;
        return 0;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDMIDI_play);
#ifdef SKIP_ASM
// Starts playing a MIDI sequence in a free sequence slot.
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
            seqInst->status = kSNDSEQ_Playing;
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
// Sets a playing sequence's pitch multiplier.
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
// Sets a playing sequence's base azimuth.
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
                SND3dpos(voiceSlot->shandle, (unsigned short)azimuth, 0);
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
// Pauses a sequence: stops its notes and sets state 5.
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
// Resumes a paused sequence (state 5 back to 3).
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
    status = SNDseqstatus(seqHandle);
    SNDSYS_leavecritical();
    return status;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smidi", SNDseqvol);
#ifdef SKIP_ASM
// Sets a playing sequence's volume immediately, cancelling its fade.
int SNDseqvol(int seqHandle, int vol) {
    int ret = 0;
    int idx = SNDI_midigetseqindex(seqHandle);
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
                            SNDvol(voiceHandle, (unsigned int)(seqInst->smc[voiceSlot->channel].vol * vol) >> 7);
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
// Fades a playing sequence's volume to a target over a number of 100 Hz ticks.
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
// Returns a sequence's status.
int SNDseqstatus(int seqHandle) {
    int status;
    SNDSEQINSTANCE *seqInst;

    status = SNDI_midigetseqindex(seqHandle);
    if (status >= 0) {
        seqInst = &sndms.ssi[status];
        status = seqInst->status;
        if (status == kSNDSEQ_Playing) {
            status = (seqInst->fadepertick != 0) ? kSNDSEQ_Fading : status;
        }
    }
    return status;
}
#endif
