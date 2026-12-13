"""Use the decoder's size_t output contract without truncating its length."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r5'


def decoder(text):
    if text.count('unsigned int outlen = 0;') != 2:
        raise ValueError('Unexpected base64 output declarations')
    text = text.replace('unsigned int outlen = 0;', 'size_t outlen = 0;')
    text = patcher.replace(text, 'swprintf(tmp, L"%u", outlen);', 'swprintf(tmp, L"%zu", outlen);')
    # The first picture-size field needs room for a size_t decimal and terminator.
    needle = 'wchar_t *tmp = (wchar_t*) malloc(10 * sizeof(wchar_t));'
    if text.count(needle) < 1:
        raise ValueError('Missing picture length field')
    return text.replace(needle, 'wchar_t *tmp = (wchar_t*) malloc(21 * sizeof(wchar_t));', 1)


patcher.patch('ThirdParty/LibZplay/src/woggdecoder.cpp', decoder)
(patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')
print('Patched decoder. Backup:', patcher.BACKUP)
