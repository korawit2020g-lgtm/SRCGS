"""Prepare source fixes for editor loading, splash windows and dialog fonts."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil

root = Path(__file__).resolve().parents[1]
backup = root / 'Tools/Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-editor-usability')
changes = {}

def edit(relative, replacements):
    path = root / relative
    old = path.read_bytes()
    new = old
    for before, after in replacements:
        before = before.encode('ascii') if isinstance(before, str) else before
        after = after.encode('ascii') if isinstance(after, str) else after
        if new.count(before) != 1:
            raise RuntimeError('Expected one anchor: ' + relative + ': ' + repr(before[:80]))
        new = new.replace(before, after, 1)
    changes[path] = (old, new)

edit('SigmaCore/File/Excel/MinExcel.h', [
    ('#include "../../RanThirdParty/LibXl/include_cpp/libxl.h"',
     '#ifdef _WIN64\r\n#include "../../RanThirdParty/LibXl/include_cpp/libxl.h"\r\n#else\r\n#include "LibXLCBridge.h"\r\n#endif')])
edit('RanLogic/EditorLoadProfile.h', [
    ('// Only editor entry points opt in. Games, servers and other tools keep All.',
     '// Editor entry points opt in. Games and servers keep All.'),
    ('enum Profile { All, ItemEdit, SkillEdit, MobNpcEdit };',
     'enum Profile { All, ItemEdit, SkillEdit, MobNpcEdit, GenItemTool, QuestEdit, NpcAction };'),
    ('enum Data { Items = 1, Skills = 2, Crows = 4 };',
     'enum Data { Items = 1, Skills = 2, Crows = 4, Quests = 16, NpcTalk = 32 };')])
edit('RanLogic/GLogicDataMan.cpp', [
    ('data != EditorLoad::Skills && data != EditorLoad::Crows)',
     'data != EditorLoad::Skills && data != EditorLoad::Crows &&\r\n        data != EditorLoad::Quests && data != EditorLoad::NpcTalk)'),
    ('    else\r\n    {\r\n        label = "Crows";',
     '    else if (data == EditorLoad::Crows)\r\n    {\r\n        label = "Crows";'),
    ('    m_editorDataLoading &= ~bit;',
     '    if (data == EditorLoad::Quests)\r\n    {\r\n        label = "Quests";\r\n        if (message) message(m_pLogicFile->GetQuestFileName());\r\n        if (!GLQuestMan::GetInstance().LoadFile(m_pLogicFile->GetQuestFileName(), true))\r\n        {\r\n            GLQuestMan::GetInstance().Clean();\r\n            result = E_FAIL;\r\n        }\r\n    }\r\n    else if (data == EditorLoad::NpcTalk)\r\n    {\r\n        label = "NPC dialogue";\r\n        if (message) message(m_pLogicFile->GetNewNpcTalkFileName());\r\n        if (!m_spNpcTalkMan->Load(std::string(""))) result = E_FAIL;\r\n    }\r\n    m_editorDataLoading &= ~bit;'),
    ('profile > EditorLoad::MobNpcEdit', 'profile > EditorLoad::NpcAction'),
    ('        if (profile == EditorLoad::MobNpcEdit) primary = EditorLoad::Crows;',
     '        if (profile == EditorLoad::MobNpcEdit) primary = EditorLoad::Crows;\r\n        if (profile == EditorLoad::QuestEdit) primary = EditorLoad::Quests;\r\n        if (profile == EditorLoad::NpcAction) primary = EditorLoad::NpcTalk;')])
edit('RanLogic/GLogicDataMan.h', [
    ('GetNpcTalkMan() { return m_spNpcTalkMan; }',
     'GetNpcTalkMan() { EnsureEditorData(EditorLoad::NpcTalk); return m_spNpcTalkMan; }')])
edit('RanLogic/Quest/GLQuestMan.cpp', [
    ('GLQUEST* GLQuestMan::Find(DWORD dwQuestID)\r\n{    ',
     'GLQUEST* GLQuestMan::Find(DWORD dwQuestID)\r\n{\r\n    if (dwQuestID != DWORD(-1) && !GLogicData::GetInstance().EnsureEditorData(EditorLoad::Quests)) return NULL;')])
edit('GenItemTool/GenItemToolDialogue.cpp', [
    ('    GMTOOL::Create(m_szAppPath, pApp->GetSubPath(), pApp->GetServiceProvider(), NULL,\r\n        boost::bind(&CSplashFactory::DisplayMessage, &factory, _1),\r\n        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1));',
     '    if (FAILED(GMTOOL::Create(m_szAppPath, pApp->GetSubPath(), pApp->GetServiceProvider(), NULL,\r\n        boost::bind(&CSplashFactory::DisplayMessage, &factory, _1),\r\n        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1), EditorLoad::GenItemTool)))\r\n    {\r\n        factory.Close();\r\n        EndDialog(IDCANCEL);\r\n        return FALSE;\r\n    }')])
edit('QuestEdit/QuestEditDlg.cpp', [
    ('    GMTOOL::Create(\r\n        m_szAppPath,', '    if (FAILED(GMTOOL::Create(\r\n        m_szAppPath,'),
    ('        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1));',
     '        boost::bind(&CSplashFactory::DisplayProgress, &factory, _1), EditorLoad::QuestEdit)))\r\n    {\r\n        factory.Close();\r\n        EndDialog(IDCANCEL);\r\n        return FALSE;\r\n    }')])
edit('NpcAction/NpcActionDlg.cpp', [
    ('    GMTOOL::Create(m_strAppPath.GetString(), pApp->GetSubPath(), pApp->GetServiceProvider());',
     '    if (FAILED(GMTOOL::Create(m_strAppPath.GetString(), pApp->GetSubPath(), pApp->GetServiceProvider(),\r\n        NULL, boost::function<void (std::string)>(), boost::function<void (unsigned int)>(), EditorLoad::NpcAction)))\r\n    {\r\n        EndDialog(IDCANCEL);\r\n        return FALSE;\r\n    }')])

edit('MfcExLib/Splasher.h', [
    ('  afx_msg void OnClose();', '  afx_msg void OnClose();\r\n  afx_msg LRESULT OnLoadingUpdate(WPARAM, LPARAM);'),
    ('  CStatic*                       m_pStatic;',
     '  CStatic*                       m_pStatic;\r\n  CFont                          m_messageFont;\r\n  CCriticalSection               m_updateLock;\r\n  CString                        m_pendingMessage;\r\n  unsigned int                   m_pendingProgress;\r\n  bool                           m_updatePosted;')])
edit('MfcExLib/Splasher.cpp', [
    ('  ON_WM_CLOSE()', '  ON_WM_CLOSE()\r\n  ON_MESSAGE(WM_APP + 0x385, OnLoadingUpdate)'),
    ('    , m_nHeight(60)\r\n    , m_nWidth(200)', '    , m_nHeight(80)\r\n    , m_nWidth(280)'),
    ('    , m_pStatic(NULL)\r\n    , m_pProgress(NULL)',
     '    , m_pStatic(NULL)\r\n    , m_pProgress(NULL)\r\n    , m_pendingProgress(0)\r\n    , m_updatePosted(false)'),
    ('void CSplashWnd::DisplayMessage(const std::string Message){\t\r\n    if(m_pStatic != NULL)\r\n        m_pStatic->SetWindowText( Message.c_str() );\t\r\n}',
     'void CSplashWnd::DisplayMessage(const std::string Message)\r\n{\r\n    CSingleLock lock(&m_updateLock, TRUE);\r\n    m_pendingMessage = Message.c_str();\r\n    if (!m_updatePosted) m_updatePosted = PostMessage(WM_APP + 0x385) != FALSE;\r\n}'),
    ('void CSplashWnd::DisplayProgress(const unsigned int _iPercentage){\r\n    if(m_pProgress != NULL)\r\n    m_pProgress->SetPos(_iPercentage);\r\n}',
     'void CSplashWnd::DisplayProgress(const unsigned int percentage)\r\n{\r\n    CSingleLock lock(&m_updateLock, TRUE);\r\n    m_pendingProgress = percentage > 100 ? 100 : percentage;\r\n    if (!m_updatePosted) m_updatePosted = PostMessage(WM_APP + 0x385) != FALSE;\r\n}\r\n\r\nLRESULT CSplashWnd::OnLoadingUpdate(WPARAM, LPARAM)\r\n{\r\n    CString text;\r\n    unsigned int progress;\r\n    {\r\n        CSingleLock lock(&m_updateLock, TRUE);\r\n        text = m_pendingMessage;\r\n        progress = m_pendingProgress;\r\n        m_updatePosted = false;\r\n    }\r\n    if (m_pStatic) m_pStatic->SetWindowText(text);\r\n    if (m_pProgress) m_pProgress->SetPos(progress);\r\n    return 0;\r\n}'),
    ('  if (!CreateEx(WS_EX_TOPMOST, pszWndClass, _T(""), WS_POPUP | WS_VISIBLE,',
     '  TCHAR executable[MAX_PATH] = {0};\r\n  GetModuleFileName(NULL, executable, MAX_PATH);\r\n  LPCTSTR name = _tcsrchr(executable, _T(\'\\\\\'));\r\n  CString title(name ? name + 1 : executable);\r\n  title += _T(" - Loading");\r\n  if (!CreateEx(0, pszWndClass, title, WS_POPUP | WS_CAPTION | WS_VISIBLE,'),
    ('  m_pStatic->Create(_T("Please Wait..."), WS_CHILD|WS_VISIBLE|SS_CENTER, CRect(0,0,200,50), this);',
     '  m_pStatic->Create(_T("Please Wait..."), WS_CHILD|WS_VISIBLE|SS_CENTER, CRect(8,8,m_nWidth-8,55), this);\r\n  CClientDC dc(this);\r\n  m_messageFont.CreateFont(-MulDiv(8, dc.GetDeviceCaps(LOGPIXELSY), 72),\r\n      0, 0, 0, FW_NORMAL, FALSE, FALSE, 0, DEFAULT_CHARSET,\r\n      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,\r\n      DEFAULT_PITCH | FF_DONTCARE, _T("Tahoma"));\r\n  m_pStatic->SetFont(&m_messageFont);'),
    ('    //CPaintDC dc(this);', '    CPaintDC dc(this); // Validate the paint region instead of continuously receiving WM_PAINT.'),
    ('    AttachThreadInput(AfxGetApp()->m_nThreadID, m_pSplashThread->m_nThreadID, TRUE);',
     '    // Keep thread input queues independent during shutdown.'),
    ('    if (pWndFocus)\r\n    {\r\n      pWndFocus->SetFocus();\r\n      pWndFocus->SetForegroundWindow();\r\n    }',
     '    // Restore focus after the worker has exited, avoiding cross-thread waits.'),
    ('    m_pSplashThread = NULL;\r\n\r\n    bSuccess = TRUE;',
     '    m_pSplashThread = NULL;\r\n    if (pWndFocus && IsWindow(pWndFocus->GetSafeHwnd()))\r\n    {\r\n      pWndFocus->SetFocus();\r\n    }\r\n\r\n    bSuccess = TRUE;')])

font_counts = {}
def normalize_fonts(data):
    lines = data.splitlines(keepends=True)
    extended = True
    count = 0
    for i, line in enumerate(lines):
        declaration = re.match(rb'^\w+\s+DIALOG(EX)?\b', line)
        if declaration:
            extended = bool(declaration[1])
        if line.startswith(b'FONT '):
            ending = b'\r\n' if line.endswith(b'\r\n') else b'\n'
            lines[i] = (b'FONT 8, "Tahoma", 400, 0, 0x1' if extended else b'FONT 8, "Tahoma"') + ending
            count += 1
    return b''.join(lines), count

editors = ['ItemEdit','SkillEdit','MobNpcEdit','CharEdit','WorldEdit','QuestEdit','NpcAction','GenItemTool','EffectTool','launcher']
for name in editors:
    for path in (root / name).glob('*.rc'):
        old = path.read_bytes()
        new, count = normalize_fonts(old)
        if count:
            changes[path] = (old, new)
            font_counts[str(path.relative_to(root))] = count

backup.mkdir(parents=True, exist_ok=False)
records = []
for path, (old, new) in changes.items():
    dest = backup / path.relative_to(root)
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, dest)
    records.append(dict(path=str(path), before_sha256=hashlib.sha256(old).hexdigest(),
                        after_sha256=hashlib.sha256(new).hexdigest()))
for path, (_, new) in changes.items():
    path.write_bytes(new)
report = dict(backup=str(backup), source_files=records, dialog_font_counts=font_counts,
              source_only=True, deleted_files=False)
(root / 'Tools/editor-usability-source.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print('Updated source files:', len(changes), '; dialog fonts:', sum(font_counts.values()))
print('Backup:', backup)
