#!/usr/bin/env pwsh
#requires -Version 7.0
# Build and run the Triangle test suites on Windows.
#
#   pwsh -File test\run-tests.ps1            # run unit tests + golden corpus
#   pwsh -File test\run-tests.ps1 -Update    # re-bless golden baseline files
#
# Exits non-zero if compilation, a unit test, or a golden comparison fails,
# so it is CI-friendly.
#
# Four layers of testing:
#   * Unity unit tests (test_triangle.c)    - human-readable invariants.
#   * Golden corpus (golden_runner.c)       - byte-for-byte characterization of
#     the kept feature set; the tripwire for refactoring / code removal.
#   * Predicate oracle (predicate_oracle.c) - exact SIGN of the robust
#     geometric predicates over near-degenerate inputs; the cross-language
#     contract for a future port. Its predicates.txt is compared like the
#     corpus baselines.
#   * Contract validators (contract_validator.c) - structural invariants
#     (topology, neighbour-slot semantics) the output must satisfy; the
#     contract-equivalence bar a reimplementation must meet.

[CmdletBinding(PositionalBinding = $false)]
param(
    [string]$BuildRoot = (Join-Path (Split-Path -Parent $PSScriptRoot) '.build'),
    [switch]$Update
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$root = Split-Path -Parent $PSScriptRoot
$b = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($BuildRoot)
& "$root/build.ps1" -BuildRoot $b -Tests
$testBin = Join-Path $b 'out/test'
$failed = $false

# --- 1. Unity unit tests -------------------------------------------------- #

Write-Host '== Unit tests ==' -ForegroundColor Cyan
& "$testBin/test_triangle.exe"
if ($LASTEXITCODE -ne 0) { $failed = $true }

# --- 2. Golden corpus ----------------------------------------------------- #

Write-Host ''
Write-Host '== Golden corpus ==' -ForegroundColor Cyan
$goldenDir = Join-Path $PSScriptRoot 'golden'
$actualDir = Join-Path $b 'out/golden-actual'
New-Item -ItemType Directory -Path $actualDir -Force | Out-Null
Get-ChildItem -LiteralPath $actualDir -File -Filter '*.txt' | Remove-Item -Force

& "$testBin/golden_runner.exe" $actualDir | Out-Null
if ($LASTEXITCODE -ne 0) { throw "golden_runner failed ($LASTEXITCODE)." }

# Predicate oracle: a white-box harness that #includes triangle.c to reach the
# internal predicates. It writes predicates.txt into the same actual dir, so
# the comparison/bless loop below treats it like any other baseline.
& "$testBin/predicate_oracle.exe" $actualDir | Out-Null
if ($LASTEXITCODE -ne 0) { throw "predicate_oracle failed ($LASTEXITCODE)." }

function Get-Normalized {
    param([string]$Path)
    (Get-Content -Raw -LiteralPath $Path) -replace "`r`n", "`n"
}

if ($Update) {
    New-Item -ItemType Directory -Force $goldenDir | Out-Null
    Copy-Item "$actualDir\*.txt" $goldenDir -Force
    $n = (Get-ChildItem "$goldenDir\*.txt").Count
    Write-Host "  Blessed $n golden file(s) in $goldenDir" -ForegroundColor Yellow
}
else {
    $goldenFiles = @(Get-ChildItem "$goldenDir\*.txt" -ErrorAction SilentlyContinue)
    if ($goldenFiles.Count -eq 0) {
        Write-Host '  No golden baseline found. Run with -Update to create it.' -ForegroundColor Yellow
        $failed = $true
    }
    foreach ($g in $goldenFiles) {
        $a = Join-Path $actualDir $g.Name
        if (-not (Test-Path $a)) {
            Write-Host "  MISSING  $($g.Name) (scenario not produced)" -ForegroundColor Red
            $failed = $true
            continue
        }
        if ([string]::Equals((Get-Normalized $g.FullName), (Get-Normalized $a), [StringComparison]::Ordinal)) {
            Write-Host "  PASS     $($g.Name)" -ForegroundColor Green
        }
        else {
            Write-Host "  FAIL     $($g.Name) (output changed vs baseline)" -ForegroundColor Red
            $diff = Compare-Object (Get-Content $g.FullName) (Get-Content $a) |
                    Select-Object -First 4
            $diff | ForEach-Object { Write-Host "             $($_.SideIndicator) $($_.InputObject)" }
            $failed = $true
        }
    }
    # Flag any new scenario that has no baseline yet.
    foreach ($a in @(Get-ChildItem "$actualDir\*.txt")) {
        if (-not (Test-Path (Join-Path $goldenDir $a.Name))) {
            Write-Host "  NEW      $($a.Name) (no baseline; run -Update to bless)" -ForegroundColor Yellow
            $failed = $true
        }
    }
}

# --- 3. Contract validators ---------------------------------------------- #

# Structural-invariant checks (topological validity, neighbour-slot semantics)
# run against Triangle's output for the shared scenarios. This is the
# contract-equivalence bar a reimplementation must meet - it does not bless
# anything, it just passes or fails.
Write-Host ''
Write-Host '== Contract validators ==' -ForegroundColor Cyan
& "$testBin/contract_validator.exe"
if ($LASTEXITCODE -ne 0) { $failed = $true }

Write-Host ''
if ($failed) { Write-Host 'FAILED' -ForegroundColor Red; exit 1 }
Write-Host 'OK' -ForegroundColor Green
exit 0
