<#
.SYNOPSIS
    Builds CatanTests, runs it under OpenCppCoverage and writes an HTML report.

.DESCRIPTION
    Windows only (MSVC + OpenCppCoverage). Measures the code in CatanLogic/src and CatanLogic/include.
    The tests, the mocks and GoogleTest are left out of the report. There is no minimum percentage: the script
    never fails because of low coverage, it only reports it, so the goal is simply the best coverage we can get.

    Install the tool once with:  winget install OpenCppCoverage.OpenCppCoverage

.PARAMETER NoBuild
    Skip configure and build; use the CatanTests.exe that is already there.

.PARAMETER Open
    Open the HTML report in the browser when the run is done.

.EXAMPLE
    .\scripts\coverage.ps1 -Open
#>
[CmdletBinding()]
param(
    [switch]$NoBuild,
    [switch]$Open
)

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $repoRoot 'out\coverage-build'
$reportDir = Join-Path $repoRoot 'coverage\report'
$coberturaFile = Join-Path $repoRoot 'coverage\coverage.xml'
$configuration = 'Debug'   # Debug keeps the PDBs and does not optimise code away, so the lines match the source

function Find-OpenCppCoverage {
    $onPath = Get-Command 'OpenCppCoverage.exe' -ErrorAction SilentlyContinue
    if ($onPath) { return $onPath.Source }

    $roots = @($env:ProgramFiles, ${env:ProgramFiles(x86)}, "$env:LOCALAPPDATA\Programs") | Where-Object { $_ }
    foreach ($root in $roots) {
        $candidate = Join-Path $root 'OpenCppCoverage\OpenCppCoverage.exe'
        if (Test-Path $candidate) { return $candidate }
    }
    throw 'OpenCppCoverage not found. Install it with: winget install OpenCppCoverage.OpenCppCoverage'
}

function Invoke-Checked {
    param([string]$Description, [scriptblock]$Command)
    & $Command
    if ($LASTEXITCODE -ne 0) { throw "$Description failed (exit code $LASTEXITCODE)." }
}

# Prints the line coverage of every file (lowest first) and the total, read from the Cobertura report.
function Show-Summary {
    param([string]$CoberturaFile)

    [xml]$xml = Get-Content -LiteralPath $CoberturaFile
    $rows = foreach ($class in $xml.SelectNodes('//class')) {
        $lines = @($class.SelectNodes('lines/line'))
        if ($lines.Count -eq 0) { continue }
        $hit = @($lines | Where-Object { [int]$_.hits -gt 0 }).Count
        [pscustomobject]@{
            File    = $class.filename -replace '^.*?CatanLogic\\', ''
            Covered = $hit
            Lines   = $lines.Count
            Percent = [math]::Round(100.0 * $hit / $lines.Count, 1)
        }
    }

    Write-Host ''
    Write-Host '== Line coverage (lowest first) ==' -ForegroundColor Cyan
    $rows | Sort-Object Percent, File | Format-Table `
        @{ Label = 'Percent'; Expression = { '{0,5}%' -f $_.Percent }; Align = 'Right' },
        @{ Label = 'Lines'; Expression = { '{0}/{1}' -f $_.Covered, $_.Lines }; Align = 'Right' },
        File -AutoSize

    $covered = ($rows | Measure-Object Covered -Sum).Sum
    $total = ($rows | Measure-Object Lines -Sum).Sum
    $percent = if ($total -gt 0) { [math]::Round(100.0 * $covered / $total, 1) } else { 0 }
    Write-Host ("Total: {0}% ({1} of {2} lines)" -f $percent, $covered, $total) -ForegroundColor Green
}

$openCppCoverage = Find-OpenCppCoverage
$testExe = Join-Path $buildDir "bin\$configuration\CatanTests.exe"

if (-not $NoBuild) {
    Write-Host '== Configure ==' -ForegroundColor Cyan
    Invoke-Checked 'CMake configure' { cmake -S $repoRoot -B $buildDir -DCATAN_BUILD_UI=OFF }

    Write-Host '== Build ==' -ForegroundColor Cyan
    Invoke-Checked 'CMake build' { cmake --build $buildDir --config $configuration --target CatanTests }
}

if (-not (Test-Path $testExe)) { throw "Test executable not found: $testExe (run without -NoBuild)." }

if (Test-Path $reportDir) { Remove-Item -Recurse -Force $reportDir }
New-Item -ItemType Directory -Force -Path $reportDir | Out-Null

Write-Host '== Run tests with coverage ==' -ForegroundColor Cyan
$logicDir = Join-Path $repoRoot 'CatanLogic'
& $openCppCoverage `
    --quiet `
    --sources "$logicDir\src" `
    --sources "$logicDir\include" `
    --export_type "html:$reportDir" `
    --export_type "cobertura:$coberturaFile" `
    -- $testExe --gtest_brief=1
$testExitCode = $LASTEXITCODE

$indexFile = Join-Path $reportDir 'index.html'
if (-not (Test-Path $indexFile) -or -not (Test-Path $coberturaFile)) {
    throw 'OpenCppCoverage did not write a report.'
}

Show-Summary $coberturaFile
Write-Host "Report: $indexFile" -ForegroundColor Green
if ($Open) { Start-Process $indexFile }

# Failing tests are a real failure; low coverage is not.
if ($testExitCode -ne 0) { throw "CatanTests failed (exit code $testExitCode)." }
