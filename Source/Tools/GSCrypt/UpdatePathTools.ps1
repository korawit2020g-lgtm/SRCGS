$ErrorActionPreference = 'Stop'
$target = 'D:\srcgs\Client EP9\Tools\x64'
$apps = @('CryptionRCC','FileCrypt')
$open = @(Get-CimInstance Win32_Process -Filter "Name = 'CryptionRCC.exe' OR Name = 'FileCrypt.exe'" | Where-Object { $_.ExecutablePath -in @("$target\CryptionRCC.exe","$target\FileCrypt.exe") })
if ($open.Count) { throw 'Close both tools before updating. No process will be killed.' }
$backup = 'D:\srcgs\Client EP9\Backups\' + [DateTime]::Now.ToString('yyyyMMdd-HHmmss',[Globalization.CultureInfo]::InvariantCulture) + '-gscrypt-folder-path'
$data = @('D:\srcgs\Client EP9\Data\Glogic\mapslist.lua','D:\srcgs\Client EP9\Data\Glogic\mapslist.luc','D:\srcgs\Client EP9\Data\Gui\GameInText.xml')
$beforeData = @{}
foreach ($file in $data) { $beforeData[$file] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash }
New-Item -ItemType Directory -Path $backup | Out-Null
$entries = @()
foreach ($app in $apps) {
    $existing = "$target\$app.exe"
    $oldHash = (Get-FileHash -LiteralPath $existing -Algorithm SHA256).Hash
    Copy-Item -LiteralPath $existing -Destination "$backup\$app.exe"
    if ((Get-FileHash -LiteralPath "$backup\$app.exe" -Algorithm SHA256).Hash -ne $oldHash) { throw 'Backup mismatch' }
    $built = "$PSScriptRoot\bin\$app.exe"
    $entries += [pscustomobject]@{name=$app;target=$existing;built=$built;old_sha256=$oldHash;new_sha256=(Get-FileHash -LiteralPath $built -Algorithm SHA256).Hash}
}
foreach ($entry in $entries) {
    Copy-Item -LiteralPath $entry.built -Destination $entry.target -Force
    if ((Get-FileHash -LiteralPath $entry.target -Algorithm SHA256).Hash -ne $entry.new_sha256) { throw 'Deployed hash mismatch' }
}
foreach ($file in $data) { if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $beforeData[$file]) { throw "Unexpected data change: $file" } }
$report = [ordered]@{deployed=[DateTime]::Now.ToString('o');backup=$backup;entries=$entries;features=@('Folder mode opens editable path-entry dialog','Editable Input/Output fields','Optional modern Browse with address bar','New output folders accepted','Path edits disabled while processing','Quoted pasted and Thai paths preserved');tests='Both EXE resources checked; 13 selftest groups passed';test_log='D:\srcgs\Tools\gscrypt-path-selftest.log';data_unchanged=$true;data_hashes=$beforeData;interactive_validation='not yet performed'}
$json = $report | ConvertTo-Json -Depth 5
$json | Set-Content -LiteralPath "$backup\report.json" -Encoding utf8
$json | Set-Content -LiteralPath 'D:\srcgs\Tools\gscrypt-path-update-status.json' -Encoding utf8
$entries | Format-Table name,target,new_sha256
Write-Output "Backup: $backup; Data unchanged. Existing shortcuts remain valid."
