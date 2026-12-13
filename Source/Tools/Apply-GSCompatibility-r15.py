"""Port remaining MFC timers, client dispatch declarations and ODBC indicators."""
from pathlib import Path
import importlib.util
import json
import re
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r15'

def patch(relative, transform):
    p.patch(relative, transform)
    (p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')

for directory, stem in [('RanOnlienInstaller', 'RanOnlienInstallerDlg'), ('superpad', 'padview'),
                        ('VersionManager', 'DlgCompress'), ('VersionManager', 'DlgFileCheck'),
                        ('VersionManager', 'DlgFTP'), ('VersionManager', 'FormLeft')]:
    for extension in ['h', 'cpp']:
        patch(directory + '/' + stem + '.' + extension,
              lambda text: p.replace(text, 'OnTimer(UINT nIDEvent)', 'OnTimer(UINT_PTR nIDEvent)'))

# Apply the same established MFC signature change to the other source files
# actually listed in the converted main solution, including commented parameter names.
sources = set()
ns = {'m': 'http://schemas.microsoft.com/developer/msbuild/2003'}
for row in json.loads((root / 'Tools/conversion-inventory.json').read_text(encoding='utf-8')):
    project = root / row['converted']
    for item in ET.parse(project).findall('m:ItemGroup/*', ns):
        relative = item.get('Include', '')
        if item.tag.rsplit('}', 1)[-1] not in {'ClCompile', 'ClInclude'} or '$(' in relative:
            continue
        path = (project.parent / relative).resolve()
        if path.is_relative_to(root) and path.exists() and path.suffix.lower() in {'.h', '.cpp'}:
            sources.add(path)
for path in sorted(sources):
    text = path.read_bytes().decode('latin1')
    if re.search(r'\bOnTimer\s*\(\s*UINT\b', text):
        patch(str(path.relative_to(root)), lambda text: re.sub(r'(\bOnTimer\s*\(\s*)UINT\b', r'\1UINT_PTR', text))

patch('superpad/padview.cpp', lambda text: p.replace(text, 'GWL_WNDPROC', 'GWLP_WNDPROC'))
patch('DirectShowLib/DShow/DShowPlayer.cpp',
      lambda text: p.replace(text, 'LONG params[ 2 ];', 'LONG_PTR params[ 2 ];'))
patch('MinWebLauncher/stdafx.h',
      lambda text: p.replace(text, '#include <afxdao.h>', '#ifndef _WIN64\n#include <afxdao.h>\n#endif'))

for relative in ['RanLogicClient/Char/GLCharacter.h', 'RanLogicClient/Stage/DxGlobalStage.h']:
    def dispatch(text):
        updated, count = re.subn(r'\(\s*void\s*\)\s*(?=\(\s*\w+::\*Msgfunc)', 'void ', text)
        if count != 1:
            raise ValueError('Unexpected client dispatch declaration')
        return updated
    patch(relative, dispatch)

def reaction(text):
    text = p.replace(text, '\tunion\n\t{', '\tunion REACTION_DATA\n\t{\n\t\tREACTION_DATA() {}\n\t\t~REACTION_DATA() {}')
    # This local reaction record stores IDs, vectors and flags; the existing
    # constructors zero its bytes and copies retain the legacy record semantics.
    return p.replace(text, '\t\tDATA = src.DATA;', '\t\tmemcpy(&DATA, &src.DATA, sizeof(DATA));')
patch('RanLogicClient/Reservation/GLReaction.h', reaction)

for relative in ['RanGfxUI/OldUI/Friend/RnFriendTab.h', 'RanGfxUI/OldUI/Friend/RnFriendTab.cpp',
                 'RanGfxUI/OldUI/Friend/RnFriendSlot.h', 'RanGfxUI/OldUI/GroupChat/ChatGroupInviteWindow.cpp']:
    patch(relative, lambda text: text.replace('std::vector< const std::tr1::shared_ptr<SFRIEND> >',
                                              'std::vector< std::tr1::shared_ptr<SFRIEND> >'))

for relative, interface in [('RanGfxUI/OldUI/PartyRenewal/PartyYesNoWindow.h', 'IPartyYesNoWindow'),
                            ('RanGfxUI/OldUI/DPS/DPSWindow.h', 'IDPSWindow'),
                            ('RanGfxUI/OldUI/FlyCameraControl/FlyCameraControlWindow.h', 'IFlyCameraControlWindow'),
                            ('RanGfxUI/OldUI/Setitem/CSetitemPreviewWindow.h', 'ISetitemPreviewWindow')]:
    patch(relative, lambda text, interface=interface: p.replace(text, ', ' + interface, ', public ' + interface))

for relative in ['RanGfxUI/OldUI/Competition/RnCompetitionWindow.h',
                 'RanGfxUI/OldUI/Competition/InstanceListBox.cpp',
                 'RanGfxUI/OldUI/Competition/InstanceRow.cpp']:
    patch(relative, lambda text: p.replace(text, 'const int DWORD_MAX = 0xffffffffUL;',
                                          '#ifndef DWORD_MAX\nconst int DWORD_MAX = 0xffffffffUL;\n#endif'))

for relative in ['RanGfxUI/OldUI/Interface/SelectClubWindow.cpp', 'RanGfxUI/OldUI/Interface/SelectCountryWindow.cpp']:
    patch(relative, lambda text: text.replace(', std::tolower );',
          ', [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); } );'))
patch('RanGfxUI/OldUI/Util/UIWindowObjectController.cpp',
      lambda text: p.replace(text, 'std::make_pair<UIGUID, CUIWindowObject*>(WndControlID, pWindow)',
                            'std::make_pair(WndControlID, pWindow)'))

for relative in ['VersionManager/c_COdbcManager.h', 'VersionManager/IVersionManDb.h']:
    patch(relative, lambda text: p.replace(text, '#pragma once', '#pragma once\n#include <string>'))
patch('VersionManager/CConsoleMessage.cpp',
      lambda text: p.replace(text, 'DWORD dwRetCode = 0;', 'DWORD_PTR dwRetCode = 0;'))

def odbc(text):
    indicators = set()
    for call in re.finditer(r'\b(?:SQLGetData|SQLBindCol|SQLBindParameter|SQLRowCount)\s*\(([^;]+)\)\s*;', text):
        last = re.search(r',\s*&\s*(\w+)\s*(?:\[[^\]]+\])?\s*$', call[1])
        if last:
            indicators.add(last[1])
    def declaration(match):
        parts = match[1].split(',')
        parsed = [re.match(r'\s*(\w+)\s*(?:=|\[|$)', part) for part in parts]
        if not all(parsed) or not any(item[1] in indicators for item in parsed):
            return match[0]
        return '; '.join(('SQLLEN' if item[1] in indicators else 'SQLINTEGER') + ' ' + part.strip()
                         for part, item in zip(parts, parsed)) + ';'
    return re.sub(r'\bSQLINTEGER\s+([^;]+);', declaration, text)
patch('VersionManager/c_COdbcManager.cpp', odbc)
print('Applied', len(p.MANIFEST), 'backed-up source patches')
