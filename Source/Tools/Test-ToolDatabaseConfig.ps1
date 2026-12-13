param(
    [string]$WorkspaceRoot = (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))),
    [string]$ServerConfigPath = '',
    [string]$ExpectedUserCatalog = '',
    [string]$ExpectedGameCatalog = '',
    [string]$ExpectedLogCatalog = '',
    [string]$ExpectedShopCatalog = '',
    [switch]$FailOnMismatch
)

$ErrorActionPreference = 'Stop'

function Get-PlainValue {
    param([object]$Value)

    $text = [string]$Value
    if ($text.StartsWith('plain:', [StringComparison]::OrdinalIgnoreCase)) {
        return $text.Substring(6)
    }

    return $text
}

function Add-Check {
    param(
        [System.Collections.Generic.List[object]]$Checks,
        [string]$Source,
        [string]$Role,
        [string]$Field,
        [string]$Actual,
        [string]$Expected,
        [string]$Status = ''
    )

    if ([string]::IsNullOrWhiteSpace($Status)) {
        if ([string]::IsNullOrWhiteSpace($Actual)) {
            $Status = 'MISSING'
        }
        elseif ($Actual.Equals($Expected, [StringComparison]::OrdinalIgnoreCase)) {
            $Status = 'OK'
        }
        else {
            $Status = 'MISMATCH'
        }
    }

    $Checks.Add([pscustomobject]@{
        Status   = $Status
        Role     = $Role
        Field    = $Field
        Actual   = $Actual
        Expected = $Expected
        Source   = $Source
    })
}

function Get-OdbcDataSources {
    $records = [System.Collections.Generic.List[object]]::new()
    $roots = @(
        @{ Scope = 'CurrentUser'; Bitness = '32/64'; Path = 'HKCU:\Software\ODBC\ODBC.INI' },
        @{ Scope = 'LocalMachine'; Bitness = '64'; Path = 'HKLM:\Software\ODBC\ODBC.INI' },
        @{ Scope = 'LocalMachine'; Bitness = '32'; Path = 'HKLM:\Software\WOW6432Node\ODBC\ODBC.INI' }
    )

    foreach ($root in $roots) {
        if (-not (Test-Path -LiteralPath $root.Path)) {
            continue
        }

        foreach ($key in Get-ChildItem -LiteralPath $root.Path -ErrorAction SilentlyContinue) {
            if ($key.PSChildName -eq 'ODBC Data Sources') {
                continue
            }

            $properties = Get-ItemProperty -LiteralPath $key.PSPath -ErrorAction SilentlyContinue
            $records.Add([pscustomobject]@{
                Name     = $key.PSChildName
                Database = [string]$properties.Database
                Server   = [string]$properties.Server
                Scope    = $root.Scope
                Bitness  = $root.Bitness
            })
        }
    }

    return $records
}

$WorkspaceRoot = (Resolve-Path -LiteralPath $WorkspaceRoot).Path

if ([string]::IsNullOrWhiteSpace($ServerConfigPath)) {
    $configRoot = Join-Path $WorkspaceRoot 'CFGEP9'
    $candidates = @(
        Get-ChildItem -LiteralPath $configRoot -Recurse -File -Filter 'AgentServer.xml' -ErrorAction SilentlyContinue |
            Where-Object {
                $_.FullName -notmatch '\\Original\\' -and
                $_.DirectoryName -match '\\cfg$'
            } |
            Sort-Object LastWriteTime -Descending
    )

    if ($candidates.Count -eq 0) {
        throw "Could not locate an active AgentServer.xml under '$configRoot'."
    }

    $ServerConfigPath = $candidates[0].FullName
}
else {
    $ServerConfigPath = (Resolve-Path -LiteralPath $ServerConfigPath).Path
}

[xml]$serverConfig = Get-Content -LiteralPath $ServerConfigPath -Raw
$serverRoot = $serverConfig.DocumentElement
$serverValues = @{}

foreach ($definition in @(
    @{ Role = 'User'; Node = 'USER_DB' },
    @{ Role = 'Game'; Node = 'GAME_DB' },
    @{ Role = 'Log';  Node = 'LOG_DB' },
    @{ Role = 'Shop'; Node = 'SHOP_DB' }
)) {
    $node = $serverRoot.SelectSingleNode($definition.Node)
    if ($null -eq $node) {
        continue
    }

    $odbcName = [string]$node.ODBC_NAME
    $catalog = [string]$node.CATALOG
    if ([string]::IsNullOrWhiteSpace($catalog)) {
        $catalog = $odbcName
    }

    $serverValues[$definition.Role] = [pscustomobject]@{
        OdbcName = $odbcName
        Catalog  = $catalog
    }
}

$expected = @{}
foreach ($entry in $serverValues.GetEnumerator()) {
    $expected[$entry.Name] = [pscustomobject]@{
        OdbcName = $entry.Value.OdbcName
        Catalog  = $entry.Value.Catalog
    }
}

$catalogOverrides = @{
    User = $ExpectedUserCatalog
    Game = $ExpectedGameCatalog
    Log  = $ExpectedLogCatalog
    Shop = $ExpectedShopCatalog
}

foreach ($entry in $catalogOverrides.GetEnumerator()) {
    if (-not [string]::IsNullOrWhiteSpace($entry.Value) -and $expected.ContainsKey($entry.Name)) {
        $expected[$entry.Name].Catalog = $entry.Value
    }
}

$checks = [System.Collections.Generic.List[object]]::new()

foreach ($entry in $expected.GetEnumerator() | Sort-Object Name) {
    $serverCatalog = $serverValues[$entry.Name].Catalog
    $override = [string]$catalogOverrides[$entry.Name]
    if ([string]::IsNullOrWhiteSpace($override)) {
        Add-Check $checks $ServerConfigPath $entry.Name 'Server baseline' $serverCatalog $entry.Value.Catalog 'BASELINE'
    }
    else {
        Add-Check $checks $ServerConfigPath $entry.Name 'Server catalog' $serverCatalog $entry.Value.Catalog
    }
}

# GMCharEdit uses ADO XML first. The old binary ODBC file is only a fallback when XML loading fails.
$gmConfigs = @(
    Get-ChildItem -LiteralPath $WorkspaceRoot -Recurse -File -Filter 'GMCharEdit.xml' -ErrorAction SilentlyContinue |
        Where-Object {
            $_.FullName -notmatch '\\_backups\\' -and
            $_.FullName -notmatch '\\Tools\\Backups\\'
        }
)

foreach ($config in $gmConfigs) {
    [xml]$gmXml = Get-Content -LiteralPath $config.FullName -Raw
    $groupIndex = 0
    foreach ($group in @($gmXml.groups.group)) {
        ++$groupIndex
        foreach ($mapping in @(
            @{ Role = 'User'; Property = 'userdb' },
            @{ Role = 'Game'; Property = 'gamedb' },
            @{ Role = 'Log';  Property = 'logdb' }
        )) {
            if (-not $expected.ContainsKey($mapping.Role)) {
                continue
            }

            $actual = Get-PlainValue $group.($mapping.Property).name
            Add-Check $checks "$($config.FullName) [group $groupIndex]" $mapping.Role 'ADO catalog' $actual $expected[$mapping.Role].Catalog
        }
    }
}

# RanStatistics keeps both a DSN and a catalog. Catalog values can be compared directly;
# DSNs are checked against the local 32/64-bit ODBC registry without reading credentials.
$odbcSources = @(Get-OdbcDataSources)
$statisticsConfigs = @(
    Join-Path $WorkspaceRoot 'SourceGS64bit\Source\RanStatistics\Bin\db.cfg'
    Join-Path $WorkspaceRoot 'SourceGS64bit\Source\RanStatistics\Bin\db_gs_live.cfg'
)

foreach ($configPath in $statisticsConfigs | Where-Object { Test-Path -LiteralPath $_ }) {
    $values = @{}
    foreach ($line in Get-Content -LiteralPath $configPath -Encoding Default) {
        if ($line -match '^\s*(user|game|log|shop)_odbc_(name|database)\s+([^\s/]+)') {
            $values["$($matches[1]).$($matches[2])"] = $matches[3]
        }
    }

    foreach ($role in @('User', 'Game', 'Log', 'Shop')) {
        if (-not $expected.ContainsKey($role)) {
            continue
        }

        $keyPrefix = $role.ToLowerInvariant()
        $catalog = [string]$values["$keyPrefix.database"]
        Add-Check $checks $configPath $role 'Configured catalog' $catalog $expected[$role].Catalog

        $dsn = [string]$values["$keyPrefix.name"]
        if ([string]::IsNullOrWhiteSpace($dsn)) {
            Add-Check $checks $configPath $role 'ODBC DSN' '' $expected[$role].OdbcName 'MISSING'
            continue
        }

        $installed = @($odbcSources | Where-Object { $_.Name.Equals($dsn, [StringComparison]::OrdinalIgnoreCase) })
        if ($installed.Count -eq 0) {
            Add-Check $checks $configPath $role 'ODBC DSN' $dsn $expected[$role].OdbcName 'DSN NOT FOUND'
            continue
        }

        foreach ($record in $installed) {
            $source = "$configPath -> $($record.Scope)/$($record.Bitness)"
            if ([string]::IsNullOrWhiteSpace($record.Database)) {
                Add-Check $checks $source $role "ODBC DSN '$dsn' catalog" '(not exposed)' $expected[$role].Catalog 'REVIEW'
            }
            else {
                Add-Check $checks $source $role "ODBC DSN '$dsn' catalog" $record.Database $expected[$role].Catalog
            }
        }
    }
}

# Catch SQL statements that bypass the configured catalog with a literal
# "DatabaseName.dbo.Object" reference. These continue pointing at the old
# database even when the connection string has been corrected.
$sourceRoot = Join-Path $WorkspaceRoot 'SourceGS64bit\Source'
$literalRoots = @(
    'GMCharEdit',
    'MoneyManager',
    'ServerManager',
    'VersionManager',
    'RanStatistics',
    'RanLogicServer'
)

foreach ($relativeRoot in $literalRoots) {
    $scanRoot = Join-Path $sourceRoot $relativeRoot
    if (-not (Test-Path -LiteralPath $scanRoot)) {
        continue
    }

    $sourceFiles = Get-ChildItem -LiteralPath $scanRoot -Recurse -File -Include '*.cpp', '*.h' -ErrorAction SilentlyContinue |
        Where-Object {
            $_.FullName -notmatch '\\_backups\\' -and
            $_.FullName -notmatch '\\ADO - Copy\\' -and
            $_.Name -notmatch '\.bak$'
        }

    foreach ($sourceFile in $sourceFiles) {
        $lineNumber = 0
        foreach ($line in Get-Content -LiteralPath $sourceFile.FullName -Encoding Default) {
            ++$lineNumber
            foreach ($match in [regex]::Matches($line, '(?i)\b(RanUser(?:S?\d+|\d+S)?|RanGame(?:S?\d+|\d+S)?|RanLog(?:S?\d+|\d+S)?|RanShop(?:S?\d+|\d+S)?)\.dbo\.')) {
                $catalog = $match.Groups[1].Value
                $role = if ($catalog -match '(?i)^RanUser') { 'User' }
                    elseif ($catalog -match '(?i)^RanGame') { 'Game' }
                    elseif ($catalog -match '(?i)^RanLog') { 'Log' }
                    else { 'Shop' }

                if ($expected.ContainsKey($role)) {
                    Add-Check $checks "$($sourceFile.FullName):$lineNumber" $role 'Hard-coded SQL catalog' $catalog $expected[$role].Catalog
                }
            }
        }
    }
}

Write-Host "Server baseline: $ServerConfigPath"
Write-Host "Workspace:       $WorkspaceRoot"
Write-Host ''
$checks | Sort-Object Status, Source, Role | Format-Table Status, Role, Field, Actual, Expected, Source -AutoSize -Wrap

$mismatches = @($checks | Where-Object { $_.Status -in @('MISMATCH', 'MISSING', 'DSN NOT FOUND') })
$reviews = @($checks | Where-Object { $_.Status -eq 'REVIEW' })

Write-Host ''
Write-Host "Summary: $($mismatches.Count) problem(s), $($reviews.Count) item(s) requiring manual review."
Write-Host 'Passwords and encrypted account IDs were not read or displayed.'

if ($FailOnMismatch -and $mismatches.Count -gt 0) {
    exit 2
}
