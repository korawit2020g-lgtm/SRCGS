"""Update only recognized native client EXEs from the successful current builds."""
from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import hashlib,importlib.util,json,shutil

root=Path(__file__).resolve().parents[1]
client=native_client_directory()
spec=importlib.util.spec_from_file_location('a',root/'Tools/Audit-GSDirectXExecutables.py')
a=importlib.util.module_from_spec(spec);spec.loader.exec_module(a)
origin=json.loads((root/'Tools/text-buffer-termination-origin.json').read_text())
core=json.loads((root/'Tools/core-x64-status.json').read_text())
available=json.loads((root/'Tools/available-x64-status.json').read_text())
if not core['all_six_build_success'] or not available['build_succeeded']:raise SystemExit('Incomplete native build')
verified={Path(row['path']).name:row['sha256'] for row in available['verified_native_binaries']}
verified.update({row['executable']:row['sha256'] for row in core['required_executables']})
preimages={Path(row['path']).name:row['sha256'] for row in origin['client_executable_preimages']}
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
sources=[];skipped=[]
for src in sorted((root/'_Bin/x64/Release').glob('*.exe')):
    dst=client/src.name
    if not dst.exists():continue
    info=a.pe_info(src)
    if info['machine']!='0x8664' or verified.get(src.name)!=info['sha256']:raise SystemExit('Unverified native output: '+str(src))
    if any(name.lower() in {'d3dxof.dll','d3dx9_26.dll'} for name in info['imports']):raise SystemExit('Legacy native DirectX import')
    if sha(dst) not in {preimages.get(src.name),info['sha256']}:
        skipped.append(str(dst));continue
    sources.append((src,dst))
if not any(dst.name=='Emulator.exe' for src,dst in sources):raise SystemExit('Emulator copy no longer recognized')
backup=client/'Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-text-buffer-fix')
backup.mkdir(parents=True)
rows=[]
for src,dst in sources:
    before=sha(dst)
    if before!=sha(src):shutil.copy2(dst,backup/dst.name)
    rows.append({'source':str(src),'destination':str(dst),'before_sha256':before,'sha256':sha(src),'machine':'0x8664'})
for src,dst in sources:
    if sha(dst)!=sha(src):shutil.copy2(src,dst)
for row in rows:
    if sha(Path(row['destination']))!=row['sha256']:raise SystemExit('Deployment hash mismatch')
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'unrecognized_files_preserved':skipped,'game_or_server_executed':False,'original_files_deleted':False}
output=root/'Tools/text-buffer-fix-deployment.json'
if output.exists():shutil.copy2(output,backup/output.name)
output.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Updated known native client EXEs:',len(rows));print('Backups:',backup);print('Unrecognized copies preserved:',skipped)
