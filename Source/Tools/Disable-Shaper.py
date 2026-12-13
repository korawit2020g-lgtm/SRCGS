from pathlib import Path
from datetime import datetime
import shutil
root=Path(__file__).resolve().parents[1]
changes={}
def read(rel):
    b=(root/rel).read_bytes()
    encoding='utf-16' if b.startswith(b'\xff\xfe') else 'latin1'
    return b.decode(encoding),encoding
def replace(rel,old,new,count=1):
    text,encoding=changes.get(rel,read(rel))
    if text.count(old)!=count:raise RuntimeError(f'Unexpected count {rel}: {text.count(old)}; expected {count}')
    changes[rel]=(text.replace(old,new),encoding)
def include(rel,path):
    text,encoding=changes.get(rel,read(rel));pos=text.index('\r\n')+2
    changes[rel]=(text[:pos]+'#include "'+path+'"\r\n'+text[pos:],encoding)
rel='RanGfxUI/OuterInterface.h'
replace(rel,'void SetCreateActor(bool available) { m_bChaActor = available; }','void SetCreateActor(bool available) { m_bChaActor = FALSE; }')
replace(rel,'BOOL IsCreateActor() const { return m_bChaActor; }','BOOL IsCreateActor() const { return FALSE; }')
rel='RanGfxUI/OldUI/Interface/CreateCharacterMenu.cpp'
include(rel,'../../../RanLogic/Character/GLShaperAvailability.h')
old='\tif ( GLCONST_CHAR::wENABLE_NEW_CLASS == RESTRICT_SCIENTIST_NEW_CLASS\r\n\t\t|| GLCONST_CHAR::wENABLE_NEW_CLASS == RESTRICT_ASSASSIN_NEW_CLASS\r\n\t\t|| GLCONST_CHAR::wENABLE_NEW_CLASS == RESTRICT_TRICKER_NEW_CLASS \r\n\t\t)'
replace(rel,old,'\tif (!GLShaperAvailability::IsEnabled())')
for rel,header in [('RanLogicClient/GLGaeaClient.cpp','../RanLogic/Character/GLShaperAvailability.h'),('RanLogicClient/Stage/DxGlobalStage.cpp','../../RanLogic/Character/GLShaperAvailability.h')]:
    include(rel,header)
    old='for ( int i=0; i<GLCI_NUM_ACTOR; ++i )'
    replace(rel,old,'for ( int i=0; i<(GLShaperAvailability::IsEnabled() ? GLCI_NUM_ACTOR : GLCI_NUM_TRICKER); ++i )',2)
rel='RanLogicClient/Login/GLLoginClient.cpp'
include(rel,'../../RanLogic/Character/GLShaperAvailability.h')
replace(rel,'m_bChaRemainActor = bChaRemain;','m_bChaRemainActor = GLShaperAvailability::IsEnabled() && bChaRemain;')
rel='RanLogicClient/Stage/DxLobyStage.cpp'
include(rel,'../../RanLogic/Character/GLShaperAvailability.h')
replace(rel,'void DxLobyStage::SelCharClass ( WORD wIndex )\r\n{','void DxLobyStage::SelCharClass ( WORD wIndex )\r\n{\r\n\tif (!GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsIndex(wIndex))\r\n\t\treturn;')
rel='RanLogicClient/NetWork/s_NetClientMsg.cpp'
include(rel,'../../RanLogic/Character/GLShaperAvailability.h')
replace(rel,'\tconst char* strChaName )\r\n{\r\n\tNET_NEW_CHA MsgCA;','\tconst char* strChaName )\r\n{\r\n\tif (!GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsIndex(nIndex))\r\n\t\treturn -1;\r\n\tNET_NEW_CHA MsgCA;')
rel='RanLogicServer/Client/NetUser.cpp'
include(rel,'../../RanLogic/Character/GLShaperAvailability.h')
replace(rel,'m_bActor = bCreate;','m_bActor = GLShaperAvailability::IsEnabled() && bCreate;')
rel='RanLogicServer/Database/ODBC/s_COdbcUserGetUserInfo.cpp'
include(rel,'../../../RanLogic/Character/GLShaperAvailability.h')
text,_=read(rel);count=text.count('pMsg->bActor = bActor;')
if not count:raise RuntimeError('No Actor unlock messages found')
replace(rel,'pMsg->bActor = bActor;','pMsg->bActor = GLShaperAvailability::IsEnabled() && bActor;',count)
rel='RanLogicServer/Server/AgentServerMsg.cpp'
include(rel,'../../RanLogic/Character/GLShaperAvailability.h')
replace(rel,'\tChaClass = pPacket->nIndex;','\tChaClass = pPacket->nIndex;\r\n\tif (!GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsIndex(ChaClass))\r\n\t{\r\n\t\tnncfd.nResult = EM_CHA_NEW_FB_SUB_LENGTH;\r\n\t\tnncfd.nChaNum = 0;\r\n\t\tSendClient(dwClient, &nncfd);\r\n\t\tsc::writeLogInfo("MsgCreateCharacter: Shaper is disabled");\r\n\t\treturn;\r\n\t}')
text,enc=changes[rel]
a=text.index('\tcase RESTRICT_ACTOR_NEW_CLASS:');b=text.index('    case NO_RESTRICT_NEW_CLASS:',a)
block=text[a:b]
if block.count('GLCI_NUM_ACTOR')!=1:raise RuntimeError('Unexpected class limit block')
changes[rel]=(text[:a]+block.replace('GLCI_NUM_ACTOR','GLCI_NUM_TRICKER')+text[b:],enc)
backup=root/'Tools/Backups'/datetime.now().strftime('%Y%m%d-%H%M%S-disable-shaper')
for rel,(text,encoding) in changes.items():
    src=root/rel;saved=backup/rel;saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,saved)
for rel,(text,encoding) in changes.items():(root/rel).write_bytes(text.encode(encoding))
print('Patched:',len(changes),'files; Actor unlock response sites:',count)
print('Backup:',backup)
