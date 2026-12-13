"""Preserve local x86 dbghelp while native tools load Windows' actual x64 DLL."""
from pathlib import Path
from datetime import datetime
import hashlib,json,re,shutil

root=Path(__file__).resolve().parents[1]
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-native-dbghelp-routing')
changes={}
projects={'SpecialTool':'SpecialTool/SpecialTool_2008_2026.vcxproj',
          'TextureTool':'TexEncrypt/TexEncrypt_2008_2026.vcxproj',
          'SymbolServer':'SymbolServer/SymbolServer_2008_2026.vcxproj'}
hash_file=root/'Tools/conversion-generated-hashes.json'
hashes=json.loads(hash_file.read_text())
for name,relative in projects.items():
    project=root/relative
    data=project.read_text(encoding='utf-8-sig')
    addition='<DelayLoadDLLs>dbghelp.dll;%(DelayLoadDLLs)</DelayLoadDLLs><AdditionalOptions>/INCLUDE:__pfnDliNotifyHook2 %(AdditionalOptions)</AdditionalOptions><AdditionalDependencies>delayimp.lib;%(AdditionalDependencies)</AdditionalDependencies>'
    # Append one platform-scoped group so earlier options and libraries survive.
    group='  <ItemDefinitionGroup Condition="\'$(Platform)\'==\'x64\'"><Link>'+addition+'</Link></ItemDefinitionGroup>\n'
    if '<DelayLoadDLLs>dbghelp.dll' in data:raise SystemExit('Already applied')
    position=data.index('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets"')
    data=data[:position]+group+data[position:]
    payload=data.replace('\n','\r\n').encode('utf-8')
    changes[project]=payload
    hashes[str(project.relative_to(root))]=hashlib.sha256(payload).hexdigest()
    pch=project.parent/'stdafx.cpp'
    original=pch.read_bytes()
    anchor=b'#include "stdafx.h"\r\n'
    if original.count(anchor)!=1:raise SystemExit('Unexpected PCH source: '+str(pch))
    changes[pch]=original.replace(anchor,anchor+b'#include "../Tools/NativeSystemDbgHelp.h"\r\n',1)
changes[hash_file]=json.dumps(hashes,indent=2).encode('utf-8')
converter=root/'Tools/Convert-GSProjects.py'
data=converter.read_text(encoding='utf-8-sig')
anchor='        prepared.append((output, xml_bytes(doc)))'
if data.count(anchor)!=1:raise SystemExit('Unexpected converter')
# The generated path identifies these projects even if their display names change.
insertion='''        # Native tools load system x64 dbghelp beside original x86 client tools.
        if output.name in {'SpecialTool_2008_2026.vcxproj', 'TexEncrypt_2008_2026.vcxproj', 'SymbolServer_2008_2026.vcxproj'}:
            dbg_group = ET.Element('{' + NS + '}ItemDefinitionGroup', {'Condition': "'$(Platform)'=='x64'"})
            dbg_link = ET.SubElement(dbg_group, '{' + NS + '}Link')
            ET.SubElement(dbg_link, '{' + NS + '}DelayLoadDLLs').text = 'dbghelp.dll;%(DelayLoadDLLs)'
            ET.SubElement(dbg_link, '{' + NS + '}AdditionalOptions').text = '/INCLUDE:__pfnDliNotifyHook2 %(AdditionalOptions)'
            ET.SubElement(dbg_link, '{' + NS + '}AdditionalDependencies').text = 'delayimp.lib;%(AdditionalDependencies)'
            target_index = next(i for i, node in enumerate(doc) if node.tag == '{' + NS + '}Import' and 'Microsoft.Cpp.targets' in node.get('Project', ''))
            doc.insert(target_index, dbg_group)
'''
changes[converter]=data.replace(anchor,insertion+anchor).replace('\n','\r\n').encode('utf-8')
backup.mkdir(parents=True)
rows=[]
for path,payload in changes.items():
    saved=backup/path.relative_to(root)
    saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,saved)
    rows.append({'path':str(path),'backup':str(saved),'before_sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
                 'after_sha256':hashlib.sha256(payload).hexdigest()})
for path,payload in changes.items():path.write_bytes(payload)
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,'projects':projects,
        'local_x86_dbghelp_preserved':True,'applications_executed':False}
(backup/'manifest.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
(root/'Tools/native-dbghelp-routing-origin.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Native dbghelp routing configured for 3 tools; originals:',backup)
