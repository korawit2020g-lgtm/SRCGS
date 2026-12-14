/* Install dbo.GSFarmPotionGrant table in the GAME database (RanGameS1).
   Required by AdoFarmPotionGrant.inl so Farm actors can load potion grant metadata
   without triggering gsfarmgrant::Denied lockout on item (111, 12).
   Safe to run multiple times (idempotent). */
SET NOCOUNT ON;
SET XACT_ABORT ON;

IF OBJECT_ID(N'dbo.GSFarmAccounts', N'U') IS NULL
BEGIN
    RAISERROR('Run 01-Install-Farm-Pool.sql first so dbo.GSFarmAccounts exists.', 16, 1);
    RETURN;
END;

IF OBJECT_ID(N'dbo.GSFarmPotionGrant', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.GSFarmPotionGrant(
        ChaNum int NOT NULL CONSTRAINT PK_GSFarmPotionGrant PRIMARY KEY,
        UserNum int NOT NULL,
        ItemUUID uniqueidentifier NOT NULL CONSTRAINT UQ_GSFarmPotionGrant_ItemUUID UNIQUE,
        IssuedUtc datetime NOT NULL,
        ExpiresUtc datetime NOT NULL,
        CreatedAt datetime NOT NULL CONSTRAINT DF_GSFarmPotionGrant_Created DEFAULT(GETUTCDATE()),
        CONSTRAINT FK_GSFarmPotionGrant_Account FOREIGN KEY (ChaNum) REFERENCES dbo.GSFarmAccounts(ChaNum),
        CONSTRAINT CK_GSFarmPotionGrant_Positive CHECK(ChaNum > 0 AND UserNum > 0),
        CONSTRAINT CK_GSFarmPotionGrant_Window CHECK(DATEDIFF(second, IssuedUtc, ExpiresUtc) = 604800)
    );
    CREATE INDEX IX_GSFarmPotionGrant_User ON dbo.GSFarmPotionGrant(UserNum, ChaNum);
    PRINT 'Created dbo.GSFarmPotionGrant successfully.';
END
ELSE
BEGIN
    PRINT 'dbo.GSFarmPotionGrant already exists (no changes).';
END;
