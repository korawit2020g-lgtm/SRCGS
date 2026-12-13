"""Record measured conversion status without claiming a complete game build."""
from pathlib import Path
import json
import re
import hashlib
from datetime import datetime

root = Path(__file__).resolve().parents[1]
validation = json.loads((root / 'Tools/conversion-validation.json').read_text(encoding='utf-8'))
generated = json.loads((root / 'Tools/conversion-generated-hashes.json').read_text(encoding='utf-8'))
patches = []
patches_by_file = {}
dependency_inventory_path = root / 'Tools/dependency-conversion-inventory.json'
dependency_inventory = json.loads(dependency_inventory_path.read_text(encoding='utf-8')) if dependency_inventory_path.exists() else []
dependency_hashes_path = root / 'Tools/dependency-generated-hashes.json'
if dependency_hashes_path.exists():
    for path, expected_hash in json.loads(dependency_hashes_path.read_text(encoding='utf-8')).items():
        if hashlib.sha256(Path(path).read_bytes()).hexdigest() != expected_hash:
            raise SystemExit('Generated dependency project/solution changed: ' + path)
native_hashes_path = root / 'Tools/native-sdk-generated-hashes.json'
if native_hashes_path.exists():
    for path, expected_hash in json.loads(native_hashes_path.read_text(encoding='utf-8')).items():
        if hashlib.sha256(Path(path).read_bytes()).hexdigest() != expected_hash:
            raise SystemExit('Generated native SDK file changed: ' + path)
for entry in dependency_inventory:
    if hashlib.sha256(Path(entry['source']).read_bytes()).hexdigest() != entry['source_sha256']:
        raise SystemExit('Original dependency project changed: ' + entry['source'])
for relative, expected_hash in generated.items():
    if hashlib.sha256((root / relative).read_bytes()).hexdigest() != expected_hash:
        raise SystemExit('Generated project/solution changed: ' + relative)
for manifest in sorted((root / 'Tools/Backups').glob('*/manifest.json')):
    for entry in json.loads(manifest.read_text(encoding='utf-8')):
        if hashlib.sha256((root / entry['backup']).read_bytes()).hexdigest() != entry['before']:
            raise SystemExit('Backup changed: ' + entry['backup'])
        patches.append(entry)
        key = str((root / entry['file']).resolve()).lower()
        patches_by_file.setdefault(key, []).append(entry)
for key, history in patches_by_file.items():
    terminal = [entry for entry in history if not any(other['before'] == entry['after'] for other in history)]
    if len(terminal) != 1 or hashlib.sha256(Path(key).read_bytes()).hexdigest() != terminal[0]['after']:
        raise SystemExit('Patched file changed or has ambiguous backup history: ' + key)
logs = []
for path in sorted((root / 'Tools').glob('build-*-x64.log')):
    stem = path.name.removeprefix('build-').removesuffix('-x64.log')
    name, configuration = stem.rsplit('-', 1)
    stage = 'ClCompile' if name.startswith('compile-only-') else 'Build'
    content = path.read_text(encoding='utf-8-sig', errors='replace')
    # MSBuild's summary repeats diagnostic lines; retain distinct diagnostics.
    errors = list(dict.fromkeys(re.sub(r'^\s*\d+>', '', line).strip()
                               for line in content.splitlines() if re.search(r'\b(?:fatal\s+)?error\s+(?:C|D|RC|MIDL|LNK|MSB)\d+', line)))
    completed = list(dict.fromkeys(match[1] for line in content.splitlines()
                                  if '-- FAILED' not in line
                                  for match in [re.search(r'Done Building Project "([^"]+\.vcxproj)"', line)]
                                  if match))
    logs.append({'target': name, 'log': str(path),
                 'configuration': configuration + '|x64', 'stage': stage,
                 'last_modified': datetime.fromtimestamp(path.stat().st_mtime).isoformat(),
                 'succeeded': 'Build succeeded.' in content and 'Build FAILED.' not in content,
                 'contains_failed_builds': 'Build FAILED.' in content,
                 'completed_project_builds': completed,
                 'non_link_error_diagnostics': sum(not re.search(r'\berror\s+LNK\d+', error) for error in errors),
                 'distinct_error_diagnostics': len(errors), 'errors': errors})
completed_paths = {str(Path(path).resolve()).lower() for log in logs if log['stage'] == 'Build'
                   for path in log['completed_project_builds']}
dependency_inventory = [dict(entry, build_verified=str(Path(entry['converted']).resolve()).lower() in completed_paths)
                        for entry in dependency_inventory]
status = {
    'date': '2026-10-04', 'scope': str(root.parent),
    'state': 'conversion_incomplete',
    'solution': str(root / 'Smtm_2026_x64.sln'),
    'toolset': 'v145', 'vc_tools_version': '14.50.35717', 'windows_sdk': '10.0.26100.0',
    'configuration_built': 'Release|x64 (partial solution; see individual build results)',
    'configuration_not_verified': ['Debug|x64', 'ReleaseD|x64'],
    'projects_converted': validation['projects'], 'source_memberships_preserved': validation['source_files'],
    'unique_project_files': validation.get('unique_source_files', validation['source_files']),
    'duplicate_file_entries_merged': validation.get('duplicate_file_entries_merged', []),
    'metadata_audit_failures': validation['metadata_failures'],
    'original_missing_references': validation['baseline_missing_files'],
    'active_missing_release_files': validation.get('active_missing_release_files', []),
    'architecture_evidence': validation['architecture'], 'compatibility_patches': patches, 'builds': logs,
    'latest_full_solution_log': str(root / 'Tools/build-Build-Release-x64.log'),
    'rebuilt_support_libraries': ['Boost 1.56 (11 libraries)', 'GFx AS2/Expat and third-party dependencies',
                                 'DirectShow BaseClasses', 'LibZplay PNG 1.4.1', 'PhysX Extensions/Profile'],
    'new_toolkit': {
        'library': str(root.parent / 'XtremeToolKit/Lib/ToolkitPro1502vc90DS.lib'),
        'coff_machine': '0x14c (x86)', 'coff_members': 518,
        'library_name_version': '15.0.2 / vc90 (VS2008)',
        'new_header_version': '15.0.1', 'existing_source_header_version': '15.0.2',
        'matches_old_tool_link_path': True,
        'resolves_x64_dependency': False,
        'previous_19_3_evaluation_runtime': 'ToolkitProEval1930vc90D.dll (different package)',
        'native_controls_rebuilt': True,
        'native_output': str(root / '_Lib/x64/Release/ToolkitControls1502_native.lib'),
        'required': 'Current RanOnlineEd control dependencies have been rebuilt from supplied 15.0.2 implementation source; original prebuilt library remains x86.'
    },
    'remaining_work': [
        'Supply matching GFx source versions: current core Renderer2D, AS3 Video/NetStream and D3D9 shader implementation/header versions conflict.',
        'Supply compatible LibXL 3.9.0 x64 and client protection SDKs; existing packages are x86. Json and native MSVC OpenSSL/Toolkit controls are now rebuilt from real matching source.',
        'Supply matching native x64 VTC launcher implementation: the old GuardUpdate.cpp has different signatures and does not implement the current domain/folder/port API.',
        'Use matching native x64 protection headers and callback ABI; the old client DWORD callback/pointer contract is not a verified x64 interface.',
        'Build and verify game/client/server executables; current library build success is not runtime verification.'
    ],
    'targeted_source_compile_verification': [log for log in logs if log['stage'] == 'ClCompile'],
    'publishing_events': 'Disabled in converted x64 projects; original vcproj events retained.',
    'source_control': 'Old TFS bindings are omitted from the converted solution; original solution and sidecar files retained.',
    'reference_directories': validation['references'],
    'boost': {'version': '1.56.0', 'rebuilt_toolset': 'msvc-14.5', 'address_model': 64,
              'stage': str(root.parent / 'RanThirdParty/boost_1_56/stage-v145-x64/lib'),
              'libraries': ['atomic', 'chrono', 'date_time', 'filesystem', 'random', 'regex',
                            'serialization', 'signals', 'system', 'thread', 'wserialization'],
              'original_libraries_preserved': True},
    'external_library_audit': str(root / 'Tools/external-library-architecture.json'),
    'native_sdk_source_builds': {
        'solution': str(root / 'NativeSDKs_2026_x64.sln'),
        'jsoncpp': 'Official 0.5.0 source; all eight GUIBase header files matched after removing comments/whitespace. Native Json.lib and GUIBase Release build succeeded.',
        'openssl': 'Official 1.0.2j source compiled with MSVC v145 x64 /MD, no assembly optimization; Release callers use its matching generated headers and native libeay32/ssleay32 archives.',
        'toolkit_controls': 'Existing 15.0.2 implementation: 18 actual source files rebuilt as ToolkitControls1502_native.lib. RanOnlineEd uses the matching 15.0.2 headers.',
        'licensing': 'Original vendor edition definitions and application license calls retained.',
        'runtime_verified': False
    },
    'openssl_additional_archives': {
        'files': ['RanThirdParty/OpenSSL/lib/libcrypto.a', 'RanThirdParty/OpenSSL/lib/libssl.a'],
        'architecture': 'x64 COFF', 'package': 'MinGW OpenSSL 1.0.2j',
        'unresolved_runtime_examples': ['___chkstk_ms', '__imp__iob'],
        'msvc_compatibility_verified': False,
        'configured_as_link_inputs': False
    },
    'prepared_source_dependencies': {
        'solution': str(root / 'NativeDependencies_2026_x64.sln'),
        'projects': dependency_inventory,
        'status': 'Release x64 compilation performed; see dependency build logs and native archive evidence. Final game linking remains incomplete.',
        'main_solution_link_inputs_changed': True
    },
    'excel_archive_granularity': 'Native x64 Excel implementations compile as separate archive members. All original functions remain; executables that do not use Excel no longer import LibXL solely through unity builds.',
    'pending_link_verification': {
        'change': 'Executable/DLL ProjectReferences link native libraries; static archives remain separate. Crypto++ uses the same DLL CRT as the consumers.',
        'target': 'AgentServer',
        'verified': True,
        'reason': 'AgentServer and RanOnlineEd incremental Release x64 builds succeeded with zero errors after isolating native Excel exports and configuring matching native SDKs.',
        'last_completed_build': str(root / 'Tools/build-AgentServer-RanOnlineEd-Release-x64.log')
    },
}
(root / 'Tools/migration-status.json').write_text(json.dumps(status, ensure_ascii=False, indent=2), encoding='utf-8')
print('Status written. Source patch backups verified:', len(patches))
