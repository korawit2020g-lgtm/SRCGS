from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r8'


def vertices(text):
    newline = '\r\n' if '\r\n' in text else '\n'
    for name in ['VERTEXCOLORTEX2', 'VERTEXCOLORTEX3']:
        start = text.index('struct ' + name + newline)
        brace = text.index('{', start) + 1
        text = text[:brace] + newline + '\t' + name + '() {}' + text[brace:]
    return text


patcher.patch('enginelib/DxTools/DxVertexFVF.h', vertices)
(patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')
print('Added explicit constructors without changing the vertex layout.')
