param([string]$OutputDirectory = (Join-Path $PSScriptRoot 'bin'))
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'

$assetsDir = Join-Path $PSScriptRoot 'assets'
$iconPath = Join-Path $assetsDir 'GSLauncher.ico'
if (-not (Test-Path $iconPath)) {
    $iconPath = Join-Path $PSScriptRoot '..\..\Basic\res\Basic.ico'
}

$extraArgs = @()
if (Test-Path $iconPath) { $extraArgs += "/win32icon:$iconPath" }

$heroPath = Join-Path $assetsDir 'hero-rebirth.jpg'
if (Test-Path $heroPath) { $extraArgs += "/resource:$heroPath,GSLauncher.hero-rebirth.jpg" }

$logoPath = Join-Path $assetsDir 'logo-mark.png'
if (Test-Path $logoPath) { $extraArgs += "/resource:$logoPath,GSLauncher.logo-mark.png" }

& $csc /nologo /target:winexe /platform:x64 /optimize+ /utf8output @extraArgs `
  /reference:System.Windows.Forms.dll `
  /reference:System.Drawing.dll `
  /reference:System.Web.Extensions.dll `
  /reference:System.Core.dll `
  /reference:System.dll `
  /out:"$OutputDirectory\Launcher.exe" `
  "$PSScriptRoot\Launcher.cs"
if ($LASTEXITCODE -ne 0) { throw 'GSLauncher compilation failed' }
Write-Host "Built: $OutputDirectory\Launcher.exe"
