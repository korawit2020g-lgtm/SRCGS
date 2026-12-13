"""Record real native build outcomes for the six required executables."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import struct

root=Path(__file__).resolve().parents[1]
profile=json.loads((root/'Tools/core-x64-profile.json').read_text())
log=root/'Tools/build-AgentServer-FieldServer-LoginServer-SessionServer-Basic-Emulator-Release-x64.log'
text=log.read_text(encoding='utf-8-sig',errors='replace')
success_count=text.count('Build succeeded.')
failure_count=text.count('Build FAILED.')
if success_count+failure_count!=6:
    raise SystemExit('Unexpected six-target build results; review the current log')

def pe_imports(data, pe_offset):
    section_count=struct.unpack_from('<H',data,pe_offset+6)[0]
    optional_size=struct.unpack_from('<H',data,pe_offset+20)[0]
    optional=pe_offset+24
    if struct.unpack_from('<H',data,optional)[0]!=0x20b:
        raise SystemExit('Expected PE32+ executable')
    import_rva=struct.unpack_from('<I',data,optional+120)[0]
    sections=[]
    for index in range(section_count):
        start=optional+optional_size+index*40
        size,virtual,raw_size,raw=struct.unpack_from('<IIII',data,start+8)
        sections.append((virtual,max(size,raw_size),raw))
    def offset(rva):
        for virtual,size,raw in sections:
            if virtual<=rva<virtual+size:return raw+rva-virtual
        raise SystemExit('Invalid PE import RVA')
    names=[]
    if import_rva:
        cursor=offset(import_rva)
        while any(struct.unpack_from('<IIIII',data,cursor)):
            name_offset=offset(struct.unpack_from('<I',data,cursor+12)[0])
            names.append(data[name_offset:data.index(b'\0',name_offset)].decode('ascii'))
            cursor+=20
    return names

rows=[]
for project,filename in profile['required_executables'].items():
    errors=sorted(set(line.strip().split('>')[-1] for line in text.splitlines()
            if re.search(r': (?:fatal )?error [A-Z]+\d+',line) and f'\\{project}\\' in line))
    path=root/'_Bin/x64/Release'/filename
    machine=None;sha=None;imports=[]
    if path.exists():
        data=path.read_bytes()
        offset=struct.unpack_from('<I',data,0x3c)[0]
        if data[:2]!=b'MZ' or data[offset:offset+4]!=b'PE\0\0':raise SystemExit('Invalid PE: '+str(path))
        machine=hex(struct.unpack_from('<H',data,offset+4)[0]);sha=hashlib.sha256(data).hexdigest()
        if machine!='0x8664':raise SystemExit('Required main executable is not native x64: '+str(path))
        imports=pe_imports(data,offset)
        if any(name.lower() in {'d3dxof.dll','d3dx9_26.dll'} for name in imports):
            raise SystemExit('Legacy DirectX DLL still imported: '+str(path))
        if project in {'Basic','Emulator'} and any(name.lower() in {'libxl.dll','gs_apex90.dll','gs_vtc90.dll'} for name in imports):
            raise SystemExit('Omitted SDK or x86 wrapper still imported: '+str(path))
    completion=re.search(r'Done Building Project "[^"\n]*\\'+re.escape(project)+r'\\[^"\n]+\.vcxproj" \(Build target\(s\)\)'+r'[^\n]*',text)
    passed=bool(completion and '-- FAILED' not in completion[0] and not errors and path.exists())
    rows.append({'project':project,'executable':filename,'path':str(path),'build_success':passed,
                 'machine':machine,'sha256':sha,'imported_dlls':imports,'link_diagnostics':errors})
if sum(row['build_success'] for row in rows)!=success_count:raise SystemExit('Build/file verification disagrees')
if hashlib.sha256((root/'Smtm_2026_x64.sln').read_bytes()).hexdigest()!=profile['main_solution_sha256']:
    raise SystemExit('Original main solution changed')
status={'created_at':datetime.now().isoformat(),'configuration':'Release|x64','required_executables':rows,
        'all_six_build_success':all(row['build_success'] for row in rows),'runtime_verified':False,
        'build_log':str(log),'core_solution':profile['solution'],
        'missing_native_sdks':([] if success_count==6 else ['LibXL 3.9.0 x64','nProtect NPGameLib client x64','Apex AHClientInterface client x64']),
        'core_profile':'GS_EP9_CORE_PROFILE',
        'temporarily_omitted_features':['GameGuard client integration','Apex client integration','Client CrowList Excel export'],
        'sdks_required_to_restore_omitted_features':['LibXL 3.9.0 x64','nProtect NPGameLib client x64','Apex AHClientInterface client x64'],
        'server_authentication_changed':False,
        'tools_x86_solution':str(root/'Tools_2026_x86.sln'),'main_programs_allowed_x86':False}
output=root/'Tools/core-x64-status.json'
if output.exists():
    backup=root/'Tools/BuildHistory'/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+output.name)
    backup.parent.mkdir(exist_ok=True);shutil.copy2(output,backup)
output.write_text(json.dumps(status,ensure_ascii=False,indent=2),encoding='utf-8')
print('Verified native x64 core executables:',success_count,'/6; runtime not verified.')
