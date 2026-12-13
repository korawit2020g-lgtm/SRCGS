"""Build real SDK forwarding DLLs with installed VC90; never replace SDK logic."""
from pathlib import Path
from datetime import datetime
import os
import subprocess
import shutil
import json
import hashlib
import struct

root=Path(__file__).resolve().parents[1]
vc=Path(r'C:\Program Files (x86)\Microsoft Visual Studio 9.0\VC')
sdk=root.parent/'RanThirdParty/WindowsSDK_v6.1'
manifest_tool=Path(r'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\mt.exe')
source=root/'Tools/NativeSDKs/VendorX86'
output=root/'_Bin/x86/Release';output.mkdir(parents=True,exist_ok=True)
libs=root/'_Lib/x86/Release';libs.mkdir(parents=True,exist_ok=True)
env={k.upper():v for k,v in os.environ.items()}
env['PATH']=';'.join([str(vc/'bin'),str(vc.parent/'Common7/IDE'),str(sdk/'Bin'),env.get('PATH','')])
env['INCLUDE']=';'.join(str(p) for p in [vc/'include',vc/'atlmfc/include',sdk/'Include'])
env['LIB']=';'.join(str(p) for p in [vc/'lib',vc/'atlmfc/lib',sdk/'Lib'])
history=root/'Tools/BuildHistory';history.mkdir(exist_ok=True)
log=history/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+'vendor-wrappers-x86.log')
manifest=[]
with log.open('w',encoding='utf-8') as stream:
    for name,vendor in [('Apex90',root/'=Library/AHClientInterface.lib'),
                        ('VTC90',root/'=VTC/release/vt_launcher_mtdll_130719.lib')]:
        obj=root/'_Obj/x86/Release/VendorWrappers'/name;obj.mkdir(parents=True,exist_ok=True)
        dll=output/('GS_'+name+'.dll');importlib=libs/('GS_'+name+'.lib')
        for path in [dll,importlib]:
            if path.exists():
                backup=root/'Tools/Backups/20261004-vendor-wrappers-x86'/datetime.now().strftime('%H%M%S-%f')
                backup.mkdir(parents=True,exist_ok=True);shutil.copy2(path,backup/path.name)
        command=[str(vc/'bin/cl.exe'),'/nologo','/LD','/MD','/O2','/EHsc','/D_AFXDLL','/D_MBCS',
                 '/D_WIN32_WINNT=0x0601','/Fo'+str(obj/(name+'.obj')),'/Fd'+str(obj/(name+'.pdb')),
                 str(source/(name+'.cpp')),'/link','/MACHINE:X86','/DEF:'+str(source/(name+'.def')),
                 '/OUT:'+str(dll),'/IMPLIB:'+str(importlib),'/PDB:'+str(obj/(name+'-link.pdb')),
                 '/MANIFESTFILE:'+str(obj/(name+'.manifest')),str(vendor),
                 'user32.lib','gdi32.lib','advapi32.lib','shell32.lib','ole32.lib','oleaut32.lib',
                 'wininet.lib','ws2_32.lib','urlmon.lib']
        result=subprocess.run(command,cwd=root,env=env,stdout=stream,stderr=subprocess.STDOUT)
        stream.flush()
        if result.returncode:print('Build failed; log:',log);raise SystemExit(result.returncode)
        result=subprocess.run([str(manifest_tool),'-nologo','-manifest',str(obj/(name+'.manifest')),
                               '-outputresource:'+str(dll)+';#2'],env=env,stdout=stream,stderr=subprocess.STDOUT)
        if result.returncode:print('Manifest embedding failed; log:',log);raise SystemExit(result.returncode)
        data=dll.read_bytes();pe=struct.unpack_from('<I',data,0x3c)[0]
        if data[:2]!=b'MZ' or data[pe:pe+4]!=b'PE\0\0' or struct.unpack_from('<H',data,pe+4)[0]!=0x14c:
            raise SystemExit('SDK forwarding module is not native x86')
        manifest.append({'sdk':str(vendor),'sdk_sha256':hashlib.sha256(vendor.read_bytes()).hexdigest(),
                         'module':str(dll),'module_sha256':hashlib.sha256(data).hexdigest(),'machine':'0x14c',
                         'api_forwarded_unchanged':True,'runtime_verified':False})
    stream.write('Build succeeded. Original SDK libraries preserved.\n')
report=root/'Tools/vendor-wrappers-x86.json'
if report.exists():shutil.copy2(report,history/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+report.name))
report.write_text(json.dumps(manifest,indent=2),encoding='utf-8')
print('Real SDK x86 modules built:',len(manifest),'; log:',log)
