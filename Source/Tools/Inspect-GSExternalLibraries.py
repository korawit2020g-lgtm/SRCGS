"""Inspect prebuilt dependencies without changing, renaming, or replacing them."""
from pathlib import Path
import importlib.util
import json
import hashlib

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('audit', root / 'Tools/Inspect-GSConversion.py')
audit = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit)
paths = [*(root / '=nProtect').glob('*.lib'), *(root / '=Library').glob('*.lib'),
         *(root.parent / 'XtremeToolKit/Lib').glob('*.lib'),
         *(root.parent / 'RanThirdParty/DirectX/Lib/x64').glob('*.lib'),
         *(root.parent / 'RanThirdParty/GFx/Lib/x64/Msvc90').rglob('*.lib'),
         *(root.parent / 'RanThirdParty/OpenSSL').rglob('*.lib'),
         *(root.parent / 'RanThirdParty/OpenSSL').rglob('*.a'),
         *(root.parent / 'RanThirdParty/LibXl').rglob('*.lib'),
         *(root / '=vld/lib/Win64').glob('*.lib'),
         *(root.parent / 'RanThirdParty/WindowsSDK_v6.1/Lib').glob('strmbase*.lib'),
         *(root.parent / 'RanThirdParty/boost_1_56/stage-v145-x64/lib').glob('*.lib')]
results = []
for path in paths:
    machines = audit.machines(path)
    results.append({'path': str(path), 'machines': machines,
                    'native_x64': set(machines) == {'0x8664'},
                    'sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
                    'abi_status': ('MinGW 1.0.2j archives: reference MinGW/legacy CRT symbols; MSVC compatibility not verified.'
                                   if path.suffix == '.a' else
                                   'Architecture evidence only; compiler/runtime ABI not verified by this inspection.')})
(root / 'Tools/external-library-architecture.json').write_text(json.dumps(results, indent=2), encoding='utf-8')
print('Prebuilt libraries inspected:', len(results))
for entry in results:
    if not entry['native_x64']:
        print('Not native x64:', entry['path'], entry['machines'])
