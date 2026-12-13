"""Use native COM/shell handles and unambiguous registry value conversions."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r21'
def patch(relative, transform):
    p.patch(relative, transform)
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')

def launcher(text):
    text = p.replace(text, 'HWND hWnd = NULL;\n\t\tm_pIWeb->get_HWND( (long*) &hWnd );',
                     'SHANDLE_PTR windowHandle = 0;\n\t\tm_pIWeb->get_HWND(&windowHandle);\n\t\tHWND hWnd = reinterpret_cast<HWND>(windowHandle);')
    return re.sub(r'int result = \(int\)(ShellExecute\([^\n;]*\));',
                  r'INT_PTR result = reinterpret_cast<INT_PTR>(\1);', text)
patch('MinWebLauncher/MinWebLauncherCtrl.cpp', launcher)

def registry(text):
    text = p.replace(text, 'operator LPCRECT() { return (LPCRECT)(CRect)*this; }',
                     'operator LPCRECT() { this->operator CRect(); return &m_value; }')
    text = p.replace(text, 'operator LPRECT() { return (LPRECT)(CRect)*this; }',
                     'operator LPRECT() { this->operator CRect(); return &m_value; }')
    return text.replace('(CRect)*this', 'this->operator CRect()').replace('(stdstring)*this', 'this->operator stdstring()')
patch('MinWebLauncher/Registry.h', registry)

def installer(text):
    text = text.replace('FOLDERID_LocalAppDataLow', 'GS_FOLDERID_LocalAppDataLow')
    return re.sub(r'int result = \(int\)(ShellExecute\([^\n;]*\));',
                  r'INT_PTR result = reinterpret_cast<INT_PTR>(\1);', text)
patch('RanOnlienInstaller/RanOnlienInstallerDlg.cpp', installer)
print('Applied', len(p.MANIFEST), 'backed-up source patches')
