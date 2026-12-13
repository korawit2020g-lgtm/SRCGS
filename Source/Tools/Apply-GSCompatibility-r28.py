"""Preserve pointer-sized UI data in native x64 tool builds."""
from pathlib import Path
import importlib.util
import json
import re
import hashlib

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r28'
original_patch = p.patch
def resume_patch(relative, transform):
    backup = p.BACKUP / relative
    if not backup.exists():
        original_patch(relative, transform)
    else:
        original = backup.read_bytes()
        bom = original[:2] if original[:2] in {b'\xff\xfe', b'\xfe\xff'} else b''
        encoding = ('utf-16-le' if bom == b'\xff\xfe' else 'utf-16-be') if bom else 'latin1'
        expected = bom + transform(original[len(bom):].decode(encoding)).encode(encoding)
        if (root / relative).read_bytes() != expected:
            raise ValueError('Previously applied patch differs: ' + relative)
        p.MANIFEST.append({'file': relative, 'before': hashlib.sha256(original).hexdigest(),
                           'after': hashlib.sha256(expected).hexdigest(), 'backup': str(backup.relative_to(root))})
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
p.patch = resume_patch

def substitutions(pairs):
    def transform(text):
        for old, new, count in pairs:
            if text.count(old) != count:
                raise ValueError('Unexpected occurrence count: ' + old)
            text = text.replace(old, new)
        return text
    return transform

def group_page(text):
    for name, count in [('dwTreeCurData', 4), ('dwData', 6)]:
        text, actual = re.subn(r'\bDWORD(\s+)' + name + r'\b', r'DWORD_PTR\1' + name, text)
        if actual != count:
            raise ValueError('Unexpected tree data declaration count')
    text, actual = re.subn(r'\(DWORD\)(\s*)(TVI_ROOT|pEffSCur|pEffProp|pParentProp)\b', r'(DWORD_PTR)\1\2', text)
    if actual != 12:
        raise ValueError('Unexpected tree pointer cast count: ' + str(actual))
    return text

p.patch('EffectTool/Properties/EffGroupPage.cpp', group_page)
for path in ['EffectTool/Dialog/EffEditBar.h', 'EffectTool/Dialog/EffEditBar.cpp']:
    p.patch(path, substitutions([('SelectEffProp ( DWORD dwProp )', 'SelectEffProp ( DWORD_PTR dwProp )', 1)]))
p.patch('EffectTool/Dialog/EffLiftTimeBar.cpp', substitutions([('(DWORD) pCurProp', '(DWORD_PTR) pCurProp', 1)]))
p.patch('EffectTool/Static/StProg.h', substitutions([
    ('DWORD\tIndexID;', 'DWORD_PTR\tIndexID;', 1),
    ('ActiveLine ( DWORD nIndex )', 'ActiveLine ( DWORD_PTR nIndex )', 1)]))
p.patch('EffectTool/Static/StProg.cpp', substitutions([('ActiveLine ( DWORD nIndex )', 'ActiveLine ( DWORD_PTR nIndex )', 1)]))
p.patch('MfcExLib/ExLibs/DxControlFunc.h', substitutions([('DWORD ItemData', 'DWORD_PTR ItemData', 1)]))
p.patch('MfcExLib/ExLibs/DxControlFunc.cpp', substitutions([
    ('DWORD dwItemData', 'DWORD_PTR dwItemData', 2),
    ('DWORD dwCurData = (DWORD) TreeCtrl.GetItemData', 'DWORD_PTR dwCurData = TreeCtrl.GetItemData', 1)]))

def shell_result(text):
    text = substitutions([
        ('int RetExcute = 0;', 'INT_PTR RetExcute = 0;', 1),
        ('RetExcute = (int) ShellExecute', 'RetExcute = (INT_PTR) ShellExecute', 2)])(text)
    text, count = re.subn(r'(?m)^(\s*)RetExcute,', r'\1static_cast<int>(RetExcute),', text)
    if count != 2:
        raise ValueError('Unexpected error format argument count')
    return text
p.patch('AutoPatchMan/AutoPatchManButtonMsg.cpp', shell_result)
p.patch('AutoPatchMan/HyperLink.cpp', substitutions([
    ('int result = (int)GotoURL', 'INT_PTR result = (INT_PTR)GotoURL', 1),
    ('ReportError(result);', 'ReportError(static_cast<int>(result));', 1),
    ('(UINT)result <= HINSTANCE_ERROR', 'reinterpret_cast<INT_PTR>(result) <= HINSTANCE_ERROR', 1),
    ('(HINSTANCE) WinExec(T2A(key),showcmd)', 'reinterpret_cast<HINSTANCE>(static_cast<UINT_PTR>(WinExec(T2A(key),showcmd)))', 1)]))
p.patch('AutoPatchMan/SkinProgress.cpp', substitutions([
    ('SetTimer((UINT) this,', 'SetTimer(reinterpret_cast<UINT_PTR>(this),', 1),
    ('KillTimer((UINT) this)', 'KillTimer(reinterpret_cast<UINT_PTR>(this))', 1),
    ('nIDEvent == (UINT) this', 'nIDEvent == reinterpret_cast<UINT_PTR>(this)', 1)]))
p.patch('AutoPatchMan/BtnST.h', substitutions([
    ('(HICON)(0xffffffff - 1L)', '((HICON)(INT_PTR)-2)', 1),
    ('(HICON)(0xffffffff - 2L)', '((HICON)(INT_PTR)-3)', 1)]))
p.patch('AutoPatchMan/BtnST.cpp', substitutions([
    ('case (int)BTNST_AUTO_GRAY:', 'case -2:', 4),
    ('case (int)BTNST_AUTO_DARKER:', 'case -3:', 4),
    ('switch ((int)hIconOut)', 'switch (reinterpret_cast<INT_PTR>(hIconOut))', 1),
    ('switch ((int)hBitmapOut)', 'switch (reinterpret_cast<INT_PTR>(hBitmapOut))', 1)]))
p.patch('NpcAction/ActionPage/NpcActionCondition.cpp', lambda text: p.replace(text,
    'int nIndex = (int)pListCtrl->GetFirstSelectedItemPosition() - 1;',
    'POSITION selected = pListCtrl->GetFirstSelectedItemPosition();\n\tint nIndex = selected ? pListCtrl->GetNextSelectedItem(selected) : -1;'))
talk = list((root / 'NpcAction').rglob('TalkPage.cpp'))
if len(talk) != 1:
    raise ValueError('Expected one NpcAction TalkPage.cpp')
p.patch(talk[0].relative_to(root).as_posix(), lambda text: p.replace(text,
    'int nIndex = (int)m_ctrTradeItem.GetFirstSelectedItemPosition() -1;',
    'POSITION selected = m_ctrTradeItem.GetFirstSelectedItemPosition();\n\tint nIndex = selected ? m_ctrTradeItem.GetNextSelectedItem(selected) : -1;'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
