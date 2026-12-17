/* ============================================================================
   01-Install-PCID-Security.sql
   Target Database: [RanUser]
   Purpose:
     Installs HWID/PCID Ban, Watchlist, and Login Audit tables + stored procedures
     for Milestone M3 (R3 HWID/PCID Ban & Watchlist).
   Safety:
     - Idempotent (safe to re-run without dropping existing data).
     - AgentServer fails open (allows login + logs one-time warning) if
       dbo.sp_GSCheckPCID is not yet installed on RanUser.
   ============================================================================ */
USE [RanUser];
GO

SET NOCOUNT ON;
SET XACT_ABORT ON;

/* ----------------------------------------------------------------------------
   1. dbo.BlockPCID
      BlockType: 1 = HWID, 2 = MAC, 3 = Both/Either
      ExpireDate: NULL = permanent ban, otherwise UTC/local expiry timestamp
   ---------------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.BlockPCID', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.BlockPCID
    (
        idx         INT IDENTITY(1,1) NOT NULL CONSTRAINT PK_BlockPCID PRIMARY KEY CLUSTERED,
        BlockType   INT               NOT NULL CONSTRAINT DF_BlockPCID_BlockType DEFAULT(1),
        BlockPCID   VARCHAR(128)      NOT NULL CONSTRAINT DF_BlockPCID_BlockPCID DEFAULT(''),
        BlockReason NVARCHAR(256)     NULL,
        BlockDate   DATETIME          NOT NULL CONSTRAINT DF_BlockPCID_BlockDate DEFAULT(GETDATE()),
        ExpireDate  DATETIME          NULL
    );

    CREATE NONCLUSTERED INDEX IX_BlockPCID_Lookup
        ON dbo.BlockPCID (BlockPCID, BlockType, ExpireDate);

    PRINT 'Created dbo.BlockPCID successfully.';
END
ELSE
BEGIN
    PRINT 'dbo.BlockPCID already exists (no changes).';
END
GO

/* ----------------------------------------------------------------------------
   2. dbo.HWIDWatchlist
      Flags logins matching WatchHWID, WatchMAC, or UserNum for security audit.
   ---------------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.HWIDWatchlist', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.HWIDWatchlist
    (
        idx         INT IDENTITY(1,1) NOT NULL CONSTRAINT PK_HWIDWatchlist PRIMARY KEY CLUSTERED,
        WatchHWID   VARCHAR(128)      NULL,
        WatchMAC    VARCHAR(128)      NULL,
        UserNum     INT               NULL,
        Note        NVARCHAR(256)     NULL,
        CreateDate  DATETIME          NOT NULL CONSTRAINT DF_HWIDWatchlist_CreateDate DEFAULT(GETDATE())
    );

    CREATE NONCLUSTERED INDEX IX_HWIDWatchlist_HWID
        ON dbo.HWIDWatchlist (WatchHWID) WHERE WatchHWID IS NOT NULL;
    CREATE NONCLUSTERED INDEX IX_HWIDWatchlist_MAC
        ON dbo.HWIDWatchlist (WatchMAC) WHERE WatchMAC IS NOT NULL;
    CREATE NONCLUSTERED INDEX IX_HWIDWatchlist_UserNum
        ON dbo.HWIDWatchlist (UserNum) WHERE UserNum IS NOT NULL;

    PRINT 'Created dbo.HWIDWatchlist successfully.';
END
ELSE
BEGIN
    PRINT 'dbo.HWIDWatchlist already exists (no changes).';
END
GO

/* ----------------------------------------------------------------------------
   3. dbo.UserPCIDLog
      ActionResult: 0 = Allowed, 1 = Banned (BlockPCID), 2 = Watchlist Hit
   ---------------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.UserPCIDLog', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.UserPCIDLog
    (
        idx          BIGINT IDENTITY(1,1) NOT NULL CONSTRAINT PK_UserPCIDLog PRIMARY KEY CLUSTERED,
        UserNum      INT                  NOT NULL CONSTRAINT DF_UserPCIDLog_UserNum DEFAULT(0),
        UserID       VARCHAR(50)          NOT NULL CONSTRAINT DF_UserPCIDLog_UserID DEFAULT(''),
        UserIP       VARCHAR(45)          NOT NULL CONSTRAINT DF_UserPCIDLog_UserIP DEFAULT(''),
        HWID         VARCHAR(128)         NOT NULL CONSTRAINT DF_UserPCIDLog_HWID DEFAULT(''),
        MAC          VARCHAR(128)         NOT NULL CONSTRAINT DF_UserPCIDLog_MAC DEFAULT(''),
        ActionResult INT                  NOT NULL CONSTRAINT DF_UserPCIDLog_ActionResult DEFAULT(0),
        LogDate      DATETIME             NOT NULL CONSTRAINT DF_UserPCIDLog_LogDate DEFAULT(GETDATE())
    );

    CREATE NONCLUSTERED INDEX IX_UserPCIDLog_LogDate
        ON dbo.UserPCIDLog (LogDate DESC);
    CREATE NONCLUSTERED INDEX IX_UserPCIDLog_UserID
        ON dbo.UserPCIDLog (UserID, LogDate DESC);
    CREATE NONCLUSTERED INDEX IX_UserPCIDLog_HWID
        ON dbo.UserPCIDLog (HWID, LogDate DESC);

    PRINT 'Created dbo.UserPCIDLog successfully.';
END
ELSE
BEGIN
    PRINT 'dbo.UserPCIDLog already exists (no changes).';
END
GO

/* ----------------------------------------------------------------------------
   4. dbo.sp_GSCheckPCID
      @nReturn OUTPUT:
        0 = Allowed
        1 = Blocked in dbo.BlockPCID (active & not expired)
        2 = Watchlist Hit in dbo.HWIDWatchlist (login allowed + audited)
   ---------------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.sp_GSCheckPCID', N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.sp_GSCheckPCID AS RETURN 0;');
GO

ALTER PROCEDURE dbo.sp_GSCheckPCID
    @UserID  VARCHAR(50),
    @UserIP  VARCHAR(45),
    @HWID    VARCHAR(128),
    @MAC     VARCHAR(128),
    @nReturn INT OUTPUT
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @CleanUserID VARCHAR(50)  = LTRIM(RTRIM(ISNULL(@UserID, '')));
    DECLARE @CleanUserIP VARCHAR(45)  = LTRIM(RTRIM(ISNULL(@UserIP, '')));
    DECLARE @CleanHWID   VARCHAR(128) = LTRIM(RTRIM(ISNULL(@HWID, '')));
    DECLARE @CleanMAC    VARCHAR(128) = LTRIM(RTRIM(ISNULL(@MAC, '')));
    DECLARE @UserNum     INT          = 0;
    DECLARE @Now         DATETIME     = GETDATE();

    SET @nReturn = 0;

    IF OBJECT_ID(N'dbo.UserInfo', N'U') IS NOT NULL AND @CleanUserID <> ''
    BEGIN
        SELECT TOP (1) @UserNum = ISNULL(UserNum, 0)
        FROM dbo.UserInfo WITH (NOLOCK)
        WHERE UserID = @CleanUserID;
    END

    -- 1) Check active PCID ban (HWID and/or MAC)
    IF EXISTS
    (
        SELECT 1
        FROM dbo.BlockPCID WITH (NOLOCK)
        WHERE (ExpireDate IS NULL OR ExpireDate > @Now)
          AND (
                (@CleanHWID <> '' AND BlockType IN (1, 3) AND BlockPCID = @CleanHWID)
             OR (@CleanMAC  <> '' AND BlockType IN (2, 3) AND BlockPCID = @CleanMAC AND @CleanMAC <> '000000000000')
              )
    )
    BEGIN
        SET @nReturn = 1;
    END
    -- 2) Else check watchlist
    ELSE IF EXISTS
    (
        SELECT 1
        FROM dbo.HWIDWatchlist WITH (NOLOCK)
        WHERE (@CleanHWID <> '' AND WatchHWID = @CleanHWID)
           OR (@CleanMAC  <> '' AND @CleanMAC <> '000000000000' AND WatchMAC = @CleanMAC)
           OR (@UserNum > 0 AND UserNum = @UserNum)
    )
    BEGIN
        SET @nReturn = 2;
    END

    -- 3) Record login PCID audit row
    INSERT INTO dbo.UserPCIDLog (UserNum, UserID, UserIP, HWID, MAC, ActionResult, LogDate)
    VALUES (@UserNum, @CleanUserID, @CleanUserIP, @CleanHWID, @CleanMAC, @nReturn, @Now);

    RETURN @nReturn;
END
GO

/* ----------------------------------------------------------------------------
   5. Helper Admin SP: dbo.sp_PCIDBlock
      @BlockType: 1 = HWID, 2 = MAC
      @DurationHours: NULL or <= 0 for permanent, > 0 for timed ban
      @nReturn: 0 = inserted, 1 = already active, -1 = invalid/error
   ---------------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.sp_PCIDBlock', N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.sp_PCIDBlock AS RETURN 0;');
GO

ALTER PROCEDURE dbo.sp_PCIDBlock
    @BlockType     INT,
    @BlockPCID     VARCHAR(128),
    @BlockReason   NVARCHAR(256) = N'',
    @DurationHours INT           = NULL,
    @nReturn       INT           OUTPUT
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @CleanPCID VARCHAR(128) = LTRIM(RTRIM(ISNULL(@BlockPCID, '')));
    DECLARE @Now       DATETIME     = GETDATE();
    DECLARE @Expire    DATETIME     = NULL;

    SET @nReturn = 0;

    IF @BlockType NOT IN (1, 2, 3) OR @CleanPCID = ''
    BEGIN
        SET @nReturn = -1;
        RETURN @nReturn;
    END

    IF @DurationHours IS NOT NULL AND @DurationHours > 0
        SET @Expire = DATEADD(HOUR, @DurationHours, @Now);

    IF EXISTS
    (
        SELECT 1
        FROM dbo.BlockPCID WITH (NOLOCK)
        WHERE BlockType = @BlockType
          AND BlockPCID = @CleanPCID
          AND (ExpireDate IS NULL OR ExpireDate > @Now)
    )
    BEGIN
        SET @nReturn = 1;
        RETURN @nReturn;
    END

    INSERT INTO dbo.BlockPCID (BlockType, BlockPCID, BlockReason, BlockDate, ExpireDate)
    VALUES (@BlockType, @CleanPCID, @BlockReason, @Now, @Expire);

    IF @@ERROR <> 0 OR @@ROWCOUNT = 0
        SET @nReturn = -1;

    RETURN @nReturn;
END
GO

/* ----------------------------------------------------------------------------
   6. Helper Admin SP: dbo.sp_PCIDUnblock
   ---------------------------------------------------------------------------- */
IF OBJECT_ID(N'dbo.sp_PCIDUnblock', N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.sp_PCIDUnblock AS RETURN 0;');
GO

ALTER PROCEDURE dbo.sp_PCIDUnblock
    @BlockPCID VARCHAR(128)
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.BlockPCID
    WHERE BlockPCID = LTRIM(RTRIM(ISNULL(@BlockPCID, '')));
    SELECT @@ROWCOUNT AS UnblockedRows;
END
GO

/* ----------------------------------------------------------------------------
   7. Watchlist & Audit Management Examples (Reference)
   ----------------------------------------------------------------------------
   -- Add HWID to watchlist:
   INSERT INTO dbo.HWIDWatchlist (WatchHWID, Note)
   VALUES ('<64-char-sha256-hwid>', N'Suspected alt / RMT watch');

   -- Add UserNum to watchlist:
   INSERT INTO dbo.HWIDWatchlist (UserNum, Note)
   VALUES (12345, N'Monitor logins across machines');

   -- Ban HWID permanently:
   DECLARE @ret INT;
   EXEC dbo.sp_PCIDBlock @BlockType = 1, @BlockPCID = '<64-char-sha256-hwid>', @BlockReason = N'Cheat Engine', @DurationHours = NULL, @nReturn = @ret OUTPUT;

   -- Ban MAC for 72 hours:
   EXEC dbo.sp_PCIDBlock @BlockType = 2, @BlockPCID = '<64-char-sha256-mac>', @BlockReason = N'Temp ban', @DurationHours = 72, @nReturn = @ret OUTPUT;

   -- View recent PCID logins / watchlist hits:
   SELECT TOP 100 idx, UserNum, UserID, UserIP, HWID, MAC, ActionResult, LogDate
   FROM dbo.UserPCIDLog WITH (NOLOCK)
   ORDER BY idx DESC;
   ---------------------------------------------------------------------------- */
