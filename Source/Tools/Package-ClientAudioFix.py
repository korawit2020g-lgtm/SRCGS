from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import struct
import zipfile

root = Path(r'D:\srcgs\SourceGS64bit\Source')
stamp = datetime.now().strftime('%Y%m%d-%H%M%S')
package = Path(r'D:\srcgs\CFGEP9\ServerConfigFix-20261005-141816') / ('ClientAudioFix-' + stamp)
package.mkdir()
source = root / '_Bin/x64/Release/Game.exe'
exe = source.read_bytes()
pe_offset = struct.unpack_from('<I', exe, 0x3c)[0]
machine = struct.unpack_from('<H', exe, pe_offset + 4)[0]
if exe[pe_offset:pe_offset+4] != b'PE\0\0' or machine != 0x8664:
    raise SystemExit('Expected an x64 PE executable.')
build_log = root / 'Tools/build-libzplay_pf_static-Basic-Release-x64.log'
log_text = build_log.read_text(encoding='utf-8-sig', errors='replace')
if log_text.count('Build succeeded.') != 2 or len(re.findall(r'^\s+0 Error\(s\)', log_text, re.M)) != 2:
    raise SystemExit('Both the audio library and Game build must succeed.')
shutil.copy2(source, package / 'Game.exe')
shutil.copy2(build_log, package / 'Build.log')

readme = '''แก้ client ผู้เล่น x64 ปิดตัวเองตอนเล่นเสียง

สาเหตุที่ยืนยันจาก crashdump.dmp (5 ต.ค. 2026 เวลา 21:21:31)
Game.exe ของเดิมบิลด์เวลา 16:53:19
ฟังก์ชัน WMp3x::_WaveOutProc อยู่ที่ 0x000000014096B994
แต่ waveOutOpen ส่ง callback ผ่าน DWORD จึงเหลือ 0x000000004096B994
Windows จึงเรียก address ผิดและเกิด execute ACCESS_VIOLATION
stack: WMp3x::_ThreadFuncPCM -> waveOutOpen -> DriverCallback -> address ผิด

แก้ไข
- waveOutOpen และ waveInOpen ส่ง callback/instance ด้วย DWORD_PTR
- declaration/definition ของ callback ใช้ DWORD_PTR สำหรับ instance และพารามิเตอร์
- WAVEHDR.dwUser เก็บ pointer เต็มความกว้างทั้งฝั่งเล่นและรับเสียง
- บิลด์ libzplay_pf_static และ Game.exe ใหม่แบบ Release x64
- ไม่ต้องเปลี่ยน DLL เพราะ libzplay เชื่อมแบบ static ใน Game.exe
- Game.exe นี้รวมการแก้ชื่อภาษาไทยและ optional WorldBattle จากแพ็กก่อน

อัปเดตในเครื่องนี้แล้ว (สำรอง Game.exe เดิมก่อนแทนที่)
D:\\srcgs\\Client_Player_x64\\Game.exe
D:\\srcgs\\Client EP9\\Native_x64\\Game.exe
สำเนาเดิม: Backups\\ClientAudioFix-<วันเวลา>\\Game.exe ภายในแต่ละโฟลเดอร์
สำรอง source และ Game.exe/PDB ก่อนบิลด์:
D:\\srcgs\\SourceGS64bit\\Source\\Tools\\Backups\\20261005-212514-libzplay-wave-pointers

ใช้กับเครื่องผู้เล่นอื่น
1. ปิดเกม
2. สำรอง Game.exe เดิม
3. วาง Game.exe ในแพ็กนี้แทนตัวเดิมในโฟลเดอร์ client x64
4. เปิดเกมพร้อมเปิดเสียง ลองล็อกอิน เลือกตัวละคร และเข้าเกม
5. หากปิดตัวเองอีก ส่ง crash report รอบใหม่พร้อมระบุขั้นตอนที่เกิด

สถานะ
บิลด์สองโครงการสำเร็จ 0 Error; libzplay มี warning เดิม 24 รายการ, Game 0 Warning
ตรวจสาเหตุจาก dump และเทียบ source; ยังไม่ได้เปิดเกมทดสอบหลังแก้
ไม่ได้แก้ฐานข้อมูลหรือค่าตัวรันเซิร์ฟเวอร์ในแพ็กนี้
customlog มีประวัติหลายรอบและรายงานไฟล์ DDS/CFG/random option บางตัวอ่านไม่สำเร็จ
แพ็กนี้ยังไม่ได้เติม asset เหล่านั้น; หาก texture/animation ผิดหลังเปิดเกมต้องตรวจ Data ต่อ
'''
(package / 'README-TH.txt').write_text(readme, encoding='utf-8-sig')
destinations = [Path(r'D:\srcgs\Client_Player_x64'), Path(r'D:\srcgs\Client EP9\Native_x64')]
for destination in destinations:
    target = destination / 'Game.exe'
    if not target.is_file():
        raise SystemExit(f'Missing deployment target: {target}')
    saved = destination / 'Backups' / ('ClientAudioFix-' + stamp)
    saved.mkdir(parents=True)
    shutil.copy2(target, saved / 'Game.exe')
    shutil.copy2(source, target)

manifest = {
    'build': 'Release x64', 'machine': hex(machine), 'game_sha256': hashlib.sha256(exe).hexdigest(),
    'runtime_test_performed': False,
    'crash_report': r'C:\Users\admin\Desktop\gs log\Client Error Log\1',
    'previous_game_timestamp': '2026-10-05 16:53:19',
    'build_errors': 0, 'libzplay_build_warnings': 24, 'game_build_warnings': 0,
    'deployments': [str(p / 'Game.exe') for p in destinations],
    'files': {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in package.iterdir()},
}
(package / 'Build-info.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')
archive = package.with_suffix('.zip')
with zipfile.ZipFile(archive, 'x', zipfile.ZIP_DEFLATED) as z:
    for file in package.iterdir():
        z.write(file, file.name)
print('Updated:', *(str(p / 'Game.exe') for p in destinations), sep='\n')
print('Package:', archive)
print('Game SHA256:', manifest['game_sha256'])
