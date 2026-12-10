# Roadmap

KAMO runs Kirby & The Amazing Mirror as a static recompilation on GBARecomp. The interpreter-based
runtime used up to 0.1.x was retired in 0.2.x.

## 1. The game on PC

- [x] Game recompiled to C++ from the player's own ROM; nothing generated is committed
- [x] No BIOS needed: BIOS calls serviced natively, in single player and online
- [x] Cold boot to gameplay through recompiled code
- [x] KAMO's own menu: ROM setup, Play alone / online, options, keyboard keys
- [x] Back to the main menu from the game
- [x] Pixel-art main menu, and the same look on every menu screen (0.4.0)
- [x] Stretch the picture to fill a 16:9 screen (Options > Display and sound): the window opens
  16:9 at the chosen size, switches shape when stretch is turned on or off from the game menu, and
  exclusive full screen keeps the desktop resolution instead of switching the monitor to 720x480
  (checked on a 1920x1080 screen; Recomp report)
- [ ] True widescreen (beta, single player; Options > Picture > Picture, which also
  holds Original and Stretched): a 16:9 view whose
  margins show the room's own tiles, at four distances from 284x160 to 384x216 (farther
  shows more of the room on every side, with smaller pixels; 320x180 and 384x216 scale to
  1080p and 1440p exactly). The tiles are read from the room tilemaps the game keeps in memory, and
  checked every frame against the screen. At a room's edge (any side) the picture slides
  instead of showing past it; menus, maps, cutscenes and rooms narrower than the view get black bars. Enemies and
  items in the margins are drawn too, and spawn outside the view rather than in it (the game's
  sprite limits and object spawn/despawn windows grow with the view); background layers are
  stretched over the view instead of repeated.
  The HUD stays put at the screen's edges: the phone top left, the ability, lives and health
  bottom left, the area name bottom right; the other Kirbys' icons and offscreen markers too. The in-game menu (F1 / R3) changes it too, while playing.
  Checked in the hub and the title demo levels. Still to do:
  a real playthrough, and an online view policy (#31)
- [ ] (#37) Image filters in Options: sharp pixels, smooth, HQ2x/HQ3x/HQ4x (built; not yet checked in
  the game)
- [ ] (#37) Graphics card choice in Options > Display > Advanced (dedicated by default on laptops with
  two, integrated, or none); to be checked on a laptop with two
- [x] Game menu (F1, Esc, a stick click) in KAMO's look and language, with the Display and sound
  options (kept for the next game) and the list of shortcuts (0.5.0)
- [x] Options and the game menu offer the same settings, in the same groups (Display, Picture,
  Sound): full screen mode, FPS, screen colors (vivid, GBA, GBA SP), scanlines and enhanced
  audio are in both and kept for the next game; the game menu's separate Audio switch is gone
  (volume 0 mutes)
- [x] Every menu works with a gamepad or the keyboard (B / Esc goes back), and stays centred on a
  big or full-screen window (0.5.0)
- [ ] (#37) Keyboard A = Z, B = X by default; the left stick moves; keyboard and gamepad buttons change
  from the game menu (F1 > Keyboard / Gamepad) and apply at once (0.6.3, to be checked)
- [ ] (#37) Full gamepad support in KAMO's menu (Recomp reports): gamepad buttons change from
  Options > Controls too; every text field (names, room address, passwords, chat) opens an
  on-screen keyboard when reached with a gamepad; a `gamecontrollerdb.txt` next to KAMO.exe adds
  mappings for unusual controllers. Built and checked with the keyboard standing in for a gamepad;
  still to be checked with a real gamepad
- [x] The three multiplayer sub-games with four consoles (test `subgames`)
- [ ] Coverage of the whole game, including bosses (#10)
- [ ] Full single-player playthrough without issues (#10)

## 2. Online co-op

- [x] Whole-session netplay: every PC runs all consoles, only input crosses the network
- [x] Rollback for two players, delay-sync for three or four
- [x] Online lobby: public and private rooms, up to four players, UDP relay
- [x] Two players between real PCs over the internet
- [x] Shared match saves, and continuing the newest one (`--continue-online`)
- [x] Four players between real PCs (over ICE, with no port to open; tested, #6)
- [x] Continue a match from the room
- [x] Room chat, host crown, and a connection line in the room (0.4.0)
- [x] Connection readout in the game (F) and an online log with 30 s summaries (0.4.0)
- [x] Starting input delay sized for the host relay; a fixed delay is respected (0.4.0)
- [x] Each player's Kirby colour, seen by everyone
- [ ] (#36) Small names under the Kirbys, so they stay put when a Kirby puffs up (beta: off by
  default, Options > Your Kirby)
- [ ] The same colour for your Kirby when playing alone (#36)
- [x] Gamepad menu on a stick click (L3 / R3) or Guide, not Start + Select, which Kirby uses
  (Select drops the copy ability, Start pauses every player) (0.6.1)
- [x] Host relay over ICE: no port to open or UPnP on any PC (0.6.0; not yet tested between
  real PCs)
- [ ] TURN or the server relay for networks that block direct ICE links (#30)
- [x] Fixes from a real three-PC match: a silent player ends the match after 20 s with a banner,
  rooms of 3+ start only once everyone reaches the host, delay capped (start 7, 10 for 3+),
  online.log and crash.log say what failed (0.5.1)
- [x] Online menu (F1, Esc, a stick click) like the one alone, with Save and leave; Esc never
  leaves a match (0.5.1)
- [x] No console window next to the game on Windows (0.5.2)
- [ ] (#37) Write online progress back to each player's single-player save (on by default, Options >
  Online; the host's save checked in a 2-window match, a guest's progress not yet)
- [x] LAN / Direct IP rooms of 2-4 players from the menu, no sign-in: played between real PCs
  over Radmin VPN with 2 and 3 players (0.6.2)
- [x] Join a listed LAN room at the address its announce came from (Radmin VPN) (0.6.3)
- [ ] (#37) Raise the delay when many small waits slow the match (48-51 fps at delay 3), and a clear
  "Play on LAN / Direct IP" button on the Discord sign-in screen (0.6.4, to be checked)
- [ ] (#37) Even input margins between players: delay never under the link, ahead seat paced (0.6.3,
  to be checked)
- [ ] (#37) Online rooms: everyone presses I'm ready, as in LAN rooms (0.6.3, to be checked)
- [ ] (#28) Less input lag with two players: in rollback the delay goes down until the other player's
  inputs arrive just in time (at least 2 frames) instead of 2 frames early, the in-game round
  trip (which also counts each PC handling it once a frame) no longer sets a floor, and after a
  spike the delay comes back in about 15 s (`recomp-net-0008`). A 2-player match on a 29 ms link
  sat at delay 4-5 with no rollback in 20 minutes; on one PC two seats now settle at 2 (before:
  5). The F readout no longer turns poor for an input one frame behind in rollback. The picture
  already shows each frame as soon as it is computed (no vsync wait, input read within 1 ms).
  To be checked between real PCs
- [ ] (#37) A slow PC no longer raises everyone's input delay: a raise that buys no pace is taken back
  (three windows, one slow: the delay stays at 3 instead of climbing to 8; to be checked between
  real PCs)
- [ ] (#37) Lighter frames with three or four players: a fast session digest and longer spans for
  linked consoles (rollback, on a Ryzen 9 5900HS: 3 players 15.5 -> 11.0 ms a frame, 4 players
  21.4 -> 15.4 ms; to be checked between real PCs)
- [x] What a frame costs each PC, in the F line and in online.log, and the graphics device in
  the log
- [ ] (#29) 60 fps with four players on a slower PC: every PC runs four consoles on one core (15.4 ms
  a frame in rollback, 10.4 in delay-sync on a Ryzen 9 5900HS). Next: a cheaper per-frame save
  in rollback (about 5 ms of it), or delay-sync rooms with a delay controller. The per-frame
  save now reuses its buffers (`gbarecomp-0025`): four seats on one Ryzen 7 9800X3D
  (`tools/kamo_bench.ps1 -Peers 4`) went 7.4-7.8 -> 6.0-6.7 ms a frame in rollback, about what
  delay-sync costs (6.1-6.4); to be measured on the slower PC. Running the
  consoles on several cores is blocked for now: generated code reaches the CPU through about 26
  process-wide globals (`g_cpu` among them, `external/gbarecomp/src/armv4t/runtime_arm.h`), so
  each console would need its own thread-local copy, which could slow every instruction

## 3. Release

- [x] Windows build: installer and zip on GitHub Releases
- [x] Automatic updates, checked and verified each time the menu opens: installed copies run the installer, portable copies swap their own files
- [ ] (#33) Automatic Windows release from a version tag (`.github/workflows/release.yml`, on a
  self-hosted runner that has the ROM; written, not yet run)
- [x] RecompLauncher support (`recomplauncher.json` in the zip)
- [ ] (#8) macOS and Linux builds (the code, `tools/kamo_*.sh` and the build steps are in; not yet
  built or played on either system)
- [ ] (#8) Updates on macOS and Linux (they do not check yet; new versions come from Releases)
- [ ] 1.0 (#38 lists what it needs)

## 4. Size and upkeep

- [ ] (#32) A smaller KAMO.exe (208 MB in 0.6.5, nearly all generated code). 35% of the generated
  source is 25,137 RAM templates: ROM routines kept in case the game runs one from RAM, though
  `game.toml` declares only two such copies. The 25,102 Thumb templates are now compiled for size
  and the 35 ARM ones (the IWRAM routines, about a thousand calls a frame) keep full speed (patch
  `gbarecomp-0024`): KAMO.exe 217.7 -> 198.4 MB at the same speed. `GBARECOMP_RAM_TEMPLATE_LOG=<file>`
  (patch `gbarecomp-0023`) records which ones a run uses: 47 of 25,137 in 15,000 frames of the
  attract demo. Next: collect that log over a full playthrough and online matches, then drop
  the templates no run needs
- [x] Speed check: `tools/kamo_bench.ps1` runs KAMO uncapped without a window (about 750 fps
  alone on a Ryzen 7 9800X3D)
- [ ] (#34) Split `recomp/src/kamo_frontend.cpp` (2,900 lines: menu, rooms, LAN, options, updater,
  online log) into a few files, once no open branch changes it
- [ ] Offer the general patches (widescreen window, game menu, controls, netplay pacing) to
  GBARecomp, recomp-net and recomp-ui, so KAMO carries fewer of its 35 patches (#35)
