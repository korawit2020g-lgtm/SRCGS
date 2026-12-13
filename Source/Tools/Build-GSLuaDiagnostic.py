"""Build a native read-only Lua chunk loader against this project's real library."""
from pathlib import Path
import os, subprocess

root = Path(__file__).resolve().parents[1]
vc = Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk = Path(r'C:\Program Files (x86)\Windows Kits\10')
version = '10.0.26100.0'
env = {key.upper(): value for key, value in os.environ.items()}
env['INCLUDE'] = ';'.join(map(str, [vc/'include'] + [sdk/'Include'/version/p for p in ('ucrt', 'shared', 'um')]))
env['LIB'] = ';'.join(map(str, [vc/'lib/x64'] + [sdk/'Lib'/version/p/'x64' for p in ('ucrt', 'um')]))
out = root/'Tools/LuaChunkDiagnostic'
out.mkdir(exist_ok=True)
command = [str(vc/'bin/Hostx64/x64/cl.exe'), '/nologo', '/MD', '/EHsc',
           str(root/'Tools/LuaChunkDiagnostic.cpp'),
           '/Fo'+str(out/'loader.obj'), '/Fe'+str(out/'loader.exe'),
           str(root/'_Lib/x64/Release/LuaPlus.lib'), '/link', '/MACHINE:X64']
raise SystemExit(subprocess.run(command, cwd=out, env=env).returncode)
