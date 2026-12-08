// Host graphics: gfx/screenpanel, a CPU-drawn picture over the D3D11 back buffer (round P1, from round C1's console).
// Never compiled by the PS2 build.
//
// The developer console (gfx/console) and the performance overlay (gfx/perfoverlay) draw their text on the CPU into
// an RGBA8 buffer at the window's resolution. A panel keeps that buffer in a dynamic texture (uploaded only when it
// changes) and draws it as one alpha-blended quad at the render target's top-left corner (round VS: or at any pixel,
// for gfx/versionlabel), pixel for pixel; the pipeline state the draw changes is saved and put back. Windows (D3D11)
// only.
#ifndef HOST_GFX_SCREENPANEL_H
#define HOST_GFX_SCREENPANEL_H

#ifdef _WIN32
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;
struct ID3D11VertexShader;
struct ID3D11PixelShader;
struct ID3D11BlendState;
struct ID3D11RasterizerState;
struct ID3D11Texture2D;
struct ID3D11ShaderResourceView;

/** One panel (one per user: its texture follows that user's size). */
class cGfxScreenPanel {
public:
    /** @p name: for the log (e.g. "console"). */
    explicit cGfxScreenPanel(const char* name);

    /**
     * Draws @p pixels (@p width x @p height RGBA8, rows of width * 4 bytes, straight alpha) on @p target with
     * @p context, its top-left at pixel (@p x, @p y) (default the target's corner). The pixels are uploaded when
     * @p changed, or when the texture was (re)made.
     * @return 0 when nothing was drawn (the shaders could not be made: logged once; or an upload failed)
     */
    int draw(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
             const unsigned char* pixels, int width, int height, int changed, int x = 0, int y = 0);

private:
    int create(ID3D11Device* device);
    int texture(ID3D11Device* device, int width, int height);

    const char* mName;
    ID3D11Device* mDevice;
    ID3D11VertexShader* mVs;
    ID3D11PixelShader* mPs;
    ID3D11BlendState* mBlend;
    ID3D11RasterizerState* mRaster;
    ID3D11Texture2D* mTexture;
    ID3D11ShaderResourceView* mView;
    int mTexWidth, mTexHeight;
    int mUploaded;                  ///< the texture holds the last pixels given
    int mFailed;
};
#endif

#endif /* HOST_GFX_SCREENPANEL_H */
