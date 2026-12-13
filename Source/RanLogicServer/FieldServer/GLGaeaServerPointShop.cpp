#include "../pch.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "../../SigmaCore/String/StringFormat.h"

#include "../../RanLogic/Item/GLItemMan.h"
#include "../../RanLogic/GLogicDataMan.h"
#include "../../RanLogic/Msg/CharacterMsg.h"
#include "../../RanLogic/Msg/PointShopMsg.h"

#include "../Util/GLItemLimit.h"
#include "../PointShop/PointShopField.h"
#include "./GLGaeaServer.h"
#include "../FeatureSet1/GiftField.inc"
#include "../FeatureSet1/BossField.inc"

// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

void GLGaeaServer::PointShopClear(__time64_t UpdateTime)
{
    m_pPointShop->Clear();
    m_pPointShop->SetUpdateDate(UpdateTime);

#ifndef _RELEASE
    sc::writeLogInfo(
        sc::string::format(
            "PointShopClear %1%", UpdateTime));
#endif
}

void GLGaeaServer::PointShopDataEnd()
{
    sc::writeLogInfo(
		sc::string::format("PointShopDataEnd Item Size %1%", m_pPointShop->Size()));
}

void GLGaeaServer::PointShopDataInsert(const pointshop::SellItem& Item)
{
    const SITEM* pItem = GLogicData::GetInstance().GetItem(Item.ItemId());
    if (!pItem)
    {
        sc::writeLogInfo(
            sc::string::format(
                "PointShopDataInsert Item not exist. item data (%1%/%2%)",
                Item.ItemId().Mid(),
                Item.ItemId().Sid()));
    }
    else
    {
        m_pPointShop->Insert(Item);
    }

#ifndef _RELEASE
	/*
    sc::writeLogInfo(
        sc::string::format(
            "PointShopDataInsert %1% %2% %3%",
            Item.ItemId().Mid(),
            Item.ItemId().Sid(),
            Item.Price()));
	*/
#endif
}

void GLGaeaServer::SetCharPointShopPoint(DWORD ChaDbNum, const CHARACTER_POINT& Point)
{
    GLChar* pChar = GetCharByDbNum(ChaDbNum);
    if (pChar)
        pChar->PointShopPointSet(Point);
}

BOOL GLGaeaServer::MsgPointShopGmCharPointAddCF(DWORD dwClientID, DWORD dwGaeaID, NET_MSG_GENERIC* pMsg)
{
    GLChar* pChar = GetChar(dwGaeaID);
    if (!pChar)
        return FALSE;

    if (pChar->UserLevel() < USER_GM3)
        return FALSE;

    NET_GM_CHAR_POINT_ADD_CF* pPacket = (NET_GM_CHAR_POINT_ADD_CF*) pMsg;
    __int64 AddPoint = pPacket->AddPoint();
    if (AddPoint <= 0)
        return FALSE;

    pChar->PointShopPointAdd(0, AddPoint, 0, pointshop::GM_COMMAND);
    return TRUE;
}

//! Client->Field:PointShop 아이템 구매 요청
BOOL GLGaeaServer::MsgPointShopBuyItemCF( DWORD dwClientID, DWORD dwGaeaID, NET_MSG_GENERIC* pMsg )
{
    GLChar* pChar=GetChar(dwGaeaID);
    if(!pChar || !pMsg || pMsg->Size()!=sizeof(pointshop::NET_PS_BUY_ITEM_CF))return FALSE;
    // Fail closed: the legacy route grants inventory before an asynchronous debit.
    // Updated clients must use the authorized, versioned ItemBank basket route.
    pointshop::NET_PS_BUY_ITEM_CF* packet=static_cast<pointshop::NET_PS_BUY_ITEM_CF*>(pMsg);
    pointshop::NET_PS_BUY_ITEM_FC reply(packet->ItemId());
    reply.ResultSet(pointshop::BR_NOT_SELL_ITEM);
    SENDTOCLIENT(dwClientID,&reply);return FALSE;
}

bool GLGaeaServer::NewItemMake( SITEMCUSTOM& NewItem, const SNATIVEID& ItemId, EMITEMGEN GenType )
{
    m_ItemMakeLock.lockOn();
    const SITEM* pItemData = GLogicData::GetInstance().GetItem( ItemId );
    if ( !pItemData )
    {
        m_ItemMakeLock.lockOff();
        return false;
    }
    
    CTime Time( CTime::GetCurrentTime() );

	// 불필요하게 복사하지 않도록 수정함
	NewItem.Initialize( ItemId );
	NewItem.BornTimeSet( Time.GetTime() );
	NewItem.TurnNumSet( pItemData->GETAPPLYNUM() );
	NewItem.GenTypeSet( GenType );
	// NewItem.ChannelNumSet( static_cast< BYTE >( m_nServerChannel ) );
	// NewItem.FieldNumSet( static_cast< BYTE >( m_dwFieldSvrID ) );
	sc::SeqUniqueGUID::Instance()->getGUID( NewItem.guid );
    
    m_ItemMakeLock.lockOff();
    return true;
}

//! Client->Feild:PointShop 카드 충전
BOOL GLGaeaServer::MsgPointShopPointCardCF(DWORD dwClientID, DWORD dwGaeaID, NET_MSG_GENERIC* pMsg)
{
    GLChar* pChar = GetChar(dwGaeaID);
    if (!pChar || !pMsg || pMsg->Size()!=sizeof(pointshop::NET_PS_POINT_CARD_CF))
        return FALSE;

    // Point Card 점검
    pointshop::NET_PS_POINT_CARD_CF* pPacket = (pointshop::NET_PS_POINT_CARD_CF*) pMsg;
    const SINVENITEM* pInvenItem = pChar->InvenGetItem( pPacket->PosX(), pPacket->PosY() );
    if (!pInvenItem)
        return FALSE;
    
    const SITEM* pItemData = GLogicData::GetInstance().GetItem(pInvenItem->GetNativeID());
    if (!pItemData)
        return FALSE;

    EMITEM_TYPE ItemType = pItemData->BasicType();
    if (ItemType != ITEM_POINT_CARD_REFUND && ItemType != ITEM_POINT_CARD_NOT_REFUND)
        return FALSE;

	// Note : 레벨 조건 확인
	//
	if ( !pChar->SIMPLE_CHECK_ITEM( pInvenItem->sItemCustom ) )
	{
		return FALSE;
	}
	// Inventory deletion destroys pInvenItem; keep the original card for the log.
	const SITEMCUSTOM consumedCard = pInvenItem->sItemCustom;
	const WORD consumedTurns = pInvenItem->TurnNum();

	// 아이템 삭제 먼저 한다.
	if ( false == pChar->InvenDeleteItem( pPacket->PosX(), pPacket->PosY(), true, FALSE, 1, true ) )
	{
		return FALSE;
	}

    // Point 충전
    DWORD PointCharge = pItemData->GetPointCharge();
    if (ItemType == ITEM_POINT_CARD_REFUND)
        pChar->PointShopPointAdd(PointCharge, 0, 0, pointshop::POINT_CARD);

    if (ItemType == ITEM_POINT_CARD_NOT_REFUND)
        pChar->PointShopPointAdd(0, PointCharge, 0, pointshop::POINT_CARD);    
    
    // 아이템 삭제 로그
	// 통계 및 로그 수정
    m_pItemLimit->LogItemExchange(
        consumedCard,
        gamelog::ID_CHAR, pChar->CharDbNum(),
        gamelog::ID_CHAR, 0,
        ITEM_ROUTE_DELETE, consumedTurns, 
		( pChar == NULL ) ? MapID( SNATIVEID( false ), SNATIVEID( false ) ) : pChar->GetCurrentMap(), LOG_ITEM_DEL_POINT_CARD, 
		false);

    // 클라이언트에 Point 충전량 알림
    NET_CHAR_POINT_ADD_FC MsgFC(PointCharge);
    SENDTOCLIENT(dwClientID, &MsgFC);
    
    return TRUE;
}

void GLGaeaServer::ReloadLogItem()
{
    if (m_pItemLimit)
        m_pItemLimit->ReadLogItem();
}
