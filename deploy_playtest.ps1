[CmdletBinding()]
param (
    [switch]$Win,
    [switch]$Linux,
    [switch]$All,
    [switch]$SkipTests  # Package without running the automation tests first
)

# Default to running both if no specific platform switch is provided
if (-not $Win -and -not $Linux) {
    $All = $true
}

# Keep in step with "EngineAssociation" in Unreal.uproject
$EngineRoot       = "C:\Program Files\Epic Games\UE_5.9\Engine"
$UnrealEnginePath = "$EngineRoot\Build\BatchFiles\RunUAT.bat"
$ProjectPath      = "$PSScriptRoot\Unreal.uproject"

# Staging Directories
$WinStagingDir   = "$PSScriptRoot\Build\Windows"
$LinuxStagingDir = "$PSScriptRoot\Build\Linux"

# Itch Targets
$WinItchTarget   = "dennolouis/play-test-unreal:win"
$LinuxItchTarget = "dennolouis/play-test-unreal:linux"

$BuildFailed =$false

# Helper function to clear a directory safely
function Clean-StagingDir {
    param ([string]$Path)
    if (Test-Path $Path) {
        Write-Host "Cleaning staging directory: $Path..." -ForegroundColor DarkGray
        Remove-Item -Path $Path -Recurse -Force
    }
}

# -------------------------------------------------------------------
# AUTOMATION TESTS (see Docs/Testing.md)
# Shipping builds leave the tests out, so they run here on the editor
# build. Any failure stops the script before cooking or uploading.
# -------------------------------------------------------------------
if (-not $SkipTests) {
    Write-Host "`n[Tests] Running Calamity automation tests..." -ForegroundColor Cyan

    # Building the editor target fails while an editor (and Live Coding) is open.
    if (Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue) {
        Write-Host "Unreal Editor is open. Close it so the tests can build, or rerun with -SkipTests." -ForegroundColor Red
        exit 1
    }

    & "$EngineRoot\Build\BatchFiles\Build.bat" UnrealEditor Win64 Development "-Project=$ProjectPath" -WaitMutex
    if ($LASTEXITCODE -ne 0) {
        Write-Host "Editor build failed. Nothing was packaged or uploaded." -ForegroundColor Red
        exit 1
    }

    $TestLog = "$PSScriptRoot\Saved\Logs\CalamityTests.log"
    if (Test-Path $TestLog) { Remove-Item $TestLog -Force }  # never read an old run

    & "$EngineRoot\Binaries\Win64\UnrealEditor-Cmd.exe" "$ProjectPath" "-ExecCmds=Automation RunTests Calamity.;Quit" -unattended -nullrhi -nop4 -nosplash -NoSound "-log=CalamityTests.log" | Out-Null

    if (-not (Test-Path $TestLog)) {
        Write-Host "No test log was written ($TestLog). Nothing was packaged or uploaded." -ForegroundColor Red
        exit 1
    }

    $Passed   = @(Select-String -Path $TestLog -Pattern "Test Completed\. Result=\{Success\}").Count
    $Failures = @(Select-String -Path $TestLog -Pattern "Test Completed\. Result=\{Fail\}")
    $Finished = Select-String -Path $TestLog -Pattern "TEST COMPLETE\. EXIT CODE: 0" -Quiet

    if ($Failures.Count -gt 0 -or $Passed -eq 0 -or -not $Finished) {
        Write-Host "Tests failed: $Passed passed, $($Failures.Count) failed." -ForegroundColor Red
        foreach ($Failure in $Failures) {
            if ($Failure.Line -match "Path=\{([^}]*)\}") { Write-Host "  FAIL $($Matches[1])" -ForegroundColor Red }
        }
        if ($Passed -eq 0 -and $Failures.Count -eq 0) { Write-Host "  No tests ran." -ForegroundColor Red }
        Write-Host "Full log: $TestLog" -ForegroundColor DarkGray
        Write-Host "Nothing was packaged or uploaded." -ForegroundColor Red
        exit 1
    }

    Write-Host "All $Passed tests passed." -ForegroundColor Green
} else {
    Write-Host "`nSkipping automation tests (-SkipTests)." -ForegroundColor Yellow
}

# -------------------------------------------------------------------
# WINDOWS BUILD & DEPLOY
# -------------------------------------------------------------------
if ($Win -or$All) {
    Clean-StagingDir -Path $WinStagingDir

    Write-Host "`n[1/2] Packaging Windows Game..." -ForegroundColor Cyan
    & $UnrealEnginePath BuildCookRun "-project=$ProjectPath" -noP4 -platform=Win64 -clientconfig=Shipping -cook -build -stage -pak -archive "-archivedirectory=$WinStagingDir"

    if ($LASTEXITCODE -eq 0) {
        Write-Host "Uploading Windows build to Itch.io..." -ForegroundColor Green
        butler push "$WinStagingDir" $WinItchTarget
    } else {
        Write-Host "Windows Build Failed. Skipping upload." -ForegroundColor Red
        $BuildFailed = $true
    }
}

# -------------------------------------------------------------------
# LINUX BUILD & DEPLOY
# -------------------------------------------------------------------
if ($Linux -or $All) {
    Clean-StagingDir -Path $LinuxStagingDir

    Write-Host "`n[2/2] Packaging Linux Game..." -ForegroundColor Cyan
    & $UnrealEnginePath BuildCookRun "-project=$ProjectPath" -noP4 -platform=Linux -clientconfig=Shipping -cook -build -stage -pak -archive "-archivedirectory=$LinuxStagingDir"

    if ($LASTEXITCODE -eq 0) {
        Write-Host "Uploading Linux build to Itch.io..." -ForegroundColor Green
        $LinuxFolder = if (Test-Path "$LinuxStagingDir") { "$LinuxStagingDir" } else { "$LinuxStagingDir\LinuxNoEditor" }
        butler push $LinuxFolder $LinuxItchTarget
    } else {
        Write-Host "Linux Build Failed. Skipping upload." -ForegroundColor Red
        $BuildFailed =$true
    }
}

# -------------------------------------------------------------------
# SUMMARY
# -------------------------------------------------------------------
if ($BuildFailed) {
    Write-Host "`nProcess finished with errors." -ForegroundColor Yellow
} else {
    Write-Host "`nSelected targets completed successfully!" -ForegroundColor Green
}