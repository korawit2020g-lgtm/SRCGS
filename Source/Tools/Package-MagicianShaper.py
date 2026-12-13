from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import struct
import zipfile
import sys

root = Path(__file__).resolve().parents[1]
stamp = datetime.now().strftime('%Y%m%d-%H%M%S')
package = Path(r'D:\srcgs\CFGEP9\ServerConfigFix-20261005-141816') / ('MagicianShaperFix-' + stamp)
game = root / '_Bin/x64/Release/Game.exe'
log = root / 'Tools/build-RanUI-Basic-Release-x64.log'
text = log.read_text(encoding='utf-8-sig', errors='replace')
if text.count('Build succeeded.') != 2 or len(re.findall(r'^\s+0 Error\(s\)', text, re.M)) != 2:
    raise SystemExit('Both UI and Game builds must succeed')
raw = game.read_bytes()
pe = struct.unpack_from('<I', raw, 0x3c)[0]
if raw[pe:pe+4] != b'PE\0\0' or struct.unpack_from('<H', raw, pe+4)[0] != 0x8664:
    raise SystemExit('Expected x64 Game.exe')
deployments = [
    (game, Path(r'D:\srcgs\Client_Player_x64\Game.exe')),
    (game, Path(r'D:\srcgs\Client EP9\Native_x64\Game.exe')),
    (root / 'Tools/NewClassBuild/player-glogic.rcc', Path(r'D:\srcgs\Client_Player_x64\Data\GLogic\glogic.rcc')),
    (root / 'Tools/NewClassBuild/editor-glogic.rcc', Path(r'D:\srcgs\Client EP9\Data\GLogic\glogic.rcc')),
]
for source, target in deployments:
    if not source.is_file() or not target.is_file():
        raise SystemExit('Missing source or target: ' + str(target))
package.mkdir()
(package / 'Client/Data/GLogic').mkdir(parents=True)
(package / 'Server').mkdir()
shutil.copy2(game, package / 'Client/Game.exe')
shutil.copy2(root / 'Tools/NewClassBuild/player-glogic.rcc', package / 'Client/Data/GLogic/glogic.rcc')
for name in ['EnableNewClasses.exe', 'Enable-MagicianShaper.ps1']:
    shutil.copy2(root / 'Tools' / name, package / 'Server' / name)
shutil.copy2(log, package / 'Build.log')
readme = r'''เปิด Magician และ Shaper ใน GS x64

Magician = TRICKER, รหัสชาย/หญิง 14/15
Shaper = ACTOR, รหัสชาย/หญิง 18/19
แก้ปุ่ม Shaper ที่เคยส่งรหัส ETC 16/17 และเพิ่มการรับสถานะปลดล็อกจาก server
แก้รายละเอียดอาชีพและไม่เก็บการเลือกอาชีพที่ยังล็อกไว้
Shaper ใช้ปุ่มข้อความ เนื่องจากชุด client นี้ไม่มี outgui_character_shaper.dds
แพ็ก glogic.rcc เดิมเปิดถึง Assassin (wENABLE_NEW_CLASS=2)
ปรับเป็น 3 ซึ่ง source นี้อนุญาต Magician และ Shaper พร้อมกัน
ค่าเลเวลปลดล็อกและข้อมูลตัวละคร/สกิลอื่นคงตามไฟล์เดิม
แพ็ก client ใช้ wLEVEL_FOR_ACTOR=280; ไฟล์ loose เดิมมีค่า 260
หากใช้แพ็ก ข้อมูลในแพ็กจะถูกอ่านก่อน ค่า server เป็นผู้ตัดสินสิทธิ์สร้าง Shaper
ต้องมีตัวละครในบัญชีถึงเลเวลปลดล็อก แล้วล็อกอินใหม่เพื่อรับสถานะ

ตำแหน่งไฟล์ที่ใช้ในเครื่องนี้
D:srcgsClient_Player_x64Game.exe
D:srcgsClient_Player_x64DataGLogicglogic.rcc
D:srcgsClient EP9Native_x64Game.exe
D:srcgsClient EP9DataGLogicglogic.rcc
สำรองของเดิมใต้ BackupsMagicianShaperFix-<วันเวลา> ภายในแต่ละ root

ติดตั้งใน client ผู้เล่นชุดเดียวกันเครื่องอื่น
1. ปิดเกมและสำรอง Game.exe กับ DataGLogicglogic.rcc
2. คัดลอกไฟล์จากโฟลเดอร์ Client ในแพ็กลง root ของ client x64
Game.exe นี้รวมการแก้เสียง x64, ชื่อภาษาไทย และ WorldBattle ก่อนหน้า
ถ้า client มีข้อมูล glogic.rcc ที่แก้เอง ให้ใช้เครื่องมือฝั่ง Server กับ root ของ
client นั้นแทนการทับด้วยแพ็กนี้ เครื่องมือจะแก้เฉพาะ wENABLE_NEW_CLASS

ฝั่ง server C:Ranrebirth-reborn
1. ปิดตัวรันเซิร์ฟเวอร์ก่อนเปลี่ยน Data
2. แตกแพ็กนี้ เช่น C:GSFixMagicianShaperFix
3. เปิด PowerShell และรัน:
& 'C:GSFixMagicianShaperFixServerEnable-MagicianShaper.ps1' -ServerRoot 'C:Ranrebirth-reborn'
ถ้า Windows บล็อก script ที่ดาวน์โหลด ให้ใช้:
powershell.exe -NoProfile -ExecutionPolicy Bypass -File 'C:GSFixMagicianShaperFixServerEnable-MagicianShaper.ps1' -ServerRoot 'C:Ranrebirth-reborn'
4. ต้องเห็น Updated สำหรับไฟล์ DataGLogic ที่มีอยู่ และตำแหน่ง Backups
5. เปิด Session -> Cache7105/7106 รอ Server Start OK -> Field/Agent/Login
6. client ต้องใช้ Game.exe ใหม่และข้อมูลเปิดอาชีพตรงกัน

เครื่องมือสำรองไฟล์ก่อนเปลี่ยน แก้ทั้ง loose และไฟล์ใน RCC ที่มีอยู่
ไม่เปลี่ยนเลเวลปลดล็อก, DB, XML, EXE หรือ DLL ของ server
ไม่ลบไฟล์ ถ้าเกิด error ระหว่างเตรียมไฟล์ จะยังไม่แทนที่ไฟล์ต้นฉบับ
ใช้กับข้อมูล GS รุ่นนี้เท่านั้น ไม่ใช้กับ archive จาก source ที่ใช้ key อื่น
ถ้าตัวรันใช้ Data คนละ root ต้องรัน script โดยระบุ root นั้นด้วย

วิธีลองหลังติดตั้ง
- ล็อกอินใหม่ เปิดหน้าสร้างตัวละคร ต้องเห็น Magician และปุ่ม Shaper
- เลือกชาย/หญิงของ Magician สร้างชื่อใหม่ แล้วเข้าเกม
- Shaper ยังมีเงื่อนไขเลเวลตาม server ถ้ายังไม่ถึงจะเลือกไม่ได้
- บัญชีที่ถึงเงื่อนไขให้ล็อกอินใหม่ แล้วลองสร้าง Shaper ชาย/หญิง
- หาก server ปฏิเสธ ให้ส่ง log Agent/Field รอบเดียวกับเวลาที่กดสร้าง
บิลด์ RanUI และ Game สำเร็จ 0 Error; ยังไม่ได้เปิดเกมทดสอบจริงหลังแก้
การเปิดอาชีพไม่ได้ยืนยันว่า asset/animation/skill ทั้งหมดในชุดแจกครบสมบูรณ์

ย้อนกลับ
ปิดเกม/ตัวรัน แล้วคัดลอกไฟล์ต้นฉบับจาก Backups กลับไปที่ตำแหน่งเดิม
'''
(package / 'README-TH.txt').write_text(readme, encoding='utf-8-sig')
if '--package-only' not in sys.argv:
    for source, target in deployments:
        client = Path(r'D:\srcgs\Client_Player_x64') if 'Client_Player_x64' in str(target) else Path(r'D:\srcgs\Client EP9')
        saved = client / 'Backups' / ('MagicianShaperFix-' + stamp) / target.relative_to(client)
        saved.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(target, saved)
        shutil.copy2(source, target)
manifest = {
    'build': 'Release x64', 'runtime_test_performed': False, 'local_deployment': '--package-only' not in sys.argv,
    'enabled': {'Magician': [14, 15], 'Shaper': [18, 19]},
    'unlock_rules_preserved': True, 'client_packed_shaper_level': 280,
    'shaper_portrait_available': False,
    'deployments': [str(t) for _, t in deployments],
    'files': {str(p.relative_to(package)): hashlib.sha256(p.read_bytes()).hexdigest() for p in package.rglob('*') if p.is_file()}
}
(package / 'Build-info.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')
archive = package.with_suffix('.zip')
with zipfile.ZipFile(archive, 'x', zipfile.ZIP_DEFLATED) as z:
    for p in package.rglob('*'):
        if p.is_file(): z.write(p, str(p.relative_to(package)))
print('Package:', archive)
print('README:', package / 'README-TH.txt')
print('Targets:', *(str(t) for _, t in deployments), sep='\n')
