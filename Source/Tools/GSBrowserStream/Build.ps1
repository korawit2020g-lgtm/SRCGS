param([string]$OutputDirectory = (Join-Path $PSScriptRoot 'bin'))
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /target:exe /platform:x64 /optimize+ /utf8output `
  /reference:System.Drawing.dll `
  /reference:System.Web.Extensions.dll `
  /reference:System.Core.dll `
  /reference:System.dll `
  /out:"$OutputDirectory\GSBrowserStream.exe" `
  "$PSScriptRoot\GSBrowserStream.cs"
if ($LASTEXITCODE -ne 0) { throw 'GSBrowserStream compilation failed' }
Write-Host "Built: $OutputDirectory\GSBrowserStream.exe"
