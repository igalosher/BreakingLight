# M5Stack Matrix Upload Setup Checker
Write-Host "=== M5Stack Matrix Upload Setup Checker ===" -ForegroundColor Cyan
Write-Host ""

# Check for COM ports
Write-Host "Checking for connected devices..." -ForegroundColor Yellow
$ports = Get-WmiObject Win32_SerialPort | Select-Object DeviceID, Description
if ($ports) {
    Write-Host "✓ Found COM ports:" -ForegroundColor Green
    $ports | Format-Table -AutoSize
} else {
    Write-Host "✗ No COM ports found. Please connect your M5Stack device via USB." -ForegroundColor Red
}

Write-Host ""

# Check for Arduino IDE
Write-Host "Checking for Arduino IDE..." -ForegroundColor Yellow
$arduinoPaths = @(
    "C:\Program Files\Arduino",
    "C:\Program Files (x86)\Arduino",
    "$env:LOCALAPPDATA\Arduino",
    "$env:ProgramFiles\Arduino"
)

$arduinoFound = $false
foreach ($path in $arduinoPaths) {
    if (Test-Path $path) {
        Write-Host "✓ Arduino IDE found at: $path" -ForegroundColor Green
        $arduinoFound = $true
        break
    }
}

if (-not $arduinoFound) {
    Write-Host "✗ Arduino IDE not found." -ForegroundColor Red
    Write-Host "  Download from: https://www.arduino.cc/en/software" -ForegroundColor Yellow
}

Write-Host ""

# Check for PlatformIO
Write-Host "Checking for PlatformIO..." -ForegroundColor Yellow
if (Test-Path "$env:USERPROFILE\.platformio") {
    Write-Host "✓ PlatformIO directory found" -ForegroundColor Green
} else {
    Write-Host "✗ PlatformIO not found" -ForegroundColor Red
}

# Check for VS Code (which may have PlatformIO extension)
$vscode = Get-Command code -ErrorAction SilentlyContinue
if ($vscode) {
    Write-Host "✓ VS Code found (may have PlatformIO extension)" -ForegroundColor Green
} else {
    Write-Host "✗ VS Code not found" -ForegroundColor Red
}

Write-Host ""
Write-Host "=== Next Steps ===" -ForegroundColor Cyan
Write-Host "1. Connect your M5Stack ATOM Matrix via USB-C cable"
Write-Host "2. Install Arduino IDE or use PlatformIO"
Write-Host "3. Follow the UPLOAD_GUIDE.md for detailed instructions"
Write-Host ""
Write-Host "Project files are ready in: $PWD" -ForegroundColor Green


