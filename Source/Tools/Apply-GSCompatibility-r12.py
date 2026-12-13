"""Give legacy object-pool templates lvalue pointers at existing server call sites."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r12'

def owner(text):
    newline = '\r\n' if '\r\n' in text else '\n'
    text, count = re.subn(r'(GLGaeaServer::NEW_(?:MATERIAL|CHAR|CROW|PET|SUMMON)\s*\([^)]*\)\s*\{)',
                         r'\1' + newline + '\tGLGaeaServer* pOwner = this;', text)
    if count != 5:
        raise ValueError('Unexpected owner function count')
    text, count = re.subn(r'(\.construct\([^;\n]*?)\bthis\b', r'\1pOwner', text)
    if count != 10:
        raise ValueError('Unexpected owner argument count')
    return text

patcher.patch('RanLogicServer/FieldServer/GLGaeaServer.cpp', owner)
(patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(patcher.MANIFEST), 'backed-up source patches')
