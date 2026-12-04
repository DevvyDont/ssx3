// Host platform layer: plat/gfx, the game's side of DLSS / DLAA (round D2, notes/port/AA.md). Never compiled by the
// PS2 build. No NVIDIA code and no Windows headers here (d3d11backend.cpp and plat/gfxsettings.c include it).
//
// DLSS runs in a helper program, ssx3_dlss.exe (host/dlss/: 64-bit, linked with NVIDIA's NGX), because the game is
// 32-bit. cDlssBridge starts it on demand (a job object ends it with the game), shares the temporal inputs with it
// as D3D11 textures (unnamed NT handles duplicated into it, a keyed mutex each) and a parameter block
// (host/dlss/dlssipc.h), and hands back DLSS's picture. Every wait has a timeout: a helper that is missing, fails or
// stops answering makes DLSS unavailable for the rest of the run (logged), and the back end draws TAA instead.
#ifndef HOST_GFX_DLSSBRIDGE_H
#define HOST_GFX_DLSSBRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * DLSS's availability for the menu (plat/gfxsettings: the Anti-aliasing / Upscaling rows). Asking starts the helper
 * if it is not running (the D3D11 back end does it at its next frame). @p why (@p size bytes) gets the reason when it
 * is unavailable ("needs an NVIDIA RTX GPU", "ssx3_dlss.exe is missing", ...).
 * @return 1 available, 0 unavailable, -1 not known yet (the helper is starting)
 */
int GfxDlssStatus(char* why, int size);

#ifdef __cplusplus
}

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct ID3D11ShaderResourceView;
struct ID3D11RenderTargetView;
struct IDXGIKeyedMutex;
struct sDlssIpc;

/** The game's side of the DLSS helper (Windows only; elsewhere GfxDlssStatus says "Windows only"). */
class cDlssBridge {
public:
    /** Holds @p device / @p context (not owned); nothing starts until Want() or GfxDlssStatus. */
    cDlssBridge(ID3D11Device* device, ID3D11DeviceContext* context);
    /** Ends the helper (its job) and frees the shared textures. */
    ~cDlssBridge();
    /** DLSS / DLAA is chosen: start the helper if it is not running (no wait). */
    void Want();
    /** Once per frame, on the back end's thread: the helper's answers (its start, a feature made). */
    void Poll();
    /** As GfxDlssStatus. */
    int Status(char* why, int size) const;
    /**
     * Asks for a feature at these sizes / quality (NVSDK_NGX_PerfQuality_Value) / preset (0 = the SDK's default).
     * @return 1 when it is ready for this picture; 0 while it is being made, or DLSS is unavailable (draw TAA)
     */
    int Prepare(int renderW, int renderH, int outW, int outH, int quality, int preset);
    /** The depth copy's target (R32F, render size): the back end writes the depth there before Evaluate. */
    ID3D11RenderTargetView* DepthTarget() const { return mDepthView; }
    /**
     * Copies @p colour, @p motion and @p reactive (the back end's textures: their formats as dlssipc.h's) into the
     * shared textures, runs DLSS in the helper, and returns its picture (RGBA16_UNORM, output size), or 0 when the
     * helper failed (DLSS is then unavailable: draw TAA). @p jx, @p jy: the jitter (render pixels, DLSS's sense);
     * @p mvx, @p mvy: the vectors' scale to DLSS's; @p reset: a camera cut.
     */
    ID3D11ShaderResourceView* Evaluate(ID3D11Texture2D* colour, ID3D11Texture2D* motion, ID3D11Texture2D* reactive,
                                       float jx, float jy, float mvx, float mvy, int reset);
    /** The picture of the last Evaluate as a texture (for a copy into the back end's output). */
    ID3D11Texture2D* Output() const { return mTex[4]; }
    /** How long the last Evaluate waited for the helper (microseconds, CPU). */
    int LastWaitUs() const { return mWaitUs; }

private:
    enum { kTexCount = 5 };
    enum { kOff, kStarting, kIdle, kCreating, kReady, kUnavailable };
    void start();
    void fail(const char* why);
    void releaseTextures();
    int makeTextures(int renderW, int renderH, int outW, int outH);
    int send(unsigned cmd);
    ID3D11Device* mDevice;
    ID3D11DeviceContext* mContext;
    int mState;
    char mWhy[160];
    void* mJob;                         ///< the job object (kill on close)
    void* mProcess;                     ///< the helper
    void* mMap;                         ///< the shared block's mapping
    void* mRequest;                     ///< game -> helper
    void* mDone;                        ///< helper -> game
    sDlssIpc* mIpc;
    unsigned mSeq;
    ID3D11Texture2D* mTex[kTexCount];   ///< dlssipc.h's order
    IDXGIKeyedMutex* mMutex[kTexCount];
    ID3D11ShaderResourceView* mOutSrv;
    ID3D11RenderTargetView* mDepthView;
    int mHeld;                          ///< the game holds key 0 of every texture
    int mSize[4];                       ///< the feature's render / output size
    int mQuality, mPreset;
    int mFirst;                         ///< the first Evaluate after a feature was made (a longer wait, a reset)
    unsigned mTick;                     ///< kStarting / kCreating: when it began (GetTickCount)
    int mWaitUs;
    long long mWaitSum;                 ///< SSX3_PERF_LOG: the waits since the last log line (600 pictures)
    int mWaitMax, mWaitCount;
};

#endif /* __cplusplus */

#endif /* HOST_GFX_DLSSBRIDGE_H */
