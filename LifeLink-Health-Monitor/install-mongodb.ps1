# MongoDB Installation and Setup Script
# This script installs MongoDB Community Edition for LifeLink Health Monitor

Write-Host "=== MongoDB Installation for LifeLink Health Monitor ===" -ForegroundColor Green
Write-Host "Installing MongoDB Community Edition..." -ForegroundColor Yellow

try {
    # Check if MongoDB is already installed
    $mongoPath = Get-Command mongod -ErrorAction SilentlyContinue
    if ($mongoPath) {
        Write-Host "MongoDB is already installed at: $($mongoPath.Source)" -ForegroundColor Green
        Write-Host "Starting MongoDB service..." -ForegroundColor Yellow
        
        # Start MongoDB service
        try {
            Start-Service -Name MongoDB -ErrorAction Stop
            Write-Host "MongoDB service started successfully!" -ForegroundColor Green
        } catch {
            Write-Host "Starting MongoDB manually..." -ForegroundColor Yellow
            Start-Process -FilePath "mongod" -ArgumentList "--dbpath", "C:\data\db" -WindowStyle Hidden
        }
    } else {
        Write-Host "MongoDB not found. Installing via Chocolatey..." -ForegroundColor Yellow
        
        # Check if Chocolatey is installed
        $chocoPath = Get-Command choco -ErrorAction SilentlyContinue
        if (-not $chocoPath) {
            Write-Host "Installing Chocolatey package manager..." -ForegroundColor Cyan
            Set-ExecutionPolicy Bypass -Scope Process -Force
            [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072
            iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))
            
            # Refresh environment variables
            $env:Path = [System.Environment]::GetEnvironmentVariable("Path","Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path","User")
        }
        
        # Install MongoDB
        Write-Host "Installing MongoDB Community Edition..." -ForegroundColor Yellow
        choco install mongodb -y
        
        # Create data directory
        $dataDir = "C:\data\db"
        if (-not (Test-Path $dataDir)) {
            New-Item -ItemType Directory -Path $dataDir -Force
            Write-Host "Created MongoDB data directory: $dataDir" -ForegroundColor Cyan
        }
        
        # Start MongoDB
        Write-Host "Starting MongoDB..." -ForegroundColor Yellow
        Start-Process -FilePath "mongod" -ArgumentList "--dbpath", $dataDir -WindowStyle Hidden
        
        Write-Host "MongoDB installed and started!" -ForegroundColor Green
    }
    
    # Test MongoDB connection
    Start-Sleep -Seconds 5
    Write-Host "Testing MongoDB connection..." -ForegroundColor Yellow
    
    $mongoTest = mongo --eval "db.adminCommand('ismaster')" 2>$null
    if ($LASTEXITCODE -eq 0) {
        Write-Host "MongoDB connection successful!" -ForegroundColor Green
    } else {
        Write-Host "MongoDB connection test failed. Manual setup may be required." -ForegroundColor Yellow
    }
    
} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host "Manual MongoDB installation required." -ForegroundColor Yellow
    Write-Host "Please download MongoDB from: https://www.mongodb.com/try/download/community" -ForegroundColor Cyan
}

Write-Host "`n=== MongoDB Setup Complete ===" -ForegroundColor Green
Write-Host "MongoDB should now be running on: mongodb://localhost:27017" -ForegroundColor Cyan
Write-Host "Database name for LifeLink: lifelink-health" -ForegroundColor Cyan

Write-Host "`nMongoDB installation script completed!" -ForegroundColor Green
