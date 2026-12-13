// Included once by AdoManagerGameCharSave.cpp, after its native namespace closes.
namespace gsfeature {
inline std::string RebirthLogText(std::string text) {
    if(text.size()>2048) text.resize(2048);
    for(size_t i=0;i<text.size();++i)
        if(static_cast<unsigned char>(text[i])<32 || text[i]==127) text[i]=' ';
    return text;
}
inline std::string RebirthOutputText(sc::db::AdoExt& ado,const char* name) {
    _variant_t value;
    if(!ado.GetParam(name,value) || value.vt==VT_NULL || value.vt==VT_EMPTY) return "unavailable";
    try { value.ChangeType(VT_BSTR); return RebirthLogText(static_cast<const char*>(_bstr_t(value.bstrVal))); }
    catch(...) { return "unavailable"; }
}
}
int db::AdoManager::RebirthRevision(DWORD cha) {
    sc::db::AdoExt ado(m_GameDBConnString);
    int count=-1;
    if(!ado.Execute(sc::string::format("SELECT ChaRebornNum FROM dbo.ChaInfo WHERE ChaNum=%1%",cha)) ||
       !ado.GetCollect("ChaRebornNum",count)) return -1;
    return count;
}
int db::AdoManager::CommitRebirth(const SCHARDATA2* character,const SINVENITEM* item,
    WORD maxLevel,WORD resetLevel) {
    if(!character || !item || character->m_wLevel!=maxLevel || character->m_wRebornNum>=gsfeature::REBIRTH_LIMIT) {
        sc::writeLogError("[GS_REBIRTH] stage=native_precheck result=rejected"); return -1;
    }
    gsfeature::RebirthSaveGuard guard(character->m_CharDbNum);
    const std::string guid=sc::string::uuidToString(item->sItemCustom.GetGuid());
    const bool extreme=(character->m_emClass & (GLCC_EXTREME_M|GLCC_EXTREME_W))!=0;
    sc::db::AdoExt ado(m_GameDBConnString);
    APPEND_RPARAM_INT(ado);
    APPEND_IPARAM_INT(ado,"@ChaNum",character->m_CharDbNum);
    APPEND_IPARAM_INT(ado,"@RoundNum",character->m_wRebornNum);
    APPEND_IPARAM_INT(ado,"@MaxLevel",maxLevel);
    APPEND_IPARAM_INT(ado,"@ResetLevel",resetLevel);
    APPEND_IPARAM_VARCHAR(ado,"@ItemUUID",guid.c_str(),static_cast<long>(guid.size()));
    APPEND_IPARAM_INT(ado,"@PosX",item->wPosX);
    APPEND_IPARAM_INT(ado,"@PosY",item->wPosY);
    APPEND_IPARAM_INT(ado,"@Dex",character->m_sStats.wDex);
    APPEND_IPARAM_INT(ado,"@Intel",character->m_sStats.wInt);
    APPEND_IPARAM_INT(ado,"@Strong",character->m_sStats.wStr);
    APPEND_IPARAM_INT(ado,"@Power",character->m_sStats.wPow);
    APPEND_IPARAM_INT(ado,"@Spirit",character->m_sStats.wSpi);
    APPEND_IPARAM_INT(ado,"@Strength",character->m_sStats.wSta);
    APPEND_IPARAM_INT(ado,"@StatsRemain",character->m_wStatsPoint);
    APPEND_IPARAM_BIGINT(ado,"@SkillPoint",static_cast<LONGLONG>(character->m_dwSkillPoint));
    APPEND_IPARAM_INT(ado,"@StatsPerLevel",extreme?GLCONST_CHAR::wLVL_2ndSTATS_P:GLCONST_CHAR::wLVL_STATS_P);
    APPEND_OPARAM_INT(ado,"@Return");
    APPEND_OPARAM_INT(ado,"@ErrorCode");
    ado.AppendParam(_bstr_t("@ErrorMessage"),adVarChar,adParamOutput,_variant_t(NULL),2048);
    ado.AppendParam(_bstr_t("@ErrorStage"),adVarChar,adParamOutput,_variant_t(NULL),32);
    sc::writeLogInfo(sc::string::format(
        "[GS_REBIRTH] stage=commit_request cha=%1% round=%2% max=%3% reset=%4% card=%5% pos=%6%,%7% skill_points=%8% limit=%9%",
        character->m_CharDbNum,character->m_wRebornNum,maxLevel,resetLevel,guid,
        item->wPosX,item->wPosY,character->m_dwSkillPoint,gsfeature::REBIRTH_LIMIT));
    const int result=ado.ExecuteStoredProcedureIntReturn("dbo.sp_GSRebirth","@Return");
    if(result==0) { sc::writeLogInfo("[GS_REBIRTH] stage=sql_commit result=success"); return 0; }
    sc::writeLogError(sc::string::format(
        "[GS_REBIRTH] stage=sql_failure cha=%1% card=%2% pos=%3%,%4% result=%5% sql_error=%6% sql_stage=%7% sql_message=%8%",
        character->m_CharDbNum,guid,item->wPosX,item->wPosY,result,
        gsfeature::RebirthOutputText(ado,"@ErrorCode"),gsfeature::RebirthOutputText(ado,"@ErrorStage"),
        gsfeature::RebirthOutputText(ado,"@ErrorMessage")));
    // Diagnostic SELECT only; do not repair or mutate the player's persisted state here.
    sc::db::AdoExt probe(m_GameDBConnString);
    const std::string query=sc::string::format(
        "SELECT DB_NAME() AS DbName,OBJECT_ID('dbo.sp_GSRebirth','P') AS ProcId,OBJECT_ID('dbo.GSRebirthLog','U') AS LogId,"
        "c.ChaLevel,c.ChaRebornNum,c.ChaDeleted,i.InvenType,i.ItemRemain,i.ItemPosX,i.ItemPosY "
        "FROM (SELECT 1 AS n) n LEFT JOIN dbo.ChaInfo c ON c.ChaNum=%1% "
        "LEFT JOIN dbo.Item i ON i.ItemUUID='%2%' AND i.ChaNum=%1%",character->m_CharDbNum,guid);
    if(probe.Execute(query)) {
        std::string dbName; int proc=-1,log=-1,level=-1,revision=-1,deleted=-1,type=-1,remain=-1,x=-1,y=-1;
        probe.GetCollect("DbName",dbName); probe.GetCollect("ProcId",proc); probe.GetCollect("LogId",log);
        probe.GetCollect("ChaLevel",level); probe.GetCollect("ChaRebornNum",revision); probe.GetCollect("ChaDeleted",deleted);
        probe.GetCollect("InvenType",type); probe.GetCollect("ItemRemain",remain);
        probe.GetCollect("ItemPosX",x); probe.GetCollect("ItemPosY",y);
        sc::writeLogError(sc::string::format(
            "[GS_REBIRTH] stage=db_snapshot db=%1% proc=%2% log=%3% cha=%4% level=%5% round=%6% deleted=%7% card=%8% type=%9% remain=%10% pos=%11%,%12%",
            gsfeature::RebirthLogText(dbName),proc,log,character->m_CharDbNum,level,revision,deleted,guid,type,remain,x,y));
    } else sc::writeLogError("[GS_REBIRTH] stage=db_snapshot result=query_failed; check preceding ADO errors");
    // A lost SQL response must not cause a second charge. Recover only this exact committed receipt.
    sc::db::AdoExt receipt(m_GameDBConnString);
    int round=-1;
    if(receipt.Execute(sc::string::format(
        "SELECT RoundNum FROM dbo.GSRebirthLog WHERE ChaNum=%1% AND CardUUID='%2%'",
        character->m_CharDbNum,guid)) && receipt.GetCollect("RoundNum",round) &&
        round==character->m_wRebornNum+1) {
        sc::writeLogInfo(sc::string::format("[GS_REBIRTH] stage=receipt_recovery cha=%1% card=%2% round=%3%",character->m_CharDbNum,guid,round));
        return 0;
    }
    return -1;
}
