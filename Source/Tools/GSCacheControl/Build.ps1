param([string]$OutputDirectory=(Join-Path $PSScriptRoot 'bin'))
$ErrorActionPreference = 'Stop'
$taskBin = $OutputDirectory
New-Item -ItemType Directory -Path $taskBin -Force | Out-Null
$taskCompiler = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $taskCompiler /nologo /target:winexe /platform:x64 /optimize+ /utf8output /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:System.Xml.dll /reference:System.Core.dll /reference:System.dll /out:"$taskBin\CacheControl.exe" "$PSScriptRoot\CacheControl.cs" "$PSScriptRoot\SelfTests.cs"
if ($LASTEXITCODE -ne 0) { throw 'CacheControl compilation failed' }
