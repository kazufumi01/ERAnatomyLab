#include "PluginEditor.h"

namespace
{
struct HelpText { const char* id; const char* t; const char* ja; const char* en; };
const HelpText kHelp[] = {
    { "src", "Source", "ER の作り方。ROOM = 実際の部屋を鏡像法で計算。PATTERN = 9つのパラメーターで描く（ビンテージ機モデルもここ）。IR = 読み込んだ IR の反射を使う。",
      "How the ER is made. ROOM = a real room by the image-source method. PATTERN = drawn with nine parameters (the vintage models too). IR = the reflections of a loaded IR." },
    { "roomW", "Width", "部屋の幅（左右）。広いほど側壁の反射が遅れ、左右の広がりが増します。", "Room width (left-right). Wider = later side reflections and more width." },
    { "roomD", "Depth", "部屋の奥行き（前後）。前後の壁の反射の時間を決めます。", "Room depth (front-back). Sets the timing of the front and back walls." },
    { "roomH", "Height", "天井の高さ。床と天井の反射の時間です。低い天井は初回反射が早く、こもりやすい。", "Ceiling height: the floor and ceiling bounces. A low ceiling gives an early first reflection and a boxy sound." },
    { "order", "Order", "何回まで壁に当たった反射を計算するか（1〜5）。上げるほど反射が増え、ERが密になります。", "How many wall bounces are traced (1-5). Higher = more reflections and a denser ER." },
    { "wall", "Walls", "壁と天井の材質。吸音が大きいほど反射が小さく、高域が早く減ります。", "Wall and ceiling material. More absorption = quieter reflections and faster treble loss." },
    { "floor", "Floor", "床の材質。客席や絨毯は床の反射を吸います（ホールで重要）。", "Floor material. Seats or carpet absorb the floor bounce (important in halls)." },
    { "first", "First", "直接音から最初の反射までの空白（ITDG）。部屋の大きさと壁までの距離の手がかり。1 ms 前後は反射でなくコムフィルターの音色になります。",
      "The gap from the direct sound to the first reflection (ITDG): the cue for room size and distance. Around 1 ms it becomes comb-filter colour instead of a reflection." },
    { "length", "Length", "ER が終わる時刻（直接音から）。反射が分布する時間幅。", "When the ER ends (from the direct sound): the spread of the reflections in time." },
    { "taps", "Reflections", "反射の本数。少ないと一つずつ聞こえて金属的、多いとなめらか。", "Number of reflections. Few = audible and metallic, many = smooth." },
    { "growth", "Growth", "時間とともに反射が密になる度合い。0 = 均等、2 = 実際の部屋に近い（後半に集まる）。", "How the reflections crowd towards the end. 0 = even, 2 = like a real room." },
    { "energy", "Energy", "ER 全体のエネルギー（直接音比）。PATTERN の基本の量です。", "Total ER energy relative to the direct sound: PATTERN's basic amount." },
    { "decay", "Envelope", "ER 内の音量変化。マイナス = 減衰（自然な部屋）、0 = 平ら（ノンリニア・ゲート）、プラス = ビルドアップ（リバース型）。",
      "Level change across the ER. Negative = decay (a natural room), 0 = flat (non-linear, gated), positive = build-up (reverse)." },
    { "damp", "Damping", "ER の終わりでの高域カットオフ。後ろの反射ほど高域が削られます。低いほど柔らかい部屋。", "Treble cut-off at the end of the ER; later reflections lose more treble. Lower = softer room." },
    { "vari", "Variation", "反射の並び（乱数の種）。同じ設定のまま別の並びを試せます。", "The reflection layout (random seed). Try another layout with the same settings." },
    { "irWin", "IR Window", "IR から ER として切り出す長さの上限。Auto のときは混合時間（反射がノイズ状に密になる時刻）で打ち切ります。",
      "Longest ER taken from the IR. With Auto it stops at the mixing time (where the reflections become noise-like)." },
    { "irThr", "Threshold", "反射として拾うレベルの下限（直接音比）。下げるほど小さな反射まで拾います。", "Lowest level picked as a reflection (relative to the direct sound). Lower = more small reflections." },
    { "irMode", "IR Mode", "Taps = 拾った反射をタップで鳴らす（反射ごとの明るさも IR から測る。Size・Width・Diffusion などで編集可）。Conv = ER 部分をそのまま畳み込む答え合わせ用（Size・Darkening は効きません）。Hybrid = 拾った反射の位置はそのままに、Split の前後で量を別々に IR に合わせ、Split 以降は隙間を補いの反射で埋める（前半の量が正確、後半はなめらか）。",
      "Taps = plays the picked reflections (the brightness of each is measured from the IR; editable with Size, Width, Diffusion...). Conv = convolves the ER as it is, for reference (Size and Darkening have no effect). Hybrid = the picked reflections stay where they are; the parts before and after Split are each set to the IR's level, and after Split the gaps get fill reflections (accurate early level, smoother later part)." },
    { "irSplit", "Hybrid Split", "Hybrid で前半と後半を分ける時刻（直接音から）。Split までは拾った反射だけ、そのあとは補いの反射を足して 4 ms ごとに IR の量に合わせます。目安は混合時間の半分くらい（20〜40 ms）。",
      "In Hybrid, the time that divides the early and later parts (from the direct sound). Up to Split only the picked reflections; after it fill reflections are added and every 4 ms is set to the IR's level. About half the mixing time (20-40 ms)." },
    { "irFill", "Hybrid Fill", "Hybrid で Split 以降に足す補いの反射の量。0% = 拾った反射だけ（Taps に近い）、100% = 拾った本数の 2 倍まで足す（なめらか・密）。詰まって聞こえるときは下げます。",
      "In Hybrid, how many fill reflections are added after Split. 0% = the picked reflections only (close to Taps), 100% = up to twice as many again (smooth, dense). Lower it if the later part sounds crowded." },
    { "roomEarly", "ROOM Early", "PATTERN の最初の何 ms を ROOM の反射にするか（ROOM の設定がそのまま使われる）。0 = Off（PATTERN だけ）。「ROOM → PATTERN（前半 ROOM）」は 20〜40 ms のうち一致度が最も高い長さに設定します。部屋らしい最初の数本と、PATTERN の後半を組み合わせられます。",
      "How many ms at the start of the PATTERN are ROOM's reflections (as set in ROOM). 0 = Off (PATTERN only). \"ROOM -> PATTERN (early ROOM)\" sets whichever of 20-40 ms matches best. Combines the room's first few reflections with the PATTERN's later part." },
    { "darken", "Darkening", "後ろの反射ほど高域を削る量（100 ms あたり何オクターブ下げるか）。どのソースにも効きます（Conv 以外）。実際の部屋で後ろの反射が暗くなる（壁の吸収・空気吸収）変化を足します。0 = オフ。IR がソースのときは、読み込んだ IR から推定した値が入ります（その値で IR どおりの音）。",
      "How much treble the later reflections lose (octaves of cut-off per 100 ms). Works on every source but Conv. Adds the way later reflections grow darker in real rooms (wall and air absorption). 0 = off. With an IR as the source, the IR's own darkening is estimated on loading and set here (the sound does not change at that value)." },
    { "irAuto", "Window", "Fixed = IR Window の長さで固定。Auto = 混合時間で自動的に打ち切り。", "Fixed = use the IR Window length. Auto = stop at the mixing time." },
    { "irWet", "IR Type", "Direct = 直接音を含む部屋の IR。Wet only = リバーブ機の戻りなど直接音がない IR（ファイル先頭を 0 ms とし、最大ピーク +6 dB を仮の直接音にします）。",
      "Direct = a room IR with its direct sound. Wet only = no direct sound, e.g. a reverb return (time 0 = file start; the strongest peak + 6 dB stands in for the direct sound)." },
    { "predelay", "Predelay", "ER 全体を後ろへ平行移動。直接音との間が空き、輪郭が前に出ます。", "Moves the whole ER later. Opens a gap after the direct sound so the attack stays clear." },
    { "size", "Size", "すべての反射の時間を伸縮（%）。どのソースにも効く「部屋の大きさ」のつまみ。", "Stretches all reflection times (%). The 'room size' control for every source." },
    { "width", "Width", "反射の左右の広がり（M/S）。0% = モノ、150% = 最大。広げすぎるとモノで打ち消し合います。", "Stereo width of the reflections (M/S). 0% = mono, 150% = maximum. Too wide can cancel in mono." },
    { "diffusion", "Diffusion", "反射をオールパスでにじませる量。0% = 一つずつの反射、100% = 密な響き（プレート的）。", "Smears the reflections with allpasses. 0% = discrete reflections, 100% = dense (plate-like)." },
    { "lowcut", "Low Cut", "ER の低域カット。低域の濁りを取り、直接音の芯を残します。傾きは FILTER の LC Slope で選びます。", "Low cut on the ER. Removes low-end mud and keeps the direct sound's body. Pick the slope with LC Slope in FILTER." },
    { "highcut", "High Cut", "ER の高域カット。距離感と柔らかさ。傾きは FILTER の HC Slope で選びます。", "High cut on the ER: distance and softness. Pick the slope with HC Slope in FILTER." },
    { "lcSlope", "Low Cut Slope", "ローカットの傾き。6 dB/oct はゆるやか、12〜24 は一般的、36〜48 は低域をはっきり切る。Butterworth 特性。",
      "Low-cut slope. 6 dB/oct is gentle, 12-24 typical, 36-48 cuts the lows off sharply. Butterworth response." },
    { "hcSlope", "High Cut Slope", "ハイカットの傾き。6 dB/oct はゆるやかで自然な空気吸収、12〜24 は一般的なフィルター、36〜48 は帯域をはっきり切る（ビンテージ機の帯域制限のような切れ方）。Butterworth 特性。",
      "Low-pass slope. 6 dB/oct is gentle, like air absorption; 12-24 is a typical filter; 36-48 cuts the band off sharply (like the band limit of a vintage unit). Butterworth response." },
    { "level", "ER Level", "ER 全体の音量の調整（どのソースにも効くトリム）。", "Overall ER level trim (works for every source)." },
    { "bw", "Bandwidth", "昔のデジタル機の帯域（低いサンプリング周波数）。20 kHz = オフ。8〜10 kHz で70年代、15 kHz で80年代の高級機の手触り。",
      "The bandwidth of old digital units (low sample rates). 20 kHz = off. 8-10 kHz for the 70s, 15 kHz for an 80s flagship." },
    { "bits", "Bits", "量子化のビット数。24 = オフ。12〜16 bit で初期デジタルのざらつき。", "Quantisation bits. 24 = off. 12-16 bits for early digital grain." },
    { "wander", "Wander", "反射の時間をゆっくり揺らす量。にじみと「コーラス」感（ビンテージ機のランダム変調）。", "Slow random movement of the reflection times: smear and chorus (the random modulation of vintage units)." },
    { "mix", "Mix", "50% = 直接音 1：ER は設定どおりの比（部屋の中で聴く状態）。100% = ER だけ（センドリターン用）。0% = ドライ。",
      "50% = direct sound at unity with the ER at its set ratio (as heard in the room). 100% = ER only (for a send). 0% = dry." },
    { "out", "Output", "出力レベル。", "Output level." },
    { "autoLvl", "Auto Level", "ROOM・PATTERN・IR を切り替えたとき、切り替える直前と同じ ER の量になるよう自動で補正します（右の数値が補正量）。プリセットやレッスンを読み込むと 0 に戻り、そのプリセット本来の量になります。",
      "When you switch ROOM / PATTERN / IR, the ER is corrected to the level heard just before the switch (the figure shows the correction). Loading a preset or lesson resets it to 0, the preset's own level." },
    { "tail", "Tail Preview", "ER を入力にした簡易テール（8本の FDN）。あとで作るテール用プラグインとの組み合わせを試すためのものです。", "A simple tail (8-line FDN) fed by the ER, to try the combination with the tail plug-in to come." },
    { "tailRT", "Tail Decay", "テールの残響時間（RT60）。", "Tail reverb time (RT60)." },
    { "tailLvl", "Tail Level", "テールの音量。", "Tail level." },
};
const HelpText* helpFor (const juce::String& id) { for (auto& h : kHelp) if (id == h.id) return &h; return nullptr; }

juce::String pct (float v) { return juce::String ((int) std::round (v)) + "%"; }
}

DragValue& MainView::dv (const char* id, const char* caption, std::function<juce::String (float)> fmt)
{
    auto d = std::make_unique<DragValue> (ph, id, caption, std::move (fmt));
    if (auto* h = helpFor (id)) setHelp (*d, h->t, h->ja, h->en);
    addAndMakeVisible (*d);
    auto& ref = *d; vals[id] = std::move (d);
    return ref;
}

MainView::MainView (ERProcessor& p)
    : proc (p), ph (p),
      srcSeg (ph, "src", { "ROOM", "PATTERN", "IR" }), irMode (ph, "irMode", { "Taps", "Conv", "Hybrid" }), irAuto (ph, "irAuto", { "Fixed", "Auto" }),
      irWet (ph, "irWet", { "Direct", "Wet only" }), tailSeg (ph, "tail", { "Off", "On" }), autoSeg (ph, "autoLvl", { "Off", "On" }),
      wallBox (ph, "wall"), floorBox (ph, "floor"), slopeBox (ph, "hcSlope"), lcSlopeBox (ph, "lcSlope"),
      echo (ph), roomView (ph), info (ph), lesson (ph), help (ph), ear (ph), earMask (ph), panel (ph), fgraph (ph), now (ph)
{
    applySkin ((int) proc.uiState.getProperty ("skin", (int) ZoomPrefs::get ("erlab.skin", 0)));
    setLookAndFeel (&lnf);
    zoom.setSkin = [this] (int i) { applySkin (i); };
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &srcPresetBox, &colorPresetBox, &irPrev, &irNext, &cmpBtn, &prevP, &nextP, &loadBtn, &exportBtn, &slopeBox, &lcSlopeBox, &panel, &fgraph, &now, &panelBtn, &langBtn, &undoBtn, &redoBtn, &zoom, &srcSeg,
                                                             &echo, &roomView, &info, &lesson, &help, &irMode, &irAuto, &irWet, &tailSeg, &autoSeg, &wallBox, &floorBox })
        addAndMakeVisible (c);
    for (auto* s : { &srcSeg, &irMode, &irAuto, &irWet, &tailSeg, &autoSeg }) if (auto* h = helpFor (s->paramID)) setHelp (*s, h->t, h->ja, h->en);
    for (auto* c : { &wallBox, &floorBox, &slopeBox, &lcSlopeBox }) if (auto* h = helpFor (c->paramID)) setHelp (*c, h->t, h->ja, h->en);

    // presets
    {
        fillPresetBox();
        presetBox.setTextWhenNothingSelected ("Preset");
        presetBox.onChange = [this]
        {
            const int id = presetBox.getSelectedId();
            if (id >= 5000) { const auto U = proc.userPresets(); if (id - 5000 < U.size()) proc.loadUserPreset (U[id - 5000]); }
            else if (id >= 4000) showPresetMenuExtras (id);
            else if (id > 0 && id - 1 != proc.currentPreset) { proc.applyPreset (id - 1); proc.currentUserPreset = {}; }
        };
        auto stepP = [this] (int d) { const int n = (int) presets().size(); proc.applyPreset (((proc.currentPreset < 0 ? 0 : proc.currentPreset + d) % n + n) % n); };
        prevP.setButtonText (juce::String::fromUTF8 ("\xe2\x97\x80")); nextP.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xb6"));
        prevP.onClick = [stepP] { stepP (-1); }; nextP.onClick = [stepP] { stepP (1); };
        setHelp (presetBox, "Preset", "実際の空間（ROOM）と、ビンテージ・デジタル機の ER を参考にしたモデル（PATTERN + COLOR）。モデル名は時代と用途で表しています。",
                 "Real spaces (ROOM) and models after the ER of vintage digital units (PATTERN + COLOR). Models are named by era and use.");
    }
    loadBtn.onClick = [this] { showLoadMenu(); };
    irPrev.setButtonText (juce::String::fromUTF8 ("\xe2\x97\x80")); irNext.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xb6"));
    auto stepIR = [this] (int d) { const auto e = proc.stepIR (d); if (e.isNotEmpty()) flash ("IR", e); else { proc.undo.beginNewTransaction(); proc.setParam ("src", 2); } };
    irPrev.onClick = [stepIR] { stepIR (-1); }; irNext.onClick = [stepIR] { stepIR (1); };
    setHelp (irPrev, "Previous IR", "読み込んだリスト（複数のファイル、またはフォルダー）の前の IR。", "The previous IR of the loaded list (several files or a folder).");
    setHelp (irNext, "Next IR", "読み込んだリスト（複数のファイル、またはフォルダー）の次の IR。", "The next IR of the loaded list (several files or a folder).");
    cmpBtn.getProperties().set ("fontPx", 11.0);
    cmpBtn.onClick = [this] { proc.uiState.setProperty ("cmpOn", ! cmpOn(), nullptr); };
    setHelp (cmpBtn, "Compare", "読み込んだ IR との比較の ON/OFF。OFF にすると、ターゲットの重ね表示と一致度・ずれの表示を止めます（IR はソースとしては使えます）。クリアは IR そのものを外します。",
             "Comparison with the loaded IR on / off. Off hides the target overlay, the match score and the distances (the IR still works as a source). Clear removes the IR itself.");
    srcPresetBox.setTextWhenNothingSelected ("Source preset");
    srcPresetBox.onChange = [this] { if (const int id = srcPresetBox.getSelectedId(); id > 0) proc.applySourcePreset (id - 1); };
    setHelp (srcPresetBox, "Source preset", "SOURCE の枠のパラメーターだけを読み込みます（VOICE・COLOR・OUTPUT はそのまま）。ROOM は実際の部屋、PATTERN はクラシック機の ER の形。",
             "Loads only the SOURCE parameters (VOICE, COLOR and OUTPUT stay). ROOM: real rooms; PATTERN: the ER shapes of the classic units.");
    for (int i = 0; i < (int) colorPresets().size(); ++i) colorPresetBox.addItem (colorPresets()[(size_t) i].name, i + 1);
    colorPresetBox.setTextWhenNothingSelected ("Era preset");
    colorPresetBox.onChange = [this] { if (const int id = colorPresetBox.getSelectedId(); id > 0) proc.applyColorPreset (id - 1); };
    setHelp (colorPresetBox, "Color preset", "デジタル機の時代ごとの帯域・ビット・揺らぎ。枠の色は今の値の「古さ」：青＝現代、緑＝80年代の高級機、黄〜橙＝80年代、赤茶＝70年代・ローファイ。",
             "Band, bits and wander of each digital era. The frame colour shows how old the current values are: blue = modern, teal = 80s flagship, amber = 80s, red-brown = 70s / lo-fi.");
    exportBtn.onClick = [this] { showExportMenu(); };
    slopeBox.setItems ({ "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" });
    lcSlopeBox.setItems ({ "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" });
    panelBtn.setClickingTogglesState (false); panelBtn.getProperties().set ("fontPx", 11.0);
    panelBtn.onClick = [this] { proc.uiState.setProperty ("panelOn", ! (bool) proc.uiState.getProperty ("panelOn", true), nullptr); resized(); };
    setHelp (panelBtn, "Faceplate", "実機パネルの表示を切り替えます。", "Show or hide the hardware faceplate.");
    setHelp (now, "What you hear now", "いま鳴っている ER の特徴と、直前に動かしたパラメーターで音がどう変わったかを言葉で説明します（グラフの値から自動で書いています）。",
             "Describes the ER you hear now and what the last change did to the sound, in words (written automatically from the graphs).");
    setHelp (exportBtn, "Export IR", "いまの ER を IR（WAV）として書き出します。直接音の有無、Tail Preview を含めるか、サンプルレート、ビット深度を選べます。コンボリューションリバーブや他の DAW でそのまま使えます。",
             "Exports the current ER as an IR (WAV): with or without the direct sound, with or without the Tail Preview, at the sample rate and bit depth you choose. Use it in any convolution reverb.");
    info.loadBtn.onClick = [this] { showLoadMenu(); };
    langBtn.onClick = [this] { proc.uiState.setProperty ("lang", ph.ja() ? "en" : "ja", nullptr); };
    undoBtn.setButtonText (juce::String::fromUTF8 ("\xe2\x86\xb6")); redoBtn.setButtonText (juce::String::fromUTF8 ("\xe2\x86\xb7"));
    undoBtn.onClick = [this] { proc.undo.undo(); }; redoBtn.onClick = [this] { proc.undo.redo(); };
    setHelp (undoBtn, "Undo", "元に戻す", "Undo"); setHelp (redoBtn, "Redo", "やり直す", "Redo");
    setHelp (loadBtn, "Load IR", "IR を読み込みます（WAV / AIFF / FLAC）。読み込むとソースが IR になり、他のソースでもターゲットとして重ねて表示されます。",
             "Load an IR (WAV / AIFF / FLAC). The source switches to IR; in the other sources it stays as the target overlay.");

    auto ms = [] (float v) { return fmtMs (v); };
    auto mm = [] (float v) { return juce::String (v, 1) + " m"; };
    // ROOM
    roomSet = { &dv ("roomW", "Width", mm), &dv ("roomD", "Depth", mm), &dv ("roomH", "Height", mm), &dv ("order", "Order", [] (float v) { return juce::String ((int) v); }), &wallBox, &floorBox };
    { juce::StringArray m; for (auto& x : er::materials()) m.add (juce::String::fromUTF8 (x.en)); wallBox.setItems (m); floorBox.setItems (m); }
    // PATTERN
    patSet = { &dv ("first", "First", ms), &dv ("length", "Length", ms), &dv ("taps", "Reflections", [] (float v) { return juce::String ((int) v); }),
               &dv ("growth", "Growth", [] (float v) { return juce::String (v, 2); }), &dv ("vari", "Variation", [] (float v) { return "#" + juce::String ((int) v); }),
               &dv ("energy", "Energy", [] (float v) { return fmtDb (v); }), &dv ("decay", "Envelope", [] (float v) { return fmtDb (v); }),
               &dv ("damp", "Damping", [] (float v) { return fmtHz (v); }),
               &dv ("roomEarly", "ROOM Early", [] (float v) { return v < 0.5f ? juce::String ("Off") : juce::String ((int) std::round (v)) + " ms"; }) };
    // IR
    irSet = { &dv ("irWin", "IR Window", ms), &dv ("irThr", "Threshold", [] (float v) { return fmtDb (v, 0); }), &irMode, &irAuto, &irWet, &dv ("irSplit", "Split", ms), &dv ("irFill", "Fill", pct) };
    for (auto id : { "irSplit", "irFill" }) vals[id]->dimmed = [this] { return (int) ph.value ("irMode") != 2; };
    roomSet.push_back (&r2pBtn); addAndMakeVisible (r2pBtn); r2pBtn.getProperties().set ("fontPx", 11.5);
    r2pBtn.onClick = [this] { proc.roomToPattern (false); r2pBtn.setButtonText (ph.tr ("変換中…", "Converting...")); };
    roomSet.push_back (&r2pHybBtn); addAndMakeVisible (r2pHybBtn); r2pHybBtn.getProperties().set ("fontPx", 11.5);
    r2pHybBtn.onClick = [this] { proc.roomToPattern (true); r2pHybBtn.setButtonText (ph.tr ("変換中…", "Converting...")); };
    setHelp (r2pHybBtn, "ROOM -> PATTERN (hybrid)", "ROOM → PATTERN と同じ変換に加えて、最初の 20〜40 ms は部屋の反射をそのまま残します（PATTERN の ROOM Early。20 / 30 / 40 ms のうち一致度が最も高い長さ）。PATTERN はその後ろにつながるように合わせます。部屋らしい最初の数本と、PATTERN の編集しやすい後半を組み合わせます。",
             "The same as ROOM -> PATTERN, but the first 20-40 ms keep the room's own reflections (PATTERN's ROOM Early: whichever of 20 / 30 / 40 ms matches best); the PATTERN is fitted to follow them. The room's first few reflections with an easily edited PATTERN after them.");
    lesson.onEar = [this] { startEar(); };
    ear.onEnd = [this] { endEar(); };
    addChildComponent (ear); addChildComponent (earMask);
    setHelp (r2pBtn, "ROOM -> PATTERN", "いまの部屋の ER に合わせて PATTERN の 8 つのパラメーターを求め、PATTERN に切り替えます（VOICE・COLOR はそのまま）。部屋の響きを、ビンテージ機のような少ないパラメーターでどこまで描けるかを確かめられます。Undo で戻せます。",
             "Fits the eight PATTERN parameters to the current room's ER and switches to PATTERN (VOICE and COLOR stay). Shows how far a room can be drawn with the few parameters of a vintage unit. Undo goes back.");
    vals["irWin"]->dimmed = [this] { return ph.value ("irAuto") > 0.5f && false; };
    // VOICE / COLOR / OUT
    dv ("predelay", "Predelay", ms); dv ("size", "Size", pct); dv ("width", "Width", pct); dv ("diffusion", "Diffusion", pct);
    dv ("darken", "Darkening", [] (float v) { return v < 0.005f ? juce::String ("Off") : juce::String (v, 2) + " oct"; });
    vals["darken"]->dimmed = [this] { return (int) ph.value ("src") == 2 && (int) ph.value ("irMode") == 1; };
    dv ("lowcut", "Low Cut", [] (float v) { return v <= 20.5f ? juce::String ("Off") : fmtHz (v); });
    dv ("highcut", "High Cut", [] (float v) { return v >= 19900 ? juce::String ("Off") : fmtHz (v); });
    dv ("level", "ER Level", [] (float v) { return fmtDb (v); });
    dv ("bw", "Bandwidth", [] (float v) { return v >= 19.9f ? juce::String ("Off") : juce::String (v, 1) + " kHz"; });
    dv ("bits", "Bits", [] (float v) { return v >= 23.5f ? juce::String ("Off") : juce::String ((int) std::round (v)) + " bit"; });
    dv ("wander", "Wander", pct);
    dv ("mix", "Mix", pct); dv ("out", "Output", [] (float v) { return fmtDb (v); });
    dv ("tailRT", "Tail Decay", [] (float v) { return juce::String (v, 2) + " s"; }); dv ("tailLvl", "Tail Level", [] (float v) { return fmtDb (v); });
    vals["size"]->dimmed = [this] { return (int) ph.value ("src") == 2 && (int) ph.value ("irMode") == 1; };
    for (auto id : { "tailRT", "tailLvl" }) vals[id]->dimmed = [this] { return ph.value ("tail") < 0.5f; };

    echo.prev = &prev; info.prev = &prev;
    setWantsKeyboardFocus (true);
    addMouseListener (this, true);
    layoutSource();
    startTimerHz (30);
}

MainView::~MainView() { setLookAndFeel (nullptr); }

void MainView::applySkin (int i)
{
    theme::setSkin (i); lnf.apply();
    proc.uiState.setProperty ("skin", theme::current, nullptr); ZoomPrefs::set ("erlab.skin", theme::current);
    sendLookAndFeelChange(); repaint();
}

void MainView::showLoadMenu()
{
    juce::PopupMenu m;
    m.addItem (1, ph.tr ("ファイルを選ぶ（複数選択可）…", "Choose files (several allowed)..."));
    m.addItem (2, ph.tr ("フォルダーを選ぶ…", "Choose a folder..."));
    if (! proc.irList.isEmpty())
    {
        m.addSeparator(); m.addSectionHeader (ph.tr ("リスト", "List") + " (" + juce::String (proc.irList.size()) + ")");
        for (int i = 0; i < std::min (proc.irList.size(), 40); ++i) m.addItem (100 + i, proc.irList[i].getFileName(), true, i == proc.irListIndex);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&loadBtn), [this] (int r)
    {
        if (r == 1) chooseIR (false); else if (r == 2) chooseIR (true);
        else if (r >= 100) { proc.irListIndex = r - 100 - 1; const auto e = proc.stepIR (1); if (e.isNotEmpty()) flash ("IR", e); else { proc.undo.beginNewTransaction(); proc.setParam ("src", 2); } }
    });
}

void MainView::chooseIR (bool folder)
{
    const auto start = juce::File (proc.uiState.getProperty ("irDir", juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName()).toString());
    chooser = std::make_unique<juce::FileChooser> (folder ? ph.tr ("IR のフォルダーを選ぶ", "Choose a folder of IRs") : ph.tr ("IR を選ぶ（複数可）", "Choose IRs"), start, "*.wav;*.aif;*.aiff;*.flac");
    const int flags = juce::FileBrowserComponent::openMode | (folder ? juce::FileBrowserComponent::canSelectDirectories : (juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems));
    chooser->launchAsync (flags, [this, folder] (const juce::FileChooser& fc)
    {
        juce::Array<juce::File> files;
        if (folder) { const auto d = fc.getResult(); if (! d.isDirectory()) return; files = ERProcessor::irFilesIn (d); proc.uiState.setProperty ("irDir", d.getFullPathName(), nullptr); }
        else { for (auto& f : fc.getResults()) if (f.existsAsFile()) files.add (f); if (! files.isEmpty()) proc.uiState.setProperty ("irDir", files[0].getParentDirectory().getFullPathName(), nullptr); }
        if (files.isEmpty()) { if (folder) flash ("Load IR", ph.tr ("このフォルダーに WAV / AIFF / FLAC がありません。", "No WAV / AIFF / FLAC in this folder.")); return; }
        proc.setIRList (files, 0);
        const auto err = proc.loadIR (files[0]);
        if (err.isNotEmpty()) { flash ("Load IR", err); return; }
        if (files.size() > 1) flash ("IR list", juce::String (files.size()) + ph.tr (" 個の IR を読み込みました。IR読込の左右の矢印で切り替えます。", " IRs loaded. Step through them with the arrows beside Load IR."));
        proc.undo.beginNewTransaction(); proc.setParam ("src", 2);
    });
}

void MainView::showExportMenu()
{
    auto& u = proc.uiState;
    const bool direct = (bool) u.getProperty ("exDirect", false), tail = (bool) u.getProperty ("exTail", true);
    const double sr = (double) u.getProperty ("exSR", 48000.0); const int bits = (int) u.getProperty ("exBits", 24);
    juce::PopupMenu m;
    m.addSectionHeader (ph.tr ("書き出す内容", "Content"));
    m.addItem (1, ph.tr ("ER だけ（Wet）", "ER only (wet)"), true, ! direct);
    m.addItem (2, ph.tr ("直接音 + ER（直接音 = 0 dBFS）", "Direct + ER (direct = 0 dBFS)"), true, direct);
    m.addItem (3, ph.tr ("Tail Preview を含める（オンのとき）", "Include the Tail Preview (when on)"), true, tail);
    m.addItem (4, ph.tr ("ピークを −1 dBFS にノーマライズ（直接音との比は保ったまま）", "Normalise the peak to -1 dBFS (keeps the ratio to the direct sound)"), true, (bool) u.getProperty ("exNorm", false));
    m.addSectionHeader (ph.tr ("サンプルレート", "Sample rate"));
    const double rates[] = { 44100, 48000, 88200, 96000 };
    for (int i = 0; i < 4; ++i) m.addItem (10 + i, juce::String (rates[i] / 1000.0, 1) + " kHz", true, std::abs (sr - rates[i]) < 1);
    m.addSectionHeader (ph.tr ("ビット深度", "Bit depth"));
    m.addItem (20, "24-bit", true, bits == 24);
    m.addItem (21, "32-bit float", true, bits == 32);
    m.addSeparator();
    m.addItem (30, ph.tr ("WAV に書き出す…", "Export WAV..."));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&exportBtn), [this, rates] (int r)
    {
        auto& uu = proc.uiState;
        if (r == 1 || r == 2) uu.setProperty ("exDirect", r == 2, nullptr);
        else if (r == 3) uu.setProperty ("exTail", ! (bool) uu.getProperty ("exTail", true), nullptr);
        else if (r == 4) uu.setProperty ("exNorm", ! (bool) uu.getProperty ("exNorm", false), nullptr);
        else if (r >= 10 && r < 14) uu.setProperty ("exSR", rates[r - 10], nullptr);
        else if (r == 20 || r == 21) uu.setProperty ("exBits", r == 21 ? 32 : 24, nullptr);
        if (r == 30) exportTo();
        else if (r > 0) { juce::Component::SafePointer<MainView> sp0 (this); juce::MessageManager::callAsync ([sp0] { if (sp0 != nullptr) sp0->showExportMenu(); }); }   // keep choosing
    });
}

void MainView::exportTo()
{
    auto& u = proc.uiState;
    ERProcessor::ExportOpts o;
    o.direct = (bool) u.getProperty ("exDirect", false); o.tail = (bool) u.getProperty ("exTail", true);
    o.sr = (double) u.getProperty ("exSR", 48000.0); o.bits = (int) u.getProperty ("exBits", 24);
    o.normalize = (bool) u.getProperty ("exNorm", false);
    const int src = (int) ph.value ("src");
    juce::String base = proc.currentPreset >= 0 ? juce::String::fromUTF8 (presets()[(size_t) proc.currentPreset].name).replace (juce::String::fromUTF8 ("\xe2\x80\x94"), "-")
                      : src == 2 && proc.irName.isNotEmpty() ? juce::File::createLegalFileName (proc.irName).upToLastOccurrenceOf (".", false, false)
                      : juce::String (src == 0 ? "Room" : src == 1 ? "Pattern" : "IR");
    base << " ER" << (o.direct ? " +Direct" : "") << (o.tail && ph.value ("tail") > 0.5f ? " +Tail" : "") << " " << juce::String (o.sr / 1000.0, o.sr == 44100 || o.sr == 88200 ? 1 : 0) << "k";
    auto dir = juce::File (u.getProperty ("exDir", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getFullPathName()).toString());
    chooser = std::make_unique<juce::FileChooser> (ph.tr ("IR を書き出す", "Export IR"), dir.getChildFile (juce::File::createLegalFileName (base) + ".wav"), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, o] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult(); if (f == juce::File()) return;
        if (! f.hasFileExtension ("wav")) f = f.withFileExtension ("wav");
        bool ok = false;
        const auto report = proc.exportIR (f, o, ok);
        if (ok) proc.uiState.setProperty ("exDir", f.getParentDirectory().getFullPathName(), nullptr);
        flash (ph.tr ("IR を書き出しました", "IR exported"), report);
    });
}

void MainView::paint (juce::Graphics& g)
{
    g.fillAll (theme::bg);
    g.setColour (theme::header); g.fillRect (0, 0, getWidth(), 50);
    g.setColour (theme::line); g.drawHorizontalLine (50, 0, (float) getWidth());
    g.setColour (theme::text); g.setFont (theme::ui (21.0f, true)); g.drawText ("ER Anatomy Lab", 16, 6, 190, 26, juce::Justification::centredLeft);
    g.setColour (theme::muted); g.setFont (theme::ui (10.0f)); g.drawText ("Early Reflection  |  by Johan Plus Kei  v" JucePlugin_VersionString, 18, 30, 300, 14, juce::Justification::centredLeft);
    const int src = (int) ph.value ("src");
    auto group = [&] (juce::Rectangle<int> r, const juce::String& t)
    {
        g.setColour (theme::panel); g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (theme::line); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
        g.setColour (theme::muted); g.setFont (theme::ui (11.0f, true)); g.drawText (t, r.getX() + 12, r.getY() + 6, r.getWidth() - 20, 16, juce::Justification::centredLeft);
    };
    group (gSrc, juce::String ("SOURCE  ") + (src == 0 ? "ROOM" : src == 1 ? "PATTERN" : "IR"));
    group (gVoice, "VOICE" + ph.tr ("（全ソース共通のカスタマイズ）", "  (customise any source)"));
    {   // COLOR: the frame takes the colour of the era the current values belong to
        const float age = colorAge (ph.value ("bw"), ph.value ("bits"));
        const auto ec = colorAgeColour (age);
        auto r = gColor.toFloat();
        g.setColour (theme::panel); g.fillRoundedRectangle (r, 6.0f);
        g.setColour (ec.withAlpha (0.16f)); g.fillRoundedRectangle (r.withHeight (26), 6.0f);
        g.setColour (ec); g.drawRoundedRectangle (r.reduced (1.0f), 6.0f, 2.0f);
        g.setColour (ec.brighter (theme::lightPanels ? -0.3f : 0.2f)); g.setFont (theme::ui (11.0f, true));
        g.drawText ("COLOR", gColor.getX() + 12, gColor.getY() + 6, 60, 16, juce::Justification::centredLeft);
        g.setFont (theme::ui (10.0f, true));
        g.drawText (juce::String::fromUTF8 ("\xe2\x89\x88 ") + juce::String::fromUTF8 (colorEra (age, ph.ja())), gColor.getX() + 10, gColor.getBottom() - 22, gColor.getWidth() - 20, 16, juce::Justification::centredRight);
    }
    group (gOut, "OUTPUT");
    group (gFilter, "FILTER" + ph.tr ("（ER のローカット・ハイカット）", "  (low / high cut on the ER)"));
    g.setColour (theme::muted); g.setFont (theme::ui (10.5f));
    g.drawText ("LC Slope", lcSlopeBox.getX(), lcSlopeBox.getY() - 15, 94, 14, juce::Justification::centredLeft);
    g.drawText ("HC Slope", slopeBox.getX(), slopeBox.getY() - 15, 94, 14, juce::Justification::centredLeft);
    if (src == 0)
    {
        g.setColour (theme::muted); g.setFont (theme::ui (10.5f));
        g.drawText (ph.tr ("壁・天井", "Walls / ceiling"), wallBox.getX(), wallBox.getY() - 15, 140, 14, juce::Justification::centredLeft);
        g.drawText (ph.tr ("床", "Floor"), floorBox.getX(), floorBox.getY() - 15, 140, 14, juce::Justification::centredLeft);
    }
    if (src == 0)
    {
        g.setColour (theme::muted); g.setFont (theme::ui (10.5f));
        g.drawText (ph.tr ("PATTERN に描き直す", "Redraw as PATTERN"), r2pBtn.getX(), r2pBtn.getY() - 15, 200, 14, juce::Justification::centredLeft);
    }
    if (src == 1)
    {
        g.setColour (theme::muted); g.setFont (theme::ui (10.5f));
        const int e = (int) std::round (ph.value ("roomEarly"));
        g.drawFittedText (e > 0 ? ph.tr ("最初の ", "The first ") + juce::String (e) + ph.tr (" ms は ROOM の反射（ROOM の設定のまま）", " ms are ROOM's reflections (as set in ROOM)")
                                : ph.tr ("ROOM Early：最初の数 ms を ROOM の反射にする（Off = PATTERN だけ）", "ROOM Early: the first ms from ROOM (Off = PATTERN only)"),
                          vals["roomEarly"]->getRight() + 8, vals["roomEarly"]->getY() + 4, gSrc.getRight() - vals["roomEarly"]->getRight() - 14, 40, juce::Justification::centredLeft, 3);
    }
    if (src == 2 && (int) ph.value ("irMode") == 2)
    {
        auto T = proc.target();
        g.setColour (theme::muted); g.setFont (theme::ui (10.5f));
        juce::String t = ph.tr ("IR の反射＋補い（Fill）\n量は 4 ms ごとに IR に合わせる", "IR reflections + fill;\nlevel set to the IR every 4 ms");
        if (T && T->valid && T->mix > 0) t << ph.tr ("\n混合時間 ", "\nMixing time ") << fmtMs ((float) T->mix);
        g.drawFittedText (t, vals["irFill"]->getRight() + 8, vals["irFill"]->getY() + 2, gSrc.getRight() - vals["irFill"]->getRight() - 14, 44, juce::Justification::centredLeft, 3);
    }
    if (src == 2)
    {
        g.setColour (theme::muted); g.setFont (theme::ui (10.5f));
        g.drawText ("Mode", irMode.getX(), irMode.getY() - 15, 100, 14, juce::Justification::centredLeft);
        g.drawText (ph.tr ("窓", "Window"), irAuto.getX(), irAuto.getY() - 15, 100, 14, juce::Justification::centredLeft);
        g.drawText (ph.tr ("IR の種類", "IR type"), irWet.getX(), irWet.getY() - 15, 100, 14, juce::Justification::centredLeft);
    }
    g.setColour (theme::muted); g.setFont (theme::ui (10.5f));
    g.drawText ("Tail", tailSeg.getX(), tailSeg.getY() - 15, 80, 14, juce::Justification::centredLeft);
    g.drawText ("Auto Level", autoSeg.getX(), autoSeg.getY() - 15, 84, 14, juce::Justification::centredLeft);
    {
        const float c = proc.autoComp.load();
        g.setColour (std::abs (c) > 0.05f && ph.value ("autoLvl") > 0.5f ? theme::accent : theme::faint); g.setFont (theme::mono (10.5f, true));
        g.drawText (ph.value ("autoLvl") > 0.5f ? fmtDb (c) : juce::String ("-"), autoSeg.getX(), autoSeg.getBottom() + 2, 84, 14, juce::Justification::centred);
    }
    // ER meter in the header
    {
        const float ip = proc.inPeak.load(), ep = proc.erPeak.load();
        auto bar = [&] (int y, float v, const juce::String& k)
        {
            g.setColour (theme::muted); g.setFont (theme::ui (9.5f)); g.drawText (k, 828, y - 2, 20, 12, juce::Justification::centredLeft);
            juce::Rectangle<float> r (846, (float) y, 48, 7);
            g.setColour (theme::shade (0.35f)); g.fillRoundedRectangle (r, 2.0f);
            const float db = 20 * std::log10 (v + 1e-9f), x = juce::jlimit (0.0f, 1.0f, (db + 60) / 60);
            g.setColour (db > -1 ? theme::warn : theme::accent); g.fillRoundedRectangle (r.withWidth (r.getWidth() * x), 2.0f);
        };
        bar (14, ip, "IN"); bar (28, ep, "ER");
    }
}

void MainView::resized()
{
    // header
    // zoom and undo / redo right after the title, as in EQ Anatomy Lab 2 and Compressor Anatomy Lab 2
    zoom.setBounds (212, 14, 46, 22); undoBtn.setBounds (262, 13, 26, 24); redoBtn.setBounds (290, 13, 26, 24);
    presetBox.setBounds (328, 12, 214, 26); prevP.setBounds (546, 12, 26, 26); nextP.setBounds (574, 12, 26, 26);
    srcSeg.setBounds (608, 12, 212, 26);
    irPrev.setBounds (902, 12, 22, 26); loadBtn.setBounds (926, 12, 64, 26); irNext.setBounds (992, 12, 22, 26);
    cmpBtn.setBounds (1018, 12, 62, 26); exportBtn.setBounds (1084, 12, 64, 26);
    langBtn.setBounds (1152, 12, 34, 26);
    // row 1
    if (showPanel()) { panel.setBounds (12, 58, 820, 150); echo.setBounds (12, 214, 820, 180); }
    else echo.setBounds (12, 58, 820, 336);
    panel.setVisible (showPanel());
    panelBtn.setBounds (844 + 384 - 96, 62, 88, 20);
    roomView.setBounds (844, 58, 384, 336); info.setBounds (844, 58, 384, 336);
    // row 2: groups
    gSrc = { 12, 402, 372, 196 }; gVoice = { 392, 402, 376, 196 }; gColor = { 776, 402, 194, 196 }; gOut = { 978, 402, 250, 196 };
    auto place = [&] (const char* id, juce::Rectangle<int> g, int col, int row) { vals[id]->setBounds (g.getX() + 10 + col * 90, g.getY() + 28 + row * 56, 84, 48); };
    place ("predelay", gVoice, 0, 0); place ("size", gVoice, 1, 0); place ("width", gVoice, 2, 0); place ("diffusion", gVoice, 3, 0);
    place ("lowcut", gVoice, 0, 1); place ("highcut", gVoice, 1, 1); place ("level", gVoice, 2, 1); place ("darken", gVoice, 0, 2);
    autoSeg.setBounds (gVoice.getX() + 10 + 3 * 90, gVoice.getY() + 28 + 56 + 16, 84, 22);
    gFilter = { 12, 606, 372, 184 };
    fgraph.setBounds (gFilter.getX() + 8, gFilter.getY() + 26, 252, 150);
    lcSlopeBox.setBounds (gFilter.getX() + 268, gFilter.getY() + 56, 94, 26);
    slopeBox.setBounds (gFilter.getX() + 268, gFilter.getY() + 124, 94, 26);
    place ("bw", gColor, 0, 0); place ("bits", gColor, 1, 0); place ("wander", gColor, 0, 1);
    auto placeO = [&] (const char* id, int col, int row) { vals[id]->setBounds (gOut.getX() + 10 + col * 80, gOut.getY() + 28 + row * 56, 74, 48); };
    placeO ("mix", 0, 0); placeO ("out", 1, 0); placeO ("tailRT", 1, 1); placeO ("tailLvl", 2, 1);
    tailSeg.setBounds (gOut.getX() + 10, gOut.getY() + 28 + 56 + 18, 74, 26);
    // row 3
    now.setBounds (392, 606, 440, 184);
    help.setBounds (844, 606, 384, 184);
    lesson.setBounds (12, 798, 1216, 94);
    ear.setBounds (lesson.getBounds());
    earMask.setBounds (0, 52, 1240, 798 - 52 - 4);
    panelBtn.toFront (false);
    srcPresetBox.setBounds (gSrc.getRight() - 196, gSrc.getY() + 4, 186, 20);
    colorPresetBox.setBounds (gColor.getX() + 66, gColor.getY() + 4, gColor.getWidth() - 74, 20);
    layoutSource();
}

void MainView::fillSourcePresets()
{
    const int src = (int) ph.value ("src");
    if (src == srcPresetFor) return;
    srcPresetFor = src;
    srcPresetBox.clear (juce::dontSendNotification);
    srcPresetBox.setVisible (src != 2);
    const auto& P = presets();
    for (int i = 0; i < (int) P.size(); ++i)
        if ((src == 0 && P[(size_t) i].group == 0) || (src == 1 && P[(size_t) i].group == 1))
            srcPresetBox.addItem (juce::String::fromUTF8 (P[(size_t) i].name), i + 1);
    srcPresetBox.setTextWhenNothingSelected (src == 0 ? ph.tr ("部屋を選ぶ", "Room preset") : ph.tr ("ER の形を選ぶ", "ER shape preset"));
}

void MainView::layoutSource()
{
    const int src = (int) ph.value ("src");
    for (auto* c : roomSet) c->setVisible (src == 0);
    for (auto* c : patSet) c->setVisible (src == 1);
    for (auto* c : irSet) c->setVisible (src == 2);
    roomView.setVisible (src == 0); info.setVisible (src != 0);
    fillSourcePresets();
    auto at = [&] (juce::Component* c, int col, int row) { c->setBounds (gSrc.getX() + 10 + col * 88, gSrc.getY() + 28 + row * 56, 82, 48); };
    if (src == 0)
    {
        at (roomSet[0], 0, 0); at (roomSet[1], 1, 0); at (roomSet[2], 2, 0); at (roomSet[3], 3, 0);
        wallBox.setBounds (gSrc.getX() + 10, gSrc.getY() + 28 + 56 + 18, 170, 26);
        floorBox.setBounds (gSrc.getX() + 186, gSrc.getY() + 28 + 56 + 18, 170, 26);
        r2pBtn.setBounds (gSrc.getX() + 10, gSrc.getY() + 28 + 112 + 14, 170, 26);
        r2pHybBtn.setBounds (gSrc.getX() + 186, gSrc.getY() + 28 + 112 + 14, 176, 26);
    }
    else if (src == 1)
    {
        const int order[8] = { 0, 1, 2, 3, 5, 6, 7, 4 };      // First Length Refl Growth / Energy Envelope Damping Variation
        for (int i = 0; i < 8; ++i) at (patSet[(size_t) order[i]], i % 4, i / 4);
        at (patSet[8], 0, 2);
    }
    else
    {
        at (irSet[0], 0, 0); at (irSet[1], 1, 0);
        irMode.setBounds (gSrc.getX() + 186, gSrc.getY() + 28 + 18, 176, 26);
        irAuto.setBounds (gSrc.getX() + 10, gSrc.getY() + 28 + 56 + 18, 170, 26);
        irWet.setBounds (gSrc.getX() + 186, gSrc.getY() + 28 + 56 + 18, 176, 26);
        at (irSet[5], 0, 2); at (irSet[6], 1, 2);
    }
    repaint();
}

void MainView::mouseDown (const juce::MouseEvent& e)
{
    // clicks anywhere in the editor give it the keyboard (arrow keys), except while typing a value
    if (dynamic_cast<juce::TextEditor*> (getCurrentlyFocusedComponent()) == nullptr) grabKeyboardFocus();
    for (auto* c = e.eventComponent; c != nullptr && c != this; c = c->getParentComponent())
        if (c->getProperties().contains ("pid")) { keyPid = c->getProperties()["pid"].toString(); break; }
}

bool MainView::keyPressed (const juce::KeyPress& k)
{
    if (proc.earActive()) return false;           // ear training: no hidden changes, no undo into the hidden settings
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo.undo(); return true; }
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0)) { proc.undo.redo(); return true; }
    const int kc = k.getKeyCode();
    if ((kc == juce::KeyPress::leftKey || kc == juce::KeyPress::rightKey) && k.getModifiers().isCommandDown())
    { const int n = (int) presets().size(); proc.applyPreset (((proc.currentPreset < 0 ? 0 : proc.currentPreset + (kc == juce::KeyPress::rightKey ? 1 : -1)) % n + n) % n); return true; }
    if (kc == juce::KeyPress::upKey || kc == juce::KeyPress::downKey || ((kc == juce::KeyPress::leftKey || kc == juce::KeyPress::rightKey) && ! k.getModifiers().isCommandDown()))
    {
        auto* p = ph.get (keyPid); if (p == nullptr) return false;
        const float dir = (kc == juce::KeyPress::upKey || kc == juce::KeyPress::rightKey) ? 1.0f : -1.0f; const bool fine = k.getModifiers().isShiftDown();
        const auto lab = p->getLabel(); const float v = ph.value (keyPid); const auto rg = p->getNormalisableRange();
        float nv;
        if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr) nv = dir > 0 ? 1.0f : 0.0f;
        else if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p)) nv = (float) juce::jlimit (0, c->choices.size() - 1, c->getIndex() + (int) dir);
        else if (auto* ip = dynamic_cast<juce::AudioParameterInt*> (p)) nv = (float) juce::jlimit (ip->getRange().getStart(), ip->getRange().getEnd(), ip->get() + (int) dir);
        else if ((lab == "Hz") && rg.start > 0) nv = v * std::pow (2.0f, dir * (fine ? 1.0f / 48.0f : 1.0f / 12.0f));
        else if (lab == "dB") nv = v + dir * (fine ? 0.1f : 0.5f);
        else if (lab == "ms" && rg.start > 0) nv = v * std::pow (fine ? 1.02f : 1.1f, dir);
        else if (lab == "ms") nv = v + dir * (fine ? 0.1f : 1.0f);
        else nv = v + dir * (fine ? 0.2f : 1.0f) * std::max (0.01f, (rg.end - rg.start) / 100.0f);
        proc.undo.beginNewTransaction();
        ph.setGesture (keyPid, rg.snapToLegalValue (juce::jlimit (rg.start, rg.end, nv)));
        return true;
    }
    return false;
}

void MainView::updateSpectra()
{
    // direct (input) and ER (wet) spectra for the FILTER graph: 4096-point FFT, 1/6-octave, smoothed fall
    const int order = 12, N = 1 << order, P = 120;
    proc.readFifo (fD, fE, N);
    static juce::dsp::FFT fft (order);
    std::vector<float> buf ((size_t) (2 * N));
    auto spec = [&] (const std::vector<float>& x, std::vector<float>& out)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < N; ++i) buf[(size_t) i] = x[(size_t) i] * (0.5f - 0.5f * std::cos (2 * juce::MathConstants<float>::pi * (i + 0.5f) / N));
        fft.performFrequencyOnlyForwardTransform (buf.data());
        if ((int) out.size() != P + 1) out.assign ((size_t) P + 1, -120.0f);
        const double sr = std::max (8000.0, proc.getSampleRate());
        for (int q = 0; q <= P; ++q)
        {
            const double f = 20 * std::pow (1000.0, (double) q / P), lo = f / 1.06, hi = f * 1.06;
            const int b0 = std::max (1, (int) (lo * N / sr)), b1 = std::max (b0, (int) (hi * N / sr));
            double e = 0; for (int b = b0; b <= b1 && b < N / 2; ++b) e += (double) buf[(size_t) b] * buf[(size_t) b];
            const float db = (float) (10 * std::log10 (e / (b1 - b0 + 1) + 1e-14)) - 20 * std::log10 (N / 4.0f);    // a full-scale sine ~ 0 dB
            out[(size_t) q] = db > out[(size_t) q] ? db : out[(size_t) q] - 1.5f;                                    // fast rise, slow fall
        }
    };
    spec (fD, specD); spec (fE, specE);
    fgraph.specD = &specD; fgraph.specE = &specE; fgraph.repaint();
}

void MainView::fillPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& P = presets(); int lastGroup = -1;
    const char* heads[] = { "Real spaces (ROOM)", "Classic units (PATTERN + COLOR, faceplate)", "Starting points" };
    for (int i = 0; i < (int) P.size(); ++i)
    {
        if (P[(size_t) i].group != lastGroup) { lastGroup = P[(size_t) i].group; presetBox.addSectionHeading (heads[lastGroup]); }
        presetBox.addItem (juce::String::fromUTF8 (P[(size_t) i].name), i + 1);
    }
    presetBox.addSectionHeading (ph.tr ("ユーザープリセット", "User presets"));
    const auto U = proc.userPresets();
    for (int i = 0; i < U.size(); ++i) presetBox.addItem (U[i].getFileNameWithoutExtension(), 5000 + i);
    presetBox.addSeparator();
    presetBox.addItem (ph.tr ("いまの設定をユーザープリセットに保存…", "Save the current settings as a user preset..."), 4000);
    presetBox.addItem (ph.tr ("ユーザープリセットのフォルダーを開く（削除・名前変更）", "Open the user preset folder (delete / rename)"), 4001);
    syncPresetBox();
}
void MainView::syncPresetBox()
{
    if (proc.currentPreset >= 0) presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification);
    else if (proc.currentUserPreset.isNotEmpty()) presetBox.setText (proc.currentUserPreset, juce::dontSendNotification);
    else presetBox.setSelectedId (0, juce::dontSendNotification);
}
void MainView::showPresetMenuExtras (int id)
{
    syncPresetBox();
    if (id == 4001) { auto d = ERProcessor::userPresetDir(); d.createDirectory(); d.startAsProcess(); return; }
    auto* w = new juce::AlertWindow (ph.tr ("ユーザープリセットを保存", "Save user preset"),
                                     ph.tr ("名前を付けて保存します（同じ名前は上書き）。IR がソースのときは IR ファイルの場所も記録します。",
                                            "Saved under this name (the same name is overwritten). With an IR source the IR file's location is kept too."),
                                     juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.currentUserPreset.isNotEmpty() ? proc.currentUserPreset : ph.tr ("マイ ER", "My ER"));
    w->addButton (ph.tr ("保存", "Save"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton (ph.tr ("キャンセル", "Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<MainView> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto f = safe->proc.saveUserPreset (w->getTextEditorContents ("name"));
        safe->fillPresetBox();
        safe->flash (safe->ph.tr ("ユーザープリセット", "User preset"),
                     f.existsAsFile() ? safe->ph.tr ("保存しました：", "Saved: ") + f.getFileNameWithoutExtension() : safe->ph.tr ("保存できませんでした。", "Could not save."));
    }), true);
}

void MainView::startEar()
{
    ear.start();
    lesson.setVisible (false); ear.setVisible (true); earMask.setVisible (true); earMask.toFront (false); ear.toFront (false);
}
void MainView::endEar()
{
    ear.setVisible (false); earMask.setVisible (false); lesson.setVisible (true);
    if (proc.earActive()) proc.earEnd();
}

void MainView::flash (const juce::String& title, const juce::String& body)
{
    msgT = title; msgB = body; msgUntil = juce::Time::getMillisecondCounterHiRes() + 9000;
    help.title = title; help.body = body; help.repaint();
}

void MainView::updateHelp()
{
    if (juce::Time::getMillisecondCounterHiRes() < msgUntil) return;
    auto pos = getMouseXYRelative();
    juce::String t, b;
    if (getLocalBounds().contains (pos))
        for (auto* c = getComponentAt (pos); c != nullptr && c != this; c = c->getParentComponent())
            if (c->getProperties().contains ("helpT"))
            {
                t = c->getProperties()["helpT"].toString();
                b = c->getProperties()[ph.ja() ? "helpJ" : "helpE"].toString();
                if (c->getProperties().contains ("pid"))
                {
                    keyPid = c->getProperties()["pid"].toString();
                    b << ph.tr ("\n↑↓：値を 1 段ずつ（Shift で細かく）／Option＋クリック：初期値", "\nUp / Down: step the value (Shift: finer) / Option+click: default");
                }
                break;
            }
    if (t.isEmpty() && proc.currentPreset >= 0)
    {
        const auto& P = presets()[(size_t) proc.currentPreset];
        t = juce::String::fromUTF8 (P.name); b = juce::String::fromUTF8 (ph.ja() ? P.ja : P.en);
    }
    if (t != help.title || b != help.body) { help.title = t; help.body = b; help.repaint(); }
}

bool MainView::showPanel() const
{
    return (int) proc.value ("src") == 1 && proc.unitIndex() >= 0 && (bool) proc.uiState.getProperty ("panelOn", true);
}

// ---------------------------------------------------------------------------
//  Words for changes. Each parameter: what going up / down does to the sound.
// ---------------------------------------------------------------------------
namespace
{
struct Phrase { const char* id; const char* name; const char* upJ; const char* dnJ; const char* upE; const char* dnE; };
const Phrase kPhr[] = {
    { "first", "First", "壁が遠くなり、部屋が広く奥行きが深く感じる", "壁が近くなり、狭く密着した響きに（1 ms 前後では音色の変化＝コムになる）", "the walls move away: a bigger, deeper room", "the walls come closer: a small, tight room (around 1 ms it turns into comb colour)" },
    { "length", "Length", "反射が長い時間に散らばり、空間が大きく", "ER が短くまとまり、音が太くなるだけで広さは減る", "reflections spread over more time: a bigger space", "a short, compact ER: thicker, less space" },
    { "taps", "Reflections", "反射が増えて粒が目立たなくなる", "一つずつの反射が聞こえ、金属的・バウンス感に", "more reflections: smoother", "fewer reflections: audible, metallic bounces" },
    { "growth", "Growth", "反射が後半に集まり、自然な部屋のふくらみに", "反射が均等に並び、ディレイを並べたような人工的な響きに", "reflections crowd towards the end: a natural room build", "evenly spaced reflections: an artificial, delay-like field" },
    { "energy", "Energy", "響きが増え、音源が遠く感じる", "響きが減り、近くドライに", "more ER: the source sounds farther", "less ER: closer and drier" },
    { "decay", "Envelope", "反射が後ろまで強く残る（平ら・ビルドアップ寄り）", "反射がすっと消え、柔らかい部屋に", "reflections stay strong to the end (flat / build-up)", "reflections fade quickly: a softer room" },
    { "damp", "Damping", "後半の反射が明るく、硬い部屋に", "後半の反射が暗く、柔らかい材質・距離感に", "brighter late reflections: a hard room", "darker late reflections: soft materials, distance" },
    { "predelay", "Predelay", "直接音と ER の間が空き、輪郭が前に出る", "ER が直接音に密着する", "a gap after the direct sound: the attack stays clear", "the ER sits right on the direct sound" },
    { "size", "Size", "すべての反射が遅れ、部屋が大きく", "すべての反射が早まり、部屋が小さく", "every reflection later: a bigger room", "every reflection sooner: a smaller room" },
    { "width", "Width", "左右に広がり包まれる（モノでの打ち消しに注意）", "中央にまとまる", "wider and more enveloping (watch mono)", "narrower, towards the centre" },
    { "diffusion", "Diffusion", "反射がにじみ、密な響き（プレート的）に", "反射の粒がはっきりする", "reflections smear into a dense field (plate-like)", "reflections become distinct" },
    { "lowcut", "Low Cut", "ER の低域が減り、濁りが取れる", "ER の低域が残り、太く重い", "less low end in the ER: less mud", "more low end in the ER: thicker, heavier" },
    { "highcut", "High Cut", "ER が明るく近い", "ER が暗く遠い", "brighter, closer ER", "darker, farther ER" },
    { "lcSlope", "LC Slope", "ローカットの切れが急に", "ローカットがゆるやかに", "steeper low cut", "gentler low cut" },
    { "hcSlope", "HC Slope", "ハイカットの切れが急に（帯域制限らしい切れ方）", "ハイカットがゆるやかに（空気吸収のような落ち方）", "steeper high cut (like a band limit)", "gentler high cut (like air absorption)" },
    { "level", "ER Level", "ER 全体が大きく", "ER 全体が小さく", "the whole ER louder", "the whole ER quieter" },
    { "bw", "Bandwidth", "帯域が広がり、現代的に", "上の帯域が切れ、昔のデジタル機の暗さに", "wider band: more modern", "the top is cut: the darkness of old digital units" },
    { "bits", "Bits", "量子化のざらつきが減る", "量子化のざらつきが増える", "less quantisation grain", "more quantisation grain" },
    { "wander", "Wander", "反射が揺れて、にじみ・コーラス感が出る", "反射が静止してクリアに", "moving reflections: smear and chorus", "still reflections: clearer" },
    { "roomW", "Width (room)", "側壁が遠く、左右の反射が遅れる", "側壁が近く、左右の反射が早まる", "side walls farther: later side reflections", "side walls closer: earlier side reflections" },
    { "roomD", "Depth (room)", "前後の壁が遠く、部屋が大きく", "前後の壁が近く", "front / back walls farther: a bigger room", "front / back walls closer" },
    { "roomH", "Height", "天井が高く、床と天井の反射が遅れる", "天井が低く、反射が早く箱鳴りしやすい", "higher ceiling: later floor / ceiling bounces", "lower ceiling: early bounces, boxier" },
    { "order", "Order", "反射の回数が増え、ER が密に", "反射が減り、まばらに", "more bounces: a denser ER", "fewer bounces: a sparser ER" },
    { "darken", "Darkening", "後ろの反射ほど暗くなり、実際の部屋らしい奥行きと柔らかさに", "後ろの反射まで明るさが変わらず、硬く人工的に", "later reflections grow darker: the depth and softness of a real room", "the late reflections stay as bright: hard and artificial" },
    { "irFill", "Fill", "後半の隙間が埋まり、なめらか・密に", "後半が拾った反射だけになり、Taps に近い粒立ちに", "the gaps later on fill in: smoother, denser", "only the picked reflections later on: grainier, close to Taps" },
    { "irSplit", "Split", "補いを足し始める時刻が遅くなり、前半の粒立ちが長く続く", "早くから補いが入り、なめらかに", "the fill starts later: the early grain lasts longer", "the fill starts sooner: smoother" },
    { "mix", "Mix", "ER が大きく（100% で ER だけ）", "直接音が主に", "more ER (100% = ER only)", "more direct sound" },
    { "tailRT", "Tail Decay", "テールが長く", "テールが短く", "longer tail", "shorter tail" },
};
const Phrase* phraseFor (const juce::String& id) { for (auto& p : kPhr) if (id == p.id) return &p; return nullptr; }
}

void MainView::describeChange()
{
    const int n = (int) (sizeof (pid::ids) / sizeof (pid::ids[0]));
    if ((int) settledSnap.size() < n || (int) snap.size() < n) return;
    juce::StringArray parts;
    // the faceplate control that moved, if any
    const auto pnl = proc.uiState.getProperty ("pnl", "").toString();
    juce::String head;
    if (pnl != settledPnl && proc.unitIndex() >= 0)
    {
        juce::StringArray a, b; a.addTokens (settledPnl, ",", ""); b.addTokens (pnl, ",", "");
        const auto& U = units()[(size_t) proc.unitIndex()];
        for (int i = 0; i < std::min ({ a.size(), b.size(), (int) U.ctl.size() }); ++i)
            if (std::abs (a[i].getFloatValue() - b[i].getFloatValue()) > 1e-4f)
            { head = ph.tr ("パネル ", "Panel ") + U.ctl[(size_t) i].label + " " + juce::String (a[i].getFloatValue(), 1) + juce::String::fromUTF8 (" \xe2\x86\x92 ") + juce::String (b[i].getFloatValue(), 1) + ph.tr ("：", ": "); break; }
    }
    struct C { juce::String id; float a, b; float rel; };
    std::vector<C> cs;
    for (int i = 0; i < n; ++i)
    {
        const float a = settledSnap[(size_t) i], b = snap[(size_t) i];
        if (std::abs (a - b) < 1e-5f) continue;
        auto* p = proc.apvts.getParameter (pid::ids[i]); if (p == nullptr) continue;
        cs.push_back ({ pid::ids[i], a, b, std::abs (p->convertTo0to1 (b) - p->convertTo0to1 (a)) });
    }
    if (cs.empty()) return;
    std::sort (cs.begin(), cs.end(), [] (const C& x, const C& y) { return x.rel > y.rel; });
    if (cs.size() > 6 && head.isEmpty()) { now.change = ph.tr ("設定をまとめて切り替えました（プリセット・レッスン）。", "Settings switched together (preset / lesson)."); return; }
    for (size_t k = 0; k < std::min<size_t> (2, cs.size()); ++k)
    {
        const auto& c = cs[k]; auto* p = proc.apvts.getParameter (c.id);
        auto txt = [&] (float v) -> juce::String
        {
            if (dynamic_cast<juce::AudioParameterChoice*> (p) != nullptr || dynamic_cast<juce::AudioParameterBool*> (p) != nullptr) return p->getText (p->convertTo0to1 (v), 24);
            const float a = std::abs (v);
            return minus (a >= 100 ? juce::String ((int) std::round (v)) : a >= 10 ? juce::String (v, 1) : juce::String (v, 2)) + " " + p->getLabel();
        };
        juce::String line = (phraseFor (c.id) ? juce::String (phraseFor (c.id)->name) : p->getName (24)) + " " + txt (c.a).trim() + juce::String::fromUTF8 (" \xe2\x86\x92 ") + txt (c.b).trim();
        if (auto* ph2 = phraseFor (c.id)) line << juce::String::fromUTF8 (" \xe2\x80\x94 ") << juce::String::fromUTF8 (ph.ja() ? (c.b > c.a ? ph2->upJ : ph2->dnJ) : (c.b > c.a ? ph2->upE : ph2->dnE));
        else if (c.id == "wall" || c.id == "floor") line << ph.tr ("（材質で反射の大きさと高域が変わる）", " (the material changes reflection level and treble)");
        else if (c.id.startsWith ("src") || c.id.startsWith ("lis")) line << ph.tr ("（位置で初回反射の時間と方向が変わる）", " (position changes the first reflection's time and direction)");
        parts.add (line);
    }
    now.change = head + parts.joinIntoString (ph.ja() ? "。" : "; ");
}

void MainView::describeNow()
{
    juce::StringArray n;
    const auto& F = prev.self;
    double t1 = 1e9; for (int i = 0; i < prev.taps.n; ++i) t1 = std::min (t1, 0.5 * (double) (prev.taps.t[(size_t) i].tL + prev.taps.t[(size_t) i].tR));
    if (prev.conv) t1 = F.T1;
    if (t1 < 1e8)
    {
        juce::String k = t1 < 1.5 ? ph.tr ("反射が直接音に重なり、響きより音色（コム）として聞こえる", "reflections overlap the direct sound: heard as colour (comb), not space")
                       : t1 < 4 ? ph.tr ("狭い空間・壁のすぐそば", "a small space, right by a wall")
                       : t1 < 10 ? ph.tr ("小〜中くらいの部屋", "a small to medium room")
                       : t1 < 25 ? ph.tr ("広い部屋・ホールの前方", "a large room, the front of a hall")
                       : t1 < 50 ? ph.tr ("大きなホール・遠い壁", "a big hall, distant walls")
                                 : ph.tr ("エコーとして分離して聞こえ始める", "starts to separate as an echo");
        n.add (ph.tr ("初回反射 ", "First reflection ") + fmtMs (t1) + ph.tr ("：", ": ") + k);
    }
    const double er = F.erDb;
    n.add ("ER " + fmtDb (er) + ph.tr ("（直接音比）：", " re direct: ")
           + (er < -18 ? ph.tr ("ほぼドライ。近い", "almost dry, close")
            : er < -8 ? ph.tr ("直接音が主役で、部屋の気配が足される", "the direct sound leads, the room adds air")
            : er < -2 ? ph.tr ("部屋の中で鳴っている感じがはっきり", "clearly 'in the room'")
                      : ph.tr ("響きが直接音と同等以上。遠く、ぼやけやすい", "as loud as the direct sound or more: far and easily blurred")));
    const double dens = (double) F.taps.size() / std::max (5.0, prev.selfWc) * 10.0, dif = ph.value ("diffusion");
    n.add (ph.tr ("密度 ", "Density ") + juce::String (dens, 1) + ph.tr (" 本/10 ms・拡散 ", " per 10 ms, diffusion ") + juce::String ((int) dif) + "%" + ph.tr ("：", ": ")
           + (dens < 1.5 && dif < 30 ? ph.tr ("反射の粒が一つずつ聞こえる（バウンス・金属感）", "you can hear single reflections (bounce, metallic)")
            : dens < 4 && dif < 50 ? ph.tr ("粒が少し残る", "some grain left") : ph.tr ("なめらかな響き", "a smooth field")));
    const double sl = F.slope;   // dB per 10 ms
    const bool crowd = sl > 0.4 && ph.value ("decay") < -3 && (int) ph.value ("src") == 1;
    n.add (ph.tr ("形：", "Shape: ") + (crowd ? ph.tr ("反射が後ろほど増えるので、全体のエネルギーは後ろへふくらむ（1本ずつは減衰）", "reflections crowd towards the end, so the energy swells (each one decays)")
                                     : sl > 0.4 ? ph.tr ("後ろへふくらむ（リバース・ビルド型）", "swells towards the end (reverse / build)")
                                     : sl > -0.4 ? ph.tr ("平ら（ノンリニア・ゲート型）", "flat (non-linear / gated)")
                                                 : ph.tr ("自然に減衰（", "decays naturally (") + juce::String (std::abs (sl), 1) + ph.tr (" dB / 10 ms）", " dB per 10 ms)")));
    {
        const double late = F.band[7] - F.band[3];
        juce::String t = late < -6 ? ph.tr ("後ろほど高域が落ちる（柔らかい材質・距離）", "treble falls away towards the end (soft materials, distance)")
                       : late < -2 ? ph.tr ("高域はやや落ちる", "treble drops a little") : ph.tr ("後ろまで明るい（硬い面）", "bright to the end (hard surfaces)");
        if (ph.value ("bw") < 19.9f) t << ph.tr ("。帯域 ", ". Band limit ") << juce::String (ph.value ("bw"), 1) << ph.tr (" kHz で上が切れる", " kHz");
        if (ph.value ("bits") < 23.5f) t << ph.tr ("。", ". ") << juce::String ((int) ph.value ("bits")) << ph.tr (" bit のざらつき", "-bit grain");
        n.add (ph.tr ("音色：", "Tone: ") + t);
    }
    n.add (ph.tr ("広がり：", "Width: ") + (F.iacc < 0.3 ? ph.tr ("左右に大きく広がる（モノで確認を）", "very wide (check in mono)")
                                          : F.iacc < 0.6 ? ph.tr ("自然な広がり", "natural width") : ph.tr ("中央寄り", "centred"))
           + " (IACC " + juce::String (F.iacc, 2) + ")");
    if (ph.value ("tail") > 0.5f) n.add (ph.tr ("テール（RT ", "Tail (RT ") + juce::String (ph.value ("tailRT"), 1) + ph.tr (" s）が ER に続く", " s) follows the ER"));
    if (prev.hasFeat && echo.tgt)
    {
        auto hs = diagnose (echo.tgt->F, prev.feat, ph.ja());
        n.add (ph.tr ("ターゲットとの一致度 ", "Match to target ") + juce::String (prev.d.score) + (hs.empty() ? juce::String() : ph.tr ("。いちばんのずれ：", ". Biggest gap: ") + hs.front().text));
    }
    now.notes = n; now.repaint();
}

void MainView::updateRings()
{
    juce::StringArray ids; juce::Colour c = juce::Colours::transparentBlack;
    if (showPanel())
    {
        for (auto& kv : proc.panelOutputs()) ids.add (kv.first);
        c = juce::Colour (units()[(size_t) proc.unitIndex()].accent);
        if (c.getPerceivedBrightness() > 0.75f) c = theme::accent;
    }
    for (auto& [k, v] : vals) { const auto want = ids.contains (k) ? c : juce::Colours::transparentBlack; if (want != v->ring) { v->ring = want; v->repaint(); } }
}

void MainView::timerCallback()
{
    // which parameters / state changed?
    std::vector<float> s;
    for (auto* id : pid::ids) s.push_back (proc.value (id));
    s.push_back ((float) proc.targetVersion.load()); s.push_back ((float) proc.currentPreset);
    s.push_back ((float) (int) proc.uiState.getProperty ("span", 100)); s.push_back (ph.ja() ? 1.0f : 0.0f);
    s.push_back ((float) proc.analysing.load()); s.push_back ((float) proc.unitIndex()); s.push_back ((float) (bool) proc.uiState.getProperty ("panelOn", true));
    s.push_back (cmpOn() ? 1.0f : 0.0f);
    const double tnow = juce::Time::getMillisecondCounterHiRes();
    const int nIds = (int) (sizeof (pid::ids) / sizeof (pid::ids[0]));
    if (s != snap)
    {
        const bool layoutChanged = snap.empty() || snap[0] != s[0] || snap[(size_t) nIds + 5] != s[(size_t) nIds + 5] || snap[(size_t) nIds + 6] != s[(size_t) nIds + 6];
        bool paramsChanged = false;
        if (! snap.empty()) for (int i = 0; i < nIds; ++i) if (snap[(size_t) i] != s[(size_t) i])
        {
            paramsChanged = true;
            if (auto it = vals.find (pid::ids[i]); it != vals.end() && ! it->second->isMouseButtonDown()) it->second->flash = 1.0f;
        }
        if (paramsChanged && tnow - lastChange > 700)          // a new change starts: keep "before"
        {
            settledSnap = snap; settledPnl = lastPnl; ghost = prev;
            echo.ghost = &ghost;
        }
        snap = s; dirty = true; settle = 0;
        if (paramsChanged) { lastChange = tnow; describeChange(); }
        for (auto& [k, v] : vals) v->repaint();
        for (auto* c : std::initializer_list<juce::Component*> { &srcSeg, &irMode, &irAuto, &irWet, &tailSeg, &roomView, &lesson, &panel, &fgraph }) c->repaint();
        wallBox.sync(); floorBox.sync(); slopeBox.sync(); lcSlopeBox.sync();
        syncPresetBox();
        langBtn.setButtonText (ph.ja() ? "EN" : juce::String::fromUTF8 ("\xe6\x97\xa5"));
        loadBtn.setButtonText (ph.tr ("IR読込", "Load IR")); exportBtn.setButtonText (ph.tr ("IR書出", "Export"));
        panelBtn.setButtonText (showPanel() ? ph.tr ("パネルを隠す", "Hide panel") : ph.tr ("実機パネル", "Faceplate"));
        panelBtn.setVisible ((int) proc.value ("src") == 1 && proc.unitIndex() >= 0);
        cmpBtn.setButtonText (cmpOn() ? ph.tr ("比較 ON", "Compare ON") : ph.tr ("比較 OFF", "Compare OFF"));
        cmpBtn.setToggleState (cmpOn() && proc.target() != nullptr, juce::dontSendNotification);
        cmpBtn.setEnabled (proc.target() != nullptr);
        const int nList = proc.irList.size() > 0 ? proc.irList.size() : juce::StringArray::fromLines (proc.uiState.getProperty ("irList", "").toString()).size();
        irPrev.setEnabled (nList > 1); irNext.setEnabled (nList > 1);
        if (lastLang != (ph.ja() ? "ja" : "en")) { lastLang = ph.ja() ? "ja" : "en"; srcPresetFor = -2; fillSourcePresets(); }
        colorPresetBox.setSelectedId (0, juce::dontSendNotification);
        for (int i = 0; i < (int) colorPresets().size(); ++i)
        { const auto& c = colorPresets()[(size_t) i];
          if (std::abs (c.bw - ph.value ("bw")) < 0.05f && std::abs (c.bits - ph.value ("bits")) < 0.05f && std::abs (c.wander - ph.value ("wander")) < 0.5f) colorPresetBox.setSelectedId (i + 1, juce::dontSendNotification); }
        repaint (gColor);
        info.refreshButtons();
        if (layoutChanged) { resized(); layoutSource(); } else repaint (gSrc);
        updateRings();
        repaint (0, 0, getWidth(), 50);
    }
    if (tnow - lastChange > 700) lastPnl = proc.uiState.getProperty ("pnl", "").toString();
    for (auto& [k, v] : vals) if (v->flash > 0.01f) { v->flash *= 0.9f; v->repaint(); }
    if (dirty && ++settle >= 2)          // ~15 Hz while dragging
    {
        dirty = false; settle = 0;
        auto T = proc.target();
        echo.tgt = cmpOn() ? T : nullptr; info.tgt = T; info.compare = cmpOn();
        const double len = std::max ({ echo.span() + 60, T && T->valid ? T->Wc + 30 : 0.0, 120.0 });
        proc.renderPreview (prev, len);
        if (! cmpOn()) prev.hasFeat = false;
        describeNow();
        echo.repaint(); info.repaint(); info.refreshButtons();
    }
    updateHelp();
    for (auto& [k, v] : vals) { const bool sel = k == keyPid; if (v->selected != sel) { v->selected = sel; v->repaint(); } }
    updateSpectra();
    repaint (824, 8, 74, 34);             // meters
    if (const int d = proc.r2pDone.load(); d != lastR2p)
    {
        lastR2p = d;
        const auto sc = juce::String (proc.r2pScore.load());
        const int k = proc.r2pKind.load();
        if (k == 2)
            flash ("IR -> ROOM", ph.tr ("IR に近い部屋：", "Room closest to the IR: ") + juce::String (ph.value ("roomW"), 1) + " x " + juce::String (ph.value ("roomD"), 1) + " x " + juce::String (ph.value ("roomH"), 1)
                                     + ph.tr (" m、一致度 ", " m, match ") + sc
                                     + ph.tr ("。鏡に映した部屋は同じ反射になるので、答えはそのうちの一つです。部屋の形がない IR（プレート・実機）は低く出ます。Undo で戻ります。",
                                              ". Mirrored rooms give the same reflections, so this is one of them. IRs without a room shape (plates, hardware) score low. Undo goes back."));
        else
            flash (k == 1 ? "ROOM -> PATTERN (hybrid)" : "ROOM -> PATTERN",
                   (k == 1 ? ph.tr ("最初の ", "The first ") + juce::String ((int) std::round (ph.value ("roomEarly"))) + ph.tr (" ms は部屋の反射のまま、そのあとを PATTERN にしました。一致度 ", " ms stay the room's reflections, PATTERN after them. Match ")
                           : ph.tr ("部屋の ER に合わせた PATTERN に切り替えました。一致度 ", "Switched to a PATTERN fitted to the room's ER. Match ")) + sc
                   + (k == 1 ? ph.tr ("。Undo で ROOM に戻ります。", ". Undo returns to ROOM.")
                             : ph.tr ("。最初の数本の時刻は合わず、エンベロープ・密度・音色・広がりが合います。Undo で ROOM に戻ります。",
                                      ". The first few reflection times differ; the envelope, density, tone and width match. Undo returns to ROOM.")));
        info.repaint();
    }
    if (! proc.converting.load())
    {
        r2pBtn.setButtonText (juce::String::fromUTF8 ("ROOM \xe2\x86\x92 PATTERN"));
        r2pHybBtn.setButtonText (juce::String::fromUTF8 ("ROOM \xe2\x86\x92 PATTERN") + ph.tr ("（前半 ROOM）", " (early ROOM)"));
    }
    else if (proc.converting.load() == 3) info.repaint();
    if (proc.earActive() != earMask.isVisible()) { if (proc.earActive()) { earMask.setVisible (true); ear.setVisible (true); lesson.setVisible (false); earMask.toFront (false); ear.toFront (false); } else endEar(); }
    if (const float c = proc.autoComp.load(); c != lastComp) { lastComp = c; repaint (autoSeg.getBounds().withHeight (40)); dirty = true; }
}

// The editor
