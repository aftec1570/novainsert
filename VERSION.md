# NovaInsert – version history

Latest version: **1.5.5** · [Download the latest release (macOS DMG, Windows zip, Linux tar.gz)](https://github.com/aftec1570/novainsert/releases/latest) ·
[All releases](https://github.com/aftec1570/novainsert/releases) · [Bug and fix ledger](BUGS.md)

## 1.5.5 – 2026-12-18

Bug-fix release for macOS, Windows and Linux (plug-in delay compensation changes while playing). Projects, presets, calibrations and settings load unchanged.

- **Fixed:** Re-enabling a plug-in with large latency (e.g. a de-clicker) on another track or the master while playing no longer leaves the hardware insert silent until play is pressed again (BUGS #17). Reported in the forum (bypassing an FX while playing cut the insert); reproduced with a plug-in that reports 31931 samples of latency. Such a re-enable makes the host run further ahead of the hardware without any jump in the playback position, so the returns came back behind the position the plug-in asked for and were all discarded. The plug-in now notices this (blocks that discard returns without a single hit, a few in a row) and re-anchors the insert, the same short gap as at a loop wrap. In Effect mode while stopped the outboard tail of 1.5.4 is never cut by this.
- No other audio or engine change. Projects, presets, calibrations and settings load unchanged.
- Validation: the full unit suite (461 tests; the new ones: the host's lead growing by 640, 401 and 31931 samples at buffers 64 and 256 re-anchors and is bit-exact again, and a stopped Effect instance never re-anchors on such a growth) on macOS in debug, release, ASan and TSan builds, on Windows (461 of 461, release build) and in the CI jobs on Windows and Linux, with pluginval there; the macOS binary is universal (arm64 and x86_64).
- Windows live test on an RME Babyface Pro (native ASIO, analog cable loops, buffer 256, REAPER 7.85), the 1.5.5 build: the five FX-bypass scenarios (bypassing and re-enabling other plug-ins while playing: REAPER's own ReaEQ and ReaFIR on another track, before the insert and on the master, two instances in series on the master, and third-party plug-ins including iZotope RX 8 De-click with 31931 samples of latency on the master) and the four transport scenarios (stop and start, pre-roll, loop wrap, undo while playing), 9 of 9 PASS. Before the fix the RX 8 De-click case stayed silent after the re-enable.
- Not run for 1.5.5: a macOS live test with an interface on this bypass case (the Apollo bench was not used), Linux hardware, the reporter's own plug-in set and interface, a real Intel Mac.

SHA-256:
- `NovaInsert-1.5.5-macOS-universal.dmg`: `364c7af5072681fe39c53998512257b48de705e8f49a372f5e0ee41479c940bf`
- `NovaInsert-1.5.5-Windows-x64.zip`: `b3b83c42abcdc319e2b4098b3d48038badbc66ca4ac536df73fd1e62c744b4c8`
- `NovaInsert-1.5.5-Linux-x86_64.tar.gz`: `ec95df74ffc785777616b325bd0679f2778bfeb993c81f27365bcdd3dc087aba`
- `NovaInsert-1.5.5-User-Manual.pdf`: `f3db026ad301594645941c7165eaf4e9b51940f5e8424e55d4eaa0ff5c67f7ef`

## 1.5.4 – 2026-12-18

Bug-fix release for macOS, Windows and Linux (Effect mode after Stop). Projects, presets, calibrations and settings load unchanged.

- **Fixed:** Effect mode: the outboard return keeps playing after Stop, so a hardware reverb or delay tail rings out instead of being cut (BUGS #16). Until now the plug-in silenced its output on every stopped block, in both modes, although the hardware return kept arriving and was thrown away; with ReaInsert the tail rang out. In Effect mode a stopped block after playing now continues on a virtual position: the samples in flight at Stop come out unchanged (no click, no gap), the return keeps flowing, and Play re-locks as before. Insert mode is unchanged and is silent when stopped.
- No other audio or engine change. Projects, presets, calibrations and settings load unchanged. The manual (chapter 11) says it.
- Validation: the full unit suite (459 tests, four new ones for this change: in-flight samples exact at buffers 64, 256 and 1024, a decaying analog loop keeps ringing, Insert stays silent when stopped, Effect that never played stays silent) on macOS in debug, release and ASan builds, and in the TSan build (one unrelated file-write test, library_atomic_write_no_partial_file, failed once while twelve jobs ran in parallel and passed in three isolated runs and in a full TSan rerun), on Windows (459 of 459, release build) and on Linux and Windows in the CI jobs, with pluginval there; the macOS binary is universal (arm64 and x86_64).
- macOS live test on an Apple silicon MacBook with a Universal Audio Apollo (REAPER 7.86, buffer 128, 48 kHz) with a hardware reverb on the loop in Effect mode, 2026-12-18, PASS: a 400 ms noise burst, Stop 50 ms after it; the track output after Stop equals the raw hardware return sample for sample (largest difference in a 50 ms bin 0.6 dB), no exact-zero window, no click, smooth decay (-56, -73, -89, -98 and -103 dBFS in the windows 0-0.25, 0.25-0.5, 0.5-1, 1-2 and 2-4 s after Stop), and Play again locks at once with the same latency. This was a reduced test: no comparison with 1.5.3, no Insert check, no transport regression run on the Apollo.
- Windows live test on an RME Babyface Pro (native ASIO, analog cable loops, buffer 256, REAPER 7.85), the 1.5.4 build: the existing transport scenarios stop and start, pre-roll, loop wrap and undo while playing, 4 of 4 PASS (no regression). There is no Effect-mode Stop scenario for the Babyface (the tail test needs a reverb on the loop), so the tail itself was not run on Windows; it is covered by the unit tests, which run on Windows.
- Not run for 1.5.4: the Effect tail on Windows or Linux hardware, the reporter's TC Electronic Konnekt interface, a real Intel Mac.

SHA-256:
- `NovaInsert-1.5.4-macOS-universal.dmg`: `14349fae9e716a8284740e3b3d4c58e226635046be692d4bd1500bb61af8f6c9`
- `NovaInsert-1.5.4-Windows-x64.zip`: `7cf5324ff78f359af511e5a25a90938d4a52579bf8e575c7fa69d5ea1da72e07`
- `NovaInsert-1.5.4-Linux-x86_64.tar.gz`: `9f8f394322db21ccb1af48af01eb00ceb45c5380bbd3bfe2f0f4a7f1812092b5`
- `NovaInsert-1.5.4-User-Manual.pdf`: `2e948e9ce06549df72a3218d165cba813b62bcc94551dd68137f7fe385ac2ac3`

## 1.5.3 – 2026-12-11

Bug-fix release for macOS, Windows and Linux (latency measurement at large buffers). Projects, presets, calibrations and settings load unchanged.

- **Fixed:** measuring a loop failed with "No signal returned from the hardware" at buffer sizes above 512, reported on Windows 11 with an RME Digiface (BUGS #15). The first device block of the capture is silent by design, and at buffers of 1024 and above the measurer took its noise floor from inside that silence, so the arrival threshold fell to its floor and noise on the return was taken for the click. The noise floor and the arrival search now start after the first device block. Any interface can be affected at large buffers, most visibly one with some noise on its inputs.
- No other audio or engine change. Projects, presets, calibrations and settings load unchanged.
- Validation: the full unit suite (455 tests, two new ones for this bug: buffers 64 to 2048 with noise on the return) on macOS in debug, release, ASan and TSan builds, and on Windows and Linux in the CI jobs, with pluginval there; the macOS binary is universal (arm64 and x86_64).
- Windows live test on an RME Babyface Pro (native ASIO, analog cable loops): latency measurement at buffer sizes 64, 128, 256, 512, 1024 and 2048, mono and stereo, 18 of 18 PASS (loop latency exactly 2B+56 at every size), and buffer size changes 512 to 1024 to 2048 to 512 with REAPER running re-measure and lock each time. The Babyface's cable loops are clean, so the noisy-return case itself is proven by the unit tests.
- macOS live test on an Apple silicon MacBook with a Universal Audio Apollo (SSL EQ loop, REAPER 7.86, 48 kHz): latency measurement through the side selectors at buffer 128 and 1024, 6 of 6 PASS; plug-in load, 20 instances and unload at buffer 128 PASS. Of the render gates at buffer 128, first render and render with the dialog closed pass; render from the dialog failed once by a one-sample correlation lag on the Pultec loop. That analog loop's measured delay moves between 599 and 601 samples from run to run today, and an alternating A/B of 1.5.2 and 1.5.3 measured it the same way (600 to 601 for both), so this is the unit's drift and not this change; the SSL EQ channels of the 1.5.2 and 1.5.3 renders are bit-identical.
- Not run for 1.5.3: an RME Digiface (the reporter's interface), a real Intel Mac.

SHA-256:
- `NovaInsert-1.5.3-macOS-universal.dmg`: `c25263619ebe5bf3500128b3f836df86ac67de60a4004301703bfa1487380df0`
- `NovaInsert-1.5.3-Windows-x64.zip`: `22e1bc64b5313f8e89ff69d107d27d6a4404115d417fd55db207aa215b28d9da`
- `NovaInsert-1.5.3-Linux-x86_64.tar.gz`: `96df3f5ffaafda95520c94771cb6cb6f618aaa2a378d109eda644d7b86fa23fb`
- `NovaInsert-1.5.3-User-Manual.pdf`: `dfa0f9a5347eef4e9954f2a940eb497e203b8840d650af416aa93b8f34518317`

## 1.5.2 – 2026-12-10

Performance release for macOS, Windows and Linux (editor CPU). Projects, presets, calibrations and settings load unchanged.

- **Fixed:** the editor used a lot of CPU and could make a whole system lag, reported on a real Intel Mac. The static parts of the editor (housing, strips, VU meter bezels) are now drawn once and reused, the soft shadows under the controls are cached, and the 8 Hz status update repaints only the small text area that changed instead of the whole panel. The look is unchanged (at most one level per colour channel apart at 1x, 2x and 3x).
- **Measured:** on an Apple silicon MacBook (M3 Max) with an Apollo, REAPER 7.86, buffer 128, display 1x: REAPER CPU with the editor open went from 46.4-47.5 % (1.5.1) to 30.3-30.8 % (1.5.2); with the editor closed it is unchanged at about 22.5 %, so the cost of the editor itself dropped from about 25 to about 8 points. A full offscreen paint of the editor at 2x went from 178 ms to about 4 ms per frame (Apple silicon).
- **macOS:** the DMG is universal (Apple silicon and Intel); the separate Apple-silicon-only DMG is no longer built. The Intel part passes the full unit suite under Rosetta; it has not yet run on a real Intel Mac, and the CPU gain was measured on Apple silicon only. Retina displays were not measured either.
- **Windows and Linux:** they get the same editor code (the only macOS-specific part, a CoreGraphics setting, was removed). The change was not run live on Windows or Linux for this release; the unit suite and the CI build cover them.
- No audio or engine change. Projects, presets, calibrations and settings load unchanged.
- Validation: the full unit suite (453 tests) on macOS in debug, release, ASan and TSan builds, and on Windows and Linux in the CI jobs, with pluginval there; the macOS binary is universal (arm64 and x86_64).
- macOS live test on an Apple silicon MacBook with a Universal Audio Apollo (SSL EQ loop, REAPER 7.86, buffer 128, 48 kHz): plug-in load, 20 instances and unload; the render gates (first render, render dialog closed, render from the dialog) all PASS. The Apollo loop is not exactly unity gain (it loses about 0.7 dB), so the checks that assume unity loop gain (RETURN CAL result and the level checks) report that 0.7 dB as a constant offset; the trims, meters and LINK behave as before.
- Not run for 1.5.2: a real Intel Mac, a Retina display, the Windows and Linux editors live (they share the code, only the CPU gain is not measured there).

SHA-256:
- `NovaInsert-1.5.2-macOS-universal.dmg`: `c0be035004ed020e23688fdbb9d2093fbc4ad030a933ef44746fe19a7f31db30`
- `NovaInsert-1.5.2-Windows-x64.zip`: `f5ba0f8694915f93e8a4673c46c18397dafc37bdd57f2deaedfa52480df55f26`
- `NovaInsert-1.5.2-Linux-x86_64.tar.gz`: `8540d8d09fa360297af1476e3ef018faf595f748ab9dcada3968ac77fb6d52b8`
- `NovaInsert-1.5.2-User-Manual.pdf`: `b8370650a86d29ab6106ba23484330b78cd27f28cc8b782c075bf10ecc0e495b`

## 1.5.1 – 2026-12-04

Bug-fix and small feature release for macOS, Windows and Linux. Projects, presets, calibrations and settings load unchanged.

- **Fixed:** after undo or redo while the transport plays, the hardware insert could go silent (or crackle) until play was
  pressed again or the loop wrapped (BUGS.md #14, reported in the REAPER forum). NovaInsert now resyncs by itself after two
  audio buffers in a row with late samples; the cost is one short gap of the return latency, as at a loop wrap.
- **Diagnostics:** the LOOP line gains `resync=`, the number of automatic resyncs.
- **New:** an update notice in the editor. When a newer NovaInsert release exists on GitHub, the top left of the editor says
  "NovaInsert 1.5.2 is available" with a DOWNLOAD link (it opens the release page in your browser) and a small x that hides
  the notice until a still newer release comes out. Once a day NovaInsert asks GitHub's public API for the latest release;
  the only thing sent is the plug-in version, as the User-Agent (GitHub sees your IP address, as for any web request), and
  nothing is stored on a server. The request runs in the background and never on the audio thread; any failure is silent.
  SETUP has a switch, "Check for updates", on by default; off means no request is ever made. On Linux the check needs
  libcurl (libcurl.so.4) installed, otherwise it stays off without any message.
- **New:** the Hillside Studios logo and "hillsidestudio.io" in the top right of the editor; a click opens the website.
- **Files:** two small text files in the NovaInsert data folder: `update-cache.txt` (the last answer and when it was asked)
  and `update-prefs.txt` (the switch and the dismissed version).
- No other product change.
- **Added 2026-12-09:** a universal macOS DMG (Apple silicon and Intel), `NovaInsert-1.5.1-macOS-universal.dmg`, same
  1.5.1 source. The Intel part passes the full unit suite under Rosetta; it has not yet run on a real Intel Mac. The
  user manual names Intel Macs (the PDF checksum below changed with it).
- Validation: unit tests for the update check (version compare, JSON fields, link whitelist, cache and back-off, cancel; no
  network); new unit tests with a simulated host stall (block sizes 64, 256 and 1024; stalls of 3 and 10 cycles; a short
  stall and a stall with host catch-up cause no resync; a chain of two instances; no allocation on the real-time path); the
  full unit suite. Windows: RME Babyface Pro, REAPER 7.85, live undo scenario (silent before the fix, 10/10 signal checks
  after it) plus the PDC, render and fault suites. macOS: Apollo (REAPER 7.84), undo and transport 4/4 and measure 13/13 on
  direct loops. Linux: tier A and tier B (container).
  Update check against the live GitHub API on all three systems, and quitting REAPER with three NovaInsert editors
  open or just closed (each launch with a real update request): Windows (REAPER 7.85, NVIDIA) and macOS (REAPER 7.86),
  REAPER gone within 2 s every time.

SHA-256:
- `NovaInsert-1.5.1-macOS-arm64.dmg`: `e58a8e824474374406805e502ff9ec2dc8e5f465562348d90b5ea0b4370e7c3e`
- `NovaInsert-1.5.1-macOS-universal.dmg`: `99a96374ebcf2a873764192dfb6d1564e0340a014402da0e2b23fafabe5c1fee`
- `NovaInsert-1.5.1-Windows-x64.zip`: `d8396edba76d2044b22c4d51ff6fc37c2cf5e4d8acea2a63984634bd1b9d1a08`
- `NovaInsert-1.5.1-Linux-x86_64.tar.gz`: `e8440aee5c73cb2ee235c9b457661ce0ec9e32bd65a7628c761b9839b5a651f6`
- `NovaInsert-1.5.1-User-Manual.pdf`: `ec54fcc097be14bc2d6ffe1aa52b808754af2b8c5f223047198e20b3eda18d5f`

## 1.5.0 – 2026-11-26

Feature release for macOS, Windows and Linux. Projects, presets, calibrations and settings load unchanged.

- **New:** a return polarity switch per unit (NORMAL or INVERTED, default NORMAL). INVERTED multiplies the returned
  samples by -1 right after capture and before the return trim, in Insert and Effect mode, on both channels of a stereo
  return together. It is sample-exact and adds no latency. The switch is a set-up value of the preset, not a host
  parameter, so it cannot be automated.
- **GUI:** "Ø INV" in the RETURN strip and "Return polarity" in PRESET SETUP. When the measurement finds the return
  inverted and the switch is on NORMAL, the status line says "Return is inverted" and a "SET POLARITY SWITCH" button sets
  the switch in one click. When the switch is already INVERTED, no flag shows. Lock decisions are unchanged.
- **Files:** the device record carries a `polarityInverted` value (the library file stays schema 1, so 1.4.x still reads
  it and ignores the value). A library or project from an earlier version has no such value and loads as NORMAL. The
  project snapshot carries the switch.
- Manual: chapter 9 describes the switch and the flag, chapters 4, 5 and 16 mention it.
- Validation: new unit tests (exact negation for Insert and Effect, mono and stereo; record round trip; an old library
  reads as NORMAL; the flag logic); the full unit suite on macOS (release, debug, ASan, TSan); a live REAPER null test (a
  render with the switch on is the exact negation of a render with it off) on a BlackHole loopback; unit tests and
  pluginval in CI on Windows and Linux, and the Linux container test rig with REAPER on a JACK loopback. No analog
  hardware bench run for this release.

SHA-256:
- `NovaInsert-1.5.0-macOS-arm64.dmg`: `38f1b64c20e4d8bd2177ab848b78a76df1bb3484b9a23fcbe3d3711bde4c86a7`
- `NovaInsert-1.5.0-Windows-x64.zip`: `76601b04386dad4a3ebe79acc917bc5bb7fbf5c06e6d7a07a7e9e4ecb35446c1`
- `NovaInsert-1.5.0-Linux-x86_64.tar.gz`: `08fa89c93a677887af2b2210fd13f036f35a8f2f2a36ca198ce10307432d7fd7`
- `NovaInsert-1.5.0-User-Manual.pdf`: `55a0369a9760fc1578ad8ce817a3d792b525748aec3a274346a506fa8f2813e1`

## 1.4.4 – 2026-11-20

Bug-fix release for macOS, Windows and Linux. Projects, presets, calibrations and settings load unchanged.

- **Fix:** choosing "No device" in the device list now sets the four channel offsets in SETUP back to 0.0 dB. Before, the
  offsets of the previously selected preset (for example the stored RETURN CAL result) stayed visible and active. The main
  send and return trims and LINK are not touched, and a project restore keeps the offsets the project saved
  ([BUGS.md #13](BUGS.md)).
- Manual: chapters 6 and 10 say what "No device" does to the offsets.
- Validation: a new unit test (preset offsets, then "No device" gives 0.0 dB, then the preset again gives them back); the
  full unit suite on macOS, Windows and Linux; pluginval.

SHA-256:
- `NovaInsert-1.4.4-macOS-arm64.dmg`: `02eec279b644623032ffb3fa19fbf030aee372fb7009126456410cb90dc2f2fa`
- `NovaInsert-1.4.4-Windows-x64.zip`: `a822f9ee0ee47c34c0a339c1718f63933176fa17b7d87634c852a78bafddffb1`
- `NovaInsert-1.4.4-Linux-x86_64.tar.gz`: `87a9d80a6b680e5ce70e04dde8199fd2044d7d0123cb94dcb0eac755eba5f46f`

## 1.4.3 – 2026-11-18

Bug-fix release for macOS, Windows and Linux. Projects, presets, calibrations and settings load unchanged.

- **Fix (macOS):** the 1.4.1 and 1.4.2 installers for macOS carried a plug-in built before the version number was set, so
  the panel said 1.3.0. That build had the bypass handover of 1.4.1 but not the later changes. 1.4.3 is built from the
  release sources and says 1.4.3 ([BUGS.md #11](BUGS.md)). Windows and Linux were not affected.
- **Change:** with the meter unit on dBu, the RETURN meter and its readout now show the level at the converter input,
  before the return trim, so a dBu reading is the analog level whatever the trim does. A neutral loop driven at +4 dBu reads
  0 VU on both meters. With the unit on dBFS the RETURN meter shows the level after the trim against the SETUP 0 VU
  reference, as before ([BUGS.md #12](BUGS.md)). The audio is not changed.
- Manual: the meter chapter now says what the dBu / dBFS switch does to each meter.
- Validation: a new unit test for the meter tap; the full unit suite on macOS, Windows and Linux; pluginval; the macOS
  installer now refuses to package a plug-in that does not carry the release version.

## 1.4.2 – 2026-11-17

Bug-fix release for Windows; macOS and Linux behave as in 1.4.1. Projects, presets, calibrations and settings load unchanged.

- **Fix (Windows):** saving a preset, a setting or a calibration could fail now and then with "write failed" when another
  program (an antivirus scan, the search indexer, another NovaInsert instance) had the file open for a moment. The save
  now waits up to a quarter of a second for the file instead of giving up ([BUGS.md #10](BUGS.md)).
- Validation: a new unit test holds the file open during a save (failed on Windows before the fix); the full unit suite
  on Windows, macOS and Linux.

## 1.4.1 – 2026-11-17

Release for macOS, Windows and Linux. Projects, presets, calibrations and settings from 1.3.0 (and the 1.4beta pre-release)
load unchanged.

- **New: bypassing an instance hands its channels to an instance waiting for them** (forum request). Example: the drums
  were compressed in stereo and printed; bypass that instance and the vocal and guitar instances using the compressor's
  left and right channels as mono presets take over and measure within about a second; the bypassed instance keeps its
  device. Un-bypassed, it claims the channels back once they are free and measures again. A bypass with nobody waiting
  changes nothing, so A/B bypassing never re-measures.
- **Fix:** when a stereo instance released its channels, only one of two waiting mono instances (left or right) got them;
  now both do.
- **New on Linux (beta feature): JACK and PipeWire-JACK**, from the 1.4beta pre-release. NovaInsert arms on REAPER's JACK
  driver, including PipeWire's JACK layer. JACK names no hardware, so every loop is measured whenever a project opens and a
  saved latency is never used as a fallback; re-calibrate after changing JACK connections (the panel says "JACK (beta)").
  Tested on a virtual JACK server only.
- Validation: unit tests on all three platforms; the bypass handover scenario on the Windows bench (RME Babyface Pro, cable
  loops), the Apollo bench (SSL EQ, macOS) and the Linux virtual JACK loop; the Linux tier B suite passes.

## 1.4beta – 2026-11-15 (Linux pre-release)

Pre-release for Linux testers; macOS and Windows stay on 1.3.0 (no change for them). Same projects, presets and settings
as 1.3.0.

- **New (beta): JACK and PipeWire-JACK on Linux.** NovaInsert arms on REAPER's JACK driver, including PipeWire's JACK
  layer, so REAPER on a PipeWire desktop no longer has to be switched to ALSA. JACK names no hardware, so on JACK every
  loop is measured whenever a project opens and a saved latency is never used as a fallback; re-calibrate after changing
  JACK connections (README "JACK and PipeWire on Linux").
- **A beta build says so:** the editor footer reads "BETA BUILD – not a production release" in amber. It installs as the
  same NovaInsert plug-in and replaces the installed 1.3.0; reinstall 1.3.0 to go back. (The first upload, "1.4.0-beta.1",
  only showed the version number; please use 1.4beta.)
- Validation: the Linux tier B suite on a virtual JACK server (measure, delay compensation, render, faults, multi-instance)
  passes; no real interface and no PipeWire system tested yet.

## 1.3.0 – 2026-11-14

Feature release. Projects, presets (`devices.json`), calibrations and settings from 1.0.x to 1.2.1 load unchanged on every
platform; a stored calibration stays valid at the rate it was measured at.

- **New: 44.1, 48, 88.2, 96 and 192 kHz.** NovaInsert used to run at 48 kHz only. Every timing inside it (meters, fades,
  the level CAL tone and window, the delay-compensation checks, the millisecond readouts) now follows the device rate.
  Other rates (176.4, 32 kHz, ...) still show "Unsupported rate".
- **New: changing the sample rate re-measures every loop on its own** ("Sample rate changed"). Change the rate only while
  the transport is stopped, never during playback or recording. A calibration is stored per rate, so going back to a rate
  reuses it.
- **New: no limit on active instances.** Up to 20 could run at once before; a 21st silently got no loop. More than 20 are
  allowed now; 20 is what we have stress-tested, so beyond that the CPU at very small buffers is the limit.
- **Fixed: a stereo unit whose channels sit half a sample apart failed with "Channel asymmetry"** now and then. Two
  channels whose loops lie within half a sample are one loop and lock on the same delay; a real L/R skew of a sample or
  more still fails. ([BUGS.md #7](BUGS.md))
- **Changed: "Unvalidated host version" appears only for REAPER older than 7.6.** It is a notice, not an error.
  ([#8](BUGS.md))
- Validation: macOS hardware-validated on the UA Apollo bench at all five rates (four direct analog loops measure, lock and
  render sample-aligned at each; ADAT loops at 44.1 and 48 kHz) and on REAPER 7.86; the live rate change was proven with the
  transport stopped. Windows (RME Babyface Pro, native ASIO) and Linux: the new rates and the instance limit are covered by
  the unit tests, not yet by hardware runs; Linux stays beta.

SHA-256:
- `NovaInsert-1.3.0-macOS-arm64.dmg`: `cbfec8c15419f3369ec71ca9bbba3d660544e631b01dd7f0a71a124919fc94c5`
- `NovaInsert-1.3.0-Windows-x64.zip`: `38accb9e236f0d260a156ee7958fd908388ed4c666c882673b676499212a2cd6`
- `NovaInsert-1.3.0-Linux-x86_64.tar.gz`: `7bdadc860e844baa58e6c3061f80c7b05479794d4b043fe0c34dbeddf25d68e6`

## 1.2.1 – 2026-11-12

Bug-fix release for the first Windows reports. Projects, presets (`devices.json`) and settings from 1.0.x, 1.1.x and 1.2.0
load unchanged on every platform.

- **Fixed: "Audio device lost" although the interface works** (all platforms; reported on Windows). When REAPER reports
  more channels than it hands out audio for, NovaInsert no longer treats the device as lost. A preset whose own channel
  gets no audio now says so and names the channel; enable it in Preferences > Audio > Device. ([BUGS.md #4](BUGS.md))
- **Fixed: the meter view and unit are remembered.** VU / TUBE / LED / TWIN and dBu / dBFS are stored in `settings.json` and
  kept when REAPER restarts. ([#5](BUGS.md))
- **Windows: ASIO4ALL and FlexASIO are refused.** With these wrappers (or any non-ASIO driver) NovaInsert shows a warning
  and passes the audio through dry; use the interface's own ASIO driver. ([#6](BUGS.md))
- Validation tiers unchanged: macOS hardware-validated (UA Apollo bench); Windows real hardware (RME Babyface Pro, native
  ASIO, cable loops); Linux functionally validated in a virtual environment, hardware timing validation pending (beta).

SHA-256:
- `NovaInsert-1.2.1-macOS-arm64.dmg`: `c8465b1f767393b794efca6e1f89f3502358e5e990b530f743174f07412c1e13`
- `NovaInsert-1.2.1-Windows-x64.zip`: `5c987d4b21407883d084a18e957084889ad3a981552f3c00bd95329b1dc9f885`
- `NovaInsert-1.2.1-Linux-x86_64.tar.gz`: `860b1b113aad023e9351cf9d2e124ddc3c140d25235737544a2b70e3cda2ad8a`

## 1.2.0 – 2026-11-10

Windows release. Projects, presets (`devices.json`) and settings from 1.0.x and 1.1.x load unchanged on every platform.

- **New: Windows x64 build** (`NovaInsert-1.2.0-Windows-x64.zip`, Windows 10 or 11, 64-bit, ASIO). Unpack it and copy
  `NovaInsert.vst3` to `C:\Program Files\Common Files\VST3\`. The zip is not code-signed; check it against its SHA-256.
- Windows validation: real hardware, an RME Babyface Pro on its native ASIO driver with analog cable loops: latency
  measurement at buffer sizes 64 to 512, delay compensation changes, online render and fault handling. Other ASIO
  interfaces and outboard have not been tested yet; reports are welcome.
- macOS and Linux: no functional change from 1.1.1; validation tiers unchanged (macOS hardware-validated on a UA Apollo
  bench; Linux functionally validated in a virtual environment, hardware timing validation pending, beta).

SHA-256:
- `NovaInsert-1.2.0-macOS-arm64.dmg`: `3e4d7fad0acd1512183a97ea4b232e59158f32eb55019f27fa4198950c3c5d30`
- `NovaInsert-1.2.0-Windows-x64.zip`: `7ff5b6628313f850dee25aac934c6a0bcfc642a52e5e8403b0009e842f56616b`
- `NovaInsert-1.2.0-Linux-x86_64.tar.gz`: `a007eae36d928ffc30ececfa92f945cd367034fd783a86057ed05c49b40a1aaf`

## 1.1.1 – 2026-11-10

Bug-fix release for macOS and Linux. Projects, presets (`devices.json`) and settings from 1.0.x and 1.1.0 load unchanged.

- **Fixed: a latency measurement started while the transport plays could fail with "no return".** This happened when a
  project with measure-on-open was opened during playback, or when an instance was inserted or re-measured while playing.
  The program that was still travelling round the hardware loop landed in the silence before the measuring click and
  confused the arrival detection. NovaInsert now holds the send silent and lets the loop drain (about 1.8 s) before it
  sends the click whenever the transport is playing. Measurements with the transport stopped are unchanged.
- macOS: validation tier unchanged (hardware-validated on a UA Apollo bench). Linux: functionally validated in a virtual
  environment; hardware timing validation pending (beta).
- Windows x64 (ASIO) is not in this release; it follows in a later release.

SHA-256:
- `NovaInsert-1.1.1-macOS-arm64.dmg`: `7c64d28ebb082e76bab73dc540ac4ec0c9b9f8e73ef8cecc51ec6a247804f14c`
- `NovaInsert-1.1.1-Linux-x86_64.tar.gz`: `481571ad23c87f3b44915e7e3ba4b69b8b897c09a5a1c071106f6e176f586c4f`

## 1.1.0 – 2026-11-09

Linux release. Projects, presets (`devices.json`) and settings from 1.0.x load unchanged on every platform.

- **New: Linux x86_64 build** (`NovaInsert-1.1.0-Linux-x86_64.tar.gz`, glibc 2.35 or newer, ALSA). `install.sh` copies the
  plug-in to `~/.vst3`. Validation: functionally validated in a virtual environment; hardware timing validation pending (beta).
- **New: audio-driver check.** NovaInsert arms and measures only on REAPER's native driver: CoreAudio on macOS, ALSA on
  Linux. On any other driver (JACK, PulseAudio, Dummy Audio, …) it stays unarmed and shows "REAPER's audio driver is not
  supported. NovaInsert needs ASIO on Windows / ALSA on Linux".
- macOS: unchanged features; validation tier unchanged (hardware-validated on a UA Apollo bench).
- Windows x64 (ASIO) is not in this release; it follows in 1.1.1.

SHA-256:
- `NovaInsert-1.1.0-macOS-arm64.dmg`: `0b4b519215ffdca3ed31baef335e861e9b68ce846b454641d256113049b16185`
- `NovaInsert-1.1.0-Linux-x86_64.tar.gz`: `528d34d012ef9766f0c9611d11cad81933acdfa3c3ba51b63d83771e7530098a`

## 1.0.1 – 2026-11-08

Bug-fix release. Projects, presets (`devices.json`) and settings from 1.0.0 load unchanged.

- **Fixed: mouse-wheel direction on the trim knobs could be reversed** ([#1](https://github.com/aftec1570/novainsert/issues/1)).
  Wheel up raises a trim, following the macOS scroll setting. A scroll utility that reverses only the mouse
  (Logi Options+, Mos, Scroll Reverser, LinearMouse…) leaves macOS's "natural scrolling" flag set, so the knobs turned
  backwards and no plug-in can detect that. New global option **SETUP → Mouse wheel: Reverse** turns them the other way.
- **Fixed: "Interface" in PRESET SETUP went back to Apollo when saving a Custom preset**
  ([#2](https://github.com/aftec1570/novainsert/issues/2)). The hardwired interface list (Apollo x, Apollo Twin MkII,
  Custom) is gone. PRESET SETUP and SETUP now show the audio device as REAPER reports it; the dBu-at-0-dBFS values are
  entered directly (default +24.0 dBu), since REAPER does not report a converter's analog level.

## 1.0.0 – 2026-11-06

First public release: REAPER-only VST3 hardware insert for macOS (Apple silicon) with automatic, sample-accurate
round-trip latency measurement, device presets, mono/stereo routing per direction, VU and bar meters, level calibration
(SEND CAL / RETURN CAL), Insert and Effect modes and automatic realtime rendering.
