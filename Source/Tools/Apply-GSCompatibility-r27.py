"""Use the Win64 SendMessageTimeout result type in GMCharEdit."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r27'
p.patch('GMCharEdit/Util/CConsoleMessage.cpp', lambda text:
        p.replace(text, 'DWORD dwRetCode;', 'DWORD_PTR dwRetCode = 0;'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
