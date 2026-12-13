"""Preserve root files; package legacy and current x86 tools with isolated DLLs."""
from pathlib import Path
from datetime import datetime
import hashlib,importlib.util,json,shutil,subprocess
root=Path(__file__).resolve().parents[1]
client=Path(r'D:\srcgs\Client EP9')
supplied=Path(r'D:\srcgs\GS Client\GS Client')
spec=importlib.util.spec_from_file_location('pe',root/'Tools/Audit-GSDirectXExecutables.py')
pe=importlib.util.module_from_spec(spec);spec.loader.exec_module(pe)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
legacy=client/'Tools_x86/Legacy'
modern=client/'Tools_x86/VS2026'
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-isolated-tools')
backup.mkdir(parents=True)
names=['CharEdit','EffectTool','GenItemTool','ItemEdit','launcher','MobNpcEdit','NpcAction','QuestEdit','SkillEdit','WorldEdit']
originals={str(p):sha(p) for p in client.glob('*.exe')}
originals.update({str(p):sha(p) for p in client.glob('*.dll')})
rows=[]
def copy(src,dst,category):
    dst.parent.mkdir(parents=True,exist_ok=True)
    if dst.exists() and sha(dst)!=sha(src):
        saved=backup/dst.relative_to(client);saved.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(dst,saved)
    if not dst.exists() or sha(dst)!=sha(src):shutil.copy2(src,dst)
    rows.append({'source':str(src),'destination':str(dst),'sha256':sha(dst),'category':category})
for name in names:
    source=client/(name+'.exe')
    if pe.pe_info(source)['machine']!='0x14c':raise SystemExit('Legacy tool is not x86: '+name)
    copy(source,legacy/source.name,'original_tool')
for source in (root/'_Bin/x86/Release').glob('*.exe'):
    if pe.pe_info(source)['machine']!='0x14c':raise SystemExit('Current tool is not x86')
    copy(source,modern/source.name,'current_tool')
# These are original supplied runtime binaries, not recompiled substitutes.
for source in supplied.glob('*.dll'):
    if pe.pe_info(source)['machine']=='0x14c':copy(source,legacy/source.name,'supplied_legacy_runtime')
for source in client.glob('*.dll'):
    if not (legacy/source.name).exists() and pe.pe_info(source)['machine']=='0x14c':
        copy(source,legacy/source.name,'existing_legacy_runtime')
for source in (root/'_Bin/x86/Release').glob('*.dll'):
    if source.name.lower()=='bugtrap-x64.dll':continue
    if pe.pe_info(source)['machine']!='0x14c':raise SystemExit('Wrong current runtime architecture')
    copy(source,modern/source.name,'current_runtime')
for name in ['mfc140.dll','MSVCP140.dll','VCRUNTIME140.dll','VCOMP140.dll','concrt140.dll',
             'msvcp140_1.dll','msvcp140_2.dll','msvcp140_atomic_wait.dll','msvcp140_codecvt_ids.dll']:
    source=Path(r'C:\Windows\SysWOW64')/name
    if pe.pe_info(source)['machine']!='0x14c':raise SystemExit('Wrong Microsoft runtime architecture')
    copy(source,modern/name,'installed_microsoft_x86_runtime')
for folder in [legacy,modern]:
    for name in ['d3dxof.dll','d3dx9_26.dll']:
        source=Path(r'C:\Windows\SysWOW64')/name
        assert pe.pe_info(source)['machine']=='0x14c'
        copy(source,folder/name,'installed_directx_x86_runtime')
    # Keep configuration private. Existing edits are not overwritten on reruns.
    for source in client.iterdir():
        if source.is_file() and source.suffix.lower() in {'.luc','.lua','.ini','.xml','.cfg','.manifest'}:
            if not (folder/source.name).exists():copy(source,folder/source.name,'initial_configuration')
    # Share original game assets without copying or modifying their contents.
    for name in ['Data','Textures','Sounds','avital']:
        target=client/name;link=folder/name
        if not target.is_dir():continue
        if link.exists():
            if link.resolve()!=target.resolve():raise SystemExit('Unexpected asset directory: '+str(link))
            continue
        command='New-Item -ItemType Junction -Path '+"'"+str(link).replace("'","''")+"'"+' -Target '+"'"+str(target).replace("'","''")+"'"+' | Out-Null'
        subprocess.run(['powershell','-NoProfile','-Command',command],check=True,capture_output=True)
    (folder/'log').mkdir(exist_ok=True)
assert all(sha(Path(p))==h for p,h in originals.items())
report={'updated_at':datetime.now().isoformat(),'legacy':str(legacy),'current':str(modern),
        'backup':str(backup),'files':rows,'root_exe_and_dll_unchanged':True,
        'root_preimages':originals,'current_missing_sdk':'LibXL 3.9.2 x86 DLL',
        'legacy_tools_are_new_builds':False,'applications_executed':False,'original_files_deleted':False}
(root/'Tools/isolated-tools-deployment.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
doc='''เครื่องมือ x86 แยกจากเกม x64

Client EP9\\Tools_x86\\Legacy: เครื่องมือเดิมพร้อม DLL x86 ใช้ชั่วคราว
ชุดนี้เป็น EXE เดิม ไม่ใช่ผลบิลด์ใหม่ ต้องเปิดจากโฟลเดอร์นี้เพื่อหลีกเลี่ยง DLL x64 ใน Client root

Client EP9\\Tools_x86\\VS2026: เครื่องมือ 11 ตัวที่บิลด์ใหม่ด้วย VS2026
ชุดนี้ยังขาด libxl.dll x86 รุ่น 3.9.2 ให้ตรงกับ SDK จึงยังไม่พร้อมเปิดใช้
ห้ามนำ libxl.dll รุ่น 3.3.1 จาก Legacy มาใส่ใน VS2026 เพราะ C++ interface ไม่ตรงรุ่น

Data, Textures, Sounds, avital ใช้ junction ไปยังข้อมูลเดิมใน Client EP9
การ Save จากเครื่องมืออาจแก้ข้อมูลเกมจริง ควรใช้ Save As เป็นไฟล์สำเนาเมื่อต้องการทดสอบ
config ของแต่ละโฟลเดอร์คัดลอกครั้งแรกและแยกจาก config ใน Client root
โปรแกรมหลักทั้ง 6 และ DLL ใน Client root ไม่มีการเปลี่ยนจากการจัดชุดนี้
ยังไม่ได้ยืนยันการเปิดเครื่องมือจนจบ ไม่มีไฟล์ถูกลบ
'''
(client/'Tools_x86/อ่านก่อนใช้งาน.txt').write_text(doc,encoding='utf-8-sig')
print('Packaged legacy tools:',len(names),'current tools:',len(list(modern.glob('*.exe'))))
print('Original client root EXE/DLL unchanged. Missing current SDK: LibXL 3.9.2 x86.')
