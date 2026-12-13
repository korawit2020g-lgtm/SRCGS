"""Complete tool ODBC length ports and missing standard-library includes."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r19'

def patch(relative, transform):
    p.patch(relative, transform)
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')

for relative in ['VersionManager/c_COdbcManager.h', 'VersionManager/IVersionManDb.h']:
    patch(relative, lambda text: '#include <string>' + ('\r\n' if '\r\n' in text else '\n') + text)
patch('VersionManager/CConsoleMessage.cpp',
      lambda text: p.replace(text, 'DWORD dwRetCode = 0;', 'DWORD_PTR dwRetCode = 0;'))
patch('CommentTool/CommentToolDlgFileLoad.cpp',
      lambda text: '#include <memory>' + ('\r\n' if '\r\n' in text else '\n') + text)
patch('SoundSourceManager/SoundSourceManagerDoc.cpp',
      lambda text: p.replace(text, '#include <d3d8types.h>', '#include <d3d9types.h>'))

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
for relative in ['VersionManager/c_COdbcManager.cpp', 'MoneyManager/COdbcManager.cpp',
                 'RanStatistics/RanStatisticsCore/ODBC/ODBCManager_QueryProcess.cpp']:
    patch(relative, odbc)
print('Applied', len(p.MANIFEST), 'backed-up source patches')
