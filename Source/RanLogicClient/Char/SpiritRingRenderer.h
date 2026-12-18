#pragma once

#include "../../RanLogic/FeatureSet1/RebirthVisualRules.h"
#include <d3d9.h>
#include <d3dx9.h>
#include <windows.h>
#include <string>
#include <vector>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <cstring>

namespace gsfeature
{
	// =========================================================================
	// GS Tang San 3D Floating Spirit Rings Renderer (Douluo Dalu / Soul Land)
	//  - Renders 1..9 horizontal 360-degree floating spirit rings around each
	//    character in the true 3D SoftAlpha pass (full Z-buffer occlusion so
	//    the back arc wraps BEHIND the torso and the front arc wraps IN FRONT).
	//  - Automatically bound to existing Reborn rank (m_wRebornNum / GetGSRebirthRound)
	//    and respects the native "ออร่า: ทั้งหมด / เฉพาะตัวเอง / ปิด" toggle.
	//  - Hot-reload configurable via:
	//      Data\GUI\CustomEffects\SpiritRings\SpiritRings.ini
	// =========================================================================
	class SpiritRingRenderer
	{
	public:
		enum ERingStyle : BYTE
		{
			STYLE_STANDARD = 0, // Crisp glowing double band + subtle outer flares (10yr..10k yr)
			STYLE_SPIKED   = 1, // Fiery curved 8-spike ring (100k..700k yr)
			STYLE_GOD      = 2, // Ornate 8-crystal divine ring (Sea God / Asura / Gold God)
		};

		struct SRingSpec
		{
			DWORD      dwColor;          // Main additive color (0x00RRGGBB)
			DWORD      dwSecondaryColor; // Optional second layer (e.g. gold core on Sea-God blue-gold, or violet rim on Black)
			BYTE       byStyle;          // ERingStyle
			bool       bDarkCore;        // True for 10,000-yr Obsidian Black ring (alpha-blended jet-black core + violet rim)
			bool       bHasSecondary;    // True for dual-tone divine rings (e.g. Sea God Blue-Gold, Green-Gold)

			SRingSpec()
				: dwColor(0xFFE040)
				, dwSecondaryColor(0x000000)
				, byStyle(STYLE_STANDARD)
				, bDarkCore(false)
				, bHasSecondary(false)
			{}
		};

	private:
		struct RingVert
		{
			float x, y, z;
			DWORD color;
			float u, v;
		};
		static const DWORD RING_FVF = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;

		struct SavedD3DState
		{
			DWORD lighting, zEnable, zWrite, cull, alphaBlend, srcBlend, dstBlend, fvf;
			DWORD tssColorOp0, tssColorArg1, tssColorArg2, tssAlphaOp0, tssAlphaArg1, tssAlphaArg2;
			DWORD tssColorOp1, tssAlphaOp1, fogEnable;
			D3DXMATRIX matWorld;
			LPDIRECT3DBASETEXTURE9 tex0;
			LPDIRECT3DVERTEXSHADER9 vs;
			LPDIRECT3DPIXELSHADER9 ps;

			void Capture(LPDIRECT3DDEVICEQ dev)
			{
				dev->GetRenderState(D3DRS_LIGHTING, &lighting);
				dev->GetRenderState(D3DRS_ZENABLE, &zEnable);
				dev->GetRenderState(D3DRS_ZWRITEENABLE, &zWrite);
				dev->GetRenderState(D3DRS_CULLMODE, &cull);
				dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &alphaBlend);
				dev->GetRenderState(D3DRS_SRCBLEND, &srcBlend);
				dev->GetRenderState(D3DRS_DESTBLEND, &dstBlend);
				dev->GetRenderState(D3DRS_FOGENABLE, &fogEnable);
				dev->GetFVF(&fvf);
				dev->GetTextureStageState(0, D3DTSS_COLOROP, &tssColorOp0);
				dev->GetTextureStageState(0, D3DTSS_COLORARG1, &tssColorArg1);
				dev->GetTextureStageState(0, D3DTSS_COLORARG2, &tssColorArg2);
				dev->GetTextureStageState(0, D3DTSS_ALPHAOP, &tssAlphaOp0);
				dev->GetTextureStageState(0, D3DTSS_ALPHAARG1, &tssAlphaArg1);
				dev->GetTextureStageState(0, D3DTSS_ALPHAARG2, &tssAlphaArg2);
				dev->GetTextureStageState(1, D3DTSS_COLOROP, &tssColorOp1);
				dev->GetTextureStageState(1, D3DTSS_ALPHAOP, &tssAlphaOp1);
				dev->GetTransform(D3DTS_WORLD, &matWorld);
				tex0 = NULL;
				dev->GetTexture(0, &tex0);
				vs = NULL; ps = NULL;
				dev->GetVertexShader(&vs);
				dev->GetPixelShader(&ps);
			}

			void Restore(LPDIRECT3DDEVICEQ dev)
			{
				dev->SetVertexShader(vs); if (vs) vs->Release();
				dev->SetPixelShader(ps);  if (ps) ps->Release();
				dev->SetTexture(0, tex0); if (tex0) tex0->Release();
				dev->SetTransform(D3DTS_WORLD, &matWorld);
				dev->SetFVF(fvf);
				dev->SetTextureStageState(0, D3DTSS_COLOROP, tssColorOp0);
				dev->SetTextureStageState(0, D3DTSS_COLORARG1, tssColorArg1);
				dev->SetTextureStageState(0, D3DTSS_COLORARG2, tssColorArg2);
				dev->SetTextureStageState(0, D3DTSS_ALPHAOP, tssAlphaOp0);
				dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, tssAlphaArg1);
				dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, tssAlphaArg2);
				dev->SetTextureStageState(1, D3DTSS_COLOROP, tssColorOp1);
				dev->SetTextureStageState(1, D3DTSS_ALPHAOP, tssAlphaOp1);
				dev->SetRenderState(D3DRS_FOGENABLE, fogEnable);
				dev->SetRenderState(D3DRS_DESTBLEND, dstBlend);
				dev->SetRenderState(D3DRS_SRCBLEND, srcBlend);
				dev->SetRenderState(D3DRS_ALPHABLENDENABLE, alphaBlend);
				dev->SetRenderState(D3DRS_CULLMODE, cull);
				dev->SetRenderState(D3DRS_ZWRITEENABLE, zWrite);
				dev->SetRenderState(D3DRS_ZENABLE, zEnable);
				dev->SetRenderState(D3DRS_LIGHTING, lighting);
			}
		};

		LPDIRECT3DDEVICEQ  m_pLastDevice;
		LPDIRECT3DTEXTUREQ m_pTexStandard;
		LPDIRECT3DTEXTUREQ m_pTexSpiked;
		LPDIRECT3DTEXTUREQ m_pTexGod;
		LPDIRECT3DTEXTUREQ m_pTexDarkCore;
		bool               m_bTexAttempted;

		// Hot-reload INI settings
		bool               m_bEnabled;
		unsigned           m_uPreviewRankZero;   // 0 = disabled; 1..10 = preview rings on Reborn 0 characters!
		float              m_fBaseRadius;        // Base ring radius around character (world units)
		float              m_fRadiusStep;        // Subtle outward taper per higher ring
		float              m_fMinHeight;         // Lowest oscillation height above feet
		float              m_fMaxHeight;         // Highest oscillation height above feet
		float              m_fWaveAmp;           // Vertical harmonic bobbing amplitude
		float              m_fWaveSpeed;         // Vertical wave frequency (rad/s)
		float              m_fRotSpeed;          // Base rotation speed (rad/s)
		float              m_fTiltDeg;           // Subtle 3D precession tilt in degrees
		float              m_fAlphaScale;        // Global opacity multiplier (0.2..1.5)
		float              m_fCycleSec;          // Full tiered <-> concentric planar cycle duration (0 = stay tiered)
		float              m_fPlanarHeight;      // Base height when all rings descend onto the lowest plane
		float              m_fPlanarInnerRadius; // Innermost ring radius (topmost ring) when stacked on plane
		float              m_fPlanarRingGap;     // Radial step outward for each lower ring cradling upper rings
		unsigned           m_uMaxOtherActors;    // Performance cap for nearby players per 16ms frame
		std::vector<SRingSpec> m_RankRings[11];  // Rank 1..10 ring arrays (each up to 9 rings)

		FILETIME           m_ftIniWrite;
		ULONGLONG          m_ullLastIniCheck;
		bool               m_bIniInit;
		ULONGLONG          m_ullFrameBucket;
		unsigned           m_uFrameActors;

		SpiritRingRenderer()
			: m_pLastDevice(NULL)
			, m_pTexStandard(NULL)
			, m_pTexSpiked(NULL)
			, m_pTexGod(NULL)
			, m_pTexDarkCore(NULL)
			, m_bTexAttempted(false)
			, m_ullLastIniCheck(0)
			, m_bIniInit(false)
			, m_ullFrameBucket(0)
			, m_uFrameActors(0)
		{
			m_ftIniWrite.dwLowDateTime = 0;
			m_ftIniWrite.dwHighDateTime = 0;
			SetDefaultConfig();
		}

		~SpiritRingRenderer()
		{
			ReleaseTextures();
		}

		static std::string Trim(const std::string& s)
		{
			size_t a = 0;
			while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
			size_t b = s.size();
			while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
			return s.substr(a, b - a);
		}

		static std::string ToLower(std::string s)
		{
			for (size_t i = 0; i < s.size(); ++i)
				if (s[i] >= 'A' && s[i] <= 'Z') s[i] = static_cast<char>(s[i] - 'A' + 'a');
			return s;
		}

		static SRingSpec MakePreset(const std::string& rawToken)
		{
			const std::string tok = ToLower(Trim(rawToken));
			SRingSpec sp;

			if (tok == "white" || tok == "10")
			{
				sp.dwColor = 0xE6EEF8; sp.byStyle = STYLE_STANDARD;
			}
			else if (tok == "yellow" || tok == "100")
			{
				sp.dwColor = 0xFFE23C; sp.byStyle = STYLE_STANDARD;
			}
			else if (tok == "purple" || tok == "1000")
			{
				sp.dwColor = 0xB854FF; sp.byStyle = STYLE_STANDARD;
			}
			else if (tok == "black" || tok == "10000")
			{
				// 10,000-Yr Black Ring: jet-black alpha core + sinister dark-violet outer rim!
				sp.dwColor = 0x8C5EFF;
				sp.dwSecondaryColor = 0x100A18;
				sp.byStyle = STYLE_STANDARD;
				sp.bDarkCore = true;
			}
			else if (tok == "red" || tok == "100000")
			{
				sp.dwColor = 0xFF2828; sp.byStyle = STYLE_SPIKED;
			}
			else if (tok == "redorange" || tok == "200000")
			{
				sp.dwColor = 0xFF5618; sp.byStyle = STYLE_SPIKED;
			}
			else if (tok == "orangegold" || tok == "700000")
			{
				sp.dwColor = 0xFF9C24; sp.dwSecondaryColor = 0xFFE678;
				sp.byStyle = STYLE_SPIKED; sp.bHasSecondary = true;
			}
			else if (tok == "rosegold")
			{
				sp.dwColor = 0xFF8AA8; sp.dwSecondaryColor = 0xFFD9B0;
				sp.byStyle = STYLE_SPIKED; sp.bHasSecondary = true;
			}
			else if (tok == "milkywhite" || tok == "1000000")
			{
				sp.dwColor = 0xF5F8FF; sp.dwSecondaryColor = 0xBCE8FF;
				sp.byStyle = STYLE_GOD; sp.bHasSecondary = true;
			}
			else if (tok == "greengold")
			{
				sp.dwColor = 0x3EE88A; sp.dwSecondaryColor = 0xFFD858;
				sp.byStyle = STYLE_GOD; sp.bHasSecondary = true;
			}
			else if (tok == "gold" || tok == "god")
			{
				sp.dwColor = 0xFFD23A; sp.dwSecondaryColor = 0xFFF2AE;
				sp.byStyle = STYLE_GOD; sp.bHasSecondary = true;
			}
			else if (tok == "bluegold" || tok == "seagod")
			{
				// Sea God (เทพสมุทร): Vibrant Ocean Cyan-Blue 8-Crystal Ring + Inner Golden Halo
				sp.dwColor = 0x3AD8FF; sp.dwSecondaryColor = 0xFFD452;
				sp.byStyle = STYLE_GOD; sp.bHasSecondary = true;
			}
			else if (tok == "asura" || tok == "darkred")
			{
				// Asura God (อาชูร่า): Deep Crimson 8-Crystal Divine Ring + Dark-Red Core
				sp.dwColor = 0xE61E3C; sp.dwSecondaryColor = 0xFF6B4A;
				sp.byStyle = STYLE_GOD; sp.bHasSecondary = true;
			}
			else if (tok == "darkpurple" || tok == "destruction")
			{
				sp.dwColor = 0x7E2CFF; sp.dwSecondaryColor = 0xD26AFF;
				sp.byStyle = STYLE_GOD; sp.bHasSecondary = true;
			}
			else if (tok == "silver" || tok == "grey" || tok == "gray")
			{
				sp.dwColor = 0xB8C6D8; sp.dwSecondaryColor = 0xE8F0FA;
				sp.byStyle = STYLE_GOD; sp.bHasSecondary = true;
			}
			else if (!tok.empty() && tok[0] == '#')
			{
				// Custom #RRGGBB hex color
				unsigned hexVal = 0;
				if (sscanf_s(tok.c_str() + 1, "%x", &hexVal) == 1)
				{
					sp.dwColor = hexVal & 0xFFFFFFu;
					sp.byStyle = STYLE_SPIKED;
				}
			}
			return sp;
		}

		static std::vector<SRingSpec> ParseRingList(const std::string& csv)
		{
			std::vector<SRingSpec> out;
			size_t start = 0;
			while (start <= csv.size() && out.size() < 9)
			{
				size_t comma = csv.find(',', start);
				std::string tok = (comma == std::string::npos) ? csv.substr(start) : csv.substr(start, comma - start);
				tok = Trim(tok);
				if (!tok.empty())
					out.push_back(MakePreset(tok));
				if (comma == std::string::npos) break;
				start = comma + 1;
			}
			return out;
		}

		void SetDefaultConfig()
		{
			m_bEnabled = true;
			m_uPreviewRankZero = 0;
			m_fBaseRadius = 9.0f;
			m_fRadiusStep = 0.28f;
			m_fMinHeight = 2.4f;
			m_fMaxHeight = 16.8f;
			m_fWaveAmp = 1.65f;
			m_fWaveSpeed = 1.85f;
			m_fRotSpeed = 0.85f;
			m_fTiltDeg = 3.5f;
			m_fAlphaScale = 1.0f;
			m_fCycleSec = 10.5f;
			m_fPlanarHeight = 1.6f;
			m_fPlanarInnerRadius = 7.2f;
			m_fPlanarRingGap = 1.65f;
			m_uMaxOtherActors = 24;

			for (int i = 0; i <= 10; ++i) m_RankRings[i].clear();

			// Canonical Tang San (ถังซาน) 1..9 Spirit Ring Progression tied to Reborn Rank 1..10
			m_RankRings[1]  = ParseRingList("yellow");
			m_RankRings[2]  = ParseRingList("yellow, yellow");
			m_RankRings[3]  = ParseRingList("yellow, yellow, purple");
			m_RankRings[4]  = ParseRingList("yellow, yellow, purple, black");
			m_RankRings[5]  = ParseRingList("yellow, yellow, purple, black, black");
			m_RankRings[6]  = ParseRingList("yellow, yellow, purple, black, black, red");
			m_RankRings[7]  = ParseRingList("yellow, yellow, purple, black, black, red, red");
			m_RankRings[8]  = ParseRingList("yellow, yellow, purple, black, black, red, red, redorange");
			m_RankRings[9]  = ParseRingList("yellow, yellow, purple, black, black, red, red, red, red");
			m_RankRings[10] = ParseRingList("black, black, black, black, red, red, red, asura, bluegold");
		}

		static std::string ResolveDir()
		{
			char szExe[MAX_PATH] = { 0 };
			GetModuleFileNameA(NULL, szExe, MAX_PATH);
			char* pSlash = strrchr(szExe, '\\');
			if (pSlash) *(pSlash + 1) = '\0';
			return std::string(szExe) + "Data\\GUI\\CustomEffects\\SpiritRings\\";
		}

		void ReloadIniIfChanged()
		{
			const ULONGLONG now = GetTickCount64();
			if (m_bIniInit && (now - m_ullLastIniCheck) < 2000ULL)
				return;
			m_ullLastIniCheck = now;

			const std::string iniPath = ResolveDir() + "SpiritRings.ini";
			WIN32_FILE_ATTRIBUTE_DATA fad;
			ZeroMemory(&fad, sizeof(fad));
			if (!GetFileAttributesExA(iniPath.c_str(), GetFileExInfoStandard, &fad))
			{
				m_bIniInit = true;
				return;
			}
			if (m_bIniInit &&
				fad.ftLastWriteTime.dwLowDateTime == m_ftIniWrite.dwLowDateTime &&
				fad.ftLastWriteTime.dwHighDateTime == m_ftIniWrite.dwHighDateTime)
			{
				return;
			}
			m_ftIniWrite = fad.ftLastWriteTime;
			m_bIniInit = true;

			SetDefaultConfig();
			std::ifstream fin(iniPath.c_str());
			if (!fin.is_open()) return;

			std::string section, line;
			while (std::getline(fin, line))
			{
				if (line.size() >= 3 &&
					static_cast<unsigned char>(line[0]) == 0xEF &&
					static_cast<unsigned char>(line[1]) == 0xBB &&
					static_cast<unsigned char>(line[2]) == 0xBF)
					line.erase(0, 3);

				std::string t = Trim(line);
				if (t.empty() || t[0] == ';' || t[0] == '#') continue;
				if (t.front() == '[' && t.back() == ']')
				{
					section = ToLower(Trim(t.substr(1, t.size() - 2)));
					continue;
				}
				size_t eq = t.find('=');
				if (eq == std::string::npos) continue;
				std::string key = ToLower(Trim(t.substr(0, eq)));
				std::string val = Trim(t.substr(eq + 1));
				size_t semi = val.find(';');
				if (semi != std::string::npos) val = Trim(val.substr(0, semi));

				if (section == "general")
				{
					if (key == "enabled") m_bEnabled = (atoi(val.c_str()) != 0);
					else if (key == "previewrankforzeroreborn") m_uPreviewRankZero = static_cast<unsigned>((std::max)(0, (std::min)(10, atoi(val.c_str()))));
					else if (key == "baseradius") m_fBaseRadius = (std::max)(4.5f, (std::min)(18.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "radiusstep") m_fRadiusStep = (std::max)(0.0f, (std::min)(2.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "minheight") m_fMinHeight = (std::max)(0.5f, (std::min)(12.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "maxheight") m_fMaxHeight = (std::max)(6.0f, (std::min)(26.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "waveamp") m_fWaveAmp = (std::max)(0.0f, (std::min)(5.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "wavespeed") m_fWaveSpeed = (std::max)(0.0f, (std::min)(8.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "rotspeed") m_fRotSpeed = (std::max)(0.0f, (std::min)(6.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "tiltdeg") m_fTiltDeg = (std::max)(0.0f, (std::min)(18.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "alphascale") m_fAlphaScale = (std::max)(0.2f, (std::min)(1.5f, static_cast<float>(atof(val.c_str()))));
					else if (key == "cyclesec") m_fCycleSec = (std::max)(0.0f, (std::min)(60.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "planarheight") m_fPlanarHeight = (std::max)(0.3f, (std::min)(10.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "planarinnerradius") m_fPlanarInnerRadius = (std::max)(4.0f, (std::min)(16.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "planarringgap") m_fPlanarRingGap = (std::max)(0.5f, (std::min)(4.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "maxotheractors") m_uMaxOtherActors = static_cast<unsigned>((std::max)(0, (std::min)(64, atoi(val.c_str()))));
				}
				else if (section == "ranks" && key.compare(0, 4, "rank") == 0)
				{
					int r = atoi(key.c_str() + 4);
					if (r >= 1 && r <= 10)
					{
						std::vector<SRingSpec> parsed = ParseRingList(val);
						if (!parsed.empty())
							m_RankRings[r] = parsed;
					}
				}
			}
			if (m_fMaxHeight < m_fMinHeight + 2.0f)
				m_fMaxHeight = m_fMinHeight + 2.0f;
		}

		LPDIRECT3DTEXTUREQ LoadTex(LPDIRECT3DDEVICEQ dev, const char* fileName)
		{
			LPDIRECT3DTEXTUREQ tex = NULL;
			std::string full = ResolveDir() + fileName;
			if (SUCCEEDED(D3DXCreateTextureFromFileExA(
				dev, full.c_str(), D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
				D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DX_FILTER_LINEAR, D3DX_FILTER_LINEAR,
				0, NULL, NULL, &tex)))
				return tex;
			std::string rel = std::string("Data\\GUI\\CustomEffects\\SpiritRings\\") + fileName;
			if (SUCCEEDED(D3DXCreateTextureFromFileExA(
				dev, rel.c_str(), D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
				D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DX_FILTER_LINEAR, D3DX_FILTER_LINEAR,
				0, NULL, NULL, &tex)))
				return tex;
			return NULL;
		}

		void EnsureTextures(LPDIRECT3DDEVICEQ dev)
		{
			if (!dev) return;
			if (m_pLastDevice != dev)
			{
				ReleaseTextures();
				m_pLastDevice = dev;
			}
			if (!m_bTexAttempted)
			{
				m_bTexAttempted = true;
				m_pTexStandard = LoadTex(dev, "spirit_ring_standard.png");
				m_pTexSpiked   = LoadTex(dev, "spirit_ring_spiked.png");
				m_pTexGod      = LoadTex(dev, "spirit_ring_god.png");
				m_pTexDarkCore = LoadTex(dev, "spirit_ring_core_dark.png");
			}
		}

		void ReleaseTextures()
		{
			if (m_pTexStandard) { m_pTexStandard->Release(); m_pTexStandard = NULL; }
			if (m_pTexSpiked)   { m_pTexSpiked->Release();   m_pTexSpiked = NULL; }
			if (m_pTexGod)      { m_pTexGod->Release();      m_pTexGod = NULL; }
			if (m_pTexDarkCore) { m_pTexDarkCore->Release(); m_pTexDarkCore = NULL; }
			m_bTexAttempted = false;
		}

		LPDIRECT3DTEXTUREQ PickTexture(BYTE style) const
		{
			if (style == STYLE_GOD && m_pTexGod) return m_pTexGod;
			if (style == STYLE_SPIKED && m_pTexSpiked) return m_pTexSpiked;
			return m_pTexStandard ? m_pTexStandard : (m_pTexSpiked ? m_pTexSpiked : m_pTexGod);
		}

		static float SmoothStep01(float x)
		{
			if (x <= 0.0f) return 0.0f;
			if (x >= 1.0f) return 1.0f;
			return x * x * (3.0f - 2.0f * x);
		}

		static void DrawRingQuad(
			LPDIRECT3DDEVICEQ dev,
			LPDIRECT3DTEXTUREQ tex,
			const D3DXVECTOR3& center,
			float radius,
			float yawRad,
			float tiltXRad,
			float tiltZRad,
			DWORD argb,
			bool bAdditive)
		{
			if (!tex || radius <= 0.1f) return;

			D3DXMATRIX mRotY, mRotX, mRotZ, mTrans, mWorld;
			D3DXMatrixRotationY(&mRotY, yawRad);
			D3DXMatrixRotationX(&mRotX, tiltXRad);
			D3DXMatrixRotationZ(&mRotZ, tiltZRad);
			D3DXMatrixTranslation(&mTrans, center.x, center.y, center.z);
			mWorld = mRotY * mRotX * mRotZ * mTrans;
			dev->SetTransform(D3DTS_WORLD, &mWorld);

			dev->SetRenderState(D3DRS_DESTBLEND, bAdditive ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
			dev->SetTexture(0, tex);

			const RingVert q[4] = {
				{ -radius, 0.0f,  radius, argb, 0.0f, 0.0f },
				{  radius, 0.0f,  radius, argb, 1.0f, 0.0f },
				{ -radius, 0.0f, -radius, argb, 0.0f, 1.0f },
				{  radius, 0.0f, -radius, argb, 1.0f, 1.0f },
			};
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(RingVert));
		}

	public:
		static SpiritRingRenderer& Instance()
		{
			static SpiritRingRenderer s_inst;
			return s_inst;
		}

		void Render(
			LPDIRECT3DDEVICEQ pd3dDevice,
			const D3DXVECTOR3& vFeetPos,
			unsigned uRebornRound,
			bool bIsLocalPlayer,
			bool bIsInvisibleOrDead)
		{
			if (!pd3dDevice || bIsInvisibleOrDead) return;
			ReloadIniIfChanged();
			if (!m_bEnabled) return;

			// Respect existing Aura toggle ("ออร่า: ทั้งหมด / เฉพาะตัวเอง / ปิด")
			if (!RebirthEffectsVisible(bIsLocalPlayer)) return;

			unsigned rank = RebirthRank(uRebornRound);
			if (rank == 0 && bIsLocalPlayer && m_uPreviewRankZero >= 1 && m_uPreviewRankZero <= 10)
				rank = m_uPreviewRankZero;
			if (rank < 1 || rank > 10) return;

			const std::vector<SRingSpec>& rings = m_RankRings[rank];
			if (rings.empty()) return;

			// Performance guard for dense cities / wars (local player always renders)
			const ULONGLONG nowMs = GetTickCount64();
			const ULONGLONG bucket = nowMs / 16ULL;
			if (bucket != m_ullFrameBucket)
			{
				m_ullFrameBucket = bucket;
				m_uFrameActors = 0;
			}
			if (!bIsLocalPlayer && m_uFrameActors++ >= m_uMaxOtherActors)
				return;

			EnsureTextures(pd3dDevice);
			if (!m_pTexStandard && !m_pTexSpiked && !m_pTexGod) return;

			const float t = static_cast<float>(nowMs % 600000ULL) * 0.001f;
			const size_t count = rings.size();

			// Rebirth completion 3-second awakening burst!
			float burstLift = 0.0f;
			float burstScale = 1.0f;
			if (RebirthCelebrating(bIsLocalPlayer, nowMs))
			{
				const float prog = 1.0f - static_cast<float>(RebirthCelebrationUntil() - nowMs) / 3000.0f;
				const float bell = sinf((std::max)(0.0f, (std::min)(1.0f, prog)) * 3.14159265f);
				burstLift = bell * 4.2f;
				burstScale = 1.0f + bell * 0.28f;
			}

			SavedD3DState saved;
			saved.Capture(pd3dDevice);

			pd3dDevice->SetVertexShader(NULL);
			pd3dDevice->SetPixelShader(NULL);
			pd3dDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
			pd3dDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
			pd3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
			pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
			pd3dDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
			pd3dDevice->SetFVF(RING_FVF);

			pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
			pd3dDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

			const float tiltMaxRad = m_fTiltDeg * (3.14159265f / 180.0f);
			const float heightSpan = (count > 1) ? (m_fMaxHeight - m_fMinHeight) : 0.0f;

			// Normalized cycle phase [0..1]:
			//  0.00..0.30 : Hold vertical tiered stack around character
			//  0.30..0.52 : Smoothly descend onto lowest plane while lower rings expand outward to cradle upper rings
			//  0.52..0.78 : Hold concentric planar stack on lowest plane
			//  0.78..1.00 : Smoothly ascend & contract back into vertical tiered stack
			const float cycleNorm = (m_fCycleSec > 0.5f) ? fmodf(t / m_fCycleSec, 1.0f) : 0.0f;

			for (size_t i = 0; i < count; ++i)
			{
				const SRingSpec& sp = rings[i];
				const float frac = (count > 1) ? (static_cast<float>(i) / static_cast<float>(count - 1)) : 0.35f;

				// Per-ring staggered collapse factor [0 = tiered vertical, 1 = nested concentric plane]
				// Lower rings expand slightly earlier on descent to cradle upper rings dropping inside!
				float ringCollapse = 0.0f;
				if (m_fCycleSec > 0.5f)
				{
					const float lag = frac * 0.24f;
					if (cycleNorm < 0.30f)
					{
						ringCollapse = 0.0f;
					}
					else if (cycleNorm < 0.52f)
					{
						const float u = (cycleNorm - 0.30f) / 0.22f;
						ringCollapse = SmoothStep01((u - lag) / (1.0f - 0.24f));
					}
					else if (cycleNorm < 0.78f)
					{
						ringCollapse = 1.0f;
					}
					else
					{
						const float u = (cycleNorm - 0.78f) / 0.22f;
						const float riseLag = (1.0f - frac) * 0.24f; // Top rings lift first, lower rings contract smoothly after
						ringCollapse = 1.0f - SmoothStep01((u - riseLag) / (1.0f - 0.24f));
					}
				}

				// 1) Height: smoothly interpolate from tiered vertical column -> unified lowest plane
				const float phase = t * m_fWaveSpeed - static_cast<float>(i) * 0.62f;
				const float waveY = sinf(phase) * m_fWaveAmp * (1.0f - ringCollapse * 0.85f);
				const float tieredY = m_fMinHeight + heightSpan * frac + waveY;
				// Micro 0.14-unit step prevents Z-fighting while looking razor-flat on one horizontal plane
				const float planarY = m_fPlanarHeight + static_cast<float>(i) * 0.14f;
				const float yOffset = (std::max)(0.6f, tieredY + (planarY - tieredY) * ringCollapse + burstLift * (0.4f + 0.6f * frac));

				// 2) Radius: lower rings EXPAND outward to cradle upper rings nested inside concentrically!
				//    i = 0 (bottom ring) -> widest outer ring; i = count-1 (top ring) -> innermost ring around character
				const float tieredR = m_fBaseRadius + m_fRadiusStep * static_cast<float>(i);
				const size_t rankFromTop = (count > 0) ? ((count - 1) - i) : 0;
				const float planarR = m_fPlanarInnerRadius + static_cast<float>(rankFromTop) * m_fPlanarRingGap;
				const float breathe = 1.0f + 0.028f * sinf(phase * 1.15f + 0.7f);
				const float radius = (tieredR + (planarR - tieredR) * ringCollapse) * breathe * burstScale;

				// 3) Rotation: alternating clockwise / counter-clockwise
				const float dir = (i % 2 == 0) ? 1.0f : -1.0f;
				const float speedFactor = 0.80f + 0.10f * static_cast<float>(i % 4);
				const float yaw = t * m_fRotSpeed * speedFactor * dir + static_cast<float>(i) * 0.85f;

				// 4) Tilt: organic 3D wobble while tiered, flattens cleanly to 0 deg when nested on plane!
				const float tiltScale = 1.0f - ringCollapse;
				const float tiltX = sinf(t * 0.95f + static_cast<float>(i) * 1.1f) * tiltMaxRad * tiltScale;
				const float tiltZ = cosf(t * 0.82f + static_cast<float>(i) * 1.4f) * tiltMaxRad * tiltScale;

				const float pulseA = 0.84f + 0.16f * (0.5f + 0.5f * sinf(phase * 1.5f));
				const D3DXVECTOR3 ringCenter(vFeetPos.x, vFeetPos.y + yOffset, vFeetPos.z);

				if (sp.bDarkCore && m_pTexDarkCore)
				{
					// 10,000-Yr Obsidian Black Ring (Dual-Pass):
					// Pass 1: Subtle eerie dark-violet additive energy rim slightly wider
					const BYTE rimA = static_cast<BYTE>((std::min)(255.0f, 155.0f * pulseA * m_fAlphaScale));
					DrawRingQuad(pd3dDevice, PickTexture(sp.byStyle), ringCenter, radius * 1.045f,
						yaw, tiltX, tiltZ, (static_cast<DWORD>(rimA) << 24) | (sp.dwColor & 0xFFFFFFu), true);

					// Pass 2: Crisp pitch-black alpha-occluding obsidian core right over the center!
					const BYTE darkA = static_cast<BYTE>((std::min)(255.0f, 232.0f * m_fAlphaScale));
					DrawRingQuad(pd3dDevice, m_pTexDarkCore, ringCenter, radius,
						yaw, tiltX, tiltZ, (static_cast<DWORD>(darkA) << 24) | 0x0A0610u, false);
				}
				else
				{
					LPDIRECT3DTEXTUREQ tex = PickTexture(sp.byStyle);
					const BYTE mainA = static_cast<BYTE>((std::min)(255.0f, 222.0f * pulseA * m_fAlphaScale));
					DrawRingQuad(pd3dDevice, tex, ringCenter, radius,
						yaw, tiltX, tiltZ, (static_cast<DWORD>(mainA) << 24) | (sp.dwColor & 0xFFFFFFu), true);

					// Optional secondary inner divine glow (e.g. Golden Halo inside Sea-God Blue-Gold!)
					if (sp.bHasSecondary && m_pTexStandard)
					{
						const BYTE secA = static_cast<BYTE>((std::min)(255.0f, 148.0f * pulseA * m_fAlphaScale));
						DrawRingQuad(pd3dDevice, m_pTexStandard, ringCenter, radius * 0.87f,
							-yaw * 1.25f, tiltX, tiltZ, (static_cast<DWORD>(secA) << 24) | (sp.dwSecondaryColor & 0xFFFFFFu), true);
					}
				}
			}

			saved.Restore(pd3dDevice);
		}
	};
}
