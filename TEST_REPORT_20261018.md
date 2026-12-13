# รายงานทดสอบใหม่ทั้งหมด — 2026-10-18

## สรุปผล

- x64 Native SDK: ผ่าน (4 warnings, 0 errors)
- x64 โปรแกรมหลักที่ build ได้: ผ่าน (9,049 warnings, 0 errors)
- x64 Emulator: ผ่านการ build (587 warnings, 0 errors)
- x86 dependencies: ผ่าน (990 warnings, 0 errors)
- x86 tools 11 ตัวเดิม: ผ่านการ build (8,222 warnings, 0 errors)
- x86 Emulator รุ่นแก้ไข: ผ่านการ build (0 errors) และติดตั้งแทนตัวเก่าที่ `D:\\srcgs\\Client EP9\\Emulator.exe`
- x86 tools รวม 12 ตัวจาก build ล่าสุด: ตัวเดิม 11 ตัวเปิด process ได้ครบ และ Emulator ผ่านการเปิด/สั่ง PLAY/โหลดข้อมูลจนหน้าต่างกลับมาตอบสนอง
- Player x64 Game.exe และ dependency chain: ผ่านการตรวจ PE/import จำนวน 14 modules, ไม่พบ DLL ขาดหรือผิด architecture
- RCC 9 archive: ถอดอ่านผ่านครบ 23,012 entries
- Data ทั้งสามตำแหน่งมี 31,075 ไฟล์ ขนาดรวมเท่ากัน และ RCC/GUI ที่ตรวจ hash ตรงกัน
- ไม่พบโฟลเดอร์ FullInstall หรือ Update ใต้ Client_Player_x64 และ Client EP9

## บัคที่ยืนยันแล้ว

### 1. x64 dependency clean build ยังไม่สมบูรณ์

`Build-GS-x64.py --dependencies` ล้มเหลว 83 errors (4,099 warnings) ใน Scaleform GFx ได้แก่ `VertexShaderDesc` ถูกประกาศซ้ำ และชนิด AS3 Video/NetStream บางตัวไม่ถูกประกาศ โปรแกรมหลักยัง build ผ่านเพราะมี prebuilt GFx libraries เดิมอยู่ จึงยังไม่สามารถสร้างทุก dependency ใหม่จากศูนย์ได้

### 2. Emulator x64 เลือกชุดข้อความ `_kr.xml` แต่ Data มีชุด GS/TH

การเปิด x64 Emulator รุ่นล่าสุดอ่าน RCC ได้และผ่านจุด `comment.lua load failed` เดิมแล้ว แต่หยุดด้วยข้อความหาย เช่น `CHARCLASS`, `CHARCOMMENT`, `IN_000_*`, `IN_001_*` และพยายามอ่าน:

- `Data\\GUI\\skillstrtable_kr.xml`
- `Data\\GUI\\crowstrtable_kr.xml`
- `Data\\GUI\\itemstrtable_kr.xml`

Data ปัจจุบันมีไฟล์ base, `_gs.xml` และ `_th.xml` จึงเป็น locale/config mismatch ไม่ใช่ RCC อ่านไม่ได้

### 3. Emulator x86 ตัวเก่าที่ติดตั้งใน Client EP9 แครช — แก้แล้ว

Windows Error Reporting ยืนยันตัวเก่าวันที่ 2026-08-22 แครชใน `ThaiCheck.dll` และอ่าน protected `glogic.rcc` ไม่ผ่าน จนเกิด `comment.lua load failed`, `GLogicData.LoadData Failed` และ `CreateBefore failed`

แก้โดยเพิ่ม Emulator เข้า Win32 tools profile และลิงก์ x86 `LibXL`/`GS_Apex90` ให้ตรงชุด จากนั้น build และติดตั้งตัวใหม่ SHA-256 `B02E9005319A4EC17E6B8938A1A4F678DE46DD31028AF9CC8595BC1BAB3D91A0` ทดสอบเปิดและสั่ง PLAY แล้วโหลดข้อมูลเสร็จ หน้าต่างกลับมาตอบสนอง ไม่มี error dialog และไม่พบข้อความล้มเหลวสามรายการเดิม

### 4. เครื่องมือ x86 ที่หน้า Client EP9 ยังไม่ใช่ build ล่าสุด

เครื่องมือ 11 ตัวใน `D:\\srcgs\\Client EP9` เปิดได้ แต่ hash ไม่ตรงกับ output วันที่ 2026-10-18 ทุกตัว ตัวล่าสุดอยู่ที่ `D:\\srcgs\\SourceGS64bit\\Source\\_Bin\\x86\\Release`

สคริปต์ `Audit-GSIsolatedTools.py` เดิมรายงานผ่านโดยตรวจโฟลเดอร์ `Tools_x86\\Legacy` และ `Tools_x86\\VS2026` ซึ่งไม่มีอยู่แล้วและมี EXE เท่ากับศูนย์ จึงเป็นผลบวกลวง

### 5. Client EP9 root ปะปน x64 EXE กับ runtime x86

หน้า `D:\\srcgs\\Client EP9` มี EXE x64 6 ตัวร่วมกับ EXE/DLL x86 และ x64 EXE เหล่านี้หา `d3dx9_43.dll` ที่ถูก architecture ไม่ได้ โปรแกรมชุด x64 ที่แยกไว้ใน `D:\\srcgs\\Client EP9\\Native_x64` ผ่าน dependency audit จึงควรใช้จากโฟลเดอร์แยกนี้ ไม่ควรใช้สำเนาที่หน้า root

### 6. ค่า RanStatistics/ODBC ยังไม่พร้อม

ตรวจพบ 10 ปัญหา:

- DSN `RanUserGS`, `RanGameGS`, `RanLogGS`, `RanShopGS` ไม่พบในเครื่อง ทั้งใน `db.cfg` และ `db_gs_live.cfg` รวม 8 รายการ
- Log catalog ในสองไฟล์เป็น `RanLog` แต่ server baseline เป็น `RanLogS1` รวม 2 รายการ

GMCharEdit ADO catalog และ hard-coded SQL ที่ตรวจพบตรงกับ baseline

### 7. ไฟล์ GUI XML บางตัวไม่ผ่าน parser มาตรฐาน

พบ 11 ไฟล์ที่ Python XML parser อ่านไม่ได้ เช่น `gameword.xml`, `NpcTalk.xml`, `uiextcfg.xml`, `uiinnercfg03.xml`, `uioutercfg.xml` และบางไฟล์ย่อย โดยไฟล์ทั้งหมดตรงกับต้นฉบับ `C:\\Ranrebirth-reborn\\Data\\Gui` แบบ hash ตรงกัน จึงไม่ใช่ความเสียหายจากการ copy รอบล่าสุด แต่ยังต้องแยกว่าเป็น encoding/รูปแบบ XML แบบ legacy หรือเป็นข้อมูลเสียจริงผ่าน runtime ของเกม

### 8. ชุด Player ยังมีไฟล์สำรอง/ตัวเลือกเก่าปะปน

ใน root ของ `Client_Player_x64` ยังมี `Game.exe.before-itemshop-ui-20261008.bak`, `Game.exe.next`, `Game.zero-price-ready.exe`, `Game-CombatUI.exe` และ GM tools หลายตัว จึงยังไม่ใช่โฟลเดอร์ผู้เล่นที่สะอาดพร้อมทำ installer แม้ dependency ของ `Game.exe` ปัจจุบันจะครบ

## ข้อจำกัดของรอบทดสอบ

- ไม่ได้ login เข้า server จริง จึงยังไม่ยืนยัน gameplay แบบ end-to-end สำหรับเดินคลิก, auto quest, เปลี่ยนแผนที่, รถบัส, กิลด์, ผสมไอเทม และระบบออนไลน์อื่น
- ไม่ได้เริ่ม server ทั้งชุดกับฐานข้อมูลจริง เพราะ DSN ยังไม่พร้อมและการเริ่ม server อาจกระทบ service/ฐานข้อมูลที่ใช้งานอยู่
- Game.exe เริ่ม process ได้และไม่เกิด WER crash ในช่วง smoke test แต่การรันแบบซ่อนหน้าต่างไม่สร้างหน้าต่าง Direct3D ให้ตรวจ UI

## การทำความสะอาดหลังทดสอบ

ลบเฉพาะข้อมูลที่สร้างใหม่และไม่ใช่ source/runtime:

- `D:\\srcgs\\SourceGS64bit\\RuntimeTest`
- `D:\\srcgs\\SourceGS64bit\\Source\\_Obj` (build intermediates ประมาณ 13.79 GB)
- `D:\\srcgs\\SourceGS64bit\\Source\\Tools\\BuildHistory`
- `D:\\srcgs\\SourceGS64bit\\Source\\Tools\\RccCryptoStage`

หลังแก้ Emulator เพิ่มเติม ลบสำเนา `Emulator.exe.pre-20261018.bak`, backup ของ generated project/profile และ `_Obj\\x86\\Release\\Emulator` เมื่อยืนยัน runtime แล้ว ตัว executable ล่าสุดและ build log ยังคงเก็บไว้

เก็บ `_Bin\\x64\\Release`, `_Bin\\x86\\Release`, source, DLL, RCC, Data และ log ผล build ล่าสุดไว้ครบ การลบ `_Obj` กู้คืนด้วยการ build ใหม่ได้

## อัปเดตความเข้ากันได้ Prototype 0x0400

ดำเนินการเมื่อ 2026-10-18 โดยเพิ่มความเข้ากันได้แบบอ่านย้อนหลังโดยไม่เปลี่ยนรูปแบบเขียนหลักของ GS:

- `item.isf`, `skill.ssf` และ `crow.mnsf` ที่มี manager file version `0x0400` อ่านแบบ plaintext body ตามรูปแบบ Prototype
- String table encrypted version 5 อ่านได้ด้วยกุญแจ Prototype; version 1-4 เดิมยังอ่านได้
- การ Save จากเครื่องมือยังเขียนเป็น GS manager version `0x0200` และ String table version 4 เพื่อไม่ทำให้ไฟล์ใหม่ตัดขาดจาก runtime GS เดิม
- raw RNXE ยังต้องถอด outer wrapper ก่อนด้วย `D:\srcgs\Tools\RNXEDecrypt\rnxe-decrypt.js`; หลังถอดแล้ว runtime และ editor อ่านรูปแบบ Prototype ภายในได้โดยตรง

### ผลทดสอบข้อมูลจริง

- ถอดข้อมูล `C:\RanPrototype\data` สำเร็จ 43,024 ไฟล์: RNXE 42,849 ไฟล์, plaintext 175 ไฟล์, ล้มเหลว 0 ไฟล์
- ทดสอบ `item.isf`, `ItemStrTable.txt`, `skill.ssf`, `SkillStrTable.txt`, `crow.mnsf`, `CrowStrTable.txt` จาก Prototype ใน runtime แยก
- Emulator โหลดถึง `[Gaea Server] Start Succeeded` และหน้าต่างกลับมาตอบสนอง
- ไม่พบ unsupported version, StringTable version หรือ decrypt error
- ข้อความหา random-option/asset บางรายการไม่พบเกิดจากนำมาทดสอบเฉพาะ 6 ไฟล์โดยไม่ได้ย้าย dependency ของชุด Prototype ทั้งหมด ไม่ใช่ข้อผิดพลาดของตัวอ่าน 0x0400

### ผลบิลด์และติดตั้ง

- x86 ผ่าน: `Emulator.exe`, `ItemEdit.exe`, `SkillEdit.exe`, `MobNpcEdit.exe`, `FileCrypt.exe`, `CryptionRCC.exe`
- x64 ผ่าน: `Game.exe`, `AgentServer.exe`, `FieldServer.exe`, `CacheServer.exe`, `LoginServer.exe`, `SessionServer.exe`
- ตรวจ PE architecture ถูกต้องทุกตัว และตรวจ SHA-256 หลังคัดลอกตรงกับ output ทุกไฟล์
- ติดตั้ง x86 tools ที่ `D:\srcgs\Client EP9`; ชุด x64 server/Game แยกไว้ที่ `D:\srcgs\Client EP9\Native_x64` เพื่อไม่ให้ DLL คนละ architecture ชนกัน
- ติดตั้ง x64 `Game.exe` ที่ `D:\srcgs\Client_Player_x64`

หมายเหตุ: ข้อ 4 เดิมเรื่องเครื่องมือหน้า Client EP9 ไม่ใช่ build ล่าสุดได้รับการแก้แล้วในอัปเดตนี้ ส่วนการใช้ข้อมูล Prototype เต็มชุดต้องย้ายไฟล์อ้างอิงและ asset ที่สัมพันธ์กันเป็นชุด ห้ามนำเฉพาะ manager file ไปทับ production โดยลำพัง

## แก้ Editor Crows / Item record Prototype — 2026-10-18 10:40

### สาเหตุและไฟล์ข้อมูล

- ไฟล์จริง 6 ตัวใน `D:\srcgs\Client EP9\Data\Glogic` ยังมี outer wrapper `RNXE` แม้ตัวอ่านภายในรองรับ Prototype แล้ว จึงทำให้ `CrowStrTable.txt` เปิดไม่ได้และขึ้น `Editor Crows data load failed`.
- แทนที่ทั้งชุดด้วยผลถอดจาก `D:\srcgs\Tools\RNXEDecrypt\staging\RanPrototypeData\glogic`: `item.isf`, `ItemStrTable.txt`, `skill.ssf`, `SkillStrTable.txt`, `crow.mnsf`, `CrowStrTable.txt`.
- ทดสอบ `MobNpcEdit.exe` หลังแทนไฟล์: process ตอบสนองและไม่พบ crow/string/load error.

### ความเข้ากันได้ Item Prototype

- เพิ่มการอ่าน outer item record `0x0200` โดยยอมรับเฉพาะเวอร์ชันนี้ ไม่เปิดรับ future version แบบกว้าง.
- เพิ่มตัวแปลง `SBASIC 0x0200-0x0203`, `SSUIT 0x0200` และ `SGENERATE 0x0200/0x0400` แบบอ่านตาม wire layout แล้วแมปเข้า GS runtime; ฟิลด์เฉพาะ GS ยังคงค่า constructor ที่ปลอดภัย.
- ทดสอบ ItemEdit กับ `item.isf` จริง 25,638 records: เปิดสำเร็จ, process ตอบสนอง, ไม่พบ `Version mismatch`, `unknown data version` หรือ `Items data load failed`.
- error ที่ยังเหลือใน smoke log คือ `club_nomark.bmp` และ `Data\Effect\effect.lua` ซึ่งเป็น asset แยกและไม่เกี่ยวกับตัวอ่าน Item/Crow.

### Build และตำแหน่งติดตั้งล่าสุด

- x86: `D:\srcgs\Client EP9\ItemEdit.exe` SHA-256 `3691223A663E1AD97C5049ACB70433AC8CDAE6B20122C79362A035DF2AF5C330`.
- x64 Game: `D:\srcgs\Client EP9\Native_x64\Game.exe` และ `D:\srcgs\Client_Player_x64\Game.exe`.
- x64 Servers: `D:\srcgs\Client EP9\Native_x64\AgentServer.exe`, `FieldServer.exe`, `CacheServer.exe`, `LoginServer.exe`, `SessionServer.exe`.
- build ผ่านทุก target ข้างต้น; ตรวจ PE แล้ว ItemEdit เป็น x86 และ Game/Server ทั้งหมดเป็น x64.

## Item Prototype → GS native final conversion — 2026-10-18 11:27

- ยืนยัน decoded Prototype ต้นฉบับ `item.isf` manager `0x0400` จำนวน 25,638 records, SHA-256 `8F06EFB75ACF34CCAB6BDC3346EBA94023CE2F04D18D04D9BF597A265048F355`.
- แก้ wire mapping ของ `SBASIC 0x0203` และ `SSUIT 0x0200`; ส่วนขยาย Prototype `tag 100–104` ไม่มี destination field ใน GS จึงถูกข้ามเฉพาะตอน import.
- เพิ่ม one-time conversion เมื่อพบ manager `0x0400`: โหลดข้อมูลร่วมทั้งหมด แล้ว Save เป็น GS manager `0x0200` ผ่าน sibling temp + atomic replace. ปิด read stream ก่อน replace และไม่เขียน runtime rebirth card ลง catalog.
- ไฟล์ GS native ที่ได้มี 25,638 records, ขนาด 34,378,454 bytes, SHA-256 `656E4F133E7EB24740764030CF41DE15CE4192C4309083303D7247F4B147C02C`.
- เปิด ItemEdit รอบแรกเพื่อ Convert สำเร็จ แล้วปิด/เปิดรอบที่สองเพื่อ Reload สำเร็จ: หน้าต่าง `EditorItem GS - UF Layout` ตอบสนองและ log ระบุ `Editor data Items loaded in 1515 ms`; ไม่มี version/read/collision error.
- ติดตั้งไฟล์เดียวกันที่ `D:\srcgs\Client EP9\Data\Glogic\item.isf` และ `D:\srcgs\Client_Player_x64\Data\Glogic\item.isf` โดย hash ตรงกัน.
- ItemEdit x86 ล่าสุดติดตั้งที่ `D:\srcgs\Client EP9\ItemEdit.exe`, SHA-256 `096564FB7EFBC7CCDBBC2E588D3EF94AE6D4DB5E74902CEFA8D9BE5DDCE6B0D5`.
- เก็บ decoded Prototype ต้นฉบับหนึ่งชุดที่ `D:\srcgs\Tools\RNXEDecrypt\staging\RanPrototypeData\glogic\item.isf`; ไม่พบ atomic temp ค้างหลังทดสอบ.
- log ที่ยังเหลือเป็น random-option `.bin` บางชื่อไม่มีใน GS Data; ไม่ใช่ข้อผิดพลาดของ `item.isf` และต้องนำ dependency จาก Prototype มาแปลง/ติดตั้งเป็นงานถัดไป.

## Prototype dependency + GlogicServer verification — 2026-10-18 13:06

### ข้อมูล Prototype ที่แปลงและติดตั้งเพิ่ม

- แปลง `skill.ssf` และ `crow.mnsf` จาก Prototype `0x0400` เป็น GS native แล้วติดตั้งให้ `Client EP9` และ `Client_Player_x64`; hash ของแต่ละไฟล์ตรงกันทั้งสองชุด.
- ติดตั้ง dependency ของ Crow แบบเป็นชุด: `.genitem` 408 ไฟล์, `.crowsale` 176 ไฟล์ และ `.cshop` 2 ไฟล์ รวม 586 ไฟล์ต่อ Client; ตรวจ hash หลังเขียนแล้ว mismatch 0.
- ติดตั้ง Character data ที่ผ่านการทดสอบ: `.charset` 176 ไฟล์ และ `.classconst` 20 ไฟล์. ไม่ใช้ `default.charclass` ของ Prototype เพราะจะลดค่า `dwMAX_CLUBRANK` และตัดข้อมูลระบบ GS เดิม; คืน GS native file เดิมให้ทั้งสอง Client แล้ว.
- ติดตั้ง `ItemMix.ims` และ `taxistation.tsf` จาก Prototype ให้ทั้งสอง Client พร้อมทดสอบผ่าน runtime Emulator.
- เพิ่มเฉพาะไฟล์ Glogic ที่ GS ยังไม่มี 12 ไฟล์ เช่น `BattlePassConfig.ini`, `Reborn.ini`, `VIPConfig.ini`, `pointshop.lua` และ control scripts; ไม่เขียนทับค่า custom เดิม.
- ไม่คัดลอกหรือใช้ `Prototype\Data\Gui` โดยตรงทุกกรณี.

### Data\GlogicServer

- Prototype ไม่มีโฟลเดอร์ `Data\GlogicServer` จึงไม่มีข้อมูลต้นทางสำหรับนำมาทับ. คงชุด GS server-only เดิมไว้.
- `D:\srcgs\Client EP9\Data\GlogicServer` และ `D:\srcgs\Client_Player_x64\Data\GlogicServer` ตรงกัน 188 ไฟล์; missing 0, extra 0, different 0.
- แตก `glogicserver.rcc`, repack และแตกกลับเพื่อตรวจ readback: 865 entries, missing 0, extra 0, hash different 0. ไม่เปลี่ยน production RCC เพราะเนื้อหาเดิมสมบูรณ์และไม่มี server data ใหม่.

### Build / runtime smoke test

- Build Release x64 ผ่าน: `Game`, `AgentServer`, `FieldServer`, `CacheServer`, `LoginServer`, `SessionServer`, `Emulator`; errors 0.
- ติดตั้ง `Game.exe` ล่าสุดที่ `D:\srcgs\Client_Player_x64\Game.exe`.
- เนื่องจาก root ของ `Client EP9` เป็น runtime x86 สำหรับ Editor จึงติดตั้งชุด x64 หลักที่ `D:\srcgs\Client EP9\Native_x64` พร้อม DLL x64 เพื่อไม่ให้ `d3dx9_43.dll`/TBB ชน architecture.
- เปิด `D:\srcgs\Client EP9\Native_x64\Emulator.exe` สำเร็จ; หน้าต่างตอบสนองและไม่พบ `file read`, `unknown version`, Crow/Skill/ItemMix/Taxi/GlogicServer load failure.
- คืน `D:\srcgs\Client EP9\Emulator.exe` เป็น x86 build ล่าสุดและเปิดทดสอบซ้ำสำเร็จ; status `Ready` และไม่พบ data/version/read failure.
- ลบสำเนา x64 ที่ซ้ำและเปิดไม่ได้ออกจาก root `Client EP9`; canonical x64 executable อยู่ใน `Native_x64` เท่านั้น ส่วน Player ใช้ `D:\srcgs\Client_Player_x64\Game.exe`.
- ติดตั้ง `Textures\club\club_nomark.bmp` ที่ถอดสำเร็จให้ทั้งสอง Client แก้ missing asset ที่เคยพบใน Editor log; SHA-256 ตรงกัน.
- ติดตั้ง `Data\Effect\effect.lua` พร้อม `.egp` ที่อ้างอิง 3 ไฟล์จาก Prototype ให้ทั้งสอง Client. เปิด ItemEdit ทดสอบใหม่แล้ว `Editor data Items loaded in 1828 ms`, problem count 0.
- นำ asset Prototype ที่ GS ยังไม่มีเข้าแบบ missing-only จาก `Animation`, `Effect`, `Materials`, `Object`, `Piece`, `Shaders`, `Skeleton`, `Skin`, `SkinObject` รวม 14,053 ไฟล์ / 563,320,521 bytes ต่อ Client; ไม่ overwrite ไฟล์ GS เดิม.
- ตรวจ source-relative asset 40,437 paths ระหว่าง `Client EP9` กับ `Client_Player_x64`: missing 0, length mismatch 0, SHA-256 mismatch 0. `VisualMaterial` ไม่มีไฟล์ขาดจึงไม่ได้เขียนเพิ่ม.
- Smoke test หลังเพิ่ม asset: ItemEdit โหลด Items ใน 1782 ms, problem count 0; Emulator เปิดถึงสถานะ `Ready` และไม่พบ data/file/version error (เหลือเฉพาะ ADO warning เดิมของโหมด Emulator).
- log มี `GLGaeaServer::AddGameAdoJob m_pAdoMan NULL class CProvideRewardInitializeAction` หนึ่งรายการ ซึ่งเป็นข้อจำกัดของ Emulator ที่ไม่ได้ต่อ ADO ไม่ใช่ความเสียหายของ Data.

### Cleanup หลังยืนยันผล

- ลบ rollback ชั่วคราวของ Prototype dependency, plaintext comparison, `glogicserver` extract/repack/readback และ pre-conversion test files ออกจาก `D:\srcgs\Tools\RNXEDecrypt\work` แล้ว.
- คงไว้เฉพาะ source, staging Prototype ที่ใช้แปลงรอบถัดไป, GS native Data ที่ติดตั้งจริง, executable ล่าสุด และ test log.

## Prototype Map / Quest / Level import — 2026-10-18 13:49

### ข้อมูลที่เพิ่ม

- ติดตั้ง asset `Data\Map` ที่ GS ยังไม่มีแบบ missing-only 212 ไฟล์ต่อ Client โดยไม่เขียนทับ Map เดิม.
- ติดตั้ง Level ใหม่ 5 ไฟล์และลงทะเบียน Map ID `47`, `336`, `337`, `338`, `339` ใน `mapslist.lua`/`mapslist.luc`; map node รวมเพิ่มจาก 189 เป็น 194.
- ติดตั้ง Quest ใหม่ 28 ไฟล์ และเพิ่มรายการที่ขาดจาก Prototype ใน `quest.lst` 30 รายการ (รวม `A0022_s.qst` และ `A0022_h.qst` ซึ่งไฟล์มีอยู่เดิม); quest list รวม 956 รายการ.
- Level สนามบิน 4 ไฟล์ที่เป็น plaintext Prototype outer version `0x0400` ถูกแปลงเป็น GS encrypted Level version `0x0200`; decoded payload เป็น `SLEVEL_HEAD 0x0103` และ block size 43 ถูกต้อง.
- `QUEST_4000.qst` ที่เป็น plaintext Prototype outer version `0x0400` ถูกแปลงเป็น GS old-encrypted outer version `0x0000`; decoded quest version เป็น `0x0027` ซึ่ง Loader ปัจจุบันรองรับ.
- `w_SchoolWar_01.Lev` คง version `0x0109` ตามต้นฉบับที่ Loader รองรับ. Level ใหม่อ้าง `desert_dungeon01.wld` version `0x0123` และ `ev_zone_gymnasium.wld`; dependency มีอยู่ครบทั้งสอง Client.
- ไม่คัดลอกหรือแก้ `Data\Gui` จาก Prototype.

### ผลตรวจและทดสอบ

- ตรวจ source-relative Map/Quest/Level 1,625 paths: missing ใน `Client EP9` 0, missing ใน `Client_Player_x64` 0, hash ต่างกันระหว่างสอง Client 0.
- `mapslist.lua` และ `mapslist.luc` hash ตรงกัน รวมถึงตรงกันข้าม Client; `quest.lst` ตรงกันข้าม Client.
- Map ID ใหม่ทั้ง 5 มีอย่างละหนึ่งรายการ, Quest registration ใหม่ครบ, และไม่พบไฟล์ 0 ไบต์.
- รัน importer ซ้ำแล้วได้ copied/added/converted = 0 ทุกประเภท ยืนยันว่าเป็น idempotent.
- Smoke test x86 Emulator log: `D:\srcgs\Client EP9\log\Emulator\20261018-134852-546_PID31648_T66748140\LOG_31648_20261018-134852-546_PID31648_T66748140_0.csv`.
- Smoke test x64 Emulator log: `D:\srcgs\Client EP9\Native_x64\log\emulator\20261018-134913-203_PID53184_T66768812\LOG_53184_20261018-134913-203_PID53184_T66768812_0.csv`.
- ทั้งสอง runtime ไม่พบ `unknown version`, `file read error` หรือ Map/Quest/Level load failure; เหลือเฉพาะ ADO diagnostic เดิมของ Emulator ที่ไม่ได้ต่อฐานข้อมูล.

### เครื่องมือ import ที่เก็บไว้

- `D:\srcgs\Tools\RNXEDecrypt\Import-PrototypeMapQuestLevel.ps1` รองรับ dry-run ด้วย `-WhatIf`, copy missing-only, ตรวจ ID collision, แปลง Level/Quest `0x0400` เฉพาะชนิดที่ยืนยันแล้ว และเขียนรายการทั้งสอง Client ให้ตรงกัน.
- หลังตรวจผ่าน ลบ rollback ชั่วคราว `D:\srcgs\Tools\RNXEDecrypt\work\map-quest-level-20261018` แล้ว; โฟลเดอร์ `work` ไม่เหลือไฟล์ชั่วคราว.
