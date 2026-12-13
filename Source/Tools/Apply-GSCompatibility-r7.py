"""Keep file block lengths in the original DWORD format, including on x64."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r7'


def patch(path, transform):
    patcher.patch(path, transform)
    (patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')


def size_writer(text):
    return patcher.replace(text, 'virtual BOOL operator << (LONGLONG Value);', '''virtual BOOL operator << (LONGLONG Value);

    // Legacy file block lengths are DWORDs. Reject overflow before narrowing.
    BOOL WriteLegacySize(size_t value)
    {
        if (value > static_cast<size_t>(0xffffffffUL)) return FALSE;
        return operator << (static_cast<DWORD>(value));
    }''')


patch('SigmaCore/File/SerialFile.h', size_writer)
log = (root / 'Tools/build-AgentServer-Release-x64.log').read_text(encoding='utf-8-sig', errors='replace')
paths = sorted(set(re.findall(r'>(D:\\srcgs\\SourceGS64bit\\Source\\[^\r\n(]+)\(\d+,\d+\): error C2593: \'operator <<\' is ambiguous', log)))
if not paths:
    raise ValueError('No ambiguous legacy size writes found in build evidence')
for path in paths:
    relative = str(Path(path).relative_to(root))
    def transform(text):
        pattern = r'\bSFile\s*<<\s*((?:sizeof\s*\([^;]+?));'
        matches = list(re.finditer(pattern, text))
        if not matches:
            raise ValueError('No sizeof block-length expression in ' + relative)
        for match in reversed(matches):
            expression = match[1]
            if '<<' in expression or '>>' in expression:
                raise ValueError('Unexpected stream chain in size expression: ' + relative)
            text = text[:match.start()] + 'SFile.WriteLegacySize(' + expression + ');' + text[match.end():]
        return text
    patch(relative, transform)
print('Patched legacy size writers:', len(patcher.MANIFEST))
