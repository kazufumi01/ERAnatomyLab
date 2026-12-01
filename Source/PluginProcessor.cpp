#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <map>

static const char* const kTapIds[] = { "src", "roomW", "roomD", "roomH", "wall", "floor", "order", "srcX", "srcY", "lisX", "lisY",
                                       "first", "length", "taps", "growth", "energy", "decay", "damp", "vari", "predelay", "size", "width", "irMode", "darken", "irSplit", "irFill", "roomEarly" };
static const char* const kIrOpts[] = { "irWin", "irAuto", "irThr", "irWet" };
static constexpr int kNumTapIds = (int) (sizeof (kTapIds) / sizeof (kTapIds[0]));

ERProcessor::ERProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "PARAMS", makeLayout())
{
    scratch.reserve (1400);
    lastSnap.fill (-1e9f);
    startTimerHz (10);
}

ERProcessor::~ERProcessor() { stopTimer(); joinWorker(); if (r2pWorker.joinable()) r2pWorker.join(); }

bool ERProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    const auto in = l.getMainInputChannelSet();
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void ERProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate; maxBlock = std::max (1, samplesPerBlock);
    engine.prepare (sr); post.prepare (sr); tail.prepare (sr);
    conv.prepare ({ sr, (juce::uint32) maxBlock, 2 });
    wet.setSize (2, maxBlock); gPre.assign ((size_t) maxBlock, 1.0f); gPost.assign ((size_t) maxBlock, 1.0f); monoBuf.setSize (1, maxBlock); pdBuf.setSize (2, maxBlock); tailBuf.setSize (2, maxBlock);
    outGain.reset (sr, 0.03); outGain.setCurrentAndTargetValue ((float) er::db2g (value ("out")));
    const float m = value ("mix") / 100.0f; dryG = std::min (1.0f, 2 * (1 - m)); wetG = std::min (1.0f, 2 * m);
    curS = settings(); post.set (curS); post.reset();
    curSrc = (int) value ("src"); curIrMode = (int) value ("irMode"); curConv = curSrc == 2 && curIrMode == 1; curPreMs = value ("predelay");
    trans = Trans::normal; tGain = 1; transSeen = transReq.load();
    lastSnap.fill (-1e9f);
    rebuildTaps (true);
    eCur = curConv ? convE.load() : tapEnergyDb (shaped);
    if (auto t = target(); t && t->valid)
    {
        juce::AudioBuffer<float> b (2, (int) t->erL.size());
        b.copyFrom (0, 0, t->erL.data(), (int) t->erL.size()); b.copyFrom (1, 0, t->erR.data(), (int) t->erR.size());
        conv.loadImpulseResponse (std::move (b), er::kSR, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
        convReady = true;
    }
}

er::RoomP ERProcessor::roomParams() const
{
    er::RoomP R;
    R.W = value ("roomW"); R.D = value ("roomD"); R.H = value ("roomH");
    R.wall = (int) value ("wall"); R.floor = (int) value ("floor"); R.order = (int) value ("order");
    R.sx = value ("srcX"); R.sy = value ("srcY"); R.lx = value ("lisX"); R.ly = value ("lisY");
    return R;
}
er::PatternP ERProcessor::patternParams() const
{
    er::PatternP p;
    p.first = value ("first"); p.length = value ("length"); p.taps = value ("taps"); p.growth = value ("growth");
    p.energy = value ("energy"); p.decay = value ("decay"); p.damp = value ("damp"); p.seed = (int) value ("vari");
    return p;
}
er::Settings ERProcessor::settings() const
{
    er::Settings s;
    s.diffusion = value ("diffusion") / 100.0; s.sizeScale = value ("size") / 100.0;
    s.lowCut = value ("lowcut"); s.highCut = value ("highcut"); s.hcSlope = (int) value ("hcSlope"); s.lcSlope = (int) value ("lcSlope"); s.levelDb = value ("level");
    s.bwKHz = value ("bw"); s.bits = value ("bits"); s.wander = value ("wander") / 100.0;
    s.width = value ("width") / 100.0;
    s.convWidth = (int) value ("src") == 2 && (int) value ("irMode") == 1;
    s.mix = value ("mix") / 100.0; s.outDb = value ("out");
    s.tail = value ("tail") > 0.5f; s.tailRT = value ("tailRT"); s.tailDb = value ("tailLvl");
    return s;
}

void ERProcessor::buildRaw (er::TapSet& out, int src, const er::Target* T, std::vector<er::Img>& sc)
{
    if (src == 0) er::roomTaps (roomParams(), out, sc);
    else if (src == 1)
    {
        const double early = value ("roomEarly");
        if (early < 0.5) er::patternTaps (patternParams(), out);
        else { er::TapSet pt, rt; er::patternTaps (patternParams(), pt); er::roomTaps (roomParams(), rt, sc); er::splicePatternRoom (pt, rt, early, out); }
    }
    else
    {
        const auto& I = T != nullptr ? T->ir : irTaps[irTapIdx.load()];
        if ((int) value ("irMode") == 2) er::hybridTaps (I, value ("irSplit"), value ("irFill") / 100.0, out);
        else out = I.taps;
    }
}

void ERProcessor::sourceTaps (er::TapSet& sh, const er::Target* T)
{
    const int src = (int) value ("src");
    er::TapSet r;
    if (src == 2 && (T == nullptr || ! T->valid)) r.n = 0;
    else { std::vector<er::Img> sc; sc.reserve (1400); buildRaw (r, src, T, sc); }
    er::shapeTaps (r, sh, value ("predelay"), value ("size") / 100.0, value ("width") / 100.0, value ("darken"));
}

void ERProcessor::rebuildTaps (bool instant)
{
    const int src = (int) value ("src");
    if (src == 2 && (int) value ("irMode") == 1) shaped.n = 0;
    else
    {
        buildRaw (raw, src, nullptr, scratch);
        er::shapeTaps (raw, shaped, value ("predelay"), value ("size") / 100.0, value ("width") / 100.0, value ("darken"));
    }
    if (engine.setTaps (shaped, instant)) { pendingRebuild = false; sinceRebuild = 0; }
}

void ERProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if (n > maxBlock) { prepareToPlay (sr, n); }
    const int nIn = getTotalNumInputChannels();
    if (nIn == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // a preset, a source switch or a new IR: fade the ER out, swap everything while it is silent, fade back in
    const int srcNow = (int) value ("src"), irmNow = (int) value ("irMode");
    if (const int r = transReq.load(); r != transSeen || (trans == Trans::normal && curSrc >= 0 && (srcNow != curSrc || irmNow != curIrMode)))
    {
        transSeen = r;
        if (trans == Trans::normal || trans == Trans::in) { trans = Trans::out; tFrom = tGain; tLen = tCount = std::max (1, (int) (sr * 0.010)); }   // tPre stays where it is
        else if (trans == Trans::hold) { tCount = std::max (tCount, (int) (sr * 0.030)); holdDone = false; }      // more changes are still arriving
    }
    // the swap happens at a block boundary while the ER is silent, so the whole next block is rendered with the new settings
    if (trans == Trans::hold && holdDone) { holdDone = false; finishTransition(); trans = Trans::in; tLen = tCount = (int) (sr * 0.025); tGain = 1; tPre = 0; }
    if (trans == Trans::normal)
    {
        // tap-relevant parameters changed? (rate-limited, one cross-fade at a time)
        bool changed = false;
        for (int i = 0; i < kNumTapIds; ++i) { const float v = value (kTapIds[i]); if (v != lastSnap[(size_t) i]) { lastSnap[(size_t) i] = v; changed = true; } }
        if (const int v = irTapsVersion.load(); v != seenIrVersion) { seenIrVersion = v; changed = true; }
        if (changed) pendingRebuild = true;
        sinceRebuild += n;
        if (pendingRebuild && sinceRebuild >= (int) (sr * 0.015) && ! engine.busy()) { rebuildTaps (false); eCur = curConv ? convE.load() : tapEnergyDb (shaped); }
        curS = settings(); curConv = srcNow == 2 && irmNow == 1; curPreMs = value ("predelay"); curSrc = srcNow; curIrMode = irmNow;
        post.set (curS); engine.setWander (curS.wander);
        tail.setup (curS.tailRT, curS.sizeScale);
    }
    const auto& s = curS;
    outGain.setTargetValue ((float) er::db2g (value ("out")));

    auto* L = buffer.getWritePointer (0); auto* R = buffer.getWritePointer (1);
    auto* mono = monoBuf.getWritePointer (0);
    float ip = 0;
    for (int i = 0; i < n; ++i) { mono[i] = 0.5f * (L[i] + R[i]); ip = std::max (ip, std::abs (mono[i])); }
    wet.clear (0, n);
    auto* wL = wet.getWritePointer (0); auto* wR = wet.getWritePointer (1);
    const bool convMode = curConv;
    // the convolution always runs once an IR is loaded, so switching to it never starts from stale history
    engine.process (mono, wL, wR, n, pdBuf.getWritePointer (0), (float) (curPreMs * sr / 1000.0));
    if (convReady.load())
    {
        pdBuf.copyFrom (1, 0, pdBuf, 0, 0, n);
        juce::dsp::AudioBlock<float> blk (pdBuf.getArrayOfWritePointers(), 2, (size_t) n);
        conv.process (juce::dsp::ProcessContextReplacing<float> (blk));
        if (convMode) { wet.addFrom (0, 0, pdBuf, 0, 0, n); wet.addFrom (1, 0, pdBuf, 1, 0, n); }
    }
    // transition envelopes: the fade out is applied after the post chain (so the diffusion rings out under it), the fade in
    // before it (so nothing abrupt enters the diffusion or the tail while the ER comes back)
    for (int i = 0; i < n; ++i)
    {
        if (trans == Trans::out)
        {
            tGain = tFrom * (0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (1.0f - (float) tCount / (float) tLen)));
            if (--tCount <= 0) { trans = Trans::hold; tCount = (int) (sr * (transLong.exchange (false) ? 0.150 : 0.030)); tGain = 0; holdDone = false; }   // a new IR: give the convolution time to switch
        }
        else if (trans == Trans::hold) { tGain = 0; if (tCount > 0 && --tCount <= 0) holdDone = true; }
        else if (trans == Trans::in)
        {
            tPre = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * (1.0f - (float) tCount / (float) tLen));
            if (--tCount <= 0) { trans = Trans::normal; tPre = 1; }
        }
        else { tGain = 1; tPre = 1; }
        gPre[(size_t) i] = tPre; gPost[(size_t) i] = tGain;
        wL[i] *= tPre; wR[i] *= tPre;
    }
    post.process (wL, wR, n);
    {   // analyser: direct (input) and ER (before the tail and the mix)
        int w = fifoW.load();
        for (int i = 0; i < n; ++i) { fifoD[(size_t) w] = mono[i]; fifoE[(size_t) w] = 0.5f * (wL[i] + wR[i]); w = (w + 1) & (fifoSize - 1); }
        fifoW.store (w);
    }
    if (s.tail)
    {
        tailBuf.clear (0, n);
        tail.process (wL, wR, tailBuf.getWritePointer (0), tailBuf.getWritePointer (1), n, (float) er::db2g (s.tailDb));
        wet.addFrom (0, 0, tailBuf, 0, 0, n); wet.addFrom (1, 0, tailBuf, 1, 0, n);
    }
    const float m = value ("mix") / 100.0f, dT = std::min (1.0f, 2 * (1 - m)), wT = std::min (1.0f, 2 * m);
    const float comp = (float) er::db2g (autoComp.load());
    float ep = 0;
    for (int i = 0; i < n; ++i)
    {
        dryG += 0.003f * (dT - dryG); wetG += 0.003f * (wT - wetG);
        wL[i] *= gPost[(size_t) i] * comp; wR[i] *= gPost[(size_t) i] * comp;
        const float g = outGain.getNextValue();
        ep = std::max (ep, std::max (std::abs (wL[i]), std::abs (wR[i])));
        L[i] = (L[i] * dryG + wL[i] * wetG) * g;
        R[i] = (R[i] * dryG + wR[i] * wetG) * g;
    }
    inPeak = std::max (inPeak.load() * 0.9f, ip); erPeak = std::max (erPeak.load() * 0.9f, ep);
}

float ERProcessor::tapEnergyDb (const er::TapSet& t) const
{
    // power gain for a wide-band signal: each tap's one-pole filter passes (1 - a) / (1 + a) of white noise
    double e = 0;
    for (int i = 0; i < t.n; ++i)
    {
        const auto& tp = t.t[(size_t) i]; const double a = er::fcToA (tp.fc, er::kSR);
        e += 0.5 * ((double) tp.gL * tp.gL + (double) tp.gR * tp.gR) * (1 - a) / (1 + a);
    }
    return e > 1e-10 ? (float) (10 * std::log10 (e)) : -100.0f;
}

// called on the audio thread while the ER is silent: take the new settings, then match the ER level if the source changed
void ERProcessor::finishTransition()
{
    const int srcNow = (int) value ("src"), irmNow = (int) value ("irMode");
    curS = settings(); curConv = srcNow == 2 && irmNow == 1; curPreMs = value ("predelay");
    post.set (curS); post.reset(); tail.reset(); engine.setWander (curS.wander); tail.setup (curS.tailRT, curS.sizeScale);
    lastSnap.fill (-1e9f);
    for (int i = 0; i < kNumTapIds; ++i) lastSnap[(size_t) i] = value (kTapIds[i]);
    seenIrVersion = irTapsVersion.load();
    rebuildTaps (true);
    const float eNew = curConv ? convE.load() : tapEnergyDb (shaped);
    float c = autoComp.load();
    if (transPreset.exchange (false)) c = 0;                        // a full preset or lesson: its own level
    else if (value ("autoLvl") > 0.5f && srcNow != curSrc && curSrc >= 0 && eNew > -90 && eCur > -90)
        c = juce::jlimit (-30.0f, 30.0f, eCur + c - eNew);            // keep the level that was heard before the switch
    if (value ("autoLvl") < 0.5f) c = 0;
    autoComp = c;
    eCur = eNew; curSrc = srcNow; curIrMode = irmNow;
}

// ---------------------------------------------------------------------------
void ERProcessor::setParam (const char* id, float v)
{
    if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
}

void ERProcessor::applyPreset (int index)
{
    currentUserPreset = {};
    const auto& P = presets(); if (index < 0 || index >= (int) P.size()) return;
    requestTransition (true);
    undo.beginNewTransaction();
    static const juce::StringArray keep { "irMode", "irWin", "irAuto", "irThr", "irWet", "irSplit", "irFill", "mix", "out", "tail", "tailRT", "tailLvl", "autoLvl" };
    for (auto* id : pid::ids)
        if (! keep.contains (id))
            if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); }
    for (auto& kv : P[(size_t) index].v) setParam (kv.first, kv.second);
    currentPreset = index;
    uiState.setProperty ("preset", index, nullptr);
    const auto& d = P[(size_t) index];
    uiState.setProperty ("unit", d.unit, nullptr); uiState.setProperty ("prog", d.prog, nullptr);
    if (d.unit >= 0)
    {
        juce::StringArray sa; for (float v : d.panel) sa.add (juce::String (v));
        uiState.setProperty ("pnl", sa.joinIntoString (","), nullptr);
        applyPanel();
    }
}

void ERProcessor::readFifo (std::vector<float>& d, std::vector<float>& e, int n) const
{
    d.resize ((size_t) n); e.resize ((size_t) n);
    const int w = fifoW.load();
    for (int i = 0; i < n; ++i) { const int k = (w - n + i + fifoSize) & (fifoSize - 1); d[(size_t) i] = fifoD[(size_t) k]; e[(size_t) i] = fifoE[(size_t) k]; }
}

static bool isSourceId (const juce::String& id, int src)
{
    static const juce::StringArray room { "roomW", "roomD", "roomH", "wall", "floor", "order", "srcX", "srcY", "lisX", "lisY" };
    static const juce::StringArray pat { "first", "length", "taps", "growth", "energy", "decay", "damp", "vari" };
    return src == 0 ? room.contains (id) : src == 1 ? pat.contains (id) : false;
}

void ERProcessor::applySourcePreset (int index)
{
    const auto& P = presets(); if (index < 0 || index >= (int) P.size()) return;
    const auto& d = P[(size_t) index];
    const int src = d.group == 0 ? 0 : 1;
    // the preset's full parameter set, then keep only this source's parameters
    std::map<juce::String, float> m;
    for (auto& kv : d.v) m[kv.first] = kv.second;
    if (d.unit >= 0) { ParamList o; units()[(size_t) d.unit].map (d.prog, d.panel, o); for (auto& kv : o) m[kv.first] = kv.second; }
    requestTransition (false);
    undo.beginNewTransaction();
    for (auto* id : pid::ids)
        if (isSourceId (id, src))
            if (auto* p = apvts.getParameter (id))
            {
                const float v = m.count (id) ? m[id] : p->convertFrom0to1 (p->getDefaultValue());
                setParam (id, v);
            }
    setParam ("src", (float) src);
    currentPreset = -1; uiState.setProperty ("preset", -1, nullptr); uiState.setProperty ("unit", -1, nullptr);
    uiState.setProperty ("srcPreset", index, nullptr);
}

const juce::StringArray& ERProcessor::voiceColorIds()
{
    static const juce::StringArray ids { "predelay", "size", "width", "diffusion", "darken", "lowcut", "highcut", "lcSlope", "hcSlope", "level", "bw", "bits", "wander" };
    return ids;
}
juce::StringArray ERProcessor::nonNeutralVoiceColor() const
{
    juce::StringArray out;
    for (auto& id : voiceColorIds())
        if (auto* p = apvts.getParameter (id))
            if (std::abs (p->getValue() - neutralValue (id)) > 1e-4f)
            {
                if (dynamic_cast<juce::AudioParameterChoice*> (p) != nullptr) { out.add (p->getName (20) + " " + p->getCurrentValueAsText()); continue; }
                const float v = value (id.toRawUTF8()), a = std::abs (v);
                const juce::String num = a >= 1000 ? juce::String (v / 1000.0f, 1) + " k" : a >= 100 ? juce::String ((int) std::round (v)) + " " : a >= 10 ? juce::String (v, 1) + " " : juce::String (v, 2) + " ";
                out.add (p->getName (20) + " " + (num + p->getLabel()).trim());
            }
    return out;
}
void ERProcessor::resetVoiceColor()
{
    requestTransition (false);
    undo.beginNewTransaction();
    for (auto& id : voiceColorIds())
        if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (neutralValue (id)); p->endChangeGesture(); }
}
// the neutral value (normalised): the default, except Darkening with an IR source = the IR's own estimate
float ERProcessor::neutralValue (const juce::String& id) const
{
    auto* p = apvts.getParameter (id); if (p == nullptr) return 0;
    if (id == "darken" && (int) value ("src") == 2)
        if (auto T = target(); T && T->valid)
            return apvts.getParameterRange (id).convertTo0to1 (T->ir.darken);
    return p->getDefaultValue();
}

void ERProcessor::applyColorPreset (int index)
{
    const auto& C = colorPresets(); if (index < 0 || index >= (int) C.size()) return;
    requestTransition (false);
    undo.beginNewTransaction();
    setParam ("bw", C[(size_t) index].bw); setParam ("bits", C[(size_t) index].bits); setParam ("wander", C[(size_t) index].wander);
}

juce::Array<juce::File> ERProcessor::irFilesIn (const juce::File& folder)
{
    auto a = folder.findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac;*.WAV;*.AIF;*.AIFF;*.FLAC");
    struct Cmp { int compareElements (const juce::File& x, const juce::File& y) const { return x.getFileName().compareNatural (y.getFileName()); } } cmp;
    a.sort (cmp);
    return a;
}

void ERProcessor::setIRList (const juce::Array<juce::File>& files, int startIndex)
{
    irList = files; irListIndex = juce::jlimit (-1, files.size() - 1, startIndex);
    juce::StringArray sa; for (auto& f : files) sa.add (f.getFullPathName());
    uiState.setProperty ("irList", sa.joinIntoString ("\n"), nullptr);
    uiState.setProperty ("irIndex", irListIndex, nullptr);
}

juce::String ERProcessor::stepIR (int delta)
{
    if (irList.isEmpty())
    {
        juce::StringArray sa; sa.addLines (uiState.getProperty ("irList", "").toString());
        for (auto& p : sa) if (p.isNotEmpty()) irList.add (juce::File (p));
        irListIndex = (int) uiState.getProperty ("irIndex", 0);
    }
    if (irList.isEmpty()) return "No IR list";
    for (int tries = 0; tries < irList.size(); ++tries)
    {
        irListIndex = ((irListIndex + delta) % irList.size() + irList.size()) % irList.size();
        uiState.setProperty ("irIndex", irListIndex, nullptr);
        if (irList[irListIndex].existsAsFile()) return loadIR (irList[irListIndex]);
    }
    return "Files not found";
}

std::vector<float> ERProcessor::panelDefaults() const
{
    const int u = unitIndex(), pr = unitProg();
    for (auto& d : presets()) if (d.unit == u && d.prog == pr) return d.panel;
    std::vector<float> v; if (u >= 0) for (auto& c : units()[(size_t) u].ctl) v.push_back (0.5f * (c.lo + c.hi));
    return v;
}
std::vector<float> ERProcessor::panelValues() const
{
    const int u = unitIndex(); if (u < 0 || u >= (int) units().size()) return {};
    const auto& U = units()[(size_t) u];
    juce::StringArray sa; sa.addTokens (uiState.getProperty ("pnl", "").toString(), ",", "");
    auto v = panelDefaults();
    for (int i = 0; i < (int) U.ctl.size() && i < sa.size(); ++i) v[(size_t) i] = juce::jlimit (U.ctl[(size_t) i].lo, U.ctl[(size_t) i].hi, sa[i].getFloatValue());
    return v;
}
ParamList ERProcessor::panelOutputs() const
{
    ParamList o; const int u = unitIndex(); if (u < 0 || u >= (int) units().size()) return o;
    auto v = panelValues(); if (v.size() < units()[(size_t) u].ctl.size()) return o;
    units()[(size_t) u].map (unitProg(), v, o);
    return o;
}
void ERProcessor::applyPanel() { for (auto& kv : panelOutputs()) setParam (kv.first, kv.second); }
void ERProcessor::setPanelValue (int ctl, float v)
{
    const int u = unitIndex(); if (u < 0 || u >= (int) units().size()) return;
    const auto& U = units()[(size_t) u]; if (ctl < 0 || ctl >= (int) U.ctl.size()) return;
    auto vals = panelValues();
    vals[(size_t) ctl] = juce::jlimit (U.ctl[(size_t) ctl].lo, U.ctl[(size_t) ctl].hi, v);
    juce::StringArray sa; for (float x : vals) sa.add (juce::String (x));
    uiState.setProperty ("pnl", sa.joinIntoString (","), nullptr);
    applyPanel();
}

void ERProcessor::applyLesson (int index)
{
    const auto& Ls = lessons(); if (index < 0 || index >= (int) Ls.size()) return;
    const auto& l = Ls[(size_t) index];
    requestTransition (true);
    if (const int pi = presetIndex (l.preset); pi >= 0) applyPreset (pi);
    else
    {
        undo.beginNewTransaction();
        static const juce::StringArray keep { "irMode", "irWin", "irAuto", "irThr", "irWet", "irSplit", "irFill", "out", "autoLvl" };
        for (auto* id : pid::ids)
            if (! keep.contains (id))
                if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); }
        currentPreset = -1; uiState.setProperty ("preset", -1, nullptr);
    }
    for (auto& kv : l.v) setParam (kv.first, kv.second);
    uiState.setProperty ("lesson", index, nullptr);
}

// ---------------------------------------------------------------------------
//  IR
// ---------------------------------------------------------------------------
juce::File ERProcessor::userPresetDir()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("JPK").getChildFile ("ER Anatomy Lab").getChildFile ("User Presets");
}
juce::Array<juce::File> ERProcessor::userPresets() const
{
    auto a = userPresetDir().findChildFiles (juce::File::findFiles, false, "*.erpreset");
    std::sort (a.begin(), a.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()) < 0; });
    return a;
}
juce::File ERProcessor::saveUserPreset (const juce::String& nameIn)
{
    const auto name = juce::File::createLegalFileName (nameIn.trim().isEmpty() ? juce::String ("User Preset") : nameIn.trim());
    auto dir = userPresetDir(); dir.createDirectory();
    juce::XmlElement x ("ERPRESET");
    x.setAttribute ("name", nameIn.trim()); x.setAttribute ("version", JucePlugin_VersionString);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            if (rp->getParameterID() == "autoLvl") continue;            // a working aid, not a sound
            auto* e = x.createNewChildElement ("P"); e->setAttribute ("id", rp->getParameterID());
            e->setAttribute ("v", (double) rp->convertFrom0to1 (rp->getValue()));
        }
    if ((int) value ("src") == 2 && lastIRFile.existsAsFile()) x.setAttribute ("ir", lastIRFile.getFullPathName());
    const auto f = dir.getChildFile (name + ".erpreset");
    x.writeTo (f);
    currentUserPreset = nameIn.trim();
    return f;
}
bool ERProcessor::loadUserPreset (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f);
    if (x == nullptr || ! x->hasTagName ("ERPRESET")) return false;
    requestTransition (true);
    apvts.copyState();
    undo.beginNewTransaction();
    for (auto* e : x->getChildWithTagNameIterator ("P"))
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (e->getStringAttribute ("id"))))
        { rp->beginChangeGesture(); rp->setValueNotifyingHost (rp->convertTo0to1 ((float) e->getDoubleAttribute ("v"))); rp->endChangeGesture(); }
    if (const juce::File ir (x->getStringAttribute ("ir")); x->hasAttribute ("ir") && ir.existsAsFile()) loadIR (ir);
    currentPreset = -1; uiState.setProperty ("preset", -1, nullptr); uiState.setProperty ("unit", -1, nullptr);
    autoComp = 0;
    currentUserPreset = x->getStringAttribute ("name", f.getFileNameWithoutExtension());
    return true;
}

void ERProcessor::earBegin()
{
    if (earSnap.isValid()) return;
    earSnap = apvts.copyState();
}
void ERProcessor::earEnd()
{
    if (! earSnap.isValid()) return;
    requestTransition (true);
    auto snap = earSnap; earSnap = juce::ValueTree();
    for (int i = 0; i < snap.getNumChildren(); ++i)
    {
        auto c = snap.getChild (i);
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (c.getProperty ("id").toString())))
            rp->setValueNotifyingHost (rp->convertTo0to1 ((float) c.getProperty ("value")));
    }
    undo.clearUndoHistory();
}

juce::String ERProcessor::loadIR (const juce::File& f)
{
    lastIRFile = f;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
    if (rd == nullptr) return "Unsupported file";
    const double fsr = rd->sampleRate > 0 ? rd->sampleRate : 48000.0;
    const int len = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (fsr * 6.0));
    if (len < 64) return "File too short";
    juce::AudioBuffer<float> b ((int) std::max (1u, std::min (2u, rd->numChannels)), len);
    rd->read (&b, 0, len, 0, true, b.getNumChannels() > 1);
    // to 48 kHz stereo
    const double ratio = fsr / er::kSR; const int outLen = (int) std::floor ((len - 2) / ratio);
    std::vector<float> L ((size_t) outLen), R ((size_t) outLen);
    for (int c = 0; c < 2; ++c)
    {
        const float* src = b.getReadPointer (std::min (c, b.getNumChannels() - 1));
        auto& dst = c == 0 ? L : R;
        if (std::abs (ratio - 1.0) < 1e-9) { std::copy (src, src + outLen, dst.begin()); continue; }
        juce::LagrangeInterpolator li; li.process (ratio, src, dst.data(), outLen);
    }
    // keep the first 1.5 s (enough for the ER and the noise-floor estimate; small in the saved session)
    const size_t keep = std::min (L.size(), (size_t) (er::kSR * 1.5));
    L.resize (keep); R.resize (keep);
    irRawL = std::move (L); irRawR = std::move (R);
    irName = f.getFileName();
    uiState.setProperty ("irName", irName, nullptr);
    reanalyse();
    return {};
}

void ERProcessor::clearIR()
{
    setIRList ({}, -1);
    joinWorker();
    irRawL.clear(); irRawR.clear(); irName = {};
    uiState.setProperty ("irName", "", nullptr);
    { std::lock_guard<std::mutex> l (tMutex); tgt.reset(); }
    convReady = false;
    irTaps[1 - irTapIdx.load()] = er::IrSet(); irTaps[1 - irTapIdx.load()].taps.n = 0; irTapIdx = 1 - irTapIdx.load(); ++irTapsVersion;
    ++targetVersion;
}

static std::mutex pendMutex; static std::shared_ptr<er::Target> pendTarget; static void* pendOwner = nullptr;

void ERProcessor::reanalyse()
{
    if (irRawL.empty()) return;
    joinWorker();
    lastIrOpts = { value ("irWin"), value ("irAuto"), value ("irThr"), value ("irWet") };
    auto L = irRawL, R = irRawR;
    const bool wetOnly = value ("irWet") > 0.5f, autoW = value ("irAuto") > 0.5f;
    const double win = value ("irWin"), thr = value ("irThr"); const int seed = (int) value ("vari");
    analysing = 1;
    worker = std::thread ([this, L = std::move (L), R = std::move (R), wetOnly, autoW, win, thr, seed]() mutable
    {
        auto T = std::make_shared<er::Target>();
        er::analyseTarget (*T, std::move (L), std::move (R), wetOnly, win, autoW, thr);
        if (T->valid && ! cancel)
        {
            T->fit = er::fitPattern (T->F, T->Wc, T->floorDb, seed, [this] { return cancel.load(); }, &T->fitD);
            T->fitted = ! cancel;
            er::applyFit (*T);
        }
        if (! cancel) { std::lock_guard<std::mutex> l (pendMutex); pendTarget = T; pendOwner = this; }
        analysing = 0;
    });
}

void ERProcessor::installTarget (std::shared_ptr<er::Target> t)
{
    requestTransition (false, true);
    { std::lock_guard<std::mutex> l (tMutex); tgt = t; }
    if (t && t->valid)
    {
        { double e = 0; for (size_t i = 0; i < t->erL.size(); ++i) e += 0.5 * ((double) t->erL[i] * t->erL[i] + (double) t->erR[i] * t->erR[i]);
          convE = e > 1e-10 ? (float) (10 * std::log10 (e)) : -100.0f; }
        const int nx = 1 - irTapIdx.load(); irTaps[nx] = t->ir; irTapIdx = nx; ++irTapsVersion;
        juce::AudioBuffer<float> b (2, (int) t->erL.size());
        b.copyFrom (0, 0, t->erL.data(), (int) t->erL.size()); b.copyFrom (1, 0, t->erR.data(), (int) t->erR.size());
        conv.loadImpulseResponse (std::move (b), er::kSR, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
        convReady = true;
        // the IR's own darkening goes to the control (the taps keep their base tone): only while IR is the source
        if ((int) value ("src") == 2) setParam ("darken", t->ir.darken);
    }
    ++targetVersion;
}

void ERProcessor::startFit()
{
    auto t = target(); if (! t || ! t->fitted) return;
    requestTransition (false);
    undo.beginNewTransaction();
    const auto& f = t->fit;
    setParam ("first", (float) f.p.first); setParam ("length", (float) f.p.length); setParam ("taps", (float) f.p.taps);
    setParam ("growth", (float) f.p.growth); setParam ("energy", (float) f.p.energy); setParam ("decay", (float) f.p.decay);
    setParam ("damp", (float) f.p.damp); setParam ("width", (float) (f.width * 100)); setParam ("predelay", (float) f.predelay);
    setParam ("size", 100); setParam ("diffusion", 0); setParam ("level", 0);
    setParam ("src", 1);
    currentPreset = -1; uiState.setProperty ("preset", -1, nullptr);
}

void ERProcessor::roomToPattern (bool keepEarly)
{
    if (converting.load()) return;
    if (r2pWorker.joinable()) r2pWorker.join();
    er::TapSet raw; std::vector<er::Img> sc; sc.reserve (1400); er::roomTaps (roomParams(), raw, sc);
    const int seed = (int) value ("vari");
    converting = keepEarly ? 2 : 1;
    r2pWorker = std::thread ([this, raw, seed, keepEarly]
    {
        er::Dist d; double Wc = 80; er::FitP f = er::fitToTaps (raw, seed, [] { return false; }, &d, &Wc);
        float early = 0;
        if (keepEarly)          // the room's first 20 / 30 / 40 ms: keep the length that matches best
            for (double e : { 20.0, 30.0, 40.0 })
            {
                er::Dist de; const auto fe = er::fitToTaps (raw, seed, [] { return false; }, &de, &Wc, e);
                if (early == 0 || de.score > d.score) { d = de; f = fe; early = (float) e; }
            }
        { std::lock_guard<std::mutex> l (r2pMutex); r2pFit = f; r2pResScore = d.score; r2pResKind = keepEarly ? 1 : 0; r2pEarly = early; r2pReady = true; }
    });
}

void ERProcessor::irToRoom()
{
    auto T = target(); if (! T || ! T->valid || converting.load()) return;
    if (r2pWorker.joinable()) r2pWorker.join();
    converting = 3;
    r2pWorker = std::thread ([this, T]
    {
        er::Dist d; const auto R = er::fitRoom (T->F, T->Wc, T->floorDb, [] { return false; }, &d);
        { std::lock_guard<std::mutex> l (r2pMutex); r2pRoom = R; r2pResScore = d.score; r2pResKind = 2; r2pReady = true; }
    });
}

void ERProcessor::timerCallback()
{
    {   // switching to IR with Darkening still at 0: put the IR's own darkening there
        const int sNow = (int) value ("src");
        if (sNow == 2 && lastSrcSeen != 2 && value ("darken") < 0.001f)
            if (auto T = target(); T && T->valid && T->ir.darken > 0) setParam ("darken", T->ir.darken);
        lastSrcSeen = sNow;
    }
    {   // ROOM -> PATTERN finished: write the PATTERN parameters (one undo step) and switch
        bool ready = false; er::FitP f; er::RoomP R; int sc = 0, kind = 0; float early = 0;
        { std::lock_guard<std::mutex> l (r2pMutex); if (r2pReady) { ready = true; f = r2pFit; R = r2pRoom; sc = r2pResScore; kind = r2pResKind; early = r2pEarly; r2pReady = false; } }
        if (ready && kind == 2)
        {
            if (r2pWorker.joinable()) r2pWorker.join();
            requestTransition (false);
            apvts.copyState();                       // flushes earlier changes into their own undo step first
            undo.beginNewTransaction();
            setParam ("roomW", (float) R.W); setParam ("roomD", (float) R.D); setParam ("roomH", (float) R.H);
            setParam ("wall", (float) R.wall); setParam ("floor", (float) R.floor); setParam ("order", (float) R.order);
            setParam ("srcX", (float) R.sx); setParam ("srcY", (float) R.sy); setParam ("lisX", (float) R.lx); setParam ("lisY", (float) R.ly);
            setParam ("src", 0);
            currentPreset = -1; uiState.setProperty ("preset", -1, nullptr); uiState.setProperty ("unit", -1, nullptr);
            apvts.copyState();                       // and these into this one
            r2pScore = sc; r2pKind = 2; converting = 0; ++r2pDone;
            ready = false;
        }
        if (ready)
        {
            if (r2pWorker.joinable()) r2pWorker.join();
            requestTransition (false);
            apvts.copyState();                       // flushes earlier changes into their own undo step first
            undo.beginNewTransaction();
            setParam ("roomEarly", kind == 1 ? early : 0.0f);
            setParam ("first", (float) f.p.first); setParam ("length", (float) f.p.length); setParam ("taps", (float) f.p.taps);
            setParam ("growth", (float) f.p.growth); setParam ("energy", (float) f.p.energy); setParam ("decay", (float) f.p.decay);
            setParam ("damp", (float) f.p.damp); setParam ("vari", (float) f.p.seed);
            setParam ("src", 1);
            currentPreset = -1; uiState.setProperty ("preset", -1, nullptr); uiState.setProperty ("unit", -1, nullptr);
            apvts.copyState();
            r2pScore = sc; r2pKind = kind; converting = 0; ++r2pDone;
        }
    }
    std::shared_ptr<er::Target> got;
    { std::lock_guard<std::mutex> l (pendMutex); if (pendOwner == this && pendTarget) { got = pendTarget; pendTarget.reset(); pendOwner = nullptr; } }
    if (got) { if (worker.joinable()) worker.join(); installTarget (got); }
    if (! irRawL.empty() && analysing.load() == 0)
    {
        const std::array<float, 4> o { value ("irWin"), value ("irAuto"), value ("irThr"), value ("irWet") };
        if (o != lastIrOpts) reanalyse();
    }
}

// ---------------------------------------------------------------------------
void ERProcessor::renderPreview (Preview& out, double lengthMs)
{
    auto T = target();
    const int src = (int) value ("src");
    const bool convM = src == 2 && (int) value ("irMode") == 1;
    out.taps.n = 0; out.conv = convM; out.src = src; out.lengthMs = lengthMs;
    if (! convM) sourceTaps (out.taps, T.get());
    auto s = settings(); s.tail = false; s.levelDb += autoComp.load();
    er::renderPreview (convM ? nullptr : &out.taps, convM && T ? &T->erL : nullptr, convM && T ? &T->erR : nullptr, value ("predelay"), s, lengthMs, out.L, out.R);
    {   // the ER's own features (for the "what you hear now" notes)
        double tEnd = 0; for (int i = 0; i < out.taps.n; ++i) tEnd = std::max (tEnd, (double) std::max (out.taps.t[(size_t) i].tL, out.taps.t[(size_t) i].tR));
        if (convM && T) tEnd = value ("predelay") + T->Wc;
        out.selfWc = juce::jlimit (20.0, 300.0, tEnd + 5);
        er::Sig S; S.L = out.L; S.R = out.R;
        const size_t need = (size_t) ((out.selfWc + 20) * er::kK);
        if (S.L.size() < need) { S.L.resize (need, 0.0f); S.R.resize (need, 0.0f); }
        S.L[0] += 1.0f; S.R[0] += 1.0f; S.prep();
        out.self = er::features (S, 0, out.selfWc, -60, true);
    }
    ++out.serial;
    out.hasFeat = false;
    if (T && T->valid)
    {
        // the match leaves out Auto Level: it is a listening convenience, the comparison is at the source's own level
        er::Sig S; S.L = out.L; S.R = out.R;
        const float unComp = (float) er::db2g (-autoComp.load());
        for (auto& v : S.L) v *= unComp; for (auto& v : S.R) v *= unComp;
        const size_t need = (size_t) ((T->Wc + 20) * er::kK);
        if (S.L.size() < need) { S.L.resize (need, 0.0f); S.R.resize (need, 0.0f); }
        S.L[0] += 1.0f; S.R[0] += 1.0f; S.prep();
        out.feat = er::features (S, 0, T->Wc, T->floorDb, true);
        out.d = er::dist (T->F, out.feat); out.hasFeat = true;
    }
}

// ---------------------------------------------------------------------------
//  IR export: an impulse through the same engine, offline, at any sample rate
// ---------------------------------------------------------------------------
void ERProcessor::renderIR (const ExportOpts& o, juce::AudioBuffer<float>& out, double& gainDb)
{
    const double fs = o.sr;
    auto T = target();
    const int src = (int) value ("src");
    const bool convM = src == 2 && (int) value ("irMode") == 1;
    auto s = settings(); s.tail = s.tail && o.tail; s.convWidth = convM; s.levelDb += autoComp.load();
    const double pre = value ("predelay");

    auto eng = std::make_unique<er::TapEngine>(); eng->prepare (fs); eng->setWander (s.wander);
    double tEnd = pre;
    if (! convM)
    {
        er::TapSet sh; sourceTaps (sh, T.get());
        eng->setTaps (sh, true);
        for (int i = 0; i < sh.n; ++i) tEnd = std::max (tEnd, (double) std::max (sh.t[(size_t) i].tL, sh.t[(size_t) i].tR));
    }
    // conv mode: the ER window resampled to fs (an impulse in = the IR itself)
    std::vector<float> cL, cR;
    if (convM && T && T->valid)
    {
        const double ratio = er::kSR / fs; const size_t n = (size_t) std::floor ((double) (T->erL.size() - 1) / ratio);
        cL.resize (n); cR.resize (n);
        for (size_t i = 0; i < n; ++i)
        {
            const double x = (double) i * ratio; const size_t a = (size_t) x; const float f = (float) (x - (double) a);
            cL[i] = T->erL[a] + f * (T->erL[a + 1] - T->erL[a]); cR[i] = T->erR[a] + f * (T->erR[a + 1] - T->erR[a]);
        }
        tEnd = pre + 1000.0 * (double) n / fs;
    }
    er::Post post2; post2.prepare (fs); post2.set (s); post2.reset();
    auto tl = std::make_unique<er::TailFDN>(); tl->prepare (fs); tl->setup (s.tailRT, s.sizeScale);
    const double lenS = std::min (15.0, tEnd / 1000.0 + 0.15 + (s.tail ? s.tailRT * 1.25 : 0.0));
    const int N = (int) (lenS * fs);
    out.setSize (2, N); out.clear();
    const int B = 512; std::vector<float> in ((size_t) B), wL ((size_t) B), wR ((size_t) B), tL ((size_t) B), tR ((size_t) B);
    const size_t off = (size_t) std::lround (pre * fs / 1000.0);
    const float tg = (float) er::db2g (s.tailDb);
    for (int p0 = 0; p0 < N; p0 += B)
    {
        const int n = std::min (B, N - p0);
        std::fill (in.begin(), in.end(), 0.0f); if (p0 == 0) in[0] = 1.0f;
        std::fill (wL.begin(), wL.end(), 0.0f); std::fill (wR.begin(), wR.end(), 0.0f);
        eng->process (in.data(), wL.data(), wR.data(), n);
        for (int i = 0; i < n; ++i)
        {
            const long k = (long) (p0 + i) - (long) off;
            if (k >= 0 && (size_t) k < cL.size()) { wL[(size_t) i] += cL[(size_t) k]; wR[(size_t) i] += cR[(size_t) k]; }
        }
        post2.process (wL.data(), wR.data(), n);
        if (s.tail)
        {
            std::fill (tL.begin(), tL.end(), 0.0f); std::fill (tR.begin(), tR.end(), 0.0f);
            tl->process (wL.data(), wR.data(), tL.data(), tR.data(), n, tg);
            for (int i = 0; i < n; ++i) { wL[(size_t) i] += tL[(size_t) i]; wR[(size_t) i] += tR[(size_t) i]; }
        }
        out.copyFrom (0, p0, wL.data(), n); out.copyFrom (1, p0, wR.data(), n);
    }
    if (o.direct) { out.addSample (0, 0, 1.0f); out.addSample (1, 0, 1.0f); }
    // trim below -100 dB, 10 ms fade out
    int last = 0;
    for (int c = 0; c < 2; ++c) { auto* d = out.getReadPointer (c); for (int i = N - 1; i > last; --i) if (std::abs (d[i]) > 1e-5f) { last = i; break; } }
    const int len = std::min (N, last + (int) (0.01 * fs) + 1), fade = std::min (len, (int) (0.01 * fs));
    out.setSize (2, std::max (1, len), true);
    for (int c = 0; c < 2; ++c) out.applyGainRamp (c, len - fade, fade, 1.0f, 0.0f);
    // fixed-point files: keep 0.3 dB of headroom instead of clipping
    gainDb = 0;
    const float pk = out.getMagnitude (0, out.getNumSamples());
    if (o.normalize && pk > 1e-9f) { const float g = 0.891f / pk; out.applyGain (g); gainDb = 20 * std::log10 (g); }      // peak -1 dBFS
    else if (o.bits < 32 && pk > 0.966f) { const float g = 0.966f / pk; out.applyGain (g); gainDb = 20 * std::log10 (g); }
}

juce::String ERProcessor::exportIR (const juce::File& f, const ExportOpts& o, bool& ok)
{
    ok = false;
    juce::AudioBuffer<float> b; double gainDb = 0;
    renderIR (o, b, gainDb);
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    if (os == nullptr) return "Cannot write " + f.getFullPathName();
    juce::WavAudioFormat wav;
    auto opts = juce::AudioFormatWriterOptions().withSampleRate (o.sr).withNumChannels (2).withBitsPerSample (o.bits)
                    .withSampleFormat (o.bits == 32 ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint : juce::AudioFormatWriterOptions::SampleFormat::integral);
    auto w = wav.createWriterFor (os, opts);
    if (w == nullptr) return "WAV writer failed";
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    w.reset();
    ok = true;
    const float pk = b.getMagnitude (0, b.getNumSamples());
    juce::String r = f.getFileName() + "  |  " + juce::String (b.getNumSamples() / o.sr, 2) + " s, " + juce::String (o.sr / 1000.0, 1) + " kHz, "
                     + (o.bits == 32 ? "32-bit float" : juce::String (o.bits) + "-bit") + ", peak " + juce::String (20 * std::log10 (pk + 1e-9f), 1) + " dBFS";
    if (o.normalize) r << "  (normalised " << (gainDb > 0 ? "+" : "") << juce::String (gainDb, 1) << " dB)";
    else if (gainDb < -0.01) r << "  (scaled " << juce::String (gainDb, 1) << " dB to avoid clipping)";
    return r;
}

// ---------------------------------------------------------------------------
void ERProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    uiState.setProperty ("autoComp", autoComp.load(), nullptr);
    auto st = earSnap.isValid() ? earSnap.createCopy() : apvts.copyState();     // during ear training: the settings from before it
    st.removeChild (st.getChildWithName ("ui"), nullptr);
    st.appendChild (uiState.createCopy(), nullptr);
    if (! irRawL.empty())
    {
        juce::ValueTree ir ("IR");
        ir.setProperty ("name", irName, nullptr);
        juce::MemoryBlock mL (irRawL.data(), irRawL.size() * sizeof (float)), mR (irRawR.data(), irRawR.size() * sizeof (float));
        ir.setProperty ("L", mL.toBase64Encoding(), nullptr); ir.setProperty ("R", mR.toBase64Encoding(), nullptr);
        st.removeChild (st.getChildWithName ("IR"), nullptr);
        st.appendChild (ir, nullptr);
    }
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void ERProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr) return;
    auto st = juce::ValueTree::fromXml (*xml); if (! st.isValid()) return;
    if (auto u = st.getChildWithName ("ui"); u.isValid()) uiState.copyPropertiesFrom (u, nullptr);
    auto ir = st.getChildWithName ("IR");
    st.removeChild (st.getChildWithName ("ui"), nullptr); st.removeChild (ir, nullptr);
    apvts.replaceState (st);
    currentPreset = (int) uiState.getProperty ("preset", -1);
    autoComp = (float) uiState.getProperty ("autoComp", 0.0f);
    irList.clear();
    { juce::StringArray sa; sa.addLines (uiState.getProperty ("irList", "").toString()); for (auto& p : sa) if (p.isNotEmpty()) irList.add (juce::File (p)); }
    irListIndex = (int) uiState.getProperty ("irIndex", -1);
    if (ir.isValid())
    {
        juce::MemoryBlock mL, mR;
        if (mL.fromBase64Encoding (ir["L"].toString()) && mR.fromBase64Encoding (ir["R"].toString()) && mL.getSize() == mR.getSize() && mL.getSize() >= 256)
        {
            const size_t n = mL.getSize() / sizeof (float);
            irRawL.assign ((const float*) mL.getData(), (const float*) mL.getData() + n);
            irRawR.assign ((const float*) mR.getData(), (const float*) mR.getData() + n);
            irName = ir["name"].toString();
            reanalyse();
        }
    }
}

juce::AudioProcessorEditor* ERProcessor::createEditor() { return new EditorShell (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ERProcessor(); }
