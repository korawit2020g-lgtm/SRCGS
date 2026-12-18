#pragma once

#include "../../EngineLib/DxMeshs/SkinMesh/DxSkinChar.h"
#include "../../EngineLib/DxMeshs/SkinMesh/DxSkeletonMaintain.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include <d3d9.h>
#include <d3dx9.h>
#include <windows.h>
#include <vector>
#include <string>
#include <cstdio>
#include <cmath>

namespace gsfeature
{
	// Renders the Blender 5.2 sculpted 3D Angler Shop Diorama (rod rack, fish barrel,
	// bait crate + open tackle box, bamboo glowing lantern, 3D fish signpost) and
	// Master Angler woven bamboo sunhat attached to NPC 106/0 (ลุงสมชาย ปรมาจารย์นักตกปลา).
	class FishingNpcDioramaRenderer
	{
	private:
		struct MeshVert
		{
			float x, y, z;
			float nx, ny, nz;
			float u, v;
			static const DWORD FVF = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1;
		};

		struct GlowVert
		{
			float x, y, z;
			DWORD color;
			float u, v;
			static const DWORD FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;
		};

		struct GpuMesh
		{
			LPDIRECT3DVERTEXBUFFER9 pVB;
			LPDIRECT3DINDEXBUFFER9  pIB;
			LPDIRECT3DTEXTURE9      pTex;
			UINT                    numVerts;
			UINT                    numTris;
			bool                    bAttempted;

			GpuMesh()
				: pVB(NULL), pIB(NULL), pTex(NULL)
				, numVerts(0), numTris(0), bAttempted(false)
			{}

			void Release()
			{
				if (pVB)  { pVB->Release();  pVB = NULL; }
				if (pIB)  { pIB->Release();  pIB = NULL; }
				if (pTex) { pTex->Release(); pTex = NULL; }
				numVerts = 0;
				numTris = 0;
				bAttempted = false;
			}
		};

		struct SavedState
		{
			DWORD lighting, zenable, zwrite, cull, alphablend, srcblend, dstblend, alphatest, fog;
			DWORD colorop0, colorarg1, colorarg2, alphaop0, alphaarg1, alphaarg2, tfactor;
			D3DXMATRIX world;

			void Capture(LPDIRECT3DDEVICEQ dev)
			{
				dev->GetRenderState(D3DRS_LIGHTING, &lighting);
				dev->GetRenderState(D3DRS_ZENABLE, &zenable);
				dev->GetRenderState(D3DRS_ZWRITEENABLE, &zwrite);
				dev->GetRenderState(D3DRS_CULLMODE, &cull);
				dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &alphablend);
				dev->GetRenderState(D3DRS_SRCBLEND, &srcblend);
				dev->GetRenderState(D3DRS_DESTBLEND, &dstblend);
				dev->GetRenderState(D3DRS_ALPHATESTENABLE, &alphatest);
				dev->GetRenderState(D3DRS_FOGENABLE, &fog);
				dev->GetRenderState(D3DRS_TEXTUREFACTOR, &tfactor);
				dev->GetTextureStageState(0, D3DTSS_COLOROP, &colorop0);
				dev->GetTextureStageState(0, D3DTSS_COLORARG1, &colorarg1);
				dev->GetTextureStageState(0, D3DTSS_COLORARG2, &colorarg2);
				dev->GetTextureStageState(0, D3DTSS_ALPHAOP, &alphaop0);
				dev->GetTextureStageState(0, D3DTSS_ALPHAARG1, &alphaarg1);
				dev->GetTextureStageState(0, D3DTSS_ALPHAARG2, &alphaarg2);
				dev->GetTransform(D3DTS_WORLD, &world);
			}

			void Restore(LPDIRECT3DDEVICEQ dev)
			{
				dev->SetTransform(D3DTS_WORLD, &world);
				dev->SetRenderState(D3DRS_LIGHTING, lighting);
				dev->SetRenderState(D3DRS_ZENABLE, zenable);
				dev->SetRenderState(D3DRS_ZWRITEENABLE, zwrite);
				dev->SetRenderState(D3DRS_CULLMODE, cull);
				dev->SetRenderState(D3DRS_ALPHABLENDENABLE, alphablend);
				dev->SetRenderState(D3DRS_SRCBLEND, srcblend);
				dev->SetRenderState(D3DRS_DESTBLEND, dstblend);
				dev->SetRenderState(D3DRS_ALPHATESTENABLE, alphatest);
				dev->SetRenderState(D3DRS_FOGENABLE, fog);
				dev->SetRenderState(D3DRS_TEXTUREFACTOR, tfactor);
				dev->SetTextureStageState(0, D3DTSS_COLOROP, colorop0);
				dev->SetTextureStageState(0, D3DTSS_COLORARG1, colorarg1);
				dev->SetTextureStageState(0, D3DTSS_COLORARG2, colorarg2);
				dev->SetTextureStageState(0, D3DTSS_ALPHAOP, alphaop0);
				dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, alphaarg1);
				dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, alphaarg2);
				dev->SetTexture(0, NULL);
			}
		};

		LPDIRECT3DDEVICEQ m_pDevice;
		std::string       m_strBaseDir;
		GpuMesh           m_stall;
		GpuMesh           m_hat;
		LPDIRECT3DTEXTURE9 m_pTexGlow;
		bool              m_bTriedGlow;

		FishingNpcDioramaRenderer()
			: m_pDevice(NULL)
			, m_pTexGlow(NULL)
			, m_bTriedGlow(false)
		{}

		~FishingNpcDioramaRenderer()
		{
			ReleaseAll();
		}

		void ReleaseAll()
		{
			m_stall.Release();
			m_hat.Release();
			if (m_pTexGlow) { m_pTexGlow->Release(); m_pTexGlow = NULL; }
			m_bTriedGlow = false;
			m_pDevice = NULL;
		}

		const std::string& GetBaseDir()
		{
			if (!m_strBaseDir.empty())
				return m_strBaseDir;
			char szExe[MAX_PATH] = { 0 };
			GetModuleFileNameA(NULL, szExe, MAX_PATH);
			char* pSlash = strrchr(szExe, '\\');
			if (pSlash) *(pSlash + 1) = '\0';
			m_strBaseDir = std::string(szExe) + "Data\\GUI\\CustomEffects\\Fishing\\";
			return m_strBaseDir;
		}

		bool EnsureMeshLoaded(LPDIRECT3DDEVICEQ dev, GpuMesh& slot, const char* meshFile, const char* texFile)
		{
			if (m_pDevice != dev)
			{
				ReleaseAll();
				m_pDevice = dev;
			}
			if (slot.bAttempted)
				return (slot.pVB != NULL && slot.pIB != NULL && slot.numTris > 0);
			slot.bAttempted = true;

			const std::string fullMesh = GetBaseDir() + meshFile;
			FILE* fp = NULL;
			if (fopen_s(&fp, fullMesh.c_str(), "rb") != 0 || !fp)
				return false;

			char magic[4] = { 0 };
			UINT nVerts = 0, nIndices = 0;
			float fScale = 1.0f;
			if (fread(magic, 1, 4, fp) != 4 || memcmp(magic, "GSM1", 4) != 0 ||
				fread(&nVerts, 4, 1, fp) != 1 ||
				fread(&nIndices, 4, 1, fp) != 1 ||
				fread(&fScale, 4, 1, fp) != 1 ||
				nVerts == 0 || nIndices < 3 || nVerts > 200000 || nIndices > 600000)
			{
				fclose(fp);
				return false;
			}

			struct FileVert { float x, y, z, nx, ny, nz, u, v, bend; };
			std::vector<FileVert> rawV(nVerts);
			std::vector<UINT> rawI(nIndices);
			const bool bOk =
				(fread(&rawV[0], sizeof(FileVert), nVerts, fp) == nVerts) &&
				(fread(&rawI[0], sizeof(UINT), nIndices, fp) == nIndices);
			fclose(fp);
			if (!bOk)
				return false;

			if (FAILED(dev->CreateVertexBuffer(
				nVerts * sizeof(MeshVert),
				D3DUSAGE_WRITEONLY,
				MeshVert::FVF,
				D3DPOOL_MANAGED,
				&slot.pVB,
				NULL)))
			{
				return false;
			}

			MeshVert* pDstV = NULL;
			if (SUCCEEDED(slot.pVB->Lock(0, 0, reinterpret_cast<void**>(&pDstV), 0)))
			{
				for (UINT i = 0; i < nVerts; ++i)
				{
					pDstV[i].x = rawV[i].x;
					pDstV[i].y = rawV[i].y;
					pDstV[i].z = rawV[i].z;
					pDstV[i].nx = rawV[i].nx;
					pDstV[i].ny = rawV[i].ny;
					pDstV[i].nz = rawV[i].nz;
					pDstV[i].u = rawV[i].u;
					pDstV[i].v = rawV[i].v;
				}
				slot.pVB->Unlock();
			}

			if (FAILED(dev->CreateIndexBuffer(
				nIndices * sizeof(UINT),
				D3DUSAGE_WRITEONLY,
				D3DFMT_INDEX32,
				D3DPOOL_MANAGED,
				&slot.pIB,
				NULL)))
			{
				slot.Release();
				slot.bAttempted = true;
				return false;
			}

			UINT* pDstI = NULL;
			if (SUCCEEDED(slot.pIB->Lock(0, 0, reinterpret_cast<void**>(&pDstI), 0)))
			{
				memcpy(pDstI, &rawI[0], nIndices * sizeof(UINT));
				slot.pIB->Unlock();
			}

			slot.numVerts = nVerts;
			slot.numTris = nIndices / 3;

			const std::string fullTex = GetBaseDir() + texFile;
			D3DXCreateTextureFromFileExA(
				dev, fullTex.c_str(),
				D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
				D3DFMT_UNKNOWN, D3DPOOL_MANAGED,
				D3DX_DEFAULT, D3DX_DEFAULT, 0, NULL, NULL,
				&slot.pTex);

			return true;
		}

		LPDIRECT3DTEXTURE9 EnsureGlowTex(LPDIRECT3DDEVICEQ dev)
		{
			if (m_pDevice != dev)
			{
				ReleaseAll();
				m_pDevice = dev;
			}
			if (!m_bTriedGlow)
			{
				m_bTriedGlow = true;
				const std::string path = GetBaseDir() + "fishing_vfx_glow.png";
				D3DXCreateTextureFromFileExA(
					dev, path.c_str(),
					D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
					D3DFMT_UNKNOWN, D3DPOOL_MANAGED,
					D3DX_DEFAULT, D3DX_DEFAULT, 0, NULL, NULL,
					&m_pTexGlow);
			}
			return m_pTexGlow;
		}

		static void BuildBasis(const D3DXVECTOR3& vPos, const D3DXVECTOR3& vDir, D3DXMATRIX& outMat)
		{
			D3DXVECTOR3 vFwd(vDir.x, 0.0f, vDir.z);
			if (D3DXVec3LengthSq(&vFwd) < 0.0001f)
				vFwd = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
			else
				D3DXVec3Normalize(&vFwd, &vFwd);

			D3DXVECTOR3 vUp(0.0f, 1.0f, 0.0f);
			D3DXVECTOR3 vRight;
			D3DXVec3Cross(&vRight, &vUp, &vFwd);
			D3DXVec3Normalize(&vRight, &vRight);

			D3DXMatrixIdentity(&outMat);
			outMat._11 = vRight.x; outMat._12 = vRight.y; outMat._13 = vRight.z;
			outMat._21 = vUp.x;    outMat._22 = vUp.y;    outMat._23 = vUp.z;
			outMat._31 = vFwd.x;   outMat._32 = vFwd.y;   outMat._33 = vFwd.z;
			outMat._41 = vPos.x;   outMat._42 = vPos.y;   outMat._43 = vPos.z;
		}

		static const DxBoneTransMaintain* FindHeadBone(const DxSkinChar* pSkinChar)
		{
			if (!pSkinChar) return NULL;
			const DxSkeletonMaintain* pSkel = pSkinChar->GetSkeletonMaintain();
			if (!pSkel || !pSkel->IsActiveBone()) return NULL;
			static const char* const kNames[] = { "Bip01_Head", "Bip01 Head", "Bip01_HeadNub", "Bip01 HeadNub" };
			for (int i = 0; i < 4; ++i)
			{
				const DxBoneTransMaintain* pB = pSkel->FindBone(kNames[i]);
				if (pB) return pB;
			}
			return NULL;
		}

		static void DrawGpuMesh(LPDIRECT3DDEVICEQ dev, const GpuMesh& m, const D3DXMATRIX& matWorld)
		{
			if (!m.pVB || !m.pIB || m.numTris == 0)
				return;
			dev->SetTransform(D3DTS_WORLD, &matWorld);
			dev->SetTexture(0, m.pTex);
			dev->SetFVF(MeshVert::FVF);
			dev->SetStreamSource(0, m.pVB, 0, sizeof(MeshVert));
			dev->SetIndices(m.pIB);
			dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, m.numVerts, 0, m.numTris);
		}

	public:
		static FishingNpcDioramaRenderer& Instance()
		{
			static FishingNpcDioramaRenderer s_inst;
			return s_inst;
		}

		// Called from GLCrowClient::Render for Master Angler NPC (106/0)
		void RenderOpaque(
			LPDIRECT3DDEVICEQ pd3dDevice,
			const D3DXVECTOR3& vPos,
			const D3DXVECTOR3& vDir,
			const DxSkinChar* pSkinChar)
		{
			if (!pd3dDevice)
				return;

			const bool bStallOk = EnsureMeshLoaded(pd3dDevice, m_stall, "fishing_npc_stall.gsmesh", "fishing_npc_stall.png");
			const bool bHatOk   = EnsureMeshLoaded(pd3dDevice, m_hat,   "fishing_npc_hat.gsmesh",   "fishing_npc_hat.png");
			if (!bStallOk && !bHatOk)
				return;

			SavedState saved;
			saved.Capture(pd3dDevice);

			pd3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
			pd3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
			pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB(255, 248, 244, 236));
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

			// 1. Render surrounding 3D Fishing Shop Diorama
			if (bStallOk)
			{
				D3DXMATRIX matStall;
				BuildBasis(vPos, vDir, matStall);
				DrawGpuMesh(pd3dDevice, m_stall, matStall);
			}

			// 2. Render Master Angler Woven Bamboo Hat on NPC's head
			if (bHatOk)
			{
				D3DXVECTOR3 vHatPos(vPos.x, vPos.y + 16.5f, vPos.z);
				const DxBoneTransMaintain* pHead = FindHeadBone(pSkinChar);
				if (pHead)
				{
					vHatPos.x = pHead->m_matCombined._41;
					vHatPos.y = pHead->m_matCombined._42 + 1.85f;
					vHatPos.z = pHead->m_matCombined._43;
				}
				D3DXMATRIX matHat;
				BuildBasis(vHatPos, vDir, matHat);
				DrawGpuMesh(pd3dDevice, m_hat, matHat);
			}

			saved.Restore(pd3dDevice);
		}

		// Called from GLCrowClient::RenderSoftAlpha for Master Angler NPC (106/0)
		// Adds warm breathing lantern glow halo + subtle cyan Dragon Pearl shimmer in tackle box.
		void RenderGlow(
			LPDIRECT3DDEVICEQ pd3dDevice,
			const D3DXVECTOR3& vPos,
			const D3DXVECTOR3& vDir)
		{
			if (!pd3dDevice)
				return;

			LPDIRECT3DTEXTURE9 pGlow = EnsureGlowTex(pd3dDevice);
			if (!pGlow)
				return;

			D3DXMATRIX matStall;
			BuildBasis(vPos, vDir, matStall);

			// Exact lantern center & dragon pearl center in local DX9 coordinates (scale = 11.0)
			// Lantern in Blender: (0.36, -1.08) + rotZ(10deg)*(0, 0.54, 1.66) => (0.266, -0.548, 1.66)
			D3DXVECTOR3 vLanternLocal(0.266f * 11.0f, 1.66f * 11.0f, -0.548f * 11.0f);
			D3DXVECTOR3 vPearlLocal(1.52f * 11.0f, 0.56f * 11.0f, -0.42f * 11.0f);

			D3DXVECTOR3 vLanternWorld, vPearlWorld;
			D3DXVec3TransformCoord(&vLanternWorld, &vLanternLocal, &matStall);
			D3DXVec3TransformCoord(&vPearlWorld, &vPearlLocal, &matStall);

			D3DXMATRIX matView;
			pd3dDevice->GetTransform(D3DTS_VIEW, &matView);
			D3DXVECTOR3 camRight(matView._11, matView._21, matView._31);
			D3DXVECTOR3 camUp(matView._12, matView._22, matView._32);
			D3DXVec3Normalize(&camRight, &camRight);
			D3DXVec3Normalize(&camUp, &camUp);

			const float tSec = static_cast<float>(GetTickCount64() % 600000ULL) * 0.001f;
			const float pulse = 0.84f + 0.16f * sinf(tSec * 2.6f);
			const float pearlPulse = 0.72f + 0.28f * sinf(tSec * 3.8f + 1.1f);

			SavedState saved;
			saved.Capture(pd3dDevice);

			D3DXMATRIX matId;
			D3DXMatrixIdentity(&matId);
			pd3dDevice->SetTransform(D3DTS_WORLD, &matId);
			pd3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
			pd3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
			pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
			pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
			pd3dDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
			pd3dDevice->SetTexture(0, pGlow);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			pd3dDevice->SetFVF(GlowVert::FVF);

			auto drawBillboard = [&](const D3DXVECTOR3& c, float halfSz, DWORD col) {
				const D3DXVECTOR3 rx = camRight * halfSz;
				const D3DXVECTOR3 uy = camUp * halfSz;
				const D3DXVECTOR3 p0 = c - rx + uy;
				const D3DXVECTOR3 p1 = c + rx + uy;
				const D3DXVECTOR3 p2 = c - rx - uy;
				const D3DXVECTOR3 p3 = c + rx - uy;
				GlowVert q[4] = {
					{ p0.x, p0.y, p0.z, col, 0.0f, 0.0f },
					{ p1.x, p1.y, p1.z, col, 1.0f, 0.0f },
					{ p2.x, p2.y, p2.z, col, 0.0f, 1.0f },
					{ p3.x, p3.y, p3.z, col, 1.0f, 1.0f },
				};
				pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(GlowVert));
			};

			// Warm golden-amber lantern halo
			const BYTE aLan = static_cast<BYTE>(150.0f * pulse);
			drawBillboard(vLanternWorld, 6.2f * (0.96f + 0.04f * pulse), D3DCOLOR_ARGB(aLan, 255, 192, 82));

			// Subtle cyan Dragon Pearl glow in open tackle box
			const BYTE aPearl = static_cast<BYTE>(105.0f * pearlPulse);
			drawBillboard(vPearlWorld, 2.6f, D3DCOLOR_ARGB(aPearl, 64, 232, 255));

			saved.Restore(pd3dDevice);
		}
	};
}
