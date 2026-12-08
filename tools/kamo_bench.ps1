# Speed check: runs KAMO without a window or sound, uncapped, for a fixed number of frames, and
# prints how many frames per second this PC manages. Compare two builds on the same PC.
#   tools/kamo_bench.ps1 [-BuildDir build-recomp] [-Frames 20000] [-Runs 3] [-Exe KAMO.exe]
# -Peers 2..4 instead plays a local online match of that many seats (each a KAMO on this PC, on
# localhost, no window or sound; -Mode rollback or delay-sync) and prints what a frame costs each
# PC (the "sim" figure of online.log's net line), the number that decides 60 fps online.
# The save goes to a temporary file, so a player's own save is never touched.
param([string]$BuildDir = "build-recomp", [int]$Frames = 20000, [int]$Runs = 3, [string]$Exe = "KAMO.exe",
      [int]$Peers = 0, [ValidateSet("rollback", "delay-sync")][string]$Mode = "rollback")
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
if ($Peers -ge 2) {
    $env:SDL_VIDEODRIVER = "dummy"
    if ($Frames -eq 20000) { $Frames = 3700 }
    $results = @()
    for ($i = 1; $i -le $Runs; $i++) {
        Remove-Item "$tmp\*" -Recurse -Force -ErrorAction SilentlyContinue
        $session = Get-Random -Minimum 1000 -Maximum 99999
        $ps = foreach ($seat in 0..($Peers - 1)) {
            $a = @("--rom", "`"$rom`"", "--frames", "$Frames", "--netplay-players", "$Peers",
                   "--netplay-seat", "$seat", "--netplay-session", "$session", "--netplay-$Mode",
                   "--netplay-bind", "127.0.0.1:$(7945 + $seat)",
                   "--netplay-checkpoint", "`"$tmp\p$seat.paired`"")
            if ($seat -gt 0) { $a += @("--netplay-peer", "127.0.0.1:7945") }
            Start-Process $exe -ArgumentList $a -PassThru -WorkingDirectory $tmp `
                -RedirectStandardError "$tmp\e$seat.txt" -RedirectStandardOutput "$tmp\o$seat.txt"
        }
        $ps | Wait-Process -Timeout 300 -ErrorAction SilentlyContinue
        $ps | Where-Object { -not $_.HasExited } | ForEach-Object { $_.Kill() }
        # The last 30-second net line of each seat (the first one covers the start-up).
        $sims = foreach ($seat in 0..($Peers - 1)) {
            Select-String -Path "$tmp\e$seat.txt" -Pattern 'net last 30s:.*sim avg ([0-9.]+)' |
                Select-Object -Last 1 | ForEach-Object { [double]$_.Matches[0].Groups[1].Value } }
        if (-not $sims) { "run $i : no net line (see $tmp)"; continue }
        $avg = [math]::Round(($sims | Measure-Object -Average).Average, 2)
        "run $i : $Peers seats, $Mode, sim avg per seat $($sims -join ' / ') ms -> $avg ms"
        $results += $avg
    }
    $sorted = $results | Sort-Object
    "median: $($sorted[[int][math]::Floor($sorted.Count / 2)]) ms a frame ($Peers seats, $Mode, $exe)"
    exit 0
}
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
"median: $($sorted[[int][math]::Floor($sorted.Count / 2)]) fps ($Frames frames, $exe)"
