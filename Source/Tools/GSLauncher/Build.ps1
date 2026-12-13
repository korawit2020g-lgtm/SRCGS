param([string]$OutputDirectory = (Join-Path $PSScriptRoot 'bin'))
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$iconPath = Join-Path $PSScriptRoot '..\..\Basic\res\Basic.ico'
$iconArgs = @()
if (Test-Path $iconPath) { $iconArgs = @("/win32icon:$iconPath") }
& $csc /nologo /target:winexe /platform:x64 /optimize+ /utf8output @iconArgs `
  /reference:System.Windows.Forms.dll `
  /reference:System.Drawing.dll `
  /reference:System.Web.Extensions.dll `
  /reference:System.Core.dll `
  /reference:System.dll `
  /out:"$OutputDirectory\Launcher.exe" `
  "$PSScriptRoot\Launcher.cs"
if ($LASTEXITCODE -ne 0) { throw 'GSLauncher compilation failed' }
Write-Host "Built: $OutputDirectory\Launcher.exe"
