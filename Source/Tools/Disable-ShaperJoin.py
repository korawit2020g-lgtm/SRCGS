from pathlib import Path
from datetime import datetime
import shutil
root=Path(__file__).resolve().parents[1]
backup=root/'Tools/Backups'/datetime.now().strftime('%Y%m%d-%H%M%S-disable-shaper-join')
changes={}
rel='RanLogicServer/Server/AgentServerMsgGameJoin.cpp'
text=(root/rel).read_bytes().decode('latin1')
text=text.replace('#include "../pch.h"','#include "../pch.h"\r\n#include "../../RanLogic/Character/GLShaperAvailability.h"',1)
old='\t// strcpy ( pCHAR_DATA->m_szUserName, m_pClientManager->GetUserID(dwClientID) );'
new='''\tif (!GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsClass(pCHAR_DATA->m_emClass))
\t{
\t\tGLMSG::SNETLOBBY_CHARJOIN_FB feedback;
\t\tfeedback.dwChaNum = dwCharNum;
\t\tfeedback.emCharJoinFB = EMCJOIN_FB_BLOCK_CLASS;
\t\tSendClient(ClientSlot, &feedback);
\t\tsc::writeLogInfo("MsgAgentReqJoinDA: Shaper is disabled");
\t\treturn;
\t}

'''.replace('\n','\r\n')+old
if text.count(old)!=1:raise RuntimeError('Unexpected Agent join pattern')
changes[rel]=text.replace(old,new,1)
rel='RanLogicClient/LobyCharacter/GLLobyCharClient.cpp'
text=(root/rel).read_bytes().decode('latin1')
pos=text.index('\r\n')+2;text=text[:pos]+'#include "../../RanLogic/Character/GLShaperAvailability.h"\r\n'+text[pos:]
old='\tpGlobalStage->GetGameStage()->SetSelectChar( pCharInfo );'
new='''\tif (!GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsClass(pCharInfo->m_emClass))
\t{
\t\tpGlobalStage->GetLobyStage()->m_bGameJoin = FALSE;
\t\tGLMSG::SNETLOBBY_CHARJOIN_FB feedback;
\t\tfeedback.dwChaNum = pCharInfo->m_dwCharID;
\t\tfeedback.emCharJoinFB = EMCJOIN_FB_BLOCK_CLASS;
\t\tpGlobalStage->GetLobyStage()->MsgProcess(&feedback);
\t\treturn false;
\t}

'''.replace('\n','\r\n')+old
if text.count(old)!=2:raise RuntimeError('Unexpected Client join pattern')
changes[rel]=text.replace(old,new,1)
for rel,text in changes.items():
    saved=backup/rel;saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,saved)
for rel,text in changes.items():(root/rel).write_bytes(text.encode('latin1'))
print('Blocked Shaper join in client and Agent; backup:',backup)
