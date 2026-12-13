from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import hashlib,json,shutil
root=Path(__file__).resolve().parents[1]
source=root/'_Bin/x64/Release/Emulator.exe'
destination=native_client_directory()/'Emulator.exe'
origin=json.loads((root/'Tools/emulator-auto-map-origin.json').read_text())
core=json.loads((root/'Tools/core-x64-status.json').read_text())
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
row=next(r for r in core['required_executables'] if r['executable']=='Emulator.exe')
if not row['build_success'] or row['machine']!='0x8664' or row['sha256']!=sha(source):
    raise SystemExit('Emulator build is unverified')
before=next(r['sha256'] for r in origin['files'] if r['path']==str(Path(r'D:\srcgs\Client EP9')/destination.name))
if sha(destination) not in {before,row['sha256']}:
    raise SystemExit('Client Emulator changed unexpectedly')
backup=Path(origin['backup'])
if sha(destination)!=row['sha256']:
    try:shutil.copy2(source,destination)
    except PermissionError:raise SystemExit('Emulator.exe is still open; close it and rerun this script.')
assert sha(destination)==row['sha256']
report={'updated_at':datetime.now().isoformat(),'source':str(source),'destination':str(destination),
        'sha256':row['sha256'],'machine':'0x8664','map_file':'mapslist.luc',
        'map_dialog_removed':True,'source_backup':str(backup),
        'runtime_verified':False,'original_files_deleted':False}
(root/'Tools/emulator-auto-map-status.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Deployed Emulator x64. PLAY uses mapslist.luc automatically. Backup:',backup)
