$ErrorActionPreference = 'Stop'
$target = 'D:\srcgs\Client EP9\Tools\x64'
$tools = Split-Path $target -Parent
$shell = New-Object -ComObject WScript.Shell
$entries = foreach ($name in @('CryptionRCC','FileCrypt')) {
    $inputFile = Join-Path $PSScriptRoot "bin\$name.exe"
    $outputFile = Join-Path $target "$name.exe"
    $linkFile = Join-Path $tools "$name.lnk"
    if ((Test-Path -LiteralPath $outputFile) -or (Test-Path -LiteralPath $linkFile)) { throw "Target already exists: $name. No overwrite." }
    [IO.File]::Copy($inputFile,$outputFile,$false)
    $expected = (Get-FileHash -LiteralPath $inputFile -Algorithm SHA256).Hash
    if ((Get-FileHash -LiteralPath $outputFile -Algorithm SHA256).Hash -ne $expected) { throw 'Deployed hash mismatch' }
    $shortcut = $shell.CreateShortcut($linkFile)
    $shortcut.TargetPath = $outputFile
    $shortcut.WorkingDirectory = $target
    $shortcut.Description = "$name - GS formats / UF layout"
    $shortcut.Save()
    $saved = $shell.CreateShortcut($linkFile)
    if ($saved.TargetPath -ne $outputFile -or $saved.WorkingDirectory -ne $target) { throw 'Shortcut verification failed' }
    [pscustomobject]@{name=$name;exe=$outputFile;sha256=$expected;shortcut=$linkFile}
}
$report = [pscustomobject]@{deployed=[DateTime]::Now.ToString('o');entries=@($entries);tests='12 groups passed; four real GS source files copied; no Data/RCC replacement';log='D:\srcgs\Tools\gscrypt-selftest.log'}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath 'D:\srcgs\Tools\gscrypt-deployment.json' -Encoding utf8
$entries | Format-List
