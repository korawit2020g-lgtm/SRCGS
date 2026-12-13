from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import struct
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
reference = Path(r'D:\srcuf-mobile\client ran mobile classic')
stamp = datetime.now().strftime('%Y%m%d-%H%M%S')
package = Path(r'D:\srcgs\CFGEP9\ServerConfigFix-20261005-141816') / ('MonsterOutfitFix-' + stamp)
build_log = root / 'Tools/build-VisualMaterialLib-Basic-Release-x64.log'
text = build_log.read_text(encoding='utf-8-sig', errors='replace')
if text.count('Build succeeded.') != 2 or len(re.findall(r'^\s+0 Error\(s\)', text, re.M)) != 2:
    raise SystemExit('Both VisualMaterial and Game builds must succeed')
game = root / '_Bin/x64/Release/Game.exe'
raw = game.read_bytes()
offset = struct.unpack_from('<I', raw, 0x3c)[0]
if raw[offset:offset+4] != b'PE\0\0' or struct.unpack_from('<H', raw, offset+4)[0] != 0x8664:
    raise SystemExit('Game.exe must be x64')
client = Path(r'D:\srcgs\Client_Player_x64')
editor = Path(r'D:\srcgs\Client EP9')
assets = []
for name in ['pr', 'wd']:
    mesh = Path('Data/Skin') / ('s_mob_' + name + '_01.x')
    skeleton = Path('Data/Skeleton') / ('b_mob_' + name + '_01.x')
    if (client / mesh).read_bytes() != (reference / mesh).read_bytes():
        raise SystemExit('Reference mesh differs: ' + str(mesh))
    used = set(re.findall(rb'Bip01(?:_[A-Za-z0-9_]+)?', (client / mesh).read_bytes()))
    available = set(re.findall(rb'Bip01(?:_[A-Za-z0-9_]+)?', (reference / skeleton).read_bytes()))
    if used - available:
        raise SystemExit('Replacement skeleton lacks referenced bone names')
    assets.append(skeleton)
deployments = [(game, client/'Game.exe'), (game, editor/'Native_x64/Game.exe')]
for asset in assets:
    for destination in [client, editor]:
        deployments.append((reference/asset, destination/asset))
for source, target in deployments:
    if not source.is_file() or not target.is_file():
        raise SystemExit('Missing input or target: ' + str(target))
package.mkdir()
(package/'Data/Skeleton').mkdir(parents=True)
shutil.copy2(game, package/'Game.exe')
shutil.copy2(build_log, package/'Build.log')
for asset in assets:
    shutil.copy2(reference/asset, package/asset)
readme = r'''แก้ client x64: มอนสเตอร์ Clown ไม่เห็นตัว และใส่ชุดแล้วลำตัวหาย

พบจาก log LOG_11960_261005_2130.csv
1. Clown (Crow ID 16/3 และ Bomber Clown 16/4) ใช้ mob_pr_01.chf
   โมเดล s_mob_pr_01.x อ้างถึง Bip01_Ponytail13 แต่ skeleton เดิมโหลด bone นี้ไม่ได้
   อีกโมเดล s_mob_wd_01.x อ้างถึง Bip01_Neck2 ซึ่ง skeleton เดิมไม่มี
   จึงเตรียม b_mob_pr_01.x และ b_mob_wd_01.x จากชุด SRCUF ที่มี skeleton ครบ
   เทียบ Skin model ของ GS กับ SRCUF: ตรงกันทุกไบต์ทั้งสองตัว
   skeleton ที่นำมาใช้มีชื่อ bone ที่โมเดลอ้างถึงครบทั้งหมด
2. m_cos_preppy_body/leg/foot.vm และ emissive.vm มีไฟล์อยู่จริง แต่ shader คอมไพล์ไม่ได้
   compiler ใหม่ให้ error X3025: global variables are implicitly constant
   shader ทั้งสี่ไฟล์คอมไพล์ผ่านเมื่อเปิด backward compatibility (/Gec)
   แก้ VisualMaterialFX และการสร้าง shader จาก command ให้ใช้โหมดนี้บน x64
   เพิ่ม compiler diagnostic ใน log หาก shader อื่นยังไม่ผ่าน

ไฟล์ในแพ็กนี้
Game.exe (Release x64)
DataSkeleton_mob_pr_01.x
DataSkeleton_mob_wd_01.x
Game.exe นี้รวมการแก้เสียง x64, ชื่อภาษาไทย, WorldBattle และเปิด Magician/Shaper ก่อนหน้า
ไม่จำเป็นต้องเปลี่ยน DLL หรือข้อมูล server เพื่อแก้สองอาการนี้

ติดตั้ง
1. ปิดเกม
2. สำรอง Game.exe และ skeleton สองไฟล์เดิม
3. คัดลอก Game.exe กับโฟลเดอร์ Data ในแพ็กนี้ลง root ของ client ผู้เล่น x64
4. เปิดเกมใหม่ เพื่อให้โหลด skeleton และ shader ที่แก้ไข
ไฟล์อื่นในแพ็กเป็นรายงาน ไม่ต้องคัดลอกเข้า client

ตำแหน่งในเครื่องนี้
D:srcgsClient_Player_x64Game.exe
D:srcgsClient_Player_x64DataSkeleton_mob_pr_01.x
D:srcgsClient_Player_x64DataSkeleton_mob_wd_01.x
D:srcgsClient EP9Native_x64Game.exe
D:srcgsClient EP9DataSkeleton_mob_pr_01.x
D:srcgsClient EP9DataSkeleton_mob_wd_01.x
สำรองของเดิมใต้ BackupsMonsterOutfitFix-<วันเวลา> ของแต่ละ client

วิธีตรวจหลังติดตั้ง
- ไปจุด Clown ในภาพ ต้องเห็นโมเดลพร้อมชื่อ
- ลองใส่/ถอดชุด Preppy ทั้งเสื้อ กางเกง และรองเท้า ลำตัวต้องแสดง
- หมุนกล้องและลองเดิน/โจมตี เพื่อตรวจการเคลื่อนไหวของโมเดล
- ถ้ายังมีตัวอื่นหาย ส่ง log รอบใหม่ พร้อมชื่อมอนสเตอร์หรือชื่อชุดที่ใส่
  log อยู่ที่ <root ของ client>logLOG_*.csv

ผลการตรวจ
- ยืนยัน Crow ID -> mob_pr_01.chf จาก crow.mnsf ภายใน glogic.rcc
- คอมไพล์ shader เดิมเทียบโหมด compatibility ทั้งสี่ไฟล์: เดิมไม่ผ่าน / โหมดใหม่ผ่าน
- VisualMaterialLib และ Game บิลด์สำเร็จ 0 Error
- ยังไม่ได้เปิดเกมตรวจภาพหลังแก้ จึงยังไม่ยืนยันจากการเล่นจริง
- ไม่ได้แก้ไฟล์ animation/texture ที่ขาดใน log ส่วนอื่น

ย้อนกลับ: ปิดเกม แล้วคัดลอกไฟล์ต้นฉบับจาก Backups กลับตำแหน่งเดิม
'''
(package/'README-TH.txt').write_text(readme, encoding='utf-8-sig')
diagnostics = root/'Tools/ShaderCompilerDiagnostic/MonsterOutfit'
for p in diagnostics.glob('*.log'):
    target = package/'ShaderDiagnostics'/p.name
    target.parent.mkdir(exist_ok=True)
    shutil.copy2(p,target)
manifest = {
    'created_at': datetime.now().isoformat(), 'build': 'Release x64',
    'build_errors': 0, 'runtime_game_test_performed': False,
    'shader_compile_diagnostics': 'Four assets: default compiler failed; compatibility compiler succeeded',
    'mesh_identity_checked': True,
    'deployments': [str(target) for _,target in deployments],
    'local_deployment': '--package-only' not in sys.argv,
    'files': {str(p.relative_to(package)):hashlib.sha256(p.read_bytes()).hexdigest() for p in package.rglob('*') if p.is_file()},
}
if '--package-only' not in sys.argv:
    for source, target in deployments:
        destination = client if target.is_relative_to(client) else editor
        saved = destination/'Backups'/('MonsterOutfitFix-'+stamp)/target.relative_to(destination)
        saved.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(target,saved)
    for source, target in deployments:
        shutil.copy2(source,target)
(package/'Build-info.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
archive = package.with_suffix('.zip')
with zipfile.ZipFile(archive,'x',zipfile.ZIP_DEFLATED) as z:
    for p in package.rglob('*'):
        if p.is_file():z.write(p,str(p.relative_to(package)))
print('Package:',archive)
print('README:',package/'README-TH.txt')
print('Local deployment:',manifest['local_deployment'])
