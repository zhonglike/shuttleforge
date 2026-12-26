# Shuttleforge editor real-machine acceptance: Windows
# (eighty-eighth cut, B group, 2026-12-26).
#
# Builds weftforge_editor_app (OUTPUT_NAME weftforge_editor)
# with Visual Studio 2022 / MSVC, Release, WF_WERROR=ON
# (wf_apply_warnings adds /W4 /WX /utf-8 + NOMINMAX on MSVC),
# WF_BUILD_EDITOR=ON, WF_ENABLE_AICL=ON, WF_SHIPPING=OFF,
# then runs it in a VISIBLE Win32 window (--win32) in the
# current interactive desktop session. Run this from a
# visible PowerShell window on the desktop, not from a
# service / session-0 / hidden task: the acceptance point
# is a human seeing and clicking the real window.
#
# NOT_VERIFIED: this script has never been run on a real
# Windows machine by its author (VM has no DISPLAY, the
# Windows node was busy with other verification). First
# real run is the acceptance itself; record its log.
# Real GPU, real clicks and real-window GUI rendering stay
# NOT_VERIFIED until CHECKLIST.md is filled on the machine.
# carrier 0/4, template 0/7, READY NONE, formal 0.
#
# Named exit codes:
#   10 cmake not on PATH
#   11 Visual Studio 2022 generator unavailable
#   12 Vulkan SDK / glslangValidator not found
#       (CMakeLists: find_package(Vulkan REQUIRED) and
#        find_program(WF_GLSLANG glslangValidator REQUIRED))
#   13 python3 not on PATH (shader embed step calls the
#       literal name "python3"; a Microsoft Store stub
#       that only opens the Store counts as missing)
#   20 cmake configure failed
#   21 cmake build failed
#   22 editor executable missing after build
#   23 editor exited non-zero (1 = EDITOR_FAIL,
#       2 = Vulkan validation errors; see apps/editor/main.cpp)
#   24 could not create log / build directory
#
# No credentials and no machine-specific paths are baked
# in: source defaults to the repository this script lives
# in (tools/editor-acceptance/../..), everything else is
# a parameter or discovered from PATH / VULKAN_SDK.

param(
  [string]$SourceDir = "",
  [string]$BuildDir = "",
  [string]$LogDir = "",
  [int]$Width = 1920,
  [int]$Height = 1080,
  # apps/editor/main.cpp pumps --frames frames then exits;
  # a large count keeps the visible window up for manual
  # acceptance. Closing the window (or the editor quit
  # action) ends the loop early and is the normal exit.
  [int]$Frames = 1000000,
  [switch]$BuildOnly,
  [switch]$HeadlessSmoke
)

$ErrorActionPreference = "Continue"

function Fail([int]$Code, [string]$Name, [string]$Detail) {
  Write-Output "EDITOR_ACCEPTANCE_FAIL code=$Code name=$Name detail=$Detail"
  exit $Code
}

if ([string]::IsNullOrEmpty($SourceDir)) {
  $SourceDir = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}
if ([string]::IsNullOrEmpty($BuildDir)) {
  $BuildDir = Join-Path $SourceDir "build-editor-acceptance-win"
}
if ([string]::IsNullOrEmpty($LogDir)) {
  $LogDir = Join-Path $BuildDir "acceptance-logs"
}
try {
  New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
} catch {
  Fail 24 "LogDirCreateFailed" $LogDir
}
$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$logFile = Join-Path $LogDir "editor-acceptance-win-$stamp.log"

function Log([string]$Line) {
  Write-Output $Line
  Add-Content -Path $logFile -Value $Line -Encoding UTF8
}

Log "EDITOR_ACCEPTANCE platform=windows source=$SourceDir build=$BuildDir"
Log "EDITOR_ACCEPTANCE config=Release generator=VisualStudio17-2022 arch=x64 WF_BUILD_EDITOR=ON WF_ENABLE_AICL=ON WF_WERROR=ON WF_SHIPPING=OFF WF_BUILD_TESTS=OFF target=weftforge_editor_app"
Log "EDITOR_ACCEPTANCE real_window=NOT_VERIFIED real_gpu=NOT_VERIFIED carrier=0/4 template=0/7 READY=NONE formal=0"

$git = Get-Command git -ErrorAction SilentlyContinue
if ($null -ne $git) {
  $rev = & git -C $SourceDir rev-parse --short HEAD 2>$null
  Log "EDITOR_ACCEPTANCE git_revision=$rev"
} else {
  Log "EDITOR_ACCEPTANCE git_revision=unknown-git-not-on-path"
}

$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if ($null -eq $cmake) { Fail 10 "CmakeNotFound" "cmake not on PATH" }
Log ("EDITOR_ACCEPTANCE " + (& cmake --version | Select-Object -First 1))

$generators = & cmake --help 2>&1 | Out-String
if ($generators -notmatch "Visual Studio 17 2022") {
  Fail 11 "Vs2022GeneratorUnavailable" "install Visual Studio 2022 with the C++ workload, or pass a checkout where cmake lists the generator"
}

$glslang = Get-Command glslangValidator -ErrorAction SilentlyContinue
if ($null -eq $glslang -and -not [string]::IsNullOrEmpty($env:VULKAN_SDK)) {
  $candidate = Join-Path $env:VULKAN_SDK "Bin\glslangValidator.exe"
  if (Test-Path $candidate) {
    $env:PATH = (Join-Path $env:VULKAN_SDK "Bin") + ";" + $env:PATH
    $glslang = Get-Command glslangValidator -ErrorAction SilentlyContinue
  }
}
if ($null -eq $glslang) {
  Fail 12 "VulkanSdkOrGlslangNotFound" "set VULKAN_SDK to an installed Vulkan SDK or put glslangValidator on PATH"
}
Log "EDITOR_ACCEPTANCE glslangValidator=$($glslang.Source)"

$python3 = Get-Command python3 -ErrorAction SilentlyContinue
if ($null -eq $python3) {
  Fail 13 "Python3NotFound" "shader embed step calls literal python3; install Python and ensure python3 (not only python) is on PATH"
}
$pythonVersion = & python3 --version 2>&1 | Select-Object -First 1
if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrEmpty($pythonVersion)) {
  Fail 13 "Python3NotRunnable" "python3 on PATH does not run (Microsoft Store stub?)"
}
Log "EDITOR_ACCEPTANCE $pythonVersion"

Log "EDITOR_ACCEPTANCE step=configure"
& cmake -S $SourceDir -B $BuildDir -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_BUILD_TYPE=Release `
  -DWF_BUILD_EDITOR=ON -DWF_ENABLE_AICL=ON -DWF_WERROR=ON `
  -DWF_SHIPPING=OFF -DWF_BUILD_TESTS=OFF 2>&1 |
  Tee-Object -FilePath $logFile -Append -Encoding UTF8
if ($LASTEXITCODE -ne 0) { Fail 20 "CmakeConfigureFailed" "see $logFile" }

Log "EDITOR_ACCEPTANCE step=build target=weftforge_editor_app config=Release"
& cmake --build $BuildDir --config Release --target weftforge_editor_app 2>&1 |
  Tee-Object -FilePath $logFile -Append -Encoding UTF8
if ($LASTEXITCODE -ne 0) { Fail 21 "CmakeBuildFailed" "see $logFile" }

# Multi-config generator: the binary lands in Release\.
$exe = Join-Path $BuildDir "Release\weftforge_editor.exe"
if (-not (Test-Path $exe)) {
  $fallback = Join-Path $BuildDir "weftforge_editor.exe"
  if (Test-Path $fallback) { $exe = $fallback }
}
if (-not (Test-Path $exe)) { Fail 22 "EditorExeMissing" $exe }
Log "EDITOR_ACCEPTANCE exe=$exe"

if ($BuildOnly) {
  Log "EDITOR_ACCEPTANCE_OK build_only=true real_window=NOT_VERIFIED log=$logFile"
  exit 0
}

if ($HeadlessSmoke) {
  # Headless smoke only: proves the binary starts and
  # presents frames without a window. This is NOT the
  # visible-window acceptance and must not be recorded
  # as real-window evidence.
  $shot = Join-Path $LogDir "editor-headless-$stamp.png"
  Log "EDITOR_ACCEPTANCE step=run mode=headless_smoke width=$Width height=$Height screenshot=$shot"
  & $exe --width $Width --height $Height --frames 6 --screenshot $shot 2>&1 |
    Tee-Object -FilePath $logFile -Append -Encoding UTF8
  $code = $LASTEXITCODE
  if ($code -ne 0) { Fail 23 "EditorRunFailed" "exit=$code see $logFile" }
  Log "EDITOR_ACCEPTANCE_OK mode=headless_smoke real_window=NOT_VERIFIED screenshot=$shot log=$logFile"
  exit 0
}

Log "EDITOR_ACCEPTANCE step=run mode=visible_win32 width=$Width height=$Height frames=$Frames"
Log "EDITOR_ACCEPTANCE close the editor window to finish; then fill CHECKLIST.md and keep this log with the screenshots"
& $exe --win32 --width $Width --height $Height --frames $Frames 2>&1 |
  Tee-Object -FilePath $logFile -Append -Encoding UTF8
$code = $LASTEXITCODE
if ($code -ne 0) { Fail 23 "EditorRunFailed" "exit=$code see $logFile" }
Log "EDITOR_ACCEPTANCE_OK mode=visible_win32 log=$logFile"
Log "EDITOR_ACCEPTANCE next=record CHECKLIST.md results (65 panels, dock drag, 29 shortcuts, layout persistence, View 14 categories, font AA/CJK, >=1920x1080 screenshots)"
exit 0
