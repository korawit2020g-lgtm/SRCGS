from pathlib import Path
from datetime import datetime
import hashlib, json, re, shutil, sys, zipfile

root=Path(__file__).resolve().parents[1]
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
base=Path(r'D:\srcgs\CFGEP9\ServerConfigFix-20261005-141816')
package=base/('LobbyBackdropFix-'+stamp)
log=root/'Tools/build-VisualMaterialLib-Basic-Release-x64.log'
contents=log.read_text(encoding='utf-8-sig',errors='replace')
if contents.count('Build succeeded.')!=2 or len(re.findall(r'^\s+0 Error\(s\)',contents,re.M))!=2:
 raise SystemExit('Both builds must succeed')
diagnostics=root/'Tools/ShaderCompilerDiagnostic/Lobby'
fixed=(diagnostics/'lobby-mesh-fixed.log').read_text(encoding='utf-8-sig')
if 'draw=00000000' not in fixed or 'nonblack pixels=73307/73728' not in fixed:
 raise SystemExit('The isolated Direct3D rendering check must pass')
game=root/'_Bin/x64/Release/Game.exe'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
game_hash=sha(game)
package.mkdir()
shutil.copy2(game,package/'Game.exe')
shutil.copy2(log,package/'Build.log')
(package/'Diagnostics').mkdir()
for name in ('lobby-mesh-build.log','lobby-mesh-legacy.log','lobby-mesh-fixed.log','lobby-mesh-legacy.png','lobby-mesh-fixed.png'):
 shutil.copy2(diagnostics/name,package/'Diagnostics'/name)
readme='''แก้ภาพพื้นหลังหน้าเลือกตัวละครดำ - LobbyBackdropFix

พบสาเหตุจาก mesh ของ school_img_20120110.dds ใน cha_select.wld0
mesh เดิมมี 6 vertices / 4 faces แต่ไม่มี attribute table
โค้ดแปลง tangent mesh นำตารางว่างมา SetAttributeTable แล้ว renderer อ่านช่วงวาดที่ไม่มีอยู่
แก้ 5 เส้นทางแปลง tangent mesh ใน VisualMaterialLib/Define/DxVMDefine.cpp:
ถ้ามีตารางเดิมให้รักษาตารางเดิม ถ้าไม่มีให้ D3DX OptimizeInplace ATTRSORT สร้างช่วงวาดจาก face IDs

ทดสอบแยกด้วย Direct3D9 HAL และ D3DX9_43.dll รุ่นเดียวกับเกม
ใช้ geometry ของ cha_select.wld0, emissive.vm shader และ school_img_20120110.dds ของ client จริง
ก่อนแก้: attribute ranges 0, ภาพดำ 0/73728 pixels ที่มีสี
หลังแก้: attribute ranges 1 ครบ 6 vertices / 4 faces, DrawIndexedPrimitive สำเร็จ
หลังแก้: ภาพแสดงพื้นหลัง 73307/73728 pixels ที่มีสี ดู Diagnostics/lobby-mesh-fixed.png
ภาพทดสอบนี้เป็นตัวทดสอบแยก ยังไม่ใช่ภาพที่ยืนยันจากการเล่น Game.exe หลังติดตั้ง
บิลด์ VisualMaterialLib และ Game Release x64 สำเร็จ 0 Error

ติดตั้ง: ปิดเกมและสำรอง Game.exe เดิม นำ Game.exe ในแพ็กวางที่ root client ผู้เล่น
สำหรับเครื่องนี้: D:\\srcgs\\Client_Player_x64\\Game.exe
อีกสำเนาที่อัปเดต: D:\\srcgs\\Client EP9\\Native_x64\\Game.exe
เปิดทางลัดเข้าเกมเดิมแล้วตรวจหน้าเลือกตัวละคร รวมถึงชุดและมอนสเตอร์ที่ใช้ Visual Material
Build.log / Diagnostics / README เป็นรายงาน ไม่ต้องคัดลอกไปในเกม
แพ็กนี้รวมการแก้ก่อนหน้า ไม่มีการปรับ texture, แสง, config, archive หรือฐานข้อมูล
'''
(package/'README-TH.txt').write_text(readme,encoding='utf-8-sig')
targets=[(Path(r'D:\srcgs\Client_Player_x64'),Path('Game.exe')),
         (Path(r'D:\srcgs\Client EP9'),Path('Native_x64/Game.exe'))]
deployed=[]
if '--deploy' in sys.argv:
 for folder,relative in targets:
  with (folder/relative).open('r+b'):pass
 for folder,relative in targets:
  target=folder/relative
  backup=folder/'Backups'/('LobbyBackdropFix-'+stamp)/relative
  backup.parent.mkdir(parents=True,exist_ok=True)
  shutil.copy2(target,backup)
  if sha(target)!=sha(backup):raise SystemExit('Backup hash mismatch')
 for folder,relative in targets:
  target=folder/relative
  shutil.copy2(game,target)
  if sha(target)!=game_hash:raise SystemExit('Installed hash mismatch')
  deployed.append({'target':str(target),'sha256':sha(target),'backup':str(folder/'Backups'/('LobbyBackdropFix-'+stamp)/relative)})
manifest={'sha256':game_hash,'build':'Release x64','build_errors':0,
          'isolated_render_verified':True,'live_game_verified':False,'installed':deployed}
(package/'Build-info.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
archive=package.with_suffix('.zip')
with zipfile.ZipFile(archive,'x',zipfile.ZIP_DEFLATED) as z:
 for file in package.rglob('*'):
  if file.is_file():z.write(file,str(file.relative_to(package)))
print(json.dumps({'package':str(archive),**manifest},indent=2))
