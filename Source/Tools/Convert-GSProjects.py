"""VS2008 -> VS2026 metadata conversion, following the existing srcuf x64 port.

Only writes in SourceGS64bit. Original vcproj/vsprops/solution files are retained.
Property-sheet settings and file-specific configuration are flattened into the
new projects so the converted build does not depend on retired .vsprops support.
"""
from pathlib import Path
import argparse
import collections
import hashlib
import json
import os
import ntpath
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
NS = "http://schemas.microsoft.com/developer/msbuild/2003"
ET.register_namespace("", NS)
REPORT = []
LISTS = {"AdditionalIncludeDirectories", "AdditionalLibraryDirectories", "AdditionalDependencies",
         "PreprocessorDefinitions", "IgnoreDefaultLibraryNames", "DisableSpecificWarnings"}
TAGS = {"VCCLCompilerTool": "ClCompile", "VCLinkerTool": "Link", "VCLibrarianTool": "Lib",
        "VCResourceCompilerTool": "ResourceCompile", "VCMIDLTool": "Midl", "VCManifestTool": "Manifest",
        "VCPreBuildEventTool": "PreBuildEvent", "VCPreLinkEventTool": "PreLinkEvent",
        "VCPostBuildEventTool": "PostBuildEvent", "VCCustomBuildTool": "CustomBuildStep", "MASM": "MASM"}
ENUMS = {
    "FloatingPointModel": {"0": "Precise", "1": "Strict", "2": "Fast"},
    "Optimization": {"0": "Disabled", "1": "MinSpace", "2": "MaxSpeed", "3": "Full"},
    "InlineFunctionExpansion": {"0": "Disabled", "1": "OnlyExplicitInline", "2": "AnySuitable"},
    "BasicRuntimeChecks": {"0": "Default", "1": "StackFrameRuntimeCheck", "2": "UninitializedLocalUsageCheck", "3": "EnableFastChecks"},
    "RuntimeLibrary": {"0": "MultiThreaded", "1": "MultiThreadedDebug", "2": "MultiThreadedDLL", "3": "MultiThreadedDebugDLL"},
    "UsePrecompiledHeader": {"0": "NotUsing", "1": "Create", "2": "Use", "3": "Use"},
    "DebugInformationFormat": {"0": "None", "1": "OldStyle", "3": "ProgramDatabase", "4": "ProgramDatabase"},
    "WarningLevel": {"0": "TurnOffAllWarnings", "1": "Level1", "2": "Level2", "3": "Level3", "4": "Level4"},
    "SubSystem": {"0": "NotSet", "1": "Console", "2": "Windows"},
    "OptimizeReferences": {"0": "", "1": "false", "2": "true"},
    "EnableCOMDATFolding": {"0": "", "1": "false", "2": "true"},
    "LargeAddressAware": {"0": "", "1": "false", "2": "true"},
    "RandomizedBaseAddress": {"0": "", "1": "false", "2": "true"},
    "DataExecutionPrevention": {"0": "", "1": "false", "2": "true"},
    "CompileAs": {"0": "Default", "1": "CompileAsC", "2": "CompileAsCpp"},
    "CompileAsManaged": {"0": "false", "1": "true", "2": "Pure", "3": "Safe"},
    "FavorSizeOrSpeed": {"0": "Neither", "1": "Speed", "2": "Size"},
    "GeneratePreprocessedFile": {"0": "", "1": "true", "2": "true"},
    "LinkTimeCodeGeneration": {"0": "Default", "1": "UseLinkTimeCodeGeneration", "2": "PGInstrument", "3": "PGOptimization", "4": "PGUpdate"},
    "UACExecutionLevel": {"0": "AsInvoker", "1": "HighestAvailable", "2": "RequireAdministrator"},
}
RENAMES = {"UsePrecompiledHeader": "PrecompiledHeader", "PrecompiledHeaderThrough": "PrecompiledHeaderFile",
           "PrecompiledHeaderFile": "PrecompiledHeaderOutputFile", "ObjectFile": "ObjectFileName",
           "EnableFunctionLevelLinking": "FunctionLevelLinking", "IgnoreDefaultLibraryNames": "IgnoreSpecificDefaultLibraries",
           "EnableIntrinsicFunctions": "IntrinsicFunctions", "OpenMP": "OpenMPSupport",
           "ForceConformanceInForLoopScope": "ForceConformanceInForLoopScope", "CommandLine": "Command",
           "OutputManifestFile": "OutputManifestFile", "XMLDocumentationFileName": "XMLDocumentationFileName"}
OBSOLETE = {"MinimalRebuild", "Detect64BitPortabilityProblems", "EnableFiberSafeOptimizations",
            "OptimizeForWindows98", "SmallerTypeCheck", "BrowseInformation", "UseUnicodeResponseFiles"}


def read_text(path):
    data = path.read_bytes()
    if data.startswith(b"\xef\xbb\xbf"):
        return data.decode("utf-8-sig")
    decl = re.search(br'encoding=[\'"]([^\'"]+)', data[:200])
    enc = decl.group(1).decode("ascii") if decl else "cp949"
    if enc.lower() == "ks_c_5601-1987":
        enc = "cp949"
    try:
        return data.decode(enc)
    except UnicodeDecodeError:
        # Solution display names can contain bytes outside Korean codepage;
        # keep all bytes round-trippable when generating the legacy solution.
        return data.decode("cp1252")


def read_xml(path):
    return ET.fromstring(re.sub(r'<\?xml[^>]*\?>', '', read_text(path), count=1))


def node(parent, name, value=None, **attrs):
    element = ET.SubElement(parent, "{" + NS + "}" + name, attrs)
    if value is not None:
        element.text = str(value)
    return element


def cond(config):
    return "'$(Configuration)|$(Platform)'=='" + config + "|x64'"


def macros(value):
    value = value.replace("$(ConfigurationName)", "$(Configuration)")
    value = value.replace("$(InputName)", "%(Filename)").replace("$(InputPath)", "%(FullPath)")
    return value


def x64_paths(value):
    value = macros(value)
    # Internal libraries and build products must be rebuilt for the target;
    # never let the linker consume the legacy flat x86 _Lib directory.
    value = re.sub(r'(?i)(\b_Lib|\b_Bin|\b_Obj)[/\\](?!x64[/\\])', r'\1\\x64\\', value)
    value = re.sub(r'(?i)(DirectX[/\\]Lib)[/\\]x86[/\\]', r'\1\\x64\\', value)
    value = re.sub(r'(?i)\$\(SolutionDir\)=DX_Lib[/\\]x86[/\\]',
                   r'$(SolutionDir)..\\RanThirdParty\\DirectX\\Lib\\x64\\', value)
    # Use the installed Windows SDK x64 DirectInput library. The old
    # DirectX import stub mixes executable section attributes (LNK4078).
    value = re.sub(r'(?i)\$\(SolutionDir\)(?:\.\.[/\\]RanThirdParty[/\\]DirectX[/\\]Lib[/\\]x64|=DX_Lib[/\\]x64)[/\\]dinput8\.lib',
                   lambda _: r'$(WindowsSdkDir)Lib\$(WindowsTargetPlatformVersion)\um\x64\dinput8.lib', value)
    value = re.sub(r'(?i)(=vld[/\\]lib)[/\\]win32[/\\]', r'\1\\Win64\\', value)
    value = re.sub(r'(?i)(boost_1_56)[/\\]lib[/\\](libboost_[\w]+)-vc90-',
                   r'\1\\stage-v145-x64\\lib\\\2-vc145-', value)
    # The current SDK's native cabinet import library exports both FCI and FDI.
    value = re.sub(r'(?i)\b(?:fci|fdi)\.lib\b', 'cabinet.lib', value)
    value = re.sub(r'(?i)\$\(SolutionDir\)=Library[/\\]cabinet\.lib', 'cabinet.lib', value)
    value = re.sub(r'(?i)\$\(SolutionDir\)=Library[/\\]dbghelp\.lib', 'dbghelp.lib', value)
    value = re.sub(r'(?i)\$\(SolutionDir\)\.\.[/\\]RanThirdParty[/\\]WindowsSDK_v6\.1[/\\]Lib[/\\]strmbase_Multibyte\.lib',
                   r'$(SolutionDir)_Lib\\x64\\$(Configuration)\\strmbase_Multibyte.lib', value)
    value = re.sub(r'(?i)(GFx)[/\\]Lib[/\\](Release|Debug)[/\\]libgfx_as2\.lib',
                   r'\1\\stage-v145-x64\\\2\\libGFx_AS2.lib', value)
    value = re.sub(r'(?i)(GFx)[/\\]Lib[/\\](Release|Debug)[/\\]libgfxexpat\.lib',
                   r'\1\\stage-v145-x64\\\2\\libgfxexpat.lib', value)
    value = re.sub(r'(?i)\$\(SolutionDir\)(?:\.\.[/\\]RanThirdParty[/\\]|=)OpenSSL[/\\]LIB[/\\]Release[/\\](libeay32|ssleay32)\.lib',
                   r'$(SolutionDir)_Lib\\x64\\Release\\\1_native.lib', value)
    return value


def merge_layers(layers):
    attrs, tools = {}, collections.OrderedDict()
    for layer in layers:
        attrs.update(layer.attrib)
        for tool in layer.findall("Tool"):
            target = tools.setdefault(tool.attrib["Name"], {})
            for key, value in tool.attrib.items():
                if key == "Name":
                    continue
                if key in LISTS and not value:
                    continue
                if key in LISTS and value and "$(NoInherit)" not in value and target.get(key):
                    separator = " " if key == "AdditionalDependencies" else ";"
                    value += separator + target[key]
                target[key] = value.replace("$(NoInherit)", "")
    return attrs, tools


def inherited_layers(element, base, stack=()):
    layers = []
    for name in element.get("InheritedPropertySheets", "").split(";"):
        if not name:
            continue
        if name in {"$(VCInstallDir)VCProjectDefaults\\UpgradeFromVC71.vsprops", "$(VCInstallDir)VCProjectDefaults\\UpgradeFromVC60.vsprops"}:
            path = Path(r"C:\Program Files (x86)\Microsoft Visual Studio 9.0\VC\VCProjectDefaults") / name.split("\\")[-1]
            layers.append(read_xml(path))
            continue
        name = name.replace("$(SolutionDir)", str(ROOT) + "/")
        path = (base / name.replace("\\", "/")).resolve()
        if not path.is_relative_to(ROOT):
            raise ValueError(f"Property sheet outside source: {path}")
        if path in stack:
            raise ValueError(f"Cyclic property sheet: {path}")
        sheet = read_xml(path)
        layers.extend(inherited_layers(sheet, path.parent, stack + (path,)))
    layers.append(element)
    return layers


def tool_settings(parent, tag, settings, condition=None, file_item=False):
    target = parent if file_item else node(parent, tag)
    for old_name, old_value in settings.items():
        if old_name in OBSOLETE:
            REPORT.append(f"Retired option: {tag}.{old_name}={old_value}")
            continue
        if old_name in {"OutputFile", "ImportLibrary", "ProgramDatabaseFile", "MapFileName", "LinkIncremental"} and tag in {"Link", "Lib"}:
            continue
        if old_name == "EnableEnhancedInstructionSet":
            # MSVC x64 has an SSE2 baseline, so VC2008 x86 /arch values don't map.
            continue
        name = RENAMES.get(old_name, old_name)
        value = x64_paths(old_value)
        if tag == 'Midl' and old_name == 'HeaderFileName':
            value = '$(IntDir)' + Path(value.replace('\\', '/')).name
        if old_name in {"AdditionalIncludeDirectories", "AdditionalLibraryDirectories", "PreprocessorDefinitions"}:
            value = re.sub(r',(?=(?:[^"]*"[^"]*")*[^"]*$)', ';', value)
        if old_name == "Outputs":
            # MSBuild items are path values; quotes belong only in commands.
            value = ';'.join(part.strip().strip('"') for part in value.split(';'))
        if old_name == "PreprocessorDefinitions":
            # VC2008 escaped definition quotes itself; MSBuild performs that escaping.
            value = value.replace('\\"', '"')
        if old_name in ENUMS:
            value = ENUMS[old_name][value]
        elif old_name == "ExceptionHandling":
            value = {"0": "false", "1": "Sync", "2": "Async", "true": "Sync", "false": "false"}[value.lower()]
        elif old_name == "TargetMachine":
            value = "MachineX64"
        elif old_name == "TargetEnvironment":
            value = "X64"
        elif old_name == "Culture":
            value = f"0x{int(value):04x}"
        elif old_name == "AdditionalDependencies":
            value = re.sub(r'(?i)/INCLUDE:[\\"]*___TBB_malloc_proxy[\\"]*',
                           '/INCLUDE:__TBB_malloc_proxy', value)
            value = ";".join(re.findall(r'"[^"]+"|[^\s;]+', value))
            value = value.replace("ggsrvlib25_32_MD.lib", "ggsrv30lib_x64_MD.lib")
        elif old_name == "AdditionalOptions":
            value = re.sub(r'(?i)/Wp64\b', '', value)
            # Raw legacy switches override the typed TargetMachine property.
            if tag in {'Link', 'Lib'}:
                value = re.sub(r'(?i)/MACHINE\s*:\s*(?:I386|X86)\b', '/MACHINE:X64', value)
                # /MP belongs to CL; legacy linker settings silently ignored it.
                value = re.sub(r'(?i)(?<!\S)/MP\d*(?=\s|$)', '', value).strip()
            value += " %(AdditionalOptions)"
        if old_name == "GeneratePreprocessedFile" and old_value == "2":
            node(target, "PreprocessSuppressLineNumbers", "true", **({"Condition": condition} if condition else {}))
        if value.lower() in {"true", "false"}:
            value = value.lower()
        if old_name in LISTS:
            value += ";%(" + name + ")"
        if value:
            node(target, name, value, **({"Condition": condition} if condition else {}))
    if not file_item and tag == "ClCompile":
        node(target, "LanguageStandard", "stdcpp14")
        node(target, "ProgramDataBaseFileName", "$(IntDir)$(ProjectName).pdb")
        node(target, "PrecompiledHeaderOutputFile", "$(IntDir)$(ProjectName).pch")
        node(target, "PrecompiledHeaderFile", settings.get("PrecompiledHeaderThrough", "stdafx.h"))
        node(target, "AdditionalOptions", "/FS %(AdditionalOptions)")
        node(target, "AdditionalIncludeDirectories", "$(WindowsSDK_IncludePath);%(AdditionalIncludeDirectories)")
        node(target, "PreprocessorDefinitions", 'WINVER=0x0601;_WIN32_WINNT=0x0601;BOOST_LIB_TOOLSET="vc145";_SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS;%(PreprocessorDefinitions)')
        node(target, "ObjectFileName", "$(IntDir)")
    if not file_item and tag in {"Link", "Lib"}:
        node(target, "OutputFile", "$(OutDir)$(TargetName)$(TargetExt)")
        node(target, "TargetMachine", "MachineX64")
        if tag == "Link":
            node(target, "AdditionalLibraryDirectories", "$(SolutionDir)_Lib\\x64\\$(Configuration);$(SolutionDir)..\\RanThirdParty\\boost_1_56\\stage-v145-x64\\lib;%(AdditionalLibraryDirectories)")
            node(target, "ProgramDatabaseFile", "$(OutDir)$(TargetName).pdb")
            node(target, "ImportLibrary", "$(SolutionDir)_Lib\\x64\\$(Configuration)\\$(TargetName).lib")
    if not file_item and tag == 'Midl':
        node(target, 'TargetEnvironment', 'X64')
        node(target, 'OutputDirectory', '$(IntDir)')


def xml_bytes(element):
    ET.indent(element, space="  ")
    return ET.tostring(element, encoding="utf-8", xml_declaration=True)


def grouped_project_files(source):
    """VS cannot load multiple items with the same Windows file identity."""
    groups = collections.OrderedDict()
    for file in source.findall('.//Files//File'):
        key = ntpath.normcase(ntpath.normpath(file.get('RelativePath')))
        groups.setdefault(key, []).append(file)
    return list(groups.values())


def merged_file_configuration(files, name):
    """An active legacy occurrence keeps a file active for this configuration."""
    local = [file.find("FileConfiguration[@Name='" + name + "']") for file in files]
    active = [config for config in local
              if config is None or config.get('ExcludedFromBuild', '').lower() != 'true']
    chosen = active if active else local
    merged = ET.Element('FileConfiguration', Name=name)
    if not active:
        merged.set('ExcludedFromBuild', 'true')
    tools = collections.OrderedDict()
    for config in chosen:
        if config is None:
            continue
        for tool in config.findall('Tool'):
            settings = tools.setdefault(tool.get('Name'), {})
            for key, value in tool.attrib.items():
                if key in settings and settings[key] != value:
                    raise ValueError('Conflicting duplicate file settings: ' +
                                     files[0].get('RelativePath') + '/' + name + '/' + key)
                settings[key] = value
    for settings in tools.values():
        ET.SubElement(merged, 'Tool', settings)
    return merged


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--apply", action="store_true")
    parser.add_argument("--refresh", action="store_true", help="Refresh only files matching the last generated hashes")
    parser.add_argument("--projects-only", action="store_true", help="Preserve the current solution and its user-selected build mappings.")
    args = parser.parse_args()
    if ROOT != Path(r"D:\srcgs\SourceGS64bit\Source"):
        raise ValueError("Unexpected target root")
    original = read_text(ROOT / "Smtm_2008.sln")
    matches = list(re.finditer(r'(?ms)^Project\("([^"\r\n]+)"\) = "([^"]+)", "([^"]+\.vcproj)", "([^"]+)"\r?\n(.*?)^EndProject', original))
    by_guid = {m[4]: m for m in matches}
    def uses_project(project_guid, target_name, seen=None):
        seen = set() if seen is None else seen
        if project_guid in seen:
            return False
        seen.add(project_guid)
        entry = by_guid[project_guid]
        if entry[2].lower() == target_name.lower():
            return True
        deps = re.findall(r'(?m)^\s*(\{[A-Fa-f0-9-]+\}) = \1', entry[5])
        return any(uses_project(dep, target_name, seen) for dep in deps)
    def uses_engine(project_guid):
        return uses_project(project_guid, 'EngineLib')
    sdk_file = ROOT / 'Tools/native-sdk-inventory.json'
    native_sdks = {row['name']: row for row in json.loads(sdk_file.read_text())} if sdk_file.exists() else {}
    prepared, inventory = [], []
    for match in matches:
        display, relative, guid = match[2], match[3], match[4]
        path = (ROOT / relative.replace("\\", "/")).resolve()
        source = read_xml(path)
        output = path.with_name(path.stem + "_2026.vcxproj")
        doc = ET.Element("{" + NS + "}Project", {"DefaultTargets": "Build"})
        configurations = collections.OrderedDict()
        for config in source.findall("Configurations/Configuration"):
            name, platform = config.get("Name").split("|")
            if name not in configurations or platform == "x64":
                configurations[name] = config
        group = node(doc, "ItemGroup", Label="ProjectConfigurations")
        for name in configurations:
            entry = node(group, "ProjectConfiguration", Include=name + "|x64")
            node(entry, "Configuration", name)
            node(entry, "Platform", "x64")
        group = node(doc, "PropertyGroup", Label="Globals")
        node(group, "ProjectGuid", guid)
        node(group, "ProjectName", display)
        node(group, "RootNamespace", source.get("RootNamespace", display))
        node(group, "WindowsTargetPlatformVersion", "10.0.26100.0")
        node(group, "VCToolsVersion", "14.50.35717")
        node(group, "Keyword", "Win32Proj")
        if display in {'GUIBase', 'RanOnlineEd'}:
            # The SDK projects are outside the current solution configuration.
            # MSBuild otherwise strips Configuration/Platform despite explicit mapping.
            node(group, 'ShouldUnsetParentConfigurationAndPlatform', 'false')
        node(doc, "Import", Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props")
        effective = {}
        has_masm = any(t.get("Name") == "MASM" for t in source.iter("Tool"))
        for name, config in configurations.items():
            attrs, tools = merge_layers(inherited_layers(config, path.parent))
            effective[name] = attrs, tools
            group = node(doc, "PropertyGroup", Label="Configuration", Condition=cond(name))
            node(group, "ConfigurationType", {"1": "Application", "2": "DynamicLibrary", "4": "StaticLibrary"}[attrs["ConfigurationType"]])
            node(group, "PlatformToolset", "v145")
            node(group, "UseDebugLibraries", str(name.lower().startswith("debug")).lower())
            if attrs.get("UseOfMFC") in {"1", "2"}:
                node(group, "UseOfMfc", {"1": "Static", "2": "Dynamic"}[attrs["UseOfMFC"]])
            if attrs.get("CharacterSet") in {"1", "2"}:
                node(group, "CharacterSet", {"1": "Unicode", "2": "MultiByte"}[attrs["CharacterSet"]])
            if attrs.get("WholeProgramOptimization") in {"1", "true"}:
                node(group, "WholeProgramOptimization", "true")
        node(doc, "Import", Project="$(VCTargetsPath)\\Microsoft.Cpp.props")
        if has_masm:
            node(node(doc, "ImportGroup", Label="ExtensionSettings"), "Import", Project="$(VCTargetsPath)\\BuildCustomizations\\masm.props")
        group = node(doc, "PropertyGroup")
        node(group, "SolutionDir", str(ROOT) + "\\", Condition="'$(SolutionDir)'=='' Or '$(SolutionDir)'=='*Undefined*'")
        node(group, "IntDir", "$(SolutionDir)_Obj\\x64\\$(Configuration)\\$(ProjectName)\\")
        for name, (attrs, tools) in effective.items():
            group = node(doc, "PropertyGroup", Condition=cond(name))
            static = attrs["ConfigurationType"] == "4"
            kind = "VCLibrarianTool" if static else "VCLinkerTool"
            filename = tools.get(kind, {}).get("OutputFile", display + (".lib" if static else ".exe"))
            filename = macros(filename).replace('"', '').replace("\\", "/").split("/")[-1].strip()
            stem, ext = os.path.splitext(filename)
            node(group, "TargetName", display if stem == "$(TargetName)" else (stem or display))
            node(group, "TargetExt", ext or (".lib" if static else ".exe"))
            node(group, "OutDir", "$(SolutionDir)" + ("_Lib" if static else "_Bin") + "\\x64\\$(Configuration)\\")
            node(group, "LinkIncremental", "false")
            group = node(doc, "ItemDefinitionGroup", Condition=cond(name))
            for tool, settings in tools.items():
                if tool not in TAGS:
                    if settings:
                        REPORT.append(f"Retired tool: {display}/{name}/{tool}: {settings}")
                    continue
                if tool == "VCPostBuildEventTool" and settings.get("CommandLine"):
                    # Old publishing commands target shared x86/runtime trees.
                    # Keep their text for review, never deploy as a side effect.
                    REPORT.append(f"Legacy publishing event retained in vcproj, disabled in x64: {display}/{name}")
                    continue
                if tool == 'VCCLCompilerTool' and display == 'cryptlib':
                    # Crypto++ is linked into /MD game and server projects.
                    settings = dict(settings, RuntimeLibrary='3' if name.lower().startswith('debug') else '2')
                if tool == 'VCLibrarianTool' and display == 'GUIBase' and 'JSONcpp' in native_sdks:
                    settings = dict(settings, AdditionalDependencies=settings.get('AdditionalDependencies', '').replace(
                        'Json.lib', '"$(SolutionDir)_Lib\\x64\\' + ('Debug' if name == 'Debug' else 'Release') + '\\Json.lib"'))
                if tool == 'VCLinkerTool' and uses_project(guid, 'RanLogicServer'):
                    dependencies = settings.get('AdditionalDependencies', '')
                    if 'ggsrv' not in dependencies.lower():
                        settings = dict(settings, AdditionalDependencies=dependencies +
                            ' "$(SolutionDir)=nProtect/ggsrv30lib_x64_MD.lib"')
                if tool == 'VCLinkerTool' and display == 'RanOnlineEd' and 'ToolkitControls' in native_sdks:
                    settings = dict(settings, AdditionalDependencies=re.sub(
                        r'(?i)"[^"\s]*[/\\]ToolkitPro[^"\s]*\.lib"',
                        '"$(SolutionDir)_Lib\\\\x64\\\\' + ('Debug' if name == 'Debug' else 'Release') + '\\\\ToolkitControls1502_native.lib"',
                        settings.get('AdditionalDependencies', '')))
                if tool == 'VCLinkerTool' and attrs['ConfigurationType'] in {'1', '2'} and uses_engine(guid):
                    if display == 'XmlConvert':
                        # /MD consumers require the DLL C++ standard library.
                        ignored = settings.get('IgnoreDefaultLibraryNames', '').split(';')
                        settings = dict(settings, IgnoreDefaultLibraryNames=';'.join(
                            lib for lib in ignored if lib.strip().lower() != 'msvcprt.lib'))
                    # EngineLib's PhysX implementation uses the supplied 3.2 win64 SDK.
                    suffix = 'DEBUG' if name.lower().startswith('debug') else ''
                    physx_names = [f'PhysX3{suffix}_x64.lib', f'PhysX3Common{suffix}_x64.lib',
                                   f'PhysX3Cooking{suffix}_x64.lib', f'PxTask{suffix}.lib',
                                   f'PhysXVisualDebuggerSDK{suffix}.lib']
                    native_physx = ' '.join('"$(SolutionDir)..\\RanThirdParty\\PhysX_3_2\\Lib\\win64\\' + lib + '"'
                                          for lib in physx_names)
                    native_physx += ' "$(SolutionDir)_Lib\\x64\\$(Configuration)\\PhysX3Extensions_native.lib"'
                    native_physx += ' "$(SolutionDir)_Lib\\x64\\$(Configuration)\\PhysXProfileSDK_native.lib"'
                    native_png = '"$(SolutionDir)_Lib\\x64\\$(Configuration)\\libpng14_native.lib"'
                    dependencies = settings.get('AdditionalDependencies', '')
                    system_names = ['version.lib', 'dbghelp.lib', 'imm32.lib']
                    native_system = ' '.join(lib for lib in system_names if lib not in dependencies.lower())
                    dx_names = ['dsound.lib', 'dinput8.lib', 'dxerr9.lib', 'd3dx9.lib',
                                'd3d9.lib', 'd3dxof.lib', 'dxguid.lib']
                    native_directx = ' '.join('"$(SolutionDir)..\\RanThirdParty\\DirectX\\Lib\\x64\\' + lib + '"'
                                             for lib in dx_names if lib not in dependencies.lower())
                    settings = dict(settings, AdditionalDependencies=dependencies + ' ' + native_physx + ' ' + native_png + ' ' + native_directx + ' ' + native_system)
                if tool == 'VCLinkerTool' and name == 'Release':
                    dependencies = settings.get('AdditionalDependencies', '')
                    if 'libeay32' in dependencies.lower() or 'ssleay32' in dependencies.lower():
                        extra = ' '.join(lib for lib in ['crypt32.lib', 'advapi32.lib', 'user32.lib', 'gdi32.lib', 'ws2_32.lib']
                                         if lib not in dependencies.lower())
                        settings = dict(settings, AdditionalDependencies=dependencies + ' ' + extra)
                tool_settings(group, TAGS[tool], settings)
                if tool == 'VCCLCompilerTool' and name == 'Release':
                    compiler = group.find('{' + NS + '}ClCompile')
                    node(compiler, 'AdditionalIncludeDirectories',
                         '$(SolutionDir)..\\RanThirdParty\\NativeSources\\openssl-1.0.2j\\inc32;'
                         '$(SolutionDir)..\\RanThirdParty\\NativeSources\\openssl-1.0.2j\\inc32\\openssl;%(AdditionalIncludeDirectories)')
        files = node(doc, "ItemGroup")
        duplicate_stems = collections.Counter(Path(file.get('RelativePath')).stem.lower()
                                             for file in source.findall('.//Files//File')
                                             if Path(file.get('RelativePath')).suffix.lower() in {'.cpp', '.c', '.cc', '.cxx'})
        count = 0
        file_groups = grouped_project_files(source)
        for file_group in file_groups:
            file = file_group[0]
            name = file.get("RelativePath")
            ext = Path(name).suffix.lower()
            custom = any(t.get("Name") == "VCCustomBuildTool" and t.get("CommandLine")
                         for item in file_group for t in item.iter("Tool"))
            tag = "CustomBuild" if custom else {".cpp": "ClCompile", ".c": "ClCompile", ".cc": "ClCompile", ".cxx": "ClCompile", ".h": "ClInclude", ".hpp": "ClInclude", ".rc": "ResourceCompile", ".idl": "Midl", ".odl": "Midl", ".asm": "MASM" if has_masm else "None"}.get(ext, "None")
            entry = node(files, tag, Include=name)
            if tag == 'ClCompile' and duplicate_stems[Path(name).stem.lower()] > 1:
                suffix = hashlib.sha256(name.lower().encode('utf-8')).hexdigest()[:12]
                node(entry, 'ObjectFileName', '$(IntDir)%(Filename)-' + suffix + '.obj')
            count += len(file_group)
            for conf_name, chosen in configurations.items():
                separate_member = (
                    (display == 'SigmaCore' and ntpath.normcase(ntpath.normpath(name)) == r'file\excel\minexcel.cpp') or
                    (display == 'RanLogic' and name.lower().endswith(('excel.cpp', 'excelreader.cpp'))) or
                    (display == 'RanLogicClient' and ntpath.normcase(ntpath.normpath(name)) == r'glgaeaclientex.cpp'))
                if separate_member:
                    node(entry, 'ExcludedFromBuild', 'false', Condition=cond(conf_name))
                    node(entry, 'PrecompiledHeader', 'Use', Condition=cond(conf_name))
                    if display == 'RanLogic':
                        node(entry, 'PrecompiledHeaderFile', '../pch.h', Condition=cond(conf_name))
                    node(entry, 'FunctionLevelLinking', 'true', Condition=cond(conf_name))
                    continue
                # These unity units contain gameplay code and Excel forwarding functions.
                # Give each function its own COMDAT so /OPT:REF keeps only actual callers.
                if display == 'RanLogic' and ntpath.normcase(ntpath.normpath(name)) in {
                        r'unitybuildranlogic.cpp',
                        r'character\unitybuildranlogiccharacter.cpp',
                        r'npctalk\unitybuildranlogicnpctalk.cpp'}:
                    node(entry, 'FunctionLevelLinking', 'true', Condition=cond(conf_name))
                file_config = merged_file_configuration(file_group, chosen.get('Name'))
                if file_config is None:
                    continue
                condition = cond(conf_name)
                if file_config.get("ExcludedFromBuild", "").lower() == "true":
                    node(entry, "ExcludedFromBuild", "true", Condition=condition)
                for tool in file_config.findall("Tool"):
                    settings = {k: v for k, v in tool.attrib.items() if k != "Name"}
                    if tag == "ClCompile":
                        for output_option in {"ObjectFile", "PrecompiledHeaderFile", "ProgramDataBaseFileName"}:
                            settings.pop(output_option, None)
                    tool_settings(entry, tag, settings, condition, True)
        dependencies = re.findall(r'(?m)^\s*(\{[A-Fa-f0-9-]+\}) = \1', match[5])
        refs = node(doc, "ItemGroup")
        sdk_name = {'GUIBase': 'JSONcpp', 'RanOnlineEd': 'ToolkitControls'}.get(display)
        if sdk_name in native_sdks:
            sdk = native_sdks[sdk_name]
            entry = node(refs, 'ProjectReference', Include=os.path.relpath(sdk['project'], path.parent))
            node(entry, 'Project', sdk['guid'])
            # Native SDK projects live outside the human-edited main solution.
            # Explicit metadata preserves x64/configuration through solution builds.
            node(entry, 'ToolsVersion', 'Current')
            node(entry, 'SetPlatform', 'Platform=x64')
            for conf_name in configurations:
                node(entry, 'SetConfiguration', 'Configuration=' + ('Debug' if conf_name == 'Debug' else 'Release'), Condition=cond(conf_name))
            node(entry, 'AdditionalProperties', 'VisualStudioVersion=18.0;VCTargetsPath=$(VCTargetsPath)')
            node(entry, 'LinkLibraryDependencies', 'false' if display == 'GUIBase' else 'true')
        for dep in dependencies:
            dep_match = by_guid[dep]
            dep_path = ROOT / dep_match[3].replace("\\", "/")
            dep_path = dep_path.with_name(dep_path.stem + "_2026.vcxproj")
            entry = node(refs, "ProjectReference", Include=os.path.relpath(dep_path, path.parent))
            node(entry, "Project", dep)
            # Link executable/DLL references, while keeping static archives separate.
            # MSBuild resolves the static libraries' transitive references for callers.
            for name, (attrs, _) in effective.items():
                node(entry, "LinkLibraryDependencies", "false" if attrs['ConfigurationType'] == '4' else "true", Condition=cond(name))
        node(doc, "Import", Project="$(VCTargetsPath)\\Microsoft.Cpp.targets")
        if has_masm:
            node(node(doc, "ImportGroup", Label="ExtensionTargets"), "Import", Project="$(VCTargetsPath)\\BuildCustomizations\\masm.targets")
        # Temporary core profile authorized by the user, following EP9.
        # Server authentication and all separately generated x86 tools retain their SDKs.
        if display in {'Basic', 'Emulator', 'RanLogicClient'}:
            profile_group = node(doc, 'ItemDefinitionGroup', Condition="'$(Platform)'=='x64'")
            profile_compile = node(profile_group, 'ClCompile')
            node(profile_compile, 'PreprocessorDefinitions', 'GS_EP9_CORE_PROFILE;' +
                 ('NO_GAMEGUARD;NO_GAMEGARD;' if display == 'Basic' else '') +
                 '%(PreprocessorDefinitions)')
            for profile_deps in doc.iter('{' + NS + '}AdditionalDependencies'):
                profile_deps.text = ';'.join(value for value in (profile_deps.text or '').split(';')
                    if not re.search(r'libxl\.lib|AHClientInterface\.lib|NPGameLib_[^;]*\.lib', value, re.I))
        # Native DirectXFile support follows EP9 and does not load legacy d3dxof.dll.
        for native_dx_deps in doc.iter('{' + NS + '}AdditionalDependencies'):
            values = []
            for value in (native_dx_deps.text or '').split(';'):
                if re.search(r'd3dxof\.lib', value, re.I):
                    continue
                if re.search(r'(?:[\\/])d3dx9\.lib"?$', value, re.I):
                    value = '"$(SolutionDir)..\\RanThirdParty\\DirectX43\\lib\\x64\\d3dx9.lib"'
                values.append(value)
            native_dx_deps.text = ';'.join(values)
        # Native tools load system x64 dbghelp beside original x86 client tools.
        if output.name in {'SpecialTool_2008_2026.vcxproj', 'TexEncrypt_2008_2026.vcxproj', 'SymbolServer_2008_2026.vcxproj'}:
            dbg_group = ET.Element('{' + NS + '}ItemDefinitionGroup', {'Condition': "'$(Platform)'=='x64'"})
            dbg_link = ET.SubElement(dbg_group, '{' + NS + '}Link')
            ET.SubElement(dbg_link, '{' + NS + '}DelayLoadDLLs').text = 'dbghelp.dll;%(DelayLoadDLLs)'
            ET.SubElement(dbg_link, '{' + NS + '}AdditionalOptions').text = '/INCLUDE:__pfnDliNotifyHook2 %(AdditionalOptions)'
            ET.SubElement(dbg_link, '{' + NS + '}AdditionalDependencies').text = 'delayimp.lib;%(AdditionalDependencies)'
            target_index = next(i for i, node in enumerate(doc) if node.tag == '{' + NS + '}Import' and 'Microsoft.Cpp.targets' in node.get('Project', ''))
            doc.insert(target_index, dbg_group)
        prepared.append((output, xml_bytes(doc)))
        inventory.append({"project": display, "source": relative, "converted": str(output.relative_to(ROOT)),
                          "files": count, "configurations": list(configurations), "dependencies": len(dependencies),
                          "unique_files": len(file_groups),
                          "duplicate_file_entries_merged": [
                              {"file": group[0].get('RelativePath'), "occurrences": len(group)}
                              for group in file_groups if len(group) > 1],
                          "source_sha256": hashlib.sha256(path.read_bytes()).hexdigest()})
    new_solution = original.replace("Format Version 10.00", "Format Version 12.00").replace("# Visual Studio 2008", "# Visual Studio Version 18\nVisualStudioVersion = 18.0.0.0\nMinimumVisualStudioVersion = 10.0.40219.1")
    new_solution = re.sub(r'\.vcproj"', '_2026.vcxproj"', new_solution)
    # Recreate x64 mappings from the real original Win32 selection; the old x64
    # entries pointed at Win32 and usually had no Build.0 selection.
    new_solution = re.sub(r'(?ms)(GlobalSection\(SolutionConfigurationPlatforms\) = preSolution\n)(.*?)(\s*EndGlobalSection)',
                          lambda m: m[1] + ''.join(line for line in m[2].splitlines(True) if "|x64" in line) + m[3], new_solution.replace("\r\n", "\n"))
    def mappings(match):
        lines = []
        for line in match[2].splitlines():
            if "|Win32." in line:
                guid = re.search(r'\{[^}]+\}', line)[0]
                # Publishing helper projects copy to shared deployment folders.
                if by_guid.get(guid) and by_guid[guid][2].startswith("SymbolServer") and ".Build.0" in line:
                    continue
                lines.append(line.replace("|Win32", "|x64") + "\n")
        return match[1] + ''.join(lines) + match[3]
    new_solution = re.sub(r'(?ms)(GlobalSection\(ProjectConfigurationPlatforms\) = postSolution\n)(.*?)(\s*EndGlobalSection)', mappings, new_solution)
    # The local converted solution must not contact the original owner's TFS server.
    # Keep the binding and sidecar files in the original VS2008 workspace intact.
    new_solution = re.sub(
        r'(?m)^\s*GlobalSection\((?:TeamFoundationVersionControl|SourceCodeControl)\)'
        r'[^\n]*\n[\s\S]*?^\s*EndGlobalSection[^\n]*\n', '', new_solution)
    if args.apply:
        hash_file = ROOT / "Tools/conversion-generated-hashes.json"
        last_hashes = json.loads(hash_file.read_text(encoding='utf-8-sig')) if hash_file.exists() else {}
        for path, data in prepared:
            if path.exists() and path.read_bytes() != data:
                key = str(path.relative_to(ROOT))
                if not args.refresh or hashlib.sha256(path.read_bytes()).hexdigest() != last_hashes.get(key):
                    raise FileExistsError(f"Refusing to overwrite changed conversion: {path}")
        solution_path = ROOT / "Smtm_2026_x64.sln"
        if args.projects_only:
            solution_bytes = solution_path.read_bytes()
            REPORT.append('Current solution and its user-selected build mappings preserved (--projects-only).')
        else:
            solution_bytes = new_solution.replace('\n', '\r\n').encode('utf-8')
        if solution_path.exists() and solution_path.read_bytes() != solution_bytes:
            if not args.refresh or hashlib.sha256(solution_path.read_bytes()).hexdigest() != last_hashes.get(solution_path.name):
                raise FileExistsError(f"Refusing to overwrite changed solution: {solution_path}")
        for path, data in prepared:
            path.write_bytes(data)
        if not args.projects_only:
            solution_path.write_bytes(solution_bytes)
        hashes = {str(path.relative_to(ROOT)): hashlib.sha256(data).hexdigest() for path, data in prepared}
        hashes[solution_path.name] = hashlib.sha256(solution_bytes).hexdigest()
        hash_file.write_text(json.dumps(hashes, indent=2), encoding='utf-8')
        (ROOT / "Tools/conversion-inventory.json").write_text(json.dumps(inventory, ensure_ascii=False, indent=2), encoding="utf-8")
        (ROOT / "Tools/conversion-notes.txt").write_text('\n'.join(sorted(set(REPORT))), encoding="utf-8")
    print(f"Prepared {len(prepared)} projects, {sum(i['files'] for i in inventory)} files. Apply={args.apply}")


if __name__ == "__main__":
    main()
