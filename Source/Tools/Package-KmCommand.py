from pathlib import Path
from datetime import datetime
import hashlib,json,shutil,zipfile

root=Path(__file__).resolve().parents[1]
workspace=root.parents[1]
log=root/'Tools/build-RanLogicClient-Basic-Release-x64.log'
s=log.read_text(encoding='utf8',errors='replace')
if s.count('0 Error(s)')!=2 or 'Build FAILED' in s:raise RuntimeError('Required build not successful')
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
out=workspace/'CFGEP9/ServerConfigFix-20261005-141816'/('KmCommand-'+stamp)
(out/'Client').mkdir(parents=True)
shutil.copy2(root/'_Bin/x64/Release/Game.exe',out/'Client/Game.exe')
shutil.copy2(log,out/log.name)
rel='RanLogicClient/Command/dxincommand.cpp'
dest=out/'Source'/rel
dest.parent.mkdir(parents=True,exist_ok=True)
shutil.copy2(root/rel,dest)
sha=hashlib.sha256((out/'Client/Game.exe').read_bytes()).hexdigest()
(out/'build-info.json').write_text(json.dumps({'created_at':stamp,'sha256':sha,'item_command':'/km','removed_aliases':['/makeitem','/whysoserious'],'runtime_test_performed':False,'server_update_required':False,'includes_thai_input_r2':True,'includes_shaper_disable':True,'includes_previous_graphics_fixes':True},indent=2),encoding='utf8')
(out/'README-TH.txt').write_text(r'''เปลี่ยนคำสั่งเสกไอเทมเป็น /km

พิมพ์ในช่องแชต โดยคั่นด้วยช่องว่าง
เสกให้ตัวเอง: /km MainID SubID จำนวน
ตัวอย่างรหัส 1/2 จำนวน 10: /km 1 2 10
ไม่ระบุจำนวน: /km 1 2 (จำนวน 1)
เสกให้ตัวละครออนไลน์: /km ชื่อตัวละคร MainID SubID จำนวน

ต้องมีสิทธิ์ USER_MASTER (UserType >= 30) ตามระบบเดิม
ไม่มีพาสเวิร์ดเพิ่มสำหรับคำสั่งนี้
คำสั่งเดิม /makeitem และ /whysoserious ถูกถอดจาก client รุ่นนี้
client รุ่นเก่ายังมีคำสั่งเดิม เพราะ server รับข้อมูลคำขอเดิมและตรวจสิทธิ์ตามเดิม
ไม่ต้องอัปเดต EXE server สำหรับการเปลี่ยนชื่อคำสั่ง

Game.exe รวมการแก้ภาพ การปิด Shaper และแก้ภาษาไทยรอบ 2
บิลด์ผ่าน ยังไม่ได้เสกไอเทมทดสอบในเกม

ตำแหน่งติดตั้งเครื่องนี้
D:srcgsClient_Player_x64Game.exe
D:srcgsClient EP9Native_x64Game.exe
local-deployment.json บันทึกการติดตั้งและตำแหน่งสำรอง EXE

สำหรับเครื่องอื่น ปิดเกม สำรอง Game.exe เดิม แล้วนำ ClientGame.exe ไปแทน
''',encoding='utf-8-sig')
with zipfile.ZipFile(out.with_suffix('.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    for p in out.rglob('*'):
        if p.is_file():z.write(p,p.relative_to(out))
print('Package:',out.with_suffix('.zip'))
print('Directory:',out)
