from pathlib import Path
root = Path(__file__).resolve().parents[1]

def replace(rel, old, new):
    p=root/rel
    s=p.read_bytes().decode('latin1')
    old=old.replace('\n','\r\n');new=new.replace('\n','\r\n')
    if s.count(old)!=1:raise RuntimeError(rel)
    p.write_bytes(s.replace(old,new).encode('latin1'))

# Window properties keep CIMEEdit/DXInputString binary layouts unchanged for
# previously built libraries that use inline methods from these headers.
replace('enginelib/Common/IMEEdit.h','\tWNDPROC m_pPreviousInputProc;\n','')
replace('enginelib/Common/IMEEdit.cpp','\tm_pPreviousInputProc = NULL;\n','')
replace('enginelib/Common/IMEEdit.cpp', '''	if (RENDERPARAM::emLangSet != language::THAILAND || m_pPreviousInputProc || !GetSafeHwnd())
		return;
	SetLastError(0);
	WNDPROC previous = reinterpret_cast<WNDPROC>(::SetWindowLongPtrW(
		m_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&CIMEEdit::UnicodeInputProc)));
	if (!previous)
	{
		sc::writeLogError("Thai input: Unicode keyboard receiver could not be installed");
		return;
	}
	m_pPreviousInputProc = previous;''', '''	if (RENDERPARAM::emLangSet != language::THAILAND || !GetSafeHwnd() ||
		::GetPropW(m_hWnd, L"Ran.ThaiUnicodeInput.PreviousProc"))
		return;
	WNDPROC previous = reinterpret_cast<WNDPROC>(::GetWindowLongPtrW(m_hWnd, GWLP_WNDPROC));
	if (!previous || !::SetPropW(m_hWnd, L"Ran.ThaiUnicodeInput.PreviousProc", reinterpret_cast<HANDLE>(previous)))
	{
		sc::writeLogError("Thai input: Unicode keyboard receiver could not save the previous procedure");
		return;
	}
	SetLastError(0);
	if (!::SetWindowLongPtrW(m_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&CIMEEdit::UnicodeInputProc)))
	{
		::RemovePropW(m_hWnd, L"Ran.ThaiUnicodeInput.PreviousProc");
		sc::writeLogError("Thai input: Unicode keyboard receiver could not be installed");
		return;
	}''')
replace('enginelib/Common/IMEEdit.cpp', '''	CIMEEdit* edit = static_cast<CIMEEdit*>(CWnd::FromHandlePermanent(hwnd));
	if (!edit || !edit->m_pPreviousInputProc)
		return ::DefWindowProcW(hwnd, message, wParam, lParam);
	if (message == WM_CHAR)''', '''	WNDPROC previous = reinterpret_cast<WNDPROC>(::GetPropW(hwnd, L"Ran.ThaiUnicodeInput.PreviousProc"));
	if (!previous)
		return ::DefWindowProcW(hwnd, message, wParam, lParam);
	CIMEEdit* edit = static_cast<CIMEEdit*>(CWnd::FromHandlePermanent(hwnd));
	if (message == WM_CHAR && edit)''')
replace('enginelib/Common/IMEEdit.cpp', '''	// Save the next procedure before NCDESTROY detaches the MFC object.
	WNDPROC previous = edit->m_pPreviousInputProc;
	if (message == WM_NCDESTROY)
	{
		::SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
		edit->m_pPreviousInputProc = NULL;
	}''', '''	// Restore the previous procedure before MFC detaches the object.
	if (message == WM_NCDESTROY)
	{
		::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
		::RemovePropW(hwnd, L"Ran.ThaiUnicodeInput.PreviousProc");
	}''')
print('Thai input bridge retains the original class layouts.')
