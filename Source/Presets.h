#pragma once
// Factory presets and lessons. Model names describe an era and a use, not a product.
#include <vector>
#include <utility>
#include <string>
#include <cmath>
#include <algorithm>
#include <juce_core/juce_core.h>

struct PresetDef
{
    const char* name; int group;          // 0 = real spaces (ROOM), 1 = classic digital (PATTERN), 2 = starting points
    const char* ja; const char* en;
    std::vector<std::pair<const char*, float>> v;   // everything else goes back to its default
    int unit = -1, prog = 0;                        // classic units: faceplate and program
    std::vector<float> panel;                       // panel values (mapped into the parameters on load)
};

// ===========================================================================
//  Hardware panels. Each classic unit gets a faceplate with its own controls; moving one writes
//  the internal parameters through map(), so the panel and the BUILD view always agree.
//  Faceplates take the unit's colours but no names or logos.
// ===========================================================================
struct PanelCtl { const char* label; const char* unit; float lo, hi; int kind; int dec; bool log; const char* ja; const char* en; };   // kind 0 knob, 1 fader
using ParamList = std::vector<std::pair<const char*, float>>;
struct UnitDef
{
    const char* face; const char* era;                   // faceplate title, sub-line
    juce::uint32 bg, ink, accent, dispBg, dispInk; int disp;  // disp: 0 red LED, 1 green LCD, 2 blue OLED, 3 amber VFD
    std::vector<PanelCtl> ctl;
    std::vector<const char*> programs;
    void (*map) (int prog, const std::vector<float>& v, ParamList& out);
};
inline float clampf (float x, float a, float b) { return std::min (b, std::max (a, x)); }

inline const std::vector<UnitDef>& units()
{
    static const std::vector<UnitDef> u {
        // 0 mechanical plate (remote damper box)
        { "STEEL PLATE", "mechanical plate, 1950s", 0xffb9b4a7, 0xff26231e, 0xff8a2a1e, 0xff101010, 0xffff4a3a, 0,
          { { "DECAY", "s", 0.6f, 5.0f, 0, 1, false, "ダンパーの位置＝残響時間（Tail Preview の RT）。", "Damper position = reverb time (Tail Preview RT)." },
            { "TONE", "", 0.0f, 10.0f, 0, 1, false, "板の明るさ。上げるほど Damping が上がり、後半まで明るい。", "Plate brightness. Higher = higher Damping, brighter to the end." } },
          { "PLATE" },
          [] (int, const std::vector<float>& v, ParamList& o) { o = { { "tailRT", v[0] }, { "damp", 8000 + 600 * v[1] } }; } },
        // 1 80s flagship processor (fader remote)
        { "DIGITAL REVERB PROCESSOR", "flagship, 1980s", 0xff2a2c30, 0xffe2e2e2, 0xffd8d8d8, 0xff0a0a0a, 0xffff3b30, 0,
          { { "RT MID", "s", 0.2f, 10.0f, 1, 1, true, "中域の残響時間（Tail Preview の RT）。", "Mid-band reverb time (Tail Preview RT)." },
            { "SIZE", "m", 9.0f, 71.0f, 1, 0, false, "空間の大きさ。すべての反射の時間を伸縮（VOICE の Size）。", "Space size: stretches every reflection (VOICE Size)." },
            { "PREDELAY", "ms", 0.0f, 200.0f, 1, 0, false, "ER 全体を後ろへ（Predelay）。", "Moves the ER later (Predelay)." },
            { "SHAPE", "", 0.0f, 255.0f, 1, 0, false, "響きの立ち上がりの形。小さい＝すぐ減衰、大きい＝後ろへふくらむ（Envelope と Growth）。", "Shape of the build-up. Low = decays at once, high = swells towards the back (Envelope and Growth)." },
            { "SPREAD", "", 0.0f, 255.0f, 1, 0, false, "立ち上がりにかける時間＝ER の長さ（Length）。", "How long the build-up takes = ER length (Length)." },
            { "DIFFUSION", "", 0.0f, 99.0f, 1, 0, false, "反射のにじみ（Diffusion）。", "Smearing of the reflections (Diffusion)." } },
          { "HALL", "PLATE", "ROOM", "CHAMBER" },
          [] (int, const std::vector<float>& v, ParamList& o)
          { o = { { "tailRT", v[0] }, { "size", clampf (100.0f * std::pow (v[1] / 35.0f, 0.9f), 50, 200) }, { "predelay", v[2] },
                  { "decay", -24 + 36 * v[3] / 255 }, { "growth", 0.2f + 1.6f * v[3] / 255 }, { "length", 15 + 225 * v[4] / 255 }, { "diffusion", v[5] / 99 * 100 } }; } },
        // 2 early-80s British non-linear unit
        { "DIGITAL REVERB  NON-LINEAR", "British, early 1980s", 0xff23262b, 0xffd9dde2, 0xffe04a3a, 0xff0a0a0a, 0xffff3b30, 0,
          { { "PRE-DELAY", "ms", 0.0f, 200.0f, 0, 0, false, "ER 全体を後ろへ（Predelay）。", "Moves the ER later (Predelay)." },
            { "LENGTH", "ms", 20.0f, 400.0f, 0, 0, true, "ノンリニアの長さ＝ゲートが閉じる時刻（Length）。", "Non-linear length = where the gate closes (Length)." },
            { "HF DAMP", "Hz", 2000.0f, 16000.0f, 0, 0, true, "後半の高域（Damping）。", "Treble of the later reflections (Damping)." },
            { "WIDTH", "%", 0.0f, 150.0f, 0, 0, false, "左右の広がり（Width）。", "Stereo width (Width)." } },
          { "AMBIENCE", "NONLIN", "REVERSE" },
          [] (int, const std::vector<float>& v, ParamList& o) { o = { { "predelay", v[0] }, { "length", v[1] }, { "damp", v[2] }, { "width", v[3] } }; } },
        // 3 German room simulator
        { "ROOM SIMULATOR", "German, 1980s", 0xffd8d3c4, 0xff2a2620, 0xff9c3b2a, 0xff151210, 0xffff5a3a, 0,
          { { "ROOM SIZE", "m3", 2.0f, 4.5f, 0, 0, false, "部屋の容積（10^x m³）。体積の 1/3 乗で反射の時間が伸びる（Size）。", "Room volume (10^x m3). Reflection times grow with its cube root (Size)." },
            { "1ST REFL", "ms", 1.0f, 80.0f, 0, 1, true, "最初の反射までの時間（First）。", "Time to the first reflection (First)." },
            { "ENHANCE", "dB", -12.0f, 6.0f, 0, 1, false, "初期反射の量（Energy）。", "Amount of early reflections (Energy)." },
            { "RT", "s", 0.1f, 20.0f, 0, 1, true, "残響時間（Tail Preview の RT）。", "Reverb time (Tail Preview RT)." },
            { "HF DECAY", "", 0.1f, 1.0f, 0, 2, false, "高域の減衰の速さ。小さいほど暗い（Damping）。", "How fast the treble decays. Lower = darker (Damping)." } },
          { "ROOM" },
          [] (int, const std::vector<float>& v, ParamList& o)
          { o = { { "size", clampf (100.0f * std::cbrt (std::pow (10.0f, v[0]) / 2000.0f), 50, 200) }, { "first", v[1] }, { "energy", -6 + v[2] },
                  { "tailRT", v[3] }, { "damp", 2000 + 14000 * v[4] } }; } },
        // 4 first-generation digital (lever panel)
        { "DIGITAL REVERBERATOR", "first generation, 1970s", 0xff2b231e, 0xffe8dccb, 0xffd8402a, 0xff0d0a08, 0xffff4a30, 0,
          { { "DECAY", "s", 0.4f, 4.5f, 1, 1, false, "残響時間（Tail Preview の RT）。", "Reverb time (Tail Preview RT)." },
            { "PREDELAY", "ms", 0.0f, 160.0f, 1, 0, false, "ER 全体を後ろへ（Predelay）。", "Moves the ER later (Predelay)." },
            { "HIGH", "x", 0.25f, 1.0f, 1, 2, false, "高域の減衰（Damping）。", "Treble decay (Damping)." } },
          { "REVERB" },
          [] (int, const std::vector<float>& v, ParamList& o) { o = { { "tailRT", v[0] }, { "predelay", v[1] }, { "damp", 2000 + 10000 * v[2] } }; } },
        // 5 late-70s digital hall (slider head)
        { "DIGITAL REVERB", "late 1970s", 0xffb89e72, 0xff2a2116, 0xff7a3b12, 0xff120e08, 0xffff5a30, 0,
          { { "DECAY", "s", 0.5f, 8.0f, 1, 1, true, "残響時間（Tail Preview の RT）。", "Reverb time (Tail Preview RT)." },
            { "TREBLE", "x", 0.2f, 1.0f, 1, 2, false, "高域の減衰（Damping）。", "Treble decay (Damping)." },
            { "DEPTH", "", 0.0f, 100.0f, 1, 0, false, "音源の奥行き。深いほど初回反射が遅く、ER が長い（First と Length）。", "Source depth. Deeper = later first reflection and a longer ER (First and Length)." },
            { "DIFFUSION", "", 0.0f, 7.0f, 1, 1, false, "反射のにじみ（Diffusion）。", "Smearing (Diffusion)." },
            { "CHORUS", "", 0.0f, 6.0f, 1, 1, false, "反射の揺らぎ（Wander）。", "Movement of the reflections (Wander)." } },
          { "HALL" },
          [] (int, const std::vector<float>& v, ParamList& o)
          { o = { { "tailRT", v[0] }, { "damp", 2500 + 9000 * v[1] }, { "first", 4 + 30 * v[2] / 100 }, { "length", 60 + 150 * v[2] / 100 },
                  { "diffusion", v[3] / 7 * 100 }, { "wander", v[4] / 6 * 100 } }; } },
        // 6 late-80s budget multi-effects (LCD menu)
        { "DIGITAL MULTI-EFFECT", "budget, late 1980s", 0xff1d1f22, 0xffd9dde2, 0xff4f9a6a, 0xffa9c98a, 0xff1d2a12, 1,
          { { "ROOM SIZE", "", 0.1f, 20.0f, 0, 1, false, "ER の長さと初回反射（Length と First）。", "ER length and first reflection (Length and First)." },
            { "LIVENESS", "", 0.0f, 10.0f, 0, 1, false, "反射の残り方。上げるほど後ろまで強い（Envelope）。", "How lively the reflections stay. Higher = stronger to the end (Envelope)." },
            { "INIT DLY", "ms", 0.0f, 200.0f, 0, 0, false, "最初の遅れ（Predelay）。", "Initial delay (Predelay)." },
            { "DIFFUSION", "", 0.0f, 10.0f, 0, 0, false, "反射のにじみ（Diffusion）。", "Smearing (Diffusion)." },
            { "ER NUMBER", "", 1.0f, 19.0f, 0, 0, false, "反射の数（Reflections）。", "Number of reflections (Reflections)." } },
          { "HALL", "RANDOM", "REVERSE", "PLATE" },
          [] (int prog, const std::vector<float>& v, ParamList& o)
          { o = { { "length", 10 + 9 * v[0] }, { "first", std::max (1.0f, v[0] * (prog == 1 ? 0.4f : prog == 3 ? 0.15f : 1.0f)) },
                  { "decay", prog == 2 ? 2 * v[1] : -20 + 2 * v[1] }, { "predelay", v[2] }, { "diffusion", 10 * v[3] }, { "taps", std::round (1.26f * std::round (v[4])) } }; } },
        // 7 early-80s stereo room unit
        { "SIGNAL PROCESSOR  STEREO ROOM", "early 1980s", 0xff1b1c20, 0xffdfe2e6, 0xff3d7bd9, 0xff0a0a0a, 0xffff3b30, 0,
          { { "PREDELAY", "ms", 0.0f, 200.0f, 0, 0, false, "ER 全体を後ろへ（Predelay）。", "Moves the ER later (Predelay)." },
            { "DECAY", "s", 0.1f, 20.0f, 0, 1, true, "残響時間（Tail Preview の RT）。", "Reverb time (Tail Preview RT)." },
            { "POSITION", "", 0.0f, 100.0f, 0, 0, false, "聴く位置（前→後ろ）。後ろほど直接音が遠く、初回反射が早く、ER が多い（First と Energy）。", "Listening position (front -> back). Further back = the direct sound is farther, the first reflection comes sooner and the ER is louder (First and Energy)." },
            { "HF DECAY", "x", 0.1f, 1.0f, 0, 2, false, "高域の減衰（Damping）。", "Treble decay (Damping)." },
            { "DIFFUSION", "%", 0.0f, 100.0f, 0, 0, false, "反射のにじみ（Diffusion）。", "Smearing (Diffusion)." } },
          { "STEREO ROOM", "ROOM", "HI-DENSITY PLATE" },
          [] (int prog, const std::vector<float>& v, ParamList& o)
          { const float p = v[2] / 100;
            o = { { "predelay", v[0] }, { "tailRT", v[1] }, { "first", prog == 2 ? 1.0f : 2 + 16 * (1 - p) }, { "energy", prog == 2 ? -5.0f : -12 + 10 * p },
                  { "damp", 2000 + 12000 * v[3] }, { "diffusion", v[4] } }; } },
        // 8 modern high-end unit
        { "STEREO REVERB PROCESSOR", "modern high-end, 2000s", 0xffc4c7cb, 0xff1e2126, 0xff2f6fb0, 0xff05070a, 0xff7fd0ff, 2,
          { { "REVERB TIME", "s", 0.2f, 12.0f, 0, 1, true, "残響時間（Tail Preview の RT）。", "Reverb time (Tail Preview RT)." },
            { "PREDELAY", "ms", 0.0f, 200.0f, 0, 0, false, "ER 全体を後ろへ（Predelay）。", "Moves the ER later (Predelay)." },
            { "SIZE", "", 0.0f, 100.0f, 0, 0, false, "空間の大きさ（Size）。", "Space size (Size)." },
            { "DENSITY", "", 0.0f, 100.0f, 0, 0, false, "反射の密度。本数と拡散が一緒に増える（Reflections と Diffusion）。", "Reflection density: number and diffusion together (Reflections and Diffusion)." },
            { "EARLY", "dB", -20.0f, 6.0f, 0, 1, false, "初期反射の量（Energy）。", "Early reflection level (Energy)." },
            { "ER SELECT", "", 1.0f, 16.0f, 0, 0, false, "初期反射のパターン（Variation）。", "Early reflection pattern (Variation)." },
            { "HF ROLLOFF", "Hz", 1000.0f, 20000.0f, 0, 0, true, "高域のロールオフ（High Cut）。", "High-frequency roll-off (High Cut)." },
            { "VLF CUT", "Hz", 20.0f, 200.0f, 0, 0, true, "超低域のカット（Low Cut）。", "Very-low-frequency cut (Low Cut)." } },
          { "HALL", "ROOM", "PLATE", "CHAMBER" },
          [] (int prog, const std::vector<float>& v, ParamList& o)
          { static const float e0[4] = { -8, -7, -5, -7 };
            o = { { "tailRT", v[0] }, { "predelay", v[1] }, { "size", 60 + 0.8f * v[2] }, { "taps", std::round (30 + 0.9f * v[3]) }, { "diffusion", 40 + 0.5f * v[3] },
                  { "energy", e0[std::clamp (prog, 0, 3)] + v[4] }, { "vari", std::round (v[5]) }, { "highcut", v[6] }, { "lowcut", v[7] } }; } },
    };
    return u;
}

inline const std::vector<PresetDef>& presets()
{
    static const std::vector<PresetDef> p {
        // ---------------- starting points ----------------
        { "Init — Room", 2, "初期値の部屋（6×8×3.2 m、しっくいの壁・木の床）。", "Default room (6 x 8 x 3.2 m, plaster walls, wooden floor).", { { "src", 0 } } },
        { "Init — Pattern", 2, "初期値のパターン。", "Default pattern.", { { "src", 1 } } },
        // ---------------- real spaces: image-source rooms ----------------
        { "Vocal Booth", 0, "2.2×2.6 m の吸音ブース。初回反射 2〜3 ms、すぐ消える。ドライなボーカルに「部屋の中にいる」最小限の空気を足す。",
          "A 2.2 x 2.6 m treated booth. First reflection at 2-3 ms, gone almost at once. The smallest bit of air for a dry vocal.",
          { { "src", 0 }, { "roomW", 2.2f }, { "roomD", 2.6f }, { "roomH", 2.3f }, { "wall", 4 }, { "floor", 5 }, { "order", 4 }, { "srcX", 0.5f }, { "srcY", 0.31f }, { "lisX", 0.5f }, { "lisY", 0.62f }, { "diffusion", 15 } } },
        { "Bedroom", 0, "3.6×4.2 m の生活空間。家具と布で中高域が柔らかい。宅録のアコギやボーカルの「家っぽさ」。",
          "A 3.6 x 4.2 m furnished room. Soft upper mids from fabric. The home-recording feel on guitar or vocal.",
          { { "src", 0 }, { "roomW", 3.6f }, { "roomD", 4.2f }, { "roomH", 2.4f }, { "wall", 3 }, { "floor", 5 }, { "order", 4 }, { "srcX", 0.39f }, { "srcY", 0.31f }, { "lisX", 0.61f }, { "lisY", 0.67f }, { "diffusion", 25 } } },
        { "Tiled Bathroom", 0, "1.8×2.6 m のタイル張り。硬い面だけで、反射が多く明るい。短いのに強い響き。",
          "A 1.8 x 2.6 m tiled room. Hard surfaces only: many bright reflections. Short but strong.",
          { { "src", 0 }, { "roomW", 1.8f }, { "roomD", 2.6f }, { "roomH", 2.4f }, { "wall", 0 }, { "floor", 0 }, { "order", 5 }, { "srcX", 0.33f }, { "srcY", 0.31f }, { "lisX", 0.61f }, { "lisY", 0.73f } } },
        { "Live Room (Wood)", 0, "7×9×3.6 m の木のライブルーム。初回反射 5〜10 ms。ドラムのアンビエンスや、生楽器の自然な距離感。",
          "A 7 x 9 x 3.6 m wooden live room. First reflections at 5-10 ms. Drum ambience and a natural distance for acoustic sources.",
          { { "src", 0 }, { "roomW", 7.0f }, { "roomD", 9.0f }, { "roomH", 3.6f }, { "wall", 3 }, { "floor", 3 }, { "order", 4 }, { "srcX", 0.46f }, { "srcY", 0.29f }, { "lisX", 0.54f }, { "lisY", 0.69f }, { "diffusion", 20 } } },
        { "Stone Drum Room", 0, "8×10×5 m の石の部屋。硬く明るく、スネアに当たると反射の粒がはっきり出る。",
          "An 8 x 10 x 5 m stone room. Hard and bright: each reflection is audible on a snare.",
          { { "src", 0 }, { "roomW", 8.0f }, { "roomD", 10.0f }, { "roomH", 5.0f }, { "wall", 1 }, { "floor", 3 }, { "order", 4 }, { "srcX", 0.5f }, { "srcY", 0.32f }, { "lisX", 0.42f }, { "lisY", 0.7f } } },
        { "Concrete Echo Chamber", 0, "4×6×3 m のコンクリートのエコーチェンバー。スピーカーとマイクを部屋に置く、スタジオの古典的な残響室。反射が密で明るい。",
          "A 4 x 6 x 3 m concrete echo chamber: the classic studio room with a speaker and a mic. Dense, bright reflections.",
          { { "src", 0 }, { "roomW", 4.0f }, { "roomD", 6.0f }, { "roomH", 3.0f }, { "wall", 1 }, { "floor", 1 }, { "order", 5 }, { "srcX", 0.2f }, { "srcY", 0.15f }, { "lisX", 0.8f }, { "lisY", 0.85f }, { "diffusion", 35 } } },
        { "Small Club", 0, "10×14×4 m のクラブ。しっくいの壁と木の床。ライブ録音の距離感。",
          "A 10 x 14 x 4 m club with plaster walls and a wooden floor. The distance of a live recording.",
          { { "src", 0 }, { "roomW", 10.0f }, { "roomD", 14.0f }, { "roomH", 4.0f }, { "wall", 2 }, { "floor", 3 }, { "order", 4 }, { "srcX", 0.5f }, { "srcY", 0.15f }, { "lisX", 0.55f }, { "lisY", 0.6f }, { "diffusion", 25 } } },
        { "Concert Hall", 0, "22×34×14 m のホール。客席が床の反射を吸う。初回反射 15〜30 ms、ERだけでも奥行きが出る。",
          "A 22 x 34 x 14 m hall. The seats absorb the floor bounce. First reflections at 15-30 ms; depth from the ER alone.",
          { { "src", 0 }, { "roomW", 22.0f }, { "roomD", 34.0f }, { "roomH", 14.0f }, { "wall", 3 }, { "floor", 6 }, { "order", 3 }, { "srcX", 0.5f }, { "srcY", 0.15f }, { "lisX", 0.59f }, { "lisY", 0.59f }, { "diffusion", 40 } } },
        { "Stone Chapel", 0, "12×26×12 m の石造り。反射が強く長く、減衰しにくい。",
          "A 12 x 26 x 12 m stone chapel. Strong, long reflections that hardly decay.",
          { { "src", 0 }, { "roomW", 12.0f }, { "roomD", 26.0f }, { "roomH", 12.0f }, { "wall", 1 }, { "floor", 1 }, { "order", 3 }, { "srcX", 0.5f }, { "srcY", 0.15f }, { "lisX", 0.62f }, { "lisY", 0.58f }, { "diffusion", 45 } } },

        // ---------------- classic units (PATTERN + COLOR, played from a faceplate) ----------------
        // panel values are mapped into the parameters by units()[unit].map; v holds the program's fixed parameters
        { "Steel Plate '50s", 1, "機械式の鉄板プレート。離散的なERがなく、0 ms から密な響きが立ち上がる。明るく、拡散100%に近い。ボーカル・スネアの定番。",
          "A mechanical steel plate. No discrete early reflections: a dense, bright build from 0 ms. The vocal and snare classic.",
          { { "src", 1 }, { "first", 1.0f }, { "length", 40 }, { "taps", 100 }, { "growth", 0.2f }, { "energy", -4 }, { "decay", -6 }, { "diffusion", 95 }, { "width", 120 } }, 0, 0, { 2.5f, 10 } },
        { "Digital Hall '80s", 1, "80年代の高級デジタル機のホール。まばらな初期の反射のあと、後ろに向かって密度と音量が増える（Shape／Spread 型の立ち上がり）。",
          "The hall of an 80s flagship unit. Sparse first reflections, then density and level grow towards the back (a Shape / Spread style build).",
          { { "src", 1 }, { "first", 18 }, { "taps", 40 }, { "energy", -8 }, { "damp", 6500 }, { "width", 130 }, { "bw", 15 }, { "bits", 20 }, { "wander", 30 } }, 1, 0, { 2.0f, 35, 8, 191, 142, 60 } },
        { "Digital Plate '80s", 1, "80年代の高級デジタル機のプレート。短いプリディレイ、高い拡散、なめらかな立ち上がり。帯域15 kHz前後・ゆっくりした揺らぎ。",
          "The plate of an 80s flagship digital unit. Short predelay, high diffusion, smooth build. About 15 kHz bandwidth and slow wander.",
          { { "src", 1 }, { "first", 2.0f }, { "taps", 70 }, { "energy", -6 }, { "damp", 9000 }, { "width", 110 }, { "bw", 15 }, { "bits", 20 }, { "wander", 25 } }, 1, 1, { 1.6f, 35, 0, 99, 51, 85 } },
        { "Digital Room '80s", 1, "同じ時代のルーム。初回反射 6 ms、50 ms で終わるまとまった響き。ドラムやギターを「部屋に置く」。",
          "The same era's room. First reflection at 6 ms, a compact 50 ms field. Puts drums or guitars in a room.",
          { { "src", 1 }, { "first", 6 }, { "taps", 36 }, { "energy", -7 }, { "damp", 8000 }, { "bw", 15 }, { "bits", 20 }, { "wander", 20 } }, 1, 2, { 0.8f, 35, 0, 85, 40, 50 } },
        { "Digital Chamber '80s", 1, "エコーチェンバーをデジタルで作ったもの。中くらいの密度と、ゆるい減衰。ボーカルに馴染む。",
          "An echo chamber made in digital. Medium density and a gentle decay. Sits well behind vocals.",
          { { "src", 1 }, { "first", 9 }, { "taps", 50 }, { "energy", -7 }, { "damp", 7000 }, { "width", 110 }, { "bw", 15 }, { "bits", 20 }, { "wander", 20 } }, 1, 3, { 1.4f, 35, 0, 113, 74, 70 } },
        { "Ambience '80s (Non-linear)", 1, "80年代初頭の英国製デジタル機の「アンビエンス」。20〜50 ms に密な反射が平らに並び、テールなしで音を太く・近く広げる。",
          "The 'ambience' of an early-80s British digital unit. A flat, dense cluster at 20-50 ms with no tail: thicker and wider, still close.",
          { { "src", 1 }, { "first", 2 }, { "taps", 80 }, { "growth", 0.0f }, { "energy", -2 }, { "decay", 0 }, { "diffusion", 75 }, { "bw", 18 }, { "bits", 16 } }, 2, 0, { 0, 45, 10000, 130 } },
        { "Gated '80s", 1, "ゲートリバーブ的なノンリニア。平らなまま 110 ms 続き、急に切れる。80年代スネアの音。",
          "Gated, non-linear. Flat for 110 ms, then cut. The 80s snare.",
          { { "src", 1 }, { "first", 3 }, { "taps", 70 }, { "growth", 0.0f }, { "energy", -1 }, { "decay", -2 }, { "diffusion", 70 }, { "bw", 18 }, { "bits", 16 } }, 2, 1, { 0, 110, 9000, 120 } },
        { "Reverse '80s", 1, "後ろほど大きくなるリバース型。Envelope をプラスにすると反射が「吸い込まれる」ように立ち上がる。",
          "Reverse type: louder towards the end. A positive Envelope makes the reflections swell in.",
          { { "src", 1 }, { "first", 10 }, { "taps", 60 }, { "growth", 0.4f }, { "energy", -5 }, { "decay", 18 }, { "diffusion", 60 }, { "bw", 16 }, { "bits", 16 } }, 2, 2, { 0, 180, 9000, 120 } },
        { "Room Simulator '80s", 1, "80年代のドイツ製ルームシミュレーター風。非常に密で自然な初期反射（Growth 2 = 実際の部屋の増え方）、帯域はやや狭い。",
          "In the manner of an 80s German room simulator. Very dense, natural early field (Growth 2 = how a real room fills up), slightly narrow band.",
          { { "src", 1 }, { "length", 70 }, { "taps", 90 }, { "growth", 2.0f }, { "decay", -16 }, { "diffusion", 55 }, { "bw", 16 }, { "bits", 18 } }, 3, 0, { 3.3f, 4, 0, 1.2f, 0.39f } },
        { "First-gen Digital '70s", 1, "70年代後半の第一世代デジタル。反射が少なく粒が見え、帯域 8 kHz・12 bit のざらつき。",
          "Late-70s first-generation digital. Few reflections you can count, 8 kHz bandwidth and 12-bit grain.",
          { { "src", 1 }, { "first", 12 }, { "length", 90 }, { "taps", 18 }, { "growth", 0.8f }, { "energy", -7 }, { "decay", -10 }, { "diffusion", 30 }, { "width", 90 }, { "bw", 8 }, { "bits", 12 }, { "wander", 10 } }, 4, 0, { 2.0f, 0, 0.4f } },
        { "Early Digital Hall '70s (Chorused)", 1, "70年代末のデジタルホール。帯域 10 kHz、ゆっくりした揺らぎ（コーラス）で反射がにじむ。暗く甘い。",
          "A late-70s digital hall. 10 kHz bandwidth and slow chorusing that smears the reflections. Dark and sweet.",
          { { "src", 1 }, { "predelay", 5 }, { "taps", 30 }, { "growth", 1.0f }, { "energy", -8 }, { "decay", -8 }, { "width", 130 }, { "bw", 10 }, { "bits", 16 } }, 5, 0, { 2.5f, 0.5f, 33, 3.5f, 3.6f } },
        { "Multi-FX ER '80s — Hall", 1, "80年代後半の普及型マルチエフェクターのERパターン（Hall）。反射は少なく規則的、拡散なし。ERを「パターン」で選ぶ時代の音。",
          "An ER pattern (Hall) of a late-80s budget multi-effects unit. Few, regular reflections, no diffusion. Picking the ER as a 'pattern'.",
          { { "src", 1 }, { "growth", 0.5f }, { "energy", -9 }, { "damp", 9000 }, { "width", 120 }, { "bw", 12 }, { "bits", 16 } }, 6, 0, { 10, 5.5f, 0, 1.5f, 19 } },
        { "Multi-FX ER '80s — Random", 1, "同じ機種の Random パターン。間隔も音量もばらばらで、ほぼ平ら。ディレイを並べたような人工的な響き。",
          "The same unit's Random pattern. Irregular spacing and level, nearly flat. An obviously artificial field.",
          { { "src", 1 }, { "growth", 0.0f }, { "energy", -8 }, { "damp", 10000 }, { "width", 140 }, { "bw", 12 }, { "bits", 16 }, { "vari", 7 } }, 6, 1, { 12.2f, 8, 0, 1, 16 } },
        { "Multi-FX ER '80s — Reverse", 1, "同じ機種の Reverse パターン。反射が後ろほど大きくなる。",
          "The same unit's Reverse pattern: the reflections grow towards the end.",
          { { "src", 1 }, { "growth", 0.3f }, { "energy", -7 }, { "damp", 9000 }, { "width", 120 }, { "bw", 12 }, { "bits", 16 }, { "vari", 3 } }, 6, 2, { 10, 7, 0, 2, 19 } },
        { "Multi-FX ER '80s — Plate", 1, "同じ機種の Plate パターン。0 ms 近くから反射が詰まり、短く明るい。",
          "The same unit's Plate pattern: packed reflections from almost 0 ms, short and bright.",
          { { "src", 1 }, { "growth", 0.2f }, { "energy", -6 }, { "damp", 12000 }, { "width", 120 }, { "bw", 12 }, { "bits", 16 } }, 6, 3, { 3, 4, 0, 6, 19 } },
        { "Stereo Room '82", 1, "80年代初頭の米国製シグナルプロセッサーの代表的なルーム。聴く位置（Position）で直接音との距離が変わり、ER の早さと量が動く。密で滑らか、高域はやや丸い。",
          "The signature room of an early-80s American signal processor. Position moves you away from the source: the ER comes sooner and louder. Dense and smooth with slightly rounded highs.",
          { { "src", 1 }, { "length", 70 }, { "taps", 50 }, { "growth", 1.3f }, { "decay", -10 }, { "width", 140 }, { "bw", 16 }, { "bits", 18 } }, 7, 0, { 0, 1.5f, 50, 0.5f, 70 } },
        { "Room '82", 1, "同じ機種のルーム。短くまとまった ER で、ドラムやギターに。", "The same unit's room: a short, compact ER for drums or guitars.",
          { { "src", 1 }, { "length", 45 }, { "taps", 40 }, { "growth", 1.5f }, { "decay", -14 }, { "width", 110 }, { "bw", 16 }, { "bits", 18 } }, 7, 1, { 0, 0.8f, 40, 0.45f, 60 } },
        { "High-Density Plate '82", 1, "同じ機種の高密度プレート。0 ms から非常に密に立ち上がる。", "The same unit's high-density plate: very dense from 0 ms.",
          { { "src", 1 }, { "length", 50 }, { "taps", 110 }, { "growth", 0.3f }, { "decay", -6 }, { "width", 120 }, { "bw", 16 }, { "bits", 18 } }, 7, 2, { 0, 1.8f, 50, 0.75f, 95 } },
        { "Modern Hall '08", 1, "2000年代の高級リバーブのホール。実際のホールのように自然で非常に密な ER、帯域の制限なし、ごくわずかな揺らぎ。",
          "The hall of a 2000s high-end reverb. A natural, very dense ER like a real hall, full bandwidth, the faintest movement.",
          { { "src", 1 }, { "first", 12 }, { "length", 120 }, { "growth", 1.8f }, { "decay", -12 }, { "damp", 9000 }, { "width", 125 }, { "wander", 15 } }, 8, 0, { 2.8f, 10, 50, 60, 0, 1, 12000, 40 } },
        { "Modern Room '08", 1, "同じ機種のルーム。短く自然で、ドライな素材を自然に部屋へ置く。", "The same unit's room: short and natural, puts dry sources in a room without colour.",
          { { "src", 1 }, { "first", 5 }, { "length", 55 }, { "growth", 1.6f }, { "decay", -16 }, { "damp", 10000 }, { "width", 110 }, { "wander", 10 } }, 8, 1, { 0.9f, 0, 45, 55, 0, 2, 14000, 40 } },
        { "Modern Plate '08", 1, "同じ機種のプレート。密で明るく、ボーカルに。", "The same unit's plate: dense and bright, for vocals.",
          { { "src", 1 }, { "first", 1 }, { "length", 45 }, { "growth", 0.4f }, { "decay", -7 }, { "damp", 12000 }, { "width", 120 }, { "wander", 10 } }, 8, 2, { 2.0f, 0, 40, 80, 0, 3, 15000, 40 } },
        { "Modern Chamber '08", 1, "同じ機種のチェンバー。中くらいの大きさで、ゆるやかに減衰。", "The same unit's chamber: medium size, gentle decay.",
          { { "src", 1 }, { "first", 7 }, { "length", 85 }, { "growth", 1.4f }, { "decay", -9 }, { "damp", 8500 }, { "width", 115 }, { "wander", 12 } }, 8, 3, { 1.6f, 5, 50, 60, 0, 4, 11000, 40 } },

    };
    return p;
}

struct LessonDef
{
    const char* titleJ; const char* titleE; const char* ja; const char* en;
    const char* preset;                                // preset to load first (nullptr = none)
    std::vector<std::pair<const char*, float>> v;      // then these values
};

// COLOR presets: digital eras. age() maps the current Bandwidth / Bits to 0 (modern, cool) .. 1 (oldest, warm).
struct ColorPreset { const char* name; const char* ja; const char* en; float bw, bits, wander; };
inline const std::vector<ColorPreset>& colorPresets()
{
    static const std::vector<ColorPreset> c {
        { "Clean / Modern", "帯域・ビットの制限なし。今のプラグインと同じ。", "No band or bit limit: like today's plug-ins.", 20, 24, 0 },
        { "High-end '08", "制限なし、わずかな揺らぎ（2000年代の高級機）。", "No limits, a faint movement (2000s high-end).", 20, 24, 15 },
        { "Flagship '80s", "帯域 15 kHz・20 bit 相当、ゆっくり揺れる（80年代の高級機）。", "15 kHz band, about 20 bits, slow wander (80s flagship).", 15, 20, 25 },
        { "Early '80s 16-bit", "帯域 16 kHz・16 bit（80年代初頭の米英の機種）。", "16 kHz band, 16 bits (early-80s units).", 16, 16, 0 },
        { "Budget late '80s", "帯域 12 kHz・16 bit（80年代後半の普及型）。", "12 kHz band, 16 bits (late-80s budget units).", 12, 16, 0 },
        { "Late '70s Chorused", "帯域 10 kHz・16 bit・大きく揺れる（70年代末のホール）。", "10 kHz band, 16 bits, strong chorusing (late-70s hall).", 10, 16, 60 },
        { "First-gen '70s", "帯域 8 kHz・12 bit のざらつき（第一世代）。", "8 kHz band, 12-bit grain (first generation).", 8, 12, 10 },
        { "Lo-fi Sampler", "帯域 6 kHz・10 bit。明らかに荒い、効果用。", "6 kHz band, 10 bits: clearly rough, as an effect.", 6, 10, 0 },
    };
    return c;
}
inline float colorAge (float bwKHz, float bits)
{
    const float a = (20.0f - std::min (20.0f, bwKHz)) / 14.0f, b = (24.0f - std::min (24.0f, bits)) / 14.0f;
    return std::min (1.0f, std::max (0.0f, 0.6f * a + 0.4f * b));
}
inline juce::Colour colorAgeColour (float age)          // cool blue -> teal -> amber -> warm red-brown
{
    const juce::Colour stops[] = { juce::Colour (0xff4a86d8), juce::Colour (0xff3fb2a6), juce::Colour (0xffd9a03a), juce::Colour (0xffd0602e), juce::Colour (0xffa8452a) };
    const float x = std::min (0.999f, std::max (0.0f, age)) * 4; const int i = (int) x;
    return stops[i].interpolatedWith (stops[i + 1], x - (float) i);
}
inline const char* colorEra (float age, bool ja)
{
    if (age < 0.05f) return ja ? "現代" : "modern";
    if (age < 0.30f) return ja ? "80年代の高級機" : "80s flagship";
    if (age < 0.55f) return ja ? "80年代" : "1980s";
    if (age < 0.80f) return ja ? "70年代末" : "late 1970s";
    return ja ? "第一世代・ローファイ" : "first generation / lo-fi";
}

inline int presetIndex (const char* name)
{
    if (name == nullptr) return -1;
    const auto& P = presets();
    for (size_t i = 0; i < P.size(); ++i) if (std::string (P[i].name) == name) return (int) i;
    return -1;
}

inline const std::vector<LessonDef>& lessons()
{
    static const std::vector<LessonDef> l {
        { "1. 直接音とERのバランス", "1. Direct sound and ER",
          "Mix 50% は「直接音 1：ER は部屋のとおり」です。0% で直接音だけ、100% で ER だけ。まず 50% と 100% を切り替えて、ERだけの音と、直接音に混ざったときの「部屋の中にいる感じ」を比べます。",
          "Mix 50% plays the direct sound at unity with the ER at the room's own level. 0% is dry, 100% is ER only. Switch between 50% and 100% to hear the ER alone and the 'in the room' feel when it is mixed in.",
          "Live Room (Wood)", { { "mix", 50 } } },
        { "2. First（ITDG）で距離と大きさ", "2. First (ITDG): distance and size",
          "PATTERN の First を 2 ms → 20 ms に動かします。直接音から最初の反射までの空白（ITDG）で、脳は壁までの距離と部屋の大きさを推定します。短いと狭く近く、長いと広く奥に聞こえます。",
          "Move First from 2 ms to 20 ms. The gap between the direct sound and the first reflection (ITDG) tells the brain how far the walls are. Short = small and close, long = big and deep.",
          nullptr, { { "src", 1 }, { "first", 2 }, { "length", 40 }, { "taps", 24 }, { "energy", -8 }, { "decay", -12 }, { "mix", 50 } } },
        { "3. 1 ms 帯はコムフィルター", "3. Around 1 ms: comb filtering",
          "反射 4 本、First 1 ms。反射は「音」として聞こえず、直接音と干渉して櫛形の音色変化になります。First を 1 → 5 → 15 ms と上げ、音色の変化が「響き」に変わる境目を探します。",
          "Four reflections, First 1 ms. They are not heard as reflections but as a comb-filter colour. Raise First 1 -> 5 -> 15 ms and find where colour turns into space.",
          nullptr, { { "src", 1 }, { "first", 1 }, { "length", 9 }, { "taps", 4 }, { "growth", 0 }, { "energy", -3 }, { "decay", -3 }, { "damp", 16000 }, { "width", 0 }, { "mix", 50 } } },
        { "4. 先行音効果", "4. The precedence effect",
          "Width 150% で反射を左右に強く振っても、音像は直接音の位置（中央）に残ります。10〜30 ms の反射は方向ではなく「広がり」として聞こえます。First を 50 ms 以上にすると、反射が別の音（エコー）として分離し始めます。",
          "Even with Width at 150%, the image stays where the direct sound is. Reflections at 10-30 ms add width, not direction. Push First beyond 50 ms and they split off as echoes.",
          nullptr, { { "src", 1 }, { "first", 15 }, { "length", 40 }, { "taps", 6 }, { "growth", 0 }, { "energy", -4 }, { "decay", -6 }, { "width", 150 }, { "mix", 50 } } },
        { "5. Density と Diffusion", "5. Density and Diffusion",
          "反射 8 本・拡散 0% では、一つずつの反射が聞こえて金属的です。Reflections を 80 本に、次に Diffusion を 70% に上げます。本数を増やすのと、拡散で反射をにじませるのは似て非なる操作です。",
          "Eight reflections and no diffusion: each one is audible and metallic. Raise Reflections to 80, then Diffusion to 70%. More reflections and smearing them are not the same thing.",
          nullptr, { { "src", 1 }, { "first", 8 }, { "length", 70 }, { "taps", 8 }, { "growth", 0.5f }, { "energy", -6 }, { "decay", -10 }, { "diffusion", 0 }, { "mix", 50 } } },
        { "6. Envelope：減衰・平ら・ビルド", "6. Envelope: decay, flat, build",
          "Envelope は ER の終わりまでの音量変化です。−30 dB で自然な部屋、0 dB でノンリニア（平ら）、+18 dB でリバース型。Growth（後半に反射が集まる度合い）と組み合わせると、ビンテージ機のさまざまな立ち上がりが作れます。",
          "Envelope is the level change across the ER. -30 dB = a natural room, 0 dB = non-linear (flat), +18 dB = reverse. Combined with Growth it gives the many build-ups of vintage units.",
          nullptr, { { "src", 1 }, { "first", 5 }, { "length", 120 }, { "taps", 60 }, { "growth", 0.5f }, { "energy", -5 }, { "decay", -30 }, { "diffusion", 60 }, { "mix", 50 } } },
        { "7. 材質と Damping", "7. Materials and damping",
          "同じ部屋の壁を「タイル」→「カーテン」に替えます。反射の数は同じでも、吸音で音量と高域が下がります。エコーグラムの後半の色（高域）と、Sabine の RT60 の読み取り値を見比べます。",
          "Change the walls of the same room from Tile to Curtain. The same reflections, but absorption lowers their level and treble. Compare the late part of the echogram and the Sabine RT60.",
          nullptr, { { "src", 0 }, { "roomW", 5 }, { "roomD", 6 }, { "roomH", 3 }, { "wall", 0 }, { "floor", 0 }, { "order", 4 }, { "mix", 50 } } },
        { "8. 音源とリスナーの位置", "8. Source and listener position",
          "部屋の図で ▲（音源）と ●（リスナー）をドラッグします。壁に近づけると初回反射が早く強くなり、部屋の中央では反射が遅れて均等になります。マイク位置を決めるときと同じ考え方です。",
          "Drag the triangle (source) and the dot (listener) in the room view. Near a wall the first reflection is early and strong; in the middle they arrive later and evenly. The same thinking as placing a mic.",
          "Live Room (Wood)", { { "mix", 50 } } },
        { "9. Width とモノ互換", "9. Width and mono",
          "Width を 0 → 150% に。広げるほど包まれますが、モノにすると左右の反射が打ち消し合ったり、櫛形の音色が出ます。100% 前後が実用の上限の目安です。",
          "Width from 0 to 150%. Wider is more enveloping, but in mono the reflections can cancel or comb. Around 100% is a practical ceiling.",
          nullptr, { { "src", 1 }, { "first", 6 }, { "length", 50 }, { "taps", 30 }, { "energy", -6 }, { "width", 0 }, { "mix", 50 } } },
        { "10. ビンテージ・デジタルの色", "10. The colour of vintage digital",
          "Bandwidth（帯域）、Bits（量子化）、Wander（タップの揺らぎ）は昔のデジタル機の個性です。8 kHz・12 bit で第一世代、15 kHz・20 bit・少しの揺らぎで80年代の高級機の手触りになります。",
          "Bandwidth, Bits and Wander are what made old digital units sound the way they do. 8 kHz / 12 bit for the first generation; 15 kHz / 20 bit with a little wander for an 80s flagship.",
          "First-gen Digital '70s", { { "mix", 50 } } },
        { "11. IR から ER を作る", "11. Making an ER from an IR",
          "LOAD IR で手持ちの IR を読み込むと、反射を拾ってタップにします（IR Taps）。Convolution はそのままの ER を鳴らす答え合わせ用です。Fit → Pattern で、9 つのパラメーターに翻訳して編集できる形にします。紫がターゲット、自作が上に重なります。",
          "LOAD IR picks the reflections of your IR and turns them into taps (IR Taps). Convolution plays the ER as it is, for reference. Fit -> Pattern translates it into the nine parameters so you can edit it. Violet is the target.",
          nullptr, { { "src", 2 }, { "mix", 50 } } },
        { "12. ER とテールの関係", "12. ER and tail",
          "Tail Preview をオンにすると、ER を入力にした簡易テールが鳴ります（あとで作るテール用プラグインの試作）。ERの形を変えると、テールの立ち上がり方も変わることを確認します。",
          "Turn Tail Preview on: a simple tail fed by the ER (a sketch of the tail plug-in to come). Change the ER and hear how the tail's onset changes with it.",
          "Live Room (Wood)", { { "tail", 1 }, { "tailRT", 1.6f }, { "tailLvl", -8 }, { "mix", 50 } } },
        { "13. 実機パネルと中身", "13. The faceplate and what is inside",
          "80年代の高級機のホールをパネルで操作します。SHAPE を動かすと Envelope と Growth が、SPREAD を動かすと Length が変わります。下の PATTERN の値と、エコーグラムの破線（変更前）を見比べ、実機のつまみが ER のどこを動かしているかを確かめます。",
          "Play the 80s flagship hall from its faceplate. SHAPE moves Envelope and Growth, SPREAD moves Length. Compare the PATTERN values below and the dashed line (before the change) in the echogram to see what each hardware control really moves.",
          "Digital Hall '80s", { { "mix", 50 } } },
        { "14. スペクトログラムとウォーターフォール", "14. Spectrogram and waterfall",
          "表示を SPECTRO に切り替えると、時間（横）と周波数（縦）で ER のエネルギーが見えます。Damping を下げると後ろほど上の帯域が暗くなり、Bandwidth を下げると上が一律に切れます。WATERFALL は同じ情報を、時間をずらしたスペクトルの重なりで見せます（後ろの山ほど遅い時刻）。",
          "Switch the view to SPECTRO to see the ER's energy over time (across) and frequency (up). Lower Damping darkens the top more towards the end; lower Bandwidth cuts the top evenly. WATERFALL shows the same as spectra stacked in time (further back = later).",
          "Concrete Echo Chamber", { { "mix", 50 } } },
    };
    return l;
}
