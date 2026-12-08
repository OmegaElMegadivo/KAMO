# Input lag in two-player online matches

**Status:** fix on branch `perf/lighter-exe-and-two-player-lag` (test tag
`test/0.7.0-latency-1`), to be checked between real PCs.

## What players saw

2026-12-07, 13:04-13:23, two players over ICE (host hub, rollback): the game ran at 59.7 fps
with no freeze, but both players felt lag.

## What online.log showed

- Delay 4-6 frames for the whole match (8 after one spike), that is 67-100 ms from a press to
  the screen.
- Rollback: 0 frames in almost every 30 s window. Input margin: 2 frames on average. The other
  player's inputs arrived 2 frames before they were needed, so the delay was 2-3 frames more
  than the link required.
- The lobby measured a 10 ms ping (delay 3 at start). In the match the "ping" read 29-46 ms.

## Causes

1. `recomp-net-0005` set a floor of round trip + 2 frames under the delay, and the round trip it
   used is the rollback driver's POST out to POST back, which also counts each PC handling it once
   a frame. That gives 29 ms -> delay 4 and 34 ms -> delay 5. This floor alone held the match
   there.
2. The controller lowers only while the lowest lead keeps 2 ticks spare
   (`RB_AUTO_DELAY_LEAD_MARGIN`). That margin is meant for rooms where the host sees only its own
   arrivals. With two seats there is one link.
3. After a raise, lowers waited 30 s, and a further 30 s after any prediction-cap freeze.

## Fix

- `recomp-net-0008`, two-seat rollback rooms only: margin 0, floor 2, no round-trip floor, and a
  12 s cooldown on lowers. Rooms of 3-4 players and delay-sync keep the old rules.
- `gbarecomp-0025`:
  - online.log now calls that figure "round trip in game".
  - The F readout no longer turns poor at margin -1 in rollback.
  - The per-frame rollback save reuses its buffers. With 4 seats on one PC it went from 7.4-7.8
    to 6.0-6.7 ms a frame.
- Already optimal, no change: no vsync, input read within 1 ms of the frame, and each frame
  shown as soon as it is computed.

## Checked so far

- Two local seats settle at delay 2 (before: 5), with no rollback, no freeze and no poor second.
  Three seats still go 6 -> 5 -> 4.
- All 7 tests in `tools/kamo_test.ps1` pass.
- `tools/kamo_bench.ps1 -Peers 2..4` measures frame cost and shows the delay decisions (`rbe:
  auto delay` in `%TEMP%\kamo-bench\e0.txt`).

## To check between real PCs

Both players must use the same test build.

- Delay in the F readout settles at 2-3 on a link like the one above.
- Rollbacks per second stay low, and no freezes or stutter appear.
- If it stutters, compare a match with `input_delay = 3` in `kamo.ini`. Raising the floor or the
  margin for two seats is the first knob, in `np_auto_delay_tick` in `rnet_sched.c`.
