from pathlib import Path
from datetime import datetime
import argparse, hashlib,json,shutil,zipfile,subprocess
root=Path(__file__).resolve().parents[1]
workspace=root.parents[1]
audit=root/'Tools/GraphicsAssetAudit-20261006'
parser=argparse.ArgumentParser();parser.add_argument('--deploy',type=Path);args=parser.parse_args()
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
if args.deploy:
    out=args.deploy.resolve()
    expected=(workspace/'CFGEP9/ServerConfigFix-20261005-141816').resolve()
    if out.parent!=expected:raise RuntimeError('Unexpected package directory')
    meta=json.loads((out/'build-info.json').read_text())
    if sha(out/'Game.exe')!=meta['sha256']:raise RuntimeError('Package hash mismatch')
    check=subprocess.run(['powershell','-NoProfile','-Command',"if (Get-Process -Name Game -ErrorAction SilentlyContinue) { exit 1 }"],capture_output=True)
    if check.returncode:raise SystemExit('Game is running; deployment postponed')
    for dest in [workspace/'Client_Player_x64/Game.exe',workspace/'Client EP9/Native_x64/Game.exe']:
        base=dest.parent if dest.parent.name!='Native_x64' else dest.parent.parent
        backup=base/'Backups'/out.name/dest.relative_to(base)
        backup.parent.mkdir(parents=True,exist_ok=True)
        if backup.exists():raise RuntimeError('Backup already exists; do not overwrite')
        shutil.copy2(dest,backup);shutil.copy2(out/'Game.exe',dest)
        if sha(dest)!=meta['sha256']:raise RuntimeError('Installed hash mismatch')
        print('Installed:',dest)
    (out/'deployment.json').write_text(json.dumps({'installed_at':datetime.now().isoformat(),'sha256':meta['sha256']},indent=2))
    raise SystemExit(0)
inventory=json.loads((audit/'asset-inventory.json').read_text(encoding='utf8'))
missing=json.loads((audit/'missing-files.json').read_text(encoding='utf8'))
if inventory['parse_errors'] or inventory['affected_line2bone']['verified_bone_streams']!=104:raise RuntimeError('Asset audit failed')
for arch in ['x86','x64']:
    if '104 PASS' not in (audit/('line2bone-'+arch+'.log')).read_text():raise RuntimeError('Diagnostic failed: '+arch)
build=root/'Tools/build-EngineLib-Basic-Release-x64.log'
log=build.read_text(encoding='utf8',errors='replace')
if log.count('0 Error(s)')!=2 or 'Build FAILED' in log:raise RuntimeError('Build failed')
stamp=datetime.now().strftime('%Y%m%d-%H%M%S');name='GraphicsAuditFix-'+stamp
out=workspace/'CFGEP9/ServerConfigFix-20261005-141816'/name;out.mkdir(parents=True)
shutil.copy2(root/'_Bin/x64/Release/Game.exe',out/'Game.exe')
affected=[r for r in inventory['line2bone'] if r['version']!='0x100']
file_names=sorted(set(r['file'] for r in affected))
report='''# ผลตรวจบั๊กภาพหายบน client x64 — 6 ตุลาคม 2026

## จุดที่ยืนยันและแก้แล้ว

1. **Shadow Crow / material เก่า**: ผู้ใช้ยืนยันภาพมอนสเตอร์แสดงตามปกติหลังแก้ตัวอ่าน CPS ในรอบก่อน
2. **Line2Bone**: พบ 104 เอฟเฟกต์ใน 41 ไฟล์ ใช้ข้อมูล property เดิม 232 ไบต์ แต่ตัวอ่าน x64 รุ่น 101 ใช้ 248 ไบต์ และรุ่น 102/103 ใช้ 240 ไบต์ ทำให้ชื่อ texture และข้อมูลกระดูกถัดไปผิดตำแหน่ง ตัวอย่างคือสัตว์อัญเชิญ อุปกรณ์ และ transform_nomal.effskin_a
   - แก้ให้ใช้โครงสร้างข้อมูลไฟล์ที่มีขนาดคงที่ และคัดลอกเฉพาะค่าเข้าสู่ object ขณะรัน
   - ช่อง vtable เก่าอ่านเป็น DWORD สำรอง ไม่เขียนทับ vtable ของ object ขณะรัน
   - การบันทึกใช้รูปแบบเดิม 232 ไบต์และล้างช่องสำรอง
3. **Frame effects 5 ประเภท**: MultiTex, Glow, Neon, SpecReflect, Specular2 ใช้ขนาดโครงสร้าง pointer x64 คำนวณความยาวบล็อกที่บันทึก แม้ตัวบันทึกจริงเขียนช่องสำรองเพียง 4 ไบต์ แก้ชนิดช่องสำรองในโครงสร้างเก่าเป็น DWORD พร้อม static_assert ขนาด ข้อนี้เป็นปัญหาค่าความยาวบล็อกตอนบันทึก ไม่ได้ยืนยันว่าทำให้ฉากปัจจุบันหาย

## ผลตรวจ

- สำรวจรายการใน SkinObject.rcc 10,652 ไฟล์ และ effectchar.rcc 195 ไฟล์
- อ่าน container ของ effectchar ทั้ง 195 ไฟล์ได้ครบ ไม่มีข้อมูลเหลือหรือบล็อกผิดขอบเขต
- ตรวจ Line2Bone ที่ได้รับผลกระทบครบ 104 จุด: ชื่อกระดูกและ index อยู่ในขอบเขตทั้งหมด
- ทดสอบ C++ บน x86 และ x64: การแปลง property จริงทั้ง 104 จุด อ่านและบันทึกกลับผ่าน และไม่เปลี่ยน vtable
- ทดสอบข้อมูลจำลองของรุ่น 101 และ 102/103 พร้อมช่วงค่าและชื่อ texture ผ่าน
- โครงสร้าง Frame ทั้ง 5 ประเภทตรงกับจำนวนไบต์ที่ตัวบันทึกเขียนบนทั้ง x86 และ x64
- บิลด์ EngineLib และ Game.exe แบบ incremental ผ่าน ไม่มี warning/error
- ยังไม่ได้ยืนยันเอฟเฟกต์ทั้ง 41 ไฟล์ด้วยการแสดงภาพในเกมจริง

## ไฟล์ที่ยังขาดใน log

พบชื่อไฟล์เปิดไม่สำเร็จ 186 ชื่อ โดย 168 ชื่อเป็น animation กลุ่ม _drm_ ที่ Shaper ใช้ พบต้นฉบับของ animation กลุ่มนี้ใน client อ้างอิง srcuf-mobile แล้ว ต้องตรวจ dependency ของ animation และโครงกระดูกก่อนนำมารวม

รายชื่ออื่นรวมถึง texture ผมผู้หญิง w_hair*_a.dds, club_nomark.bmp และ animation dreamflyv2-1_* ไม่พบชื่อเดียวกันใน Data ของ client ผู้เล่น, client แก้ไข และ client อ้างอิงที่สำรวจ ดูรายการและตำแหน่งที่พบใน Diagnostic/missing-files.json

## วิธีลองในเกม

ปิดเกมก่อนเปลี่ยน EXE จากนั้นเปิดทางลัดเดิมของ Client_Player_x64

1. เข้าจุด Shadow Crow และ Clown ที่เคยไม่เห็น ดูโมเดลขณะเดินและต่อสู้
2. ลองสัตว์อัญเชิญและเอฟเฟกต์อุปกรณ์ รวมถึงการแปลงร่างที่ใช้ transform_nomal
3. ดูเอฟเฟกต์ Glow/Neon ของอุปกรณ์ และฉากเลือกตัวละครที่เคยดำ
4. หากยังมีชิ้นส่วนหาย ให้ถ่ายภาพและเก็บ log รอบนั้นจาก Client_Player_x64/log เพื่อระบุไฟล์ที่ใช้อยู่จริง

การสำรวจครั้งนี้ตรวจรูปแบบข้อมูลและ log ไม่ใช่การเล่นครบทุกแผนที่หรือยืนยันภาพทุกไอเทม

## ไฟล์ที่พบ Line2Bone รุ่นได้รับผลกระทบ

'''+''.join('- '+name+'\n' for name in file_names)
(audit/'REPORT-TH.md').write_text(report,encoding='utf8')
(out/'REPORT-TH.md').write_text(report,encoding='utf8')
diagnostic=out/'Diagnostic';diagnostic.mkdir()
for file in ['asset-inventory.json','missing-files.json','line2bone-x86.log','line2bone-x64.log']:
    shutil.copy2(audit/file,diagnostic/file)
sources=['EngineLib/DxEffect/Char/DxEffCharLine2BoneLegacy.h','EngineLib/DxEffect/Char/DxEffCharLine2BoneEff.cpp','EngineLib/DxMeshs/SkinMesh/DxMaterial.h']
sources+=['EngineLib/DxEffect/Frame/'+file for file in ['DxEffectMultiTex.h','DxEffectGlow.h','DxEffectNeon.h','DxEffectSpecReflect.h','DxEffectSpecular2.h']]
for rel in sources:
    dest=out/'Source'/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dest)
shutil.copy2(build,out/'build.log')
meta={'built_at':stamp,'sha256':sha(out/'Game.exe'),'incremental_targets':['EngineLib','Basic'],'affected_line2bone_records':104,'affected_line2bone_files':41,'x86_x64_roundtrip_tests':'passed','frame_material_sizes':'passed','shadow_crow_live_visibility':'confirmed by user','new_effects_live_visibility':'not yet verified','deployment':'pending game close'}
(out/'build-info.json').write_text(json.dumps(meta,indent=2),encoding='utf8')
with zipfile.ZipFile(out.with_suffix('.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    for file in out.rglob('*'):
        if file.is_file():z.write(file,file.relative_to(out))
print('Package:',out.with_suffix('.zip'))
print('Directory:',out)
print('SHA256:',meta['sha256'])
