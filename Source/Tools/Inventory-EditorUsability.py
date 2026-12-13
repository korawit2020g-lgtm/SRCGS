"""Inventory editor resources and startup calls without touching source."""
from pathlib import Path
import json
import re

root = Path(__file__).resolve().parents[1]
native = Path(r'D:\srcgs\Client EP9\Native_x64')
excluded = {'AgentServer','AuthServer','CacheServer','FieldServer','LoginServer','SessionServer','Game','Emulator','PreDownloader','RanOnlineInstaller','ServerManager','SymbolServer','SymbolServerForLauncher','SymbolServerForTools','VerMan','VersionMaker','VersionManager'}
names = sorted(p.stem for p in native.glob('*.exe') if p.stem not in excluded)
rows = []
for name in names:
    folder = root / name
    fonts = []
    for path in folder.rglob('*.rc'):
        for line in path.read_bytes().splitlines():
            if line.startswith(b'FONT '): fonts.append(line.decode('ascii', errors='replace'))
    calls = []
    for path in folder.rglob('*.cpp'):
        for no, line in enumerate(path.read_bytes().splitlines(), 1):
            if any(x in line for x in (b'GMTOOL::Create', b'CSplashFactory', b'FW_BOLD', b'CreateFont(')) and not line.lstrip().startswith(b'//'):
                calls.append(dict(file=str(path.relative_to(root)),line=no,text=line.decode('ascii',errors='replace')))
    rows.append(dict(name=name,fonts=len(fonts),nonstandard=sum(x!='FONT 8, "Tahoma", 400, 0, 0x1' and x!='FONT 8, "Tahoma"' for x in fonts),calls=calls))
(root/'Tools/editor-usability-inventory.json').write_text(json.dumps(rows,indent=2))
for row in rows: print(row['name'], 'fonts:',row['fonts'],'nonstandard:',row['nonstandard'],'runtime calls:',len(row['calls']))
