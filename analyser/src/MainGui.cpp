// meterDARK Analyser: the window app.
//  "Add tracks" - drop audio files or folders and each track is captured into the library.
//  "Library"    - browse everything in the library: sort by any column, search, fix tags, correct BPM/key,
//                 add your own columns (streams, sales, notes ...), import values from a CSV, remove tracks.
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "Engine.h"
#include "LabHints.h"
#include "LabScore.h"
#include "GradeRank.h"
#include "TagFill.h"
#include "TrackStore.h"
#include "HitLab.h"
#include "HitStore.h"
#include "DeepSearch.h"
#include "ShapeTest.h"
#include "RulesTest.h"
#include "SameSong.h"
#include <thread>
#include <mutex>
#include <set>
#include <map>
#ifndef MDARK_BUILD_NUMBER
#define MDARK_BUILD_NUMBER 0
#endif

namespace {

const juce::Colour kBg(24, 27, 33), kPanel(34, 38, 46), kRowAlt(29, 33, 40), kText(220, 224, 232), kDim(140, 146, 158),
                   kAccent(255, 225, 40), kSelect(60, 70, 92), kYours(120, 200, 255), kInside(80, 215, 120); //kInside: inside the hit target

juce::File defaultLibrary() {
    const auto docs = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    return docs.getChildFile("meterDARK Library");
}

void styleButton(juce::Button& b)
{
    b.setColour(juce::TextButton::buttonColourId, kPanel);
    b.setColour(juce::TextButton::textColourOffId, kText);
}

//=============================================================================================== worker thread
class Worker : public juce::Thread {
public:
    std::function<void(const juce::String&)> log;                      //called on the message thread
    std::function<void(int, int, double, const juce::String&)> status; //done, total, current progress, current file
    explicit Worker(juce::Component& ownerComp) : juce::Thread("analyser"), owner(&ownerComp) {}
    ~Worker() override { stopThread(6000); }
    void setLibrary(std::shared_ptr<mdark::Library> l) { const juce::ScopedLock sl(lock); library = std::move(l); needUpgrade = true; notify(); }
    bool busy() const { return done < total; }
    void startRescan() { { const juce::ScopedLock sl(lock); needRescan = true; } notify(); }
    void add(const juce::Array<juce::File>& files) {
        { const juce::ScopedLock sl(lock); for (auto& f : files) queue.add(f); total += files.size(); }
        notify();
    }
    void run() override {
        while (!threadShouldExit()) {
            juce::File next; std::shared_ptr<mdark::Library> lib; bool upgrade = false, rescan = false;
            {
                const juce::ScopedLock sl(lock);
                lib = library; upgrade = needUpgrade; needUpgrade = false; rescan = needRescan && !upgrade; if (rescan) needRescan = false;
                if (!upgrade && !rescan && queue.size() > 0) next = queue.removeAndReturn(0);
            }
            if (lib == nullptr) {wait(-1); continue;}
            if (rescan) { //every track scanned by an older analyser is scanned again from its file; each finished track is kept at once
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                const int want = lib->tracksNeedingRescan();
                postLog("Rescanning " + juce::String(want) + " tracks. You can close the app at any time; the next rescan carries on with the tracks not done yet.");
                const int n = lib->rescanLibrary([this] { return threadShouldExit(); },
                    [this, t0](int d, int t, const juce::String& f) {
                        const double secs = (juce::Time::getMillisecondCounterHiRes() - t0)/1000.0;
                        const double left = d > 0 ? secs/d*(t - d) : 0.0;
                        juce::String eta = d >= 3 ? "   about " + (left >= 5400 ? juce::String(left/3600.0, 1) + " hours" : juce::String(juce::roundToInt(left/60.0)) + " min") + " left" : juce::String();
                        post(d, t, 0.0, "rescanning " + f + eta);
                    },
                    [this](const juce::String& m) { postLog(m); });
                postLog("Rescan finished: " + juce::String(n) + " tracks scanned again" + (lib->lastNoAudio > 0 ? ", " + juce::String(lib->lastNoAudio) + " left as they were (file not found or changed)" : juce::String()) + ".");
                post(0, 0, 0.0, {});
                continue;
            }
            if (upgrade) { //tracks scanned by an earlier version get the newer values worked out from their saved data
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                const int n = lib->upgradeOldRows([this] { return threadShouldExit(); },
                    [this, t0](int d, int t, const juce::String& f) {
                        const double left = (juce::Time::getMillisecondCounterHiRes() - t0)/1000.0/juce::jmax(1, d)*(t - d);
                        post(d, t, 0.0, "updating the library: " + f + (d >= 20 && left >= 60 ? "   about " + (left >= 5400 ? juce::String(left/3600.0, 1) + " hours" : juce::String(juce::roundToInt(left/60.0)) + " min") + " left" : juce::String()));
                    });
                if (const int dup = lib->removeDuplicateWindows([this] { return threadShouldExit(); })) postLog("Removed " + juce::String(dup) + " duplicate data files (identical copies kept for older Meter versions)");
                if (n > 0) postLog("Updated " + juce::String(n) + " tracks already in the library (grades, level-matched grades, BPM)");
                if (lib->lastNoAudio > 0) postLog(juce::String(lib->lastNoAudio) + " tracks could not get the newest Meter's grades because their audio file was not found. If they are on a drive that is not connected, connect it and restart the Analyser: they then update by themselves. If the files have moved, drop their folder here.");
                post(0, 0, 0.0, {});
                continue;
            }
            if (next == juce::File()) {
                if (skippedRun > 0) {postLog("skipped " + juce::String(skippedRun.load()) + " files already in the library"); skippedRun = 0;}
                post(done, total, 0.0, {}); wait(-1); continue;
            }
            addSeveral(lib, next);
        }
    }
private:
    //Works through the queue on several cores at once, one song per core. An update or a rescan, or closing the app, stops it after the songs in hand; the rest stays queued.
    void addSeveral(std::shared_ptr<mdark::Library> lib, const juce::File& first) {
        const int asked = juce::SystemStats::getEnvironmentVariable("MDARK_SCANS", "0").getIntValue(); //for tests on small machines
        const int most = juce::jlimit(1, 8, asked > 0 ? asked : (int)std::thread::hardware_concurrency() - 1);
        std::vector<std::atomic<double>> part((size_t)most); for (auto& p : part) p = 0.0;
        std::atomic<int> scanned{0}, working{0}; const double t0 = juce::Time::getMillisecondCounterHiRes();
        auto show = [&](const juce::String& name) {
            double sum = 0; for (auto& p : part) sum += p.load();
            const double secs = (juce::Time::getMillisecondCounterHiRes() - t0)/1000.0; const int left = total - done; juce::String eta;
            if (scanned >= 3 && left > 0) { const double s = secs/scanned*left; if (s >= 60) eta = "   about " + (s >= 5400 ? juce::String(s/3600.0, 1) + " hours" : juce::String(juce::roundToInt(s/60.0)) + " min") + " left"; }
            post(done, total, sum, (working > 1 ? juce::String(working.load()) + " songs at once, " : juce::String()) + name + eta);
        };
        auto work = [&](int k, juce::File f) {
            for (;;) {
                if (f == juce::File()) { const juce::ScopedLock sl(lock); if (threadShouldExit() || needUpgrade || needRescan || queue.isEmpty()) return; f = queue.removeAndReturn(0); }
                const juce::String name = f.getFileName(); ++working; show(name);
                const auto r = lib->analyse(f, [&](double p) { part[(size_t)k] = p; show(name); }, [this] { return threadShouldExit(); });
                f = juce::File(); part[(size_t)k] = 0.0; --working; ++done;
                if (r.status == mdark::AnalyseOutcome::AlreadyThere) { //skipped files are counted, not listed one by one (thousands of log lines are slow)
                    if (++skippedRun % 250 == 0) post(done, total, 0.0, "skipping files already in the library");
                    continue;
                }
                ++scanned; show(name);
                postLog((r.status == mdark::AnalyseOutcome::Added ? "added      " : r.status == mdark::AnalyseOutcome::Updated ? "updated    " : "NOT ADDED  ") + name + "   (" + r.message + ")");
            }
        };
        int more; { const juce::ScopedLock sl(lock); more = juce::jmin(most - 1, queue.size()); }
        std::vector<std::thread> others; for (int k = 1; k <= more; ++k) others.emplace_back(work, k, juce::File());
        work(0, first); for (auto& t : others) t.join();
    }
    void post(int d, int t, double p, const juce::String& n) {
        juce::MessageManager::callAsync([this, sp = owner, d, t, p, n] { if (sp != nullptr && status) status(d, t, p, n); });
    }
    void postLog(const juce::String& line) {
        juce::MessageManager::callAsync([this, sp = owner, line] { if (sp != nullptr && log) log(line); });
    }
    juce::CriticalSection lock;
    juce::Array<juce::File> queue;
    std::shared_ptr<mdark::Library> library;
    bool needUpgrade = false, needRescan = false;
    std::atomic<int> skippedRun{0}; //files skipped since the queue last ran empty
    std::atomic<int> done{0}, total{0};
    juce::Component::SafePointer<juce::Component> owner; //the worker lives inside its owner, so a live owner means a live worker
};

//=============================================================================================== "Add tracks"
class AddPanel : public juce::Component, public juce::FileDragAndDropTarget {
public:
    std::function<void(const juce::Array<juce::File>&)> onFiles;
    std::function<void()> onOpenFolder, onChangeFolder, onRescan, onCleanUp;
    AddPanel() {
        for (auto* b : {&addButton, &openButton, &changeButton, &rescanButton, &cleanButton}) {addAndMakeVisible(b); styleButton(*b);}
        rescanButton.onClick = [this] { if (onRescan) onRescan(); };
        cleanButton.onClick = [this] { if (onCleanUp) onCleanUp(); };
        cleanButton.setTooltip("Removes what Meter versions no longer used have stored in the library folder. It shows you how much first.");
        addChildComponent(updateButton); styleButton(updateButton);
        updateButton.setColour(juce::TextButton::buttonColourId, kAccent.withAlpha(0.25f));
        addButton.onClick = [this] { chooseFiles(); };
        openButton.onClick = [this] { if (onOpenFolder) onOpenFolder(); };
        changeButton.onClick = [this] { if (onChangeFolder) onChangeFolder(); };
        addAndMakeVisible(progressBar);
        progressBar.setColour(juce::ProgressBar::foregroundColourId, kAccent.withAlpha(0.8f));
        progressBar.setColour(juce::ProgressBar::backgroundColourId, kPanel);
        progressBar.setPercentageDisplay(false);
        addAndMakeVisible(logBox);
        logBox.setMultiLine(true); logBox.setReadOnly(true); logBox.setCaretVisible(false); logBox.setScrollbarsShown(true);
        logBox.setColour(juce::TextEditor::backgroundColourId, kPanel);
        logBox.setColour(juce::TextEditor::textColourId, kText);
        logBox.setColour(juce::TextEditor::outlineColourId, kPanel);
        logBox.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
    }
    void log(const juce::String& l) { logBox.moveCaretToEnd(); logBox.insertTextAtCaret(l + "\n"); }
    void showUpdate(const juce::String& title, const juce::URL& page) {
        updateButton.setButtonText("New version available: " + title + "  -  click to download");
        updateButton.onClick = [page] { page.launchInDefaultBrowser(); };
        updateButton.setVisible(true);
        resized();
    }
    void setStatus(int d, int t, double p, const juce::String& n) {
        done = d; total = t; progress = t > 0 ? juce::jlimit(0.0, 1.0, (d + p) / (double)t) : 0.0; current = n; repaint(); //p: the songs in hand, added up
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(kBg);
        auto drop = dropArea();
        g.setColour(dragOver ? kAccent.withAlpha(0.15f) : kPanel);
        g.fillRoundedRectangle(drop.toFloat(), 10.0f);
        g.setColour(dragOver ? kAccent : kDim);
        const float dash[2] = {8.0f, 6.0f};
        juce::Path p; p.addRoundedRectangle(drop.toFloat().reduced(1.0f), 10.0f);
        juce::Path d; juce::PathStrokeType(1.5f).createDashedStroke(d, p, dash, 2); g.fillPath(d);
        g.setColour(kText);
        g.setFont(juce::Font(22.0f));
        const int cy = drop.getCentreY();
        g.drawText("Drop audio files or folders here", drop.getX(), cy - 34, drop.getWidth(), 30, juce::Justification::centred);
        g.setColour(kDim);
        g.setFont(juce::Font(14.0f));
        g.drawText("WAV, AIFF, FLAC (lossless is best). Each track is captured once and added to your library.",
                   drop.getX(), cy + 6, drop.getWidth(), 22, juce::Justification::centred);
        g.setColour(kText);
        juce::String st = total == 0 ? juce::String("Nothing added yet")
                        : (done < total ? "Working: " + juce::String(done + 1) + " of " + juce::String(total) + "   " + current
                                        : "Done: " + juce::String(total) + " file" + (total == 1 ? "" : "s"));
        g.drawText(st, statusArea(), juce::Justification::centredLeft);
    }
    void resized() override {
        auto r = getLocalBounds().reduced(16);
        r.removeFromTop(dropArea().getHeight() + 12);
        auto buttons = r.removeFromTop(30);
        addButton.setBounds(buttons.removeFromLeft(140)); buttons.removeFromLeft(8);
        openButton.setBounds(buttons.removeFromLeft(160)); buttons.removeFromLeft(8);
        changeButton.setBounds(buttons.removeFromLeft(170)); buttons.removeFromLeft(8);
        rescanButton.setBounds(buttons.removeFromLeft(140)); buttons.removeFromLeft(8);
        cleanButton.setBounds(buttons.removeFromLeft(230)); buttons.removeFromLeft(8);
        if (updateButton.isVisible()) updateButton.setBounds(buttons);
        r.removeFromTop(10);
        r.removeFromTop(22);
        progressBar.setBounds(r.removeFromTop(14));
        r.removeFromTop(10);
        logBox.setBounds(r);
    }
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void fileDragEnter(const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped(const juce::StringArray& files, int, int) override {
        dragOver = false; repaint();
        juce::Array<juce::File> list;
        for (auto& f : files) mdark::Library::collectAudioFiles(juce::File(f), list);
        queue(list, files.size());
    }
private:
    juce::Rectangle<int> dropArea() const { return getLocalBounds().reduced(16).removeFromTop(170); }
    juce::Rectangle<int> statusArea() const { auto r = getLocalBounds().reduced(16); r.removeFromTop(170 + 12 + 30 + 10); return r.removeFromTop(22); }
    void queue(const juce::Array<juce::File>& list, int dropped) {
        if (list.isEmpty()) {log("No audio files found in what was added (" + juce::String(dropped) + " item(s))"); return;}
        log("Queued " + juce::String(list.size()) + " file(s)");
        if (onFiles) onFiles(list);
    }
    void chooseFiles() {
        chooser = std::make_unique<juce::FileChooser>("Add audio files", juce::File(), "*.wav;*.wave;*.flac;*.aif;*.aiff;*.ogg;*.mp3");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
            [this](const juce::FileChooser& fc) {
                juce::Array<juce::File> list; for (auto& f : fc.getResults()) mdark::Library::collectAudioFiles(f, list);
                if (fc.getResults().size()) queue(list, fc.getResults().size());
            });
    }
    juce::TextButton addButton{"Add files..."}, openButton{"Open library folder"}, changeButton{"Change library folder..."}, rescanButton{"Rescan library..."}, cleanButton{"Delete old Meter versions' data..."}, updateButton;
    double progress = 0.0;
    juce::ProgressBar progressBar{progress};
    juce::TextEditor logBox;
    std::unique_ptr<juce::FileChooser> chooser;
    int done = 0, total = 0;
    juce::String current;
    bool dragOver = false;
};

//=============================================================================================== "Library"
enum class Kind { Text, Number, Duration, Letter, SubGrade, Bonus, Grade, Bpm, Key };

struct Column {
    juce::String key;      //the user.csv key for editable columns, else a name for the column
    juce::String base;     //the index.csv column it shows
    juce::String header;
    Kind kind = Kind::Text;
    bool editable = false, custom = false;
    int width = 80;
    juce::String sortBase; //index.csv column to sort by (if different from base)
};

#include "Filters.inc"
#include "Player.inc"
#include "HitKeeper.inc"

//FILL MISSING TAGS: folder names, then MusicBrainz and Discogs. Only empty fields; your own edits only; everything is logged so it can be undone.
class TagFillPanel : public juce::Component, private juce::Timer {
public:
    std::function<std::shared_ptr<mdark::Library>()> getLibrary;
    TagFillPanel() {
        setSize(560, 380);
        for (auto* t : {&foldersTick, &namesTick, &mbTick, &dcTick}) { addAndMakeVisible(t); t->setColour(juce::ToggleButton::textColourId, kText); t->setColour(juce::ToggleButton::tickColourId, kAccent); }
        foldersTick.setToggleState(true, juce::dontSendNotification); namesTick.setToggleState(true, juce::dontSendNotification); mbTick.setToggleState(true, juce::dontSendNotification);
        foldersTick.setButtonText("Folder names  (Rock/Foo Fighters/Album (1997)/...: genre, artist, album, year; instant, offline)");
        namesTick.setButtonText("File names  (03 - Artist - Title.flac: artist, title; instant, offline. Also what the lookups search with)");
        mbTick.setButtonText("MusicBrainz  (free, no account: release year and genre; about 1 track per second)");
        dcTick.setButtonText("Discogs  (needs your free personal token: genre and year; about 1 track per second)");
        addAndMakeVisible(tokenLabel); tokenLabel.setText("Discogs token:", juce::dontSendNotification); tokenLabel.setColour(juce::Label::textColourId, kDim);
        addAndMakeVisible(token); token.setColour(juce::TextEditor::backgroundColourId, kPanel); token.setColour(juce::TextEditor::textColourId, kText); token.setColour(juce::TextEditor::outlineColourId, kPanel);
        token.setTextToShowWhenEmpty("paste it here (discogs.com > Settings > Developers > Generate token)", kDim);
        token.setText(tokenFile().existsAsFile() ? tokenFile().loadFileAsString().trim() : juce::String(), false);
        for (auto* b : {&startButton, &stopButton, &undoButton, &closeButton}) { addAndMakeVisible(b); styleButton(*b); }
        stopButton.setEnabled(false);
        startButton.onClick = [this] { start(); };
        stopButton.onClick = [this] { stopFlag = true; stopButton.setEnabled(false); };
        undoButton.onClick = [this] { if (auto lib = getLibrary ? getLibrary() : nullptr) { const int n = mdark::tagfill::undoLast(*lib); status.setText("Undone: " + juce::String(n) + " values removed again.", juce::dontSendNotification); } };
        closeButton.onClick = [this] { if (auto* w = findParentComponentOfClass<juce::DialogWindow>()) w->exitModalState(0); };
        addAndMakeVisible(status); status.setColour(juce::Label::textColourId, kText); status.setJustificationType(juce::Justification::topLeft);
        status.setText("Fills only EMPTY fields, into your own edits (the audio files are never touched). Folder names win over file names, which win over the online lookups. "
                       "Online lookups take about a second per track and can be stopped and resumed; answers are kept, so a second run is quick.", juce::dontSendNotification);
    }
    ~TagFillPanel() override { stopTimer(); stopFlag = true; if (worker.joinable()) worker.join(); }
    void resized() override {
        auto r = getLocalBounds().reduced(14);
        foldersTick.setBounds(r.removeFromTop(24)); namesTick.setBounds(r.removeFromTop(24)); mbTick.setBounds(r.removeFromTop(24)); dcTick.setBounds(r.removeFromTop(24));
        auto t = r.removeFromTop(28); tokenLabel.setBounds(t.removeFromLeft(100)); token.setBounds(t);
        r.removeFromTop(8);
        auto b = r.removeFromBottom(30);
        startButton.setBounds(b.removeFromLeft(110)); b.removeFromLeft(6); stopButton.setBounds(b.removeFromLeft(80)); b.removeFromLeft(6); undoButton.setBounds(b.removeFromLeft(130)); closeButton.setBounds(b.removeFromRight(90));
        r.removeFromBottom(8);
        status.setBounds(r);
    }
private:
    static juce::File tokenFile() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("meterDARK Analyser").getChildFile("discogs-token.txt"); }
    void start() {
        auto lib = getLibrary ? getLibrary() : nullptr;
        if (lib == nullptr || running) return;
        mdark::tagfill::Options o; o.folders = foldersTick.getToggleState(); o.fileNames = namesTick.getToggleState(); o.musicBrainz = mbTick.getToggleState(); o.discogs = dcTick.getToggleState() && token.getText().trim().isNotEmpty(); o.discogsToken = token.getText().trim();
        if (dcTick.getToggleState() && o.discogsToken.isEmpty()) { status.setText("Paste your Discogs token first, or untick Discogs.", juce::dontSendNotification); return; }
        if (o.discogsToken.isNotEmpty()) { tokenFile().getParentDirectory().createDirectory(); tokenFile().replaceWithText(o.discogsToken); }
        running = true; stopFlag = false; doneFlag = false; startButton.setEnabled(false); stopButton.setEnabled(true); undoButton.setEnabled(false);
        if (worker.joinable()) worker.join();
        worker = std::thread([this, lib, o] {
            const auto sum = mdark::tagfill::fill(*lib, o, [this](int d, int t, const juce::String& m) { const juce::ScopedLock sl(lock); progressText = juce::String(d) + " of " + juce::String(t) + "   " + m; },
                                                  [this] { return stopFlag.load(); });
            const juce::ScopedLock sl(lock);
            result = "Filled: " + juce::String(sum.genres) + " genres, " + juce::String(sum.years) + " years, " + juce::String(sum.artists) + " artists, " + juce::String(sum.titles) + " titles, " + juce::String(sum.albums) + " albums."
                     + "\n" + juce::String(sum.tracks) + " tracks in the library; " + juce::String(sum.needOnline) + " were still missing a year or genre"
                     + (sum.noName > 0 ? ", " + juce::String(sum.noName) + " of them could not be looked up (no artist and title, not even in the file name)" : juce::String()) + (sum.notFound > 0 ? ", " + juce::String(sum.notFound) + " were asked before and neither site knows them (not asked again)" : juce::String()) + "."
                     + (sum.lookups > 0 ? "  (" + juce::String(sum.lookups) + " online lookups, " + juce::String(sum.failures) + " failed)" : juce::String()) + (stopFlag ? "  Stopped: press Start to carry on." : "") + "\nNothing was overwritten. \"Undo last fill\" removes these values again.";
            doneFlag = true;
        });
        startTimer(300);
    }
    void timerCallback() override {
        const juce::ScopedLock sl(lock);
        if (doneFlag) { stopTimer(); running = false; startButton.setEnabled(true); stopButton.setEnabled(false); undoButton.setEnabled(true); status.setText(result, juce::dontSendNotification); }
        else status.setText(progressText, juce::dontSendNotification);
    }
    juce::ToggleButton foldersTick, namesTick, mbTick, dcTick; juce::Label tokenLabel, status; juce::TextEditor token;
    juce::TextButton startButton{"Start"}, stopButton{"Stop"}, undoButton{"Undo last fill"}, closeButton{"Close"};
    std::thread worker; std::atomic<bool> stopFlag{false}; bool running = false, doneFlag = false; juce::CriticalSection lock; juce::String progressText, result;
};

class LibraryView : public juce::Component, public juce::TableListBoxModel, private juce::Timer {
    struct RowRef { juce::String id; size_t row; };
public:
    std::function<std::shared_ptr<mdark::Library>()> getLibrary;
    std::function<std::shared_ptr<mdark::TrackStore>()> getStore;   //where every tab reads the library from (in memory); writes still go through getLibrary

    HitKeeper* hits = nullptr; int hitsSeen = -1;                   //the hit target of every track

    //For the Lab: the ids of the tracks the Lab should use (null = all of them).
    std::shared_ptr<const std::set<juce::String>> labIds() const {
        if (!filters.labUses || all.empty()) return nullptr;
        return std::make_shared<const std::set<juce::String>>(labSet());
    }
    int tracksGeneration() const { return tracksGen; } //goes up every time this list is read again
    //gradeLAB's tracks: one copy of each song, whatever the filters say (null = this list has not been read yet)
    std::shared_ptr<const std::set<juce::String>> gradeIds(bool noFilters = false) const { if (all.empty()) return nullptr; return std::make_shared<const std::set<juce::String>>(labSet(true, nullptr, noFilters)); }
    juce::String leftOutText() const {
        if (all.empty()) return {};
        LeftOut n; const int used = (int)labSet(true, &n).size(); juce::StringArray why;
        auto add = [&](int k, const juce::String& what) { if (k > 0) why.add(juce::String(k) + " " + what); };
        add(n.copies, n.copies == 1 ? "extra copy of a song" : "extra copies of songs"); add(n.filtered, "by your filters"); add(n.length, "too short or too long"); add(n.quiet, "very quiet");
        add(n.unmeasured, "not measured by this Meter yet (connect their drive and restart)");
        return juce::String(used) + " of your " + juce::String(n.total) + " tracks are used here." + (why.isEmpty() ? juce::String() : "  Left out: " + why.joinIntoString(", ") + ".");
    }
    juce::String gradeVersionId() const { return gradeVersion; } //the Meter version the table's grades are from (the Overview follows it)
    bool levelMatched() const { return matched; } //the level choice every tab follows: true = the same music gets the same grade however loud the file is
    int filterGeneration() const { return filterGen; } //goes up when the filters or the level choice change

    explicit LibraryView(TrackPlayer& p) : audio(p), strip(p) {
        addAndMakeVisible(table);
        table.setModel(this); table.setMultipleSelectionEnabled(true);
        addAndMakeVisible(strip); strip.onToggle = [this] { togglePlay(); }; strip.onStart = [this](double f) { if (auto* r = selectedRow()) playRow(*r, f); };
        addAndMakeVisible(extrasButton); styleButton(extrasButton); extrasButton.setTooltip("Removes every \"extra\" in this list from the library and keeps the best copy of each song. Copies that sound different (1 dB or more apart in loudness) are never chosen for you. The audio files are not touched."); extrasButton.onClick = [this] { removeExtras(); };
        table.setColour(juce::ListBox::backgroundColourId, kBg);
        table.setColour(juce::ListBox::outlineColourId, kPanel);
        table.setOutlineThickness(1);
        table.setRowHeight(22);
        table.getHeader().setColour(juce::TableHeaderComponent::backgroundColourId, kPanel);
        table.getHeader().setColour(juce::TableHeaderComponent::textColourId, kText);
        table.getHeader().setColour(juce::TableHeaderComponent::outlineColourId, kBg);
        table.getHeader().setColour(juce::TableHeaderComponent::highlightColourId, kSelect);
        table.getHeader().setStretchToFitActive(false);
        table.getViewport()->setScrollBarsShown(true, true);
        addAndMakeVisible(search);
        search.setTextToShowWhenEmpty("Search name, artist, genre, key ...", kDim);
        search.setColour(juce::TextEditor::backgroundColourId, kPanel);
        search.setColour(juce::TextEditor::textColourId, kText);
        search.setColour(juce::TextEditor::outlineColourId, kPanel);
        search.onTextChange = [this] { applyFilter(); };
        for (auto* b : {&addColumnButton, &columnsButton, &importButton, &showButton, &removeButton}) {addAndMakeVisible(b); styleButton(*b);}
        addColumnButton.onClick = [this] { addColumnDialog(); };
        columnsButton.onClick = [this] { columnsMenu(); };
        importButton.onClick = [this] { importDialog(); };
        showButton.onClick = [this] { if (auto* r = selectedRow()) revealTrack(*r); };
        removeButton.onClick = [this] { removeSelected(); };
        addAndMakeVisible(gradeLabel); gradeLabel.setColour(juce::Label::textColourId, kDim); gradeLabel.setJustificationType(juce::Justification::centredRight);
        for (auto* b : {&levelBox}) {
            addAndMakeVisible(b);
            b->setColour(juce::ComboBox::backgroundColourId, kPanel); b->setColour(juce::ComboBox::textColourId, kText); b->setColour(juce::ComboBox::outlineColourId, kPanel);
        }
        levelBox.addItem("level-matched", 1); levelBox.addItem("as the file is", 2);
        levelBox.setTooltip("Level-matched: every track is graded as if its own peaks sat at -1 dBFS, so turning a file up or down does not change its grade (real loss of dynamics still does). As the file is: what Chris's Meter shows for the file at its own volume. Every tab follows this.");
        levelBox.onChange = [this] { const bool m = levelBox.getSelectedId() != 2; if (m != matched) {matched = m; saveVersions(); ++filterGen; reload();} };
        addAndMakeVisible(filterButton); styleButton(filterButton);
        filterButton.onClick = [this] {openFilters();};
        addAndMakeVisible(tagFillButton); styleButton(tagFillButton);
        tagFillButton.setTooltip("Fills empty artist, album, year and genre from your folder names and, if you like, MusicBrainz / Discogs. Only your own edits are written; it can be undone.");
        tagFillButton.onClick = [this] {
            auto* p = new TagFillPanel(); p->getLibrary = getLibrary;
            juce::DialogWindow::LaunchOptions o; o.content.setOwned(p); o.dialogTitle = "Fill missing tags"; o.dialogBackgroundColour = kBg; o.escapeKeyTriggersCloseButton = true;
            o.useNativeTitleBar = true; o.resizable = false; o.componentToCentreAround = this; o.launchAsync();
        };
        addAndMakeVisible(applyButton); styleButton(applyButton);
        applyButton.setClickingTogglesState(false);
        applyButton.setTooltip("On: this table shows the same tracks as the Overview and the LABs (your filters, the exclusions and one copy of each song). Off: every track.");
        applyButton.onClick = [this] {
            tableUsesFilters = !tableUsesFilters;
            if (auto lib = getLibrary ? getLibrary() : nullptr) lib->folder.getChildFile("fulltable-filters.txt").replaceWithText(tableUsesFilters ? "1" : "0");
            applyFilter();
        };
        for (auto* b : {&dupButton, &howButton}) {addAndMakeVisible(b); styleButton(*b);}
        dupButton.onClick = [this] { dupOnly = !dupOnly; applyFilter(); };
        howButton.onClick = [this] { showHowToRead(); };
        addAndMakeVisible(countLabel);
        countLabel.setColour(juce::Label::textColourId, kDim);
        countLabel.setJustificationType(juce::Justification::centredRight);
        table.getHeader().addListener(&headerWatcher);
        startTimer(700);
    }

    ~LibraryView() override { table.getHeader().removeListener(&headerWatcher); if (filterWindow != nullptr) delete filterWindow.getComponent(); }

    void reload() {
        auto lib = getLibrary ? getLibrary() : nullptr;
        if (lib == nullptr) return;
        auto store = getStore ? getStore() : nullptr;
        if (store == nullptr) return;
        lastStore = store.get(); lastSeq = store->seq(); lastReloadMs = juce::Time::getMillisecondCounter(); //the number is taken BEFORE reading, so a change during the read is seen next time
        idx = store->index();
        user = store->userValues();
        if (rateLoadedFor != lib.get()) { //a different library: its filters
            rateLoadedFor = lib.get();
            filters.load(lib->folder);
            const auto tf = lib->folder.getChildFile("fulltable-filters.txt");
            tableUsesFilters = !tf.existsAsFile() || tf.loadFileAsString().trim() != "0";
        }
        refreshVersionBoxes(); readMine(*lib); hitsSeen = hits != nullptr ? hits->generation() : -1;
        grades.clear(); gradeRow.clear();
        for (auto& v : mdark::Library::versionIds()) {
            grades[v] = store->readings(v, matched);
            auto& m = gradeRow[v];
            for (size_t r = 0; r < grades[v].rows.size(); ++r) m[grades[v].get(r, "id")] = r;
        }
        findDuplicates();
        custom = store->customColumns();
        rebuildColumns();
        all.clear();
        for (size_t r = 0; r < idx.rows.size(); ++r) all.push_back({idx.get(r, "id"), r});
        ++tracksGen;
        applyFilter();
    }

    //---- shared with the Overview: the same track selected, and removing
    juce::String selectedTrack() const { const auto* r = selectedRow(); return r != nullptr ? r->id : juce::String(); }
    void selectTrack(const juce::String& id) { for (int i = 0; i < (int)shown.size(); ++i) if (shown[(size_t)i].id == id) { table.selectRow(i); table.scrollToEnsureRowIsOnscreen(i); return; } }
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::spaceKey) { togglePlay(); return true; } return false; }
    void deleteKeyPressed(int) override { removeSelected(); }

    //---- TableListBoxModel
    int getNumRows() override { return (int)shown.size(); }
    void paintRowBackground(juce::Graphics& g, int row, int, int, bool selected) override {
        g.fillAll(selected ? kSelect : (row % 2 ? kRowAlt : kBg));
        if (row >= 0 && row < (int)shown.size() && dupOf.count(shown[(size_t)row].id)) g.fillAll(juce::Colour(150, 30, 30).withAlpha(selected ? 0.45f : 0.35f));
    }
    void cellClicked(int row, int, const juce::MouseEvent& e) override {
        if (!e.mods.isPopupMenu() || row < 0 || row >= (int)shown.size()) return;
        if (!table.isRowSelected(row)) table.selectRow(row); //(on one of several picked: they stay picked)
        const RowRef r = shown[(size_t)row]; const int many = table.getNumSelectedRows();
        juce::PopupMenu m;
        m.addItem(6, audio.playing() && audio.id == r.id ? "Stop" : "Play");
        m.addItem(1, "Details...");
        m.addItem(2, "Show file");
        if (dupOf.count(r.id)) m.addItem(3, "Not a duplicate");
        else if (userValue(r.id, "not_duplicate") == "1") m.addItem(4, "Check for duplicates again");
        m.addSeparator();
        m.addItem(5, many > 1 ? "Remove these " + juce::String(many) + " from the library..." : juce::String("Remove from library..."));
        m.showMenuAsync(juce::PopupMenu::Options(), [this, r](int id) {
            if (id == 1) showDetails(r);
            if (id == 2) revealTrack(r);
            if (id == 3 || id == 4) if (auto lib = getLibrary()) {lib->setUserValue(r.id, "not_duplicate", id == 3 ? "1" : ""); reload();}
            if (id == 5) removeSelected();
            if (id == 6) { if (audio.playing() && audio.id == r.id) { audio.stop(); strip.repaint(); } else playRow(r, 0.0); }
        });
    }
    void paintCell(juce::Graphics& g, int row, int colId, int width, int height, bool) override {
        if (row < 0 || row >= (int)shown.size() || colId < 1 || colId > (int)cols.size()) return;
        const Column& c = cols[(size_t)colId - 1];
        bool yours = false, unsure = false;
        const juce::String text = display(shown[(size_t)row], c, yours, unsure);
        g.setColour(yours ? kYours : (unsure ? kDim : kText));
        g.setFont(juce::Font(14.0f));
        if (c.key == "file") if (const auto d = copies.find(shown[(size_t)row].id); d != copies.end()) { //which copy of a song this is
            const juce::String tag = d->second.kind == 0 ? "best" : d->second.kind == 1 ? "extra" : "different master"; const int tw = juce::Font(11.5f).getStringWidth(tag) + 12; if (width > tw + 70) {
                const auto pill = juce::Rectangle<int>(width - tw - 4, 4, tw, height - 8).toFloat(); const juce::Colour ink = d->second.kind == 0 ? juce::Colour(120, 225, 140) : d->second.kind == 1 ? juce::Colour(255, 150, 140) : juce::Colour(255, 215, 120);
                g.setColour(ink.withAlpha(0.16f)); g.fillRoundedRectangle(pill, 3.0f); g.setColour(ink); g.setFont(juce::Font(11.5f)); g.drawText(tag, pill, juce::Justification::centred, false); g.setColour(yours ? kYours : (unsure ? kDim : kText)); g.setFont(juce::Font(14.0f)); width -= tw + 4; } }
        const bool right = c.kind == Kind::Number || c.kind == Kind::Duration || c.kind == Kind::Bpm;
        const bool centre = c.kind == Kind::SubGrade || c.kind == Kind::Letter || c.kind == Kind::Bonus;
        g.drawText(text, 6, 0, width - 12, height, centre ? juce::Justification::centred : (right ? juce::Justification::centredRight : juce::Justification::centredLeft), true);
    }
    juce::Component* refreshComponentForCell(int row, int colId, bool, juce::Component* existing) override {
        if (colId < 1 || colId > (int)cols.size() || !cols[(size_t)colId - 1].editable) {delete existing; return nullptr;}
        auto* cell = dynamic_cast<EditCell*>(existing);
        if (cell == nullptr) {delete existing; cell = new EditCell(*this);}
        cell->set(row, colId);
        return cell;
    }
    void sortOrderChanged(int colId, bool forwards) override { sortCol = colId; sortForwards = forwards; sortShown(); table.updateContent(); repaint(); saveLayout(); }
    void columnsChangedOrResized() { saveLayout(); }
    juce::Identifier layoutKey() const { return "c" + juce::String::toHexString(colKeys.joinIntoString("|").hashCode64()); }
    static bool versionHasLetters(const juce::String& vid) { const auto* mv = mdark::findMeterVersion(vid.toStdString()); return mv == nullptr || mv->hasLetters; }
    void saveLayout() {
        if (restoringLayout || colKeys.isEmpty()) return;
        auto lib = getLibrary ? getLibrary() : nullptr;
        if (lib == nullptr) return;
        const juce::File f = lib->folder.getChildFile("view.json");
        juce::var j = juce::JSON::parse(f);
        if (!j.isObject()) j = juce::var(new juce::DynamicObject());
        j.getDynamicObject()->setProperty("keys", colKeys.joinIntoString("|")); j.getDynamicObject()->setProperty("layout", table.getHeader().toString());
        juce::var ls = j.getProperty("layouts", juce::var()); if (!ls.isObject()) ls = juce::var(new juce::DynamicObject());
        ls.getDynamicObject()->setProperty(layoutKey(), table.getHeader().toString()); j.getDynamicObject()->setProperty("layouts", ls);
        f.replaceWithText(juce::JSON::toString(j));
    }
    void cellDoubleClicked(int row, int colId, const juce::MouseEvent&) override {
        if (colId >= 1 && colId <= (int)cols.size() && cols[(size_t)colId - 1].editable) return;
        if (row >= 0 && row < (int)shown.size()) showDetails(shown[(size_t)row]);
    }
    void selectedRowsChanged(int) override {
        const auto* r = selectedRow(); const int many = table.getNumSelectedRows(); showButton.setEnabled(r != nullptr); removeButton.setEnabled(r != nullptr); removeButton.setButtonText(many > 1 ? "Remove " + juce::String(many) + "..." : juce::String("Remove..."));
        if (r != nullptr && many == 1 && audio.playing() && audio.id != r->id && isShowing()) playRow(*r, 0.0); //while something plays, moving on plays the next one
    }
    void playRow(const RowRef& r, double from) { strip.note = audio.play(r.id, idx.get(r.row, "file").upToLastOccurrenceOf(".", false, false), idx.get(r.row, "source_path"), from); strip.repaint(); }
    void togglePlay() { const auto* r = selectedRow(); if (audio.playing() && (r == nullptr || audio.id == r->id || table.getNumSelectedRows() > 1)) { audio.stop(); strip.repaint(); } else if (r != nullptr) playRow(*r, 0.0); }

    void paint(juce::Graphics& g) override {
        g.fillAll(kBg);
        g.setColour(kDim);
        g.setFont(juce::Font(12.5f));
        g.drawFittedText("Click a column title to sort, click again to reverse. Double-click artist, title, album, year, genre, BPM, key or one of your columns to edit it"
                   " (clear it to go back to the original). Double-click anything else for the track's details.   Blue = your value.   Grey with ? = a less certain estimate.   Space = play or stop.   Ctrl or Shift and click = pick several.   Delete = remove.",
                   hintArea(), juce::Justification::centredLeft, 2);
    }
    void resized() override {
        auto r = getLocalBounds().reduced(12);
        auto top = r.removeFromTop(28);
        search.setBounds(top.removeFromLeft(280)); top.removeFromLeft(8);
        addColumnButton.setBounds(top.removeFromLeft(110)); top.removeFromLeft(6);
        columnsButton.setBounds(top.removeFromLeft(120)); top.removeFromLeft(6);
        importButton.setBounds(top.removeFromLeft(110)); top.removeFromLeft(6);
        showButton.setBounds(top.removeFromLeft(90)); top.removeFromLeft(6);
        removeButton.setBounds(top.removeFromLeft(90)); top.removeFromLeft(6);
        countLabel.setBounds(top.withTrimmedRight(reserveRight)); //the Library tab's "Back to overview" button sits over the top-right corner
        r.removeFromTop(6);
        auto row2 = r.removeFromTop(26);
        gradeLabel.setBounds(row2.removeFromLeft(150)); row2.removeFromLeft(4);
        levelBox.setBounds(row2.removeFromLeft(130)); row2.removeFromLeft(6);
        dupButton.setBounds(row2.removeFromLeft(190)); row2.removeFromLeft(6);
        howButton.setBounds(row2.removeFromLeft(150)); row2.removeFromLeft(6);
        extrasButton.setBounds(row2.removeFromLeft(200));
        r.removeFromTop(6);
        auto row3 = r.removeFromTop(26);
        filterButton.setBounds(row3.removeFromLeft(220)); row3.removeFromLeft(6);
        applyButton.setBounds(row3.removeFromLeft(150)); row3.removeFromLeft(6);
        tagFillButton.setBounds(row3.removeFromLeft(180));
        r.removeFromTop(6);
        hint = r.removeFromBottom(34);
        strip.setBounds(r.removeFromBottom(28).withTrimmedTop(3)); r.removeFromBottom(3);
        table.setBounds(r);
    }

private:
    //---- an editable cell: shows the value, double-click to type a new one (empty = back to the measured/tag value)
    struct EditCell : public juce::Label {
        LibraryView& owner; int row = -1, colId = 0;
        explicit EditCell(LibraryView& o) : owner(o) {
            setEditable(false, true, false);
            setColour(juce::Label::textWhenEditingColourId, kText);
            setColour(juce::Label::backgroundWhenEditingColourId, kPanel);
            setColour(juce::TextEditor::highlightColourId, kSelect);
            setFont(juce::Font(14.0f));
            onTextChange = [this] { owner.edited(row, colId, getText()); };
        }
        void set(int r, int c) {
            row = r; colId = c;
            bool yours = false, unsure = false;
            const Column& col = owner.cols[(size_t)c - 1];
            setText(owner.display(owner.shown[(size_t)r], col, yours, unsure), juce::dontSendNotification);
            setColour(juce::Label::textColourId, yours ? kYours : (unsure ? kDim : kText));
            setJustificationType((col.kind == Kind::Number || col.kind == Kind::Bpm) ? juce::Justification::centredRight : juce::Justification::centredLeft);
        }
        void mouseDown(const juce::MouseEvent& e) override { owner.table.selectRowsBasedOnModifierKeys(row, e.mods, false); juce::Label::mouseDown(e); }
        void editorShown(juce::TextEditor* ed) override { //start from your value, or empty for "type to override"
            const Column& col = owner.cols[(size_t)colId - 1];
            ed->setText(owner.userValue(owner.shown[(size_t)row].id, col.key), false);
            ed->selectAll();
        }
    };

    juce::Rectangle<int> hintArea() const { return hint; }

    //What changed in the library is told by the store, one track at a time. A change to your values only re-reads those values and re-filters; anything else
    //refreshes from the store's memory (no file is read). While tracks are being added the table refreshes at most about twice a second.
    void timerCallback() override {
        auto store = getStore ? getStore() : nullptr;
        if (store == nullptr) return;
        if (store.get() != lastStore) { reload(); return; }
        if (auto lib = getLibrary()) if (lib->folder.getChildFile("my-grades.csv").getLastModificationTime() != mineRead) { reload(); return; } //re-scored in gradeLAB
        if (hits != nullptr && hits->generation() != hitsSeen && hits->result() != nullptr) { reload(); return; }
        if (store->seq() == lastSeq) return;
        if (juce::Time::getMillisecondCounter() - lastReloadMs < 450) return;
        std::vector<mdark::StoreChange> ch; uint64_t now = 0;
        if (!store->changesSince(lastSeq, ch, now)) { reload(); return; }
        bool onlyValues = !ch.empty(), onlyLean = true;
        for (auto& c : ch) { if (c.kind != mdark::StoreChange::Values || c.id.isEmpty()) onlyValues = false; if (c.kind != mdark::StoreChange::Lean && c.kind != mdark::StoreChange::Shared) onlyLean = false; }
        if (onlyLean) { lastSeq = now; return; } //the Full table does not show lean records
        if (!onlyValues) { reload(); return; }
        lastSeq = now; lastReloadMs = juce::Time::getMillisecondCounter(); ++tracksGen;
        bool copies = false; //an artist decides which songs are the same one
        for (auto& c : ch) { const juce::String was = userValue(c.id, "artist"); auto u = store->userValuesOf(c.id); if (u.empty()) user.erase(c.id); else user[c.id] = std::move(u); copies = copies || userValue(c.id, "artist") != was; }
        if (copies) findDuplicates();
        applyFilter();   //a changed value can move a row (sorting) or in / out of a search; nothing else is touched
    }

    void rebuildColumns() {
        std::vector<Column> c;
        auto add = [&](juce::String key, juce::String base, juce::String header, Kind k, bool ed, int w, juce::String sortBase = {}) {
            Column col; col.key = key; col.base = base; col.header = header; col.kind = k; col.editable = ed; col.width = w; col.sortBase = sortBase;
            c.push_back(col);
        };
        add("file", "file", "Track", Kind::Text, false, 230);
        add("artist", "artist", "Artist", Kind::Text, true, 130);
        add("title", "title", "Title", Kind::Text, true, 150);
        add("grade", "g:grade", "Grade", Kind::Grade, false, 80);
        if (!mine.empty()) add("mygrade", "m:grade", "My grade", Kind::Grade, false, 80); //what gradeLAB's last "Re-score library" gave
        if (hits != nullptr && hits->result() != nullptr) { add("hittarget", "h:grade", "Hit target", Kind::Number, false, 78); add("hitoff", "h:off", "Furthest off", Kind::Text, false, 88); } //the years are chosen in gradeLAB
        if (versionHasLetters(gradeVersion)) { //from Meter 0.6.4 the grade is one number: no parts to show
        add("letter", "g:letter", "Letter", Kind::Letter, false, 52, "g:letter_value");
        add("bonus", "g:bonus", "Bonus", Kind::Bonus, false, 52, "g:bonus_value");
        add("authority", "g:authority", "Authority", Kind::SubGrade, false, 70, "g:authority_value");
        add("power", "g:power", "Power", Kind::SubGrade, false, 56, "g:power_value");
        add("detail", "g:detail", "Detail", Kind::SubGrade, false, 56, "g:detail_value");
        }
        add("bpm", "bpm_est", "BPM", Kind::Bpm, true, 56);
        add("key", "key_est", "Key", Kind::Key, true, 84);
        add("lufs", "lufs_integrated", "LUFS", Kind::Number, false, 56);
        add("peak", "peak_dbfs", "Peak dB", Kind::Number, false, 62);
        add("tp", "true_peak_dbtp", "True pk", Kind::Number, false, 62);
        add("len", "duration_s", "Length", Kind::Duration, false, 60);
        for (auto& cc : custom) {
            Column col; col.key = cc.key; col.header = cc.name; col.kind = cc.numeric ? Kind::Number : Kind::Text; col.editable = true; col.custom = true; col.width = 100;
            c.push_back(col);
        }
        add("album", "album", "Album", Kind::Text, true, 120);
        add("year", "year", "Year", Kind::Number, true, 50);
        add("genre", "genre", "Genre", Kind::Text, true, 90);
        add("source", "source", "Source", Kind::Text, true, 90); //where this copy came from: Tidal, Spotify, Apple Music, vinyl, CD, HDtracks, Qobuz, other
        add("fmt", "format", "Format", Kind::Text, false, 110);
        add("dir", "g:directions_main", "Directions", Kind::Text, false, 150);
        add("added", "analysed", "Added", Kind::Text, false, 130);
        //keep the user's column widths and sort if the set of columns did not change
        juce::StringArray keys; for (auto& x : c) keys.add(x.key);
        if (keys == colKeys) {cols = c; return;}
        const juce::String sortKey = (sortCol >= 1 && sortCol <= (int)cols.size()) ? cols[(size_t)sortCol - 1].key : juce::String("grade");
        cols = c; colKeys = keys; fieldCache.clear();
        auto& h = table.getHeader();
        h.removeAllColumns();
        for (int i = 0; i < (int)cols.size(); ++i) h.addColumn(cols[(size_t)i].header, i + 1, cols[(size_t)i].width, 30, 800, juce::TableHeaderComponent::defaultFlags);
        restoringLayout = true;
        bool restored = false;
        if (auto lib = getLibrary ? getLibrary() : nullptr) { //the widths, order and sort you left the columns in, if the columns are the same
            const juce::var v = juce::JSON::parse(lib->folder.getChildFile("view.json"));
            juce::String saved = v.getProperty("layouts", juce::var()).getProperty(layoutKey(), "").toString(); //one per set of columns (a number-only Meter version has fewer)
            if (saved.isEmpty() && v.getProperty("keys", "").toString() == keys.joinIntoString("|")) saved = v.getProperty("layout", "").toString();
            if (saved.isNotEmpty()) {h.restoreFromString(saved); restored = h.getSortColumnId() > 0;}
        }
        if (restored) {sortCol = h.getSortColumnId(); sortForwards = h.isSortedForwards();}
        else {
            sortCol = keys.indexOf(sortKey) + 1;
            if (sortCol < 1) {sortCol = keys.indexOf("grade") + 1; sortForwards = true;}
            h.setSortColumnId(sortCol, sortForwards);
        }
        restoringLayout = false;
    }

    //a value for a row: "g:x" = column x of the Meter's grades, "m:grade" = your own version's grade from gradeLAB, else index.csv
    juce::String field(const RowRef& r, const juce::String& name) const {
        if (name.startsWith("h:")) { const auto* g = hits != nullptr ? hits->of(r.id) : nullptr; return g == nullptr ? juce::String() : name == "h:grade" ? juce::String(g->number) : juce::String(g->word()); }
        if (name.startsWith("m:")) { auto it = mine.find(r.id); return it == mine.end() ? juce::String() : it->second; }
        if (name.startsWith("g:")) {
            const juce::String& vid = gradeVersion;
            auto gt = grades.find(vid); auto rt = gradeRow.find(vid);
            if (gt == grades.end() || rt == gradeRow.end()) return {};
            auto it = rt->second.find(r.id);
            return it == rt->second.end() ? juce::String() : gt->second.get(it->second, name.substring(2));
        }
        return idx.get(r.row, name);
    }

    juce::String userValue(const juce::String& id, const juce::String& key) const {
        auto it = user.find(id);
        if (it == user.end()) return {};
        auto jt = it->second.find(key);
        return jt == it->second.end() ? juce::String() : jt->second;
    }

    juce::String display(const RowRef& r, const Column& c, bool& yours, bool& unsure) const {
        yours = false; unsure = false;
        if (c.editable) {
            const juce::String u = userValue(r.id, c.key);
            if (u.isNotEmpty()) {yours = true; return u;}
            if (c.custom) return {};
        }
        const juce::String v = field(r, c.base);
        switch (c.kind) {
            case Kind::Duration: {const int s = (int)std::lround(v.getDoubleValue()); return v.isEmpty() ? v : juce::String(s/60) + ":" + juce::String(s%60).paddedLeft('0', 2);}
            case Kind::Number: return (c.base == "lufs_integrated" || c.base == "peak_dbfs" || c.base == "true_peak_dbtp") && v.isNotEmpty() ? juce::String(v.getDoubleValue(), 1) : v;
            case Kind::Bpm: {
                if (v.isEmpty()) return {};
                unsure = idx.get(r.row, "bpm_confidence").getDoubleValue() < 0.3;
                return juce::String(juce::roundToInt(v.getDoubleValue())) + (unsure ? "?" : "");
            }
            case Kind::Key: unsure = v.isNotEmpty() && idx.get(r.row, "key_confidence").getDoubleValue() < 0.05; return v.isEmpty() ? v : v + (unsure ? "?" : "");
            case Kind::Grade: return v.isEmpty() && (c.base.startsWith("m:") ? mine.count(r.id) > 0 : isMeasured(r.id)) ? juce::String("1000+") : v; //no number = 1000 or worse; blank = not measured yet
            default: return v;
        }
    }
    bool isMeasured(const juce::String& id) const { auto g = gradeRow.find(gradeVersion); return g != gradeRow.end() && g->second.count(id) > 0; }

    //sort value: numbers sort as numbers, grades by the value behind them, blanks always last
    double sortNumber(const RowRef& r, const Column& c, bool& blank) const {
        juce::String v;
        if (c.editable && (v = userValue(r.id, c.key)).isNotEmpty()) {}
        else if (c.sortBase.isNotEmpty()) v = field(r, c.sortBase);
        else v = field(r, c.base);
        if (c.kind == Kind::Bonus) { //only 1-80 is shown, lower is better
            if (field(r, c.base).isEmpty()) {blank = true; return 0;}
        }
        v = v.trim().removeCharacters(",");
        blank = v.isEmpty() || !v.containsAnyOf("0123456789");
        return v.getDoubleValue();
    }

    void sortShown() {
        if (sortCol < 1 || sortCol > (int)cols.size()) return;
        const Column c = cols[(size_t)sortCol - 1];
        const bool numeric = c.kind != Kind::Text && c.kind != Kind::Key;
        //grades read best-first when sorted "forwards" (A before B, high authority before low, bonus 1 before 99)
        const bool higherFirst = c.kind == Kind::Grade || c.kind == Kind::Letter || c.kind == Kind::SubGrade;
        std::stable_sort(shown.begin(), shown.end(), [&](const RowRef& a, const RowRef& b) {
            if (c.kind == Kind::Grade) { //by the grade TEXT, like Chris's Finder column (GradeRank.h compareGradeText); ungraded always last; ties by name
                const juce::String pa = c.base.substring(0, 2);
                const int cmp = mdark::compareGradeTextDir(field(a, pa + "grade").toStdString(), field(b, pa + "grade").toStdString(), sortForwards);
                if (cmp != 0) return cmp < 0;
                return field(a, "file").compareNatural(field(b, "file")) < 0;
            }
            if (numeric) {
                bool ba = false, bb = false;
                const double va = sortNumber(a, c, ba), vb = sortNumber(b, c, bb);
                if (ba != bb) return bb; //blanks last
                if (ba) return false;
                if (va == vb) return field(a, "file").compareNatural(field(b, "file")) < 0;
                const bool less = higherFirst ? va > vb : va < vb;
                return sortForwards ? less : !less;
            }
            bool y, u;
            const juce::String sa = display(a, c, y, u), sb = display(b, c, y, u);
            if (sa.isEmpty() != sb.isEmpty()) return sb.isEmpty();
            const int cmp = sa.compareNatural(sb);
            if (cmp == 0) return field(a, "file").compareNatural(field(b, "file")) < 0;
            return sortForwards ? cmp < 0 : cmp > 0;
        });
    }

    void applyFilter() {
        std::set<juce::String> kept; { const auto rows = table.getSelectedRows(); for (int i = 0; i < rows.size(); ++i) if (rows[i] < (int)shown.size()) kept.insert(shown[(size_t)rows[i]].id); } //what was picked stays picked, wherever it goes
        const juce::String q = search.getText().trim();
        shown.clear();
        juce::StringArray words; words.addTokens(q, " ", "\"");
        std::set<juce::String> allowed; const bool restrictToLab = tableUsesFilters && filters.labUses;
        if (restrictToLab) allowed = labSet();
        for (auto& r : all) {
            bool ok = true;
            if (words.size()) {
                juce::String hay;
                bool y, u;
                for (auto& c : cols) hay << display(r, c, y, u) << " ";
                for (auto& w : words) if (w.isNotEmpty() && !hay.containsIgnoreCase(w)) ok = false;
            }
            if (ok && dupOnly && !dupOf.count(r.id)) ok = false;
            if (ok && tableUsesFilters && !passesFilters(r)) ok = false;
            if (ok && restrictToLab && !allowed.count(r.id)) ok = false;
            if (ok) shown.push_back(r);
        }
        sortShown();
        table.updateContent();
        { juce::SparseSet<int> rows; int next = -1; for (int i = 0; i < (int)shown.size(); ++i) { if (kept.count(shown[(size_t)i].id)) rows.addRange({i, i + 1}); if (shown[(size_t)i].id == nextId) next = i; }
          if (rows.size() > 0 || next < 0) table.setSelectedRows(rows, juce::dontSendNotification); else { nextId = {}; table.selectRow(next); } } //(after removing: the one below, so you can carry on)
        table.repaint();
        const size_t nf = filters.current.conditions.size();
        filterButton.setButtonText(nf == 0 ? juce::String("Filters...") : "Filters (" + juce::String((int)nf) + " on)...");
        filterButton.setColour(juce::TextButton::buttonColourId, nf == 0 && !filters.labUses ? kPanel : kSelect);
        applyButton.setButtonText(tableUsesFilters ? "Apply filters: on" : "Apply filters: off");
        applyButton.setColour(juce::TextButton::buttonColourId, tableUsesFilters ? kSelect : kPanel);
        countLabel.setText(juce::String((int)shown.size()) + (shown.size() == all.size() ? juce::String(" tracks") : " of " + juce::String((int)all.size()) + " tracks")
                           + (tableUsesFilters && (nf > 0 || filters.labUses) ? juce::String("  (filters on)") : juce::String()), juce::dontSendNotification);
        selectedRowsChanged(table.getSelectedRow());
        const int nd = (int)dupOf.size();
        dupButton.setVisible(nd > 0 || dupOnly);
        dupButton.setButtonText(dupOnly ? "Show all tracks" : juce::String(nd) + " possible duplicate" + (nd == 1 ? "" : "s"));
        dupButton.setColour(juce::TextButton::buttonColourId, dupOnly ? kSelect : juce::Colour(110, 30, 30));
        int extra = 0; for (auto& r : shown) { const auto d = copies.find(r.id); extra += d != copies.end() && d->second.kind == 1; } extrasButton.setVisible(dupOnly && extra > 0 && !removing); extrasButton.setButtonText(extra == 1 ? juce::String("Remove the extra...") : "Remove the " + juce::String(extra) + " extras..."); extrasButton.setColour(juce::TextButton::buttonColourId, juce::Colour(110, 30, 30));
    }

    juce::String shortName(const juce::String& vid) const {
        if (auto* v = mdark::findMeterVersion(vid.toStdString())) return juce::String(v->version);
        return vid;
    }
    void refreshVersionBoxes() {
        if (gradeVersion.isEmpty()) {
            gradeVersion = mdark::Library::versionIds().back();
            if (auto lib = getLibrary ? getLibrary() : nullptr) matched = juce::JSON::parse(lib->folder.getChildFile("view.json")).getProperty("level", "matched").toString() != "file";
        }
        levelBox.setSelectedId(matched ? 1 : 2, juce::dontSendNotification);
        gradeLabel.setText("Meter " + shortName(gradeVersion) + " grades,", juce::dontSendNotification);
    }
    void saveVersions() {
        auto lib = getLibrary ? getLibrary() : nullptr;
        if (lib == nullptr) return;
        const juce::File f = lib->folder.getChildFile("view.json");
        juce::var j = juce::JSON::parse(f);
        if (!j.isObject()) j = juce::var(new juce::DynamicObject());
        j.getDynamicObject()->setProperty("level", matched ? "matched" : "file");
        f.replaceWithText(juce::JSON::toString(j));
    }

    void readMine(mdark::Library& lib) {
        const juce::File f = lib.folder.getChildFile("my-grades.csv"); mineRead = f.getLastModificationTime(); mine.clear();
        mdark::Table t; if (t.load(f)) for (size_t r = 0; r < t.rows.size(); ++r) mine[t.get(r, "id")] = t.get(r, "grade");
    }

    //POSSIBLE DUPLICATES (red rows): the same name, ignoring brackets like "(2012 Remaster)", within 2 s of the same length and not by clearly different artists.
    //The LABs' "one copy of each song" also takes a single edit and an album version as one song. See SameSong.h.
    void findDuplicates() {
        dupOf.clear(); songPairs.clear();
        std::vector<mdark::SongInfo> songs(idx.rows.size());
        for (size_t r = 0; r < songs.size(); ++r) { const juce::String id = idx.get(r, "id"); juce::String a = userValue(id, "artist"); if (a.isEmpty()) a = idx.get(r, "artist"); songs[r] = {idx.get(r, "file"), a, idx.get(r, "duration_s").getDoubleValue(), userValue(id, "not_duplicate") == "1"}; }
        const auto red = mdark::findCopies(songs, false); rankCopies(red);
        for (auto& p : red) {
            auto addTo = [&](size_t x, size_t y) {juce::String& s2 = dupOf[idx.get(x, "id")]; if (s2.isNotEmpty()) s2 << ", "; s2 << songs[y].file;};
            addTo(p.first, p.second); addTo(p.second, p.first);
        }
        songPairs = mdark::findCopies(songs, true);
    }

    //WHICH COPY TO KEEP (his rule, 1 Jan 2027). Copies within 1 dB of each other in loudness are the same master: the best one is measured, has the higher sample rate and the plainer name; the others are extra.
    //Further apart they are different masters (a loud remaster is often the one with the higher sample rate): each keeps its own best copy, and which master stays is never chosen for him.
    struct Copy { int kind = 0; juce::String best; }; //0 the best copy, 1 extra (best = the one that stays), 2 the best of one of several masters
    std::map<juce::String, Copy> copies;
    void rankCopies(const std::vector<std::pair<size_t, size_t>>& red) {
        copies.clear(); std::map<size_t, size_t> up; std::function<size_t(size_t)> find = [&](size_t x) { auto& p = up.try_emplace(x, x).first->second; return p == x ? x : p = find(p); }; for (auto& p : red) { const size_t a = find(p.first), b = find(p.second); up[a] = b; }
        std::map<size_t, std::vector<size_t>> groups; for (auto& p : up) groups[find(p.first)].push_back(p.first);
        auto loud = [&](size_t r) { const auto v = idx.get(r, "lufs_integrated"); return v.containsAnyOf("0123456789") ? v.getDoubleValue() : 0.0; };
        auto better = [&](size_t a, size_t b) {
            const bool ma = isMeasured(idx.get(a, "id")), mb = isMeasured(idx.get(b, "id")); if (ma != mb) return ma; const double ra = idx.get(a, "sample_rate").getDoubleValue(), rb = idx.get(b, "sample_rate").getDoubleValue(); if (ra != rb) return ra > rb;
            const juce::String fa = idx.get(a, "file"), fb = idx.get(b, "file"); if (fa.length() != fb.length()) return fa.length() < fb.length(); return idx.get(a, "id") < idx.get(b, "id"); };
        for (auto& g : groups) {
            auto& v = g.second; std::sort(v.begin(), v.end(), [&](size_t a, size_t b) { return loud(a) < loud(b); }); std::vector<std::vector<size_t>> masters; for (size_t r : v) { if (masters.empty() || loud(r) - loud(masters.back().front()) >= 1.0) masters.push_back({}); masters.back().push_back(r); }
            for (auto& m : masters) { const size_t best = *std::min_element(m.begin(), m.end(), better); for (size_t r : m) copies[idx.get(r, "id")] = {r != best ? 1 : masters.size() > 1 ? 2 : 0, idx.get(best, "id")}; }
        }
    }

    //---- filters
    std::vector<FilterField> filterFields() const {
        std::vector<FilterField> f;
        f.push_back({"copy", "Copy (best, extra, different master)", 0});
        f.push_back({"folder", "Folder (where the file is)", 0});
        f.push_back({"rate", "Sample rate (Hz)", 1});
        for (auto& c : cols) {
            if (c.key == "dir" || c.key == "added") continue;
            int type = 0;
            if (c.kind == Kind::Number || c.kind == Kind::Duration || c.kind == Kind::Bpm) type = 1;
            else if (c.kind == Kind::SubGrade) type = 3; //ranked letters (see GradeRank.h)
            else if (c.kind == Kind::Letter) type = 4;
            else if (c.kind == Kind::Bonus) type = 5;
            juce::String label = c.header;
            if (c.kind == Kind::Duration) label = "Length (seconds, or m:ss)";
            f.push_back({c.key, label, type});
        }
        if (!versionHasLetters(gradeVersion)) { //the grade is one number: it filters like the old bonus number. The letter fields stay listed (a saved filter may use them) but are not applied
            f.push_back({"bonus", "Grade number", 5});
            for (auto& c : filters.current.conditions) for (auto& p : {std::pair<const char*, const char*>{"letter", "Letter"}, {"authority", "Authority"}, {"power", "Power"}, {"detail", "Detail"}})
                if (c.field == p.first && std::none_of(f.begin(), f.end(), [&](const FilterField& x) { return x.key == p.first; })) f.push_back({p.first, juce::String(p.second) + " (not used any more)", juce::String(p.first) == "letter" ? 4 : 3});
        }
        return f;
    }
    juce::String filterValue(const RowRef& r, const juce::String& key) const {
        if (key == "folder") return juce::File(idx.get(r.row, "source_path")).getParentDirectory().getFullPathName();
        if (key == "rate") return idx.get(r.row, "sample_rate");
        if (key == "copy") { const auto d = copies.find(r.id); return d == copies.end() ? juce::String() : juce::String(d->second.kind == 0 ? "best" : d->second.kind == 1 ? "extra" : "different master"); }
        if (key == "letter" || key == "bonus" || isGradePart(key)) return field(r, "g:" + key); //the grade part as shown (a letter), ranked by the filter
        for (auto& c : cols) if (c.key == key) {
            bool y, u;
            if (c.editable) {const juce::String uv = userValue(r.id, c.key); if (uv.isNotEmpty()) return uv;}
            if (c.kind == Kind::Bonus) return field(r, c.base);
            if (c.sortBase.isNotEmpty()) return field(r, c.sortBase);
            if (c.kind == Kind::Duration) return field(r, c.base);
            return display(r, c, y, u);
        }
        return {};
    }
    static bool isGradePart(const juce::String& key) { return key == "letter" || key == "authority" || key == "power" || key == "detail"; }
    bool passesFilters(const RowRef& r) const {
        if (filters.current.conditions.empty()) return true;
        const auto fields = filterFieldsCached();
        for (auto& c : filters.current.conditions) {
            if (isGradePart(c.field) && !versionHasLetters(gradeVersion)) continue; //this Meter version has no letters: such a condition would hide every track
            int type = 0;
            for (auto& f : fields) if (f.key == c.field) type = f.type;
            if (!conditionPasses(c, type, filterValue(r, c.field))) return false;
        }
        return true;
    }
    const std::vector<FilterField>& filterFieldsCached() const {
        if (fieldCacheCols != cols.size() || fieldCache.empty()) {fieldCache = filterFields(); fieldCacheCols = cols.size();}
        return fieldCache;
    }
    mutable std::vector<FilterField> fieldCache; mutable size_t fieldCacheCols = 0;

    //The tracks a LAB uses. forGrade = gradeLAB: always one copy of each song, so nothing counts twice; the filter and the exclusions only when you switched them on.
    //left (optional) is told how many were left out and why.
    struct LeftOut { int filtered = 0, length = 0, quiet = 0, copies = 0, unmeasured = 0, total = 0; };
    std::set<juce::String> labSet(bool forGrade = false, LeftOut* left = nullptr, bool noFilters = false) const {
        const bool filterOn = !noFilters && (!forGrade || filters.labUses); const auto& f = filters.current; LeftOut n; n.total = (int)all.size();
        const auto gr = gradeRow.find(gradeVersion);
        auto measured = [&](const RowRef& r) { return gr != gradeRow.end() && gr->second.count(r.id) > 0; }; //a grade of 1000 or worse is shown as nothing, but the track IS measured
        std::vector<size_t> keep; //indexes into `all`
        for (size_t i = 0; i < all.size(); ++i) {
            const RowRef& r = all[i]; const bool has = measured(r); n.unmeasured += !has;
            if (forGrade && !has) continue;
            if (filterOn) {
                if (!passesFilters(r)) {++n.filtered; continue;}
                const double dur = idx.get(r.row, "duration_s").getDoubleValue();
                const juce::String lufs = idx.get(r.row, "lufs_integrated");
                if ((f.excShort && dur < 60.0) || (f.excLong && dur > 600.0)) {++n.length; continue;}
                if (f.excQuiet && lufs.isNotEmpty() && lufs.getDoubleValue() < -25.0) {++n.quiet; continue;}
                if (f.excNoGrade && !has) continue;
            }
            keep.push_back(i);
        }
        std::set<juce::String> out;
        std::vector<char> drop(all.size(), 0);
        if (forGrade || f.oneCopy) {
            //groups of the same song (rows linked by songPairs), keep the best of each group
            std::vector<size_t> parent(idx.rows.size()); for (size_t i = 0; i < parent.size(); ++i) parent[i] = i;
            auto find = [&](size_t x) {while (parent[x] != x) {parent[x] = parent[parent[x]]; x = parent[x];} return x;};
            for (auto& p : songPairs) if (p.first < parent.size() && p.second < parent.size()) parent[find(p.first)] = find(p.second);
            juce::String chartKey; for (auto& c : custom) if (c.name == "Chart best") chartKey = c.key;
            std::map<size_t, size_t> best; //group -> index into `all` of the copy to keep
            auto better = [&](size_t a, size_t b) { //is `a` a better copy than `b`? measured first, then the one with a chart position, then the higher sample rate
                const bool ma = measured(all[a]), mb = measured(all[b]); if (ma != mb) return ma;
                const bool ca = chartKey.isNotEmpty() && userValue(all[a].id, chartKey).isNotEmpty(), cb = chartKey.isNotEmpty() && userValue(all[b].id, chartKey).isNotEmpty(); if (ca != cb) return ca;
                const double ra = idx.get(all[a].row, "sample_rate").getDoubleValue(), rb = idx.get(all[b].row, "sample_rate").getDoubleValue();
                if (ra != rb) return ra > rb;
                const juce::String fa = idx.get(all[a].row, "file"), fb = idx.get(all[b].row, "file"); if (fa.length() != fb.length()) return fa.length() < fb.length(); //the plain name before "(2015 Remaster)"
                return fa.compareIgnoreCase(fb) < 0;
            };
            for (size_t i : keep) {
                const size_t g = find(all[i].row);
                auto it = best.find(g);
                if (it == best.end()) best[g] = i; else if (better(i, it->second)) it->second = i;
            }
            for (size_t i : keep) if (best[find(all[i].row)] != i) {drop[i] = 1; ++n.copies;}
        }
        for (size_t i : keep) if (!drop[i]) out.insert(all[i].id);
        if (left != nullptr) *left = n;
        return out;
    }
    juce::String filterCounts() const {
        return juce::String((int)shown.size()) + " of " + juce::String((int)all.size()) + " tracks in the list.   hintLAB would use " + juce::String((int)labSet().size()) + " tracks"
               + (filters.labUses ? "." : " (switched off: hintLAB uses every track, gradeLAB one copy of each song).");
    }
    void filtersChanged() {
        if (auto lib = getLibrary ? getLibrary() : nullptr) filters.save(lib->folder);
        ++filterGen;
        applyFilter();
    }
    void openFilters() {
        if (filterWindow != nullptr) {filterWindow->toFront(true); return;}
        auto* p = new FilterPanel();
        p->store = &filters; p->fields = filterFieldsCached();
        p->valuesFor = [this](const juce::String& key) {
            std::set<juce::String> vals;
            for (auto& r : all) {const juce::String v = filterValue(r, key); if (v.isNotEmpty()) vals.insert(v);}
            juce::StringArray a; for (auto& v : vals) a.add(v);
            return a;
        };
        p->counts = [this] {return filterCounts();};
        p->changed = [this] {filtersChanged();};
        p->attach();
        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned(p); o.dialogTitle = "Filters"; o.dialogBackgroundColour = kBg; o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true; o.resizable = false; o.componentToCentreAround = this;
        filterWindow = o.launchAsync();
    }

    void showHowToRead() {
        const juce::String t =
            "THE GRADE is one number: 1 is best, 1000+ = off the end of the scale, blank = not measured yet. It is good when the three meters (foundation, punch, tone) stay balanced\n"
            "while their black lines are strong, when the score keeps climbing, and when the strong moments come at many different energy levels.\n\n"
            "MY GRADE: the same with your own settings from gradeLAB. The column appears after you press \"Re-score library\" there; tracks added since then are\n"
            "blank until you press it again. Re-scoring with Chris's settings takes the column away.\n\n"
            "LEVEL-MATCHED (the box at the top): every track is graded as if its own recent peaks sat at -1 dBFS, so the same music gets the same grade\n"
            "however loud the file is. \"As the file is\" shows what Chris's Meter gives the file at its own volume; those grades move with the level.\n\n"
            "DIRECTIONS says which meter is furthest behind (+) and furthest ahead (-), e.g.  slew +, peak -,  most of the time during the loud parts.\n\n"
            "RED ROWS may be the same song twice: the same name (ignoring brackets like \"(2012 Remaster)\") and length, and not by different artists.";
        auto* w = new juce::AlertWindow("How to read a grade", {}, juce::MessageBoxIconType::NoIcon, this);
        auto* ed = new juce::TextEditor();
        ed->setMultiLine(true); ed->setReadOnly(true); ed->setText(t); ed->setSize(720, 420);
        ed->setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
        w->addCustomComponent(ed);
        w->addButton("Close", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        w->enterModalState(true, juce::ModalCallbackFunction::create([ed](int) { delete ed; }), true);
    }

    const RowRef* selectedRow() const {
        const int r = table.getSelectedRow();
        return (r >= 0 && r < (int)shown.size()) ? &shown[(size_t)r] : nullptr;
    }

    void edited(int row, int colId, const juce::String& text) {
        if (row < 0 || row >= (int)shown.size() || colId < 1 || colId > (int)cols.size()) return;
        auto lib = getLibrary ? getLibrary() : nullptr;
        if (lib == nullptr) return;
        const Column& c = cols[(size_t)colId - 1];
        juce::String v = text.trim();
        if (!c.custom && v == idx.get(shown[(size_t)row].row, c.base)) v = {}; //typing the measured value back = no override
        lib->setUserValue(shown[(size_t)row].id, c.key, v);
        reload();
    }

    void revealTrack(const RowRef& r) {
        const juce::File src(idx.get(r.row, "source_path"));
        if (src.existsAsFile()) src.revealToUser();
        else if (auto lib = getLibrary ? getLibrary() : nullptr) lib->folder.getChildFile("tracks").getChildFile(r.id + ".meta.json").revealToUser();
    }

    void showDetails(const RowRef& r) {
        juce::String t;
        bool y, u;
        for (auto& c : cols) {const auto v = display(r, c, y, u); if (v.isNotEmpty()) t << c.header << ":  " << v << (y ? "   (yours)" : "") << "\n";}
        auto newestFirst = mdark::Library::versionIds(); std::reverse(newestFirst.begin(), newestFirst.end());
        for (auto& v : newestFirst) {
            auto gt = grades.find(v); auto rt = gradeRow.find(v);
            if (gt == grades.end() || rt == gradeRow.end()) continue;
            auto it = rt->second.find(r.id);
            if (it == rt->second.end()) {t << "\nMeter " << shortName(v) << ":  not scored yet"; continue;}
            const auto& g = gt->second; const size_t gr = it->second;
            if (!versionHasLetters(v)) { const juce::String gd = g.get(gr, "grade"); t << "\nMeter " << shortName(v) << ":  " << (gd.isEmpty() ? juce::String("no number (1000 or worse)") : gd) << "\n      " << g.get(gr, "directions_main") << " most of the loud parts, '" << g.get(gr, "directions_end") << "' at the end"; continue; }
            t << "\nMeter " << shortName(v) << ":  " << g.get(gr, "grade") << "    authority / power / detail values " << g.get(gr, "authority_value") << " / "
              << g.get(gr, "power_value") << " / " << g.get(gr, "detail_value") << "    letter value " << g.get(gr, "letter_value") << "    bonus value " << g.get(gr, "bonus_value")
              << "\n      directions: " << g.get(gr, "directions_main") << " most of the loud parts, '" << g.get(gr, "directions_end") << "' at the end";
        }
        if (dupOf.count(r.id)) t << "\n\nPOSSIBLE DUPLICATE of: " << dupOf.at(r.id);
        t << "\nBPM estimate:  " << idx.get(r.row, "bpm_est") << "  (confidence " << idx.get(r.row, "bpm_confidence") << ")";
        t << "\nkey estimate:  " << idx.get(r.row, "key_est") << "  (confidence " << idx.get(r.row, "key_confidence") << ")";
        t << "\n" << idx.get(r.row, "sample_rate") << " Hz, " << idx.get(r.row, "bits") << " bit, " << idx.get(r.row, "channels") << " ch" << (idx.get(r.row, "lossy") == "yes" ? ", LOSSY" : "");
        t << "\ncapture version " << idx.get(r.row, "capture_version") << ",  id " << r.id;
        t << "\n" << idx.get(r.row, "source_path");
        auto* w = new juce::AlertWindow(idx.get(r.row, "file"), {}, juce::MessageBoxIconType::NoIcon, this);
        auto* ed = new juce::TextEditor();
        ed->setMultiLine(true); ed->setReadOnly(true); ed->setText(t); ed->setSize(560, 380);
        ed->setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
        w->addCustomComponent(ed);
        w->addButton("Show file", 1);
        if (dupOf.count(r.id)) w->addButton("Not a duplicate", 2);
        w->addButton("Close", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        const RowRef copy = r;
        w->enterModalState(true, juce::ModalCallbackFunction::create([this, copy, ed](int result) {
            if (result == 1) revealTrack(copy);
            if (result == 2) if (auto lib = getLibrary()) {lib->setUserValue(copy.id, "not_duplicate", "1"); reload();}
            delete ed;
        }), true);
    }

    void addColumnDialog() {
        auto* w = new juce::AlertWindow("Add a column", "A column of your own, for example Streams, Sales, Chart peak, Notes.", juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor("name", "", "Column name");
        w->addComboBox("type", {"Numbers (sorts as numbers)", "Text"}, "Holds");
        w->addButton("Add", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int result) {
            if (result != 1) return;
            const auto name = w->getTextEditorContents("name").trim();
            if (name.isEmpty()) return;
            if (auto lib = getLibrary()) {lib->addCustomColumn(name, w->getComboBoxComponent("type")->getSelectedItemIndex() == 0); reload();}
        }), true);
    }

    void columnsMenu() {
        juce::PopupMenu m;
        if (custom.empty()) m.addItem(-1, "No columns of yours yet (use Add column)", false);
        for (int i = 0; i < (int)custom.size(); ++i) {
            juce::PopupMenu sub;
            sub.addItem(1000 + i, "Rename...");
            sub.addItem(2000 + i, "Remove (deletes its values)");
            m.addSubMenu(custom[(size_t)i].name + (custom[(size_t)i].numeric ? "  (numbers)" : "  (text)"), sub);
        }
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&columnsButton), [this](int id) {
            if (id >= 1000 && id < 1000 + (int)custom.size()) renameDialog(custom[(size_t)id - 1000]);
            if (id >= 2000 && id < 2000 + (int)custom.size()) removeColumnDialog(custom[(size_t)id - 2000]);
        });
    }
    void renameDialog(const mdark::CustomColumn c) {
        auto* w = new juce::AlertWindow("Rename column", {}, juce::MessageBoxIconType::NoIcon, this);
        w->addTextEditor("name", c.name, "New name");
        w->addButton("Rename", 1, juce::KeyPress(juce::KeyPress::returnKey)); w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        w->enterModalState(true, juce::ModalCallbackFunction::create([this, w, c](int result) {
            const auto name = w->getTextEditorContents("name").trim();
            if (result == 1 && name.isNotEmpty()) if (auto lib = getLibrary()) {lib->renameCustomColumn(c.key, name); reload();}
        }), true);
    }
    void removeColumnDialog(const mdark::CustomColumn c) {
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::WarningIcon, "Remove column", "Remove \"" + c.name + "\" and all the values in it?", "Remove", "Cancel", this,
            juce::ModalCallbackFunction::create([this, c](int result) { if (result == 1) if (auto lib = getLibrary()) {lib->removeCustomColumn(c.key); reload();} }));
    }
    void importDialog() {
        chooser = std::make_unique<juce::FileChooser>("Import values from a CSV (needs a \"file\" column)", juce::File(), "*.csv;*.txt");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (!f.existsAsFile()) return;
            if (auto lib = getLibrary()) {
                const auto report = lib->importCsv(f);
                reload();
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Import", report, "OK", this);
            }
        });
    }
    //---- removing: one or many, in one go, always after one question. The audio files are never touched.
    std::vector<juce::String> selectedIds() const { std::vector<juce::String> v; const auto rows = table.getSelectedRows(); for (int i = 0; i < rows.size(); ++i) if (rows[i] < (int)shown.size()) v.push_back(shown[(size_t)rows[i]].id); return v; }
    void removeSelected() { askToRemove(selectedIds()); }
    juce::String about(const juce::String& id) const { //"Out of Space (96 kHz, -8.5 LUFS, in jens playlist)"
        const int r = idx.findRow("id", id); if (r < 0) return id; const size_t q = (size_t)r; const auto rate = idx.get(q, "sample_rate").getDoubleValue(); const auto loud = idx.get(q, "lufs_integrated"), dir = juce::File(idx.get(q, "source_path")).getParentDirectory().getFileName(); juce::StringArray what;
        if (rate > 0) what.add(juce::String(rate/1000.0, 1).replace(".0", "") + " kHz"); if (loud.isNotEmpty()) what.add(juce::String(loud.getDoubleValue(), 1) + " LUFS"); if (dir.isNotEmpty()) what.add("in " + dir); return idx.get(q, "file").upToLastOccurrenceOf(".", false, false) + (what.isEmpty() ? juce::String() : " (" + what.joinIntoString(", ") + ")");
    }
    juce::String listed(const std::vector<juce::String>& ids, size_t most = 6) const { juce::String t; for (size_t i = 0; i < ids.size() && i < most; ++i) t << "   " << about(ids[i]) << "\n"; if (ids.size() > most) t << "   and " << juce::String((int)(ids.size() - most)) << " more\n"; return t; }
    std::vector<juce::String> extrasOf(const std::vector<juce::String>& ids) const { //the extra copies of these songs (of the same master)
        std::set<juce::String> best; for (auto& id : ids) { const auto d = copies.find(id); if (d != copies.end()) best.insert(d->second.best); } std::vector<juce::String> v; for (auto& c : copies) if (c.second.kind == 1 && best.count(c.second.best)) v.push_back(c.first); return v;
    }
    void removeExtras() {
        std::vector<juce::String> ids; std::set<juce::String> songs; for (auto& r : shown) { const auto d = copies.find(r.id); if (d != copies.end() && d->second.kind == 1) { ids.push_back(r.id); songs.insert(d->second.best); } } if (ids.empty() || removing) return;
        juce::Component::SafePointer<LibraryView> sp(this);
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::WarningIcon, "Remove the extra copies", "Remove " + juce::String((int)ids.size()) + (ids.size() == 1 ? " extra copy" : " extra copies") + " of " + juce::String((int)songs.size()) + (songs.size() == 1 ? " song" : " songs") + " from the library and keep the best copy of each?\n\n" + listed(ids) + "\nValues of yours that only an extra copy has go to the one that stays. The audio files themselves are not touched.", "Remove", "Cancel", this,
            juce::ModalCallbackFunction::create([sp, ids](int r) { if (r == 1 && sp != nullptr) sp->removeNow(ids); }));
    }
    bool removing = false; juce::String nextId;
public:
    void askToRemove(std::vector<juce::String> ids) {
        if (ids.empty() || removing) return; juce::Component::SafePointer<LibraryView> sp(this); const juce::String note = "\nThe captured data and your values go with it. The audio files themselves are not touched."; const int n = (int)ids.size();
        const auto extras = extrasOf(ids); std::set<juce::String> picked(ids.begin(), ids.end()); const bool same = std::set<juce::String>(extras.begin(), extras.end()) == picked;
        if (!extras.empty() && !same) { //red ones: keep the best copy, or exactly what was picked
            std::set<juce::String> stay; for (auto& e : extras) stay.insert(copies.at(e).best); const std::vector<juce::String> stays(stay.begin(), stay.end());
            juce::AlertWindow::showYesNoCancelBox(juce::MessageBoxIconType::WarningIcon, "Remove from library", juce::String(stays.size() == 1 ? "This song is in your library more than once.\n\nThe best copy:\n" : "These songs are in your library more than once.\n\nThe best copies:\n") + listed(stays, 4) + "\nExtra:\n" + listed(extras, 4) + (n == 1 ? "\nYou picked:\n" + listed(ids) : "\nYou picked " + juce::String(n) + " tracks.\n") + note,
                "Keep the best, remove the " + juce::String(extras.size() == 1 ? "extra" : juce::String((int)extras.size()) + " extras"), n == 1 ? juce::String("Remove the one I picked") : "Remove the " + juce::String(n) + " I picked", "Cancel", this,
                juce::ModalCallbackFunction::create([sp, ids, extras](int r) { if (sp != nullptr && r != 0) sp->removeNow(r == 1 ? extras : ids); })); return;
        }
        juce::String text = n == 1 ? "Remove this track from the library?\n\n" + listed(ids) : "Remove " + juce::String(n) + " tracks from the library?\n\n" + listed(ids);
        if (same) { std::set<juce::String> stay; for (auto& e : extras) stay.insert(copies.at(e).best); text << "\nStays:\n" << listed({stay.begin(), stay.end()}, 4); } else if (n == 1) if (const auto d = copies.find(ids[0]); d != copies.end() && d->second.kind == 2) { std::vector<juce::String> others; const auto names = dupOf.find(ids[0]); for (auto& c : copies) if (c.first != ids[0] && c.second.kind == 2 && names != dupOf.end() && sameSong(ids[0], c.first)) others.push_back(c.first); text << "\nA different master of it stays:\n" << listed(others, 4); }
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::WarningIcon, "Remove from library", text + note, n == 1 ? juce::String("Remove") : "Remove " + juce::String(n), "Cancel", this, juce::ModalCallbackFunction::create([sp, ids](int r) { if (r == 1 && sp != nullptr) sp->removeNow(ids); }));
    }
    void removeNow(const std::vector<juce::String>& ids) {
        auto lib = getLibrary ? getLibrary() : nullptr; if (lib == nullptr || ids.empty() || removing) return; removing = true; const std::set<juce::String> gone(ids.begin(), ids.end());
        { int last = -1; for (int i = 0; i < (int)shown.size(); ++i) if (gone.count(shown[(size_t)i].id)) last = i; nextId = {}; for (int i = last + 1; i < (int)shown.size() && nextId.isEmpty(); ++i) if (!gone.count(shown[(size_t)i].id)) nextId = shown[(size_t)i].id; for (int i = last - 1; i >= 0 && nextId.isEmpty(); --i) if (!gone.count(shown[(size_t)i].id)) nextId = shown[(size_t)i].id; }
        std::vector<mdark::Library::UserEdit> carry; std::set<juce::String> given; //your values that only the copy that goes has (a Chart score, an artist you typed)
        for (auto& id : ids) { const auto d = copies.find(id); if (d == copies.end() || d->second.kind != 1 || gone.count(d->second.best)) continue; const auto u = user.find(id); if (u != user.end()) for (auto& kv : u->second) if (kv.first != "not_duplicate" && kv.first != "source" && kv.second.isNotEmpty() && userValue(d->second.best, kv.first).isEmpty() && given.insert(d->second.best + "|" + kv.first).second) carry.push_back({d->second.best, kv.first, kv.second}); }
        countLabel.setText("Removing " + juce::String((int)ids.size()) + " ...", juce::dontSendNotification); juce::Component::SafePointer<LibraryView> sp(this);
        juce::Thread::launch([lib, ids, carry, sp] { if (!carry.empty()) lib->setUserValues(carry); lib->removeTracks(ids); juce::MessageManager::callAsync([sp] { if (sp != nullptr) { sp->removing = false; sp->reload(); } }); });
    }
    bool sameSong(const juce::String& a, const juce::String& b) const { const int x = idx.findRow("id", a), y = idx.findRow("id", b); for (auto& p : songPairs) if (((int)p.first == x && (int)p.second == y) || ((int)p.first == y && (int)p.second == x)) return true; return false; }
private:

    TrackPlayer& audio; PlayStrip strip; juce::TextButton extrasButton;
    juce::TableListBox table;
    juce::TextEditor search;
    juce::TextButton addColumnButton{"Add column..."}, columnsButton{"Your columns..."}, importButton{"Import CSV..."}, showButton{"Show file"}, removeButton{"Remove..."};
    juce::Label countLabel;
public:
    int reserveRight = 0; //pixels at the top-right kept free for the Library tab's toggle button
private:
    juce::Rectangle<int> hint;
    std::unique_ptr<juce::FileChooser> chooser;
    mdark::Table idx;
    std::map<juce::String, mdark::Table> grades;                       //Meter version -> its grades
    std::map<juce::String, std::map<juce::String, size_t>> gradeRow; //Meter version -> track id -> row in its grades
    juce::String gradeVersion;                                       //the newest Meter version
    std::map<juce::String, juce::String> mine; juce::Time mineRead;  //track id -> its grade with your own settings (my-grades.csv, written by gradeLAB)
    std::map<juce::String, juce::String> dupOf;                      //track id -> the file names it may duplicate
    bool dupOnly = false;
    juce::ComboBox levelBox;
    juce::TextButton filterButton{"Filters..."}, applyButton{"Apply filters"}, tagFillButton{"Fill missing tags..."};
    bool tableUsesFilters = true; //the Full table shows the same tracks as the Overview and the LABs (the filters, the exclusions, one copy of each song)
    bool matched = true;                                                 //level-matched grades (the default) or as the file is
    FilterStore filters;
    int filterGen = 0, tracksGen = 0;
    std::vector<std::pair<size_t, size_t>> songPairs;                  //rows of index.csv that are the same song
    juce::Component::SafePointer<juce::DialogWindow> filterWindow;
    static constexpr int gradeRate = 96000; //every track is shown as read after conversion to 96 kHz (the meterDARK plugin's default anchor rate); a track not rescanned yet shows its own readings
    const void* rateLoadedFor = nullptr;
    juce::Label gradeLabel;
    juce::TextButton dupButton, howButton{"How to read a grade"};
    std::map<juce::String, std::map<juce::String, juce::String>> user;
    std::vector<mdark::CustomColumn> custom;
    std::vector<Column> cols;
    juce::StringArray colKeys;
    std::vector<RowRef> all, shown;
    int sortCol = 0; bool sortForwards = true;
    uint64_t lastSeq = 0; const void* lastStore = nullptr; juce::uint32 lastReloadMs = 0;
    bool restoringLayout = false;
    struct HeaderWatcher : public juce::TableHeaderComponent::Listener {
        LibraryView& v; explicit HeaderWatcher(LibraryView& o) : v(o) {}
        void tableColumnsChanged(juce::TableHeaderComponent*) override { v.columnsChangedOrResized(); }
        void tableColumnsResized(juce::TableHeaderComponent*) override { v.columnsChangedOrResized(); }
        void tableSortOrderChanged(juce::TableHeaderComponent*) override {}
    } headerWatcher{*this};
};

//=============================================================================================== "Lab"
//a shared record's name: the name it was exported with, else artist - title, else a short id (packs from before 22 Oct 2026 have no names)
static juce::String sharedRecordName(const mdark::LeanRecord& rec, const juce::String& id) {
    const juce::String n = juce::String(rec.get("name")), artist = juce::String(rec.get("artist")), title = juce::String(rec.get("title"));
    if (n.isNotEmpty()) return n;
    if (title.isNotEmpty()) return artist.isNotEmpty() ? artist + " - " + title : title;
    return "Shared track " + id.substring(0, 6);
}
#include "ShapeView.inc"
#include "LabView.inc"
#include "GlanceView.inc"

//=============================================================================================== the window
class MainComponent : public juce::Component {
public:
    explicit MainComponent(const juce::File& overrideFolder = {}) {
        juce::PropertiesFile::Options o; o.applicationName = "meterDARK Analyser"; o.filenameSuffix = ".settings"; o.folderName = "meterDARK";
        settings = std::make_unique<juce::PropertiesFile>(o);
        setFolder(overrideFolder != juce::File() ? overrideFolder : juce::File(settings->getValue("library", defaultLibrary().getFullPathName())));
        worker.log = [this](const juce::String& l) { addPanel.log(l); };
        worker.status = [this](int d, int t, double p, const juce::String& n) { addPanel.setStatus(d, t, p, n); };
        worker.startThread();
        addPanel.onFiles = [this](const juce::Array<juce::File>& f) { worker.add(f); };
        addPanel.onOpenFolder = [this] { folder.createDirectory(); folder.startAsProcess(); };
        addPanel.onChangeFolder = [this] { chooseLibrary(); };
        addPanel.onRescan = [this] {
            const int n = library != nullptr ? library->tracksNeedingRescan() : 0;
            if (n == 0) {juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Rescan library", "Every track in the library was scanned by this version already.", "OK", this); return;}
            juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, "Rescan library",
                juce::String(n) + " tracks were scanned by an older version. Rescanning reads each one's audio file again (from where it was when you added it) and adds the readings "
                "at 44.1 kHz and 96 kHz. Your own values (artist, BPM, your columns) are not touched. A track whose file cannot be found is left as it is.\n\n"
                "It runs on several cores and keeps every finished track straight away, so you can close the app and carry on later. Start now?", "Rescan", "Cancel", this,
                juce::ModalCallbackFunction::create([this](int r) { if (r == 1) worker.startRescan(); }));
        };
        addPanel.onCleanUp = [this] { cleanUp(false); };
        hits.getStore = [this] { return store; }; hits.getLibrary = [this] { return library; };
        libraryView.hits = &hits; gradeLabView.hits = &hits; libraryTab.glance.hits = &hits;
        libraryView.getLibrary = [this] { return library; };
        libraryView.getStore = [this] { return store; };
        labView.getLibrary = [this] { return library; };
        labView.getStore = [this] { return store; };
        labView.getMatched = [this] { return libraryView.levelMatched(); };
        labView.getAllowed = [this] { return libraryView.labIds(); };
        labView.getTracksGen = [this] { return libraryView.tracksGeneration(); };
        labView.getFilterGen = [this] { return libraryView.filterGeneration(); };
        tabs.addTab("Add tracks", kBg, &addPanel, false);
        libraryTab.glance.getLibrary = [this] { return library; };
        libraryTab.glance.getStore = [this] { return store; };
        libraryTab.glance.getGradeVersion = [this] { return libraryView.gradeVersionId(); };
        libraryTab.glance.getMatched = [this] { return libraryView.levelMatched(); };
        libraryTab.glance.getAllowed = [this] { return libraryView.labIds(); };
        libraryTab.glance.getFilterGen = [this] { return libraryView.filterGeneration(); };
        tabs.addTab("Library", kBg, &libraryTab, false);
        tabs.addTab("hintLAB", kBg, &labView, false);
        gradeLabView.getLibrary = [this] { return library; };
        gradeLabView.getStore = [this] { return store; };
        gradeLabView.getMatched = [this] { return libraryView.levelMatched(); };
        gradeLabView.getAllowed = [this] { return libraryView.gradeIds(); };
        gradeLabView.getEverySong = [this] { return libraryView.gradeIds(true); };
        gradeLabView.getLeftOut = [this] { return libraryView.leftOutText(); };
        gradeLabView.getTracksGen = [this] { return libraryView.tracksGeneration(); };
        gradeLabView.getFilterGen = [this] { return libraryView.filterGeneration(); };
        tabs.addTab("gradeLAB", kBg, &gradeLabView, false);
        tabs.setColour(juce::TabbedComponent::outlineColourId, kBg);
        tabs.setColour(juce::TabbedButtonBar::tabTextColourId, kDim);
        tabs.setColour(juce::TabbedButtonBar::frontTextColourId, kText);
        tabs.setTabBarDepth(32);
        tabs.setCurrentTabIndex(0);
        addAndMakeVisible(tabs);
        setSize(1100, 680);
        checkForUpdate();
    }
    //What Meter versions no longer used have stored: counted first, deleted only after you say so. On its own thread, as the library folder can hold tens of thousands of files.
    bool cleaning = false;
    void cleanUp(bool remove) {
        if (cleaning || library == nullptr) return;
        cleaning = true; addPanel.log(remove ? "Deleting the old Meter versions' data ..." : "Looking for data of old Meter versions ...");
        juce::Component::SafePointer<MainComponent> sp(this); auto lib = library;
        juce::Thread::launch([sp, lib, remove] {
            const auto d = lib->oldVersionData(remove, [sp] { return sp == nullptr; });
            juce::MessageManager::callAsync([sp, lib, remove, d] {
                if (sp == nullptr) return;
                sp->cleaning = false; const juce::String size = juce::File::descriptionOfSizeInBytes(d.bytes), kept = d.kept > 0 ? "  (" + juce::String(d.kept) + " files stay: the newest Meter has not measured those tracks yet)" : juce::String();
                if (remove) {sp->addPanel.log("Deleted " + juce::String(d.files) + " files, " + size + "." + kept); return;}
                sp->addPanel.log(d.files == 0 ? "Nothing to delete." + kept : juce::String(d.files) + " files of old Meter versions, " + size + "." + kept);
                if (d.files == 0 || sp->library != lib) return;
                juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, "Delete old Meter versions' data",
                    juce::String(d.files) + " files (" + size + ") hold grades and measurements of Meter versions the Analyser no longer uses.\n\nYour current grades, your own values and your audio files are not touched. This can not be undone; "
                    "getting that data back would mean scanning the tracks again with an older Analyser.", "Delete", "Cancel", sp, juce::ModalCallbackFunction::create([sp](int r) { if (r == 1 && sp != nullptr) sp->cleanUp(true); }));
            });
        });
    }
    //Each analyser build on GitHub is published as a release "analyser-b<build>". If a newer one exists (for example one that
    //adds a new original Meter version), say so on the Add tracks tab. Nothing is downloaded without you clicking.
    void checkForUpdate() {
        if (MDARK_BUILD_NUMBER <= 0) return; //a local build
        juce::Component::SafePointer<MainComponent> sp(this);
        juce::Thread::launch([sp] {
            auto in = juce::URL("https://api.github.com/repos/Forty8k/Meter/releases?per_page=30")
                          .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs(8000)
                                             .withExtraHeaders("Accept: application/vnd.github+json\r\nUser-Agent: meterDARK-Analyser"));
            if (in == nullptr) return;
            const juce::var j = juce::JSON::parse(in->readEntireStreamAsString());
            int best = 0; juce::String title, page;
            if (auto* arr = j.getArray())
                for (auto& r : *arr) {
                    const juce::String tag = r.getProperty("tag_name", "").toString();
                    if (!tag.startsWith("analyser-b")) continue;
                    const int b = tag.fromFirstOccurrenceOf("analyser-b", false, false).getIntValue();
                    if (b > best) {best = b; title = r.getProperty("name", tag).toString(); page = r.getProperty("html_url", "").toString();}
                }
            if (best <= MDARK_BUILD_NUMBER || page.isEmpty()) return;
            juce::MessageManager::callAsync([sp, title, page] { if (sp != nullptr) sp->addPanel.showUpdate(title, juce::URL(page)); });
        });
    }
    ~MainComponent() override { worker.signalThreadShouldExit(); worker.notify(); }
    void paint(juce::Graphics& g) override { g.fillAll(kBg); }
    void resized() override { tabs.setBounds(getLocalBounds()); }
    //for automated checks: pictures of both tabs
    void snapshot(const juce::File& outDir) {
        outDir.createDirectory();
        const char* names[4] = {"tab-add.png", "tab-library.png", "tab-lab.png", "tab-table.png"};
        if (library != nullptr) library->buildLeanRecords(false, false);
        for (int t = 0; t < 4; ++t) {
            tabs.setCurrentTabIndex(t == 3 ? 1 : t);
            if (t == 1 || t == 3) libraryView.reload();
            libraryTab.showFull(t == 3);
            if (t == 1) { libraryTab.glance.reloadNow(); }
            const auto img = createComponentSnapshot(getLocalBounds(), true, 1.0f);
            juce::FileOutputStream os(outDir.getChildFile(names[t]));
            if (os.openedOk()) {os.setPosition(0); os.truncate(); juce::PNGImageFormat().writeImageToStream(img, os);}
        }
        { //the Overview in a large (maximised) window, to check the details block has room
            const auto oldBounds = getBounds();
            setSize(2000, 1125);
            tabs.setCurrentTabIndex(1); libraryTab.showFull(false); libraryTab.glance.reloadNow();
            const auto img = createComponentSnapshot(getLocalBounds(), true, 1.0f);
            juce::FileOutputStream os(outDir.getChildFile("tab-library-big.png"));
            if (os.openedOk()) {os.setPosition(0); os.truncate(); juce::PNGImageFormat().writeImageToStream(img, os);}
            setBounds(oldBounds);
        }
    }
    //gradeLAB's steps on a library with chart tags, each finished step as a picture; then `done`
    void snapshotHits(const juce::File& outDir, int step, std::function<void()> done) {
        tabs.setCurrentTabIndex(3);
        if (!hits.settled()) { juce::Timer::callAfterDelay(300, [this, outDir, step, done] { snapshotHits(outDir, step, done); }); return; }
        if (hitsStarted == 0) hitsStarted = juce::Time::getMillisecondCounter();
        if (juce::Time::getMillisecondCounter() - hitsStarted > 8*60*1000) { done(); return; } //never hang a build
        if (!gradeLabView.readyForStep()) { juce::Timer::callAfterDelay(300, [this, outDir, step, done] { snapshotHits(outDir, step, done); }); return; }
        const auto img = createComponentSnapshot(getLocalBounds(), true, 1.0f);
        juce::FileOutputStream os(outDir.getChildFile("gradelab-" + juce::String(step) + ".png")); if (os.openedOk()) {os.setPosition(0); os.truncate(); juce::PNGImageFormat().writeImageToStream(img, os);}
        if (step >= 14) { //the Library again: re-scoring with found settings gave it the "My grade" column
            tabs.setCurrentTabIndex(1); libraryView.reload(); libraryTab.showFull(true); const auto t = createComponentSnapshot(getLocalBounds(), true, 1.0f);
            juce::FileOutputStream o2(outDir.getChildFile("tab-table-mine.png")); if (o2.openedOk()) {o2.setPosition(0); o2.truncate(); juce::PNGImageFormat().writeImageToStream(t, o2);}
            libraryTab.showFull(false); libraryTab.glance.showAllColumns(); libraryTab.glance.reloadNow(); const auto v = createComponentSnapshot(getLocalBounds(), true, 1.0f);
            juce::FileOutputStream o3(outDir.getChildFile("tab-library-columns.png")); if (o3.openedOk()) {o3.setPosition(0); o3.truncate(); juce::PNGImageFormat().writeImageToStream(v, o3);}
            done(); return;
        }
        const int next[] = {2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 14}; gradeLabView.runStep(next[step - 1]);
        juce::Timer::callAfterDelay(400, [this, outDir, step, done] { snapshotHits(outDir, step + 1, done); });
    }
    void snapshotCheckList(const juce::File& charts, const juce::File& out) { const auto img = gradeLabView.checkListPicture(charts); juce::FileOutputStream os(out); if (img.isValid() && os.openedOk()) {os.setPosition(0); os.truncate(); juce::PNGImageFormat().writeImageToStream(img, os);} }
    std::shared_ptr<mdark::Library> getLibrary() const { return library; }
    juce::uint32 hitsStarted = 0;
    void addFolder(const juce::File& f) { juce::Array<juce::File> l; mdark::Library::collectAudioFiles(f, l); worker.add(l); } //as dropping it on the window does
    bool adding() const { return worker.busy(); }
    void addPicture(const juce::File& out) { tabs.setCurrentTabIndex(0); const auto img = createComponentSnapshot(getLocalBounds(), true, 1.0f); juce::FileOutputStream os(out); if (os.openedOk()) {os.setPosition(0); os.truncate(); juce::PNGImageFormat().writeImageToStream(img, os);} }
    void showLabSoon() { tabs.setCurrentTabIndex(2); } //so the Lab loads its data before the pictures
private:
    void setFolder(const juce::File& f) {
        folder = f;
        worker.setLibrary(nullptr);
        store.reset();
        library = std::make_shared<mdark::Library>(folder);
        store = std::make_shared<mdark::TrackStore>(library);   //filled from the folder once; the worker only starts writing after this
        worker.setLibrary(library);
        addPanel.log("Library: " + folder.getFullPathName());
    }
    void chooseLibrary() {
        chooser = std::make_unique<juce::FileChooser>("Choose the library folder", folder);
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this](const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (f == juce::File()) return;
            settings->setValue("library", f.getFullPathName()); settings->saveIfNeeded();
            setFolder(f);
        });
    }
    std::unique_ptr<juce::PropertiesFile> settings;
    juce::File folder;
    std::shared_ptr<mdark::Library> library;
    std::shared_ptr<mdark::TrackStore> store;   //declared after the library: the store is created (and loaded) first, then the worker starts writing
    HitKeeper hits;                             //the hit target: every view reads it
    AddPanel addPanel;
    TrackPlayer trackPlayer; LibraryView libraryView{trackPlayer};
    LibraryTab libraryTab{libraryView, trackPlayer};
    LabView labView{0};
    LabView gradeLabView{1};
    Worker worker{*this};
    juce::TabbedComponent tabs{juce::TabbedButtonBar::TabsAtTop};
    std::unique_ptr<juce::FileChooser> chooser;
};

class AnalyserApp : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "meterDARK Analyser"; }
    const juce::String getApplicationVersion() override { return "1.2.0 (build " + juce::String(MDARK_BUILD_NUMBER) + ")"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise(const juce::String& commandLine) override {
        juce::LookAndFeel::getDefaultLookAndFeel().setColour(juce::AlertWindow::backgroundColourId, kPanel);
        juce::LookAndFeel::getDefaultLookAndFeel().setColour(juce::AlertWindow::textColourId, kText);
        juce::LookAndFeel::getDefaultLookAndFeel().setColour(juce::PopupMenu::backgroundColourId, kPanel);
        juce::StringArray args; args.addTokens(commandLine, true); args.trim(); args.removeEmptyStrings();
        const int si = args.indexOf("--snapshot");
        if (si >= 0 && si + 2 < args.size()) { //--snapshot <library folder> <output folder>: draw both tabs to PNG files and quit (for automated checks)
            const juce::File lib(args[si+1].unquoted()), out(args[si+2].unquoted());
            snap = std::make_unique<MainComponent>(lib);
            if (auto l = snap->getLibrary()) { //show a column of yours too
                l->upgradeOldRows();
                if (l->customColumns().empty()) {
                    const auto key = l->addCustomColumn("Streams", true);
                    auto t = l->index();
                    for (size_t r = 0; r < t.rows.size(); ++r) l->setUserValue(t.get(r, "id"), key, juce::String(1000 * (int)(r + 1) * 37 % 9000));
                    if (!t.rows.empty()) l->setUserValue(t.get(0, "id"), "artist", "Edited Artist");
                }
            }
            snap->showLabSoon();
            const juce::File charts = si + 3 < args.size() ? juce::File(args[si+3].unquoted()) : juce::File(); //a chart list too: the check window as well
            const int ai = args.indexOf("--add"); if (ai >= 0 && ai + 1 < args.size()) snap->addFolder(juce::File(args[ai+1].unquoted())); //and add these files first, several at once
            const auto pictures = [this, out, charts] {
                snap->snapshot(out); if (charts.existsAsFile()) snap->snapshotCheckList(charts, out.getChildFile("gradelab-check.png"));
                snap->snapshotHits(out, 1, [this] { juce::MessageManager::callAsync([this] {snap.reset(); quit();}); });
            };
            waitThen = [this, out, pictures] { if (snap->adding()) {snap->addPicture(out.getChildFile("tab-adding.png")); snap->showLabSoon(); juce::Timer::callAfterDelay(1500, waitThen);} else juce::Timer::callAfterDelay(4000, pictures); };
            out.createDirectory(); juce::Timer::callAfterDelay(1500, waitThen);
            return;
        }
        window = std::make_unique<Window>();
    }
    void shutdown() override { snap.reset(); window.reset(); }
    void systemRequestedQuit() override { quit(); }
private:
    struct Window : public juce::DocumentWindow {
        Window() : juce::DocumentWindow("meterDARK Analyser", kBg, juce::DocumentWindow::allButtons) {
            setUsingNativeTitleBar(true);
            setContentOwned(new MainComponent(), true);
            setResizable(true, false);
            setResizeLimits(760, 460, 4000, 3000);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<Window> window;
    std::function<void()> waitThen;
    std::unique_ptr<MainComponent> snap;
};

} // namespace

START_JUCE_APPLICATION(AnalyserApp)
