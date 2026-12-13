#pragma once

// Per-editor resize state. Kept independent of Direct3D for regression tests.
struct LevelResizeState
{
    bool sizing, suspended, pending, resetting, invalidated;
    UINT width, height;
    DWORD changedAt, retryAt;
    LevelResizeState() : sizing(false), suspended(false), pending(false), resetting(false),
        invalidated(false), width(0), height(0), changedAt(0), retryAt(0) {}
    void Request(UINT w, UINT h, DWORD now)
    {
        if (!w || !h) { suspended = true; return; }
        suspended = false;
        if (pending && width == w && height == h) return;
        width = w; height = h; changedAt = now; retryAt = now;
        pending = true;
    }
    bool CanReset(DWORD now) const
    {
        return pending && !sizing && !suspended && !resetting &&
            static_cast<DWORD>(now - changedAt) >= 150 &&
            static_cast<LONG>(now - retryAt) >= 0;
    }
};

// Keep enough width for both the unscaled UF form and the 3D viewport.
#ifndef LEVEL_RESIZE_STATE_TEST
class CLevelEditDockBar : public CCoolDialogBar
{
public:
    void FitContentWidth(int width)
    {
        m_sizeMin.cx = width;
        m_sizeVert.cx = width;
        m_sizeFloat.cx = width;
    }
    int MinimumWidth() const { return m_sizeMin.cx; }
    virtual CSize CalcFixedLayout(BOOL stretch, BOOL horizontal)
    {
        if (!IsFloating() && !horizontal && m_pDockSite)
        {
            CRect client;
            m_pDockSite->GetClientRect(&client);
            const int maximum = max(m_sizeMin.cx, client.Width() - 320);
            m_sizeVert.cx = max(m_sizeMin.cx, min(m_sizeVert.cx, maximum));
        }
        return CCoolDialogBar::CalcFixedLayout(stretch, horizontal);
    }
};
#endif
