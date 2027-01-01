// AirwindowsUI by Chris Johnson
// Initial seed code for the meter created by Paul Walker on 8/23/21.

#ifndef AIRWINDOWSUI_H
#define AIRWINDOWSUI_H
#include "CubeLook.h"
#include <functional>
#include "HitTarget.h"
#include "HitHighs.h"
#include "ReadoutZones.h"
#include "SectionNames.h"
#include "PluginProcessor.h"


class AirwindowsLookAndFeel : public juce::LookAndFeel_V4
{
public:

    AirwindowsLookAndFeel()
    {
        setColour(juce::Slider::backgroundColourId, juce::Colours::red);
        setColour(juce::Slider::thumbColourId, juce::Colours::grey);
        setColour(juce::Slider::trackColourId, juce::Colours::grey);
        setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::grey);
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colours::black); //track after thumb
        setColour(juce::Slider::textBoxTextColourId, juce::Colours::grey);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::grey);
        setColour(juce::Slider::textBoxHighlightColourId, juce::Colours::grey);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::grey);
        setColour(juce::TextButton::buttonColourId, juce::Colours::lightgrey);
        setColour(juce::TextButton::buttonOnColourId, juce::Colours::lightgrey);
        setColour(juce::TextButton::textColourOffId, juce::Colours::grey);
        setColour(juce::TextButton::textColourOnId, juce::Colours::grey);
        setColour(juce::ResizableWindow::backgroundColourId, juce::Colours::lightgrey);
        
        juce::String newWidth = juce::String(); juce::String namedWidth = JucePlugin_Name; namedWidth.append("Width",1024);
        juce::String newHeight = juce::String(); juce::String namedHeight = JucePlugin_Name; namedHeight.append("Height",1024);
        juce::String namedFont = JucePlugin_Name; namedFont.append("Font",1024);
        juce::String newColour = juce::String(); juce::String namedColour = JucePlugin_Name; namedColour.append("Colour",1024);
        juce::String newImage = juce::String(); juce::String namedImage = JucePlugin_Name; namedImage.append("Image",1024);
        juce::String newApplyTrackColourAmount = juce::String(); juce::String namedApplyTrackColourAmount = JucePlugin_Name; namedApplyTrackColourAmount.append("TrackColourAmount",1024);
        juce::String newLEDColour = juce::String(); juce::String namedLEDColour = JucePlugin_Name; namedLEDColour.append("LEDColour",1024);
        juce::String newKnobMode = juce::String(); juce::String namedKnobMode = JucePlugin_Name; namedKnobMode.append("KnobMode",1024);
        juce::String newInterpolation = juce::String(); juce::String namedInterpolation = JucePlugin_Name; namedInterpolation.append("Interpolation",1024);
        juce::String newTilt = juce::String(); juce::String namedTilt = JucePlugin_Name; namedInterpolation.append("Tilt",1024);

        juce::File customSettings = juce::File::getSpecialLocation(juce::File::SpecialLocationType::userDocumentsDirectory).getChildFile("Airwindows").getChildFile("AirwindowsGlobals.txt");
        juce::String xmlFile = customSettings.loadFileAsString();
        std::unique_ptr<juce::XmlElement> body (juce::XmlDocument::parse (xmlFile));
        if ((xmlFile != juce::String()) && (xmlFile.length() > 0)) {
            for (auto* e : body->getChildIterator()) {
                if (e->hasTagName ("option")) { // find the "PARAM" sub-element
                    juce::String attributeValueAsString = e->getStringAttribute("id");
                    if (attributeValueAsString.equalsIgnoreCase("userWidth") && newWidth == juce::String()) newWidth = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedWidth)) newWidth = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userHeight") && newHeight == juce::String()) newHeight = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedHeight)) newHeight = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userFont") && newFont == juce::String()) newFont = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedFont)) newFont = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userColour") && newColour == juce::String()) newColour = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedColour)) newColour = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userImage") && newImage == juce::String()) newImage = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedImage)) {newImage = e->getStringAttribute("value"); usingNamedImage = true;}
                    if (attributeValueAsString.equalsIgnoreCase("userTrackColourAmount") && newApplyTrackColourAmount == juce::String()) newApplyTrackColourAmount = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedApplyTrackColourAmount)) newApplyTrackColourAmount = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userLEDColour") && newLEDColour == juce::String()) newLEDColour = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedLEDColour)) newLEDColour = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userKnobMode") && newKnobMode == juce::String()) newKnobMode = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedKnobMode)) newKnobMode = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userInterpolation") && newInterpolation == juce::String()) newInterpolation = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedInterpolation)) newInterpolation = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase("userTilt") && newTilt == juce::String()) newTilt = e->getStringAttribute("value");
                    if (attributeValueAsString.equalsIgnoreCase(namedTilt)) newTilt = e->getStringAttribute("value");
                }
            }
            body.release();
        }
        
        juce::File customBackground = juce::File::getSpecialLocation(juce::File::SpecialLocationType::userDocumentsDirectory).getChildFile("Airwindows").getChildFile (newImage);
        if (customBackground.existsAsFile()) {
            backgroundImage = juce::ImageFileFormat::loadFrom(juce::File(customBackground));
            blurImage = backgroundImage.rescaled(3, 3);
         }
        userWidth = newWidth.getIntValue(); if (userWidth < 8 || userWidth > 16386) userWidth = 1080;
        userHeight = newHeight.getIntValue(); if (userHeight < 8 || userHeight > 16386) userHeight = 720;
        //if you've not specified anything or your settings are crazy enough we go with defaults
        
        bool TARGET_WIN32 = false;
        bool TARGET_MAC = false;
#ifdef JUCE_WINDOWS
        TARGET_WIN32 = true;
#endif
#ifdef JUCE_MAC
        TARGET_MAC = true;
#endif
        if (newColour.length() > 0) { //something has been specified, could be anything
            useToneColor = newColour.equalsIgnoreCase("tonecolor");
            if (newColour.equalsIgnoreCase("darkmode")) {//specify it and you get it (even if system is different)
                if (TARGET_WIN32) defaultColour = juce::Colour(0xFF1A1A1A);//XP Zune 0xFF1A1A1A
                else defaultColour = juce::Colour(0xFF1C1C1E);//macOS dark mode 0xFF1C1C1E
            } else {
                if (newColour.equalsIgnoreCase("lightmode")) {//specify it and you get it (even if system is different)
                    if (TARGET_MAC) defaultColour = juce::Colour(0xFFF2F2F7);//macOS lightmode 0xFFF2F2F7
                    else defaultColour = juce::Colours::white;
                } else { //give what's being specified if at all possible, or just grey if the color is unknown
                    defaultColour = juce::Colours::findColourForName(newColour, juce::Colours::lightgrey);
                }
            }
        } else { //fall back through to default, nothing has been specified or there's no AirwindowsGlobals.txt
            if (juce::Desktop::getInstance().isDarkModeActive()) {//whatever the system, user's running dark mode
                if (TARGET_WIN32) defaultColour = juce::Colour(0xFF1A1A1A);//XP Zune 0xFF1A1A1A
                else defaultColour = juce::Colour(0xFF1C1C1E);//macOS dark mode 0xFF1C1C1E
            } else defaultColour = juce::Colours::lightgrey; //nothing specified AND not dark mode: light grey will set off the meter better :)
        } //and we have now sorted out all the color variations
        applyTrackColour = fmax(fmin(newApplyTrackColourAmount.getFloatValue(),1.0f),0.0f);
        LEDColour = juce::Colours::findColourForName(newLEDColour, juce::Colours::red);
        applyTilt = fmax(fmin(newTilt.getFloatValue(),1.0f),0.0f) * 0.5f; //value is 0-1 but in use it's 0-0.5

        knobMode = 1; //defaults to vertical 'cos I was told to
        if (newKnobMode.equalsIgnoreCase("rotary")) knobMode = 0;
        if (newKnobMode.equalsIgnoreCase("airwindows")) knobMode = 0;
        if (newKnobMode.equalsIgnoreCase("realistic")) knobMode = 0;
        if (newKnobMode.equalsIgnoreCase("vertical")) knobMode = 1;
        if (newKnobMode.equalsIgnoreCase("up and down")) knobMode = 1;
        if (newKnobMode.equalsIgnoreCase("up-and-down")) knobMode = 1;
        if (newKnobMode.equalsIgnoreCase("normal")) knobMode = 1; //I'm told vertical is customary ;)
        if (newKnobMode.equalsIgnoreCase("default")) knobMode = 1; // so here ya go ;)
        if (newKnobMode.equalsIgnoreCase("horizontal")) knobMode = 2;
        if (newKnobMode.equalsIgnoreCase("sideways")) knobMode = 2;
        if (newKnobMode.equalsIgnoreCase("horizontalvertical")) knobMode = 3;
        if (newKnobMode.equalsIgnoreCase("verticalhorizontal")) knobMode = 3;
        if (newKnobMode.equalsIgnoreCase("horizontal-vertical")) knobMode = 3;
        if (newKnobMode.equalsIgnoreCase("vertical-horizontal")) knobMode = 3;
        if (newKnobMode.equalsIgnoreCase("diagonal")) knobMode = 3;
        if (newKnobMode.equalsIgnoreCase("both")) knobMode = 3;

        alfInterpolation = 2; //defaults to bicubic 'cloud' interpolation
        if (newInterpolation.equalsIgnoreCase("none")) alfInterpolation = 0;
        if (newInterpolation.equalsIgnoreCase("off")) alfInterpolation = 0;
        if (newInterpolation.equalsIgnoreCase("nearestneighbor")) alfInterpolation = 0;
        if (newInterpolation.equalsIgnoreCase("nearest-neighbor")) alfInterpolation = 0;
        if (newInterpolation.equalsIgnoreCase("nearest neighbor")) alfInterpolation = 0; //variations on mondrian-meter
        if (newInterpolation.equalsIgnoreCase("bilinear")) alfInterpolation = 1; //option for softer definition
     }
    int userWidth;
    int userHeight;
    juce::Colour defaultColour = juce::Colours::lightgrey;
    juce::Image backgroundImage = juce::Image();
    juce::Image blurImage = juce::Image();
    juce::String newFont = juce::String();
    bool usingNamedImage = false;
    bool useToneColor = false;
    float applyTrackColour = 0.5;
    juce::Colour LEDColour = juce::Colours::red;
    int knobMode;
    int alfInterpolation;
    float applyTilt = 0.0;
};

struct AirwindowsMeter : public juce::Component
{
    void mouseDown(const juce::MouseEvent &event) override;
    void mouseDrag(const juce::MouseEvent &event) override;
    void mouseUp(const juce::MouseEvent &event) override;
    void mouseMove(const juce::MouseEvent &event) override;
    void mouseExit(const juce::MouseEvent &event) override;
    void mouseWheelMove(const juce::MouseEvent &event, const juce::MouseWheelDetails &wheel) override;
    void paint(juce::Graphics &g) override;
    void paintSmall(juce::Graphics &g); //the tiny-window view (just the grade over the dots)
    void paintFull(juce::Graphics &g);  //the normal view, see MeterView.cpp

    static constexpr int dataPoints = 5151;
    static constexpr int totalBins = 14;
    juce::Colour backdropColour = juce::Colours::white;
    juce::Colour cachedColour = juce::Colours::white;
    juce::Colour pluginColour = juce::Colours::white; //will be set to the plugin's background color: for blanking the tonecolor bars
    int displayWidth = 1280;
    int displayHeight = 720;
    unsigned long dataPosition = 0;
    double cumulativePlus = 0.0000001;
    double durationPlus = 0.000001;
    juce::String totalPackage = juce::String();
    juce::String bonusScore = juce::String();
    //Meter 0.6.4 on: the grade is this number (1 best, not shown from 1000 up). scoreBar / scoreBarWidth: how strong each meter's score is right now (height 0-199) and
    //its black line (width), drawn at the moving line in the order tone, punch, detail; wideFlash: how well the three match right now (the glow behind them).
    double numberScore = 10000.0, wideFlash = 0.0; float scoreBar[3] = {}, scoreBarWidth[3] = {};
    float traceRow[20] = {}, traceSpread = 0.0f; //Meter 0.6.6 on: how much of the score trace landed on each of the top bar's rows (1 = the busiest row), and how evenly it is spread (1 to 19)
    double scoreNub = 0.0; //Meter 0.5.9 on: the score as 0-1 (Chris draws it as a dot on the moving line); 0 before 0.5.9
    double cumulativeUp = 0.0000001, durationUp = 0.0000001; bool indicateUp = false; float animateUp = 64.0f; //Meter 0.6.0 on: steady score building (nub size, brightness, pulse)
    int hintSide[3] = {0, 0, 0}; //which end of its swing bar each section last went past: -1 low, 1 high
    float hintOpacity[3] = {0.0f, 0.0f, 0.0f};
    juce::String power = juce::String();
    juce::String detail = juce::String();
    juce::String authority = juce::String();
    double storeR;
    double storeG;
    double storeB; //these are used ONLY to draw colors on screen
    double outputR;
    double outputG;
    double outputB; //these get values applied to them to produce scores
    double cyanFix; //need this to run inside a switch statement
    double outputMax;
    double outputMin;
    double gradientMin; //need the simpler form for GFX
    double outputVol;
    double outputShift;
    double sustainedClip;
    //THE TRANSPORT at the top of the column: 0 auto, 1 play, 2 pause (PluginProcessor::transport); running: whether it measures right now
    int transport = 0; bool running = true; std::function<void(int)> onTransport;
    //SLEW TRIM: a display-only zoom of the slew meter, dragged up or down on its label in the slews strip (double-click = 0).
    //Colours, dot sizes, scores and grades always use the full-level data. This only changes where the slew dots and beam are drawn.
    float slewTrimDb = 0.0f;
    //THE VIEW (saved with the project). folded: bit 0 foundation, bit 1 punch, bit 2 detail. timeMode: 0 = bars when the host sends them, else seconds; 1 = bars; 2 = seconds.
    int folded = 0, timeMode = 0;
    struct Layout {
        float u = 1.0f, fs = 13.0f; bool any = true; int x0 = 0, x1 = 0, balY = 0, balH = 0, rulerY = 0, rulerH = 0, footY = 0, footH = 0;
        struct Sec {int railY, railH, tuneY, tuneH, barY, barH, dataY, dataH; bool open, map; int headX, x0, x1;} sec[3]; int crossY = 0, crossH = 0, crossBar = 0; /*THE THIRD MAP: its top and height, or while folded the row left of it*/ int axisH = 0, holdY = 0, holdH = 0; /*the row of holds, only above a map*/ bool cube = false; int headH = 0; float labW = 0.0f; juce::Rectangle<int> slot[5]; /*THE CUBE VIEW: the whole panel of the cube, foundation, slew, tone and the readouts (empty = no room)*/ bool wide = false; /*the maps under each other over the whole width: their colour bars run in time, in line with the balance bar*/ //map = drawn as a map; headX: where its panel starts; x0 to x1: its swing bar and colour bar
    };
    //THE MAP VIEW (viewMode 1): foundation and detail as maps with the time taken out (each dot one window, fading over about 8 seconds), punch as the usual strip underneath.
    //It has its own folding. Chris's rule for highs (his 0.6.8 video): dots past full scale may go as high as the RMS line of the section above, so a louder mix may have more of them. Measured on the hits (30 Dec 2026) that line is where highs REACH, not a ceiling: the brightest 1 in 100 moments of the typical hit sit on it, lower in the 60s, higher now, and bigger hits go past it more. So the line is drawn where the hits of your years and genre reach (HitHighs.h), and dots past it only turn yellow while more of them are than in the hits. overDb: how many dB further than the hits you let them go.
    //viewMode 2 = the same maps, each over the whole width and under each other.
    //viewMode 3 = both maps side by side and THE THIRD MAP under them (his idea, 31 Dec 2026): foundation's Hz across, tone up (warm to bright), the level left out except that louder dots are bigger. With the other two these are the three sides of one box. Its fold is bit 3 of mapFolded.
    //In everything that takes a map: 0 = foundation, 1 = tone (detail), 2 = Hz v tone.
    int viewMode = 0, mapFolded = 0; float overDb = 0.0f; static constexpr int viewModes = 5; static constexpr int maps = 3; bool mapView() const {return viewMode != 0;}
    int foldNow() const {return mapView() ? mapFolded : folded;}
    static constexpr float topUsual = 1.1f, pitchLow = -2.0f, pitchMost = 201.0f; //the fixed scales the holds are kept on: height (the square root of the level; 1.1 only for the oldest ones) and foundation's bass position (199 - the timeline's), from 20 Hz
    //THE ZOOM (1 Jan 2027, see CubeLook.h): draw a box on a flat picture, drag or wheel over a scale, or wheel over a picture. lens = what is shown, on its way to zoomGoal(); the "zoom" switch goes back and forth between the last one and the usual view. Nothing but the pictures follows it.
    zoom::View lens; zoom::Saved zoomSaved; zoom::View zoomGoal() const {return zoomSaved.on ? zoomSaved.view : zoom::View();} bool zoomSet() const {return !zoomSaved.view.usual();}
    void setZoom(int axis, float lo, float hi, bool now); void zoomBy(int axis, float at, float by); float alongScale(juce::Point<float> p) const; float wheelLeft = 0.0f, wordsAt = 0.0f; /*wordsAt: how far under the pin its words stand, eased*/ void fullView() {zoomSaved.on = false; move();}
    int axisOf(int map, bool up) const {return map == 2 ? (up ? zoom::tone : zoom::hz) : up ? zoom::level : map == 1 ? zoom::tone : zoom::hz;}
    int scaleMap = -1, scaleAxis = 0, scaleEnd = 0; bool scaleUp = false; float scaleFrom = 0.0f, scaleHeld = 0.0f; zoom::View scaleWas; /*the scale that is being dragged: its map, which one, the end that moves (-1 low, 1 high, 0 both), where you took hold of it and what stood there*/
    int boxMap = -1, pressSwap = -1; juce::Point<float> boxFrom, boxTo; bool boxed = false; /*the box you are drawing; pressSwap: the small picture a click (not a drag) gives the big place*/
    struct Mover : juce::Timer {AirwindowsMeter& m; double last = 0.0; explicit Mover(AirwindowsMeter& o) : m(o) {} void timerCallback() override {m.moving();}} mover{*this}; void move() {if (!mover.isTimerRunning()) {mover.last = juce::Time::getMillisecondCounterHiRes(); mover.startTimerHz(60);} repaint();} void moving(); bool turning = false; /*the cube is on its way back to the corner view*/
    static constexpr float toneSpan = 24.0f; //the holds' tone scale: this many dB duller and brighter than a blue dot
    float toneAt(float reading) const {return lens.place(zoom::tone, lab.toneCentre + (reading - 0.5f)*2.0f*lab.toneRange);} //where a detail reading sits across the map, 0-1 (outside that: not in the picture)
    float levelAt(float dB) const {return lens.place(zoom::level, zoom::heightAt(dB));} float pitchAt(float pitch) const {return lens.place(zoom::hz, pitch);}
    struct MapDot {float x = 0.0f, y = 0.0f, over = -100.0f, pitch = 0.0f, tall = 0.0f, tone = 0.0f; bool in = true;}; //x and y 0-1 across the picture (y up), over = dB past full scale (detail), pitch = foundation's position, tall = the height and tone = dB against a blue dot, whatever is shown; in: inside the picture
    //every window since the start (or the last double-click), so the dots can stay longer than the timeline is wide
    struct MapWin {float peak[2], slew[2], zero[2], lift, limit, sec; /*limit: how far from full scale Chris's line for highs is at that moment, in dB, as if the music were at full level (so a quiet mix reads the same)*/ float read[3]; /*what the three swing bars read then*/ float oct[2] = {}, db[2] = {}, tone[2] = {}; bool dot[2] = {}; /*the same for the readouts: octaves, dB and dB of tone of each dot (dot: loud enough to count)*/ float lean = 0.0f, high = -200.0f, loud = -90.0f; /*the window's tone; how far its highs are from Chris's line; its loudness*/ juce::uint8 kind = 0; /*0 no music, 1 warm (green), 2 balanced (blue), 3 bright (red)*/}; std::vector<MapWin> mapLog; static constexpr size_t mapLogMost = 84400; //an hour, then the oldest quarter goes
    //HOW LONG THE DOTS STAY: 0 = all of them, for good (the "dots" marker: drag up or down, double-click = the usual). In bars while the time scale runs in bars, else seconds: 4 bars at 120 = 8 s
    static constexpr int trailSteps = 7, trailUsual = 2; static constexpr int trailSec[trailSteps] = {2, 4, 8, 15, 30, 60, 0}, trailBar[trailSteps] = {1, 2, 4, 8, 16, 32, 0}; double barStep = 0.0, barLast = -1.0; /*bars in one window, from the host*/ int trail = trailUsual;
    bool trailInBars() const {return timeMode != 2 && barStep > 0.0;}
    int focusSpan() const {return viewMode == 4 && look.len > 0 ? look.len : trailWindows();} int trailWindows() const {const int t = juce::jlimit(0, trailSteps - 1, trail); if (trailSec[t] == 0) return 0; return trailInBars() ? juce::jlimit(12, 6000, juce::roundToInt((double)trailBar[t]/barStep)) : trailSec[t]*44100/1881;} //0 = all
    juce::String trailText() const {const int t = juce::jlimit(0, trailSteps - 1, trail); if (trailSec[t] == 0) return "dots: all"; return trailInBars() ? "dots: " + juce::String(trailBar[t]) + (trailBar[t] == 1 ? " bar" : " bars") : "dots: " + juce::String(trailSec[t]) + " s";}
    struct MapLayer {juce::Image image; size_t drawn = 0; std::array<float, 7> made{}; /*the zoom and the line for highs when it was drawn*/} mapLayer[maps]; //"all": the older dots are drawn once, into a picture
    //viewMode 4 = THE CUBE (his idea, 31 Dec 2026; drawn in CubeView.inc): the three maps are the sides of one box, Hz across, dB up, tone deep. The cube has the big place and the maps are equal squares beside it; a click on one swaps them. Punch runs along the bottom as the timeline.
    bool cubeView() const {return viewMode == 4;}
    CubeLook look; //main: what has the big place (0 cube, 1 foundation, 2 slew, 3 tone, 4 the readouts). show: bit 1 the red area, bit 2 the dots as one soft cloud.
    //THE FOCUS: which part of the music the cube, the squares and the readouts show. It follows the newest until it is moved; then it stands still (parked) until "back to live". It never touches a grade.
    juce::int64 focusEnd = -1; //how long it is: look.len. This is the number since the start of the first window after it (-1 = live)
    bool parked() const {return cubeView() && focusEnd >= 0;}
    struct Range {int from = 0, to = 0; int size() const {return to - from;}}; Range shown() const; static constexpr int focusLeast = 12; //half a second
    void backToLive() {focusEnd = -1; repaint();} /*(its length stays as you set it)*/ float secOf(int i) const; juce::String focusText() const;
    std::vector<std::pair<juce::Rectangle<float>, int>> focusBox() const; //its pieces in punch (two when it runs round the edge), each with which ends are its own: bit 0 left, bit 1 right
    int colOf(int i) const {const int n = (int)mapLog.size(), cols = columns(), age = n - 1 - i; return age < 0 || age >= cols - 1 ? -1 : ((int)dataPosition - 1 - age + 2*cols)%cols;} //the column of a window in punch, -1 = no longer there
    int focusGrab = 0; float focusFrom = 0.0f; Range focusWas; bool pressStill = false; /*still a click, not a drag*/ float turnFrom[2] = {}; //what is being dragged: 1 left end, 2 right end, 3 the middle, 4 a new one, 5 the cube
    void focusDrag(float x);
    //WHAT THE READOUTS SAY about the part that is shown, whatever its length: how much of it is past the line, bright, balanced and warm (by the colours of the dots; together everything that is music), and how wide the dots lie apart: nine in ten of them are inside it (octaves, dB, dB of tone). That is what you see of a cloud; the standard deviation it used to show is about a third of it.
    //Windows more than 20 dB under the song's usual loudness do not count. The first 10 seconds do not count either once the whole song is shown, as in the hits (HitSpread.h). Box volume went on 1 Jan 2027: it was the three spreads multiplied, and said nothing by itself.
    struct Reads {bool ok = false; int music = 0; float share[4] = {} /*past the line, bright, balanced, warm*/, oct = 0.0f, dB = 0.0f, tone = 0.0f, highs = -1.0f; /*past the line, of all that sounds*/};
    Reads measure(Range r) const; Reads seen; hitzones::Zones zones; bool highsNow() const {return overOn;} bool overOn = false; float overLit = 0.0f; void noteOver(); void paintOver(juce::Graphics& g, juce::Rectangle<float> area, float fs, float strength) const; /*OVER: more of what is shown is past the line than in the hits, and how strongly that is lit*/ float readingNow(int k) const; int leanNow(int k) const; float litNow(int k) const; /*which end of its swing bar a section is past (-1, 0, 1), and how strongly it lights up*/ int faceNow() const {return look.pitch > 89.9f ? 3 : look.pitch > 0.1f ? 0 : look.yaw < 0.1f ? 1 : look.yaw > 89.9f ? 2 : 0;} /*the side the cube is turned to, numbered like its square; 0 = none*/
    std::array<int, 241> loudCount{}; int loudAll = 0; float usualLoud = -90.0f; /*the song's usual loudness: the middle of all its windows, in half dB steps from -120*/ void noteLoud(float loud); int songStart() const; /*its first window that is not far under that*/
    struct Across {float dB = -1.0f; int parts = 0, from = 0, to = 0;}; Across across() const; //how much the tone changes from one 8 second part of the song to the next (-1 = too little music yet), without the first and last 10 seconds and quiet gaps
    //THE TIME SLIDER in the readouts: how much of the music the cube, the maps and the readouts show, the same setting as the width of the window in punch. Smooth; short times get as much room as long ones, and the right end is the whole song.
    juce::Rectangle<float> sliderBox; float sliderAt = 0.0f, sliderFrom = 0.0f; float timeAt() const; void setTimeAt(float at); bool wholeSong() const {return focusSpan() == 0;} float shownSeconds() const {return (float)shown().size()*1881.0f/44100.0f;}
    //THE GRADE BAR: which swing bars were lit at each moment (-1, 0, 1) and the grade so far
    std::array<signed char, dataPoints+2> litHist[3]{}; std::array<float, dataPoints+2> gradeHist{}; void paintGradeBar(juce::Graphics& g, const Layout& l); std::vector<std::pair<juce::String, int>> songWords() const; /*everything the song so far is past the edge in, the worst first: the word and what it is (0-2 a section, 3 movement, -1 on target)*/
    //THE NAMES, changeable on screen: 0 foundation, 1 punch, 2 slew (how bright against how loud), 3 tone (Hz against warm to bright), 4 the cube. Inside they are only ever numbers.
    SectionNames names; std::function<void(int)> onName; int nameClick = -1; void nameAction(int which);
    void layoutCube(Layout& l) const; void paintCube(juce::Graphics& g, const Layout& l); void paintReadouts(juce::Graphics& g, const Layout& l); void paintToneBar(juce::Graphics& g, const Layout& l); float toneLit = 0.0f; int toneSide = 0; float shareAt[4] = {-1.0f, -1.0f, -1.0f, -1.0f}; /*where the four numbers under the colour bar stand, warm to over*/ int nameRoom(int k, float fs) const; /*how wide a name's place in a header is*/ void paintBorder(juce::Graphics& g, const Layout& l) const; void paintFocus(juce::Graphics& g, const Layout& l); void paintSwap(juce::Graphics& g, const Layout& l, int which) const;
    juce::Colour winColour(const MapWin& win, int ch, float over) const;
    struct Camera {float mx = 0.0f, my = 0.0f, s = 0.0f, ca = 1.0f, sa = 0.0f, cb = 1.0f, sb = 0.0f; juce::Point<float> at(float x, float y, float z) const {x -= 0.5f; y -= 0.5f; z -= 0.5f; return {mx + (x*ca + z*sa)*s, my - (y*cb + (z*ca - x*sa)*sb)*s};} float deep(float x, float y, float z) const {return ((z - 0.5f)*ca - (x - 0.5f)*sa)*cb - (y - 0.5f)*sb;}} cam; juce::Rectangle<float> cubeBox;
    bool cubeDot(const MapWin& win, int ch, float& x, float& y, float& z, float& over) const {MapDot a, b; if (!mapDot(win, ch, 0, a) || !mapDot(win, ch, 1, b) || !a.in || !b.in) return false; x = a.x; y = a.y; z = b.x; over = b.over; return true;}
    //LINKED DOTS: the dot under the mouse, on either map or in punch, is the same 43 ms in all three. Kept by its number since the start, so it stays the same one while new ones arrive.
    juce::int64 mapGone = 0, hoverWin = -1; juce::Point<float> hoverAt{-1.0f, -1.0f}; juce::Rectangle<float> mapBox[maps], punchBox; int hoverIn = -1; /*0 foundation, 2 detail, 1 punch, 3 the third map*/
    void findHover(); void paintHover(juce::Graphics& g, const Layout& l); static float hzOf(float pitch); float highsLimit() const;
    hithighs::Zone highs; float highsShare = -1.0f; bool highsOver = false; float highsAt = 0.0f; juce::int64 highsSeen = 0; int highsMusic = 0, highsPast = 0; float highsLine() const {return highs.reach + overDb;} void measureHighs(); juce::String highsText(bool shorter) const; //the share of moments past the line since the last double-click (-1 = under 10 seconds of music), and whether that is more than in the hits
    void clearMap() {focusEnd = -1; loudCount.fill(0); loudAll = 0; usualLoud = -90.0f; mapGone = 0; hoverWin = -1; mapLog.clear(); highsSeen = 0; highsMusic = highsPast = 0; highsShare = -1.0f; highsOver = false; for (auto& m : mapLayer) m = MapLayer();}
    bool mapDot(const MapWin& win, int ch, int map, MapDot& d) const;
    void drawMapWin(juce::Graphics& g, const MapWin& win, int map, juce::Rectangle<float> area, float r, float alpha) const;
    void mapRing(bool detail, float& x, float& y) const;
    //THE SHAPE of foundation's dots over the last few seconds: where their middle is (position, dB), and how far they stray from it on average, sideways (what the foundation bar reads) and in dB (what the punch bar reads)
    struct MapShape {float x = 0.0f, db = 0.0f, side = 0.0f, tall = 0.0f; bool ok = false;}; MapShape mapShape() const; static constexpr float shapeReach = 2.0f; /*the outline is drawn at twice that, so most of the dots are inside it*/
    //THE HOLDS: up to eight shapes, each with a name and a colour, drawn behind both maps while they are switched on. A hold keeps everything since the start or the last double-click, however short the dots on screen are kept. All of them are saved with the project, as one text.
    static constexpr int holdSize = 64, holdMost = 8, holdNameMost = 24; static constexpr float holdTall = 2.0f; static constexpr int blobSize = 24; static constexpr float blobTall = 1.2f; //the heights a hold covers: 0 to this (its 3D shape: to blobTall, about +3 dB)
    struct Hold {juce::String data, name; bool shown = true; juce::Path shape[maps], core[maps]; /*foundation, detail, Hz v tone: nine tenths of the dots, and the densest six tenths; across the whole scale 0-1, height 0-1*/ juce::Point<float> tip[maps]; std::vector<juce::uint8> blob; float blobOver = 1.0f; std::array<float, 8> blobMade{}; juce::Image blobImage; juce::Point<float> blobTip; /*the same in 3D: foundation across, height, tone deep*/ float range = holdTall; bool used() const {return data.isNotEmpty();}};
    juce::Path holdPath(const Hold& hold, int map, juce::Rectangle<float> area, bool core = false) const; juce::Point<float> holdPoint(const Hold& hold, int map, juce::Point<float> p) const; //from a hold's own scales to what is shown, 0-1 both ways (y up)
    std::array<Hold, holdMost> holds; juce::String holdText; int holdRefused = -1; juce::uint32 holdRefusedAt = 0; int holdVersion = 0; struct HoldLayer {juce::Image image; std::array<float, 7> made{};} holdLayer[maps]; /*the shapes as drawn, redone only when something about them changes*/ //holdText = all of them as text, always in step with the list
    bool canHold() const; void takeHold(int slot); void readHolds(); void writeHolds(); static bool shapeHold(Hold& h); static void shapeBlob(Hold& h, const juce::uint8* flat, const juce::uint8* solid); void paintCloud(juce::Graphics& g); void paintBlobs(juce::Graphics& g, float strength, float fs, bool names); void clearHold(int slot); int holdCount() const {int n = 0; for (const Hold& h : holds) if (h.used()) ++n; return n;}
    void paintHoldRow(juce::Graphics& g, const Layout& l); std::function<void(int)> onHoldName, onHoldMenu; std::function<void()> onHoldClear;
    void paintMap(juce::Graphics& g, const Layout& l, int k); void paintCross(juce::Graphics& g, const Layout& l); void paintHz(juce::Graphics& g, juce::Rectangle<float> area, float under, float fs) const;
    void paintHoldShapes(juce::Graphics& g, int map, juce::Rectangle<float> area, float u); void paintHoldNames(juce::Graphics& g, int map, juce::Rectangle<float> area, float fs); void paintDots(juce::Graphics& g, int map, juce::Rectangle<float> area, float u);
    int plotW = 0; //how many windows fit across (one pixel column each), set from the layout
    bool isFull() const {return sqrt(displayHeight/600.0f*61.8f)*1.618f > 10.0f;}
    Layout layout() const;
    int columns() const {return juce::jlimit(1, 5150, isFull() ? layout().x1 - layout().x0 : displayWidth);}
    //WHAT CAN BE CLICKED: filled in as the picture is drawn, so the drawing and the clicking always agree. 0-18 = that tune setting.
    enum HitId {hitFold = 100, hitFoldAll = 103, hitTrimPeak = 110, hitTrimSlew = 111, hitTime = 120, hitTune = 121, hitSave = 122, hitFactory = 123, hitHintLab = 124, hitGradeLab = 125, hitTimeline = 130, hitMap = 131, hitWide = 132, hitAllMaps = 133, hitCubeView = 134, hitOver = 142, hitTrail = 135, hitGradeKind = 138, hitYears = 139, hitGenre = 140, hitHold = 150 /*to 157*/, hitHoldClear = 158, hitCross = 161, hitFocusLeft = 170, hitFocusRight = 171, hitFocus = 172, hitLive = 173, hitStraight = 174, hitCloud = 175, hitRed = 176, hitTurn = 177, hitPunch = 178, hitSwap = 180 /*to 184*/, hitSlider = 190, hitName = 200 /*to 204*/, hitScale = 210 /*to 215: twice the map, and one more for the scale on its left*/, hitArea = 220 /*to 222: a flat picture*/, hitPlay = 230, hitPause = 231, hitClear = 232, hitAuto = 233, hitView = 234, hitZoom = 235};
    std::vector<std::pair<juce::Rectangle<int>, int>> hits;
    int hitAt(juce::Point<int> p) const {for (size_t i = hits.size(); i-- > 0;) if (hits[i].first.contains(p)) return hits[i].second; return -1;}
    //One window as it is drawn. Positions are 0-200 from the top of its section, before the section's height is applied.
    struct ColumnView {
        float peakY[2], peakSize[2], slewUp[2], slewSize[2], bassY[2], bassSize[2], peakM[2], slewM[2], dot[2];
        bool clip[2]; float lineY[3], lineBody[3]; bool hasLine[3];
    };
    ColumnView viewColumn(unsigned long col, float peakScale, float slewScale) const;
    float rangeLo[4] = {}, rangeHi[4] = {}; //the height range of the lines on the colour bars (balance, foundation, punch, detail), eased
    float peakTrimDb = 0.0f; //the same kind of display-only trim for the peak meter (drawn positions only; clip detection and scores stay at full level)
    int trimDragging = 0; //0 = none, 1 = peak trim being dragged, 2 = slew trim being dragged, 3 = overDb, 4 = trail, 7 = the time slider
    float trimDragStart = 0.0f;
    //HINT TUNING (a small "tune" label at the bottom right shows or hides it): where each hint switches on, 0-1. Index = section*2 + (0 = the "more" hint
    //light / headroom / dark, 1 = the "less" hint heavy / squashed / bright). Saved with the project, defaults are the calibrated values.
    //FOUNDATION (static <-> busy): one reading (0-1) on one gauge with three points: tune[9] = the balance point, tune[0] = how far BELOW it counts as static,
    //tune[1] = how far ABOVE it counts as busy. The reading is how much the low end moves about, see scoreColumn. (tune[10] is retired and unused.)
    //DETAIL (dull <-> bright): the same kind of gauge: tune[18] = the balance point, tune[4] = how far BELOW it counts as dull, tune[5] = how far ABOVE it counts as bright.
    //The reading is how bright the sound is for how loud it is, see scoreColumn.
    //tune[8] = hint speed: how fast all the hint averages rise and fall (rate = 0.01 + 0.07*value)
    //tune[6] = detail decay, tune[7] = fill gate (0 = stock): keep brief bright transients from swaying the grade. Only used, and only shown, while "grade" (tune[12]) is ticked.
    //tune[12] = grade (0 or 1): when ticked, those two settings go into the scoring (a copy of Chris's meter with them added to his slew bins),
    //  so the Detail tone strip, the tone colour and the grade change too. Unticked, or with both at 0, the grade is exactly Chris's.
    //DYNAMICS: the same idea. The reading is how flat the peaks are (0 = peaks swing a lot, 1 = every window peaks at the same level), measured as how far each window's
    //peak lands from the slow mean peak level, so it does not depend on how loud the material is. tune[11] = the balance point, tune[2] = how far BELOW it counts as headroom
    //(undercompressed), tune[3] = how far ABOVE it counts as squashed (a flat line, a test tone, an over-compressed or saturated sound).
    float tune[kTuneCount] = {0.130f, 0.183f, 0.311f, 0.211f, 0.246f, 0.174f, 0.00f, 0.00f, 0.10f, 0.313f, 0.30f, 0.678f, 0.00f, 1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.516f};
    static constexpr float tuneDefault[kTuneCount] = {0.130f, 0.183f, 0.311f, 0.211f, 0.246f, 0.174f, 0.00f, 0.00f, 0.10f, 0.313f, 0.30f, 0.678f, 0.00f, 1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.516f};
    float factory[kTuneCount] = {0.130f, 0.183f, 0.311f, 0.211f, 0.246f, 0.174f, 0.00f, 0.00f, 0.10f, 0.313f, 0.30f, 0.678f, 0.00f, 1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.516f}; //tuneDefault, with the swing bars' limits for the years the hit target is set to (HitLimits.h)
    float tuneUser[kTuneCount] = {0.130f, 0.183f, 0.311f, 0.211f, 0.246f, 0.174f, 0.00f, 0.00f, 0.10f, 0.313f, 0.30f, 0.678f, 0.00f, 1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.516f}; //the saved default preset (double-click on a label goes back to this)
    std::function<void()> onSaveDefault; //set by the editor: writes tune and trims to the preset file
    juce::uint32 savedAtMs = 0;
    //LAB TUNING: the constants that shape the hint readings. Factory values below; the Analyser's hintLAB can export new ones to
    //<user app data>/meterDARK/lab-tuning.xml, which is read on start and again whenever it changes (checked about once a second).
    struct LabTuning {
        float moveRange = 44.0f; //foundation (static <-> busy): how far the bass position strays from its slow average, in meter positions, to read 1. Half of it reads as balanced
        float toneCentre = 0.0f, toneRange = 12.0f; //detail: the dots' average brightness (dB, slew against peak) that reads as the middle, and how far either side reads as fully dull / bright
        float dynRangeDb = 8.0f, followRate = 0.02f, gateDb = 18.0f, ceilRise = 0.04f, ceilFall = 0.01f;
        float keepWeight = 0.04f;
        juce::Time loadedTime; bool fromFile = false; juce::int64 stamp = 0; //stamp: tells one export from another by what is in it
        float tuneVal[kTuneCount] = {}; bool hasTune[kTuneCount] = {}; bool tuneFresh = false; //the hint trigger settings (tune0-9, 11, 18) in the file: applied once per export, see takeLabTuning
        float gateRatio() const { return gateDb == 18.0f ? 0.355f : powf(10.0f, -gateDb/40.0f); } //18 dB = the factory 0.355 exactly
        static juce::File file() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("meterDARK").getChildFile("lab-tuning.xml"); }
        void reloadIfChanged() {
            const juce::File f = file();
            if (!f.existsAsFile()) {if (fromFile) {*this = LabTuning();} return;}
            const juce::Time t = f.getLastModificationTime();
            if (fromFile && t == loadedTime && (juce::Time::getCurrentTime() - t).inSeconds() > 3.0) return; //(some systems store whole seconds, so a file this new is always looked at again)
            const juce::String content = f.loadFileAsString();
            if (fromFile && content.hashCode64() == stamp) {loadedTime = t; return;}
            std::unique_ptr<juce::XmlElement> x(juce::parseXML(content));
            if (x == nullptr || !x->hasTagName("meterlabtuning")) return;
            LabTuning n;
            auto get = [&](const char* k, float& v) {if (x->hasAttribute(k)) v = (float)x->getDoubleAttribute(k, v);};
            const bool foundation = x->hasAttribute("moveRange"); //an older hintLAB file holds the thin <-> full settings, which measured something else: those are not used
            get("moveRange", n.moveRange); n.moveRange = fmax(n.moveRange, 1.0f);
            const bool detail = x->hasAttribute("toneRange"); //the same for older detail settings (dot counting, then his lines)
            get("toneCentre", n.toneCentre); get("toneRange", n.toneRange); n.toneRange = fmax(n.toneRange, 0.5f);
            get("dynRangeDb", n.dynRangeDb); get("followRate", n.followRate); get("gateDb", n.gateDb); get("ceilRise", n.ceilRise); get("ceilFall", n.ceilFall);
            get("keepWeight", n.keepWeight);
            n.dynRangeDb = fmax(n.dynRangeDb, 0.1f);
            for (int i = 0; i < kTuneCount; ++i) {
                if (i == 10 || (i >= 12 && i <= 17)) continue; //retired / grade / level / hide hints are never set from hintLAB
                if (!foundation && (i == 0 || i == 1 || i == 9)) continue;
                if (!detail && (i == 4 || i == 5 || i == 18)) continue;
                const juce::String k = "tune" + juce::String(i);
                if (x->hasAttribute(k)) {const float v = (float)x->getDoubleAttribute(k); if (v >= 0.0f && v <= 1.0f) {n.tuneVal[i] = v; n.hasTune[i] = true; n.tuneFresh = true;}}
            }
            n.loadedTime = t; n.fromFile = true; n.stamp = content.hashCode64();
            *this = n;
        }
    } lab;
    int labCheckCounter = 24;
    juce::int64 labApplied = 0; juce::Time labOffTime; //the export the tune settings already include; and the one that was there when hintLAB was switched off here
    static bool fromLab(int i) {return i <= 5 || i == 8 || i == 9 || i == 11 || i == 18;} //the tune settings that belong with the readings
    juce::uint32 labSyncedAtMs = 0; //for the short "synced" note
    void takeLabTuning(); int labMissing = 0;
    void switchHintLab();
    bool tuneOpen = false;
    int tuneDragging = -1;
    float tuneDragStart = 0.0f;
    float moveMean = 0.0f, moveNum = 20.0f, moveDen = 1.0f; bool moveInit = false; //foundation: the slow average bass position, and how far windows stray from it. Starts balanced.
    float quietNow = 1.0f;       //the quiet fade (0-1) of the latest window: tone strips and hint opacity use it (fixed level, or relative to the track's ceiling: see relativeQuiet)
    float relativeQuiet(float p) const; //p = the window's loudness (the larger of the peak and slew readings, as Chris's outputVol squared)
    float massCeil = 0.0f;       //weight and dynamics: the track's recent peak ceiling (rises in about a second, falls back in about 4), used only for their quiet gate
    float slewHotFill = 0.0f;    //detail: how full the hottest slew bins are right now, 0-1 (shown next to the decay setting)
    float gateEffectAvg = 0.0f;  //detail: share of slew fill the gate is currently holding back (shown next to the gate setting)
    float gateKept = 0.0f, gateAll = 0.0f; //this window's slew fill after / before the gate
    float spreadMean = 0.0f, spreadAvg = 4.0f; //dynamics: slow mean of the peak level in dB, and the slow average of how far each window's peak lands from it (the spread)
    bool spreadInit = false;
    bool slewHitNow[totalBins+2] = {}, slewHitPrev[totalBins+2] = {}; //which slew bins were hit this window / last window (for the fill gate)
    //LIVE HINT DETECTORS: slow averages (only over audible windows) of how often the bass and the peaks reach their target zones,
    //plus the slew colour shares and the track's own peak ceiling. Index 0 = low end, 1 = dynamics.
    float hintUpperAvg[3] = {0.5f, 0.5f, 0.5f};
    bool hintsHidden() const {return tune[17] > 0.5f;} //the "hide hints" setting: the hint words and live hint gauges are not drawn (the tune panel still shows them so it can be switched back)
    //THE LAB MARKERS on the bottom row: "hintLAB" (hint constants from the Analyser) and "gradeLAB" (scoring constants from the Analyser). A click switches either
    //off for this meter (back to stock) and on again. gradeLabState is set by the editor: 0 = no file, 1 = active, 2 = switched off, 3 = tuned on another Meter version.
    bool hintLabDisabled = false, hintLabFile = false, gradeLabDisabled = false; int gradeLabState = 0;
    //THE HIT TARGET ("this moves and balances like a finished hit record", see HitTarget.h): hitMode 1 = the grade column shows it instead of Chris's grade. The years are the hits it aims for (0 = open).
    //All of it is set by the editor, once per window; Chris's own grade keeps running underneath, so switching is instant.
    int hitMode = 0, hitFrom = 0, hitTo = 0, hitCount = 0; /*how many hits; 0 = the built-in target*/ mdhit::Grade hitGrade; double hitSeconds = 0.0; std::function<void()> onYears, onGenre;
    juce::String hitGenreName; /*"" = every genre, else as mdhit::genreGroup() writes it*/ juce::String genreText() const {return hitGenreName.isEmpty() ? juce::String("all genres") : hitGenreName == "funk / soul" ? juce::String("soul / funk") : hitGenreName;}
    static constexpr double hitFirst = 15.0; //seconds of music before a number shows at all
    float hitShown() const {return hitSeconds >= hitFirst ? (float)hitGrade.number : 0.0f;}
    juce::String yearsText() const {auto two = [](int y) {return "'" + juce::String(y%100).paddedLeft('0', 2);}; return hitFrom <= 0 && hitTo <= 0 ? juce::String("all years") : hitFrom <= 0 ? "to " + juce::String(hitTo) : hitTo <= 0 ? "from " + juce::String(hitFrom) : hitFrom == hitTo ? juce::String(hitFrom) : two(hitFrom) + " - " + two(hitTo);}
    bool gradeTuned = false; //set by the editor: the grade and tone colours come from the tuned copy of Chris's meter (shown as * after the grade)
    float toneNum = 0.0f, toneDen = 0.0f; //detail: the dots' average brightness, louder ones counting more
    std::array<float, dataPoints+2> readHist[3]{}; //the three readings at each window: the folded foundation and detail lines
    int hintState[3] = {0, 0, 0}; //-1 = under target ("more"), 0 = fine, +1 = over target ("reduce")
    std::array<float, totalBins+2> peakTrack; //arrays can be counted from zero and have X elements
    std::array<float, totalBins+2> slewTrack; //there's a place where Meter works with <= totalBins
    std::array<float, totalBins+2> bassTrack; //let's make sure the arrays don't exceed their boundaries
    
    std::array<float, dataPoints+2> dataPL;
    std::array<float, dataPoints+2> dataPR;
    std::array<float, dataPoints+2> dataSL;
    std::array<float, dataPoints+2> dataSR;
    std::array<float, dataPoints+2> dataZL;
    std::array<float, dataPoints+2> dataZR;
    std::array<float, dataPoints+2> dataBL;
    std::array<float, dataPoints+2> dataBR;
    std::array<float, dataPoints+2> dataDL;
    std::array<float, dataPoints+2> dataDR;
    std::array<float, dataPoints+2> backR;//backdrop red channel: loud
    std::array<float, dataPoints+2> backG;//backdrop green channel: bright
    std::array<float, dataPoints+2> backB;//backdrop blue channel: bass
    std::array<float, dataPoints+2> backK{}, backP{}; //0.6.4 on: the score trace on the top bar (strength 0-1, and position)
    std::array<float, dataPoints+2> devZ; //per-meter tone history, drawn as shading behind each meter's text strip:
    std::array<float, dataPoints+2> devP; //how far that meter sits above (+) or below (-) the average of the other two
    std::array<float, dataPoints+2> devS; //zero crosses, peaks, slews. 0 = in balance

    std::array<float, dataPoints+2> barDev[3] = {}; float barNow[3] = {}; //the colour bars: the three above, slightly smoothed
    std::array<float, dataPoints+2> dataGrade{}; //the grade at each window (0 = none yet)
    //WHERE THE GRADE IS HEADING (the arrow): now against about 10 seconds ago. It keeps its last direction and only turns once the grade has clearly turned
    static constexpr int trendSpan = 234; //windows, about 10 s
    std::array<float, trendSpan> trendLog{}; int trendCount = 0, gradeDir = 0; float gradeMove = 0.0f, gradeThen = 0.0f; //gradeDir 1 = improving, -1 = dropping; gradeMove: 1 = just worth showing; gradeThen: the grade 10 s ago
    //WHICH SECTION NEEDS WORK (the ring round the grade): the one furthest past its mark, and how many seconds each has been out
    int needsWork = -1; float outFor[3] = {};
    void updateGradeDot();
    std::array<float, dataPoints+2> dataBalance{}; float balanceNow = -1.0f; //how well balanced the music is around each window (higher = better, -1 = not known yet): his score for that moment alone, smoothed over about 2 seconds
    std::array<double, dataPoints+2> timeBar{}, timeSec{}; double clockSec = 0.0; //where the host was at each window: bars from the start of the song (-1 = not known), and seconds
    void pushTime(double bar, double sec) { //sec < 0: the host has no clock, so ours runs
        if (bar < 0.0) barStep = 0.0; else if (barLast >= 0.0 && bar - barLast > 0.0005 && bar - barLast < 0.5) barStep = bar - barLast; //(a jump or a loop point is no tempo)
        barLast = bar;
        timeBar[dataPosition] = bar; timeSec[dataPosition] = sec >= 0.0 ? sec : clockSec; clockSec += 1881.0/44100.0;
    }

    std::array<float, dataPoints+2> dataG{}; //the level gain of each window, as a scale on meter positions (its square root): the dots are coloured and sized with it, never moved
    void pushPeakL(float X) {dataPL[dataPosition] = X; dataPL[dataPosition+1] = X;}
    void pushPeakR(float X) {dataPR[dataPosition] = X; dataPR[dataPosition+1] = X;}
    void pushSlewL(float X) {dataSL[dataPosition] = X; dataSL[dataPosition+1] = X;}
    void pushSlewR(float X) {dataSR[dataPosition] = X; dataSR[dataPosition+1] = X;}
    void pushZeroL(float X) {dataZL[dataPosition] = X; dataZL[dataPosition+1] = X;}
    void pushZeroR(float X) {dataZR[dataPosition] = X; dataZR[dataPosition+1] = X;}
    void pushBeamL(float X) {dataBL[dataPosition] = X; dataBL[dataPosition+1] = X;}
    void pushBeamR(float X) {dataBR[dataPosition] = X; dataBR[dataPosition+1] = X;}
    void pushDeptL(float X) {dataDL[dataPosition] = X; dataDL[dataPosition+1] = X;}
    void pushDeptR(float X) {dataDR[dataPosition] = X; dataDR[dataPosition+1] = X;}
    //newer lines from Chris's meter (0.5.6 on): where the zero cross and RMS settle (B) and how far they keep departing (D)
    std::array<float, dataPoints+2> dataBZL{}, dataBZR{}, dataDZL{}, dataDZR{}, dataBRL{}, dataBRR{}, dataDRL{}, dataDRR{};
    bool hasZeroRmsLines = false;
    int chrisVersion = 0; //the original Meter version underneath, as major*10000 + minor*100 + patch (0.5.7 = 507), set by the editor
    void pushExtra(const juce::String& what, float X) {
        std::array<float, dataPoints+2>* a = nullptr;
        if (what == "BZER_LEFT") a = &dataBZL; else if (what == "BZER_RIGHT") a = &dataBZR; else if (what == "DZER_LEFT") a = &dataDZL; else if (what == "DZER_RIGHT") a = &dataDZR;
        else if (what == "BRMS_LEFT") a = &dataBRL; else if (what == "BRMS_RIGHT") a = &dataBRR; else if (what == "DRMS_LEFT") a = &dataDRL; else if (what == "DRMS_RIGHT") a = &dataDRR;
        if (a == nullptr) return;
        (*a)[dataPosition] = X; (*a)[dataPosition+1] = X;
        hasZeroRmsLines = true;
    }
    struct ColumnMetrics {float peakL, peakR, slewL, slewR, bassL, bassR, meterZeroL, meterZeroR, psDotSizeL, psDotSizeR, slewDotSizeL, slewDotSizeR, bassDotSizeL, bassDotSizeR;};
    ColumnMetrics columnMetrics(unsigned long col) const;
    void updateHints();
    void scoreColumn(unsigned long col); //reads one finished audio window, once, as it arrives (hints and per-meter tone; the grades are Chris's)
    std::function<void()> onReset; //set by the editor: a double-click also restarts Chris's meter underneath
    void startAgain() {resetArrays(); if (onReset) onReset();} //a double-click on the clouds, and after a hold is taken
    double scoreSustainedClip = 180.0;
    void pushLevelGain(float gain) {dataG[dataPosition] = std::sqrt(gain); dataG[dataPosition+1] = dataG[dataPosition];}
    void readWindow(MapWin& w, float rms) const;
    void pushIncrement() {
        scoreColumn(dataPosition); //the window that just finished is scored here, not while painting
        const auto c = dataPosition;
        if (mapLog.size() >= mapLogMost) {const size_t gone = mapLogMost/4; mapLog.erase(mapLog.begin(), mapLog.begin() + (std::ptrdiff_t)gone); mapGone += (juce::int64)gone; for (auto& m : mapLayer) m.drawn -= std::min(m.drawn, gone);} //(what the picture holds stays)
        MapWin w{{dataPL[c], dataPR[c]}, {dataSL[c], dataSR[c]}, {dataZL[c], dataZR[c]}, dataG[c], 40.0f*std::log10(1.0f/juce::jmax(0.1f, dataG[c]) + 1.025f*std::sqrt(juce::jmax(0.0f, dataBRL[c], dataBRR[c]))), (float)timeSec[c], {readHist[0][c], readHist[1][c], readHist[2][c]}}; //(slew height 200 is full scale; the RMS line stands 205 x its square root above that)
        readWindow(w, 0.5f*(std::fabs(dataBRL[c]) + std::fabs(dataBRR[c]))); mapLog.push_back(w); noteLoud(w.loud); measureHighs();
        dataPosition++;
        if (dataPosition >= (unsigned long)columns()) dataPosition = 0;
    }

    void resetArrays(){
        clearMap(); dataPosition = 0; clockSec = 0.0; balanceNow = -1.0f; hitGrade = mdhit::Grade(); hitSeconds = 0.0; trendCount = 0; gradeDir = 0; gradeMove = gradeThen = 0.0f; needsWork = -1; for (float& f : outFor) f = 0.0f;
        for (int k = 0; k < 4; ++k) rangeLo[k] = rangeHi[k] = 0.0f;
        totalPackage = juce::String();
        bonusScore = juce::String();
        numberScore = 10000.0; wideFlash = 0.0; traceSpread = 0.0f; for (float& r : traceRow) r = 0.0f;
        for (int k = 0; k < 3; ++k) {scoreBar[k] = 0.0f; scoreBarWidth[k] = 0.0f;}
        for (int hint = 0; hint < 3; ++hint) {
            hintSide[hint] = 0; barNow[hint] = 0.0f;
            hintOpacity[hint] = 0.0f;
            hintUpperAvg[hint] = 0.5f;
            hintState[hint] = 0;
        }
        moveInit = false; moveNum = 0.5f*lab.moveRange; moveDen = 1.0f; toneNum = toneDen = 0.0f; massCeil = 0.0f; quietNow = 1.0f;
        spreadMean = 0.0f; spreadAvg = 4.0f; spreadInit = false;
        slewHotFill = 0.0f; gateEffectAvg = 0.0f; gateKept = 0.0f; gateAll = 0.0f;
        for (unsigned long b = 0; b < totalBins+2; ++b) {slewHitNow[b] = false; slewHitPrev[b] = false;}
        cumulativePlus = 0.0000001;
        durationPlus = 0.00001;
        power = juce::String();
        detail = juce::String();
        authority = juce::String();
        storeR = 1.0f;
        storeG = 1.0f;
        storeB = 1.0f;
        cyanFix = 1.0f;
        outputR = 10.0f;
        outputG = 10.0f;
        outputB = 10.0f;
        outputMin = 0.0f;
        gradientMin = 0.0f;
        outputVol = 0.0f;
        sustainedClip = 180.0f;
        scoreSustainedClip = 180.0;
        backdropColour = juce::Colours::white;
        cachedColour = juce::Colours::white;
        
        for (unsigned long count = 0; count < totalBins; ++count) //count through all the points in the array
        {
            peakTrack[count] = 0.0f;
            slewTrack[count] = 0.0f;
            bassTrack[count] = 0.0f;
        }
        for (unsigned long count = 0; count < dataPoints; ++count) //count through all the points in the array
        {
            dataPL[count] = 0.0f; dataG[count] = 1.0f; dataGrade[count] = 0.0f; gradeHist[count] = 0.0f; for (auto& h : litHist) h[count] = 0; dataBalance[count] = -1.0f; timeBar[count] = -1.0; timeSec[count] = -1.0;
            for (int k = 0; k < 3; ++k) barDev[k][count] = 0.0f;
            dataPR[count] = 0.0f;
            dataSL[count] = 0.0f;
            dataSR[count] = 0.0f;
            dataZL[count] = 0.0f;
            dataZR[count] = 0.0f;
            dataBL[count] = 0.0f;
            dataBR[count] = 0.0f;
            dataDL[count] = 0.0f;
            dataDR[count] = 0.0f;
            backK[count] = 0.0f; backP[count] = 0.0f;
            devZ[count] = 0.0f;
            devP[count] = 0.0f;
            devS[count] = 0.0f;
            dataBZL[count] = 0.0f; dataBZR[count] = 0.0f; dataDZL[count] = 0.0f; dataDZR[count] = 0.0f; //Chris's 0.5.6 lines
            dataBRL[count] = 0.0f; dataBRR[count] = 0.0f; dataDRL[count] = 0.0f; dataDRR[count] = 0.0f;
            backR[count] = pluginColour.getFloatRed();
            backG[count] = pluginColour.getFloatGreen();
            backB[count] = pluginColour.getFloatBlue();
        }
        repaint(); //and update the UI to immediately see the result
    }
};

extern AirwindowsLookAndFeel airwindowsLookAndFeel;
extern AirwindowsMeter meter;

#endif // AIRWINDOWSUI_H
