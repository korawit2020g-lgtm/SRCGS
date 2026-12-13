"""Temporarily omit client SDK integrations from native x64 core builds.

Keep the original source branches and x86 tools. Back up every changed file.
"""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
macro = 'GS_EP9_CORE_PROFILE'
changes = {}
encodings = {}

def read(name):
    data = root.joinpath(name).read_bytes()
    encodings[name] = 'utf-16' if data.startswith(b'\xff\xfe') else 'latin1'
    return data.decode(encodings[name]).replace('\r\n', '\n')

def put(name, value):
    changes[root / name] = value.replace('\n', '\r\n').encode(encodings.get(name, 'latin1'))

def guard(text, start, end):
    a = text.index(start)
    b = text.index(end, a)
    return text[:a] + '#if !defined(' + macro + ')\n' + text[a:b].rstrip('\n') + '\n#endif // ' + macro + '\n' + text[b:]

def once(text, before, after):
    if text.count(before) != 1:
        raise RuntimeError('Ambiguous source anchor: ' + before[:80])
    return text.replace(before, after, 1)

name = 'Basic/Basic.h'
s = read(name)
s = guard(s, '#ifndef _NP30\n', 'class VtcGuard;')
s = once(s, '\tvoid ErrorMsgByNP( DWORD dwResult );', '#if !defined('+macro+')\n\tvoid ErrorMsgByNP( DWORD dwResult );\n#endif')
put(name, s)

name = 'Basic/Basic.cpp'
s = read(name)
s = once(s, 'CNPGameLib* pNpgl = NULL;', '#if !defined('+macro+')\nCNPGameLib* pNpgl = NULL;\n#endif')
s = once(s, '\n\tSAFE_DELETE( pNpgl );\n', '\n#if !defined('+macro+')\n\tSAFE_DELETE( pNpgl );\n#endif\n')
s = guard(s, '\tWIN32_FIND_DATA FindFileData;\n', '\tCBasicWnd* pWnd = new CBasicWnd(m_ServiceProvider, m_bLoginProcessLog);')
a = s.index('void CBasicApp::ErrorMsgByNP( DWORD dwResult )')
s = s[:a] + '#if !defined('+macro+')\n' + s[a:] + '\n#endif // '+macro+'\n'
put(name, s)

name = 'Basic/BasicWndD3d.cpp'
s = read(name)
s = guard(s, 'BOOL CALLBACK NPGameMonCallback(DWORD dwMsg, DWORD dwArg)', 'HRESULT CBasicWnd::ConfirmDevice')
a = s.index('\tif (m_ServiceProvider == SP_MALAYSIA || m_ServiceProvider == SP_MALAYSIA_EN || m_ServiceProvider == SP_PHILIPPINES || m_ServiceProvider == SP_EU )')
b = s.index('//', s.index('sc::writeLogInfo(std::string("nProtect Timer ON"));', a))
s = s[:a] + '#if !defined('+macro+')\n' + s[a:b] + '#endif // '+macro+'\n' + s[b:]
s = once(s, '#ifndef NO_GAMEGARD', '#if !defined(NO_GAMEGARD) && !defined('+macro+')')
put(name, s)

name = 'RanLogicClient/Apex/ClientApex.cpp'
s = read(name)
a = s.index('#include "../../=Include/ApexClient.h"')
s = s[:a] + '#if !defined('+macro+')\n' + s[a:] + '\n#endif // '+macro+'\n'
put(name, s)

name = 'RanLogicClient/Stage/DxGlobalStage.cpp'
s = read(name)
s = guard(s, '    int nReturn = 0;\n', '\n}\n\nHRESULT DxGlobalStage::ReSizeWindow')
s = guard(s, '    if (m_ServiceProvider == SP_CHINA || m_ServiceProvider == SP_HONGKONG || m_ServiceProvider == SP_TAIWAN || m_ServiceProvider == SP_THAILAND)\n\t    APEX_CLIENT::StopApexClient();', '\n\t//')
s = guard(s, 'void DxGlobalStage::MsgApexData(NET_MSG_GENERIC* pMsg)', 'void DxGlobalStage::MsgPostRenew')
put(name, s)

for name, anchor in [
    ('RanLogicClient/Stage/DxGlobalStage.h', '    void MsgApexData(NET_MSG_GENERIC* pMsg);'),
    ('RanLogicClient/Stage/DxGlobalStageMsg.cpp', '    m_GlobalStageMsgFunc[NET_MSG_APEX_DATA].Msgfunc = &DxGlobalStage::MsgApexData;'),
    ('RanLogicClient/GLGaeaClient.h', '    void SaveCrowListToFile();')]:
    s = read(name)
    s = once(s, anchor, '#if !defined('+macro+')\n'+anchor+'\n#endif')
    put(name, s)

name = 'RanLogicClient/GLGaeaClientEx.cpp'
s = read(name)
s = once(s, '#include "../SigmaCore/File/Excel/MinExcel.h"', '#if !defined('+macro+')\n#include "../SigmaCore/File/Excel/MinExcel.h"\n#endif')
a = s.index('void GLGaeaClient::SaveCrowListToFile()')
s = s[:a] + '#if !defined('+macro+')\n' + s[a:] + '\n#endif // '+macro+'\n'
put(name, s)

name = 'RanLogicClient/Command/dxincommandEx.cpp'
s = read(name)
s = once(s, '        m_pGaeaClient->SaveCrowListToFile();', '#if !defined('+macro+')\n        m_pGaeaClient->SaveCrowListToFile();\n#else\n        m_pGaeaClient->PrintConsoleText("Excel export is unavailable in this build.");\n#endif')
put(name, s)

# Preserve this profile when the existing converter refreshes native projects.
name = 'Tools/Convert-GSProjects.py'
s = read(name)
anchor = '        prepared.append((output, xml_bytes(doc)))'
addition = '''        # Temporary core profile authorized by the user, following EP9.
        # Server authentication and all separately generated x86 tools retain their SDKs.
        if display in {'Basic', 'Emulator', 'RanLogicClient'}:
            profile_group = node(doc, 'ItemDefinitionGroup', Condition="'$(Platform)'=='x64'")
            profile_compile = node(profile_group, 'ClCompile')
            node(profile_compile, 'PreprocessorDefinitions', 'GS_EP9_CORE_PROFILE;' +
                 ('NO_GAMEGUARD;NO_GAMEGARD;' if display == 'Basic' else '') +
                 '%(PreprocessorDefinitions)')
'''
s = once(s, anchor, addition + anchor)
put(name, s)

ns = 'http://schemas.microsoft.com/developer/msbuild/2003'
ET.register_namespace('', ns)
projects = ['Basic/Basic_2008_2026.vcxproj', 'Emulator/Emulator_2008_2026.vcxproj',
            'RanLogicClient/RanLogicClient_2008_2026.vcxproj']
for name in projects:
    s = read(name)
    if macro in s:
        raise SystemExit('Profile already applied: ' + name)
    extra = 'NO_GAMEGUARD;NO_GAMEGARD;' if name.startswith('Basic/') else ''
    group = '''  <ItemDefinitionGroup Condition="'$(Platform)'=='x64'">
    <ClCompile>
      <PreprocessorDefinitions>GS_EP9_CORE_PROFILE;''' + extra + '''%(PreprocessorDefinitions)</PreprocessorDefinitions>
    </ClCompile>
  </ItemDefinitionGroup>
'''
    s = once(s, '  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />', group + '  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />')
    # Omitted SDK integrations must not name legacy x86 import libraries either.
    def prune(m):
        items = m[1].split(';')
        items = [v for v in items if not re.search(r'libxl\.lib|AHClientInterface\.lib|NPGameLib_[^;]*\.lib', v, re.I)]
        return '<AdditionalDependencies>' + ';'.join(items) + '</AdditionalDependencies>'
    s = re.sub(r'<AdditionalDependencies>(.*?)</AdditionalDependencies>', prune, s)
    put(name, s)

# Do the same pruning inside the converter, for these three projects only.
converter = root / 'Tools/Convert-GSProjects.py'
s = changes[converter].decode('latin1').replace('\r\n', '\n')
anchor = "            node(profile_compile, 'PreprocessorDefinitions', 'GS_EP9_CORE_PROFILE;' +"
a = s.index('        prepared.append((output, xml_bytes(doc)))')
s = s[:a] + '''            for profile_deps in doc.iter('{' + NS + '}AdditionalDependencies'):
                profile_deps.text = ';'.join(value for value in (profile_deps.text or '').split(';')
                    if not re.search(r'libxl\\.lib|AHClientInterface\\.lib|NPGameLib_[^;]*\\.lib', value, re.I))
''' + s[a:]
put('Tools/Convert-GSProjects.py', s)

hash_path = root / 'Tools/conversion-generated-hashes.json'
hashes = json.loads(hash_path.read_text(encoding='utf-8-sig'))
for name in projects:
    hashes[name.replace('/', '\\')] = hashlib.sha256(changes[root/name]).hexdigest()
changes[hash_path] = json.dumps(hashes, indent=2).encode('utf-8')

backup = root / 'Tools/Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-ep9-core-profile')
manifest = []
for path, data in changes.items():
    before = path.read_bytes()
    target = backup / path.relative_to(root)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(before)
    manifest.append({'path':str(path), 'backup':str(target), 'before_sha256':hashlib.sha256(before).hexdigest(),
                     'after_sha256':hashlib.sha256(data).hexdigest()})
for path in (root/'_Bin/x64/Release').glob('*.exe'):
    if path.name in {'AgentServer.exe','FieldServer.exe','LoginServer.exe','SessionServer.exe','Game.exe','Emulator.exe'}:
        target = backup / 'executables' / path.name
        target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(path,target)
for path, data in changes.items():
    path.write_bytes(data)
(backup/'manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
print('Applied EP9 core profile; backed up',len(changes),'files to',backup)
