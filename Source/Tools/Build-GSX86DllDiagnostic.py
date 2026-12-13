from pathlib import Path
import os,subprocess
root=Path(__file__).resolve().parents[1]
vc=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk=Path(r'C:\Program Files (x86)\Windows Kits\10');ver='10.0.26100.0'
out=root/'Tools/X86DllLoadDiagnostic';out.mkdir(exist_ok=True)
env={k.upper():v for k,v in os.environ.items()}
env['INCLUDE']=';'.join(map(str,[vc/'include']+[sdk/'Include'/ver/p for p in ('ucrt','shared','um')]))
env['LIB']=';'.join(map(str,[vc/'lib/x86']+[sdk/'Lib'/ver/p/'x86' for p in ('ucrt','um')]))
cmd=[str(vc/'bin/Hostx64/x86/cl.exe'),'/nologo','/MT','/EHsc',str(root/'Tools/X86DllLoadDiagnostic.cpp'),
     '/Fo'+str(out/'probe.obj'),'/Fe'+str(out/'probe.exe'),'/link','/MACHINE:X86','/SUBSYSTEM:CONSOLE']
p=subprocess.run(cmd,cwd=out,env=env,capture_output=True,text=True,errors='replace')
(out/'build.log').write_text(p.stdout+p.stderr,encoding='utf-8');print(p.stdout,p.stderr)
raise SystemExit(p.returncode)
