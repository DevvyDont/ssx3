// Host platform layer: plat/gfx, the game's side of DLSS / DLAA (round D2; dlssbridge.h, notes/port/AA.md). Never
// compiled by the PS2 build. Our own code (no NVIDIA source): the helper it starts is host/dlss/.
#include "dlssbridge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../plat/hostlog.h"

#ifndef _WIN32

int GfxDlssStatus(char* why, int size)
{
    if (why && size > 0)
        snprintf(why, (size_t)size, "%s", "DLSS needs Windows");
    return 0;
}

#else /* _WIN32 */

#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_2.h>

#include "../dlss/dlssipc.h"

namespace {

cDlssBridge* gBridge;                   ///< the D3D11 back end's (GfxDlssStatus asks it)
const DWORD kStartMs = 15000;           ///< the helper's start (NGX's first start can take seconds)
const DWORD kCreateMs = 15000;          ///< a feature's creation
const DWORD kFirstMs = 3000;            ///< the first evaluation of a feature
const DWORD kEvalMs = 1000;             ///< any other evaluation
const DWORD kSliceMs = 50;              ///< the evaluation's wait, between checks that the helper still runs

const DXGI_FORMAT kFormats[5] = {DXGI_FORMAT_R16G16B16A16_UNORM, DXGI_FORMAT_R32_FLOAT, DXGI_FORMAT_R16G16_FLOAT,
                                 DXGI_FORMAT_R8_UNORM, DXGI_FORMAT_R16G16B16A16_UNORM};

template <class tInterface> void Release(tInterface*& p)
{
    if (p) {
        p->Release();
        p = 0;
    }
}

LARGE_INTEGER Now()
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t;
}

int MicrosSince(LARGE_INTEGER t0)
{
    LARGE_INTEGER f, t = Now();
    QueryPerformanceFrequency(&f);
    return (int)((t.QuadPart - t0.QuadPart) * 1000000 / f.QuadPart);
}

} // namespace

int GfxDlssStatus(char* why, int size)
{
    if (!gBridge) {
        if (why && size > 0)
            snprintf(why, (size_t)size, "%s", "DLSS needs the D3D11 renderer");
        return 0;
    }
    gBridge->Want();
    return gBridge->Status(why, size);
}

cDlssBridge::cDlssBridge(ID3D11Device* device, ID3D11DeviceContext* context)
{
    mDevice = device;
    mContext = context;
    mState = kOff;
    mWhy[0] = 0;
    mJob = mProcess = mMap = mRequest = mDone = 0;
    mIpc = 0;
    mSeq = 0;
    for (int k = 0; k < kTexCount; k++)
        mTex[k] = 0, mMutex[k] = 0;
    mOutSrv = 0;
    mDepthView = 0;
    mHeld = 0;
    memset(mSize, 0, sizeof mSize);
    mQuality = mPreset = -1;
    mFirst = 0;
    mTick = 0;
    mWaitUs = 0;
    mWaitSum = 0;
    mWaitMax = mWaitCount = 0;
    gBridge = this;
}

cDlssBridge::~cDlssBridge()
{
    if (mIpc && mState != kUnavailable && mState != kOff) {
        mIpc->mCmd = kDlssCmdQuit;
        SetEvent((HANDLE)mRequest);
    }
    releaseTextures();
    if (mProcess && WaitForSingleObject((HANDLE)mProcess, 500) != WAIT_OBJECT_0 && mJob)
        TerminateJobObject((HANDLE)mJob, 1);
    void* handles[5] = {mProcess, mRequest, mDone, mMap, mJob};    // the job last: closing it kills the helper
    if (mIpc)
        UnmapViewOfFile(mIpc);
    for (int k = 0; k < 5; k++)
        if (handles[k])
            CloseHandle((HANDLE)handles[k]);
    if (gBridge == this)
        gBridge = 0;
}

int cDlssBridge::Status(char* why, int size) const
{
    if (why && size > 0)
        snprintf(why, (size_t)size, "%s", mState == kUnavailable ? mWhy : "");
    return mState == kUnavailable ? 0 : (mState == kOff || mState == kStarting ? -1 : 1);
}

void cDlssBridge::Want()
{
    if (mState == kOff)
        start();
}

/** DLSS unavailable from now on: @p why logged and shown by the menu; the helper ended. */
void cDlssBridge::fail(const char* why)
{
    snprintf(mWhy, sizeof mWhy, "%s", why);
    HostLog("gfx", "DLSS unavailable: %s%s", why, mState >= kIdle ? " (TAA from now on)" : "");
    mState = kUnavailable;
    releaseTextures();
    if (mJob)
        TerminateJobObject((HANDLE)mJob, 1);
}

/** Starts ssx3_dlss.exe beside the game's .exe: inheritable mapping / events / process handle, a job object. */
void cDlssBridge::start()
{
    mState = kStarting;
    wchar_t exe[MAX_PATH + 32];
    DWORD n = GetModuleFileNameW(0, exe, MAX_PATH);
    wchar_t* slash = wcsrchr(exe, L'\\');
    if (!n || n >= MAX_PATH || !slash)
        return fail("the game's folder is unknown");
    wcscpy(slash + 1, L"ssx3_dlss.exe");
    if (GetFileAttributesW(exe) == INVALID_FILE_ATTRIBUTES)
        return fail("ssx3_dlss.exe is missing");
    LUID luid;
    IDXGIDevice* dxgi = 0;
    IDXGIAdapter* adapter = 0;
    DXGI_ADAPTER_DESC desc;
    int ok = SUCCEEDED(mDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgi))
             && SUCCEEDED(dxgi->GetAdapter(&adapter)) && SUCCEEDED(adapter->GetDesc(&desc));
    Release(adapter);
    Release(dxgi);
    if (!ok)
        return fail("the GPU is unknown");
    if (desc.VendorId != 0x10DE)
        return fail("needs an NVIDIA RTX GPU");
    luid = desc.AdapterLuid;
    SECURITY_ATTRIBUTES sa = {sizeof sa, 0, TRUE};
    mMap = CreateFileMappingW(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE, 0, sizeof(sDlssIpc), 0);
    mRequest = CreateEventW(&sa, FALSE, FALSE, 0);
    mDone = CreateEventW(&sa, FALSE, FALSE, 0);
    HANDLE self = 0;
    DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &self, SYNCHRONIZE, TRUE, 0);
    HANDLE err = 0;                                 // the helper's log lines go to the game's stderr
    if (GetStdHandle(STD_ERROR_HANDLE) && GetStdHandle(STD_ERROR_HANDLE) != INVALID_HANDLE_VALUE)
        DuplicateHandle(GetCurrentProcess(), GetStdHandle(STD_ERROR_HANDLE), GetCurrentProcess(), &err, 0, TRUE,
                        DUPLICATE_SAME_ACCESS);
    mIpc = mMap ? (sDlssIpc*)MapViewOfFile((HANDLE)mMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(sDlssIpc)) : 0;
    mJob = CreateJobObjectW(0, 0);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION li;
    memset(&li, 0, sizeof li);
    li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!mIpc || !mRequest || !mDone || !self || !mJob
        || !SetInformationJobObject((HANDLE)mJob, JobObjectExtendedLimitInformation, &li, sizeof li)) {
        if (self)
            CloseHandle(self);
        if (err)
            CloseHandle(err);
        return fail("the helper's handles were not made");
    }
    memset(mIpc, 0, sizeof *mIpc);
    mIpc->mMagic = kDlssIpcMagic, mIpc->mVersion = kDlssIpcVersion;
    mIpc->mLuid[0] = luid.LowPart, mIpc->mLuid[1] = (uint32_t)luid.HighPart;
    // only these handles are inherited (PROC_THREAD_ATTRIBUTE_HANDLE_LIST)
    HANDLE inherit[5] = {(HANDLE)mMap, (HANDLE)mRequest, (HANDLE)mDone, self, err};
    int ninherit = err ? 5 : 4;
    SIZE_T attrSize = 0;
    InitializeProcThreadAttributeList(0, 1, 0, &attrSize);
    char attrBuf[256];
    LPPROC_THREAD_ATTRIBUTE_LIST attrs = attrSize <= sizeof attrBuf ? (LPPROC_THREAD_ATTRIBUTE_LIST)attrBuf : 0;
    ok = attrs && InitializeProcThreadAttributeList(attrs, 1, 0, &attrSize)
         && UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit,
                                      ninherit * sizeof(HANDLE), 0, 0);
    wchar_t cmd[MAX_PATH + 128];
    _snwprintf(cmd, sizeof cmd / sizeof cmd[0], L"\"%ls\" %lx %lx %lx %lx", exe, (unsigned long)(uintptr_t)mMap,
               (unsigned long)(uintptr_t)mRequest, (unsigned long)(uintptr_t)mDone, (unsigned long)(uintptr_t)self);
    STARTUPINFOEXW si;
    memset(&si, 0, sizeof si);
    si.StartupInfo.cb = sizeof si;
    si.lpAttributeList = attrs;
    if (err) {
        si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        si.StartupInfo.hStdError = err;
    }
    PROCESS_INFORMATION pi;
    memset(&pi, 0, sizeof pi);
    ok = ok && CreateProcessW(exe, cmd, 0, 0, TRUE, CREATE_SUSPENDED | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
                              0, 0, &si.StartupInfo, &pi);
    if (attrs)
        DeleteProcThreadAttributeList(attrs);
    CloseHandle(self);
    if (err)
        CloseHandle(err);
    if (!ok)
        return fail("ssx3_dlss.exe did not start");
    if (!AssignProcessToJobObject((HANDLE)mJob, pi.hProcess)) {
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return fail("ssx3_dlss.exe could not join the game's job");
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    mProcess = pi.hProcess;
    mSeq = 0;
    mTick = GetTickCount();
    HostLog("gfx", "DLSS: helper started");
}

void cDlssBridge::Poll()
{
    if (mState != kStarting && mState != kCreating)
        return;
    if (mState == kStarting && !mProcess)
        return;
    DWORD w = WaitForSingleObject((HANDLE)mDone, 0);
    if (w != WAIT_OBJECT_0) {
        DWORD limit = mState == kStarting ? kStartMs : kCreateMs;
        if (WaitForSingleObject((HANDLE)mProcess, 0) == WAIT_OBJECT_0)
            fail("ssx3_dlss.exe stopped");
        else if (GetTickCount() - mTick > limit)
            fail("ssx3_dlss.exe did not answer");
        return;
    }
    char why[kDlssWhyMax];
    memcpy(why, mIpc->mWhy, sizeof why);
    why[sizeof why - 1] = 0;
    if (mState == kStarting) {
        if (!mIpc->mReady)
            return fail(why[0] ? why : "DLSS is not available");
        mState = kIdle;
        HostLog("gfx", "DLSS: available");
    } else if (mIpc->mDoneSeq != mSeq || !mIpc->mResult) {
        fail(why[0] ? why : "the DLSS feature was not made");
    } else {
        mState = kReady;
        mFirst = 1;
    }
}

/** Sends command @p cmd (the block's fields set by the caller). @return 1 */
int cDlssBridge::send(unsigned cmd)
{
    mIpc->mCmd = cmd;
    mIpc->mSeq = ++mSeq;
    SetEvent((HANDLE)mRequest);
    return 1;
}

void cDlssBridge::releaseTextures()
{
    for (int k = 0; k < kTexCount; k++) {
        if (mMutex[k] && mHeld)
            mMutex[k]->ReleaseSync(0);
        Release(mMutex[k]);
        Release(mTex[k]);
    }
    mHeld = 0;
    Release(mOutSrv);
    Release(mDepthView);
    memset(mSize, 0, sizeof mSize);
}

/** The five shared textures (keyed mutex, NT handle) at the given sizes, their handles duplicated into the helper
 *  (mIpc->mTex), key 0 taken. @return 1, or 0 */
int cDlssBridge::makeTextures(int renderW, int renderH, int outW, int outH)
{
    releaseTextures();
    ID3D11Device1* device1 = 0;
    if (FAILED(mDevice->QueryInterface(__uuidof(ID3D11Device1), (void**)&device1)))
        return 0;
    device1->Release();                             // only its existence matters (D3D11.1: NT handles)
    HRESULT hr = S_OK;
    for (int k = 0; k < kTexCount && SUCCEEDED(hr); k++) {
        D3D11_TEXTURE2D_DESC td;
        memset(&td, 0, sizeof td);
        td.Width = (UINT)(k == kDlssTexOutput ? outW : renderW);
        td.Height = (UINT)(k == kDlssTexOutput ? outH : renderH);
        td.MipLevels = td.ArraySize = 1;
        td.Format = kFormats[k];
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE | (k == kDlssTexOutput ? D3D11_BIND_UNORDERED_ACCESS : 0)
                       | (k == kDlssTexDepth ? D3D11_BIND_RENDER_TARGET : 0);
        td.MiscFlags = D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX | D3D11_RESOURCE_MISC_SHARED_NTHANDLE;
        hr = mDevice->CreateTexture2D(&td, 0, &mTex[k]);
        if (SUCCEEDED(hr))
            hr = mTex[k]->QueryInterface(__uuidof(IDXGIKeyedMutex), (void**)&mMutex[k]);
        IDXGIResource1* res = 0;
        HANDLE shared = 0, theirs = 0;
        if (SUCCEEDED(hr))
            hr = mTex[k]->QueryInterface(__uuidof(IDXGIResource1), (void**)&res);
        if (SUCCEEDED(hr))
            hr = res->CreateSharedHandle(0, DXGI_SHARED_RESOURCE_READ | DXGI_SHARED_RESOURCE_WRITE, 0, &shared);
        Release(res);
        if (SUCCEEDED(hr) && !DuplicateHandle(GetCurrentProcess(), shared, (HANDLE)mProcess, &theirs, 0, FALSE,
                                              DUPLICATE_SAME_ACCESS | DUPLICATE_CLOSE_SOURCE))
            hr = E_FAIL;
        mIpc->mTex[k] = (uint32_t)(uintptr_t)theirs;
        if (SUCCEEDED(hr))
            hr = mMutex[k]->AcquireSync(0, kEvalMs);
    }
    mHeld = SUCCEEDED(hr);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateShaderResourceView(mTex[kDlssTexOutput], 0, &mOutSrv);
    if (SUCCEEDED(hr))
        hr = mDevice->CreateRenderTargetView(mTex[kDlssTexDepth], 0, &mDepthView);
    if (FAILED(hr)) {
        HostLog("gfx", "DLSS: the shared textures failed (0x%08lx)", (unsigned long)hr);
        releaseTextures();
        return 0;
    }
    mSize[0] = renderW, mSize[1] = renderH, mSize[2] = outW, mSize[3] = outH;
    return 1;
}

int cDlssBridge::Prepare(int renderW, int renderH, int outW, int outH, int quality, int preset)
{
    Want();
    if (mState == kCreating || mState == kOff || mState == kStarting || mState == kUnavailable)
        return 0;
    if (mState == kReady && mSize[0] == renderW && mSize[1] == renderH && mSize[2] == outW && mSize[3] == outH
        && mQuality == quality && mPreset == preset)
        return 1;
    // a new feature: the textures at the new sizes, then the helper opens them and makes it (answered in Poll)
    if (!makeTextures(renderW, renderH, outW, outH)) {
        fail("the shared textures were not made");
        return 0;
    }
    mQuality = quality, mPreset = preset;
    mIpc->mRenderW = renderW, mIpc->mRenderH = renderH, mIpc->mOutW = outW, mIpc->mOutH = outH;
    mIpc->mQuality = quality, mIpc->mPreset = preset;
    const char* reactive = getenv("SSX3_DLSS_REACTIVE");   // the reactive mask as DLSS's bias mask (default on)
    mIpc->mReactive = !reactive || *reactive != '0';
    mState = kCreating;
    mTick = GetTickCount();
    send(kDlssCmdCreate);
    HostLog("gfx", "DLSS: feature %dx%d -> %dx%d, quality %d, preset %d", renderW, renderH, outW, outH, quality,
            preset);
    return 0;
}

ID3D11ShaderResourceView* cDlssBridge::Evaluate(ID3D11Texture2D* colour, ID3D11Texture2D* motion,
                                                ID3D11Texture2D* reactive, float jx, float jy, float mvx, float mvy,
                                                int reset)
{
    if (mState != kReady || !mHeld)
        return 0;
    mContext->CopyResource(mTex[kDlssTexColour], colour);
    mContext->CopyResource(mTex[kDlssTexMotion], motion);
    mContext->CopyResource(mTex[kDlssTexReactive], reactive);
    mIpc->mJitterX = jx, mIpc->mJitterY = jy, mIpc->mMvScaleX = mvx, mIpc->mMvScaleY = mvy;
    mIpc->mReset = reset || mFirst;
    for (int k = 0; k < kTexCount; k++)
        mMutex[k]->ReleaseSync(1);
    mHeld = 0;
    LARGE_INTEGER t0 = Now();
    send(kDlssCmdEvaluate);
    DWORD limit = mFirst ? kFirstMs : kEvalMs;
    HRESULT hr = S_OK;
    int k = 0;
    for (; k < kTexCount; k++) {                    // a crashed helper costs one slice, not the whole limit
        DWORD waited = 0;
        while ((hr = mMutex[k]->AcquireSync(0, kSliceMs)) == (HRESULT)WAIT_TIMEOUT && (waited += kSliceMs) < limit
               && WaitForSingleObject((HANDLE)mProcess, 0) == WAIT_TIMEOUT) {
        }
        if (hr != S_OK)
            break;
    }
    mWaitUs = MicrosSince(t0);
    mWaitSum += mWaitUs, mWaitMax = mWaitUs > mWaitMax ? mWaitUs : mWaitMax;
    if (++mWaitCount == 600) {
        if (getenv("SSX3_PERF_LOG"))
            HostLog("gfx", "DLSS: the helper's round trip (CPU) %.0f us on average, at most %d us (600 pictures)",
                    (double)mWaitSum / mWaitCount, mWaitMax);
        mWaitSum = 0, mWaitMax = mWaitCount = 0;
    }
    if (k < kTexCount) {                            // never a hang: the helper is ended, TAA from now on
        for (int j = 0; j < k; j++)
            mMutex[j]->ReleaseSync(0);
        int gone = WaitForSingleObject((HANDLE)mProcess, 0) == WAIT_OBJECT_0;
        fail(hr == (HRESULT)WAIT_TIMEOUT && !gone ? "ssx3_dlss.exe did not answer in time" : "ssx3_dlss.exe stopped");
        return 0;
    }
    mHeld = 1;
    mFirst = 0;
    if (mIpc->mDoneSeq != mSeq || !mIpc->mResult) {
        char why[kDlssWhyMax];
        memcpy(why, mIpc->mWhy, sizeof why);
        why[sizeof why - 1] = 0;
        fail(why[0] ? why : "DLSS's evaluation failed");
        return 0;
    }
    return mOutSrv;
}

#endif /* _WIN32 */
