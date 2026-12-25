<#
.SYNOPSIS
    Builds, cooks, and packages a standalone Windows 64-bit .exe for Grand Theft Antique (UE 5.9)
    and compresses it into a shareable .zip under unreal\Dist\.

.EXAMPLE
    .\PackageWindowsExe.ps1
    .\PackageWindowsExe.ps1 -Configuration Development
    .\PackageWindowsExe.ps1 -UEDir "C:\Program Files\Epic Games\UE_5.9"
#>
param(
    [string]$UEDir = "",
    [ValidateSet("Shipping", "Development")]
    [string]$Configuration = "Shipping",
    [switch]$SkipZip
)

$ErrorActionPreference = "Stop"

$UnrealDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$UProject = Join-Path $UnrealDir "GrandTheftAntique.uproject"
$DistRoot = Join-Path $UnrealDir "Dist"
$StageDir = Join-Path $DistRoot "Win64_$Configuration"
$ZipPath  = Join-Path $DistRoot "GrandTheftAntique-Win64-$Configuration.zip"

# Auto-detect Unreal Engine 5.9 install path if not explicitly supplied
if ([string]::IsNullOrWhiteSpace($UEDir)) {
    $Candidates = @(
        "C:\Users\$env:USERNAME\Epic Games\UE_5.9",
        "C:\Program Files\Epic Games\UE_5.9",
        "D:\Epic Games\UE_5.9"
    )
    foreach ($Path in $Candidates) {
        if (Test-Path (Join-Path $Path "Engine\Build\BatchFiles\RunUAT.bat")) {
            $UEDir = $Path
            break
        }
    }
}

$RunUAT = Join-Path $UEDir "Engine\Build\BatchFiles\RunUAT.bat"
if (-not (Test-Path $RunUAT)) {
    Write-Error "Could not locate Unreal Engine 5.9 RunUAT.bat. Pass -UEDir 'C:\Path\To\UE_5.9' and retry."
    exit 1
}

Write-Host "=== Grand Theft Antique: Packaging Standalone Win64 ($Configuration) ===" -ForegroundColor Cyan
Write-Host "Engine:   $UEDir"
Write-Host "Project:  $UProject"
Write-Host "Output:   $StageDir"
Write-Host ""

New-Item -ItemType Directory -Force -Path $StageDir | Out-Null

# Build C++ binary, cook /Engine/Maps/Entry + pinned BasicShapes, pack .pak, and stage Windows .exe
& $RunUAT BuildCookRun `
    "-project=$UProject" `
    -noP4 `
    -platform=Win64 `
    "-clientconfig=$Configuration" `
    "-serverconfig=$Configuration" `
    -cook `
    -build `
    -stage `
    -pak `
    -archive `
    "-archivedirectory=$StageDir" `
    "-map=/Engine/Maps/Entry" `
    -prereqs `
    -nodebuginfo `
    -utf8output

if ($LASTEXITCODE -ne 0) {
    Write-Error "Unreal Automation Tool (RunUAT) failed with exit code $LASTEXITCODE."
    exit $LASTEXITCODE
}

$PackagedFolder = Join-Path $StageDir "Windows"
if (-not (Test-Path $PackagedFolder)) {
    # Fallback for older/alternate archive subfolder naming
    $PackagedFolder = Join-Path $StageDir "WindowsNoEditor"
}

Write-Host ""
Write-Host "Standalone build created at: $PackagedFolder" -ForegroundColor Green

if (-not $SkipZip -and (Test-Path $PackagedFolder)) {
    if (Test-Path $ZipPath) {
        Remove-Item -Force $ZipPath
    }
    Write-Host "Compressing shareable zip archive -> $ZipPath ..." -ForegroundColor Yellow
    Compress-Archive -Path (Join-Path $PackagedFolder "*") -DestinationPath $ZipPath -CompressionLevel Optimal
    $SizeMB = [math]::Round((Get-Item $ZipPath).Length / 1MB, 1)
    Write-Host "Done! Ready to upload/share: $ZipPath ($SizeMB MB)" -ForegroundColor Green
}
