"""Use the provided zlib source header for GFx AMP compression."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
backup = root / 'Tools/Backups/20261004-compiler-compatibility-r17'
p.BACKUP = backup / 'Source'
p.patch('../RanThirdParty/GFx/Src/GFx/AMP/Amp_Message.cpp',
        lambda text: p.replace(text, '#include "../../../3rdParty/zlib-1.2.7/zlib.h"', '#include <zlib.h>'))
(backup / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
