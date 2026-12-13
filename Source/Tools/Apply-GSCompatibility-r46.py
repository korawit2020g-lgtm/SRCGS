"""Select the installed native Windows SDK DirectInput import library."""
from pathlib import Path
from datetime import datetime
import importlib.util
import hashlib
import json
import shutil

spec = importlib.util.spec_from_file_location('compat', Path(__file__).with_name('Apply-GSCompatibility.py'))
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = p.ROOT / 'Tools/Backups/20261004-compiler-compatibility-r46'
sdk = Path(r'C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\um\x64\dinput8.lib')
if not sdk.is_file():
    raise SystemExit('Required installed native DirectInput library is missing')

def converter(text):
    return p.replace(text,
        "    value = re.sub(r'(?i)(=vld[/\\\\]lib)[/\\\\]win32[/\\\\]', r'\\1\\\\Win64\\\\', value)",
        "    # Use the installed Windows SDK x64 DirectInput library. The old\n"
        "    # DirectX import stub mixes executable section attributes (LNK4078).\n"
        "    value = re.sub(r'(?i)\\$\\(SolutionDir\\)(?:\\.\\.[/\\\\]RanThirdParty[/\\\\]DirectX[/\\\\]Lib[/\\\\]x64|=DX_Lib[/\\\\]x64)[/\\\\]dinput8\\.lib',\n"
        "                   lambda _: r'$(WindowsSdkDir)Lib\\$(WindowsTargetPlatformVersion)\\um\\x64\\dinput8.lib', value)\n"
        "    value = re.sub(r'(?i)(=vld[/\\\\]lib)[/\\\\]win32[/\\\\]', r'\\1\\\\Win64\\\\', value)")

# Preserve all generated metadata before refreshing only converter-owned files.
generated = json.loads((p.ROOT / 'Tools/conversion-generated-hashes.json').read_text(encoding='utf-8'))
for relative, expected in generated.items():
    source = p.ROOT / relative
    if hashlib.sha256(source.read_bytes()).hexdigest() != expected:
        raise SystemExit('Generated metadata changed externally: ' + relative)
for relative in list(generated) + ['Tools/conversion-generated-hashes.json',
                                  'Tools/conversion-inventory.json', 'Tools/conversion-notes.txt']:
    destination = p.BACKUP / 'generated' / relative
    if destination.exists():
        raise SystemExit('Backup already exists: ' + str(destination))
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(p.ROOT / relative, destination)
p.patch('Tools/Convert-GSProjects.py', converter)
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('DirectInput conversion updated; previous source/metadata preserved:', p.BACKUP)
