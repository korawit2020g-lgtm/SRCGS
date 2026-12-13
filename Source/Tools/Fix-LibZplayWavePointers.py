from pathlib import Path
from datetime import datetime
import shutil

root = Path(r'D:\srcgs\SourceGS64bit\Source')
backup = root / 'Tools' / 'Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-libzplay-wave-pointers')
backup.mkdir(parents=True)
changes = {
    'ThirdParty/LibZplay/src/wmp3x.cpp': [
        (b'(DWORD) _WaveOutProc, (DWORD) instance',
         b'reinterpret_cast<DWORD_PTR>(_WaveOutProc), reinterpret_cast<DWORD_PTR>(instance)', 1),
        (b'DWORD dwInstance,DWORD dwParam1, DWORD dwParam2',
         b'DWORD_PTR dwInstance,DWORD_PTR dwParam1, DWORD_PTR dwParam2', 1),
        (b'.dwUser = (unsigned long) data;', b'.dwUser = reinterpret_cast<DWORD_PTR>(data);', 1),
    ],
    'ThirdParty/LibZplay/src/wmp3x.h': [
        (b'DWORD dwInstance,DWORD dwParam1, DWORD dwParam2',
         b'DWORD_PTR dwInstance,DWORD_PTR dwParam1, DWORD_PTR dwParam2', 1),
    ],
    'ThirdParty/LibZplay/src/wwavein.cpp': [
        (b'(DWORD) _WaveInProc, (DWORD) this',
         b'reinterpret_cast<DWORD_PTR>(_WaveInProc), reinterpret_cast<DWORD_PTR>(this)', 1),
        (b'DWORD dwInstance,DWORD dwParam1, DWORD dwParam2',
         b'DWORD_PTR dwInstance,DWORD_PTR dwParam1, DWORD_PTR dwParam2', 1),
        (b'.dwUser = (DWORD) this;', b'.dwUser = reinterpret_cast<DWORD_PTR>(this);', 2),
    ],
    'ThirdParty/LibZplay/src/wwavein.h': [
        (b'DWORD dwInstance,DWORD dwParam1, DWORD dwParam2',
         b'DWORD_PTR dwInstance,DWORD_PTR dwParam1, DWORD_PTR dwParam2', 1),
    ],
}
prepared = {}
for relative, replacements in changes.items():
    file = root / relative
    data = file.read_bytes()
    for before, after, count in replacements:
        if data.count(before) != count:
            raise SystemExit(f'Unexpected replacement count: {relative}: {before!r}')
        data = data.replace(before, after)
    prepared[relative] = data

for relative in list(changes) + [
    '_Lib/x64/Release/libzplay_pf_static.lib',
    '_Lib/x64/Release/libzplay_pf_static.pdb',
    '_Bin/x64/Release/Game.exe',
    '_Bin/x64/Release/Game.pdb',
]:
    file = root / relative
    destination = backup / relative
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(file, destination)

for relative, data in prepared.items():
    (root / relative).write_bytes(data)
print('Source and previous binaries backed up:', backup)
print('Updated wave callback parameters, callback addresses, instance pointers and WAVEHDR.dwUser.')
