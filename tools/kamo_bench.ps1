# Speed check: runs KAMO without a window or sound, uncapped, for a fixed number of frames, and
# prints how many frames per second this PC manages. Compare two builds on the same PC.
#   tools/kamo_bench.ps1 [-BuildDir build-recomp] [-Frames 20000] [-Runs 3] [-Exe KAMO.exe]
# The save goes to a temporary file, so a player's own save is never touched.
param([string]$BuildDir = "build-recomp", [int]$Frames = 20000, [int]$Runs = 3, [string]$Exe = "KAMO.exe")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $root "$BuildDir\$Exe"
if (-not (Test-Path $exe)) { throw "No $Exe in $BuildDir" }
$rom = (Get-Content (Join-Path $root "local\rom.ini") | Where-Object { $_ -match '^\s*path\s*=' } |
        Select-Object -First 1) -replace '^\s*path\s*=\s*', ''
if (-not (Test-Path $rom)) { throw "ROM not found; see local/rom.ini" }
$tmp = Join-Path ([IO.Path]::GetTempPath()) "kamo-bench"
New-Item -ItemType Directory -Force $tmp | Out-Null
$env:SDL_AUDIODRIVER = "dummy"
$results = @()
for ($i = 1; $i -le $Runs; $i++) {
    Remove-Item "$tmp\*" -Recurse -Force -ErrorAction SilentlyContinue
    $runArgs = @("--no-menu", "--no-window", "--uncapped", "--frames", "$Frames", "--rom", "`"$rom`"",
              "--save-path", "`"$tmp\bench.sav`"", "--state-dir", "`"$tmp\states`"")
    $t = [Diagnostics.Stopwatch]::StartNew()
    $p = Start-Process $exe -ArgumentList $runArgs -WorkingDirectory $tmp -NoNewWindow -PassThru -Wait `
        -RedirectStandardOutput "$tmp\out.txt" -RedirectStandardError "$tmp\err.txt"
    $t.Stop()
    # The runtime's own count (guest_fps) leaves out start-up; fall back to wall time.
    $line = Select-String -Path "$tmp\out.txt", "$tmp\err.txt" -Pattern 'guest_fps=([0-9.]+)' | Select-Object -First 1
    $fps = if ($line) { [math]::Round([double]$line.Matches[0].Groups[1].Value, 1) }
           else { [math]::Round($Frames / $t.Elapsed.TotalSeconds, 1) }
    "run $i : exit $($p.ExitCode), $([math]::Round($t.Elapsed.TotalSeconds, 2)) s, $fps fps"
    $results += $fps
}
$sorted = $results | Sort-Object
"median: $($sorted[[int][math]::Floor($sorted.Count / 2)]) fps ($Frames frames, $BuildDir\$Exe)"
