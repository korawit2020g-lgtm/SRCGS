#include <windows.h>
#include <d3dx9.h>
#include <cstdio>
#include <vector>
#include <map>
#include <string>
#include <cstring>
struct Frame : D3DXFRAME { D3DXMATRIX combined; };
struct Alloc : ID3DXAllocateHierarchy {
 std::vector<D3DXMESHCONTAINER*> meshes;
 HRESULT STDMETHODCALLTYPE CreateFrame(LPCSTR name, LPD3DXFRAME* out) {
  auto f=new Frame(); memset(f,0,sizeof(*f)); f->Name=name?_strdup(name):NULL; D3DXMatrixIdentity(&f->TransformationMatrix); *out=f; return S_OK;
 }
 HRESULT STDMETHODCALLTYPE CreateMeshContainer(LPCSTR name,const D3DXMESHDATA* data,const D3DXMATERIAL* mat,const D3DXEFFECTINSTANCE*,DWORD n,const DWORD* adj,LPD3DXSKININFO skin,LPD3DXMESHCONTAINER* out) {
  auto m=new D3DXMESHCONTAINER(); memset(m,0,sizeof(*m)); m->Name=name?_strdup(name):NULL;m->MeshData=*data;data->pMesh->AddRef();m->NumMaterials=n;m->pAdjacency=new DWORD[data->pMesh->GetNumFaces()*3];memcpy(m->pAdjacency,adj,data->pMesh->GetNumFaces()*12);m->pSkinInfo=skin;if(skin)skin->AddRef();meshes.push_back(m);*out=m;
  printf("mesh %s vertices=%lu faces=%lu fvf=%lx stride=%lu materials=%lu bones=%lu\n",name?name:"",data->pMesh->GetNumVertices(),data->pMesh->GetNumFaces(),data->pMesh->GetFVF(),data->pMesh->GetNumBytesPerVertex(),n,skin?skin->GetNumBones():0);
  for(DWORD i=0;i<n;++i)printf(" texture %s\n",mat[i].pTextureFilename?mat[i].pTextureFilename:"");
  return S_OK;
 }
 HRESULT STDMETHODCALLTYPE DestroyFrame(LPD3DXFRAME) { return S_OK; }
 HRESULT STDMETHODCALLTYPE DestroyMeshContainer(LPD3DXMESHCONTAINER) {return S_OK;}
};
void transforms(D3DXFRAME* f,const D3DXMATRIX& parent,std::map<std::string,D3DXMATRIX>& bones) {
 if(!f)return;auto x=static_cast<Frame*>(f);x->combined=f->TransformationMatrix*parent;if(f->Name)bones[f->Name]=x->combined;transforms(f->pFrameFirstChild,x->combined,bones);transforms(f->pFrameSibling,parent,bones);
}
int main() {
 HWND w=CreateWindowA("STATIC","Monster model diagnostic",WS_OVERLAPPED,0,0,64,64,NULL,NULL,GetModuleHandle(NULL),NULL);
 auto api=Direct3DCreate9(D3D_SDK_VERSION);D3DPRESENT_PARAMETERS pp={};pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.hDeviceWindow=w;pp.BackBufferWidth=384;pp.BackBufferHeight=384;pp.BackBufferFormat=D3DFMT_X8R8G8B8;
 IDirect3DDevice9* dev=NULL;HRESULT hr=api->CreateDevice(0,D3DDEVTYPE_HAL,w,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&dev);printf("device=%08lx\n",hr);if(FAILED(hr))return 1;
 Alloc alloc,skelAlloc;D3DXFRAME *root=NULL,*skel=NULL;hr=D3DXLoadMeshHierarchyFromXA("D:\\srcgs\\Client_Player_x64\\Data\\Skin\\s_mob_cw01.X",D3DXMESH_MANAGED,dev,&alloc,NULL,&root,NULL);printf("skin load=%08lx\n",hr);if(FAILED(hr))return 2;
 hr=D3DXLoadMeshHierarchyFromXA("D:\\srcgs\\Client_Player_x64\\Data\\Skeleton\\b_mob_cw_01.X",D3DXMESH_MANAGED,dev,&skelAlloc,NULL,&skel,NULL);printf("skeleton load=%08lx\n",hr);if(FAILED(hr))return 3;
 D3DXMATRIX identity;D3DXMatrixIdentity(&identity);std::map<std::string,D3DXMATRIX>bones;transforms(skel,identity,bones);printf("skeleton frames=%zu\n",bones.size());
 dev->Clear(0,NULL,D3DCLEAR_TARGET,0xff102030,1,0);dev->BeginScene();
 D3DXMATRIX world,view,proj;D3DXMatrixIdentity(&world);D3DXVECTOR3 eye(38,25,-50),at(0,10,0),up(0,1,0);D3DXMatrixLookAtLH(&view,&eye,&at,&up);D3DXMatrixOrthoLH(&proj,40,40,1,200);dev->SetTransform(D3DTS_WORLD,&world);dev->SetTransform(D3DTS_VIEW,&view);dev->SetTransform(D3DTS_PROJECTION,&proj);dev->SetVertexShader(NULL);dev->SetPixelShader(NULL);dev->SetRenderState(D3DRS_LIGHTING,FALSE);dev->SetRenderState(D3DRS_ZENABLE,FALSE);dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
 IDirect3DTexture9* tex=NULL;hr=D3DXCreateTextureFromFileA(dev,"D:\\srcgs\\Client_Player_x64\\Textures\\mob\\crow256.dds",&tex);printf("texture=%08lx\n",hr);if(FAILED(hr))return 4;dev->SetTexture(0,tex);
 unsigned missing=0;
 for(auto m:alloc.meshes) {
  if(!m->pSkinInfo)continue;auto skin=m->pSkinInfo;DWORD n=skin->GetNumBones();std::vector<D3DXMATRIX>matrix(n);for(DWORD i=0;i<n;++i){auto name=skin->GetBoneName(i);auto found=bones.find(name);if(found==bones.end()){printf("MISSING BONE %s\n",name);++missing;matrix[i]=identity;}else matrix[i]=*skin->GetBoneOffsetMatrix(i)*found->second;}
  ID3DXMesh *cpu=NULL,*indexed=NULL;hr=m->MeshData.pMesh->CloneMeshFVF(D3DXMESH_MANAGED,D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_TEX1,dev,&cpu);if(FAILED(hr))return 5;void*src=NULL,*dst=NULL;m->MeshData.pMesh->LockVertexBuffer(D3DLOCK_READONLY,&src);cpu->LockVertexBuffer(0,&dst);hr=skin->UpdateSkinnedMesh(matrix.data(),NULL,src,dst);printf("cpu skin=%08lx\n",hr);cpu->UnlockVertexBuffer();m->MeshData.pMesh->UnlockVertexBuffer();
  dev->SetFVF(cpu->GetFVF());for(DWORD i=0;i<m->NumMaterials;++i){hr=cpu->DrawSubset(i);printf("cpu draw=%08lx\n",hr);}
  DWORD infl=0,groups=0;ID3DXBuffer*comb=NULL;hr=skin->ConvertToIndexedBlendedMesh(m->MeshData.pMesh,D3DXMESHOPT_VERTEXCACHE|D3DXMESH_MANAGED,n<60?n:60,m->pAdjacency,NULL,NULL,NULL,&infl,&groups,&comb,&indexed);printf("indexed skin=%08lx influence=%lu groups=%lu\n",hr,infl,groups);if(FAILED(hr))return 6;
  DWORD ranges=0;indexed->GetAttributeTable(NULL,&ranges);printf("indexed attributes=%lu fvf=%lx stride=%lu\n",ranges,indexed->GetFVF(),indexed->GetNumBytesPerVertex());
 }
 dev->EndScene();IDirect3DSurface9 *target=NULL,*readback=NULL;dev->GetRenderTarget(0,&target);dev->CreateOffscreenPlainSurface(384,384,D3DFMT_X8R8G8B8,D3DPOOL_SYSTEMMEM,&readback,NULL);hr=dev->GetRenderTargetData(target,readback);if(FAILED(hr))return 7;
 D3DLOCKED_RECT rect={};readback->LockRect(&rect,NULL,D3DLOCK_READONLY);unsigned pixels=0;for(int y=0;y<384;++y)for(int x=0;x<384;++x)if((*(DWORD*)((BYTE*)rect.pBits+y*rect.Pitch+x*4)&0xffffff)!=0x102030)++pixels;readback->UnlockRect();printf("model pixels=%u missing bones=%u\n",pixels,missing);D3DXSaveSurfaceToFileA("shadow-crow-cpu.png",D3DXIFF_PNG,readback,NULL,NULL);return missing||pixels<100?8:0;
}
