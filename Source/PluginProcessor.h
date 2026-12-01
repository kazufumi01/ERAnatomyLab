#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "ERDsp.h"
#include "Params.h"
#include "Presets.h"
#include <atomic>
#include <thread>
#include <mutex>

class ERProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    ERProcessor();
    ~ERProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState { "ui" };

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float v);
    void applyPreset (int index);
    void requestTransition (bool isPreset, bool longHold = false) { if (isPreset) transPreset = true; if (longHold) transLong = true; ++transReq; }
    std::atomic<float> autoComp { 0 };               // dB added to the ER by Auto Level (read by the editor, saved in uiState)
    void applySourcePreset (int index);             // only the SOURCE parameters of preset[index]
    void applyColorPreset (int index);
    static const juce::StringArray& voiceColorIds();
    juce::StringArray nonNeutralVoiceColor() const;  // VOICE / COLOR values that differ from the defaults ("Predelay 8.0 ms")
    void resetVoiceColor();
    float neutralValue (const juce::String& id) const;
    int lastSrcSeen = -1;
    // ---------- IR list (several files or a folder, stepped with the arrows) ----------
    juce::Array<juce::File> irList; int irListIndex = -1;
    void setIRList (const juce::Array<juce::File>& files, int startIndex);
    juce::String stepIR (int delta);                // load the previous / next file of the list
    static juce::Array<juce::File> irFilesIn (const juce::File& folder);
    // ---------- analyser FIFOs (direct = input, ER = wet before the mix) ----------
    static constexpr int fifoSize = 16384;
    std::array<float, fifoSize> fifoD {}, fifoE {}; std::atomic<int> fifoW { 0 };
    void readFifo (std::vector<float>& d, std::vector<float>& e, int n) const;
    // ---------- hardware faceplate (classic units in PATTERN) ----------
    int unitIndex() const { return (int) uiState.getProperty ("unit", -1); }
    int unitProg() const { return (int) uiState.getProperty ("prog", 0); }
    std::vector<float> panelValues() const;
    void setPanelValue (int ctl, float v);          // stores the value and writes the mapped parameters
    void applyPanel();
    ParamList panelOutputs() const;
    std::vector<float> panelDefaults() const;       // the current program's factory values
    void applyLesson (int index);
    int currentPreset = -1;

    // ---------- IR target (message thread) ----------
    juce::String loadIR (const juce::File& f);          // empty = ok, else the error
    juce::File lastIRFile;                              // for user presets (the IR is referred to by its file)

    // ---------- user presets (message thread) ----------
    static juce::File userPresetDir();
    juce::Array<juce::File> userPresets() const;
    juce::File saveUserPreset (const juce::String& name);      // returns the file (does not exist = failed)
    bool loadUserPreset (const juce::File& f);
    juce::String currentUserPreset;

    // ---------- ear training (message thread): the settings are kept and put back afterwards ----------
    void earBegin();
    void earEnd();
    bool earActive() const { return earSnap.isValid(); }
    juce::ValueTree earSnap;
    void clearIR();
    std::shared_ptr<const er::Target> target() const { std::lock_guard<std::mutex> l (tMutex); return tgt; }
    juce::String irName;
    std::atomic<int> analysing { 0 }, fitting { 0 };
    void startFit();                                    // IR -> PATTERN (background), writes the parameters when done
    // ROOM -> PATTERN: fit the PATTERN parameters to the current room (background), then switch to PATTERN
    // keepEarly: the first ms stay ROOM's own reflections (roomEarly)
    void roomToPattern (bool keepEarly = false);
    // IR -> ROOM: the shoebox whose ER looks most like the IR's (background), then switch to ROOM
    void irToRoom();
    std::atomic<int> converting { 0 }, r2pDone { 0 }, r2pScore { -1 }, r2pKind { 0 };   // kind 0 ROOM->PATTERN, 1 hybrid, 2 IR->ROOM
    std::atomic<int> targetVersion { 0 };

    // ---------- IR export (message thread) ----------
    struct ExportOpts { double sr = 48000; bool direct = false, tail = true, normalize = false; int bits = 24; };
    void renderIR (const ExportOpts& o, juce::AudioBuffer<float>& out, double& gainDb);
    juce::String exportIR (const juce::File& f, const ExportOpts& o, bool& ok);      // returns a short report

    // ---------- preview for the editor (message thread) ----------
    struct Preview { std::vector<float> L, R; er::TapSet taps; bool conv = false; int src = 0; er::Feat feat; bool hasFeat = false; er::Dist d; double lengthMs = 0;
                     er::Feat self; double selfWc = 80; int serial = 0; };
    void renderPreview (Preview& out, double lengthMs);
    er::RoomP roomParams() const;
    er::PatternP patternParams() const;

    void poll() { timerCallback(); }               // tests
    // meters
    std::atomic<float> inPeak { 0 }, erPeak { 0 };

private:
    void timerCallback() override;
    void rebuildTaps (bool instant);
    void buildRaw (er::TapSet& raw, int src, const er::Target* T, std::vector<er::Img>& sc);
    void sourceTaps (er::TapSet& shapedOut, const er::Target* T);       // message thread: raw taps of the current source, shaped by VOICE
    er::Settings settings() const;
    void reanalyse();
    void installTarget (std::shared_ptr<er::Target> t);

    double sr = 48000; int maxBlock = 512;
    er::TapEngine engine; er::Post post; er::TailFDN tail;
    juce::dsp::Convolution conv { juce::dsp::Convolution::Latency { 0 } };
    juce::AudioBuffer<float> wet, monoBuf, pdBuf, tailBuf;
    std::vector<er::Img> scratch;
    er::TapSet raw, shaped;
    std::array<float, 64> lastSnap {}; int sinceRebuild = 1 << 20; bool pendingRebuild = true;
    std::atomic<int> irTapIdx { 0 }; er::IrSet irTaps[2]; std::atomic<int> irTapsVersion { 0 }; int seenIrVersion = -1;
    std::atomic<bool> convReady { false };
    float dryG = 1, wetG = 1;
    // preset / source switching: the wet path fades out, holds while the new settings land, then fades in
    enum class Trans { normal, out, hold, in };
    Trans trans = Trans::normal; int tCount = 0, tLen = 1, transSeen = 0; float tGain = 1, tFrom = 1, tPre = 1; bool holdDone = false; std::vector<float> gPre, gPost;
    std::atomic<int> transReq { 0 }; std::atomic<bool> transPreset { false }, transLong { false };
    er::Settings curS; bool curConv = false; float curPreMs = 0; int curSrc = -1, curIrMode = -1;
    // automatic ER level across ROOM / PATTERN / IR
    float eCur = -100;                                   // ER energy of the current source (dB re direct)
    std::atomic<float> convE { -100 };
    float tapEnergyDb (const er::TapSet& t) const;
    void finishTransition();
    juce::SmoothedValue<float> outGain;

    mutable std::mutex tMutex; std::shared_ptr<const er::Target> tgt;
    std::vector<float> irRawL, irRawR;                 // 48 kHz original (for re-analysis and the saved state)
    std::array<float, 4> lastIrOpts { -1, -1, -1, -1 };
    std::thread worker; std::atomic<bool> cancel { false };
    std::thread r2pWorker; std::mutex r2pMutex; bool r2pReady = false; er::FitP r2pFit; er::RoomP r2pRoom; int r2pResScore = 0, r2pResKind = 0; float r2pEarly = 20;
    void joinWorker() { cancel = true; if (worker.joinable()) worker.join(); cancel = false; }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ERProcessor)
};
