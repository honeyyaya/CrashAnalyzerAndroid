param(
    [string]$QtRoot = "D:\Qt\6.8.3\mingw_64",
    [string]$MingwBin = "D:\Qt\Tools\mingw1310_64\bin",
    [string]$NinjaExe = "D:\Qt\Tools\Ninja\ninja.exe",
    [string]$BuildDir = "build-stage",
    [string]$StageDir = "dist\stage\CrashAnalyzerAndroid"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$qtDeploy = Join-Path $QtRoot "bin\windeployqt.exe"
$compiler = Join-Path $MingwBin "g++.exe"
$toolSource = Join-Path $repoRoot "external-tools"
$buildPath = Join-Path $repoRoot $BuildDir
$stagePath = Join-Path $repoRoot $StageDir
$qmlDir = Join-Path $repoRoot "qml"

function Convert-CMakePath {
    param(
        [string]$PathValue
    )

    return ($PathValue -replace "\\", "/")
}

function Assert-PathExists {
    param(
        [string]$PathToCheck,
        [string]$Message
    )

    if (-not (Test-Path -LiteralPath $PathToCheck)) {
        throw $Message
    }
}

function Invoke-Native {
    param(
        [string]$FilePath,
        [string[]]$Arguments,
        [string]$FailureMessage
    )

    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw $FailureMessage
    }
}

Assert-PathExists $qtDeploy "windeployqt.exe not found: $qtDeploy"
Assert-PathExists $compiler "g++.exe not found: $compiler"
Assert-PathExists $NinjaExe "ninja.exe not found: $NinjaExe"
Assert-PathExists $toolSource "external-tools not found: $toolSource"

$toolChecks = @(
    (Join-Path $toolSource "dump_syms.exe"),
    (Join-Path $toolSource "minidump_stackwalk.exe")
)

foreach ($toolPath in $toolChecks) {
    Assert-PathExists $toolPath "Required external tool not found: $toolPath"
}

Write-Host "==> Configure release build for stage"
$env:PATH = "$MingwBin;$([System.IO.Path]::GetDirectoryName($NinjaExe));$env:PATH"

if (Test-Path -LiteralPath $buildPath) {
    Remove-Item -LiteralPath $buildPath -Recurse -Force
}

$cmakeRepoRoot = Convert-CMakePath $repoRoot
$cmakeBuildPath = Convert-CMakePath $buildPath
$cmakeQtRoot = Convert-CMakePath $QtRoot
$cmakeNinjaExe = Convert-CMakePath $NinjaExe
$cmakeCompiler = Convert-CMakePath $compiler

$cmakeConfigureArgs = @(
    "-S", $cmakeRepoRoot,
    "-B", $cmakeBuildPath,
    "-G", "Ninja",
    "-DCMAKE_BUILD_TYPE=Release",
    "-DCMAKE_PREFIX_PATH=$cmakeQtRoot",
    "-DCMAKE_MAKE_PROGRAM=$cmakeNinjaExe",
    "-DCMAKE_CXX_COMPILER=$cmakeCompiler"
)
Invoke-Native -FilePath "cmake" -Arguments $cmakeConfigureArgs -FailureMessage "CMake configure failed."

Write-Host "==> Build release executable"
$cmakeBuildArgs = @("--build", $cmakeBuildPath)
Invoke-Native -FilePath "cmake" -Arguments $cmakeBuildArgs -FailureMessage "CMake build failed."

$builtExe = Join-Path $buildPath "CrashAnalyzerAndroid.exe"
Assert-PathExists $builtExe "Built executable not found: $builtExe"

Write-Host "==> Prepare stage directory"
if (Test-Path -LiteralPath $stagePath) {
    Remove-Item -LiteralPath $stagePath -Recurse -Force
}

New-Item -ItemType Directory -Path $stagePath -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $stagePath "symbols") -Force | Out-Null

$stagedExe = Join-Path $stagePath "CrashAnalyzerAndroid.exe"
Copy-Item -LiteralPath $builtExe -Destination $stagedExe -Force

Write-Host "==> Deploy Qt runtime"
$deployArgs = @(
    "--qmldir", $qmlDir,
    "--compiler-runtime",
    "--dir", $stagePath,
    $stagedExe
)
Invoke-Native -FilePath $qtDeploy -Arguments $deployArgs -FailureMessage "windeployqt failed."

Write-Host "==> Copy external analysis tools"
Copy-Item -LiteralPath $toolSource -Destination (Join-Path $stagePath "external-tools") -Recurse -Force

Write-Host "==> Remove optional debug tooling"
Remove-Item -LiteralPath (Join-Path $stagePath "qmltooling") -Recurse -Force -ErrorAction SilentlyContinue

Write-Host "==> Stage ready"
Write-Host "Output: $stagePath"
