# meterDARK + meterDARK Analyser: handoff (19 Oct 2026)

Owner: Forty8k (Windows, works at 48 kHz, listens via Tidal at -14 LUFS). Library ~2,900 tracks, mostly 96 kHz 32-bit WAV
(E:\Media\Reference Mixes / D:\AUDIO\REF Mixes). Explain things plainly, keep his own label words, no builds without his go,
never merge into `main`, never hand-edit generated files.

## Notes for the next build, from his review on 1 Jan 2027 (DO NOT BUILD until he says go)
1. The word under "hit target" misled him twice. (a) It said squashed in blue while punch was balanced: the word, the ring's colour and the number judge everything since the last double-click, the section bars only the last few seconds, and nothing on screen says so. (b) Later squashed, bright and steady were all lit, but the word shows only the worst (`Grade::furthest`).
   Proposed to him (no answer yet): every section past its edge over the song gets its own word and colour, worst first, under a small "song so far"; while the number is 70 or better "on target" in white comes first and the ring is white, with the leanings dimmer under it. The section bars stay the live view.
2. BUG: the readouts can say "balanced" while that section is lit (his picture: tone and foundation). `updateHints` keeps a section lit until it is `keepWeight` (0.04) back inside its mark; `paintReadouts` (CubeView.inc) works it out again without that. Use `hintState` for the live rows (parked is fine as it is).

3. His idea: how much of the song is green, blue, red and yellow, shown on the Hz v tone map (its up and down direction is already warm to bright). Reason: bright moments are good (the lead parts), but without warm ones under them a mix is harsh; warm without bright is dull. Proposed (no go yet): four shares down the side of that map over the song since the last double-click (a parked focus: that part): green, blue, red BEFORE the yellow line, past the line. By dot colour, so all four add up to 100; the red AREA on the tone map depends on level and is a little different. A share outside the middle 70% of the hits is lit, otherwise quiet. New name for the map suggested: "blend".
   Hits' middle 70% (typical): green 3 to 28% (10), blue 49 to 78% (65), red with yellow 6 to 39% (19), past the line 0 to 7% (1). Examples: Dance at My Funeral green 6 blue 77 red 17; All Too Well 24 / 62 / 14; Shake It Off 5 / 56 / 39; Umbrella 1 / 41 / 58.
   NOT for the grade: hits have LESS green than never charted (typical 10 v 20%), and warm and bright together tell them apart no better than luck (52%); added to the grade it only lowers it (72.4 to 71.6 or less).
4. Readouts neater: drop the "in the hits" line (his). Proposed: also drop punch / foundation / tone, which repeat the section bars (that removes the bug in 2), and move the highs to the shares on the map. Left: the time it covers, box volume, the three spreads.

5. NAMES (his, 1 Jan 2027; still deciding, so "blend" in 3 is on hold). Starting names for the next build: the slew against peak map, "tone" today, becomes "slew"; the Hz v tone map becomes "tone". Every section's name can be changed on screen (double-click the name, the same small box as a hold's name; empty = back to the starting name). Kept in the settings file for every meterDARK 3D on the PC, not per project, so a name on trial sticks.
   In the code: sections are already numbers (kName[0..2]: 0 = zero crossings, 1 = peaks, 2 = slew), only the Hz v tone map has none (make it 3, cube 4). ONE table of names, and everything on screen reads it: title, cube sides, grade popup (MeterView 995-999), readouts ("tone spread"), tab pictures. Saved settings, holds and the hit target files never hold a name. Words in the swing bars (steady, wild, warm, bright and so on) stay as they are. The Analyser still writes its names in about 80 places (labels and file columns): on screen they should follow once he has decided; column names in files stay.

6. THE READOUTS PANEL (he liked the sketch of the four shares and asked for a mock-up of the panel, 1 Jan 2027). The shares go HERE, not on the map: a standing bar of four colours with past the line / bright / balanced / warm and their %, over the song so far. Under it the three spreads over the dots on screen, each a short bar with the hits' middle 70% shaded and a mark where the music is. "low" or "high" beside a number outside the hits' range. Box volume goes (his doubt: a random number, and there is no box any more; it is only the three spreads multiplied).
   Hits' middle 70% (typical) at 4 s: Hz spread 0.54 to 0.91 octaves (0.68), dB spread 1.7 to 4.2 (2.8), tone spread 3.1 to 5.1 dB (4.0). At 2 s: 0.52 to 0.87, 1.6 to 3.9, 2.9 to 5.0. At 8 s: 0.56 to 0.94, 1.9 to 4.4, 3.2 to 5.3. The range has to follow the time of the dots. Same formula as `measureCube` (standard deviations). Not for the grade: hit v never charted 57 / 41 / 46%.

7. CHANGES TO 6 after his next message (1 Jan 2027):
   - Hz spread and dB spread GO too. He asked whether they are foundation and punch again: yes (over the library 0.87 with the foundation bar, -0.95 with the punch bar).
   - TONE SPREAD stays and grows: he calls it tonal contrast and wants to see and raise it. It is new information (0.00 with loudness, -0.14 with the warm / bright bar). Proposed: the Hz v tone map, which has no swing bar, gets one: even - balance - varied; balance and ends from the hits of the chosen genre and years.
   - EVERYTHING in the readouts follows the time of the dots (his): 4 s, 30 s, whole song, a parked part. The slew map's own line under it ("highs: x% past the line") stays the song so far, as it is what the grade idea uses.
   - So the hits' ranges must follow the time as well. Tone spread, middle 70% (typical): 2 s 2.9 to 5.0 (3.9), 4 s 3.1 to 5.2 (4.0), 8 s 3.2 to 5.3 (4.2), 16 s 3.3 to 5.5 (4.3), 32 s 3.4 to 5.6 (4.4), whole song 3.8 to 5.9 (4.8). The four colour shares are only known for whole songs: the Analyser has to measure them at 2 to 32 s too (from the stored windows), then he runs it and sends the file. Until then no "low" / "high" on the shares at short times.
   - His bet, the very best tracks have a lot of it, tested: NOT the most. Hits are in the middle (typical 4.0, never charted 4.4); 705 songs from the NME and Rolling Stone lists 3.9. By style: rock 3.5, hip hop 5.1. Top of the hits: Royals 8.5, bad guy 7.5, Billie Jean 7.4, Seven Nation Army 7.3. Bottom: Mr. Brightside 1.9, Paradise City 2.0, Teen Spirit 2.2. But hits that stayed long beat short-lived ones of the same years and genre, more so the longer the time: 2 s 51%, 4 s 52, 8 s 54, 16 s 54, 32 s 56, whole song 60 (each +-5; 260 against 259 songs). One of several comparisons tried: a hint, not proof. Not for the grade yet.

8. TIME SLIDER at the top of the readouts (his, 1 Jan 2027), where "live, last 4 s" is now: 2 s to the whole song. The punch window stays as it is. Both move the same setting (`look.len`, and `trail` for the steps), so dragging one moves the other; a double-click goes back to the usual time; parked: it shows the part and its edges, and a drag changes its length. "dots: 4 s" in the bottom right corner then says the same a third time: leave it out in the cube view (keep "back to live").
9. CONTRAST ACROSS THE SONG (he: this is what the shape hunt was about, a warm verse into a bright chorus). Whole-song contrast split into inside 32 s parts and between them, hits that lasted v short-lived ones of the same years and genre (260 v 259, each +-5): tone between the parts 60%, inside them 56; Hz between 45, dB between 51. So it is the change of TONE from part to part, not of pitch or level; the shape test mostly looked at Hz and dB and at hit v never charted (tone between parts there: 45%). Still one of many comparisons: a hint. Hits' middle 70% of the difference between parts: 0.0 to 2.6 dB, typical 1.4.
   Proposed: one line under the contrast, "across the song", from 32 s parts since the last double-click (needs a minute and a half of music), outside the grade.

10. CORRECTION TO 9 (same day): most of that result was intros and endings. From the arrangement file (2,326 songs, tone of every half second), lasting v short-lived hits of the same years and genre: 16 s parts 62.5%, without the intro, the ending and quiet gaps 55.4; 8 s 60.8 to 55.3; 32 s 57.1 to 54.4 (each +-5). So a slight lean at best. Mr. Brightside was a wrong example: its 3.7 came from the filtered start and the fade, the song itself is steady (16 s parts 0.7 dB, place 26 of 100 hits). Real ones: bad guy 3.3, Creep 2.6, All Too Well 2.4, Smells Like Teen Spirit 2.0. Hits' middle 70%: 16 s 0.6 to 2.0 dB (1.0), 8 s 0.7 to 2.2 (1.2).
    So "across the song" must leave out quiet moments (9 dB or more under the usual loudness) and the first and last 10 s of music (live: the first 10 s and anything that fades). Shown as a strip: one block for every 8 s, height and colour = its average tone. Display only.
11. White box and white tone line in the cube: he never uses them, they GO (with their switches). Instead one switch, "cloud", off to start with: the dots on screen as the same soft density cloud the holds have (`Hold::blob` drawing, filled from `shown()`), in place of the dots or with them. The thin "cube" strip under the balance bar is drawn from box volume (`paintStrip`): its line loses its meaning with the box; proposed: the strip becomes the tone strip of 10, or goes.

12. THE READOUTS PANEL AS AGREED SO FAR (1 Jan 2027, 12:04; replaces the layout in 6 to 10 where it differs). Top to bottom:
   a. the four colour shares with the standing bar;
   b. three bars together, as he wants all the numbers in one place (so Hz and dB spread STAY): foundation (steady to wild) with Hz spread in octaves, punch (dynamic to squashed, so the dB scale runs backwards: a big dB spread is on the left) with dB spread, tone (even to varied) with tone spread. Hits' middle 70% shaded for the time chosen, the end word lights when outside it;
   c. the time slider, directly above the strip;
      SMOOTH, no steps (his, 12:07): `look.len` is in single windows already. Logarithmic travel (2 s to the whole song, so short times get as much room as long ones), the value shown as 4.7 s / 1:12, Shift = finer, double-click = the usual time. The hits' zones slide between the measured lengths (interpolate on log time). The strip is drawn per pixel column from running sums, not as blocks that regroup, so nothing jumps while it zooms.
   d. the tone strip, which ZOOMS with the slider: 2 s at one end, the whole song at the other. The plugin has a moment every 0.043 s, so at 2 to 4 s it can show single hits; at most about 48 blocks, then averaged. Only at whole song: "across the song" and its dB, intro / ending / quiet parts faint and not counted.
   The names of b and the map titles come from the one list in 5. Everything follows the slider, the punch window is the same setting, and a parked part shows that part.
   Hits' middle 70%, 2 / 4 / 8 / 16 / 32 s / whole song: Hz 0.52-0.87, 0.54-0.91, 0.56-0.94, 0.58-0.97, 0.60-0.99, 0.65-1.02 octaves; dB 1.6-3.9, 1.7-4.2, 1.9-4.4, 2.1-4.6, 2.2-5.0, 4.2-7.2; tone 2.9-5.0, 3.1-5.1, 3.2-5.3, 3.3-5.5, 3.4-5.6, 3.8-5.9. These are song averages: a single moment swings more, so check how often a hit's own moments fall outside before the words light.
   The whole-song dB spread counts intro and fade: leave those out there as well, in the meter and in the hits' range.
   The thin "cube" strip under the balance bar: goes, now the tone strip is here (say so to him when it is built).

13. THE TWO BARS AT THE TOP (his question, 12:08: no idea what the cube one does, not sure the balance one adds anything; do they show the grading?). Answer: cube strip, no (box volume and average tone): goes. Balance bar: Chris's own, colour = his mix of the three sections; with the hit target only its black line is used, a small part (how much it swings, and how little it keeps climbing); the colours not at all.
   Proposed, no answer yet: with the hit target on, ONE bar "grade" in place of both, in step with punch below: its colours are the sections lit at that moment (foundation green, punch blue, tone red, side by side when several are, dark when all is well), its line is the grade so far. That also answers his point that only one fault is named. With Chris's grade chosen, his balance bar stays as it is. Fewer bars = more height for the maps.

## 31 Dec 2026, evening: THE HIT TARGET IS A RANKING (see HitTarget.h; the figures are in the notes of branch analyser)
- 1 to 100 = how many out of 100 hits are closer; on target up to 70 (mdhit::kEdge); an even scale in the grade column (Y in MeterView.cpp), and the trend arrow counts points instead of ratios (updateGradeDot). Chris's grade keeps its own scale.

## 31 Dec 2026: THE BLOB IN THE HIT TARGET (Opus 5.6)
- HitTarget.h and the generated HitBlob.h are the Analyser's (branch analyser, which holds the research and the generator). NOT the same as in branch meterdark, which keeps the older number until he has tried this one here.
- Checked on four files: the same number as the Analyser on each (13, 19, 26, 15). One reading takes 0.0004 ms.

## 30 Dec 2026 (noon): MOVEMENT IN THE HIT TARGET (Opus 5.6). HitTarget.h is identical in both branches; it now includes LevelMatch.h.
- Readings: foundation, punch, detail, swing, build, beat, top (peaks went out). `Live::beat()` works them out window by window; --hit-test checks them against songFeatures (beat_strength / _x2 / _x4 averaged, peak_p90).
- move = .65 beat + .35 own swing + .70 min(top, 0) - .20 build (in zone units, -1 / +1 = the edges); lack = clamp(1 - move, 0, 4); off = sqrt((balance^2 + 2 lack^2)/3)*size, size = 72% of the hits inside. Joins in between 60 and 150 s.
- On the user's library: 63.6% (search half 65.4, kept aside 62.2 +-4.3) against 56% before. Weight 1:2 between the halves is a compromise: more movement gives +0.5 points but lets hip hop into rock's zone.
- top (peak_p90, level-matched) goes with loudness (.83 with LUFS), still 56-57% with loudness taken off. Capped at the middle of the hits so a limiter earns nothing.
- Files: hit-readings.csv key "2:" (everything is measured again once, now with quickTrace: well under a minute); hit-target.csv for meterDARK is version 2, an older meterDARK ignores it and an older file makes a new meterDARK use the built-in target. Both apps have to be updated together.

## 30 Dec 2026: foundation's oval, the wide map, genre (Opus 5.6). Branch meterdark.
- The bar on foundation's map is an oval now (while tuning): `mapShape()` = mean and mean absolute deviation of the last 5 s of dots, sideways as the foundation bar measures, up and down as the punch bar does. Drawn at 2x that. The two rings are the marks of those two bars, so they follow years, genre and hintLAB. It changes no reading and no grade.
- viewMode 2 = "wide map": both maps over the whole width under each other; `Layout::wide`. Their colour bars run in time, in line with the balance bar. Folding is shared with the map view.
- Genre: `hitGenre` / `hitGenreName` ("" = all; else mdhit::genreGroup()). Offered: genres with 50 hits or more in the file from the Analyser (`mdhit::genresOf`). Saved with the project (awm_hitgenre) and the default (hitgenre). HitTarget.h is identical in both branches.
- The menus cannot be opened in the headless test program (X error); they were checked in the standalone.

## 29 Dec 2026 (evening): THE HIT TARGET in the grade column, and swing bar limits from the hits (Opus 5.6). Branch meterdark.
- A click on "grade" (top right) shows the hit target instead of Chris's grade; a click on the years under it opens the menu. Off by default. Mode and years are saved with the project and the default preset.
  "listening" until 15 s of music, "settling" (dim number) until 90 s, then inside / steady / wild / dynamic / squashed / warm / bright.
- `HitTarget.h` is THE SAME FILE as analyser/src/HitTarget.h (change both together). `HitLimits.h` = the Analyser's file (hit-target.csv, checked once a second) and the swing bars' limits. No file: the built-in target.
- Fed in PluginEditor::idle once per window: the real values, plus Chris's own peak score (what his paint adds to outputB, / 1.268), blackLine and cumulativeUp / durationUp. His code is untouched, the generator did not change.
- Swing bars: factory limits = the middle of the hits' zone, ends = zone edges plus fixed margins (hitlimits::apply), broad: in 4 of 5 hits at most a tenth of the song goes past a mark. A bar that still has its factory
  limits follows the years (`hitBars`, saved); one he set himself stays; hintLAB wins while its file is there, and when that file goes away the bars go back to the hits' limits. Preset / project version 17.
- Checked: plugin = Analyser on 3 full songs (all six readings and the number); Chris's grade = the Analyser's matched grade; save / load / old project / hintLAB in and out.

## 29 Dec 2026: numSize, numPower and build below 0 reach the plugin (Opus 5.6). Branch meterdark.
- Same three rules as the Analyser's generator (GRADE_RULES, MdParams, applyGradeLab). numSize = powers of ten (0 = stock), numPower = range around 100 (1 = stock); neither changes which song beats which. Defaults = Chris exactly.

## 28 Dec 2026 (night): the standalone window has minimise, maximise / restore (Opus 5.6). Branch meterdark.
- JUCE's StandaloneFilterWindow only asks for minimise + close. PluginEditor::parentHierarchyChanged switches the maximise button on, NOT at once but with callAsync: during the window's construction it
  leaves the window 134 x 134. JUCE and Chris's files are untouched; in a DAW nothing changes. While maximised the saved size stays the one from before.

## LATEST: 28 Dec 2026, gradeLAB's new settings reach the plugin (Opus 5.6)
- GRADE_RULES + MdParams + applyGradeLab: gainPeak, gainSlew, gainBass, matchPower, buildPower, spreadPower (0.6.4 on). Defaults = Chris exactly; a grade-tuning.xml without them leaves them there.
- The tuning itself lives in the Analyser (HitLab, see HANDOFF.md on the analyser branch).

## 27 Dec 2026 (afternoon), detail reads its own dots; the detail map stands still (Opus 5.6)
- His hintLAB showed detail at exactly .50 for nearly every track: the reading needed the RMS line stored since Meter 0.5.6 and most of his library is older. "Set from my library" then gave detail distances of .02 and pinned the plugin at dull.
- Detail (both apps, identical) = the average of the dots: 40 log(slew / .9454 peak), louder windows counting more, same speed and gate as foundation. Needs only PEAK and SLEW, so every stored track has it. 0 dB = blue dots.
  Settings renamed `toneCentre` 0 / `toneRange` 12, so the bad brightCentre / brightRange exports are ignored. Preset / project version 16 restarts tune4/5/18. He must press "Set from my library" once more.
- Detail map: fixed scale, 24 dB either side of a blue dot (`toneSpan`). The drifting `toneShift` is gone (he saw the whole cloud shake sideways). Overshoot = one fixed, faint line, no longer cut out of the dots.
- Names: dull -> warm, static / busy -> tame / wild -> STEADY / WILD (his choice, 27 Dec evening: it says what the bar measures, a sub that holds its place, without calling it weak).
- Foundation map: from 20 Hz; its right edge (`pitchTop`) is 1.3 kHz until you drag the Hz scale under it (220 Hz to everything; the place you hold stays under the mouse; double-click = usual). Beyond an edge the dots pile up. His idea. Saved with project and default. Held shapes are kept on the whole scale. Above 1 kHz only soloed bright sounds show: noise and hats read 2 to 5.5 kHz.
  Both maps go down to silence (were -36 dB). 50 Hz hum at -50 dB and DC at -40 dB show in silence, NOT under music: that would need its own measurement (offered: a small warning light).
- dB scale of both maps (`mapTop`, `mapBottom`, always together): drag it. Upper half moves the top (down = headroom, +24 dB at most), lower half the bottom (down = the quiet end drops away). The held level stays under the mouse, double-click = usual. His Skrillex "Tears" goes well past 0 dB.
  Saved with project and default. Held shapes cover 0 to +12 dB on a 64 grid (text version 3; version 2 still opens).
- The area past the overshoot line is shaded red outside tuning (his idea; while tuning, red = where the bar lights bright).
- Tried and dropped: softer, fainter old dots in "dots: all". "Tears" lights steady (then called tame) in the drop although it feels huge: the sub holds one place. What foundation should measure is still settling in his mind.
- DOTS (`trail`, marker above "tune", map view only): how long they stay. 1 / 2 / 4 / 8 / 16 / 32 bars or all; 2 / 4 / 8 / 15 / 30 / 60 s or all when the host sends no bars or the time scale shows seconds. Drag up or down, double-click = 4 bars / 8 s. Saved with project and default.
  The maps now read `mapLog` (every window since the start, up to an hour), not the timeline's columns. "All" draws older dots once into `mapLayer`, last 2 s on top. Lost when the window closes, like the timeline.
- The white ring only shows while tuning (he: not adding anything useful). Held shapes from the first map build are dropped (text version 2).
- He loves the foundation map: reads compression, dynamics and the level of quiet sounds from it.
- Known: the e2e replay check compares a grade from a 16-bit copy with the exact one; with its random noise file it can differ now and then (seen once, same before this change).

## 27 Dec 2026, the MAP view (Opus 5.6), designed with him over many mock-ups, built on his go
- `viewMode` 0 timeline (default, unchanged) / 1 map: buttons at the top of the grade column. Own folding (`mapFolded`). `layout()` gives each section its own x0/x1 there; a folded map becomes a full-width row.
- `mapDot` / `mapRing` / `paintMap` in MeterView.cpp. One dot per window (left and right only when they differ), 8 s fade. Height = punch's own scale (square root of the REAL level). No time on the maps.
- DETAIL ACROSS: a dot is a window's peak brightness (slew against peak), the swing bar reads average brightness (beam against rms); the gap between them runs from 13 to 28 dB between songs. `toneShift` learns it
  (about 15 s, loud windows) and is taken off, and the map is centred on the bar's balance point. So ring = swing bar EXACTLY and the tuning zones are true; blue dots need not sit on the centre line.
  Idea for later if that confuses him: let the swing bar read the dots' own brightness instead (needs LabHints changed too, and a new fit).
- FOUNDATION: ring = moveMean, tuning gauge = the reading and its marks in moveRange units, both sides of the ring.
- Overslew: red at 0 dB over, solid yellow at `overDb` (12; tuning: drag the yellow words, double-click = 12). The full scale line is cut out of the dots only, so it shows where something crosses it (his idea).
- HOLDS (30 Dec 2026, his idea): eight named, coloured slots in a row under the balance bar (`paintHoldRow`, `Layout::holdY/holdH`, only while a map is open). Left click on an empty slot = `takeHold` + the names menu (`PluginEditor::nameHold`),
  on a filled one = show / hide; right click = rename, hold again, clear; "clear all" asks through a one-line menu. A hold keeps EVERYTHING since the start or the last double-click (`mapLog`), however short the dots stay on screen: he wants a 2 to 8 s tail and the whole part in the hold, and double-clicks when he changes solo. (It took the last 70 s at first, then for an hour only the dots on screen.)
  Each is two 64 x 64 grids as text (foundation on its whole Hz scale, detail; heights 0 to +12 dB), outlined by `outline()` (90 % and the densest 60 %) and drawn once into `holdLayer`. Saved as `awm_holds` = "slot shown name(base64) 3:grid;...", project only. An old `awm_hold` goes into slot 1.
  A text box opened from a menu does not get the keyboard by itself: `typeInto`.
- Strips under the maps' swing bars = the same history squeezed in (hidden while tuning). Nothing scored changes: grades identical, timeline pixel-identical but for the new buttons.
- NOT built: auto mode.

## 27 Dec 2026, Meter 0.6.8 (abb9b21, tag v0.6.8), Opus 5.6
- chris/0.6.8-abb9b21 and analyser/original/0.6.8-abb9b21 added, everything generated, kChrisVersion 608. Audio code unchanged since 0.6.5 (same stored windows), only his scoring and looks. 0.6.7 skipped (looks only).
- Checked: dynamic song 15, squashed 72, the same 0 to -12 dB, at every window size and with extra redraws; plugin = Analyser (matched) on 14 test songs, exactly.
- Regrading a library replays every window through his whole paint: about 14 ms per second of audio, times 4 (file rate, 44.1k, 96k, matched). His 4000 tracks: an hour or two on 8 threads.

## 26 Dec 2026 (evening), first feedback on the new layout + hintLAB for the new swing bars (Opus 5.6)
- Built on 26 Dec, late evening, on his go.
- Plugin: colour bars look like the Analyser's (dark, lit in the section's colour while ahead; folded = tinted line on top). The grey-for-behind idea is dropped: he read it as a fault.
- Rate and level are fixed: always 96 kHz, always level-matched. No controls; tune 13-16 are retired (ignored in old projects). His screenshot had "level original" clicked by accident.
- The line on the balance bar is no longer the grade. The grade is Chris's running total since play: it opens flattering and settles worse (90 to 190 on looped music) so the line always fell.
  It is now `dataBalance`: his per-window balance (backK), smoothed over about 2 s. The grade itself stays in the right-hand column; from 1000 up it shows 999+ (Chris leaves it blank).
- hintLAB settings: `takeLabTuning` / `switchHintLab`. Marks belong with the reading scales, so off = factory for both. `labApplied` (file time, saved with project and defaults) = take each export over once.
- Analyser: LabHints has the foundation reading (identical to the plugin, checked window by window), thin/full and the low-end check are gone. `fitHints` = "Set from my library": scales first
  (moveRange, dynRangeDb, tiltGain, tiltCentre), then balance and ends from pooled playing time. CLI: --fit-hints. Overview label tone -> foundation.
- Later the same evening: "jittery" is now "busy" (he: many tracks that scored jittery were just good and energetic). Factory moveRange 16 -> 44, distances .35: measured on his Noisia screenshot, whose drop strays
  about 25 (a wide cloud, 35 Hz to 1 kHz) and must read as balanced; one held note still reads static. Preset / project version 14 restarts tune0/1/9. Saved rate / level values are reset to the ones in use on load.
- Grade dot (`updateGradeDot`): the arrow never disappears (now against 10 s ago, keeps its last direction, dim when steady, two when it moved over 12%); its threshold shrinks as the running total slows.
  The ring = the section furthest past its mark (red detail, blue punch, green foundation, white = balanced), full thickness after 20 s out, draining three times as fast. His idea.
- Close to midnight, built on his go: (1) DETAIL's swing bar counts no dots any more. It reads his detail line against his punch line in dB (`brightDb`, `lab.brightCentre` -14, `lab.brightRange` 10): his idea.
  The same song tilted -9 to +9 dB climbs steadily; the old reading sat at dull. Factory centre from test songs and his Noisia screenshot (about -12 dB). Preset / project version 15 restarts tune4/5/18.
  (2) Folded foundation and detail lines = the history of their own swing bar (`readHist`), middle = balanced, faint lines = where the strip lights. Punch stays average loudness, as he asked.
  (3) Grade dot = one shape: the ring grows a point (longer = moving faster) in the ring's colour. No green / red arrow.
  (4) Sync: hintLAB sends every change by itself (`sendToMeter(false)`), opens on what was last sent (`loadSent`), and the plugin looks twice a second whether or not audio plays, by content not file time.
      Before: "Set from my library" did not send, the plugin only looked while playing, hintLAB forgot its settings. He had been copying numbers by hand, which left the scales behind.
- On his Noisia track (loud drum and bass) all three readings sat at the end of their scale with the factory numbers: that is what fitHints is for. Factory numbers still come from test songs.

## 26 Dec 2026, new layout (Opus 5.6), designed with him over several mock-ups
- `source/MeterView.cpp` is new: ALL drawing and mouse handling. `AirwindowsUI.cpp` keeps only what runs once per window (scoreColumn, updateHints). `paintSmall` = the tiny-window view.
  Clickable areas are collected while drawing (`hits`, HitId), so drawing and clicking can not disagree. `layout()` is the one place for sizes.
- Top to bottom: balance, foundation (was tone), punch, detail, time scale. Click a header or colour bar = fold; click balance = fold / open all (basic / full). `folded` bits, `timeMode`: saved with project + defaults.
- Swing bars: static-jittery, dynamic-squashed, dull-bright. Left = do more, right = ease off. Strip lights in the section's colour when out. Bars: section colour = ahead, GREY = behind, white = balanced.
- Foundation reading is NEW (moveNum/moveDen/moveMean, `lab.moveRange` 16): how far the bass position strays from its slow mean, level-weighted. It replaces thin-full; tune0/1/9 restart (preset / project version 13).
  hintLAB files without `moveRange` have their tune0/1/9 ignored. TO DO in the Analyser: LabHints still simulates thin-full; add this reading, then set all three centres from his library.
- Detail HEIGHT is the REAL level again (he solos tracks: dots must not move); colours, sizes and line bodies stay level-matched. Low dots under 22 Hz rest on the bottom edge.
- Zoom: drag the scale column of punch / detail (0 to -24 dB, double-click = 0), yellow line = the old ceiling.
- Time scale: PluginProcessor::runChris stamps each finished window (`stamps` ring, `windowsDone`); the editor finds a window's number from what is still waiting in Chris's queue, so it lines up again after an overflow.
  Bars from ppq / time signature; seconds from the host or our own clock. Yellow notch = the song jumped. Chris's nub, score bars and cursor are no longer drawn in the full view.
- Standalone: JUCE's clock says "not playing", which stopped Chris's loop until a click. StandaloneClock hides that clock there.
- NOT built yet, agreed for later: auto mode (opens the section that needs work, with a reason), reference bands, Meter 0.6.8.

## 26 Dec 2026, Meter 0.6.6 (d4f40fd, tag v0.6.6), Opus 5.6
- chris/0.6.6-d4f40fd added, Current.h on 0.6.6, kChrisVersion 606, VERSION 0.6.6. His audio code is the same as 0.6.5; scoring and visuals changed:
  the score is divided by how evenly the score trace is spread over the top bar's 19 rows (`barBins`), numbers run higher, fades cost less.
- His new cursor on the top bar is drawn from `traceRow` / `traceSpread` (takeScores): wider = more even = better. The unplayed top bar stays meterDARK's grey (his is white now).
- His scoring now runs at a FIXED 1058 x 698 (resetChris), not at your window's size: from 0.6.6 the history on screen is part of the grade, so window width leaked into the number
  (79 against 84 for one test). His own plugin also moves with extra redraws, because each paint adds the whole history again; here it runs once per window, so it can not.
- Checked off screen: same grade from 0 to -30 dB (within 1), at five window sizes and after 300 extra redraws; dynamic 17, squashed 84; the Analyser gives the same on the same files.

## 24 Dec 2026, level matching on by default (Opus 5.6), his request
- He looks for BLUE (balanced) dots and wants the same verdict at any volume. Before: grade AND dot colours moved with level (a squashed test signal could be turned down to a better grade).
- `source/LevelMatch.h` (identical copy in the Analyser): ceiling hold 8 s, 20 s release, target -1 dBFS, gain 0.1 to 100 (+40 dB). Works on FINISHED WINDOWS in PluginEditor::idle
  (collected in `window` until INCREMENT, scaled, then dispatched to his two meters). The old mix gain was applied to the AUDIO in 64-sample steps, which made false slews; that code and
  mdGain in the generated layer are gone. The audio loop always measures the real audio.
- Display: `dataG` = sqrt(gain) per column. Dot colour + size, line bodies (so their yellow) and the whole DETAIL meter are matched; the PEAK meter's positions stay real dB. Tone positions have no level.
- tune14: 0 original, .5 normalised, 1 matched = default. Preset / project version 12 (older ones are switched to matched). The `*` shows, as the grade is not stock.
- Consequence: peaks sit at -1 dBFS when matched, so Chris's clip penalty (from about -0.3 dBFS) does not fire; yellow clip columns still show real clipping, and the squashing itself still costs grade.
- Also fixed: division by zero for silent columns, right-channel low dots sized with the left peak, first clip bars depending on the previous redraw.
- Checked off screen: same dot verdicts and grade from 0 to -36 dB; tone and detail meters pixel-identical 12 dB apart; "level original" pixel-identical to the build before; within 1 of the Analyser.

## 24 Dec 2026, Meter 0.6.5 (Opus 5.6)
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
- Every new setting: 0 / off = stock Chris, except the 96 kHz rate and level matching, which are on by default (his choice).

## meterDARK (plugin) - what it is now
- Skin over Chris's Meter 0.6.8 (0.5.5 to 0.6.6 also kept; `python3 tools/make_chris_layer.py <id>` picks another): dark mode with correct colours (including 0.5.6's new lines),
  per-meter tone bars with coloured playheads, legend on the main tone bar, display-only peak and slew trims (0 to -24 dB, never touch scoring).
- Fixed: grades depended on window size -> scoring always runs at the default 1058x698 meter area, off screen.
- Fixed: identical audio at different sample rates graded differently (Chris's slew = sample step x rate, peak = highest sample).
  Chris's loop now gets a scratch copy of the audio converted to an anchor rate: tune "rate" off / 44.1k / 96k, default 96k.
  Host audio is never touched. Resampler: `source/Resampler.h` (identical copy in `analyser/src/Resampler.h`).
- Level modes in tune: matched (default, see above) / original (stock) / normalised (fixed gain, input at -14, score as if at -11 LUFS).
- Grade shows a single `*` when it is not exactly Chris's stock grade (Detail tune ticked, a level mode on, or audio being converted).
- Presets/projects version 12 (older ones load with 96k and level matching on).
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

## Chris's own explanation of Meter 0.6.8
`analyser/CHRIS-ON-METER.md` on the analyser branch: notes from his video, with his rule that red slew dots stay under the RMS line.

## Linked dots and the limit for highs (30 Dec 2026, his ideas and Chris's rule)
- LINKED DOTS: `findHover` / `paintHover`. The dot under the mouse (either map, or a moment in punch) is one window: ring on both maps, line and ring in punch, box with time, Hz, level, detail. Kept as a number since the start (`mapGone` + index), so it stays the same dot while music plays; when it has faded, whatever is under the mouse takes over. Not in the timeline view, where everything lines up anyway.
- WHERE THE HITS' HIGHS REACH (was "limit for highs"): his 6,283 songs showed hits go PAST Chris's RMS line more than the rest (61% of pairs), so it is not a ceiling. Every window keeps Chris's line (`MapWin::limit`, dB from full scale = 40 log10((200/lift + 205 sqrt(rms))/200), so as if level-matched) and the drawn line = the average of the dots on screen + `highs.reach` (the brightest 1 in 100 moments of the typical hit of his years and genre) + `overDb` (tuning: drag the words, -6 to 12; saved as `overlimit` / `awm_overlimit`).
- READOUT "highs: 1.4% past the line, hits 0 to 5%": share of moments since the last double-click (from 10 s of music) against the middle 70% of the hits, past the SAME line. In the side-by-side map it sits in the bottom corner of detail. Dots, line and shading are yellow only while his share is above the hits' (`highsOver`); else the line is white and dots stay red to orange.
- `source/HitHighs.h` is GENERATED by `tools/make_hit_highs.py` from rules-songs.csv + index.csv + user.csv: year, broad genre and five numbers for each of 1,064 hits, no titles. Run it again when he sends new rules files. Under 15 hits in the choice: the genre in all years, then everything. It is information only: highs are not in the hit grade (gain inside the error).

## A hold starts the meter again (31 Dec 2026)
- After a hold is taken (`takeHold`, also "Hold again" in its menu) `startAgain()` runs: the same as a double-click (dots, grade, highs readout, clock), so nothing leaks into the next hold. Showing or hiding a hold clears nothing, and a refused hold neither. Double-click still works.

## "detail" is now called "tone" (31 Dec 2026)
- Shown names only (`kName`, the hover box). Code, tune settings, saved holds and projects still say detail; the hint-lab file from the Analyser too.

# THIS BRANCH: meterDARK 3D (31 Dec 2026; called meterDARK Cube, branch meterdark-cube, for its first few hours), a spinoff to try ideas in, loads beside meterDARK
- Branch `meterdark-3d` = `meterdark` plus this. Own name, plugin code MDcb, bundle id and defaults file (`<app data>/meterDARK 3D/defaults.xml`; until that exists it starts from meterDARK Cube's or meterDARK's, in the cube view). It reads the same hit target, hintLAB and gradeLAB files as meterDARK. Changes for both go into `meterdark` first and are merged in here; never merge this branch back without his go.
- THE THIRD MAP, "Hz v tone" (view "3 maps", viewMode 3, `paintCross`): foundation's Hz across, tone up. No level in it, only as the size of the dots. Same dots, colours, holds, hover link and Hz zoom as the others. Folds with bit 3 of `mapFolded`.
- `mapDot`, `drawMapWin`, `mapLayer`, `holdLayer`, `Hold::shape` take a map number: 0 foundation, 1 tone, 2 Hz v tone. Hold data "4:" = three grids; "3:" (meterDARK) still loads and has no third shape. meterDARK cannot read "4:".
- His plan: 1. this flat map, to see whether it shows something new on solo parts and full mixes. 2. If so: a cube in the middle with its sides opened flat, any or all; punch as its timeline (drag over a part of the song and the cube shows that part). 3. Then the joint cloud in the Analyser's library test.
- Checked with his test (sine + saw without fundamental, volume, pitch and filter swept): they make a cross on this map, volume does not move it. On Teen Spirit verse and chorus differ clearly.

## THE CUBE VIEW (31 Dec 2026, viewMode 4, his layout "B", the default here): `source/CubeView.inc` (part of MeterView.cpp), `source/CubeLook.h`
- Layout (`layoutCube`): balance, the cube strip, holds, then the cube with three equal squares and the readouts beside it (or in a row under it, whichever draws more: tall windows), punch along the bottom. A click on a square's header swaps it with the cube (`look.main`). Folding: only punch, and the balance bar still folds everything. The older four views are unchanged, except that this app shows the whole Hz scale by default (`pitchUsual` = everything; dots piled up on the cube's wall otherwise).
- THE FOCUS (`focusEnd` = the number since the start of the first window after it, -1 = live; `focusLen` in windows, 0 = as long as the dots stay). `shown()` is the one place that says which windows the cube, squares, readouts, linked dots and highs line use. In punch: ends = longer or shorter, middle = move, a drag anywhere else = a new part, a click still pauses, "back to live" (also in the right-hand column) or a double-click on the window = live. Parked it stands still while the music goes on; it reaches as far back as punch shows. Swing bars and readouts then read the average of what they said over that part (`MapWin::read`, kept with each window). Never touches a grade.
- A hold taken while parked = only that part, and the meter does NOT start again (so verse and chorus can be held one after the other).
- THE BOX and THE TONE LINE ("white lines" switch; measured either way, he may not keep them on screen): `measureCube`. Box = average +- one standard deviation in each direction; VOLUME = octaves x dB x tone dB (tone = against a blue dot, not against full scale), dots over -60 dB level-matched. The same idea as Chris's score line, which is the three thicknesses of his black lines multiplied. Tone line = average tone per place on foundation's Hz scale, thick where it varies. The Analyser must measure the same way.
- THE RED AREA ("red area" switch): his flat red area as a curved sheet through all Hz, and the hits' line as a second, yellow sheet (stronger while more goes past it than in the hits).
- The strip under the balance bar: colour = average tone of the last 4 s against the tone bar's balance point (green, blue, red), line = volume, log scale 0.3 to 100. An experiment beside his balance bar, which is unchanged.
- Turning (his notes after the first version, 31 Dec): only between the three sides that face you, yaw and pitch 0 to 90, stopping on each: 0/0 foundation, 90/0 tone, pitch 90 Hz v tone, each the same way round as its flat square (on the way up the yaw straightens out by itself). Turned to a side, the header says which one, and the holds and the red area on that wall come up; in between the walls are empty (no second copy of the dots on them). "corner view" = 45 / 24.
- LIT SECTIONS (`litNow`): while a swing bar is lit its colour also glows round its wall in the cube and runs round its square as a border (foundation green, tone red; Hz v tone has no bar). White lines start switched off: he found them distracting.
- Over 2500 windows only every 2nd, 3rd... is drawn in the cube.
- Checked with the harness: 7 ms a picture at 1500 x 821, 13 at 2540 x 1390.
- HIS DEFAULT VIEW (31 Dec, his video default_view): yaw 45, pitch 40, white lines and red area off (`CubeLook`); "corner view" goes back to it. A project saved before that (four values in `awm_cube`) takes it over too.
- The focus keeps its length when it goes back to live, through a restart and in the project (`look.len`; a double-click on the "dots" marker = as long as the dots stay).
- HOLDS IN 3D (`shapeBlob`, `paintBlobs`): hold data "5:" = packed: the three flat shapes and a 24 x 24 x 24 grid (Hz, height to about +3 dB, tone). In the cube each hold is a soft cloud (a small picture worked out for the angle you look from, as dense as the dots were there and fading out where they are sparse; he did not want the outline and the rings of the first try); turned straight to a side it gives way to the flat shape on that wall. A "4:" hold (before this) gets its 3D shape from where its three flat ones overlap, which can include space that was never used; "3:" has none.
- ICON: `packaging/icon.png` (a cube with the three section colours) and `icon-small.png` (48 px, bolder: Windows uses it for 16 to 48), so he can tell this app from meterDARK on the taskbar.
