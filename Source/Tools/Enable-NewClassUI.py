from pathlib import Path
from datetime import datetime
import shutil

root = Path(r'D:\srcgs\SourceGS64bit\Source')
changes = {}
def edit(relative, before, after, count=1):
    data = changes.get(relative, (root / relative).read_bytes())
    if data.startswith(b'\xff\xfe'):
        before = before.decode('ascii').encode('utf-16-le')
        after = after.decode('ascii').encode('utf-16-le')
    if data.count(before) != count:
        raise SystemExit(f'Unexpected source pattern/count: {relative}: expected {count}, found {data.count(before)}, pattern {before!r}')
    changes[relative] = data.replace(before, after)

menu = 'RanGfxUI/OldUI/Interface/CreateCharacterMenu.cpp'
header = 'RanGfxUI/OldUI/Interface/CreateCharacterMenu.h'
outer = 'RanGfxUI/OuterInterface.h'
outercpp = 'RanGfxUI/OuterInterface.cpp'
msg = 'RanGfxUI/OuterInterfaceMsg.cpp'
classes = 'RanGfxUI/OldUI/Interface/CreateCharacterClass.cpp'

edit(outer, b'BOOL\tm_bChaExtreme;', b'BOOL m_bChaActor;\r\n\tBOOL\tm_bChaExtreme;')
edit(outer, b'BOOL IsCreateExtreme();',
     b'BOOL IsCreateExtreme();\r\n\tvoid SetCreateActor(bool available) { m_bChaActor = available; }\r\n\tBOOL IsCreateActor() const { return m_bChaActor; }')
edit(outercpp, b', m_bChaExtreme( FALSE )', b', m_bChaActor( FALSE )\r\n\t, m_bChaExtreme( FALSE )')
for before, after in [
    (b'SetCreateExtreme( pPacket->m_Extreme );', b'SetCreateExtreme( pPacket->m_Extreme );\r\n\t\t\tSetCreateActor( pPacket->m_bActor );'),
    (b'SetCreateExtreme( pCharDelFb->bExtreme );', b'SetCreateExtreme( pCharDelFb->bExtreme );\r\n\t\t\tSetCreateActor( pCharDelFb->bActor );'),
    (b'SetCreateExtreme( pCharNewFb->bExtreme );', b'SetCreateExtreme( pCharNewFb->bExtreme );\r\n\t\t\t\t\tSetCreateActor( pCharNewFb->bActor );'),
]:
    edit(msg, before, after)
edit(header, b'BOOL m_bExtreme;', b'BOOL m_bExtreme;\r\n\tBOOL m_bActor;')
edit(menu, b', m_bExtreme( FALSE )', b', m_bExtreme( FALSE )\r\n\t, m_bActor( FALSE )')
edit(menu, b'm_bExtreme = m_pInterface->IsCreateExtreme();',
     b'm_bExtreme = m_pInterface->IsCreateExtreme();\r\n\t\tm_bActor = m_pInterface->IsCreateActor();')
# The existing ETC control IDs already use the Shaper texture. Keep the data IDs
# and UI enum slot stable, and map that slot to the actual Actor class index.
edit(menu, b'return GLCI_ETC_M;', b'return GLCI_ACTOR_M;')
edit(menu, b'return GLCI_ETC_W;', b'return GLCI_ACTOR_W;')
edit(menu, b'|| GLCONST_CHAR::wENABLE_NEW_CLASS == NO_RESTRICT_NEW_CLASS )', b')')
edit(menu, b'GLCC_ETC_M', b'GLCC_ACTOR_M')
edit(menu, b'GLCC_ETC_W', b'GLCC_ACTOR_W')
# Check unlock status before storing the selection; a locked icon must not leave
# a stale class value which can be submitted by another UI action.
before = b'''\t\t\t\tm_nSelectClass = nIndex;\r
\t\t\t\tif( m_nSelectClass == EXTREME && !m_bExtreme )\r
\t\t\t\t\treturn;'''
after = b'''\t\t\t\tif ((nIndex == EXTREME && !m_bExtreme) || (nIndex == ETC && !m_bActor))\r
\t\t\t\t\treturn;\r
\t\t\t\tm_nSelectClass = nIndex;'''
edit(menu, before, after, 2)
for class_name in [b'GLCC_ACTOR_M', b'GLCC_ACTOR_W']:
    before = b'''strTemp.Format ( COMMENT::CHARCLASS[ CharClassToIndex( ''' + class_name + b''' )].c_str() );\r
\t\t\t\t\tm_pInterface->ADD_COMMON_LINEINFO_MULTI( strTemp, NS_UITEXTCOLOR::WHITE );\r
                    break;'''
    after = b'''strTemp.Format ( COMMENT::CHARCLASS[ CharClassToIndex( ''' + class_name + b''' )].c_str() );\r
\t\t\t\t\tm_pInterface->ADD_COMMON_LINEINFO_MULTI( strTemp, NS_UITEXTCOLOR::WHITE );\r
                    if (!m_bActor)\r
                    {\r
                        strTemp = sc::string::format("Requires character level %1%", GLCONST_CHAR::wLEVEL_FOR_ACTOR).c_str();\r
                        m_pInterface->ADD_COMMON_LINEINFO_MULTI(strTemp, NS_UITEXTCOLOR::RED);\r
                    }\r
                    break;'''
    edit(menu, before, after)

for sex in [b'M', b'W']:
    # Use the pre-existing Shaper icon (ETC slot), but its actual Actor name.
    integrated = b'''\t\t\tcase TRICKER:\r
\t\t\t\tm_pClass[GLCI_TRICKER_''' + sex + b''']->SetVisibleSingle( TRUE );\r
\t\t\t\tm_pNameTextBox->SetText( CGameTextMan::GetInstance().GetCommentText("CHARCLASS", CharClassToIndex( GLCC_TRICKER_''' + sex + b''' )).GetString() );\r
\t\t\t\tbreak;'''
    added = b'''\r
            case ETC:\r
                m_pClass[GLCI_ETC_''' + sex + b''']->SetVisibleSingle(TRUE);\r
                m_pNameTextBox->SetText(CGameTextMan::GetInstance().GetCommentText("CHARCLASS", CharClassToIndex(GLCC_ACTOR_''' + sex + b''')).GetString());\r
                break;'''
    edit(classes, integrated, integrated + added)
    legacy = b'''\t\t\tcase TRICKER:\r
\t\t\t\tm_pClass[GLCI_TRICKER_''' + sex + b''']->SetVisibleSingle( TRUE );\r
\t\t\t\tm_pNameTextBox->SetText( COMMENT::CHARCLASS[ CharClassToIndex( GLCC_TRICKER_''' + sex + b''' )].c_str() );\r
\t\t\t\tbreak;'''
    added = b'''\r
            case ETC:\r
                m_pClass[GLCI_ETC_''' + sex + b''']->SetVisibleSingle(TRUE);\r
                m_pNameTextBox->SetText(COMMENT::CHARCLASS[CharClassToIndex(GLCC_ACTOR_''' + sex + b''')].c_str());\r
                break;'''
    edit(classes, legacy, legacy + added)

backup = root / 'Tools/Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-magician-shaper-ui')
for relative in list(changes) + ['_Lib/x64/Release/RanUI.lib', '_Bin/x64/Release/Game.exe', '_Bin/x64/Release/Game.pdb']:
    src = root / relative
    if not src.is_file():
        raise SystemExit(f'Missing original file: {src}')
    target = backup / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, target)
for relative, data in changes.items():
    (root / relative).write_bytes(data)
print('Source and binary backup:', backup)
print('UI changes:', len(changes))
