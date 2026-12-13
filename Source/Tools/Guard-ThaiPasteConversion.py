from pathlib import Path
p=Path(__file__).resolve().parents[1]/'enginelib/Common/IMEEdit.cpp'
s=p.read_bytes().decode('latin1')
old='\r\n\t\tint size = wcslen(m_szBuffer);'
new='\r\n\t\tif (nLen <= 0) return; // Failed/oversized paste must not use an uninitialized buffer.\r\n\t\tint size = wcslen(m_szBuffer);'
if s.count(old)!=1:raise RuntimeError('Unexpected InsertString implementation')
p.write_bytes(s.replace(old,new).encode('latin1'))
print('Paste conversion failure is handled safely.')
