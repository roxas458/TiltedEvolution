# Local validation for the unofficial development branch. Does not publish artifacts.
[CmdletBinding()]
param(
    [ValidateSet('latest', '1.6.1170')]
    [string]$SkyrimVersion = 'latest',
    [switch]$FullBuild
)

$ErrorActionPreference = 'Stop'

function Invoke-Checked {
    param([string]$Executable, [string[]]$Arguments)
    Write-Host ('> ' + $Executable + ' ' + ($Arguments -join ' '))
    & $Executable @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Executable failed with exit code $LASTEXITCODE"
    }
}

$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
Push-Location $root
try {
    if (-not (Test-Path 'xmake.lua') -or -not (Test-Path '.gitmodules')) {
        throw 'Run this script from a TiltedEvolution checkout.'
    }
    Get-Command git, xmake -CommandType Application -ErrorAction Stop | Out-Null
    Invoke-Checked -Executable 'git' -Arguments @('rev-parse', 'HEAD')
    Invoke-Checked -Executable 'xmake' -Arguments @('--version')

    $submodules = & git submodule status --recursive
    if ($LASTEXITCODE -ne 0) { throw 'Unable to inspect git submodules.' }
    $submodules | ForEach-Object { Write-Host $_ }
    if ($submodules | Where-Object { $_ -match '^[-+U]' }) {
        throw 'Submodules are missing, mismatched or conflicted. Inspect them before running git submodule update --init --recursive.'
    }

    Invoke-Checked -Executable 'xmake' -Arguments @('config', '--plat=windows', '--arch=x64', '--mode=releasedbg', "--skyrim_version=$SkyrimVersion", '--yes')
    Invoke-Checked -Executable 'xmake' -Arguments @('build', '-y', 'TPTests')
    Invoke-Checked -Executable 'xmake' -Arguments @('run', 'TPTests')
    if ($FullBuild) {
        Invoke-Checked -Executable 'xmake' -Arguments @('-y')
    }
    Write-Host 'Requested native validation completed. Gameplay and packaging are not verified.'
}
finally {
    Pop-Location
}
