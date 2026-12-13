"""Deploy verified native builds, preserving locked/changed client executables."""
from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import hashlib, importlib.util, json, shutil
root=Path(__file__).resolve().parents[1]
client=native_client_directory()
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
spec=importlib.util.spec_from_file_location('pe_audit',root/'Tools/Audit-GSDirectXExecutables.py')
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)
core=json.loads((root/'Tools/core-x64-status.json').read_text())
available=json.loads((root/'Tools/available-x64-status.json').read_text())
origin=json.loads((root/'Tools/shader-compile-compat-origin.json').read_text())
if not core['all_six_build_success'] or not available['build_succeeded']:
    raise SystemExit('Build not complete')
verified={Path(r['path']).name:r['sha256'] for r in available['verified_native_binaries']}
verified.update({r['executable']:r['sha256'] for r in core['required_executables']})
preimages={Path(r['path']).name:r['sha256'] for r in origin['executable_preimages']
           if str(Path(r['path']).parent).lower()==str(client).lower()}
plans=[]
for source in sorted((root/'_Bin/x64/Release').glob('*.exe')):
    destination=client/source.name
    if not destination.exists(): continue
    info=audit.pe_info(source)
    if info['machine']!='0x8664' or info['sha256']!=verified.get(source.name):
        raise SystemExit('Unverified output: '+str(source))
    if any(n.lower() in {'d3dxof.dll','d3dx9_26.dll'} for n in info['imports']):
        raise SystemExit('Unexpected legacy native DLL')
    current=sha(destination)
    if current not in {preimages.get(source.name),info['sha256']}:
        raise SystemExit('Client executable changed unexpectedly: '+str(destination))
    plans.append((source,destination,current,info['sha256']))
backup=client/'Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-shader-compile-compat')
backup.mkdir(parents=True)
for source,destination,before,after in plans:
    if before!=after: shutil.copy2(destination,backup/destination.name)
rows=[]
for source,destination,before,after in plans:
    error=None
    try:
        if before!=after: shutil.copy2(source,destination)
    except PermissionError as exc:
        error=str(exc)
    deployed=sha(destination)==after
    rows.append({'source':str(source),'destination':str(destination),'sha256':after,
                 'before_sha256':before,'deployed':deployed,'error':error})
output=root/'Tools/shader-compatibility-deployment.json'
if output.exists(): shutil.copy2(output,backup/output.name)
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'complete':all(r['deployed'] for r in rows),'original_files_deleted':False}
output.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Deployed:',sum(r['deployed'] for r in rows),'/',len(rows),'Backup:',backup)
for row in rows:
    if not row['deployed']: print('Pending (close application, then rerun this script):',row['destination'])
raise SystemExit(0 if report['complete'] else 3)
