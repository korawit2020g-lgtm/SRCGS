#include <windows.h>
#include <d3dx9.h>
#include <cstdio>
#include "../EngineLib/DxCommon9/ShaderCompileCompat.h"

int main(int argc, char** argv)
{
    if (argc != 3) return 2;
    const DWORD flags = argv[1][0] == '1' ? GS_D3DXEffectFlags(0) : 0;
    ID3DXEffectCompiler* compiler = NULL;
    ID3DXBuffer* errors = NULL;
    ID3DXBuffer* effect = NULL;
    HRESULT hr = D3DXCreateEffectCompilerFromFileA(argv[2], NULL, NULL,
                                                  flags, &compiler, &errors);
    if (FAILED(hr)) {
        std::printf("parse_failed hr=0x%08lx\n", (unsigned long)hr);
    } else {
        if (errors) { errors->Release(); errors = NULL; }
        hr = compiler->CompileEffect(flags, &effect, &errors);
        std::printf("compile flags=0x%08lx hr=0x%08lx bytes=%lu\n",
                    (unsigned long)flags, (unsigned long)hr,
                    effect ? (unsigned long)effect->GetBufferSize() : 0);
    }
    if (errors) std::printf("%s\n", (const char*)errors->GetBufferPointer());
    if (errors) errors->Release();
    if (effect) effect->Release();
    if (compiler) compiler->Release();
    return FAILED(hr) ? 1 : 0;
}
