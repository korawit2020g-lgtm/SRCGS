from pathlib import Path
from datetime import datetime
import hashlib,json,shutil,zipfile,subprocess

root=Path(__file__).resolve().parents[1]
workspace=root.parents[1]
log=root/'Tools/build-EngineLib-RanLogicClient-Basic-Release-x64.log'
text=log.read_text(encoding='utf-8',errors='replace')
if text.count('0 Error(s)') != 3 or 'Build FAILED' in text:
 raise RuntimeError('All three incremental targets must succeed')
exe=root/'_Bin/x64/Release/Game.exe'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
name='ShadowCrowDiagnostic-'+stamp
out=workspace/'CFGEP9/ServerConfigFix-20261005-141816'/name
out.mkdir(parents=True)
shutil.copy2(exe,out/'Game.exe')
readme='''ชุดตรวจมอนสเตอร์ Shadow Crow

Game.exe รุ่นนี้เพิ่มข้อความ [ShadowCrowRender] ใน log ของ client
ยังไม่ได้ยืนยันสาเหตุหรือแก้การแสดงผลของมอนสเตอร์
ผลทดสอบแยก: โหลดโมเดลและ texture สำเร็จ กระดูกครบ 42 จุด และวาดภาพได้

วิธีเก็บผล:
1. เปิด Game.exe จาก Client_Player_x64 ตามทางลัดเดิม
2. เข้าตัวละคร ไปบริเวณที่พบ Shadow Crow และให้ชื่ออยู่ในภาพประมาณ 10 วินาที
3. ปิดเกม แล้วส่งโฟลเดอร์ D:\\srcgs\\Client_Player_x64\\log ให้ตรวจต่อ

ข้อมูลแต่ละขั้นตอนบันทึกครั้งเดียวต่อการเปิดเกม เพื่อลดงานต่อเฟรม
ไม่เปลี่ยนการคัดวัตถุ การโหลดโมเดล shader หรือกราฟิกของเกม
Game.exe เดิมจะอยู่ใน Backups/ชื่อเดียวกับชุดนี้ ในแต่ละ client
'''
(out/'README-TH.txt').write_text(readme,encoding='utf-8-sig')
source_files=[
 'EngineLib/DxMeshs/SkinMesh/SkinRenderDiagnostic.h',
 'EngineLib/DxMeshs/SkinMesh/DxSkinChar.cpp',
 'EngineLib/DxMeshs/SkinMesh/DxSkinPieceContainer.cpp',
 'EngineLib/DxMeshs/SkinMesh/DxCharPart.cpp',
 'RanLogicClient/Crow/GLCrowClient.cpp',
 'EngineLib/DxTools/MaterialSkin/DxMultiMaterialSkinMesh.cpp',
 'EngineLib/DxTools/MaterialSkin/MaterialSkinMesh.cpp',
 'EngineLib/DxTools/MaterialSkin/MaterialSkinMesh.h',
]
for rel in source_files:
 dest=out/'Source'/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dest)
for rel in ('monster-mesh.log','shadow-crow-cpu.png'):
 dest=out/'Diagnostic'/rel;dest.parent.mkdir(parents=True,exist_ok=True)
 shutil.copy2(root/'Tools/ShaderCompilerDiagnostic/MonsterOutfit'/rel,dest)
metadata={'built_at':stamp,'sha256':sha(exe),'runtime_reproduction_verified':False,
 'purpose':'Trace the Shadow Crow render gates; no render behavior change',
 'incremental_targets':['EngineLib','RanLogicClient','Basic'],'build_errors':0,
 'warnings':{'EngineLib':0,'RanLogicClient':13,'Basic':0},'standalone_mesh_test':'passed; 42 skin bones found; indexed skin groups=1; non-background pixels=631'}
(out/'build-info.json').write_text(json.dumps(metadata,indent=2),encoding='utf-8')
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
 shutil.copy2(dest,backup)
 shutil.copy2(exe,dest)
 if sha(dest)!=metadata['sha256']:raise RuntimeError('Deployment hash mismatch: '+str(dest))
 print('Installed:',dest)
print('SHA256:',metadata['sha256'])
print('Package:',archive)
