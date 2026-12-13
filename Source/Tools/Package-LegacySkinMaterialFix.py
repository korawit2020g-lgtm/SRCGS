from pathlib import Path
from datetime import datetime
import hashlib,json,shutil,zipfile,subprocess

root=Path(__file__).resolve().parents[1]
workspace=root.parents[1]
log=root/'Tools/build-EngineLib-Basic-Release-x64.log'
text=log.read_text(encoding='utf-8',errors='replace')
if text.count('0 Error(s)')!=2 or 'Build FAILED' in text:
 raise RuntimeError('Both incremental build targets must succeed')
probe=root/'Tools/ShaderCompilerDiagnostic/MonsterOutfit'
fixed=(probe/'legacy-material-fixed.log').read_text()
if 'actualEnd=1175 nextType=1 nextVersion=104' not in fixed or 'end=1959 fileBytes=1959' not in fixed:
 raise RuntimeError('Fixed disk parser must pass')
exe=root/'_Bin/x64/Release/Game.exe'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
name='LegacySkinMaterialFix-'+stamp
out=workspace/'CFGEP9/ServerConfigFix-20261005-141816'/name
out.mkdir(parents=True)
shutil.copy2(exe,out/'Game.exe')
(out/'README-TH.txt').write_text('''แก้การอ่าน material เก่าใน CPS บน client x64

สาเหตุ: ช่องสำรองในไฟล์ x86 มี 4 ไบต์ แต่ตัวอ่าน x64 ใช้ pointer 8 ไบต์
ทำให้ชื่อ crow256.dds ถูกอ่านเป็น 256.dds และอ่านเลยไปยังชนิดเอฟเฟกต์ถัดไป
แก้ช่องสำรอง 3 โครงสร้างเก่าเป็น DWORD พร้อมตรวจขนาดและตำแหน่งด้วย static_assert

ผลทดสอบไฟล์ mob_cw_01.cps จริง:
- ตัวเดิม: อ่านเลย 4 ไบต์ ชนิดเอฟเฟกต์ถัดไปผิด ทดสอบจบด้วย error
- ตัวใหม่: ชื่อ texture ถูกต้อง อ่านครบ 3 เอฟเฟกต์ และจบที่ 1959 ไบต์พอดี
- โมเดลและโครงกระดูกวาดได้ในการทดสอบ Direct3D แยก
- ยังต้องยืนยันผลการแสดงมอนสเตอร์ภายในเกมจริง

วิธีตรวจ: เปิด Game.exe จาก Client_Player_x64 ด้วยทางลัดเดิม
เข้าตัวละคร ไปจุดที่พบ Shadow Crow และมอนสเตอร์ที่เคยมองไม่เห็น
หากยังพบปัญหา ปิดเกมแล้วแจ้งให้ตรวจ Client_Player_x64\\log ต่อ
ข้อความ [ShadowCrowRender] ยังอยู่เพื่อใช้ยืนยันขั้นตอนโหลดและวาด

EXE เดิมสำรองไว้ใน Backups/ชื่อเดียวกับชุดนี้ ภายในแต่ละ client
''',encoding='utf-8-sig')
rel='EngineLib/DxMeshs/SkinMesh/DxMaterial.h'
dest=out/'Source'/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dest)
for rel in ('legacy-material-legacy.log','legacy-material-fixed.log','monster-mesh.log','shadow-crow-cpu.png'):
 dest=out/'Diagnostic'/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(probe/rel,dest)
meta={'built_at':stamp,'sha256':sha(exe),'incremental_targets':['EngineLib','Basic'],
 'disk_parser_regression':'legacy fails; fixed reads all three effects and ends at exact EOF',
 'standalone_mesh_render':'passed','live_game_monster_visibility_verified':False}
(out/'build-info.json').write_text(json.dumps(meta,indent=2),encoding='utf-8')
shutil.copy2(log,out/'build.log')
archive=out.with_suffix('.zip')
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for p in out.rglob('*'):
  if p.is_file():z.write(p,p.relative_to(out))
check=subprocess.run(['powershell','-NoProfile','-Command',"if (Get-Process -Name Game -ErrorAction SilentlyContinue) { exit 1 }"],capture_output=True,text=True)
if check.returncode:
 print('Package prepared:',archive);raise SystemExit('Game is open; close it before deployment')
for dest in (workspace/'Client_Player_x64/Game.exe',workspace/'Client EP9/Native_x64/Game.exe'):
 base=dest.parent if dest.parent.name!='Native_x64' else dest.parent.parent
 backup=base/'Backups'/name/dest.relative_to(base);backup.parent.mkdir(parents=True,exist_ok=True)
 shutil.copy2(dest,backup);shutil.copy2(exe,dest)
 if sha(dest)!=meta['sha256']:raise RuntimeError('Deployment hash mismatch: '+str(dest))
 print('Installed:',dest)
print('SHA256:',meta['sha256'])
print('Package:',archive)
