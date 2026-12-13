"""Copy only matching supplied x86 PhysX runtime DLLs to the isolated tools folder."""
from pathlib import Path
from datetime import datetime
import struct
import hashlib
import json
import shutil
import stat

root=Path(__file__).resolve().parents[1]
if root!=Path(r'D:\srcgs\SourceGS64bit\Source'):raise SystemExit('Unexpected workspace')
source=root.parent/'RanThirdParty/PhysX_3_2/Bin/win32'
output=root/'_Bin/x86/Release'
output.mkdir(parents=True,exist_ok=True)
rows=[]
for name in ['PhysX3_x86.dll','PhysX3Common_x86.dll','PhysX3Cooking_x86.dll']:
    src=source/name;data=src.read_bytes();pos=struct.unpack_from('<I',data,0x3c)[0]
    if data[:2]!=b'MZ' or data[pos:pos+4]!=b'PE\0\0' or struct.unpack_from('<H',data,pos+4)[0]!=0x14c:
        raise SystemExit('Runtime is not x86: '+str(src))
    dst=output/name
    if dst.exists() and dst.read_bytes()!=data:
        backup=root/'Tools/Backups/20261004-tools-runtime-x86'/datetime.now().strftime('%H%M%S-%f')
        backup.mkdir(parents=True,exist_ok=True);shutil.copy2(dst,backup/name)
        dst.chmod(dst.stat().st_mode|stat.S_IWRITE)
    if not dst.exists() or dst.read_bytes()!=data:shutil.copy2(src,dst)
    rows.append({'source':str(src),'destination':str(dst),'machine':'0x14c','sha256':hashlib.sha256(data).hexdigest()})
report=root/'Tools/tools-runtime-x86-staging.json'
if report.exists():
    backup=root/'Tools/BuildHistory'/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+report.name)
    shutil.copy2(report,backup)
report.write_text(json.dumps(rows,indent=2),encoding='utf-8')
print('Matching x86 PhysX runtime DLLs staged:',len(rows),'; application execution not verified.')
