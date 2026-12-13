"""Preserve native outputs and recognized deployed copies before relinking."""
from pathlib import Path
from datetime import datetime
import hashlib,json,shutil

root=Path(__file__).resolve().parents[1]
audit=json.loads((root/'Tools/directx-executable-audit.json').read_text())
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-other-exes-directx')
backup.mkdir(parents=True)
rows=[]
for group in audit['reports']:
    if group['directory']!=str(root/'_Bin/x64/Release'):continue
    for row in group['executables']:
        source=Path(row['path'])
        dest=backup/'executables'/source.name
        dest.parent.mkdir(exist_ok=True)
        shutil.copy2(source,dest)
        if hashlib.sha256(dest.read_bytes()).hexdigest()!=row['sha256']:
            raise SystemExit('Preimage changed: '+str(source))
        if row['legacy_directx_imports']:rows.append(row)
shutil.copy2(root/'Tools/directx-executable-audit.json',backup/'audit-before.json')
report={'created_at':datetime.now().isoformat(),'backup':str(backup),
        'affected_native_executables':rows,'client_preimages':audit['reports'][2]['executables']}
(backup/'manifest.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
(root/'Tools/other-exes-directx-origin.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Preserved native EXEs; affected:',len(rows),'backup:',backup)
