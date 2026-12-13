"""Keep Excel export code in independent native archive members, without removing it."""
from pathlib import Path
import importlib.util
import json
import re
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec); spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r36'
for path in sorted((root / 'RanLogic').rglob('Unity*.cpp')) + [root / 'RanLogicClient/UnityBuildRanLogicClient.cpp']:
    original = path.read_bytes().decode('latin1')
    includes = re.findall(r'^#include "([^"\r\n]+Excel\.cpp|GLGaeaClientEx\.cpp)"', original, re.M)
    if not includes:
        continue
    def separate(text):
        for include in includes:
            text = p.replace(text, '#include "' + include + '"',
                '#ifndef _WIN64\n#include "' + include +
                '"\n#endif // Native x64 compiles this implementation as a separate archive member.')
        return text
    p.patch(path.relative_to(root).as_posix(), separate)
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
