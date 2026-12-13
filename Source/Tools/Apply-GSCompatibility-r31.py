"""Use the native instruction pointer in SymbolServer dump records."""
from pathlib import Path
import importlib.util
import json
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r31'
def dump_writer(text):
    text = p.replace(text, 'if (pException->ExceptionRecord->ExceptionCode != EXCEPTION_STACK_OVERFLOW)',
                     'if (!pException || pException->ExceptionRecord->ExceptionCode != EXCEPTION_STACK_OVERFLOW)')
    return p.replace(text, 'stExRec.ExceptionAddress = (PVOID)(stContext.Eip) ;',
                     '#ifdef _M_X64\n\t\t\tstExRec.ExceptionAddress = reinterpret_cast<PVOID>(stContext.Rip);\n#else\n\t\t\tstExRec.ExceptionAddress = (PVOID)(stContext.Eip) ;\n#endif')
p.patch('SymbolServer/MiniDumpEx.cpp', dump_writer)
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
