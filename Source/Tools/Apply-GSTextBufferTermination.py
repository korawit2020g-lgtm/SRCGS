"""Preserve originals and terminate archive text buffers without changing payloads."""
from pathlib import Path
from datetime import datetime
import hashlib,json,shutil

root=Path(__file__).resolve().parents[1]
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-text-buffer-termination')
changes={}
def replace(data,old,new):
    if data.count(old)!=1:raise SystemExit('Unexpected source; no files changed: '+repr(old[:60]))
    return data.replace(old,new,1)

path=root/'SigmaCore/File/StringMemory.cpp'
data=path.read_bytes()
data=replace(data,b'm_pBufferMem = new BYTE[pFileContext->lUncompressSize];',
             b'm_pBufferMem = new BYTE[static_cast<size_t>(pFileContext->lUncompressSize) + 1];\r\n\t\t\t\tm_pBufferMem[pFileContext->lUncompressSize] = 0; // Text API requires a terminator.')
anchor=b'\treturn TRUE;\r\n}\r\n\r\nvoid CStringMemory::Close'
data=replace(data,anchor,b'\t// Logical file size stays unchanged, including after optional decryption.\r\n\tm_pBufferMem[m_nBufSize] = 0;\r\n'+anchor)
changes[path]=data
path=root/'SigmaCore/Compress/ZipMan.cpp'
data=path.read_bytes()
anchor=b'cBuffer = new BYTE[ZipPosInfo.FileInfo.dwUncompressedSize];'
data=replace(data,anchor,b'cBuffer = new BYTE[static_cast<size_t>(ZipPosInfo.FileInfo.dwUncompressedSize) + 1];')
anchor=b'        while (nRet > 0);\r\n\r\n\t\t//CloseHandle(hOutputFile);'
data=replace(data,anchor,b'        while (nRet > 0);\r\n\r\n        cBuffer[nRetB] = 0; // Extra byte is not included in the returned file size.\r\n\r\n\t\t//CloseHandle(hOutputFile);')
changes[path]=data
path=root/'EngineLib/GUInterface/RanXMLParser.cpp'
data=path.read_bytes()
anchor=b'sc::writeLogError(sc::string::format("Xml Load Failed \\"%1%\\" in zip", szPath));'
# Preserve the original encoding; only the ASCII diagnostic line changes.
anchor=b'sc::writeLogError(sc::string::format("Xml Load Failed \\"%1%\\" in zip", szPath));'.replace(b'\\\\"',b'\\"')
new=b'sc::writeLogError(sc::string::format("Xml Load Failed \\"%1%\\" in zip: %2% (row %3%, column %4%, code %5%)",\r\n            szPath, m_XmlDoc.ErrorDesc(), m_XmlDoc.ErrorRow(), m_XmlDoc.ErrorCol(), m_XmlDoc.ErrorId()));'.replace(b'\\\\"',b'\\"')
data=replace(data,anchor,new)
changes[path]=data

backup.mkdir(parents=True)
rows=[]
for path,payload in changes.items():
    saved=backup/'sources'/path.relative_to(root);saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,saved)
    rows.append({'path':str(path),'backup':str(saved),'before_sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
                 'after_sha256':hashlib.sha256(payload).hexdigest()})
for folder in ('x64','x86'):
    for path in (root/'_Bin'/folder/'Release').glob('*.exe'):
        saved=backup/'executables'/folder/path.name;saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,saved)
shutil.copy2(root/'Tools/FilterXmlDiagnostic/probe.exe',backup/'filter-probe-before.exe')
client=Path(r'D:\srcgs\Client EP9')
inputs=[client/'Data/Glogic/glogic.rcc',client/'Data/Glogic/Filter_Name.xml',client/'Data/Glogic/Filter_Chat.xml',client/'country.luc']
client_exes=[{'path':str(path),'sha256':hashlib.sha256(path.read_bytes()).hexdigest()} for path in client.glob('*.exe')]
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'client_executable_preimages':client_exes,
        'data_files':[{'path':str(path),'sha256':hashlib.sha256(path.read_bytes()).hexdigest()} for path in inputs],
        'baseline_probe':'Both valid XML files had allocation == payload length and no terminating byte.'}
for path,payload in changes.items():path.write_bytes(payload)
(backup/'manifest.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
(root/'Tools/text-buffer-termination-origin.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Text buffer fix applied; originals preserved:',backup)
