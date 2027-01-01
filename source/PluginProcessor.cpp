#include "PluginProcessor.h"
#include <type_traits>
#include "PluginEditor.h"
#include "HitLimits.h"
#ifndef M_PI
#  define M_PI (3.14159265358979323846)
#endif
#ifndef M_PI_2
#  define M_PI_2 (1.57079632679489661923)
#endif

//==============================================================================
PluginProcessor::PluginProcessor():AudioProcessor (
                    BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
){
    // (internal ID, how it's shown in DAW generic view, {min, max}, default)
    chrisAudio.host = this;
    loadUserDefaults(); //a new instance starts from the saved default preset, if there is one
    for (int i = 0; i < kTuneCount; ++i) hintTune[i] = userTune[i];
    peakTrimDb = userPeakTrim;
    slewTrimDb = userSlewTrim;
    viewFolded = userFolded; viewTime = userTime; viewMode = userMode; cube = userCube; mapFolded = userMapFolded; mapOverDb = userOverDb; mapTrail = userTrail; zoomed = userZoom; labApplied = userLabApplied;
    hitMode = userHitMode; hitFrom = userHitFrom; hitTo = userHitTo; hitGenre = userHitGenre; hitBars = userHitBars;
 }

juce::File PluginProcessor::userDefaultsFile()
{
    const auto data = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return data.getChildFile("meterDARK 3D").getChildFile("defaults.xml"); //its own, so it never changes meterDARK's
}

static float readOver(const juce::XmlElement& x, const char* key, float other) {const double v = x.getDoubleAttribute(key, (double)other); return v >= -6.0 && v <= 12.0 ? (float)v : other;}

static CubeLook readCube(const juce::XmlElement& x, const char* key, CubeLook c)
{
    const auto t = juce::StringArray::fromTokens(x.getStringAttribute(key), " ", ""); if (t.size() >= 4) c.main = juce::jlimit(0, 4, t[0].getIntValue());
    if (t.size() == 5) { //(four values: from before his default view, which then takes over)
        c.show = t[1].getIntValue() & 6; const float yaw = t[2].getFloatValue(), pitch = t[3].getFloatValue(); if (yaw >= 0.0f && yaw <= 90.0f && pitch >= 0.0f && pitch <= 90.0f) {c.yaw = yaw; c.pitch = pitch;} const int len = t[4].getIntValue(); c.len = len < 12 ? 0 : juce::jmin(len, 5150);
    }
    return c;
}
static zoom::Saved readZoom(const juce::XmlElement& x, const char* key, zoom::Saved z)
{
    const auto t = juce::StringArray::fromTokens(x.getStringAttribute(key), " ", ""); if (t.size() != 7) return z; //(a project from before 1 Jan 2027: the usual view)
    z.on = t[0] == "1"; for (int a = 0; a < zoom::axes; ++a) z.view.set(a, t[1 + 2*a].getFloatValue(), t[2 + 2*a].getFloatValue()); return z;
}
static juce::String zoomText(const zoom::Saved& z) {juce::String t(z.on ? 1 : 0); for (float v : z.view.key()) t << " " << juce::String(v, 5); return t;}
static juce::String cubeText(const CubeLook& c) {return juce::String(c.main) + " " + juce::String(c.show) + " " + juce::String(c.yaw, 2) + " " + juce::String(c.pitch, 2) + " " + juce::String(c.len);}

static int readYear(const juce::XmlElement& x, const char* key, int other) {const int v = x.getIntAttribute(key, other); return v >= 1900 && v <= 2100 ? v : 0;}

void PluginProcessor::loadUserDefaults()
{
    juce::File f = userDefaultsFile(); const bool own = f.existsAsFile();
    if (!own) f = f.getParentDirectory().getSiblingFile("meterDARK Cube").getChildFile("defaults.xml"); if (!f.existsAsFile()) f = userDefaultsFile().getParentDirectory().getSiblingFile("meterDARK").getChildFile("defaults.xml"); //until it has its own: the ones from when it was called meterDARK Cube, or meterDARK's, but in the cube view
    if (!f.existsAsFile()) return;
    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(f));
    if (xml == nullptr || !xml->hasTagName("meterdefaults")) return;
    for (int i = 0; i < kTuneCount; ++i) {
        const double v = xml->getDoubleAttribute(juce::String("tune")+juce::String(i), (double)userTune[i]);
        if (v >= 0.0 && v <= 1.0) userTune[i] = (float)v;
    }
    const int fileVer = xml->getIntAttribute("ver", 1);
    if (fileVer < 2) userTune[4] = 1.0f - userTune[4]; //older file: the dark level used to be measured the other way (dark>)
    if (fileVer < 3) {userTune[0] = 0.30f; userTune[1] = 0.30f; userTune[9] = 0.50f; userTune[10] = 0.30f;} //older file: the weight settings measured something else, so they restart from the new defaults
    else if (fileVer < 4) { //version 3 used a narrower scale with balance at .45: stretch it so the same trigger points are kept
        userTune[0] = fmin(userTune[0]*1.765f, 0.98f); userTune[1] = fmin(userTune[1]*1.765f, 0.98f);
        userTune[9] = fmin(fmax(0.5f + (userTune[9] - 0.45f)*1.765f, 0.0f), 0.98f);
    }
    if (fileVer < 5) userTune[5] = fmin(1.0f - powf(1.0f - userTune[5], 3.375f), 0.98f); //version 5 spread the bright reading (13.5 instead of 4): same trigger point, new number
    if (fileVer < 6) {userTune[2] = 0.30f; userTune[3] = 0.30f; userTune[11] = 0.50f;} //older file: the dynamics settings measured something else, so they restart from the new defaults
    if (fileVer < 7) {userTune[6] = 0.0f; userTune[7] = 0.0f; userTune[12] = 0.0f;} //version 7: Detail decay and fill gate start at 0 (stock)
    if (fileVer < 10) userTune[17] = 1.0f; //version 10: hide hints (tune17); hidden is the default now
    if (fileVer < 16) {userTune[4] = userTune[5] = 0.30f; userTune[18] = 0.50f;} //version 16: detail reads the average of its dots, so its marks restart
    if (fileVer < 14) {userTune[0] = userTune[1] = 0.35f; userTune[9] = 0.50f; userTune[17] = 0.0f;} //version 14: foundation is static <-> busy on a scale that fits real music, so its settings restart; the swing bars show
    userTune[13] = userTune[14] = 1.0f; //rate and level have no controls any more: whatever was clicked before, a file now holds the values in use (96 kHz, matched)
    if (fileVer < 11) {userTune[0] = 0.30f; userTune[1] = 0.30f; userTune[9] = 0.50f; userTune[4] = 0.30f; userTune[5] = 0.30f; userTune[18] = 0.50f;} //version 11: weight is thin <-> full and dark <-> bright is one gauge, so those settings measure something else and restart from the new defaults
    //version 17: the swing bars' factory limits come from the hits. A file that still holds the round numbers from before takes them; what you set yourself stays
    if (fileVer < 17) userHitBars = hitlimits::upgrade(userTune, AirwindowsMeter::tuneDefault); else userHitBars = xml->hasAttribute("hitbars") ? xml->getIntAttribute("hitbars") & 7 : hitlimits::followed(userTune, AirwindowsMeter::tuneDefault);
    userHitMode = juce::jlimit(0, 1, xml->getIntAttribute("hit", 0)); userHitFrom = readYear(*xml, "hitfrom", 0); userHitTo = readYear(*xml, "hitto", 0); userHitGenre = xml->getStringAttribute("hitgenre").substring(0, 40);
    const double pt = xml->getDoubleAttribute("peaktrim", 0.0);
    const double st = xml->getDoubleAttribute("slewtrim", 0.0);
    userPeakTrim = (pt <= 0.0 && pt >= -24.0) ? (float)pt : 0.0f;
    userSlewTrim = (st <= 0.0 && st >= -24.0) ? (float)st : 0.0f;
    userLabApplied = xml->getStringAttribute("labexport").getLargeIntValue();
    userFolded = xml->getIntAttribute("folded", 0) & 7; userTime = juce::jlimit(0, 2, xml->getIntAttribute("timescale", 0));
    userMode = own ? juce::jlimit(0, 4, xml->getIntAttribute("view", 4)) : 4; userCube = readCube(*xml, "cube", {}); userMapFolded = xml->getIntAttribute("mapfolded", 0) & 15; userOverDb = readOver(*xml, "overlimit", 0.0f); userTrail = juce::jlimit(0, 6, xml->getIntAttribute("dots", 2)); userZoom = readZoom(*xml, "zoom", {}); userTransport = xml->getIntAttribute("transport", autoRun) == play ? (int)play : (int)autoRun;
}

void PluginProcessor::saveUserDefaults(const float* tuneIn, float peakTrimIn, float slewTrimIn, int foldedIn, int timeIn, int modeIn, int mapFoldedIn, float overIn, int trailIn, zoom::Saved zoomIn)
{
    for (int i = 0; i < kTuneCount; ++i) userTune[i] = tuneIn[i];
    userPeakTrim = peakTrimIn;
    userSlewTrim = slewTrimIn;
    userFolded = foldedIn; userTime = timeIn; userMode = modeIn; userMapFolded = mapFoldedIn; userOverDb = overIn; userTrail = trailIn; userZoom = zoomIn; userLabApplied = labApplied;
    juce::XmlElement xml("meterdefaults");
    for (int i = 0; i < kTuneCount; ++i) xml.setAttribute(juce::String("tune")+juce::String(i), (double)userTune[i]);
    userHitMode = hitMode; userHitFrom = hitFrom; userHitTo = hitTo; userHitGenre = hitGenre; userHitBars = hitBars; xml.setAttribute("hitgenre", hitGenre); xml.setAttribute("hit", hitMode); xml.setAttribute("hitfrom", hitFrom); xml.setAttribute("hitto", hitTo); xml.setAttribute("hitbars", hitBars);
    xml.setAttribute("ver", 17); //version 17: the swing bars' factory limits come from the hits. version 16: detail reads its dots. version 15: detail restarts. version 14: foundation (tune0, tune1, tune9) is static <-> busy and restarts, the swing bars show. version 12: level matching (tune14) is on by default. Version 11: weight is thin <-> full (tune0, tune1, tune9 restart), dark <-> bright is one gauge with a balance point tune18 (tune4, tune5 are distances from it); tune10 is retired. Version 10: tune17 = hide hints (0 = shown, stock). Version 9: the 96 kHz anchor rate is on by default. Version 8: tune13 anchor rate, tune14 level mode, tune15/16 their LUFS (0 = stock). Version 7: Detail decay/fill gate 0 = stock, tune12 = grade. version 2: dark level reads dark<. Version 3: weight is a mass reading with a balance point. Version 4: the mass scale is stretched and balanced reads .50. Version 5: the bright reading is spread so its threshold sits like squashed (bright>.70). Version 6: dynamics is a spread reading with a balance point (tune 2, 3, 11)
    xml.setAttribute("peaktrim", (double)userPeakTrim);
    xml.setAttribute("slewtrim", (double)userSlewTrim);
    xml.setAttribute("labexport", juce::String(userLabApplied));
    xml.setAttribute("folded", userFolded); xml.setAttribute("timescale", userTime);
    userCube = cube; xml.setAttribute("cube", cubeText(cube)); xml.setAttribute("view", userMode); xml.setAttribute("mapfolded", userMapFolded); xml.setAttribute("overlimit", (double)userOverDb); xml.setAttribute("dots", userTrail); xml.setAttribute("zoom", zoomText(userZoom)); xml.setAttribute("transport", userTransport = transport == pause ? (int)autoRun : transport.load());
    const juce::File f = userDefaultsFile();
    f.getParentDirectory().createDirectory();
    xml.writeTo(f);
}

PluginProcessor::~PluginProcessor() {}
void PluginProcessor::parameterValueChanged(int parameterIndex, float newValue)
{
    AudioToUIMessage msg;
    msg.what = AudioToUIMessage::NEW_VALUE;
    msg.which = (PluginProcessor::Parameters)parameterIndex;
    //msg.newValue = params[parameterIndex]->convertFrom0to1(newValue);
    audioToUI.push(msg);
}
void PluginProcessor::parameterGestureChanged(int parameterIndex, bool starting) {}
const juce::String PluginProcessor::getName() const {return JucePlugin_Name;}
bool PluginProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}
bool PluginProcessor::supportsDoublePrecisionProcessing() const
{
   #if JucePlugin_SupportsDoublePrecisionProcessing
    return true;
   #else
    return true;
    //note: I don't know whether that config option is set, so I'm hardcoding it
    //knowing I have enabled such support: keeping the boilerplate stuff tho
    //in case I can sort out where it's enabled as a flag
   #endif
}
bool PluginProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}
bool PluginProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}
double PluginProcessor::getTailLengthSeconds() const {return 0.0;}
int PluginProcessor::getNumPrograms() {return 1;}
int PluginProcessor::getCurrentProgram() {return 0;}
void PluginProcessor::setCurrentProgram (int index) {juce::ignoreUnused (index);}
const juce::String PluginProcessor::getProgramName (int index) {juce::ignoreUnused (index); return {};}
void PluginProcessor::changeProgramName (int index, const juce::String& newName) {juce::ignoreUnused (index, newName);}

//==============================================================================
void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    prepareAnchor(sampleRate, samplesPerBlock);
    const int ch = juce::jmax(2, getTotalNumInputChannels(), getTotalNumOutputChannels());
    scratchF.setSize(ch, juce::jmax(samplesPerBlock, 64)*4 + 2048); //room for the biggest conversion up (44.1 -> 96 kHz is x2.2), so the audio thread never allocates
    scratchD.setSize(ch, juce::jmax(samplesPerBlock, 64));
    rsOutL.reserve((size_t)juce::jmax(samplesPerBlock, 64)*4 + 2048);
    rsOutR.reserve((size_t)juce::jmax(samplesPerBlock, 64)*4 + 2048);
    convL.reserve((size_t)juce::jmax(samplesPerBlock, 64)); convR.reserve((size_t)juce::jmax(samplesPerBlock, 64));
}

void PluginProcessor::prepareAnchor(double sampleRate, int samplesPerBlock)
{
    for (auto* a : {&anchorL, &anchorR}) {a->setRates(sampleRate, kAnchorRate); a->reserve((size_t)juce::jmax(samplesPerBlock, 64));}
}
void PluginProcessor::releaseResources() {}
bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this metering code we only support stereo.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

//==============================================================================

bool PluginProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    std::unique_ptr<juce::XmlElement> xml(new juce::XmlElement("meter"));
    xml->setAttribute("streamingVersion", (int)8524);
    if (pluginWidth < 8 || pluginWidth > 16386) pluginWidth = 1080;
    xml->setAttribute(juce::String("awm_width"), pluginWidth);
    if (pluginHeight < 8 || pluginHeight > 16386) pluginHeight = 720;
    xml->setAttribute(juce::String("awm_height"), pluginHeight);
    xml->setAttribute(juce::String("awm_slewtrim"), (double)slewTrimDb);
    xml->setAttribute(juce::String("awm_peaktrim"), (double)peakTrimDb);
    for (int i = 0; i < kTuneCount; ++i) xml->setAttribute(juce::String("awm_tune")+juce::String(i), (double)hintTune[i]);
    xml->setAttribute("awm_labexport", juce::String(labApplied));
    xml->setAttribute("awm_folded", viewFolded); xml->setAttribute("awm_timescale", viewTime);
    xml->setAttribute("awm_view", viewMode); xml->setAttribute("awm_cube", cubeText(cube)); xml->setAttribute("awm_mapfolded", mapFolded); xml->setAttribute("awm_overlimit", (double)mapOverDb); xml->setAttribute("awm_dots", mapTrail); xml->setAttribute("awm_zoom", zoomText(zoomed)); xml->setAttribute("awm_transport", transport == pause ? (int)autoRun : transport.load()); if (mapHold.isNotEmpty()) xml->setAttribute("awm_holds", mapHold);
    xml->setAttribute("awm_hit", hitMode); xml->setAttribute("awm_hitfrom", hitFrom); xml->setAttribute("awm_hitto", hitTo); xml->setAttribute("awm_hitgenre", hitGenre); xml->setAttribute("awm_hitbars", hitBars);
    xml->setAttribute("awm_tunever", 17); //version 17: the swing bars' factory limits come from the hits. version 16: detail reads its dots, version 15: detail restarts. version 14: foundation is static <-> busy, the swing bars show. version 12: level matching on by default. Version 11: thin <-> full weight and the single dark <-> bright gauge (older projects restart those settings). Version 10: tune17 = hide hints (0 = shown). Version 8: anchor rate and level mode (tune13-16, 0 = stock). Version 7: Detail decay/fill gate 0 = stock, tune12 = grade. version 5: bright reading spread so its level sits like squashed. Version 6: dynamics spread reading (older projects are converted or reset when loaded)
    copyXmlToBinary(*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
    {
        if (xmlState->hasTagName("meter"))
        {
            auto w = xmlState->getIntAttribute(juce::String("awm_width"));
            if (w < 8 || w > 16386) w = 1080;
            auto h = xmlState->getIntAttribute(juce::String("awm_height"));
            if (h < 8 || h > 16386) h = 720;
            updatePluginSize(w, h);
            slewTrimDb = (float)xmlState->getDoubleAttribute(juce::String("awm_slewtrim"), (double)userSlewTrim);
            if (slewTrimDb > 0.0f || slewTrimDb < -24.0f) slewTrimDb = userSlewTrim;
            peakTrimDb = (float)xmlState->getDoubleAttribute(juce::String("awm_peaktrim"), (double)userPeakTrim);
            if (peakTrimDb > 0.0f || peakTrimDb < -24.0f) peakTrimDb = userPeakTrim;
            for (int i = 0; i < kTuneCount; ++i) {
                hintTune[i] = (float)xmlState->getDoubleAttribute(juce::String("awm_tune")+juce::String(i), (double)userTune[i]);
                if (!(hintTune[i] >= 0.0f && hintTune[i] <= 1.0f)) hintTune[i] = userTune[i];
            }
            labApplied = xmlState->getStringAttribute("awm_labexport").getLargeIntValue();
            viewFolded = xmlState->getIntAttribute("awm_folded", userFolded) & 7; viewTime = juce::jlimit(0, 2, xmlState->getIntAttribute("awm_timescale", userTime));
            viewMode = juce::jlimit(0, 4, xmlState->getIntAttribute("awm_view", userMode)); cube = readCube(*xmlState, "awm_cube", userCube); mapFolded = xmlState->getIntAttribute("awm_mapfolded", userMapFolded) & 15;
            mapOverDb = readOver(*xmlState, "awm_overlimit", userOverDb); mapTrail = juce::jlimit(0, 6, xmlState->getIntAttribute("awm_dots", userTrail)); zoomed = readZoom(*xmlState, "awm_zoom", userZoom); transport = xmlState->getIntAttribute("awm_transport", userTransport) == play ? play : autoRun; mapHold = xmlState->getStringAttribute("awm_holds", xmlState->getStringAttribute("awm_hold"));
            const int stateVer = xmlState->getIntAttribute("awm_tunever", 1);
            if (xmlState->hasAttribute("awm_tune4") && stateVer < 2) hintTune[4] = 1.0f - hintTune[4]; //older project: dark> level becomes dark<
            if (xmlState->hasAttribute("awm_tune0") && stateVer < 3) {hintTune[0] = 0.30f; hintTune[1] = 0.30f; hintTune[9] = 0.50f; hintTune[10] = 0.30f;} //older project: weight settings restart from the new defaults
            else if (xmlState->hasAttribute("awm_tune0") && stateVer < 4) { //version 3 used a narrower scale with balance at .45: stretch it so the same trigger points are kept
                hintTune[0] = fmin(hintTune[0]*1.765f, 0.98f); hintTune[1] = fmin(hintTune[1]*1.765f, 0.98f);
                hintTune[9] = fmin(fmax(0.5f + (hintTune[9] - 0.45f)*1.765f, 0.0f), 0.98f);
            }
            if (xmlState->hasAttribute("awm_tune2") && stateVer < 6) {hintTune[2] = 0.30f; hintTune[3] = 0.30f; hintTune[11] = 0.50f;} //older project: dynamics settings restart from the new defaults
            if (stateVer < 7) {hintTune[6] = 0.0f; hintTune[7] = 0.0f; hintTune[12] = 0.0f;} //older project: Detail decay and fill gate start at 0 (stock)
            if (stateVer < 10) hintTune[17] = 0.0f; //version 10: hide hints starts off (the hints show)
            if (xmlState->hasAttribute("awm_tune5") && stateVer < 5) hintTune[5] = fmin(1.0f - powf(1.0f - hintTune[5], 3.375f), 0.98f); //older project: same trigger point on the spread bright scale
            if (stateVer < 16) {hintTune[4] = hintTune[5] = 0.30f; hintTune[18] = 0.50f;} //version 16: detail reads the average of its dots, so its marks restart
            if (stateVer < 14) {hintTune[0] = hintTune[1] = 0.35f; hintTune[9] = 0.50f; hintTune[17] = 0.0f;} //version 14: foundation is static <-> busy on a scale that fits real music, so its settings restart; the swing bars show
            hintTune[13] = hintTune[14] = 1.0f; //rate and level have no controls any more: whatever was clicked before, a file now holds the values in use (96 kHz, matched)
            if (stateVer < 11) {hintTune[18] = 0.5f; if (xmlState->hasAttribute("awm_tune0")) {hintTune[0] = 0.30f; hintTune[1] = 0.30f; hintTune[9] = 0.50f; hintTune[4] = 0.30f; hintTune[5] = 0.30f;}} //version 11: those settings measure something else now, so an older project restarts them
            if (stateVer < 17) hitBars = hitlimits::upgrade(hintTune, AirwindowsMeter::tuneDefault); else hitBars = xmlState->getIntAttribute("awm_hitbars", 0) & 7; //version 17: see loadUserDefaults
            hitMode = juce::jlimit(0, 1, xmlState->getIntAttribute("awm_hit", 0)); hitFrom = readYear(*xmlState, "awm_hitfrom", 0); hitTo = readYear(*xmlState, "awm_hitto", 0); hitGenre = xmlState->getStringAttribute("awm_hitgenre").substring(0, 40); //(a project from before keeps Chris's grade)
            ++restores;
        }
        updateHostDisplay();
    }
    //These functions are adapted (simplified) from baconpaul's airwin2rack and all thanks to getting
    //it working shall go there, though sudara or anyone could've spotted that I hadn't done these.
    //baconpaul pointed me to the working versions in airwin2rack, that I needed to see.
}

void PluginProcessor::updateTrackProperties(const TrackProperties& properties)
{
    trackProperties = properties;
    // call the version in the editor to update there
    if (auto* editor = dynamic_cast<PluginEditor*> (getActiveEditor()))
        editor->updateTrackProperties();
}

void PluginProcessor::updatePluginSize(int w, int h)
{
    pluginWidth = w;
    pluginHeight = h;
    // call the version in the editor to update there
    if (auto* editor = dynamic_cast<PluginEditor*> (getActiveEditor()))
        editor->updatePluginSize();
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}


//Play, pause, or auto: with the host's own start and stop. Without a host (on its own) or from one that says nothing about it: with the sound
bool PluginProcessor::shouldRun(float loudest, int samples)
{
    quietFor = loudest > 0.0003f ? 0.0 : juce::jmin(10.0, quietFor + (double)samples/juce::jmax(1.0, getSampleRate())); //(-70 dB)
    const int mode = transport.load(std::memory_order_relaxed); if (mode != autoRun) return mode == play;
    if (auto* playHead = getPlayHead()) if (const auto pos = playHead->getPosition()) return pos->getIsPlaying();
    return wrapperType != wrapperType_Standalone || quietFor < 2.0;
}

//Runs his audio loop, and notes where the host was at the end of each window he finished in it (for the time scale)
template <typename T> void PluginProcessor::runChris(juce::AudioBuffer<T>& audio, juce::MidiBuffer& midi, int hostSamples)
{
    const int before = chrisAudio.windowCount, n = audio.getNumSamples();
    { //his loop measures while audioPlaying and playheadMoving differ (that one is true while the host is stopped, and only noticed past 0 seconds), so a pause while the host stood still made it run. What it is to do is settled here, for every piece of audio
        bool stopped = chrisAudio.playheadMoving; if (auto* playHead = getPlayHead()) if (const auto pos = playHead->getPosition()) if (pos->getTimeInSeconds().orFallback(0.0) > 0.0) stopped = !pos->getIsPlaying();
        const bool run = shouldRun(n > 0 ? audio.getMagnitude(0, n) : 0.0f, hostSamples); chrisAudio.audioPlaying = run != stopped; running.store(run, std::memory_order_relaxed);
    }
    chrisAudio.processBlock(audio, midi);
    if (chrisAudio.audioPlaying == chrisAudio.playheadMoving || n <= 0) return; //paused, or the host is stopped: his windows stand still
    const double hostRate = getSampleRate();
    const int size = (int)((1881.0/44100.0)*(chrisAudio.mdRate > 0.0 ? chrisAudio.mdRate : hostRate)) + 1; //samples in one of his windows
    const int finished = (before + n - chrisAudio.windowCount + size/2)/size;
    if (finished <= 0) return;
    double sec = -1.0, bar = -1.0, barsPerSec = 0.0;
    if (auto* playHead = getPlayHead()) if (const auto pos = playHead->getPosition()) {
        if (const auto t = pos->getTimeInSeconds()) sec = juce::jmax(0.0, *t);
        const auto ppq = pos->getPpqPosition(); const auto bpm = pos->getBpm();
        if (ppq && bpm && *bpm > 0.0) {
            double quarters = 4.0; //in a bar
            if (const auto sig = pos->getTimeSignature()) if (sig->numerator > 0 && sig->denominator > 0) quarters = 4.0*sig->numerator/sig->denominator;
            const auto start = pos->getPpqPositionOfLastBarStart(); const auto count = pos->getBarCount();
            if (start && *ppq >= *start - 1.0e-6 && *ppq < *start + quarters + 1.0e-6) bar = (count ? (double)*count : std::round(*start/quarters)) + (*ppq - *start)/quarters; //(right after a change of time signature too)
            else bar = *ppq/quarters;
            barsPerSec = *bpm/60.0/quarters;
        }
    }
    auto number = windowsDone.load(std::memory_order_relaxed);
    for (int k = 1; k <= finished; ++k) {
        const double into = juce::jlimit(0.0, 1.0, (double)(k*size - before)/(double)n)*(double)hostSamples/hostRate;
        auto& s = stamps[(size_t)(number++ % (juce::int64)stamps.size())];
        s.bar.store(bar >= 0.0 ? bar + into*barsPerSec : -1.0, std::memory_order_relaxed);
        s.sec.store(sec >= 0.0 ? sec + into : -1.0, std::memory_order_relaxed);
    }
    windowsDone.store(number, std::memory_order_release);
}

//Chris's audio loop gets a scratch copy of the audio, never the host's buffer, so the host's audio passes through untouched.
template <typename T> void PluginProcessor::feedChris(juce::AudioBuffer<T>& buffer, juce::MidiBuffer& midi)
{
    const int nIn = buffer.getNumSamples(), nch = buffer.getNumChannels();
    if (nIn <= 0 || nch < 1) return;
    const double hostRate = getSampleRate();
    const T* inL = buffer.getReadPointer(0);
    const T* inR = buffer.getReadPointer(nch > 1 ? 1 : 0);
    int n = nIn;
    const bool sameRate = std::fabs(hostRate - kAnchorRate) <= 0.5, convert = !sameRate && anchorL.ok() && !anchorL.isPassThrough();
    mddsp::Resampler* rl = convert ? &anchorL : nullptr; mddsp::Resampler* rr = convert ? &anchorR : nullptr;
    chrisAudio.mdRate = sameRate || convert ? kAnchorRate : 0.0;
    if (rl != nullptr) {
        rsOutL.clear(); rsOutR.clear();
        if constexpr (std::is_same_v<T, float>) {rl->process(inL, (size_t)nIn, rsOutL); rr->process(inR, (size_t)nIn, rsOutR);}
        else {
            convL.assign(inL, inL + nIn); convR.assign(inR, inR + nIn); //(double host: converted to float for the converter)
            rl->process(convL.data(), (size_t)nIn, rsOutL); rr->process(convR.data(), (size_t)nIn, rsOutR);
        }
        n = (int)std::min(rsOutL.size(), rsOutR.size());
    }
    if (n <= 0) return;
    scratchF.setSize(nch, n, false, false, true);
    if (rl != nullptr) {
        std::copy(rsOutL.begin(), rsOutL.begin() + n, scratchF.getWritePointer(0));
        if (nch > 1) std::copy(rsOutR.begin(), rsOutR.begin() + n, scratchF.getWritePointer(1));
        for (int c = 2; c < nch; ++c) scratchF.clear(c, 0, n);
    } else {
        for (int c = 0; c < nch; ++c) { float* d = scratchF.getWritePointer(c); const T* sIn = buffer.getReadPointer(c); for (int i = 0; i < n; ++i) d[i] = (float)sIn[i]; }
    }
    juce::AudioBuffer<float> view(scratchF.getArrayOfWritePointers(), nch, 0, n);
    runChris(view, midi, nIn);
}

//On its own, without a DAW, JUCE hands over a clock that always says "not playing", which Chris's loop reads as a stopped host: the meter stood still until you clicked it.
//There it gets no clock at all, so it runs, and a click pauses it.
namespace { struct StandaloneClock {
    juce::AudioProcessor& p; juce::AudioPlayHead* was;
    explicit StandaloneClock(juce::AudioProcessor& q) : p(q), was(q.getPlayHead()) {if (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone) p.setPlayHead(nullptr);}
    ~StandaloneClock() {if (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone) p.setPlayHead(was);}
}; }

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    const StandaloneClock clock(*this);
    feedChris(buffer, midiMessages); //Chris's own audio loop (source/chris), fed a scratch copy: meterDARK only changes what you see
}

//==============================================================================

void PluginProcessor::processBlock (juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages)
{
    const StandaloneClock clock(*this);
    feedChris(buffer, midiMessages);
}
