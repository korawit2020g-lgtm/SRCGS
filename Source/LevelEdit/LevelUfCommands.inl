// UF-style editor commands backed by GS APIs. No LEV/LUA/SQL format changes.
#include "../EngineLib/DxTools/DxViewPort.h"
#include "../EngineLib/DxTools/DxEditMat.h"
#include "../EngineLib/DxTools/DxFogMan.h"
#include "../EngineLib/DxTools/Material/NSMaterialManager.h"
#include "../EngineLib/DxSound/BgmSound.h"
#include "../EngineLib/DxSound/DxSoundMan.h"

void CLevelEditView::OnUfCommand(UINT id)
{
    if (!m_bCreated) return;
    if (id >= ID_UF_SPHERE_MOVE && id <= ID_UF_MATRIX_SCALE)
    {
        if (id >= ID_UF_BOX_MOVE && id <= ID_UF_BOX_SELECTSCALE)
        {
            if (!m_bUfBoxEditing) return;
            m_EditBox.SetEdit(static_cast<DxEditBox::EMEDIT>(id - ID_UF_BOX_MOVE));
            m_CurType = _CUR_EDIT_BOX;
        }
        else
        {
            bool affine = id <= ID_UF_SPHERE_SCALE;
            if (affine ? !m_bUfAffineEditing : !m_sObjectMRS.GetMatrix()) return;
            UINT mode = id - (affine ? ID_UF_SPHERE_MOVE : ID_UF_MATRIX_MOVE);
            SetCurEditType(mode);
            m_CurType = mode == 0 ? _CUR_MOVE : mode == 1 ? _CUR_ROTATE : _CUR_SCALE;
        }
        return;
    }
    switch (id)
    {
    case ID_UF_RENDER_DEBUG: m_bUfDebug = !m_bUfDebug; break;
    case ID_UF_RENDER_CROW: m_bUfCrow = !m_bUfCrow; break;
    case ID_UF_RENDER_SCHEDULE: m_bUfSchedule = !m_bUfSchedule; break;
    case ID_UF_RENDER_GENPOS: m_bUfGenPos = !m_bUfGenPos; break;
    case ID_UF_RENDER_QUAD: m_bRENDQUAD = !m_bRENDQUAD; break;
    case ID_UF_RENDER_GATE: DxLandGateMan::m_bREND = !DxLandGateMan::m_bREND; break;
    case ID_UF_RENDER_LANDEFFECT: m_bUfLandEffect = !m_bUfLandEffect; break;
    case ID_UF_CAMERA_RESET:
        { D3DXVECTOR3 origin(0,0,0); DxViewPort::GetInstance().CameraJump(origin); }
        break;
    case ID_UF_CAMERA_JUMP: DxViewPort::GetInstance().CameraJump(m_vCollisionPos); break;
    case ID_UF_CAMERA_DEFAULT: m_fUfCameraSpeed = m_fUfDefaultCameraSpeed; break;
    case ID_UF_CAMERA_500: m_fUfCameraSpeed = 500.0f; break;
    case ID_UF_CAMERA_1000: m_fUfCameraSpeed = 1000.0f; break;
    case ID_UF_CAMERA_1500: m_fUfCameraSpeed = 1500.0f; break;
    case ID_UF_FOG_DEFAULT: m_fUfFogFar = 0.0f; break;
    case ID_UF_FOG_5000: m_fUfFogFar = 5000.0f; break;
    case ID_UF_FOG_10000: m_fUfFogFar = 10000.0f; break;
    case ID_UF_FOG_20000: m_fUfFogFar = 20000.0f; break;
    case ID_UF_FOG_50000: m_fUfFogFar = 50000.0f; break;
    case ID_UF_SOUND_BGM:
        m_bUfBgm = !m_bUfBgm;
        DxBgmSound::GetInstance().SetMute(!m_bUfBgm); break;
    case ID_UF_SOUND_ENV:
        m_bUfEnv = !m_bUfEnv;
        DxSoundMan::GetInstance().SetMapMute(!m_bUfEnv); break;
    case ID_UF_SOUND_SFX:
        m_bUfSfx = !m_bUfSfx;
        DxSoundMan::GetInstance().SetSfxMute(!m_bUfSfx); break;
    case ID_UF_SAVE_WLD:
        {
            CLevelMainFrame* frame = static_cast<CLevelMainFrame*>(AfxGetMainWnd());
            GLLandMan* land = frame ? frame->GetGLGaeaServer()->GetRootMap() : NULL;
            if (!land || !land->IsInit() || !land->GetFileName() || !*land->GetFileName()) return;
            CFileDialog dialog(FALSE, "wld", NULL,
                OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
                "World files (*.wld)|*.wld||", this);
            if (dialog.DoModal() != IDOK) return;
            CString path = dialog.GetPathName();
            CString folder = path.Left(path.ReverseFind('\\') + 1);
            TCHAR temporaryPath[MAX_PATH] = {0};
            if (!::GetTempFileName(folder.GetString(), "ufw", 0, temporaryPath))
            {
                AfxMessageBox("Cannot create a temporary WLD in the destination folder.", MB_ICONERROR);
                return;
            }
            CString temporary = temporaryPath;
            // Write first, then replace: a failed save must not truncate the old WLD.
            if (!m_spDxLandMan->SaveFile(m_pd3dDevice, temporary.GetString()))
            {
                AfxMessageBox("WLD save failed. The destination file was not replaced.", MB_ICONERROR);
                return;
            }
            if (!::MoveFileEx(temporary.GetString(), path.GetString(),
                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            {
                CString error = "Could not replace the WLD file. The new data remains at:\n";
                error += temporary;
                AfxMessageBox(error, MB_ICONERROR);
                return;
            }
            AfxMessageBox("WLD saved successfully. LEV is saved separately using File > Save.", MB_ICONINFORMATION);
        }
        break;
    }
}

void CLevelEditView::OnUpdateUfCommand(CCmdUI* ui)
{
    UINT id = ui->m_nID;
    ui->Enable(m_bCreated);
    if (id >= ID_UF_SPHERE_MOVE && id <= ID_UF_MATRIX_SCALE)
    {
        if (id >= ID_UF_BOX_MOVE && id <= ID_UF_BOX_SELECTSCALE)
        {
            ui->Enable(m_bCreated && m_bUfBoxEditing);
            ui->SetRadio(m_bUfBoxEditing && m_CurType == _CUR_EDIT_BOX &&
                m_EditBox.GetEdit() == static_cast<DxEditBox::EMEDIT>(id - ID_UF_BOX_MOVE));
        }
        else
        {
            bool affine = id <= ID_UF_SPHERE_SCALE;
            bool active = affine ? m_bUfAffineEditing : m_sObjectMRS.GetMatrix() != NULL;
            UINT mode = id - (affine ? ID_UF_SPHERE_MOVE : ID_UF_MATRIX_MOVE);
            ui->Enable(m_bCreated && active);
            ui->SetRadio(active && m_CurType == (mode == 0 ? _CUR_MOVE : mode == 1 ? _CUR_ROTATE : _CUR_SCALE));
        }
        return;
    }
    switch (id)
    {
    case ID_UF_RENDER_DEBUG: ui->SetCheck(m_bUfDebug); break;
    case ID_UF_RENDER_CROW: ui->SetCheck(m_bUfCrow); break;
    case ID_UF_RENDER_SCHEDULE: ui->SetCheck(m_bUfSchedule); break;
    case ID_UF_RENDER_GENPOS: ui->SetCheck(m_bUfGenPos); break;
    case ID_UF_RENDER_QUAD: ui->SetCheck(m_bRENDQUAD); break;
    case ID_UF_RENDER_GATE: ui->SetCheck(DxLandGateMan::m_bREND); break;
    case ID_UF_RENDER_LANDEFFECT: ui->SetCheck(m_bUfLandEffect); break;
    case ID_UF_CAMERA_DEFAULT: ui->SetRadio(m_fUfCameraSpeed == m_fUfDefaultCameraSpeed); break;
    case ID_UF_CAMERA_500: ui->SetRadio(m_fUfCameraSpeed == 500.0f); break;
    case ID_UF_CAMERA_1000: ui->SetRadio(m_fUfCameraSpeed == 1000.0f); break;
    case ID_UF_CAMERA_1500: ui->SetRadio(m_fUfCameraSpeed == 1500.0f); break;
    case ID_UF_FOG_DEFAULT: ui->SetRadio(m_fUfFogFar == 0.0f); break;
    case ID_UF_FOG_5000: ui->SetRadio(m_fUfFogFar == 5000.0f); break;
    case ID_UF_FOG_10000: ui->SetRadio(m_fUfFogFar == 10000.0f); break;
    case ID_UF_FOG_20000: ui->SetRadio(m_fUfFogFar == 20000.0f); break;
    case ID_UF_FOG_50000: ui->SetRadio(m_fUfFogFar == 50000.0f); break;
    case ID_UF_SOUND_BGM: ui->SetCheck(m_bUfBgm); break;
    case ID_UF_SOUND_ENV: ui->SetCheck(m_bUfEnv); break;
    case ID_UF_SOUND_SFX: ui->SetCheck(m_bUfSfx); break;
    case ID_UF_SAVE_WLD:
        {
            CLevelMainFrame* frame = static_cast<CLevelMainFrame*>(AfxGetMainWnd());
            GLLandMan* land = frame ? frame->GetGLGaeaServer()->GetRootMap() : NULL;
            ui->Enable(m_bCreated && land && land->IsInit() && land->GetFileName() && *land->GetFileName());
        }
        break;
    }
}

void CLevelEditView::ApplyUfFogPreview()
{
    if (m_fUfFogFar <= 0.0f) return; // Normal GS RenderFogSB restores map settings each frame.
    float farPlane = m_fUfFogFar;
    float fogEnd = farPlane - 20.0f;
    float fogStart = min(DxFogMan::GetInstance().GetFogStart_RealTime(), fogEnd * 0.9f);
    DxViewPort& camera = DxViewPort::GetInstance();
    camera.SetFarPlane(farPlane);
    camera.SetProjection();
    camera.ComputeClipVolume();
    DWORD startBits, endBits;
    memcpy(&startBits, &fogStart, sizeof(startBits));
    memcpy(&endBits, &fogEnd, sizeof(endBits));
    m_pd3dDevice->SetRenderState(D3DRS_FOGSTART, startBits);
    m_pd3dDevice->SetRenderState(D3DRS_FOGEND, endBits);
    DxFogMan::GetInstance().SetFogStartFogEnd(fogStart, fogEnd);
    NSMaterialManager::SetFogParam(fogStart, fogEnd);
}
