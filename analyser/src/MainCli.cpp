// meterDARK Analyser, command-line version: meterDARKAnalyserCLI [--library <folder>] <files or folders...>
#include "Engine.h"
#include "LabHints.h"
#include "TagFill.h"
#include "TrackStore.h"
#include "HitLab.h"
#include "HitStore.h"
#include "DeepSearch.h"
#include "ShapeTest.h"
#include "RulesTest.h"
#include <iostream>
#include <thread>
#include <atomic>

int main(int argc, char* argv[])
{
    juce::File library = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("meterDARK Library");
    juce::Array<juce::File> inputs;
    bool rescan = false; bool fillTags = false, foldersOnly = false, tagTest = false, storeTest = false, twinTest = false, hitTest = false, hitTarget = false; int deepTries = 0; juce::File charts, valuesCsv; juce::String discogsToken; int levels = 0, fitHints = 0; int lean = 0; juce::String exportPack, importPack; bool fullPack = false, packNoNames = false;
    mdark::hits::HitYears hitYears;
    for (int i = 1; i < argc; ++i) {
        const juce::String a(argv[i]);
        if ((a == "--library" || a == "-l") && i + 1 < argc) {library = juce::File::getCurrentWorkingDirectory().getChildFile(argv[++i]); continue;}
        if (a == "--rescan") {rescan = true; continue;}
        if (a == "--levels") {levels = 1; continue;}
        if (a == "--fit-hints") {fitHints = 1; continue;}
        if (a == "--lean") {lean = 1; continue;}
        if (a == "--export-pack" && i + 1 < argc) {exportPack = argv[++i]; continue;}
        if (a == "--full") {fullPack = true; continue;}
        if (a == "--no-names") {packNoNames = true; continue;}
        if (a == "--import-csv" && i + 1 < argc) {valuesCsv = juce::File::getCurrentWorkingDirectory().getChildFile(argv[++i]); continue;}
        if (a == "--import-pack" && i + 1 < argc) {importPack = argv[++i]; continue;}
        if (a == "--lean-check") {lean = 2; continue;}
        if (a == "--fill-tags") {fillTags = true; continue;}
        if (a == "--folders-only") {foldersOnly = true; continue;}
        if (a == "--discogs-token" && i + 1 < argc) {discogsToken = argv[++i]; continue;}
        if (a == "--tagfill-test") {tagTest = true; continue;}
        if (a == "--store-test") {storeTest = true; continue;}
        if (a == "--twin-test") {twinTest = true; continue;}
        if (a == "--hit-test") {hitTest = true; continue;}
        if (a == "--shape-test") {deepTries = -1; continue;}
        if (a == "--rules-test") {deepTries = -2; continue;}
        if (a == "--deep-search" && i + 1 < argc) {deepTries = juce::String(argv[++i]).getIntValue(); continue;}
        if (a == "--hit-target") {hitTarget = true; if (i + 2 < argc && juce::String(argv[i+1]).containsOnly("0123456789") && juce::String(argv[i+2]).containsOnly("0123456789")) {hitYears = {juce::String(argv[i+1]).getIntValue(), juce::String(argv[i+2]).getIntValue(), hitYears.genre}; i += 2;} continue;}
        if (a == "--genre" && i + 1 < argc) {hitYears.genre = juce::String(argv[++i]).toLowerCase(); continue;}
        if (a == "--tag-charts" && i + 1 < argc) {charts = juce::File::getCurrentWorkingDirectory().getChildFile(argv[++i]); continue;}
        if (a == "--help" || a == "-h") {
            std::cout << "Usage: meterDARKAnalyserCLI [--library <folder>] [--rescan] <audio files or folders...>\n"
                         "--rescan scans every track captured by an older analyser again from its stored file path.\n"
                         "--lean builds the small shareable record of every track (lean folder) from the stored window data; --lean-check also rebuilds them all and proves each replay block regrades to the same grade.\n"
                         "--export-pack <file> [--full] [--no-names] writes a share pack of every lean record (display only, or with the replay blocks; with track names unless --no-names); --import-pack <file> adds a pack to lean-shared.\n"
                         "--fill-tags [--folders-only] [--discogs-token <token>] fills EMPTY artist / album / year / genre from the folder names, then from MusicBrainz (and Discogs with a token). Your own edits only; tagfill-log.csv in the library lists every fill.\n"
                         "--fit-hints prints the swing bar settings hintLAB's \"Set from my library\" would give (15% each side).\n"
                         "--tag-charts <analyser_tracks.csv> tags the library's tracks with their chart positions (sure matches only) and lists the ones to check; --hit-test checks gradeLAB's chart work.\n"
                         "--hit-target [<start year> <end year>] [--genre <name>] grades every track against the hits in the library (Chart score 85 and up).\n"
                         "--levels prints every track's grade as the file is and level-matched (the same however loud the file is).\n"
                         "Adds each track to the library (default: Documents/meterDARK Library). WAV, AIFF, FLAC, Ogg and MP3.\n";
            return 0;
        }
        mdark::Library::collectAudioFiles(juce::File::getCurrentWorkingDirectory().getChildFile(a), inputs);
    }
    if (tagTest) { //checks of the tag-filling rules and parsers on made-up paths and saved sample answers (no network)
        using namespace mdark::tagfill; int bad = 0;
        auto check = [&](bool ok, const char* what) { if (!ok) { ++bad; std::cout << "FAIL: " << what << "\n"; } };
        { const auto f = fromPath("D:/Music/Rock/Foo Fighters/The Colour and the Shape (1997)/01 Monkey Wrench.wav"); check(f.genre == "Rock" && f.artist == "Foo Fighters" && f.album == "The Colour and the Shape" && f.year == "1997", "Rock/Artist/Album (1997)"); }
        { const auto f = fromPath("/home/x/Hip-Hop/Run DMC/It's Tricky.flac"); check(f.genre == "Hip Hop" && f.artist == "Run DMC" && f.album.isEmpty(), "Genre/Artist/track"); }
        { const auto f = fromPath("C:\\Music\\Jazz\\Miles Davis\\1959 - Kind of Blue\\So What.wav"); check(f.genre == "Jazz" && f.artist == "Miles Davis" && f.album == "Kind of Blue" && f.year == "1959", "windows path, year first"); }
        { const auto f = fromPath("/music/loose/track.wav"); check(f.genre.isEmpty() && f.year.isEmpty(), "no genre or year invented"); }
        check(genreFromFolderName("Drum & Bass") == "Drum & Bass" && genreFromFolderName("R'n'B").isEmpty() == false && genreFromFolderName("Holiday Mix").isEmpty(), "genre names");
        { const auto g = fromFileName("D:/Music/03 - Simon & Garfunkel - Bleecker Street.flac"); check(g.artist == "Simon & Garfunkel" && g.title == "Bleecker Street", "03 - Artist - Title"); }
        { const auto g = fromFileName("Daft Punk - 04 - Digital Love.mp3"); check(g.artist == "Daft Punk" && g.title == "Digital Love", "Artist - 04 - Title"); }
        { const auto g = fromFileName("A1. Kraftwerk - Autobahn.wav"); check(g.artist == "Kraftwerk" && g.title == "Autobahn", "vinyl side A1"); }
        { const auto g = fromFileName("1999.wav"); check(g.artist.isEmpty() && g.title == "1999", "a number-only title stays"); }
        { const auto g = fromFileName("07 Monkey Wrench.wav"); check(g.artist.isEmpty() && g.title == "Monkey Wrench", "number + title, no artist"); }
        { const auto g = fromFileName("massive_attack_-_teardrop.wav"); check(g.artist == "massive attack" && g.title == "teardrop", "underscores"); }
        { const auto g = fromFileName("Paranoid (2012 - Remaster).wav"); check(g.artist.isEmpty() && g.title == "Paranoid (2012 - Remaster)", "a dash inside brackets"); }
        { const auto g = fromFileName("Garbage - Queer (2015 - Remaster).wav"); check(g.artist == "Garbage" && g.title == "Queer (2015 - Remaster)", "a dash outside and one inside brackets"); }
        { const auto g = fromFileName("1-05 Blur - Song 2.flac"); check(g.artist == "Blur" && g.title == "Song 2", "disc-track number"); }
        check(cleanTitle("Wired for Sound (2001 Remaster)") == "Wired for Sound" && cleanTitle("Rehab - 2015 Remaster") == "Rehab" && cleanTitle("Song (feat. X)") == "Song" && cleanTitle("Heroes") == "Heroes", "cleanTitle");
        { const auto m = parseMusicBrainz(R"({"recordings":[{"score":100,"first-release-date":"1997-05-20","releases":[{"date":"1998-01-01"},{"date":"1997-05-20"}],"tags":[{"count":3,"name":"rock"},{"count":9,"name":"alternative rock"}]},{"score":50,"first-release-date":"1960-01-01"}]})");
          check(m.ok && m.year == "1997" && m.genre == "Alternative rock", "musicbrainz parse"); }
        { const auto d = parseDiscogs(R"({"results":[{"year":"2003","genre":["Rock"]},{"year":"1999","genre":["Electronic"]}]})"); check(d.ok && d.year == "1999" && d.genre == "Rock", "discogs parse"); }
        check(!parseMusicBrainz("not json").ok && !parseDiscogs("{}").ok, "bad answers");
        std::cout << (bad == 0 ? "Tag-fill checks: all passed\n" : "Tag-fill checks: FAILED\n");
        return bad == 0 ? 0 : 1;
    }
    if (hitTest) { const int bad = mdark::hits::selfTest(); std::cout << (bad ? "Hit checks: " + juce::String(bad) + " FAILED" : juce::String("Hit checks: all passed")) << "\n"; return bad ? 1 : 0; }
    if (twinTest) { mdark::Library::everyVersion = true; //a Meter version that measures exactly like an older one: grades from the older one's stored windows must equal scanning the audio
        int bad = 0;
        auto check = [&](bool ok, const juce::String& what) { if (!ok) { ++bad; std::cout << "FAIL: " << what << "\n"; } };
        const auto& mvs = mdark::meterVersions();
        //an old library: scanned when `src` was the newest version. `twin` measures like an older version; `fresh` is the newest version that measures differently (needs the audio)
        //`late` = the newest version when it measures like `fresh`: it must come out of the same single read of the audio
        const mdark::MeterVersion* fresh = nullptr; for (auto& m : mvs) if (m.sameWindowsAs.empty() && &m != &mvs.front()) fresh = &m;
        const mdark::MeterVersion* twin = nullptr; for (auto& m : mvs) if (!m.sameWindowsAs.empty() && (fresh == nullptr || m.sameWindowsAs != fresh->id)) twin = &m;
        if (twin == nullptr || fresh == nullptr) { std::cout << "Twin checks: no such versions\n"; return 1; }
        const juce::String tv(twin->id), fv(fresh->id), family(twin->sameWindowsAs), late(mvs.back().sameWindowsAs == fresh->id ? mvs.back().id : std::string());
        std::vector<juce::String> redo{tv, fv}; if (late.isNotEmpty()) redo.push_back(late);
        juce::String src = family; for (auto& m : mvs) if (juce::String(m.id) != tv && mdark::Library::windowSource(juce::String(m.id)) == family) src = juce::String(m.id);
        const bool checkFresh = mdark::Library::windowSource(fv) != family;
        std::cout << "Twin: " << tv << " measures like " << family << "; old windows filed under " << src << "; " << fv << " measures differently\n";
        const juce::File tmp = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("mdark-twin-test-" + juce::String(juce::Time::currentTimeMillis()));
        tmp.createDirectory();
        const juce::File wavFile = tmp.getChildFile("music.wav");
        { //8 s at 44.1 kHz (so the 96 kHz conversion is used too): a chord with bursts of noise and a loud bright section
            juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os(wavFile.createOutputStream());
            std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(os.get(), 44100.0, 2, 16, {}, 0)); os.release();
            juce::AudioBuffer<float> b(2, 44100 * 8); juce::Random rnd(7);
            for (int i = 0; i < b.getNumSamples(); ++i) {
                const double t = i / 44100.0;
                double v = 0.25*std::sin(6.2831853*110.0*t) + 0.15*std::sin(6.2831853*277.2*t) + 0.1*std::sin(6.2831853*3520.0*t);
                if (std::fmod(t, 0.5) < 0.05) v += 0.5*(rnd.nextDouble()*2.0 - 1.0);
                if (t > 5.0) v = 0.9*(rnd.nextDouble()*2.0 - 1.0)*(0.5 + 0.5*std::sin(6.2831853*9000.0*t)); //very bright, loud
                b.setSample(0, i, (float)v); b.setSample(1, i, (float)(v*0.97));
            }
            w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
        }
        const juce::File libDir = tmp.getChildFile("lib");
        juce::String id;
        std::map<juce::String, std::map<int, juce::StringArray>> direct; //version -> rate -> the grade row from scanning the audio
        juce::StringArray head;
        const juce::File tracks = libDir.getChildFile("tracks");
        auto rowText = [&](const juce::StringArray& row, const char* col) { return mdark::Table{head, {row}}.get(0, col); };
        const char* cols[] = {"grade", "letter", "bonus", "authority", "power", "detail", "directions_main", "directions_end", "letter_value", "bonus_value", "windows"};
        mdark::OriginalResult rateReplay;
        {
            mdark::Library lib(libDir);
            const auto r = lib.analyse(wavFile); id = r.id;
            check(r.status == mdark::AnalyseOutcome::Added, "track added");
            for (auto& v : redo) for (int rate : {0, 96000}) { const auto g = lib.gradeFile(v, rate); head = g.header; const int row = g.findRow("id", id); check(row >= 0, "direct grade row " + v + " at rate " + juce::String(rate)); if (row >= 0) direct[v][rate] = g.rows[(size_t)row]; }
            check(!tracks.getChildFile(id + ".core-" + tv + ".csv.gz").existsAsFile() && tracks.getChildFile(id + ".core-" + family + ".csv.gz").existsAsFile(), "a version that measures alike gets no second copy of the windows");
            //make it look like the old library: no grade rows for either version, none of `fresh`'s window files, and 96 kHz windows filed under `src`
            for (auto& v : redo) for (int rate : {0, 44100, 96000}) { mdark::Table g = lib.gradeFile(v, rate); mdark::Table n; n.header = g.header; for (auto& row : g.rows) if (row[0] != id) n.rows.push_back(row); n.save(libDir.getChildFile(rate == 0 ? "grades-" + v + ".csv" : "grades-" + v + "@" + juce::String(rate) + ".csv")); }
            tracks.getChildFile(id + ".core-" + fv + ".csv.gz").deleteFile();
            { //an old library holds the older version's windows as a plain CSV
                const juce::File gzf = tracks.getChildFile(id + ".core-" + family + ".csv.gz"); juce::String text;
                { juce::FileInputStream fis(gzf); juce::GZIPDecompressorInputStream gz(&fis, false, juce::GZIPDecompressorInputStream::gzipFormat); text = gz.readEntireStreamAsString(); }
                check(text.startsWith("window,time_s,") && text.contains("\r\n"), "the packed CSV unpacks to the CSV");
                tracks.getChildFile(id + ".core-" + family + ".csv").replaceWithText(text, false, false, nullptr); gzf.deleteFile();
            }
            for (int rate : {44100, 96000}) tracks.getChildFile(id + ".core-" + fv + "@" + juce::String(rate) + ".f32.gz").deleteFile();
            std::vector<std::string> names; std::vector<float> values;
            check(lib.readCore(id, tv, names, values), "the twin reads the older version's windows");
            if (names.empty()) { std::cout << "Twin checks: FAILED\n"; return 1; }
            { juce::FileOutputStream fos(tracks.getChildFile(id + ".core-" + src + "@96000.f32.gz")); juce::GZIPCompressorOutputStream gz(fos, 6, juce::GZIPCompressorOutputStream::windowBitsGZIP); for (float x : values) gz.writeFloat(x); gz.flush(); }
            { auto run = twin->create(96000.0, 1); for (size_t w = 0; w + names.size() <= values.size(); w += names.size()) run->feedWindow(names, &values[w]); rateReplay = run->result(); }
            const juce::File mf = tracks.getChildFile(id + ".meta.json");
            juce::var meta = juce::JSON::parse(mf);
            auto* rr = new juce::DynamicObject(); rr->setProperty("rate", 96000); rr->setProperty("core_version", src); juce::Array<juce::var> nm; for (auto& n : names) nm.add(juce::String(n)); rr->setProperty("core_columns", nm);
            meta.getDynamicObject()->setProperty("rate_runs", juce::Array<juce::var>{juce::var(rr)});
            mf.replaceWithText(juce::JSON::toString(meta));
        }
        {
            mdark::Library lib(libDir); //opened again, as the app does
            check(lib.gradeFile(tv, 0).findRow("id", id) < 0 && lib.gradeFile(fv, 0).findRow("id", id) < 0, "the grades are gone (simulated old library)");
            const int n = lib.upgradeOldRows();
            check(n == 1 && lib.lastNoAudio == 0, "upgrade touched the track (" + juce::String(n) + ")");
            auto same = [&](const juce::String& v, int rate) {
                const auto g = lib.gradeFile(v, rate); const int row = g.findRow("id", id);
                check(row >= 0, "grade row " + v + " at rate " + juce::String(rate));
                if (row < 0) return;
                for (auto col : cols) check(rowText(g.rows[(size_t)row], col) == rowText(direct[v][rate], col), v + " same " + col + " at rate " + juce::String(rate) + ": " + rowText(g.rows[(size_t)row], col) + " vs " + rowText(direct[v][rate], col));
                std::cout << "  " << v << (rate ? " @96k" : " native") << ": " << g.get((size_t)row, "grade") << " (directions '" << g.get((size_t)row, "directions_main") << "')\n";
            };
            same(tv, 0);                                    //from the older version's stored windows
            { const auto g = lib.gradeFile(tv, 96000); const int row = g.findRow("id", id); check(row >= 0 && g.get((size_t)row, "grade") == juce::String(rateReplay.grade), "the twin's 96 kHz grade comes from the windows filed under " + src); }
            std::vector<std::string> names; std::vector<float> values;
            if (checkFresh) {
                same(fv, 0); same(fv, 96000);               //from reading the audio again
                if (late.isNotEmpty()) {                    //and the newest version, which measures like it, from the same read
                    same(late, 0); same(late, 96000);
                    check(lib.gradeFile(late, mdark::Library::kMatched).findRow("id", id) >= 0, "the newest version has a level-matched grade too");
                    check(!tracks.getChildFile(id + ".core-" + late + ".csv.gz").existsAsFile(), "the newest version gets no second copy of the windows");
                }
                check(lib.readCoreAt(id, fv, 96000, names, values) && !values.empty(), "the new version's 96 kHz windows are stored and found");
                check(std::any_of(values.begin(), values.end(), [](float x) { return x < 0; }), "(this version has negative values)");
                std::vector<std::string> n2; std::vector<float> v2;
                check(mdark::unpackWindows(mdark::packWindows(names, values, mdark::kReplayBits), n2, v2) && v2.size() == values.size(), "pack / unpack");
                double worst = 0; for (size_t i = 0; i < v2.size() && i < values.size(); ++i) worst = std::max(worst, (double)std::fabs(v2[i] - values[i])/std::max(1.0e-3, (double)std::fabs(values[i])));
                check(worst < 0.002, "packed windows keep their values and signs (worst " + juce::String(worst, 6) + ")");
                check(lib.readCoreAt(id, tv, 96000, names, values) && !values.empty(), "the older version's 96 kHz windows are still found");
            }
            check(lib.upgradeOldRows() == 0, "nothing left to do the second time");
            check(lib.analyse(wavFile).status == mdark::AnalyseOutcome::AlreadyThere, "adding the file again: already there, no rescan");
            tracks.getChildFile(id + ".core-" + family + ".csv").copyFileTo(tracks.getChildFile(id + ".core-" + tv + ".csv"));
            tracks.getChildFile(id + ".core-" + src + ".csv").replaceWithText("not the same");
            check(lib.removeDuplicateWindows() == 1 && !tracks.getChildFile(id + ".core-" + tv + ".csv").existsAsFile() && tracks.getChildFile(id + ".core-" + family + ".csv").existsAsFile(), "only an identical second copy is removed");
        }
        if (checkFresh) { //a replay block made by one family is not used to score the other
            auto lib = std::make_shared<mdark::Library>(libDir); lib->buildLeanRecords(true, false);
            mdark::TrackStore store(lib);
            std::vector<std::string> names; std::vector<float> values; tracks.getChildFile(id + ".core-" + src + ".csv").deleteFile();
            const auto own = store.windows({fv, 96000, true}, id), other = store.windows({tv, 96000, true}, id);
            check(own != nullptr && lib->readCoreAt(id, tv, 96000, names, values) && other != nullptr && other->values == values, "a replay block is only used by versions that measure like the one it was made with");
        }
        tmp.deleteRecursively();
        std::cout << (bad == 0 ? "Twin checks: all passed\n" : "Twin checks: FAILED\n");
        return bad == 0 ? 0 : 1;
    }
    if (storeTest) { //the track store: filled once, then changed one track at a time (no disk re-reading), in a temporary library
        int bad = 0;
        auto check = [&](bool ok, const char* what) { if (!ok) { ++bad; std::cout << "FAIL: " << what << "\n"; } };
        const juce::File tmp = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("mdark-store-test-" + juce::String(juce::Time::currentTimeMillis()));
        tmp.createDirectory();
        auto makeWav = [&](const juce::String& name, double hz) {
            const juce::File f = tmp.getChildFile(name);
            juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os(f.createOutputStream());
            std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(os.get(), 48000.0, 2, 16, {}, 0));
            if (w == nullptr) return f;
            os.release();
            juce::AudioBuffer<float> b(2, 48000 * 3);
            for (int i = 0; i < b.getNumSamples(); ++i) { const float v = 0.4f*(float)std::sin(6.2831853*hz*i/48000.0); b.setSample(0, i, v); b.setSample(1, i, v); }
            w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
            return f;
        };
        auto lib = std::make_shared<mdark::Library>(tmp.getChildFile("lib"));
        mdark::TrackStore store(lib);                       // created BEFORE anything is written, as the header says
        const auto vids = mdark::Library::versionIds();
        const mdark::TrackStore::WindowKey key{vids.back(), 96000, false};
        const juce::File a = makeWav("a.wav", 110.0), b = makeWav("b.wav", 440.0), c = makeWav("c.wav", 1760.0);
        check(store.trackCount() == 0, "empty library");
        uint64_t s0 = store.seq();
        const auto ra = lib->analyse(a), rb = lib->analyse(b);
        check(ra.status == mdark::AnalyseOutcome::Added && rb.status == mdark::AnalyseOutcome::Added, "two tracks added");
        check(store.trackCount() == 2 && lib->index().rows.size() == 2, "store has the two tracks without a reload");
        { std::vector<mdark::StoreChange> ch; uint64_t now = 0; const bool ok = store.changesSince(s0, ch, now);
          int added = 0; for (auto& x : ch) if (x.kind == mdark::StoreChange::Added) ++added;
          check(ok && added == 2 && now == store.seq(), "the log says two tracks were added"); }
        for (auto& v : vids) check(store.readings(v, false).rows.size() == 2 && store.nativeGrades(v).rows.size() == 2, "the grades are in the store");
        // what the store holds is what the files hold
        { const auto fromDisk = lib->index(); const auto mem = store.index(); check(fromDisk.header == mem.header && fromDisk.rows.size() == mem.rows.size(), "store index == index.csv");
          for (size_t r = 0; r < fromDisk.rows.size(); ++r) if (fromDisk.rows[r] != mem.rows[(size_t)mem.findRow("id", fromDisk.get(r, "id"))]) check(false, "an index row differs"); }
        { const auto d = lib->grades(vids.back(), 96000), m = store.readings(vids.back(), false); check(d.rows.size() == m.rows.size(), "readings == grades at 96 kHz"); }
        for (auto& v : vids) check(store.readings(v, true).rows.size() == 2, "the level-matched grades are in the store");
        // window data: read once, kept
        const std::vector<juce::String> ids{ra.id, rb.id};
        check(store.loadWindows(key, ids) == 2 && store.windowsKept(key) == 2, "window data read for the two tracks");
        check(store.loadWindows(key, ids) == 0, "second ask reads nothing");
        const auto w1 = store.windows(key, ra.id);
        check(w1 != nullptr && !w1->values.empty() && !w1->names.empty() && w1->sr > 1000.0, "window data usable");
        // your values change: only values, no window data touched
        s0 = store.seq();
        lib->setUserValue(ra.id, "genre", "Test genre");
        check(store.userValuesOf(ra.id)["genre"] == "Test genre", "your value is in the store at once");
        { std::vector<mdark::StoreChange> ch; uint64_t now = 0; store.changesSince(s0, ch, now); check(ch.size() == 1 && ch[0].kind == mdark::StoreChange::Values && ch[0].id == ra.id, "one Values change for one track"); }
        check(store.windows(key, ra.id) == w1 && store.windowsKept(key) == 2, "window data untouched by a value change");
        lib->setUserValue(ra.id, "genre", "");
        check(store.userValuesOf(ra.id).count("genre") == 0, "an emptied value is gone");
        // a third track tags on the end; the other two keep their data
        s0 = store.seq();
        const auto rc = lib->analyse(c);
        check(store.trackCount() == 3, "third track appended");
        check(store.windows(key, ra.id) == w1, "the first track's window data is the very same object (nothing rebuilt)");
        check(store.loadWindows(key, {ra.id, rb.id, rc.id}) == 1 && store.windowsKept(key) == 3, "only the new track's window data was read");
        { std::vector<mdark::StoreChange> ch; uint64_t now = 0; store.changesSince(s0, ch, now); int added = 0; for (auto& x : ch) if (x.kind == mdark::StoreChange::Added && x.id == rc.id) ++added; check(added == 1, "one Added change for the new track"); }
        // adding the same file again changes nothing
        s0 = store.seq();
        check(lib->analyse(c).status == mdark::AnalyseOutcome::AlreadyThere && store.seq() == s0, "an already-known file changes nothing");
        { //moved: the new place is kept. A second copy, while the first is still there, changes nothing
            const juce::File sub = tmp.getChildFile("moved"); sub.createDirectory(); const juce::File there = sub.getChildFile(c.getFileName()), copy = sub.getChildFile("copy.wav");
            auto place = [&] { const auto t = lib->index(); const int r = t.findRow("id", rc.id); return r < 0 ? juce::String() : t.get((size_t)r, "source_path"); };
            c.copyFileTo(copy); lib->analyse(copy); check(place() == c.getFullPathName(), "a second copy leaves the location alone");
            copy.deleteFile(); c.moveFileTo(there); check(lib->analyse(there).status == mdark::AnalyseOutcome::AlreadyThere && place() == there.getFullPathName(), "a moved file's new location is kept");
            there.moveFileTo(c); lib->analyse(c); check(place() == c.getFullPathName(), "and back again");
        }
        // lean records are read once and kept
        lib->buildLeanRecords(false, false);
        const auto l1 = store.lean(ra.id);
        check(l1 != nullptr && store.lean(ra.id) == l1, "lean record read once, then kept");
        // removing a track
        s0 = store.seq();
        lib->removeTrack(rb.id);
        check(store.trackCount() == 2 && store.readings(vids.back(), false).rows.size() == 2 && store.readings(vids.back(), true).rows.size() == 2 && store.windowsKept(key) == 2, "removed track gone everywhere");
        { std::vector<mdark::StoreChange> ch; uint64_t now = 0; store.changesSince(s0, ch, now); int rem = 0; for (auto& x : ch) if (x.kind == mdark::StoreChange::Removed && x.id == rb.id) ++rem; check(rem == 1, "one Removed change"); }
        // too far behind the log
        { std::vector<mdark::StoreChange> ch; uint64_t now = 0; check(!store.changesSince(store.seq() + 5, ch, now), "a number from the future is refused"); }
        { //only the newest Meter version is worked with, and what older ones left behind can be cleared out without losing anything still needed
            const juce::String newest = vids.back(), family = mdark::Library::windowSource(newest); const juce::File root = tmp.getChildFile("lib"), tracks = root.getChildFile("tracks");
            check(vids.size() == 1 && mdark::Library::knownIds().size() > 1, "one Meter version in use");
            check(root.findChildFiles(juce::File::findFiles, false, "grades-*.csv").size() == 4, "four grade files (own rate, 44.1, 96 and level-matched), all of the newest version");
            std::vector<std::string> n1, n2; std::vector<float> v1, v2;
            check(tracks.getChildFile(ra.id + ".core-" + family + ".csv.gz").existsAsFile() && lib->readCore(ra.id, newest, n1, v1) && lib->readCoreAt(ra.id, newest, 96000, n2, v2) && !v1.empty() && !v2.empty(), "the newest version's windows are stored and found");
            juce::String other; for (auto& v : mdark::Library::knownIds()) if (mdark::Library::windowSource(v) != family) other = v; //an older version that measured differently
            const auto had = lib->gradeFile(newest, mdark::Library::kMatched);
            root.getChildFile("grades-" + other + ".csv").replaceWithText("id,grade\r\n"); root.getChildFile("grades-" + other + "~matched.csv").replaceWithText("id,grade\r\n");
            tracks.getChildFile(ra.id + ".core-" + other + ".csv.gz").replaceWithText("old"); tracks.getChildFile(ra.id + ".core-" + other + "@96000.f32.gz").replaceWithText("old"); tracks.getChildFile(ra.id + ".core.csv").replaceWithText("old");
            tracks.getChildFile("feedfeedfeedfeed.core-" + other + ".csv.gz").replaceWithText("all there is for this track");
            const int before = tracks.getNumberOfChildFiles(juce::File::findFiles); const auto d = lib->oldVersionData(false);
            check(d.files == 5 && d.kept == 1 && d.bytes > 0 && tracks.getNumberOfChildFiles(juce::File::findFiles) == before, "counting old data deletes nothing");
            lib->oldVersionData(true);
            check(tracks.getNumberOfChildFiles(juce::File::findFiles) == before - 3 && tracks.getChildFile("feedfeedfeedfeed.core-" + other + ".csv.gz").existsAsFile(), "old data goes, except a track's only data");
            check(lib->readCore(ra.id, newest, n1, v2) && v1 == v2 && lib->readCoreAt(ra.id, newest, 96000, n2, v2) && lib->gradeFile(newest, mdark::Library::kMatched).rows == had.rows && lib->oldVersionData(false).files == 0, "the current grades and windows are untouched");
            tracks.getChildFile("feedfeedfeedfeed.core-" + other + ".csv.gz").deleteFile();
        }
        { //several files side by side give exactly what one at a time gives, and the same audio twice in one batch is one track
            std::vector<juce::File> f; for (int i = 0; i < 6; ++i) f.push_back(makeWav("p" + juce::String(i) + ".wav", 90.0*(i + 1))); { const juce::File twin = tmp.getChildFile("p0 again.wav"); f[0].copyFileTo(twin); f.push_back(twin); }
            mdark::Library one(tmp.getChildFile("one")), many(tmp.getChildFile("many")); for (auto& x : f) one.analyse(x);
            { std::atomic<size_t> next{0}; std::vector<std::thread> th; for (int k = 0; k < 4; ++k) th.emplace_back([&] { for (size_t i; (i = next++) < f.size();) many.analyse(f[i]); }); for (auto& t : th) t.join(); }
            const auto i1 = one.index(), i2 = many.index(); check(i1.rows.size() == 6 && i2.rows.size() == 6, "six different songs either way");
            bool same = true; for (int rate : {0, 44100, 96000, 1}) { const auto g1 = one.gradeFile(vids.back(), rate), g2 = many.gradeFile(vids.back(), rate); same = same && g1.rows.size() == 6 && g2.rows.size() == 6;
                for (size_t r = 0; r < g1.rows.size(); ++r) { const int q = g2.findRow("id", g1.get(r, "id")); same = same && q >= 0; if (q >= 0) for (auto& c : g1.header) if (c != "scored") same = same && g1.get(r, c) == g2.get((size_t)q, c); } }
            check(same, "the same grades either way");
        }
        { //the table files: awkward cells survive a round trip
            const juce::File tf = tmp.getChildFile("cells.csv"); mdark::Table t; t.header = {"id", "a", "b"}; t.rows = {{"1", "with, comma", "say \"hi\""}, {"2", juce::String::fromUTF8("Beyonc\xc3\xa9 \xe2\x80\x99"), "two\nlines"}, {"3", "", "tab\there"}, {"4", "short"}};
            t.save(tf); mdark::Table u; u.load(tf); bool ok = u.header == t.header && u.rows.size() == 4; for (size_t r = 0; ok && r < 4; ++r) for (auto& c : t.header) ok = ok && t.get(r, c) == u.get(r, c); check(ok, "cells with commas, quotes, accents, line breaks and tabs");
        }
        // share packs: names travel (no paths), a second import updates, and a store that already looked at lean-shared sees the new records
        {
            lib->setUserValue(rc.id, "title", "Cee Song"); lib->setUserValue(rc.id, "artist", "Tester");
            const juce::File named = tmp.getChildFile("named.mdarkpack"), anon = tmp.getChildFile("anon.mdarkpack");
            check(lib->exportPack(named, true, {ra.id, rc.id}, true) == 2 && lib->exportPack(anon, true, {ra.id, rc.id}, false) == 2, "two packs written");
            auto lib2 = std::make_shared<mdark::Library>(tmp.getChildFile("lib2"));
            mdark::TrackStore store2(lib2);
            check(store2.sharedIds().empty(), "nothing shared yet (and the store has looked)");
            std::vector<juce::String> fresh; int upd = -1;
            lib2->importPack(named, nullptr, &fresh, &upd);
            check(fresh.size() == 2 && upd == 0, "2 new, 0 updated");
            check(store2.sharedIds().size() == 2, "the store sees the imported records at once");
            const auto sa = store2.shared(ra.id), sc = store2.shared(rc.id);
            check(sa != nullptr && sa->get("name") == "a", "a name from the file name, without folder or extension");
            check(sc != nullptr && sc->get("name") == "Tester - Cee Song" && sc->get("title") == "Cee Song", "your values win for the name and tags");
            check(sa != nullptr && sa->get("source_path").empty() && sa->get("file").empty(), "no paths in a shared record");
            fresh.clear(); lib2->importPack(named, nullptr, &fresh, &upd);
            check(fresh.empty() && upd == 2, "importing again: 0 new, 2 updated");
            lib2->importPack(anon, nullptr, nullptr, &upd);
            const auto sa2 = store2.shared(ra.id);
            check(sa2 != nullptr && sa2->get("name").empty() && sa2->get("title").empty() && sa2->get("artist").empty(), "an anonymous pack carries no names, artists or titles (and the store shows the new copy)");
            check(store2.windows({vids.back(), 0, true}, ra.id) != nullptr, "a full pack's replay block can be replayed");
        }
        tmp.deleteRecursively();
        std::cout << (bad == 0 ? "Track store checks: all passed\n" : "Track store checks: FAILED\n");
        return bad == 0 ? 0 : 1;
    }
    if (fillTags) {
        mdark::Library flib(library);
        mdark::tagfill::Options o; o.musicBrainz = !foldersOnly; o.discogs = !foldersOnly && discogsToken.isNotEmpty(); o.discogsToken = discogsToken;
        const auto sum = mdark::tagfill::fill(flib, o, [](int d, int t, const juce::String& m) { if (d % 50 == 0) std::cout << d << "/" << t << "  " << m << "\n"; }, {});
        std::cout << "Tag fill: " << sum.genres << " genres, " << sum.years << " years, " << sum.artists << " artists, " << sum.albums << " albums filled (" << sum.lookups << " lookups, " << sum.failures << " failed). Nothing was overwritten.\n";
        return 0;
    }
    if (inputs.isEmpty() && argc < 3 && !rescan && !levels && !fitHints && !lean && exportPack.isEmpty() && importPack.isEmpty() && charts == juce::File() && valuesCsv == juce::File()) {std::cout << "No audio files given. Try --help\n"; return 1;}
    mdark::Library lib(library);
    std::cout << "Library: " << library.getFullPathName() << "\n";
    if (const int up = lib.upgradeOldRows()) std::cout << "Filled in newer values for " << up << " tracks already in the library\n";
    if (rescan) {
        const int want = lib.tracksNeedingRescan();
        const int n = lib.rescanLibrary({}, [](int d, int t, const juce::String& f) { std::cout << "rescanned " << d << "/" << t << "  " << f << "\n"; }, [](const juce::String& m) { std::cout << m << "\n"; });
        std::cout << "Rescan: " << n << " of " << want << " tracks scanned again, " << lib.lastNoAudio << " left as they were\n";
    }
    if (lean) {
        const auto rep = lib.buildLeanRecords(lean == 2, lean == 2, {}, [](int d, int t) { if (d % 100 == 0 || d == t) std::cout << "lean records " << d << "/" << t << "\n"; });
        std::cout << "Lean records: " << rep.built << " built, " << rep.kept << " already there, " << rep.noData << " without window data";
        if (rep.built > 0) std::cout << ". Average " << juce::String(rep.bytesAll/rep.built/1024.0, 1) << " KB each (replay block " << juce::String(rep.bytesReplay/rep.built/1024.0, 1) << " KB), total " << juce::String(rep.bytesAll/1048576.0, 1) << " MB";
        if (lean == 2) std::cout << ". Replay mismatches: " << rep.mismatches;
        std::cout << "\n";
        if (lean == 2 && rep.mismatches > 0) return 3;
    }
    if (exportPack.isNotEmpty()) {
        std::vector<juce::String> ids; const auto t = lib.index();
        for (size_t r = 0; r < t.rows.size(); ++r) ids.push_back(t.get(r, "id"));
        const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile(exportPack);
        const int n = lib.exportPack(out, fullPack, ids, !packNoNames);
        std::cout << "Pack: " << n << " records written to " << out.getFullPathName() << " (" << (fullPack ? "full" : "display") << (packNoNames ? ", no names" : ", with names") << ", " << juce::String((double)out.getSize()/1024.0, 1) << " KB)\n";
    }
    if (valuesCsv != juce::File()) std::cout << lib.importCsv(valuesCsv) << "\n"; //the Library's "Import CSV"
    if (deepTries != 0) { //gradeLAB's deep search, on every track with the newest Meter's windows (level-matched)
        using namespace mdark::hits; mdark::Table idx; idx.load(lib.folder.getChildFile("index.csv")); const auto ver = mdark::tunableVersionId(); const auto keys = tagKeys(lib.customColumns()); const auto user = lib.userValues();
        std::vector<Tag> tags(idx.rows.size()); for (size_t r = 0; r < tags.size(); ++r) {const auto u = user.find(idx.get(r, "id")); if (u != user.end()) tags[r] = readTag(keys, u->second);}
        const auto side = sidesOf(tags, Versus::ChartScore); std::vector<DeepSong> songs;
        for (size_t r = 0; r < tags.size(); ++r) { auto w = std::make_shared<mdark::WindowData>(); if (!lib.readCoreAt(idx.get(r, "id"), ver, 96000, w->names, w->values) || w->names.empty()) continue;
            DeepSong s; s.id = idx.get(r, "id"); s.artist = idx.get(r, "artist"); s.year = songYear(tags[r]); s.side = side[r]; s.names = std::shared_ptr<const std::vector<std::string>>(w, &w->names); s.values = [w]() -> const std::vector<float>& {return w->values;}; s.info = {idx.get(r, "file"), juce::String(tags[r].score, 1)}; songs.push_back(std::move(s)); }
        if (deepTries == -2) { const auto t1 = juce::Time::getMillisecondCounterHiRes(); const auto q = rulesTest(songs, {"file", "chart_score"}, lib.folder, [](double, const juce::String&) {}, [] {return 0;}); std::cout << lib.folder.getChildFile("rules-result.txt").loadFileAsString() << q.problem << "\n" << juce::String((juce::Time::getMillisecondCounterHiRes() - t1)/1000.0, 1) << " s\n"; return 0; }
        if (deepTries < 0) { const auto t1 = juce::Time::getMillisecondCounterHiRes(); const auto q = shapeTest(songs, {"file", "chart_score"}, lib.folder, [](double, const juce::String&) {}, [] {return 0;}); std::cout << lib.folder.getChildFile("shape-result.txt").loadFileAsString() << q.problem << "\n" << juce::String((juce::Time::getMillisecondCounterHiRes() - t1)/1000.0, 1) << " s\n"; return 0; }
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); const auto r = deepSearch(songs, {"file", "chart_score"}, lib.folder, deepTries, [&](double d, const juce::String& what) {std::cerr << "\r" << juce::String(100*d, 1) << "%  " << what << "        ";}, [] {return 0;});
        std::cerr << "\n"; std::cout << lib.folder.getChildFile("deep-result.txt").loadFileAsString() << (r.problem.isEmpty() ? "" : r.problem + "\n") << juce::String((juce::Time::getMillisecondCounterHiRes() - t0)/1000.0, 1) << " s\n"; return 0;
    }
    if (hitTarget) { //measures what is new and grades every track against the hits in the library
        using namespace mdark::hits; auto rd = loadHitReadings(lib); const auto ver = mdark::tunableVersionId(); mdark::Table idx; idx.load(lib.folder.getChildFile("index.csv")); int done = 0;
        for (size_t r = 0; r < idx.rows.size(); ++r) { const auto id = idx.get(r, "id"); if (rd.count(id)) continue; std::vector<std::string> names; std::vector<float> values; if (!lib.readCoreAt(id, ver, 96000, names, values) || names.empty()) continue; rd[id] = measureHit(ver, 96000, names, values); ++done; }
        saveHitReadings(lib, rd); const auto res = gradeByHits(idx, lib.userValues(), lib.customColumns(), rd, hitYears); saveHitGrades(lib, res); const auto& t = res.target;
        std::cout << done << " tracks measured, " << res.grades.size() << " graded against " << t.hits << " hits (" << res.songs.size() << " in all), " << juce::roundToInt(100*res.inside) << "% of them inside.\n"; for (int k = 0; k < mdhit::kReadings; ++k) std::cout << "  " << t.zone[k].low << "  " << t.zone[k].middle << "  " << t.zone[k].high << "\n";
        std::cout << "  swing " << t.swing0 << " " << t.swingF << " " << t.swingD << "\n  a typical hit is " << t.full.at[11] << " off, the furthest " << t.full.at[mdhit::kSteps - 1] << "\n"; return 0;
    }
    if (charts != juce::File()) {
        std::vector<mdark::hits::ChartRow> rows; const auto wrong = mdark::hits::loadCharts(charts, rows);
        if (wrong.isNotEmpty()) {std::cout << wrong << "\n"; return 1;}
        const auto m = mdark::hits::matchCharts(lib, rows);
        std::cout << "Chart tags: " << mdark::hits::applyCharts(lib, rows, m.sure) << " tracks tagged, " << m.unsure.size() << " to check, " << m.missing.size() << " of " << rows.size() << " songs not in the library\n";
        for (auto& u : m.unsure) std::cout << "  check: " << u.track << "  ->  " << rows[(size_t)u.row].name() << "  (" << u.why << ")\n";
    }
    if (importPack.isNotEmpty()) std::cout << "Pack import: " << lib.importPack(juce::File::getCurrentWorkingDirectory().getChildFile(importPack)) << "\n";
    if (levels) { //every track's grade as the file is, and level-matched
        lib.matchLevels();
        const auto vid = mdark::Library::versionIds().back();
        const auto idx = lib.index(), file = lib.grades(vid, 96000), matched = lib.gradeFile(vid, mdark::Library::kMatched);
        int complete = 0;
        for (auto& v : mdark::Library::versionIds()) complete += lib.gradeFile(v, mdark::Library::kMatched).rows.size() == idx.rows.size();
        for (size_t r = 0; r < idx.rows.size(); ++r) {
            const juce::String id = idx.get(r, "id"); const int f = file.findRow("id", id), m = matched.findRow("id", id);
            auto text = [](const mdark::Table& t, int row) { const juce::String g = row >= 0 ? t.get((size_t)row, "grade") : juce::String("?"); return g.isEmpty() ? juce::String("none") : g; };
            std::cout << "  " << idx.get(r, "file") << ":  as the file is " << text(file, f) << ",  level-matched " << text(matched, m) << "\n";
        }
        std::cout << "Level-matched: " << matched.rows.size() << " of " << idx.rows.size() << " tracks, complete in " << complete << " of " << mdark::Library::versionIds().size() << " Meter versions\n";
    }
    if (fitHints) { //what hintLAB's button works out
        const auto idx = lib.index(); std::vector<std::vector<std::string>> names(idx.rows.size()); std::vector<std::vector<float>> values(idx.rows.size()); std::vector<mdark::HintTrack> tr;
        for (size_t r = 0; r < idx.rows.size(); ++r) if (lib.readCoreAt(idx.get(r, "id"), mdark::Library::versionIds().back(), 96000, names[r], values[r])) tr.push_back({&names[r], &values[r]});
        mdark::HintSettings s;
        if (!mdark::fitHints(tr, s, 0.15)) std::cout << "Swing bars: too few tracks with window data (" << tr.size() << ", at least 5 needed)\n";
        else {std::cout << "Swing bars from " << tr.size() << " tracks:"; for (size_t i = 0; i < mdark::hintParams().size(); ++i) if (std::fabs(s.v[i] - mdark::hintParams()[i].def) > 1.0e-9) std::cout << "  " << mdark::hintParams()[i].key << " " << s.v[i]; std::cout << "\n";}
    }
    int added = 0, skipped = 0, failed = 0;
    for (auto& f : inputs) {
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        const auto r = lib.analyse(f);
        const double secs = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0;
        std::cout << (r.status == mdark::AnalyseOutcome::Added ? "added   " : r.status == mdark::AnalyseOutcome::Updated ? "updated " : r.status == mdark::AnalyseOutcome::AlreadyThere ? "skipped " : "FAILED  ")
                  << f.getFileName() << "  (" << r.message << ", " << juce::String(secs, 1) << " s)\n";
        if (r.status == mdark::AnalyseOutcome::Added || r.status == mdark::AnalyseOutcome::Updated) ++added; else if (r.status == mdark::AnalyseOutcome::AlreadyThere) ++skipped; else ++failed;
    }
    std::cout << added << " added, " << skipped << " already there, " << failed << " failed\n";
    return failed > 0 ? 2 : 0;
}
