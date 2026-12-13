"""Preserve native pointer width in remaining audio and tool UI operations."""
from pathlib import Path
import importlib.util
import json

spec = importlib.util.spec_from_file_location('compat', Path(__file__).with_name('Apply-GSCompatibility.py'))
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = p.ROOT / 'Tools/Backups/20261004-compiler-compatibility-r44'

def alignment(text, old, new, anchor):
    text = p.replace(text, anchor, anchor + '\n#include <cstdint>')
    return p.replace(text, old, new)

audio = 'ThirdParty/soundtouch/source/SoundTouch/'
p.patch(audio + 'FIFOSampleBuffer.cpp', lambda t: alignment(t,
    'temp = (SAMPLETYPE *)(((ulong)tempUnaligned + 15) & (ulong)-16);',
    'temp = reinterpret_cast<SAMPLETYPE *>((reinterpret_cast<std::uintptr_t>(tempUnaligned) + 15) & ~std::uintptr_t(15));',
    '#include <stdexcept>'))
p.patch(audio + 'mmx_optimized.cpp', lambda t: alignment(t,
    'filterCoeffsAlign = (short *)(((ulong)filterCoeffsUnalign + 15) & -16);',
    'filterCoeffsAlign = reinterpret_cast<short *>((reinterpret_cast<std::uintptr_t>(filterCoeffsUnalign) + 15) & ~std::uintptr_t(15));',
    '#include "STTypes.h"'))
p.patch(audio + 'TDStretch.cpp', lambda t: alignment(t,
    'pRefMidBuffer = (SAMPLETYPE *)((((ulong)pRefMidBufferUnaligned) + 15) & (ulong)-16);',
    'pRefMidBuffer = reinterpret_cast<SAMPLETYPE *>((reinterpret_cast<std::uintptr_t>(pRefMidBufferUnaligned) + 15) & ~std::uintptr_t(15));',
    '#include <stdexcept>'))
p.patch('RanFileSystem/FileSystemDlg.cpp', lambda t: p.replace(t,
    'm_FileList.SetItemData(iCount,(DWORD)(*it));',
    'm_FileList.SetItemData(iCount, reinterpret_cast<DWORD_PTR>(*it));'))

def selection(text):
    old = '\tint nIndex = (int)m_Answer_List.GetFirstSelectedItemPosition();'
    new = ('\tPOSITION selected = m_Answer_List.GetFirstSelectedItemPosition();\n'
           '\tif (!selected) return;\n'
           '\t// The dialogue helpers use one-based answer indices.\n'
           '\tconst int nIndex = m_Answer_List.GetNextSelectedItem(selected) + 1;')
    nl = '\r\n' if '\r\n' in text else '\n'
    old, new = old.replace('\n', nl), new.replace('\n', nl)
    if text.count(old) != 2:
        raise ValueError('Expected both answer selection handlers')
    return text.replace(old, new)

p.patch('NpcAction/SimpleEdit.cpp', selection)

def mapi(text):
    text = p.replace(text, 'm_pfnMAPILogon((ULONG)hwndParent,',
                     'm_pfnMAPILogon(reinterpret_cast<ULONG_PTR>(hwndParent),')
    return p.replace(text, 'm_pfnMAPISendMail(m_hSession, (ULONG)hwndParent,',
                     'm_pfnMAPISendMail(m_hSession, reinterpret_cast<ULONG_PTR>(hwndParent),')

p.patch('BugTrap/CMapi.cpp', mapi)
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print(f'Patched {len(p.MANIFEST)} files; originals preserved in {p.BACKUP}')
