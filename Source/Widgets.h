#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Theme.h"

struct ParamHelp
{
    explicit ParamHelp (ERProcessor& p) : proc (p) {}
    ERProcessor& proc;
    juce::RangedAudioParameter* get (const juce::String& id) const { return proc.apvts.getParameter (id); }
    float value (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    void set (const juce::String& id, float v) const { if (auto* p = get (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    void setGesture (const juce::String& id, float v) const { if (auto* p = get (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    bool resetDefault (const juce::String& id) const
    {
        auto* p = get (id); if (p == nullptr) return false;
        proc.undo.beginNewTransaction();
        p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture();
        return true;
    }
    bool ja() const { return proc.uiState.getProperty ("lang", "ja").toString() == "ja"; }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
};

// hover help: title + Japanese + English, read by the editor from the component under the mouse
inline void setHelp (juce::Component& c, const char* title, const char* ja, const char* en)
{
    auto& p = c.getProperties();
    p.set ("helpT", juce::String::fromUTF8 (title)); p.set ("helpJ", juce::String::fromUTF8 (ja)); p.set ("helpE", juce::String::fromUTF8 (en));
}

inline juce::String minus (juce::String s) { return s.replace ("-", juce::String::fromUTF8 ("\xe2\x88\x92")); }
inline juce::String fmtHz (double f) { return f >= 1000 ? juce::String (f / 1000.0, f >= 10000 ? 1 : 2) + " kHz" : juce::String ((int) std::round (f)) + " Hz"; }
inline juce::String fmtDb (double g, int d = 1) { return minus ((g > 0.04 ? "+" : "") + (d == 0 ? juce::String ((int) std::lround (g)) : juce::String (g, d))) + " dB"; }
inline juce::String fmtMs (double v) { return (v < 10 ? juce::String (v, 1) : juce::String ((int) std::lround (v))) + " ms"; }

// ---------------------------------------------------------------------------
//  DragValue: drag up / down (Shift = fine), wheel, double-click to type, Option+click = default
// ---------------------------------------------------------------------------
class DragValue : public juce::Component
{
public:
    DragValue (ParamHelp& h, juce::String id, juce::String captionText, std::function<juce::String (float)> fmt)
        : ph (h), paramID (std::move (id)), caption (std::move (captionText)), format (std::move (fmt)) { getProperties().set ("pid", paramID); }
    std::function<float (const juce::String&)> parse = [] (const juce::String& s) { auto t = s.trim(); float v = t.getFloatValue(); if (t.containsIgnoreCase ("k")) v *= 1000.0f; return v; };
    std::function<bool()> dimmed = [] { return false; };
    juce::Colour ring = juce::Colours::transparentBlack;      // driven by the hardware faceplate
    float flash = 0;                                         // 1 = just changed by the faceplate, fades out
    bool selected = false;                                   // the arrow keys move this one
    void setCaption (const juce::String& c) { caption = c; repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (theme::hilite (over || dragging ? 0.16f : 0.07f)); g.fillRoundedRectangle (r, 4.0f);
        if (flash > 0.01f) { g.setColour (ring.withAlpha (0.35f * flash)); g.fillRoundedRectangle (r, 4.0f); }
        g.setColour (ring.getAlpha() > 0 ? ring : theme::line); g.drawRoundedRectangle (r, 4.0f, ring.getAlpha() > 0 ? 2.0f : 1.0f);
        if (selected) { g.setColour (theme::accent); juce::Path t; t.addTriangle (r.getX() + 3, r.getY() + 3, r.getX() + 11, r.getY() + 3, r.getX() + 3, r.getY() + 11); g.fillPath (t); }
        if (editor != nullptr) return;
        const bool dim = dimmed();
        g.setColour (dim ? theme::faint : theme::text); g.setFont (theme::mono (14.0f, true));
        g.drawFittedText (format (ph.value (paramID)), 2, 3, getWidth() - 4, getHeight() - 19, juce::Justification::centred, 1, 0.8f);
        g.setColour (dim ? theme::faint : theme::muted); g.setFont (theme::ui (10.0f));
        g.drawFittedText (caption, 2, getHeight() - 16, getWidth() - 4, 14, juce::Justification::centred, 1, 0.8f);
        // value bar
        if (auto* p = ph.get (paramID))
        {
            const float v = p->getValue();
            g.setColour (theme::accent.withAlpha (dim ? 0.2f : 0.55f));
            g.fillRect (r.getX() + 4, r.getBottom() - 2.5f, (r.getWidth() - 8) * v, 1.5f);
        }
    }
    void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        if (e.mods.isAltDown() && ph.resetDefault (paramID)) { repaint(); return; }
        if (auto* p = ph.get (paramID)) { ph.proc.undo.beginNewTransaction(); start = p->getValue(); lastY = e.getScreenPosition().toFloat().y; p->beginChangeGesture(); dragging = true; }
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto* p = ph.get (paramID); if (p == nullptr || ! dragging) return;
        const float sens = e.mods.isShiftDown() ? 0.0008f : 0.005f;
        const float y = e.getScreenPosition().toFloat().y;
        start = juce::jlimit (0.0f, 1.0f, start + (lastY - y) * sens); lastY = y;
        p->setValueNotifyingHost (start); repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (! dragging) return;
        if (auto* p = ph.get (paramID)) p->endChangeGesture();
        dragging = false; setMouseCursor (juce::MouseCursor::NormalCursor); repaint();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        auto* p = ph.get (paramID); if (p == nullptr || w.isInertial || std::abs (w.deltaY) < 0.01f) return;
        const float step = (e.mods.isShiftDown() ? 0.002f : 0.01f) * (w.deltaY > 0 ? 1.0f : -1.0f) * (w.isReversed ? -1.0f : 1.0f);
        p->beginChangeGesture(); p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + step)); p->endChangeGesture(); repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        editor = std::make_unique<juce::TextEditor>();
        editor->setFont (theme::mono (13.0f, true)); editor->setJustification (juce::Justification::centred);
        editor->setText (format (ph.value (paramID)).upToFirstOccurrenceOf (" ", false, false).replace (juce::String::fromUTF8 ("\xe2\x88\x92"), "-"), false);
        editor->selectAll(); editor->setBounds (getLocalBounds().withTrimmedBottom (14));
        editor->onReturnKey = [this] { commit (true); };
        editor->onEscapeKey = [this] { commit (false); };
        editor->onFocusLost = [this] { commit (true); };
        addAndMakeVisible (*editor); editor->grabKeyboardFocus();
    }
    const juce::String paramID;
private:
    void commit (bool apply)
    {
        if (editor == nullptr) return;
        const auto txt = editor->getText();
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<DragValue> (this)] { if (sp != nullptr) { sp->editor.reset(); sp->repaint(); } });
        if (apply && txt.trim().isNotEmpty())
            if (auto* p = ph.get (paramID)) ph.setGesture (paramID, p->getNormalisableRange().getRange().clipValue (parse (txt)));
    }
    ParamHelp& ph; juce::String caption; std::function<juce::String (float)> format;
    float start = 0, lastY = 0; bool over = false, dragging = false;
    std::unique_ptr<juce::TextEditor> editor;
};

// ---------------------------------------------------------------------------
//  Seg: segmented switch for a choice / bool / int parameter
// ---------------------------------------------------------------------------
class Seg : public juce::Component
{
public:
    Seg (ParamHelp& h, juce::String id, juce::StringArray labels, int firstValue = 0) : ph (h), paramID (std::move (id)), items (std::move (labels)), base (firstValue) { getProperties().set ("pid", paramID); }
    void setLabels (juce::StringArray l) { items = std::move (l); repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (theme::shade (0.3f)); g.fillRoundedRectangle (r, 4.0f);
        g.setColour (theme::line); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        const int sel = (int) std::lround (ph.value (paramID)) - base;
        const float w = r.getWidth() / (float) items.size();
        for (int i = 0; i < items.size(); ++i)
        {
            auto c = juce::Rectangle<float> (r.getX() + i * w, r.getY(), w, r.getHeight()).reduced (2.0f);
            if (i == sel) { g.setColour (theme::accent); g.fillRoundedRectangle (c, 3.0f); }
            g.setColour (i == sel ? theme::onAccent : theme::muted);
            g.setFont (theme::ui (11.0f, i == sel));
            g.drawFittedText (items[i], c.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        if (e.mods.isAltDown() && ph.resetDefault (paramID)) { repaint(); return; }
        const int i = juce::jlimit (0, items.size() - 1, (int) (e.x * items.size() / std::max (1, getWidth())));
        ph.proc.undo.beginNewTransaction();
        ph.setGesture (paramID, (float) (i + base)); repaint();
    }
    const juce::String paramID;
private:
    ParamHelp& ph; juce::StringArray items; int base;
};

// choice parameter as a menu
class ParamCombo : public juce::ComboBox
{
public:
    ParamCombo (ParamHelp& h, juce::String id) : ph (h), paramID (std::move (id))
    {
        getProperties().set ("pid", paramID);
        onChange = [this] { if (! syncing) { ph.proc.undo.beginNewTransaction(); ph.setGesture (paramID, (float) (getSelectedId() - 1)); } };
    }
    void setItems (const juce::StringArray& s) { syncing = true; clear (juce::dontSendNotification); addItemList (s, 1); sync(); syncing = false; }
    void sync() { syncing = true; setSelectedId ((int) ph.value (paramID) + 1, juce::dontSendNotification); syncing = false; }
    const juce::String paramID;
private:
    ParamHelp& ph; bool syncing = false;
};
