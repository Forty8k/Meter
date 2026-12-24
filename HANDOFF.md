# meterDARK + meterDARK Analyser: handoff (19 Oct 2026)

Owner: Forty8k (Windows, works at 48 kHz, listens via Tidal at -14 LUFS). Library ~2,900 tracks, mostly 96 kHz 32-bit WAV
(E:\Media\Reference Mixes / D:\AUDIO\REF Mixes). Explain things plainly, keep his own label words, no builds without his go,
never merge into `main`, never hand-edit generated files.

## LATEST: 24 Dec 2026, Meter 0.6.5 (Opus 5.6)
- chris/0.6.5-e006fcd added, generator run: Current.h on 0.6.5, kChrisVersion 605, VERSION 0.6.5.
- Chris's 0.6.4 / 0.6.5: the grade is ONE NUMBER (1 best, blank from 1000 up), no letters. meterDARK follows with `numberOnly` (chrisVersion >= 604) in AirwindowsUI.cpp:
  - "tone + / punch - / detail" instead of letters: + = furthest behind, - = furthest ahead (takeScores).
  - his three black lines with their new formulas; still white with body, yellow when thin (= earning little), never hidden. The 0.5.7 `brightCut` rule is gone in his code,
    so it only applies to 0.5.7 - 0.6.3.
  - his score trace on the top bar (backK / backP), score bars and "match" glow at the moving line (softer than his, clipped to each meter), and the new nub
    (height = the number, 40 and worse rests at the bottom instead of leaving the screen).
- Older nub styles merged into one (0.6.3's look for 0.5.9 - 0.6.3). Unused letter-grade members removed.
- Seen in an off-screen render (4 test signals, 5 window sizes); not yet on his screen.

## Upstream versions so far (what each changed)
- 0.5.7: slew line thinned for ear-splitting highs; meterDARK keeps it and turns it yellow. 0.5.8: number only with an A balance (up to 99).
- 0.5.9: number for nearly every track, score nub. 0.6.0: always a number, "+" for a steady build. 0.6.1: harder to stay at 1. 0.6.2 / 0.6.3: nub drawing only.
- Last version with letters: 0.6.3 (`python3 tools/make_chris_layer.py 0.6.3-4c95e18` builds meterDARK on it).
- New versions are brought in by hand when he asks (the update workflow is disabled). Use the release TAG for the number.

## Repo (GitHub Forty8k/Meter, fork of Airwindows Meter)
- `meterdark` = the meterDARK plugin. CI "Pamplejuce": Windows + Linux must pass (macOS always fails on signing, ignore).
- `analyser` = the Analyser app in `analyser/`. CI "meterDARK Analyser": build, selftest, level test, replay test,
  command-line end-to-end, snapshots, auto release `analyser-b<run>`.
- Chris Johnson's code is never edited. Generators wrap it: plugin `tools/make_chris_layer.py` -> `source/chris/`;
  analyser `analyser/tools/make_original_scorer.py` -> `analyser/src/gen/`. Upstream sources: `chris/<ver>/`, `analyser/original/<ver>/`.
  New Airwindows versions drop in this way: the plugin stays a skin on top.
- `gh` works with REST only (`gh api ...`). `git push` prints a "repository moved" warning (harmless).
- Every new setting: 0 / off = stock Chris, except the 96 kHz rate which is on by default (his choice).

## meterDARK (plugin) - what it is now
- Skin over Chris's Meter 0.6.5 (0.5.5 to 0.6.3 also kept; `python3 tools/make_chris_layer.py <id>` picks another): dark mode with correct colours (including 0.5.6's new lines),
  per-meter tone bars with coloured playheads, legend on the main tone bar, display-only peak and slew trims (0 to -24 dB, never touch scoring).
- Fixed: grades depended on window size -> scoring always runs at the default 1058x698 meter area, off screen.
- Fixed: identical audio at different sample rates graded differently (Chris's slew = sample step x rate, peak = highest sample).
  Chris's loop now gets a scratch copy of the audio converted to an anchor rate: tune "rate" off / 44.1k / 96k, default 96k.
  Host audio is never touched. Resampler: `source/Resampler.h` (identical copy in `analyser/src/Resampler.h`).
- Level modes in tune: original (default) / normalised (input at -14, score as if at -11 LUFS) / mix (floating gain, -1 dBFS ceiling,
  8 s hold, 20 s release, max +24 dB). Display always shows the real level (gain removed again).
- Grade shows a single `*` when it is not exactly Chris's stock grade (Detail tune ticked, a level mode on, or audio being converted).
- Presets/projects version 9 (older ones load with 96k on).
- HINTS (dark / bright / squashed / headroom / light / heavy): made level-independent (gates relative to the track's own ceiling),
  but the readings still aren't right. He's leaning towards removing them, reclassifying what each meter can really show, and rebuilding simpler.

## Analyser (app) - what it is now
- Add tracks: scans audio with every Meter version's own loop at the file's rate plus 44.1k and 96k (capture 1.2).
  "Rescan library..." upgrades old tracks (resumable). His rescan was in progress; 48k tracks need it before their 96k readings exist.
- Library: always shows 96 kHz readings (no rate or level pickers; a track not rescanned yet shows its own readings).
  Columns, own columns, CSV import, duplicates, grade sort (Chris's order with full tie-break: bonus, letter value, hidden bonus,
  authority+power+detail, name). Filters dialog: conditions, saved named sets, "Lab uses the filtered tracks",
  default exclusions (<60 s, >10 min, < -25 LUFS, no grade), one copy per song. Stored in filters.json.
- Lab: meterDARK hints simulation (mirror of the plugin maths in `LabHints.cpp`), Level test, "Set triggers from the library",
  original-scoring experiment (Re-score library), "Export to meterDARK".
- Engine still has level-mode grading (`Library::levelGrades`, CLI `--levels`), unused by the screens.

## Known problems / open
1. Grade filtering is too crude. A grade like `30-Abbd` is: bonus number (1-80, lower better, often absent), overall letter
   (A best ... Z), then authority / power / detail. Each sub-grade is ONE ordered scale: lowercase s (little) ... a (plenty),
   then capitals A ... J/K (exceptionally strong). Filters should treat each part as its own ranked field (e.g. "Detail at least b",
   "Power capital", "bonus 1-40"), not as text.
2. "Export to meterDARK" seems to do nothing visible. It writes `%APPDATA%\meterDARK\lab-tuning.xml` (constants, read live)
   and `defaults.xml` (trigger values, ver 7). Paths match the plugin. Suspects, not yet checked: default preset only applies to NEW
   instances (an open project keeps its own tune values); the exported settings may be ones with no visible effect; version handling.
3. Hints need a rethink (see above).
4. Chris's own reference rate and loudness are unknown (96k and -11 LUFS are assumptions).
5. He has a new idea for the Analyser library (to be discussed in the new chat).
