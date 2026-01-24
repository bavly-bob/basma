<#
.SYNOPSIS
    Build script for Basma Center Booking Platform
#>

$ErrorActionPreference = 'Stop'

function Write-Color {
    param($Text, $Color = 'White')
    Write-Host $Text -ForegroundColor $Color
}

function Run-Cmd {
    param($Exe, $ArgsList)
    $CmdString = "$Exe $([string]::Join(' ', $ArgsList))"
    Write-Color "Executing: $CmdString" 'Cyan'
    
    & $Exe @ArgsList
    if ($LASTEXITCODE -ne 0) {
        Write-Color "Command failed: $CmdString" 'Red'
        exit $LASTEXITCODE
    }
}

# Set working directory to script location
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
Set-Location $ScriptDir

# 1. Find vcpkg
Write-Color "Locating vcpkg..." 'Cyan'
$vcpkgExe = "vcpkg"
$vcpkgRoot = $null

$PossiblePaths = @(
    "$env:VCPKG_ROOT\vcpkg.exe",
    "C:\vcpkg\vcpkg.exe",
    "$env:USERPROFILE\vcpkg\vcpkg.exe",
    "$ScriptDir\vcpkg\vcpkg.exe"
)

foreach ($Path in $PossiblePaths) {
    if (Test-Path $Path) {
        $vcpkgExe = $Path
        $vcpkgRoot = Split-Path -Parent $Path
        break
    }
}

if (-not $vcpkgRoot) {
    # Check if vcpkg is in PATH
    try {
        $vcpkgPath = (Get-Command vcpkg -ErrorAction Stop).Source
        $vcpkgExe = $vcpkgPath
        $vcpkgRoot = Split-Path -Parent $vcpkgPath
    }
    catch {
        Write-Color "Error: vcpkg not found. Please install vcpkg or set VCPKG_ROOT." 'Red'
        exit 1
    }
}

Write-Color "Using vcpkg at: $vcpkgExe" 'Green'

# 2. Install Dependencies
Write-Color "Installing dependencies..." 'Cyan'
$Packages = @("crow", "mongo-cxx-driver", "openssl", "curl")
$Triplet = "x64-windows"

# Create a flat array of arguments for Run-Cmd
$VcpkgArgs = @("install")
$VcpkgArgs += $Packages
$VcpkgArgs += @("--triplet", $Triplet)

Run-Cmd $vcpkgExe $VcpkgArgs

# 0. Clean Build Directory
Write-Color "Cleaning build directory..." 'Cyan'
if (Test-Path "build") {
    Remove-Item -Recurse -Force "build" -ErrorAction SilentlyContinue
}

# 3. Configure CMake
Write-Color "Configuring CMake..." 'Cyan'
$Toolchain = "$vcpkgRoot\scripts\buildsystems\vcpkg.cmake"

if (-not (Test-Path $Toolchain)) {
    Write-Color "Error: Toolchain file not found at $Toolchain" 'Red'
    exit 1
}

$Generators = @(
    "Visual Studio 17 2022",
    "Visual Studio 16 2019",
    "Visual Studio 15 2017",
    "Ninja"
)

$Configured = $false

foreach ($Gen in $Generators) {
    Write-Color "Attempting generator: $Gen" 'Yellow'
    
    $CMakeArgs = @(
        "-B", "build",
        "-S", ".",
        "-G", "$Gen",
        "-DCMAKE_TOOLCHAIN_FILE=$Toolchain",
        "-DVCPKG_TARGET_TRIPLET=$Triplet"
    )
    
    if ($Gen -ne "Ninja") {
        $CMakeArgs += "-A"
        $CMakeArgs += "x64"
    }

    try {
        Write-Color "Running CMake..." 'Cyan'
        cmake @CMakeArgs
        if ($LASTEXITCODE -eq 0) {
            $Configured = $true
            Write-Color "Configuration successful with $Gen" 'Green'
            break
        }
        else {
            Write-Color "Generator $Gen failed with exit code $LASTEXITCODE. Cleaning up for next attempt..." 'Yellow'
            if (Test-Path "build") {
                Remove-Item -Recurse -Force "build" -ErrorAction SilentlyContinue
            }
        }
    }
    catch {
        Write-Color "Generator $Gen failed: $_" 'DarkGray'
        if (Test-Path "build") {
            Remove-Item -Recurse -Force "build" -ErrorAction SilentlyContinue
        }
    }
}

if (-not $Configured) {
    Write-Color "All generators failed. Please verify Visual Studio C++ workload is installed." 'Red'
    exit 1
}

# 4. Build
Write-Color "Building Project (Release)..." 'Cyan'
Run-Cmd "cmake" @("--build", "build", "--config", "Release")

Write-Color "Build Complete! Executable is in build/Release/" 'Green'
