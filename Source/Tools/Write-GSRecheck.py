"""Record the final local x64 correctness recheck without running applications."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import struct

root = Path(__file__).resolve().parents[1]
stamp = datetime.now().isoformat()
history = root / 'Tools/Backups/20261004-correctness-recheck'

def write_preserving(path, text):
    if path.exists():
        history.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, history / (datetime.now().strftime('%H%M%S-%f-') + path.name))
    path.write_text(text, encoding='utf-8')

validation = json.loads((root / 'Tools/conversion-validation.json').read_text(encoding='utf-8'))
status = json.loads((root / 'Tools/migration-status.json').read_text(encoding='utf-8'))
full = next(r for r in status['builds'] if r['target'] == 'Build' and r['configuration'] == 'Release|x64')
if not full['contains_failed_builds'] and not full['succeeded']:
    raise SystemExit('Full solution build has not finished')
patches = []
for revision in (44, 45):
    manifest = root / f'Tools/Backups/20261004-compiler-compatibility-r{revision}/manifest.json'
    for row in json.loads(manifest.read_text(encoding='utf-8')):
        if hashlib.sha256((root / row['backup']).read_bytes()).hexdigest() != row['before']:
            raise SystemExit('Original source backup verification failed')
        if hashlib.sha256((root / row['file']).read_bytes()).hexdigest() != row['after']:
            raise SystemExit('Current pointer fix verification failed')
        patches.append(row)
executables = []
for path in sorted((root / '_Bin/x64/Release').iterdir()):
    if path.suffix.lower() not in {'.exe', '.dll', '.ocx'}:
        continue
    data = path.read_bytes()
    if data[:2] != b'MZ':
        raise SystemExit('Unexpected executable format: ' + str(path))
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    if data[pe:pe+4] != b'PE\0\0':
        raise SystemExit('Invalid PE header: ' + str(path))
    machine = struct.unpack_from('<H', data, pe + 4)[0]
    if machine != 0x8664:
        raise SystemExit('Non-x64 binary in native Release folder: ' + str(path))
    executables.append({'path': str(path), 'machine': hex(machine),
                        'sha256': hashlib.sha256(data).hexdigest(), 'runtime_verified': False})
write_preserving(root / 'Tools/native-executable-verification.json', json.dumps(executables, indent=2))
sdk = json.loads((root / 'Tools/vendor-sdk-reference-recheck.json').read_text(encoding='utf-8'))
if not all(set(row['machines']) == {'0x14c'} for row in sdk):
    raise SystemExit('Vendor SDK candidate architecture classification changed')
build_text = Path(full['log']).read_text(encoding='utf-8-sig', errors='replace')
directinput_warnings = list(dict.fromkeys(re.sub(r'^\s*\d+>', '', line).strip()
    for line in build_text.splitlines() if 'warning LNK4078' in line))
sdk_library = Path(r'C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\um\x64\dinput8.lib')
report = {
    'checked_at': stamp, 'configuration': 'Release|x64',
    'pointer_fixes': patches,
    'checks': [
        'SoundTouch FIFO and stretch retain full pointer width and 16-byte alignment; native integer processing was compiled.',
        'Optional MMX/SSE pointer alignment is corrected in source. Existing MSVC x64 settings disable these SIMD paths; their function bodies were not compiled.',
        'FileSystem list stores SFileHandle pointers as DWORD_PTR.',
        'NpcAction selection uses the MFC POSITION iterator and preserves one-based dialogue indices.',
        'BugTrap MAPI window arguments match installed Windows SDK ULONG_PTR signatures.',
        'Original pointer-fix files and all migration patch backup hashes were verified.',
    ],
    'metadata_failures': validation['metadata_failures'],
    'active_release_inputs_missing': validation['active_missing_release_files'],
    'full_build': full,
    'release_binary_count': len(executables),
    'additional_vendor_sdk_candidates_checked': len(sdk),
    'solution_sha256': hashlib.sha256((root / 'Smtm_2026_x64.sln').read_bytes()).hexdigest(),
    'runtime_verified': False,
    'directinput': {
        'library': str(sdk_library),
        'sha256': hashlib.sha256(sdk_library.read_bytes()).hexdigest(),
        'legacy_library_retained': True,
        'remaining_LNK4078_warnings': directinput_warnings,
        'targeted_build': str(root / 'Tools/build-SoundSourceManager-Release-x64.log'),
    },
    'remaining': ['Matching LibXL 3.9.0 x64', 'Matching NPGameLib/AHClientInterface x64 and headers',
                  'Matching VTC launcher x64 implementation', 'Consistent GFx package for auxiliary source builds',
                  'Debug/ReleaseD and application runtime verification'],
}
write_preserving(root / 'Tools/x64-correctness-recheck.json', json.dumps(report, ensure_ascii=False, indent=2))
text = f'''ผลรีเช็ค Visual Studio 2026 x64 — {stamp}

แก้เพิ่มเติม 7 ไฟล์และสำรองไฟล์ก่อนแก้ครบ:
- SoundTouch: จัดแนว buffer ด้วย uintptr_t เพื่อไม่ให้ address ถูกตัดเหลือ 32 บิต
- FileSystem: เก็บ pointer ของไฟล์ด้วย DWORD_PTR
- NpcAction: อ่านรายการที่เลือกผ่าน POSITION/GetNextSelectedItem และคง index แบบเริ่มที่ 1
- BugTrap: ส่ง HWND ให้ MAPI ด้วย ULONG_PTR ตาม Windows SDK
- แก้ซอร์สทางเลือก MMX/SSE ด้วย แต่ configuration x64 เดิมปิด SIMD จึงยังไม่ได้คอมไพล์ body ของทางเลือกนี้

ผลตรวจ Release | x64:
- ข้อผิดพลาด metadata: {len(validation['metadata_failures'])}
- input ที่ใช้งานจริงและหาไม่พบ: {len(validation['active_missing_release_files'])}
- ไฟล์ EXE/DLL/OCX ในโฟลเดอร์ native Release ผ่านการตรวจ PE x64: {len(executables)}
- compiler/MSBuild errors: {full['non_link_error_diagnostics']}
- diagnostic errors ทั้งหมด: {full['distinct_error_diagnostics']}
- DirectInput ใช้ dinput8.lib x64 จาก Windows SDK; เก็บไลบรารีเดิมไว้ครบ
- คำเตือน LNK4078 ที่ยังเหลือ: {len(directinput_warnings)}

ยังบิลด์ทั้ง solution ไม่ผ่าน เพราะ 13 โปรเจกต์ต้องใช้ SDK x64 ที่ตรงรุ่น:
LibXL 3.9.0, NPGameLib/AHClientInterface พร้อม headers และ VTC launcher
ไฟล์ SDK ที่ค้นพบเพิ่มเติมในไดรฟ์ E/F และ Downloads/Desktop จำนวน {len(sdk)} ไฟล์ เป็น x86 ทั้งหมด
รายชื่อโปรเจกต์และ symbol ที่ค้าง: LINK_DEPENDENCIES_x64.txt

ไฟล์ก่อนแก้: Source\\Tools\\Backups\\20261004-compiler-compatibility-r44 และ r45
หลักฐาน source/backup hashes และ build: Source\\Tools\\x64-correctness-recheck.json
หลักฐาน PE/SHA256: Source\\Tools\\native-executable-verification.json
log ล่าสุด: Source\\Tools\\build-Build-Release-x64.log
ยังไม่ได้รันเกม/เซิร์ฟเวอร์เพื่อทดสอบ runtime และยังไม่ได้ยืนยัน Debug/ReleaseD
'''
write_preserving(root.parent / 'X64_RECHECK_RESULT.txt', text)
print(f'Recheck recorded: {len(patches)} patched files; {len(executables)} native binaries; '
      f'{full["non_link_error_diagnostics"]} non-link errors; {full["distinct_error_diagnostics"]} total diagnostics.')
