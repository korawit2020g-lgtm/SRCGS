วิธีเปิดโปรเจกต์ Visual Studio 2026 x64
======================================

1. เปิด D:\srcgs\SourceGS64bit\Source\Smtm_2026_x64.sln
2. เลือก Configuration: Release และ Platform: x64
3. ใช้ MSVC v145 (14.50.35717) และ Windows SDK 10.0.26100.0
   ซึ่งตรวจพบว่าติดตั้งอยู่ในเครื่องนี้แล้ว
4. Build จาก Visual Studio หรือเรียก Source\Build_x64.cmd
   เลือกโปรเจกต์เดียวได้ เช่น Source\Build_x64.cmd --target AgentServer

ผลลัพธ์อยู่ใน Source\_Bin\x64\Release และ Source\_Lib\x64\Release
ไฟล์ .sln/.vcproj/.vsprops เดิมยังอยู่ ซอร์สก่อนแก้สำรองไว้ใน Source\Tools\Backups
solution ใหม่ไม่มีการเชื่อมต่อ TFS ของเจ้าของซอร์สเดิม

สถานะ: แปลง metadata และแก้ compatibility ของซอร์สแล้วหลายส่วน
แต่เกม/client/server ยัง build และใช้งานทั้งชุดไม่สำเร็จ
Debug และ ReleaseD ยังไม่ได้ยืนยันผล build และยังไม่ได้ทดสอบการรันเกม
ดูผลจริงใน X64_MIGRATION_STATUS.txt และ Source\Tools\migration-status.json
build logs อยู่ใน Source\Tools; รอบก่อนหน้าเก็บใน Source\Tools\BuildHistory

ส่วนที่ต้องใช้ไฟล์เพิ่ม
----------------------
* XtremeToolKit: พบ implementation จริงใน Source/=XtremeToolkitInclude รุ่น 15.0.2
  สร้าง ToolkitControls1502_native.lib แบบ x64 จาก 18 source files แล้ว
  RanOnlineEd ใช้ headers ที่ตรงกัน; prebuilt x86 เดิมยังเก็บไว้
* LibXL: headers เป็นรุ่น 3.9.0 แต่ libxl.lib และ DLL ที่พบเป็น x86
  ต้องใช้แพ็กเกจ x64 รุ่นที่ตรงกัน; ไม่ได้เปลี่ยน license calls ของแอป
* OpenSSL: สร้าง libeay32_native.lib/ssleay32_native.lib ด้วย MSVC v145 x64 /MD
  จาก source ทางการรุ่น 1.0.2j แล้ว; Release ใช้ headers จากชุดที่ build เดียวกัน
  ชุด MinGW .a และ x86 .lib เดิมยังอยู่ ไม่ได้ใช้แทน native libraries
* SDK ป้องกัน client (NPGameLib/AHClientInterface): ที่พบยังเป็น x86
  ไลบรารี GameGuard server x64 มีอยู่แล้ว
* VTC launcher: ต้องใช้ implementation x64 ที่ตรงกับ API vt_Autoupdate/ vt_run ปัจจุบัน
  GuardUpdate.cpp ที่มีเป็น API รุ่นเก่าและลายเซ็นไม่ตรงกัน
* GFx: ซอร์ส core Renderer2D, AS3 Video/NetStream และ D3D9 shader
  มี implementation/header คนละรุ่น ต้องใช้แพ็กเกจซอร์สที่ตรงกัน
* GUIBase Release: แก้ Json.lib แล้ว โดย build JSONcpp 0.5.0 จาก source ทางการ
  headers ทั้ง 8 ไฟล์ตรงกับชุดเดิม; GUIBase Release x64 สร้างไลบรารีผ่านแล้ว

GUIBase และตัวช่วย minidump ทั้งสามโปรเจกต์ผ่านขั้นตอนคอมไพล์
Release x64 และ Debug x64 แล้ว แต่ผลนี้ยังไม่ยืนยันการลิงก์ทั้งชุด
GUIBase แบบ Debug สร้างไลบรารี x64 ได้แล้ว

สร้าง SDK ที่เพิ่มใหม่ในเครื่องอื่นก่อนบิลด์ solution หลัก:
Source\Build_x64.cmd --sdk --target "JSONcpp;ToolkitControls"
Source\Build_x64.cmd --openssl
แหล่งที่มาและ SHA256 ของแพ็กเกจเก็บใน RanThirdParty/NativeSources/*/source-origin.json
โปรเจกต์ JSONcpp/Toolkit อ้างอิงจาก GUIBase/RanOnlineEd โดยตรง

ชุด source dependencies เพิ่มเติม
-------------------------------
เปิด Source\NativeDependencies_2026_x64.sln เพื่อ build GFx/DirectShow
หรือ Source\Build_x64.cmd --dependencies
AS2, Expat, zlib, JPEG, PNG และ DirectShow BaseClasses build Release x64 ผ่านแล้ว
libpng 1.4.1 ของ LibZplay และ PhysX Extensions/Profile rebuild ด้วย v145 ผ่านแล้ว
GFx core, AS3 และ D3D9 renderer ยังไม่ผ่าน จึงยังใช้แทนไลบรารีเกมครบชุดไม่ได้
ก่อน build solution หลักในเครื่องอื่น ให้ build source dependencies ที่ผ่านแล้วด้วย:
Source\Build_x64.cmd --dependencies --target "GFx_AS2;GFx_Expat;GFx_expat_dependency;GFx_zlib_dependency;GFx_jpeg_dependency;GFx_png_dependency;DirectShow_BaseClasses;LibZplay_PNG14;PhysX_Extensions;PhysX_Profile"

งานนี้อ้างอิงการแปลงเดิมจาก D:\srcuf x64 และ D:\srcep9x64
แก้ไฟล์ภายใน D:\srcgs\SourceGS64bit เท่านั้น

โค้ดส่งออก Excel ใน SigmaCore/RanLogic/RanLogicClient แยกคอมไพล์เป็น archive member
ฟังก์ชันทั้งหมดคงอยู่; ช่วยให้ executable ที่ไม่ได้เรียก Excel ไม่ดึง LibXL ผ่าน unity build

ผลรอบล่าสุด: AgentServer และ RanOnlineEd Release | x64 สร้าง .exe ผ่านแล้ว (0 errors)
SNSTool Release | x64 ผ่านแล้วเช่นกัน; ยังไม่ได้ยืนยันผลรันจริง

Build helper วาง DLL PhysX Release x64 จากชุดเดิมข้าง executable โดยสำรองก่อนแทนที่
ตรวจ PE machine 0x8664 ก่อนคัดลอก; ไม่มีการรันเกมหรือเซิร์ฟเวอร์

DirectInput x64: converted projects now use dinput8.lib from the installed Windows SDK.
Legacy DirectX libraries remain in their original folders.
SoundSourceManager Release x64 verified: 0 errors / 0 warnings after this change.

Available Release x64 profile (partial suite): Source\Smtm_2026_x64_Available.sln
Build command: Source\Build_Available_x64.cmd or Source\Build_x64.cmd --available
Verified 78 selected projects: 0 errors. Thirteen SDK-dependent programs are deferred, including Basic and AutoPatchMan.
All 91 projects and the original full solution remain intact. Details: X64_AVAILABLE_BUILD.txt
