// Editor-local Direct3D9 reset path. Other GS programs retain their own behavior.
void CLevelEditView::SetLiveSizing(bool sizing)
{
    m_resize.sizing = sizing;
    if (!sizing && m_bCreated)
    {
        CRect client;
        GetClientRect(&client);
        m_resize.Request(client.Width(), client.Height(), ::GetTickCount());
    }
}

HRESULT CLevelEditView::Resize3DEnvironment()
{
    if (!m_pd3dDevice || m_resize.resetting) return D3DERR_DEVICELOST;
    m_resize.resetting = true;
    HRESULT result = S_OK;
    if (!m_resize.invalidated)
    {
        result = InvalidateDeviceObjects();
        if (SUCCEEDED(result)) m_resize.invalidated = true;
    }
    if (SUCCEEDED(result)) result = m_pd3dDevice->Reset(&m_d3dpp);
    if (SUCCEEDED(result))
    {
        // A successful Reset is required before accessing its backbuffer.
        LPDIRECT3DSURFACEQ backBuffer = NULL;
        result = m_pd3dDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer);
        if (SUCCEEDED(result) && backBuffer)
            result = backBuffer->GetDesc(&m_d3dsdBackBuffer);
        else if (SUCCEEDED(result)) result = E_FAIL;
        if (backBuffer) backBuffer->Release();
        // If restoration fails part-way, release those objects on the next try.
        m_resize.invalidated = false;
        if (SUCCEEDED(result)) result = RestoreDeviceObjects();
    }
    m_resize.resetting = false;
    if (FAILED(result))
    {
        m_resize.pending = true;
        m_resize.retryAt = ::GetTickCount() + 250;
        // Do not close the user's map on a transient device/reset failure.
        TRACE("LevelEdit resize deferred: HRESULT=0x%08lx\n", result);
    }
    return result;
}

HRESULT CLevelEditView::Render3DEnvironment()
{
    if (!m_bCreated || !m_pd3dDevice || m_resize.resetting ||
        m_resize.sizing || m_resize.suspended)
    {
        ::Sleep(10);
        return S_OK;
    }
    const HRESULT cooperative = m_pd3dDevice->TestCooperativeLevel();
    if (cooperative == D3DERR_DEVICELOST)
    {
        if (!m_resize.pending)
        {
            CRect client;
            GetClientRect(&client);
            m_resize.Request(client.Width(), client.Height(), ::GetTickCount());
        }
        ::Sleep(20);
        return S_OK;
    }
    if (cooperative == D3DERR_DEVICENOTRESET && !m_resize.pending)
    {
        CRect client;
        GetClientRect(&client);
        m_resize.Request(client.Width(), client.Height(), ::GetTickCount());
    }
    if (m_resize.pending)
    {
        if (m_resize.CanReset(::GetTickCount()))
        {
            const UINT width = m_resize.width, height = m_resize.height;
            m_d3dpp.BackBufferWidth = width;
            m_d3dpp.BackBufferHeight = height;
            if (SUCCEEDED(Resize3DEnvironment()) &&
                m_resize.width == width && m_resize.height == height)
                m_resize.pending = false;
        }
        if (m_resize.pending) { ::Sleep(10); return S_OK; }
    }
    if (m_resize.suspended || m_resize.sizing) return S_OK;
    // Leave the original simulation and normal rendering untouched.
    return CD3DApplication::Render3DEnvironment();
}
