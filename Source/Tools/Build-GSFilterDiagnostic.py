"""Link a read-only native probe to the project's actual ZIP/string/XML library."""
from pathlib import Path
import os,subprocess

root=Path(__file__).resolve().parents[1]
vc=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk=Path(r'C:\Program Files (x86)\Windows Kits\10')
version='10.0.26100.0'
env={key.upper():value for key,value in os.environ.items()}
env['INCLUDE']=';'.join(map(str,[vc/'include',vc/'atlmfc/include',root.parent/'RanThirdParty/boost_1_56']+
                          [sdk/'Include'/version/p for p in ('ucrt','shared','um')]))
env['LIB']=';'.join(map(str,[vc/'lib/x64',vc/'atlmfc/lib/x64',root/'_Lib/x64/Release']+
                      [sdk/'Lib'/version/p/'x64' for p in ('ucrt','um')]))
out=root/'Tools/FilterXmlDiagnostic';out.mkdir(exist_ok=True)
libs=['SigmaCore.lib','zlibS-x64.lib','libeay32_native.lib','ssleay32_native.lib',
      'cryptlib.lib','LuaPlus.lib','BugTrap-x64.lib','dbghelp.lib','Lzo.lib',
      'crypt32.lib','ws2_32.lib','winmm.lib','version.lib']
libs.extend(str(path) for path in (root.parent/'RanThirdParty/boost_1_56/stage-v145-x64/lib').glob('*.lib'))
command=[str(vc/'bin/Hostx64/x64/cl.exe'),'/nologo','/MD','/EHsc','/DNDEBUG','/D_AFXDLL','/D_MBCS',
         '/D_WIN32_WINNT=0x0601','/DWINVER=0x0601','/DBOOST_LIB_TOOLSET="vc145"',
         '/D_SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS',str(root/'Tools/FilterXmlDiagnostic.cpp'),
         '/Fo'+str(out/'probe.obj'),'/Fe'+str(out/'probe.exe'),'/link','/MACHINE:X64','/SUBSYSTEM:CONSOLE',*libs]
result=subprocess.run(command,cwd=out,env=env,capture_output=True,text=True,errors='replace')
(out/'build.log').write_text(result.stdout+result.stderr,encoding='utf-8')
print(result.stdout[-6000:]);print(result.stderr[-1500:])
raise SystemExit(result.returncode)
