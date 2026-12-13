"""Build matching OpenSSL 1.0.2j libraries with the installed native MSVC compiler."""
from pathlib import Path
from datetime import datetime
import os
import subprocess
import shutil
import sys

root = Path(__file__).resolve().parents[1]
source = root.parent / 'RanThirdParty/NativeSources/openssl-1.0.2j'
if root != Path(r'D:\srcgs\SourceGS64bit\Source') or not (source / 'source-origin.json').exists():
    raise SystemExit('Expected verified OpenSSL source destination')
log = root / 'Tools/build-OpenSSL-Release-x64.log'
if log.exists():
    history = root / 'Tools/BuildHistory'; history.mkdir(exist_ok=True)
    shutil.copy2(log, history / (datetime.now().strftime('%Y%m%d-%H%M%S-%f-') + log.name))
environment = {k.upper(): v for k, v in os.environ.items()}
vc = Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk = Path(r'C:\Program Files (x86)\Windows Kits\10')
version = '10.0.26100.0'
environment['INCLUDE'] = ';'.join(map(str, [vc / 'include', sdk / 'Include' / version / 'ucrt',
    sdk / 'Include' / version / 'shared', sdk / 'Include' / version / 'um', sdk / 'Include' / version / 'winrt']))
environment['LIB'] = ';'.join(map(str, [vc / 'lib/x64', sdk / 'Lib' / version / 'ucrt/x64', sdk / 'Lib' / version / 'um/x64']))
environment['PATH'] = ';'.join(map(str, [vc / 'bin/Hostx64/x64', sdk / 'bin' / version / 'x64',
    Path(r'C:\Program Files\Git\usr\bin')])) + ';' + environment['PATH']
perl = r'C:\Program Files\Git\usr\bin\perl.exe'
commands = [([perl, 'Configure', 'VC-WIN64A', 'no-asm', 'no-shared', 'enable-ssl2'], None),
            ([perl, 'util/mkfiles.pl'], source / 'MINFO'),
            ([perl, 'ms/uplink-x86_64.pl', 'masm'], source / 'ms/uptable.asm'),
            ([str(vc / 'bin/Hostx64/x64/ml64.exe'), '-c', '-Foms\\uptable.obj', 'ms\\uptable.asm'], None),
            ([perl, 'util/mk1mf.pl', 'no-asm', 'VC-WIN64A'], source / 'ms/nt.mak'),
            ([str(vc / 'bin/Hostx64/x64/nmake.exe'), '/nologo', '/f', 'ms\\nt.mak',
              'init', 'out32\\libeay32.lib', 'out32\\ssleay32.lib'], None)]
with log.open('w', encoding='utf-8') as output:
    for command, generated_file in commands:
        output.write('Command: ' + ' '.join(command) + '\n'); output.flush()
        if generated_file is not None:
            with generated_file.open('wb') as generated:
                result = subprocess.run(command, cwd=source, env=environment, stdout=generated, stderr=output)
        else:
            result = subprocess.run(command, cwd=source, env=environment, stdout=output, stderr=subprocess.STDOUT)
        if result.returncode:
            output.write('\nBuild FAILED.\n'); output.flush()
            print('OpenSSL build failed; log:', log)
            raise SystemExit(result.returncode)
        if generated_file == source / 'ms/nt.mak':
            makefile = generated_file.read_text(encoding='utf-8')
            if makefile.count('CFLAG= /MT ') != 1:
                raise SystemExit('Unexpected OpenSSL CRT selection in generated makefile')
            generated_file.write_text(makefile.replace('CFLAG= /MT ', 'CFLAG= /MD /FS '), encoding='utf-8')
    destination = root / '_Lib/x64/Release'; destination.mkdir(parents=True, exist_ok=True)
    for old_name, new_name in [('libeay32.lib', 'libeay32_native.lib'), ('ssleay32.lib', 'ssleay32_native.lib')]:
        dest = destination / new_name
        if dest.exists():
            history = root / 'Tools/Backups/OpenSSL-native-output'; history.mkdir(parents=True, exist_ok=True)
            shutil.copy2(dest, history / (datetime.now().strftime('%Y%m%d-%H%M%S-%f-') + dest.name))
        shutil.copy2(source / 'out32' / old_name, dest)
    output.write('\nBuild succeeded.\n')
print('Native OpenSSL libraries built. Log:', log)
