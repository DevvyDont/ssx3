// pc/tracks/thumbs.cpp: the Track Packs courses' thumbnails (round TH; docs/tracks/THUMBNAILS.md). Host build only.
//
// One code path for every course (THUMBNAILS.md section 3): a source picture (the course rendered from its thumbnail
// camera, or a custom track's own picture) -> its centred square -> kPcThumbSize -> the frame of SSX 3's course
// pictures (black, stepped corners) -> a white line and the course's name at the top right, in the front end's font.
// The picture is made on the player's machine from the player's own disc and kept beside the pack:
// <mount>/THUMBS/<ENGINE>.PNG, with <ENGINE>.TXT naming the camera and the course's files it was made from (a change
// of either makes it again). Nothing here is part of a track's content hash (its JSON, picture and worlds), so a
// thumbnail never changes a course's hash or its boards.
//
//  - The cameras: kCameras (the 20 imported courses; numbers only), a custom track's JSON "thumbnail" object, or the
//    developer's own (the save folder's thumbcams.txt, written by `thumbcam save`: tried first).
//  - The shot (`thumbcam shot`, the run): the camera held (thumbcam.cpp: the riders, their trails and the HUD hidden)
//    for kSettleFrames, one frame captured (host/gfx framedump.h), composed and written.
//  - The run (SSX3_THUMBS=stale|all|ENGINE[,ENGINE...]; pc/tracks/packman.cpp starts it when a mounted course's
//    thumbnail is missing or stale): each course of the mounts loaded in turn as a one-rider descriptor race on its
//    camera's world, shot and left; progress lines on stdout ("thumb I N ENGINE", "done ENGINE", "failed ENGINE WHY",
//    "finished OK FAILED N"); then the process exits (0: all made). SSX3_THUMBS_WEB=DIR also writes each raw picture
//    (the website's, 16:9 at kPcThumbWebW x kPcThumbWebH when the window is 16:9) as DIR/<ENGINE>.png.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../host/gfx/framedump.h"
#include "../../host/plat/console.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../../host/plat/savefs.h"
#include "../net/race.h"
#include "../net/track.h"
#include "../ui/ui.h"
#include "../freecam.h"
#include "packman.h"
#include "packs.h"
#include "thumbs.h"

extern "C" unsigned char* GfxTextureRgba(int id, int* w, int* h);    // host/gfx/pcgraphicsman.cpp (round TH)

namespace {

/** The format of the thumbnail and its .TXT (a change makes every thumbnail again). */
const int kFormat = 1;
/** Frames the held camera is drawn before the capture (the stream, the levels of detail, the sky's fade). */
const int kSettleFrames = 50;
/** Frames a capture may take, and a course's whole shot in the run, before it counts as failed. */
const int kCaptureFrames = 30, kCourseFrames = 60 * 90;
/** The preview's time on screen (ms). */
const unsigned int kPreviewMs = 6000;

/**
 * The 20 imported courses' thumbnail cameras (the developer's shots, framed with the free camera on 2026-12-14; round
 * TH's first set replaced), in the style of SSX 3's course pictures.
 */
struct sCamRow {
    const char* engine;
    PcThumbCamera cam;
};
const sCamRow kCameras[] = {
    {"TRK_GARI", {{66899.0f, 140199.0f, -134785.0f}, {66687.0f, 141037.0f, -135289.0f}, 55.3f, 0.0f, 'R', 0}},
    {"TRK_SNOW", {{43295.0f, -596.0f, -52024.0f}, {44194.0f, -912.0f, -52328.0f}, 60.3f, 0.0f, 'R', 0}},
    {"TRK_ELYSIUM", {{102576.0f, 28249.0f, -69718.0f}, {103430.0f, 27887.0f, -70091.0f}, 60.3f, 0.0f, 'R', 0}},
    {"TRK_MESA", {{57682.0f, 60954.0f, -89316.0f}, {56863.0f, 61025.0f, -89886.0f}, 60.3f, 0.0f, 'R', 0}},
    {"TRK_MERQUER", {{-30095.0f, 234746.0f, -150835.0f}, {-29213.0f, 235042.0f, -151203.0f}, 60.3f, 0.0f, 'R', 0}},
    {"TRK_MEGAPLE", {{-13277.0f, -23263.0f, -36306.0f}, {-12770.0f, -22494.0f, -36697.0f}, 60.3f, 0.0f, 'R', 0}},
    {"TRK_ALOHA", {{14547.0f, -22794.0f, 30846.0f}, {14765.0f, -21854.0f, 31108.0f}, 60.3f, 0.0f, 'R', 0}},
    {"TRK_ALASKA", {{75657.0f, 161454.0f, -141140.0f}, {76316.0f, 160925.0f, -141675.0f}, 60.3f, 0.0f, 'R', 0}},
    {"TRK_UNTRACK", {{60506.0f, 9503.0f, -49172.0f}, {59797.0f, 10086.0f, -48776.0f}, 60.3f, 0.0f, 'F', 0}},
    {"TRK_PIPE", {{6674.0f, 18532.0f, 1076.0f}, {6075.0f, 19322.0f, 939.0f}, 70.3f, 0.0f, 'S', 0}},
    {"TRK_TRICK", {{-1570.0f, 30788.0f, -25332.0f}, {-1336.0f, 30045.0f, -24705.0f}, 60.3f, 0.0f, 'F', 0}},
    {"OG_WARMUP", {{-2214.0f, -187162.0f, -19132.0f}, {-1828.0f, -186379.0f, -19620.0f}, 70.3f, 0.0f, 'F', 0}},
    {"OG_SNOW", {{44367.0f, 5361.0f, -47706.0f}, {44903.0f, 4571.0f, -48001.0f}, 60.3f, 0.0f, 'R', 0}},
    {"OG_ELYSIUM", {{44963.0f, 138312.0f, -177692.0f}, {44606.0f, 139118.0f, -178165.0f}, 60.3f, 0.0f, 'R', 0}},
    {"OG_MESA", {{36540.0f, 13561.0f, -17923.0f}, {37210.0f, 12882.0f, -18223.0f}, 60.3f, 0.0f, 'R', 0}},
    {"OG_MERQUERY", {{2162.0f, 4253.0f, 2599.0f}, {1526.0f, 4835.0f, 2093.0f}, 60.3f, 0.0f, 'R', 0}},
    {"OG_MEGAPLEX", {{-7691.0f, -14182.0f, -40855.0f}, {-6858.0f, -13865.0f, -41308.0f}, 70.3f, 0.0f, 'R', 0}},
    {"OG_PIPE", {{3902.0f, 96854.0f, -47931.0f}, {3590.0f, 97710.0f, -48343.0f}, 60.3f, 0.0f, 'S', 0}},
    {"OG_ALOHA", {{-15876.0f, 5634.0f, -12438.0f}, {-15658.0f, 6500.0f, -12888.0f}, 60.3f, 0.0f, 'R', 0}},
    {"OG_UNTRACK", {{-32705.0f, -49662.0f, 45652.0f}, {-31856.0f, -49331.0f, 45239.0f}, 60.3f, 0.0f, 'F', 0}},
};

// ---- small helpers ------------------------------------------------------------------------------------------------

unsigned int Fnv(unsigned int h, const void* p, unsigned int n)
{
    const unsigned char* b = (const unsigned char*)p;
    for (unsigned int i = 0; i < n; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}

/** The camera as one line of numbers (the .TXT's, thumbcams.txt's and the console's). */
void CameraText(const PcThumbCamera* c, char* out, int size)
{
    snprintf(out, size, "%c %.0f %.0f %.0f %.0f %.0f %.0f %.1f %.0f %d", c->world ? c->world : 'R', c->eye[0],
             c->eye[1], c->eye[2], c->at[0], c->at[1], c->at[2], c->fov, c->farClip, c->snow);
}

int ParseCamera(const char* text, PcThumbCamera* c)
{
    memset(c, 0, sizeof *c);
    char w = 0;
    int snow = 0;
    int n = sscanf(text, " %c %f %f %f %f %f %f %f %f %d", &w, &c->eye[0], &c->eye[1], &c->eye[2], &c->at[0],
                   &c->at[1], &c->at[2], &c->fov, &c->farClip, &snow);
    c->world = w == 'F' || w == 'S' ? w : 'R';
    c->snow = (char)(snow != 0);
    return n >= 8;
}

/** The JSON value after "key": (a minimal scan, as packs.cpp's), or 0. */
const char* Value(const char* json, const char* key)
{
    char pat[48];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char* p = strstr(json, pat);
    if (!p)
        return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    if (*p++ != ':')
        return 0;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    return p;
}

/** Reads "[x, y, z]" at @p p into @p v. @return 1 */
int Vec3(const char* p, float v[3])
{
    return p && sscanf(p, " [ %f , %f , %f ]", &v[0], &v[1], &v[2]) == 3;
}

/** A track's JSON (through the mounts) into @p out. @return its length, or 0 */
int TrackJson(const char* engine, char* out, int size)
{
    char path[64];
    snprintf(path, sizeof path, "/DATA/WORLDS/%s.JSON", engine);
    long n = PlatOverlayReadPath(path, 0, out, (unsigned int)size - 1, 0);
    if (n <= 0)
        return 0;
    out[n] = 0;
    return (int)n;
}

/**
 * A custom track's JSON "thumbnail" (THUMBNAILS.md section 2): {"eye": [x, y, z], "at": [x, y, z], "fov": deg,
 * "world": "race"|"freeride"|"freestyle", "snow": 0|1} or {"image": "NAME.PNG"} (@p image gets the name).
 */
int JsonThumbnail(const char* engine, PcThumbCamera* cam, char* image, int imageSize)
{
    static char json[16384];
    if (!TrackJson(engine, json, sizeof json))
        return 0;
    const char* t = Value(json, "thumbnail");
    if (!t || *t != '{')
        return 0;
    const char* end = strchr(t, '}');
    if (!end)
        return 0;
    char obj[512];
    snprintf(obj, sizeof obj, "%.*s", (int)(end - t + 1), t);
    const char* im = Value(obj, "image");
    if (im && *im == '"' && image) {
        snprintf(image, imageSize, "%.*s", (int)strcspn(im + 1, "\""), im + 1);
        return 2;
    }
    memset(cam, 0, sizeof *cam);
    if (!Vec3(Value(obj, "eye"), cam->eye) || !Vec3(Value(obj, "at"), cam->at))
        return 0;
    const char* f = Value(obj, "fov");
    cam->fov = f ? (float)atof(f) : 50.0f;
    const char* w = Value(obj, "world");
    cam->world = w && !strncmp(w, "\"freeride", 9) ? 'F' : w && !strncmp(w, "\"freestyle", 10) ? 'S' : 'R';
    const char* sn = Value(obj, "snow");
    cam->snow = (char)(sn && atoi(sn) != 0);
    return 1;
}

/** The developer's own cameras: the save folder's thumbcams.txt ("ENGINE W ex ey ez ax ay az fov far snow"). */
void OwnCamerasPath(char* out, int size)
{
    snprintf(out, size, "%s" SAVEFS_SEP "thumbcams.txt", SaveFsRoot());
}

int OwnCamera(const char* engine, PcThumbCamera* cam)
{
    char path[kSaveFsPathMax];
    OwnCamerasPath(path, sizeof path);
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(path, &data, &size) != 0 || !data)
        return 0;
    int found = 0;
    size_t n = strlen(engine);
    for (char* line = (char*)data; line < (char*)data + size && !found;) {
        char* next = (char*)memchr(line, '\n', (char*)data + size - line);
        if (next)
            *next = 0;
        if (!strncmp(line, engine, n) && line[n] == ' ')
            found = ParseCamera(line + n + 1, cam);
        line = next ? next + 1 : (char*)data + size;
    }
    free(data);
    return found;
}

/** The shown world's suffix for the world a camera names, the track's worlds considered ('R' else 'F'). */
char WorldFor(const char* engine, char want)
{
    char path[64];
    const char order[4] = {want ? want : 'R', 'R', 'F', 'S'};
    for (int i = 0; i < 4; i++) {
        snprintf(path, sizeof path, "/DATA/WORLDS/%s_%c.BIG", engine, order[i]);
        if (PlatOverlayMountOf(path))
            return order[i];
    }
    return 0;
}

/** The course's files as one key (the JSON's bytes and every world's size): another conversion, another key. */
unsigned int FilesKey(const char* engine)
{
    static char json[16384];
    int n = TrackJson(engine, json, sizeof json);
    unsigned int h = Fnv(2166136261u, json, (unsigned int)n);
    static const char* const kSuffix[] = {".SSH", "_F.BIG", "_R.BIG", "_S.BIG"};
    for (int i = 0; i < 4; i++) {
        char path[64];
        unsigned int size = 0;
        snprintf(path, sizeof path, "/DATA/WORLDS/%s%s", engine, kSuffix[i]);
        char b;
        if (PlatOverlayReadPath(path, 0, &b, 0, &size) < 0)
            size = 0;
        h = Fnv(h, &size, sizeof size);
    }
    return h;
}

/** The .TXT of a thumbnail of @p engine made from @p source (a camera's numbers, or "image NAME"). */
void Stamp(const char* engine, const char* source, char* out, int size)
{
    snprintf(out, size, "format %d\nsource %s\nfiles %08x\n", kFormat, source, FilesKey(engine));
}

/** The source the course's thumbnail is made from now (its camera, or its own picture), or "" with neither. */
void SourceFor(const char* engine, char* out, int size)
{
    PcThumbCamera cam;
    char image[64] = "";
    out[0] = 0;
    if (JsonThumbnail(engine, &cam, image, sizeof image) == 2)
        snprintf(out, size, "image %s", image);
    else if (PcThumbCameraOf(engine, &cam))
        CameraText(&cam, out, size);
}

/** What the thumbnail's .TXT holds for the course now (its source, its files, the format), or "" with no source. */
void StampFor(const char* engine, char* out, int size)
{
    char source[160];
    SourceFor(engine, source, sizeof source);
    out[0] = 0;
    if (source[0])
        Stamp(engine, source, out, size);
}

// ---- PNG: the thumbnails' files (stored deflate out; any 8-bit non-interlaced PNG in) -----------------------------

void Put32(unsigned char* p, unsigned int v)
{
    p[0] = (unsigned char)(v >> 24), p[1] = (unsigned char)(v >> 16), p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

unsigned int Get32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

unsigned int Crc(unsigned int crc, const unsigned char* p, size_t n)
{
    static unsigned int table[256];
    if (!table[1])
        for (unsigned int i = 0; i < 256; i++) {
            unsigned int c = i;
            for (int k = 0; k < 8; k++)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    crc = ~crc;
    while (n--)
        crc = table[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

/** An RGB PNG of @p rgba (w x h, A ignored) in memory, stored deflate (malloc'd; *@p size bytes). */
unsigned char* EncodePng(const unsigned char* rgba, int w, int h, unsigned int* size)
{
    size_t row = (size_t)w * 3 + 1, raw = row * h, blocks = (raw + 65534) / 65535;
    size_t zlen = 2 + raw + blocks * 5 + 4, total = 8 + 25 + 12 + zlen + 12;
    unsigned char* out = (unsigned char*)malloc(total);
    if (!out)
        return 0;
    static const unsigned char kSig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    memcpy(out, kSig, 8);
    unsigned char* p = out + 8;
    Put32(p, 13), memcpy(p + 4, "IHDR", 4), Put32(p + 8, (unsigned int)w), Put32(p + 12, (unsigned int)h);
    p[16] = 8, p[17] = 2, p[18] = p[19] = p[20] = 0;
    Put32(p + 21, Crc(0, p + 4, 17));
    p += 25;
    Put32(p, (unsigned int)zlen), memcpy(p + 4, "IDAT", 4);
    unsigned char* z = p + 8;
    size_t o = 0;
    z[o++] = 0x78, z[o++] = 0x01;
    unsigned int a1 = 1, a2 = 0;
    size_t at = 0;
    for (size_t done = 0; done < raw;) {
        size_t n = raw - done < 65535 ? raw - done : 65535;
        z[o++] = (unsigned char)(done + n == raw);
        z[o++] = (unsigned char)n, z[o++] = (unsigned char)(n >> 8);
        z[o++] = (unsigned char)~n, z[o++] = (unsigned char)(~n >> 8);
        for (size_t k = 0; k < n; k++, at++) {
            size_t y = at / row, x = at % row;
            unsigned char b = x == 0 ? 0 : rgba[(y * w + (x - 1) / 3) * 4 + (x - 1) % 3];
            z[o++] = b;
            a1 = (a1 + b) % 65521;
            a2 = (a2 + a1) % 65521;
        }
        done += n;
    }
    Put32(z + o, (a2 << 16) | a1);
    o += 4;
    Put32(p + 8 + o, Crc(0, p + 4, o + 4));
    p += 12 + o;
    Put32(p, 0), memcpy(p + 4, "IEND", 4), Put32(p + 8, Crc(0, p + 4, 4));
    *size = (unsigned int)(p + 12 - out);
    return out;
}

/** A deflate stream's reader (RFC 1951: stored, fixed and dynamic Huffman blocks). */
struct Inflate {
    const unsigned char* in;
    size_t inLen, pos;
    unsigned int bits, nbits;
    unsigned char* out;
    size_t outLen, outCap;
    int bad;

    unsigned int Bit(int n)
    {
        while (nbits < (unsigned int)n) {
            if (pos >= inLen) {
                bad = 1;
                return 0;
            }
            bits |= (unsigned int)in[pos++] << nbits;
            nbits += 8;
        }
        unsigned int v = bits & ((1u << n) - 1);
        bits >>= n;
        nbits -= n;
        return v;
    }
    void Put(unsigned char b)
    {
        if (outLen < outCap)
            out[outLen++] = b;
        else
            bad = 1;
    }
    struct Huff {
        unsigned short count[16], symbol[320];
    };
    static void Build(Huff* h, const unsigned char* lengths, int n)
    {
        unsigned short offs[16];
        memset(h->count, 0, sizeof h->count);
        for (int i = 0; i < n; i++)
            h->count[lengths[i]]++;
        h->count[0] = 0;
        offs[1] = 0;
        for (int i = 1; i < 15; i++)
            offs[i + 1] = (unsigned short)(offs[i] + h->count[i]);
        for (int i = 0; i < n; i++)
            if (lengths[i])
                h->symbol[offs[lengths[i]]++] = (unsigned short)i;
    }
    int Decode(const Huff* h)
    {
        int code = 0, first = 0, index = 0;
        for (int len = 1; len < 16; len++) {
            code |= (int)Bit(1);
            int count = h->count[len];
            if (code - count < first)
                return h->symbol[index + (code - first)];
            index += count;
            first += count;
            first <<= 1;
            code <<= 1;
            if (bad)
                return -1;
        }
        bad = 1;
        return -1;
    }
    void Codes(const Huff* lit, const Huff* dist)
    {
        static const unsigned short kLenBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43,
                                                    51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
        static const unsigned char kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4,
                                                    4, 4, 4, 5, 5, 5, 5, 0};
        static const unsigned short kDistBase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
                                                     257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193,
                                                     12289, 16385, 24577};
        static const unsigned char kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8,
                                                     9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
        for (;;) {
            int sym = Decode(lit);
            if (bad || sym == 256)
                return;
            if (sym < 256) {
                Put((unsigned char)sym);
                continue;
            }
            sym -= 257;
            if (sym >= 29 || bad) {
                bad = 1;
                return;
            }
            size_t len = kLenBase[sym] + Bit(kLenExtra[sym]);
            int d = Decode(dist);
            if (d < 0 || d >= 30) {
                bad = 1;
                return;
            }
            size_t back = kDistBase[d] + Bit(kDistExtra[d]);
            if (back > outLen) {
                bad = 1;
                return;
            }
            for (size_t k = 0; k < len && !bad; k++)
                Put(out[outLen - back]);
        }
    }
    int Run()
    {
        int last;
        do {
            last = (int)Bit(1);
            int type = (int)Bit(2);
            if (type == 0) {
                bits = nbits = 0;
                if (pos + 4 > inLen)
                    return 0;
                unsigned int n = in[pos] | in[pos + 1] << 8;
                pos += 4;
                if (pos + n > inLen)
                    return 0;
                for (unsigned int k = 0; k < n; k++)
                    Put(in[pos + k]);
                pos += n;
            } else if (type == 1) {
                static Huff lit, dist;
                static int built;
                if (!built) {
                    unsigned char l[288];
                    for (int i = 0; i < 288; i++)
                        l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
                    Build(&lit, l, 288);
                    for (int i = 0; i < 30; i++)
                        l[i] = 5;
                    Build(&dist, l, 30);
                    built = 1;
                }
                Codes(&lit, &dist);
            } else if (type == 2) {
                static const unsigned char kOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14,
                                                         1, 15};
                int nlen = (int)Bit(5) + 257, ndist = (int)Bit(5) + 1, ncode = (int)Bit(4) + 4;
                unsigned char lengths[320];
                memset(lengths, 0, sizeof lengths);
                for (int i = 0; i < ncode; i++)
                    lengths[kOrder[i]] = (unsigned char)Bit(3);
                Huff lencode, lit, dist;
                Build(&lencode, lengths, 19);
                memset(lengths, 0, sizeof lengths);
                for (int i = 0; i < nlen + ndist && !bad;) {
                    int sym = Decode(&lencode);
                    if (sym < 16) {
                        lengths[i++] = (unsigned char)sym;
                        continue;
                    }
                    int rep = sym == 16 ? 3 + (int)Bit(2) : sym == 17 ? 3 + (int)Bit(3) : 11 + (int)Bit(7);
                    unsigned char v = sym == 16 && i > 0 ? lengths[i - 1] : 0;
                    if (sym == 16 && i == 0)
                        bad = 1;
                    while (rep-- && i < nlen + ndist)
                        lengths[i++] = v;
                }
                Build(&lit, lengths, nlen);
                Build(&dist, lengths + nlen, ndist);
                Codes(&lit, &dist);
            } else {
                return 0;
            }
            if (bad)
                return 0;
        } while (!last);
        return 1;
    }
};

/** An 8-bit, non-interlaced grey / RGB / RGBA / grey-alpha PNG as RGBA (malloc'd), or 0. */
unsigned char* DecodePng(const unsigned char* d, unsigned int n, int* w, int* h)
{
    if (n < 33 || memcmp(d + 1, "PNG", 3) || memcmp(d + 12, "IHDR", 4))
        return 0;
    int width = (int)Get32(d + 16), height = (int)Get32(d + 20), depth = d[24], type = d[25];
    int bpp = type == 0 ? 1 : type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 0;
    if (depth != 8 || !bpp || d[28] != 0 || width <= 0 || height <= 0 || width > 8192 || height > 8192)
        return 0;
    size_t zlen = 0;
    for (unsigned int p = 8; p + 12 <= n;) {    // the IDAT chunks' total
        unsigned int len = Get32(d + p);
        if (!memcmp(d + p + 4, "IDAT", 4))
            zlen += len;
        p += 12 + len;
    }
    unsigned char* z = (unsigned char*)malloc(zlen + 1);
    size_t rowBytes = (size_t)width * bpp + 1, rawLen = rowBytes * height;
    unsigned char* raw = (unsigned char*)malloc(rawLen);
    unsigned char* rgba = (unsigned char*)malloc((size_t)width * height * 4);
    int ok = z && raw && rgba;
    size_t at = 0;
    for (unsigned int p = 8; ok && p + 12 <= n;) {
        unsigned int len = Get32(d + p);
        if (p + 12 + len > n)
            break;
        if (!memcmp(d + p + 4, "IDAT", 4))
            memcpy(z + at, d + p + 8, len), at += len;
        p += 12 + len;
    }
    if (ok) {
        Inflate f;
        memset(&f, 0, sizeof f);
        f.in = z + 2, f.inLen = zlen > 2 ? zlen - 2 : 0;
        f.out = raw, f.outCap = rawLen;
        ok = zlen > 2 && f.Run() && f.outLen == rawLen;
    }
    for (int y = 0; ok && y < height; y++) {    // the filters, then RGBA
        unsigned char* r = raw + rowBytes * y + 1;
        const unsigned char* up = y ? r - rowBytes : 0;
        int filter = r[-1];
        for (size_t i = 0; i < rowBytes - 1; i++) {
            int a = i >= (size_t)bpp ? r[i - bpp] : 0, b = up ? up[i] : 0, c = up && i >= (size_t)bpp ? up[i - bpp] : 0;
            int pr = a;
            if (filter == 2)
                pr = b;
            else if (filter == 3)
                pr = (a + b) / 2;
            else if (filter == 4) {
                int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c);
                pr = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
            } else if (filter == 0)
                pr = 0;
            r[i] = (unsigned char)(r[i] + pr);
        }
        for (int x = 0; x < width; x++) {
            const unsigned char* s = r + x * bpp;
            unsigned char* o = rgba + ((size_t)y * width + x) * 4;
            o[0] = s[0], o[1] = bpp >= 3 ? s[1] : s[0], o[2] = bpp >= 3 ? s[2] : s[0];
            o[3] = bpp == 4 ? s[3] : bpp == 2 ? s[1] : 255;
        }
    }
    free(z);
    free(raw);
    if (!ok) {
        free(rgba);
        return 0;
    }
    *w = width, *h = height;
    return rgba;
}

// ---- the composition (THUMBNAILS.md section 3) ---------------------------------------------------------------------

/** @p src's area [sx, sx + sw) x [sy, sy + sh) resampled to @p dst (dw x dh) by area averaging. */
void Resample(const unsigned char* src, int stride, float sx, float sy, float sw, float sh, unsigned char* dst, int dw,
              int dh)
{
    const float kx = sw / dw, ky = sh / dh;
    for (int y = 0; y < dh; y++) {
        float y0 = sy + y * ky, y1 = y0 + ky;
        for (int x = 0; x < dw; x++) {
            float x0 = sx + x * kx, x1 = x0 + kx, acc[3] = {0, 0, 0}, total = 0.0f;
            for (int yy = (int)y0; yy < (int)(y1 + 0.999f); yy++) {
                float wy = (yy + 1 < y1 ? yy + 1 : y1) - (yy > y0 ? yy : y0);
                if (wy <= 0.0f)
                    continue;
                for (int xx = (int)x0; xx < (int)(x1 + 0.999f); xx++) {
                    float wx = (xx + 1 < x1 ? xx + 1 : x1) - (xx > x0 ? xx : x0);
                    if (wx <= 0.0f)
                        continue;
                    const unsigned char* p = src + (size_t)yy * stride + (size_t)xx * 4;
                    for (int c = 0; c < 3; c++)
                        acc[c] += p[c] * wx * wy;
                    total += wx * wy;
                }
            }
            unsigned char* o = dst + ((size_t)y * dw + x) * 4;
            for (int c = 0; c < 3; c++)
                o[c] = (unsigned char)(total > 0.0f ? acc[c] / total + 0.5f : 0.0f);
            o[3] = 255;
        }
    }
}

/**
 * The frame of SSX 3's course pictures (measured on its 256 x 256 pictures: the pixels black in all 17): black
 * outside this outline, in 256ths of the side: the top 10 deep up to a step at 110-113, then 7; the right 5, deeper
 * (10) below a slant at 178-188; the bottom 5, deeper (11) right of a slant at 205-211; the left 3.
 */
const float kOutline[][2] = {{3, 10}, {110, 10}, {113, 7}, {251, 7}, {251, 178}, {246, 188}, {246, 245}, {211, 245},
                             {205, 251}, {3, 251}};

int Inside(float x, float y)
{
    const int n = (int)(sizeof kOutline / sizeof kOutline[0]);
    int in = 0;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        float xi = kOutline[i][0], yi = kOutline[i][1], xj = kOutline[j][0], yj = kOutline[j][1];
        if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi)
            in = !in;
    }
    return in;
}

void Frame(unsigned char* pic, int size)
{
    const float k = 256.0f / size;
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            int cover = 0;                      // 2 x 2 samples: a soft edge on the slants
            for (int s = 0; s < 4; s++)
                cover += Inside((x + 0.25f + 0.5f * (s & 1)) * k, (y + 0.25f + 0.5f * (s >> 1)) * k);
            unsigned char* p = pic + ((size_t)y * size + x) * 4;
            for (int c = 0; c < 3; c++)
                p[c] = (unsigned char)(p[c] * cover / 4);
        }
}

/** Blends @p colour (RGB) at @p alpha (0 .. 1) over pixel (@p x, @p y). */
void Blend(unsigned char* pic, int size, int x, int y, const unsigned char colour[3], float alpha)
{
    if (x < 0 || y < 0 || x >= size || y >= size || alpha <= 0.0f)
        return;
    unsigned char* p = pic + ((size_t)y * size + x) * 4;
    alpha = alpha > 1.0f ? 1.0f : alpha;
    for (int c = 0; c < 3; c++)
        p[c] = (unsigned char)(p[c] + (colour[c] - p[c]) * alpha + 0.5f);
}

/** The front end's font, decoded once: its texture's coverage (alpha, 0 .. 1 as bytes) and the texture's size. */
struct {
    int tried, w, h, line;
    unsigned char* alpha;
} sFont;

int LoadFont()
{
    if (sFont.alpha)
        return 1;
    int tex = 0, line = 0;
    if (!PcThumbFontInfo(&tex, &line))
        return 0;
    int w = 0, h = 0;
    unsigned char* rgba = GfxTextureRgba(tex, &w, &h);
    if (!rgba)
        return 0;
    int maxA = 1;
    for (int i = 0; i < w * h; i++)
        maxA = rgba[i * 4 + 3] > maxA ? rgba[i * 4 + 3] : maxA;
    sFont.alpha = (unsigned char*)malloc((size_t)w * h);
    for (int i = 0; sFont.alpha && i < w * h; i++)
        sFont.alpha[i] = (unsigned char)(rgba[i * 4 + 3] * 255 / maxA);
    free(rgba);
    sFont.w = w, sFont.h = h, sFont.line = line > 0 ? line : 28;
    HostLog("thumbs", "the front end's font: texture %d (%dx%d, alpha up to %d), line %d", tex, w, h, maxA, line);
    return sFont.alpha != 0;
}

/** The font's coverage at texel (@p u, @p v) (bilinear), 0 .. 1. */
float FontAt(float u, float v)
{
    int x0 = (int)(u - 0.5f), y0 = (int)(v - 0.5f);
    float fx = u - 0.5f - x0, fy = v - 0.5f - y0, a = 0.0f;
    for (int k = 0; k < 4; k++) {
        int x = x0 + (k & 1), y = y0 + (k >> 1);
        if (x < 0 || y < 0 || x >= sFont.w || y >= sFont.h)
            continue;
        float wgt = ((k & 1) ? fx : 1.0f - fx) * ((k >> 1) ? fy : 1.0f - fy);
        a += sFont.alpha[(size_t)y * sFont.w + x] / 255.0f * wgt;
    }
    return a;
}

/** The width of @p text in thumbnail pixels at @p scale (font pixels -> thumbnail pixels). */
float TextWidth(const char* text, float scale)
{
    float w = 0.0f;
    PcThumbGlyph g;
    for (const unsigned char* c = (const unsigned char*)text; *c; c++)
        if (PcThumbFontGlyph(*c, &g))
            w += g.advance * scale;
    return w;
}

/** @p text at (@p x, @p y) (its line's top left), @p scale, in @p colour; @p shadow: the drop shadow and an outline. */
void DrawText(unsigned char* pic, int size, float x, float y, float scale, const char* text)
{
    static const unsigned char kInk[3] = {255, 255, 255}, kDark[3] = {6, 10, 22};
    for (int pass = 0; pass < 2; pass++) {      // the dark under-layer (outline and shadow), then the white
        float px = x;
        PcThumbGlyph g;
        for (const unsigned char* c = (const unsigned char*)text; *c; c++) {
            if (!PcThumbFontGlyph(*c, &g))
                continue;
            float gx = px + g.xoffset * scale, gy = y + g.yoffset * scale, gw = g.w * scale, gh = g.h * scale;
            int pad = pass == 0 ? 3 : 0;
            for (int ty = (int)gy - pad; ty <= (int)(gy + gh) + pad; ty++)
                for (int tx = (int)gx - pad; tx <= (int)(gx + gw) + pad; tx++) {
                    float a;
                    if (pass == 1) {
                        a = FontAt(g.u + (tx + 0.5f - gx) / scale, g.v + (ty + 0.5f - gy) / scale);
                        if ((tx + 0.5f - gx) < 0 || (ty + 0.5f - gy) < 0 || tx + 0.5f > gx + gw || ty + 0.5f > gy + gh)
                            a = 0.0f;
                        Blend(pic, size, tx, ty, kInk, a);
                    } else {                    // the outline (1 px around) and the shadow (down right)
                        float best = 0.0f;
                        static const float kOff[][3] = {{-1, 0, 0.8f}, {1, 0, 0.8f}, {0, -1, 0.8f}, {0, 1, 0.8f},
                                                        {1.5f, 1.5f, 0.75f}, {2.0f, 2.0f, 0.6f}};
                        for (int o = 0; o < 6; o++) {
                            float sx = tx + 0.5f - kOff[o][0] - gx, sy = ty + 0.5f - kOff[o][1] - gy;
                            if (sx < 0 || sy < 0 || sx > gw || sy > gh)
                                continue;
                            float v = FontAt(g.u + sx / scale, g.v + sy / scale) * kOff[o][2];
                            best = v > best ? v : best;
                        }
                        Blend(pic, size, tx, ty, kDark, best);
                    }
                }
            px += g.advance * scale;
        }
    }
}

/** One streak of the white line: from @p x0 to @p x1 at row @p y, fading in over its first @p fade of its length. */
void Streak(unsigned char* pic, int size, float x0, float x1, float y, float fade)
{
    static const unsigned char kWhite[3] = {255, 255, 255};
    const float k = size / 256.0f;
    for (int px = (int)x0; px < (int)x1; px++) {
        float t = (px - x0) / (x1 - x0 > 1.0f ? x1 - x0 : 1.0f);
        float a = fade > 0.0f && t < fade ? t / fade : 1.0f;
        for (int dy = -2; dy <= 2; dy++) {
            float core = dy == 0 ? 1.0f : (dy == -1 || dy == 1) ? 0.55f : 0.12f;     // the line and its glow
            Blend(pic, size, px, (int)(y + dy * k * 0.75f + 0.5f), kWhite, a * core);
        }
    }
}

/**
 * The name at the top right and the white line through it, as SSX 3's pictures have them (measured on its 17): the
 * name's capitals about 18 / 256 of the side high, their tops 11 down, the name's right end 241 across; the line at
 * the capitals' middle, 40 to 75 long, fading in from the left and ending 7 before the name, and a stub of it after
 * the name up to the frame when there is room. A long name shrinks to fit left of the frame's top step.
 */
void Title(unsigned char* pic, int size, const char* title)
{
    const float k = size / 256.0f;
    if (!LoadFont() || !title || !*title)
        return;
    float scale = 27.0f * k / sFont.line;       // the font's line (29 pixels) at 27 / 256 of the side
    float w = TextWidth(title, scale), right = 241.0f * k, room = 222.0f * k;
    if (w > room) {
        scale *= room / w;
        w = room;
    }
    float x = right - w, y = 8.0f * k;
    float lineY = y + 13.0f * scale, lineEnd = x - 7.0f * k;
    float lineStart = lineEnd - 75.0f * k > 8.0f * k ? lineEnd - 75.0f * k : 8.0f * k;
    if (lineEnd - lineStart >= 12.0f * k)
        Streak(pic, size, lineStart, lineEnd, lineY, 0.45f);
    Streak(pic, size, right + 3.0f * k, 249.0f * k, lineY, 0.0f);
    DrawText(pic, size, x, y, scale, title);
}

/** The thumbnail of source picture @p src (sw x sh): its centred square, scaled, framed and named. */
unsigned char* Compose(const unsigned char* src, int sw, int sh, const char* title)
{
    unsigned char* pic = (unsigned char*)malloc((size_t)kPcThumbSize * kPcThumbSize * 4);
    if (!pic)
        return 0;
    float side = sw < sh ? (float)sw : (float)sh;
    Resample(src, sw * 4, (sw - side) * 0.5f, (sh - side) * 0.5f, side, side, pic, kPcThumbSize, kPcThumbSize);
    Frame(pic, kPcThumbSize);
    Title(pic, kPcThumbSize, title);
    return pic;
}

const char* TitleOf(const char* engine)
{
    for (int p = 0; p < kPcPackCount; p++)
        for (int i = 0; i < PcPacksCount(p); i++) {
            const PcPackTrack* t = PcPacksTrack(p, i);
            if (t && !strcmp(t->engine, engine))
                return t->title;
        }
    return engine;
}

/**
 * Writes the thumbnail of @p engine from picture @p src (sw x sh), and its .TXT naming @p source (the camera's
 * numbers or "image NAME"); the composed picture in @p composed when not null (the caller frees it). @return 1
 */
int WriteThumb(const char* engine, const char* source, const unsigned char* src, int sw, int sh,
               unsigned char** composed)
{
    char path[kSaveFsPathMax], dir[kSaveFsPathMax];
    if (!PcThumbPath(engine, path, sizeof path))
        return 0;
    snprintf(dir, sizeof dir, "%s", path);
    char* cut = strrchr(dir, SAVEFS_SEP[0]);
    if (cut)
        *cut = 0;
    SaveFsMkdirs(dir);
    unsigned char* pic = Compose(src, sw, sh, TitleOf(engine));
    unsigned int size = 0;
    unsigned char* png = pic ? EncodePng(pic, kPcThumbSize, kPcThumbSize, &size) : 0;
    int ok = png && SaveFsWriteAtomic(path, png, size) == 0;
    free(png);
    if (ok) {
        char stamp[256], txt[kSaveFsPathMax];
        Stamp(engine, source, stamp, sizeof stamp);
        snprintf(txt, sizeof txt, "%.*s.TXT", (int)(strlen(path) - 4), path);
        ok = SaveFsWriteAtomic(txt, stamp, (unsigned int)strlen(stamp)) == 0;
    }
    HostLog("thumbs", "%s: the thumbnail %s (%dx%d source)", engine, ok ? "written" : "NOT written", sw, sh);
    if (composed)
        *composed = pic;
    else
        free(pic);
    PcUiThumbReload(engine);
    return ok;
}

/** The website's picture (SSX3_THUMBS_WEB, `thumbcam shot web`): the raw picture as DIR/<engine>.png. */
void WriteWeb(const char* dir, const char* engine, const unsigned char* src, int sw, int sh)
{
    int w = sw, h = sh;
    unsigned char* scaled = 0;
    if (sw * 9 == sh * 16 && sw > kPcThumbWebW) {   // 16:9: the web size
        scaled = (unsigned char*)malloc((size_t)kPcThumbWebW * kPcThumbWebH * 4);
        if (scaled) {
            Resample(src, sw * 4, 0.0f, 0.0f, (float)sw, (float)sh, scaled, kPcThumbWebW, kPcThumbWebH);
            src = scaled, w = kPcThumbWebW, h = kPcThumbWebH;
        }
    }
    char path[kSaveFsPathMax];
    snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s.png", dir, engine);
    unsigned int size = 0;
    unsigned char* png = EncodePng(src, w, h, &size);
    int ok = png && SaveFsWriteAtomic(path, png, size) == 0;
    free(png);
    free(scaled);
    HostLog("thumbs", "%s: the website's picture %s (%dx%d)", engine, ok ? "written" : "NOT written", w, h);
}

// ---- the shot and the run -------------------------------------------------------------------------------------------

struct {
    int step;                       ///< 0 none, 1 settling, 2 capture asked
    int frames;
    char engine[16];
    char web[kSaveFsPathMax];       ///< the website's folder for this shot ("" none)
    PcThumbCamera shot;             ///< the shot's camera (the .TXT names it)
    char raw[48];                   ///< a survey's shot: only the raw picture, as <web>/<raw>.png ("" a thumbnail)
    int ok;                         ///< the last shot's outcome
    int done;                       ///< a shot ended since the run looked
    unsigned char* preview;         ///< the last shot's thumbnail (the preview)
    unsigned int previewMs;
    int previewNew;                 ///< the preview not yet in the atlas
    int held;                       ///< the console holds a camera (thumbcam set / from / move ...)
    PcThumbCamera cam;              ///< the console's camera
} s;

void StartShot(const char* engine, const PcThumbCamera* cam, const char* web, const char* raw = 0)
{
    snprintf(s.engine, sizeof s.engine, "%s", engine);
    snprintf(s.raw, sizeof s.raw, "%s", raw ? raw : "");
    snprintf(s.web, sizeof s.web, "%s", web ? web : "");
    s.shot = *cam;
    PcThumbHold(cam);
    s.step = 1;
    s.frames = 0;
    s.done = 0;
}

void ShotFrame()
{
    if (!s.step)
        return;
    s.frames++;
    if (s.step == 1 && PcThumbHeldFrames() >= kSettleFrames) {
        GfxCaptureRequest();
        s.step = 2;
        s.frames = 0;
        return;
    }
    if (s.step != 2)
        return;
    int w = 0, h = 0;
    unsigned char* pic = GfxCaptureTake(&w, &h);
    if (!pic && s.frames < kCaptureFrames)
        return;
    s.ok = 0;
    if (pic && s.raw[0]) {
        WriteWeb(s.web, s.raw, pic, w, h);
        s.ok = 1;
    } else if (pic) {
        free(s.preview);
        s.preview = 0;
        char source[160];
        CameraText(&s.shot, source, sizeof source);
        s.ok = WriteThumb(s.engine, source, pic, w, h, &s.preview);
        s.previewMs = PcUiNowMs();
        s.previewNew = 1;
        if (s.web[0])
            WriteWeb(s.web, s.engine, pic, w, h);
        free(pic);
    } else {
        HostLog("thumbs", "%s: no picture came (the renderer is null?)", s.engine);
    }
    s.step = 0;
    s.done = 1;
    if (!s.held)
        PcThumbHold(0);
}

/** The run's state (SSX3_THUMBS). */
struct {
    int on;                         ///< -1 not read, 0 off, 1 running
    int step;                       ///< 0 waiting for the menus, 1 next course, 5 its load asked, 2 loading,
                                    ///< 3 shooting, 4 leaving
    int frames;
    int count, at, ok, failed;
    char engines[kPcPackMaxTracks][16];
    PcThumbCamera cams[kPcPackMaxTracks];
    PcRaceDesc desc;                ///< the course's race
} r = {-1, 0, 0, 0, 0, 0, 0, {{0}}, {}, {}};

void Progress(const char* fmt, const char* engine, const char* why)
{
    printf(fmt, r.at + 1, r.count, engine, why);
    fflush(stdout);
}

/**
 * A survey (a developer's aid for picking cameras; SSX3_THUMBS_SURVEY="TICK,TICK..;B U P F/B U P F.." with
 * SSX3_THUMBS_WEB=DIR and SSX3_TRACK_AUTOPILOT=1): in each course's race, the game's camera at each race tick and
 * kSurveyLead ticks later make a shot per variant: the eye B m behind the first camera (away from the second's
 * target: down the course) and U m above it, looking towards the second's target pitched P degrees, a vertical
 * angle of F; each shot is DIR/<ENGINE>_<tick>_<n>.png, its numbers on stdout ("survey ENGINE TICK N <camera>").
 */
const int kSurveyLead = 300;
struct {
    int on;
    int ticks[16], numTicks, ti;
    float var[8][4];
    int numVars, vi;
    int phase;                      ///< 0 waiting for the tick, 1 for the lead, 2 shooting
    PcThumbCamera first, second;
} sv;

void SurveyRead()
{
    const char* e = getenv("SSX3_THUMBS_SURVEY");
    if (!e || !*e)
        return;
    const char* v = strchr(e, ';');
    for (const char* p = e; p && *p && p != v && sv.numTicks < 16;) {
        sv.ticks[sv.numTicks++] = atoi(p);
        p = strchr(p, ',');
        p = p && (!v || p < v) ? p + 1 : 0;
    }
    for (const char* p = v ? v + 1 : 0; p && *p && sv.numVars < 8;) {
        float* f = sv.var[sv.numVars];
        if (sscanf(p, "%f %f %f %f", &f[0], &f[1], &f[2], &f[3]) == 4)
            sv.numVars++;
        p = strchr(p, '/');
        p = p ? p + 1 : 0;
    }
    sv.on = sv.numTicks > 0 && sv.numVars > 0;
}

/** The survey's camera for variant @p v (back, up, pitch, angle). */
PcThumbCamera SurveyCamera(const float v[4])
{
    PcThumbCamera c = sv.first;
    float d[3] = {sv.second.at[0] - c.eye[0], sv.second.at[1] - c.eye[1], 0.0f};
    float n = __builtin_sqrtf(d[0] * d[0] + d[1] * d[1]);
    n = n > 0.0f ? n : 1.0f;
    d[0] /= n, d[1] /= n;
    c.eye[0] -= d[0] * v[0] * 100.0f, c.eye[1] -= d[1] * v[0] * 100.0f, c.eye[2] += v[1] * 100.0f;
    float pitch = v[2] * 3.14159265f / 180.0f, len = 5000.0f;
    c.at[0] = c.eye[0] + d[0] * len * __builtin_cosf(pitch);
    c.at[1] = c.eye[1] + d[1] * len * __builtin_cosf(pitch);
    c.at[2] = c.eye[2] + len * __builtin_sinf(pitch);
    c.fov = v[3];
    return c;
}

void SurveyShot(const char* engine)
{
    PcThumbCamera c = SurveyCamera(sv.var[sv.vi]);
    char raw[48], line[160];
    snprintf(raw, sizeof raw, "%s_%d_%d", engine, sv.ticks[sv.ti], sv.vi);
    CameraText(&c, line, sizeof line);
    printf("survey %s %d %d %s\n", engine, sv.ticks[sv.ti], sv.vi, line);
    fflush(stdout);
    StartShot(engine, &c, getenv("SSX3_THUMBS_WEB"), raw);
}

/** The survey's frame (the run's step 2 once the race runs). @return 1 when the course is done */
int SurveyFrame(const char* engine)
{
    if (sv.phase == 0) {
        if (PcRaceTick() >= sv.ticks[sv.ti] && PcThumbGameCamera(&sv.first))
            sv.phase = 1;
        return 0;
    }
    if (sv.phase == 1) {
        if (PcRaceTick() >= sv.ticks[sv.ti] + kSurveyLead && PcThumbGameCamera(&sv.second)) {
            sv.first.world = r.cams[r.at].world;
            sv.vi = 0;
            SurveyShot(engine);
            sv.phase = 2;
        }
        return 0;
    }
    if (!s.done)
        return 0;
    s.done = 0;
    if (++sv.vi < sv.numVars) {
        SurveyShot(engine);
        return 0;
    }
    sv.phase = 0;
    return ++sv.ti >= sv.numTicks;
}

/** The descriptor of a one-rider race of @p engine on world @p world (as tools/online/track_check.sh writes). */
int Descriptor(const char* engine, char world, PcRaceDesc* d)
{
    const PcPackTrack* t = 0;
    for (int p = 0; p < kPcPackCount && !t; p++)
        for (int i = 0; i < PcPacksCount(p) && !t; i++)
            if (!strcmp(PcPacksTrack(p, i)->engine, engine))
                t = PcPacksTrack(p, i);
    unsigned char hash[kPcTrackHashBytes];
    if (!t || !PcNetTrackHash(engine, hash, 0, 0))
        return 0;
    static const char* const kPack[] = {"ssx", "tricky", "custom"};
    char hex[2 * kPcTrackHashBytes + 1];
    for (int i = 0; i < kPcTrackHashBytes; i++)
        snprintf(hex + 2 * i, 3, "%02x", hash[i]);
    char text[1600];
    int n = snprintf(text, sizeof text, "ssx3race 1\nlocation 22\npath 2\nmode %d\nevent %d\ndifficulty 0\n"
                     "race_time 0\nbam 1\nhumans 1\nmission 0\nai 0\nriders 1\ngates 0 1 2 3 4 5\nplayers 0 1 2 3 4 5\n"
                     "seed 0x7a0b5eed\nintro 1\nrider_streams 1\nstats_max 1\n%strack %s %s %s %s\n",
                     world == 'F' ? 4 : world == 'S' ? 1 : 0, world == 'F' ? 12 : world == 'S' ? 1 : 0,
                     world == 'F' ? "freeride 1\nstart -1\nsession 3600\nfinish 1\n" : "", kPack[t->pack], engine,
                     world == 'F' ? "freeride" : world == 'S' ? "freestyle" : "race", hex);
    for (int k = 0; k < 6; k++)
        n += snprintf(text + n, sizeof text - n, "slot %d ctrl 0 char %d cheat 0 map 0 flags 0x0%d camera 0 aux 0 name "
                      "000000000000000000000000\n", k, (k * 3 + 1) % 10, k == 0 ? 3 : 2);
    char err[160];
    if (!PcRaceParse(text, d, err, sizeof err)) {
        HostLog("thumbs", "%s: the descriptor: %s", engine, err);
        return 0;
    }
    return 1;
}

void RunFrame()
{
    if (r.on < 0) {
        const char* e = getenv("SSX3_THUMBS");
        r.on = e && *e;
        SurveyRead();
    }
    if (!r.on)
        return;
    r.frames++;
    if (r.step == 0) {                          // the menus are up and the mounts listed: the list of courses
        if (r.frames < 120)
            return;
        PcPacksScan();
        const char* want = getenv("SSX3_THUMBS");
        int all = !strcmp(want, "all"), stale = !strcmp(want, "stale") || !strcmp(want, "1");
        for (int p = 0; p < kPcPackCount; p++)
            for (int i = 0; i < PcPacksCount(p) && r.count < kPcPackMaxTracks; i++) {
                const char* engine = PcPacksTrack(p, i)->engine;
                char list[512];
                snprintf(list, sizeof list, ",%s,", want);
                char key[24];
                snprintf(key, sizeof key, ",%s,", engine);
                int picked = all || (stale && PcThumbStale(engine)) || strstr(list, key);
                PcThumbCamera cam;
                char image[64];
                int kind = JsonThumbnail(engine, &cam, image, sizeof image);
                if (!PcThumbCameraOf(engine, &cam)) {   // (a survey: the world asked for, from the race's camera)
                    memset(&cam, 0, sizeof cam);
                    const char* w = getenv("SSX3_THUMBS_WORLD");
                    cam.world = w && *w ? *w : 'R';
                    if (!sv.on)
                        continue;
                }
                if (!picked || kind == 2)
                    continue;
                snprintf(r.engines[r.count], sizeof r.engines[0], "%s", engine);
                r.cams[r.count++] = cam;
            }
        HostLog("thumbs", "the run: %d courses to shoot (SSX3_THUMBS=%s)", r.count, want);
        if (sv.on)
            HostLog("thumbs", "the run is a survey: %d ticks x %d cameras a course", sv.numTicks, sv.numVars);
        r.step = 1;
        r.at = -1;
    }
    if (r.step == 1) {                          // the next course
        if (++r.at >= r.count) {
            printf("finished %d %d %d\n", r.ok, r.failed, r.count);
            fflush(stdout);
            HostLog("thumbs", "the run: %d made, %d failed of %d: exiting", r.ok, r.failed, r.count);
            exit(r.failed ? 1 : 0);
        }
        const char* engine = r.engines[r.at];
        PcThumbCamera* cam = &r.cams[r.at];
        cam->world = WorldFor(engine, cam->world);
        sv.ti = sv.vi = sv.phase = 0;
        if (!cam->world || !Descriptor(engine, cam->world, &r.desc)) {
            Progress("failed %d %d %s %s\n", engine, "no world or no descriptor");
            r.failed++;
            return;
        }
        r.step = 5;
        r.frames = 0;
    }
    if (r.step == 5) {                          // the load asked for (again while the last race is still leaving)
        if (!PcRaceLoad(&r.desc, 0)) {
            if (r.frames > kCourseFrames) {
                Progress("failed %d %d %s %s\n", r.engines[r.at], "the load was refused");
                r.failed++;
                r.step = 1;
            }
            return;
        }
        Progress("thumb %d %d %s%s\n", r.engines[r.at], "");
        if (!sv.on)
            PcThumbHold(&r.cams[r.at]);         // from the load on (the intro's cameras never show)
        r.step = 2;
        r.frames = 0;
        return;
    }
    if (r.step == 2) {                          // loading, then the barrier, then a few ticks
        if (PcRaceAtBarrier())
            PcRaceStart();
        if (sv.on && PcRaceTick() >= 0) {
            if (SurveyFrame(r.engines[r.at])) {
                Progress("done %d %d %s%s\n", r.engines[r.at], "");
                r.ok++;
                PcRaceAbort();
                r.step = 4, r.frames = 0;
            }
        } else if (!sv.on && PcRaceTick() >= 30) {
            StartShot(r.engines[r.at], &r.cams[r.at], getenv("SSX3_THUMBS_WEB"));
            r.step = 3;
        } else if (r.frames > kCourseFrames) {
            Progress("failed %d %d %s %s\n", r.engines[r.at], "the race did not start");
            r.failed++;
            PcRaceAbort();
            r.step = 4, r.frames = 0;
        }
        return;
    }
    if (r.step == 3 && s.done) {                // shot: leave the race
        s.done = 0;
        if (s.ok) {
            Progress("done %d %d %s%s\n", r.engines[r.at], "");
            r.ok++;
        } else {
            Progress("failed %d %d %s %s\n", r.engines[r.at], "the picture was not written");
            r.failed++;
        }
        PcThumbHold(0);
        PcRaceAbort();
        r.step = 4, r.frames = 0;
        return;
    }
    if (r.step == 4 && r.frames > 30)           // back in the menus: the next
        r.step = 1;
}

/** The console's course: location 22's, or an error printed. */
int ConsoleCourse(char* engine, int size)
{
    char world = 0;
    if (PcThumbCourse(engine, size, &world))
        return 1;
    PlatConsolePrint("thumbcam: no imported course is loaded (Track Packs: pick one, then ride)");
    return 0;
}

/** Round FCAM: the camera the console's commands start from: the free camera when it is on, else the game's. */
int CurrentCamera(PcThumbCamera* c)
{
    if (PcFreeCamView(c))
        return 1;
    return PcThumbGameCamera(c);
}

void Print(const char* engine, const PcThumbCamera* c)
{
    char line[160];
    CameraText(c, line, sizeof line);
    PlatConsolePrint("thumbcam %s: %s", engine, line);
    PlatConsolePrint("  {\"%s\", {{%.0ff, %.0ff, %.0ff}, {%.0ff, %.0ff, %.0ff}, %.1ff, %.0ff, '%c', %d}},", engine,
                     c->eye[0], c->eye[1], c->eye[2], c->at[0], c->at[1], c->at[2], c->fov, c->farClip,
                     c->world ? c->world : 'R', c->snow);
}

/**
 * Writes @p engine's camera @p h to the developer's own cameras (the save folder's thumbcams.txt, the course's old line
 * replaced) and prints the lines for the JSON and the built-in table. @return 1 when written
 */
int SaveCamera(const char* engine, const PcThumbCamera* h)
{
    char path[kSaveFsPathMax], line[200], cam[160];
    OwnCamerasPath(path, sizeof path);
    unsigned char* data = 0;
    unsigned int size = 0;
    SaveFsReadAll(path, &data, &size);
    CameraText(h, cam, sizeof cam);
    snprintf(line, sizeof line, "%s %s\n", engine, cam);
    // the file without the course's old line, then the new one
    char* out = (char*)malloc(size + strlen(line) + 1);
    unsigned int n = 0;
    size_t el = strlen(engine);
    for (unsigned int i = 0; data && out && i < size;) {
        unsigned int j = i;
        while (j < size && data[j] != '\n')
            j++;
        if (!(j - i > el && !memcmp(data + i, engine, el) && data[i + el] == ' ')) {
            memcpy(out + n, data + i, j - i);
            n += j - i;
            out[n++] = '\n';
        }
        i = j + 1;
    }
    if (out) {
        memcpy(out + n, line, strlen(line));
        n += (unsigned int)strlen(line);
    }
    int ok = out && SaveFsWriteAtomic(path, out, n) == 0;
    free(out), free(data);
    PlatConsolePrint("thumbcam: %s's camera %s %s", engine, ok ? "saved in" : "NOT saved in", path);
    Print(engine, h);
    return ok;
}

} // namespace

// ---- the API (thumbs.h) ---------------------------------------------------------------------------------------------

extern "C" unsigned char* PcThumbDecodePng(const unsigned char* d, unsigned int n, int* w, int* h)
{
    return DecodePng(d, n, w, h);
}

extern "C" int PcThumbCameraOf(const char* engine, PcThumbCamera* out)
{
    char image[64];
    if (OwnCamera(engine, out))
        return 1;
    if (JsonThumbnail(engine, out, image, sizeof image) == 1)
        return 1;
    for (unsigned i = 0; i < sizeof kCameras / sizeof kCameras[0]; i++)
        if (kCameras[i].engine && !strcmp(kCameras[i].engine, engine)) {
            *out = kCameras[i].cam;
            return 1;
        }
    return 0;
}

extern "C" int PcThumbPath(const char* engine, char* out, int size)
{
    char json[64];
    snprintf(json, sizeof json, "/DATA/WORLDS/%s.JSON", engine);
    const char* dir = PlatOverlayMountDir(PlatOverlayMountOf(json));
    if (!dir)
        return 0;
    snprintf(out, size, "%s" SAVEFS_SEP "THUMBS" SAVEFS_SEP "%s.PNG", dir, engine);
    return 1;
}

extern "C" int PcThumbStale(const char* engine)
{
    char path[kSaveFsPathMax], txt[kSaveFsPathMax], stamp[256];
    StampFor(engine, stamp, sizeof stamp);
    if (!stamp[0] || !PcThumbPath(engine, path, sizeof path))
        return 0;
    snprintf(txt, sizeof txt, "%.*s.TXT", (int)(strlen(path) - 4), path);
    unsigned char* data = 0;
    unsigned int size = 0;
    SaveFsInfo info;
    int stale = !SaveFsStat(path, &info) || SaveFsReadAll(txt, &data, &size) != 0 || size != strlen(stamp)
                || memcmp(data, stamp, size);
    free(data);
    return stale;
}

extern "C" unsigned char* PcThumbLoad(const char* engine)
{
    char path[kSaveFsPathMax];
    if (!PcThumbPath(engine, path, sizeof path))
        return 0;
    PcThumbCamera cam;
    char image[64] = "";
    unsigned char* data = 0;
    unsigned int size = 0;
    unsigned char* pic = 0;
    int w = 0, h = 0;
    if (JsonThumbnail(engine, &cam, image, sizeof image) == 2 && PcThumbStale(engine)) {
        // a custom track's own picture (THUMBNAILS.md 2.2): composed once, as a camera's picture is
        char src[kSaveFsPathMax];
        snprintf(src, sizeof src, "%.*s" "DATA" SAVEFS_SEP "WORLDS" SAVEFS_SEP "%s",
                 (int)(strlen(path) - strlen(engine) - 11), path, image);
        if (SaveFsReadAll(src, &data, &size) == 0 && data && (pic = DecodePng(data, size, &w, &h)) != 0)
        {
            char source[96];
            snprintf(source, sizeof source, "image %s", image);
            WriteThumb(engine, source, pic, w, h, 0);
        }
        else
            HostLog("thumbs", "%s: its picture %s is not an 8-bit PNG (or missing)", engine, image);
        free(data), free(pic);
        data = 0, pic = 0;
    }
    if (PcThumbStale(engine) || SaveFsReadAll(path, &data, &size) != 0 || !data)
        return 0;
    pic = DecodePng(data, size, &w, &h);
    free(data);
    if (pic && (w != kPcThumbSize || h != kPcThumbSize)) {
        free(pic);
        pic = 0;
    }
    return pic;
}

extern "C" void PcThumbCommand(int argc, char** argv)
{
    const char* sub = argc > 1 ? argv[1] : "";
    char engine[16];
    PcThumbCamera c;
    if (!*sub || !strcmp(sub, "show")) {
        if (!ConsoleCourse(engine, sizeof engine))
            return;
        if (s.held) {
            c = s.cam;
        } else {
            if (!CurrentCamera(&c))
                return PlatConsolePrint("thumbcam: no camera");
            PcThumbCourse(engine, sizeof engine, &c.world);
        }
        Print(engine, &c);
        PcThumbCamera saved;
        if (PcThumbCameraOf(engine, &saved)) {
            char line[160];
            CameraText(&saved, line, sizeof line);
            PlatConsolePrint("  its thumbnail camera: %s", line);
        }
        return;
    }
    if (!strcmp(sub, "off")) {
        s.held = 0;
        PcThumbHold(0);
        return PlatConsolePrint("thumbcam: the game's camera again");
    }
    if (!ConsoleCourse(engine, sizeof engine))
        return;
    char world = 0;
    PcThumbCourse(engine, sizeof engine, &world);
    if (!s.held) {                              // every other command starts from the game's camera (or the course's;
        if (!CurrentCamera(&s.cam))             // round FCAM: the free camera's while it is on)
            return PlatConsolePrint("thumbcam: no camera");
        s.cam.world = world;
    }
    PcThumbCamera* h = &s.cam;
    if (!strcmp(sub, "from")) {
        CurrentCamera(h);                       // round FCAM: the free camera's pose while it is on
        h->world = world;
    } else if (!strcmp(sub, "load")) {
        if (!PcThumbCameraOf(engine, h))
            return PlatConsolePrint("thumbcam: %s has no thumbnail camera yet", engine);
    } else if (!strcmp(sub, "set") && argc >= 8) {
        for (int i = 0; i < 3; i++)
            h->eye[i] = (float)atof(argv[2 + i]), h->at[i] = (float)atof(argv[5 + i]);
        if (argc >= 9)
            h->fov = (float)atof(argv[8]);
    } else if (!strcmp(sub, "move") && argc >= 5) {     // metres along the view: forward, right, up (world z)
        float f[3] = {h->at[0] - h->eye[0], h->at[1] - h->eye[1], 0.0f};
        float n = __builtin_sqrtf(f[0] * f[0] + f[1] * f[1]);
        n = n > 0.0f ? n : 1.0f;
        f[0] /= n, f[1] /= n;
        float d[3] = {(float)atof(argv[2]) * 100.0f, (float)atof(argv[3]) * 100.0f, (float)atof(argv[4]) * 100.0f};
        float mv[3] = {f[0] * d[0] + f[1] * d[1], f[1] * d[0] - f[0] * d[1], d[2]};
        for (int i = 0; i < 3; i++)
            h->eye[i] += mv[i], h->at[i] += mv[i];
    } else if (!strcmp(sub, "turn") && argc >= 4) {     // degrees: left / right about world z, then up / down
        float v[3] = {h->at[0] - h->eye[0], h->at[1] - h->eye[1], h->at[2] - h->eye[2]};
        float yaw = (float)atof(argv[2]) * 3.14159265f / 180.0f, pitch = (float)atof(argv[3]) * 3.14159265f / 180.0f;
        float len = __builtin_sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        float hor = __builtin_sqrtf(v[0] * v[0] + v[1] * v[1]);
        float a = __builtin_atan2f(v[1], v[0]) + yaw, e = __builtin_atan2f(v[2], hor) + pitch;
        e = e > 1.5f ? 1.5f : e < -1.5f ? -1.5f : e;
        h->at[0] = h->eye[0] + len * __builtin_cosf(e) * __builtin_cosf(a);
        h->at[1] = h->eye[1] + len * __builtin_cosf(e) * __builtin_sinf(a);
        h->at[2] = h->eye[2] + len * __builtin_sinf(e);
    } else if (!strcmp(sub, "fov") && argc >= 3) {
        h->fov = (float)atof(argv[2]);
    } else if (!strcmp(sub, "far") && argc >= 3) {
        h->farClip = (float)atof(argv[2]) * 100.0f;
    } else if (!strcmp(sub, "snow") && argc >= 3) {
        h->snow = (char)(atoi(argv[2]) != 0);
    } else if (!strcmp(sub, "world") && argc >= 3) {
        h->world = argv[2][0] == 'F' || argv[2][0] == 'f' ? 'F' : argv[2][0] == 'S' || argv[2][0] == 's' ? 'S' : 'R';
    } else if (!strcmp(sub, "save")) {
        SaveCamera(engine, h);
        return;
    } else if (!strcmp(sub, "shot")) {
        const char* web = argc >= 3 ? argv[2] : getenv("SSX3_THUMBS_WEB");
        s.held = 1;
        StartShot(engine, h, web);
        return PlatConsolePrint("thumbcam: %s: the shot in %d frames%s%s", engine, kSettleFrames,
                                web ? "; the website's picture in " : "", web ? web : "");
    } else {
        return PlatConsolePrint("thumbcam [show|from|load|set EX EY EZ AX AY AZ [FOV]|move F R U|turn YAW PITCH|"
                                "fov DEG|far M|snow 0|1|world R|F|S|shot [WEBDIR]|save|off]");
    }
    s.held = 1;
    PcThumbHold(h);
    Print(engine, h);
}

extern "C" int PcThumbFreeShot(const PcThumbCamera* cam)
{
    char engine[16], world = 0;
    if (!PcThumbCourse(engine, sizeof engine, &world))
        return 0;
    if (s.step)
        return -1;
    s.cam = *cam;
    s.cam.world = world;
    s.held = 0;                                 // the free camera's view again after the shot
    const char* web = getenv("SSX3_THUMBS_WEB");
    StartShot(engine, &s.cam, web);
    PlatConsolePrint("thumbcam: %s: the free camera's shot in %d frames%s%s", engine, kSettleFrames,
                     web ? "; the website's picture in " : "", web ? web : "");
    return 1;
}

extern "C" int PcThumbFreeSave(const PcThumbCamera* cam, char* engine, int size)
{
    char world = 0;
    if (!PcThumbCourse(engine, size, &world))
        return 0;
    PcThumbCamera c = *cam;
    c.world = world;
    return SaveCamera(engine, &c) ? 1 : -1;
}

extern "C" int PcThumbShooting(void)
{
    return s.step != 0;
}

extern "C" int PcThumbConsoleHeld(void)
{
    return s.held;
}

extern "C" void PcThumbRelease(void)
{
    s.held = 0;
    if (!s.step)
        PcThumbHold(0);
}

extern "C" void PcThumbsFrame(void)
{
    ShotFrame();
    RunFrame();
    static const char* spawn = getenv("SSX3_THUMBS_SPAWN");   // tests: the menus' background run, unopened
    if (spawn && *spawn == '1')
        PcPackmanThumbs();
}

extern "C" int PcThumbsPreviewReady(float uv[4])
{
    if (!s.preview || PcUiNowMs() - s.previewMs > kPreviewMs)
        return 0;
    if (!PcUiThumbPreview(s.previewNew ? s.preview : 0, uv))
        return 0;
    s.previewNew = 0;
    return 1;
}

extern "C" void PcThumbsPreviewDraw(const float uv[4])
{
    float side = 300.0f, x = PcUiWidth() - side - 64.0f, y = 64.0f;
    PcUiRect r = {x, y, side, side};
    PcUiShadow(r, 0xA0000000u, 0.0f, 18.0f);
    PcUiImage(r, uv, 0xFFFFFFFFu, 0.0f, false);
    PcUiText(x, y + side + 8.0f, 22.0f, kPcUiInk, s.ok ? "Thumbnail written" : "Thumbnail NOT written", kPcUiShadow);
}

extern "C" void PcThumbsDrawPreview(void)
{
    float uv[4];
    if (PcFreeCamOn() || !PcThumbsPreviewReady(uv))
        return;                                 // (round FCAM: the free camera's overlay draws it in its own list)
    PcUiBegin();
    PcThumbsPreviewDraw(uv);
    PcUiEnd();
}
