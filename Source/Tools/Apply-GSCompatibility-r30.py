"""Port the GUI event smart pointers and the x64 minidump context capture."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r30'
plans = []
for path in sorted((root / '=Html5UI_Interface').rglob('*')):
    if path.suffix.lower() not in {'.cpp', '.h'}:
        continue
    original = path.read_bytes().decode('latin1')
    if 'std::tr1::' not in original:
        continue
    names = set(re.findall(r'std::tr1::(\w+)', original))
    if names - {'shared_ptr', 'weak_ptr', 'static_pointer_cast', 'dynamic_pointer_cast', 'const_pointer_cast'}:
        raise ValueError('Unexpected TR1 type: ' + str(path))
    changed = original.replace('std::tr1::', 'std::')
    # Public headers declare their own memory types, independent of PCH/include order.
    if path.suffix.lower() == '.h':
        changed = p.replace(changed, '#pragma once', '#pragma once\n#include <memory>')
    plans.append((path.relative_to(root).as_posix(), original, changed))

relative = 'SymbolServer/MiniDumpUtil.cpp'
original = (root / relative).read_bytes().decode('latin1')
native = '''#ifdef _M_X64
DWORD SnapCurrentProcess(LPCONTEXT lpContext)
{
    if (!lpContext) return FALSE;
    RtlCaptureContext(lpContext);
    // Unwind this capture function to obtain the caller's native register context.
    DWORD64 imageBase = 0;
    PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(lpContext->Rip, &imageBase, NULL);
    if (function)
    {
        PVOID handlerData = NULL;
        DWORD64 establisherFrame = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, lpContext->Rip, function,
                        lpContext, &handlerData, &establisherFrame, NULL);
    }
    return TRUE;
}
#else
'''
changed = p.replace(original, '#define SNAPPROLOG(Cntx)', native + '\n#define SNAPPROLOG(Cntx)')
newline = '\r\n' if '\r\n' in changed else '\n'
changed += newline + '#endif // _M_X64' + newline
plans.append((relative, original, changed))

# Check every patch and backup destination before updating any source file.
for relative, original, changed in plans:
    if original == changed or (p.BACKUP / relative).exists():
        raise ValueError('Unchanged source or existing backup: ' + relative)
for relative, original, changed in plans:
    p.patch(relative, lambda text, old=original, new=changed: new if text == old else
            (_ for _ in ()).throw(ValueError('Source changed: ' + relative)))
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
