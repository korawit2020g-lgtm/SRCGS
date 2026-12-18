#pragma once

#include "../s_NetGlobal.h"
#include "../../EngineLib/G-Logic/TypeDefine.h"
#include <cstring>

namespace gsfeature
{
	enum EFishingPhase : BYTE
	{
		FISHING_PHASE_NONE    = 0,
		FISHING_PHASE_CASTING = 1,
		FISHING_PHASE_WAITING = 2,
		FISHING_PHASE_BITING  = 3,
		FISHING_PHASE_REELING = 4,
	};

	enum EFishingReqAction : BYTE
	{
		FISHING_ACT_START = 1,
		FISHING_ACT_STOP  = 2,
		FISHING_ACT_REEL  = 3,
	};

	enum EFishingMode : BYTE
	{
		FISHING_MODE_AFK      = 0,
		FISHING_MODE_MINIGAME = 1,
		FISHING_MODE_HYBRID   = 2,
	};

	enum EFishingRodTier : BYTE
	{
		FISHING_TIER_WOOD   = 0,
		FISHING_TIER_SILVER = 1,
		FISHING_TIER_GOLD   = 2,
		FISHING_TIER_EVENT  = 3,
	};

	enum EFishingResult : BYTE
	{
		FISHING_FB_OK           = 0,
		FISHING_FB_STARTED      = 1,
		FISHING_FB_STOPPED      = 2,
		FISHING_FB_WAITING      = 3,
		FISHING_FB_BITE         = 4,
		FISHING_FB_CAUGHT       = 5,
		FISHING_FB_MISSED       = 6,
		FISHING_FB_WRONG_MAP    = 7,
		FISHING_FB_NO_ROD       = 8,
		FISHING_FB_NO_BAIT      = 9,
		FISHING_FB_INVEN_FULL   = 10,
		FISHING_FB_BUSY         = 11,
		FISHING_FB_DISABLED     = 12,
		FISHING_FB_OUT_OF_ZONE  = 13,
		FISHING_FB_IP_LIMIT     = 14,
	};

	// Client -> FieldServer: Start fishing with rod slot, Stop, or Reel on bite.
	struct NET_GS_FISHING_REQ_CF : public NET_MSG_GENERIC
	{
		BYTE  byAction;
		BYTE  byReserved;
		WORD  wPosX;
		WORD  wPosY;
		WORD  wPad;
		float fDirX;
		float fDirZ;

		NET_GS_FISHING_REQ_CF()
			: NET_MSG_GENERIC(NET_MSG_GS_FISHING_REQ_CF)
			, byAction(0)
			, byReserved(0)
			, wPosX(0)
			, wPosY(0)
			, wPad(0)
			, fDirX(0.0f)
			, fDirZ(1.0f)
		{
			dwSize = sizeof(NET_GS_FISHING_REQ_CF);
		}
	};

	// FieldServer -> Owner Client: Detailed phase/result/reward feedback for HUD & chat.
	struct NET_GS_FISHING_FB_FC : public NET_MSG_GENERIC
	{
		BYTE      byResult;
		BYTE      byPhase;
		BYTE      byMode;
		BYTE      byRodTier;
		BYTE      byRare;
		BYTE      byActiveBonus;
		WORD      wRewardCount;
		SNATIVEID sRewardID;
		DWORD     dwBonusGold;
		DWORD     dwSessionCatches;
		float     fPhaseDuration;
		float     fDirX;
		float     fDirZ;
		D3DXVECTOR3 vBobberPos;
		char      szRodName[48];
		char      szRewardName[64];

		NET_GS_FISHING_FB_FC()
			: NET_MSG_GENERIC(NET_MSG_GS_FISHING_FB_FC)
			, byResult(FISHING_FB_OK)
			, byPhase(FISHING_PHASE_NONE)
			, byMode(FISHING_MODE_HYBRID)
			, byRodTier(FISHING_TIER_WOOD)
			, byRare(0)
			, byActiveBonus(0)
			, wRewardCount(0)
			, sRewardID(false)
			, dwBonusGold(0)
			, dwSessionCatches(0)
			, fPhaseDuration(0.0f)
			, fDirX(0.0f)
			, fDirZ(1.0f)
			, vBobberPos(0.0f, 0.0f, 0.0f)
		{
			dwSize = sizeof(NET_GS_FISHING_FB_FC);
			memset(szRodName, 0, sizeof(szRodName));
			memset(szRewardName, 0, sizeof(szRewardName));
		}
	};

	// FieldServer -> Nearby Clients: Visual broadcast so everyone sees 3D rod, line, bobber & splashes.
	struct NET_GS_FISHING_STATE_BRD : public NET_MSG_GENERIC
	{
		DWORD       dwGaeaID;
		BYTE        byPhase;
		BYTE        byRodTier;
		BYTE        byActive;
		BYTE        byReserved;
		float       fDirX;
		float       fDirZ;
		float       fPhaseDuration;
		D3DXVECTOR3 vBobberPos;

		NET_GS_FISHING_STATE_BRD()
			: NET_MSG_GENERIC(NET_MSG_GS_FISHING_STATE_BRD)
			, dwGaeaID(GAEAID_NULL)
			, byPhase(FISHING_PHASE_NONE)
			, byRodTier(FISHING_TIER_WOOD)
			, byActive(0)
			, byReserved(0)
			, fDirX(0.0f)
			, fDirZ(1.0f)
			, fPhaseDuration(0.0f)
			, vBobberPos(0.0f, 0.0f, 0.0f)
		{
			dwSize = sizeof(NET_GS_FISHING_STATE_BRD);
		}
	};

	// Client-side visual state shared by GLCharacter (self) and GLCharClient (others).
	struct SFishingVisualState
	{
		bool        bActive;
		BYTE        byPhase;
		BYTE        byRodTier;
		BYTE        byMode;
		float       fPhaseElapsed;
		float       fPhaseDuration;
		float       fTotalElapsed;
		float       fDirX;
		float       fDirZ;
		D3DXVECTOR3 vBobberPos;
		ULONGLONG   ullLastSyncTick;
		DWORD       dwSessionCatches;
		char        szRodName[48];
		char        szLastReward[64];
		bool        bLastRare;
		bool        bLastActiveBonus;
		bool        bLastAutoReel;
		bool        bLastPerfectHit;
		SNATIVEID   sLastRewardID;
		WORD        wLastRewardCount;
		DWORD       dwLastBonusGold;
		float       fLastMsgTimer;
		float       fLastRareBurstTimer;

		// Live Pro HUD Stats & Equipment Readout (Client-Only)
		WORD        wBaitCount;
		BYTE        byBaitTier;          // 0=None, 1=Normal, 2=Master
		BYTE        byGloveTier;         // 0=None, 1=1-Day(130/124), 2=7-Day(130/125), 3=30-Day(130/126)
		DWORD       dwSessionRareCatches;
		ULONGLONG   ullSessionGold;
		DWORD       dwActiveStreak;

		// Bite Sweet-Spot Timing Minigame Visuals (Client-Only)
		float       fSweetSpotCenter;
		float       fSweetSpotWidth;
		float       fCursorPos;

		// Recent Catch Mini-Log (last 3)
		int         nRecentCount;
		char        szRecentName[3][48];
		bool        bRecentRare[3];
		DWORD       dwRecentGold[3];

		// Interactive Button Hitboxes (written by renderer, read by GLCharacter::FrameMoveFishing)
		mutable float rcReelBtn[4];      // x, y, w, h
		mutable float rcStopBtn[4];      // x, y, w, h
		mutable bool  bHoverReel;
		mutable bool  bHoverStop;
		float         fMoveWarnCooldown;

		mutable const void* pLastPosedSkel;
		mutable float       fLastPoseTotalElapsed;

		SFishingVisualState()
		{
			Reset();
		}

		void Reset()
		{
			bActive = false;
			byPhase = FISHING_PHASE_NONE;
			byRodTier = FISHING_TIER_WOOD;
			byMode = FISHING_MODE_HYBRID;
			fPhaseElapsed = 0.0f;
			fPhaseDuration = 0.0f;
			fTotalElapsed = 0.0f;
			fDirX = 0.0f;
			fDirZ = 1.0f;
			vBobberPos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
			ullLastSyncTick = 0;
			dwSessionCatches = 0;
			memset(szRodName, 0, sizeof(szRodName));
			memset(szLastReward, 0, sizeof(szLastReward));
			bLastRare = false;
			bLastActiveBonus = false;
			bLastAutoReel = false;
			bLastPerfectHit = false;
			sLastRewardID = SNATIVEID(false);
			wLastRewardCount = 0;
			dwLastBonusGold = 0;
			fLastMsgTimer = 0.0f;
			fLastRareBurstTimer = 0.0f;
			wBaitCount = 0;
			byBaitTier = 0;
			byGloveTier = 0;
			dwSessionRareCatches = 0;
			ullSessionGold = 0;
			dwActiveStreak = 0;
			fSweetSpotCenter = 0.52f;
			fSweetSpotWidth = 0.24f;
			fCursorPos = 0.5f;
			nRecentCount = 0;
			memset(szRecentName, 0, sizeof(szRecentName));
			memset(bRecentRare, 0, sizeof(bRecentRare));
			memset(dwRecentGold, 0, sizeof(dwRecentGold));
			memset(rcReelBtn, 0, sizeof(rcReelBtn));
			memset(rcStopBtn, 0, sizeof(rcStopBtn));
			bHoverReel = false;
			bHoverStop = false;
			fMoveWarnCooldown = 0.0f;
			pLastPosedSkel = NULL;
			fLastPoseTotalElapsed = -1.0f;
		}
	};
}
