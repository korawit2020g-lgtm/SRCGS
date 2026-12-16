param(
    [string]$EditDir       = "D:\srcgs\01. Client_Edit_x64",
    [string]$ServerDir     = "D:\srcgs\02. Server_Update_x64",
    [string]$ReleaseDir    = "D:\srcgs\03. Client_Release_x64",
    [string]$PlayerTestDir = "D:\srcgs\04. Client_Player_Test_x64",
    [string]$PatchOutDir   = "D:\srcgs\05. PatchServer_Upload",
    [switch]$SkipPack,
    [switch]$SkipPatchBuild
)

$ErrorActionPreference = "Stop"

$stamp = Get-Date -Format "yyyyMMdd_HHmmss"
$backupDir = Join-Path $EditDir "Backup_RCC"
New-Item -ItemType Directory -Force -Path $backupDir | Out-Null

$rawDir = Join-Path $EditDir "Data\Glogic"
$packedDir = Join-Path $EditDir "Packed_RCC"
New-Item -ItemType Directory -Force -Path $packedDir | Out-Null
$srcRcc = Join-Path $packedDir "glogic.rcc"
$cryptExe = Join-Path $EditDir "CryptionRCC.exe"

# 1. Auto-pack Data\Glogic -> Packed_RCC\glogic.rcc (using GS GSRCCGCM CryptionRCC.exe)
if (-not $SkipPack -and (Test-Path -LiteralPath (Join-Path $rawDir "item.isf"))) {
    if (-not (Test-Path -LiteralPath $cryptExe)) {
        throw "ไม่พบ GS CryptionRCC.exe ที่: $cryptExe"
    }
    Write-Host "[1/5] กำลังแพ็ค Data\Glogic -> Packed_RCC\glogic.rcc (GS GSRCCGCM + Verify)..." -ForegroundColor Cyan
    $tmpRcc = Join-Path $packedDir "glogic_new_$stamp.rcc"
    if (Test-Path -LiteralPath $tmpRcc) { Remove-Item -LiteralPath $tmpRcc -Force }
    $p = Start-Process -FilePath $cryptExe -ArgumentList '--pack', "`"$rawDir`"", "`"$tmpRcc`"" -Wait -PassThru
    if ($p.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $tmpRcc)) {
        throw "แพ็ค glogic.rcc ไม่สำเร็จ (CryptionRCC ExitCode=$($p.ExitCode))"
    }
    if (Test-Path -LiteralPath $srcRcc) {
        $bakEdit = Join-Path $backupDir "glogic_prev_$stamp.rcc"
        Copy-Item -LiteralPath $srcRcc -Destination $bakEdit -Force
        Write-Host "  แบ็กอัปตัวเดิม -> $bakEdit" -ForegroundColor DarkGray
    }
    Move-Item -LiteralPath $tmpRcc -Destination $srcRcc -Force
    Write-Host "  OK -> แพ็คและตรวจสอบ glogic.rcc สำเร็จ ($((Get-Item $srcRcc).Length) bytes)" -ForegroundColor Green
} else {
    Write-Host "[1/5] ข้ามการแพ็ค (ใช้ Data\Glogic\glogic.rcc ที่มีอยู่แล้ว)" -ForegroundColor Yellow
}

if (-not (Test-Path -LiteralPath $srcRcc)) {
    throw "ไม่พบไฟล์ glogic.rcc ที่: $srcRcc"
}

# 2. Backup existing release glogic.rcc if different
$prevReleaseRcc = Join-Path $ReleaseDir "Data\Glogic\glogic.rcc"
if (Test-Path -LiteralPath $prevReleaseRcc) {
    $srcHash = (Get-FileHash -LiteralPath $srcRcc -Algorithm SHA256).Hash
    $prevHash = (Get-FileHash -LiteralPath $prevReleaseRcc -Algorithm SHA256).Hash
    if ($srcHash -ne $prevHash) {
        $bakFile = Join-Path $backupDir "glogic_release_prev_$stamp.rcc"
        Copy-Item -LiteralPath $prevReleaseRcc -Destination $bakFile -Force
        Write-Host "[2/5] แบ็กอัป glogic.rcc ฝั่ง Release -> $bakFile" -ForegroundColor Cyan
    } else {
        Write-Host "[2/5] glogic.rcc ตรงกับฝั่ง Release แล้ว" -ForegroundColor Yellow
    }
}

# 3. Sync glogic.rcc -> 02. Server_Update_x64, 03. Client_Release_x64, 04. Client_Player_Test_x64
$targets = @(
    @{ Name = "01. Client_Edit_x64";        Path = (Join-Path $EditDir "Data\Glogic\glogic.rcc") },
    @{ Name = "02. Server_Update_x64";      Path = (Join-Path $ServerDir "Data\Glogic\glogic.rcc") },
    @{ Name = "03. Client_Release_x64";     Path = (Join-Path $ReleaseDir "Data\Glogic\glogic.rcc") },
    @{ Name = "04. Client_Player_Test_x64"; Path = (Join-Path $PlayerTestDir "Data\Glogic\glogic.rcc") }
)

Write-Host "[3/5] กำลังซิงก์ glogic.rcc ไปทั้ง Server และ Client..." -ForegroundColor Cyan
foreach ($t in $targets) {
    $parent = Split-Path -Parent $t.Path
    New-Item -ItemType Directory -Force -Path $parent | Out-Null
    try {
        Copy-Item -LiteralPath $srcRcc -Destination $t.Path -Force
        Write-Host "  OK -> $($t.Name)\Data\Glogic\glogic.rcc" -ForegroundColor Green
    } catch {
        Write-Warning "  ข้าม $($t.Name) (ไฟล์อาจถูกใช้งานอยู่ ให้ปิดเกมก่อนแล้วรันใหม่): $($_.Exception.Message)"
    }
}

# 4. Ensure no loose item.isf accidentally sits in 03. Client_Release_x64
$looseReleaseIsf = Join-Path $ReleaseDir "Data\Glogic\item.isf"
if (Test-Path -LiteralPath $looseReleaseIsf) {
    Remove-Item -LiteralPath $looseReleaseIsf -Force
    Write-Host "[4/5] ลบไฟล์ดิบ item.isf ที่หลุดอยู่ใน 03. Client_Release_x64 ออกให้แล้ว" -ForegroundColor Yellow
} else {
    Write-Host "[4/5] ตรวจสอบ 03. Client_Release_x64 สะอาด ไม่มีไฟล์ดิบปะปน" -ForegroundColor Green
}

# 5. Build PatchServer manifest (SHA-256)
if (-not $SkipPatchBuild) {
    Write-Host "[5/5] กำลังสร้างแพตช์ลง 05. PatchServer_Upload..." -ForegroundColor Cyan
    $buildPatchScript = Join-Path $PSScriptRoot "Build-Patch.ps1"
    & $buildPatchScript -SourceClientDir $ReleaseDir -OutputPatchDir $PatchOutDir
}

Write-Host ""
Write-Host "=== เสร็จสมบูรณ์! ===" -ForegroundColor Green
Write-Host "ขั้นตอนต่อไป:"
Write-Host "  1) ก็อปไฟล์ใน 02. Server_Update_x64 ไปทับ C:\RAN REBIRTH\ บนเครื่อง VM"
Write-Host "  2) อัปโหลดไฟล์ใน 05. PatchServer_Upload ขึ้นเว็บเซิร์ฟเวอร์แพตช์ (หรือทดสอบด้วย Start-PatchServer-Test.cmd)"
Write-Host "  3) เปิด Launcher.exe ใน 04. Client_Player_Test_x64 เพื่อทดสอบโหลดแพตช์และเข้าเกม"
