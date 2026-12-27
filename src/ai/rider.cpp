#include "pc_hook.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "be/beintnewrace.h"
#include "ai/riderhandler.h"
#include "vtable.h"
#include "sound/ssxaudio.h"
#include "bx/math3d.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "wscript/wscriptman.h"
#include "main/game.h"
#include "main/updaterate.h"
#include "main/ssxapp.h"
#include "object/being.h"
#include "units.h"
#include "ai/ai.h"
#include "be/be.h"
#include "be/beintstat.h"
#include "main/gamemode.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "fe/ovstatehud.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "vu0prog.h"
#include "ai/controlcmd.h"
#include "world/instancerecord.h"
#include "world/patchrecord.h"
#include "be/beintoption.h"
#include "camera/race/racecontroller.h"
#include "render/irradiance.h"
#include "render/font.h"
#include "intersect/overlaplist.h"
#include "intersect/worldline.h"
#include "be/bedbprofile.h"
#include "ai/airpredictor.h"
#include "animation/animsequencer.h"
#include "camera/camera.h"
#include "ai/rideranim.h"
#include "render/playerlights.h"
#include "render/occlusionman.h"
#include "visualfx/attachedemitterfx.h"
#include "visualfx/boltonfx.h"
#include "animation/mdfarchive.h"
#include "world/worldview.h"
#include "sound/streamsys.h"
#include "sound/bankmanager.h"
#include "main/gameviewman.h"
#include "main/sectionman.h"
#include "ai/player.h"
#include "render/ps2graphicsman.h"
#include "animation/animmodel.h"
#include "online/gamecomm.h"
#include "scripter/ssxscriptengine.h"
#include "visualfx/transitionman.h"
#include "camera/cameracontroller.h"
#include "object/instancenode.h"
#include "inseq/scriptplayerentity.h"
#include "input/ps2pad.h"
#include "ai/dangerman.h"
#include "ai/focusbox.h"
#include "be/bedbbolt.h"
#include "be/beintbolt.h"
#include "be/beintcharacter.h"
#include "be/beintplayer.h"
#include "be/belibrary.h"
#include "intersect/riderspheretree.h"
#include "render/playershadow.h"
#include "replay/playbackman.h"
#include "replay/replay.h"
#include "visualfx/renderstateman.h"
#include "visualfx/worldlightman.h"
#include "path/pathstarttype.h"
#include "path/basepath.h"
#include "path/pathsys.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/bxutil.h"
#include "ealib/filesys.h"
#include "ealib/hlafile.h"
#include "ealib/mem.h"
#include "ealib/refpack.h"
#include "ealib/threads.h"
#include "fe/ferider.h"
#include "fe/hudradar.h"
#include "fe/ovstate.h"
#include "object/flagnode.h"
#include "scripter/scriptdbobject.h"
#include "scripter/scriptobjrider.h"
#include "seg/libgcc.h"
#include "sound/crowdsys.h"
#include "visualfx/splashfx.h"
#include "placementnew.h"

extern "C" void MEM_fill(void* dst, int value, int size);

enum { kMaxWornParts = 52 }; // nothing checks it
const float kDropOffHeight = 2999.9426f;
// putAt looks for the ground from 2 m above to 70 m below.
const float kPutAtLineTop = 200.0f;
const float kPutAtLineBot = -7000.0f;
const float kPutAtIdealParam = 0.9791667f;

//100%
INCLUDE_ASM("ai/rider", compareLoadListNames__FPv);
#ifdef SKIP_ASM
// qsort's order for the load list: by file name.
int riderLoaderCmp(const void* p0, const void* p1)
{
    return strcasecmp(((const tRiderLoader*)p0)->FileName, ((const tRiderLoader*)p1)->FileName);
}
#endif

//100%
INCLUDE_ASM("ai/rider", __6cRider);
#ifdef SKIP_ASM
cRider::cRider()
{
    mAIIndex = -1;
    mViewIndex = -1;
    mSafeRenderTick = -1;
    mGroundMaterial = 49;
    mLoadStep = kLoadStepNone;
    mRenderFlag = 1;
    mIsHuman = false;
    mIsActor = 0;
    mIsLocal = 1;
    mRiderAnim = 0;
    mAnimModel = 0;
    mSphereTree = 0;
    InTunnel = 0;
    mGroundPolyId = 0xFFFFFFFF;
    PatchUV = t2vect_Zero[0];
    mTrackPathHint = new ("Track path intersect info", 0, 0) tPathIntersectInfo;
    mAIPathHint = new ("AI path intersect info", 0, 0) tPathIntersectInfo;
    mOverlapList = new ("OverlapList", 0, 0) cOverlapList(SSXApp->Game->BXNash);
    mAttachedEmitterFX = new ("AttachedEmitterFX", 0, 0) cAttachedEmitterFX(this);
    mBoltOnFX = new ("cBoltOnFXInterface", 0, 0) cBoltOnFXInterface(this, mAttachedEmitterFX);
    mLineHint = new ("Line Intersect Hint", 0, 0) tIntHint;
    mWallHint = new ("Wall Intersect Hint", 0, 0) tIntHint;
    MEM_fill(ActiveLights, 0, sizeof(ActiveLights));
    mFocusBox = 0;
    DangerLevel = 0;
    mIsInNIS = 0;
    mHasTriggeredSpeechEvents = 0;
    mHiddenNIS = 0;
    mScriptCurrPosOffset.clear();
    mScriptCurrRotX = 0.0f;
    mScriptCurrRotY = 0.0f;
    mScriptCurrRotZ = 0.0f;
    mNISShowBoardVisualFX = 0;
    mOnGroundNIS = 1;
    mLastSpeed = 0.0f;
    for (int i = 0; i < 4; i++)
        mSoundHandles[i] = -1;
    mShadow = new ("BoaderShadow", 0, 0) cPlayerShadow;
    TestSurfaceType = -1;
    mShadowRendered = 0;
    mIsOnScreen = 0;
    mUpdateMinAnimOnly = 0;
    InitScriptObject();
    mWipeoutSlideHandle = -1;
    mWipeoutTumbleHandle = -1;
    cAudioInterface::bxAudio()->RiderCreated(this);
    mBoostMeterStart = 0.0f;
    mBoostMode = 1;
    mWipeoutRecoveryMode = 1;
    mStartHandicap = 0;
    mStatsIndex = 0;
    mBoostSourceMask = 31;
    mUberFlags = 3;
    mAllowNaturalAir = 1;
    mBoostMaxSpeed = 4000.0f;
    mCheatSteerAlign = 0.18f;
    mCheatSpeedLerp = 0.015f;
}
#endif

//100%
INCLUDE_ASM("ai/rider", _$_6cRider);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// EA has these in their headers; retail inlines both below.
inline cScriptObjRider::~cScriptObjRider() {}
inline cBeing::~cBeing() {}
#else
// Once, in their own files.
#endif /* RETAIL_VTABLES */

cRider::~cRider()
{
    cAudioInterface::bxAudio()->RiderDeleted(this);
    DeInitScriptObject();
    delete mRiderAnim;
    delete mAnimModel;
    delete mSphereTree;
    delete mTrackPathHint;
    delete mAIPathHint;
    delete mAirPredictor;
    if (mFocusBox != 0)
        SSXApp->Game->AI->FocusMan->removebox(mFocusBox);
    delete mFocusBox;
    delete mMetrix;
    delete mOverlapList;
    delete mWallHint;
    delete mLineHint;
    delete mBoltOnFX;
    delete mAttachedEmitterFX;
    delete mShadow;
}
#endif

//100%
INCLUDE_ASM("ai/rider", addFocusBox__6cRider);
#ifdef SKIP_ASM
// Makes the world stream in around the rider (updateFocus keeps the box at its position).
void cRider::addFocusBox()
{
    mFocusBox = new ("FocusBox", 0, 0) cFocusBox;
    SSXApp->Game->AI->FocusMan->addbox(mFocusBox);
}
#endif

//100%
INCLUDE_ASM("ai/rider", addRiderMetrix__6cRider);
#ifdef SKIP_ASM
void cRider::addRiderMetrix()
{
    mMetrix = new ("RiderMetrix", 0, 0) cRiderMetrix;
    mMetrix->linkToRider(this);
}
#endif

//100%
INCLUDE_ASM("ai/rider", collectWornParts__6cRiderPP10tBEBoltDef);
#ifdef SKIP_ASM
// Lists the bolt-ons the rider wears; a cheat character wears all of its own. Returns how many.
int cRider::collectWornParts(tBEBoltDef** list)
{
    int num = 0;
    cBEBoltInterface* boltInterface = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
    int charID = cBELibrary_getCharacterID(mAIIndex);
    int cheatCharID = cBELibrary::getCheatCharacterID(mAIIndex);
    cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
    if (cheatCharID != 0) {
        charID = cheatCharID;
        tBEBoltDef* bolt = boltDB->getCharBolts(charID);
        int numBolts = boltDB->getNumCharBolts(charID);
        for (int i = 0; i < numBolts; i++) {
            list[num] = bolt;
            num++;
            bolt++;
        }
    } else {
        cBECharProfileDB* profile = boltInterface->getRiderCharProfile(mAIIndex);
        int numBolts = boltDB->getNumCharBolts(charID);
        tBEBoltDef* bolt = boltDB->getCharBolts(charID);
        for (int i = 0; i < numBolts; i++, bolt++) {
            if (profile->findBolt(bolt->id)->flags & tBEProfileBolt::kFlag_Visible)
                list[num++] = bolt;
        }
    }
    return num;
}
#endif

//100%
INCLUDE_ASM("ai/rider", addPartModelsToLoadList__6cRiderPP10tBEBoltDefi);
#ifdef SKIP_ASM
static inline void initLoader(tRiderLoader* loader, const char* fileName)
{
    strcpy(loader->FileName, fileName);
    loader->FileOp = -1;
    loader->DataPtr = 0;
}

// Adds the parts' model files to the load list, each once, and sorts them. The list holds 40; nothing checks that.
void cRider::addPartModelsToLoadList(tBEBoltDef** list, int n)
{
    for (int i = 0; i < n; i++, list++) {
        const char* fileName = (*list)->modelPartFile;
        tRiderLoadList* loadList = mLoadList;
        if (fileName == 0 || *fileName == 0)
            continue;
        int j;
        for (j = 0; j < loadList->MdlLoadNum; j++) {
            if (strcmp(fileName, loadList->LoadList[j].FileName) == 0)
                goto next;
        }
        initLoader(&loadList->LoadList[loadList->MdlLoadNum], fileName);
        loadList->MdlLoadNum++;
    next:;
    }
    qsort(mLoadList->LoadList, mLoadList->MdlLoadNum, sizeof(tRiderLoader), riderLoaderCmp);
}
#endif

//100%
INCLUDE_ASM("ai/rider", addPartTexturesToLoadList__6cRiderPP10tBEBoltDefi);
#ifdef SKIP_ASM
// Adds the parts' texture files to the load list, after the models, each once, and sorts them. A cheat character's
// parts name their file; the others' names have wildcards to fill in.
void cRider::addPartTexturesToLoadList(tBEBoltDef** list, int n)
{
    cBEBoltInterface* boltInterface = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
    int charID = cBEBoltInterface::getCharacterID(mAIIndex);
    if (cBELibrary::getCheatCharacterID(mAIIndex)) {
        for (int i = 0; i < n; i++) {
            const char* fileName = list[i]->modelFileName;
            tRiderLoadList* loadList = mLoadList;
            if (fileName == 0 || *fileName == 0)
                continue;
            int j;
            int end = loadList->TexLoadNum + loadList->MdlLoadNum;
            for (j = loadList->MdlLoadNum; j < end; j++) {
                if (strcmp(fileName, loadList->LoadList[j].FileName) == 0)
                    goto next;
            }
            initLoader(&loadList->LoadList[end], fileName);
            loadList->TexLoadNum++;
        next:;
        }
    } else {
        int profileIndex = cBEBoltInterface::getProfileIndex(mAIIndex);
        for (int i = 0; i < n; i++) {
            char buf[256];
            if (boltInterface->buildBoltModelFileName(profileIndex, charID, list[i], buf) == 0)
                continue;
            const char* fileName = buf;
            tRiderLoadList* loadList = mLoadList;
            if (*fileName == 0)
                continue;
            int j;
            int end = loadList->TexLoadNum + loadList->MdlLoadNum;
            for (j = loadList->MdlLoadNum; j < end; j++) {
                if (strcmp(fileName, loadList->LoadList[j].FileName) == 0)
                    goto nextPart;
            }
            initLoader(&loadList->LoadList[end], fileName);
            loadList->TexLoadNum++;
        nextPart:;
        }
    }
    qsort(&mLoadList->LoadList[mLoadList->MdlLoadNum], mLoadList->TexLoadNum, sizeof(tRiderLoader), riderLoaderCmp);
}
#endif

//100%
INCLUDE_ASM("ai/rider", isSafeToDelete__6cRider);
#ifdef SKIP_ASM
// The renderer may still draw the rider until it is past the frame it was last drawn in.
bool cRider::isSafeToDelete()
{
    if (mSafeRenderTick != kSafeRenderTickUnset)
        return mSafeRenderTick < GrMan->getCurrentFrameCount();
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", cRider_parsePartsFromBuf);
#ifdef SKIP_ASM
// Adds the parts the rider wears to its model, as far as they are in this archive.
void cRider::parsePartsFromBuf(void* pData)
{
    cMdfArchive archive;
    tBEBoltDef* parts[kMaxWornParts];
    archive.attachArchive(pData);
    int numParts = collectWornParts(parts);
    for (int i = 0; i < numParts; i++) {
        tBEBoltDef* bolt = parts[i];
        for (int lod = 0; lod < 4; lod++) {
            const char* partName = bolt->lodPartNames[lod];
            if (partName != 0) {
                char* part = archive.getModelPart(partName);
                if (part != 0)
                    mAnimModel->addModelPartLOD(lod, (tMdfModelHeader*)part, 0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", initOnce__6cRiderb);
#ifdef SKIP_ASM
// Loads the rider: one step of it for the caller to go on with, or all of it.
void cRider::initOnce(bool LoadAsync)
{
    if (LoadAsync) {
        loadRider();
        return;
    }
    while (mLoadStep != kLoadStepDone) {
        loadRider();
        THREAD_yieldticks(1);
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", loadRider__6cRider);
#ifdef SKIP_ASM
// tQuaternion::invert and tPose::invert, but with the members set one by one: it shows in the code.
static inline tQuaternion inverse(const tQuaternion& q)
{
    tQuaternion r;
    r.w = q.w;
    r.x = q.x;
    r.y = q.y;
    r.z = q.z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

static inline tPose inverse(const tPose& pose)
{
    tPose r;
    r.Q = inverse(pose.Q);
    r.P = QuatXformDoubled(r.Q, pose.P - t4vect_Origin) * -1.0f + t4vect_Origin;
    return r;
}

// a * b
static inline tPose combine(const tPose& a, const tPose& b)
{
#if EE_INLINE_ASM
    return a * b;
#else
    tPose r;
    r.Q = a.Q * b.Q;
    r.P = QuatRotateDoubled(a.Q, b.P - t4vect_Origin) + a.P;
    return r;
#endif /* EE_INLINE_ASM */
}

void unpack(const void* src, void* dst) __asm__("unpack");

enum { kMaxPendingLoads = 10 };

// Takes the data of a finished load and closes its file; false while it still loads.
static inline bool finishLoad(tRiderLoader* loader)
{
    int size;
    if (!ASYNCFILE_getstatus(loader->FileOp))
        return false;
    ASYNCFILE_release(loader->FileOp, (void**)&loader->DataPtr, &size);
    loader->FileOp = -1;
    return true;
}

// Loads the rider as far as it can without waiting; mLoadStep says where to go on.
void cRider::loadRider()
{
    switch (mLoadStep) {
    case kLoadStepNone:
        mAirPredictor = new ("AirPredictor", 0, 0) cAirPredictor;
        mAnimModel = new ("RiderModel", 0, 0) cAnimModel;
        mAttachedEmitterFX->setModel(mAnimModel);
        mLoadStep = kLoadStepListFiles;
    case kLoadStepListFiles: {
        tBEBoltDef* parts[kMaxWornParts];
        int numParts = collectWornParts(parts);
        mAnimModel->init(numParts + 1, 1);
        tRiderLoadList* loadList = (tRiderLoadList*)cMemMan_alloc(sizeof(tRiderLoadList), "LoadList", 0x100, 0);
        mLoadList = loadList;
        loadList->TexLoadNum = 0;
        loadList->MdlLoadNum = 0;
        addPartModelsToLoadList(parts, numParts);
        addPartTexturesToLoadList(parts, numParts);
        mLoadStep = kLoadStepLoadFiles;
    }
    case kLoadStepLoadFiles: {
        tRiderLoadList* loadList = mLoadList;
        int i = 0;
        int numFiles = loadList->MdlLoadNum + loadList->TexLoadNum;
        int numPending = 0;
        if (numFiles > 0) {
            tRiderLoader* loader = loadList->LoadList;
            do {
                if (!loader->isLoaded() && loader->FileOp >= 0) {
                    if (!finishLoad(loader)) {
                        numPending++;
                    } else if (i < loadList->MdlLoadNum) {
                        parsePartsFromBuf(loader->DataPtr);
                    } else {
                        int size = unpacksizez((unsigned char*)loader->DataPtr);
                        if (size > 0) {
                            void* unpacked = MEM_alloc((const char*)loader, size, 0x100);
                            unpack(loader->DataPtr, unpacked);
                            MEM_free(loader->DataPtr);
                            loader->DataPtr = unpacked;
                        }
                    }
                }
                i++;
                loader++;
            } while (i < numFiles);
        }
        for (int j = 0; j < numFiles && numPending < kMaxPendingLoads; j++) {
            tRiderLoader* loader = &loadList->LoadList[j];
            if (!loader->isLoaded() && loader->FileOp < 0) {
                numPending++;
                loader->FileOp = ASYNCFILE_load(loader->FileName, 0x100);
            }
        }
        if (numPending == 0)
            mLoadStep = kLoadStepAddTextures;
        break;
    }
    case kLoadStepAddTextures: {
        tRiderLoadList* loadList = mLoadList;
        int end = loadList->TexLoadNum + loadList->MdlLoadNum;
        cAnimModel* model = mAnimModel;
        for (int i = loadList->MdlLoadNum; i < end; i++)
            model->addTextureFile(loadList->LoadList[i].DataPtr);
        mLoadStep = kLoadStepCompile;
    }
    case kLoadStepCompile:
        mShadow->LockShadowTexture();
        mAnimModel->compile(false);
        mLoadStep = kLoadStepFreeFiles;
    case kLoadStepFreeFiles: {
        tRiderLoadList* loadList = mLoadList;
        if (loadList != 0) {
            int end = loadList->TexLoadNum + loadList->MdlLoadNum;
            for (int i = loadList->MdlLoadNum; i < end; i++)
                MEM_free(loadList->LoadList[i].DataPtr);
            operator delete(loadList);
        }
        mLoadList = 0;
        mLoadStep = kLoadStepSetUp;
        break;
    }
    case kLoadStepSetUp: {
        mAnimModel->disablePart(5);
        mAnimModel->disablePart(6);
        mAnimModel->disablePart(8);
        mAnimModel->disablePart(9);
        mAnimModel->disablePart(11);
        mAnimModel->addAnimMinPart(0);
        mAnimModel->addAnimMinPart(1);
        mRiderAnim = new ("RiderAnim", 0, 0) cRiderAnim;
        mRiderAnim->linkToRider(this);
        mBoneBoardRoot = mAnimModel->getBoneSkelIndex(1, "board_rootg");
        mBoneBoardChild = mAnimModel->getBoneSkelIndex(1, "board_childg");
        mBoneHips = mAnimModel->getBoneSkelIndex(0, "hips");
        mBoneHead = mAnimModel->getBoneSkelIndex(0, "head");
        MidSpineSkelIndex = mAnimModel->getBoneSkelIndex(0, "middlespine");
        LHandSkelIndex = mAnimModel->getBoneSkelIndex(0, "handleft");
        LForearmSkelIndex = mAnimModel->getBoneSkelIndex(0, "forearmleft");
        RHandSkelIndex = mAnimModel->getBoneSkelIndex(0, "handright");
        RForearmSkelIndex = mAnimModel->getBoneSkelIndex(0, "forearmright");
        RightLeg.ThighSkelIndex = mAnimModel->getBoneSkelIndex(0, "thighright");
        RightLeg.CalfSkelIndex = mAnimModel->getBoneSkelIndex(0, "shinright");
        RightLeg.FootSkelIndex = mAnimModel->getBoneSkelIndex(0, "footright");
        LeftLeg.ThighSkelIndex = mAnimModel->getBoneSkelIndex(0, "thighleft");
        LeftLeg.CalfSkelIndex = mAnimModel->getBoneSkelIndex(0, "shinleft");
        LeftLeg.FootSkelIndex = mAnimModel->getBoneSkelIndex(0, "footleft");
        mUpperBodyBoneMask = mAnimModel->getGraftMask(
            0, "lowerspine,middlespine,upperspine,neck,head,clavicleleft,bicepleft,biceptwistleft,"
               "forearmleft,handleft,clavicleright,bicepright,biceptwistright,forearmright,handright");
        GraftFromUpperSpine = mAnimModel->getGraftMask(
            0, "upperspine,neck,head,clavicleleft,bicepleft,biceptwistleft,"
               "forearmleft,handleft,clavicleright,bicepright,biceptwistright,forearmright,handright");
        mHeadBoneMask = mAnimModel->getGraftMask(0, "neck,head,clavicleleft,clavicleright");
        int64_t morphMask = mAnimModel->getGraftMask(7, "morph");
        mUpperBodyBoneMask |= morphMask;
        GraftFromUpperSpine |= morphMask;
        switch (cBELibrary_getCharacterID(mAIIndex)) { // as cFERider::init does for the menus' riders
        case kCHAR_MOBY: mAnimFilter = 0x1; break;
        case kCHAR_KAORI: mAnimFilter = 0x4; break;
        case kCHAR_ALLEGRA: mAnimFilter = 0x20; break;
        case kCHAR_MAC: mAnimFilter = 0x2; break;
        case kCHAR_ZOE: mAnimFilter = 0x8; break;
        case kCHAR_GRIFF: mAnimFilter = 0x100; break;
        case kCHAR_ELISE: mAnimFilter = 0x200; break;
        case kCHAR_NATE: mAnimFilter = 0x80; break;
        case kCHAR_PSYMON: mAnimFilter = 0x10; break;
        case kCHAR_VIGGO: mAnimFilter = 0x40; break;
        default: mAnimFilter = 0xFFFFFFFF; break;
        }
        float scale = ((cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character))->getScale(mAIIndex);
        mAnimModel->setScale(scale, scale);
        mShadow->InitBones(mBoneHead, LHandSkelIndex, RHandSkelIndex, LeftLeg.FootSkelIndex, RightLeg.FootSkelIndex,
                           mBoneHips);

        // Where the feet stand on the board, and which way the wind blows from, in the cruise pose.
        mRiderAnim->play(kAID_CruiseFwd, false, -1.0f);
        mRiderAnim->setupAnimation(0);
        tPose roots[2];
        int hasHeadAnim = 0;
        roots[1] = tPose::Identity;
        roots[0] = tPose::Identity;
        mAnimModel->transform(roots);
        tPose rightFootPose = mAnimModel->getSkelPose()[RightLeg.FootSkelIndex];
        tPose leftFootPose = mAnimModel->getSkelPose()[LeftLeg.FootSkelIndex];
        tPose invBoardPose = inverse(mAnimModel->getSkelPose()[mBoneBoardChild]);
        RightLeg.BoardRelativePose = combine(invBoardPose, rightFootPose);
        LeftLeg.BoardRelativePose = combine(invBoardPose, leftFootPose);
        HeadRel2nd.RestRot = inverse(mAnimModel->getSkelPose(mBoneHead).Q);
        TorsoRel2nd.RestRot = inverse(mAnimModel->getSkelPose(MidSpineSkelIndex).Q);
        LegsRel2nd.RestRot = inverse(mAnimModel->getSkelPose(mBoneHips).Q);

        // The same riding fakie, turned half way round.
        mRiderAnim->reset();
        cRiderAnim* riderAnim = mRiderAnim;
        riderAnim->OrientationOffset.P = t4vect_Origin;
        riderAnim->OrientationOffset.Q = AxisAngle(t4vect_ZAxis, -3.1415927f);
        mRiderAnim->IsFlipped = 1;
        mRiderAnim->play(kAID_CruiseFwd, false, -1.0f);
        mRiderAnim->setupAnimation(0);
        mAnimModel->transform(roots);
        tSecondaryAnim* headAnim = &HeadRel2nd;
        tSecondaryAnim* torsoAnim = &TorsoRel2nd;
        tSecondaryAnim* legsAnim = &LegsRel2nd;
        HeadRel2nd.RestRotFakie = inverse(mAnimModel->getSkelPose(mBoneHead).Q);
        TorsoRel2nd.RestRotFakie = inverse(mAnimModel->getSkelPose(MidSpineSkelIndex).Q);
        LegsRel2nd.RestRotFakie = inverse(mAnimModel->getSkelPose(mBoneHips).Q);

        // Which of the clothes the rider wears can blow about.
        if (mAnimModel->isPartEnabled(15) || mAnimModel->isPartEnabled(16) || mAnimModel->isPartEnabled(17)
            || mAnimModel->isPartEnabled(19) || mAnimModel->isPartEnabled(20) || mAnimModel->isPartEnabled(21)
            || mAnimModel->isPartEnabled(22) || mAnimModel->isPartEnabled(23) || mAnimModel->isPartEnabled(24)
            || mAnimModel->isPartEnabled(25) || mAnimModel->isPartEnabled(26) || mAnimModel->isPartEnabled(27)
            || mAnimModel->isPartEnabled(28) || mAnimModel->isPartEnabled(29)) {
            hasHeadAnim = 1;
        }
        headAnim->IsEnabled = hasHeadAnim;
        int hasTorsoAnim = 0;
        if (mAnimModel->isPartEnabled(30) || mAnimModel->isPartEnabled(31) || mAnimModel->isPartEnabled(32)
            || mAnimModel->isPartEnabled(34)) {
            hasTorsoAnim = 1;
        }
        torsoAnim->IsEnabled = hasTorsoAnim;
        int hasLegsAnim = 0;
        if (mAnimModel->isPartEnabled(36) || mAnimModel->isPartEnabled(38) || mAnimModel->isPartEnabled(39)
            || mAnimModel->isPartEnabled(42)) {
            hasLegsAnim = 1;
        }
        legsAnim->IsEnabled = hasLegsAnim;

        updateBoundBox(0);
        mOverlapList->geteverything(getBoundBox());
        updateActiveLights();

        // The spheres the rider collides with, around its bones.
        int sphBone[10];
        float sphRad[10];
        sphBone[0] = mAnimModel->getBoneSkelIndex(0, "lowerspine");
        sphRad[0] = 25.0f;
        sphBone[1] = mAnimModel->getBoneSkelIndex(0, "head");
        sphRad[1] = 20.0f;
        sphBone[2] = mAnimModel->getBoneSkelIndex(0, "bicepleft");
        sphRad[2] = 15.0f;
        sphBone[3] = mAnimModel->getBoneSkelIndex(0, "forearmleft");
        sphRad[3] = 15.0f;
        sphBone[4] = mAnimModel->getBoneSkelIndex(0, "bicepright");
        sphRad[4] = 15.0f;
        sphBone[5] = mAnimModel->getBoneSkelIndex(0, "forearmright");
        sphRad[5] = 15.0f;
        sphBone[6] = mAnimModel->getBoneSkelIndex(0, "thighleft");
        sphRad[6] = 25.0f;
        sphBone[7] = mAnimModel->getBoneSkelIndex(0, "shinleft");
        sphRad[7] = 20.0f;
        sphBone[8] = mAnimModel->getBoneSkelIndex(0, "thighright");
        sphRad[8] = 25.0f;
        sphBone[9] = mAnimModel->getBoneSkelIndex(0, "shinright");
        sphRad[9] = 20.0f;
        mSphereTree = cRiderSphereTree_cRiderSphereTree(
            (cRiderSphereTree*)cMemMan_alloc(sizeof(cRiderSphereTree), "RiderSphereTree", 0, 0));
        mSphereTree->Init(mAnimModel->getSkelPose(), 10, sphBone, sphRad, sphBone[0], scale * 92.0f);
        mLoadStep = kLoadStepDone;
        initAlways();
        break;
    }
    case kLoadStepDone:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", initAlways__6cRider);
#ifdef SKIP_ASM
// Puts a loaded rider back to the start: its state, its path, its place, its timers.
void cRider::initAlways()
{
    if (mLoadStep != kLoadStepDone)
        return;
    mRiderHandler->MotionState = MS_Static;
    mRiderHandler->ControlState = CS_Void;
    mRubberBandBehind = 0;
    mRubberBandAhead = 0;
    CheckID = -1;
    mMetrix->reset();
    mRiderAnim->reset();
    IsGoofyStance = ((cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character))->getIsGoofyFoot(mAIIndex);
    initPath(true);

    cBENewRaceInterface* raceInterface = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->isFirstTimeWC(mAIIndex)
        && cBENewRaceInterface_newRace.getGamePath() == kGAMEPATH_WORLDCIRCUIT
        && raceInterface->getLocation()->locationID == kLOCATION_ABC1
        && cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE) {
        // a new career starts with a drop from the helicopter
        putAtDropOffBC();
        setMotionState(MS_Air);
        setControlState(CS_NaturalAir);
        mMetrix->evTakeoff(false, false);
    } else if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE
               || cBENewRaceInterface_newRace.getGameMode() == kGAMEMODE_TIMECHALLENGE
               || cBENewRaceInterface_newRace.getGameMode() == kGAMEMODE_PNTSCHALLENGE) {
        switch (raceInterface->getLocation()->locationID) {
        case kLOCATION_HUB_A:
        case kLOCATION_HUB_B:
        case kLOCATION_HUB_C:
        case kLOCATION_HUB_D:
        case kLOCATION_HUB_E:
            putAtStartpoint(0, kPATH_START_Session);
            cleanupAfterPutAt(false);
            break;
        case kLOCATION_ABC1:
        case kLOCATION_DBC2:
        case kLOCATION_EBC3:
            putAtStartpoint(mAIIndex, kPATH_START_Default);
            cleanupAfterPutAt(false);
            break;
        default:
            putAtStartpoint(1, kPATH_START_Session);
            cleanupAfterPutAt(false);
            break;
        }
    } else {
        setMotionState(MS_Static);
        setControlState(CS_Gate);
    }

    if (cBENewRaceInterface_newRace.getGamePath() != kGAMEPATH_WORLDCIRCUIT)
        initBoost();
    mFinishTime = -1.0f;
    InTunnel = 0;
    mUberTimer = 0;
    mUberLevel = eUS_None;
    mDidNotFinish = 0;
    mStartTick = SSXApp->Game->AI->AITick;
    mFinishTick = 0;
    mPenaltyTicks = 0;
    NumPathEventsCur = 0;
    mPowerUpBoostTimer = 0;
    mPowerUpTrickTimer = 0;
    ConsecutiveAirFrames = 0;
    vibrationReset();
    mRiderHandler->resetRiderFX();
    VerticalJump = 0;
    DidPop = false;
    RidingFlexRail = false;
    PissedOff = 0;
    LastPunchTick = 0;
    PissedAIIndex = -1;
    ShouldCelebrateAtFinish = 1;
    cancelRiderTransitions();
    DangerLevel = 0;
    PC_HOOK(rider_reset, this); // PC: a drop-in start holds the rider in the air (pc/net/dropin.cpp)
}
#endif

//100%
INCLUDE_ASM("ai/rider", isLoaded__6cRider);
#ifdef SKIP_ASM
bool cRider::isLoaded()
{
    if (mLoadStep == kLoadStepDone) // EA tests it twice, once for each of two states that became one
        return true;
    return mLoadStep == kLoadStepDone;
}
#endif

//100%
INCLUDE_ASM("ai/rider", cRider_putAt);
#ifdef SKIP_ASM
// setAxisAngle, but with y before x: it shows in the code.
static inline void setUpright(tQuaternion& rot, const t4vect& up, float angle)
{
    float s, c;
    fSinCos(angle * 0.5f, s, c);
    tQuaternion q;
    q.w = c;
    q.y = s * up.y;
    q.x = s * up.x;
    q.z = s * up.z;
    rot = q;
}

// Puts the rider down somewhere, at rest, facing @p desFront (its x and y count). With a @p height of 0 or more it
// stands that high above the ground there, on the slope; with a negative one it hangs upright at @p pos.
void cRider::putAt(const t4Vector& pos, const t4Vector& desFront, float height, int initAnim)
{
    mLineHint->Clear();
    mWallHint->Clear();
    t4Vector ipos = pos;
    t4Vector inorm = t4vect_ZAxis;
    float heading = ATan2F(desFront.y, desFront.x);
    mVisitedIds[0] = kInvalidRID;
    if (height >= 0.0f) {
        t4Vector p0 = pos + kPutAtLineBot * t4vect_ZAxis;
        t4Vector p1 = pos + kPutAtLineTop * t4vect_ZAxis;
        tIntersectInfo ti;
        cWorldLine w(p0, p1, kPutAtIdealParam, kIntPrecision_High);
        if (SSXApp->Game->BXNash->terrainIntersect(w, ti, 0) >= 0.0f) {
            ipos = ti.Ipos;
            inorm = ti.Inorm;
        }
        ipos += height * t4vect_ZAxis;
    }
    mPosition = ipos;
    setUpright(getOrientation().Q, t4vect_ZAxis, heading - 1.5707964f);
    mUseRootPoseOverride = 0;
    t4Vector axis = Vec3Cross(t4vect_ZAxis, inorm);
    float sinangle = Vec4Length(axis);
    if (sinangle > 0.001f) {
        axis /= sinangle;
        tQuaternion rot;
        rot.setAxisAngle(axis, ASinF(MinOf(sinangle, 1.0f)));
        getOrientation().Q = rot * getOrientation().Q;
    }
    updateOrientationImplicit();
    mGroundNormal = inorm;
    GroundVelocity = t4vect_Zero;
    mGroundForward = Vec4Normalize(getFront() - mGroundNormal * Vec4Dot(getFront(), mGroundNormal));
    mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
    mVelocity = t4vect_Zero;
    mGroundContactPoint = mPosition;
    mSurfaceType = eST_Default;
    SnowOffset = 0.0f;
    mImpulse = t4vect_Zero;
    mImpactAccum = 0.0f;
    mImpactAccum2 = 0.0f;
    resetSliders();
    mSpinRate = 0.0f;
    mFlipRate = 0.0f;
    mBoostStrength = 0.0f;
    mTimeScale = 1.0f;
    LegIK = 1.0f;
    ChatterMag = 0.0f;
    RailslideMode = kRSM_None;
    HandplantMode = kHM_None;
    PressMode = kPM_None;
    PunchVect = t4vect_Zero;
    PunchStrength = 0.0f;
    ReactionEventTick = -1;
    ReactionEventType = kREACT_None;
    ProximityActionDelay = 0.0f;
    IsRidingFakie = IsGoofyStance;
    mRiderAnim->reset();
    mRiderAnim->IsFlipped = IsRidingFakie;
    float angle = 0.0f;
    if (IsRidingFakie)
        angle = 3.1415927f;
    cRiderAnim* riderAnim = mRiderAnim;
    riderAnim->OrientationOffset.P = t4vect_Origin;
    riderAnim->OrientationOffset.Q = AxisAngle(t4vect_ZAxis, -angle);
    mRiderAnim->play(initAnim, false, -1.0f);
    mRiderAnim->setupAnimation(0);
    updateAnimation(1.0f);
    updateSkeleton();
    mAnimModel->buildSkelMatrices();
    updateBoundBox(0);
    mOverlapList->geteverything(getBoundBox());
    updateActiveLights();
    setRadarRiderResetFlag(mAIIndex);
    vibrationReset();
    if (hasView() && SSXApp->Game->ViewMan != 0)
        SSXApp->Game->ViewMan->PlayerCamera[mViewIndex]->ChaseController->snapCurrent();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", putAtDropOffBC__6cRider);
#ifdef SKIP_ASM
// Drops the rider into the backcountry, 30 m above the ground.
void cRider::putAtDropOffBC()
{
    tPathStartpoint* startPoint = PathSys()->getStartpoint(kPATH_START_Session, mAIIndex);
    PC_HOOK(freeroam_spawn, this, &startPoint); // PC: the free ride's start row
    t4Vector dir;
    t4Vector pos;
    dir.x = startPoint->Dir.x;
    dir.y = startPoint->Dir.y;
    dir.z = startPoint->Dir.z;
    dir.w = 0.0f;
    pos.x = startPoint->Pos.x;
    pos.y = startPoint->Pos.y;
    pos.z = startPoint->Pos.z;
    pos.w = 1.0f;
    Vec4AddInPlaceSplitByValueNoReorder(pos, dir * getStartGateHorizOffset());
    putAt(pos, dir, kDropOffHeight, kAID_AirCycle);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", putAtStartpoint__6cRideri14tPathStartType);
#ifdef SKIP_ASM
// Puts the rider on the ground at a start point, riding.
void cRider::putAtStartpoint(int StartpointID, tPathStartType StartpointType)
{
    tPathStartpoint* startPoint = PathSys()->getStartpoint(StartpointType, StartpointID);
    PC_HOOK(freeroam_spawn, this, &startPoint); // PC: the free ride's start row
    t4Vector pos(startPoint->Pos.x, startPoint->Pos.y, startPoint->Pos.z, 1.0f);
    t4Vector dir(startPoint->Dir.x, startPoint->Dir.y, startPoint->Dir.z, 1.0f);
    mMetrix->evReset(true);
    setControlState(CS_Cruise);
    setMotionState(MS_Ground);
    putAt(pos, dir, 0.0f, kAID_CruiseFwd);
}
#endif

//100%
INCLUDE_ASM("ai/rider", cleanupAfterPutAt__6cRiderb);
#ifdef SKIP_ASM
// Sends the rider off at 30 km/h along its heading once it has been put somewhere.
void cRider::cleanupAfterPutAt(bool resetCamera)
{
    t4Vector front = getFront();
    mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 0;
    mVelocity = front * kph2cps(30.0f);
    mVelocity.z = 0.0f;
    mRiderHandler->resetRiderFX();
    if (resetCamera)
        SSXApp->Game->ViewMan->PlayerCamera[0]->Controller->snap(getAIIndex());
    PC_HOOK(career_event_rider, this, 1); // PC: a co-op career: the placed rider's own bank (pc/ctm/coopmission.cpp)
    cWScriptMan::TheWScriptMan->eventReset();
    PC_HOOK(career_event_rider, this, 0);
}
#endif

//100%
INCLUDE_ASM("ai/rider", rotateOrientation__6cRiderRC8t4Vectorf);
#ifdef SKIP_ASM
void cRider::rotateOrientation(const t4Vector& axis, float angle)
{
    getOrientation().Q = AxisAngle(axis, angle) * getOrientation().Q;
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateOrientationImplicit__6cRider);
#ifdef SKIP_ASM
// Brings the rotation back to unit length and makes the matrix from it and the position.
// PORT: PS2-only VU0 asm; Vec4NormalizeInPlace and QuatPosToMat4Volatile in one block.
void cRider::updateOrientationImplicit()
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2       $vf3, 0x120(%0)\n"
        "vaddw.x    $vf6, $vf0, $vf0w\n"
        "vmul.xyzw  $vf4, $vf3, $vf3\n"
        "vadday.x   ACC, $vf4, $vf4y\n"
        "vmaddaz.x  ACC, $vf6, $vf4z\n"
        "vmaddw.x   $vf4, $vf6, $vf4w\n"
        "vrsqrt     Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2       $vf5, 0x120(%0)\n"
        "lqc2       $vf4, 0x120(%0)\n"
        "lqc2       $vf3, 0x110(%0)\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf3, 0x30(%1)\n"
        "sqc2       $vf10, 0x0(%1)\n"
        "sqc2       $vf11, 0x10(%1)\n"
        "sqc2       $vf12, 0x20(%1)\n"
        ".set pop\n"
        :
        : "r"(static_cast<cRiderState*>(this)), "r"(&mMatrix)
        : "memory");
#else
    Vec4NormalizeInPlace(getOrientation().Q);
    QuatPosToMat4Volatile(&mMatrix, getOrientation().Q, mPosition);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateBoundBox__6cRiderP8t4Vector);
#ifdef SKIP_ASM
static inline void setMin(float& m, float v)
{
    if (v < m)
        m = v;
}

static inline void setMax(float& m, float v)
{
    if (v > m)
        m = v;
}

static inline void growBoundBox(tBoundBox& box, const t4Vector& point)
{
    setMin(box.MinPoint.x, point.x);
    setMin(box.MinPoint.y, point.y);
    setMin(box.MinPoint.z, point.z);
    setMax(box.MaxPoint.x, point.x);
    setMax(box.MaxPoint.y, point.y);
    setMax(box.MaxPoint.z, point.z);
}

// Boxes the rider in, 1.5 m to the front and back, 1 m to the sides, 2.5 m up and 0.5 m down, around @p pRiderPos or
// where it is.
void cRider::updateBoundBox(t4Vector* pRiderPos)
{
    t4Vector up = getUp();
    t4Vector side = getSide();
    t4Vector front = getFront();
    t4Vector* pos = pRiderPos ? pRiderPos : &mPosition;
    mBoundsMin = mBoundsMax = *pos;
    growBoundBox(getBoundBox(), *pos + front * 150.0f + side * 100.0f + up * 250.0f);
    growBoundBox(getBoundBox(), *pos + front * 150.0f + side * 100.0f - up * 50.0f);
    growBoundBox(getBoundBox(), *pos + front * 150.0f - side * 100.0f + up * 250.0f);
    growBoundBox(getBoundBox(), *pos + front * 150.0f - side * 100.0f - up * 50.0f);
    growBoundBox(getBoundBox(), *pos - front * 150.0f + side * 100.0f + up * 250.0f);
    growBoundBox(getBoundBox(), *pos - front * 150.0f + side * 100.0f - up * 50.0f);
    growBoundBox(getBoundBox(), *pos - front * 150.0f - side * 100.0f + up * 250.0f);
    growBoundBox(getBoundBox(), *pos - front * 150.0f - side * 100.0f - up * 50.0f);
    mBoundSphere = *pos;
    mBoundSphere.w = 250.0f;
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateAnimation__6cRiderf);
#ifdef SKIP_ASM
void cRider::updateAnimation(float timescale)
{
    mRiderAnim->updateAnimation(timescale, mUpdateMinAnimOnly);
    mRiderAnim->expireAnimation();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSkeleton__6cRider);
#ifdef SKIP_ASM
// Poses the rider and its board: the animation's bones, then what the sliders and the ground do to them.
void cRider::updateSkeleton()
{
    tPose root = getOrientation();
    if (getControlState() == CS_Spin)
        mRiderHandler->applyFlipSpinAngle(root);
    doLeanPoseAdjust(root);

    tPose roots[2]; // the body's and the board's
    roots[1] = root;
    roots[0] = root;
    if (getControlState() != CS_Void && KneeOffset.cur != 0.0f)
        roots[0].translate(t4vect_ZAxis * KneeOffset.cur);
    if (mUseRootPoseOverride) {
        mAnimModel->BoneOffset[mBoneBoardRoot] = t4vect_Origin;
        mAnimModel->BoneQuaternion[mBoneBoardRoot] = tquat_Identity;
        mAnimModel->BoneOffset[mBoneBoardChild] = t4vect_Origin;
        mAnimModel->BoneQuaternion[mBoneBoardChild] = tquat_Identity;
        roots[1] = getBoardOrientation();
    }
    mAnimModel->transform(roots);

    // Lay the board flat on the snow, or have it chatter on it.
    if (BoardAlign.cur != 0.0f) {
        tPose* boardRoot = &mAnimModel->getSkelPose()[mBoneBoardRoot];
        t4Vector boardUp = boardRoot->Q.getXAxis();
        t4Vector axis = Vec3Cross(DampGroundNormal, boardUp);
        float sinangle = Vec4Length(axis);
        if (sinangle > 1.0e-8f) {
            axis /= sinangle;
            float cosangle = Vec4Dot(DampGroundNormal, boardUp);
            sinangle = MinOf(sinangle, 1.0f);
            tQuaternion rot;
            if (cosangle < 0.0f)
                rot.setAxisAngle(axis, (ASinF(sinangle) - 1.5707964f) * BoardAlign.cur);
            else
                rot.setAxisAngle(axis, (1.5707964f - ASinF(sinangle)) * BoardAlign.cur);
            boardRoot->Q = rot * boardRoot->Q;
        }
        if (0.0f < ChatterMag)
            boardRoot->P += mGroundNormal * ChatterMag * BoardAlign.cur;
        tPose boardChild;
        boardChild.P = mAnimModel->getBoneOffset(mBoneBoardChild);
        boardChild.Q = mAnimModel->getBoneQuaternion(mBoneBoardChild);
        mAnimModel->getSkelPose(mBoneBoardChild) = *boardRoot * boardChild;
    }

    // Put the feet back on the board.
    if (getControlState() != CS_Void && LegIK != 0.0f) {
        const tPose& board = mAnimModel->getSkelPose()[mBoneBoardChild];
        doLegIK(RightLeg, board * RightLeg.BoardRelativePose, LegIK);
        doLegIK(LeftLeg, board * LeftLeg.BoardRelativePose, LegIK);
    }
    root.matrix(RiderRoot);
    updateCollideInfo();
}
#endif

//100%
INCLUDE_ASM("ai/rider", doLegIK__6cRiderR8tLegInfoRC5tPosef);
#ifdef SKIP_ASM
extern "C" tQuaternion tquat_slerp(const tQuaternion& from, const tQuaternion& to, float t);

// Bends a leg so that its foot comes to where @p targetFootPose has it, or @p frac of the way there.
void cRider::doLegIK(tLegInfo& leg, const tPose& targetFootPose, float frac)
{
    tPose* foot = &mAnimModel->getSkelPose()[leg.FootSkelIndex];
    if (frac == 1.0f) {
        *foot = targetFootPose;
    } else {
        foot->P = foot->P + (targetFootPose.P - foot->P) * frac;
        foot->Q = tquat_slerp(foot->Q, targetFootPose.Q, frac);
    }
    tPose* calf = &mAnimModel->getSkelPose()[leg.CalfSkelIndex];
    tPose* thigh = &mAnimModel->getSkelPose()[leg.ThighSkelIndex];
    float thighLen = mAnimModel->getBoneOffset(leg.CalfSkelIndex).x;
    float calfLen = mAnimModel->getBoneOffset(leg.FootSkelIndex).x;

    // The knee's angle, by the law of cosines.
    t4Vector toFoot = foot->P - thigh->P;
    float kneeAngle = ASinF(bracket(-1.0f, (Vec4Dot(toFoot, toFoot) - thighLen * thighLen - calfLen * calfLen) * 0.5f
                                               / (thighLen * calfLen), 1.0f));
    tPose calfRel;
    calfRel.P = t4Vector(thighLen, 0.0f, 0.0f, 1.0f);
    calfRel.Q.setAxisAngle(t4vect_ZAxis, kneeAngle - 1.5707964f);

    // Swing the thigh so that the foot points the right way.
    tPose bentCalf = *thigh * calfRel;
    t4Vector dir = bentCalf.xform(t4Vector(calfLen, 0.0f, 0.0f, 1.0f)) - thigh->P;
    t4Vector axis = Vec3Cross(Vec4Normalize(dir), Vec4Normalize(toFoot));
    float sinangle = Vec4Length(axis);
    if (sinangle > 0.00001f) {
        axis /= sinangle;
        tQuaternion rot;
        rot.setAxisAngle(axis, ASinF(sinangle));
        thigh->Q = rot * thigh->Q;
    }
    *calf = *thigh * calfRel;
}
#endif

//100%
INCLUDE_ASM("ai/rider", doLeanPoseAdjust__6cRiderR5tPose);
#ifdef SKIP_ASM
// @p v less twice the size of @p zone, but never past 0.
static inline float takeDeadZone(float v, float zone)
{
    float d = AbsF(v) - (AbsF(zone) + AbsF(zone));
    if (d < 0.0f)
        d = 0.0f;
    else if (v < 0.0f)
        d = -d;
    return d;
}

// Leans the rider over the board, less so while it brakes.
void cRider::doLeanPoseAdjust(tPose& root)
{
    float tilt = takeDeadZone(TiltBwd.cur, Brake.cur);
    float lean = takeDeadZone(Lean.cur, Brake.cur);
    if (lean != 0.0f || tilt != 0.0f) {
        float maxTilt = deg2rad(30.0f);
        float maxLean = deg2rad(45.0f);
        t4Vector toBoard = mAnimModel->getBoneOffset(mBoneBoardRoot) - t4vect_Origin;
        root.translate(toBoard);
        root.rotate(t4vect_XAxis, tilt * maxTilt);
        root.rotate(t4vect_YAxis, lean * maxLean);
        root.translate(toBoard * -1.0f);
    }
    if (HandplantTilt.cur != 0.0f)
        root.rotate(t4vect_XAxis, HandplantTilt.cur * deg2rad(45.0f));
    root.P += mGroundSide * (mAnimModel->ScaleVect.x * (Lean.cur * 45.0f));
}
#endif

//100%
INCLUDE_ASM("ai/rider", setMotionState__6cRideri);
#ifdef SKIP_ASM
void cRider::setMotionState(int motionState)
{
    mRiderHandler->_setMotionState((eMotionState)motionState);
}
#endif

//100%
INCLUDE_ASM("ai/rider", getMotionState__6cRider);
#ifdef SKIP_ASM
eMotionState cRider::getMotionState()
{
    return mRiderHandler->MotionState;
}
#endif

//100%
INCLUDE_ASM("ai/rider", getMotionStateName__C6cRider);
#ifdef SKIP_ASM
const char* cRider::getMotionStateName() const
{
    return mRiderHandler->_getMotionStateName();
}
#endif

//100%
INCLUDE_ASM("ai/rider", setControlState__6cRideri);
#ifdef SKIP_ASM
void cRider::setControlState(int controlState)
{
    mRiderHandler->_setControlState((eControlState)controlState);
}
#endif

//100%
INCLUDE_ASM("ai/rider", cRider_getControlState__FPv);
#ifdef SKIP_ASM
eControlState cRider::getControlState()
{
    return mRiderHandler->ControlState;
}
#endif

//100%
INCLUDE_ASM("ai/rider", getControlStateName__C6cRider);
#ifdef SKIP_ASM
const char* cRider::getControlStateName() const
{
    return mRiderHandler->_getControlStateName();
}
#endif
//100%
INCLUDE_ASM("ai/rider", getControlCmd__6cRiderR11tControlCmd);
#ifdef SKIP_ASM
void cRider::getControlCmd(tControlCmd& cmd)
{
    mRiderHandler->getControlCmd(cmd);
}
#endif

//100%
INCLUDE_ASM("ai/rider", getHipPosition__C6cRider);
#ifdef SKIP_ASM
t4Vector cRider::getHipPosition() const
{
    return mAnimModel->SkelPoses[mBoneHips].pos;
}
#endif

//100%
INCLUDE_ASM("ai/rider", getHeadPosition__C6cRider);
#ifdef SKIP_ASM
t4Vector cRider::getHeadPosition() const
{
    return mAnimModel->SkelPoses[mBoneHead].pos;
}
#endif

//100%
INCLUDE_ASM("ai/rider", getMass__C6cRider);
#ifdef SKIP_ASM
// The rider's mass in a collision: a tough rider counts for up to 2.5 times its weight, a boosting one for up to 11.
float cRider::getMass() const
{
    int weight = ((cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character))->getWeight(mAIIndex);
    float toughness = ((cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat))->getCollisionAttrib(mAIIndex,
                                                                                                     mStatsIndex);

    return (float)weight * (toughness * 1.5003352f + 1.0f) * (mBoostStrength * 10.0f + 1.0f);
}
#endif

// Grab playback speed: 1 + grab stat * 0.2998.
//100%
INCLUDE_ASM("ai/rider", getGrabAnimSpeedScale__C6cRider);
#ifdef SKIP_ASM
float cRider::getGrabAnimSpeedScale() const
{
    cBEStatInterface* statInterface = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
    return statInterface->getTrickAttrib(mAIIndex, mStatsIndex) * 0.29988325f + 1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateTimeWarp__6cRiderf);
#ifdef SKIP_ASM
// Takes 20 s to go from no time to the whole.
void cRider::updateTimeWarp(float DesiredTimeWarp)
{
    mTimeScale = rateslide(mTimeScale, DesiredTimeWarp, 0.05f * kUpdateTime);
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateBoost__6cRider);
#ifdef SKIP_ASM
// rateslide towards 0.
static inline float rateDecay(float val, float step)
{
    if (step < val)
        return val - step;
    if (val < -step)
        return val + step;
    return 0.0f;
}

// Runs down the boost meter and the power-ups' and the uber's timers. An uber doesn't end in the air or on an uber
// grind: its last frame is held until then.
void cRider::updateBoost()
{
    float step = mTimeScale * kUpdateTime;
    mPowerUpBoostTimer = rateDecay(mPowerUpBoostTimer, step);
    if (kUpdateTime < mPowerUpTrickTimer || getMotionState() != MS_Air) {
        mPowerUpTrickTimer = rateDecay(mPowerUpTrickTimer, step);
    }
    isComputer();
    if ((getMotionState() == MS_Air || getControlState() == CS_UberGrind) && 0.0f < mUberTimer
        && mUberTimer <= kUpdateTime) {
        mUberTimer = kUpdateTime;
    } else if (0.0f < mUberTimer) {
        mUberTimer = rateDecay(mUberTimer, step);
        if (mUberTimer == 0.0f) {
            flagEventReaction(kREACT_UberOff, 0.0f);
        }
    }
    if (mUberLevel == eUS_SuperUberMax) {
        BoostPowerBar = 1.0f;
        if (mUberTimer == 0.0f) {
            mUberLevel = eUS_SuperUberCapable;
            mUberTimer = 20.0f;
        }
    } else {
        switch (mBoostMode) {
        case kBOOST_Unlimited:
            BoostPowerBar = 1.0f;
            break;
        case kBOOST_Normal:
            if (getControlState() != CS_Gate) {
                BoostPowerBar = rateDecay(BoostPowerBar, step * 0.005f);
            }
            break;
        case kBOOST_ExtraLeaky:
            if (getControlState() != CS_Gate) {
                BoostPowerBar = rateDecay(BoostPowerBar, step * 0.02398611f);
            }
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSecondaryAnims__6cRider);
#ifdef SKIP_ASM
// Blows one of the secondary animations towards where the wind points in its bone's frame. A macro: retail's three
// copies don't come out of an inline function.
#define UPDATE_SECONDARY_ANIM(anim, sequencer, bone, firstAnimID)                                   \
    if (anim.IsEnabled) {                                                                           \
        int currAnimID = mRiderAnim->getCurrentAnimID(sequencer);                                   \
        int animID;                                                                                 \
        if (isStill) {                                                                              \
            animID = firstAnimID + k2ndDir_Still;                                                   \
        } else {                                                                                    \
            if (IsRidingFakie)                                                                      \
                rot = mAnimModel->getSkelPose(bone).Q * anim.RestRotFakie;                          \
            else                                                                                    \
                rot = mAnimModel->getSkelPose(bone).Q * anim.RestRot;                               \
            float fwd = Vec4Dot(wind, rot.getXAxis());                                              \
            float up = Vec4Dot(wind, rot.getZAxis());                                               \
            if (upLimit < AbsF(up) && AbsF(fwd) < AbsF(up)) {                                       \
                if (0.0f < up)                                                                      \
                    animID = firstAnimID + k2ndDir_Up;                                              \
                else                                                                                \
                    animID = firstAnimID + k2ndDir_Down;                                            \
            } else if (fwdLimit < AbsF(fwd)) {                                                      \
                if (fwd < 0.0f)                                                                     \
                    animID = firstAnimID + k2ndDir_Bwd;                                             \
                else                                                                                \
                    animID = firstAnimID + k2ndDir_Fwd;                                             \
            } else {                                                                                \
                animID = firstAnimID + k2ndDir_Right;                                               \
                if (Vec4Dot(wind, rot.getYAxis()) < 0.0f)                                           \
                    animID = firstAnimID + k2ndDir_Left;                                            \
            }                                                                                       \
        }                                                                                           \
        if (animID != currAnimID)                                                                   \
            mRiderAnim->play(animID, false, -1.0f);                                                 \
    }

// Has the wind blow the rider's hair and clothes about: faster the faster it goes, a new direction every sixth tick.
void cRider::updateSecondaryAnims()
{
    float fwdLimit = kph2cps(15.0f);
    float upLimit = kph2cps(32.0f);
    t4Vector wind = mVelocity - GroundVelocity;
    float speed = Vec4Length(wind);
    float timeScale = bracket(0.5f, speed / kph2cps(60.0f), 2.0f);
    if (mRiderAnim->getCurrentAnimSequence(kSEQR_HeadRel2nd))
        mRiderAnim->getCurrentAnimSequence(kSEQR_HeadRel2nd)->TimeScale = timeScale;
    if (mRiderAnim->getCurrentAnimSequence(kSEQR_TorsoRel2nd))
        mRiderAnim->getCurrentAnimSequence(kSEQR_TorsoRel2nd)->TimeScale = timeScale;
    if (mRiderAnim->getCurrentAnimSequence(kSEQR_LegsRel2nd))
        mRiderAnim->getCurrentAnimSequence(kSEQR_LegsRel2nd)->TimeScale = timeScale;
    if (AITick() % 6 == mAIIndex) {
        bool isStill = speed <= kph2cps(5.0f);
        if (getControlState() == CS_Handplant) { // upside down, everything hangs
            isStill = false;
            wind += t4Vector(0.0f, 0.0f, 1000.0f, 0.0f);
        }
        tQuaternion rot;
        UPDATE_SECONDARY_ANIM(HeadRel2nd, kSEQR_HeadRel2nd, mBoneHead, kAID_HeadRel2nd)
        UPDATE_SECONDARY_ANIM(TorsoRel2nd, kSEQR_TorsoRel2nd, MidSpineSkelIndex, kAID_TorsoRel2nd)
        UPDATE_SECONDARY_ANIM(LegsRel2nd, kSEQR_LegsRel2nd, mBoneHips, kAID_LegsRel2nd)
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", initBoost__6cRider);
#ifdef SKIP_ASM
void cRider::initBoost()
{
    BoostPowerBar = mBoostMeterStart;
    if (mBoostMode == kBOOST_Off)
        BoostPowerBar = 0.0f;
    else if (mBoostMode == kBOOST_Unlimited)
        BoostPowerBar = 1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateLegIK__6cRider);
#ifdef SKIP_ASM
// The feet leave the board (the leg IK fades out) while the body plays a grab, a tweak or an uber.
void cRider::updateLegIK()
{
    int category = mRiderAnim->getCurrentAnimCategory(kSEQR_Body);
    if (category >= kANCAT_Uber && category <= kANCAT_WStuckNoBoard)
        LegIK = rateslide(LegIK, 0.0f, 3.0f * kUpdateTime);
    else
        LegIK = rateslide(LegIK, 1.0f, 3.0f * kUpdateTime);
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateFocus__6cRider);
#ifdef SKIP_ASM
void cRider::updateFocus()
{
    if (mFocusBox != 0)
        mFocusBox->Position = mPosition;
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateOverlapList__6cRider);
#ifdef SKIP_ASM
void cRider::updateOverlapList()
{
    mOverlapList->geteverything(getBoundBox());
    updateActiveLights();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplitMiscFX__6cRider);
#ifdef SKIP_ASM
void cRider::updateSplitMiscFX()
{
    mAttachedEmitterFX->update();
    mBoltOnFX->updateIfDirty();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateHandlerFX__6cRider);
#ifdef SKIP_ASM
// Nothing calls it.
void cRider::updateHandlerFX()
{
    mRiderHandler->updateRiderFX();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplitPaused__6cRider);
#ifdef SKIP_ASM
// The one step a paused game takes: it only poses the rider.
void cRider::updateSplitPaused()
{
    updateOrientationImplicit();
    if (!mIsInNIS) {
        updateAnimation(1.0f);
        updateSkeleton();
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit1__6cRider);
#ifdef SKIP_ASM
// The first of the twelve steps of a rider's update: cAI::update runs each for all riders before the next one.
// Finds what is near the rider, every third tick for one rider or when the world has let go of something.
void cRider::updateSplit1()
{
    InTunnel = 0;
    mShadowRendered = 0;
    if (AITick() % 3 == mAIIndex % 3 || mOverlapList->deletecount != SSXApp->Game->BXNash->deletecount
        || SSXApp->Game->PlaybackMan->isActive()) {
        mOverlapList->geteverything(getBoundBox());
        updateActiveLights();
    }
    if (mIsInNIS) {
        t4Vector* riderPos = &mPosition;
        if (mNISShowBoardVisualFX)
            riderPos = &mAnimModel->SkelPoses[mBoneBoardRoot].pos;
        SetNISGroundVectors(riderPos);
    }
    mModelOffset = t4vect_Zero;
    CollideIntersectInfo.Inst = 0;
    mVisitedIds[0] = kInvalidRID;
    updateTerminalVelocity();
    if (mFinishTime >= 0.0f)
        mFinishTime += kUpdateTime;
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit2__6cRider);
#ifdef SKIP_ASM
// Asks the player or the computer what to do and does it.
void cRider::updateSplit2()
{
    tControlCmd cmd;
    mRiderHandler->getControlCmd(cmd);
    mRiderHandler->updateControl(cmd);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", updateSplit3__6cRider);
#ifdef SKIP_ASM
// Lets the last impacts die down, and resets a rider who is stuck: beaten about for too long, or still in the air
// long after it should have landed.
void cRider::updateSplit3()
{
    mImpulse *= 0.98f;
    mImpactAccum *= 0.956f;
    mImpactAccum2 *= 0.97833335f;
    if (mImpactAccum > 4.5f) {
        checkForReset(false, eAR_Stuck);
    } else if (getMotionState() == MS_Air
               || (getMotionState() == MS_Wipeout
                   && mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)) {
        if ((mAirPredictor->isSimDone() && mAirPredictor->TotalAirTime - mAirPredictor->CurAirTime > 45.0f)
            || mImpactAccum2 > 5.0f)
            checkForReset(false, eAR_Stuck);
    }
    updateBoost();
    updateLegIK();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", updateSplit4__6cRider);
#ifdef SKIP_ASM
inline void cSlider::Update() { cur = rateslide(cur, target, rate); }

void cRider::updateSplit4()
{
    updateSecondaryAnims();
    Lean.Update();
    AnimLean.Update();
    TiltBwd.Update();
    Brake.Update();
    Crouch.Update();
    RailBalance.Update();
    AnimRailBalance.Update();
    HandplantBalance.Update();
    HandplantTilt.Update();
    RailBoardTolScale.Update();
    BoardPressInto.Update();
    BoardPressBal.Update();
    BoardPressPivot.Update();
    AirAdjRotFB.Update();
    AirAdjRotLR.Update();
    PrewindSpin.Update();
    PrewindFlip.Update();
    BoardAlign.Update();
    KneeOffset.Update();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit5__6cRider);
#ifdef SKIP_ASM
void cRider::updateSplit5()
{
    mRiderHandler->stepMotion();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit6__6cRider);
#ifdef SKIP_ASM
void cRider::updateSplit6()
{
    if (!mIsInNIS)
        updateAnimation(mTimeScale);
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit7__6cRider);
#ifdef SKIP_ASM
void cRider::updateSplit7()
{
    if (!mIsInNIS)
        updateSkeleton();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit8__6cRider);
#ifdef SKIP_ASM
static inline bool isModelMoved(const cRider* rider, const t4Vector& zero)
{
    return rider->mModelOffset.x != zero.x || rider->mModelOffset.y != zero.y || rider->mModelOffset.z != zero.z
           || rider->mModelOffset.w != zero.w;
}

// Moves the rider out of what it hit, and the model with it.
void cRider::updateSplit8()
{
    mRiderHandler->resolveMotion();
    if (isModelMoved(this, t4vect_Zero))
        mAnimModel->applyOffset(mModelOffset);
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit9__6cRider);
#ifdef SKIP_ASM
void cRider::updateSplit9()
{
    mAnimModel->buildSkelMatrices();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit10__6cRider);
#ifdef SKIP_ASM
// Tells the scripts what the rider hit, then follows it along its paths.
void cRider::updateSplit10()
{
    PC_HOOK(track_rider_collide, this); // PC: Tricky's Cracked panes (pc/tracks/hits.cpp)
    tInstanceRecord* instance = CollideIntersectInfo.Inst;
    if (instance != 0) {
        cInstanceNode* node = instance->m_pActiveNode;
        if (node != 0)
            node->onCollide(&CollideInfo, &CollideIntersectInfo, this);
        else
            cWScriptMan::TheWScriptMan->doOnCollideScript(&CollideInfo, &CollideIntersectInfo, this);
    }
    updateTestSurface();
    if (!mIsInNIS)
        updateTrackPath();
    updateAIPath();
    updateFinishTest();
    if (!mIsInNIS)
        mMetrix->update();
    updateFocus();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit11__6cRider);
#ifdef SKIP_ASM
void cRider::updateSplit11()
{
    if (mGroundPolyId != tResourceID::Invalid())
        mGroundMaterial = SSXApp->Game->SectionMan->getBESectionIDFromWorldSectionID(
                mGroundPolyId.m_bfRID.m_uiSectionID);
    cRenderStateMan::update((eRenderStateQueryId)getAIIndex(), mGroundContactPoint.x, mGroundContactPoint.y, -99999.0f);
    cPlayerLights* lights = mRiderHandler;
    lights->Clear();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateSplit12__6cRider);
#ifdef SKIP_ASM
// Smooths the slope of the ground: 15 % of the way a tick.
void cRider::updateSplit12()
{
    cAudioInterface::bxAudio()->UpdateAudioWorldPainter(this);
    if (isGroundNormalValid()) {
        t2Vector normalXY(mGroundNormal.x, mGroundNormal.y);
        float slope = ATan2F(SqrtF(normalXY.x * normalXY.x + normalXY.y * normalXY.y), mGroundNormal.z);
        float delta = slope - mSmoothedHeading;
        if (delta > 3.1415927f)
            delta -= 6.2831855f;
        else if (delta < -3.1415927f)
            delta += 6.2831855f;
        mSmoothedHeading += delta * 0.15f;
    }
    updateDangerLevel();
}
#endif

//100%
INCLUDE_ASM("ai/rider", alignRiderAxis__6cRiderRC8t4VectorT1ff);
#ifdef SKIP_ASM
// invert, but compiled otherwise.
static inline tQuaternion conjugate(const tQuaternion& q)
{
    tQuaternion r(q.w, -q.x, -q.y, -q.z);
    return r;
}

// Turns the rider towards an up and, unless it is the zero vector, a front direction: @p rateFactor of the way a
// second, at most @p maxRate radians a second.
void cRider::alignRiderAxis(const t4Vector& desUp, const t4Vector& desFront, float rateFactor, float maxRate)
{
    tQuaternion desRot = getOrientation().Q;
    desRot.prerotateto(getOrientation().Q.getZAxis(), desUp);
    if (desFront != t4vect_Zero) {
        t4Vector front = desRot.invxform(desFront);
        desRot.prerotate(desUp, -ATan2F(front.x, front.y));
    }
    tQuaternion rot = desRot * conjugate(getOrientation().Q);
    float angle;
    t4Vector axis;
    rot.getAngleAxis(angle, axis);
    angle = MinOf(maxRate, angle * rateFactor) * kUpdateTime;
    rot = AxisAngle(axis, angle);
    getOrientation().Q = rot * getOrientation().Q;
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateLOD__6cRider);
#ifdef SKIP_ASM
// By how large the rider is on the screen: its distance, less so the narrower the view.
void cRider::updateLOD()
{
    t4Vector viewPos = *GrMan->GetView() * *getPosition();
    float z = viewPos.z;
    float sinFov, cosFov;
    fSinCos(GrMan->GetViewportFOV(), sinFov, cosFov);
    z = z * (sinFov / cosFov);
    z = z * 0.01f;
    if (z < 6.0f)
        mLOD = kLOD_Near;
    else
        mLOD = z < 10.0f ? kLOD_Mid : kLOD_Far;
}
#endif

//100%
INCLUDE_ASM("ai/rider", setDefaultIrradiance);
#ifdef SKIP_ASM
// Nothing calls it.
extern "C" void setDefaultIrradiance()
{
    tIrradianceInfo irradiance;
    cIrradiance_buildDefault(irradiance, 0);
    GrMan->SetIrradiance(irradiance, false);
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateActiveLights__6cRider);
#ifdef SKIP_ASM
// The strongest lights at the rider, out of those near it.
void cRider::updateActiveLights()
{
    t4Vector hipPos = getHipPosition();
    SSXApp->Game->WorldLightMan->IntersectLights(hipPos, mOverlapList, ActiveLights, kMaxActiveLights);
}
#endif

//100%
INCLUDE_ASM("ai/rider", SetRiderLights__6cRider);
#ifdef SKIP_ASM
// Adds up the light that falls on the rider: the place's, the sun's, the lights' nearby and those of its own effects.
void cRider::SetRiderLights()
{
    PlayerIrradiance.Clear();
    (cIrradiance&)PlayerIrradiance = *cRenderStateMan::getIrradiance(getAIIndex());
    t4Vector hipPos = getHipPosition();
    PlayerIrradiance.addSunTerm(hipPos, cRenderStateMan::RimLightIntensityOffset(getAIIndex()));
    for (int i = 0; i < kMaxActiveLights; i++) {
        if (ActiveLights[i] != 0)
            PlayerIrradiance.addWorldLight(hipPos, ActiveLights[i]);
    }
    cPlayerLights* playerLights = mRiderHandler;
    if (playerLights != 0) {
        PlayerIrradiance.addAmbient(tRGB(playerLights->mExtraAmbientLight.R, playerLights->mExtraAmbientLight.G,
                                         playerLights->mExtraAmbientLight.B));
        for (int i = 0; i < playerLights->mNumDirectionalLights; i++) {
            PlayerIrradiance.addLightFromDirection(playerLights->mDirectionalLightDirections[i],
                                                   tRGB(playerLights->mDirectionalLightColours[i].R,
                                                        playerLights->mDirectionalLightColours[i].G,
                                                        playerLights->mDirectionalLightColours[i].B));
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", renderClip__6cRider);
#ifdef SKIP_ASM
// Decides whether the rider is on screen: its box in view and no occluder in front of it; a rider whose board is
// elsewhere also by the board's box.
int cRider::renderClip()
{
    if (mRenderFlag == 0 || mLoadStep != kLoadStepDone || mHiddenNIS != 0) {
        mIsOnScreen = 0;
        return 0;
    }
    mIsOnScreen = GrMan->ClipBoundBox(mBoundsMin, mBoundsMax, GrMan->GetNetMatrix()) != GM_CLIPCODE_OUTSIDE;
    if (mUseRootPoseOverride) {
        if (!mIsOnScreen) {
            const tBoundBox& board = mRiderHandler->BoardIntersectBox;
            mIsOnScreen = GrMan->ClipBoundBox(board.MinPoint, board.MaxPoint, GrMan->GetNetMatrix())
                != GM_CLIPCODE_OUTSIDE;
        }
    }
    if (!mUseRootPoseOverride) {
        cOcclusionMan* occlusionMan = SSXApp->Game->OcclusionMan;
        if (occlusionMan->isSphereOccluded(mBoundSphere, occlusionMan->m_uiVisMask))
            mIsOnScreen = 0;
    }
    return mIsOnScreen;
}
#endif

//100%
INCLUDE_ASM("ai/rider", renderBody__6cRider);
#ifdef SKIP_ASM
// Draws the rider when on screen. Whether only the least of its animation is needed next is set with the first view.
void cRider::renderBody()
{
    if (mIsOnScreen) {
        cPlayerLights* playerLights = mRiderHandler;
        bool additivePlayer = playerLights->mPlayerIsAdditive || mUberLevel >= 11;
        bool additiveBoard = playerLights->mBoardIsAdditive || mUberLevel >= 11;
        updateLOD();
        GrMan->SetIrradiance(PlayerIrradiance, true);
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
        GrMan->SetViewportZBias(0.0f, mPosition);
        PC_HOOK(rider_draw, this, 1); // PC: online Jam: the other riders drawn as ghosts (pc/net/format.cpp)
        mAnimModel->render(mLOD, additiveBoard, additivePlayer);
        PC_HOOK(rider_draw, this, 0);
        GrMan->SetViewportZBias(0.0f, t4vect_Zero);
    }
    if (SSXApp->Game->ViewMan->m_uiCurrentView == 0 || mUpdateMinAnimOnly)
        mUpdateMinAnimOnly = !mIsOnScreen || mLOD == kLOD_Far;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", renderLights__6cRider);
#ifdef SKIP_ASM
int cRider::renderLights()
{
    if (mIsOnScreen)
        SetRiderLights();
    return 1;
}
#endif

//100%
INCLUDE_ASM("ai/rider", renderShadow__6cRider);
#ifdef SKIP_ASM
void cRider::renderShadow()
{
    if (mIsOnScreen)
        RenderShadow();
}
#endif

//100%
INCLUDE_ASM("ai/rider", renderFX__6cRider);
#ifdef SKIP_ASM
// Nothing calls it.
void cRider::renderFX()
{
    mRiderHandler->renderRiderFX();
}
#endif

//100%
INCLUDE_ASM("ai/rider", renderAttachedEmitterFX__6cRider);
#ifdef SKIP_ASM
void cRider::renderAttachedEmitterFX()
{
    mAttachedEmitterFX->render();
}
#endif

//100%
INCLUDE_ASM("ai/rider", flushActiveLights__6cRider);
#ifdef SKIP_ASM
void cRider::flushActiveLights()
{
    MEM_fill(ActiveLights, 0, sizeof(ActiveLights));
}
#endif

//100%
INCLUDE_ASM("ai/rider", drawEmptyHud2DPass);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Sets up a 2D pass over the whole screen and draws nothing in it. Nothing calls it.
// FAKEMATCH: the empty statement at the start and the unused array: probably what is left of an assert and of the text
// that was drawn here.
extern "C" void drawEmptyHud2DPass(void)
{
    do { } while (0);
    if (!cRenderToggles::m_DisableHUD) {
        cFont* debugFont = SSXApp->Game->DebugFont;
        debugFont->Scale = debugFont->BaseScale;
        GrMan->PushViewport();
        GrMan->PushView();
        GrMan->PushDrawState();
        GrMan->SetDefaultDrawState();
        GrMan->SetTexture(-1, 0);
        GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
        GrMan->SetView1(t4mat_Identity);
        GrMan->SetDrawLayer(GM_DRAWLAYER_OVERLAY15);
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
        debugFont->ShadowOffset = t2Vector(2.0f, 2.0f);
        t2Vector none;
        none.x = none.y = 0.0f;
        debugFont->ShadowOffset = none;
        GrMan->PopView();
        GrMan->PopViewport();
        GrMan->PopDrawState();
        int unused[4];
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", RenderShadow__6cRider);
#ifdef SKIP_ASM
// RenderShadow's static direction of the light, straight down, and g++'s flag for it: by their retail names, so that
// the linker finds them.
extern t3Vector lightDir __asm__("cRider_RenderShadow_lnorm");
extern int lightDirIsSet __asm__("D_004A4C00");

// mats[bone].getOffset(). The shift stays: with an index the compiler adds the two the other way round.
static inline t4Vector offsetOf(const t4Matrix* mats, int bone)
{
    return ((const t4Matrix*)((const char*)mats + (bone << 6)))->getOffset();
}

static inline void set(t3Vector& v, float x, float y, float z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

// Draws the shadow's texture, once a frame, and hands the shadow to the renderer, in each view.
void cRider::RenderShadow()
{
    if (!mShadowRendered) {
        mShadowRendered = 1;
        GrMan->PushDrawState();
        t3Vector center((offsetOf(mAnimModel->getSkelMatrices(), LeftLeg.FootSkelIndex)
                         + offsetOf(mAnimModel->getSkelMatrices(), RightLeg.FootSkelIndex)) * 0.5f);
        if (!lightDirIsSet) {
            set(lightDir, 0.0f, 0.0f, -1.0f);
            lightDirIsSet = 1;
        }
        t3Vector up(getUp());
        float boardGrey = 0.3f;
        mShadow->CalculateShadowProjection(center, up, lightDir, mAnimModel->SkelMatrices, 0);
        GrMan->SetDrawLayer(GM_DRAWLAYER_SHADOW);
        GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 20);
        GrMan->SetDepthMask(1);
        GrMan->SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
        GrMan->PushView();
        GrMan->LockFrameToTexture(mShadow->GetShadowLockTID(), 1);
        GrMan->ShadowClearLockTexture(mShadow->GetShadowLockTID(), tARGB(0.0f, 0.0f, 0.0f, 0.0f));
        if (getMotionState() == MS_Ground)
            boardGrey = 0.0f;
        t4Matrix projMat;
        Mat4Copy(&projMat, &mShadow->GetTUVProjMat());
        t4Vector scale = mShadow->GetTUVScale();
        t4Vector trans = mShadow->GetTUVTrans();
        GrMan->SetShadowCharMatrices(projMat, scale, trans);
        tARGB boardColour(1.0f, boardGrey, boardGrey, boardGrey);
        tARGB riderColour(1.0f, 0.3f, 0.3f, 0.3f);
        mAnimModel->rendershadow(3, boardColour, riderColour);
        GrMan->RestoreFrameLock();
        GrMan->PopView();
        GrMan->PopDrawState();
    }
    mShadow->AddShadow();
}
#endif

//100%
INCLUDE_ASM("ai/rider", getEventStartPos__6cRider);
#ifdef SKIP_ASM
t4Vector cRider::getEventStartPos()
{
    tPathStartpoint* startPoint = PathSys()->getStartpoint(kPATH_START_Default, mAIIndex);
    return t4Vector(startPoint->Pos, 1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/rider", getVertDangerAngleMin__6cRider);
#ifdef SKIP_ASM
// 53 degrees. isInVertZone has the number once more.
float cRider::getVertDangerAngleMin()
{
    return 0.92508197f;
}
#endif

//100%
INCLUDE_ASM("ai/rider", isInVertZone__6cRider);
#ifdef SKIP_ASM
bool cRider::isInVertZone()
{
    float angleMin = 0.92508197f;
    return mSmoothedHeading >= angleMin || mSmoothedHeading < -angleMin;
}
#endif

//100%
INCLUDE_ASM("ai/rider", isVertZoneApplicable__6cRider);
#ifdef SKIP_ASM
int cRider::isVertZoneApplicable()
{
    return isGroundNormalValid();
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateDangerLevel__6cRider);
#ifdef SKIP_ASM
// Being on a wall counts as the lowest danger there is.
void cRider::updateDangerLevel()
{
    int prevDangerLevel = DangerLevel;
    DangerLevel = SSXApp->Game->AI->getDangerMan()->GetRiderDangerLevel(mAIIndex);
    if (DangerLevel == 0 && isVertZoneApplicable() && isInVertZone())
        DangerLevel = 1;
    if (prevDangerLevel != DangerLevel)
        mMetrix->evDangerLevelChange(DangerLevel);
}
#endif

//100%
INCLUDE_ASM("ai/rider", estimateFinishTick__6cRider);
#ifdef SKIP_ASM
// Assumes the rider goes on at its average speed so far, at least 18 m/s (a little less for each place further back).
int cRider::estimateFinishTick()
{
    int now = SSXApp->Game->AI->EventTimerTick;
    float speed = (getTotalPathDistance() - mDistToFinish) / (float)now;
    if (speed < 30.0f - (float)getAIIndex())
        speed = 30.0f - (float)getAIIndex();
    return now + (int)(mDistToFinish / speed);
}
#endif

//100%
INCLUDE_ASM("ai/rider", estimateFinishScore__6cRider);
#ifdef SKIP_ASM
// Assumes the rider goes on scoring at its average so far, except over the last 10 m.
int cRider::estimateFinishScore()
{
    int score = mMetrix->Totals.TotalPoints + 1;
    float distDone = getTotalPathDistance() - mDistToFinish;
    if (distDone < 1.0f)
        distDone = 1.0f;
    float scoreRate = (float)score / distDone;
    float distLeft = mDistToFinish - 1000.0f;
    if (distLeft < 0.0f)
        distLeft = 0.0f;
    return score + (int)(distLeft * scoreRate);
}
#endif

//100%
INCLUDE_ASM("ai/rider", cRider_getMissionInt);
#ifdef SKIP_ASM
// What the world scripts ask about a rider (RiderActionFunc, RiderMetricFunc, CurrentRailFunc).
int cRider::getMissionInt(eMissionQuery query)
{
    switch (query) {
    case kMQ_Wipeout:
        return getMotionState() == MS_Wipeout;
    case kMQ_Reset:
        return getControlState() == CS_Reset;
    case kMQ_Air:
        return getMotionState() == MS_Air
               || (getMotionState() == MS_Wipeout
                   && mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air);
    case kMQ_Ground:
        return getMotionState() == MS_Ground;
    case kMQ_Railslide:
        return getMotionState() == MS_Railslide;
    case kMQ_GrabHeld:
        return getControlState() == CS_Spin && mRiderHandler->isGrabHeld();
    case kMQ_TweakHeld:
        return getControlState() == CS_Spin && mRiderHandler->isTweakHeld();
    case kMQ_UberHeld:
        return getControlState() == CS_Spin && mRiderHandler->isUberHeld();
    case kMQ_NosePress:
        return PressMode == kPM_Nose;
    case kMQ_TailPress:
        return PressMode == kPM_Tail;
    case kMQ_Boosting:
        return mBoostStrength != 0.0f;
    case kMQ_TotalPoints:
        return mMetrix->Totals.TotalPoints;
    case kMQ_NumPerfectLanding:
        return mMetrix->Totals.NumPerfectLandingBonus;
    case kMQ_NumLastSecondLanding:
        return mMetrix->Totals.NumLastSecondLandingBonus;
    case kMQ_TotalStylePoints:
        return mMetrix->Totals.TotalStylePoints;
    case kMQ_Punching:
        return mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Punch
               && mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->Events.isSet1(0)
               && !mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->Events.isSet1(1);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/rider", getIdentity__C6cRider);
#ifdef SKIP_ASM
int cRider::getIdentity() const
{
    return ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getRiderCharID(mAIIndex);
}
#endif

//100%
INCLUDE_ASM("ai/rider", getCheatIdentity__6cRider);
#ifdef SKIP_ASM
int cRider::getCheatIdentity()
{
    return ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getRiderCheatCharID(mAIIndex);
}
#endif

// Grounded predicate: motion 0, or motion 2 with owner+0x30 == 0.
//100%
INCLUDE_ASM("ai/rider", isGroundNormalValid__6cRider);
#ifdef SKIP_ASM
// The ground normal is only kept up while the rider is on the ground, on its board or tumbling.
int cRider::isGroundNormalValid()
{
    return getMotionState() == MS_Ground
           || (getMotionState() == MS_Wipeout && mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Ground);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", transport__6cRiderRC8t4Matrix);
#ifdef SKIP_ASM
// Takes the rider somewhere else at the speed it has. Each rider comes out at its own place, so that they don't
// overlap.
void cRider::transport(const t4Matrix& mat)
{
    SSXApp->Game->Replay->eventReset(mAIIndex);
    t4Vector pos = mat.getOffset();
    t4Vector offset(0.0f, 0.0f, 0.0f, 0.0f);
    int i = mAIIndex;
    if (i == 0)
        offset = t4Vector(2.0f, 0.0f, 0.0f, 0.0f);
    else if (i == 1)
        offset = t4Vector(1.0f, 0.0f, 0.0f, 0.0f);
    else if (i == 2)
        offset = t4Vector(2.0f, -2.0f, 0.0f, 0.0f);
    else if (i == 3)
        offset = t4Vector(2.0f, 2.0f, 0.0f, 0.0f);
    else if (i == 4)
        offset = t4Vector(1.0f, -2.0f, 0.0f, 0.0f);
    else if (i == 5)
        offset = t4Vector(2.0f, 1.0f, 0.0f, 0.0f);
    offset = mat * offset * 100.0f;
    pos += offset;
    t4Vector front = mat * t4vect_XAxis;
    mMetrix->evReset(true);
    setMotionState(MS_Ground);
    setControlState(CS_Cruise);
    cancelRiderTransitions();
    SSXApp->Game->ViewMan->PlayerCamera[0]->Controller->snap(getAIIndex());
    float speed = Vec4Length(mVelocity);
    putAt(pos, front, 0.0f, kAID_CruiseFwd);
    mVelocity = getFront() * speed;
    mRiderHandler->resetRiderFX();
    mAttachedEmitterFX->clearDisableSnowTrailSpray();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/rider", initForMission__6cRiderRC8t4Matrix);
#ifdef SKIP_ASM
// Sits the rider down in a mission's start gate.
void cRider::initForMission(const t4Matrix& mat)
{
    SSXApp->Game->Replay->eventReset(mAIIndex);
    t4Vector pos = mat.getOffset();
    t4Vector front = mat * t4vect_XAxis;
    mMetrix->evReset(true);
    setMotionState(MS_Static);
    setControlState(CS_Void);
    putAt(pos, front, 0.0f, kAID_CruiseFwd);
    mRiderHandler->GateState = cGateControl::kGS_Sit;
    setControlState(CS_Gate);
    cancelRiderTransitions();
    mRiderHandler->resetRiderFX();
    mAttachedEmitterFX->clearDisableSnowTrailSpray();
    if (hasView())
        SSXApp->Game->ViewMan->PlayerCamera[mViewIndex]->ChaseController->snapCurrent();
}
#endif

//100%
INCLUDE_ASM("ai/rider", resetForMission__6cRider);
#ifdef SKIP_ASM
// The reset control takes the rider back to the start of the mission, into the gate.
void cRider::resetForMission()
{
    mRiderHandler->IsAutoReset = 1;
    setControlState(CS_Reset);
    setMotionState(MS_Static);
    mRiderHandler->GateState = cGateControl::kGS_GateRock;
}
#endif

//100%
INCLUDE_ASM("ai/rider", OnStartObjectUse__6cRideri);
#ifdef SKIP_ASM
// A script (NIS) takes the rider over: it leaves the race and goes to where the script has it.
void cRider::OnStartObjectUse(int playerID)
{
    tSSXFrameActor frameInfo;
    cScriptObjRider::OnStartObjectUse(playerID);
    setControlState(CS_Void);
    setMotionState(MS_Static);
    mRiderAnim->reset();
    mRiderAnim->play(kAID_CruiseFwd, false, -1.0f);
    mIsInNIS = 1;
    mWasFlipped = IsRidingFakie;
    mHasTriggeredSpeechEvents = 0;
    for (int i = 0; i < 4; i++)
        mSoundHandles[i] = -1;
    tSSXHeaderActor* header = GetSSXActorHeader(mpEntity);
    mNISShowBoardVisualFX = header->isRidingBoard != 0;
    mOnGroundNIS = 1;
    mHiddenNIS = header->hidden != 0;

    GetSSXActorFrame(mpEntity, &frameInfo);
    mScriptCurrPosOffset = t4Vector(frameInfo.posX, frameInfo.posY, frameInfo.posZ, 1.0f);
    mScriptCurrRotX = deg2rad(frameInfo.rotX);
    mScriptCurrRotY = deg2rad(frameInfo.rotY);
    mScriptCurrRotZ = deg2rad(frameInfo.rotZ);
    mPosition = mBaseTransform * mScriptCurrPosOffset;
    tQuaternion rot;
    float baseRotY = mBaseRotY;
    float baseRotX = mBaseRotX;
    EulerToQuat(rot, 0.0f, mScriptCurrRotY + baseRotY, mScriptCurrRotX + baseRotX);
    float baseRotZ = mBaseRotZ;
    getOrientation().Q = AxisAngle(t4vect_ZAxis, mScriptCurrRotZ + baseRotZ - 1.5707964f);
    getOrientation().Q = rot * getOrientation().Q;
    updateOrientationImplicit();
    mVelocity = t4vect_Zero;
    mLastSpeed = 0.0f;
    mRiderHandler->resetRiderFX();
    resetSliders();

    mAnimModel->enablePart(5, 0);
    mAnimModel->enablePart(6, 0);
    mAnimModel->enablePart(8, 0);
    mAnimModel->enablePart(9, 0);
    mAnimModel->disablePart(4, 0);
    mAnimModel->disablePart(7, 0);
    if (header->hideIllegalBoltOn) {
        cBEBoltInterface* boltInterface = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
        cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
        cBECharProfileDB* profile = boltInterface->getRiderCharProfile(mAIIndex);
        int charID = getIdentity();
        int numBolts = boltDB->getNumCharBolts(charID);
        tBEBoltDef* bolt = boltDB->getCharBolts(charID);
        for (int i = 0; i < numBolts; i++, bolt++) {
            int part = bolt->modelPart;
            if (part >= 0 && (bolt->flags & tBEBoltDef::kFlag_HiddenInNIS)
                && (profile->findBolt(bolt->id)->flags & tBEProfileBolt::kFlag_Visible)) {
                mAnimModel->disablePart(part, 0);
                mAnimModel->disablePart(part, 1);
                mAnimModel->disablePart(part, 2);
                mAnimModel->disablePart(part, 3);
            }
        }
    }
    setupBoostWarp(false, false);
}
#endif

//100%
INCLUDE_ASM("ai/rider", OnEndObjectUse__6cRideri);
#ifdef SKIP_ASM
static inline cAnimModel* modelOf(cRider* rider)
{
    return rider->mAnimModel;
}

static inline void showPart(cRider* rider, int part, int lod)
{
    modelOf(rider)->enablePart(part, lod);
}

// The script lets the rider go: it is set up anew and what OnStartObjectUse hid comes back.
void cRider::OnEndObjectUse(int playerID)
{
    cScriptObjRider::OnEndObjectUse(playerID);
    if (!PC_HOOK_HANDLED(net_podium_reset, this)) // PC: online, the podium's end: the race's rider stays (pc/net)
        initAlways();
    if (mHasTriggeredSpeechEvents)
        func_002A1BD0(cAudioInterface::bxAudio());
    mNISShowBoardVisualFX = 0;
    mLastSpeed = 0;
    mIsInNIS = 0;
    mHiddenNIS = 0;
    mOnGroundNIS = 1;
    mAnimModel->disablePart(5, 0);
    mAnimModel->disablePart(6, 0);
    mAnimModel->disablePart(8, 0);
    mAnimModel->disablePart(9, 0);
    mAnimModel->disablePart(11, 0);
    mAnimModel->enablePart(4, 0);
    mAnimModel->enablePart(7, 0);
    if (GetSSXActorHeader(mpEntity)->hideIllegalBoltOn) {
        cBEBoltInterface* boltInterface = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
        cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
        cBECharProfileDB* profile = boltInterface->getRiderCharProfile(mAIIndex);
        int charID = getIdentity();
        int numBolts = boltDB->getNumCharBolts(charID);
        tBEBoltDef* bolt = boltDB->getCharBolts(charID);
        for (int i = 0; i < numBolts; i++, bolt++) {
            int part = bolt->getModelPart();
            if (part >= 0 && (bolt->flags & tBEBoltDef::kFlag_HiddenInNIS)) {
                if (profile->getBoltFlags(bolt->id) & tBEProfileBolt::kFlag_Visible) {
                    showPart(this, part, 0);
                    showPart(this, part, 1);
                    showPart(this, part, 2);
                    showPart(this, part, 3);
                }
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        if (mSoundHandles[i] >= 0)
            cAudioInterface::bxAudio()->BANKMONITOR_StopHandle(mSoundHandles[i], 1, 0.0f);
        mSoundHandles[i] = -1;
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", OnInSeqUpdate__6cRiderP19cScriptPlayerEntityiffi);
#ifdef SKIP_ASM
void cRider::OnInSeqUpdate(cScriptPlayerEntity* pEntity, int type, float currFrame, float frameDelta, int eventBits)
{
    if (mIsInNIS) {
        tSSXFrameActor frameInfo;
        GetSSXActorFrame(pEntity, &frameInfo);
        DoInSeqAnimUpdate(&frameInfo, currFrame, frameDelta, eventBits);
        DoInSeqSoundUpdate(&frameInfo, currFrame, frameDelta, eventBits);
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", OnInSeqKeyEvent__6cRiderP19cScriptPlayerEntityifi);
#ifdef SKIP_ASM
// Has the script's lines spoken: the rider's own (ids below 100) and those that need another rider as their subject.
void cRider::OnInSeqKeyEvent(cScriptPlayerEntity* pEntity, int type, float currFrame, int eventBits)
{
    tSSXFrameActor frameInfo;
    if (eventBits & 0x10) {
        GetSSXActorFrame(pEntity, &frameInfo);
        for (int i = 0; i < frameInfo.numSpeechEvent; i++) {
            tSpeechEvent* event = &frameInfo.pSpeechEventArray[i];
            int eventID = event->eventID;
            if (eventID == 102)
                continue;
            if (eventID < 100) {
                cAudioInterface::bxAudio()->HandleRiderSpeechMessage(eventID, this);
                mHasTriggeredSpeechEvents = 1;
            } else {
                eventID -= 100;
                cSSXAudio* audio = cAudioInterface::bxAudio();
                cRider* subject = ScriptEngine->GetSubjectRider(*(signed char*)event->pCustom, pEntity->mpOwner);
                audio->HandleSubjectSpeechEvent(eventID, this, subject);
                mHasTriggeredSpeechEvents = 1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", GetNISEndPosition__6cRider);
#ifdef SKIP_ASM
// Where the script says the rider is to go on from, on the ground there, or high above it in the backcountry.
t4Vector cRider::GetNISEndPosition()
{
    if (mInUse <= 0)
        return mPosition;
    float height = 0.0f;
    tSSXHeaderActor* header = GetSSXActorHeader(mpEntity);
    t4Vector pos = mPosition;
    switch (header->scriptEndLocation) {
    case 0:
        break;
    case 1:
        pos = t4Vector(PathSys()->getStartpoint(kPATH_START_Default, mAIIndex)->Pos, 1.0f);
        break;
    case 2:
        pos = t4Vector(PathSys()->getStartpoint(kPATH_START_Session, 0)->Pos, 1.0f);
        break;
    case 3:
        switch (SSXApp->Game->SectionMan->mBELocationID) {
        case kLOCATION_HUB_A:
        case kLOCATION_HUB_B:
        case kLOCATION_HUB_C:
        case kLOCATION_HUB_D:
        case kLOCATION_HUB_E:
            pos = t4Vector(PathSys()->getStartpoint(kPATH_START_Session, 0)->Pos, 1.0f);
            break;
        case kLOCATION_ABC1:
        case kLOCATION_DBC2:
        case kLOCATION_EBC3:
            pos = t4Vector(PathSys()->getStartpoint(kPATH_START_Session, mAIIndex)->Pos, 1.0f);
            break;
        default:
            pos = t4Vector(PathSys()->getStartpoint(kPATH_START_Session, 1)->Pos, 1.0f);
            break;
        }
        break;
    case 4:
        pos = t4Vector(PathSys()->getStartpoint(kPATH_START_Session, mAIIndex)->Pos, 1.0f);
        height = kDropOffHeight;
        break;
    }
    t4Vector p0 = pos + kPutAtLineBot * t4vect_ZAxis;
    t4Vector p1 = pos + kPutAtLineTop * t4vect_ZAxis;
    tIntersectInfo ti;
    cWorldLine w(p0, p1, kPutAtIdealParam, kIntPrecision_High);
    if (SSXApp->Game->BXNash->terrainIntersect(w, ti, 0) >= 0.0f)
        pos = ti.Ipos;
    pos += height * t4vect_ZAxis;
    return pos;
}
#endif

//100%
INCLUDE_ASM("ai/rider", EulerToQuat__6cRiderR11tQuaternionfff);
#ifdef SKIP_ASM
// Rolls about X first, then pitches about Y, then turns about Z.
void cRider::EulerToQuat(tQuaternion& quat, float heading, float pitch, float roll)
{
    tQuaternion q;
    float sinRoll, cosRoll, sinPitch, cosPitch, sinHeading, cosHeading;
    fSinCos(roll * 0.5f, sinRoll, cosRoll);
    fSinCos(pitch * 0.5f, sinPitch, cosPitch);
    fSinCos(heading * 0.5f, sinHeading, cosHeading);
    float cc = cosPitch * cosHeading;
    float ss = sinPitch * sinHeading;
    q.w = cosRoll * cc + sinRoll * ss;
    q.x = sinRoll * cc - cosRoll * ss;
    q.y = cosRoll * sinPitch * cosHeading + sinRoll * cosPitch * sinHeading;
    q.z = cosRoll * cosPitch * sinHeading - sinRoll * sinPitch * cosHeading;
    quat = q;
}
#endif

//100%
INCLUDE_ASM("ai/rider", cRider_SetNISGroundVectors);
#ifdef SKIP_ASM
// Looks for the ground under a rider that a script moves, for its spray, its tracks and its sounds.
void cRider::SetNISGroundVectors(t4Vector* pRiderPos)
{
    float speed = Vec4Length(*getVelocity());
    float leanOffset = mAnimModel->ScaleVect.x * (Lean.cur * 45.0f);
    t4Vector pos = *pRiderPos + mGroundSide * leanOffset;
    t4Vector p0 = pos + mGroundNormal * -100.0f;
    t4Vector p1 = pos + mGroundNormal * 200.0f;
    tIntersectInfo ti;
    cWorldLine w(p0, p1, 0.5f, kIntPrecision_High);
    float param = mOverlapList->terrainIntersect(w, ti, 0);
    LastGroundNormal = mGroundNormal;
    if (param > 0.0f && ti.Patch != 0) {
        mGroundPolyId = ti.Patch->m_RID;
        PatchUV.x = ti.u;
        PatchUV.y = ti.v;
        SurfaceFlags = ti.Patch->m_sSurfaceFlags;
    } else {
        mGroundPolyId = tResourceID::Invalid();
    }
    if (param < 0.0f) {
        mOnGroundNIS = 0;
        mGroundNormal = t4vect_ZAxis;
        GroundVelocity = t4vect_Zero;
        mGroundForward = Vec4Normalize(getFront() - mGroundNormal * Vec4Dot(getFront(), mGroundNormal));
        mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
        mSurfaceType = eST_Default;
        mAudioBraking = 0.0f;
        mAudioEdging = 0.0f;
        mAudioPressure = 0.0f;
        mAudioSpeed = 0.0f;
        mLastSpeed = speed;
        return;
    }
    if (mNISShowBoardVisualFX && !mOnGroundNIS)
        mRiderHandler->recordSprayBurst(&ti, &ti.Inorm, ti.Stype, Vec4Length(ti.Ivel));
    mOnGroundNIS = 1;
    mSurfaceType = ti.Stype;
    if (ti.Stype == eST_Undefined)
        mSurfaceType = eST_Default;
    mGroundNormal = ti.Inorm;
    mGroundContactPoint = ti.Ipos;
    GroundVelocity = ti.Ivel;
    mGroundForward = Vec4Normalize(getFront() - mGroundNormal * Vec4Dot(getFront(), mGroundNormal));
    mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
    SnowOffset = Vec4Dot(pos - ti.Ipos, mGroundNormal);
    // Retail's sign: the sound of braking comes as the rider speeds up. On Tour has the same.
    float speedDrop = mLastSpeed - speed;
    mAudioBraking = 0.0f;
    if (speedDrop < mAudioBraking) {
        mAudioBraking = -speedDrop * 0.0036000002f;
        if (1.0f < mAudioBraking)
            mAudioBraking = 1.0f;
    }
    mAudioSpeed = speed * 0.00072f;
    if (1.0f < mAudioSpeed)
        mAudioSpeed = 1.0f;
    mLastSpeed = speed;
    mAudioPressure = 0.3f;
    mAudioEdging = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/rider", DoInSeqAnimUpdate__6cRiderP14tSSXFrameActorffi);
#ifdef SKIP_ASM
// Animates and moves a rider that a script has taken over. @p eventBits: 1 the script starts something on this frame,
// 2 it ends something.
void cRider::DoInSeqAnimUpdate(tSSXFrameActor* pFrameInfo, float currFrame, float frameDelta, int eventBits)
{
    if (eventBits & 1) {
        if (pFrameInfo->numMainAnim == 0)
            return;
        tMainAnim* pCurrMainAnim = pFrameInfo->pMainAnimList;
        tTagCustomMainAnim* pCurrMainAnimCustom = pCurrMainAnim->pCustom;
        if ((float)pCurrMainAnim->data.scriptStartFrame != currFrame)
            return;
        float startTime = pCurrMainAnim->data.currObjectFrame * kUpdateTime;
        int animID;
        int sourceID;
        ScriptAnimIDToGameAnimInfo(pCurrMainAnim->data.objectID, animID, sourceID);
        tAnimID gameAnimID;
        gameAnimID.AnimID = animID;
        gameAnimID.SourceID = sourceID;
        if (pCurrMainAnimCustom->alignBody) {
            // Turn and move the rider to where the animation begins with its hips where they are now.
            tAnimBlendFrame frame = mRiderAnim->getAIAnimFrame(kAID_ScripterBody, startTime, gameAnimID.word());
            tPose animPose = mAnimModel->getFrameRoot(frame, 0);
            tPose hipsPose;
            hipsPose.P = mAnimModel->getBoneOffset(mBoneHips);
            hipsPose.Q = mAnimModel->getBoneQuaternion(mBoneHips);
            tPose align = hipsPose * animPose.invert();
            getOrientation() = getOrientation() * align;
            updateOrientationImplicit();
            mRiderAnim->changeOrientationOffset(align.invert());
        }
        if (pCurrMainAnimCustom->applySGOffsets) {
            float kneeOffset = getStartGateKneeOffset();
            KneeOffset.target = kneeOffset;
            KneeOffset.rate = 0;
            KneeOffset.cur = kneeOffset;
            mPosition += getFront() * getStartGateHorizOffset();
            updateOrientationImplicit();
        }
        int isFlipped = pCurrMainAnimCustom->isFlipped != 0;
        if (isFlipped != mWasFlipped) {
            float headingOffset = 0.0f;
            if (isFlipped)
                headingOffset = 3.1415927f;
            mRiderAnim->changeHeadingOffset(headingOffset);
            mWasFlipped = isFlipped;
        }
        float blendInFrames = pCurrMainAnim->data.blendInFrames;
        mRiderAnim->FrameRateFactor = pCurrMainAnim->data.playRate;
        mRiderAnim->playFromAnimID(kAID_ScripterBody, gameAnimID.word(), blendInFrames * kUpdateTime);
        mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->setSubAnimTime(0, startTime);
        mRiderAnim->setupAnimation(0);
        mRiderAnim->FrameRateFactor = 1.0f;
    } else if ((eventBits & 2) && pFrameInfo->numMainAnim == 0) {
        mRiderAnim->play(kAID_CruiseFwd, false, -1.0f);
    }

    // Move and turn the rider by as much as the script did since the last frame.
    t4Vector prevPosOffset = mScriptCurrPosOffset;
    mScriptCurrPosOffset = t4Vector(pFrameInfo->posX, pFrameInfo->posY, pFrameInfo->posZ, 1.0f);
    float prevRotX = mScriptCurrRotX;
    float prevRotY = mScriptCurrRotY;
    float prevRotZ = mScriptCurrRotZ;
    t4Vector prevPos = mPosition;
    mScriptCurrRotX = deg2rad(pFrameInfo->rotX);
    mScriptCurrRotY = deg2rad(pFrameInfo->rotY);
    mScriptCurrRotZ = deg2rad(pFrameInfo->rotZ);
    mPosition += mBaseTransform * (mScriptCurrPosOffset - prevPosOffset);
    mVelocity = mPosition - prevPos;
    tQuaternion deltaRot;
    EulerToQuat(deltaRot, mScriptCurrRotZ - prevRotZ, mScriptCurrRotY - prevRotY, mScriptCurrRotX - prevRotX);
    getOrientation().Q = deltaRot * getOrientation().Q;
    updateOrientationImplicit();

    t4Vector* boardPos = &mAnimModel->SkelPoses[mBoneBoardRoot].pos;
    t4Vector prevBoardPos = *boardPos;
    updateAnimation(frameDelta);
    updateSkeleton();
    if (mNISShowBoardVisualFX)
        mVelocity = *boardPos - prevBoardPos;
    if (frameDelta > 0.0f) {
        mVelocity.x = mVelocity.x / frameDelta;
        mVelocity.y = mVelocity.y / frameDelta;
        mVelocity.z = mVelocity.z / frameDelta;
    }

    tEventFlags* events = &mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->Events;
    if (events->isJustSet(0)) {
        mAnimModel->enablePart(11, 0);
        events->clear1(0);
    } else if (events->isJustSet(1)) {
        mAnimModel->disablePart(11, 0);
        events->clear1(1);
    }

    t4Vector hipsPos = mAnimModel->getSkelPose(mBoneHips).P;
    hipsPos.z = mPosition.z;
    updateBoundBox(&hipsPos);
    updateCollideInfo();
}
#endif

//100%
INCLUDE_ASM("ai/rider", cancelRiderTransitions__6cRider);
#ifdef SKIP_ASM
void cRider::cancelRiderTransitions()
{
    cGame* game = SSXApp->Game;
    if (game->ViewMan != 0 && mViewIndex >= 0) {
        if (game->getTransitionMan(mViewIndex)->mCurrentInitiator == eTransitionInitiator_Rider)
            SSXApp->Game->getTransitionMan(mViewIndex)->EndTransition();
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", applyBoost__6cRiderRC8t4Vector);
#ifdef SKIP_ASM
void cRider::applyBoost(const t4Vector& f)
{
    Vec4AddInPlaceSplitNoClobber(mVelocity, f);
    if (getMotionState() == MS_Air)
        mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kph2cps(120.0f));
}
#endif

//100%
INCLUDE_ASM("ai/rider", doFinishEvent__6cRider);
#ifdef SKIP_ASM
// The rider crossed the line, or its race is over for another reason (mDidNotFinish).
void cRider::doFinishEvent()
{
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0 && !mDidNotFinish && mIsHuman) {
        if (mIsLocal)
            gameComm->mLocalFinishedRace = 1;
        else
            gameComm->mRemoteFinishedRace = 1;
    }
    mMetrix->evFinishRace();
    mFinishTick = SSXApp->Game->AI->EventTimerTick + mPenaltyTicks;
    if (mFinishTime < 0.0f)
        mFinishTime = 0.0f;
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    gameModeMan->raceFinish(getAIIndex(), &mMetrix->Totals);
    if (hasView())
        SSXApp->Game->ViewMan->PlayerCamera[mViewIndex]->ChaseController->switchCamera_EndRace();
    cAudioInterface::bxAudio()->OnFinishEvent(this);
    if (mDidNotFinish == true)
        ShouldCelebrateAtFinish = 0;
}
#endif

//100%
INCLUDE_ASM("ai/rider", updateFinishTest__6cRider);
#ifdef SKIP_ASM
// Ends a human's race when the event's time is up. True when the rider's race is over.
bool cRider::updateFinishTest()
{
    if (isHuman() && !isPastLine()) {
        cBE::getBE()->getInterface(kInt_Newrace);
        if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE)
            return isPastLine();
        cSSXApp* app = SSXApp;
        cGameModeMan* gameModeMan = app->GameModeMan;
        if (gameModeMan->bIsTimedEvent && ((cBERules_mRules.MyRules.Flags >> 9) & 1) == 0) {
            int now = app->Game->AI->EventTimerTick;
            int secs = fptoui((float)gameModeMan->uiTimeLimit * kUpdateTime);
            PC_HOOK(net_rider_clock, this, &secs); // PC: online Jam: each rider's own clock (pc/net/format.cpp)
            if (secs * kFrameUpdateHz < now) {
                mDidNotFinish = 1;
                doFinishEvent();
                cAudioInterface::bxAudio()->SpeakArcadeResult(this, 2);
                return isPastLine();
            }
        }
        if (mDidNotFinish == true && SSXApp->Game->mCurrentStateID == kGFSM_Riding)
            doFinishEvent();
    }
    return isPastLine();
}
#endif

//100%
INCLUDE_ASM("ai/rider", quitEvent__6cRider);
#ifdef SKIP_ASM
void cRider::quitEvent()
{
    if (!isPastLine()) {
        mDidNotFinish = 1;
        cGameModeMan::bGiveUp[getAIIndex()] = 1;
    }
}
#endif

//100%
INCLUDE_ASM("ai/rider", cRider_DoInSeqSoundUpdate);
#ifdef SKIP_ASM
// Plays the sounds the script has at this frame (eventBits & 1), or stops those that are no longer in its list (& 2).
void cRider::DoInSeqSoundUpdate(tSSXFrameActor* pFrameInfo, float currFrame, float frameDelta, int eventBits)
{
    int* handles = mSoundHandles;
    cSSXAudio* audio = cAudioInterface::bxAudio();
    int i;
    for (i = 0; i < 4; i++) {
        if (handles[i] >= 0 && audio->BANKMONITOR_GetHandle(handles[i], 1) == 0)
            handles[i] = -1;
    }
    if (eventBits & 1) {
        for (tSound* sound = pFrameInfo->pSoundList; sound != 0; sound = sound->pNext) {
            if (sound->data.scriptStartFrame != currFrame)
                return;
            int patch, bank;
            ScriptSoundIDToGameSoundInfo(sound->data.objectID, patch, bank);
            audio->SFX_Begin(bank, patch);
            audio->OPTS_Vol(sound->pCustom->volume);
            audio->OPTS_VolControl(audio->GetCurrAppliedVolumePtr(keVolumeControl_Character, 0));
            audio->OPTS_Position(&mPosition);
            audio->OPTS_Viewport(audio->GetClosestCamera1(this));
            int handle = audio->SFX_End();
            int& slot = handles[sound->data.trackIndex];
            slot = handle;
        }
    } else if (eventBits & 2) {
        int stopped[4];
        for (i = 0; i < 4; i++)
            stopped[i] = 1;
        for (tSound* sound = pFrameInfo->pSoundList; sound != 0; sound = sound->pNext)
            stopped[sound->data.trackIndex] = 0;
        for (i = 0; i < 4; i++) {
            if (stopped[i] && handles[i] >= 0) {
                audio->BANKMONITOR_StopHandle(handles[i], 1, 0.0f);
                handles[i] = -1;
            }
        }
    }
}
#endif
