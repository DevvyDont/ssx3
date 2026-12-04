// Host platform layer: plat/movie, the game's movies on the PC (notes/port/MOVIES.md; PLATFORM.md plat/movie).
//
// The game plays its movies (the EA and THX logos, the intro, the Previews and reward videos, the peak events' videos)
// through cMoviePlayer, which drives EA's PS2 AV player RCMP_AV_PLAYER (On Tour's twin: PspAvPlayer). The player
// streams the .MPC file (EA chunks: "MPCh" holds one MPEG-2 picture, SCHl / SCCl / SCDl / SCEl the audio), hands the
// audio to SNDSTRM on the EE mixer and the video chunks to an RCMP::DECODER, and paces the frames by the audio clock
// (RCMP_AV_PLAYER::SyncedAudioTime). All of that stays the game's code. The host replaces two factories
// (host/replaced_functions.txt):
//   - RCMP_createSonyCodec: on the PS2 the codec over Sony's libmpeg (the IPU). Here HostMpegCodec, an RCMP::CODEC over
//     libmpeg2 0.5.1 (GPL-2+; fetched and pinned by tools/port/fetch_deps.sh, built by host_build.py): each frame is
//     converted to 32-bit texels (PSMCT32 bytes, alpha 0x80) as the IPU's colour conversion gives them;
//   - SSX_VD_create: on the PS2 a driver that cuts the frame into 96 GS texture tiles 16 pixels wide. Here
//     HostVideoDriver: one texture, re-uploaded when a new frame arrives, and one quad at the PS2 driver's place
//     (centred, scale 1, its draw layer), which the renderer draws like any 2D overlay.
// Movies off (settings.ini `movies = 0`, or SSX3_MOVIES=0), a stream that does not start with an MPEG sequence header,
// or a build without libmpeg2 give the null movie: the codec makes no frames and takes the player's audio object away
// (the state the null player had), so cMoviePlayer sees the movie finished on its first update.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>      // strcasecmp
#include <time.h>
// no <stdlib.h>: glibc's sys/types.h `ulong` clashes with include/common.h's (gfx/gfxslots.h); the allocator through
// the compiler's builtins
#define calloc __builtin_calloc
#define free __builtin_free

// The game's own declarations of the classes, seen as the game's host units see them (host_compile.py: -DSKIP_ASM
// -DHOST, warnings off), so the layouts and the asm-labelled method names are the ones the callers use.
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ealib/avplayer.h"
#include "movie/videodriver.h"
#include "render/graphicsman.h"
#include "render/2drender.h"
#pragma clang diagnostic pop

#include "hostlog.h"
#include "settings.h"

#if HOST_MPEG2
extern "C" {
#include <inttypes.h>
#include "mpeg2.h"
}
#endif

extern "C" void RCMP_AV_AUDIO__AV_AUDIO(RCMP_AV_AUDIO* self, int flags);
extern t4Matrix t4mat_Identity;

/** Movies on (settings.ini `movies`, SSX3_MOVIES; default 1). */
static int MoviesEnabled()
{
    static int sEnabled = -1;
    if (sEnabled < 0)
        sEnabled = PlatSettingInt("movies", 1) != 0;
    return sEnabled;
}

/**
 * Whether the movie @p name may play: all movies off (`movies` = 0), or one of the boot sequence's three (the EA and
 * THX logos, the intro) with `intro_movies` = 0 (SSX3_INTRO_MOVIES), finishes at once.
 */
static int MoviePlays(const char* name)
{
    static int sIntro = -1;
    if (!MoviesEnabled())
        return 0;
    if (sIntro < 0)
        sIntro = PlatSettingInt("intro_movies", 1) != 0;
    if (sIntro)
        return 1;
    static const char* const kBoot[] = {"eabig.mpc", "thx.mpc", "intro_dj.mpc"};
    const char* base = name;
    for (const char* c = name; *c; c++)
        if (*c == '\\' || *c == '/')
            base = c + 1;
    for (const char* boot : kBoot)
        if (!strcasecmp(base, boot))
            return 0;
    return 1;
}

/** The movie player a decoder belongs to (RCMP_AV_PLAYER_GetFirstFrame points the CODEC_IDATA's streamer at it). */
static RCMP_AV_PLAYER* PlayerOf(RCMP_DECODER* decoder)
{
    RCMP_STREAMER* streamer = decoder ? decoder->m_IData.m_Streamer : 0;
    return streamer ? (RCMP_AV_PLAYER*)streamer->m_Streamer : 0;
}

/** The movie's file name for the log. */
static const char* MovieName(RCMP_AV_PLAYER* player)
{
    if (!player || player->mSourceType == 2 || !player->mVideoSource)
        return "(in memory)";
    return player->mVideoSource;
}

/**
 * The null movie: the player loses its audio object before RCMP_AV_PLAYER_GetFirstFrame starts it (the codec's Init
 * runs inside that call, under the decoder's first GetFrame), so RCMP_AV_PLAYER_IsAudioFinished says 1 and
 * cMoviePlayer ends the movie on its first update without a frame.
 */
static void MutePlayer(RCMP_DECODER* decoder)
{
    RCMP_AV_PLAYER* player = PlayerOf(decoder);
    if (!player)
        return;
    if (player->mpAudio) {
        RCMP_AV_AUDIO__AV_AUDIO(player->mpAudio, 3);   // SNDSTRM_destroy, then frees the object (flags bit 0)
        player->mpAudio = 0;
    }
    player->mbTrackingAudio = 0;
}

// ---- the frames ---------------------------------------------------------------------------------------------------

/**
 * A decoded picture: an RCMP::FRAME (type FRAME_MPC, no SHAPE: only HostVideoDriver reads it) with its texels in host
 * memory. The texture is the picture's next powers of two (512 x 512 for the disc's 512 x 448), the rows and columns
 * past the picture repeating its last ones so the bilinear edge stays clean. Counted references as the Sony codec's
 * frames: GetFrame hands one out with 1, ReleaseFrame (the driver's CompleteDraw, cMoviePlayer::purge) returns it.
 */
struct HostMovieFrame : public RCMP_FRAME {
    HostMovieFrame* mNextFree;
    int mRefs;
    unsigned int mSerial;           ///< the codec's frame number when it was decoded (new pixels: a new serial)
    int mWidth, mHeight;            ///< the picture
    int mTexWidth, mTexHeight;      ///< the texture (powers of two)
    unsigned int* mTexels;          ///< mTexWidth x mTexHeight, PSMCT32 (R, G, B, A bytes; A 0x80 = 1.0)
};

static int NextPow2(int v)
{
    int p = 1;
    while (p < v)
        p <<= 1;
    return p;
}

#if HOST_MPEG2
// ---- YCbCr -> RGB -------------------------------------------------------------------------------------------------

// BT.601 at limited range (Y 16..235, Cb / Cr 16..240), the conversion the IPU's CSC applies to MPEG pictures,
// with coefficients in 1/128 units (Y 1.164, Cr->R 1.594, Cb->G -0.391, Cr->G -0.813, Cb->B 2.016). The chroma is not
// interpolated: each 4:2:0 sample colours its 2 x 2 pixels, as the IPU's macroblock conversion does.
static int sTabY[256], sTabRCr[256], sTabGCb[256], sTabGCr[256], sTabBCb[256];
static unsigned char sClamp[1024];          // (sum + 64) >> 7, offset by 384

static void InitColourTables()
{
    static int sDone;
    if (sDone)
        return;
    for (int i = 0; i < 256; i++) {
        sTabY[i] = (i - 16) * 149 + 64 + (384 << 7);   // the rounding and the clamp table's offset folded in
        sTabRCr[i] = (i - 128) * 204;
        sTabGCb[i] = (i - 128) * -50;
        sTabGCr[i] = (i - 128) * -104;
        sTabBCb[i] = (i - 128) * 258;
    }
    for (int i = 0; i < 1024; i++)
        sClamp[i] = i < 384 ? 0 : i > 384 + 255 ? 255 : (unsigned char)(i - 384);
    sDone = 1;
}

static inline unsigned int Texel(int y, int r, int g, int b)
{
    return (unsigned int)sClamp[(y + r) >> 7] | (unsigned int)sClamp[(y + g) >> 7] << 8
           | (unsigned int)sClamp[(y + b) >> 7] << 16 | 0x80000000u;
}

/** One 4:2:0 picture (@p stride / @p cstride: the planes' line lengths) into @p f's texels, with the edge padding. */
static void ConvertPicture(uint8_t* const planes[3], int stride, int cstride, HostMovieFrame* f)
{
    int w = f->mWidth & ~1, h = f->mHeight & ~1, tw = f->mTexWidth;
    for (int y = 0; y < h; y += 2) {
        const uint8_t* l0 = planes[0] + y * stride;
        const uint8_t* l1 = l0 + stride;
        const uint8_t* cb = planes[1] + (y >> 1) * cstride;
        const uint8_t* cr = planes[2] + (y >> 1) * cstride;
        unsigned int* d0 = f->mTexels + y * tw;
        unsigned int* d1 = d0 + tw;
        for (int x = 0; x < w; x += 2) {
            int u = *cb++, v = *cr++;
            int r = sTabRCr[v], g = sTabGCb[u] + sTabGCr[v], b = sTabBCb[u];
            int y0 = sTabY[l0[x]], y1 = sTabY[l0[x + 1]], y2 = sTabY[l1[x]], y3 = sTabY[l1[x + 1]];
            d0[x] = Texel(y0, r, g, b);
            d0[x + 1] = Texel(y1, r, g, b);
            d1[x] = Texel(y2, r, g, b);
            d1[x + 1] = Texel(y3, r, g, b);
        }
    }
    for (int y = 0; y < h; y++) {                       // columns past the picture: its last one
        unsigned int* d = f->mTexels + y * tw;
        for (int x = w; x < tw; x++)
            d[x] = d[w - 1];
    }
    for (int y = h; y < f->mTexHeight; y++)             // rows past it: its last one
        memcpy(f->mTexels + y * tw, f->mTexels + (h - 1) * tw, tw * 4);
}

// ---- the codec ----------------------------------------------------------------------------------------------------

/**
 * The host's RCMP::CODEC (the PS2's PS2_SONY_CODEC_INTERNAL): libmpeg2 over the decoder's chunks. Like the Sony codec,
 * GetFrame decodes pictures until the frame number reaches the goal (releasing the ones it passes) and returns 0 at the
 * end of the stream; GetFrameRate is the sequence's; the frame number counts pictures decoded since Init. The chunks
 * come from RCMP_DECODER::GetChunk (the first one is the chunk Init was offered) and go back with ReleaseChunk once
 * libmpeg2 has taken their bytes (it copies them: STATE_BUFFER means the buffer is consumed). The end of the stream
 * (GetChunk gives 0) feeds a sequence end code, which completes the last picture.
 */
class HostMpegCodec : public RCMP::CODEC {
public:
    HostMpegCodec()
        : mDecoder(0), mMpeg(0), mInfo(0), mChunk(0), mActive(0), mSentEnd(0), mFrameNumber(0),
          mFps(30000.0f / 1001.0f), mWidth(0), mHeight(0),
          mFree(0), mErrors(0), mChunks(0), mDecodeSeconds(0), mDecodeMax(0), mNumAll(0)
    {
        mName[0] = 0;
    }
    virtual ~HostMpegCodec();
    virtual RCMP::DETECTED_USABILITY_ENUM Init(RCMP_DECODER* decoder, RCMP_CHUNK* firstChunk);
    virtual RCMP_FRAME* GetFrame(unsigned int goalFrame);
    virtual unsigned int GetCurrentFrameNumber() { return mFrameNumber; }
    virtual float GetFrameRate() { return mFps; }
    virtual void ReleaseFrame(RCMP_FRAME* frame);

private:
    HostMovieFrame* decodeNext();
    HostMovieFrame* decodeOne();
    HostMovieFrame* takeFreeFrame();
    HostMovieFrame* newFrame();
    void feed();
    void releaseChunk();

    RCMP_DECODER* mDecoder;
    mpeg2dec_t* mMpeg;
    const mpeg2_info_t* mInfo;
    RCMP_CHUNK* mChunk;             ///< the chunk libmpeg2 is reading
    int mActive;                    ///< 0: the null movie (no frames)
    int mSentEnd;                   ///< the sequence end code was fed (the stream ended)
    unsigned int mFrameNumber;
    float mFps;
    int mWidth, mHeight;
    HostMovieFrame* mFree;          ///< the free frames, linked through mNextFree
    int mErrors, mChunks;
    double mDecodeSeconds, mDecodeMax;  ///< time in decodeNext (libmpeg2 and the conversion), for the close line
    char mName[64];
    enum { kMaxFrames = 8 };
    int mNumAll;
    HostMovieFrame* mAll[kMaxFrames];   ///< every frame, for the destructor
};

HostMovieFrame* HostMpegCodec::newFrame()
{
    if (mNumAll >= kMaxFrames)
        return 0;
    HostMovieFrame* f = (HostMovieFrame*)calloc(1, sizeof(HostMovieFrame));
    if (!f)
        return 0;
    f->m_FrameType = 0;                                 // [O] FRAME_MPC
    f->m_Shp = 0;
    f->mWidth = mWidth;
    f->mHeight = mHeight;
    f->mTexWidth = NextPow2(mWidth);
    f->mTexHeight = NextPow2(mHeight);
    f->mTexels = (unsigned int*)calloc((size_t)f->mTexWidth * f->mTexHeight, 4);
    if (!f->mTexels) {
        free(f);
        return 0;
    }
    mAll[mNumAll++] = f;
    return f;
}

RCMP::DETECTED_USABILITY_ENUM HostMpegCodec::Init(RCMP_DECODER* decoder, RCMP_CHUNK* firstChunk)
{
    mDecoder = decoder;
    RCMP_AV_PLAYER* player = PlayerOf(decoder);
    snprintf(mName, sizeof mName, "%s", MovieName(player));
    const unsigned char* d = firstChunk ? (const unsigned char*)firstChunk->m_DataToDecode : 0;
    unsigned int size = firstChunk && firstChunk->m_DataToDecodeSize > 8 ? firstChunk->m_DataToDecodeSize - 8 : 0;
    // the stream starts with a sequence header: 00 00 01 B3, 12-bit width and height, then the frame-rate code
    int sequence = d && size >= 12 && d[0] == 0 && d[1] == 0 && d[2] == 1 && d[3] == 0xB3;
    if (!MoviePlays(mName) || !sequence) {
        HostLog("movie", "%s: skipped (%s)", mName, !MoviesEnabled() ? "movies off"
                : !MoviePlays(mName) ? "intro movies off" : "no MPEG sequence header");
        MutePlayer(decoder);
        return RCMP::USEABLE;                           // a codec without frames: the decoder keeps it
    }
    mWidth = (d[4] << 4) | (d[5] >> 4);
    mHeight = ((d[5] & 15) << 8) | d[6];
    static const float kRates[16] = {0, 24000.0f / 1001, 24, 25, 30000.0f / 1001, 30, 50, 60000.0f / 1001, 60};
    if (kRates[d[7] & 15] > 0)
        mFps = kRates[d[7] & 15];
    InitColourTables();
    mMpeg = mpeg2_init();
    int n = (int)decoder->m_IData.m_MaxFramesOutstanding;
    n = n < 1 ? 1 : n > kMaxFrames - 1 ? kMaxFrames - 1 : n;
    for (int i = 0; i < n + 1 && mMpeg; i++) {          // the codec's frame count plus a spare
        HostMovieFrame* f = newFrame();
        if (!f)
            break;
        f->mNextFree = mFree;
        mFree = f;
    }
    if (!mMpeg || !mFree || mWidth <= 0 || mHeight <= 0) {
        HostLog("movie", "%s: skipped (decoder not created, %dx%d)", mName, mWidth, mHeight);
        MutePlayer(decoder);
        return RCMP::USEABLE;
    }
    mInfo = mpeg2_info(mMpeg);
    mActive = 1;
    HostLog("movie", "%s: %dx%d at %.3f fps (libmpeg2), audio %s", mName, mWidth, mHeight, mFps,
            player && player->mpAudio ? "on" : "off");
    return RCMP::USEABLE;
}

HostMpegCodec::~HostMpegCodec()
{
    releaseChunk();
    if (mActive)
        HostLog("movie", "%s: closed after %u frames (%d chunks, %d decode errors; decode %.2f ms mean, %.2f max)",
                mName, mFrameNumber, mChunks, mErrors, mFrameNumber ? mDecodeSeconds * 1000.0 / mFrameNumber : 0.0,
                mDecodeMax * 1000.0);
    if (mMpeg)
        mpeg2_close(mMpeg);
    for (int i = 0; i < mNumAll; i++) {
        free(mAll[i]->mTexels);
        free(mAll[i]);
    }
    mNumAll = 0;
}

void HostMpegCodec::releaseChunk()
{
    if (mChunk) {
        mDecoder->ReleaseChunk(mChunk);
        mChunk = 0;
    }
}

/** libmpeg2 wants bytes: the next chunk, or at the end of the stream the sequence end code. */
void HostMpegCodec::feed()
{
    static const uint8_t kSequenceEnd[4] = {0, 0, 1, 0xB7};
    releaseChunk();
    RCMP_CHUNK* c = mDecoder->GetChunk();
    if (c && c->m_DataToDecode && c->m_DataToDecodeSize > 8) {
        mChunk = c;
        mChunks++;
        uint8_t* p = (uint8_t*)c->m_DataToDecode;
        mpeg2_buffer(mMpeg, p, p + (c->m_DataToDecodeSize - 8));
        return;
    }
    if (c)
        mDecoder->ReleaseChunk(c);
    mpeg2_buffer(mMpeg, (uint8_t*)kSequenceEnd, (uint8_t*)kSequenceEnd + 4);
    mSentEnd = 1;
}

HostMovieFrame* HostMpegCodec::takeFreeFrame()
{
    HostMovieFrame* f = mFree;
    if (f)
        mFree = f->mNextFree;
    else
        f = newFrame();                                 // every frame still held: one more (up to kMaxFrames)
    if (f) {
        f->mNextFree = 0;
        f->mRefs = 1;
    }
    return f;
}

/** Monotonic seconds (the decode statistics). */
static double NowSeconds()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

/** The next picture in display order (the disc's streams are low-delay: decode order), or 0 at the end. */
HostMovieFrame* HostMpegCodec::decodeNext()
{
    double t0 = NowSeconds();
    HostMovieFrame* f = decodeOne();
    double dt = NowSeconds() - t0;
    if (f) {
        mDecodeSeconds += dt;
        if (dt > mDecodeMax)
            mDecodeMax = dt;
    }
    return f;
}

/** decodeNext's work: libmpeg2 until a picture is complete, then its texels. */
HostMovieFrame* HostMpegCodec::decodeOne()
{
    for (;;) {
        mpeg2_state_t state = mpeg2_parse(mMpeg);
        switch (state) {
        case STATE_BUFFER:
            if (mSentEnd) {
                releaseChunk();
                return 0;
            }
            feed();
            break;
        case STATE_SEQUENCE: {
            const mpeg2_sequence_t* s = mInfo->sequence;
            if (s->frame_period)
                mFps = 27000000.0f / (float)s->frame_period;
            if ((int)s->picture_width != mWidth || (int)s->picture_height != mHeight || s->chroma_height == s->height) {
                HostLog("movie", "%s: sequence %ux%u (chroma %ux%u) not the header's %dx%d 4:2:0: stopped", mName,
                        s->picture_width, s->picture_height, s->chroma_width, s->chroma_height, mWidth, mHeight);
                mSentEnd = 1;
                releaseChunk();
                return 0;
            }
            break;
        }
        case STATE_SLICE:
        case STATE_END:
        case STATE_INVALID_END:
            if (mInfo->display_fbuf) {
                HostMovieFrame* f = takeFreeFrame();
                if (!f)
                    return 0;
                const mpeg2_sequence_t* s = mInfo->sequence;
                ConvertPicture(mInfo->display_fbuf->buf, (int)s->width, (int)s->chroma_width, f);
                f->mSerial = ++mFrameNumber;
                return f;
            }
            if (state == STATE_INVALID_END)
                mErrors++;
            break;
        case STATE_INVALID:
            mErrors++;
            break;
        default:
            break;
        }
    }
}

RCMP_FRAME* HostMpegCodec::GetFrame(unsigned int goalFrame)
{
    if (!mActive) {
        if (mDecoder && mDecoder->m_FirstChunk)        // the chunk Init was offered goes back to the stream
            mDecoder->ReleaseChunk(mDecoder->GetChunk());
        return 0;
    }
    HostMovieFrame* item = 0;
    do {
        if (item)
            ReleaseFrame(item);
        item = decodeNext();
        if (!item)
            return 0;
    } while (mFrameNumber < goalFrame);
    return item;
}

void HostMpegCodec::ReleaseFrame(RCMP_FRAME* frame)
{
    HostMovieFrame* f = (HostMovieFrame*)frame;
    if (!f || f->mRefs <= 0 || --f->mRefs > 0)        // a frame already free stays off the list once
        return;
    f->mNextFree = mFree;
    mFree = f;
}
#endif /* HOST_MPEG2 */

/** RCMP_createSonyCodec: the codec RCMP_AV_PLAYER_getVideoChunk offers the decoder for an MPEG chunk. */
extern "C" RCMP_CODEC* RCMP_createSonyCodec()
{
#if HOST_MPEG2
    return new HostMpegCodec;
#else
    // built without libmpeg2 (tools/port/fetch_deps.sh): the null movie
    struct NullCodec : public RCMP::CODEC {
        virtual RCMP::DETECTED_USABILITY_ENUM Init(RCMP_DECODER* decoder, RCMP_CHUNK*)
        {
            mDecoder = decoder;
            HostLog("movie", "%s: skipped (built without libmpeg2)", MovieName(PlayerOf(decoder)));
            MutePlayer(decoder);
            return RCMP::USEABLE;
        }
        virtual RCMP_FRAME* GetFrame(unsigned int)
        {
            if (mDecoder && mDecoder->m_FirstChunk)
                mDecoder->ReleaseChunk(mDecoder->GetChunk());
            return 0;
        }
        virtual unsigned int GetCurrentFrameNumber() { return 0; }
        virtual float GetFrameRate() { return 30000.0f / 1001.0f; }
        virtual void ReleaseFrame(RCMP_FRAME*) {}
        RCMP_DECODER* mDecoder;
    };
    NullCodec* c = new NullCodec;
    c->mDecoder = 0;
    return c;
#endif
}

// ---- the video driver ---------------------------------------------------------------------------------------------

/**
 * The host's video driver (the PS2's SSX_VD_PS2_SINGLE_BUFFERD): the frame as one texture ("VIDTEX", the PS2 tiles'
 * name) drawn as one quad. It keeps the PS2 driver's behaviour: centred on the screen at depth -0 and scale 1
 * (SetPosition / SetScale move it), drawn on the cMoviePlayer's draw layer in an orthographic screen viewport, Draw
 * takes the frame (uploading it when its pixels are new), CompleteDraw gives it back to the decoder, ReDraw draws the
 * held texture again. A movie without frames (the null movie) draws nothing.
 */
struct HostVideoDriver : public RCMP::VIDEO_DRIVER {
    cGraphicsMan* mpGrMan;
    HostMovieFrame* mpCurrentFrame;     ///< held from Draw until CompleteDraw, as the PS2 driver holds it
    unsigned int mUploadedSerial;
    int mTexture;                       ///< -1: none
    int mWidth, mHeight, mTexWidth, mTexHeight;
    int mDrawLayer;
    float mPosX, mPosY, mPosZ, mScaleX, mScaleY;

    HostVideoDriver(RCMP_DECODER* framesDecoder, RCMP_FRAME* firstFrame, cGraphicsMan* graphicsMan, int drawLayer)
        : RCMP::VIDEO_DRIVER(framesDecoder), mpGrMan(graphicsMan), mpCurrentFrame(0), mUploadedSerial(0), mTexture(-1),
          mWidth(0), mHeight(0), mTexWidth(0), mTexHeight(0), mDrawLayer(drawLayer), mPosX(0), mPosY(0), mPosZ(-0.0f),
          mScaleX(1.0f), mScaleY(1.0f)
    {
        HostMovieFrame* f = (HostMovieFrame*)firstFrame;
        if (f && f->mTexels) {
            mWidth = f->mWidth;
            mHeight = f->mHeight;
            mTexWidth = f->mTexWidth;
            mTexHeight = f->mTexHeight;
            mTexture = mpGrMan->AddTexture1((const char*)f->mTexels, "VIDTEX", mTexWidth, mTexHeight, 0, 0, 0, 0, 0, 0,
                                            -1);
            mUploadedSerial = f->mSerial;
        }
        float sw = (float)mpGrMan->GetScreenWidth();
        float sh = (float)mpGrMan->GetScreenHeight();
        SetPosition((sw - (float)mWidth) * 0.5f, (sh - (float)mHeight) * 0.5f, -0.0f);
        SetScale(1.0f, 1.0f);
    }
    virtual ~HostVideoDriver()
    {
        if (mTexture >= 0)
            mpGrMan->RemoveTexture(mTexture);
        mTexture = -1;
        if (mpCurrentFrame) {
            m_pdecoder->ReleaseFrame(mpCurrentFrame);
            mpCurrentFrame = 0;
        }
    }
    static void* operator new(unsigned int size)
    {
        return RCMP_rcmp_sys.AllocMemFunc(str_empty_h, size, 0, 0, RCMP_rcmp_sys.m_DefaultMemDir);
    }
    static void operator delete(void* p) { RCMP_rcmp_sys.FreeMemFunc(p); }

    virtual void SetPosition(float x, float y, float z) { mPosX = x, mPosY = y, mPosZ = z; }
    virtual void SetScale(float sx, float sy) { mScaleX = sx, mScaleY = sy; }
    virtual void Draw(RCMP_FRAME* currentFrame)
    {
        HostMovieFrame* f = (HostMovieFrame*)currentFrame;
        if (f)
            mpCurrentFrame = f;
        if (f && f->mTexels && mTexture >= 0 && f->mSerial != mUploadedSerial) {
            mpGrMan->SetNewTextureData1(mTexture, (const char*)f->mTexels, mTexWidth, mTexHeight, 0, 0, 0, 0, 0);
            mUploadedSerial = f->mSerial;
        }
        drawQuad();
    }
    virtual void ReDraw() { drawQuad(); }
    virtual void CompleteDraw()
    {
        while (!mpGrMan->IsRenderIdle()) {
        }
        if (mpCurrentFrame) {
            m_pdecoder->ReleaseFrame(mpCurrentFrame);
            mpCurrentFrame = 0;
        }
    }

    /** SSX_VD_PS2_SINGLE_BUFFERD_drawTiles with one tile: the screen viewport, the draw layer, one textured strip. */
    void drawQuad()
    {
        if (mTexture < 0)
            return;
        cGraphicsMan* g = mpGrMan;
        while (!g->IsRenderReady()) {
        }
        float w = (float)g->GetScreenWidth();
        float h = (float)g->GetScreenHeight();
        g->SetViewportOrthographic(0.0f, 0.0f, w, h, 0.0f, 1.0f, 0, 0);
        g->SetView1(t4mat_Identity);
        sDrawState* rs = g->m_pCurrentDrawState;
        rs->m_bitGroups[2] = (rs->m_bitGroups[2] & ~0x3E0u) | ((unsigned int)(mDrawLayer << 5) & 0x3E0u);
        rs->m_textureState.m_texid[0] = (short)mTexture;
        float x0 = mPosX + 0.5f, x1 = x0 + (float)mWidth * mScaleX;
        float y0 = mPosY + 0.5f, y1 = y0 + (float)mHeight * mScaleY;
        float u1 = (float)mWidth / (float)mTexWidth, v1 = (float)mHeight / (float)mTexHeight;
        tBxVertex v[4];
        for (int i = 0; i < 4; i++) {
            v[i].r = v[i].g = v[i].b = v[i].a = 0x80;
            v[i].one = 1.0f;
            v[i].pad = 0.0f;
            v[i].u = (i & 1) ? u1 : 0.0f;
            v[i].v = (i & 2) ? v1 : 0.0f;
            v[i].p.x = (i & 1) ? x1 : x0;
            v[i].p.y = (i & 2) ? y1 : y0;
            v[i].p.z = mPosZ;
            v[i].p.w = 1.0f;
        }
        g->RenderTriStrip(4, v, 0);
    }
};

/** SSX_VD_create: the movie's video driver (cMoviePlayer::startPlay, with the player's first frame). */
extern "C" RCMP_VIDEO_DRIVER* SSX_VD_create(RCMP_DECODER* framesDecoder, RCMP_FRAME* firstFrame,
                                            cPS2GraphicsMan* graphicsMan, int drawLayer)
{
    return new HostVideoDriver(framesDecoder, firstFrame, (cGraphicsMan*)(void*)graphicsMan, drawLayer);
}
