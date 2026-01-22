<#
.SYNOPSIS
    Build script for Basma Center Booking Platform
    
.DESCRIPTION
    This script automates the CMake configuration and build process.
    It attempts to locate vcpkg and configure the project.
    
.EXAMPLE
    .\build.ps1
#>

$ErrorActionPreference = "Stop"

function Write-Color($Text, $Color) {
    Write-Host $Text -ForegroundColor $Color
}

# 1. Check for VCPKG
$vcpkgPath = $env:VCPKG_ROOT
if (-not $vcpkgPath) {
    # Try common locations
    $commonPaths = @("C:\vcpkg", "C:\src\vcpkg", "$env:USERPROFILE\vcpkg")
    foreach ($path in $commonPaths) {
        if (Test-Path "$path\scripts\buildsystems\vcpkg.cmake") {
            $vcpkgPath = $path
            break
        }
    }
}

if (-not $vcpkgPath) {
    Write-Color "Error: vcpkg not found." "Red"
    Write-Color "Please install vcpkg and set the VCPKG_ROOT environment variable." "Yellow"
    Write-Color "Download from: https://github.com/microsoft/vcpkg" "Yellow"
    Write-Color "Quick Setup:" "Cyan"
    Write-Color "  git clone https://github.com/microsoft/vcpkg" "Cyan"
    Write-Color "  .\vcpkg\bootstrap-vcpkg.bat" "Cyan"
    exit 1
}

Write-Color "Found vcpkg at: $vcpkgPath" "Green"

# 2. Setup Environment
if (-not (Test-Path "config\.env")) {
    Write-Color "Creating config\.env from template..." "Yellow"
    Copy-Item "config\.env.example" "config\.env"
    Write-Color "IMPORTANT: Please edit config\.env with your actual credentials!" "Red"
}
else {
    Write-Color "Config file found." "Green"
}

# 2.5 Install Dependencies
Write-Color "Installing dependencies..." "Cyan"
$packages = "crow:x64-windows mongo-cxx-driver:x64-windows openssl:x64-windows curl:x64-windows"
$installCmd = "$vcpkgPath\vcpkg install $packages"
Invoke-Expression $installCmd
if ($LASTEXITCODE -ne 0) {
    Write-Color "Dependency installation failed. Please ensure Visual Studio C++ workload is installed." "Red"
    exit 1
}

# 3. Configure with CMake
Write-Color "Configuring CMake..." "Cyan"
$toolchain = "$vcpkgPath\scripts\buildsystems\vcpkg.cmake"

try {
    cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DVCPKG_TARGET_TRIPLET=x64-windows
}
catch {
    Write-Color "CMake configuration failed." "Red"
    exit 1
}

# 4. Build
Write-Color "Building Project..." "Cyan"
try {
    cmake --build build --config Release
}
catch {
    Write-Color "Build failed." "Red"
    exit 1
}

Write-Color "Build Complete!" "Green"
Write-Color "Run the server using: .\build\Release\basma_server.exe" "Cyan"
