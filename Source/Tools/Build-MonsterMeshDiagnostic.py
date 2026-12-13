from pathlib import Path
import os, shutil, subprocess
root=Path(__file__).resolve().parents[1]
vc=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk=Path(r'C:\Program Files (x86)\Windows Kits\10');version='10.0.26100.0'
out=root/'Tools/ShaderCompilerDiagnostic/MonsterOutfit'
env={k.upper():v for k,v in os.environ.items()}
env['INCLUDE']=';'.join(map(str,[vc/'include',root.parent/'RanThirdParty/DirectX/Include']+[sdk/'Include'/version/p for p in ('ucrt','shared','um')]))
env['LIB']=';'.join(map(str,[vc/'lib/x64']+[sdk/'Lib'/version/p/'x64' for p in ('ucrt','um')]))
result=subprocess.run([str(vc/'bin/Hostx64/x64/cl.exe'),'/nologo','/MD','/EHsc',str(root/'Tools/MonsterMeshDiagnostic.cpp'),'/Fo'+str(out/'monster-mesh.obj'),'/Fe'+str(out/'monster-mesh.exe'),'/link','d3d9.lib','user32.lib',str(root.parent/'RanThirdParty/DirectX43/lib/x64/d3dx9.lib')],env=env,cwd=out,capture_output=True,text=True)
(out/'monster-mesh-build.log').write_text(result.stdout+result.stderr,encoding='utf-8')
print(result.stdout,result.stderr)
if result.returncode:raise SystemExit(result.returncode)
for name in ('D3DX9_43.dll','D3DCompiler_43.dll'):
 shutil.copy2(root/'_Bin/x64/Release'/name,out/name)
