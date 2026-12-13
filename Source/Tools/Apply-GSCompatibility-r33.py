"""Recognize VS2026 without changing Toolkit's edition/licensing definitions."""
from pathlib import Path
import importlib.util
import json
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec); spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r33'
p.patch('=XtremeToolkitInclude/XTToolkitPro.h', lambda text: p.replace(text,
    '#ifndef _XTPLIB_VISUALSTUDIO_VERSION',
    '#if _MSC_VER >= 1950\n#define _XTPLIB_VISUALSTUDIO_VERSION "vc145"\n#endif\n\n#ifndef _XTPLIB_VISUALSTUDIO_VERSION'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
