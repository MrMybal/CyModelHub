# SPDX-FileCopyrightText: 2026 Cyberalien
# SPDX-License-Identifier: GPL-3.0-only

param(
    [string]$Engine = '',
    [string]$Previous = '',
    [string]$Output = '',
    [string]$BuildDir = 'build/release',
    [string]$SDKRoot = '',
    [string]$CyUIRoot = '',
    [switch]$SkipBuild,
    [switch]$OfflineOnly
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$programFiles32 = [Environment]::GetEnvironmentVariable('ProgramFiles(x86)')
if (!$Engine) {
    $Engine = Join-Path $root 'build\release-tools\cyinstaller\cyinstall-win-x64\cyinstall.exe'
}
if (!(Test-Path -LiteralPath $Engine -PathType Leaf)) {
    throw 'Build CyInstaller or pass the trusted cyinstall.exe path with -Engine.'
}
$Engine = (Resolve-Path -LiteralPath $Engine).Path
if (!(Test-Path -LiteralPath (Join-Path (Split-Path -Parent $Engine) 'cyinstall-ui.exe') -PathType Leaf)) {
    throw 'The matching cyinstall-ui.exe must be next to cyinstall.exe.'
}
$build = if ([IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $root $BuildDir }
if (!$SkipBuild) {
    $servicePath = Join-Path $build 'CyModelHubService.exe'
    if (Get-Process CyModelHubService -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $servicePath }) {
        & (Join-Path $build 'CyModelHubCli.exe') stop-for-update
        if ($LASTEXITCODE -ne 0) { throw 'Stop the active workspace service before building the installer.' }
    }
    & (Join-Path $PSScriptRoot 'build.ps1') -BuildDir $BuildDir -SDKRoot $SDKRoot -CyUIRoot $CyUIRoot
}

$service = Join-Path $build 'CyModelHubService.exe'
$version = & $service --version
if ($LASTEXITCODE -ne 0 -or $version -notmatch '^\d+\.\d+\.\d+$') { throw 'Cannot read the release build version.' }
$project = Get-Content -LiteralPath (Join-Path $root 'CMakeLists.txt') -Raw
if ($project -notmatch "project\(CyModelHub VERSION $([regex]::Escape($version)) ") {
    throw 'The release build version differs from the source version.'
}

$vswhere = Join-Path $programFiles32 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Visual Studio 2022 with the C++ tools is required.' }
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$redist = Get-ChildItem -LiteralPath (Join-Path $vs 'VC\Redist\MSVC') -Directory |
    Where-Object { $_.Name -match '^\d+\.\d+\.\d+$' -and (Test-Path -LiteralPath (Join-Path $_.FullName 'x64\Microsoft.VC143.CRT')) } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (!$redist) { throw 'The x64 Visual C++ redistributable directory is missing.' }

$stage = Join-Path $root ("build\installer-stage-" + [Guid]::NewGuid().ToString('N'))
& $cmake --install $build --component Hub --prefix $stage
if ($LASTEXITCODE -ne 0) { throw 'The release build could not be staged.' }
if (!(Test-Path -LiteralPath (Join-Path $stage 'CyModelHub.exe') -PathType Leaf)) {
    throw 'The Windows desktop application is missing. Build without -NoApp before packaging.'
}
$crt = Join-Path $redist.FullName 'x64\Microsoft.VC143.CRT'
foreach ($file in @('msvcp140.dll', 'msvcp140_atomic_wait.dll', 'vcruntime140.dll', 'vcruntime140_1.dll')) {
    Copy-Item -LiteralPath (Join-Path $crt $file) -Destination (Join-Path $stage $file)
}

Copy-Item -LiteralPath (Join-Path $root '.cyinstaller\CyInstaller-MIT.txt') -Destination (Join-Path $stage 'licenses\CyInstaller-MIT.txt')

# The setup packer reads the icon and license next to the staged manifest.
$assets = Join-Path $root ('build\cyinstaller-assets-' + [Guid]::NewGuid().ToString('N'))
New-Item -Path $assets -ItemType Directory | Out-Null
$manifest = Join-Path $assets 'cyinstaller.json'
Copy-Item -LiteralPath (Join-Path $root '.cyinstaller\cyinstaller.json') -Destination $manifest
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination $assets
Copy-Item -LiteralPath (Join-Path $root 'assets\branding\cymodelhub.ico') -Destination $assets

& $Engine manifest validate $manifest
if ($LASTEXITCODE -ne 0) { throw 'The CyInstaller manifest is invalid.' }
if (!$Output) { $Output = Join-Path $root "dist\v$version" }
if (![IO.Path]::IsPathRooted($Output)) { $Output = Join-Path (Get-Location).Path $Output }
$Output = [IO.Path]::GetFullPath($Output)
$arguments = @('release', '--manifest', $manifest, '--changelog', (Join-Path $root 'CHANGELOG.md'),
               '--app-dir', $stage, '--version', $version, '--platform', 'win-x64', '--out', $Output)
if ($Previous) { $arguments += @('--previous', (Resolve-Path -LiteralPath $Previous).Path) }
if ($OfflineOnly) { $arguments += '--no-websetup' }
& $Engine @arguments
if ($LASTEXITCODE -ne 0) { throw 'CyInstaller release generation failed.' }
Write-Output $Output
