param(
    [string]$SourceClientDir = "D:\srcgs\Build-x64-Latest\Client",
    [string]$OutputPatchDir  = "D:\srcgs\Build-x64-Latest\PatchServer",
    [string]$Version         = (Get-Date -Format "yyyy.MM.dd.HHmm"),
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

$filesOut = Join-Path $OutputPatchDir "files"
if (Test-Path $filesOut) { Remove-Item -LiteralPath $filesOut -Recurse -Force }
New-Item -ItemType Directory -Force -Path $filesOut | Out-Null

$rootFull = (Resolve-Path $SourceClientDir).ProviderPath.TrimEnd('\') + '\'
$excludeNames = @("Launcher.exe", "launcher.json", "option.ini", "Emulator.exe")

$entries = New-Object System.Collections.ArrayList
$allFiles = Get-ChildItem -LiteralPath $SourceClientDir -Recurse -File | Sort-Object FullName

Write-Host "Building patch v$Version from $SourceClientDir ..."
foreach ($f in $allFiles) {
    if ($excludeNames -contains $f.Name) { continue }
    $rel = $f.FullName.Substring($rootFull.Length).Replace('\', '/')
    $dst = Join-Path $filesOut ($rel.Replace('/', '\'))
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
    Copy-Item -LiteralPath $f.FullName -Destination $dst -Force

    $hash = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash
    [void]$entries.Add([ordered]@{
        path   = $rel
        size   = [long]$f.Length
        sha256 = $hash
        url    = "files/$rel"
    })
}

$manifest = [ordered]@{
    version   = $Version
    updatedAt = (Get-Date -Format "yyyy-MM-dd HH:mm:ss")
    news      = $News
    files     = $entries
}

$manifestPath = Join-Path $OutputPatchDir "manifest.json"
$json = $manifest | ConvertTo-Json -Depth 5
[System.IO.File]::WriteAllText($manifestPath, $json, (New-Object System.Text.UTF8Encoding($false)))

Write-Host "Patch built successfully!"
Write-Host "  Version  : $Version"
Write-Host "  Files    : $($entries.Count)"
Write-Host "  Manifest : $manifestPath"
Write-Host "  Upload   : Upload contents of $OutputPatchDir to your web server / IIS / VPS"
