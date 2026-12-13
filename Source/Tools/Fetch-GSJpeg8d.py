"""Fetch the exact upstream JPEG 8d source archive for existing GFx x86 ABI."""
from pathlib import Path
from datetime import datetime
import urllib.request
import zipfile
import hashlib
import json
import shutil

root=Path(__file__).resolve().parents[2]/'RanThirdParty/NativeSources'
root.mkdir(parents=True,exist_ok=True)
url='https://www.ijg.org/files/jpegsr8d.zip'
archive=root/'jpegsr8d.zip'
if not archive.exists():
    data=urllib.request.urlopen(url,timeout=60).read()
    if not data.startswith(b'PK'):raise SystemExit('Upstream response is not ZIP')
    archive.write_bytes(data)
with zipfile.ZipFile(archive) as package:
    for item in package.infolist():
        path=(root/item.filename.replace('\\','/')).resolve()
        if not path.is_relative_to(root.resolve()):raise SystemExit('Unsafe archive path')
        if item.is_dir():path.mkdir(parents=True,exist_ok=True)
        elif not path.exists():
            path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(package.read(item))
source=root/'jpeg-8d'
if not source.exists():raise SystemExit('Unexpected upstream source directory')
if not (source/'jconfig.h').exists():shutil.copy2(source/'jconfig.vc',source/'jconfig.h')
origin=source/'source-origin.json'
if not origin.exists():origin.write_text(json.dumps({'url':url,'archive_sha256':hashlib.sha256(archive.read_bytes()).hexdigest(),
    'fetched_at':datetime.now().isoformat(),'version':'IJG JPEG 8d','configuration_header':'jconfig.vc'},indent=2),encoding='utf-8')
print('JPEG 8d source:',source,'; SHA256:',hashlib.sha256(archive.read_bytes()).hexdigest())
