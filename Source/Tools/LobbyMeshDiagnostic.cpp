#include <windows.h>
#include <d3dx9.h>
#include <cstdio>
#include <vector>
#include <fstream>
struct TangentVertex { D3DXVECTOR3 pos,normal; DWORD color; D3DXVECTOR2 uv; D3DXVECTOR3 tangent; };
struct PackedVertex { D3DXVECTOR3 pos; short normal[3],tangent[3]; DWORD color; D3DXVECTOR2 uv; };
static_assert(sizeof(PackedVertex)==36,"Game vertex layout");
void table(const char* name,ID3DXMesh* mesh){
 DWORD n=0;mesh->GetAttributeTable(NULL,&n);std::vector<D3DXATTRIBUTERANGE> ranges(n);
 if(n)mesh->GetAttributeTable(ranges.data(),&n);
 printf("%s vertices=%lu faces=%lu ranges=%lu stride=%lu\n",name,mesh->GetNumVertices(),mesh->GetNumFaces(),n,mesh->GetNumBytesPerVertex());
 for(auto &r:ranges)printf(" range %lu vertex %lu+%lu face %lu+%lu\n",r.AttribId,r.VertexStart,r.VertexCount,r.FaceStart,r.FaceCount);
}
int main(int argc,char** argv){
 bool preserve=argc>1;
 HWND w=CreateWindowA("STATIC","GS lobby diagnostic",WS_OVERLAPPED,0,0,64,64,NULL,NULL,GetModuleHandle(NULL),NULL);
 auto api=Direct3DCreate9(D3D_SDK_VERSION);D3DPRESENT_PARAMETERS pp={};pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.hDeviceWindow=w;pp.BackBufferWidth=384;pp.BackBufferHeight=192;pp.BackBufferFormat=D3DFMT_X8R8G8B8;
 IDirect3DDevice9* dev=NULL;HRESULT hr=api->CreateDevice(0,D3DDEVTYPE_HAL,w,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&dev);printf("device=%08lx\n",hr);if(FAILED(hr))return 1;
 std::ifstream f("D:\\srcgs\\Client_Player_x64\\Data\\Map\\cha_select.wld0",std::ios::binary);std::vector<char>d((std::istreambuf_iterator<char>(f)),{});
 ID3DXMesh *mesh=NULL;hr=D3DXCreateMeshFVF(4,6,D3DXMESH_MANAGED,0x152,dev,&mesh);printf("mesh=%08lx\n",hr);if(FAILED(hr))return 2;
 void *p=NULL;mesh->LockVertexBuffer(0,&p);memcpy(p,d.data()+420,216);mesh->UnlockVertexBuffer();mesh->LockIndexBuffer(0,&p);memcpy(p,d.data()+636,24);mesh->UnlockIndexBuffer();table("source",mesh);
 D3DVERTEXELEMENT9 decl[]={
 {0,0,D3DDECLTYPE_FLOAT3,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_POSITION,0},
 {0,12,D3DDECLTYPE_FLOAT3,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_NORMAL,0},
 {0,24,D3DDECLTYPE_D3DCOLOR,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_COLOR,0},
 {0,28,D3DDECLTYPE_FLOAT2,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_TEXCOORD,0},
 {0,36,D3DDECLTYPE_FLOAT3,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_TANGENT,0},D3DDECL_END()};
 ID3DXMesh *clone=NULL,*tangent=NULL,*compressed=NULL;hr=mesh->CloneMesh(mesh->GetOptions(),decl,dev,&clone);printf("clone=%08lx\n",hr);table("clone",clone);
 hr=D3DXComputeTangentFrameEx(clone,D3DDECLUSAGE_TEXCOORD,0,D3DDECLUSAGE_TANGENT,0,D3DX_DEFAULT,0,D3DDECLUSAGE_NORMAL,0,0,NULL,-1,0,-1,&tangent,NULL);printf("tangent=%08lx\n",hr);if(FAILED(hr))return 3;table("tangent",tangent);
 DWORD n=0;clone->GetAttributeTable(NULL,&n);std::vector<D3DXATTRIBUTERANGE> ranges(n);if(n)clone->GetAttributeTable(ranges.data(),&n);
 if(!preserve || n)hr=tangent->SetAttributeTable(ranges.data(),n);
 else hr=tangent->OptimizeInplace(D3DXMESHOPT_ATTRSORT,NULL,NULL,NULL,NULL);
 printf("restore table=%08lx preserve=%d\n",hr,preserve);
 hr=tangent->CloneMeshFVF(tangent->GetOptions(),0x152,dev,&compressed);printf("compression clone=%08lx\n",hr);table("compressed",compressed);
 compressed->GetAttributeTable(NULL,&n);
 if(preserve && n!=1)return 4;
 TangentVertex* src=NULL;PackedVertex* dst=NULL;tangent->LockVertexBuffer(0,(void**)&src);compressed->LockVertexBuffer(0,(void**)&dst);
 for(DWORD i=0;i<tangent->GetNumVertices();++i){
  dst[i].pos=src[i].pos;dst[i].color=src[i].color;dst[i].uv=src[i].uv;D3DXVECTOR3 v;
  D3DXVec3Normalize(&v,&src[i].normal);for(int j=0;j<3;++j)dst[i].normal[j]=short(v[j]*32767.f);
  D3DXVec3Normalize(&v,&src[i].tangent);for(int j=0;j<3;++j)dst[i].tangent[j]=short(v[j]*32767.f);
 }
 compressed->UnlockVertexBuffer();tangent->UnlockVertexBuffer();
 D3DVERTEXELEMENT9 packedDecl[]={
 {0,0,D3DDECLTYPE_FLOAT3,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_POSITION,0},
 {0,12,D3DDECLTYPE_SHORT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_TEXCOORD,0},
 {0,20,D3DDECLTYPE_SHORT2,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_TEXCOORD,1},
 {0,24,D3DDECLTYPE_D3DCOLOR,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_COLOR,0},
 {0,28,D3DDECLTYPE_FLOAT2,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_TEXCOORD,2},D3DDECL_END()};
 IDirect3DVertexDeclaration9* vd=NULL;dev->CreateVertexDeclaration(packedDecl,&vd);dev->SetVertexDeclaration(vd);
 IDirect3DVertexBuffer9* vb=NULL;IDirect3DIndexBuffer9* ib=NULL;compressed->GetVertexBuffer(&vb);compressed->GetIndexBuffer(&ib);dev->SetStreamSource(0,vb,0,36);dev->SetIndices(ib);
 ID3DXEffect* fx=NULL;ID3DXBuffer* errors=NULL;
 hr=D3DXCreateEffectFromFileA(dev,"emissive-color.fx",NULL,NULL,D3DXFX_NOT_CLONEABLE|(1u<<12),NULL,&fx,&errors);printf("effect=%08lx\n",hr);if(errors)printf("%s\n",(char*)errors->GetBufferPointer());if(FAILED(hr))return 5;
 IDirect3DTexture9* tex=NULL;hr=D3DXCreateTextureFromFileA(dev,"D:\\srcgs\\Client_Player_x64\\Textures\\cha_select\\school_img_20120110.dds",&tex);printf("texture=%08lx\n",hr);if(FAILED(hr))return 6;fx->SetTexture("Texture_0",tex);
 D3DXMATRIX world,view,proj,wvp;D3DXMatrixIdentity(&world);D3DXMatrixTranslation(&view,0,0,600);D3DXMatrixOrthoOffCenterLH(&proj,-180,160,-56.9f,112.5f,1,200);wvp=view*proj;fx->SetMatrixTranspose("g_matWorld",&world);fx->SetMatrixTranspose("g_matWVP",&wvp);
 D3DXVECTOR4 dir(0,0,1,1),white(1,1,1,1),camera(0,0,-600,1),fog(1000,500,1,1);fx->SetVector("g_vLightDir",&dir);fx->SetVector("g_vLightDiffuse",&white);fx->SetVector("g_vCameraFrom",&camera);fx->SetVector("g_vFog",&fog);
 dev->SetRenderState(D3DRS_FOGENABLE,FALSE);dev->SetRenderState(D3DRS_ZENABLE,FALSE);dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
 dev->Clear(0,NULL,D3DCLEAR_TARGET,0xff000000,1,0);dev->BeginScene();UINT passes=0;fx->Begin(&passes,0);fx->BeginPass(0);
 if(n){ranges.resize(n);compressed->GetAttributeTable(ranges.data(),&n);auto r=ranges[0];hr=dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,r.VertexStart,r.VertexCount,r.FaceStart*3,r.FaceCount);printf("draw=%08lx\n",hr);}else printf("missing draw range: legacy path has no valid subset\n");
 fx->EndPass();fx->End();dev->EndScene();IDirect3DSurface9 *target=NULL,*readback=NULL;dev->GetRenderTarget(0,&target);dev->CreateOffscreenPlainSurface(384,192,D3DFMT_X8R8G8B8,D3DPOOL_SYSTEMMEM,&readback,NULL);hr=dev->GetRenderTargetData(target,readback);if(FAILED(hr))return 7;
 D3DLOCKED_RECT rect={};readback->LockRect(&rect,NULL,D3DLOCK_READONLY);unsigned bright=0;for(int y=0;y<192;++y)for(int x=0;x<384;++x)if((*(DWORD*)((BYTE*)rect.pBits+y*rect.Pitch+x*4)&0xffffff)!=0)++bright;readback->UnlockRect();printf("nonblack pixels=%u/73728\n",bright);
 D3DXSaveSurfaceToFileA(preserve?"lobby-mesh-fixed.png":"lobby-mesh-legacy.png",D3DXIFF_PNG,readback,NULL,NULL);
 if(preserve && bright<70000)return 8;
 return 0;
}
