"""Deploy verified native replacements and matching real legacy x86 DirectX DLLs."""
from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import hashlib,importlib.util,json,shutil

root=Path(__file__).resolve().parents[1]
client=native_client_directory()
spec=importlib.util.spec_from_file_location('dx_audit',root/'Tools/Audit-GSDirectXExecutables.py')
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)
origin=json.loads((root/'Tools/other-exes-directx-origin.json').read_text())
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
preimages={Path(row['path']).name:row['sha256'] for row in origin['client_preimages']}
previous_report=root/'Tools/other-exes-directx-deployment.json'
previous_copies={}
if previous_report.exists():
    previous_copies={str(Path(row['destination']).resolve()).lower():row['sha256']
                     for row in json.loads(previous_report.read_text())['files']}
sources=[]
for row in origin['affected_native_executables']:
    src=Path(row['path']);dst=client/src.name
    info=audit.pe_info(src)
    if info['machine']!='0x8664' or any(name.lower() in {'d3dxof.dll','d3dx9_26.dll'} for name in info['imports']):
        raise SystemExit('Not a corrected native build: '+str(src))
    if not dst.exists():continue
    if sha(dst) not in {preimages.get(dst.name),info['sha256'],previous_copies.get(str(dst.resolve()).lower())}:
        raise SystemExit('Client executable changed; preserve it: '+str(dst))
    sources.append((src,dst,'updated x64 executable'))

# SymbolServer has no DirectX import, but shares the same native dbghelp fix.
routing_file=root/'Tools/native-dbghelp-routing-status.json'
if routing_file.exists():
    routing=json.loads(routing_file.read_text())
    known={dst.name for src,dst,kind in sources}
    for name,row in routing['executables'].items():
        if name in known:continue
        src=Path(row['path']);dst=client/name
        if not dst.exists():continue
        if sha(src)!=row['sha256'] or audit.pe_info(src)['machine']!='0x8664':raise SystemExit('Unverified routing build')
        if sha(dst) not in {preimages.get(name),row['sha256'],previous_copies.get(str(dst.resolve()).lower())}:
            raise SystemExit('Client routing executable changed: '+str(dst))
        sources.append((src,dst,'native system dbghelp routing'))

# Every native EXE in the client must stop importing d3dxof before a 32-bit copy
# is supplied for the original x86 tools in that same directory.
replacements={dst.name:src for src,dst,kind in sources}
for path in client.glob('*.exe'):
    info=audit.pe_info(replacements.get(path.name,path))
    if info['machine']=='0x8664' and any(name.lower()=='d3dxof.dll' for name in info['imports']):
        raise SystemExit('Native legacy DLL dependency remains: '+str(path))

for name in ('d3dxof.dll','d3dx9_26.dll'):
    src=Path(r'C:\Windows\SysWOW64')/name
    if audit.pe_info(src)['machine']!='0x14c':raise SystemExit('Expected real x86 system runtime: '+str(src))
    sources.append((src,root/'_Bin/x86/Release'/name,'x86 DirectX runtime'))
    dest=Path(r'D:\srcgs\Client EP9')/name
    if not dest.exists():sources.append((src,dest,'x86 DirectX runtime for original tools'))
    elif audit.pe_info(dest)['machine']!='0x14c':raise SystemExit('Unexpected client DirectX architecture: '+str(dest))

backup=client/'Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-other-exes-directx')
backup.mkdir(parents=True)
rows=[]
for index,(src,dst,kind) in enumerate(sources):
    before=sha(dst) if dst.exists() else None
    if before is not None and before!=sha(src):
        target=backup/('client' if dst.parent==client else 'tools-x86')/dst.name
        target.parent.mkdir(exist_ok=True);shutil.copy2(dst,target)
    rows.append({'source':str(src),'destination':str(dst),'kind':kind,'before_sha256':before,
                 'sha256':sha(src),'machine':audit.pe_info(src)['machine']})
# Backups are all complete before the first replacement.
for src,dst,kind in sources:
    dst.parent.mkdir(parents=True,exist_ok=True)
    if not dst.exists() or sha(dst)!=sha(src):shutil.copy2(src,dst)
for row in rows:
    if sha(Path(row['destination']))!=row['sha256']:raise SystemExit('Deployment hash mismatch')
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'applications_executed':False,'original_files_deleted':False}
output=root/'Tools/other-exes-directx-deployment.json'
if output.exists():shutil.copy2(output,backup/output.name)
output.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Updated native client EXEs:',len(replacements))
print('Matching x86 DirectX runtimes staged:',sum('runtime' in row['kind'] for row in rows))
print('Originals preserved:',backup)
