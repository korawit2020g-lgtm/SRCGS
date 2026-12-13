"""Resolve remaining overload binding and use Windows 64-bit FLAC file offsets."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r23'

def patch(relative, transform):
    p.patch(relative, transform)
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')

patch('RanLogicClient/Attendance/GLAttendanceClientUI.cpp', lambda text: p.replace(text,
    'return boost::lambda::bind(funcStr1, boost::lambda::_1)\n           + boost::lambda::bind( &sc::string::unicodeToAnsi, boost::lambda::bind(funcWStr2, boost::lambda::_1) );',
    'return [funcStr1, funcWStr2](TaskN* task) {\n        return funcStr1(task) + sc::string::unicodeToAnsi(funcWStr2(task));\n    };'))

def flac(text):
    old = '#if defined _MSC_VER || defined __BORLANDC__ || defined __MINGW32__\n#if _MSC_VER <= 1600 || defined __BORLANDC__ /* @@@ [2G limit] */\n#define fseeko fseek\n#define ftello ftell\n#endif\n#endif'
    new = '#if defined(_MSC_VER)\ntypedef __int64 FLAC__file_offset_t;\n#define fseeko _fseeki64\n#define ftello _ftelli64\n#else\ntypedef off_t FLAC__file_offset_t;\n#if defined(__BORLANDC__)\n#define fseeko fseek\n#define ftello ftell\n#endif\n#endif'
    # Substitute uses after the platform block while keeping the non-Windows typedef.
    end = text.index('#include "FLAC/assert.h"')
    suffix = re.sub(r'\boff_t\b', 'FLAC__file_offset_t', text[end:])
    return p.replace(text[:end], old, new) + suffix

for file in ['stream_decoder.c', 'stream_encoder.c', 'metadata_iterators.c']:
    patch('ThirdParty/libFLAC/' + file, flac)
print('Applied', len(p.MANIFEST), 'backed-up source patches')
