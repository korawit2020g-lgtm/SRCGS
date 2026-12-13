from pathlib import Path
import importlib.util
import json
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec); spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r39'
p.patch('RanLogicClient/GLGaeaClientEx.cpp', lambda text: p.replace(text,
    '#include "./GLGaeaClient.h"', '#include "./GLGaeaClient.h"\n#include "./Land/GLLandManClient.h"\n#include "../RanLogic/GLogicDataMan.h"\n#include "../EngineLib/GUInterface/UITextControl.h"'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
