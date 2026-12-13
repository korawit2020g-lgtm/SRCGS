"""Check preserved files and load the x86 DLLs; do not launch GUI applications."""
from pathlib import Path
from datetime import datetime
import ast, hashlib, importlib.util, json, subprocess

root = Path(__file__).resolve().parents[1]
plan = json.loads((root/'Tools/x86-editing-root-plan.json').read_text(encoding='utf-8'))
client = Path(plan['client'])
native = Path(plan['native'])
spec = importlib.util.spec_from_file_location('pe',root/'Tools/Audit-GSDirectXExecutables.py')
pe = importlib.util.module_from_spec(spec); spec.loader.exec_module(pe)
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
failures = []
for row in plan['move_native']:
    path = Path(row['destination'])
    if sha(path) != row['sha256'] or pe.pe_info(path)['machine'] != '0x8664':
        failures.append('Native file changed: '+str(path))
    saved = Path(plan['backup'])/Path(row['source']).name
    if sha(saved) != row['sha256']: failures.append('Native backup mismatch: '+str(saved))
for row in plan['copy_x86']:
    path = Path(row['destination'])
    if sha(path) != row['sha256'] or pe.pe_info(path)['machine'] != '0x14c':
        failures.append('x86 file mismatch: '+str(path))
    if row['previous_sha256']:
        saved = Path(plan['backup'])/path.name
        if sha(saved) != row['previous_sha256']: failures.append('Root backup mismatch: '+str(saved))
for name in plan['resource_directories']:
    if (native/name).resolve() != (client/name).resolve(): failures.append('Resource junction mismatch: '+name)
for script in [root/'Tools/GSClientLayout.py']+[Path(row['path']) for row in json.loads((root/'Tools/x86-editing-root-script-routing.json').read_text())['scripts']]:
    ast.parse(script.read_text(encoding='utf-8-sig'),filename=str(script))

needed = set()
for name in plan['editors']: needed.update(pe.pe_info(client/(name+'.exe'))['normal_imports'])
probe = root/'Tools/X86DllLoadDiagnostic/probe.exe'
checked = []
for name in sorted(needed,key=str.lower):
    if name.lower().startswith(('api-ms-','ext-ms-')): continue
    path = client/name
    if not path.exists(): path = Path(r'C:\Windows\SysWOW64')/name
    if not path.exists():
        found = sorted(Path(r'C:\Windows\WinSxS').glob('x86_microsoft.vc90.*/'+name))
        if found: path = found[-1]
    if not path.exists() or pe.pe_info(path)['machine'] != '0x14c':
        failures.append('Missing/wrong x86 DLL: '+name)
        continue
    result = subprocess.run([str(probe),str(client/'ItemEdit.exe'),str(path)],
                            capture_output=True,text=True,errors='replace',timeout=20)
    status = 'loaded' if result.returncode == 0 else 'load_failed'
    checked.append({'dll':name,'path':str(path),'status':status,'result':result.stdout.strip()})
    if result.returncode != 0: failures.append('x86 DLL load failed: '+name)
native_audit = json.loads((root/'Tools/all-native-runtime-dependency-audit.json').read_text())
if not any(Path(row['directory']) == native for row in native_audit['reports']):
    failures.append('Native dependency audit was not run for the relocated directory')
failures.extend(native_audit['failures'])
report = {'created_at':datetime.now().isoformat(),'root_x86_editors':len(plan['editors']),
          'native_files_preserved':len(plan['move_native']),'native_directory':str(native),
          'x86_dll_loads':checked,'failures':failures,'original_files_deleted':False,
          'applications_executed':False,'dll_load_tests':True,'native_dependency_audit':str(root/'Tools/all-native-runtime-dependency-audit.json')}
(root/'Tools/x86-editing-root-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('x86 DLLs loaded:',sum(row['status']=='loaded' for row in checked),'/',len(checked))
print('Native EXE/DLL hashes and backups preserved:',len(plan['move_native']))
print('Failures:',failures)
print('GUI startup and file save are not verified.')
raise SystemExit(bool(failures))
