from pathlib import Path
import os,subprocess,re

root=Path(__file__).resolve().parents[1]
out=root/'Tools/ShaderCompilerDiagnostic/MonsterOutfit'
vc=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk=Path(r'C:\Program Files (x86)\Windows Kits\10');version='10.0.26100.0'
env={k.upper():v for k,v in os.environ.items()}
env['INCLUDE']=';'.join(map(str,[out,vc/'include',root.parent/'RanThirdParty/DirectX/Include']+[sdk/'Include'/version/p for p in ('ucrt','shared','um')]))
env['LIB']=';'.join(map(str,[vc/'lib/x64']+[sdk/'Lib'/version/p/'x64' for p in ('ucrt','um')]))
original=sorted((root/'Tools/Backups').glob('*-legacy-skin-material-layout'))[-1]/'DxMaterial.h'
for mode,path in [('legacy',original),('fixed',root/'EngineLib/DxMeshs/SkinMesh/DxMaterial.h')]:
 s=path.read_bytes().decode('latin1');parts=[]
 for name in ('DXMATERIAL_SPECULAR','DXMATERIAL_CHAR_EFF_100','DXMATERIAL_CHAR_EFF_OLD'):
  a=s.index('struct '+name+'\r\n');b=s.index('\r\n};',a)+len('\r\n};');parts.append(s[a:b])
 # Compile the actual three disk structure declarations, excluding unrelated runtime headers.
 (out/'LegacyMaterialDiskTypes.h').write_bytes('\r\n'.join(parts).encode('latin1'))
 exe=out/('legacy-material-'+mode+'.exe')
 command=[str(vc/'bin/Hostx64/x64/cl.exe'),'/nologo','/MD','/EHsc',str(root/'Tools/LegacyMaterialLayoutDiagnostic.cpp'),'/Fo'+str(out/('legacy-material-'+mode+'.obj')),'/Fe'+str(exe)]
 result=subprocess.run(command,cwd=out,env=env,capture_output=True,text=True,errors='replace')
 (out/('legacy-material-'+mode+'-build.log')).write_text(result.stdout+result.stderr,encoding='utf-8')
 if result.returncode:print(result.stdout);raise SystemExit(result.returncode)
 result=subprocess.run([str(exe),str(root.parents[1]/'Client_Player_x64/Data/SkinObject/mob_cw_01.cps')],cwd=out,capture_output=True,text=True,errors='replace')
 (out/('legacy-material-'+mode+'.log')).write_text(result.stdout,encoding='utf-8')
 print(mode,'exit',result.returncode);print(result.stdout)
 if mode=='legacy' and result.returncode!=5:raise RuntimeError('Legacy failure was not reproduced')
 if mode=='fixed' and result.returncode!=0:raise RuntimeError('Fixed parser did not pass')
