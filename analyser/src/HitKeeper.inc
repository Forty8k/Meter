// meterDARK Analyser: keeps the HIT TARGET up to date by itself (included by MainGui.cpp, inside its anonymous namespace). It measures every track the newest Meter has graded, once
// (about a third of a second each, in the background, on half of the cores), makes the target from your own hits, and grades everything against it. Tag more songs, add a mix or change
// the years and it works it out again a moment later. The tables only read the result. See HitStore.h and HitTarget.h.

class HitKeeper : private juce::Timer {
public:
    std::function<std::shared_ptr<mdark::TrackStore>()> getStore;
    std::function<std::shared_ptr<mdark::Library>()> getLibrary;
    HitKeeper() { startTimer(400); }
    ~HitKeeper() override { stopTimer(); if (work) work->stop = true; pool.removeAllJobs(true, 20000); }
    int generation() const { return gen; }                                            // goes up with every new result
    const mdark::hits::HitResult* result() const { return latest.get(); }             // null until there is one
    const mdhit::Grade* of(const juce::String& id) const { if (!latest) return nullptr; const auto f = latest->grades.find(id); return f == latest->grades.end() ? nullptr : &f->second; }
    mdark::hits::HitYears years() const { return chosen; }
    void setYears(mdark::hits::HitYears y) { if (y.from == chosen.from && y.to == chosen.to) return; chosen = y; if (auto lib = getLibrary()) mdark::hits::saveHitYears(*lib, y); dirty = true; soon = 0; }
    int left() const { return work ? juce::jmax(0, work->total.load() - work->done.load()) : 0; }   // tracks still to be measured
    bool settled() const { return latest != nullptr && !running && !dirty && store != nullptr && getStore().get() == store; }
private:
    struct Work { std::atomic<bool> stop{false}; std::atomic<int> total{0}, done{0}; mdark::hits::HitReadings readings; bool loaded = false; };   // of one library; only the running job touches the readings
    void timerCallback() override {
        auto s = getStore ? getStore() : nullptr; auto lib = getLibrary ? getLibrary() : nullptr; if (s == nullptr || lib == nullptr) return;
        if (s.get() != store) { //another library
            if (work) work->stop = true;
            store = s.get(); work = std::make_shared<Work>(); seq = s->seq(); chosen = mdark::hits::loadHitYears(*lib); latest.reset(); ++gen; again.clear(); dirty = true; running = false; soon = 0;
        }
        if (s->seq() != seq) {
            std::vector<mdark::StoreChange> ch; uint64_t now = 0; const auto before = seq; const bool known = s->changesSince(before, ch, now); seq = known ? now : s->seq(); bool matters = !known;
            using K = mdark::StoreChange; for (auto& c : ch) { if (c.kind == K::Lean || c.kind == K::Shared) continue; matters = true; if (c.kind == K::Regraded && c.id.isNotEmpty()) again.insert(c.id); }
            if (matters) {if (!dirty) firstMs = juce::Time::getMillisecondCounter(); dirty = true; soon = juce::Time::getMillisecondCounter() + 1200;}
        }
        const auto now = juce::Time::getMillisecondCounter(); if (!dirty || running || (soon != 0 && now < soon && now - firstMs < 10000)) return; //wait for a quiet moment, but not for ever
        dirty = false; running = true; firstMs = now;
        juce::Component::SafePointer<juce::Component> sp(&anchor); pool.addJob([this, s, lib, w = work, y = chosen, redo = std::move(again), sp] { run(s, lib, w, y, redo, sp); }); again.clear();
    }
    void run(std::shared_ptr<mdark::TrackStore> s, std::shared_ptr<mdark::Library> lib, std::shared_ptr<Work> w, mdark::hits::HitYears y, const std::set<juce::String>& redo, juce::Component::SafePointer<juce::Component> sp) {
        using namespace mdark::hits; const std::string ver = mdark::tunableVersionId();
        if (!w->loaded) {w->readings = loadHitReadings(*lib); w->loaded = true;}
        for (auto& id : redo) w->readings.erase(id);
        auto show = [&] {
            if (w->stop) return;
            auto r = std::make_shared<HitResult>(gradeByHits(s->index(), s->userValues(), s->customColumns(), w->readings, y)); saveHitGrades(*lib, *r); sendHitsToMeter(*r);
            juce::MessageManager::callAsync([this, sp, w, r] { if (sp == nullptr || w != work) return; latest = r; ++gen; });
        };
        std::vector<juce::String> todo; { const auto g = s->readings(ver, true); const int c = g.col("id"); if (c >= 0) for (auto& row : g.rows) if (!w->readings.count(row[c])) todo.push_back(row[c]); }
        if (!w->readings.empty() || todo.empty()) show(); //what is known already, at once
        if (!todo.empty()) {
            w->done = 0; w->total = (int)todo.size(); std::atomic<size_t> next{0}; std::mutex lock; int kept = 0;
            auto body = [&] { for (size_t i; !w->stop && (i = next++) < todo.size();) {
                std::vector<std::string> names; std::vector<float> values; mdhit::Reading r; bool read = false;
                try { read = lib->readCoreAt(todo[i], ver, 96000, names, values) && !names.empty() && !values.empty(); if (read) r = measureHit(ver, 96000, names, values); } catch (...) {} //one damaged track must never take the app down
                const std::lock_guard<std::mutex> g(lock); if (read) w->readings[todo[i]] = r; ++w->done; if (++kept % 250 == 0) saveHitReadings(*lib, w->readings);
            } };
            std::vector<std::thread> th; for (int c = 1; c < juce::jlimit(1, 8, (int)std::thread::hardware_concurrency()/2); ++c) th.emplace_back(body); body(); for (auto& t : th) t.join();
            saveHitReadings(*lib, w->readings); w->total = 0; w->done = 0; show();
        }
        juce::MessageManager::callAsync([this, sp, w] { if (sp != nullptr && w == work) running = false; });
    }
    juce::Component anchor;                                                            // tells a late message that this is gone
    std::shared_ptr<Work> work; std::shared_ptr<const mdark::hits::HitResult> latest; mdark::hits::HitYears chosen; std::set<juce::String> again;
    const void* store = nullptr; uint64_t seq = 0; int gen = 0; bool dirty = false, running = false; juce::uint32 soon = 0, firstMs = 0;
    juce::ThreadPool pool{1};
};
