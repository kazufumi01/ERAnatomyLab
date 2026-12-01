#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ERCore.h"

// Parameter IDs. New parameters go at the end with a default that keeps the old sound.
namespace pid
{
inline const char* const ids[] = {
    "src",
    "roomW", "roomD", "roomH", "wall", "floor", "order", "srcX", "srcY", "lisX", "lisY",
    "first", "length", "taps", "growth", "energy", "decay", "damp", "vari",
    "irMode", "irWin", "irAuto", "irThr", "irWet",
    "predelay", "size", "width", "diffusion", "lowcut", "highcut", "level",
    "bw", "bits", "wander",
    "mix", "out", "tail", "tailRT", "tailLvl",
    "hcSlope", "lcSlope", "autoLvl", "darken", "irSplit", "irFill", "roomEarly" };
}

inline juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout L;
    auto fl = [&] (const char* id, const char* name, float lo, float hi, float def, float centre = -1, const char* unit = "")
    {
        NormalisableRange<float> r (lo, hi);
        if (centre > 0) r.setSkewForCentre (centre);
        L.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto it = [&] (const char* id, const char* name, int lo, int hi, int def)
    { L.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def)); };
    auto ch = [&] (const char* id, const char* name, StringArray items, int def)
    { L.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    auto bo = [&] (const char* id, const char* name, bool def)
    { L.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };

    StringArray mats; for (auto& m : er::materials()) mats.add (m.en);

    ch ("src", "Source", { "Room", "Pattern", "IR" }, 0);
    // ROOM
    fl ("roomW", "Room Width", 1.5f, 40.0f, 6.0f, 8.0f, "m");
    fl ("roomD", "Room Depth", 1.5f, 50.0f, 8.0f, 10.0f, "m");
    fl ("roomH", "Room Height", 2.0f, 20.0f, 3.2f, 5.0f, "m");
    ch ("wall", "Walls", mats, 2);
    ch ("floor", "Floor", mats, 3);
    it ("order", "Reflection Order", 1, 5, 3);
    fl ("srcX", "Source X", 0.05f, 0.95f, 0.5f);
    fl ("srcY", "Source Y", 0.05f, 0.95f, 0.3f);
    fl ("lisX", "Listener X", 0.05f, 0.95f, 0.5f);
    fl ("lisY", "Listener Y", 0.05f, 0.95f, 0.7f);
    // PATTERN
    fl ("first", "First Reflection", 1.0f, 80.0f, 6.0f, 12.0f, "ms");
    fl ("length", "ER Length", 8.0f, 300.0f, 50.0f, 60.0f, "ms");
    it ("taps", "Reflections", 4, 120, 24);
    fl ("growth", "Growth", 0.0f, 2.5f, 1.0f);
    fl ("energy", "ER Energy", -30.0f, 12.0f, -8.0f, -1, "dB");
    fl ("decay", "Envelope", -40.0f, 24.0f, -14.0f, -1, "dB");
    fl ("damp", "Damping", 1500.0f, 16000.0f, 7000.0f, 5000.0f, "Hz");
    it ("vari", "Variation", 1, 16, 1);
    // IR
    ch ("irMode", "IR Mode", { "Taps", "Convolution", "Hybrid" }, 0);      // Hybrid added in 0.5.0 (appended: old indices stay)
    fl ("irWin", "IR Window", 20.0f, 300.0f, 80.0f, 80.0f, "ms");
    bo ("irAuto", "IR Window Auto", true);
    fl ("irThr", "IR Threshold", -60.0f, -10.0f, -40.0f, -1, "dB");
    bo ("irWet", "IR Wet Only", false);
    // VOICE (applies to every source)
    fl ("predelay", "Predelay", 0.0f, 200.0f, 0.0f, 30.0f, "ms");
    fl ("size", "Size", 50.0f, 200.0f, 100.0f, 100.0f, "%");
    fl ("width", "Width", 0.0f, 150.0f, 100.0f, -1, "%");
    fl ("diffusion", "Diffusion", 0.0f, 100.0f, 0.0f, -1, "%");
    fl ("lowcut", "Low Cut", 20.0f, 1000.0f, 20.0f, 150.0f, "Hz");
    fl ("highcut", "High Cut", 1000.0f, 20000.0f, 20000.0f, 6000.0f, "Hz");
    fl ("level", "ER Level", -24.0f, 12.0f, 0.0f, -1, "dB");
    // COLOUR
    fl ("bw", "Bandwidth", 4.0f, 20.0f, 20.0f, 10.0f, "kHz");
    fl ("bits", "Bits", 8.0f, 24.0f, 24.0f, -1, "bit");
    fl ("wander", "Wander", 0.0f, 100.0f, 0.0f, -1, "%");
    // OUT
    fl ("mix", "Mix", 0.0f, 100.0f, 50.0f, -1, "%");
    fl ("out", "Output", -24.0f, 12.0f, 0.0f, -1, "dB");
    bo ("tail", "Tail Preview", false);
    fl ("tailRT", "Tail Decay", 0.2f, 6.0f, 1.2f, 1.2f, "s");
    fl ("tailLvl", "Tail Level", -30.0f, 6.0f, -6.0f, -1, "dB");
    // added in 0.1.1 (default = the 12 dB/oct of 0.1.0)
    ch ("hcSlope", "High Cut Slope", { "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" }, 1);
    // added in 0.2.0 (default = the 12 dB/oct of 0.1.x)
    ch ("lcSlope", "Low Cut Slope", { "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" }, 1);
    // added in 0.4.0: keep the ER level when switching ROOM / PATTERN / IR
    bo ("autoLvl", "Auto Level", true);
    // added in 0.5.0: treble lost per 100 ms of arrival time (every source but Convolution), and the HYBRID split
    fl ("darken", "Darkening", 0.0f, 6.0f, 0.0f, 1.5f, "oct");
    fl ("irSplit", "Hybrid Split", 3.0f, 300.0f, 35.0f, 40.0f, "ms");
    // added in 0.5.1: fill reflections after the split
    fl ("irFill", "Hybrid Fill", 0.0f, 100.0f, 55.0f, -1, "%");      // default 55 % by ear (11-14)
    // added in 0.6.0: PATTERN takes its first ms from ROOM (0 = off)
    fl ("roomEarly", "ROOM Early", 0.0f, 80.0f, 0.0f, 20.0f, "ms");
    return L;
}
