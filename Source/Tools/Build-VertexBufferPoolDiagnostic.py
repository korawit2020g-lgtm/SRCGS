from pathlib import Path
import os, subprocess
root=Path(__file__).resolve().parents[1]
vc=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk=Path(r'C:\Program Files (x86)\Windows Kits\10');ver='10.0.26100.0'
out=root/'Tools/ShaderCompilerDiagnostic/Lobby';out.mkdir(exist_ok=True)
env={k.upper():v for k,v in os.environ.items()}
env['INCLUDE']=';'.join(map(str,[vc/'include',root.parent/'RanThirdParty/DirectX/Include']+[sdk/'Include'/ver/p for p in ('ucrt','shared','um')]))
env['LIB']=';'.join(map(str,[vc/'lib/x64']+[sdk/'Lib'/ver/p/'x64' for p in ('ucrt','um')]))
result=subprocess.run([str(vc/'bin/Hostx64/x64/cl.exe'),'/nologo','/MD','/EHsc',str(root/'Tools/VertexBufferPoolDiagnostic.cpp'),'/Fo'+str(out/'buffer-pools.obj'),'/Fe'+str(out/'buffer-pools.exe'),'/link','d3d9.lib','user32.lib'],env=env,cwd=out,capture_output=True,text=True)
print(result.stdout,result.stderr)
if result.returncode:raise SystemExit(result.returncode)
result=subprocess.run([str(out/'buffer-pools.exe')],capture_output=True,text=True)
(out/'buffer-pools.log').write_text(result.stdout+result.stderr,encoding='utf-8')
print(result.stdout,result.stderr)
raise SystemExit(result.returncode)
