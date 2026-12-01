#pragma once
#include "Views.h"
#include "Panel.h"
#include "ScalingEditor.h"

class MainView : public juce::Component, private juce::Timer
{
public:
    static constexpr int designW = 1240, designH = 900;
    explicit MainView (ERProcessor& p);
    ~MainView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    ZoomButton zoom;

private:
    void timerCallback() override;
    void layoutSource();
    void updateHelp();
    void applySkin (int i);
    void chooseIR (bool folder);
    void showLoadMenu();
    void fillSourcePresets();
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::String keyPid; int srcPresetFor = -2; float lastComp = 0;
    std::vector<float> fD, fE, specD, specE;
    void updateSpectra();
    bool cmpOn() const { return (bool) proc.uiState.getProperty ("cmpOn", true); }
    void showExportMenu();
    void exportTo();
    void flash (const juce::String& title, const juce::String& body);
    juce::String msgT, msgB; double msgUntil = 0;
    DragValue& dv (const char* id, const char* caption, std::function<juce::String (float)> fmt);

    ERProcessor& proc; ParamHelp ph;
    theme::LookAndFeel lnf;
    juce::ComboBox presetBox, srcPresetBox, colorPresetBox; juce::TextButton irPrev, irNext, cmpBtn; juce::TextButton prevP, nextP, loadBtn, exportBtn, langBtn, undoBtn, redoBtn;
    Seg srcSeg, irMode, irAuto, irWet, tailSeg, autoSeg;
    ParamCombo wallBox, floorBox, slopeBox, lcSlopeBox;
    juce::TextButton panelBtn, r2pBtn, r2pHybBtn; int lastR2p = 0;
    void startEar(); void endEar();
    void showPresetMenuExtras (int id);
    void fillPresetBox(); void syncPresetBox();
    Echogram echo; RoomView roomView; InfoPanel info; LessonCard lesson; HelpCard help; EarCard ear; EarMask earMask;
    HardwarePanel panel; FilterGraph fgraph; NowCard now;
    std::map<juce::String, std::unique_ptr<DragValue>> vals;
    std::vector<juce::Component*> roomSet, patSet, irSet;
    juce::Rectangle<int> gSrc, gVoice, gColor, gOut, gFilter;
    Preview prev, ghost; std::vector<float> snap, settledSnap; juce::String settledPnl, lastPnl; double lastChange = 0; bool showPanel() const;
    void describeChange(); void describeNow(); void updateRings(); int lastTargetVer = -1, settle = 0; bool dirty = true;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String lastLang;
};

using EditorShell = ScalingEditor<MainView, ERProcessor>;
