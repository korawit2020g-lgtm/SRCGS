from pathlib import Path
import importlib.util
import json
import re
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec); spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r40'
moves = {
 'RanLogic/GLogicDataMan.cpp': [
  ('void GLogicData::SaveQuestDataSimple(', 'RanLogic/Quest/GLQuestManExcel.cpp'),
  ('void GLogicData::SaveItemDataSimple(', 'RanLogic/Item/GLItemManExcel.cpp'),
  ('void GLogicData::SaveSkillDataSimple(', 'RanLogic/Skill/GLSkillManExcel.cpp'),
  ('void GLogicData::SaveCrowDataSimple(', 'RanLogic/Crow/GLCrowDataManExcel.cpp'),
  ('bool GLogicData::SaveNpcTalkExcel(', 'RanLogic/NpcTalk/NpcTalkManExcel.cpp')],
 'RanLogic/Character/GLCharDefine.cpp': [
  ('void SaveEmCharClassExcel(', 'RanLogic/NpcTalk/NpcTalkConditionExcel.cpp'),
  ('void SaveEmSchoolFlagExcel(', 'RanLogic/NpcTalk/NpcTalkConditionExcel.cpp')],
 'RanLogic/NpcTalk/NpcTalkCondition.cpp': [
  ('void SaveEmConditionSignExcel(', 'RanLogic/NpcTalk/NpcTalkConditionExcel.cpp')]
}
additions = {}
for filename, entries in moves.items():
    def isolate(text):
        for marker, destination in entries:
            start = text.index(marker)
            finish = re.search(r'^}\r?$', text[start:], re.M)
            assert finish, marker
            end = start + finish.end()
            body = text[start:end]
            additions.setdefault(destination, []).append(body)
            text = text[:start] + '#ifndef _WIN64\n' + body + '\n#endif // x64 definition is in the existing Excel archive member.\n' + text[end:]
        return text
    p.patch(filename, isolate)
for filename, bodies in additions.items():
    def append(text):
        header = '#include "../GLogicDataMan.h"\n' if 'NpcTalkConditionExcel.cpp' not in filename else '#include "../Character/GLCharDefine.h"\n'
        text = p.replace(text, '#include "../pch.h"', '#include "../pch.h"\n' + header.rstrip())
        return text + '\n#ifdef _WIN64\n// Original Excel forwarding/enum exports, isolated from gameplay unity objects.\n' + '\n\n'.join(bodies) + '\n#endif\n'
    p.patch(filename, append)
p.patch('RanLogic/NpcTalk/UnityBuildRanLogicNpcTalk.cpp', lambda text: p.replace(text,
    '#include "NpcTalkExcelReader.cpp"', '#ifndef _WIN64\n#include "NpcTalkExcelReader.cpp"\n#endif // Separate x64 Excel reader archive member.'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
