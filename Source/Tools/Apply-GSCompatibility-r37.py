from pathlib import Path
import importlib.util
import json
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec); spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r37'
p.patch('SigmaCore/File/Excel/MinExcel.h', lambda text: p.replace(text,
    '#include "../../String/StringFormat.h"', '#include "../../String/StringFormat.h"\n#include "../../String/StringUtil.h"'))
for path in ['RanLogic/Skill/GLSkillManExcel.cpp','RanLogic/Item/GLItemManExcel.cpp']:
    p.patch(path, lambda text: p.replace(text, '#include "../pch.h"',
        '#include "../pch.h"\n#include "../../EngineLib/GUInterface/GameTextControl.h"'))
for path in ['RanLogic/Quest/GLQuestManExcel.cpp','RanLogic/NpcTalk/NpcTalkManExcel.cpp']:
    p.patch(path, lambda text: p.replace(text, '#include "../pch.h"',
        '#include "../pch.h"\n#include "../RANPARAM.h"\n#include "../GLUseFeatures.h"'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
