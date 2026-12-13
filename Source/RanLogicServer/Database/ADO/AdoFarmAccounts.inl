// Included once by AdoManagerGameCharSave.cpp.
namespace {
bool FarmOutputInteger(sc::db::AdoExt& ado,const char* name,long& output) {
    _variant_t value;if(!ado.GetParam(name,value))return false;
    if(value.vt==VT_I4 || value.vt==VT_INT){output=value.lVal;return true;}
    if(value.vt==VT_I2){output=value.iVal;return true;}
    return false;
}
bool FarmTokenValid(const std::string& token) {
    if(token.size()!=36)return false;
    for(size_t i=0;i<token.size();++i) {
        if(i==8||i==13||i==18||i==23){if(token[i]!='-')return false;}
        else if(!((token[i]>='0'&&token[i]<='9')||(token[i]>='a'&&token[i]<='f')||(token[i]>='A'&&token[i]<='F')))return false;
    }
    return true;
}
}
int db::AdoManager::GsFarmLease(gsaifarm::Transaction& tx) {
    using namespace gsaifarm;
    if(tx.mode<Claim||tx.mode>MarkSaved || !FarmTokenValid(tx.token) || tx.user>0x7FFFFFFFUL || tx.character>0x7FFFFFFFUL ||
       (tx.mode==Claim && (!tx.ownerCharacter || tx.ownerCharacter>0x7FFFFFFFUL || !tx.job || tx.sex>1)) ||
       (tx.mode!=Claim && (!tx.user || !tx.character)))return BadRequest;
    sc::db::AdoExt ado(m_GameDBConnString);
    APPEND_IPARAM_INT(ado,"@Mode",int(tx.mode));APPEND_IPARAM_INT(ado,"@OwnerChaNum",tx.ownerCharacter);
    APPEND_IPARAM_INT(ado,"@CharClass",tx.job);APPEND_IPARAM_INT(ado,"@Sex",tx.sex);
    APPEND_IPARAM_VARCHAR(ado,"@Token",tx.token.c_str(),36);
    ado.AppendParam(_bstr_t("@UserNum"),adInteger,adParamInputOutput,_variant_t(long(tx.user)),sizeof(long));
    ado.AppendParam(_bstr_t("@ChaNum"),adInteger,adParamInputOutput,_variant_t(long(tx.character)),sizeof(long));
    APPEND_OPARAM_INT(ado,"@Result");
    if(!ado.ExecuteStoredProcedure("dbo.sp_GSFarmLease"))return DatabaseError;
    ado.CloseRecordSet();long result=DatabaseError,user=0,character=0;
    if(!FarmOutputInteger(ado,"@Result",result) || result<DbOK || result>BadRequest ||
       !FarmOutputInteger(ado,"@UserNum",user) || !FarmOutputInteger(ado,"@ChaNum",character))return DatabaseError;
    if(result!=DbOK)return int(result);
    tx.user=DWORD(user);tx.character=DWORD(character);
    if(tx.mode==ReleaseLease)return DbOK;
    // Farm identities are permanently isolated accounts. Never borrow an online player's character.
    sc::db::AdoExt account(m_UserDBConnString);APPEND_IPARAM_INT(account,"@UserNum",tx.user);
    if(!account.Execute4Cmd("SELECT UserType,UserAvailable,UserLoginState,CASE WHEN UserID LIKE 'GSF[_]%' THEN 1 ELSE 0 END AS FarmIdentity FROM dbo.GSUserInfo WHERE UserNum=?",adCmdText) || account.GetEOF()) {
        if(tx.mode==Claim) { Transaction release=tx;release.mode=ReleaseLease;GsFarmLease(release); }
        return DatabaseError;
    }
    int type=-1,available=-1,online=-1,identity=0;
    const bool read=account.GetCollect("UserType",type) && account.GetCollect("UserAvailable",available) && account.GetCollect("UserLoginState",online) && account.GetCollect("FarmIdentity",identity);
    if(!read || type!=0 || available!=0 || online!=0 || identity!=1) {
        if(tx.mode==Claim) { Transaction release=tx;release.mode=ReleaseLease;GsFarmLease(release); }
        return AccountNotIsolated;
    }
    return DbOK;
}

int db::AdoManager::SaveFarmCharacter(LPVOID buffer) {
    SCHARDATA2* data=static_cast<SCHARDATA2*>(buffer);
    if(!data || !data->GetUserID() || data->GetUserID()>0x7FFFFFFFUL ||
       !data->m_CharDbNum || data->m_CharDbNum>0x7FFFFFFFUL)return sc::db::DB_ERROR;
    // Provision generated gear once. A retry uses the original UUID, never a replacement.
    // An ambiguous committed insert is accepted only for the exact AI owner/native item/slot.
    for(int slot=0;slot<SLOT_TSIZE;++slot) {
        SITEMCUSTOM& item=data->m_PutOnItems[slot];
        if(item.GetNativeID()==NATIVEID_NULL() || item.GetDbState()!=db::DB_INSERT)continue;
        SINVENITEM_SAVE save(item,slot,0);
        int result=ItemInsert(data->m_CharDbNum,INVEN_PUTON,&save,INSERT_PUTON_ITEM);
        if(result!=sc::db::DB_OK) {
            const std::string uuid=sc::string::uuidToString(item.GetGuid());const SNATIVEID native=item.GetRealNativeID();
            sc::db::AdoExt check(m_GameDBConnString);
            APPEND_IPARAM_INT(check,"@ChaNum",data->m_CharDbNum);APPEND_IPARAM_INT(check,"@Type",INVEN_PUTON);
            APPEND_IPARAM_INT(check,"@MID",native.wMainID);APPEND_IPARAM_INT(check,"@SID",native.wSubID);
            APPEND_IPARAM_INT(check,"@Pos",slot);APPEND_IPARAM_VARCHAR(check,"@UUID",uuid.c_str(),long(uuid.size()));
            if(!check.Execute4Cmd("SELECT COUNT(*) AS ItemCount,COALESCE(SUM(CASE WHEN ChaNum=? AND InvenType=? AND ItemMID=? AND ItemSID=? AND ItemPosX=? AND ItemPosY=0 THEN 1 ELSE 0 END),0) AS ExactCount FROM dbo.Item WHERE ItemUUID=?",adCmdText))return sc::db::DB_ERROR;
            int count=0,exact=0;
            if(!check.GetCollect("ItemCount",count) || !check.GetCollect("ExactCount",exact) || count!=1 || exact!=1)return sc::db::DB_ERROR;
            result=ItemUpdate(data->m_CharDbNum,INVEN_PUTON,&save,UPDATE_PUTON_ITEM);
        }
        if(result!=sc::db::DB_OK)return sc::db::DB_ERROR;
        item.SetDbState(db::DB_UPDATE,true);
    }
    return SaveCharacter(data,true);
}
