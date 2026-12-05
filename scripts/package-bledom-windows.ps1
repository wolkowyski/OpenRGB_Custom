<#
    Packages the Windows build of the BLEDOM fork into a portable zip.

    Run after building (qmake + jom/nmake) from the repository root, with the Qt
    bin folder in PATH so windeployqt is found:

        powershell -File scripts\package-bledom-windows.ps1 -Version bledom-v1.4

    Output: dist\OpenRGB-BLEDOM-Windows-x64.zip and dist\SHA256SUMS.txt
#>
param(
    [string]$Version = "dev",
    [string]$BuildDir = "release",
    [string]$OutDir = "dist"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path (Join-Path $BuildDir "OpenRGB.exe"))) {
    throw "$BuildDir\OpenRGB.exe not found, build first"
}

$package = Join-Path $OutDir "OpenRGB-BLEDOM"
if (Test-Path $OutDir) { Remove-Item $OutDir -Recurse -Force }
New-Item -ItemType Directory -Force $package | Out-Null

# The executable plus what OpenRGB.pro copies next to it (libusb, hidapi, PawnIO modules,
# translations). Build leftovers such as the precompiled header object stay out.
Get-ChildItem $BuildDir -File |
    Where-Object { $_.Name -eq "OpenRGB.exe" -or $_.Extension -in ".dll", ".bin", ".qm" } |
    Copy-Item -Destination $package

windeployqt --release --no-compiler-runtime --no-opengl-sw --no-system-d3d-compiler --no-translations `
    --dir $package (Join-Path $package "OpenRGB.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

Copy-Item LICENSE $package
(Get-Content "scripts\bledom-windows-README.txt" -Raw).Replace("{VERSION}", $Version) |
    Set-Content (Join-Path $package "README.txt") -Encoding utf8 -NoNewline

$zip = Join-Path $OutDir "OpenRGB-BLEDOM-Windows-x64.zip"
Compress-Archive -Path $package -DestinationPath $zip
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
# LF line ending, so `sha256sum -c SHA256SUMS.txt` works on Linux and Git Bash too
$sums = Join-Path (Resolve-Path $OutDir) "SHA256SUMS.txt"
[System.IO.File]::WriteAllText($sums, "$hash  $(Split-Path $zip -Leaf)`n")

Get-ChildItem $package -Recurse -File | Measure-Object -Property Length -Sum |
    ForEach-Object { "{0} files, {1:N1} MB unpacked" -f $_.Count, ($_.Sum / 1MB) }
Get-Item $zip | ForEach-Object { "{0} ({1:N1} MB)" -f $_.Name, ($_.Length / 1MB) }
