"""Record observed startup attempts; never launch or change applications."""
from pathlib import Path
from datetime import datetime
from collections import Counter
import hashlib
import json
import re

client = Path(r'D:\srcgs\Client EP9')
output = Path(__file__).parent / 'Reports' / '20261004-runtime-startup'
output.mkdir(parents=True, exist_ok=True)
attempts = [
    {'exe': 'Emulator.exe', 'pid': 37624, 'started_at': '2026-10-04T21:30:28',
     'window_title': 'Emulator', 'window_id': 9180114,
     'status': 'started_but_interactive_result_unverified',
     'log': 'LOG_37624_261004_2130.csv'},
    {'exe': 'CommentTool.exe', 'pid': 38824, 'started_at': '2026-10-04T21:29:16',
     'window_title': 'CommentTool', 'window_id': 1118392,
     'status': 'started_but_interactive_result_unverified', 'log': None},
]
for attempt in attempts:
    binary = client / attempt['exe']
    attempt['path'] = str(binary)
    attempt['sha256'] = hashlib.sha256(binary.read_bytes()).hexdigest()

logs = []
for name in ['LOG_37624_261004_2130.csv', 'LOG_43396_261004_2123.csv']:
    path = client / 'log' / name
    raw = path.read_bytes()
    lines = raw.decode('utf-8', errors='replace').splitlines()
    errors = Counter(re.sub(r'^\[[^\]]+\]\[ERROR\]\s*', '', line)
                     for line in lines if '[ERROR]' in line)
    logs.append({'path': str(path), 'sha256': hashlib.sha256(raw).hexdigest(),
                 'scope': 'current_attempt' if '37624' in name else 'preexisting_unassigned_run',
                 'last_line': lines[-1] if lines else '',
                 'error_count': sum(errors.values()),
                 'errors': [{'count': n, 'message': msg} for msg, n in errors.most_common()],
                 'filter_xml_failure_present': any('Xml Load Failed Filter_' in line
                                                 or 'Filter Load Error' in line for line in lines)})

report = {'created_at': datetime.now().isoformat(),
          'test_type': 'real_process_startup_via_computer_use',
          'complete': False, 'passed': [], 'attempts': attempts,
          'blocker': {'component': 'Computer Use window capture/accessibility',
                      'errors': ['FrameArrived timed out: timed out waiting on channel',
                                 'window capture timed out: timed out waiting on channel'],
                      'accessibility': None,
                      'recovery': 'Fresh window selection, activation, retry, kernel reset and retry failed.',
                      'consequence': 'Cannot inspect dialogs or verify startup completion; further UI input stopped.'},
          'untested': sorted(p.name for p in client.glob('*.exe')
                             if p.name not in {a['exe'] for a in attempts}),
          'logs': logs,
          'notes': ['No EXE is marked passed solely because a window exists.',
                    'No file was deleted or executable changed during these attempts.',
                    'The Android SDK emulator PID 31112 predates testing and is unrelated.',
                    'm_pAdoMan NULL is a logged condition, not proof of a fatal startup failure.',
                    'Preexisting log errors are not attributed to this test run.',
                    'Emulator and CommentTool were not closed by automation because UI capture failed.']}
(output / 'runtime-startup.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
text = '''ผลทดสอบเริ่มโปรแกรม 4 ตุลาคม 2026

เปิดจริงผ่าน Computer Use:
- Emulator.exe x64 (PID 37624): พบหน้าต่าง Emulator แต่ยังยืนยันจบการเริ่มโปรแกรมไม่ได้
- CommentTool.exe x64 (PID 38824): พบหน้าต่าง CommentTool แต่ยังยืนยันจบการเริ่มโปรแกรมไม่ได้

ระบบจับภาพและอ่านข้อความของหน้าต่างไม่ทำงาน:
FrameArrived timed out / window capture timed out; accessibility = null
ลองเลือกหน้าต่างใหม่ เปิดหน้าต่างขึ้นมา รีเซ็ต JavaScript และลองอีกครั้งแล้ว
หยุดการควบคุม UI หลังการกู้คืนไม่สำเร็จ โปรแกรมสองตัวนี้อาจยังเปิดค้างอยู่

Log ของ Emulator ที่เปิดครั้งนี้:
GLGaeaServer::AddGameAdoJob m_pAdoMan NULL class CProvideRewardInitializeAction
ข้อความนี้ระบุว่า ADO manager ยังไม่ได้ตั้งค่า ไม่เพียงพอที่จะสรุปว่าเป็นเหตุให้เปิดไม่ผ่าน

Log ก่อนหน้า LOG_43396_261004_2123.csv (ไม่ใช่การเปิดครั้งนี้):
มี shader .fx error, random-option .bin โหลดไม่สำเร็จ, genitem/crowsale ขาด
และชื่อส่วนประกอบ interface บางตัวหาไม่พบ
ไม่พบ Filter XML failure ใน log นี้ แต่ยังไม่ถือว่าการทดสอบ Emulator ผ่านครบ

ยังไม่ได้ทดสอบ Game.exe และ server EXE ทั้งสี่จนจบ
ไม่มีโปรแกรมใดได้รับสถานะผ่าน ไม่มีไฟล์ถูกลบหรือแก้ EXE ในการทดสอบครั้งนี้
รายละเอียดและรายการไฟล์ที่ยังไม่ได้ทดสอบอยู่ใน runtime-startup.json
'''
(output / 'ผลทดสอบ.txt').write_text(text, encoding='utf-8-sig')
print(json.dumps({'report': str(output), 'started': len(attempts), 'passed': 0,
                  'untested': len(report['untested']), 'complete': False}, ensure_ascii=False))
