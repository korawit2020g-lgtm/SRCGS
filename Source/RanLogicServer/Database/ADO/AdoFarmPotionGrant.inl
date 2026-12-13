// Included once by AdoManagerGameCharSave.cpp, after AdoFarmAccounts.inl.
// Read-only and lease-bound. Missing ledger, malformed metadata, missing item,
// expired/replaced lease, and database errors never enable unlimited use.
int db::AdoManager::GsFarmReadPotionGrant(const gsaifarm::Transaction& tx,gsaifarm::PotionGrant& grant) {
    using namespace gsaifarm;
    grant=PotionGrant();
    if(!FarmTokenValid(tx.token) || !tx.ownerCharacter || tx.ownerCharacter>0x7FFFFFFFUL ||
       !tx.user || tx.user>0x7FFFFFFFUL || !tx.character || tx.character>0x7FFFFFFFUL)return BadRequest;
    sc::db::AdoExt ado(m_GameDBConnString);
    APPEND_IPARAM_INT(ado,"@User",tx.user);
    APPEND_IPARAM_INT(ado,"@Character",tx.character);
    APPEND_IPARAM_INT(ado,"@Owner",tx.ownerCharacter);
    APPEND_IPARAM_VARCHAR(ado,"@Token",tx.token.c_str(),36);
    const char* query=
        "SELECT CASE WHEN g.ChaNum IS NULL THEN 0 ELSE 1 END AS HasGrant, "
        "COALESCE(CONVERT(varchar(36),g.ItemUUID),'') AS UuidText, "
        "CASE WHEN g.ChaNum IS NULL THEN CAST(0 AS bigint) ELSE "
        " CAST(DATEDIFF(day,'19700101',g.IssuedUtc) AS bigint)*86400 + "
        " DATEDIFF(second,DATEADD(day,DATEDIFF(day,'19700101',g.IssuedUtc),'19700101'),g.IssuedUtc) END AS IssuedSeconds, "
        "CASE WHEN g.ChaNum IS NULL THEN CAST(0 AS bigint) ELSE "
        " CAST(DATEDIFF(day,'19700101',g.ExpiresUtc) AS bigint)*86400 + "
        " DATEDIFF(second,DATEADD(day,DATEDIFF(day,'19700101',g.ExpiresUtc),'19700101'),g.ExpiresUtc) END AS ExpiresSeconds, "
        "(SELECT COUNT(*) FROM dbo.Item i WHERE i.ItemUUID=g.ItemUUID) AS UuidRows, "
        "(SELECT COUNT(*) FROM dbo.Item i WHERE i.ItemUUID=g.ItemUUID "
        " AND i.ChaNum=p.ChaNum AND i.InvenType=2 AND i.ItemMID=111 AND i.ItemSID=12 AND i.ItemRemain>0) AS ExactRows "
        "FROM dbo.GSFarmAccounts p LEFT JOIN dbo.GSFarmPotionGrant g ON g.ChaNum=p.ChaNum AND g.UserNum=p.UserNum "
        "WHERE p.UserNum=? AND p.ChaNum=? AND p.LeaseOwnerCha=? AND p.LeaseToken=CONVERT(uniqueidentifier,?) "
        "AND p.Enabled=1 AND p.LeaseUntil>GETUTCDATE()";
    if(!ado.Execute4Cmd(query,adCmdText))return DatabaseError;
    if(ado.GetEOF())return LeaseLost;
    int found=-1,uuidRows=-1,exactRows=-1;
    __int64 issued=0,expires=0;std::string uuid;
    if(!ado.GetCollect("HasGrant",found) || !ado.GetCollect("UuidText",uuid) ||
       !ado.GetCollect("IssuedSeconds",issued) || !ado.GetCollect("ExpiresSeconds",expires) ||
       !ado.GetCollect("UuidRows",uuidRows) || !ado.GetCollect("ExactRows",exactRows))return DatabaseError;
    // AdoExt::GetCollect can report success after a conversion exception, so
    // validate every output even on the no-grant row before accepting it.
    if(found==0)return uuid.empty() && issued==0 && expires==0 && uuidRows==0 && exactRows==0 ? DbOK : DatabaseError;
    if(found!=1 || !FarmTokenValid(uuid) || uuid=="00000000-0000-0000-0000-000000000000" ||
       issued<=0 || expires-issued!=604800 || uuidRows!=1 || exactRows!=1)return DatabaseError;
    grant.found=true;grant.itemUuid=uuid;grant.issuedUtc=issued;grant.expiresUtc=expires;
    return DbOK;
}
