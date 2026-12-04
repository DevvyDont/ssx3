// Host platform layer: what the game (ssx3_host.exe, 32-bit) and its DLSS helper (ssx3_dlss.exe, 64-bit) share
// (round D2, notes/port/AA.md). Never compiled by the PS2 build. Plain C with fixed-width fields only, so the block
// has the same layout in both programs. No NVIDIA code here: the game side includes it too.
//
// The game makes, unnamed and inheritable, a file mapping of one sDlssIpc and two auto-reset events (request: game
// to helper, done: helper to game), and starts the helper (a job object that kills it with the game) with their
// handle values and its own process handle on the command line:
//     ssx3_dlss.exe <mapping> <request> <done> <game process>        (hexadecimal handle values)
// The helper's first `done` answers the start: mReady 1 (NGX up, DLSS available) or 0 (mWhy says why). Then each
// command (mCmd, numbered mSeq) is answered by `done` with mDoneSeq = mSeq and mResult; kDlssCmdEvaluate also passes
// the five shared textures (keyed mutexes: the game holds key 0, the helper key 1) and is answered through them.
#ifndef HOST_DLSS_DLSSIPC_H
#define HOST_DLSS_DLSSIPC_H

#include <stdint.h>

enum {
    kDlssIpcMagic = 0x53534C44,     ///< "DLSS"
    kDlssIpcVersion = 1,
    kDlssWhyMax = 160               ///< mWhy's size (ASCII, 0-terminated)
};

/** The commands (sDlssIpc::mCmd). */
enum {
    kDlssCmdNone = 0,
    kDlssCmdCreate = 1,             ///< open the textures (mTex) and create the feature (sizes, quality, preset)
    kDlssCmdEvaluate = 2,           ///< one picture: keyed mutex key 1 -> evaluate -> key 0 (no `done` event)
    kDlssCmdRelease = 3,            ///< drop the feature and the textures
    kDlssCmdQuit = 4                ///< exit (the game also kills the job when it ends)
};

/** The shared textures, in sDlssIpc::mTex order. */
enum {
    kDlssTexColour = 0,             ///< RGBA16_UNORM, render size: the 3D, jittered
    kDlssTexDepth = 1,              ///< R32_FLOAT, render size: 1 near, 0 far
    kDlssTexMotion = 2,             ///< R16G16_FLOAT, render size: UV now - UV before (mMvScale makes DLSS's pixels)
    kDlssTexReactive = 3,           ///< R8_UNORM, render size: DLSS's bias-current-colour mask
    kDlssTexOutput = 4,             ///< RGBA16_UNORM, output size: DLSS's result (UAV)
    kDlssTexCount = 5
};

/** The shared block. */
typedef struct sDlssIpc {
    uint32_t mMagic, mVersion;
    // the start (the helper writes these before its first `done`)
    int32_t mReady;                 ///< 1: NGX is up and DLSS Super Resolution is available; 0: not (mWhy)
    int32_t mNeedsDriver;           ///< 1: the driver is older than mMinDriver
    uint32_t mMinDriver[2];         ///< major, minor
    uint32_t mLuid[2];              ///< the game's adapter (low, high): the helper's device is made on the same GPU
    char mWhy[kDlssWhyMax];         ///< why DLSS is unavailable, or why the last command failed
    // a command (the game)
    uint32_t mCmd, mSeq;
    uint32_t mTex[kDlssTexCount];   ///< kDlssCmdCreate: the textures' NT handles, valid in the helper's process
    int32_t mRenderW, mRenderH, mOutW, mOutH;
    int32_t mQuality;               ///< NVSDK_NGX_PerfQuality_Value (DLAA: 5)
    int32_t mPreset;                ///< NVSDK_NGX_DLSS_Hint_Render_Preset: 0 the SDK's default, else J (10) .. M (13)
    int32_t mReactive;              ///< kDlssCmdCreate: pass kDlssTexReactive as the bias-current-colour mask
    float mJitterX, mJitterY;       ///< kDlssCmdEvaluate: render pixels, DLSS's sense
    float mMvScaleX, mMvScaleY;     ///< kDlssCmdEvaluate: kDlssTexMotion x these = DLSS's vectors (pixels, to before)
    int32_t mReset;                 ///< kDlssCmdEvaluate: 1 = a camera cut (the history starts again)
    // the answer (the helper)
    uint32_t mDoneSeq;              ///< the mSeq answered
    int32_t mResult;                ///< 1 done, 0 failed (mWhy)
} sDlssIpc;

#endif /* HOST_DLSS_DLSSIPC_H */
