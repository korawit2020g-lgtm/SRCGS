# ผลตรวจบั๊กภาพหายบน client x64 — 6 ตุลาคม 2026

## จุดที่ยืนยันและแก้แล้ว

1. **Shadow Crow / material เก่า**: ผู้ใช้ยืนยันภาพมอนสเตอร์แสดงตามปกติหลังแก้ตัวอ่าน CPS ในรอบก่อน
2. **Line2Bone**: พบ 104 เอฟเฟกต์ใน 41 ไฟล์ ใช้ข้อมูล property เดิม 232 ไบต์ แต่ตัวอ่าน x64 รุ่น 101 ใช้ 248 ไบต์ และรุ่น 102/103 ใช้ 240 ไบต์ ทำให้ชื่อ texture และข้อมูลกระดูกถัดไปผิดตำแหน่ง ตัวอย่างคือสัตว์อัญเชิญ อุปกรณ์ และ transform_nomal.effskin_a
   - แก้ให้ใช้โครงสร้างข้อมูลไฟล์ที่มีขนาดคงที่ และคัดลอกเฉพาะค่าเข้าสู่ object ขณะรัน
   - ช่อง vtable เก่าอ่านเป็น DWORD สำรอง ไม่เขียนทับ vtable ของ object ขณะรัน
   - การบันทึกใช้รูปแบบเดิม 232 ไบต์และล้างช่องสำรอง
3. **Frame effects 5 ประเภท**: MultiTex, Glow, Neon, SpecReflect, Specular2 ใช้ขนาดโครงสร้าง pointer x64 คำนวณความยาวบล็อกที่บันทึก แม้ตัวบันทึกจริงเขียนช่องสำรองเพียง 4 ไบต์ แก้ชนิดช่องสำรองในโครงสร้างเก่าเป็น DWORD พร้อม static_assert ขนาด ข้อนี้เป็นปัญหาค่าความยาวบล็อกตอนบันทึก ไม่ได้ยืนยันว่าทำให้ฉากปัจจุบันหาย

## ผลตรวจ

- สำรวจรายการใน SkinObject.rcc 10,652 ไฟล์ และ effectchar.rcc 195 ไฟล์
- อ่าน container ของ effectchar ทั้ง 195 ไฟล์ได้ครบ ไม่มีข้อมูลเหลือหรือบล็อกผิดขอบเขต
- ตรวจ Line2Bone ที่ได้รับผลกระทบครบ 104 จุด: ชื่อกระดูกและ index อยู่ในขอบเขตทั้งหมด
- ทดสอบ C++ บน x86 และ x64: การแปลง property จริงทั้ง 104 จุด อ่านและบันทึกกลับผ่าน และไม่เปลี่ยน vtable
- ทดสอบข้อมูลจำลองของรุ่น 101 และ 102/103 พร้อมช่วงค่าและชื่อ texture ผ่าน
- โครงสร้าง Frame ทั้ง 5 ประเภทตรงกับจำนวนไบต์ที่ตัวบันทึกเขียนบนทั้ง x86 และ x64
- บิลด์ EngineLib และ Game.exe แบบ incremental ผ่าน ไม่มี warning/error
- ยังไม่ได้ยืนยันเอฟเฟกต์ทั้ง 41 ไฟล์ด้วยการแสดงภาพในเกมจริง

## ไฟล์ที่ยังขาดใน log

พบชื่อไฟล์เปิดไม่สำเร็จ 186 ชื่อ โดย 168 ชื่อเป็น animation กลุ่ม _drm_ ที่ Shaper ใช้ พบ CFG และ BIN ของกลุ่มนี้ใน client อ้างอิง srcuf-mobile แล้ว CFG เป็นรุ่น 0x115 ซึ่งซอสนี้รองรับ แต่ไฟล์โครงกระดูก 5 ใน 6 ชื่อของกลุ่ม Shaper มี hash ต่างจาก client อ้างอิง จึงต้องตรวจชื่อกระดูก ลำดับ และท่าเริ่มต้นก่อนนำ animation มารวม ความต่างของ hash เพียงอย่างเดียวยังไม่พิสูจน์ว่าใช้ร่วมกันไม่ได้

รายชื่ออื่นรวมถึง texture ผมผู้หญิง w_hair*_a.dds, club_nomark.bmp และ animation dreamflyv2-1_* ไม่พบชื่อเดียวกันใน Data ของ client ผู้เล่น, client แก้ไข และ client อ้างอิงที่สำรวจ ดูรายการและตำแหน่งที่พบใน Diagnostic/missing-files.json

## วิธีลองในเกม

ปิดเกมก่อนเปลี่ยน EXE จากนั้นเปิดทางลัดเดิมของ Client_Player_x64

1. เข้าจุด Shadow Crow และ Clown ที่เคยไม่เห็น ดูโมเดลขณะเดินและต่อสู้
2. ลองสัตว์อัญเชิญและเอฟเฟกต์อุปกรณ์ รวมถึงการแปลงร่างที่ใช้ transform_nomal
3. ดูเอฟเฟกต์ Glow/Neon ของอุปกรณ์ และฉากเลือกตัวละครที่เคยดำ
4. หากยังมีชิ้นส่วนหาย ให้ถ่ายภาพและเก็บ log รอบนั้นจาก Client_Player_x64/log เพื่อระบุไฟล์ที่ใช้อยู่จริง

การสำรวจครั้งนี้ตรวจรูปแบบข้อมูลและ log ไม่ใช่การเล่นครบทุกแผนที่หรือยืนยันภาพทุกไอเทม

## ไฟล์ที่พบ Line2Bone รุ่นได้รับผลกระทบ

- CUN0401_M.cps
- m_bs_body_enchent+7.cps
- m_bs_foot_enchent+7.cps
- m_bs_hand_enchent+7.cps
- m_bs_leg_enchent+7.cps
- m_cos_pirate_body_strong.cps
- m_cos_pirate_legs_strong.cps
- m_cos_rb_body01.cps
- m_cos_rb_leg01.cps
- m_ocmyeonsin_body.cps
- mob_beno_body.cps
- mob_beno_wing.cps
- mob_rusian_face.cps
- mob_rusian_face_n.cps
- mob_rusian_tiger.cps
- mob_rusian_tiger_n.cps
- mob_sp0_hellkaizer.cps
- mob_sp_1_vicious_body.cps
- mob_sp_2_bader_bady.cps
- mob_sp_hanson.cps
- mob_yaku_boss_v1_body.cps
- mob_yaku_boss_v2_body.cps
- mob_yaku_boss_v3_body.cps
- mob_yaku_dog.cps
- mob_yaku_sumo_body.cps
- sum_animal01.cps
- sum_animal02.cps
- sum_animal03.cps
- sum_human01.cps
- sum_human02-1.cps
- sum_human03-1.cps
- transform_nomal.effskin_a
- w_bs_body_enchent+7.cps
- w_bs_foot_enchent+7.cps
- w_bs_hand_enchent+7.cps
- w_bs_leg_enchent+7.cps
- w_cos_pirate_body_strong.cps
- w_cos_pirate_legs_strong.cps
- w_cos_rb_body01.cps
- w_cos_rb_leg01.cps
- w_make_knuckle_1-2-lightming.cps
