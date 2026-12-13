param([string]$SourceRoot = 'D:\srcgs\SourceGS64bit\Source')
$ErrorActionPreference = 'Stop'
$encoding = [System.Text.Encoding]::GetEncoding(949)
$baseline = Join-Path $SourceRoot 'Tools\Backups\25691006-134659-emulator-maplist-local-lua\RanLogic\Land'
$cppPath = Join-Path $SourceRoot 'RanLogic\Land\GLMapList.cpp'
$headerPath = Join-Path $SourceRoot 'RanLogic\Land\GLMapList.h'
$current = [System.IO.File]::ReadAllText($cppPath, $encoding)
if (-not $current.Contains('A private') -or -not $current.Contains('LuaPlus::LuaState::Destroy(pLuaState)')) {
    throw 'Expected the temporary private-state patch; refusing to overwrite other edits.'
}
$cpp = [System.IO.File]::ReadAllText((Join-Path $baseline 'GLMapList.cpp'), $encoding)
$old = @'
		//LoadLuaPrev( FileName, bTool, pServerInfo, nServerNum, bEmulator );
	}
	else
		LoadLuaCurr( FileName, bTool, pServerInfo, nServerNum, bEmulator );

	return true;
'@
$new = @'
		//LoadLuaPrev( FileName, bTool, pServerInfo, nServerNum, bEmulator );
		return false;
	}
	else
		return LoadLuaCurr( FileName, bTool, pServerInfo, nServerNum, bEmulator );
'@
$old = $old.Replace("`r`n", "`n").Replace("`n", "`r`n")
$new = $new.Replace("`r`n", "`n").Replace("`n", "`r`n")
if (-not $cpp.Contains($old)) { throw 'Expected LoadLua result block was not found.' }
$cpp = $cpp.Replace($old, $new)
[System.IO.File]::WriteAllText($cppPath, $cpp, $encoding)
Copy-Item -LiteralPath (Join-Path $baseline 'GLMapList.h') -Destination $headerPath
Write-Host 'Removed temporary private-state changes; map loading now propagates failure.'
