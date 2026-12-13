from pathlib import Path
import subprocess, hashlib, json
from datetime import datetime
root = Path(__file__).resolve().parents[1]
folder = Path(r'D:\srcgs\Client EP9\Data\Shaders')
probe = root/'Tools/ShaderCompilerDiagnostic/probe.exe'
rows=[]
for path in sorted(folder.glob('*.fx')):
    row={'path':str(path),'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
    for label, flag in [('baseline','0'),('compatibility','1')]:
        result=subprocess.run([str(probe),flag,str(path)],cwd=path.parent,capture_output=True)
        row[label]={'exit_code':result.returncode,'output':(result.stdout+result.stderr).decode('utf-8',errors='replace')}
    assert row['sha256']==hashlib.sha256(path.read_bytes()).hexdigest()
    rows.append(row)
report={'created_at':datetime.now().isoformat(),'diagnostic':str(probe),
        'runtime_sha256':hashlib.sha256((probe.parent/'D3DX9_43.dll').read_bytes()).hexdigest(),
        'files':rows,'baseline_passed':sum(r['baseline']['exit_code']==0 for r in rows),
        'compatibility_passed':sum(r['compatibility']['exit_code']==0 for r in rows),
        'shader_data_changed':False,'scope':'Offline effect compilation; not a GPU render or full EXE startup test.'}
(root/'Tools/shader-compatibility-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Effects:',len(rows),'baseline passed:',report['baseline_passed'],'compatibility passed:',report['compatibility_passed'])
for row in rows:
    if row['compatibility']['exit_code']:
        print('Remaining:',Path(row['path']).name,row['compatibility']['output'][:800])
