#pragma once
#include <cstddef>
#include <cstring>
#include <type_traits>

// Legacy files stored the x86 CMinMax vtable address before the two floats.
// Treat that obsolete address as a reserved DWORD, never as a live pointer.
namespace line2bone_legacy
{
#pragma pack(push, 4)
struct Range32 { DWORD reserved; float min; float max; };
struct Property101
{
    DWORD m_dwFlag, m_dwOtherColor, m_dwParticlePec, m_dwColor, m_dwColor2;
    D3DXVECTOR2 m_vLife;
    D3DXVECTOR3 m_vSize;
    D3DXVECTOR2 m_vScaleX;
    D3DXVECTOR3 m_vScaleY;
    float m_fShake;
    DWORD m_dwSequenceCol, m_dwSequenceRow;
    float m_fCreateLength;
    Range32 m_fMinMaxDist, m_fMinMaxTexRotate;
    BYTE m_bWithCamMove;
    char m_szTexture[64], m_szTexture2[64];
    BYTE reservedPadding[3];
};
struct Property102_103
{
    DWORD m_dwFlag, m_dwOtherColor, m_dwParticlePec, m_dwColor, m_dwColor2;
    DWORD m_dwSequenceCol, m_dwSequenceRow;
    float m_fShake, m_fCreateLength;
    BYTE m_bWithCamMove;
    BYTE reservedPadding[3];
    D3DXVECTOR2 m_vLife;
    D3DXVECTOR3 m_vSize;
    D3DXVECTOR2 m_vScaleX;
    D3DXVECTOR3 m_vScaleY;
    Range32 m_fMinMaxDist, m_fMinMaxTexRotate;
    char m_szTexture[64], m_szTexture2[64];
};
#pragma pack(pop)
static_assert(sizeof(Range32) == 12, "Legacy Line2Bone range must contain 12 bytes");
static_assert(sizeof(Property101) == 232, "Legacy Line2Bone 101 property layout changed");
static_assert(sizeof(Property102_103) == 232, "Legacy Line2Bone 102/103 property layout changed");
static_assert(offsetof(Property101, m_szTexture) == 101, "Legacy 101 texture offset changed");
static_assert(offsetof(Property102_103, m_szTexture) == 104, "Legacy 102/103 texture offset changed");
static_assert(std::is_trivially_copyable<Property101>::value, "Disk records must not contain polymorphic objects");
static_assert(std::is_trivially_copyable<Property102_103>::value, "Disk records must not contain polymorphic objects");

// Copy values individually so file bytes can never overwrite runtime vtables.
template<class Destination, class Source>
void CopyValues(Destination& dst, const Source& src)
{
    dst.m_dwFlag = src.m_dwFlag;
    dst.m_dwOtherColor = src.m_dwOtherColor;
    dst.m_dwParticlePec = src.m_dwParticlePec;
    dst.m_dwColor = src.m_dwColor;
    dst.m_dwColor2 = src.m_dwColor2;
    dst.m_dwSequenceCol = src.m_dwSequenceCol;
    dst.m_dwSequenceRow = src.m_dwSequenceRow;
    dst.m_fShake = src.m_fShake;
    dst.m_fCreateLength = src.m_fCreateLength;
    dst.m_bWithCamMove = src.m_bWithCamMove != 0;
    dst.m_vLife = src.m_vLife;
    dst.m_vSize = src.m_vSize;
    dst.m_vScaleX = src.m_vScaleX;
    dst.m_vScaleY = src.m_vScaleY;
    dst.m_fMinMaxDist.min = src.m_fMinMaxDist.min;
    dst.m_fMinMaxDist.max = src.m_fMinMaxDist.max;
    dst.m_fMinMaxTexRotate.min = src.m_fMinMaxTexRotate.min;
    dst.m_fMinMaxTexRotate.max = src.m_fMinMaxTexRotate.max;
    std::memcpy(dst.m_szTexture, src.m_szTexture, sizeof(dst.m_szTexture));
    std::memcpy(dst.m_szTexture2, src.m_szTexture2, sizeof(dst.m_szTexture2));
    dst.m_szTexture[sizeof(dst.m_szTexture)-1] = '\0';
    dst.m_szTexture2[sizeof(dst.m_szTexture2)-1] = '\0';
}
}
