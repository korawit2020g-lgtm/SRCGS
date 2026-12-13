from pathlib import Path
from datetime import datetime
import shutil

root = Path(__file__).resolve().parents[1]
backup = root / 'Tools/Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-thai-input')

def edit(rel, changes):
    path = root / rel
    data = path.read_bytes().decode('latin1')
    for old, new in changes:
        old = old.replace('\n', '\r\n')
        new = new.replace('\n', '\r\n')
        if data.count(old) != 1:
            raise RuntimeError('Expected one match: ' + rel + ' ' + repr(old[:60]))
        data = data.replace(old, new)
    saved = backup / rel
    saved.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, saved)
    path.write_bytes(data.encode('latin1'))
    print('Updated:', rel)

edit('enginelib/Common/IMEEdit.h', [
    ('\tUINT\tm_nCodePage;', '\tWNDPROC m_pPreviousInputProc;\n\tUINT\tm_nCodePage;'),
    ('\tvoid ClearBuffer();', '\tvoid EnableUnicodeInput();\n\tvoid ClearBuffer();'),
    ('private:\n', '''private:
	static LRESULT CALLBACK UnicodeInputProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
	void HandleChar(UINT nChar, bool unicode);
'''),
])

edit('enginelib/Common/IMEEdit.cpp', [
    ('\tOSVERSIONINFO osVI;\n', '''	OSVERSIONINFO osVI;
	m_pPreviousInputProc = NULL;
	m_nCodePage = GetACP();
	m_nLanguage = language::DEFAULT;
	m_dwProperty = 0;
'''),
    ('void CIMEEdit::OnChar(UINT nChar, UINT nRepCnt, UINT nFlags) \n{', '''// Keep Unicode keyboard characters out of MFC's ANSI message conversion.
void CIMEEdit::EnableUnicodeInput()
{
	if (RENDERPARAM::emLangSet != language::THAILAND || m_pPreviousInputProc || !GetSafeHwnd())
		return;
	SetLastError(0);
	WNDPROC previous = reinterpret_cast<WNDPROC>(::SetWindowLongPtrW(
		m_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&CIMEEdit::UnicodeInputProc)));
	if (!previous)
	{
		sc::writeLogError("Thai input: Unicode keyboard receiver could not be installed");
		return;
	}
	m_pPreviousInputProc = previous;
	sc::writeLogInfo("Thai input: Unicode keyboard receiver enabled; text code page 874");
}

LRESULT CALLBACK CIMEEdit::UnicodeInputProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	CIMEEdit* edit = static_cast<CIMEEdit*>(CWnd::FromHandlePermanent(hwnd));
	if (!edit || !edit->m_pPreviousInputProc)
		return ::DefWindowProcW(hwnd, message, wParam, lParam);
	if (message == WM_CHAR)
	{
		edit->HandleChar(static_cast<UINT>(wParam), true);
		return 0;
	}
	// Save the next procedure before NCDESTROY detaches the MFC object.
	WNDPROC previous = edit->m_pPreviousInputProc;
	if (message == WM_NCDESTROY)
	{
		::SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
		edit->m_pPreviousInputProc = NULL;
	}
	return ::CallWindowProcW(previous, hwnd, message, wParam, lParam);
}

void CIMEEdit::OnChar(UINT nChar, UINT nRepCnt, UINT nFlags)
{
#ifdef _UNICODE
	HandleChar(nChar, true);
#else
	HandleChar(nChar, false);
#endif
}

void CIMEEdit::HandleChar(UINT nChar, bool unicode)
{'''),
    ('''#ifdef _UNICODE
				wChar = nChar;
#else
				MultiByteToWideChar(m_nCodePage, 0, (char *)&nChar, 1, &wChar, 2);
#endif''', '''				if (unicode)
				{
					if (nChar > 0xFFFF || (nChar >= 0xD800 && nChar <= 0xDFFF))
						return; // The legacy text protocol cannot represent supplementary characters.
					wChar = static_cast<wchar_t>(nChar);
				}
				else
				{
					char input = static_cast<char>(nChar);
					if (::MultiByteToWideChar(m_nCodePage, 0, &input, 1, &wChar, 1) != 1)
						return;
				}'''),
    ('\t\tif (m_nLanguage)\n', '''		// Keyboard layout selects keys, while the Thai client's text encoding stays fixed.
		if (RENDERPARAM::emLangSet == language::THAILAND)
			m_nLanguage = language::THAILAND;
		m_hKeyboardLayout = hKeyboardLayout ? hKeyboardLayout : ::GetKeyboardLayout(0);
		if (m_nLanguage)
'''),
])

edit('enginelib/Common/DXInputString.cpp', [
    ('\t\tm_editIMEMulti.SetFont ( 0, NULL );', '\t\tm_editIMEMulti.SetFont ( 0, NULL );\n\t\tm_editIMEMulti.EnableUnicodeInput();'),
    ('\t\tm_editIME.SetFont ( 0, NULL );', '\t\tm_editIME.SetFont ( 0, NULL );\n\t\tm_editIME.EnableUnicodeInput();'),
])

edit('enginelib/GUInterface/UIEditBox.cpp', [
    ('\t\t\t\tsc::string::clipboardToString2(NULL, ClipBoardText);', '''				if (RENDERPARAM::emLangSet == language::THAILAND)
				{
					// CF_TEXT depends on the OS locale; preserve Thai with CF_UNICODETEXT.
					if (::OpenClipboard(NULL))
					{
						HANDLE data = ::GetClipboardData(CF_UNICODETEXT);
						const wchar_t* text = data ? static_cast<const wchar_t*>(::GlobalLock(data)) : NULL;
						if (text)
						{
							int count = ::WideCharToMultiByte(874, 0, text, -1, NULL, 0, NULL, NULL);
							if (count > 0)
							{
								ClipBoardText.resize(count);
								if (::WideCharToMultiByte(874, 0, text, -1, &ClipBoardText[0], count, NULL, NULL) == count)
									ClipBoardText.resize(count - 1);
								else
									ClipBoardText.clear();
							}
							::GlobalUnlock(data);
						}
						::CloseClipboard();
					}
				}
				else
					sc::string::clipboardToString2(NULL, ClipBoardText);'''),
])
print('Backup:', backup)
