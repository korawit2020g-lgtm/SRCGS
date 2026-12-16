param(
    [string]$BinDir = (Join-Path $PSScriptRoot "_Bin\x64\Release"),
    [string]$OutRoot = "D:\srcgs",
    [switch]$UpdatePlayerClient
)

$ErrorActionPreference = "Stop"

$editDir   = Join-Path $OutRoot "01. Client_Edit_x64"
$serverDir = Join-Path $OutRoot "02. Server_Update_x64"
$clientDir = Join-Path $OutRoot "03. Client_Release_x64"

New-Item -ItemType Directory -Force -Path $editDir   | Out-Null
New-Item -ItemType Directory -Force -Path $serverDir | Out-Null
New-Item -ItemType Directory -Force -Path $clientDir | Out-Null

$serverFiles = @(
    "AgentServer.exe",
    "FieldServer.exe",
    "LoginServer.exe",
    "SessionServer.exe",
    "CacheServer.exe",
    "BugTrap-x64.dll",
    "tbb.dll",
    "tbbmalloc.dll",
    "tbbmalloc_proxy.dll",
    "VCRUNTIME140.dll"
)

$clientFiles = @(
    "Game.exe",
    "Emulator.exe",
    "BugTrap-x64.dll",
    "D3DCompiler_43.dll",
    "D3DX9_43.dll",
    "PhysX3_x64.dll",
    "PhysX3Common_x64.dll",
    "PhysX3Cooking_x64.dll",
    "tbb.dll",
    "tbbmalloc.dll",
    "tbbmalloc_proxy.dll",
    "VCRUNTIME140.dll"
)

Write-Host "Packaging Server binaries -> $serverDir"
foreach ($f in $serverFiles) {
    $src = Join-Path $BinDir $f
    if (Test-Path $src) {
        Copy-Item -Path $src -Destination (Join-Path $serverDir $f) -Force
    } else {
        Write-Warning "Missing server binary: $src"
    }
}

$cacheControlExe = Join-Path $PSScriptRoot "Tools\GSCacheControl\bin\CacheControl.exe"
if (Test-Path $cacheControlExe) {
    Copy-Item -Path $cacheControlExe -Destination (Join-Path $serverDir "CacheControl.exe") -Force
} else {
    Write-Warning "Missing CacheControl.exe: $cacheControlExe"
}

$geoIpSrc = Join-Path $PSScriptRoot "RanStatistics\Bin\GeoIP.dat"
if (Test-Path $geoIpSrc) {
    Copy-Item -Path $geoIpSrc -Destination (Join-Path $serverDir "cVerGeo.dat") -Force
} else {
    Write-Warning "Missing GeoIP.dat: $geoIpSrc"
}

Write-Host "Packaging Client binaries -> $clientDir"
foreach ($f in $clientFiles) {
    $src = Join-Path $BinDir $f
    if (Test-Path $src) {
        Copy-Item -Path $src -Destination (Join-Path $clientDir $f) -Force
    } else {
        Write-Warning "Missing client binary: $src"
    }
}

$launcherExe = Join-Path $PSScriptRoot "Tools\GSLauncher\bin\Launcher.exe"
$launcherCfg = Join-Path $PSScriptRoot "Tools\GSLauncher\launcher.json"
if (Test-Path $launcherExe) {
    Copy-Item -Path $launcherExe -Destination (Join-Path $clientDir "Launcher.exe") -Force
}
if ((Test-Path $launcherCfg) -and -not (Test-Path (Join-Path $clientDir "launcher.json"))) {
    Copy-Item -Path $launcherCfg -Destination (Join-Path $clientDir "launcher.json") -Force
}

$customEffectsSrc = Join-Path $PSScriptRoot "Tools\CustomEffects"
if (Test-Path $customEffectsSrc) {
    $clientEffectsDir = Join-Path $clientDir "Data\GUI\CustomEffects"
    New-Item -ItemType Directory -Force -Path $clientEffectsDir | Out-Null
    Copy-Item -Path (Join-Path $customEffectsSrc "*") -Destination $clientEffectsDir -Force
    Write-Host "Packaged CustomEffects -> $clientEffectsDir"
}

if ($UpdatePlayerClient) {
    $playerClientDir = Join-Path $OutRoot "04. Client_Player_Test_x64"
    $gameExe = Join-Path $BinDir "Game.exe"
    if ((Test-Path $playerClientDir) -and (Test-Path $gameExe)) {
        try {
            Copy-Item -Path $gameExe -Destination (Join-Path $playerClientDir "Game.exe") -Force
            Write-Host "Updated $playerClientDir\Game.exe"
        } catch {
            Write-Warning "Skipped updating $playerClientDir\Game.exe (currently running)"
        }
    }
    if ((Test-Path $playerClientDir) -and (Test-Path $customEffectsSrc)) {
        $playerEffectsDir = Join-Path $playerClientDir "Data\GUI\CustomEffects"
        New-Item -ItemType Directory -Force -Path $playerEffectsDir | Out-Null
        Copy-Item -Path (Join-Path $customEffectsSrc "*") -Destination $playerEffectsDir -Force
        Write-Host "Updated $playerEffectsDir"
    }
}

$itemEditExe = Join-Path $BinDir "ItemEdit.exe"
if (Test-Path $itemEditExe) {
    $toolsOut = $editDir
    New-Item -ItemType Directory -Force -Path $toolsOut | Out-Null
    Copy-Item -Path $itemEditExe -Destination (Join-Path $toolsOut "ItemEdit.exe") -Force
    foreach ($dll in @("BugTrap-x64.dll","D3DCompiler_43.dll","D3DX9_43.dll","PhysX3_x64.dll","PhysX3Common_x64.dll","PhysX3Cooking_x64.dll","tbb.dll","tbbmalloc.dll","tbbmalloc_proxy.dll","VCRUNTIME140.dll")) {
        $dsrc = Join-Path $BinDir $dll
        if (Test-Path $dsrc) { Copy-Item -Path $dsrc -Destination (Join-Path $toolsOut $dll) -Force }
    }
    Write-Host "Packaged ItemEdit.exe -> $toolsOut"
}

Write-Host "Done packaging into 01..04 under $OutRoot"
