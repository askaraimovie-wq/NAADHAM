#include "DistrhoUI.hpp"
#include <cmath>
#include <cstring>

START_NAMESPACE_DISTRHO

namespace {

static constexpr float kPi = 3.14159265358979323846f;

struct RGB { int r, g, b; };

struct ThemePalette {
    const char* name;
    RGB bg;
    RGB panel;
    RGB ink;
    RGB inkSoft;
    RGB accent;
    RGB keyWhite;
    RGB keyBlack;
};

static constexpr ThemePalette kThemes[4] = {
    // 0: PAPER SKETCH (Default)
    { "PAPER SKETCH", {245, 239, 224}, {251, 247, 236}, {36, 33, 28},   {115, 108, 96},  {184, 138, 56}, {253, 250, 242}, {44, 40, 35} },
    // 1: TEMPLE WOOD
    { "TEMPLE WOOD",  {38, 27, 20},    {52, 38, 28},    {242, 228, 202},{166, 146, 118}, {214, 158, 68}, {235, 220, 195}, {30, 20, 15} },
    // 2: DARK STUDIO
    { "DARK STUDIO",  {20, 23, 28},    {30, 34, 42},    {232, 236, 242},{140, 148, 162}, {226, 168, 72}, {225, 230, 238}, {22, 25, 31} },
    // 3: PALM LEAF
    { "PALM LEAF",    {232, 221, 189}, {240, 231, 204}, {62, 42, 24},   {126, 98, 66},   {168, 58, 42},  {246, 239, 218}, {68, 46, 28} }
};

static const char* kInstNames[kInstCount] = {
    "CARNATIC VENU", "BASS BANSURI", "TAMIL FOLK",
    "BARI NADASWARAM", "TIMIRI NADASWARAM", "ROYAL SHEHNAI"
};

static const char* kInstTabs[kInstCount] = {
    "VENU", "BANSURI", "FOLK", "BARI", "TIMIRI", "SHEHNAI"
};

static const char* kShrutiNames[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

struct RectF {
    float x, y, w, h;
    bool contains(float px, float py) const {
        return px >= x && px <= (x + w) && py >= y && py <= (y + h);
    }
};

struct KnobDef {
    int paramIdx;
    float cx, cy, r;
    const char* label;
    bool isDiscrete;
    float minVal, maxVal;
};

static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

// Built-in Architectural Vector Stroke Font (100% OS-independent, Paper-Sketch Aesthetic)
// Coordinates on 0..4 (x) by 0..6 (y), -1 = pen up
static const char* getGlyphStrokes(char c) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    switch (c) {
        case 'A': return "06 20 46 | 14 34";
        case 'B': return "06 00 30 41 42 33 03 | 33 44 45 36 06";
        case 'C': return "41 30 10 01 05 16 36 45";
        case 'D': return "06 00 20 41 45 26 06";
        case 'E': return "40 00 06 46 | 03 33";
        case 'F': return "40 00 06 | 03 33";
        case 'G': return "41 30 10 01 05 16 36 45 43 23";
        case 'H': return "00 06 | 40 46 | 03 43";
        case 'I': return "10 30 | 20 26 | 16 36";
        case 'J': return "10 40 | 30 35 26 16 05";
        case 'K': return "00 06 | 40 03 46";
        case 'L': return "00 06 46";
        case 'M': return "06 00 23 40 46";
        case 'N': return "06 00 46 40";
        case 'O': return "10 30 41 45 36 16 05 01 10";
        case 'P': return "06 00 30 41 42 33 03";
        case 'Q': return "10 30 41 44 36 16 05 01 10 | 24 46";
        case 'R': return "06 00 30 41 42 33 03 | 23 46";
        case 'S': return "41 30 10 01 02 13 33 44 45 36 16 05";
        case 'T': return "00 40 | 20 26";
        case 'U': return "00 05 16 36 45 40";
        case 'V': return "00 26 40";
        case 'W': return "00 06 23 46 40";
        case 'X': return "00 46 | 40 06";
        case 'Y': return "00 23 40 | 23 26";
        case 'Z': return "00 40 06 46";
        case '0': return "10 30 41 45 36 16 05 01 10 | 05 41";
        case '1': return "11 20 26 | 16 36";
        case '2': return "01 10 30 41 42 06 46";
        case '3': return "01 10 30 41 42 23 44 45 36 16 05";
        case '4': return "36 30 04 44";
        case '5': return "40 00 02 32 43 45 36 16 05";
        case '6': return "30 10 01 05 16 36 45 44 33 03";
        case '7': return "00 40 16";
        case '8': return "13 02 01 10 30 41 42 33 13 04 05 16 36 45 44 33";
        case '9': return "43 13 02 01 10 30 41 45 36 16";
        case '.': return "25 26";
        case ':': return "21 22 | 24 25";
        case '-': return "13 33";
        case '/': return "06 40";
        case '<': return "31 13 35";
        case '>': return "11 33 15";
        case '&': return "46 12 11 20 31 13 04 05 16 36 44";
        case '#': return "10 16 | 30 36 | 02 42 | 04 44";
        default:  return "";
    }
}

} // namespace

class NaadhamUI : public UI {
public:
    NaadhamUI()
        : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        for (int i = 0; i < kParamCount; ++i) fParams[i] = 0.f;
        fParams[kParamInstrument] = 3.f;
        fParams[kParamPressure]   = 0.78f;
        fParams[kParamChiffBuzz]  = 0.52f;
        fParams[kParamOverblow]   = 0.48f;
        fParams[kParamJaaru]      = 0.46f;
        fParams[kParamKampita]    = 0.42f;
        fParams[kParamGlide]      = 0.32f;
        fParams[kParamLegato]     = 1.0f;
        fParams[kParamResonance]  = 0.72f;
        fParams[kParamWarmth]     = 0.48f;
        fParams[kParamOttuOn]     = 0.0f;
        fParams[kParamShruti]     = 0.0f;
        fParams[kParamHall]       = 0.42f;
        fParams[kParamMix]        = 0.78f;
        fParams[kParamModWheel]   = 0.85f;
        std::memset(fWaveHist, 0, sizeof(fWaveHist));
        initLayout();
    }

protected:
    void parameterChanged(uint32_t index, float value) override {
        if (index >= kParamCount) return;
        fParams[index] = value;
        if (index == kParamAudioLevel) {
            fWaveHist[fWaveIdx] = value;
            fWaveIdx = (fWaveIdx + 1) & 63;
        }
        repaint();
    }

    void programLoaded(uint32_t index) override {
        if (index < kInstCount) {
            fParams[kParamInstrument] = static_cast<float>(index);
            repaint();
        }
    }

    void uiIdle() override {
        fAnimPhase += 0.14f;
        if (fAnimPhase > 1000.f) fAnimPhase -= 1000.f;
        if (fParams[kParamAudioLevel] > 0.005f || fParams[kParamOttuOn] > 0.5f) {
            repaint();
        }
    }

    void onNanoDisplay() override {
        const ThemePalette& th = kThemes[fTheme];
        const int inst = static_cast<int>(clampf(std::round(fParams[kParamInstrument]), 0.f, 5.f));
        const bool isReed = (inst >= 3);

        // Background + Outer Frame
        beginPath();
        rect(0, 0, 960, 540);
        fillColor(th.bg.r, th.bg.g, th.bg.b, 255);
        fill();

        drawSketchBox(10, 10, 940, 520, 6.f, th.panel, th.ink, 2.0f, false);

        // === 1. HEADER BAR ===
        // N6 Square Badge
        drawSketchBox(24, 20, 44, 42, 4.f, th.panel, th.ink, 1.8f, true);
        drawText("N6", 46, 41, 2.6f, th.ink, 0, 2.0f);
        drawText("NOISE", 78, 33, 1.85f, th.ink, -1, 1.6f);
        drawText("MU6IX", 78, 51, 1.85f, th.ink, -1, 1.6f);

        // Center Title + Mode Buttons
        drawText("N6 NAADHAM", 425, 29, 2.35f, th.ink, 0, 2.0f);
        drawText("V1.0.0", 522, 31, 1.35f, th.inkSoft, -1, 1.3f);

        drawButton(fBtnFlutes, "FLUTES", !isReed, th);
        drawButton(fBtnNadaswaram, "NADASWARAM", isReed, th);

        // Right Preset + Theme Controls
        drawSketchBox(688, 22, 248, 22, 4.f, th.panel, th.ink, 1.4f, true);
        drawText("<", 701, 33, 1.4f, th.ink, 0, 1.5f);
        drawText(kInstNames[inst], 812, 33, 1.35f, th.ink, 0, 1.4f);
        drawText(">", 923, 33, 1.4f, th.ink, 0, 1.5f);

        drawText("THEME:", 728, 56, 1.25f, th.inkSoft, -1, 1.2f);
        drawText(th.name, 796, 56, 1.3f, th.accent, -1, 1.4f);
        beginPath();
        moveTo(796, 63); lineTo(925, 63);
        strokeColor(th.accent.r, th.accent.g, th.accent.b, 200);
        strokeWidth(1.2f);
        stroke();

        // === 2. CENTRAL VISUAL STAGE ===
        drawSketchBox(24, 76, 912, 194, 5.f, th.panel, th.ink, 1.6f, true);

        // Live Acoustic Breath / Audio Waveform
        drawLiveWaveform(40, 166, 880, th);

        // Sketched Flute & Nadaswaram Illustrations
        drawFluteSketch(265, 134, !isReed, th);
        drawNadaswaramSketch(385, 188, isReed, th);

        // 6 Instrument Quick Tabs at bottom of stage
        for (int i = 0; i < kInstCount; ++i) {
            drawButton(fInstTabRects[i], kInstTabs[i], (i == inst), th);
        }

        // === 3. FOUR CONTROL MODULES ===
        drawSketchBox(24,  282, 220, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("BREATH & REED", 134, 298, 1.55f, th.ink, 0, 1.5f);

        drawSketchBox(254, 282, 232, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("GAMAKAM", 370, 298, 1.55f, th.ink, 0, 1.5f);

        drawSketchBox(496, 282, 214, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("WOOD BODY", 603, 298, 1.55f, th.ink, 0, 1.5f);

        drawSketchBox(720, 282, 216, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("OTTU & SPACE", 828, 298, 1.55f, th.ink, 0, 1.5f);

        // Formant EQ Curve inside WOOD BODY
        drawFormantCurve(508, 322, 74, 56, isReed, th);
        drawText("FORMANT", 545, 396, 1.15f, th.inkSoft, 0, 1.1f);

        // Draw All Rotary Knobs
        for (int i = 0; i < kKnobCount; ++i) {
            const KnobDef& k = fKnobs[i];
            const char* lbl = k.label;
            if (k.paramIdx == kParamChiffBuzz) lbl = isReed ? "BUZZ" : "CHIFF";
            const float norm = (fParams[k.paramIdx] - k.minVal) / (k.maxVal - k.minVal);
            drawKnob(k.cx, k.cy, k.r, clampf(norm, 0.f, 1.f), lbl, k.paramIdx == kParamShruti, th);
        }

        // Legato & Ottu Toggle Switches
        drawToggle(fToggleLegato, "LEGATO", fParams[kParamLegato] >= 0.5f, th);
        drawToggle(fToggleOttu,   "OTTU",   fParams[kParamOttuOn] >= 0.5f, th);

        // === 4. BOTTOM PERFORMANCE STRIP (Pitch / Mod Wheels + 2-Octave Keyboard) ===
        drawWheel(fWheelPitch, 0.5f, "PITCH", th);
        drawWheel(fWheelMod, fParams[kParamModWheel], "MOD", th);
        drawKeyboard(126, 434, 810, 84, th);
    }

    bool onMouse(const MouseEvent& ev) override {
        if (ev.button != 1) return false;
        const float mx = static_cast<float>(ev.pos.getX());
        const float my = static_cast<float>(ev.pos.getY());

        if (!ev.press) {
            if (fDragKnob >= 0) {
                editParameter(fKnobs[fDragKnob].paramIdx, false);
                fDragKnob = -1;
            }
            if (fDragModWheel) {
                editParameter(kParamModWheel, false);
                fDragModWheel = false;
            }
            if (fActiveKeyNote >= 0) {
                sendNote(0, static_cast<uint8_t>(fActiveKeyNote), 0);
                fActiveKeyNote = -1;
                repaint();
            }
            return true;
        }

        // Mode Switch Buttons
        if (fBtnFlutes.contains(mx, my)) {
            if (fParams[kParamInstrument] >= 3.f) selectInstrument(0);
            return true;
        }
        if (fBtnNadaswaram.contains(mx, my)) {
            if (fParams[kParamInstrument] < 3.f) selectInstrument(3);
            return true;
        }

        // Preset Prev / Next Arrows
        if (fBtnPresetPrev.contains(mx, my)) {
            int cur = static_cast<int>(std::round(fParams[kParamInstrument]));
            selectInstrument((cur + kInstCount - 1) % kInstCount);
            return true;
        }
        if (fBtnPresetNext.contains(mx, my)) {
            int cur = static_cast<int>(std::round(fParams[kParamInstrument]));
            selectInstrument((cur + 1) % kInstCount);
            return true;
        }

        // Theme Switcher
        if (fBtnTheme.contains(mx, my)) {
            fTheme = (fTheme + 1) % 4;
            repaint();
            return true;
        }

        // 6 Instrument Quick Tabs
        for (int i = 0; i < kInstCount; ++i) {
            if (fInstTabRects[i].contains(mx, my)) {
                selectInstrument(i);
                return true;
            }
        }

        // Toggles
        if (fToggleLegato.contains(mx, my)) {
            const float nv = (fParams[kParamLegato] >= 0.5f) ? 0.f : 1.f;
            setParamFromUI(kParamLegato, nv);
            return true;
        }
        if (fToggleOttu.contains(mx, my)) {
            const float nv = (fParams[kParamOttuOn] >= 0.5f) ? 0.f : 1.f;
            setParamFromUI(kParamOttuOn, nv);
            return true;
        }

        // Mod Wheel Drag
        if (fWheelMod.contains(mx, my)) {
            fDragModWheel = true;
            editParameter(kParamModWheel, true);
            const float nv = clampf(1.f - (my - fWheelMod.y) / fWheelMod.h, 0.f, 1.f);
            fParams[kParamModWheel] = nv;
            setParameterValue(kParamModWheel, nv);
            repaint();
            return true;
        }

        // Knobs Hit Test
        for (int i = 0; i < kKnobCount; ++i) {
            const float dx = mx - fKnobs[i].cx;
            const float dy = my - fKnobs[i].cy;
            if (dx * dx + dy * dy <= (fKnobs[i].r + 8.f) * (fKnobs[i].r + 8.f)) {
                fDragKnob = i;
                fDragStartY = my;
                fDragStartVal = fParams[fKnobs[i].paramIdx];
                editParameter(fKnobs[i].paramIdx, true);
                return true;
            }
        }

        // Playable 2-Octave Keyboard (C3 = 48 .. B4 = 71)
        const int note = hitTestKeyboard(mx, my, 126, 434, 810, 84);
        if (note >= 0) {
            fActiveKeyNote = note;
            sendNote(0, static_cast<uint8_t>(note), 104);
            repaint();
            return true;
        }

        return false;
    }

    bool onMotion(const MotionEvent& ev) override {
        const float my = static_cast<float>(ev.pos.getY());
        if (fDragKnob >= 0) {
            const KnobDef& k = fKnobs[fDragKnob];
            const float delta = (fDragStartY - my) / 130.f;
            float nv = clampf(fDragStartVal + delta * (k.maxVal - k.minVal), k.minVal, k.maxVal);
            if (k.isDiscrete) nv = std::round(nv);
            fParams[k.paramIdx] = nv;
            setParameterValue(k.paramIdx, nv);
            repaint();
            return true;
        }
        if (fDragModWheel) {
            const float nv = clampf(1.f - (my - fWheelMod.y) / fWheelMod.h, 0.f, 1.f);
            fParams[kParamModWheel] = nv;
            setParameterValue(kParamModWheel, nv);
            repaint();
            return true;
        }
        return false;
    }

    bool onScroll(const ScrollEvent& ev) override {
        const float mx = static_cast<float>(ev.pos.getX());
        const float my = static_cast<float>(ev.pos.getY());
        const float step = (ev.delta.getY() > 0.0) ? 0.05f : -0.05f;
        for (int i = 0; i < kKnobCount; ++i) {
            const KnobDef& k = fKnobs[i];
            const float dx = mx - k.cx;
            const float dy = my - k.cy;
            if (dx * dx + dy * dy <= (k.r + 8.f) * (k.r + 8.f)) {
                float nv = fParams[k.paramIdx] + (k.isDiscrete ? (step > 0 ? 1.f : -1.f) : step * (k.maxVal - k.minVal));
                nv = clampf(nv, k.minVal, k.maxVal);
                if (k.isDiscrete) nv = std::round(nv);
                setParamFromUI(k.paramIdx, nv);
                return true;
            }
        }
        return false;
    }

private:
    static constexpr int kKnobCount = 11;

    void initLayout() {
        fBtnFlutes     = { 344, 42, 108, 22 };
        fBtnNadaswaram = { 462, 42, 128, 22 };
        fBtnPresetPrev = { 688, 22, 30, 22 };
        fBtnPresetNext = { 906, 22, 30, 22 };
        fBtnTheme      = { 720, 46, 214, 22 };

        const float tabW = 86.f, tabGap = 6.f;
        const float startX = 480.f - (kInstCount * tabW + (kInstCount - 1) * tabGap) * 0.5f;
        for (int i = 0; i < kInstCount; ++i) {
            fInstTabRects[i] = { startX + i * (tabW + tabGap), 238.f, tabW, 24.f };
        }

        // Knobs: 3 in Breath&Reed, 3 in Gamakam, 2 in WoodBody, 3 in Ottu&Space
        fKnobs[0]  = { kParamPressure,  64,  352, 22, "PRESSURE", false, 0.f, 1.f };
        fKnobs[1]  = { kParamChiffBuzz, 134, 352, 22, "CHIFF",    false, 0.f, 1.f };
        fKnobs[2]  = { kParamOverblow,  204, 352, 22, "OVERBLOW", false, 0.f, 1.f };

        fKnobs[3]  = { kParamJaaru,     292, 352, 22, "JAARU",    false, 0.f, 1.f };
        fKnobs[4]  = { kParamKampita,   354, 352, 22, "KAMPITA",  false, 0.f, 1.f };
        fKnobs[5]  = { kParamGlide,     414, 352, 22, "GLIDE",    false, 0.f, 1.f };

        fKnobs[6]  = { kParamResonance, 616, 352, 21, "RESON",    false, 0.f, 1.f };
        fKnobs[7]  = { kParamWarmth,    676, 352, 21, "WARMTH",   false, 0.f, 1.f };

        fKnobs[8]  = { kParamShruti,    796, 352, 20, "SHRUTI",   true,  0.f, 11.f };
        fKnobs[9]  = { kParamHall,      850, 352, 20, "HALL",     false, 0.f, 1.f };
        fKnobs[10] = { kParamMix,       904, 352, 20, "MIX",      false, 0.f, 1.f };

        fToggleLegato = { 454, 336, 20, 34 };
        fToggleOttu   = { 736, 336, 20, 34 };

        fWheelPitch = { 30, 434, 32, 68 };
        fWheelMod   = { 76, 434, 32, 68 };
    }

    void selectInstrument(int idx) {
        setParamFromUI(kParamInstrument, static_cast<float>(idx));
    }

    void setParamFromUI(int idx, float val) {
        fParams[idx] = val;
        editParameter(idx, true);
        setParameterValue(idx, val);
        editParameter(idx, false);
        repaint();
    }

    void drawSketchBox(float x, float y, float w, float h, float r, RGB fillC, RGB inkC, float sw, bool doFill) {
        if (doFill) {
            beginPath();
            roundedRect(x, y, w, h, r);
            fillColor(fillC.r, fillC.g, fillC.b, 255);
            fill();
        }
        beginPath();
        roundedRect(x, y, w, h, r);
        strokeColor(inkC.r, inkC.g, inkC.b, 225);
        strokeWidth(sw);
        stroke();
        // Subtle second hand-drawn ink pass
        beginPath();
        roundedRect(x + 0.8f, y + 0.6f, w - 1.2f, h - 1.0f, r);
        strokeColor(inkC.r, inkC.g, inkC.b, 70);
        strokeWidth(0.9f);
        stroke();
    }

    void drawButton(const RectF& r, const char* label, bool active, const ThemePalette& th) {
        if (active) {
            beginPath();
            roundedRect(r.x, r.y, r.w, r.h, 3.5f);
            fillColor(th.accent.r, th.accent.g, th.accent.b, 58);
            fill();
        }
        drawSketchBox(r.x, r.y, r.w, r.h, 3.5f, th.panel, active ? th.accent : th.ink, active ? 1.9f : 1.3f, false);
        drawText(label, r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.32f, active ? th.ink : th.inkSoft, 0, active ? 1.5f : 1.2f);
    }

    void drawToggle(const RectF& r, const char* label, bool on, const ThemePalette& th) {
        drawSketchBox(r.x, r.y, r.w, r.h, 9.f, th.bg, on ? th.accent : th.ink, 1.5f, true);
        const float ky = on ? (r.y + 10.f) : (r.y + r.h - 10.f);
        beginPath();
        circle(r.x + r.w * 0.5f, ky, 6.5f);
        fillColor(on ? th.accent.r : th.inkSoft.r, on ? th.accent.g : th.inkSoft.g, on ? th.accent.b : th.inkSoft.b, 255);
        fill();
        drawText(label, r.x + r.w * 0.5f, r.y + r.h + 24.f, 1.15f, on ? th.ink : th.inkSoft, 0, 1.2f);
    }

    void drawKnob(float cx, float cy, float r, float norm, const char* label, bool showShruti, const ThemePalette& th) {
        // Outer sketch ring
        beginPath();
        circle(cx, cy, r);
        fillColor(th.bg.r, th.bg.g, th.bg.b, 255);
        fill();
        strokeColor(th.ink.r, th.ink.g, th.ink.b, 220);
        strokeWidth(1.6f);
        stroke();

        // Value arc (225 deg to -45 deg -> 135 deg to 405 deg in screen coords)
        const float startA = 135.f * kPi / 180.f;
        const float sweepA = 270.f * kPi / 180.f;
        const float endA   = startA + sweepA * norm;

        beginPath();
        for (int s = 0; s <= 24; ++s) {
            const float a = startA + (endA - startA) * (static_cast<float>(s) / 24.f);
            const float px = cx + std::cos(a) * (r + 4.f);
            const float py = cy + std::sin(a) * (r + 4.f);
            if (s == 0) moveTo(px, py); else lineTo(px, py);
        }
        strokeColor(th.accent.r, th.accent.g, th.accent.b, 235);
        s
