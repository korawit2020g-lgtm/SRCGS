/* Create NEW server-only AI accounts and native characters. Run after 01 in the GAME database.
   Schema checks run before inserts. Existing users/characters are never reused or modified.
   Default pool: thirteen of each of eight native jobs for each sex = 208 accounts/characters.
   Set @Apply=1 only on the intended TEST server after reviewing the preview. */
SET NOCOUNT ON; SET XACT_ABORT ON;
DECLARE @Apply bit=0,@UserDatabase sysname=N'RanUser',@ServerGroup int=3,@CopiesPerJobSex int=13,@Level int=245;
DECLARE @Prefix varchar(8)='GSF_';
IF OBJECT_ID(N'dbo.GSFarmAccounts',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL OR
   OBJECT_ID(N'dbo.sp_CreateNewCharacter',N'P') IS NULL OR DB_ID(@UserDatabase) IS NULL
BEGIN RAISERROR('Select the GAME database, install 01 and set the actual USER database.',16,1); RETURN; END;
IF @CopiesPerJobSex<1 OR @CopiesPerJobSex>32 OR @Level<235 OR @Level>260 OR @ServerGroup<1
BEGIN RAISERROR('Invalid pool settings. Allowed 1..32 copies/job/sex and level 235..260.',16,1); RETURN; END;
DECLARE @ExpectedParameters TABLE(Name sysname);
INSERT @ExpectedParameters VALUES(N'@dwUserNum'),(N'@dwSvrNum'),(N'@szName'),(N'@emTribe'),(N'@emClass'),
 (N'@wSchool'),(N'@wHair'),(N'@wFace'),(N'@nLiving'),(N'@nBirght'),(N'@wLevel'),(N'@lnMoney'),
 (N'@wDex'),(N'@wInt'),(N'@wStr'),(N'@sPow'),(N'@wSpi'),(N'@wSta'),(N'@wStatsPoint'),(N'@wAP'),
 (N'@WDP'),(N'@wPA'),(N'@wSA'),(N'@lnExperience'),(N'@dwSkillPoint'),(N'@dwHP'),(N'@dwMP'),
 (N'@dwSP'),(N'@wPK'),(N'@dwStartMapID'),(N'@dwStartGate'),(N'@fStartPosX'),(N'@fStartPosY'),
 (N'@fStartPosZ'),(N'@wHairColor'),(N'@wSex'),(N'@lnReExp'),(N'@nReturn');
IF EXISTS(SELECT 1 FROM @ExpectedParameters x LEFT JOIN sys.parameters p
          ON p.object_id=OBJECT_ID(N'dbo.sp_CreateNewCharacter') AND p.name=x.Name WHERE p.name IS NULL)
BEGIN RAISERROR('Native sp_CreateNewCharacter contract differs; provisioning stopped without changes.',16,1); RETURN; END;
CREATE TABLE #UserColumns(Name sysname,TypeName sysname,MaxLength int,Nullable bit,IdentityColumn bit,HasDefault bit);
DECLARE @sql nvarchar(max)=N'INSERT #UserColumns SELECT c.name,t.name,c.max_length,c.is_nullable,c.is_identity,
 CASE WHEN c.default_object_id<>0 THEN 1 ELSE 0 END FROM '+QUOTENAME(@UserDatabase)+N'.sys.columns c
 JOIN '+QUOTENAME(@UserDatabase)+N'.sys.types t ON t.user_type_id=c.user_type_id
 JOIN '+QUOTENAME(@UserDatabase)+N'.sys.tables o ON o.object_id=c.object_id
 JOIN '+QUOTENAME(@UserDatabase)+N'.sys.schemas s ON s.schema_id=o.schema_id WHERE s.name=''dbo'' AND o.name=''GSUserInfo'';';
EXEC sys.sp_executesql @sql;
IF EXISTS(SELECT 1 FROM (SELECT N'UserNum' n UNION ALL SELECT N'UserID' UNION ALL SELECT N'UserPass'
 UNION ALL SELECT N'UserType' UNION ALL SELECT N'UserAvailable' UNION ALL SELECT N'UserBlock' UNION ALL SELECT N'UserLoginState') x
 LEFT JOIN #UserColumns c ON c.Name=x.n WHERE c.Name IS NULL) OR
 NOT EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserNum' AND IdentityColumn=1) OR
 NOT EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserID' AND TypeName IN(N'varchar',N'nvarchar',N'char',N'nchar') AND (MaxLength<0 OR MaxLength>=12)) OR
 NOT EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserPass' AND TypeName IN(N'varchar',N'nvarchar',N'char',N'nchar') AND (MaxLength<0 OR MaxLength>=32))
BEGIN RAISERROR('GSUserInfo requires compatible identity UserNum and standard login fields. No changes applied.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM #UserColumns WHERE Nullable=0 AND IdentityColumn=0 AND HasDefault=0
          AND Name NOT IN(N'UserID',N'UserPass',N'UserPass2',N'UserName',N'UserEmail',N'UserType',N'UserAvailable',N'UserBlock',N'UserLoginState'))
BEGIN
 SELECT Name,TypeName,MaxLength FROM #UserColumns WHERE Nullable=0 AND IdentityColumn=0 AND HasDefault=0
 AND Name NOT IN(N'UserID',N'UserPass',N'UserPass2',N'UserName',N'UserEmail',N'UserType',N'UserAvailable',N'UserBlock',N'UserLoginState');
 RAISERROR('Additional required account columns need explicit native defaults. No accounts were created.',16,1); RETURN;
END;
CREATE TABLE #Pool(UserID varchar(20) PRIMARY KEY,CharName varchar(33),Job int,Sex tinyint,School tinyint,UserNum int NULL,ChaNum int NULL);
DECLARE @jobs TABLE(JobNumber int,MaleClass int,FemaleClass int);
INSERT @jobs VALUES(0,1,64),(1,2,128),(2,256,4),(3,512,8),(4,16,32),(5,1024,2048),(6,4096,8192),(7,16384,32768);
DECLARE @copy int=1;
WHILE @copy<=@CopiesPerJobSex
BEGIN
 INSERT #Pool(UserID,CharName,Job,Sex,School)
 SELECT @Prefix+CASE WHEN sex.n=0 THEN 'M' ELSE 'W' END+CONVERT(varchar(1),j.JobNumber)+'_'+RIGHT('00'+CONVERT(varchar(2),@copy),2),
        'Farm'+CASE WHEN sex.n=0 THEN 'M' ELSE 'W' END+CONVERT(varchar(1),j.JobNumber)+'_'+RIGHT('00'+CONVERT(varchar(2),@copy),2),
        CASE WHEN sex.n=0 THEN j.MaleClass ELSE j.FemaleClass END,sex.n,(j.JobNumber+@copy)%3
 FROM @jobs j CROSS JOIN(SELECT 0 n UNION ALL SELECT 1)sex;
 SET @copy=@copy+1;
END;
SELECT UserID,CharName,Job AS NativeClassMask,Sex,School,@Level AS NativeLevel FROM #Pool ORDER BY Sex,Job,UserID;
IF @Apply<>1 BEGIN PRINT 'Preview only. Review values, then set @Apply=1 on the intended TEST server.'; RETURN; END;
DECLARE @Columns nvarchar(max)=N'[UserID],[UserPass],[UserType],[UserAvailable],[UserBlock],[UserLoginState]';
DECLARE @Values nvarchar(max)=N'@id,@pass,0,0,0,0';
IF EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserPass2')
BEGIN
 SET @Columns+=N',[UserPass2]';
 IF EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserPass2' AND TypeName=N'varbinary' AND (MaxLength=-1 OR MaxLength>=70))
  SET @Values+=N',PWDENCRYPT(@pass)';
 ELSE IF EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserPass2' AND TypeName IN(N'varchar',N'nvarchar',N'char',N'nchar') AND (MaxLength=-1 OR MaxLength>=32))
  SET @Values+=N',@pass';
 ELSE
 BEGIN RAISERROR('Unsupported UserPass2 type or length. No accounts created.',16,1); RETURN; END;
END;
IF EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserName') BEGIN SET @Columns+=N',[UserName]';SET @Values+=N',@id';END;
IF EXISTS(SELECT 1 FROM #UserColumns WHERE Name=N'UserEmail') BEGIN SET @Columns+=N',[UserEmail]';SET @Values+=N',@email';END;
DECLARE @InsertUser nvarchar(max)=N'IF EXISTS(SELECT 1 FROM '+QUOTENAME(@UserDatabase)+N'.dbo.GSUserInfo WITH(UPDLOCK,HOLDLOCK) WHERE UserID=@id)
 RAISERROR(''An AI ID already exists. This script never overwrites accounts.'',16,1);
 INSERT '+QUOTENAME(@UserDatabase)+N'.dbo.GSUserInfo('+@Columns+N') VALUES('+@Values+N'); SET @out=CONVERT(int,SCOPE_IDENTITY());';
DECLARE @uid varchar(20),@name varchar(33),@job int,@sex tinyint,@school tinyint,@user int,@cha bigint,@password varchar(32),@email varchar(64),@lock int;
DECLARE @Stage nvarchar(40)=N'prepare';
DECLARE pool CURSOR LOCAL FAST_FORWARD FOR SELECT UserID,CharName,Job,Sex,School FROM #Pool ORDER BY Sex,Job,UserID;
BEGIN TRY
 BEGIN TRAN;
 EXEC @lock=sys.sp_getapplock @Resource=N'GSFarmAccountsProvision',@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=10000;
 IF @lock<0 RAISERROR('Another provisioning operation is running.',16,1);
 OPEN pool;FETCH NEXT FROM pool INTO @uid,@name,@job,@sex,@school;
 WHILE @@FETCH_STATUS=0
 BEGIN
  IF EXISTS(SELECT 1 FROM dbo.ChaInfo WITH(UPDLOCK,HOLDLOCK) WHERE ChaName=@name)
      RAISERROR('An AI character name already exists. No characters will be overwritten.',16,1);
  SET @password=REPLACE(CONVERT(varchar(36),NEWID()),'-',''); SET @email=@uid+'@invalid.local'; SET @user=0;
  SET @Stage=N'insert_user';
  EXEC sys.sp_executesql @InsertUser,N'@id varchar(20),@pass varchar(32),@email varchar(64),@out int OUTPUT',@uid,@password,@email,@user OUTPUT;
  IF @user<=0 RAISERROR('New account identity was not returned.',16,1);
  SET @cha=0;
  SET @Stage=N'create_character';
  EXEC dbo.sp_CreateNewCharacter @dwUserNum=@user,@dwSvrNum=@ServerGroup,@szName=@name,@emTribe=0,@emClass=@job,
    @wSchool=@school,@wHair=0,@wFace=0,@nLiving=0,@nBirght=0,@wLevel=@Level,@lnMoney=0,
    @wDex=10,@wInt=10,@wStr=10,@sPow=10,@wSpi=10,@wSta=10,@wStatsPoint=0,@wAP=0,@WDP=0,@wPA=0,@wSA=0,
    @lnExperience=0,@dwSkillPoint=0,@dwHP=1000,@dwMP=1000,@dwSP=1000,@wPK=0,@dwStartMapID=22,@dwStartGate=0,
    @fStartPosX=0,@fStartPosY=0,@fStartPosZ=0,@wHairColor=0,@wSex=@sex,@lnReExp=0,@nReturn=@cha OUTPUT;
  IF @cha<=0 OR @cha>2147483647 RAISERROR('Native character creation failed; the full pool transaction will roll back.',16,1);
  IF NOT EXISTS(SELECT 1 FROM dbo.ChaInfo WHERE ChaNum=CONVERT(int,@cha) AND UserNum=@user AND ChaClass=@job AND ChaSex=@sex AND ChaOnline=0)
      RAISERROR('Created character does not match its isolated account/class/sex.',16,1);
  INSERT dbo.GSFarmAccounts(ChaNum,UserNum,CharClass,Sex) VALUES(CONVERT(int,@cha),@user,@job,@sex);
  UPDATE #Pool SET UserNum=@user,ChaNum=CONVERT(int,@cha) WHERE UserID=@uid;
  FETCH NEXT FROM pool INTO @uid,@name,@job,@sex,@school;
 END;
 CLOSE pool;DEALLOCATE pool;
 COMMIT TRAN;
 SELECT UserID,CharName,UserNum,ChaNum,Job,Sex FROM #Pool ORDER BY Sex,Job,UserID;
 PRINT 'Dedicated blocked Farm accounts created. No passwords are returned or needed by Field.';
END TRY
BEGIN CATCH
 IF CURSOR_STATUS('local','pool')>=0 CLOSE pool;
 IF CURSOR_STATUS('local','pool')>-3 DEALLOCATE pool;
 IF @@TRANCOUNT>0 ROLLBACK TRAN;
 DECLARE @message nvarchar(2048)=ERROR_MESSAGE(), @ErrorProcedure nvarchar(128)=COALESCE(ERROR_PROCEDURE(),N'<batch>'), @ErrorLine int=ERROR_LINE();
 RAISERROR('Stage=%s Procedure=%s Line=%d: %s',16,1,@Stage,@ErrorProcedure,@ErrorLine,@message);
END CATCH;
