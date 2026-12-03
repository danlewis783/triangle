#requires -Version 7.0
[CmdletBinding(PositionalBinding = $false)]
param(
    [string]$BuildRoot = (Join-Path $PSScriptRoot '.build'),
    [switch]$Offline
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$b = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($BuildRoot)
$toolchain = & "$PSScriptRoot/bootstrap.ps1" -BuildRoot $b -Offline:$Offline
$manifest = Get-Content "$PSScriptRoot/native-dependencies.json" -Raw | ConvertFrom-Json
# Unique directories preserve previous results and ensure no outputs are reused.
$verification = Join-Path $b ("repro-" + [guid]::NewGuid().ToString('N'))
$roots = @("$verification/first", "$verification/second path")
foreach ($root in $roots) {
    & "$PSScriptRoot/build.ps1" -BuildRoot $root -Offline
}
foreach ($name in $manifest.artifacts) {
    $first = (Get-FileHash -LiteralPath "$($roots[0])/out/$name" -Algorithm SHA256).Hash
    $second = (Get-FileHash -LiteralPath "$($roots[1])/out/$name" -Algorithm SHA256).Hash
    if ($first -ne $second) { throw "Reproducibility mismatch: $name" }
    Write-Host "$name $first"
}
$out = "$($roots[0])/out"
Push-Location $out
try {
    & './msvc-dll.exe'
    if ($LASTEXITCODE -ne 0) { throw 'DLL runtime sample failed' }
    $objdump = "$($toolchain.Bin)/dumpbin.exe"
    $headers = & $objdump /nologo /exports 'triangle.dll'
    if ($LASTEXITCODE -ne 0) { throw 'DLL inspection failed' }
    foreach ($symbol in @('triangulate', 'trifree')) {
        if (($headers -join "`n") -notmatch ("(?m)\s" + $symbol + "\s*$")) {
            throw "Missing DLL export: $symbol"
        }
    }
} finally { Pop-Location }
Write-Host "PASS: $($manifest.artifacts.Count) identical artifacts, DLL smoke test, and exports. Results: $verification"
