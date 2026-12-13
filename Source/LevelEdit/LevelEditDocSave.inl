// All save routes, including the MFC close prompt, use the real map serializer.
BOOL CLevelEditDoc::OnSaveDocument(LPCTSTR path)
{
    CLevelMainFrame* frame = DYNAMIC_DOWNCAST(CLevelMainFrame, AfxGetMainWnd());
    CLevelEditView* view = frame ? DYNAMIC_DOWNCAST(CLevelEditView, frame->GetActiveView()) : NULL;
    if (m_levelLoadFailed || !view || !path || !*path) {
        AfxMessageBox("Cannot save: no valid level is loaded.", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    if (!LevelSave::CommitDocument(*this, path,
        [view](LPCTSTR filename) { return view->SaveGLLandMan(filename); })) return FALSE;
    frame->GetGLGaeaServer()->GetRootMap()->SetFileName(PathFindFileNameA(path));
    return TRUE;
}

// MFC's default DoSave deletes the destination on failed Save As. Do not use it.
BOOL CLevelEditDoc::DoSave(LPCTSTR path, BOOL replace)
{
    CString chosen = path ? path : "";
    if (chosen.IsEmpty()) {
        CString initial = GetPathName();
        if (initial.IsEmpty()) initial = "untitled.Lev";
        CFileDialog dialog(FALSE, "Lev", initial,
            OFN_HIDEREADONLY | OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT,
            "Level files (*.Lev)|*.Lev|All files (*.*)|*.*||", AfxGetMainWnd());
        const std::string root = LevelSave::LevelRoot(sc::getAppPath());
        dialog.m_ofn.lpstrInitialDir = root.c_str();
        if (dialog.DoModal() != IDOK) return FALSE;
        chosen = dialog.GetPathName();
    }
    if (!OnSaveDocument(chosen)) return FALSE;
    if (replace) {
        SetPathName(chosen);
        OnDocumentEvent(onAfterSaveDocument);
    }
    return TRUE;
}
