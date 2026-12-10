# check-setup.ps1: checks that the tools from GUIDE.md Phase 1 are installed.
# Run from the repo folder:
#   powershell -ExecutionPolicy Bypass -File scripts\check-setup.ps1
# It only looks. It doesn't install or change anything.

$tools = @(
    @{ Name = "git";   Why = "downloads code (Phase 1.2)" },
    @{ Name = "cargo"; Why = "Rust build tool, from Rustup (Phase 1.2)" },
    @{ Name = "gcc";   Why = "C compiler, from MSYS2 + PATH step (Phase 1.3-1.4)" },
    @{ Name = "cmake"; Why = "builds our stubs (Phase 1.3)" },
    @{ Name = "ninja"; Why = "builds our stubs (Phase 1.3)" }
)

$missing = 0
foreach ($t in $tools) {
    $cmd = Get-Command $t.Name -ErrorAction SilentlyContinue
    if ($cmd) {
        Write-Host ("OK       {0,-6} {1}" -f $t.Name, $cmd.Source) -ForegroundColor Green
    } else {
        Write-Host ("MISSING  {0,-6} -> {1}" -f $t.Name, $t.Why) -ForegroundColor Red
        $missing++
    }
}

$dumps = Get-ChildItem -Path "dumps" -File -ErrorAction SilentlyContinue |
         Where-Object { $_.Extension -in ".3ds", ".cci", ".cxi", ".cia" }
if ($dumps) {
    Write-Host ("OK       dump   {0}" -f $dumps[0].Name) -ForegroundColor Green
} else {
    Write-Host "NOTE     no game dump in dumps\ yet (Phase 3)" -ForegroundColor Yellow
}

if ($missing -eq 0) { Write-Host "`nAll tools found. You're ready for Phase 2+." }
else { Write-Host "`n$missing tool(s) missing. Open a NEW terminal after installing, then run this again." }
