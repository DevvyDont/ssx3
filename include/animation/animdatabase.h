#ifndef ANIMATION_ANIMDATABASE_H
#define ANIMATION_ANIMDATABASE_H

// cAnimDataBase: the table of loaded animation banks (one cAdfDataSource per bank id), reached through the class static
// cAnimDataBase::TheAnimDataBase (retail cAnimDataBase_TheAnimDataBase; cSSXApp::AnimDataBase holds the same object).
// EA's header: animation/animdatabase.h ([P] the July 2003 preview's assert path, with the inline accessor's asserts
// "TheAnimDataBase" and "id != 255"). Methods in animation/animdatabase (cAnimDataBase::cAnimDataBase, __cAnimDataBase,
// initChanCache, purgeChanCache).
// Size 0x3FC: [R] cSSXApp_init: cAnimDataBase::cAnimDataBase(cMemMan_alloc(0x3FC, "AnimDataBase")); [O] On Tour class
// cAnimDataBase (0x3FC: cAdfDataSource* DataSources[255]; static cAnimDataBase* TheAnimDataBase).
// [U] the anim code indexes it by an anim id's low byte (rideranimbase: getAIAnimDuration, getAIAnimEventTime, onInput;
// ai: cAI::purgeAnims) and reads the bank's Anims (+0x8) and Tags (+0x10).

#include "layout.h"
#include "bx/memory.h"

#include "animation/adfdatasource.h"
#include "animation/animsequencer.h"   // tAnimSourceFrame


struct cAnimDataBase {
    cAdfDataSource* DataSources[255];   // 0x000 [O]; [P] "id != 255"; [U] DataSources[id & 0xFF] -> the bank

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cAnimDataBase();
    ~cAnimDataBase();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void initChanCache() __asm__("cAnimDataBase_initChanCache");
    void purgeChanCache() __asm__("cAnimDataBase_purgeChanCache");

    // EA's ([O]). A bank's number is the low byte of an animation id.
    cAdfDataSource* getSource(unsigned char id) const { return DataSources[id]; }
    int getNumFrameParts(unsigned int animID) const { return getSource(animID)->getNumFrameParts(animID >> 8); }
    int getFramePartID(unsigned int animID, int part) const
    {
        return getSource(animID)->getFramePartID(animID >> 8, part);
    }
    void getFramePartData(float* dest, const tAnimSourceFrame* frame, int part, int startChan, int numChans) const
    {
        getSource(frame->AnimID)->getFramePartData(dest, (unsigned int*)frame, part, startChan, numChans);
    }
    void addSource(unsigned char id, cAdfDataSource* source) { DataSources[id] = source; }
    void removeSource(unsigned char id)
    {
        DataSources[id] = 0;
        purgeChanCache();
    }
};

CHECK_OFFSET(cAnimDataBase, DataSources, 0x000);
CHECK_SIZE(cAnimDataBase, 0x3FC);

// [O] static cAnimDataBase* cAnimDataBase::TheAnimDataBase (On Tour globals: cAnimDataBase *); [P] assert
// "TheAnimDataBase"; [U] loaded, then indexed (lw (id & 0xFF) << 2).
extern cAnimDataBase* cAnimDataBase_TheAnimDataBase;

extern "C" void dma_copyFromScratchpad(int sadr, unsigned int madr, int qwc, int flags);
extern "C" void dma_copyToScratchpad(unsigned int madr, int sadr, int qwc, int flags);
extern "C" void dma_sendGifChain(unsigned int tadr, int flags);
extern "C" void dma_sendGifNormal(unsigned int madr, int qwc, int flags);

#endif /* ANIMATION_ANIMDATABASE_H */
