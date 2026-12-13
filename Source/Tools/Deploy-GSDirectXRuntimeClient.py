"""Update known x64 copies in Client EP9 and stage their native runtime DLLs."""
from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import hashlib,json,shutil,struct

root=Path(__file__).resolve().parents[1]
client=native_client_directory()
origin=json.loads((root/'Tools/directx-file-compat-origin.json').read_text())
prior=Path(origin['backup'])/'executables'
status=json.loads((root/'Tools/core-x64-status.json').read_text())
previous_report=root/'Tools/client-directx-runtime-staging.json'
previous_copies={}
if previous_report.exists():
    previous_copies={str(Path(row['destination']).resolve()).lower():row['sha256']
                     for row in json.loads(previous_report.read_text())['files']}
if not status['all_six_build_success']:raise SystemExit('Core build is incomplete')
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def machine(path):
    data=path.read_bytes();pos=struct.unpack_from('<I',data,60)[0]
    if data[:2]!=b'MZ' or data[pos:pos+4]!=b'PE\0\0':raise SystemExit('Invalid PE: '+str(path))
    return struct.unpack_from('<H',data,pos+4)[0]

known=[];skipped=[]
for row in status['required_executables']:
    src=Path(row['path']);dst=client/row['executable']
    if not dst.exists():skipped.append(str(dst));continue
    value=digest(dst)
    old=prior/row['executable']
    if value==row['sha256'] or (old.exists() and value==digest(old)) or value==previous_copies.get(str(dst.resolve()).lower()):
        known.append((src,dst))
    else:skipped.append(str(dst))
if not any(dst.name=='Emulator.exe' for src,dst in known):
    raise SystemExit('Client Emulator is not a recognized copy; no deployment performed')
sources={dst.name:(src,dst) for src,dst in known}
compiler=root/'_Bin/x64/Release/D3DCompiler_43.dll'
sources[compiler.name]=(compiler,client/compiler.name)
for src,dst in known:
    row=next(row for row in status['required_executables'] if row['executable']==dst.name)
    for name in row['imported_dlls']:
        local=root/'_Bin/x64/Release'/name
        if local.exists():sources[name]=(local,client/name)
for src,dst in sources.values():
    if machine(src)!=0x8664:raise SystemExit('Refuse x86 runtime: '+str(src))
backup=client/'Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-directx-x64-runtime')
backup.mkdir(parents=True)
rows=[]
for src,dst in sources.values():
    if dst.exists() and digest(dst)!=digest(src):
        shutil.copy2(dst,backup/dst.name)
for src,dst in sources.values():
    before=digest(dst) if dst.exists() else None
    if before!=digest(src):shutil.copy2(src,dst)
    rows.append({'source':str(src),'destination':str(dst),'machine':'0x8664',
                 'before_sha256':before,'sha256':digest(dst)})
report={'updated_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'unrecognized_executable_copies_left_unchanged':skipped,
        'runtime_executed':False,'legacy_d3dx9_26_preserved':True}
output=root/'Tools/client-directx-runtime-staging.json'
if output.exists():shutil.copy2(output,backup/output.name)
output.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Updated recognized native client executables:',len(known))
print('Verified native runtime/EXE files:',len(rows))
print('Original client files backed up to:',backup)
print('Unrecognized EXE copies left unchanged:',skipped)
