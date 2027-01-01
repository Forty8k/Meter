//THE CUBE VIEW (viewMode 4), part of MeterView.cpp: the three maps as the sides of one box (Hz across, dB up, tone deep), the same three as equal squares beside it, the readouts, and punch along the bottom as the
//timeline, with THE FOCUS window that says which part of the music all of them show. Nothing here changes a score or a grade.

void AirwindowsMeter::layoutCube(Layout& l) const
{
    const float u = l.u, fs = l.fs; auto px = [u](float v) {return (int)std::round(v*u);};
    const int gap = juce::jmax(3, px(5)), tuneRow = tuneOpen ? px(18) : 0, top = 2; const bool p = (mapFolded & 2) == 0;
    l.cube = true; l.wide = false; l.balY = top; l.balH = px(hitMode == 1 ? 42.0f : 34.0f); l.headH = juce::jmax((int)std::round(fs*1.7f), px(26)); l.axisH = (int)std::round(fs*1.5f); l.labW = fs*4.9f;
    l.holdH = juce::jmax(12, (int)std::round(fs*1.75f)); l.holdY = l.balY + l.balH + juce::jmax(2, gap/2);
    const int from = l.holdY + l.holdH + gap, room = l.rulerY - from, bar = p ? 0 : px(30), cloud = p ? (int)((float)room*0.23f) : 0, below = l.headH + tuneRow + bar + cloud, tall = juce::jmax(20, room - below - gap), wide = l.x1 - 2;
    //beside the cube two by two (the fourth place has the readouts), or under it in a row: whichever draws more
    const int lab = (int)std::ceil(l.labW), extra = l.headH + tuneRow + l.axisH, beside = juce::jmin((tall - gap)/2 - extra, (int)((float)wide*0.55f - (float)(2*gap))/2 - lab), under = juce::jmin((wide - 2*gap)/3 - lab, tall/2 - extra);
    auto area = [](int cube, int side) {return (double)cube*cube + 3.0*side*side;};
    const int leftW = wide - 2*(juce::jmax(10, beside) + lab) - 2*gap, overH = tall - (juce::jmax(10, under) + extra) - gap;
    juce::Rectangle<int> big, small[3], last;
    if (area(juce::jmin(leftW, tall), beside) >= area(juce::jmin(wide, overH), under)) {
        const int s = juce::jmax(10, beside), w = s + lab, h = s + extra, x1 = 2 + leftW + gap, x2 = x1 + w + gap, y2 = from + tall - h; big = {2, from, leftW, tall};
        small[0] = {x1, from, w, h}; small[1] = {x2, from, w, h}; small[2] = {x1, y2, w, h}; last = {x2, y2, w, h};
    } else {
        const int s = juce::jmax(10, under), h = s + extra, y = from + overH + gap; big = {2, from, wide, overH};
        for (int i = 0; i < 3; ++i) {const int a = 2 + i*(wide + gap)/3; small[i] = {a, y, (wide - 2*gap)/3, h};}
        const int w = (int)std::round(fs*17.0f); if (wide - w > overH*11/10) {last = big.removeFromRight(w); big.removeFromRight(gap);}
    }
    const juce::Rectangle<int> home[5] = {big, small[0], small[1], small[2], last}; for (int i = 0; i < 5; ++i) l.slot[i] = i == look.main ? big : home[i == 0 ? look.main : i]; //(the cube takes the place of the one that is big)
    for (int k = 0; k < 3; ++k) {
        auto& s = l.sec[k]; s.barH = 0; s.railH = l.headH; s.tuneH = tuneRow;
        if (k == 1) {s.headX = 2; s.x0 = l.x0; s.x1 = l.x1; s.map = false; s.open = p; s.railY = from + tall + gap; s.tuneY = s.railY + s.railH; s.barY = s.tuneY + tuneRow; s.barH = bar; s.dataY = s.barY + bar; s.dataH = cloud; continue;}
        const auto& r = l.slot[k == 0 ? 1 : 2]; s.headX = r.getX(); s.x0 = juce::jmin(r.getX() + nameRoom(k, fs), r.getRight() - 20); s.x1 = r.getRight(); s.map = s.open = true; s.railY = r.getY(); s.tuneY = s.railY + s.railH; s.barY = s.tuneY + tuneRow; s.dataY = s.barY; s.dataH = juce::jmax(1, r.getHeight() - extra);
    }
    l.crossY = l.slot[3].getY() + l.headH + tuneRow; l.crossH = juce::jmax(1, l.slot[3].getHeight() - extra);
}

//THE FOCUS
AirwindowsMeter::Range AirwindowsMeter::shown() const
{
    const int n = (int)mapLog.size(), to = parked() ? (int)juce::jlimit((juce::int64)juce::jmin(focusLeast, n), (juce::int64)n, focusEnd - mapGone) : n, len = focusSpan(); return {len == 0 ? 0 : juce::jmax(0, to - len), to};
}

float AirwindowsMeter::secOf(int i) const {const float s = i >= 0 && i < (int)mapLog.size() ? mapLog[(size_t)i].sec : -1.0f; return s >= 0.0f ? s : (float)((double)(mapGone + i)*1881.0/44100.0);}

juce::String AirwindowsMeter::focusText() const {return parked() ? juce::String("back to live") : look.len > 0 ? "dots: " + juce::String((double)look.len*1881.0/44100.0, 1) + " s" : trailText();}

std::vector<std::pair<juce::Rectangle<float>, int>> AirwindowsMeter::focusBox() const
{
    std::vector<std::pair<juce::Rectangle<float>, int>> out; if (punchBox.isEmpty()) return out;
    const Range r = shown(); const int first = juce::jmax(r.from, (int)mapLog.size() - columns() + 1); int start = -1, last = -1, ends = 0;
    auto put = [&] {if (start >= 0) out.push_back({{punchBox.getX() + (float)start, punchBox.getY(), (float)(last - start + 1), punchBox.getHeight()}, ends});};
    for (int i = first; i < r.to; ++i) {const int c = colOf(i); if (c < 0) continue; if (start < 0 || c < last) {put(); start = c; ends = i == r.from ? 1 : 0;} last = c; if (i == r.to - 1) ends |= 2;}
    put(); return out;
}

void AirwindowsMeter::focusDrag(float x)
{
    const int n = (int)mapLog.size(), cols = columns(), oldest = juce::jmax(0, n - cols + 1), dx = juce::roundToInt(x - focusFrom), pos = (int)dataPosition; if (n < focusLeast + 2) return;
    if (focusGrab == 4) { //a new one, from where the mouse went down to where it is (on the same side of the moving line)
        if (std::abs(dx) > 3) pressStill = false; if (pressStill) return;
        auto at = [&](float px, int lo, int hi) {const int c = juce::jlimit(lo, hi, (int)(px - punchBox.getX())); return n - 1 - (pos - 1 - c + 2*cols)%cols;};
        const bool before = (int)(focusFrom - punchBox.getX()) < pos; const int lo = before ? 0 : juce::jmin(cols - 1, pos + 1), hi = before ? juce::jmax(0, pos - 1) : cols - 1; int a = at(focusFrom, lo, hi), b = at(x, lo, hi); if (a > b) std::swap(a, b);
        a = juce::jmax(a, oldest); b = juce::jmax(b + 1, a + focusLeast); if (b > n) {b = n; a = b - focusLeast;} if (a < oldest) return; look.len = b - a; focusEnd = b >= n ? -1 : mapGone + b; repaint(); return;
    }
    const int size = focusWas.size(); if (dx == 0 && focusEnd < 0 && look.len == 0) return; //(only touched)
    if (focusGrab == 1) {const int end = parked() ? focusWas.to : n; look.len = juce::jlimit(focusLeast, juce::jmax(focusLeast, end - oldest), size - dx);}
    else if (focusGrab == 2) {const int to = juce::jlimit(juce::jmin(n, focusWas.from + focusLeast), n, focusWas.to + dx); look.len = to - focusWas.from; focusEnd = to >= n - 1 ? -1 : mapGone + to;}
    else if (focusGrab == 3) {const int a = juce::jlimit(oldest, juce::jmax(oldest, n - size), focusWas.from + dx), to = juce::jmin(n, a + size); look.len = to - a; focusEnd = to >= n - 1 ? -1 : mapGone + to;}
    if (parked() || look.len > 0) hoverWin = -1; repaint();
}

//What a swing bar reads over the focus: the average of what it read then (kept with each window, so it still holds when the music has written over that part of punch)
float AirwindowsMeter::readingNow(int k) const
{
    const Range r = shown(); double sum = 0.0; for (int i = r.from; i < r.to; ++i) sum += mapLog[(size_t)i].read[k]; return r.size() > 0 ? (float)(sum/r.size()) : hintUpperAvg[k];
}

int AirwindowsMeter::leanNow(int k) const
{
    if (!parked()) return hintSide[k]; const float off = readingNow(k) - tune[kTune[k][1]]; return off < -tune[kTune[k][0]] ? -1 : off > tune[kTune[k][2]] ? 1 : 0;
}

float AirwindowsMeter::litNow(int k) const {return hintsHidden() ? 0.0f : parked() ? (leanNow(k) != 0 ? 1.0f : 0.0f) : juce::jlimit(0.0f, 1.0f, hintOpacity[k]);}

//What the readouts need of one window, worked out once as it arrives. The colour of a window is the colour of its dot (dotColour), from the louder side's peak and the brighter side's slew, as the Analyser counts them
void AirwindowsMeter::readWindow(MapWin& w, float rms) const
{
    const float blue = 40.0f*std::log10(0.945433426957143f);
    for (int ch = 0; ch < 2; ++ch) {
        MapDot a, b; w.dot[ch] = w.peak[ch]*w.lift >= 0.0316f && mapDot(w, ch, 0, a) && mapDot(w, ch, 1, b); if (!w.dot[ch]) continue;
        w.oct[ch] = std::log2(hzOf(a.pitch)); w.db[ch] = 40.0f*std::log10(w.peak[ch]); w.tone[ch] = b.over - w.db[ch] - blue;
    }
    const float peak = greater(w.peak[0], w.peak[1])*200.0f*w.lift, slew = std::sqrt(greater(w.slew[0], w.slew[1]))*300.0f*w.lift;
    w.loud = 20.0f*std::log10(greater(rms, 1.0e-6f)); w.high = 20.0f*std::log10(greater(greater(w.slew[0], w.slew[1])*2.25f, 1.0e-9f)) - w.limit; if (peak < 20.0f) return; //(40 dB under the loudest: not music)
    w.lean = juce::jlimit(-40.0f, 40.0f, 40.0f*std::log10(greater(slew, 0.01f)/(peak*0.945433426957143f)));
    w.kind = peak*0.32f/(std::fabs(peak*0.945433426957143f - slew) + 6.18033988749894f) > 1.0f ? 2 : slew > peak ? 3 : 1;
}

void AirwindowsMeter::noteLoud(float loud)
{
    ++loudCount[(size_t)juce::jlimit(0, 240, juce::roundToInt((loud + 120.0f)*2.0f))]; ++loudAll; int sum = 0, i = 0; while (i < 240 && (sum += loudCount[(size_t)i])*2 < loudAll) ++i; usualLoud = (float)i*0.5f - 120.0f;
}

int AirwindowsMeter::songStart() const {const int n = (int)mapLog.size(); int i = 0; while (i < n && mapLog[(size_t)i].loud <= usualLoud - 9.0f) ++i; return i;}

AirwindowsMeter::Reads AirwindowsMeter::measure(Range r) const
{
    Reads out; std::array<std::vector<float>, 3> lie; for (auto& v : lie) v.reserve((size_t)juce::jmin(24000, 2*r.size())); const float line = highsLine(), quiet = usualLoud - 20.0f; if (wholeSong() && r.size() > 1000) r.from = juce::jmin(juce::jmax(r.from, songStart() + 234), r.to - 500); //(a soft start says nothing about the song)
    const int step = juce::jmax(1, r.size()/12000); int n = 0, sounds = 0, past = 0, kinds[4] = {};
    for (int i = r.from; i < r.to; i += step) {
        const MapWin& w = mapLog[(size_t)i]; if (w.kind == 0) continue; ++sounds; const bool over = w.high >= line; past += over; if (w.loud < quiet) continue; ++out.music; ++kinds[over ? 0 : 4 - w.kind];
        for (int ch = 0; ch < 2; ++ch) if (w.dot[ch]) {lie[0].push_back(w.oct[ch]); lie[1].push_back(w.db[ch]); lie[2].push_back(w.tone[ch]); ++n;}
    }
    if (sounds >= 23) out.highs = (float)past/(float)sounds; if (out.music*step < 12 || n < 12) return out; //(half a second)
    for (int k = 0; k < 4; ++k) out.share[k] = (float)kinds[k]/(float)out.music; auto wide = [&](int k) { //without the outer twentieth at each end
        auto& v = lie[(size_t)k]; const size_t a = v.size()/20, b = v.size() - 1 - a; std::nth_element(v.begin(), v.begin() + (std::ptrdiff_t)a, v.end()); const float lo = v[a]; std::nth_element(v.begin(), v.begin() + (std::ptrdiff_t)b, v.end()); return v[b] - lo;};
    out.oct = wide(0); out.dB = wide(1); out.tone = wide(2); out.ok = true; return out;
}

//How much the tone changes across the song: the average tone of each 8 seconds, and how far those averages lie apart
AirwindowsMeter::Across AirwindowsMeter::across() const
{
    Across out; constexpr int part = 188, edge = 234; const float quiet = usualLoud - 9.0f; int last = (int)mapLog.size(); while (last > 0 && mapLog[(size_t)(last - 1)].loud <= quiet) --last;
    out.from = songStart() + edge; out.to = last - edge; double sum = 0.0, sq = 0.0;
    for (int i = out.from; i + part <= out.to; i += part) {double s = 0.0; int n = 0; for (int k = i; k < i + part; ++k) {const MapWin& w = mapLog[(size_t)k]; if (w.kind != 0 && w.loud > quiet) {s += w.lean; ++n;}} if (n < part*2/5) continue; s /= n; sum += s; sq += s*s; ++out.parts;}
    if (out.parts >= 3) out.dB = (float)std::sqrt(juce::jmax(0.0, sq/out.parts - (sum/out.parts)*(sum/out.parts))); return out;
}

//THE TIME SLIDER: 2 seconds at the left end, 4 minutes near the right one, and past that the whole song. Even steps are even ratios
static constexpr float timeShort = 2.0f, timeLong = 240.0f, timeAll = 0.94f;
float AirwindowsMeter::timeAt() const {const int len = focusSpan(); return len == 0 ? 1.0f : juce::jlimit(0.0f, timeAll, timeAll*std::log((float)len*1881.0f/44100.0f/timeShort)/std::log(timeLong/timeShort));}

void AirwindowsMeter::setTimeAt(float at)
{
    if (at > timeAll + 0.03f) {trail = trailSteps - 1; look.len = 0;} else look.len = juce::jmax(focusLeast, juce::roundToInt(timeShort*std::pow(timeLong/timeShort, juce::jlimit(0.0f, 1.0f, at/timeAll))*44100.0f/1881.0f));
    hoverWin = -1; repaint();
}

//A swing bar's colour round its whole square, for as long as the bar is lit
void AirwindowsMeter::paintBorder(juce::Graphics& g, const Layout& l) const
{
    for (int k : {0, 2}) if (const float lit = litNow(k); lit > 0.01f) {const auto r = l.slot[k == 0 ? 1 : 2].toFloat(); const float w = greater(2.0f, l.u*2.6f); g.setColour(kSection[k].interpolatedWith(kBack, 0.2f).withAlpha(lit)); g.drawRect(r, w);}
}

//The little square in a panel's header: click it (or anywhere on the header) to give that panel the big place, or to give it back
void AirwindowsMeter::paintSwap(juce::Graphics& g, const Layout& l, int which) const
{
    const float fs = l.fs, r = fs*0.42f; const auto& s = l.slot[which]; const float x = (float)s.getX() + fs*0.45f, y = (float)s.getY() + (float)l.headH*0.5f - r; g.setColour(juce::Colour(200, 205, 215));
    const juce::Rectangle<float> box(x, y, r*2.0f, r*2.0f); g.drawRect(box, greater(1.0f, fs*0.09f)); if (look.main == which) g.fillRect(box.withTrimmedLeft(r*0.9f).withTrimmedBottom(r*0.9f)); else g.fillRect(box.withTrimmedLeft(r*1.1f).withTrimmedTop(r*1.1f));
}

//THE GRADE BAR, in place of Chris's balance bar while the hit target is on (his grade still has it): the colours are the swing bars that were lit at each moment, foundation green, punch blue, slew red, above each other when several were;
//dark = all was well. The line is the grade so far, on the same scale as the column on the right: 1 at the top, 100 at the bottom.
void AirwindowsMeter::paintGradeBar(juce::Graphics& g, const Layout& l)
{
    const int cols = columns(); const float y = (float)l.balY, h = (float)l.balH, pad = greater(2.0f, l.u*2.5f); auto Y = [&](float grade) {return y + pad + juce::jlimit(0.0f, 1.0f, (grade - 1.0f)/99.0f)*(h - 2.0f*pad);};
    for (int c = 0; c < cols; ++c) {
        if (timeSec[(size_t)c] < 0.0) continue; g.setColour(kBarDark); g.fillRect((float)(l.x0 + c), y, 1.0f, h); int n = 0, at = 0; for (const auto& k : litHist) n += k[(size_t)c] != 0; if (n == 0) continue;
        for (int k = 0; k < 3; ++k) if (litHist[k][(size_t)c] != 0) {g.setColour(kBarDark.interpolatedWith(kGlow[k], 0.72f)); g.fillRect((float)(l.x0 + c), y + h*(float)at/(float)n, 1.0f, h/(float)n); ++at;}
    }
    juce::Path line; bool on = false; for (int c = 0; c < cols; ++c) {const float v = gradeHist[(size_t)c]; if (c == (int)dataPosition || v <= 0.0f || timeSec[(size_t)c] < 0.0) {on = false; continue;} const float x = (float)(l.x0 + c) + 0.5f; if (on) line.lineTo(x, Y(v)); else line.startNewSubPath(x, Y(v)); on = true;}
    const float thick = juce::jlimit(1.4f, 3.0f, 1.8f*l.u); g.setColour(kBack.withAlpha(0.75f)); g.strokePath(line, juce::PathStrokeType(thick*2.3f)); g.setColour(juce::Colours::white); g.strokePath(line, juce::PathStrokeType(thick));
}

//The words at the pin: everything the song so far is past the edge in, the furthest first
std::vector<std::pair<juce::String, int>> AirwindowsMeter::songWords() const
{
    std::vector<std::pair<juce::String, int>> out; if (hitGrade.number <= (int)mdhit::kEdge) out.push_back({"on target", -1}); else if (hitGrade.furthest > 2) out.push_back({hitGrade.word(), hitGrade.furthest == 7 ? 4 : 3});
    std::array<int, 3> order{0, 1, 2}; std::sort(order.begin(), order.end(), [&](int a, int b) {return std::fabs(hitGrade.off[a]) > std::fabs(hitGrade.off[b]);});
    for (int k : order) if (std::fabs(hitGrade.off[k]) > 1.0) out.push_back({hitGrade.off[k] > 0 ? kHigh[k] : kLow[k], k});
    if (hitGrade.over > 0.15 && hitGrade.furthest != 7) out.push_back({"over", 4}); return out; //(a tenth past the limit is not worth a word)
}

void AirwindowsMeter::paintCube(juce::Graphics& g, const Layout& l)
{
    const auto panel = l.slot[0]; const float fs = l.fs, u = l.u; const bool big = look.main == 0; if (panel.getWidth() < 40 || panel.getHeight() < 40) return;
    auto text = [&](const juce::String& t, juce::Rectangle<float> r, juce::Justification j, juce::Colour c, float size, bool bold = false) {g.setColour(c); g.setFont(font(size, bold)); g.drawText(t, r, j, false);};
    {
        const auto head = panel.withHeight(l.headH).toFloat(); g.setColour(kPanel); g.fillRect(head); if (!big) paintSwap(g, l, 0); const int face = faceNow(); const float nx = big ? fs*0.6f : fs*1.7f, nw = font(fs, true).getStringWidthFloat(names[4] + (face > 0 ? ":" : "")); text(names[4] + (face > 0 ? ":" : ""), head.withTrimmedLeft(nx), juce::Justification::centredLeft, kText, fs, true);
        if (face > 0) text(names[face == 1 ? 0 : face == 2 ? 2 : 3], head.withTrimmedLeft(nx + nw + fs*0.5f), juce::Justification::centredLeft, face == 1 ? kSection[0].brighter(0.35f) : face == 2 ? kSection[2].brighter(0.35f) : juce::Colours::white, fs*1.05f, true); //(turned to one side: which one it is)
        hits.push_back({panel.withHeight(l.headH), big ? (int)hitTurn : (int)hitSwap}); hits.push_back({head.withTrimmedLeft(nx - fs*0.3f).withWidth(nw + fs*0.6f).toNearestInt(), hitName + 4});
        if (big) {
            float x = head.getRight() - fs*0.4f; auto pill = [&](const juce::String& t, float w, bool on, int id) { //the switches
                const juce::Rectangle<float> r(x - w, head.getY() + head.getHeight()*0.14f, w, head.getHeight()*0.72f); g.setColour(on ? juce::Colour(74, 82, 97) : kPanelDark); g.fillRoundedRectangle(r, 3.0f); text(t, r, juce::Justification::centred, on ? juce::Colours::white : kSoft.withAlpha(0.7f), fs*0.85f, on); hits.push_back({r.toNearestInt(), id}); x -= w + fs*0.4f;};
            const bool turned = std::fabs(look.yaw - CubeLook().yaw) > 0.1f || std::fabs(look.pitch - CubeLook().pitch) > 0.1f;
            if (zoomSet()) pill("zoom", fs*3.7f, zoomSaved.on, hitZoom);
            pill("corner view", fs*6.4f, turned, hitStraight); pill("red area", fs*5.4f, (look.show & 2) != 0, hitRed); pill("cloud", fs*3.9f, (look.show & 4) != 0, hitCloud);
        }
    }
    const juce::Rectangle<float> area = panel.withTrimmedTop(l.headH).toFloat(); cubeBox = area; g.setColour(juce::Colour(11, 12, 16)); g.fillRect(area); hits.push_back({area.toNearestInt(), hitTurn});
    juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(area.toNearestInt());
    const float up = juce::jlimit(0.0f, 1.0f, (look.pitch - 45.0f)/45.0f), a = juce::degreesToRadians(look.yaw*(1.0f - up*up*(3.0f - 2.0f*up))), b = juce::degreesToRadians(look.pitch), /*(on the way up it straightens out, so from above it always stands like the flat Hz v tone)*/ room = big ? fs*3.2f : fs*0.5f; cam.ca = std::cos(a); cam.sa = std::sin(a); cam.cb = std::cos(b); cam.sb = std::sin(b); for (float* v : {&cam.ca, &cam.sa, &cam.cb, &cam.sb}) if (std::fabs(*v) < 1.0e-5f) *v = 0.0f;
    cam.s = greater(10.0f, lesser((area.getWidth() - room*2.4f)/(std::fabs(cam.ca) + std::fabs(cam.sa)), (area.getHeight() - room*1.2f)/(cam.cb + (std::fabs(cam.ca) + std::fabs(cam.sa))*cam.sb))); cam.mx = area.getCentreX() + (big ? fs*0.5f : 0.0f); cam.my = area.getCentreY() - (big ? fs*0.35f : 0.0f);
    const float xw = cam.sa >= 0.0f ? 0.0f : 1.0f, zw = cam.ca >= 0.0f ? 1.0f : 0.0f, xn = 1.0f - xw, zn = 1.0f - zw; //the far walls: tone's (across it: tone, dB) stands at xw, foundation's (Hz, dB) at zw
    auto quad = [&](std::initializer_list<std::array<float, 3>> c) {juce::Path q; bool first = true; for (const auto& v : c) {const auto p = cam.at(v[0], v[1], v[2]); if (first) q.startNewSubPath(p); else q.lineTo(p); first = false;} q.closeSubPath(); return q;};
    auto line = [&](float x1, float y1, float z1, float x2, float y2, float z2, juce::Colour c, float w = 1.0f) {g.setColour(c); g.drawLine({cam.at(x1, y1, z1), cam.at(x2, y2, z2)}, w);};
    const juce::Path front = quad({{0, 0, zw}, {1, 0, zw}, {1, 1, zw}, {0, 1, zw}}), side = quad({{xw, 0, 0}, {xw, 0, 1}, {xw, 1, 1}, {xw, 1, 0}}), ground = quad({{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}});
    g.setColour(juce::Colour(15, 18, 24)); g.fillPath(ground); g.setColour(juce::Colour(20, 25, 34)); g.fillPath(front); g.setColour(juce::Colour(17, 21, 29)); g.fillPath(side);
    auto facing = [](float on) {const float f = juce::jlimit(0.0f, 1.0f, (on - 0.96f)/0.039f); return f*f*(3.0f - 2.0f*f);}; const float seesFront = facing(std::fabs(cam.ca*cam.cb)), seesSide = facing(std::fabs(cam.sa*cam.cb)), seesTop = facing(cam.sb), sees[maps] = {seesFront, seesSide, seesTop}; //(what belongs to the flat maps, the holds and the red area on its wall, comes up only as you turn to face that wall)
    for (int k : {0, 2}) if (const float lit = litNow(k); lit > 0.01f) { //THE WALLS LIGHT UP with their swing bars: foundation's green, tone's red, brightest at the rim so the dots stay easy to see
        const auto c = [&](float p, float y) {return k == 0 ? cam.at(p, y, zw) : cam.at(xw, y, p);}; const juce::Path& wall = k == 0 ? front : side; juce::Graphics::ScopedSaveState in(g); g.reduceClipRegion(wall); g.setColour(kSection[k].withAlpha(0.05f*lit)); g.fillPath(wall);
        for (int i = 0; i < 9; ++i) {const float e = 0.010f + 0.0085f*(float)i*(1.0f + 0.08f*(float)i); juce::Path rim; rim.startNewSubPath(c(0, 0)); rim.lineTo(c(1, 0)); rim.lineTo(c(1, 1)); rim.lineTo(c(0, 1)); rim.closeSubPath(); juce::Path hole; hole.startNewSubPath(c(e, e)); hole.lineTo(c(1 - e, e)); hole.lineTo(c(1 - e, 1 - e)); hole.lineTo(c(e, 1 - e)); hole.closeSubPath(); rim.addPath(hole); rim.setUsingNonZeroWinding(false); g.setColour(kSection[k].withAlpha(0.085f*lit)); g.fillPath(rim);}
    }
    const juce::Colour grid = kEdge.withAlpha(0.20f), mid(140, 185, 255), low(105, 235, 135), high(255, 125, 115); const float blue = toneAt(tune[18]); const bool blueIn = blue > 0.0f && blue < 1.0f;
    auto level = [&](float dB) {return levelAt(dB);}; auto hzAt = [&](float pitch) {return pitchAt(pitch);}; const bool near = lens.span(zoom::hz) < 120.0f, close = lens.span(zoom::level) < 0.5f;
    std::vector<int> marks; for (int dB = 12; dB >= -90; --dB) if ((dB%6 == 0 && (dB >= -24 || dB%12 == 0)) || (close && dB%3 == 0) || (close && lens.span(zoom::level) < 0.2f)) marks.push_back(dB);
    std::vector<HzMark> hz; for (const HzMark& m : kHzMarks) if (near || (!m.fine && std::strcmp(m.t, "40") != 0)) hz.push_back(m);
    for (int dB : marks) if (const float y = level((float)dB); y > 0.0f && y < 1.0f) {line(0, y, zw, 1, y, zw, grid); line(xw, y, 0, xw, y, 1, grid);}
    for (const HzMark& m : hz) if (const float x = hzAt(m.pitch); x > 0.0f && x < 1.0f) {line(x, 0, zw, x, 1, zw, grid); line(x, 0, 0, x, 0, 1, grid);}
    if (blueIn) {line(xw, 0, blue, xw, 1, blue, mid.withAlpha(0.35f)); line(0, 0, blue, 1, 0, blue, mid.withAlpha(0.35f));}
    //THE HOLDS on their walls
    for (int m = 0; m < maps; ++m) {
        if (sees[m] < 0.02f) continue; auto on = [&](float across, float up) {return m == 0 ? cam.at(across, up, zw) : m == 1 ? cam.at(xw, up, across) : cam.at(across, 0.0f, up);};
        const auto o = on(0, 1), p = on(1, 1) - o, q = on(0, 0) - o; const juce::AffineTransform plane(p.x, q.x, o.x, p.y, q.y, o.y); juce::Graphics::ScopedSaveState wall(g); g.reduceClipRegion(m == 0 ? front : m == 1 ? side : ground);
        for (int i = 0; i < holdMost; ++i) if (const Hold& hold = holds[(size_t)i]; hold.used() && hold.shown && !hold.shape[m].isEmpty()) {juce::Path e = holdPath(hold, m, {0.0f, 0.0f, 1.0f, 1.0f}); e.applyTransform(plane); g.setColour(kHold[i].withAlpha(0.12f*sees[m])); g.fillPath(e); g.setColour(kHold[i].withAlpha(0.9f*sees[m])); g.strokePath(e, juce::PathStrokeType(greater(1.0f, u*1.4f)));}
    }
    paintBlobs(g, 1.0f - juce::jmax(seesFront, seesSide, seesTop), fs, false);
    //THE DOTS
    struct Spot {float deep, r, alpha; juce::Point<float> p; juce::Colour c; bool past;}; const Range r = shown(); const bool still = parked(), all = !still && focusSpan() == 0; const int span = r.size(), step = juce::jmax(1, span/2500); const float k = cam.s/330.0f; const bool cloud = (look.show & 4) != 0; std::vector<Spot> spots; spots.reserve((size_t)(2*span/step + 2));
    if (!cloud) for (int i = r.from; i < r.to; i += step) {
        const float f = still ? 0.5f : all ? greater(mapAge(r.to - 1 - i, 47), 0.12f) : mapAge(r.to - 1 - i, span); float x[2], y[2], z[2], over[2]; bool drawn = false;
        for (int ch = 0; ch < 2; ++ch) {
            const MapWin& win = mapLog[(size_t)i]; if (!cubeDot(win, ch, x[ch], y[ch], z[ch], over[ch])) continue; if (drawn && std::fabs(x[0] - x[1]) + std::fabs(y[0] - y[1]) + std::fabs(z[0] - z[1]) < 0.006f) continue; drawn = true;
            const juce::Colour c = winColour(win, ch, over[ch]); const float deep = cam.deep(x[ch], y[ch], z[ch]); spots.push_back({deep, (1.8f + 3.6f*f)*k*(1.05f - 0.35f*deep), 0.12f + 0.85f*f, cam.at(x[ch], y[ch], z[ch]), c, over[ch] > 0.0f});
        }
    }
    std::sort(spots.begin(), spots.end(), [](const Spot& p, const Spot& q) {return p.deep > q.deep;}); auto dots = [&](int which) {for (const Spot& s : spots) if (which < 0 || s.past == (which == 1)) {g.setColour(s.c.withAlpha(s.alpha)); g.fillEllipse(s.p.x - s.r, s.p.y - s.r, s.r*2.0f, s.r*2.0f);}};
    { //SLEW'S RED AND YELLOW on its wall, as on its flat picture: they come up by themselves as the cube turns to that side (his wish, 1 Jan 2027), whatever the "red area" switch says
        const float turned = juce::jlimit(0.0f, 1.0f, (std::fabs(cam.sa*cam.cb) - 0.80f)/0.17f), lit = turned*turned*(3.0f - 2.0f*turned);
        if (lit > 0.01f) {
            juce::Graphics::ScopedSaveState in(g); g.reduceClipRegion(side); const float unit = 40.0f*std::log10(0.945433426957143f), base = highsLimit();
            auto wall = [&](float over, juce::Colour fill, juce::Colour edge) {
                juce::Path p, e; p.startNewSubPath(cam.at(xw, 1.0f, 0.0f)); for (int i = 0; i <= 64; ++i) {const float z = (float)i/64.0f; const auto q = cam.at(xw, juce::jlimit(-0.02f, 1.02f, level(over - unit - lens.value(zoom::tone, z))), z); p.lineTo(q); if (i == 0) e.startNewSubPath(q); else e.lineTo(q);}
                p.lineTo(cam.at(xw, 1.0f, 1.0f)); p.closeSubPath(); g.setColour(fill); g.fillPath(p); g.setColour(edge); g.strokePath(e, juce::PathStrokeType(greater(1.0f, u*1.2f)));};
            wall(0.0f, high.withAlpha(0.13f*lit), kEdge.withAlpha(0.22f*lit)); if (base > -90.0f) wall(base + highsLine(), kYellow.withAlpha(0.13f*overLit*lit), juce::Colours::white.withAlpha(0.5f*lit).interpolatedWith(kYellow.withAlpha(0.85f*lit), overLit));
        }
    }
    //THE RED AREA as a curved sheet: past it the slew goes over full scale, whatever the Hz. Behind it the sheet where the hits' highs reach
    auto sheet = [&](float over, juce::Colour ink, float strength) {
        std::vector<juce::Point<float>> way; const float unit = 40.0f*std::log10(0.945433426957143f); for (int i = 0; i <= 96; ++i) {const float z = (float)i/96.0f, y = level(over - unit - lens.value(zoom::tone, z)); if (y <= 1.0f && y >= 0.0f) way.push_back({z, y}); else if (y < 0.0f && !way.empty()) break;} if (way.size() < 2) return;
        const float clear = 1.0f - juce::jmax(seesFront, seesTop); if (clear < 0.02f) return; //(from the front or from above a sheet would only lie over everything, and the flat maps do not have it either)
        juce::Path p; p.startNewSubPath(cam.at(0, way.front().y, way.front().x)); for (const auto& v : way) p.lineTo(cam.at(0, v.y, v.x)); for (size_t i = way.size(); i-- > 0;) p.lineTo(cam.at(1, way[i].y, way[i].x)); p.closeSubPath(); g.setColour(ink.withAlpha(strength*clear)); g.fillPath(p);
        for (float x : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) {juce::Path e; e.startNewSubPath(cam.at(x, way.front().y, way.front().x)); for (const auto& v : way) e.lineTo(cam.at(x, v.y, v.x)); const bool rim = x < 0.01f || x > 0.99f; g.setColour(ink.withAlpha((rim ? 0.75f : 0.18f)*clear)); g.strokePath(e, juce::PathStrokeType(rim ? greater(1.0f, u*1.4f) : 1.0f));}
        line(0, way.front().y, way.front().x, 1, way.front().y, way.front().x, ink.withAlpha(0.7f*clear)); line(0, way.back().y, way.back().x, 1, way.back().y, way.back().x, ink.withAlpha(0.7f*clear));
    };
    if (cloud) paintCloud(g);
    if ((look.show & 2) != 0) { //the dots under the sheet and past it on either side of it, as you look
        const bool pastFar = 0.7f*cam.ca*cam.cb - cam.sb > 0.0f; dots(pastFar ? 1 : 0); if (const float base = highsLimit(); base > -90.0f) sheet(base + highsLine(), kYellow, 0.05f + 0.08f*overLit); sheet(0.0f, juce::Colour(255, 95, 85), 0.13f); dots(pastFar ? 0 : 1);
    } else dots(-1);
    if (big) paintBlobs(g, 1.0f - juce::jmax(seesFront, seesSide, seesTop), fs, true); //(their names, over the dots)
    if (seesSide > 0.02f) {const auto a = cam.at(xw, 1.0f, 0.0f), b = cam.at(xw, 0.0f, 1.0f); paintOver(g, {lesser(a.x, b.x), a.y, std::fabs(b.x - a.x), b.y - a.y}, fs, seesSide);}
    //THE EDGES: the far ones first drawn faint, the near corner left open
    const juce::Colour edge = kEdge.withAlpha(0.65f), faint = kEdge.withAlpha(0.38f);
    line(0, 0, zw, 1, 0, zw, edge); line(xw, 0, 0, xw, 0, 1, edge); line(0, 0, zn, 1, 0, zn, edge); line(xn, 0, 0, xn, 0, 1, edge); line(xw, 0, zw, xw, 1, zw, edge); line(xn, 0, zw, xn, 1, zw, edge); line(xw, 0, zn, xw, 1, zn, edge); line(0, 1, 0, 1, 1, 0, faint); line(0, 1, 1, 1, 1, 1, faint); line(0, 1, 0, 0, 1, 1, faint); line(1, 1, 0, 1, 1, 1, faint); line(xn, 0, zn, xn, 1, zn, faint);
    if (!big) return;
    //THE SCALES: Hz along the near bottom edge, warm to bright along the other, dB up the left edge
    auto scale = [&](std::initializer_list<float> from, std::initializer_list<float> to, auto&& put) { //writes along an edge of the ground, on its outer side; nothing while you look along it
        const float* f = from.begin(); const float* t = to.begin(); const auto p = cam.at(f[0], f[1], f[2]), q = cam.at(t[0], t[1], t[2]), c = cam.at(0.5f, 0.0f, 0.5f), m = (p + q)*0.5f; const float len = p.getDistanceFrom(q); if (len < fs*6.0f) return;
        juce::Point<float> n((q.y - p.y)/len, -(q.x - p.x)/len); if ((m - c).getDotProduct(n) < 0.0f || (cam.sb < 0.02f && n.y < 0.0f)) n = {-n.x, -n.y}; float last = -1000.0f;
        put([&](const juce::String& t2, float v, juce::Colour ink, bool bold) {const juce::Point<float> at = p + (q - p)*v; const float w = font(fs*0.88f, bold).getStringWidthFloat(t2) + 2.0f, need = std::fabs(q.x - p.x)/len*w + std::fabs(q.y - p.y)/len*fs*1.1f + fs*0.4f; if (std::fabs(v*len - last) < need) return; last = v*len;
            const juce::Point<float> o = at + n*(fs*0.95f) + juce::Point<float>(n.x*w*0.5f, 0.0f); text(t2, {o.x - w*0.5f, o.y - fs*0.7f, w, fs*1.4f}, juce::Justification::centred, ink, fs*0.88f, bold);});
    };
    scale({0, 0, zn}, {1, 0, zn}, [&](auto&& say) {for (const HzMark& m : hz) if (const float v = hzAt(m.pitch); v > -0.01f && v < 1.0f) say(m.t, juce::jmax(0.0f, v), kSoft, false);});
    scale({xn, 0, 0}, {xn, 0, 1}, [&](auto&& say) {say("warm", 0.05f, low, true); if (blueIn) say("balanced", blue, mid, true); say("bright", 0.95f, high, true);});
    if (cam.cb > 0.15f) {
        const bool one = cam.at(xw, 0, zn).x < cam.at(xn, 0, zw).x; const float ex = one ? xw : xn, ez = one ? zn : zw; float above = -1000.0f;
        for (int dB : marks) if (const float y = level((float)dB); y > 0.02f && y <= 1.0f) {const auto p = cam.at(ex, y, ez); if (p.y - above < fs) continue; above = p.y; text((dB > 0 ? "+" : "") + juce::String(dB) + (dB == 0 ? " dB" : ""), {p.x - fs*5.4f, p.y - fs*0.7f, fs*5.0f, fs*1.4f}, juce::Justification::centredRight, kSoft, fs*0.88f);}
    }
}

//THE HOLDS IN 3D: each one a soft cloud in its colour, thicker where more of its dots were, with no edge and no lines (his choice). Worked out again for every angle.
//Turned straight to a side it gives way to the hold's flat shape on that wall, so the cube then says the same as the square.
void AirwindowsMeter::paintBlobs(juce::Graphics& g, float strength, float fs, bool names)
{
    if (strength < 0.02f) return; constexpr int n = blobSize, m = 96; constexpr float reach = 0.92f; std::vector<juce::Rectangle<float>> taken;
    for (int i = 0; i < holdMost; ++i) if (Hold& h = holds[(size_t)i]; h.used() && h.shown && !h.blob.empty()) {
        auto X = [&](float a) {return pitchAt(pitchLow + a*(pitchMost - pitchLow));}; auto Y = [&](float b) {return lens.place(zoom::level, zoom::heightOf(b*blobTall));}; auto Z = [&](float d) {return lens.place(zoom::tone, (d*2.0f - 1.0f)*toneSpan);}; const juce::Colour c = kHold[i];
        const auto at = lens.key(); const std::array<float, 8> made{look.yaw, look.pitch, at[0], at[1], at[2], at[3], at[4], at[5]};
        if (h.blobMade != made || !h.blobImage.isValid()) {
            h.blobMade = made; std::vector<float> flat((size_t)(m*m), 0.0f); const float soft = 0.034f*juce::jlimit(1.0f, 3.5f, std::cbrt((203.0f/lens.span(zoom::hz))*(1.4f/lens.span(zoom::level))*(48.0f/lens.span(zoom::tone)))); constexpr float step = 2.0f*reach/(float)m; /*(closer in its cells lie further apart)*/ const int wide = (int)std::ceil(2.6f*soft/step);
            for (int z = 0; z < n; ++z) for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
                const float v = (float)h.blob[(size_t)((z*n + y)*n + x)]; if (v < 5.0f) continue; const float px = X(((float)x + 0.5f)/n), py = Y(((float)y + 0.5f)/n), pz = Z(((float)z + 0.5f)/n); if (px < -0.02f || px > 1.02f || py > 1.02f || py < -0.02f || pz < -0.02f || pz > 1.02f) continue;
                const float a = px - 0.5f, b = py - 0.5f, d = pz - 0.5f, sx = (a*cam.ca + d*cam.sa + reach)/step - 0.5f, sy = (reach - b*cam.cb - (d*cam.ca - a*cam.sa)*cam.sb)/step - 0.5f, k = v/255.0f;
                for (int q = juce::jmax(0, (int)sy - wide); q <= juce::jmin(m - 1, (int)sy + wide + 1); ++q) for (int p = juce::jmax(0, (int)sx - wide); p <= juce::jmin(m - 1, (int)sx + wide + 1); ++p) flat[(size_t)(q*m + p)] += k*std::exp(-(((float)p - sx)*((float)p - sx) + ((float)q - sy)*((float)q - sy))*step*step/(2.0f*soft*soft));
            }
            const float most = greater(*std::max_element(flat.begin(), flat.end()), 1.0e-6f); h.blobImage = juce::Image(juce::Image::ARGB, m, m, true); h.blobTip = {0.5f, 0.5f}; bool top = false; juce::Image::BitmapData px(h.blobImage, juce::Image::BitmapData::writeOnly);
            for (int q = 0; q < m; ++q) for (int p = 0; p < m; ++p) {const float v = flat[(size_t)(q*m + p)]/most, a = juce::jlimit(0.0f, 1.0f, (v - 0.012f)/0.988f); if (a <= 0.0f) continue; if (!top && v > 0.12f) {top = true; h.blobTip = {((float)p + 0.5f)/m, ((float)q + 0.5f)/m};} px.setPixelColour(p, q, c.withAlpha(0.80f*std::pow(a, 0.80f)));}
        }
        const juce::Rectangle<float> onto(cam.mx - reach*cam.s, cam.my - reach*cam.s, 2.0f*reach*cam.s, 2.0f*reach*cam.s);
        if (!names) {juce::Graphics::ScopedSaveState keep(g); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.setOpacity(strength); g.drawImage(h.blobImage, onto); continue;}
        const juce::Point<float> tip(onto.getX() + h.blobTip.x*onto.getWidth(), onto.getY() + h.blobTip.y*onto.getHeight()); const auto f = font(fs*0.88f, true); const float w = f.getStringWidthFloat(h.name) + 4.0f; juce::Rectangle<float> r(tip.x - w*0.5f, tip.y - fs*1.25f, w, fs*1.1f); for (int q = 0; q < 8 && std::any_of(taken.begin(), taken.end(), [&](const auto& t) {return t.intersects(r);}); ++q) r.translate(0.0f, -fs*1.1f); taken.push_back(r);
        g.setFont(f); g.setColour(kBack.withAlpha(0.75f*strength)); for (int q = 0; q < 9; ++q) if (q != 4) g.drawText(h.name, r.translated((float)(q%3 - 1), (float)(q/3 - 1)), juce::Justification::centred, false); g.setColour(c.withAlpha(strength)); g.drawText(h.name, r, juce::Justification::centred, false);
    }
}

//THE DOTS AS A CLOUD (the "cloud" switch): the same part of the music as the dots, as a soft shape like the holds', thicker where more of them are, in the colours of its tone: green at the warm side, blue in the middle, red at the bright one
void AirwindowsMeter::paintCloud(juce::Graphics& g)
{
    constexpr int n = blobSize, m = 96; constexpr float reach = 0.92f, soft = 0.030f, size = 2.0f*reach/(float)m; const Range r = shown(); const bool still = parked(), all = !still && wholeSong(); const int span = r.size(), step = juce::jmax(1, span/6000); std::vector<float> grid((size_t)(n*n*n), 0.0f); float x, y, z, over;
    for (int i = r.from; i < r.to; i += step) {
        const float f = still || all ? 1.0f : mapAge(r.to - 1 - i, span);
        for (int ch = 0; ch < 2; ++ch) { //each dot shared out between the eight cells round it, so the cloud moves smoothly
            if (!cubeDot(mapLog[(size_t)i], ch, x, y, z, over)) continue; const float at[3] = {x*n - 0.5f, y*n - 0.5f, z*n - 0.5f}; int lo[3]; float up[3]; for (int k = 0; k < 3; ++k) {const float v = juce::jlimit(0.0f, (float)n - 1.001f, at[k]); lo[k] = (int)v; up[k] = v - (float)lo[k];}
            for (int c = 0; c < 8; ++c) grid[(size_t)(((lo[2] + (c >> 2 & 1))*n + lo[1] + (c >> 1 & 1))*n + lo[0] + (c & 1))] += f*((c & 1) ? up[0] : 1.0f - up[0])*((c & 2) ? up[1] : 1.0f - up[1])*((c & 4) ? up[2] : 1.0f - up[2]);
        }
    }
    const float top = *std::max_element(grid.begin(), grid.end()); if (top <= 0.0f) return; struct Cell {float a = 0.0f, r = 0.0f, g = 0.0f, b = 0.0f;}; std::vector<Cell> flat((size_t)(m*m)); const int wide = (int)std::ceil(2.4f*soft/size);
    for (int cz = 0; cz < n; ++cz) {
        const float tone = lens.value(zoom::tone, ((float)cz + 0.5f)/n); const juce::Colour ink = juce::Colour(90, 150, 255).interpolatedWith(tone > 0.0f ? juce::Colour(255, 72, 60) : juce::Colour(60, 220, 105), juce::jlimit(0.0f, 1.0f, (std::fabs(tone) - 1.5f)/6.0f));
        for (int cy = 0; cy < n; ++cy) for (int cx = 0; cx < n; ++cx) {
            const float v = grid[(size_t)((cz*n + cy)*n + cx)]/top; if (v < 0.01f) continue; const float a = ((float)cx + 0.5f)/n - 0.5f, b = ((float)cy + 0.5f)/n - 0.5f, d = ((float)cz + 0.5f)/n - 0.5f, sx = (a*cam.ca + d*cam.sa + reach)/size - 0.5f, sy = (reach - b*cam.cb - (d*cam.ca - a*cam.sa)*cam.sb)/size - 0.5f;
            for (int q = juce::jmax(0, (int)sy - wide); q <= juce::jmin(m - 1, (int)sy + wide + 1); ++q) for (int p = juce::jmax(0, (int)sx - wide); p <= juce::jmin(m - 1, (int)sx + wide + 1); ++p) {const float k = v*std::exp(-(((float)p - sx)*((float)p - sx) + ((float)q - sy)*((float)q - sy))*size*size/(2.0f*soft*soft)); Cell& o = flat[(size_t)(q*m + p)]; o.a += k; o.r += k*ink.getFloatRed(); o.g += k*ink.getFloatGreen(); o.b += k*ink.getFloatBlue();}
        }
    }
    float most = 1.0e-6f; for (const Cell& c : flat) most = greater(most, c.a); juce::Image image(juce::Image::ARGB, m, m, true); juce::Image::BitmapData px(image, juce::Image::BitmapData::writeOnly);
    for (int q = 0; q < m; ++q) for (int p = 0; p < m; ++p) {const Cell& c = flat[(size_t)(q*m + p)]; const float a = juce::jlimit(0.0f, 1.0f, (c.a/most - 0.012f)/0.988f); if (a > 0.0f) px.setPixelColour(p, q, juce::Colour::fromFloatRGBA(c.r/c.a, c.g/c.a, c.b/c.a, 0.95f*std::pow(a, 0.52f)));}
    juce::Graphics::ScopedSaveState keep(g); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.setOpacity(1.0f); g.drawImage(image, {cam.mx - reach*cam.s, cam.my - reach*cam.s, 2.0f*reach*cam.s, 2.0f*reach*cam.s});
}

//The space the dots of a hold were in, from its kept grid, or (a hold from before there was one) from its three flat shapes: only where all three have something
void AirwindowsMeter::shapeBlob(Hold& h, const juce::uint8* flat, const juce::uint8* solid)
{
    constexpr int n = blobSize; h.blob.assign((size_t)(n*n*n), 0); h.blobImage = juce::Image();
    for (int z = 0; z < n; ++z) for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
        auto& v = h.blob[(size_t)((z*n + y)*n + x)]; if (solid != nullptr) {v = solid[(z*n + y)*n + x]; continue;}
        auto at = [](int i) {return juce::jlimit(0, holdSize - 1, (int)(((float)i + 0.5f)/n*holdSize));}; const int hx = at(x), hz = at(z), hy = juce::jlimit(0, holdSize - 1, (int)(((float)y + 0.5f)/n*blobTall/holdTall*holdSize)); constexpr int one = holdSize*holdSize;
        v = juce::jmin(flat[hy*holdSize + hx], flat[one + hy*holdSize + hz], flat[2*one + hz*holdSize + hx]);
    }
    std::vector<int> order(h.blob.begin(), h.blob.end()); std::sort(order.rbegin(), order.rend()); float total = 0.0f, sum = 0.0f; for (int v : order) total += (float)v; if (total <= 0.0f) {h.blob.clear(); return;}
    h.blobOver = 1.0f; for (int v : order) {sum += (float)v; if (sum > total*0.76f) break; h.blobOver = greater(v, 1.0f);}
}

//OVER, in the top right corner of slew's picture, for as long as more of what is shown is past the line than in the hits
void AirwindowsMeter::noteOver()
{
    const float share = mapView() && seen.ok && highs.hits > 0 ? seen.share[0] : 0.0f; overOn = share > highs.high*(overOn ? 0.9f : 1.0f) && share > 0.0f; overLit += ((overOn ? 1.0f : 0.0f) - overLit)*0.15f; if (std::fabs(overLit - (overOn ? 1.0f : 0.0f)) < 0.01f) overLit = overOn ? 1.0f : 0.0f;
}

void AirwindowsMeter::paintOver(juce::Graphics& g, juce::Rectangle<float> area, float fs, float strength) const
{
    const float a = overLit*strength, size = juce::jlimit(fs*1.05f, fs*2.0f, area.getWidth()/16.0f); if (a < 0.01f || area.getWidth() < fs*6.0f) return; const auto r = area.reduced(size*0.55f, size*0.35f).withHeight(size*1.3f);
    g.setFont(font(size, true)); g.setColour(kBack.withAlpha(0.6f*a)); for (int q = 0; q < 9; ++q) if (q != 4) g.drawText("OVER", r.translated((float)(q%3 - 1)*1.3f, (float)(q/3 - 1)*1.3f), juce::Justification::topRight, false); g.setColour(kYellow.withAlpha(a)); g.drawText("OVER", r, juce::Justification::topRight, false);
}

//THE READOUTS: the numbers in one place, all for the part that is shown. The four colours of the dots, the three spreads against the hits of your years and genre, the time slider, and the tone over that time.
void AirwindowsMeter::paintReadouts(juce::Graphics& g, const Layout& l)
{
    sliderBox = {}; const auto r = l.slot[4].toFloat(); const bool large = look.main == 4; const float fs = large ? l.fs*juce::jlimit(1.0f, 2.1f, lesser(r.getWidth()/(l.fs*27.0f), (r.getHeight() - (float)l.headH)/(l.fs*20.0f))) : l.fs; if (r.getWidth() < fs*9.0f || r.getHeight() < fs*6.0f) return; /*(in the big place everything is bigger)*/ const Range at = shown(); const bool still = parked(), whole = wholeSong(); const float secs = shownSeconds();
    g.setColour(kPanelDark); g.fillRect(r); g.setColour(kPanel); g.fillRect(r.withHeight((float)l.headH)); g.setColour(kText); g.setFont(font(l.fs, true)); g.drawText("readouts", r.withHeight((float)l.headH).withTrimmedLeft(l.fs*1.7f), juce::Justification::centredLeft, false);
    paintSwap(g, l, 4); hits.push_back({large ? l.slot[4].withHeight(l.headH) : l.slot[4], hitSwap + 4});
    auto clock = [](float s) {const int t = (int)s; return juce::String(t/60) + ":" + juce::String(t%60).paddedLeft('0', 2);}; auto length = [&](float s) {return s < 9.95f ? juce::String(s, 1).replace(".0", "") + " s" : s < 59.5f ? juce::String(juce::roundToInt(s)) + " s" : clock(s);};
    //what fits: first the words under the bars go, then the strip
    const float x0 = r.getX() + fs*0.7f, x1 = r.getRight() - fs*0.7f, w = x1 - x0, room = r.getHeight() - (float)l.headH - fs*0.5f; bool words = true, strip = true; auto need = [&] {return fs*(3.95f + 0.6f + 3.0f*(words ? 1.95f : 1.35f) + 1.7f + (strip ? 4.0f : 0.0f));};
    if (room < need()*0.77f) words = false; if (room < need()*0.77f) strip = false; const float e = fs*juce::jlimit(0.6f, 1.12f, room/need()), size = lesser(fs*0.9f, e*0.95f); float y = r.getY() + (float)l.headH + fs*0.35f;
    auto text = [&](const juce::String& t, float x, float cy, float ww, juce::Justification j, juce::Colour c, float s, bool bold = false) {g.setColour(c); g.setFont(font(s, bold)); g.drawFittedText(t, juce::Rectangle<float>(x, cy - s*0.75f, ww, s*1.5f).toNearestInt(), j, 1, 0.7f);};
    const juce::Colour ink[4] = {kYellow, juce::Colour(255, 90, 72), juce::Colour(90, 155, 255), juce::Colour(75, 215, 110)};
    { //how much of it is which colour, lying down as on the slew map (his wish): warm on the left, then balanced, bright, and what is over the line on the far right. "low" or "high" only where most hits are not
        static const char* const name[4] = {"over", "bright", "balanced", "warm"}; const float h = e*0.85f, top = y + e*0.05f; g.setColour(kRail); g.fillRect(x0, top, w, h); float from = x0;
        float mid[4] = {}, wide[4] = {}, half[4] = {}; juce::String said[4], word[4]; const float big = size*1.22f, gap = size*0.55f; //each number stands under its own colour, joined to it by a line: under a long blue part nothing but "balanced" may be taken for blue
        for (int i = 0; i < 4; ++i) {
            const int k = 3 - i; wide[i] = seen.ok ? seen.share[k]*w : w*0.25f; mid[i] = from + wide[i]*0.5f; if (seen.ok && wide[i] >= 0.3f) {const float shown = k == 0 ? greater(wide[i], 2.0f) : wide[i]; g.setColour(ink[k]); g.fillRect(k == 0 ? x1 - shown : from, top, greater(shown - (k == 0 ? 0.0f : 1.0f), 1.0f), h);} from += wide[i];
            const float v = seen.share[k]*100.0f; said[i] = !seen.ok ? juce::String("-") : v > 0.0f && v < 0.95f ? "<1%" : juce::String(juce::roundToInt(v)) + "%"; int side = 0;
            if (seen.ok && zones.hits > 0) {if (k == 0) side = overOn ? 1 : 0; else {const auto z = zones.of(k == 1 ? hitzones::bright : k == 2 ? hitzones::balanced : hitzones::warm, secs, whole); const float q = k == 1 ? seen.share[0] + seen.share[1] : seen.share[k]; side = q < z.low ? -1 : q > z.high ? 1 : 0;}}
            word[i] = side < 0 ? "low" : side > 0 ? "high" : ""; const float number = font(big, true).getStringWidthFloat(said[i]) + (word[i].isEmpty() ? 0.0f : font(size*0.9f).getStringWidthFloat(word[i]) + size*0.3f); half[i] = greater(number, font(size*0.92f).getStringWidthFloat(name[k]))*0.5f + 1.0f;
        }
        float want[4]; for (int i = 0; i < 4; ++i) want[i] = greater(mid[i], i == 0 ? x0 + half[0] : want[i - 1] + half[i - 1] + half[i] + gap); for (int i = 3; i >= 0; --i) want[i] = lesser(want[i], i == 3 ? x1 - half[3] : want[i + 1] - half[i + 1] - half[i] - gap); //side by side, as near to their colours as they fit
        const float join = e*0.5f, cy = top + h + join + e*0.72f, under = cy + e*1.0f;
        for (int i = 0; i < 4; ++i) { //(they glide, so nothing twitches while the music plays)
            const int k = 3 - i; float& f = shareAt[i]; const float to = (want[i] - x0)/w; f = f < 0.0f || !seen.ok || std::fabs(f - to) > 0.5f ? to : f + (to - f)*0.15f; const float at = juce::jlimit(x0 + half[i], x1 - half[i], x0 + f*w); juce::Path p; p.startNewSubPath(k == 0 ? lesser(mid[i], x1 - 1.0f) : mid[i], top + h); p.lineTo(k == 0 ? lesser(mid[i], x1 - 1.0f) : mid[i], top + h + join*0.35f); p.lineTo(at, top + h + join); if (seen.ok) {g.setColour(ink[k].withAlpha(0.75f)); g.strokePath(p, juce::PathStrokeType(greater(1.0f, l.u*1.1f)));}
            const float numW = font(big, true).getStringWidthFloat(said[i]), wordW = word[i].isEmpty() ? 0.0f : font(size*0.9f).getStringWidthFloat(word[i]) + size*0.3f, from2 = at - (numW + wordW)*0.5f;
            text(said[i], from2 - 1.0f, cy, numW + 3.0f, juce::Justification::centredLeft, seen.ok ? ink[k] : kSoft, big, true); if (wordW > 0.0f) text(word[i], from2 + numW + size*0.25f, cy + size*0.08f, wordW + 2.0f, juce::Justification::centredLeft, juce::Colours::white, size*0.9f);
            text(name[k], at - half[i] - 2.0f, under, half[i]*2.0f + 4.0f, juce::Justification::centred, seen.ok ? ink[k].interpolatedWith(kSoft, 0.35f) : kSoft, size*0.92f);
        }
        y += e*3.95f; g.setColour(kRail); g.fillRect(x0, std::floor(y), w, 1.0f); y += e*0.35f;
    }
    { //how wide the cloud is, the same way round as the swing bars: foundation in octaves, punch in dB (a tall cloud is dynamic, so it is on the left), tone by how far warm and bright lie apart. The grey part is where most hits are. The words follow the
      //swing bars in the headers, so the two never disagree: "less than most hits" is not "squashed" (his Marvellous, 1 Jan 2027: a cloud 5.5 dB tall)
        struct Bar {int name, zone; float v, lo, hi; bool turned; const char *low, *high, *unit; int places, side;}; auto lean = [&](int k) {return litNow(k) > 0.35f ? leanNow(k) : 0;};
        const Bar bars[3] = {{0, hitzones::hz, seen.oct, 0.4f, 4.6f, false, kLow[0], kHigh[0], " oct", 1, lean(0)}, {1, hitzones::db, seen.dB, 0.0f, 24.0f, true, kLow[1], kHigh[1], " dB", 1, lean(1)}, {3, hitzones::tone, seen.tone, 3.0f, 26.0f, false, "even", "varied", " dB", 1, toneLit > 0.35f ? toneSide : 0}};
        const float row = e*(words ? 1.95f : 1.35f), nameW = lesser(fs*5.9f, w*0.28f), valueW = lesser(fs*4.9f, w*0.25f), bx = x0 + nameW, bw = w - nameW - valueW, h = greater(3.0f, fs*0.34f);
        for (const Bar& b : bars) {
            const float cy = y + e*0.62f; auto X = [&](float v) {const float f = juce::jlimit(0.0f, 1.0f, (v - b.lo)/(b.hi - b.lo)); return bx + (b.turned ? 1.0f - f : f)*bw;}; text(names[b.name], x0, cy, nameW - fs*0.3f, juce::Justification::centredLeft, kSoft, size);
            g.setColour(kRail.brighter(0.12f)); g.fillRoundedRectangle(bx, cy - h*0.5f, bw, h, h*0.5f); const int side = b.side; //-1 the left word, 1 the right one
            if (zones.hits > 0) {const auto z = zones.of(b.zone, secs, whole); const float p = X(z.low*cloudWide), q = X(z.high*cloudWide); g.setColour(juce::Colour(112, 121, 140)); g.fillRect(lesser(p, q), cy - h*0.5f, std::fabs(q - p), h);}
            if (seen.ok) {const float d = fs*0.42f; g.setColour(juce::Colours::white); g.fillEllipse(X(b.v) - d, cy - d, d*2.0f, d*2.0f);}
            text(seen.ok ? juce::String(b.v, b.places) + b.unit : juce::String("-"), x1 - valueW, cy, valueW, juce::Justification::centredRight, juce::Colours::white, size, true);
            if (words) for (int s : {-1, 1}) text(s < 0 ? b.low : b.high, s < 0 ? bx : bx + bw*0.5f, cy + e*0.85f, bw*0.5f, s < 0 ? juce::Justification::centredLeft : juce::Justification::centredRight, side == s ? juce::Colours::white : kSoft.withAlpha(0.65f), size*0.86f, side == s);
            y += row;
        }
        y += e*0.1f;
    }
    { //the time: drag for any length, double-click = the usual, Shift = finer
        const float cy = y + e*0.75f, labelW = lesser(fs*6.4f, w*0.4f), bw = w - labelW - fs*0.6f, px = x0 + bw*timeAt(), d = fs*0.5f, h = greater(3.0f, fs*0.3f); sliderBox = {x0, cy - h*0.5f, bw, h}; g.setColour(kRail.brighter(0.12f)); g.fillRoundedRectangle(sliderBox, h*0.5f); g.setColour(juce::Colour(112, 121, 140)); g.fillRoundedRectangle(x0, cy - h*0.5f, px - x0, h, h*0.5f); g.setColour(juce::Colours::white); g.fillEllipse(px - d, cy - d, d*2.0f, d*2.0f);
        text(still ? clock(secOf(at.from)) + " to " + clock(secOf(at.to - 1)) : whole ? juce::String("whole song") : look.len == 0 && trailInBars() ? "last " + trailText().fromFirstOccurrenceOf(": ", false, false) : "last " + length((float)focusSpan()*1881.0f/44100.0f), x1 - labelW, cy, labelW, juce::Justification::centredRight, still ? kYellow : juce::Colours::white, size, true);
        hits.push_back({sliderBox.expanded(d, e*0.75f).toNearestInt(), hitSlider}); y += e*1.7f;
    }
    if (!strip || at.size() == 0) return;
    { //the tone over that time: taller = brighter, in the dots' colours. Close up every moment has its own block, over the whole song each pixel is the average of what it covers
        const float under = e*1.15f, bottom = r.getBottom() - fs*0.35f - under, h = bottom - y - e*0.1f, top = bottom - h; if (h < fs) return; const int cols = (int)w, n = at.size(); const Across ac = whole ? across() : Across(); const float quiet = usualLoud - 9.0f; g.setColour(juce::Colour(17, 20, 26)); g.fillRect(x0, top, (float)cols, h);
        for (int c = 0; c < cols; ++c) {
            const int a = at.from + (int)((juce::int64)c*n/cols), b = juce::jmax(a + 1, at.from + (int)((juce::int64)(c + 1)*n/cols)); double sum = 0.0, all = 0.0; int counted = 0; for (int i = a; i < b && i < at.to; ++i) {const MapWin& q = mapLog[(size_t)i]; if (q.kind == 0) continue; sum += q.lean; all += 1.0; counted += i >= ac.from && i < ac.to && q.loud > quiet;} if (all <= 0.0) continue;
            const float t = (float)(sum/all); g.setColour(juce::Colour(84, 138, 240).interpolatedWith(t > 0.0f ? juce::Colour(240, 70, 60) : juce::Colour(58, 200, 100), lesser(std::fabs(t)/5.0f, 1.0f)).withAlpha(whole && counted*2 < b - a ? 0.28f : 1.0f));
            const float tall = h*juce::jlimit(0.06f, 1.0f, (t + 12.0f)/24.0f); g.fillRect(x0 + (float)c, bottom - tall, 1.0f, tall);
        }
        const float cy = bottom + under*0.55f;
        if (!whole) {const auto len = length(secs); text(still ? clock(secOf(at.from)) : len + " ago", x0, cy, w*0.5f, juce::Justification::centredLeft, kSoft.withAlpha(0.65f), size*0.86f); text(still ? clock(secOf(at.to - 1)) : juce::String("now"), x0 + w*0.5f, cy, (float)cols - w*0.5f, juce::Justification::centredRight, kSoft.withAlpha(0.65f), size*0.86f);}
        else {
            const auto z = zones.at[hitzones::across][3]; const int side = ac.dB < 0.0f || zones.hits == 0 ? 0 : ac.dB < z.low ? -1 : ac.dB > z.high ? 1 : 0; text("across the song", x0, cy, w*0.5f, juce::Justification::centredLeft, kSoft, size);
            if (side != 0) text(side < 0 ? "low" : "high", x1 - fs*7.4f, cy, fs*2.9f, juce::Justification::centredRight, juce::Colours::white, size*0.92f); text(ac.dB < 0.0f ? juce::String("-") : juce::String(ac.dB, 1) + " dB", x1 - fs*4.2f, cy, fs*4.2f, juce::Justification::centredRight, juce::Colours::white, size, true);
        }
    }
}

//THE FOCUS WINDOW in punch. Its ends make it wider or narrower, its middle moves it through the music, a drag anywhere else in punch marks a new part
void AirwindowsMeter::paintFocus(juce::Graphics& g, const Layout& l)
{
    if (punchBox.isEmpty() || mapLog.empty()) return; const float fs = l.fs, u = l.u; const bool still = parked(); const auto pieces = focusBox(); const float bar = greater(1.0f, u*(still ? 2.0f : 1.4f)), grip = greater(4.0f, u*7.0f);
    if (still) {juce::Graphics::ScopedSaveState keep(g); for (const auto& p : pieces) g.excludeClipRegion(p.first.toNearestInt()); g.setColour(kBack.withAlpha(0.62f)); g.fillRect(punchBox);}
    const juce::Colour ink = juce::Colours::white.withAlpha(still ? 1.0f : 0.6f); juce::Rectangle<float> last;
    for (const auto& [box, ends] : pieces) {
        g.setColour(ink); g.fillRect(box.withHeight(bar)); g.fillRect(box.withTop(box.getBottom() - bar)); if (still) {const float y = (float)l.balY, h = (float)l.balH; if (ends & 1) g.fillRect(box.getX(), y, bar, h); if (ends & 2) g.fillRect(box.getRight() - bar, y, bar, h);}
        hits.push_back({box.toNearestInt(), hitFocus}); if (last.isEmpty() || (ends & 2)) last = box;
    }
    for (const auto& [box, ends] : pieces) for (int e = 0; e < 2; ++e) if (ends & (1 << e)) {
        const float x = e == 0 ? box.getX() : box.getRight(), h = lesser(box.getHeight()*0.34f, fs*2.6f); g.setColour(ink); g.fillRect(e == 0 ? x : x - bar, box.getY(), bar, box.getHeight()); g.fillRoundedRectangle(x - grip*0.5f, box.getCentreY() - h*0.5f, grip, h, grip*0.4f);
        hits.push_back({juce::Rectangle<float>(e == 0 ? x - grip*1.3f : x - grip*0.4f, box.getY(), grip*1.7f, box.getHeight()).toNearestInt(), e == 0 ? hitFocusLeft : hitFocusRight});
    }
    if (still) { //(once the music has written over that part of punch the cube still shows it, and only the way back is left here)
        const float w = fs*7.4f, h = fs*1.6f; float x = last.isEmpty() ? punchBox.getRight() - w - fs*0.4f : last.getRight() + fs*0.9f; if (x + w > punchBox.getRight()) x = last.getX() - w - fs*0.9f; const juce::Rectangle<float> r(juce::jmax(punchBox.getX() + 2.0f, x), punchBox.getY() + fs*0.4f, w, h);
        g.setColour(kBack.withAlpha(0.95f)); g.fillRoundedRectangle(r, 3.0f); g.setColour(kYellow); g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f); g.setFont(font(fs*0.88f, true)); g.drawText("back to live", r, juce::Justification::centred, false); hits.push_back({r.toNearestInt(), hitLive});
    }
}
