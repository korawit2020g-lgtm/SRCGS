#include <windows.h>
#include <d3d9.h>
#include <cstdio>
struct Vertex { float x,y,z; DWORD color; };
int main() {
    HWND window=CreateWindowA("STATIC","GS graphics diagnostic",WS_OVERLAPPED,0,0,64,64,NULL,NULL,GetModuleHandle(NULL),NULL);
    IDirect3D9* api=Direct3DCreate9(D3D_SDK_VERSION);
    D3DPRESENT_PARAMETERS pp={}; pp.Windowed=TRUE; pp.SwapEffect=D3DSWAPEFFECT_DISCARD;
    pp.hDeviceWindow=window; pp.BackBufferWidth=64; pp.BackBufferHeight=64; pp.BackBufferFormat=D3DFMT_X8R8G8B8;
    IDirect3DDevice9* device=NULL;
    HRESULT hr=api->CreateDevice(0,D3DDEVTYPE_HAL,window,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&device);
    std::printf("Hardware device: %08lx\n",hr);
    if (FAILED(hr)) return 1;
    const Vertex triangle[]={{-0.8f,-0.8f,0.5f,0xffff0000},{0,0.8f,0.5f,0xffff0000},{0.8f,-0.8f,0.5f,0xffff0000}};
    device->SetRenderState(D3DRS_LIGHTING,FALSE); device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
    device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
    device->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE);
    const D3DPOOL pools[]={D3DPOOL_SYSTEMMEM,D3DPOOL_MANAGED,D3DPOOL_DEFAULT};
    for (int i=0;i<3;++i) {
        IDirect3DVertexBuffer9* vb=NULL;
        DWORD usage=i==1?0:D3DUSAGE_DYNAMIC;
        HRESULT created=device->CreateVertexBuffer(sizeof(triangle),usage,D3DFVF_XYZ|D3DFVF_DIFFUSE,pools[i],&vb,NULL);
        HRESULT locked=E_FAIL,bound=E_FAIL,drawn=E_FAIL;
        if (SUCCEEDED(created)) {
            void* data=NULL; locked=vb->Lock(0,0,&data,0);
            if (SUCCEEDED(locked)) { memcpy(data,triangle,sizeof(triangle)); vb->Unlock(); }
            device->Clear(0,NULL,D3DCLEAR_TARGET,0xff000000,1,0);
            device->BeginScene(); bound=device->SetStreamSource(0,vb,0,sizeof(Vertex)); drawn=device->DrawPrimitive(D3DPT_TRIANGLELIST,0,1); device->EndScene();
            IDirect3DSurface9* target=NULL; IDirect3DSurface9* readback=NULL;
            device->GetRenderTarget(0,&target); device->CreateOffscreenPlainSurface(64,64,D3DFMT_X8R8G8B8,D3DPOOL_SYSTEMMEM,&readback,NULL);
            HRESULT copied=device->GetRenderTargetData(target,readback);
            D3DLOCKED_RECT rect={}; DWORD pixel=0;
            if (SUCCEEDED(copied) && SUCCEEDED(readback->LockRect(&rect,NULL,D3DLOCK_READONLY))) { pixel=*(DWORD*)((BYTE*)rect.pBits+rect.Pitch*32+32*4);readback->UnlockRect(); }
            std::printf("pool=%d create=%08lx lock=%08lx bind=%08lx draw=%08lx pixel=%08lx\n",pools[i],created,locked,bound,drawn,pixel);
            readback->Release();target->Release();vb->Release();
        } else std::printf("pool=%d create=%08lx\n",pools[i],created);
    }
    device->Release(); api->Release();DestroyWindow(window); return 0;
}
