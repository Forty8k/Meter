#pragma once

#include "AirwindowsUI.h"
#include "PluginProcessor.h"
#include "BinaryData.h"
#include "GradeTuning.h"
#include "LevelMatch.h"
#include "HitLimits.h"
#include <vector>


//==============================================================================
class PluginEditor : public juce::AudioProcessorEditor, juce::Slider::Listener
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;
    void sliderValueChanged(juce::Slider *) override;
    void sliderDragStarted(juce::Slider *) override;
    void sliderDragEnded(juce::Slider *) override;
    void sliderDragInternal(juce::Slider *, bool started);
    void updateTrackProperties();
    void updatePluginSize();
    void idle();
    void resetChris();
    template <typename M> void takeScores(const M& c);

    struct IdleTimer : juce::Timer
        {
            IdleTimer(PluginEditor *ed) : ed(ed) {}
            ~IdleTimer() = default;
            void timerCallback() override { ed->idle(); }
            PluginEditor *ed;
        };


private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    PluginProcessor& processorRef; //quick ref
    
   std::unique_ptr<IdleTimer> idleTimer;
   juce::Component::SafePointer<juce::DocumentWindow> ownWindow; //the standalone app's window (null in a DAW)
   float lastPeakTrimSeen = 0.0f;
   int lastFoldedSeen = 0, lastTimeSeen = 0, lastModeSeen = 0, lastMapFoldedSeen = 0, lastTrailSeen = 2; float lastOverSeen = 0.0f, lastHzSeen = 150.0f, lastTopSeen = 1.1f, lastBottomSeen = 0.0f; juce::String lastHoldSeen; CubeLook lastCubeSeen; juce::int64 stateLabSeen = 0;
   float lastTuneSeen[kTuneCount] = {0.130f, 0.183f, 0.311f, 0.211f, 0.246f, 0.174f, 0.00f, 0.00f, 0.10f, 0.313f, 0.30f, 0.678f, 0.00f, 1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.516f};
   float lastSlewTrimSeen = 0.0f; //keeps the on-screen slew trim and the saved one in step, in both directions
    AirwindowsLookAndFeel airwindowsLookAndFeel;
    AirwindowsMeter meter;
    chris::AirwindowsMeter chrisMeter;   //Chris's original meter, never on screen: it does the scoring
    chrisTuned::AirwindowsMeter chrisTunedMeter; //the same with meterDARK's Detail decay and fill gate: used for the grade when "grade" is ticked
    GradeTuning gradeLab; int gradeLabCounter = 0; bool gradeLabDisabledSeen = false; bool gradeLabActive = false;
    mddsp::LevelMatch levelMatch;                                 //the same music scores the same however loud it is
    std::vector<chris::PluginProcessor::AudioToUIMessage> window; //the window still coming in
    HitTargetFile hitFile; mdhit::Target hitTarget; mdhit::Live hitLive; int lastHitModeSeen = 0, lastHitFromSeen = 0, lastHitToSeen = 0, restoresSeen = -1; juce::String lastHitGenreSeen; //the hit target, see HitLimits.h
    void applyHitTarget(bool restored); void gradeHits(); void chooseYears(); void chooseGenre(); void nameHold(int slot); void nameSection(int which); void holdMenu(int slot); void pickedHoldName(int slot, int id); void clearHolds();
    void applyGradeLab(); //puts the gradeLAB constants (or the originals) into chrisTunedMeter and sets the marker
    chris::juce::Graphics noDraw;        //where its drawing goes (nowhere)
    
    juce::Colour hostTrackColour = juce::Colours::lightgrey;
    juce::String hostTrackName = juce::String();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
