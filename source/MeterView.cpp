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
const juce::Colour kBarDark(20, 24, 31), kGlow[3] = {juce::Colour(70, 205, 100), juce::Colour(80, 140, 255), juce::Colour(240, 85, 75)}, kTrace[3] = {juce::Colour(160, 230, 175), juce::Colour(150, 188, 255), juce::Colour(255, 160, 150)};
const char* const kName[3] = {"foundation", "punch", "detail"};
const char* const kLow[3] = {"static", "dynamic", "dull"};
const char* const kHigh[3] = {"busy", "squashed", "bright"};
const int kTune[3][3] = {{0, 9, 1}, {2, 11, 3}, {4, 18, 5}}; //low distance, balance point, high distance

float lesser(double a, double b) {return (float)(a < b ? a : b);}
float greater(double a, double b) {return (float)(a > b ? a : b);}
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
    l.any = (folded & 7) != 7;
    l.x0 = 2 + (int)std::round(l.fs*8.0f);
    l.x1 = displayWidth - 2 - (int)std::round(l.fs*5.4f);
    if (l.x1 < l.x0 + 40) l.x1 = l.x0 + 40;
    l.footH = tuneOpen ? px(22) : 0; l.footY = displayHeight - 2 - l.footH;
    l.rulerH = px(24); l.rulerY = l.footY - l.rulerH;
    const int gap = juce::jmax(3, px(5)), rail = swing ? px(34) : 0, tuneRow = tuneOpen ? px(18) : 0;
    const int thin = px(swing ? 16.0f : 22.0f), wide = px(30), top = 2, room = l.rulerY - top;
    l.balY = top;
    int open = 0; for (int k = 0; k < 3; ++k) if (!(folded & (1 << k))) ++open;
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
        s.open = !(folded & (1 << k));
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
    hits.clear();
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

    //THE BALANCE BAR: the three scores mixed into one colour, with a line for how well balanced each moment was (up = better), zoomed to its recent range. Chris's own marks sit faintly behind.
    auto blank = [&](int c) {return timeSec[(size_t)c] < 0.0;}; //nothing has been measured there yet
    for (int c = 0; c < cols; ++c) {
        if (blank(c)) continue;
        g.setColour(juce::Colour::fromFloatRGBA(backR[(size_t)c], backG[(size_t)c], backB[(size_t)c], 1.0f)); g.fillRect(x0 + c, l.balY, 1, l.balH);
        if (backK[(size_t)c] > 0.004f) {
            const float row = (float)l.balH/20.0f; g.setColour(juce::Colours::black.withAlpha(0.18f*lesser(backK[(size_t)c], 1.0f)));
            g.fillRect((float)(x0 + c), (float)l.balY + juce::jlimit(0.0f, 18.0f, backP[(size_t)c] - backK[(size_t)c])*row, 1.0f, (1.0f + backK[(size_t)c])*row);
        }
    }
    {
        std::vector<float> trace((size_t)cols, NAN), seen;
        for (int c = 0; c < cols; ++c) if (!blank(c) && dataBalance[(size_t)c] >= 0.0f) {trace[(size_t)c] = -dataBalance[(size_t)c]; seen.push_back(trace[(size_t)c]);}
        easeRange(0, seen, 0.06f, 14);
        drawTrace(0, trace, l.balY, l.balH, traceThick, juce::Colour(16, 18, 24));
        g.setColour(kPanel); g.fillRect(2, l.balY, x0 - 2, l.balH);
        const float cy = (float)l.balY + (float)l.balH*0.5f;
        triangle(fs*0.45f + 2.0f, cy, l.any);
        text("balance", fs*1.7f, cy - fs, (float)x0 - fs*1.7f, fs*2.0f, juce::Justification::centredLeft, kText, fs, true);
        hit(2, l.balY, x1 - 2, l.balH, hitFoldAll);
    }

    auto dotColour = [](float slew, float peak, float dot) -> juce::Colour { //blue = balanced (purple: leaning bright, teal: leaning dark), red = brighter, green = darker
        const float over = lesser(greater(slew - peak*0.945433426957143f, 0.0f)*0.029f, 1.0f), under = lesser(greater(peak*0.945433426957143f - slew, 0.0f)*0.012f, 1.0f);
        if (dot > 1.0f) return juce::Colour::fromFloatRGBA(0.28f + 0.72f*over, 0.58f + 0.42f*under, 1.0f, 1.0f);
        if (slew > peak) return juce::Colour::fromFloatRGBA(0.80f + 0.20f*lesser((64.0f + slew)/128.0f, 1.0f), 0.16f, 0.15f, 1.0f);
        const float quiet = greater((160.0f - peak)/160.0f, 0.0f);
        return juce::Colour::fromFloatRGBA(0.20f + 0.16f*quiet, 0.94f - 0.22f*quiet, 0.36f + 0.20f*quiet, 1.0f);
    };

    std::vector<ColumnView> view; view.reserve((size_t)cols);
    for (int c = 0; c < cols; ++c) view.push_back(viewColumn((unsigned long)c, peakScale, slewScale));
    auto num = [](float v) {const juce::String t(v, 2); return t.startsWith("0.") ? t.substring(1) : t;};

    for (int k = 0; k < 3; ++k) {
        const auto& s = l.sec[k];
        const int bottom = s.dataY + s.dataH;
        //THE SWING BAR: left = do more of it, right = ease off, middle = balanced. Past either mark the strip lights up in the section's colour and the word goes bold.
        const float lit = hintsHidden() ? 0.0f : juce::jlimit(0.0f, 1.0f, hintOpacity[k]);
        if (s.railH > 0) {
            g.setColour(kRail.interpolatedWith(kSection[k].interpolatedWith(kBack, 0.45f), lit)); g.fillRect(x0, s.railY, w, s.railH + s.tuneH);
            const float mid = (float)x0 + (float)w*0.5f, half = lesser(230.0f*u, (float)w*0.23f), cy = (float)s.railY + (float)s.railH*0.5f;
            const float value = juce::jlimit(-0.5f, 0.5f, hintUpperAvg[k] - tune[kTune[k][1]]);
            g.setColour(kEdge.interpolatedWith(juce::Colours::white, lit*0.6f)); g.fillRect(mid - half, cy - 1.0f, half*2.0f, 2.0f);
            g.setColour(juce::Colour(215, 220, 230)); g.fillRect(mid - 1.0f, cy - 6.0f*u, 2.0f, 12.0f*u);
            if (tuneOpen) for (int side = 0; side < 2; ++side) { //where the strip lights up
                const float t = lesser(tune[kTune[k][side*2]]*2.0f, 1.0f); g.setColour(kYellow.withAlpha(0.8f)); g.fillRect(mid + (side ? t : -t)*half - 1.0f, cy - 5.0f*u, 2.0f, 10.0f*u);
            }
            for (int side = 0; side < 2; ++side) {
                const bool out = lit > 0.35f && hintSide[k] == (side ? 1 : -1); const float ww = fs*7.0f, gap = fs;
                text(side ? kHigh[k] : kLow[k], side ? mid + half + gap : mid - half - gap - ww, cy - fs, ww, fs*2.0f, side ? juce::Justification::centredLeft : juce::Justification::centredRight,
                     out ? juce::Colours::white : kSoft, fs*1.05f, out);
            }
            const float r = 8.0f*lesser(u, 1.2f); g.setColour(juce::Colours::white); g.fillEllipse(mid + value*2.0f*half - r, cy - r, r*2.0f, r*2.0f);
            hit(x0, s.railY, w, s.railH + s.tuneH, hitFold + k);
            if (tuneOpen) { //the settings, under their marks: press and drag up or down, double-click for your default
                const float third = half*2.0f/3.0f, ty = (float)s.tuneY - 2.0f*u, th = (float)s.tuneH;
                const juce::String words[3] = {juce::String(kLow[k]) + " -" + num(tune[kTune[k][0]]), "balance " + num(tune[kTune[k][1]]) + " [" + num(hintUpperAvg[k]) + "]", juce::String(kHigh[k]) + " +" + num(tune[kTune[k][2]])};
                for (int i = 0; i < 3; ++i) {
                    text(words[i], mid - half + third*(float)i, ty, third, th, i == 0 ? juce::Justification::centredLeft : (i == 1 ? juce::Justification::centred : juce::Justification::centredRight), kText, fs*0.88f);
                    hit((int)(mid - half + third*(float)i), s.railY, (int)third, s.railH + s.tuneH, kTune[k][i]);
                }
                struct Extra {int id; juce::String t;}; std::vector<Extra> extra;
                if (k == 0) extra = {{8, "speed " + num(tune[8])}};
                if (k == 2) extra = {{12, juce::String(tune[12] > 0.5f ? "[x]" : "[ ]") + " grade"}, {7, "gate " + num(tune[7])}, {6, "decay " + num(tune[6])}};
                if (k == 2 && tune[12] < 0.5f) extra.resize(1); //the gate and decay only do something to the grade
                const float room = (float)x1 - (mid + half) - fs*0.6f, each = lesser(room/3.0f, fs*6.6f);
                for (size_t i = 0; i < extra.size(); ++i) {
                    const float ex = (float)x1 - fs*0.4f - each*(float)(extra.size() - i);
                    text(extra[i].t, ex, ty, each - 3.0f, th, juce::Justification::centredRight, kText, fs*0.88f); hit((int)ex, s.tuneY, (int)each, s.tuneH, extra[i].id);
                }
            }
        }
        //THE COLOUR BAR, as in the Analyser: it lights up in the section's own colour while the section is ahead of the other two, and stays dark otherwise
        for (int c = 0; c < cols; ++c) {
            if (blank(c)) continue;
            g.setColour(kBarDark.interpolatedWith(kGlow[k], lesser(greater(barDev[k][(size_t)c], 0.0f)*2.0f, 0.9f)*0.78f)); g.fillRect(x0 + c, s.barY, 1, s.barH);
        }
        if (!s.open && k != 1) { //folded: the history of the swing bar itself, on the bar's own scale. Middle = balanced, the faint lines = where the strip lights up
            const float pad = 3.0f, mid = (float)s.barY + (float)s.barH*0.5f, half = (float)s.barH*0.5f - pad;
            auto Y = [&](float off) {return mid - juce::jlimit(-0.5f, 0.5f, off)*2.0f*half;};
            g.setColour(juce::Colours::white.withAlpha(0.20f)); g.fillRect((float)x0, mid - 0.5f, (float)w, 1.0f);
            g.setColour(kYellow.withAlpha(0.28f)); for (float off : {-tune[kTune[k][0]], tune[kTune[k][2]]}) g.fillRect((float)x0, Y(off) - 0.5f, (float)w, 1.0f);
            juce::Path p; bool on = false;
            for (int c = 0; c < cols; ++c) {
                if (c == pos || blank(c)) {on = false; continue;}
                const float yy = Y(readHist[k][(size_t)c] - tune[kTune[k][1]]), xx = (float)(x0 + c) + 0.5f;
                if (on) p.lineTo(xx, yy); else p.startNewSubPath(xx, yy);
                on = true;
            }
            g.setColour(kTrace[k]); g.strokePath(p, juce::PathStrokeType(traceThick));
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
        hit(x0, s.barY, w, s.barH, hitFold + k);

        if (s.open) { //THE CLOUD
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
        g.setColour(kPanel); g.fillRect(2, headY, x0 - 2, headH);
        triangle(fs*0.45f + 2.0f, cy, s.open);
        text(kName[k], fs*1.7f, cy - fs, (float)x0 - fs*1.7f, fs*2.0f, juce::Justification::centredLeft, kText, fs, true);
        hit(2, headY, x0 - 2, headH, hitFold + k);
    }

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
            g.setColour(juce::Colour(130, 136, 150).withAlpha(0.26f)); g.fillRect(x, 2.0f, 1.0f, (float)(ry - 2));
            if (x - lastLabel < fs*2.8f) continue;
            const juce::String name = bars ? juce::String(n + 1) : juce::String(n/60) + ":" + juce::String(n%60).paddedLeft('0', 2);
            text(name, juce::jlimit((float)x0, (float)x1 - fs*4.0f, x - fs*2.0f), (float)ry + (float)l.rulerH*0.3f, fs*4.0f, (float)l.rulerH*0.68f, juce::Justification::centred, kSoft, fs*0.85f); lastLabel = x;
        }
        hit(2, ry, x1 - 2, l.rulerH, hitTime);
    }

    //the moving line, in the section's own colour where it crosses a colour bar
    g.setColour(juce::Colours::grey); g.fillRect(x0 + pos, 2, 1, l.rulerY - 2);
    for (int k = 0; k < 3; ++k) {
        const auto& s = l.sec[k]; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(x0, s.barY, w, s.barH);
        g.setColour(kPanel); g.fillRect(x0 + pos - 2, s.barY, 5, s.barH); g.setColour(kSection[k]); g.fillRect(x0 + pos - 1, s.barY, 3, s.barH);
    }

    //THE GRADE: 1 at the top, 99 at the bottom, the first ten taking the top half. The ring's colour = the section that needs work (white = all three in balance), thicker the longer it has
    //been out. It grows a point towards where the grade is heading, and the tail reaches back to where it was about 10 seconds ago.
    {
        const float gx = (float)x1, gw = (float)(displayWidth - 2 - x1), arrows = fs*2.0f, r = fs*1.42f, top = 2.0f + fs*1.7f + arrows + r, markers = fs*1.5f*(float)(1 + ((lab.fromFile || (hintLabDisabled && hintLabFile)) ? 1 : 0) + (gradeLabState != 0 ? 1 : 0));
        const float end = (float)l.footY - markers - r - arrows;
        auto Y = [&](double q) {return top + (end - top)*(float)lesser(std::log(greater(q, 1.0))/std::log(99.0), 1.0);};
        g.setColour(kPanel); g.fillRect(gx, 2.0f, gw, (float)(l.footY - 2)); g.setColour(kEdge); g.fillRect(gx, 2.0f, 1.0f, (float)(l.footY - 2));
        text(gradeTuned ? "grade *" : "grade", gx, 2.0f + fs*0.3f, gw, fs*1.3f, juce::Justification::centred, juce::Colour(165, 171, 184), fs*0.82f); //* = tuned scoring
        for (int q : {1, 2, 5, 10, 20, 50, 99}) {
            g.setColour(juce::Colour(130, 136, 150)); g.fillRect(gx + 1.0f, std::floor(Y(q)), fs*0.5f, 1.0f);
            text(juce::String(q), gx + fs*0.75f, Y(q) - fs*0.7f, fs*2.0f, fs*1.4f, juce::Justification::centredLeft, juce::Colour(140, 146, 160), fs*0.82f);
        }
        const double now = dataGrade[(size_t)((pos + cols - 1)%cols)]; const float x = gx + gw - r - fs*0.3f, y = now > 0.0 ? Y(now) : end;
        //ONE SHAPE: the ring grows a point towards where the grade is heading; the point is longer the faster it moves, and never quite goes away
        const float out = needsWork >= 0 ? outFor[needsWork] : 0.0f, ring = fs*(0.16f + 0.42f*lesser(out/20.0f, 1.0f)); //full thickness after 20 seconds
        const juce::Colour rc = now <= 0.0 ? kEdge : (needsWork >= 0 ? kSection[needsWork] : juce::Colours::white);
        juce::Path shape; shape.addEllipse(x - r, y - r, r*2.0f, r*2.0f);
        if (now > 0.0 && gradeDir != 0) {
            const float then = Y(gradeThen), sgn = gradeDir > 0 ? -1.0f : 1.0f;
            g.setColour(rc.withAlpha(0.35f)); g.fillRoundedRectangle(x - fs*0.35f, lesser(y, then), fs*0.7f, std::fabs(y - then), fs*0.35f);
            const float reach = r*(1.38f + 0.82f*lesser(gradeMove/5.0f, 1.0f)), co = r/reach, si = std::sqrt(1.0f - co*co); //tangent lines from the tip to the circle
            juce::Path tip; const float ty = y + sgn*r*co; tip.startNewSubPath(x - r*si, ty); tip.lineTo(x, y + sgn*reach); tip.lineTo(x + r*si, ty); tip.closeSubPath(); g.setColour(rc); g.fillPath(tip); //(drawn apart from the circle, so they always join whichever way it points)
            if (sgn < 0.0f) {shape.clear(); juce::Path e; e.addEllipse(x - r, y - r, r*2.0f, r*2.0f); g.setColour(rc); g.fillPath(e); g.fillPath(tip);}
        }
        g.setColour(rc); g.fillPath(shape);
        g.setColour(kBack); g.fillEllipse(x - r + ring, y - r + ring, (r - ring)*2.0f, (r - ring)*2.0f);
        const juce::String n = now <= 0.0 ? juce::String("-") : (now < 1000.0 ? juce::String((int)now) : juce::String("999+"));
        text(n, x - r, y - r, r*2.0f, r*2.0f, juce::Justification::centred, now > 0.0 ? juce::Colours::white : kSoft, n.length() > 3 ? fs*0.68f : (n.length() > 2 ? fs*0.88f : fs*1.15f), true);
        //under it: the lab markers (yellow = settings from the Analyser in use, a click switches them off here) and "tune"
        float my = (float)l.footY - markers;
        auto marker = [&](const juce::String& t, juce::Colour col, int id) {text(t, gx + 2.0f, my, gw - 4.0f, fs*1.4f, juce::Justification::centred, col, fs*0.85f); if (id >= 0) hit((int)gx, (int)my, (int)gw, (int)(fs*1.5f), id); my += fs*1.5f;};
        const juce::Colour dim = kSoft.withAlpha(0.45f);
        if (lab.fromFile || (hintLabDisabled && hintLabFile)) marker(hintLabDisabled ? "hintLAB off" : (juce::Time::getMillisecondCounter() - labSyncedAtMs < 4000u ? "synced" : "hintLAB"), hintLabDisabled ? dim : kYellow, hitHintLab);
        if (gradeLabState != 0) marker(gradeLabState == 1 ? "gradeLAB" : (gradeLabState == 2 ? "gradeLAB off" : "gradeLAB (old)"), gradeLabState == 1 ? kYellow : dim, gradeLabState != 3 ? (int)hitGradeLab : -1);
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
    const juce::String score = bonusScore + (gradeTuned ? "*" : "");
    g.setFont(font((float)(std::sqrt(vS*64.0f)*1.618f)*11.0f));
    g.setColour(juce::Colours::white.withAlpha(0.6f)); g.drawText(score, 1, 1, displayWidth + 1, displayHeight + 1, juce::Justification::centred, false);
    g.setColour(juce::Colours::black); g.drawText(score, 0, 0, displayWidth, displayHeight, juce::Justification::centred, false);
}

//THE MOUSE. A header or colour bar folds its section, the balance bar folds or opens all three, the scale of punch or detail zooms (drag; double-click = off), the time scale
//switches between bars and seconds, and a click anywhere on the clouds pauses (double-click = start again).
void AirwindowsMeter::mouseDown(const juce::MouseEvent& event)
{
    tuneDragging = -1; trimDragging = 0;
    const int id = hitAt(event.getPosition()); const bool twice = event.getNumberOfClicks() > 1;
    if (id >= hitFold && id < hitFold + 3) {folded ^= 1 << (id - hitFold); repaint(); return;}
    if (id == hitFoldAll) {folded = (folded & 7) == 7 ? 0 : 7; repaint(); return;}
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
    if (id == hitHintLab) {switchHintLab(); repaint(); return;}
    if (id == hitGradeLab) {gradeLabDisabled = !gradeLabDisabled; repaint(); return;} //(the editor picks it up)
    if (id == hitSave) {if (onSaveDefault) onSaveDefault(); savedAtMs = juce::Time::getMillisecondCounter(); repaint(); return;}
    if (id == hitFactory) {for (int i = 0; i < kTuneCount; ++i) tune[i] = lab.fromFile && lab.hasTune[i] ? lab.tuneVal[i] : tuneDefault[i]; repaint(); return;} //hintLAB's settings while it is in use, else the factory ones
    if (id == 12 || id == 17) {tune[id] = tune[id] > 0.5f ? 0.0f : 1.0f; repaint(); return;}
    if (id >= 0 && id < kTuneCount) {
        if (twice) {tune[id] = tuneUser[id]; repaint();} else {tuneDragging = id; tuneDragStart = tune[id];}
        return;
    }
    if (twice) {resetArrays(); if (onReset) onReset();} else meterPlaying = !meterPlaying;
}

void AirwindowsMeter::mouseDrag(const juce::MouseEvent& event)
{
    const float up = -(float)event.getDistanceFromDragStartY();
    if (tuneDragging >= 0) {
        const float v = juce::jlimit(tuneDragging >= 6 && tuneDragging <= 8 ? 0.0f : 0.02f, 0.98f, std::round((tuneDragStart + up*0.004f)*100.0f)/100.0f);
        if (v != tune[tuneDragging]) {tune[tuneDragging] = v; repaint();}
    } else if (trimDragging != 0) {
        float& trim = trimDragging == 1 ? peakTrimDb : slewTrimDb;
        const float v = juce::jlimit(-24.0f, 0.0f, std::round((trimDragStart + up*0.12f)*10.0f)/10.0f); //drag down to pull the picture down and see above the ceiling
        if (v != trim) {trim = v; repaint();}
    }
}

void AirwindowsMeter::mouseUp(const juce::MouseEvent&) {trimDragging = 0; tuneDragging = -1;}

void AirwindowsMeter::mouseMove(const juce::MouseEvent& event)
{
    const int id = hitAt(event.getPosition());
    const bool drags = id == hitTrimPeak || id == hitTrimSlew || (id >= 0 && id < kTuneCount && id != 12 && id != 17);
    setMouseCursor(drags ? juce::MouseCursor::UpDownResizeCursor : (id >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor));
}
