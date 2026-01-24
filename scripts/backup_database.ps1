<#
.SYNOPSIS
    Backup MongoDB database for Basma Center Booking Platform
    
.DESCRIPTION
    Creates a timestamped backup of the MongoDB database and optionally
    uploads to cloud storage or copies to backup location.
    
.PARAMETER DatabaseName
    Name of the database to backup (default: basma_center)
    
.PARAMETER BackupPath
    Path where backups will be stored (default: ./backups)
    
.PARAMETER RetentionDays
    Number of days to keep backups (default: 30)
#>

param(
    [string]$DatabaseName = "basma_center",
    [string]$BackupPath = "./backups",
    [int]$RetentionDays = 30
)

$ErrorActionPreference = 'Stop'

function Write-Color {
    param($Text, $Color = 'White')
    Write-Host $Text -ForegroundColor $Color
}

# Check if mongodump is available
$mongodump = Get-Command mongodump -ErrorAction SilentlyContinue
if (-not $mongodump) {
    Write-Color "Error: mongodump not found. Please install MongoDB Database Tools." 'Red'
    Write-Color "Download from: https://www.mongodb.com/try/download/database-tools" 'Yellow'
    exit 1
}

# Create backup directory if it doesn't exist
if (-not (Test-Path $BackupPath)) {
    New-Item -ItemType Directory -Path $BackupPath -Force | Out-Null
    Write-Color "Created backup directory: $BackupPath" 'Green'
}

# Generate backup filename with timestamp
$timestamp = Get-Date -Format "yyyyMMdd_HHmmss"
$backupDir = Join-Path $BackupPath "$DatabaseName_$timestamp"
$backupArchive = "$backupDir.zip"

Write-Color "Starting database backup..." 'Cyan'
Write-Color "Database: $DatabaseName" 'Gray'
Write-Color "Backup location: $backupDir" 'Gray'

try {
    # Create backup
    mongodump --db $DatabaseName --out $backupDir
    
    if ($LASTEXITCODE -ne 0) {
        throw "mongodump failed with exit code $LASTEXITCODE"
    }
    
    # Compress backup
    Write-Color "Compressing backup..." 'Cyan'
    Compress-Archive -Path $backupDir -DestinationPath $backupArchive -Force
    
    # Remove uncompressed directory
    Remove-Item -Path $backupDir -Recurse -Force
    
    $backupSize = (Get-Item $backupArchive).Length / 1MB
    Write-Color "Backup completed successfully!" 'Green'
    Write-Color "Backup file: $backupArchive" 'Gray'
    Write-Color "Backup size: $([math]::Round($backupSize, 2)) MB" 'Gray'
    
    # Clean up old backups
    Write-Color "Cleaning up old backups (older than $RetentionDays days)..." 'Cyan'
    $cutoffDate = (Get-Date).AddDays(-$RetentionDays)
    $oldBackups = Get-ChildItem -Path $BackupPath -Filter "*.zip" | Where-Object { $_.LastWriteTime -lt $cutoffDate }
    
    if ($oldBackups.Count -gt 0) {
        $oldBackups | ForEach-Object {
            Write-Color "Removing old backup: $($_.Name)" 'Yellow'
            Remove-Item $_.FullName -Force
        }
        Write-Color "Removed $($oldBackups.Count) old backup(s)" 'Green'
    } else {
        Write-Color "No old backups to remove" 'Gray'
    }
    
    Write-Color "`nBackup process completed!" 'Green'
    
} catch {
    Write-Color "Error during backup: $_" 'Red'
    exit 1
}
