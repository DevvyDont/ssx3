#include "placementnew.h"   /* host: placement new (the unit includes it; <new> would define it twice) */
// Host: the retail constructors __13cAirPredictor / __10cAnimModel (each returns the object) by placement new;
// the host defines them under clang's names only.
static inline void* func_00113138(void* mem) { return new (mem) cAirPredictor; }
static inline void* func_0030D4B8(void* mem) { return new (mem) cAnimModel; }
extern "C" void func_002F19F0(void* fx, void* model) __asm__("cAttachedEmitterFX_setModel");
extern "C" void func_0030D840(void* model, int n, int a2) __asm__("cAnimModel_init");
extern "C" int ASYNCFILE_getstatus(int handle);
extern "C" void ASYNCFILE_release(int handle, void* data, void* size);
extern "C" int func_003B4818(int data) __asm__("unpacksizez");
extern "C" int func_00252FA0(void* tag, int size, int flags) __asm__("MEM_alloc");
extern "C" void func_003B47F8(int src, int dst) __asm__("unpack");
extern "C" void MEM_free(int data);
extern "C" int func_003DF690(void* name, int flags) __asm__("ASYNCFILE_load");
void func_0030DB70(void* model, int data) __asm__("cAnimModel_addTextureFile__FPvi");
extern "C" void func_00375990(void* shadow) __asm__("cPlayerShadow_LockShadowTexture");
extern "C" void cAnimModel_compile(void* model, int a1);
extern "C" void func_0030EA80(void* model, int i, int channel) __asm__("cAnimModel_disablePart");
extern "C" void func_0030ECA0(void* model, int i) __asm__("cAnimModel_addAnimMinPart");
extern "C" void* cRiderAnimBase_cRiderAnimBase(void* self);
extern "C" void func_00104D38(void* anim, cRider* rider) __asm__("cRiderAnim_linkToRider");
extern "C" int func_00310C48(void* model, int part, char* name) __asm__("cAnimModel_getBoneSkelIndex");
// Host: the definition returns ulong (64 bits: edx:eax on i386).
extern "C" ulong func_00310CE8(void* model, int part, char* name) __asm__("cAnimModel_getGraftMask");
extern "C" float func_0014EFA8(void* iface, int idx) __asm__("cBECharacterInterface_getScale");
extern "C" void func_0030DBA0(void* model, float a, float b) __asm__("cAnimModel_setScale");
extern "C" void func_00374CE0(void* shadow, int a1, int a2, int a3, int a4, int a5, int a6) __asm__("cPlayerShadow_InitBones");
extern "C" void cRiderAnimBase_play(void* self, int anim, int flags, float blend);
extern "C" void func_00312598(void* anim, int a1) __asm__("cRiderAnimBase_setupAnimation");
extern void func_00310200_C298(void* model, void* root) __asm__("cAnimModel_transform");
extern "C" void cRiderAnimBase_reset(void* anim);
extern "C" void func_0031BE50(float* s, float* c, float angle) __asm__("fSinCos");
extern "C" int func_0030EBC0(void* model, int i, int a2) __asm__("cAnimModel_isPartEnabled");
extern "C" void func_0011E150(cRider* self, int a1) __asm__("cRider_updateBoundBox");
extern "C" void func_00332DB8(void*, void*) __asm__("cOverlapList_geteverything");
extern "C" void func_00122088(cRider*) __asm__("cRider_updateActiveLights");
struct cRiderSphereTree;
cRiderSphereTree* cRiderSphereTree_cRiderSphereTree(cRiderSphereTree* self);
extern "C" void func_003299C8(void* tree, void* bones, int n, int* idx, float* radius, int first, float scale) __asm__("cRiderSphereTree_Init");
extern "C" void func_0011D390(void* self) __asm__("cRider_initAlways");
// These four were declared by their old func_ names elsewhere in the unit; now cRider methods (rider.h).
extern "C" int func_0011BBE8(cRider* self, char** list) __asm__("cRider_collectWornParts");
extern "C" void func_0011BD60(cRider* self, void** list, int n) __asm__("cRider_addPartModelsToLoadList");
extern "C" void func_0011BE88(cRider* self, void** list, int n) __asm__("cRider_addPartTexturesToLoadList");
extern "C" void func_0011C138(cRider* self, int pData) __asm__("cRider_parsePartsFromBuf");
extern char D_00457980[];
extern char D_00457990[];
extern char D_004579A0[];
extern char D_004579B0[];
extern char D_004579C0[];
extern char D_004579D0[];
extern char D_004579E0[];
extern char D_004579F0[];
extern char D_00457A00[];
extern char D_00457A10[];
extern char D_00457A20[];
extern char D_00457A30[];
extern char D_00457A40[];
extern char D_00457A50[];
extern char D_00457A60[];
extern char D_00457A70[];
extern char D_00457A80[];
extern char D_00457A90[];
extern char D_00457B38[];
extern char D_00457BC8[];
extern char D_00457BF0[];
extern char D_00457C00[];
extern char D_00457C10[];
extern char D_00457C20[];
extern char D_004A1080[];
extern char D_004A1088[];
extern char D_004A1090[];

// One streamed anim file in the load list (same layout as func_0011BE88's table).
struct sLoadEntry_C298
{
    char name[0x100];
    int handle;     // 0x100 async file handle, < 0 = none
    int data;       // 0x104 loaded data
};

struct sLoadList_C298
{
    sLoadEntry_C298 e[40];
    int start;      // 0x2940
    int count;      // 0x2944
};

struct sAnimMem_C298 { char d[0x70]; };

struct sQ_C298
{
    float x, y, z, w;
    sQ_C298() {}
    sQ_C298(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

struct sXf_C298
{
    sQ_C298 pos;
    sQ_C298 rot;
};

// One head/upper-body look controller (three of them from cRider+0x940; see func_00120378).
struct sLook_C298
{
    int enabled;
    char pad04[0xC];
    sQ_C298 rest;
    sQ_C298 restAlt;
};

extern sQ_C298 D_004FF130_C298 __asm__("t4vect_Origin");
extern sQ_C298 D_004FF160_C298 __asm__("t4vect_ZAxis");
extern sXf_C298 D_004FF230_C298 __asm__("tPose_Identity");

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sQ_C298 QuatMul_C298(const sQ_C298& a, const sQ_C298& b)
{
    sQ_C298 r;
    *(t4Vector*)&r = QuatMul(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sQ_C298 Sub_C298(const sQ_C298& a, const sQ_C298& b)
{
    sQ_C298 r;
    *(t4Vector*)&r = Vec4Sub(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sQ_C298 Add_C298(const sQ_C298& a, const sQ_C298& b)
{
    sQ_C298 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sQ_C298 Rot_C298(const sQ_C298& q, const sQ_C298& v)
{
    sQ_C298 r;
    *(t4Vector*)&r = QuatRotate(*(const t4Vector*)&q, *(const t4Vector*)&v);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sQ_C298 Scale_C298(const sQ_C298& v, float s)
{
    sQ_C298 r;
    int t;
    *(t4Vector*)&r = Vec4Scale(*(const t4Vector*)&v, s);
    return r;
}

static inline sQ_C298 Conj_C298(const sXf_C298& p)
{
    sQ_C298 r;
    r.w = p.rot.w;
    r.x = p.rot.x;
    r.y = p.rot.y;
    r.z = p.rot.z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

static inline sXf_C298 Invert_C298(const sXf_C298& a)
{
    sXf_C298 r;
    r.rot = Conj_C298(a);
    r.pos = Add_C298(Scale_C298(Rot_C298(r.rot, Sub_C298(a.pos, D_004FF130_C298)), -1.0f), D_004FF130_C298);
    return r;
}

static inline sXf_C298 Combine_C298(const sXf_C298& a, const sXf_C298& b)
{
    sXf_C298 r;
    r.rot = QuatMul_C298(a.rot, b.rot);
    r.pos = Add_C298(Rot_C298(a.rot, Sub_C298(b.pos, D_004FF130_C298)), a.pos);
    return r;
}

// Copies the four floats of @p v into @p dst (the draft's vector type into the game's).
static inline void SetVector_C298(t4Vector& dst, const sQ_C298& v)
{
    dst.x = v.x;
    dst.y = v.y;
    dst.z = v.z;
    dst.w = v.w;
}

static inline sQ_C298 AxisAngle_C298(const sQ_C298& axis, float angle)
{
    float s, c;
    func_0031BE50(&s, &c, angle * 0.5f);
    return sQ_C298(s * axis.x, s * axis.y, s * axis.z, c);
}

static inline sXf_C298* Bone_C298(cAnimModel* m, int i)
{
    return (sXf_C298*)((char*)m->bones + (i << 5));
}

// A load-list entry is done once its file handle is closed and its data is in.
static inline bool IsLoaded_C298(sLoadEntry_C298* e)
{
    return e->handle < 0 && e->data != 0;
}

static inline int Poll_C298(sLoadEntry_C298* e)
{
    int size;
    if (!ASYNCFILE_getstatus(e->handle)) {
        return 0;
    }
    ASYNCFILE_release(e->handle, &e->data, &size);
    e->handle = -1;
    return 1;
}

// Incremental rider load: one step per call until mLoadStep reaches 7.
extern "C" void cRider_loadRider(void* vself)
{
    cRider* self = (cRider*)vself;
    switch (self->mLoadStep) {
    case 0: {
        self->mAirPredictor = (cAirPredictor*)func_00113138(cMemMan_alloc(0xB0, D_00457980, 0, 0));
        cAnimModel* m = (cAnimModel*)func_0030D4B8(cMemMan_alloc(0x160, D_00457990, 0, 0));
        self->mAnimModel = m;
        func_002F19F0(self->mAttachedEmitterFX, m);
        self->mLoadStep = 1;
    }
    case 1: {
        char* list[80];
        int n = func_0011BBE8(self, list);
        func_0030D840(self->mAnimModel, n + 1, 1);
        sLoadList_C298* t = (sLoadList_C298*)cMemMan_alloc(0x2948, D_004579A0, 0x100, 0);
        self->mLoadList = t;
        t->count = 0;
        t->start = 0;
        func_0011BD60(self, (void**)list, n);
        func_0011BE88(self, (void**)list, n);
        self->mLoadStep = 2;
    }
    case 2: {
        sLoadList_C298* t = (sLoadList_C298*)self->mLoadList;
        int i;
        int total = t->start + t->count;
        int pending = 0;
        sLoadEntry_C298* e = t->e;
        for (i = 0; i < total; i++, e++) {
            if (!IsLoaded_C298(e) && e->handle >= 0) {
                if (!Poll_C298(e)) {
                    pending++;
                } else {
                    if (i < t->start) {
                        func_0011C138(self, e->data);
                    } else {
                        int sz = func_003B4818(e->data);
                        if (sz > 0) {
                            int p = func_00252FA0(e, sz, 0x100);
                            func_003B47F8(e->data, p);
                            MEM_free(e->data);
                            e->data = p;
                        }
                    }
                }
            }
        }
        for (int j = 0; j < total && pending < 10; j++) {
            sLoadEntry_C298* e = &t->e[j];
            if (!IsLoaded_C298(e) && e->handle < 0) {
                pending++;
                e->handle = func_003DF690(e, 0x100);
            }
        }
        if (pending == 0) {
            self->mLoadStep = 3;
        }
        break;
    }
    case 3: {
        sLoadList_C298* t = (sLoadList_C298*)self->mLoadList;
        int end = t->count + t->start;
        void* m = self->mAnimModel;
        for (int i = t->start; i < end; i++) {
            func_0030DB70(m, t->e[i].data);
        }
        self->mLoadStep = 5;
    }
    case 5:
        func_00375990(self->mShadow);
        cAnimModel_compile(self->mAnimModel, 0);
        self->mLoadStep = 4;
    case 4: {
        sLoadList_C298* t = (sLoadList_C298*)self->mLoadList;
        if (t != 0) {
            int end = t->count + t->start;
            for (int i = t->start; i < end; i++) {
                MEM_free(t->e[i].data);
            }
            operator_delete((int*)t);
        }
        self->mLoadList = 0;
        self->mLoadStep = 6;
        break;
    }
    case 6: {
        func_0030EA80(self->mAnimModel, 5, -1);
        func_0030EA80(self->mAnimModel, 6, -1);
        func_0030EA80(self->mAnimModel, 8, -1);
        func_0030EA80(self->mAnimModel, 9, -1);
        func_0030EA80(self->mAnimModel, 0xB, -1);
        func_0030ECA0(self->mAnimModel, 0);
        func_0030ECA0(self->mAnimModel, 1);
        // Host: the retail code builds the cRiderAnim by hand (base constructor, cRiderAnim_vtbl at 0x58, 0x60 and
        // 0x64 cleared); the host has no retail vtable, so it runs cRiderAnim's constructor, which does the same
        // (as cRiderAnim_cRiderAnim's host branch does).
        char* anim = (char*)new (D_004579B0, 0, 0) cRiderAnim;
        self->mRiderAnim = (cRiderAnim*)anim;
        func_00104D38(anim, self);
        self->mBoneBoardRoot = func_00310C48(self->mAnimModel, 1, D_004579C0);
        self->mBoneBoardChild = func_00310C48(self->mAnimModel, 1, D_004579D0);
        self->mBoneHips = func_00310C48(self->mAnimModel, 0, D_004A1080);
        self->mBoneHead = func_00310C48(self->mAnimModel, 0, D_004A1088);
        *(int*)((char*)self + 0x8AC) = func_00310C48(self->mAnimModel, 0, D_004579E0);
        *(int*)((char*)self + 0x8B0) = func_00310C48(self->mAnimModel, 0, D_004579F0);
        *(int*)((char*)self + 0x8B4) = func_00310C48(self->mAnimModel, 0, D_00457A00);
        *(int*)((char*)self + 0x8B8) = func_00310C48(self->mAnimModel, 0, D_00457A10);
        *(int*)((char*)self + 0x8BC) = func_00310C48(self->mAnimModel, 0, D_00457A20);
        *(int*)((char*)self + 0x8E0) = func_00310C48(self->mAnimModel, 0, D_00457A30);
        *(int*)((char*)self + 0x8E4) = func_00310C48(self->mAnimModel, 0, D_00457A40);
        self->RightLeg.FootSkelIndex = func_00310C48(self->mAnimModel, 0, D_00457A50);
        *(int*)((char*)self + 0x910) = func_00310C48(self->mAnimModel, 0, D_00457A60);
        *(int*)((char*)self + 0x914) = func_00310C48(self->mAnimModel, 0, D_00457A70);
        self->LeftLeg.FootSkelIndex = func_00310C48(self->mAnimModel, 0, D_00457A80);
        self->mUpperBodyBoneMask = func_00310CE8(self->mAnimModel, 0, D_00457A90);
        self->GraftFromUpperSpine = func_00310CE8(self->mAnimModel, 0, D_00457B38);
        self->mHeadBoneMask = func_00310CE8(self->mAnimModel, 0, D_00457BC8);
        ulong mask = func_00310CE8(self->mAnimModel, 7, D_004A1090);
        self->mUpperBodyBoneMask |= mask;
        self->GraftFromUpperSpine |= mask;
        unsigned int bit;
        switch (cBELibrary_getCharacterID(self->mAIIndex)) {
        case 0: bit = 1; break;
        case 1: bit = 4; break;
        case 2: bit = 0x20; break;
        case 3: bit = 2; break;
        case 4: bit = 8; break;
        case 5: bit = 0x100; break;
        case 6: bit = 0x200; break;
        case 7: bit = 0x80; break;
        case 8: bit = 0x10; break;
        case 9: bit = 0x40; break;
        default: bit = 0xFFFFFFFF; break;
        }
        self->mAnimFilter = bit;
        float scale = func_0014EFA8(cBE_getInterface(cBE_getBE(), 2), self->mAIIndex);
        func_0030DBA0(self->mAnimModel, scale, scale);
        func_00374CE0(self->mShadow, self->mBoneHead, *(int*)((char*)self + 0x8B0), *(int*)((char*)self + 0x8B8),
                      self->LeftLeg.FootSkelIndex, self->RightLeg.FootSkelIndex, self->mBoneHips);
        cRiderAnimBase_play(self->mRiderAnim, 5, 0, -1.0f);
        func_00312598(self->mRiderAnim, 0);
        sXf_C298 root[2];
        int look0 = 0;
        root[1] = D_004FF230_C298;
        root[0] = D_004FF230_C298;
        func_00310200_C298(self->mAnimModel, root);
        cAnimModel* m = self->mAnimModel;
        sXf_C298 a = ((sXf_C298*)m->bones)[self->RightLeg.FootSkelIndex];
        sXf_C298 b = ((sXf_C298*)m->bones)[self->LeftLeg.FootSkelIndex];
        sXf_C298 inv = Invert_C298(((sXf_C298*)m->bones)[self->mBoneBoardChild]);
        *(sXf_C298*)((char*)self + 0x8F0) = Combine_C298(inv, a);
        *(sXf_C298*)((char*)self + 0x920) = Combine_C298(inv, b);
        sLook_C298* head = (sLook_C298*)((char*)self + 0x940);
        sLook_C298* chest = (sLook_C298*)((char*)self + 0x970);
        sLook_C298* hips = (sLook_C298*)((char*)self + 0x9A0);
        *(sQ_C298*)((char*)self + 0x950) = Conj_C298(*Bone_C298(self->mAnimModel, self->mBoneHead));
        *(sQ_C298*)((char*)self + 0x980) = Conj_C298(*Bone_C298(self->mAnimModel, *(int*)((char*)self + 0x8AC)));
        *(sQ_C298*)((char*)self + 0x9B0) = Conj_C298(*Bone_C298(self->mAnimModel, self->mBoneHips));
        cRiderAnimBase_reset(self->mRiderAnim);
        // the flipped (switch) stance: a half turn about z as the orientation offset, then the same references again
        cRiderAnim* ra = self->mRiderAnim;
        SetVector_C298(ra->OrientationOffset.P, D_004FF130_C298);
        SetVector_C298(ra->OrientationOffset.Q, AxisAngle_C298(D_004FF160_C298, -3.1415927410125732f));
        ra->IsFlipped = 1;
        cRiderAnimBase_play(self->mRiderAnim, 5, 0, -1.0f);
        func_00312598(self->mRiderAnim, 0);
        func_00310200_C298(self->mAnimModel, root);
        *(sQ_C298*)((char*)self + 0x960) = Conj_C298(*Bone_C298(self->mAnimModel, self->mBoneHead));
        *(sQ_C298*)((char*)self + 0x990) = Conj_C298(*Bone_C298(self->mAnimModel, *(int*)((char*)self + 0x8AC)));
        *(sQ_C298*)((char*)self + 0x9C0) = Conj_C298(*Bone_C298(self->mAnimModel, self->mBoneHips));
        if (func_0030EBC0(self->mAnimModel, 0xF, 0) || func_0030EBC0(self->mAnimModel, 0x10, 0) ||
            func_0030EBC0(self->mAnimModel, 0x11, 0) || func_0030EBC0(self->mAnimModel, 0x13, 0) ||
            func_0030EBC0(self->mAnimModel, 0x14, 0) || func_0030EBC0(self->mAnimModel, 0x15, 0) ||
            func_0030EBC0(self->mAnimModel, 0x16, 0) || func_0030EBC0(self->mAnimModel, 0x17, 0) ||
            func_0030EBC0(self->mAnimModel, 0x18, 0) || func_0030EBC0(self->mAnimModel, 0x19, 0) ||
            func_0030EBC0(self->mAnimModel, 0x1A, 0) || func_0030EBC0(self->mAnimModel, 0x1B, 0) ||
            func_0030EBC0(self->mAnimModel, 0x1C, 0) || func_0030EBC0(self->mAnimModel, 0x1D, 0)) {
            look0 = 1;
        }
        head->enabled = look0;
        int look1 = 0;
        if (func_0030EBC0(self->mAnimModel, 0x1E, 0) || func_0030EBC0(self->mAnimModel, 0x1F, 0) ||
            func_0030EBC0(self->mAnimModel, 0x20, 0) || func_0030EBC0(self->mAnimModel, 0x22, 0)) {
            look1 = 1;
        }
        chest->enabled = look1;
        int look2 = 0;
        if (func_0030EBC0(self->mAnimModel, 0x24, 0) || func_0030EBC0(self->mAnimModel, 0x26, 0) ||
            func_0030EBC0(self->mAnimModel, 0x27, 0) || func_0030EBC0(self->mAnimModel, 0x2A, 0)) {
            look2 = 1;
        }
        hips->enabled = look2;
        func_0011E150(self, 0);
        func_00332DB8(self->mOverlapList, &self->mBoundsMin);
        func_00122088(self);
        int bones[10];
        float radii[10];
        bones[0] = func_00310C48(self->mAnimModel, 0, D_00457BF0);
        radii[0] = 25.0f;
        bones[1] = func_00310C48(self->mAnimModel, 0, D_004A1088);
        radii[1] = 20.0f;
        bones[2] = func_00310C48(self->mAnimModel, 0, D_00457C00);
        radii[2] = 15.0f;
        bones[3] = func_00310C48(self->mAnimModel, 0, D_00457A00);
        radii[3] = 15.0f;
        bones[4] = func_00310C48(self->mAnimModel, 0, D_00457C10);
        radii[4] = 15.0f;
        bones[5] = func_00310C48(self->mAnimModel, 0, D_00457A20);
        radii[5] = 15.0f;
        bones[6] = func_00310C48(self->mAnimModel, 0, D_00457A60);
        radii[6] = 25.0f;
        bones[7] = func_00310C48(self->mAnimModel, 0, D_00457A70);
        radii[7] = 20.0f;
        bones[8] = func_00310C48(self->mAnimModel, 0, D_00457A30);
        radii[8] = 25.0f;
        bones[9] = func_00310C48(self->mAnimModel, 0, D_00457A40);
        radii[9] = 20.0f;
        cRiderSphereTree* tree = cRiderSphereTree_cRiderSphereTree((cRiderSphereTree*)cMemMan_alloc(0x2B0, D_00457C20, 0, 0));
        self->mSphereTree = tree;
        func_003299C8(tree, self->mAnimModel->bones, 10, bones, radii, bones[0], scale * 92.0f);
        self->mLoadStep = 7;
        func_0011D390(self);
        break;
    }
    case 7:
        break;
    }
}
