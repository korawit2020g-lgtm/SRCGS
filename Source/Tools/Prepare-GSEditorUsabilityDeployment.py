"""Prepare a backed up deployment of current x86 editors; never delete files."""
from pathlib import Path
from datetime import datetime
import importlib.util
import hashlib
import json
import re
from PEImportSymbols import imports, exports

root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
spec = importlib.util.spec_from_file_location('pe', root/'Tools/Audit-GSDirectXExecutables.py')
pe = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pe)
names = ['ItemEdit','SkillEdit','MobNpcEdit','GenItemTool','QuestEdit','NpcAction',
         'CharEdit','WorldEdit','EffectTool','launcher','XmlConvert']
logs = [root/'Tools/build-tools-x86-ItemEdit-SkillEdit-MobNpcEdit-GenItemTool-QuestEdit-NpcAction-CharEdit-WorldEdit-EffectTool-AutoPatchMan.log',
        root/'Tools/build-tools-x86-XmlConvert.log']
for log, successes in zip(logs, [10, 1]):
    text = log.read_text(encoding='utf-8-sig', errors='replace')
    if text.count('Build succeeded.') != successes or 'Build FAILED.' in text or re.search(r':\s+(?:fatal )?error (?:[A-Z]+\d+|:)',text):
        raise SystemExit('Build not complete/successful: ' + str(log))

source_report = json.loads((root/'Tools/editor-usability-source.json').read_text())
last_common_edit = max(Path(row['path']).stat().st_mtime for row in source_report['source_files']
                       if '/RanLogic/' in row['path'].replace('\\','/') or '/SigmaCore/' in row['path'].replace('\\','/')
                       or '/MfcExLib/' in row['path'].replace('\\','/'))
copies = []
def add(source, destination, require_fresh=False):
    info = pe.pe_info(source)
    if info['machine'] != '0x14c': raise SystemExit('Input is not x86: ' + str(source))
    if require_fresh and source.stat().st_mtime < last_common_edit:
        raise SystemExit('Output is older than edited shared sources: ' + str(source))
    copies.append(dict(source=str(source), destination=str(destination), sha256=info['sha256']))
for name in names:
    source = root/'_Bin/x86/Release'/(name+'.exe')
    excel = imports(source).get('libxl.dll', [])
    if excel and ('xlCreateBookCA' not in excel or 'xlCreateBookA' in excel or 'xlCreateBookW' in excel):
        raise SystemExit('Output still uses incompatible C++ Excel interface: ' + str(source))
    if set(excel) - exports(client/'libxl.dll'):
        raise SystemExit('LibXL C API exports do not match: ' + str(source))
    add(source, client/source.name, True)
    add(source, client/'Tools_x86/VS2026'/source.name, True)
# The VS2026 folder has the matching supplied VC runtime. Prefer newly built
# output DLLs where available, and retain the genuine existing LibXL 3.3.1 DLL.
dlls = {p.name.lower():p for p in (client/'Tools_x86/VS2026').glob('*.dll')}
dlls.update({p.name.lower():p for p in (root/'_Bin/x86/Release').glob('*.dll') if p.name.lower() != 'bugtrap-x64.dll'})
dlls['libxl.dll'] = client/'libxl.dll'
for source in dlls.values():
    add(source, client/source.name)
    add(source, client/'Tools_x86/VS2026'/source.name)

old_names = ['launcher4d.exe','RanOnline.exe','RanOnlineGS.exe','RanOnlineInstallerD.exe','VerManD.exe']
legacy = client/'LegacyPrograms_x86'
if legacy.exists(): raise SystemExit('LegacyPrograms_x86 already exists; inspect before another deployment.')
moves = []
for name in old_names:
    path = client/name
    if path.exists():
        info = pe.pe_info(path)
        if info['machine'] != '0x14c': raise SystemExit('Do not relocate native EXE: '+str(path))
        moves.append(dict(source=str(path), destination=str(legacy/name), sha256=info['sha256']))
legacy_dlls = []
for path in client.glob('*.dll'):
    if pe.pe_info(path)['machine'] == '0x14c':
        legacy_dlls.append(dict(source=str(path), destination=str(legacy/path.name), sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
configs = [dict(source=str(p), destination=str(legacy/p.name)) for p in client.iterdir()
           if p.is_file() and p.suffix.lower() in {'.ini','.luc','.lua','.xml','.cfg','.manifest','.charclass','.set','.bin','.db3'}]
native_hashes = {str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in (client/'Native_x64').iterdir()
                 if p.is_file() and p.suffix.lower() in {'.exe','.dll'}}
plan = dict(created_at=datetime.now().isoformat(), client=str(client), legacy_directory=str(legacy),
            backup=str(client/'Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-editor-usability')),
            copy_current=copies, move_legacy=moves, copy_legacy_dlls=legacy_dlls,
            copy_legacy_configuration=configs, editor_names=names,
            native_hashes=native_hashes, build_logs=[str(p) for p in logs],
            resource_directories=['Data','Textures','Sounds','avital'], files_deleted=False)
out = root/'Tools/editor-usability-deployment-plan.json'
out.write_text(json.dumps(plan,indent=2),encoding='utf-8')
print('Deployment prepared:',len(names),'current x86 tools;',len(moves),'preserved old programs')
print('Backup:',plan['backup'])
