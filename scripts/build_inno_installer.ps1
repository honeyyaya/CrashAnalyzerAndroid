param(
    [string]$InnoCompiler = "",
    [string]$StageScript = ".\scripts\stage_for_inno.ps1",
    [switch]$SkipStage
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$issPath = Join-Path $repoRoot "installer\CrashAnalyzerAndroid.iss"
$stagePath = Join-Path $repoRoot "dist\stage\CrashAnalyzerAndroid"

function Assert-PathExists {
    param(
        [string]$PathToCheck,
        [string]$Message
    )

    if (-not (Test-Path -LiteralPath $PathToCheck)) {
        throw $Message
    }
}

function Resolve-InnoCompiler {
    param(
        [string]$ConfiguredPath
    )

    if ($ConfiguredPath -and (Test-Path -LiteralPath $ConfiguredPath)) {
        return $ConfiguredPath
    }

    $candidates = @(
        "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
        "C:\Program Files\Inno Setup 6\ISCC.exe"
    )

    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }

    throw "ISCC.exe not found. Install Inno Setup 6 or pass -InnoCompiler."
}

if (-not $SkipStage) {
    Assert-PathExists (Join-Path $repoRoot $StageScript.TrimStart(".\")) "Stage script not found: $StageScript"
    Write-Host "==> Build stage directory"
    & powershell -ExecutionPolicy Bypass -File (Join-Path $repoRoot $StageScript.TrimStart(".\"))
    if ($LASTEXITCODE -ne 0) {
        throw "Stage build failed."
    }
}

Assert-PathExists $issPath "Inno script not found: $issPath"
Assert-PathExists $stagePath "Stage directory not found: $stagePath"

$compilerPath = Resolve-InnoCompiler $InnoCompiler

Write-Host "==> Compile installer with Inno Setup"
& $compilerPath $issPath
if ($LASTEXITCODE -ne 0) {
    throw "Inno Setup compile failed."
}

Write-Host "==> Installer ready"
Write-Host "Output: $(Join-Path $repoRoot 'dist\installer')"
