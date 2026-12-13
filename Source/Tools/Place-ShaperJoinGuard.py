from pathlib import Path
import shutil
from datetime import datetime
root=Path(__file__).resolve().parents[1];rel='RanLogicClient/LobyCharacter/GLLobyCharClient.cpp';path=root/rel
text=path.read_bytes().decode('latin1')
a=text.index('\tif (!GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsClass(pCharInfo->m_emClass))')
b=text.index('\tpGlobalStage->GetGameStage()->SetSelectChar( pCharInfo );',a)
guard=text[a:b]
assert a<text.index('bool GLLobyCharClient::JoinGame(')
text=text[:a]+text[b:]
a=text.index('bool GLLobyCharClient::JoinGame(')
b=text.index('\tpGlobalStage->GetGameStage()->SetSelectChar( pCharInfo );',a)
text=text[:b]+guard+text[b:]
backup=root/'Tools/Backups'/datetime.now().strftime('%Y%m%d-%H%M%S-shaper-join-placement')/rel
backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,backup)
path.write_bytes(text.encode('latin1'))
print('Join guard placed in JoinGame; lobby selection remains available')
