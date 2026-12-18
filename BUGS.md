# NovaInsert – bug and fix ledger

Every reported bug, its root cause, the fix and the release that carries it. Report new bugs at
[GitHub Issues](https://github.com/aftec1570/novainsert/issues) or in the
[REAPER forum thread](https://forum.cockos.com/showthread.php?t=312429).
Latest version: [download](https://github.com/aftec1570/novainsert/releases/latest) · [version history](VERSION.md)

| # | Reported | Summary | Status | Fixed in |
|---|---|---|---|---|
| [1](https://github.com/aftec1570/novainsert/issues/1) | 2026-11-08 | Mouse wheel direction on trim knobs is reversed | Fixed | 1.0.1 |
| [2](https://github.com/aftec1570/novainsert/issues/2) | 2026-11-08 | "Interface" in Preset Setup goes back to Apollo when saving a Custom preset | Fixed | 1.0.1 |
| 3 | 2026-11-10 | Measuring while the transport plays fails with "no return" | Fixed | 1.1.1 |
| 4 | 2026-11-12 | "Audio device lost" on Windows although the interface works in ReaInsert | Fixed | 1.2.1 |
| 5 | 2026-11-12 | The meter view (VU / TUBE / LED / TWIN) comes back as VU | Fixed | 1.2.1 |
| 6 | 2026-11-12 | ASIO4ALL and FlexASIO pass the Windows driver check although they are not supported | Fixed | 1.2.1 |
| 7 | 2026-11-14 | A stereo unit with channels half a sample apart fails with "Channel asymmetry" now and then | Fixed | 1.3.0 |
| 8 | 2026-11-14 | "Unvalidated host version 7.84/x64" reads like an error | Changed | 1.3.0 |
| 9 | 2026-11-14 | "No signal returned from the hardware" on Windows (TC Konnekt x32 ASIO, dCS converters) where ReaInsert works | Awaiting diagnostics | |
| 10 | 2026-11-17 | Windows: saving a preset or calibration can fail with "write failed" now and then | Fixed | 1.4.2 |
| 11 | 2026-11-18 | macOS: the panel of 1.4.1 and 1.4.2 says 1.3.0 | Fixed | 1.4.3 |
| 12 | 2026-11-18 | With the unit on dBu the RETURN meter follows the return trim, so it is not the hardware level | Changed | 1.4.3 |
| 13 | 2026-11-20 | "No device" keeps the channel offsets of the previous preset | Fixed | 1.4.4 |
| 14 | 2026-12-04 | Hardware insert goes silent after undo/redo during playback until play is pressed again or the loop wraps (Windows 11, RME) | Fixed | 1.5.1 |
| 15 | 2026-12-10 | "No signal returned from the hardware" at ASIO buffers above 512 (Windows 11, RME Digiface) | Fixed | 1.5.3 |
| 16 | 2026-12 | Effect mode: the outboard reverb or delay tail is cut off at Stop (Windows 10, TC Electronic Konnekt) | Fixed | 1.5.4 |
| 17 | 2026-12-06 | Re-enabling a plug-in with large latency (a de-clicker) on another track or the master while playing leaves the insert silent until play is pressed again | Fixed | 1.5.5 |

## #1 – Mouse wheel direction on trim knobs is reversed

- **Reported:** 2026-11-08, GitHub issue #1 (thanks to sguyader).
- **Symptom:** wheel down turned the SEND / RETURN trim clockwise (up), wheel up counter-clockwise (down).
- **Root cause:** the knobs follow the physical wheel direction by undoing macOS "natural scrolling" with the flag the
  system puts on each scroll event. Mouse utilities that reverse only the mouse (Logi Options+, Mos, Scroll Reverser,
  LinearMouse…) flip the wheel but leave that flag set, so the knob ends up backwards. A plug-in cannot tell the two
  cases apart.
- **Fix (1.0.1):** new global option SETUP → "Mouse wheel: Reverse" (stored as `reverseWheel` in `settings.json`, shared
  by all instances). Default unchanged (follows the system).
- **Verified:** unit test for the setting (default off, persisted, shared between instances, a corrupt file is never
  overwritten); in REAPER 7.85 with HID wheel events over the SEND trim: wheel up raised it, and with Reverse ticked the
  same wheel lowered it.

## #2 – "Interface" in Preset Setup goes back to Apollo when saving a Custom preset

- **Reported:** 2026-11-08, GitHub issue #2 (thanks to sguyader).
- **Symptom:** choosing "Custom" as Interface and pressing SAVE showed "Apollo" again unless a dBu value was edited.
- **Root cause:** the Interface list was not stored; it was guessed back from the two dBu values, and 24.0 / 24.0 always
  read as "Apollo x". The SETUP page re-guessed it on every refresh as well.
- **Fix (1.0.1):** the hardwired interface list (Apollo x, Apollo Twin MkII, Custom) is removed. PRESET SETUP and SETUP
  show the audio device REAPER reports (read-only); the dBu-at-0-dBFS values are typed in (REAPER does not report the
  analog level). Nothing to choose, so nothing can revert. Presets saved with 1.0.0 load unchanged.
- **Verified:** unit test for the interface line; in REAPER 7.85 a preset saved through PRESET SETUP keeps its typed
  levels and shows "CoreAudio BlackHole 64ch" as reported by REAPER, after SAVE and after reopening.

## #4 – "Audio device lost" on Windows although the interface works in ReaInsert

- **Reported:** 2026-11-12 in the REAPER forum thread (REAPER 7.85, Windows 10, Yamaha Steinberg MR816 CSX on its native
  FireWire ASIO driver 1.7.8).
- **Symptom:** "Select a free device first", then "Audio device lost"; the interface's channels were recognised and worked
  in ReaInsert.
- **Root cause:** the reporter's diagnostics showed REAPER reporting 40 inputs but handing out audio only for inputs 1–24.
  NovaInsert treated any single channel without audio as a lost device, so after half a second it stopped running, although
  the preset's own channels (output 17, input 19) were fine.
- **Fix (1.2.1):** a device counts as lost only when REAPER hands out no channel at all in a direction. A preset whose own
  channel is missing says so: "REAPER delivers no audio on this preset's channel. Enable it in Preferences > Audio > Device
  (input/output range)", with the channel named (e.g. "Not delivered by REAPER: input 25"); it measures as soon as the
  channel is delivered. An independent review of the fix also found that an instance could stay "Queued" after its device
  came back while a measurement had been cancelled; that is fixed in the same release.
- **Verified:** new unit tests reproduce the logged condition (40 reported, 24 delivered) and the stuck-queue case; full
  unit suite on macOS (release, debug, ASan, TSan) and Windows; pluginval strictness 10 on both; live in REAPER on macOS
  (BlackHole) and on the Windows Babyface bench (PDC, fault scenarios). The exact driver behaviour could not be reproduced
  on the bench (REAPER's own input range shrinks the reported count instead).

## #5 – The meter view (VU / TUBE / LED / TWIN) comes back as VU

- **Reported:** 2026-11-12 in the REAPER forum thread (same report as #4).
- **Root cause:** the meter view and the dBu / dBFS unit were kept only while REAPER ran, so every restart opened on VU.
- **Fix (1.2.1):** both are stored in `settings.json` (`meterView`, `meterUnit`), one setting for every instance, kept across
  restarts; not saved in the project.
- **Verified:** unit test (stored, read by a new process, other settings kept, invalid values read as the defaults).

## #6 – ASIO4ALL and FlexASIO pass the Windows driver check

- **Reported:** 2026-11-12, found while investigating #4.
- **Root cause:** REAPER reports these wrappers as ASIO, so the driver check accepted them although they are not supported.
- **Fix (1.2.1, Windows only):** an ASIO device whose name contains ASIO4ALL or FlexASIO, and any non-ASIO driver, shows
  "Audio driver not supported, NovaInsert is bypassed. Use the interface's own ASIO driver (not ASIO4ALL or FlexASIO)" and
  passes the audio through dry. macOS and Linux are unchanged.
- **Verified:** unit tests; live on the Windows bench with ASIO4ALL 2.22, FlexASIO 1.10b, DirectSound and the Babyface's
  own driver as the control.

## #7 – A stereo unit with channels half a sample apart fails with "Channel asymmetry"

- **Reported:** 2026-11-14, found by the Hillside Studios test bench (UA Apollo, SSL EQ on the direct analog path).
- **Symptom:** the SSL EQ locked in one run and failed with "Channel asymmetry" in the next, at 44.1 and 48 kHz alike.
- **Root cause:** its right channel's loop sits at 872.5 samples, the left at 872.1. The whole-sample lag of the right
  channel rounded to 872 or 873 from run to run, and the stereo check required both channels' whole-sample lags to match.
- **Fix (1.3.0):** whole-sample lags one apart count as one loop when the channels' sub-sample positions lie within half a
  sample; both channels take the rounded mean. A skew of a whole sample or more still fails.
- **Verified:** unit tests (the straddling case locks on the common lag, a one-sample skew still fails); Apollo bench SSL EQ
  6 of 6 runs locked at buffers 64 and 256.

## #8 – "Unvalidated host version 7.84/x64" reads like an error

- **Reported:** 2026-11-14 in the REAPER forum thread (Windows 10, REAPER 7.84).
- **Root cause:** the notice appeared on every REAPER version except the two the bench had gated (7.83, 7.85).
- **Change (1.3.0):** it appears only for REAPER older than 7.6; 7.6 and newer show nothing. It never changed how
  NovaInsert works.
- **Verified:** unit test over 7.6 / 7.84 / 7.86 / 8.0 (no notice) and 7.59 / 7.01 / 6.83 (notice).

## #9 – "No signal returned from the hardware" with a TC Konnekt x32 and dCS converters

- **Reported:** 2026-11-14 in the REAPER forum thread (Windows 10, REAPER 7.84, TC Electronic Digital Konnekt x32 on its
  ASIO driver, dCS converters, analog gear; the same loop works in ReaInsert).
- **Status:** awaiting the diagnostics log, the preset's channels and REAPER's ASIO input/output range. The message means
  the latency ping went out and nothing came back on the preset's return channel within 0.45 s.

## #3 – Measuring while the transport plays fails with "no return"

- **Reported:** 2026-11-10, found by the Hillside Studios test bench (UA Apollo, scenario `ap_pdc_running_defer`);
  reproduced on BlackHole.
- **Symptom:** a measurement started during playback (project with measure-on-open opened while playing, an instance
  inserted or re-measured while playing) failed both attempts with "no return".
- **Root cause:** the program sent until the probe started was still travelling round the hardware loop. It arrived in the
  click's 20 ms pre-silence and raised the arrival threshold above the click.
- **Fix (1.1.1):** while the transport plays, NovaInsert holds the send silent from the settle on and extends the settle
  to the loop drain (post-silence + maximum loop length, about 1.8 s); play starting during the settle is caught at the
  next tick. Stopped-transport timing is unchanged.
- **Verified:** two new unit tests (measuring while playing locks the click; play starting during the settle silences the
  send), failing before the fix and passing after it; full unit suite on release, debug and ASan builds; live in REAPER on
  BlackHole and on the UA Apollo bench.

## #10 – Windows: saving a preset or calibration can fail with "write failed" now and then

- **Reported:** 2026-11-17, found by the Windows unit tests (an intermittent failure of the atomic-write test since 1.2.0).
- **Symptom:** a save of `devices.json`, `settings.json` or the calibrations file is refused with "device not saved: write
  failed" (or the settings / calibration equivalent), rarely and not reproducibly. macOS and Linux are not affected.
- **Root cause:** NovaInsert writes a temporary file and renames it over the old one, so no half-written file is ever
  visible. Windows refuses that rename while another process holds the old file open without delete sharing: an antivirus
  scan, the search indexer, or another NovaInsert instance re-reading the file. Such a handle lives for milliseconds, and
  the save gave up on the first refusal.
- **Fix (1.4.2):** the rename is retried for up to about a quarter of a second (5, 10, 20, 40, 80, 80 ms) before the save counts
  as failed. Nothing else changes: the write stays atomic, and a refusal that persists still reports the failure.
- **Verified:** a new unit test holds the file open for 60 ms during a save: it failed on Windows before the fix and
  passes after it; the full suite passed 5 of 5 parallel runs on Windows (428 tests), and on macOS (release, debug, ASan,
  TSan) and Linux.

## #11 – macOS: the panel of 1.4.1 and 1.4.2 says 1.3.0

- **Reported:** 2026-11-18 in the REAPER forum thread (Mac Studio M4, REAPER 7.83: installer and Info.plist say 1.4.2, the
  panel says 1.3.0).
- **Root cause:** a packaging mistake. The macOS installers of 1.4.1 and 1.4.2 were made from a plug-in binary linked
  before the release commits: the release steps rebuilt and ran the unit tests, not the plug-in itself, and the installer
  script packaged the binary it found. That binary has the bypass handover of 1.4.1; it does not have the changes made
  after it was linked (the version text among them). The Windows and Linux packages are built from the release commit by
  CI and were correct.
- **Fix (1.4.3):** `tools/make_installer.sh` builds the plug-in first and refuses to package when the binary does not
  contain the release version, when the bundle version differs, or when any source file is newer than the binary.
- **Verified:** the script refused the stale 1.4.2 build; the version text was read back from the plug-in inside the
  finished 1.4.3 installer.

## #12 – With the unit on dBu the RETURN meter follows the return trim

- **Reported:** 2026-11-18 in the REAPER forum thread (RME Fireface UFX at +19 dBu, analog loopback, send trim +3 dB,
  return trim −3 dB: the SEND meter reads 0 VU, the RETURN meter −3 VU).
- **Cause:** by design the RETURN meter was taken after the return trim in both units. With the unit on dBu that made the
  reading wrong as an analog level: the hardware returned +4 dBu and the meter said +1 dBu. The manual also described the
  RETURN meter's 0 VU as the SETUP reference without mentioning the unit switch.
- **Change (1.4.3):** with the unit on dBu the RETURN meter, bars and readout show the converter input before the return
  trim; with the unit on dBFS they show the level after the trim against the SETUP 0 VU reference. The CLIP lamp was
  already judged on the raw input. The audio path is unchanged. Manual chapters 4, 8 and 10 rewritten accordingly.
- **Verified:** a new unit test feeds a known level through a −3 dB return trim and reads both taps.

## #13 – "No device" keeps the channel offsets of the previous preset

- **Reported:** 2026-11-20 in the REAPER forum thread, post by sguyader (Return L −0.1 dB / Return R +0.1 dB, the stored
  RETURN CAL result of the preset, stayed visible in SETUP after switching to "No device").
- **Symptom:** after choosing "No device" the SETUP channel offsets still showed the values of the preset selected before.
- **Cause:** selecting "No device" released the channels and cleared the state but left the instance's per-channel offsets
  untouched; only selecting a preset replaced them.
- **Change (1.4.4):** a user selection of "No device" sets the four channel offsets back to 0.0 dB. The main send and
  return trims and LINK (host parameters) are not touched. A project restore is not a selection: it keeps the offsets the
  project saved. Selecting a preset again applies that preset's defaults as before. Manual chapters 6 and 10 say so.
- **Verified:** a new unit test (preset offsets, then "No device" gives 0.0 dB, then the preset again gives them back); full
  unit suite, see the commit message.

## #14 – Hardware insert goes silent after undo/redo during playback

- **Reported:** 2026-12-04 in the REAPER forum thread (Windows 11, RME interface, REAPER). After undo or redo while the
  transport plays, the audio through the hardware insert cuts out and stays silent until play is pressed again or the
  loop wraps. ReaInsert shows the same behaviour.
- **Symptom:** permanent silence on the insert's return after a short interruption of REAPER's audio processing.
- **Root cause:** the engine fixes the mapping from project position to hardware slot once per segment (play start, seek,
  loop wrap, latency change). During an undo REAPER's UI thread holds the project lock: the track's processBlock is
  skipped for several device cycles while the audio hook keeps running, and the play position does not advance.
  Afterwards processing resumes at a contiguous position, so no new segment starts, but the host's position is shifted
  against the hardware by an amount that need not be whole buffers (measured live: 568 samples at B 256). Beyond the
  two-block margin, the frames of a cycle reach the hook after their slot has passed: either all of them (total silence)
  or a part of each cycle, while the rest still hits (a hole of a few dozen samples per cycle, heard as crackle; measured
  56 of 256 frames late per cycle, forever). A one-cycle stall is absorbed by the margin. If the host catches up by
  processing the missed blocks, nothing is lost.
- **Fix (1.5.1):** the hook counts consecutive cycles in which any frame arrived after its slot. After two such
  cycles in a row it asks the processing thread for a new segment, which re-anchors through the existing path like a loop wrap (one
  block of burst). The diagnostics LOOP line gets a `resync=` counter. Result in the simulation: the output is exact again
  right after the resync, with R samples of silence (the return latency, the same limitation as at a loop wrap) around the
  point where the stall ended.
- **Verified:** new unit tests with a simulated host stall (block sizes 64, 256, 1024; stalls of 3 and 10 cycles: exactly one
  resync and bit-exact output after it; a one-cycle stall and a stall with host catch-up: no resync, no change; a chain of
  two instances; a stall plus a short block leaving a partial lag of a fraction of a block; no allocation on the real-time path);
  unit 450 on macOS (debug, release, ASan, TSan) and Windows. Live, new scenario `f4_transport_undo_playing` (four
  undo/redo pairs while playing, signal checked after each): Windows, RME Babyface Pro, REAPER 7.85, B 256 – 1.5.0 FAIL
  (silent from the first redo to the stop, late drops climbing), fix PASS (10/10 signal checks, one resync per action);
  regression on the same bench PASS (transport 4/4, PDC 9/9, render 26/26, faults 8/8). macOS, Apollo, REAPER 7.84, B 128 –
  undo and transport 4/4 PASS, measure 13/13 PASS on direct loops (SSL EQ L/R as the two mono devices: the ADAT loops
  measured 599–601 between runs that day, a bench fault, also seen on 1.3.0). Apollo PDC, render and faults not run on the
  rearranged layout (the analysers assume the standard device table).
- **Reporter's log (2026-12-04, 1.5.0):** Windows, REAPER 7.86, RME MADIface USB, 44.1 kHz, B 256, NovaInsert on the MASTER
  track, loop locked (`seg=1 lag=1024 late=0`) for 23 s; then every frame late (`late` rising exactly as fast as `send`), no
  new segment, silent for 16.4 s until the stop. The fully-late case above; covered by the fix (re-anchor after two cycles).
  No PDC, device or rate change in the window. An earlier session in the same log on a Fireface (output 29 not on that
  device) correctly stopped at CHANNEL_NOT_DELIVERED (state 7, reason 29): not part of this bug.

## #15 – "No signal returned from the hardware" at ASIO buffers above 512

- **Reported:** 2026-12-10 in the REAPER forum thread (Windows 11, RME Digiface). Measuring failed with "No signal returned
  from the hardware" at buffers above 512 and worked at 512 and below.
- **Root cause:** the engine zero-fills the first device block of the capture (its pre-processing ran before the probe
  latched). The measurer took its noise floor from the click's 960-sample pre-silence at the start of the capture. At
  buffers of 1024 and above that whole window lay inside the zero fill, so the noise estimate was zero, the arrival
  threshold dropped to its -60 dBFS floor, and noise on the return closed the window before the click came back
  (NoReturn on stereo, LowSnr on mono).
- **Fix (1.5.3):** the noise floor is taken from the pre-silence length of real return after the first device
  block, and the arrival search starts there. No loop returns a sample within one block, so nothing is skipped.
- **Verified:** two new unit tests with the real engine, measurer and correlator (loop 2B+56, -70 dBFS RMS noise on the
  return): before the fix B 1024 stereo fails NoReturn and mono LowSnr, after it buffers 64 to 2048 lock.
- **Related:** open bug #9 has the same symptom (NoReturn on a TC Konnekt x32); it may share this cause if that report ran
  at a large buffer. Not confirmed.

## #16 – Effect mode: the outboard tail is cut off at Stop
- **Reported:** 2026-12 (Windows 10, TC Electronic Konnekt interface, hardware reverb through NovaInsert): with ReaInsert a reverb tail
  rings out after Stop; with NovaInsert all sound stops at once. Owner's ruling: in Effect mode the tail must not be chopped off
  (manual chapter 11 already promised it).
- **Root cause:** `SlotLoopEngine::process` zeroed the output and dropped the running segment on every block with the transport
  not playing, in both modes. REAPER keeps calling processBlock while stopped and the hook keeps delivering the hardware return
  every cycle, so the tail was arriving at the plug-in and was thrown away.
- **Fix (1.5.4):** new `SlotLoopEngine::setTailOnStop` (set from the MODE parameter every block, one relaxed atomic). With it on, a stopped
  block after a playing one runs on a virtual position that continues where the last playing block ended: the segment stays
  alive, the return keeps flowing, the samples in flight at Stop come out bit-exact (no click, no gap), the send carries what
  the track feeds (normally silence). Starting play again re-anchors through the normal segment start (the inherent gap, then exact,
  as before). A stopped block never counts as a stable cycle. Insert mode is unchanged: silence when stopped. An Effect
  instance that never played since its segment ended is silent as before.
- **Verified:** four new unit tests (in-flight samples exact then silence at B 64/256/1024 and replay re-locks; a decaying analog
  loop keeps ringing; Insert stays silent; Effect never played stays silent), failing on the old logic. Live test on the Windows bench
  not run (machine unreachable at the time).

## #17 – Re-enabling a high-latency plug-in while playing leaves the insert silent
- **Reported:** 2026-12-06 in the REAPER forum thread: bypassing any FX while playing cuts the insert until play is pressed again.
  Not reproduced with REAPER's own plug-ins (ReaEQ, ReaFIR) on 1.5.0 and 1.5.1; reproduced on 2026-12-08 on the Windows bench
  (RME Babyface, B 256) with iZotope RX 8 De-click (reported delay 31931 samples) on the master.
- **Root cause:** re-enabling a plug-in with a large reported latency grows the host's lead over the hardware by that delay with no
  playback position jump. The sends only wait in the send ring and still hit once the want catches up, so the hook sees nothing late
  and the BUGS #14 resync never fires. The returns, tagged by send slot, come back behind the want that `process()` asks for and every
  one is dropped as stale: silence until play was pressed again or the loop wrapped. (1.5.0 recovered by itself on re-enable; 1.5.1
  handled the bypass but not this direction.)
- **Fix (1.5.5):** `process()` counts blocks that drop returns of the current segment as stale and get no hit; `kResyncCycles` in a row
  make the next block start a new segment (the same path as a loop wrap, counted in `resyncs`). A block with a hit resets the count.
  In Effect mode while stopped (the tail on stop of BUGS #16) the resync never starts a segment, so the tail is not cut.
- **Verified:** unit tests `slot_loop_resyncs_after_host_lead_grows` (B 64 and 256, growth 640, 401 and 31931 samples: bounded silence, then
  bit-exact, lock re-established) and `slot_loop_effect_free_run_never_resyncs_on_a_grown_lead` (fails on the unguarded logic); live on the
  Windows bench: `f4_transport_fx_bypass_*` scenarios with ReaEQ/ReaFIR, Valhalla, iZotope RX 8 De-click (see VERSION.md 1.5.5).
