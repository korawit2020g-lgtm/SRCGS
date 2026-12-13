"""Validate and back up nineteen x64 editor EXEs before replacing them."""
from pathlib import Path
from datetime import datetime
import ast
import hashlib
import json
import os
import re
import shutil
import struct
from PEImportSymbols import imports

root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
native = client/'Native_x64'
report = json.loads((root/'Tools/remaining-editor-usability-source.json').read_text())
logs = [root/'Tools/build-available-projects-16-6ec64c31a45c-Release-x64.log',root/'Tools/build-available-FileSystem-TextureTool-RanEditor-Release-x64.log']
for log,count in zip(logs,[16,3]):
    text = log.read_text(errors='replace')
    if len(re.findall(r'^\s*0 Error\(s\)\s*$',text,re.M)) != count or 'Build FAILED.' in text:
        raise SystemExit('Successful build required: '+str(log))

tree = ast.parse((root/'Tools/Apply-GSCharEditAnimationFont.py').read_text())
definitions = ast.Module(body=[n for n in tree.body if isinstance(n,(ast.Import,ast.ImportFrom,ast.FunctionDef))],type_ignores=[])
helpers = {}
exec(compile(definitions,'<resource reader functions>','exec'),helpers)
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
plan = []
for name in report['targets']:
    path = root/'_Bin/x64/Release'/(name+'.exe')
    machine,resources,_ = helpers['pe_contents'](path.read_bytes())
    if machine != 0x8664: raise SystemExit('Not x64: '+name)
    folder = root/report.get('source_folders',{}).get(name,name)
    ids = {}
    for header in folder.rglob('*.h'):
        if 'resource' in header.name.lower():
            ids.update({key.decode():int(number) for key,number in re.findall(rb'^#define\s+(\w+)\s+(\d+)\b',header.read_bytes(),re.M)})
    owned = set()
    for rc in folder.rglob('*.rc'):
        for token in re.findall(rb'^(\w+)\s+DIALOG(?:EX)?\b',rc.read_bytes(),re.M):
            if token.decode() in ids: owned.add(ids[token.decode()])
    fonts = 0
    for key,(_,template) in resources.items():
        if key[0] != 5 or key[1] not in owned: continue
        if struct.unpack_from('<H',template,2)[0] != 0xffff: continue
        try: start,end = helpers['font_location'](template)
        except ValueError: continue
        point,weight,italic,charset = struct.unpack_from('<HHBB',template,start)
        face = template[start+6:end-2].decode('utf-16le')
        if (point,weight,italic,face) != (8,400,0,'Tahoma'):
            raise SystemExit('Unexpected owned font: '+name+':'+str(key))
        fonts += 1
    if not fonts: raise SystemExit('No owned dialog fonts verified: '+name)
    symbols = imports(path)
    if 'd3dxof.dll' in symbols: raise SystemExit('Unexpected legacy DirectX dependency: '+name)
    dlls = []
    for dll_name in symbols:
        dll = native/dll_name
        if dll.exists():
            data = dll.read_bytes()
            pe = struct.unpack_from('<I',data,0x3c)[0]
            if struct.unpack_from('<H',data,pe+4)[0] != 0x8664:
                raise SystemExit('Wrong DLL architecture: '+name+':'+dll_name)
            dlls.append(dll_name)
        elif not dll_name.startswith(('api-ms-','ext-ms-')) and not (Path(os.environ['WINDIR'])/'System32'/dll_name).exists():
            raise SystemExit('Missing normal-import DLL: '+name+':'+dll_name)
    plan.append(dict(executable=name,source=str(path),destination=str(native/path.name),sha256=sha(path),dialogs_verified=fonts,local_dlls_x64=dlls))

for file,digest in report['before_hashes'].items():
    if sha(Path(file)) != digest: raise SystemExit('Deployed file changed since snapshot: '+file)
backup = client/'Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-remaining-editor-usability')
backup.mkdir(parents=True,exist_ok=False)
readme = client/'\u0e27\u0e34\u0e18\u0e35\u0e40\u0e1b\u0e34\u0e14\u0e40\u0e04\u0e23\u0e37\u0e48\u0e2d\u0e07\u0e21\u0e37\u0e2d.txt'
shutil.copy2(readme,backup/readme.name)
# Finish all preimage backups before the first EXE overwrite.
for row in plan:
    old = Path(row['destination'])
    shutil.copy2(old,backup/old.name)
copied = []
status = dict(updated_at=datetime.now().isoformat(),backup=str(backup),source_backup=report['backup'],
              planned=plan,copied=copied,files_deleted=False,gui_verified=False)
status_path = root/'Tools/remaining-editor-usability-status.json'
for row in plan:
    shutil.copy2(row['source'],row['destination'])
    if sha(Path(row['destination'])) != row['sha256']: raise SystemExit('Deployment hash mismatch')
    copied.append(row['executable'])
    status_path.write_text(json.dumps(status,indent=2),encoding='utf-8')
targets = {row['destination'].lower() for row in plan}
preserved = 0
for file,digest in report['before_hashes'].items():
    if file.lower() in targets: continue
    if sha(Path(file)) != digest: raise SystemExit('Other deployed file changed: '+file)
    preserved += 1
status.update(other_deployed_files_preserved=preserved,dialogs_verified=sum(x['dialogs_verified'] for x in plan),core_six_preserved=True)
status_path.write_text(json.dumps(status,indent=2),encoding='utf-8')
with readme.open('a',encoding='utf-8') as stream:
    stream.write('\nAdditional x64 editors updated: '+status['updated_at']+'\n'
                 'Tools: '+', '.join(copied)+'\n'
                 'Dialogs: Tahoma 8 regular. GMCharEdit loads character definitions; items/skills/quests load when requested.\n'
                 'RanOnlineEd and SpecialTool initialize common configuration and load selected editor data.\n'
                 'The core six EXEs and existing x86 tools/DLLs are unchanged. GUI editing/saving has not been tested.\n'
                 'Backup: '+str(backup)+'\n')
print('Deployed x64 tools:',len(copied),'; dialog resources checked:',status['dialogs_verified'])
print('Other deployed files preserved:',preserved,'; core six: unchanged')
print('Backup:',backup)
