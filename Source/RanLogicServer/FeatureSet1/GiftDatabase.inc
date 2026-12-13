namespace gsfeature {
class GiftAdo : public sc::db::AdoExt {
public:
    GiftAdo(const std::string& connection):sc::db::AdoExt(connection){
        if(m_pCommand)m_pCommand->CommandTimeout=5;
    }
};
inline int ReconcileGift(const std::string& connection,GiftTransaction& tx) {
    GiftAdo status(connection);
    status.AppendIParamInteger("@Sender",tx.sender);
    status.AppendIParamVarchar("@Operation",tx.operation.c_str(),36);
    // The procedure waits on the same ledger range lock as checkout.
    if(!status.Execute4Cmd("dbo.GSItemBankStatus",adCmdStoredProc))return -3;
    if(status.GetEOF())return -1;
    int recipient=0,count=0,user=0;std::string keys,uid;
    status.GetCollect("Recipient",recipient);status.GetCollect("ItemKeys",keys);status.GetCollect("ItemCount",count);
    status.GetCollect("RecipientUser",user);status.GetCollect("RecipientUID",uid);
    if(!status.IsCollectedAll() || recipient!=tx.recipient || user!=tx.recipientUser
        || uid!=tx.recipientUID || count!=tx.count || keys!=tx.itemKeys)return -3;
    status.GetCollect("ChaPointRefundable",tx.after.m_PointRefundable);
    status.GetCollect("ChaPointNotRefundable",tx.after.m_PointNotRefundable);
    status.GetCollect("ChaPointBattle",tx.after.m_PointBattle);
    return status.IsCollectedAll()?3:-3;
}
}
int db::AdoManager::GsGiftTransaction(gsfeature::GiftTransaction& tx)
{
    gsfeature::GiftAdo ado(m_GameDBConnString);
    ado.AppendIParamVarchar("@Operation",tx.operation.c_str(),36);
    ado.AppendIParamInteger("@Sender",tx.sender); ado.AppendIParamInteger("@SenderUser",tx.senderUser);
    ado.AppendIParamInteger("@Recipient",tx.recipient);
    ado.AppendIParamInteger("@RecipientUser",tx.recipientUser);
    ado.AppendIParamVarchar("@SenderUID",tx.senderUID.c_str(),tx.senderUID.size());
    ado.AppendIParamVarchar("@RecipientUID",tx.recipientUID.c_str(),tx.recipientUID.size());
    if(!AppendCharacterName(ado,"@SenderName",tx.senderName))return -3;
    if(!AppendCharacterName(ado,"@RecipientName",tx.recipientName))return -3;
    ado.AppendIParamVarchar("@ItemKeys",tx.itemKeys.c_str(),tx.itemKeys.size());
    ado.AppendIParamInteger("@Count",tx.count);
    ado.AppendIParamBigint("@OldRef",tx.before.m_PointRefundable);
    ado.AppendIParamBigint("@OldNonRef",tx.before.m_PointNotRefundable);
    ado.AppendIParamBigint("@OldBattle",tx.before.m_PointBattle);
    ado.AppendIParamBigint("@NewRef",tx.after.m_PointRefundable);
    ado.AppendIParamBigint("@NewNonRef",tx.after.m_PointNotRefundable);
    ado.AppendIParamBigint("@NewBattle",tx.after.m_PointBattle);
    ado.AppendOParamInteger("@nReturn");
    int result=ado.ExecuteStoredProcedureIntReturn("dbo.GSItemBankCheckout","@nReturn");
    if(result==1)return 1;
    // Also reconcile a duplicate, returning CURRENT points rather than an old snapshot.
    int reconciled=gsfeature::ReconcileGift(m_GameDBConnString,tx);
    return result==2 && reconciled==3?4:reconciled;
}
