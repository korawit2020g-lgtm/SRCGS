param([string]$OutputDirectory = (Join-Path $PSScriptRoot 'bin'))
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /target:exe /platform:x64 /optimize+ /utf8output `
  /reference:System.Data.dll `
  /reference:System.Web.Extensions.dll `
  /reference:System.Core.dll `
  /reference:System.dll `
  /out:"$OutputDirectory\GSWebServer.exe" `
  "$PSScriptRoot\GSWebServer.cs"
if ($LASTEXITCODE -ne 0) { throw 'GSWebServer compilation failed' }
Write-Host "Built: $OutputDirectory\GSWebServer.exe"
