// Included once by AdoManagerGameCharSave.cpp. No native wallet DB-name guess.
namespace gsfeature {
inline bool ConvertPaidRebirthInteger(const _variant_t& value,LONGLONG& result) {
    // Providers may expose integral OUTPUT values through different Automation
    // integer types or DECIMAL. Accept exact integers only, never rounded money.
    switch(value.vt) {
    case VT_I1: result=value.cVal;return true;
    case VT_UI1: result=value.bVal;return true;
    case VT_I2: result=value.iVal;return true;
    case VT_UI2: result=value.uiVal;return true;
    case VT_I4: result=value.lVal;return true;
    case VT_UI4: result=value.ulVal;return true;
    case VT_INT: result=value.intVal;return true;
    case VT_UINT: result=value.uintVal;return true;
    case VT_I8: result=value.llVal;return true;
    case VT_UI8:
        if(value.ullVal>9223372036854775807ULL)return false;
        result=static_cast<LONGLONG>(value.ullVal);return true;
    case VT_DECIMAL: {
        LONGLONG integer=0;DECIMAL original=value.decVal,canonical={};
        if(FAILED(VarI8FromDec(&original,&integer)) || FAILED(VarDecFromI8(integer,&canonical)) ||
           VarDecCmp(&original,&canonical)!=VARCMP_EQ)return false;
        result=integer;return true;
    }
    default:return false; // NULL/EMPTY/string/BOOL/float/BYREF are not integer proof.
    }
}
inline bool ReadPaidRebirthInteger(sc::db::AdoExt& ado,const char* name,LONGLONG& result) {
    _variant_t value;
    if(!ado.GetParam(name,value))return false;
    return ConvertPaidRebirthInteger(value,result);
}
inline std::string PaidRebirthOutputDiagnostics(sc::db::AdoExt& ado) {
    const char* names[]={"@Return","RETURN_VALUE","@CurrentPremium","@CurrentBattle","@CommittedRound","@WasReplay"};
    std::string detail;
    for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i) {
        if(i)detail+="; ";
        detail+=names[i];_variant_t value;
        if(!ado.GetParam(names[i],value)) { detail+="=missing";continue; }
        detail+="(vt="+std::to_string(value.vt)+")="+RebirthOutputText(ado,names[i]);
    }
    return detail;
}
}
int db::AdoManager::GsPaidRebirthTransaction(gsfeature::PaidRebirthTransaction& transaction) {
    using namespace gsfeature;
    PaidRebirthTransaction& tx=transaction;
    if(!tx.user || tx.user>2147483647u || !tx.character || tx.character>2147483647u ||
       !ValidPaidRebirthGuid(tx.operation) || tx.mode>PaidRebirthStatus ||
       tx.resetLevel!=PAID_REBIRTH_RESET_LEVEL || tx.maxLevel<=tx.resetLevel || tx.maxLevel>65535u ||
       tx.round>=REBIRTH_LIMIT || tx.statsPerLevel>65535u)
        return PaidRebirthBadSettings;
    if(tx.mode==PaidRebirthCommit && (tx.expectedPremium<0 || tx.expectedPremium>2147483647LL ||
       tx.expectedBattle<0 || tx.expectedBattle>2147483647LL))return PaidRebirthWalletChanged;
    RebirthSaveGuard guard(tx.character);
    const std::string operation=sc::string::uuidToString(tx.operation);
    sc::db::AdoExt ado(m_GameDBConnString);
    APPEND_RPARAM_INT(ado);
    APPEND_IPARAM_INT(ado,"@UserNum",tx.user);
    APPEND_IPARAM_INT(ado,"@ChaNum",tx.character);
    APPEND_IPARAM_VARCHAR(ado,"@Operation",operation.c_str(),static_cast<long>(operation.size()));
    APPEND_IPARAM_INT(ado,"@RoundNum",tx.round);
    APPEND_IPARAM_INT(ado,"@MaxLevel",tx.maxLevel);
    APPEND_IPARAM_INT(ado,"@ResetLevel",tx.resetLevel);
    APPEND_IPARAM_BIGINT(ado,"@ExpectedPremium",tx.expectedPremium);
    APPEND_IPARAM_BIGINT(ado,"@ExpectedBattle",tx.expectedBattle);
    APPEND_IPARAM_INT(ado,"@Dex",tx.dex);
    APPEND_IPARAM_INT(ado,"@Intel",tx.intel);
    APPEND_IPARAM_INT(ado,"@Strong",tx.strong);
    APPEND_IPARAM_INT(ado,"@Power",tx.power);
    APPEND_IPARAM_INT(ado,"@Spirit",tx.spirit);
    APPEND_IPARAM_INT(ado,"@Strength",tx.strength);
    APPEND_IPARAM_INT(ado,"@StatsRemain",tx.statsRemain);
    APPEND_IPARAM_BIGINT(ado,"@SkillPoint",static_cast<LONGLONG>(tx.skillPoint));
    APPEND_IPARAM_INT(ado,"@StatsPerLevel",tx.statsPerLevel);
    APPEND_IPARAM_INT(ado,"@StatusOnly",tx.mode==PaidRebirthPreview?2:(tx.mode==PaidRebirthStatus?1:0));
    APPEND_OPARAM_INT(ado,"@Return");
    APPEND_OPARAM_BIGINT(ado,"@CurrentPremium");
    APPEND_OPARAM_BIGINT(ado,"@CurrentBattle");
    APPEND_OPARAM_INT(ado,"@CommittedRound");
    APPEND_OPARAM_INT(ado,"@WasReplay");
    APPEND_OPARAM_INT(ado,"@ErrorCode");
    ado.AppendParam(_bstr_t("@ErrorStage"),adVarChar,adParamOutput,_variant_t(NULL),32);
    ado.AppendParam(_bstr_t("@ErrorMessage"),adVarChar,adParamOutput,_variant_t(NULL),2048);
    const bool executed=ado.ExecuteStoredProcedure("dbo.sp_GSPaidRebirthCommit")!=FALSE;
    // OLE DB can make OUTPUT parameters available only after releasing rowsets.
    // Keep the command/connection alive, and close only this local result set.
    if(executed)ado.CloseRecordSet();
    LONGLONG status=-1,premium=-1,battle=-1,round=-1,replay=-1;
    const bool statusRead=executed && ReadPaidRebirthInteger(ado,"@Return",status);
    const bool premiumRead=executed && ReadPaidRebirthInteger(ado,"@CurrentPremium",premium);
    const bool battleRead=executed && ReadPaidRebirthInteger(ado,"@CurrentBattle",battle);
    const bool roundRead=executed && ReadPaidRebirthInteger(ado,"@CommittedRound",round);
    const bool replayRead=executed && ReadPaidRebirthInteger(ado,"@WasReplay",replay);
    bool known=statusRead && status>=PaidRebirthOK && status<=PaidRebirthIndeterminate;
    const bool outputs=premiumRead && battleRead && roundRead && replayRead &&
        premium>=0 && premium<=2147483647LL && battle>=0 && battle<=2147483647LL &&
        round>=0 && round<=REBIRTH_LIMIT && (replay==0 || replay==1);
    if(known && status==PaidRebirthOK && (!outputs ||
       round!=static_cast<LONGLONG>(tx.mode==PaidRebirthPreview?tx.round:tx.round+1)))known=false;
    if(known) {
        if(outputs) {
            tx.currentPremium=premium;tx.currentBattle=battle;
            tx.committedRound=static_cast<DWORD>(round);tx.replay=replay==1;
        }
        sc::writeLogInfo(sc::string::format(
            "[GS_PAID_REBIRTH] stage=sql_result cha=%1% user=%2% operation=%3% phase=%4% result=%5% round=%6% replay=%7% sql_stage=%8% error=%9%",
            tx.character,tx.user,operation,tx.mode,status,round,replay,
            RebirthOutputText(ado,"@ErrorStage"),RebirthOutputText(ado,"@ErrorCode")));
        return static_cast<int>(status);
    }
    sc::writeLogError(sc::string::format(
        "[GS_PAID_REBIRTH] stage=sql_unknown cha=%1% user=%2% operation=%3% phase=%4% error=%5% sql_stage=%6% message=%7%",
        tx.character,tx.user,operation,tx.mode,RebirthOutputText(ado,"@ErrorCode"),
        RebirthOutputText(ado,"@ErrorStage"),RebirthOutputText(ado,"@ErrorMessage")));
    sc::writeLogError(sc::string::format(
        "[GS_PAID_REBIRTH] stage=sql_output_detail cha=%1% phase=%2% executed=%3% expected_round=%4% outputs=%5%",
        tx.character,tx.mode,executed,tx.mode==PaidRebirthPreview?tx.round:tx.round+1,PaidRebirthOutputDiagnostics(ado)));
    if(tx.mode==PaidRebirthCommit) {
        // A failed RPC response is not proof of rollback. Only its exact receipt can recover success.
        PaidRebirthTransaction recovery=tx;recovery.mode=PaidRebirthStatus;
        const int result=GsPaidRebirthTransaction(recovery);
        if(result==PaidRebirthOK && recovery.replay) {
            tx.currentPremium=recovery.currentPremium;tx.currentBattle=recovery.currentBattle;
            tx.committedRound=recovery.committedRound;tx.replay=true;
            return PaidRebirthOK;
        }
        return PaidRebirthIndeterminate;
    }
    return tx.mode==PaidRebirthPreview?PaidRebirthDatabaseError:PaidRebirthIndeterminate;
}
