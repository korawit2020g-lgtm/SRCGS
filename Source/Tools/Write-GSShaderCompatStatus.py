from pathlib import Path
from datetime import datetime
import hashlib,json
root=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def read(name):return json.loads((root/'Tools'/name).read_text(encoding='utf-8'))
origin=read('shader-compile-compat-origin.json')
tests=read('shader-compatibility-verification.json')
deployment=read('shader-compatibility-deployment.json')
core=read('core-x64-status.json');available=read('available-x64-status.json')
assert core['all_six_build_success'] and available['build_succeeded']
assert deployment['complete']
assert tests['compatibility_passed']==len(tests['files'])
for row in origin['files']:
    assert sha(Path(row['path']))==row['after_sha256']
    assert sha(Path(row['backup']))==row['before_sha256']
for row in tests['files']:assert sha(Path(row['path']))==row['sha256']
for row in deployment['files']:
    assert sha(Path(row['source']))==row['sha256']==sha(Path(row['destination']))
assert sha(Path(r'D:\srcgs\Client EP9\D3DX9_43.dll'))==tests['runtime_sha256']
status={'updated_at':datetime.now().isoformat(),'issue':'X3539: ps_1_x is no longer supported',
        'fix':'GS_D3DXEffectFlags adds /Gec (bit 12) only for native x64 effect creation.',
        'patched_files':len(origin['files']),'patched_calls':sum(r['calls'] for r in origin['files']),
        'header_sha256':sha(root/'EngineLib/DxCommon9/ShaderCompileCompat.h'),
        'offline_effects_tested':len(tests['files']),'baseline_passed':tests['baseline_passed'],
        'compatibility_passed':tests['compatibility_passed'],'shader_assets_changed':False,
        'core_builds_passed':len(core['required_executables']),
        'available_projects_built':available['completed_selected_projects'],
        'client_executables_deployed':len(deployment['files']),
        'full_runtime_verified':False,
        'runtime_limitation':'Computer Use window capture failed; no complete GPU/startup test.',
        'source_backup':origin['backup'],'deployment_backup':deployment['backup'],
        'reference_review':'srcep9 uses D3DX9_43; its EngineLib does not add this /Gec flag.',
        'documentation':'https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxshader-flags'}
(root/'Tools/shader-compatibility-status.json').write_text(json.dumps(status,indent=2),encoding='utf-8')
doc=f'''แก้ shader error X3539 สำหรับ Visual Studio 2026 x64

สาเหตุ: D3DX9_43 ใช้ HLSL compiler ใหม่ แต่ effect เดิมยังระบุ ps_1_x
แก้: เพิ่ม /Gec ที่จุดสร้าง effect ของ EngineLib ให้คอมไพล์เป็น ps_2_0
รักษา flags อื่นไว้ และใช้ flags เดิมสำหรับ x86
อ้างอิง: {status['documentation']}

แก้ {status['patched_files']} ไฟล์ / {status['patched_calls']} จุด
ทดสอบ offline กับ D3DX9_43.dll ตัวเดียวกับ Client EP9:
ก่อนแก้ผ่าน {tests['baseline_passed']}/{len(tests['files'])}
หลังแก้ผ่าน {tests['compatibility_passed']}/{len(tests['files'])}
ไม่มีการแก้ไฟล์ shader .fx

บิลด์ EXE หลัก x64 ผ่าน {status['core_builds_passed']}/6
บิลด์โปรไฟล์ Available ผ่าน {status['available_projects_built']} โปรเจกต์
นำ EXE x64 {status['client_executables_deployed']} ไฟล์ไปไว้ใน D:\\srcgs\\Client EP9 แล้ว
สำรองซอร์ส: {origin['backup']}
สำรอง EXE ฝั่ง Client: {deployment['backup']}
ไม่มีการลบไฟล์

ผลนี้ยืนยันการคอมไพล์ effect, build และ hash ของ EXE ที่นำไปใช้
ยังไม่ยืนยันการเปิดโปรแกรมจนจบหรือการแสดงผล GPU เพราะ Computer Use จับหน้าต่างไม่ได้
ข้อมูล random-option/genitem/crowsale และ interface ที่หาไม่พบใน log ก่อนหน้ายังเป็นงานแยก
รายละเอียด: Source\\Tools\\shader-compatibility-status.json
'''
(root/'SHADER_X64_FIX.txt').write_text(doc,encoding='utf-8-sig')
print(json.dumps(status,ensure_ascii=False))
