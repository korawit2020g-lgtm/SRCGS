from pathlib import Path
import os, subprocess, shutil
root = Path(__file__).resolve().parents[1]
vc = Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk = Path(r'C:\Program Files (x86)\Windows Kits\10')
ver = '10.0.26100.0'
out = root / 'Tools/ShaderCompilerDiagnostic'
out.mkdir(exist_ok=True)
env = {k.upper(): v for k, v in os.environ.items()}
env['INCLUDE'] = ';'.join(map(str, [vc/'include', root.parent/'RanThirdParty/DirectX/Include'] +
                            [sdk/'Include'/ver/p for p in ('ucrt','shared','um')]))
env['LIB'] = ';'.join(map(str, [vc/'lib/x64'] + [sdk/'Lib'/ver/p/'x64' for p in ('ucrt','um')]))
cmd = [str(vc/'bin/Hostx64/x64/cl.exe'), '/nologo', '/MD', '/EHsc',
       str(root/'Tools/ShaderCompilerDiagnostic.cpp'), '/Fo'+str(out/'probe.obj'),
       '/Fe'+str(out/'probe.exe'), '/link', '/MACHINE:X64', '/SUBSYSTEM:CONSOLE',
       str(root.parent/'RanThirdParty/DirectX43/lib/x64/d3dx9.lib')]
result = subprocess.run(cmd, cwd=out, env=env, capture_output=True, text=True, errors='replace')
(out/'build.log').write_text(result.stdout+result.stderr, encoding='utf-8')
print(result.stdout, result.stderr)
if result.returncode: raise SystemExit(result.returncode)
for name in ('D3DX9_43.dll','D3DCompiler_43.dll','VCRUNTIME140.dll'):
    shutil.copy2(root/'_Bin/x64/Release'/name, out/name)
