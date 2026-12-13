GS Cache Control — เครื่องมือเดียวสำหรับ Cache7105 และ Cache7106

เปิด / หยุดทั้งสอง Cache จากหน้าต่างเดียว แต่ยังแยกโปรเซสและ config ตามหน้าที่
Cache7105 = Cache ปกติ (SERVER_TYPE=6, SERVICE_PORT=7105)
Cache7106 = Integration Cache (SERVER_TYPE=10, SERVICE_PORT=7106)
ไม่รวมข้อมูล SQL / ไม่เปลี่ยน config / ไม่เปลี่ยน Data / ไม่เปิด Field หรือ Agent แทน

การติดตั้งบนเครื่องเซิร์ฟเวอร์จริง
1. ชุดเซิร์ฟเวอร์ต้องมี Cache7105 และ Cache7106 พร้อม cfg, DLL, Data เดิม
   เป็นสองโฟลเดอร์ข้างกันอยู่แล้ว เช่น C:\Ranrebirth-reborn\Cache7105 และ Cache7106
   Data อาจเป็น junction ไปยัง Data ของเซิร์ฟเวอร์ แต่ cfg ต้องแยกกัน
2. หยุดและปิด Cache ทั้งสองตัวกับ CacheControl ถ้าเปิดอยู่
   วางแพ็กนี้แยกจากชุดเซิร์ฟเวอร์ ไม่ต้องแทนที่ไฟล์หรือคัดลอก cfg เอง
3. เปิด PowerShell แล้วรัน (ปรับตำแหน่งแพ็กให้ตรงของคุณ):
   & 'C:\GSFix\GSCacheControl\Install-CacheControl.ps1' -ServerRoot 'C:\Ranrebirth-reborn' -CheckOnly
   ถ้าตรวจผ่าน ให้รันคำสั่งเดิมโดยเอา -CheckOnly ออก
   หากเป็นไฟล์ดาวน์โหลดและถูก Windows บล็อก ให้ Properties > Unblock เฉพาะสคริปต์นี้
4. สคริปต์สำรอง EXE เดิมใน ServerRoot\Backups\CacheControl-วันเวลา
   ติดตั้ง CacheControl.exe ข้างสองโฟลเดอร์ และ CacheServer.exe รุ่นใหม่ในทั้งสองโฟลเดอร์
   ตรวจ SHA256 ก่อน/หลังคัดลอก ไม่บังคับปิดโปรแกรม ไม่เริ่มบริการ ไม่เขียน SQL
   DLL, config, country, param และ Data ของเดิมคงอยู่
5. ถ้าไม่ใช้สคริปต์: สำรองไฟล์เดิม แล้วคัดลอก CacheControl.exe ไปโฟลเดอร์แม่
   คัดลอก Worker\CacheServer.exe ไปทั้ง Cache7105 และ Cache7106 (ไม่ใช้ EXE เก่าร่วม)

วิธีใช้
- เปิด SessionServer และรอ Server Start OK ก่อน
- เปิด CacheControl.exe ใส่ Server folder เช่น C:\Ranrebirth-reborn
  ใส่เป็นโฟลเดอร์แม่ ไม่ใช่พาธ Cache7105 หรือ Cache7106 โดยตรง
- กด 'เปิด Cache ทั้งคู่' เพียงครั้งเดียว
- หน้าต่าง Cache ย่อยจะซ่อนโดยใช้คำสั่ง start cachecontrol
- แต่ละแถวต้องขึ้น 'พร้อมใช้งาน' ทั้งสองแถวก่อนเปิด FieldServer
  สถานะพร้อมต้องพบพอร์ตที่ PID ของ Cache ตัวนั้นเป็นเจ้าของ และ log รอบเดียวกัน
  มี >Server Start OK ไม่ใช่เพียงพบโปรแกรมหรือพอร์ตที่โปรแกรมอื่นใช้อยู่
- กด 'รายละเอียด' เพื่อแสดงหน้าต่าง Cache ย่อยเมื่อจำเป็น เช่น ตรวจ dialog ข้อผิดพลาด
- กด 'เปิด log' เพื่อเปิดโฟลเดอร์ log ของ Cache แถวนั้น
- กด 'หยุด Cache ทั้งคู่' เพื่อเรียก cleanup/หยุดตามปกติและปิด Cache ย่อย
  ต้องคำนึงถึง Field/Agent ที่กำลังใช้งาน Cache ก่อนกดหยุด
- ไม่มี Kill/บังคับปิด/รีสตาร์ตอัตโนมัติ หากหยุดค้างให้เปิดรายละเอียดและตรวจ log
- ปิดตัวควบคุมขณะ Cache ยังรันอยู่: เลือกขอหยุด หรือแสดงหน้าต่าง Cache ทั้งสอง
  แล้วปิดเฉพาะตัวควบคุมเพื่อให้ Cache รันต่อ
- กดเปิดซ้ำไม่เปิดโปรเซสซ้ำ ตรวจพอร์ตชนและตัว Cache เดิมก่อนเริ่ม
- โปรแกรมจำ Server folder ไว้ใน LocalAppData\GSCacheControl\server-root.txt เท่านั้น
- ควรใช้สิทธิ์เดียวกันทั้งตัวควบคุมและ Cache เช่น Run as administrator ทุกตัว

ความเข้ากันได้
- CacheControl.exe x64 ใช้ .NET Framework 4.x (WinForms)
- CacheServer.exe x64 ใช้ DLL ชุดเดิม รายการ dependencies เทียบตัวเดิมไม่เปลี่ยน
- CacheServer ใหม่ยังใช้ตัวอ่าน Lua rb ที่แก้แล้ว
- เปิด CacheServer.exe ตรงตามเดิมยังได้ และจะไม่ซ่อนหน้าต่าง
- ตัวควบคุมรองรับเฉพาะ CacheServer รุ่น protocol GS_CACHE_CONTROL_V1 ในชุดนี้

การย้อนกลับ
หยุด/ปิดทั้งสอง Cache แล้วนำ CacheServer.exe ของแต่ละโฟลเดอร์จาก Backups กลับมา
ตัวควบคุมไม่เปลี่ยน config หรือข้อมูลเกม จึงไม่ต้องย้อนข้อมูล SQL/แผนที่

การตรวจในเครื่องพัฒนา
ทดสอบ preflight, type/port/config ผิด, DTD, พาธไทย/ช่องว่าง/เครื่องหมายคำพูด,
พอร์ต/PID IPv4+IPv6, เปิดซ้ำ, status ไม่พร้อมเมื่อขาด log หรือพอร์ต,
protocol ของหน้าต่างซ่อน, stop อย่างปลอดภัย และโปรแกรมปิดผิดปกติ
ทดสอบด้วย workers จำลองแยกใน Temp ไม่เชื่อม SQL หรือเปิด Cache จริง
ตรวจหน้าต่างขนาดปกติและย่อแล้ว ตรวจ installer แบบ preflight และ backup/copy
ยังต้องทดสอบ Cache จริงบนเครื่องเซิร์ฟเวอร์หลังติดตั้ง

เครื่องมือนี้ไม่ได้แก้บั๊ก FieldServer รอหยุดไม่สิ้นสุด, Agent reconnect loop
หรือ stored procedure / ไฟล์ข้อมูลเกมที่ขาดซึ่งรายงานก่อนหน้านี้
