param(
    [Parameter(Mandatory=$true)][string]$ServerRoot,
    [switch]$CheckOnly
)
$ErrorActionPreference = 'Stop'
$taskRoot = (Resolve-Path -LiteralPath $ServerRoot).ProviderPath.TrimEnd('\')
if ($taskRoot -eq [IO.Path]::GetPathRoot($taskRoot).TrimEnd('\')) { throw 'Choose the server directory, not a drive root.' }
if (!(Test-Path -LiteralPath $taskRoot -PathType Container)) { throw 'Server root is not a directory.' }
$taskManifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'manifest.json') -Raw | ConvertFrom-Json
$taskPayload = @(
    [pscustomobject]@{ Source=(Join-Path $PSScriptRoot 'CacheControl.exe'); Hash=$taskManifest.ControllerSHA256 },
    [pscustomobject]@{ Source=(Join-Path $PSScriptRoot 'Worker\CacheServer.exe'); Hash=$taskManifest.WorkerSHA256 }
)
foreach ($taskFile in $taskPayload) {
    if (!(Test-Path -LiteralPath $taskFile.Source -PathType Leaf)) { throw "Missing payload: $($taskFile.Source)" }
    if ((Get-FileHash -LiteralPath $taskFile.Source -Algorithm SHA256).Hash -ne $taskFile.Hash) { throw "Payload checksum mismatch: $($taskFile.Source)" }
}
$taskDestinations = @([pscustomobject]@{ Source=$taskPayload[0].Source; Destination=(Join-Path $taskRoot 'CacheControl.exe'); Relative='CacheControl.exe'; Hash=$taskPayload[0].Hash })
foreach ($taskRole in @(@{Name='Cache7105';Type=6;Port=7105},@{Name='Cache7106';Type=10;Port=7106})) {
    $taskFolder = Join-Path $taskRoot $taskRole.Name
    foreach ($taskRequired in @('CacheServer.exe','cfg\CacheServer.xml','country.luc','param.ini','Data\Glogic\UseFeatures_gs.luc')) {
        if (!(Test-Path -LiteralPath (Join-Path $taskFolder $taskRequired) -PathType Leaf)) { throw "Missing existing server file: $taskFolder\$taskRequired. Prepare both Cache directories first." }
    }
    $taskSettings = [Xml.XmlReaderSettings]::new()
    $taskSettings.DtdProcessing = [Xml.DtdProcessing]::Prohibit
    $taskSettings.XmlResolver = $null
    $taskDoc = [Xml.XmlDocument]::new()
    $taskDoc.XmlResolver = $null
    $taskReader = [Xml.XmlReader]::Create((Join-Path $taskFolder 'cfg\CacheServer.xml'),$taskSettings)
    try { $taskDoc.Load($taskReader) } finally { $taskReader.Dispose() }
    $taskType = $taskDoc.SelectNodes('/RAN_SERVER/SERVER_TYPE')
    $taskPort = $taskDoc.SelectNodes('/RAN_SERVER/SERVICE_PORT')
    if ($taskType.Count -ne 1 -or $taskPort.Count -ne 1 -or $taskType[0].InnerText.Trim() -ne [string]$taskRole.Type -or $taskPort[0].InnerText.Trim() -ne [string]$taskRole.Port) {
        throw "Role/config mismatch in $($taskRole.Name). No files were replaced."
    }
    $taskDestinations += [pscustomobject]@{ Source=$taskPayload[1].Source; Destination=(Join-Path $taskFolder 'CacheServer.exe'); Relative=($taskRole.Name+'\CacheServer.exe'); Hash=$taskPayload[1].Hash }
}
$taskProcesses = @(Get-CimInstance Win32_Process | Where-Object { $_.Name -in @('CacheServer.exe','CacheControl.exe') })
if ($taskProcesses.Count -gt 0) { throw 'Stop and close all CacheServer/CacheControl programs before installation. No process will be terminated by this installer.' }
if ($CheckOnly) { Write-Output 'Preflight PASS. No files changed and no servers started.'; return }
$taskPending = @($taskDestinations | Where-Object { !(Test-Path -LiteralPath $_.Destination) -or (Get-FileHash -LiteralPath $_.Destination -Algorithm SHA256).Hash -ne $_.Hash })
if ($taskPending.Count -eq 0) { Write-Output 'Already installed with matching checksums. No files changed.'; return }
$taskStamp = [DateTime]::Now.ToString('yyyyMMdd-HHmmss-fff',[Globalization.CultureInfo]::InvariantCulture)
$taskBackup = Join-Path $taskRoot ('Backups\CacheControl-'+$taskStamp)
New-Item -ItemType Directory -Path $taskBackup | Out-Null
$taskChanges = @()
foreach ($taskEntry in $taskPending) {
    $taskPreviousHash = if (Test-Path -LiteralPath $taskEntry.Destination) { (Get-FileHash -LiteralPath $taskEntry.Destination -Algorithm SHA256).Hash } else { $null }
    if ($taskPreviousHash -eq $taskEntry.Hash) { continue }
    $taskSaved = $null
    if ($taskPreviousHash) {
        $taskSaved = Join-Path $taskBackup $taskEntry.Relative
        New-Item -ItemType Directory -Path (Split-Path -Parent $taskSaved) -Force | Out-Null
        Copy-Item -LiteralPath $taskEntry.Destination -Destination $taskSaved
        if ((Get-FileHash -LiteralPath $taskSaved -Algorithm SHA256).Hash -ne $taskPreviousHash) { throw 'Backup verification failed; destination not overwritten.' }
    }
    Copy-Item -LiteralPath $taskEntry.Source -Destination $taskEntry.Destination -Force
    if ((Get-FileHash -LiteralPath $taskEntry.Destination -Algorithm SHA256).Hash -ne $taskEntry.Hash) { throw "Installed checksum mismatch: $($taskEntry.Destination)" }
    $taskChanges += [pscustomobject]@{ Path=$taskEntry.Destination; Backup=$taskSaved; BeforeSHA256=$taskPreviousHash; AfterSHA256=$taskEntry.Hash }
    # Persist after each copy so interrupted installs still have a recovery record.
    $taskChanges | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $taskBackup 'changes.json') -Encoding utf8
}
Write-Output "Installed: $taskRoot\CacheControl.exe"
Write-Output "Verified backups: $taskBackup"
Write-Output 'Config, DLLs, Data and SQL were not changed. No servers were started.'
