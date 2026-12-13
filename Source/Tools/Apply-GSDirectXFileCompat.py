"""Reuse the EP9 native DirectXFile adapter and D3DX43 runtime, with backups."""
from pathlib import Path
from datetime import datetime
import hashlib,json,re,shutil,struct

root=Path(__file__).resolve().parents[1]
reference=Path(r'D:\srcep9x64\SourceCode\SourceCode\Lib_Engine\DxCommon9\DirectXFileCompat.cpp')
package=Path(r'D:\srcep9x64\third_party\Microsoft.DXSDK.D3DX.9.29.952.8\build\native')
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-directx-file-compat')
backup.mkdir(parents=True)
changes={}
def prepare(path,data):
    if path.exists() and path.read_bytes()==data:return
    if path.exists():
        dst=backup/path.relative_to(root.parent)
        dst.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(path,dst)
    changes[path]=data

adapter=reference.read_text(encoding='utf-8-sig')
adapter=adapter.replace('#include "stdafx.h"','#include "../pch.h"')
adapter=adapter.replace('=DXInclude/','=DX_Include/')
prepare(root/'EngineLib/DxCommon9/DirectXFileCompat.cpp',adapter.replace('\n','\r\n').encode('utf-8'))
parser=root/'EngineLib/DxMeshs/FrameMesh/XParser.cpp'
data=parser.read_bytes()
anchor=b'#include "pch.h"\r\n'
if data.count(anchor)!=1:raise SystemExit('Unexpected XParser source')
extra=b'\r\n#ifdef _WIN64\r\n// Native compatibility implementation follows the srcep9 x64 port.\r\n#include "../../DxCommon9/DirectXFileCompat.cpp"\r\n#endif\r\n'
if b'DirectXFileCompat.cpp' in data:raise SystemExit('Already applied')
prepare(parser,data.replace(anchor,anchor+extra,1))

lib_dst=root.parent/'RanThirdParty/DirectX43/lib/x64/d3dx9.lib'
prepare(lib_dst,(package/'release/lib/x64/d3dx9.lib').read_bytes())
dll=Path(r'D:\srcep9x64\SourceCode\SourceCode\_Bin\Release\D3DX9_43.dll')
dll_data=dll.read_bytes();offset=struct.unpack_from('<I',dll_data,60)[0]
if dll_data[:2]!=b'MZ' or struct.unpack_from('<H',dll_data,offset+4)[0]!=0x8664:
    raise SystemExit('Reference D3DX43 runtime is not x64')
runtime=root.parent/'RanThirdParty/DirectX43/bin/x64/D3DX9_43.dll'
prepare(runtime,dll_data)
prepare(root/'_Bin/x64/Release/D3DX9_43.dll',dll_data)

# Native projects use D3DX43; the independent x86 projects keep their old inputs.
hash_file=root/'Tools/conversion-generated-hashes.json'
hashes=json.loads(hash_file.read_text())
for name in hashes:
    if not name.endswith('.vcxproj'):continue
    path=root/name
    text=path.read_text(encoding='utf-8-sig')
    def replace_deps(m):
        result=[]
        for value in m[1].split(';'):
            if re.search(r'd3dxof\.lib',value,re.I):continue
            if re.search(r'(?:[\\/])d3dx9\.lib"?$',value,re.I):
                value='"$(SolutionDir)..\\RanThirdParty\\DirectX43\\lib\\x64\\d3dx9.lib"'
            result.append(value)
        return '<AdditionalDependencies>'+';'.join(result)+'</AdditionalDependencies>'
    revised=re.sub(r'<AdditionalDependencies>(.*?)</AdditionalDependencies>',replace_deps,text)
    if revised!=text:
        payload=revised.replace('\n','\r\n').encode('utf-8')
        prepare(path,payload)
        hashes[name]=hashlib.sha256(payload).hexdigest()
prepare(hash_file,json.dumps(hashes,indent=2).encode('utf-8'))

converter=root/'Tools/Convert-GSProjects.py'
text=converter.read_text(encoding='utf-8-sig')
anchor='        prepared.append((output, xml_bytes(doc)))'
insertion='''        # Native DirectXFile support follows EP9 and does not load legacy d3dxof.dll.
        for native_dx_deps in doc.iter('{' + NS + '}AdditionalDependencies'):
            values = []
            for value in (native_dx_deps.text or '').split(';'):
                if re.search(r'd3dxof\\.lib', value, re.I):
                    continue
                if re.search(r'(?:[\\\\/])d3dx9\\.lib"?$', value, re.I):
                    value = '"$(SolutionDir)..\\\\RanThirdParty\\\\DirectX43\\\\lib\\\\x64\\\\d3dx9.lib"'
                values.append(value)
            native_dx_deps.text = ';'.join(values)
'''
if text.count(anchor)!=1:raise SystemExit('Unexpected converter')
prepare(converter,text.replace(anchor,insertion+anchor,1).replace('\n','\r\n').encode('utf-8'))

for name in ['AgentServer.exe','FieldServer.exe','LoginServer.exe','SessionServer.exe','Game.exe','Emulator.exe']:
    src=root/'_Bin/x64/Release'/name
    if src.exists():
        dest=backup/'executables'/name
        dest.parent.mkdir(exist_ok=True)
        shutil.copy2(src,dest)

rows=[]
for path,data in changes.items():
    before=hashlib.sha256(path.read_bytes()).hexdigest() if path.exists() else None
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(data)
    rows.append({'path':str(path),'before_sha256':before,'after_sha256':hashlib.sha256(data).hexdigest()})
(backup/'manifest.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
origin={'adapter_reference':str(reference),'adapter_reference_sha256':hashlib.sha256(reference.read_bytes()).hexdigest(),
        'library_reference':str(package/'release/lib/x64/d3dx9.lib'),
        'runtime_reference':str(dll),'runtime_machine':'0x8664','runtime_sha256':hashlib.sha256(dll_data).hexdigest(),
        'backup':str(backup),'original_x86_projects_changed':False}
(root/'Tools/directx-file-compat-origin.json').write_text(json.dumps(origin,indent=2),encoding='utf-8')
print('Applied EP9 DirectXFile/D3DX43 compatibility; backup:',backup)
