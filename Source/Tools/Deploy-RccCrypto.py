"""Back up all preimages, install compatible EXEs, then switch verified RCC data."""
from pathlib import Path
from datetime import datetime
import hashlib, json, os, re, shutil, struct, subprocess
from PEImportSymbols import imports
root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
prepared = json.loads((root/'Tools/rcc-crypto-preparation.json').read_text())
stage = json.loads((root/'Tools/rcc-crypto-stage.json').read_text())
if not stage['verified'] or len(stage['archives']) != 9: raise SystemExit('All RCC comparisons must pass first')
shared_inputs=[root/name for name in ['SigmaCore/Encrypt/RccCipher.h','SigmaCore/Compress/RccZip.h',
    'SigmaCore/Compress/ZipMan.cpp','SigmaCore/Compress/Unzipper.cpp','SigmaCore/Compress/Zipper.cpp',
    'Tools/Private/RccCryptoKey.private.h']]
for arch in ['x64','x86']:
    if (root/'_Lib'/arch/'Release/SigmaCore.lib').stat().st_mtime < max(p.stat().st_mtime for p in shared_inputs):
        raise SystemExit('Shared crypto source changed after '+arch+' library build')
for log in [root/'Tools/build-available-Build-Release-x64.log',
        root/'Tools/build-available-projects-8-82b6226b1e4c-Release-x64.log',root/'Tools/build-tools-x86-Build.log']:
    text = log.read_text(errors='replace')
    if 'Build succeeded.' not in text or 'Build FAILED.' in text or not re.search(r'^\s*0 Error\(s\)\s*$',text,re.M):
        raise SystemExit('Successful full build required: '+str(log))
    if 'projects-8' in log.name and text.count('Build succeeded.') != 8:
        raise SystemExit('All eight explicit x64 targets must pass')
def digest(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def machine(path):
    data=path.read_bytes(); pe=struct.unpack_from('<I',data,0x3c)[0]
    if data[:2]!=b'MZ' or data[pe:pe+4]!=b'PE\0\0': raise SystemExit('Invalid PE: '+str(path))
    return struct.unpack_from('<H',data,pe+4)[0]
plan=[]
for destination_dir,arch,binary_dir in [(client/'Native_x64',0x8664,'x64'),
        (client,0x14c,'x86'),(client/'Tools_x86/VS2026',0x14c,'x86')]:
    for destination in sorted(destination_dir.glob('*.exe')):
        # Optional legacy x86 applications live separately and are not replaced.
        if binary_dir=='x86' and destination.name not in {
            'ItemEdit.exe','SkillEdit.exe','MobNpcEdit.exe','GenItemTool.exe','QuestEdit.exe',
            'NpcAction.exe','CharEdit.exe','WorldEdit.exe','EffectTool.exe','launcher.exe','XmlConvert.exe'}: continue
        source=root/'_Bin'/binary_dir/'Release'/destination.name
        if not source.exists() or machine(source)!=arch: raise SystemExit('Missing matching build: '+str(source))
        symbols=imports(source)
        for name in symbols:
            local=destination_dir/name
            system=Path(os.environ['WINDIR'])/('System32' if arch==0x8664 else 'SysWOW64')/name
            if local.exists():
                if machine(local)!=arch: raise SystemExit('Wrong DLL architecture: '+str(local))
            elif not name.startswith(('api-ms-','ext-ms-')) and not system.exists():
                raise SystemExit('Missing import DLL: '+str(destination)+': '+name)
        if destination.name in {'Game.exe','Emulator.exe','FieldServer.exe','SessionServer.exe','GMCharEdit.exe','TextureTool.exe'} and 'bcrypt.dll' not in symbols:
            raise SystemExit('New RCC crypto absent from consumer: '+destination.name)
        plan.append(dict(source=str(source),destination=str(destination),sha256=digest(source),arch=hex(arch)))
if len([p for p in plan if p['arch']=='0x8664'])!=38 or len(plan)!=60:
    raise SystemExit('Unexpected deployment inventory: '+str(len(plan)))
for file,old_hash in prepared['client_before'].items():
    if digest(Path(file))!=old_hash: raise SystemExit('Client file changed since snapshot: '+file)
for entry in stage['archives']:
    if digest(Path(entry['original']))!=entry['original_sha256'] or digest(Path(entry['staged']))!=entry['protected_sha256']:
        raise SystemExit('RCC preimage/stage changed: '+entry['relative'])
# Check write locks without changing bytes, before the first overwrite.
for path in [Path(row['destination']) for row in plan]+[Path(row['original']) for row in stage['archives']]:
    with path.open('r+b'): pass
backup=Path(stage['backup'])
for row in plan:
    destination=Path(row['destination']); saved=backup/'Programs'/destination.relative_to(client)
    saved.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(destination,saved)
    if digest(saved)!=prepared['client_before'][str(destination)]: raise SystemExit('Backup hash mismatch')
readme=client/'\u0e27\u0e34\u0e18\u0e35\u0e40\u0e1b\u0e34\u0e14\u0e40\u0e04\u0e23\u0e37\u0e48\u0e2d\u0e07\u0e21\u0e37\u0e2d.txt'
shutil.copy2(readme,backup/readme.name)
status=dict(updated=datetime.now().isoformat(),backup=str(backup),source_backup=prepared['source_backup'],
    programs=[],archives=[],files_deleted=False,gui_verified=False)
report=root/'Tools/rcc-crypto-deployment.json'
def save(): report.write_text(json.dumps(status,indent=2),encoding='utf-8')
for row in plan:
    shutil.copy2(row['source'],row['destination'])
    if digest(Path(row['destination']))!=row['sha256']: raise SystemExit('Program deployment hash mismatch')
    status['programs'].append(row); save()
for entry in stage['archives']:
    shutil.copy2(entry['staged'],entry['original'])
    if digest(Path(entry['original']))!=entry['protected_sha256']: raise SystemExit('RCC deployment hash mismatch')
    result=subprocess.run([str(root/'Tools/RccProtect.exe'),'verify',entry['backup'],entry['original']],capture_output=True)
    if result.returncode: raise SystemExit('Deployed RCC verification failed: '+result.stderr.decode(errors='replace'))
    status['archives'].append(entry); save()
targets={row['destination'].lower() for row in plan}
for file,old_hash in prepared['client_before'].items():
    if file.lower() not in targets and digest(Path(file))!=old_hash: raise SystemExit('Unrelated DLL/program changed: '+file)
status['complete']=True; status['unrelated_files_preserved']=True; save()
with readme.open('a',encoding='utf-8') as stream:
    stream.write('\nRCC AES-256-GCM deployment: '+status['updated']+'\n'
        'Updated: 38 x64 EXEs, 11 x86 tools (root + Tools_x86/VS2026), 9 RCC archives.\n'
        'Use the rebuilt programs with these RCC files. Old programs cannot read protected contents.\n'
        'Private key and RccProtect.exe must not be shared. Loose authoring data and Backups must not be included in public packages.\n'
        'Backup: '+str(backup)+'\n'
        'Details: '+str(root/'Tools/RCC_CRYPTO_GUIDE.txt')+'\n')
print('Installed:',len(plan),'EXE copies and',len(status['archives']),'verified RCC files.')
print('Backup:',backup)
