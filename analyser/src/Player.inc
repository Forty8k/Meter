// meterDARK Analyser: THE PLAYER (included by MainGui.cpp, inside its anonymous namespace). One for the whole Library tab, so the Overview and the Full table can never play over each other.
// It opens the audio from its stored file path and creates the audio device the first time you press Play.
class TrackPlayer {
public:
    TrackPlayer() { formats.registerBasicFormats(); }
    ~TrackPlayer() { if (devices != nullptr) devices->removeAudioCallback(&player); player.setSource(nullptr); transport.setSource(nullptr); readAhead.stopThread(2000); }
    juce::AudioTransportSource transport;
    juce::String id, name;                                                     // the track that is loaded ("" = none)
    bool playing() const { return id.isNotEmpty() && transport.isPlaying(); }
    double seconds() const { return id.isEmpty() ? 0.0 : transport.getLengthInSeconds(); }
    double frac() const { const double s = seconds(); return s > 0 ? juce::jlimit(0.0, 1.0, transport.getCurrentPosition()/s) : 0.0; }
    void seek(double f) { if (id.isEmpty()) return; transport.setPosition(seconds()*juce::jlimit(0.0, 1.0, f)); if (!transport.isPlaying()) transport.start(); }
    void stop() { transport.stop(); transport.setSource(nullptr); reader.reset(); id = name = {}; }
    juce::String play(const juce::String& trackId, const juce::String& shown, const juce::String& path, double startFrac) { // "" = it plays, else what is wrong
        const juce::File f(path); if (path.isEmpty() || !f.existsAsFile()) { stop(); return "The audio file is not at its stored path any more: " + path; }
        std::unique_ptr<juce::AudioFormatReader> rd(formats.createReaderFor(f)); if (rd == nullptr) { stop(); return "Could not open that audio file."; }
        if (devices == nullptr && !silent) {
            devices = std::make_unique<juce::AudioDeviceManager>(); const auto err = devices->initialiseWithDefaultDevices(0, 2);
            if (err.isNotEmpty()) { devices.reset(); return "No audio output: " + err; }
            player.setSource(&transport); devices->addAudioCallback(&player);
        }
        const double sr = rd->sampleRate; transport.stop(); transport.setSource(nullptr); reader = std::make_unique<juce::AudioFormatReaderSource>(rd.release(), true);
        readAhead.startThread(); transport.setSource(reader.get(), 32768, &readAhead, sr); id = trackId; name = shown; transport.setPosition(transport.getLengthInSeconds()*juce::jlimit(0.0, 1.0, startFrac)); transport.start(); return {};
    }
    bool silent = false;                                                       // the automated check has no audio device
private:
    juce::AudioFormatManager formats; std::unique_ptr<juce::AudioDeviceManager> devices; juce::AudioSourcePlayer player; std::unique_ptr<juce::AudioFormatReaderSource> reader; juce::TimeSliceThread readAhead{"audio read-ahead"};
};

// Play / stop, what is playing, a bar to jump along and the time: the strip under the Full table.
class PlayStrip : public juce::Component, private juce::Timer {
public:
    explicit PlayStrip(TrackPlayer& p) : audio(p) { addAndMakeVisible(button); styleButton(button); button.setWantsKeyboardFocus(false); button.setMouseClickGrabsKeyboardFocus(false); button.onClick = [this] { if (onToggle) onToggle(); }; setMouseClickGrabsKeyboardFocus(false); startTimer(60); }
    std::function<void()> onToggle; std::function<void(double)> onStart;        // onStart: a click on the bar while nothing is loaded
    juce::String note;                                                         // what went wrong, in place of the name
    void resized() override { auto r = getLocalBounds(); button.setBounds(r.removeFromLeft(80)); r.removeFromLeft(10); nameArea = r.removeFromLeft(juce::jlimit(120, 360, r.getWidth()/3)); r.removeFromLeft(10); timeArea = r.removeFromRight(96); r.removeFromRight(8); bar = r.reduced(0, 9); }
    void paint(juce::Graphics& g) override {
        g.setFont(juce::Font(13.0f)); g.setColour(note.isNotEmpty() ? kAccent : audio.id.isEmpty() ? kDim : kText);
        g.drawText(note.isNotEmpty() ? note : audio.id.isEmpty() ? juce::String("Space = play the selected track") : audio.name, note.isNotEmpty() ? nameArea.withRight(bar.getRight()) : nameArea, juce::Justification::centredLeft, true); if (note.isNotEmpty()) return;
        g.setColour(kPanel); g.fillRoundedRectangle(bar.toFloat(), 3.0f); if (audio.id.isEmpty()) return;
        g.setColour(kAccent); g.fillRoundedRectangle(bar.toFloat().withWidth(juce::jmax(4.0f, (float)(bar.getWidth()*audio.frac()))), 3.0f);
        auto t = [](double s) { return juce::String((int)s/60) + ":" + juce::String((int)s%60).paddedLeft('0', 2); }; g.setColour(kDim); g.drawText(t(audio.seconds()*audio.frac()) + " / " + t(audio.seconds()), timeArea, juce::Justification::centredRight, false);
    }
    void mouseDown(const juce::MouseEvent& e) override { if (!bar.expanded(0, 9).contains(e.getMouseDownPosition())) return; const double f = (double)(e.x - bar.getX())/juce::jmax(1, bar.getWidth()); if (audio.id.isEmpty()) { if (onStart) onStart(juce::jlimit(0.0, 1.0, f)); } else audio.seek(f); repaint(); }
    void mouseDrag(const juce::MouseEvent& e) override { if (audio.id.isNotEmpty()) mouseDown(e); }
private:
    void timerCallback() override { button.setButtonText(audio.playing() ? "Stop" : "Play"); if (isShowing() && (audio.playing() || wasPlaying)) repaint(); wasPlaying = audio.playing(); }
    TrackPlayer& audio; juce::TextButton button{"Play"}; juce::Rectangle<int> nameArea, bar, timeArea; bool wasPlaying = false;
};
