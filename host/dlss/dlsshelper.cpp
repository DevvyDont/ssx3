// ssx3_dlss.exe: the PC port's DLSS helper (round D2, notes/port/AA.md). Never compiled by the PS2 build, nor into
// the game: tools/port/host_build.py builds it alone, for x86_64-w64-mingw32, when the DLSS SDK is fetched
// (tools/port/fetch_deps.sh), and links NVIDIA's NGX static library (nvsdk_ngx_s.lib) with msvcshim.c.
//
// Why a program of its own: the game's .exe is 32-bit and NGX is 64-bit only; and the game's .exe links GPL code
// (libmpeg2, the EA GPL-3 functions) that NGX, under NVIDIA's RTX SDK licence, must not be combined with. The game
// (host/gfx/dlssbridge.cpp) starts this helper when DLSS / DLAA is wanted or asked about, shares its textures with
// it (NT handles + keyed mutexes) and a small block of parameters (dlssipc.h), and draws what it returns.
//
// The helper: a D3D11 device on the game's adapter (its LUID), NGX initialised with a project id (no NVIDIA
// application id), the DLSS Super Resolution feature created at the game's sizes, quality mode and preset, and one
// evaluation per picture into the shared output. It exits when told to, when the game's process ends, or with the
// game's job object.
//
// This software contains source code provided by NVIDIA Corporation (the NGX helper functions of
// nvsdk_ngx_helpers_d3d.h, compiled in). The NGX library and nvngx_dlss.dll are NVIDIA's,
// under the NVIDIA RTX SDK licence (refs/toolchains/dlss/LICENSE.txt); they never enter git.
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nvsdk_ngx.h"
#include "nvsdk_ngx_helpers_d3d.h"
#include "dlssipc.h"

namespace {

/** The project id NGX is initialised with (a fixed random UUID for this port; NVIDIA assigned no application id). */
const char kProjectId[] = "7d1c3b9e-52a4-4f0e-9c6b-3e8a1f2d5b70";
const DWORD kWaitMs = 250;          ///< the request wait, between checks that the game still runs
const DWORD kMutexMs = 2000;        ///< a keyed mutex wait (the game holds key 0 only briefly)

/** The helper's state. */
struct sHelper {
    sDlssIpc* mIpc;
    HANDLE mRequest, mDone, mGame;
    ID3D11Device* mDevice;
    ID3D11Device1* mDevice1;
    ID3D11DeviceContext* mContext;
    NVSDK_NGX_Parameter* mParams;
    NVSDK_NGX_Handle* mFeature;
    ID3D11Texture2D* mTex[kDlssTexCount];
    IDXGIKeyedMutex* mMutex[kDlssTexCount];
    int mReactive;
    int mNgx;
};

/** Logs to the game's stderr (inherited), with the game's [tag] style. */
void Log(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fputs("[dlss] ", stderr);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    fflush(stderr);
    va_end(ap);
}

/** Puts @p why (and the NGX result @p r, when not 0) into the block's mWhy and the log. */
void Why(sHelper& h, unsigned r, const char* why)
{
    if (r)
        _snprintf(h.mIpc->mWhy, kDlssWhyMax, "%s (NGX 0x%08x)", why, r);
    else
        _snprintf(h.mIpc->mWhy, kDlssWhyMax, "%s", why);
    h.mIpc->mWhy[kDlssWhyMax - 1] = 0;
    Log("%s", h.mIpc->mWhy);
}

template <class tInterface> void Release(tInterface*& p)
{
    if (p) {
        p->Release();
        p = 0;
    }
}

/** The D3D11 device on the adapter whose LUID the game gave. @return 1, or 0 (mWhy) */
int CreateDevice(sHelper& h)
{
    IDXGIFactory1* factory = 0;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&factory))) {
        Why(h, 0, "no DXGI factory");
        return 0;
    }
    IDXGIAdapter1* adapter = 0;
    IDXGIAdapter1* found = 0;
    for (UINT i = 0; !found && factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; i++) {
        DXGI_ADAPTER_DESC1 d;
        if (SUCCEEDED(adapter->GetDesc1(&d)) && d.AdapterLuid.LowPart == h.mIpc->mLuid[0]
            && (uint32_t)d.AdapterLuid.HighPart == h.mIpc->mLuid[1])
            found = adapter;
        else
            adapter->Release();
    }
    factory->Release();
    if (!found) {
        Why(h, 0, "the game's GPU was not found");
        return 0;
    }
    static const D3D_FEATURE_LEVEL kLevels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    HRESULT hr = D3D11CreateDevice(found, D3D_DRIVER_TYPE_UNKNOWN, 0, 0, kLevels, 2, D3D11_SDK_VERSION, &h.mDevice, 0,
                                   &h.mContext);
    found->Release();
    if (SUCCEEDED(hr))
        hr = h.mDevice->QueryInterface(__uuidof(ID3D11Device1), (void**)&h.mDevice1);
    if (FAILED(hr)) {
        Why(h, 0, "no D3D11.1 device on the game's GPU");
        return 0;
    }
    return 1;
}

/** NGX and DLSS's capability: mReady, mNeedsDriver, mMinDriver, mWhy. @return 1 when DLSS is available */
int StartNgx(sHelper& h)
{
    wchar_t dir[MAX_PATH];
    DWORD n = GetTempPathW(MAX_PATH, dir);
    if (!n || n >= MAX_PATH)
        wcscpy(dir, L".");
    NVSDK_NGX_FeatureCommonInfo info;
    memset(&info, 0, sizeof info);
    const char* log = getenv("SSX3_DLSS_LOG");      // NGX's own log in %TEMP% (1 on, 2 verbose)
    info.LoggingInfo.MinimumLoggingLevel = !log || *log == '0' ? NVSDK_NGX_LOGGING_LEVEL_OFF
                                           : *log == '2'       ? NVSDK_NGX_LOGGING_LEVEL_VERBOSE
                                                               : NVSDK_NGX_LOGGING_LEVEL_ON;
    NVSDK_NGX_Result r = NVSDK_NGX_D3D11_Init_with_ProjectID(kProjectId, NVSDK_NGX_ENGINE_TYPE_CUSTOM, "1.0", dir,
                                                             h.mDevice, &info);
    if (NVSDK_NGX_FAILED(r)) {
        Why(h, r, r == NVSDK_NGX_Result_FAIL_FeatureNotSupported ? "needs an NVIDIA RTX GPU" : "NGX did not start");
        return 0;
    }
    h.mNgx = 1;
    r = NVSDK_NGX_D3D11_GetCapabilityParameters(&h.mParams);
    if (NVSDK_NGX_FAILED(r) || !h.mParams) {
        Why(h, r, "NGX has no capability parameters");
        return 0;
    }
    int available = 0, needsDriver = 0;
    unsigned int major = 0, minor = 0;
    h.mParams->Get(NVSDK_NGX_Parameter_SuperSampling_NeedsUpdatedDriver, &needsDriver);
    h.mParams->Get(NVSDK_NGX_Parameter_SuperSampling_MinDriverVersionMajor, &major);
    h.mParams->Get(NVSDK_NGX_Parameter_SuperSampling_MinDriverVersionMinor, &minor);
    r = h.mParams->Get(NVSDK_NGX_Parameter_SuperSampling_Available, &available);
    h.mIpc->mNeedsDriver = needsDriver;
    h.mIpc->mMinDriver[0] = major, h.mIpc->mMinDriver[1] = minor;
    if (needsDriver) {
        char why[96];
        _snprintf(why, sizeof why, "needs NVIDIA driver %u.%02u or newer", major, minor);
        why[sizeof why - 1] = 0;
        Why(h, 0, why);
        return 0;
    }
    if (NVSDK_NGX_FAILED(r) || !available) {
        int init = 0;
        h.mParams->Get(NVSDK_NGX_Parameter_SuperSampling_FeatureInitResult, &init);
        Why(h, (unsigned)init,
            init == NVSDK_NGX_Result_FAIL_FeatureNotFound ? "nvngx_dlss.dll is missing" : "needs an NVIDIA RTX GPU");
        return 0;
    }
    return 1;
}

/** Drops the feature and the shared textures. */
void ReleaseFeature(sHelper& h)
{
    if (h.mFeature) {
        NVSDK_NGX_D3D11_ReleaseFeature(h.mFeature);
        h.mFeature = 0;
    }
    for (int k = 0; k < kDlssTexCount; k++) {
        Release(h.mMutex[k]);
        Release(h.mTex[k]);
    }
}

/** kDlssCmdCreate: opens the shared textures (closing their handles) and creates the feature. @return 1, or 0 */
int Create(sHelper& h)
{
    ReleaseFeature(h);
    const sDlssIpc& c = *h.mIpc;
    int ok = 1;
    for (int k = 0; k < kDlssTexCount; k++) {
        HANDLE hd = (HANDLE)(uintptr_t)c.mTex[k];
        if (ok && (FAILED(h.mDevice1->OpenSharedResource1(hd, __uuidof(ID3D11Texture2D), (void**)&h.mTex[k]))
                   || FAILED(h.mTex[k]->QueryInterface(__uuidof(IDXGIKeyedMutex), (void**)&h.mMutex[k])))) {
            Why(h, 0, "a shared texture did not open");
            ok = 0;
        }
        CloseHandle(hd);
    }
    if (!ok) {
        ReleaseFeature(h);
        return 0;
    }
    static const char* const kPresetKeys[] = {
        NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_DLAA, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Quality,
        NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Balanced, NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_Performance,
        NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_UltraPerformance,
        NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_UltraQuality};
    for (unsigned k = 0; k < sizeof kPresetKeys / sizeof kPresetKeys[0]; k++)
        h.mParams->Set(kPresetKeys[k], (unsigned int)c.mPreset);
    NVSDK_NGX_DLSS_Create_Params p;
    memset(&p, 0, sizeof p);
    p.Feature.InWidth = (unsigned)c.mRenderW, p.Feature.InHeight = (unsigned)c.mRenderH;
    p.Feature.InTargetWidth = (unsigned)c.mOutW, p.Feature.InTargetHeight = (unsigned)c.mOutH;
    p.Feature.InPerfQualityValue = (NVSDK_NGX_PerfQuality_Value)c.mQuality;
    // LDR colour (display-referred), vectors at the render size and without the jitter, depth 1 near / 0 far
    p.InFeatureCreateFlags = NVSDK_NGX_DLSS_Feature_Flags_MVLowRes | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted;
    NVSDK_NGX_Result r = NGX_D3D11_CREATE_DLSS_EXT(h.mContext, &h.mFeature, h.mParams, &p);
    if (NVSDK_NGX_FAILED(r)) {
        Why(h, r, "the DLSS feature was not created");
        ReleaseFeature(h);
        return 0;
    }
    h.mReactive = c.mReactive;
    Log("feature %dx%d -> %dx%d, quality %d, preset %d", c.mRenderW, c.mRenderH, c.mOutW, c.mOutH, c.mQuality,
        c.mPreset);
    return 1;
}

/** kDlssCmdEvaluate: takes the textures (key 1), evaluates, hands them back (key 0). @return 0 when they were not
 *  taken (the game has gone or broke the protocol): the helper stops */
int Evaluate(sHelper& h)
{
    sDlssIpc& c = *h.mIpc;
    int held = 0;
    for (; held < kDlssTexCount && h.mMutex[held]; held++)
        if (h.mMutex[held]->AcquireSync(1, kMutexMs) != S_OK)
            break;
    int ok = held == kDlssTexCount && h.mFeature;
    if (ok) {
        NVSDK_NGX_D3D11_DLSS_Eval_Params e;
        memset(&e, 0, sizeof e);
        e.Feature.pInColor = h.mTex[kDlssTexColour];
        e.Feature.pInOutput = h.mTex[kDlssTexOutput];
        e.pInDepth = h.mTex[kDlssTexDepth];
        e.pInMotionVectors = h.mTex[kDlssTexMotion];
        e.pInBiasCurrentColorMask = h.mReactive ? h.mTex[kDlssTexReactive] : 0;
        e.InJitterOffsetX = c.mJitterX, e.InJitterOffsetY = c.mJitterY;
        e.InRenderSubrectDimensions.Width = (unsigned)c.mRenderW;
        e.InRenderSubrectDimensions.Height = (unsigned)c.mRenderH;
        e.InReset = c.mReset;
        e.InMVScaleX = c.mMvScaleX, e.InMVScaleY = c.mMvScaleY;
        e.InPreExposure = 1.0f, e.InExposureScale = 1.0f;
        NVSDK_NGX_Result r = NGX_D3D11_EVALUATE_DLSS_EXT(h.mContext, h.mFeature, h.mParams, &e);
        ok = NVSDK_NGX_SUCCEED(r);
        if (!ok)
            Why(h, r, "DLSS's evaluation failed");
    }
    c.mResult = ok;
    c.mDoneSeq = c.mSeq;
    for (int k = 0; k < held; k++)
        h.mMutex[k]->ReleaseSync(0);
    if (held != kDlssTexCount)
        Log("the shared textures were not handed over");
    return held == kDlssTexCount;
}

HANDLE ArgHandle(const char* s)
{
    return (HANDLE)(uintptr_t)strtoul(s ? s : "0", 0, 16);
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 5)
        return 2;
    sHelper h;
    memset(&h, 0, sizeof h);
    HANDLE map = ArgHandle(argv[1]);
    h.mRequest = ArgHandle(argv[2]);
    h.mDone = ArgHandle(argv[3]);
    h.mGame = ArgHandle(argv[4]);
    h.mIpc = (sDlssIpc*)MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(sDlssIpc));
    if (!h.mIpc || h.mIpc->mMagic != kDlssIpcMagic || h.mIpc->mVersion != kDlssIpcVersion)
        return 3;
    h.mIpc->mReady = CreateDevice(h) && StartNgx(h);
    SetEvent(h.mDone);
    if (!h.mIpc->mReady) {
        if (h.mNgx)
            NVSDK_NGX_D3D11_Shutdown1(h.mDevice);
        return 1;
    }
    HANDLE waits[2] = {h.mRequest, h.mGame};
    const char* test = getenv("SSX3_DLSS_TEST_EXIT");  // a developer test of the game's fallback: a crash at the
    int exitAt = test ? atoi(test) : 0, evaluations = 0; // Nth evaluation (no cleanup, the textures not taken)
    for (;;) {
        DWORD w = WaitForMultipleObjects(2, waits, FALSE, kWaitMs);
        if (w == WAIT_OBJECT_0 + 1 || w == WAIT_FAILED)
            break;                                  // the game has ended
        if (w != WAIT_OBJECT_0)
            continue;
        uint32_t cmd = h.mIpc->mCmd;
        if (cmd == kDlssCmdEvaluate) {
            if (exitAt && ++evaluations == exitAt)
                TerminateProcess(GetCurrentProcess(), 9);
            if (!Evaluate(h))
                break;
            continue;
        }
        if (cmd == kDlssCmdQuit)
            break;
        int ok = 1;
        if (cmd == kDlssCmdCreate)
            ok = Create(h);
        else if (cmd == kDlssCmdRelease)
            ReleaseFeature(h);
        h.mIpc->mResult = ok;
        h.mIpc->mDoneSeq = h.mIpc->mSeq;
        SetEvent(h.mDone);
    }
    ReleaseFeature(h);
    if (h.mParams)
        NVSDK_NGX_D3D11_DestroyParameters(h.mParams);
    NVSDK_NGX_D3D11_Shutdown1(h.mDevice);
    Release(h.mContext);
    Release(h.mDevice1);
    Release(h.mDevice);
    return 0;
}
