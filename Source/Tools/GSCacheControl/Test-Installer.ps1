param([Parameter(Mandatory=$true)][string]$Package)
$ErrorActionPreference = 'Stop'
$taskRoot = Join-Path ([IO.Path]::GetTempPath()) ('CacheControl-install-test-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $taskRoot | Out-Null
Write-Output "Fixtures retained: $taskRoot"
foreach ($taskRole in @(@{Name='Cache7105';Type=6;Port=7105},@{Name='Cache7106';Type=10;Port=7106})) {
    $taskFolder=Join-Path $taskRoot $taskRole.Name
    New-Item -ItemType Directory -Path (Join-Path $taskFolder 'cfg'),(Join-Path $taskFolder 'Data\Glogic') | Out-Null
    foreach ($taskFile in @('CacheServer.exe','country.luc','param.ini','Data\Glogic\UseFeatures_gs.luc')) {
        [IO.File]::WriteAllText((Join-Path $taskFolder $taskFile),('fixture: '+$taskRole.Name+' '+$taskFile))
    }
    $taskXml=[Xml.XmlDocument]::new()
    $taskXml.LoadXml('<RAN_SERVER><SERVER_TYPE>'+[string]$taskRole.Type+'</SERVER_TYPE><SERVICE_PORT>'+[string]$taskRole.Port+'</SERVICE_PORT><SESSION_SERVER IP="127.0.0.1" PORT="4003" /></RAN_SERVER>')
    $taskXml.Save((Join-Path $taskFolder 'cfg\CacheServer.xml'))
}
function Get-FixtureDataHashes {
    @(Get-ChildItem -LiteralPath $taskRoot -Recurse -File | Where-Object { $_.Extension -ne '.exe' -and $_.FullName -notmatch '\\Backups\\' } | Sort-Object FullName | ForEach-Object { (Get-FileHash -LiteralPath $_.FullName).Hash }) -join ','
}
$taskBeforeData=Get-FixtureDataHashes
$taskOldExeHash=@(foreach($taskName in @('Cache7105','Cache7106')) { (Get-FileHash -LiteralPath (Join-Path $taskRoot ($taskName+'\CacheServer.exe'))).Hash })
& (Join-Path $Package 'Install-CacheControl.ps1') -ServerRoot $taskRoot -CheckOnly
if (Test-Path -LiteralPath (Join-Path $taskRoot 'CacheControl.exe')) { throw 'CheckOnly changed files' }
Write-Output 'PASS CheckOnly performs no writes'
$taskBadCfg=Join-Path $taskRoot 'Cache7105\cfg\CacheServer.xml'
$taskXml=[Xml.XmlDocument]::new(); $taskXml.Load($taskBadCfg); $taskXml.SelectSingleNode('/RAN_SERVER/SERVER_TYPE').InnerText='10'; $taskXml.Save($taskBadCfg)
$taskRejected=$false
try { & (Join-Path $Package 'Install-CacheControl.ps1') -ServerRoot $taskRoot -CheckOnly } catch { $taskRejected=$true }
if (!$taskRejected) { throw 'Bad role was accepted' }
if ((Get-FileHash -LiteralPath (Join-Path $taskRoot 'Cache7105\CacheServer.exe')).Hash -ne $taskOldExeHash[0]) { throw 'Rejected preflight replaced executable' }
$taskXml.SelectSingleNode('/RAN_SERVER/SERVER_TYPE').InnerText='6'; $taskXml.Save($taskBadCfg)
Write-Output 'PASS invalid role fails before replacement'
& (Join-Path $Package 'Install-CacheControl.ps1') -ServerRoot $taskRoot
if ((Get-FixtureDataHashes) -ne $taskBeforeData) { throw 'Installer changed config/data' }
$taskManifest=Get-Content -LiteralPath (Join-Path $Package 'manifest.json') -Raw | ConvertFrom-Json
foreach($taskName in @('Cache7105','Cache7106')) {
    if ((Get-FileHash -LiteralPath (Join-Path $taskRoot ($taskName+'\CacheServer.exe'))).Hash -ne $taskManifest.WorkerSHA256) { throw 'Worker hash mismatch' }
}
$taskBackup=(Get-ChildItem -LiteralPath (Join-Path $taskRoot 'Backups') -Directory | Select-Object -First 1).FullName
for($taskI=0;$taskI -lt 2;$taskI++) {
    $taskName=@('Cache7105','Cache7106')[$taskI]
    if ((Get-FileHash -LiteralPath (Join-Path $taskBackup ($taskName+'\CacheServer.exe'))).Hash -ne $taskOldExeHash[$taskI]) { throw 'Original backup mismatch' }
}
Write-Output 'PASS installation hashes, preserved originals, config and data unchanged'
$taskBackupCount=@(Get-ChildItem -LiteralPath (Join-Path $taskRoot 'Backups') -Directory).Count
& (Join-Path $Package 'Install-CacheControl.ps1') -ServerRoot $taskRoot
if (@(Get-ChildItem -LiteralPath (Join-Path $taskRoot 'Backups') -Directory).Count -ne $taskBackupCount) { throw 'No-op reinstall created extra backup' }
Write-Output 'PASS identical reinstall is a no-op'
