"""Server dispatch declarations, const equality, and native IOCP output storage."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r11'

def patch(relative, transform):
    patcher.patch(relative, transform)
    (patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')

def dispatch(text):
    updated, count = re.subn(r'\(\s*(BOOL|void)\s*\)\s*(?=\(\s*\w+::\*Msgfunc)', r'\1 ', text)
    if count != 1:
        raise ValueError('Unexpected dispatch declaration')
    return updated

for name in ['LoginServer', 'MatchServer', 'InstanceServer']:
    patch('RanLogicServer/Server/' + name + '.h', dispatch)

patch('RanLogicServer/Period/GLAGPeriod.h', lambda text: patcher.replace(text,
      'bool operator == ( const SNONCONFRONT& sValue )',
      'bool operator == ( const SNONCONFRONT& sValue ) const'))

def completion(text):
    newline = '\r\n' if '\r\n' in text else '\n'
    text, count = re.subn(r'(\tDWORD\s+dwClient\s*=\s*-1;)',
                         r'\1' + newline + '\tULONG_PTR completionKey = 0;', text)
    if count != 1:
        raise ValueError('Unexpected worker client declaration')
    text, count = re.subn(r'\(\s*LPDWORD\s*\)\s*&dwClient', '&completionKey', text)
    if count != 1:
        raise ValueError('Unexpected completion key output')
    text, count = re.subn(r'(GetQueuedCompletionStatus\([^;]+;)',
                         r'\1' + newline +
                         '\t\t// Client IDs remain 32-bit; reject keys outside that range.' + newline +
                         '\t\tdwClient = completionKey > MAXDWORD ? MAXDWORD : static_cast<DWORD>(completionKey);', text)
    if count != 1:
        raise ValueError('Unexpected completion status call')
    return text

for name in ['AgentServerThread', 'AuthServerThread', 'SessionServerThread',
             'CacheServerEx', 'MatchServerEx', 'InstanceServerThread',
             'LoginServer', 's_CFieldServerThread']:
    patch('RanLogicServer/Server/' + name + '.cpp', completion)

for relative, expected in [
    ('CaptureTheFlag/CaptureTheFlag.cpp', 6),
    ('GuidanceClubBattle/GuidanceClubBattle.cpp', 5),
    ('CountryBattle/CountryBattle.cpp', 5),
]:
    def lua_result(text):
        # The result protocol stores ContentItemInt as int on both architectures.
        updated, count = re.subn(
            r'((?:AddContent\(\s*|RnCompetitionResultContentObj\(\s*))'
            r'(lua_tointeger\([^)]*\))', r'\1static_cast<int>(\2)', text)
        if count != expected:
            raise ValueError('Unexpected Lua result conversion count: ' + relative)
        return updated
    patch('RanLogicServer/InstanceSystem/Contents/' + relative, lua_result)

print('Applied', len(patcher.MANIFEST), 'backed-up source patches')
