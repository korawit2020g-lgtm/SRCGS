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

		struct DxHudTexVert
		{
			float x, y, z, rhw;
			DWORD color;
			float u, v;
			enum { FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 };
		};

		struct Particle3D
		{
			bool        alive;
			D3DXVECTOR3 pos;
			D3DXVECTOR3 vel;
			float       gravity;
			float       age;
			float       life;
			float       sizeStart;
			float       sizeEnd;
			BYTE        r, g, b;
			float       alphaPeak;
			bool        bAdditive;
			BYTE        bySprite; // 0 = droplet, 1 = glow starlight
		};

		static const int MAX_PARTICLES = 180;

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
		LPDIRECT3DTEXTUREQ m_pTexVfxGlow;
		LPDIRECT3DTEXTUREQ m_pTexVfxDroplet;
		LPDIRECT3DTEXTUREQ m_pTexVfxCaustic;
		LPDIRECT3DTEXTUREQ m_pTexVfxSunburst;
		LPDIRECT3DTEXTUREQ m_pTexUiBiteBadge;
		LPDIRECT3DTEXTUREQ m_pTexUiEmblem;
		LPDIRECT3DTEXTUREQ m_pTexRodIcons[4];
		LPDIRECT3DTEXTUREQ m_pTexBaitIcons[2];
		bool               m_bWaterTexAttempted;

		// Live 3D Particle Pool & Edge-Trigger VFX State
		Particle3D         m_Particles[MAX_PARTICLES];
		int                m_nParticleCursor;
		ULONGLONG          m_ullLastParticleTick;
		BYTE               m_byPrevLocalPhase;
		float              m_fPrevRareBurst;
		float              m_fEmitAccumBite;
		float              m_fEmitAccumReel;
		float              m_fEmitAccumAura;
		D3DXVECTOR3        m_vLastRodTip;
		D3DXVECTOR3        m_vLastFishPos;
		bool               m_bHasLastRodTip;
		unsigned int       m_uRng;

		FishingVisualRenderer()
			: m_pLastDevice(NULL)
			, m_pTexRipple(NULL)
			, m_pTexSplash(NULL)
			, m_pTexVfxGlow(NULL)
			, m_pTexVfxDroplet(NULL)
			, m_pTexVfxCaustic(NULL)
			, m_pTexVfxSunburst(NULL)
			, m_pTexUiBiteBadge(NULL)
			, m_pTexUiEmblem(NULL)
			, m_bWaterTexAttempted(false)
			, m_nParticleCursor(0)
			, m_ullLastParticleTick(0)
			, m_byPrevLocalPhase(FISHING_PHASE_NONE)
			, m_fPrevRareBurst(0.0f)
			, m_fEmitAccumBite(0.0f)
			, m_fEmitAccumReel(0.0f)
			, m_fEmitAccumAura(0.0f)
			, m_vLastRodTip(0, 0, 0)
			, m_vLastFishPos(0, 0, 0)
			, m_bHasLastRodTip(false)
			, m_uRng(0x5F3759DFu)
		{
			for (int i = 0; i < 4; ++i) m_pTexRodIcons[i] = NULL;
			for (int i = 0; i < 2; ++i) m_pTexBaitIcons[i] = NULL;
			memset(m_Particles, 0, sizeof(m_Particles));
		}

		float Rand01()
		{
			m_uRng = m_uRng * 1664525u + 1013904223u;
			return static_cast<float>((m_uRng >> 8) & 0xFFFFu) / 65535.0f;
		}

		void SpawnParticle(
			const D3DXVECTOR3& pos,
			const D3DXVECTOR3& vel,
			float gravity,
			float life,
			float sizeStart,
			float sizeEnd,
			BYTE r, BYTE g, BYTE b,
			float alphaPeak,
			bool bAdditive,
			BYTE bySprite)
		{
			Particle3D& pt = m_Particles[m_nParticleCursor];
			m_nParticleCursor = (m_nParticleCursor + 1) % MAX_PARTICLES;
			pt.alive = true;
			pt.pos = pos;
			pt.vel = vel;
			pt.gravity = gravity;
			pt.age = 0.0f;
			pt.life = (std::max)(0.05f, life);
			pt.sizeStart = sizeStart;
			pt.sizeEnd = sizeEnd;
			pt.r = r; pt.g = g; pt.b = b;
			pt.alphaPeak = alphaPeak;
			pt.bAdditive = bAdditive;
			pt.bySprite = bySprite;
		}

		void EmitSplashCrown(const D3DXVECTOR3& center, int count, float power, bool bGolden)
		{
			for (int i = 0; i < count; ++i)
			{
				const float ang = Rand01() * 6.2831853f;
				const float spd = (0.35f + 0.65f * Rand01()) * power;
				D3DXVECTOR3 vel(
					cosf(ang) * spd * 0.85f,
					(0.75f + 0.65f * Rand01()) * power * 1.45f,
					sinf(ang) * spd * 0.85f);
				D3DXVECTOR3 pos(
					center.x + cosf(ang) * (0.4f + Rand01() * 1.2f),
					center.y + 0.4f + Rand01() * 0.6f,
					center.z + sinf(ang) * (0.4f + Rand01() * 1.2f));
				if (bGolden)
				{
					SpawnParticle(pos, vel, 18.0f, 0.75f + Rand01() * 0.75f,
						0.85f + Rand01() * 0.8f, 0.15f,
						255, static_cast<BYTE>(205 + Rand01() * 45), 95, 0.95f, true, 1);
				}
				else
				{
					SpawnParticle(pos, vel, 28.0f, 0.45f + Rand01() * 0.45f,
						0.55f + Rand01() * 0.55f, 0.25f,
						215, 245, 255, 0.88f, false, 0);
				}
			}
		}

		static std::string ResolveSlotIconPath(const char* fileName)
		{
			char szExe[MAX_PATH] = { 0 };
			GetModuleFileNameA(NULL, szExe, MAX_PATH);
			char* pSlash = strrchr(szExe, '\\');
			if (pSlash) *(pSlash + 1) = '\0';

			std::string p1 = std::string(szExe) + "Textures\\gui\\slot\\" + fileName;
			if (GetFileAttributesA(p1.c_str()) != INVALID_FILE_ATTRIBUTES)
				return p1;
			return std::string("Textures\\gui\\slot\\") + fileName;
		}

		static LPDIRECT3DTEXTUREQ LoadManagedTextureFullPath(LPDIRECT3DDEVICEQ dev, const std::string& fullPath)
		{
			if (!dev || fullPath.empty()) return NULL;
			LPDIRECT3DTEXTUREQ pTex = NULL;
			HRESULT hr = D3DXCreateTextureFromFileExA(
				dev,
				fullPath.c_str(),
				D3DX_DEFAULT_NONPOW2,
				D3DX_DEFAULT_NONPOW2,
				1,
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
			return LoadManagedTextureFullPath(dev, ResolveAssetPath(fileName));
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
				m_pTexRipple      = LoadManagedTexture(dev, "fishing_ripple.png");
				m_pTexSplash      = LoadManagedTexture(dev, "fishing_splash.png");
				m_pTexVfxGlow     = LoadManagedTexture(dev, "fishing_vfx_glow.png");
				m_pTexVfxDroplet  = LoadManagedTexture(dev, "fishing_vfx_droplet.png");
				m_pTexVfxCaustic  = LoadManagedTexture(dev, "fishing_vfx_caustic.png");
				m_pTexVfxSunburst = LoadManagedTexture(dev, "fishing_vfx_sunburst.png");
				m_pTexUiBiteBadge = LoadManagedTexture(dev, "fishing_ui_bite_badge.png");
				m_pTexUiEmblem    = LoadManagedTexture(dev, "fishing_ui_emblem.png");

				m_pTexRodIcons[0]  = LoadManagedTextureFullPath(dev, ResolveSlotIconPath("gs_fishing_0_0.png"));
				m_pTexRodIcons[1]  = LoadManagedTextureFullPath(dev, ResolveSlotIconPath("gs_fishing_0_1.png"));
				m_pTexRodIcons[2]  = LoadManagedTextureFullPath(dev, ResolveSlotIconPath("gs_fishing_0_2.png"));
				m_pTexRodIcons[3]  = LoadManagedTextureFullPath(dev, ResolveSlotIconPath("gs_fishing_0_3.png"));
				m_pTexBaitIcons[0] = LoadManagedTextureFullPath(dev, ResolveSlotIconPath("gs_fishing_0_4.png"));
				m_pTexBaitIcons[1] = LoadManagedTextureFullPath(dev, ResolveSlotIconPath("gs_fishing_0_5.png"));
			}
		}

		void ReleaseAll()
		{
			for (int i = 0; i < 4; ++i)
			{
				if (m_Rods[i].pTexture) { m_Rods[i].pTexture->Release(); m_Rods[i].pTexture = NULL; }
				m_Rods[i].bAttempted = false;
				m_Rods[i].bLoaded = false;
				if (m_pTexRodIcons[i]) { m_pTexRodIcons[i]->Release(); m_pTexRodIcons[i] = NULL; }
			}
			for (int i = 0; i < 2; ++i)
			{
				if (m_pTexBaitIcons[i]) { m_pTexBaitIcons[i]->Release(); m_pTexBaitIcons[i] = NULL; }
			}
			if (m_Bobber.pTexture) { m_Bobber.pTexture->Release(); m_Bobber.pTexture = NULL; }
			m_Bobber.bAttempted = false; m_Bobber.bLoaded = false;
			if (m_FishSea.pTexture) { m_FishSea.pTexture->Release(); m_FishSea.pTexture = NULL; }
			m_FishSea.bAttempted = false; m_FishSea.bLoaded = false;
			if (m_FishGold.pTexture) { m_FishGold.pTexture->Release(); m_FishGold.pTexture = NULL; }
			m_FishGold.bAttempted = false; m_FishGold.bLoaded = false;
			if (m_pTexRipple)      { m_pTexRipple->Release();      m_pTexRipple = NULL; }
			if (m_pTexSplash)      { m_pTexSplash->Release();      m_pTexSplash = NULL; }
			if (m_pTexVfxGlow)     { m_pTexVfxGlow->Release();     m_pTexVfxGlow = NULL; }
			if (m_pTexVfxDroplet)  { m_pTexVfxDroplet->Release();  m_pTexVfxDroplet = NULL; }
			if (m_pTexVfxCaustic)  { m_pTexVfxCaustic->Release();  m_pTexVfxCaustic = NULL; }
			if (m_pTexVfxSunburst) { m_pTexVfxSunburst->Release(); m_pTexVfxSunburst = NULL; }
			if (m_pTexUiBiteBadge) { m_pTexUiBiteBadge->Release(); m_pTexUiBiteBadge = NULL; }
			if (m_pTexUiEmblem)    { m_pTexUiEmblem->Release();    m_pTexUiEmblem = NULL; }
			m_bWaterTexAttempted = false;
			memset(m_Particles, 0, sizeof(m_Particles));
		}

		static DxBoneTransMaintain* FindBoneFlex(const DxSkeletonMaintain* pSkel, const char* szUnder)
		{
			if (!pSkel || !szUnder) return NULL;
			const DxBoneTransMaintain* p = pSkel->FindBone(TSTRING(szUnder));
			if (p) return const_cast<DxBoneTransMaintain*>(p);
			// Fallback: space-separated Biped bone naming
			std::string alt(szUnder);
			for (size_t i = 0; i < alt.size(); ++i)
				if (alt[i] == '_') alt[i] = ' ';
			p = pSkel->FindBone(TSTRING(alt.c_str()));
			return const_cast<DxBoneTransMaintain*>(p);
		}

		static D3DXVECTOR3 GetBonePos(const DxBoneTransMaintain* pBone)
		{
			return D3DXVECTOR3(pBone->m_matCombined._41, pBone->m_matCombined._42, pBone->m_matCombined._43);
		}

		static D3DXMATRIX BuildShortestArcMatrix(const D3DXVECTOR3& fromDirIn, const D3DXVECTOR3& toDirIn, float maxAngleRad = 3.1415926f)
		{
			D3DXVECTOR3 a, b;
			D3DXVec3Normalize(&a, &fromDirIn);
			D3DXVec3Normalize(&b, &toDirIn);
			float d = D3DXVec3Dot(&a, &b);
			if (d > 0.99999f)
			{
				D3DXMATRIX id;
				D3DXMatrixIdentity(&id);
				return id;
			}
			D3DXVECTOR3 axis;
			if (d < -0.99999f)
			{
				D3DXVECTOR3 ortho = (fabsf(a.y) < 0.9f) ? D3DXVECTOR3(0, 1, 0) : D3DXVECTOR3(1, 0, 0);
				D3DXVec3Cross(&axis, &a, &ortho);
				D3DXVec3Normalize(&axis, &axis);
				float ang = (std::min)(3.1415926f, maxAngleRad);
				D3DXMATRIX m;
				D3DXMatrixRotationAxis(&m, &axis, ang);
				return m;
			}
			D3DXVec3Cross(&axis, &a, &b);
			float axisLen = D3DXVec3Length(&axis);
			if (axisLen < 1e-6f)
			{
				D3DXMATRIX id;
				D3DXMatrixIdentity(&id);
				return id;
			}
			axis /= axisLen;
			float ang = acosf((std::max)(-1.0f, (std::min)(1.0f, d)));
			if (ang > maxAngleRad) ang = maxAngleRad;
			D3DXMATRIX m;
			D3DXMatrixRotationAxis(&m, &axis, ang);
			return m;
		}

		static void RotateBonesAroundPivot(
			const DxSkeletonMaintain* pSkel,
			const char* const* boneNames,
			size_t boneCount,
			const D3DXVECTOR3& pivot,
			const D3DXMATRIX& rotMat)
		{
			D3DXMATRIX mToOrigin, mFromOrigin, mDelta;
			D3DXMatrixTranslation(&mToOrigin, -pivot.x, -pivot.y, -pivot.z);
			D3DXMatrixTranslation(&mFromOrigin, pivot.x, pivot.y, pivot.z);
			D3DXMatrixMultiply(&mDelta, &mToOrigin, &rotMat);
			D3DXMatrixMultiply(&mDelta, &mDelta, &mFromOrigin);

			for (size_t i = 0; i < boneCount; ++i)
			{
				DxBoneTransMaintain* pB = FindBoneFlex(pSkel, boneNames[i]);
				if (pB)
				{
					D3DXMATRIXA16 out;
					D3DXMatrixMultiply(&out, &pB->m_matCombined, &mDelta);
					pB->m_matCombined = out;
				}
			}
		}

		static void SolveTwoBoneArmIK(
			const DxSkeletonMaintain* pSkel,
			const char* szUpper,
			const char* szFore,
			const char* szHand,
			const char* const* upperSubtree,
			size_t upperCount,
			const char* const* foreSubtree,
			size_t foreCount,
			const D3DXVECTOR3& targetHand,
			const D3DXVECTOR3& poleHint)
		{
			DxBoneTransMaintain* pU = FindBoneFlex(pSkel, szUpper);
			DxBoneTransMaintain* pF = FindBoneFlex(pSkel, szFore);
			DxBoneTransMaintain* pH = FindBoneFlex(pSkel, szHand);
			if (!pU || !pF || !pH) return;

			const D3DXVECTOR3 pS = GetBonePos(pU);
			const D3DXVECTOR3 pE = GetBonePos(pF);
			const D3DXVECTOR3 pHPos = GetBonePos(pH);

			const float L1 = D3DXVec3Length(&(pE - pS));
			const float L2 = D3DXVec3Length(&(pHPos - pE));
			if (L1 < 0.05f || L2 < 0.05f) return;

			D3DXVECTOR3 toTarget = targetHand - pS;
			float dist = D3DXVec3Length(&toTarget);
			const float minReach = fabsf(L1 - L2) + 0.08f;
			const float maxReach = (L1 + L2) * 0.965f;
			if (dist < 0.001f) toTarget = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
			else toTarget /= dist;

			const float clampedDist = (std::max)(minReach, (std::min)(maxReach, dist));
			const D3DXVECTOR3 clampedTarget = pS + toTarget * clampedDist;

			// Analytical elbow point in the (toTarget, poleOrtho) plane
			D3DXVECTOR3 poleOrtho = poleHint - toTarget * D3DXVec3Dot(&poleHint, &toTarget);
			if (D3DXVec3LengthSq(&poleOrtho) < 1e-5f)
				poleOrtho = D3DXVECTOR3(0.0f, -1.0f, 0.0f) - toTarget * (-toTarget.y);
			D3DXVec3Normalize(&poleOrtho, &poleOrtho);

			const float a = (L1 * L1 - L2 * L2 + clampedDist * clampedDist) / (2.0f * clampedDist);
			const float hSq = (std::max)(0.0f, L1 * L1 - a * a);
			const float h = sqrtf(hSq);
			const D3DXVECTOR3 desiredE = pS + toTarget * a + poleOrtho * h;

			// Step 1: Rotate entire arm subtree around shoulder pivot so forearm joint hits desiredE
			D3DXMATRIX rotUpper = BuildShortestArcMatrix(pE - pS, desiredE - pS);
			RotateBonesAroundPivot(pSkel, upperSubtree, upperCount, pS, rotUpper);

			// Step 2: Rotate forearm + hand + fingers around new elbow pivot so hand hits clampedTarget
			const D3DXVECTOR3 newE = GetBonePos(pF);
			const D3DXVECTOR3 newH = GetBonePos(pH);
			D3DXMATRIX rotFore = BuildShortestArcMatrix(newH - newE, clampedTarget - newE);
			RotateBonesAroundPivot(pSkel, foreSubtree, foreCount, newE, rotFore);
		}

		static D3DXVECTOR3 GetRightHandPos(const DxSkinChar* pSkinChar, const D3DXVECTOR3& vCharPos, const D3DXVECTOR3& vDir)
		{
			if (pSkinChar)
			{
				const DxSkeletonMaintain* pSkel = pSkinChar->GetSkeletonMaintain();
				if (pSkel && pSkel->IsActiveBone())
				{
					const DxBoneTransMaintain* pBone = FindBoneFlex(pSkel, "Bip01_R_Hand");
					if (pBone)
					{
						D3DXVECTOR3 bonePos = GetBonePos(pBone);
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
				vCharPos.x + vDir.x * 2.4f + vRight.x * 0.8f,
				vCharPos.y + 10.6f,
				vCharPos.z + vDir.z * 2.4f + vRight.z * 0.8f);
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

			outPitchRad = 0.40f; // ~23 deg calm angling elevation
			outBendDown = 1.4f;
			outBendSide = 0.0f;

			switch (st.byPhase)
			{
			case FISHING_PHASE_CASTING:
				if (p < 0.35f)
				{
					float u = p / 0.35f;
					outPitchRad = 0.40f + 0.74f * sinf(u * 1.5707963f); // smooth overhead wind-up
					outBendDown = -2.2f * u;
				}
				else
				{
					float u = (p - 0.35f) / 0.65f;
					float ease = 1.0f - (1.0f - u) * (1.0f - u);
					outPitchRad = 1.14f - 0.74f * ease; // whip forward into resting angle
					outBendDown = 3.2f * sinf(u * 3.1415926f) + 1.2f * ease;
				}
				break;

			case FISHING_PHASE_WAITING:
				outPitchRad = 0.40f + 0.022f * sinf(t * 1.6f);
				outBendDown = 1.55f + 0.28f * sinf(t * 2.1f);
				outBendSide = 0.14f * sinf(t * 1.1f);
				break;

			case FISHING_PHASE_BITING:
				// Exciting aggressive fish tug!
				outPitchRad = 0.24f - 0.08f * sinf(t * 17.0f);
				outBendDown = 5.6f + 2.7f * sinf(t * 23.0f);
				outBendSide = 1.35f * sinf(t * 29.0f);
				break;

			case FISHING_PHASE_REELING:
				outPitchRad = 0.54f + 0.28f * sinf(p * 3.1415926f);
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
			if (w <= 0.0f || h <= 0.0f) return;
			DxHudVert v[4] = {
				{ x,     y,     0.0f, 1.0f, color },
				{ x + w, y,     0.0f, 1.0f, color },
				{ x,     y + h, 0.0f, 1.0f, color },
				{ x + w, y + h, 0.0f, 1.0f, color }
			};
			dev->SetTexture(0, NULL);
			dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
			dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
			dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
			dev->SetFVF(DxHudVert::FVF);
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DxHudVert));
		}

		static void DrawHudGradV(LPDIRECT3DDEVICEQ dev, float x, float y, float w, float h, DWORD colTop, DWORD colBot)
		{
			if (w <= 0.0f || h <= 0.0f) return;
			DxHudVert v[4] = {
				{ x,     y,     0.0f, 1.0f, colTop },
				{ x + w, y,     0.0f, 1.0f, colTop },
				{ x,     y + h, 0.0f, 1.0f, colBot },
				{ x + w, y + h, 0.0f, 1.0f, colBot }
			};
			dev->SetTexture(0, NULL);
			dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
			dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
			dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
			dev->SetFVF(DxHudVert::FVF);
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DxHudVert));
		}

		static void DrawHudGradH(LPDIRECT3DDEVICEQ dev, float x, float y, float w, float h, DWORD colLeft, DWORD colRight)
		{
			if (w <= 0.0f || h <= 0.0f) return;
			DxHudVert v[4] = {
				{ x,     y,     0.0f, 1.0f, colLeft },
				{ x + w, y,     0.0f, 1.0f, colRight },
				{ x,     y + h, 0.0f, 1.0f, colLeft },
				{ x + w, y + h, 0.0f, 1.0f, colRight }
			};
			dev->SetTexture(0, NULL);
			dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
			dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
			dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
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

		static void DrawHudCornerStuds(LPDIRECT3DDEVICEQ dev, float x, float y, float w, float h, float sz, DWORD color)
		{
			DrawHudRect(dev, x - 1.0f, y - 1.0f, sz, sz, color);
			DrawHudRect(dev, x + w - sz + 1.0f, y - 1.0f, sz, sz, color);
			DrawHudRect(dev, x - 1.0f, y + h - sz + 1.0f, sz, sz, color);
			DrawHudRect(dev, x + w - sz + 1.0f, y + h - sz + 1.0f, sz, sz, color);
		}

		static void DrawHudSprite(LPDIRECT3DDEVICEQ dev, LPDIRECT3DTEXTUREQ tex, float x, float y, float w, float h, DWORD color = 0xFFFFFFFF)
		{
			if (!tex || w <= 0.0f || h <= 0.0f) return;
			DxHudTexVert v[4] = {
				{ x - 0.5f,     y - 0.5f,     0.0f, 1.0f, color, 0.0f, 0.0f },
				{ x + w - 0.5f, y - 0.5f,     0.0f, 1.0f, color, 1.0f, 0.0f },
				{ x - 0.5f,     y + h - 0.5f, 0.0f, 1.0f, color, 0.0f, 1.0f },
				{ x + w - 0.5f, y + h - 0.5f, 0.0f, 1.0f, color, 1.0f, 1.0f }
			};
			dev->SetTexture(0, tex);
			dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			dev->SetFVF(DxHudTexVert::FVF);
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DxHudTexVert));
		}

		static void DrawHudSpriteRot(LPDIRECT3DDEVICEQ dev, LPDIRECT3DTEXTUREQ tex, float cx, float cy, float halfSize, float angleRad, DWORD color)
		{
			if (!tex || halfSize <= 0.0f) return;
			const float c = cosf(angleRad);
			const float s = sinf(angleRad);
			const float dx[4] = { -halfSize, +halfSize, -halfSize, +halfSize };
			const float dy[4] = { -halfSize, -halfSize, +halfSize, +halfSize };
			const float uu[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
			const float vv[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
			DxHudTexVert v[4];
			for (int i = 0; i < 4; ++i)
			{
				v[i].x = cx + dx[i] * c - dy[i] * s - 0.5f;
				v[i].y = cy + dx[i] * s + dy[i] * c - 0.5f;
				v[i].z = 0.0f;
				v[i].rhw = 1.0f;
				v[i].color = color;
				v[i].u = uu[i];
				v[i].v = vv[i];
			}
			dev->SetTexture(0, tex);
			dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			dev->SetFVF(DxHudTexVert::FVF);
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(DxHudTexVert));
		}

		static void DrawBillboard3D(
			LPDIRECT3DDEVICEQ dev,
			const D3DXVECTOR3& center,
			const D3DXVECTOR3& camRight,
			const D3DXVECTOR3& camUp,
			float halfSize,
			DWORD color)
		{
			const D3DXVECTOR3 rx = camRight * halfSize;
			const D3DXVECTOR3 uy = camUp * halfSize;
			const D3DXVECTOR3 p0 = center - rx + uy;
			const D3DXVECTOR3 p1 = center + rx + uy;
			const D3DXVECTOR3 p2 = center - rx - uy;
			const D3DXVECTOR3 p3 = center + rx - uy;
			DxQuad3DVert q[4] = {
				{ p0.x, p0.y, p0.z, color, 0.0f, 0.0f },
				{ p1.x, p1.y, p1.z, color, 1.0f, 0.0f },
				{ p2.x, p2.y, p2.z, color, 0.0f, 1.0f },
				{ p3.x, p3.y, p3.z, color, 1.0f, 1.0f },
			};
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(DxQuad3DVert));
		}

		static std::string FormatGoldCompact(ULONGLONG gold)
		{
			char buf[48] = { 0 };
			if (gold >= 1000000000ULL)
				_snprintf_s(buf, sizeof(buf), _TRUNCATE, "%.2fB", static_cast<double>(gold) / 1000000000.0);
			else if (gold >= 1000000ULL)
				_snprintf_s(buf, sizeof(buf), _TRUNCATE, "%.2fM", static_cast<double>(gold) / 1000000.0);
			else if (gold >= 1000ULL)
				_snprintf_s(buf, sizeof(buf), _TRUNCATE, "%.1fK", static_cast<double>(gold) / 1000.0);
			else
				_snprintf_s(buf, sizeof(buf), _TRUNCATE, "%llu", gold);
			return std::string(buf);
		}

		static DWORD GetTierColor(int tier)
		{
			switch (tier)
			{
			case 0: return D3DCOLOR_ARGB(255, 222, 184, 135); // Warm Bamboo Bronze
			case 1: return D3DCOLOR_ARGB(255, 130, 210, 255); // Silver-Azure
			case 2: return D3DCOLOR_ARGB(255, 255, 212, 84);  // Imperial Royal Gold
			default: return D3DCOLOR_ARGB(255, 88, 245, 255); // Legendary Ocean Dragon Cyan
			}
		}

	public:
		static FishingVisualRenderer& Instance()
		{
			static FishingVisualRenderer s_inst;
			return s_inst;
		}

		// Procedural two-handed fishing upper-body & arm IK applied onto the relaxed AN_PLACID skeleton.
		// Runs on main thread right before character/shadow rendering (100% thread-safe on swapped m_pSkeleton).
		static void ApplyFishingSkeletonPose(
			DxSkinChar* pSkinChar,
			const SFishingVisualState& st)
		{
			if (!pSkinChar || !st.bActive)
				return;

			const DxSkeletonMaintain* pSkel = pSkinChar->GetSkeletonMaintain();
			if (!pSkel || !pSkel->IsActiveBone())
				return;

			// Idempotency guard: prevent double-rotating the same skeleton buffer when RenderShadow + Render both run
			if (pSkel == st.pLastPosedSkel && fabsf(st.fTotalElapsed - st.fLastPoseTotalElapsed) < 1e-6f)
				return;
			st.pLastPosedSkel = pSkel;
			st.fLastPoseTotalElapsed = st.fTotalElapsed;

			DxBoneTransMaintain* pSpine1 = FindBoneFlex(pSkel, "Bip01_Spine1");
			DxBoneTransMaintain* pRU = FindBoneFlex(pSkel, "Bip01_R_UpperArm");
			DxBoneTransMaintain* pRF = FindBoneFlex(pSkel, "Bip01_R_Forearm");
			DxBoneTransMaintain* pRH = FindBoneFlex(pSkel, "Bip01_R_Hand");
			DxBoneTransMaintain* pLU = FindBoneFlex(pSkel, "Bip01_L_UpperArm");
			DxBoneTransMaintain* pLF = FindBoneFlex(pSkel, "Bip01_L_Forearm");
			DxBoneTransMaintain* pLH = FindBoneFlex(pSkel, "Bip01_L_Hand");
			if (!pRU || !pRF || !pRH || !pLU || !pLF || !pLH)
				return;

			static const char* const kRightHandBones[] = {
				"Bip01_R_Hand", "slot_rhand", "whal_slot",
				"Bip01_R_Finger0", "Bip01_R_Finger01", "Bip01_R_Finger02", "Bip01_R_Finger0Nub",
				"Bip01_R_Finger1", "Bip01_R_Finger11", "Bip01_R_Finger12", "Bip01_R_Finger1Nub",
				"Bip01_R_Finger2", "Bip01_R_Finger21", "Bip01_R_Finger22", "Bip01_R_Finger2Nub",
				"Bip01_R_Finger3", "Bip01_R_Finger31", "Bip01_R_Finger32", "Bip01_R_Finger3Nub",
				"Bip01_R_Finger4", "Bip01_R_Finger41", "Bip01_R_Finger42", "Bip01_R_Finger4Nub"
			};
			static const char* const kRightForeBones[] = {
				"Bip01_R_Forearm",
				"Bip01_R_Hand", "slot_rhand", "whal_slot",
				"Bip01_R_Finger0", "Bip01_R_Finger01", "Bip01_R_Finger02", "Bip01_R_Finger0Nub",
				"Bip01_R_Finger1", "Bip01_R_Finger11", "Bip01_R_Finger12", "Bip01_R_Finger1Nub",
				"Bip01_R_Finger2", "Bip01_R_Finger21", "Bip01_R_Finger22", "Bip01_R_Finger2Nub",
				"Bip01_R_Finger3", "Bip01_R_Finger31", "Bip01_R_Finger32", "Bip01_R_Finger3Nub",
				"Bip01_R_Finger4", "Bip01_R_Finger41", "Bip01_R_Finger42", "Bip01_R_Finger4Nub"
			};
			static const char* const kRightUpperBones[] = {
				"Bip01_R_UpperArm", "Bip01_R_Forearm",
				"Bip01_R_Hand", "slot_rhand", "whal_slot",
				"Bip01_R_Finger0", "Bip01_R_Finger01", "Bip01_R_Finger02", "Bip01_R_Finger0Nub",
				"Bip01_R_Finger1", "Bip01_R_Finger11", "Bip01_R_Finger12", "Bip01_R_Finger1Nub",
				"Bip01_R_Finger2", "Bip01_R_Finger21", "Bip01_R_Finger22", "Bip01_R_Finger2Nub",
				"Bip01_R_Finger3", "Bip01_R_Finger31", "Bip01_R_Finger32", "Bip01_R_Finger3Nub",
				"Bip01_R_Finger4", "Bip01_R_Finger41", "Bip01_R_Finger42", "Bip01_R_Finger4Nub"
			};

			static const char* const kLeftHandBones[] = {
				"Bip01_L_Hand", "whal",
				"Bip01_L_Finger0", "Bip01_L_Finger01", "Bip01_L_Finger02", "Bip01_L_Finger0Nub",
				"Bip01_L_Finger1", "Bip01_L_Finger11", "Bip01_L_Finger12", "Bip01_L_Finger1Nub",
				"Bip01_L_Finger2", "Bip01_L_Finger21", "Bip01_L_Finger22", "Bip01_L_Finger2Nub",
				"Bip01_L_Finger3", "Bip01_L_Finger31", "Bip01_L_Finger32", "Bip01_L_Finger3Nub",
				"Bip01_L_Finger4", "Bip01_L_Finger41", "Bip01_L_Finger42", "Bip01_L_Finger4Nub"
			};
			static const char* const kLeftForeBones[] = {
				"Bip01_L_Forearm",
				"Bip01_L_Hand", "whal",
				"Bip01_L_Finger0", "Bip01_L_Finger01", "Bip01_L_Finger02", "Bip01_L_Finger0Nub",
				"Bip01_L_Finger1", "Bip01_L_Finger11", "Bip01_L_Finger12", "Bip01_L_Finger1Nub",
				"Bip01_L_Finger2", "Bip01_L_Finger21", "Bip01_L_Finger22", "Bip01_L_Finger2Nub",
				"Bip01_L_Finger3", "Bip01_L_Finger31", "Bip01_L_Finger32", "Bip01_L_Finger3Nub",
				"Bip01_L_Finger4", "Bip01_L_Finger41", "Bip01_L_Finger42", "Bip01_L_Finger4Nub"
			};
			static const char* const kLeftUpperBones[] = {
				"Bip01_L_UpperArm", "Bip01_L_Forearm",
				"Bip01_L_Hand", "whal",
				"Bip01_L_Finger0", "Bip01_L_Finger01", "Bip01_L_Finger02", "Bip01_L_Finger0Nub",
				"Bip01_L_Finger1", "Bip01_L_Finger11", "Bip01_L_Finger12", "Bip01_L_Finger1Nub",
				"Bip01_L_Finger2", "Bip01_L_Finger21", "Bip01_L_Finger22", "Bip01_L_Finger2Nub",
				"Bip01_L_Finger3", "Bip01_L_Finger31", "Bip01_L_Finger32", "Bip01_L_Finger3Nub",
				"Bip01_L_Finger4", "Bip01_L_Finger41", "Bip01_L_Finger42", "Bip01_L_Finger4Nub"
			};

			static const char* const kHeadBones[] = {
				"Bip01_Neck", "Bip01_Head", "Bip01_HeadNub"
			};
			static const char* const kUpperBodyBones[] = {
				"Bip01_Spine1", "Bip01_Spine2", "Bip01_Neck", "Bip01_Head", "Bip01_HeadNub",
				"Bip01_R_Clavicle", "Bip01_R_UpperArm", "Bip01_R_Forearm",
				"Bip01_R_Hand", "slot_rhand", "whal_slot",
				"Bip01_R_Finger0", "Bip01_R_Finger01", "Bip01_R_Finger02", "Bip01_R_Finger0Nub",
				"Bip01_R_Finger1", "Bip01_R_Finger11", "Bip01_R_Finger12", "Bip01_R_Finger1Nub",
				"Bip01_R_Finger2", "Bip01_R_Finger21", "Bip01_R_Finger22", "Bip01_R_Finger2Nub",
				"Bip01_R_Finger3", "Bip01_R_Finger31", "Bip01_R_Finger32", "Bip01_R_Finger3Nub",
				"Bip01_R_Finger4", "Bip01_R_Finger41", "Bip01_R_Finger42", "Bip01_R_Finger4Nub",
				"Bip01_L_Clavicle", "Bip01_L_UpperArm", "Bip01_L_Forearm",
				"Bip01_L_Hand", "whal",
				"Bip01_L_Finger0", "Bip01_L_Finger01", "Bip01_L_Finger02", "Bip01_L_Finger0Nub",
				"Bip01_L_Finger1", "Bip01_L_Finger11", "Bip01_L_Finger12", "Bip01_L_Finger1Nub",
				"Bip01_L_Finger2", "Bip01_L_Finger21", "Bip01_L_Finger22", "Bip01_L_Finger2Nub",
				"Bip01_L_Finger3", "Bip01_L_Finger31", "Bip01_L_Finger32", "Bip01_L_Finger3Nub",
				"Bip01_L_Finger4", "Bip01_L_Finger41", "Bip01_L_Finger42", "Bip01_L_Finger4Nub"
			};

			// Orthonormal character world frame (Left-Handed DX9: vRight = Up x Fwd)
			D3DXVECTOR3 vFwd(st.fDirX, 0.0f, st.fDirZ);
			if (D3DXVec3LengthSq(&vFwd) < 0.0001f) vFwd = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
			D3DXVec3Normalize(&vFwd, &vFwd);
			const D3DXVECTOR3 vUp(0.0f, 1.0f, 0.0f);
			D3DXVECTOR3 vRight;
			D3DXVec3Cross(&vRight, &vUp, &vFwd);
			D3DXVec3Normalize(&vRight, &vRight);

			const float t = st.fTotalElapsed;
			const float p = (st.fPhaseDuration > 0.01f)
				? (std::max)(0.0f, (std::min)(1.0f, st.fPhaseElapsed / st.fPhaseDuration))
				: 0.0f;

			float pitchRad = 0.40f, bendDown = 1.4f, bendSide = 0.0f;
			ComputeRodKinematics(st, pitchRad, bendDown, bendSide);

			// 1) Gentle natural angler torso twist & lean (positive Y yaw = left shoulder slightly forward toward reel)
			float torsoYaw = 0.14f;
			float torsoPitch = 0.04f + 0.012f * sinf(t * 1.6f); // positive around vRight = slight forward lean
			if (st.byPhase == FISHING_PHASE_CASTING)
			{
				if (p < 0.35f)
				{
					float u = sinf((p / 0.35f) * 1.5707963f);
					torsoYaw = 0.14f + 0.16f * u;
					torsoPitch = 0.04f - 0.18f * u; // lean back for cast wind-up
				}
				else
				{
					float u = (p - 0.35f) / 0.65f;
					float whip = sinf(u * 3.1415926f);
					torsoYaw = 0.30f - 0.16f * u;
					torsoPitch = -0.14f + 0.18f * u + 0.10f * whip; // smooth follow-through
				}
			}
			else if (st.byPhase == FISHING_PHASE_BITING)
			{
				torsoYaw = 0.18f;
				torsoPitch = -0.06f - 0.025f * sinf(t * 16.0f);
			}
			else if (st.byPhase == FISHING_PHASE_REELING)
			{
				float pull = sinf(p * 3.1415926f);
				torsoYaw = 0.16f + 0.06f * pull;
				torsoPitch = -0.10f - 0.10f * pull; // confident lean back reeling in fish
			}

			if (pSpine1)
			{
				D3DXMATRIX mYaw, mPitch, mTorso;
				D3DXMatrixRotationY(&mYaw, torsoYaw);
				D3DXMatrixRotationAxis(&mPitch, &vRight, torsoPitch);
				D3DXMatrixMultiply(&mTorso, &mPitch, &mYaw);
				RotateBonesAroundPivot(pSkel, kUpperBodyBones, _countof(kUpperBodyBones), GetBonePos(pSpine1), mTorso);

				// Keep head gently looking straight ahead & slightly down at bobber
				DxBoneTransMaintain* pNeck = FindBoneFlex(pSkel, "Bip01_Neck");
				if (pNeck)
				{
					D3DXMATRIX mHYaw, mHPitch, mHead;
					D3DXMatrixRotationY(&mHYaw, -torsoYaw * 0.85f);
					D3DXMatrixRotationAxis(&mHPitch, &vRight, 0.10f - torsoPitch * 0.55f);
					D3DXMatrixMultiply(&mHead, &mHPitch, &mHYaw);
					RotateBonesAroundPivot(pSkel, kHeadBones, _countof(kHeadBones), GetBonePos(pNeck), mHead);
				}
			}

			// Measure live shoulder & arm span AFTER torso twist (adapts automatically to all classes & heights!)
			const D3DXVECTOR3 pRS = GetBonePos(pRU);
			const D3DXVECTOR3 pLS = GetBonePos(pLU);
			const float lenRU = D3DXVec3Length(&(GetBonePos(pRF) - pRS));
			const float lenRF = D3DXVec3Length(&(GetBonePos(pRH) - GetBonePos(pRF)));
			const float armSpanR = (std::max)(2.5f, lenRU + lenRF);
			const float lenLU = D3DXVec3Length(&(GetBonePos(pLF) - pLS));
			const float lenLF = D3DXVec3Length(&(GetBonePos(pLH) - GetBonePos(pLF)));
			const float armSpanL = (std::max)(2.5f, lenLU + lenLF);

			// 2) Compute natural waist-level Right Hand grip target & Rod orientation
			const D3DXVECTOR3 vWaitRHand =
				pRS
				+ vFwd * (0.44f * armSpanR)
				- vUp * (0.46f * armSpanR)
				- vRight * (0.14f * armSpanR);

			D3DXVECTOR3 vRHandTarget = vWaitRHand;
			D3DXVECTOR3 vRPole = -vUp * 0.88f + vRight * 0.45f - vFwd * 0.18f;

			if (st.byPhase == FISHING_PHASE_CASTING)
			{
				const D3DXVECTOR3 vWindupRHand =
					pRS
					+ vFwd * (0.28f * armSpanR)
					+ vUp * (0.24f * armSpanR)
					+ vRight * (0.04f * armSpanR);
				const D3DXVECTOR3 vFollowRHand =
					pRS
					+ vFwd * (0.64f * armSpanR)
					- vUp * (0.30f * armSpanR)
					- vRight * (0.12f * armSpanR);

				if (p < 0.35f)
				{
					float u = sinf((p / 0.35f) * 1.5707963f);
					vRHandTarget = vWaitRHand * (1.0f - u) + vWindupRHand * u;
					vRPole = (-vUp * 0.55f + vRight * 0.78f + vFwd * 0.15f);
				}
				else
				{
					float u = (p - 0.35f) / 0.65f;
					if (u < 0.45f)
					{
						float k = u / 0.45f;
						float ease = 1.0f - (1.0f - k) * (1.0f - k);
						vRHandTarget = vWindupRHand * (1.0f - ease) + vFollowRHand * ease;
					}
					else
					{
						float k = (u - 0.45f) / 0.55f;
						float smooth = k * k * (3.0f - 2.0f * k);
						vRHandTarget = vFollowRHand * (1.0f - smooth) + vWaitRHand * smooth;
					}
				}
			}
			else if (st.byPhase == FISHING_PHASE_WAITING)
			{
				// Calm gentle breathing bob
				vRHandTarget.y += sinf(t * 1.6f) * (0.018f * armSpanR);
			}
			else if (st.byPhase == FISHING_PHASE_BITING)
			{
				vRHandTarget += -vFwd * (0.04f * armSpanR) + vUp * (0.06f * armSpanR);
				vRHandTarget.y += sinf(t * 24.0f) * (0.016f * armSpanR);
				vRHandTarget += vRight * (sinf(t * 19.0f) * (0.012f * armSpanR));
			}
			else if (st.byPhase == FISHING_PHASE_REELING)
			{
				float pull = sinf(p * 3.1415926f);
				vRHandTarget =
					pRS
					+ vFwd * (0.42f * armSpanR)
					- vUp * ((0.34f - 0.12f * pull) * armSpanR)
					- vRight * (0.14f * armSpanR);
			}

			// Solve Right Arm 2-Bone IK so Right Hand cleanly grips the rod handle!
			SolveTwoBoneArmIK(
				pSkel,
				"Bip01_R_UpperArm", "Bip01_R_Forearm", "Bip01_R_Hand",
				kRightUpperBones, _countof(kRightUpperBones),
				kRightForeBones, _countof(kRightForeBones),
				vRHandTarget, vRPole);

			// Exact posed Right Hand position + Rod orientation axes
			const D3DXVECTOR3 vActualRHand = GetBonePos(pRH);
			const float cp = cosf(pitchRad);
			const float sp = sinf(pitchRad);
			const D3DXVECTOR3 vRodFwd = vFwd * cp + vUp * sp;
			const D3DXVECTOR3 vRodUp = vUp * cp - vFwd * sp;
			// Offset rod origin slightly forward so right hand wraps cleanly around rear cork handle & butt never clips shirt!
			const D3DXVECTOR3 vRodOrigin = vActualRHand + vRodFwd * 0.65f - vRodUp * 0.08f;

			// Gently orient Right Hand palm forward along rod shaft (clamped so wrist never twists)
			DxBoneTransMaintain* pRFinger2 = FindBoneFlex(pSkel, "Bip01_R_Finger2");
			if (pRFinger2)
			{
				D3DXVECTOR3 vCurHandDir = GetBonePos(pRFinger2) - vActualRHand;
				if (D3DXVec3LengthSq(&vCurHandDir) > 1e-4f)
				{
					D3DXVECTOR3 vDesHandDir = vRodFwd * 0.72f - vRight * 0.25f;
					D3DXMATRIX rotWrist = BuildShortestArcMatrix(vCurHandDir, vDesHandDir, 0.75f);
					RotateBonesAroundPivot(pSkel, kRightHandBones, _countof(kRightHandBones), vActualRHand, rotWrist);
				}
			}

			// 3) Compute Left Hand target: supports spinning reel handle (or lower butt during cast; cranks reel during reeling!)
			D3DXVECTOR3 vLHandTarget =
				vRodOrigin
				+ vRodFwd * 1.15f
				- vRodUp * 0.80f
				- vRight * 0.50f;
			D3DXVECTOR3 vLPole = -vUp * 0.88f - vRight * 0.45f - vFwd * 0.18f;

			if (st.byPhase == FISHING_PHASE_CASTING)
			{
				// Two-handed cast: left hand guides the lower butt grip smoothly then meets the reel
				const D3DXVECTOR3 vButtTarget = vRodOrigin - vRodFwd * 1.45f - vRight * 0.18f;
				if (p < 0.65f)
				{
					vLHandTarget = vButtTarget;
				}
				else
				{
					float k = (p - 0.65f) / 0.35f;
					float smooth = k * k * (3.0f - 2.0f * k);
					vLHandTarget = vButtTarget * (1.0f - smooth) + vLHandTarget * smooth;
				}
			}
			else if (st.byPhase == FISHING_PHASE_REELING)
			{
				// Animated circular reel-cranking motion with the left hand!
				const float crankAng = t * 14.0f;
				const float crankR = 0.52f;
				vLHandTarget =
					vRodOrigin
					+ vRodFwd * (1.20f + cosf(crankAng) * crankR)
					- vRodUp * (0.90f - sinf(crankAng) * crankR)
					- vRight * 0.58f;
			}

			// Solve Left Arm 2-Bone IK!
			SolveTwoBoneArmIK(
				pSkel,
				"Bip01_L_UpperArm", "Bip01_L_Forearm", "Bip01_L_Hand",
				kLeftUpperBones, _countof(kLeftUpperBones),
				kLeftForeBones, _countof(kLeftForeBones),
				vLHandTarget, vLPole);

			// Gently orient Left Hand toward reel
			DxBoneTransMaintain* pLFinger2 = FindBoneFlex(pSkel, "Bip01_L_Finger2");
			if (pLFinger2)
			{
				const D3DXVECTOR3 vActualLHand = GetBonePos(pLH);
				D3DXVECTOR3 vCurLDir = GetBonePos(pLFinger2) - vActualLHand;
				if (D3DXVec3LengthSq(&vCurLDir) > 1e-4f)
				{
					D3DXVECTOR3 vDesLDir = vRodFwd * 0.45f + vRight * 0.55f;
					D3DXMATRIX rotLWrist = BuildShortestArcMatrix(vCurLDir, vDesLDir, 0.70f);
					RotateBonesAroundPivot(pSkel, kLeftHandBones, _countof(kLeftHandBones), vActualLHand, rotLWrist);
				}
			}

			// CRITICAL: Rebuild all CharPart GPU skinning bone-palette matrices from the newly posed skeleton!
			pSkinChar->RecalculateBoneMatricesFromCurrentSkeleton();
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
			float pitchRad = 0.40f, bendDown = 1.4f, bendSide = 0.0f;
			ComputeRodKinematics(st, pitchRad, bendDown, bendSide);

			const D3DXVECTOR3 vUpWorld(0.0f, 1.0f, 0.0f);
			const D3DXVECTOR3 vRodFwd = vDir * cosf(pitchRad) + vUpWorld * sinf(pitchRad);
			const D3DXVECTOR3 vRodUp = vUpWorld * cosf(pitchRad) - vDir * sinf(pitchRad);
			const D3DXVECTOR3 rodOrigin = handPos + vRodFwd * 0.65f - vRodUp * 0.08f;

			D3DXMATRIX matRodWorld = BuildRodWorldMatrix(rodOrigin, vDir, pitchRad);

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
			m_vLastRodTip = vRodTip;
			m_vLastFishPos = vBobberNow;
			m_bHasLastRodTip = true;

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

		// SoftAlpha Pass: 3D Caustic Ripples, Physics Water Particles, Tier Rod-Tip Auras,
		// Rare Golden Pillar of Light, World-Space Bite Emblem, Pro Interactive HUD & Catch Banner!
		void RenderSoftAlphaAndHud(
			LPDIRECT3DDEVICEQ pd3dDevice,
			const SFishingVisualState& st,
			bool bIsLocalPlayer)
		{
			if (!pd3dDevice)
				return;

			// Keep last-catch banner & rare burst visible briefly even if stopped
			const bool bHasPostEffects = (bIsLocalPlayer && (st.fLastMsgTimer > 0.0f || st.fLastRareBurstTimer > 0.0f));
			if (!st.bActive && !bHasPostEffects)
				return;

			EnsureAllAssets(pd3dDevice);

			// Compute camera basis vectors from active View matrix for crisp 3D billboards
			D3DXMATRIX matView, matProj;
			pd3dDevice->GetTransform(D3DTS_VIEW, &matView);
			pd3dDevice->GetTransform(D3DTS_PROJECTION, &matProj);
			const D3DXVECTOR3 camRight(matView._11, matView._21, matView._31);
			const D3DXVECTOR3 camUp(matView._12, matView._22, matView._32);

			// Advance shared 3D particle simulation once per frame (driven by local player call)
			if (bIsLocalPlayer)
			{
				const ULONGLONG nowTick = GetTickCount64();
				float dt = 0.016f;
				if (m_ullLastParticleTick != 0 && nowTick >= m_ullLastParticleTick)
					dt = (std::min)(0.05f, static_cast<float>(nowTick - m_ullLastParticleTick) * 0.001f);
				m_ullLastParticleTick = nowTick;

				// Edge triggers for splash bursts & rare golden fountain!
				if (st.bActive)
				{
					if (m_byPrevLocalPhase == FISHING_PHASE_CASTING && st.byPhase == FISHING_PHASE_WAITING)
					{
						// Bobber just splashed into the water -> dramatic crown spray!
						EmitSplashCrown(st.vBobberPos, 30, 7.5f, false);
					}
					else if (m_byPrevLocalPhase != FISHING_PHASE_BITING && st.byPhase == FISHING_PHASE_BITING)
					{
						// Fish just struck the hook -> explosive water + gold spark burst!
						EmitSplashCrown(st.vBobberPos, 24, 9.2f, false);
						EmitSplashCrown(st.vBobberPos, 10, 6.0f, true);
					}
					else if (m_byPrevLocalPhase != FISHING_PHASE_REELING && st.byPhase == FISHING_PHASE_REELING)
					{
						EmitSplashCrown(st.vBobberPos, 26, 10.5f, st.bLastRare);
					}
				}
				if (st.fLastRareBurstTimer > m_fPrevRareBurst + 0.5f)
				{
					// Rare / Legendary catch explosion of golden starlight motes!
					EmitSplashCrown(st.vBobberPos, 44, 12.5f, true);
				}
				m_byPrevLocalPhase = st.bActive ? st.byPhase : FISHING_PHASE_NONE;
				m_fPrevRareBurst = st.fLastRareBurstTimer;

				// Continuous emitters while active
				if (st.bActive)
				{
					if (st.byPhase == FISHING_PHASE_BITING)
					{
						m_fEmitAccumBite += dt * 36.0f;
						while (m_fEmitAccumBite >= 1.0f)
						{
							m_fEmitAccumBite -= 1.0f;
							const float ang = Rand01() * 6.2831853f;
							const float spd = 3.2f + Rand01() * 6.2f;
							D3DXVECTOR3 vel(cosf(ang) * spd, 6.0f + Rand01() * 8.5f, sinf(ang) * spd);
							D3DXVECTOR3 pos(st.vBobberPos.x + cosf(ang) * 0.9f, st.vBobberPos.y + 0.5f, st.vBobberPos.z + sinf(ang) * 0.9f);
							SpawnParticle(pos, vel, 26.0f, 0.42f + Rand01() * 0.32f, 0.50f + Rand01() * 0.45f, 0.18f, 225, 248, 255, 0.85f, false, 0);
						}
					}
					else if (st.byPhase == FISHING_PHASE_REELING)
					{
						// Shimmering water droplet trail falling off the 3D leaping fish!
						m_fEmitAccumReel += dt * 42.0f;
						while (m_fEmitAccumReel >= 1.0f)
						{
							m_fEmitAccumReel -= 1.0f;
							D3DXVECTOR3 vel((Rand01() - 0.5f) * 3.0f, 1.5f + Rand01() * 2.5f, (Rand01() - 0.5f) * 3.0f);
							D3DXVECTOR3 pos = m_vLastFishPos + D3DXVECTOR3((Rand01() - 0.5f) * 1.4f, (Rand01() - 0.5f) * 1.0f, (Rand01() - 0.5f) * 1.4f);
							const bool bGoldTrail = st.bLastRare && (Rand01() < 0.65f);
							SpawnParticle(pos, vel, bGoldTrail ? 8.0f : 22.0f, 0.48f + Rand01() * 0.35f,
								bGoldTrail ? 0.85f : 0.45f, 0.12f,
								bGoldTrail ? 255 : 210, bGoldTrail ? 220 : 244, bGoldTrail ? 90 : 255,
								0.88f, bGoldTrail, bGoldTrail ? 1 : 0);
						}
					}

					// Tier 2 (Gold) & Tier 3 (Ocean Dragon) subtle rod-tip spirit motes!
					if (m_bHasLastRodTip && st.byRodTier >= 2)
					{
						m_fEmitAccumAura += dt * (st.byRodTier >= 3 ? 16.0f : 9.0f);
						while (m_fEmitAccumAura >= 1.0f)
						{
							m_fEmitAccumAura -= 1.0f;
							const float ang = Rand01() * 6.2831853f;
							D3DXVECTOR3 pos = m_vLastRodTip + D3DXVECTOR3(cosf(ang) * 0.7f, (Rand01() - 0.5f) * 0.7f, sinf(ang) * 0.7f);
							D3DXVECTOR3 vel(cosf(ang) * 1.1f, 1.8f + Rand01() * 2.4f, sinf(ang) * 1.1f);
							if (st.byRodTier >= 3)
								SpawnParticle(pos, vel, -0.6f, 0.65f + Rand01() * 0.45f, 0.85f, 0.15f, 95, 245, 255, 0.82f, true, 1);
							else
								SpawnParticle(pos, vel, -0.4f, 0.55f + Rand01() * 0.40f, 0.72f, 0.14f, 255, 220, 110, 0.72f, true, 1);
						}
					}
				}

				// Integrate all alive particles
				for (int i = 0; i < MAX_PARTICLES; ++i)
				{
					Particle3D& pt = m_Particles[i];
					if (!pt.alive) continue;
					pt.age += dt;
					if (pt.age >= pt.life) { pt.alive = false; continue; }
					pt.vel.y -= pt.gravity * dt;
					pt.pos += pt.vel * dt;
				}
			}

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

			D3DXMATRIX matIdent;
			D3DXMatrixIdentity(&matIdent);
			pd3dDevice->SetTransform(D3DTS_WORLD, &matIdent);
			pd3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			pd3dDevice->SetFVF(DxQuad3DVert::FVF);

			// 1) World-space Multi-Layer Ocean Caustic Ripples & Additive Splash Spray
			LPDIRECT3DTEXTUREQ pRingTex = m_pTexVfxCaustic ? m_pTexVfxCaustic : m_pTexRipple;
			if (st.bActive && st.byPhase != FISHING_PHASE_CASTING && pRingTex)
			{
				const bool bIntense = (st.byPhase == FISHING_PHASE_BITING || st.byPhase == FISHING_PHASE_REELING);
				const float speed = bIntense ? 1.85f : 0.56f;
				const float maxRad = bIntense ? 12.2f : 7.8f;
				const int ringCount = bIntense ? 4 : 3;
				const float yPlane = st.vBobberPos.y + 0.30f;

				pd3dDevice->SetTexture(0, pRingTex);
				pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE); // Crisp sunlit additive ocean shimmer!
				for (int i = 0; i < ringCount; ++i)
				{
					const float ph = fmodf(st.fTotalElapsed * speed + static_cast<float>(i) / static_cast<float>(ringCount), 1.0f);
					const float rad = 1.5f + ph * maxRad;
					const float fade = sinf(ph * 3.1415926f) * (bIntense ? 0.95f : 0.62f);
					const BYTE alpha = static_cast<BYTE>((std::max)(0.0f, (std::min)(255.0f, fade * 255.0f)));
					const float rot = st.fTotalElapsed * (i % 2 == 0 ? 0.35f : -0.28f) + static_cast<float>(i) * 1.2f;
					const float cs = cosf(rot), sn = sinf(rot);

					DWORD col = D3DCOLOR_ARGB(alpha, 155, 232, 255);
					if (st.byPhase == FISHING_PHASE_BITING)
						col = D3DCOLOR_ARGB(alpha, 255, 228, 128); // Golden danger ring when biting!
					else if (st.byPhase == FISHING_PHASE_REELING && st.bLastRare)
						col = D3DCOLOR_ARGB(alpha, 255, 215, 95);

					const float rx[4] = { -rad, +rad, -rad, +rad };
					const float rz[4] = { -rad, -rad, +rad, +rad };
					const float uu[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
					const float vv[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
					DxQuad3DVert q[4];
					for (int k = 0; k < 4; ++k)
					{
						q[k].x = st.vBobberPos.x + rx[k] * cs - rz[k] * sn;
						q[k].y = yPlane + static_cast<float>(i) * 0.02f;
						q[k].z = st.vBobberPos.z + rx[k] * sn + rz[k] * cs;
						q[k].color = col;
						q[k].u = uu[k];
						q[k].v = vv[k];
					}
					pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(DxQuad3DVert));
				}

				// Vertical crossed foaming splash spray during BITING / REELING!
				if (bIntense && m_pTexSplash)
				{
					pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
					pd3dDevice->SetTexture(0, m_pTexSplash);
					for (int layer = 0; layer < 2; ++layer)
					{
						const float spPh = fmodf(st.fTotalElapsed * 3.4f + layer * 0.5f, 1.0f);
						const float h = 3.8f + spPh * 6.4f;
						const float w = 3.0f + spPh * 4.4f;
						const BYTE alpha = static_cast<BYTE>((1.0f - spPh) * 230.0f);
						const DWORD col = D3DCOLOR_ARGB(alpha, 235, 252, 255);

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
			}

			// 2) Tier-Colored Rod-Tip Additive Starlight Glint & Orbiting Spirit Halo!
			if (st.bActive && m_bHasLastRodTip && m_pTexVfxGlow && st.byRodTier >= 1)
			{
				pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
				pd3dDevice->SetTexture(0, m_pTexVfxGlow);
				const float pulse = 0.72f + 0.28f * sinf(st.fTotalElapsed * 5.2f);
				const float tipSize = (st.byRodTier == 3 ? 2.4f : (st.byRodTier == 2 ? 1.85f : 1.35f)) * pulse;
				const DWORD tipCol = (st.byRodTier == 3)
					? D3DCOLOR_ARGB(225, 85, 245, 255)
					: (st.byRodTier == 2 ? D3DCOLOR_ARGB(215, 255, 215, 95) : D3DCOLOR_ARGB(175, 165, 215, 255));
				DrawBillboard3D(pd3dDevice, m_vLastRodTip, camRight, camUp, tipSize, tipCol);

				// Extra orbiting spirit orbs around Legendary Tier-3 Ocean Dragon Rod tip!
				if (st.byRodTier >= 3)
				{
					for (int k = 0; k < 2; ++k)
					{
						const float a = st.fTotalElapsed * 3.8f + k * 3.1415926f;
						const D3DXVECTOR3 orb = m_vLastRodTip + D3DXVECTOR3(cosf(a) * 1.6f, sinf(a * 1.4f) * 0.9f, sinf(a) * 1.6f);
						DrawBillboard3D(pd3dDevice, orb, camRight, camUp, 1.05f, D3DCOLOR_ARGB(210, 145, 255, 255));
					}
				}
			}

			// 3) RARE CATCH 3D Golden Pillar of Light + Rotating Water Sunburst Halo!
			if (bIsLocalPlayer && st.fLastRareBurstTimer > 0.0f)
			{
				const float lifeFrac = (std::max)(0.0f, (std::min)(1.0f, st.fLastRareBurstTimer / 3.8f));
				const float env = sinf(lifeFrac * 3.1415926f);
				const float yBase = st.vBobberPos.y + 0.35f;
				pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);

				if (m_pTexVfxSunburst)
				{
					pd3dDevice->SetTexture(0, m_pTexVfxSunburst);
					const float rad = 9.5f + (1.0f - lifeFrac) * 6.5f;
					const float rot = st.fTotalElapsed * 1.4f;
					const float cs = cosf(rot), sn = sinf(rot);
					const BYTE aSun = static_cast<BYTE>(env * 225.0f);
					const DWORD colSun = D3DCOLOR_ARGB(aSun, 255, 218, 92);
					const float rx[4] = { -rad, +rad, -rad, +rad };
					const float rz[4] = { -rad, -rad, +rad, +rad };
					const float uu[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
					const float vv[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
					DxQuad3DVert sq[4];
					for (int k = 0; k < 4; ++k)
					{
						sq[k].x = st.vBobberPos.x + rx[k] * cs - rz[k] * sn;
						sq[k].y = yBase;
						sq[k].z = st.vBobberPos.z + rx[k] * sn + rz[k] * cs;
						sq[k].color = colSun;
						sq[k].u = uu[k];
						sq[k].v = vv[k];
					}
					pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, sq, sizeof(DxQuad3DVert));
				}

				if (m_pTexVfxGlow)
				{
					// Crossed vertical golden beam soaring skyward!
					pd3dDevice->SetTexture(0, m_pTexVfxGlow);
					const float beamH = 38.0f;
					const float beamW = 4.6f * (0.65f + 0.35f * env);
					const BYTE aBot = static_cast<BYTE>(env * 210.0f);
					const DWORD cBot = D3DCOLOR_ARGB(aBot, 255, 224, 110);
					const DWORD cTop = D3DCOLOR_ARGB(0, 255, 200, 60);
					DxQuad3DVert b1[4] = {
						{ st.vBobberPos.x - beamW, yBase + beamH, st.vBobberPos.z, cTop, 0.25f, 0.0f },
						{ st.vBobberPos.x + beamW, yBase + beamH, st.vBobberPos.z, cTop, 0.75f, 0.0f },
						{ st.vBobberPos.x - beamW, yBase,         st.vBobberPos.z, cBot, 0.25f, 0.5f },
						{ st.vBobberPos.x + beamW, yBase,         st.vBobberPos.z, cBot, 0.75f, 0.5f },
					};
					DxQuad3DVert b2[4] = {
						{ st.vBobberPos.x, yBase + beamH, st.vBobberPos.z - beamW, cTop, 0.25f, 0.0f },
						{ st.vBobberPos.x, yBase + beamH, st.vBobberPos.z + beamW, cTop, 0.75f, 0.0f },
						{ st.vBobberPos.x, yBase,         st.vBobberPos.z - beamW, cBot, 0.25f, 0.5f },
						{ st.vBobberPos.x, yBase,         st.vBobberPos.z + beamW, cBot, 0.75f, 0.5f },
					};
					pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, b1, sizeof(DxQuad3DVert));
					pd3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, b2, sizeof(DxQuad3DVert));
				}
			}

			// 4) Render Shared 3D Physics Particle Pool (Droplets & Additive Starlight Motes!)
			if (bIsLocalPlayer)
			{
				for (int pass = 0; pass < 2; ++pass)
				{
					const bool bAddPass = (pass == 1);
					pd3dDevice->SetRenderState(D3DRS_DESTBLEND, bAddPass ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
					LPDIRECT3DTEXTUREQ pTex = bAddPass ? m_pTexVfxGlow : m_pTexVfxDroplet;
					if (!pTex) continue;
					pd3dDevice->SetTexture(0, pTex);

					for (int i = 0; i < MAX_PARTICLES; ++i)
					{
						const Particle3D& pt = m_Particles[i];
						if (!pt.alive || pt.bAdditive != bAddPass) continue;
						const float u = pt.age / pt.life;
						const float fade = (u < 0.15f) ? (u / 0.15f) : (1.0f - (u - 0.15f) / 0.85f);
						const BYTE a = static_cast<BYTE>((std::max)(0.0f, (std::min)(255.0f, fade * pt.alphaPeak * 255.0f)));
						const float sz = pt.sizeStart * (1.0f - u) + pt.sizeEnd * u;
						DrawBillboard3D(pd3dDevice, pt.pos, camRight, camUp, sz, D3DCOLOR_ARGB(a, pt.r, pt.g, pt.b));
					}
				}
			}

			// Restore standard alpha blend for 2D Screen-Space Pro UI
			pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
			pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);

			D3DVIEWPORT9 vp;
			ZeroMemory(&vp, sizeof(vp));
			if (bIsLocalPlayer && SUCCEEDED(pd3dDevice->GetViewport(&vp)) && vp.Width >= 320 && vp.Height >= 240)
			{
				CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
				CD3DFontPar* pFontBig = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 11, _DEFAULT_FONT_SHADOW_FLAG);
				if (!pFontBig) pFontBig = pFont;

				// 5) WORLD-SPACE FLOATING BITE ALERT EMBLEM RIGHT ABOVE THE BOBBER!
				if (st.bActive && st.byPhase == FISHING_PHASE_BITING)
				{
					D3DXVECTOR3 vAlertWorld = st.vBobberPos + D3DXVECTOR3(0.0f, 8.2f, 0.0f);
					D3DXVECTOR3 vScreen(0, 0, 0);
					D3DXVec3Project(&vScreen, &vAlertWorld, &vp, &matProj, &matView, &matIdent);
					if (vScreen.z >= 0.0f && vScreen.z <= 1.0f &&
						vScreen.x >= 40.0f && vScreen.x <= static_cast<float>(vp.Width) - 40.0f &&
						vScreen.y >= 40.0f && vScreen.y <= static_cast<float>(vp.Height) - 180.0f)
					{
						// Elastic pop-in scale + urgent pulse
						const float popT = (std::min)(1.0f, st.fPhaseElapsed / 0.22f);
						const float spring = (popT < 0.7f)
							? (0.35f + 0.90f * (popT / 0.7f))
							: (1.25f - 0.25f * ((popT - 0.7f) / 0.3f));
						const float bobY = sinf(st.fTotalElapsed * 14.0f) * 3.5f;
						const float cx = vScreen.x;
						const float cy = vScreen.y + bobY;

						if (m_pTexVfxSunburst)
						{
							pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
							DrawHudSpriteRot(pd3dDevice, m_pTexVfxSunburst, cx, cy, 56.0f * spring, st.fTotalElapsed * 2.2f, D3DCOLOR_ARGB(215, 255, 200, 68));
							pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
						}
						if (m_pTexUiBiteBadge)
						{
							const float sz = 78.0f * spring;
							DrawHudSprite(pd3dDevice, m_pTexUiBiteBadge, cx - sz * 0.5f, cy - sz * 0.5f, sz, sz, 0xFFFFFFFF);
						}
						if (pFontBig)
						{
							const float pillW = 114.0f;
							const float pillH = 22.0f;
							const float pillX = cx - pillW * 0.5f;
							const float pillY = cy + 38.0f * spring;
							DrawHudGradV(pd3dDevice, pillX, pillY, pillW, pillH, D3DCOLOR_ARGB(235, 168, 92, 14), D3DCOLOR_ARGB(235, 110, 48, 8));
							DrawHudBorder(pd3dDevice, pillX, pillY, pillW, pillH, 1.5f, D3DCOLOR_ARGB(255, 255, 224, 96));
							pFontBig->DrawText(pillX + 10.0f, pillY + 3.0f, D3DCOLOR_ARGB(255, 255, 250, 210),
								Thai(L"\u0e01\u0e14 [SPACE] \u0e14\u0e36\u0e07!").c_str(), 0L, TRUE);
						}
					}
				}

				// 6) EPIC TOP-CENTER CATCH CELEBRATION BANNER (Normal & Radiant Legendary!)
				if (st.fLastMsgTimer > 0.0f && st.szLastReward[0] != '\0')
				{
					const float totalDur = st.bLastRare ? 4.8f : 3.6f;
					const float elapsed = (std::max)(0.0f, totalDur - st.fLastMsgTimer);
					const float enterT = (std::min)(1.0f, elapsed / 0.28f);
					const float enterEase = 1.0f - (1.0f - enterT) * (1.0f - enterT);
					const float exitAlpha = (st.fLastMsgTimer < 0.6f) ? (st.fLastMsgTimer / 0.6f) : 1.0f;
					const BYTE masterA = static_cast<BYTE>((std::max)(0.0f, (std::min)(255.0f, enterEase * exitAlpha * 255.0f)));

					const float bw = st.bLastRare ? 448.0f : 390.0f;
					const float bh = 74.0f;
					const float bx = (static_cast<float>(vp.Width) - bw) * 0.5f;
					const float by = 78.0f + (1.0f - enterEase) * (-26.0f);

					// Soft shadow
					DrawHudRect(pd3dDevice, bx + 4.0f, by + 5.0f, bw, bh, D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.55f), 0, 0, 0));

					// Ornate banner body gradient
					if (st.bLastRare)
					{
						DrawHudGradV(pd3dDevice, bx, by, bw, bh,
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.94f), 46, 30, 8),
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.96f), 18, 12, 6));
						// Animated shimmering gold highlight strip across top
						DrawHudGradH(pd3dDevice, bx + 2.0f, by + 2.0f, bw - 4.0f, 22.0f,
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.72f), 130, 86, 16),
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.25f), 50, 32, 8));
						DrawHudBorder(pd3dDevice, bx, by, bw, bh, 2.0f, D3DCOLOR_ARGB(masterA, 255, 214, 76));
						DrawHudBorder(pd3dDevice, bx + 3.0f, by + 3.0f, bw - 6.0f, bh - 6.0f, 1.0f, D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.65f), 255, 240, 155));
						DrawHudCornerStuds(pd3dDevice, bx, by, bw, bh, 5.0f, D3DCOLOR_ARGB(masterA, 255, 238, 145));
					}
					else
					{
						DrawHudGradV(pd3dDevice, bx, by, bw, bh,
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.92f), 14, 34, 52),
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.95f), 8, 16, 28));
						DrawHudGradH(pd3dDevice, bx + 2.0f, by + 2.0f, bw - 4.0f, 20.0f,
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.60f), 22, 68, 92),
							D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.15f), 12, 24, 38));
						DrawHudBorder(pd3dDevice, bx, by, bw, bh, 1.5f, D3DCOLOR_ARGB(masterA, 102, 214, 238));
						DrawHudCornerStuds(pd3dDevice, bx, by, bw, bh, 4.0f, D3DCOLOR_ARGB(masterA, 212, 184, 102));
					}

					// Left Koi Crest Medallion + Rotating Sunburst Halo!
					const float embCx = bx + 42.0f;
					const float embCy = by + bh * 0.5f;
					if (m_pTexVfxSunburst)
					{
						pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
						const float sunRad = st.bLastRare ? 58.0f : 38.0f;
						const DWORD sunCol = st.bLastRare
							? D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.85f), 255, 212, 74)
							: D3DCOLOR_ARGB(static_cast<BYTE>(masterA * 0.50f), 90, 225, 255);
						DrawHudSpriteRot(pd3dDevice, m_pTexVfxSunburst, embCx, embCy, sunRad, elapsed * 1.4f, sunCol);
						pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
					}
					if (m_pTexUiEmblem)
					{
						DrawHudSprite(pd3dDevice, m_pTexUiEmblem, embCx - 31.0f, embCy - 31.0f, 62.0f, 62.0f, D3DCOLOR_ARGB(masterA, 255, 255, 255));
					}

					// Sparkle starlight glints twinkling on rare banner
					if (st.bLastRare && m_pTexVfxGlow)
					{
						pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
						for (int s = 0; s < 5; ++s)
						{
							const float sp = 0.5f + 0.5f * sinf(elapsed * 6.5f + s * 1.35f);
							const float sx = bx + 95.0f + s * 78.0f;
							const float sy = by + 14.0f + (s % 2) * 44.0f;
							DrawHudSprite(pd3dDevice, m_pTexVfxGlow, sx - 12.0f * sp, sy - 12.0f * sp, 24.0f * sp, 24.0f * sp,
								D3DCOLOR_ARGB(static_cast<BYTE>(masterA * sp * 0.9f), 255, 232, 128));
						}
						pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
					}

					// Banner text content
					if (pFont && pFontBig)
					{
						const float tx = bx + 84.0f;
						std::string titleStr = st.bLastRare
							? Thai(L"\u2605 \u0e23\u0e32\u0e07\u0e27\u0e31\u0e25\u0e41\u0e23\u0e23\u0e4c\u0e23\u0e30\u0e14\u0e31\u0e1a\u0e15\u0e33\u0e19\u0e32\u0e19! \u2605")
							: Thai(L"\u0e15\u0e01\u0e1b\u0e25\u0e32\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08!");
						if (st.bLastPerfectHit)
							titleStr += Thai(L"   [PERFECT!]");
						else if (st.bLastActiveBonus)
							titleStr += Thai(L"   [\u0e42\u0e1a\u0e19\u0e31\u0e2a\u0e14\u0e36\u0e07\u0e40\u0e2d\u0e07!]");

						const DWORD titleCol = st.bLastRare
							? D3DCOLOR_ARGB(masterA, 255, 224, 92)
							: D3DCOLOR_ARGB(masterA, 130, 232, 255);
						pFont->DrawText(tx, by + 6.0f, titleCol, titleStr.c_str(), 0L, TRUE);

						std::string rewardLine = st.szLastReward;
						if (st.wLastRewardCount > 1)
						{
							char cbuf[24] = { 0 };
							_snprintf_s(cbuf, sizeof(cbuf), _TRUNCATE, " x%u", static_cast<unsigned>(st.wLastRewardCount));
							rewardLine += cbuf;
						}
						pFontBig->DrawText(tx, by + 26.0f,
							st.bLastRare ? D3DCOLOR_ARGB(masterA, 255, 248, 200) : D3DCOLOR_ARGB(masterA, 245, 252, 255),
							rewardLine.c_str(), 0L, TRUE);

						if (st.dwLastBonusGold > 0)
						{
							char gbuf[64] = { 0 };
							_snprintf_s(gbuf, sizeof(gbuf), _TRUNCATE, "+%s Gold", FormatGoldCompact(st.dwLastBonusGold).c_str());
							pFont->DrawText(tx, by + 51.0f, D3DCOLOR_ARGB(masterA, 255, 212, 96), gbuf, 0L, TRUE);
						}
					}
				}

				// 7) PRO INTERACTIVE FISHING COMMAND CONSOLE (Bottom-Center)
				if (st.bActive)
				{
					const float panelW = 524.0f;
					const float panelH = 132.0f;
					const float px = (static_cast<float>(vp.Width) - panelW) * 0.5f;
					const float py = static_cast<float>(vp.Height) - 224.0f;

					const int tier = (std::max)(0, (std::min)(3, static_cast<int>(st.byRodTier)));
					const DWORD tierCol = GetTierColor(tier);
					const bool bBite = (st.byPhase == FISHING_PHASE_BITING);
					const bool bReel = (st.byPhase == FISHING_PHASE_REELING);
					const float pulse = 0.5f + 0.5f * sinf(st.fTotalElapsed * 12.0f);

					// Drop shadow
					DrawHudRect(pd3dDevice, px + 5.0f, py + 6.0f, panelW, panelH, D3DCOLOR_ARGB(140, 0, 0, 0));

					// Main Obsidian-Navy Glass Body
					const DWORD bgTop = bBite ? D3DCOLOR_ARGB(236, 36, 26, 12) : D3DCOLOR_ARGB(232, 14, 24, 38);
					const DWORD bgBot = bBite ? D3DCOLOR_ARGB(242, 16, 12, 8)  : D3DCOLOR_ARGB(240, 7, 12, 22);
					DrawHudGradV(pd3dDevice, px, py, panelW, panelH, bgTop, bgBot);

					// Top Header Ribbon + Specular Hairline
					DrawHudGradH(pd3dDevice, px + 2.0f, py + 2.0f, panelW - 4.0f, 28.0f,
						bBite ? D3DCOLOR_ARGB(210, 96, 60, 14) : D3DCOLOR_ARGB(210, 22, 38, 60),
						D3DCOLOR_ARGB(180, 12, 20, 34));
					DrawHudRect(pd3dDevice, px + 2.0f, py + 2.0f, panelW - 4.0f, 1.5f, D3DCOLOR_ARGB(160, 255, 228, 145));
					DrawHudRect(pd3dDevice, px + 2.0f, py + 30.0f, panelW - 4.0f, 1.0f, D3DCOLOR_ARGB(140, 198, 162, 76));

					// Ornate Double Imperial-Gold Border + Corner Studs
					const DWORD outerBorder = bBite
						? D3DCOLOR_ARGB(255, 255, static_cast<BYTE>(192 + 60 * pulse), 64)
						: D3DCOLOR_ARGB(245, 202, 166, 82);
					DrawHudBorder(pd3dDevice, px, py, panelW, panelH, 1.8f, outerBorder);
					DrawHudBorder(pd3dDevice, px + 3.0f, py + 3.0f, panelW - 6.0f, panelH - 6.0f, 1.0f, D3DCOLOR_ARGB(70, 130, 175, 215));
					DrawHudCornerStuds(pd3dDevice, px, py, panelW, panelH, 5.0f, D3DCOLOR_ARGB(255, 248, 220, 132));

					// Header Crest + Rod Name + Mode Pill + Live Session Stats
					if (m_pTexUiEmblem)
						DrawHudSprite(pd3dDevice, m_pTexUiEmblem, px + 8.0f, py + 3.0f, 24.0f, 24.0f, 0xFFFFFFFF);

					if (pFont)
					{
						const char* rodName = st.szRodName[0] ? st.szRodName : Thai(L"\u0e04\u0e31\u0e19\u0e40\u0e1a\u0e47\u0e14\u0e15\u0e01\u0e1b\u0e25\u0e32").c_str();
						pFont->DrawText(px + 36.0f, py + 8.0f, tierCol, rodName, 0L, TRUE);

						// Mode Pill Badge
						const char* modeLabel = (st.byMode == FISHING_MODE_AFK) ? "AFK"
							: (st.byMode == FISHING_MODE_MINIGAME ? "MINI" : "HYBRID");
						const float pillX = px + 210.0f;
						DrawHudRect(pd3dDevice, pillX, py + 7.0f, 48.0f, 16.0f, D3DCOLOR_ARGB(200, 18, 52, 76));
						DrawHudBorder(pd3dDevice, pillX, py + 7.0f, 48.0f, 16.0f, 1.0f, D3DCOLOR_ARGB(200, 92, 198, 238));
						pFont->DrawText(pillX + 6.0f, py + 8.0f, D3DCOLOR_ARGB(255, 165, 238, 255), modeLabel, 0L, TRUE);

						// Right-aligned live stats strip
						char statsBuf[128] = { 0 };
						_snprintf_s(statsBuf, sizeof(statsBuf), _TRUNCATE, "%s:%u  %s:%u  +%sG",
							Thai(L"\u0e1b\u0e25\u0e32").c_str(), static_cast<unsigned>(st.dwSessionCatches),
							Thai(L"\u0e41\u0e23\u0e23\u0e4c").c_str(), static_cast<unsigned>(st.dwSessionRareCatches),
							FormatGoldCompact(st.ullSessionGold).c_str());
						pFont->DrawText(px + 268.0f, py + 8.0f, D3DCOLOR_ARGB(255, 245, 224, 148), statsBuf, 0L, TRUE);
					}

					// ---- LEFT EQUIPMENT RACK: Rod Slot + Bait Slot ----
					const float slotY = py + 40.0f;
					const float slotSz = 44.0f;
					const float rodSlotX = px + 12.0f;
					const float baitSlotX = px + 62.0f;

					// Rod Slot
					DrawHudGradV(pd3dDevice, rodSlotX, slotY, slotSz, slotSz, D3DCOLOR_ARGB(230, 16, 26, 40), D3DCOLOR_ARGB(235, 8, 12, 22));
					if (m_pTexRodIcons[tier])
						DrawHudSprite(pd3dDevice, m_pTexRodIcons[tier], rodSlotX + 4.0f, slotY + 4.0f, 36.0f, 36.0f, 0xFFFFFFFF);
					DrawHudBorder(pd3dDevice, rodSlotX, slotY, slotSz, slotSz, 1.5f, tierCol);
					if (pFont)
					{
						char tBuf[8] = { 0 };
						_snprintf_s(tBuf, sizeof(tBuf), _TRUNCATE, "T%d", tier);
						DrawHudRect(pd3dDevice, rodSlotX + 2.0f, slotY + 2.0f, 18.0f, 13.0f, D3DCOLOR_ARGB(200, 8, 12, 20));
						pFont->DrawText(rodSlotX + 4.0f, slotY + 2.0f, tierCol, tBuf, 0L, TRUE);
					}

					// Bait Slot
					DrawHudGradV(pd3dDevice, baitSlotX, slotY, slotSz, slotSz, D3DCOLOR_ARGB(230, 16, 26, 40), D3DCOLOR_ARGB(235, 8, 12, 22));
					const bool bHasBait = (st.wBaitCount > 0 && st.byBaitTier > 0);
					LPDIRECT3DTEXTUREQ pBaitTex = (st.byBaitTier >= 2) ? m_pTexBaitIcons[1] : m_pTexBaitIcons[0];
					if (pBaitTex)
					{
						const DWORD baitTint = bHasBait ? 0xFFFFFFFF : D3DCOLOR_ARGB(95, 140, 150, 165);
						DrawHudSprite(pd3dDevice, pBaitTex, baitSlotX + 4.0f, slotY + 4.0f, 36.0f, 36.0f, baitTint);
					}
					const DWORD baitBorder = bHasBait
						? (st.byBaitTier >= 2 ? D3DCOLOR_ARGB(245, 255, 208, 80) : D3DCOLOR_ARGB(235, 92, 212, 180))
						: D3DCOLOR_ARGB(140, 95, 110, 128);
					DrawHudBorder(pd3dDevice, baitSlotX, slotY, slotSz, slotSz, 1.5f, baitBorder);
					if (pFont)
					{
						char bBuf[16] = { 0 };
						if (bHasBait) _snprintf_s(bBuf, sizeof(bBuf), _TRUNCATE, "x%u", static_cast<unsigned>(st.wBaitCount));
						else _snprintf_s(bBuf, sizeof(bBuf), _TRUNCATE, "0");
						DrawHudRect(pd3dDevice, baitSlotX + 12.0f, slotY + 29.0f, 30.0f, 13.0f, D3DCOLOR_ARGB(210, 8, 12, 20));
						pFont->DrawText(baitSlotX + 14.0f, slotY + 29.0f,
							bHasBait ? D3DCOLOR_ARGB(255, 240, 252, 210) : D3DCOLOR_ARGB(180, 170, 175, 185), bBuf, 0L, TRUE);
					}

					// Under-slot caption
					if (pFont)
					{
						pFont->DrawText(rodSlotX + 4.0f, slotY + 47.0f, D3DCOLOR_ARGB(200, 180, 198, 220),
							Thai(L"\u0e04\u0e31\u0e19\u0e40\u0e1a\u0e47\u0e14").c_str(), 0L, TRUE);
						pFont->DrawText(baitSlotX + 6.0f, slotY + 47.0f,
							bHasBait ? D3DCOLOR_ARGB(230, 138, 240, 205) : D3DCOLOR_ARGB(165, 150, 165, 180),
							Thai(L"\u0e40\u0e2b\u0e22\u0e37\u0e48\u0e2d").c_str(), 0L, TRUE);
					}

					// ---- CENTER PANEL: Status + Pro Tension / Sweet-Spot Bar + Recent Catch Log ----
					const float midX = px + 118.0f;
					const float midW = 282.0f;

					if (pFont)
					{
						std::string statusTxt;
						DWORD statusCol = D3DCOLOR_ARGB(255, 222, 242, 255);
						if (st.byPhase == FISHING_PHASE_CASTING)
						{
							statusTxt = Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e40\u0e2b\u0e27\u0e35\u0e48\u0e22\u0e07\u0e40\u0e1a\u0e47\u0e14\u0e25\u0e07\u0e19\u0e49\u0e33...");
						}
						else if (st.byPhase == FISHING_PHASE_WAITING)
						{
							statusTxt = (st.byMode == FISHING_MODE_AFK)
								? Thai(L"\u0e23\u0e2d\u0e1b\u0e25\u0e32\u0e01\u0e34\u0e19\u0e40\u0e1a\u0e47\u0e14... (AFK \u0e2d\u0e2d\u0e42\u0e15\u0e49)")
								: Thai(L"\u0e23\u0e2d\u0e1b\u0e25\u0e32\u0e01\u0e34\u0e19\u0e40\u0e1a\u0e47\u0e14... (\u0e40\u0e15\u0e23\u0e35\u0e22\u0e21\u0e01\u0e14 SPACE!)");
						}
						else if (st.byPhase == FISHING_PHASE_BITING)
						{
							statusTxt = Thai(L"!! \u0e1b\u0e25\u0e32\u0e01\u0e34\u0e19\u0e40\u0e1a\u0e47\u0e14\u0e41\u0e25\u0e49\u0e27 !! \u0e40\u0e25\u0e47\u0e07\u0e42\u0e0b\u0e19\u0e17\u0e2d\u0e07\u0e41\u0e25\u0e49\u0e27\u0e01\u0e14 SPACE!");
							statusCol = D3DCOLOR_ARGB(255, 255, static_cast<BYTE>(210 + 42 * pulse), 76);
						}
						else if (st.byPhase == FISHING_PHASE_REELING)
						{
							statusTxt = st.szLastReward[0]
								? (Thai(L"\u0e14\u0e36\u0e07\u0e02\u0e36\u0e49\u0e19\u0e21\u0e32\u0e41\u0e25\u0e49\u0e27: ") + st.szLastReward)
								: Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e2b\u0e21\u0e38\u0e19\u0e23\u0e2d\u0e01\u0e14\u0e36\u0e07\u0e1b\u0e25\u0e32\u0e02\u0e36\u0e49\u0e19\u0e1d\u0e31\u0e48\u0e07...");
							statusCol = st.bLastRare ? D3DCOLOR_ARGB(255, 255, 218, 72) : D3DCOLOR_ARGB(255, 118, 255, 175);
						}
						pFont->DrawText(midX, py + 38.0f, statusCol, statusTxt.c_str(), 0L, TRUE);
					}

					// Pro Timing / Tension Gauge Bar
					const float barX = midX;
					const float barY = py + 57.0f;
					const float barW = midW;
					const float barH = 22.0f;
					DrawHudGradV(pd3dDevice, barX, barY, barW, barH, D3DCOLOR_ARGB(235, 6, 10, 18), D3DCOLOR_ARGB(235, 12, 18, 28));

					const float innerX = barX + 2.0f;
					const float innerY = barY + 2.0f;
					const float innerW = barW - 4.0f;
					const float innerH = barH - 4.0f;

					if (st.byPhase == FISHING_PHASE_CASTING)
					{
						const float p = (st.fPhaseDuration > 0.01f) ? (std::min)(1.0f, st.fPhaseElapsed / st.fPhaseDuration) : 0.5f;
						DrawHudGradH(pd3dDevice, innerX, innerY, innerW * p, innerH, D3DCOLOR_ARGB(225, 42, 145, 220), D3DCOLOR_ARGB(245, 120, 232, 255));
					}
					else if (st.byPhase == FISHING_PHASE_WAITING)
					{
						// Calm scanning ocean-sonar glow wave
						const float scan = 0.5f + 0.5f * sinf(st.fTotalElapsed * 2.1f);
						const float segW = innerW * 0.32f;
						const float segX = innerX + (innerW - segW) * scan;
						DrawHudGradH(pd3dDevice, innerX, innerY, innerW, innerH, D3DCOLOR_ARGB(80, 18, 62, 105), D3DCOLOR_ARGB(80, 12, 42, 74));
						DrawHudGradH(pd3dDevice, segX, innerY, segW * 0.5f, innerH, D3DCOLOR_ARGB(30, 56, 182, 245), D3DCOLOR_ARGB(225, 88, 224, 255));
						DrawHudGradH(pd3dDevice, segX + segW * 0.5f, innerY, segW * 0.5f, innerH, D3DCOLOR_ARGB(225, 88, 224, 255), D3DCOLOR_ARGB(30, 56, 182, 245));
					}
					else if (st.byPhase == FISHING_PHASE_BITING)
					{
						// Countdown urgency bar background
						const float rem = (st.fPhaseDuration > 0.01f) ? (std::max)(0.0f, 1.0f - (st.fPhaseElapsed / st.fPhaseDuration)) : 0.5f;
						DrawHudGradH(pd3dDevice, innerX, innerY, innerW * rem, innerH, D3DCOLOR_ARGB(140, 180, 68, 18), D3DCOLOR_ARGB(165, 245, 145, 28));

						// Glowing Golden Sweet-Spot Target Zone!
						const float zStart = (std::max)(0.0f, st.fSweetSpotCenter - st.fSweetSpotWidth * 0.5f);
						const float zEnd = (std::min)(1.0f, st.fSweetSpotCenter + st.fSweetSpotWidth * 0.5f);
						const float zx = innerX + innerW * zStart;
						const float zw = innerW * (zEnd - zStart);
						DrawHudGradV(pd3dDevice, zx, innerY, zw, innerH,
							D3DCOLOR_ARGB(220, 255, 232, 92), D3DCOLOR_ARGB(220, 228, 160, 22));
						DrawHudBorder(pd3dDevice, zx, innerY, zw, innerH, 1.2f, D3DCOLOR_ARGB(255, 255, 252, 200));

						// Crisp Moving Timing Needle!
						const float nx = innerX + innerW * (std::max)(0.0f, (std::min)(1.0f, st.fCursorPos));
						const bool bInSweet = fabsf(st.fCursorPos - st.fSweetSpotCenter) <= (st.fSweetSpotWidth * 0.52f);
						DrawHudRect(pd3dDevice, nx - 3.0f, barY - 2.0f, 6.0f, barH + 4.0f,
							bInSweet ? D3DCOLOR_ARGB(255, 120, 255, 165) : D3DCOLOR_ARGB(255, 255, 255, 255));
						DrawHudBorder(pd3dDevice, nx - 3.0f, barY - 2.0f, 6.0f, barH + 4.0f, 1.0f, D3DCOLOR_ARGB(255, 20, 28, 42));
					}
					else if (st.byPhase == FISHING_PHASE_REELING)
					{
						DrawHudGradH(pd3dDevice, innerX, innerY, innerW, innerH,
							st.bLastRare ? D3DCOLOR_ARGB(245, 245, 175, 28) : D3DCOLOR_ARGB(240, 42, 198, 138),
							st.bLastRare ? D3DCOLOR_ARGB(255, 255, 240, 120) : D3DCOLOR_ARGB(250, 118, 255, 195));
					}

					// Subtle gauge tick marks + metallic bar border
					for (int tk = 1; tk < 4; ++tk)
					{
						const float tx = innerX + innerW * (static_cast<float>(tk) * 0.25f);
						DrawHudRect(pd3dDevice, tx, innerY, 1.0f, 4.0f, D3DCOLOR_ARGB(110, 220, 235, 255));
						DrawHudRect(pd3dDevice, tx, innerY + innerH - 4.0f, 1.0f, 4.0f, D3DCOLOR_ARGB(110, 220, 235, 255));
					}
					DrawHudBorder(pd3dDevice, barX, barY, barW, barH, 1.2f,
						bBite ? D3DCOLOR_ARGB(255, 255, 214, 88) : D3DCOLOR_ARGB(195, 118, 152, 192));

					// Bottom Strip: Active Bonuses + Recent Catch Ticker
					if (pFont)
					{
						char subBuf[160] = { 0 };
						if (st.nRecentCount > 0 && st.szRecentName[0][0])
						{
							_snprintf_s(subBuf, sizeof(subBuf), _TRUNCATE, "%s: %s%s",
								Thai(L"\u0e25\u0e48\u0e32\u0e2a\u0e38\u0e14").c_str(),
								st.szRecentName[0],
								st.dwActiveStreak >= 2 ? (std::string("  |  Streak x") + std::to_string(static_cast<unsigned long long>(st.dwActiveStreak))).c_str() : "");
							pFont->DrawText(midX, py + 85.0f,
								st.bRecentRare[0] ? D3DCOLOR_ARGB(255, 255, 215, 88) : D3DCOLOR_ARGB(235, 168, 236, 205),
								subBuf, 0L, TRUE);
						}
						else
						{
							pFont->DrawText(midX, py + 85.0f, D3DCOLOR_ARGB(200, 156, 184, 214),
								Thai(L"\u0e01\u0e14 SPACE \u0e2b\u0e23\u0e37\u0e2d\u0e04\u0e25\u0e34\u0e01\u0e1b\u0e38\u0e48\u0e21 [\u0e14\u0e36\u0e07\u0e40\u0e1a\u0e47\u0e14] \u0e23\u0e31\u0e1a\u0e42\u0e1a\u0e19\u0e31\u0e2a\u0e41\u0e23\u0e23\u0e4c +25%").c_str(), 0L, TRUE);
						}

						// Bonus readout line
						std::string bonusLine = bHasBait
							? (st.byBaitTier >= 2
								? Thai(L"\u0e40\u0e2b\u0e22\u0e37\u0e48\u0e2d\u0e40\u0e17\u0e1e: \u0e41\u0e23\u0e23\u0e4c +40% \u0e40\u0e23\u0e47\u0e27 +15%")
								: Thai(L"\u0e40\u0e2b\u0e22\u0e37\u0e48\u0e2d\u0e17\u0e31\u0e48\u0e27\u0e44\u0e1b: \u0e41\u0e23\u0e23\u0e4c +15% \u0e40\u0e23\u0e47\u0e27 +5%"))
							: Thai(L"\u0e1e\u0e01\u0e40\u0e2b\u0e22\u0e37\u0e48\u0e2d\u0e15\u0e01\u0e1b\u0e25\u0e32\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e40\u0e1e\u0e34\u0e48\u0e21\u0e42\u0e2d\u0e01\u0e32\u0e2a\u0e2d\u0e2d\u0e01\u0e02\u0e2d\u0e07\u0e41\u0e23\u0e23\u0e4c!");
						pFont->DrawText(midX, py + 104.0f,
							bHasBait ? D3DCOLOR_ARGB(235, 130, 224, 255) : D3DCOLOR_ARGB(175, 150, 170, 195),
							bonusLine.c_str(), 0L, TRUE);
					}

					// ---- RIGHT INTERACTIVE BUTTONS (Mouse-Clickable!) ----
					const float btnX = px + 410.0f;
					const float btnW = 102.0f;

					// 1) [ดึงเบ็ด!] Button
					const float reelY = py + 40.0f;
					const float reelH = 40.0f;
					st.rcReelBtn[0] = btnX; st.rcReelBtn[1] = reelY; st.rcReelBtn[2] = btnW; st.rcReelBtn[3] = reelH;
					if (bBite)
					{
						const DWORD rTop = st.bHoverReel
							? D3DCOLOR_ARGB(255, 255, 228, 92)
							: D3DCOLOR_ARGB(255, 245, static_cast<BYTE>(178 + 48 * pulse), 38);
						const DWORD rBot = st.bHoverReel
							? D3DCOLOR_ARGB(255, 210, 140, 18)
							: D3DCOLOR_ARGB(255, 176, 98, 12);
						DrawHudGradV(pd3dDevice, btnX, reelY, btnW, reelH, rTop, rBot);
						DrawHudBorder(pd3dDevice, btnX, reelY, btnW, reelH, 2.0f, D3DCOLOR_ARGB(255, 255, 248, 188));
					}
					else
					{
						const DWORD rTop = st.bHoverReel ? D3DCOLOR_ARGB(225, 36, 58, 86) : D3DCOLOR_ARGB(215, 24, 40, 62);
						const DWORD rBot = D3DCOLOR_ARGB(225, 14, 24, 38);
						DrawHudGradV(pd3dDevice, btnX, reelY, btnW, reelH, rTop, rBot);
						DrawHudBorder(pd3dDevice, btnX, reelY, btnW, reelH, 1.2f,
							bReel ? D3DCOLOR_ARGB(235, 92, 232, 165) : D3DCOLOR_ARGB(175, 110, 142, 178));
					}
					if (pFont && pFontBig)
					{
						pFontBig->DrawText(btnX + 18.0f, reelY + 6.0f,
							bBite ? D3DCOLOR_ARGB(255, 28, 16, 4) : D3DCOLOR_ARGB(210, 175, 202, 228),
							Thai(L"\u0e14\u0e36\u0e07\u0e40\u0e1a\u0e47\u0e14!").c_str(), 0L, !bBite);
						pFont->DrawText(btnX + 24.0f, reelY + 23.0f,
							bBite ? D3DCOLOR_ARGB(255, 65, 34, 6) : D3DCOLOR_ARGB(170, 140, 166, 194),
							"[SPACE]", 0L, !bBite);
					}

					// 2) [หยุดตก] Button
					const float stopY = py + 88.0f;
					const float stopH = 30.0f;
					st.rcStopBtn[0] = btnX; st.rcStopBtn[1] = stopY; st.rcStopBtn[2] = btnW; st.rcStopBtn[3] = stopH;
					DrawHudGradV(pd3dDevice, btnX, stopY, btnW, stopH,
						st.bHoverStop ? D3DCOLOR_ARGB(245, 148, 38, 44) : D3DCOLOR_ARGB(225, 86, 24, 30),
						st.bHoverStop ? D3DCOLOR_ARGB(245, 96, 18, 24) : D3DCOLOR_ARGB(235, 52, 14, 18));
					DrawHudBorder(pd3dDevice, btnX, stopY, btnW, stopH, 1.2f,
						st.bHoverStop ? D3DCOLOR_ARGB(255, 255, 138, 138) : D3DCOLOR_ARGB(210, 198, 92, 92));
					if (pFont)
					{
						pFont->DrawText(btnX + 12.0f, stopY + 8.0f, D3DCOLOR_ARGB(255, 252, 224, 224),
							Thai(L"\u0e2b\u0e22\u0e38\u0e14\u0e15\u0e01 [ESC]").c_str(), 0L, TRUE);
					}
				}
			}

			saved.Restore(pd3dDevice);
		}
	};
}
