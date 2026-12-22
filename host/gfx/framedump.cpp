// Host platform layer: plat/gfx, image file output (see framedump.h).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "framedump.h"
#include "../plat/hostlog.h"

static unsigned int sCrcTable[256];

static unsigned int Crc32(unsigned int crc, const unsigned char* p, size_t n)
{
    if (!sCrcTable[1]) {
        for (unsigned int i = 0; i < 256; i++) {
            unsigned int c = i;
            for (int k = 0; k < 8; k++)
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            sCrcTable[i] = c;
        }
    }
    crc = ~crc;
    while (n--)
        crc = sCrcTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

static void Put32(unsigned char* p, unsigned int v)
{
    p[0] = (unsigned char)(v >> 24), p[1] = (unsigned char)(v >> 16), p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

/** One chunk: length, type, data, CRC over type and data. */
static int WriteChunk(FILE* f, const char* type, const unsigned char* data, size_t n)
{
    unsigned char head[8], tail[4];
    Put32(head, (unsigned int)n);
    for (int i = 0; i < 4; i++)
        head[4 + i] = (unsigned char)type[i];
    unsigned int crc = Crc32(0, head + 4, 4);
    crc = Crc32(crc, data, n);
    Put32(tail, crc);
    return fwrite(head, 1, 8, f) == 8 && (n == 0 || fwrite(data, 1, n, f) == n) && fwrite(tail, 1, 4, f) == 4;
}

int GfxWritePng(const char* path, int width, int height, const unsigned char* rgba, int stride, int opaque)
{
    size_t rowBytes = (size_t)width * 4 + 1;            // filter byte + RGBA
    size_t raw = rowBytes * height;
    size_t blocks = (raw + 65534) / 65535;
    size_t zlen = 2 + raw + blocks * 5 + 4;
    unsigned char* z = (unsigned char*)malloc(zlen);
    unsigned char* row = (unsigned char*)malloc(rowBytes);
    if (!z || !row) {
        free(z);
        free(row);
        return 0;
    }
    // zlib stream: header (deflate, 32 KB window, no dictionary, level 0), stored blocks, Adler-32 of the raw data
    size_t o = 0;
    z[o++] = 0x78, z[o++] = 0x01;
    unsigned int a1 = 1, a2 = 0;
    size_t left = 0, rowPos = rowBytes;
    int y = -1;
    for (size_t done = 0; done < raw;) {
        size_t n = raw - done < 65535 ? raw - done : 65535;
        z[o++] = (unsigned char)(done + n == raw);     // BFINAL on the last block, BTYPE 00
        z[o++] = (unsigned char)n, z[o++] = (unsigned char)(n >> 8);
        z[o++] = (unsigned char)~n, z[o++] = (unsigned char)(~n >> 8);
        for (left = n; left; left--) {
            if (rowPos == rowBytes) {               // next scanline
                y++;
                row[0] = 0;
                const unsigned char* src = rgba + (size_t)y * stride;
                for (int x = 0; x < width; x++) {
                    row[1 + 4 * x] = src[4 * x], row[2 + 4 * x] = src[4 * x + 1], row[3 + 4 * x] = src[4 * x + 2];
                    row[4 + 4 * x] = opaque ? 255 : src[4 * x + 3];
                }
                rowPos = 0;
            }
            unsigned char b = row[rowPos++];
            z[o++] = b;
            a1 = (a1 + b) % 65521;
            a2 = (a2 + a1) % 65521;
        }
        done += n;
    }
    Put32(z + o, (a2 << 16) | a1);
    o += 4;

    int ok = 0;
    FILE* f = fopen(path, "wb");
    if (f) {
        static const unsigned char kSig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
        unsigned char ihdr[13];
        Put32(ihdr, (unsigned int)width);
        Put32(ihdr + 4, (unsigned int)height);
        ihdr[8] = 8, ihdr[9] = 6, ihdr[10] = 0, ihdr[11] = 0, ihdr[12] = 0;   // 8-bit RGBA, no interlace
        ok = fwrite(kSig, 1, 8, f) == 8 && WriteChunk(f, "IHDR", ihdr, 13) && WriteChunk(f, "IDAT", z, o)
             && WriteChunk(f, "IEND", 0, 0);
        ok = (fclose(f) == 0) && ok;
    }
    free(z);
    free(row);
    return ok;
}

// ---- round TH: a frame's picture for the game (framedump.h) ------------------------------------------------------

static volatile int sCaptureLock;
static int sCaptureState;               // 0 none, 1 asked, 2 put (sCapture holds it)
static unsigned char* sCapture;
static int sCaptureW, sCaptureH;

static void CaptureLock(void)
{
    while (__atomic_exchange_n(&sCaptureLock, 1, __ATOMIC_ACQUIRE))
        ;
}

static void CaptureUnlock(void)
{
    __atomic_store_n(&sCaptureLock, 0, __ATOMIC_RELEASE);
}

void GfxCaptureRequest(void)
{
    CaptureLock();
    free(sCapture);
    sCapture = 0;
    sCaptureState = 1;
    CaptureUnlock();
}

int GfxCaptureWanted(void)
{
    return __atomic_load_n(&sCaptureState, __ATOMIC_ACQUIRE) == 1;
}

void GfxCapturePut(const unsigned char* rgba, int width, int height, int stride)
{
    unsigned char* copy = width > 0 && height > 0 ? (unsigned char*)malloc((size_t)width * height * 4) : 0;
    if (!copy)
        return;
    for (int y = 0; y < height; y++) {
        memcpy(copy + (size_t)y * width * 4, rgba + (size_t)y * stride, (size_t)width * 4);
        for (int x = 0; x < width; x++)
            copy[((size_t)y * width + x) * 4 + 3] = 255;
    }
    CaptureLock();
    if (sCaptureState == 1) {
        sCapture = copy, copy = 0;
        sCaptureW = width, sCaptureH = height;
        sCaptureState = 2;
    }
    CaptureUnlock();
    free(copy);
}

unsigned char* GfxCaptureTake(int* width, int* height)
{
    unsigned char* out = 0;
    CaptureLock();
    if (sCaptureState == 2) {
        out = sCapture, sCapture = 0;
        *width = sCaptureW, *height = sCaptureH;
        sCaptureState = 0;
    }
    CaptureUnlock();
    return out;
}

// ---- round K15: a named shot (framedump.h) -----------------------------------------------------------------------

static char sShotName[64];
static volatile int sShotAsked;
static int sShotFrame = -1;

void GfxShotAsk(const char* name)
{
    snprintf(sShotName, sizeof sShotName, "%s", name);
    __atomic_store_n(&sShotAsked, 1, __ATOMIC_RELEASE);
}

int GfxShotWanted(int frame)
{
    if (frame == sShotFrame)
        return 1;
    if (!__atomic_exchange_n(&sShotAsked, 0, __ATOMIC_ACQ_REL))
        return 0;
    sShotFrame = frame;
    HostLog("gfx", "shot %s: frame %d", sShotName, frame);
    return 1;
}
