from pathlib import Path
from datetime import datetime
import shutil,re

root=Path(__file__).resolve().parents[1]
p=root/'EngineLib/DxMeshs/SkinMesh/DxMaterial.h'
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-legacy-skin-material-layout')
backup.mkdir(parents=True)
shutil.copy2(p,backup/'DxMaterial.h')
for rel in ('_Bin/x64/Release/Game.exe','_Bin/x64/Release/Game.pdb'):
 dest=backup/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dest)
s=p.read_bytes().decode('latin1')
for name,size,offset in [('DXMATERIAL_SPECULAR',528,8),('DXMATERIAL_CHAR_EFF_100',532,12),('DXMATERIAL_CHAR_EFF_OLD',596,76)]:
 a=s.index('struct '+name+'\r\n');b=s.index('\r\n};',a)+len('\r\n};')
 section=s[a:b]
 if len(re.findall(r'VOID\*\s+pTemp;',section))!=1:raise RuntimeError('Unexpected disk struct '+name)
 section=re.sub(r'VOID\*\s+pTemp;', 'DWORD   pTemp; // Reserved 32-bit value in legacy asset files; never a runtime pointer.',section)
 section=section.replace('pTemp(NULL)','pTemp(0)')
 section+='\r\nstatic_assert(sizeof('+name+') == '+str(size)+', "Legacy material disk layout must match x86 assets");'
 section+='\r\nstatic_assert(offsetof('+name+', szTexture) == '+str(offset)+', "Legacy material texture offset");'
 s=s[:a]+section+s[b:]
s=s.replace('#include <string>','#include <string>\r\n#include <cstddef>',1)
p.write_bytes(s.encode('latin1'))
print('Backup:',backup)
