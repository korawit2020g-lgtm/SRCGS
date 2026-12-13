"""Prepare a non-deleting layout change: x86 editors at root, native apps isolated."""
from pathlib import Path
from datetime import datetime
import hashlib, importlib.util, json

source = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
legacy = client/'Tools_x86/Legacy'
native = client/'Native_x64'
spec = importlib.util.spec_from_file_location('pe',source/'Tools/Audit-GSDirectXExecutables.py')
pe = importlib.util.module_from_spec(spec); spec.loader.exec_module(pe)
backup = client/'Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-x86-editing-root')
if native.exists(): raise SystemExit('Native_x64 already exists; inspect before preparing another layout change.')
names = ['ItemEdit','SkillEdit','MobNpcEdit','CharEdit','WorldEdit','QuestEdit',
         'NpcAction','GenItemTool','EffectTool','launcher']
move = []
copy = []
for path in sorted(client.iterdir()):
    if path.is_file() and path.suffix.lower() in {'.exe','.dll'}:
        info = pe.pe_info(path)
        if info['machine'] == '0x8664':
            move.append({'source':str(path),'destination':str(native/path.name),
                         'sha256':info['sha256'],'machine':'x64'})
for path in [legacy/(name+'.exe') for name in names]+sorted(legacy.glob('*.dll')):
    info = pe.pe_info(path)
    if info['machine'] != '0x14c': raise SystemExit('Non-x86 input: '+str(path))
    dest = client/path.name
    copy.append({'source':str(path),'destination':str(dest),'sha256':info['sha256'],
                 'previous_sha256':hashlib.sha256(dest.read_bytes()).hexdigest() if dest.exists() else None})
configuration = []
for path in sorted(client.iterdir()):
    if path.is_file() and path.suffix.lower() in {'.ini','.luc','.lua','.xml','.cfg','.manifest','.charclass','.set','.bin','.db3'}:
        configuration.append({'source':str(path),'destination':str(native/path.name),
                              'sha256':hashlib.sha256(path.read_bytes()).hexdigest()})
plan = {'created_at':datetime.now().isoformat(),'client':str(client),'native':str(native),
        'legacy_source':str(legacy),'backup':str(backup),'move_native':move,'copy_x86':copy,
        'configuration':configuration,'resource_directories':['Data','Textures','Sounds','avital'],
        'editors':names,'original_files_deleted':False}
path = source/'Tools/x86-editing-root-plan.json'
path.write_text(json.dumps(plan,indent=2),encoding='utf-8')
print('Prepared:',len(move),'native EXE/DLL moves;',len(copy),'x86 EXE/DLL placements')
print('Backup:',backup)
