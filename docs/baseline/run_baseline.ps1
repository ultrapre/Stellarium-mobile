# Build and run the numerical baseline against the current working tree.
# Usage:
#   powershell -ExecutionPolicy Bypass -File docs\baseline\run_baseline.ps1
#   powershell -ExecutionPolicy Bypass -File docs\baseline\run_baseline.ps1 -Compare

param(
    [switch]$Compare,
    [string]$Reference = 'baseline.json'
)

$ErrorActionPreference = 'Stop'
$qtRoot = 'D:\Qt\Qt5.14.2'
$qtBin = Join-Path $qtRoot '5.14.2\mingw73_32\bin'
$mingwBin = Join-Path $qtRoot 'Tools\mingw730_32\bin'
$env:PATH = "$qtBin;$mingwBin;$env:PATH"

$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$build = Join-Path $here 'build'
New-Item -ItemType Directory -Force -Path $build | Out-Null

Push-Location $build
try {
    & (Join-Path $qtBin 'qmake.exe') (Join-Path $here 'baseline.pro')
    if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
    & (Join-Path $mingwBin 'mingw32-make.exe') -j4
    if ($LASTEXITCODE -ne 0) { throw 'make failed' }

    $exe = Join-Path $build 'release\core_baseline.exe'
    if (-not (Test-Path $exe)) { $exe = Join-Path $build 'core_baseline.exe' }
    $outFile = Join-Path $here 'baseline_current.json'
    $json = & $exe | Out-String
    [System.IO.File]::WriteAllText($outFile, $json, (New-Object System.Text.UTF8Encoding($false)))
    Write-Host "Wrote $outFile"

    if ($Compare) {
        $ref = Join-Path $here $Reference
        if (Test-Path $ref) {
            $diff = Compare-Object (Get-Content $ref) (Get-Content $outFile)
            if ($diff) {
                Write-Host 'BASELINE DIFF:'
                $diff | Format-Table -AutoSize
                exit 2
            }
            Write-Host 'BASELINE MATCH'
        } else {
            Write-Host 'No baseline.json yet; baseline_current.json is the new reference.'
        }
    }
}
finally {
    Pop-Location
}
