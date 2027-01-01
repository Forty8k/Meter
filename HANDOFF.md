# meterDARK + meterDARK Analyser: handoff

## SQUASHED, OVER, FOUNDATION (1 Jan 2027 evening, his go at 17:06). Analyser and meterDARK 3D; the original meterDARK not yet
- `HitTarget.h` (same file in both): squashed starts at a flat line (0.889, a cloud of peaks about 3.5 dB tall) and not where 85% of the hits are; highs past the line count, squared (K 2, over the whole song, from the hits' own limit, about 7%); foundation no longer reads a fixed 0.5 without a low end (also in LabHints.cpp, so hintLAB agrees).
- On the library's readings of 31 Dec: hit against never charted, same genre and five years, 70.2 to 72.4. Squashed does it; over is neutral (his choice, a harsh mix should say so); foundation is neutral on average.
- Readings key "4:": every track is measured again by itself (gradeLAB says "measuring new tracks: n to go"), hit-readings.csv has over_1 to over_8 (dB from Chris's line that 50, 30, 20, 10, 7, 4, 1% and none of the song are above), and hit-target.csv for meterDARK has them after the blob.
- DONE, 1 Jan 20:47: he ran it and sent hit-readings.csv (6,879 songs, all key 4; 165 odd versions are gone from his library, 11 of them hits). Only foundation changed (more than 0.05 in 5% of the songs). On the same songs, hit against never charted, same genre and five years: 69.6 with the grade of 31 Dec, 71.7 now with his own hits (+2.1, 90% range +0.9 to +3.6), 72.4 with the built-in target (+2.7); 71.6 with the artist kept out. Rock +2.2, electronic +2.7, the others within half a point. 73% of hits on target, 48% of never charted. The estimate for foundation was right to 0.003; builtIn() now has the real numbers (only used with fewer than 50 hits in the library), committed without a build, so it comes with the next one.
- Most common word of the songs that are off target: "shape" (1,080 of about 4,100 that are not "on target"), the one he finds unclear. Next thing worth doing.
- THE UNSEEN TEST: report the grade as it is now, and also as fixed on 31 Dec (punch edge 0.777, kOver 0), since squashed was changed after looking at the library.

## THE GRADE IS A RANKING NOW (31 Dec 2026 evening, his go). Analyser and meterDARK 3D; the original meterDARK still has the old scale
- He noticed nearly everything read about 20. No bug: distances of seven things added up in quadrature bunch in the middle, a typical hit started at 14, nobody reached 1, one fault three edges out read 32.
- Now: number = how many out of 100 hits are closer to the target (Ranks in HitTarget.h; past the 98% point it goes on in step with the distance, up to about 180). kEdge 70. The first minute (balance only) has its own ranking, so a typical hit reads 50 at any time.
- kFault 3: what the worst of foundation, punch and tone is past its edge is added once more. Cost, kept aside, in the app: never charted 73.1 to 72.4, same genre 72.0 to 70.9, genre and loudness 72.4 to 71.9, long v short 65.4 to 64.0, own album 66.2 to 64.7. He said half a point is worth it.
- 15 to 25 now holds 7% of all songs (was 30%). Teen Spirit 13; limited 3 / 6 / 9 dB harder 35 / 60 / 75 (was 30 at 9 dB). On target: 71% of hits, 48% of never charted.
- "inside" is "on target". Scale in 3D is even (1 10 25 50 70 85 100). Old numbers: 12 = 10, 17 = 23, 20 = 33, 25 = 50, 33 = 68, 40 = 82, 50 = 92 (about).
- THE UNSEEN TEST: only the order of a pair counts, so the ranking changes nothing; kFault does. Report both: with it (the grade as it is) and kFault 0 (as fixed beforehand), HitBlob.h untouched.

## THE UNSEEN TEST, fixed before the songs are in (31 Dec 2026)
- Playlist "New test" (make_new_test_playlist.py + new-test-data.json, made in chat, not in the repo; he runs it): up to 200 pairs, half hip hop. Each a hit (Chart score 85 and up) by an artist the blob never learnt from, with a song of the same few years by a similar artist who never charted and is not in the library. new_test_found.csv says which is which.
- Decided beforehand: HitBlob.h and kBlobPart stay as pushed today. The question is the share of pairs where the hit has the lower number, all of them and hip hop by itself, against the number without the blob. The songs get no Chart score until that is read, so they are not in the target. Expect about 73%; with 200 pairs +-7, hip hop alone +-10.

## THE BLOB IS IN THE HIT TARGET (31 Dec 2026, Opus 5.6). Analyser and meterDARK 3D only; the original meterDARK keeps the old number until he has tried it
- He sent the new files; the blob won over the cube, so the cube step was skipped, as he had decided. HitTarget.h and the GENERATED HitBlob.h are identical in `analyser/src/` and in `source/` of branch meterdark-3d. Branch meterdark still has the HitTarget.h of 30 Dec: when he says yes, copy both files there.
- What is used: the FLAT blob (Hz x tone: whole song 10 x 12, shape of 4 s and 16 s stretches 9 x 9 each, 282 weights). Level is added up on purpose: with level in it a limiter moves the blob (LUFS .53 against .31) and it is no better (73.5 against 74.4 with the grade).
- Weights: `analyser/tools/make_hit_blob.py rules-songs.csv blob-songs.csv HitBlob.h` (logistic within five-year blocks, ONE HALF of the artists; hits it learnt from and hits it did not score the same, so the library's own hits do not look too good).
- In the grade: reading 8, `kBlob`, its own zone from the chosen hits; only falling short of their middle costs (0-3), kBlobPart 1.8 inside wholeOff, joins in with movement at 60-150 s. Word when it is what is furthest off: "shape". Built-in size .5024.
- Hits v never charted, artists kept aside (old / cube / blob): 66.5 / 71.7 / 74.4; same genre 63.2 / 69.3 / 73.3; same loudness 62.5 / 67.0 / 71.5; genre and loudness 60.9 / 67.8 / 73.1. Blob minus old +7.9 (3.7 to 12.4), minus cube +2.8 (0.6 to 5.4). Halves swapped 72.5. Weight and form were chosen while looking at the kept-aside half, so say "about 73".
- CONFIRMED IN THE APP (his hit-readings.csv and hit-target.csv, 7,043 songs, 31 Dec 17:00): the app's blob = the research one (r .999); kept aside, never charted 73.1 +-3.2, same genre 72.0, same loudness 70.8, genre and loudness 72.4, long v short 65.4, own album 66.2 (unchanged). The learnt half gives 73.9, so next to no flattery. Inside the zone: hits 72%, never charted 51% (was 57). Goes with loudness less than before (-.43, was -.47).
- What it is harsh on: sparse gentle hits (Bridge Over Troubled Water 45 to 67, When a Man Loves a Woman 39 to 64) and sub-heavy trap (Bad and Boujee 10 to 43); hip hop 60.9 to 58.8 +-18 on 30 hits. The unseen test decides whether hip hop needs its own weights. The "Blob" row in Chris's rules (69.6%) is the older research measure with level in it, not what the grade uses.
- No harm: long v short chart run 64.3 (was 64.0), Chart score 62.6 (62.1), own album's tracks 65.1 +-4.5 (66.2). The blob adds NOTHING within an album: it says "sounds like charting records", not "the best track of this album".
- Best for electronic (61 to 80%) and 1950-70 and 2000 on; hip hop within the error (60.9 to 58.5 +-18).
- Teen Spirit: 13. Limited 9 dB harder: blob .50 to .59, number 30 (squashed). 12 dB quieter: blob the same. Treble +-6 dB both cost. Steady from 45 s.
- Mistake to avoid: his 738 album tracks have NO YEAR in rules-songs.csv, so anything corrected per era gives nonsense there (2%).
- Files: hit-readings.csv key "3:" (all measured once more by itself); hit-target.csv for meterDARK stays version 2 with an eighth number the old meterDARK skips; meterDARK 3D needs a file from this Analyser, else it uses the built-in target.

## THE BLOB in the Analyser (31 Dec 2026, his question: is the blob a better tool than the box, and should the cube step be skipped for it)
- `src/BlobShape.h/.cpp`. The space a song's dots fill, kept as it is: the whole song as a 10 x 8 x 12 grid (Hz, level under its loud moments, tone), the shape of a 4 s and a 16 s stretch round its own middle (9 x 9 x 9 each), and numbers for 2 to 32 s: space filled, space shared with the next stretch and with any other.
- "Chris's rules" measures it with the rest, learns on half of the artists which places are more the hits' than the never charted songs' (same five years), checks on the other half (last row in the panel, end of rules-result.txt), and writes blob-songs.csv (about 13 MB for his library; grids = roots 0-255, zlib, base64: `unpackBlob`).
- HIS DECISION: the cube's best few go into the hit target UNLESS the blob does as well or better; then skip the cube. So nothing goes into the grade until his new files are in. The number to beat, on top of the grade, hits v never charted, artists kept aside: 71.7% (same genre 69.3, genre and loudness 67.8), without harm to long v short runs (62.7).

## THE CUBE in the Analyser (31 Dec 2026, his idea): Hz, level and tone of every moment as one 3D shape
- `src/CubeShape.h/.cpp`. 92 measurements a song from the stored windows (no audio is read again): the whole song (middle, spread in each direction, volume, tilt), the tone line at five parts of the Hz scale, where on the Hz scale the red moments sit, and for stretches of about 2, 4, 8, 16 and 32 seconds: volume, spreads, tilts, and how far the shape moves (`step`, `apart`), grows (`size_change`), changes form with the volume taken out (`form_change`, his point: verse and chorus can have the same volume) and tilts (`tilt_change`).
- Same sums as `measureCube()` in meterDARK 3D (branch `meterdark-3d`, CubeView.inc); checked on two real songs, within 2%. Tone = against a blue dot, not against full scale. Turning a file down changes nothing.
- "Chris's rules" writes them as `cube_...` columns into rules-songs.csv and looks for patterns itself (`cubeSearch`): picked on half of the artists by hits against never charted, reported on the other half (never charted, Chart score, same artist), the best ten and the best few added together. At the end of rules-result.txt and as "Cube." rows in the panel. The deep search writes the same columns into deep-songs.csv.
- To beat: the hit target picks a hit over its own album's tracks 66.2% of the time. Nothing goes into the grade before it adds to that on artists kept aside. RESULT below: it does not add to it, nothing built.
- RESULT (31 Dec 2026, his rules-songs.csv, 7,033 songs x 92; the 246 hits against 738 of their own album's tracks, scripts were outside the repo): hit target 66.2%, with loudness 66.4.
  - Volume of the box on its own: 49.5 to 53% at every length, nothing. His point, a change of FORM with the volume taken out: 56.4% at 16 s (z 2.7) on the own-album pairs, but 50.3% at the same loudness, and nothing on the other artists (big v small 52, hits v never 49, at the same loudness under 50). It goes with loudness (.6) and with the decade.
  - What holds everywhere is small: hits a little brighter (cube_tone: hits 0.1 dB, album mates -0.2, never charted -1.4) and steadier in how Hz, level and tone go together from one 2 seconds to the next (cube_tilt_change_2s: the hit has less of it in 57% of the own-album pairs, 58% against never charted). Neither adds to the grade.
  - All 92 together, learnt on other artists and added to the grade: +1 to +3 points on the pairs depending on the seed, error +-2.8; hits v never alone 70.6% on unseen artists (but 57% on own-album pairs, so mostly era / kind of record). Not clear enough to build in.
  - HIS CORRECTION, and he is right: hits against never charted is the test that fits the goal ("a finished hit record"); album mates share the mix. Grade + the cube's best few (cube_tone twice, less cube_tilt_change_4s, cube_hz, less cube_tilt_hz_tone_32s) on the artists kept aside, hits v never charted: grade 66.5, both 71.1. As a target instead of "more is better" (each value only costs on the wrong side of the hits' middle, scaled by their middle 70%, squares added, weight 0.6 in standard deviations): 71.7 = +5.2 (2.4 to 8.0), same genre 63.2 to 69.3, same genre and loudness 60.9 to 67.8, 1985 on 63-69 to 69-75, electronic 59.6 to 71.0, rock 65.7 to 70.4. Long v short chart run 61.4 to 62.7 (+1.3, -0.1 to 2.9), Chart score 63.5 to 64.7: no harm. Own album 66.2 to 64.4 (-1.8 +-2.8). The hits' low, middle, high: tone -3.2 / 0.0 / 2.5 dB, tilt change 4 s .159 / .201 / .256, Hz 161 / 213 / 274, tilt Hz-tone 32 s .27 / .39 / .51. PROPOSED to him, NOT built: waits for his go.
  - THE TONE LINE of hits is much the same shape in every decade and genre: median -4.4 / -1.6 / 0.8 / 2.6 / 9.3 dB at under 80 / 80-160 / 160-400 / 400-1k / over 1 kHz, 2 to 4 dB brighter in the lows from the 90s on. Album mates have the same line: usable as "where hits sit", not as a sign of a hit.

## 30 Dec 2026 (afternoon): SHAPE TEST and the 3D VIEW (Opus 5.6). Branch analyser only.
- The user's idea: a song moves between a few cloud shapes, and the time window has to fit the song for that to show (Paranoid 2 s, Teen Spirit 16 s). `src/ShapeTest.h/.cpp` (engine) and `src/ShapeView.inc` (3D view, in gradeLAB).
- `shapeSong` = running sums per half second (raw windows, NOT level-matched; loud windows count for more in Hz and slew). `shapeStats` = variance between windows of 1-64 s against the same half seconds shuffled; `contrast` = what is left, in visible steps (18/6 positions, 4/1.2 dB, 5/2 dB slew). `clearest` = the window with most of it. `countShapes` = shapes, share of the biggest, changes a minute.
- Found before this was built, on 1556 chart songs (half-second sketch): bigger hits hold one shape for less of the song in 55% of pairs (both halves), whatever the window; the size of the contrast says nothing; a window fitted to each song is no better (53%). Rock is not faster than other genres (11% clearest at 4 s or less, pop 26%). Not in the hit target: it adds under half a point.
- Files: shape-songs.csv (one row per track, ~440 columns), shape-best.csv (the "Clearest at" column reads it), shape-result.txt. CLI: --library <folder> --shape-test. Filters are ignored (`gradeIds(true)`).
- Next idea, not agreed yet: a strip under meterDARK's balance bar that letters the shapes live.

## 30 Dec 2026 (noon): MOVEMENT IN THE HIT TARGET (Opus 5.6). HitTarget.h is identical in both branches; it now includes LevelMatch.h.
- Readings: foundation, punch, detail, swing, build, beat, top (peaks went out). `Live::beat()` works them out window by window; --hit-test checks them against songFeatures (beat_strength / _x2 / _x4 averaged, peak_p90).
- move = .65 beat + .35 own swing + .70 min(top, 0) - .20 build (in zone units, -1 / +1 = the edges); lack = clamp(1 - move, 0, 4); off = sqrt((balance^2 + 2 lack^2)/3)*size, size = 72% of the hits inside. Joins in between 60 and 150 s.
- On the user's library: 63.6% (search half 65.4, kept aside 62.2 +-4.3) against 56% before. Weight 1:2 between the halves is a compromise: more movement gives +0.5 points but lets hip hop into rock's zone.
- top (peak_p90, level-matched) goes with loudness (.83 with LUFS), still 56-57% with loudness taken off. Capped at the middle of the hits so a limiter earns nothing.
- Files: hit-readings.csv key "2:" (everything is measured again once, now with quickTrace: well under a minute); hit-target.csv for meterDARK is version 2, an older meterDARK ignores it and an older file makes a new meterDARK use the built-in target. Both apps have to be updated together.

## 30 Dec 2026: genre for the hit target, and what the deep search found (Opus 5.6). Branch analyser; the plugin half is on meterdark.
- `HitYears` has a genre; the box beside the years lists genres with 50 hits or more. CLI: --hit-target [from to] --genre <name>. On the user's library every genre has 70-77% of its own hits inside.
- DEEP SEARCH RESULT (6294 songs, 793 searched / 763 kept aside): other listening settings 60.0% against 62.8% for Chris's own. Finished: ADVANCED stays as it is.
- NEW, held on the songs kept aside: beat strength (beat_strength, beat_x2: 63% -> 56%; hits v never charted 64%, same genre 61%) and tall peaks (peak_p90 on level-matched windows: 62% -> 60%). beat + swing + tall peaks 64%, logistic on everything 65% (+-4). NOT in the hit target yet: the user has been told it could join as a nudge, ask first.
- The oval's shape (wide against tall) is nothing: 47% / 51%.

## 30 Dec 2026 (morning): DEEP SEARCH and LIVE LAB GRADES (Opus 5.6). Branch analyser only; the plugin is unchanged.
- `src/DeepSearch.h/.cpp` (engine, no GUI): `prepare` + `quickTrace` = Chris's 0.6.8 scoring without the drawing, equal to traceOf() in every check, ~2000x quicker. A NEW METER VERSION: compare his paint() with prepare() / quickTrace(); --hit-test fails until they match, on purpose.
- The black line does NOT depend on the listening settings (it comes from the windows only), so neither does the swing.
- `LiveSong` = one song scored again at every slider move (1 ms for a weight, 3-7 ms for ADVANCED). LabView: startLive / followLive / dragEnded; one job at a time, `live` belongs to that job. Checked against run->result().grade in --hit-test.
- `deepSearch`: half of the chart songs by artist hash (deepKeptAside) are only looked at once, at the end. Rule agreed beforehand: worth it only from 63% there (61% was the best so far). Files: deep-songs.csv (every track, ~400 columns), deep-tries.csv, deep-result.txt.
  CLI: --library <folder> --deep-search <tries>. The self test needs random songs = nothing found, and a planted difference = found on the songs kept aside.
- Step 2: Grade and Hit target stand apart as THE RESULT and no longer count in "N measurements differ clearly".

## 29 Dec 2026 (night): the balance line's movement (Opus 5.6). Branch analyser.
- His observation (California Dreamin'): what counts is that the balance line moves, up or down, not that it rises. On his 2325 chart songs: build is LOWER for the high scorers in 60% of pairs, black line swing HIGHER in 61%
  (same for long against short chart runs). Balance of foundation / punch / detail alone 54%; the shipped hit target 56%, because movement is only a small nudge there. Weight .75 -> 4 would give 58%, hits <= 33 59%, near misses 48%.
  Not built: decide the weight once the balance line has been measured. Top 10 songs that faded fast do NOT climb more than the ones that lasted (51%).
- `balanceLine` / `movementOf` / `packLine` in HitLab: the plugin's own line (v = line*.618/amount, 2 s smoothing, from 6 s) from the stored trace. In the numbers file (balance_mean / _range / _travel), in step 2 (two rows)
  and, as half-second averages, in gradelab-arrangement.csv (column balance_line: gzip + base64, 16 bit little endian, value*20000, 65535 = none), so other readings of it need no new build.
- "Inside" now means one thing in the tables and the bar: a hit target of 33 or lower (green). "Furthest off" can still name the one reading that is past its edge.

## 29 Dec 2026 (evening): THE HIT TARGET, own columns in the Overview, charted against the rest (Opus 5.6). Branch analyser; the plugin half is on meterdark.
- Agreed with him: a grade that says "this moves and balances like a finished hit record", useful while mixing. NOT a hit predictor. Chris's grade stays available and exact.
- `HitTarget.h` (no JUCE) is THE SAME FILE as meterdark's `source/HitTarget.h`: change both together. Live (readings per window), fit (target from hits), grade, builtIn (All years, 1060 of his hits).
  Zones: foundation 8-92%, punch / detail 15-85%, every genre with 25+ hits weighs the same. number = 33*sqrt((sum of off^2 + .75*share*lack^2)/3); movement (black line swing not explained by foundation and
  detail, minus build, plus peak score) only adds, from 60 s, fully at 180 s. On 233 unseen quick leavers it picked the hit in 62% of pairs. About 70-76% of the hits land inside their own zone (not an accuracy).
- `HitStore` = files and grading (hit-readings.csv, hit-target.csv, hit-target.json = the years, and <app data>/meterDARK/hit-target.csv for the plugin). `HitKeeper.inc` = the background part, owned by MainComponent;
  every view reads it through a pointer and watches generation(). A hit = Chart score >= 85, 1-10 min, one copy of each song. Under 50 hits in the library: the built-in target.
- Checks: --hit-test (Live = simulateHints defaults, fit, grade, file round trip); --hit-target [from to] grades a library from the command line. Plugin = Analyser exactly on 3 full test songs.
- gradeLAB: TargetBar; Versus::Charted = 6 (Tag.otherYear = the user's or the index's year). Overview: own columns, ids from the key's hash (1000 up).
- hintLAB: factory limits now come from the hits; "Use the hits' limits" removes lab-tuning.xml and cleans defaults.xml (preset version 17, keep in step with the plugin).
- Not tested yet: whether it spots UNFINISHED mixes. He was asked to add 10-20 rough mixes beside their finished versions.

## 29 Dec 2026 (late morning): the arrangement file (Opus 5.6). analyser only; meterDARK stays as it is, his wish (this round is only about the grade).
- His idea: big hits have variety in the arrangement. Take the 8 s foundation cloud as one blob, compare it with the next 8 s, then verse-length blocks with each other. Looked for OUTSIDE the app first; only what holds up becomes a slider.
- Step 2 also writes gradelab-arrangement.csv: every chart song in use, `sketch` = base64(zlib(bytes)), 12 columns x blocks of 12 windows (0.51 s), column after column, 0-255 over the ranges in hits::sketchColumns(). About 5 KB a song.
- gradelab-numbers-<comparison>.csv: one per comparison (they used to overwrite each other). Chart score column in gradeLAB beside the Lab grade.
- Found offline in his 1,876 chart songs (share of same-years pairs, high v low Chart score): the seven sliders end at 52% on unseen years. Black line swing (sd / mean) 61%, nothing before 1975, gone within one artist (partly
  style: pop / electronic high, rock low). Middle fuller than start and end 57%, every era, 61% within a genre. All measurements together about 64%.
- Low-charting songs by artists he already has ("quick leavers", 476) are being added; a quarter of those artists is held back as a final test: do not tune on them.
- "Jay?Z", "Salt?N?Pepa": the ? is in the files' own tags, not a reading fault.

## 29 Dec 2026, a calmer search, Chart score as the target (Opus 5.6). analyser + meterdark. Built on his "Build as needed".
- He found the first tuning runs went to the limits, left most Lab grades blank and graded worse than stock. Causes: the search started from the sliders (each run drifted further and flattered itself), took the luckiest of
  hundreds of near-equal settings, and nothing kept the finished numbers in range ("size of the numbers" was really the black line, capped at 3).
- `HitLab::tune` now always starts from Chris; per fold: of everything within 1.5 errors of the best, the one nearest to Chris, then every setting that can go back goes back. `TuneResult.why` = what each remaining setting is
  worth, `.now` = the sliders' own score. On random data it claims a find in about 1 run in 60 to 400; a planted build difference is found every time with 1,600 songs (50% -> 61-65% unseen).
- New ScoreParams numSize (powers of ten, 0 = stock) and numPower (range, works around 100), both under ADVANCED: tune() sets them so the quartiles land on Chris's. They never change the order. buildPower may be below 0
  (then up/durationUp is floored at 0.05). All three exist in both generators; defaults are bit-exact Chris. numSize / numPower only on Meter versions with the single number.
- Chart score (user column, 0-100, made outside the app; the chart data stays out of this public repo) = the main comparison. Tidal popularity is GONE from the app, his wish: never use it for grading.
- gradelab-numbers.csv is written after step 2 so the link can be looked for offline. "1000+" replaces a blank for measured tracks (display only, the stored value stays empty). Moving a slider clears the Lab grades.
- NOT built, needs his go: a slow "deep search" over the ADVANCED listening settings (each try re-measures every song).

## LATEST: 28 Dec 2026 (evening): newest Meter only, several songs at once, hidden songs back (Opus 5.6). Branch analyser only.
- `Library::versionIds()` = ONLY THE NEWEST Meter (he does not want older grades). `knownIds()` = every version still in the code, used to read / remove old files and for windowSource families. The old
  versions stay compiled on purpose: --twin-test switches `Library::everyVersion` on and acts out an update from an old version to a new one. Ten versions took 170 s for a 200 s song, one takes 20 s.
- Windows are filed under windowSource(newest) (0.6.5 for 0.6.8). `oldVersionData(remove)`: Add tracks > "Delete old Meter versions' data..." (keeps the files of tracks the newest version has not measured).
- Worker::addSeveral: up to 8 songs at once (env MDARK_SCANS overrides, for tests). `inHand` stops the same audio being scanned twice at the same moment.
- Table::parse / save were character by character and cost ~5 s per added song on his 5700-track library; now about 20 ms. Cells with a tab are quoted.
- BUG: "copies" were also judged by near-equal length, loudness and peaks whatever the name. With thousands of loud tracks that chained unrelated songs: ~460 songs were hidden from the LABs. Now src/SameSong.h:
  name + version marks (live, remix ...) + artists that agree. On his real library even a very tight measurement rule only ever paired DIFFERENT songs: do not bring it back.
- gradeLAB always uses one copy per song (LibraryView::gradeIds / labSet(true)), shows an Artist column and a line with what is left out and why. "No grade" (1000 or worse) no longer counts as "not measured".
- Versus::LongRun and StillPopular: top against bottom third inside each five-year block (sidesOf). Columns found by name: "US weeks", "UK weeks", "Tidal popularity".
- "My grade" column: my-grades.csv, written after "Re-score library" with settings that are not Chris's; removed when they are.
- applyCharts keeps a higher position already there for the same year. Chart best / group now mean the highest position on any chart, weekly peaks included (his choice); the data files are made in chat, not here.
- TagFill: " - " inside brackets no longer splits a file name ("Paranoid (2012 - Remaster)" had become the title "Remaster)").
- CLI: --import-csv <file>. --snapshot ... --add <folder> adds files first.

## 28 Dec 2026 (midday), after his first try with the real library (Opus 5.6)
- His library: 5606 tracks, all WAV. 4784 are on drive E: (E:/Media/Reference Mixes/<playlist or album name>/<file>), which was not connected: none of them has 0.6.5+ windows, so the grade rows of the comparison
  were empty while the headline said "No difference found". The headline no longer speaks for rows without data, and a line says how many tracks need their drive (Report::warn).
- The FOLDERS ARE PLAYLIST OR ALBUM NAMES, never artists: do not try to read an artist from them. 2040 tracks have no artist. A script made in chat (read_tidal_info.py, not in the repo) asks Tidal by
  playlist / album + title + length and writes a CSV for Import values.
- `Library::noteLocation`: a moved file's new place is kept (only when the old place no longer has it). Before, source_path kept the old one for ever.
- Fill missing tags: tracks both sites were asked about and don't know are not queued again (Summary::notFound). He saw the same 374 every time.
- The check window shows each file's folder.

## 28 Dec 2026, gradeLAB rebuilt around the chart project (Opus 5.6). analyser + meterdark.
- His aim: what popular songs of 70 years have in common whatever the mix quality (a possible hidden "hit record" score), and tuning the grade to it. His chart list is analyser_tracks.csv
  (made in chat, NOT in this repo: the data is from tsort.info, chart2000.com, Billboard and the Official Charts Company; the repo is public). 5232 songs, batch 1 = 60 starters, 2 = 224, 3 = the rest.
- `src/HitLab.h/.cpp` (engine, no GUI): loadCharts / matchCharts / applyCharts (tags = six custom columns, found by NAME), compare() (share of pairs, within five-year blocks), traceOf / fastScore, tune().
  CLI: --tag-charts <csv>, --hit-test (CI).
- fastScore = the last stage of 0.6.8's paint() from five numbers per window (ScoreParams::trace, filled by the tunable copy). Same number as the replay at every tested setting. It covers ONLY the seven
  level-0 settings; the ADVANCED ones are in the trace, so changing one measures again (traceKey). A NEW METER VERSION needs a look at fastScore() and fastScoreKnows(): --hit-test fails until then, on purpose.
- tune(): 4 folds of five-year blocks. Each fold only learns from its own years (sharing steps between folds leaks the held-back years). proven() = three errors above guessing on unseen years
  (measured: 0.3% false claims in 1500 searches of random data; with two errors it was 3%).
- New settings in RULES (and GRADE_RULES on meterdark, same keys): gainPeak, gainSlew, gainBass, matchPower, buildPower, spreadPower. Defaults = Chris exactly.
- LabView: kind is 0 or 1 only (the "both" layout and its mode buttons are gone). ScoreParamInfo::level 0 = shown, 1 = ADVANCED, 2 = hidden (not sent either).
- Bugs fixed: "meterDARK back to stock" was never added to the window, so it could not be seen; Import values rewrote user.csv once per value (now once); closing the app during a re-score waited for all of it.
- CI: a good build could fail at random ("A pack made with names has no track names", 27 Dec, Linux only): gzip | grep -q with pipefail. Now unpacked to files first.
- Snapshot mode also writes gradelab-1..6.png (each step; a library with chart tags shows real results) and, with a chart list as 4th argument, gradelab-check.png.
- Not tried yet: his real library and real chart songs. The Windows version of the check window has not been seen on a real screen.

## 27 Dec 2026 (afternoon), detail reads its own dots; the detail map stands still (Opus 5.6)
- His hintLAB showed detail at exactly .50 for nearly every track: the reading needed the RMS line stored since Meter 0.5.6 and most of his library is older. "Set from my library" then gave detail distances of .02 and pinned the plugin at dull.
- Detail (both apps, identical) = the average of the dots: 40 log(slew / .9454 peak), louder windows counting more, same speed and gate as foundation. Needs only PEAK and SLEW, so every stored track has it. 0 dB = blue dots.
  Settings renamed `toneCentre` 0 / `toneRange` 12, so the bad brightCentre / brightRange exports are ignored. Preset / project version 16 restarts tune4/5/18. He must press "Set from my library" once more.
- Detail map: fixed scale, 24 dB either side of a blue dot (`toneSpan`). The drifting `toneShift` is gone (he saw the whole cloud shake sideways). Overshoot = one fixed, faint line, no longer cut out of the dots.
- The white ring only shows while tuning (he: not adding anything useful). Held shapes from the first map build are dropped (text version 2).
- He loves the foundation map: reads compression, dynamics and the level of quiet sounds from it.
- Replay blocks (share packs, "Use replay blocks") are 22 bits now, were 16 (`kReplayBits`): Meter 0.6's number grades came out a few points off from the 16-bit copy (43 as 39). 22 bits: every test song exact, files half as big again (about 230 KB for 4 minutes).
  Old packs still open. "Build / update records" renews his own 16-bit records. The Linux lean record test had failed on this since the 0.6.8 build (27 Dec, morning), and that was wrongly reported to him as green. The library's own grades always came from the exact data.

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

## 21 Oct 2026, the fix round of PLAN-NEXT.md built by Sonnet (branch `analyser`, plugin untouched, nothing merged into main)
1. Grades sort by TEXT everywhere: `mdark::compareGradeText/compareGradeTextDir` in GradeRank.h (bonus as number, numbered first, letters L-to-R case-insensitive, capital before lowercase on a tie, ungraded last both ways, ties by name). Used by LibraryView::sortShown, GlanceView::resort + groupVersions (best of a song), LabView::Model::refresh (hintLAB and gradeLAB grade columns). Cases in tools/selftest.cpp.
2. Overview (GlanceView.inc paint): `ui` (bars/spacing, up to 1.7), `uT` (text, capped 1.25), `lg` (legend, capped 1.1); the big bar shrinks to leave room for ~7 lines of facts; facts shown when >= 3 lines fit; topH 0.58 of the height when > 900 px. The CI snapshot now also writes `tab-library-big.png` (2000x1125) to the ci-shots branch. Search box (`search`, `Item::hay`, filter inside `resort()`).
3. LibraryView::reserveRight keeps the count label clear of the "Back to overview" button.
4. Fast skip: `Library::analyse` first checks known-files.csv (path,size,mtime,id; appended, newest line wins) against an in-memory DoneCache (index + grade ids, rebuilt only when changeCount changes); `analyseHashed` is the old path using the same cache. Worker logs skipped files as one summary line. CI adds the same files twice and expects "0 added, 4 already there".
5. hintLAB: buttons Set triggers / Export / Back (workflow order); Level test + Measure low end are Row::ctl rows under ADVANCED > CHECKS; scatter has title, caption and `why()`; `lowEndTried` shows it only after Measure low end; lowend.csv entries of -1 are retried. NOTE: the chart reads tracks/<id>.fine.f32.gz (stored fine data), not the audio files.
6. gradeLAB version box: make_original_scorer.py now makes a `_tunable` copy of EVERY version; API `createTunableRun(versionId, sr, pe)`, `tunableSettingsUsed(versionId)`. LabView: `labVersion`, `versionBox`, `chooseVersion`; only the newest version has 96 kHz data, an older one is read and graded as each file has it (`rate` in load()). Export writes that version's id.
Not hand-checked on a real screen: Overview layout (look at tab-library-big.png on ci-shots), hintLAB CHECKS rows layout, gradeLAB switching to 0.5.5 (check its Original grades match the Library's grades for Meter 0.5.5).

## LATEST+: 21 Oct, LAB search round (PLAN-NEXT.md)
LabView.inc: `Model::refresh` lists only `inUse(i)` tracks narrowed by `search` (view only; `Track::hay` built in `load()`), `countLabel` "N of M tracks", selection kept by track. GlanceView: linesButton on by default. Not hand-checked.

## LATEST (round 11): 26 Dec 2026, Meter 0.6.6 (d4f40fd, tag v0.6.6), Opus 5.6. analyser + meterdark.
- Twin of 0.6.5 (same audio code): graded from 0.6.5's stored windows. A library not re-read since 0.6.5 still needs that one read, and gets both versions from it.
- New in his scoring: barBins (how evenly the score trace spreads over the top bar) divides the score. Numbers can not be compared with 0.6.5's.
- OriginalStub gained a drawRect no-op. `--twin-test` picks its twin from the family that is NOT the freshest, and checks the newest version (`late`) comes out of the same read
  (it used to loop for ever when the newest version was a twin of the freshest).
- Run width stays 1058, as the plugin's scoring now is too: from 0.6.6 the number depends on it.

## (round 10): 24 Dec 2026, LEVEL-MATCHED GRADES by default, Opus 5.6. analyser + meterdark.
- `src/LevelMatch.h` = the plugin's `source/LevelMatch.h` (keep identical). `levelMatched()` and `gradeWindows()` in LabHints. LevelMode, levelGrades, normalised / mix are gone.
- Kept in grades-<vid>~matched.csv ("rate" `Library::kMatched`): `matchLevels()` after every analyse / rescan, and at the end of upgradeOldRows for whatever is missing. Always from stored windows
  (96 kHz of the family, else native), never audio. Old levelgrades-*.csv are deleted.
- TrackStore `readings(v, matched)` / `readingRow(v, id, matched, ...)`; a track without a matched row yet is left out (shows as not graded), never shown with a file-level grade.
- One choice for every tab: `LibraryView::levelBox` (view.json "level": matched / file). LABs replay with the same choice; labRate() is 96000 for every version when matched.
- Lean records are built matched (meta level = matched; older ones are rebuilt by "Build records"); peak overlay line stays real level; the replay block keeps the windows as measured.
  Shared records graded the other way are labelled; the LABs regrade them from their replay block.
- hintLAB export writes preset version 12 (`pluginVersion`): keep in step with the plugin.
- Tests: replaytest checks matched grades of really turned-down audio per window family; CI grades one track at 1, 1/2 and 1/8 volume and wants one matched grade.

## (round 9): 24 Dec 2026, Meter 0.6.5 (e006fcd, tag v0.6.5), Opus 5.6. analyser + meterdark.
- Upstream rewrite in 0.6.4 (parallel dots score mode), tuned in 0.6.5 the same day (only 0.6.5 listed). The grade is ONE NUMBER: (int)numberScore, 1 best, blank >= 1000.
  Gone: totalPackage / authority / power / detail letters, directions text, cumulative / duration. New: "+" / "-" per meter (lowest / highest of storeR/G/B), score bars, top-bar trace.
- AUDIO CODE CHANGED (departures no longer reset per window, signed, 100x faster): 0.6.5 is a NEW WINDOW FAMILY. upgradeOldRows re-reads the audio of every track once (resumable).
- Generator: `letters` = "peakPrevGrade" in the struct; number-only versions get grade = bonus = trimmed bonusScore, directions = plusMinus() ("slew +, peak -"), bonusValue capped at 1000.
  `MeterVersion::hasLetters`. New rule for blackLine `*0.3f`.
- GradeRank: `splitNumber` (30-Abbd, 12, 12N, 12M); "0" counts as 1. `LevelMode::mark(grade)`: a blank grade gets no N / M.
- FIXED: scanVersions wrote the anchor-rate windows but never listed them in meta.json rate_runs, so readCoreAt could not find them (`addRateRuns`).
- FIXED: ReplayPack dropped signs; negative columns now survive (block format byte 2; format 1 still read). FIXED: TrackStore only uses a replay block for versions of the same family.
- Storage: `coreFileGz` (.csv.gz, read first; plain .csv still read), twins no longer get their own copy, `removeDuplicateWindows` deletes byte-identical old copies after an upgrade.
- upgradeOldRows: every family's anchor-rate rows are filled, scan results go through the batched writer (`GradeSink`), progress shows time left.
- Full table: letter columns only for versions with letters; column layout remembered per set of columns (view.json "layouts"); letter filters skipped for number-only versions.
- `--twin-test` simulates an old library: twin from stored windows, 0.6.5 from the audio, 96 kHz windows of both families found, pack signs, duplicate removal.
- Speed note: scanning is dominated by paint (the scoring), not the audio loop, so replaying a twin saves nothing.
- meterDARK and the CLI give the same 0.6.5 number for the same WAV at 48k and 96k (checked with an off-screen harness), at any window size.

## LATEST (round 8): 17 Dec 2026, Meter 0.6.0 + 0.6.2, Opus. analyser + meterdark.
- Versions cleaned up: a "meter-update-bot" had added `0.5.9-30ecb15` (same scoring as 0.5.9-d2e899e: only the JUCE 9 editor line differs) and `0.6.0-f38e6ff`
  (Chris's VERSION file still said 0.6.0, but f38e6ff is the v0.6.1 tag). Both removed. Now: 0.5.5, 0.5.6, 0.5.7, 0.5.8, 0.5.9-d2e899e, 0.6.0-36039b3 (tag v0.6.0),
  0.6.2-da4dace (tag v0.6.2). Use the TAG's version, not the VERSION file. v0.6.1 (f38e6ff) scores exactly like 0.6.2 (0.6.2 only redraws the nub): not listed.
  The bot is not in this repo's workflows (probably a scheduled task elsewhere); it labels by VERSION file and adds upstream HEAD, so watch for duplicates.
- Scoring: 0.6.0 shows a number always (1..100) and prefixes "+" when cumulativeUp*1.1 >= durationUp (steady build); 0.6.1 caps cumulativePlus at 1.1x
  durationPlus (was 1.618x). GradeRank: gradeNumber skips "+", gradePlus(), compareGradeText puts +N before N; Filters bonus box 1..100; selftest cases.
- meterDARK on 0.6.2 (kChrisVersion 602): takeScores copies cumulativeUp/durationUp/indicateUp/animateUp; nub drawn as Chris 0.6.2 (size sqrt(vS*animateUp*factor),
  brightens to grey/white with factor) with a white outline on the dark skin. 0.5.9-style nub kept for kChrisVersion 509..601.

## LATEST (round 7): 12 Dec 2026, Meter 0.5.9 (d2e899e), Opus. analyser + meterdark.
- Upstream (d2e899e "Score numbers and a score nub"; the JUCE 9.0.7 / Pamplejuce commits around it change only Chris's build + one editor line using the JUCE 9
  trackProperties API, which neither generator extracts, so our JUCE 8 pin stays). Scoring: the A-balance gate of 0.5.8 is gone: number = 100-(int)min(x*100,99),
  shown unless it is 100 (i.e. almost always), directions always set. New `scoreNub` = clamp(cumulativePlus/durationPlus, 0..1), drawn by Chris as a dot on the
  moving line. Audio code identical -> twin of 0.5.6.
- Both stubs (analyser OriginalStub.h, plugin ChrisMix.h) gained fillEllipse/drawEllipse no-ops (Chris's nub drawing).
- meterDARK draws the nub itself when kChrisVersion >= 509 (AirwindowsUI.cpp after the moving line; tone-colour fill, white outline on the dark skin); takeScores copies
  `scoreNub` with `if constexpr (requires ...)` so older chris layers still build.

## LATEST (round 6): 24 Oct 2026, Opus
- Tag fill only looked up tracks with BOTH artist and title (user value or file tag); most of his files have neither (names live in the file names), so a 5000-track
  library gave ~91 lookups. `tagfill::fromFileName` (track numbers, A1 sides, "Artist - 03 - Title", underscores, en/em dashes) + `Options::fileNames` (fills empty
  artist/title, source "filename" in the log, undoable) + lookups search with value -> tag -> file name -> folder artist. Summary has titles/needOnline/noName. Cases in --tagfill-test.
- Overview grade = `TrackStore::readingRow(LibraryView::gradeVersionId(), id)` (96 kHz else native) instead of the lean record's grade; reloads when the Full table's
  version changes; header "Grade <version>". Shared records keep their record grade.

## LATEST (round 5): 23 Oct 2026, Meter 0.5.8 (11a8ac8), Opus. analyser + meterdark.
- 0.5.8 changes one line of Chris's scoring: the number shows when 100-(cumulativePlus/durationPlus)*100 <= 99 (was 80) AND (int)allMatch >= 27 (balance A). Audio code
  identical -> twin of 0.5.6 (`sameWindowsAs`). Added to analyser/original and plugin chris/; both generators run; meterDARK on 0.5.8 (kChrisVersion 508, VERSION 0.5.8).
- FIX: `readCoreAt` now picks any rate_run of the same window family (windowSource equal), reading the file under that run's core_version; tracks scanned while 0.5.7
  was newest have their anchor-rate windows filed under 0.5.7, which the 0.5.7 round's fallback (vid -> root only) missed. upgradeOldRows checks rate files across the
  whole family. --twin-test now files the old windows under the newest other family member (0.5.7) to cover exactly that.
- "Numbered" = `mdark::gradeNumber(grade)` (GradeRank.h, the number shown in the grade) instead of bonus_value 1..80 (Overview sort key, LAB shared tracks);
  Filters bonus box 1..99; How-to-read text updated; selftest cases.

## LATEST (round 4): 22 Oct 2026, share-pack fixes + Meter 0.5.7, built by Opus (PLAN-NEXT.md). analyser AND meterdark branches.
- Packs: `Library::exportPack(out, full, ids, names=true)` writes "name" (Overview name from current values, else `Library::fileTitle(file)`) and refreshes tags;
  `importPack(in, added*, newIds*, updated*)` says "N new, M updated"; GUI share menu has with/without names; import runs on the pool. Overview: shared records always
  shown (filters only judge own tracks), toggle "Shared: shown/hidden" in `overview-settings.json`, status "N tracks + M shared" + `notice` (last import/build message);
  `sharedRecordName()` (MainGui.cpp) used by Overview + LABs. Old packs: "Shared track <id6>".
- TrackStore race fix: per-track epochs (`dataEpoch`, `winEpoch`) + global `epoch`; a reader keeps its disk read only if the stamp did not move during the read.
- Meter 0.5.7 (e0faab5): `analyser/original/0.5.7-e0faab5`; make_original_scorer.py writes `MeterVersion::sameWindowsAs` (identical audio-thread code ->
  0.5.7 twins 0.5.6). `readCore`/`readCoreAt` fall back to the twin's files (`Library::windowSource`). `upgradeOldRows` replays missing grades at native AND anchor
  rates (only where that version family's rate windows exist) and writes them batched (`putGradeRows`, 300 rows per flush). `analyseHashed` replays twins before
  any audio rescan. Lean records rebuild when built with another Meter version. CLI `--twin-test` (CI): a 0.5.7 grade from 0.5.6's windows == scanning the audio.
  New scans still capture every version (twin capture not skipped: the paint/scoring is needed anyway, the saving would be small).
- meterDARK (meterdark branch): built on 0.5.7; Current.h has `kChrisVersion` (507); slew line keeps its body where 0.5.7 thins it, `brightCut` turns it yellow.
- LabView: hints recompute once after the last batch of a big change, not per batch.

## LATEST+++: 21 Oct, the TRACK STORE (PLAN-NEXT.md, steps 1-4 and 6; step 5 not needed unless the LAB line "Loaded N tracks in X s" is slow, > ~20 s)
- `analyser/src/TrackStore.{h,cpp}`: the library in memory, built once per launch (MainComponent::setFolder creates it BEFORE the worker starts). Library reports each change as a `ChangeNote` (Engine.h `onChange`); the store applies it to that track only and logs a `StoreChange`. Views poll `store->seq()` and `changesSince()` (false = log too old, rebuild from memory).
- Full table (`LibraryView`), Overview (`GlanceView.inc`: makeItem/gather/applyChanges) and both LABs (`LabView.inc`: makeTracks/load/applyChanges/removeTrack) read from it; `changeCount` polling is gone from the tabs. Window data lives in the store (`windows`/`loadWindows`, kept per version|rate|blocks); LabView `Track` only points at it.
- LAB: first load only blocks scoring ("Loading tracks: N of M"); later new/changed tracks arrive ≤25 per tick while not scoring; a removal erases the row and the parallel vectors. Level mode (normalised/mix): new tracks appended later get the plain grade until the next full load.
- CLI test: `--store-test` (CI greps "Track store checks: all passed"). Not yet hand-checked by the user: endless "still loading" gone, editing a value does not reload the LABs, adding tracks keeps LAB results.

## LATEST++: 21 Oct, gradeLAB crash fix + "Re-score selected"
Crash causes fixed in LabView.inc: (1) workers wrote `scoreResults[i]` while the table read it (juce::String race) -> now `scoreWork`, moved to `scoreResults` when all done; (2) `rescore()` could start while `load()` was running (blocksToggle sets loaded=false), then `tracks` was replaced under the jobs -> refused while loading; (3) try/catch around each job, sanity limits in unpackWindows. Pressing Re-score while another scoring runs is queued (`queuedRescore`). New `selectedButton` ("Re-score selected", `rescore(false, true)`), table multi-select on, selection kept across refresh. Not reproduced (no GUI here): confirm by hand.

## EARLIER (19-20 Oct)
## LATEST: 20 Oct 2026, steps 1-5 of PLAN-NEXT.md built by Sonnet (read this, then do STEP 6 below)
All on branch `analyser` (app). The plugin was not touched in this round. Nothing merged into main. CI was used for compile/test; nothing has been run on his Windows machine.
1. Overview (GlanceView.inc): everything scales with the window height (`ui` factor, 1.0 at ~780 px, up to 1.7); the yellow time + who-leads readout moved to the head row (centre, large);
   a details block under the legend (artist, album, year, genre, BPM/key + confidence, format, added, per-Meter-version grade/values/directions) shows when >= 70 px is left.
   Data is cached per selected id (`buildFacts`: reads the index row, the grade tables at 96 kHz, the user values). Not hand-checked: layout at the user's normal size should be unchanged except the readout position.
2. Full table (MainGui.cpp, LibraryView): "Apply filters: on/off" button (remembered per library in `fulltable-filters.txt`). On = Filters' conditions + (if the Library's "Lab uses filtered tracks" is on) `labSet()`, i.e. exactly what the Overview/LABs use (exclusions, one copy of each song). Off = every track. Count shows "(filters on)".
3. gradeLAB Preview was REMOVED (21 Oct): nothing scores until "Re-score selected" / "Re-score library" is pressed; pressing either while scoring sets `cancelScoring` (jobs skip, earlier results kept). `rescore(bool selection)`; `lastWasSelection` + `sampleMask` only for the selected run.
4. Fill missing tags: `src/TagFill.h/.cpp` (engine, in MDARK_ENGINE_SOURCES) + `TagFillPanel` dialog in MainGui.cpp ("Fill missing tags..." in the Full table) + CLI `--fill-tags [--folders-only] [--discogs-token T]` and `--tagfill-test`. Folder rules: genre folder above the file -> genre; Genre/Artist/Album/track -> artist + album; a year in the album folder name -> year (artist/album are NOT guessed without a genre folder). MusicBrainz: recording search, score >= 90, earliest year, most-voted genre/tag. Discogs (token kept in the app's settings folder `meterDARK Analyser/discogs-token.txt`): earliest year, first genre; its genre beats MusicBrainz's. Folder values win. Only empty fields; written as user edits via the new `Library::setUserValues` batch; `tagfill-log.csv` + `Undo last fill`; answers cached in `tagfill-cache.json`; 1.1 s between requests; User-Agent `meterDARKAnalyser/1.1 ( https://github.com/Forty8k/Meter )`.
   VERIFIED: the rules and both parsers on made-up paths / hand-written sample JSON (`--tagfill-test`, run in CI). NOT VERIFIED: any real call to musicbrainz.org or api.discogs.com (this workspace cannot reach them), the exact JSON field names against the live APIs (check `parseMusicBrainz` / `parseDiscogs` first if lookups return nothing), whether WinINet honours the custom User-Agent header, and the dialog's look.
5. hintLAB/earlier rounds are unchanged (see the sections below).

## STEP 6 BUILT (Opus, 20 Oct): gradeLAB settings to meterDARK
- Plugin (meterdark): tools/make_chris_layer.py now turns the same 16 constants the analyser's gradeLAB tunes into `mdP.<key>` in the TUNED copy only (defaults = Chris's exact values;
  replacement counts checked equal to the analyser's tunable copy for 0.5.6), writes `kGradeLabKeys` and `kId`. source/GradeTuning.h reads <app data>/meterDARK/grade-tuning.xml;
  PluginEditor::applyGradeLab() puts the values into chrisTunedMeter.mdP when the file's meterVersion == chris::kId and the user has not clicked it off. gradeTuned (the *) =
  (grade tick && Detail decay/fill gate) || gradeLAB values differ from stock. The Detail settings only reach the tuned copy when "grade" is ticked (before: always set, but only used then).
  Bottom-row markers: "hintLAB" / "gradeLAB" yellow when active, click = "... off" for this instance (not saved), click again = back on; "gradeLAB (other Meter version)" when ignored.
- Analyser (analyser): gradeLAB buttons "Export to meterDARK" (writes the file; not width / detailDecay / fillGate) and "meterDARK back to stock" (deletes it).
- NOT hand-checked: the plugin reading the file live on his machine, the marker clicks, the layout of the extra gradeLAB buttons.

## (original brief) FOR OPUS: STEP 6 (gradeLAB settings to meterDARK)
Goal (from the user): link gradeLAB to meterDARK like hintLAB. No gradeLAB controls in meterDARK. "Export to meterDARK" on the gradeLAB tab pushes the constants; meterDARK shows "gradeLAB" in YELLOW on its bottom row (like the "hintLAB" text, AirwindowsUI.cpp ~line 782), clickable to switch it off and return to stock for that instance; the grade then shows `*`.
Where things are:
- Analyser: `mdark::ScoreParams` (OriginalScorer.h) = the constants gradeLAB edits (decayPeak/Slew/Bass, binCap, curvePS/Bass, gradeExp, gradeRise, balanceExp, letterExp, clipLevel, clipDecay, clipDecayBoth, clipWeight, blackLine, toneDecay, width, detailDecay, fillGate) plus `paintEvery`; they apply to ONE Meter version `mdark::tunableVersionId()` (newest original, 0.5.6). `scoreParamInfo()` lists keys/labels. gradeLAB is mode 1 of LabView.inc; `saveScoreSettings()` already writes these as JSON; add `exportToMeterGrade()` writing `<app data>/meterDARK/grade-tuning.xml` (root `metergradetuning`, attributes = the keys, plus `meterVersion`, `exported` time).
- Plugin (branch meterdark, /root/Meter-plugin): Chris's code is `source/chris/*` (generated, never edit). meterDARK already runs a second, tuned copy of it (`chrisTunedMeter`, PluginEditor.cpp ~line 201: used when `tune[12]` (grade tick) is on and Detail decay/fill gate are non-zero) with Detail decay and fill gate added by meterDARK's own patch of the generated copy. Look at how the generator (scripts that produce source/chris and the tuned copy) injects `detailDecay`/`fillGate`; the cleanest design is to feed the other ScoreParams constants into the tuned copy the same way (as runtime settings), without editing Chris's files by hand: extend the generator, regenerate, never hand-edit.
- Reading the file live: follow `LabTuning::reloadIfChanged()` in AirwindowsUI.h (checked about once a second; `fromFile`, `loadedTime`). Apply only when the file's `meterVersion` equals the version meterDARK's tuned copy is built from; otherwise stay stock and show a dim "gradeLAB (other Meter version)" note.
- UI: next to the "hintLAB" marker on the bottom row; yellow while active; click = disable for this instance (and the hintLAB marker should get the same click-to-disable behaviour: today it is only a marker). `*` after the grade while gradeLAB is active (see `scoreStr`, AirwindowsUI.cpp ~616, and `gradeTuned`).
- Rule: at stock values / off = Chris's exact behaviour. Both builds (Pamplejuce on `meterdark`, "meterDARK Analyser" on `analyser`) must be green; bump the preset/project version only if saved state changes.

## STATE AFTER THE BUILD (read this first)
All ten stages are built on the `analyser` branch (app) and `meterdark` (plugin, preset/project version 11). Nothing merged into main.
CI is the only compile/test run so far; nothing has been run on his Windows machine or his real library. Releases are SWITCHED OFF
(`release` job is `if: false` in .github/workflows/analyser.yml): download builds from the Actions tab (artifact meterDARK-Analyser-Windows).

What exists now:
- Plugin: grade `*` only when the grade is changed (Detail tune in the scoring, or a level mode); hide-hints tick (tune17); "hintLAB" marker;
  weight = thin <-> full (level-weighted bass position, 300 Hz thin / 60 Hz full); dark <-> bright is ONE gauge (balance tune18, distances tune4/tune5)
  with a width shade; frequency push retired (tune10 unused).
- Analyser: ranked grade filters (Stage 2); hintLAB (hints only; same maths as the plugin in LabHints.cpp) with "Measure low end" + scatter plots
  of old/new weight against the real low end (4a, needs his library); gradeLAB tab (the original-scoring experiment; "Use replay blocks" regrades
  from lean records and from shared records); new Library tab = overview (selected track, big tone bar, overlay lines, weight/peaks/slew bars,
  details, play/seek, three-column list, Compare versions, audio source box, Share packs...) with the old table behind "Full table".
- Lean records: `lean/<id>.lnr.gz` in the library (src/LeanRecord.*, src/ReplayPack.h). Build with the button, or CLI `--lean` / `--lean-check`.
  Replay block precision: 16 bits (zero differences; 14 also clean on synthetic music, 12 and below not). About 30 KB per minute compressed
  for the replay block (about 120 KB for 4 min), about 9 KB for the display part. Window data per track is not removed from disk.
- Share packs: `.mdarkpack` (CLI `--export-pack file [--full]`, `--import-pack file`; app: Share packs...). Imports go to `lean-shared/`.
  Records are keyed by the audio's content hash; they contain no path or file name. CI checks that.
- Audio source: editable "Source" column in the full table, box in the overview; stored in user.csv ("source") and in the lean record.
- Generator change: `OriginalResult` now also carries storeR/G/B and outputVol (the top bar colour of the latest window); regenerated `src/gen`.

WHAT HE MUST CHECK BY HAND (not testable in the cloud):
1. Plugin in a DAW: no `*` at factory settings at any session rate; `*` appears with Detail tune "grade" ticked or a level mode on; hide-hints tick;
   "hintLAB" marker position; thin/full and the one dark/bright gauge + width shade look right; presets/projects from version <=10 load without surprises.
2. hintLAB on the real library: "Measure low end" (first run takes minutes), read the two correlation numbers r (new weight should beat old);
   "Level test"; then "Export to meterDARK" and watch the plugin follow within a second.
3. Library overview on the real library: press "Build / update records" (then `--lean-check` from the CLI proves every replay block regrades
   to the same grade; it exits with 3 if not), look at the big tone bar vs the plugin's top bar for a track you know, the weight/peaks/slew bars,
   play/seek, sorting by grade, Compare versions on a song you have twice, setting Source.
4. Sizes: the real per-track and whole-library size of lean/ (the CLI prints the average KB and total MB). Decide about dropping fine blocks / pitch.
5. Share packs: export a display and a full pack, import into a second library, check shared rows show "(shared)" and gradeLAB "Use replay blocks" includes them.
6. Saved filters (filters.json) migrate and still match; ranked grade filters give the expected tracks.
Known limits: per-meter tone bars in the records are the analyser's port of scoreColumn (check by eye against the plugin); shared records
have no audio to play; "best version" = best grade, then higher sample rate; packs only carry the newest Meter version's block.

Owner: Forty8k (Windows, works at 48 kHz, listens via Tidal at -14 LUFS). Library ~2,900 tracks, mostly 96 kHz 32-bit WAV
(E:\Media\Reference Mixes / D:\AUDIO\REF Mixes).

## His rules (always)
- Explain things plainly, keep his own label words.
- **No builds without his go.** Pushing counts: `cmake_ctest.yml` runs on EVERY push to any branch, `analyser.yml` on pushes touching
  `analyser/**`. Notes-only commits: put `[skip ci]` in the message.
- **Never merge into `main`.**
- **Never hand-edit generated files** (`source/chris/`, `analyser/src/gen/`). Chris Johnson's code is never edited.
- Every new setting: 0 / off = stock behaviour, except the 96 kHz rate which is on by default (his choice).
- Work in stages, one at a time, and report back after each before starting the next.

## Repo (GitHub Forty8k/Meter, fork of Airwindows Meter)
- `meterdark` = the meterDARK plugin. CI "Pamplejuce": Windows + Linux must pass (macOS always fails on signing, ignore).
- `analyser` = the Analyser app in `analyser/`. CI "meterDARK Analyser": build, selftest, level test, replay test,
  command-line end-to-end, snapshots, auto release `analyser-b<run>`.
- Generators wrap Chris's code: plugin `tools/make_chris_layer.py` -> `source/chris/`;
  analyser `analyser/tools/make_original_scorer.py` -> `analyser/src/gen/`. Upstream sources: `chris/<ver>/`, `analyser/original/<ver>/`.
  New Airwindows versions drop in this way: the plugin stays a skin on top.
- `gh` works with REST only (`gh api ...`). `git push` prints a "repository moved" warning (harmless).

## Words used here
- **Chris's directions** = his "allow fullness / allow detail / allow activity" line. meterDARK does not show it.
- **Hints** = meterDARK's own readings that replace Chris's directions (today: light/heavy, headroom/squashed, dark/bright).
  They are the owner's attempt to make the directions useful. They never touch the grade (the one link: Detail decay / fill gate also
  go into the grade when the Detail "grade" tick is on - see stage 1).
- **Window data / core** = the 18 values Chris's audio loop sends per window (~23.4 windows per second at any rate).

## meterDARK (plugin) - what it is now
- Skin over Chris's Meter 0.5.6 (0.5.5 also kept): dark mode, per-meter tone bars with coloured playheads, legend on the main tone bar,
  display-only peak and slew trims (0 to -24 dB, never touch scoring).
- Scoring always runs at the default 1058x698 meter area, off screen (grades no longer depend on window size).
- Anchor rate: Chris's loop gets a scratch copy converted to 96k (tune[13], default on). Host audio never touched. `source/Resampler.h`
  (identical copy in `analyser/src/Resampler.h`).
- Level modes (tune[14]): matched (default) / original / normalised. See round 10.
  Display always shows the real level.
- 17 tune settings (`kTuneCount`), saved by index as `tune0..tune16`. Presets/projects version 9. `defaults.xml` = default preset for NEW instances.
- `lab-tuning.xml` in %APPDATA%\meterDARK = the hint constants, read live (about once a second). Only affects hints.
- The hint maths lives TWICE: plugin `AirwindowsUI.cpp` (scoreColumn) and analyser `LabHints.cpp` (simulateHints). Every hint change
  must be made in both, identically.

## Analyser (app) - what it is now
- Add tracks: scans with every Meter version's own loop at the file's rate plus 44.1k and 96k (capture 1.2). "Rescan library..." upgrades old tracks.
- Library: always shows 96 kHz readings. Columns, own columns, CSV import, duplicates, grade sort (Chris's order, full tie-break),
  Filters dialog (saved sets, default exclusions, one copy per song, stored in filters.json).
- Lab: hints simulation, Level test, "Set triggers from the library", Re-score library (tunable copy of Chris's scoring: `ScoreParams` in
  `OriginalScorer.h`), "Export to meterDARK".
- Per track on disk now (4-min 96k track, uncompressed): fine blocks 6.95 MB (only used to re-estimate BPM), window data as CSV for two
  versions 1.94 MB, window data at 96k + 44.1k 0.82 MB, pitch 0.15 MB (unused after the scan) = ~9.8 MB, roughly 8-9 MB gzipped,
  ~25 GB for his library (estimate, not measured).

# THE PLAN (agreed 19 Oct). Build in this order, one stage at a time, report after each.

## Stage 1 - plugin: the grade `*`
The `*` means ONLY "this grade differs from Chris's stock grade". Show it when:
- Detail "grade" tick (tune[12]) is on AND Detail decay (tune[6]) or fill gate (tune[7]) is above 0 (this is today's `gradeTuned`), or
- a level mode is on (tune[14]: normalised or mix).
Never for: the anchor-rate conversion, hint settings, lab-tuning.xml. With factory settings: no `*` at any session rate.
Code: `AirwindowsUI.cpp` line ~614 (drop `gradeConverted` from the condition) and the comments around `gradeConverted` in
`PluginEditor.cpp` (~205) and `AirwindowsUI.h`. `gradeConverted` can be removed if nothing else uses it.

## Stage 2 - Analyser: grade filters as ranked fields
A grade like `30-Abbd` = bonus (1-80, lower better, often absent), letter (A best ... Z), then authority / power / detail.
Each sub-grade is ONE ordered scale: lowercase s (little) ... a (plenty), then capitals A ... J (K for detail) = exceptionally strong.
Filters get five fields: Bonus (number range, "none" ranks last), Letter (range), Authority / Power / Detail (each: at least / at most /
between / is capital). E.g. "Detail at least b", "Power capital", "Bonus 1-40". Not text matching. Sorting already uses the right order.
Saved filter sets in filters.json must keep loading (add a version field if the format changes).

## Stage 3 - hints switch, hintLAB name, export fix
- Plugin: new setting **"hide hints"** (0 = hints shown, so the 0-is-stock rule holds): hides meterDARK's hints from screen entirely.
  Add it as a NEW index at the end (tune17), never reuse an index. Bump presets/projects and defaults.xml to version 10.
- Analyser: rename the Lab tab to **hintLAB** (gradeLAB comes later, stage 8). Keep the file name `lab-tuning.xml` (compatibility).
- Export to meterDARK - why it seemed to do nothing (from reading the code, not tested):
  1. the constants only change hints, never grades or tone colours;
  2. exported Detail decay / fill gate only reach the grade if the plugin's "grade" tick is on;
  3. trigger values go into `defaults.xml`, which only NEW instances read (open projects keep their own);
  4. exporting untouched values = factory values = no change;
  5. a fresh `defaults.xml` is written as `ver 7`, which makes the plugin reset level mode on load. Write the plugin's current version.
  Fix: export writes the current version; the confirmation lists each value that differs from factory (or says "these are all factory
  values"), and says plainly that triggers apply to new instances and open projects keep their own.

## Stage 4 - hint rework (plugin + analyser, identical maths in both)
Do 4a first and show him the result before 4b/4c.
- **4a. Weight test in hintLAB.** For every track: the current weight reading vs the track's real share of energy below ~125 Hz
  (from the fine blocks' octave bands, F_BAND0.. in `Capture.h`: sum of the 31/62/125 Hz bands over the audible part, divided by all bands).
  Also the new "thin/full" reading below. Show both as scatter plots + correlation. Fine blocks must be kept for this.
- **4b. Weight becomes thin <-> full** (labels "thin" / "full", replacing light / heavy). Finding: today's dot mass is
  sqrt(zero-cross length x level) + (peak/140)^4 after level matching, and the peak^4 part dominates (a window at the reference gives
  ~2.2 on a 2.0-5.4 scale), so it mostly measures density - which dynamics already covers. (From reading the code: 4a checks it.)
  New reading: the average of Chris's bass position (from zero crosses) over the audible windows, each window counted by its peak
  relative to the track's own ceiling (so it does not depend on how loud the track is), mapped to 0-1.
  Remove: lowPushHz, lowPushFullHz, highPushHz, highPushFullHz, lowPushGain, highPushGain, peakInfluence, peakDiv, peakPow, and tune[10]
  (frequency push, index retired - leave it unused). Keep: balance point tune[9], thin distance tune[0], full distance tune[1], hint speed tune[8].
  CAREFUL: the weight block also computes massCeil, the level reference, detailF (used by Detail's level match and the quiet gates) and the
  dynamics spread. Those must stay working.
- **4c. Dark <-> bright becomes ONE gauge** like the other two. Each window is green (peaks ahead of slews = dark), red (slews ahead =
  bright) or neutral (close together = balanced). Reading: tilt = weighted red share - weighted green share (same run-length / lone weighting
  as now), -1 dark ... +1 bright, balance point in the middle. PLUS a **width** shade behind the needle = red share + green share (how much of
  the time is not neutral), so a balanced track and one flipping between dark and bright look different.
  Settings: balance point (NEW index tune18), dark distance (tune4), bright distance (tune5). Remove brightSpread. Keep detail gate, run
  length, lone weight, detail decay, fill gate.
- Version bump to 11: older presets reset the changed settings (tune0, tune1, tune4, tune5, tune9) to the new defaults, as earlier bumps did.
  "Set triggers from the library" must handle the new gauges. hintLAB's level test must still pass.

## Stage 5 - measure the replay block (no format change yet)
Goal: one small block per track that rebuilds grades, tone bars and hints exactly, with any Meter version that reads the same values.
Chris's 0.5.6 scoring uses ALL 18 window values (peaks, slews, zero crosses -> scores; beam/departure lines -> the black line in the bonus).
His bins fill and drain every window, so totals are not enough: the window data itself is the minimum.
Replay block = the 96k window data (18 values x ~23.4 windows/s), each value as a log-scaled integer, delta-coded, compressed.
16-bit = 202 KB per 4 min before compression (estimate 120-200 KB after).
Test (a CLI command + CI-style check): replay his whole library from blocks at 16, 12 and 10 bits vs the exact data; count tracks whose
grade, bonus or tone colours differ. Report sizes and differences. Use the smallest precision with ZERO grade differences. Report to him
before stage 6.
Limit to state honestly: if Chris adds a NEW reading in a future version, the audio is needed again.

## Stage 6 - the lean record (local format + converter)
Per track:
- **Display record (~7 KB compressed, 1024 columns per track; tracks under ~44 s get one column per window):**
  overall tone bar (Chris's tone colour per window, averaged into columns, RGB 1 byte each), weight / peaks / slew tone bars (meterDARK's
  per-meter tone from scoreColumn: mirror that maths in the analyser like the hints, 1 byte each), overlay lines peak / weight / detail (Chris's peak, bass position, slew per window, 1 byte each),
  grade + sort values + Meter version, peak, true peak, LUFS, sample rate, bit depth, length, audio source, artist / title / album / year.
- **Replay block** (stage 5 size).
- Kept local only, never shared: file paths, own columns / notes, fine blocks, pitch, other rates' window data.
Converter: build records for existing tracks from their stored 96k window data (no audio rescan). Tracks not yet rescanned to 96k need
"Rescan library" first. The replay block can then replace the 96k CSV / float files on disk. Dropping fine blocks and pitch is HIS decision
later (after stage 4a); do not delete them.

## Stage 7 - new Library tab (his sketch)
- Top ~40%: selected track. Name; large overall tone bar with the grade, overlay lines on it; separate weight, peaks, slew tone bars;
  technical details (peak levels, sample rate, audio source); play / stop with a playhead and click-to-seek when the file is on this machine.
- Bottom ~60%: track list with only three columns: track name, small overall tone strip (drawn from the big bar's data), sortable grade.
  Stacked strips should show trends across the library. Search, filters, duplicates stay above the list.
- Full detail stays reachable: the current table behind a toggle, plus the double-click details window.

## Stage 8 - gradeLAB
Its own tab beside hintLAB: sliders for `ScoreParams` (decays, bin cap, curves, grade/letter curves, clip handling, black line, tone decay),
before/after grades across the library, replayed from the replay blocks (so it works on shared tracks too). Grades from gradeLAB settings
in the plugin, if ever exported, DO count for the `*`.

## Stage 9 - audio source + versions
- Audio source field (Tidal, Spotify, Apple Music, vinyl, CD, HDtracks, Qobuz, other / his own words): set per track, on a filtered
  selection, or by CSV import. Stored with his own values (user.csv), shared in packs.
- Duplicates grouped by song; mark the best version; compare two versions with tone bars stacked on the same time scale
  (e.g. vinyl original vs modern remaster).

## Stage 10 - share packs
- Display pack (records only, ~7 KB per track) and full pack (records + replay blocks). Import merges others' scans; each record keeps
  its Meter version. Shared: never paths or private columns.

## Still open
- Chris's own reference rate and loudness are unknown (96k and -11 LUFS are assumptions).
- The 25 GB library size is an estimate; stage 5 should report the real figure.

## Chris's own explanation of Meter 0.6.8
`analyser/CHRIS-ON-METER.md` on the analyser branch: notes from his video, with his rule that red slew dots stay under the RMS line (in meterDARK since 30 Dec 2026).

## Chris's rules, measured (30 Dec 2026)
- gradeLAB button "Chris's rules" / CLI `--rules-test`: `RulesTest.h/.cpp`. 39 measurements a song from the stored windows (highs against the RMS line at real and matched level, evenness and size of the clouds per 8 s, red and blue dots, tonal centre, clipping) -> rules-songs.csv, rules-result.txt. Nothing is chosen in the app, so all songs count there; `kept_aside` is in the file for anything chosen later.
- The Shape test's gain (63 to 68 % for hits against never charted, same genre) vanished within the same artist (63 % for the target alone, 51 % with the shapes; 97 artists): it was learning whose songs are in his collection. So it is not in the hit target. SAME ARTIST is now the check for anything that beats never charted songs.
- To make that check stronger: album tracks that were never singles, 3 each from 250 artists with a hit (a playlist script he runs himself; not in the repo).

## To measure with the next Analyser build (30 Dec 2026, he said: bear it in mind, no build yet)
- Do quieter moments in hits lean brighter or warmer than their loud ones? Add to the "Chris's rules" test, per song: the slope of tone (slew dot over peak dot, in dB) against level (level-matched peak, in dB), and the median tone in a few level bands. Compare hits by genre and decade.
- Why: he asked whether warm / balanced / bright (areas and colours) on meterDARK's detail map should curve like the highs line. Kept straight for now: tone is relative to the moment's own loudness, so it does not change with level; the curve is an absolute amount of highs. Only a consistent lean in the hits would justify leaning the areas.

## Idea to test: red area as a key, yellow as a clamp (31 Dec 2026, his idea, NOT approved to build)
- His idea: a song that never reaches the red area of detail (highs past full scale, under the hits' line) cannot get the top grades; reaching it persistently (perhaps by shape, as in foundation) grades well; long stretches past the yellow line push the grade down again.
- Checked on rules-songs.csv, each song placed among the hits within 5 years of it (`in_band` = red, `past_limit` = Chris's line, not the moved one):
  - KEY, some support: below the red that 19 in 20 hits have: 5% of the big hits, 9% of the smaller hits, 20% of the never charted. Mostly loudness (red v LUFS .81): as a yes/no at the 10% mark it wins .54 at the same loudness, .51 for big v small hits. Exceptions are ballads and quiet masters (My Heart Will Go On has none).
  - CLAMP, no support: above the level only 1 in 10 hits pass: 10% of big hits, 6% of smaller, 11% of never charted. Keep it as a mix warning, not from the hits.
  - Both on top of the hit target: hits v never .633 to .645 (same genre and years), big v small .605 to .600, same artist .717 to .69: nothing outside the error.
  - Persistence not measured yet for the red AREA. `red_even` (red DOTS spread evenly over the song, not the same thing) .64 for hits v never, .63 at the same loudness: worth a proper look.
- To measure next: per song, level-matched, the share of 2 s and 8 s stretches that reach the red area, longest gap without it, longest stretch past the line. The red area on the map is at real level while the hits' line is level-matched: a key would need both level-matched, or a mix with headroom could never open the lock.

## Built 31 Dec 2026 (his go): the two measurements above, in "Chris's rules"
- rules-songs.csv has 12 more columns, all level-matched: `red_area` (share of moments past full scale), `red_2s` / `red_8s` (share of stretches with at least one), `red_missing_s` (longest time without), `red_swing` (how much the share changes between 8 s stretches), `past_2s` (share of 2 s stretches with a tenth of their moments past Chris's line), `past_longest_s`, `tone_lean` (dB brighter for every 10 dB quieter), `tone_top` / `tone_4` / `tone_8` / `tone_14` (middle tone of moments 0-4, 4-8, 8-14, 14-24 dB under full scale). Two more lines in the panel and in rules-result.txt (his key and clamp), and a line on the lean of the tone.
- With random placement a share s of red gives 1-(1-s)^47 of the 2 s stretches: compare `red_2s` with that to see persistence apart from amount, and with `lufs`.
- He is loading about 750 never charted album tracks by hit artists; when he sends rules-songs.csv, rules-result.txt, index.csv and user.csv: same-artist check first.

## Results 31 Dec 2026, 7,033 songs (his key and clamp idea, and the lean of the tone)
- KEY, supported: hits come back to the red area more (`red_2s`): 64% +-3 v never charted (same years and genre), 60% +-3 at the same loudness, 66% +-10 same artist; but only 53% +-4 big v small hits. As a lock (under 10% of the 2 s stretches reach it): 2% of hits, 7% of smaller hits, 12.5% of never charted; about 5 times the odds at the same years and loudness. Exceptions: mostly crooners and ballads before 1970 (When a Man Loves a Woman, Imagine, Dean Martin). The typical hit: 92% of 2 s stretches, 66% in the 50s, 82% in the 60s, 95% in the 2000s: any use in the grade must follow the years.
- On top of the hit target (kept-aside artists, hits v never): 63.3 to 66.2% with red_2s; loudness alone gives 66.1, both 67.3. Same artist and big v small: no gain.
- CLAMP, not supported: stretches over 30 s past Chris's line: 8% of hits, 14% never, 4% smaller hits; no difference within the same years and genre. Billie Jean is past it nearly the whole song (283 s). Leave it as a mix hint.
- LEAN: hits get 2.6 dB WARMER for every 10 dB quieter (never charted 2.3; 2.2 in the 60s, 4.6 now), the opposite way from the highs line and small on a map 48 dB wide: warm / balanced / bright stay straight.
- Album tracks (750): no artist or year in index/user yet, so side = -1. Rough look, as one group against 402 hits by the same pool of artists: red_2s 56% +-3.5 (same at equal loudness), highs 54%. Needs album_tracks_found.csv (written by make_album_tracks_playlist.py) for the paired check by artist; match on title + length_s.

## The fair test: 246 hits against 738 tracks of (mostly) their own album, 31 Dec 2026
- All 750 album tracks matched to artist through album_tracks_found.csv (title + length_s; `/tmp/a7.py`, not kept). Same album name for 199 artists, and those give the same results as the rest, so it is not the mastering.
- Hit wins on: red area amount 63.4% +-4.6, `red_2s` 58.4 +-4.8, `red_8s` 58.8 +-4.0, red_swing 62.1, LUFS 62.7 +-4.7 (the hit is about 0.6 LU louder than its album mates), highs (margin_p99_matched) 59.6. Punch dots LESS evenly spread (even_peak 40.0), length 56.4 (longer). Tempo, tonal centre, cloud size, blue: nothing.
- Within 1 LU (281 pairs): red area 53.5 +-6.9, red_2s 52.4 +-7.1. In a paired model with LUFS red area keeps a little (z 2.3), red_2s not (z 1.2). So red mostly says "the fullest, most forward song of the album".
- LOCK (red_2s under 10%): 1.2% of hits, 4.6% of their album mates (gap 3.4 points, 1.4 to 5.6), 12.5% of the never charted. CLAMP: over 30 s past Chris's line 5.3% of hits, 5.0% of album mates: nothing.
- Not done: the hit target itself on these pairs (needs hit-target.csv with the album tracks in it).

## The hit target on hits against their own album's tracks, 31 Dec 2026: IT HOLDS
- 246 hits, 738 album tracks by the same artists (hit-target.csv with all 7,043 songs): the hit has the better number in 66.2% +-4.4 (every artist counts once); 60.2 +-6.7 within 1 LU; 66.4 on artists kept aside when the weights were chosen; 66 to 67% in every era, 64 to 65 in rock, electronic, soul / funk, pop, 79 +-19 in hip hop (14 artists). Middle number 23 against 28; inside 33: 82% against 68%. Best of four (hit + 3) 40%, luck gives 25%. The zones come from all 1,064 hits, these included, so slightly flattered.
- What sets the album tracks apart most: weak beat furthest off in 14% against 6% of the hits.
- His key as a cap (number no better than 40 under 10% of `red_2s`): 66.2 stays 66.2, it touches 7 of 738 album tracks. Red AMOUNT on top: 69.8 +-4.5, but with LUFS in it is not separate (z 1.3), so it would mostly pay for loudness. NOT BUILT, his words: no clear gain, no need for further builds, it is working well.
- Red amount on top, checked again when he asked: +3.2 +-3.1 on the pairs (66.2 to 69.3), +0.9 +-1.8 once loudness is in. Same weights on all other artists: hits v never +1.6 (-0.7 to 3.8), at the same loudness +0.2, big v small -0.1. Does not carry over: not built. Worth another look only with new songs.

## "detail" is now called "tone" (31 Dec 2026, his choice), in both apps
- Only what is shown. Code, saved settings, exported files and the hit target file still say detail / DETAIL keys: do not change those. Chris's own words stay too: the old grade parts authority / power / detail and his directions ("allow detail").
- The coloured bar over the whole song, "Tone" in the Overview, is now "Balance", as in the plugin, so the word means one thing.

## Hz against tone, first look (31 Dec 2026)
- Only per-song files here, so no dots from the library. Dots from the sound of his Teen Spirit video (AAC): one dot tells verse from chorus with .91 (AUC, trained on one pass, tried on the other) without using level at all; Hz v dB .93, tone v dB .91, Hz alone .86, tone alone .81, all three .95. The loud song piles up at 0 dB in both maps with level, not in Hz v tone. Riff against chorus: nothing in any view (.47 to .59). Speech: "s" sounds stand clear of the voice (high and bright) in it.
- Library, one average per song: Hz and tone go together (.75), hits sit where other hits sit 57% of the time against their own album's tracks: no better than tone alone. A real test needs the joint cloud per song in "Chris's rules".

## 1 Jan 2027: odd versions in the library (no code changed)
- He asked for a way to hide tracks Tidal brought in as the wrong version. `odd_versions_import.csv` (196 tracks; sent to him, not in the repo) adds a text column "Odd version" through Library > Import CSV: remix 125, live 18, bonus remix 17 (extra tracks of an expanded album), wrong version 14, new mix 14, acoustic 5, demo or instrumental 3. Remixes that were the hit (Macarena, Brimful of Asha, What Is Love 7 inch and so on) are left empty. The filter is "Odd version / is empty". Found by name only.
- Filters reach the Library list; with the "hintLAB uses the filtered tracks" tick also hintLAB and gradeLAB's comparisons. The HIT TARGET (HitKeeper) and the step 2 files (getEverySong) use every song whatever the filters say.
- Target refitted without the 11 hits marked wrong version or new mix: 95% of grades move by 1 or less (most 6), hit v never charted 72.4% either way. So no build is needed for this.
- Grade: NOT changed (still so after the builds of 1 Jan, 12:12). Waiting for his go after listening: the highs share past the line (gentle, squared, word "harsh") and every section's fault charged.

## 1 Jan 2027: LISTEN AND WEED OUT IN THE FULL TABLE (his go at 12:12; Opus 5.6). Waiting for his review
All seven points of the plan below are built; the grade is NOT changed.
- `Player.inc`: one `TrackPlayer` (MainComponent owns it) for the Overview and the Full table, and `PlayStrip` under the table. Space = play / stop in both views; while something plays, selecting another single track plays that one.
- Several tracks can be picked in both lists. `applyFilter` / `resort` keep what was picked by id. `LibraryView::askToRemove` is the one place that asks (Delete key in both lists, the button, the right-click menu), `removeNow` works on a thread through the new `Library::removeTracks` (each file read and written once: 828 tracks of 7,044 in 2.4 s with the reload). Then the track below is selected, and plays if one was playing.
- `rankCopies`: best / extra / different master (1 dB or more apart in LUFS), shown as a small tag in the Track column (no new column, so his saved column layouts stay) and as the filter field "Copy". "Remove the N extras..." appears while "possible duplicates" is on. On his library: 698 best, 828 extra, 253 copies of different masters; after removing the extras 251 red rows are left, all different masters but one pair.
- Values of his that only an extra has go to the copy that stays, in every removal of an extra.
- Going from one view to the other keeps the track selected and in view.
- Test: /tmp/ui/run.sh style (a copy of MainGui.cpp with private opened and a step list; not in the repo).
- Names: the Analyser still says "tone" for what meterDARK 3D now calls slew; change it once he has settled on the names.

## The plan it was built from (agreed 1 Jan 2027)
His complaint: to check one track he sorts in the Full table, switches to the Overview, searches for it again, plays it, goes back and finds it a third time to remove it. Everything must happen where he already is.
1. Play / Stop in the Full table: a button, the space bar and the right-click menu. Up / down moves to the next track; while something plays, moving on plays that one. Click along a small progress bar to jump. Playing must not change the sort, filter, search or scroll position.
2. Pick several tracks in the Full table: Ctrl+click, Shift+click, Ctrl+A (everything shown).
3. Remove the picked tracks together: one confirmation with the number and the first few names; Delete key too. Audio files are never touched. Write the index, grades and user files ONCE for the whole batch (removeTrack rewrites them per track). Afterwards the list stays where it was, with the next track selected, so he can carry on.
4. Remove (one or several) in the Overview as well.
5. Switching between Full table and Overview keeps the same track selected and scrolled into view, both ways.
6. Share one player between the two views (GlanceView's transport moved out), so two tracks can never play at once.
7. Red duplicates: Delete keeps the best copy (his idea). Each song's best copy gets a small "best" mark and the others are "extra". Delete on a red row names what goes and what stays, worst first, and stops when one is left (so it is no longer red). One button does the same for every song shown. Today nothing knows which copy is best for this: Delete takes the row that is picked.
   - Same master (loudness within 1 dB): keep the measured copy with the higher sample rate, then the plain name. His values (Chart score and so on) the kept copy lacks are carried over first (7 songs need it).
   - Different masters (1 dB or more apart): never chosen for him. Marked "different master" with both loudness figures, to play and pick. Reason: the 96k copy is often the loud remaster (Friday I'm In Love 96k -7.7 LUFS, 48k -15.3; Livin' On A Prayer -7.3 and -13.5), while the quieter one may be closer to the record that charted.
   - Size on his 1 Jan library: 1,779 red rows, 822 songs, 957 extra copies; 698 songs same master, 124 different masters. All files are 32 bit WAV, so format does not separate them.
Separate, still waiting for his verdict after listening: the highs share past the line in the grade (gentle, squared, "harsh") and every section's fault charged (Analyser and meterDARK 3D).

