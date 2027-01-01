#pragma once
#include <juce_core/juce_core.h>
#include <array>
//THE SECTIONS' NAMES, changeable on screen. One list for the whole PC (<user app data>/meterDARK/names.xml), so a name on trial is the same in every project and every open meterDARK. An empty one goes back to the usual name.
struct SectionNames {
    static constexpr int count = 5, most = 14; static constexpr const char* usual[count] = {"foundation", "punch", "slew", "tone", "cube"};
    std::array<juce::String, count> own; juce::Time seen; int version = 0;
    juce::String operator[](int i) const {return own[(size_t)i].isNotEmpty() ? own[(size_t)i] : juce::String(usual[i]);}
    static juce::File file() {return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("meterDARK").getChildFile("names.xml");}
    static juce::String tidy(const juce::String& t) {return t.replaceCharacters("\r\n\t", "   ").trim().substring(0, most).trim();}
    void set(int i, const juce::String& t) {const auto n = tidy(t); own[(size_t)i] = n == usual[i] ? juce::String() : n; ++version; save();}
    void save() {juce::XmlElement x("meterdarknames"); for (int i = 0; i < count; ++i) if (own[(size_t)i].isNotEmpty()) x.setAttribute("name" + juce::String(i), own[(size_t)i]); const auto f = file(); f.getParentDirectory().createDirectory(); x.writeTo(f); seen = f.getLastModificationTime();}
    bool reloadIfChanged() { //true = something changed (another open meterDARK renamed one)
        const auto f = file(); const auto t = f.getLastModificationTime(); if (t == seen) return false; seen = t; std::array<juce::String, count> n;
        if (auto x = juce::parseXML(f); x != nullptr && x->hasTagName("meterdarknames")) for (int i = 0; i < count; ++i) n[(size_t)i] = tidy(x->getStringAttribute("name" + juce::String(i)));
        if (n == own) return false; own = n; ++version; return true;
    }
};
