#include "../../pch.h"
#include "../../../SigmaCore/String/StringUtil.h"
#include "./OdbcStmt.h"
#include "./s_COdbcManager.h"

// ----------------------------------------------------------------------------
#include "../../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------
int COdbcManager::GetPurchaseItem(const CString& strUID, std::vector<SHOPPURCHASE> &v)
{
    std::tr1::shared_ptr<db::ODBC_STMT> spConn = m_pShopDB->GetConnection();
	if (!spConn)
        return sc::db::DB_ERROR;    

	std::string strSafeUID(strUID.GetString());

	const std::string QueryStr("SELECT Purkey, ItemMain, ItemSub, PurPrice FROM dbo.viewShopPurchase WHERE UserUID=? AND PurFlag=0");
	SQLHSTMT hStmt = spConn->hStmt;
	::SQLFreeStmt(hStmt, SQL_CLOSE);
	::SQLFreeStmt(hStmt, SQL_RESET_PARAMS);

	SQLRETURN sReturn = ::SQLPrepare(hStmt, (SQLCHAR*) QueryStr.c_str(), SQL_NTS);
	if (!SQL_SUCCEEDED(sReturn))
	{
		Print(QueryStr);
		Print(GetErrorString(hStmt));
		::SQLFreeStmt(hStmt, SQL_CLOSE);
		::SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
		return sc::db::DB_ERROR;
	}

	SQLLEN cbUserUID = SQL_NTS;
	SQLULEN colSize = static_cast<SQLULEN>(strSafeUID.size() > 0 ? strSafeUID.size() : 1);
	sReturn = ::SQLBindParameter(
		hStmt,
		1,
		SQL_PARAM_INPUT,
		SQL_C_CHAR,
		SQL_VARCHAR,
		colSize,
		0,
		const_cast<char*>(strSafeUID.c_str()),
		static_cast<SQLLEN>(strSafeUID.size() + 1),
		&cbUserUID);
	if (!SQL_SUCCEEDED(sReturn))
	{
		Print(QueryStr);
		Print(GetErrorString(hStmt));
		::SQLFreeStmt(hStmt, SQL_CLOSE);
		::SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
		return sc::db::DB_ERROR;
	}

	SQLCHAR    szPurKey[PURKEY_LENGTH+1] = {0}; SQLLEN cbPurKey = SQL_NTS;
    SQLINTEGER nItemMain = 0; SQLLEN cbItemMain = SQL_NTS;
    SQLINTEGER nItemSub  = 0; SQLLEN cbItemSub  = SQL_NTS;
    SQLINTEGER ItemPrice = 0; SQLLEN cbItemPrice = SQL_NTS;

    sReturn = ::SQLExecute(hStmt);
	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(QueryStr);		
		Print(GetErrorString(hStmt));
		::SQLFreeStmt(hStmt, SQL_CLOSE);
		::SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
        return sc::db::DB_ERROR;
	}

    while (true)
	{
		sReturn = ::SQLFetch(hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
            Print(QueryStr);		
			Print(GetErrorString(hStmt));
			::SQLFreeStmt(hStmt, SQL_CLOSE);
			::SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
            return sc::db::DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{   
            ::SQLGetData(hStmt, 1, SQL_C_CHAR, szPurKey,   PURKEY_LENGTH+1, &cbPurKey);
            ::SQLGetData(hStmt, 2, SQL_C_LONG, &nItemMain, 0, &cbItemMain);
            ::SQLGetData(hStmt, 3, SQL_C_LONG, &nItemSub,  0, &cbItemSub);
            ::SQLGetData(hStmt, 4, SQL_C_LONG, &ItemPrice, 0, &cbItemPrice);

            SHOPPURCHASE sTemp;
            if (cbPurKey != 0 && cbPurKey != -1)
            {
                szPurKey[PURKEY_LENGTH] = 0;
                sTemp.strPurKey = (char*) szPurKey;
            }
            sTemp.wItemMain = static_cast<WORD> (nItemMain);
            sTemp.wItemSub  = static_cast<WORD> (nItemSub);
            sTemp.m_Price = ItemPrice;
            v.push_back(sTemp);
		}
		else
		{
			break;
		}
	}
	::SQLFreeStmt(hStmt, SQL_CLOSE);
	::SQLFreeStmt(hStmt, SQL_RESET_PARAMS);
    return sc::db::DB_OK;
}

int COdbcManager::SetPurchaseItem(const CString& strPurKey, int nFlag)
{
    sc::writeLogError("COdbcManager::SetPurchaseItem. Use ADO");
    return sc::db::DB_ERROR;
/*
	TCHAR szTemp[256] = {0};
	_snprintf(szTemp, 256, "{call sp_purchase_change_state('%s',%d,?)}", strPurKey.GetString(), nFlag);
	return m_pShopDB->ExecuteSpInt(szTemp);
*/
}