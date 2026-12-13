"""Record actual native archive/text/UTF-8/XML results and unchanged client input hashes."""
from pathlib import Path
from datetime import datetime
import hashlib,json,subprocess,zipfile,xml.etree.ElementTree as ET

root=Path(__file__).resolve().parents[1]
origin=json.loads((root/'Tools/text-buffer-termination-origin.json').read_text())
probe=root/'Tools/FilterXmlDiagnostic/probe.exe'
archive=Path(r'D:\srcgs\Client EP9\Data\Glogic\glogic.rcc')
result=subprocess.run([str(probe),str(archive)],cwd=probe.parent,capture_output=True,text=True)
if result.returncode:raise SystemExit('Native XML probe failed: '+result.stdout+result.stderr)
required=['Filter_Chat.xml','Filter_Name.xml']
if not all(any(line.startswith(name+': ') and 'terminated=1 xml=1 utf8_pipeline=1' in line
               for line in result.stdout.splitlines()) for name in required):
    raise SystemExit('Native diagnostic evidence incomplete')
for row in origin['data_files']:
    if hashlib.sha256(Path(row['path']).read_bytes()).hexdigest()!=row['sha256']:
        raise SystemExit('Client input file changed: '+row['path'])
with zipfile.ZipFile(archive) as z:
    rows=[]
    for name in required:
        data=z.read(name)
        if data!=(archive.parent/name).read_bytes():raise SystemExit('Archive and loose filter differ')
        xml=ET.fromstring(data)
        rows.append({'file':name,'size':len(data),'sha256':hashlib.sha256(data).hexdigest(),
                     'word_sections':[word.attrib['Id'] for word in xml.findall('WORD')],
                     'languages':sorted({value.attrib['Lang'] for word in xml.findall('WORD') for value in word.findall('VALUE')})})
report={'created_at':datetime.now().isoformat(),'native_zip_string_xml_pipeline_passed':True,
        'output':result.stdout.splitlines(),'files':rows,'original_data_unchanged':True,
        'game_or_server_executed':False,'d3d_device_or_full_field_initialization_verified':False}
(root/'Tools/filter-xml-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(result.stdout.strip());print('Client XML/archive/country inputs unchanged.')
