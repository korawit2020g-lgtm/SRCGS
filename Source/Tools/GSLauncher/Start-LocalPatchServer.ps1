param(
    [string]$PatchDir = "D:\srcgs\Build-x64-Latest\PatchServer",
    [int]$Port = 8080
)

$ErrorActionPreference = "Stop"
if (-not (Test-Path $PatchDir)) { throw "PatchDir not found: $PatchDir" }
$rootFull = (Resolve-Path $PatchDir).ProviderPath.TrimEnd('\') + '\'

$listener = New-Object System.Net.HttpListener
$listener.Prefixes.Add("http://+:$Port/")
try {
    $listener.Start()
} catch {
    $listener = New-Object System.Net.HttpListener
    $listener.Prefixes.Add("http://localhost:$Port/")
    $listener.Start()
    Write-Warning "Bound to localhost:$Port only (run as Administrator to listen on all IPs)."
}

Write-Host "Patch HTTP Server running on port $Port -> $PatchDir"
Write-Host "Press Ctrl+C to stop."

try {
    while ($listener.IsListening) {
        $ctx = $listener.GetContext()
        $reqPath = [Uri]::UnescapeDataString($ctx.Request.Url.AbsolutePath.TrimStart('/'))
        if ([string]::IsNullOrEmpty($reqPath)) { $reqPath = "manifest.json" }
        $fullPath = [System.IO.Path]::GetFullPath((Join-Path $PatchDir ($reqPath.Replace('/', '\'))))
        if ($fullPath.StartsWith($rootFull, [StringComparison]::OrdinalIgnoreCase) -and (Test-Path -LiteralPath $fullPath -PathType Leaf)) {
            $ctx.Response.StatusCode = 200
            $ctx.Response.ContentType = if ($fullPath.EndsWith(".json")) { "application/json; charset=utf-8" } else { "application/octet-stream" }
            $fs = [System.IO.File]::OpenRead($fullPath)
            try {
                $ctx.Response.ContentLength64 = $fs.Length
                $fs.CopyTo($ctx.Response.OutputStream)
            } finally { $fs.Dispose() }
        } else {
            $ctx.Response.StatusCode = 404
        }
        $ctx.Response.OutputStream.Close()
    }
} finally {
    $listener.Stop()
}
