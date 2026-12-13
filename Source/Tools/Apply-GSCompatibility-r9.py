"""RanLogic API-sized results, CRT vararg layout, and explicit standard includes."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r9'


def patch(path, transform):
    patcher.patch(path, transform)
    (patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')


patch('RanLogic/Util/s_CClientConsoleMsg.cpp', lambda text: patcher.replace(text, 'DWORD dwRetCode;', 'DWORD_PTR dwRetCode;'))
patch('RanLogic/Crow/ItemGenType.h', lambda text: patcher.replace(text, '#pragma once', '#pragma once\n#include <functional>'))


def feature_case(text):
    if 'std::toupper' not in text:
        raise ValueError('Missing uppercase transforms')
    return text.replace('std::toupper', '[](unsigned char value) { return static_cast<char>(std::toupper(value)); }')


patch('RanLogic/GLUseFeatures.cpp', feature_case)


def descriptions(text):
    for type_name in ['T', 'int', 'double']:
        old = 'Offset + sizeof(' + type_name + ')/sizeof(void'
        if old not in text:
            raise ValueError('Missing argument stride ' + type_name)
        # x64 va_list stores each promoted argument in a complete 8-byte slot.
        text = text.replace(old, 'Offset + (sizeof(' + type_name + ') + sizeof(void*) - 1)/sizeof(void')
    text = patcher.replace(text, 'void*  VarList[1024];', 'void*  VarList[1024] = {};')
    return patcher.replace(text, 'va_start(arg_ptr, *(VarList-1));',
                          '#ifdef _M_X64\n\t\targ_ptr = reinterpret_cast<va_list>(VarList);\n#else\n\t\tva_start(arg_ptr, *(VarList-1));\n#endif')


patch('RanLogic/Skill/GLSkill.cpp', descriptions)
print('Patched RanLogic compatibility files:', len(patcher.MANIFEST))
