from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
stamp = datetime.now().strftime('%Y%m%d-%H%M%S')
base = Path(r'D:\srcgs\CFGEP9\ServerConfigFix-20261005-141816')
package = base/('ClientMaterialLoadFix-'+stamp)
log = root/'Tools/build-VisualMaterialLib-Basic-Release-x64.log'
content = log.read_text(encoding='utf-8-sig',errors='replace')
if content.count('Build succeeded.') != 2 or len(re.findall(r'^\s+0 Error\(s\)',content,re.M)) != 2:
    raise SystemExit('Both builds must succeed')
game = root/'_Bin/x64/Release/Game.exe'
package.mkdir()
shutil.copy2(game,package/'Game.exe')
shutil.copy2(log,package/'Build.log')
diagnostics = root/'Tools/ShaderCompilerDiagnostic/Lobby'
for source in diagnostics.glob('*.log'):
    dest = package/'ShaderDiagnostics'/source.name
    dest.parent.mkdir(exist_ok=True)
    shutil.copy2(source,dest)
readme = '''แก้การโหลด VisualMaterial ใน client x64

อ้างอิง LOG_24920_261005_2249.csv (22:49:46-22:50:41)
พบ X3018 invalid subscript vEyeVector 6 ครั้งจาก shader ตัวอย่างของ editor command
client สร้างตัวอย่างนี้ขณะโหลด Material ทั้งที่ใช้เพียง shader ของ material หลัก
แก้ให้การโหลดในเกมสร้างเฉพาะ shader หลัก ส่วน editor ยังสร้างตัวอย่างตามเดิม
ไม่เปลี่ยนสูตรแสงหรือเพิ่มความสว่างเพื่อกลบอาการ

Game.exe นี้รวม shader compatibility, เสียง x64, Magician/Shaper และการแก้ก่อนหน้า
shader ของ bz_building_colorup_001.vm ผ่านทั้ง 5 รูปแบบในโหมด compatibility
บิลด์ VisualMaterialLib และ Game สำเร็จ 0 Error
ยังไม่ได้ตรวจภาพจากการเล่นจริงหลังแก้
ยังมีไฟล์ texture/animation/randomOption ที่ขาดใน log และไม่ได้เติมไฟล์เหล่านั้นในแพ็กนี้
ยังไม่ได้แก้ crash CreateOverlay ตอนสลับขนาดหน้าต่างในรายงานโฟลเดอร์ 2
ไม่อ้างว่าการตัด editor preview ยืนยันว่าแก้ฉากดำได้แล้ว

ติดตั้ง: ปิดเกม สำรอง Game.exe เดิม แล้วนำ Game.exe ในแพ็กวางแทนที่ root client ผู้เล่น
สำหรับเครื่องนี้: D:\\srcgs\\Client_Player_x64\\Game.exe
ไฟล์ Build.log และ ShaderDiagnostics เป็นรายงาน ไม่ต้องวางในเกม
ลองหน้าเลือกตัวละครและฉากในเกม หากยังดำให้ส่งภาพหลังใช้ไฟล์นี้พร้อม log ใหม่
'''
(package/'README-TH.txt').write_text(readme,encoding='utf-8-sig')
targets = [Path(r'D:\srcgs\Client_Player_x64\Game.exe'),Path(r'D:\srcgs\Client EP9\Native_x64\Game.exe')]
deployed = []
if '--deploy' in sys.argv:
    # Check the player EXE before changing either installed copy.
    with targets[0].open('r+b'):
        pass
    for target in targets:
        saved = target.parent/'Backups'/('ClientMaterialLoadFix-'+stamp)/'Game.exe'
        saved.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(target,saved)
    for target in targets:
        shutil.copy2(game,target)
        deployed.append(str(target))
manifest = {'build':'Release x64','build_errors':0,'runtime_verified':False,
            'deployed':deployed,'sha256':hashlib.sha256(game.read_bytes()).hexdigest()}
(package/'Build-info.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
archive = package.with_suffix('.zip')
with zipfile.ZipFile(archive,'x',zipfile.ZIP_DEFLATED) as z:
    for file in package.rglob('*'):
        if file.is_file():
            z.write(file,str(file.relative_to(package)))
print('Package:',archive)
print('Deployed:',deployed)
