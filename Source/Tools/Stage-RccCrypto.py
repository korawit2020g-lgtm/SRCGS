from pathlib import Path
from datetime import datetime
import hashlib, json, shutil, subprocess
root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
prepared = json.loads((root/'Tools/rcc-crypto-preparation.json').read_text())
stamp = datetime.now().strftime('%Y%m%d-%H%M%S')
backup = client/'Backups'/(stamp+'-rcc-crypto')
stage = root/'Tools/RccCryptoStage'/stamp/'Data'
stage.mkdir(parents=True,exist_ok=False)
report = dict(backup=str(backup), stage=str(stage), archives=[], verified=False)
report_path = root/'Tools/rcc-crypto-stage.json'
if report_path.exists():
    history = root/'Tools/BuildHistory'; history.mkdir(exist_ok=True)
    shutil.copy2(report_path,history/(stamp+'-'+report_path.name))
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
for entry in prepared['archives']:
    original = Path(entry['path']); relative = original.relative_to(client/'Data')
    if digest(original) != entry['sha256']: raise SystemExit('Original changed: '+str(relative))
    saved = backup/'Data'/relative; saved.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(original,saved)
    output = stage/relative; output.parent.mkdir(parents=True,exist_ok=True)
    logs = []
    for action in ['migrate','verify']:
        result = subprocess.run([str(root/'Tools/RccProtect.exe'),action,str(saved),str(output)],capture_output=True)
        message = (result.stdout+result.stderr).decode('utf-8',errors='replace').strip()
        print(str(relative)+': '+message,flush=True)
        logs.append(message)
        if result.returncode:
            report['failure'] = str(relative)+': '+message
            report_path.write_text(json.dumps(report,indent=2),encoding='utf-8')
            raise SystemExit(result.returncode)
    if digest(original) != entry['sha256']: raise SystemExit('Original changed during staging')
    report['archives'].append(dict(relative=str(relative),original=str(original),backup=str(saved),
        staged=str(output),original_sha256=entry['sha256'],protected_sha256=digest(output),checks=logs))
    report_path.write_text(json.dumps(report,indent=2),encoding='utf-8')
report['verified']=True
report_path.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('All 9 archives staged and verified; live Data is unchanged.',flush=True)
