//THE CUBE VIEW (viewMode 4), part of MeterView.cpp: the three maps as the sides of one box (Hz across, dB up, tone deep), the same three as equal squares beside it, the readouts, and punch along the bottom as the
//timeline, with THE FOCUS window that says which part of the music all of them show. Nothing here changes a score or a grade.

void AirwindowsMeter::layoutCube(Layout& l) const
{
    const float u = l.u, fs = l.fs; auto px = [u](float v) {return (int)std::round(v*u);};
    const int gap = juce::jmax(3, px(5)), tuneRow = tuneOpen ? px(18) : 0, top = 2; const bool p = (mapFolded & 2) == 0;
    l.cube = true; l.wide = false; l.balY = top; l.balH = px(32); l.stripY = top + l.balH + 1; l.stripH = juce::jmax(8, px(14)); l.headH = juce::jmax((int)std::round(fs*1.7f), px(26)); l.axisH = (int)std::round(fs*1.5f); l.labW = fs*4.9f;
    l.holdH = juce::jmax(12, (int)std::round(fs*1.75f)); l.holdY = l.stripY + l.stripH + juce::jmax(2, gap/2);
    const int from = l.holdY + l.holdH + gap, room = l.rulerY - from, bar = p ? 0 : px(30), cloud = p ? (int)((float)room*0.23f) : 0, below = l.headH + tuneRow + bar + cloud, tall = juce::jmax(20, room - below - gap), wide = l.x1 - 2;
    //beside the cube two by two (the fourth place has the readouts), or under it in a row: whichever draws more
    const int lab = (int)std::ceil(l.labW), extra = l.headH + tuneRow + l.axisH, beside = juce::jmin((tall - gap)/2 - extra, (int)((float)wide*0.55f - (float)(2*gap))/2 - lab), under = juce::jmin((wide - 2*gap)/3 - lab, tall/2 - extra);
    auto area = [](int cube, int side) {return (double)cube*cube + 3.0*side*side;};
    const int leftW = wide - 2*(juce::jmax(10, beside) + lab) - 2*gap, overH = tall - (juce::jmax(10, under) + extra) - gap;
    juce::Rectangle<int> big, small[3];
    if (area(juce::jmin(leftW, tall), beside) >= area(juce::jmin(wide, overH), under)) {
        const int s = juce::jmax(10, beside), w = s + lab, h = s + extra, x1 = 2 + leftW + gap, x2 = x1 + w + gap, y2 = from + tall - h; big = {2, from, leftW, tall};
        small[0] = {x1, from, w, h}; small[1] = {x2, from, w, h}; small[2] = {x1, y2, w, h}; l.readouts = {x2, y2, w, h};
    } else {
        const int s = juce::jmax(10, under), h = s + extra, y = from + overH + gap; big = {2, from, wide, overH};
        for (int i = 0; i < 3; ++i) {const int a = 2 + i*(wide + gap)/3; small[i] = {a, y, (wide - 2*gap)/3, h};}
        const int w = (int)std::round(fs*17.0f); if (wide - w > overH*11/10) {l.readouts = big.removeFromRight(w); big.removeFromRight(gap);}
    }
    for (int i = 0; i < 4; ++i) l.slot[i] = i == look.main ? big : i == 0 ? small[look.main - 1] : small[i - 1]; //(the cube takes the place of the one that is big)
    for (int k = 0; k < 3; ++k) {
        auto& s = l.sec[k]; s.barH = 0; s.railH = l.headH; s.tuneH = tuneRow;
        if (k == 1) {s.headX = 2; s.x0 = l.x0; s.x1 = l.x1; s.map = false; s.open = p; s.railY = from + tall + gap; s.tuneY = s.railY + s.railH; s.barY = s.tuneY + tuneRow; s.barH = bar; s.dataY = s.barY + bar; s.dataH = cloud; continue;}
        const auto& r = l.slot[k == 0 ? 1 : 2]; s.headX = r.getX(); s.x0 = juce::jmin(r.getX() + (int)std::round(fs*(k == 0 ? 7.6f : 4.6f)), r.getRight() - 20); s.x1 = r.getRight(); s.map = s.open = true; s.railY = r.getY(); s.tuneY = s.railY + s.railH; s.barY = s.tuneY + tuneRow; s.dataY = s.barY; s.dataH = juce::jmax(1, r.getHeight() - extra);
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
        if (std::abs(dx) > 3) pressPause = false; if (pressPause) return;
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

AirwindowsMeter::CubeStats AirwindowsMeter::measureCube(Range r, bool withLine) const
{
    CubeStats out; const int step = juce::jmax(1, r.size()/6000); double s[6] = {}, q[6] = {}; int n = 0, music = 0, past = 0; std::array<double, lineSteps> w{}, wx{}, wxx{}; const float blue = 40.0f*std::log10(0.945433426957143f), cell = (pitchMost - pitchLow)/(float)(lineSteps - 1);
    for (int i = r.from; i < r.to; i += step) {
        const MapWin& win = mapLog[(size_t)i]; if (greater(win.peak[0], win.peak[1])*win.lift >= 0.1f) {++music; if (20.0f*std::log10(greater(greater(win.slew[0], win.slew[1])*2.25f, 1.0e-9f)) >= win.limit + highsLine()) ++past;}
        for (int ch = 0; ch < 2; ++ch) {
            MapDot a, b; if (win.peak[ch]*win.lift < 0.0316f || !mapDot(win, ch, 0, a) || !mapDot(win, ch, 1, b)) continue; const float dB = 40.0f*std::log10(win.peak[ch]);
            const double v[6] = {a.pitch, a.tall, b.x, std::log2((double)hzOf(a.pitch)), dB, (double)(b.over - dB - blue)}; for (int k = 0; k < 6; ++k) {s[k] += v[k]; q[k] += v[k]*v[k];} ++n;
            if (withLine) {const auto c = (size_t)juce::jlimit(0, lineSteps - 1, juce::roundToInt((a.pitch - pitchLow)/cell)); w[c] += 1.0; wx[c] += v[2]; wxx[c] += v[2]*v[2];}
        }
    }
    out.count = n; if (music >= 23) out.highs = (float)past/(float)music; if (n < 24) return out; //(half a second)
    float sd[6]; for (int k = 0; k < 6; ++k) {s[k] /= n; sd[k] = (float)std::sqrt(juce::jmax(0.0, q[k]/n - s[k]*s[k]));}
    out.pitch = (float)s[0]; out.tall = (float)s[1]; out.x = (float)s[2]; out.tone = (float)s[5]; out.sdPitch = sd[0]; out.sdTall = sd[1]; out.sdX = sd[2]; out.oct = sd[3]; out.dB = sd[4]; out.toneSd = sd[5]; out.volume = sd[3]*sd[4]*sd[5]; out.ok = true;
    if (withLine) for (int c = 0; c < lineSteps; ++c) { //smoothed along the Hz scale
        double a = 0.0, b = 0.0, d = 0.0; for (int k = -7; k <= 7; ++k) if (c + k >= 0 && c + k < lineSteps) {const double g = std::exp(-0.5*(double)(k*k)*cell*cell/49.0); a += g*w[(size_t)(c + k)]; b += g*wx[(size_t)(c + k)]; d += g*wxx[(size_t)(c + k)];}
        if (a < juce::jmax(2.0, n*0.006)) continue; out.on[(size_t)c] = true; out.line[(size_t)c] = (float)(b/a); out.thick[(size_t)c] = (float)std::sqrt(juce::jmax(0.0, d/a - b*b/(a*a)));
    }
    return out;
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

//Under the balance bar: the cube over time. Colour = the average tone of the 4 seconds up to there (green warm, blue balanced, red bright), the line = the volume of the box (up = more variety)
void AirwindowsMeter::paintStrip(juce::Graphics& g, const Layout& l)
{
    const int cols = columns(); const float y = (float)l.stripY, h = (float)l.stripH, fs = l.fs, centre = lab.toneCentre + (tune[18] - 0.5f)*2.0f*lab.toneRange; g.setColour(kBack); g.fillRect((float)l.x0, y, (float)(l.x1 - l.x0), h); juce::Path line; bool on = false;
    for (int c = 0; c < cols; ++c) {
        const float v = stripBox[(size_t)c]; if (timeSec[(size_t)c] < 0.0 || v < 0.0f || c == (int)dataPosition) {on = false; continue;}
        const float t = stripTone[(size_t)c] - centre; g.setColour(juce::Colour(84, 138, 240).interpolatedWith(t > 0.0f ? juce::Colour(240, 70, 60) : juce::Colour(58, 200, 100), lesser(std::fabs(t)/10.0f, 1.0f))); g.fillRect((float)(l.x0 + c), y, 1.0f, h);
        const float up = juce::jlimit(0.0f, 1.0f, (std::log10(greater(v, 0.05f)) + 0.5f)/2.5f), yy = y + h - 2.0f - up*(h - 4.0f), xx = (float)(l.x0 + c) + 0.5f; if (on) line.lineTo(xx, yy); else line.startNewSubPath(xx, yy); on = true; //(0.3 to 100, each step of ten the same height)
    }
    g.setColour(juce::Colour(12, 14, 18)); g.strokePath(line, juce::PathStrokeType(greater(1.2f, l.u*1.5f)));
    g.setColour(kPanel); g.fillRect(2.0f, y, (float)l.x0 - 2.0f, h); g.setColour(kSoft); g.setFont(font(lesser(fs*0.85f, h*0.95f))); g.drawText("cube", juce::Rectangle<float>(fs*1.7f, y, (float)l.x0 - fs*1.7f, h), juce::Justification::centredLeft, false);
}

//The tone line on the flat map: white, as thick as the tone varies at that place
void AirwindowsMeter::paintToneLine(juce::Graphics& g, juce::Rectangle<float> area, float u) const
{
    juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(area.toNearestInt()); const float cell = (pitchMost - pitchLow)/(float)(lineSteps - 1);
    auto X = [&](int c) {return area.getX() + (float)c*cell/(pitchTop - pitchLow)*area.getWidth();}; auto Y = [&](float v) {return area.getBottom() - v*area.getHeight();};
    for (int c = 0; c < lineSteps;) {
        if (!seen.on[(size_t)c]) {++c; continue;} int e = c; while (e + 1 < lineSteps && seen.on[(size_t)(e + 1)]) ++e; juce::Path band, line;
        for (int i = c; i <= e; ++i) {const float y = Y(seen.line[(size_t)i] + seen.thick[(size_t)i]*0.5f); if (i == c) band.startNewSubPath(X(i), y); else band.lineTo(X(i), y); if (i == c) line.startNewSubPath(X(i), Y(seen.line[(size_t)i])); else line.lineTo(X(i), Y(seen.line[(size_t)i]));}
        for (int i = e; i >= c; --i) band.lineTo(X(i), Y(seen.line[(size_t)i] - seen.thick[(size_t)i]*0.5f)); band.closeSubPath();
        g.setColour(juce::Colours::white.withAlpha(0.28f)); g.fillPath(band); g.setColour(juce::Colours::white.withAlpha(0.95f)); g.strokePath(line, juce::PathStrokeType(greater(1.4f, u*2.0f), juce::PathStrokeType::curved)); c = e + 1;
    }
}

void AirwindowsMeter::paintCube(juce::Graphics& g, const Layout& l)
{
    const auto panel = l.slot[0]; const float fs = l.fs, u = l.u; const bool big = look.main == 0; if (panel.getWidth() < 40 || panel.getHeight() < 40) return;
    auto text = [&](const juce::String& t, juce::Rectangle<float> r, juce::Justification j, juce::Colour c, float size, bool bold = false) {g.setColour(c); g.setFont(font(size, bold)); g.drawText(t, r, j, false);};
    {
        const auto head = panel.withHeight(l.headH).toFloat(); g.setColour(kPanel); g.fillRect(head); if (!big) paintSwap(g, l, 0); const int face = faceNow(); text(face > 0 ? "cube:" : "cube", head.withTrimmedLeft(big ? fs*0.6f : fs*1.7f), juce::Justification::centredLeft, kText, fs, true);
        if (face > 0) text(face == 1 ? kName[0] : face == 2 ? kName[2] : "Hz v tone", head.withTrimmedLeft(big ? fs*4.2f : fs*5.0f), juce::Justification::centredLeft, face == 1 ? kSection[0].brighter(0.35f) : face == 2 ? kSection[2].brighter(0.35f) : juce::Colours::white, fs*1.05f, true); //(turned to one side: which one it is)
        hits.push_back({panel.withHeight(l.headH), big ? (int)hitTurn : (int)hitSwap});
        if (big) {
            float x = head.getRight() - fs*0.4f; auto pill = [&](const juce::String& t, float w, bool on, int id) { //the switches
                const juce::Rectangle<float> r(x - w, head.getY() + head.getHeight()*0.14f, w, head.getHeight()*0.72f); g.setColour(on ? juce::Colour(74, 82, 97) : kPanelDark); g.fillRoundedRectangle(r, 3.0f); text(t, r, juce::Justification::centred, on ? juce::Colours::white : kSoft.withAlpha(0.7f), fs*0.85f, on); hits.push_back({r.toNearestInt(), id}); x -= w + fs*0.4f;};
            const bool turned = std::fabs(look.yaw - CubeLook().yaw) > 0.1f || std::fabs(look.pitch - CubeLook().pitch) > 0.1f;
            pill("corner view", fs*6.4f, turned, hitStraight); pill("red area", fs*5.4f, (look.show & 2) != 0, hitRed); pill("white lines", fs*6.6f, (look.show & 1) != 0, hitLines);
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
    const juce::Colour grid = kEdge.withAlpha(0.20f), mid(140, 185, 255), low(105, 235, 135), high(255, 125, 115); const float blue = juce::jlimit(0.0f, 1.0f, toneAt(tune[18]));
    auto level = [&](float dB) {return (std::pow(10.0f, dB/40.0f) - mapBottom)/(mapTop - mapBottom);}; auto hzAt = [&](float pitch) {return (pitch - pitchLow)/(pitchTop - pitchLow);};
    static constexpr int marks[] = {24, 18, 12, 6, 0, -6, -12, -18, -24, -36, -60}; struct Mark {const char* t; float pitch;}; static const Mark hz[] = {{"20 Hz", pitchLow}, {"60", 48.8f}, {"100", 69.0f}, {"200", 96.0f}, {"500", 122.0f}, {"1 kHz", 142.5f}, {"2k", 159.0f}, {"5k", 177.0f}, {"10k", 191.0f}};
    for (int dB : marks) if (const float y = level((float)dB); y > 0.0f && y < 1.0f) {line(0, y, zw, 1, y, zw, grid); line(xw, y, 0, xw, y, 1, grid);}
    for (const Mark& m : hz) if (const float x = hzAt(m.pitch); x > 0.0f && x < 1.0f) {line(x, 0, zw, x, 1, zw, grid); line(x, 0, 0, x, 0, 1, grid);}
    line(xw, 0, blue, xw, 1, blue, mid.withAlpha(0.35f)); line(0, 0, blue, 1, 0, blue, mid.withAlpha(0.35f));
    //THE HOLDS on their walls
    for (int m = 0; m < maps; ++m) {
        if (sees[m] < 0.02f) continue; auto on = [&](float across, float up) {return m == 0 ? cam.at(across, up, zw) : m == 1 ? cam.at(xw, up, across) : cam.at(across, 0.0f, up);};
        const auto o = on(0, 1), p = on(1, 1) - o, q = on(0, 0) - o; const juce::AffineTransform plane(p.x, q.x, o.x, p.y, q.y, o.y); juce::Graphics::ScopedSaveState wall(g); g.reduceClipRegion(m == 0 ? front : m == 1 ? side : ground);
        for (int i = 0; i < holdMost; ++i) if (const Hold& hold = holds[(size_t)i]; hold.used() && hold.shown && !hold.shape[m].isEmpty()) {juce::Path e = hold.shape[m]; e.applyTransform(holdOnto(hold, m, {0.0f, 0.0f, 1.0f, 1.0f}).followedBy(plane)); g.setColour(kHold[i].withAlpha(0.12f*sees[m])); g.fillPath(e); g.setColour(kHold[i].withAlpha(0.9f*sees[m])); g.strokePath(e, juce::PathStrokeType(greater(1.0f, u*1.4f)));}
    }
    paintBlobs(g, 1.0f - juce::jmax(seesFront, seesSide, seesTop), fs, false);
    //THE DOTS
    struct Spot {float deep, r, alpha; juce::Point<float> p; juce::Colour c; bool past;}; const Range r = shown(); const bool still = parked(), all = !still && focusSpan() == 0; const int span = r.size(), step = juce::jmax(1, span/2500); const float k = cam.s/330.0f; std::vector<Spot> spots; spots.reserve((size_t)(2*span/step + 2));
    for (int i = r.from; i < r.to; i += step) {
        const float f = still ? 0.5f : all ? greater(mapAge(r.to - 1 - i, 47), 0.12f) : mapAge(r.to - 1 - i, span); float x[2], y[2], z[2], over[2]; bool drawn = false;
        for (int ch = 0; ch < 2; ++ch) {
            const MapWin& win = mapLog[(size_t)i]; if (!cubeDot(win, ch, x[ch], y[ch], z[ch], over[ch])) continue; if (drawn && std::fabs(x[0] - x[1]) + std::fabs(y[0] - y[1]) + std::fabs(z[0] - z[1]) < 0.006f) continue; drawn = true;
            const juce::Colour c = winColour(win, ch, over[ch]); const float deep = cam.deep(x[ch], y[ch], z[ch]); spots.push_back({deep, (1.8f + 3.6f*f)*k*(1.05f - 0.35f*deep), 0.12f + 0.85f*f, cam.at(x[ch], y[ch], z[ch]), c, over[ch] > 0.0f});
        }
    }
    std::sort(spots.begin(), spots.end(), [](const Spot& p, const Spot& q) {return p.deep > q.deep;}); auto dots = [&](int which) {for (const Spot& s : spots) if (which < 0 || s.past == (which == 1)) {g.setColour(s.c.withAlpha(s.alpha)); g.fillEllipse(s.p.x - s.r, s.p.y - s.r, s.r*2.0f, s.r*2.0f);}};
    //THE TONE LINE on the ground
    if ((look.show & 1) && seen.ok && cam.sb > 0.05f) {
        const float cell = (pitchMost - pitchLow)/(float)(lineSteps - 1)/(pitchTop - pitchLow); auto at = [&](int c, float off) {return cam.at(lesser((float)c*cell, 1.0f), 0.0f, juce::jlimit(0.0f, 1.0f, seen.line[(size_t)c] + off*seen.thick[(size_t)c]));};
        for (int c = 0; c < lineSteps;) {
            if (!seen.on[(size_t)c]) {++c; continue;} int e = c; while (e + 1 < lineSteps && seen.on[(size_t)(e + 1)] && (float)e*cell < 1.0f) ++e; juce::Path band, way;
            for (int i = c; i <= e; ++i) {if (i == c) {band.startNewSubPath(at(i, 0.5f)); way.startNewSubPath(at(i, 0.0f));} else {band.lineTo(at(i, 0.5f)); way.lineTo(at(i, 0.0f));}} for (int i = e; i >= c; --i) band.lineTo(at(i, -0.5f)); band.closeSubPath();
            g.setColour(juce::Colours::white.withAlpha(0.25f)); g.fillPath(band); g.setColour(juce::Colours::white.withAlpha(0.9f)); g.strokePath(way, juce::PathStrokeType(greater(1.2f, k*1.7f))); c = e + 1; if ((float)c*cell >= 1.0f) break;
        }
    }
    //THE RED AREA as a curved sheet: past it the slew goes over full scale, whatever the Hz. Behind it the sheet where the hits' highs reach
    auto sheet = [&](float over, juce::Colour ink, float strength, bool wallToo) {
        std::vector<juce::Point<float>> way; const float unit = 40.0f*std::log10(0.945433426957143f); for (int i = 0; i <= 96; ++i) {const float z = (float)i/96.0f, y = level(over - unit - (z*2.0f - 1.0f)*toneSpan); if (y <= 1.0f && y >= 0.0f) way.push_back({z, y}); else if (y < 0.0f && !way.empty()) break;} if (way.size() < 2) return;
        if (wallToo && seesSide > 0.02f) {juce::Path p; p.startNewSubPath(cam.at(xw, 1.0f, way.front().x)); for (const auto& v : way) p.lineTo(cam.at(xw, v.y, v.x)); p.lineTo(cam.at(xw, way.back().y, 1.0f)); p.lineTo(cam.at(xw, 1.0f, 1.0f)); p.closeSubPath(); g.setColour(ink.withAlpha(0.12f*seesSide)); g.fillPath(p);}
        const float clear = 1.0f - juce::jmax(seesFront, seesTop); if (clear < 0.02f) return; //(from the front or from above a sheet would only lie over everything, and the flat maps do not have it either)
        juce::Path p; p.startNewSubPath(cam.at(0, way.front().y, way.front().x)); for (const auto& v : way) p.lineTo(cam.at(0, v.y, v.x)); for (size_t i = way.size(); i-- > 0;) p.lineTo(cam.at(1, way[i].y, way[i].x)); p.closeSubPath(); g.setColour(ink.withAlpha(strength*clear)); g.fillPath(p);
        for (float x : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) {juce::Path e; e.startNewSubPath(cam.at(x, way.front().y, way.front().x)); for (const auto& v : way) e.lineTo(cam.at(x, v.y, v.x)); const bool rim = x < 0.01f || x > 0.99f; g.setColour(ink.withAlpha((rim ? 0.75f : 0.18f)*clear)); g.strokePath(e, juce::PathStrokeType(rim ? greater(1.0f, u*1.4f) : 1.0f));}
        line(0, way.front().y, way.front().x, 1, way.front().y, way.front().x, ink.withAlpha(0.7f*clear)); line(0, way.back().y, way.back().x, 1, way.back().y, way.back().x, ink.withAlpha(0.7f*clear));
    };
    if ((look.show & 2) != 0) { //the dots under the sheet and past it on either side of it, as you look
        const bool pastFar = 0.7f*cam.ca*cam.cb - cam.sb > 0.0f; dots(pastFar ? 1 : 0); if (const float base = highsLimit(); base > -90.0f) sheet(base + highsLine(), kYellow, highsNow() ? 0.13f : 0.05f, highsNow()); sheet(0.0f, juce::Colour(255, 95, 85), 0.13f, true); dots(pastFar ? 0 : 1);
    } else dots(-1);
    if (big) paintBlobs(g, 1.0f - juce::jmax(seesFront, seesSide, seesTop), fs, true); //(their names, over the dots)
    //THE BOX: as wide, tall and deep as the dots spread, round where they are on average
    if ((look.show & 1) && seen.ok) {
        auto fit = [](float v) {return juce::jlimit(0.0f, 1.0f, v);}; auto up = [&](float v) {return fit((v - mapBottom)/(mapTop - mapBottom));};
        const float lo[3] = {fit(hzAt(seen.pitch - seen.sdPitch)), up(seen.tall - seen.sdTall), fit(seen.x - seen.sdX)}, hi[3] = {fit(hzAt(seen.pitch + seen.sdPitch)), up(seen.tall + seen.sdTall), fit(seen.x + seen.sdX)}, fx = xw < 0.5f ? hi[0] : lo[0], fz = zw < 0.5f ? hi[2] : lo[2], w = greater(1.2f, u*1.9f);
        for (const juce::Path& f : {quad({{lo[0], hi[1], lo[2]}, {hi[0], hi[1], lo[2]}, {hi[0], hi[1], hi[2]}, {lo[0], hi[1], hi[2]}}), quad({{fx, lo[1], lo[2]}, {fx, lo[1], hi[2]}, {fx, hi[1], hi[2]}, {fx, hi[1], lo[2]}}), quad({{lo[0], lo[1], fz}, {hi[0], lo[1], fz}, {hi[0], hi[1], fz}, {lo[0], hi[1], fz}})}) {g.setColour(juce::Colours::white.withAlpha(0.07f)); g.fillPath(f); g.setColour(juce::Colours::white.withAlpha(0.92f)); g.strokePath(f, juce::PathStrokeType(w, juce::PathStrokeType::mitered));}
    }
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
    scale({0, 0, zn}, {1, 0, zn}, [&](auto&& say) {for (const Mark& m : hz) if (const float v = hzAt(m.pitch); v > -0.01f && v < 1.0f) say(m.t, juce::jmax(0.0f, v), kSoft, false);});
    scale({xn, 0, 0}, {xn, 0, 1}, [&](auto&& say) {say("warm", 0.05f, low, true); say("balanced", blue, mid, true); say("bright", 0.95f, high, true);});
    if (cam.cb > 0.15f) {
        const bool one = cam.at(xw, 0, zn).x < cam.at(xn, 0, zw).x; const float ex = one ? xw : xn, ez = one ? zn : zw; float above = -1000.0f;
        for (int dB : marks) if (const float y = level((float)dB); y > 0.02f && y <= 1.0f) {const auto p = cam.at(ex, y, ez); if (p.y - above < fs) continue; above = p.y; text((dB > 0 ? "+" : "") + juce::String(dB) + (dB == 0 ? " dB" : ""), {p.x - fs*5.4f, p.y - fs*0.7f, fs*5.0f, fs*1.4f}, juce::Justification::centredRight, kSoft, fs*0.88f);}
    }
}

//THE HOLDS IN 3D: each one the space its dots were in (three quarters of the softened grid, which comes out as large as the flat shapes). Its outline is worked out again for every angle, with thin rings through it at steps along the Hz scale to show its depth.
//Turned straight to a side it gives way to the hold's flat shape on that wall, so the cube then says the same as the square.
void AirwindowsMeter::paintBlobs(juce::Graphics& g, float strength, float fs, bool names)
{
    if (strength < 0.02f) return; constexpr int n = blobSize, m = 96; constexpr float reach = 0.92f; const float u = fs/14.0f; std::vector<juce::Rectangle<float>> taken;
    for (int i = 0; i < holdMost; ++i) if (Hold& h = holds[(size_t)i]; h.used() && h.shown && !h.blob.empty()) {
        auto X = [&](float a) {return (a*(pitchMost - pitchLow))/(pitchTop - pitchLow);}; auto Y = [&](float b) {return (b*blobTall - mapBottom)/(mapTop - mapBottom);}; const juce::Colour c = kHold[i];
        const std::array<float, 5> made{look.yaw, look.pitch, pitchTop, mapTop, mapBottom};
        if (h.blobMade != made) {
            h.blobMade = made; std::vector<float> flat((size_t)(m*m), 0.0f); std::vector<juce::uint8> grid((size_t)(m*m)); constexpr float soft = 0.022f; const int wide = (int)std::ceil(2.2f*soft/(2.0f*reach)*(float)m);
            for (int z = 0; z < n; ++z) for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
                const float v = (float)h.blob[(size_t)((z*n + y)*n + x)]; if (v < h.blobOver) continue; const float px = X(((float)x + 0.5f)/n), py = Y(((float)y + 0.5f)/n); if (px > 1.02f || py > 1.02f || py < -0.02f) continue;
                const float a = px - 0.5f, b = py - 0.5f, d = ((float)z + 0.5f)/n - 0.5f, sx = (a*cam.ca + d*cam.sa + reach)/(2.0f*reach)*(float)m - 0.5f, sy = (b*cam.cb + (d*cam.ca - a*cam.sa)*cam.sb + reach)/(2.0f*reach)*(float)m - 0.5f, step = 2.0f*reach/(float)m;
                for (int q = (int)sy - wide; q <= (int)sy + wide + 1; ++q) for (int p = (int)sx - wide; p <= (int)sx + wide + 1; ++p) if (p >= 0 && q >= 0 && p < m && q < m) {const float e = (((float)p - sx)*((float)p - sx) + ((float)q - sy)*((float)q - sy))*step*step; flat[(size_t)(q*m + p)] += std::exp(-e/(2.0f*soft*soft));}
            }
            for (size_t k = 0; k < flat.size(); ++k) grid[k] = (juce::uint8)juce::jmin(255, (int)(flat[k]*110.0f)); h.blobEdge = outline(grid.data(), m, 72.0f, &h.blobTip);
        }
        const juce::AffineTransform onto(2.0f*reach*cam.s, 0.0f, cam.mx - reach*cam.s, 0.0f, -2.0f*reach*cam.s, cam.my + reach*cam.s); juce::Path edge = h.blobEdge; edge.applyTransform(onto);
        if (!names) {
        g.setColour(c.withAlpha(0.13f*strength)); g.fillPath(edge); g.setColour(c.withAlpha(0.30f*strength));
        for (const auto& [at, ring] : h.rings) {if (X(at) > 1.0f) continue; const auto o = cam.at(X(at), Y(0.0f), 0.0f), p = cam.at(X(at), Y(0.0f), 1.0f) - o, q = cam.at(X(at), Y(1.0f), 0.0f) - o; juce::Path w = ring; w.applyTransform(juce::AffineTransform(p.x, q.x, o.x, p.y, q.y, o.y)); g.strokePath(w, juce::PathStrokeType(greater(0.8f, u*0.9f)));}
        g.setColour(c.withAlpha(0.95f*strength)); g.strokePath(edge, juce::PathStrokeType(greater(1.2f, u*1.7f), juce::PathStrokeType::curved));
        } else if (!edge.isEmpty()) {const auto tip = h.blobTip.transformedBy(onto); const auto f = font(fs*0.88f, true); const float w = f.getStringWidthFloat(h.name) + 4.0f; juce::Rectangle<float> r(tip.x - w*0.5f, tip.y - fs*1.25f, w, fs*1.1f); for (int q = 0; q < 8 && std::any_of(taken.begin(), taken.end(), [&](const auto& t) {return t.intersects(r);}); ++q) r.translate(0.0f, -fs*1.1f); taken.push_back(r); g.setFont(f); g.setColour(kBack.withAlpha(0.75f*strength)); for (int q = 0; q < 9; ++q) if (q != 4) g.drawText(h.name, r.translated((float)(q%3 - 1), (float)(q/3 - 1)), juce::Justification::centred, false); g.setColour(c.withAlpha(strength)); g.drawText(h.name, r, juce::Justification::centred, false);}
    }
}

//The space the dots of a hold were in, from its kept grid, or (a hold from before there was one) from its three flat shapes: only where all three have something
void AirwindowsMeter::shapeBlob(Hold& h, const juce::uint8* flat, const juce::uint8* solid)
{
    constexpr int n = blobSize; h.blob.assign((size_t)(n*n*n), 0); h.rings.clear(); h.blobMade.fill(-1.0f);
    for (int z = 0; z < n; ++z) for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
        auto& v = h.blob[(size_t)((z*n + y)*n + x)]; if (solid != nullptr) {v = solid[(z*n + y)*n + x]; continue;}
        auto at = [](int i) {return juce::jlimit(0, holdSize - 1, (int)(((float)i + 0.5f)/n*holdSize));}; const int hx = at(x), hz = at(z), hy = juce::jlimit(0, holdSize - 1, (int)(((float)y + 0.5f)/n*blobTall/holdTall*holdSize)); constexpr int one = holdSize*holdSize;
        v = juce::jmin(flat[hy*holdSize + hx], flat[one + hy*holdSize + hz], flat[2*one + hz*holdSize + hx]);
    }
    std::vector<int> order(h.blob.begin(), h.blob.end()); std::sort(order.rbegin(), order.rend()); float total = 0.0f, sum = 0.0f; for (int v : order) total += (float)v; if (total <= 0.0f) {h.blob.clear(); return;}
    h.blobOver = 1.0f; for (int v : order) {sum += (float)v; if (sum > total*0.76f) break; h.blobOver = greater(v, 1.0f);}
    for (int x = 0; x < n; x += 2) {std::vector<juce::uint8> cut((size_t)(n*n)); for (int y = 0; y < n; ++y) for (int z = 0; z < n; ++z) cut[(size_t)(y*n + z)] = h.blob[(size_t)((z*n + y)*n + x)]; auto ring = outline(cut.data(), n, h.blobOver, nullptr); if (!ring.isEmpty()) h.rings.push_back({((float)x + 0.5f)/n, ring});}
}

void AirwindowsMeter::paintReadouts(juce::Graphics& g, const Layout& l)
{
    const auto r = l.readouts.toFloat(); const float fs = l.fs; if (r.getWidth() < fs*9.0f || r.getHeight() < fs*6.0f) return; const Range at = shown(); const bool still = parked();
    g.setColour(kPanelDark); g.fillRect(r); g.setColour(kPanel); g.fillRect(r.withHeight((float)l.headH)); g.setColour(kText); g.setFont(font(fs, true)); g.drawText("readouts", r.withHeight((float)l.headH).withTrimmedLeft(fs*0.6f), juce::Justification::centredLeft, false);
    struct Row {juce::String name, value; juce::Colour ink;}; std::vector<Row> rows; const bool some = at.size() >= 24;
    auto clock = [](float s) {const int t = (int)(s*10.0f); return juce::String(t/600) + ":" + juce::String(t/10%60).paddedLeft('0', 2);}; auto num = [](float v) {return std::fabs(v) < 9.95f ? juce::String(v, 1).replace(".0", "") : juce::String(juce::roundToInt(v));};
    rows.push_back({still ? "looking at" : "live, last", still ? clock(secOf(at.from)) + " to " + clock(secOf(at.to - 1)) : num((float)at.size()*1881.0f/44100.0f) + " s", still ? kYellow : juce::Colours::white});
    for (int k : {1, 0, 2}) {
        const float off = (still ? readingNow(k) : hintUpperAvg[k]) - tune[kTune[k][1]]; const int lean = off < -tune[kTune[k][0]] ? -1 : off > tune[kTune[k][2]] ? 1 : 0; rows.push_back({kName[k], !some ? "-" : lean < 0 ? kLow[k] : lean > 0 ? kHigh[k] : "balanced", lean == 0 || !some ? juce::Colours::white : kSection[k].brighter(0.35f)});
    }
    if (highs.hits > 0) {const float share = still ? seen.highs : highsShare; rows.push_back({"highs past the line", share < 0.0f ? juce::String("-") : num(share*100.0f) + "%", highsNow() ? kYellow : juce::Colours::white}); rows.push_back({"   in the hits", num(highs.low*100.0f) + " to " + num(highs.high*100.0f) + "%", kSoft});}
    rows.push_back({"box volume", seen.ok ? num(seen.volume) : juce::String("-"), juce::Colours::white}); rows.push_back({"   Hz spread", seen.ok ? num(seen.oct) + " octaves" : juce::String("-"), kSoft}); rows.push_back({"   dB spread", seen.ok ? num(seen.dB) + " dB" : juce::String("-"), kSoft}); rows.push_back({"   tone spread", seen.ok ? num(seen.toneSd) + " dB" : juce::String("-"), kSoft});
    const float room = r.getHeight() - (float)l.headH - fs*0.6f; while ((float)rows.size()*fs*1.18f > room && rows.size() > 4) rows.erase(rows.begin() + (rows.size() > 8 && highs.hits > 0 ? 5 : (int)rows.size() - 1)); //(too low for all of them)
    const float tall = lesser(room/(float)rows.size(), fs*1.75f); float y = r.getY() + (float)l.headH + fs*0.3f;
    for (const Row& q : rows) {const juce::Rectangle<float> b(r.getX() + fs*0.6f, y, r.getWidth() - fs*1.2f, tall); g.setFont(font(fs*0.9f)); g.setColour(kSoft); g.drawFittedText(q.name, b.withTrimmedRight(b.getWidth()*0.38f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f); g.setFont(font(fs*0.9f, true)); g.setColour(q.ink); g.drawFittedText(q.value, b.withTrimmedLeft(b.getWidth()*0.45f).toNearestInt(), juce::Justification::centredRight, 1, 0.8f); y += tall;}
}

//THE FOCUS WINDOW in punch. Its ends make it wider or narrower, its middle moves it through the music, a drag anywhere else in punch marks a new part
void AirwindowsMeter::paintFocus(juce::Graphics& g, const Layout& l)
{
    if (punchBox.isEmpty() || mapLog.empty()) return; const float fs = l.fs, u = l.u; const bool still = parked(); const auto pieces = focusBox(); const float bar = greater(1.0f, u*(still ? 2.0f : 1.4f)), grip = greater(4.0f, u*7.0f);
    if (still) {juce::Graphics::ScopedSaveState keep(g); for (const auto& p : pieces) g.excludeClipRegion(p.first.toNearestInt()); g.setColour(kBack.withAlpha(0.62f)); g.fillRect(punchBox);}
    const juce::Colour ink = juce::Colours::white.withAlpha(still ? 1.0f : 0.6f); juce::Rectangle<float> last;
    for (const auto& [box, ends] : pieces) {
        g.setColour(ink); g.fillRect(box.withHeight(bar)); g.fillRect(box.withTop(box.getBottom() - bar)); for (const float y : {(float)l.balY, (float)l.stripY}) {const float h = y > (float)l.balY ? (float)l.stripH : (float)l.balH; if (still) {if (ends & 1) g.fillRect(box.getX(), y, bar, h); if (ends & 2) g.fillRect(box.getRight() - bar, y, bar, h);}}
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
