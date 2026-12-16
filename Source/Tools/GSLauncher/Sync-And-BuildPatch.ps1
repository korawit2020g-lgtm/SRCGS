param(
    [string]$EditDir       = "D:\srcgs\01. Client_Edit_x64",
    [string]$ServerDir     = "D:\srcgs\02. Server_Update_x64",
    [string]$ReleaseDir    = "D:\srcgs\03. Client_Release_x64",
    [string]$PlayerTestDir = "D:\srcgs\04. Client_Player_Test_x64",
    [string]$PatchOutDir   = "D:\srcgs\05. PatchServer_Upload",
    [switch]$SkipPatchBuild
)

$ErrorActionPreference = "Stop"

$srcRcc = Join-Path $EditDir "Data\Glogic\glogic.rcc"
if (-not (Test-Path -LiteralPath $srcRcc)) {
    throw "ไม่พบไฟล์ glogic.rcc ที่: $srcRcc`nกรุณาแพ็คไฟล์ด้วย CryptionRCC.exe แล้ววางไว้ที่ Data\Glogic\glogic.rcc ก่อนครับ"
}

$stamp = Get-Date -Format "yyyyMMdd_HHmmss"
$backupDir = Join-Path $EditDir "Backup_RCC"
New-Item -ItemType Directory -Force -Path $backupDir | Out-Null

# 1. Backup existing release glogic.rcc before overwriting
$prevReleaseRcc = Join-Path $ReleaseDir "Data\Glogic\glogic.rcc"
if (Test-Path -LiteralPath $prevReleaseRcc) {
    $srcHash = (Get-FileHash -LiteralPath $srcRcc -Algorithm SHA256).Hash
    $prevHash = (Get-FileHash -LiteralPath $prevReleaseRcc -Algorithm SHA256).Hash
    if ($srcHash -ne $prevHash) {
        $bakFile = Join-Path $backupDir "glogic_prev_$stamp.rcc"
        Copy-Item -LiteralPath $prevReleaseRcc -Destination $bakFile -Force
        Write-Host "[1/4] แบ็กอัป glogic.rcc ตัวก่อนหน้า -> $bakFile" -ForegroundColor Cyan
    } else {
        Write-Host "[1/4] glogic.rcc เหมือนตัวล่าสุดอยู่แล้ว (ข้ามการแบ็กอัปซ้ำ)" -ForegroundColor Yellow
    }
}

# 2. Sync glogic.rcc -> 02. Server_Update_x64, 03. Client_Release_x64, 04. Client_Player_Test_x64
$targets = @(
    @{ Name = "02. Server_Update_x64";      Path = (Join-Path $ServerDir "Data\Glogic\glogic.rcc") },
    @{ Name = "03. Client_Release_x64";     Path = (Join-Path $ReleaseDir "Data\Glogic\glogic.rcc") },
    @{ Name = "04. Client_Player_Test_x64"; Path = (Join-Path $PlayerTestDir "Data\Glogic\glogic.rcc") }
)

Write-Host "[2/4] กำลังซิงก์ glogic.rcc ไปทั้ง Server และ Client..." -ForegroundColor Cyan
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

# 3. Ensure no loose item.isf accidentally sits in 03. Client_Release_x64
$looseReleaseIsf = Join-Path $ReleaseDir "Data\Glogic\item.isf"
if (Test-Path -LiteralPath $looseReleaseIsf) {
    Remove-Item -LiteralPath $looseReleaseIsf -Force
    Write-Host "[3/4] ลบไฟล์ดิบ item.isf ที่หลุดอยู่ใน 03. Client_Release_x64 ออกให้แล้ว" -ForegroundColor Yellow
} else {
    Write-Host "[3/4] ตรวจสอบ 03. Client_Release_x64 สะอาด ไม่มีไฟล์ดิบปะปน" -ForegroundColor Green
}

# 4. Build PatchServer manifest (SHA-256)
if (-not $SkipPatchBuild) {
    Write-Host "[4/4] กำลังสร้างแพตช์ลง 05. PatchServer_Upload..." -ForegroundColor Cyan
    $buildPatchScript = Join-Path $PSScriptRoot "Build-Patch.ps1"
    & $buildPatchScript -SourceClientDir $ReleaseDir -OutputPatchDir $PatchOutDir
}

Write-Host ""
Write-Host "=== เสร็จสมบูรณ์! ===" -ForegroundColor Green
Write-Host "ขั้นตอนต่อไป:"
Write-Host "  1) ก็อปไฟล์ใน 02. Server_Update_x64 ไปทับ C:\RAN REBIRTH\ บนเครื่อง VM"
Write-Host "  2) อัปโหลดไฟล์ใน 05. PatchServer_Upload ขึ้นเว็บเซิร์ฟเวอร์แพตช์ (หรือทดสอบด้วย Start-PatchServer-Test.cmd)"
Write-Host "  3) เปิด Launcher.exe ใน 04. Client_Player_Test_x64 เพื่อทดสอบโหลดแพตช์และเข้าเกม"
