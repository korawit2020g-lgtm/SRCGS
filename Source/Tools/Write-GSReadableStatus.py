"""Write a short measured status and preserve the preceding readable report."""
from pathlib import Path
from datetime import datetime
import json
import shutil

root = Path(__file__).resolve().parents[1]
status = json.loads((root / 'Tools/migration-status.json').read_text(encoding='utf-8'))
destination = root.parent / 'X64_MIGRATION_STATUS.txt'
if destination.exists():
    history = root / 'Tools/Backups/20261004-readable-status'
    history.mkdir(parents=True, exist_ok=True)
    shutil.copy2(destination, history / (datetime.now().strftime('%Y%m%d-%H%M%S-%f-') + destination.name))
native = [row for row in status['architecture_evidence'] if set(row['machines']) == {'0x8664'}]
libraries = [row for row in native if Path(row['path']).suffix.lower() == '.lib']
binaries = [row for row in native if Path(row['path']).suffix.lower() in {'.exe', '.dll', '.ocx'}]
full = next((row for row in status['builds'] if row['target'] == 'Build' and row.get('configuration') == 'Release|x64'), None)
lines = [
    'SourceGS64bit - Visual Studio 2026 x64 migration (' + status['date'] + ')', '',
    'STATUS: INCOMPLETE. Full game/client/server executables do not yet link successfully.',
    'Runtime behavior, Debug and ReleaseD are not verified.', '',
    'Open Source\\Smtm_2026_x64.sln and select Release | x64.',
    'MSVC v145 / 14.50.35717; Windows SDK 10.0.26100.0.',
    f"Converted {status['projects_converted']} main projects; preserved {status['source_memberships_preserved']} file memberships.",
    f"Unique project file items: {status.get('unique_project_files', status['source_memberships_preserved'])}; duplicate legacy occurrences merged: {len(status.get('duplicate_file_entries_merged', []))} groups.",
    f"Metadata/architecture audit failures: {len(status['metadata_audit_failures'])}.",
    f"Native machine 0x8664 confirmed: {len(libraries)} libraries and {len(binaries)} executable/DLL/OCX outputs.",
    f"Original missing references: {len(status['original_missing_references'])}; active Release inputs missing: {len(status.get('active_missing_release_files', []))}.",
    'Detailed binary paths and SHA256 evidence: Source\\Tools\\conversion-validation.json.', '',
    'Native Release libraries built include SigmaCore, EngineLib, RanLogic, RanLogicServer,',
    'RanUI, RanLogicClient, libprotobuf, Boost, TBB, audio libraries and Crypto++.',
    'Rebuilt support libraries include GFx AS2/Expat, Expat/zlib/JPEG/PNG,',
    'DirectShow BaseClasses, LibZplay PNG 1.4.1, and PhysX Extensions/Profile.', '',
    'Remaining supplied SDK constraints:',
    '* XtremeToolKit\\Lib\\ToolkitPro1502vc90DS.lib is x86 (518 COFF members).',
    '  New headers report 15.0.1; current Source headers report 15.0.2.',
    '  Existing 15.0.2 implementation rebuilt as ToolkitControls1502_native.lib for RanOnlineEd.',
    '  RanOnlineEd now compiles against those matching 15.0.2 headers.',
    '* LibXL 3.9.0 supplied library is x86; its matching x64 vendor package is required.',
    '* Native MSVC OpenSSL 1.0.2j /MD libraries built successfully; Release callers use matching headers.',
    '  OpenSSL libcrypto.a/libssl.a are x64 MinGW 1.0.2j archives referencing MinGW/legacy CRT symbols.',
    '  Their MSVC compatibility is not verified; they are not configured as replacement libraries.',
    '* Client NPGameLib/AHClientInterface supplied here are x86.',
    '  The supplied GameGuard server library is genuine x64.',
    '  Native client headers/callback ABI are also required; old DWORD pointer callbacks are not verified for x64.',
    '* VTC launcher: current vt_Autoupdate/ vt_run API requires matching x64 implementation.',
    '  Existing GuardUpdate.cpp implements a different older API.',
    '* GFx Core Renderer2D, AS3 Video/NetStream and D3D9 shader sources/headers do not match.',
    '  Their current source builds fail; a consistent GFx SDK package is required.', '',
    '* JSONcpp 0.5.0 implementation fetched from its official repository; all eight headers match.',
    '  Json.lib and GUIBase Release archives now build successfully as x64.',
    '  GUI event smart pointers and the SymbolServer context capture were ported to native x64.',
    '  Compile-only checks for these components are separate from archive/executable linking.', '',
    'Native Excel export implementations are separate archive members; no Excel functions were removed.',
    'SNSTool, AgentServer and RanOnlineEd Release x64 executable builds passed.',
    'AgentServer/RanOnlineEd targeted build: 0 errors. Runtime behavior is not verified.', '',
    'Original vcproj/vsprops/sln files and prebuilt libraries are preserved.',
    'Duplicate project entries are merged for Visual Studio loading; physical source files are preserved.',
    'Source patch originals and report snapshots: Source\\Tools\\Backups.',
    'Earlier build logs: Source\\Tools\\BuildHistory.',
    'Converted solution omits the original TFS binding and legacy publishing events.',
    'Original source-control sidecars and publishing commands are retained.',
    'Build helper rejects Clean/Rebuild; use incremental Build.', '',
    'Main build: Source\\Build_x64.cmd',
    'Support source solution: Source\\NativeDependencies_2026_x64.sln',
    'Instructions and required SDKs: README_VS2026_x64.txt',
    'Full status and logs: Source\\Tools\\migration-status.json',
]
if full:
    lines += ['', 'Latest full solution log: ' + full['log'],
              'Latest full solution succeeded: ' + str(full['succeeded']),
              'Non-link diagnostic errors in latest full solution: ' + str(full.get('non_link_error_diagnostics', 'unknown')),
              'Distinct diagnostic lines: ' + str(full['distinct_error_diagnostics'])]
for compile_log in status.get('targeted_source_compile_verification', []):
    lines += ['', 'Targeted compile-only check: ' + compile_log['configuration'],
              'Succeeded: ' + str(compile_log['succeeded']), 'Log: ' + compile_log['log']]
lines += ['', 'Verified native executable/DLL/OCX output architecture (runtime not verified):']
lines += ['  ' + str(Path(row['path']).relative_to(root.parent)) for row in binaries]
destination.write_text('\n'.join(lines) + '\n', encoding='utf-8')
print('Readable migration status written; prior report preserved.')
