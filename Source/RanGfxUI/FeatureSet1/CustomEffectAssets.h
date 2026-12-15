#pragma once
#include "../../EngineLib/GUInterface/UIRenderQueue.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include <d3dx9tex.h>
#include <windows.h>
#include <array>
#include <cmath>
#include <map>
#include <string>

// Lightweight image-based effect texture cache and 3D ground / 2D UI quad renderers.
// Loads transparent PNG/DDS/TGA files from <ExeDir>\Data\GUI\CustomEffects\.
// Uses D3DPOOL_MANAGED textures so Alt-Tab and device Reset() preserve them automatically.
namespace gscustomefx {

struct GroundVertex {
    float x, y, z;
    D3DCOLOR color;
    float u, v;
    static const DWORD FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;
};

class TextureCache {
    LPDIRECT3DDEVICEQ m_device;
    std::string m_baseDir;
    std::map<std::string, LPDIRECT3DTEXTUREQ> m_cache;

    static std::string ResolveBaseDir() {
        char exePath[MAX_PATH] = {};
        const DWORD len = GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string dir(exePath, len);
        const size_t slash = dir.find_last_of("\\/");
        if (slash != std::string::npos) dir.resize(slash + 1);
        else dir.clear();
        return dir + "Data\\GUI\\CustomEffects\\";
    }

    TextureCache() : m_device(NULL) {
        m_baseDir = ResolveBaseDir();
    }

    ~TextureCache() {
        ReleaseAll();
    }

    void ReleaseAll() {
        for (auto it = m_cache.begin(); it != m_cache.end(); ++it) {
            if (it->second) it->second->Release();
        }
        m_cache.clear();
        m_device = NULL;
    }

public:
    static TextureCache& Get() {
        static TextureCache instance;
        return instance;
    }

    LPDIRECT3DTEXTUREQ GetTexture(LPDIRECT3DDEVICEQ device, const char* logicalName) {
        if (!device || !logicalName || !logicalName[0]) return NULL;
        if (m_device && m_device != device) ReleaseAll();
        m_device = device;

        const std::string key(logicalName);
        auto found = m_cache.find(key);
        if (found != m_cache.end()) return found->second;

        static const char* exts[] = { ".png", ".dds", ".tga" };
        LPDIRECT3DTEXTUREQ tex = NULL;
        for (int i = 0; i < 3; ++i) {
            const std::string fullPath = m_baseDir + key + exts[i];
            if (GetFileAttributesA(fullPath.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
            if (SUCCEEDED(D3DXCreateTextureFromFileExA(
                    device,
                    fullPath.c_str(),
                    D3DX_DEFAULT_NONPOW2,
                    D3DX_DEFAULT_NONPOW2,
                    1,
                    0,
                    D3DFMT_A8R8G8B8,
                    D3DPOOL_MANAGED,
                    D3DX_FILTER_LINEAR,
                    D3DX_FILTER_NONE,
                    0,
                    NULL,
                    NULL,
                    &tex)) && tex) {
                break;
            }
            tex = NULL;
        }

        m_cache[key] = tex;
        return tex;
    }
};

inline LPDIRECT3DTEXTUREQ GetTexture(LPDIRECT3DDEVICEQ device, const char* name) {
    return TextureCache::Get().GetTexture(device, name);
}

inline HRESULT DrawGroundQuad(
    LPDIRECT3DDEVICEQ device,
    LPDIRECT3DTEXTUREQ texture,
    const D3DXVECTOR3& center,
    float radius,
    float angleRad,
    D3DCOLOR color,
    bool additive)
{
    if (!device || !texture || radius <= 0.01f) return S_OK;

    // Flush batched 2D UI geometry before switching to 3D world-space quad draw.
    CUIRenderQueue::Get()->RenderImmediately();

    // Save current D3D9 pipeline states so UI rendering resumes identically.
    D3DXMATRIX prevWorld, prevView, prevProj;
    device->GetTransform(D3DTS_WORLD, &prevWorld);
    device->GetTransform(D3DTS_VIEW, &prevView);
    device->GetTransform(D3DTS_PROJECTION, &prevProj);

    DWORD prevFvf = 0;
    device->GetFVF(&prevFvf);
    IDirect3DVertexShader9* prevVs = NULL;
    IDirect3DPixelShader9* prevPs = NULL;
    device->GetVertexShader(&prevVs);
    device->GetPixelShader(&prevPs);
    IDirect3DBaseTexture9* prevTex0 = NULL;
    device->GetTexture(0, &prevTex0);

    DWORD prevLighting = 0, prevCull = 0, prevZEnable = 0, prevZWrite = 0;
    DWORD prevAlphaBlend = 0, prevSrcBlend = 0, prevDestBlend = 0, prevFog = 0, prevAlphaTest = 0;
    device->GetRenderState(D3DRS_LIGHTING, &prevLighting);
    device->GetRenderState(D3DRS_CULLMODE, &prevCull);
    device->GetRenderState(D3DRS_ZENABLE, &prevZEnable);
    device->GetRenderState(D3DRS_ZWRITEENABLE, &prevZWrite);
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &prevAlphaBlend);
    device->GetRenderState(D3DRS_SRCBLEND, &prevSrcBlend);
    device->GetRenderState(D3DRS_DESTBLEND, &prevDestBlend);
    device->GetRenderState(D3DRS_FOGENABLE, &prevFog);
    device->GetRenderState(D3DRS_ALPHATESTENABLE, &prevAlphaTest);

    DWORD prevColorOp0 = 0, prevColorArg1 = 0, prevColorArg2 = 0;
    DWORD prevAlphaOp0 = 0, prevAlphaArg1 = 0, prevAlphaArg2 = 0;
    DWORD prevColorOp1 = 0, prevAlphaOp1 = 0;
    device->GetTextureStageState(0, D3DTSS_COLOROP, &prevColorOp0);
    device->GetTextureStageState(0, D3DTSS_COLORARG1, &prevColorArg1);
    device->GetTextureStageState(0, D3DTSS_COLORARG2, &prevColorArg2);
    device->GetTextureStageState(0, D3DTSS_ALPHAOP, &prevAlphaOp0);
    device->GetTextureStageState(0, D3DTSS_ALPHAARG1, &prevAlphaArg1);
    device->GetTextureStageState(0, D3DTSS_ALPHAARG2, &prevAlphaArg2);
    device->GetTextureStageState(1, D3DTSS_COLOROP, &prevColorOp1);
    device->GetTextureStageState(1, D3DTSS_ALPHAOP, &prevAlphaOp1);

    DWORD prevMinF = 0, prevMagF = 0, prevMipF = 0, prevAddrU = 0, prevAddrV = 0;
    device->GetSamplerState(0, D3DSAMP_MINFILTER, &prevMinF);
    device->GetSamplerState(0, D3DSAMP_MAGFILTER, &prevMagF);
    device->GetSamplerState(0, D3DSAMP_MIPFILTER, &prevMipF);
    device->GetSamplerState(0, D3DSAMP_ADDRESSU, &prevAddrU);
    device->GetSamplerState(0, D3DSAMP_ADDRESSV, &prevAddrV);

    // Configure clean 3D perspective ground-quad state.
    D3DXMATRIX identity;
    D3DXMatrixIdentity(&identity);
    device->SetVertexShader(NULL);
    device->SetPixelShader(NULL);
    device->SetTransform(D3DTS_WORLD, &identity);
    device->SetTransform(D3DTS_VIEW, &DxViewPort::GetInstance().GetMatView());
    device->SetTransform(D3DTS_PROJECTION, &DxViewPort::GetInstance().GetMatProj());

    device->SetRenderState(D3DRS_LIGHTING, FALSE);
    device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    device->SetRenderState(D3DRS_ZENABLE, FALSE);
    device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, additive ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
    device->SetRenderState(D3DRS_FOGENABLE, FALSE);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);

    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

    const float c = std::cos(angleRad);
    const float s = std::sin(angleRad);
    const float ux = c * radius;
    const float uz = s * radius;
    const float vx = -s * radius;
    const float vz = c * radius;
    const float y = center.y + 0.18f;

    GroundVertex verts[4] = {
        { center.x - ux - vx, y, center.z - uz - vz, color, 0.0f, 0.0f },
        { center.x + ux - vx, y, center.z + uz - vz, color, 1.0f, 0.0f },
        { center.x + ux + vx, y, center.z + uz + vz, color, 1.0f, 1.0f },
        { center.x - ux + vx, y, center.z - uz + vz, color, 0.0f, 1.0f },
    };

    device->SetTexture(0, texture);
    device->SetFVF(GroundVertex::FVF);
    const HRESULT hr = device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, verts, sizeof(GroundVertex));

    // Restore every saved state.
    device->SetSamplerState(0, D3DSAMP_MINFILTER, prevMinF);
    device->SetSamplerState(0, D3DSAMP_MAGFILTER, prevMagF);
    device->SetSamplerState(0, D3DSAMP_MIPFILTER, prevMipF);
    device->SetSamplerState(0, D3DSAMP_ADDRESSU, prevAddrU);
    device->SetSamplerState(0, D3DSAMP_ADDRESSV, prevAddrV);

    device->SetTextureStageState(0, D3DTSS_COLOROP, prevColorOp0);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, prevColorArg1);
    device->SetTextureStageState(0, D3DTSS_COLORARG2, prevColorArg2);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, prevAlphaOp0);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, prevAlphaArg1);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG2, prevAlphaArg2);
    device->SetTextureStageState(1, D3DTSS_COLOROP, prevColorOp1);
    device->SetTextureStageState(1, D3DTSS_ALPHAOP, prevAlphaOp1);

    device->SetRenderState(D3DRS_LIGHTING, prevLighting);
    device->SetRenderState(D3DRS_CULLMODE, prevCull);
    device->SetRenderState(D3DRS_ZENABLE, prevZEnable);
    device->SetRenderState(D3DRS_ZWRITEENABLE, prevZWrite);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, prevAlphaBlend);
    device->SetRenderState(D3DRS_SRCBLEND, prevSrcBlend);
    device->SetRenderState(D3DRS_DESTBLEND, prevDestBlend);
    device->SetRenderState(D3DRS_FOGENABLE, prevFog);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, prevAlphaTest);

    device->SetTexture(0, prevTex0);
    if (prevTex0) prevTex0->Release();
    device->SetVertexShader(prevVs);
    if (prevVs) prevVs->Release();
    device->SetPixelShader(prevPs);
    if (prevPs) prevPs->Release();
    device->SetFVF(prevFvf);

    device->SetTransform(D3DTS_WORLD, &prevWorld);
    device->SetTransform(D3DTS_VIEW, &prevView);
    device->SetTransform(D3DTS_PROJECTION, &prevProj);
    return hr;
}

inline HRESULT DrawUiTexturedQuad(
    LPDIRECT3DDEVICEQ device,
    LPDIRECT3DTEXTUREQ texture,
    float left, float top, float right, float bottom,
    D3DCOLOR color,
    float angleRad = 0.0f)
{
    if (!device || !texture) return S_OK;
    const float cx = (left + right) * 0.5f;
    const float cy = (top + bottom) * 0.5f;
    const float hw = (right - left) * 0.5f;
    const float hh = (bottom - top) * 0.5f;
    if (hw <= 0.1f || hh <= 0.1f) return S_OK;

    const float c = std::cos(angleRad);
    const float s = std::sin(angleRad);
    const float lx[4] = { -hw,  hw,  hw, -hw };
    const float ly[4] = { -hh, -hh,  hh,  hh };
    const float u[4]  = { 0.0f, 1.0f, 1.0f, 0.0f };
    const float v[4]  = { 0.0f, 0.0f, 1.0f, 1.0f };

    std::array<UIVERTEX, 4> quad;
    for (int i = 0; i < 4; ++i) {
        const float px = cx + lx[i] * c - ly[i] * s - 0.5f;
        const float py = cy + lx[i] * s + ly[i] * c - 0.5f;
        quad[i] = UIVERTEX(px, py, 0.0f, 1.0f, u[i], v[i], color);
    }

    if (CUIRenderQueue::Get()->Render(texture, quad.data())) return S_OK;
    CUIRenderQueue::Get()->RenderImmediately();
    HRESULT hr = device->SetTexture(0, texture);
    if (FAILED(hr)) return hr;
    hr = device->SetFVF(UIVERTEX::D3DFVF_UIVERTEX);
    if (FAILED(hr)) return hr;
    return device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad.data(), sizeof(UIVERTEX));
}

} // namespace gscustomefx
