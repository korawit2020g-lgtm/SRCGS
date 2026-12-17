#pragma once

#include "../../RanLogic/FeatureSet1/FishingProtocol.h"
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../EngineLib/DxMeshs/SkinMesh/DxSkinChar.h"
#include "../../EngineLib/DxMeshs/SkinMesh/DxSkeletonMaintain.h"
#include "../../EngineLib/DxTools/DxFontMan.h"
#include "../../EngineLib/DxTools/DxViewPort.h"
#include <d3d9.h>
#include <d3dx9.h>
#include <vector>
#include <string>
#include <fstream>
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace gsfeature
{
	class FishingVisualRenderer
	{
	private:
		struct RawMeshVert
		{
			float x, y, z;
			float nx, ny, nz;
			float u, v;
			float bendWeight;
		};

		struct DxMeshVert
		{
			float x, y, z;
			float nx, ny, nz;
			float u, v;
			enum { FVF = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1 };
		};

		struct DxLineVert
		{
			float x, y, z;
			DWORD color;
			enum { FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE };
		};

		struct DxQuad3DVert
		{
			float x, y, z;
			DWORD color;
			float u, v;
			enum { FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1 };
		};

		struct DxHudVert
		{
			float x, y, z, rhw;
			DWORD color;
			enum { FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE };
		};

		struct LoadedAsset
		{
			bool                     bAttempted;
			bool                     bLoaded;
			float                    fRodLen;
			std::vector<RawMeshVert> vecRestVerts;
			std::vector<DxMeshVert>  vecDrawVerts;
			std::vector<DWORD>       vecIndices;
			LPDIRECT3DTEXTUREQ       pTexture;

			LoadedAsset()
				: bAttempted(false)
				, bLoaded(false)
				, fRodLen(26.5f)
				, pTexture(NULL)
			{}
		};

		struct SavedDx9State
		{
			IDirect3DVertexShader9* pVS;
			IDirect3DPixelShader9*  pPS;
			IDirect3DBaseTexture9*  pTex0;
			D3DXMATRIX              matWorld;
			DWORD fvf, lighting, cull, zEnable, zWrite, alphaBlend, srcBlend, dstBlend, fog, alphaTest;
			DWORD colorOp, colorArg1, colorArg2, alphaOp, alphaArg1, alphaArg2;
			DWORD minFilter, magFilter, mipFilter;

			void Save(LPDIRECT3DDEVICEQ dev)
			{
				pVS = NULL; pPS = NULL; pTex0 = NULL;
				dev->GetVertexShader(&pVS);
				dev->GetPixelShader(&pPS);
				dev->GetTexture(0, &pTex0);
				dev->GetTransform(D3DTS_WORLD, &matWorld);
				dev->GetFVF(&fvf);
				dev->GetRenderState(D3DRS_LIGHTING, &lighting);
				dev->GetRenderState(D3DRS_CULLMODE, &cull);
				dev->GetRenderState(D3DRS_ZENABLE, &zEnable);
				dev->GetRenderState(D3DRS_ZWRITEENABLE, &zWrite);
				dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &alphaBlend);
				dev->GetRenderState(D3DRS_SRCBLEND, &srcBlend);
				dev->GetRenderState(D3DRS_DESTBLEND, &dstBlend);
				dev->GetRenderState(D3DRS_FOGENABLE, &fog);
				dev->GetRenderState(D3DRS_ALPHATESTENABLE, &alphaTest);
				dev->GetTextureStageState(0, D3DTSS_COLOROP, &colorOp);
				dev->GetTextureStageState(0, D3DTSS_COLORARG1, &colorArg1);
				dev->GetTextureStageState(0, D3DTSS_COLORARG2, &colorArg2);
				dev->GetTextureStageState(0, D3DTSS_ALPHAOP, &alphaOp);
				dev->GetTextureStageState(0, D3DTSS_ALPHAARG1, &alphaArg1);
				dev->GetTextureStageState(0, D3DTSS_ALPHAARG2, &alphaArg2);
				dev->GetSamplerState(0, D3DSAMP_MINFILTER, &minFilter);
				dev->GetSamplerState(0, D3DSAMP_MAGFILTER, &magFilter);
				dev->GetSamplerState(0, D3DSAMP_MIPFILTER, &mipFilter);
			}

			void Restore(LPDIRECT3DDEVICEQ dev)
			{
				dev->SetVertexShader(pVS);
				dev->SetPixelShader(pPS);
				dev->SetTexture(0, pTex0);
				if (pVS) pVS->Release();
				if (pPS) pPS->Release();
				if (pTex0) pTex0->Release();
				dev->SetTransform(D3DTS_WORLD, &matWorld);
				dev->SetFVF(fvf);
				dev->SetRenderState(D3DRS_LIGHTING, lighting);
				dev->SetRenderState(D3DRS_CULLMODE, cull);
				dev->SetRenderState(D3DRS_ZENABLE, zEnable);
				dev->SetRenderState(D3DRS_ZWRITEENABLE, zWrite);
				dev->SetRenderState(D3DRS_ALPHABLENDENABLE, alphaBlend);
				dev->SetRenderState(D3DRS_SRCBLEND, srcBlend);
				dev->SetRenderState(D3DRS_DESTBLEND, dstBlend);
				dev->SetRenderState(D3DRS_FOGENABLE, fog);
				dev->SetRenderState(D3DRS_ALPHATESTENABLE, alphaTest);
				dev->SetTextureStageState(0, D3DTSS_COLOROP, colorOp);
				dev->SetTextureStageState(0, D3DTSS_COLORARG1, colorArg1);
				dev->SetTextureStageState(0, D3DTSS_COLORARG2, colorArg2);
				dev->SetTextureStageState(0, D3DTSS_ALPHAOP, alphaOp);
				dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, alphaArg1);
				dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, alphaArg2);
				dev->SetSamplerState(0, D3DSAMP_MINFILTER, minFilter);
				dev->SetSamplerState(0, D3DSAMP_MAGFILTER, magFilter);
				dev->SetSamplerState(0, D3DSAMP_MIPFILTER, mipFilter);
			}
		};

		LPDIRECT3DDEVICEQ  m_pLastDevice;
		LoadedAsset        m_Rods[4];
		LoadedAsset        m_Bobber;
		LoadedAsset        m_FishSea;
		LoadedAsset        m_FishGold;
		LPDIRECT3DTEXTUREQ m_pTexRipple;
		LPDIRECT3DTEXTUREQ m_pTexSplash;
		bool               m_bWaterTexAttempted;

		FishingVisualRenderer()
			: m_pLastDevice(NULL)
			, m_pTexRipple(NULL)
			, m_pTexSplash(NULL)
			, m_bWaterTexAttempted(false)
		{}

		static std::string ResolveAssetPath(const char* fileName)
		{
			char szExe[MAX_PATH] = { 0 };
			GetModuleFileNameA(NULL, szExe, MAX_PATH);
			char* pSlash = strrchr(szExe, '\\');
			if (pSlash) *(pSlash + 1) = '\0';

			std::string p1 = std::string(szExe) + "Data\\GUI\\CustomEffects\\Fishing\\" + fileName;
			if (GetFileAttributesA(p1.c_str()) != INVALID_FILE_ATTRIBUTES)
				return p1;
			std::string p2 = std::string("Data\\GUI\\CustomEffects\\Fishing\\") + fileName;
			return p2;
		}

		static LPDIRECT3DTEXTUREQ LoadManagedTexture(LPDIRECT3DDEVICEQ dev, const char* fileName)
		{
			if (!dev || !fileName) return NULL;
			std::string fullPath = ResolveAssetPath(fileName);
			LPDIRECT3DTEXTUREQ pTex = NULL;
			HRESULT hr = D3DXCreateTextureFromFileExA(
				dev,
				fullPath.c_str(),
				D3DX_DEFAULT,
				D3DX_DEFAULT,
				D3DX_DEFAULT,
				0,
				D3DFMT_A8R8G8B8,
				D3DPOOL_MANAGED,
				D3DX_FILTER_LINEAR,
				D3DX_FILTER_LINEAR,
				0,
				NULL,
				NULL,
				&pTex);
			return SUCCEEDED(hr) ? pTex : NULL;
		}

		void EnsureAsset(LPDIRECT3DDEVICEQ dev, LoadedAsset& asset, const char* meshFile, const char* texFile)
		{
			if (asset.bAttempted) return;
			asset.bAttempted = true;

			std::string fullMesh = ResolveAssetPath(meshFile);
			std::ifstream fin(fullMesh.c_str(), std::ios::binary);
			if (fin.is_open())
			{
				char magic[4] = { 0 };
				DWORD numVerts = 0, numIndices = 0;
				float rodLen = 26.5f;
				fin.read(magic, 4);
				fin.read(reinterpret_cast<char*>(&numVerts), 4);
				fin.read(reinterpret_cast<char*>(&numIndices), 4);
				fin.read(reinterpret_cast<char*>(&rodLen), 4);

				if (memcmp(magic, "GSM1", 4) == 0 &&
					numVerts > 0 && numVerts <= 65535 &&
					numIndices > 0 && numIndices <= 200000)
				{
					asset.fRodLen = rodLen;
					asset.vecRestVerts.resize(numVerts);
					asset.vecDrawVerts.resize(numVerts);
					asset.vecIndices.resize(numIndices);
					fin.read(reinterpret_cast<char*>(asset.vecRestVerts.data()), numVerts * sizeof(RawMeshVert));
					fin.read(reinterpret_cast<char*>(asset.vecIndices.data()), numIndices * sizeof(DWORD));
					if (fin.good() || !fin.fail())
					{
						for (DWORD i = 0; i < numVerts; ++i)
						{
							const RawMeshVert& s = asset.vecRestVerts[i];
							DxMeshVert& d = asset.vecDrawVerts[i];
							d.x = s.x; d.y = s.y; d.z = s.z;
							d.nx = s.nx; d.ny = s.ny; d.nz = s.nz;
							d.u = s.u; d.v = s.v;
						}
						asset.bLoaded = true;
					}
				}
			}

			asset.pTexture = LoadManagedTexture(dev, texFile);
		}

		void EnsureAllAssets(LPDIRECT3DDEVICEQ dev)
		{
			if (!dev) return;
			if (m_pLastDevice && m_pLastDevice != dev)
			{
				ReleaseAll();
			}
			m_pLastDevice = dev;

			EnsureAsset(dev, m_Rods[0], "fishing_rod_t0.gsmesh", "fishing_rod_t0.png");
			EnsureAsset(dev, m_Rods[1], "fishing_rod_t1.gsmesh", "fishing_rod_t1.png");
			EnsureAsset(dev, m_Rods[2], "fishing_rod_t2.gsmesh", "fishing_rod_t2.png");
			EnsureAsset(dev, m_Rods[3], "fishing_rod_t3.gsmesh", "fishing_rod_t3.png");
			EnsureAsset(dev, m_Bobber, "fishing_bobber.gsmesh", "fishing_bobber.png");
			EnsureAsset(dev, m_FishSea, "fishing_fish_sea.gsmesh", "fishing_fish_sea.png");
			EnsureAsset(dev, m_FishGold, "fishing_fish_gold.gsmesh", "fishing_fish_gold.png");

			if (!m_bWaterTexAttempted)
			{
				m_bWaterTexAttempted = true;
				m_pTexRipple = LoadManagedTexture(dev, "fishing_ripple.png");
				m_pTexSplash = LoadManagedTexture(dev, "fishing_splash.png");
			}
		}

		void ReleaseAll()
		{
			for (int i = 0; i < 4; ++i)
			{
				if (m_Rods[i].pTexture) { m_Rods[i].pTexture->Release(); m_Rods[i].pTexture = NULL; }
				m_Rods[i].bAttempted = false;
				m_Rods[i].bLoaded = false;
			}
			if (m_Bobber.pTexture) { m_Bobber.pTexture->Release(); m_Bobber.pTexture = NULL; }
			m_Bobber.bAttempted = false; m_Bobber.bLoaded = false;
			if (m_FishSea.pTexture) { m_FishSea.pTexture->Release(); m_FishSea.pTexture = NULL; }
			m_FishSea.bAttempted = false; m_FishSea.bLoaded = false;
			if (m_FishGold.pTexture) { m_FishGold.pTexture->Release(); m_FishGold.pTexture = NULL; }
			m_FishGold.bAttempted = false; m_FishGold.bLoaded = false;
			if (m_pTexRipple) { m_pTexRipple->Release(); m_pTexRipple = NULL; }
			if (m_pTexSplash) { m_pTexSplash->Release(); m_pTexSplash = NULL; }
			m_bWaterTexAttempted = false;
		}

		static D3DXVECTOR3 GetRightHandPos(const DxSkinChar* pSkinChar, const D3DXVECTOR3& vCharPos, const D3DXVECTOR3& vDir)
		{
			if (pSkinChar)
			{
				const DxSkeletonMaintain* pSkel = pSkinChar->GetSkeletonMaintain();
				if (pSkel && pSkel->IsActiveBone())
				{
					const DxBoneTransMaintain* pBone = pSkel->FindBone(TSTRING(_T("Bip01 R Hand")));
					if (!pBone) pBone = pSkel->FindBone(TSTRING(_T("Bip01_R_Hand")));
					if (pBone)
					{
						D3DXVECTOR3 bonePos(
							pBone->m_matCombined._41,
							pBone->m_matCombined._42,
							pBone->m_matCombined._43);
						// Sanity check bone is near character
						const float dx = bonePos.x - vCharPos.x;
						const float dy = bonePos.y - vCharPos.y;
						const float dz = bonePos.z - vCharPos.z;
						if ((dx * dx + dy * dy + dz * dz) < 900.0f)
							return bonePos;
					}
				}
			}
			// Fallback natural right-hand position relative to character
			D3DXVECTOR3 vRight(vDir.z, 0.0f, -vDir.x);
			return D3DXVECTOR3(
				vCharPos.x + vDir.x * 2.6f + vRight.x * 1.9f,
				vCharPos.y + 10.2f,
				vCharPos.z + vDir.z * 2.6f + vRight.z * 1.9f);
		}

		static void ComputeRodKinematics(
			const SFishingVisualState& st,
			float& outPitchRad,
			float& outBendDown,
			float& outBendSide)
		{
			const float t = st.fTotalElapsed;
			const float p = (st.fPhaseDuration > 0.01f)
				? (std::max)(0.0f, (std::min)(1.0f, st.fPhaseElapsed / st.fPhaseDuration))
				: 0.0f;

			outPitchRad = 0.44f; // ~25 deg upward
			outBendDown = 1.4f;
			outBendSide = 0.0f;

			switch (st.byPhase)
			{
			case FISHING_PHASE_CASTING:
				if (p < 0.35f)
				{
					float u = p / 0.35f;
					outPitchRad = 0.44f + 0.68f * sinf(u * 1.5707963f); // whip back
					outBendDown = -2.2f * u;
				}
				else
				{
					float u = (p - 0.35f) / 0.65f;
					float ease = 1.0f - (1.0f - u) * (1.0f - u);
					outPitchRad = 1.12f - 0.80f * ease; // snap forward
					outBendDown = 3.2f * sinf(u * 3.1415926f) + 1.1f * ease;
				}
				break;

			case FISHING_PHASE_WAITING:
				outPitchRad = 0.44f + 0.025f * sinf(t * 1.8f);
				outBendDown = 1.55f + 0.30f * sinf(t * 2.1f);
				outBendSide = 0.15f * sinf(t * 1.1f);
				break;

			case FISHING_PHASE_BITING:
				// Exciting aggressive fish tug!
				outPitchRad = 0.24f - 0.08f * sinf(t * 17.0f);
				outBendDown = 5.6f + 2.7f * sinf(t * 23.0f);
				outBendSide = 1.35f * sinf(t * 29.0f);
				break;

			case FISHING_PHASE_REELING:
				outPitchRad = 0.48f + 0.36f * sinf(p * 3.1415926f);
				outBendDown = 6.2f * (1.0f - 0.72f * p) + 0.8f * sinf(t * 18.0f) * (1.0f - p);
				outBendSide = 0.6f * sinf(t * 20.0f) * (1.0f - p);
				break;

			default:
				break;
			}
		}

		static D3DXMATRIX BuildRodWorldMatrix(const D3DXVECTOR3& handPos, const D3DXVECTOR3& vDir, float pitchRad)
		{
			// Local +Z points along vDir, tilted UP by pitchRad around local +X (right vector)
			D3DXVECTOR3 fwd = vDir;
			fwd.y = 0.0f;
			float flen = D3DXVec3Length(&fwd);
			if (flen < 0.001f) fwd = D3DXVECTOR3(0, 0, 1);
			else fwd /= flen;

			D3DXVECTOR3 upWorld(0.0f, 1.0f, 0.0f);
			D3DXVECTOR3 right;
			D3DXVec3Cross(&right, &upWorld, &fwd);
			D3DXVec3Normalize(&right, &right);

			const float cp = cosf(pitchRad);
			const float sp = sinf(pitchRad);
			D3DXVECTOR3 rodFwd = fwd * cp + upWorld * sp;
			D3DXVECTOR3 rodUp = upWorld * cp - fwd * sp;

			D3DXMATRIX m;
			D3DXMatrixIdentity(&m);
			m._11 = right.x;  m._12 = right.y;  m._13 = right.z;
			m._21 = rodUp.x;  m._22 = rodUp.y;  m._23 = rodUp.z;
			m._31 = rodFwd.x; m._32 = rodFwd.y; m._33 = rodFwd.z;
			m._41 = handPos.x; m._42 = handPos.y; m._43 = handPos.z;
			return m;
		}

		static D3DXVECTOR3 ComputeCurrentBobberPos(const SFishingVisualState& st, const D3DXVECTOR3& vRodTip, const D3DXVECTOR3& vCharPos)
		{
			const float t = st.fTotalElapsed;
			const float p = (st.fPhaseDuration > 0.01f)
				? (std::max)(0.0f, (std::min)(1.0f, st.fPhaseElapsed / st.fPhaseDuration))
				: 0.0f;

			D3DXVECTOR3 base = st.vBobberPos;
			if (st.byPhase == FISHING_PHASE_CASTING)
			{
				if (p < 0.35f)
					return vRodTip + D3DXVECTOR3(0.0f, -2.0f, 0.0f);
				float u = (p - 0.35f) / 0.65f;
				D3DXVECTOR3 pos = vRodTip * (1.0f - u) + base * u;
				pos.y += sinf(u * 3.1415926f) * 9.5f;
				return pos;
			}
			else if (st.byPhase == FISHING_PHASE_WAITING)
			{
				base.y += 0.45f * sinf(t * 2.8f);
				return base;
			}
			else if (st.byPhase == FISHING_PHASE_BITING)
			{
				// Bobber plunges below surface and vibrates!
				base.y += -1.35f + 0.95f * sinf(t * 21.0f);
				base.x += 0.45f * sinf(t * 17.0f);
				base.z += 0.45f * cosf(t * 19.0f);
				return base;
			}
			else if (st.byPhase == FISHING_PHASE_REELING)
			{
				D3DXVECTOR3 target(vCharPos.x, vCharPos.y + 10.5f, vCharPos.z);
				D3DXVECTOR3 pos = base * (1.0f - p) + target * p;
				pos.y += sinf(p * 3.1415926f) * 14.5f;
				return pos;
			}
			return base;
		}

		static void DrawHudRect(LPDIRECT3DDEVICEQ dev, float x, float y, float w, float h, DWORD color)
		{
			DxHudVert v[4] = {
				{ x,     y,     0.0f, 1.0f, color },
				{ x + w, y,     0.0f, 1.0f, color },
				{ x,     y + h, 0.0f, 1.0f, color },
				{ x + w, y + h, 0.0f, 1.0f, color }
			};
			dev->SetTexture(0, NULL);
			dev->SetFVF(DxHudVert::FVF);
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DxHudVert));
		}

		static void DrawHudBorder(LPDIRECT3DDEVICEQ dev, float x, float y, float w, float h, float t, DWORD color)
		{
			DrawHudRect(dev, x, y, w, t, color);
			DrawHudRect(dev, x, y + h - t, w, t, color);
			DrawHudRect(dev, x, y, t, h, color);
			DrawHudRect(dev, x + w - t, y, t, h, color);
		}

	public:
		static FishingVisualRenderer& Instance()
		{
			static FishingVisualRenderer s_inst;
			return s_inst;
		}

		// Opaque 3D Pass: Renders Blender-sculpted Fishing Rod (with live vertex bending), 3D Bobber, 3D Leaping Fish & Line.
		void RenderOpaque(
			LPDIRECT3DDEVICEQ pd3dDevice,
			const DxSkinChar* pSkinChar,
			const D3DXVECTOR3& vCharPos,
			const SFishingVisualState& st)
		{
			if (!pd3dDevice || !st.bActive)
				return;

			EnsureAllAssets(pd3dDevice);

			const int tier = (std::max)(0, (std::min)(3, static_cast<int>(st.byRodTier)));
			LoadedAsset& rod = m_Rods[tier];

			D3DXVECTOR3 vDir(st.fDirX, 0.0f, st.fDirZ);
			if (D3DXVec3LengthSq(&vDir) < 0.0001f) vDir = D3DXVECTOR3(0, 0, 1);
			D3DXVec3Normalize(&vDir, &vDir);

			D3DXVECTOR3 handPos = GetRightHandPos(pSkinChar, vCharPos, vDir);
			float pitchRad = 0.44f, bendDown = 1.4f, bendSide = 0.0f;
			ComputeRodKinematics(st, pitchRad, bendDown, bendSide);

			D3DXMATRIX matRodWorld = BuildRodWorldMatrix(handPos, vDir, pitchRad);

			SavedDx9State saved;
			saved.Save(pd3dDevice);

			pd3dDevice->SetVertexShader(NULL);
			pd3dDevice->SetPixelShader(NULL);
			pd3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
			pd3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
			pd3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
			pd3dDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			pd3dDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			pd3dDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);

			// 1) Render Blender-sculpted Fishing Rod with live vertex-level bending!
			float rodLen = rod.bLoaded ? rod.fRodLen : 26.5f;
			if (rod.bLoaded && !rod.vecRestVerts.empty() && !rod.vecIndices.empty())
			{
				const size_t nV = rod.vecRestVerts.size();
				for (size_t i = 0; i < nV; ++i)
				{
					const RawMeshVert& s = rod.vecRestVerts[i];
					DxMeshVert& d = rod.vecDrawVerts[i];
					const float w = s.bendWeight;
					if (w > 0.0001f)
					{
						d.x = s.x + bendSide * w;
						d.y = s.y - bendDown * w;
						d.z = s.z - 0.18f * fabsf(bendDown) * w * w;
					}
					else
					{
						d.x = s.x; d.y = s.y; d.z = s.z;
					}
				}

				pd3dDevice->SetTransform(D3DTS_WORLD, &matRodWorld);
				pd3dDevice->SetTexture(0, rod.pTexture);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, rod.pTexture ? D3DTOP_SELECTARG1 : D3DTOP_SELECTARG2);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
				pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
				pd3dDevice->SetFVF(DxMeshVert::FVF);
				pd3dDevice->DrawIndexedPrimitiveUP(
					D3DPT_TRIANGLELIST,
					0,
					static_cast<UINT>(rod.vecDrawVerts.size()),
					static_cast<UINT>(rod.vecIndices.size() / 3),
					rod.vecIndices.data(),
					D3DFMT_INDEX32,
					rod.vecDrawVerts.data(),
					sizeof(DxMeshVert));
			}

			// Exact world-space tip position of the bent rod
			D3DXVECTOR3 tipLocal(bendSide, -bendDown, rodLen - 0.18f * fabsf(bendDown));
			D3DXVECTOR3 vRodTip;
			D3DXVec3TransformCoord(&vRodTip, &tipLocal, &matRodWorld);

			D3DXVECTOR3 vBobberNow = ComputeCurrentBobberPos(st, vRodTip, vCharPos);

			// 2) Render Blender-sculpted 3D Bobber
			if (m_Bobber.bLoaded && !m_Bobber.vecDrawVerts.empty())
			{
				D3DXMATRIX matBob, matTilt, matTrans;
				float tilt = (st.byPhase == FISHING_PHASE_BITING)
					? 0.45f * sinf(st.fTotalElapsed * 24.0f)
					: 0.08f * sinf(st.fTotalElapsed * 2.4f);
				D3DXMatrixRotationZ(&matTilt, tilt);
				D3DXMatrixTranslation(&matTrans, vBobberNow.x, vBobberNow.y, vBobberNow.z);
				matBob = matTilt * matTrans;

				pd3dDevice->SetTransform(D3DTS_WORLD, &matBob);
				pd3dDevice->SetTexture(0, m_Bobber.pTexture);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, m_Bobber.pTexture ? D3DTOP_SELECTARG1 : D3DTOP_SELECTARG2);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
				pd3dDevice->SetFVF(DxMeshVert::FVF);
				pd3dDevice->DrawIndexedPrimitiveUP(
					D3DPT_TRIANGLELIST,
					0,
					static_cast<UINT>(m_Bobber.vecDrawVerts.size()),
					static_cast<UINT>(m_Bobber.vecIndices.size() / 3),
					m_Bobber.vecIndices.data(),
					D3DFMT_INDEX32,
					m_Bobber.vecDrawVerts.data(),
					sizeof(DxMeshVert));
			}

			// 3) During REELING: Render Blender-sculpted 3D Leaping Fish (Sea Bass or Golden King Fish if rare!)
			if (st.byPhase == FISHING_PHASE_REELING)
			{
				LoadedAsset& fish = st.bLastRare ? m_FishGold : m_FishSea;
				if (fish.bLoaded && !fish.vecDrawVerts.empty())
				{
					const float yaw = atan2f(-vDir.x, -vDir.z);
					const float wiggle = 0.35f * sinf(st.fTotalElapsed * 26.0f);
					D3DXMATRIX matRx, matRy, matRz, matTr, matFish;
					D3DXMatrixRotationX(&matRx, -0.45f);
					D3DXMatrixRotationY(&matRy, yaw + wiggle);
					D3DXMatrixRotationZ(&matRz, 0.25f * sinf(st.fTotalElapsed * 22.0f));
					D3DXMatrixTranslation(&matTr, vBobberNow.x, vBobberNow.y - 1.5f, vBobberNow.z);
					matFish = matRz * matRx * matRy * matTr;

					pd3dDevice->SetTransform(D3DTS_WORLD, &matFish);
					pd3dDevice->SetTexture(0, fish.pTexture);
					pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, fish.pTexture ? D3DTOP_SELECTARG1 : D3DTOP_SELECTARG2);
					pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
					pd3dDevice->SetFVF(DxMeshVert::FVF);
					pd3dDevice->DrawIndexedPrimitiveUP(
						D3DPT_TRIANGLELIST,
						0,
						static_cast<UINT>(fish.vecDrawVerts.size()),
						static_cast<UINT>(fish.vecIndices.size() / 3),
						fish.vecIndices.data(),
						D3DFMT_INDEX32,
						fish.vecDrawVerts.data(),
						sizeof(DxMeshVert));
				}
			}

			// 4) Render Nylon Fishing Line (Catenary droop when waiting, taut bright line when biting/reeling!)
			{
				D3DXMATRIX matIdent;
				D3DXMatrixIdentity(&matIdent);
				pd3dDevice->SetTransform(D3DTS_WORLD, &matIdent);
				pd3dDevice->SetTexture(0, NULL);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
				pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
				pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
				pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
				pd3dDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
				pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
				pd3dDevice->SetFVF(DxLineVert::FVF);

				const DWORD lineColor = (st.byPhase == FISHING_PHASE_BITING)
					? D3DCOLOR_ARGB(235, 255, 248, 175)
					: (tier == FISHING_TIER_EVENT ? D3DCOLOR_ARGB(215, 160, 248, 255) : D3DCOLOR_ARGB(195, 232, 244, 255));

				const float sag = (st.byPhase == FISHING_PHASE_WAITING) ? 3.2f
					: (st.byPhase == FISHING_PHASE_CASTING ? 1.8f : 0.25f);

				static const int LINE_PTS = 17;
				DxLineVert lineVerts[LINE_PTS];
				for (int i = 0; i < LINE_PTS; ++i)
				{
					const float u = static_cast<float>(i) / static_cast<float>(LINE_PTS - 1);
					D3DXVECTOR3 pt = vRodTip * (1.0f - u) + vBobberNow * u;
					pt.y -= sag * 4.0f * u * (1.0f - u);
					if (st.byPhase == FISHING_PHASE_BITING)
					{
						pt.x += 0.14f * sinf(st.fTotalElapsed * 42.0f + u * 9.0f) * sinf(u * 3.1415926f);
					}
					lineVerts[i].x = pt.x;
					lineVerts[i].y = pt.y;
					lineVerts[i].z = pt.z;
					lineVerts[i].color = lineColor;
				}
				pd3dDevice->DrawPrimitiveUP(D3DPT_LINESTRIP, LINE_PTS - 1, lineVerts, sizeof(DxLineVert));
			}

			saved.Restore(pd3dDevice);
		}

		// SoftAlpha Pass: Expanding Water Ripples, Splash Spray, and Local Player Fishing HUD!
		void RenderSoftAlphaAndHud(
			LPDIRECT3DDEVICEQ pd3dDevice,
			const SFishingVisualState& st,
			bool bIsLocalPlayer)
		{
			if (!pd3dDevice)
				return;

			// Keep last-catch toast visible briefly even if stopped, otherwise exit if not active
			if (!st.bActive && (!bIsLocalPlayer || st.fLastMsgTimer <= 0.0f))
				return;

			EnsureAllAssets(pd3dDevice);

			SavedDx9State saved;
			saved.Save(pd3dDevice);

			pd3dDevice->SetVertexShader(NULL);
			pd3dDevice->SetPixelShader(NULL);
			pd3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
			pd3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
			pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
			pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
			pd3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
			pd3dDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			pd3dDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);

			// 1) World-space expanding Water Ripples & Splash at bobber location
			if (st.bActive && st.byPhase != FISHING_PHASE_CASTING && m_pTexRipple)
			{
				D3DXMATRIX matIdent;
				D3DXMatrixIdentity(&matIdent);
				pd3dDevice->SetTransform(D3DTS_WORLD, &matIdent);
				pd3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
				pd3dDevice->SetTexture(0, m_pTexRipple);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
				pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
				pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
				pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
				pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
				pd3dDevice->SetFVF(DxQuad3DVert::FVF);

				const bool bIntense = (st.byPhase == FISHING_PHASE_BITING || st.byPhase == FISHING_PHASE_REELING);
				const float speed = bIntense ? 1.85f : 0.58f;
				const float maxRad = bIntense ? 10.5f : 6.8f;
				const int ringCount = bIntense ? 3 : 2;
				const float yPlane = st.vBobberPos.y + 0.30f;

				for (int i = 0; i < ringCount; ++i)
				{
					const float ph = fmodf(st.fTotalElapsed * speed + static_cast<float>(i) / static_cast<float>(ringCount), 1.0f);
					const float rad = 1.4f + ph * maxRad;
					const float fade = sinf(ph * 3.1415926f) * (bIntense ? 0.92f : 0.58f);
					const BYTE alpha = static_cast<BYTE>((std::max)(0.0f, (std::min)(255.0f, fade * 255.0f)));
					const DWORD col = bIntense
						? D3DCOLOR_ARGB(alpha, 235, 252, 255)
						: D3DCOLOR_ARGB(alpha, 195, 238, 255);

					DxQuad3DVert q[4] = {
						{ st.vBobberPos.x - rad, yPlane, st.vBobberPos.z - rad, col, 0.0f, 0.0f },
						{ st.vBobberPos.x + rad, yPlane, st.vBobberPos.z - rad, col, 1.0f, 0.0f },
						{ st.vBobberPos.x - rad, yPlane, st.vBobberPos.z + rad, col, 0.0f, 1.0f },
						{ st.vBobberPos.x + rad, yPlane, st.vBobberPos.z + rad, col, 1.0f, 1.0f },
					};
					pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(DxQuad3DVert));
				}

				// Vertical crossed splash spray during BITING / REELING!
				if (bIntense && m_pTexSplash)
				{
					pd3dDevice->SetTexture(0, m_pTexSplash);
					const float spPh = fmodf(st.fTotalElapsed * 3.2f, 1.0f);
					const float h = 3.5f + spPh * 5.2f;
					const float w = 2.8f + spPh * 3.8f;
					const BYTE alpha = static_cast<BYTE>((1.0f - spPh) * 235.0f);
					const DWORD col = D3DCOLOR_ARGB(alpha, 240, 252, 255);

					DxQuad3DVert s1[4] = {
						{ st.vBobberPos.x - w, yPlane + h, st.vBobberPos.z, col, 0.0f, 0.0f },
						{ st.vBobberPos.x + w, yPlane + h, st.vBobberPos.z, col, 1.0f, 0.0f },
						{ st.vBobberPos.x - w, yPlane,     st.vBobberPos.z, col, 0.0f, 1.0f },
						{ st.vBobberPos.x + w, yPlane,     st.vBobberPos.z, col, 1.0f, 1.0f },
					};
					DxQuad3DVert s2[4] = {
						{ st.vBobberPos.x, yPlane + h, st.vBobberPos.z - w, col, 0.0f, 0.0f },
						{ st.vBobberPos.x, yPlane + h, st.vBobberPos.z + w, col, 1.0f, 0.0f },
						{ st.vBobberPos.x, yPlane,     st.vBobberPos.z - w, col, 0.0f, 1.0f },
						{ st.vBobberPos.x, yPlane,     st.vBobberPos.z + w, col, 1.0f, 1.0f },
					};
					pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, s1, sizeof(DxQuad3DVert));
					pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, s2, sizeof(DxQuad3DVert));
				}
			}

			// 2) Sleek Bottom-Center Ran-Rebirth Fishing HUD (Local Player Only)
			if (bIsLocalPlayer && st.bActive)
			{
				D3DVIEWPORT9 vp;
				ZeroMemory(&vp, sizeof(vp));
				if (SUCCEEDED(pd3dDevice->GetViewport(&vp)) && vp.Width >= 320 && vp.Height >= 240)
				{
					pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
					pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
					pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
					pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
					pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);

					const float panelW = 390.0f;
					const float panelH = 88.0f;
					const float px = (static_cast<float>(vp.Width) - panelW) * 0.5f;
					const float py = static_cast<float>(vp.Height) - 196.0f;

					const bool bBite = (st.byPhase == FISHING_PHASE_BITING);
					const float pulse = 0.5f + 0.5f * sinf(st.fTotalElapsed * 14.0f);

					const DWORD bgCol = bBite
						? D3DCOLOR_ARGB(220, 26, 20, 12)
						: D3DCOLOR_ARGB(205, 12, 18, 28);
					const DWORD borderCol = bBite
						? D3DCOLOR_ARGB(255, 255, static_cast<BYTE>(190 + 60 * pulse), 64)
						: D3DCOLOR_ARGB(235, 198, 162, 76);

					DrawHudRect(pd3dDevice, px, py, panelW, panelH, bgCol);
					DrawHudRect(pd3dDevice, px + 2.0f, py + 2.0f, panelW - 4.0f, 22.0f, D3DCOLOR_ARGB(170, 22, 32, 48));
					DrawHudBorder(pd3dDevice, px, py, panelW, panelH, 1.5f, borderCol);

					// Progress / Bite Timing Bar
					const float barX = px + 14.0f;
					const float barY = py + 50.0f;
					const float barW = panelW - 28.0f;
					const float barH = 12.0f;
					DrawHudRect(pd3dDevice, barX, barY, barW, barH, D3DCOLOR_ARGB(210, 8, 12, 20));
					DrawHudBorder(pd3dDevice, barX, barY, barW, barH, 1.0f, D3DCOLOR_ARGB(180, 90, 115, 145));

					float fillFrac = 0.0f;
					DWORD fillCol = D3DCOLOR_ARGB(235, 62, 168, 232);
					if (st.byPhase == FISHING_PHASE_WAITING)
					{
						fillFrac = 0.25f + 0.20f * sinf(st.fTotalElapsed * 2.4f);
						fillCol = D3DCOLOR_ARGB(220, 56, 152, 224);
					}
					else if (st.byPhase == FISHING_PHASE_BITING)
					{
						const float rem = (st.fPhaseDuration > 0.01f)
							? (std::max)(0.0f, 1.0f - (st.fPhaseElapsed / st.fPhaseDuration))
							: 0.5f;
						fillFrac = rem;
						fillCol = D3DCOLOR_ARGB(255, 255, static_cast<BYTE>(180 + 65 * pulse), 48);
					}
					else if (st.byPhase == FISHING_PHASE_REELING)
					{
						fillFrac = 1.0f;
						fillCol = D3DCOLOR_ARGB(245, 72, 225, 142);
					}
					else
					{
						fillFrac = 0.15f;
					}
					DrawHudRect(pd3dDevice, barX + 1.5f, barY + 1.5f, (barW - 3.0f) * fillFrac, barH - 3.0f, fillCol);

					// Crisp Thai Text via Game's Native Font Engine
					CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
					if (pFont)
					{
						// Header: Rod Name + Catches
						const char* rodName = st.szRodName[0] ? st.szRodName : Thai(L"\u0e04\u0e31\u0e19\u0e40\u0e1a\u0e47\u0e14\u0e15\u0e01\u0e1b\u0e25\u0e32").c_str();
						char szHeader[128] = { 0 };
						_snprintf_s(szHeader, sizeof(szHeader), _TRUNCATE, "%s  |  %s: %u",
							rodName,
							Thai(L"\u0e15\u0e01\u0e44\u0e14\u0e49\u0e41\u0e25\u0e49\u0e27").c_str(),
							static_cast<unsigned>(st.dwSessionCatches));
						pFont->DrawText(px + 12.0f, py + 5.0f, D3DCOLOR_ARGB(255, 245, 214, 128), szHeader, 0L, TRUE);

						// Status line
						std::string statusTxt;
						DWORD statusCol = D3DCOLOR_ARGB(255, 225, 240, 255);
						if (st.byPhase == FISHING_PHASE_CASTING)
						{
							statusTxt = Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e40\u0e2b\u0e27\u0e35\u0e48\u0e22\u0e07\u0e40\u0e1a\u0e47\u0e14\u0e25\u0e07\u0e19\u0e49\u0e33...");
						}
						else if (st.byPhase == FISHING_PHASE_WAITING)
						{
							if (st.byMode == FISHING_MODE_AFK)
								statusTxt = Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e23\u0e2d\u0e1b\u0e25\u0e32\u0e01\u0e34\u0e19\u0e40\u0e1a\u0e47\u0e14... (\u0e42\u0e2b\u0e21\u0e14 AFK \u0e2d\u0e2d\u0e42\u0e15\u0e49)");
							else if (st.byMode == FISHING_MODE_MINIGAME)
								statusTxt = Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e23\u0e2d\u0e1b\u0e25\u0e32\u0e01\u0e34\u0e19\u0e40\u0e1a\u0e47\u0e14... (\u0e40\u0e15\u0e23\u0e35\u0e22\u0e21\u0e01\u0e14 SPACE \u0e14\u0e36\u0e07\u0e40\u0e1a\u0e47\u0e14)");
							else
								statusTxt = Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e23\u0e2d\u0e1b\u0e25\u0e32\u0e01\u0e34\u0e19\u0e40\u0e1a\u0e47\u0e14... (AFK \u0e44\u0e14\u0e49 / \u0e01\u0e14 SPACE \u0e23\u0e31\u0e1a\u0e42\u0e1a\u0e19\u0e31\u0e2a\u0e41\u0e23\u0e23\u0e4c!)");
						}
						else if (st.byPhase == FISHING_PHASE_BITING)
						{
							statusTxt = Thai(L"!! \u0e1b\u0e25\u0e32\u0e01\u0e34\u0e19\u0e40\u0e1a\u0e47\u0e14\u0e41\u0e25\u0e49\u0e27 !! \u0e01\u0e14 [SPACEBAR] \u0e14\u0e36\u0e07\u0e40\u0e1a\u0e47\u0e14\u0e17\u0e31\u0e19\u0e17\u0e35!");
							statusCol = D3DCOLOR_ARGB(255, 255, 232, 80);
						}
						else if (st.byPhase == FISHING_PHASE_REELING)
						{
							if (st.szLastReward[0])
							{
								statusTxt = Thai(L"\u0e15\u0e01\u0e44\u0e14\u0e49: ") + st.szLastReward;
								statusCol = st.bLastRare ? D3DCOLOR_ARGB(255, 255, 215, 70) : D3DCOLOR_ARGB(255, 110, 255, 165);
							}
							else
							{
								statusTxt = Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e14\u0e36\u0e07\u0e1b\u0e25\u0e32\u0e02\u0e36\u0e49\u0e19\u0e1d\u0e31\u0e48\u0e07...");
							}
						}
						pFont->DrawText(px + 14.0f, py + 30.0f, statusCol, statusTxt.c_str(), 0L, TRUE);

						// Footer controls hint
						std::string hintTxt = Thai(L"[SPACE] \u0e14\u0e36\u0e07\u0e40\u0e1a\u0e47\u0e14   |   [ESC \u0e2b\u0e23\u0e37\u0e2d \u0e40\u0e14\u0e34\u0e19 / \u0e04\u0e25\u0e34\u0e01\u0e02\u0e27\u0e32\u0e04\u0e31\u0e19\u0e40\u0e1a\u0e47\u0e14\u0e0b\u0e49\u0e33] \u0e2b\u0e22\u0e38\u0e14\u0e15\u0e01\u0e1b\u0e25\u0e32");
						pFont->DrawText(px + 14.0f, py + 68.0f, D3DCOLOR_ARGB(220, 170, 192, 218), hintTxt.c_str(), 0L, TRUE);
					}
				}
			}

			saved.Restore(pd3dDevice);
		}
	};
}
