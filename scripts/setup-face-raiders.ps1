# One-time setup Face Raiders needs in Zakuro, run with Zakuro closed:
#   powershell -ExecutionPolicy Bypass -File scripts\setup-face-raiders.ps1
#
# - Creates the shared extra data F0000001 that a real 3DS already has. Without it
#   the game stops at boot with error 0xC8A04554.
# - Gives Face Raiders its own Zakuro settings: top screen only, 16:9 and 5x resolution.
#   It's skipped if Face Raiders already has its own settings.
# Safe to run more than once. Touches nothing from the game itself.

$ErrorActionPreference = 'Stop'
$titleId = '0004001000021D00'
$zakuroData = Join-Path $env:APPDATA 'zakuro'

if (Get-Process zakuro -ErrorAction SilentlyContinue) {
    Write-Host 'Close Zakuro first, then run this again.' -ForegroundColor Red
    exit 1
}

# shared extdata F0000001: an empty folder plus a .format file of 16 zero bytes
$shared = Join-Path $zakuroData 'user\extdata\shared'
$extdata = Join-Path $shared '00000000F0000001'
New-Item -ItemType Directory -Force $extdata | Out-Null
$format = Join-Path $shared '00000000F0000001.format'
if (-not (Test-Path $format)) {
    [IO.File]::WriteAllBytes($format, (New-Object byte[] 16))
    Write-Host 'Created shared extra data F0000001.'
} else {
    Write-Host 'Shared extra data F0000001 is already there.'
}

# Face Raiders' own settings
$settings = Join-Path $zakuroData 'settings.toml'
$section = "[per_game.$titleId]"
$text = if (Test-Path $settings) { [IO.File]::ReadAllText($settings) } else { '' }
if ($text.Contains($section)) {
    Write-Host 'Face Raiders already has its own settings, left as they are.'
} else {
    if ($text -and -not $text.EndsWith("`n")) { $text += "`n" }
    $text += "`n$section`nresolution = 5`nlayout = `"top_only`"`ntop_shape = `"wide16x9`"`n"
    [IO.File]::WriteAllText($settings, $text, (New-Object Text.UTF8Encoding $false))
    Write-Host 'Face Raiders set to: top screen only, 16:9 widescreen, 5x resolution.'
}

Write-Host 'Setup done.' -ForegroundColor Green
