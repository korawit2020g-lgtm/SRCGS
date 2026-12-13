"""Compile Toolkit's PNG adapter against the same native PNG ABI as its consumer."""
from pathlib import Path
import importlib.util
import json
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec); spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r35'
def png_adapter(text):
    text = p.replace(text, '#include "libpng\\png.h"',
        '#ifdef _WIN64\n#include "../../ThirdParty/lpng/png.h"\n#else\n#include "libpng\\png.h"\n#endif')
    if text.count('png_ptr->io_ptr') != 3: raise ValueError('Unexpected PNG callback count')
    text = text.replace('png_ptr->io_ptr', 'png_get_io_ptr(png_ptr)')
    return p.replace(text, 'if (!png_check_sig(pbSig, 8))', 'if (png_sig_cmp(pbSig, 0, 8) != 0)')
p.patch('=XtremeToolkitInclude/GraphicLibrary/XTPGraphicBitmapPng.cpp', png_adapter)
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
