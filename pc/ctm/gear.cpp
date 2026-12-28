/**
 * @file gear.cpp
 * @brief Round LODGE1 (docs/online/CTM3_TECH.md 5.6): what a co-op rider bought in its lodge, worn in the running
 * world.
 *
 * The game builds a rider's model once, while the world loads: its parts, its bones and its cloth are in the game's
 * heap, the same on every machine. A rider back from its lodge in other clothes must not change that heap (a rollback
 * would undo it, and the server draws nobody), so the new look is a second model beside the first: built here from the
 * disc's own files as cRider::loadRider builds the first one, in the presentation pool, a file a frame, on the
 * machines that draw. For a draw it takes the first one's place with that one's pose, bone by bone by part and name; a
 * bone the first model has not (another jacket's flap) rests on its parent and does not blow about. The rider's shadow
 * keeps the first model's shape.
 */
#define SKIP_ASM 1
#define HOST 1
#include <stdio.h>
#include <string.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "animation/animmodel.h"
#include "animation/mdfarchive.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/belibrary.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/file.h"
#include "ealib/refpack.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"
#include "vu0.h"
#pragma clang diagnostic pop

#include "../../host/plat/arena.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../net/snapjoin.h"
#include "ctm.h"
#include "gear.h"
#include "record.h"
#include "world.h"

extern "C" void* malloc(unsigned int n);
extern "C" void free(void* p);
extern "C" int PcNetSessionOn(void);
extern "C" int PcNetIsServer(void);

namespace {

enum { kFiles = 64, kWorn = 64, kName = 96, kBoardBolt = 4 };

struct File {
    char name[kName];
    void* data;
};

/** One rider's look: visit @c ver 's, being loaded or worn. */
struct Look {
    int ver;                    ///< the visit it is of (0: none)
    int step;                   ///< files loaded so far; -1: no look for this visit (the first model stays)
    int character;
    cAnimModel* model;          ///< whole once compiled
    char* bolts;                ///< the disc's gear file while it loads
    const tBEBoltDef* worn[kWorn];
    int numWorn, models, files;
    File file[kFiles];          ///< the parts' model files, then the texture files
    int source[64];             ///< by bone of @c model: the first model's bone, -1 none
    const cAnimModel* mapped;   ///< the first model @c source is for
    unsigned long long ns, worstNs;
} sLook[2];

struct {
    cRider* rider;
    cAnimModel* model;
} sDrawn;                       // the simulation's model while a look is drawn

/** File @p name whole in host memory (0: it cannot be read). */
char* ReadFile(const char* name)
{
    if (!BXFILE_exists(name))
        return 0;
    const int size = BXFILE_sizez(name);
    char* p = size > 0 ? (char*)malloc((unsigned int)size + 256) : 0;
    if (p && !FILE_loadatz(name, p, size)) {
        free(p);
        p = 0;
    }
    return p;
}

void FreeFiles(Look& l)
{
    for (int i = 0; i < l.files; i++)
        free(l.file[i].data);
    free(l.bolts);
    l.bolts = 0;
    l.files = l.models = l.numWorn = 0;
}

void Drop(Look& l)
{
    FreeFiles(l);
    if (l.model)
        delete l.model;         // (its parts, its textures: cAnimModel::~cAnimModel)
    memset(&l, 0, sizeof l);
}

int Give(Look& l, int p, const char* why)
{
    HostLog("ctm", "co-op: rider %d's new look (visit %d) is not shown: %s", p, l.ver, why);
    const int ver = l.ver;
    Drop(l);
    l.ver = ver;
    l.step = -1;
    return 0;
}

int AddFile(Look& l, const char* name, int from)
{
    for (int i = from; i < l.files; i++)
        if (!strcmp(l.file[i].name, name))
            return 1;
    if (l.files == kFiles || strlen(name) >= kName)
        return 0;
    int at = l.files++;         // (in the order of the names, as cRider::addPartModelsToLoadList sorts them)
    for (; at > from && strcasecmp(l.file[at - 1].name, name) > 0; at--)
        l.file[at] = l.file[at - 1];
    snprintf(l.file[at].name, kName, "%s", name);
    l.file[at].data = 0;
    return 1;
}

/** The name @p def 's texture file has with the rider's other gear (cBEBoltInterface::buildBoltModelFileName). */
int TextureName(const Look& l, const tBEBoltDef* def, char* out)
{
    out[0] = 0;
    if (def->modelGroup == -1 || !def->modelFileName || strlen(def->modelFileName) >= kName)
        return 0;
    strcpy(out, def->modelFileName);
    char* wild = strchr(out, '$');
    for (int i = 0; wild && *wild == '$' && i < l.numWorn; i++) {
        const tBEBoltDef* o = l.worn[i];
        if (o->modelGroup != def->modelGroup || !o->modelFileName || o->id == def->id)
            continue;
        const int have = (int)strlen(o->modelFileName);
        for (int k = (int)(wild - out); out[k] && out[k] != '.' && k < have; k++)
            if (out[k] == '$' && o->modelFileName[k] != '$')
                out[k] = o->modelFileName[k];
        while (*wild && *wild != '$' && *wild != '.')
            wild++;
    }
    return 1;
}

/**
 * What the career's record wears (cBEBoltDB::refreshVisibleBolts' rule: what is put on, what comes with it, and the
 * item every rider has), from the disc's whole gear file: the game's own list holds only what the world's riders wore
 * at its load. Then the files of it. @return 1, or 0 with @p why
 */
int Collect(Look& l, const cBECharProfileDB& rec, const char** why)
{
    l.bolts = ReadFile(cBEBoltDB::fileName);
    if (!l.bolts) {
        *why = "the gear file cannot be read";
        return 0;
    }
    char* f = l.bolts;                          // (cBEBoltDB::loadFile: counted tables, then the strings)
    const int n = *(int*)(f + 4);
    tBEBoltDef* defs = (tBEBoltDef*)(f + 8);
    char* at = (char*)(defs + n);
    at += 4 + *(int*)at * sizeof(tBEBoltRule);
    const int numPairs = *(int*)at;
    const tBEBoltPair* pairs = (const tBEBoltPair*)(at + 4);
    at = (char*)(pairs + numPairs);
    at += 4 + *(int*)at * sizeof(tBEBoltGroup);
    char* strings = at + 4;
    for (int i = 0; i < n; i++) {
        tBEBoltDef& d = defs[i];
        if (d.charID != l.character)
            continue;
        int on = d.id == kBoardBolt;
        for (int k = 0; !on && k < rec.mNumBolts && k < 525; k++) {
            if (!rec.mBolts[k].isEquipped())
                continue;
            on = rec.mBolts[k].id == d.id;
            for (int q = 0; !on && q < numPairs; q++)
                on = pairs[q].group == l.character && pairs[q].bolts[0] == rec.mBolts[k].id
                     && pairs[q].bolts[1] == d.id;
        }
        if (!on)
            continue;
        if (l.numWorn == kWorn) {
            *why = "it wears too much";
            return 0;
        }
        for (int k = 0; k < 4; k++)
            if (d.lodPartNames[k])
                d.lodPartNames[k] = strings + ((int)d.lodPartNames[k] - 1);
        if (d.modelPartFile)
            d.modelPartFile = strings + ((int)d.modelPartFile - 1);
        if (d.modelFileName)
            d.modelFileName = strings + ((int)d.modelFileName - 1);
        l.worn[l.numWorn++] = &d;
    }
    *why = "too many files";
    for (int i = 0; i < l.numWorn; i++)
        if (l.worn[i]->modelPartFile && *l.worn[i]->modelPartFile && !AddFile(l, l.worn[i]->modelPartFile, 0))
            return 0;
    l.models = l.files;
    char name[kName];
    for (int i = 0; i < l.numWorn; i++)
        if (TextureName(l, l.worn[i], name) && name[0] && !AddFile(l, name, l.models))
            return 0;
    *why = "it wears nothing";
    return l.models > 0 && l.files > l.models;
}

/** Whether two records of a character wear the same (an attribute or a trick bought changes no look). */
int SameClothes(const cBECharProfileDB& a, const cBECharProfileDB& b)
{
    if (a.mNumBolts != b.mNumBolts)
        return 0;
    for (int k = 0; k < a.mNumBolts && k < 525; k++)
        if (a.mBolts[k].id != b.mBolts[k].id || !a.mBolts[k].isEquipped() != !b.mBolts[k].isEquipped())
            return 0;
    return 1;
}

/** The files' parts and textures into a model (cRider::loadRider's steps 2 to 4). */
void Build(Look& l)
{
    PlatPresForce(1);                           // every block of it in the presentation pool
    l.model = new ("PcGearModel", 0, 0) cAnimModel;
    l.model->init(l.numWorn + 1, 1);
    for (int i = 0; i < l.models; i++) {
        cMdfArchive archive;
        archive.attachConstArchive((char*)l.file[i].data);
        for (int k = 0; k < l.numWorn; k++)
            for (int lod = 0; lod < 4; lod++)
                if (l.worn[k]->lodPartNames[lod]) {
                    char* part = archive.getModelPart(l.worn[k]->lodPartNames[lod]);
                    if (part)
                        l.model->addModelPartLOD(lod, (tMdfModelHeader*)part, 0);
                }
    }
    for (int i = l.models; i < l.files; i++)
        l.model->addTextureFile(l.file[i].data);
    if (l.model->NumModelParts > 0) {
        l.model->compile(false);
        cGraphicsMan_TheGraphicsMan->InitTextureFiles(0, 0);    // (the files go now)
    }
    PlatPresForce(0);
}

/** The next step of rider @p p 's look for visit @p ver: a file, or the model of them. */
void Step(int p, int ver)
{
    Look& l = sLook[p];
    const PcCtmCareer* c = PcCtmSwapCareer(p, ver);
    const cRider* r = SSXApp->Game->AI->Riders[p];
    if (!c || !r)
        return;
    const unsigned long long t0 = HostMonotonicNs();
    if (l.ver != ver) {
        Drop(l);
        l.ver = ver;
        l.character = cBELibrary_getCharacterID(r->mAIIndex);
        const char* why = "";
        if (cBELibrary::getCheatCharacterID(r->mAIIndex))
            Give(l, p, "it rides as a cheat character");
        else if (l.character < 0 || l.character >= kPcCtmRecords)
            Give(l, p, "no such character");
        else if (SameClothes(*(const cBECharProfileDB*)c->records[l.character],
                             *(const cBECharProfileDB*)PcCtmSwapCareer(p, 0)->records[l.character]))
            l.step = -1;                        // (the first model wears that)
        else if (!Collect(l, *(const cBECharProfileDB*)c->records[l.character], &why))
            Give(l, p, why);
        return;
    }
    if (l.step < l.files) {
        File& f = l.file[l.step];
        f.data = ReadFile(f.name);
        const int size = f.data && l.step >= l.models ? unpacksizez((unsigned char*)f.data) : 0;
        if (size > 0) {
            void* u = malloc((unsigned int)size + 256);
            if (u)
                unpack(f.data, u);
            free(f.data);
            f.data = u;
        }
        if (!f.data) {
            char why[kName + 32];
            snprintf(why, sizeof why, "no file %s", f.name);
            Give(l, p, why);
            return;
        }
        l.step++;
    } else {
        Build(l);
        if (l.model->NumModelParts <= 0 || l.model->TotalBones > 64) {
            Give(l, p, "its parts make no model");
            return;
        }
    }
    const unsigned long long ns = HostMonotonicNs() - t0;
    l.ns += ns;
    l.worstNs = ns > l.worstNs ? ns : l.worstNs;
    if (!l.model)
        return;
    unsigned int use, peak;
    int blocks;
    PlatPresPoolStats(&use, &peak, &blocks);
    HostLog("ctm", "co-op: rider %d's new look (visit %d): %d items, %d files, %d parts, %d bones, %d textures, in "
            "%.1f ms (the longest frame %.1f); the presentation pool %u KB", p, ver, l.numWorn, l.files,
            l.model->NumModelParts, l.model->TotalBones, l.model->NumTextureRefs, l.ns / 1e6, l.worstNs / 1e6,
            use >> 10);
    FreeFiles(l);
}

const tModelPartRef* PartOf(const cAnimModel& m, int id)
{
    const int at = id >= 0 && id <= m.MaxPartID && m.PartModelOffset ? m.PartModelOffset[id] : -1;
    return at >= 0 ? &m.ModelRefs[at] : 0;
}

/** The first model's bone for each of the look's: the same part's of the same name. */
void Map(Look& l, const cAnimModel& from)
{
    for (int i = 0; i < l.model->NumModelParts; i++) {
        const tModelPartRef& to = l.model->ModelRefs[i];
        const tModelPartRef* have = PartOf(from, to.PartID);
        for (int b = 0; b < to.NumBones; b++) {
            int& s = l.source[to.PartBoneOffset + b];
            s = -1;
            for (int k = 0; have && s < 0 && k < have->NumBones; k++)
                if (!strncmp(have->Bones[k].mName, to.Bones[b].mName, sizeof to.Bones[b].mName))
                    s = have->PartBoneOffset + k;
        }
    }
    l.mapped = &from;
}

/** The first model's pose, size, faces and hidden parts on the look. */
void Pose(Look& l, const cAnimModel& from)
{
    cAnimModel& m = *l.model;
    if (l.mapped != &from)
        Map(l, from);
    m.ScaleVect = from.ScaleVect;
    const float scale[3] = {from.ScaleVect.x, from.ScaleVect.y, from.ScaleVect.z};
    for (int i = 0; i < m.NumModelParts; i++) {
        const tModelPartRef& to = m.ModelRefs[i];
        const tModelPartRef* have = PartOf(from, to.PartID);
        // the parts a rider never shows (cRider::loadRider), or hides now (what it holds in a scene)
        const int hidden = to.PartID == 5 || to.PartID == 6 || to.PartID == 8 || to.PartID == 9 || to.PartID == 11;
        for (int lod = 0; lod < 4; lod++)
            m.ModelRefs[i].ModelLOD[lod].used = !hidden && (!have || !have->ModelLOD[lod].Variants[0].Header
                                                            || have->ModelLOD[lod].used);
        if (have && have->NumMorphTargs == to.NumMorphTargs && to.NumMorphTargs > 0)
            memcpy(m.MorphChannels + to.PartMorphOffset, from.MorphChannels + have->PartMorphOffset,
                   to.NumMorphTargs * sizeof(float));
        for (int b = 0; b < to.NumBones; b++) {
            const int at = to.PartBoneOffset + b, src = l.source[at];
            if (src >= 0) {
                m.SkelMatrices[at] = from.SkelMatrices[src];
                m.SkelMatricesScaled[at] = from.SkelMatricesScaled[src];
                continue;
            }
            const tMdfBone& bone = to.Bones[b];     // at rest on its parent (which comes before it)
            const int up = bone.mParentId >= 0 && bone.mParentId < at ? bone.mParentId : 0;
            const t4Vector off(bone.mOffset.x * scale[0], bone.mOffset.y * scale[1], bone.mOffset.z * scale[2], 1.0f);
            t4Matrix local;
            QuatPosToMat4Volatile(&local, *(const t4Vector*)&bone.mQuaternion, off);
            const t4Matrix& parent = m.SkelMatrices[up];
            for (int r = 0; r < 4; r++) {
                const t4vect& a = local.row[r];
                t4vect& o = m.SkelMatrices[at].row[r];
                const float w = r == 3 ? 1.0f : 0.0f;
                o.x = a.x * parent.row[0].x + a.y * parent.row[1].x + a.z * parent.row[2].x + w * parent.row[3].x;
                o.y = a.x * parent.row[0].y + a.y * parent.row[1].y + a.z * parent.row[2].y + w * parent.row[3].y;
                o.z = a.x * parent.row[0].z + a.y * parent.row[1].z + a.z * parent.row[2].z + w * parent.row[3].z;
                o.w = w;
                const float k = r < 3 ? scale[r] : 1.0f;
                t4vect& s = m.SkelMatricesScaled[at].row[r];
                s.x = o.x * k, s.y = o.y * k, s.z = o.z * k, s.w = w;
            }
        }
    }
}

} // namespace

extern "C" void PcCtmGearFrame(void)
{
    if (!PcCtmCoop() || !PcNetSessionOn() || PcNetIsServer() || PcSnapJoinJoining() || !SSXApp || !SSXApp->Game
        || !SSXApp->Game->AI)
        return;
    for (int p = 0; p < 2; p++) {
        const int ver = PcCtmSwapCount(p);      // (from the moment its career is here: ready when it rides again)
        if (ver > 0 && (sLook[p].ver != ver || (sLook[p].step >= 0 && !sLook[p].model))) {
            if (sLook[p].ver != ver && PcCtmSwapNow(p) == sLook[p].ver && PcCtmSwapNow(p) > 0 && sLook[p].model)
                HostLog("ctm", "co-op: rider %d's look of visit %d makes room for visit %d's", p, sLook[p].ver, ver);
            Step(p, ver);
            return;                             // (one step a frame)
        }
    }
}

extern "C" void PcCtmGearDraw(struct cRider* rider, int begin)
{
    if (sDrawn.rider) {
        sDrawn.rider->mAnimModel = sDrawn.model;
        sDrawn.rider = 0;
    }
    if (!begin || !rider || !PcCtmCoop() || !SSXApp || !SSXApp->Game || !SSXApp->Game->AI)
        return;
    for (int p = 0; p < 2; p++) {
        Look& l = sLook[p];
        if (SSXApp->Game->AI->Riders[p] != rider || !l.model || !rider->mAnimModel || PcCtmSwapNow(p) != l.ver)
            continue;
        Pose(l, *rider->mAnimModel);
        sDrawn.rider = rider;
        sDrawn.model = rider->mAnimModel;
        rider->mAnimModel = l.model;
    }
}

extern "C" void PcCtmGearEnd(void)
{
    sDrawn.rider = 0;
    for (int p = 0; p < 2; p++)
        Drop(sLook[p]);
}
