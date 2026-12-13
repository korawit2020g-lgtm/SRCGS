param([string]$Label = 'current')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$vc = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717'
$sdk = 'C:\Program Files (x86)\Windows Kits\10'
$sdkVersion = '10.0.26100.0'
$env:INCLUDE = "$vc\include;$sdk\Include\$sdkVersion\ucrt;$sdk\Include\$sdkVersion\shared;$sdk\Include\$sdkVersion\um"
$env:LIB = "$vc\lib\x64;$sdk\Lib\$sdkVersion\ucrt\x64;$sdk\Lib\$sdkVersion\um\x64"
$out = Join-Path $PSScriptRoot 'MapListLuaDiagnostic'
New-Item -ItemType Directory -Path $out -Force | Out-Null
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /MD /EHsc (Join-Path $PSScriptRoot 'MapListLuaDiagnostic.cpp') "/Fo$out\diagnostic-$Label.obj" "/Fe$out\diagnostic-$Label.exe" (Join-Path $root '_Lib\x64\Release\LuaPlus.lib') /link /MACHINE:X64
if ($LASTEXITCODE -ne 0) { throw 'Diagnostic build failed.' }
& "$out\diagnostic-$Label.exe" 'D:\srcgs\Client EP9\Data\Glogic\mapslist.lua' 'D:\srcgs\Client EP9\Data\Glogic\mapslist.luc' 'D:\srcgs\Client_Player_x64\Data\Glogic\mapslist.luc'
exit $LASTEXITCODE
