/* ============================================================================
   06-Install-Thai-Server-Log.sql
   Run in SQL Server Management Studio (SSMS) on the LOG database: [RanLogS1]
   Creates dbo.GSServerLogTH (Unicode NVARCHAR for Thai logs) + prune SP.
   Safe to re-run (idempotent, does not drop existing data).
   ============================================================================ */
USE RanLogS1;
GO

SET NOCOUNT ON;

IF OBJECT_ID(N'dbo.GSServerLogTH', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.GSServerLogTH (
        LogID    BIGINT IDENTITY(1,1) NOT NULL CONSTRAINT PK_GSServerLogTH PRIMARY KEY,
        LogTime  DATETIME             NOT NULL CONSTRAINT DF_GSServerLogTH_Time DEFAULT(GETDATE()),
        Category NVARCHAR(40)         NOT NULL,
        ChaNum   INT                  NOT NULL CONSTRAINT DF_GSServerLogTH_Cha DEFAULT(0),
        ChaName  NVARCHAR(40)         NOT NULL CONSTRAINT DF_GSServerLogTH_Name DEFAULT(N''),
        MapID    NVARCHAR(24)         NOT NULL CONSTRAINT DF_GSServerLogTH_Map DEFAULT(N''),
        Detail   NVARCHAR(500)        NOT NULL CONSTRAINT DF_GSServerLogTH_Detail DEFAULT(N'')
    );

    CREATE INDEX IX_GSServerLogTH_Time     ON dbo.GSServerLogTH (LogTime DESC);
    CREATE INDEX IX_GSServerLogTH_Category ON dbo.GSServerLogTH (Category, LogTime DESC);
    CREATE INDEX IX_GSServerLogTH_ChaNum   ON dbo.GSServerLogTH (ChaNum, LogTime DESC);

    PRINT N'สร้างตาราง dbo.GSServerLogTH ใน RanLogS1 สำเร็จแล้ว';
END
ELSE
BEGIN
    PRINT N'ตาราง dbo.GSServerLogTH มีอยู่แล้ว (ไม่มีการเปลี่ยนแปลง)';
END
GO

-- Stored procedure สำหรับล้าง Log เก่ากว่า N วัน (ป้องกัน SQL Express 10GB เต็ม)
-- ตัวอย่างการใช้งาน: EXEC dbo.sp_GSServerLogTH_Prune @KeepDays = 30;
IF OBJECT_ID(N'dbo.sp_GSServerLogTH_Prune', N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.sp_GSServerLogTH_Prune AS RETURN 0;');
GO

ALTER PROCEDURE dbo.sp_GSServerLogTH_Prune
    @KeepDays INT = 30
AS
BEGIN
    SET NOCOUNT ON;
    IF @KeepDays < 1 SET @KeepDays = 1;
    DELETE FROM dbo.GSServerLogTH
    WHERE LogTime < DATEADD(DAY, -@KeepDays, GETDATE());
    SELECT @@ROWCOUNT AS DeletedRows;
END
GO

-- ตัวอย่างคำสั่งดู Log ภาษาไทยล่าสุด 50 รายการ:
-- SELECT TOP 50 LogID, LogTime, Category, ChaNum, ChaName, MapID, Detail
-- FROM RanLogS1.dbo.GSServerLogTH
-- ORDER BY LogID DESC;
