$ErrorActionPreference = 'Stop'
$planFile = Join-Path $PSScriptRoot 'x86-editing-root-plan.json'
$plan = Get-Content -LiteralPath $planFile -Raw -Encoding UTF8 | ConvertFrom-Json
$clientRoot = [IO.Path]::GetFullPath([string]$plan.client).TrimEnd('\')
if ($clientRoot -ne 'D:\srcgs\Client EP9') { throw 'Unexpected client root.' }
$nativeRoot = [IO.Path]::GetFullPath([string]$plan.native)
$backupRoot = [IO.Path]::GetFullPath([string]$plan.backup)
function Assert-ClientPath([string]$path) {
    $resolvedPath = [IO.Path]::GetFullPath($path)
    if (-not $resolvedPath.StartsWith($clientRoot + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw "Path outside client directory: $resolvedPath"
    }
}
function Assert-Hash([string]$path, [string]$expected) {
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected) {
        throw "File changed since preparation: $path"
    }
}
Assert-ClientPath $nativeRoot
Assert-ClientPath $backupRoot
if (Test-Path -LiteralPath $nativeRoot) { throw 'Native destination already exists; inspect before rerunning.' }
foreach ($row in @($plan.move_native) + @($plan.copy_x86) + @($plan.configuration)) {
    Assert-ClientPath ([string]$row.source)
    Assert-ClientPath ([string]$row.destination)
    Assert-Hash ([string]$row.source) ([string]$row.sha256)
}
foreach ($row in $plan.copy_x86) {
    if ($null -ne $row.previous_sha256) { Assert-Hash ([string]$row.destination) ([string]$row.previous_sha256) }
    elseif (Test-Path -LiteralPath $row.destination) { throw "Unexpected destination: $($row.destination)" }
}
$nativeExes = @($plan.move_native | Where-Object { [IO.Path]::GetExtension($_.source) -eq '.exe' })
foreach ($path in @($nativeExes | ForEach-Object {$_.source}) + @($plan.copy_x86 | Where-Object { [IO.Path]::GetExtension($_.destination) -eq '.exe' } | ForEach-Object {$_.destination})) {
    $busy = @(Get-Process -Name ([IO.Path]::GetFileNameWithoutExtension($path)) -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $path })
    if ($busy.Count) { throw "Close running application before relocation: $path" }
}
# Every existing file to be relocated or replaced has a recoverable copy first.
New-Item -ItemType Directory -Path $backupRoot | Out-Null
foreach ($row in $plan.move_native) {
    Copy-Item -LiteralPath $row.source -Destination (Join-Path $backupRoot ([IO.Path]::GetFileName($row.source)))
}
foreach ($row in $plan.copy_x86) {
    if (Test-Path -LiteralPath $row.destination) {
        $saved = Join-Path $backupRoot ([IO.Path]::GetFileName($row.destination))
        if (-not (Test-Path -LiteralPath $saved)) { Copy-Item -LiteralPath $row.destination -Destination $saved }
    }
}
New-Item -ItemType Directory -Path $nativeRoot | Out-Null
foreach ($row in $plan.configuration) {
    Copy-Item -LiteralPath $row.source -Destination $row.destination
    Assert-Hash ([string]$row.destination) ([string]$row.sha256)
}
foreach ($name in $plan.resource_directories) {
    $link = Join-Path $nativeRoot $name
    $target = Join-Path $clientRoot $name
    Assert-ClientPath $link
    Assert-ClientPath $target
    if (Test-Path -LiteralPath $target -PathType Container) {
        New-Item -ItemType Junction -Path $link -Target $target | Out-Null
    }
}
foreach ($name in @('log','dump','DbLog','cache')) {
    New-Item -ItemType Directory -Path (Join-Path $nativeRoot $name) | Out-Null
}
# Individual literal-path moves only; no recursive move or delete is used.
foreach ($row in $plan.move_native) {
    Move-Item -LiteralPath $row.source -Destination $row.destination
    Assert-Hash ([string]$row.destination) ([string]$row.sha256)
}
foreach ($row in $plan.copy_x86) {
    if (-not (Test-Path -LiteralPath $row.destination) -or
        (Get-FileHash -LiteralPath $row.destination -Algorithm SHA256).Hash.ToLowerInvariant() -ne $row.sha256) {
        Copy-Item -LiteralPath $row.source -Destination $row.destination -Force
    }
    Assert-Hash ([string]$row.destination) ([string]$row.sha256)
}
# Shell shortcut files let users launch the isolated native binaries from root.
$shellLink = New-Object -ComObject WScript.Shell
foreach ($row in $nativeExes) {
    $name = [IO.Path]::GetFileNameWithoutExtension($row.source)
    $linkPath = Join-Path $clientRoot ($name + ' (x64).lnk')
    Assert-ClientPath $linkPath
    if (Test-Path -LiteralPath $linkPath) { Copy-Item -LiteralPath $linkPath -Destination (Join-Path $backupRoot ([IO.Path]::GetFileName($linkPath))) }
    $shortcut = $shellLink.CreateShortcut($linkPath)
    $shortcut.TargetPath = [string]$row.destination
    $shortcut.WorkingDirectory = $nativeRoot
    $shortcut.IconLocation = [string]$row.destination + ',0'
    $shortcut.Save()
}
foreach ($name in @('ItemEdit','SkillEdit','MobNpcEdit','CharEdit','WorldEdit')) {
    $linkPath = Join-Path $clientRoot ($name + ' (x86 เดิม).lnk')
    if (Test-Path -LiteralPath $linkPath) {
        Copy-Item -LiteralPath $linkPath -Destination (Join-Path $backupRoot ([IO.Path]::GetFileName($linkPath)))
        $shortcut = $shellLink.CreateShortcut($linkPath)
        $shortcut.TargetPath = Join-Path $clientRoot ($name + '.exe')
        $shortcut.WorkingDirectory = $clientRoot
        $shortcut.Save()
    }
}
$status = [ordered]@{
    updated_at = (Get-Date).ToString('o')
    client_root = $clientRoot
    native_directory = $nativeRoot
    backup = $backupRoot
    x86_editors = $plan.editors
    native_executables = $nativeExes.Count
    native_exe_and_dll_moved = @($plan.move_native).Count
    x86_exe_and_dll_placed = @($plan.copy_x86).Count
    original_files_deleted = $false
    applications_executed = $false
    x86_editors_are_legacy_builds = $true
}
$status | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'x86-editing-root-status.json') -Encoding UTF8
Write-Output "Placed $($plan.editors.Count) x86 editors at $clientRoot"
Write-Output "Relocated $($nativeExes.Count) native EXEs to $nativeRoot"
Write-Output "Backup: $backupRoot"
