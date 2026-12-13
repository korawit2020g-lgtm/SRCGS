"""Port remaining tool message handlers, subclass pointers and ODBC indicators."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r26'

def patch(relative, transform):
    p.patch(relative, transform)
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')

for file in ['RanOnlineEd/LeftView.cpp', 'RanOnlineEd/LeftView.h']:
    patch(file, lambda text: p.replace(text, 'OnOutbarNotify(UINT lParam, LONG wParam)',
                                     'OnOutbarNotify(WPARAM lParam, LPARAM wParam)'))

def combo(text):
    text = p.replace(text, '(WNDPROC)GetWindowLong(m_listbox.m_hWnd, GWL_WNDPROC)',
                     'reinterpret_cast<WNDPROC>(GetWindowLongPtr(m_listbox.m_hWnd, GWLP_WNDPROC))')
    return p.replace(text, 'SetWindowLong(m_listbox.m_hWnd, GWL_WNDPROC, (LONG)BitComboBoxListBoxProc)',
                     'SetWindowLongPtr(m_listbox.m_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(BitComboBoxListBoxProc))')
patch('AutoPatchMan/BitComboBox.cpp', combo)
def random_option(text):
    changed, count = re.subn(r'SetWindowLong\(([^,]+), GWL_WNDPROC, \(LONG\)([\w:]+)\)',
        r'SetWindowLongPtr(\1, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(\2))', text)
    if count != 10:
        raise ValueError('Expected ten legacy subclass install/restore calls')
    return changed
patch('RandomOptionTool/RandomOptionTool.cpp', random_option)
patch('AutoPatchMan/AutoPatchThread.cpp', lambda text: p.replace(text,
    'CDebugSet::ToLogFile(\n                std::string("Pack File Error %s", pNewFile->SubPath));',
    'std::string packError = std::string("Pack File Error ") + static_cast<LPCSTR>(pNewFile->SubPath);\n            CDebugSet::ToLogFile(packError);'))

def odbc(text):
    indicators = set()
    for call in re.finditer(r'\b(?:SQLGetData|SQLBindCol|SQLBindParameter|SQLRowCount)\s*\(([^;]+)\)\s*;', text):
        last = re.search(r',\s*&\s*(\w+)\s*(?:\[[^\]]+\])?\s*$', call[1])
        if last:
            indicators.add(last[1])
    def declaration(match):
        parts = match[1].split(',')
        parsed = [re.match(r'\s*(\w+)\s*(?:=|\[|$)', part) for part in parts]
        if not all(parsed) or not any(item[1] in indicators for item in parsed):
            return match[0]
        return '; '.join(('SQLLEN' if item[1] in indicators else 'SQLINTEGER') + ' ' + part.strip()
                         for part, item in zip(parts, parsed)) + ';'
    return re.sub(r'\bSQLINTEGER\s+([^;]+);', declaration, text)
for file in ['GMCharEdit/Database/ODBC/CGMOdbcManager.cpp',
             'RanStatistics/RanStatisticsCore/ODBC/ODBCSupervisor.cpp']:
    patch(file, odbc)

patch('CommentTool/CommentToolDlgFileLoad.cpp', lambda text:
      p.replace(text, '#include <memory>\n#include "stdafx.h"', '#include "stdafx.h"\n#include <memory>'))
def pages(text):
    for page in range(1, 5):
        old = 'm_Page0%d(CPage0%d(this))' % (page, page)
        if text.count(old) != 2:
            raise ValueError('Expected both property sheet constructors: ' + old)
        text = text.replace(old, 'm_Page0%d(this)' % page)
    return text
patch('RanStatistics/RanStatisticsCore/PropertySheet/MainPropertySheet.cpp', pages)

def protection(text):
    text = p.replace(text, '#include "StdAfx.h"', '#include "StdAfx.h"\n#ifdef _M_X64\n#include <intrin.h>\n#endif')
    text = p.replace(text, 'BOOL CProtection::Pesudo_IsDebuggerPresent()\n{',
        'BOOL CProtection::Pesudo_IsDebuggerPresent()\n{\n#ifdef _M_X64\n    const BYTE* peb = reinterpret_cast<const BYTE*>(__readgsqword(0x60));\n    return peb[0x02];\n#else')
    return p.replace(text, '\treturn Retval;\n}', '\treturn Retval;\n#endif\n}')
patch('Basic/Protection.cpp', protection)
print('Applied', len(p.MANIFEST), 'backed-up source patches')
