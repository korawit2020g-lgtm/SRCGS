/* AFTER stopping every old Field that could still own this Farm pool.
   An expired timestamp alone is NOT permission to steal a running actor. */
SET NOCOUNT ON; SET XACT_ABORT ON;
DECLARE @ConfirmedAllOldFieldsStopped bit=0;
IF @ConfirmedAllOldFieldsStopped<>1
BEGIN RAISERROR('Stop the old Fields and explicitly set @ConfirmedAllOldFieldsStopped=1 before recovery.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.GSFarmAccounts',N'U') IS NULL
BEGIN RAISERROR('Farm registry is not installed in this database.',16,1); RETURN; END;
BEGIN TRAN;
SELECT p.ChaNum,p.UserNum,p.LeaseOwnerCha,p.LeaseSince,p.LeaseUntil
FROM dbo.GSFarmAccounts p WITH(UPDLOCK,HOLDLOCK) WHERE p.LeaseToken IS NOT NULL;
UPDATE c SET ChaOnline=0 FROM dbo.ChaInfo c JOIN dbo.GSFarmAccounts p ON p.ChaNum=c.ChaNum AND p.UserNum=c.UserNum
WHERE p.LeaseToken IS NOT NULL;
UPDATE dbo.GSFarmAccounts SET LeaseToken=NULL,LeaseOwnerCha=NULL,LeaseSince=NULL,LeaseUntil=NULL WHERE LeaseToken IS NOT NULL;
COMMIT TRAN;
PRINT 'Only registered Farm leases recovered. Existing item rows and all non-Farm accounts were left intact.';
