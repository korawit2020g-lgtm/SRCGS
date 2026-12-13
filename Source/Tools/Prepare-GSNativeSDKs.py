"""Build projects for real JSONcpp and supplied legacy Toolkit implementations."""
from pathlib import Path
import hashlib
import json
import uuid
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
ns = 'http://schemas.microsoft.com/developer/msbuild/2003'
ET.register_namespace('', ns)
directory = root / 'Tools/NativeSDKs'
directory.mkdir(exist_ok=True)

def node(parent, name, text=None, **attrs):
    child = ET.SubElement(parent, '{' + ns + '}' + name, attrs)
    if text is not None:
        child.text = str(text)
    return child

jsonroot = root.parent / 'RanThirdParty/NativeSources/jsoncpp-0.5.0'
toolkit = root / '=XtremeToolkitInclude'
toolkit_files = list((toolkit / 'Common').glob('*.cpp'))
toolkit_files += [toolkit / p for p in ['Controls/Scroll/XTPPageScroller.cpp',
    'Controls/ListBox/XTPShortcutListBox.cpp', 'Controls/ListBox/XTPShortcutListBoxTheme.cpp',
    'Controls/Util/XTPControlTheme.cpp', 'GraphicLibrary/XTPGraphicBitmapPng.cpp']]
projects = [
    ('JSONcpp', 'Json', [jsonroot / 'src/lib_json' / p for p in
        ['json_reader.cpp', 'json_value.cpp', 'json_writer.cpp']], [jsonroot / 'include'], False),
    ('ToolkitControls', 'ToolkitControls1502_native', toolkit_files, [directory, toolkit], True),
]
prepared = []
inventory = []
for name, target, files, includes, mfc in projects:
    guid = '{' + str(uuid.uuid5(uuid.NAMESPACE_URL, 'SourceGS64bit/NativeSDK/' + name)).upper() + '}'
    p = ET.Element('{' + ns + '}Project', DefaultTargets='Build', ToolsVersion='Current')
    configs = node(p, 'ItemGroup', Label='ProjectConfigurations')
    for cfg in ['Debug', 'Release']:
        item = node(configs, 'ProjectConfiguration', Include=cfg + '|x64')
        node(item, 'Configuration', cfg); node(item, 'Platform', 'x64')
    g = node(p, 'PropertyGroup', Label='Globals')
    node(g, 'ProjectGuid', guid); node(g, 'ProjectName', name)
    node(g, 'WindowsTargetPlatformVersion', '10.0.26100.0')
    node(g, 'VCToolsVersion', '14.50.35717')
    node(p, 'Import', Project='$(VCTargetsPath)\\Microsoft.Cpp.Default.props')
    for cfg in ['Debug', 'Release']:
        condition = "'$(Configuration)|$(Platform)'=='" + cfg + '|x64' + "'"
        g = node(p, 'PropertyGroup', Label='Configuration', Condition=condition)
        node(g, 'ConfigurationType', 'StaticLibrary'); node(g, 'PlatformToolset', 'v145')
        node(g, 'UseDebugLibraries', str(cfg == 'Debug').lower())
        if mfc:
            node(g, 'UseOfMfc', 'Dynamic'); node(g, 'CharacterSet', 'MultiByte')
    node(p, 'Import', Project='$(VCTargetsPath)\\Microsoft.Cpp.props')
    g = node(p, 'PropertyGroup')
    node(g, 'SolutionDir', str(root) + '\\')
    node(g, 'IntDir', '$(SolutionDir)_Obj\\x64\\$(Configuration)\\$(ProjectName)\\')
    node(g, 'OutDir', '$(SolutionDir)_Lib\\x64\\$(Configuration)\\')
    node(g, 'TargetName', target); node(g, 'TargetExt', '.lib')
    for cfg in ['Debug', 'Release']:
        g = node(p, 'ItemDefinitionGroup', Condition="'$(Configuration)|$(Platform)'=='" + cfg + "|x64'")
        cc = node(g, 'ClCompile')
        node(cc, 'RuntimeLibrary', 'MultiThreadedDebugDLL' if cfg == 'Debug' else 'MultiThreadedDLL')
        node(cc, 'Optimization', 'Disabled' if cfg == 'Debug' else 'MaxSpeed')
        node(cc, 'FunctionLevelLinking', 'true'); node(cc, 'LanguageStandard', 'stdcpp14')
        node(cc, 'PrecompiledHeader', 'NotUsing'); node(cc, 'WarningLevel', 'Level3')
        node(cc, 'AdditionalIncludeDirectories', ';'.join(map(str, includes)) + ';%(AdditionalIncludeDirectories)')
        definitions = '_DEBUG' if cfg == 'Debug' else 'NDEBUG'
        if mfc:
            definitions += ';_XTP_STATICLINK;_XTPLIB_NOAUTOLINK;WINVER=0x0601;_WIN32_WINNT=0x0601;_CRT_SECURE_NO_WARNINGS'
        node(cc, 'PreprocessorDefinitions', definitions + ';%(PreprocessorDefinitions)')
        node(cc, 'ProgramDataBaseFileName', '$(IntDir)$(ProjectName).pdb')
        node(cc, 'AdditionalOptions', '/FS %(AdditionalOptions)')
        lib = node(g, 'Lib'); node(lib, 'TargetMachine', 'MachineX64')
    g = node(p, 'ItemGroup')
    for source in sorted(set(files)):
        if not source.exists(): raise FileNotFoundError(source)
        item = node(g, 'ClCompile', Include=str(source))
        node(item, 'ObjectFileName', '$(IntDir)' + source.stem + '-' + hashlib.sha256(str(source).encode()).hexdigest()[:10] + '.obj')
    node(p, 'Import', Project='$(VCTargetsPath)\\Microsoft.Cpp.targets')
    ET.indent(p, space='  ')
    path = directory / (name + '_2026_x64.vcxproj')
    prepared.append((path, ET.tostring(p, encoding='utf-8', xml_declaration=True)))
    inventory.append({'name': name, 'project': str(path), 'guid': guid, 'target': target,
                      'files': [str(f) for f in sorted(set(files))]})

stdafx = b'#pragma once\n#include <afxwin.h>\n#include <afxext.h>\n#include <afxcmn.h>\n#include <afxdisp.h>\n#include <afxole.h>\n#include <afxpriv.h>\n#include <afxtempl.h>\n#include <afxcview.h>\n#include <atlbase.h>\n#include <shlwapi.h>\n#include "XTToolkitPro.h"\n'
prepared.append((directory / 'stdafx.h', stdafx))
sln = ['Microsoft Visual Studio Solution File, Format Version 12.00', '# Visual Studio Version 18']
for row in inventory:
    sln += ['Project("{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}") = "' + row['name'] + '", "Tools\\NativeSDKs\\' + Path(row['project']).name + '", "' + row['guid'] + '"', 'EndProject']
sln += ['Global', '\tGlobalSection(SolutionConfigurationPlatforms) = preSolution',
        '\t\tDebug|x64 = Debug|x64', '\t\tRelease|x64 = Release|x64', '\tEndGlobalSection',
        '\tGlobalSection(ProjectConfigurationPlatforms) = postSolution']
for row in inventory:
    for cfg in ['Debug', 'Release']:
        for kind in ['ActiveCfg', 'Build.0']:
            sln.append('\t\t' + row['guid'] + '.' + cfg + '|x64.' + kind + ' = ' + cfg + '|x64')
sln += ['\tEndGlobalSection', 'EndGlobal']
prepared.append((root / 'NativeSDKs_2026_x64.sln', ('\r\n'.join(sln) + '\r\n').encode()))
hashfile = root / 'Tools/native-sdk-generated-hashes.json'
old = json.loads(hashfile.read_text()) if hashfile.exists() else {}
for path, data in prepared:
    if path.exists() and path.read_bytes() != data and hashlib.sha256(path.read_bytes()).hexdigest() != old.get(str(path)):
        raise FileExistsError('Changed generated SDK file: ' + str(path))
for path, data in prepared:
    if not path.exists() or path.read_bytes() != data: path.write_bytes(data)
hashfile.write_text(json.dumps({str(p): hashlib.sha256(d).hexdigest() for p, d in prepared}, indent=2))
(root / 'Tools/native-sdk-inventory.json').write_text(json.dumps(inventory, indent=2))
print('Prepared native SDK projects:', ', '.join(row['name'] for row in inventory))
