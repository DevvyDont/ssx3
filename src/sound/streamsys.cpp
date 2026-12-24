#include "common.h"
#include "sound/bankmanager.h"
#include "placementnew.h"   // host build: STREAM_CreateInstance's new-expression
#include "vtable.h"
#include "sound/controller.h"
#include "sound/bankmonitor.h"
#include "sound/streaminstance.h"
#include "sound/streamsys.h"
#include "sound/soundsys.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "ealib/snd.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "sound/audiointerface.h"

//100%
INCLUDE_ASM("sound/streamsys", __15cStreamInstanceP12cSndPlayOptsii);
#ifdef SKIP_ASM
extern "C" int SNDSTRM_create(void* desc, int n, int m, void* mem, int size);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

static inline int curVol_99D8(cSndPlayOpts* p) { return p->mBaseVol[p->mInst]; }

#define MIN_99D8(a, b) ((a) < (b) ? (a) : (b))
#define MAX_99D8(a, b) ((a) >= (b) ? (a) : (b))

/**
 * Constructs a sound stream instance from play options: applies the volume scale and opens the stream.
 *
 * Scales the options' current volume by their volume-scale pointer (clamped to 0-127), allocates the stream
 * buffer ("Stream": the library's size for 8 requests of 300 plus @p extra) and opens the stream into it.
 *
 * @param p  play options (On Tour cSndPlayOpts* PlayOpts)
 * @param heap  memory type for the buffer (On Tour MemType)
 * @param extra  extra buffer space in bytes (On Tour BuffSpace)
 */
cStreamInstance::cStreamInstance(cSndPlayOpts* p, int heap, int extra)
{
    mBigHeader = 0;
    mHandle = -1;
    mBigHandle = 0;
    mMemAllocType = heap;
    mQueuedTimeout = 0;
    mVolControl = p->mVolControl[p->mInst];
    mBaseVol = curVol_99D8(p);
    if (mVolControl) {
        p->mBaseVol[p->mInst] =
            (int)MAX_99D8(MIN_99D8((float)p->mBaseVol[p->mInst] * *mVolControl, 127.0f), 0.0f);
        p->mCurrent[p->mInst].vol = MAX_99D8(MIN_99D8(p->mBaseVol[p->mInst], 127), 0);
    }
    int n = SNDSTRM_overhead(8, 300) + extra;
    mBuffer = new ("Stream", heap, 0) char[n];
    mExternalBuffer = 0;
    mHandle = SNDSTRM_create(&p->mCurrent[p->mInst], 8, 300, mBuffer, n);
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_cStreamInstance1);
#ifdef SKIP_ASM
/**
 * Constructs a sound stream instance in caller-supplied memory, from the current play-option level.
 *
 * Takes the level's volume control and volume (scaled by it and clamped to 0..127, as cStreamInstance::cStreamInstance
 * does), keeps @p mem as the buffer without owning it (+4 = 1) and opens the stream with SNDSTRM_create(.., @p n,
 * @p maxChunks, mem, size). cStreamSys_STREAM_CreateInstance1 runs it.
 *
 * @param p  the play options (the cSndPlayOpts part of cBankManager::BankMonitor)
 * @param mem  the stream buffer
 * @param size  the buffer size
 * @param n  the maximum number of requests
 * @param maxChunks  the maximum number of chunks
 * @return this
 */
cStreamInstance* cStreamInstance::cStreamInstance1(cSndPlayOpts* p, char* mem, int size, int n, int maxChunks)
{
    mVolControl = p->mVolControl[p->mInst];
    mBaseVol = curVol_99D8(p);
    if (mVolControl) {
        p->mBaseVol[p->mInst] =
            (int)MAX_99D8(MIN_99D8((float)p->mBaseVol[p->mInst] * *mVolControl, 127.0f), 0.0f);
        p->mCurrent[p->mInst].vol = MAX_99D8(MIN_99D8(p->mBaseVol[p->mInst], 127), 0);
    }
    mBuffer = mem;
    mExternalBuffer = 1;
    mHandle = SNDSTRM_create(&p->mCurrent[p->mInst], n, maxChunks, mem, size);
    return this;
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_cStreamInstance2);
#ifdef SKIP_ASM
/**
 * Constructs a stream instance around an existing stream handle: no buffer, no big-file data.
 *
 * @param handle  the sound-driver stream handle
 * @return this
 */
void * cStreamInstance::cStreamInstance2(int handle)
{
    mHandle = handle;
    mBuffer = 0;
    mBigHeader = 0;
    mBigHandle = 0;
    return ((void*)this);
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", _$_15cStreamInstance);
#ifdef SKIP_ASM
/**
 * Destroys a stream instance: closes the stream, frees an owned buffer and the big-file data, and with bit 0 of
 * g++'s delete flag deletes it.
 *
 * SNDSTRM_destroy runs when there is a buffer; it is freed (cMemMan_free) unless it was supplied (+4); the big-file
 * directory (+0x74) is freed with MEM_free.
 */
cStreamInstance::~cStreamInstance()
{
    if (*(void**)this != 0) {
        SNDSTRM_destroy(mHandle);
        if (mExternalBuffer == 0 && *(void**)this != 0) {
            cMemMan_free(*(void**)this);
        }
    }
    if (mBigHeader != 0) {
        MEM_free(mBigHeader);
    }
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_SetBigFile);
#ifdef SKIP_ASM
extern "C" char* FILE_loadbigheader(const char* name, int a1);

/**
 * Uses a big file for the stream's requests: when it exists, keeps its name (+0x14) and loads its directory (+0x74,
 * FILE_loadbigheader with the instance's memory type).
 *
 * @param name  the big-file name
 */
void cStreamInstance::SetBigFile(const char* name)
{
    if (BXFILE_exists(name) != 0) {
        strcpy((char*)&mBigFileName, name);
        mBigHeader = FILE_loadbigheader((char*)&mBigFileName, mMemAllocType);
    }
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_Set3DPosition);
#ifdef SKIP_ASM
/**
 * Sets a stream's 3D position: azimuth and elevation (SNDSTRM_set3dPos, in a sound-driver critical section).
 *
 * @param azimuth  the azimuth
 * @param elevation  the elevation
 */
void cStreamInstance::Set3DPosition(int azimuth, int elevation)
{
    SNDSYS_entercritical();
    SNDSTRM_set3dPos(mHandle, azimuth, elevation);
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_SetBaseVolume__FPvi);
#ifdef SKIP_ASM
/**
 * Sets a stream instance's base volume.
 *
 * Stores the low byte of @p val at +0xC.
 *
 * @param val  the volume, 0..127 (On Tour Vol)
 */
void cStreamInstance::SetBaseVolume(int val)
{
    mBaseVol = (char)val;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_SetPitch);
#ifdef SKIP_ASM
/**
 * Sets a stream's pitch multiplier (SNDSTRM_pitchmult, in a sound-driver critical section).
 *
 * @param pitch  the pitch (0x1000 = normal)
 */
void cStreamInstance::SetPitch(int pitch)
{
    SNDSYS_entercritical();
    SNDSTRM_pitchmult(mHandle, pitch);
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_Update);
#ifdef SKIP_ASM
/**
 * Updates a stream instance: purges it once its counter (+0x80) passes twice the timer rate, otherwise re-applies the
 * volume scaled by its volume control (clamped 0..127, SNDSTRM_setVolume).
 */
void cStreamInstance::Update()
{
    if (cAudioInterface_getTimerHz(this) * 2 < mQueuedTimeout) {
        Purge();
        mQueuedTimeout = 0;
        return;
    }
    float* volumeScale = mVolControl;
    if (volumeScale != 0) {
        int volume = (int)((float)mBaseVol * *volumeScale);
        if (volume > 0x7F) {
            volume = 0x7F;
        }
        if (volume < 0) {
            volume = 0;
        }
        SNDSYS_entercritical();
        SNDSTRM_setVolume(mHandle, volume);
        SNDSYS_leavecritical();
    }
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_GetStatus);
#ifdef SKIP_ASM
// PORT: returns int; the unit declares it void(void*, void*) further down

/**
 * Reads a stream's status from the sound driver (SNDSTRM_status, in a critical section).
 *
 * @param out  receives the status (SNDSTREAMSTATUS)
 * @return the driver's result
 */
int cStreamInstance::GetStatus(void* out)
{
    int result;
    SNDSYS_entercritical();
    result = SNDSTRM_status(mHandle, (int*)out);
    SNDSYS_leavecritical();
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamInstance_GetRequestStatus);
#ifdef SKIP_ASM
int SNDSTRM_requeststatus_view(int h, int a1) __asm__("SNDSTRM_requeststatus");

/**
 * Reads the status of a stream's current request: the stream status first (into @p out, or a local buffer), then
 * SNDSTRM_requeststatus of the request it names.
 *
 * @param requestStatus  receives the request status (SNDREQUESTSTATUS)
 * @param out  receives the stream status, or 0
 * @return the driver's result
 */
int cStreamInstance::GetRequestStatus(int requestStatus, int* out)
{
    int buf[4];
    int* status = out ? out : buf;
    int result;
    GetStatus(status);
    SNDSYS_entercritical();
    result = SNDSTRM_requeststatus_view(status[1], requestStatus);
    SNDSYS_leavecritical();
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_GetTime);
#ifdef SKIP_ASM
struct cStreamInstance_GetTime_sStatus {
    int state;
    int a;
    int b;
    int c;
};

// the unit declares cStreamInstance_GetRequestStatus later with a different pointer type; alias it
void cStreamInstance_GetRequestStatus_status(void* self, cStreamInstance_GetTime_sStatus* out, int flags) __asm__("cStreamInstance_GetRequestStatus");

/**
 * Returns the played time of the current request while it plays (request state kSNDREQUEST_Playing), else 0.
 *
 * @return the time
 */
float cStreamInstance::GetTime()
{
    cStreamInstance_GetTime_sStatus st;
    cStreamInstance_GetRequestStatus_status(this, &st, 0);
    if (st.state == kSNDREQUEST_Playing) {
        return (float)st.a;
    }
    return 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamInstance_GetTimeRemaining);
#ifdef SKIP_ASM
struct cStreamInstance_Playing_sStatus;
extern "C" void cStreamInstance_GetRequestStatus(void* self, cStreamInstance_Playing_sStatus* out, int flags);

struct cStreamInstance_GetTimeRemaining_sStatus {
    int state;
    int a;
    int b;
    int c;
};

/**
 * Returns the remaining time of the current request while it plays (request state kSNDREQUEST_Playing), else 0.
 *
 * @return the time
 */
float cStreamInstance::GetTimeRemaining()
{
    cStreamInstance_GetTimeRemaining_sStatus st;
    cStreamInstance_GetRequestStatus(this, (cStreamInstance_Playing_sStatus*)&st, 0);
    if (st.state == kSNDREQUEST_Playing) {
        return (float)st.b;
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_IsBufferFilled);
#ifdef SKIP_ASM
struct cStreamInstance_IsBufferFilled_sStatus {
    int state;
    int a;
    int b;
    int c;
};

/**
 * Tells whether a stream has at least the given amount buffered (status word 1 >= @p minVal).
 *
 * @param minVal  the amount (milliseconds)
 * @return true when that much is buffered
 */
bool cStreamInstance::IsBufferFilled(int minVal)
{
    cStreamInstance_IsBufferFilled_sStatus st;
    GetStatus(&st);
    return st.b >= minVal;
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_IsCurrRequestedRead);
#ifdef SKIP_ASM
struct cStreamInstance_IsCurrRequestedRead_sStatus {
    int state;
    int a;
    int b;
    int c;
};

/**
 * Tells whether the current request has been read (request state kSNDREQUEST_Queued).
 *
 * @return true when it has been read
 */
bool cStreamInstance::IsCurrRequestedRead()
{
    cStreamInstance_IsCurrRequestedRead_sStatus st;
    cStreamInstance_GetRequestStatus(this, (cStreamInstance_Playing_sStatus*)&st, 0);
    return st.state == kSNDREQUEST_Queued;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamInstance_Playing);
#ifdef SKIP_ASM
struct cStreamInstance_Playing_sStatus {
    int state;
    int a;
    int b;
    int c;
};


/**
 * Tells whether the current request is playing (request state kSNDREQUEST_Playing).
 *
 * @return true while it plays
 */
bool cStreamInstance::Playing()
{
    cStreamInstance_Playing_sStatus st;
    cStreamInstance_GetRequestStatus(this, &st, 0);
    return st.state == kSNDREQUEST_Playing;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_ReleaseHold);
#ifdef SKIP_ASM
/**
 * Releases the hold on the stream's current request (SNDSTRM_modifyhold(request, 0)).
 */
void cStreamInstance::ReleaseHold()
{
    int buf[2];
    GetStatus(buf);
    SNDSTRM_modifyhold(buf[1], 0);
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_GetCurrActiveSampleHandle);
#ifdef SKIP_ASM
/**
 * Returns the stream's current request handle, or -1 when the stream has no request (status word 0 is 0).
 *
 * @return the request handle, or -1
 */
int cStreamInstance::GetCurrActiveSampleHandle()
{
#ifdef HOST
    // SNDSTRM_status fills a SNDSTREAMSTATUS, 3 words: with 2 the third overwrote the next stack slot (at -O2 a
    // saved register: docs/port/O2.md)
    int st[3];
#else
    int st[2];
#endif /* HOST */
    GetStatus(st);
    if (st[0] == 0) {
        return -1;
    }
    return st[1];
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_ReleaseHold1);
#ifdef SKIP_ASM
/**
 * Releases the hold on a given request of the stream (SNDSTRM_modifyhold(requestHandle, 0)).
 *
 * @param requestHandle  the request
 */
void cStreamInstance::ReleaseHold1(int requestHandle)
{
    SNDSTRM_modifyhold(requestHandle, 0);
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_GetRequestLength);
#ifdef SKIP_ASM
struct cStreamInstance_GetRequestLength_sStatus {
    int state;
    int a;
    int b;
    int c;
};

void cStreamInstance_GetRequestStatus_status(void* self, cStreamInstance_GetRequestLength_sStatus* out, int flags) __asm__("cStreamInstance_GetRequestStatus");

/**
 * Returns the length of the current request (played plus remaining time) while it plays, else 0.
 *
 * @return the length
 */
float cStreamInstance::GetRequestLength()
{
    cStreamInstance_GetRequestLength_sStatus st;
    cStreamInstance_GetRequestStatus_status(this, &st, 0);
    if (st.state == kSNDREQUEST_Playing) {
        return (float)(st.a + st.b);
    }
    return 0.0f;
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_Pause);
#ifdef SKIP_ASM
/**
 * Pauses the stream: pitch multiplier 0 (SNDSTRM_pitchmult, in a critical section).
 *
 */
void cStreamInstance::Pause()
{
    SNDSYS_entercritical();
    SNDSTRM_pitchmult(mHandle, 0);
    SNDSYS_leavecritical();
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_Resume);
#ifdef SKIP_ASM
/**
 * Resumes the stream: pitch multiplier 0x1000 (SNDSTRM_pitchmult, in a critical section).
 *
 */
void cStreamInstance::Resume()
{
    SNDSYS_entercritical();
    SNDSTRM_pitchmult(mHandle, 0x1000);
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_Queue);
#ifdef SKIP_ASM
int SNDSTRM_queuefile_view(int h, int a, const char* name, int off) __asm__("SNDSTRM_queuefile");
extern "C" void BIG_locateentry(void* dec, const char* name, int a, int* out, int b);

/**
 * Queues a file on the stream: through the big file when one is set (its entry for @p buf adds its offset), else the
 * file itself (SNDSTRM_queuefile).
 *
 * @param holdTime  the hold time of the request
 * @param buf  the file name
 * @param off  the offset in the file
 * @return the request handle
 */
int cStreamInstance::Queue(int holdTime, const char* buf, int off)
{
    if (mBigHeader != 0) {
        int n;
        BIG_locateentry(mBigHeader, buf, 0, &n, 0);
        return SNDSTRM_queuefile_view(mHandle, holdTime, mBigFileName, off + n);
    }
    return SNDSTRM_queuefile_view(mHandle, holdTime, buf, off);
}
#endif

void* SNDSTRM_purge_view(int) __asm__("SNDSTRM_purge");

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_Queue1);
#ifdef SKIP_ASM
/**
 * Queues a big-file element on the stream (by index, BIG_locateentry); 0 when no big file is set.
 *
 * @param holdTime  the hold time of the request
 * @param element  the element index in the big file
 * @param off  the offset in the element
 * @return the request handle, or 0
 */
int cStreamInstance::Queue1(int holdTime, int element, int off)
{
    void* dec = mBigHeader;
    if (dec != 0) {
        int n;
        BIG_locateentry(dec, 0, element, &n, 0);
        return SNDSTRM_queuefile_view(mHandle, holdTime, mBigFileName, off + n);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_Purge__FPv);
#ifdef SKIP_ASM
/**
 * Purges (stops and releases) a stream instance's stream.
 *
 * Calls SNDSTRM_purge (On Tour SNDSTRM_purge) on the stream handle at +0x8.
 *
 * @return SNDSTRM_purge's result
 */
void* cStreamInstance::Purge()
{
    return SNDSTRM_purge_view(mHandle);
}
#endif


//99.38% - identical instructions; jal addend differs only because the
// callee sits at a different .text offset in our object than in the target
INCLUDE_ASM("sound/streamsys", cStreamInstance_Requests);
#ifdef SKIP_ASM
/**
 * Returns the number of requests queued on the stream (status word 0).
 *
 * @return the count
 */
int cStreamInstance::Requests()
{
    int buf[4];
    GetStatus(buf);
    return buf[0];
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamInstance_TimeMult);
#ifdef SKIP_ASM
/**
 * Multiplies the stream's timing (SNDSTRM_timemult, in a critical section) and returns the driver's result.
 *
 * @param multAmount  the multiplier
 * @return the driver's result
 */
int cStreamInstance::TimeMult(int multAmount)
{
    int result;

    SNDSYS_entercritical();
    result = SNDSTRM_timemult(mHandle, multAmount);
    SNDSYS_leavecritical();
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_cStreamSys);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

/**
 * Constructs the stream system part of the audio system and allocates its stream table.
 *
 * In a complete cStreamSys it also builds the shared virtual bases (cSoundSys, cBankManager); g++ 2.95 does that, and
 * the vtable fix-up of a not-in-charge construction, itself. The table ("StreamArray") starts empty.
 *
 * @param maxBanks   maximum number of banks (On Tour MaxBanks), passed to cBankManager
 * @param count      maximum number of streams (On Tour MaxStreams)
 * @param audioMode  the audio mode (eSOUNDDEF_MODE), passed to the base constructors
 */
cStreamSys::cStreamSys(int maxBanks, int count, int audioMode)
    : cSoundSys(audioMode), cBankManager(maxBanks, audioMode)
{
    mNumStreams = count;
    mStreamInstance = new ("StreamArray", 0, 0) cStreamInstance*[count];
    for (int i = 0; i < mNumStreams; i++)
        mStreamInstance[i] = 0;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", _$_10cStreamSys);
#ifdef SKIP_ASM
/**
 * Destroys the stream system: deletes every stream instance and frees the stream table.
 *
 * g++ 2.95 then destroys the shared virtual bases (cBankManager, cSoundSys) in a complete cStreamSys.
 */
cStreamSys::~cStreamSys()
{
    for (int i = 0; i < mNumStreams; i++) {
        cStreamInstance* streamInst = mStreamInstance[i];
        delete streamInst;
    }
    if (mStreamInstance != 0) {
        cMemMan_free(mStreamInstance);
    }
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_CreateInstance);
#ifdef SKIP_ASM
/**
 * Creates stream instance @p idx: allocates 132 bytes ("StreamBuffer") and constructs it from the current play-option
 * level (cStreamInstance::cStreamInstance with @p heap and @p extra).
 *
 * @param idx  the stream index
 * @param heap  the memory type
 * @param extra  the extra buffer space
 */
void cStreamSys::STREAM_CreateInstance(int idx, int heap, int extra)
{
    cStreamInstance** slot = (cStreamInstance**)((idx << 2) + (int)mStreamInstance);
    void* mem = cMemMan_alloc(132, "StreamBuffer", heap, 0);
    *slot = new (mem) cStreamInstance(this, heap, extra);
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_CreateInstance1);
#ifdef SKIP_ASM
/**
 * Creates stream instance @p idx in caller-supplied memory: allocates the 132-byte object ("StreamBuffer") and runs
 * cStreamInstance_cStreamInstance1 with the buffer and counts.
 *
 * @param idx  the stream index
 * @param heap  the memory type of the object
 * @param mem  the stream buffer
 * @param size  the buffer size
 * @param n  the maximum number of requests
 * @param maxChunks  the maximum number of chunks
 */
void cStreamSys::STREAM_CreateInstance1(int idx, int heap, char* mem, int size, int n, int maxChunks)
{
    cStreamInstance** slot = (cStreamInstance**)((idx << 2) + (int)mStreamInstance);
    cStreamInstance* obj = (cStreamInstance*)cMemMan_alloc(132, "StreamBuffer", heap, 0);
    *slot = obj->cStreamInstance1((cSndPlayOpts*)static_cast<cBankMonitor*>(this),
                                             mem, size, n, maxChunks);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Create);
#ifdef SKIP_ASM
/**
 * Creates a stream with a volume control: pushes a play-option level with the defaults, sets its volume control,
 * creates the instance (cStreamSys_STREAM_CreateInstance) and pops the level.
 *
 * @param streamIndex  the stream index
 * @param volControl  the volume control (float*)
 * @param memType  the memory type
 * @param buffSpace  the extra buffer space
 */
void cStreamSys::STREAM_Create(int streamIndex, float* volControl, int memType, int buffSpace)
{
    cBankManager* bankMgr = this;
    cBankMonitor& st = *bankMgr;
    bankMgr->mInst++;
    st.mCurrent[bankMgr->mInst] = bankMgr->mDefault;
    bankMgr->mPosition[bankMgr->mInst] = 0;
    st.mPosStatic[bankMgr->mInst] = 0;
    st.mBaseVol[bankMgr->mInst] = st.mCurrent[bankMgr->mInst].vol;
    st.mVolControl[bankMgr->mInst] = 0;
#if RETAIL_VTABLES
    memset((char*)&st + bankMgr->mInst * 8 + 0x40, 0, 8);
#else
    memset(&st.mCallback[bankMgr->mInst], 0, 8);
#endif /* RETAIL_VTABLES */
    st.mPtr[bankMgr->mInst] = 0;
    st.mViewport[bankMgr->mInst] = 0;
    st.mVanish[bankMgr->mInst] = 0;
    st.mRadius[bankMgr->mInst] = 0;
    st.mDelay[bankMgr->mInst].mCount = 0;
    st.mDelay[bankMgr->mInst].mTime = 100;
    st.mDelay[bankMgr->mInst].mFeedback = 90;
    st.mDelay[bankMgr->mInst].mLevel = 50;
    st.mExternalVol[bankMgr->mInst] = 0;
    st.mTwoPlayerPan[bankMgr->mInst] = 0;
    st.mTwoPlayerSide[bankMgr->mInst] = 0;
    st.mMapToMaxVol[bankMgr->mInst] = 127;
    st.mCloseOnEnd[bankMgr->mInst] = 1;
    mVolControl[mInst] = volControl;
    STREAM_CreateInstance(streamIndex, memType, buffSpace);
    mInst--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_SetBigFile);
#ifdef SKIP_ASM
/**
 * Sets the big file of stream @p i (cStreamInstance_SetBigFile), when that stream exists.
 *
 * @param i  the stream index
 * @param val  the big-file name
 */
void cStreamSys::STREAM_SetBigFile(int i, const char* val)
{
    cStreamInstance* stream = mStreamInstance[i];
    if (stream != 0) {
        stream->SetBigFile(val);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Destroy);
#ifdef SKIP_ASM
/**
 * Destroys stream @p i (cStreamInstance::~cStreamInstance with flags 3) and clears its slot.
 *
 * @param i  the stream index
 */
void cStreamSys::STREAM_Destroy(int i)
{
    cStreamInstance* stream = mStreamInstance[i];
    delete stream;
    mStreamInstance[i] = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Update);
#ifdef SKIP_ASM
/**
 * Updates every stream instance (cStreamInstance_Update); cController_Update calls it each frame.
 */
void cStreamSys::STREAM_Update()
{
    for (int i = 0; i < mNumStreams; i++) {
        cStreamInstance* stream = mStreamInstance[i];
        if (stream != 0) {
            stream->Update();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Pause);
#ifdef SKIP_ASM
/**
 * Pauses every stream instance (cStreamInstance_Pause).
 */
void cStreamSys::STREAM_Pause()
{
    int i;
    for (i = 0; i < mNumStreams; i++) {
        cStreamInstance* stream = mStreamInstance[i];
        if (stream != 0) {
            stream->Pause();
        }
    }
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Resume);
#ifdef SKIP_ASM
/**
 * Resumes every stream instance (cStreamInstance_Resume).
 */
void cStreamSys::STREAM_Resume()
{
    int i;
    for (i = 0; i < mNumStreams; i++) {
        cStreamInstance* stream = mStreamInstance[i];
        if (stream != 0) {
            stream->Resume();
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Queue);
#ifdef SKIP_ASM
/**
 * Queues a file on stream @p i (cStreamInstance_Queue); -1 when the stream does not exist.
 *
 * @param i  the stream index
 * @param holdTime  the hold time
 * @param buf  the file name
 * @param offset  the offset in the file
 * @return the request handle, or -1
 */
int cStreamSys::STREAM_Queue(int i, int holdTime, const char* buf, int offset)
{
    cStreamInstance* stream = mStreamInstance[i];
    if (stream != 0) {
        return stream->Queue(holdTime, buf, offset);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Queue1);
#ifdef SKIP_ASM
/**
 * Queues a big-file element on stream @p idx (cStreamInstance_Queue1); -1 when the stream does not exist.
 *
 * @param idx  the stream index
 * @param holdTime  the hold time
 * @param element  the element index
 * @param offset  the offset in the element
 * @return the request handle, or -1
 */
int cStreamSys::STREAM_Queue1(int idx, int holdTime, int element, int offset)
{
    cStreamInstance* stream = mStreamInstance[idx];
    if (stream != 0) {
        return stream->Queue1(holdTime, element, offset);
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Requests);
#ifdef SKIP_ASM
/**
 * Returns the number of requests queued on stream @p i (cStreamInstance_Requests), or 0 without the stream.
 *
 * @param i  the stream index
 * @return the count
 */
int cStreamSys::STREAM_Requests(int i)
{
    cStreamInstance* stream = mStreamInstance[i];
    if (stream != 0) {
        return stream->Requests();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Purge);
#ifdef SKIP_ASM
/**
 * Purges stream @p i (cStreamInstance_Purge), when it exists.
 *
 * @param i  the stream index
 */
void cStreamSys::STREAM_Purge(int i)
{
    cStreamInstance* stream = mStreamInstance[i];
    if (stream != 0) {
        stream->Purge();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_TimeRemaining);
#ifdef SKIP_ASM
/**
 * Returns the remaining time of stream @p i's current request (cStreamInstance_GetTimeRemaining), or 0.
 *
 * @param i  the stream index (negative gives 0)
 * @return the time
 */
float cStreamSys::STREAM_TimeRemaining(int i)
{
    cStreamInstance* stream;
    if (i < 0 || (stream = mStreamInstance[i]) == 0) {
        return 0.0f;
    }
    return stream->GetTimeRemaining();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_RequestLength);
#ifdef SKIP_ASM
/**
 * Returns the length of stream @p idx's current request (cStreamInstance_GetRequestLength), or 0.
 *
 * @param idx  the stream index (negative gives 0)
 * @return the length
 */
float cStreamSys::STREAM_RequestLength(int idx)
{
    cStreamInstance* stream;
    if (idx < 0 || (stream = mStreamInstance[idx]) == 0) {
        return 0.0f;
    }
    return stream->GetRequestLength();
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_IsBufferFilled);
#ifdef SKIP_ASM
/**
 * Tells whether stream @p idx has at least @p minVal buffered (cStreamInstance_IsBufferFilled); false without the
 * stream.
 *
 * @param idx  the stream index
 * @param minVal  the amount (milliseconds)
 * @return true when that much is buffered
 */
bool cStreamSys::STREAM_IsBufferFilled(int idx, int minVal)
{
    cStreamInstance* stream = mStreamInstance[idx];
    return stream != 0 ? stream->IsBufferFilled(minVal) : false;
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_IsCurrRequestedRead);
#ifdef SKIP_ASM
/**
 * Tells whether stream @p idx's current request has been read (cStreamInstance_IsCurrRequestedRead); false without the
 * stream.
 *
 * @param idx  the stream index
 * @return true when it has been read
 */
bool cStreamSys::STREAM_IsCurrRequestedRead(int idx)
{
    cStreamInstance* stream = mStreamInstance[idx];
    return stream != 0 ? stream->IsCurrRequestedRead() : false;
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_IsRequestedDequeued);
#ifdef SKIP_ASM
// PORT: the unit declares SNDSTRM_requeststatus(int, int); this call passes an out buffer

/**
 * Tells whether a stream request is finished: its request status is kSNDREQUEST_Done or the query fails.
 *
 * @param handle  the request handle
 * @return true when finished
 */
bool cStreamSys::STREAM_IsRequestedDequeued(int handle)
{
    int st[4];
    int result;
    SNDSYS_entercritical();
    result = SNDSTRM_requeststatus(handle, st);
    SNDSYS_leavecritical();
    return st[0] == kSNDREQUEST_Done || result < 0;
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_IsRequestedPlaying);
#ifdef SKIP_ASM
// PORT: the unit declares SNDSTRM_requeststatus(int, int); this call passes an out buffer

/**
 * Tells whether a stream request is playing: its request status is kSNDREQUEST_Playing and the query succeeds.
 *
 * @param handle  the request handle
 * @return true while it plays
 */
bool cStreamSys::STREAM_IsRequestedPlaying(int handle)
{
    int st[4];
    int result;
    SNDSYS_entercritical();
    result = SNDSTRM_requeststatus(handle, st);
    SNDSYS_leavecritical();
    return st[0] == kSNDREQUEST_Playing && !(result < 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_Playing);
#ifdef SKIP_ASM
/**
 * Tells whether stream @p i is playing (cStreamInstance_Playing); false without the stream.
 *
 * @param i  the stream index
 * @return true while it plays
 */
bool cStreamSys::STREAM_Playing(int i)
{
    cStreamInstance* stream = mStreamInstance[i];
    if (stream != 0) {
        return stream->Playing();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_ReleaseHold);
#ifdef SKIP_ASM
/**
 * Releases the hold on stream @p idx's current request (cStreamInstance_ReleaseHold), when the stream exists.
 *
 * @param idx  the stream index
 */
void cStreamSys::STREAM_ReleaseHold(int idx)
{
    cStreamInstance* stream = mStreamInstance[idx];
    if (stream != 0) {
        stream->ReleaseHold();
    }
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_ReleaseHold1);
#ifdef SKIP_ASM
/**
 * Releases the hold on a given request of stream @p idx (cStreamInstance_ReleaseHold1), when the stream exists.
 *
 * @param idx  the stream index
 * @param requestHandle  the request
 */
void cStreamSys::STREAM_ReleaseHold1(int idx, int requestHandle)
{
    cStreamInstance* stream = mStreamInstance[idx];
    if (stream != 0) {
        stream->ReleaseHold1(requestHandle);
    }
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_SetVolControl);
#ifdef SKIP_ASM
/**
 * Sets the volume control (float*) of stream @p i (its +0x10), when the stream exists.
 *
 * @param i  the stream index
 * @param val  the volume control
 */
void cStreamSys::STREAM_SetVolControl(int i, float* val)
{
    cStreamInstance* stream = mStreamInstance[i];
    if (((void*)stream) != 0) {
        stream->mVolControl = val;
    }
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_SetBaseVolume);
#ifdef SKIP_ASM
/**
 * Sets the base volume of stream @p idx (cStreamInstance_SetBaseVolume), when the stream exists.
 *
 * @param idx  the stream index
 * @param val  the volume
 */
void cStreamSys::STREAM_SetBaseVolume(int idx, int val)
{
    cStreamInstance* stream = mStreamInstance[idx];
    if (stream != 0) {
        stream->SetBaseVolume(val);
    }
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_GetHandle);
#ifdef SKIP_ASM
/**
 * Returns the sound-driver handle of stream @p idx (its mHandle), or -1 without the stream.
 *
 * @param idx  the stream index
 * @return the handle, or -1
 */
int cStreamSys::STREAM_GetHandle(int idx)
{
    cStreamInstance* stream = mStreamInstance[idx];
    if (stream != 0) {
        return stream->mHandle;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_GetCurrActiveSampleHandle);
#ifdef SKIP_ASM
/**
 * Returns stream @p i's current request handle (cStreamInstance_GetCurrActiveSampleHandle), or -1.
 *
 * @param i  the stream index
 * @return the request handle, or -1
 */
int cStreamSys::STREAM_GetCurrActiveSampleHandle(int i)
{
    cStreamInstance* stream = mStreamInstance[i];
    if (stream != 0) {
        return stream->GetCurrActiveSampleHandle();
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_GetInstance__FPvi);
#ifdef SKIP_ASM
/**
 * Returns stream instance @p index from the table (it may be 0).
 *
 * @param index  the stream index
 * @return the stream instance
 */
cStreamInstance* cStreamSys::STREAM_GetInstance(int index)
{
    return mStreamInstance[index];
}
#endif

//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_ReleaseHoldCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback: releases the hold on the request whose handle the monitor carries (+0x1C); returns 1.
 *
 * @param monitorInst  the monitor instance
 * @return 1
 */
int cStreamSys::STREAM_ReleaseHoldCallback(cMonitorInstance* monitorInst)
{
    SNDSTRM_modifyhold(monitorInst->mData1, 0);
    return 1;
}
#endif
//100%
INCLUDE_ASM("sound/streamsys", cStreamSys_STREAM_TimeMult);
#ifdef SKIP_ASM
/**
 * Multiplies the timing of stream @p idx (cStreamInstance_TimeMult); -1 without the stream.
 *
 * @param idx  the stream index
 * @param multAmount  the multiplier
 * @return the driver's result, or -1
 */
int cStreamSys::STREAM_TimeMult(int idx, int multAmount)
{
    cStreamInstance* stream = mStreamInstance[idx];
    return stream != 0 ? stream->TimeMult(multAmount) : -1;
}
#endif
