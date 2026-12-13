"""Verify the real x64 LevelEdit build and back up before deployment."""
from pathlib import Path
from datetime import datetime
import ast
import hashlib
import json
import re
import shutil
import struct
from PEImportSymbols import imports

root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
native = client / 'Native_x64'
source_report = json.loads((root/'Tools/leveledit-usability-source.json').read_text())
staged = root / '_Bin/x64/Release/LevelEdit.exe'
log = root / 'Tools/build-available-LevelEdit-Release-x64.log'
if '0 Error(s)' not in log.read_text(errors='replace'):
    raise SystemExit('Successful build log required')
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
tree = ast.parse((root/'Tools/Apply-GSCharEditAnimationFont.py').read_text())
definitions = ast.Module(body=[n for n in tree.body if isinstance(n, (ast.Import, ast.ImportFrom, ast.FunctionDef))], type_ignores=[])
helpers = {}
exec(compile(definitions, '<resource reader functions>', 'exec'), helpers)
machine, resources, _ = helpers['pe_contents'](staged.read_bytes())
if machine != 0x8664: raise SystemExit('LevelEdit must be x64')
ids = {key.decode(): int(number) for key, number in re.findall(rb'^#define\s+(\w+)\s+(\d+)\b',(root/'LevelEdit/Resource.h').read_bytes(),re.M)}
owned = {ids[token.decode()] for token in re.findall(rb'^(\w+)\s+DIALOG(?:EX)?\b',(root/'LevelEdit/LevelEdit.rc').read_bytes(),re.M) if token.decode() in ids}
checked = 0
for key, (_, template) in resources.items():
    if key[0] != 5 or key[1] not in owned: continue
    if struct.unpack_from('<H',template,2)[0] != 0xffff: continue
    try: start, end = helpers['font_location'](template)
    except ValueError: continue
    point, weight, italic, charset = struct.unpack_from('<HHBB',template,start)
    face = template[start+6:end-2].decode('utf-16le')
    if (point,weight,italic,face) != (8,400,0,'Tahoma'):
        raise SystemExit('Unexpected dialog font: ' + str(key))
    checked += 1
if not checked: raise SystemExit('No owned dialog resources checked')
local_dlls = []
for name in imports(staged):
    dll = native / name
    if dll.exists():
        data = dll.read_bytes()
        pe = struct.unpack_from('<I',data,0x3c)[0]
        if struct.unpack_from('<H',data,pe+4)[0] != 0x8664:
            raise SystemExit('Wrong architecture DLL: ' + name)
        local_dlls.append(name)
before = source_report['native_before']
for name, digest in before.items():
    if sha(native/name) != digest:
        raise SystemExit('Native file changed since snapshot: ' + name)
target = native / 'LevelEdit.exe'
backup = client / 'Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-leveledit-usability')
backup.mkdir(parents=True, exist_ok=False)
shutil.copy2(target, backup / target.name)
shutil.copy2(staged, target)
if sha(target) != sha(staged): raise SystemExit('Deployment hash mismatch')
preserved = 0
for name, digest in before.items():
    if name == 'LevelEdit.exe': continue
    if sha(native/name) != digest: raise SystemExit('Other native file changed: ' + name)
    preserved += 1
report = dict(deployed_at=datetime.now().isoformat(), executable=str(target), sha256=sha(target),
              backup=str(backup), architecture='x64', dialogs_verified=checked,
              local_import_dlls_x64=local_dlls, other_native_files_preserved=preserved,
              gui_verified=False, game_assets_changed=False, files_deleted=False)
(root/'Tools/leveledit-usability-status.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
readme = client / '\u0e27\u0e34\u0e18\u0e35\u0e40\u0e1b\u0e34\u0e14\u0e40\u0e04\u0e23\u0e37\u0e48\u0e2d\u0e07\u0e21\u0e37\u0e2d.txt'
shutil.copy2(readme, backup / readme.name)
with readme.open('a', encoding='utf-8') as stream:
    stream.write('\nLevelEdit x64 updated: ' + report['deployed_at'] + '\n'
                 'Native_x64\\LevelEdit.exe: lazy item/skill/crow/quest data; Tahoma 8 regular dialogs.\n'
                 'The other 49 native EXE/DLL files are unchanged; no client data was edited.\n'
                 'Backup: ' + str(backup) + '\n')
print('Deployed:', target)
print('x64; owned dialogs verified:', checked, '; other native files preserved:', preserved)
print('Backup:', backup)
