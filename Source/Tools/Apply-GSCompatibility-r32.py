"""Separate the Excel archive member and align the editor with Toolkit 15.0.2."""
from pathlib import Path
import importlib.util
import json
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r32'
p.patch('SigmaCore/UnityBuildSigmaCoreFile.cpp', lambda text: p.replace(text,
    '#include "./File/Excel/MinExcel.cpp"',
    '#ifndef _WIN64\n#include "./File/Excel/MinExcel.cpp"\n#endif // Native x64 compiles MinExcel.cpp as a separate archive member.'))
for filename in ['RanOnlineEd/LeftView.h', 'RanOnlineEd/stdafx.h']:
    p.patch(filename, lambda text: p.replace(text,
        '../../RanThirdParty/XtremeToolkit/Include/XTToolkitPro.h',
        '../=XtremeToolkitInclude/XTToolkitPro.h'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
