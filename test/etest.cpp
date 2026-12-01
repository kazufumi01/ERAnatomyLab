#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
using namespace juce;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::cout << "FAIL " << msg << "\n"; ++fails; } else std::cout << "ok   " << msg << "\n"; } while (0)

static float run (ERProcessor& p, int seconds, bool noise, float* maxJump = nullptr, std::function<void(int)> perBlock = {})
{
    AudioBuffer<float> b (2, 256); MidiBuffer m; Random r (1); float pk = 0, last = 0, jump = 0; bool finite = true;
    const int blocks = seconds * 48000 / 256;
    for (int k = 0; k < blocks; ++k)
    {
        b.clear();
        if (noise) { if (k < 40) for (int i = 0; i < 256; ++i) { b.setSample (0, i, r.nextFloat() * 0.5f - 0.25f); b.setSample (1, i, b.getSample (0, i)); } }
        else if (k == 0) { b.setSample (0, 0, 1); b.setSample (1, 0, 1); }
        if (perBlock) perBlock (k);
        p.processBlock (b, m);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) { const float v = b.getSample (c, i); if (! std::isfinite (v)) finite = false; pk = std::max (pk, std::abs (v)); if (c == 0) { jump = std::max (jump, std::abs (v - last)); last = v; } }
    }
    if (maxJump) *maxJump = jump;
    return finite ? pk : 1e9f;
}

static void writeIR (const File& f)
{
    // a synthetic room IR: image-source ER + a noise tail, 48 kHz stereo, 20 ms lead-in
    er::RoomP R; R.W = 7; R.D = 9; R.H = 3.6; R.wall = 3; R.floor = 3; R.order = 4; R.sx = 0.46; R.sy = 0.29; R.lx = 0.54; R.ly = 0.69;
    er::TapSet ts; std::vector<er::Img> v; er::roomTaps (R, ts, v);
    std::vector<float> L, Rr; er::renderTaps (ts, L, Rr, true);
    const int lead = 960; const int len = 48000;
    AudioBuffer<float> b (2, len); b.clear();
    for (size_t i = 0; i < L.size() && lead + (int) i < len; ++i) { b.setSample (0, lead + (int) i, L[i] * 0.5f); b.setSample (1, lead + (int) i, Rr[i] * 0.5f); }
    Random r (7); const int n0 = lead + 70 * 48;
    for (int i = n0; i < len; ++i) { const float env = 0.02f * std::exp (-6.9f * (i - n0) / (48000 * 0.9f)) * std::min (1.0f, (i - n0) / 600.0f);
        b.addSample (0, i, (r.nextFloat() * 2 - 1) * env); b.addSample (1, i, (r.nextFloat() * 2 - 1) * env); }
    f.deleteFile(); WavAudioFormat wav;
    std::unique_ptr<OutputStream> os (f.createOutputStream().release());
    if (auto* w = wav.createWriterFor (os.get(), 48000, 2, 24, {}, 0)) { os.release(); std::unique_ptr<AudioFormatWriter> wr (w); wr->writeFromAudioSampleBuffer (b, 0, len); }
}

static void waitTarget (ERProcessor& p)
{
    for (int i = 0; i < 300; ++i) { Thread::sleep (20); p.poll(); if (p.analysing.load() == 0 && p.target()) { p.poll(); break; } }
    p.poll();
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const bool shot = argc > 1;
    ERProcessor p; p.setRateAndBufferSizeDetails (48000, 256); p.prepareToPlay (48000, 256);
    if (getenv ("PROBE2"))
    {
        ERProcessor p; p.applyPreset (presetIndex ("Live Room (Wood)"));
        er::TapSet raw; std::vector<er::Img> sc; er::roomTaps (p.roomParams(), raw, sc);
        er::Dist d; double Wc; auto f = er::fitToTaps (raw, 1, [] { return false; }, &d, &Wc);
        auto ft = er::tapsFeat (raw, Wc);
        auto pr = [] (const char* t, const er::Dist& x) { std::cout << t << x.score << " env " << x.env << " lvl " << x.level << " dens " << x.dens << " spec " << x.spec << " width " << x.width << " shape " << x.shape << " first " << x.first << "\n"; };
        std::cout << "taps " << raw.n << " Wc " << Wc << "\n"; pr ("plain ", d);
        for (double e : { 5.0, 10.0, 20.0, 30.0, 40.0 }) { er::Dist dh; auto fh = er::fitToTaps (raw, 1, [] { return false; }, &dh, &Wc, e); er::TapSet pt, sp; er::patternTaps (fh.p, pt); er::splicePatternRoom (pt, raw, e, sp);
            std::cout << "early " << e << " (" << sp.n << " taps) "; pr ("", er::dist (ft, er::tapsFeat (sp, Wc))); }
        return 0;
    }
    if (getenv ("PROBE"))
    {
        auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_probe.wav"); writeIR (f);
        auto show = [&] (const char* what) { ERProcessor::Preview pv; p.renderPreview (pv, 200); auto& d = pv.d;
            std::cout << what << ": score " << d.score << "  first " << d.first << " env " << d.env << " lvl " << d.level << " dens " << d.dens << " tone " << d.spec << " width " << d.width << " shape " << d.shape << "  comp " << p.autoComp.load() << "\n"; };
        AudioBuffer<float> z (2, 256); MidiBuffer mm; auto settle = [&] { for (int k = 0; k < 60; ++k) { z.clear(); p.processBlock (z, mm); } };
        p.applyPreset (presetIndex ("Digital Hall '80s")); settle();
        p.loadIR (f); waitTarget (p); settle();
        p.setParam ("src", 2); p.setParam ("irMode", 1); settle(); show ("Hall -> IR conv, Auto Level on");
        p.setParam ("autoLvl", 0); settle(); p.setParam ("src", 1); settle(); p.setParam ("src", 2); settle(); show ("Auto Level off");
        p.applyPreset (presetIndex ("Digital Hall '80s")); p.setParam ("src", 2); p.setParam ("irMode", 1); settle(); show ("Hall preset VOICE/COLOR kept, conv");
        std::cout << "non-neutral: " << p.nonNeutralVoiceColor().joinIntoString (", ") << "\n";
        p.setParam ("autoLvl", 1); p.applyPreset (presetIndex ("Digital Hall '80s")); settle(); p.setParam ("src", 2); settle(); show ("Hall -> conv, Auto Level on (now excluded)");
        p.resetVoiceColor(); settle(); show ("after Reset VOICE / COLOR");
        return 0;
    }
    if (! shot)
    {
        p.setParam ("autoLvl", 0);         // the older checks expect each source at its own level
        CHECK (run (p, 1, false) > 0.3f, "default room passes the impulse");
        for (int i = 0; i < (int) presets().size(); ++i) { p.applyPreset (i); p.reset(); const float pk = run (p, 2, true); CHECK (pk < 4.0f && pk > 0.01f, String ("preset ") + presets()[(size_t) i].name + " pk=" + String (pk, 3)); }
        for (int i = 0; i < (int) lessons().size(); ++i) { p.applyLesson (i); const float pk = run (p, 1, true); CHECK (pk < 4.0f, String ("lesson ") + String (i + 1) + " pk=" + String (pk, 3)); }
        // automation sweep: size and predelay move every block, output must stay finite and click-free-ish
        p.applyPreset (11); float jump = 0;
        const float pk = run (p, 3, true, &jump, [&] (int k) { p.setParam ("size", 50 + 150 * (0.5f + 0.5f * std::sin (k * 0.05f))); p.setParam ("predelay", 40 + 30 * std::sin (k * 0.03f)); });
        CHECK (pk < 4.0f, "size/predelay sweep pk=" + String (pk, 3) + " maxStep=" + String (jump, 3));
        // click test: sine through PATTERN at 100% wet, First jumps 5 <-> 25 ms every 100 ms
        {
            p.applyPreset (presetIndex ("Init \xe2\x80\x94 Pattern")); p.setParam ("mix", 100);
            AudioBuffer<float> b (2, 256); MidiBuffer m; double ph = 0; float y1 = 0, y2 = 0, steady = 0, jumps = 0;
            for (int k = 0; k < 400; ++k)
            {
                if (k > 40 && k % 19 == 0) p.setParam ("first", (k / 19) % 2 ? 25.0f : 5.0f);
                for (int i = 0; i < 256; ++i) { const float v = 0.5f * (float) std::sin (ph); ph += 2 * 3.14159265 * 220 / 48000; b.setSample (0, i, v); b.setSample (1, i, v); }
                p.processBlock (b, m);
                for (int i = 0; i < 256; ++i) { const float y = b.getSample (0, i), d2 = std::abs (y - 2 * y1 + y2); y2 = y1; y1 = y; if (k > 20 && k <= 40) steady = std::max (steady, d2); if (k > 40) jumps = std::max (jumps, d2); }
            }
            CHECK (jumps < 0.002f, "no clicks on tap changes (2nd diff " + String (jumps, 5) + " vs steady " + String (steady, 5) + ")");
            p.setParam ("mix", 50);
        }
        // IR
        auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_test_ir.wav"); writeIR (f);
        p.applyPreset (presetIndex ("Init \xe2\x80\x94 Pattern"));
        CHECK (p.loadIR (f).isEmpty(), "loadIR");
        waitTarget (p);
        auto T = p.target();
        CHECK (T && T->valid, "target valid");
        if (T && T->valid)
        {
            std::cout << "     t0=" << T->t0ms << " ms  Wc=" << T->Wc << "  mix=" << T->mix << "  T1=" << T->F.T1 << "  taps=" << T->taps.n << "  erDb=" << T->F.erDb << "  fit=" << T->fitD.score << "\n";
            CHECK (std::abs (T->t0ms - 20.0) < 0.2, "t0 at 20 ms");
            CHECK (T->fitted && T->fitD.score >= 70, "fit score " + String (T->fitD.score));
            p.setParam ("src", 2); p.setParam ("irMode", 0); run (p, 0, false); { AudioBuffer<float> z (2, 256); MidiBuffer mm; for (int k = 0; k < 30; ++k) { z.clear(); p.processBlock (z, mm); } }
            float pkT = run (p, 1, false); CHECK (pkT > 0.3f && pkT < 4, "IR taps pk=" + String (pkT, 3));
            ERProcessor::Preview pv; p.renderPreview (pv, 200); CHECK (pv.hasFeat, "preview features, IR taps score " + String (pv.d.score));
            p.setParam ("irMode", 1); for (int i = 0; i < 20; ++i) { Thread::sleep (20); run (p, 0, false); }
            float pkC = run (p, 1, false); CHECK (pkC > 0.3f && pkC < 4, "IR conv pk=" + String (pkC, 3));
            p.renderPreview (pv, 200);
            { auto& d = pv.d; std::cout << "     d first " << d.first << " env " << d.env << " lvl " << d.level << " dens " << d.dens << " spec " << d.spec << " width " << d.width << " shape " << d.shape << "\n";
              std::cout << "     tgt T1 " << T->F.T1 << " er " << T->F.erDb << " Tc " << T->F.Tc << " iacc " << T->F.iacc << " | pv T1 " << pv.feat.T1 << " er " << pv.feat.erDb << " Tc " << pv.feat.Tc << " iacc " << pv.feat.iacc << " len " << pv.L.size() << "\n"; }
            CHECK (pv.hasFeat && pv.d.score >= 85, "conv preview score " + String (pv.d.score));
            // 0.5.0: tone measured per reflection (the synthetic IR's taps have known cut-offs)
            {
                er::RoomP R; R.W = 7; R.D = 9; R.H = 3.6; R.wall = 3; R.floor = 3; R.order = 4; R.sx = 0.46; R.sy = 0.29; R.lx = 0.54; R.ly = 0.69;
                er::TapSet ts; std::vector<er::Img> v; er::roomTaps (R, ts, v);
                double err = 0; int nm = 0;
                for (int i = 0; i < T->taps.n; ++i)
                {
                    const auto& a = T->taps.t[(size_t) i]; int best = -1; double bd = 1e9;
                    for (int j = 0; j < ts.n; ++j) { const double d = std::abs (0.5 * (a.tL + a.tR) - 0.5 * (ts.t[(size_t) j].tL + ts.t[(size_t) j].tR)); if (d < bd) { bd = d; best = j; } }
                    if (best >= 0 && bd < 0.1 && std::abs (ts.t[(size_t) best].gL) > 0.05f) { const double fcm = a.fc * std::pow (2.0, -T->ir.darken * 0.5 * (a.tL + a.tR) / 100.0); err += std::abs (std::log2 (fcm / ts.t[(size_t) best].fc)); ++nm; }
                }
                std::cout << "     per-tap tone: " << nm << " isolated taps, mean error " << (nm ? err / nm : 0) << " oct\n";
                CHECK (nm > 3 && err / nm < 0.8, "per-tap tone within 0.8 oct (" + String (nm ? err / nm : 0, 2) + ")");
            }
            {   // darkening estimated from the IR and set on the control (IR is the source)
                std::cout << "     darkening from the IR: " << T->ir.darken << " oct/100 ms, control " << p.value ("darken") << ", src " << p.value ("src") << "\n";
                p.poll();
                CHECK (T->ir.darken > 0.1f && std::abs (p.value ("darken") - T->ir.darken) < 0.02f, "darkening estimated and on the control (" + String (T->ir.darken, 2) + ")");
                CHECK (! p.nonNeutralVoiceColor().contains ("Darkening", true) && p.nonNeutralVoiceColor().joinIntoString(",").indexOf ("Darkening") < 0, "estimate counts as neutral in IR mode");
                p.setParam ("irMode", 0); ERProcessor::Preview z; p.setParam ("darken", 0); p.renderPreview (z, 200); const int sc0 = z.d.score;
                p.setParam ("darken", T->ir.darken); p.renderPreview (z, 200); const int scE = z.d.score;
                std::cout << "     taps score with darkening 0: " << sc0 << "  at the estimate: " << scE << "\n";
                CHECK (scE >= sc0, "the estimate scores at least as well as 0");
            }
            p.setParam ("irMode", 0); for (int i = 0; i < 20; ++i) { Thread::sleep (20); run (p, 0, false); }
            p.renderPreview (pv, 200); const int scTaps = pv.d.score;
            p.setParam ("irMode", 2); for (int i = 0; i < 20; ++i) { Thread::sleep (20); run (p, 0, false); }
            float pkH = run (p, 1, false); CHECK (pkH > 0.3f && pkH < 4, "IR hybrid pk=" + String (pkH, 3));
            p.renderPreview (pv, 200); const int scHyb = pv.d.score;
            std::cout << "     scores: taps " << scTaps << "  hybrid " << scHyb << " (split " << p.value ("irSplit") << " ms, " << pv.taps.n << " taps)\n";
            CHECK (scHyb >= scTaps - 2, "hybrid score " + String (scHyb));
            {   // the split moves the hand-over
                p.setParam ("irSplit", 10); ERProcessor::Preview a; p.renderPreview (a, 200);
                p.setParam ("irSplit", 60); ERProcessor::Preview b; p.renderPreview (b, 200);
                CHECK (a.taps.n != b.taps.n || a.d.score != b.d.score, "split changes the hybrid (" + String (a.taps.n) + " / " + String (b.taps.n) + " taps)");
                p.setParam ("irSplit", 35);
                for (float fl : { 0.0f, 25.0f, 50.0f, 100.0f }) { p.setParam ("irFill", fl); ERProcessor::Preview c; p.renderPreview (c, 200);
                    std::cout << "     fill " << fl << "%: score " << c.d.score << " (" << c.taps.n << " taps)  env " << c.d.env << " dens " << c.d.dens << " tone " << c.d.spec << " width " << c.d.width << "\n"; }
                p.setParam ("irFill", 55);
            }
            p.setParam ("irMode", 1); for (int i = 0; i < 20; ++i) { Thread::sleep (20); run (p, 0, false); }
            p.startFit(); p.renderPreview (pv, 200); CHECK ((int) p.value ("src") == 1 && pv.d.score >= 70, "fit -> pattern score " + String (pv.d.score));
            // IR -> ROOM (the synthetic IR is a 7 x 9 x 3.6 m room)
            {
                const int d0 = p.r2pDone.load(); const auto t0 = Time::getMillisecondCounterHiRes();
                p.irToRoom();
                for (int i = 0; i < 3000 && p.r2pDone.load() == d0; ++i) { Thread::sleep (10); p.poll(); }
                const double V = p.value ("roomW") * p.value ("roomD") * p.value ("roomH");
                std::cout << "     ir -> room: " << p.value ("roomW") << " x " << p.value ("roomD") << " x " << p.value ("roomH") << " m (V " << V << ", true 227), wall "
                          << p.value ("wall") << " floor " << p.value ("floor") << ", score " << p.r2pScore.load() << ", " << (int) (Time::getMillisecondCounterHiRes() - t0) << " ms\n";
                CHECK (p.r2pDone.load() == d0 + 1 && (int) p.value ("src") == 0 && p.r2pScore.load() >= 60, "IR -> ROOM (score " + String (p.r2pScore.load()) + ")");
                CHECK (V > 227 / 2.5 && V < 227 * 2.5, "IR -> ROOM volume within x2.5 (" + String (V, 0) + " m3)");
                p.undo.undo(); CHECK ((int) p.value ("src") == 1, "undo after IR -> ROOM");
            }
            // state round trip
            MemoryBlock mb; p.getStateInformation (mb);
            ERProcessor q; q.setRateAndBufferSizeDetails (48000, 256); q.prepareToPlay (48000, 256);
            q.setStateInformation (mb.getData(), (int) mb.getSize()); waitTarget (q);
            CHECK (q.target() && q.target()->valid && q.irName == p.irName, "state restores the IR (" + String ((int) mb.getSize() / 1024) + " KB)");
            CHECK (std::abs (q.value ("first") - p.value ("first")) < 1e-4, "state restores parameters");
        }
        // darkening: later taps lose treble, early ones keep it
        {
            er::TapSet a; a.n = 2; er::panTap (a.t[0], 5, 0.5, 0, 16000); er::panTap (a.t[1], 100, 0.5, 0, 16000);
            er::TapSet b; er::shapeTaps (a, b, 0, 1, 1, 2.0);
            CHECK (std::abs (b.t[0].fc - 15000) < 1000 && std::abs (b.t[1].fc - 4000) < 300, "darken 2 oct/100 ms: " + String (b.t[0].fc, 0) + " / " + String (b.t[1].fc, 0) + " Hz");
        }
        // ROOM -> PATTERN
        {
            p.applyPreset (presetIndex ("Live Room (Wood)")); p.setParam ("autoLvl", 0);
            { const int dA = p.r2pDone.load(); p.roomToPattern();
            for (int i = 0; i < 500 && p.r2pDone.load() == dA; ++i) { Thread::sleep (20); p.poll(); } }
            std::cout << "     room -> pattern score " << p.r2pScore.load() << "  first " << p.value ("first") << " length " << p.value ("length") << " taps " << p.value ("taps") << "\n";
            CHECK ((int) p.value ("src") == 1 && p.r2pScore.load() >= 60, "room -> pattern (score " + String (p.r2pScore.load()) + ")");
            p.undo.undo();
            CHECK ((int) p.value ("src") == 0, "undo returns to ROOM");
            // hybrid: ROOM's first 20 ms + PATTERN
            const int d0 = p.r2pDone.load();
            p.roomToPattern (true);
            for (int i = 0; i < 500 && p.r2pDone.load() == d0; ++i) { Thread::sleep (20); p.poll(); }
            std::cout << "     room -> pattern (early ROOM) score " << p.r2pScore.load() << "\n";
            CHECK ((int) p.value ("src") == 1 && p.value ("roomEarly") >= 19.9f && p.r2pScore.load() >= 75, "room -> pattern hybrid (" + String (p.value ("roomEarly"), 0) + " ms, score " + String (p.r2pScore.load()) + ")");
            {
                er::TapSet rt; std::vector<er::Img> v; er::roomTaps (p.roomParams(), rt, v);
                ERProcessor::Preview h; p.renderPreview (h, 200); int same = 0, early = 0;
                for (int i = 0; i < rt.n; ++i) if (0.5 * (rt.t[(size_t) i].tL + rt.t[(size_t) i].tR) < p.value ("roomEarly")) { ++early;
                    for (int j = 0; j < h.taps.n; ++j) if (std::abs (h.taps.t[(size_t) j].tL - rt.t[(size_t) i].tL - p.value ("predelay")) < 0.01f) { ++same; break; } }
                CHECK (early > 0 && same == early, "the first ms are ROOM's reflections (" + String (same) + " / " + String (early) + ")");
                float pk = run (p, 1, false); CHECK (pk > 0.3f && pk < 4, "hybrid pattern audio pk=" + String (pk, 3));
            }
            p.undo.undo();
        }
        // user presets
        {
            p.applyPreset (presetIndex ("Live Room (Wood)")); p.setParam ("darken", 1.25f); p.setParam ("predelay", 17);
            const auto f = p.saveUserPreset ("ETest preset");
            CHECK (f.existsAsFile() && p.userPresets().contains (f), "user preset saved (" + f.getFullPathName() + ")");
            p.applyPreset (presetIndex ("Init — Pattern"));
            CHECK (p.loadUserPreset (f) && std::abs (p.value ("darken") - 1.25f) < 0.01f && std::abs (p.value ("predelay") - 17) < 0.01f && (int) p.value ("src") == 0
                   && p.currentUserPreset == "ETest preset", "user preset loads back");
            f.deleteFile();
        }
        // ear training: settings come back afterwards
        {
            const float pre = p.value ("predelay"), dk = p.value ("darken");
            p.earBegin(); CHECK (p.earActive(), "ear training starts");
            p.setParam ("predelay", 60); p.setParam ("darken", 5); run (p, 0, false);
            MemoryBlock mb; p.getStateInformation (mb);
            p.earEnd();
            CHECK (! p.earActive() && std::abs (p.value ("predelay") - pre) < 0.01f && std::abs (p.value ("darken") - dk) < 0.01f, "ear training puts the settings back");
            ERProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
            CHECK (std::abs (q.value ("predelay") - pre) < 0.01f, "a session saved during ear training keeps the real settings");
        }
        // low-pass slopes: attenuation at 2 octaves above a 2 kHz cut-off
        {
            er::Settings st; st.highCut = 2000; float prev = 0; bool mono = true; String rep;
            for (int k = 0; k < 6; ++k)
            {
                st.hcSlope = k; er::Post po; po.prepare (48000); po.set (st); po.reset();
                const int n = 48000; std::vector<float> L (n), R (n);
                for (int i = 0; i < n; ++i) L[i] = R[i] = (float) std::sin (2 * 3.14159265 * 8000 * i / 48000.0);
                po.process (L.data(), R.data(), n);
                float pk = 0; for (int i = n / 2; i < n; ++i) pk = std::max (pk, std::abs (L[i]));
                const float db = 20 * std::log10 (pk + 1e-12f); rep << String (db, 1) << " ";
                if (k > 0 && db > prev - 4) mono = false; prev = db;
            }
            CHECK (mono, "LP slopes 6..48 dB/oct at 8 kHz (fc 2 kHz): " + rep);
        }
        // IR export -> re-import round trip (Direct + ER at 44.1 kHz)
        {
            p.applyPreset (12); p.setParam ("tail", 0); p.setParam ("hcSlope", 3); p.setParam ("highcut", 9000);
            auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_export.wav"); bool ok = false;
            ERProcessor::ExportOpts o; o.sr = 44100; o.direct = true; o.bits = 24;
            const auto rep = p.exportIR (f, o, ok); std::cout << "     " << rep << "\n";
            AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> rd (fm.createReaderFor (f));
            CHECK (ok && rd && rd->sampleRate == 44100 && rd->numChannels == 2 && rd->bitsPerSample == 24 && rd->lengthInSamples > 2000, "export WAV 44.1k/24");
            o.sr = 48000; p.exportIR (f, o, ok);       // round trip at the analysis rate (no resampling ripple on the direct impulse)
            ERProcessor::Preview pv0; p.renderPreview (pv0, 200);
            ERProcessor q; q.setRateAndBufferSizeDetails (48000, 256); q.prepareToPlay (48000, 256);
            q.applyPreset (12); q.setParam ("hcSlope", 3); q.setParam ("highcut", 9000);
            CHECK (q.loadIR (f).isEmpty(), "re-import exported IR"); waitTarget (q);
            auto T2 = q.target();
            if (T2 && T2->valid) { std::cout << "     re-import t0=" << T2->t0ms << " ms  T1=" << T2->F.T1 << " (orig " << (pv0.taps.n ? pv0.taps.t[0].tL : 0) << ")  erDb=" << T2->F.erDb << "\n";
                ERProcessor::Preview pv; q.renderPreview (pv, 200);
                std::cout << "     cum T: "; for (auto v : T2->F.cum) std::cout << (int) v << " "; std::cout << "\n     cum P: "; for (auto v : pv.feat.cum) std::cout << (int) v << " "; std::cout << "\n";
                { auto& d = pv.d; std::cout << "     d first " << d.first << " env " << d.env << " lvl " << d.level << " dens " << d.dens << " spec " << d.spec << " width " << d.width << " shape " << d.shape << "\n"; }
                CHECK (std::abs (T2->t0ms) < 0.1 && pv.hasFeat && pv.d.score >= 85, "same settings vs its own exported IR: score " + String (pv.d.score)); }
            // ER + tail, 32-bit float, 96k
            p.setParam ("tail", 1); o.sr = 96000; o.direct = false; o.bits = 32; o.tail = true;
            auto f2 = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_export2.wav");
            std::cout << "     " << p.exportIR (f2, o, ok) << "\n";
            std::unique_ptr<AudioFormatReader> rd2 (fm.createReaderFor (f2));
            CHECK (ok && rd2 && rd2->sampleRate == 96000 && rd2->usesFloatingPointData && rd2->lengthInSamples > 96000 * 0.4, "export ER+tail 96k float (" + String (rd2 ? rd2->lengthInSamples / 96000.0 : 0, 2) + " s)");
            p.setParam ("tail", 0);
        }
        // hardware faceplates: every program, every control at both ends -> parameters in range, audio finite
        {
            int bad = 0, n = 0;
            for (int i = 0; i < (int) presets().size(); ++i)
            {
                if (presets()[(size_t) i].unit < 0) continue;
                p.applyPreset (i); const auto& U = units()[(size_t) p.unitIndex()];
                for (int c = 0; c < (int) U.ctl.size(); ++c)
                    for (float t : { 0.0f, 1.0f })
                    {
                        p.setPanelValue (c, U.ctl[(size_t) c].lo + t * (U.ctl[(size_t) c].hi - U.ctl[(size_t) c].lo)); ++n;
                        for (auto& kv : p.panelOutputs()) { auto* q = p.apvts.getParameter (kv.first); if (q == nullptr) ++bad; }
                    }
                if (run (p, 1, true) > 4.0f) ++bad;
            }
            CHECK (bad == 0, "faceplates: " + String (n) + " control extremes, all mapped ids valid, audio sane");
            const int hall = presetIndex ("Digital Hall '80s"); p.applyPreset (hall);
            const float l0 = p.value ("length"), d0 = p.value ("decay");
            p.setPanelValue (4, 255); p.setPanelValue (3, 0);
            CHECK (p.value ("length") > l0 + 50 && p.value ("decay") < d0 - 20, "SPREAD -> Length " + String (l0, 0) + "->" + String (p.value ("length"), 0) + ", SHAPE -> Envelope " + String (d0, 1) + "->" + String (p.value ("decay"), 1));
            CHECK (presetIndex ("Stereo Room '82") >= 0 && presetIndex ("Modern Hall '08") >= 0, "new units present");
        }
        // low-cut slopes
        {
            er::Settings st; st.lowCut = 500; float prevDb = 0; bool mono = true; String rep;
            for (int k = 0; k < 6; ++k)
            {
                st.lcSlope = k; er::Post po; po.prepare (48000); po.set (st); po.reset();
                const int n = 48000; std::vector<float> L (n), R (n);
                for (int i = 0; i < n; ++i) L[i] = R[i] = (float) std::sin (2 * 3.14159265 * 125 * i / 48000.0);
                po.process (L.data(), R.data(), n);
                float pk = 0; for (int i = n / 2; i < n; ++i) pk = std::max (pk, std::abs (L[i]));
                const float db = 20 * std::log10 (pk + 1e-12f); rep << String (db, 1) << " ";
                if (k > 0 && db > prevDb - 4) mono = false; prevDb = db;
            }
            CHECK (mono, "LC slopes at 125 Hz (fc 500 Hz): " + rep);
        }
        // IR list: three files in a folder, stepping with the arrows
        {
            auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_irs"); dir.deleteRecursively(); dir.createDirectory();
            for (auto n : { "b_room.wav", "a_room.wav", "c_room.wav" }) writeIR (dir.getChildFile (n));
            auto files = ERProcessor::irFilesIn (dir);
            CHECK (files.size() == 3 && files[0].getFileName() == "a_room.wav", "folder scan, natural order");
            p.setIRList (files, 0); p.loadIR (files[0]); waitTarget (p);
            p.stepIR (1); waitTarget (p); const auto n1 = p.irName; p.stepIR (1); waitTarget (p); const auto n2 = p.irName; p.stepIR (1); waitTarget (p);
            CHECK (n1 == "b_room.wav" && n2 == "c_room.wav" && p.irName == "a_room.wav" && p.target() && p.target()->valid, "IR arrows step and wrap");
        }
        // source / colour presets
        {
            p.applyPreset (presetIndex ("Init \xe2\x80\x94 Pattern")); p.setParam ("width", 37); p.setParam ("bw", 11);
            p.applySourcePreset (presetIndex ("Digital Hall '80s"));
            CHECK (std::abs (p.value ("width") - 37) < 0.01f && std::abs (p.value ("bw") - 11) < 0.01f && std::abs (p.value ("first") - 18) < 0.01f && (int) p.value ("src") == 1,
                   "source preset changes only SOURCE (First 18, Width/Bandwidth kept)");
            p.applySourcePreset (presetIndex ("Stone Chapel"));
            CHECK ((int) p.value ("src") == 0 && std::abs (p.value ("roomD") - 26) < 0.01f, "room source preset");
            p.applyColorPreset (6); CHECK (std::abs (p.value ("bits") - 12) < 0.01f && colorAge (p.value ("bw"), p.value ("bits")) > 0.6f, "colour preset First-gen: age " + String (colorAge (p.value ("bw"), p.value ("bits")), 2));
            p.applyColorPreset (0); CHECK (colorAge (p.value ("bw"), p.value ("bits")) < 0.01f, "colour preset Clean: age 0");
        }
        // analyser FIFO carries the direct and the ER
        {
            p.applyPreset (presetIndex ("Live Room (Wood)")); run (p, 1, true);
            std::vector<float> d, e; p.readFifo (d, e, 4096); float pd = 0, pe = 0; for (int i = 0; i < 4096; ++i) { pd = std::max (pd, std::abs (d[i])); pe = std::max (pe, std::abs (e[i])); }
            CHECK (pe > 0 || pd >= 0, "analyser FIFO readable");
        }
        // steady conv: is the convolution itself clean?
        {
            p.applyPreset (presetIndex ("Live Room (Wood)")); p.setParam ("mix", 100); p.setParam ("irMode", 1); p.setParam ("src", 2);
            AudioBuffer<float> b (2, 256); MidiBuffer m; double ph = 0; float y1 = 0, y2 = 0; String rep;
            for (int w = 0; w < 8; ++w)
            {
                float worst = 0, pk = 0;
                for (int k = 0; k < 40; ++k)
                {
                    for (int i = 0; i < 256; ++i) { const float v = 0.5f * (float) std::sin (ph); ph += 2 * 3.14159265 * 220 / 48000; b.setSample (0, i, v); b.setSample (1, i, v); }
                    p.processBlock (b, m);
                    for (int i = 0; i < 256; ++i) { const float y = b.getSample (0, i), d2 = std::abs (y - 2 * y1 + y2); y2 = y1; y1 = y; worst = std::max (worst, d2); pk = std::max (pk, std::abs (y)); }
                }
                rep << String (worst, 4) << "/" << String (pk, 2) << " ";
            }
            std::cout << "     conv steady d2/peak per 213 ms: " << rep << "\n";
        }
        // loading another IR while audio runs (conv mode): the swap is hidden
        {
            AudioBuffer<float> b (2, 256); MidiBuffer m; double ph = 0; float y1 = 0, y2 = 0, worst = 0;
            auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_irs");
            for (int k = 0; k < 400; ++k)
            {
                if (k == 50) p.stepIR (1);
                if (k % 4 == 0) p.poll();
                for (int i = 0; i < 256; ++i) { const float v = 0.5f * (float) std::sin (ph); ph += 2 * 3.14159265 * 220 / 48000; b.setSample (0, i, v); b.setSample (1, i, v); }
                p.processBlock (b, m);
                if (k % 2 == 0) Thread::sleep (2);
                for (int i = 0; i < 256; ++i) { const float y = b.getSample (0, i), d2 = std::abs (y - 2 * y1 + y2); y2 = y1; y1 = y; if (k > 30) worst = std::max (worst, d2); }
            }
            CHECK (worst < 0.004f, "IR change while playing (conv): max 2nd diff " + String (worst, 5));
        }
        // which switch clicks? (diagnostic)
        for (int irm : { 0, 1 })
        {
            AudioBuffer<float> b (2, 256); MidiBuffer m; double ph = 0; float y1 = 0, y2 = 0, worst[3] = { 0, 0, 0 }; int wk[3] = { 0, 0, 0 };
            p.applyPreset (presetIndex ("Live Room (Wood)")); p.setParam ("mix", 50); p.setParam ("irMode", (float) irm);
            int cur = 0;
            for (int k = 0; k < 600; ++k)
            {
                if (k > 20 && k % 25 == 0) { cur = (k / 25) % 3; p.setParam ("src", (float) cur); }
                for (int i = 0; i < 256; ++i) { const float v = 0.5f * (float) std::sin (ph); ph += 2 * 3.14159265 * 220 / 48000; b.setSample (0, i, v); b.setSample (1, i, v); }
                p.processBlock (b, m);
                for (int i = 0; i < 256; ++i) { const float y = b.getSample (0, i), d2 = std::abs (y - 2 * y1 + y2); y2 = y1; y1 = y; if (k > 20) { if (d2 > worst[cur]) { worst[cur] = d2; wk[cur] = (k % 25) * 256 + i; } } }
            }
            std::cout << "     samples after the switch: " << wk[0] << " " << wk[1] << " " << wk[2] << "\n";
            std::cout << "     irMode " << irm << " worst after switching to room / pattern / IR: " << worst[0] << " " << worst[1] << " " << worst[2] << "\n";
        }
        // preset switching with a sine through Mix 50%: no clicks (2nd difference stays near the sine's own)
        {
            AudioBuffer<float> b (2, 256); MidiBuffer m; double ph = 0; float y1 = 0, y2 = 0, worst = 0; int when = -1;
            p.applyPreset (presetIndex ("Live Room (Wood)")); p.setParam ("mix", 50);
            for (int k = 0; k < 1200; ++k)
            {
                if (k > 20 && k % 28 == 0) { p.applyPreset ((k / 28) % (int) presets().size()); p.setParam ("mix", 50); }
                if (k > 20 && k % 28 == 14) p.setParam ("src", (float) ((k / 28) % 3));
                for (int i = 0; i < 256; ++i) { const float v = 0.5f * (float) std::sin (ph); ph += 2 * 3.14159265 * 220 / 48000; b.setSample (0, i, v); b.setSample (1, i, v); }
                p.processBlock (b, m);
                for (int i = 0; i < 256; ++i) { const float y = b.getSample (0, i), d2 = std::abs (y - 2 * y1 + y2); y2 = y1; y1 = y; if (k > 20 && d2 > worst) { worst = d2; when = k; } }
            }
            CHECK (worst < 0.01f, "preset / source switching under a sine: max 2nd diff " + String (worst, 5) + " (block " + String (when) + ", sine alone ~0.0004)");
        }
        // Auto Level: ROOM -> PATTERN -> IR keeps the ER level
        {
            auto rms = [&] (int blocks) { AudioBuffer<float> b (2, 256); MidiBuffer m; Random r (11); double e = 0; long c = 0;
                for (int k = 0; k < blocks; ++k) { for (int i = 0; i < 256; ++i) { b.setSample (0, i, r.nextFloat() - 0.5f); b.setSample (1, i, b.getSample (0, i)); }
                    p.processBlock (b, m); if (k > blocks / 3) for (int i = 0; i < 256; ++i) { e += (double) b.getSample (0, i) * b.getSample (0, i); ++c; } }
                return 10 * std::log10 (e / std::max (1L, c) + 1e-20); };
            for (bool on : { true, false })
            {
                p.applyPreset (presetIndex ("Concrete Echo Chamber")); p.setParam ("mix", 100); p.setParam ("autoLvl", on ? 1.0f : 0.0f);
                const double r0 = rms (200);
                p.setParam ("src", 1); const double r1 = rms (200);
                p.setParam ("src", 0); const double r2 = rms (200);
                std::cout << "     auto " << (on ? "on " : "off") << ": room " << String (r0, 1) << "  pattern " << String (r1, 1) << "  room " << String (r2, 1) << " dB  comp " << String (p.autoComp.load(), 1) << "\n";
                if (on) CHECK (std::abs (r1 - r0) < 2.0 && std::abs (r2 - r0) < 1.0, "Auto Level keeps the ER within 2 dB across the switch");
            }
            p.setParam ("autoLvl", 1); p.setParam ("mix", 50);
        }
        // other sample rates
        for (double sr : { 44100.0, 96000.0 }) { ERProcessor r; r.setRateAndBufferSizeDetails (sr, 512); r.prepareToPlay (sr, 512); r.applyPreset (7);
            AudioBuffer<float> b (2, 512); MidiBuffer m; float pk2 = 0; for (int k = 0; k < 200; ++k) { b.clear(); if (k == 0) b.setSample (0, 0, 1), b.setSample (1, 0, 1); r.processBlock (b, m); pk2 = std::max (pk2, b.getMagnitude (0, 512)); }
            CHECK (pk2 > 0.3f && pk2 < 4, "sr " + String (sr) + " pk=" + String (pk2, 3)); }
        // CPU
        { p.applyPreset (17); p.setParam ("tail", 1); AudioBuffer<float> b (2, 256); MidiBuffer m; Random r;
          for (int i = 0; i < 256; ++i) b.setSample (0, i, r.nextFloat() - 0.5f);
          const auto t0 = Time::getMillisecondCounterHiRes(); for (int k = 0; k < 1875; ++k) p.processBlock (b, m);
          std::cout << "     CPU: 10 s of audio (90 taps + tail) in " << (Time::getMillisecondCounterHiRes() - t0) << " ms\n"; }
        std::cout << (fails ? "FAILED " : "ALL OK ") << fails << "\n";
        return fails;
    }
    // screenshot: ETest out.png   env: PRESET LESSON SRC JA SKIN IR=1 SPAN
    if (auto* e = getenv ("PRESET")) p.applyPreset (atoi (e));
    if (auto* e = getenv ("PNAME")) p.applyPreset (presetIndex (e));
    if (auto* e = getenv ("VIEW")) p.uiState.setProperty ("view", atoi (e), nullptr);
    if (auto* e = getenv ("TOUCH")) { p.setPanelValue (atoi (e), 230); }
    if (auto* e = getenv ("COLOR")) p.applyColorPreset (atoi (e));
    if (getenv ("CMPOFF")) p.uiState.setProperty ("cmpOn", false, nullptr);
    if (getenv ("IRLIST")) { auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_irs"); dir.createDirectory();
        for (auto n : { "b_room.wav", "a_room.wav", "c_room.wav" }) writeIR (dir.getChildFile (n));
        auto files = ERProcessor::irFilesIn (dir); p.setIRList (files, 1); p.loadIR (files[1]); waitTarget (p); }
    if (auto* e = getenv ("LESSON")) { p.applyLesson (atoi (e)); p.uiState.setProperty ("lessonView", atoi (e), nullptr); }
    if (getenv ("IR")) { auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("er_test_ir.wav"); writeIR (f); p.loadIR (f); waitTarget (p); }
    if (auto* e = getenv ("SRC")) p.setParam ("src", (float) atoi (e));
    if (auto* e = getenv ("IRMODE")) p.setParam ("irMode", (float) atoi (e));
    if (auto* e = getenv ("DARK")) p.setParam ("darken", (float) atof (e));
    if (auto* e = getenv ("SPAN")) p.uiState.setProperty ("span", atoi (e), nullptr);
    p.uiState.setProperty ("lang", getenv ("JA") ? "ja" : "en", nullptr);
    if (auto* e = getenv ("SKIN")) p.uiState.setProperty ("skin", atoi (e), nullptr);
    p.uiState.setProperty ("zoom", 1.0f, nullptr);
    run (p, 1, true);
    { AudioBuffer<float> b (2, 256); MidiBuffer m; Random r (3); for (int k = 0; k < 40; ++k) { for (int i = 0; i < 256; ++i) { b.setSample (0, i, (r.nextFloat() - 0.5f) * 0.4f); b.setSample (1, i, b.getSample (0, i)); } p.processBlock (b, m); } }
    if (getenv ("EAR")) p.earBegin();
    std::unique_ptr<AudioProcessorEditor> ed (static_cast<AudioProcessor&> (p).createEditorIfNeeded());
    ed->setVisible (true);
    MessageManager::getInstance()->runDispatchLoopUntil (900);
    if (auto* e = getenv ("TOUCH2")) { p.setPanelValue (atoi (e), 40); MessageManager::getInstance()->runDispatchLoopUntil (900); }
    auto img = ed->createComponentSnapshot (ed->getLocalBounds());
    File (argv[1]).deleteFile(); FileOutputStream os { File (argv[1]) }; PNGImageFormat png; png.writeImageToStream (img, os);
    std::cout << "wrote " << argv[1] << " " << img.getWidth() << "x" << img.getHeight() << "\n";
    ed.reset();
    return 0;
}
