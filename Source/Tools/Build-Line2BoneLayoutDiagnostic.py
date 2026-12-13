from pathlib import Path
import os, subprocess
root=Path(__file__).resolve().parents[1]
out=root/'Tools/GraphicsAssetAudit-20261006'
header=(root/'EngineLib/DxEffect/Char/DxEffCharLine2BoneEff.h').read_bytes().decode('latin1')
parts=['#define BONELISTEFF_TEXNAME_SIZE 64\nstruct EFFCHAR_PROPERTY {};']
common=(root/'EngineLib/DxEffect/Char/DxEffChar.h').read_bytes().decode('latin1')
a=common.index('template < class T > class CMinMax');b=common.index('\r\n};',a)+4
parts.append(common[a:b])
for name in ['EFFCHAR_PROPERTY_LINE2BONEEFF_0100','EFFCHAR_PROPERTY_LINE2BONEEFF_0101','EFFCHAR_PROPERTY_LINE2BONEEFF']:
    a=header.index('struct '+name+' :');b=header.index('\r\n};',a)+4;parts.append(header[a:b])
(out/'Line2BoneRuntimeTypes.h').write_bytes('\r\n'.join(parts).encode('latin1'))
frame=['#define D3DMATERIALQ D3DMATERIAL9']
for filename,name in [('DxEffectMultiTex.h','DXMATERIAL_MULTITEX_OLD'),('DxEffectGlow.h','DXUSERMATERIAL_OLD'),('DxEffectNeon.h','DXMATERIAL_NEON_OLD'),('DxEffectSpecReflect.h','DXMATERIAL_SPECREFLECT_OLD'),('DxEffectSpecular2.h','DXMATERIAL_SPEC2_OLD')]:
    text=(root/'EngineLib/DxEffect/Frame'/filename).read_bytes().decode('latin1')
    a=text.index('struct '+name+'\r\n');b=text.index('\r\n};',a)+4;frame.append(text[a:b])
(out/'FrameMaterialDiskTypes.h').write_bytes('\r\n'.join(frame).encode('latin1'))
vc=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk=Path(r'C:\Program Files (x86)\Windows Kits\10'); ver='10.0.26100.0'
for arch in ['x86','x64']:
    env={k.upper():v for k,v in os.environ.items()}
    env['INCLUDE']=';'.join(map(str,[out,vc/'include',root.parent/'RanThirdParty/DirectX/Include']+[sdk/'Include'/ver/p for p in ['ucrt','shared','um']]))
    env['LIB']=';'.join(map(str,[vc/'lib'/arch]+[sdk/'Lib'/ver/p/arch for p in ['ucrt','um']]))
    exe=out/('line2bone-'+arch+'.exe')
    cmd=[str(vc/'bin/Hostx64'/arch/'cl.exe'),'/nologo','/MD','/EHsc',str(root/'Tools/Line2BoneLayoutDiagnostic.cpp'),'/Fo'+str(out/('line2bone-'+arch+'.obj')),'/Fe'+str(exe)]
    r=subprocess.run(cmd,cwd=out,env=env,capture_output=True)
    (out/('line2bone-'+arch+'-build.log')).write_bytes(r.stdout+r.stderr)
    if r.returncode:print((r.stdout+r.stderr).decode(errors='replace'));raise SystemExit(r.returncode)
    r=subprocess.run([str(exe),str(out/'line2bone-fixtures.tsv')],capture_output=True)
    (out/('line2bone-'+arch+'.log')).write_bytes(r.stdout+r.stderr)
    print(r.stdout.decode(errors='replace'))
    if r.returncode:raise SystemExit(r.returncode)
