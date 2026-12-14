/* Optional: register accounts created with the normal account/character tools.
   Only dedicated blocked accounts whose UserID begins GSF_ are accepted. */
SET NOCOUNT ON; SET XACT_ABORT ON;
DECLARE @UserDatabase sysname=N'RanUser'; -- Change only to the actual USER database.
DECLARE @Pairs TABLE(UserNum int NOT NULL,ChaNum int NOT NULL);
-- INSERT @Pairs(UserNum,ChaNum) VALUES (known_ai_user,known_ai_character);
IF NOT EXISTS(SELECT 1 FROM @Pairs)
BEGIN RAISERROR('Populate @Pairs with dedicated AI account/character IDs first.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.GSFarmAccounts',N'U') IS NULL OR DB_ID(@UserDatabase) IS NULL
BEGIN RAISERROR('Install 01 first and select the correct USER database.',16,1); RETURN; END;
IF EXISTS(SELECT UserNum FROM @Pairs GROUP BY UserNum HAVING COUNT(*)<>1) OR
   EXISTS(SELECT ChaNum FROM @Pairs GROUP BY ChaNum HAVING COUNT(*)<>1)
BEGIN RAISERROR('Each Farm character must have its own dedicated account.',16,1); RETURN; END;
CREATE TABLE #Requested(UserNum int,ChaNum int);
INSERT #Requested SELECT UserNum,ChaNum FROM @Pairs;
DECLARE @sql nvarchar(max)=N'
IF EXISTS(SELECT 1 FROM #Requested r LEFT JOIN '+QUOTENAME(@UserDatabase)+N'.dbo.GSUserInfo u ON u.UserNum=r.UserNum
 WHERE u.UserNum IS NULL OR u.UserID NOT LIKE ''GSF[_]%'' OR u.UserType<>0 OR u.UserAvailable<>0 OR u.UserLoginState<>0)
 RAISERROR(''Only pre-blocked offline dedicated GSF_ accounts are allowed; no accounts changed.'',16,1);';
BEGIN TRY
 BEGIN TRAN;
 EXEC sys.sp_executesql @sql;
 IF EXISTS(SELECT 1 FROM #Requested r LEFT JOIN dbo.ChaInfo c WITH(UPDLOCK,HOLDLOCK) ON c.ChaNum=r.ChaNum AND c.UserNum=r.UserNum
           WHERE c.ChaNum IS NULL OR c.ChaOnline<>0 OR c.ChaSex NOT IN(0,1))
 BEGIN RAISERROR('Character/account ownership or offline state mismatch.',16,1); END;
 IF EXISTS(SELECT 1 FROM #Requested r JOIN dbo.GSFarmAccounts p ON p.ChaNum=r.ChaNum OR p.UserNum=r.UserNum)
 BEGIN RAISERROR('A requested account/character is already registered; nothing changed.',16,1); END;
 INSERT dbo.GSFarmAccounts(ChaNum,UserNum,CharClass,Sex)
 SELECT c.ChaNum,c.UserNum,c.ChaClass,c.ChaSex FROM #Requested r JOIN dbo.ChaInfo c ON c.ChaNum=r.ChaNum AND c.UserNum=r.UserNum;
 COMMIT TRAN;
 SELECT p.ChaNum,p.UserNum,p.CharClass,p.Sex,p.Enabled FROM dbo.GSFarmAccounts p JOIN #Requested r ON r.ChaNum=p.ChaNum;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRAN;
 DECLARE @error nvarchar(2048)=ERROR_MESSAGE(); RAISERROR('%s',16,1,@error);
END CATCH;
