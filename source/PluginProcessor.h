#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "chris/Current.h"
#include "Resampler.h"
#include "CubeLook.h"
#include <array>
#include <atomic>
//meterDARK's tune settings: 0-11 the hint and Detail controls, 12 = "grade" (1 = the Detail decay and fill gate also change the grade and tone colours),
//10 and 13-16 are retired (13-16 were the rate and level choices: the audio is always measured at 96 kHz and the scoring always sees level-matched windows)
static constexpr int kTuneCount = 19; //tune17 = hide hints (0 = shown), tune18 = the dark <-> bright balance point

#if (MSVC)
#include "ipps.h"
#endif

class PluginProcessor : public juce::AudioProcessor, public juce::AudioProcessorParameter::Listener
{
public:
    PluginProcessor();
    ~PluginProcessor() override;
    void parameterValueChanged(int parameterIndex, float newValue) override;
    void parameterGestureChanged(int parameterIndex, bool starting) override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    bool supportsDoublePrecisionProcessing() const override;
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    // updateTrackProperties may be called by the host if it feels like it
    // this method calls a similar one in the editor class that updates the editor
    void updateTrackProperties(const TrackProperties& properties) override;
    void updatePluginSize(int w, int h);
    
    TrackProperties trackProperties;
    int pluginWidth;
    int pluginHeight;

   //now we can declare variables used in the audio thread
    
    enum Parameters
    {
        KNOBA,
    };
    static constexpr int n_params = 0;
    //std::array<juce::AudioParameterFloat *, n_params> params;
    //This is where we're defining things that go into the plugin's interface.
    
    struct UIToAudioMessage
    {
        enum What
        {
            NEW_VALUE,
            BEGIN_EDIT,
            END_EDIT,
            FLIP
        } what{NEW_VALUE};
        Parameters which;
        float newValue = 0.0;
    };
    //This is things the interface can tell the audio thread about.
    
    struct AudioToUIMessage
    {
        enum What
        {
            NEW_VALUE,
            PEAK_LEFT,
            PEAK_RIGHT,
            SLEW_LEFT,
            SLEW_RIGHT,
            ZERO_LEFT,
            ZERO_RIGHT,
            BEAM_LEFT,
            BEAM_RIGHT,
            DEPT_LEFT,
            DEPT_RIGHT,
            INCREMENT
        } what{NEW_VALUE};
        Parameters which;
        float newValue = 0.0;
    };
    //This is kinds of information the audio thread can give the interface.
    
    template <typename T, int qSize = 4096> class LockFreeQueue //4096
    {
      public:
        LockFreeQueue() : af(qSize) {}
        bool push(const T &ad)
        {
            auto ret = false;
            int start1, size1, start2, size2;
            af.prepareToWrite(1, start1, size1, start2, size2);
            if (size1 > 0)
            {
                dq[start1] = ad;
                ret = true;
            }
            af.finishedWrite(size1 + size2);
            return ret;
        }
        bool pop(T &ad)
        {
            bool ret = false;
            int start1, size1, start2, size2;
            af.prepareToRead(1, start1, size1, start2, size2);
            if (size1 > 0)
            {
                ad = dq[start1];
                ret = true;
            }
            af.finishedRead(size1 + size2);
            return ret;
        }
        juce::AbstractFifo af;
        T dq[qSize];
    };
    
    LockFreeQueue<UIToAudioMessage> uiToAudio;
    LockFreeQueue<AudioToUIMessage> audioToUI;

    double peakLeft = 0.0;
    double peakRight = 0.0;
    double slewLeft = 0.0;
    double slewRight = 0.0;
    double previousLeft = 0.0;
    double previousRight = 0.0;
    double zeroLeft = 0.0;
    double zeroRight = 0.0;
    double longestZeroLeft = 0.0;
    double longestZeroRight = 0.0;
    double beamLeft = 0.0;
    double beamRight = 0.0;
    double departureLeft = 0.0;
    double departureRight = 0.0;
    bool wasPositiveL = false;
    bool wasPositiveR = false;
    int windowCount = 0;
    bool audioPlaying = true;
    bool playheadMoving = false;
    float hintTune[kTuneCount] = {0.130f, 0.183f, 0.311f, 0.211f, 0.246f, 0.174f, 0.00f, 0.00f, 0.10f, 0.313f, 0.30f, 0.678f, 0.00f, 1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.516f}; //where each hint switches on (see the meter's tune controls), saved with the project
    chris::PluginProcessor chrisAudio; //Chris's original audio thread (measures each window and sends it to the display)
    float peakTrimDb = 0.0f; //display-only level trim for the peak meter, same idea as slewTrimDb
    float slewTrimDb = 0.0f; //display-only zoom for the slew meter (0 = original). Saved with the project, never touches the audio or the scoring
    //YOUR DEFAULT PRESET: the tune values and the two display trims, kept in a small file in the user's application data folder. New instances
    //start from it, and a project that lacks a value falls back to it. (The numbers in the code are the factory ones, used when there is no file.)
    float userTune[kTuneCount] = {0.130f, 0.183f, 0.311f, 0.211f, 0.246f, 0.174f, 0.00f, 0.00f, 0.10f, 0.313f, 0.30f, 0.678f, 0.00f, 1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.516f};
    int hitMode = 0, hitFrom = 0, hitTo = 0, userHitMode = 0, userHitFrom = 0, userHitTo = 0; juce::String hitGenre, userHitGenre; /*"" = every genre*/ //the hit target: 1 = shown instead of Chris's grade, and the years of the hits it aims for (0 = open). Saved with the project
    int hitBars = 7, userHitBars = 7; std::atomic<int> restores{0}; //which swing bars still have their factory limits (bit 0 foundation, 1 punch, 2 detail): those follow the years. restores: goes up when the host loads a project
    juce::int64 labApplied = 0, userLabApplied = 0; //which hintLAB export the tune settings already include (its stamp), so a newer export is taken over once and your own later changes stay
    int viewFolded = 0, viewTime = 0, userFolded = 0, userTime = 0; //which sections are folded and what the time scale shows (see AirwindowsMeter), saved with the project
    int userTransport = autoRun; int viewMode = 4, mapFolded = 0, userMode = 4, userMapFolded = 0; float mapOverDb = 0.0f, userOverDb = 0.0f; int mapTrail = 2, userTrail = 2; zoom::Saved zoomed, userZoom; juce::String mapHold; CubeLook cube, userCube; //the map view: see AirwindowsMeter (mapHold = the holds with their names, project only)
    //THE TIME SCALE: where the host was at the end of each finished window. A small ring the display reads by window number (never waits, never blocks the audio).
    struct TimeStamp {std::atomic<double> bar{-1.0}, sec{-1.0};};
    std::array<TimeStamp, 512> stamps; std::atomic<juce::int64> windowsDone{0};
    float userPeakTrim = 0.0f;
    float userSlewTrim = 0.0f;
    //WHAT CHRIS'S AUDIO LOOP IS GIVEN: a scratch copy of the audio, never the host's buffer (the host's audio passes through untouched).
    //It is converted to 96 kHz first, so a file's sample rate does not change the reading. Level matching works on his finished windows, not on the audio
    //(see PluginEditor::idle and LevelMatch.h).
    static juce::File userDefaultsFile();
    void loadUserDefaults();
    void saveUserDefaults(const float* tuneIn, float peakTrimIn, float slewTrimIn, int foldedIn, int timeIn, int modeIn, int mapFoldedIn, float overIn, int trailIn, zoom::Saved zoomIn);
    //THE TRANSPORT (the four buttons at the top right): play = always measures, pause = always holds, autoRun = with the host; on its own, without one, with the sound: it starts when something arrives and holds after two seconds of silence. Saved with the project, except pause (a project never opens with the meter standing still).
    enum {autoRun, play, pause}; std::atomic<int> transport{autoRun}; std::atomic<bool> running{true}; //running: whether the last piece of audio was measured

private:
    template <typename T> void feedChris(juce::AudioBuffer<T>& buffer, juce::MidiBuffer& midi);
    template <typename T> void runChris(juce::AudioBuffer<T>& audio, juce::MidiBuffer& midi, int hostSamples);
    void prepareAnchor(double sampleRate, int samplesPerBlock);
    bool shouldRun(float loudest, int samples); double quietFor = 10.0; //seconds since the last sound
    juce::AudioBuffer<float> scratchF;
    juce::AudioBuffer<double> scratchD;
    static constexpr double kAnchorRate = 96000.0;
    mddsp::Resampler anchorL, anchorR;
    std::vector<float> rsOutL, rsOutR, convL, convR;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
