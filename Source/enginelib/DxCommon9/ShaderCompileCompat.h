#pragma once
#include <windows.h>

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
