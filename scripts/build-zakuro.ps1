# Builds Zakuro with this repo's Face Raiders patch.
# Downloads fearkov/zakuro at the version the patch was made for, applies
# zakuro-patch\face-raiders.patch and builds it. Run from the repo folder:
#   powershell -ExecutionPolicy Bypass -File scripts\build-zakuro.ps1
# The result is zakuro\target\release\zakuro.exe. No game files are involved.

# not 'Stop': Windows PowerShell treats any message git prints as a failure. exit codes are checked instead
$ErrorActionPreference = 'Continue'
$tag = 'v0.2.33'
$repo = Split-Path -Parent $PSScriptRoot
$patch = Join-Path $repo 'zakuro-patch\face-raiders.patch'
$zakuro = Join-Path $repo 'zakuro'

foreach ($tool in 'git', 'cargo') {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        Write-Host "MISSING: $tool. Install it first (GUIDE.md, Phase 1)." -ForegroundColor Red
        exit 1
    }
}

if (-not (Test-Path $zakuro)) {
    Write-Host "Downloading Zakuro $tag..."
    # kept w/ the line endings the patch was made against, whatever Git's set to convert
    git -c core.autocrlf=false clone --depth 1 --branch $tag https://github.com/fearkov/zakuro.git $zakuro
    if ($LASTEXITCODE -ne 0) { exit 1 }
}

Push-Location $zakuro
try {
    cmd /c "git apply --reverse --check `"$patch`" 2>nul"
    if ($LASTEXITCODE -eq 0) {
        Write-Host 'The Face Raiders patch is already applied.'
    } else {
        git apply --check $patch
        if ($LASTEXITCODE -ne 0) {
            Write-Host "The patch doesn't apply. Delete the zakuro folder and run this again." -ForegroundColor Red
            exit 1
        }
        git apply $patch
        Write-Host 'Applied the Face Raiders patch.'
    }

    Write-Host 'Building (the first time takes several minutes)...'
    cargo build --release -p zakuro
    if ($LASTEXITCODE -ne 0) { exit 1 }
} finally {
    Pop-Location
}

Write-Host ''
Write-Host "Done: $zakuro\target\release\zakuro.exe" -ForegroundColor Green
