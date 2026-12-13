from pathlib import Path
from datetime import datetime
import hashlib,json,shutil,struct,zipfile

workspace=Path(r'D:\srcgs')
client=workspace/'Client_Player_x64'
history=workspace/'CFGEP9/ServerConfigFix-20261005-141816'
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
out=workspace/'PlayerPatches'/stamp
out.mkdir(parents=True)

def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for block in iter(lambda:f.read(1024*1024),b''):h.update(block)
    return h.hexdigest()

def machine(p):
    with p.open('rb') as f:
        if f.read(2)!=b'MZ':raise RuntimeError('Invalid PE: '+p.name)
        f.seek(60)
        offset=struct.unpack('<I',f.read(4))[0]
        f.seek(offset)
        if f.read(4)!=b'PE\0\0':raise RuntimeError('Invalid PE: '+p.name)
        return struct.unpack('<H',f.read(2))[0]

meta=json.loads((history/'KmCommand-20261006-023755/build-info.json').read_text())
if sha(client/'Game.exe')!=meta['sha256']:raise RuntimeError('Game.exe differs from the latest deployed /km build')
npc=['Data/Gui/npctalkstrtable_th.xml','Data/Gui/npctalkstrtable_gs.xml','Data/Gui/npctalkstrtable.xml']
npcmeta=json.loads((history/'NpcExtraActiTextFix-20261006-024014/changes.json').read_text())
expected={Path(r['file']).relative_to(client).as_posix():r['sha256'] for r in npcmeta['files'] if Path(r['file']).is_relative_to(client)}
for rel in npc:
    if sha(client/rel)!=expected[rel]:raise RuntimeError('NPC text differs from deployed fix: '+rel)

runtime=sorted(p.name for p in client.glob('*.dll'))
full=['Game.exe','Play.cmd']+runtime+['Data/GLogic/glogic.rcc','Data/Skeleton/b_mob_pr_01.x','Data/Skeleton/b_mob_wd_01.x']+npc
for rel in full:
    p=client/rel
    if not p.is_file():raise RuntimeError('Required file missing: '+rel)
    if p.suffix.lower() in {'.exe','.dll'} and machine(p)!=0x8664:raise RuntimeError('Expected x64: '+rel)

for kind,files in [('Full_x64',full),('NPC_Only',npc)]:
    folder=out/('PatchFiles_'+kind)
    records=[]
    for rel in files:
        source=client/rel
        dest=folder/rel
        dest.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(source,dest)
        records.append({'path':rel,'size':dest.stat().st_size,'sha256':sha(dest)})
    archive=out/('PlayerPatch_'+kind+'_'+stamp+'.zip')
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
        for record in records:z.write(folder/record['path'],record['path'])
    manifest={'created_at':stamp,'package':archive.name,'target':'Existing matching Client_Player_x64 EP9 client' if kind=='Full_x64' else 'Client using matching NPC dialogue data','files':records,'zip_sha256':sha(archive),'runtime_tests_this_request':False}
    (out/('manifest_'+kind+'.json')).write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf8')
    print(archive)
    print('Files:',len(records),'ZIP MiB:',round(archive.stat().st_size/1024/1024,2))

readme=r'''แพตช์อัปเดตสำหรับผู้เล่น — 6 ตุลาคม 2026

1. ชุดรวม PlayerPatch_Full_x64_*.zip
ใช้กับผู้เล่นที่มี client EP9 x64 ชุดเดียวกับ Client_Player_x64 อยู่แล้ว
รวม Game.exe ล่าสุด, DLL x64, Play.cmd, glogic.rcc,
skeleton มอนสเตอร์ 2 ไฟล์ และตารางข้อความ NPC 3 ไฟล์

สิ่งที่รวมใน Game.exe
- แก้การแสดงฉากเลือกตัวละคร มอนสเตอร์ ชุด และตัวอ่าน material/เอฟเฟกต์เก่าบน x64
- แก้การพิมพ์ไทย การสลับภาษา และ Ctrl+V
- ปิดการสร้างและเข้าเล่น Shaper โดยเก็บข้อมูลตัวละครเดิม
- คำสั่งเสกไอเทมเป็น /km MainID SubID จำนวน และยังตรวจสิทธิ์บัญชีตามเดิม
- รวมการแก้ client จากบิลด์ปัจจุบัน

ข้อมูลในชุดรวม
- glogic.rcc รุ่นปัจจุบันที่มีข้อมูลเปิด Magician
- skeleton ของ Clown และโมเดล Widow ที่เคยขาดชื่อกระดูก
- เติมข้อความ NPC npc_0_extraacti.ntk ที่ขาด 9 คีย์ จากข้อความไทยในไฟล์เดิม

วิธีอัปเดตสำหรับผู้เล่น
1) ปิดเกมและ launcher ก่อนอัปเดต
2) สำรองไฟล์เดิมที่จะถูกแทนที่ตามรายการ manifest
3) เปิด ZIP แล้วแตกไฟล์ลงโฟลเดอร์ที่มี Game.exe โดยตรง เลือกแทนที่ไฟล์เดิม
   หลังแตกควรเป็น <โฟลเดอร์เกม>\Game.exe และ <โฟลเดอร์เกม>\Data\Gui\...
4) เปิดด้วย launcher/ทางลัดเดิม หรือ Play.cmd
5) ลองพิมพ์ไทยและส่งแชต คุย NPC ตัวเดิม และดูมอนสเตอร์/ชุดที่เคยมีปัญหา

ชุดนี้เป็นแพตช์สำหรับ x64 ที่มีข้อมูลเกมครบแล้ว ไม่ใช่ชุด client เต็ม
หากผู้เล่นใช้ x86 หรือคนละรุ่น/คนละชุดเข้ารหัส RCC ให้ส่ง client x64 ชุดเต็มที่ตรงกันก่อน
ค่าการเชื่อมต่อเซิร์ฟเวอร์และ option.ini เดิมของผู้เล่นใช้ต่อได้

2. ชุดเล็ก PlayerPatch_NPC_Only_*.zip
ใช้เมื่อผู้เล่นมี Game.exe และข้อมูลแก้ล่าสุดอยู่แล้ว และต้องแก้เฉพาะข้อความ NPC
มีเพียง Data\Gui\npctalkstrtable_th.xml, npctalkstrtable_gs.xml และ npctalkstrtable.xml
ปิดเกมแล้วแตกทับโฟลเดอร์เกม จากนั้นเปิดใหม่

สำหรับผู้ดูแลระบบแพตช์
PatchFiles_Full_x64 และ PatchFiles_NPC_Only เป็นโฟลเดอร์ไฟล์พร้อมนำเข้าระบบ patcher
ZIP ทั้งสองชุดมี path เริ่มจาก root ของเกม ไม่มีโฟลเดอร์ครอบ
แพ็กนี้เตรียมไฟล์และ ZIP ยังไม่ได้อัปโหลดหรือเพิ่มรายการลงระบบ launcher อัตโนมัติ
manifest_*.json ระบุรายการ ขนาด และ SHA-256 สำหรับตรวจไฟล์ที่อัปโหลด
server patch DisableShaper ต้องติดตั้งฝั่งเซิร์ฟเวอร์ตามคู่มือชุดนั้นด้วย

สถานะ
Game.exe ตรงกับบิลด์ /km ล่าสุด และตาราง NPC ตรงกับไฟล์ที่ติดตั้งในเครื่องนี้
ตรวจสถาปัตยกรรม EXE/DLL ว่าเป็น x64 ระหว่างจัดแพ็ก
ผู้ใช้ยืนยันฉากเลือกตัวละคร Shadow Crow และการพิมพ์ไทยแล้วในรอบก่อน
ยังไม่ได้ยืนยันการเสก /km และการคุย NPC หลังเติมข้อความในเกมจริง
ยังไม่ได้ทดลองอัปเดตบนเครื่องผู้เล่นอีกเครื่อง

ย้อนกลับ
ปิดเกม แล้วคัดลอกไฟล์ที่สำรองไว้ก่อนอัปเดตกลับตำแหน่งเดิม
'''
(out/'README-TH.txt').write_text(readme,encoding='utf-8-sig')
print('Output folder:',out)
