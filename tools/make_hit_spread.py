#!/usr/bin/env python3
"""Writes source/HitSpread.h: where the readouts' numbers usually sit in the hits, for every length of time, from the Analyser's files:
   python3 tools/make_hit_spread.py gradelab-arrangement.csv rules-songs.csv index.csv user.csv
The arrangement file has every half second of a song (average and spread of pitch, peaks and tone), which is enough to work the numbers out for any length; they agree with the exact ones (rules-songs.csv, whole songs and 4 s)
at 0.92 to 0.99 over the hits, and small differences in size are corrected here. Only year, broad genre and the numbers: no titles, no artists, no chart positions."""
import base64, collections, csv, math, pathlib, sys, zlib
import numpy as np
csv.field_size_limit(1 << 30)
LO = np.array([-20, -20, -20, 0, -72, -72, 0, -40, 0, -72, -84, 0.]); HI = np.array([199, 199, 199, 100, 0, 0, 24, 40, 24, 24, 0, 24.])  # = sketchColumns() in the Analyser
AT = np.array([-2, 29.3, 48.8, 69, 96, 122, 142.5, 159, 177, 191.]); OCT = np.log2(np.array([20, 40, 60, 100, 200, 500, 1000, 2000, 5000, 10000.]))  # = hzOf()
LENGTHS = (2, 8, 32, 0)
cdf = np.vectorize(lambda z: 0.5*(1 + math.erf(z/math.sqrt(2))))

def rows(p):
    with open(p, encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))

def group(g):  # = mdhit::genreGroup
    g = g.split(",")[0].strip().lower()
    return "funk / soul" if g in ("soul", "funk", "r&b") else "hip hop" if g in ("hip-hop", "rap") else g

def song(s, warm, bright, trim=True):
    q = np.frombuffer(zlib.decompress(base64.b64decode(s["sketch"])), np.uint8).reshape(12, -1).astype(float)
    x = LO[:, None] + (HI - LO)[:, None]*q/255; b = float(s["length_s"])/x.shape[1]; t, sd, loud = x[7], np.maximum(x[8], 0.3), x[10]; usual = np.median(loud); music = loud > usual - 20
    low, high = cdf((warm - t)/sd), 1 - cdf((bright - t)/sd); p = 199 - x[0]; slope = (np.interp(p + 1, AT, OCT) - np.interp(p - 1, AT, OCT))/2; octave = np.interp(p, AT, OCT)
    def look(g):
        both = lambda a, d: math.sqrt(np.mean(d[g]**2) + np.var(a[g])); w, r = low[g].mean(), high[g].mean()
        return [w, max(0., 1 - w - r), r, both(octave, x[3]*slope), both(x[4], x[6]), both(t, x[8])]
    on = np.where(loud > usual - 9)[0]; a, e = on[0] + int(10/b), on[-1] - int(10/b)  # the song itself, without its first and last 10 seconds (a soft start, a fade)
    whole = np.where(music & (np.arange(len(t)) >= a) & (np.arange(len(t)) < e))[0]; whole = whole if trim and len(whole) > 20 else music; out = []
    for length in LENGTHS:
        if not length:
            out.append([look(whole)]*3); continue
        n = max(1, round(length/b)); v = []
        for i in range(0, len(t) - n + 1, max(1, n//2)):
            g = np.arange(i, i + n); g = g[music[g]]
            if len(g) >= 0.7*n: v.append(look(g))
        out.append(np.quantile(np.array(v), (0.15, 0.5, 0.85), axis=0) if len(v) > 2 else [look(music)]*3)
    n, parts = round(8/b), []  # the change from one 8 s part to the next, without the intro, the ending and quiet gaps
    for i in range(a, e - n + 1, n):
        g = np.arange(i, i + n); g = g[loud[g] > usual - 9]
        if len(g) > 0.4*n: parts.append(t[g].mean())
    return np.array(out, float), np.std(parts) if len(parts) >= 3 else float("nan")

sketches, songs, index, user = (rows(p) for p in sys.argv[1:5]); sketches = {s["id"]: s for s in sketches if s.get("sketch")}
genre = {r["id"]: r.get("genre") or "" for r in index}; genre.update({r["id"]: r["genre"] for r in user if r.get("genre")})
songs = [s for s in songs if s["side"] in ("1", "2") and s["id"] in sketches]; count = collections.Counter(group(genre.get(s["id"], "")) for s in songs)
exact = np.array([[1 - float(s["red_share"]) - float(s["blue_share"]), float(s["red_share"])] for s in songs]); edge = []
for k, tries in ((0, np.arange(-6.6, -4.4, 0.1)), (1, np.arange(3.2, 5.0, 0.1))):  # which tone counts as green or red: as many as in the exact count
    best = min(tries, key=lambda e: abs(np.median([song(sketches[s["id"]], *((e, 9) if k == 0 else (-9, e)), False)[0][3, 0, 0 if k == 0 else 2] for s in songs[::6]]) - np.median(exact[::6, k]))); edge.append(float(best))
made = [song(sketches[s["id"]], *edge) for s in songs]; A = np.array([m[0] for m in made]); across = np.array([m[1] for m in made])
four = [np.median([float(s[f"cube_{k}_size_4s"]) for s in songs]) for k in ("hz", "db", "tone")]; mine = [np.median(np.sqrt(A[:, 0, 1, 3 + k]*A[:, 1, 1, 3 + k])) for k in range(3)]
for k in range(3): A[..., 3 + k] *= four[k]/mine[k]
print("green under %.1f dB, red over %.1f dB; the spreads times" % tuple(edge), [round(four[k]/mine[k], 3) for k in range(3)])
code = lambda v, k: int(np.clip(round({0: 250*math.sqrt(max(v, 0)), 1: 250*math.sqrt(max(v, 0)), 2: 250*math.sqrt(max(v, 0)), 3: 100*v, 4: 15*v, 5: 20*v, 6: 40*v}[k]), 0, 250))
names, out = [""], []
for s, a, c in zip(songs, A, across):
    g = group(genre.get(s["id"], "")); g = g if count[g] >= 25 else ""
    if g not in names: names.append(g)
    v = [code(a[L, q, k], k) for k in range(6) for L in range(3) for q in range(3)] + [code(a[3, 0, k], k) for k in range(6)] + [255 if math.isnan(c) else code(c, 6)]
    out.append((int(float(s["year"])), names.index(g), v))
out.sort(key=lambda o: o[:2])
text = f"""// GENERATED by tools/make_hit_spread.py from the Analyser's files: do not edit by hand. {len(out)} hits.
// Where the numbers in the readouts sit in each hit. Year, genre, then for warm, balanced and bright (shares, the root times 250), Hz spread (octaves, times 100), dB spread (times 15) and tone spread (dB, times 20):
// what its stretches of 2, 8 and 32 seconds have, at 15, 50 and 85% of them; then the same six for the whole song (without its first and last 10 seconds), and how much its tone changes from one 8 s part to the next (dB, times 40; 255 = too short).
#pragma once
#include <array>
namespace hitspread {{
constexpr const char* genres[] = {{{", ".join('"' + n + '"' for n in names)}}};
struct Hit {{ short year, genre; unsigned char v[61]; }};
constexpr Hit hits[] = {{
""" + "\n".join("    {%d,%d,{%s}}," % (y, g, ",".join(map(str, v))) for y, g, v in out) + "\n};\n}\n"
pathlib.Path(__file__).resolve().parent.parent.joinpath("source", "HitSpread.h").write_text(text, encoding="utf-8")
print(len(out), "hits", names)
