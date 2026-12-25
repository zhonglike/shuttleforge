# WEFTFORGE Win32 visible-window screenshot capture (A6 evidence).
# Finds the acceptance window by title, captures its on-screen
# rectangle from the interactive desktop, and saves a PNG.
# Run inside the interactive (RDP) session while
# weftforge_win32_acceptance prints READY_FOR_SCREENSHOT.
param(
  [string]$Title = "WEFTFORGE Win32 Acceptance",
  [string]$OutPath = "win32_visible_window.png",
  [int]$TimeoutSeconds = 120
)

Add-Type -AssemblyName System.Drawing

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class WfCapture {
  [DllImport("user32.dll")] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
}
"@

$deadline = (Get-Date).AddSeconds($TimeoutSeconds)
$hwnd = [IntPtr]::Zero
while ((Get-Date) -lt $deadline) {
  $hwnd = [WfCapture]::FindWindow($null, $Title)
  if ($hwnd -ne [IntPtr]::Zero -and [WfCapture]::IsWindowVisible($hwnd)) { break }
  Start-Sleep -Milliseconds 500
}
if ($hwnd -eq [IntPtr]::Zero) {
  Write-Output "CAPTURE_FAIL window not found: $Title"
  exit 1
}

[void][WfCapture]::SetForegroundWindow($hwnd)
Start-Sleep -Milliseconds 800

$rect = New-Object WfCapture+RECT
if (-not [WfCapture]::GetWindowRect($hwnd, [ref]$rect)) {
  Write-Output "CAPTURE_FAIL GetWindowRect failed"
  exit 1
}
$width = $rect.Right - $rect.Left
$height = $rect.Bottom - $rect.Top
Write-Output "WINDOW_RECT left=$($rect.Left) top=$($rect.Top) right=$($rect.Right) bottom=$($rect.Bottom) size=${width}x${height}"

$bitmap = New-Object System.Drawing.Bitmap($width, $height)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.CopyFromScreen($rect.Left, $rect.Top, 0, 0, $bitmap.Size)
$bitmap.Save($OutPath, [System.Drawing.Imaging.ImageFormat]::Png)
$graphics.Dispose()
$bitmap.Dispose()
Write-Output "CAPTURE_OK $OutPath"
