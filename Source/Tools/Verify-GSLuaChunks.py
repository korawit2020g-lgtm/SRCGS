"""Verify the actual native loader reads existing client chunks, without running Lua code."""
from pathlib import Path
from datetime import datetime
import hashlib, json, subprocess, shutil

root=Path(__file__).resolve().parents[1]
client=Path(r'D:\srcgs\Client EP9')
loader=root/'Tools/LuaChunkDiagnostic/loader.exe'
origin=json.loads((root/'Tools/lua32-chunk-compat-origin.json').read_text())
country=Path(origin['country_file'])
if hashlib.sha256(country.read_bytes()).hexdigest()!=origin['country_sha256']:
    raise SystemExit('country.luc changed since diagnosis')
files=sorted(path for path in client.rglob('*.luc') if 'Backups' not in path.relative_to(client).parts)
rows=[]
for start in range(0,len(files),40):
    batch=files[start:start+40]
    before=[hashlib.sha256(path.read_bytes()).hexdigest() for path in batch]
    result=subprocess.run([str(loader),*map(str,batch)],capture_output=True,text=True,errors='replace')
    lines=result.stdout.splitlines()
    for path,sha in zip(batch,before):
        prefix=str(path)+': '
        messages=[line[len(prefix):] for line in lines if line.startswith(prefix)]
        ok=messages==['LOAD OK (not executed)']
        if hashlib.sha256(path.read_bytes()).hexdigest()!=sha:raise SystemExit('Diagnostic altered file: '+str(path))
        rows.append({'path':str(path),'sha256':sha,'load_success':ok,'diagnostic':messages})
    if result.returncode not in (0,1):raise SystemExit('Loader crashed: '+result.stderr)
checks=subprocess.run([str(loader)],capture_output=True,text=True)
failures=[row for row in rows if not row['load_success']]
report={'created_at':datetime.now().isoformat(),'files_checked':len(rows),
        'passed':len(rows)-len(failures),'failed':len(failures),'lua_code_executed':False,
        'input_files_unchanged':True,'native_header_checks_passed':checks.returncode==0,
        'native_header_checks':checks.stdout.splitlines(),'files':rows}
output=root/'Tools/lua-chunk-verification.json'
if output.exists():shutil.copy2(output,Path(origin['backup'])/(datetime.now().strftime('%H%M%S-')+output.name))
output.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Client Lua files readable:',report['passed'],'/',len(rows))
print(checks.stdout.strip())
for row in failures:print('FAILED:',row['path'],row['diagnostic'])
raise SystemExit(bool(failures) or checks.returncode!=0)
