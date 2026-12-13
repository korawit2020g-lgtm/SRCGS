from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r2'


def scan_implementation(text):
    text = patcher.replace(text, "#define LEFT_BRACKET", "#if _MSC_VER < 1900\n#define LEFT_BRACKET")
    return text + ('\r\n' if '\r\n' in text else '\n') + '#endif\n'


def scan_declaration(text):
    return patcher.replace(text, 'int _vstscanf_s(const TCHAR* buf, const TCHAR* format, va_list argPtr);',
                           '#if _MSC_VER < 1900\nint _vstscanf_s(const TCHAR* buf, const TCHAR* format, va_list argPtr);\n#else\n#include <stdio.h>\n#include <tchar.h>\n#endif')


def pool(text):
    text = patcher.replace(text, 'std::tr1::unordered_map< UINT, SP_POOL > POOL_TABLE;', 'std::tr1::unordered_map< size_t, SP_POOL > POOL_TABLE;')
    text = patcher.replace(text, 'operator new ( UINT size )', 'operator new ( size_t size )')
    return patcher.replace(text, 'operator delete ( void * p, UINT size )', 'operator delete ( void * p, size_t size )')


def hash_types(text):
    return patcher.replace(text, 'typedef __int64 QWORD, *LPQWORD;', 'typedef unsigned __int64 QWORD, *LPQWORD;')


def json_actions(text):
    if text.count('typedef function<') != 5:
        raise ValueError('Unexpected semantic action declarations')
    return text.replace('typedef function<', 'typedef boost::function<')


patcher.patch('SigmaCore/Util/vstscanf.cpp', scan_implementation)
patcher.patch('SigmaCore/Util/vstscanf.h', scan_declaration)
patcher.patch('SigmaCore/Memory/ObjectPool.h', pool)
patcher.patch('SigmaCore/Hash/HashCommon.h', hash_types)
patcher.patch('SigmaCore/Json/json_spirit_reader.cpp', json_actions)
(patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')
print(f'Patched {len(patcher.MANIFEST)} compatibility files. Backup: {patcher.BACKUP}')
