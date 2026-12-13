#include "stdafx.h"
#include "ADOManager.h"

namespace
{
    int ReadMutationResult(CjADO& Ado, CString& ErrorMessage)
    {
        int result = 0;
        ErrorMessage.Empty();

        if (Ado.GetRecordSet() == NULL || Ado.GetEOF())
        {
            ErrorMessage = _T("The database did not return a result.");
            return DB_ERROR;
        }

        if (!Ado.GetCollect(_T("Result"), result))
        {
            ErrorMessage = _T("Unable to read the database result.");
            return DB_ERROR;
        }

        Ado.GetCollect(_T("ErrorMessage"), ErrorMessage);
        return result == 1 ? DB_OK : DB_ERROR;
    }
}

int CADOManager::ItemShopSelect(std::vector<GM_ITEMSHOP_ROW>& Rows)
{
    Rows.clear();
    if (m_csShopDBConnString.IsEmpty())
        return DB_ERROR;

    CjADO Ado(m_csShopDBConnString);
    CString query(
        _T("SET NOCOUNT ON; ")
        _T("SELECT ItemMain, ItemSub, ItemPrice, ")
        _T("ISNULL(ItemCurrency, 1) AS ItemCurrency, ItemSell ")
        _T("FROM dbo.PointShop ORDER BY ItemMain, ItemSub;"));

    if (!Ado.Execute4Cmd(query) || Ado.GetRecordSet() == NULL)
        return DB_ERROR;

    if (Ado.GetEOF())
        return DB_OK;

    do
    {
        GM_ITEMSHOP_ROW row;
        if (!Ado.GetCollect(_T("ItemMain"), row.ItemMain) ||
            !Ado.GetCollect(_T("ItemSub"), row.ItemSub) ||
            !Ado.GetCollect(_T("ItemPrice"), row.ItemPrice) ||
            !Ado.GetCollect(_T("ItemCurrency"), row.ItemCurrency) ||
            !Ado.GetCollect(_T("ItemSell"), row.ItemSell))
        {
            Rows.clear();
            return DB_ERROR;
        }
        Rows.push_back(row);
    }
    while (Ado.Next());

    return DB_OK;
}

int CADOManager::ItemShopUpsert(
    int ItemMain, int ItemSub, int ItemPrice, int ItemCurrency, int ItemSell,
    CString& ErrorMessage)
{
    if (m_csShopDBConnString.IsEmpty())
    {
        ErrorMessage = _T("RanShop connection is not configured.");
        return DB_ERROR;
    }

    CString query;
    query.Format(
        _T("SET NOCOUNT ON; SET XACT_ABORT ON; ")
        _T("BEGIN TRY BEGIN TRAN; ")
        _T("IF (SELECT COUNT(*) FROM dbo.PointShop WHERE ItemMain=%d AND ItemSub=%d) > 1 ")
        _T("RAISERROR('Duplicate MID/SID rows exist in dbo.PointShop.',16,1); ")
        _T("UPDATE dbo.PointShop SET ItemPrice=%d, ItemCurrency=%d, ItemSell=%d ")
        _T("WHERE ItemMain=%d AND ItemSub=%d; ")
        _T("IF @@ROWCOUNT=0 INSERT INTO dbo.PointShop ")
        _T("(ItemMain,ItemSub,ItemPrice,ItemSell,ItemCurrency) VALUES (%d,%d,%d,%d,%d); ")
        _T("COMMIT TRAN; SELECT 1 AS Result, CAST('' AS varchar(4000)) AS ErrorMessage; END TRY ")
        _T("BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK TRAN; ")
        _T("SELECT 0 AS Result, ERROR_MESSAGE() AS ErrorMessage; END CATCH;"),
        ItemMain, ItemSub,
        ItemPrice, ItemCurrency, ItemSell, ItemMain, ItemSub,
        ItemMain, ItemSub, ItemPrice, ItemSell, ItemCurrency);

    CjADO Ado(m_csShopDBConnString);
    if (!Ado.Execute4Cmd(query))
    {
        ErrorMessage = _T("Database command failed.");
        return DB_ERROR;
    }
    return ReadMutationResult(Ado, ErrorMessage);
}

int CADOManager::ItemShopSetSell(
    int ItemMain, int ItemSub, int ItemSell, CString& ErrorMessage)
{
    if (m_csShopDBConnString.IsEmpty())
    {
        ErrorMessage = _T("RanShop connection is not configured.");
        return DB_ERROR;
    }

    CString query;
    query.Format(
        _T("SET NOCOUNT ON; SET XACT_ABORT ON; ")
        _T("BEGIN TRY BEGIN TRAN; UPDATE dbo.PointShop SET ItemSell=%d ")
        _T("WHERE ItemMain=%d AND ItemSub=%d; ")
        _T("IF @@ROWCOUNT<>1 RAISERROR('The selected PointShop row was not found or is duplicated.',16,1); ")
        _T("COMMIT TRAN; SELECT 1 AS Result, CAST('' AS varchar(4000)) AS ErrorMessage; END TRY ")
        _T("BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK TRAN; ")
        _T("SELECT 0 AS Result, ERROR_MESSAGE() AS ErrorMessage; END CATCH;"),
        ItemSell, ItemMain, ItemSub);

    CjADO Ado(m_csShopDBConnString);
    if (!Ado.Execute4Cmd(query))
    {
        ErrorMessage = _T("Database command failed.");
        return DB_ERROR;
    }
    return ReadMutationResult(Ado, ErrorMessage);
}
