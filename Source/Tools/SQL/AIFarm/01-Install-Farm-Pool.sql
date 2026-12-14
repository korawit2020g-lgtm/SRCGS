/* Run in the intended GAME database while Field is stopped. No accounts are modified here. */
SET NOCOUNT ON;
SET XACT_ABORT ON;
IF OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaOnline') IS NULL
BEGIN RAISERROR('Run only in the GAME database containing ChaInfo.ChaOnline.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.GSFarmAccounts',N'U') IS NULL
BEGIN
    CREATE TABLE dbo.GSFarmAccounts(
        ChaNum int NOT NULL CONSTRAINT PK_GSFarmAccounts PRIMARY KEY,
        UserNum int NOT NULL CONSTRAINT UQ_GSFarmAccounts_User UNIQUE,
        CharClass int NOT NULL, Sex tinyint NOT NULL, Enabled bit NOT NULL CONSTRAINT DF_GSFarmAccounts_Enabled DEFAULT(1),
        LeaseToken uniqueidentifier NULL, LeaseOwnerCha int NULL, LeaseSince datetime NULL, LeaseUntil datetime NULL,
        LastSaved datetime NULL, CreatedAt datetime NOT NULL CONSTRAINT DF_GSFarmAccounts_Created DEFAULT(GETUTCDATE()),
        CONSTRAINT CK_GSFarmAccounts_Positive CHECK(ChaNum>0 AND UserNum>0 AND CharClass>0 AND Sex IN(0,1))
    );
    CREATE INDEX IX_GSFarmAccounts_Claim ON dbo.GSFarmAccounts(CharClass,Sex,Enabled,ChaNum);
END;
IF COL_LENGTH(N'dbo.GSFarmAccounts',N'LeaseToken') IS NULL OR COL_LENGTH(N'dbo.GSFarmAccounts',N'LastSaved') IS NULL
BEGIN RAISERROR('Existing GSFarmAccounts has an incompatible schema. No changes applied.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.GSFarmPotionGrant',N'U') IS NULL
BEGIN
    CREATE TABLE dbo.GSFarmPotionGrant(
        ChaNum int NOT NULL CONSTRAINT PK_GSFarmPotionGrant PRIMARY KEY,
        UserNum int NOT NULL,
        ItemUUID uniqueidentifier NOT NULL CONSTRAINT UQ_GSFarmPotionGrant_ItemUUID UNIQUE,
        IssuedUtc datetime NOT NULL,
        ExpiresUtc datetime NOT NULL,
        CreatedAt datetime NOT NULL CONSTRAINT DF_GSFarmPotionGrant_Created DEFAULT(GETUTCDATE()),
        CONSTRAINT FK_GSFarmPotionGrant_Account FOREIGN KEY (ChaNum) REFERENCES dbo.GSFarmAccounts(ChaNum),
        CONSTRAINT CK_GSFarmPotionGrant_Positive CHECK(ChaNum>0 AND UserNum>0),
        CONSTRAINT CK_GSFarmPotionGrant_Window CHECK(DATEDIFF(second, IssuedUtc, ExpiresUtc) = 604800)
    );
    CREATE INDEX IX_GSFarmPotionGrant_User ON dbo.GSFarmPotionGrant(UserNum, ChaNum);
END;
IF OBJECT_ID(N'dbo.sp_GSFarmLease',N'P') IS NULL EXEC(N'CREATE PROCEDURE dbo.sp_GSFarmLease AS RETURN 4;');
GO
ALTER PROCEDURE dbo.sp_GSFarmLease
    @Mode int, @OwnerChaNum int, @CharClass int, @Sex int, @Token varchar(36),
    @UserNum int OUTPUT, @ChaNum int OUTPUT, @Result int OUTPUT
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    SET @Result=4;
    IF @Mode NOT IN(0,1,2,3) OR LEN(@Token)<>36 OR @Token LIKE '%[^0-9a-fA-F-]%'
    BEGIN SET @Result=5; RETURN; END;
    DECLARE @Lease uniqueidentifier;
    BEGIN TRY SET @Lease=CONVERT(uniqueidentifier,@Token); END TRY
    BEGIN CATCH SET @Result=5; RETURN; END CATCH;
    BEGIN TRY
        BEGIN TRAN;
        IF @Mode=0
        BEGIN
            SET @UserNum=0; SET @ChaNum=0;
            IF @OwnerChaNum<=0 OR @CharClass<=0 OR @Sex NOT IN(0,1)
            BEGIN SET @Result=5; ROLLBACK TRAN; RETURN; END;
            SELECT TOP(1) @UserNum=p.UserNum,@ChaNum=p.ChaNum
            FROM dbo.GSFarmAccounts AS p WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
            JOIN dbo.ChaInfo AS c WITH(UPDLOCK,ROWLOCK) ON c.ChaNum=p.ChaNum AND c.UserNum=p.UserNum
            WHERE p.Enabled=1 AND p.CharClass=@CharClass AND p.Sex=@Sex AND p.LeaseToken IS NULL
              AND c.ChaOnline=0 AND c.ChaClass=p.CharClass AND c.ChaSex=p.Sex
            ORDER BY p.ChaNum;
            IF @ChaNum=0 BEGIN SET @Result=1; COMMIT TRAN; RETURN; END;
            UPDATE dbo.GSFarmAccounts SET LeaseToken=@Lease,LeaseOwnerCha=@OwnerChaNum,
                LeaseSince=GETUTCDATE(),LeaseUntil=DATEADD(second,90,GETUTCDATE()) WHERE ChaNum=@ChaNum;
            UPDATE dbo.ChaInfo SET ChaOnline=1 WHERE ChaNum=@ChaNum AND UserNum=@UserNum AND ChaOnline=0;
            IF @@ROWCOUNT<>1 BEGIN SET @Result=2; ROLLBACK TRAN; RETURN; END;
        END
        ELSE
        BEGIN
            IF NOT EXISTS(SELECT 1 FROM dbo.GSFarmAccounts WITH(UPDLOCK,ROWLOCK)
                          WHERE ChaNum=@ChaNum AND UserNum=@UserNum AND LeaseToken=@Lease)
            BEGIN SET @Result=2; COMMIT TRAN; RETURN; END;
            IF @Mode IN(1,3)
            BEGIN
                UPDATE dbo.GSFarmAccounts SET LeaseUntil=DATEADD(second,90,GETUTCDATE()),
                    LastSaved=CASE WHEN @Mode=3 THEN GETUTCDATE() ELSE LastSaved END
                WHERE ChaNum=@ChaNum AND LeaseToken=@Lease;
            END
            ELSE
            BEGIN
                UPDATE dbo.ChaInfo SET ChaOnline=0 WHERE ChaNum=@ChaNum AND UserNum=@UserNum;
                UPDATE dbo.GSFarmAccounts SET LeaseToken=NULL,LeaseOwnerCha=NULL,LeaseSince=NULL,LeaseUntil=NULL
                WHERE ChaNum=@ChaNum AND LeaseToken=@Lease;
            END;
        END;
        SET @Result=0; COMMIT TRAN;
    END TRY
    BEGIN CATCH
        IF @@TRANCOUNT>0 ROLLBACK TRAN;
        SET @Result=4;
    END CATCH;
END;
GO
PRINT 'Farm pool installed. Expired leases are NOT automatically reused; use reviewed crash recovery after stopping the old Field.';
