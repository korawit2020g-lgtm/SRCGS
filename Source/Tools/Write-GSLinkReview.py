"""Write the current linker evidence; archive older reports before replacement."""
from pathlib import Path
from datetime import datetime
import re,json,shutil,collections
root=Path(__file__).resolve().parents[1]
log=root/'Tools/build-Build-Release-x64.log'
text=log.read_text(encoding='utf-8-sig',errors='replace')
rows=[];seen=set()
for line in text.splitlines():
    if not re.search(r'\b(?:fatal\s+)?error\s+(?:C|D|RC|MIDL|LNK|MSB)\d+',line):continue
    message=re.sub(r'^\s*\d+>','',line).strip()
    if message in seen:continue
    seen.add(message)
    project=re.search(r'\[([^\]]+\.vcxproj)\]',message)
    name=Path(project[1]).stem if project else 'unknown'
    group=('LibXL 3.9.0 x64' if 'xlCreate' in message else
           'Client protection SDK x64' if any(x in message for x in ['AHClient','CHCStart','CHCEnd','CHCClient','NPGame','GameGuard','NProtect','GameMon','PreInitialize','CheckNP','CloseNP','InitNP']) else
           'VTC launcher matching x64 API' if 'vt_' in message else
           'Link summary' if 'LNK1120' in message else 'Other')
    rows.append({'project':name,'group':group,'message':message})
result={'date':datetime.now().isoformat(),'full_solution_log':str(log),
        'full_solution_succeeded':'Build succeeded.' in text and 'Build FAILED.' not in text,
        'non_link_error_diagnostics':sum(not re.search(r'error\s+LNK\d+',row['message']) for row in rows),
        'fixed_this_round':['Json.lib/GUIBase Release from exact JSONcpp 0.5.0 source',
          'OpenSSL 1.0.2j native MSVC x64 /MD and matching generated headers',
          'Toolkit 15.0.2 native controls with matching RanOnlineEd headers',
          'AgentServer missing native GameGuard server link input',
          'Unity-build Excel coupling: functions retained as native separate archive members'],
        'targeted_success':['SNSTool','AgentServer','RanOnlineEd'],
        'runtime_verified':False,'diagnostics':rows,
        'original_files_preserved':True}
backup=root/'Tools/Backups/20261004-current-link-review'
backup.mkdir(parents=True,exist_ok=True)
for dest in [root/'Tools/link-dependency-review.json',root.parent/'LINK_DEPENDENCIES_x64.txt']:
    if dest.exists():shutil.copy2(dest,backup/(datetime.now().strftime('%H%M%S%f-')+dest.name))
(root/'Tools/link-dependency-review.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
counts=collections.Counter(row['group'] for row in rows)
lines=['ผลบิลด์ Visual Studio 2026 Release | x64', '='*42,
       'ไฟล์อ้างอิง: '+str(log),
       'บิลด์ solution ทั้งชุดผ่าน: '+str(result['full_solution_succeeded']),
       'error ที่ไม่ใช่ linker: '+str(result['non_link_error_diagnostics']), '',
       'แก้และยืนยันแล้ว:',
       '* Json.lib และ GUIBase Release x64 สร้างจาก JSONcpp 0.5.0 ที่ headers ตรงกัน',
       '* OpenSSL 1.0.2j สร้างด้วย MSVC v145 x64 /MD; Release ใช้ headers ชุดเดียวกัน',
       '* Xtreme Toolkit controls 15.0.2 สร้าง native x64 จาก implementation ที่มีอยู่',
       '* AgentServer เพิ่มการลิงก์ GameGuard server x64 ที่มีอยู่แล้ว',
       '* แยกนิยาม Excel จาก unity object โดยคงฟังก์ชันและ body เดิมครบ',
       '* SNSTool, AgentServer และ RanOnlineEd สร้าง .exe Release x64 ผ่านแล้ว', '',
       'ส่วนที่ยังต้องใช้ SDK:',
       '* LibXL: libxl.lib และ DLL x64 รุ่น 3.9.0 ที่ตรงกับ headers และ license เดิม',
       '  โปรแกรมที่เรียกอ่าน/เขียน Excel จริงยังต้องใช้ SDK นี้',
       '* Client protection: NPGameLib/AHClientInterface x64 พร้อม headers/ABI ที่ตรงกัน',
       '  ชุด client ที่พบเป็น x86; GameGuard server x64 แก้ link input แล้ว',
       '* VTC launcher: implementation x64 ที่ตรงกับ API vt_Autoupdate/ vt_run ปัจจุบัน',
       '  GuardUpdate.cpp เป็น API เก่า ไม่รองรับลายเซ็นปัจจุบัน',
       '* GFx Core/AS3/D3D9: implementation และ headers รุ่นเดียวกันสำหรับ source rebuild', '',
       'จำนวน diagnostic ที่ไม่ซ้ำในบิลด์ล่าสุด (รวม summary แยกต่างหาก):']
lines += ['* '+group+': '+str(count) for group,count in sorted(counts.items())]
lines += ['', 'โปรเจกต์ที่ยังมี error:']
lines += ['* '+name for name in sorted({row['project'] for row in rows})]
lines += ['', 'รายละเอียด: Source\\Tools\\link-dependency-review.json',
          'ผลบิลด์เป้าหมายที่ผ่าน: Source\\Tools\\build-AgentServer-RanOnlineEd-Release-x64.log',
          'ยังไม่ได้ยืนยันการรันจริง หรือบิลด์ Debug/ReleaseD ทั้งชุด',
          'ไฟล์ต้นฉบับและ SDK เดิมคงอยู่ทั้งหมด; ไม่มีคำสั่งลบ/Clean/Rebuild']
(root.parent/'LINK_DEPENDENCIES_x64.txt').write_text('\n'.join(lines)+'\n',encoding='utf-8')
print('Current linker report written:',len(rows),'distinct diagnostics;',dict(counts))
