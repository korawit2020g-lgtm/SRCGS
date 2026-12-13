"""Use the Windows dialog callback return type in server declarations and definitions."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r13'

for folder, stem in [('AgentServer', 'AgentServer'), ('AuthServer', 'AuthServer'),
                     ('SessionServer', 'SessionServer'), ('FieldServer', 'FieldServer'),
                     ('LoginServer', 'net_LoginServer')]:
    for extension in ['h', 'cpp']:
        patcher.patch(folder + '/' + stem + '.' + extension,
                      lambda text: patcher.replace(text, 'BOOL CALLBACK MainDlgProc(',
                                                    'INT_PTR CALLBACK MainDlgProc('))
        (patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')

print('Applied', len(patcher.MANIFEST), 'backed-up source patches')
