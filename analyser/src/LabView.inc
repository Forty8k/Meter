// meterDARK Analyser: the LAB tab (included by MainGui.cpp, inside its anonymous namespace).
//  Hints   - meterDARK's three swing bars (static/busy, dynamic/squashed, dull/bright), simulated across the whole library as you move
//            the settings. Shows where each track's readings sit and how often each hint would show. Export sends the
//            settings to meterDARK.
//  gradeLAB - three steps, top to bottom: tag the library's tracks with their chart positions, compare the measurements of big hits with songs of the same years
//            that did less well, and let a search find the grade settings that tell them apart (HitLab.h). The settings are an experimental copy of the original
//            Meter's scoring: they never change the Library's real grades.

class LabView : public juce::Component, private juce::Timer {
public:
    std::function<std::shared_ptr<mdark::Library>()> getLibrary;
    std::function<std::shared_ptr<mdark::TrackStore>()> getStore;                  //the library in memory: window data is read once and kept there, shared by both LABs
    std::function<bool()> getMatched;                                                //the Library tab's level choice: true = level-matched, false = as the file is
    std::function<std::shared_ptr<const std::set<juce::String>>()> getAllowed;      //the tracks to use (null = all of them)
    std::function<juce::String()> getLeftOut;                                       //gradeLAB: how many tracks are used, how many are not and why
    std::function<int()> getTracksGen;                                             //goes up when the Library's own list was read again: which tracks are used can have changed
    std::function<std::shared_ptr<const std::set<juce::String>>()> getEverySong;  //gradeLAB: one copy of each song, whatever the filters say
    std::function<int()> getFilterGen;                                             //goes up when the filters or the level choice change
    HitKeeper* hits = nullptr;                                                     //gradeLAB: the hit target (HitKeeper.inc)

    //kind: 0 = hintLAB, 1 = gradeLAB
    explicit LabView(int labKind) : kind(labKind) {
        addAndMakeVisible(settingsView);
        settingsView.setViewedComponent(&settingsPanel, false);
        settingsView.setScrollBarsShown(true, false);
        for (auto* b : {&fromLibrary, &resetButton, &exportButton, &rescoreButton, &selectedButton, &levelTestButton, &gradeExportButton, &stockGradeButton, &tagButton, &compareButton, &tuneButton, &deepButton, &shapeButton, &rulesButton, &viewButton}) {addAndMakeVisible(b); styleButton(*b);}
        gradeExportButton.onClick = [this] { exportGradeToMeter(); };
        stockGradeButton.onClick = [this] { const bool had = gradeTuningFile().deleteFile() && !gradeTuningFile().existsAsFile(); juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "meterDARK back to Chris's grade", had ? "The gradeLAB settings file was removed: every meterDARK goes back to Chris's own scoring within a second." : "There was no gradeLAB file: meterDARK already uses Chris's own scoring.", "OK", this); };
        stockGradeButton.setTooltip("Removes the exported gradeLAB settings, so every meterDARK scores exactly as Chris's Meter again.");
        gradeExportButton.setTooltip("Sends these scoring settings to meterDARK (live, within a second). meterDARK then shows gradeLAB in yellow and a * after the grade; click gradeLAB there to switch it off.");
        addAndMakeVisible(percentBox);
        percentBox.addItem("10% each side", 10); percentBox.addItem("15% each side", 15); percentBox.addItem("20% each side", 20); percentBox.addItem("25% each side", 25);
        percentBox.setSelectedId(15, juce::dontSendNotification);
        percentBox.setColour(juce::ComboBox::backgroundColourId, kPanel); percentBox.setColour(juce::ComboBox::textColourId, kText); percentBox.setColour(juce::ComboBox::outlineColourId, kPanel);
        loadSent();
        fromLibrary.onClick = [this] { setFromLibrary(percentBox.getSelectedId()/100.0); };
        resetButton.onClick = [this] { fitNote.clear(); if (mode == 0) hints = mdark::HintSettings(); else score = mdark::ScoreParams(); buildSettings(); recompute(); settingsMoved(); if (mode == 0) leaveHintLab(); };
        fromLibrary.setTooltip("Reads the tracks in the list (the Library's filters apply, so you can use one genre) and sets all three swing bars: the scale, the balance point in the middle of your library, and the ends, so that each side lights up for the chosen share of the playing time.");
        exportButton.setTooltip("You do not need this normally: every change here goes to meterDARK by itself, within a second. This sends it all again and lists what differs from factory.");
        resetButton.setTooltip("Switches hintLAB off: meterDARK goes back to its own broad limits, which come from the hits (and follow the years of its hit target). hintLAB is only needed if you want limits of your own.");
        exportButton.onClick = [this] { sendToMeter(true); };
        levelTestButton.onClick = [this] { runLevelTest(); };
        rescoreButton.onClick = [this] { rescore(false); };
        selectedButton.onClick = [this] { rescore(true); };
        selectedButton.setTooltip("Re-scores only the tracks you have selected in the list (click one, Ctrl/Shift-click for several), so you can see in a moment what the settings do to them. Press it again while it runs to cancel.");
        rescoreButton.setTooltip("Grades every track in the list with the settings on the left, and shows them as \"My grade\" in the Library's Full table. Takes a few minutes on a big library. Press it again while it runs to cancel.");
        tagButton.onClick = [this] { chooseCharts(); };
        tagButton.setTooltip("Reads the chart list (analyser_tracks.csv), finds those songs in your library by artist and title, and writes their chart year and positions into your own columns. Unsure ones are shown to you first. Separate from Fill missing tags, and it never touches the audio files.");
        compareButton.onClick = [this] { compareHits(); };
        compareButton.setTooltip("Measures every tagged track and shows which measurements differ between the bigger hits and the others from the same years. The first time takes a while (about a second or two per track); after that it is quick. Press it again while it runs to cancel.");
        tuneButton.onClick = [this] { autoTune(); };
        deepButton.onClick = [this] { deepSearch(); };
        shapeButton.onClick = [this] { songTest(false); }; rulesButton.onClick = [this] { songTest(true); }; viewButton.onClick = [this] { shape.shown = !shape.shown; resized(); followShape(); };
        rulesButton.setTooltip("What Chris says a hit record's sound does, measured in every song and held against the charts: highs that stay under the RMS line, clouds that are broad and evenly spread, a tonal centre that moves about, big blue dots, no long clipping. Also your own idea: a red area that keeps coming back, and no long stretch past the limit. The Library's filters play no part. Nothing is scanned again and nothing is changed. It saves rules-songs.csv and rules-result.txt in your library folder.");
        shapeButton.setTooltip("Looks at the shape of every song's cloud at window lengths from 1 to 64 seconds: how much it changes in Hz, in dB and in the slew meter, beyond what chance would give, and at which length that shows best. It also counts the shapes for finer and coarser steps in Hz, dB and slew. The Library's filters play no part. It changes nothing: the list gets a \"Clearest at\" column, and shape-songs.csv, shape-best.csv and shape-result.txt go into your library folder. Press it again to stop.");
        viewButton.setTooltip("Shows the selected song's cloud over time as one body you can turn: its shapes, how long each is held and when they come back."); addChildComponent(shape); shape.onClose = [this] { resized(); };
        deepButton.setTooltip("For research. Measures every song in a few hundred ways, then tries 600 other ways for Chris's meters to listen (the settings under ADVANCED) on half of the chart songs and tests the best on the other half. It always compares high with low Chart scores. It changes none of your settings or grades: it says what it found and saves deep-songs.csv, deep-tries.csv and deep-result.txt in your library folder. Press it again to stop; the best so far is then tested.");
        tuneButton.setTooltip("Tries hundreds of settings, keeps the ones whose grade best picks out the bigger hits, and tests them on years the search did not see. You decide afterwards whether to use them. Press it again while it runs to cancel.");
        addAndMakeVisible(versusBox);
        versusBox.addItem("High chart score against low", 5); versusBox.addItem("Long chart run against short", 4); versusBox.addItem("Top 10 against near misses", 1); versusBox.addItem("Top 10 against 21-40", 2); versusBox.addItem("All hits against near misses", 3); versusBox.addItem("Charted against the rest", 6);
        versusBox.setSelectedId(5, juce::dontSendNotification);
        versusBox.setColour(juce::ComboBox::backgroundColourId, kPanel); versusBox.setColour(juce::ComboBox::textColourId, kText); versusBox.setColour(juce::ComboBox::outlineColourId, kPanel);
        versusBox.setTooltip("Which songs are compared, always with others of the same five years. Chart score counts every week on the chart and how high. A near miss charted but never reached the top 40. Charted against the rest only asks whether a song charted, not how high; it needs songs that never charted in use too, with a year.");
        versusBox.onChange = [this] { if (report.shown && !busy()) compareHits(); };
        addChildComponent(report);
        addChildComponent(target); target.owner = this;
        addAndMakeVisible(status);
        status.setColour(juce::Label::textColourId, kDim);
        addAndMakeVisible(leftOut); leftOut.setColour(juce::Label::textColourId, kDim); leftOut.setFont(juce::Font(13.0f)); leftOut.setMinimumHorizontalScale(0.8f);
        addAndMakeVisible(countLabel); countLabel.setColour(juce::Label::textColourId, kDim); countLabel.setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(search);
        search.setTextToShowWhenEmpty("Search name, artist, genre, key ...", kDim);
        search.setColour(juce::TextEditor::backgroundColourId, kPanel); search.setColour(juce::TextEditor::textColourId, kText); search.setColour(juce::TextEditor::outlineColourId, kPanel);
        search.setTooltip("Narrows the list below. The LAB still works from the Library's filters; searching changes nothing it calculates.");
        search.onTextChange = [this] { model.refresh(); };
        addAndMakeVisible(table);
        table.setModel(&model);
        table.setColour(juce::ListBox::backgroundColourId, kBg);
        table.setRowHeight(21);
        table.setMultipleSelectionEnabled(true); //several tracks can be picked for "Re-score selected"
        table.getHeader().setColour(juce::TableHeaderComponent::backgroundColourId, kPanel);
        table.getHeader().setColour(juce::TableHeaderComponent::textColourId, kText);
        table.getHeader().setColour(juce::TableHeaderComponent::outlineColourId, kBg);
        addAndMakeVisible(dist);
        model.owner = this; dist.owner = this; report.owner = this;
        addAndMakeVisible(blocksToggle); styleButton(blocksToggle);
        blocksToggle.setClickingTogglesState(true); blocksToggle.setColour(juce::TextButton::buttonOnColourId, kSelect);
        blocksToggle.setTooltip("Works from each track's compact copy instead of the full window data, and adds the tracks shared with you in full packs. For your own tracks the grades are the same.");
        blocksToggle.onClick = [this] { useBlocks = blocksToggle.getToggleState(); loaded = false; };
        buildSettings();
        setMode(kind == 1 ? 1 : 0);
        startTimer(200);
    }
    ~LabView() override { stopTimer(); closing = true; cancelHits = true; cancelScoring = true; pool.removeAllJobs(true, 20000); }

    void resized() override {
        auto r = getLocalBounds().reduced(12);
        auto top = r.removeFromTop(28);
        search.setBounds(top.removeFromRight(juce::jlimit(150, 260, getWidth()/4))); top.removeFromRight(8);
        countLabel.setBounds(top.removeFromRight(110));
        status.setBounds(top);
        r.removeFromTop(8);
        auto left = r.removeFromLeft(400);
        if (mode == 0) {
            auto buttons = left.removeFromBottom(100);
            auto b1 = buttons.removeFromTop(30), b2 = buttons.removeFromBottom(30);
            //the workflow, top to bottom: set the triggers from the library, export them to meterDARK, or go back to meterDARK's own values
            auto b3 = buttons.removeFromTop(34).withTrimmedTop(4); exportButton.setBounds(b3.removeFromLeft(220));
            fromLibrary.setBounds(b1.removeFromLeft(220)); b1.removeFromLeft(6); percentBox.setBounds(b1);
            resetButton.setBounds(b2.removeFromLeft(220));
        } else {
            //the three steps on top, the settings under them, and what to do with the settings at the bottom
            auto step = [&](int h = 30) { auto b = left.removeFromTop(h); left.removeFromTop(5); return b; };
            tagButton.setBounds(step());
            { auto b = step(); compareButton.setBounds(b.removeFromLeft(196)); b.removeFromLeft(8); versusBox.setBounds(b); }
            tuneButton.setBounds(step());
            { auto b = step(); const int each = (b.getWidth() - 18)/4; for (auto* q : {&deepButton, &shapeButton, &rulesButton}) {q->setBounds(b.removeFromLeft(each)); b.removeFromLeft(6);} viewButton.setBounds(b); }
            auto buttons = left.removeFromBottom(65);
            auto b1 = buttons.removeFromTop(30), b2 = buttons.removeFromBottom(30);
            rescoreButton.setBounds(b1.removeFromLeft(130)); b1.removeFromLeft(5); selectedButton.setBounds(b1.removeFromLeft(130)); b1.removeFromLeft(5); resetButton.setBounds(b1);
            gradeExportButton.setBounds(b2.removeFromLeft(196)); b2.removeFromLeft(8); stockGradeButton.setBounds(b2);
        }
        left.removeFromBottom(6);
        settingsView.setBounds(left);
        settingsPanel.setSize(left.getWidth() - 14, settingsPanel.getHeight());
        layoutSettings();
        r.removeFromLeft(12);
        dist.setVisible(mode == 0); if (mode == 0) {dist.setBounds(r.removeFromTop(150)); r.removeFromTop(8);}
        target.setVisible(mode == 1); if (mode == 1) {target.setBounds(r.removeFromTop(54)); r.removeFromTop(8);}
        shape.setVisible(mode == 1 && shape.shown); if (shape.isVisible()) {shape.setBounds(r.removeFromTop(juce::jlimit(200, 560, juce::jmax(r.getHeight()*62/100, r.getHeight() - 420)))); r.removeFromTop(8);}
        report.setVisible(mode == 1 && report.shown && !shape.shown); if (report.isVisible()) {report.setBounds(r.removeFromTop(juce::jmin(report.wanted(), juce::jmax(r.getHeight()*2/3, r.getHeight() - 130)))); r.removeFromTop(8);}
        leftOut.setVisible(mode == 1); if (mode == 1) {leftOut.setBounds(r.removeFromTop(20)); r.removeFromTop(4);}
        table.setBounds(r);
    }
    void paint(juce::Graphics& g) override { g.fillAll(kBg); }

private:
    //---------------------------------------------------------------- data
    //the window data belongs to the track store (shared, never copied): w = what the hints read, w2 = what the scoring reads (usually the same)
    struct Track {
        juce::String id, file, artist, grade, gradeBonus; double letterValue = 0; std::shared_ptr<const mdark::WindowData> w, w2; double sr = 44100; juce::String hay;
        mdark::hits::Tag chart; double lufs = std::nan(""), peakDb = std::nan(""), bpm = std::nan(""), length = std::nan(""); //what the comparison reads besides the windows
        static const mdark::WindowData& none() { static const mdark::WindowData d; return d; }
        const std::vector<std::string>& names() const { return (w ? *w : none()).names; }
        const std::vector<float>& core() const { return (w ? *w : none()).values; }
        const std::vector<std::string>& names2() const { return (w2 ? *w2 : none()).names; }
        const std::vector<float>& core2() const { return (w2 ? *w2 : none()).values; }
    };
    std::vector<Track> tracks;          //built once per launch from the track store; a new or changed track is added / replaced one at a time
    const int kind; bool useBlocks = false; juce::TextButton blocksToggle{"Shared tracks"};
    bool testing = false;
    bool loading = false, loaded = false; const void* loadedFor = nullptr; uint64_t loadedSeq = 0;
    std::vector<juce::String> pendingIds; std::set<juce::String> pendingRegrade;   //tracks the store reported as new / changed, waiting to be put in (a few per tick)
    std::atomic<int> loadPhase{0}; juce::String loadNote;
    std::vector<mdark::HintTrackResult> hintResults;
    std::atomic<bool> fitting{false};
    struct ScoreRow { juce::String grade, bonus; double letterValue = 0; bool done = false; };
    std::vector<ScoreRow> scoreResults;
    int origRank(size_t i) const { return i < origRanks.size() ? origRanks[i] : 0; }
    std::vector<int> origRanks, labRanks;
    juce::CriticalSection dataLock;
    juce::ThreadPool pool{juce::jmax(1, (int)std::thread::hardware_concurrency() - 1)};
    std::atomic<int> generation{0};
    std::atomic<int> scoreDone{0}; int scoreTotal = 0; bool scoring = false;
    std::vector<char> use;                       //1 = the track is used (the Library's filters), same order as tracks
    bool loadedMatched = true; int seenGen = -1, seenTracks = -1;
    std::atomic<int> loadDone{0}, loadTotal{0};
    bool inUse(size_t i) const { return i >= use.size() || use[i]; }
    void refreshUse() {
        use.assign(tracks.size(), 1);
        const auto allowed = getAllowed ? getAllowed() : nullptr;
        if (allowed) for (size_t i = 0; i < tracks.size(); ++i) use[i] = allowed->count(tracks[i].id) ? 1 : 0;
        if (kind == 1 && getLeftOut) leftOut.setText(getLeftOut(), juce::dontSendNotification);
    }
    int usedCount() const {int n = 0; for (size_t i = 0; i < tracks.size(); ++i) n += inUse(i); return n;}

    mdark::HintSettings hints;
    mdark::ScoreParams score;
    const juce::String labVersion = juce::String(mdark::tunableVersionId());
    juce::String labVersionName() const { const auto* mv = mdark::findMeterVersion(labVersion.toStdString()); return mv ? juce::String(mv->version) : labVersion; }
    int mode = 0;

    void timerCallback() override {
        handlePending();
        auto store = getStore ? getStore() : nullptr;
        if (store == nullptr) return;
        const bool matchedNow = matchedChosen();
        if (!loading && !scoring && !measuring && !tuning && !deep && (!loaded || store.get() != loadedFor || (isShowing() && matchedNow != loadedMatched))) load(store);
        else if (loaded && !loading && !scoring && !measuring && !tuning && !deep && isShowing() && (store->seq() != loadedSeq || !pendingIds.empty())) applyChanges(store); //a new or changed track: just that track
        else if (loaded && !loading && !scoring && !measuring && !tuning && !deep && getFilterGen && getFilterGen() != seenGen) { //the Library's filters changed
            seenGen = getFilterGen();
            refreshUse(); origRanks = ranks(false); labRanks.clear(); scoreResults.assign(tracks.size(), {});
            recompute(); model.refresh();
        }
        else if (loaded && !loading && !scoring && !measuring && !tuning && !deep && isShowing() && pendingIds.empty() && getTracksGen && getTracksGen() != seenTracks) { //new tracks, tags or copies: the results so far stay
            seenTracks = getTracksGen(); const auto before = use; refreshUse();
            if (use != before) { origRanks = ranks(false); if (!labRanks.empty()) labRanks = ranks(true); recompute(); model.refresh(); }
        }
        if (loading && loadPhase.load() == 1) status.setText("Loading tracks: " + juce::String(loadDone.load()) + " of " + juce::String(loadTotal.load()) + " ...", juce::dontSendNotification);
        else if (loading && loadTotal.load() > 0)
            status.setText("Loading tracks ...", juce::dontSendNotification);
        followLive();
        if (measuring || tuning || deep) showHitProgress();
        if (kind == 1 && hits != nullptr) target.follow();
        if (kind == 1 && loaded && isShowing()) loadShapeBest();
        if (scoring) {
            status.setText((cancelScoring ? juce::String("Cancelling ... ") : juce::String()) + (lastWasSelection ? "Re-scoring the selected tracks: " + juce::String(scoreDone.load()) + " of " + juce::String(scoreTotal) + " ..." : "Re-scoring with the Lab settings: " + juce::String(scoreDone.load()) + " of " + juce::String(scoreTotal) + " tracks ..."), juce::dontSendNotification);
            if (scoreDone.load() >= scoreTotal) {
                scoring = false; setScoringButtons(false);
                if (cancelScoring) { scoreWork.clear(); status.setText("Cancelled. The earlier results are kept.", juce::dontSendNotification); }
                else {scoreResults = std::move(scoreWork); scoreWork.clear(); finishRescore();}
            }
        }
    }

    //---------------------------------------------------------------- tracks come from the track store
    juce::String labNewest() const { return labVersion; }
    bool matchedChosen() const { return getMatched ? getMatched() : true; }
    //the windows a grade was made from: the matched grades use the 96 kHz ones wherever they are stored; "as the file is" does so for the newest version only
    int labRate() const { return loadedMatched || labNewest() == juce::String(mdark::tunableVersionId()) ? 96000 : 0; }
    mdark::TrackStore::WindowKey labKey(bool blocks) const { return {labNewest(), labRate(), blocks}; }
    mdark::Table labGrades(mdark::TrackStore& store) const { return labRate() == 96000 ? store.readings(labNewest(), loadedMatched) : store.nativeGrades(labNewest()); }

    //Tracks for these ids from the store's memory (window data is read from disk only the first time anybody asks, and then kept in the store).
    static std::vector<Track> makeTracks(mdark::TrackStore& store, const mdark::TrackStore::WindowKey& key, const mdark::Table& g, const std::vector<juce::String>& ids, bool matched) {
        const auto tk = mdark::hits::tagKeys(store.customColumns());
        std::map<juce::String, size_t> gRow; for (size_t r = 0; r < g.rows.size(); ++r) gRow[g.get(r, "id")] = r;
        const mdark::TrackStore::WindowKey hintKey{mdark::Library::knownIds().front(), 0, false};   //a track the newest Meter has not measured yet: the hints can read the oldest version's windows, if they are still there
        std::vector<Track> out;
        for (auto& id : ids) {
            Track tr; tr.id = id;
            juce::StringArray row, head;
            if (store.indexRow(id, row, &head)) {
                auto f = [&](const char* k) { const int c = head.indexOf(k); return (c >= 0 && c < row.size()) ? row[c] : juce::String(); };
                tr.file = f("file"); tr.sr = f("sample_rate").getDoubleValue();
                { //what the search box looks in (the same fields as the Full table and the Overview), plus any value of yours
                    juce::String h = tr.file;
                    for (const char* k : {"artist", "title", "album", "year", "genre", "bpm_est", "key_est", "source"}) h << " " << f(k);
                    const auto mine = store.userValuesOf(id);
                    for (auto& kv : mine) h << " " << kv.second;
                    tr.hay = h.toLowerCase();
                    tr.chart = mdark::hits::readTag(tk, mine);
                    { const auto y = mine.find("year"); tr.chart.otherYear = (y != mine.end() && y->second.isNotEmpty() ? y->second : f("year")).getIntValue(); }
                    auto num = [&](const char* k) { const juce::String v = f(k); return v.containsAnyOf("0123456789") ? v.getDoubleValue() : std::nan(""); };
                    tr.lufs = num("lufs_integrated"); tr.peakDb = num("peak_dbfs"); tr.length = num("duration_s");
                    const auto a = mine.find("artist"); tr.artist = a != mine.end() && a->second.isNotEmpty() ? a->second : f("artist");
                    const auto b = mine.find("bpm"); tr.bpm = b != mine.end() && b->second.isNotEmpty() ? b->second.getDoubleValue() : num("bpm_est");
                }
                auto gr = gRow.find(id);
                if (gr != gRow.end()) {tr.grade = g.get(gr->second, "grade"); tr.gradeBonus = g.get(gr->second, "bonus"); tr.letterValue = g.get(gr->second, "letter_value").getDoubleValue();}
                tr.w2 = store.windows(key, id);
                if (tr.w2) tr.sr = tr.w2->sr;
                tr.w = tr.w2 ? tr.w2 : store.windows(hintKey, id);
            } else if (key.fromBlocks) { //records shared with you (lean-shared) that carry a replay block are regraded too
                auto rec = store.shared(id);
                if (rec == nullptr || rec->replay.empty()) continue;
                const auto& lr = *rec;
                tr.w2 = tr.w = store.windows(key, id); if (!tr.w) continue;
                tr.file = sharedRecordName(lr, id) + " (shared)"; tr.artist = juce::String(lr.get("artist"));
                tr.grade = juce::String(lr.get("grade")); tr.letterValue = juce::String(lr.get("letter_value")).getDoubleValue();
                tr.sr = tr.w->sr;
                const auto* mv = mdark::findMeterVersion(key.version.toStdString());
                if (mv != nullptr && (mv->version != lr.get("meter_version") || matched != (lr.get("level") == "matched"))) { //graded by another Meter, or at another level choice: work it out here, so the lab's numbers compare like with like
                    const auto res = mdark::gradeWindows(*mv, tr.sr, tr.w->names, tr.w->values, matched);
                    tr.grade = juce::String(res.grade); tr.letterValue = res.letterValue;
                }
                const int b = mdark::gradeNumber(tr.grade.toStdString()); tr.gradeBonus = b > 0 ? juce::String(b) : juce::String();
                tr.hay = (tr.file + " " + juce::String(lr.get("artist")) + " " + juce::String(lr.get("title")) + " " + juce::String(lr.get("album")) + " " + juce::String(lr.get("year")) + " " + juce::String(lr.get("genre")) + " " + juce::String(lr.get("source"))).toLowerCase();
            } else continue;
            if (tr.w || tr.w2) out.push_back(std::move(tr));
        }
        return out;
    }

    //The first load of a library (and after the Meter version, replay blocks or level choice change). The window data goes into the store, so doing this again is quick.
    void load(std::shared_ptr<mdark::TrackStore> store) {
        loading = true; loadPhase = 0;
        loadedFor = store.get(); loadedSeq = store->seq(); pendingIds.clear(); pendingRegrade.clear(); //changes after this moment are put in one by one afterwards
        loadedMatched = matchedChosen(); loadDone = 0; loadTotal = 0;
        status.setText("Loading tracks ...", juce::dontSendNotification);
        juce::Component::SafePointer<LabView> sp(this);
        const bool fromBlocks = useBlocks;
        const auto key = labKey(fromBlocks); const mdark::Table g = labGrades(*store); const bool matched = loadedMatched;
        const juce::uint32 t0 = juce::Time::getMillisecondCounter();
        pool.addJob([this, sp, store, fromBlocks, key, g, matched, t0] {
            std::vector<juce::String> ids;
            { const auto idx = store->index(); for (size_t r = 0; r < idx.rows.size(); ++r) ids.push_back(idx.get(r, "id")); }
            if (fromBlocks) for (auto& sid : store->sharedIds()) ids.push_back(sid);
            loadPhase = 1; loadDone = 0; loadTotal = (int)ids.size();
            store->loadWindows(key, ids, [&](int d, int n) {loadDone = d; loadTotal = n;}, [&] {return sp == nullptr;});   //several cores; what the store already has is not read again
            std::vector<Track> t = makeTracks(*store, key, g, ids, matched);
            const double secs = (juce::Time::getMillisecondCounter() - t0) / 1000.0;
            juce::MessageManager::callAsync([this, sp, t = std::move(t), secs]() mutable {
                if (sp == nullptr) return;
                ++generation; //a hint calculation still running on the old list stops
                {const juce::ScopedLock sl(dataLock); tracks = std::move(t);}
                loading = false; loaded = true; loadPhase = 0;
                loadNote = "Loaded " + juce::String((int)tracks.size()) + " tracks in " + juce::String(secs, 1) + " s";
                seenGen = getFilterGen ? getFilterGen() : 0;
                refreshUse();
                scoreResults.assign(tracks.size(), {}); origRanks = ranks(false); labRanks.clear();
                recompute();
                if (mode == 1) status.setText(loadNote, juce::dontSendNotification);
            });
        });
    }

    //The store reported new / changed / removed tracks: only those tracks are touched (a changed value of yours re-reads nothing but that track's text).
    void applyChanges(const std::shared_ptr<mdark::TrackStore>& store) {
        using K = mdark::StoreChange;
        if (store->seq() != loadedSeq) {
            std::vector<K> ch; uint64_t now = 0;
            if (!store->changesSince(loadedSeq, ch, now)) { loaded = false; return; } //the log is too old: start again (quick, the data is in the store)
            loadedSeq = now;
            for (auto& c : ch) {
                if (c.kind == K::Reset || (c.kind == K::Shared && useBlocks)) { loaded = false; return; }
                if (c.id.isEmpty()) continue; //columns, or lean records of many tracks: nothing the LAB shows depends on them
                if (c.kind == K::Removed) { removeTrack(c.id); continue; }
                if (c.kind == K::Added || c.kind == K::Regraded || c.kind == K::Values || (c.kind == K::Lean && useBlocks)) {
                    if (std::find(pendingIds.begin(), pendingIds.end(), c.id) == pendingIds.end()) pendingIds.push_back(c.id);
                    if (c.kind == K::Regraded || c.kind == K::Added || c.kind == K::Lean) pendingRegrade.insert(c.id);
                }
            }
        }
        if (pendingIds.empty()) return;
        const size_t n = juce::jmin<size_t>(pendingIds.size(), 25);
        std::vector<juce::String> batch(pendingIds.begin(), pendingIds.begin() + (long)n);
        pendingIds.erase(pendingIds.begin(), pendingIds.begin() + (long)n);
        auto nt = makeTracks(*store, labKey(useBlocks), labGrades(*store), batch, loadedMatched);
        ++generation; //a hint calculation still running stops, so the list can be changed at once
        const auto allowed = getAllowed ? getAllowed() : nullptr;
        {
            const juce::ScopedLock sl(dataLock);
            std::map<juce::String, size_t> at; for (size_t i = 0; i < tracks.size(); ++i) at[tracks[i].id] = i;
            for (auto& t : nt) {
                auto f = at.find(t.id);
                if (f != at.end()) { const bool reg = pendingRegrade.count(t.id) > 0; tracks[f->second] = std::move(t); if (reg && f->second < scoreResults.size()) scoreResults[f->second] = {}; }
                else {
                    at[t.id] = tracks.size(); use.resize(tracks.size(), 1); scoreResults.resize(tracks.size());
                    use.push_back(allowed ? (allowed->count(t.id) ? 1 : 0) : 1); scoreResults.push_back({}); tracks.push_back(std::move(t));
                }
            }
        }
        for (auto& id : batch) pendingRegrade.erase(id);
        if (pendingIds.empty()) refreshUse(); //a new track, an artist or a chart tag can change which copy of a song is used
        origRanks = ranks(false);
        if (!labRanks.empty()) labRanks = ranks(true);
        if (pendingIds.empty()) recompute(); //the hints are worked out once the last batch is in (not after every batch of a big change)
        model.refresh();
    }
    void removeTrack(const juce::String& id) {
        pendingIds.erase(std::remove(pendingIds.begin(), pendingIds.end(), id), pendingIds.end());
        size_t i = 0; while (i < tracks.size() && tracks[i].id != id) ++i;
        if (i >= tracks.size()) return;
        ++generation;
        {const juce::ScopedLock sl(dataLock); tracks.erase(tracks.begin() + (long)i); if (i < use.size()) use.erase(use.begin() + (long)i); if (i < scoreResults.size()) scoreResults.erase(scoreResults.begin() + (long)i);}
        hintResults.clear();
        origRanks = ranks(false); if (!labRanks.empty()) labRanks = ranks(true);
        recompute(); model.refresh();
    }

    //---------------------------------------------------------------- hints
    //the stored windows of every track, in the list's order; a track the filters leave out is skipped (call with dataLock held)
    std::vector<mdark::HintTrack> hintTracks(const std::vector<char>& used) const {
        std::vector<mdark::HintTrack> out(tracks.size());
        for (size_t i = 0; i < tracks.size(); ++i) if (!tracks[i].core().empty() && (i >= used.size() || used[i])) out[i] = {&tracks[i].names(), &tracks[i].core()};
        return out;
    }
    void recompute() {
        if (mode != 0) {model.refresh(); return;}
        const int gen = ++generation;
        const mdark::HintSettings s = hints;
        const std::vector<char> useCopy = use;
        juce::Component::SafePointer<LabView> sp(this);
        pool.addJob([this, sp, gen, s, useCopy] {
            std::vector<mdark::HintTrackResult> res;
            {
                const juce::ScopedLock sl(dataLock);
                res = mdark::simulateMany(hintTracks(useCopy), s, [&] { return generation.load() != gen; });
                if (generation.load() != gen) return; //a newer change is coming
            }
            juce::MessageManager::callAsync([this, sp, gen, res = std::move(res)]() mutable {
                if (sp == nullptr || generation.load() != gen) return;
                hintResults = std::move(res);
                summarise();
                model.refresh(); dist.repaint();
            });
        });
    }
    //LEVEL TEST: the library's tracks replayed 0, 6, 12, 18 and 24 dB quieter through the hint maths with the current settings; shows how far each reading moves (target 0)
    void runLevelTest() {
        if (!loaded || loading || testing) return;
        testing = true;
        status.setText("Level test: replaying every track at five levels ...", juce::dontSendNotification);
        const mdark::HintSettings s = hints;
        juce::Component::SafePointer<LabView> sp(this);
        pool.addJob([this, sp, s] {
            std::vector<mdark::LevelTestRow> rows;
            {
                const juce::ScopedLock sl(dataLock);
                std::vector<mdark::HintTrack> tr;
                for (size_t i = 0; i < tracks.size(); ++i) if (!tracks[i].core().empty() && inUse(i)) tr.push_back({&tracks[i].names(), &tracks[i].core()});
                rows = mdark::levelTest(tr, s, {0.0, -6.0, -12.0, -18.0, -24.0}, [&] { return sp == nullptr; });
            }
            const juce::String text = juce::String(mdark::levelTestReport(rows)) +
                "\nHow to read it: each number is how far, on average, a reading (or the share of time a hint shows) moves when the same music is played that much quieter. "
                "0 = the hint does not care about level. 'audible' is the share of the track the hints count at that level.\n"
                "The settings used are the ones on the left now.";
            juce::MessageManager::callAsync([this, sp, text] {
                if (sp == nullptr) return;
                testing = false;
                summarise();
                auto* w = new juce::AlertWindow("Level test", {}, juce::MessageBoxIconType::NoIcon, this);
                auto* ed = new juce::TextEditor();
                ed->setMultiLine(true); ed->setReadOnly(true); ed->setText(text); ed->setSize(820, 360);
                ed->setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
                w->addCustomComponent(ed);
                w->addButton("Close", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                w->enterModalState(true, juce::ModalCallbackFunction::create([ed](int) { delete ed; }), true);
            });
        });
    }
    void summarise() {
        if (mode != 0) return;
        int n = 0, under[3] = {}, over[3] = {};
        for (auto& r : hintResults) {
            if (r.audible == 0) continue;
            ++n; for (int k = 0; k < 3; ++k) {under[k] += r.under[k] > 0.5; over[k] += r.over[k] > 0.5;}
        }
        juce::String t = juce::String(n) + " tracks" + (usedCount() < (int)tracks.size() ? " (filtered from " + juce::String((int)tracks.size()) + ")" : juce::String()) + ".  Lit most of the time:";
        for (int k = 0; k < 3; ++k) t << (k ? "   |   " : "  ") << kSwing[k][1] << " " << under[k] << ", " << kSwing[k][2] << " " << over[k];
        if (fitNote.isNotEmpty()) t = fitNote + "   " + t;
        if (sentNote.isNotEmpty()) t = sentNote + "   " + t;
        status.setText(t + (loadNote.isNotEmpty() ? "      (" + loadNote + ")" : juce::String()), juce::dontSendNotification);
    }
    static constexpr const char* kSwing[3][3] = {{"foundation", "steady", "wild"}, {"punch", "dynamic", "squashed"}, {"tone", "warm", "bright"}};
    static constexpr const char* kMarks[3][3] = {{"tune0", "tune9", "tune1"}, {"tune2", "tune11", "tune3"}, {"tune4", "tune18", "tune5"}}; //low distance, balance point, high distance
    juce::String fitNote;
    //The scale, balance point and ends of all three swing bars, from the tracks in the list (see mdark::fitHints)
    void setFromLibrary(double share) {
        if (fitting) return;
        if (!loaded || loading) {status.setText("Wait until the tracks have finished loading, then press it again.", juce::dontSendNotification); return;}
        fitting = true; fromLibrary.setEnabled(false);
        status.setText("Reading how your library moves ...", juce::dontSendNotification);
        const mdark::HintSettings start = hints; const std::vector<char> useCopy = use;
        juce::Component::SafePointer<LabView> sp(this);
        pool.addJob([this, sp, start, useCopy, share] {
            mdark::HintSettings s = start; bool ok = false; int n = 0;
            {
                const juce::ScopedLock sl(dataLock);
                const auto tr = hintTracks(useCopy); for (auto& t : tr) n += t.values != nullptr;
                ok = mdark::fitHints(tr, s, share, [&] { return sp == nullptr; });
            }
            juce::MessageManager::callAsync([this, sp, s, ok, n, share] {
                if (sp == nullptr) return;
                fitting = false; fromLibrary.setEnabled(true);
                if (!ok) {status.setText("Add a few more tracks first (at least 5).", juce::dontSendNotification); return;}
                hints = s;
                fitNote = "Set from " + juce::String(n) + " tracks, " + juce::String(juce::roundToInt(share*100)) + "% of the time lights each side.";
                buildSettings(); recompute(); sendToMeter(false);
            });
        });
    }

    static juce::File meterFolder() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("meterDARK"); }
    juce::String sentNote; std::vector<double> lastSent;
    //hintLAB opens on what meterDARK was last sent, not on the factory values
    void loadSent() {
        std::unique_ptr<juce::XmlElement> x(juce::XmlDocument::parse(meterFolder().getChildFile("lab-tuning.xml")));
        if (kind == 1 || x == nullptr || !x->hasTagName("meterlabtuning")) return;
        const bool foundation = x->hasAttribute("moveRange"), detail = x->hasAttribute("toneRange"); //older files measured these two differently
        for (size_t i = 0; i < mdark::hintParams().size(); ++i) {
            const auto& p = mdark::hintParams()[i]; const juce::String k(p.key), group(p.group);
            if (!x->hasAttribute(k) || (group == "foundation" && !foundation) || (group == "detail" && !detail)) continue;
            hints.v[i] = juce::jlimit(p.lo, p.hi, x->getDoubleAttribute(k));
        }
        if (foundation && detail) lastSent = hints.v;
    }
    //hintLAB off: its file goes, and what it wrote into meterDARK's default preset. An open meterDARK notices within a second or two and goes back to the limits it takes from the hits.
    void leaveHintLab() {
        const auto dir = meterFolder(); const auto f = dir.getChildFile("lab-tuning.xml"), defaults = dir.getChildFile("defaults.xml"); bool ok = !f.existsAsFile() || f.deleteFile();
        std::unique_ptr<juce::XmlElement> d(juce::XmlDocument::parse(defaults));
        if (d != nullptr && d->hasTagName("meterdefaults") && d->hasAttribute("fromlab")) {
            for (auto& p : mdark::hintParams()) if (juce::String(p.key).startsWith("tune")) d->setAttribute(p.key, p.def);
            d->setAttribute("ver", 17); d->setAttribute("hitbars", 7); d->setAttribute("labexport", "0"); d->removeAttribute("fromlab"); ok = d->writeTo(defaults) && ok;
        }
        lastSent = hints.v; sentNote = ok ? "hintLAB is off: meterDARK uses the limits it takes from the hits." : "COULD NOT change the files in " + dir.getFullPathName() + "."; summarise();
    }
    //Every change you make in hintLAB goes to meterDARK by itself (report = false); the button does the same and lists what differs from factory
    void sendToMeter(bool report) {
        if (!report && hints.v == lastSent) return;
        //1. the constants, for meterDARK to read (lab-tuning.xml). 2. the trigger settings, into meterDARK's saved default preset (defaults.xml)
        const int pluginVersion = 17; //the preset / project version meterDARK writes (its PluginProcessor::saveUserDefaults); keep in step with the plugin
        const juce::File dir = meterFolder();
        dir.createDirectory();

        juce::StringArray changed; //what differs from the factory values, shown to the user afterwards
        for (size_t i = 0; i < mdark::hintParams().size(); ++i) {
            const auto& p = mdark::hintParams()[i];
            if (std::fabs(hints.v[i] - p.def) < 1.0e-9) continue;
            changed.add(juce::String(juce::String(p.group) == "detail" ? "tone" : p.group) + ": " + p.label + " = " + juce::String(hints.v[i], p.decimals) + p.unit + "   (factory " + juce::String(p.def, p.decimals) + p.unit + ")  "
                        + "[live]");
        }

        juce::XmlElement lab("meterlabtuning");
        lab.setAttribute("ver", 1);
        for (size_t i = 0; i < mdark::hintParams().size(); ++i) {
            const auto& p = mdark::hintParams()[i];
            lab.setAttribute(p.key, hints.v[i]); //the constants and the trigger settings: all of it applies to an open meterDARK within a second
        }
        lab.setAttribute("exported", juce::Time::getCurrentTime().toISO8601(true));
        const bool ok1 = lab.writeTo(dir.getChildFile("lab-tuning.xml"));

        //The default preset. meterDARK steps an older file forward when it loads it (version 17 is the current one: the swing bars' factory limits come from the hits), so a file we change is written in the current form.
        const juce::File defaults = dir.getChildFile("defaults.xml");
        std::unique_ptr<juce::XmlElement> d(juce::XmlDocument::parse(defaults));
        bool replacedOld = false;
        if (d != nullptr && d->hasTagName("meterdefaults")) {
            if (!d->hasAttribute("fromlab")) defaults.copyFileTo(dir.getChildFile("defaults-before-lab.xml")); //your own preset, not one written here
            const int oldVer = d->getIntAttribute("ver", 1);
            if (oldVer < 7) {d = std::make_unique<juce::XmlElement>("meterdefaults"); replacedOld = true;} //too old to carry forward: start from the factory preset (the old file is kept)
            else {
                if (oldVer < 14) d->setAttribute("tune17", 0.0); //the swing bars show
            }
        } else d = std::make_unique<juce::XmlElement>("meterdefaults");
        d->setAttribute("ver", pluginVersion); d->setAttribute("fromlab", 1); d->setAttribute("hitbars", 0); //(the swing bars do not follow the hits while hintLAB sets them)
        for (size_t i = 0; i < mdark::hintParams().size(); ++i) {
            const auto& p = mdark::hintParams()[i];
            if (juce::String(p.key).startsWith("tune")) d->setAttribute(p.key, hints.v[i]);
        }
        const bool ok2 = d->writeTo(defaults);
        if (ok1 && ok2) lastSent = hints.v;
        sentNote = ok1 && ok2 ? "In meterDARK since " + juce::Time::getCurrentTime().toString(false, true, false, true) + "." : "COULD NOT write to " + dir.getFullPathName() + ".";
        summarise();
        if (!report) return;

        juce::String msg;
        if (!(ok1 && ok2)) msg = "Could not write to " + dir.getFullPathName();
        else {
            if (changed.isEmpty()) msg << "Every value is a factory value, so meterDARK will read exactly as it did before. Change something in hintLAB first to see a difference.\n\n";
            else {
                msg << juce::String(changed.size()) << (changed.size() == 1 ? " setting differs" : " settings differ") << " from factory:\n";
                for (int i = 0; i < changed.size() && i < 14; ++i) msg << "   " << changed[i] << "\n";
                if (changed.size() > 14) msg << "   ... and " << juce::String(changed.size() - 14) << " more\n";
                msg << "\n";
            }
            msg << "Every setting reaches a meterDARK that is already open within a second, and is also saved in your default preset, so new ones start with it.\n"
                   "A project saved before this takes the new settings over when you open it. What you change in the plugin afterwards stays.\n"
                   "They only move the swing bars, never the grade.\n";
            if (replacedOld) msg << "\nYour old default preset was from a much older meterDARK, so it was replaced by the factory one with these settings.\n";
            msg << "\nYour previous default preset was kept as defaults-before-lab.xml in\n" + dir.getFullPathName();
        }
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Send to meterDARK", msg, "OK", this);
    }

    //---------------------------------------------------------------- scoring
    std::vector<int> ranks(bool lab, const std::vector<char>* only = nullptr) const { //Chris's order: numbered first (1 up), then by letter value
        std::vector<size_t> order;
        for (size_t i = 0; i < tracks.size(); ++i) if (inUse(i) && (!lab || scoreResults[i].done) && (!only || (*only)[i])) order.push_back(i);
        auto key = [&](size_t i) {
            const juce::String b = lab ? juce::String(scoreResults[i].bonus) : tracks[i].gradeBonus;
            const double lv = lab ? scoreResults[i].letterValue : tracks[i].letterValue;
            return b.trim().isNotEmpty() ? b.trim().trimCharactersAtStart("+").getDoubleValue() : 1000.0 - lv;
        };
        std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {return key(a) < key(b);});
        std::vector<int> r(tracks.size(), 0);
        for (size_t k = 0; k < order.size(); ++k) r[order[k]] = (int)k + 1;
        return r;
    }
    std::atomic<bool> cancelScoring{false};
    void setScoringButtons(bool running) {
        rescoreButton.setButtonText(running && !lastWasSelection ? "Cancel" : "Re-score library");
        selectedButton.setButtonText(running && lastWasSelection ? "Cancel" : "Re-score selected");
    }
    //Nothing is scored until one of the two buttons is pressed. Pressing either one again while it runs cancels it.
    void rescore(bool selection = false) {
        if (scoring) { cancelScoring = true; return; }
        if (measuring || tuning || deep) { status.setText("Wait until the step above has finished, or press it again to cancel it.", juce::dontSendNotification); return; }
        if (loading || !loaded) { //the track data is being (re)loaded (after switching replay blocks): scoring now would read data that is about to be replaced
            status.setText("The tracks are still loading; press it again when the loading has finished.", juce::dontSendNotification);
            return;
        }
        if (tracks.empty()) return;
        std::vector<char> picked;
        if (selection) { //the rows selected in the list
            picked.assign(tracks.size(), 0); int n = 0;
            const auto rows = table.getSelectedRows();
            for (int k = 0; k < rows.size(); ++k) { const int r = rows[k]; if (r >= 0 && r < (int)model.order.size()) { picked[(size_t)model.order[(size_t)r]] = 1; ++n; } }
            if (n == 0) { status.setText("Select some tracks in the list first (click one, Ctrl/Shift-click for several), then press Re-score selected.", juce::dontSendNotification); return; }
        }
        lastWasSelection = selection; liveOn = false; ++liveRun; liveKey.clear();
        refreshUse(); origRanks = ranks(false);
        sampleMask.assign(tracks.size(), 1);
        if (selection) sampleMask = picked;
        cancelScoring = false;
        scoring = true; scoreDone = 0; scoreTotal = 0; for (size_t i = 0; i < tracks.size(); ++i) scoreTotal += (inUse(i) && sampleMask[i]) ? 1 : 0;
        scoreWork.assign(tracks.size(), {});
        if (scoreTotal == 0) {scoring = false; status.setText("No track passes the Library's filters.", juce::dontSendNotification); return;}
        setScoringButtons(true);
        const mdark::ScoreParams s = score; const std::string ver = labVersion.toStdString(); scoredWith = s;
        const bool matched = loadedMatched;
        for (size_t i = 0; i < tracks.size(); ++i) {
            if (!inUse(i) || !sampleMask[i]) continue;
            pool.addJob([this, i, s, matched, ver] {
                mdark::scoreParams() = s; //this thread's settings
                ScoreRow row;
                if (cancelScoring) { ++scoreDone; return; }
                {
                    const Track& t = tracks[i];
                    if (!t.core2().empty()) {
                        std::vector<float> scaled; const std::vector<float>* src = &t.core2();
                        if (matched) {scaled = mdark::levelMatched(t.names2(), t.core2()); src = &scaled;}
                        try { //one odd track (a damaged replay block, say) must never take the app down
                            auto run = mdark::createTunableRun(ver, t.sr > 1000.0 ? t.sr : 96000.0, 1);
                            for (size_t w = 0; w + t.names2().size() <= src->size(); w += t.names2().size()) run->feedWindow(t.names2(), &(*src)[w]);
                            const auto res = run->result();
                            row.grade = juce::String(res.grade); row.bonus = juce::String(res.bonus); row.letterValue = res.letterValue;
                        } catch (...) { row.grade = {}; }
                    }
                    row.done = true;
                }
                scoreWork[i] = row;
                ++scoreDone;
            });
        }
    }
    //your own version's grades for the Library's "My grade" column. With Chris's own settings there is no version of yours, so the column goes.
    void saveMine() {
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr) return;
        const juce::File f = lib->folder.getChildFile("my-grades.csv"); const mdark::ScoreParams chris; bool same = true;
        for (auto& p : mdark::scoreParamInfo()) if (p.level < 2 && std::fabs(scoredWith.*(p.member) - chris.*(p.member)) > 1.0e-9) same = false;
        if (same) {f.deleteFile(); return;}
        mdark::Table t; t.header = juce::StringArray{"id", "grade"};
        for (size_t i = 0; i < tracks.size(); ++i) if (i < scoreResults.size() && scoreResults[i].done && !tracks[i].file.endsWith(" (shared)")) t.rows.push_back({tracks[i].id, scoreResults[i].grade});
        t.save(f);
    }
    mdark::ScoreParams scoredWith;
    static juce::String shownGrade(const juce::String& g) { return g.isEmpty() ? juce::String("1000+") : g; }
    void finishRescore() {
        if (lastWasSelection) { //just the tracks you picked: what happened to each (the rank columns stay empty)
            labRanks.clear();
            int n = 0, changed = 0;
            for (size_t i = 0; i < tracks.size(); ++i) if (inUse(i) && sampleMask[i] && scoreResults[i].done) { ++n; changed += scoreResults[i].grade != tracks[i].grade; }
            juce::String msg = "Selected " + juce::String(n) + " track" + (n == 1 ? "" : "s") + ": " + juce::String(changed) + " grade" + (changed == 1 ? "" : "s") + " changed.";
            int shown = 0;
            for (size_t i = 0; i < tracks.size() && shown < 3; ++i) if (inUse(i) && sampleMask[i] && scoreResults[i].done) { msg << "   " << tracks[i].file.upToLastOccurrenceOf(".", false, false).substring(0, 28) << ": " << shownGrade(tracks[i].grade) << " -> " << shownGrade(scoreResults[i].grade); ++shown; }
            status.setText(msg, juce::dontSendNotification); model.refresh(); return;
        }
        saveMine();
        labRanks = ranks(true);
        int changed = 0, moved = 0;
        for (size_t i = 0; i < tracks.size(); ++i) if (inUse(i)) {changed += scoreResults[i].grade != tracks[i].grade; moved += labRanks[i] != origRanks[i];}
        status.setText("Lab scoring (Meter " + labVersionName() + "):  " + juce::String(changed) + " of "
                       + juce::String(usedCount()) + " grades changed,  " + juce::String(moved) + " tracks moved in the ranking.", juce::dontSendNotification);
        model.refresh();
    }
    static juce::File gradeTuningFile() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("meterDARK").getChildFile("grade-tuning.xml"); }
    //GRADELAB -> meterDARK: the scoring constants into grade-tuning.xml, which meterDARK reads live into its tuned copy of Chris's meter (never into Chris's own).
    //Only applies when meterDARK is built on the same original Meter version these settings were tuned on.
    void exportGradeToMeter() {
        const mdark::ScoreParams defaults;
        juce::XmlElement x("metergradetuning");
        x.setAttribute("ver", 1);
        x.setAttribute("meterVersion", labVersion);
        juce::StringArray changed;
        const auto& used = mdark::tunableSettingsUsed(labVersion.toStdString());
        for (auto& p : mdark::scoreParamInfo()) {
            const juce::String key(p.key);
            if (p.level == 2 || std::find(used.begin(), used.end(), std::string(p.key)) == used.end()) continue;
            const double v = score.*(p.member), d = defaults.*(p.member);
            const bool differs = std::fabs(v - d) > 1.0e-12;
            x.setAttribute(key, v);
            if (differs) changed.add(juce::String(p.label) + " = " + juce::String(v, p.decimals) + "   (original " + juce::String(d, p.decimals) + ")");
        }
        x.setAttribute("exported", juce::Time::getCurrentTime().toISO8601(true));
        gradeTuningFile().getParentDirectory().createDirectory();
        const bool ok = x.writeTo(gradeTuningFile());
        juce::String msg;
        if (!ok) msg = "Could not write " + gradeTuningFile().getFullPathName();
        else {
            const juce::String ver = labVersionName();
            if (changed.isEmpty()) msg << "Every setting is Chris's original value, so meterDARK scores exactly as before (no gradeLAB marker).\n";
            else { msg << juce::String(changed.size()) << " setting" << (changed.size() == 1 ? "" : "s") << " differ from Chris's Meter " << ver << ":\n"; for (auto& c : changed) msg << "   " << c << "\n"; }
            msg << "\nEvery meterDARK built on Meter " << ver << " picks this up within a second, even while open: the grade and its colours come from these settings, "
                   "\"gradeLAB\" shows in yellow on its bottom row and the grade gets a *. Click \"gradeLAB\" there to switch it off for that meter; "
                   "\"meterDARK back to Chris's grade\" here switches it off for all of them.\n"
                   "It needs a meterDARK from 28 December 2026 or later: older ones ignore the weight, match, build and spread settings.\n"
                   "A meterDARK built on another Meter version ignores the file (it shows \"gradeLAB (other Meter version)\").\n";
        }
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Send to meterDARK", msg, "OK", this);
    }
    //---------------------------------------------------------------- step 1: chart tags
    void chooseCharts() {
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr || busy()) return;
        chooser = std::make_unique<juce::FileChooser>("Choose the chart list (analyser_tracks.csv)", lastCharts.existsAsFile() ? lastCharts : juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Downloads"), "*.csv");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, lib](const juce::FileChooser& fc) {
            const auto f = fc.getResult(); if (!f.existsAsFile()) return;
            lastCharts = f;
            auto rowsRead = std::make_shared<std::vector<mdark::hits::ChartRow>>();
            const auto wrong = mdark::hits::loadCharts(f, *rowsRead);
            if (wrong.isNotEmpty()) {juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Chart list", wrong, "OK", this); return;}
            status.setText("Looking for the chart songs in your library ...", juce::dontSendNotification);
            matching = true; juce::Component::SafePointer<LabView> sp(this);
            pool.addJob([this, sp, lib, rowsRead] {
                auto m = std::make_shared<mdark::hits::Matches>(mdark::hits::matchCharts(*lib, *rowsRead));
                juce::MessageManager::callAsync([this, sp, lib, rowsRead, m] { if (sp == nullptr) return; matching = false; if (m->unsure.empty()) finishTagging(lib, rowsRead, m, {}); else askUnsure(lib, rowsRead, m); });
            });
        });
    }
    using ChartRows = std::shared_ptr<std::vector<mdark::hits::ChartRow>>; using Found = std::shared_ptr<mdark::hits::Matches>;
    //the matches that need a person: tick the right ones
    struct CheckList : public juce::Component, private juce::ListBoxModel {
        ChartRows rowsRead; Found m; std::vector<char> tick; juce::ListBox list; juce::Label top; juce::TextButton ok{"Tag the ticked ones too"}, none{"Tag only the sure ones"}, all{"Tick all"}; std::function<void(std::vector<char>)> done;
        CheckList(ChartRows r, Found f) : rowsRead(std::move(r)), m(std::move(f)), tick(m->unsure.size(), 0) {
            for (auto* b : {&ok, &none, &all}) {addAndMakeVisible(b); styleButton(*b);}
            addAndMakeVisible(top); top.setColour(juce::Label::textColourId, kText);
            top.setText(juce::String((int)m->sure.size()) + " tracks matched for certain. These " + juce::String((int)m->unsure.size()) + " need your eye: click the ones that are right.", juce::dontSendNotification);
            addAndMakeVisible(list); list.setModel(this); list.setRowHeight(38); list.setColour(juce::ListBox::backgroundColourId, kBg);
            all.onClick = [this] { const bool on = std::find(tick.begin(), tick.end(), 0) != tick.end(); std::fill(tick.begin(), tick.end(), on ? 1 : 0); all.setButtonText(on ? "Untick all" : "Tick all"); list.repaint(); };
            ok.onClick = [this] { finish(tick); }; none.onClick = [this] { finish({}); };
            setSize(760, 480);
        }
        void finish(std::vector<char> t) { auto d = done; if (auto* w = findParentComponentOfClass<juce::DialogWindow>()) w->exitModalState(0); if (d) d(std::move(t)); }
        void paint(juce::Graphics& g) override { g.fillAll(kBg); }
        void resized() override { auto r = getLocalBounds().reduced(12); top.setBounds(r.removeFromTop(26)); auto b = r.removeFromBottom(32); r.removeFromBottom(8); ok.setBounds(b.removeFromRight(190)); b.removeFromRight(8); none.setBounds(b.removeFromRight(180)); all.setBounds(b.removeFromLeft(110)); list.setBounds(r); }
        int getNumRows() override { return (int)m->unsure.size(); }
        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool) override {
            if (row < 0 || row >= (int)m->unsure.size()) return;
            const auto& u = m->unsure[(size_t)row]; const auto& c = (*rowsRead)[(size_t)u.row];
            g.fillAll(row % 2 ? kRowAlt : kBg);
            const juce::Rectangle<float> box(8.0f, (float)h*0.5f - 8.0f, 16.0f, 16.0f); g.setColour(kDim); g.drawRect(box, 1.0f); if (tick[(size_t)row]) {g.setColour(kAccent); g.fillRect(box.reduced(3.0f));}
            g.setFont(juce::Font(14.0f)); g.setColour(kText); g.drawText(u.track, 34, 2, w/2 - 40, h/2, juce::Justification::centredLeft, true);
            g.drawText(c.name() + "  (" + juce::String(c.year) + (c.nearMiss ? ", near miss)" : ", no. " + juce::String(c.best) + ")"), w/2, 2, w/2 - 8, h/2, juce::Justification::centredLeft, true);
            g.setFont(juce::Font(12.0f)); g.setColour(kDim); g.drawText((u.folder.isNotEmpty() ? "in \"" + u.folder + "\":  " : juce::String()) + u.why, 34, h/2, w - 42, h/2 - 2, juce::Justification::centredLeft, true);
        }
        void listBoxItemClicked(int row, const juce::MouseEvent&) override { if (row >= 0 && row < (int)tick.size()) {tick[(size_t)row] = !tick[(size_t)row]; list.repaintRow(row);} }
    };
    void askUnsure(std::shared_ptr<mdark::Library> lib, ChartRows rowsRead, Found m) {
        auto* c = new CheckList(rowsRead, m); juce::Component::SafePointer<LabView> sp(this);
        c->done = [this, sp, lib, rowsRead, m](std::vector<char> t) { if (sp != nullptr) finishTagging(lib, rowsRead, m, t); };
        status.setText("Nothing is tagged until you choose.", juce::dontSendNotification);
        juce::DialogWindow::LaunchOptions o; o.content.setOwned(c); o.dialogTitle = "Which of these are right?"; o.dialogBackgroundColour = kBg; o.componentToCentreAround = this; o.useNativeTitleBar = true; o.resizable = true; o.launchAsync();
    }
    void finishTagging(std::shared_ptr<mdark::Library> lib, ChartRows rowsRead, Found m, const std::vector<char>& ticked) {
        auto take = std::make_shared<std::vector<mdark::hits::Match>>(m->sure); std::set<int> have; for (size_t i = 0; i < m->unsure.size(); ++i) if (i < ticked.size() && ticked[i]) take->push_back(m->unsure[i]);
        for (auto& t : *take) have.insert(t.row);
        matching = true; status.setText("Writing the chart tags ...", juce::dontSendNotification);
        juce::Component::SafePointer<LabView> sp(this);
        pool.addJob([this, sp, lib, rowsRead, m, take, have] {
            const int n = mdark::hits::applyCharts(*lib, *rowsRead, *take);
            //what is still missing, starter songs first: a list to shop from
            std::map<int, std::pair<int, int>> perBatch; std::vector<int> miss;
            for (int i : m->missing) if (!have.count(i)) miss.push_back(i);
            for (auto& c : *rowsRead) ++perBatch[c.batch].second;
            for (int i : miss) ++perBatch[(*rowsRead)[(size_t)i].batch].first;
            std::stable_sort(miss.begin(), miss.end(), [&](int a, int b) {return (*rowsRead)[(size_t)a].batch < (*rowsRead)[(size_t)b].batch;});
            juce::String csv = "batch,chart_year,position,artist,title\r\n"; auto q = [](const juce::String& x) {return "\"" + x.replace("\"", "\"\"") + "\"";};
            for (int i : miss) {const auto& c = (*rowsRead)[(size_t)i]; csv << c.batch << "," << c.year << "," << (c.nearMiss ? "near miss" : juce::String(c.best)) << "," << q(c.artist) << "," << q(c.title) << "\r\n";}
            const juce::File out = lib->folder.getChildFile("chart-missing.csv"); const bool wrote = out.replaceWithText(csv, false, true);
            juce::String msg = juce::String(n) + " tracks now carry their chart year and position (columns \"Chart year\", \"Chart best\" and so on in the Library's Full table).\n\n";
            for (auto& [b, c] : perBatch) if (b == 1 || b == 2) msg << (b == 1 ? "Starter songs" : "Second batch") << ": you have " << (c.second - c.first) << " of " << c.second << ".\n";
            if (wrote) msg << "\nThe songs you don't have yet are listed, starter songs first, in\n" << out.getFullPathName();
            juce::MessageManager::callAsync([this, sp, n, msg] { if (sp == nullptr) return; matching = false; status.setText(juce::String(n) + " tracks tagged. Next: step 2.", juce::dontSendNotification); juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Chart tags", msg, "OK", this); });
        });
    }

    //---------------------------------------------------------------- steps 2 and 3: measuring, comparing, searching
    bool busy() const { return matching || measuring || tuning || scoring || deep; }
    bool deep = false; std::atomic<bool> closing{false}; double deepDone = 0; juce::String deepDoing; juce::CriticalSection deepLock;
    bool matching = false, measuring = false, tuning = false, thenTune = false; std::atomic<bool> cancelHits{false}; std::atomic<int> hitsDone{0}; int hitsTotal = 0, hitsKnown = 0; std::atomic<double> tuneDone{0};
    juce::File lastCharts;
    std::map<juce::String, mdark::hits::Trace> traces, tracesNew; juce::CriticalSection tracesLock; juce::String tracesFor; double traceLine = 0.3; //one per tagged track, kept until something they depend on changes
    mdark::hits::Versus versus() const { return (mdark::hits::Versus)versusBox.getSelectedId(); }
    //the settings a trace depends on: everything under ADVANCED, the Meter version and the level choice (the seven shown first are worked out from the trace)
    juce::String traceKey() const { juce::String k = labVersion + (loadedMatched ? "m" : "f") + (useBlocks ? "b" : "w"); for (auto& p : mdark::scoreParamInfo()) if (p.level == 1 && p.member != &mdark::ScoreParams::blackLine && p.member != &mdark::ScoreParams::numSize && p.member != &mdark::ScoreParams::numPower) k << "|" << juce::String(score.*(p.member), 6); return k; }
    void showHitProgress() {
        if (deep) { const juce::ScopedLock sl(deepLock); status.setText((cancelHits ? juce::String("Stopping ... ") : juce::String(juce::roundToInt(100*deepDone)) + "%   ") + deepDoing, juce::dontSendNotification); return; }
        if (measuring) {
            const int d = hitsDone.load();
            status.setText((cancelHits ? juce::String("Cancelling ... ") : "Comparing " + juce::String(hitsKnown + hitsTotal) + " songs.  " + (hitsKnown > 0 ? juce::String(hitsKnown) + " are measured already, new ones: " : juce::String("Measuring: "))) + juce::String(d) + " of " + juce::String(hitsTotal), juce::dontSendNotification);
            if (d >= hitsTotal) {
                measuring = false; compareButton.setButtonText("2.  Compare the hits"); tuneButton.setButtonText("3.  Find better grade settings");
                { const juce::ScopedLock sl(tracesLock); for (auto& t : tracesNew) traces[t.first] = std::move(t.second); tracesNew.clear(); }
                if (cancelHits) {status.setText("Cancelled. What was measured is kept, so it carries on from there next time.", juce::dontSendNotification); return;}
                if (thenTune) startTuning(); else showComparison();
            }
        } else if (tuning) status.setText((cancelHits ? "Cancelling ... " : "Trying settings, starting from Chris's: ") + juce::String(juce::roundToInt(100*tuneDone.load())) + "%", juce::dontSendNotification);
    }
    bool hitsReady() {
        if (deep) {status.setText("Wait until the deep search has finished, or press Stop to end it.", juce::dontSendNotification); return false;}
        if (measuring || tuning) {cancelHits = true; return false;}
        if (busy()) {status.setText("Wait until the re-scoring has finished.", juce::dontSendNotification); return false;}
        if (loading || !loaded) {status.setText("The tracks are still loading; press it again in a moment.", juce::dontSendNotification); return false;}
        if (!mdark::hits::fastScoreKnows(labVersion.toStdString())) {status.setText("Steps 2 and 3 do not know Meter " + labVersionName() + " yet.", juce::dontSendNotification); return false;}
        findSides(); const int n = (int)std::count_if(sides.begin(), sides.end(), [](int s) {return s >= 0;});
        if (n == 0) {status.setText((int)versus() == 4 ? "This one needs the columns \"US weeks\" or \"UK weeks\" (Library > Import CSV)." : (int)versus() == 5 ? "This one needs the column \"Chart score\": import chart_score_import.csv (Library > Import CSV)." : (int)versus() == 6 ? "No chart song or song with a year is in use. Check the Library's filters." : "No track in this comparison has a chart position yet. Do step 1 first.", juce::dontSendNotification); return false;}
        if (versus() == mdark::hits::Versus::Charted && std::count(sides.begin(), sides.end(), 0) == 0) {status.setText("Only chart songs are in use. Switch the Library's filters off (or change them) so the songs that never charted join in, then press it again.", juce::dontSendNotification); return false;}
        return true;
    }
    //which side of the chosen comparison each track is on (-1 = not in it); worked out over the tracks in use, because the last two comparisons look at a song's rank among the others
    std::vector<int> sides;
    void findSides() { std::vector<mdark::hits::Tag> t(tracks.size()); for (size_t i = 0; i < tracks.size(); ++i) if (inUse(i)) t[i] = tracks[i].chart; sides = mdark::hits::sidesOf(t, versus()); }
    void compareHits() { if (hitsReady()) measure(false); }
    void autoTune() { if (hitsReady()) measure(true); }
    //DEEP SEARCH (DeepSearch.h): every loaded track is measured; the search itself always compares high with low Chart scores, of the tracks in use
    void deepSearch(int tries = 600) {
        using namespace mdark::hits;
        if (deep) {cancelHits = true; return;}
        if (busy()) {status.setText("Wait until the step above has finished, or press it again to cancel it.", juce::dontSendNotification); return;}
        if (loading || !loaded) {status.setText("The tracks are still loading; press it again in a moment.", juce::dontSendNotification); return;}
        if (!fastScoreKnows(labVersion.toStdString())) {status.setText("The deep search does not know Meter " + labVersionName() + " yet.", juce::dontSendNotification); return;}
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr) return;
        std::vector<Tag> tags(tracks.size()); for (size_t i = 0; i < tracks.size(); ++i) if (inUse(i)) tags[i] = tracks[i].chart;
        const auto side = sidesOf(tags, Versus::ChartScore); auto songs = std::make_shared<std::vector<DeepSong>>(); auto n = [](double v, int d) {return std::isfinite(v) ? juce::String(v, d) : juce::String();};
        for (size_t i = 0; i < tracks.size(); ++i) { const auto& t = tracks[i]; if (t.core2().empty()) continue;
            DeepSong s; s.id = t.id; s.artist = t.artist; s.year = songYear(t.chart); s.side = side[i]; s.names = std::shared_ptr<const std::vector<std::string>>(t.w2, &t.w2->names); s.values = [w = t.w2]() -> const std::vector<float>& {return w->values;};
            const auto* g = hits != nullptr ? hits->of(t.id) : nullptr;
            s.info = {t.file, t.artist, inUse(i) ? "1" : "0", juce::String(songYear(t.chart)), juce::String(t.chart.year), juce::String(t.chart.best), juce::String(t.chart.weeks), t.chart.score >= 0 ? juce::String(t.chart.score, 1) : juce::String(), n(t.length, 1), n(t.lufs, 2), n(t.peakDb, 2), n(t.bpm, 1), g != nullptr ? juce::String(g->number) : juce::String()}; songs->push_back(std::move(s)); }
        if (songs->empty()) {status.setText("No track has Meter " + labVersionName() + " data yet.", juce::dontSendNotification); return;}
        deep = true; deepDone = 0; deepDoing = "Starting"; cancelHits = false; deepButton.setButtonText("Stop"); juce::Component::SafePointer<LabView> sp(this); const auto folder = lib->folder;
        pool.addJob([this, sp, songs, folder, tries] {
            const auto r = mdark::hits::deepSearch(*songs, {"file", "artist", "in_use", "year", "chart_year", "chart_best", "weeks", "chart_score", "length_s", "lufs", "peak_db", "bpm", "hit_target"}, folder, tries,
                [this](double d, const juce::String& what) {const juce::ScopedLock sl(deepLock); deepDone = d; deepDoing = what;}, [this] {return closing ? 2 : cancelHits ? 1 : 0;});
            juce::MessageManager::callAsync([this, sp, r] { if (sp == nullptr) return; deep = false; deepButton.setButtonText("Deep search"); showDeep(r); });
        });
        showHitProgress();
    }
    //SHAPE TEST and the 3D VIEW (ShapeTest.h, ShapeView.inc)
    std::map<juce::String, std::pair<int, double>> shapeBest; juce::String shapeBestFor; //track id -> its clearest window (-1 = none) and how often it comes back, from the last shape test
    void loadShapeBest() {
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr) return; const auto f = lib->folder.getChildFile("shape-best.csv"); const auto key = f.getFullPathName() + "|" + juce::String(f.getLastModificationTime().toMilliseconds()); if (key == shapeBestFor) return;
        shapeBestFor = key; shapeBest.clear(); mdark::Table t; if (f.existsAsFile() && t.load(f)) {const int a = t.col("id"), b = t.col("clearest"), c = t.col("repeat_s"); if (a >= 0 && b >= 0 && c >= 0) for (auto& r : t.rows) shapeBest[r[a]] = {r[b].getIntValue(), r[c].getDoubleValue()};} if (mode == 1) model.refresh();
    }
    static juce::String windowText(int w) { static const char* const n[] = {"1 s", "2 s", "4 s", "8 s", "16 s", "32 s", "64 s"}; return w >= 0 && w < 7 ? n[w] : "steady"; }
    void followShape() {
        if (!shape.shown || mode != 1) return; const int row = table.getSelectedRow(); if (row < 0 || row >= (int)model.order.size()) {shape.setSong(nullptr, {}, {}, {}, 0); return;}
        const auto& t = tracks[(size_t)model.order[(size_t)row]]; shape.setSong(t.w2, t.id, t.file, t.artist, std::isfinite(t.bpm) ? t.bpm : 0.0);
    }
    void songTest(bool rules) { //the Shape test, or Chris's rules (RulesTest.h): the same songs
        using namespace mdark::hits;
        if (deep) {cancelHits = true; return;}
        if (busy()) {status.setText("Wait until the step above has finished, or press it again to cancel it.", juce::dontSendNotification); return;}
        if (loading || !loaded) {status.setText("The tracks are still loading; press it again in a moment.", juce::dontSendNotification); return;}
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr) return;
        const auto one = getEverySong ? getEverySong() : nullptr; std::vector<Tag> tags(tracks.size()); for (size_t i = 0; i < tracks.size(); ++i) if (one == nullptr || one->count(tracks[i].id)) tags[i] = tracks[i].chart;
        const auto side = sidesOf(tags, Versus::ChartScore); auto songs = std::make_shared<std::vector<DeepSong>>(); auto n = [](double v, int d) {return std::isfinite(v) ? juce::String(v, d) : juce::String();};
        for (size_t i = 0; i < tracks.size(); ++i) { const auto& t = tracks[i]; if (t.core2().empty()) continue; const auto& c = tags[i];
            DeepSong s; s.id = t.id; s.artist = t.artist; s.year = songYear(t.chart); s.side = side[i] >= 0 ? side[i] : c.year > 0 && c.score >= 85 ? 2 : c.year <= 0 && c.otherYear > 1900 ? 3 : -1; s.names = std::shared_ptr<const std::vector<std::string>>(t.w2, &t.w2->names); s.values = [w = t.w2]() -> const std::vector<float>& {return w->values;};
            const auto* g = hits != nullptr ? hits->of(t.id) : nullptr;
            s.info = {t.file, t.artist, one == nullptr || one->count(t.id) ? "1" : "0", juce::String(songYear(t.chart)), juce::String(t.chart.year), juce::String(t.chart.best), t.chart.score >= 0 ? juce::String(t.chart.score, 1) : juce::String(), n(t.length, 1), n(t.lufs, 2), n(t.bpm, 1), g != nullptr ? juce::String(g->number) : juce::String()}; songs->push_back(std::move(s)); }
        if (songs->empty()) {status.setText("No track has Meter " + labVersionName() + " data yet.", juce::dontSendNotification); return;}
        deep = true; deepDone = 0; deepDoing = "Starting"; cancelHits = false; (rules ? rulesButton : shapeButton).setButtonText("Stop"); juce::Component::SafePointer<LabView> sp(this); const auto folder = lib->folder;
        pool.addJob([this, sp, songs, folder, rules] {
            const juce::StringArray info{"file", "artist", "one_copy", "year", "chart_year", "chart_best", "chart_score", "length_s", "lufs", "bpm", "hit_target"}; auto tell = [this](double d, const juce::String& what) {const juce::ScopedLock sl(deepLock); deepDone = d; deepDoing = what;}; auto stop = [this] {return closing ? 2 : cancelHits ? 1 : 0;};
            if (rules) { const auto q = mdark::hits::rulesTest(*songs, info, folder, tell, stop); juce::MessageManager::callAsync([this, sp, q] { if (sp == nullptr) return; deep = false; rulesButton.setButtonText("Chris's rules"); showRules(q); }); return; }
            const auto r = mdark::hits::shapeTest(*songs, info, folder, tell, stop);
            juce::MessageManager::callAsync([this, sp, r] { if (sp == nullptr) return; deep = false; shapeButton.setButtonText("Shape test"); showShapes(r); });
        });
        showHitProgress();
    }
    void showRules(const mdark::hits::RulesResult& r) {
        using namespace mdark::hits; if (r.problem.isNotEmpty()) {status.setText(r.problem, juce::dontSendNotification); return;}
        report.title = "Chris's rules:  " + juce::String(r.songs) + " songs"; report.note = "Nearly always under his limit for highs: " + juce::String(juce::roundToInt(100*r.under)) + "% of the hits, " + juce::String(juce::roundToInt(100*r.underNever)) + "% of the never charted songs.";
        report.rows.clear(); const auto& rules = chrisRules(); for (size_t i = 0; i < rules.size(); ++i) report.rows.push_back({rules[i].name, r.charted[i], std::fabs(r.charted[i].z()) >= 2.9});
        for (size_t i = 0; i < std::min<size_t>(3, r.cube.best.size()); ++i) report.rows.push_back({"Cube.  " + cubeSay(r.cube.best[i]), r.cube.best[i].charted, r.cube.best[i].charted.z() >= 2.9}); if (!r.cube.used.empty()) report.rows.push_back({"Cube.  " + cubeSay(r.cube.together), r.cube.together.charted, r.cube.together.charted.z() >= 2.9}); if (r.blob.charted.enough()) report.rows.push_back({"Blob.  Fills the cube the way the hits do", r.blob.charted, r.blob.charted.z() >= 2.9}); //(on the artists kept aside)
        report.rowW = 380; report.rowSay = "the hit follows it more"; report.rowHelp = "Hits against never charted songs of the same years. 50% = no difference, grey zone = what luck alone can do. Cube and blob = picked on half of the artists, shown on the other half."; report.why = r.saved ? "More comparisons in rules-result.txt; every song in rules-songs.csv and blob-songs.csv, in your library folder." : "The files could not be saved. Is one of them open in another program?";
        shape.shown = false; report.tuned = false; report.deep = true; report.shown = true; resized(); report.resized(); report.repaint(); status.setText("Chris's rules measured.", juce::dontSendNotification);
    }
    void showShapes(const mdark::hits::ShapeResult& r) {
        using namespace mdark::hits; if (r.problem.isNotEmpty()) {status.setText(r.problem, juce::dontSendNotification); return;}
        int c[kShapeWindows + 1] = {}; for (auto& x : r.clearest) ++c[x.second + 1]; const int quick = juce::roundToInt(100.0*(c[1] + c[2] + c[3])/r.songs), slow = juce::roundToInt(100.0*(c[5] + c[6] + c[7])/r.songs);
        report.title = "Shape test:  " + juce::String(r.songs) + " songs, at 1 to 64 seconds";
        report.note = "Clearest at 4 seconds or less: " + juce::String(quick) + "% of the songs.  At 8: " + juce::String(juce::roundToInt(100.0*c[4]/r.songs)) + "%.  At 16 or more: " + juce::String(slow) + "%.  One steady shape: " + juce::String(juce::roundToInt(100.0*c[0]/r.songs)) + "%.";
        const char* n[] = {"Foundation (Hz)", "Level (dB)", "Tone (slew)", "All three"}; report.rows.clear(); for (int m : {3, 0, 1, 2}) report.rows.push_back({juce::String(n[m]) + ",  usually clearest at " + windowText(r.typical[m]), r.chart[m], std::fabs(r.chart[m].z()) >= 2.9});
        report.rowW = 310; report.rowSay = "more contrast in the bigger hit"; report.rowHelp = "High against low Chart score, on artists kept aside. 50% = guessing, grey zone = what luck alone can do."; report.why = r.saved ? "Nothing was changed. shape-songs.csv, shape-best.csv and shape-result.txt are in your library folder." : "The files could not be saved. Is one of them open in another program?";
        shape.shown = false; report.tuned = false; report.deep = true; report.shown = true; loadShapeBest(); resized(); report.resized(); report.repaint(); status.setText("Shape test done. The list has a \"Clearest at\" column.", juce::dontSendNotification);
    }
    void showDeep(const mdark::hits::DeepResult& r) {
        if (r.problem.isNotEmpty()) {status.setText(r.problem, juce::dontSendNotification); return;}
        auto pct = [](double v) {return juce::String(100*v, 1) + "%";};
        report.title = "Deep search:  " + juce::String(r.tries) + " ways to listen, tried on " + juce::String(r.searched) + " songs and tested on " + juce::String(r.kept) + " others" + (r.stopped ? "  (stopped early)" : "");
        report.note = r.fastError > 0.01 ? "The quick scores came out different from Chris's real ones, so do not trust these numbers." : r.proven() ? "Another way to listen does better: " + pct(r.moveBest.share) + " on songs it had not heard, Chris's own gets " + pct(r.moveChris.share) + "." : "No clearly better way to listen: " + pct(r.moveBest.share) + " on songs it had not heard, Chris's own gets " + pct(r.moveChris.share) + ". (The mark to beat was 63%.)";
        report.rows = {{"Movement,  Chris's listening", r.moveChris, false}, {"Movement,  best found", r.moveBest, r.proven()}, {"Chris's grade,  his listening", r.gradeChris, false}, {"Chris's grade,  best found", r.gradeBest, false}};
        report.why = r.saved ? "Nothing was changed. deep-songs.csv, deep-tries.csv and deep-result.txt are in your library folder." : "The files could not be saved. Is one of them open in another program?";
        report.rowW = 210; report.rowSay = "the bigger hit does better"; report.rowHelp = {}; shape.shown = false; report.tuned = false; report.deep = true; report.shown = true; resized(); report.resized(); report.repaint(); status.setText("Deep search done.", juce::dontSendNotification);
    }
    //one real replay of the meter per tagged track, on several cores; tracks measured before are skipped
    void measure(bool tuneAfter) {
        const auto key = traceKey(); if (key != tracesFor) {traces.clear(); tracesFor = key; traceLine = score.blackLine;} //"size of the numbers" is worked out from the trace too, so moving it measures nothing again
        thenTune = tuneAfter; cancelHits = false; hitsDone = 0; hitsTotal = 0;
        std::vector<size_t> todo; int wanted = 0;
        for (size_t i = 0; i < tracks.size(); ++i) if (sides[i] >= 0 || (!tuneAfter && inBetween(i))) { ++wanted; if (!tracks[i].core2().empty() && !traces.count(tracks[i].id)) todo.push_back(i); }
        hitsTotal = (int)todo.size(); hitsKnown = wanted - hitsTotal; measuring = true; (tuneAfter ? tuneButton : compareButton).setButtonText("Cancel");
        auto s = score; s.blackLine = traceLine; const bool matched = loadedMatched; const auto ver = labVersion.toStdString();
        for (size_t i : todo) pool.addJob([this, s, matched, ver, w = tracks[i].w2, sr = tracks[i].sr, id = tracks[i].id] {
            if (!cancelHits) try {
                auto t = mdark::hits::traceOf(ver, sr > 1000.0 ? sr : 96000.0, w->names, matched ? mdark::levelMatched(w->names, w->values) : w->values, s);
                const juce::ScopedLock sl(tracesLock); tracesNew[id] = std::move(t);
            } catch (...) {} //one damaged track must never take the app down
            ++hitsDone;
        });
        showHitProgress();
    }
    void showComparison() {
        using namespace mdark::hits;
        struct M { const char *name, *more; };
        static const M m[] = {{"Grade", "grades better"}, {"Hit target", "is nearer the hit target"}, {"Energy", "is livelier"}, {"Match", "has the meters agree more"}, {"Build", "rises more"}, {"Balance range", "ranges further"}, {"Balance travel", "moves more, up or down"}, {"Spread", "uses more energy levels"}, {"Beat", "has the stronger, more even beat"}, {"Steady peaks", "keeps coming back to the same height"}, {"Foundation", "is wilder"}, {"Punch", "is more squashed"},
                              {"Tone", "is brighter"}, {"Loudness", "is louder"}, {"Dynamic range", "is more dynamic"}, {"Tempo", "is faster"}, {"Length", "is longer"}};
        constexpr int kinds = 17; //the first two (Report::kResults) are results, the rest are what a grade can be made from
        constexpr int kResults = Report::kResults;
        findSides(); const auto say = wordsFor(versus()); std::vector<size_t> in; for (size_t i = 0; i < tracks.size(); ++i) if (sides[i] >= 0) in.push_back(i);
        std::vector<mdark::HintTrack> ht(in.size()); for (size_t k = 0; k < in.size(); ++k) if (!tracks[in[k]].core().empty()) ht[k] = {&tracks[in[k]].names(), &tracks[in[k]].core()};
        const auto readings = mdark::simulateMany(ht, mdark::HintSettings());
        std::vector<Sample> smp[kinds]; const double none = std::nan("");
        for (size_t k = 0; k < in.size(); ++k) {
            const auto& t = tracks[in[k]]; const auto it = traces.find(t.id); const bool has = it != traces.end() && it->second.windows() > 0; const Parts p = has ? fastScore(it->second, score, traceLine) : Parts(); const auto& h = readings[k]; const bool heard = h.audible > 0;
            const auto* aim = hits != nullptr ? hits->of(t.id) : nullptr;
            const auto mv = has ? movementOf(balanceLine(it->second, traceLine)) : Movement();
            const double v[kinds] = {has ? -p.number : none, aim != nullptr ? -(double)aim->number : none, has ? p.energy : none, has ? p.match : none, has ? p.build : none, mv.ok ? mv.range : none, mv.ok ? mv.travel : none, has ? p.spread : none, aim != nullptr ? aim->beat : none, aim != nullptr ? aim->top : none, heard ? h.reading[0] : none, heard ? h.reading[1] : none, heard ? h.reading[2] : none, t.lufs, t.peakDb - t.lufs, t.bpm > 0 ? t.bpm : none, t.length};
            for (int q = 0; q < kinds; ++q) smp[q].push_back({blockOf(songYear(t.chart)), sides[in[k]], v[q]});
        }
        report.lines.clear(); int clear = 0, maybe = 0; Split most;
        for (int q = 0; q < kinds; ++q) {
            const auto s = compare(smp[q]); const double z = std::fabs(s.z()); if (s.pairs > most.pairs) most = s;
            //twelve measurements are looked at together, so one of them passing 2 by luck is likely: "clear" asks for more
            const int verdict = !s.enough() ? 0 : z >= 2.9 ? 3 : z >= 2.0 ? 2 : 1; if (q >= kResults) {clear += verdict == 3; maybe += verdict == 2;} //the grades are results: nothing to tune towards
            report.lines.push_back({m[q].name, m[q].more, s, verdict});
        }
        report.title = versusBox.getText() + ":  " + juce::String(most.bigger) + " and " + juce::String(most.others) + " songs from the same years";
        //the five grade rows need the newest Meter's data for each track; the headline must not speak for rows that could not be worked out
        int unread = 0; for (size_t i : in) {const auto it = traces.find(tracks[i].id); unread += it == traces.end() || it->second.windows() == 0;}
        const bool gradeMissing = report.lines[0].verdict == 0 && unread > 0;
        report.warn = unread > 0 ? juce::String(unread) + " of these " + juce::String((int)in.size()) + " tracks have no Meter " + labVersionName() + " data yet: connect the drive they are on and restart the Analyser." : juce::String();
        report.note = !most.enough() ? "Too few songs from the same years yet (it needs at least 10 on each side)." : clear ? juce::String(clear) + (clear == 1 ? " measurement differs clearly." : " measurements differ clearly.") + " That is something to tune towards." : maybe ? "Nothing clear yet; a \"maybe\" is often luck. More songs will settle it." : gradeMissing ? "The grade could not be compared yet. No difference in the other measurements." : "No difference found between the two groups with these songs.";
        report.one = say.one; report.many = say.many; report.other = say.other; saveNumbers(readings, in);
        shape.shown = false; report.tuned = report.deep = false; report.shown = true; resized(); report.repaint();
        status.setText("Comparison done.", juce::dontSendNotification); saveArrangement();
    }
    //gradelab-numbers-<comparison>.csv in the library folder: everything that was measured for each song of this comparison, one row per song, for a closer look outside the app
    bool inBetween(size_t i) const { return versus() == mdark::hits::Versus::ChartScore && sides[i] < 0 && tracks[i].chart.score >= 0 && inUse(i); } //neither high nor low: not compared, but in the numbers file
    void saveNumbers(const std::vector<mdark::HintTrackResult>& readings, const std::vector<size_t>& compared) {
        auto in = compared; for (size_t i = 0; i < tracks.size(); ++i) if (inBetween(i)) in.push_back(i);
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr) return;
        mdark::Table t; t.header = juce::StringArray{"id", "file", "artist", "chart_year", "chart_best", "near_miss", "weeks", "chart_score", "side", "grade_number", "energy", "match", "build", "spread", "foundation", "punch", "detail", "lufs", "peak_db", "bpm", "length_s"};
        static const char* const ch[5] = {"punch_score", "detail_score", "foundation_score", "loudness", "black_line"};
        for (auto* c : ch) for (auto* w : {"_mean", "_sd", "_start", "_middle", "_end"}) t.header.add(juce::String(c) + w);
        for (auto* w : {"grade_a", "grade_b", "grade_c", "grade_d"}) t.header.add(w); //the grade number after a quarter, half, three quarters and all of the song
        auto n = [](double v) { return std::isfinite(v) ? juce::String(v, 5) : juce::String(); };
        for (auto* w : {"hit_target", "furthest_off", "balance_mean", "balance_range", "balance_travel"}) t.header.add(w);
        std::vector<juce::StringArray> made(in.size()); std::atomic<size_t> next{0};
        auto work = [&] { for (size_t k; (k = next++) < in.size();) {
            const auto& tr = tracks[in[k]]; const auto it = traces.find(tr.id); if (it == traces.end() || it->second.windows() < 8) continue;
            const auto& v = it->second.v; const size_t w = it->second.windows(); const mdark::ScoreParams chris; const auto p = mdark::hits::fastScore(it->second, chris, traceLine); const auto h = k < readings.size() ? readings[k] : mdark::HintTrackResult(); const bool heard = h.audible > 0;
            juce::StringArray c{tr.id, tr.file, tr.artist, juce::String(mdark::hits::songYear(tr.chart)), juce::String(tr.chart.best), tr.chart.nearMiss ? "1" : "0", juce::String(tr.chart.weeks), tr.chart.score >= 0 ? juce::String(tr.chart.score, 1) : juce::String(), sides[in[k]] < 0 ? juce::String("between") : sides[in[k]] == 1 ? juce::String("high") : juce::String("low"),
                n(p.number), n(p.energy), n(p.match), n(p.build), n(p.spread), heard ? n(h.reading[0]) : juce::String(), heard ? n(h.reading[1]) : juce::String(), heard ? n(h.reading[2]) : juce::String(), n(tr.lufs), n(tr.peakDb), n(tr.bpm), n(tr.length)};
            for (size_t q = 0; q < 5; ++q) {
                double sum = 0, sq = 0, part[3] = {}; for (size_t x = 0; x < w; ++x) { const double y = v[5*x + q]; sum += y; sq += y*y; part[std::min<size_t>(2, 3*x/w)] += y; }
                const double mean = sum/(double)w; c.add(n(mean)); c.add(n(std::sqrt(std::max(0.0, sq/(double)w - mean*mean)))); for (int z = 0; z < 3; ++z) c.add(n(part[z]*3.0/(double)w));
            }
            for (int z = 1; z <= 4; ++z) { mdark::hits::Trace part; part.v.assign(v.begin(), v.begin() + (long)(5*(w*(size_t)z/4))); c.add(n(mdark::hits::fastScore(part, chris, traceLine).number)); }
            { const auto* g = hits != nullptr ? hits->of(tr.id) : nullptr; c.add(g != nullptr ? juce::String(g->number) : juce::String()); c.add(g != nullptr ? juce::String(g->word()) : juce::String()); }
            { const auto line = mdark::hits::balanceLine(it->second, traceLine); const auto m = mdark::hits::movementOf(line); double sum = 0; int many = 0; for (float x : line) if (std::isfinite(x)) {sum += x; ++many;} c.add(many > 0 ? n(sum/many) : juce::String()); c.add(m.ok ? n(m.range) : juce::String()); c.add(m.ok ? n(m.travel) : juce::String()); }
            made[k] = c;
        } };
        { std::vector<std::thread> th; for (int c = 1; c < juce::jlimit(1, 8, (int)std::thread::hardware_concurrency()); ++c) th.emplace_back(work); work(); for (auto& x : th) x.join(); }
        for (auto& c : made) if (!c.isEmpty()) t.rows.push_back(c);
        static const char* const which[] = {"", "top10-near-misses", "top10-21-40", "hits-near-misses", "chart-run", "chart-score", "charted"}; const int v = juce::jlimit(0, 6, (int)versus());
        t.save(lib->folder.getChildFile(juce::String("gradelab-numbers-") + which[v] + ".csv")); //one file per comparison
    }
    //gradelab-arrangement.csv: every chart song in use, whatever the comparison, with its arrangement sketch (HitLab.h). Written in the background; it only reads what is loaded.
    std::atomic<bool> sketching{false};
    void saveArrangement() {
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr || sketching.exchange(true)) return;
        struct Song { juce::StringArray row; std::shared_ptr<const mdark::WindowData> w; juce::String line; }; auto songs = std::make_shared<std::vector<Song>>(); const double none = std::nan("");
        auto n = [](double v, int d) { return std::isfinite(v) ? juce::String(v, d) : juce::String(); };
        for (size_t i = 0; i < tracks.size(); ++i) { const auto& t = tracks[i]; if (t.chart.year > 0 && inUse(i) && t.w2 != nullptr)
            songs->push_back({juce::StringArray{t.id, t.file, t.artist, juce::String(t.chart.year), juce::String(t.chart.best), t.chart.nearMiss ? "1" : "0", juce::String(t.chart.weeks), n(t.chart.score >= 0 ? t.chart.score : none, 1), n(t.length, 2), n(t.lufs, 2), n(t.bpm, 1), n(t.sr, 0)}, t.w2, traces.count(t.id) ? mdark::hits::packLine(mdark::hits::balanceLine(traces[t.id], traceLine)) : juce::String()}); }
        juce::Component::SafePointer<LabView> sp(this); const auto file = lib->folder.getChildFile("gradelab-arrangement.csv"); status.setText("Comparison done. Writing gradelab-arrangement.csv ...", juce::dontSendNotification);
        pool.addJob([this, sp, songs, file] {
            mdark::Table t; t.header = juce::StringArray{"id", "file", "artist", "chart_year", "chart_best", "near_miss", "weeks", "chart_score", "length_s", "lufs", "bpm", "rate", "windows", "blocks", "sketch", "balance_line"};
            for (auto& s : *songs) try {
                const auto k = mdark::hits::sketchOf(s.w->names, s.w->values); if (k.empty()) continue; auto row = s.row;
                row.add(juce::String((int)(s.w->values.size()/s.w->names.size()))); row.add(juce::String((int)k.size()/mdark::hits::kSketchColumns)); row.add(mdark::hits::packSketch(k)); row.add(s.line); t.rows.push_back(std::move(row));
            } catch (...) {} //one damaged track must never take the app down
            const bool ok = t.save(file); const int rows = (int)t.rows.size();
            juce::MessageManager::callAsync([this, sp, ok, rows] { if (sp == nullptr) return; sketching = false; if (!busy()) status.setText(ok ? "Comparison done. gradelab-arrangement.csv is in your library folder (" + juce::String(rows) + " songs)." : juce::String("Comparison done, but gradelab-arrangement.csv could not be written. Is it open in another program?"), juce::dontSendNotification); });
        });
    }
    void startTuning() {
        using namespace mdark::hits;
        findSides(); auto keep = std::make_shared<std::map<juce::String, Trace>>(traces); auto tt = std::make_shared<std::vector<TuneTrack>>(); //its own copy: the search runs for a while
        for (size_t i = 0; i < tracks.size(); ++i) { const int side = sides[i]; const auto it = keep->find(tracks[i].id); if (side >= 0 && it != keep->end() && it->second.windows() > 0) tt->push_back({songYear(tracks[i].chart), side, &it->second}); }
        tuning = true; tuneDone = 0; cancelHits = false; tuneButton.setButtonText("Cancel");
        juce::Component::SafePointer<LabView> sp(this); const auto start = score; const double line = traceLine;
        pool.addJob([this, sp, keep, tt, start, line] {
            const auto r = tune(*tt, start, line, 600, [this](double d) {tuneDone = d;}, [this] {return cancelHits.load();});
            juce::MessageManager::callAsync([this, sp, r] { if (sp == nullptr) return; tuning = false; tuneButton.setButtonText("3.  Find better grade settings"); showTuned(r); });
        });
    }
    void showTuned(const mdark::hits::TuneResult& r) {
        if (r.problem.isNotEmpty()) {status.setText(r.problem, juce::dontSendNotification); return;}
        found = r.best; report.lines.clear(); report.warn.clear(); shape.shown = false; report.deep = false; report.tuned = true; report.shown = true; report.proven = r.proven(); report.before = r.before; report.after = r.after; report.now = r.now; report.hasNow = r.hasNow; report.seen = r.seenAfter;
        report.title = "Can the grade tell the " + juce::String(mdark::hits::wordsFor(versus()).one) + "?   " + versusBox.getText() + ",  " + juce::String(r.before.bigger) + " and " + juce::String(r.before.others) + " songs";
        const double gain = r.after.share - r.before.share; const bool beats = gain > 2.5*std::sqrt(r.after.error*r.after.error + r.before.error*r.before.error);
        report.note = r.why.empty() ? "No settings do clearly better than Chris's here, so his are left alone."
                    : r.proven() ? "The new settings do better on years the search never saw, by more than luck explains. Worth trying."
                    : beats ? "Clearly better than Chris's settings, which lean the wrong way for these songs, but on unseen years still close to guessing."
                    : gain > 0 ? "A little better on unseen years, but no more than luck could do. Not worth using yet." : "No better on unseen years: the search only learned these songs by heart. Better to leave the settings alone.";
        juce::StringArray why; const mdark::ScoreParams chris;
        for (auto& w : r.why) for (auto& p : mdark::scoreParamInfo()) if (p.member == w.first && why.size() < 3) why.add(juce::String(p.label) + " " + juce::String(chris.*(p.member), 2) + " > " + juce::String(r.best.*(p.member), 2));
        report.why = why.isEmpty() ? juce::String() : "What matters most, in order:  " + why.joinIntoString(",   ") + (r.why.size() > 4 ? ", ..." : "") + (r.why.size() < 7 ? ".  The rest stay at Chris's." : "");
        report.use.setButtonText(r.proven() ? "Use these settings" : "Try them anyway"); report.anything = !r.why.empty();
        resized(); report.repaint(); status.setText("Search done. Nothing has changed yet.", juce::dontSendNotification);
    }
    mdark::ScoreParams found;
    void useFound() { score = found; score.trace = nullptr; buildSettings(); settingsMoved(); status.setText("The settings on the left are the ones that were found. Re-score to see what they do, then send them to meterDARK if you like them.", juce::dontSendNotification); }

    //the results of steps 2 and 3, above the table
    struct Report : public juce::Component {
        struct Line { juce::String name, more; mdark::hits::Split s; int verdict; };
        struct Row { juce::String name; mdark::hits::Split s; bool strong; }; std::vector<Row> rows; bool deep = false; int rowW = 210; juce::String rowSay, rowHelp; //rows: the deep search
        static constexpr int kResults = 2; //the first lines of a comparison: the grades. The others are the measurements
        std::vector<Line> lines; juce::String title, note, warn, one, many, other, why; bool shown = false, tuned = false, proven = false; mdark::hits::Split before, after, now; bool hasNow = false, anything = true; double seen = 0.5;
        juce::TextButton use{"Use these settings"}, close{"Close"}; LabView* owner = nullptr;
        Report() { for (auto* b : {&use, &close}) {addAndMakeVisible(b); styleButton(*b);} close.onClick = [this] {hide();}; use.onClick = [this] {owner->useFound();}; }
        void hide() { shown = false; if (owner != nullptr) owner->resized(); }
        int wanted() const { return deep ? 98 + 24*juce::jmax(4, (int)rows.size()) : tuned ? 194 + (hasNow ? 24 : 0) + (why.isNotEmpty() ? 22 : 0) : 82 + (warn.isNotEmpty() ? 20 : 0) + 21*(int)lines.size() + 44; }
        void resized() override { close.setBounds(getWidth() - 70, 6, 62, 24); use.setBounds(12, getHeight() - 36, 160, 28); use.setVisible(tuned && anything); }
        void bar(juce::Graphics& g, juce::Rectangle<int> r, const mdark::hits::Split& s, juce::Colour c) { //the middle = 50%, no difference; the grey zone = what luck can do
            const float mid = (float)r.getCentreX(), half = (float)r.getWidth()*0.5f; auto X = [&](double v) {return mid + half*(float)juce::jlimit(-1.0, 1.0, (v - 0.5)/0.3);};
            g.setColour(kBg); g.fillRect(r); const float a = X(0.5 - 2*s.error), b = X(0.5 + 2*s.error); g.setColour(kDim.withAlpha(0.25f)); g.fillRect(a, (float)r.getY(), b - a, (float)r.getHeight());
            const float x = X(s.share); g.setColour(c); g.fillRect(juce::jmin(mid, x), (float)r.getY() + 3.0f, juce::jmax(1.5f, std::fabs(x - mid)), (float)r.getHeight() - 6.0f); g.setColour(kDim); g.fillRect(mid - 0.5f, (float)r.getY(), 1.0f, (float)r.getHeight());
        }
        void paint(juce::Graphics& g) override {
            g.fillAll(kPanel.darker(0.2f)); auto r = getLocalBounds().reduced(12, 8);
            g.setColour(kText); g.setFont(juce::Font(15.0f, juce::Font::bold)); g.drawText(title, r.removeFromTop(22).withTrimmedRight(70), juce::Justification::centredLeft, true);
            g.setFont(juce::Font(14.0f)); g.setColour(kAccent); g.drawFittedText(note, r.removeFromTop(tuned ? 36 : 22), juce::Justification::centredLeft, 2);
            if (!tuned && warn.isNotEmpty()) {g.setColour(kText); g.drawText(warn, r.removeFromTop(20), juce::Justification::centredLeft, true);}
            r.removeFromTop(4);
            const int nameW = tuned ? 210 : 104, barW = juce::jlimit(80, 200, r.getWidth()/4);
            auto pct = [](double v) {return juce::String(juce::roundToInt(100*v)) + "%";};
            if (deep) {
                for (auto& l : rows) { auto q = r.removeFromTop(24); g.setFont(juce::Font(14.0f)); g.setColour(kText); g.drawText(l.name, q.removeFromLeft(rowW), juce::Justification::centredLeft, true); bar(g, q.removeFromLeft(barW).reduced(0, 3), l.s, l.strong ? kAccent : kDim); q.removeFromLeft(10); g.setColour(kText); g.drawText(l.s.enough() ? juce::String(100*l.s.share, 1) + "%  " + rowSay : juce::String("too few chart songs to say"), q, juce::Justification::centredLeft, true); }
                g.setColour(kDim); g.setFont(juce::Font(12.0f)); g.drawText(rowHelp.isNotEmpty() ? rowHelp : juce::String("50% = guessing. Grey zone = what luck alone can do. Movement = the balance swings, does not just climb, and punches."), r.removeFromTop(20), juce::Justification::centredLeft, true);
                g.setColour(kText); g.setFont(juce::Font(13.5f)); g.drawText(why, r.removeFromTop(22), juce::Justification::centredLeft, true); return;
            }
            if (tuned) {
                auto row = [&](const juce::String& n, const mdark::hits::Split& s, juce::Colour c) { auto q = r.removeFromTop(24); g.setColour(kText); g.drawText(n, q.removeFromLeft(nameW), juce::Justification::centredLeft, true); bar(g, q.removeFromLeft(barW).reduced(0, 3), s, c); q.removeFromLeft(10); g.setColour(kText); g.drawText(pct(s.share) + " of pairs right", q, juce::Justification::centredLeft, true); };
                row("Chris's settings", before, kDim); if (hasNow) row("On the sliders now *", now, kDim); row("New settings, unseen years", after, proven ? kAccent : kDim);
                g.setColour(kDim); g.setFont(juce::Font(12.0f)); g.drawText("50% = guessing. On the years it was tuned on it gets " + pct(seen) + ", which always flatters." + (hasNow ? "   * may have been tuned on these songs, so the same goes for that one." : ""), r.removeFromTop(20), juce::Justification::centredLeft, true);
                if (why.isNotEmpty()) {g.setColour(kText); g.setFont(juce::Font(13.5f)); g.drawText(why, r.removeFromTop(22), juce::Justification::centredLeft, true);}
                return;
            }
            int at = 0; for (auto& l : lines) {
                if (at == 0 || at == kResults) { g.setFont(juce::Font(12.0f, juce::Font::bold)); g.setColour(kDim); g.drawText(at == 0 ? "THE RESULT: how the grades do now" : "WHAT THE SONGS ARE LIKE: what a grade can be made from", r.removeFromTop(22), juce::Justification::bottomLeft, true); } ++at;
                auto q = r.removeFromTop(21); const bool strong = l.verdict == 3; g.setFont(juce::Font(14.0f)); g.setColour(l.verdict >= 2 ? kText : kDim);
                g.drawText(l.name, q.removeFromLeft(nameW), juce::Justification::centredLeft, true); bar(g, q.removeFromLeft(barW).reduced(0, 2), l.s, strong ? kAccent : kDim); q.removeFromLeft(10);
                g.setColour(l.verdict >= 2 ? kText : kDim); const bool up = l.s.share >= 0.5; const double share = up ? l.s.share : 1 - l.s.share;
                g.drawText(l.verdict == 0 ? juce::String("too few songs") : l.verdict == 1 ? juce::String("no clear difference") : (strong ? "clear: " : "maybe: ") + (up ? one : other) + " " + l.more + ", in " + pct(share) + " of pairs", q, juce::Justification::centredLeft, true);
            }
            g.setColour(kDim); g.setFont(juce::Font(12.0f)); g.drawText("Bar to the right = the " + many + " have more of it. Grey zone = what luck alone can do.", r.removeFromTop(18), juce::Justification::centredLeft, true);
        }
    } report;
    //---------------------------------------------------------------- THE HIT TARGET: which hits it is made from. It keeps itself up to date (HitKeeper.inc); nothing here needs pressing.
    struct TargetBar : public juce::Component {
        LabView* owner = nullptr; juce::TextEditor from, to; juce::TextButton all{"All"}; juce::ComboBox genre; juce::StringArray genres; /*their names as stored; [0] = "" = every genre*/ juce::String genreList; int seen = -1, seenLeft = -1; juce::String line, note; bool few = false;
        TargetBar() {
            for (auto* e : {&from, &to}) {
                addAndMakeVisible(e); e->setInputRestrictions(4, "0123456789"); e->setJustification(juce::Justification::centred); e->setSelectAllWhenFocused(true);
                e->setColour(juce::TextEditor::backgroundColourId, kPanel); e->setColour(juce::TextEditor::textColourId, kText); e->setColour(juce::TextEditor::outlineColourId, kDim.withAlpha(0.5f));
                e->onReturnKey = [this] { use(); }; e->onFocusLost = [this] { use(); }; e->setTooltip("The years of the hits you aim for. Empty = open. Chart years, so a 1973 hit stays a 1973 hit on a 2012 remaster. Press Enter to use them.");
            }
            from.setTextToShowWhenEmpty("first", kDim); to.setTextToShowWhenEmpty("last", kDim);
            addAndMakeVisible(all); styleButton(all); all.setTooltip("Every year: the broadest idea of a finished hit record."); all.onClick = [this] { from.clear(); to.clear(); use(); };
            addAndMakeVisible(genre); genre.setTooltip("The genre of the hits you aim for. Only genres with at least 50 hits in your library are in the list: tag more songs and more of them appear. With all genres, each of them weighs the same.");
            genre.setColour(juce::ComboBox::backgroundColourId, kPanel); genre.setColour(juce::ComboBox::textColourId, kText); genre.setColour(juce::ComboBox::outlineColourId, kDim.withAlpha(0.5f)); genre.onChange = [this] { use(); };
        }
        void use() {
            if (owner->hits == nullptr) return;
            auto y = mdark::hits::HitYears{from.getText().getIntValue(), to.getText().getIntValue()};
            for (int* v : {&y.from, &y.to}) if (*v > 0 && *v < 100) *v += *v < 30 ? 2000 : 1900; //"87" is 1987
            if (y.from > 0 && y.to > 0 && y.from > y.to) std::swap(y.from, y.to);
            const int g = genre.getSelectedId() - 1; y.genre = g >= 0 && g < genres.size() ? genres[g] : owner->hits->years().genre;
            owner->hits->setYears(y); show(y);
        }
        void show(mdark::hits::HitYears y) { from.setText(y.from > 0 ? juce::String(y.from) : juce::String(), false); to.setText(y.to > 0 ? juce::String(y.to) : juce::String(), false); from.repaint(); to.repaint(); }
        void listGenres(const mdark::hits::HitResult* r, const juce::String& now) {
            juce::StringArray names{juce::String()}, words{"All genres"}; if (r != nullptr) for (auto& g : mdhit::genresOf(r->songs)) { const auto n = juce::String::fromUTF8(g.first.c_str()); names.add(n); words.add((n == "funk / soul" ? juce::String("Soul / funk") : n.substring(0, 1).toUpperCase() + n.substring(1)) + "  (" + juce::String(g.second) + ")"); }
            if (names.indexOf(now) < 0) {names.add(now); words.add(now + "  (few)");}
            const auto list = words.joinIntoString("|"); if (list != genreList) {genreList = list; genres = names; genre.clear(juce::dontSendNotification); for (int i = 0; i < words.size(); ++i) genre.addItem(words[i], i + 1);}
            genre.setSelectedId(genres.indexOf(now) + 1, juce::dontSendNotification);
        }
        void follow() { //called while gradeLAB shows
            auto& h = *owner->hits; const int left = h.left(); if (h.generation() == seen && left == seenLeft) return;
            const bool fresh = h.generation() != seen; seen = h.generation(); seenLeft = left; const auto y = h.years(); if (fresh && !from.hasKeyboardFocus(true) && !to.hasKeyboardFocus(true)) show(y);
            const auto* r = h.result(); few = false; if (fresh) listGenres(r, y.genre);
            if (r == nullptr) {line = "Working it out ..."; note.clear();}
            else if (r->builtIn) {line = "Built-in target (1067 hits, all years)"; note = "Fewer than " + juce::String(mdhit::kFewHits) + " tracks here have a Chart score of 85 or more, so it uses the one meterDARK comes with."; few = r->songs.size() > 0;}
            else if (!r->target.ok()) {line = y.genre.isEmpty() ? "No hits in these years" : "Too few hits in these years"; note = "Choose wider years, or All."; few = true;}
            else {
                few = r->target.hits < mdhit::kFewHits; line = juce::String(r->target.hits) + " hits" + (few ? "  -  few, so read it loosely" : "");
                note = "How many out of 100 of these hits are closer to the target: 1 = the best, 50 = a typical hit, 100 = further off than nearly all of them. Green = on target (" + juce::String((int)mdhit::kEdge) + " or less). Hits = Chart score 85 or more.";
            }
            if (left > 0) line << "      measuring new tracks: " << left << " to go";
            repaint(); if (fresh) owner->model.refresh();
        }
        void resized() override { auto r = getLocalBounds().reduced(8, 0).withHeight(32).withTrimmedTop(5); r.removeFromLeft(100); from.setBounds(r.removeFromLeft(56)); r.removeFromLeft(22); to.setBounds(r.removeFromLeft(56)); r.removeFromLeft(8); all.setBounds(r.removeFromLeft(48)); r.removeFromLeft(8); genre.setBounds(r.removeFromLeft(juce::jlimit(110, 150, r.getWidth()/3))); }
        void paint(juce::Graphics& g) override {
            g.fillAll(kPanel.darker(0.2f)); auto r = getLocalBounds().reduced(8, 0); auto top = r.removeFromTop(32).withTrimmedTop(5);
            g.setColour(kAccent); g.setFont(juce::Font(15.0f, juce::Font::bold)); g.drawText("HIT TARGET", top.removeFromLeft(100), juce::Justification::centredLeft);
            g.setColour(kDim); g.setFont(juce::Font(14.0f)); g.drawText("to", from.getRight(), top.getY(), 22, top.getHeight(), juce::Justification::centred);
            const int x = genre.getRight() + 14; g.setColour(few ? juce::Colour(0xffffc83d) : kText); g.drawText(line, x, top.getY(), getWidth() - x - 8, top.getHeight(), juce::Justification::centredLeft, true);
            g.setColour(kDim); g.setFont(juce::Font(12.5f)); g.drawText(note, r.withHeight(18), juce::Justification::centredLeft, true);
        }
    } target;
    //---------------------------------------------------------------- settings panel
    struct ClickLabel : public juce::Label { std::function<void()> onClick; void mouseUp(const juce::MouseEvent&) override { if (onClick) onClick(); } };
    bool advancedOpen = false;
    struct Row { ClickLabel name; juce::Slider slider; juce::String group; bool header = false; juce::Component* ctl = nullptr; }; //ctl: a button with its caption in `name`
    juce::OwnedArray<Row> rows;
    juce::Component settingsPanel;
    juce::Viewport settingsView;

    void toggleAdvanced() { //the click comes from a label that buildSettings() deletes, so the list is rebuilt just afterwards
        advancedOpen = !advancedOpen; juce::Component::SafePointer<LabView> sp(this);
        juce::MessageManager::callAsync([sp] { if (sp != nullptr) sp->buildSettings(); });
    }
    //the Lab grades belong to the settings they were made with: once those change, they go (the Library's "My grade" stays until the next Re-score library)
    void settingsMoved() {
        if (mode != 1) return;
        if (scoring) {cancelScoring = true; return;}
        if (canLive()) {liveOn = true; startLive(); return;}
        liveOn = false;
        if (std::none_of(scoreResults.begin(), scoreResults.end(), [](const ScoreRow& x) {return x.done;})) return;
        scoreResults.assign(tracks.size(), {}); labRanks.clear(); model.refresh();
        status.setText("The settings changed, so the old Lab grades are cleared. Re-score to see the new ones.", juce::dontSendNotification);
    }
    //LIVE: while a slider moves, the Lab grades of the selected tracks move with it (with none selected, or hundreds: the rows on the screen). See LiveSong in DeepSearch.h.
    static constexpr int kLiveMost = 300; bool liveOn = false, liveBusy = false, liveAgain = false, dragging = false; std::vector<int> liveRows; std::vector<double> liveKey; int liveRun = 0;
    std::map<juce::String, std::shared_ptr<mdark::hits::LiveSong>> live; //only the running job uses it, one at a time
    bool canLive() const { return mode == 1 && loaded && !loading && !busy() && !tracks.empty() && mdark::hits::fastScoreKnows(labVersion.toStdString()); }
    std::vector<int> rowsForLive(bool& picked) {
        std::vector<int> out; const auto rows = table.getSelectedRows(); picked = rows.size() > 0 && rows.size() <= kLiveMost; const int n = (int)model.order.size();
        if (picked) {for (int k = 0; k < rows.size(); ++k) if (rows[k] >= 0 && rows[k] < n) out.push_back(model.order[(size_t)rows[k]]);}
        else if (auto* v = table.getViewport()) {const int h = juce::jmax(1, table.getRowHeight()), a = v->getViewPositionY()/h; for (int r = a; r <= a + v->getViewHeight()/h + 1 && r < n; ++r) if (r >= 0) out.push_back(model.order[(size_t)r]);}
        return out;
    }
    void startLive() {
        if (liveBusy) {liveAgain = true; return;}
        bool picked = false; auto rows = rowsForLive(picked); if (rows.empty()) return;
        struct Job { int i; juce::String id, grade; std::shared_ptr<const mdark::WindowData> w; }; auto jobs = std::make_shared<std::vector<Job>>(); for (int i : rows) if (tracks[(size_t)i].w2 != nullptr) jobs->push_back({i, tracks[(size_t)i].id, {}, tracks[(size_t)i].w2});
        std::vector<double> key; for (auto& p : mdark::scoreParamInfo()) key.push_back(score.*(p.member));
        liveRows = rows; liveBusy = true; liveAgain = false; const auto s = score; const bool matched = loadedMatched; const int run = liveRun; juce::Component::SafePointer<LabView> sp(this);
        pool.addJob([this, sp, jobs, key, s, matched, run, picked] {
            std::map<juce::String, std::shared_ptr<mdark::hits::LiveSong>> keep; std::vector<mdark::hits::LiveSong*> song; for (auto& j : *jobs) {auto& x = live[j.id]; if (x == nullptr) x = std::make_shared<mdark::hits::LiveSong>(); keep[j.id] = x; song.push_back(x.get());} live.swap(keep);
            mdark::hits::parallel(jobs->size(), [&](size_t k) { auto& j = (*jobs)[k]; if (!closing) try {j.grade = song[k]->grade(j.w->names, j.w->values, matched, s);} catch (...) {} }); //one damaged track must never take the app down
            juce::MessageManager::callAsync([this, sp, jobs, key, run, picked] {
                if (sp == nullptr) return; liveBusy = false;
                if (run == liveRun && liveOn && canLive()) {
                    if (key != liveKey || scoreResults.size() != tracks.size()) {scoreResults.assign(tracks.size(), {}); labRanks.clear(); liveKey = key;} //the grades of the settings before
                    for (auto& j : *jobs) if (j.i < (int)tracks.size() && tracks[(size_t)j.i].id == j.id) {auto& r = scoreResults[(size_t)j.i]; r.grade = r.bonus = j.grade; r.done = true;}
                    if (!liveAgain) status.setText(picked ? "Live: the Lab grades of your " + juce::String((int)jobs->size()) + " selected track" + (jobs->size() == 1 ? "" : "s") + " follow the sliders. Re-score library does them all." : juce::String("Live: the Lab grades of the rows on the screen follow the sliders. Re-score library does them all."), juce::dontSendNotification);
                    if (picked && !dragging && !liveAgain && model.sortCol == 3) sortInPlace(); else table.repaint(); //rows stay where they are while you drag
                }
                if (liveAgain) {liveAgain = false; if (liveOn && canLive()) startLive();}
            });
        });
    }
    void followLive() { if (!liveOn || liveBusy || dragging || !canLive()) return; bool picked = false; const auto now = rowsForLive(picked); bool gone = now != liveRows; for (int i : now) if (!gone && tracks[(size_t)i].w2 != nullptr) gone = i >= (int)scoreResults.size() || !scoreResults[(size_t)i].done; if (gone) startLive(); } //scrolled, or other tracks selected
    void dragEnded() { dragging = false; if (liveOn && !liveBusy && canLive() && liveKey.size() > 0 && model.sortCol == 3 && table.getNumSelectedRows() > 0 && table.getNumSelectedRows() <= kLiveMost) sortInPlace(); }
    void sortInPlace() { //sorted by Lab grade: the list goes in order again, and the selected tracks stay where you were looking at them
        auto* v = table.getViewport(); const int h = juce::jmax(1, table.getRowHeight()), offset = v != nullptr ? table.getSelectedRow(0)*h - v->getViewPositionY() : 0;
        model.refresh(); if (v != nullptr && table.getNumSelectedRows() > 0) v->setViewPosition(v->getViewPositionX(), juce::jmax(0, table.getSelectedRow(0)*h - offset));
    }
    void buildSettings() {
        dragging = false;
        blocksToggle.setVisible(false); //it lives under gradeLAB's ADVANCED
        levelTestButton.setVisible(false); //it lives under ADVANCED > CHECKS (hintLAB) and is put back there below
        rows.clear();
        auto addHeader = [&](const juce::String& t) {
            auto* r = rows.add(new Row()); r->header = true; r->name.setText(t, juce::dontSendNotification);
            r->name.setFont(juce::Font(15.0f, juce::Font::bold)); r->name.setColour(juce::Label::textColourId, kAccent);
            settingsPanel.addAndMakeVisible(r->name);
        };
        auto addSlider = [&](const juce::String& label, double lo, double hi, double val, int dec, const juce::String& unit, const juce::String& help, std::function<void(double)> set, double def) {
            auto* r = rows.add(new Row());
            r->name.setText(label, juce::dontSendNotification); r->name.setColour(juce::Label::textColourId, kText); r->name.setTooltip(help);
            r->slider.setSliderStyle(juce::Slider::LinearHorizontal);
            r->slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 20);
            r->slider.setRange(lo, hi, dec <= 0 ? 1.0 : std::pow(10.0, -dec));
            r->slider.setSkewFactorFromMidPoint(juce::jlimit(lo + (hi - lo)*0.05, hi - (hi - lo)*0.05, def));
            r->slider.setValue(val, juce::dontSendNotification);
            r->slider.setDoubleClickReturnValue(true, def);
            r->slider.setTextValueSuffix(unit);
            r->slider.setTooltip(help + "   (double-click: back to " + juce::String(def, dec) + unit + ")");
            r->slider.setColour(juce::Slider::textBoxTextColourId, kText); r->slider.setColour(juce::Slider::textBoxOutlineColourId, kPanel);
            r->slider.setColour(juce::Slider::trackColourId, kAccent.withAlpha(0.6f)); r->slider.setColour(juce::Slider::backgroundColourId, kPanel);
            r->slider.onValueChange = [this, set, s = &r->slider] { set(s->getValue()); if (mode == 0) startTimer(120), pendingRecompute = true; else settingsMoved(); };
            r->slider.onDragStart = [this] {dragging = true;}; r->slider.onDragEnd = [this] {dragEnded();};
            settingsPanel.addAndMakeVisible(r->name); settingsPanel.addAndMakeVisible(r->slider);
        };
        if (mode == 0) {
            const char* groups[4][2] = {{"foundation", "FOUNDATION  (steady / wild)"}, {"punch", "PUNCH  (dynamic / squashed)"}, {"detail", "TONE  (warm / bright)"}, {"all", "ALL THREE"}};
            //the settings meterDARK shows (its "tuneN" settings) come first; the constants inside its code, which it has no controls for, sit behind ADVANCED
            for (auto& g : groups) {
                addHeader(g[1]);
                for (size_t i = 0; i < mdark::hintParams().size(); ++i) {
                    const auto& p = mdark::hintParams()[i];
                    if (juce::String(p.group) != g[0] || !juce::String(p.key).startsWith("tune")) continue;
                    addSlider(p.label, p.lo, p.hi, hints.v[i], p.decimals, p.unit, p.help, [this, i](double v) {hints.v[i] = v;}, p.def);
                }
            }
            addHeader(juce::String(advancedOpen ? "v " : "> ") + "ADVANCED  (fixed inside meterDARK, no controls there)");
            rows.getLast()->name.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            rows.getLast()->name.setTooltip("Click to show or hide. These shape how the readings are measured. \"Set from my library\" sets the movement range, punch range, tone range and tone centre; the rest stay as they are. Send passes them all to meterDARK.");
            rows.getLast()->name.onClick = [this] { toggleAdvanced(); };
            if (advancedOpen) for (auto& g : groups) {
                bool any = false;
                for (size_t i = 0; i < mdark::hintParams().size(); ++i) {
                    const auto& p = mdark::hintParams()[i];
                    if (juce::String(p.group) != g[0] || juce::String(p.key).startsWith("tune")) continue;
                    if (!any) { any = true; addHeader(juce::String(g[0]).toUpperCase()); rows.getLast()->name.setFont(juce::Font(13.0f, juce::Font::bold)); rows.getLast()->name.setColour(juce::Label::textColourId, kDim); }
                    addSlider(p.label, p.lo, p.hi, hints.v[i], p.decimals, p.unit, p.help, [this, i](double v) {hints.v[i] = v;}, p.def);
                }
            }
            if (advancedOpen) { //CHECKS: tests of the readings, not part of setting the triggers
                addHeader("CHECKS"); rows.getLast()->name.setFont(juce::Font(13.0f, juce::Font::bold)); rows.getLast()->name.setColour(juce::Label::textColourId, kDim);
                auto addCheck = [&](juce::TextButton& b, const juce::String& caption) {
                    auto* r = rows.add(new Row()); r->ctl = &b;
                    r->name.setText(caption, juce::dontSendNotification); r->name.setFont(juce::Font(12.0f)); r->name.setColour(juce::Label::textColourId, kDim);
                    settingsPanel.addAndMakeVisible(r->name); settingsPanel.addAndMakeVisible(b);
                };
                addCheck(levelTestButton, "checks the readings do not change when the same track is played quieter (they should not).");
            }
        } else {
            addHeader("WHAT THE GRADE REWARDS");
            const auto& used = mdark::tunableSettingsUsed(labVersion.toStdString());
            const mdark::ScoreParams defaults;
            auto addLevel = [&](int level) {
                for (auto& p : mdark::scoreParamInfo()) {
                    if (p.level != level || std::find(used.begin(), used.end(), std::string(p.key)) == used.end()) continue;
                    auto member = p.member;
                    addSlider(p.label, p.lo, p.hi, score.*member, p.decimals, "", p.help, [this, member](double v) {score.*member = v;}, defaults.*member);
                }
            };
            addLevel(0);
            addHeader(juce::String(advancedOpen ? "v " : "> ") + "ADVANCED");
            rows.getLast()->name.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            rows.getLast()->name.setTooltip("Click to show or hide. How each meter listens. You don't need these to begin with.");
            rows.getLast()->name.onClick = [this] { toggleAdvanced(); };
            if (advancedOpen) {
                addLevel(1);
                auto addControl = [&](juce::Component& c, const juce::String& caption) {
                    auto* r = rows.add(new Row()); r->ctl = &c; c.setVisible(true);
                    r->name.setText(caption, juce::dontSendNotification); r->name.setFont(juce::Font(12.0f)); r->name.setColour(juce::Label::textColourId, kDim);
                    settingsPanel.addAndMakeVisible(r->name); settingsPanel.addAndMakeVisible(c);
                };
                addControl(blocksToggle, "also use tracks other people shared with you in full packs.");
            }
        }
        layoutSettings();
    }
    bool pendingRecompute = false;
    void layoutSettings() {
        int y = 4; const int w = settingsPanel.getWidth() > 0 ? settingsPanel.getWidth() : 380;
        for (auto* r : rows) {
            if (r->header) {y += 6; r->name.setBounds(0, y, w, 22); y += 24; continue;}
            if (r->ctl != nullptr) {r->ctl->setBounds(0, y, 150, 26); r->name.setBounds(156, y - 2, w - 156, 58); y += 62; continue;}
            r->name.setBounds(0, y, 150, 24);
            r->slider.setBounds(150, y, w - 150, 24);
            y += 27;
        }
        settingsPanel.setSize(w, y + 6);
    }
    void setMode(int m) {
        mode = m;
        for (auto* b : {&fromLibrary, &exportButton}) b->setVisible(m == 0);
        percentBox.setVisible(m == 0);
        for (auto* b : {&rescoreButton, &selectedButton, &gradeExportButton, &stockGradeButton, &tagButton, &compareButton, &tuneButton, &deepButton, &shapeButton, &rulesButton, &viewButton}) b->setVisible(m == 1);
        versusBox.setVisible(m == 1);
        resetButton.setButtonText(m == 0 ? "Use the hits' limits" : "Chris's settings");
        buildSettings();
        model.setColumns(m);
        resized();
        if (m == 0) recompute();
        else status.setText("Start with step 1. Nothing here changes the Library's own grades.", juce::dontSendNotification);
    }

    //---------------------------------------------------------------- the results table
    struct Model : public juce::TableListBoxModel {
        LabView* owner = nullptr; int mode = 0; int sortCol = 1; bool fwd = true; std::vector<int> order;
        juce::TableListBox* table() { return &owner->table; }
        void setColumns(int m) {
            mode = m;
            auto& h = owner->table.getHeader();
            h.removeAllColumns();
            if (m == 0) {
                const char* c[] = {"Track", "Grade", "Foundation", "Steady %", "Wild %", "Punch", "Dynamic %", "Squashed %", "Tone", "Warm %", "Bright %"};
                for (int i = 0; i < 11; ++i) h.addColumn(c[i], i + 1, i == 0 ? 240 : (i == 1 ? 70 : 82), 30, 600, juce::TableHeaderComponent::defaultFlags);
            } else {
                const char* c[] = {"Track", "Grade", "Lab grade", "Chart year", "Chart", "Moved"};
                for (int i = 0; i < 6; ++i) h.addColumn(c[i], i + 1, i == 0 ? 236 : i == 2 || i == 3 ? 84 : 76, 30, 600, juce::TableHeaderComponent::defaultFlags);
                h.addColumn("Chart score", kScore, 88, 30, 600, juce::TableHeaderComponent::defaultFlags, 3); //beside the Lab grade
                h.addColumn("Hit target", kTarget, 78, 30, 600, juce::TableHeaderComponent::defaultFlags, 2); h.addColumn("Furthest off", kOff, 90, 30, 600, juce::TableHeaderComponent::defaultFlags, 3); //beside Chris's grade
            }
            if (m == 1) h.addColumn("Clearest at", kClear, 90, 30, 600, juce::TableHeaderComponent::defaultFlags, 4); //from the shape test
            h.addColumn("Artist", kArtist, 150, 30, 600, juce::TableHeaderComponent::defaultFlags, 1); //second, whatever its number: the others keep theirs
            sortCol = 1; fwd = true;
            refresh();
        }
        static constexpr int kArtist = 20, kScore = 21, kTarget = 22, kOff = 23, kClear = 24;
        const mdhit::Grade* hit(int i) const { return owner->hits != nullptr && i < (int)owner->tracks.size() ? owner->hits->of(owner->tracks[(size_t)i].id) : nullptr; }
        double num(int i, int col) const {
            const auto& o = *owner;
            if (mode == 0) {
                if (i >= (int)o.hintResults.size()) return 0;
                const auto& r = o.hintResults[(size_t)i];
                if (col < 3 || col > 11) return 0;
                const int k = (col - 3)/3, what = (col - 3)%3;
                return what == 0 ? r.reading[k] : (what == 1 ? r.under[k] : r.over[k]);
            }
            if (col == kTarget) {const auto* g = hit(i); return g != nullptr ? g->number : 0;}
            if (col == kClear) {const auto f = o.shapeBest.find(o.tracks[(size_t)i].id); return f == o.shapeBest.end() ? 0 : f->second.first < 0 ? 99 : f->second.first + juce::jlimit(0.0, 0.99, f->second.second/100.0);}
            switch (col) {case kScore: return o.tracks[(size_t)i].chart.score; case 4: return o.tracks[(size_t)i].chart.year; case 5: return o.tracks[(size_t)i].chart.best;
                          case 6: return i < (int)o.labRanks.size() ? o.origRank((size_t)i) - o.labRanks[(size_t)i] : 0; default: return 0;}
        }
        juce::String text(int i, int col) const {
            const auto& o = *owner;
            if (i >= (int)o.tracks.size()) return {};
            const auto& t = o.tracks[(size_t)i];
            if (col == 1) return t.file;
            if (col == kArtist) return t.artist;
            if (col == kTarget || col == kOff) {const auto* g = hit(i); return g == nullptr ? juce::String() : col == kTarget ? juce::String(g->number) : juce::String(g->word());}
            if (col == 2) return t.grade;
            if (col == kClear) {const auto f = o.shapeBest.find(t.id); return f == o.shapeBest.end() ? juce::String() : windowText(f->second.first);}
            if (mode == 0) {
                if (i >= (int)o.hintResults.size() || o.hintResults[(size_t)i].audible == 0) return {};
                const bool pct = (col - 3)%3 != 0;
                return pct ? juce::String(juce::roundToInt(num(i, col)*100.0)) : juce::String(num(i, col), 2);
            }
            if (col == 3) return i < (int)o.scoreResults.size() && o.scoreResults[(size_t)i].done ? o.scoreResults[(size_t)i].grade : juce::String();
            if (col == kScore) return t.chart.score >= 0 ? juce::String(t.chart.score, 1) : juce::String();
            if (col == 4) return t.chart.year > 0 ? juce::String(t.chart.year) : juce::String();
            if (col == 5) return t.chart.year <= 0 ? juce::String() : t.chart.nearMiss ? "miss (" + juce::String(t.chart.best) + ")" : juce::String(t.chart.best);
            if (o.labRanks.empty() || o.labRanks[(size_t)i] == 0) return {};
            const int mv = (int)num(i, 6);
            return mv == 0 ? juce::String("-") : (mv > 0 ? "up " + juce::String(mv) : "down " + juce::String(-mv));
        }
        void refresh() {
            const int n = (int)owner->tracks.size();
            std::vector<int> selIds; { const auto sel = owner->table.getSelectedRows(); for (int k = 0; k < sel.size(); ++k) if (sel[k] >= 0 && sel[k] < (int)order.size()) selIds.push_back(order[(size_t)sel[k]]); }
            order.clear();
            //only the tracks the LAB works from (the Library's filters), narrowed by the search box (view only: it never changes what is calculated)
            juce::StringArray words; words.addTokens(owner->search.getText().trim().toLowerCase(), " ", "\"");
            words.removeEmptyStrings();
            for (int i = 0; i < n; ++i) {
                if (!owner->inUse((size_t)i)) continue;
                bool ok = true; for (auto& w : words) if (!owner->tracks[(size_t)i].hay.contains(w)) {ok = false; break;}
                if (ok) order.push_back(i);
            }
            owner->countLabel.setText(words.isEmpty() ? juce::String((int)order.size()) + " tracks" : juce::String((int)order.size()) + " of " + juce::String(owner->usedCount()) + " tracks", juce::dontSendNotification);
            const bool textCol = sortCol == 1 || sortCol == kArtist || sortCol == kOff || sortCol == 2 || (mode == 1 && sortCol == 3);
            std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
                if (sortCol == 2 || (mode == 1 && sortCol == 3)) { //grades by their TEXT (like Finder), ungraded / not yet scored last; ties by name
                    if (mode == 1 && sortCol == 3) { auto scored = [&](int i) {return i < (int)owner->scoreResults.size() && owner->scoreResults[(size_t)i].done;}; const bool sa = scored(a), sb = scored(b); if (sa != sb) return sa; } //1000+ comes before "not scored"
                    const int c = mdark::compareGradeTextDir(text(a, sortCol).toStdString(), text(b, sortCol).toStdString(), fwd);
                    if (c != 0) return c < 0;
                    return owner->tracks[(size_t)a].file.compareNatural(owner->tracks[(size_t)b].file) < 0;
                }
                if (sortCol == kArtist) { //blanks last, songs of one artist by name
                    const auto &x = owner->tracks[(size_t)a], &y = owner->tracks[(size_t)b]; if (x.artist.isEmpty() != y.artist.isEmpty()) return y.artist.isEmpty();
                    const int c = x.artist.compareNatural(y.artist); if (c != 0) return fwd ? c < 0 : c > 0; return x.file.compareNatural(y.file) < 0;
                }
                if (sortCol == kOff) { //blanks last; the ones furthest off first within a word
                    const auto x = text(a, kOff), y = text(b, kOff); if (x.isEmpty() != y.isEmpty()) return y.isEmpty();
                    const int c = x.compare(y); if (c != 0) return fwd ? c < 0 : c > 0; return num(a, kTarget) > num(b, kTarget);
                }
                if (textCol) {const int c = text(a, sortCol).compareNatural(text(b, sortCol)); return fwd ? c < 0 : c > 0;}
                if (mode == 1 && sortCol >= 4 && sortCol != kArtist) { //blanks last, whichever way it is sorted; near misses after every hit
                    const bool ba = text(a, sortCol).isEmpty(), bb = text(b, sortCol).isEmpty(); if (ba != bb) return bb;
                    if (sortCol == 5) { const bool ma = owner->tracks[(size_t)a].chart.nearMiss, mb = owner->tracks[(size_t)b].chart.nearMiss; if (ma != mb) return fwd ? mb : ma; }
                }
                const double va = num(a, sortCol), vb = num(b, sortCol);
                return fwd ? va < vb : va > vb;
            });
            owner->table.updateContent(); owner->table.repaint();
            if (!selIds.empty()) { //keep the picked tracks picked (sorting and re-scoring move the rows)
                juce::SparseSet<int> keep;
                for (size_t k = 0; k < order.size(); ++k) if (std::find(selIds.begin(), selIds.end(), order[k]) != selIds.end()) keep.addRange({(int)k, (int)k + 1});
                owner->table.setSelectedRows(keep, juce::dontSendNotification);
            }
        }
        int getNumRows() override { return (int)order.size(); }
        void paintRowBackground(juce::Graphics& g, int row, int, int, bool sel) override { g.fillAll(sel ? kSelect : (row % 2 ? kRowAlt : kBg)); }
        void paintCell(juce::Graphics& g, int row, int col, int w, int h, bool) override {
            if (row < 0 || row >= (int)order.size()) return;
            const int i = order[(size_t)row];
            juce::Colour c = kText;
            if (mode == 0 && col >= 4 && col <= 11 && (col - 3)%3 != 0 && num(i, col) > 0.5) c = kAccent; //that hint shows most of the time
            if (mode == 1 && col == 3 && i < (int)owner->scoreResults.size() && owner->scoreResults[(size_t)i].done && owner->scoreResults[(size_t)i].grade != owner->tracks[(size_t)i].grade) c = kYours;
            if (mode == 1 && (col == kTarget || col == kOff)) {const auto* q = hit(i); if (q != nullptr) c = q->number <= (int)mdhit::kEdge ? kInside : kText.withAlpha(0.85f);}
            juce::String t = text(i, col); //no number = 1000 or worse; an empty cell in the Lab column = not re-scored
            if (t.isEmpty() && !owner->tracks[(size_t)i].core2().empty() && (col == 2 || (mode == 1 && col == 3 && i < (int)owner->scoreResults.size() && owner->scoreResults[(size_t)i].done))) { t = "1000+"; c = c.withAlpha(0.6f); }
            g.setColour(c); g.setFont(juce::Font(14.0f));
            g.drawText(t, 6, 0, w - 12, h, col <= 2 || col == kArtist || col == kOff || (mode == 1 && col == 3) ? juce::Justification::centredLeft : juce::Justification::centredRight, true);
        }
        void sortOrderChanged(int col, bool forwards) override { sortCol = col; fwd = forwards; refresh(); }
        void selectedRowsChanged(int) override { owner->dist.repaint(); owner->followShape(); }
    } model;
    friend struct Model;

    //---------------------------------------------------------------- where the library's readings sit
    //One row per swing bar: the hills show where your library spends its playing time, the dots are the tracks' averages. White line = balance point, coloured lines = where each side lights up.
    struct Dist : public juce::Component {
        LabView* owner = nullptr;
        void paint(juce::Graphics& g) override {
            g.fillAll(kPanel.darker(0.2f));
            const auto& o = *owner; const auto& h = o.hints;
            static const juce::Colour cs[3] = {juce::Colour(70, 205, 100), juce::Colour(80, 140, 255), juce::Colour(240, 85, 75)};
            int selTrack = -1; { const int sr = o.table.getSelectedRow(); if (sr >= 0 && sr < (int)o.model.order.size()) selTrack = o.model.order[(size_t)sr]; }
            const int rowH = getHeight()/3;
            for (int k = 0; k < 3; ++k) {
                auto r = getLocalBounds().withY(k*rowH).withHeight(rowH).reduced(8, 4);
                auto names = r.removeFromLeft(86);
                g.setColour(kText); g.setFont(juce::Font(13.0f, juce::Font::bold)); g.drawText(kSwing[k][0], names, juce::Justification::centredLeft);
                g.setColour(kDim); g.setFont(juce::Font(12.0f));
                g.drawText(kSwing[k][1], r.removeFromLeft(56), juce::Justification::centredRight); r.removeFromLeft(8);
                g.drawText(kSwing[k][2], r.removeFromRight(60), juce::Justification::centredLeft); r.removeFromRight(8);
                const float x0 = (float)r.getX(), wd = (float)r.getWidth(), base = (float)r.getBottom() - 8.0f, tall = (float)r.getHeight() - 10.0f;
                std::vector<double> sum((size_t)mdark::HintTrackResult::bins, 0.0);
                for (auto& t : o.hintResults) if (t.audible > 0) for (size_t b = 0; b < sum.size(); ++b) sum[b] += t.spread[k][b];
                double top = 0; for (size_t b = 2; b + 2 < sum.size(); ++b) top = juce::jmax(top, (sum[b-2] + sum[b-1] + sum[b] + sum[b+1] + sum[b+2])/5.0);
                if (top > 0) for (size_t b = 0; b < sum.size(); ++b) {
                    double v = 0; int n = 0; for (int j = -2; j <= 2; ++j) if ((int)b + j >= 0 && (int)b + j < (int)sum.size()) {v += sum[(size_t)((int)b + j)]; ++n;}
                    const float hh = tall*(float)juce::jmin(1.0, v/(double)n/top), bw = wd/(float)sum.size();
                    g.setColour(cs[k].withAlpha(0.35f)); g.fillRect(x0 + bw*(float)b, base - hh, bw + 0.3f, hh);
                }
                g.setColour(kDim.withAlpha(0.5f)); g.fillRect(x0, base, wd, 1.0f);
                const double mid = h[kMarks[k][1]], lo = mid - h[kMarks[k][0]], hi = mid + h[kMarks[k][2]];
                auto X = [&](double v) {return x0 + wd*(float)juce::jlimit(0.0, 1.0, v);};
                for (size_t ti = 0; ti < o.hintResults.size(); ++ti) if ((int)ti != selTrack && o.hintResults[ti].audible > 0) {
                    g.setColour(kText.withAlpha(0.45f)); g.fillEllipse(X(o.hintResults[ti].reading[k]) - 2.0f, base - 2.0f, 4.0f, 4.0f);
                }
                g.setColour(kText); g.fillRect(X(mid) - 1.0f, (float)r.getY(), 2.0f, (float)r.getHeight());
                g.setColour(kAccent); for (double v : {lo, hi}) g.fillRect(X(v) - 1.0f, (float)r.getY(), 2.0f, (float)r.getHeight());
                if (selTrack >= 0 && selTrack < (int)o.hintResults.size() && o.hintResults[(size_t)selTrack].audible > 0) { //the highlighted track: green inside the balanced zone, red outside it
                    const double v = o.hintResults[(size_t)selTrack].reading[k]; const float px = X(v);
                    g.setColour(juce::Colours::black.withAlpha(0.7f)); g.fillEllipse(px - 7.0f, base - 7.0f, 14.0f, 14.0f);
                    g.setColour(v >= lo && v <= hi ? juce::Colour(0xff3fd16a) : juce::Colour(0xffe5484d)); g.fillEllipse(px - 5.5f, base - 5.5f, 11.0f, 11.0f);
                }
            }
        }
    } dist;
    friend struct Dist;

    juce::TextButton tagButton{"1.  Tag chart songs..."}, compareButton{"2.  Compare the hits"}, tuneButton{"3.  Find better grade settings"}, deepButton{"Deep search"}, shapeButton{"Shape test"}, rulesButton{"Chris's rules"}, viewButton{"3D view"}; ShapeView shape; juce::ComboBox versusBox;
    juce::TextButton fromLibrary{"Set from my library"}, resetButton{"Use the hits' limits"}, exportButton{"Send again..."};
    bool lastWasSelection = false; std::vector<char> sampleMask;
    std::vector<ScoreRow> scoreWork; //the workers write here (never the table's data); the results move to scoreResults when all are done, so the table never reads what a worker is writing
    juce::TextButton gradeExportButton{"4.  Send to meterDARK"}, stockGradeButton{"meterDARK back to Chris's grade"};
    juce::TextButton rescoreButton{"Re-score library"}, selectedButton{"Re-score selected"}, levelTestButton{"Level test"};
    juce::ComboBox percentBox;
    juce::Label status, countLabel, leftOut;
    juce::TextEditor search;
    juce::TableListBox table;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tooltips{this, 600};

    //debounced recompute after a slider moves
    void handlePending() { if (pendingRecompute) {pendingRecompute = false; recompute(); if (mode == 0) sendToMeter(false);} }
public:
    void visibilityChanged() override { if (isVisible()) timerCallback(); }
    //for automated checks: runs a step as its button does
    bool readyForStep() const { return loaded && !loading && !busy() && !liveBusy; }
    void runStep(int n) { if (n == 2) compareHits(); else if (n == 3) autoTune(); else if (n == 5) useFound(); else if (n == 6) {if (std::fabs(score.buildPower - mdark::ScoreParams().buildPower) < 1.0e-9) score.buildPower = 0.5; rescore(false);} else if (n == 7) {advancedOpen = true; buildSettings();} else if (n == 8 || n == 9) {versusBox.setSelectedId(n - 4, juce::dontSendNotification); compareHits();} else if (n == 11) deepSearch(60); else if (n == 13) songTest(false); else if (n == 15) songTest(true); else if (n == 14) {shape.shown = true; table.selectRow(0); resized(); followShape();} else if (n == 12) {report.hide(); table.selectRangeOfRows(0, 5); score.gainPeak = 0.6; score.decayPeak = 0.3; buildSettings(); settingsMoved();} else if (n == 10) {setTargetYears(1961, 1974); versusBox.setSelectedId(6, juce::dontSendNotification); compareHits();} }
    void setTargetYears(int a, int b) { target.from.setText(a > 0 ? juce::String(a) : juce::String(), false); target.to.setText(b > 0 ? juce::String(b) : juce::String(), false); target.use(); }
    juce::Image checkListPicture(const juce::File& charts) {
        auto r = std::make_shared<std::vector<mdark::hits::ChartRow>>(); auto lib = getLibrary(); if (lib == nullptr || mdark::hits::loadCharts(charts, *r).isNotEmpty()) return {};
        CheckList c(r, std::make_shared<mdark::hits::Matches>(mdark::hits::matchCharts(*lib, *r))); return c.createComponentSnapshot(c.getLocalBounds());
    }
};
