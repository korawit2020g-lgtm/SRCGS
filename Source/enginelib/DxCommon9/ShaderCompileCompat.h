#pragma once
#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>

inline DWORD GS_D3DXEffectFlags(DWORD flags)
{
#ifdef _WIN64
    // D3DX9_43 uses the newer HLSL compiler. /Gec promotes existing ps_1_x
    // effects to ps_2_0. Bit 12 is absent from the original SDK headers.
    return flags | (1u << 12);
#else
    return flags;
#endif
}

#ifdef __D3DX9EFFECT_H__
namespace gs_fx_cache
{
    inline unsigned __int64 Fnv1aUpdate(unsigned __int64 h, const void* data, size_t len)
    {
        const unsigned char* p = static_cast<const unsigned char*>(data);
        for (size_t i = 0; i < len; ++i)
        {
            h ^= static_cast<unsigned __int64>(p[i]);
            h *= 1099511628211ULL;
        }
        return h;
    }

    inline unsigned __int64 Fnv1aUpdateStr(unsigned __int64 h, const char* s)
    {
        if (!s) return Fnv1aUpdate(h, "\0", 1);
        return Fnv1aUpdate(h, s, strlen(s) + 1);
    }

    inline unsigned __int64 HashDefinesAndFlags(unsigned __int64 h, CONST D3DXMACRO* pDefines, DWORD dwFlags)
    {
        h = Fnv1aUpdate(h, &dwFlags, sizeof(dwFlags));
        if (pDefines)
        {
            for (const D3DXMACRO* m = pDefines; m->Name != NULL; ++m)
            {
                h = Fnv1aUpdateStr(h, m->Name);
                h = Fnv1aUpdateStr(h, m->Definition ? m->Definition : "");
            }
        }
        return h;
    }

    inline std::string GetCacheDir()
    {
        static std::string s_dir;
        static bool s_init = false;
        if (!s_init)
        {
            s_init = true;
            char buf[MAX_PATH] = { 0 };
            DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", buf, MAX_PATH);
            if (n > 0 && n < MAX_PATH - 32)
            {
                s_dir = std::string(buf) + "\\RanRebirthShaderCache";
            }
            else
            {
                char mod[MAX_PATH] = { 0 };
                GetModuleFileNameA(NULL, mod, MAX_PATH);
                char* sl = strrchr(mod, '\\');
                if (sl) *sl = '\0';
                s_dir = std::string(mod) + "\\ShaderCache";
            }
            CreateDirectoryA(s_dir.c_str(), NULL);
        }
        return s_dir;
    }

    inline std::string MakeCachePath(unsigned __int64 hash)
    {
        char hex[32];
        _snprintf_s(hex, sizeof(hex), _TRUNCATE, "\\%016I64x.fxo", hash);
        return GetCacheDir() + hex;
    }

    struct CacheHeader
    {
        char  magic[8]; // "GSFXO01"
        DWORD dwSize;
        DWORD dwFlags;
    };

    inline bool TryLoadCachedFXO(
        LPDIRECT3DDEVICE9 pDevice,
        const std::string& path,
        DWORD dwFlags,
        LPD3DXEFFECTPOOL pPool,
        LPD3DXEFFECT* ppEffect)
    {
        FILE* fp = NULL;
        if (fopen_s(&fp, path.c_str(), "rb") != 0 || !fp)
            return false;

        CacheHeader hdr;
        if (fread(&hdr, 1, sizeof(hdr), fp) != sizeof(hdr) ||
            memcmp(hdr.magic, "GSFXO01", 8) != 0 ||
            hdr.dwSize == 0 ||
            hdr.dwSize > (32u * 1024u * 1024u))
        {
            fclose(fp);
            DeleteFileA(path.c_str());
            return false;
        }

        std::vector<unsigned char> buf(hdr.dwSize);
        const size_t nRead = fread(&buf[0], 1, hdr.dwSize, fp);
        fclose(fp);
        if (nRead != hdr.dwSize)
        {
            DeleteFileA(path.c_str());
            return false;
        }

        HRESULT hr = D3DXCreateEffect(
            pDevice,
            &buf[0],
            hdr.dwSize,
            NULL,
            NULL,
            dwFlags,
            pPool,
            ppEffect,
            NULL);
        if (SUCCEEDED(hr) && ppEffect && *ppEffect)
            return true;

        DeleteFileA(path.c_str());
        return false;
    }

    inline void SaveCachedFXO(const std::string& path, const void* data, DWORD dwSize, DWORD dwFlags)
    {
        if (!data || dwSize == 0) return;
        char tmpSuffix[32];
        _snprintf_s(tmpSuffix, sizeof(tmpSuffix), _TRUNCATE, ".tmp.%lu", GetCurrentProcessId());
        std::string tmpPath = path + tmpSuffix;

        FILE* fp = NULL;
        if (fopen_s(&fp, tmpPath.c_str(), "wb") != 0 || !fp)
            return;

        CacheHeader hdr;
        memcpy(hdr.magic, "GSFXO01", 8);
        hdr.dwSize  = dwSize;
        hdr.dwFlags = dwFlags;

        bool ok = (fwrite(&hdr, 1, sizeof(hdr), fp) == sizeof(hdr)) &&
                  (fwrite(data, 1, dwSize, fp) == dwSize);
        fclose(fp);

        if (ok)
        {
            if (!MoveFileExA(tmpPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
                DeleteFileA(tmpPath.c_str());
        }
        else
        {
            DeleteFileA(tmpPath.c_str());
        }
    }
}

inline HRESULT GS_CreateEffectCached(
    LPDIRECT3DDEVICE9 pDevice,
    LPCVOID           pSrcData,
    UINT              SrcDataLen,
    CONST D3DXMACRO*  pDefines,
    LPD3DXINCLUDE     pInclude,
    DWORD             Flags,
    LPD3DXEFFECTPOOL  pPool,
    LPD3DXEFFECT*     ppEffect,
    LPD3DXBUFFER*     ppCompilationErrors)
{
    if (!pDevice || !pSrcData || SrcDataLen == 0 || pInclude != NULL)
    {
        return D3DXCreateEffect(pDevice, pSrcData, SrcDataLen, pDefines, pInclude, Flags, pPool, ppEffect, ppCompilationErrors);
    }

    // Already binary FXO (magic 0xFEFF0901) -> pass straight through.
    if (SrcDataLen >= 4 && *static_cast<const DWORD*>(pSrcData) == 0xFEFF0901u)
    {
        return D3DXCreateEffect(pDevice, pSrcData, SrcDataLen, pDefines, pInclude, Flags, pPool, ppEffect, ppCompilationErrors);
    }

    unsigned __int64 h = 14695981039346656037ULL;
    h = gs_fx_cache::Fnv1aUpdateStr(h, "GSFXO_MEM_v1");
    h = gs_fx_cache::Fnv1aUpdate(h, pSrcData, SrcDataLen);
    h = gs_fx_cache::HashDefinesAndFlags(h, pDefines, Flags);
    const std::string cachePath = gs_fx_cache::MakeCachePath(h);

    if (gs_fx_cache::TryLoadCachedFXO(pDevice, cachePath, Flags, pPool, ppEffect))
        return S_OK;

    const DWORD compileFlags = Flags & ~D3DXFX_NOT_CLONEABLE;
    LPD3DXEFFECTCOMPILER pCompiler = NULL;
    HRESULT hr = D3DXCreateEffectCompiler(
        static_cast<LPCSTR>(pSrcData),
        SrcDataLen,
        pDefines,
        pInclude,
        compileFlags,
        &pCompiler,
        NULL);
    if (SUCCEEDED(hr) && pCompiler)
    {
        LPD3DXBUFFER pCompiled = NULL;
        hr = pCompiler->CompileEffect(compileFlags, &pCompiled, NULL);
        pCompiler->Release();
        if (SUCCEEDED(hr) && pCompiled && pCompiled->GetBufferPointer() && pCompiled->GetBufferSize() > 0)
        {
            const DWORD binSize = static_cast<DWORD>(pCompiled->GetBufferSize());
            gs_fx_cache::SaveCachedFXO(cachePath, pCompiled->GetBufferPointer(), binSize, Flags);
            hr = D3DXCreateEffect(
                pDevice,
                pCompiled->GetBufferPointer(),
                binSize,
                NULL,
                NULL,
                Flags,
                pPool,
                ppEffect,
                ppCompilationErrors);
            pCompiled->Release();
            if (SUCCEEDED(hr))
                return hr;
        }
        else if (pCompiled)
        {
            pCompiled->Release();
        }
    }

    return D3DXCreateEffect(pDevice, pSrcData, SrcDataLen, pDefines, pInclude, Flags, pPool, ppEffect, ppCompilationErrors);
}

inline HRESULT GS_CreateEffectFromFileCached(
    LPDIRECT3DDEVICE9 pDevice,
    LPCSTR            pSrcFile,
    CONST D3DXMACRO*  pDefines,
    LPD3DXINCLUDE     pInclude,
    DWORD             Flags,
    LPD3DXEFFECTPOOL  pPool,
    LPD3DXEFFECT*     ppEffect,
    LPD3DXBUFFER*     ppCompilationErrors)
{
    if (!pDevice || !pSrcFile || !pSrcFile[0] || pInclude != NULL)
    {
        return D3DXCreateEffectFromFileA(pDevice, pSrcFile, pDefines, pInclude, Flags, pPool, ppEffect, ppCompilationErrors);
    }

    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExA(pSrcFile, GetFileExInfoStandard, &fad) ||
        (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        return D3DXCreateEffectFromFileA(pDevice, pSrcFile, pDefines, pInclude, Flags, pPool, ppEffect, ppCompilationErrors);
    }

    unsigned __int64 h = 14695981039346656037ULL;
    h = gs_fx_cache::Fnv1aUpdateStr(h, "GSFXO_FILE_v1");
    for (const char* p = pSrcFile; *p; ++p)
    {
        unsigned char c = static_cast<unsigned char>(*p);
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
        h = gs_fx_cache::Fnv1aUpdate(h, &c, 1);
    }
    h = gs_fx_cache::Fnv1aUpdate(h, &fad.nFileSizeLow, sizeof(fad.nFileSizeLow));
    h = gs_fx_cache::Fnv1aUpdate(h, &fad.nFileSizeHigh, sizeof(fad.nFileSizeHigh));
    h = gs_fx_cache::Fnv1aUpdate(h, &fad.ftLastWriteTime, sizeof(fad.ftLastWriteTime));
    h = gs_fx_cache::HashDefinesAndFlags(h, pDefines, Flags);
    const std::string cachePath = gs_fx_cache::MakeCachePath(h);

    if (gs_fx_cache::TryLoadCachedFXO(pDevice, cachePath, Flags, pPool, ppEffect))
        return S_OK;

    const DWORD compileFlags = Flags & ~D3DXFX_NOT_CLONEABLE;
    LPD3DXEFFECTCOMPILER pCompiler = NULL;
    HRESULT hr = D3DXCreateEffectCompilerFromFileA(
        pSrcFile,
        pDefines,
        pInclude,
        compileFlags,
        &pCompiler,
        NULL);
    if (SUCCEEDED(hr) && pCompiler)
    {
        LPD3DXBUFFER pCompiled = NULL;
        hr = pCompiler->CompileEffect(compileFlags, &pCompiled, NULL);
        pCompiler->Release();
        if (SUCCEEDED(hr) && pCompiled && pCompiled->GetBufferPointer() && pCompiled->GetBufferSize() > 0)
        {
            const DWORD binSize = static_cast<DWORD>(pCompiled->GetBufferSize());
            gs_fx_cache::SaveCachedFXO(cachePath, pCompiled->GetBufferPointer(), binSize, Flags);
            hr = D3DXCreateEffect(
                pDevice,
                pCompiled->GetBufferPointer(),
                binSize,
                NULL,
                NULL,
                Flags,
                pPool,
                ppEffect,
                ppCompilationErrors);
            pCompiled->Release();
            if (SUCCEEDED(hr))
                return hr;
        }
        else if (pCompiled)
        {
            pCompiled->Release();
        }
    }

    return D3DXCreateEffectFromFileA(pDevice, pSrcFile, pDefines, pInclude, Flags, pPool, ppEffect, ppCompilationErrors);
}
#endif
