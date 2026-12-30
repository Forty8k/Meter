// The 3D view in gradeLAB (included by MainGui.cpp, inside its anonymous namespace): the selected song's cloud over time, as one body. Along: time. Across: foundation (Hz) or detail (warm to bright).
// Up: level. Its width and height are how far the dots stray each way, so a crushed chorus is a thin ribbon and an open verse a fat tube. Press and drag to turn it. See ShapeTest.h.

class ShapeView : public juce::Component {
public:
    bool shown = false; std::function<void()> onClose;
    ShapeView() {
        for (auto* b : {&meterBox, &windowBox}) {addAndMakeVisible(b); b->setColour(juce::ComboBox::backgroundColourId, kPanel); b->setColour(juce::ComboBox::textColourId, kText); b->setColour(juce::ComboBox::outlineColourId, kDim.withAlpha(0.5f)); b->onChange = [this] {work(); repaint();};}
        meterBox.addItem("Foundation", 1); meterBox.addItem("Detail", 2); meterBox.setSelectedId(1, juce::dontSendNotification); meterBox.setTooltip("What runs across: foundation (Hz) or detail (warm to bright, the slew meter). Up is level in both.");
        const char* n[] = {"1 s", "2 s", "4 s", "8 s", "16 s", "32 s", "64 s"}; windowBox.addItem("Clearest window", 1); for (int i = 0; i < 7; ++i) windowBox.addItem(n[i], i + 2); windowBox.setSelectedId(1, juce::dontSendNotification);
        windowBox.setTooltip("How much time each slice looks at. A short window shows call and response, a long one verse against chorus. \"Clearest\" takes the one that shows most contrast in this song, after taking off what chance alone would give.");
        addAndMakeVisible(close); styleButton(close); close.onClick = [this] {shown = false; if (onClose) onClose();}; setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }
    void setSong(std::shared_ptr<const mdark::WindowData> w, const juce::String& id, const juce::String& name, const juce::String& artist, double bpmIn) {
        if (id == songId && w.get() == data.get()) return;
        songId = id; data = w; title = name.upToLastOccurrenceOf(".", false, false) + (artist.isNotEmpty() ? "   " + artist : juce::String()); bpm = bpmIn;
        song = w != nullptr ? mdark::hits::shapeSong(w->names, w->values) : mdark::hits::ShapeSong(); stats = mdark::hits::shapeStats(song); work(); repaint();
    }
    void resized() override { auto r = getLocalBounds().reduced(10, 7).removeFromTop(26); close.setBounds(r.removeFromRight(62)); r.removeFromRight(8); windowBox.setBounds(r.removeFromRight(150)); r.removeFromRight(8); meterBox.setBounds(r.removeFromRight(120)); picture = {}; }
    void mouseDown(const juce::MouseEvent&) override {yaw0 = yaw; tilt0 = tilt;}
    void mouseDrag(const juce::MouseEvent& e) override {turning = true; yaw = juce::jlimit(-1.35f, 1.35f, yaw0 - (float)e.getDistanceFromDragStartX()*0.006f); tilt = juce::jlimit(0.0f, 1.45f, tilt0 + (float)e.getDistanceFromDragStartY()*0.006f); picture = {}; repaint();}
    void mouseUp(const juce::MouseEvent&) override {turning = false; picture = {}; repaint();}
    void mouseDoubleClick(const juce::MouseEvent&) override {yaw = 0.32f; tilt = 0.36f; picture = {}; repaint();}

    void paint(juce::Graphics& g) override {
        g.fillAll(kPanel.darker(0.2f)); auto r = getLocalBounds().reduced(12, 8); auto top = r.removeFromTop(24);
        g.setColour(kText); g.setFont(juce::Font(15.0f, juce::Font::bold)); g.drawText(title.isEmpty() ? juce::String("3D view") : title, top.withRight(meterBox.getX() - 8), juce::Justification::centredLeft, true);
        auto say = r.removeFromTop(20); g.setFont(juce::Font(14.0f)); g.setColour(kAccent); g.drawText(note, say, juce::Justification::centredLeft, true);
        auto low = r.removeFromBottom(16); g.setColour(kDim); g.setFont(juce::Font(12.0f)); g.drawText(juce::String("Red = crushed flat, blue to green = open and dynamic. Wide = ") + (detail() ? "brightness" : "the low end") + " moves about. Drag to turn it, double-click to turn it back.", low, juce::Justification::centredLeft, true);
        if (line.empty()) return;
        auto strip = r.removeFromBottom(36); drawStrip(g, strip);
        const float scale = juce::jlimit(1.0f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (!picture.isValid() || picture.getWidth() != juce::roundToInt((float)r.getWidth()*scale) || picture.getHeight() != juce::roundToInt((float)r.getHeight()*scale)) { picture = juce::Image(juce::Image::ARGB, juce::jmax(1, juce::roundToInt((float)r.getWidth()*scale)), juce::jmax(1, juce::roundToInt((float)r.getHeight()*scale)), true); juce::Graphics pg(picture); pg.addTransform(juce::AffineTransform::scale(scale)); drawBody(pg, r.withZeroOrigin().toFloat()); }
        g.setOpacity(1.0f); g.drawImage(picture, r.toFloat());
    }
    juce::String said() const { return note; }
private:
    bool detail() const { return meterBox.getSelectedId() == 2; }
    static juce::String clock(double s) { return juce::String((int)s/60) + ":" + juce::String((int)s%60).paddedLeft('0', 2); }
    void work() {
        using namespace mdark::hits; picture = {}; line.clear(); is.clear(); note = "";
        if (data == nullptr) {note = "Select a song in the list below."; return;} if (song.blocks() == 0) {note = "There is less than half a minute of music in this track."; return;}
        const int meter = kShapeAll, auto_ = stats.clearest(meter), w = windowBox.getSelectedId() > 1 ? windowBox.getSelectedId() - 2 : auto_ >= 0 ? auto_ : 3; length = juce::jmin(shapeWindows[w], juce::jmax(1, song.blocks()/3));
        line = shapeLine(song, length); const auto c = countShapes(line, length, detail(), 0, 0, &is); std::map<int, int> order; for (int& k : is) {auto f = order.find(k); if (f == order.end()) f = order.emplace(k, (int)order.size()).first; k = f->second;} //A = the first one heard
        for (int b = 1, last = (int)is.size(); b < last; ++b) if (is[(size_t)b] != is[(size_t)b - 1]) { //the exact moment of each change: where the two sides are calmest by themselves
            int i = b - 1, j = b; while (i > 0 && is[(size_t)i - 1] == is[(size_t)b - 1]) --i; while (j < last && is[(size_t)j] == is[(size_t)b]) ++j; const int reach = juce::jmax(2, length*2/3), from = juce::jmax(i + 2, b - reach), to = juce::jmin(j - 2, b + reach); double least = 1.0e18; int best = b;
            const int left = juce::jmax(i, b - length - reach), right = juce::jmin(j, b + length + reach); auto rough = [&](int p, int q) {const auto s = song.at(p, q - p); return (q - p)*(std::pow(s.width/18.0, 2) + std::pow(s.height/4.0, 2) + std::pow(s.toneWidth/5.0, 2));};
            for (int c = from; c <= to; ++c) {const double v = rough(left, c) + rough(c, right); if (v < least) {least = v; best = c;}} const int a = is[(size_t)b - 1], z = is[(size_t)b]; for (int k = juce::jmin(b, best); k < juce::jmax(b, best); ++k) is[(size_t)k] = k < best ? a : z; b = juce::jmax(b, best); }
        for (int i = 0, last = (int)is.size(); i < last;) { int j = i; while (j < last && is[(size_t)j] == is[(size_t)i]) ++j; //for the picture: every slice looks only at its own section, and not at the half second in which one turns into the other
            const int edge = j - i > 2 ? 1 : 0, a = i + (i > 0 ? edge : 0), b = j - (j < last ? edge : 0), len = juce::jmin(length, b - a); for (int k = i; k < j; ++k) line[(size_t)k] = song.at(juce::jlimit(a, b - len, k - len/2), len); i = j; }
        const char* n[] = {"1 second", "2 seconds", "4 seconds", "8 seconds", "16 seconds", "32 seconds", "64 seconds"};
        note = (auto_ < 0 ? juce::String("No contrast above chance: one steady shape.") : juce::String("Contrast is clearest at ") + n[auto_] + ".") + (w != auto_ ? juce::String("  Showing ") + n[w] + ":  " : juce::String("  ")) + juce::String(c.shapes) + (c.shapes == 1 ? " main shape, " : " main shapes, ") + (c.changes < 0.05 ? juce::String("no changes.") : juce::String(c.changes, 1) + " changes a minute.");
        if (stats.repeats[kShapeAll] > 0.25) { const double s = stats.repeat[kShapeAll]; note << "  Comes back about every " << juce::String(s, 1) << " s"; if (bpm > 40) {const double bars = s*bpm/240.0; note << " (" << juce::String(bars, bars < 9.5 ? 1 : 0).replace(".0", "") << (std::fabs(bars - 1) < 0.05 ? " bar at " : " bars at ") << juce::roundToInt(bpm) << " BPM)";} note << "."; }
        loud = -100; for (auto& s : line) loud = juce::jmax(loud, s.level);
    }
    struct P3 { float x, y, z; };
    juce::Point<float> put(P3 p, juce::Rectangle<float> r, float* depth = nullptr) const { //time along x, then turned and tilted
        const float side = std::fabs(std::sin(yaw)), front = std::cos(yaw), unit = juce::jmin(r.getWidth()/(3.2f*front + 1.1f*side + 0.25f), r.getHeight()/(1.18f*std::cos(tilt) + (3.1f*side + front)*std::sin(tilt) + 0.04f)), a = p.x*std::cos(yaw) + p.y*std::sin(yaw), b = -p.x*std::sin(yaw) + p.y*std::cos(yaw);
        if (depth != nullptr) *depth = b*std::cos(tilt) - p.z*std::sin(tilt);
        return {r.getCentreX() + a*unit, r.getCentreY() - (p.z*std::cos(tilt) + b*std::sin(tilt))*unit};
    }
    float along(double seconds) const { return -1.55f + 3.1f*(float)(seconds/juce::jmax(1.0, (double)line.size()*mdark::hits::kShapeSeconds)); }
    float across(double v) const { return detail() ? (float)juce::jlimit(-0.5, 0.5, v/48.0) : (float)juce::jlimit(-0.5, 0.5, (v + 2.0)/152.0 - 0.5); }
    float upwards(double db) const { return (float)juce::jlimit(-0.55, 0.6, 0.38 + (db - loud)/26.0); }
    static juce::Colour paintOf(double height) { //0.8 dB = crushed, 4.8 = open
        static const juce::Colour c[4] = {juce::Colour(255, 77, 109), juce::Colour(198, 92, 255), juce::Colour(77, 141, 255), juce::Colour(53, 208, 127)}; const float v = juce::jlimit(0.0f, 2.999f, (float)(height - 0.8)/4.0f*3.0f); return c[(int)v].interpolatedWith(c[(int)v + 1], v - std::floor(v));
    }
    void drawBody(juce::Graphics& g, juce::Rectangle<float> r) {
        g.setFont(juce::Font(12.0f)); const double secs = (double)line.size()*mdark::hits::kShapeSeconds; auto stroke = [&](P3 a, P3 b, float alpha) {g.setColour(kDim.withAlpha(alpha)); g.drawLine({put(a, r), put(b, r)}, 1.0f);}; auto word = [&](const juce::String& t, P3 p, float dx, float dy, juce::Justification j = juce::Justification::centred) {const auto q = put(p, r); g.setColour(kDim.brighter(0.3f)); g.drawText(t, juce::Rectangle<float>(60.0f, 16.0f).withCentre({q.x + dx, q.y + dy}), j, false);};
        const float floor = -0.55f, back = 0.5f, x0 = -1.55f, x1 = 1.55f; const double step = secs > 420 ? 60 : secs > 150 ? 30 : 15;
        for (double t = 0; t <= secs; t += step) {stroke({along(t), -0.5f, floor}, {along(t), back, floor}, 0.28f); stroke({along(t), back, floor}, {along(t), back, 0.55f}, 0.18f); word(clock(t), {along(t), -0.5f, floor}, 0, 12);}
        for (int k = -4; k <= 0; ++k) { const double db = std::ceil(loud/6.0)*6.0 + k*6.0; const float z = upwards(db); if (z <= floor || z >= 0.58f) continue; stroke({x0, back, z}, {x1, back, z}, 0.18f); word(juce::String((int)db) + " dB", {x1, back, z}, 30, 0, juce::Justification::centredLeft); }
        struct M { const char* t; double v; }; static const M hz[] = {{"40 Hz", 29.3}, {"100", 69.0}, {"200", 96.0}, {"500", 122.0}}, sl[] = {{"warm", -18}, {"0", 0}, {"bright", 18}}; const M* m = detail() ? sl : hz; for (int i = 0; i < (detail() ? 3 : 4); ++i) {const float y = across(m[i].v); stroke({x0, y, floor}, {x1, y, floor}, 0.28f); word(m[i].t, {x0, y, floor}, -34, 2, juce::Justification::centredRight);}
        //the body: rings of points along the song, joined by small faces, the far ones first
        constexpr int around = 18; const int n = (int)line.size(), most = turning ? 110 : 320, skip = juce::jmax(1, (n + most - 1)/most); std::vector<std::array<P3, around>> ring; std::vector<juce::Colour> col; std::vector<int> kind;
        for (int i = 0; i < n; i += skip) { const auto& s = line[(size_t)i]; std::array<P3, around> a; const double mid = detail() ? s.tone : s.pitch, wide = juce::jmax(detail() ? 0.5 : 1.5, 2.0*(detail() ? s.toneWidth : s.width)), tall = juce::jmax(0.25, 2.0*s.height); for (int k = 0; k < around; ++k) {const double t = juce::MathConstants<double>::twoPi*k/around; a[(size_t)k] = {along(i*mdark::hits::kShapeSeconds), across(mid + wide*std::cos(t)), upwards(s.level + tall*std::sin(t))};} ring.push_back(a); col.push_back(paintOf(s.height)); kind.push_back(is[(size_t)i]); }
        struct Face { float depth; juce::Point<float> p[4]; juce::Colour c; }; std::vector<Face> faces; faces.reserve(ring.size()*around + 2*around);
        const float lx = -0.35f, ly = -0.62f, lz = 0.70f;
        for (size_t i = 0; i + 1 < ring.size(); ++i) if (kind[i] == kind[i + 1]) for (int k = 0; k < around; ++k) { const auto k2 = (size_t)((k + 1) % around); const P3 q[4] = {ring[i][(size_t)k], ring[i][k2], ring[i+1][k2], ring[i+1][(size_t)k]}; Face f; f.depth = 0; for (int j = 0; j < 4; ++j) {float d; f.p[j] = put(q[j], r, &d); f.depth += d;}
            const P3 u{q[1].x - q[0].x, q[1].y - q[0].y, q[1].z - q[0].z}, v{q[3].x - q[0].x, q[3].y - q[0].y, q[3].z - q[0].z}; float nx = u.y*v.z - u.z*v.y, ny = u.z*v.x - u.x*v.z, nz = u.x*v.y - u.y*v.x; const float len = std::sqrt(nx*nx + ny*ny + nz*nz) + 1.0e-9f; const float light = 0.62f + 0.42f*std::fabs((nx*lx + ny*ly + nz*lz)/len);
            f.c = col[i].withMultipliedBrightness(light); faces.push_back(f); }
        for (size_t e = 0; e < ring.size(); ++e) if (e == 0 || e + 1 == ring.size() || kind[e] != kind[e - 1] || kind[e] != kind[e + 1]) for (int k = 1; k + 1 < around; k += 2) { Face f; f.depth = 0; const int id[4] = {0, k, k + 1, (k + 2) % around}; for (int j = 0; j < 4; ++j) {float d; f.p[j] = put(ring[e][(size_t)id[j]], r, &d); f.depth += d;} f.c = col[e].withMultipliedBrightness(0.8f); faces.push_back(f); } //every shape is a body of its own: closed at both ends, not joined to the next
        std::sort(faces.begin(), faces.end(), [](const Face& a, const Face& b) {return a.depth > b.depth;});
        for (auto& f : faces) { juce::Path p; p.addQuadrilateral(f.p[0].x, f.p[0].y, f.p[1].x, f.p[1].y, f.p[2].x, f.p[2].y, f.p[3].x, f.p[3].y); g.setColour(f.c); g.fillPath(p); g.strokePath(p, juce::PathStrokeType(0.7f)); }
    }
    void drawStrip(juce::Graphics& g, juce::Rectangle<int> r) { //which shape, when: a letter for each, the same letter when it comes back
        static const juce::Colour c[8] = {juce::Colour(88, 116, 168), juce::Colour(196, 98, 92), juce::Colour(92, 156, 108), juce::Colour(176, 140, 74), juce::Colour(140, 104, 180), juce::Colour(80, 156, 164), juce::Colour(170, 104, 140), juce::Colour(120, 126, 140)};
        auto bar = r.removeFromTop(20).toFloat(); const float w = bar.getWidth()/(float)is.size(); const double secs = (double)is.size()*mdark::hits::kShapeSeconds; g.setFont(juce::Font(13.0f, juce::Font::bold));
        for (size_t i = 0; i < is.size();) { size_t j = i; while (j < is.size() && is[j] == is[i]) ++j; const auto q = juce::Rectangle<float>(bar.getX() + (float)i*w, bar.getY(), (float)(j - i)*w, bar.getHeight()); g.setColour(c[is[i] % 8]); g.fillRect(q.reduced(0.5f, 0)); if (q.getWidth() > 13) {g.setColour(juce::Colours::white); g.drawText(juce::String::charToString((juce::juce_wchar)('A' + juce::jmin(25, is[i]))), q, juce::Justification::centred, false);} i = j; }
        g.setFont(juce::Font(12.0f)); g.setColour(kDim); const double step = secs > 420 ? 60 : secs > 150 ? 30 : 15; for (double t = 0; t < secs - step*0.3; t += step) g.drawText(clock(t), juce::Rectangle<float>(bar.getX() + bar.getWidth()*(float)(t/secs), bar.getBottom(), 50.0f, 15.0f), juce::Justification::centredLeft, false);
    }
    juce::ComboBox meterBox, windowBox; juce::TextButton close{"Close"}; juce::String songId, title, note = "Select a song in the list below."; double bpm = 0, loud = 0; std::shared_ptr<const mdark::WindowData> data;
    mdark::hits::ShapeSong song; mdark::hits::ShapeStats stats; std::vector<mdark::hits::Shape> line; std::vector<int> is; int length = 16; juce::Image picture; float yaw = 0.32f, tilt = 0.36f, yaw0 = 0, tilt0 = 0; bool turning = false;
};
