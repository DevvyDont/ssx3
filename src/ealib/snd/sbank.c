#include "common.h"
#include "ealib/sballoc.h"
#include "ealib/snd.h"
#include "dirtysock/tags.h"

#ifdef SKIP_ASM
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDBANKI_userdatacallback);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Hands a parsed patch's pending user-data blocks to the user-data clients.
 *
 * Pops the blocks (count numuserdata, puserdata[] / userdatasize[]) last first and calls every client in
 * sndgs.userdataclient with a SNDUSERDATAMSG {type, block, size}.
 *
 * @param source  the parsed patch header holding the blocks
 * @param eventArg  the message type
 */
void SNDBANKI_userdatacallback(SNDIPATCHHEADER *source, int eventArg) {
    SNDUSERDATAMSG eventRec;
    int i;

    while (source->numuserdata > 0) {
        source->numuserdata--;
        eventRec.type = eventArg;
        eventRec.pdata = source->puserdata[source->numuserdata];
        eventRec.size = source->userdatasize[source->numuserdata];
        for (i = 0; i < sndgs.numuserdataclients; i++) {
            sndgs.userdataclient[i](&eventRec);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDbankadd);
#ifdef SKIP_ASM
extern void SNDbankremove_6098() __asm__("SNDbankremove");
extern char *f_4B70_6098(int, int) __asm__("SNDPLATFORM_memalloc");
extern int f_42D8_6098(int, char *, char *, int) __asm__("SNDPLATFORM_download");
extern int f_6788_6098(int, char *, char *, int *) __asm__("SNDBANKI_resolvePatchSamples");

/**
 * Adds a sound bank: takes a bank slot and uploads its sample data to sound memory.
 *
 * Installs SNDbankremove as the bank-removal hook (sndgs.bankremove), takes a slot with SNDBANKI_alloc and records the
 * header. Each of the two sample sections (iopcpusize for memory kind 0x100 and spusize for kind 8, data hdrsize bytes
 * into the bank) gets memory from SNDPLATFORM_memalloc (plus 0x40 / 0x30 bytes) and is copied in 4 KB pieces with
 * SNDPLATFORM_download, polling SNDPLATFORM_downloadcomplete until each piece is done; then every patch (self-relative
 * offsets in patch[], numpatches of them) is resolved against it with SNDBANKI_resolvePatchSamples.
 *
 * @param out  receives the bank handle
 * @param hdr  the bank in main memory
 * @return 7 when sample data was uploaded, 8 for a bank without any, -6 when memory runs out
 */
int SNDbankadd(int *out, struct BANKVER5 *hdr) {
    BANKLIST *ent;
    int i, n, xferHandle;
    int firstOffset;

    sndgs.bankremove = SNDbankremove_6098;
    *out = SNDBANKI_alloc();
    ent = &sndgs.banklist[*out];
    ent->locked = 1;
    ent->phdr = hdr;
    ent->iopcpudata = 0;
    if (hdr->iopcpusize != 0) {
        ent->iopcpudata = f_4B70_6098(0x100, hdr->iopcpusize + 0x40);
        if (ent->iopcpudata == 0) {
            goto fail;
        }
        // ORIGINAL-PTR: a bank file blob: the sample sections follow the header (hdrsize bytes in), the patch table
        // holds self-relative offsets, and the copies go to byte offsets of the sound memory
        for (i = 0; i < hdr->iopcpusize; i += 0x1000) {
            n = hdr->iopcpusize - i;
            xferHandle = f_42D8_6098(0x100, (char *)hdr + hdr->hdrsize + i, (char *)ent->iopcpudata + i,
                                     n < 4097 ? n : 0x1000);
            while (SNDPLATFORM_downloadcomplete(xferHandle) == 0) {
            }
        }
        firstOffset = 0;
        for (i = 0; i < hdr->numpatches; i++) {
            if (hdr->patch[i] != 0) {
                f_6788_6098(0x100, (char *)&hdr->patch[i] + (int)hdr->patch[i], ent->iopcpudata, &firstOffset);
            }
        }
    }
    ent->spudata = 0;
    if (hdr->spusize != 0) {
        ent->spudata = f_4B70_6098(8, hdr->spusize + 0x30);
        if (ent->spudata == 0) {
fail:
            ent->phdr = 0;
            ent->locked = 0;
            return -6;
        }
        for (i = 0; i < hdr->spusize; i += 0x1000) {
            n = hdr->spusize - i;
            xferHandle = f_42D8_6098(8, (char *)hdr + hdr->hdrsize + hdr->iopcpusize + i, (char *)ent->spudata + i,
                                     n < 4097 ? n : 0x1000);
            while (SNDPLATFORM_downloadcomplete(xferHandle) == 0) {
            }
        }
        firstOffset = 0;
        for (i = 0; i < hdr->numpatches; i++) {
            if (hdr->patch[i] != 0) {
                f_6788_6098(8, (char *)&hdr->patch[i] + (int)hdr->patch[i], ent->spudata, &firstOffset);
            }
        }
    }
    ent->locked = 0;
    if (hdr->spusize != 0 || hdr->iopcpusize != 0) {
        return 7;
    }
    return 8;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sbank", SNDbankremove);
#ifdef SKIP_ASM
extern void SNDSYS_entercritical_6300() __asm__("SNDSYS_entercritical");
extern void SNDSYS_leavecritical_6300() __asm__("SNDSYS_leavecritical");
extern void SNDPLATFORM_memfree_6300(int kind, void *mem) __asm__("SNDPLATFORM_memfree");

/**
 * Removes a sound bank (or all banks for -1): stops its voices and frees its sample memory.
 *
 * Fails with -8 when SNDBANKI_valid rejects the handle. In the critical section it stops every channel playing from the
 * bank (SNDstop), sends each patch's user data with type 2 (SNDI_parsetimbre, SNDBANKI_userdatacallback), frees the two sample
 * areas with SNDPLATFORM_memfree (kinds 0x100 and 8) and clears the slot.
 *
 * @param bankHandle  the bank handle, or -1 for every slot
 * @return 0, or -8 for an invalid or busy bank
 */
int SNDbankremove(int bankHandle) {
    char buf[208];
    char *patchData;
    struct BANKVER5 *obj;
    int i;
    int moreTags;

    if (bankHandle == -1) {
        for (i = 0; i < sndgs.sso.set.maxbanks; i++) {
            SNDbankremove(i);
        }
        return 0;
    }
    if (SNDBANKI_valid(bankHandle) != 0) {
        return -8;
    }
    SNDSYS_entercritical_6300();
    obj = sndgs.banklist[bankHandle].phdr;
    for (i = 0; i < sndgs.voicestotal; i++) {
        struct CHANPUB *channel = &sndgs.chan[i];
        if (channel->bhandle == bankHandle) {
            SNDstop(channel->handle);
        }
    }
    for (i = 0; i < obj->numpatches; i++) {
        patchData = SNDBANKI_getppatch(obj, i);
        if (patchData != 0) {
            patchData += 4;
            do {
                moreTags = SNDI_parsetimbre(&patchData, buf);
                SNDBANKI_userdatacallback(buf, 2);
            } while (moreTags != 0);
        }
    }
    if (sndgs.banklist[bankHandle].iopcpudata != 0) {
        SNDPLATFORM_memfree_6300(0x100, sndgs.banklist[bankHandle].iopcpudata);
    }
    if (sndgs.banklist[bankHandle].spudata != 0) {
        SNDPLATFORM_memfree_6300(8, sndgs.banklist[bankHandle].spudata);
    }
    sndgs.banklist[bankHandle].phdr = 0;
    sndgs.banklist[bankHandle].locked = 0;
    SNDSYS_leavecritical_6300();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDBANKI_valid);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */
/**
 * Checks a bank handle: in range, loaded and not busy.
 *
 * Looks at the slot in the sound driver state's bank list (sndgs.banklist, sso.set.maxbanks entries).
 *
 * @param bankHandle  the bank handle
 * @return 0 when usable, -18 when the slot is busy, -8 otherwise
 */
int SNDBANKI_valid(int bankHandle) {
    if (bankHandle < 0 || bankHandle >= sndgs.sso.set.maxbanks) {
        return -8;
    }
    if (sndgs.banklist[bankHandle].phdr != 0) {
        return sndgs.banklist[bankHandle].locked ? -18 : 0;
    }
    return -8;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDbankheadersize);
#ifdef SKIP_ASM
/**
 * Returns the header size of a loaded bank.
 *
 * Reads +0x08 of the bank header in slot arg0 (no validation). Called by SNDbankheadercopy.
 *
 * @param bankHandle  the bank handle
 * @return the header size in bytes
 */
int SNDbankheadersize(int bankHandle) {
    return sndgs.banklist[bankHandle].phdr->hdrsize;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDbankheadercopy);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Passes a and slot n's old data to func_0041610C, then stores a in the slot.
/**
 * Copies a bank's header to new memory and makes the bank use the copy.
 *
 * Gets the size with SNDbankheadersize, copies with func_0041610C(dest, old header, size) and stores the destination in the
 * slot.
 *
 * @param destMem  where to copy the header
 * @param n  the bank handle
 * @return 0, or SNDbankheadersize's negative result
 */
int SNDbankheadercopy(void *destMem, int n) {
    int result = 0;
    int x = SNDbankheadersize(n);
    if (x < 0) {
        result = x;
    } else {
        func_0041610C(destMem, sndgs.banklist[n].phdr, x);
        sndgs.banklist[n].phdr = destMem;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDbankinuse);
#ifdef SKIP_ASM
extern int SNDover_65D0(int) __asm__("SNDover");
/**
 * Tells whether any channel is still playing from a bank.
 *
 * Validates with SNDBANKI_valid, then in the critical section looks for a channel of the bank (+0x12) whose voice
 * SNDover reports active (0). Used by the game's bank manager (bankmonitor.cpp) before reusing a slot.
 *
 * @param id  the bank handle
 * @return 1 when in use, 0 when not, -8 for an invalid bank
 */
int SNDbankinuse(int id) {
    int found = 0;
    int i;
    if (SNDBANKI_valid(id) != 0) return -8;
    SNDSYS_entercritical();
    for (i = 0; i < sndgs.voicestotal; i++) {
        struct CHANPUB *channel = &sndgs.chan[i];
        if (channel->bhandle == id && SNDover_65D0(channel->handle) == 0) {
            found = 1;
            break;
        }
    }
    SNDSYS_leavecritical();
    return found;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDBANK_readPatchHeader);
#ifdef SKIP_ASM
extern void SNDMEMI_free();
extern void SNDI_patchtohdr_6670(struct BANKVER5 *, unsigned char *, SNDSAMPLEFORMAT *, SNDSAMPLEATTR *, int, int)
    __asm__("SNDI_patchtohdr");

/**
 * Reads a bank patch's sample format, attributes and description without keeping its data.
 *
 * Validates the bank, finds the patch with SNDBANKI_getppatch (-8 when missing), and in the critical section has
 * SNDI_patchtohdr fill the three records; then frees the time-stretch data copies SNDI_patchtohdr made (+0x18 + 4n of the
 * attributes, one per channel) with SNDMEMI_free and clears them and their sizes (+0x30 + 4n). Used by the game's bank
 * monitor.
 *
 * @param bankHandle  the bank handle
 * @param patchNum  the patch number
 * @param formatOut  receives the sample format (+2 is the channel count)
 * @param attrOut  receives the sample attributes
 * @param descOut  receives the sample description
 * @return 0, or -8
 */
int SNDBANK_readPatchHeader(int bankHandle, int patchNum, SNDSAMPLEFORMAT* formatOut, SNDSAMPLEATTR *attrOut, int descOut) {
    unsigned char *patch;
    int i;
    int *chanBuf;
    if (SNDBANKI_valid(bankHandle) < 0) return -8;
    patch = SNDBANKI_getppatch(sndgs.banklist[bankHandle].phdr, patchNum);
    if (patch == 0) return -8;
    i = 0;
    SNDSYS_entercritical();
    SNDI_patchtohdr_6670(sndgs.banklist[bankHandle].phdr, patch, formatOut, attrOut, descOut, 0);
    if (formatOut->channels != 0) {
        chanBuf = (int *)attrOut->ptsdata;
        do {
            if (*chanBuf != 0) {
                SNDMEMI_free(*chanBuf);
                *chanBuf = 0;
                chanBuf[6] = 0;
            }
            i++;
            chanBuf++;
        } while (i < formatOut->channels);
    }
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sbank", SNDBANKI_resolvePatchSamples);
#ifdef SKIP_ASM
extern void SNDPLATFORM_asyncresolvetimbre_6788(void *, int, int) __asm__("SNDPLATFORM_asyncresolvetimbre");

/**
 * Resolves a patch's sample addresses against uploaded sample data and sends its user data.
 *
 * Walks the patch's tags (SNDI_parsetimbre into a SNDIPATCHHEADER); for each whose render bits (rendermode) match the
 * mask it resolves the sample with SNDPLATFORM_asyncresolvetimbre and dispatches its user data with type 0
 * (SNDBANKI_userdatacallback). Called by SNDbankadd.
 *
 * @param renderMask  which render kinds to resolve (0x100 or 8)
 * @param taggedPatch  the patch
 * @param sampleData  where the samples were uploaded
 * @param firstOffset  in/out offset passed to SNDPLATFORM_asyncresolvetimbre
 * @return 0
 */
int SNDBANKI_resolvePatchSamples(int renderMask, char *taggedPatch, int sampleData, int firstOffset) {
    SNDIPATCHHEADER timbre;
    char *cursor;
    int moreTags;

    cursor = taggedPatch + 4;
    do {
        moreTags = SNDI_parsetimbre(&cursor, &timbre);
        if (timbre.rendermode & renderMask) {
            SNDPLATFORM_asyncresolvetimbre_6788(&timbre, sampleData, firstOffset);
            SNDBANKI_userdatacallback(&timbre, 0);
        }
    } while (moreTags != 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDBANK_play);
#ifdef SKIP_ASM
extern int SNDBANKI_getppatch_6820(void *, int) __asm__("SNDBANKI_getppatch");
extern int SNDBANKI_playpatch_6820(void *, int, int, int, int) __asm__("SNDBANKI_playpatch");
/**
 * Plays a patch from a bank.
 *
 * Validates the bank (-8) and the patch number against the bank's count (+0x06), then calls SNDBANKI_playpatch with the
 * bank, the patch (SNDBANKI_getppatch) and the arguments. Used by the game's stream system and bank monitor.
 *
 * @param bankHandle  the bank handle
 * @param patchNum  the patch number
 * @param playOpts  the play options
 * @return the sound handle from SNDBANKI_playpatch, or -8
 */
int SNDBANK_play(int bankHandle, int patchNum, int playOpts) {
    struct BANKVER5 *ch;
    if (SNDBANKI_valid(bankHandle) < 0) return -8;
    ch = sndgs.banklist[bankHandle].phdr;
    if (patchNum < 0 || patchNum >= ch->numpatches) return -8;
    return SNDBANKI_playpatch_6820(ch, SNDBANKI_getppatch_6820(ch, patchNum), bankHandle, patchNum, playOpts);
}
#endif
