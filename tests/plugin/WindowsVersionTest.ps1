# SPDX-License-Identifier: AGPL-3.0-or-later
# Version fields of a Windows file (RQ-BLD-010, DEC-BLD-009).
param([string]$File, [string]$Numeric, [string]$Full)
$ErrorActionPreference = 'Stop'
$info = (Get-Item -LiteralPath $File).VersionInfo
$fixed = '{0}.{1}.{2}.{3}' -f $info.FileMajorPart, $info.FileMinorPart, $info.FileBuildPart, $info.FilePrivatePart
Write-Host "File version '$($info.FileVersion)' ($fixed), product version '$($info.ProductVersion)'"
Write-Host "Expected     '$Numeric' and '$Full'"
if ($info.FileVersion -ne $Numeric -or $fixed -ne $Numeric -or $info.ProductVersion -ne $Full) { exit 1 }
