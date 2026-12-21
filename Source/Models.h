#pragma once
#include <cstdint>
#include <vector>

namespace tube
{
enum class CtlKind { Knob, Slider, Switch, Select };

/** One control on an amp's front panel. Ids map to the shared parameter pool:
    k1..k10 knobs, f1..f5 frequency knobs, s1..s10 sliders, w1..w6 switches, sel selector.
    Amps with a "skin" (faceplate drawing) place each control with x / y (fractions of the faceplate width / height,
    centre of the control) and d (size in pixels). x < 0 means "flow layout" (used by the generic panels). */
struct ControlSpec
{
    CtlKind kind;
    const char* id;
    const char* label;
    const char* items = "";     // Select / stepped knob: "a|b|c" (names shown while dragging)
    const char* freqId = "";    // Slider (flow layout only): optional sweep-frequency knob shown above
    float x = -1.0f, y = 0.0f, d = 40.0f;
    int lbl = 0;                // faceplate label: 0 above the control, 1 below, 2 none
    uint32_t lblCol = 0;        // faceplate label colour, 0 = skin default
};

/** A stored set of dial positions (plus cab / mic) that is loaded from the "Reference settings" menu. */
struct PresetSpec
{
    const char* name;
    const char* note;
    float k[10]; float f[5]; float s[10];
    int w[6]; int sel;
    int cab, mic;               // -1 = leave unchanged
    float micPos = -1.0f, micDist = -1.0f;   // 0..10, -1 = leave unchanged
};

struct AmpSpec
{
    const char* name;
    const char* brand;
    uint32_t bg, panel, accent, text;
    std::vector<ControlSpec> controls;
    int skin = 0;               // 0 generic panel, 1 M-Pulse faceplate, 2 M9 Carbine faceplate, 3 Big Block faceplate
    float aspect = 0.18f;       // faceplate height / width
    std::vector<PresetSpec> presets;
};

constexpr int kNumAmps = 7;

inline const AmpSpec& ampSpec (int i)
{
    using K = CtlKind;
    constexpr uint32_t W = 0xfff2f2f2;     // white label text on dark plates

    static const std::vector<AmpSpec> specs = {
        //----------------------------------------------------------------------------------------------- M-Pulse 600 (+ WalkAbout)
        { "M-Pulse 600 style", "MESA-STYLE  |  SIMUL-STATE BASS  (WALKABOUT-STYLE VOICING VIA PRESETS)", 0xff1a1a1c, 0xffd4d5d8, 0xff6a4fb3, 0xff1c1d20,
          {
            { K::Knob, "k1", "GAIN",      "", "", 0.143f, 0.72f, 38, 0, W }, { K::Knob, "k3", "BASS", "", "", 0.197f, 0.72f, 38, 0, W },
            { K::Knob, "k4", "MID",       "", "", 0.249f, 0.72f, 38, 0, W }, { K::Knob, "k5", "TREBLE", "", "", 0.303f, 0.72f, 38, 0, W },
            { K::Knob, "s1", "",  "", "", 0.396f, 0.30f, 34, 2 }, { K::Knob, "s2", "", "", "", 0.4485f, 0.30f, 34, 2 },
            { K::Knob, "s3", "",  "", "", 0.501f, 0.30f, 34, 2 }, { K::Knob, "s4", "", "", "", 0.5535f, 0.30f, 34, 2 },
            { K::Knob, "s5", "",  "", "", 0.606f, 0.30f, 34, 2 },
            { K::Knob, "f1", "40 Hz",  "", "", 0.396f,  0.72f, 34, 1 }, { K::Knob, "f2", "120 Hz", "", "", 0.4485f, 0.72f, 34, 1 },
            { K::Knob, "f3", "400 Hz", "", "", 0.501f,  0.72f, 34, 1 }, { K::Knob, "f4", "1.4 kHz", "", "", 0.5535f, 0.72f, 34, 1 },
            { K::Knob, "f5", "5 kHz",  "", "", 0.606f,  0.72f, 34, 1 },
            { K::Knob, "k8", "THRESHOLD", "", "", 0.697f, 0.72f, 36, 0, W }, { K::Knob, "k9", "RATIO", "", "", 0.751f, 0.72f, 36, 0, W },
            { K::Knob, "k7", "MAIN",      "", "", 0.804f, 0.72f, 36, 0, W }, { K::Knob, "k2", "SOLO",  "", "", 0.855f, 0.72f, 36, 0, W },
            { K::Switch, "w1", "ACTIVE", "", "", 0.084f, 0.72f }, { K::Switch, "w4", "EQ",   "", "", 0.352f, 0.50f },
            { K::Switch, "w5", "COMP",   "", "", 0.652f, 0.50f }, { K::Switch, "w6", "SOLO", "", "", 0.855f, 0.33f },
          },
          1, 0.185f,
          {
            { "Clip: M-Pulse 600 (dark, compressed)", "Fitted to the 600 clip: very dark top end, strong 45-110 Hz, scooped low-mids, light compression. Cab: classic 1x15 sealed, RE20-style mic. About 4 dB average band error.",
              { 3.2f, 5, 5.5f, 2.9f, 2.5f, 5, 5, 0.3f, 6.4f, 5 }, { 5, 5, 5, 5, 5 }, { 3.1f, 5.9f, 0.9f, 0, -3.1f, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 1, 0 }, 0, 9, 3, 4.4f, 1.8f },
            { "Clip: WalkAbout (Jazz Bass, fingers)", "WalkAbout-style voicing on the M-Pulse preamp: open and warm, natural dynamics, no compression. Cab: Subway 1x15, RE20-style mic. About 2.7 dB average band error.",
              { 6.1f, 5, 2.0f, 4.7f, 6.9f, 5, 5, 2, 3, 5 }, { 5, 5, 5, 5, 5 }, { -0.7f, 1.8f, 1.0f, -2.2f, 0.9f, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0 }, 0, 2, 3, 3.3f, 2.8f },
            { "Neutral", "Everything flat, EQ in, compressor out.",
              { 5, 5, 5, 5, 5, 5, 5, 2, 3, 5 }, { 5, 5, 5, 5, 5 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0 }, 0, -1, -1 },
          } },

        //----------------------------------------------------------------------------------------------- Big Block 750 (replaces the old WalkAbout slot)
        { "Big Block 750 style", "MESA-STYLE  |  8-STAGE TUBE PREAMP  |  SIMUL-STATE POWER", 0xff0d0d0e, 0xff17171a, 0xffc9ccd1, 0xfff2f2f2,
          {
            { K::Knob, "k2", "OVERDRIVE",  "", "", 0.213f, 0.72f, 44, 0, W }, { K::Knob, "k1", "GAIN",        "", "", 0.288f, 0.72f, 40, 0, W },
            { K::Knob, "k3", "BASS",       "", "", 0.365f, 0.72f, 40, 0, W }, { K::Knob, "k4", "PASSIVE-MID", "", "", 0.441f, 0.72f, 40, 0, W },
            { K::Knob, "k6", "ACTIVE-MID", "", "", 0.515f, 0.72f, 40, 0, W }, { K::Knob, "k8", "FREQUENCY",   "", "", 0.589f, 0.72f, 40, 0, W },
            { K::Knob, "k5", "TREBLE",     "", "", 0.662f, 0.72f, 40, 0, W }, { K::Knob, "k7", "MASTER",      "", "", 0.734f, 0.72f, 40, 0, W },
            { K::Knob, "k9", "O.D. MASTER", "", "", 0.800f, 0.72f, 44, 0, W },
            { K::Switch, "w1", "ACTIVE", "", "", 0.097f, 0.74f }, { K::Switch, "w6", "MUTE", "", "", 0.153f, 0.74f },
            { K::Switch, "w2", "OVERDRIVE", "", "", 0.868f, 0.72f },
          },
          3, 0.18f,
          {
            { "Clip: Big Block 750 (Thunderbird, pick)", "Fitted to the clip (overdrive off): passive mid down, active mid high with the frequency around 1 kHz, treble up for pick attack, strong low B. Cab: Powerhouse 6x10, SM57-style mic. About 2.3 dB average band error.",
              { 6.2f, 0, 5.9f, 1.3f, 6.6f, 9.5f, 6.5f, 3.9f, 5, 5 }, { 5, 5, 5, 5, 5 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0 }, 0, 15, 1, 3.3f, 3.6f },
            { "Overdrive on (grind)", "Starting point for the overdrive channel: moderate drive, O.D. Master set near the clean level.",
              { 5, 6, 5.5f, 4, 5, 6, 5, 5, 5, 5 }, { 5, 5, 5, 5, 5 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 1, 0, 1, 0, 0 }, 0, 15, 1 },
            { "Neutral", "Everything flat, overdrive off.",
              { 5, 0, 5, 5, 5, 5, 5, 5, 5, 5 }, { 5, 5, 5, 5, 5 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0 }, 0, -1, -1 },
          } },

        //----------------------------------------------------------------------------------------------- M9 Carbine
        { "M9 Carbine style", "MESA-STYLE  |  TRANS-CLASS BASS  (TUBE PREAMP, MOSFET POWER)", 0xff0b0b0c, 0xff1a1a1c, 0xffb98a4a, 0xffe9e4d8,
          {
            { K::Knob, "k1", "GAIN", "", "", 0.147f, 0.72f, 38 }, { K::Knob, "k3", "BASS", "", "", 0.201f, 0.72f, 38 },
            { K::Knob, "k4", "MID",  "", "", 0.253f, 0.72f, 38 }, { K::Knob, "k5", "TREBLE", "", "", 0.308f, 0.72f, 38 },
            { K::Slider, "s1", "33", "", "", 0.393f, 0.50f, 78, 1 },  { K::Slider, "s2", "66", "", "", 0.4198f, 0.50f, 78, 1 },
            { K::Slider, "s3", "132", "", "", 0.4466f, 0.50f, 78, 1 }, { K::Slider, "s4", "264", "", "", 0.4734f, 0.50f, 78, 1 },
            { K::Slider, "s5", "528", "", "", 0.5002f, 0.50f, 78, 1 }, { K::Slider, "s6", "1.1k", "", "", 0.527f, 0.50f, 78, 1 },
            { K::Slider, "s7", "2.1k", "", "", 0.5538f, 0.50f, 78, 1 }, { K::Slider, "s8", "4.2k", "", "", 0.5806f, 0.50f, 78, 1 },
            { K::Slider, "s9", "8.4k", "", "", 0.6074f, 0.50f, 78, 1 },
            { K::Knob, "k8", "THRESHOLD", "", "", 0.693f, 0.72f, 38 }, { K::Knob, "k9", "RATIO", "", "", 0.748f, 0.72f, 38 },
            { K::Knob, "sel", "VOICE", "1  Flat|2  Vintage|3  Scoop|4  Mid push|5  Bright", "", 0.800f, 0.72f, 38 },
            { K::Knob, "k7", "MASTER", "", "", 0.852f, 0.72f, 38 },
            { K::Switch, "w1", "ACTIVE", "", "", 0.083f, 0.72f }, { K::Switch, "w2", "DEEP", "", "", 0.201f, 0.30f },
            { K::Switch, "w4", "EQ", "", "", 0.352f, 0.50f },     { K::Switch, "w5", "COMP", "", "", 0.652f, 0.50f },
          },
          2, 0.19f,
          {
            { "Clip: Music Man, fingers + slap", "Fitted to the clip: lows kept to 45 Hz, mids pulled down around 1 kHz, highs lifted for slap, light compression. Cab: Powerhouse 4x10, SM57-style mic. About 1.4 dB average band error.",
              { 5.8f, 5, 6.5f, 3.9f, 5.4f, 5, 5, 0.6f, 3.2f, 5 }, { 5, 5, 5, 5, 5 }, { 1.7f, 4.8f, -2.4f, 0.9f, 1.2f, -3.0f, -1.8f, 1.2f, 1.3f, 0 }, { 0, 0, 0, 1, 1, 0 }, 0, 0, 1, 1.8f, 1.8f },
            { "Clip: 6x10 Powerhouse demo (fingers)", "Fitted to the demo: dark and tight, highs rolling off above 1 kHz. The clip is more compressed (crest 8 dB) than this reaches, so raise Ratio for more squash. Cab: Powerhouse 6x10, SM57-style mic. About 4 dB average band error.",
              { 4.9f, 5, 6.0f, 5.3f, 2.4f, 5, 5, 0.1f, 6.3f, 5 }, { 5, 5, 5, 5, 5 }, { 1.8f, 0.3f, 4.4f, 3.0f, 0, -0.6f, -4.4f, -1.2f, 0, 0 }, { 0, 0, 0, 1, 1, 0 }, 0, 15, 1, 3.7f, 3.9f },
            { "Neutral", "Everything flat, compressor out.",
              { 5, 5, 5, 5, 5, 5, 5, 2, 3, 5 }, { 5, 5, 5, 5, 5 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0, 0 }, 0, -1, -1 },
          } },

        //----------------------------------------------------------------------------------------------- unchanged generic panels
        { "LH500 style", "HARTKE-STYLE  |  TUBE PREAMP", 0xff0d0d0d, 0xff181818, 0xffd4202a, 0xfff2f2f2,
          { { K::Knob, "k2", "VOLUME" }, { K::Knob, "k3", "BASS" }, { K::Knob, "k4", "MID" }, { K::Knob, "k5", "TREBLE" },
            { K::Switch, "w1", "ACTIVE INPUT" }, { K::Switch, "w3", "BRIGHT" }, { K::Switch, "w5", "LIMITER" } } },

        { "HA3500 style", "HARTKE-STYLE  |  TUBE / SOLID STATE", 0xff8d8f92, 0xffb9bbbe, 0xffc8102e, 0xff111111,
          { { K::Knob, "k1", "PRE-AMP A  TUBE" }, { K::Knob, "k2", "PRE-AMP B  SOLID STATE" }, { K::Knob, "k8", "COMPRESSION" },
            { K::Knob, "k9", "CONTOUR LOW" }, { K::Knob, "k10", "CONTOUR HIGH" }, { K::Knob, "k7", "MASTER" },
            { K::Switch, "w1", "ACTIVE INPUT" }, { K::Switch, "w4", "EQ IN" },
            { K::Slider, "s1", "30" }, { K::Slider, "s2", "64" }, { K::Slider, "s3", "125" }, { K::Slider, "s4", "250" },
            { K::Slider, "s5", "500" }, { K::Slider, "s6", "1k" }, { K::Slider, "s7", "2k" }, { K::Slider, "s8", "3k" },
            { K::Slider, "s9", "5k" }, { K::Slider, "s10", "8k" } } },

        { "Shuttle 6.0 style", "GENZ BENZ-STYLE  |  TUBE PREAMP, CLASS D", 0xff17181b, 0xff25272c, 0xffe07a1f, 0xfff0f0f0,
          { { K::Knob, "k1", "GAIN" }, { K::Knob, "k2", "VOLUME" }, { K::Knob, "k3", "BASS" }, { K::Knob, "k4", "MID" },
            { K::Knob, "k6", "MID FREQ" }, { K::Knob, "k5", "TREBLE" },
            { K::Switch, "w1", "ACTIVE INPUT" }, { K::Switch, "w2", "LF BOOST" }, { K::Switch, "w3", "MID SCOOP" },
            { K::Switch, "w5", "HF ATTACK" }, { K::Switch, "w6", "MUTE" } } },

        { "Streamliner 900 style", "GENZ BENZ-STYLE  |  ALL-TUBE PREAMP", 0xff1a1510, 0xff2a2218, 0xffd9c27a, 0xfff2e8cc,
          { { K::Knob, "k1", "GAIN" }, { K::Knob, "k2", "VOLUME" }, { K::Knob, "k3", "BASS" }, { K::Knob, "k4", "MID" },
            { K::Select, "sel", "MID FREQ", "220 Hz|600 Hz|2.5 kHz" }, { K::Knob, "k5", "TREBLE" }, { K::Knob, "k7", "MASTER" },
            { K::Switch, "w1", "ACTIVE INPUT" }, { K::Switch, "w5", "HI GAIN" }, { K::Switch, "w6", "MUTE" } } },
    };
    return specs[(size_t) (i < 0 ? 0 : i >= kNumAmps ? kNumAmps - 1 : i)];
}
} // namespace tube
