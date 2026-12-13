"""Document core x64 and separately built temporary x86 tools honestly."""
from pathlib import Path
from datetime import datetime
import json
import hashlib
import struct
import shutil
import re
import xml.etree.ElementTree as ET

root=Path(__file__).resolve().parents[1]
core=json.loads((root/'Tools/core-x64-status.json').read_text(encoding='utf-8'))
profile=json.loads((root/'Tools/tools-x86-profile.json').read_text(encoding='utf-8'))
for filename,expected in profile['generated_hashes'].items():
    if hashlib.sha256(Path(filename).read_bytes()).hexdigest()!=expected:raise SystemExit('x86 metadata changed: '+filename)
tools=[]
projects={name:root/path for name,path in re.findall(r'^Project\("[^"\n]+"\) = "([^"]+)", "([^"]+\.vcxproj)"',
    (root/'Tools_2026_x86.sln').read_text(),re.M)}
ns={'m':'http://schemas.microsoft.com/developer/msbuild/2003'}
for name in profile['tools_x86']:
    targets=ET.parse(projects[name]).getroot().findall('.//m:TargetName',ns)
    target=targets[-1].text.replace('$(ProjectName)',name) if targets else name
    path=root/'_Bin/x86/Release'/(target+'.exe')
    matches=[]
    for log in sorted((root/'Tools').glob('build-tools-x86-*.log'),key=lambda p:p.stat().st_mtime):
        content=log.read_text(encoding='utf-8-sig',errors='replace')
        result=re.search(r'Done Building Project "[^"\n]*\\'+re.escape(name)+r'\\[^"\n]+\.vcxproj"[^\n]*',content)
        if result:matches=[] if '-- FAILED' in result[0] else [str(log)]
    machine=None;sha=None
    if path.exists():
        data=path.read_bytes();pos=struct.unpack_from('<I',data,0x3c)[0]
        if data[:2]!=b'MZ' or data[pos:pos+4]!=b'PE\0\0':raise SystemExit('Not PE: '+str(path))
        machine=hex(struct.unpack_from('<H',data,pos+4)[0])
        if machine!='0x14c':raise SystemExit('Tool output has unexpected architecture: '+str(path))
        sha=hashlib.sha256(data).hexdigest()
    tools.append({'project':name,'executable':path.name,'path':str(path),'machine':machine,'sha256':sha,
                  'build_success':bool(path.exists() and matches),'build_logs':matches})
status={'updated_at':datetime.now().isoformat(),'core_x64':core,'tools_x86':tools,
        'tools_runtime_verified':False,'tools_missing_runtime':['Matching LibXL 3.9.2 libxl.dll (x86)'],
        'original_main_solution_sha256':profile['main_solution_sha256'],'main_programs_allowed_x86':False}
lines=['สถานะโปรแกรมหลัก x64 และเครื่องมือ x86 — Visual Studio 2026','',
       'โปรแกรมหลักทั้ง 6 ตัวตั้งเป็น Release | x64 เท่านั้น:']
for row in core['required_executables']:
    lines.append('* '+row['executable']+': '+('บิลด์ผ่านและตรวจ PE x64 แล้ว' if row['build_success'] else 'ยัง link ไม่ผ่าน ต้องใช้ SDK x64'))
lines += ['', 'Game.exe คือโปรเจกต์ Basic; ใช้ GS_EP9_CORE_PROFILE ตามแนวทาง srcep9',
          'เว้นชั่วคราวในชุด x64: GameGuard client, Apex client และคำสั่ง CrowList ส่งออก Excel ฝั่งเกม',
          'เก็บซอร์สเดิมไว้ในเงื่อนไขคอมไพล์; ไม่มีฟังก์ชัน SDK ปลอมหรือผลยืนยันตัวตนปลอม',
          'ไม่ได้เปลี่ยนการตรวจยืนยันตัวตนบนเซิร์ฟเวอร์; ยังไม่ได้ยืนยันการเข้าเกมกับเซิร์ฟเวอร์จริง',
          'SDK x86 ไม่สามารถ link เข้าโปรแกรมหลัก x64 หรือโหลดเป็น DLL ใน process x64 ได้',
          'เครื่องมือ x86 เปิดเป็นโปรแกรมแยกได้ แต่ห้ามนำ DLL x86 ไปใส่โฟลเดอร์หลัก x64', '',
          'บิลด์โปรแกรมหลัก: Source\\Core_2026_x64.sln หรือ Source\\Build_Core_x64.cmd',
          'ผลลัพธ์หลัก: Source\\_Bin\\x64\\Release', '',
          'เครื่องมือ x86 ที่แยกชั่วคราว:']
for row in tools:lines.append('* '+row['project']+' ('+row['executable']+'): '+('บิลด์ผ่านและตรวจ PE x86 แล้ว' if row['build_success'] else 'ยังไม่ได้ยืนยัน build ผ่าน'))
lines += ['', 'บิลด์เครื่องมือ: Source\\Build_Tools_x86.cmd',
          'หลังเตรียม dependency แล้ว เปิด Source\\Tools_2026_x86.sln เลือก Release | Win32',
          'ผลลัพธ์เครื่องมือ: Source\\_Bin\\x86\\Release',
          'EXE เครื่องมือทั้งชุดยังต้องใช้ libxl.dll x86 รุ่น 3.9.2 ให้ตรงกับ header/import library ก่อนเปิดใช้งาน',
          'ไฟล์ libxl.dll รุ่น 3.3.1 ที่พบไม่ตรงรุ่น จึงยังไม่ยืนยันว่าเครื่องมือรันได้',
          'WorldEdit/EffectTool ใช้ GS_Apex90.dll; AutoPatchMan (launcher.exe) ใช้ GS_VTC90.dll',
          'สอง DLL นี้ส่งต่อฟังก์ชันจริงใน SDK เดิมและใช้ CRT/MFC VC90 แยกจากเครื่องมือ VS2026',
          'เก็บ DLL และ manifest ที่มากับโฟลเดอร์เครื่องมือไว้ด้วย; ห้ามวาง DLL x86 ในโฟลเดอร์หลัก x64',
          'ยังไม่ได้รันโปรแกรมหลักหรือเครื่องมือ ยืนยันเฉพาะผล build/PE', '',
          'โปรเจกต์ ซอร์ส และไลบรารีต้นฉบับเก็บไว้ครบ; solution x64 เดิมยังอยู่',
          'หลักฐาน: Source\\Tools\\core-x64-status.json และ Source\\Tools\\architecture-build-status.json']
for output,payload in [(root/'Tools/architecture-build-status.json',json.dumps(status,ensure_ascii=False,indent=2)),
                       (root.parent/'CORE_X64_TOOLS_X86.txt','\n'.join(lines)+'\n')]:
    if output.exists():
        backup=root/'Tools/BuildHistory'/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+output.name)
        backup.parent.mkdir(exist_ok=True);shutil.copy2(output,backup)
    output.write_text(payload,encoding='utf-8')
print('Core x64 passed:',sum(r['build_success'] for r in core['required_executables']),'/6; tools x86 passed:',sum(r['build_success'] for r in tools),'/11.')
