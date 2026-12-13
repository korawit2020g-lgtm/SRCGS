"""Keep SoundTouch's optional float/SSE path pointer-safe as well."""
from pathlib import Path
import importlib.util
import json

spec = importlib.util.spec_from_file_location('compat', Path(__file__).with_name('Apply-GSCompatibility.py'))
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = p.ROOT / 'Tools/Backups/20261004-compiler-compatibility-r45'

def sse(text):
    text = p.replace(text, '#include "STTypes.h"', '#include "STTypes.h"\n#include <cstdint>')
    text = p.replace(text, '((ulong)pV1)', '(reinterpret_cast<std::uintptr_t>(pV1))')
    text = p.replace(text,
        'filterCoeffsAlign = (float *)(((unsigned long)filterCoeffsUnalign + 15) & (ulong)-16);',
        'filterCoeffsAlign = reinterpret_cast<float *>((reinterpret_cast<std::uintptr_t>(filterCoeffsUnalign) + 15) & ~std::uintptr_t(15));')
    return p.replace(text, '((ulong)filterCoeffsAlign)', '(reinterpret_cast<std::uintptr_t>(filterCoeffsAlign))')

p.patch('ThirdParty/soundtouch/source/SoundTouch/sse_optimized.cpp', sse)
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print(f'Patched optional SSE alignment; original preserved in {p.BACKUP}')
