from pathlib import Path
import shutil
from datetime import datetime
root=Path(__file__).resolve().parents[1]
rel='RanLogicClient/LobyCharacter/GLLobyCharClient.cpp'
path=root/rel;text=path.read_bytes().decode('latin1')
a=text.index('\tif (!GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsClass(pCharInfo->m_emClass))')
b=text.index('\tpGlobalStage->GetGameStage()->SetSelectChar( pCharInfo );',a)
guard=text[a:b]
marker='\tBOOL bNew = 2 == GLWidgetScript::GetInstance().m_pGaeaClient->GetUse2ndPass() ? TRUE : FALSE;'
assert text.count(marker)==1
backup=root/'Tools/Backups'/datetime.now().strftime('%Y%m%d-%H%M%S-disable-shaper-second-password')/rel
backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,backup)
path.write_bytes(text.replace(marker,guard+marker,1).encode('latin1'))
print('Blocked Shaper join using second password')
