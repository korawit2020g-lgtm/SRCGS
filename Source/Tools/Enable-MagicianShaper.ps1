param([Parameter(Mandatory=$true)][string]$ServerRoot)
$ErrorActionPreference = 'Stop'
$rootPath = (Resolve-Path -LiteralPath $ServerRoot).Path
$toolPath = Join-Path $PSScriptRoot 'EnableNewClasses.exe'
if (!(Test-Path -LiteralPath $toolPath -PathType Leaf)) { throw "Missing tool: $toolPath" }
$relativePaths = @('Data\GLogic\glogic.rcc', 'Data\GLogic\default.charclass', 'Data\GLogicServer\default.charclass')
$inputs = @($relativePaths | ForEach-Object {
    $path = Join-Path $rootPath $_
    if (Test-Path -LiteralPath $path -PathType Leaf) { $path }
})
if ($inputs.Count -eq 0) { throw "No character configuration found in $rootPath\Data" }
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$backupRoot = Join-Path $rootPath "Backups\MagicianShaper-$stamp"
$plans = @()
foreach ($inputPath in $inputs) {
    $relative = $inputPath.Substring($rootPath.Length).TrimStart('\')
    $backup = Join-Path $backupRoot $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
    Copy-Item -LiteralPath $inputPath -Destination $backup
    $prepared = "$backup.enabled"
    $mode = 'loose'
    if ([IO.Path]::GetExtension($inputPath) -eq '.rcc') { $mode = 'archive' }
    & $toolPath $mode $inputPath $prepared
    if ($LASTEXITCODE -ne 0) { throw "Preparation failed for $inputPath. Originals have not been replaced." }
    $plans += [PSCustomObject]@{Input=$inputPath; Prepared=$prepared}
}
foreach ($plan in $plans) {
    Copy-Item -LiteralPath $plan.Prepared -Destination $plan.Input
    Write-Host "Updated: $($plan.Input)"
}
Write-Host "Backups: $backupRoot"
Write-Host 'Magician and Shaper enabled. Existing level requirements retained. Restart servers after applying.'
