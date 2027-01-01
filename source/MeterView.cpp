//THE PICTURE, and what the mouse does on it. Everything here only reads the finished windows: nothing in this file changes a score, a grade or a reading.
//From top to bottom: the balance bar, then foundation / punch / detail (each a swing bar, a colour bar and, when open, its cloud of dots), then the time scale.
//Scales sit in a column on the left, the grade has a column on the right.
#include "AirwindowsUI.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
const juce::Colour kBack(14, 16, 20), kPanel(30, 33, 40), kPanelDark(24, 27, 33), kRail(36, 40, 48), kGrid(48, 52, 62), kEdge(120, 126, 140), kText(235, 238, 245), kSoft(190, 196, 208), kYellow(255, 225, 40);
const juce::Colour kSection[3] = {juce::Colour(40, 205, 90), juce::Colour(60, 110, 255), juce::Colour(255, 70, 60)};
const juce::Colour kMovement(235, 170, 255); //the hit target's other half: beat, swing, spiky peaks
const juce::Colour kHold[8] = {juce::Colour(255, 210, 74), juce::Colour(255, 143, 208), juce::Colour(110, 228, 232), juce::Colour(255, 158, 92), juce::Colour(186, 158, 255), juce::Colour(204, 234, 106), juce::Colour(242, 234, 216), juce::Colour(204, 164, 122)}; //the holds: none of them a colour a dot can have
const juce::Colour kBarDark(20, 24, 31), kGlow[3] = {juce::Colour(70, 205, 100), juce::Colour(80, 140, 255), juce::Colour(240, 85, 75)}, kTrace[3] = {juce::Colour(160, 230, 175), juce::Colour(150, 188, 255), juce::Colour(255, 160, 150)};
//(the sections' names are in SectionNames.h and can be changed on screen. The third was "detail" until 31 Dec 2026 and "tone" for a day after that: the code, settings and saved holds still say detail)
const char* const kLow[3] = {"steady", "dynamic", "warm"};
const char* const kHigh[3] = {"wild", "squashed", "bright"};
const int kTune[3][3] = {{0, 9, 1}, {2, 11, 3}, {4, 18, 5}}; //low distance, balance point, high distance

float lesser(double a, double b) {return (float)(a < b ? a : b);}
float greater(double a, double b) {return (float)(a > b ? a : b);}
juce::Colour dotColour(float slew, float peak, float dot) { //blue = balanced (purple: leaning bright, teal: leaning dark), red = brighter, green = darker
    const float over = lesser(greater(slew - peak*0.945433426957143f, 0.0f)*0.029f, 1.0f), under = lesser(greater(peak*0.945433426957143f - slew, 0.0f)*0.012f, 1.0f);
    if (dot > 1.0f) return juce::Colour::fromFloatRGBA(0.28f + 0.72f*over, 0.58f + 0.42f*under, 1.0f, 1.0f);
    if (slew > peak) return juce::Colour::fromFloatRGBA(0.80f + 0.20f*lesser((64.0f + slew)/128.0f, 1.0f), 0.16f, 0.15f, 1.0f);
    const float quiet = greater((160.0f - peak)/160.0f, 0.0f);
    return juce::Colour::fromFloatRGBA(0.20f + 0.16f*quiet, 0.94f - 0.22f*quiet, 0.36f + 0.20f*quiet, 1.0f);
}
struct HzMark {const char* t; float pitch; bool fine;}; //where the Hz scales are labelled: on foundation's own scale (AirwindowsMeter::hzOf goes the other way round)
const HzMark kHzMarks[] = {{"20 Hz", -2.0f, false}, {"30", 16.3f, true}, {"40", 29.3f, false}, {"50", 40.0f, true}, {"60", 48.8f, false}, {"80", 60.2f, true}, {"100", 69.0f, false}, {"150", 84.8f, true}, {"200", 96.0f, false}, {"300", 107.5f, true}, {"400", 115.7f, true}, {"500", 122.0f, false}, {"700", 132.0f, true}, {"1 kHz", 142.5f, false}, {"1.5k", 152.2f, true}, {"2k", 159.0f, false}, {"3k", 167.0f, true}, {"5k", 177.0f, false}, {"7k", 183.8f, true}, {"10k", 191.0f, false}};
constexpr float cloudWide = 3.1f; //how wide nine in ten dots lie apart, for every step of standard deviation (2.7 to 3.6 on the test files): HitSpread.h has deviations
juce::Font font(float size, bool bold = false) {return juce::Font(size, bold ? juce::Font::bold : juce::Font::plain);}
}

AirwindowsMeter::Layout AirwindowsMeter::layout() const
{
    Layout l;
    l.u = juce::jlimit(0.5f, 1.6f, (float)displayHeight/754.0f);
    l.fs = juce::jlimit(9.0f, 19.0f, juce::jmin(14.0f*l.u, (float)displayWidth/62.0f));
    const float u = l.u;
    auto px = [u](float v) {return (int)std::round(v*u);};
    const bool swing = !hintsHidden() || tuneOpen;
    const int shut = foldNow() & 7; l.any = shut != 7; const bool mapped = mapView() && l.any; l.wide = viewMode == 2;
    l.x0 = 2 + (int)std::round(l.fs*8.0f);
    l.x1 = displayWidth - 2 - (int)std::round(l.fs*5.4f);
    if (l.x1 < l.x0 + 40) l.x1 = l.x0 + 40;
    l.footH = tuneOpen ? px(22) : 0; l.footY = displayHeight - 2 - l.footH;
    l.rulerH = px(24); l.rulerY = l.footY - l.rulerH;
    if (mapped && cubeView()) {layoutCube(l); return l;}
    const int gap = juce::jmax(3, px(5)), rail = swing ? px(34) : 0, tuneRow = tuneOpen ? px(18) : 0;
    const int thin = px(swing ? 16.0f : 22.0f), wide = px(30), top = 2, room = l.rulerY - top;
    l.balY = top;
    int open = 0; for (int k = 0; k < 3; ++k) if (!(shut & (1 << k))) ++open;
    for (auto& s : l.sec) {s.map = false; s.headX = 2; s.x0 = l.x0; s.x1 = l.x1;}
    if (mapped) { //foundation and detail as maps, side by side or (wide) under each other; a folded one becomes a row of its own; punch underneath
        l.balH = px(34); l.axisH = (int)std::round(l.fs*1.5f);
        const bool f = !(shut & 1), p = !(shut & 2), d = !(shut & 4), pair = f && d && !l.wide; const int strip = l.wide ? thin : tuneOpen ? 0 : px(18), rows = 1 + (pair ? 1 : 2), many = (f ? 1 : 0) + (d ? 1 : 0); const bool third = viewMode == 3, cross = third && !(mapFolded & 8); const int stacked = (many == 0 ? 0 : many == 2 && l.wide ? 2 : 1) + (cross ? 1 : 0), extra = third ? gap + (cross ? l.axisH : wide) : 0;
        l.holdH = stacked > 0 ? juce::jmax(12, (int)std::round(l.fs*1.75f)) : 0; l.holdY = top + l.balH + juce::jmax(2, gap/2); const int holdRow = l.holdH > 0 ? l.holdH + juce::jmax(2, gap/2) : 0;
        const int spare = juce::jmax(2, room - l.balH - holdRow - (rows + 1)*gap - rows*(rail + tuneRow) - (pair ? strip : (f ? strip : wide) + (d ? strip : wide)) - (p ? thin : wide) - (pair ? 1 : many)*l.axisH - extra);
        const int both = stacked > 0 ? (p ? (int)((float)spare*(stacked > 1 ? 0.74f : 0.64f)) : spare) : 0, cloud = p ? spare - both : 0, map = stacked > 1 ? both/stacked : both;
        auto put = [&](int k, int y, bool open, int bar, int data) {
            auto& s = l.sec[k]; s.open = open; s.map = open && k != 1;
            s.railY = y; s.railH = rail; y += rail; s.tuneY = y; s.tuneH = tuneRow; y += tuneRow; s.barY = y; s.barH = bar; y += bar; s.dataY = y; s.dataH = data; return y + data + (s.map ? l.axisH : 0) + gap;
        };
        int y = top + l.balH + holdRow + gap;
        if (pair) {
            const int half = (l.x1 - 2 - gap)/2;
            l.sec[0].x1 = 2 + half; l.sec[2].headX = 2 + half + gap; l.sec[2].x0 = l.sec[2].headX + l.x0 - 2;
            put(0, y, true, strip, map); y = put(2, y, true, strip, map);
        } else {
            y = put(0, y, f, f ? strip : wide, f ? map : 0);
            y = put(2, y, d, d ? strip : wide, d ? map : 0);
        }
        if (third) {l.crossY = y; l.crossH = cross ? map : 0; l.crossBar = cross ? 0 : wide; y += (cross ? map + l.axisH : wide) + gap;}
        put(1, y, p, p ? thin : wide, cloud);
        return l;
    }
    int bar = wide, cloud = 0;
    if (open == 0) { //just the bars: they share the window
        const int left = room - 4*gap - 3*(rail + tuneRow);
        l.balH = (int)((float)left*0.22f); bar = (left - l.balH)/3;
    } else {
        l.balH = px(34);
        cloud = juce::jmax(1, (room - l.balH - 4*gap - 3*(rail + tuneRow) - open*thin - (3 - open)*wide)/open);
    }
    int y = top + l.balH + gap;
    for (int k = 0; k < 3; ++k) {
        auto& s = l.sec[k];
        s.open = !(shut & (1 << k));
        s.railY = y; s.railH = rail; y += rail;
        s.tuneY = y; s.tuneH = tuneRow; y += tuneRow;
        s.barY = y; s.barH = s.open ? thin : bar; y += s.barH;
        s.dataY = y; s.dataH = s.open ? cloud : 0; y += s.dataH + gap;
    }
    return l;
}

//One window's dots and lines. Positions follow the REAL level and your display trims; colours, sizes and the bodies of the lines come from the level-matched values
//(what the scoring sees), so blue means balanced at any volume, while soloing a track never moves its dots up or down.
AirwindowsMeter::ColumnView AirwindowsMeter::viewColumn(unsigned long c, float peakScale, float slewScale) const
{
    ColumnView v;
    const float lift = dataG[c], gain = lift*lift;
    for (int ch = 0; ch < 2; ++ch) {
        const float p = ch ? dataPR[c] : dataPL[c], s = ch ? dataSR[c] : dataSL[c], z = ch ? dataZR[c] : dataZL[c];
        const float peak = p*200.0f, slew = std::sqrt(s)*300.0f, zero = juce::jlimit(0.0f, 192.0f, (float)(std::sqrt(z)*6.0f) - 6.0f);
        v.peakM[ch] = peak*lift; v.slewM[ch] = slew*lift; v.clip[ch] = peak > 197.0f;
        v.dot[ch] = (p*lift*64.0f)/(fabs(v.peakM[ch]*0.945433426957143f - v.slewM[ch]) + 6.18033988749894f);
        v.peakY[ch] = 200.0f - lesser(peak*peakScale, 200.0f); v.peakSize[ch] = v.dot[ch];
        v.slewUp[ch] = slew*slewScale;
        v.slewSize[ch] = (v.dot[ch] > 0.0f ? sin(0.1618f/v.dot[ch])*6.18f : 0.0f) + std::sqrt(v.slewM[ch])*0.1618f;
        v.bassY[ch] = juce::jlimit(0.0f, 199.0f, (float)(std::sqrt(zero)*16.2f) - 20.0f);
        v.bassSize[ch] = p*lift > 0.03f ? (float)(std::sqrt(zero*0.1f*p*lift) + pow(v.peakM[ch]/140.0f, 4.0f)) : 0.0f; //(silence has no low end)
    }
    //Chris's black lines (his 0.6.4 formulas). 0 foundation, 1 punch, 2 detail
    const float beamZ = std::sqrt(greater(dataBZL[c], dataBZR[c])*0.5f)*6.0f - 6.0f, zeroPos = greater(std::sqrt(greater(beamZ, 0.0f))*20.3f - 20.0f, 0.618f);
    v.lineBody[0] = lesser(greater(dataDZL[c], dataDZR[c])*1.618f/std::sqrt(zeroPos), greater(dataPL[c], dataPR[c])*200.0f*lift*0.05f);
    v.lineY[0] = greater(zeroPos - v.lineBody[0]*0.5f, 0.0f); v.hasLine[0] = zeroPos < 199.0f && dataBZL[c] + dataBZR[c] > 0.0f;
    const float rms = greater(dataBRL[c], dataBRR[c]), rmsBody = std::sqrt(fabs(greater(dataDRL[c], dataDRR[c])*gain*16.18033988749894f))/(rms*gain + 0.075f);
    v.lineBody[1] = rmsBody*peakScale; v.lineY[1] = greater(200.0f - (std::sqrt(rms)*205.0f + rmsBody)*peakScale, 0.0f); v.hasLine[1] = rms > 0.0f;
    //straight up to a knee, then a gentle curve: his line sat flat against the top on loud material and hid its own movement
    const float knee = 165.0f, span = 1350.0f; float beam = std::sqrt(greater(dataBL[c], dataBR[c]))*825.0f*slewScale;
    if (beam > knee) beam = knee + (199.0f - knee)*(log2f(1.0f + (beam - knee)/45.0f)/log2f(1.0f + span/45.0f));
    beam = lesser(beam, 199.0f);
    const float dep = greater(dataDL[c], dataDR[c])*gain;
    v.lineBody[2] = (0.001f/greater(dep*dep, 0.0001f))*lesser(greater(dataPL[c]*dataPL[c], dataPR[c]*dataPR[c])*gain*4.0f, 1.0f); //near-silence gives no body
    v.lineY[2] = 200.0f - beam; v.hasLine[2] = dataBL[c] + dataBR[c] > 0.0f;
    return v;
}

void AirwindowsMeter::paint(juce::Graphics& g)
{
    hits.clear(); mapBox[0] = mapBox[1] = mapBox[2] = punchBox = cubeBox = juce::Rectangle<float>();
    if (isFull()) paintFull(g); else paintSmall(g);
    const juce::Colour rim = findColour(juce::ResizableWindow::backgroundColourId).interpolatedWith(juce::Colours::black, 0.25f);
    g.setOpacity(1.0f); g.setColour(rim); g.drawRect(0, 0, getWidth(), getHeight(), 2);
}

void AirwindowsMeter::paintFull(juce::Graphics& g)
{
    const Layout l = layout();
    const float vS = displayHeight/600.0f, u = l.u, fs = l.fs;
    const int x0 = l.x0, x1 = l.x1, w = x1 - x0, cols = columns(), pos = (int)dataPosition;
    const float peakScale = (float)pow(10.0, (double)peakTrimDb/40.0), slewScale = (float)pow(10.0, (double)slewTrimDb/40.0); //positions are the square root of the level, so a trim in dB is dB/40
    auto hit = [&](int x, int y, int ww, int h, int id) {hits.push_back({juce::Rectangle<int>(x, y, ww, h), id});};
    auto text = [&](const juce::String& t, float x, float y, float ww, float h, juce::Justification j, juce::Colour c, float size, bool bold = false) {
        g.setColour(c); g.setFont(font(size, bold)); g.drawFittedText(t, juce::Rectangle<float>(x, y, ww, h).toNearestInt(), j, 1, 0.7f);
    };
    auto triangle = [&](float x, float cy, bool open) {
        const float r = fs*0.38f; juce::Path p;
        if (open) p.addTriangle(x, cy - r*0.8f, x + r*2.0f, cy - r*0.8f, x + r, cy + r); else p.addTriangle(x + r*0.2f, cy - r, x + r*0.2f, cy + r, x + r*1.9f, cy);
        g.setColour(juce::Colour(200, 205, 215)); g.fillPath(p);
    };
    //a line's height range on a colour bar: its own recent range with some air around it, eased so it never jumps
    auto easeRange = [&](int k, std::vector<float>& v, float air, size_t cut = 50) { //leaves out the outer 1/cut at each end
        if (v.empty()) return;
        const size_t a = v.size()/cut, b = v.size() - 1 - a;
        std::nth_element(v.begin(), v.begin() + (long)a, v.end()); const float lo = v[a] - air;
        std::nth_element(v.begin(), v.begin() + (long)b, v.end()); const float hi = v[b] + air;
        if (rangeHi[k] <= rangeLo[k]) {rangeLo[k] = lo; rangeHi[k] = hi;}
        else {rangeLo[k] += (lo - rangeLo[k])*0.08f; rangeHi[k] += (hi - rangeHi[k])*0.08f;}
    };
    //draws one line across a bar, broken at the moving line and wherever there is no data (NaN)
    auto drawTrace = [&](int k, const std::vector<float>& v, int y, int h, float thick, juce::Colour colour) {
        const float span = greater(rangeHi[k] - rangeLo[k], 1.0e-4f), pad = thick + 1.0f; juce::Path p; bool on = false;
        for (int c = 0; c < cols; ++c) {
            if (c == pos || !std::isfinite(v[(size_t)c])) {on = false; if (c != pos) continue;}
            if (!std::isfinite(v[(size_t)c])) continue;
            const float yy = (float)y + pad + juce::jlimit(0.0f, 1.0f, (v[(size_t)c] - rangeLo[k])/span)*((float)h - 2.0f*pad), xx = (float)(x0 + c) + 0.5f;
            if (on) p.lineTo(xx, yy); else p.startNewSubPath(xx, yy);
            on = true;
        }
        g.setColour(colour); g.strokePath(p, juce::PathStrokeType(thick));
    };
    const float traceThick = juce::jlimit(1.4f, 3.0f, 1.8f*u);

    g.fillAll(kBack);

    auto blank = [&](int c) {return timeSec[(size_t)c] < 0.0;}; //nothing has been measured there yet
    const bool aimed = hitMode == 1;
    if (aimed) paintGradeBar(g, l);
    //THE BALANCE BAR (with Chris's grade): the three scores mixed into one colour, with a line for how well balanced each moment was (up = better), zoomed to its recent range. Chris's own marks sit faintly behind.
    else for (int c = 0; c < cols; ++c) {
        if (blank(c)) continue;
        g.setColour(juce::Colour::fromFloatRGBA(backR[(size_t)c], backG[(size_t)c], backB[(size_t)c], 1.0f)); g.fillRect(x0 + c, l.balY, 1, l.balH);
        if (backK[(size_t)c] > 0.004f) {
            const float row = (float)l.balH/20.0f; g.setColour(juce::Colours::black.withAlpha(0.18f*lesser(backK[(size_t)c], 1.0f)));
            g.fillRect((float)(x0 + c), (float)l.balY + juce::jlimit(0.0f, 18.0f, backP[(size_t)c] - backK[(size_t)c])*row, 1.0f, (1.0f + backK[(size_t)c])*row);
        }
    }
    {
        std::vector<float> trace((size_t)cols, NAN), seen;
        if (!aimed) {
            for (int c = 0; c < cols; ++c) if (!blank(c) && dataBalance[(size_t)c] >= 0.0f) {trace[(size_t)c] = -dataBalance[(size_t)c]; seen.push_back(trace[(size_t)c]);}
            easeRange(0, seen, 0.06f, 14);
            drawTrace(0, trace, l.balY, l.balH, traceThick, juce::Colour(16, 18, 24));
        }
        g.setColour(kPanel); g.fillRect(2, l.balY, x0 - 2, l.balH);
        const float cy = (float)l.balY + (float)l.balH*0.5f;
        triangle(fs*0.45f + 2.0f, cy, l.any);
        text(aimed ? "grade" : "balance", fs*1.7f, cy - fs, (float)x0 - fs*1.7f, fs*2.0f, juce::Justification::centredLeft, kText, fs, true);
        hit(2, l.balY, x1 - 2, l.balH, hitFoldAll);
    }
    if (mapView()) seen = measure(shown()); noteOver();
    if (l.holdH > 0) paintHoldRow(g, l);

    std::vector<ColumnView> view; view.reserve((size_t)cols);
    for (int c = 0; c < cols; ++c) view.push_back(viewColumn((unsigned long)c, peakScale, slewScale));
    auto num = [](float v) {const juce::String t(v, 2); return t.startsWith("0.") ? t.substring(1) : t;};

    for (int k = 0; k < 3; ++k) {
        const auto& s = l.sec[k];
        const int bottom = s.dataY + s.dataH, x0 = s.x0, x1 = s.x1, w = juce::jmax(20, x1 - x0); //(the maps have a panel each)
        //THE SWING BAR: left = do more of it, right = ease off, middle = balanced. Past either mark the strip lights up in the section's colour and the word goes bold.
        const bool still = l.cube && parked(); const float reading = still ? readingNow(k) : hintUpperAvg[k], off = reading - tune[kTune[k][1]]; const int lean = leanNow(k); const float lit = litNow(k); //(a parked focus: what the bars read over that part)
        if (s.railH > 0) {
            g.setColour(kRail.interpolatedWith(kSection[k].interpolatedWith(kBack, 0.45f), lit)); g.fillRect(x0, s.railY, w, s.railH + s.tuneH);
            const bool tight = l.cube && (float)w < fs*22.0f; const float mid = (float)x0 + (float)w*0.5f, half = tight ? greater((float)w*0.5f - fs*4.3f, (float)w*0.14f) : lesser(230.0f*u, (float)w*0.23f), wordW = lesser(fs*7.0f, (float)w*0.5f - half - fs*(tight ? 0.7f : 1.2f)), cy = (float)s.railY + (float)s.railH*0.5f;
            const float value = juce::jlimit(-0.5f, 0.5f, off);
            if (!hintsHidden() || tuneOpen) {
            g.setColour(kEdge.interpolatedWith(juce::Colours::white, lit*0.6f)); g.fillRect(mid - half, cy - 1.0f, half*2.0f, 2.0f);
            g.setColour(juce::Colour(215, 220, 230)); g.fillRect(mid - 1.0f, cy - 6.0f*u, 2.0f, 12.0f*u);
            if (tuneOpen) for (int side = 0; side < 2; ++side) { //where the strip lights up
                const float t = lesser(tune[kTune[k][side*2]]*2.0f, 1.0f); g.setColour(kYellow.withAlpha(0.8f)); g.fillRect(mid + (side ? t : -t)*half - 1.0f, cy - 5.0f*u, 2.0f, 10.0f*u);
            }
            for (int side = 0; side < 2; ++side) {
                const bool out = lit > 0.35f && lean == (side ? 1 : -1); const float ww = wordW, gap = tight ? fs*0.55f : fs;
                text(side ? kHigh[k] : kLow[k], side ? mid + half + gap : mid - half - gap - ww, cy - fs, ww, fs*2.0f, side ? juce::Justification::centredLeft : juce::Justification::centredRight,
                     out ? juce::Colours::white : kSoft, fs*1.05f, out);
            }
            const float r = 8.0f*lesser(u, 1.2f); g.setColour(juce::Colours::white); g.fillEllipse(mid + value*2.0f*half - r, cy - r, r*2.0f, r*2.0f);
            }
            hit(x0, s.railY, w, s.railH + s.tuneH, l.cube && k != 1 ? hitSwap + (k == 0 ? 1 : 2) : hitFold + k);
            if (tuneOpen) { //the settings, under their marks: press and drag up or down, double-click for your default
                const float left = l.cube && s.map ? (float)s.headX + fs*0.3f : s.map ? (float)x0 + fs*0.4f : mid - half, third = s.map ? (l.cube ? (float)(s.x1 - s.headX) - fs*0.6f : (float)w)*(tight && s.map ? 1.0f : k == 0 ? 0.74f : 0.64f)/3.0f : half*2.0f/3.0f, ty = (float)s.tuneY - 2.0f*u, th = (float)s.tuneH;
                const juce::String words[3] = {juce::String(kLow[k]) + " -" + num(tune[kTune[k][0]]), "balance " + num(tune[kTune[k][1]]) + " [" + num(hintUpperAvg[k]) + "]", juce::String(kHigh[k]) + " +" + num(tune[kTune[k][2]])};
                for (int i = 0; i < 3; ++i) {
                    text(words[i], left + third*(float)i, ty, third, th, i == 0 ? juce::Justification::centredLeft : (i == 1 ? juce::Justification::centred : juce::Justification::centredRight), kText, fs*0.88f);
                    if (s.map) hit((int)(left + third*(float)i), s.tuneY, (int)third, s.tuneH, kTune[k][i]); else hit((int)(left + third*(float)i), s.railY, (int)third, s.railH + s.tuneH, kTune[k][i]);
                }
                struct Extra {int id; juce::String t;}; std::vector<Extra> extra;
                if (k == 0) extra = {{8, (s.map ? "spd " : "speed ") + num(tune[8])}};
                if (k == 2) extra = {{12, juce::String(tune[12] > 0.5f ? "[x]" : "[ ]") + " grade"}, {7, "gate " + num(tune[7])}, {6, "decay " + num(tune[6])}};
                if (tight && s.map) extra.clear(); //(no room in a small square: give it the big place, or use another view)
                if (k == 2 && tune[12] < 0.5f && !extra.empty()) extra.resize(1); //the gate and decay only do something to the grade
                const float room = (float)x1 - (s.map ? left + third*3.0f : mid + half) - fs*0.6f, each = lesser(room/3.0f, fs*6.6f);
                for (size_t i = 0; i < extra.size(); ++i) {
                    const float ex = (float)x1 - fs*0.4f - each*(float)(extra.size() - i);
                    text(extra[i].t, ex, ty, each - 3.0f, th, juce::Justification::centredRight, kText, fs*0.88f); hit((int)ex, s.tuneY, (int)each, s.tuneH, extra[i].id);
                }
            }
        }
        //THE COLOUR BAR, as in the Analyser: it lights up in the section's own colour while the section is ahead of the other two, and stays dark otherwise
        //(under a map's swing bar the same history is squeezed into the panel: the brightest of the windows that share a pixel)
        const bool squeezed = s.map && !l.wide;
        if (squeezed && s.barH > 0) for (int i = 0; i < w; ++i) {
            const int from = i*cols/w, to = juce::jmax(from + 1, (i + 1)*cols/w); float top = -1.0f;
            for (int c = from; c < to && c < cols; ++c) if (!blank(c)) top = greater(top, lesser(greater(barDev[k][(size_t)c], 0.0f)*2.0f, 0.9f));
            if (top >= 0.0f) {g.setColour(kBarDark.interpolatedWith(kGlow[k], top*0.78f)); g.fillRect(x0 + i, s.barY, 1, s.barH);}
        }
        if (!squeezed) for (int c = 0; c < cols; ++c) {
            if (blank(c)) continue;
            g.setColour(kBarDark.interpolatedWith(kGlow[k], lesser(greater(barDev[k][(size_t)c], 0.0f)*2.0f, 0.9f)*0.78f)); g.fillRect(x0 + c, s.barY, 1, s.barH);
        }
        if ((!s.open || s.map) && k != 1 && s.barH > 0) { //folded: the history of the swing bar itself, on the bar's own scale. Middle = balanced, the faint lines = where the strip lights up
            const float pad = s.map ? 2.0f : 3.0f, across = squeezed ? (float)w/(float)cols : 1.0f, mid = (float)s.barY + (float)s.barH*0.5f, half = (float)s.barH*0.5f - pad;
            auto Y = [&](float off) {return mid - juce::jlimit(-0.5f, 0.5f, off)*2.0f*half;};
            g.setColour(juce::Colours::white.withAlpha(0.20f)); g.fillRect((float)x0, mid - 0.5f, (float)w, 1.0f);
            g.setColour(kYellow.withAlpha(0.28f)); if (!squeezed) for (float off : {-tune[kTune[k][0]], tune[kTune[k][2]]}) g.fillRect((float)x0, Y(off) - 0.5f, (float)w, 1.0f);
            juce::Path p; bool on = false;
            for (int c = 0; c < cols; ++c) {
                if (c == pos || blank(c)) {on = false; continue;}
                const float yy = Y(readHist[k][(size_t)c] - tune[kTune[k][1]]), xx = (float)x0 + ((float)c + 0.5f)*across;
                if (on) p.lineTo(xx, yy); else p.startNewSubPath(xx, yy);
                on = true;
            }
            g.setColour(kTrace[k]); g.strokePath(p, juce::PathStrokeType(s.map ? traceThick*0.8f : traceThick));
        }
        if (!s.open && k == 1) {
            std::vector<float> raw((size_t)cols, NAN), trace((size_t)cols, NAN), seen;
            for (int c = 0; c < cols; ++c) if (view[(size_t)c].hasLine[k] && dataPL[(size_t)c] + dataPR[(size_t)c] > 0.0f) raw[(size_t)c] = view[(size_t)c].lineY[k];
            for (int c = 0; c < cols; ++c) if (std::isfinite(raw[(size_t)c])) {
                float sum = 0.0f; int n = 0;
                for (int j = juce::jmax(0, c - 3); j <= juce::jmin(cols - 1, c + 3); ++j) if ((j < pos) == (c < pos) && std::isfinite(raw[(size_t)j])) {sum += raw[(size_t)j]; ++n;}
                trace[(size_t)c] = sum/(float)n; seen.push_back(trace[(size_t)c]);
            }
            easeRange(k + 1, seen, 12.0f);
            drawTrace(k + 1, trace, s.barY, s.barH, traceThick*0.85f, kTrace[k]);
        }
        if (s.barH > 0) hit(x0, s.barY, w, s.barH, hitFold + k);

        if (s.map) paintMap(g, l, k);
        else if (s.open) { //THE CLOUD
            if (k == 1) {punchBox = juce::Rectangle<int>(x0, s.dataY, w, s.dataH).toFloat(); if (l.cube) hit(x0, s.dataY, w, s.dataH, hitPunch);}
            const float unit = (float)s.dataH/200.0f;
            auto Y = [&](float v) {return (float)s.dataY + v*unit;};
            auto scaled = [&](float v, float scale) {return 200.0f - (200.0f - v)*scale;};
            struct Mark {const char* t; float y;};
            static const Mark hz[8] = {{"3.5 kHz", 29.0f}, {"1 kHz", 58.0f}, {"500", 77.0f}, {"200", 103.02f}, {"100", 130.02f}, {"60", 150.2f}, {"45", 164.9f}, {"35 Hz", 175.2f}};
            static const Mark db[6] = {{"-6 dB", 60.0f}, {"-12", 101.02f}, {"-18", 130.02f}, {"-24", 150.2f}, {"-30", 164.9f}, {"-36", 175.2f}};
            const float scale = k == 1 ? peakScale : (k == 2 ? slewScale : 1.0f), trim = k == 1 ? peakTrimDb : (k == 2 ? slewTrimDb : 0.0f);
            {
                juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(x0, s.dataY, w, s.dataH);
                g.setColour(kGrid);
                for (int i = 0; i < (k == 0 ? 8 : 6); ++i) g.fillRect((float)x0, std::floor(Y(k == 0 ? hz[i].y : scaled(db[i].y, scale))), (float)w, 1.0f);
                if (trim < -0.05f) { //the ceiling: the top of the scale before zooming. Everything above it was out of sight
                    g.setColour(kYellow.withAlpha(0.45f)); g.fillRect((float)x0, std::floor(Y(scaled(0.0f, scale))), (float)w, 1.0f);
                }
                double clipLength = 180.0;
                for (int c = 0; c < cols; ++c) {
                    if (blank(c)) continue;
                    const ColumnView& v = view[(size_t)c]; const float x = (float)(x0 + c);
                    //a small lift for the columns where this section was ahead, a little dimmer where it was behind: brightness only, never the colour
                    const float dv = k == 0 ? devZ[(size_t)c] : (k == 1 ? devP[(size_t)c] : devS[(size_t)c]), lead = juce::jlimit(-1.0f, 1.0f, dv*2.5f), shade = (lead >= 0.0f ? 1.0f + 0.3f*lead : 1.0f + 0.15f*lead)*1.1f;
                    if (k == 1 && (v.clip[0] || v.clip[1])) { //clipping: yellow bars rising from full scale; what does not fit above it comes up from the bottom
                        const float full = 200.0f - 200.0f*peakScale, len = (float)(181.9 - clipLength)*peakScale, up = lesser(len, full), wrap = len - up;
                        g.setColour(kYellow);
                        if (up > 0.0f) g.fillRect(x, Y(full - up), 1.9f, up*unit);
                        if (wrap > 0.0f) g.fillRect(x, Y(200.9f - wrap), 1.9f, wrap*unit);
                        for (int ch = 0; ch < 2; ++ch) if (v.clip[ch]) clipLength *= v.clip[1 - ch] ? 0.99*0.975 : 0.99;
                    } else clipLength = 180.0;
                    if (v.hasLine[k]) { //the line: white while it has a body, yellow as it thins out (static material), never out of sight, on a dark band
                        const float y = Y(v.lineY[k]), body = v.lineBody[k]*unit, thin = 1.0f - lesser(body/1.5f, 1.0f), h = greater(body, 2.0f);
                        g.setColour(juce::Colour(4, 5, 8).withAlpha(0.92f)); g.fillRect(x, y - 4.0f*vS, 1.0f, body + 8.0f*vS);
                        g.setColour(juce::Colour(238, 240, 246).interpolatedWith(kYellow, thin).withAlpha(0.88f + 0.12f*thin)); g.fillRect(x, y - (h - body)*0.5f, 1.0f, h);
                    }
                    for (int ch = 0; ch < 2; ++ch) {
                        g.setColour(dotColour(v.slewM[ch], v.peakM[ch], v.dot[ch]).withMultipliedBrightness(shade));
                        if (k == 0) {
                            const float size = v.bassSize[ch]; if (size <= 0.0f) continue;
                            g.fillRect(x, lesser(Y(v.bassY[ch]), (float)bottom - greater(size*vS, 1.5f)), size, size*vS); //(under about 22 Hz: rests on the bottom edge)
                        } else if (k == 1) {
                            const float size = v.peakSize[ch] + 0.618f; g.fillRect(x, Y(v.peakY[ch]), size, size*vS);
                        } else if (v.slewUp[ch] > 194.0f) { //past the top of the scale: a bar rising from the bottom
                            const float over = std::sqrt(v.slewUp[ch] - 194.0f)*1.618f; g.fillRect(x, Y(199.0f - over), 1.618f, over*unit);
                        } else g.fillRect(x, Y(200.0f - v.slewUp[ch]), v.slewSize[ch] + 0.618f, v.slewSize[ch]*vS);
                    }
                }
            }
            //the scale, in its own column. In punch and detail you can drag it up or down to zoom
            g.setColour(kPanelDark); g.fillRect(2, s.dataY, x0 - 2, s.dataH);
            g.setColour(juce::Colour(80, 86, 98)); g.fillRect(x0 - 1, s.dataY, 1, s.dataH);
            const float small = fs*0.92f; float last = -1000.0f, pill = 0.0f;
            if (trim < -0.05f) { //shown only while zoomed
                const juce::String t = juce::String(trim, 1).replace(".0", "") + " dB"; pill = fs*1.6f;
                const juce::Rectangle<float> r(fs*0.4f, (float)s.dataY + fs*0.3f, fs*4.4f, fs*1.4f);
                if ((float)s.dataH > fs*3.0f) {g.setColour(kYellow.withAlpha(0.16f)); g.fillRoundedRectangle(r, 3.0f); text(t, r.getX(), r.getY(), r.getWidth(), r.getHeight(), juce::Justification::centred, kYellow, small);}
            }
            auto label = [&](const juce::String& t, float y, juce::Colour c) {
                const bool under = y < (float)s.dataY + pill + fs*0.7f && pill > 0.0f; //(beside the zoom amount there is only room for short labels)
                g.setColour(kEdge); g.fillRect((float)x0 - fs*0.45f, std::floor(y), fs*0.45f, 1.0f);
                if (y - last < small*1.05f || y < (float)s.dataY + small*0.5f || y > (float)bottom - small*0.5f) return;
                const float left = under ? fs*4.8f : 2.0f; text(t, left, y - small*0.6f, (float)x0 - fs*0.75f - left, small*1.2f, juce::Justification::centredRight, c, small); last = y;
            };
            if (k == 0) for (const Mark& m : hz) label(m.t, Y(m.y), kSoft);
            if (k == 1) {
                if (trim < -0.05f) label("0 dB", Y(scaled(0.0f, scale)), kYellow);
                for (const Mark& m : db) label(m.t, Y(scaled(m.y, scale)), kSoft);
                hit(2, s.dataY, x0 - 2, s.dataH, hitTrimPeak);
            }
            if (k == 2) { //what the colours mean. This is a key, not a height scale
                const char* const words[3] = {"brighter", "balanced", "darker"}; const juce::Colour cs[3] = {juce::Colour(255, 60, 50), juce::Colour(80, 150, 255), juce::Colour(70, 235, 110)};
                const float step = lesser(fs*2.4f, ((float)s.dataH - pill)/3.4f), my = (float)s.dataY + pill + ((float)s.dataH - pill)*0.5f, box = fs*0.76f;
                if (step > fs*0.95f) for (int i = 0; i < 3; ++i) {
                    const float yy = my + (float)(i - 1)*step; g.setColour(cs[i]); g.fillRect(fs*1.7f, yy - box*0.5f, box, box);
                    text(words[i], fs*3.0f, yy - fs, (float)x0 - fs*3.0f, fs*2.0f, juce::Justification::centredLeft, juce::Colour(205, 210, 220), fs*0.95f);
                }
                hit(2, s.dataY, x0 - 2, s.dataH, hitTrimSlew);
            }
        }
        const int headY = s.railH > 0 ? s.railY : s.barY, headH = s.barY + s.barH - headY; const float cy = (float)headY + (float)headH*0.5f;
        const float hx = (float)s.headX - 2.0f; const bool small = s.map && s.barH > 0 && !l.wide; const float ny = small ? cy - (float)s.barH*0.5f : cy; //(over a map: the name beside the swing bar, what the strip shows beside the strip)
        g.setColour(kPanel); g.fillRect(s.headX, headY, x0 - s.headX, l.cube && s.map ? s.railH : headH);
        if (l.cube && k != 1) paintSwap(g, l, k == 0 ? 1 : 2); else triangle(hx + fs*0.45f + 2.0f, ny, s.open);
        if (small) {
            const int sec = juce::roundToInt((double)cols*1881.0/44100.0/5.0)*5;
            text(sec >= 55 && sec <= 65 ? juce::String("last minute") : "last " + juce::String(sec) + " s", hx + 2.0f, (float)s.barY, (float)(x0 - s.headX) - fs*0.5f, (float)s.barH, juce::Justification::centredRight, kSoft.withAlpha(0.75f), fs*0.8f);
        }
        text(names[k], hx + fs*1.7f, (l.cube && s.map ? (float)s.railY + (float)s.railH*0.5f : ny) - fs, (float)(x0 - s.headX) - fs*1.7f, fs*2.0f, juce::Justification::centredLeft, kText, fs, true);
        hit(s.headX, headY, x0 - s.headX, headH, l.cube && k != 1 ? hitSwap + (k == 0 ? 1 : 2) : hitFold + k);
        {const float mid = l.cube && s.map ? (float)s.railY + (float)s.railH*0.5f : ny; hit((int)(hx + fs*1.5f), (int)(mid - fs*0.8f), juce::jmin(x0 - s.headX, (int)(font(fs, true).getStringWidthFloat(names[k]) + fs*0.5f)), (int)(fs*1.6f), hitName + k);}
    }

    if (l.crossH > 0 || l.crossBar > 0) paintCross(g, l);
    if (l.cube) {paintCube(g, l); paintReadouts(g, l); paintBorder(g, l);}
    const bool mapped = l.sec[0].map || l.sec[2].map || l.crossH > 0;
    auto timeLine = [&](float x) { //with the maps open, only the rows that run in time
        g.fillRect(x, (float)l.balY, 1.0f, (float)l.balH);
        for (const auto& s : l.sec) if (!s.map) g.fillRect(x, (float)s.railY, 1.0f, (float)(s.dataY + s.dataH - s.railY)); else if (l.wide) g.fillRect(x, (float)s.barY, 1.0f, (float)s.barH);
    };

    //THE TIME SCALE, shared by every section: bars of the song from the host, or seconds. A click switches. One column is one window, about 43 ms.
    {
        const int newest = (pos + cols - 1)%cols, ry = l.rulerY;
        const bool haveBars = timeBar[(size_t)newest] >= 0.0, bars = haveBars && timeMode != 2;
        const auto& t = bars ? timeBar : timeSec;
        g.setColour(kPanelDark); g.fillRect(2, ry, x1 - 2, l.rulerH);
        text(bars ? "bars" : "seconds", 2.0f, (float)ry, (float)x0 - 2.0f - fs*0.75f, (float)l.rulerH, juce::Justification::centredRight, kSoft, fs*0.92f);
        const int before = (newest + cols - 1)%cols; double step = t[(size_t)newest] - t[(size_t)before];
        if (!(step > 1.0e-4 && step < 0.3)) step = bars ? 0.0213 : 1881.0/44100.0; //(just after a jump)
        static const int barSteps[] = {1, 2, 4, 8, 16, 32, 64}, secSteps[] = {1, 2, 5, 10, 15, 30, 60, 120};
        const double pxPerUnit = 1.0/step; int every = bars ? 64 : 120;
        for (int s : bars ? juce::Array<int>(barSteps, 7) : juce::Array<int>(secSteps, 8)) if (s*pxPerUnit >= 8.5*fs) {every = s; break;}
        const bool minor = pxPerUnit >= 4.0; float lastLabel = -1000.0f;
        for (int c = 0; c < cols; ++c) {
            const int p = c > 0 ? c - 1 : cols - 1; const double a = t[(size_t)p], b = t[(size_t)c], d = b - a; const float x = (float)(x0 + c);
            if (c == pos || (c == 0 && pos == 0) || a < 0.0 || b < 0.0 || std::fabs(d) < 1.0e-9) continue;
            if (d < 0.0 || d > greater(4.0*step, 0.25)) { //the song jumped here (a loop, or the playhead was moved)
                g.setColour(kYellow.withAlpha(0.75f)); g.fillRect(x, (float)ry, 1.0f, (float)l.rulerH*0.55f); juce::Path q; q.addTriangle(x - 3.0f, (float)ry, x + 4.0f, (float)ry, x + 0.5f, (float)ry + 4.0f); g.fillPath(q); continue;
            }
            const int n = (int)std::floor(b); if ((int)std::floor(a) == n) continue;
            const bool big = n % every == 0; if (!big && !minor) continue;
            g.setColour(juce::Colour(150, 156, 170)); g.fillRect(x, (float)ry, 1.0f, (float)l.rulerH*(big ? 0.34f : 0.18f));
            if (!big) continue;
            g.setColour(juce::Colour(130, 136, 150).withAlpha(0.26f)); if (!mapped) g.fillRect(x, 2.0f, 1.0f, (float)(ry - 2)); else timeLine(x);
            if (x - lastLabel < fs*2.8f) continue;
            const juce::String name = bars ? juce::String(n + 1) : juce::String(n/60) + ":" + juce::String(n%60).paddedLeft('0', 2);
            text(name, juce::jlimit((float)x0, (float)x1 - fs*4.0f, x - fs*2.0f), (float)ry + (float)l.rulerH*0.3f, fs*4.0f, (float)l.rulerH*0.68f, juce::Justification::centred, kSoft, fs*0.85f); lastLabel = x;
        }
        hit(2, ry, x1 - 2, l.rulerH, hitTime);
    }

    //the moving line, in the section's own colour where it crosses a colour bar
    g.setColour(juce::Colours::grey); if (!mapped) g.fillRect(x0 + pos, 2, 1, l.rulerY - 2); else timeLine((float)(x0 + pos));
    for (int k = 0; k < 3; ++k) {
        const auto& s = l.sec[k]; if (s.barH <= 0) continue; const int at = s.map ? s.x0 + pos*(s.x1 - s.x0)/cols : x0 + pos;
        juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(s.x0, s.barY, s.x1 - s.x0, s.barH);
        g.setColour(kPanel); g.fillRect(at - 2, s.barY, 5, s.barH); g.setColour(kSection[k]); g.fillRect(at - 1, s.barY, 3, s.barH);
    }

    if (l.cube) paintFocus(g, l);

    //THE COLUMN ON THE RIGHT, in the order you look at it (1 Jan 2027, with him): the transport, the song's grade with what is wrong with it beside the pin, and at the bottom what you set once. A list of ten things in the same type was a list nobody read.
    //THE GRADE: 1 at the top, 100 at the bottom (Chris's: 99, the first ten taking the top half). The ring's colour = what needs work (white = on target), thicker the longer or the further it is out. It grows a point towards where the grade is heading, and the tail reaches back to where it was about 10 seconds ago.
    {
        const float gx = (float)x1, gw = (float)(displayWidth - 2 - x1), r = fs*1.42f, edge = fs*0.35f, key = fs*1.75f, gapY = fs*0.3f; const bool aims = hitMode == 1; //the hit target instead of Chris's grade: a click on "target" switches
        const bool labs[2] = {lab.fromFile || (hintLabDisabled && hintLabFile), gradeLabState != 0}; const float row = fs*1.35f, markers = row*(float)(2 + (aims ? 3 : 1) + (mapView() && !cubeView() ? (zoomSet() ? 2 : 1) : 0) + (labs[0] ? 1 : 0) + (labs[1] ? 1 : 0)) + fs*0.7f;
        g.setColour(kPanel); g.fillRect(gx, 2.0f, gw, (float)(l.footY - 2)); g.setColour(kEdge); g.fillRect(gx, 2.0f, 1.0f, (float)(l.footY - 2));
        for (int b = 0; b < 4; ++b) { //play, pause, clear, auto. Lit = the one you chose; in auto the outline says what it is doing
            const float w = (gw - 2.0f*edge - gapY)*0.5f; const juce::Rectangle<float> k(gx + edge + (float)(b%2)*(w + gapY), 2.0f + edge + (float)(b/2)*(key + gapY), w, key); const bool on = b == 0 ? transport == 1 : b == 1 ? transport == 2 : b == 3 && transport == 0, doing = transport == 0 && b < 2 && (b == 0) == running;
            g.setColour(on ? juce::Colour(86, 96, 122) : kPanelDark.interpolatedWith(kGrid, 0.5f)); g.fillRoundedRectangle(k, 3.0f); if (doing) {g.setColour(kSoft); g.drawRoundedRectangle(k.reduced(0.5f), 3.0f, 1.0f);}
            const juce::Colour ink = on || doing ? juce::Colours::white : kSoft.withAlpha(0.75f); const float cx = k.getCentreX(), cy = k.getCentreY(), q = fs*0.42f; g.setColour(ink);
            if (b == 0) {juce::Path p; p.addTriangle(cx - q*0.75f, cy - q, cx - q*0.75f, cy + q, cx + q*1.05f, cy); g.fillPath(p);} else if (b == 1) {g.fillRect(cx - q*0.85f, cy - q*0.95f, q*0.6f, q*1.9f); g.fillRect(cx + q*0.25f, cy - q*0.95f, q*0.6f, q*1.9f);}
            else text(b == 2 ? "clear" : "auto", k.getX(), k.getY(), k.getWidth(), k.getHeight(), juce::Justification::centred, ink, fs*0.85f, on);
            hit((int)k.getX(), (int)k.getY(), (int)std::ceil(k.getWidth()), (int)std::ceil(k.getHeight()), b == 0 ? hitPlay : b == 1 ? hitPause : b == 2 ? hitClear : hitAuto);
        }
        const float keys = 2.0f + edge + 2.0f*key + gapY; text(aims ? "song" : gradeTuned ? "grade *" : "grade", gx + 2.0f, keys + fs*0.35f, gw - 4.0f, fs*1.5f, juce::Justification::centred, kText, fs*1.05f, true); //* = tuned scoring
        const float head = keys + fs*1.85f, top = head + r*2.0f, end = (float)l.footY - markers - r - fs*(aims ? 2.6f : 1.6f);
        auto Y = [&](double q) {return top + (end - top)*(float)(aims ? (q <= 100.0 ? 0.93*greater(q - 1.0, 0.0)/99.0 : 0.93 + 0.07*lesser((q - 100.0)/60.0, 1.0)) : lesser(std::log(greater(q, 1.0))/std::log(99.0), 1.0));};
        for (int q : aims ? std::vector<int>{1, 10, 25, 50, 75, 100} : std::vector<int>{1, 2, 5, 10, 20, 50, 99}) {
            g.setColour(juce::Colour(130, 136, 150)); g.fillRect(gx + 1.0f, std::floor(Y(q)), fs*0.5f, 1.0f);
            text(juce::String(q), gx + fs*0.75f, Y(q) - fs*0.7f, fs*2.0f, fs*1.4f, juce::Justification::centredLeft, juce::Colour(140, 146, 160), fs*0.82f);
        }
        const double now = aims ? (double)hitShown() : (double)dataGrade[(size_t)((pos + cols - 1)%cols)]; const float x = gx + gw - r - fs*0.3f, y = now > 0.0 ? Y(now) : end;
        //ONE SHAPE: the ring grows a point towards where the grade is heading; the point is longer the faster it moves, and never quite goes away
        const int needs = aims ? (now <= mdhit::kEdge ? -1 : hitGrade.furthest) : needsWork; //(the hit target: what is furthest from the hits, thicker the further; white while the song is on target)
        const float out = needs < 0 ? 0.0f : aims ? greater(((float)now - 50.0f)*0.4f, 4.0f) : outFor[needs], ring = fs*(0.16f + 0.42f*lesser(out/20.0f, 1.0f)); //full thickness after 20 seconds
        const juce::Colour rc = now <= 0.0 ? kEdge : (needs == 7 ? kYellow : needs > 2 ? kMovement : needs >= 0 ? kSection[needs] : juce::Colours::white);
        juce::Path shape; shape.addEllipse(x - r, y - r, r*2.0f, r*2.0f); float below = r;
        if (now > 0.0 && gradeDir != 0) {
            const float then = Y(gradeThen), sgn = gradeDir > 0 ? -1.0f : 1.0f;
            g.setColour(rc.withAlpha(0.35f)); g.fillRoundedRectangle(x - fs*0.35f, lesser(y, then), fs*0.7f, std::fabs(y - then), fs*0.35f);
            float reach = r*(1.38f + 0.82f*lesser(gradeMove/5.0f, 1.0f)); if (sgn < 0.0f) reach = juce::jlimit(r*1.2f, reach, y - head); const float co = r/reach, si = std::sqrt(1.0f - co*co); if (sgn > 0.0f) below = reach; //tangent lines from the tip to the circle
            juce::Path tip; const float ty = y + sgn*r*co; tip.startNewSubPath(x - r*si, ty); tip.lineTo(x, y + sgn*reach); tip.lineTo(x + r*si, ty); tip.closeSubPath(); g.setColour(rc); g.fillPath(tip); //(drawn apart from the circle, so they always join whichever way it points)
            if (sgn < 0.0f) {shape.clear(); juce::Path e; e.addEllipse(x - r, y - r, r*2.0f, r*2.0f); g.setColour(rc); g.fillPath(e); g.fillPath(tip);}
        }
        g.setColour(rc); g.fillPath(shape);
        g.setColour(kBack); g.fillEllipse(x - r + ring, y - r + ring, (r - ring)*2.0f, (r - ring)*2.0f);
        const juce::String n = now <= 0.0 ? juce::String("-") : (now < 1000.0 ? juce::String((int)now) : juce::String("999+"));
        text(n, x - r, y - r, r*2.0f, r*2.0f, juce::Justification::centred, now > 0.0 ? juce::Colours::white.withAlpha(aims && !hitGrade.settled ? 0.55f : 1.0f) : kSoft, n.length() > 3 ? fs*0.68f : (n.length() > 2 ? fs*0.88f : fs*1.15f), true);
        if (aims) { //THE WORDS travel with the pin: every section the song so far (since "clear") is past the edge in, the worst first. What it is like right now is what the lit headers say
            std::vector<std::pair<juce::String, int>> said; if (hitShown() <= 0.0f) said.push_back({"listening", -2}); else if (!hitGrade.settled) said.push_back({"settling", -2}); else said = songWords(); if (said.size() > 3) said.resize(3);
            const float step = fs*1.2f, tall = step*(float)said.size(), last = (float)l.footY - markers - fs*0.2f; wordsAt = wordsAt <= 0.0f ? below : wordsAt + (below - wordsAt)*0.12f; float wy = y + wordsAt + fs*0.25f; if (wy + tall > last) wy = juce::jmax(top - r, y - r*1.15f - tall - (gradeDir > 0 ? r*1.1f : 0.0f)); //(over the pin where there is no room under it)
            for (size_t i = 0; i < said.size(); ++i, wy += step) {
                const int k = said[i].second; const bool soft = i > 0 && said[0].second == -1; const float size = fs*(soft ? 0.86f : 0.95f), ww = lesser(font(size, !soft).getStringWidthFloat(said[i].first) + fs*0.3f, gw - 4.0f), cx = juce::jlimit(gx + 2.0f + ww*0.5f, gx + gw - 2.0f - ww*0.5f, x); const juce::Colour ink = k == -2 ? kSoft.withAlpha(0.75f) : k < 0 ? juce::Colours::white : k == 4 ? kYellow : k > 2 ? kMovement : kSection[k].brighter(0.35f);
                g.setColour(kPanel.withAlpha(0.88f)); g.fillRoundedRectangle(cx - ww*0.5f, wy, ww, step, 3.0f); text(said[i].first, cx - ww*0.5f, wy, ww, step, juce::Justification::centred, soft ? ink.withAlpha(0.7f) : ink, size, !soft && k != -2);
            }
        }
        //WHAT YOU SET ONCE: the hits it aims for, the view, and "tune"; above them the lab markers (yellow = settings from the Analyser in use, a click switches them off here)
        float my = (float)l.footY - markers; const juce::Colour dim = kSoft.withAlpha(0.45f), quiet = kSoft.withAlpha(0.55f);
        auto marker = [&](const juce::String& t, juce::Colour col, int id, float size = 0.85f) {text(t, gx + 2.0f, my, gw - 4.0f, row, juce::Justification::centred, col, fs*size); if (id >= 0) hit((int)gx, (int)my, (int)gw, (int)std::ceil(row), id); my += row;};
        if (labs[0]) marker(hintLabDisabled ? "hintLAB off" : (juce::Time::getMillisecondCounter() - labSyncedAtMs < 4000u ? "synced" : "hintLAB"), hintLabDisabled ? dim : kYellow, hitHintLab);
        if (labs[1]) marker(gradeLabState == 1 ? "gradeLAB" : (gradeLabState == 2 ? "gradeLAB off" : "gradeLAB (old)"), gradeLabState == 1 ? kYellow : dim, gradeLabState != 3 ? (int)hitGradeLab : -1);
        if (mapView() && !cubeView()) {if (zoomSet()) marker("zoom", zoomSaved.on ? juce::Colours::white : quiet, hitZoom); marker(trailText(), trail == trailUsual ? kSoft : juce::Colours::white, hitTrail);} //how long the dots stay: press and drag, double-click = 4 bars / 8 s
        g.setColour(kGrid); g.fillRect(gx + edge, std::floor(my + fs*0.1f), gw - 2.0f*edge, 1.0f); my += fs*0.35f;
        marker(aims ? "target" : "target off", quiet, hitGradeKind, 0.8f);
        if (aims) {const bool few = hitCount > 0 && hitCount < mdhit::kFewHits; marker(genreText(), few ? kYellow : kSoft, hitGenre); marker(yearsText(), few ? kYellow : kSoft, hitYears);}
        my += fs*0.35f; static const char* const view5[viewModes] = {"timeline", "map", "wide map", "3 maps", "cube"}; marker("view: " + juce::String(view5[juce::jlimit(0, viewModes - 1, viewMode)]), kSoft.withAlpha(0.8f), hitView);
        marker("tune", kSoft.withAlpha(tuneOpen ? 1.0f : 0.6f), hitTune);
    }

    if (tuneOpen) { //THE SETTINGS ROW
        const bool saved = (juce::Time::getMillisecondCounter() - savedAtMs) < 1600u;
        struct Item {juce::String t; int id; float size, alpha;};
        const Item items[4] = {{juce::String("on Airwindows Meter ") + chris::kVersion, -1, 14.0f, 0.45f},
            {juce::String(hintsHidden() ? "[x]" : "[ ]") + " hide swing bars", 17, 10.0f, 1.0f}, {lab.fromFile ? "reset to hintLAB" : "factory", hitFactory, 8.0f, 1.0f}, {saved ? "saved" : "save default", hitSave, 9.0f, 1.0f}};
        float total = 0.0f; for (const Item& i : items) total += i.size;
        const float each = (float)(displayWidth - 4)/total; float x = 2.0f;
        g.setColour(kRail); g.fillRect(2, l.footY, displayWidth - 4, l.footH);
        for (const Item& i : items) {
            text(i.t, x + 3.0f, (float)l.footY, i.size*each - 6.0f, (float)l.footH, juce::Justification::centred, kText.withAlpha(i.alpha), fs*0.88f);
            if (i.id >= 0) hit((int)x, l.footY, (int)(i.size*each), l.footH, i.id);
            x += i.size*each;
        }
    }
    if (mapView() && zoomSet() && !(l.cube && look.main == 0)) { //the zoom switch, at the end of the big picture's header (the cube has its own among the others); without the cube in the column
        if (l.cube && look.main < 4) {const auto head = l.slot[look.main].withHeight(l.headH).toFloat(); const juce::Rectangle<float> r(head.getRight() - fs*4.1f, head.getY() + head.getHeight()*0.14f, fs*3.7f, head.getHeight()*0.72f); g.setColour(zoomSaved.on ? juce::Colour(74, 82, 97) : kPanelDark); g.fillRoundedRectangle(r, 3.0f); text("zoom", r.getX(), r.getY(), r.getWidth(), r.getHeight(), juce::Justification::centred, zoomSaved.on ? juce::Colours::white : kSoft.withAlpha(0.7f), fs*0.85f, zoomSaved.on); hits.push_back({r.toNearestInt(), hitZoom});}
    }
    if (boxMap >= 0 && boxed) {const juce::Rectangle<float> r(boxFrom, boxTo); g.setColour(juce::Colours::white.withAlpha(0.09f)); g.fillRect(r); g.setColour(juce::Colours::white.withAlpha(0.9f)); g.drawRect(r, greater(1.0f, u*1.2f));}
    else paintHover(g, l);
}

//THE MAPS: time taken out. Every dot is one window (left and right apart when they differ), new ones bright and large, fading over 8 seconds (or as long as you set it). Loud is up, in real dB.
//Foundation runs from deep to high. Detail runs from dull to bright, on a fixed scale with a blue dot in the middle. Its swing bar reads the average of these same dots, so the ring and the bar always say the same.
bool AirwindowsMeter::mapDot(const MapWin& win, int ch, int map, MapDot& d) const
{
    if (map == 2) {MapDot hz; if (!mapDot(win, ch, 0, hz) || !mapDot(win, ch, 1, d)) return false; d.y = d.x; d.x = hz.x; d.pitch = hz.pitch; d.in = d.x > -0.001f && d.x < 1.001f && d.y > -0.001f && d.y < 1.001f; return true;} //foundation's place across, tone's up
    const bool detail = map == 1;
    const float peak = win.peak[ch]*200.0f, slew = std::sqrt(win.slew[ch])*300.0f;
    if (peak < 1.0f) return false; //(below -92 dB there is nothing to place)
    d.tall = peak/200.0f; d.y = lens.place(zoom::level, lens.edge(zoom::level, zoom::heightOf(d.tall))); d.over = -100.0f;
    if (detail) {
        if (slew < 0.5f) return false;
        d.tone = 40.0f*std::log10(slew/(peak*0.945433426957143f)); d.over = 40.0f*std::log10(slew/200.0f);
        d.x = lens.place(zoom::tone, lens.edge(zoom::tone, d.tone));
    } else {
        const float zero = juce::jlimit(0.0f, 192.0f, (float)(std::sqrt(win.zero[ch])*6.0f) - 6.0f), bass = juce::jlimit(0.0f, 199.0f, (float)(std::sqrt(zero)*16.2f) - 20.0f);
        d.pitch = 199.0f - bass; d.x = lens.place(zoom::hz, lens.edge(zoom::hz, d.pitch));
    }
    d.in = d.x > -0.001f && d.x < 1.001f && d.y > -0.001f && d.y < 1.001f; return true;
}

//How strong a dot still is: 1 = new, 0 = gone
static float mapAge(int age, int span) {return std::pow(juce::jmax(0.0f, 1.0f - (float)age/(float)span), 1.5f);}

juce::Colour AirwindowsMeter::winColour(const MapWin& win, int ch, float over) const
{
    const float peak = win.peak[ch]*200.0f*win.lift, slew = std::sqrt(win.slew[ch])*300.0f*win.lift, past = over - win.limit - highsLine(); //dB past the line where the hits' highs reach
    if (past >= 0.0f && highsNow()) return kYellow;
    if (over > 0.0f) return juce::Colour(255, 51, 43).interpolatedWith(kYellow, 0.55f*lesser(over/greater(over - past, 0.5f), 1.0f)); //over full scale: red, turning orange towards the line; yellow only while more goes past it than in the hits
    return dotColour(slew, peak, (peak*0.32f)/(std::fabs(peak*0.945433426957143f - slew) + 6.18033988749894f));
}

void AirwindowsMeter::drawMapWin(juce::Graphics& g, const MapWin& win, int map, juce::Rectangle<float> area, float size, float alpha) const
{
    MapDot d[2]; bool drawn = false;
    for (int ch = 0; ch < 2; ++ch) {
        if (!mapDot(win, ch, map, d[ch]) || !d[ch].in) continue; const float r = map == 2 ? size*juce::jlimit(0.55f, 1.3f, 0.45f + 0.8f*d[ch].tall) : size; //(the third map shows the level by size)
        if (drawn && std::fabs(d[0].x - d[1].x)*area.getWidth() < 1.5f && std::fabs(d[0].y - d[1].y)*area.getHeight() < 1.5f && std::fabs(d[0].over - d[1].over) < 0.7f) continue; //(both sides the same: once)
        g.setColour(winColour(win, ch, d[ch].over).withAlpha(alpha)); g.fillEllipse(area.getX() + d[ch].x*area.getWidth() - r, area.getBottom() - d[ch].y*area.getHeight() - r, r*2.0f, r*2.0f); drawn = true;
    }
}

//Where the music is now. Across: exactly what the swing bar reads (detail: the dots' average, also past the ends of the bar) or measures from (foundation: the slow average of the bass position). Up: the average loudness of the dots.
void AirwindowsMeter::mapRing(bool detail, float& x, float& y) const
{
    const int span = 188, n = (int)mapLog.size(); float sum = 0.0f, weight = 0.0f; MapDot d; //(the last 8 seconds)
    for (int age = 0; age < juce::jmin(span, n); ++age) for (int ch = 0; ch < 2; ++ch) {
        const MapWin& win = mapLog[(size_t)(n - 1 - age)]; if (!mapDot(win, ch, detail, d)) continue;
        const float k = mapAge(age, span)*win.peak[ch]; sum += k*d.y; weight += k;
    }
    y = weight > 0.0f ? sum/weight : -1.0f;
    x = detail ? lens.place(zoom::tone, toneDen > 0.0f ? toneNum/toneDen : 0.0f) : pitchAt(199.0f - moveMean);
    x = juce::jlimit(0.0f, 1.0f, x);
}

//The last 5 seconds, new ones counting most. The same rules as the two swing bars: 18 dB under the loudest does not count, and sideways the loud ones count for more.
AirwindowsMeter::MapShape AirwindowsMeter::mapShape() const
{
    MapShape out; const int span = juce::jmin(117, (int)mapLog.size()); const size_t n = mapLog.size(); float most = 0.0f; MapDot d;
    for (int age = 0; age < span; ++age) {const MapWin& w = mapLog[n - 1 - (size_t)age]; most = greater(most, greater(w.peak[0], w.peak[1])*mapAge(age, span*2));}
    if (most < 0.04f) return out; //(silence)
    struct One {float x, db, side, even;}; std::vector<One> dots; dots.reserve((size_t)span); float sx = 0.0f, wx = 0.0f, sy = 0.0f, wy = 0.0f;
    for (int age = 0; age < span; ++age) {
        const MapWin& w = mapLog[n - 1 - (size_t)age]; const float top = greater(w.peak[0], w.peak[1]); if (top < most*lab.gateRatio()) continue;
        float pitch = 0.0f; int sides = 0; for (int ch = 0; ch < 2; ++ch) if (mapDot(w, ch, false, d)) {pitch += d.pitch; ++sides;} if (sides == 0) continue;
        const float k = mapAge(age, span), level = lesser(top/most, 1.0f); const One o{pitch/(float)sides, 40.0f*std::log10(top), k*level*level, k};
        dots.push_back(o); sx += o.side*o.x; wx += o.side; sy += o.even*o.db; wy += o.even;
    }
    if (dots.size() < 8 || wx <= 0.0f || wy <= 0.0f) return out;
    out.x = sx/wx; out.db = sy/wy; for (const One& o : dots) {out.side += o.side*lesser(std::fabs(o.x - out.x), 1.5f*lab.moveRange)/wx; out.tall += o.even*std::fabs(o.db - out.db)/wy;}
    out.ok = true; return out;
}

//THE HOLDS. What is kept is everything since the start, the last hold or the last double-click (his choice: a short tail of dots on screen, the whole part in the hold), and then the meter starts again, exactly as with a double-click
bool AirwindowsMeter::canHold() const
{
    const Range r = parked() ? shown() : Range{0, (int)mapLog.size()}; int n = 0; for (int i = r.to; i > r.from && n < 40;) {const MapWin& w = mapLog[(size_t)--i]; if (w.peak[0] + w.peak[1] > 0.14f) ++n;} return n >= 40; //under 2 seconds of sound
}

void AirwindowsMeter::takeHold(int slot)
{
    if (slot < 0 || slot >= holdMost) return;
    juce::MemoryBlock all; const int n = holdSize; const bool part = parked(); const Range r = part ? shown() : Range{0, (int)mapLog.size()}; //(a parked focus: only that part, and the meter goes on, so verse and chorus can be held one after the other)
    for (int m = 0; m < maps; ++m) {
        std::vector<float> dots((size_t)(n*n), 0.0f), soft((size_t)(n*n), 0.0f); MapDot d;
        for (int c = r.from; c < r.to; ++c) for (int ch = 0; ch < 2; ++ch) if (mapDot(mapLog[(size_t)c], ch, m, d) && d.tall > 0.0f) { //on fixed scales, whatever part of them is showing
            const float tone = (d.tone + toneSpan)/(2.0f*toneSpan), x = m == 1 ? tone : (d.pitch - pitchLow)/(pitchMost - pitchLow);
            dots[(size_t)(juce::jlimit(0, n - 1, (int)((m == 2 ? tone : d.tall/holdTall)*(float)n))*n + juce::jlimit(0, n - 1, (int)(x*(float)n)))] += 1.0f;
        }
        float most = 1.0e-6f;
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
            float v = 0.0f;
            for (int b = -8; b <= 8; ++b) for (int a = -8; a <= 8; ++a) if (x + a >= 0 && x + a < n && y + b >= 0 && y + b < n) v += dots[(size_t)((y + b)*n + x + a)]*std::exp(-((float)(a*a)/12.8f + (float)(b*b)/(m == 2 ? 12.8f : 6.0f)));
            soft[(size_t)(y*n + x)] = v; most = greater(most, v);
        }
        for (float v : soft) {const auto q = (juce::uint8)juce::roundToInt(255.0f*v/most); all.append(&q, 1);}
    }
    { //and in 3D
        constexpr int b = blobSize; std::vector<float> v((size_t)(b*b*b), 0.0f), w; MapDot f, d; auto at = [](float x) {return juce::jlimit(0, b - 1, (int)(x*(float)b));};
        for (int c = r.from; c < r.to; ++c) for (int ch = 0; ch < 2; ++ch) if (mapDot(mapLog[(size_t)c], ch, 0, f) && mapDot(mapLog[(size_t)c], ch, 1, d) && f.tall > 0.0f) v[(size_t)((at((d.tone + toneSpan)/(2.0f*toneSpan))*b + at(f.tall/blobTall))*b + at((f.pitch - pitchLow)/(pitchMost - pitchLow)))] += 1.0f;
        for (int step : {1, b, b*b}) {w.assign(v.size(), 0.0f); for (int i = 0; i < b*b*b; ++i) {const int here = i/step%b; for (int k = -3; k <= 3; ++k) if (here + k >= 0 && here + k < b) w[(size_t)i] += v[(size_t)(i + k*step)]*std::exp(-(float)(k*k)/1.4f);} v.swap(w);} //softened in each direction
        const float most = greater(*std::max_element(v.begin(), v.end()), 1.0e-6f); for (float x : v) {const auto q = (juce::uint8)juce::roundToInt(255.0f*x/most); all.append(&q, 1);}
    }
    juce::MemoryBlock small; {juce::MemoryOutputStream out(small, false); juce::GZIPCompressorOutputStream zip(out, 9); zip.write(all.getData(), all.getSize()); zip.flush();} //(mostly empty space, so it packs well)
    Hold& h = holds[(size_t)slot]; h.data = "5:" + juce::Base64::toBase64(small.getData(), small.getSize()); h.shown = true; if (h.name.isEmpty()) h.name = "hold " + juce::String(slot + 1);
    if (!shapeHold(h)) h = Hold(); writeHolds();
    if (h.used() && !part) startAgain(); //so the next hold holds only what is played next
}

void AirwindowsMeter::clearHold(int slot) {if (slot >= 0 && slot < holdMost) {holds[(size_t)slot] = Hold(); writeHolds();}}

//Each hold: slot, shown or not, name, shape
void AirwindowsMeter::writeHolds()
{
    holdText = {}; holdVersion = (holdVersion + 1)%1000000;
    for (int i = 0; i < holdMost; ++i) {
        const Hold& h = holds[(size_t)i]; if (!h.used()) continue;
        holdText << (holdText.isEmpty() ? "" : ";") << i << " " << (h.shown ? 1 : 0) << " " << juce::Base64::toBase64(h.name) << " " << h.data;
    }
}

void AirwindowsMeter::readHolds()
{
    for (Hold& h : holds) h = Hold();
    holdVersion = (holdVersion + 1)%1000000;
    const auto old = juce::StringArray::fromTokens(holdText, " ", "");
    if (old.size() == 2 && (old[0] == "2" || old[0] == "3")) { //a project from when there was one hold, without a name: it takes the first place
        Hold& h = holds[0]; h.data = old[0] + ":" + old[1]; h.name = "hold 1"; if (!shapeHold(h)) h = Hold();
    } else for (const auto& one : juce::StringArray::fromTokens(holdText, ";", "")) {
        const auto parts = juce::StringArray::fromTokens(one, " ", ""); const int slot = parts[0].getIntValue();
        if (parts.size() != 4 || slot < 0 || slot >= holdMost) continue;
        Hold& h = holds[(size_t)slot]; juce::MemoryOutputStream name; juce::Base64::convertFromBase64(name, parts[2]);
        h.name = name.toUTF8().substring(0, holdNameMost); if (h.name.isEmpty()) h.name = "hold " + juce::String(slot + 1); h.shown = parts[1] != "0"; h.data = parts[3]; if (!shapeHold(h)) h = Hold();
    }
}

//The outline of everything in a grid above a level: walked round with the inside on the left, so a gap in the middle stays a gap. tip = its highest point.
static juce::Path outline(const juce::uint8* p, int n, float over, juce::Point<float>* tip)
{
    const int side = n + 4; //two more all round: first the edge again, then nothing, so a shape that runs off the scale closes outside it
    auto at = [&](int i, int j) {return i == 0 || j == 0 || i == side - 1 || j == side - 1 ? 0.0f : (float)p[juce::jlimit(0, n - 1, j - 2)*n + juce::jlimit(0, n - 1, i - 2)];};
    struct Step {int to = -1; juce::Point<float> at;}; std::vector<Step> steps((size_t)(2*side*side));
    for (int j = 0; j + 1 < side; ++j) for (int i = 0; i + 1 < side; ++i) {
        const float a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1); const int kind = (a >= over ? 1 : 0) + (b >= over ? 2 : 0) + (c >= over ? 4 : 0) + (d >= over ? 8 : 0);
        if (kind == 0 || kind == 15) continue;
        const int key[4] = {2*(j*side + i), 2*(j*side + i + 1) + 1, 2*((j + 1)*side + i), 2*(j*side + i) + 1}; //bottom, right, top, left
        auto spot = [&](int e) {
            auto part = [&](float u, float v) {return (over - u)/(v - u);}; juce::Point<float> q;
            if (e == 0) q = {(float)i + part(a, b), (float)j}; else if (e == 1) q = {(float)i + 1.0f, (float)j + part(b, c)}; else if (e == 2) q = {(float)i + part(d, c), (float)j + 1.0f}; else q = {(float)i, (float)j + part(a, d)};
            return juce::Point<float>((q.x - 1.5f)/(float)n, (q.y - 1.5f)/(float)n);
        };
        auto go = [&](int from, int to) {steps[(size_t)key[from]] = {key[to], spot(from)};};
        static const signed char way[16][4] = {{-1, 0, -1, 0}, {0, 3, -1, 0}, {1, 0, -1, 0}, {1, 3, -1, 0}, {2, 1, -1, 0}, {0, 3, 2, 1}, {2, 0, -1, 0}, {2, 3, -1, 0}, {3, 2, -1, 0}, {0, 2, -1, 0}, {1, 0, 3, 2}, {1, 2, -1, 0}, {3, 1, -1, 0}, {0, 1, -1, 0}, {3, 0, -1, 0}, {-1, 0, -1, 0}};
        for (int w = 0; w < 4; w += 2) if (way[kind][w] >= 0) go(way[kind][w], way[kind][w + 1]);
    }
    juce::Path out; float high = -10.0f;
    for (size_t s = 0; s < steps.size(); ++s) {
        std::vector<juce::Point<float>> loop; for (int k = (int)s; k >= 0 && steps[(size_t)k].to >= 0;) {Step& e = steps[(size_t)k]; loop.push_back(e.at); k = e.to; e.to = -1;}
        if (loop.size() < 8) continue; //a speck
        auto mid = [&](size_t i) {return (loop[i % loop.size()] + loop[(i + 1) % loop.size()])*0.5f;};
        out.startNewSubPath(mid(0)); for (size_t i = 1; i <= loop.size(); ++i) {const auto c = loop[i % loop.size()], e = mid(i); out.quadraticTo(c, e); if (c.y > high) {high = c.y; if (tip != nullptr) *tip = c;}}
        out.closeSubPath();
    }
    return out;
}

bool AirwindowsMeter::shapeHold(Hold& h)
{
    const bool older = h.data.startsWith("2:"), solid = h.data.startsWith("5:"), three = solid || h.data.startsWith("4:"); const int many = three ? maps : 2; /*(3 = from meterDARK, or before the third map: nothing to show there)*/ const int n = older ? 40 : holdSize; h.range = older ? topUsual : holdTall; juce::MemoryOutputStream bytes; //(2 = the first build with holds: coarser, and only as high as the map was)
    if ((!older && !three && !h.data.startsWith("3:")) || !juce::Base64::convertFromBase64(bytes, h.data.substring(2))) return false;
    if (solid) {juce::MemoryInputStream in(bytes.getMemoryBlock(), true); juce::GZIPDecompressorInputStream zip(in); bytes.reset(); juce::HeapBlock<char> part(65536); for (int got; (got = zip.read(part, 65536)) > 0 && bytes.getDataSize() < 200000;) bytes.write(part, (size_t)got);} //(5 = packed, with the 3D shape after the three flat ones)
    if ((int)bytes.getDataSize() != many*n*n + (solid ? blobSize*blobSize*blobSize : 0)) return false;
    bool any = false; for (int m = many; m < maps; ++m) h.shape[m] = h.core[m] = juce::Path();
    for (int m = 0; m < many; ++m) {
        const auto* p = static_cast<const juce::uint8*>(bytes.getData()) + m*n*n; h.shape[m] = h.core[m] = juce::Path();
        std::vector<int> order(p, p + n*n); std::sort(order.rbegin(), order.rend()); float total = 0.0f, sum = 0.0f, most = 1.0f, dense = 1.0f; for (int v : order) total += (float)v;
        if (total <= 0.0f) continue;
        for (int v : order) {sum += (float)v; if (sum < total*0.9f) most = greater(v, 1.0f); if (sum < total*0.6f) dense = greater(v, 1.0f);}
        h.shape[m] = outline(p, n, most, &h.tip[m]); h.core[m] = outline(p, n, dense, nullptr); any = any || !h.shape[m].isEmpty();
    }
    h.blob.clear(); if (any && three) {const auto* p = static_cast<const juce::uint8*>(bytes.getData()); shapeBlob(h, p, solid ? p + many*n*n : nullptr);} return any;
}

//The row under the balance bar. A click on an empty place holds everything since the last hold or double-click and starts the meter again, on a filled one shows or hides it; the right button has the rest.
void AirwindowsMeter::paintHoldRow(juce::Graphics& g, const Layout& l)
{
    const float fs = l.fs, y = (float)l.holdY, h = (float)l.holdH, cy = y + h*0.5f, left = (float)l.x0, room = (float)(l.x1 - l.x0), end = lesser(fs*4.6f, room*0.12f), each = (room - end)/(float)holdMost; const int count = holdCount(); const bool ready = canHold();
    auto text = [&](const juce::String& t, juce::Rectangle<float> r, juce::Justification j, juce::Colour c, float size, bool bold = false) {g.setColour(c); g.setFont(font(size, bold)); g.drawText(t, r, j, true);};
    g.setColour(kPanelDark); g.fillRect(2.0f, y, (float)l.x1 - 2.0f, h); text("holds", {fs*1.7f, y, left - fs*1.7f, h}, juce::Justification::centredLeft, kText, fs, true);
    bool next = true;
    for (int i = 0; i < holdMost; ++i) {
        const Hold& s = holds[(size_t)i]; const juce::Rectangle<float> box(left + (float)i*each + 1.0f, y + 2.0f, each - 3.0f, h - 4.0f); const juce::Colour c = kHold[i]; const float r = lesser(fs*0.28f, box.getWidth()*0.12f), round = fs*0.3f;
        if (s.used()) {
            g.setColour(s.shown ? c.withAlpha(0.16f) : kBack); g.fillRoundedRectangle(box, round); g.setColour(s.shown ? c : kGrid); g.drawRoundedRectangle(box.reduced(0.5f), round, s.shown ? 1.4f : 1.0f);
            const float cx = box.getX() + r + fs*0.4f; g.setColour(c); if (s.shown) g.fillEllipse(cx - r, cy - r, r*2.0f, r*2.0f); else g.drawEllipse(cx - r, cy - r, r*2.0f, r*2.0f, 1.2f);
            text(s.name, box.withLeft(cx + r + fs*0.35f).withTrimmedRight(2.0f), juce::Justification::centredLeft, s.shown ? juce::Colours::white : kSoft.withAlpha(0.75f), fs*0.88f, s.shown);
        } else {
            const bool refused = i == holdRefused && juce::Time::getMillisecondCounter() - holdRefusedAt < 2000u;
            g.setColour(kGrid); g.drawRoundedRectangle(box.reduced(0.5f), round, 1.0f);
            text(refused ? (parked() ? "too short" : "play first") : next ? "+ hold" : "+", box, juce::Justification::centred, refused ? kYellow : (next && ready ? kText : kSoft.withAlpha(0.45f)), fs*0.88f); next = false;
        }
        hits.push_back({box.toNearestInt(), hitHold + i});
    }
    if (count > 0) {const juce::Rectangle<float> box(left + room - end, y, end, h); text(end > fs*4.0f ? "clear all" : "clear", box, juce::Justification::centred, kSoft.withAlpha(0.8f), fs*0.82f); hits.push_back({box.toNearestInt(), hitHoldClear});}
}

//The Hz scale under a map, with its lines
void AirwindowsMeter::paintHz(juce::Graphics& g, juce::Rectangle<float> area, float under, float fs) const
{
    const float left = area.getX(), top = area.getY(), w = area.getWidth(), h = area.getHeight(); const juce::Colour line = kEdge.withAlpha(0.22f); auto X = [&](float v) {return left + v*w;};
    auto text = [&](const juce::String& t, float x, float y, float ww, juce::Justification j, juce::Colour c, float size) {g.setColour(c); g.setFont(font(size)); g.drawFittedText(t, juce::Rectangle<float>(x, y - fs*0.7f, ww, fs*1.4f).toNearestInt(), j, 1, 0.7f);};
    const bool start = lens.lo[zoom::hz] < -1.0f, near = lens.span(zoom::hz) < 120.0f; if (start) text("20 Hz", left, under, fs*3.4f, juce::Justification::centredLeft, kSoft, fs*0.85f);
    float last = start ? left + fs*3.0f : left - fs*2.0f;
    for (const HzMark& m : kHzMarks) { //(the ones between only once you are closer in)
        const float v = pitchAt(m.pitch), x = X(v); if (v < 0.0f || v > 1.0f || m.pitch <= pitchLow || (m.fine && !near)) continue;
        g.setColour(line); g.fillRect(std::floor(x), top, 1.0f, h); const float half = font(fs*0.85f).getStringWidthFloat(m.t)*0.5f + fs*0.25f, at = juce::jlimit(left + half, juce::jmax(left + half, left + w - half), x); if (at - half < last) continue;
        text(m.t, at - half, under, half*2.0f, juce::Justification::centred, kSoft, fs*0.85f); last = at + half;
    }
}

//Shared by all three maps: from a hold's own scales to a map, the shapes behind the dots, the dots themselves, and the names of the shapes
juce::Point<float> AirwindowsMeter::holdPoint(const Hold& hold, int map, juce::Point<float> p) const
{
    auto tone = [&](float v) {return lens.place(zoom::tone, (v*2.0f - 1.0f)*toneSpan);}; return {map == 1 ? tone(p.x) : pitchAt(pitchLow + p.x*(pitchMost - pitchLow)), map == 2 ? tone(p.y) : lens.place(zoom::level, zoom::heightOf(p.y*hold.range))};
}

juce::Path AirwindowsMeter::holdPath(const Hold& hold, int map, juce::Rectangle<float> area, bool core) const //(point by point, as the height is not one even scale)
{
    juce::Path out; auto at = [&](float x, float y) {const auto p = holdPoint(hold, map, {x, y}); return juce::Point<float>(area.getX() + p.x*area.getWidth(), area.getBottom() - p.y*area.getHeight());};
    for (juce::Path::Iterator i(core ? hold.core[map] : hold.shape[map]); i.next();) {
        if (i.elementType == juce::Path::Iterator::startNewSubPath) out.startNewSubPath(at(i.x1, i.y1)); else if (i.elementType == juce::Path::Iterator::lineTo) out.lineTo(at(i.x1, i.y1));
        else if (i.elementType == juce::Path::Iterator::quadraticTo) out.quadraticTo(at(i.x1, i.y1), at(i.x2, i.y2)); else if (i.elementType == juce::Path::Iterator::cubicTo) out.cubicTo(at(i.x1, i.y1), at(i.x2, i.y2), at(i.x3, i.y3)); else out.closeSubPath();
    }
    return out;
}

void AirwindowsMeter::paintHoldShapes(juce::Graphics& g, int map, juce::Rectangle<float> area, float u)
{
    const float left = area.getX(), top = area.getY(), w = area.getWidth(), h = area.getHeight();
    if (std::any_of(holds.begin(), holds.end(), [](const Hold& o) {return o.used() && o.shown;})) {
        auto& layer = holdLayer[map]; const float scale = juce::jlimit(1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int iw = juce::jmax(1, juce::roundToInt(w*scale)), ih = juce::jmax(1, juce::roundToInt(h*scale));
        const auto seenAt = lens.key(); const std::array<float, 7> made{(float)holdVersion, seenAt[0], seenAt[1], seenAt[2], seenAt[3], seenAt[4], seenAt[5]};
        if (!layer.image.isValid() || layer.image.getWidth() != iw || layer.image.getHeight() != ih || layer.made != made) {
            layer.image = juce::Image(juce::Image::ARGB, iw, ih, true); layer.made = made; juce::Graphics lg(layer.image); lg.addTransform(juce::AffineTransform::translation(-left, -top).scaled((float)iw/w, (float)ih/h));
            for (int i = 0; i < holdMost; ++i) if (const Hold& hold = holds[(size_t)i]; hold.used() && hold.shown) {
                const juce::Path edge = holdPath(hold, map, area); const juce::Colour c = kHold[i];
                lg.setColour(c.withAlpha(0.10f)); lg.fillPath(edge); lg.fillPath(holdPath(hold, map, area, true)); lg.setColour(c.withAlpha(0.95f)); lg.strokePath(edge, juce::PathStrokeType(greater(1.2f, u*1.7f), juce::PathStrokeType::curved));
            }
        }
        g.setOpacity(1.0f); g.drawImage(layer.image, area);
    }
}

//Oldest first
void AirwindowsMeter::paintDots(juce::Graphics& g, int map, juce::Rectangle<float> box, float u)
{
    const float w = box.getWidth(), h = box.getHeight();
    juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(box.toNearestInt());
    const Range r = shown(); const bool still = parked(); const int n = r.to; int span = r.size(); if (n == 0) return;
    if (!still && focusSpan() == 0) { //ALL OF THEM: each older dot is drawn once, small and see-through, into a picture that stays (so where they crowd it gets denser); the last 2 seconds move on top
        auto& layer = mapLayer[map]; span = 47;
        const float scale = juce::jlimit(1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int iw = juce::jmax(1, juce::roundToInt(w*scale)), ih = juce::jmax(1, juce::roundToInt(h*scale));
        const auto seenAt = lens.key(); const std::array<float, 7> made{map == 0 ? 0.0f : highsLine() + (highsNow() ? 1000.0f : 0.0f), seenAt[0], seenAt[1], seenAt[2], seenAt[3], seenAt[4], seenAt[5]};
        if (!layer.image.isValid() || layer.image.getWidth() != iw || layer.image.getHeight() != ih || layer.made != made) {layer.image = juce::Image(juce::Image::ARGB, iw, ih, true); layer.drawn = 0; layer.made = made;}
        const size_t upTo = n > span ? (size_t)(n - span) : 0; //(a long song is redrawn over a few frames, so resizing never stalls)
        if (layer.drawn < upTo) {
            juce::Graphics lg(layer.image); lg.addTransform(juce::AffineTransform::scale((float)iw/w, (float)ih/h));
            for (int k2 = 0; k2 < 6000 && layer.drawn < upTo; ++k2) drawMapWin(lg, mapLog[layer.drawn++], map, {0.0f, 0.0f, w, h}, u*2.1f, 0.42f);
        }
        g.setOpacity(1.0f); g.drawImage(layer.image, box);
    }
    for (int age = juce::jmin(span, n) - 1; age >= 0; --age) {
        const float f = still ? 0.55f : mapAge(age, span), ending = still ? 1.0f : (float)(span - age)/(float)juce::jmax(6, span/16); //(parked: all of them alike)
        drawMapWin(g, mapLog[(size_t)(n - 1 - age)], map, box, u*(1.9f + 3.4f*f), lesser(0.10f + 0.85f*f, 0.10f*lesser(ending, 1.0f) + 0.85f*f));
    }
}

//At the top of their shapes and never over each other
void AirwindowsMeter::paintHoldNames(juce::Graphics& g, int map, juce::Rectangle<float> area, float fs)
{
    const float left = area.getX(), top = area.getY(), w = area.getWidth(), h = area.getHeight(), bottom = top + h;
    juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(left, top, w, h).toNearestInt()); std::vector<juce::Rectangle<float>> taken; const float size = fs*0.88f, tall = size*1.15f;
    for (int i = 0; i < holdMost; ++i) if (const Hold& hold = holds[(size_t)i]; hold.used() && hold.shown && !hold.shape[map].isEmpty()) {
        if (!holdPath(hold, map, area).getBounds().intersects(juce::Rectangle<float>(left, top, w, h))) continue;
        const auto at = holdPoint(hold, map, hold.tip[map]); const juce::Point<float> tip(left + at.x*w, bottom - at.y*h); const float wide = lesser(font(size, true).getStringWidthFloat(hold.name) + 4.0f, w);
        juce::Rectangle<float> r(juce::jlimit(left, left + w - wide, tip.x - wide*0.5f), juce::jlimit(top, bottom - tall, tip.y - tall - 1.0f), wide, tall); const float from = r.getY();
        for (int tries = 1; tries < 17 && std::any_of(taken.begin(), taken.end(), [&](const auto& o) {return o.intersects(r);}); ++tries) r.setY(juce::jlimit(top, bottom - tall, from + tall*(float)((tries + 1)/2)*(tries%2 == 1 ? 1.0f : -1.0f)));
        taken.push_back(r); g.setFont(font(size, true)); g.setColour(kBack.withAlpha(0.75f)); for (int q = 0; q < 9; ++q) if (q != 4) g.drawText(hold.name, r.translated((float)(q%3 - 1), (float)(q/3 - 1)), juce::Justification::centred, false);
        g.setColour(kHold[i]); g.drawText(hold.name, r, juce::Justification::centred, false);
    }
}

//THE THIRD MAP: Hz across as in foundation, tone up (warm at the bottom, bright at the top). It leaves the level out, so a loud mix does not pile up under 0 dB here; louder dots are bigger instead.
void AirwindowsMeter::paintCross(juce::Graphics& g, const Layout& l)
{
    const float fs = l.fs, u = l.u, headX = l.cube ? (float)l.slot[3].getX() : 2.0f, left = l.cube ? headX + l.labW : (float)l.x0, w = (l.cube ? (float)l.slot[3].getRight() : (float)l.x1) - left, top = (float)l.crossY; const bool open = l.crossH > 0;
    auto text = [&](const juce::String& t, float x, float y, float ww, juce::Justification j, juce::Colour c, float size, bool bold = false) {g.setColour(c); g.setFont(font(size, bold)); g.drawFittedText(t, juce::Rectangle<float>(x, y - fs*0.7f, ww, fs*1.4f).toNearestInt(), j, 1, 0.7f);};
    const float headH = l.cube ? 0.0f : open ? fs*2.0f : (float)l.crossBar, cy = top + headH*0.5f, r = fs*0.38f, tx = fs*0.45f + 2.0f; juce::Path tri;
    if (l.cube) {
        const auto& s = l.slot[3]; const float mid = (float)s.getY() + (float)l.headH*0.5f; g.setColour(kPanel); g.fillRect(s.getX(), s.getY(), s.getWidth(), l.headH); g.setColour(kPanelDark); g.fillRect(headX, top, l.labW, (float)l.crossH);
        paintSwap(g, l, 3); text(names[3], headX - 2.0f + fs*1.7f, mid, fs*10.0f, juce::Justification::centredLeft, kText, fs, true); hits.push_back({s.withHeight(l.headH), hitSwap + 3}); hits.push_back({juce::Rectangle<float>(headX - 2.0f + fs*1.5f, mid - fs*0.8f, font(fs, true).getStringWidthFloat(names[3]) + fs*0.5f, fs*1.6f).toNearestInt(), hitName + 3}); paintToneBar(g, l);
    } else {
    g.setColour(kPanelDark); g.fillRect(headX, top, open ? left - headX : (float)l.x1 - headX, open ? (float)l.crossH : headH); g.setColour(kPanel); g.fillRect(headX, top, left - headX, headH);
    if (open) tri.addTriangle(tx, cy - r*0.8f, tx + r*2.0f, cy - r*0.8f, tx + r, cy + r); else tri.addTriangle(tx + r*0.2f, cy - r, tx + r*0.2f, cy + r, tx + r*1.9f, cy);
    g.setColour(juce::Colour(200, 205, 215)); g.fillPath(tri); text(names[3], fs*1.7f, cy, left - fs*1.7f, juce::Justification::centredLeft, kText, fs, true);
    hits.push_back({juce::Rectangle<float>(headX, top, left - headX, headH).toNearestInt(), hitCross}); hits.push_back({juce::Rectangle<float>(fs*1.5f, cy - fs*0.8f, font(fs, true).getStringWidthFloat(names[3]) + fs*0.5f, fs*1.6f).toNearestInt(), hitName + 3}); } if (!open) return;
    const juce::Rectangle<float> area(left, top, w, (float)l.crossH); const float bottom = area.getBottom(), under = bottom + fs*0.75f; if (w < 20.0f || l.crossH < 8) return;
    auto X = [&](float v) {return left + v*w;}; auto up = [&](float v) {return bottom - v*area.getHeight();};
    const juce::Colour line = kEdge.withAlpha(0.22f), low(105, 235, 135), high(255, 125, 115), mid(140, 185, 255); const float midMark = toneAt(tune[18]); const bool midIn = midMark > 0.0f && midMark < 1.0f;
    g.setColour(juce::Colour(17, 20, 26)); g.fillRect(area);
    {
        juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(area.toNearestInt()); paintHoldShapes(g, 2, area, u);
        g.setColour(line); for (int dB = -60; dB <= 60; ++dB) if (dB != 0 && (dB%6 == 0 || (dB%3 == 0 && lens.span(zoom::tone) < 24.0f) || lens.span(zoom::tone) < 9.0f)) if (const float y = midMark + (float)dB/lens.span(zoom::tone); y > 0.0f && y < 1.0f) g.fillRect(left, std::floor(up(y)), w, 1.0f);
        g.setColour(mid.withAlpha(0.45f)); g.fillRect(left, up(midMark) - 0.75f, w, 1.5f);
    }
    const float wx = l.cube ? headX : fs*1.7f, ww = left - wx - fs*(l.cube ? 0.35f : 0.5f); //what up and down mean, on the left
    if (!midIn || up(midMark) > top + fs*2.4f) text("bright", wx, juce::jmax(top + headH + fs*0.8f, top + (l.cube ? fs*0.8f : fs*2.9f)), ww, juce::Justification::centredRight, high, fs*0.92f, true); text("warm", wx, bottom - fs*0.8f, ww, juce::Justification::centredRight, low, fs*0.92f, true);
    if (const float y = up(midMark); midIn && y > top + headH + fs*2.4f && y < bottom - fs*2.2f) text("balanced", wx, y, ww, juce::Justification::centredRight, mid, fs*0.92f, true);
    hits.push_back({area.toNearestInt(), hitArea + 2}); hits.push_back({juce::Rectangle<float>(headX, top + headH, left - headX, area.getHeight() - headH).toNearestInt(), hitScale + 5}); hits.push_back({juce::Rectangle<float>(left, bottom, w, (float)l.axisH).toNearestInt(), hitScale + 4}); paintHz(g, area, under, fs);
    paintDots(g, 2, area, u); paintHoldNames(g, 2, area, fs); mapBox[2] = area; juce::ignoreUnused(X);
}

//TONE'S SWING BAR, in the header of its square in the cube view: how much warm and bright are mixed in the part that is shown (the same number as in the readouts), against the hits. Middle = a typical hit, and the word lights up where most hits are not
void AirwindowsMeter::paintToneBar(juce::Graphics& g, const Layout& l)
{
    if (hintsHidden() || zones.hits == 0) return; const auto& s = l.slot[3]; const float fs = l.fs, x0 = (float)(s.getX() + nameRoom(3, fs)), w = (float)s.getRight() - x0, cy = (float)s.getY() + (float)l.headH*0.5f; if (w < fs*11.0f) return;
    const auto z = zones.of(hitzones::tone, shownSeconds(), wholeSong()); const float spread = seen.tone/cloudWide, off = seen.ok ? juce::jlimit(-0.5f, 0.5f, (spread - z.middle)/greater(spread < z.middle ? z.middle - z.low : z.high - z.middle, 0.1f)*0.25f) : 0.0f; const int side = !seen.ok ? 0 : spread < z.low ? -1 : spread > z.high ? 1 : 0;
    toneLit += ((side != 0 ? 1.0f : 0.0f) - toneLit)*0.15f; if (side != 0) toneSide = side; g.setColour(kRail.interpolatedWith(juce::Colour(92, 100, 118), toneLit)); g.fillRect(x0, (float)s.getY(), w, (float)l.headH);
    const float mid = x0 + w*0.5f, half = greater(w*0.5f - fs*4.3f, w*0.14f); g.setColour(kEdge.interpolatedWith(juce::Colours::white, toneLit*0.6f)); g.fillRect(mid - half, cy - 1.0f, half*2.0f, 2.0f); g.setColour(juce::Colour(215, 220, 230)); g.fillRect(mid - 1.0f, cy - 6.0f*l.u, 2.0f, 12.0f*l.u);
    for (int q : {-1, 1}) {const bool out = toneLit > 0.35f && toneSide == q; const float ww = w*0.5f - half - fs*0.7f; g.setColour(out ? juce::Colours::white : kSoft); g.setFont(font(fs*1.05f, out)); g.drawFittedText(q < 0 ? "even" : "varied", juce::Rectangle<float>(q < 0 ? mid - half - fs*0.55f - ww : mid + half + fs*0.55f, cy - fs, ww, fs*2.0f).toNearestInt(), q < 0 ? juce::Justification::centredRight : juce::Justification::centredLeft, 1, 0.7f);}
    if (seen.ok) {const float r = 8.0f*lesser(l.u, 1.2f); g.setColour(juce::Colours::white); g.fillEllipse(mid + off*2.0f*half - r, cy - r, r*2.0f, r*2.0f);}
}

int AirwindowsMeter::nameRoom(int k, float fs) const {return (int)std::round(font(fs, true).getStringWidthFloat(names[k]) + fs*2.2f);}

void AirwindowsMeter::paintMap(juce::Graphics& g, const Layout& l, int k)
{
    const auto& s = l.sec[k]; const bool detail = k == 2; const float fs = l.fs, u = l.u;
    const float left = l.wide ? (float)s.x0 : (float)s.headX + (l.cube ? l.labW : fs*3.7f), top = (float)s.dataY, w = (float)s.x1 - left, h = (float)s.dataH, bottom = top + h;
    if (w < 20.0f || h < 8.0f) return;
    auto X = [&](float v) {return left + v*w;}; auto Y = [&](float v) {return bottom - v*h;};
    auto text = [&](const juce::String& t, float x, float y, float ww, juce::Justification j, juce::Colour c, float size, bool bold = false) {g.setColour(c); g.setFont(font(size, bold)); g.drawFittedText(t, juce::Rectangle<float>(x, y - fs*0.7f, ww, fs*1.4f).toNearestInt(), j, 1, 0.7f);};
    const juce::Colour area(17, 20, 26), line = kEdge.withAlpha(0.22f), low(105, 235, 135), high(255, 125, 115), mid(140, 185, 255);
    g.setColour(area); g.fillRect(left, top, w, h);
    const float under = bottom + fs*0.75f, small = fs*0.88f;
    auto level = [&](float db) {return Y(levelAt(db));}; //the height of a level in dB
    auto shows = [&](int db) { //every 6 dB (12 in the even part), and every 3 or 1 once you are close enough
        const float y = level((float)db); if (y < top - 1.0f || y > bottom + 0.5f) return false; if (db%6 == 0 && (db >= -24 || db%12 == 0)) return true; auto room = [&](int step) {return level((float)(db - step)) - y > fs*(step == 1 ? 1.5f : 2.4f);}; return db%3 == 0 ? room(3) : room(1);};
    float ringX = 0.5f, ringY = -1.0f; mapRing(detail, ringX, ringY);
    const float lowMark = tune[18] - tune[4] > 0.0f ? juce::jlimit(0.0f, 1.0f, toneAt(tune[18] - tune[4])) : 0.0f, highMark = tune[18] + tune[5] < 1.0f ? juce::jlimit(0.0f, 1.0f, toneAt(tune[18] + tune[5])) : 1.0f, midMark = toneAt(tune[18]); const bool midIn = midMark > 0.0f && midMark < 1.0f;
    {
        juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(left, top, w, h).toNearestInt());
        paintHoldShapes(g, detail ? 1 : 0, {left, top, w, h}, u);
        g.setColour(line); for (int db = 12; db >= -90; --db) if (shows(db)) g.fillRect(left, std::floor(level((float)db)), w, 1.0f);
        if (detail && tuneOpen) { //where the swing bar lights up
            g.setColour(low.withAlpha(0.13f)); g.fillRect(left, top, X(lowMark) - left, h); g.setColour(high.withAlpha(0.13f)); g.fillRect(X(highMark), top, left + w - X(highMark), h);
            g.setColour(juce::Colours::white.withAlpha(0.8f)); for (float m : {lowMark, highMark}) g.fillRect(X(m) - 1.0f, top, 2.0f, h);
        }
        if (detail) {g.setColour(mid.withAlpha(0.45f)); g.fillRect(X(midMark) - 0.75f, top, 1.5f, h);}
        if (detail) { //where the slew reaches full scale, as faint as the dB lines: quieter sounds have to be brighter to get there
            juce::Path full; const float unit = 40.0f*std::log10(0.945433426957143f);
            for (int i = 0; i <= 64; ++i) {const float v = (float)i/64.0f; const juce::Point<float> p(X(v), level(-unit - lens.value(zoom::tone, v))); if (i == 0) full.startNewSubPath(p); else full.lineTo(p);}
            if (!tuneOpen) { //the whole area past it, in the red of the bright side (while tuning that red shows where the swing bar lights)
                juce::Path past; past.startNewSubPath(left, top);
                for (int i = 0; i <= 64; ++i) {const float v = (float)i/64.0f; past.lineTo(X(v), greater(top, lesser(level(-unit - lens.value(zoom::tone, v)), bottom + 2.0f)));}
                past.lineTo(left + w, top); past.closeSubPath(); g.setColour(high.withAlpha(0.13f)); g.fillPath(past);
            }
            g.setColour(line); g.strokePath(full, juce::PathStrokeType(1.0f));
            if (const float base = highsLimit(); base > -90.0f) { //WHERE THE HITS' HIGHS REACH: the same line, moved by the RMS of the dots on screen and by the hits of your years and genre
                const float at0 = base + highsLine(); juce::Path edge, past; past.startNewSubPath(left, top - 2.0f);
                for (int i = 0; i <= 64; ++i) {const float v = (float)i/64.0f; const juce::Point<float> p(X(v), greater(top - 2.0f, lesser(level(at0 - unit - lens.value(zoom::tone, v)), bottom + 2.0f))); past.lineTo(p); if (i == 0) edge.startNewSubPath(p); else edge.lineTo(p);}
                past.lineTo(left + w, top - 2.0f); past.closeSubPath(); if (overLit > 0.01f && !tuneOpen) {g.setColour(kYellow.withAlpha(0.13f*overLit)); g.fillPath(past);}
                g.setColour(juce::Colours::white.withAlpha(0.5f).interpolatedWith(kYellow.withAlpha(0.85f), overLit)); g.strokePath(edge, juce::PathStrokeType(greater(1.0f, u*1.2f)));
            }
        }
    }
    //what is where: dB on the left, the direction underneath
    g.setColour(kPanelDark); g.fillRect((float)s.headX, top, left - (float)s.headX, h);
    float above = -1000.0f;
    const int which = detail ? 1 : 0; hits.push_back({juce::Rectangle<float>(left, top, w, h).toNearestInt(), hitArea + which}); hits.push_back({juce::Rectangle<float>((float)s.headX, top, left - (float)s.headX, h).toNearestInt(), hitScale + 2*which + 1}); hits.push_back({juce::Rectangle<float>(left, bottom, w, (float)l.axisH).toNearestInt(), hitScale + 2*which});
    for (int db = 12; db >= -90; --db) {const float y = level((float)db); if (shows(db) && y > top + fs*0.3f && y < bottom - fs*0.3f && y - above > small*1.05f) {above = y; text((db > 0 ? "+" : "") + juce::String(db) + (db == 0 ? " dB" : ""), (float)s.headX, y, left - (float)s.headX - fs*0.4f, juce::Justification::centredRight, kSoft, small);}}
    if (detail) {
        if (lens.usual(zoom::tone) || !midIn || X(midMark) > left + fs*6.0f) text("warm", left, under, fs*4.0f, juce::Justification::centredLeft, low, fs*0.92f, true); if (midIn) text("balanced", juce::jlimit(left + fs*3.6f, left + w - fs*11.8f, X(midMark) - fs*4.0f), under, fs*8.0f, juce::Justification::centred, mid, fs*0.92f, true);
        if (tuneOpen) { //what the song so far has past the line (while tuning; the readouts have the number for what is shown, and OVER says when it is too much)
            const float from = juce::jlimit(left + fs*3.6f, left + w - fs*11.8f, X(midMark) - fs*4.0f) + fs*8.2f, room = left + w - fs*4.0f - from; const bool highsOver = this->highsOver; juce::String said = highsText(false); const auto f = font(fs*0.88f, highsOver);
            const juce::Colour ink = highsOver ? kYellow : kSoft; if (f.getStringWidthFloat(said) > room) said = highsText(true);
            if (said.isNotEmpty() && f.getStringWidthFloat(said) <= room) text(said, from, under, room - fs*0.6f, juce::Justification::centredRight, ink, fs*0.88f, highsOver);
        }
        if (lens.usual(zoom::tone) || !midIn || X(midMark) < left + w - fs*6.0f) text("bright", left + w - fs*4.4f, under, fs*4.0f, juce::Justification::centredRight, high, fs*0.92f, true);
    } else {
        paintHz(g, {left, top, w, h}, under, fs);
    }
    paintDots(g, detail ? 1 : 0, {left, top, w, h}, u);
    paintHoldNames(g, detail ? 1 : 0, {left, top, w, h}, fs);
    mapBox[detail ? 1 : 0] = juce::Rectangle<float>(left, top, w, h); if (detail && !tuneOpen) paintOver(g, {left, top, w, h}, fs, 1.0f);
    if (!detail && tuneOpen) { //THE SHAPE: the thick outline hugs the dots of the last few seconds; the band is where hits sit, from steady (inside) to wild (outside). Width = what the foundation bar reads, height = what the punch bar reads, with the marks of those two bars
        const MapShape m = mapShape();
        if (m.ok) {
            juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(left, top, w, h).toNearestInt());
            const float cx = X(pitchAt(m.x)), cy = level(m.db), across = w/lens.span(zoom::hz);
            auto oval = [&](float side, float tall) { //(dB is not even on this scale, so the lower half is a little shorter)
                const float rx = greater(side*shapeReach*across, 2.0f), up = greater(cy - level(m.db + tall*shapeReach), 2.0f), down = greater(level(m.db - tall*shapeReach) - cy, 2.0f), k2 = 0.5523f; juce::Path p;
                p.startNewSubPath(cx - rx, cy); p.cubicTo(cx - rx, cy - up*k2, cx - rx*k2, cy - up, cx, cy - up); p.cubicTo(cx + rx*k2, cy - up, cx + rx, cy - up*k2, cx + rx, cy);
                p.cubicTo(cx + rx, cy + down*k2, cx + rx*k2, cy + down, cx, cy + down); p.cubicTo(cx - rx*k2, cy + down, cx - rx, cy + down*k2, cx - rx, cy); p.closeSubPath(); return p; };
            const juce::Path inner = oval(greater(tune[9] - tune[0], 0.0f)*lab.moveRange, greater(1.0f - tune[11] - tune[3], 0.0f)*lab.dynRangeDb), outer = oval(lesser(tune[9] + tune[1], 1.0f)*lab.moveRange, lesser(1.0f - tune[11] + tune[2], 1.0f)*lab.dynRangeDb), now = oval(m.side, m.tall);
            juce::Path band = outer; band.addPath(inner); band.setUsingNonZeroWinding(false); g.setColour(juce::Colour(205, 220, 255).withAlpha(0.10f)); g.fillPath(band);
            g.setColour(juce::Colours::white.withAlpha(0.45f)); g.strokePath(inner, juce::PathStrokeType(1.2f)); g.strokePath(outer, juce::PathStrokeType(1.2f));
            g.setColour(kBack.withAlpha(0.7f)); g.strokePath(now, juce::PathStrokeType(fs*0.42f)); g.setColour(juce::Colours::white); g.strokePath(now, juce::PathStrokeType(fs*0.22f));
            const float r = fs*0.36f; g.fillEllipse(cx - r, cy - r, r*2.0f, r*2.0f);
            const auto o = outer.getBounds(), i = inner.getBounds(); const float right = left + w - fs*3.2f;
            auto word = [&](const juce::String& t, float x) {for (int q = 0; q < 8; ++q) text(t, x + (float)(q%3 - 1)*fs*0.13f, cy + (float)(q/3 - 1)*fs*0.13f, fs*4.0f, juce::Justification::centredLeft, kBack.withAlpha(0.6f), fs*0.85f, true); text(t, x, cy, fs*4.0f, juce::Justification::centredLeft, juce::Colours::white, fs*0.85f, true);}; //(readable where the outline crosses it)
            if (o.getRight() - i.getRight() > fs*3.4f) word(kLow[0], lesser(i.getRight() + fs*0.3f, right));
            word(kHigh[0], lesser(o.getRight() + fs*0.3f, right));
        }
    }
    if (detail && tuneOpen && ringY >= 0.0f) { //the average of the dots: only while tuning, as what the marks are measured against (the swing bar says the same the rest of the time)
        const float cx = X(ringX), cy = juce::jlimit(top + fs, bottom - fs, Y(ringY)), r = fs*0.85f; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(left, top, w, h).toNearestInt());
        g.setColour(kBack.withAlpha(0.35f)); g.fillEllipse(cx - r, cy - r, r*2.0f, r*2.0f);
        g.setColour(kBack); g.drawEllipse(cx - r, cy - r, r*2.0f, r*2.0f, fs*0.36f); g.setColour(juce::Colours::white); g.drawEllipse(cx - r, cy - r, r*2.0f, r*2.0f, fs*0.19f);
    }
    if (detail && tuneOpen) {
        text("lights warm", X(lowMark) - fs*7.4f, bottom - fs*0.9f, fs*7.0f, juce::Justification::centredRight, low, fs*0.85f, true); text("lights bright", X(highMark) + fs*0.4f, bottom - fs*0.9f, fs*7.0f, juce::Justification::centredLeft, high, fs*0.85f, true);
        const float ww = lesser(fs*13.0f, w - fs); text(overDb == 0.0f ? juce::String("line where the hits reach") : "line " + juce::String(std::fabs(overDb), 1).replace(".0", "") + " dB " + (overDb > 0.0f ? "above" : "below") + " the hits", left + w - ww - fs*0.4f, bottom - fs*2.5f, ww, juce::Justification::centredRight, kYellow, fs*0.85f, true); //press and drag up or down, double-click = the hits'
        hits.push_back({juce::Rectangle<float>(left + w - ww, bottom - fs*3.4f, ww, fs*1.8f).toNearestInt(), hitOver});
    }
}

//Where on foundation's scale a frequency sits, the other way round: between the same marks the scale is labelled with
float AirwindowsMeter::hzOf(float pitch)
{
    static constexpr float at[10] = {-2.0f, 29.3f, 48.8f, 69.0f, 96.0f, 122.0f, 142.5f, 159.0f, 177.0f, 191.0f}, hz[10] = {20.0f, 40.0f, 60.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f};
    int i = 0; while (i < 8 && pitch > at[i + 1]) ++i; return hz[i]*std::pow(hz[i + 1]/hz[i], (pitch - at[i])/(at[i + 1] - at[i]));
}

//Chris's line for highs, for the music on screen: the average of what each moment allows, in dB from full scale. -100 = no music yet
float AirwindowsMeter::highsLimit() const
{
    const Range r = shown(); const int n = parked() ? r.to : (int)mapLog.size(), span = parked() ? r.size() : juce::jmin(n, juce::jlimit(94, 1650, focusSpan() == 0 ? 1650 : focusSpan())); float sum = 0.0f, weight = 0.0f;
    for (int i = n - span; i < n; ++i) {const MapWin& m = mapLog[(size_t)i]; const float k = greater(m.peak[0], m.peak[1])*m.lift; if (k > 0.1f) {sum += k*m.limit; weight += k;}} return weight > 0.0f ? sum/weight : -100.0f;
}

//How much of the music since the last double-click goes past the line where the hits' highs reach, counted the way it was counted in the hits. Only what is new is looked at, unless the line moved.
void AirwindowsMeter::measureHighs()
{
    const float line = highsLine(); if (line < highsAt || line > highsAt || mapLog.empty()) {highsAt = line; highsSeen = 0; highsMusic = highsPast = 0;}
    for (size_t i = (size_t)juce::jmax((juce::int64)0, highsSeen - mapGone); i < mapLog.size(); ++i) {
        const MapWin& m = mapLog[i]; if (greater(m.peak[0], m.peak[1])*m.lift < 0.1f) continue; //(40 dB under the loudest: not music)
        ++highsMusic; if (20.0f*std::log10(greater(greater(m.slew[0], m.slew[1])*2.25f, 1.0e-9f)) >= m.limit + line) ++highsPast;
    }
    highsSeen = mapGone + (juce::int64)mapLog.size();
    highsShare = highsMusic < 235 ? -1.0f : (float)highsPast/(float)highsMusic; //(10 seconds)
    highsOver = highsShare >= 0.0f && highsShare > highs.high;
}

juce::String AirwindowsMeter::highsText(bool shorter) const
{
    auto pct = [](float v) {const float p = v*100.0f; return p < 0.05f ? juce::String("0") : p < 9.95f ? juce::String(p, 1).replace(".0", "") : juce::String(juce::roundToInt(p));};
    const float highsShare = parked() ? seen.highs : this->highsShare; if (highsShare < 0.0f || highs.hits == 0) return {};
    return shorter ? "highs " + pct(highsShare) + "%" : "highs: " + pct(highsShare) + "% past the line,  hits " + pct(highs.low) + " to " + pct(highs.high) + "%";
}

//LINKED DOTS: which 43 ms is under the mouse
void AirwindowsMeter::findHover()
{
    hoverWin = -1; hoverIn = -1; const juce::int64 n = (juce::int64)mapLog.size(); if (n == 0 || !mapView()) return;
    for (int m = 0; m < maps; ++m) if (mapBox[m].contains(hoverAt)) {
        const Range r = shown(); const juce::int64 first = n - r.to, span = juce::jmin<juce::int64>(r.size(), 20000); float best = juce::square(greater(9.0f, layout().fs*0.95f)); MapDot d;
        for (juce::int64 age = first; age < first + span; ++age) for (int ch = 0; ch < 2; ++ch) { //(newest first: of two on the same spot the newer one)
            if (!mapDot(mapLog[(size_t)(n - 1 - age)], ch, m, d) || !d.in) continue;
            const float away = hoverAt.getDistanceSquaredFrom({mapBox[m].getX() + d.x*mapBox[m].getWidth(), mapBox[m].getBottom() - d.y*mapBox[m].getHeight()}); if (away < best - 0.5f) {best = away; hoverWin = mapGone + n - 1 - age; hoverIn = m == 2 ? 3 : m == 1 ? 2 : 0;}
        }
        return;
    }
    if (cubeBox.contains(hoverAt)) {
        const Range r = shown(); const int step = juce::jmax(1, r.size()/6000); float best = juce::square(greater(9.0f, layout().fs*0.95f)), x, y, z, over;
        for (int i = r.to - 1; i >= r.from; i -= step) for (int ch = 0; ch < 2; ++ch) if (cubeDot(mapLog[(size_t)i], ch, x, y, z, over)) {const float away = hoverAt.getDistanceSquaredFrom(cam.at(x, y, z)); if (away < best - 0.5f) {best = away; hoverWin = mapGone + i; hoverIn = 4;}}
        return;
    }
    if (punchBox.contains(hoverAt)) {
        const int cols = columns(), col = juce::jlimit(0, cols - 1, (int)(hoverAt.x - punchBox.getX())), age = ((int)dataPosition - 1 - col + 2*cols)%cols; if (age < n && age < cols - 1) {hoverWin = mapGone + n - 1 - age; hoverIn = 1;}
    }
}

//The same moment on all three: a ring round its dot on both maps, a line through everything that runs in time, and what was measured
void AirwindowsMeter::paintHover(juce::Graphics& g, const Layout& l)
{
    if (hoverAt.x < 0.0f) return;
    const juce::int64 n = (juce::int64)mapLog.size(); auto age = [&] {return hoverWin < 0 ? -1 : mapGone + n - 1 - hoverWin;}; const int cols = columns(); const Range shows = shown(); auto gone = [&] {const auto i = hoverWin - mapGone; return hoverIn == 1 ? age() >= cols - 1 : i < shows.from || i >= shows.to;};
    if (hoverWin >= 0 && (age() < 0 || age() >= n || gone())) findHover(); //it has faded: whatever is under the mouse now
    if (hoverWin < 0 || age() < 0 || age() >= n) return;
    const MapWin& win = mapLog[(size_t)(n - 1 - age())]; const float fs = l.fs, u = l.u; const int loud = win.peak[1] > win.peak[0] ? 1 : 0; const juce::Colour ink(8, 9, 12); MapDot d;
    if (age() < cols - 1) {
        const float x = (float)(l.x0 + ((int)dataPosition - 1 - (int)age() + 2*cols)%cols); g.setColour(juce::Colours::white.withAlpha(0.75f)); g.fillRect(x, (float)l.balY, 1.0f, (float)l.balH);
        for (int k = 0; k < 3; ++k) {const auto& s = l.sec[k]; if (k == 1) g.fillRect(x, (float)s.barY, 1.0f, (float)(s.dataY + s.dataH - s.barY)); else if (l.wide || !s.map) g.fillRect(x, (float)s.barY, 1.0f, (float)s.barH);}
        if (!punchBox.isEmpty()) {
            const float y = punchBox.getBottom() - lesser(win.peak[loud]*200.0f*(float)pow(10.0, (double)peakTrimDb/40.0), 200.0f)/200.0f*punchBox.getHeight(), r = u*5.5f;
            g.setColour(ink); g.drawEllipse(x - r, y - r, r*2.0f, r*2.0f, u*3.6f); g.setColour(juce::Colours::white); g.drawEllipse(x - r, y - r, r*2.0f, r*2.0f, u*1.7f);
        }
    }
    for (int m = 0; m < maps; ++m) if (!mapBox[m].isEmpty()) {
        juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(mapBox[m].expanded(u*2.0f).toNearestInt()); drawMapWin(g, win, m, mapBox[m], u*5.0f, 1.0f);
        if (mapDot(win, loud, m, d) && d.in) {const float x = mapBox[m].getX() + d.x*mapBox[m].getWidth(), y = mapBox[m].getBottom() - d.y*mapBox[m].getHeight(), r = u*8.5f; g.setColour(ink); g.drawEllipse(x - r, y - r, r*2.0f, r*2.0f, u*4.2f); g.setColour(juce::Colours::white); g.drawEllipse(x - r, y - r, r*2.0f, r*2.0f, u*2.0f);}
    }
    if (float x, y, z, over; !cubeBox.isEmpty() && cubeDot(win, loud, x, y, z, over)) {
        const auto p = cam.at(x, y, z); const float r = u*8.5f, d2 = u*5.0f; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(cubeBox.toNearestInt()); g.setColour(winColour(win, loud, over)); g.fillEllipse(p.x - d2, p.y - d2, d2*2.0f, d2*2.0f);
        g.setColour(ink); g.drawEllipse(p.x - r, p.y - r, r*2.0f, r*2.0f, u*4.2f); g.setColour(juce::Colours::white); g.drawEllipse(p.x - r, p.y - r, r*2.0f, r*2.0f, u*2.0f);
    }
    //what it says
    auto num = [](float v, int places) {const juce::String t(v, places); return t == "-0.0" || t == "-0" ? juce::String("0") : t;}; struct Line {juce::Colour dot; juce::String name, value;}; std::vector<Line> lines;
    if (win.sec >= 0.0f) lines.push_back({juce::Colours::white, "time", juce::String((int)win.sec/60) + ":" + juce::String((int)win.sec%60).paddedLeft('0', 2) + "." + juce::String((int)(win.sec*10.0f)%10)});
    if (mapDot(win, loud, false, d)) {const float hz = hzOf(d.pitch); lines.push_back({kSection[0], names[0], d.pitch <= pitchLow ? juce::String("under 20 Hz") : hz < 1000.0f ? juce::String(juce::roundToInt(hz)) + " Hz" : juce::String(hz/1000.0f, 1) + " kHz"});}
    lines.push_back({kSection[1], "level", num(40.0f*std::log10(greater(win.peak[loud], 1.0e-3f)), 1) + " dB"});
    if (mapDot(win, loud, true, d)) {
        const float tone = d.over - 40.0f*std::log10(greater(win.peak[loud], 1.0e-3f)) - 40.0f*std::log10(0.945433426957143f); const int whole = juce::roundToInt(std::fabs(tone)); //(against a blue dot of the same level)
        lines.push_back({kSection[2], "tone", whole == 0 ? juce::String("balanced") : juce::String(whole) + (tone > 0.0f ? " dB brighter" : " dB warmer")});
        if (d.over > 0.0f) {const float most = win.limit + highsLine(); lines.push_back({d.over >= most && highsNow() ? kYellow : juce::Colour(255, 51, 43), "highs", d.over >= most ? num(d.over - most, 1) + " dB past the line" : num(most - d.over, 1) + " dB under it"});}
    }
    const float row = fs*1.35f, wide = fs*14.9f, tall = row*(float)lines.size() + fs*0.7f; float x = hoverAt.x + fs*1.4f, y = hoverAt.y - tall - fs*0.8f; if (x + wide > (float)l.x1) x = hoverAt.x - wide - fs*1.4f; if (y < 2.0f) y = hoverAt.y + fs*1.4f;
    const juce::Rectangle<float> box(juce::jmax(2.0f, x), juce::jlimit(2.0f, juce::jmax(2.0f, (float)displayHeight - tall - 2.0f), y), wide, tall);
    g.setColour(ink.withAlpha(0.93f)); g.fillRoundedRectangle(box, 4.0f); g.setColour(kEdge.withAlpha(0.7f)); g.drawRoundedRectangle(box.reduced(0.5f), 4.0f, 1.0f); float ty = box.getY() + fs*0.35f;
    for (const Line& q : lines) {
        const float r = fs*0.24f; g.setColour(q.dot); g.fillEllipse(box.getX() + fs*0.5f, ty + row*0.5f - r, r*2.0f, r*2.0f); g.setFont(font(fs*0.9f)); g.setColour(kSoft); g.drawText(q.name, juce::Rectangle<float>(box.getX() + fs*1.3f, ty, fs*5.4f, row), juce::Justification::centredLeft, false);
        g.setFont(font(fs*0.9f, true)); g.setColour(juce::Colours::white); g.drawText(q.value, juce::Rectangle<float>(box.getX() + fs*6.3f, ty, wide - fs*6.6f, row), juce::Justification::centredLeft, false); ty += row;
    }
}

//THE TINY WINDOW: just the grade in large type, over the dots
void AirwindowsMeter::paintSmall(juce::Graphics& g)
{
    const float vS = displayHeight/600.0f; const int cols = columns(), pos = (int)dataPosition;
    juce::ColourGradient back = juce::ColourGradient::vertical(juce::Colours::white, 0.0f, backdropColour, 600.0f*vS);
    back.addColour(juce::jlimit(0.0, 1.0, (double)gradientMin), backdropColour.interpolatedWith(juce::Colours::white, juce::jlimit(0.0f, 1.0f, (float)gradientMin))); //whiter when everything is in balance
    g.setFillType(back); g.fillAll();
    for (int c = 0; c < cols; ++c) {
        const ColumnView v = viewColumn((unsigned long)c, 1.0f, 1.0f); const float x = (float)c;
        g.setColour(juce::Colours::black);
        for (int k = 0; k < 3; ++k) if (v.hasLine[k]) g.fillRect(x, (200.0f*(float)k + v.lineY[k])*vS, 1.0f, v.lineBody[k]*vS);
        for (int ch = 0; ch < 2; ++ch) {
            if (v.clip[ch]) {g.setColour(juce::Colours::red); g.fillRect(x, 200.0f*vS, 1.9f, 6.0f*vS);}
            const float slew = v.slewM[ch], peak = v.peakM[ch];
            g.setColour(v.dot[ch] > 1.0f ? juce::Colour::fromFloatRGBA(lesser(greater(slew - peak*0.945433426957143f, 0.0f)*0.029f, 1.0f), lesser(greater(peak*0.945433426957143f - slew, 0.0f)*0.012f, 1.0f), 1.0f, 1.0f)
                        : (slew > peak ? juce::Colour::fromFloatRGBA(lesser((64.0f + slew)/128.0f, 1.0f), 0.0f, 0.0f, 1.0f) : juce::Colour::fromFloatRGBA(0.0f, greater((160.0f - peak)/160.0f, 0.0f), 0.0f, 1.0f)));
            g.fillRect(x, (200.0f + v.peakY[ch])*vS, v.peakSize[ch] + 0.618f, (v.peakSize[ch] + 0.618f)*vS);
            g.fillRect(x, (600.0f - lesser(v.slewUp[ch], 198.0f))*vS, v.slewSize[ch] + 0.618f, v.slewSize[ch]*vS);
            if (v.bassSize[ch] > 0.0f) g.fillRect(x, lesser(v.bassY[ch], 199.0f - v.bassSize[ch])*vS, v.bassSize[ch], v.bassSize[ch]*vS);
        }
        g.setColour(juce::Colour::fromFloatRGBA(backR[(size_t)c], backG[(size_t)c], backB[(size_t)c], 1.0f)); g.fillRect(x, 0.0f, 1.5f, 19.5f*vS);
    }
    g.setColour(juce::Colours::darkgrey); for (float y : {20.0f, 200.0f, 400.0f}) g.fillRect(0, (int)(y*vS), getWidth(), 1);
    g.setColour(juce::Colours::grey); g.fillRect(pos, 0, 1, getHeight());
    const juce::String score = hitMode == 1 ? (hitShown() > 0.0f ? juce::String((int)hitShown()) : juce::String("-")) : bonusScore + (gradeTuned ? "*" : "");
    g.setFont(font((float)(std::sqrt(vS*64.0f)*1.618f)*11.0f));
    g.setColour(juce::Colours::white.withAlpha(0.6f)); g.drawText(score, 1, 1, displayWidth + 1, displayHeight + 1, juce::Justification::centred, false);
    g.setColour(juce::Colours::black); g.drawText(score, 0, 0, displayWidth, displayHeight, juce::Justification::centred, false);
}

//THE MOUSE. A header or colour bar folds its section, the balance bar folds or opens all three, the scale of punch or detail zooms (drag; double-click = off), the time scale
//switches between bars and seconds. A click on a small picture gives it the big place, a drag on a flat one draws a box to zoom to, a double-click on a big one puts its view back. Nothing but the buttons pauses or clears.
void AirwindowsMeter::mouseDown(const juce::MouseEvent& event)
{
    tuneDragging = -1; trimDragging = 0; pressSwap = boxMap = scaleMap = -1; boxed = false;
    const int id = hitAt(event.getPosition()); const bool twice = event.getNumberOfClicks() > 1;
    if (id >= hitFold && id < hitFold + 3) {(mapView() ? mapFolded : folded) ^= 1 << (id - hitFold); repaint(); return;}
    if (id == hitCross) {mapFolded ^= 8; repaint(); return;}
    if (id == hitFoldAll) {int& f = mapView() ? mapFolded : folded; f = (f & 7) == 7 ? f & 8 : f | 7; repaint(); return;}
    if (id >= hitFocusLeft && id <= hitFocus) {if (twice) {backToLive(); return;} focusGrab = id == hitFocusLeft ? 1 : id == hitFocusRight ? 2 : 3; focusFrom = event.position.x; focusWas = shown(); return;}
    if (id == hitLive) {backToLive(); return;}
    if (id == hitPunch) {if (twice) {backToLive(); return;} focusGrab = 4; focusFrom = event.position.x; focusWas = {}; pressStill = true; return;} //a drag marks a part
    if (id == hitTurn) { //a drag turns; a click on the small cube gives it the big place back, a double-click on the big one turns it to the corner view
        const bool small = look.main != 0; if (twice) {if (!small) {turning = true; move();} return;}
        turning = false; focusGrab = 5; turnFrom[0] = look.yaw; turnFrom[1] = look.pitch; focusFrom = event.position.x; pressStill = true; pressSwap = small ? 0 : -1; return;
    }
    if (id >= hitArea && id < hitArea + maps) {
        const int m = id - hitArea; const bool small = cubeView() && look.main != m + 1; if (twice) {if (!small) fullView(); return;} //(the second click of a double one on a small picture does nothing: the first has already swapped it)
        boxMap = m; boxFrom = boxTo = event.position; pressSwap = small ? m + 1 : -1; return;
    }
    if (id >= hitScale && id < hitScale + 2*maps) { //a scale: its middle slides it, its first or last quarter moves that end. What you take hold of stays under the mouse
        const int m = (id - hitScale)/2, a = axisOf(m, (id - hitScale)%2 == 1); if (twice) {const zoom::View u; setZoom(a, u.lo[a], u.hi[a], false); return;} if (mapBox[m].isEmpty()) return;
        scaleMap = m; scaleAxis = a; scaleUp = (id - hitScale)%2 == 1; lens = zoomGoal(); scaleWas = lens; scaleFrom = alongScale(event.position); scaleHeld = lens.value(a, scaleFrom); scaleEnd = scaleFrom < 0.25f ? -1 : scaleFrom > 0.75f ? 1 : 0; return;
    }
    if (id == hitStraight) {turning = true; move(); return;}
    if (id == hitZoom) {zoomSaved.on = !zoomSaved.on; move(); return;}
    if (id == hitPlay || id == hitPause || id == hitAuto) {transport = id == hitPlay ? 1 : id == hitPause ? 2 : 0; if (onTransport) onTransport(transport); repaint(); return;}
    if (id == hitClear) {startAgain(); repaint(); return;}
    if (id == hitView) {
        juce::PopupMenu m; static const char* const name[viewModes] = {"timeline", "map", "wide map", "3 maps", "cube"}; for (int i = viewModes; i-- > 0;) m.addItem(i + 1, name[i], true, viewMode == i); const juce::Component::SafePointer<AirwindowsMeter> sp(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(), [sp](int r) {if (sp != nullptr && r > 0) {sp->viewMode = r - 1; sp->repaint();}}); return;
    }
    if (id == hitCloud || id == hitRed) {look.show ^= id == hitCloud ? 4 : 2; repaint(); return;}
    if (id >= hitName && id < hitName + SectionNames::count) { //a name: a double-click or the right button changes it, a single click does what the rest of its header does (a moment later, so the second click still finds the name there)
        const int which = id - hitName; if (twice || event.mods.isPopupMenu()) {nameClick = -1; if (onName) onName(which); return;}
        nameClick = which; const juce::Component::SafePointer<AirwindowsMeter> sp(this); juce::Timer::callAfterDelay(juce::MouseEvent::getDoubleClickTimeout(), [sp, which] {if (sp != nullptr && sp->nameClick == which) {sp->nameClick = -1; sp->nameAction(which);}}); return;
    }
    if (id == hitSlider) { //take hold of it anywhere: the knob comes to the mouse
        if (twice) {trail = trailUsual; look.len = 0; repaint(); return;}
        trimDragging = 7; sliderFrom = event.position.x; sliderAt = timeAt(); if (std::fabs(event.position.x - (sliderBox.getX() + sliderAt*sliderBox.getWidth())) > layout().fs*0.8f) {sliderAt = juce::jlimit(0.0f, 1.0f, (event.position.x - sliderBox.getX())/juce::jmax(1.0f, sliderBox.getWidth())); setTimeAt(sliderAt);} return;
    }
    if (id >= hitSwap && id < hitSwap + 5) {if (twice) return; const int which = id - hitSwap; look.main = look.main == which ? 0 : which; repaint(); return;}
    if (id >= hitTimeline && id <= hitCubeView) {viewMode = id - hitTimeline; repaint(); return;}
    if (id >= hitHold && id < hitHold + holdMost) {
        const int i = id - hitHold; Hold& h = holds[(size_t)i];
        if (h.used()) {if (event.mods.isPopupMenu()) {if (onHoldMenu) onHoldMenu(i);} else {h.shown = !h.shown; writeHolds();}}
        else if (canHold()) {takeHold(i); if (onHoldName && h.used()) onHoldName(i);} else {holdRefused = i; holdRefusedAt = juce::Time::getMillisecondCounter();}
        repaint(); return;
    }
    if (id == hitHoldClear) {if (onHoldClear) onHoldClear(); return;}
    if (id == hitTrail) {if (twice) {trail = trailUsual; look.len = 0; repaint();} else {trimDragging = 4; trimDragStart = (float)trail;} return;}
    if (id == hitOver) {if (twice) {overDb = 0.0f; measureHighs(); repaint();} else {trimDragging = 3; trimDragStart = overDb;} return;}
    if (id == hitTrimPeak || id == hitTrimSlew) {
        float& trim = id == hitTrimPeak ? peakTrimDb : slewTrimDb;
        if (twice) {trim = 0.0f; repaint();} else {trimDragging = id == hitTrimPeak ? 1 : 2; trimDragStart = trim;}
        return;
    }
    if (id == hitTime) {
        const bool bars = timeMode != 2 && timeBar[(size_t)((dataPosition + (unsigned long)columns() - 1) % (unsigned long)columns())] >= 0.0;
        timeMode = bars ? 2 : 1; repaint(); return;
    }
    if (id == hitTune) {tuneOpen = !tuneOpen; repaint(); return;}
    if (id == hitGradeKind) {hitMode = hitMode == 1 ? 0 : 1; trendCount = 0; gradeDir = 0; gradeMove = 0.0f; repaint(); return;}
    if (id == hitGenre) {if (onGenre) onGenre(); return;}
    if (id == hitYears) {if (onYears) onYears(); return;}
    if (id == hitHintLab) {switchHintLab(); repaint(); return;}
    if (id == hitGradeLab) {gradeLabDisabled = !gradeLabDisabled; repaint(); return;} //(the editor picks it up)
    if (id == hitSave) {if (onSaveDefault) onSaveDefault(); savedAtMs = juce::Time::getMillisecondCounter(); repaint(); return;}
    if (id == hitFactory) {for (int i = 0; i < kTuneCount; ++i) tune[i] = lab.fromFile && lab.hasTune[i] ? lab.tuneVal[i] : factory[i]; repaint(); return;} //hintLAB's settings while it is in use, else the factory ones (the swing bars' come from the hits)
    if (id == 12 || id == 17) {tune[id] = tune[id] > 0.5f ? 0.0f : 1.0f; repaint(); return;}
    if (id >= 0 && id < kTuneCount) {
        if (twice) {tune[id] = tuneUser[id]; repaint();} else {tuneDragging = id; tuneDragStart = tune[id];}
        return;
    }
}

void AirwindowsMeter::nameAction(int which) //(what a single click on a name does)
{
    if (which == 4) {if (look.main != 0) look.main = 0;}
    else if (cubeView() && which != 1) {const int slot = which == 0 ? 1 : which; look.main = look.main == slot ? 0 : slot;}
    else if (which == 3) mapFolded ^= 8; else (mapView() ? mapFolded : folded) ^= 1 << which;
    repaint();
}

void AirwindowsMeter::mouseDrag(const juce::MouseEvent& event)
{
    const float up = -(float)event.getDistanceFromDragStartY();
    if (focusGrab == 5) {
        if (event.getDistanceFromDragStart() > 3) pressStill = false; if (pressStill) return;
        auto turn = [](float v) {return v < 5.0f ? 0.0f : v > 85.0f ? 90.0f : v;}; //only between the three sides that face you, and it stops on each of them: right = foundation, left = tone, down = Hz v tone from above. The near corner follows the mouse
        look.yaw = turn(turnFrom[0] - (float)event.getDistanceFromDragStartX()*0.35f); look.pitch = turn(turnFrom[1] + (float)event.getDistanceFromDragStartY()*0.35f); repaint(); return;
    }
    if (focusGrab > 0) {focusDrag(event.position.x); return;}
    if (boxMap >= 0) {const auto& b = mapBox[boxMap]; boxTo = {juce::jlimit(b.getX(), b.getRight(), event.position.x), juce::jlimit(b.getY(), b.getBottom(), event.position.y)}; boxed = std::fabs(boxTo.x - boxFrom.x) > 8.0f && std::fabs(boxTo.y - boxFrom.y) > 8.0f; if (event.getDistanceFromDragStart() > 8) pressSwap = -1; repaint(); return;}
    if (scaleMap >= 0) {
        const float u = juce::jlimit(0.03f, 0.97f, alongScale(event.position)), lo = scaleWas.lo[scaleAxis], hi = scaleWas.hi[scaleAxis], least = zoom::View::least[scaleAxis];
        if (scaleEnd == 0) {const float by = (u - scaleFrom)*(hi - lo); setZoom(scaleAxis, lo - by, hi - by, true);}
        else if (scaleEnd > 0) setZoom(scaleAxis, lo, juce::jlimit(lo + least, juce::jmax(lo + least, zoom::View::high[scaleAxis]), lo + (scaleHeld - lo)/u), true);
        else setZoom(scaleAxis, juce::jlimit(juce::jmin(hi - least, zoom::View::low[scaleAxis]), hi - least, (scaleHeld - u*hi)/(1.0f - u)), hi, true);
        return;
    }
    if (tuneDragging >= 0) {
        const float v = juce::jlimit(tuneDragging >= 6 && tuneDragging <= 8 ? 0.0f : 0.02f, 0.98f, std::round((tuneDragStart + up*0.004f)*100.0f)/100.0f);
        if (v != tune[tuneDragging]) {tune[tuneDragging] = v; repaint();}
    } else if (trimDragging == 7) { //(Shift: a sixth of the way)
        sliderAt = juce::jlimit(0.0f, 1.0f, sliderAt + (event.position.x - sliderFrom)/juce::jmax(1.0f, sliderBox.getWidth())*(event.mods.isShiftDown() ? 1.0f/6.0f : 1.0f)); sliderFrom = event.position.x; setTimeAt(sliderAt);
    } else if (trimDragging == 3) {
        const float v = juce::jlimit(-6.0f, 12.0f, std::round((trimDragStart + up*0.06f)*2.0f)/2.0f); if (v != overDb) {overDb = v; measureHighs(); repaint();}
    } else if (trimDragging == 4) {
        const int v = juce::jlimit(0, trailSteps - 1, juce::roundToInt(trimDragStart + up/18.0f)); if (v != trail || look.len != 0) {trail = v; look.len = 0; repaint();}
    } else if (trimDragging != 0) {
        float& trim = trimDragging == 1 ? peakTrimDb : slewTrimDb;
        const float v = juce::jlimit(-24.0f, 0.0f, std::round((trimDragStart + up*0.12f)*10.0f)/10.0f); //drag down to pull the picture down and see above the ceiling
        if (v != trim) {trim = v; repaint();}
    }
}

void AirwindowsMeter::mouseUp(const juce::MouseEvent&)
{
    if (boxMap >= 0 && boxed) { //the box becomes the picture
        const auto& b = mapBox[boxMap]; auto across = [&](float x) {return lens.value(axisOf(boxMap, false), (x - b.getX())/juce::jmax(1.0f, b.getWidth()));}; auto up = [&](float y) {return lens.value(axisOf(boxMap, true), (b.getBottom() - y)/juce::jmax(1.0f, b.getHeight()));};
        const float x1 = across(boxFrom.x), x2 = across(boxTo.x), y1 = up(boxFrom.y), y2 = up(boxTo.y); setZoom(axisOf(boxMap, false), x1, x2, false); setZoom(axisOf(boxMap, true), y1, y2, false);
    } else if (pressSwap >= 0 && (focusGrab != 5 || pressStill)) look.main = pressSwap;
    if (boxMap >= 0 || pressSwap >= 0) repaint();
    pressStill = boxed = false; pressSwap = boxMap = scaleMap = -1; focusGrab = 0; trimDragging = 0; tuneDragging = -1;
}

//THE ZOOM
float AirwindowsMeter::alongScale(juce::Point<float> p) const {const auto& b = mapBox[scaleMap]; return scaleUp ? (b.getBottom() - p.y)/juce::jmax(1.0f, b.getHeight()) : (p.x - b.getX())/juce::jmax(1.0f, b.getWidth());}

void AirwindowsMeter::setZoom(int axis, float lo, float hi, bool now)
{
    zoom::View v = zoomGoal(); v.set(axis, lo, hi); zoomSaved.view = v; zoomSaved.on = !v.usual(); if (now) {lens.lo[axis] = v.lo[axis]; lens.hi[axis] = v.hi[axis];} hoverWin = -1; move();
}

void AirwindowsMeter::zoomBy(int axis, float at, float by) //what is at that place stays there
{
    const zoom::View g = zoomGoal(); const float v = lens.value(axis, at), w = juce::jlimit(zoom::View::least[axis], zoom::View::high[axis] - zoom::View::low[axis], g.span(axis)*by), lo = v - juce::jlimit(0.0f, 1.0f, g.place(axis, v))*w; setZoom(axis, lo, lo + w, false);
}

//The wheel: over a flat picture both its scales round the mouse, over a scale that one, over the cube all three round the middle of its dots. Sideways it slides along the bottom scale, and over punch it takes the window through the music
void AirwindowsMeter::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    const int id = hitAt(event.getPosition()); const float by = std::exp(-juce::jlimit(-0.6f, 0.6f, wheel.deltaY)*1.15f), side = -juce::jlimit(-1.0f, 1.0f, wheel.deltaX); const bool up = std::fabs(wheel.deltaY) > 0.0f, across = std::fabs(wheel.deltaX) > 0.0f;
    if (id == hitPunch || (id >= hitFocusLeft && id <= hitLive)) {
        if (!across || !cubeView() || mapLog.empty()) return; wheelLeft += side*juce::jmax(20.0f, (float)shown().size())*0.45f; const int step = (int)wheelLeft; if (step == 0) return; wheelLeft -= (float)step; focusWas = shown(); focusGrab = 3; focusFrom = 0.0f; focusDrag((float)step); focusGrab = 0; return;
    }
    for (int m = 0; m < maps; ++m) if (!mapBox[m].isEmpty()) {
        const auto& b = mapBox[m]; const float x = juce::jlimit(0.0f, 1.0f, (event.position.x - b.getX())/b.getWidth()), y = juce::jlimit(0.0f, 1.0f, (b.getBottom() - event.position.y)/b.getHeight()); const int a = axisOf(m, false), c = axisOf(m, true);
        if (id == hitArea + m || id == hitScale + 2*m) {if (up) zoomBy(a, x, by); if (across) {const zoom::View g = zoomGoal(); const float d = side*0.35f*g.span(a); setZoom(a, g.lo[a] + d, g.hi[a] + d, false);}}
        if ((id == hitArea + m || id == hitScale + 2*m + 1) && up) zoomBy(c, y, by);
    }
    if (id == hitTurn && up && cubeBox.contains(event.position)) {
        const Range r = shown(); double sum[zoom::axes] = {}; int n = 0; MapDot f, d; for (int i = r.from, step = juce::jmax(1, r.size()/2000); i < r.to; i += step) for (int ch = 0; ch < 2; ++ch) {const MapWin& w = mapLog[(size_t)i]; if (!w.dot[ch] || !mapDot(w, ch, 0, f) || !mapDot(w, ch, 1, d)) continue; sum[0] += f.pitch; sum[1] += zoom::heightOf(f.tall); sum[2] += d.tone; ++n;}
        for (int a = 0; a < zoom::axes; ++a) zoomBy(a, n > 0 ? juce::jlimit(0.0f, 1.0f, lens.place(a, (float)(sum[a]/n))) : 0.5f, by);
    }
}

//Everything that glides: the zoom, and the cube on its way back to the corner view. Sixty times a second, only while something moves
void AirwindowsMeter::moving()
{
    const double now = juce::Time::getMillisecondCounterHiRes(); const float k = 1.0f - std::exp(-(float)juce::jlimit(1.0, 100.0, now - mover.last)/65.0f); mover.last = now; const zoom::View goal = zoomGoal(); bool still = true;
    for (int a = 0; a < zoom::axes; ++a) for (float* v : {&lens.lo[a], &lens.hi[a]}) {const float to = v == &lens.lo[a] ? goal.lo[a] : goal.hi[a]; if (std::fabs(to - *v) < 0.0015f*goal.span(a)) *v = to; else {*v += (to - *v)*k; still = false;}}
    if (turning) {const CubeLook c; look.yaw += (c.yaw - look.yaw)*k; look.pitch += (c.pitch - look.pitch)*k; if (std::fabs(c.yaw - look.yaw) + std::fabs(c.pitch - look.pitch) < 0.3f) {look.yaw = c.yaw; look.pitch = c.pitch; turning = false;} else still = false;}
    if (still) mover.stopTimer(); repaint();
}

void AirwindowsMeter::mouseExit(const juce::MouseEvent&) {if (hoverAt.x >= 0.0f) {hoverAt = {-1.0f, -1.0f}; hoverWin = -1; hoverIn = -1; repaint();}}

void AirwindowsMeter::mouseMove(const juce::MouseEvent& event)
{
    { //(only when it changes something: the picture is drawn again anyway while music plays)
        const auto was = hoverWin; hoverAt = event.position; findHover(); if (hoverWin != was || hoverWin >= 0) repaint();
    }
    const int id = hitAt(event.getPosition());
    const bool sideways = id >= hitScale && id < hitScale + 2*maps && (id - hitScale)%2 == 0, drags = (id >= hitScale && id < hitScale + 2*maps && !sideways) || id == hitOver || id == hitTrail || id == hitTrimPeak || id == hitTrimSlew || (id >= 0 && id < kTuneCount && id != 12 && id != 17);
    setMouseCursor(id >= hitArea && id < hitArea + maps ? (cubeView() && look.main != id - hitArea + 1 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::CrosshairCursor) : sideways || id == hitFocusLeft || id == hitFocusRight || id == hitSlider ? juce::MouseCursor::LeftRightResizeCursor : id == hitTurn || id == hitFocus ? juce::MouseCursor::DraggingHandCursor : id == hitPunch ? juce::MouseCursor::NormalCursor : drags ? juce::MouseCursor::UpDownResizeCursor : (id >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor));
}

#include "CubeView.inc"
