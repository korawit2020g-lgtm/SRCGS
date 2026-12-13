"""Add an explicit available-only Release profile to the build helper."""
from pathlib import Path
import importlib.util
import json

spec = importlib.util.spec_from_file_location('compat', Path(__file__).with_name('Apply-GSCompatibility.py'))
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = p.ROOT / 'Tools/Backups/20261004-compiler-compatibility-r47'

def helper(text):
    text = p.replace(text, 'parser.add_argument("--target", default="Build")',
        'parser.add_argument("--target", default="Build")\n'
        'parser.add_argument("--available", action="store_true", help="Build only the available Release x64 profile; defer projects with missing native SDKs.")')
    text = p.replace(text, 'if args.sdk and args.dependencies:',
        'if sum((args.sdk, args.dependencies, args.available)) > 1:')
    text = p.replace(text, "    raise SystemExit('Select one dependency solution at a time.')",
        "    raise SystemExit('Select one solution profile at a time.')\n"
        "if args.available and (args.configuration != 'Release' or args.openssl):\n"
        "    raise SystemExit('The available profile supports Release x64 only.')")
    text = p.replace(text, '("dependencies-" if args.dependencies else "sdk-" if args.sdk else "")',
        '("available-" if args.available else "dependencies-" if args.dependencies else "sdk-" if args.sdk else "")')
    return p.replace(text,
        'solution = root / ("NativeDependencies_2026_x64.sln" if args.dependencies else "NativeSDKs_2026_x64.sln" if args.sdk else "Smtm_2026_x64.sln")',
        'solution = root / ("Smtm_2026_x64_Available.sln" if args.available else "NativeDependencies_2026_x64.sln" if args.dependencies else "NativeSDKs_2026_x64.sln" if args.sdk else "Smtm_2026_x64.sln")')

p.patch('Tools/Build-GS-x64.py', helper)
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Available build option added; previous helper backed up:', p.BACKUP)
