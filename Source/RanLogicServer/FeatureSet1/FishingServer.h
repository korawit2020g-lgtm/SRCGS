#pragma once

#include "FishingConfig.h"
#include "Announcements.h"
#include "../Character/GLChar.h"
#include "../FieldServer/GLGaeaServer.h"
#include "../Land/GLLandMan.h"
#include "../../RanLogic/GLogicDataMan.h"
#include "../../RanLogic/Item/GLItemMan.h"
#include "../../SigmaCore/Math/Random.h"
#include "../../SigmaCore/Math/SeqUniqueGuid.h"
#include <cmath>
#include <cstring>

namespace gsfeature
{
	struct FishingServerOps
	{
		static bool IsItemExpired(const SITEMCUSTOM& sCustom, const SITEM* pItem)
		{
			if (!pItem) return true;
			if (sCustom.IsTimeLimit(SITEMCUSTOM::CHECKFLAGOP_NORMAL))
			{
				CTimeSpan cSpan(pItem->sDrugOp.tTIME_LMT);
				CTime cTimeLmt(sCustom.tBORNTIME);
				cTimeLmt += cSpan + sCustom.GetPeriodExBasic();
				if (CTime::GetCurrentTime() > cTimeLmt)
					return true;
			}
			return false;
		}

		static bool CanPlayerFishNow(GLChar* pChar)
		{
			if (!pChar || !pChar->IsValidBody() || pChar->GetNowHP() == 0)
				return false;
			if (pChar->VehicleState() != EMVEHICLE_OFF)
				return false;
			if (pChar->m_sTrade.Valid())
				return false;
			if (pChar->IsPrivateMarketOpen())
				return false;
			if (pChar->m_sCONFTING.IsCONFRONTING())
				return false;
			if (pChar->isAction(GLAT_DIE, GLAT_FALLING))
				return false;
			return true;
		}

		static SINVENITEM* FindValidRod(GLChar* pChar, WORD wPosX, WORD wPosY, SNATIVEID expectedID = NATIVEID_NULL())
		{
			if (!pChar) return NULL;
			SINVENITEM* pInvenItem = pChar->m_cInventory.FindPosItem(wPosX, wPosY);
			if (!pInvenItem) return NULL;
			if (expectedID != NATIVEID_NULL() && pInvenItem->sItemCustom.GetNativeID() != expectedID)
				return NULL;
			const SITEM* pItem = GLogicData::GetInstance().GetItem(pInvenItem->sItemCustom.GetNativeID());
			if (!pItem || pItem->sBasicOp.emItemType != ITEM_FISHING_ROD)
				return NULL;
			if (IsItemExpired(pInvenItem->sItemCustom, pItem))
				return NULL;
			if (!pChar->SIMPLE_CHECK_ITEM(pInvenItem->sItemCustom))
				return NULL;
			return pInvenItem;
		}

		static SINVENITEM* FindFirstBait(GLChar* pChar)
		{
			if (!pChar) return NULL;
			const GLInventory::CELL_MAP* pItemList = pChar->m_cInventory.GetItemList();
			if (!pItemList) return NULL;
			for (GLInventory::CELL_MAP_CITER it = pItemList->begin(); it != pItemList->end(); ++it)
			{
				SINVENITEM* pInv = it->second;
				if (!pInv) continue;
				const SITEM* pItem = GLogicData::GetInstance().GetItem(pInv->sItemCustom.GetNativeID());
				if (!pItem || pItem->sBasicOp.emItemType != ITEM_FISHING_BAIT)
					continue;
				if (IsItemExpired(pInv->sItemCustom, pItem))
					continue;
				return pInv;
			}
			return NULL;
		}

		static bool FindActiveAutoReelGlove(GLChar* pChar, SFishingGloveDef& outDef)
		{
			if (!pChar) return false;
			const FishingConfig& cfg = FishingConfig::Instance();
			if (cfg.mapGloves.empty()) return false;

			// 1) Primary: check equipped SLOT_HAND glove
			const SITEMCUSTOM& sHand = pChar->m_PutOnItems[SLOT_HAND];
			if (sHand.GetNativeID() != NATIVEID_NULL())
			{
				const SITEM* pItem = GLogicData::GetInstance().GetItem(sHand.GetNativeID());
				if (pItem && !IsItemExpired(sHand, pItem) && cfg.GetGloveDef(sHand.GetNativeID(), outDef))
				{
					return true;
				}
			}

			// 2) Optional fallback: if any configured glove sets RequireEquip = 0, allow inventory carry
			const GLInventory::CELL_MAP* pItemList = pChar->m_cInventory.GetItemList();
			if (pItemList)
			{
				for (GLInventory::CELL_MAP_CITER it = pItemList->begin(); it != pItemList->end(); ++it)
				{
					SINVENITEM* pInv = it->second;
					if (!pInv) continue;
					SFishingGloveDef cand;
					if (!cfg.GetGloveDef(pInv->sItemCustom.GetNativeID(), cand) || cand.bRequireEquip)
						continue;
					const SITEM* pItem = GLogicData::GetInstance().GetItem(pInv->sItemCustom.GetNativeID());
					if (pItem && !IsItemExpired(pInv->sItemCustom, pItem))
					{
						outDef = cand;
						return true;
					}
				}
			}
			return false;
		}

		static void BroadcastVisualState(GLChar* pChar, bool bActive)
		{
			if (!pChar) return;
			NET_GS_FISHING_STATE_BRD brd;
			brd.dwGaeaID = pChar->GetGaeaID();
			brd.byActive = bActive ? 1 : 0;
			brd.byPhase = bActive ? pChar->m_sFishing.byPhase : FISHING_PHASE_NONE;
			brd.byRodTier = pChar->m_sFishing.byRodTier;
			brd.fDirX = pChar->m_sFishing.fDirX;
			brd.fDirZ = pChar->m_sFishing.fDirZ;
			brd.fPhaseDuration = pChar->m_sFishing.fPhaseDuration;
			brd.vBobberPos = pChar->m_sFishing.vBobberPos;
			pChar->SendMsgViewAround(&brd);
		}

		static void SendFeedback(
			GLChar* pChar,
			BYTE byResult,
			SNATIVEID sRewardID = SNATIVEID(false),
			WORD wRewardCount = 0,
			DWORD dwBonusGold = 0,
			bool bRare = false,
			BYTE byActiveBonusFlag = 0,
			const char* szRewardName = NULL)
		{
			if (!pChar) return;
			const FishingConfig& cfg = FishingConfig::Instance();
			const SFishingRodDef& rodDef = cfg.GetRodDef(pChar->m_sFishing.sRodID);

			NET_GS_FISHING_FB_FC fb;
			fb.byResult = byResult;
			fb.byPhase = pChar->m_sFishing.bActive ? pChar->m_sFishing.byPhase : FISHING_PHASE_NONE;
			fb.byMode = pChar->m_sFishing.byMode;
			fb.byRodTier = pChar->m_sFishing.byRodTier;
			fb.byRare = bRare ? 1 : 0;
			fb.byActiveBonus = byActiveBonusFlag;
			fb.wRewardCount = wRewardCount;
			fb.sRewardID = sRewardID;
			fb.dwBonusGold = dwBonusGold;
			fb.dwSessionCatches = pChar->m_sFishing.dwSessionCatches;
			fb.fPhaseDuration = pChar->m_sFishing.fPhaseDuration;
			fb.fDirX = pChar->m_sFishing.fDirX;
			fb.fDirZ = pChar->m_sFishing.fDirZ;
			fb.vBobberPos = pChar->m_sFishing.vBobberPos;

			const char* rodLabel = rodDef.strName.c_str();
			if (!rodLabel || !rodLabel[0])
			{
				const SITEM* pRodItem = GLogicData::GetInstance().GetItem(pChar->m_sFishing.sRodID);
				if (pRodItem) rodLabel = pRodItem->GetName();
			}
			if (rodLabel && rodLabel[0])
				strncpy_s(fb.szRodName, sizeof(fb.szRodName), rodLabel, _TRUNCATE);
			if (szRewardName && szRewardName[0])
				strncpy_s(fb.szRewardName, sizeof(fb.szRewardName), szRewardName, _TRUNCATE);

			pChar->SendToClient(&fb);
		}

		static void Stop(GLChar* pChar, bool bNotifyClient, BYTE byReason = FISHING_FB_STOPPED)
		{
			if (!pChar) return;
			if (!pChar->m_sFishing.bActive)
			{
				if (bNotifyClient && byReason != FISHING_FB_STOPPED)
					SendFeedback(pChar, byReason);
				return;
			}
			pChar->m_sFishing.bActive = false;
			pChar->m_sFishing.byPhase = FISHING_PHASE_NONE;
			BroadcastVisualState(pChar, false);
			if (bNotifyClient)
				SendFeedback(pChar, byReason);
			pChar->m_sFishing.Reset();
		}

		static int CountActiveFishersOnIP(GLChar* pSelf, GLGaeaServer* pServer, const std::string& targetIP)
		{
			if (!pServer || targetIP.empty())
				return 0;
			int count = 0;
			const std::map<DWORD, DWORD>& charMap = pServer->GetCharIDMap();
			for (std::map<DWORD, DWORD>::const_iterator it = charMap.begin(); it != charMap.end(); ++it)
			{
				GLChar* pOther = pServer->GetCharByDbNum(it->first);
				if (!pOther || pOther == pSelf || !pOther->m_sFishing.bActive)
					continue;
				if (pServer->GetClientIP(pOther->GETCLIENTID()) == targetIP)
					++count;
			}
			return count;
		}

		static bool BeginCastCycle(GLChar* pChar, GLGaeaServer* pServer, bool bInitialStart)
		{
			if (!pChar) return false;
			FishingConfig& cfg = FishingConfig::Instance();
			cfg.ReloadIfChanged();

			if (!cfg.bEnabled)
			{
				Stop(pChar, true, FISHING_FB_DISABLED);
				return false;
			}

			if (bInitialStart && cfg.nMaxAccountsPerIP > 0 && pServer)
			{
				const std::string myIP = pServer->GetClientIP(pChar->GETCLIENTID());
				if (!myIP.empty() && CountActiveFishersOnIP(pChar, pServer, myIP) >= cfg.nMaxAccountsPerIP)
				{
					Stop(pChar, true, FISHING_FB_IP_LIMIT);
					return false;
				}
			}

			GLLandMan* pLand = pChar->GetLandMan();
			if (!pLand || !CanPlayerFishNow(pChar))
			{
				Stop(pChar, true, FISHING_FB_BUSY);
				return false;
			}

			SNATIVEID sBaseMap = pChar->GetCurrentMap().getBaseMapID();
			if (!cfg.IsMapAllowed(sBaseMap))
			{
				Stop(pChar, true, FISHING_FB_WRONG_MAP);
				return false;
			}

			const D3DXVECTOR3& vCharPos = pChar->GetPosition();
			if (!cfg.IsInZone(sBaseMap, vCharPos))
			{
				Stop(pChar, true, FISHING_FB_OUT_OF_ZONE);
				return false;
			}

			SINVENITEM* pRodInv = FindValidRod(pChar, pChar->m_sFishing.wRodPosX, pChar->m_sFishing.wRodPosY,
				bInitialStart ? NATIVEID_NULL() : pChar->m_sFishing.sRodID);
			if (!pRodInv)
			{
				Stop(pChar, true, FISHING_FB_NO_ROD);
				return false;
			}

			WORD wCheckX = 0, wCheckY = 0;
			if (!pChar->m_cInventory.FindInsertable(wCheckX, wCheckY))
			{
				Stop(pChar, true, FISHING_FB_INVEN_FULL);
				return false;
			}

			// Optional / required bait handling
			pChar->m_sFishing.bBaitUsedThisCast = false;
			pChar->m_sFishing.nBaitRareBonusPct = 0;
			pChar->m_sFishing.nBaitSpeedBonusPct = 0;

			SINVENITEM* pBaitInv = FindFirstBait(pChar);
			if (cfg.bRequireBait && !pBaitInv)
			{
				Stop(pChar, true, FISHING_FB_NO_BAIT);
				return false;
			}
			if (pBaitInv)
			{
				const SFishingBaitDef baitDef = cfg.GetBaitDef(pBaitInv->sItemCustom.GetNativeID());
				if (pChar->ConsumeInvenItem(pBaitInv->wPosX, pBaitInv->wPosY, true, 1))
				{
					pChar->m_sFishing.bBaitUsedThisCast = true;
					pChar->m_sFishing.nBaitRareBonusPct = baitDef.nRareBonusPct;
					pChar->m_sFishing.nBaitSpeedBonusPct = baitDef.nSpeedBonusPct;
				}
				else if (cfg.bRequireBait)
				{
					Stop(pChar, true, FISHING_FB_NO_BAIT);
					return false;
				}
			}

			const SNATIVEID sRodID = pRodInv->sItemCustom.GetNativeID();
			const SFishingRodDef& rodDef = cfg.GetRodDef(sRodID);

			if (rodDef.bConsumeRod)
			{
				if (!pChar->ConsumeInvenItem(pRodInv->wPosX, pRodInv->wPosY, true, 1))
				{
					Stop(pChar, true, FISHING_FB_NO_ROD);
					return false;
				}
			}

			pChar->m_sFishing.bActive = true;
			pChar->m_sFishing.byPhase = FISHING_PHASE_CASTING;
			pChar->m_sFishing.byRodTier = rodDef.byTier;
			pChar->m_sFishing.byMode = cfg.byMode;
			pChar->m_sFishing.sRodID = sRodID;
			pChar->m_sFishing.sMapID = sBaseMap;
			pChar->m_sFishing.fPhaseElapsed = 0.0f;
			pChar->m_sFishing.fPhaseDuration = cfg.fCastDurationSec;
			pChar->m_sFishing.fSyncTimer = 0.0f;
			pChar->m_sFishing.vStartPos = vCharPos;
			pChar->m_sFishing.vBobberPos = D3DXVECTOR3(
				vCharPos.x + pChar->m_sFishing.fDirX * cfg.fCastDistance,
				vCharPos.y,
				vCharPos.z + pChar->m_sFishing.fDirZ * cfg.fCastDistance);

			// Stand still facing cast direction
			pChar->StopActorMove();
			pChar->SetDirect(D3DXVECTOR3(pChar->m_sFishing.fDirX, 0.0f, pChar->m_sFishing.fDirZ));
			if (!pChar->isAction(GLAT_IDLE))
				pChar->TurnAction(GLAT_IDLE, false);

			SendFeedback(pChar, bInitialStart ? FISHING_FB_STARTED : FISHING_FB_OK);
			BroadcastVisualState(pChar, true);
			return true;
		}

		static void ResolveCatch(GLChar* pChar, GLGaeaServer* pServer, bool bActiveBonus, bool bAutoReelGlove = false, int nGloveExtraRarePct = 0)
		{
			if (!pChar) return;
			FishingConfig& cfg = FishingConfig::Instance();
			const SFishingRodDef& rodDef = cfg.GetRodDef(pChar->m_sFishing.sRodID);
			const std::vector<SFishingDropEntry>* pTable = cfg.GetDropTable(rodDef.strDropTable);

			int totalRareBonusPct = rodDef.nRareBonusPct;
			if (pChar->m_sFishing.bBaitUsedThisCast)
				totalRareBonusPct += pChar->m_sFishing.nBaitRareBonusPct;
			if (bActiveBonus)
				totalRareBonusPct += cfg.nActiveReelBonusPct;
			if (nGloveExtraRarePct > 0)
				totalRareBonusPct += nGloveExtraRarePct;

			const SFishingDropEntry* pChosen = NULL;
			if (pTable && !pTable->empty())
			{
				unsigned long long totalWeight = 0;
				std::vector<unsigned long long> effWeights(pTable->size(), 1);
				for (size_t i = 0; i < pTable->size(); ++i)
				{
					unsigned long long w = (*pTable)[i].dwWeight;
					if ((*pTable)[i].bRareAnnounce && totalRareBonusPct > 0)
					{
						w = (w * static_cast<unsigned long long>(100 + totalRareBonusPct)) / 100ULL;
						if (w == 0) w = 1;
					}
					effWeights[i] = w;
					totalWeight += w;
				}

				if (totalWeight > 0)
				{
					const double r01 = sc::Random::getInstance().GetFloatPercent() / 100.0;
					unsigned long long roll = static_cast<unsigned long long>(r01 * static_cast<double>(totalWeight));
					if (roll >= totalWeight) roll = totalWeight - 1;
					unsigned long long acc = 0;
					for (size_t i = 0; i < pTable->size(); ++i)
					{
						acc += effWeights[i];
						if (roll < acc)
						{
							pChosen = &(*pTable)[i];
							break;
						}
					}
				}
				if (!pChosen)
					pChosen = &(*pTable)[0];
			}

			SNATIVEID sRewardID(false);
			WORD wRewardCount = 0;
			DWORD dwBonusGold = 0;
			bool bRare = false;
			std::string strRewardName;

			if (pChosen)
			{
				bRare = pChosen->bRareAnnounce;
				dwBonusGold = pChosen->dwBonusGold;
				strRewardName = pChosen->strDisplayName;

				WORD wCount = pChosen->wMinCount;
				if (pChosen->wMaxCount > pChosen->wMinCount)
				{
					const int span = static_cast<int>(pChosen->wMaxCount - pChosen->wMinCount) + 1;
					const int delta = static_cast<int>((sc::Random::getInstance().GetFloatPercent() / 100.0f) * span);
					wCount = static_cast<WORD>(pChosen->wMinCount + (std::min)(span - 1, (std::max)(0, delta)));
				}

				if (pChosen->sItemID.wMainID != 0 || pChosen->sItemID.wSubID != 0)
				{
					const SITEM* pItemData = GLogicData::GetInstance().GetItem(pChosen->sItemID);
					if (!pItemData)
					{
						sc::writeLogError(sc::string::format(
							"[GS_FISHING] Drop item %1%/%2% not found in GLogicData! Check server glogic.rcc / item.isf.",
							static_cast<unsigned>(pChosen->sItemID.wMainID),
							static_cast<unsigned>(pChosen->sItemID.wSubID)));
					}
					if (pItemData)
					{
						if (strRewardName.empty())
							strRewardName = pItemData->GetName();

						if (pItemData->ISPILE())
						{
							SITEMCUSTOM sNew(pChosen->sItemID);
							sNew.tBORNTIME = CTime::GetCurrentTime().GetTime();
							WORD wPileMax = (pItemData->sDrugOp.wPileNum > 0) ? pItemData->sDrugOp.wPileNum : 1;
							sNew.wTurnNum = (std::min)(wCount, wPileMax);
							sNew.cGenType = EMGEN_GATHERING;
							sc::SeqUniqueGUID::Instance()->getGUID(sNew.guid);
							sNew.GenerateBasicStat(false);
							sNew.GenerateLinkSkill();
							sNew.GenerateAddOption();
							sNew.cDAMAGE = static_cast<BYTE>(pItemData->sBasicOp.wGradeAttack);
							sNew.cDEFENSE = static_cast<BYTE>(pItemData->sBasicOp.wGradeDefense);
							sNew.GENERATE_RANDOM_OPT(false);

							CItemDrop cDropItem;
							cDropItem.sItemCustom = sNew;
							if (!pChar->IsInsertToInven(&cDropItem))
							{
								Stop(pChar, true, FISHING_FB_INVEN_FULL);
								return;
							}
							if (pChar->InsertToInven(&cDropItem, false, false, false, false, true))
							{
								sRewardID = pChosen->sItemID;
								wRewardCount = sNew.wTurnNum;
							}
							else
							{
								Stop(pChar, true, FISHING_FB_INVEN_FULL);
								return;
							}
						}
						else
						{
							WORD granted = 0;
							for (WORD c = 0; c < wCount; ++c)
							{
								WORD wInsertX = 0, wInsertY = 0;
								if (!pChar->m_cInventory.FindInsertable(wInsertX, wInsertY))
									break;
								SITEMCUSTOM sNew(pChosen->sItemID);
								sNew.tBORNTIME = CTime::GetCurrentTime().GetTime();
								sNew.wTurnNum = (pItemData->GETAPPLYNUM() > 0) ? pItemData->GETAPPLYNUM() : 1;
								sNew.cGenType = EMGEN_GATHERING;
								sc::SeqUniqueGUID::Instance()->getGUID(sNew.guid);
								sNew.GenerateBasicStat(false);
								sNew.GenerateLinkSkill();
								sNew.GenerateAddOption();
								sNew.cDAMAGE = static_cast<BYTE>(pItemData->sBasicOp.wGradeAttack);
								sNew.cDEFENSE = static_cast<BYTE>(pItemData->sBasicOp.wGradeDefense);
								sNew.GENERATE_RANDOM_OPT(false);

								if (pChar->InvenInsertItem(sNew, wInsertX, wInsertY, false, 1, true, false, true))
								{
									SINVENITEM* pInserted = pChar->m_cInventory.GetItem(wInsertX, wInsertY);
									if (pInserted)
										pChar->InvenInsertSend(pInserted, FALSE, false, true);
									++granted;
								}
							}
							if (granted == 0)
							{
								Stop(pChar, true, FISHING_FB_INVEN_FULL);
								return;
							}
							sRewardID = pChosen->sItemID;
							wRewardCount = granted;
						}
					}
				}

				if (dwBonusGold > 0)
				{
					pChar->AddInvenMoneyAndUpdate(static_cast<LONGLONG>(dwBonusGold), INVEN_MONEY_DEFAULT);
				}
			}

			++pChar->m_sFishing.dwSessionCatches;
			pChar->m_sFishing.byPhase = FISHING_PHASE_REELING;
			pChar->m_sFishing.fPhaseElapsed = 0.0f;
			pChar->m_sFishing.fPhaseDuration = cfg.fReelDurationSec;

			if (strRewardName.empty())
				strRewardName = Thai(L"\u0e1b\u0e25\u0e32\u0e17\u0e30\u0e40\u0e25");

			const BYTE byActiveFlag = bAutoReelGlove ? 2 : (bActiveBonus ? 1 : 0);
			SendFeedback(pChar, FISHING_FB_CAUGHT, sRewardID, wRewardCount, dwBonusGold, bRare, byActiveFlag, strRewardName.c_str());
			BroadcastVisualState(pChar, true);

			if (bRare && cfg.bAnnounceRare && pServer)
			{
				const std::string notice = sc::string::format(
					Thai(L"[\u0e01\u0e34\u0e08\u0e01\u0e23\u0e23\u0e21\u0e15\u0e01\u0e1b\u0e25\u0e32] %1% \u0e15\u0e01\u0e44\u0e14\u0e49\u0e02\u0e2d\u0e07\u0e41\u0e23\u0e23\u0e4c [%2%]!"),
					pChar->GetName(),
					strRewardName.c_str());
				Announce(pServer, notice);
			}
		}

		static void HandleRequest(GLChar* pChar, GLGaeaServer* pServer, const NET_GS_FISHING_REQ_CF* pMsg)
		{
			if (!pChar || !pMsg) return;
			FishingConfig& cfg = FishingConfig::Instance();
			cfg.ReloadIfChanged();

			switch (pMsg->byAction)
			{
			case FISHING_ACT_STOP:
				Stop(pChar, true, FISHING_FB_STOPPED);
				return;

			case FISHING_ACT_REEL:
				// Server-authoritative anti-cheat: ONLY valid while actively in BITING phase!
				if (!pChar->m_sFishing.bActive || pChar->m_sFishing.byPhase != FISHING_PHASE_BITING)
					return;
				{
					SFishingGloveDef gloveDef;
					const int nGloveExtra = FindActiveAutoReelGlove(pChar, gloveDef) ? gloveDef.nExtraRareBonusPct : 0;
					ResolveCatch(pChar, pServer, true, false, nGloveExtra);
				}
				return;

			case FISHING_ACT_START:
			default:
				break;
			}

			// Ignore accidental right-click while already fishing (explicit STOP required via HUD button or ESC)
			if (pChar->m_sFishing.bActive)
			{
				return;
			}

			float dx = pMsg->fDirX;
			float dz = pMsg->fDirZ;
			if (!_finite(dx) || !_finite(dz) || (dx * dx + dz * dz) < 0.0001f)
			{
				const D3DXVECTOR3& curDir = pChar->GetDirect();
				dx = curDir.x;
				dz = curDir.z;
			}
			const float len = sqrtf(dx * dx + dz * dz);
			if (len > 0.0001f) { dx /= len; dz /= len; }
			else { dx = 0.0f; dz = 1.0f; }

			pChar->m_sFishing.Reset();
			pChar->m_sFishing.wRodPosX = pMsg->wPosX;
			pChar->m_sFishing.wRodPosY = pMsg->wPosY;
			pChar->m_sFishing.fDirX = dx;
			pChar->m_sFishing.fDirZ = dz;

			BeginCastCycle(pChar, pServer, true);
		}

		static void FrameMove(GLChar* pChar, GLGaeaServer* pServer, float fElapsedTime)
		{
			if (!pChar || !pChar->m_sFishing.bActive)
				return;

			FishingConfig& cfg = FishingConfig::Instance();
			if (!cfg.bEnabled)
			{
				Stop(pChar, true, FISHING_FB_DISABLED);
				return;
			}

			const D3DXVECTOR3& curPos = pChar->GetPosition();
			const float moveDx = curPos.x - pChar->m_sFishing.vStartPos.x;
			const float moveDz = curPos.z - pChar->m_sFishing.vStartPos.z;
			const bool bMovedAway = (moveDx * moveDx + moveDz * moveDz) > 9.0f;

			if (!CanPlayerFishNow(pChar) ||
				!pChar->isAction(GLAT_IDLE) ||
				pChar->PathIsActive() ||
				bMovedAway ||
				pChar->GetCurrentMap().getBaseMapID() != pChar->m_sFishing.sMapID)
			{
				Stop(pChar, true, FISHING_FB_STOPPED);
				return;
			}

			const SFishingRodDef& rodDef = cfg.GetRodDef(pChar->m_sFishing.sRodID);
			if (!rodDef.bConsumeRod &&
				!FindValidRod(pChar, pChar->m_sFishing.wRodPosX, pChar->m_sFishing.wRodPosY, pChar->m_sFishing.sRodID))
			{
				Stop(pChar, true, FISHING_FB_NO_ROD);
				return;
			}

			pChar->m_sFishing.fPhaseElapsed += fElapsedTime;
			pChar->m_sFishing.fSyncTimer += fElapsedTime;

			if (pChar->m_sFishing.fSyncTimer >= 2.0f)
			{
				pChar->m_sFishing.fSyncTimer = 0.0f;
				BroadcastVisualState(pChar, true);
			}

			switch (pChar->m_sFishing.byPhase)
			{
			case FISHING_PHASE_CASTING:
				if (pChar->m_sFishing.fPhaseElapsed >= pChar->m_sFishing.fPhaseDuration)
				{
					const float r01 = sc::Random::getInstance().GetFloatPercent() / 100.0f;
					float waitSec = cfg.fMinWaitSec + r01 * (cfg.fMaxWaitSec - cfg.fMinWaitSec);
					SFishingGloveDef gloveSpeed;
					const int nGloveSpd = FindActiveAutoReelGlove(pChar, gloveSpeed) ? gloveSpeed.nSpeedBonusPct : 0;
					float speedMult = rodDef.fSpeedMult * (1.0f + (pChar->m_sFishing.nBaitSpeedBonusPct + nGloveSpd) / 100.0f);
					if (speedMult < 0.25f) speedMult = 0.25f;
					waitSec = (std::max)(1.5f, waitSec / speedMult);

					pChar->m_sFishing.byPhase = FISHING_PHASE_WAITING;
					pChar->m_sFishing.fPhaseElapsed = 0.0f;
					pChar->m_sFishing.fPhaseDuration = waitSec;
					SendFeedback(pChar, FISHING_FB_WAITING);
					BroadcastVisualState(pChar, true);
				}
				break;

			case FISHING_PHASE_WAITING:
				if (pChar->m_sFishing.fPhaseElapsed >= pChar->m_sFishing.fPhaseDuration)
				{
					pChar->m_sFishing.byPhase = FISHING_PHASE_BITING;
					pChar->m_sFishing.fPhaseElapsed = 0.0f;
					pChar->m_sFishing.fPhaseDuration = (pChar->m_sFishing.byMode == FISHING_MODE_AFK)
						? cfg.fAfkBiteHoldSec
						: cfg.fBiteWindowSec;
					SendFeedback(pChar, FISHING_FB_BITE);
					BroadcastVisualState(pChar, true);
				}
				break;

			case FISHING_PHASE_BITING:
				{
					SFishingGloveDef gloveDef;
					if (FindActiveAutoReelGlove(pChar, gloveDef) &&
						pChar->m_sFishing.fPhaseElapsed >= gloveDef.fDelaySec)
					{
						ResolveCatch(pChar, pServer, gloveDef.bGrantActiveBonus, true, gloveDef.nExtraRareBonusPct);
						break;
					}
				}
				if (pChar->m_sFishing.fPhaseElapsed >= pChar->m_sFishing.fPhaseDuration)
				{
					if (pChar->m_sFishing.byMode == FISHING_MODE_AFK ||
						pChar->m_sFishing.byMode == FISHING_MODE_HYBRID)
					{
						ResolveCatch(pChar, pServer, false, false, 0);
					}
					else
					{
						pChar->m_sFishing.byPhase = FISHING_PHASE_REELING;
						pChar->m_sFishing.fPhaseElapsed = 0.0f;
						pChar->m_sFishing.fPhaseDuration = 0.45f;
						SendFeedback(pChar, FISHING_FB_MISSED);
						BroadcastVisualState(pChar, true);
					}
				}
				break;

			case FISHING_PHASE_REELING:
				if (pChar->m_sFishing.fPhaseElapsed >= pChar->m_sFishing.fPhaseDuration)
				{
					if (cfg.bAutoRecast)
					{
						BeginCastCycle(pChar, pServer, false);
					}
					else
					{
						Stop(pChar, true, FISHING_FB_STOPPED);
					}
				}
				break;

			default:
				Stop(pChar, true, FISHING_FB_STOPPED);
				break;
			}
		}
	};
}
