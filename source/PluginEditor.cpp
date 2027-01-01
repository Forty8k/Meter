#include "PluginEditor.h"

PluginEditor::PluginEditor (PluginProcessor& p)
: AudioProcessorEditor (&p), processorRef (p)
{
    juce::ignoreUnused (processorRef);
    setResizable(true, true);
    setLookAndFeel(&airwindowsLookAndFeel);
    if (hostTrackColour != juce::Colour()) {
        airwindowsLookAndFeel.setColour(juce::ResizableWindow::backgroundColourId, hostTrackColour);
        airwindowsLookAndFeel.setColour(juce::Slider::thumbColourId, hostTrackColour);
    } else {
        airwindowsLookAndFeel.setColour(juce::ResizableWindow::backgroundColourId, airwindowsLookAndFeel.defaultColour);
        airwindowsLookAndFeel.setColour(juce::Slider::thumbColourId, airwindowsLookAndFeel.defaultColour);
    }
    updateTrackProperties();
    updatePluginSize();
    
    idleTimer = std::make_unique<IdleTimer>(this);
    idleTimer->startTimer(1000/30); //space between UI screen updates. Larger is slower updates to screen
    
    meter.pluginColour = airwindowsLookAndFeel.defaultColour;
    meter.peakTrimDb = lastPeakTrimSeen = processorRef.peakTrimDb;
    meter.slewTrimDb = lastSlewTrimSeen = processorRef.slewTrimDb; //pick up the slew trim saved with the project
    meter.labApplied = stateLabSeen = processorRef.labApplied;
    meter.folded = lastFoldedSeen = processorRef.viewFolded; meter.timeMode = lastTimeSeen = processorRef.viewTime;
    meter.viewMode = lastModeSeen = processorRef.viewMode; meter.look = lastCubeSeen = processorRef.cube; meter.mapFolded = lastMapFoldedSeen = processorRef.mapFolded; meter.overDb = lastOverSeen = processorRef.mapOverDb; meter.trail = lastTrailSeen = processorRef.mapTrail; meter.zoomSaved = lastZoomSeen = processorRef.zoomed; meter.lens = meter.zoomGoal(); meter.transport = processorRef.transport; meter.onTransport = [this](int mode) { processorRef.transport = mode; };
    meter.holdText = lastHoldSeen = processorRef.mapHold; meter.readHolds(); meter.onHoldName = [this](int i) { nameHold(i); }; meter.onHoldMenu = [this](int i) { holdMenu(i); }; meter.onHoldClear = [this] { clearHolds(); };
    meter.hitMode = lastHitModeSeen = processorRef.hitMode; meter.hitFrom = lastHitFromSeen = processorRef.hitFrom; meter.hitTo = lastHitToSeen = processorRef.hitTo; meter.hitGenreName = lastHitGenreSeen = processorRef.hitGenre; restoresSeen = processorRef.restores.load();
    meter.names.reloadIfChanged(); meter.onName = [this](int i) { nameSection(i); }; meter.onYears = [this] { chooseYears(); }; meter.onGenre = [this] { chooseGenre(); }; for (int i = 0; i < kTuneCount; ++i) {meter.tune[i] = processorRef.hintTune[i]; meter.tuneUser[i] = processorRef.userTune[i];}
    hitFile.reloadIfChanged(); applyHitTarget(true);
    for (int i = 0; i < kTuneCount; ++i) processorRef.hintTune[i] = lastTuneSeen[i] = meter.tune[i];
    meter.onSaveDefault = [this]() {
        processorRef.saveUserDefaults(meter.tune, meter.peakTrimDb, meter.slewTrimDb, meter.folded, meter.timeMode, meter.viewMode, meter.mapFolded, meter.overDb, meter.trail, meter.zoomSaved);
        for (int i = 0; i < kTuneCount; ++i) meter.tuneUser[i] = processorRef.userTune[i];
    };
    meter.setOpaque(true);
    meter.resetArrays();
    meter.addMouseListener(this, false);
    meter.chrisVersion = kChrisVersion; //which of Chris's looks meterDARK's own drawing follows (0.5.7: very bright detail turns the slew line yellow)
    addAndMakeVisible(meter);
    meter.outputR = 10.0;
    meter.outputG = 10.0;
    meter.outputB = 10.0;
    resetChris();
    meter.onReset = [this] { resetChris(); };
    setSize (airwindowsLookAndFeel.userWidth, airwindowsLookAndFeel.userHeight);
    // Make sure that before the constructor has finished, you've set the editor's size to whatever you need it to be.
}

PluginEditor::~PluginEditor(){
    setLookAndFeel(nullptr); //we do need to set the look and feel to null pointer
}

void PluginEditor::paint (juce::Graphics& g)
{
    if (airwindowsLookAndFeel.alfInterpolation == 0) g.setImageResamplingQuality(g.lowResamplingQuality);
    if (airwindowsLookAndFeel.alfInterpolation == 1) g.setImageResamplingQuality(g.mediumResamplingQuality);
    if (airwindowsLookAndFeel.alfInterpolation == 2) g.setImageResamplingQuality(g.highResamplingQuality); //copy this section to other stretched-bitmap meters
    if (airwindowsLookAndFeel.blurImage == juce::Image()) { // == means image is BLANK so we do a color
        g.fillAll (airwindowsLookAndFeel.defaultColour);
        if (hostTrackColour != juce::Colour()) {
            g.setFillType(juce::FillType(hostTrackColour)); g.setOpacity(airwindowsLookAndFeel.applyTrackColour);
        }
        airwindowsLookAndFeel.setColour(juce::ResizableWindow::backgroundColourId, airwindowsLookAndFeel.defaultColour.interpolatedWith (hostTrackColour, airwindowsLookAndFeel.applyTrackColour));
        airwindowsLookAndFeel.setColour(juce::Slider::thumbColourId, airwindowsLookAndFeel.defaultColour.interpolatedWith (hostTrackColour, airwindowsLookAndFeel.applyTrackColour));
        airwindowsLookAndFeel.setColour(juce::TextButton::buttonColourId, airwindowsLookAndFeel.defaultColour.interpolatedWith (hostTrackColour, airwindowsLookAndFeel.applyTrackColour));
        airwindowsLookAndFeel.setColour(juce::TextButton::buttonOnColourId, airwindowsLookAndFeel.defaultColour.interpolatedWith (hostTrackColour, airwindowsLookAndFeel.applyTrackColour));
        meter.pluginColour = airwindowsLookAndFeel.defaultColour.interpolatedWith (hostTrackColour, airwindowsLookAndFeel.applyTrackColour);
        if (airwindowsLookAndFeel.useToneColor) {
            g.fillAll (meter.backdropColour);
            airwindowsLookAndFeel.setColour(juce::ResizableWindow::backgroundColourId, meter.backdropColour);
            airwindowsLookAndFeel.setColour(juce::Slider::thumbColourId, meter.backdropColour);
            airwindowsLookAndFeel.setColour(juce::TextButton::buttonColourId, meter.backdropColour.interpolatedWith (hostTrackColour, airwindowsLookAndFeel.applyTrackColour));
            airwindowsLookAndFeel.setColour(juce::TextButton::buttonOnColourId, meter.backdropColour.interpolatedWith (hostTrackColour, airwindowsLookAndFeel.applyTrackColour));
        } else {
            g.fillAll (airwindowsLookAndFeel.defaultColour);
        }
    } else { //we have an image that might be named and actual size, or might be the overall tiled texture you can use
        if (airwindowsLookAndFeel.usingNamedImage) {
            g.drawImageWithin(airwindowsLookAndFeel.backgroundImage, 0, 0, getLocalBounds().getWidth(), getLocalBounds().getHeight(), 0);
        } else {
            g.setTiledImageFill(airwindowsLookAndFeel.backgroundImage, 0, 0, 1.0f); g.fillAll();
        }
        
        if (hostTrackColour != juce::Colour()) {
            g.setFillType(juce::FillType(hostTrackColour)); g.setOpacity(airwindowsLookAndFeel.applyTrackColour); g.fillAll();
        }
        airwindowsLookAndFeel.defaultColour = juce::Colour::fromRGBA(airwindowsLookAndFeel.blurImage.getPixelAt(1,1).getRed(),airwindowsLookAndFeel.blurImage.getPixelAt(1,1).getGreen(),airwindowsLookAndFeel.blurImage.getPixelAt(1,1).getBlue(),1.0);
        airwindowsLookAndFeel.setColour(juce::ResizableWindow::backgroundColourId, airwindowsLookAndFeel.defaultColour);
        airwindowsLookAndFeel.setColour(juce::Slider::thumbColourId, airwindowsLookAndFeel.defaultColour);
        airwindowsLookAndFeel.setColour(juce::TextButton::buttonColourId, airwindowsLookAndFeel.defaultColour);
        airwindowsLookAndFeel.setColour(juce::TextButton::buttonOnColourId, airwindowsLookAndFeel.defaultColour);
        meter.pluginColour = airwindowsLookAndFeel.defaultColour;
    } //find the color of the background tile or image, if there is one. Please use low-contrast stuff, but I'm not your mom :)
    
    
    if (airwindowsLookAndFeel.newFont == juce::String()) airwindowsLookAndFeel.newFont = "Jost";
    float whiteLevel = (findColour(juce::ResizableWindow::backgroundColourId).getLightness()+0.37f)*0.618f; //apply about half of this
    float blackLevel = 1.0f-whiteLevel;
    whiteLevel *= whiteLevel;
    blackLevel *= blackLevel;
    
    auto area = getLocalBounds(); // this is a huge huge routine, but not all of it runs at all times!
    auto linewidth = (int)fmin(area.getHeight(),area.getWidth());
    linewidth = (int)cbrt(linewidth/2)-1;
    area.reduce((int)(linewidth*1.618f), (int)(linewidth*1.618f));
    g.setColour(juce::Colours::white); g.setOpacity(whiteLevel);
    g.fillRect(0, 0, getLocalBounds().getWidth()-linewidth, linewidth);
    g.fillRect(0, linewidth, linewidth, getLocalBounds().getHeight()-(linewidth*2));
    g.setColour(juce::Colours::black); g.setOpacity(blackLevel);
    g.fillRect(linewidth, getLocalBounds().getHeight()-linewidth, getLocalBounds().getWidth(), linewidth);
    g.fillRect(getLocalBounds().getWidth()-linewidth, linewidth, linewidth, getLocalBounds().getHeight()-linewidth);
    
    g.setColour (juce::Colours::black);
    g.setOpacity(0.384f); g.drawRect(2, 2, getLocalBounds().getWidth()-4, getLocalBounds().getHeight()-4);
    g.setOpacity(0.618f); g.drawRect(1, 1, getLocalBounds().getWidth()-2, getLocalBounds().getHeight()-2);
    g.setOpacity(1.000f); g.drawRect(0, 0, getLocalBounds().getWidth(), getLocalBounds().getHeight());
    //draw global bevel effect, either from the color or from the color of the blurred texture, and a black border
}

void PluginEditor::resized()
{
    auto area = getLocalBounds();
    airwindowsLookAndFeel.userWidth = area.getWidth();
    airwindowsLookAndFeel.userHeight = area.getHeight();
    if (ownWindow == nullptr || !(ownWindow->isFullScreen() || ownWindow->isMinimised())) { //maximised: the size to come back to (and to open with next time) stays the one from before
        processorRef.pluginWidth = area.getWidth();
        processorRef.pluginHeight = area.getHeight();
    }
    auto linewidth = area.getWidth();
    if (area.getHeight() > linewidth) linewidth = area.getHeight();
    linewidth = (int)cbrt(linewidth/2)-1;
    area.reduce((int)(linewidth*1.618f), (int)(linewidth*1.618f));
    meter.displayWidth = (int)area.getWidth();
    meter.displayHeight = (int)area.getHeight(); //meter-only display
    meter.setBounds(area);
    //(Chris's meter underneath does not follow: see resetChris)
}

//The standalone app: JUCE's window for it has no maximise button, so it is switched on here (and with it: double-click the title bar). In a DAW the window is the DAW's.
void PluginEditor::parentHierarchyChanged()
{
    AudioProcessorEditor::parentHierarchyChanged();
    if (processorRef.wrapperType != juce::AudioProcessor::wrapperType_Standalone) return;
    auto* w = findParentComponentOfClass<juce::DocumentWindow>();
    if (w == nullptr || w == ownWindow) return;
    ownWindow = w;
    //not at once: this runs while the window is still being built, and changing its title bar then leaves the window tiny
    juce::MessageManager::callAsync([safe = ownWindow] { if (safe != nullptr) safe->setTitleBarButtonsRequired(juce::DocumentWindow::allButtons, false); });
}

void PluginEditor::sliderValueChanged(juce::Slider *s) {}                           //there are no sliders
void PluginEditor::sliderDragStarted(juce::Slider *s) {sliderDragInternal(s, true);}      //on this plugin
void PluginEditor::sliderDragEnded(juce::Slider *s) {sliderDragInternal(s, false);} //so this section does
void PluginEditor::sliderDragInternal(juce::Slider *s, bool bv) {if (bv) sliderValueChanged(s);} //nothing

void PluginEditor::updateTrackProperties() {hostTrackColour=processorRef.trackProperties.colour; hostTrackName=processorRef.trackProperties.name; repaint();}


void PluginEditor::updatePluginSize() {
    airwindowsLookAndFeel.userWidth = processorRef.pluginWidth;
    airwindowsLookAndFeel.userHeight = processorRef.pluginHeight;
    if (airwindowsLookAndFeel.userWidth < 8 || airwindowsLookAndFeel.userWidth > 16386) airwindowsLookAndFeel.userWidth = 1280;
    if (airwindowsLookAndFeel.userHeight < 8 || airwindowsLookAndFeel.userHeight > 16386) airwindowsLookAndFeel.userHeight = 720;
    repaint();
}

//Chris's meter, as his plugin starts it
void PluginEditor::resetChris()
{
    //His scoring always runs at his default window size (the meter area is 1058 x 698), as in the Analyser: his code goes over the history that fits on screen,
    //and from Meter 0.6.6 that history is part of the grade, so at your window's size the number would change with the width of the window.
    chrisMeter.w = chrisMeter.displayWidth = 1058; chrisMeter.h = chrisMeter.displayHeight = 698;
    chrisMeter.pluginColour = airwindowsLookAndFeel.defaultColour;
    chrisMeter.resetArrays();
    chrisMeter.outputR = 10.0; chrisMeter.outputG = 10.0; chrisMeter.outputB = 10.0;
    chrisTunedMeter.w = chrisTunedMeter.displayWidth = 1058; chrisTunedMeter.h = chrisTunedMeter.displayHeight = 698;
    chrisTunedMeter.pluginColour = airwindowsLookAndFeel.defaultColour;
    chrisTunedMeter.resetArrays();
    for (auto& b : chrisTunedMeter.mdHitPrev) b = false;
    for (auto& b : chrisTunedMeter.mdHitNow) b = false;
    chrisTunedMeter.outputR = 10.0; chrisTunedMeter.outputG = 10.0; chrisTunedMeter.outputB = 10.0;
    levelMatch.reset(); window.clear(); hitLive.reset(); //the level matching and the hit target start again too
}

//Everything Chris's meter worked out goes to the display: the grades, the scores behind the tone colour, the tone colour itself
template <typename M> void PluginEditor::takeScores(const M& c)
{
    meter.outputR = c.outputR; meter.outputG = c.outputG; meter.outputB = c.outputB;
    meter.outputVol = c.outputVol; meter.outputMin = c.outputMin; meter.outputMax = c.outputMax; meter.gradientMin = c.gradientMin;
    meter.storeR = c.storeR; meter.storeG = c.storeG; meter.storeB = c.storeB; meter.cyanFix = c.cyanFix;
    meter.backdropColour = c.backdropColour;
    meter.cumulativePlus = c.cumulativePlus; meter.durationPlus = c.durationPlus;
    meter.bonusScore = c.bonusScore;
    if constexpr (requires { c.numberScore; }) { //Meter 0.6.4 on: the grade is one number, and instead of letters each meter shows "+" (furthest behind) or "-" (furthest ahead)
        meter.numberScore = c.numberScore; meter.bonusScore = c.bonusScore.trim(); meter.totalPackage = juce::String();
        auto mark = [](double v, double a, double b) { return juce::String(v < a && v < b ? "+" : v > a && v > b ? "-" : ""); };
        meter.authority = mark(c.storeG, c.storeR, c.storeB); meter.power = mark(c.storeB, c.storeR, c.storeG); meter.detail = mark(c.storeR, c.storeG, c.storeB);
        if (c.dataPosition > 0) { //(his scoring skips the window where the display wraps round)
            meter.backK[meter.dataPosition] = c.backK[c.dataPosition-1]; meter.backP[meter.dataPosition] = c.backP[c.dataPosition-1];
            meter.wideFlash = c.wideFlash;
            meter.scoreBar[0] = c.bassBar; meter.scoreBar[1] = c.peakBar; meter.scoreBar[2] = c.slewBar; //his paint has already turned these into heights, 0-199
            meter.scoreBarWidth[0] = c.bassBarWidth; meter.scoreBarWidth[1] = c.peakBarWidth; meter.scoreBarWidth[2] = c.slewBarWidth;
        } else meter.backK[meter.dataPosition] = 0.0f; //(and not whatever was drawn here a screen ago)
    } else { //up to 0.6.3: number and letters
        meter.totalPackage = c.totalPackage; meter.authority = c.authority; meter.power = c.power; meter.detail = c.detail;
    }
    if constexpr (requires { c.barBins; }) { //Meter 0.6.6 on: where the score trace has been landing on the top bar (an even spread improves the grade)
        for (int k = 0; k < 20; ++k) meter.traceRow[k] = c.highestDotWeight > 0.0f ? c.barBins[(size_t)k]/c.highestDotWeight : 0.0f;
        meter.traceSpread = c.highestDotWeight > 0.0f ? c.totalDotWeight/c.highestDotWeight : 0.0f;
    }
    if constexpr (requires { c.scoreNub; }) meter.scoreNub = c.scoreNub; //Meter 0.5.9 on: how far into the score zone (0-1), drawn as a dot on the moving line
    if constexpr (requires { c.cumulativeUp; }) { //Meter 0.6.0 on: how steadily the score builds (the "+" and the nub's size and brightness), and the nub's pulse
        meter.cumulativeUp = c.cumulativeUp; meter.durationUp = c.durationUp; meter.indicateUp = c.indicateUp; meter.animateUp = c.animateUp;
    }
}

//THE HIT TARGET: made from the hits of the chosen years and genre. The swing bars' factory limits come from the same hits, so every bar you have not set yourself follows (hintLAB's settings win while they are in use).
void PluginEditor::applyHitTarget(bool restored)
{
    hitTarget = hitFile.target(meter.hitFrom, meter.hitTo, meter.hitGenreName); meter.hitCount = hitFile.fromFile ? hitFile.count(meter.hitFrom, meter.hitTo, meter.hitGenreName) : 0;
    float f[kTuneCount]; for (int i = 0; i < kTuneCount; ++i) f[i] = AirwindowsMeter::tuneDefault[i]; for (int k = 0; k < 3; ++k) hitlimits::apply(hitTarget, k, f);
    const int follow = meter.lab.fromFile ? 0 : restored ? processorRef.hitBars : hitlimits::followed(meter.tune, meter.factory);
    for (int k = 0; k < 3; ++k) if (follow & (1 << k)) for (int i : hitlimits::bar[k]) meter.tune[i] = f[i];
    for (int k = 0; k < 3; ++k) if (processorRef.userHitBars & (1 << k)) for (int i : hitlimits::bar[k]) meter.tuneUser[i] = f[i]; //(what a double-click goes back to)
    for (int i = 0; i < kTuneCount; ++i) meter.factory[i] = f[i];
    if (!hitTarget.overs) { //(hits from an Analyser that did not measure their highs yet: the ones meterDARK comes with)
        const auto z = hithighs::zone(meter.hitFrom, meter.hitTo, meter.hitGenreName.toStdString()); hitTarget.reach = z.reach; hitTarget.overLow = z.low; hitTarget.overHigh = juce::jmax((double)z.high, mdhit::kOverLeast); hitTarget.overs = z.hits > 0;
    }
    meter.highs = {(float)hitTarget.reach, (float)hitTarget.overLow, (float)hitTarget.overHigh, hitTarget.overs ? juce::jmax(1, hitTarget.hits) : 0}; //the line on the slew map, its limit and the grade all come from the same hits
    meter.zones = hitzones::zones(meter.hitFrom, meter.hitTo, meter.hitGenreName.toStdString()); meter.measureHighs();
    gradeHits(); meter.repaint();
}

void PluginEditor::gradeHits() {const auto r = hitLive.get(); meter.hitGrade = mdhit::grade(hitTarget, r); meter.hitSeconds = r.ok ? r.seconds : 0.0;}

static void typeInto(juce::AlertWindow* w, const juce::String& box);

void PluginEditor::chooseYears()
{
    juce::PopupMenu m; auto item = [&](int id, const juce::String& t, int from, int to) {const int n = hitFile.count(from, to, meter.hitGenreName); m.addItem(id, t + (hitFile.fromFile ? "   (" + juce::String(n) + (n == 1 ? " hit)" : " hits)") : juce::String()), true, meter.hitFrom == from && meter.hitTo == to);};
    m.addSectionHeader(meter.hitGenreName.isEmpty() ? juce::String("Aim for the hits of") : "Aim for the " + meter.genreText() + " hits of"); item(1, "All years", 0, 0);
    if (hitFile.fromFile) {
        for (int d = 1950; d <= 2020; d += 10) if (hitFile.count(d, d + 9, meter.hitGenreName) >= 15) item(d, "The " + juce::String(d) + "s", d, d + 9);
        m.addSeparator(); m.addItem(2, "Choose the years...");
    } else {m.addSeparator(); m.addItem(3, "(To choose years, open gradeLAB in the Analyser once: it sends your hits here)", false);}
    juce::Component::SafePointer<PluginEditor> sp(this); auto set = [sp](int from, int to) {if (sp == nullptr) return; sp->meter.hitFrom = from; sp->meter.hitTo = to; sp->applyHitTarget(false);};
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&meter).withMousePosition(), [sp, set](int id) {
        if (sp == nullptr || id == 0) return;
        if (id == 1) set(0, 0); else if (id >= 1950) set(id, id + 9);
        else if (id == 2) {
            auto* w = new juce::AlertWindow("Hit target", "Aim for the hits of these years. Leave one empty to keep it open.", juce::MessageBoxIconType::NoIcon, sp);
            w->addTextEditor("from", sp->meter.hitFrom > 0 ? juce::String(sp->meter.hitFrom) : juce::String(), "First year:"); w->addTextEditor("to", sp->meter.hitTo > 0 ? juce::String(sp->meter.hitTo) : juce::String(), "Last year:");
            for (const char* k : {"from", "to"}) w->getTextEditor(k)->setInputRestrictions(4, "0123456789");
            w->addButton("Use", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            w->enterModalState(true, juce::ModalCallbackFunction::create([w, set](int r) {
                if (r != 1) return; int y[2] = {w->getTextEditorContents("from").getIntValue(), w->getTextEditorContents("to").getIntValue()};
                for (int& v : y) {if (v > 0 && v < 100) v += v < 30 ? 2000 : 1900; if (v < 1900 || v > 2100) v = 0;} //"87" is 1987
                if (y[0] > 0 && y[1] > 0 && y[0] > y[1]) std::swap(y[0], y[1]); set(y[0], y[1]);
            }), true); typeInto(w, "from");
        }
    });
}

void PluginEditor::chooseGenre()
{
    juce::PopupMenu m; m.addSectionHeader("Aim for the hits in"); const juce::String was = meter.hitGenreName; juce::StringArray names{juce::String()};
    auto item = [&](const juce::String& name, const juce::String& shown) {const int n = hitFile.count(meter.hitFrom, meter.hitTo, name); m.addItem(names.size(), shown + (hitFile.fromFile ? "   (" + juce::String(n) + (n == 1 ? " hit)" : " hits)") : juce::String()), n > 2 || name.isEmpty(), was == name);};
    item({}, "All genres");
    if (hitFile.fromFile) for (auto& g : mdhit::genresOf(hitFile.songs)) {names.add(juce::String::fromUTF8(g.first.c_str())); const auto n = names[names.size() - 1]; item(n, n == "funk / soul" ? juce::String("Soul / funk") : n.substring(0, 1).toUpperCase() + n.substring(1));}
    else {m.addSeparator(); m.addItem(1000, "(To choose a genre, open gradeLAB in the Analyser once: it sends your hits here)", false);}
    juce::Component::SafePointer<PluginEditor> sp(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&meter).withMousePosition(), [sp, names](int id) {if (sp == nullptr || id < 1 || id > names.size()) return; sp->meter.hitGenreName = names[id - 1]; sp->applyHitTarget(false);});
}

//(a box that opens from a menu does not get the keyboard by itself)
static void typeInto(juce::AlertWindow* w, const juce::String& box) {juce::Component::SafePointer<juce::AlertWindow> sp(w); juce::Timer::callAfterDelay(60, [sp, box] {if (sp != nullptr) if (auto* t = sp->getTextEditor(box)) {t->grabKeyboardFocus(); t->selectAll();}});}

//THE HOLDS: a name to pick or type, and the right button's menu
static const char* const holdNames[2][11] = {{"drums", "kick", "snare", "bass", "vocals", "backing vocals", "guitar", "acoustic guitar", "keys", "synth", "strings"}, {"intro", "verse", "pre-chorus", "chorus", "bridge", "breakdown", "drop", "solo", "outro", "full mix", "reference"}};

static void addHoldNames(juce::PopupMenu& m)
{
    for (int c = 0; c < 2; ++c) {if (c > 0) m.addColumnBreak(); m.addSectionHeader(c == 0 ? "Parts" : "Sections"); for (int i = 0; i < 11; ++i) m.addItem(100 + c*20 + i, holdNames[c][i]); if (c == 0) m.addItem(99, "Type a name...");}
}

void PluginEditor::pickedHoldName(int slot, int id)
{
    auto put = [slot](PluginEditor* e, const juce::String& name) {auto& h = e->meter.holds[(size_t)slot]; if (!h.used() || name.isEmpty()) return; h.name = name.substring(0, AirwindowsMeter::holdNameMost); e->meter.writeHolds(); e->meter.repaint();};
    if (id >= 100 && id < 140 && (id - 100)%20 < 11) put(this, holdNames[(id - 100)/20][(id - 100)%20]);
    if (id != 99) return;
    juce::Component::SafePointer<PluginEditor> sp(this); auto* w = new juce::AlertWindow("Name this hold", {}, juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", meter.holds[(size_t)slot].name); if (auto* t = w->getTextEditor("name")) {t->setInputRestrictions(AirwindowsMeter::holdNameMost); t->selectAll();}
    w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([w, sp, put](int r) {if (r == 1 && sp != nullptr) put(sp, w->getTextEditorContents("name").trim());}), true); typeInto(w, "name");
}

//A SECTION'S NAME, from a double-click on it
void PluginEditor::nameSection(int which)
{
    juce::Component::SafePointer<PluginEditor> sp(this); const juce::String usual = SectionNames::usual[which]; auto* w = new juce::AlertWindow("Name this section", "In every meterDARK on this computer. Leave it empty to go back to \"" + usual + "\".", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", meter.names[which]); if (auto* t = w->getTextEditor("name")) {t->setInputRestrictions(SectionNames::most); t->selectAll();}
    w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([w, sp, which](int r) {if (r == 1 && sp != nullptr) {sp->meter.names.set(which, w->getTextEditorContents("name")); sp->meter.repaint();}}), true); typeInto(w, "name");
}

void PluginEditor::nameHold(int slot)
{
    juce::PopupMenu m; addHoldNames(m); juce::Component::SafePointer<PluginEditor> sp(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&meter).withMousePosition(), [sp, slot](int id) {if (sp != nullptr) sp->pickedHoldName(slot, id);});
}

void PluginEditor::holdMenu(int slot)
{
    juce::PopupMenu m, names; addHoldNames(names); m.addSectionHeader(meter.holds[(size_t)slot].name); m.addSubMenu("Rename", names); m.addItem(1, meter.parked() ? "Hold again (the part in the focus window)" : "Hold again (everything since the last hold or double-click)", meter.canHold()); m.addSeparator(); m.addItem(2, "Clear");
    juce::Component::SafePointer<PluginEditor> sp(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&meter).withMousePosition(), [sp, slot](int id) {
        if (sp == nullptr) return;
        if (id == 1) sp->meter.takeHold(slot); else if (id == 2) sp->meter.clearHold(slot); else sp->pickedHoldName(slot, id);
        sp->meter.repaint();
    });
}

void PluginEditor::clearHolds()
{
    const int n = meter.holdCount(); juce::PopupMenu m; m.addItem(1, n == 1 ? juce::String("Clear the hold and its name") : "Clear all " + juce::String(n) + " holds and their names"); juce::Component::SafePointer<PluginEditor> sp(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&meter).withMousePosition(), [sp](int id) {if (sp == nullptr || id != 1) return; for (int i = 0; i < AirwindowsMeter::holdMost; ++i) sp->meter.clearHold(i); sp->meter.repaint();});
}

void PluginEditor::applyGradeLab()
{
    decltype(chrisTunedMeter.mdP) p; //the original values
    const bool sameVersion = gradeLab.version == juce::String(chris::kId);
    bool differs = false;
    if (gradeLab.fromFile && sameVersion && !meter.gradeLabDisabled) {
        std::map<juce::String, double*> field = {{"decayPeak", &p.decayPeak}, {"decaySlew", &p.decaySlew}, {"decayBass", &p.decayBass}, {"binCap", &p.binCap}, {"curvePS", &p.curvePS},
            {"curveBass", &p.curveBass}, {"gradeExp", &p.gradeExp}, {"gradeRise", &p.gradeRise}, {"balanceExp", &p.balanceExp}, {"letterExp", &p.letterExp}, {"clipLevel", &p.clipLevel},
            {"clipDecay", &p.clipDecay}, {"clipDecayBoth", &p.clipDecayBoth}, {"clipWeight", &p.clipWeight}, {"blackLine", &p.blackLine}, {"toneDecay", &p.toneDecay},
            {"gainPeak", &p.gainPeak}, {"gainSlew", &p.gainSlew}, {"gainBass", &p.gainBass}, {"matchPower", &p.matchPower}, {"buildPower", &p.buildPower}, {"spreadPower", &p.spreadPower}, {"numSize", &p.numSize}, {"numPower", &p.numPower}};
        for (const char* k : chrisTuned::kGradeLabKeys) { //only the constants this version's code has
            auto v = gradeLab.values.find(k); auto f = field.find(k);
            if (v == gradeLab.values.end() || f == field.end() || !std::isfinite(v->second)) continue;
            if (std::abs(v->second - *f->second) > 1.0e-12) differs = true;
            *f->second = v->second;
        }
    }
    chrisTunedMeter.mdP = p;
    gradeLabActive = differs;
    meter.gradeLabState = !gradeLab.fromFile ? 0 : (!sameVersion ? 3 : (meter.gradeLabDisabled ? 2 : (differs ? 1 : 0)));
    gradeLabDisabledSeen = meter.gradeLabDisabled;
    meter.repaint();
}

void PluginEditor::idle()
{
    if (++meter.labCheckCounter >= 15) {meter.labCheckCounter = 0; const auto had = meter.labApplied; meter.takeLabTuning(); if (meter.labApplied != had) meter.repaint();} //twice a second, playing or not
    if (++gradeLabCounter >= 30 || meter.gradeLabDisabled != gradeLabDisabledSeen) { //about once a second: gradeLAB settings exported from the Analyser take effect live
        const bool clicked = meter.gradeLabDisabled != gradeLabDisabledSeen;
        gradeLabCounter = 0; if (meter.names.reloadIfChanged()) meter.repaint(); //(renamed in another open meterDARK)
        if (gradeLab.reloadIfChanged() || clicked) applyGradeLab();
        if (hitFile.reloadIfChanged()) applyHitTarget(false); //the Analyser sent new hits
    }
    //MESSAGES FROM CHRIS'S AUDIO LOOP. Each goes to his own meter exactly as his editor handles it, and its values to our display.
    //At the end of each window his meter runs its scoring once (its paint, with drawing switched off): once per window, never per
    //screen redraw, so the grades do not depend on how often the screen is redrawn or how fast the host plays.
    chris::PluginProcessor::AudioToUIMessage msg;
    bool repaintTS{false}; //we don't redraw interface just for getting data into the GUI section
    //At most a few windows per screen tick (real time needs one or two): if the host renders faster than real time, the rest wait in
    //the queue (and, as in Chris's plugin, windows beyond its size are skipped), so the screen and the host never stall.
    int windowsThisTick = 0;
    auto nameOf = [](const chris::PluginProcessor::AudioToUIMessage& m) {return std::string((int)m.what >= 0 && (int)m.what < chris::kNumWhats ? chris::kWhatNames[(int)m.what] : "");};
    while (windowsThisTick < 6 && processorRef.chrisAudio.audioToUI.pop(msg)) {
        const juce::String what(nameOf(msg));
        if (what == "INCREMENT") {
            //LEVEL: the finished window is scaled as a whole, then goes to his scoring (see LevelMatch.h). The display keeps the real values, plus the gain for the dot colours.
            double peak = 0.0;
            for (auto& m : window) if (nameOf(m).rfind("PEAK", 0) == 0) peak = std::max(peak, (double)m.newValue*(double)m.newValue); //(sent square-rooted)
            const double gain = levelMatch.next(peak);
            window.push_back(msg);
            {   //the time scale: this window's number is the newest finished one, less the ones still waiting behind it
                const auto waiting = (juce::int64)processorRef.chrisAudio.audioToUI.af.getNumReady()/(juce::int64)window.size(), number = processorRef.windowsDone.load(std::memory_order_acquire) - 1 - waiting;
                const auto& s = processorRef.stamps[(size_t)(juce::jmax((juce::int64)0, number) % (juce::int64)processorRef.stamps.size())];
                meter.pushTime(s.bar.load(std::memory_order_relaxed), s.sec.load(std::memory_order_relaxed));
            }
            for (auto m : window) {
                if (gain != 1.0) m.newValue = (float)((double)m.newValue*mddsp::LevelMatch::factor(nameOf(m), gain));
                bool chrisRepaint = false;
                chris::dispatch(chrisMeter, m, chrisRepaint);
                chrisTuned::dispatch(chrisTunedMeter, m, chrisRepaint); //the tuned copy always runs alongside, so ticking "grade" mid-track has the whole history
            }
            window.clear();
            meter.pushLevelGain((float)gain);
            const auto now = meter.dataPosition; hitLive.window(meter.dataPL[now], meter.dataPR[now], meter.dataSL[now], meter.dataSR[now], meter.dataZL[now], meter.dataZR[now], meter.dataBRL[now], meter.dataBRR[now]); //(the real values, as the Analyser stores them)
            chrisMeter.paint(noDraw); //his scoring for this window
            if constexpr (requires { chrisMeter.blackLine; chrisMeter.cumulativeUp; }) if (chrisMeter.dataPosition > 0) //the hit target's movement: his black line and build, always from his own untouched meter
                hitLive.scored(chrisMeter.blackLine, chrisMeter.cumulativeUp/chrisMeter.durationUp);
            gradeHits();
            const bool gradeTick = meter.tune[12] > 0.5f;
            chrisTunedMeter.mdDecay = gradeTick ? meter.tune[6] : 0.0f; chrisTunedMeter.mdGate = gradeTick ? meter.tune[7] : 0.0f; //the Detail settings only reach the grade when "grade" is ticked
            chrisTunedMeter.paint(noDraw);
            //"grade" ticked and a Detail setting above 0: the grade and tone colours come from the tuned copy. Otherwise they are exactly Chris's.
            meter.gradeTuned = (gradeTick && (meter.tune[6] > 0.0f || meter.tune[7] > 0.0f)) || gradeLabActive; //or gradeLAB's constants are in use
            if (meter.gradeTuned) takeScores(chrisTunedMeter); else takeScores(chrisMeter);
            meter.pushIncrement(); repaintTS = true;
            ++windowsThisTick;
            continue;
        }
        window.push_back(msg); //held until the window is finished
        const float v = msg.newValue; //meterDARK's display shows the REAL level
        if (what == "PEAK_LEFT") meter.pushPeakL(v); else if (what == "PEAK_RIGHT") meter.pushPeakR(v);
        else if (what == "SLEW_LEFT") meter.pushSlewL(v); else if (what == "SLEW_RIGHT") meter.pushSlewR(v);
        else if (what == "ZERO_LEFT") meter.pushZeroL(v); else if (what == "ZERO_RIGHT") meter.pushZeroR(v);
        else if (what == "BEAM_LEFT" || what == "BSLW_LEFT") meter.pushBeamL(v); else if (what == "BEAM_RIGHT" || what == "BSLW_RIGHT") meter.pushBeamR(v);
        else if (what == "DEPT_LEFT" || what == "DSLW_LEFT") meter.pushDeptL(v); else if (what == "DEPT_RIGHT" || what == "DSLW_RIGHT") meter.pushDeptR(v);
        else meter.pushExtra(what, v); //newer lines (0.5.6: the zero cross and RMS lines)
    }
    if (const int mode = processorRef.transport; mode != meter.transport) {meter.transport = mode; meter.repaint();} if (const bool on = processorRef.running; on != meter.running) {meter.running = on; meter.repaint();} //(the processor settles whether it measures, see shouldRun)
    if (meter.peakTrimDb != lastPeakTrimSeen) {
        processorRef.peakTrimDb = lastPeakTrimSeen = meter.peakTrimDb;
    } else if (processorRef.peakTrimDb != lastPeakTrimSeen) {
        meter.peakTrimDb = lastPeakTrimSeen = processorRef.peakTrimDb;
        meter.repaint();
    }
    if (meter.slewTrimDb != lastSlewTrimSeen) {
        processorRef.slewTrimDb = lastSlewTrimSeen = meter.slewTrimDb; //the user dragged the slew trim
    } else if (processorRef.slewTrimDb != lastSlewTrimSeen) {
        meter.slewTrimDb = lastSlewTrimSeen = processorRef.slewTrimDb; //a project or preset loaded a different one
        meter.repaint();
    }
    if (stateLabSeen != processorRef.labApplied) meter.labApplied = stateLabSeen = processorRef.labApplied; //(the host restored a project)
    else if (meter.labApplied != stateLabSeen) processorRef.labApplied = stateLabSeen = meter.labApplied;
    auto keepView = [this](auto& shown, auto& saved, auto& seen) {if (shown != seen) {saved = seen = shown; return false;} if (saved == seen) return false; shown = seen = saved; meter.repaint(); return true;}; //true = a project was loaded
    keepView(meter.folded, processorRef.viewFolded, lastFoldedSeen); keepView(meter.timeMode, processorRef.viewTime, lastTimeSeen);
    keepView(meter.viewMode, processorRef.viewMode, lastModeSeen); keepView(meter.look, processorRef.cube, lastCubeSeen); keepView(meter.mapFolded, processorRef.mapFolded, lastMapFoldedSeen); keepView(meter.overDb, processorRef.mapOverDb, lastOverSeen); keepView(meter.trail, processorRef.mapTrail, lastTrailSeen); if (keepView(meter.zoomSaved, processorRef.zoomed, lastZoomSeen)) meter.move();
    if (keepView(meter.holdText, processorRef.mapHold, lastHoldSeen)) meter.readHolds();
    {
        const int restores = processorRef.restores.load(); const bool restored = restores != restoresSeen; restoresSeen = restores;
        keepView(meter.hitFrom, processorRef.hitFrom, lastHitFromSeen); keepView(meter.hitTo, processorRef.hitTo, lastHitToSeen); keepView(meter.hitGenreName, processorRef.hitGenre, lastHitGenreSeen); if (keepView(meter.hitMode, processorRef.hitMode, lastHitModeSeen)) meter.trendCount = 0;
        if (restored) { //the host loaded a project: its settings first, then the limits of the bars that follow the hits
            for (int i = 0; i < kTuneCount; ++i) meter.tune[i] = processorRef.hintTune[i];
            applyHitTarget(true); for (int i = 0; i < kTuneCount; ++i) processorRef.hintTune[i] = lastTuneSeen[i] = meter.tune[i];
        }
    }
    for (int i = 0; i < kTuneCount; ++i) { //hint tuning: same two-way sync as the trims
        if (meter.tune[i] != lastTuneSeen[i]) processorRef.hintTune[i] = lastTuneSeen[i] = meter.tune[i];
        else if (processorRef.hintTune[i] != lastTuneSeen[i]) {meter.tune[i] = lastTuneSeen[i] = processorRef.hintTune[i]; meter.repaint();}
    }
    processorRef.hitBars = meter.lab.fromFile ? 0 : hitlimits::followed(meter.tune, meter.factory);
    if (repaintTS) {
        if (airwindowsLookAndFeel.useToneColor && meter.backdropColour.operator!=(meter.cachedColour)) {
            repaint();
            meter.cachedColour = meter.backdropColour;
            //we're going to maybe NOT constantly repaint everything, even in tonecolor mode
        } else {
            meter.repaint();
        }
        //normally it's the meter we have to update without touching it with the mouse,
        //but if the whole plugin has to be tone color, it all must repaint.
    }
}
