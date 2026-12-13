from pathlib import Path
from datetime import datetime
import shutil
root=Path(__file__).resolve().parents[1]
backup=root/'Tools/Backups'/datetime.now().strftime('%Y%m%d-%H%M%S-disable-shaper-legacy-ui-join')
for rel,functions in [('RanGfxUI/OldUI/Interface/SelectCharacterPage.cpp',[('BOOL CSelectCharacterPage::SndGameJoin()', 'FALSE'),('void CSelectCharacterPage::SndGameJoinMsg()', '')]),('RanGfxUI/OldUI/Interface/SelectCharacterLeftPage.cpp',[('BOOL CSelectCharacterLeftPage::SndGameJoin(const char *psz2ndPass)','FALSE')])]:
    path=root/rel;text=path.read_bytes().decode('latin1')
    p=text.index('\r\n')+2;text=text[:p]+'#include "../../../RanLogic/Character/GLShaperAvailability.h"\r\n'+text[p:]
    for signature,result in functions:
        a=text.index(signature)
        p=text.index('GetSelectCharInfo();',a)+len('GetSelectCharInfo();')
        guard='''
    if (pCharInfo && !GLShaperAvailability::IsEnabled() && GLShaperAvailability::IsClass(pCharInfo->m_emClass))
    {
        pGlobalStage->GetLobyStage()->m_bGameJoin = FALSE;
        m_pInterface->DoModal("Shaper is currently disabled.", UI::MODAL_INFOMATION, UI::OK);
        return RETURN_VALUE;
    }
'''.replace('return RETURN_VALUE;',('return '+result+';') if result else 'return;').replace('\n','\r\n')
        text=text[:p]+guard+text[p:]
    saved=backup/rel;saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,saved)
    path.write_bytes(text.encode('latin1'))
# This HTML5 class is excluded from the active x64 project. Keep its original
# contents; the active legacy UI and Agent handle the disabled class.
rel='RanLogicClient/LobyCharacter/GLLobyCharClient.cpp'
source=root/'Tools/Backups/20261006-014904-disable-shaper-join'/rel
shutil.copy2(root/rel,backup/'GLLobyCharClient-before-restoring-unused-path.cpp')
shutil.copy2(source,root/rel)
print('Disabled active legacy UI join paths and restored unused HTML5 source')
