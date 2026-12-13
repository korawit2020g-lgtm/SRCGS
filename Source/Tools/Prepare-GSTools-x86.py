"""Create isolated Win32 tool projects while keeping Game and servers native x64."""
from pathlib import Path
import importlib.util
import hashlib
import json
import re
import shutil
import uuid
import xml.etree.ElementTree as ET
from datetime import datetime

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('converter', root / 'Tools/Convert-GSProjects.py')
c = importlib.util.module_from_spec(spec); spec.loader.exec_module(c)
ns = {'m': c.NS}
core = {'AgentServer', 'FieldServer', 'LoginServer', 'SessionServer', 'Basic'}
tools = {'ItemEdit', 'MobNpcEdit', 'SkillEdit', 'NpcAction', 'QuestEdit', 'CharEdit',
         'GenItemTool', 'XmlConvert', 'WorldEdit', 'EffectTool', 'AutoPatchMan', 'Emulator'}
original = (root / 'Smtm_2026_x64.sln').read_bytes()
entries = re.findall(r'(?ms)^Project\("([^"\n]+)"\) = "([^"]+)", "([^"]+\.vcxproj)", "([^"]+)"\r?\n(.*?)^EndProject', original.decode('utf-8'))
by_guid = {row[3]: row for row in entries}
selected = set()
def include(guid):
    if guid in selected: return
    row = by_guid[guid]
    if row[1] in core: raise SystemExit('Tool dependency unexpectedly requires a main executable: ' + row[1])
    selected.add(guid)
    for dep in re.findall(r'(?m)^\s*(\{[^}]+\}) = \1', row[4]): include(dep)
for row in entries:
    if row[1] in tools: include(row[3])

hashes = {}
def write(path, data):
    if path.exists():
        if path.read_bytes() == data:
            hashes[str(path)] = hashlib.sha256(data).hexdigest(); return
        previous = root / 'Tools/Backups/20261004-tools-x86' / datetime.now().strftime('%H%M%S-%f') / path.relative_to(root.parent)
        previous.parent.mkdir(parents=True, exist_ok=True); shutil.copy2(path, previous)
    path.parent.mkdir(parents=True, exist_ok=True); path.write_bytes(data)
    hashes[str(path)] = hashlib.sha256(data).hexdigest()

def converted_name(path):
    return path.with_name(re.sub(r'_2026(?:_x64)?\.vcxproj$', '_2026_x86.vcxproj', path.name))

def remap(text):
    text = re.sub(r'(?<=[/\\])win64(?=[/\\])', 'Win32', text, flags=re.I)
    text = re.sub(r'_2026(?:_x64)?\.vcxproj', '_2026_x86.vcxproj', text)
    for old, new in [('|x64','|Win32'), ('Platform=x64','Platform=Win32'),
                     ('>x64<','>Win32<'), ('>X64<','>Win32<'), ('MachineX64','MachineX86'),
                     ('/MACHINE:X64','/MACHINE:X86'), ('\\x64\\','\\x86\\'), ('/x64/','/x86/'),
                     ('\\win64\\','\\win32\\'), ('/win64/','/win32/'),
                     ('stage-v145-x64','stage-v145-x86'), ('_x64.lib','_x86.lib'), ('_x64_MD','_x86_MD'),
                     ('-x64<','<'),
                     ('openssl-1.0.2j\\','openssl-1.0.2j-x86\\'), ('openssl-1.0.2j/','openssl-1.0.2j-x86/'),
                     ('/INCLUDE:__TBB_malloc_proxy','/INCLUDE:___TBB_malloc_proxy')]:
        text = text.replace(old,new)
    text = re.sub(r'(?<!\w)_?WIN64(?=;|<)', 'WIN32', text)
    # Native EP9 SDK omissions and D3DX43 inputs do not apply to legacy x86 tools.
    text = text.replace('GS_EP9_CORE_PROFILE;', '')
    text = re.sub(r'DirectX43([/\\])lib([/\\])x86',
                  lambda m: 'DirectX'+m[1]+'Lib'+m[2]+'x86', text, flags=re.I)
    return text

inventory = {row['project']: row for row in json.loads((root / 'Tools/conversion-inventory.json').read_text())}
prepared = []
for guid in selected:
    row = by_guid[guid]; name = row[1]; path = root / row[2]
    doc = ET.fromstring(remap(path.read_text(encoding='utf-8')))
    for definitions in doc.findall('m:ItemDefinitionGroup',ns):
        if 'Release|Win32' in definitions.get('Condition',''):
            assembly = definitions.find('m:MASM',ns)
            if assembly is not None: c.node(assembly,'UseSafeExceptionHandlers','true')
            link = definitions.find('m:Link',ns)
            if link is not None:
                ignored=link.find('m:IgnoreSpecificDefaultLibraries',ns)
                if ignored is None: ignored=c.node(link,'IgnoreSpecificDefaultLibraries','%(IgnoreSpecificDefaultLibraries)')
                ignored.text='PhysX3Extensions.lib;PhysXProfileSDK.lib;../../RanThirdParty/PhysX_3_2/Lib/win32/PhysX3Extensions.lib;../../RanThirdParty/PhysX_3_2/Lib/win32/PhysXProfileSDK.lib;ToolkitPro1502vc90DS.lib;libjpeg.lib;'+(ignored.text or '')
                dependencies=link.find('m:AdditionalDependencies',ns)
                if dependencies is not None:
                    if 'd3dx9.lib' in (dependencies.text or '').lower() and 'd3dxof.lib' not in dependencies.text.lower():
                        dependencies.text='"$(SolutionDir)..\\RanThirdParty\\DirectX\\Lib\\x86\\d3dxof.lib";'+dependencies.text
                    if name == 'XmlConvert':
                        dependencies.text='"$(SolutionDir)..\\RanThirdParty\\LibXl\\lib\\libxl.lib";'+(dependencies.text or '')
                    if name == 'Emulator':
                        # The x64 source profile obtains these imports through its native
                        # dependency set.  The isolated Win32 profile must name the two
                        # matching x86 import libraries explicitly.
                        dependencies.text=(
                            '"$(SolutionDir)..\\RanThirdParty\\LibXl\\lib\\libxl.lib";'
                            '"$(SolutionDir)_Lib\\x86\\$(Configuration)\\GS_Apex90.lib";'
                            +(dependencies.text or ''))
                    dependencies.text=re.sub(r'"[^"\n]*[/\\]AHClientInterface\.lib"',
                        lambda _: '"$(SolutionDir)_Lib\\x86\\$(Configuration)\\GS_Apex90.lib"',dependencies.text)
                    dependencies.text=re.sub(r'"[^"\n]*[/\\]vt_launcher_mtdll_130719\.lib"',
                        lambda _: '"$(SolutionDir)_Lib\\x86\\$(Configuration)\\GS_VTC90.lib"',dependencies.text)
                    dependencies.text=re.sub(r'"[^"\n]*[/\\]ToolkitPro[^"\n]*\.lib"',
                        lambda _: '"$(SolutionDir)_Lib\\x86\\$(Configuration)\\ToolkitControls1502_native.lib"',dependencies.text)
                    dependencies.text=re.sub(r'"[^"\n]*[/\\]jpeg_8d[/\\][^"\n]*\.lib"',
                        lambda _: '"$(SolutionDir)_Lib\\x86\\$(Configuration)\\jpeg8d_native.lib"',dependencies.text)
                    # Resolve the newly rebuilt Toolkit/LibZplay PNG 1.4 symbols
                    # before unused supplied GFx codecs enter archive selection.
                    dependencies.text='"$(SolutionDir)_Lib\\x86\\$(Configuration)\\libpng14_native.lib";'+dependencies.text
    # Restore original Win32 unity/exclusion rules. The x64-only Excel archive
    # split cannot be enabled alongside the original Win32 unity definitions.
    legacy = c.read_xml(root / inventory[name]['source'])
    grouped = {re.sub(r'[/\\]+','/', g[0].get('RelativePath')).lower(): g for g in c.grouped_project_files(legacy)}
    for item in [n for n in doc.iter() if n.get('Include') and n.tag.rsplit('}',1)[-1] in
                 {'ClCompile','CustomBuild','MASM','ResourceCompile','Midl'}]:
        key = re.sub(r'[/\\]+','/',item.get('Include')).lower()
        group = grouped.get(key)
        if not group: continue
        chosen = c.merged_file_configuration(group, 'Release|Win32')
        for child in list(item):
            if child.get('Condition') and 'Release|' in child.get('Condition'): item.remove(child)
        condition = "'$(Configuration)|$(Platform)'=='Release|Win32'"
        if not (path.parent / item.get('Include')).exists():
            c.node(item, 'ExcludedFromBuild', 'true', Condition=condition); continue
        if chosen is not None:
            if chosen.get('ExcludedFromBuild','').lower() == 'true':
                c.node(item,'ExcludedFromBuild','true',Condition=condition)
            for tool in chosen.findall('Tool'):
                settings = {k:v for k,v in tool.attrib.items() if k!='Name'}
                for option in ('ObjectFile','PrecompiledHeaderFile','ProgramDataBaseFileName'): settings.pop(option,None)
                c.tool_settings(item, item.tag.rsplit('}',1)[-1], settings, condition, True)
    # Remove unverified alternative configurations from this temporary profile.
    for parent in doc.iter():
        for child in list(parent):
            condition = child.get('Condition','')
            if '$(Configuration)|$(Platform)' in condition and 'Release|Win32' not in condition: parent.remove(child)
            elif child.tag.endswith('ProjectConfiguration') and child.get('Include')!='Release|Win32': parent.remove(child)
    output = converted_name(path)
    data = remap(c.xml_bytes(doc).decode('utf-8')).encode('utf-8')
    write(output,data); prepared.append((name,output,guid))

support = json.loads((root / 'Tools/dependency-conversion-inventory.json').read_text())
supported = {'GFx_AS2','GFx_Expat','GFx_expat_dependency','GFx_zlib_dependency','GFx_jpeg_dependency',
             'GFx_png_dependency','DirectShow_BaseClasses','LibZplay_PNG14','PhysX_Extensions','PhysX_Profile'}
support_projects = []
for row in support:
    if row['name'] not in supported: continue
    source = Path(row['converted']); output = converted_name(source)
    source_text = remap(source.read_text(encoding='utf-8'))
    if row['name'] == 'GFx_Expat':
        source_text = source_text.replace('<AdditionalDependencies>expat.lib;',
            '<AdditionalDependencies>"$(SolutionDir)..\\RanThirdParty\\GFx\\stage-v145-x86\\$(Configuration)\\GFx_expat_dependency.lib";')
    write(output, source_text.encode('utf-8'))
    support_projects.append((row['name'],output,row['guid']))

# Use the already ported matching Toolkit controls, compiled for Win32.
toolkit_source=root/'Tools/NativeSDKs/ToolkitControls_2026_x64.vcxproj'
toolkit_output=converted_name(toolkit_source)
toolkit_data=remap(toolkit_source.read_text(encoding='utf-8')).replace('_XTPLIB_NOAUTOLINK;',
    '_XTPLIB_NOAUTOLINK;GS_TOOLKIT_PNG14;')
write(toolkit_output,toolkit_data.encode('utf-8'))
support_projects.append(('ToolkitControls',toolkit_output,'{8CBA9FED-93BB-53B6-8630-9A5FD84474CA}'))

# JPEG 8d is the exact supplied GFx codec series; keep it separate from 6b.
jpeg_source=root.parent/'RanThirdParty/NativeSources/jpeg-8d'
if not jpeg_source.exists():raise SystemExit('Run Tools/Fetch-GSJpeg8d.py first')
jpeg_doc=ET.fromstring(toolkit_data)
jpeg_guid='{C361B021-90C9-53B6-949A-2B1ABC3D0361}'
for node in jpeg_doc.findall('m:PropertyGroup',ns):
    if node.get('Label')=='Globals':
        node.find('m:ProjectGuid',ns).text=jpeg_guid
        node.find('m:ProjectName',ns).text='JPEG8d'
    target=node.find('m:TargetName',ns)
    if target is not None:target.text='jpeg8d_native'
    mfc=node.find('m:UseOfMfc',ns)
    if mfc is not None:node.remove(mfc)
for definitions in jpeg_doc.findall('m:ItemDefinitionGroup',ns):
    compile=definitions.find('m:ClCompile',ns)
    compile.find('m:AdditionalIncludeDirectories',ns).text=str(jpeg_source)+';%(AdditionalIncludeDirectories)'
    compile.find('m:PreprocessorDefinitions',ns).text='NDEBUG;WIN32;_CRT_SECURE_NO_WARNINGS;%(PreprocessorDefinitions)'
    c.node(compile,'CompileAs','CompileAsC')
    for option in ['LanguageStandard']:
        child=compile.find('m:'+option,ns)
        if child is not None:compile.remove(child)
for group in list(jpeg_doc.findall('m:ItemGroup',ns)):
    if group.find('m:ClCompile',ns) is not None:jpeg_doc.remove(group)
group=c.node(jpeg_doc,'ItemGroup')
makefile=(jpeg_source/'makefile.vc').read_text().replace('\\\n',' ')
names=['jmemnobs']
for variable in ['COMOBJECTS','CLIBOBJECTS','DLIBOBJECTS']:
    assignment=re.search(r'(?m)^'+variable+r'=(.*)$',makefile)[1]
    names+=re.findall(r'(\w+)\.obj',assignment)
for name in names:
    item=c.node(group,'ClCompile',Include=str(jpeg_source/(name+'.c')))
    c.node(item,'ObjectFileName','$(IntDir)'+name+'.obj')
jpeg_output=root/'Tools/NativeSDKs/JPEG8d_2026_x86.vcxproj'
write(jpeg_output,c.xml_bytes(jpeg_doc))
support_projects.append(('JPEG8d',jpeg_output,jpeg_guid))

def solution(path, projects):
    lines = ['Microsoft Visual Studio Solution File, Format Version 12.00', '# Visual Studio Version 18',
             'VisualStudioVersion = 18.0.0.0', 'MinimumVisualStudioVersion = 10.0.40219.1']
    for name, project, guid in sorted(projects):
        relative = str(project.relative_to(root)) if project.is_relative_to(root) else str(Path(__import__('os').path.relpath(project,root)))
        lines += [f'Project("{{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}}") = "{name}", "{relative}", "{guid}"']
        dependencies = {'GFx_Expat':['GFx_expat_dependency'], 'GFx_png_dependency':['GFx_zlib_dependency']}
        dependency_guids = {n:g for n,p,g in projects}
        if name in dependencies:
            lines += ['\tProjectSection(ProjectDependencies) = postProject']
            lines += [f'\t\t{dependency_guids[n]} = {dependency_guids[n]}' for n in dependencies[name]]
            lines += ['\tEndProjectSection']
        lines += ['EndProject']
    lines += ['Global','\tGlobalSection(SolutionConfigurationPlatforms) = preSolution',
              '\t\tRelease|Win32 = Release|Win32','\tEndGlobalSection',
              '\tGlobalSection(ProjectConfigurationPlatforms) = postSolution']
    for name, project, guid in sorted(projects):
        lines += [f'\t\t{guid}.Release|Win32.ActiveCfg = Release|Win32', f'\t\t{guid}.Release|Win32.Build.0 = Release|Win32']
    lines += ['\tEndGlobalSection','EndGlobal']
    write(path, ('\r\n'.join(lines)+'\r\n').encode('utf-8'))
solution(root / 'Tools_2026_x86.sln',prepared)
solution(root / 'NativeDependencies_2026_x86.sln',support_projects)
if (root / 'Smtm_2026_x64.sln').read_bytes()!=original: raise SystemExit('Main x64 solution changed')
manifest = {'created_at':datetime.now().isoformat(),'main_x64_required':sorted(core),
            'tools_x86':sorted(tools),'selected_projects':len(prepared),'generated_hashes':hashes,
            'main_solution_sha256':hashlib.sha256(original).hexdigest(),'runtime_verified':False}
write(root / 'Tools/tools-x86-profile.json',json.dumps(manifest,indent=2).encode('utf-8'))
print(f'Prepared {len(prepared)} Win32 tool/dependency projects; Game and five server programs remain x64.')
