<#
.SYNOPSIS
    Run script for Basma Center Booking Platform
    Loads environment variables from config/.env and starts the server
#>

$ErrorActionPreference = 'Stop'

function Write-Color {
    param($Text, $Color = 'White')
    Write-Host $Text -ForegroundColor $Color
}

# Set working directory to script location
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
Set-Location $ScriptDir

# Check for executable
$ExePath = "$ScriptDir\build\Release\basma_server.exe"
if (-not (Test-Path $ExePath)) {
    Write-Color "Error: Server executable not found at $ExePath" 'Red'
    Write-Color "Please run .\build.ps1 first." 'Yellow'
    exit 1
}

# Load .env file
$EnvFile = "$ScriptDir\config\.env"
if (Test-Path $EnvFile) {
    Write-Color "Loading environment variables from $EnvFile..." 'Cyan'
    $Lines = Get-Content $EnvFile
    foreach ($Line in $Lines) {
        if ($Line -match '^\s*#' -or $Line -match '^\s*$') { continue }
        
        $Parts = $Line -split '=', 2
        if ($Parts.Count -eq 2) {
            $Key = $Parts[0].Trim()
            $Value = $Parts[1].Trim()
            
            # Remove quotes if present
            if ($Value -match '^"(.*)"$') { $Value = $Matches[1] }
            elseif ($Value -match "^'(.*)'$") { $Value = $Matches[1] }
            
            [System.Environment]::SetEnvironmentVariable($Key, $Value, [System.EnvironmentVariableTarget]::Process)
            # Write-Host "Set $Key"
        }
    }
}
else {
    Write-Color "Warning: No .env file found at $EnvFile" 'Yellow'
    Write-Color "Server may fail if environment variables are not set elsewhere." 'Yellow'
}

# Run Server
Write-Color "Starting Basma Center Server..." 'Green'
Write-Color "----------------------------------------" 'Gray'

& $ExePath
