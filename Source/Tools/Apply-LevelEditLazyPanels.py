"""Preserve quest selection and defer hidden requirement panels."""
from pathlib import Path
import hashlib
import json
import shutil

root = Path(__file__).resolve().parents[1]
report_path = root / 'Tools/leveledit-usability-source.json'
report = json.loads(report_path.read_text())
backup = Path(report['backup'])
replacements = {
    'LevelEdit/Dialogue/DlgQuest.cpp': [
        (b'#include "../../RanLogic/Quest/GLQuestMan.h"', b'#include "../../RanLogic/Quest/GLQuestMan.h"\r\n#include "../../RanLogic/GLogicDataMan.h"'),
        (b'\tGLQuestMan::MAPQUEST & mapQuest', b'\tif (!GLogicData::GetInstance().EnsureEditorData(EditorLoad::Quests))\r\n\t{\r\n\t\tEndDialog(IDCANCEL);\r\n\t\treturn FALSE;\r\n\t}\r\n\r\n\tGLQuestMan::MAPQUEST & mapQuest')],
    'LevelEdit/Edit/RequirePage.cpp': [
        (b'\tif (!m_bInit)\r\n        return;', b'\tif (!m_bInit || !IsWindowVisible())\r\n        return;'),
        (b'\t\tstrKey.Format("QN_%03d_%03d", pQuest->m_sNID.wMainID, pQuest->m_sNID.wSubID);',
         b'\t\tif (pQuest) strKey.Format("QN_%03d_%03d", pQuest->m_sNID.wMainID, pQuest->m_sNID.wSubID);')]
}
for relative, pairs in replacements.items():
    path = root / relative
    old = path.read_bytes()
    new = old
    for before, after in pairs:
        expected = 2 if b'strKey.Format' in before else 1
        if new.count(before) != expected:
            raise RuntimeError('Unexpected source: ' + relative)
        new = new.replace(before, after)
    target = backup / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists(): raise RuntimeError('Backup already exists')
    shutil.copy2(path, target)
    path.write_bytes(new)
    report['source_files'].append(dict(path=str(path), before_sha256=hashlib.sha256(old).hexdigest(), after_sha256=hashlib.sha256(new).hexdigest()))
report_path.write_text(json.dumps(report, indent=2), encoding='utf-8')
print('Updated two lazy selection panels; originals backed up.')
