// Host graphics: gfx/screenpanel, a CPU-drawn picture over the D3D11 back buffer (see screenpanel.h). Never compiled
// by the PS2 build. The D3D11 code is round C1's console drawing (gfx/console.cpp), moved here to be shared.
#include "screenpanel.h"

#ifdef _WIN32

#include <string.h>

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include "../plat/hostlog.h"

namespace {

// One triangle over the viewport (the panel's rectangle); uv runs 0..1 across it, so a texel is read at the same
// place wherever the viewport sits (round VS: panels away from the corner).
const char kShader[] =
    "Texture2D<float4> gPanel : register(t0);\n"
    "void vs(uint id : SV_VertexID, out float4 pos : SV_Position, out float2 uv : TEXCOORD0)\n"
    "{\n"
    "    uv = float2((id << 1) & 2, id & 2);\n"
    "    pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);\n"
    "}\n"
    "float4 ps(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target\n"
    "{\n"
    "    uint w, h;\n"
    "    gPanel.GetDimensions(w, h);\n"
    "    return gPanel.Load(int3(min(int2(uv * float2(w, h)), int2(w, h) - 1), 0));\n"
    "}\n";

/** Releases a COM object and clears the pointer. */
template <class T> void Release(T*& p)
{
    if (p)
        p->Release();
    p = 0;
}

/** The pipeline state a panel's draw changes, saved and put back (the back end may rely on any of it). */
struct sSavedState {
    ID3D11RenderTargetView* rtv;
    ID3D11DepthStencilView* dsv;
    ID3D11BlendState* blend;
    FLOAT blendFactor[4];
    UINT sampleMask;
    ID3D11DepthStencilState* depth;
    UINT stencilRef;
    ID3D11RasterizerState* raster;
    UINT numViewports, numScissors;
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    D3D11_RECT scissors[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    ID3D11InputLayout* layout;
    D3D11_PRIMITIVE_TOPOLOGY topology;
    ID3D11VertexShader* vs;
    ID3D11PixelShader* ps;
    ID3D11ShaderResourceView* srv;

    /** Reads the state from @p c (each object it returns is referenced). */
    void save(ID3D11DeviceContext* c)
    {
        c->OMGetRenderTargets(1, &rtv, &dsv);
        c->OMGetBlendState(&blend, blendFactor, &sampleMask);
        c->OMGetDepthStencilState(&depth, &stencilRef);
        c->RSGetState(&raster);
        numViewports = numScissors = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        c->RSGetViewports(&numViewports, viewports);
        c->RSGetScissorRects(&numScissors, scissors);
        c->IAGetInputLayout(&layout);
        c->IAGetPrimitiveTopology(&topology);
        c->VSGetShader(&vs, 0, 0);
        c->PSGetShader(&ps, 0, 0);
        c->PSGetShaderResources(0, 1, &srv);
    }

    /** Puts the saved state back on @p c and drops the references. */
    void restore(ID3D11DeviceContext* c)
    {
        c->OMSetRenderTargets(1, &rtv, dsv);
        c->OMSetBlendState(blend, blendFactor, sampleMask);
        c->OMSetDepthStencilState(depth, stencilRef);
        c->RSSetState(raster);
        c->RSSetViewports(numViewports, viewports);
        c->RSSetScissorRects(numScissors, scissors);
        c->IASetInputLayout(layout);
        c->IASetPrimitiveTopology(topology);
        c->VSSetShader(vs, 0, 0);
        c->PSSetShader(ps, 0, 0);
        c->PSSetShaderResources(0, 1, &srv);
        Release(rtv);
        Release(dsv);
        Release(blend);
        Release(depth);
        Release(raster);
        Release(layout);
        Release(vs);
        Release(ps);
        Release(srv);
    }
};

} // namespace

cGfxScreenPanel::cGfxScreenPanel(const char* name)
    : mName(name), mDevice(0), mVs(0), mPs(0), mBlend(0), mRaster(0), mTexture(0), mView(0), mTexWidth(0),
      mTexHeight(0), mUploaded(0), mFailed(0)
{
}

/** Shaders and states for @p device. @return 0 (logged once) when one cannot be made */
int cGfxScreenPanel::create(ID3D11Device* device)
{
    typedef HRESULT(WINAPI * tCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR,
                                       UINT, UINT, ID3DBlob**, ID3DBlob**);
    HMODULE dll = LoadLibraryA("d3dcompiler_47.dll");
    tCompile compile = dll ? (tCompile)(void*)GetProcAddress(dll, "D3DCompile") : 0;
    ID3DBlob *vs = 0, *ps = 0, *errors = 0;
    int ok = 0;
    if (compile && SUCCEEDED(compile(kShader, sizeof kShader - 1, "panel", 0, 0, "vs", "vs_4_0", 0, 0, &vs, &errors))
        && SUCCEEDED(compile(kShader, sizeof kShader - 1, "panel", 0, 0, "ps", "ps_4_0", 0, 0, &ps, &errors))
        && SUCCEEDED(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), 0, &mVs))
        && SUCCEEDED(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), 0, &mPs))) {
        D3D11_BLEND_DESC bd;
        memset(&bd, 0, sizeof bd);
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        D3D11_RASTERIZER_DESC rd;
        memset(&rd, 0, sizeof rd);
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = TRUE;
        ok = SUCCEEDED(device->CreateBlendState(&bd, &mBlend))
             && SUCCEEDED(device->CreateRasterizerState(&rd, &mRaster));
    }
    if (errors)
        HostLog("gfx", "D3D11: %s panel: shader: %.300s", mName, (const char*)errors->GetBufferPointer());
    Release(vs);
    Release(ps);
    Release(errors);
    if (!ok)
        HostLog("gfx", "D3D11: cannot make the %s panel's shaders / states: it is not drawn", mName);
    return ok;
}

/** The panel texture at @p width x @p height (remade when the size changes). */
int cGfxScreenPanel::texture(ID3D11Device* device, int width, int height)
{
    if (mTexture && mTexWidth == width && mTexHeight == height)
        return 1;
    Release(mView);
    Release(mTexture);
    mUploaded = 0;
    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof td);
    td.Width = (UINT)width;
    td.Height = (UINT)height;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DYNAMIC;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateTexture2D(&td, 0, &mTexture))
        || FAILED(device->CreateShaderResourceView(mTexture, 0, &mView))) {
        Release(mTexture);
        return 0;
    }
    mTexWidth = width;
    mTexHeight = height;
    return 1;
}

int cGfxScreenPanel::draw(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                          const unsigned char* pixels, int width, int height, int changed, int x, int y)
{
    if (mFailed || !device || !context || !target || !pixels || width <= 0 || height <= 0)
        return 0;
    if (mDevice != device) {
        mDevice = device;
        if (!create(device)) {
            mFailed = 1;
            return 0;
        }
    }
    if (!texture(device, width, height))
        return 0;
    if (changed || !mUploaded) {
        D3D11_MAPPED_SUBRESOURCE m;
        mUploaded = 0;
        if (FAILED(context->Map(mTexture, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
            return 0;
        for (int y = 0; y < height; y++)
            memcpy((unsigned char*)m.pData + (size_t)y * m.RowPitch, pixels + (size_t)y * width * 4,
                   (size_t)width * 4);
        context->Unmap(mTexture, 0);
        mUploaded = 1;
    }
    sSavedState saved;
    saved.save(context);
    D3D11_VIEWPORT vp = {(float)x, (float)y, (float)width, (float)height, 0.0f, 1.0f};
    D3D11_RECT all = {x, y, x + width, y + height};
    static const FLOAT kNoFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    context->OMSetRenderTargets(1, &target, 0);
    context->OMSetBlendState(mBlend, kNoFactor, 0xFFFFFFFFu);
    context->OMSetDepthStencilState(0, 0);
    context->RSSetState(mRaster);
    context->RSSetViewports(1, &vp);
    context->RSSetScissorRects(1, &all);
    context->IASetInputLayout(0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(mVs, 0, 0);
    context->PSSetShader(mPs, 0, 0);
    context->PSSetShaderResources(0, 1, &mView);
    context->Draw(3, 0);
    saved.restore(context);
    return 1;
}

#endif /* _WIN32 */
