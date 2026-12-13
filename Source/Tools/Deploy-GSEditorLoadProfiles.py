"""Deploy only three rebuilt x86 editors; preserve originals and client assets."""
from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import hashlib, json, re, shutil, struct

root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
target = client/'Tools_x86/VS2026'
names = ['ItemEdit', 'SkillEdit', 'MobNpcEdit']
source_report = root/'Tools/editor-load-profiles-source.json'
origin = json.loads(source_report.read_text(encoding='utf-8'))
log = root/'Tools/build-tools-x86-ItemEdit-SkillEdit-MobNpcEdit.log'
log_text = log.read_text(encoding='utf-8-sig',errors='replace')
if 'Build FAILED.' in log_text or re.search(r':\s+(?:fatal )?error (?:[A-Z]+\d+|:)',log_text):
    raise SystemExit('Editor build contains errors; deployment stopped.')
if log_text.count('Build succeeded.') != 3:
    raise SystemExit('All three editor targets must finish successfully.')

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def machine(path):
    data = path.read_bytes()
    offset = struct.unpack_from('<I',data,0x3c)[0]
    if data[offset:offset+4] != b'PE\0\0': raise SystemExit('Invalid PE: '+str(path))
    return struct.unpack_from('<H',data,offset+4)[0]

# Validate the complete set before replacing any editor executable.
sources = [root/'_Bin/x86/Release'/(name+'.exe') for name in names]
for path in sources:
    if machine(path) != 0x14c: raise SystemExit('Editor must be x86: '+str(path))
    relevant = [root/row['file'] for row in origin['files']
                if row['file'].startswith(('RanLogic/', 'RanLogicServer/', path.stem+'/'))]
    if path.stat().st_mtime < max(p.stat().st_mtime for p in relevant):
        raise SystemExit('Editor output predates its source: '+str(path))
root_before = {str(p):sha(p) for p in client.iterdir() if p.suffix.lower() in {'.exe','.dll'} and p.is_file()}
native_folder = native_client_directory()
for p,digest in origin['core_preimages'].items():
    original = Path(p)
    relocated = native_folder/original.name
    if native_folder != client and relocated.exists():
        if sha(relocated) != digest: raise SystemExit('Native EXE changed; inspect before deployment: '+str(relocated))
    elif native_folder == client and sha(original) != digest:
        raise SystemExit('Root EXE changed; inspect before deployment: '+str(original))
target.mkdir(parents=True,exist_ok=True)
backup = Path(origin['backup'])/'deployment'
rows = []
for path in sources:
    dest = target/path.name
    if dest.exists():
        backup.mkdir(parents=True,exist_ok=True)
        saved = backup/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+dest.name)
        shutil.copy2(dest,saved)
    shutil.copy2(path,dest)
    if sha(dest) != sha(path): raise SystemExit('Deployment hash mismatch: '+str(dest))
    rows.append({'source':str(path),'destination':str(dest),'sha256':sha(dest),'machine':'x86'})
if any(sha(Path(p)) != digest for p,digest in root_before.items()):
    raise SystemExit('Root EXE/DLL preservation check failed.')
for row in origin['files']: row['after'] = sha(root/row['file'])
source_report.write_text(json.dumps(origin,indent=2),encoding='utf-8')
report = {'updated_at':datetime.now().isoformat(),'source_backup':origin['backup'],
          'build_log':str(log),'build_targets_succeeded':3,'files':rows,
          'root_exe_and_dll_unchanged':True,'legacy_tools_updated':False,
          'applications_executed':False,'startup_speed_measured':False,
          'required_excel_runtime':'LibXL 3.9.2 x86 DLL',
          'required_excel_runtime_present':(target/'libxl.dll').exists(),
          'original_files_deleted':False}
(root/'Tools/editor-load-profiles-status.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Deployed:',', '.join(names))
print('Folder:',target)
print('Client root EXEs and DLLs preserved. Runtime/GUI not verified.')
