"""Stage supplied PhysX/D3DX43 x64 runtime DLLs; preserve any prior output."""
from pathlib import Path
from datetime import datetime
import hashlib,json,shutil,struct,stat
root=Path(__file__).resolve().parents[1]
if root != Path(r'D:\srcgs\SourceGS64bit\Source'):
    raise SystemExit('Unexpected source root')
source=root.parent/'RanThirdParty/PhysX_3_2/Bin/win64'
output=root/'_Bin/x64/Release'
output.mkdir(parents=True,exist_ok=True)
rows=[]
runtime_sources=[source/name for name in ['PhysX3_x64.dll','PhysX3Common_x64.dll','PhysX3Cooking_x64.dll']]
runtime_sources.append(root.parent/'RanThirdParty/DirectX43/bin/x64/D3DX9_43.dll')
runtime_sources.append(root.parent/'RanThirdParty/DirectX43/bin/x64/D3DCompiler_43.dll')
runtime_sources.append(Path(r'C:\Windows\System32\VCRUNTIME140.dll'))
for src in runtime_sources:
    name=src.name
    data=src.read_bytes()
    if data[:2]!=b'MZ':raise SystemExit('Not PE: '+str(src))
    pos=struct.unpack_from('<I',data,0x3c)[0]
    if data[pos:pos+4]!=b'PE\0\0' or struct.unpack_from('<H',data,pos+4)[0]!=0x8664:
        raise SystemExit('Not native x64: '+str(src))
    dst=output/name
    if dst.exists() and dst.read_bytes()!=data:
        backup=root/'Tools/Backups/20261004-native-runtime'/datetime.now().strftime('%H%M%S%f')
        backup.mkdir(parents=True,exist_ok=True)
        shutil.copy2(dst,backup/name)
        dst.chmod(dst.stat().st_mode | stat.S_IWRITE)
    if not dst.exists() or dst.read_bytes()!=data:shutil.copy2(src,dst)
    rows.append({'source':str(src),'destination':str(dst),'machine':'0x8664',
                 'sha256':hashlib.sha256(data).hexdigest(),'runtime_executed':False})
(root/'Tools/native-runtime-staging.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
print('Matching native PhysX/D3DX43/VC runtime DLLs staged:',len(rows))
