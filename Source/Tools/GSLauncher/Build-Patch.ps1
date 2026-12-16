param(
    [string]$SourceClientDir = "D:\srcgs\03. Client_Release_x64",
    [string]$OutputPatchDir  = "D:\srcgs\05. PatchServer_Upload",
    [string]$BaselineFile    = "D:\srcgs\01. Client_Edit_x64\Backup_RCC\last_patch_manifest.json",
    [string]$Version         = (Get-Date -Format "yyyy.MM.dd.HHmm"),
    [switch]$Full,
    [string[]]$News          = @(
        "ยินดีต้อนรับสู่ RAN REBIRTH x64",
        "อัปเดตไฟล์ Client และ Data ล่าสุดให้ตรงกับ Server แล้ว",
        "หากพบปัญหาไฟล์เกม สามารถกดปุ่ม 'ตรวจสอบ / ซ่อมไฟล์' ได้ทันที"
    )
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $SourceClientDir)) {
    throw "SourceClientDir not found: $SourceClientDir"
}

New-Item -ItemType Directory -Force -Path $OutputPatchDir | Out-Null
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $BaselineFile) | Out-Null

# Load previous baseline hashes (for delta-only upload mode)
$prevHashes = @{}
if (-not $Full -and (Test-Path $BaselineFile)) {
    try {
        $prevObj = Get-Content -LiteralPath $BaselineFile -Raw -Encoding UTF8 | ConvertFrom-Json
        foreach ($pf in $prevObj.files) {
            $prevHashes[$pf.path] = $pf.sha256
        }
    } catch {
        Write-Warning "Could not parse baseline manifest; falling back to Full build."
        $prevHashes = @{}
    }
}
$isDelta = (-not $Full) -and ($prevHashes.Count -gt 0)

$rootFull = (Resolve-Path $SourceClientDir).ProviderPath.TrimEnd('\') + '\'
$excludeNames = @("Launcher.exe", "launcher.json", "option.ini", "Emulator.exe", "Build-Patch-Now.cmd")

$entries = New-Object System.Collections.ArrayList
$changed = New-Object System.Collections.ArrayList
$allFiles = Get-ChildItem -LiteralPath $SourceClientDir -Recurse -File | Sort-Object FullName

$modeLabel = if ($isDelta) { "DELTA (changed files only)" } else { "FULL (all files)" }
Write-Host "Building patch v$Version [$modeLabel] from $SourceClientDir ..."

foreach ($f in $allFiles) {
    if ($excludeNames -contains $f.Name) { continue }
    $rel = $f.FullName.Substring($rootFull.Length).Replace('\', '/')
    $hash = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash

    [void]$entries.Add([ordered]@{
        path   = $rel
        size   = [long]$f.Length
        sha256 = $hash
        url    = "files/$rel"
    })

    if (-not $isDelta -or -not $prevHashes.ContainsKey($rel) -or $prevHashes[$rel] -ne $hash) {
        [void]$changed.Add([pscustomobject]@{
            File = $f
            Rel  = $rel
            Size = [long]$f.Length
        })
    }
}

$filesOut = Join-Path $OutputPatchDir "files"
if ($isDelta -and $changed.Count -eq 0) {
    Write-Host "No files changed since last patch baseline ($BaselineFile). Existing upload folder kept intact."
    exit 0
}

if (Test-Path $filesOut) { Remove-Item -LiteralPath $filesOut -Recurse -Force }
New-Item -ItemType Directory -Force -Path $filesOut | Out-Null

[long]$totalChangedBytes = 0
$changedLines = New-Object System.Collections.ArrayList
[void]$changedLines.Add("Patch Version : $Version ($modeLabel)")
[void]$changedLines.Add("Updated At    : $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
[void]$changedLines.Add("Changed Files : $($changed.Count) / $($entries.Count)")
[void]$changedLines.Add("------------------------------------------------------------")

foreach ($c in $changed) {
    $dst = Join-Path $filesOut ($c.Rel.Replace('/', '\'))
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
    Copy-Item -LiteralPath $c.File.FullName -Destination $dst -Force
    $totalChangedBytes += $c.Size
    [void]$changedLines.Add(("{0}  ({1:N1} KB)" -f $c.Rel, ($c.Size / 1KB)))
}

$manifest = [ordered]@{
    version   = $Version
    updatedAt = (Get-Date -Format "yyyy-MM-dd HH:mm:ss")
    news      = $News
    files     = $entries
}

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$manifestPath = Join-Path $OutputPatchDir "manifest.json"
$json = $manifest | ConvertTo-Json -Depth 5
[System.IO.File]::WriteAllText($manifestPath, $json, $utf8NoBom)
[System.IO.File]::WriteAllText($BaselineFile, $json, $utf8NoBom)
[System.IO.File]::WriteAllLines((Join-Path $OutputPatchDir "CHANGED_FILES.txt"), $changedLines, $utf8NoBom)

$mbStr = "{0:N2} MB" -f ($totalChangedBytes / 1MB)
Write-Host "Patch built successfully!"
Write-Host "  Version       : $Version ($modeLabel)"
Write-Host "  Total Manifest: $($entries.Count) files"
Write-Host "  Upload Pack   : $($changed.Count) files ($mbStr)"
Write-Host "  Manifest      : $manifestPath"
Write-Host "  Upload        : Copy manifest.json + files\ from $OutputPatchDir into C:\xampp\htdocs\patch\ on VM"
