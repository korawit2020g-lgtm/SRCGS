"""Compile GFx PNG support against the supplied matching source-library headers."""
from pathlib import Path
import importlib.util
import json
import hashlib
import stat

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
backup = root / 'Tools/Backups/20261004-compiler-compatibility-r16'
p.BACKUP = backup / 'Source'

def png(text):
    text = p.replace(text, '#include "../3rdParty/libpng-1.5.13/png.h"', '#include <png.h>')
    return p.replace(text, '    png_longjmp(png_ptr, 1);', '''#if PNG_LIBPNG_VER >= 10400
    png_longjmp(png_ptr, 1);
#else
    // libpng 1.2 exposes its jump buffer instead of the newer wrapper.
    longjmp(png_jmpbuf(png_ptr), 1);
#endif''')
relative = '../RanThirdParty/GFx/Src/Render/ImageFiles/PNG_ImageReader.cpp'
path = root / relative
saved = p.BACKUP / relative
original = path.read_bytes()
if saved.exists():
    # Recover the original backup created before a read-only attribute stopped
    # the first write. Never replace a backup or a subsequently edited source.
    if saved.read_bytes() != original:
        raise ValueError('Existing PNG backup differs from current source')
    encoded = png(original.decode('latin1')).encode('latin1')
    path.chmod(path.stat().st_mode | stat.S_IWRITE)
    path.write_bytes(encoded)
    p.MANIFEST.append({'file': relative, 'before': hashlib.sha256(original).hexdigest(),
                       'after': hashlib.sha256(encoded).hexdigest(), 'backup': str(saved.relative_to(root))})
else:
    path.chmod(path.stat().st_mode | stat.S_IWRITE)
    p.patch(relative, png)
(backup / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
