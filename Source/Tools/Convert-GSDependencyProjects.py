"""Prepare native VS2026 projects from the supplied GFx and DirectShow sources.

Original vcproj files, property sheets, source files and prebuilt libraries remain.
The generated solution is separate from the main game solution until its libraries
can be compiled and verified. No build is started by this converter.
"""
from pathlib import Path
import collections
import hashlib
import importlib.util
import json
import os
import re
import uuid
import xml.etree.ElementTree as ET

source_root = Path(__file__).resolve().parents[1]
workspace = source_root.parent
spec = importlib.util.spec_from_file_location('converter', source_root / 'Tools/Convert-GSProjects.py')
c = importlib.util.module_from_spec(spec)
spec.loader.exec_module(c)
c.ROOT = workspace

sdk = workspace / 'RanThirdParty/GFx/Projects/Win32/Msvc90/SDK'
gfx = workspace / 'RanThirdParty/GFx'
base = workspace / 'RanThirdParty/WindowsSDK_v6.1/DirectShow/BaseClasses'
inputs = [
    ('GFx_Core', sdk / 'GFx/GFx.vcproj', 'Release', 'Debug', None),
    ('GFx_AS2', sdk / 'GFx/AS2.vcproj', 'Release', 'Debug', None),
    ('GFx_AS3', sdk / 'GFx/AS3.vcproj', 'Release', 'Debug', None),
    ('GFx_Expat', sdk / 'GFxExpat/GFxExpat.vcproj', 'Release', 'Debug', None),
    ('GFx_Render_D3D9', sdk / 'Render/Render_D3D9.vcproj', 'D3D9_Release', 'D3D9_Debug', None),
    ('GFx_expat_dependency', gfx / '3rdParty/expat-2.0.1/gfx_projects/Win32/Msvc90/expat.vcproj', 'Release', 'Debug', None),
    ('GFx_zlib_dependency', gfx / '3rdParty/zlib-1.2.3/gfx_projects/win32/Msvc90/zlib.vcproj', 'Release', 'Debug', None),
    ('GFx_jpeg_dependency', gfx / '3rdParty/jpeg-6b/gfx_projects/Win32/Msvc90/libjpeg.vcproj', 'Release', 'Debug', None),
    ('GFx_png_dependency', gfx / '3rdParty/libpng/gfx_projects/Win32/Msvc90/libpng.vcproj', 'Release', 'Debug', None),
    ('DirectShow_BaseClasses', base / 'baseclasses.vcproj', 'Release', 'Debug', 'strmbase_Multibyte'),
    ('LibZplay_PNG14', source_root / 'ThirdParty/lpng/projects/visualc71/libpng_2008.vcproj', 'LIB Release', 'LIB Debug', 'libpng14_native'),
    ('PhysX_Extensions', workspace / 'RanThirdParty/PhysX_3_2/Source/compiler/vc9win64public/PhysXExtensions.vcproj', 'release', 'debug', 'PhysX3Extensions_native'),
    ('PhysX_Profile', workspace / 'RanThirdParty/PhysX_3_2/Source/compiler/vc9win32public/PhysXProfileSDK/PhysXProfileSDK.vcproj', 'Release', 'Debug', 'PhysXProfileSDK_native'),
]
ns = {'m': c.NS}
prepared = []
inventory = []


def portable_settings(settings):
    # Expand obsolete environmental assumptions using the SDK files already here.
    return {key: value.replace('$(DXSDK_DIR)', str(workspace / 'RanThirdParty/DirectX'))
                      .replace('$(PlatformName)', 'x64').replace('$(MsvcVer)', 'Msvc145')
            for key, value in settings.items()}


for display, path, release, debug, override in inputs:
    original = c.read_xml(path)
    project_guid = original.get('ProjectGUID') or '{' + str(uuid.uuid5(uuid.NAMESPACE_URL, str(path).lower())).upper() + '}'
    document = ET.Element('{' + c.NS + '}Project', DefaultTargets='Build', ToolsVersion='Current')
    configs = {}
    for output_name, original_name in [('Release', release), ('Debug', debug)]:
        chosen = original.find("Configurations/Configuration[@Name='" + original_name + "|x64']")
        if chosen is None:
            chosen = original.find("Configurations/Configuration[@Name='" + original_name + "|Win32']")
        if chosen is None:
            raise ValueError('Missing configuration: ' + str(path) + '/' + original_name)
        attrs, tools = c.merge_layers(c.inherited_layers(chosen, path.parent))
        if attrs['ConfigurationType'] != '4':
            raise ValueError('Expected a source library: ' + str(path))
        configs[output_name] = (chosen, attrs, tools)
    config_group = c.node(document, 'ItemGroup', Label='ProjectConfigurations')
    for name in configs:
        item = c.node(config_group, 'ProjectConfiguration', Include=name + '|x64')
        c.node(item, 'Configuration', name)
        c.node(item, 'Platform', 'x64')
    group = c.node(document, 'PropertyGroup', Label='Globals')
    c.node(group, 'ProjectGuid', project_guid)
    c.node(group, 'ProjectName', display)
    c.node(group, 'RootNamespace', original.get('RootNamespace', display))
    c.node(group, 'WindowsTargetPlatformVersion', '10.0.26100.0')
    c.node(group, 'VCToolsVersion', '14.50.35717')
    c.node(document, 'Import', Project='$(VCTargetsPath)\\Microsoft.Cpp.Default.props')
    for name, (_, attrs, _) in configs.items():
        group = c.node(document, 'PropertyGroup', Label='Configuration', Condition=c.cond(name))
        c.node(group, 'ConfigurationType', 'StaticLibrary')
        c.node(group, 'PlatformToolset', 'v145')
        c.node(group, 'UseDebugLibraries', str(name == 'Debug').lower())
        character_set = 'MultiByte' if override else {'1': 'Unicode', '2': 'MultiByte'}.get(attrs.get('CharacterSet'), 'NotSet')
        c.node(group, 'CharacterSet', character_set)
    c.node(document, 'Import', Project='$(VCTargetsPath)\\Microsoft.Cpp.props')
    group = c.node(document, 'PropertyGroup')
    c.node(group, 'SolutionDir', str(source_root) + '\\', Condition="'$(SolutionDir)'=='' Or '$(SolutionDir)'=='*Undefined*'")
    c.node(group, 'IntDir', str(source_root / '_Obj/x64') + '\\$(Configuration)\\$(ProjectName)\\')
    output_dir = str(source_root / '_Lib/x64') if override else str(gfx / 'stage-v145-x64')
    c.node(group, 'OutDir', output_dir + '\\$(Configuration)\\')
    c.node(group, 'MsvcVer', 'Msvc145')
    c.node(group, 'PlatformName', 'x64')
    for name, (_, _, tools) in configs.items():
        filename = tools.get('VCLibrarianTool', {}).get('OutputFile', display + '.lib')
        stem = Path(filename.replace('\\', '/').replace('"', '').split('/')[-1]).stem
        group = c.node(document, 'PropertyGroup', Condition=c.cond(name))
        c.node(group, 'TargetName', override or stem)
        c.node(group, 'TargetExt', '.lib')
        group = c.node(document, 'ItemDefinitionGroup', Condition=c.cond(name))
        for tool, settings in tools.items():
            if tool not in c.TAGS or tool.endswith('EventTool'):
                continue
            settings = portable_settings(settings)
            if tool == 'VCCLCompilerTool':
                # The game and server consume libraries built against /MD or /MDd.
                settings['RuntimeLibrary'] = '3' if name == 'Debug' else '2'
                if display == 'LibZplay_PNG14':
                    settings['UsePrecompiledHeader'] = '0'
                    settings['AdditionalIncludeDirectories'] = str(source_root / 'ThirdParty/zlib') + ';' + settings.get('AdditionalIncludeDirectories', '')
                if display.startswith('PhysX_'):
                    settings['WarnAsError'] = 'false'
                    settings['PreprocessorDefinitions'] = settings.get('PreprocessorDefinitions', '').replace('WIN32;', 'WIN64;')
                    if display == 'PhysX_Profile':
                        physx = workspace / 'RanThirdParty/PhysX_3_2'
                        settings['AdditionalIncludeDirectories'] = ';'.join(str(physx / path) for path in
                            ['Include', 'Include/foundation', 'Include/physxprofilesdk', 'Source/foundation/include'])
                if display == 'GFx_Core':
                    settings['AdditionalIncludeDirectories'] = str(source_root / '=cURL/include') + ';' + settings.get('AdditionalIncludeDirectories', '')
                    settings['PreprocessorDefinitions'] = settings.get('PreprocessorDefinitions', '') + ';CURL_STATICLIB'
                if path.is_relative_to(sdk):
                    # SF_Types.h otherwise emits DLL imports/exports from a static library.
                    definitions = settings.get('PreprocessorDefinitions', '')
                    if 'SF_BUILD_STATICLIB' not in definitions.split(';'):
                        settings['PreprocessorDefinitions'] = definitions + ';SF_BUILD_STATICLIB'
            c.tool_settings(group, c.TAGS[tool], settings)
    files = c.node(document, 'ItemGroup')
    originals = original.findall('.//Files//File')
    counts = collections.Counter(Path(item.get('RelativePath')).stem.lower() for item in originals)
    missing = []
    seen_sources = set()
    inactive_legacy_items = []
    for item in originals:
        relative = item.get('RelativePath')
        ext = Path(relative).suffix.lower()
        tag = {'.cpp': 'ClCompile', '.c': 'ClCompile', '.h': 'ClInclude', '.hpp': 'ClInclude',
               '.rc': 'ResourceCompile'}.get(ext, 'None')
        if tag == 'ClCompile':
            key = relative.lower()
            if key in seen_sources:
                # Keep duplicate editor entries without compiling the same file twice.
                tag = 'None'
                inactive_legacy_items.append({'file': relative, 'reason': 'Duplicate source entry'})
            elif display == 'GFx_Render_D3D9' and Path(relative).name == 'D3D9_HALSetup.cpp':
                # The supplied D3D9_HAL.cpp already implements InitHAL/ShutdownHAL/
                # reset functions with signatures matching the current D3D9_HAL.h.
                tag = 'None'
                inactive_legacy_items.append({'file': relative, 'reason': 'Setup implemented in supplied D3D9_HAL.cpp; old API file retained'})
            seen_sources.add(key)
        generated = c.node(files, tag, Include=relative)
        if tag == 'ClCompile' and counts[Path(relative).stem.lower()] > 1:
            suffix = hashlib.sha256(relative.lower().encode('utf-8')).hexdigest()[:12]
            c.node(generated, 'ObjectFileName', '$(IntDir)%(Filename)-' + suffix + '.obj')
        if '$(' not in relative and not (path.parent / relative).exists():
            missing.append(relative)
        for name, (chosen, _, _) in configs.items():
            local = item.find("FileConfiguration[@Name='" + chosen.get('Name') + "']")
            if local is None:
                continue
            if local.get('ExcludedFromBuild', '').lower() == 'true':
                c.node(generated, 'ExcludedFromBuild', 'true', Condition=c.cond(name))
            for tool in local.findall('Tool'):
                settings = portable_settings({key: value for key, value in tool.attrib.items() if key != 'Name'})
                if tag == 'ClCompile':
                    for option in ['ObjectFile', 'PrecompiledHeaderFile', 'ProgramDataBaseFileName']:
                        settings.pop(option, None)
                    if 'RuntimeLibrary' in settings:
                        settings['RuntimeLibrary'] = '3' if name == 'Debug' else '2'
                c.tool_settings(generated, tag, settings, c.cond(name), True)
    c.node(document, 'Import', Project='$(VCTargetsPath)\\Microsoft.Cpp.targets')
    output = path.with_name(path.stem + '_2026_x64.vcxproj')
    data = c.xml_bytes(document)
    prepared.append((output, data))
    inventory.append({'name': display, 'source': str(path), 'converted': str(output),
                      'guid': project_guid, 'files': len(originals),
                      'source_sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
                      'selected_configurations': {name: cfg[0].get('Name') for name, cfg in configs.items()},
                      'original_missing_files': missing, 'runtime': 'Release=/MD; Debug=/MDd',
                      'inactive_legacy_items': inactive_legacy_items,
                      'build_verified': False})

solution = ['Microsoft Visual Studio Solution File, Format Version 12.00', '# Visual Studio Version 18',
            'VisualStudioVersion = 18.0.0.0', 'MinimumVisualStudioVersion = 10.0.40219.1']
for row in inventory:
    relative = os.path.relpath(row['converted'], source_root)
    solution += ['Project("{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}") = "' + row['name'] + '", "' + relative + '", "' + row['guid'] + '"', 'EndProject']
solution += ['Global', '\tGlobalSection(SolutionConfigurationPlatforms) = preSolution',
             '\t\tDebug|x64 = Debug|x64', '\t\tRelease|x64 = Release|x64',
             '\tEndGlobalSection', '\tGlobalSection(ProjectConfigurationPlatforms) = postSolution']
for row in inventory:
    for name in ['Debug', 'Release']:
        for kind in ['ActiveCfg', 'Build.0']:
            solution.append('\t\t' + row['guid'] + '.' + name + '|x64.' + kind + ' = ' + name + '|x64')
solution += ['\tEndGlobalSection', 'EndGlobal']
prepared.append((source_root / 'NativeDependencies_2026_x64.sln', ('\r\n'.join(solution) + '\r\n').encode('utf-8')))
hash_file = source_root / 'Tools/dependency-generated-hashes.json'
old_hashes = json.loads(hash_file.read_text(encoding='utf-8')) if hash_file.exists() else {}
for path, data in prepared:
    if path.exists() and path.read_bytes() != data:
        if hashlib.sha256(path.read_bytes()).hexdigest() != old_hashes.get(str(path)):
            raise FileExistsError('Refusing to overwrite a changed generated file: ' + str(path))
for path, data in prepared:
    if not path.exists() or path.read_bytes() != data:
        path.write_bytes(data)
hash_file.write_text(json.dumps({str(path): hashlib.sha256(data).hexdigest() for path, data in prepared}, indent=2), encoding='utf-8')
(source_root / 'Tools/dependency-conversion-inventory.json').write_text(json.dumps(inventory, indent=2), encoding='utf-8')
print('Prepared source-library projects:', len(inventory))
print('Original file memberships retained:', sum(row['files'] for row in inventory))
print('Already-missing file references:', sum(len(row['original_missing_files']) for row in inventory))
print('Compilation and linking have not been performed.')
