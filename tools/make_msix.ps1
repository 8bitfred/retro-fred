<#
.SYNOPSIS
Creates an MSIX package from a CMake build tree of the Windows version of the game.

.DESCRIPTION
Installs the build (the executable, the SDL3 DLLs, the Visual C++ runtime, the sprites and the
sounds) in a staging directory, adds the manifest and the logos, and packs it with makeappx.
The package is not signed: the Microsoft Store signs it when it is published. -IdentityName and
-Publisher must be the values assigned to the app in the Partner Center.
#>
param(
    [Parameter(Mandatory = $true)] [string] $BuildDir,
    [Parameter(Mandatory = $true)] [string] $Output,
    [ValidateSet('x64', 'x86')] [string] $Architecture = 'x64',
    [string] $Publisher = 'CN=8bitfred',
    [string] $IdentityName = '8bitfred.RetroFred'
)

$ErrorActionPreference = 'Stop'
$source = Split-Path -Parent $PSScriptRoot
$staging = Join-Path ([IO.Path]::GetTempPath()) "retro-fred-msix-$Architecture"
if (Test-Path $staging) { Remove-Item -Recurse -Force $staging }

# The version in the build tree has three components, MSIX needs four
$version = ((Get-Content (Join-Path $BuildDir 'version') -Raw).Trim()) + '.0'

cmake --install $BuildDir --config Release --prefix $staging
if ($LASTEXITCODE -ne 0) { throw 'cmake --install failed' }

# The console version, and the license, are not needed in the package
Remove-Item -Force -ErrorAction SilentlyContinue (Join-Path $staging 'retro-fred-console.exe')

$manifest = Get-Content (Join-Path $source 'msix/AppxManifest.xml.in') -Raw
$manifest = $manifest.Replace('@IDENTITY_NAME@', $IdentityName).Replace('@PUBLISHER@', $Publisher).Replace('@VERSION@', $version).Replace('@ARCHITECTURE@', $Architecture)
Set-Content -Path (Join-Path $staging 'AppxManifest.xml') -Value $manifest -Encoding UTF8

# Make the logos from the application icon
Add-Type -AssemblyName System.Drawing
$assets = Join-Path $staging 'Assets'
New-Item -ItemType Directory -Path $assets | Out-Null
$icon = [System.Drawing.Image]::FromFile((Join-Path $source 'assets/sprites/fred_icon.png'))
foreach ($logo in @(@('StoreLogo', 50), @('Square44x44Logo', 44), @('Square150x150Logo', 150))) {
    $size = $logo[1]
    $bitmap = New-Object System.Drawing.Bitmap($size, $size)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $graphics.DrawImage($icon, 0, 0, $size, $size)
    $graphics.Dispose()
    $bitmap.Save((Join-Path $assets "$($logo[0]).png"), [System.Drawing.Imaging.ImageFormat]::Png)
    $bitmap.Dispose()
}
$icon.Dispose()

# Find the newest Windows SDK tools
function Find-SdkTool([string] $name) {
    $tool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\$name" |
        Sort-Object { [version]$_.Directory.Parent.Name } -Descending | Select-Object -First 1
    if (-not $tool) { throw "$name not found: install the Windows SDK" }
    return $tool.FullName
}

if (Test-Path $Output) { Remove-Item -Force $Output }
& (Find-SdkTool 'makeappx.exe') pack /d $staging /p $Output /o
if ($LASTEXITCODE -ne 0) { throw 'makeappx failed' }
Write-Host "Created $Output"
