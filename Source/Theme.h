#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Looks shared with the other Lab plug-ins (same palettes as Compressor Anatomy Lab 2),
// plus the ER colours: direct (amber), target (violet), left / right reflections.
namespace theme
{
inline juce::Colour bg, header, panel, well, line, grid, text, muted, faint, accent, onAccent, ok, side, popup, direct, target, warn;
inline bool lightPanels = false;
inline int current = 0;

inline int numSkins() { return 7; }
inline const char* skinName (int i)
{
    static const char* n[] = { "Studio", "Lab Light", "Studio Night", "Blueprint", "Lesson Warm", "Soft Grey", "Soft Dusk" };
    return n[juce::jlimit (0, 6, i)];
}
inline void setSkin (int i)
{
    current = juce::jlimit (0, 6, i);
    struct P { juce::uint32 bg, header, panel, well, line, grid, text, muted, faint, accent, onAccent, ok, side, popup, direct, target, warn; bool light; };
    static const P p[] = {
        { 0xff121417, 0xff191c21, 0xff191c21, 0xff0d0f12, 0xff2a2e35, 0xff1d2126, 0xffe4e1da, 0xff8d929a, 0xff6c727b, 0xff5ccfc4, 0xff06201d, 0xff8fc779, 0xff6fa8e6, 0xff1c2026, 0xfff0b34a, 0xffa592f0, 0xffef7a6e, false },
        { 0xfff6f7f9, 0xffe9edf1, 0xffffffff, 0xfffbfcfd, 0xffc8cfd7, 0xffe6e9ed, 0xff16202b, 0xff566271, 0xff7a8592, 0xff0d7a72, 0xffffffff, 0xff3c8a3a, 0xff2f6fb0, 0xffffffff, 0xffb9740e, 0xff6a52c4, 0xffb83f36, true },
        { 0xff0b0c0e, 0xff121418, 0xff15181c, 0xff07080a, 0xff23272e, 0xff15191e, 0xffeceae4, 0xff8d929a, 0xff646a73, 0xff63ddd1, 0xff06201d, 0xff8fd27a, 0xff79b4f0, 0xff121418, 0xffffbf47, 0xffb3a2ff, 0xffff7f70, false },
        { 0xffe1e6eb, 0xffd3dae2, 0xffeef1f4, 0xfff6f7f9, 0xffb9c1ca, 0xffdfe3e8, 0xff16202b, 0xff566271, 0xff7a8592, 0xff8a5a1c, 0xfffbf3e8, 0xff3c8a3a, 0xff0d6575, 0xffffffff, 0xffc47410, 0xff6a52c4, 0xffb83f36, true },
        { 0xff15140f, 0xff1d1b15, 0xff1f1d17, 0xff100f0b, 0xff34302a, 0xff1e1c16, 0xffece5d4, 0xff9a9282, 0xff746d60, 0xff7cc0c9, 0xff0b1a1c, 0xff8fc779, 0xff8aa0d8, 0xff221f18, 0xffe8a33a, 0xffb39be8, 0xffef7a6e, false },
        { 0xffc9ced4, 0xffd2d6db, 0xffdadee2, 0xffe1e4e7, 0xffa8b0b9, 0xffcfd3d8, 0xff1b232c, 0xff4f5a66, 0xff6b7581, 0xff0d6575, 0xffffffff, 0xff357a33, 0xff2a5f9a, 0xffe4e7ea, 0xffad640d, 0xff5b46b0, 0xffa5382f, true },
        { 0xffbcc5d0, 0xffc7cfd8, 0xffd1d8e0, 0xffd9dfe6, 0xff98a5b4, 0xffc5cdd7, 0xff18212d, 0xff47546a, 0xff657187, 0xff355e9c, 0xffffffff, 0xff357a33, 0xff1f6f8a, 0xffdde3e9, 0xffad640d, 0xff5b46b0, 0xffa5382f, true },
    };
    const auto& s = p[current];
    auto C = [] (juce::uint32 v) { return juce::Colour (v); };
    bg = C (s.bg); header = C (s.header); panel = C (s.panel); well = C (s.well); line = C (s.line); grid = C (s.grid);
    text = C (s.text); muted = C (s.muted); faint = C (s.faint); accent = C (s.accent); onAccent = C (s.onAccent); ok = C (s.ok);
    side = C (s.side); popup = C (s.popup); direct = C (s.direct); target = C (s.target); warn = C (s.warn); lightPanels = s.light;
}
inline juce::Colour shade (float a)  { return lightPanels ? juce::Colours::black.withAlpha (a * 0.25f) : juce::Colours::black.withAlpha (a); }
inline juce::Colour hilite (float a) { return lightPanels ? juce::Colours::black.withAlpha (a * 0.6f) : juce::Colours::white.withAlpha (a); }

inline juce::Font ui (float size, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Hiragino Sans", size, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
   #endif
}
inline juce::Font mono (float size, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Menlo", size, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
   #endif
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel() { apply(); }
    void apply()
    {
        setColour (juce::TextButton::buttonColourId, panel);
        setColour (juce::TextButton::buttonOnColourId, accent);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, onAccent);
        setColour (juce::ComboBox::backgroundColourId, lightPanels ? juce::Colours::white : panel.brighter (0.06f));
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::arrowColourId, muted);
        setColour (juce::PopupMenu::backgroundColourId, popup);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::headerTextColourId, muted);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
        setColour (juce::PopupMenu::highlightedTextColourId, onAccent);
        setColour (juce::Label::textColourId, text);
        setColour (juce::TextEditor::backgroundColourId, well);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.4f));
        setColour (juce::CaretComponent::caretColourId, accent);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        auto col = b.findColour (on ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId);
        if (! on && (over || down)) col = lightPanels ? col.darker (0.06f) : col.brighter (0.12f);
        g.setColour (col); g.fillRoundedRectangle (r, 4.0f);
        if (! on) { g.setColour (line); g.drawRoundedRectangle (r, 4.0f, 1.0f); }
    }
    juce::Font getTextButtonFont (juce::TextButton& b, int h) override
    {
        const float px = (float) (double) b.getProperties().getWithDefault ("fontPx", 12.0);
        return ui (juce::jmin (px, h * 0.5f));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui (12.0f); }
    juce::Font getPopupMenuFont() override { return ui (13.0f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
};

inline const bool initialised = [] { setSkin (0); return true; }();
}
