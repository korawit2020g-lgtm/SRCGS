#pragma once
#include "../../EngineLib/DxCommon9/ShaderCompileCompat.h"
#include "../../InternalCommonLib/Interface/DebugSetInterface.h"

inline HRESULT GS_CreateVisualMaterialEffect(LPDIRECT3DDEVICE9 device,
    const char* source, UINT size, const char* name, ID3DXEffect** effect)
{
    ID3DXBuffer* errors = NULL;
    HRESULT hr = D3DXCreateEffect(device, source, size, NULL, NULL,
        GS_D3DXEffectFlags(D3DXFX_NOT_CLONEABLE), NULL, effect, &errors);
    if (FAILED(hr) && ic::DebugSetInterface::GetInstance())
    {
        ic::DebugSetInterface::GetInstance()->ToLogFile(
            "VisualMaterial shader compile failed: %s, hr=0x%08lx, %s",
            name ? name : "generated preview", static_cast<unsigned long>(hr),
            errors ? static_cast<const char*>(errors->GetBufferPointer()) : "No compiler diagnostic");
    }
    if (errors) errors->Release();
    return hr;
}
