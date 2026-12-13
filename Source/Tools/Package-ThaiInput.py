from pathlib import Path
from datetime import datetime
import argparse, hashlib, json, shutil, subprocess, zipfile

root=Path(__file__).resolve().parents[1]
workspace=root.parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--deploy',type=Path)
args=parser.parse_args()
sha=lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
package_root=workspace/'CFGEP9/ServerConfigFix-20261005-141816'

if args.deploy:
    out=args.deploy.resolve()
    if out.parent!=package_root.resolve():raise RuntimeError('Unexpected package path')
    meta=json.loads((out/'build-info.json').read_text(encoding='utf8'))
    exe=out/'Client/Game.exe'
    if sha(exe)!=meta['sha256']:raise RuntimeError('Package hash mismatch')
    check=subprocess.run(['powershell','-NoProfile','-Command',"if (Get-Process -Name Game -ErrorAction SilentlyContinue) { exit 1 }"],capture_output=True)
    if check.returncode:raise SystemExit('Game is running; close it before deployment')
    records=[]
    for target in [workspace/'Client_Player_x64/Game.exe',workspace/'Client EP9/Native_x64/Game.exe']:
        base=target.parent if target.parent.name!='Native_x64' else target.parent.parent
        saved=base/'Backups'/out.name/target.relative_to(base)
        saved.parent.mkdir(parents=True,exist_ok=True)
        if saved.exists():raise RuntimeError('Existing backup must not be overwritten')
        previous=sha(target)
        shutil.copy2(target,saved)
        shutil.copy2(exe,target)
        if sha(target)!=meta['sha256']:raise RuntimeError('Installed hash mismatch')
        records.append({'path':str(target),'backup':str(saved),'old_sha256':previous})
        print('Installed:',target)
    (out/'local-deployment.json').write_text(json.dumps({'at':datetime.now().isoformat(),'sha256':meta['sha256'],'files':records},indent=2),encoding='utf8')
    raise SystemExit(0)

logs=[root/'Tools/build-EngineLib-Basic-Release-x64.log',root/'Tools/build-Basic-Release-x64.log']
for log,expected in zip(logs,[2,1]):
    text=log.read_text(encoding='utf8',errors='replace')
    if text.count('0 Error(s)')!=expected or 'Build FAILED' in text:raise RuntimeError('Required build failed: '+str(log))
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
out=package_root/('ThaiInputFix-r2-'+stamp)
(out/'Client').mkdir(parents=True)
shutil.copy2(root/'_Bin/x64/Release/Game.exe',out/'Client/Game.exe')
for log in logs:shutil.copy2(log,out/log.name)
files=['Basic/Basic.cpp','enginelib/Common/IMEEdit.h','enginelib/Common/IMEEdit.cpp','enginelib/Common/DXInputString.cpp','enginelib/GUInterface/UIEditBox.cpp']
for rel in files:
    dest=out/'Source'/rel
    dest.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(root/rel,dest)
readme=r'''แก้การพิมพ์ภาษาไทยใน client x64 รอบ 2

ใช้ชุดนี้แทน ThaiInputFix-20261006-020635
รอบก่อนปรับตัวรับ Unicode แต่ลูปหลักยังอ่าน PeekMessageW แล้วส่งด้วย DispatchMessageA
รอบนี้แก้การส่งเป็น DispatchMessageW ให้ตรงกับการรับ และเริ่มต้น MSG เป็นศูนย์

สิ่งที่เปลี่ยน
- ลูปหลักอ่านและส่งข้อความด้วย PeekMessageW/DispatchMessageW ให้ตรงกัน
- client ภาษาไทยรับ WM_CHAR เป็น Unicode ก่อนเข้าส่วนแปลง ANSI ของ MFC
- ช่องพิมพ์ใช้ Windows-874 คงที่ แม้สลับคีย์บอร์ดไทย/อังกฤษ
- Ctrl+V อ่าน CF_UNICODETEXT แล้วแปลงเป็น Windows-874
- ปฏิเสธการแปลงข้อความที่ล้มเหลวหรือเกินบัฟเฟอร์ แทนการใช้บัฟเฟอร์ที่ยังไม่มีข้อมูล
- ใช้ร่วมกันในช่องแชต ชื่อตัวละคร และช่องข้อความที่ใช้ CUIEditBox/DXInputString
- รูปแบบข้อมูลเครือข่ายเดิมยังเป็น Windows-874 และไม่เปลี่ยนขนาดคลาส CIMEEdit/DXInputString
- Game.exe รวมการแก้ภาพและการปิด Shaper จากรุ่นก่อน

ตำแหน่งติดตั้งเครื่องนี้
D:srcgsClient_Player_x64Game.exe
D:srcgsClient EP9Native_x64Game.exe
สำรอง EXE เดิมใน BackupsThaiInputFix-<วันเวลา> ของแต่ละ client
ไฟล์ local-deployment.json ระบุว่าได้ติดตั้งแล้วหรือยัง

client เครื่องอื่น
ปิดเกม สำรอง Game.exe เดิม แล้วนำ ClientGame.exe ไปแทนในโฟลเดอร์เกม
ชุดนี้ไม่ต้องเปลี่ยน EXE server หรือ SQL; ชุด DisableShaper ฝั่ง server ยังต้องติดตั้งตามคู่มือของชุดนั้น

วิธีลองใช้งาน
1. เปิดเกมด้วยทางลัดเดิม แล้วเลือกคีย์บอร์ดไทย
2. ในช่องแชตพิมพ์: ทดสอบภาษาไทย สวัสดี 123
3. สลับอังกฤษ พิมพ์ ABC แล้วสลับไทยพิมพ์ต่อ ตรวจว่าข้อความเดิมยังอ่านได้
4. ส่งแชต ตรวจว่าข้อความหลังส่งตรงกับในช่องพิมพ์
5. คัดลอกข้อความไทยจาก Notepad แล้ววางด้วย Ctrl+V
6. ลองกรอกชื่อไทยในหน้าสร้างตัวละครก่อนกดสร้าง
หากยังเพี้ยน ส่งภาพทั้งข้อความในช่องและหลังส่ง พร้อม log รอบใหม่
log ควรมี Thai input: Unicode keyboard receiver enabled; text code page 874
ไม่บันทึกข้อความหรือรหัสผ่านที่พิมพ์ลง log

สถานะ
บิลด์ EngineLib และ Game Release x64 สำเร็จ
ยังไม่ได้ทดสอบการพิมพ์ในเกมจริง; ต้องยืนยันผลจาก client และการส่งแชต

อ้างอิงกลไก Windows
https://learn.microsoft.com/en-us/windows/win32/intl/subclassing-and-automatic-message-translation

ย้อนกลับ
ปิดเกม แล้วคัดลอก Game.exe จาก Backups ของชุดนี้กลับตำแหน่งเดิม
'''
(out/'README-TH.txt').write_text(readme,encoding='utf-8-sig')
(out/'build-info.json').write_text(json.dumps({'created_at':stamp,'revision':2,'replaces':'ThaiInputFix-20261006-020635','sha256':sha(out/'Client/Game.exe'),'text_encoding':'Windows-874','keyboard_input':'Unicode for Thai client','message_pump':'PeekMessageW + DispatchMessageW','runtime_test_performed':False,'includes_shaper_disable':True,'includes_previous_graphics_fixes':True},indent=2),encoding='utf8')
with zipfile.ZipFile(out.with_suffix('.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    for p in out.rglob('*'):
        if p.is_file():z.write(p,p.relative_to(out))
print('Package:',out.with_suffix('.zip'))
print('Directory:',out)
