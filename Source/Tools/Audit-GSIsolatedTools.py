from pathlib import Path
from datetime import datetime
import importlib.util,json,subprocess
root=Path(__file__).resolve().parents[1]
client=Path(r'D:\srcgs\Client EP9')
spec=importlib.util.spec_from_file_location('pe',root/'Tools/Audit-GSDirectXExecutables.py')
pe=importlib.util.module_from_spec(spec);spec.loader.exec_module(pe)
probe=root/'Tools/X86DllLoadDiagnostic/probe.exe'
folders=[client/'Tools_x86/Legacy',client/'Tools_x86/VS2026']
report={'created_at':datetime.now().isoformat(),'applications_executed':False,'dll_load_tests':True,'folders':[]}
for folder in folders:
    exes=sorted(folder.glob('*.exe'));needed=set()
    for path in exes:
        info=pe.pe_info(path)
        assert info['machine']=='0x14c'
        needed.update(info['normal_imports'])
    checked=[]
    for name in sorted(needed,key=str.lower):
        if name.lower().startswith(('api-ms-','ext-ms-')):continue
        path=folder/name
        if not path.exists():path=Path(r'C:\Windows\SysWOW64')/name
        if not path.exists():
            found=sorted(Path(r'C:\Windows\WinSxS').glob('x86_microsoft.vc90.*/'+name))
            if found:path=found[-1]
        if not path.exists():
            checked.append({'dll':name,'status':'missing','expected_sdk_blocker':name.lower()=='libxl.dll' and folder.name=='VS2026'})
            continue
        info=pe.pe_info(path)
        if info['machine']!='0x14c':
            checked.append({'dll':name,'path':str(path),'status':'wrong_architecture'});continue
        result=subprocess.run([str(probe),str(folder/'ItemEdit.exe'),str(path)],capture_output=True,text=True,errors='replace',timeout=20)
        checked.append({'dll':name,'path':str(path),'machine':info['machine'],'status':'loaded' if result.returncode==0 else 'load_failed',
                        'result':result.stdout.strip(),'sha256':info['sha256']})
    report['folders'].append({'directory':str(folder),'executables':len(exes),'dlls':checked})
out=root/'Tools/isolated-tools-runtime-audit.json'
out.write_text(json.dumps(report,indent=2),encoding='utf-8')
for row in report['folders']:
    problems=[r for r in row['dlls'] if r['status']!='loaded']
    print(row['directory'],'DLLs:',len(row['dlls']),'problems:',json.dumps(problems))
