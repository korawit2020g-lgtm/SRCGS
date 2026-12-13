"""Verify and document the explicitly partial Release x64 build."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import struct

root = Path(__file__).resolve().parents[1]
profile = json.loads((root / 'Tools/available-x64-profile.json').read_text(encoding='utf-8'))
for field, expected in [('solution', 'profile_sha256'), ('full_solution', 'full_solution_sha256')]:
    if hashlib.sha256(Path(profile[field]).read_bytes()).hexdigest() != profile[expected]:
        raise SystemExit('Solution changed after profile creation: ' + profile[field])
log = root / 'Tools/build-available-Build-Release-x64.log'
text = log.read_text(encoding='utf-8-sig', errors='replace')
if 'Build succeeded.' not in text or 'Build FAILED.' in text:
    raise SystemExit('Available profile has not completed successfully')
errors = [line for line in text.splitlines() if re.search(r'\berror\s+(?:C|D|RC|MIDL|LNK|MSB)\d+', line)]
if errors:
    raise SystemExit('Available profile still has diagnostic errors')
completed = set(re.findall(r'Done Building Project "([^"]+\.vcxproj)" \(default targets\)', text))
completed.update(re.findall(r'Done Building Project "([^"]+\.vcxproj)" \(Build target\(s\)\)', text))
completed = {str(Path(path).resolve()).lower() for path in completed}
solution = Path(profile['solution']).read_text(encoding='utf-8')
projects = re.findall(r'^Project\("[^"\n]+"\) = "([^"]+)", "([^"]+\.vcxproj)", "([^"]+)"', solution, re.M)
missing = [name for name, path, guid in projects if name in profile['selected_projects']
           and str((root / path).resolve()).lower() not in completed]
if missing:
    raise SystemExit('Selected projects missing completed build evidence: ' + ', '.join(missing))
unexpected = [row['project'] for row in profile['excluded_projects']
              if str((root / row['path']).resolve()).lower() in completed]
if unexpected:
    raise SystemExit('Deferred projects were built unexpectedly: ' + ', '.join(unexpected))
binaries = []
for path in sorted((root / '_Bin/x64/Release').iterdir()):
    if path.suffix.lower() not in {'.exe', '.dll', '.ocx'}:
        continue
    data = path.read_bytes()
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    if data[:2] != b'MZ' or data[pe:pe+4] != b'PE\0\0' or struct.unpack_from('<H', data, pe+4)[0] != 0x8664:
        raise SystemExit('Invalid native Release binary: ' + str(path))
    binaries.append({'path': str(path), 'machine': '0x8664', 'sha256': hashlib.sha256(data).hexdigest()})
warning_count = re.findall(r'^\s*(\d+) Warning\(s\)', text, re.M)
report = dict(profile, verified_at=datetime.now().isoformat(), build_succeeded=True,
              build_log=str(log), error_count=0,
              warning_count=int(warning_count[-1]) if warning_count else None,
              completed_selected_projects=len(profile['selected_projects']),
              verified_native_binaries=binaries, runtime_verified=False)
instructions = [
    'ชุดบิลด์เฉพาะส่วนที่พร้อม — Visual Studio 2026 Release | x64', '',
    'ผลบิลด์: ผ่าน; errors = 0',
    f"บิลด์ {len(profile['selected_projects'])} โปรเจกต์; เว้น {len(profile['excluded_projects'])} โปรเจกต์ชั่วคราว",
    f'ตรวจ EXE/DLL/OCX ในโฟลเดอร์ Release: {len(binaries)} ไฟล์ เป็น PE x64 (0x8664)', '',
    'เปิด Source\\Smtm_2026_x64_Available.sln แล้วเลือก Release | x64 และ Build Solution',
    'หรือรัน Source\\Build_Available_x64.cmd',
    'หรือ Source\\Build_x64.cmd --available', '',
    'ไฟล์ผลลัพธ์: Source\\_Bin\\x64\\Release',
    'ทุกโปรเจกต์ยังแสดงใน solution; โปรเจกต์ที่เว้นถูกปิดเฉพาะการ build อัตโนมัติ',
    'Source\\Smtm_2026_x64.sln ชุดเต็มยังอยู่ และยังติด SDK x64 ตามรายงานเดิม',
    'รายการที่เว้นด้านล่างใช้กับโปรไฟล์ Available นี้เท่านั้น',
    'ไฟล์หลักทั้ง 6 รวม Game และ Emulator มีบิลด์ x64 แยกแล้ว ดู Source\\Tools\\core-x64-status.json',
    'เครื่องมือที่ต้องใช้ SDK x86 มีบิลด์แยก ดู Source\\Tools\\architecture-build-status.json',
    'ยังไม่ได้ทดสอบการรันจริง; ชุดนี้ยืนยันเฉพาะ Release | x64', '',
    'โปรเจกต์ที่เว้นชั่วคราวและ SDK ที่ต้องใช้:',
]
instructions.extend('* ' + row['project'] + ': ' + ', '.join(row['requires']) for row in profile['excluded_projects'])
instructions += ['', 'หลักฐาน build/hash: Source\\Tools\\available-x64-status.json',
                 'Log: Source\\Tools\\build-available-Build-Release-x64.log',
                 'ไฟล์โปรเจกต์ ซอร์ส และไลบรารีเดิมเก็บไว้ครบ']
for path, contents in [(root / 'Tools/available-x64-status.json', json.dumps(report, ensure_ascii=False, indent=2)),
                       (root.parent / 'X64_AVAILABLE_BUILD.txt', '\n'.join(instructions) + '\n')]:
    if path.exists():
        backup = root / 'Tools/Backups/20261004-available-status' / (datetime.now().strftime('%H%M%S-%f-') + path.name)
        backup.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, backup)
    path.write_text(contents, encoding='utf-8')
print(f'Available build verified: {len(profile["selected_projects"])} completed; {len(binaries)} native binaries; 0 errors.')
