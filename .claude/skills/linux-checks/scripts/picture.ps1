# Makes the picture of the README again on Windows: the real program at 100 %, with the example sound (RQ-DOC-002, TASK-DOC-005).
# Usage: powershell -NoProfile -File picture.ps1 [-Image <file.jpg>]. Build the `plugin` preset first. Leave the mouse and the keyboard alone
# for about 30 seconds. No MIDI port is opened, and the settings of the user are put back at the end.
param([string]$Image)
$ErrorActionPreference = 'Stop'

$root = (Resolve-Path "$PSScriptRoot/../../../..").Path
if (-not $Image) { $Image = "$root/docs/images/superjx-window.jpg" }
$program = "$root/build/plugin/src/plugin/SuperJX_artefacts/Release/Standalone/SuperJX.exe"
$sound = "$PSScriptRoot/set_example_sound.sh"  # the only list of the places
$settings = "$env:APPDATA/SuperJX/settings.json"
$kept = "$settings.picture-backup"
$jpegQuality = 92
$pause = 50

Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class Native {
    [StructLayout(LayoutKind.Sequential)] public struct Place { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)] public struct Area { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr window, out Area area);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr window, ref Place place);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern bool GetCursorPos(out Place place);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr window);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr window, IntPtr target, uint flags);
    [DllImport("user32.dll")] public static extern void mouse_event(uint flags, int x, int y, uint data, UIntPtr extra);
    [DllImport("user32.dll")] public static extern void keybd_event(byte key, byte scan, uint flags, UIntPtr extra);
}
"@

# The input goes to the window in front: stop rather than click in another program
function Assert-InFront {
    if ([Native]::GetForegroundWindow() -ne $window) { throw 'picture.ps1: SuperJX is no longer in front. Run it again without touching the computer.' }
}

function Move-Pointer([int]$x, [int]$y) {
    $place = New-Object Native+Place
    $place.X = $x; $place.Y = $y
    [void][Native]::ClientToScreen($window, [ref]$place)
    [void][Native]::SetCursorPos($place.X, $place.Y)
    Start-Sleep -Milliseconds $pause
}

function Set-Button([bool]$isDown) {
    Assert-InFront
    [Native]::mouse_event($(if ($isDown) { 2 } else { 4 }), 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds $pause
}

function Invoke-Click { Set-Button $true; Set-Button $false }

# Same commands as those of set_example_sound.sh
function Invoke-SoundCommand([string]$command, [string[]]$values) {
    Move-Pointer $values[0] $values[1]
    switch ($command) {
        'press' { Invoke-Click }
        'slide' {
            Set-Button $true
            Move-Pointer $values[0] ([math]::Floor(([int]$values[1] + [int]$values[2]) / 2))
            Move-Pointer $values[0] $values[2]
            Set-Button $false
        }
        'name' {
            Invoke-Click; Invoke-Click
            Start-Sleep -Milliseconds 300
            Assert-InFront
            [Windows.Forms.SendKeys]::SendWait('{BACKSPACE 20}' + $values[2] + '{ENTER}')
            Start-Sleep -Milliseconds 300
        }
    }
}

function Save-Window {
    $area = New-Object Native+Area
    [void][Native]::GetClientRect($window, [ref]$area)
    $bitmap = New-Object Drawing.Bitmap $area.Right, $area.Bottom
    $graphics = [Drawing.Graphics]::FromImage($bitmap)
    $target = $graphics.GetHdc()
    [void][Native]::PrintWindow($window, $target, 3)  # the client area only, drawn by the program
    $graphics.ReleaseHdc($target)
    $encoder = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
    $options = New-Object Drawing.Imaging.EncoderParameters 1
    $options.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), ([long]$jpegQuality)
    $bitmap.Save([IO.Path]::GetFullPath($Image), $encoder, $options)
    "$Image $($area.Right)x$($area.Bottom)"
}

if (-not (Test-Path $program)) { throw "picture.ps1: build the program first: cmake --build --preset plugin" }
if (Get-Process SuperJX -ErrorAction SilentlyContinue) { throw 'picture.ps1: close SuperJX first.' }
if (Test-Path $kept) { throw "picture.ps1: an earlier run was stopped. Put $kept back as settings.json first." }

[void][Native]::SetProcessDPIAware()
$pointer = New-Object Native+Place
[void][Native]::GetCursorPos([ref]$pointer)
$hadSettings = Test-Path $settings
if ($hadSettings) { Move-Item $settings $kept }
$shown = $null
try {
    $shown = Start-Process $program -PassThru
    Start-Sleep -Seconds 3
    $shown.Refresh()
    $window = $shown.MainWindowHandle
    # Windows lets a program take the front only after an input: a press of Alt is one
    [Native]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero)
    [void][Native]::SetForegroundWindow($window)
    [Native]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 300
    $upper = 0
    foreach ($line in Get-Content $sound) {
        if ($line -match '^readonly upper=(\d+)') { $upper = [int]$Matches[1] }
        elseif ($line -match '^(name|press|slide|point) (.+)$') {
            $command = $Matches[1]
            $resolved = [regex]::Replace($Matches[2], '"\$\(\((\d+) \+ upper\)\)"', { param($found) [string]([int]$found.Groups[1].Value + $upper) })
            $values = [regex]::Matches($resolved, '"([^"]*)"|(\S+)') | ForEach-Object { $_.Groups[1].Value + $_.Groups[2].Value }
            Invoke-SoundCommand $command $values
        }
    }
    Start-Sleep -Milliseconds 500
    Save-Window
}
finally {
    if ($shown -and -not $shown.HasExited) {
        [void]$shown.CloseMainWindow()
        if (-not $shown.WaitForExit(5000)) { $shown.Kill(); $shown.WaitForExit() }
    }
    if (Test-Path $settings) { Remove-Item $settings }
    if ($hadSettings) { Move-Item $kept $settings }
    [void][Native]::SetCursorPos($pointer.X, $pointer.Y)
}
