from pathlib import Path
from datetime import datetime
import hashlib,json,re,shutil,zipfile
import xml.etree.ElementTree as ET

workspace=Path(r'D:\srcgs')
source=workspace/'Client_Player_x64/Data/Gui/NpcTalk.xml'
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
name='NpcExtraActiTextFix-'+stamp
out=workspace/'CFGEP9/ServerConfigFix-20261005-141816'/name
out.mkdir(parents=True)
# Read just this NPC's entries. The older full export has unrelated XML 1.0
# control-character references that strict ElementTree cannot parse.
text=source.read_bytes().decode('utf-8-sig')
blocks=re.findall(r'    <SENTENSE\b[^>]*Id="npc_0_extraacti\.ntk_[^"]+"[^>]*>.*?</SENTENSE>',text,re.S)
entries={}
for block in blocks:
    entry=ET.fromstring(block)
    key=entry.get('Id')
    value=entry.find("VALUE[@Lang='th']")
    if not key or value is None or not value.text:raise RuntimeError('Missing source text')
    if key in entries:raise RuntimeError('Duplicate source key')
    entries[key]=block
if 'npc_0_extraacti.ntk_1_0_13' not in entries:raise RuntimeError('Reported key missing from source')
records=[]
for base in [workspace/'Client_Player_x64',workspace/'Client EP9']:
    for filename,lang in [('npctalkstrtable_th.xml','th'),('npctalkstrtable_gs.xml','GS'),('npctalkstrtable.xml','GS')]:
        target=base/'Data/Gui'/filename
        raw=target.read_bytes()
        old=raw.decode('utf-8-sig')
        keys=set(re.findall(r'<SENTENSE\b[^>]*\bId="([^"]+)"',old))
        missing=[k for k in entries if k not in keys]
        if not missing:
            print('Already complete:',target)
            continue
        if old.count('</TEXT>')!=1:raise RuntimeError('Unexpected document structure')
        newline='\r\n' if '\r\n' in old else '\n'
        added=[]
        for key in missing:
            block=entries[key].replace('Lang="th"','Lang="'+lang+'"')
            ET.fromstring(block) # reject damaged source fragments before writing
            added.append(block.replace('\r\n','\n').replace('\n',newline))
        new=old.replace('</TEXT>',newline.join(added)+newline+'</TEXT>')
        encoded=new.encode('utf8')
        if raw.startswith(b'\xef\xbb\xbf'):encoded=b'\xef\xbb\xbf'+encoded
        saved=base/'Backups'/name/target.relative_to(base)
        saved.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(target,saved)
        target.write_bytes(encoded)
        packaged=out/base.name/target.relative_to(base)
        packaged.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(target,packaged)
        records.append({'file':str(target),'backup':str(saved),'added_keys':missing,'sha256':hashlib.sha256(encoded).hexdigest()})
        print('Updated:',target,'Added:',len(missing))
        print('Keys:',', '.join(missing))
(out/'changes.json').write_text(json.dumps({'source':str(source),'files':records,'game_runtime_test_performed':False},ensure_ascii=False,indent=2),encoding='utf8')
(out/'README-TH.txt').write_text(r'''แก้ข้อความเมนู NPC npc_0_extraacti.ntk

คีย์ที่รายงาน: npc_0_extraacti.ntk_1_0_13
ข้อความ: [วันละครั้ง] เสียงกรีดร้องจากอาคารต้องห้าม
ใช้ข้อความไทยที่มีอยู่จริงจาก Client_Player_x64\Data\Gui\NpcTalk.xml
เติมเฉพาะคีย์ที่ขาดของ NPC ตัวนี้ใน npctalkstrtable_th.xml,
npctalkstrtable_gs.xml และ npctalkstrtable.xml
ข้อความที่มีอยู่ในตารางเดิมไม่ได้ถูกแทนที่

ติดตั้งให้ใน Client_Player_x64 และ Client EP9 แล้ว
เปิดเกมใหม่เพื่อโหลดตารางที่แก้ จากนั้นลองคุย NPC เดิมอีกครั้ง
ยังไม่ได้ทดลองสนทนา NPC ในเกมหลังแก้
นี่เป็นการแก้ข้อความ ไม่มีการเปลี่ยนเงื่อนไขหรือรางวัลเควส

EXE และ server ไม่ต้องอัปเดตสำหรับชุดนี้
ไฟล์เดิมสำรองไว้ใน Backups\NpcExtraActiTextFix-<วันเวลา> ของแต่ละ client
changes.json ระบุไฟล์สำรองและคีย์ที่เพิ่มทั้งหมด

เครื่องอื่น ปิดเกม แล้วคัดลอกไฟล์ XML ใน Client_Player_x64\Data\Gui
จากแพ็กนี้ไป Data\Gui ของ client โดยสำรองไฟล์เดิมก่อน
''',encoding='utf-8-sig')
with zipfile.ZipFile(out.with_suffix('.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    for p in out.rglob('*'):
        if p.is_file():z.write(p,p.relative_to(out))
print('Package:',out.with_suffix('.zip'))
