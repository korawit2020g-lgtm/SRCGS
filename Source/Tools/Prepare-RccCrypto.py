from pathlib import Path
from datetime import datetime
import hashlib, json, secrets, shutil, zipfile

root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
stamp = datetime.now().strftime('%Y%m%d-%H%M%S')
backup = root / 'Tools/Backups' / (stamp + '-rcc-crypto')
backup.mkdir(parents=True, exist_ok=False)
files = ['SigmaCore/Compress/ZipMan.cpp', 'SigmaCore/Compress/Unzipper.cpp',
         'SigmaCore/Compress/Zipper.cpp', 'SigmaCore/Compress/Zipper.h']
for name in files:
    target = backup / name
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(root / name, target)
private = root / 'Tools/Private'
private.mkdir(exist_ok=True)
keyfile = private / 'RccCryptoKey.private.h'
if not keyfile.exists():
    key = secrets.token_bytes(32)
    keyid = hashlib.sha256(key).digest()[:8]
    keyfile.write_text('#pragma once\n// PRIVATE: preserve offline; exclude from shared source and client data.\n'
        'namespace gs_rcc_private {\nstatic const unsigned char key[32] = {'
        + ','.join(str(v) for v in key) + '};\nstatic const unsigned char id[8] = {'
        + ','.join(str(v) for v in keyid) + '};\n}\n', encoding='ascii')
(private / '.gitignore').write_text('*\n!.gitignore\n', encoding='ascii')
inventory = []
for path in sorted((client / 'Data').rglob('*.rcc')):
    with zipfile.ZipFile(path) as z:
        entries = z.infolist()
        inventory.append(dict(path=str(path), size=path.stat().st_size,
            sha256=hashlib.sha256(path.read_bytes()).hexdigest(), entries=len(entries),
            max_entry=max((i.file_size for i in entries), default=0),
            plain_bytes=sum(i.file_size for i in entries)))
report = dict(source_backup=str(backup), keyfile=str(keyfile), archives=inventory,
    client_before={str(p):hashlib.sha256(p.read_bytes()).hexdigest()
      for folder in [client, client/'Native_x64', client/'Tools_x86/VS2026']
      for p in folder.iterdir() if p.suffix.lower() in {'.exe','.dll'} and p.is_file()})
report_path = root / 'Tools/rcc-crypto-preparation.json'
if report_path.exists():
    shutil.copy2(report_path, backup / report_path.name)
report_path.write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps(dict(backup=str(backup), archives=len(inventory),
    max_entry=max(i['max_entry'] for i in inventory), entries=sum(i['entries'] for i in inventory))))
