"""Preserve the original crash reporter and add the existing reference's x64 branch."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r4'


def crash_report(text):
    text = patcher.replace(text, '#include "windows.h"', '#include "windows.h"\n#ifdef _M_X64\n#define XCRASH_IP Rip\n#define XCRASH_SP Rsp\n#else\n#define XCRASH_IP Eip\n#define XCRASH_SP Esp\n#endif')
    asm = text.index('\t\t__asm')
    end = text.index('\n\t\t}', asm) + len('\n\t\t}')
    native = '#ifdef _M_X64\n\t\tpStackTop = static_cast<DWORD*>(reinterpret_cast<NT_TIB*>(NtCurrentTeb())->StackBase);\n#else\n'
    newline = '\r\n' if '\r\n' in text else '\n'
    text = text[:asm] + native.replace('\n', newline) + text[asm:end] + newline + '#endif' + text[end:]
    start = text.index('\thprintf(LogFile, _T("EDI:')
    end = text.index('\n}', start)
    reference = Path(r'D:\srcuf x64\Lib_Engine\Utils\ExceptionHandler.cpp').read_bytes().decode('latin1')
    ref_start = reference.index('#ifdef _M_X64', reference.index('static void DumpRegisters'))
    ref_end = reference.index('#else', ref_start)
    native = reference[ref_start:ref_end] + '#else' + newline
    text = text[:start] + native + text[start:end] + newline + '#endif' + text[end:]
    start = text.index('int __cdecl RecordExceptionInfo')
    report = text[start:].replace('Context->Eip', 'Context->XCRASH_IP').replace('Context->Esp', 'Context->XCRASH_SP')
    report = patcher.replace(report, 'at %04x:%08x.', 'at %04x:%p.')
    report = patcher.replace(report, 'pszCrashModuleFileName, Context->SegCs, Context->XCRASH_IP);',
                            'pszCrashModuleFileName, Context->SegCs, reinterpret_cast<void*>(Context->XCRASH_IP));')
    report = patcher.replace(report, '%s location %08x caused an access violation.', '%s location %p caused an access violation.')
    report = patcher.replace(report, 'readwrite, Exception->ExceptionInformation[1]);', 'readwrite, reinterpret_cast<void*>(Exception->ExceptionInformation[1]));')
    text = text[:start] + report
    return patcher.replace(text, '0x%08x: ', '0x%p: ')


patcher.patch('MfcExLib/ExceptionHandler.cpp', crash_report)
patcher.patch('=GeoIPLib/GeoIP.h', lambda text: patcher.replace(text, '#define snprintf _snprintf ', '#if !defined(_MSC_VER) || _MSC_VER < 1900\n#define snprintf _snprintf \n#endif'))
patcher.patch('ThirdParty/lame/libmp3lame/id3tag.c', lambda text: patcher.replace(text, '#ifdef _MSC_VER\n#define snprintf _snprintf', '#if defined(_MSC_VER) && _MSC_VER < 1900\n#define snprintf _snprintf'))
(patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')
print(f'Patched {len(patcher.MANIFEST)} compatibility files. Backup: {patcher.BACKUP}')
