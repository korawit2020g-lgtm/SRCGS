"""Back up and fix deployed native editor loading and dialog fonts."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil

root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
backup = root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-remaining-editor-usability')
changes = {}

def edit(relative, pairs):
    path = root/relative
    old = path.read_bytes()
    new = old
    for before, after in pairs:
        before, after = before.encode('ascii'), after.encode('ascii')
        if new.count(before) != 1: raise RuntimeError('Unexpected source: '+relative+': '+repr(before[:70]))
        new = new.replace(before,after,1)
    changes[path] = (old,new)

edit('RanLogic/EditorLoadProfile.h', [
    ('NpcAction, LevelEdit };','NpcAction, LevelEdit, Deferred, GMCharEdit };'),
    ('Crows = 4, Quests = 16','Crows = 4, CharacterDefinitions = 8, Quests = 16')])
edit('RanLogic/GLogicDataMan.cpp', [
    ('data != EditorLoad::Quests && data != EditorLoad::NpcTalk)',
     'data != EditorLoad::Quests && data != EditorLoad::NpcTalk && data != EditorLoad::CharacterDefinitions)'),
    ('    if (data == EditorLoad::Quests)\r\n    {',
     '    if (data == EditorLoad::CharacterDefinitions)\r\n    {\r\n'
     '        label = "Character definitions";\r\n'
     '        if (message) message(m_pLogicFile->GetDefaultCharClassFileName());\r\n'
     '        if (!GLCONST_CHAR::LOADFILE(m_pLogicFile->GetDefaultCharClassFileName(), TRUE)) result = E_FAIL;\r\n'
     '    }\r\n    else if (data == EditorLoad::Quests)\r\n    {'),
    ('profile > EditorLoad::LevelEdit','profile > EditorLoad::GMCharEdit'),
    ('        if (profile == EditorLoad::NpcAction) primary = EditorLoad::NpcTalk;',
     '        if (profile == EditorLoad::NpcAction) primary = EditorLoad::NpcTalk;\r\n'
     '        if (profile == EditorLoad::GMCharEdit) primary = EditorLoad::CharacterDefinitions;'),
    ('if (profile != EditorLoad::LevelEdit && !EnsureEditorData(primary, PercentCallbackFunc))',
     'if (profile != EditorLoad::LevelEdit && profile != EditorLoad::Deferred && !EnsureEditorData(primary, PercentCallbackFunc))')])
edit('GMCharEdit/MainFrm.cpp', [
    ('\t\tGMTOOL::Create(m_szAppPath, pApp->GetSubPath(), pApp->GetServiceProvider());',
     '\t\tif (FAILED(GMTOOL::Create(m_szAppPath, pApp->GetSubPath(), pApp->GetServiceProvider(),\r\n'
     '\t\t\tNULL, boost::function<void (std::string)>(), boost::function<void (unsigned int)>(), EditorLoad::GMCharEdit)))\r\n'
     '\t\t\treturn -1;')])
edit('GMCharEdit/SubDialogs/DlgQuestAdd.cpp', [
    ('#include "../../RanLogic/Quest/GLQuestMan.h"', '#include "../../RanLogic/Quest/GLQuestMan.h"\r\n#include "../../RanLogic/GLogicDataMan.h"'),
    ('    GLQuestMan::MAPQUEST pQuestMap', '    if (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Quests)) return;\r\n    GLQuestMan::MAPQUEST pQuestMap')])
for relative, app_path in [('RanOnlineEd/RanOnlineEdMainFrm.cpp','AppPath.c_str()'),('SpecialTool/SpecialToolDlg.cpp','m_szAppPath')]:
    edit(relative, [
        ('    GMTOOL::Create('+app_path+', pApp->GetSubPath(), pApp->GetServiceProvider(), NULL,\r\n'
         '        boost::bind(&CSplashFactory::DisplayMessage, &factory, _1),\r\n'
         '        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1));',
         '    if (FAILED(GMTOOL::Create('+app_path+', pApp->GetSubPath(), pApp->GetServiceProvider(), NULL,\r\n'
         '        boost::bind(&CSplashFactory::DisplayMessage, &factory, _1),\r\n'
         '        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1), EditorLoad::Deferred)))\r\n'
         '    {\r\n        factory.Close();\r\n'
         + ('        EndDialog(IDCANCEL);\r\n' if relative.startswith('SpecialTool/') else '')
         + '        return FALSE;\r\n    }')])
edit('SpecialTool/ItemMixPage/ItemMixPage.cpp', [
    ('void CItemMixPage::Init()\r\n{',
     'void CItemMixPage::Init()\r\n{\r\n\tif (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::CharacterDefinitions)) return;')])

# Owner-drawn result rows should use the dialog font, too.
for relative in ['CompareTool/CompareToolDlg.cpp','DataCheckTool/DataCheckToolDlg.cpp']:
    path = root/relative
    old = path.read_bytes()
    pattern = rb'\tCFont fontMain, fontSub;\r\n.*?fontSub\.CreateFont\(.*?\);'
    new, count = re.subn(pattern,
        b'\tCFont fontMain, fontSub;\r\n\tLOGFONT rowFont = {0};\r\n'
        b'\tGetFont()->GetLogFont(&rowFont);\r\n\trowFont.lfWeight = FW_NORMAL;\r\n'
        b'\tfontMain.CreateFontIndirect(&rowFont);\r\n\tfontSub.CreateFontIndirect(&rowFont);',old,flags=re.S)
    if count != 1: raise RuntimeError('Unexpected owner-draw font: '+relative)
    changes[path] = (old,new)

inventory = json.loads((root/'Tools/editor-usability-inventory.json').read_text())
targets = [row['name'] for row in inventory if row['nonstandard']]
counts = {}
for name in targets:
    for path in (root/name).rglob('*.rc'):
        old = path.read_bytes()
        lines = old.splitlines(keepends=True)
        extended = True
        count = 0
        for i,line in enumerate(lines):
            decl = re.match(rb'^\w+\s+DIALOG(EX)?\b',line)
            if decl: extended = bool(decl[1])
            if line.startswith(b'FONT '):
                lines[i] = (b'FONT 8, "Tahoma", 400, 0, 0x1' if extended else b'FONT 8, "Tahoma"') + (b'\r\n' if line.endswith(b'\r\n') else b'\n')
                count += 1
        if count:
            changes[path] = (old,b''.join(lines))
            counts[str(path.relative_to(root))] = count

backup.mkdir(parents=True,exist_ok=False)
records = []
for path,(old,new) in changes.items():
    dest = backup/path.relative_to(root)
    dest.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(path,dest)
    records.append(dict(path=str(path),before_sha256=hashlib.sha256(old).hexdigest(),after_sha256=hashlib.sha256(new).hexdigest()))
for path,(_,new) in changes.items(): path.write_bytes(new)
snapshots = {str(p):hashlib.sha256(p.read_bytes()).hexdigest() for folder in [client,client/'Native_x64',client/'Tools_x86/VS2026'] for p in folder.iterdir() if p.suffix.lower() in ('.exe','.dll')}
report = dict(backup=str(backup),targets=targets,source_files=records,font_counts=counts,before_hashes=snapshots,files_deleted=False)
(root/'Tools/remaining-editor-usability-source.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Native targets:', ';'.join(targets))
print('Source files:',len(records),'; fonts:',sum(counts.values()),'; backup:',backup)
