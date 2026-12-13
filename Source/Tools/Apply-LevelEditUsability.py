"""Back up and opt LevelEdit into lazy editor data and regular dialog fonts."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil

root = Path(__file__).resolve().parents[1]
backup = root / 'Tools/Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-leveledit-usability')
changes = {}

def edit(relative, replacements):
    path = root / relative
    old = path.read_bytes()
    new = old
    for before, after in replacements:
        before, after = before.encode('ascii'), after.encode('ascii')
        if new.count(before) != 1:
            raise RuntimeError('Unexpected source: ' + relative)
        new = new.replace(before, after, 1)
    changes[path] = (old, new)

edit('RanLogic/EditorLoadProfile.h', [
    ('GenItemTool, QuestEdit, NpcAction };', 'GenItemTool, QuestEdit, NpcAction, LevelEdit };')])
edit('RanLogic/GLogicDataMan.cpp', [
    ('profile > EditorLoad::NpcAction', 'profile > EditorLoad::LevelEdit'),
    ('        if (!EnsureEditorData(primary, PercentCallbackFunc)) return E_FAIL;',
     '        // LevelEdit requests items, skills and crows only when their panels/map need them.\r\n'
     '        if (profile != EditorLoad::LevelEdit && !EnsureEditorData(primary, PercentCallbackFunc)) return E_FAIL;')])
edit('LevelEdit/LevelEditViewD3d.cpp', [
    ('    GMTOOL::Create(pFrame->m_szAppPath, pPath, pApp->GetServiceProvider(), NULL,\r\n'
     '        boost::bind(&CSplashFactory::DisplayMessage, &factory, _1),\r\n'
     '        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1));',
     '    HRESULT logicResult = GMTOOL::Create(pFrame->m_szAppPath, pPath, pApp->GetServiceProvider(), NULL,\r\n'
     '        boost::bind(&CSplashFactory::DisplayMessage, &factory, _1),\r\n'
     '        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1), EditorLoad::LevelEdit);\r\n'
     '    if (FAILED(logicResult))\r\n'
     '    {\r\n'
     '        factory.Close();\r\n'
     '        return logicResult;\r\n'
     '    }')])
for name in ['ItemTreePage', 'SkillTreePage', 'CrowTree']:
    edit('LevelEdit/Edit/' + name + '.cpp', [
        ('\tm_bDlgInit = TRUE;\r\n\tUpdateTreeItem ();',
         '\tm_bDlgInit = TRUE;\r\n\t// OnShowWindow populates this selector when it is actually opened.')])

path = root / 'LevelEdit/LevelEdit.rc'
old = path.read_bytes()
lines = old.splitlines(keepends=True)
extended = True
font_count = 0
for i, line in enumerate(lines):
    declaration = re.match(rb'^\w+\s+DIALOG(EX)?\b', line)
    if declaration:
        extended = bool(declaration[1])
    if line.startswith(b'FONT '):
        ending = b'\r\n' if line.endswith(b'\r\n') else b'\n'
        lines[i] = (b'FONT 8, "Tahoma", 400, 0, 0x1' if extended else b'FONT 8, "Tahoma"') + ending
        font_count += 1
changes[path] = (old, b''.join(lines))

backup.mkdir(parents=True, exist_ok=False)
records = []
for path, (old, new) in changes.items():
    dest = backup / path.relative_to(root)
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, dest)
    records.append(dict(path=str(path), before_sha256=hashlib.sha256(old).hexdigest(), after_sha256=hashlib.sha256(new).hexdigest()))
for path, (_, new) in changes.items():
    path.write_bytes(new)
native = Path(r'D:\srcgs\Client EP9\Native_x64')
snapshot = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in native.iterdir() if p.suffix.lower() in ('.exe', '.dll')}
report = dict(backup=str(backup), source_files=records, dialog_font_count=font_count, native_before=snapshot, deleted_files=False)
(root / 'Tools/leveledit-usability-source.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print('Updated', len(records), 'source files;', font_count, 'fonts; backup:', backup)
