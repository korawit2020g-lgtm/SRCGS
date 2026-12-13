#pragma once
namespace gscharacterdelete {
// Only numeric IDs are bound. Ownership/offline checks and the legacy soft-delete
// procedure share one transaction; never remove inventory or rebirth records here.
inline const char* Statement() {
    return R"GSDELETE(
SET NOCOUNT ON; SET XACT_ABORT ON;
DECLARE @ChaNum int = ?, @UserNum int = ?, @result int = -1;
DECLARE @reason varchar(64) = 'character_not_owned_or_deleted';
BEGIN TRY
 BEGIN TRANSACTION;
 IF EXISTS (SELECT 1 FROM dbo.ChaInfo WITH (UPDLOCK,HOLDLOCK)
            WHERE ChaNum=@ChaNum AND UserNum=@UserNum AND ChaDeleted=0)
 BEGIN
  IF EXISTS (SELECT 1 FROM dbo.ChaInfo WHERE ChaNum=@ChaNum AND ChaOnline<>0)
   SET @reason='character_online';
  ELSE
  BEGIN
   EXEC dbo.sp_delete_character @ChaNum=@ChaNum, @nReturn=@result OUTPUT;
   SET @reason=CASE WHEN @result IN (0,1,2) THEN 'soft_deleted'
                   WHEN @result=-2 THEN 'club_master' ELSE 'procedure_rejected' END;
  END;
 END;
 IF @result IN (0,1,2) COMMIT TRANSACTION;
 ELSE ROLLBACK TRANSACTION;
 SELECT @result AS DeleteResult,@reason AS DeleteReason;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
 RAISERROR('GS_CHARACTER_DELETE transaction failed',16,1);
END CATCH;
)GSDELETE";
}
}
