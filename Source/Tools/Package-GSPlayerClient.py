"""Copy an independent x64 player client. Never delete or overwrite originals.

Asset files are preserved because some game readers bypass RCC. Only known
backup/source-control artifacts are omitted; this is not an asset repacker.
The detailed manifest stays with the development source, outside the package.
"""
from pathlib import Path
from datetime import datetime
import argparse
import hashlib
import json
import os
import shutil
import struct
import time
import zipfile

from PEImportSymbols import imports, tables

CLIENT = Path(r'D:\srcgs\Client EP9')
NATIVE = CLIENT / 'Native_x64'
TOOLS = Path(__file__).resolve().parent
REDIST = Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.51.36231\x64')
SYSTEM = Path(os.environ['SystemRoot']) / 'System32'


def sha(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def machine(path):
    with path.open('rb') as f:
        if f.read(2) != b'MZ':
            raise ValueError('Not a PE file: ' + str(path))
        f.seek(60)
        pe = struct.unpack('<I', f.read(4))[0]
        f.seek(pe)
        if f.read(4) != b'PE\0\0':
            raise ValueError('Invalid PE signature: ' + str(path))
        return struct.unpack('<H', f.read(2))[0]


def delay_imports(path):
    data, directory, wide, offset, string = tables(path)
    rva = struct.unpack_from('<I', data, directory + 13 * 8)[0]
    names = []
    if rva:
        cursor = offset(rva)
        while any(data[cursor:cursor + 32]):
            attributes, name, *_ = struct.unpack_from('<8I', data, cursor)
            if not attributes & 1:
                raise ValueError('Unsupported VA delay descriptor: ' + str(path))
            names.append(string(name).lower())
            cursor += 32
    return names


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--destination', type=Path, default=Path(r'D:\srcgs\Client_Player_x64'))
    args = ap.parse_args()
    destination = args.destination.absolute()
    # A fresh sibling is deliberate: no merging with an existing client and
    # no following junctions back into the development assets.
    if destination.parent.resolve() != CLIENT.parent.resolve():
        raise SystemExit('Destination must be a fresh folder directly inside D:\\srcgs')
    if destination.exists() or destination.is_symlink():
        raise SystemExit('Destination already exists; choose a new folder. Nothing was overwritten.')
    if not REDIST.is_dir():
        raise SystemExit('Required installed Microsoft x64 redistribution files are missing')

    plan = [(NATIVE / 'Game.exe', Path('Game.exe'), 'game')]
    native_dlls = ['BugTrap-x64.dll', 'D3DCompiler_43.dll', 'd3dx9_43.dll',
                   'PhysX3_x64.dll', 'PhysX3Common_x64.dll', 'PhysX3Cooking_x64.dll',
                   'tbb.dll', 'tbbmalloc.dll', 'tbbmalloc_proxy.dll']
    plan += [(NATIVE / name, Path(name), 'runtime') for name in native_dlls]
    families = {
        'Microsoft.VC145.CRT': ['concrt140.dll', 'msvcp140.dll', 'msvcp140_1.dll',
            'msvcp140_2.dll', 'msvcp140_atomic_wait.dll', 'msvcp140_codecvt_ids.dll',
            'vcruntime140.dll', 'vcruntime140_1.dll'],
        'Microsoft.VC145.MFC': ['mfc140.dll'],
        'Microsoft.VC145.MFCLOC': ['mfc140enu.dll'],
        'Microsoft.VC145.OpenMP': ['vcomp140.dll'],
    }
    for family, names in families.items():
        plan += [(REDIST / family / n, Path(n), 'microsoft_runtime') for n in names]
    plan += [(NATIVE / n, Path(n), 'configuration')
             for n in ['country.luc', 'param.ini', 'option.ini', 'cVer.bin']]

    omitted = []
    for asset in ['Data', 'Textures', 'Sounds']:
        asset_root = CLIENT / asset
        if not asset_root.is_dir() or asset_root.resolve() != asset_root:
            raise SystemExit('Expected an original real asset directory: ' + str(asset_root))
        for folder, dirs, files in os.walk(asset_root, followlinks=False):
            current = Path(folder)
            for name in dirs:
                if (current / name).resolve() != current / name:
                    raise SystemExit('Asset junction/symlink needs explicit review: ' + str(current / name))
            for name in files:
                source = current / name
                if source.resolve() != source:
                    raise SystemExit('Asset symlink needs explicit review: ' + str(source))
                relative = source.relative_to(CLIENT)
                if source.suffix.lower() in {'.bak', '.scc', '.log'} or name.lower() in {'thumbs.db', 'desktop.ini'}:
                    omitted.append(str(relative))
                elif source.suffix.lower() in {'.exe', '.dll', '.pdb', '.sql', '.db3', '.cpp', '.h', '.sln', '.vcxproj'}:
                    raise SystemExit('Unexpected development file inside assets: ' + str(relative))
                else:
                    plan.append((source, relative, 'asset'))

    seen = set()
    for source, relative, category in plan:
        if not source.is_file():
            raise SystemExit('Missing required input: ' + str(source))
        if relative.as_posix().lower() in seen:
            raise SystemExit('Duplicate output path: ' + str(relative))
        seen.add(relative.as_posix().lower())
        if category in {'game', 'runtime', 'microsoft_runtime'} and machine(source) != 0x8664:
            raise SystemExit('Non-x64 program/runtime refused: ' + str(source))

    # Resolve normal and delay imports before copying. API set contracts and
    # Windows system libraries are supplied by Windows, never by editor DLLs.
    local = {relative.name.lower(): source for source, relative, category in plan
             if category in {'game', 'runtime', 'microsoft_runtime'}}
    dependencies = {}
    for name, path in local.items():
        deps = sorted(set(imports(path)) | set(delay_imports(path)))
        dependencies[name] = deps
        for dep in deps:
            if dep in local or dep.startswith(('api-ms-', 'ext-ms-')):
                continue
            system_dll = SYSTEM / dep
            if not system_dll.is_file() or machine(system_dll) != 0x8664:
                raise SystemExit('Unresolved x64 runtime dependency: ' + name + ' -> ' + dep)

    archives = [s for s, _, c in plan if c == 'asset' and s.suffix.lower() == '.rcc']
    for source in archives:
        with zipfile.ZipFile(source) as z:
            if z.comment != b'GS-RCC-AES256-GCM-V1':
                raise SystemExit('Expected current protected RCC: ' + str(source))

    size = sum(s.stat().st_size for s, _, _ in plan)
    if shutil.disk_usage(destination.parent).free < size + 1024 ** 3:
        raise SystemExit('Insufficient free disk space')
    report_dir = TOOLS / 'PlayerClientReports'
    report_dir.mkdir(exist_ok=True)
    report_path = report_dir / (datetime.now().strftime('%Y%m%d-%H%M%S') + '.json')
    report = {'created': datetime.now().isoformat(), 'destination': str(destination),
              'source': str(CLIENT), 'complete': False, 'originals_deleted': False,
              'independent_asset_copies': True, 'game_launched': False,
              'loose_runtime_assets_preserved': True, 'omitted_asset_artifacts': omitted,
              'excluded_root_content': ['server programs', 'editors', 'x86 DLLs',
                  'backups', 'logs', 'SQL exports', 'database backups', 'source', 'private RCC key'],
              'dependencies': dependencies, 'files': []}
    destination.mkdir()
    copied_bytes = 0
    last_progress = 0
    try:
        print('Copying', len(plan), 'files;', round(size / 1e9, 2), 'GB. Originals are retained.', flush=True)
        for index, (source, relative, category) in enumerate(plan, 1):
            target = destination / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            before = source.stat()
            source_hash = sha(source)
            shutil.copy2(source, target)
            if sha(target) != source_hash:
                raise RuntimeError('Copied content mismatch: ' + str(relative))
            after = source.stat()
            if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
                raise RuntimeError('Input changed during packaging: ' + str(source))
            report['files'].append({'path': str(relative), 'source': str(source),
                                    'bytes': before.st_size, 'sha256': source_hash, 'category': category})
            copied_bytes += before.st_size
            if time.monotonic() - last_progress > 15:
                print(f'{index}/{len(plan)} files, {copied_bytes / 1e9:.2f}/{size / 1e9:.2f} GB', flush=True)
                last_progress = time.monotonic()

        # /app_run is the game's existing command-line startup option.
        (destination / 'Play.cmd').write_text(
            '@echo off\r\npushd "%~dp0"\r\nstart "" "%~dp0Game.exe" /app_run\r\npopd\r\n',
            encoding='ascii', newline='')
        (destination / 'README.txt').write_text(
            'เปิดเกมด้วย Play.cmd\n\n'
            'เก็บ Game.exe, DLL และโฟลเดอร์ Data, Textures, Sounds ไว้ด้วยกัน\n'
            'สามารถคัดลอกโฟลเดอร์นี้ทั้งชุดไปยังเครื่องผู้เล่นได้\n'
            'การเข้าเกมต้องใช้เซิร์ฟเวอร์ที่เปิดให้บริการตามค่าของชุด Client นี้\n',
            encoding='utf-8-sig')
        report.update(complete=True, files_copied=len(plan), bytes_copied=size,
                      rcc_archives=len(archives), program_architecture='x64',
                      dlls=sum(r.suffix.lower() == '.dll' for _, r, _ in plan))
        print('Completed:', destination, flush=True)
    finally:
        report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
        print('Development manifest:', report_path, flush=True)


if __name__ == '__main__':
    main()
