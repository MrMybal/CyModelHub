# SPDX-FileCopyrightText: 2026 Cyberalien
# SPDX-License-Identifier: GPL-3.0-only
param([ValidateSet('win-x64', 'linux-x64')][string]$Platform = 'win-x64')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$pin = Get-Content -LiteralPath (Join-Path $root '.cyinstaller/engine.json') -Raw | ConvertFrom-Json
$directory = Join-Path $root 'build/release-tools/cyinstaller'
New-Item -ItemType Directory -Path $directory -Force | Out-Null
$archive = Join-Path $directory "cyinstall-$Platform.zip"
if (!(Test-Path -LiteralPath $archive)) {
    Invoke-WebRequest "https://github.com/$($pin.repository)/releases/download/$($pin.tag)/cyinstall-$Platform.zip" -OutFile $archive
}
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLower() -ne $pin.assets.$Platform) {
    throw 'CyInstaller archive SHA-256 does not match the pinned release. Do not execute it.'
}
$destination = Join-Path $directory "cyinstall-$Platform"
Expand-Archive -LiteralPath $archive -DestinationPath $destination -Force
Write-Output $destination
