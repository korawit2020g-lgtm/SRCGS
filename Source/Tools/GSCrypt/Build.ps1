$ErrorActionPreference = 'Stop'
$project = $PSScriptRoot
$sourceRoot = [IO.Path]::GetFullPath((Join-Path $project '..\..'))
$vcRoot = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717'
$sdkRoot = 'C:\Program Files (x86)\Windows Kits\10'
$sdkVersion = '10.0.26100.0'
$env:INCLUDE = "$vcRoot\include;$vcRoot\atlmfc\include;$sdkRoot\Include\$sdkVersion\ucrt;$sdkRoot\Include\$sdkVersion\shared;$sdkRoot\Include\$sdkVersion\um"
$env:LIB = "$vcRoot\lib\x64;$vcRoot\atlmfc\lib\x64;$sdkRoot\Lib\$sdkVersion\ucrt\x64;$sdkRoot\Lib\$sdkVersion\um\x64;$sourceRoot\_Lib\x64\Release"
$env:LIB += ";$sourceRoot\..\RanThirdParty\boost_1_56\stage-v145-x64\lib"
$cl = "$vcRoot\bin\Hostx64\x64\cl.exe"
$rc = "$sdkRoot\bin\$sdkVersion\x64\rc.exe"
$build = Join-Path $project 'build'
$bin = Join-Path $project 'bin'
New-Item -ItemType Directory -Path $build,$bin -Force | Out-Null
Push-Location $build
try {
    & $rc /nologo /fo 'GSCrypt.res' "$project\GSCrypt.rc"
    if ($LASTEXITCODE) { throw 'Resource build failed' }
    & $cl /nologo /MD /O2 /D_CRT_SECURE_NO_WARNINGS /c "$sourceRoot\=zlib\zip.c" "$sourceRoot\=zlib\unzip.c" "$sourceRoot\=zlib\ioapi.c" "$sourceRoot\=zlib\iowin32.c"
    if ($LASTEXITCODE) { throw 'Minizip build failed' }
    # Compile the unchanged codec bodies individually instead of pulling the
    # engine's unity object (which also initializes rendering/physics globals).
    $codecDirectory = "$sourceRoot\EngineLib\DxTools"
    $latin = [Text.Encoding]::GetEncoding(28591)
    foreach ($file in @('PrivateResource.cpp','EncryptDataDef.cpp')) {
        $text = [IO.File]::ReadAllText("$codecDirectory\$file",$latin)
        $text = $text.Replace('#include "pch.h"',"#include `"$project/CodecPch.h`"")
        $text = $text.Replace('#include "DebugSet.h"','// Unused rendering debug header omitted for standalone codec build.')
        $text = $text.Replace('#include "../../',"#include `"$sourceRoot/")
        [IO.File]::WriteAllText("$build\$file",$text,$latin)
    }
    $common = @('/nologo','/MD','/O2','/EHsc','/std:c++17','/utf-8','/wd4828','/D_AFXDLL','/D_WIN32_WINNT=0x0601','/D_CRT_SECURE_NO_WARNINGS',"/I$sourceRoot","/I$codecDirectory","/I$sourceRoot\..\RanThirdParty\boost_1_56",'/c')
    & $cl @common /D_HAS_AUTO_PTR_ETC=1 PrivateResource.cpp EncryptDataDef.cpp
    if ($LASTEXITCODE) { throw 'Standalone GS codec build failed' }
    & $cl @common "$project\CryptCore.cpp" "$project\SelfTest.cpp"
    if ($LASTEXITCODE) { throw 'Core build failed' }
    foreach ($app in @('CryptionRCC','FileCrypt')) {
        $appArgs = $common + @("/Fo$app.obj")
        if ($app -eq 'CryptionRCC') { $appArgs += '/DRCC_APP' }
        & $cl @appArgs "$project\CryptApp.cpp"
        if ($LASTEXITCODE) { throw "$app compilation failed" }
        # These stale x86 autolink directives are inherited from the engine PCH;
        # neither physics nor anti-cheat is used by the private-resource codecs.
        $unused = @('PhysX3Common_x86.lib','PhysX3Cooking_x86.lib','PhysX3Extensions.lib','PhysX3_x86.lib','PhysXProfileSDK.lib') | ForEach-Object { "/NODEFAULTLIB:../../RanThirdParty/PhysX_3_2/Lib/win32/$_" }
        $unused += '/NODEFAULTLIB:../=nProtect/ggsrv30lib_x86_MD.lib'
        & "$vcRoot\bin\Hostx64\x64\link.exe" /nologo /LTCG /SUBSYSTEM:WINDOWS /MACHINE:X64 /DYNAMICBASE /NXCOMPAT @unused "/OUT:$bin\$app.exe" "$app.obj" CryptCore.obj SelfTest.obj PrivateResource.obj EncryptDataDef.obj zip.obj unzip.obj ioapi.obj iowin32.obj GSCrypt.res SigmaCore.lib cryptlib.lib LuaPlus.lib Lzo.lib BugTrap-x64.lib version.lib dbghelp.lib zlibS-x64.lib bcrypt.lib user32.lib gdi32.lib advapi32.lib winmm.lib ws2_32.lib shlwapi.lib comctl32.lib comdlg32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib
        if ($LASTEXITCODE) { throw "$app link failed" }
    }
} finally { Pop-Location }
