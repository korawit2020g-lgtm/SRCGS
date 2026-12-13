"""Preserve set keys and replace ambiguous legacy function overload binding."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r22'

def patch(relative, transform):
    p.patch(relative, transform)
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')

patch('RanLogicClient/Char/GLCharacterEx.cpp', lambda text: p.replace(text,
    'STARGETIDREFCOUNTER& sTargetID = (*finditer);\n\t\t++sTargetID.nRefCount;',
    'STARGETIDREFCOUNTER updatedTarget(*finditer);\n\t\t++updatedTarget.nRefCount;\n\t\tm_setTAR_SELECTED.erase(finditer);\n\t\tm_setTAR_SELECTED.insert(updatedTarget);'))

def attendance(text):
    text = p.replace(text,
        'return boost::lambda::bind(&sc::string::format<UINT,UINT>, strFormat, \n        boost::lambda::bind( &TaskN::GetValue,     boost::lambda::_1 ),\n        boost::lambda::bind( &TaskN::GetValueBase, boost::lambda::_1 ) );',
        'return [strFormat](TaskN* task) {\n        return sc::string::format(strFormat, task->GetValue(), task->GetValueBase());\n    };')
    return p.replace(text, 'strExtension.begin(), std::toupper );',
                     'strExtension.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); } );')
patch('RanLogicClient/Attendance/GLAttendanceClientUI.cpp', attendance)
patch('=GoogleProtocolBuffer/src/google/protobuf/message.cc', lambda text:
      p.replace(text, '#include <stack>', '#include <stack>\n#include <istream>\n#include <ostream>'))
print('Applied', len(p.MANIFEST), 'backed-up source patches')
