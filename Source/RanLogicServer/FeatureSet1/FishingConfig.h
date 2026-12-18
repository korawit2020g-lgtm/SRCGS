#pragma once

#include "../../RanLogic/FeatureSet1/FishingProtocol.h"
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "../../SigmaCore/String/StringFormat.h"
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace gsfeature
{
	struct FishingServerOps;

	struct SFishingDropEntry
	{
		SNATIVEID   sItemID;
		WORD        wMinCount;
		WORD        wMaxCount;
		DWORD       dwWeight;
		bool        bRareAnnounce;
		DWORD       dwBonusGold;
		std::string strDisplayName;

		SFishingDropEntry()
			: sItemID(0, 0)
			, wMinCount(1)
			, wMaxCount(1)
			, dwWeight(100)
			, bRareAnnounce(false)
			, dwBonusGold(0)
		{}
	};

	struct SFishingRodDef
	{
		std::string strName;
		BYTE        byTier;
		float       fSpeedMult;
		int         nRareBonusPct;
		std::string strDropTable;
		bool        bConsumeRod;

		SFishingRodDef()
			: byTier(FISHING_TIER_WOOD)
			, fSpeedMult(1.0f)
			, nRareBonusPct(0)
			, strDropTable("Drop_Wood")
			, bConsumeRod(false)
		{}
	};

	struct SFishingBaitDef
	{
		int nRareBonusPct;
		int nSpeedBonusPct;

		SFishingBaitDef()
			: nRareBonusPct(15)
			, nSpeedBonusPct(0)
		{}
	};

	struct SFishingGloveDef
	{
		std::string strName;
		BYTE        byTier;             // 1 = 1-Day, 2 = 7-Day, 3 = 30-Day
		float       fDelaySec;          // Auto-reel reaction delay after bite starts
		bool        bGrantActiveBonus;  // Grants ActiveReelBonusPct as if player pressed SPACE
		int         nExtraRareBonusPct; // Additional rare weight bonus from the glove
		int         nSpeedBonusPct;     // Additional cast-wait speed bonus from the glove
		bool        bRequireEquip;      // true = must be equipped in SLOT_HAND; false = inventory also allowed

		SFishingGloveDef()
			: byTier(1)
			, fDelaySec(0.65f)
			, bGrantActiveBonus(true)
			, nExtraRareBonusPct(5)
			, nSpeedBonusPct(0)
			, bRequireEquip(true)
		{}
	};

	struct SFishingZoneDef
	{
		bool  bEnabled;
		float fMinX;
		float fMaxX;
		float fMinZ;
		float fMaxZ;

		SFishingZoneDef()
			: bEnabled(false)
			, fMinX(-99999.0f)
			, fMaxX(99999.0f)
			, fMinZ(-99999.0f)
			, fMaxZ(99999.0f)
		{}
	};

	// Per-character server state stored inside GLChar (value type, zero heap overhead).
	struct SFishingServerState
	{
		bool        bActive;
		BYTE        byPhase;
		BYTE        byRodTier;
		BYTE        byMode;
		WORD        wRodPosX;
		WORD        wRodPosY;
		SNATIVEID   sRodID;
		SNATIVEID   sMapID;
		float       fPhaseElapsed;
		float       fPhaseDuration;
		float       fSyncTimer;
		float       fDirX;
		float       fDirZ;
		D3DXVECTOR3 vStartPos;
		D3DXVECTOR3 vBobberPos;
		DWORD       dwSessionCatches;
		bool        bBaitUsedThisCast;
		int         nBaitRareBonusPct;
		int         nBaitSpeedBonusPct;

		SFishingServerState() { Reset(); }

		void Reset()
		{
			bActive = false;
			byPhase = FISHING_PHASE_NONE;
			byRodTier = FISHING_TIER_WOOD;
			byMode = FISHING_MODE_HYBRID;
			wRodPosX = 0;
			wRodPosY = 0;
			sRodID = NATIVEID_NULL();
			sMapID = NATIVEID_NULL();
			fPhaseElapsed = 0.0f;
			fPhaseDuration = 0.0f;
			fSyncTimer = 0.0f;
			fDirX = 0.0f;
			fDirZ = 1.0f;
			vStartPos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
			vBobberPos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
			dwSessionCatches = 0;
			bBaitUsedThisCast = false;
			nBaitRareBonusPct = 0;
			nBaitSpeedBonusPct = 0;
		}
	};

	class FishingConfig
	{
	public:
		bool  bEnabled;
		BYTE  byMode;
		bool  bAllowAllMaps;
		bool  bSuppressMonsters;
		bool  bRequireBait;
		int   nDefaultBaitRareBonusPct;
		int   nActiveReelBonusPct;
		float fMinWaitSec;
		float fMaxWaitSec;
		float fCastDurationSec;
		float fBiteWindowSec;
		float fAfkBiteHoldSec;
		float fReelDurationSec;
		bool  bAutoRecast;
		float fCastDistance;
		bool  bAnnounceRare;
		int   nMaxAccountsPerIP;

		std::set<DWORD>                              setAllowedMaps;
		std::map<DWORD, SFishingZoneDef>             mapZones;
		std::map<DWORD, SFishingRodDef>              mapRods;
		std::map<DWORD, SFishingBaitDef>             mapBaits;
		std::map<DWORD, SFishingGloveDef>            mapGloves;
		std::map<std::string, std::vector<SFishingDropEntry>> mapDropTables;
		SFishingRodDef                               sDefaultRod;

	private:
		FILETIME    m_ftLastWrite;
		ULONGLONG   m_ullLastCheckTick;
		std::string m_strLoadedPath;
		bool        m_bInitialized;

		FishingConfig()
			: m_ullLastCheckTick(0)
			, m_bInitialized(false)
			, m_bParsedWoodDrop(false)
		{
			m_ftLastWrite.dwLowDateTime = 0;
			m_ftLastWrite.dwHighDateTime = 0;
			SetDefaults();
		}

		static std::string ToGameAnsi(const std::string& s)
		{
			bool hasHigh = false;
			for (size_t i = 0; i < s.size(); ++i)
			{
				if (static_cast<unsigned char>(s[i]) >= 0x80) { hasHigh = true; break; }
			}
			if (!hasHigh) return s;
			int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.c_str(), static_cast<int>(s.size()), NULL, 0);
			if (wlen <= 0) return s; // Already CP874 / local ANSI
			std::wstring ws(wlen, L'\0');
			MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.c_str(), static_cast<int>(s.size()), &ws[0], wlen);
			int alen = WideCharToMultiByte(874, 0, ws.c_str(), wlen, NULL, 0, NULL, NULL);
			if (alen <= 0) return s;
			std::string out(alen, '\0');
			WideCharToMultiByte(874, 0, ws.c_str(), wlen, &out[0], alen, NULL, NULL);
			return out;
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
			{
				if (s[i] >= 'A' && s[i] <= 'Z') s[i] = static_cast<char>(s[i] - 'A' + 'a');
			}
			return s;
		}

		static bool ParseBool(const std::string& val)
		{
			std::string v = ToLower(Trim(val));
			return (v == "1" || v == "true" || v == "yes" || v == "on");
		}

		static DWORD MakeKey(WORD mid, WORD sid)
		{
			return SNATIVEID(mid, sid).dwID;
		}

		void SetDefaults()
		{
			bEnabled = true;
			byMode = FISHING_MODE_HYBRID;
			bAllowAllMaps = false;
			bSuppressMonsters = true;
			bRequireBait = false;
			nDefaultBaitRareBonusPct = 15;
			nActiveReelBonusPct = 25;
			fMinWaitSec = 6.0f;
			fMaxWaitSec = 12.0f;
			fCastDurationSec = 0.55f;
			fBiteWindowSec = 4.0f;
			fAfkBiteHoldSec = 1.45f;
			fReelDurationSec = 0.70f;
			bAutoRecast = true;
			fCastDistance = 26.0f;
			bAnnounceRare = true;
			nMaxAccountsPerIP = 0;

			setAllowedMaps.clear();
			setAllowedMaps.insert(MakeKey(312, 0)); // Summer_event_2016.wld
			setAllowedMaps.insert(MakeKey(333, 0)); // summer_event_re_1.6.5.wld

			mapZones.clear();
			mapRods.clear();
			mapBaits.clear();
			mapGloves.clear();
			mapDropTables.clear();

			// Built-in default Auto-Reel Gloves (SLOT_HAND)
			{
				SFishingGloveDef g1;
				g1.strName = Thai(L"\u0e16\u0e38\u0e07\u0e21\u0e37\u0e2d\u0e15\u0e01\u0e1b\u0e25\u0e32\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34 (1 \u0e27\u0e31\u0e19)");
				g1.byTier = 1; g1.fDelaySec = 0.70f; g1.bGrantActiveBonus = true; g1.nExtraRareBonusPct = 5; g1.nSpeedBonusPct = 5; g1.bRequireEquip = true;
				mapGloves[MakeKey(130, 124)] = g1;

				SFishingGloveDef g2;
				g2.strName = Thai(L"\u0e16\u0e38\u0e07\u0e21\u0e37\u0e2d\u0e15\u0e01\u0e1b\u0e25\u0e32\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34 (7 \u0e27\u0e31\u0e19)");
				g2.byTier = 2; g2.fDelaySec = 0.60f; g2.bGrantActiveBonus = true; g2.nExtraRareBonusPct = 10; g2.nSpeedBonusPct = 10; g2.bRequireEquip = true;
				mapGloves[MakeKey(130, 125)] = g2;

				SFishingGloveDef g3;
				g3.strName = Thai(L"\u0e16\u0e38\u0e07\u0e21\u0e37\u0e2d\u0e15\u0e01\u0e1b\u0e25\u0e32\u0e2d\u0e31\u0e15\u0e42\u0e19\u0e21\u0e31\u0e15\u0e34 (30 \u0e27\u0e31\u0e19)");
				g3.byTier = 3; g3.fDelaySec = 0.50f; g3.bGrantActiveBonus = true; g3.nExtraRareBonusPct = 15; g3.nSpeedBonusPct = 15; g3.bRequireEquip = true;
				mapGloves[MakeKey(130, 126)] = g3;
			}

			sDefaultRod = SFishingRodDef();
			sDefaultRod.strName = Thai(L"\u0e04\u0e31\u0e19\u0e40\u0e1a\u0e47\u0e14\u0e15\u0e01\u0e1b\u0e25\u0e32");
			sDefaultRod.byTier = FISHING_TIER_WOOD;
			sDefaultRod.fSpeedMult = 1.0f;
			sDefaultRod.nRareBonusPct = 0;
			sDefaultRod.strDropTable = "drop_wood";
			sDefaultRod.bConsumeRod = false;

			// Built-in safe fallback drop table (pure Gold bags) if Fishing.ini has no drops configured.
			std::vector<SFishingDropEntry> fallback;
			SFishingDropEntry e1;
			e1.sItemID = SNATIVEID(0, 0);
			e1.wMinCount = 1;
			e1.wMaxCount = 1;
			e1.dwWeight = 700;
			e1.bRareAnnounce = false;
			e1.dwBonusGold = 50000;
			e1.strDisplayName = Thai(L"\u0e1b\u0e25\u0e32\u0e17\u0e30\u0e40\u0e25\u0e17\u0e31\u0e48\u0e27\u0e44\u0e1b");
			fallback.push_back(e1);

			SFishingDropEntry e2;
			e2.sItemID = SNATIVEID(0, 0);
			e2.wMinCount = 1;
			e2.wMaxCount = 1;
			e2.dwWeight = 250;
			e2.bRareAnnounce = false;
			e2.dwBonusGold = 250000;
			e2.strDisplayName = Thai(L"\u0e1b\u0e25\u0e32\u0e2b\u0e32\u0e22\u0e32\u0e01");
			fallback.push_back(e2);

			SFishingDropEntry e3;
			e3.sItemID = SNATIVEID(0, 0);
			e3.wMinCount = 1;
			e3.wMaxCount = 1;
			e3.dwWeight = 50;
			e3.bRareAnnounce = true;
			e3.dwBonusGold = 1000000;
			e3.strDisplayName = Thai(L"\u0e23\u0e32\u0e0a\u0e32\u0e1b\u0e25\u0e32\u0e17\u0e2d\u0e07\u0e04\u0e33");
			fallback.push_back(e3);

			mapDropTables["drop_wood"] = fallback;
		}

		void ParseFile(const std::string& path)
		{
			SetDefaults();

			std::ifstream fin(path.c_str());
			if (!fin.is_open())
				return;

			bool bClearedDefaultMaps = false;
			std::string curSection;
			std::string line;

			while (std::getline(fin, line))
			{
				// Strip UTF-8 BOM on first line if present
				if (line.size() >= 3 &&
					static_cast<unsigned char>(line[0]) == 0xEF &&
					static_cast<unsigned char>(line[1]) == 0xBB &&
					static_cast<unsigned char>(line[2]) == 0xBF)
				{
					line.erase(0, 3);
				}

				std::string trimmed = Trim(line);
				if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#')
					continue;

				if (trimmed.front() == '[' && trimmed.back() == ']')
				{
					curSection = ToLower(Trim(trimmed.substr(1, trimmed.size() - 2)));
					continue;
				}

				size_t eq = trimmed.find('=');
				if (eq == std::string::npos)
					continue;

				std::string key = ToLower(Trim(trimmed.substr(0, eq)));
				std::string val = Trim(trimmed.substr(eq + 1));

				// Strip inline ; comment unless inside drop display name
				if (curSection.compare(0, 5, "drop_") != 0 && key != "name")
				{
					size_t semi = val.find(';');
					if (semi != std::string::npos)
						val = Trim(val.substr(0, semi));
				}

				if (curSection == "general")
				{
					if (key == "enabled") bEnabled = ParseBool(val);
					else if (key == "mode")
					{
						int m = atoi(val.c_str());
						byMode = (m <= 0) ? FISHING_MODE_AFK : (m == 1 ? FISHING_MODE_MINIGAME : FISHING_MODE_HYBRID);
					}
					else if (key == "allowedmaps")
					{
						if (!bClearedDefaultMaps)
						{
							setAllowedMaps.clear();
							bAllowAllMaps = false;
							bClearedDefaultMaps = true;
						}
						if (val == "*")
						{
							bAllowAllMaps = true;
						}
						else
						{
							const char* p = val.c_str();
							while (*p)
							{
								while (*p == ' ' || *p == '\t' || *p == ',') ++p;
								if (!*p) break;
								unsigned mid = 0, sid = 0;
								int nRead = 0;
								if (sscanf_s(p, "%u/%u%n", &mid, &sid, &nRead) >= 2 && nRead > 0)
								{
									setAllowedMaps.insert(MakeKey(static_cast<WORD>(mid), static_cast<WORD>(sid)));
									p += nRead;
								}
								else
								{
									while (*p && *p != ',') ++p;
								}
							}
						}
					}
					else if (key == "suppressmonsters") bSuppressMonsters = ParseBool(val);
					else if (key == "requirebait") bRequireBait = ParseBool(val);
					else if (key == "baitbonusrarepct") nDefaultBaitRareBonusPct = (std::max)(0, (std::min)(500, atoi(val.c_str())));
					else if (key == "activereelbonusrarepct" || key == "activereelbonuspct") nActiveReelBonusPct = (std::max)(0, (std::min)(500, atoi(val.c_str())));
					else if (key == "minwaitsec") fMinWaitSec = (std::max)(1.5f, (std::min)(120.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "maxwaitsec") fMaxWaitSec = (std::max)(2.0f, (std::min)(180.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "castdurationsec") fCastDurationSec = (std::max)(0.2f, (std::min)(3.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "bitewindowsec") fBiteWindowSec = (std::max)(1.5f, (std::min)(15.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "afkbiteholdsec") fAfkBiteHoldSec = (std::max)(0.5f, (std::min)(6.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "reeldurationsec") fReelDurationSec = (std::max)(0.3f, (std::min)(3.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "autorecast") bAutoRecast = ParseBool(val);
					else if (key == "castdistance") fCastDistance = (std::max)(8.0f, (std::min)(60.0f, static_cast<float>(atof(val.c_str()))));
					else if (key == "announcerare") bAnnounceRare = ParseBool(val);
					else if (key == "maxaccountsperip") nMaxAccountsPerIP = (std::max)(0, (std::min)(100, atoi(val.c_str())));
				}
				else if (curSection.compare(0, 5, "zone_") == 0)
				{
					unsigned mid = 0, sid = 0;
					if (sscanf_s(curSection.c_str() + 5, "%u_%u", &mid, &sid) >= 2)
					{
						SFishingZoneDef& z = mapZones[MakeKey(static_cast<WORD>(mid), static_cast<WORD>(sid))];
						if (key == "enabled") z.bEnabled = ParseBool(val);
						else if (key == "minx") z.fMinX = static_cast<float>(atof(val.c_str()));
						else if (key == "maxx") z.fMaxX = static_cast<float>(atof(val.c_str()));
						else if (key == "minz") z.fMinZ = static_cast<float>(atof(val.c_str()));
						else if (key == "maxz") z.fMaxZ = static_cast<float>(atof(val.c_str()));
					}
				}
				else if (curSection == "rod_default")
				{
					ApplyRodKey(sDefaultRod, key, val);
				}
				else if (curSection.compare(0, 4, "rod_") == 0)
				{
					unsigned mid = 0, sid = 0;
					if (sscanf_s(curSection.c_str() + 4, "%u_%u", &mid, &sid) >= 2)
					{
						SFishingRodDef& r = mapRods[MakeKey(static_cast<WORD>(mid), static_cast<WORD>(sid))];
						ApplyRodKey(r, key, val);
					}
				}
				else if (curSection.compare(0, 5, "bait_") == 0)
				{
					unsigned mid = 0, sid = 0;
					if (sscanf_s(curSection.c_str() + 5, "%u_%u", &mid, &sid) >= 2)
					{
						SFishingBaitDef& b = mapBaits[MakeKey(static_cast<WORD>(mid), static_cast<WORD>(sid))];
						if (key == "rarebonuspct") b.nRareBonusPct = (std::max)(0, (std::min)(500, atoi(val.c_str())));
						else if (key == "speedbonuspct") b.nSpeedBonusPct = (std::max)(0, (std::min)(100, atoi(val.c_str())));
					}
				}
				else if (curSection.compare(0, 9, "autoreel_") == 0)
				{
					unsigned mid = 0, sid = 0;
					if (sscanf_s(curSection.c_str() + 9, "%u_%u", &mid, &sid) >= 2)
					{
						SFishingGloveDef& g = mapGloves[MakeKey(static_cast<WORD>(mid), static_cast<WORD>(sid))];
						if (key == "name") g.strName = ToGameAnsi(val);
						else if (key == "tier") g.byTier = static_cast<BYTE>((std::max)(1, (std::min)(3, atoi(val.c_str()))));
						else if (key == "delaysec") g.fDelaySec = (std::max)(0.20f, (std::min)(3.50f, static_cast<float>(atof(val.c_str()))));
						else if (key == "grantactivebonus") g.bGrantActiveBonus = ParseBool(val);
						else if (key == "extrararebonuspct" || key == "rarebonuspct") g.nExtraRareBonusPct = (std::max)(0, (std::min)(500, atoi(val.c_str())));
						else if (key == "speedbonuspct") g.nSpeedBonusPct = (std::max)(0, (std::min)(100, atoi(val.c_str())));
						else if (key == "requireequip") g.bRequireEquip = ParseBool(val);
					}
				}
				else if (curSection.compare(0, 5, "drop_") == 0 && key == "drop")
				{
					// Format: ItemMID/ItemSID, MinCount, MaxCount, Weight, RareAnnounce(0|1), BonusGold, DisplayName
					std::vector<std::string> parts;
					size_t start = 0;
					while (start <= val.size())
					{
						size_t comma = val.find(',', start);
						if (comma == std::string::npos)
						{
							parts.push_back(Trim(val.substr(start)));
							break;
						}
						parts.push_back(Trim(val.substr(start, comma - start)));
						start = comma + 1;
					}
					if (parts.size() >= 4)
					{
						unsigned mid = 0, sid = 0;
						if (sscanf_s(parts[0].c_str(), "%u/%u", &mid, &sid) >= 2)
						{
							SFishingDropEntry entry;
							entry.sItemID = SNATIVEID(static_cast<WORD>(mid), static_cast<WORD>(sid));
							entry.wMinCount = static_cast<WORD>((std::max)(1, atoi(parts[1].c_str())));
							entry.wMaxCount = static_cast<WORD>((std::max)(static_cast<int>(entry.wMinCount), atoi(parts[2].c_str())));
							entry.dwWeight = static_cast<DWORD>((std::max)(1, atoi(parts[3].c_str())));
							if (parts.size() >= 5) entry.bRareAnnounce = ParseBool(parts[4]);
							if (parts.size() >= 6) entry.dwBonusGold = static_cast<DWORD>((std::max)(0, atoi(parts[5].c_str())));
							if (parts.size() >= 7) entry.strDisplayName = ToGameAnsi(parts[6]);

							// First explicit drop in a table replaces any built-in fallback
							if (curSection == "drop_wood" && !m_bParsedWoodDrop)
							{
								mapDropTables["drop_wood"].clear();
								m_bParsedWoodDrop = true;
							}
							mapDropTables[curSection].push_back(entry);
						}
					}
				}
			}

			if (fMaxWaitSec < fMinWaitSec)
				fMaxWaitSec = fMinWaitSec + 1.0f;

			sc::writeLogInfo(sc::string::format(
				"[GS_FISHING] Loaded %1% (enabled=%2% mode=%3% maps=%4% rods=%5% tables=%6% suppressMobs=%7% maxPerIP=%8%)",
				path, bEnabled ? 1 : 0, static_cast<int>(byMode),
				bAllowAllMaps ? -1 : static_cast<int>(setAllowedMaps.size()),
				static_cast<int>(mapRods.size()),
				static_cast<int>(mapDropTables.size()),
				bSuppressMonsters ? 1 : 0,
				nMaxAccountsPerIP));
		}

		bool m_bParsedWoodDrop;

		static void ApplyRodKey(SFishingRodDef& r, const std::string& key, const std::string& val)
		{
			if (key == "name") r.strName = ToGameAnsi(val);
			else if (key == "tier") r.byTier = static_cast<BYTE>((std::max)(0, (std::min)(3, atoi(val.c_str()))));
			else if (key == "speedmultiplier") r.fSpeedMult = (std::max)(0.25f, (std::min)(5.0f, static_cast<float>(atof(val.c_str()))));
			else if (key == "rarebonuspct") r.nRareBonusPct = (std::max)(0, (std::min)(500, atoi(val.c_str())));
			else if (key == "droptable") r.strDropTable = ToLower(val);
			else if (key == "consumerod") r.bConsumeRod = ParseBool(val);
		}

	public:
		static FishingConfig& Instance()
		{
			static FishingConfig s_inst;
			return s_inst;
		}

		void ReloadIfChanged(bool bForce = false)
		{
			const ULONGLONG now = GetTickCount64();
			if (!bForce && m_bInitialized && (now - m_ullLastCheckTick) < 2000ULL)
				return;
			m_ullLastCheckTick = now;

			char szExeDir[MAX_PATH] = { 0 };
			GetModuleFileNameA(NULL, szExeDir, MAX_PATH);
			char* pSlash = strrchr(szExeDir, '\\');
			if (pSlash) *(pSlash + 1) = '\0';

			std::string candidates[4] = {
				std::string(szExeDir) + "cfg\\Fishing.ini",
				std::string(szExeDir) + "Fishing.ini",
				std::string(szExeDir) + "Data\\GlogicServer\\Fishing.ini",
				std::string(szExeDir) + "Data\\Glogic\\Fishing.ini"
			};

			std::string foundPath;
			WIN32_FILE_ATTRIBUTE_DATA fad;
			ZeroMemory(&fad, sizeof(fad));
			for (int i = 0; i < 4; ++i)
			{
				if (GetFileAttributesExA(candidates[i].c_str(), GetFileExInfoStandard, &fad))
				{
					foundPath = candidates[i];
					break;
				}
			}

			if (foundPath.empty())
			{
				if (!m_bInitialized)
				{
					m_bInitialized = true;
					SetDefaults();
				}
				return;
			}

			if (!m_bInitialized || bForce || foundPath != m_strLoadedPath ||
				fad.ftLastWriteTime.dwLowDateTime != m_ftLastWrite.dwLowDateTime ||
				fad.ftLastWriteTime.dwHighDateTime != m_ftLastWrite.dwHighDateTime)
			{
				m_bParsedWoodDrop = false;
				m_strLoadedPath = foundPath;
				m_ftLastWrite = fad.ftLastWriteTime;
				m_bInitialized = true;
				ParseFile(foundPath);
			}
		}

		bool IsMapAllowed(SNATIVEID sBaseMapID)
		{
			ReloadIfChanged();
			if (bAllowAllMaps) return true;
			return setAllowedMaps.find(sBaseMapID.dwID) != setAllowedMaps.end();
		}

		bool ShouldSuppressMob(SNATIVEID sBaseMapID)
		{
			ReloadIfChanged();
			if (!bEnabled || !bSuppressMonsters) return false;
			if (bAllowAllMaps) return false; // never suppress mobs across the entire world when '*' testing
			return setAllowedMaps.find(sBaseMapID.dwID) != setAllowedMaps.end();
		}

		bool IsInZone(SNATIVEID sBaseMapID, const D3DXVECTOR3& vPos)
		{
			ReloadIfChanged();
			std::map<DWORD, SFishingZoneDef>::const_iterator it = mapZones.find(sBaseMapID.dwID);
			if (it == mapZones.end() || !it->second.bEnabled)
				return true;
			const SFishingZoneDef& z = it->second;
			return (vPos.x >= z.fMinX && vPos.x <= z.fMaxX && vPos.z >= z.fMinZ && vPos.z <= z.fMaxZ);
		}

		const SFishingRodDef& GetRodDef(SNATIVEID sRodID) const
		{
			std::map<DWORD, SFishingRodDef>::const_iterator it = mapRods.find(sRodID.dwID);
			if (it != mapRods.end())
				return it->second;
			return sDefaultRod;
		}

		SFishingBaitDef GetBaitDef(SNATIVEID sBaitID) const
		{
			std::map<DWORD, SFishingBaitDef>::const_iterator it = mapBaits.find(sBaitID.dwID);
			if (it != mapBaits.end())
				return it->second;
			SFishingBaitDef def;
			def.nRareBonusPct = nDefaultBaitRareBonusPct;
			def.nSpeedBonusPct = 0;
			return def;
		}

		bool GetGloveDef(SNATIVEID sGloveID, SFishingGloveDef& outDef) const
		{
			std::map<DWORD, SFishingGloveDef>::const_iterator it = mapGloves.find(sGloveID.dwID);
			if (it != mapGloves.end())
			{
				outDef = it->second;
				return true;
			}
			return false;
		}

		const std::vector<SFishingDropEntry>* GetDropTable(const std::string& tableName) const
		{
			std::map<std::string, std::vector<SFishingDropEntry>>::const_iterator it = mapDropTables.find(ToLower(tableName));
			if (it != mapDropTables.end() && !it->second.empty())
				return &it->second;
			it = mapDropTables.find("drop_wood");
			if (it != mapDropTables.end() && !it->second.empty())
				return &it->second;
			if (!mapDropTables.empty() && !mapDropTables.begin()->second.empty())
				return &mapDropTables.begin()->second;
			return NULL;
		}
	};
}
