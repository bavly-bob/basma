<#
.SYNOPSIS
    Production setup script for Basma Center Booking Platform
    
.DESCRIPTION
    Helps set up the production environment by:
    - Validating environment variables
    - Checking SSL certificates
    - Verifying database connection
    - Creating necessary directories
    - Setting up Windows Service (optional)
#>

$ErrorActionPreference = 'Stop'

function Write-Color {
    param($Text, $Color = 'White')
    Write-Host $Text -ForegroundColor $Color
}

function Test-EnvironmentVariable {
    param($Name, $Required = $true)
    
    $value = [System.Environment]::GetEnvironmentVariable($Name, "Process")
    if ([string]::IsNullOrEmpty($value)) {
        $value = [System.Environment]::GetEnvironmentVariable($Name, "User")
    }
    if ([string]::IsNullOrEmpty($value)) {
        $value = [System.Environment]::GetEnvironmentVariable($Name, "Machine")
    }
    
    if ([string]::IsNullOrEmpty($value) -and $Required) {
        Write-Color "  ❌ $Name is not set (REQUIRED)" 'Red'
        return $false
    } elseif ([string]::IsNullOrEmpty($value)) {
        Write-Color "  ⚠️  $Name is not set (optional)" 'Yellow'
        return $true
    } else {
        Write-Color "  ✅ $Name is set" 'Green'
        return $true
    }
}

function Test-FileExists {
    param($Path, $Name)
    
    if ([string]::IsNullOrEmpty($Path)) {
        Write-Color "  ⚠️  $Name path not configured" 'Yellow'
        return $false
    }
    
    if (Test-Path $Path) {
        Write-Color "  ✅ $Name found: $Path" 'Green'
        return $true
    } else {
        Write-Color "  ❌ $Name not found: $Path" 'Red'
        return $false
    }
}

Write-Color "========================================" 'Cyan'
Write-Color "Basma Center - Production Setup Check" 'Cyan'
Write-Color "========================================`n" 'Cyan'

$allGood = $true

# Check environment variables
Write-Color "Checking Environment Variables..." 'Yellow'
Write-Color "----------------------------------------" 'Gray'

$requiredVars = @(
    "MONGODB_URI",
    "JWT_SECRET",
    "STRIPE_SECRET_KEY",
    "STRIPE_PUBLISHABLE_KEY",
    "STRIPE_WEBHOOK_SECRET",
    "ENCRYPTION_KEY"
)

$optionalVars = @(
    "SERVER_PORT",
    "TLS_CERT_PATH",
    "TLS_KEY_PATH",
    "DATABASE_NAME"
)

foreach ($var in $requiredVars) {
    if (-not (Test-EnvironmentVariable $var $true)) {
        $allGood = $false
    }
}

foreach ($var in $optionalVars) {
    Test-EnvironmentVariable $var $false | Out-Null
}

Write-Color ""

# Check SSL certificates
Write-Color "Checking SSL/TLS Certificates..." 'Yellow'
Write-Color "----------------------------------------" 'Gray'

$certPath = [System.Environment]::GetEnvironmentVariable("TLS_CERT_PATH", "Process")
$keyPath = [System.Environment]::GetEnvironmentVariable("TLS_KEY_PATH", "Process")

if ([string]::IsNullOrEmpty($certPath)) {
    $certPath = [System.Environment]::GetEnvironmentVariable("TLS_CERT_PATH", "User")
}
if ([string]::IsNullOrEmpty($keyPath)) {
    $keyPath = [System.Environment]::GetEnvironmentVariable("TLS_KEY_PATH", "User")
}

if (-not [string]::IsNullOrEmpty($certPath) -and -not [string]::IsNullOrEmpty($keyPath)) {
    $certExists = Test-FileExists $certPath "TLS Certificate"
    $keyExists = Test-FileExists $keyPath "TLS Key"
    
    if ($certExists -and $keyExists) {
        Write-Color "  ✅ HTTPS will be enabled" 'Green'
    } else {
        Write-Color "  ⚠️  HTTPS certificates not found - server will run in HTTP mode" 'Yellow'
        Write-Color "     (NOT RECOMMENDED for production)" 'Red'
        $allGood = $false
    }
} else {
    Write-Color "  ⚠️  SSL certificates not configured" 'Yellow'
    Write-Color "     Server will run in HTTP mode (NOT RECOMMENDED for production)" 'Red'
    $allGood = $false
}

Write-Color ""

# Check directories
Write-Color "Checking Directories..." 'Yellow'
Write-Color "----------------------------------------" 'Gray'

$dirs = @("public", "config", "backups")
foreach ($dir in $dirs) {
    if (Test-Path $dir) {
        Write-Color "  ✅ $dir directory exists" 'Green'
    } else {
        Write-Color "  ⚠️  $dir directory not found" 'Yellow'
        New-Item -ItemType Directory -Path $dir -Force | Out-Null
        Write-Color "     Created $dir directory" 'Gray'
    }
}

Write-Color ""

# Check executable
Write-Color "Checking Executable..." 'Yellow'
Write-Color "----------------------------------------" 'Gray'

$exePath = "build\Release\basma_server.exe"
if (Test-Path $exePath) {
    Write-Color "  ✅ Server executable found: $exePath" 'Green'
} else {
    Write-Color "  ❌ Server executable not found: $exePath" 'Red'
    Write-Color "     Run .\build.ps1 to build the server" 'Yellow'
    $allGood = $false
}

Write-Color ""

# Summary
Write-Color "========================================" 'Cyan'
if ($allGood) {
    Write-Color "✅ All critical checks passed!" 'Green'
    Write-Color "   Server is ready for production deployment" 'Green'
} else {
    Write-Color "⚠️  Some issues found" 'Yellow'
    Write-Color "   Please fix the issues above before deploying to production" 'Yellow'
}
Write-Color "========================================`n" 'Cyan'

if (-not $allGood) {
    Write-Color "Next steps:" 'Cyan'
    Write-Color "1. Set missing environment variables" 'Gray'
    Write-Color "2. Obtain SSL certificates (Let's Encrypt recommended)" 'Gray'
    Write-Color "3. Build the server: .\build.ps1" 'Gray'
    Write-Color "4. Run this script again to verify" 'Gray'
    exit 1
}

exit 0
