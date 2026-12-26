#include "common.h"
#include "ealib/sballoc.h"
#include "ealib/snd.h"
#include "dirtysock/tags.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDBANKI_userdatacallback);
#ifdef SKIP_ASM
// Hands a parsed patch's pending user-data blocks to the user-data clients.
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
// Adds a sound bank: takes a bank slot and uploads its sample data to sound memory.
int SNDbankadd(int *out, struct BANKVER5 *hdr) {
    BANKLIST *ent;
    int i, n, xferHandle;
    int firstOffset;

    sndgs.bankremove = SNDbankremove;
    *out = SNDBANKI_alloc();
    ent = &sndgs.banklist[*out];
    ent->locked = 1;
    ent->phdr = hdr;
    ent->iopcpudata = 0;
    if (hdr->iopcpusize != 0) {
        ent->iopcpudata = (void *)SNDPLATFORM_memalloc(kSNDRENDER_IOP, hdr->iopcpusize + 0x40);
        if (ent->iopcpudata == 0) {
            goto fail;
        }
        // ORIGINAL-PTR: a bank file blob: the sample sections follow the header (hdrsize bytes in), the patch table
        // holds self-relative offsets, and the copies go to byte offsets of the sound memory
        for (i = 0; i < hdr->iopcpusize; i += 0x1000) {
            n = hdr->iopcpusize - i;
            xferHandle = SNDPLATFORM_download(kSNDRENDER_IOP, (int)hdr + hdr->hdrsize + i, (int)ent->iopcpudata + i,
                                     n < 4097 ? n : 0x1000);
            while (SNDPLATFORM_downloadcomplete(xferHandle) == 0) {
            }
        }
        firstOffset = 0;
        for (i = 0; i < hdr->numpatches; i++) {
            if (hdr->patch[i] != 0) {
                SNDBANKI_resolvePatchSamples(kSNDRENDER_IOP,
                        (TAGGEDPATCH *)((char *)&hdr->patch[i] + (int)hdr->patch[i]), ent->iopcpudata, &firstOffset);
            }
        }
    }
    ent->spudata = 0;
    if (hdr->spusize != 0) {
        ent->spudata = (void *)SNDPLATFORM_memalloc(kSNDRENDER_SPU, hdr->spusize + 0x30);
        if (ent->spudata == 0) {
fail:
            ent->phdr = 0;
            ent->locked = 0;
            return -6;
        }
        for (i = 0; i < hdr->spusize; i += 0x1000) {
            n = hdr->spusize - i;
            xferHandle = SNDPLATFORM_download(kSNDRENDER_SPU, (int)hdr + hdr->hdrsize + hdr->iopcpusize + i,
                                              (int)ent->spudata + i,
                                     n < 4097 ? n : 0x1000);
            while (SNDPLATFORM_downloadcomplete(xferHandle) == 0) {
            }
        }
        firstOffset = 0;
        for (i = 0; i < hdr->numpatches; i++) {
            if (hdr->patch[i] != 0) {
                SNDBANKI_resolvePatchSamples(kSNDRENDER_SPU,
                        (TAGGEDPATCH *)((char *)&hdr->patch[i] + (int)hdr->patch[i]), ent->spudata, &firstOffset);
            }
        }
    }
    ent->locked = 0;
    if (hdr->spusize != 0 || hdr->iopcpusize != 0) {
        return kSNDBANKADD_Uploaded;
    }
    return kSNDBANKADD_Resident;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sbank", SNDbankremove);
#ifdef SKIP_ASM
// Removes a sound bank (or all banks for -1): stops its voices and frees its sample memory.
int SNDbankremove(int bankHandle) {
    SNDIPATCHHEADER timbre;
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
    SNDSYS_entercritical();
    obj = sndgs.banklist[bankHandle].phdr;
    for (i = 0; i < sndgs.voicestotal; i++) {
        struct CHANPUB *channel = &sndgs.chan[i];
        if (channel->bhandle == bankHandle) {
            SNDstop(channel->handle);
        }
    }
    for (i = 0; i < obj->numpatches; i++) {
        patchData = (char *)SNDBANKI_getppatch(obj, i);
        if (patchData != 0) {
            patchData += 4;
            do {
                moreTags = SNDI_parsetimbre((void **)&patchData, &timbre);
                SNDBANKI_userdatacallback(&timbre, 2);
            } while (moreTags != 0);
        }
    }
    if (sndgs.banklist[bankHandle].iopcpudata != 0) {
        SNDPLATFORM_memfree(kSNDRENDER_IOP, (unsigned int)sndgs.banklist[bankHandle].iopcpudata);
    }
    if (sndgs.banklist[bankHandle].spudata != 0) {
        SNDPLATFORM_memfree(kSNDRENDER_SPU, (unsigned int)sndgs.banklist[bankHandle].spudata);
    }
    sndgs.banklist[bankHandle].phdr = 0;
    sndgs.banklist[bankHandle].locked = 0;
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDBANKI_valid);
#ifdef SKIP_ASM
// Checks a bank handle: in range, loaded and not busy.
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
// Returns the header size of a loaded bank.
int SNDbankheadersize(int bankHandle) {
    return sndgs.banklist[bankHandle].phdr->hdrsize;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDbankheadercopy);
#ifdef SKIP_ASM
// Copies a bank's header to new memory and makes the bank use the copy.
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
// Tells whether any channel is still playing from a bank.
int SNDbankinuse(int id) {
    int found = 0;
    int i;
    if (SNDBANKI_valid(id) != 0) return -8;
    SNDSYS_entercritical();
    for (i = 0; i < sndgs.voicestotal; i++) {
        struct CHANPUB *channel = &sndgs.chan[i];
        if (channel->bhandle == id && SNDover(channel->handle) == 0) {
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
// Reads a bank patch's sample format, attributes and description without keeping its data.
int SNDBANK_readPatchHeader(int bankHandle, int patchNum, SNDSAMPLEFORMAT* formatOut, SNDSAMPLEATTR *attrOut,
                            SNDSAMPLEDESC *descOut) {
    TAGGEDPATCH *patch;
    int i;
    void **chanBuf;
    if (SNDBANKI_valid(bankHandle) < 0) return -8;
    patch = SNDBANKI_getppatch(sndgs.banklist[bankHandle].phdr, patchNum);
    if (patch == 0) return -8;
    i = 0;
    SNDSYS_entercritical();
    SNDI_patchtohdr(sndgs.banklist[bankHandle].phdr, patch, formatOut, attrOut, descOut, 0);
    if (formatOut->channels != 0) {
        chanBuf = attrOut->ptsdata;
        do {
            if (*chanBuf != 0) {
                SNDMEMI_free(*chanBuf);
                *chanBuf = 0;
                chanBuf[6] = 0;             // tsdatasize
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
// Resolves a patch's sample addresses against uploaded sample data and sends its user data.
int SNDBANKI_resolvePatchSamples(int renderMask, TAGGEDPATCH *patch, void *sampleData, int *firstOffset) {
    SNDIPATCHHEADER timbre;
    void *cursor;
    int moreTags;

    cursor = &patch->hdrsize;       // the tags
    do {
        moreTags = SNDI_parsetimbre(&cursor, &timbre);
        if (timbre.rendermode & renderMask) {
            SNDPLATFORM_asyncresolvetimbre(&timbre, sampleData, firstOffset);
            SNDBANKI_userdatacallback(&timbre, 0);
        }
    } while (moreTags != 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sbank", SNDBANK_play);
#ifdef SKIP_ASM
// Plays a patch from a bank.
int SNDBANK_play(int bankHandle, int patchNum, SNDPLAYOPTS *playOpts) {
    struct BANKVER5 *ch;
    if (SNDBANKI_valid(bankHandle) < 0) return -8;
    ch = sndgs.banklist[bankHandle].phdr;
    if (patchNum < 0 || patchNum >= ch->numpatches) return -8;
    return SNDBANKI_playpatch(ch, SNDBANKI_getppatch(ch, patchNum), bankHandle, patchNum, playOpts);
}
#endif
