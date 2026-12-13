#define NOMINMAX
#include <windows.h>
#include <d3dx9.h>
#include <strsafe.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <cassert>
#include <sstream>
#include "Line2BoneRuntimeTypes.h"
#include "FrameMaterialDiskTypes.h"
#include "../EngineLib/DxEffect/Char/DxEffCharLine2BoneLegacy.h"

template<class Disk> void RealPropertyTest(const char* bytes)
{
    Disk disk; memcpy(&disk, bytes, sizeof(disk));
    EFFCHAR_PROPERTY_LINE2BONEEFF runtime;
    unsigned char vtable[sizeof(void*)]; memcpy(vtable, &runtime.m_fMinMaxDist, sizeof(vtable));
    line2bone_legacy::CopyValues(runtime, disk);
    assert(memcmp(vtable, &runtime.m_fMinMaxDist, sizeof(vtable)) == 0);
    Disk saved = {}; line2bone_legacy::CopyValues(saved, runtime);
    disk.m_fMinMaxDist.reserved = disk.m_fMinMaxTexRotate.reserved = 0;
    memset(disk.reservedPadding, 0, sizeof(disk.reservedPadding));
    disk.m_bWithCamMove = disk.m_bWithCamMove != 0;
    disk.m_szTexture[63] = disk.m_szTexture2[63] = 0;
    assert(memcmp(&saved, &disk, sizeof(disk)) == 0);
}

template<class Disk> void SyntheticTest()
{
    Disk disk = {};
    disk.m_dwFlag = 0x17; disk.m_bWithCamMove = 1;
    disk.m_fMinMaxDist.reserved = 0xdeadbeef;
    disk.m_fMinMaxDist.min = 2.5f; disk.m_fMinMaxDist.max = 12.75f;
    disk.m_fMinMaxTexRotate.reserved = 0xdeadbeef;
    disk.m_fMinMaxTexRotate.min = 0.125f; disk.m_fMinMaxTexRotate.max = 0.875f;
    strcpy_s(disk.m_szTexture, "cloud_eff.dds"); strcpy_s(disk.m_szTexture2, "sun.dds");
    EFFCHAR_PROPERTY_LINE2BONEEFF runtime;
    unsigned char vtable[sizeof(void*)];
    memcpy(vtable, &runtime.m_fMinMaxDist, sizeof(vtable));
    line2bone_legacy::CopyValues(runtime, disk);
    assert(memcmp(vtable, &runtime.m_fMinMaxDist, sizeof(vtable)) == 0);
    assert(runtime.m_fMinMaxDist.min == 2.5f && runtime.m_fMinMaxDist.max == 12.75f);
    assert(runtime.m_fMinMaxTexRotate.min == 0.125f && runtime.m_fMinMaxTexRotate.max == 0.875f);
    Disk roundtrip = {}; line2bone_legacy::CopyValues(roundtrip, runtime);
    disk.m_fMinMaxDist.reserved = disk.m_fMinMaxTexRotate.reserved = 0;
    assert(memcmp(&disk, &roundtrip, sizeof(disk)) == 0);
}
int main(int argc, char** argv)
{
    SyntheticTest<line2bone_legacy::Property101>();
    SyntheticTest<line2bone_legacy::Property102_103>();
    assert(sizeof(DXMATERIAL_MULTITEX_OLD)==sizeof(D3DMATERIAL9)+4+MAX_PATH);
    assert(sizeof(DXUSERMATERIAL_OLD)==4+4+4+4+MAX_PATH*2);
    assert(sizeof(DXMATERIAL_NEON_OLD)==4+8+8+4+4+4+MAX_PATH*2);
    assert(sizeof(DXMATERIAL_SPECREFLECT_OLD)==4+4+MAX_PATH*2);
    assert(sizeof(DXMATERIAL_SPEC2_OLD)==4+4+MAX_PATH*2);
    std::cout << "Five frame material writer size hints: PASS\n";
    std::cout << "pointer=" << sizeof(void*) << " runtime101=" << sizeof(EFFCHAR_PROPERTY_LINE2BONEEFF_0101)
              << " runtime102_103=" << sizeof(EFFCHAR_PROPERTY_LINE2BONEEFF)
              << " disk101=" << sizeof(line2bone_legacy::Property101)
              << " disk102_103=" << sizeof(line2bone_legacy::Property102_103) << '\n';
    if (argc == 2) {
        std::ifstream list(argv[1]); std::string row; unsigned passed=0;
        while(std::getline(list,row)) {
            size_t tab=row.find('\t'); assert(tab!=std::string::npos);
            std::ifstream file(row.substr(0,tab),std::ios::binary);
            std::vector<char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            size_t offset=strtoul(row.c_str()+tab+1,NULL,10);
            DWORD header[3];assert(offset+12+232<=data.size());memcpy(header,data.data()+offset,12);
            assert(header[0]==27 && header[2]==232);
            if(header[1]==0x101)RealPropertyTest<line2bone_legacy::Property101>(data.data()+offset+12);
            else { assert(header[1]==0x102 || header[1]==0x103);RealPropertyTest<line2bone_legacy::Property102_103>(data.data()+offset+12); }
            ++passed;
        }
        assert(passed==104);
        std::cout << "Real archive property conversions, roundtrips and vtable preservation: " << passed << " PASS\n";
        return 0;
    }
    if (argc != 3) return 2;
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<char> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    size_t offset = strtoul(argv[2], NULL, 10);
    assert(offset+12+232+4 <= bytes.size());
    DWORD header[3]; memcpy(header, bytes.data()+offset, 12);
    assert(header[0] == 27 && header[1] >= 0x101 && header[1] <= 0x103 && header[2] == 232);
    EFFCHAR_PROPERTY_LINE2BONEEFF runtime;
    line2bone_legacy::Property102_103 disk = {};
    memcpy(&disk,bytes.data()+offset+12,232);
    line2bone_legacy::CopyValues(runtime, disk);
    DWORD count; memcpy(&count,bytes.data()+offset+12+232,4);
    std::cout << "texture=" << runtime.m_szTexture << " texture2=" << runtime.m_szTexture2 << " nextCount=" << count << '\n';
    assert(strcmp(runtime.m_szTexture,"cloud_eff.dds")==0 && strcmp(runtime.m_szTexture2,"sun.dds")==0 && count==9);
    std::cout << "Synthetic 101/102/103 conversion and roundtrip, vtable preservation, real CPS: PASS\n";
}
