from pathlib import Path
import shutil,zipfile
root=Path(__file__).resolve().parents[1]
audit=root/'Tools/GraphicsAssetAudit-20261006'
out=root.parents[1]/'CFGEP9/ServerConfigFix-20261005-141816/GraphicsAuditFix-20261006-004611'
report=(audit/'REPORT-TH.md').read_text(encoding='utf8')
old='พบชื่อไฟล์เปิดไม่สำเร็จ 186 ชื่อ โดย 168 ชื่อเป็น animation กลุ่ม _drm_ ที่ Shaper ใช้ พบต้นฉบับของ animation กลุ่มนี้ใน client อ้างอิง srcuf-mobile แล้ว ต้องตรวจ dependency ของ animation และโครงกระดูกก่อนนำมารวม'
new='พบชื่อไฟล์เปิดไม่สำเร็จ 186 ชื่อ โดย 168 ชื่อเป็น animation กลุ่ม _drm_ ที่ Shaper ใช้ พบ CFG และ BIN ของกลุ่มนี้ใน client อ้างอิง srcuf-mobile แล้ว CFG เป็นรุ่น 0x115 ซึ่งซอสนี้รองรับ แต่ไฟล์โครงกระดูก 5 ใน 6 ชื่อของกลุ่ม Shaper มี hash ต่างจาก client อ้างอิง จึงต้องตรวจชื่อกระดูก ลำดับ และท่าเริ่มต้นก่อนนำ animation มารวม ความต่างของ hash เพียงอย่างเดียวยังไม่พิสูจน์ว่าใช้ร่วมกันไม่ได้'
assert old in report
report=report.replace(old,new)
(audit/'REPORT-TH.md').write_text(report,encoding='utf8')
(out/'REPORT-TH.md').write_text(report,encoding='utf8')
for name in ['animation-dependencies.json','animation-skeleton-comparison.json']:
    shutil.copy2(audit/name,out/'Diagnostic'/name)
with zipfile.ZipFile(out.with_suffix('.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    for file in out.rglob('*'):
        if file.is_file():z.write(file,file.relative_to(out))
print('Updated report and package with animation dependency findings')
