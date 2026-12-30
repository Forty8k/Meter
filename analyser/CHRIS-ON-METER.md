# What Chris says Meter 0.6.8 is doing

Notes in our own words from his video "All About Airwindows Meter" (46 minutes, sent by the user on 30 Dec 2026): his speech and the separate text along the top. The speech was transcribed by machine. Checked against `original/0.6.8-abb9b21/AirwindowsUI.cpp` where it says (code).

## The idea
- Everything is about managing CLOUDS of peaks: broad, dense, and evenly spread. A bar's height is how thick its cloud is, not where single dots are.
- The three sections should MATCH in height, at whatever level: quiet and matched is as good as loud and matched. No genre is assumed. White tone colour = the three in balance.
- He expects brighter and louder than the classics to be possible, only harder.

## The sections
| | Dots | Black line | Thickness of the line |
|---|---|---|---|
| Zero cross (our foundation) = fullness | the LONGEST gap between crossings, so the deepest bass; size = loudness | the AVERAGE: the tonal centre. Often wanders between 400 Hz and 1 kHz; standing still means the song sounds too much like that one spot | how full the arrangement is; one dominating sound makes it thin |
| Peak (our punch) = authority | peaks in dB; blue and big = really sounds loud (voice, instrument with bite); clip bars = how LONG it clipped | RMS | crest factor: how far peaks stand above it, which he ties to passion in a performance |
| Slew (our detail) | sorted by colour: green no brightness, red very bright, size = how far it sticks out | average slew angle: absent / present / exciting; the top edge is his "Helter Skelter line". Should suit how the voice is meant to feel | how alike the angles are; works against a thick zero cross line, so not everything can be at its maximum |

## The score
Each moment: how well the three heights match x all three line thicknesses multiplied. That makes the marks on the top bar (dark = strong; height = energy level, NOT frequency). Then scaled by how wide a range of energy levels those marks cover (the moving block: wide and even grey is best, narrow black is one-note) and by whether the score keeps building.

## His rule for highs: RED DOTS STAY UNDER THE RMS LINE
Dots past the top of the slew section carry on up into the peak section. He wants that cloud to reach up to the RMS line and stop there, so a louder mix may have more highs. Only s-sounds should poke through.
- (code) a slew dot stands at `sqrt(slew)*300`, the RMS line at `sqrt(rms)*205` in the section above, so the limit is slew height 200 + 205*sqrt(rms).
- On our "dB over full scale" (40*log10(height/200)): about 4.9 dB over at -20 dB RMS, 7.2 at -12, 8.3 at -9. meterDARK follows it since 30 Dec 2026: solid yellow = past the limit of that moment.
- He also likes a clear split at the slew line: a sea of dots below, a separate sparse even cloud of bright ones above. Even one every 15 seconds or so counts ("Rhiannon").

## His mixing tips
Dull and still: a dry clave, shaker or woodblock doubling a part. Not enough peak activity: a quiet conga, or something nasal around 2 kHz for the blue dots. Not enough fullness: more bass or more reverb. Change things up, build, leave a breather.

## Against our own tests
- Agrees: a foundation that stands still is a weakness; variety over a song matters.
- Differs: in the chart songs a steady build does not go with bigger hits.
- Red dots against the RMS line, how evenly the dots are spread, how far the tonal centre moves, blue dots and clipping: "Chris's rules" in gradeLAB measures them.

## What the library said (6,283 songs, 30 Dec 2026)
- HIGHS: hits go past his limit MORE, not less: 61 % of pairs against low Chart scores (59 % at the same loudness, 60 % same genre and years), 63 % against never charted, 61 % (+-9) same artist. But only a little: the median hit has 1.4 % of its moments past it, a quarter of hits over 5.4 %, and the brightest 1 in 100 of the median hit sits 0.4 dB over the line. So the line is where highs should REACH, not a ceiling. Median brightest 1 in 100 by decade: 1960s -2.2 dB, 1970s -1.3, 1980s +0.5, 1990s +1.1, 2000s +2.1, 2010s +2.5, 2020s +3.2.
- A taller detail cloud goes with bigger hits (61 % kept aside, same genre 61 %, same loudness 61 %). Even clouds, moving tonal centre: nothing. Blue dots and clipping: only against never charted, gone within an artist or at the same loudness.
- Added to the hit target: 62.1 to 63.3 % (high v low), 66.6 to 67.3 % (v never charted), kept aside: inside the error, so not added.
