# SPDX-License-Identifier: AGPL-3.0-or-later
# Icon of a Windows program, compared with the drawing at the size of the task bar (RQ-BLD-012, DEC-BLD-012).
param([string]$File, [string]$Drawing)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$largestDifference = 12 # mean of the channels, of 255: each program reduces a picture in its own way
$found = [System.Drawing.Icon]::ExtractAssociatedIcon($File).ToBitmap()
$source = [System.Drawing.Image]::FromFile($Drawing)
$expected = New-Object System.Drawing.Bitmap $found.Width, $found.Height
$graphics = [System.Drawing.Graphics]::FromImage($expected)
$graphics.InterpolationMode = 'HighQualityBicubic'
$graphics.PixelOffsetMode = 'HighQuality'
$graphics.DrawImage($source, 0, 0, $expected.Width, $expected.Height)
$sum = 0
for ($y = 0; $y -lt $found.Height; $y++) {
    for ($x = 0; $x -lt $found.Width; $x++) {
        $one = $found.GetPixel($x, $y)
        $other = $expected.GetPixel($x, $y)
        # A transparent pixel has no colour
        foreach ($channel in 'R', 'G', 'B') { $sum += [Math]::Abs($one.$channel * $one.A - $other.$channel * $other.A) / 255 }
        $sum += [Math]::Abs($one.A - $other.A)
    }
}
$difference = $sum / (4 * $found.Width * $found.Height)
Write-Host "Icon of $($found.Width) x $($found.Height), mean difference $difference (at most $largestDifference)"
if ($difference -gt $largestDifference) { exit 1 }
