from pathlib import Path
from datetime import datetime
import argparse,hashlib,json,shutil,subprocess,zipfile
root=Path(__file__).resolve().parents[1];workspace=root.parents[1]
parser=argparse.ArgumentParser();parser.add_argument('--deploy',type=Path);args=parser.parse_args()
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
if args.deploy:
    out=args.deploy.resolve()
    if out.parent!=(workspace/'CFGEP9/ServerConfigFix-20261005-141816').resolve():raise RuntimeError('Unexpected package path')
    meta=json.loads((out/'build-info.json').read_text())
    exe=out/'Client/Game.exe'
    if sha(exe)!=meta['sha256']['Client/Game.exe']:raise RuntimeError('Package hash mismatch')
    check=subprocess.run(['powershell','-NoProfile','-Command',"if (Get-Process -Name Game -ErrorAction SilentlyContinue) { exit 1 }"],capture_output=True)
    if check.returncode:raise SystemExit('Game is running; deployment postponed')
    for target in [workspace/'Client_Player_x64/Game.exe',workspace/'Client EP9/Native_x64/Game.exe']:
        base=target.parent if target.parent.name!='Native_x64' else target.parent.parent
        saved=base/'Backups'/out.name/target.relative_to(base);saved.parent.mkdir(parents=True,exist_ok=True)
        if saved.exists():raise RuntimeError('Backup exists; refusing to overwrite')
        shutil.copy2(target,saved);shutil.copy2(exe,target)
        if sha(target)!=sha(exe):raise RuntimeError('Installed hash mismatch')
        print('Installed:',target)
    (out/'local-deployment.json').write_text(json.dumps({'at':datetime.now().isoformat(),'sha256':sha(exe)},indent=2))
    raise SystemExit(0)
logs=['build-projects-8-322bf4585be9-Release-x64.log','build-RanLogicClient-Basic-Release-x64.log','build-RanUI-Basic-Release-x64.log']
for name,expected in zip(logs,[8,2,2]):
    text=(root/'Tools'/name).read_text(encoding='utf8',errors='replace')
    if text.count('0 Error(s)')!=expected or 'Build FAILED' in text:raise RuntimeError('Required build not successful: '+name)
stamp=datetime.now().strftime('%Y%m%d-%H%M%S')
out=workspace/'CFGEP9/ServerConfigFix-20261005-141816'/('DisableShaper-'+stamp)
(out/'Client').mkdir(parents=True);(out/'Server').mkdir()
shutil.copy2(root/'_Bin/x64/Release/Game.exe',out/'Client/Game.exe')
for name in ['AgentServer','CacheServer','LoginServer','FieldServer']:shutil.copy2(root/('_Bin/x64/Release/'+name+'.exe'),out/('Server/'+name+'.exe'))
shutil.copy2(root/'Tools/Install-DisableShaper.ps1',out/'Install-DisableShaper.ps1')
for name in logs:shutil.copy2(root/'Tools'/name,out/name)
sources=['RanLogic/Character/GLShaperAvailability.h','RanGfxUI/OuterInterface.h','RanGfxUI/OldUI/Interface/CreateCharacterMenu.cpp','RanGfxUI/OldUI/Interface/SelectCharacterPage.cpp','RanGfxUI/OldUI/Interface/SelectCharacterLeftPage.cpp','RanLogicClient/GLGaeaClient.cpp','RanLogicClient/Stage/DxGlobalStage.cpp','RanLogicClient/Stage/DxLobyStage.cpp','RanLogicClient/Login/GLLoginClient.cpp','RanLogicClient/NetWork/s_NetClientMsg.cpp','RanLogicServer/Client/NetUser.cpp','RanLogicServer/Database/ODBC/s_COdbcUserGetUserInfo.cpp','RanLogicServer/Server/AgentServerMsg.cpp','RanLogicServer/Server/AgentServerMsgGameJoin.cpp']
for rel in sources:
    dest=out/'Source'/rel;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dest)
readme=r'''ปิดอาชีพ Shaper (ACTOR ชาย/หญิง รหัส 18/19)

สิ่งที่แก้
- ซ่อนปุ่ม Shaper ในหน้าสร้างตัวละคร และปิดสถานะปลดล็อก Shaper
- client หยุดส่งคำขอสร้าง Shaper; server ปฏิเสธคำขอสร้างโดยตรงด้วย
- client และ Agent ปฏิเสธการเข้าเล่น Shaper เดิม รวมทางรหัสผ่านรอง
- หยุดโหลดโมเดลอาชีพ Shaper และช่อง ETC ที่ไม่ได้เปิดใช้งานล่วงหน้าเมื่อเปิดเกม/เปลี่ยนฉาก
- Magician/TRICKER รหัส 14/15 ยังเปิดตามค่าข้อมูลเดิม
- ไม่ลบตัวละคร, item, skill หรือแก้ข้อมูล SQL
- ไม่เปลี่ยน enum/รหัสอาชีพ/รูปแบบข้อมูลเครือข่าย

client เครื่องนี้
Game.exe ใหม่ใช้ใน D:srcgsClient_Player_x64Game.exe
และ D:srcgsClient EP9Native_x64Game.exe
ต้องปิดเกมก่อนคัดลอก; สำรอง EXE เดิมใต้ BackupsDisableShaper-<วันเวลา>
Game.exe รวมการแก้ Line2Bone/Frame/material และฉากเลือกตัวละครจากรอบก่อน

server C:Ranrebirth-reborn
จำเป็นต้องอัปเดต AgentServer เพื่อให้ server ปฏิเสธ client เก่าหรือคำขอสร้างโดยตรง
1. ปิด Agent, Field, Login และ Cache ทั้งสองตัว
2. แตก ZIP เช่น C:GSFixDisableShaper
3. เปิด PowerShell แล้วรัน
   & 'C:GSFixDisableShaperInstall-DisableShaper.ps1' -ServerRoot 'C:Ranrebirth-reborn'
script สำรอง EXE เดิมก่อนเปลี่ยน อัปเดตเฉพาะตำแหน่ง EXE ที่มีอยู่
รวม Cache7105CacheServer.exe และ Cache7106CacheServer.exe หากใช้ตัวรันแยกโฟลเดอร์
หากตัวรันถูกเปลี่ยนชื่อเอง ให้ใช้ไฟล์จาก Server ตามชนิดตัวรันและเก็บสำเนาตัวเดิมก่อน
4. เปิดด้วยทางลัดเดิมตามลำดับ Session -> Cache ทั้งสอง -> Field/Agent/Login
CFG/XML/Data และค่าฐานข้อมูลเดิมใช้ต่อได้ ไม่ต้องรัน SQL

สถานะการบิลด์
บิลด์ Release x64 ผ่านทุกโครงการที่เกี่ยวข้อง ไม่มี error
มีคำเตือน linker เดิมเกี่ยวกับชื่อซ้ำใน static library และ sprintf ที่ GameGuard import
ยังไม่ได้เปิดเกมหรือรัน server ทดสอบหลังติดตั้งชุดนี้

ย้อนกลับ
ปิดโปรแกรมที่เกี่ยวข้อง แล้วคัดลอก EXE เดิมจาก Backups กลับตำแหน่งเดิม
ข้อมูลตัวละครในฐานข้อมูลยังอยู่ครบ
'''
(out/'README-TH.txt').write_text(readme,encoding='utf-8-sig')
meta={'created_at':stamp,'shaper_creation':False,'shaper_game_join':False,'magician':'unchanged; remains available','runtime_test_performed':False,'local_deployment':'pending game close','remote_server_deployment':'user must apply package','sha256':{str(p.relative_to(out)).replace('\\','/'):sha(p) for p in out.rglob('*.exe')}}
(out/'build-info.json').write_text(json.dumps(meta,indent=2),encoding='utf8')
with zipfile.ZipFile(out.with_suffix('.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    for p in out.rglob('*'):
        if p.is_file():z.write(p,p.relative_to(out))
print('Package:',out.with_suffix('.zip'))
print('Directory:',out)
