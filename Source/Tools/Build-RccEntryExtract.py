from pathlib import Path
from datetime import datetime
import os, shutil, subprocess
root = Path(__file__).resolve().parents[1]
build = root/'Tools/RccExtractBuild'
build.mkdir(exist_ok=True)
exe = root/'Tools/RccEntryExtract.exe'
if exe.exists():
    history = root/'Tools/BuildHistory'; history.mkdir(exist_ok=True)
    shutil.copy2(exe, history/(datetime.now().strftime('%Y%m%d-%H%M%S-')+exe.name))
sources = ['Tools/RccEntryExtract.cpp','=zlib/zip.c','=zlib/unzip.c','=zlib/ioapi.c','=zlib/iowin32.c']
vc = Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk = Path(r'C:\Program Files (x86)\Windows Kits\10'); version = '10.0.26100.0'
env = {k.upper():v for k,v in os.environ.items()}
env['INCLUDE'] = ';'.join(str(p) for p in [vc/'include',sdk/'Include'/version/'ucrt',sdk/'Include'/version/'shared',sdk/'Include'/version/'um'])
env['LIB'] = ';'.join(str(p) for p in [vc/'lib/x64',sdk/'Lib'/version/'ucrt/x64',sdk/'Lib'/version/'um/x64'])
env['PATH'] = str(vc/'bin/Hostx64/x64')+';'+env['PATH']
command = [str(vc/'bin/Hostx64/x64/cl.exe'), '/nologo','/MD','/O2','/EHsc','/std:c++14',
    '/D_WIN32_WINNT=0x0601','/D_CRT_SECURE_NO_WARNINGS','/DWIN32']
command += [str(root/s) for s in sources]
command += ['/Fo'+str(build)+'\\','/Fe'+str(exe),'/link',str(root/'_Lib/x64/Release/zlibS-x64.lib'),'bcrypt.lib','/NODEFAULTLIB:LIBCMT']
result = subprocess.run(command, cwd=root, env=env, capture_output=True)
log = build/'build.log'; log.write_bytes(result.stdout+result.stderr)
print((result.stdout+result.stderr).decode('utf-8',errors='replace')[-6000:])
print('Log:',log)
raise SystemExit(result.returncode)
