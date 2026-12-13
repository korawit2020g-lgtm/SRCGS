param([Parameter(Mandatory=$true)][string]$ServerRoot)
$ErrorActionPreference = 'Stop'
$rootPath = (Resolve-Path -LiteralPath $ServerRoot).Path
$binaryRoot = Join-Path $PSScriptRoot 'Server'
$running = @(Get-Process | Where-Object { $_.ProcessName -match '(Agent|Cache|Login|Field)Server$' })
if ($running.Count) { throw 'Close Agent, both Caches, Login and Field before installing this package.' }
$plans = @()
$targets = @(
    @{ Name='AgentServer.exe'; Paths=@('AgentServer.exe') },
    @{ Name='FieldServer.exe'; Paths=@('FieldServer.exe') },
    @{ Name='LoginServer.exe'; Paths=@('LoginServer.exe') },
    @{ Name='CacheServer.exe'; Paths=@('CacheServer.exe','Cache7105\CacheServer.exe','Cache7106\CacheServer.exe') }
)
foreach ($entry in $targets) {
    $source = Join-Path $binaryRoot $entry.Name
    if (!(Test-Path -LiteralPath $source -PathType Leaf)) { throw "Missing package binary: $source" }
    foreach ($relative in $entry.Paths) {
        $target = Join-Path $rootPath $relative
        if (!(Test-Path -LiteralPath $target -PathType Leaf)) { continue }
        $plans += [PSCustomObject]@{Source=$source; Target=$target; Relative=$relative}
    }
}
if (!($plans | Where-Object Relative -eq 'AgentServer.exe')) { throw 'AgentServer.exe was not found in the specified server root.' }
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'build-info.json') -Raw | ConvertFrom-Json
foreach ($plan in $plans) {
    $key = 'Server/' + [IO.Path]::GetFileName($plan.Source)
    $expected = $manifest.sha256.PSObject.Properties[$key].Value
    if (!$expected -or (Get-FileHash -LiteralPath $plan.Source -Algorithm SHA256).Hash -ne $expected) { throw "Package hash mismatch: $key" }
}
$backupRoot = Join-Path $rootPath ('Backups\DisableShaper-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
foreach ($plan in $plans) {
    $saved = Join-Path $backupRoot $plan.Relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $saved) -Force | Out-Null
    Copy-Item -LiteralPath $plan.Target -Destination $saved
}
foreach ($plan in $plans) {
    Copy-Item -LiteralPath $plan.Source -Destination $plan.Target
    if ((Get-FileHash -LiteralPath $plan.Source).Hash -ne (Get-FileHash -LiteralPath $plan.Target).Hash) { throw "Installed hash mismatch: $($plan.Target)" }
    Write-Host "Updated: $($plan.Target)"
}
Write-Host "Backups: $backupRoot"
Write-Host 'Shaper creation and game access disabled. Magician remains available.'
Write-Host 'Restart Session, both Caches, then Field/Agent/Login using the existing shortcuts.'
