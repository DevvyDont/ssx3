#include "common.h"
#include "vtable.h"
#include "pc_hook.h"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#include "sound/speechinstance.h"
#include "sound/soundsys.h"
#include "sound/fileparser.h"   // host build: cMusicSys's constructor reads music.inf with a FileParser
#include "ai/rider.h"           // host build: cSpeechSys::ApplyRequest reads the request's rider
#include "sound/ps2soundman.h"
#include "sound/bankmonitor.h"
#include "sound/speechsys.h"
#include "sound/streamsys.h"
#include "sound/bankmanager.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "ealib/spch.h"
#include "ealib/timer.h"
#include "fe/ovstate.h"
#include "libc.h"

#ifdef SKIP_ASM
extern "C" void* cSoundSys_cSoundSys(cSoundSys* self, int a);
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void bxLogPrint(const char* fmt, ...);
#endif

//100%
INCLUDE_ASM("sound/speechsys", SPCH_StartSpeechCallback);
#ifdef SKIP_ASM
extern "C" int cSpeechSys_PlayEvent(cSpeechSys* self, int a1);

// PORT: real signature is int(int); the unit later declares SPCH_StartSpeechCallback as void() for its callback use.
/**
 * The speech driver's start callback: plays a speech event through cSpeechSys (cSpeechSys_PlayEvent on cSpeechSys_instance).
 *
 * Returns -1 without playing while cSpeechSys::flushingFlag is set (cSpeechSys_FlushChannel sets it while it flushes a
 * channel). SPCH_Init registers it with the speech driver (SPCH_initDriver).
 *
 * @param speechEvent  the speech event, passed on to cSpeechSys_PlayEvent
 * @return cSpeechSys_PlayEvent's result (the started speech's handle, or -1)
 */
extern "C" int SPCH_StartSpeechCallback(int speechEvent)
{
    if (cSpeechSys::flushingFlag != 0) {
        return -1;
    }
    return cSpeechSys_instance->PlayEvent(speechEvent);
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechBank_cSpeechBank__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a cSpeechBank: mBankId = -1, mOwnsData = 0, mpData = 0 and an empty mName.
 *
 * cSpeechBank_Create runs it on cMemMan_alloc(0x4C, "SpeechBank").
 */
cSpeechBank::cSpeechBank()
{
    mOwnsData = 0;
    mBankId = -1;
    mpData = 0;
    mName[0] = 0;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", _$_11cSpeechBank);
#ifdef SKIP_ASM
/**
 * Destroys a cSpeechBank: releases its driver bank (SPCH_removeTable(mBankId)) and frees mpData when mOwnsData.
 *
 * Deletes the object when bit 0 of flags is set. The cSpeechInstance destructor cSpeechInstance::~cSpeechInstance calls it with 3.
 */
cSpeechBank::~cSpeechBank()
{
    SPCH_removeTable(mBankId);
    if (mOwnsData != 0) {
        MEM_free(mpData);
    }
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechBank_Create);
#ifdef SKIP_ASM
extern "C" void* FILE_load(const char* name, int a1);


/**
 * Creates a cSpeechBank for "<name>.hdr": loads the header unless given, registers it with the speech driver.
 *
 * Without data it returns 0 when the file is missing (BXFILE_exists), else FILE_load()s it and sets mOwnsData.
 * Allocates the bank (cMemMan_alloc(0x4C, "SpeechBank") + cSpeechBank_cSpeechBank), stores mpData, the driver bank
 * id mBankId = SPCH_addTable(data), copies name into mName and points mShortName after its last '\'. Called by
 * cSpeechInstance_AddBank.
 *
 * @param name  the bank path without extension
 * @param shortName  not used (callers pass the short name)
 * @param data  the header data already in memory, or 0 to load it
 * @return the new cSpeechBank, or 0 when the file is missing
 */
void* cSpeechBank_Create(const char* name, const char* shortName, void* data)
{
    char buf[80];
    int owned = data == 0;
    sprintf(buf, "%s.hdr", name);
    if (data == 0) {
        if (BXFILE_exists(buf) == 0) {
            return 0;
        }
        data = FILE_load(buf, 0);
    }
    cSpeechBank* obj = new ("SpeechBank", 0, 0) cSpeechBank;
    obj->mOwnsData = owned;
    obj->mpData = data;
    obj->mBankId = SPCH_addTable((unsigned char*)data);
    strcpy(obj->mName, name);
    char* lastSlash = strrchr(obj->mName, '\\');
    if (lastSlash == 0) {
        obj->mShortName = obj->mName;
    } else {
        obj->mShortName = lastSlash + 1;
    }
    return ((char*)obj);
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechBank_HasBankId);
#ifdef SKIP_ASM
/**
 * Returns whether a cSpeechBank's driver bank id (mBankId) equals bankId.
 *
 * @param bankId  the bank id to compare
 * @return true on a match, else false
 */
bool cSpeechBank::HasBankId(int bankId)
{
    return bankId == mBankId;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", __15cSpeechInstanceiiiiii);
#ifdef SKIP_ASM
extern "C" void cStreamSys_STREAM_Create(void* sys, int id, int a, int b, int c);
extern "C" void cSpeechInstance_ReadConfig(cSpeechInstance* self, int a, int b, int c);

/**
 * Constructs a cSpeechInstance: one speech stream of cSpeechSys, with its event files and speech banks.
 *
 * Stores the index (mIndex), stream id (mStreamId) and @p reserved (unk_008), sets mReadyForSpeech = 1, zeroes the
 * counters and request fields and the four event-file pairs, opens the stream through cStreamSys
 * (cStreamSys_STREAM_Create(stream id, memType, 0, 0x20000)) and reads its speech.inf section (cSpeechInstance_ReadConfig(index,
 * section, loadLangHead)). cSpeechSys_CreateInstance calls it on cMemMan_alloc(0x904, "SpeechInstance").
 *
 * @param instanceIndex  the instance's index in cSpeechSys::mSpeechInstance
 * @param streamId  the cStreamSys stream id
 * @param section  the speech.inf section to read
 * @param memType  the memory type passed to the stream open
 * @param loadLangHead  nonzero to also load the language headers ("%slanghead.big")
 * @param reserved  stored in unk_008, which nothing reads (name ours; cSpeechSys_CreateInstance's callers pass -1)
 */
cSpeechInstance::cSpeechInstance(int instanceIndex, int streamId, int section, int memType, int loadLangHead,
                                 int reserved)
{
    cSpeechInstance* self = this;
    self->mIndex = instanceIndex;
    self->mStreamId = streamId;
    self->mReadyForSpeech = 1;
    self->unk_008 = reserved;
    self->mNumEventFiles = 0;
    self->mNumBanks = 0;
    self->unk_8C4 = 0;
    self->mHoldTime = 0;
    self->mPosition = 0;
    self->mUserInfo = 0;
    self->mRadius = 0;
    self->unk_00C[0] = 0;
    for (int i = 0; i < 4; i++) {
        self->mEventFile[i].mpData = 0;
        self->mEventFile[i].mOwned = 0;
    }
    cStreamSys& speechStreams = *cSpeechSys_instance;
    cStreamSys_STREAM_Create(&speechStreams, self->mStreamId, memType, 0, 0x20000);
    self->ReadConfig(instanceIndex, section, loadLangHead);
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", _$_15cSpeechInstance);
#ifdef SKIP_ASM
/**
 * Destroys a cSpeechInstance: its speech banks, event files and header data, then closes its stream.
 *
 * Destroys each speech bank (cSpeechBank::~cSpeechBank with 3) and subtracts their count (mNumBanks) from
 * cSpeechInstance::mNumTotalBanks; for each event file frees both header blocks (mHeaderBigData) and the separately
 * loaded event data; closes the stream (cStreamSys_STREAM_Destroy on cStreamSys). Deletes the object when bit 0 of
 * flags is set. cSpeechSys_Shutdown calls it with 3.
 */
cSpeechInstance::~cSpeechInstance()
{
    int i;
    for (i = 0; i < mNumBanks; i++) {
        delete mBanks[i];
    }
    cSpeechInstance::mNumTotalBanks -= mNumBanks;
    for (i = 0; i < mNumEventFiles; i++) {
        for (int j = 0; j < 2; j++) {
            if (mHeaderBigData[i][j] != 0) {
                MEM_free(mHeaderBigData[i][j]);
            }
        }
        if (mEventFile[i].mOwned != 0) {
            MEM_free(mEventFile[i].mpData);
            mEventFile[i].mOwned = 0;
            mEventFile[i].mpData = 0;
        }
    }
    cSpeechSys_instance->STREAM_Destroy(mStreamId);
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechInstance_Update);
#ifdef SKIP_ASM
extern "C" int cSpeechInstance_CanTakeSpeech(cSpeechInstance* p);
extern "C" void* SPCH_updateChannel(int channel);

/**
 * Per-frame update of one speech instance: lets the speech driver start or advance speech on channel i.
 *
 * When the stream can take speech (cSpeechInstance_CanTakeSpeech): with mReadyForSpeech set it calls
 * cSpeechSys_instance->PlayPendingDJLine() (virtual slot 4; cSSXAudio's plays the most urgent pending DJ line) and then
 * the driver's SPCH_startNextRequest(i), clearing mReadyForSpeech when that returns nonzero; with
 * mReadyForSpeech clear it calls SPCH_updateChannel(i) and sets mReadyForSpeech. When the stream is busy it sets
 * mReadyForSpeech. Called by cSpeechSys_Update for both instances.
 *
 * @param i  the instance's index (the speech driver channel)
 */
void cSpeechInstance::Update(int i)
{
    if (CanTakeSpeech() != 0) {
        if (mReadyForSpeech != 0) {
            cSpeechSys_instance->PlayPendingDJLine();
            if (SPCH_startNextRequest(i) != 0) {
                mReadyForSpeech = 0;
            }
        } else {
            SPCH_updateChannel(i);
            mReadyForSpeech = 1;
        }
    } else {
        mReadyForSpeech = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechInstance_StartNextSpeech);
#ifdef SKIP_ASM
/**
 * Starts the next speech on a channel (SPCH_startNextRequest) and clears the instance's mReadyForSpeech when that returns
 * nonzero.
 *
 * cSpeechSys_StartNextSpeech calls it on cSpeechSys's instance for the channel.
 *
 * @param channel  the speech driver channel
 * @return SPCH_startNextRequest's result
 */
int cSpeechInstance::StartNextSpeech(int channel)
{
    int result = SPCH_startNextRequest(channel);
    if (result != 0) {
        mReadyForSpeech = 0;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechInstance_LoadEventFile);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* FILE_loadz(const char* name, int flags);
extern "C" void* BIG_locate(void* big, char* name);

/**
 * Loads one speech event file set for a cSpeechInstance: a headers .big with its banks, or a plain events file.
 *
 * Loads name (FILE_loadz) into the next event-file pair (mHeaderBigData[mNumEventFiles][0] for headers, [1] for
 * language headers). For the headers .big it locates "<mBasePath>eventdat\events.evt" inside it (an optional "prefix|"
 * in the name sets the prefix), registers it with the speech driver (SPCH_registerBank(.., instIndex)) and returns false
 * when it is missing. Then every other entry of the .big becomes a speech bank (cSpeechInstance_AddBank with the entry's path
 * minus its 4-character extension, its short name and its data).
 *
 * When name cannot be loaded it falls back to the standalone events file (FILE_loadz of
 * "<mBasePath>eventdat\events.evt", marked owned) and registers that. Note: it overwrites the caller's name buffer with
 * the events path. Called by cSpeechInstance_ReadConfig.
 *
 * @param isHeaders  nonzero for "%sheaders.big", 0 for "%slanghead.big"
 * @param name  the file name (overwritten)
 * @param instIndex  the instance index passed to the speech driver
 * @param section  the speech.inf section (not used)
 * @return true when loaded, false when the events data is missing
 */
bool cSpeechInstance::LoadEventFile(int isHeaders, char* name, int instIndex, int section)
{
    char buf[0x60];
    char path[0x60];
    int off;
    int sel = 0;
    if (!isHeaders)
        sel++;
    mHeaderBigData[mNumEventFiles][sel] = FILE_loadz(name, 0);
    if (mHeaderBigData[mNumEventFiles][sel] != 0) {
        buf[0] = 0;
        if (isHeaders != 0) {
            sprintf(name, "%seventdat\\events.evt", mBasePath);
            char* entryName = name;
            int len = strlen(name);
            int i;
            for (i = 0; i < len; i++) {
                if (name[i] == '|') {
                    int n = i + 1;
                    entryName = name + n;
                    strncpy(buf, name, n);
                    buf[n] = 0;
                    break;
                }
            }
            mEventFile[mNumEventFiles].mpData =
                BIG_locate(mHeaderBigData[mNumEventFiles][sel], entryName);
            mEventFile[mNumEventFiles].mOwned = 0;
            if (mEventFile[mNumEventFiles].mpData == 0) {
                MEM_free(mHeaderBigData[mNumEventFiles][sel]);
                mHeaderBigData[mNumEventFiles][sel] = 0;
                return false;
            }
            SPCH_registerBank(mEventFile[mNumEventFiles].mpData, instIndex);
        } else {
            buf[1] = 0;
            buf[0] = '|';
        }
        int n = BIG_count((unsigned char*)mHeaderBigData[mNumEventFiles][sel]);
        for (int i = 0; i < n; i++) {
            char* nm = BIG_locateentryz((char*)mHeaderBigData[mNumEventFiles][sel], 0, i, &off, 0);
            char* entryData = (char*)mHeaderBigData[mNumEventFiles][sel] + off;
            if (entryData != mEventFile[mNumEventFiles].mpData) {
                sprintf(path, "%s%s", buf, nm);
                int len = strlen(path);
                path[len - 4] = 0;
                int j = len - 4;
                while (path[j] != '\\' && j >= 0)
                    j--;
                AddBank(path, path + j + 1, entryData);
            }
        }
    } else {
        sprintf(name, "%seventdat\\events.evt", mBasePath);
        mEventFile[mNumEventFiles].mpData = FILE_loadz(name, 0);
        if (mEventFile[mNumEventFiles].mpData == 0)
            return false;
        mEventFile[mNumEventFiles].mOwned = 1;
        SPCH_registerBank(mEventFile[mNumEventFiles].mpData, instIndex);
    }
    return true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechInstance_ReadConfig);
#ifdef SKIP_ASM
extern "C" void __10FileParserPCci(void* parser, void* src, int n);
extern "C" void _$_10FileParser(void* parser, int flags);
extern "C" int FileParser_FindPartialSection(void* parser, int file);
extern "C" void cSpeechInstance_AddBank(cSpeechInstance* self, const char* bankPath, const char* shortName, void* headerData);

/**
 * Reads a cSpeechInstance's speech.inf section (cSpeechInstance::configFilePath): its .big file, base paths and extra
 * banks.
 *
 * Parses the section whose name starts with a2 (FileParser_FindPartialSection). BIGFILE sets the stream's .big file
 * (cStreamSys_STREAM_SetBigFile on cStreamSys); each BASEPATH stores mBasePath, loads "<base>headers.big" (cSpeechInstance_LoadEventFile; stops at the
 * first failure), optionally "<base>langhead.big", and counts an event file (mNumEventFiles); BANK adds a speech bank
 * (cSpeechInstance_AddBank). Likely bug: the BANK branch reads the value into one buffer but builds the path from, and passes, an
 * uninitialised one (name). Called by the constructor cSpeechInstance::cSpeechInstance and by cSpeechSys_ReloadInstanceConfig.
 *
 * @param instanceIndex  the instance's index
 * @param section  the section to read
 * @param loadLangHead  nonzero to also load the language headers
 */
void cSpeechInstance::ReadConfig(int instanceIndex, int section, int loadLangHead)
{
    char parser[2064];
    char value[0x100];
    char bigFileName[0x40];
    char path[0x80];
    char name[0x60];
    __10FileParserPCci(parser, cSpeechInstance::configFilePath, 0x100);
    if (FileParser_FindPartialSection(parser, section) != 0)
    {
        ((FileParser*)parser)->SkipSectionNames();
        while (((FileParser*)parser)->IsEOF() == 0)
        {
            char* key = ((FileParser*)parser)->GetName();
            if (strcasecmp("BIGFILE", key) == 0)
            {
                ((FileParser*)parser)->AssignString("BIGFILE", bigFileName);
                cSpeechSys_instance->STREAM_SetBigFile(mStreamId, bigFileName);
            }
            if (strcasecmp("BASEPATH", key) == 0)
            {
                ((FileParser*)parser)->AssignString("BASEPATH", mBasePath);
                sprintf(value, "%sheaders.big", mBasePath);
                if (LoadEventFile(1, value, instanceIndex, section) == 0)
                    break;
                if (loadLangHead)
                {
                    sprintf(value, "%slanghead.big", mBasePath);
                    LoadEventFile(0, value, instanceIndex, section);
                }
                mNumEventFiles += 1;
            }
            if (strcasecmp("BANK", key) == 0)
            {
                ((FileParser*)parser)->AssignString("BANK", value);
                sprintf(path, "%s%s", mBasePath, name);
                AddBank(path, name, 0);
            }
        }
    }
    _$_10FileParser(parser, 2);
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechInstance_CanTakeSpeech);
#ifdef SKIP_ASM
/**
 * Returns whether a speech instance's stream can take a new speech: idle, or playing with under 500 left.
 *
 * Asks cStreamSys about the instance's stream (mStreamId): state 0 (cStreamSys_STREAM_Requests) gives 1; state 1 gives
 * 1 when cStreamSys_STREAM_Playing is nonzero and cStreamSys_STREAM_TimeRemaining is below 500; anything else 0.
 *
 * @return 1 or 0
 */
int cSpeechInstance::CanTakeSpeech()
{
    int state = cSpeechSys_instance->STREAM_Requests(mStreamId);
    if (state == 0) {
        return 1;
    }
    if (state != 1) {
        return 0;
    }
    if (cSpeechSys_instance->STREAM_Playing(mStreamId) == 0) {
        return 0;
    }
    int ok = (int)cSpeechSys_instance->STREAM_TimeRemaining(mStreamId) < 500;
    int canPlay = 0;
    if (ok) {
        canPlay = state;
    }
    return canPlay;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechInstance_Purge);
#ifdef SKIP_ASM
/**
 * Purges a speech instance's stream (cStreamSys_STREAM_Purge on cStreamSys with mStreamId).
 *
 * cSpeechSys_PurgeInstance calls it.
 *
 */
void cSpeechInstance::Purge()
{
    cSpeechSys_instance->STREAM_Purge(mStreamId);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechInstance_AddBank);
#ifdef SKIP_ASM
/**
 * Creates a speech bank (cSpeechBank_Create) and appends it to the instance's bank list when it loaded.
 *
 * On success increments the bank count (mNumBanks) and the global bank count cSpeechInstance::mNumTotalBanks. Called by
 * cSpeechInstance_LoadEventFile and cSpeechInstance_ReadConfig.
 *
 * @param bankPath  the bank path without extension
 * @param shortName  the short name
 * @param headerData  the header data, or 0 to load it
 */
void cSpeechInstance::AddBank(const char* bankPath, const char* shortName, void* headerData)
{
    mBanks[mNumBanks] = (cSpeechBank*)cSpeechBank_Create(bankPath, shortName, headerData);
    if (mBanks[mNumBanks] != 0) {
        mNumBanks++;
        cSpeechInstance::mNumTotalBanks++;
    }
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", SPCH_GetBankLanguage);
#ifdef SKIP_ASM
/**
 * Returns the language of a speech bank name from its suffix: _eng 1, _frn 2, _grm 3, _spn 4, otherwise 0.
 *
 * cSpeechInstance_PlayEvent uses it to pick the .big file from cSpeechSys::mBigFileName.
 *
 * @param name  the bank name
 * @return the language index (0 = the language-independent speech.big)
 */
extern "C" int SPCH_GetBankLanguage(const char* name)
{
    int lang = 0;
    int len = strlen(name);
    if (name[len - 4] == '_') {
        if (name[len - 3] == 'e' && name[len - 2] == 'n' && name[len - 1] == 'g') {
            lang = 1;
        } else if (name[len - 3] == 'f' && name[len - 2] == 'r' && name[len - 1] == 'n') {
            lang = 2;
        } else if (name[len - 3] == 'g' && name[len - 2] == 'r' && name[len - 1] == 'm') {
            lang = 3;
        } else if (name[len - 3] == 's' && name[len - 2] == 'p' && name[len - 1] == 'n') {
            lang = 4;
        }
    }
    return lang;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechInstance_PlayEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// A bank list (cSpeechInstance::cSpeechInstance ctor / cSpeechInstance::~cSpeechInstance dtor): its voices and up to 500 loaded streams.
extern "C" int cSpeechSys_ApplyRequest_c(void* sys, int a, int b) __asm__("cSpeechSys_ApplyRequest");


// A speech driver event (names ours, from use): cSpeechInstance_PlayEvent matches bankId against its banks' driver ids, passes
// fileOffset to cSpeechSys's play slot (cSSXAudio::PlayPositional's fileOffset) and requestKey to cSpeechSys_ApplyRequest.
struct sBmArgs_04D8 {
    int bankId;                // 0x0
    int fileOffset;            // 0x4
    char pad8[4];
    unsigned short requestKey; // 0xC
};

static inline cSpeechBank** at_04D8(cSpeechBank** base, int i)
{
    return base + i;
}

extern "C" int cSpeechInstance_PlayEvent_impl(cSpeechInstance* self, sBmArgs_04D8* a) __asm__("cSpeechInstance_PlayEvent");

/**
 * Plays a speech event on a cSpeechInstance: finds its bank, builds the stream file name and starts it.
 *
 * Finds the bank whose driver id is the event's bank (first by index, then by search); without one, or when no pending
 * request matches (cSpeechSys_ApplyRequest(instance index, event key)), returns -1. Builds "data/<mBigFileName[language]><bank
 * name>.dat" and gets a volume id from the virtual GetSpeechVolumeIdentifier.
 *
 * When the stream is busy, it starts the speech with the virtual PlayPositional (hold -1) and arms a monitor callback:
 * cSpeechSys_ApplyVolumeCallback after the stream's remaining time when cStreamSys_STREAM_Playing is set, else
 * cSpeechSys_PollStreamCallback every 200 ms, with the instance, the handle and the volume id. When it is idle it
 * applies the virtual UpdateSpeechVolume to the stream (cStreamSys_STREAM_SetVolControl) and starts the speech with
 * hold mHoldTime. Called by cSpeechSys_PlayEvent.
 *
 * @param speechEvent  the speech driver event (bankId, fileOffset, requestKey)
 * @return the speech handle from PlayPositional, or -1
 */
extern "C" int cSpeechInstance_PlayEvent_impl(cSpeechInstance* self, sBmArgs_04D8* speechEvent)
{
    int idx = -1;
    int i;
    if (self->mBanks[speechEvent->bankId]->HasBankId(speechEvent->bankId)) {
        idx = speechEvent->bankId;
    } else {
        for (i = 0; i < self->mNumBanks; i++) {
            if (self->mBanks[i]->HasBankId(speechEvent->bankId)) {
                idx = i;
            }
        }
    }
    if (idx >= 0 && cSpeechSys_ApplyRequest_c((char*)cSpeechSys_instance, self->mIndex, speechEvent->requestKey)) {
        cSpeechBank** slot = at_04D8(self->mBanks, idx);
        int lang = SPCH_GetBankLanguage((*slot)->mName);
        char buf[0x100];
        sprintf(buf, "%s%s%s.dat", "data/", (char*)&cSpeechSys_instance->mBigFileName[0] + lang * 20, (*slot)->mName);
        cSpeechSys* speechSys = cSpeechSys_instance;
        int volumeId = speechSys->GetSpeechVolumeIdentifier(self->mIndex, (*slot)->mShortName);
        cSpeechSys* speechBase;
        int remainingMs = (int)cSpeechSys_instance->STREAM_TimeRemaining(self->mStreamId);
        int playHandle;
        if (cSpeechSys_instance->STREAM_Requests(self->mStreamId) != 0) {
            if (cSpeechSys_instance->STREAM_Playing(self->mStreamId) != 0) {
                speechBase = cSpeechSys_instance;
                playHandle = speechBase->PlayPositional(self->mStreamId, buf, speechEvent->fileOffset, self->mPosition,
                        -1, self->mUserInfo, self->mRadius, self->mIsHuman, self->mViewport);
                if (playHandle >= 0) {
                    cBankMonitor& speechMonitor = *cSpeechSys_instance;
                    speechMonitor.MONITOR_Create(remainingMs, &cSpeechSys::ApplyVolumeCallback, self, playHandle,
                                                 volumeId, 0, 0);
                }
                return playHandle;
            }
            speechBase = cSpeechSys_instance;
            playHandle = speechBase->PlayPositional(self->mStreamId, buf, speechEvent->fileOffset, self->mPosition, -1,
                    self->mUserInfo, self->mRadius, self->mIsHuman, self->mViewport);
            if (playHandle >= 0) {
                cBankMonitor& speechMonitor = *cSpeechSys_instance;
                speechMonitor.MONITOR_Create(200, &cSpeechSys::PollStreamCallback, self, playHandle, volumeId, 0, 0);
            }
            return playHandle;
        }
        speechBase = cSpeechSys_instance;
        float* w = speechBase->UpdateSpeechVolume(self->mIndex, volumeId, self->mUserInfo);
        if (w != 0) {
            cStreamSys& speechStreams = *cSpeechSys_instance;
            speechStreams.STREAM_SetVolControl(self->mStreamId, w);
        }
        cSpeechSys* speechSystem = cSpeechSys_instance;
        return speechSystem->PlayPositional(self->mStreamId, buf, speechEvent->fileOffset, self->mPosition,
                self->mHoldTime, self->mUserInfo, self->mRadius, self->mIsHuman, self->mViewport);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechInstance_IsPlaying);
#ifdef SKIP_ASM
/**
 * Returns whether the speech instance's stream (mStreamId) is playing (cStreamSys_STREAM_Playing).
 *
 * @return true while the stream plays
 */
bool cSpeechInstance::IsPlaying()
{
    return cSpeechSys_instance->STREAM_Playing(mStreamId);
}
#endif
//100%
INCLUDE_ASM("sound/speechsys", func_002B07E8);
#ifdef SKIP_ASM
/**
 * Sets a speech instance's unk_8C4.
 *
 * Called by func_002B0FE8.
 *
 * @param speechInstance  the cSpeechInstance
 * @param value  the value
 */
extern "C" void func_002B07E8(cSpeechInstance* speechInstance, int value) {
    speechInstance->unk_8C4 = value;
}
#endif
//100%
INCLUDE_ASM("sound/speechsys", cSpeechInstance_SetHoldTime);
#ifdef SKIP_ASM
/**
 * Sets a speech instance's mHoldTime (the hold cSpeechInstance_PlayEvent passes when it starts speech on an idle stream).
 *
 * Called by cSpeechSys_SetHoldTime.
 *
 * @param holdValue  the value
 */
void cSpeechInstance::SetHoldTime(int holdValue)
{
    mHoldTime = holdValue;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_cSpeechSys);
#ifdef SKIP_ASM
extern "C" void* cBankManager_cBankManager(void* self, int embedded, int count, int heap);
extern "C" void* cStreamSys_cStreamSys(void* self, int inchrg, int banks, int count, int heap);
extern "C" void cSpeechSys_ClearRequests(cSpeechSys* self);

struct sName17_07F8 { char s[17]; };
struct sName18_07F8 { char s[18]; } __attribute__((aligned(2)));
extern const sName17_07F8 str_audio_speech_big;
extern const sName18_07F8 str_audio_english_big;
extern const sName17_07F8 str_audio_french_big;
extern const sName17_07F8 str_audio_german_big;
extern const sName18_07F8 str_audio_spanish_big;

struct sBmonVEntry07F8 {
    short delta;
    short index;
    void* fn;
};
struct sBmonVtblA07F8 {
    sBmonVEntry07F8 e[4];
} __attribute__((aligned(8)));
struct sBmonVtblB07F8 {
    sBmonVEntry07F8 e[7];
} __attribute__((aligned(8)));
// The unit declares these vtables later with its own types; bind views by asm label.
extern const sBmonVtblA07F8 cSpeechSys_cSoundSys_vtbl_07F8 __asm__("cSpeechSys_cSoundSys_vtbl");
extern const sBmonVtblB07F8 cSpeechSys_cBankManager_vtbl_07F8 __asm__("cSpeechSys_cBankManager_vtbl");

// The shared virtual bases of a cSpeechSys or cMusicSys as their hand-written constructors reach them (g++ 2.95's
// layout): the virtual-base pointer to cStreamSys at +0x0, cStreamSys's to cBankManager at +0x0 of it, and the
// cBankMonitor base's to cSoundSys at +0x1D8 of the cBankManager.
#define SND_STREAMSYS(sys) (*(cStreamSys**)(sys))
#define SND_BANKMANAGER(sys) (*(cBankManager**)SND_STREAMSYS(sys))
#define SND_SOUNDSYS(sys) (*(cSoundSys**)((char*)SND_BANKMANAGER(sys) + 0x1D8))

#if RETAIL_VTABLES
/**
 * Constructs the speech system.
 *
 * When @p inchrg is set it builds the virtual bases first (the complete object): cSoundSys at +0x1C0, cBankManager at
 * +0x1C8 and cStreamSys at +0xC98. Installs the cSpeechSys vtables (cSpeechSys_vtbl at its vptr,
 * cSpeechSys_cSoundSys_vtbl / cSpeechSys_cBankManager_vtbl
 * in the virtual bases, adjusted on the stack when not in charge), sets mCallbackInstance -1, clears mpBankMem and
 * mCallback, stores itself in cSpeechSys_instance, allocates the two-entry mSpeechInstance array (both empty), clears the
 * request table (cSpeechSys_ClearRequests) and copies the five speech .big file names into mBigFileName.
 *
 * @param inchrg  g++ in-charge flag: nonzero when the virtual bases are built here (the complete object)
 * @param maxBanks  maximum number of banks (On Tour MaxBanks of the cStreamSys / cBankManager constructors)
 * @param maxStreams  maximum number of streams (On Tour MaxStreams of the cStreamSys constructor)
 * @param heap  audio mode (On Tour eSOUNDDEF_MODE audioMode), passed to the base constructors
 * @return @p self
 */
// PORT: g++ 2.95 constructor of a class with virtual bases (stack vtable this-adjust fix-ups written out by hand).
extern "C" char* cSpeechSys_cSpeechSys(cSpeechSys* self, int inchrg, int maxBanks, int maxStreams, int heap)
{
    if (inchrg) {
        // the complete object: the shared virtual bases follow the 0x1C0-byte non-virtual part (cSoundSys, then
        // cBankManager at +0x1C8 and cStreamSys at +0xC98), each one pointed at through a g++ 2.95 virtual-base pointer
        char* complete = (char*)self;
        cSoundSys* vb = (cSoundSys*)(complete + 0x1C0);
        cStreamSys* vb2 = (cStreamSys*)(complete + 0xC98);
        *(cBankManager**)(complete + 0xC98) = (cBankManager*)(complete + 0x1C8);
        SND_STREAMSYS(self) = vb2;
        *(cSoundSys**)(complete + 0x1C8 + 0x1D8) = vb;
        cSoundSys_cSoundSys(vb, heap);
        cBankManager_cBankManager(*(cBankManager**)(complete + 0xC98), 0, maxBanks, heap);
        cStreamSys_cStreamSys(SND_STREAMSYS(self), 0, maxBanks, maxStreams, heap);
    }
    VPTR_OF(cSoundSys, SND_SOUNDSYS(self)) = (void**)&cSpeechSys_cSoundSys_vtbl_07F8;
    VPTR_AT(SND_BANKMANAGER(self), BANKMANAGER_MONITOR_VPTR) = cBankMonitor_vtbl;
    VPTR_AT(SND_BANKMANAGER(self), BANKMANAGER_VPTR) = (void**)&cSpeechSys_cBankManager_vtbl_07F8;
    if (inchrg == 0) {
        sBmonVtblA07F8 soundSysVtbl = cSpeechSys_cSoundSys_vtbl_07F8;
        VPTR_OF(cSoundSys, SND_SOUNDSYS(self)) = (void**)&soundSysVtbl;
        char* base1 = (char*)SND_SOUNDSYS(self) - 0x1C0;
        int soundSysAdjust = ((char*)self) - base1;
        soundSysVtbl.e[1].delta = cSpeechSys_cSoundSys_vtbl_07F8.e[1].delta + soundSysAdjust;
        sBmonVtblB07F8 bankMgrVtbl = cSpeechSys_cBankManager_vtbl_07F8;
        VPTR_AT(SND_BANKMANAGER(self), BANKMANAGER_VPTR) = (void**)&bankMgrVtbl;
        char* base2 = (char*)SND_BANKMANAGER(self) - 0x1C8;
        int bankMgrAdjust = ((char*)self) - base2;
        bankMgrVtbl.e[1].delta = cSpeechSys_cBankManager_vtbl_07F8.e[1].delta + bankMgrAdjust;
    }
    VPTR_AT(self, SPEECHSYS_VPTR) = cSpeechSys_vtbl;
    self->mCallbackInstance = -1;
    self->mpBankMem = 0;
    self->mCallback = 0;
    cSpeechSys_instance = (cSpeechSys*)(self);
    self->mSpeechInstance = new ("mSpeechInstance", 0, 0) cSpeechInstance*[2];
    for (int i = 0; i < 2; i++)
        (self->mSpeechInstance)[i] = 0;
    self->ClearRequests();
    *(sName17_07F8*)&self->mBigFileName[0] = str_audio_speech_big;
    *(sName18_07F8*)&self->mBigFileName[1] = str_audio_english_big;
    *(sName17_07F8*)&self->mBigFileName[2] = str_audio_french_big;
    *(sName17_07F8*)&self->mBigFileName[3] = str_audio_german_big;
    *(sName18_07F8*)&self->mBigFileName[4] = str_audio_spanish_big;
    return ((char*)self);
}
#else
/**
 * Constructs the speech system.
 *
 * In a complete cSpeechSys it first constructs the shared virtual bases (cSoundSys, cBankManager, cStreamSys). Sets
 * mCallbackInstance -1, clears mpBankMem and mCallback, stores itself in cSpeechSys_instance, allocates the two-entry
 * mSpeechInstance array (both empty), clears the request table (ClearRequests) and copies the five speech .big file
 * names into mBigFileName.
 *
 * @param maxBanks  maximum number of banks (On Tour MaxBanks of the cStreamSys / cBankManager constructors)
 * @param maxStreams  maximum number of streams (On Tour MaxStreams of the cStreamSys constructor)
 * @param audioMode  audio mode (On Tour eSOUNDDEF_MODE audioMode), passed to the base constructors
 */
cSpeechSys::cSpeechSys(int maxBanks, int maxStreams, int audioMode)
    : cSoundSys(audioMode), cBankManager(maxBanks, audioMode), cStreamSys(maxBanks, maxStreams, audioMode)
{
    mCallbackInstance = -1;
    mpBankMem = 0;
    mCallback = 0;
    cSpeechSys_instance = this;
    mSpeechInstance = new ("mSpeechInstance", 0, 0) cSpeechInstance*[2];
    for (int i = 0; i < 2; i++)
        mSpeechInstance[i] = 0;
    ClearRequests();
    strcpy(mBigFileName[0], str_audio_speech_big.s);
    strcpy(mBigFileName[1], str_audio_english_big.s);
    strcpy(mBigFileName[2], str_audio_french_big.s);
    strcpy(mBigFileName[3], str_audio_german_big.s);
    strcpy(mBigFileName[4], str_audio_spanish_big.s);
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("sound/speechsys", _$_10cSpeechSys);
#ifdef SKIP_ASM
/**
 * Destroys the speech system.
 *
 * Frees the mSpeechInstance array (the instances themselves are destroyed by cSpeechSys_Shutdown) and clears
 * cSpeechSys_instance; g++ 2.95 re-installs the cSpeechSys vtables first and destroys the shared virtual bases
 * (cStreamSys, cBankManager, cSoundSys) of a complete object after.
 */
cSpeechSys::~cSpeechSys()
{
    if (mSpeechInstance != 0) {
        cMemMan_free(mSpeechInstance);
    }
    cSpeechSys_instance = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_Update);
#ifdef SKIP_ASM
extern "C" void cSpeechSys_AgeRequests(cSpeechSys*);

/**
 * Per-frame speech update: runs cSpeechInstance_Update on both speech instances, then ages the pending requests.
 *
 * The request timers count down in cSpeechSys_AgeRequests. Called by the audio system's update on gSSXAudio + 0x5560.
 */
void cSpeechSys::Update()
{
    for (int i = 0; i < 2; i++) {
        cSpeechInstance* instance = mSpeechInstance[i];
        if (instance != 0) {
            instance->Update(i);
        }
    }
    AgeRequests();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", SPCH_Init);
#ifdef SKIP_ASM
// cSoundSys::SndRand() is a member function: this caller passes the shared cSoundSys as its this pointer.
extern "C" void SPCH_initDriver(void* fn, int seed, int buf);
extern char str_SPCH_Init_rNum_pct_d[];
extern char str_bank_mem[];

/**
 * Sets up the speech system's memory and callbacks.
 *
 * Allocates a 0x5622-byte buffer (SPCH_getBufferSize) and prints "SPCH_Init: rNum=%d". It passes SPCH_StartSpeechCallback, a
 * random number (cSoundSys_SndRand on the shared cSoundSys, BankMonitor.mpVSoundSys) and the buffer to SPCH_initDriver.
 * It then sizes a "bank mem" block for 500 (SPCH_getTableListSize), allocates it into mpBankMem and hands it to SPCH_initTableList.
 * The callees are unknown.
 */
extern "C" void SPCH_Init(cSpeechSys* self)
{
    int buf = SPCH_getBufferSize(22050, 0x10, 1);
    cSoundSys& soundSys = *self;
    int seed = soundSys.SndRand();
    bxLogPrint(str_SPCH_Init_rNum_pct_d, seed);
    SPCH_initDriver((void*)SPCH_StartSpeechCallback, seed, buf);
    int n = SPCH_getTableListSize(500);
    void* workMem = MEM_alloc(str_bank_mem, n, 0);
    self->mpBankMem = workMem;
    SPCH_initTableList(500, (int*)workMem);
    *(void**)((char*)SPCH_getCallbackBlock() + 0x8) = (void*)TIMER_gettick;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_Shutdown);
#ifdef SKIP_ASM
/**
 * Shuts the speech system down: destroys both speech instances and frees the speech bank buffer.
 *
 * Destroys each instance (cSpeechInstance::~cSpeechInstance with 3) and clears its slot, calls the driver's SPCH_shutdown and MEM_free()s
 * mpBankMem, clearing it. Called by the audio system's shutdown.
 */
void cSpeechSys::Shutdown()
{
    for (int i = 0; i < 2; i++) {
        void* instance = mSpeechInstance[i];
        delete (cSpeechInstance*)instance;
        mSpeechInstance[i] = 0;
    }
    SPCH_shutdown();
    MEM_free(mpBankMem);
    mpBankMem = 0;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_CanTakeSpeech);
#ifdef SKIP_ASM
/**
 * Returns whether speech instance i can take a new speech (cSpeechInstance_CanTakeSpeech), or 0 when it does not exist.
 *
 * The script engine checks it for instance 0 before running the playing NIS list's scripts.
 *
 * @param i  the instance index (0 or 1)
 * @return 1 or 0
 */
int cSpeechSys::CanTakeSpeech(int i)
{
    cSpeechInstance* instance = mSpeechInstance[i];
    if (instance != 0) {
        return instance->CanTakeSpeech();
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_CreateInstance);
#ifdef SKIP_ASM
/**
 * Creates speech instance i: cMemMan_alloc(0x904, "SpeechInstance") constructed by cSpeechInstance::cSpeechInstance.
 *
 * Stores it in mSpeechInstance[i]. The audio system creates instance 0 for section "CHAR".
 *
 * @param i  the instance index
 * @param streamId  the cStreamSys stream id
 * @param section  the speech.inf section
 * @param memType  the memory type for the stream
 * @param loadLangHead  nonzero to load the language headers
 * @param reserved  stored in the instance's unk_008, which nothing reads (name ours; both callers pass -1)
 */
void cSpeechSys::CreateInstance(int i, int streamId, int section, int memType, int loadLangHead, int reserved)
{
    mSpeechInstance[i] =
        new ("SpeechInstance", 0, 0) cSpeechInstance(i, streamId, section, memType, loadLangHead, reserved);
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_ReloadInstanceConfig);
#ifdef SKIP_ASM
/**
 * Re-reads speech.inf section section for speech instance i (cSpeechInstance_ReadConfig without language headers).
 *
 * @param i  the instance index
 * @param section  the section to read
 */
void cSpeechSys::ReloadInstanceConfig(int i, int section)
{
    cSpeechInstance* instance = mSpeechInstance[i];
    if (instance != 0) {
        instance->ReadConfig(i, section, 0);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_PlayEvent);
#ifdef SKIP_ASM
extern "C" int cSpeechInstance_PlayEvent(void* p, int a1);

/**
 * Plays a speech event on the first speech instance that accepts it and calls mCallback for that instance.
 *
 * Tries instance 0 then 1 with cSpeechInstance_PlayEvent; on success, when mCallbackInstance is that instance, calls mCallback with
 * the handle. Reached from the speech driver through SPCH_StartSpeechCallback.
 *
 * @param playArgs  the speech driver event
 * @return the speech handle, or -1
 */
int cSpeechSys::PlayEvent(int playArgs)
{
    for (int i = 0; i < 2; i++) {
        void* instance = mSpeechInstance[i];
        if (instance != 0) {
            int handle = cSpeechInstance_PlayEvent(instance, playArgs);
            if (handle >= 0) {
                if (mCallbackInstance == i) {
                    (mCallback)(handle);
                }
                PC_HOOK(speech_play, i, playArgs, handle); // PC: a monster trick's speech (pc/monstertricks.cpp)
                return handle;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", func_002B0FE8);
#ifdef SKIP_ASM
/**
 * Sets speech instance i's unk_8C4 (func_002B07E8) when it exists.
 *
 * @param i  the instance index
 * @param value  the value
 */
void cSpeechSys::func_002B0FE8(int i, int value)
{
    void* instance = mSpeechInstance[i];
    if (instance != 0) {
        func_002B07E8((cSpeechInstance*)instance, value);
    }
}
#endif
//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_SetHoldTime);
#ifdef SKIP_ASM
/**
 * Sets speech instance i's mHoldTime (cSpeechInstance_SetHoldTime), the hold used on an idle stream, when it exists.
 *
 * @param i  the instance index
 * @param holdValue  the value
 */
void cSpeechSys::SetHoldTime(int i, int holdValue)
{
    cSpeechInstance* instance = mSpeechInstance[i];
    if (instance != 0) {
        instance->SetHoldTime(holdValue);
    }
}
#endif
//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_TriggerSpeech);
#ifdef SKIP_ASM
/**
 * Triggers the speech driver on channel idx with one-shot settings, then clears them.
 *
 * Sets the instance's mPosition = a2, mRadius = v (only when v > 0) and mUserInfo = a4, arms mCallback for idx when
 * callback is nonzero, and calls the driver's SPCH_updateChannel(idx), which can start speech (SPCH_StartSpeechCallback ->
 * cSpeechSys_PlayEvent). Afterwards mCallback / mCallbackInstance and the three fields are cleared.
 *
 * @param idx  the instance index (driver channel)
 * @param playArg  mPosition for this trigger (passed to the play slot)
 * @param callback  function to call with the started handle, or 0
 * @param volumeArg  mUserInfo for this trigger
 * @param floatArg  mRadius for this trigger, when > 0
 */
void cSpeechSys::TriggerSpeech(int idx, int playArg, void (*callback)(int), int volumeArg, float floatArg)
{
    cSpeechInstance** chans = mSpeechInstance;
    if (chans[idx] != 0) {
        chans[idx]->mPosition = playArg;
        if (floatArg > 0.0f) {
            mSpeechInstance[idx]->mRadius = floatArg;
        }
        mSpeechInstance[idx]->mUserInfo = volumeArg;
        if (callback != 0) {
            mCallback = callback;
            mCallbackInstance = idx;
        }
        SPCH_updateChannel(idx);
        mCallbackInstance = -1;
        mCallback = 0;
        mSpeechInstance[idx]->mRadius = 0.0f;
        mSpeechInstance[idx]->mPosition = 0;
        mSpeechInstance[idx]->mUserInfo = 0;
    }
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_FlushChannel);
#ifdef SKIP_ASM
/**
 * Flushes speech channel idx: triggers the driver four times (cSpeechSys_TriggerSpeech with zeros) while
 * cSpeechSys::flushingFlag is set.
 *
 * With cSpeechSys::flushingFlag set the start callback SPCH_StartSpeechCallback refuses to play, so queued events are
 * consumed without sound.
 *
 * @param idx  the instance index
 */
void cSpeechSys::FlushChannel(int idx)
{
    if (mSpeechInstance[idx] != 0) {
        int i = 3;
        cSpeechSys::flushingFlag = 1;
        do {
            TriggerSpeech(idx, 0, 0, 0, 0.0f);
            i--;
        } while (i >= 0);
        cSpeechSys::flushingFlag = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_PurgeInstance);
#ifdef SKIP_ASM
/**
 * Purges speech instance i's stream (cSpeechInstance_Purge) when the instance exists.
 *
 * The audio system calls it with 0 before music changes and when it purges.
 *
 * @param i  the instance index
 */
void cSpeechSys::PurgeInstance(int i)
{
    cSpeechInstance* instance = mSpeechInstance[i];
    if (instance != 0) {
        instance->Purge();
    }
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_IsPlaying);
#ifdef SKIP_ASM
/**
 * Returns cStreamSys cStreamSys_STREAM_Playing for speech instance i's stream (through cSpeechInstance_IsPlaying), or 0
 * without an instance.
 *
 * @param i  the instance index
 * @return the stream query's result, or 0
 */
int cSpeechSys::IsPlaying(int i)
{
    cSpeechInstance* instance = mSpeechInstance[i];
    if (instance != 0) {
        return instance->IsPlaying();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_GetStreamId);
#ifdef SKIP_ASM
/**
 * Returns speech instance i's stream id (mStreamId), or -1 when the instance does not exist.
 *
 * @param i  the instance index
 * @return the stream id, or -1
 */
int cSpeechSys::GetStreamId(int i)
{
    cSpeechInstance* instance = (cSpeechInstance*)(mSpeechInstance)[i];
    if (((void*)instance) != 0) {
        return instance->mStreamId;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_ReleaseHoldCallback);
#ifdef SKIP_ASM
/**
 * Ends a speech monitor callback: cStreamSys::STREAM_ReleaseHoldCallback on the speech system's cStreamSys. Called by
 * cSpeechSys_ApplyVolumeCallback.
 *
 * @param msg  the monitor instance
 * @return STREAM_ReleaseHoldCallback's result
 */
int cSpeechSys::ReleaseHoldCallback(cMonitorInstance* msg)
{
    return static_cast<cStreamSys*>(this)->STREAM_ReleaseHoldCallback(msg);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_ApplyVolumeCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback after a speech started on a busy stream: applies its volume once the speech is current.
 *
 * msg is the cMonitorInstance (mPtr = the speech instance, mData1 = the speech handle, mData2 = the volume id). When
 * the instance's stream is not playing that handle yet (cStreamSys_STREAM_GetCurrActiveSampleHandle) it re-arms
 * cSpeechSys_PollStreamCallback in 200 ms and returns 1. Otherwise, for a volume id other than -1, it calls the virtual
 * UpdateSpeechVolume and stores a nonzero result in the stream (cStreamSys_STREAM_SetVolControl), then ends through
 * cSpeechSys_ReleaseHoldCallback. Armed by cSpeechInstance_PlayEvent.
 *
 * @param msg  the cMonitorInstance
 * @return 1 when re-armed, else cSpeechSys_ReleaseHoldCallback's result
 */
int cSpeechSys::ApplyVolumeCallback(cMonitorInstance* msg)
{
    cSpeechInstance* ent = (cSpeechInstance*)msg->mPtr;
    int channel = cSpeechSys_instance->GetStreamId(ent->mIndex);
    if (STREAM_GetCurrActiveSampleHandle(channel) != msg->mData1) {
        cBankMonitor& speechMonitor = *cSpeechSys_instance;
        speechMonitor.MONITOR_Create(200, &cSpeechSys::PollStreamCallback, msg->mPtr, msg->mData1, msg->mData2, 0, 0);
        return 1;
    }
    int slot = msg->mData2;
    if (slot != -1) {
        float* speechVolume = UpdateSpeechVolume(ent->mIndex, slot, ent->mUserInfo);
        if (speechVolume != 0) {
            STREAM_SetVolControl(ent->mStreamId, speechVolume);
        }
    }
    return ReleaseHoldCallback(msg);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/speechsys", cSpeechSys_PollStreamCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback polling a busy speech stream until the queued speech can be handled by cSpeechSys_ApplyVolumeCallback.
 *
 * msg is the cMonitorInstance (mPtr = the speech instance, mData1 / mData2 = handle and volume id). While the stream
 * state (cStreamSys_STREAM_Requests) is above 1: if cStreamSys_STREAM_Playing is set it arms
 * cSpeechSys_ApplyVolumeCallback after the remaining time (cStreamSys_STREAM_TimeRemaining) and returns 1; if the
 * stream is not playing the handle yet it returns 0 (poll again); otherwise it hands over to
 * cSpeechSys_ApplyVolumeCallback. Armed by cSpeechInstance_PlayEvent and cSpeechSys_ApplyVolumeCallback.
 *
 * @param msg  the cMonitorInstance
 * @return 1 when re-armed, 0 to keep polling, else cSpeechSys_ApplyVolumeCallback's result
 */
int cSpeechSys::PollStreamCallback(cMonitorInstance* msg)
{
    cSpeechInstance* ent = (cSpeechInstance*)((char*)msg->mPtr);
    if (STREAM_Requests(ent->mStreamId) - 1 > 0) {
        if (STREAM_Playing(ent->mStreamId) != 0) {
            float remainingMs = STREAM_TimeRemaining(ent->mStreamId);
            cBankMonitor& speechMonitor = *cSpeechSys_instance;
            speechMonitor.MONITOR_Create((int)remainingMs, &cSpeechSys::ApplyVolumeCallback, ent, msg->mData1,
                                         msg->mData2, 0, 0);
            return 1;
        }
        int channel = cSpeechSys_instance->GetStreamId(ent->mIndex);
        if (STREAM_GetCurrActiveSampleHandle(channel) != msg->mData1) {
            return 0;
        }
        return ApplyVolumeCallback(msg);
    }
    return ApplyVolumeCallback(msg);
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_ClearRequests);
#ifdef SKIP_ASM
/**
 * Clears all ten pending speech requests (mRequest[i].used = 0).
 *
 * cSpeechSys_cSpeechSys calls it.
 */
void cSpeechSys::ClearRequests()
{
    for (int i = 9; i >= 0; i--) {
        ((&mRequest[0]))[i].used = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_AddRequest);
#ifdef SKIP_ASM
// AddRequest's free-entry index before it has found one (name ours).
enum { kNoFreeRequest = -1 };

/**
 * Adds a pending speech request, or refreshes a matching one; requests expire after 180 frames.
 *
 * A used request with the same instance and id is refreshed (timer 180) only when refresh is set; otherwise the call
 * fails. A new request goes into the first free entry of mRequest (instance, id, object, identity, the float and the
 * callback). The audio system calls it before triggering character speech.
 *
 * @param instIndex  the speech instance index
 * @param requestId  the request id
 * @param object  the object (a rider) the speech is for
 * @param identity  its identity
 * @param callback  function stored in the request, or 0
 * @param refresh  nonzero to refresh an existing request
 * @param requestValue  a float stored in the request
 * @return true when added or refreshed, false otherwise
 */
bool cSpeechSys::AddRequest(int instIndex, int requestId, cRider* object, int identity, void (*callback)(int),
                            int refresh, float requestValue)
{
    int freeIdx = kNoFreeRequest;
    int i;
    // PC: online, the PA's lines left out on the backcountry, in a Marathon and while spectating (pc/net/announcer.cpp)
    if (PC_HOOK_HANDLED(speech_request, this, instIndex, requestId, identity))
        return false;
    for (i = 0; i < 10; i++) {
        if (mRequest[i].used != 0) {
            if (mRequest[i].instance == instIndex && mRequest[i].id == requestId) {
                if (refresh == 0) {
                    return false;
                }
                mRequest[i].timer = 180;
                return true;
            }
        } else {
            if (freeIdx == kNoFreeRequest) {
                freeIdx = i;
            }
        }
    }
    if (freeIdx == kNoFreeRequest) {
        return false;
    }
    mRequest[freeIdx].used = 1;
    mRequest[freeIdx].timer = 180;
    mRequest[freeIdx].instance = instIndex;
    mRequest[freeIdx].id = requestId;
    mRequest[freeIdx].object = object;
    mRequest[freeIdx].userInfo = identity;
    mRequest[freeIdx].radius = requestValue;
    mRequest[freeIdx].callback = callback;
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_ApplyRequest);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
class cBMVoice_1520 {
public:
    // vptr at 0; slot N at vtable offset N*8
    virtual int v01();
    // slots 2-8: [P] the preview's cRider vtable names (ai/rider.h kRiderVt_*)
    virtual int getVelocity();
    virtual int isIntersecting();
    virtual int applyBoost();
    virtual int getPosition();
    virtual int getTransform();
    virtual int getAIIndex();
    virtual int isHuman();
};

struct sBMObj_1520 {
    char pad[0x6C0];
    char voice[4];          // 0x6C0, a cBMVoice_1520
    char pad6C4[0x870 - 0x6C4];
    int z;                  // 0x870
};

/**
 * Applies the pending speech request matching (id, key) to its speech instance; returns whether one matched.
 *
 * Reads two values from the request object's sub-object at +0x6C0 (its virtual slots 5 and 8, getPosition and
 * isHuman) and its +0x870 (mViewIndex; -1 without an object) into the instance's mPosition, mIsHuman and mViewport,
 * and copies the request's float and word into mRadius and mUserInfo. A request callback arms mCallback for that
 * instance; otherwise mCallback is cleared. Called by cSpeechInstance_PlayEvent.
 *
 * @param id  the speech instance index
 * @param key  the request id
 * @return true when a request matched, else false
 */
bool cSpeechSys::ApplyRequest(int id, int key)
{
    for (int j = 0; j < 10; j++) {
        if (mRequest[j].used != 0 && mRequest[j].instance == id && mRequest[j].id == key) {
            int slotFiveValue = 0;
            int slotEightValue = 0;
            int z = -1;
            if (mRequest[j].object != 0) {
#if RETAIL_VTABLES
                slotFiveValue = ((cBMVoice_1520*)((sBMObj_1520*)mRequest[j].object)->voice)->getPosition();
                slotEightValue = ((cBMVoice_1520*)((sBMObj_1520*)mRequest[j].object)->voice)->isHuman();
                z = ((sBMObj_1520*)mRequest[j].object)->z;
#else
                cRider* rider = mRequest[j].object;
                slotFiveValue = (int)rider->getPosition();
                slotEightValue = rider->isHuman();
                z = rider->mViewIndex;
#endif /* RETAIL_VTABLES */
            }
            mSpeechInstance[id]->mPosition = slotFiveValue;
            mSpeechInstance[id]->mIsHuman = slotEightValue;
            mSpeechInstance[id]->mViewport = z;
            mSpeechInstance[id]->mRadius = mRequest[j].radius;
            mSpeechInstance[id]->mUserInfo = mRequest[j].userInfo;
            void (*callback)(int) = mRequest[j].callback;
            if (callback != 0) {
                mCallback = callback;
                mCallbackInstance = id;
            } else {
                mCallback = 0;
                mCallbackInstance = -1;
            }
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_RemoveRequest);
#ifdef SKIP_ASM
struct sSlot16A0 {
    int active;     // 0x0
    int pad4;
    int idx;        // 0x8
    int key;        // 0xC
    char pad[0x10];
};

/**
 * Drops the pending speech request (idx, key) and clears mCallback and the instance's per-speech fields.
 *
 * For each used matching entry: mCallback = 0, mCallbackInstance = -1, the instance's mRadius, mPosition and
 * mUserInfo = 0, and the entry is freed.
 *
 * @param idx  the speech instance index
 * @param key  the request id
 */
void cSpeechSys::RemoveRequest(int idx, int key)
{
    sSlot16A0* slots = (sSlot16A0*)&mRequest;
    for (int i = 0; i < 10; i++) {
        if (slots[i].active != 0 && slots[i].idx == idx && slots[i].key == key) {
            mCallback = 0;
            mCallbackInstance = -1;
            mSpeechInstance[idx]->mRadius = 0.0f;
            mSpeechInstance[idx]->mPosition = 0;
            mSpeechInstance[idx]->mUserInfo = 0;
            slots[i].active = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_AgeRequests);
#ifdef SKIP_ASM
/**
 * Ages the pending speech requests: decrements each used timer and frees the request when it reaches 0.
 *
 * Called every frame by cSpeechSys_Update.
 */
void cSpeechSys::AgeRequests()
{
    for (int i = 0; i < 10; i++) {
        if (mRequest[i].used != 0) {
            if (--mRequest[i].timer <= 0) {
                mRequest[i].used = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/speechsys", cSpeechSys_StartNextSpeech__FPvi);
#ifdef SKIP_ASM
/**
 * Starts the next speech on a channel through its speech instance (cSpeechInstance_StartNextSpeech on mSpeechInstance[channel]).
 *
 * The audio system calls it with 0 after a music change.
 *
 * @param channel  the instance index / driver channel
 * @return cSpeechInstance_StartNextSpeech's result
 */
int cSpeechSys::StartNextSpeech(int channel)
{
    // a1 also stays in $5 as cSpeechInstance_StartNextSpeech's second argument
    return mSpeechInstance[channel]->StartNextSpeech(channel);
}
#endif
