// pc/hub/hubscene.cpp: round H4's rider scene (docs/online/HUB.md sections 4 and 17). Host build only.
//
// The hub's party page, the lobby and Match found show their riders as 3D front-end riders standing in a shallow arc
// on the front end's backdrop, each in its player's look, with a name tag above the head. The riders are the front
// end's own (cFERiderManager, six on the host: fe/feridermanager.h), so they load, update and draw on the manager's
// path, as character select's do:
//   - you are FE rider 0: your career gear (the gear Customize edits; round K7: online, the online career's), its
//     ids built on look profile kPcHubLookProfile by the rule every look takes, as the race builds them (round N9);
//   - the other players are FE riders 2-5, then 1, each on a look profile (kPcHubLookProfile + its FE rider index):
//     hook look_profile (cBEBoltInterface::getCharProfile) answers those with a character record built here from the
//     member's look (their equipped bolt ids), so the bolt file cache, the file-index table and the bolt-on effects
//     see a profile like any other;
//   - FE rider 1 (player 2's) is handed back when the scene ends: purged, its profile 1 again.
// A rider reloads only when its character or look changes. Two stagings (HUB.md sections 17.3 and 19):
//   - Match found (PcHubScene): character select's camera; the screen gives the canvas rects ("stages") its riders
//     stand in, and the scene places them by unprojecting from the canvas, so they keep to the free space at any
//     aspect;
//   - the lobby and the hub's Play tab (PcHubSceneHero, round H4C): the hero shot. The riders stand in one formation
//     in the world (you in front at the middle, the others behind and to the sides, alternating left and right),
//     and the camera frames the focused rider full body in the screen's free space; the camera moves (truck and
//     dolly, eased over half a second) when the focus changes, the riders never do. The others stand where the
//     formation puts them, behind the panels where they fall.
#include <stdio.h>
#include <string.h>

#define HOST 1
#define SKIP_ASM 1      // the game headers here (ssxapp.h) would include the PS2 build's asm labels
#include "hub.h"
#include "hubach.h"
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

extern "C" void cRiderAnimBase_reset(void* anim) __asm__("reset__14cRiderAnimBase");
extern "C" void cRiderAnimBase_play(void* anim, int id, bool a2, float t);
extern "C" void* cBEBoltInterface_getCharProfile(void* self, int profileIndex, int characterId)
    __asm__("getCharProfile__16cBEBoltInterfaceii");
extern "C" bool cBECharProfileDB_setBoltVisible(void* prof, int idx, int on)
    __asm__("setBoltVisible__16cBECharProfileDBii");
extern "C" int cBECharProfileDB_showDefaultBolts(void* prof) __asm__("showDefaultBolts__16cBECharProfileDB");
extern "C" bool cBECharProfileDB_reapplyBoltRules(void* prof, int* out)
    __asm__("reapplyBoltRules__16cBECharProfileDBPi");
extern int kBolt_Num;
// <stdlib.h> / <math.h> clash with the game's common.h (int64_t): declared here, as other pc/ units do
extern "C" char* getenv(const char* name);
extern "C" double atof(const char* s);
extern "C" void* calloc(unsigned int n, unsigned int size);
extern "C" float sinf(float x);
extern "C" float cosf(float x);
extern "C" float tanf(float x);
extern "C" float atanf(float x);
extern "C" void* cBEBoltInterface_getThis(void) __asm__("getThis__16cBEBoltInterface");
extern "C" int BXFILE_sizez(const char* name);
extern cBoltFileIndexManager* cBoltFileIndexManager_instance;
extern int cFEStateCharEquip_polyLimit;

namespace {

enum {
    kAnimIdle = 434,            ///< character select's idle (cFEStateCharSelect::updateCharacter3DPos)
    kRiders = cFERiderManager::kMaxHumans,
    kOrder = 6,                 ///< FE riders in the order the scene takes them: you, then the others
    /// FE riders loading at once, at most: Multi Play's character select loads its two together. The bolt file
    /// index (cBoltFileIndexManager: 400 nodes, one per profile and item while its files load) holds two riders
    /// loading every item of their characters (about 125 nodes each); five or six at once (you join a full lobby) ran
    /// it out, a lost entry left a rider without its model files, and compileModel read an empty model (HUB.md 17.5).
    kMaxLoading = 2,
    kWornMax = 52,              ///< round N9: a race rider's worn parts (cRider::parsePartsFromBuf's list)
    kFilesMax = 40              ///< round N9: a race rider's model and texture files (tRiderLoadList::LoadList)
};
const int kFeOrder[kOrder] = {0, 2, 3, 4, 5, 1};
const float kTall = 178.0f;     ///< a rider's height in world units, feet to the top of the head (measured, frames)
const float kCamY = 200.0f;     ///< character select's camera: (0, 200, 0) looking at the origin, 25 degrees
/// The hero shot's formation (round H4C), in world units: rank r of the others stands r * kSpreadX to the side and
/// r * kSpreadY behind you. Riders a rank apart are kSpreadX apart across the view (wider than a rider, about 90), so
/// none hides the one the camera frames; a rank deeper keeps the others smaller, as behind you.
const float kSpreadX = 110.0f;
const float kSpreadY = 90.0f;
const float kTurn = 0.6f;       ///< the others turn this much of the way toward your camera
const unsigned int kEaseMs = 500;   ///< the camera's move to a newly focused rider
const float kTagLift = 6.0f;    ///< the tags' anchor above kTall (world units): clear of hats and hair (Moby's hat)

/** A look profile's character record (one per FE rider; round N9: yours too, built from your career's ids). */
struct LookRecord {
    cBECharProfileDB* rec;
    short* map;                 ///< its own bolt map (kBolt_Num entries), so a career reload cannot free it
    int character;
    bool used;
    unsigned int shownHash;     ///< round H7: PcHubLookShown of the record as a race loads it (the race's log line)
    int shown;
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
bool gActive;                   ///< the scene shows this frame (a screen called PcHubScene or PcHubSceneHero)
bool gHero;                     ///< the hero shot (PcHubSceneHero) is the staging on
bool gRider1Taken;              ///< FE rider 1 wears a look profile
int gShownCount;
int gShownLogged;               ///< gShownCount when "N riders shown" was last logged

/** The hero shot's camera (world): where it is, where its move started, the spot it frames. */
struct HeroCamera {
    float x, y, z;
    float fromX, fromY, fromZ;
    float back;                 ///< how far the move backs off at its middle (half its way across)
    int focus;                  ///< the formation spot it frames (0: you)
    unsigned int t0;            ///< when the move to it started (PcHubNowMs)
};
HeroCamera gCam;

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

/** Record @p rec's entry of bolt @p id (cBEBoltDB::refreshVisibleBolts' lookup), or 0. */
tBEProfileBolt* Entry(cBECharProfileDB* rec, int id)
{
    int at = id >= 0 && id < kBolt_Num ? rec->mpBoltsMap[id] : -1;
    return at >= 0 && at < 525 ? &rec->mBolts[at] : 0;
}

/**
 * Round N9 (docs/online/SESSION.md section 24): leaves look record @p rec of @p character as a race's load leaves a
 * record the equip screen made. The equip screen keeps each item's shown flag (0x10) in flag 4 too
 * (cBEBoltInterface::storeVisibleFlags, on entry and after each change); the load's cBEBoltDB::refreshVisibleBolts then
 * shows every flag-4 item, the second bolt of each of the character's pairs whose first has flag 4, and bolt 4. A look
 * built without the first step kept flag 4 on the starting items it replaced: the load showed them again (Psymon's
 * 43 items became 56 worn parts, past cRider::parsePartsFromBuf's 52: the stack overrun of SESSION.md 23.5). After
 * this step the load's refresh changes nothing, so the lobby shows the outfit the race wears.
 */
void AsLoaded(cBECharProfileDB* rec, int character)
{
    for (int i = 0; i < rec->mNumBolts && i < 525; i++)     // storeVisibleFlags
        rec->mBolts[i].flags = (unsigned short)(rec->mBolts[i].flags & 0x10 ? rec->mBolts[i].flags | 4
                                                                           : rec->mBolts[i].flags & ~4);
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    const tBEBoltPair* pair = db->getCharPairs(character);
    for (int i = 0, n = db->getNumCharPairs(character); pair && i < n; i++, pair++) {    // refreshVisibleBolts' pairs
        tBEProfileBolt* a = Entry(rec, pair->bolts[0]);
        tBEProfileBolt* b = pair->bolts[1] >= 0 ? Entry(rec, pair->bolts[1]) : 0;
        if (a && (a->flags & 4) && b)
            b->flags |= 0x10;
    }
    if (tBEProfileBolt* e = Entry(rec, 4))
        e->flags |= 0x10;
}

/**
 * Round N9: whether look record @p rec (as loaded: AsLoaded) of @p profile and @p character fits a rider: its equip
 * points (each flag-4 item's, cBEBoltInterface::getUsedEquipPoints' sum over what the equip screen shows) within the
 * equip screen's limit (cFEStateCharEquip_polyLimit), its worn parts (the character's bolts with flag 0x10,
 * cRider::collectWornParts) within cRider::parsePartsFromBuf's list (kWornMax) and its distinct model and texture files
 * (cRider::addPartModelsToLoadList / addPartTexturesToLoadList) within the rider's load list (kFilesMax). The points
 * alone let a look the equip screen never makes reach 83 to 109 parts (looks shown in any order by the rule).
 */
int gBudgetTest;                ///< a test's look (PcHubLookLargest): 1 the rule alone, no budget; 2 the points only

bool WithinBudget(int profile, int character, cBECharProfileDB* rec)
{
    if (gBudgetTest == 1)
        return true;
    cBEBoltInterface* iface = (cBEBoltInterface*)cBEBoltInterface_getThis();
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    const tBEBoltDef* def = db->getCharBolts(character);
    int n = db->getNumCharBolts(character), points = 0, parts = 0, nModels = 0, nTex = 0;
    const char* models[kFilesMax + 1];
    char tex[kFilesMax + 1][256];
    for (int i = 0; def && i < n; i++, def++) {
        const tBEProfileBolt* e = Entry(rec, def->id);
        if (!e)
            continue;
        if (e->flags & 4)
            points += def->equipPoints;
        if (!(e->flags & 0x10))
            continue;
        if (gBudgetTest == 2)
            continue;                   // (the points only: no parts or files counted)
        if (++parts > kWornMax)
            return false;
        const char* m = def->modelPartFile;
        bool known = !m || !*m;
        for (int k = 0; !known && k < nModels; k++)
            known = strcmp(models[k], m) == 0;
        if (!known)
            models[nModels++] = m;
        char name[256];
        if (iface && iface->buildBoltModelFileName(profile, character, (tBEBoltDef*)def, name) && name[0]) {
            known = false;
            for (int k = 0; !known && k < nTex; k++)
                known = strcmp(tex[k], name) == 0;
            if (!known)
                memcpy(tex[nTex++], name, sizeof name);
        }
        if (nModels + nTex > kFilesMax)
            return false;
    }
    return points <= cFEStateCharEquip_polyLimit;
}

/**
 * Shows bolt @p id on look record @p rec (look profile @p profile, @p character) by the equip screen's own rule
 * (cBEBoltInterface::trySetBoltVisible's steps on this record): the change stays only when the record is still a valid
 * outfit (items it replaces go off), every texture file the rider would load is on the disc (MissingTextureBolt) and,
 * round N9, the outfit as a race loads it fits a rider (AsLoaded, WithinBudget), judged on the record as loaded and
 * kept as the equip screen leaves it.
 * @return true when kept
 */
bool ShowBolt(int profile, int character, cBECharProfileDB* rec, int id)
{
    tBEProfileBolt save[525], rule[525];
    memcpy(save, rec->mBolts, sizeof save);
    if (cBECharProfileDB_setBoltVisible(rec, id, 1)) {
        int at = rec->mpBoltsMap[id];
        if (at >= 0)
            rec->mBolts[at].flags |= 0x10;
        if (cBECharProfileDB_showDefaultBolts(rec)) {
            int n = 0;
            if (cBECharProfileDB_reapplyBoltRules(rec, &n) && (n == 0 || cBECharProfileDB_showDefaultBolts(rec))) {
                memcpy(rule, rec->mBolts, sizeof rule);
                AsLoaded(rec, character);
                bool fits = MissingTextureBolt(profile, character, rec) < 0 && WithinBudget(profile, character, rec);
                memcpy(rec->mBolts, rule, sizeof rule);
                if (fits)
                    return true;
            }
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
    l.character = character;                // the look profile answers with this record from here (file names)
    l.used = true;
    int first = -1;
    int refused = PcHubLookBuild(l.rec, kPcHubLookProfile + fe, character, items, &first);
    // Round H7 (HUB.md section 22.1): the record above is the race's (the load's refresh: each pair's second bolt and
    // bolt 4, the MComm, shown too); its hash goes to the log, which the race's own line must equal. The front end
    // shows a record as its load sequence leaves it (cBEBoltInterface::restoreVisibleFlags: shown = flag 4), so the
    // race-only parts (the MComm in hand, the race's hands and head without the face and finger animation) stay off.
    l.shownHash = PcHubLookShown(l.rec, &l.shown);
    l.rec->restoreVisibleFlags();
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
 * Arms FE rider @p fe to load @p character in the look @p items (0: your career gear's).
 *
 * As character select does, the rider loads every item of its character (setCharID's loadAll), so a look change of
 * the same character takes the equip screen's path (cFEStateCharEquip::updateCharacterModel): the record's shown
 * items change and only the textures follow (cFERider::loadTextures); the models stay (quicker than a purge and an
 * init). Your rider (round N9; it was your career record as is) takes look profile kPcHubLookProfile, built from your
 * career's ids (PcHubLookOf: what the service is sent and the race builds) as a member's look, so your lobby rider and
 * your race rider come from one rule. The caller keeps to kMaxLoading.
 */
void Arm(int fe, int character, const unsigned short* items, unsigned int hash)
{
    cFERider* r = &Manager()->mHumans[fe];
    Slot& s = gSlot[fe];
    int profile = kPcHubLookProfile + fe;
    unsigned short own[kPcHubLookItems];
    if (fe == 0) {
        // you (round N9): your career gear's ids on your own look profile, built by the rule every look takes
        // (BuildLook), as the race builds your rider from the same ids: the lobby shows the outfit the race loads,
        // and an outfit naming a texture file the disc lacks (a save from a build that let one through) loses it
        PcHubLookOf(character, own);
        items = own;
        int bad = MissingTextureBolt(0, character, Profile0(character));
        if (bad >= 0)
            HostLog("hub", "scene: your %s gear names bolt %d's texture file, not on the disc (the rule drops it)",
                    PcHubCharacterName(character), bad);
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
    int shown = gLook[fe].shown;            // round N8: the bolts shown as the race loads them (its log compares)
    unsigned int shownHash = gLook[fe].shownHash;
    HostLog("hub", "scene: FE rider %d %s %s (profile %d, look %08x, shown %08x of %d; %d index nodes free)", fe,
            sameRider ? "changes the look of" : "arms", PcHubCharacterName(character), profile, hash, shownHash,
            shown, FreeIndexNodes());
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
        cRiderAnimBase_play(r->mpRiderAnim, kAnimIdle, false, -1.0f);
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

/** Character select's camera, moved to (@p x, @p y, @p z): it looks along -y, level (the hero shot only moves it). */
void SetCameraAt(float x, float y, float z)
{
    cFE* fe = SSXApp->RealFE;
    t4Vector pos, at;
    pos.x = x, pos.y = y, pos.z = z, pos.w = 1.0f;
    at.x = x, at.y = y - kCamY, at.z = z, at.w = 1.0f;
    fe->mCamera.setupCamWithPosAndTarget(pos, at);
    fe->mCamera.View = 0.4363323450088501f;
}

void SetCamera()
{
    SetCameraAt(0.0f, kCamY, 0.0f);
}

/**
 * Which FE rider each of the @p n scene riders uses (@p feOf; -1: none): you take rider 0, the others 2-5, then 1.
 * FE riders no scene rider wants are released. @return how many scene riders have one
 */
int Assign(const PcHubSceneRider* riders, int n, int* feOf)
{
    cFERiderManager* m = Manager();
    int used = 0, next = 1;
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
    return used;
}

/** (Re)arms the riders whose character or look changed: you first, at most kMaxLoading loading at once (the others
 * wait for a later frame). */
void ArmChanged(const PcHubSceneRider* riders, int n, const int* feOf)
{
    cFERiderManager* m = Manager();
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < n && i < kPcHubSlots; i++) {
            int fe = feOf[i];
            if (fe < 0 || (fe == 0) != (pass == 0))
                continue;
            const PcHubSceneRider& sr = riders[i];
            cFERider* r = &m->mHumans[fe];
            Slot& s = gSlot[fe];
            unsigned int hash = fe == 0 ? CareerHash(sr.character) : Hash(sr.items, sr.character);
            int expectProfile = kPcHubLookProfile + fe;
            bool armed = r->mSafeRenderCount >= 0 || r->mCharID == sr.character;
            if (armed && s.character == sr.character && s.lookHash == hash && r->mProfileIndex == expectProfile)
                continue;
            int others = 0;             // the riders loading besides this one (a re-arm frees this one's entries)
            for (int k = 0; k < kRiders; k++)
                others += k != fe && Loading(&m->mHumans[k]);
            if (others < kMaxLoading)
                Arm(fe, sr.character, fe == 0 ? 0 : sr.items, hash);
        }
}

/** Poses FE rider @p fe where its slot stands once its model is there, and shows it once loaded. @return shown */
bool Show(int fe, const PcHubSceneRider& sr)
{
    cFERider* r = &Manager()->mHumans[fe];
    Slot& s = gSlot[fe];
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
    return r->mVisible != 0;
}

/** Logs "N riders shown" once all @p used are. */
void LogShown(int used)
{
    if (gShownCount != gShownLogged && gShownCount >= used) {
        gShownLogged = gShownCount;
        HostLog("hub", "scene: %d riders shown; bolt cache %d of %d bytes", used, CacheBytes(), 9999999);
    }
}

/** Formation spot @p spot of the hero shot (0: you; then rank 1 left, rank 1 right, rank 2 left ...): its floor
 * position (@p x, @p y) in the world, your spot at (0, @p front). */
void Spot(int spot, float front, float* x, float* y)
{
    int rank = (spot + 1) / 2;
    float side = spot == 0 ? 0.0f : (spot % 2 ? 1.0f : -1.0f);    // +x: the screen's left as the camera looks
    *x = side * rank * kSpreadX;
    *y = front - rank * kSpreadY;
}

/** Round UX2: whether rects @p a and @p b overlap. */
bool Meet(const PcUiRect& a, const PcUiRect& b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

/** The hero shot's name tag's plate for @p sr with its bottom at (@p cx, @p bottom), its top no higher than @p top. */
PcUiRect HeroPlate(const PcHubSceneRider& sr, float cx, float bottom, float top)
{
    const char* name = sr.name ? sr.name : "";
    float nameW = PcUiTextWidth(21.0f, name), subW = sr.sub ? PcUiTextWidth(15.0f, sr.sub) : 0.0f;
    float w = (nameW > subW ? nameW : subW) + 50.0f, h = sr.sub ? 46.0f : 30.0f;
    PcUiRect plate = {cx - 0.5f * w, bottom - h < top ? top : bottom - h, w, h};
    return plate;
}

/**
 * The hero shot's small name tag (MW3-style) on @p plate (HeroPlate): the slot's colour bar, the level slot, the
 * name, @p sr's line under it; your own in orange. Its top no higher than the tag top (round H7).
 */
void HeroTag(const PcHubSceneRider& sr, const PcUiRect& plate, float alpha)
{
    const char* name = sr.name ? sr.name : "";
    if (plate.x + plate.w < 0.0f || plate.x > PcUiWidth() || plate.y + plate.h < 0.0f)
        return;
    PcUiBox(plate, PcUiAlpha(0xC8402A10u, alpha), PcUiAlpha(0xC8281A08u, alpha), true, 5.0f,
            PcUiAlpha(sr.you ? kPcUiOrange : 0x50FFFFFFu, alpha), 1.5f);
    PcUiRect bar = {plate.x + 3.0f, plate.y + 6.0f, 3.0f, plate.h - 12.0f};
    PcUiBox(bar, PcHubUiSlotColour(sr.slot, alpha), PcHubUiSlotColour(sr.slot, alpha), false, 0.0f, 0, 0.0f);
    PcHubUiLevel(plate.x + 21.0f, plate.y + 0.5f * plate.h, 10.0f, sr.level, alpha);
    PcUiText(plate.x + 38.0f, plate.y + 3.0f, 21.0f, PcUiAlpha(kPcUiWhite, alpha), name, kPcUiBold);
    if (sr.sub)
        PcUiText(plate.x + 38.0f, plate.y + 26.0f, 15.0f, PcUiAlpha(kPcUiSoft, alpha), sr.sub, 0);
}

/** The camera move's length: kEaseMs, or SSX3_HUB_SCENE_EASE_MS (tests: a slow move, to see it mid-way in frames). */
unsigned int EaseMs()
{
    static int sMs = -1;
    if (sMs < 0) {
        const char* e = getenv("SSX3_HUB_SCENE_EASE_MS");
        sMs = e && atof(e) >= 1.0 ? (int)atof(e) : (int)kEaseMs;
    }
    return (unsigned int)sMs;
}

/** Ease in and out (cubic) of @p t in 0 .. 1. */
float Ease(float t)
{
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - 4.0f * (1.0f - t) * (1.0f - t) * (1.0f - t);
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

int PcHubLookBuild(void* record, int profile, int character, const unsigned short* items, int* firstRefused)
{
    cBECharProfileDB* rec = (cBECharProfileDB*)record;
    int refused = 0, first = -1;
    if (rec && rec->mpBoltsMap && kBolt_Num > 0) {
        rec->buildBoltList(character);      // the character's items, the starting bolts shown
        for (int k = 0; items && k < kPcHubLookItems && items[k]; k++) {
            int id = items[k] - 1;
            int at = id >= 0 && id < kBolt_Num ? rec->mpBoltsMap[id] : -1;
            if (at < 0 || rec->mBolts[at].flags & 0x10)
                continue;
            if (!ShowBolt(profile, character, rec, id)) {
                refused++;
                first = first < 0 ? id : first;
            }
        }
        AsLoaded(rec, character);           // round N9: what the race's load wears, the lobby shows
    }
    if (firstRefused)
        *firstRefused = first;
    return refused;
}

int PcHubLookLargest(void* record, int profile, int character, int mode, unsigned short* items, int* parts)
{
    cBECharProfileDB* rec = (cBECharProfileDB*)record;
    memset(items, 0, sizeof(unsigned short) * kPcHubLookItems);
    *parts = 0;
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    if (!rec || !rec->mpBoltsMap || kBolt_Num <= 0 || !db || character < 0 || character >= kPcHubCharacters)
        return 0;
    const tBEBoltDef* def = db->getCharBolts(character);
    const int n = db->getNumCharBolts(character);
    rec->buildBoltList(character);
    gBudgetTest = mode & 2 ? 1 : mode & 4 ? 2 : 0;
    for (int k = 0; def && k < n; k++) {
        const int id = def[mode & 1 ? n - 1 - k : k].id;
        const tBEProfileBolt* e = Entry(rec, id);
        if (e && !(e->flags & 0x10))
            ShowBolt(profile, character, rec, id);
    }
    gBudgetTest = 0;
    AsLoaded(rec, character);
    int m = 0;
    for (int i = 0; i < rec->mNumBolts && i < 525; i++)
        if ((rec->mBolts[i].flags & 4) && rec->mBolts[i].id >= 0 && m < kPcHubLookItems)
            items[m++] = (unsigned short)(rec->mBolts[i].id + 1);     // the look's ids: the equip screen's set
    for (int k = 0; def && k < n; k++) {
        const tBEProfileBolt* e = Entry(rec, def[k].id);
        *parts += e && (e->flags & 0x10) ? 1 : 0;                      // the parts a race rider wears
    }
    return m;
}

unsigned int PcHubLookHash(const unsigned short* items, int character)
{
    return Hash(items, character);
}

unsigned int PcHubLookShown(const void* record, int* count)
{
    const cBECharProfileDB* rec = (const cBECharProfileDB*)record;
    unsigned int h = 2166136261u;
    int n = 0;
    for (int i = 0; rec && i < rec->mNumBolts && i < 525; i++)
        if ((rec->mBolts[i].flags & 0x10) && rec->mBolts[i].id >= 0) {
            h = (h ^ (unsigned int)(rec->mBolts[i].id + 1)) * 16777619u;
            n++;
        }
    if (count)
        *count = n;
    return h;
}

int PcHubLookOf(int character, unsigned short* items)
{
    memset(items, 0, sizeof(unsigned short) * kPcHubLookItems);
    if (character < 0 || character >= kPcHubCharacters)
        return 0;
    if (PcHubCtmLooksOnline()) {
        // round K7 (HUB.md 76): online, the online career's worn gear (flag 4, as saved; a career file's working copy
        // 0x10 is restored from it at a pin), never the offline save's; no career yet (or not here yet): the default
        const cBECharProfileDB* o = (const cBECharProfileDB*)PcHubCtmOnlineRecord(character);
        int n = 0;
        for (int i = 0; o && i < o->mNumBolts && i < 525 && n < kPcHubLookItems; i++)
            if ((o->mBolts[i].flags & 4) && o->mBolts[i].id >= 0)
                items[n++] = (unsigned short)(o->mBolts[i].id + 1);
        return n;
    }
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

void PcHubScene(const PcHubSceneRider* riders, int n, const PcUiRect* stages, int nStages, float alpha, int places)
{
    cFERiderManager* m = Manager();
    if (!m || !GrMan || nStages < 1)
        return;
    if (!gActive)
        HostLog("hub", "scene: on (%d riders, %d stages)", n, nStages);
    gActive = true;
    gHero = false;
    SetCamera();
    int feOf[kPcHubSlots];
    int used = Assign(riders, n, feOf);
    // per stage: its riders in an arc, the first in front at the middle
    int perStage[8] = {0}, place[kPcHubSlots], count = 0;
    for (int i = 0; i < n && i < kPcHubSlots; i++)
        if (feOf[i] >= 0) {
            int st = count++ % nStages;
            place[i] = perStage[st]++ * 8 + st;
        }
    ArmChanged(riders, n, feOf);
    struct Tag {
        int rider, stage, rank;
        float cx, head, w, k;           // the head's anchor, the width at full size, the stage's scale
        PcUiRect plate;
    } tags[kPcHubSlots];
    int nTags = 0;
    float widest[8] = {0};
    for (int i = 0; i < n && i < kPcHubSlots; i++) {
        int fe = feOf[i];
        if (fe < 0)
            continue;
        const PcHubSceneRider& sr = riders[i];
        Slot& s = gSlot[fe];
        // the place: column c of the stage's riders (0 front middle, then right / left alternating behind)
        int st = place[i] % 8, col = place[i] / 8, cnt = perStage[st];
        const PcUiRect& g = stages[st];
        int room = cnt > places ? cnt : places;         // (round TV2: the places a joiner keeps free)
        float spacing = room > 1 ? g.w / (float)room : 0.0f;
        if (spacing > g.h * 0.55f)
            spacing = g.h * 0.55f;
        int side = col == 0 ? 0 : (col % 2 ? 1 : -1), rank = (col + 1) / 2;
        float tall = g.h * (1.0f - 0.08f * rank);
        float sx = g.x + 0.5f * g.w + side * rank * spacing;
        float sy = g.y + g.h - 22.0f * rank;
        Place(fe, sx, sy, tall);
        // the name tag: the level slot, the name, the line under it (round R5B: laid out after every rider's place)
        if (!Show(fe, sr) || alpha <= 0.0f)
            continue;
        Tag& tg = tags[nTags++];
        tg.rider = i, tg.stage = st, tg.rank = rank, tg.cx = s.headX, tg.head = s.headY;
        float nameW = PcUiTextWidth(28.0f, sr.name ? sr.name : "") + PcHubUiMarkWidth(sr.name, 28.0f);
        float subW = sr.sub ? PcUiTextWidth(19.0f, sr.sub) : 0.0f;
        tg.w = (nameW > subW ? nameW : subW) + 70.0f;
        if (tg.w > widest[st])
            widest[st] = tg.w;
    }
    // Round R5B: no two tags overlap and each stays over its stage. At 4:3 the stages either side of the panel are
    // narrower than three tags side by side, and the fixed lift (every other rank one row up) let neighbours' tags
    // cover each other and the panel cover their ends: each stage's tags shrink to fit its width (to 60 % at most),
    // then go in front to back, each one row above any tag it would meet.
    for (int a = 0; a < nTags; a++) {
        Tag& tg = tags[a];
        const PcUiRect& g = stages[tg.stage];
        float k = widest[tg.stage] > g.w ? g.w / widest[tg.stage] : 1.0f;
        tg.k = k < 0.6f ? 0.6f : k;
        const PcHubSceneRider& sr = riders[tg.rider];
        float nameW = PcUiTextWidth(28.0f * tg.k, sr.name ? sr.name : "") + PcHubUiMarkWidth(sr.name, 28.0f * tg.k);
        float subW = sr.sub ? PcUiTextWidth(19.0f * tg.k, sr.sub) : 0.0f;
        float w = (nameW > subW ? nameW : subW) + 70.0f * tg.k, x = tg.cx - 0.5f * w;
        x = x > g.x + g.w - w ? g.x + g.w - w : x;          // over its stage
        x = x < g.x ? g.x : x;
        tg.plate.x = x, tg.plate.y = tg.head - 70.0f * tg.k, tg.plate.w = w, tg.plate.h = 62.0f * tg.k;
    }
    int order[kPcHubSlots];
    for (int a = 0; a < nTags; a++)
        order[a] = a;
    for (int a = 1; a < nTags; a++)                         // front to back: rank, then the riders' order
        for (int b = a; b > 0 && tags[order[b]].rank < tags[order[b - 1]].rank; b--) {
            int x = order[b];
            order[b] = order[b - 1], order[b - 1] = x;
        }
    for (int a = 0; a < nTags; a++) {
        PcUiRect& r = tags[order[a]].plate;
        for (bool moved = true; moved;) {
            moved = false;
            for (int b = 0; b < a; b++) {
                const PcUiRect& o = tags[order[b]].plate;
                bool across = r.x < o.x + o.w + 4.0f && o.x < r.x + r.w + 4.0f;
                if (across && r.y < o.y + o.h + 4.0f && o.y < r.y + r.h + 4.0f) {
                    r.y = o.y - r.h - 6.0f;
                    moved = true;
                }
            }
        }
    }
    for (int a = nTags - 1; a >= 0; a--) {                  // the farthest first
        const Tag& tg = tags[order[a]];
        const PcHubSceneRider& sr = riders[tg.rider];
        const PcUiRect& plate = tg.plate;
        float k = tg.k;
        PcUiBox(plate, PcUiAlpha(0xD0402A10u, alpha), PcUiAlpha(0xD0281A08u, alpha), true, 6.0f * k,
                PcUiAlpha(sr.you ? kPcUiOrange : 0x60FFFFFFu, alpha), 2.0f);
        PcUiRect bar = {plate.x + 4.0f * k, plate.y + 8.0f * k, 4.0f * k, plate.h - 16.0f * k};
        PcUiBox(bar, PcHubUiSlotColour(sr.slot, alpha), PcHubUiSlotColour(sr.slot, alpha), false, 0.0f, 0, 0.0f);
        PcHubUiNameplate(sr.name, plate, alpha);            // round ACGAME: what the rider wears
        PcHubUiRiderLevel(plate.x + 30.0f * k, plate.y + 31.0f * k, 15.0f * k, sr.level, sr.name, alpha);
        const float nw = PcUiText(plate.x + 54.0f * k, plate.y + 5.0f * k, 28.0f * k, PcUiAlpha(kPcUiWhite, alpha),
                                  sr.name ? sr.name : "", kPcUiBold);
        PcHubUiMark(sr.name, plate.x + 54.0f * k + nw, plate.y + 21.0f * k, 28.0f * k, alpha);
        if (sr.sub)
            PcUiText(plate.x + 54.0f * k, plate.y + 36.0f * k, 19.0f * k, PcUiAlpha(kPcUiSoft, alpha), sr.sub, 0);
    }
    LogShown(used);
}

void PcHubSceneHero(const PcHubSceneRider* riders, int n, const PcUiRect& frame, int focusSlot, float alpha,
                    float tagTop, const PcUiRect* avoid, int avoidCount)
{
    cFERiderManager* m = Manager();
    if (!m || !GrMan || frame.h < 100.0f)
        return;
    bool snap = !gActive || !gHero;
    if (snap)
        HostLog("hub", "scene: on, the hero shot (%d riders)", n);
    gActive = gHero = true;
    int feOf[kPcHubSlots];
    int used = Assign(riders, n, feOf);
    ArmChanged(riders, n, feOf);
    // the framing: the focused rider's head at the frame's top, its feet at the bottom, centred across it
    float k = Focal(), w = PcUiWidth();
    float dist = kTall * k / frame.h;                       // the camera's distance to the framed rider
    float eye = (frame.y + frame.h - 540.0f) * dist / k;    // the eye's height above the floor (feet at -eye)
    float shift = (frame.x + 0.5f * frame.w - 0.5f * w) * dist / k;
    float front = kCamY - dist;                             // your spot: your camera is character select's
    int spotOf[kPcHubSlots], spots = 0, focus = 0;
    for (int i = 0; i < n && i < kPcHubSlots; i++) {
        spotOf[i] = feOf[i] >= 0 ? spots++ : -1;
        if (spotOf[i] >= 0 && focusSlot >= 0 && riders[i].slot == focusSlot)
            focus = spotOf[i];
    }
    // the camera: eased from where it is to the focused spot (a new focus mid-move starts from where it got to)
    float fx, fy;
    Spot(focus, front, &fx, &fy);
    float tx = fx + shift, ty = fy + dist, tz = 0.0f;
    unsigned int now = PcHubNowMs();
    if (snap) {
        gCam.fromX = tx, gCam.fromY = ty, gCam.fromZ = tz;
        gCam.back = 0.0f;
        gCam.focus = focus;
        gCam.t0 = now - EaseMs();
    } else if (focus != gCam.focus) {
        gCam.fromX = gCam.x, gCam.fromY = gCam.y, gCam.fromZ = gCam.z;
        // across the formation (one side to the other) a straight move would pass close in front of the riders
        // between, filling the screen with them: the camera backs off on the way, by half its way across
        gCam.back = 0.5f * (tx > gCam.x ? tx - gCam.x : gCam.x - tx);
        gCam.focus = focus;
        gCam.t0 = now;
        int fe = -1;
        for (int i = 0; i < n && i < kPcHubSlots; i++)
            fe = spotOf[i] == focus ? feOf[i] : fe;
        HostLog("hub", "scene: the camera moves to spot %d (FE rider %d), frame %d", focus, fe,
                GrMan->getCurrentFrameCount());
    }
    float e = Ease((float)(now - gCam.t0) / (float)EaseMs());
    gCam.x = gCam.fromX + (tx - gCam.fromX) * e;
    gCam.y = gCam.fromY + (ty - gCam.fromY) * e + 4.0f * e * (1.0f - e) * gCam.back;
    gCam.z = gCam.fromZ + (tz - gCam.fromZ) * e;
    SetCameraAt(gCam.x, gCam.y, gCam.z);
    // the riders on their spots, turned part of the way toward your camera; their heads on the canvas for the tags
    int order[kPcHubSlots], shown = 0;
    float depth[kPcHubSlots];
    for (int i = 0; i < n && i < kPcHubSlots; i++) {
        int fe = feOf[i];
        if (fe < 0)
            continue;
        Slot& s = gSlot[fe];
        Spot(spotOf[i], front, &s.x, &s.y);
        s.z = -eye;
        s.ang = 90.0f + atanf(s.x / (kCamY - s.y)) * 57.29578f * kTurn;
        float d = gCam.y - s.y;
        s.scale = d > 1.0f ? k / d : 0.0f;
        s.headX = 0.5f * w - (s.x - gCam.x) * s.scale;
        s.headY = 540.0f - (s.z + kTall + kTagLift - gCam.z) * s.scale;
        if (Show(fe, riders[i]) && d > 0.25f * dist) {
            depth[i] = d;
            order[shown++] = i;
        }
    }
    // the tags at the heads, the farthest first (a nearer rider's tag over it); drawn before the panels, so a panel
    // in front covers a tag behind it
    for (int a = 1; a < shown; a++)
        for (int b = a; b > 0 && depth[order[b]] > depth[order[b - 1]]; b--) {
            int t = order[b];
            order[b] = order[b - 1], order[b - 1] = t;
        }
    // round UX2: a tag that would meet a panel in front (@p avoid) or a tag kept before it is not drawn (the roster
    // names everyone): the focused rider's kept first, then the nearest first; drawn farthest first
    PcUiRect plate[kPcHubSlots];
    bool draw[kPcHubSlots], decided[kPcHubSlots];
    for (int j = 0; j < shown; j++) {
        const Slot& s = gSlot[feOf[order[j]]];
        plate[j] = HeroPlate(riders[order[j]], s.headX, s.headY - 14.0f, tagTop);
        draw[j] = decided[j] = false;
    }
    for (int pass = 0; pass < 2; pass++)
        for (int j = shown - 1; j >= 0; j--) {
            if (decided[j] || (pass == 0 && spotOf[order[j]] != focus))
                continue;
            decided[j] = draw[j] = true;
            for (int i = 0; i < avoidCount && draw[j]; i++)
                draw[j] = !Meet(plate[j], avoid[i]);
            for (int k = 0; k < shown && draw[j]; k++)
                draw[j] = k == j || !(draw[k] && Meet(plate[j], plate[k]));
        }
    for (int j = 0; j < shown && alpha > 0.0f; j++)
        if (draw[j])
            HeroTag(riders[order[j]], plate[j], alpha);
    LogShown(used);
}

void PcHubSceneHide(void)
{
    if (!gActive)
        return;
    gActive = gHero = false;
    for (int fe = 0; fe < kRiders; fe++)
        Release(fe);
    SetCamera();                        // character select's camera again, as the scene found it (H4)
    HostLog("hub", "scene: off");
}
