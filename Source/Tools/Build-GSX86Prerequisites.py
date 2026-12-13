"""Build separate MSVC x86 Boost/OpenSSL archives from supplied verified source."""
from pathlib import Path
from datetime import datetime
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import zipfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(); parser.add_argument('target', choices=['Boost','OpenSSL'])
args = parser.parse_args()
environment = {k.upper():v for k,v in os.environ.items()}
vc = Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717')
sdk = Path(r'C:\Program Files (x86)\Windows Kits\10'); version='10.0.26100.0'
environment['INCLUDE']=';'.join(map(str,[vc/'include',sdk/'Include'/version/'ucrt',sdk/'Include'/version/'shared',sdk/'Include'/version/'um']))
environment['LIB']=';'.join(map(str,[vc/'lib/x86',sdk/'Lib'/version/'ucrt/x86',sdk/'Lib'/version/'um/x86']))
environment['PATH']=';'.join(map(str,[vc/'bin/Hostx64/x86',sdk/'bin'/version/'x64',Path(r'C:\Program Files\Git\usr\bin')]))+';'+environment['PATH']
log = root / 'Tools/BuildHistory' / (datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+args.target+'-x86.log')
log.parent.mkdir(exist_ok=True)
if args.target=='Boost':
    boost=root.parent/'RanThirdParty/boost_1_56'
    setup=root/'Tools/Setup-GS-v145-x86.cmd'
    setup.write_text('@echo off\ncall "C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\VC\\Auxiliary\\Build\\vcvarsall.bat" amd64_x86 10.0.26100.0 -vcvars_ver=14.50\nexit /b %errorlevel%\n')
    jam=root/'Tools/boost-v145-x86.jam'
    jam.write_text('using msvc : 14.5 : "'+str(vc/'bin/Hostx64/x86/cl.exe').replace('\\','/')+'"\n : <setup>"'+str(setup).replace('\\','/')+'" ;\n')
    command=[str(boost/'b2.exe'),'toolset=msvc-14.5','address-model=32','architecture=x86','variant=release',
             'link=static','runtime-link=shared','threading=multi','--user-config='+str(jam),
             '--build-dir='+str(boost/'build-v145-x86'),'--stagedir='+str(boost/'stage-v145-x86'),
             '--layout=versioned','-j2']
    command+=['--with-'+name for name in ['thread','system','date_time','chrono','regex','filesystem','atomic','random','serialization','signals']]+['stage']
    with log.open('w',encoding='utf-8') as output:
        result=subprocess.run(command,cwd=boost,env=environment,stdout=output,stderr=subprocess.STDOUT)
    print('Log:',log); raise SystemExit(result.returncode)

origin=root.parent/'RanThirdParty/NativeSources/openssl-1.0.2j/source-origin.json'
archive=root.parent/'RanThirdParty/NativeSources/openssl-OpenSSL_1_0_2j.zip'
source=root.parent/'RanThirdParty/NativeSources/openssl-1.0.2j-x86'
metadata=json.loads(origin.read_text())
if hashlib.sha256(archive.read_bytes()).hexdigest()!=metadata['archive_sha256']:
    raise SystemExit('OpenSSL source archive checksum mismatch')
if not source.exists():
    source.mkdir()
    with zipfile.ZipFile(archive) as package:
        for member in package.infolist():
            parts=Path(member.filename).parts[1:]
            if not parts or member.is_dir(): continue
            destination=(source/Path(*parts)).resolve()
            if not destination.is_relative_to(source.resolve()): raise SystemExit('Unexpected archive path')
            destination.parent.mkdir(parents=True,exist_ok=True)
            destination.write_bytes(package.read(member))
    (source/'source-origin.json').write_text(json.dumps(metadata,indent=2))
perl=r'C:\Program Files\Git\usr\bin\perl.exe'
commands=[([perl,'Configure','VC-WIN32','no-asm','no-shared','enable-ssl2'],None),
          ([perl,'util/mkfiles.pl'],source/'MINFO'),
          ([perl,'util/mk1mf.pl','no-asm','VC-WIN32'],source/'ms/nt.mak'),
          ([str(vc/'bin/Hostx64/x86/nmake.exe'),'/nologo','/f','ms\\nt.mak','init','out32\\libeay32.lib','out32\\ssleay32.lib'],None)]
with log.open('w',encoding='utf-8') as output:
    for command, generated in commands:
        output.write('Command: '+' '.join(command)+'\n'); output.flush()
        if generated:
            with generated.open('wb') as stream:
                result=subprocess.run(command,cwd=source,env=environment,stdout=stream,stderr=output)
        else:
            result=subprocess.run(command,cwd=source,env=environment,stdout=output,stderr=subprocess.STDOUT)
        if result.returncode:
            print('OpenSSL build failed; log:',log); raise SystemExit(result.returncode)
        if generated==source/'ms/nt.mak':
            contents=generated.read_text(); marker='CFLAG= /MT '
            if contents.count(marker)!=1: raise SystemExit('Unexpected OpenSSL CRT flags')
            generated.write_text(contents.replace(marker,'CFLAG= /MD /FS '))
    output.write('\nBuild succeeded.\n')
destination=root/'_Lib/x86/Release'; destination.mkdir(parents=True,exist_ok=True)
for old,new in [('libeay32.lib','libeay32_native.lib'),('ssleay32.lib','ssleay32_native.lib')]:
    path=destination/new
    if path.exists():
        history=root/'Tools/Backups/OpenSSL-x86-output'; history.mkdir(parents=True,exist_ok=True)
        shutil.copy2(path,history/(datetime.now().strftime('%H%M%S-%f-')+path.name))
    shutil.copy2(source/'out32'/old,path)
print('Native x86 OpenSSL archives built; log:',log)
