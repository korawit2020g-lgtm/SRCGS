from pathlib import Path
from datetime import datetime
import shutil,re
root=Path(__file__).resolve().parents[1]
backup=root/'Tools/Backups'/datetime.now().strftime('%Y%m%d-%H%M%S-frame-material-disk-sizes')
specs=[('DxEffectMultiTex.h','DXMATERIAL_MULTITEX_OLD',332),('DxEffectGlow.h','DXUSERMATERIAL_OLD',536),('DxEffectNeon.h','DXMATERIAL_NEON_OLD',552),('DxEffectSpecReflect.h','DXMATERIAL_SPECREFLECT_OLD',528),('DxEffectSpecular2.h','DXMATERIAL_SPEC2_OLD',528)]
pending=[]
for filename,name,size in specs:
    path=root/'EngineLib/DxEffect/Frame'/filename
    text=path.read_bytes().decode('latin1')
    a=text.index('struct '+name+'\r\n');b=text.index('\r\n};',a)+4
    old=text[a:b]
    new=re.sub(r'VOID\*(\s+pTemp[12]?;)',r'DWORD\1',old)
    if new==old:raise SystemExit('Already patched or unexpected declaration: '+name)
    new+='\r\n// Legacy file size hints must describe x86 disk bytes on every platform.\r\nstatic_assert(sizeof('+name+') == '+str(size)+', "Legacy frame material disk size changed");'
    pending.append((path,text[:a]+new+text[b:]))
backup.mkdir(parents=True)
for path,text in pending:
    shutil.copy2(path,backup/path.name)
    path.write_bytes(text.encode('latin1'))
print('Patched five frame material size-hint structures; backup:',backup)
