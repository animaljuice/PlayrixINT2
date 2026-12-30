# Installs the toolchain for the match3 project on Windows and builds it once.
# Requires winget (Windows 10 1809+ / Windows 11, "App Installer" from MS Store).
# Usage: setup.bat [-NoBuild]   (or: powershell -ExecutionPolicy Bypass -File setup.ps1 [-NoBuild])
param([switch]$NoBuild)

$ErrorActionPreference = 'Stop'
$Root = $PSScriptRoot

function Step($msg) { Write-Host "==> $msg" -ForegroundColor Cyan }
function Ok($msg)   { Write-Host "    $msg" -ForegroundColor Green }

function Refresh-Path {
    $machine = [Environment]::GetEnvironmentVariable('Path', 'Machine')
    $user    = [Environment]::GetEnvironmentVariable('Path', 'User')
    $env:Path = "$machine;$user"
}

function Has-Command($name) { return [bool](Get-Command $name -ErrorAction SilentlyContinue) }

function Winget-Install($id, $extraArgs) {
    $wargs = @('install', '--id', $id, '-e', '--source', 'winget',
               '--accept-package-agreements', '--accept-source-agreements') + $extraArgs
    & winget @wargs
    # -1978335189 = already installed / no applicable upgrade
    if ($LASTEXITCODE -ne 0 -and $LASTEXITCODE -ne -1978335189) {
        throw "winget install $id failed (exit code $LASTEXITCODE)"
    }
}

function Find-MsvcInstall {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) { return $null }
    $path = & $vswhere -latest -products * -version '[17.0,19.0)' `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($path) { return $path } else { return $null }
}

if (-not (Has-Command winget)) {
    throw "winget not found. Install 'App Installer' from Microsoft Store and re-run."
}

# ---- MSVC (Visual Studio 2022 Build Tools: C++ workload + Windows SDK) ----
Step 'MSVC compiler'
$vs = Find-MsvcInstall
if ($vs) {
    Ok "found: $vs"
} else {
    Write-Host '    installing Visual Studio 2022 Build Tools (C++ workload, ~3-5 GB). Accept the UAC prompt...'
    Winget-Install 'Microsoft.VisualStudio.2022.BuildTools' @(
        '--override', '--wait --passive --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended')
    $vs = Find-MsvcInstall
    if (-not $vs) { throw 'MSVC still not found after installing Build Tools.' }
    Ok "installed: $vs"
}

# ---- CMake / Ninja / Git ----
foreach ($tool in @(
        @{ Cmd = 'cmake'; Id = 'Kitware.CMake' },
        @{ Cmd = 'ninja'; Id = 'Ninja-build.Ninja' },
        @{ Cmd = 'git';   Id = 'Git.Git' })) {
    Step $tool.Cmd
    if (Has-Command $tool.Cmd) {
        Ok "found: $((Get-Command $tool.Cmd).Source)"
    } else {
        Winget-Install $tool.Id @()
        Refresh-Path
        if (-not (Has-Command $tool.Cmd)) {
            throw "$($tool.Cmd) installed but not on PATH. Open a new terminal and re-run setup."
        }
        Ok "installed: $((Get-Command $tool.Cmd).Source)"
    }
}

$cmakeVer = [version](((& cmake --version | Select-Object -First 1) -split ' ')[2] -replace '-.*$', '')
if ($cmakeVer -lt [version]'3.21') {
    Step "CMake $cmakeVer is too old (need 3.21+), upgrading"
    & winget upgrade --id Kitware.CMake -e --accept-package-agreements --accept-source-agreements
    Refresh-Path
}
Ok "cmake $cmakeVer"

if ($NoBuild) { exit 0 }

Step 'Configure + build (debug)'
& $env:ComSpec /c "`"$Root\build.bat`" debug"
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }

Write-Host ''
Write-Host 'All set. Run: build\debug\bin\match3.exe' -ForegroundColor Green
Write-Host 'Open the folder (CMakeLists.txt / CMakePresets.json) in any IDE, code goes to src\.'