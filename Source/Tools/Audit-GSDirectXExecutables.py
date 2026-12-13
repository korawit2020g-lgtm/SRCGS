"""Read normal/delay DLL imports for x86 and x64 outputs without launching apps."""
from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import hashlib,json,struct,shutil

root=Path(__file__).resolve().parents[1]

def pe_info(path):
    data=path.read_bytes()
    if data[:2]!=b'MZ':raise ValueError('Not PE: '+str(path))
    pos=struct.unpack_from('<I',data,60)[0]
    if data[pos:pos+4]!=b'PE\0\0':raise ValueError('Not PE: '+str(path))
    machine=struct.unpack_from('<H',data,pos+4)[0]
    opt=pos+24;magic=struct.unpack_from('<H',data,opt)[0]
    if magic not in (0x10b,0x20b):raise ValueError('Unsupported PE format')
    directory=opt+(112 if magic==0x20b else 96)
    image_base=struct.unpack_from('<Q' if magic==0x20b else '<I',data,opt+(24 if magic==0x20b else 28))[0]
    sections=[]
    section=opt+struct.unpack_from('<H',data,pos+20)[0]
    for index in range(struct.unpack_from('<H',data,pos+6)[0]):
        size,virtual,raw_size,raw=struct.unpack_from('<IIII',data,section+40*index+8)
        sections.append((virtual,max(size,raw_size),raw))
    def offset(rva):
        if rva<struct.unpack_from('<I',data,opt+60)[0]:return rva
        for virtual,size,raw in sections:
            if virtual<=rva<virtual+size:return raw+rva-virtual
        raise ValueError('Invalid RVA in '+str(path))
    imports=[];normal_imports=[];delay_imports=[]
    for index,width in ((1,20),(13,32)):
        rva=struct.unpack_from('<I',data,directory+index*8)[0]
        if not rva:continue
        cursor=offset(rva)
        while any(data[cursor:cursor+width]):
            name_rva=struct.unpack_from('<I',data,cursor+(12 if index==1 else 4))[0]
            if index==13 and not (struct.unpack_from('<I',data,cursor)[0]&1):name_rva-=image_base
            start=offset(name_rva)
            name=data[start:data.index(b'\0',start)].decode('ascii')
            imports.append(name)
            (normal_imports if index==1 else delay_imports).append(name)
            cursor+=width
    return {'machine':hex(machine),'sha256':hashlib.sha256(data).hexdigest(),'imports':sorted(set(imports),key=str.lower),
            'normal_imports':normal_imports,'delay_imports':delay_imports}

if __name__=='__main__':
    reports=[];failures=[]
    for directory in (root/'_Bin/x64/Release',root/'_Bin/x86/Release',Path(r'D:\srcgs\Client EP9'),native_client_directory()):
        rows=[]
        for path in sorted(directory.glob('*.exe')):
            row={'path':str(path),**pe_info(path)}
            row['legacy_directx_imports']=[name for name in row['imports'] if name.lower() in {'d3dxof.dll','d3dx9_26.dll'}]
            row['directx_runtime_resolution']=[]
            for name in row['imports']:
                if not name.lower().startswith(('d3dx','d3dcompiler_')):continue
                local=directory/name
                system=Path(r'C:\Windows')/('System32' if row['machine']=='0x8664' else 'SysWOW64')/name
                resolved=local if local.exists() else system
                if not resolved.exists() or pe_info(resolved)['machine']!=row['machine']:
                    failures.append(str(path)+' -> '+name+' (missing or wrong architecture)')
                row['directx_runtime_resolution'].append({'dll':name,'path':str(resolved) if resolved.exists() else None})
            rows.append(row)
        affected=[row for row in rows if row['legacy_directx_imports']]
        reports.append({'directory':str(directory),'executables':rows})
        print(str(directory)+': '+str(len(affected))+'/'+str(len(rows))+' EXEs import legacy DirectX')
        for row in affected:print(' ',Path(row['path']).name,row['machine'],','.join(row['legacy_directx_imports']))
    output=root/'Tools/directx-executable-audit.json'
    if output.exists():
        history=root/'Tools/BuildHistory';history.mkdir(exist_ok=True)
        shutil.copy2(output,history/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+output.name))
    output.write_text(json.dumps({'created_at':datetime.now().isoformat(),'reports':reports,'directx_runtime_failures':failures,
                                  'applications_executed':False},indent=2),encoding='utf-8')
    print('DirectX missing/wrong-architecture DLLs:',failures)
    raise SystemExit(bool(failures))
