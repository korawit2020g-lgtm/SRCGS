$ErrorActionPreference = 'Stop'
$sourceRoot = 'D:\srcgs\SourceGS64bit\Source'
$plan = Get-Content -LiteralPath (Join-Path $sourceRoot 'Tools\editor-usability-deployment-plan.json') -Raw | ConvertFrom-Json
$clientRoot = [IO.Path]::GetFullPath($plan.client).TrimEnd('\')
if ($clientRoot -ne 'D:\srcgs\Client EP9') { throw 'Unexpected client root' }

function Assert-ClientPath([string]$path) {
    $full = [IO.Path]::GetFullPath($path)
    if (-not $full.StartsWith($clientRoot + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw ('Path outside client: ' + $full)
    }
    return $full
}
function Assert-Hash([string]$path, [string]$expected) {
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $expected) { throw ('Hash mismatch: ' + $path) }
}
$backupRoot = Assert-ClientPath $plan.backup
$legacyRoot = Assert-ClientPath $plan.legacy_directory
foreach ($row in @($plan.copy_current) + @($plan.move_legacy) + @($plan.copy_legacy_dlls)) {
    $null = Assert-ClientPath $row.destination
    Assert-Hash $row.source $row.sha256
}
foreach ($row in $plan.move_legacy) { $null = Assert-ClientPath $row.source }
foreach ($entry in $plan.native_hashes.PSObject.Properties) { Assert-Hash $entry.Name $entry.Value }
$running = @(Get-Process | Where-Object { $_.Path -and $_.Path.StartsWith($clientRoot + '\', [StringComparison]::OrdinalIgnoreCase) -and (Split-Path -Parent $_.Path) -eq $clientRoot })
if ($running.Count) { throw ('Close client root programs before deployment: ' + (($running | Select-Object -ExpandProperty ProcessName) -join ', ')) }
if ((Test-Path -LiteralPath $legacyRoot) -or (Test-Path -LiteralPath $backupRoot)) { throw 'Deployment directories already exist; inspect before rerunning' }

$null = New-Item -ItemType Directory -Path $backupRoot
$null = New-Item -ItemType Directory -Path $legacyRoot
# Save all existing destinations and old programs before changing the client.
$saved = @{}
foreach ($row in @($plan.copy_current) + @($plan.move_legacy)) {
    $path = if ($row -in $plan.move_legacy) { $row.source } else { $row.destination }
    if ((Test-Path -LiteralPath $path) -and -not $saved.ContainsKey($path)) {
        $full = Assert-ClientPath $path
        $relative = $full.Substring($clientRoot.Length + 1)
        $target = Join-Path $backupRoot $relative
        $null = New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force
        Copy-Item -LiteralPath $path -Destination $target
        $saved[$path] = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
        Assert-Hash $target $saved[$path]
    }
}
foreach ($path in @(Get-ChildItem -LiteralPath $clientRoot -Filter '*.lnk' -File)) {
    Copy-Item -LiteralPath $path.FullName -Destination (Join-Path $backupRoot $path.Name)
}
foreach ($path in @(Get-ChildItem -LiteralPath $clientRoot -Filter '*.txt' -File)) {
    Copy-Item -LiteralPath $path.FullName -Destination (Join-Path $backupRoot $path.Name)
}

# Retain matching old DLLs/configuration before updating root runtime files.
foreach ($row in $plan.copy_legacy_dlls) {
    Copy-Item -LiteralPath $row.source -Destination $row.destination
    Assert-Hash $row.destination $row.sha256
}
foreach ($row in $plan.copy_legacy_configuration) { Copy-Item -LiteralPath $row.source -Destination $row.destination }
foreach ($name in $plan.resource_directories) {
    $target = Assert-ClientPath (Join-Path $clientRoot $name)
    $link = Assert-ClientPath (Join-Path $legacyRoot $name)
    if (Test-Path -LiteralPath $target -PathType Container) { $null = New-Item -ItemType Junction -Path $link -Target $target }
}
foreach ($name in @('log','dump','DbLog','cache')) { $null = New-Item -ItemType Directory -Path (Join-Path $legacyRoot $name) }
foreach ($row in $plan.move_legacy) {
    $null = Assert-ClientPath $row.source
    $null = Assert-ClientPath $row.destination
    Move-Item -LiteralPath $row.source -Destination $row.destination
    Assert-Hash $row.destination $row.sha256
}
foreach ($row in $plan.copy_current) {
    $null = Assert-ClientPath $row.destination
    if (-not [string]::Equals([IO.Path]::GetFullPath($row.source), [IO.Path]::GetFullPath($row.destination), [StringComparison]::OrdinalIgnoreCase)) {
        Copy-Item -LiteralPath $row.source -Destination $row.destination -Force
    }
    Assert-Hash $row.destination $row.sha256
}

$shell = New-Object -ComObject WScript.Shell
foreach ($row in $plan.move_legacy) {
    $base = [IO.Path]::GetFileNameWithoutExtension($row.source)
    $link = $shell.CreateShortcut((Join-Path $clientRoot ($base + ' (legacy x86).lnk')))
    $link.TargetPath = $row.destination
    $link.WorkingDirectory = $legacyRoot
    $link.IconLocation = $row.destination + ',0'
    $link.Description = 'Original x86 program with its matching original DLLs'
    $link.Save()
}
foreach ($name in $plan.editor_names) {
    $link = $shell.CreateShortcut((Join-Path $clientRoot ($name + ' (x86 VS2026).lnk')))
    $link.TargetPath = Join-Path $clientRoot ($name + '.exe')
    $link.WorkingDirectory = $clientRoot
    $link.IconLocation = $link.TargetPath + ',0'
    $link.Description = 'Updated x86 tool: regular 8pt fonts and editor-specific loading where supported'
    $link.Save()
}
foreach ($entry in $plan.native_hashes.PSObject.Properties) { Assert-Hash $entry.Name $entry.Value }
$status = [ordered]@{
    updated_at = (Get-Date).ToString('o')
    client_root = $clientRoot
    backup = $backupRoot
    source_backup = (Get-Content -LiteralPath (Join-Path $sourceRoot 'Tools\editor-usability-source.json') -Raw | ConvertFrom-Json).backup
    updated_x86_tools = $plan.editor_names
    preserved_legacy_programs = @($plan.move_legacy | ForEach-Object { $_.destination })
    legacy_directory = $legacyRoot
    native_files_preserved = @($plan.native_hashes.PSObject.Properties).Count
    font = 'Tahoma 8pt regular'
    editor_loading_profiles = @('ItemEdit','SkillEdit','MobNpcEdit','GenItemTool','QuestEdit','NpcAction')
    excel_runtime = 'Existing genuine LibXL 3.3.1 x86 via C API'
    gui_verified = $false
    files_deleted = $false
}
$status | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $sourceRoot 'Tools\editor-usability-status.json') -Encoding UTF8
Write-Output ('Updated current x86 tools: ' + $plan.editor_names.Count)
Write-Output ('Preserved native EXE/DLL files: ' + $status.native_files_preserved)
Write-Output ('Backup: ' + $backupRoot)
