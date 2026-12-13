<#
.SYNOPSIS
    Download (optional) and upload S3 Matrix firmware (.bin) over Wi-Fi OTA.

.EXAMPLE
    # Upload a local .bin to the matrix connected to the FSM AP (192.168.4.254):
    .\ota_upload.ps1 -BinPath .\build\matrix.bin

.EXAMPLE
    # Download a .bin from a URL when online, cache it locally, then upload to matrix AP (192.168.4.1):
    .\ota_upload.ps1 -Url "https://github.com/coachandrew/newesp32regmatrixdisplay/releases/latest/download/matrix.bin" -DeviceIp 192.168.4.1
#>
param(
    [string]$DeviceIp = "192.168.4.254",
    [string]$BinPath = "",
    [string]$Url = ""
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$cacheDir = Join-Path $scriptDir "firmware_cache"

if (-not [string]::IsNullOrWhiteSpace($Url)) {
    New-Item -ItemType Directory -Path $cacheDir -Force | Out-Null
    $fileName = [System.IO.Path]::GetFileName(($Url -split '\?')[0])
    if ([string]::IsNullOrWhiteSpace($fileName) -or -not $fileName.EndsWith(".bin")) {
        $fileName = "matrix_latest.bin"
    }
    $BinPath = Join-Path $cacheDir $fileName
    Write-Host "Downloading firmware from $Url ..." -ForegroundColor Cyan
    Invoke-WebRequest -Uri $Url -OutFile $BinPath -UseBasicParsing
    Write-Host "Saved to $BinPath ($([math]::Round((Get-Item $BinPath).Length / 1KB, 1)) KB)" -ForegroundColor Green
}

if ([string]::IsNullOrWhiteSpace($BinPath)) {
    $cached = Get-ChildItem -Path $cacheDir -Filter "*.bin" -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if ($null -eq $cached) {
        throw "No -BinPath or -Url provided, and no cached .bin found in $cacheDir."
    }
    $BinPath = $cached.FullName
    Write-Host "Using cached firmware: $BinPath" -ForegroundColor Yellow
}

if (-not (Test-Path $BinPath)) {
    throw "Firmware file not found: $BinPath"
}

$targetUrl = "http://$DeviceIp/update"
Write-Host "Checking device at $targetUrl ..." -ForegroundColor Cyan
try {
    $probe = Invoke-WebRequest -Uri $targetUrl -TimeoutSec 5 -UseBasicParsing
    if ($probe.StatusCode -ne 200) {
        throw "Unexpected HTTP status $($probe.StatusCode) from $targetUrl"
    }
} catch {
    throw "Cannot reach $targetUrl. Make sure you are connected to the Matrix or FSM Wi-Fi. Details: $($_.Exception.Message)"
}

Write-Host "Uploading $BinPath to $targetUrl ..." -ForegroundColor Cyan
$response = & curl.exe --fail-with-body -sS -X POST -F "firmware=@$BinPath" $targetUrl
if ($LASTEXITCODE -ne 0) {
    throw "OTA upload failed (exit $LASTEXITCODE): $response"
}

Write-Host "Device response: $response" -ForegroundColor Green
Write-Host "Waiting for matrix to reboot..." -ForegroundColor Cyan
Start-Sleep -Seconds 4
try {
    $after = Invoke-WebRequest -Uri $targetUrl -TimeoutSec 8 -UseBasicParsing
    if ($after.StatusCode -eq 200) {
        Write-Host "Matrix is back online and ready." -ForegroundColor Green
    }
} catch {
    Write-Host "Upload succeeded; device may still be reconnecting to Wi-Fi." -ForegroundColor Yellow
}
