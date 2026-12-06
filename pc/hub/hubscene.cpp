// pc/hub/hubscene.cpp: round H4's rider scene (notes/online/HUB.md sections 4 and 17). Host build only.
//
// The hub's party page, the lobby and Match found show their riders as 3D front-end riders standing in a shallow arc
// on the front end's backdrop, each in its player's look, with a name tag above the head. The riders are the front
// end's own (cFERiderManager, six on the host: fe/feridermanager.h), so they load, update and draw on the manager's
// path, as character select's do:
//   - you are FE rider 0 on profile 0: your career gear, the gear Customize edits;
//   - the other players are FE riders 2-5, then 1, each on a look profile (kPcHubLookProfile + its FE rider index):
//     hook look_profile (cBEBoltInterface::getCharProfile) answers those with a character record built here from the
//     member's look (their equipped bolt ids), so the bolt file cache, the file-index table and the bolt-on effects
//     see a profile like any other;
//   - FE rider 1 (player 2's) is handed back when the scene ends: purged, its profile 1 again.
// A rider reloads only when its character or look changes. The camera is character select's; each screen gives the
// canvas rects ("stages") its riders stand in, and the scene places them by unprojecting from the canvas, so they
// keep to the free space at any aspect.
#include <stdio.h>
#include <string.h>

#define HOST 1
#define SKIP_ASM 1      // the game headers here (ssxapp.h) would include the PS2 build's asm labels
#include "hub.h"
#include "hubui.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintbolt.h"
#include "bx/math3d.h"
#include "camera/camera.h"
#include "fe/feboltfilemanager.h"
#include "fe/fereal.h"
#include "fe/ferider.h"
#include "fe/feridermanager.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"
#include "../../host/plat/hostlog.h"

extern "C" void cSimpleCamera_setupCamWithPosAndTarget(void* cam, t4Vector* pos, t4Vector* target);
extern "C" void cRiderAnimBase_reset(void* anim);
extern "C" void cRiderAnimBase_play(void* anim, int id, int a2, float t);
extern "C" void* cBEBoltInterface_getCharProfile(void* self, int profileIndex, int characterId);
extern "C" bool cBECharProfileDB_setBoltVisible(void* prof, int idx, int on);
extern "C" int cBECharProfileDB_showDefaultBolts(void* prof);
extern "C" bool cBECharProfileDB_reapplyBoltRules(void* prof, int* out);
extern int kBolt_Num;
// <stdlib.h> / <math.h> clash with the game's common.h (int64_t): declared here, as other pc/ units do
extern "C" char* getenv(const char* name);
extern "C" double atof(const char* s);
extern "C" void* calloc(unsigned int n, unsigned int size);
extern "C" float sinf(float x);
extern "C" float cosf(float x);
extern "C" float tanf(float x);
extern "C" float atanf(float x);
extern "C" void* cBEBoltInterface_getThis(void);
extern "C" int BXFILE_sizez(const char* name);
extern cBoltFileIndexManager* cBoltFileIndexManager_instance;

namespace {

enum {
    kAnimIdle = 434,            ///< character select's idle (cFEStateCharSelect::updateCharacter3DPos)
    kRiders = cFERiderManager::kMaxHumans,
    kOrder = 6,                 ///< FE riders in the order the scene takes them: you, then the others
    /// FE riders loading at once, at most: Multi Play's character select loads its two together. The bolt file
    /// index (cBoltFileIndexManager: 400 nodes, one per profile and item while its files load) holds two riders
    /// loading every item of their characters (about 125 nodes each); five or six at once (you join a full lobby) ran
    /// it out, a lost entry left a rider without its model files, and compileModel read an empty model (HUB.md 17.5).
    kMaxLoading = 2
};
const int kFeOrder[kOrder] = {0, 2, 3, 4, 5, 1};
const float kTall = 178.0f;     ///< a rider's height in world units, feet to the top of the head (measured, frames)
const float kCamY = 200.0f;     ///< character select's camera: (0, 200, 0) looking at the origin, 25 degrees

/** A look profile's character record (one per FE rider; index 0 unused: you are on profile 0). */
struct LookRecord {
    cBECharProfileDB* rec;
    short* map;                 ///< its own bolt map (kBolt_Num entries), so a career reload cannot free it
    int character;
    bool used;
};
LookRecord gLook[kRiders];

/** What an FE rider shows, and where it is in loading it. */
struct Slot {
    int character;              ///< -1: none
    unsigned int lookHash;      ///< of the look it was loaded with
    bool posed, animStarted, shownLogged;
    int profile;                ///< the profile it loads on (rider 0: 0, or its look profile when the career's
                                ///< gear names a missing texture file: Arm)
    unsigned int armedMs;       ///< when its load was armed (the load time in the log)
    int armedFrame;
    float x, y, z, ang;         ///< where it stands (world)
    float headX, headY, scale;  ///< canvas: the tag's anchor and the rider's px per world unit
};
Slot gSlot[kRiders];
bool gActive;                   ///< the scene shows this frame (a screen called PcHubScene)
bool gRider1Taken;              ///< FE rider 1 wears a look profile
int gShownCount;

cFERiderManager* Manager()
{
    cFE* fe = SSXApp ? SSXApp->RealFE : 0;
    return fe ? &fe->mRiderManager : 0;
}

cBECharProfileDB* Profile0(int character)
{
    return (cBECharProfileDB*)cBEBoltInterface_getCharProfile(0, 0, character);
}

unsigned int Hash(const unsigned short* items, int character)
{
    unsigned int h = 2166136261u ^ (unsigned int)(character + 1);
    for (int i = 0; items && i < kPcHubLookItems && items[i]; i++)
        h = (h ^ items[i]) * 16777619u;
    return h;
}

/** The career gear's hash for @p character (rider 0 reloads when Customize changed it). */
unsigned int CareerHash(int character)
{
    unsigned short items[kPcHubLookItems];
    PcHubLookOf(character, items);
    return Hash(items, character);
}

/**
 * The first bolt of @p character whose texture file an FE rider would request but the disc does not have, on
 * @p profile (its record @p rec, the one cBEBoltInterface::getCharProfile answers for it): the shown items
 * (cFERider::loadTextures) and model group 6 (queueLoadExtraTextures, loadAll). A texture's name is a pattern that
 * cBEBoltInterface::buildBoltModelFileName fills from the other shown items of its model group: an outfit the equip
 * screen never offers can leave a '$' in it (elise_Boot_$$$_A01.ssh) or fill it from an item of another shape
 * (moby_Hats_A01_ssh.ssh). The bolt file cache then "loads" a file of 0 bytes and the rider reads that block as the
 * texture's shape package (the first cause of HUB.md 17.5), so a look must not show such an outfit.
 * @return the bolt id, or -1 when every file is on the disc
 */
int MissingTextureBolt(int profile, int character, const cBECharProfileDB* rec)
{
    cBEBoltInterface* iface = (cBEBoltInterface*)cBEBoltInterface_getThis();
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    if (!iface || !db || !rec || !rec->mpBoltsMap)
        return -1;
    tBEBoltDef* def = db->getCharBolts(character);
    int n = db->getNumCharBolts(character);
    char name[256];
    for (int i = 0; i < n; i++, def++) {
        int at = def->id >= 0 && def->id < kBolt_Num ? rec->mpBoltsMap[def->id] : -1;
        bool shown = at >= 0 && (rec->mBolts[at].flags & 0x10);
        if ((shown || def->modelGroup == 6) && iface->buildBoltModelFileName(profile, character, def, name)
            && (strchr(name, '$') || BXFILE_sizez(name) <= 0))
            return def->id;
    }
    return -1;
}

/**
 * Shows bolt @p id on look record @p rec (look profile @p profile, @p character) by the equip screen's own rule
 * (cBEBoltInterface::trySetBoltVisible's steps on this record): the change stays only when the record is still a valid
 * outfit (items it replaces go off) and every texture file the rider would load is on the disc
 * (MissingTextureBolt).
 * @return true when kept
 */
bool ShowBolt(int profile, int character, cBECharProfileDB* rec, int id)
{
    tBEProfileBolt save[525];
    memcpy(save, rec->mBolts, sizeof save);
    if (cBECharProfileDB_setBoltVisible(rec, id, 1)) {
        int at = rec->mpBoltsMap[id];
        if (at >= 0)
            rec->mBolts[at].flags |= 0x10;
        if (cBECharProfileDB_showDefaultBolts(rec)) {
            int n = 0;
            if (cBECharProfileDB_reapplyBoltRules(rec, &n) && (n == 0 || cBECharProfileDB_showDefaultBolts(rec))
                && MissingTextureBolt(profile, character, rec) < 0)
                return true;
        }
    }
    memcpy(rec->mBolts, save, sizeof save);
    return false;
}

/** Whether FE rider @p r is loading: armed (the deferred init to come) or not yet through its models, textures and
 * parts (cFERider::update's steps). */
bool Loading(const cFERider* r)
{
    bool done = r->mDoneLoadingModels && r->mDoneLoadingTextures && r->mCompiledModel && r->mDoneUpdatingModelParts;
    return r->mSafeRenderCount >= 0 || (r->mCharID >= 0 && !done);
}

/** The bolt file index's free nodes (its free list's length), for the log. */
int FreeIndexNodes()
{
    cBoltFileIndexManager* ix = cBoltFileIndexManager_instance;
    int n = 0;
    for (tBoltFileIndexNode* p = ix ? ix->mpFreeList : 0; p && n < 100000; p = ix->getNextNode(p))
        n++;
    return n;
}

/**
 * Builds FE rider @p fe's look record: @p character's default gear, then each of the look's bolts shown through the
 * equip rule (ShowBolt). A look from the wire can never leave a model group empty, show two items in one slot or name
 * a texture file the disc does not have: an id the rule refuses, or another character's, is skipped.
 */
void BuildLook(int fe, int character, const unsigned short* items)
{
    LookRecord& l = gLook[fe];
    cBECharProfileDB* src = Profile0(character);
    if (!src || kBolt_Num <= 0)
        return;
    if (!l.rec) {
        l.rec = (cBECharProfileDB*)calloc(1, sizeof(cBECharProfileDB));
        l.map = (short*)calloc((unsigned int)kBolt_Num, sizeof(short));
    }
    memcpy(l.rec, src, sizeof(cBECharProfileDB));
    l.rec->mpBoltsMap = l.map;
    l.rec->buildBoltList(character);        // the character's items, the starting bolts shown
    l.character = character;                // the look profile answers with this record from here (file names)
    l.used = true;
    int profile = kPcHubLookProfile + fe, refused = 0, first = -1;
    for (int k = 0; items && k < kPcHubLookItems && items[k]; k++) {
        int id = items[k] - 1;
        int at = id >= 0 && id < kBolt_Num ? l.map[id] : -1;
        if (at < 0 || l.rec->mBolts[at].flags & 0x10)
            continue;
        if (!ShowBolt(profile, character, l.rec, id)) {
            refused++;
            first = first < 0 ? id : first;
        }
    }
    if (refused)
        HostLog("hub", "scene: FE rider %d (%s): %d of the look's bolts refused (the equip rule, or a texture file not "
                "on the disc; the first: bolt %d)", fe, PcHubCharacterName(character), refused, first);
}

/** Hides FE rider @p fe; rider 1 goes back to player 2 (purged, profile 1). */
void Release(int fe)
{
    cFERiderManager* m = Manager();
    if (!m)
        return;
    cFERider* r = &m->mHumans[fe];
    r->setVisible(0);
    if (fe == 1 && gRider1Taken) {
        r->purge();
        r->mProfileIndex = 1;
        gRider1Taken = false;
    }
    if (fe == 0 && gSlot[0].profile != 0) {
        r->purge();                         // rider 0 wore its look profile (Arm): player 1's again
        r->mProfileIndex = 0;
        gSlot[0].profile = 0;
        gSlot[0].character = -1;
    }
    gSlot[fe].posed = gSlot[fe].animStarted = false;
}

/**
 * Arms FE rider @p fe to load @p character in the look @p items (0: your career gear, profile 0).
 *
 * As character select does, the rider loads every item of its character (setCharID's loadAll), so a look change of
 * the same character takes the equip screen's path (cFEStateCharEquip::updateCharacterModel): the record's shown
 * items change and only the textures follow (cFERider::loadTextures); the models stay (quicker than a purge and an
 * init). Your rider stays on profile 0 unless your career record names a texture file the disc lacks: then it takes
 * look profile kPcHubLookProfile, built from that record's items as a member's look. The caller keeps to kMaxLoading.
 */
void Arm(int fe, int character, const unsigned short* items, unsigned int hash)
{
    cFERider* r = &Manager()->mHumans[fe];
    Slot& s = gSlot[fe];
    int profile = kPcHubLookProfile + fe;
    unsigned short own[kPcHubLookItems];
    if (fe == 0) {
        // you: your career record (profile 0), unless its gear names a texture file the disc does not have (an
        // outfit the equip screen never offers: a save from a build that let one through); then your look on your
        // own look profile, built by the rule every look takes (BuildLook), so the rider never loads a missing file
        int bad = MissingTextureBolt(0, character, Profile0(character));
        profile = bad < 0 ? 0 : kPcHubLookProfile;
        if (bad >= 0) {
            PcHubLookOf(character, own);
            items = own;
            HostLog("hub", "scene: your %s gear names bolt %d's texture file, not on the disc: look profile %d",
                    PcHubCharacterName(character), bad, profile);
        }
    }
    bool sameRider = r->mCharID == character && r->mProfileIndex == profile && r->mSafeRenderCount < 0
                     && s.character == character && r->mCompiledModel;
    if (sameRider) {
        if (profile != 0)
            BuildLook(fe, character, items);
        r->loadTextures((cBECharProfileDB*)cBEBoltInterface_getCharProfile(cBEBoltInterface_getThis(), profile,
                                                                           character), 0, 1);
    } else {
        if (r->mCharID >= 0)
            r->purge();                     // the old character's files go first (they are keyed by its profile)
        if (profile != 0)
            BuildLook(fe, character, items);
        r->mProfileIndex = profile;
        r->setCharID((unsigned int)character, 1);
    }
    if (fe == 1)
        gRider1Taken = true;
    s.profile = profile;
    s.character = character;
    s.lookHash = hash;
    if (!sameRider)
        s.posed = s.animStarted = false;
    s.shownLogged = false;
    s.armedMs = PcHubNowMs();
    s.armedFrame = GrMan ? GrMan->getCurrentFrameCount() : 0;
    HostLog("hub", "scene: FE rider %d %s %s (profile %d, look %08x; %d index nodes free)", fe,
            sameRider ? "changes the look of" : "arms", PcHubCharacterName(character), profile, hash, FreeIndexNodes());
}

/** The canvas's pixels per (world unit / depth) for the FE camera (vertical: the host's menus are Hor+). */
float Focal()
{
    cFE* fe = SSXApp->RealFE;
    float view = fe->mCamera.View > 0.05f ? fe->mCamera.View : 0.4363323f;
    const char* e = getenv("SSX3_HUB_SCENE_TAN");
    float tanV = e ? (float)atof(e) : tanf(view) * 0.75f;
    return 540.0f / tanV;
}

/** Places FE rider @p fe with its feet at canvas (@p sx, @p sy) and @p px pixels tall; faces the camera. */
void Place(int fe, float sx, float sy, float px)
{
    Slot& s = gSlot[fe];
    float k = Focal();
    float d = kTall * k / (px > 40.0f ? px : 40.0f);
    float w = PcUiWidth();
    s.x = (0.5f * w - sx) * d / k;
    s.z = (540.0f - sy) * d / k;
    s.y = kCamY - d;
    // turned toward the camera (character select turns its rider 100 degrees about the up axis)
    s.ang = 90.0f + atanf(s.x / d) * 57.29578f * 0.8f;
    s.scale = k / d;
    s.headX = sx;
    s.headY = sy - px;
}

void Pose(int fe)
{
    cFERider* r = &Manager()->mHumans[fe];
    Slot& s = gSlot[fe];
    tPose xf;
    float h = s.ang * 0.01745329f * 0.5f;
    xf.P.x = s.x, xf.P.y = s.y, xf.P.z = s.z, xf.P.w = 1.0f;
    xf.Q.x = 0.0f, xf.Q.y = 0.0f, xf.Q.z = sinf(h), xf.Q.w = cosf(h);
    r->setPose(xf);
    if (!s.animStarted && r->mpRiderAnim) {
        cRiderAnimBase_reset(r->mpRiderAnim);
        cRiderAnimBase_play(r->mpRiderAnim, kAnimIdle, 0, -1.0f);
        r->mAnimateBoard = 0;
        s.animStarted = true;
    }
    xf.P.x = 0.0f, xf.P.y = 10000.0f, xf.P.z = 0.0f;    // the board out of sight, as character select's
    r->setBoardPose(xf);
    s.posed = true;
}

int CacheBytes()
{
    cFE* fe = SSXApp ? SSXApp->RealFE : 0;
    return fe ? ((cFEBoltFileManager*)fe->mBoltFileManager)->mMemUsed : 0;
}

void SetCamera()
{
    cFE* fe = SSXApp->RealFE;
    t4Vector pos, at;
    pos.x = 0.0f, pos.y = kCamY, pos.z = 0.0f, pos.w = 1.0f;
    at.x = 0.0f, at.y = 0.0f, at.z = 0.0f, at.w = 1.0f;
    cSimpleCamera_setupCamWithPosAndTarget(&fe->mCamera, &pos, &at);
    fe->mCamera.View = 0.4363323450088501f;
}

} // namespace

extern "C" void PcHook_look_profile(int profileIndex, int characterId, void** record)
{
    int fe = profileIndex - kPcHubLookProfile;
    if (fe < 0 || fe >= kRiders)
        return;
    LookRecord& l = gLook[fe];
    // a look profile always answers in bounds: another character than its look's gets profile 0's record
    *record = l.rec && l.character == characterId ? (void*)l.rec : (void*)Profile0(characterId);
}

int PcHubLookOf(int character, unsigned short* items)
{
    memset(items, 0, sizeof(unsigned short) * kPcHubLookItems);
    if (character < 0 || character >= kPcHubCharacters)
        return 0;
    cBECharProfileDB* p = Profile0(character);
    if (!p || !p->mpBoltsMap)
        return 0;
    static bool warned[kPcHubCharacters];
    int n = 0, all = 0;
    for (int i = 0; i < p->mNumBolts && i < 525; i++)
        if ((p->mBolts[i].flags & 0x10) && p->mBolts[i].id >= 0) {
            if (n < kPcHubLookItems)
                items[n++] = (unsigned short)(p->mBolts[i].id + 1);
            all++;
        }
    if (all > n && !warned[character]) {
        warned[character] = true;          // once: the receiver's equip rule fills the rest from the defaults
        HostLog("hub", "look: %s shows %d bolts; the first %d are sent", PcHubCharacterName(character), all, n);
    }
    return n;
}

int PcHubTestOutfit(int seed, bool whole)
{
    void* iface = cBEBoltInterface_getThis();
    const PcHubRiders& list = PcHubGetRiders();
    unsigned int x = 2463534242u ^ (unsigned int)seed * 2654435761u;
    int changed = 0;
    for (int k = 0; k < kPcHubSlots; k++) {
        int c = list.rank[k].character;
        cBECharProfileDB* p = c >= 0 && c < kPcHubCharacters ? Profile0(c) : 0;
        for (int t = 0; p && p->mNumBolts > 0 && t < 60; t++) {
            x ^= x << 13, x ^= x >> 17, x ^= x << 5;
            const tBEProfileBolt& b = p->mBolts[x % (unsigned int)p->mNumBolts];
            int id = b.id;
            if (id < 0 || b.flags & 0x10)
                continue;
            tBEProfileBolt save[525];
            memcpy(save, p->mBolts, sizeof save);
            if (!((cBEBoltInterface*)iface)->trySetBoltVisible(0, c, id, 1))
                continue;
            if (whole && MissingTextureBolt(0, c, p) >= 0)
                memcpy(p->mBolts, save, sizeof save);   // an outfit no rider could load (HUB.md 17.5)
            else
                changed++;
        }
    }
    return changed;
}

void PcHubScene(const PcHubSceneRider* riders, int n, const PcUiRect* stages, int nStages, float alpha)
{
    cFERiderManager* m = Manager();
    if (!m || !GrMan || nStages < 1)
        return;
    if (!gActive)
        HostLog("hub", "scene: on (%d riders, %d stages)", n, nStages);
    gActive = true;
    SetCamera();
    // which FE rider each scene rider uses: you take rider 0; the others 2-5, then 1
    int feOf[kPcHubSlots], used = 0, next = 1;
    bool want[kRiders] = {false};
    for (int i = 0; i < n && i < kPcHubSlots; i++) {
        feOf[i] = -1;
        if (riders[i].character < 0 || riders[i].character >= kPcHubCharacters)
            continue;
        if (riders[i].you && !want[0])
            feOf[i] = 0;
        else {
            while (next < kOrder && want[kFeOrder[next]])
                next++;
            if (next >= kOrder)
                continue;
            feOf[i] = kFeOrder[next++];
        }
        want[feOf[i]] = true;
        used++;
    }
    for (int fe = 0; fe < kRiders; fe++)
        if (!want[fe] && (gSlot[fe].posed || m->mHumans[fe].mVisible))
            Release(fe);
    // per stage: its riders in an arc, the first in front at the middle
    int perStage[8] = {0}, place[kPcHubSlots], count = 0;
    for (int i = 0; i < n && i < kPcHubSlots; i++)
        if (feOf[i] >= 0) {
            int st = count++ % nStages;
            place[i] = perStage[st]++ * 8 + st;
        }
    // (re)arm the riders whose character or look changed: you first, at most kMaxLoading loading at once (the
    // others wait for a later frame)
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < n && i < kPcHubSlots; i++) {
            int fe = feOf[i];
            if (fe < 0 || (fe == 0) != (pass == 0))
                continue;
            const PcHubSceneRider& sr = riders[i];
            cFERider* r = &m->mHumans[fe];
            Slot& s = gSlot[fe];
            unsigned int hash = fe == 0 ? CareerHash(sr.character) : Hash(sr.items, sr.character);
            int expectProfile = fe == 0 ? s.profile : kPcHubLookProfile + fe;
            bool armed = r->mSafeRenderCount >= 0 || r->mCharID == sr.character;
            if (armed && s.character == sr.character && s.lookHash == hash && r->mProfileIndex == expectProfile)
                continue;
            int others = 0;             // the riders loading besides this one (a re-arm frees this one's entries)
            for (int k = 0; k < kRiders; k++)
                others += k != fe && Loading(&m->mHumans[k]);
            if (others < kMaxLoading)
                Arm(fe, sr.character, fe == 0 ? 0 : sr.items, hash);
        }
    for (int i = 0; i < n && i < kPcHubSlots; i++) {
        int fe = feOf[i];
        if (fe < 0)
            continue;
        const PcHubSceneRider& sr = riders[i];
        cFERider* r = &m->mHumans[fe];
        Slot& s = gSlot[fe];
        // the place: column c of the stage's riders (0 front middle, then right / left alternating behind)
        int st = place[i] % 8, col = place[i] / 8, cnt = perStage[st];
        const PcUiRect& g = stages[st];
        float spacing = cnt > 1 ? g.w / (float)cnt : 0.0f;
        if (spacing > g.h * 0.55f)
            spacing = g.h * 0.55f;
        int side = col == 0 ? 0 : (col % 2 ? 1 : -1), rank = (col + 1) / 2;
        float tall = g.h * (1.0f - 0.08f * rank);
        float sx = g.x + 0.5f * g.w + side * rank * spacing;
        float sy = g.y + g.h - 22.0f * rank;
        Place(fe, sx, sy, tall);
        bool ready = r->mDoneLoadingTextures && r->mCompiledModel && r->mDoneUpdatingModelParts
                     && r->mSafeRenderCount < 0 && r->mCharID == sr.character;
        if (r->mCompiledModel && r->mSafeRenderCount < 0 && r->mpAnimModel && r->mCharID == sr.character)
            Pose(fe);                   // (a purge keeps mCompiledModel: the model must be there, this character's)
        if (ready && s.posed && !s.shownLogged) {
            bool shown = !r->mVisible;      // else a look change: the rider stayed on screen while it reloaded
            r->setVisible(1);
            s.shownLogged = true;
            gShownCount += shown;
            int frames = GrMan->getCurrentFrameCount() - s.armedFrame;
            HostLog("hub", "scene: FE rider %d (%s) %s after %d frames, %u ms; bolt cache %d bytes, %d textures, %d "
                    "index nodes free", fe, PcHubCharacterName(sr.character), shown ? "shown" : "look changed", frames,
                    PcHubNowMs() - s.armedMs, CacheBytes(), r->mNumTextureRefs, FreeIndexNodes());
        } else if (ready && s.posed && !r->mVisible) {
            r->setVisible(1);
        }
        // the name tag: the level slot, the name, the line under it
        if (!r->mVisible || alpha <= 0.0f)
            continue;
        // neighbours closer than a tag's width: every other rank's tag one row up, so no two tags overlap
        float lift = spacing > 0.0f && spacing < 300.0f && rank % 2 ? 68.0f : 0.0f;
        float cx = s.headX, top = s.headY - 70.0f - lift;
        float nameW = PcUiTextWidth(28.0f, sr.name ? sr.name : "");
        float subW = sr.sub ? PcUiTextWidth(19.0f, sr.sub) : 0.0f;
        float w = (nameW > subW ? nameW : subW) + 70.0f;
        PcUiRect plate = {cx - 0.5f * w, top, w, 62.0f};
        PcUiBox(plate, PcUiAlpha(0xD0402A10u, alpha), PcUiAlpha(0xD0281A08u, alpha), true, 6.0f,
                PcUiAlpha(sr.you ? kPcUiOrange : 0x60FFFFFFu, alpha), 2.0f);
        PcUiRect bar = {plate.x + 4.0f, plate.y + 8.0f, 4.0f, plate.h - 16.0f};
        PcUiBox(bar, PcHubUiSlotColour(sr.slot, alpha), PcHubUiSlotColour(sr.slot, alpha), false, 0.0f, 0, 0.0f);
        PcHubUiLevel(plate.x + 30.0f, plate.y + 31.0f, 15.0f, sr.level, alpha);
        PcUiText(plate.x + 54.0f, plate.y + 5.0f, 28.0f, PcUiAlpha(kPcUiWhite, alpha), sr.name ? sr.name : "",
                 kPcUiBold);
        if (sr.sub)
            PcUiText(plate.x + 54.0f, plate.y + 36.0f, 19.0f, PcUiAlpha(kPcUiSoft, alpha), sr.sub, 0);
    }
    static int sLogged;
    if (gShownCount != sLogged && gShownCount >= used) {
        sLogged = gShownCount;
        HostLog("hub", "scene: %d riders shown; bolt cache %d of %d bytes", used, CacheBytes(), 9999999);
    }
}

void PcHubSceneHide(void)
{
    if (!gActive)
        return;
    gActive = false;
    for (int fe = 0; fe < kRiders; fe++)
        Release(fe);
    HostLog("hub", "scene: off");
}
