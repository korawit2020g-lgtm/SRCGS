$ErrorActionPreference = 'Stop'

$sourceRoot = Split-Path -Parent $PSScriptRoot
$encoding = [System.Text.Encoding]::GetEncoding(949)
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$backupRoot = Join-Path $PSScriptRoot "Backups\$stamp-specialtool-maplist-pair-save"

function Read-LegacyText([string]$path) {
    return [System.IO.File]::ReadAllText($path, $encoding)
}

function Write-LegacyText([string]$path, [string]$text) {
    [System.IO.File]::WriteAllText($path, $text, $encoding)
}

function Backup-Source([string]$relativePath) {
    $sourcePath = Join-Path $sourceRoot $relativePath
    $backupPath = Join-Path $backupRoot $relativePath
    $backupDir = Split-Path -Parent $backupPath
    New-Item -ItemType Directory -Path $backupDir -Force | Out-Null
    Copy-Item -LiteralPath $sourcePath -Destination $backupPath -Force
}

function Replace-Exact([string]$text, [string]$oldText, [string]$newText, [string]$description) {
    if (-not $text.Contains($oldText)) {
        throw "Anchor not found: $description"
    }
    return $text.Replace($oldText, $newText)
}

$pageRelative = 'SpecialTool\MapListPage\MapsListPage.cpp'
$pagePath = Join-Path $sourceRoot $pageRelative
$pageText = Read-LegacyText $pagePath

if (-not $pageText.Contains('SaveMapListPair')) {
    Backup-Source $pageRelative

    $includeAnchor = "#include `"./MapsListData.h`"`r`n"

    $helpers = @"
#include "./MapsListData.h"

namespace
{
	CString MakeMapListFileName( const CString& requestedName, const char* extension )
	{
		CString fileName = requestedName;
		int slash = max( fileName.ReverseFind('\\'), fileName.ReverseFind('/') );
		if ( slash >= 0 ) fileName = fileName.Mid( slash + 1 );

		int dot = fileName.ReverseFind('.');
		if ( dot >= 0 ) fileName = fileName.Left( dot );

		fileName += extension;
		return fileName;
	}

	CString MakeLogicPath( const CString& fileName )
	{
		CString path = GLOGIC::GetPath();
		if ( !path.IsEmpty() && path.Right(1) != "\\" && path.Right(1) != "/" )
			path += "\\";
		return path + fileName;
	}

	bool FilesAreIdentical( const CString& leftPath, const CString& rightPath )
	{
		HANDLE leftFile = CreateFile( leftPath, GENERIC_READ,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
		if ( leftFile == INVALID_HANDLE_VALUE ) return false;

		HANDLE rightFile = CreateFile( rightPath, GENERIC_READ,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
		if ( rightFile == INVALID_HANDLE_VALUE )
		{
			CloseHandle( leftFile );
			return false;
		}

		LARGE_INTEGER leftSize = { 0 };
		LARGE_INTEGER rightSize = { 0 };
		bool identical = GetFileSizeEx( leftFile, &leftSize ) != FALSE &&
			GetFileSizeEx( rightFile, &rightSize ) != FALSE &&
			leftSize.QuadPart == rightSize.QuadPart;

		BYTE leftBuffer[64 * 1024];
		BYTE rightBuffer[64 * 1024];
		while ( identical )
		{
			DWORD leftRead = 0;
			DWORD rightRead = 0;
			if ( !ReadFile( leftFile, leftBuffer, sizeof(leftBuffer), &leftRead, NULL ) ||
				 !ReadFile( rightFile, rightBuffer, sizeof(rightBuffer), &rightRead, NULL ) )
			{
				identical = false;
				break;
			}

			if ( leftRead != rightRead || memcmp( leftBuffer, rightBuffer, leftRead ) != 0 )
			{
				identical = false;
				break;
			}

			if ( leftRead == 0 ) break;
		}

		CloseHandle( rightFile );
		CloseHandle( leftFile );
		return identical;
	}

	bool SaveMapListPair( CWnd* owner, GLMapList& mapList, const CString& requestedName )
	{
		const CString luaName = MakeMapListFileName( requestedName, ".lua" );
		const CString lucName = MakeMapListFileName( requestedName, ".luc" );
		const CString luaPath = MakeLogicPath( luaName );
		const CString lucPath = MakeLogicPath( lucName );

		if ( !mapList.SaveLua( luaName.GetString() ) )
		{
			owner->MessageBox( "Failure to save mapslist.lua", "Save Maps List", MB_OK | MB_ICONERROR );
			return false;
		}

		if ( !CopyFile( luaPath, lucPath, FALSE ) )
		{
			CString message;
			message.Format( "mapslist.lua was saved, but mapslist.luc could not be updated.\r\nError: %lu\r\n\r\n%s",
				GetLastError(), lucPath.GetString() );
			owner->MessageBox( message, "Save Maps List", MB_OK | MB_ICONERROR );
			return false;
		}

		if ( !FilesAreIdentical( luaPath, lucPath ) )
		{
			CString message;
			message.Format( "Save verification failed. The LUA and LUC files are not identical.\r\n\r\n%s\r\n%s",
				luaPath.GetString(), lucPath.GetString() );
			owner->MessageBox( message, "Save Maps List", MB_OK | MB_ICONERROR );
			return false;
		}

		CString message;
		message.Format( "Save complete and verified.\r\n\r\n%s\r\n%s",
			luaPath.GetString(), lucPath.GetString() );
		owner->MessageBox( message, "Save Maps List", MB_OK | MB_ICONINFORMATION );
		return true;
	}
}

"@

    $pageText = Replace-Exact $pageText $includeAnchor $helpers 'MapsListPage helper insertion'

    $savePattern = '(?s)bool CMapsListPage::SaveFile\(\)\r?\n\{.*?\r?\n\}\r?\n\r?\nbool CMapsListPage::SaveCsv'
    $saveReplacement = @"
bool CMapsListPage::SaveFile()
{
	CString szFilter = "Maps List Lua File (*.lua)|*.lua||";
	CFileDialog dlg( FALSE, "lua", "mapslist.lua",
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, szFilter, this );

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath();
	if ( dlg.DoModal() != IDOK ) return false;

	if ( !SaveMapListPair( this, m_sMapsList, dlg.GetFileName() ) ) return false;

	m_bEdit = false;
	return true;
}

bool CMapsListPage::SaveCsv
"@
    $updated = [regex]::Replace($pageText, $savePattern, $saveReplacement, 1)
    if ($updated -eq $pageText) { throw 'Anchor not found: MapsListPage SaveFile' }
    $pageText = $updated

    $convertOld = @"
void CMapsListPage::OnBnClickedButtonConvertToLua()
{
    // TODO: 
    // m_sMapsList.SaveMapListLua();
	m_sMapsList.SaveLua();
}
"@
    $convertPattern = '(?s)void CMapsListPage::OnBnClickedButtonConvertToLua\(\)\r?\n\{.*?\r?\n\}'
    $convertReplacement = @"
void CMapsListPage::OnBnClickedButtonConvertToLua()
{
	if ( SaveMapListPair( this, m_sMapsList, "mapslist.lua" ) )
		m_bEdit = false;
}
"@
    $updated = [regex]::Replace($pageText, $convertPattern, $convertReplacement, 1)
    if ($updated -eq $pageText) { throw 'Anchor not found: MapsListPage ConvertToLua' }
    $pageText = $updated

    Write-LegacyText $pagePath $pageText
    Write-Output "Updated $pageRelative"
}
else {
    Write-Output "Already updated $pageRelative"
}

$mapListRelative = 'RanLogic\Land\GLMapList.cpp'
$mapListPath = Join-Path $sourceRoot $mapListRelative
$mapListText = Read-LegacyText $mapListPath
$mapListChanged = $false

if ($mapListText.Contains("`r`n`tAfxMessageBox(FilePath.c_str(), MB_OK);`r`n")) {
    if (-not $mapListChanged) { Backup-Source $mapListRelative }
    $mapListChanged = $true
    $mapListText = $mapListText.Replace("`r`n`tAfxMessageBox(FilePath.c_str(), MB_OK);`r`n", "`r`n")
}

$oldReturn = @"
	if ( szFileExt == "lua" )
		return SaveLua( szMapListFile.c_str() );
"@
$newReturn = @"
	if ( szFileExt == "lua" )
		return SaveLua( szMapListFile.c_str() ) ? S_OK : E_FAIL;
"@
if ($mapListText.Contains($oldReturn)) {
    if (-not $mapListChanged) { Backup-Source $mapListRelative }
    $mapListChanged = $true
    $mapListText = $mapListText.Replace($oldReturn, $newReturn)
}

if ($mapListChanged) {
    Write-LegacyText $mapListPath $mapListText
    Write-Output "Updated $mapListRelative"
}
else {
    Write-Output "No changes needed $mapListRelative"
}

Write-Output "Backup: $backupRoot"
