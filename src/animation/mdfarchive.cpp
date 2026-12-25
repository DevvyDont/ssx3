#include "common.h"
#include "animation/mdfarchive.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("animation/mdfarchive", __11cMdfArchive);
#ifdef SKIP_ASM
/**
 * Constructs an empty MDF archive wrapper: clears the owned file (Archive).
 *
 * ai/rider and fe/feridermanager build a local one and attach archive data (cMdfArchive_attachArchive,
 * cMdfArchive::attachConstArchive); it is destroyed at the end of their scope.
 */
cMdfArchive::cMdfArchive()
{
    Archive = 0;
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", _$_11cMdfArchive);
#ifdef SKIP_ASM
/**
 * Destroys an MDF archive wrapper: releases it with purge().
 */
cMdfArchive::~cMdfArchive()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", purge__11cMdfArchive);
#ifdef SKIP_ASM
/**
 * Releases the archive: frees the owned file buffer (+0x0) with cMemMan_free if there is one and zeroes all four words.
 *
 * The four words are the owned buffer, the archive header (+0x4), the model part table (+0x8) and the data base (+0xC).
 * Archives attached without ownership (cMdfArchive::attachConstArchive) have 0 at +0x0, so nothing is freed.
 */
void cMdfArchive::purge()
{
    if (Archive != 0) {
        cMemMan_free(Archive);
    }
    Archive = 0;
    ArchiveHeader = 0;
    ModelHeaders = 0;
    Data = 0;
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", cMdfArchive_attachArchive__FPvi);
#ifdef SKIP_ASM
/**
 * Attaches archive data that the wrapper will own: stores @p data at +0x0 (freed by cMdfArchive::purge) and links it.
 *
 * Linking (cMdfArchive_linkArchive) sets the header, part table and data pointers from @p data.
 *
 * @param data  the MDF archive in memory
 */
void cMdfArchive::attachArchive(void* data)
{
    Archive = data;
    linkArchive((char*)data);
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", attachConstArchive__11cMdfArchivePc);
#ifdef SKIP_ASM
/**
 * Attaches archive data without taking ownership: clears the owned pointer at +0x0 and links the archive.
 *
 * fe/feridermanager calls it with the archive data.
 *
 * @param data  the MDF archive in memory
 */
void cMdfArchive::attachConstArchive(char* data)
{
    *(int*)this = 0;
    linkArchive(data);
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", loadArchive__11cMdfArchiveii);
#ifdef SKIP_ASM
extern "C" char *FILE_loadpack(int, int);

/**
 * Loads an MDF archive file into memory, owns the buffer (+0x0) and links it.
 *
 * Loads with FILE_loadpack(@p name, @p flags), then cMdfArchive_linkArchive sets the header, part table and data pointers.
 *
 * @param name  the archive's file name
 * @param flags  memory flags for the load
 */
void cMdfArchive::loadArchive(int name, int flags)
{
    char *data = FILE_loadpack(name, flags);
    *(char **)this = data;
    linkArchive(data);
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", cMdfArchive_linkArchive);
#ifdef SKIP_ASM
/**
 * Points the wrapper at archive @p data: ArchiveHeader, ModelHeaders (the part table) and Data (the packed data base).
 *
 * The part table starts at @p data plus the header's mHeaderOffset; the data base at @p data plus its mBodyOffset.
 * Called by cMdfArchive_attachArchive, cMdfArchive::attachConstArchive and cMdfArchive::loadArchive after they set the
 * owned pointer.
 *
 * @param data  the MDF archive header
 */
void cMdfArchive::linkArchive(char* data)
{
    tMdfArchive* archive = (tMdfArchive*)data;
    ArchiveHeader = archive;
    // ORIGINAL-PTR: an MDF file blob: its header holds the byte offsets of the model header table (mHeaderOffset) and
    // the packed data (mBodyOffset) from the start of the file.
    ModelHeaders = (tMdfModelHeader*)(data + archive->mHeaderOffset);
    Data = data + archive->mBodyOffset;
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", getNumModelParts__11cMdfArchive);
#ifdef SKIP_ASM
/**
 * Returns the number of model parts in the archive (the header's short at +0x4), or 0 when no archive is linked.
 *
 * @return the model part count
 */
short cMdfArchive::getNumModelParts()
{
    tMdfArchive* header = ArchiveHeader;
    if (((char*)header) != 0) {
        return header->mNumModels;
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("animation/mdfarchive", findModelPart__11cMdfArchivePCc);
#ifdef SKIP_ASM
/**
 * Tells whether the archive has a model part named @p name (case-insensitive).
 *
 * Compares @p name with each 0x60-byte entry of the part table (+0x8), for the header's part count. Unlike
 * cMdfArchive::getNumModelParts it does not check for a missing header.
 *
 * @param name  the part name to look for
 * @return true when found
 */
bool cMdfArchive::findModelPart(const char* name)
{
    int i;
    for (i = 0; i < ArchiveHeader->mNumModels; i++) {
        if (strcasecmp(name, (char*)&ModelHeaders[i]) == 0)
            return true;
    }
    return false;
}
#endif
//100%
INCLUDE_ASM("animation/mdfarchive", getModelPartPtr__11cMdfArchivePCc);
#ifdef SKIP_ASM
/**
 * Returns the archive's 0x60-byte header of the model part named @p name (case-insensitive), or 0 if none.
 *
 * The pointer is into the archive's part table (+0x8); unlike cMdfArchive::getModelPart nothing is copied or unpacked.
 *
 * @param name  the part name to look for
 * @return the part header inside the archive, or 0
 */
char* cMdfArchive::getModelPartPtr(const char* name)
{
    int i;
    for (i = 0; i < ArchiveHeader->mNumModels; i++) {
        if (strcasecmp(name, (char*)&ModelHeaders[i]) == 0)
            return (char*)&ModelHeaders[i];
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", getModelPart__C11cMdfArchivePCc);
#ifdef SKIP_ASM
struct sMdfHeader {
    int pad0;
    short count; // 0x4
};


/**
 * Finds a model part in the MDF archive by name.
 *
 * Compares @p name against each part's name case-insensitively (strcasecmp) and returns the first match
 * through cMdfArchive::getModelPartByIndex().
 *
 * @param name  part name to look for
 * @return the model part, or 0 if no part has that name
 */
char* cMdfArchive::getModelPart(const char* name) const
{
    for (int i = 0; i < ((sMdfHeader*)ArchiveHeader)->count; i++)
    {
        if (strcasecmp(name, ModelHeaders[i].mName) == 0)
            return (char*)getModelPartByIndex(i);
    }
    return 0;
}
#endif


//100%
INCLUDE_ASM("animation/mdfarchive", getModelPartPtrByIndex__11cMdfArchivei);
#ifdef SKIP_ASM
/**
 * Returns the 0x60-byte header of model part @p index inside the archive's part table (+0x8), without copying it.
 *
 * cMdfArchive::getModelPartByIndex returns an unpacked heap copy instead. No bounds check.
 *
 * @param index  the part index
 * @return the part header inside the archive
 */
int cMdfArchive::getModelPartPtrByIndex(int index)
{
    return ((int)ModelHeaders) + (index * 0x60);
}
#endif

//100%
INCLUDE_ASM("animation/mdfarchive", getModelPartByIndex__C11cMdfArchivei);
#ifdef SKIP_ASM
extern "C" void unpack(void* src, void* dst);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern const char str_MdfModel_pct_s[];



/**
 * Returns a new heap copy of one archive part: its 0x60-byte header followed by the unpacked data.
 *
 * The block is dataSize + 0x60 bytes, tagged "MdfModel <part name>" with flags 0x3000000. When dataSize is
 * not 0, the part's packed data at data + dataOffset is unpacked behind the header with unpack (EA's
 * packed-data decoder).
 *
 * @param i  part index in the archive
 * @return the new block (On Tour: tMdfModelHeader*)
 */
void* cMdfArchive::getModelPartByIndex(int i) const
{
    char name[0x40];
    sprintf(name, str_MdfModel_pct_s, &ModelHeaders[i]);
    char* model = (char*)operator_new(ModelHeaders[i].mDataSize + 0x60, name, 0x3000000, 0);
    MEM_copy(model, &ModelHeaders[i], 0x60);
    if (ModelHeaders[i].mDataSize)
    {
        unpack(Data + ModelHeaders[i].mDataOffset, model + 0x60);
    }
    return model;
}
#endif
