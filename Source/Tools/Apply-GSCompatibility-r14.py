"""Disambiguate the DirectShow clock's local scheduler header from Windows SDK."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
backup = root / 'Tools/Backups/20261004-compiler-compatibility-r14'
patcher.BACKUP = backup / 'Source'

patcher.patch('../RanThirdParty/WindowsSDK_v6.1/DirectShow/BaseClasses/refclock.h',
              lambda text: patcher.replace(text, '#include <Schedule.h>', '#include "schedule.h"'))
(backup / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(patcher.MANIFEST), 'backed-up source patches')
