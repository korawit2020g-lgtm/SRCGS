#pragma once

#include "../../../EngineLib/GUInterface/UIGroup.h"
#include "../../../EngineLib/G-Logic/TypeDefine.h"

class GLGaeaClient;
class CInnerInterface;

class CBasicLineBoxSmart;
class CItemImage;
class CBasicTextBox;
class CBasicTextButton;

class CPointShopNode : public CUIGroup
{
private:
    enum
    {
        POINT_SHOP_BACK = NO_ID + 1,
        POINT_SHOP_IMAGE = NO_ID + 2,
        POINT_SHOP_BUY = NO_ID + 3,
        POINT_SHOP_SEND = NO_ID + 4,
    };

public:
    enum ACTION { ACTION_NONE, ACTION_BUY, ACTION_SEND };
    enum { NODE_WIDTH = 594, NODE_HEIGHT = 38 };

    CPointShopNode(GLGaeaClient* pGaeaClient, CInnerInterface* pInterface, EngineDeviceMan* pEngineDevice);
    virtual	~CPointShopNode();

protected:
    GLGaeaClient* m_pGaeaClient;
    CInnerInterface* m_pInterface;

private:
    CBasicLineBoxSmart* m_pBack;
    CUIControl* m_pRowFill;
    CUIControl* m_pRowRule;
    CUIControl* m_pCurrencyFill;
    CBasicTextBox* m_pCurrencyText;
    CItemImage* m_pImage;
    CBasicTextBox* m_pName;
    CBasicTextBox* m_pPrice;
    CBasicTextButton* m_pBuy;
    CBasicTextButton* m_pSend;
    ACTION m_Action;
    int m_nRowIndex;

private:
    SNATIVEID m_sID;
    std::string m_Name;
    __int64 m_Price;
	WORD m_Currency;

public:
    void CreateSubControl ();

    void SetRowIndex( int idx );
    void SetItem( SNATIVEID _sID, std::string _strName, __int64 _Price, WORD _Currency );
    void ResetItem();
    void SetActionsEnabled(bool enabled);
    ACTION GetAction() const { return m_Action; }

    SNATIVEID GetItemID() { return m_sID; }
    std::string GetItemName() { return m_Name; }
    __int64 GetItemPrice() { return m_Price; }
	WORD GetItemCurrency() { return m_Currency; }

public:
    virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
    virtual	void TranslateUIMessage( UIGUID ControlID, DWORD dwMsg );
};
