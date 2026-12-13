#include "pch.h"
#include "../SigmaCore/Log/LogMan.h"
#include "../SigmaCore/String/StringFormat.h"

#include "../EngineLib/GUInterface/UITextControl.h"
#include "../EngineLib/GUInterface/GameTextControl.h"
#include "../EngineLib/DxTools/DebugSet.h"

#include "../RanLogic/Item/GLItemMan.h"
#include "../RanLogic/GLogicDataMan.h"

#include "./Land/GLLandManClient.h"
#include "./Pet/GLPetClient.h"
#include "./Pet/GLAnyPet.h"
#include "./Stage/DxGlobalStage.h"
#include "./Effect/GLFactEffect.h"
#include "./GLGaeaClient.h"
#include "./Macro/AutoHuntRuntime.h"

// ----------------------------------------------------------------------------
#include "../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------


void GLGaeaClient::MyPetMsgProcess(NET_MSG_GENERIC* pMsg)
{
    if ( m_pPet->IsVALID () )
    {
        m_pPet->MsgProcess (pMsg);
    }
}

void GLGaeaClient::PetMsgProcess(NET_MSG_GENERIC* pMsg)
{
    GLMSG::SNETPET_BROAD *pNetMsg = (GLMSG::SNETPET_BROAD *) pMsg;

    std::tr1::shared_ptr<GLAnyPet> pPet = m_pLandMClient->GetPet ( pNetMsg->dwGUID );
    if (!pPet)
        CDebugSet::ToListView ( "[PGLCHARCLIENT NULL] 수신 PET가 없는 메세지 발생. gaeaid %d", pNetMsg->dwGUID );
    else
        pPet->MsgProcess(pMsg);
}

void GLGaeaClient::MsgPetReqUseCardFb(NET_MSG_GENERIC* pMsg)
{
    if ( !m_pPet || !m_pCharacter ) return;
    m_pPet->SetReady( false );
    if ( !pMsg || pMsg->Size() != sizeof(GLMSG::SNETPET_REQ_USEPETCARD_FB) )
    {
        sc::writeLogWarn("[GS Pet] rejected summon reply: invalid packet size");
        PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_FAIL"));
        return;
    }
    const auto* pNetMsg = static_cast<const GLMSG::SNETPET_REQ_USEPETCARD_FB*>(pMsg);

    switch ( pNetMsg->emFB )
    {
    case EMPET_USECARD_FB_OK:
        {
            // A late/duplicate successful reply must not replace the live local pet.
            if ( m_pPet->IsVALID() ) return;
            if ( pNetMsg->m_dwOwner != m_pCharacter->GetGaeaID() ||
                pNetMsg->m_dwGUID == UINT_MAX || pNetMsg->m_dwPetID == 0 )
            {
                sc::writeLogWarn("[GS Pet] rejected summon reply: invalid owner or pet identity");
                PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_FAIL"));
                return;
            }
            // 최초생성후 팻을 제거했을때를 대비해서 클라이언트의 아이템에 팻번호 세팅
            SINVENITEM* pItem = m_pCharacter->m_cInventory.FindItemByGenNumber(m_pCharacter->m_llPetCardGenNum);
            const SITEM* pCardItem = pItem ? GLogicData::GetInstance().GetItem(pItem->sItemCustom.GetNativeID()) : NULL;
            if ( pCardItem && pCardItem->sBasicOp.emItemType == ITEM_PET_CARD &&
                 pItem->sItemCustom.GetNativeID() == m_pCharacter->m_sPetCardNativeID &&
                 pItem->sItemCustom.PetDbNum() == 0 )
			{
                pItem->sItemCustom.PetDbNumSet(pNetMsg->m_dwPetID);

				//GLWidgetScript::GetInstance().LuaCallFunc< void >(
				//	NSWIDGET_SCRIPT::g_strFunc_Inventory_InvenSlotUpdate,
					//"-n, -n",  m_pCharacter->m_wInvenPosX1, m_pCharacter->m_wInvenPosY1);
			}

            const HRESULT hr = CreatePET(pMsg);
            if ( hr != S_OK )
            {
                sc::writeLogWarn(sc::string::format(
                    "[GS Pet] client summon failed type=%1% crow=%2%:%3% skills=%4% slots=%5%",
                    pNetMsg->m_emTYPE, pNetMsg->m_sPetID.wMainID, pNetMsg->m_sPetID.wSubID,
                    pNetMsg->m_wSkillNum, pNetMsg->m_wMaxSkillSlot));
                PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_FAIL"));
                break;
            }
            // 생성
            {						
                PrintMsgText(
                    NS_UITEXTCOLOR::PALEGREEN,
                    sc::string::format(
                    ID2GAMEINTEXT("EMPET_USECARD_FB_OK"),
                    m_pPet->GetName()));

                //! 펫 포만도 이미지가 아이템 인벤의 특정 좌표에 종속 되어 있어서 
                //! 정상적으로 이미지를 표시할수 있도록 수정
               // GetInterface()->SetPetHungryItem( pItem->GetNativeID() );
				//!! SF_TODO
                //GetInterface()->SetPetHungryItem( m_pCharacter->m_sPetCardNativeID );
                //GetInterface()->SetPetHungry();
                //GetInterface()->UiShowGroupBottom( PET_HUNGRY );
            }

            if ( m_pPet->IsUsePetSkinPack() )
            {
                PrintMsgTextDlg(NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMINVEN_PETSKINPACK_FB_OK"));
            }
        }
        break;
    case EMPET_USECARD_FB_FAIL:
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_FAIL") );
        // 실패시 GenNum 처리
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;
    case EMPET_USECARD_FB_INVALIDCARD:
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_INVALIDCARD") );
        // 실패시 GenNum 처리
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;
    case EMPET_USECARD_FB_NOITEM:
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_NOITEM") );
        // 실패시 GenNum 처리
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;
    case EMPET_USECARD_FB_NOTENOUGHFULL:
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_NOTENOUGHFULL") );
        // 실패시 GenNum 처리
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;

    case EMPET_USECARD_FB_INVALIDZONE:
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_INVALIDZONE") );
        // 실패시 GenNum 처리
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;

	case EMPET_USECARD_FB_ERR_ACTIVITY:
		PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_ERR_ACTIVITY") );
        // 실패시 GenNum 처리
		m_pCharacter->m_llPetCardGenNum.Reset();
        break;
    case EMPET_USECARD_FB_ERR_CONTRIBUTION:
        PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_ERR_CONTRIBUTION") );
        // 실패시 GenNum 처리
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;

    case EMPET_USECARD_FB_ACTIONLIMIT:
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_ACTIONLIMIT") );
        // 실패시 GenNum 처리
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;

    case EMPET_USECARD_FB_NODATA:

        // 펫카드 정보 리셋
        SINVENITEM* pItem = m_pCharacter->m_cInventory.FindItemByGenNumber(m_pCharacter->m_llPetCardGenNum);
        const SITEM* pCardItem = pItem ? GLogicData::GetInstance().GetItem(pItem->sItemCustom.GetNativeID()) : NULL;
        if (pCardItem && pCardItem->sBasicOp.emItemType == ITEM_PET_CARD &&
            pItem->sItemCustom.GetNativeID() == m_pCharacter->m_sPetCardNativeID)
            pItem->sItemCustom.PetDbNumSet(0);
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPET_USECARD_FB_NODATA") );
        m_pCharacter->m_llPetCardGenNum.Reset();
        break;
    }
}

void GLGaeaClient::MsgPetSkinPackOpenFb(NET_MSG_GENERIC* pMsg)
{
    GLMSG::SNETPET_SKINPACKOPEN_FB *pNetMsg = (GLMSG::SNETPET_SKINPACKOPEN_FB *)pMsg;

    if( pNetMsg->emFB == EMPET_PETSKINPACKOPEN_FB_FAIL )
    {
        PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMINVEN_PETSKINPACK_FB_FAIL") );
        return;
    }
    if( pNetMsg->emFB == EMPET_PETSKINPACKOPEN_FB_PETCARD_FAIL )
    {
        PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPET_PETSKINPACKOPEN_FB_PETCARD_FAIL") );
        return;
    }

    m_pPet->m_sPetSkinPackState.Init();

    m_pPet->m_sPetSkinPackState.bUsePetSkinPack = pNetMsg->sPetSkinPackData.bUsePetSkinPack;
    m_pPet->m_sPetSkinPackState.petSkinMobID	  = pNetMsg->sPetSkinPackData.sMobID;
    m_pPet->m_sPetSkinPackState.fPetScale		  = pNetMsg->sPetSkinPackData.fScale;

    if( pNetMsg->emFB == EMPET_PETSKINPACKOPEN_FB_OK )
    {
        PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMINVEN_PETSKINPACK_FB_OK") );				
    }
    if( pNetMsg->emFB == EMPET_PETSKINPACKOPEN_FB_END )
    {
        PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMINVEN_PETSKINPACK_FB_END") );
    }

    PetSkinPackApplyEffect();
}

void GLGaeaClient::MsgPetReqUnUseCardFb(NET_MSG_GENERIC* pMsg)
{
    if ( !m_pPet || !m_pCharacter || !pMsg || pMsg->Size() != sizeof(GLMSG::SNETPET_REQ_UNUSEPETCARD_FB) ) return;
    const auto* pNetMsg = static_cast<const GLMSG::SNETPET_REQ_UNUSEPETCARD_FB*>(pMsg);
    if ( m_pPet->IsVALID() && m_pPet->m_dwGUID != pNetMsg->dwGUID ) return;

    // 맵 이동중에 팻이 사라져야 하는 경우
    if ( pNetMsg->bMoveMap ) m_pCharacter->m_bIsPetActive = TRUE;

    for ( WORD i=0; i<MAX_PETSKILLSLOT; ++i )
    {
        m_pCharacter->m_sPETSKILLFACT[i].RESET ();

        if ( m_pPet->m_sActiveSkillID[i] == NATIVEID_NULL() ) continue;

        FACTEFF::DeleteSkillFactEffect ( STARGETID(CROW_PC,m_pCharacter->GetGaeaID(),m_pCharacter->GetPosition() ), m_pCharacter->GetSkinChar (), m_pPet->m_sActiveSkillID[i] );
    }

    const bool hadPet = m_pPet->IsVALID();
    const std::string strPetName = hadPet ? m_pPet->GetName() : "";
    m_pPet->Delete();
    if ( hadPet )
        PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,
            sc::string::format(ID2GAMEINTEXT("EMPET_UNUSECARD_FB_OK"), strPetName));
}

void GLGaeaClient::MsgPetReqGiveFoodFb(NET_MSG_GENERIC* pMsg)
{
    if(!pMsg||pMsg->Size()!=sizeof(GLMSG::SNETPET_REQ_GIVEFOOD_FB))return;
    GLMSG::SNETPET_REQ_GIVEFOOD_FB* pNetMsg = static_cast<GLMSG::SNETPET_REQ_GIVEFOOD_FB*>(pMsg);
    const bool success=pNetMsg->emFB==EMPET_REQ_GIVEFOOD_FB_OK;
    if(success&&(pNetMsg->nFull<0||pNetMsg->nFull>MAX_PET_SATIATION))return;
    gsautohunt::Runtime::Get().FoodReply(pNetMsg->dwPetID,pNetMsg->sNativeID.dwID,success);
    // Apply authoritative hunger once, including a full-pet rejection. Never
    // re-apply the food effect just because a duplicate reply arrived.
    if(pNetMsg->dwPetID&&pNetMsg->nFull>=0&&pNetMsg->nFull<=MAX_PET_SATIATION){
        if(m_pPet->IsVALID()&&m_pPet->DbNum()==pNetMsg->dwPetID)m_pPet->m_nFull=pNetMsg->nFull;
        PETCARDINFO_MAP_ITER cached=m_pCharacter->m_mapPETCardInfo.find(pNetMsg->dwPetID);
        if(cached!=m_pCharacter->m_mapPETCardInfo.end())cached->second.m_nFull=pNetMsg->nFull;
    }
    if(!success)return;
    SITEM* pItem = GLogicData::GetInstance().GetItem ( pNetMsg->sNativeID );
    if ( pItem )
    {
        if (m_pGlobalStage->IsEmulator())
        {					
            PrintMsgText(
                NS_UITEXTCOLOR::PALEGREEN,
                sc::string::format(
                ID2GAMEINTEXT("EMPET_REQ_GIVEFOOD_FB_OK"),
                m_pPet->GetName(),
                pItem->GetName(),
                pItem->sDrugOp.dwCureVolume));
            return;
        }

        PETCARDINFO_MAP_ITER iter = m_pCharacter->m_mapPETCardInfo.find( pNetMsg->dwPetID );
        if ( iter!=m_pCharacter->m_mapPETCardInfo.end() )
        {
            SPETCARDINFO& sPet = (*iter).second;
            // 팻카드의 정보 갱신
            // Hunger was already applied from the bounded authoritative reply above.

            PrintMsgText(
                NS_UITEXTCOLOR::PALEGREEN,
                sc::string::format(
                ID2GAMEINTEXT("EMPET_REQ_GIVEFOOD_FB_OK"),
                sPet.m_szName,
                pItem->GetName(),
                pItem->sDrugOp.dwCureVolume));

			//GLWidgetScript::GetInstance().LuaCallFunc< void >(
			//	NSWIDGET_SCRIPT::g_strFunc_Pet_UpdateUI );
        }
    }
}

void GLGaeaClient::MsgPetReqPetChardInfoFb(NET_MSG_GENERIC* pMsg)
{
    GLMSG::SNETPET_REQ_PETCARDINFO_FB* pNetMsg = ( GLMSG::SNETPET_REQ_PETCARDINFO_FB* ) pMsg;

    // DB에 없으면 그냥 초기값으로 넘어오는 경우가 있으므로 체크해준다.
    if ( pNetMsg->emTYPE == PETTYPE_NONE )
        return;

    SPETCARDINFO sPetCardInfo;
    sPetCardInfo.m_emTYPE        = pNetMsg->emTYPE;
    sPetCardInfo.m_nFull         = pNetMsg->nFull;
    sPetCardInfo.m_wMaxSkillSlot = pNetMsg->wMaxSkillSlot;
    StringCchCopy ( sPetCardInfo.m_szName, PETNAMESIZE+1, pNetMsg->szName );

    for ( WORD i = 0; i < pNetMsg->wSkillNum; ++i )
    {
        PETSKILL sPetSkill = pNetMsg->Skills[i];
        sPetCardInfo.m_ExpSkills.insert ( std::make_pair(sPetSkill.sNativeID.dwID,sPetSkill) );
    }

    for ( WORD i = 0; i < ACCETYPESIZE; ++i )
    {
        sPetCardInfo.m_PutOnItems[i] = pNetMsg->PutOnItems[i];
    }

    for ( WORD i = 0; i < MAX_PETSKILLSLOT; ++i )
    {
        sPetCardInfo.m_sActiveSkillID[i] = pNetMsg->sActiveSkillID[i];
    }

    if ( !pNetMsg->bTrade )
    {
        PETCARDINFO_MAP_ITER iter = m_pCharacter->m_mapPETCardInfo.find ( pNetMsg->dwPetID );
        if ( iter != m_pCharacter->m_mapPETCardInfo.end() )
            m_pCharacter->m_mapPETCardInfo.erase ( iter );

        m_pCharacter->m_mapPETCardInfo.insert ( std::make_pair(pNetMsg->dwPetID, sPetCardInfo) );
    }
    else
    {
        m_pCharacter->m_mapPETCardInfoTemp.insert ( std::make_pair(pNetMsg->dwPetID, sPetCardInfo) );
    }
}

void GLGaeaClient::MsgPetReqPetRevivedInfoFb(NET_MSG_GENERIC* pMsg)
{
    GLMSG::SNETPET_REQ_PETREVIVEINFO_FB* pNetMsg = ( GLMSG::SNETPET_REQ_PETREVIVEINFO_FB* ) pMsg;
    m_pCharacter->m_mapPETReviveInfo.clear();
    for ( WORD i = 0; i < pNetMsg->wPetReviveNum; ++i )
    {
        m_pCharacter->m_mapPETReviveInfo.insert ( 
            std::make_pair(pNetMsg->arryPetReviveInfo[i].m_PetDbNum, pNetMsg->arryPetReviveInfo[i] ) );
    }
}

void GLGaeaClient::MsgPetReqReviveFb(NET_MSG_GENERIC* pMsg)
{
    GLMSG::SNETPET_REQ_REVIVE_FB* pNetMsg = ( GLMSG::SNETPET_REQ_REVIVE_FB* ) pMsg;

    sc::MGUID sTargetGuid = m_pCharacter->m_sPetRevivePendingGuid;
    m_pCharacter->m_sPetRevivePendingGuid.Reset();
    PETREVIVEINFO sPetRevInfo;
    PETREVIVEINFO_MAP_ITER iter = m_pCharacter->m_mapPETReviveInfo.find ( pNetMsg->dwPetID );
    if ( iter != m_pCharacter->m_mapPETReviveInfo.end() )
        sPetRevInfo = (*iter).second;
    else
        return;

    CString strText;
    switch ( pNetMsg->emFB )
    {
    case EMPET_REQ_REVIVE_FB_OK:
        {					
            PrintMsgText(
                NS_UITEXTCOLOR::PALEGREEN,
                sc::string::format(
                ID2GAMEINTEXT("EMPET_REQ_REVIVE_FB_OK"),
                sPetRevInfo.szPetName));

            SINVENITEM* pINVENITEM = sTargetGuid != sc::MGUID() ?
                m_pCharacter->m_cInventory.FindItemByGenNumber(sTargetGuid) : NULL;
            const SITEM* pCardItem = pINVENITEM ? GLogicData::GetInstance().GetItem(pINVENITEM->sItemCustom.GetNativeID()) : NULL;
            if (pCardItem && pCardItem->sBasicOp.emItemType == ITEM_PET_CARD &&
                pCardItem->sPet.emPetType == sPetRevInfo.emType &&
                pINVENITEM->sItemCustom.PetDbNum() == 0)
                pINVENITEM->sItemCustom.PetDbNumSet(sPetRevInfo.m_PetDbNum);

            m_pCharacter->m_mapPETReviveInfo.erase ( iter );

        }
        break;
    case EMPET_REQ_REVIVE_FB_FAIL:				
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE,
            sc::string::format(
            ID2GAMEINTEXT("EMPET_REQ_REVIVE_FB_FAIL"),
            sPetRevInfo.szPetName));
        break;
    case EMPET_REQ_REVIVE_FB_DBFAIL:				
        PrintMsgText(
            NS_UITEXTCOLOR::NEGATIVE,
            sc::string::format(
            ID2GAMEINTEXT("EMPET_REQ_REVIVE_FB_DBFAIL"),
            sPetRevInfo.szPetName));
        break;
    }
}

void GLGaeaClient::MsgPetNotEnoughInven(NET_MSG_GENERIC* pMsg)
{
    PrintConsoleTextDlg( ID2GAMEINTEXT("EMPET_NOTENOUGHINVEN") );
}

void GLGaeaClient::MsgCreateAnyPet(NET_MSG_GENERIC* pMsg)
{
    if ( !m_pLandMClient || !pMsg || pMsg->Size() != sizeof(GLMSG::SNETPET_CREATE_ANYPET) ) return;
    GLMSG::SNETPET_CREATE_ANYPET* pNetMsg = ( GLMSG::SNETPET_CREATE_ANYPET* ) pMsg;
    SDROPPET& sDropPet = pNetMsg->Data;
   
	if ( m_pLandMClient->CreateAnyPet ( &sDropPet ) != TRUE )
	{
		CDebugSet::ToListView ( "sDropCrow.sMapID != m_pLandMClient->GetMapID()" );
	}
}


void GLGaeaClient::MsgPetDropPet(NET_MSG_GENERIC* pMsg)
{
    if ( !m_pLandMClient || !pMsg || pMsg->Size() != sizeof(GLMSG::SNETPET_DROP_PET) ) return;
    GLMSG::SNETPET_DROP_PET* pNetMsg = ( GLMSG::SNETPET_DROP_PET* ) pMsg;
    SDROPPET& sDropPet = pNetMsg->Data;

	if ( m_pLandMClient->DropPet ( &sDropPet ) != TRUE )
    {
        CDebugSet::ToListView ( "sDropCrow.sMapID != m_pLandMClient->GetMapID()" );
    }
}

void GLGaeaClient::ReqPetSkin( DWORD dwItemID, WORD wPosX, WORD wPosY, WORD wHoldPosX, WORD wHoldPosY )
{
	GLMSG::SNETPET_SKINPACKOPEN NetMsg( wPosX, wPosY, SNATIVEID( dwItemID ) );
	NetMsg.wHoldPosX = wHoldPosX;
	NetMsg.wHoldPosY = wHoldPosY;
	NETSENDTOFIELD( &NetMsg );
}