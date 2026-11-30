#include "DistrhoUI.hpp"
#include <cmath>
#include <cstring>

START_NAMESPACE_DISTRHO

namespace {

static constexpr float kPi = 3.14159265358979323846f;
struct RGB { int r, g, b; };

struct ThemePalette {
    const char* name;
    RGB bg, panel, ink, inkSoft, accent, keyWhite, keyBlack;
};

static constexpr ThemePalette kThemes[4] = {
    { "PAPER SKETCH", {245,239,224}, {251,247,236}, {36,33,28},    {115,108,96},  {184,138,56}, {253,250,242}, {44,40,35} },
    { "TEMPLE WOOD",  {38,27,20},    {52,38,28},    {242,228,202}, {166,146,118}, {214,158,68}, {235,220,195}, {30,20,15} },
    { "DARK STUDIO",  {20,23,28},    {30,34,42},    {232,236,242}, {140,148,162}, {226,168,72}, {225,230,238}, {22,25,31} },
    { "PALM LEAF",    {232,221,189}, {240,231,204}, {62,42,24},    {126,98,66},   {168,58,42},  {246,239,218}, {68,46,28} }
};

static const char* kInstNames[kInstCount] = {
    "CARNATIC VENU", "BASS BANSURI", "TAMIL FOLK",
    "BARI NADASWARAM", "TIMIRI NADASWARAM", "ROYAL SHEHNAI"
};
static const char* kInstTabs[kInstCount] = { "VENU", "BANSURI", "FOLK", "BARI", "TIMIRI", "SHEHNAI" };
static const char* kShrutiNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };

struct RectF {
    float x, y, w, h;
    bool contains(float px, float py) const { return px >= x && px <= (x + w) && py >= y && py <= (y + h); }
};

struct KnobDef {
    int paramIdx;
    float cx, cy, r;
    const char* label;
    bool isDiscrete;
    float minVal, maxVal;
};

static inline float clampf(float v, float lo, float hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }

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
    NaadhamUI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT) {
        std::memset(fParams, 0, sizeof(fParams));
        std::memset(fWaveHist, 0, sizeof(fWaveHist));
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
        fParams[kParamHall]       = 0.42f;
        fParams[kParamMix]        = 0.78f;
        fParams[kParamModWheel]   = 0.85f;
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
        if (index < kInstCount) { fParams[kParamInstrument] = static_cast<float>(index); repaint(); }
    }

    void uiIdle() override {
        fAnimPhase += 0.14f;
        if (fAnimPhase > 1000.f) fAnimPhase -= 1000.f;
        if (fParams[kParamAudioLevel] > 0.005f || fParams[kParamOttuOn] > 0.5f) repaint();
    }

    void onNanoDisplay() override {
        const float scale = getScaleFactor() > 0.1f ? getScaleFactor() : 1.0f;
        const ThemePalette& th = kThemes[fTheme];
        const int inst = static_cast<int>(clampf(std::round(fParams[kParamInstrument]), 0.f, 5.f));
        const bool isReed = (inst >= 3);

        save();
        if (scale != 1.0f) this->scale(scale);

        beginPath(); rect(0, 0, 960, 540);
        fillColor(th.bg.r, th.bg.g, th.bg.b, 255); fill();
        drawSketchBox(10, 10, 940, 520, 6.f, th.panel, th.ink, 2.0f, false);

        // Header
        drawSketchBox(24, 20, 44, 42, 4.f, th.panel, th.ink, 1.8f, true);
        drawText("N6", 46, 41, 2.6f, th.ink, 0, 2.0f);
        drawText("NOISE", 78, 33, 1.85f, th.ink, -1, 1.6f);
        drawText("MU6IX", 78, 51, 1.85f, th.ink, -1, 1.6f);
        drawText("N6 NAADHAM", 425, 29, 2.35f, th.ink, 0, 2.0f);
        drawText("V1.0.1", 522, 31, 1.35f, th.inkSoft, -1, 1.3f);

        drawButton(fBtnFlutes, "FLUTES", !isReed, th);
        drawButton(fBtnNadaswaram, "NADASWARAM", isReed, th);

        drawSketchBox(688, 22, 248, 22, 4.f, th.panel, th.ink, 1.4f, true);
        drawText("<", 701, 33, 1.4f, th.ink, 0, 1.5f);
        drawText(kInstNames[inst], 812, 33, 1.35f, th.ink, 0, 1.4f);
        drawText(">", 923, 33, 1.4f, th.ink, 0, 1.5f);

        drawText("THEME:", 728, 56, 1.25f, th.inkSoft, -1, 1.2f);
        drawText(th.name, 796, 56, 1.3f, th.accent, -1, 1.4f);
        beginPath(); moveTo(796, 63); lineTo(925, 63);
        strokeColor(th.accent.r, th.accent.g, th.accent.b, 200); strokeWidth(1.2f); stroke();

        // Central Visual Stage
        drawSketchBox(24, 76, 912, 194, 5.f, th.panel, th.ink, 1.6f, true);
        drawLiveWaveform(40, 166, 880, th);
        drawFluteSketch(265, 134, !isReed, th);
        drawNadaswaramSketch(385, 188, isReed, th);
        for (int i = 0; i < kInstCount; ++i) drawButton(fInstTabRects[i], kInstTabs[i], (i == inst), th);

        // Active Instrument & Mode Badge inside Stage
        drawText(isReed ? "MODE: CONICAL REED" : "MODE: AIR-JET FLUTE", 42, 94, 1.2f, th.accent, -1, 1.2f);
        drawText(kInstNames[inst], 922, 94, 1.2f, th.ink, 1, 1.2f);

        // 4 Control Modules
        drawSketchBox(24,  282, 220, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("BREATH & REED", 134, 298, 1.55f, th.ink, 0, 1.5f);
        drawSketchBox(254, 282, 232, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("GAMAKAM", 370, 298, 1.55f, th.ink, 0, 1.5f);
        drawSketchBox(496, 282, 214, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("WOOD BODY", 603, 298, 1.55f, th.ink, 0, 1.5f);
        drawSketchBox(720, 282, 216, 140, 5.f, th.panel, th.ink, 1.5f, true);
        drawText("OTTU & SPACE", 828, 298, 1.55f, th.ink, 0, 1.5f);

        drawFormantCurve(508, 322, 74, 56, isReed, th);
        drawText("FORMANT", 545, 396, 1.15f, th.inkSoft, 0, 1.1f);

        for (int i = 0; i < kKnobCount; ++i) {
            const KnobDef& k = fKnobs[i];
            const char* lbl = (k.paramIdx == kParamChiffBuzz) ? (isReed ? "BUZZ" : "CHIFF") : k.label;
            const float norm = (fParams[k.paramIdx] - k.minVal) / (k.maxVal - k.minVal);
            drawKnob(k.cx, k.cy, k.r, clampf(norm, 0.f, 1.f), lbl, k.paramIdx == kParamShruti, th);
        }

        drawToggle(fToggleLegato, "LEGATO", fParams[kParamLegato] >= 0.5f, th);
        drawToggle(fToggleOttu,   "OTTU",   fParams[kParamOttuOn] >= 0.5f, th);

        // Bottom Strip
        drawWheel(fWheelPitch, 0.5f, "PITCH", th);
        drawWheel(fWheelMod, fParams[kParamModWheel], "MOD", th);
        drawKeyboard(126, 434, 810, 84, th);

        restore();
    }

    bool onMouse(const MouseEvent& ev) override {
        const float scale = getScaleFactor() > 0.1f ? getScaleFactor() : 1.0f;
        const float mx = static_cast<float>(ev.pos.getX()) / scale;
        const float my = static_cast<float>(ev.pos.getY()) / scale;

        if (!ev.press) {
            if (fDragKnob >= 0) { editParameter(fKnobs[fDragKnob].paramIdx, false); fDragKnob = -1; }
            if (fDragModWheel) { editParameter(kParamModWheel, false); fDragModWheel = false; }
            if (fActiveKeyNote >= 0) { sendNote(0, static_cast<uint8_t>(fActiveKeyNote), 0); fActiveKeyNote = -1; repaint(); }
            return true;
        }

        if (fBtnFlutes.contains(mx, my)) { selectInstrument(0); return true; }
        if (fBtnNadaswaram.contains(mx, my)) { selectInstrument(3); return true; }
        if (fBtnPresetPrev.contains(mx, my)) { selectInstrument((static_cast<int>(std::round(fParams[kParamInstrument])) + kInstCount - 1) % kInstCount); return true; }
        if (fBtnPresetNext.contains(mx, my)) { selectInstrument((static_cast<int>(std::round(fParams[kParamInstrument])) + 1) % kInstCount); return true; }
        if (fBtnTheme.contains(mx, my)) { fTheme = (fTheme + 1) % 4; repaint(); return true; }

        for (int i = 0; i < kInstCount; ++i) {
            if (fInstTabRects[i].contains(mx, my)) { selectInstrument(i); return true; }
        }
        if (fToggleLegato.contains(mx, my)) { setParamFromUI(kParamLegato, fParams[kParamLegato] >= 0.5f ? 0.f : 1.f); return true; }
        if (fToggleOttu.contains(mx, my)) { setParamFromUI(kParamOttuOn, fParams[kParamOttuOn] >= 0.5f ? 0.f : 1.f); return true; }

        if (fWheelMod.contains(mx, my)) {
            fDragModWheel = true;
            editParameter(kParamModWheel, true);
            const float nv = clampf(1.f - (my - fWheelMod.y) / fWheelMod.h, 0.f, 1.f);
            fParams[kParamModWheel] = nv; setParameterValue(kParamModWheel, nv); repaint();
            return true;
        }

        for (int i = 0; i < kKnobCount; ++i) {
            const float dx = mx - fKnobs[i].cx, dy = my - fKnobs[i].cy;
            if (dx * dx + dy * dy <= (fKnobs[i].r + 9.f) * (fKnobs[i].r + 9.f)) {
                fDragKnob = i; fDragStartY = my; fDragStartVal = fParams[fKnobs[i].paramIdx];
                editParameter(fKnobs[i].paramIdx, true);
                return true;
            }
        }

        const int note = hitTestKeyboard(mx, my, 126, 434, 810, 84);
        if (note >= 0) { fActiveKeyNote = note; sendNote(0, static_cast<uint8_t>(note), 104); repaint(); return true; }
        return false;
    }

    bool onMotion(const MotionEvent& ev) override {
        const float scale = getScaleFactor() > 0.1f ? getScaleFactor() : 1.0f;
        const float my = static_cast<float>(ev.pos.getY()) / scale;
        if (fDragKnob >= 0) {
            const KnobDef& k = fKnobs[fDragKnob];
            float nv = clampf(fDragStartVal + ((fDragStartY - my) / 130.f) * (k.maxVal - k.minVal), k.minVal, k.maxVal);
            if (k.isDiscrete) nv = std::round(nv);
            fParams[k.paramIdx] = nv; setParameterValue(k.paramIdx, nv); repaint();
            return true;
        }
        if (fDragModWheel) {
            const float nv = clampf(1.f - (my - fWheelMod.y) / fWheelMod.h, 0.f, 1.f);
            fParams[kParamModWheel] = nv; setParameterValue(kParamModWheel, nv); repaint();
            return true;
        }
        return false;
    }

    bool onScroll(const ScrollEvent& ev) override {
        const float scale = getScaleFactor() > 0.1f ? getScaleFactor() : 1.0f;
        const float mx = static_cast<float>(ev.pos.getX()) / scale, my = static_cast<float>(ev.pos.getY()) / scale;
        const float step = (ev.delta.getY() > 0.0) ? 0.05f : -0.05f;
        for (int i = 0; i < kKnobCount; ++i) {
            const KnobDef& k = fKnobs[i];
            const float dx = mx - k.cx, dy = my - k.cy;
            if (dx * dx + dy * dy <= (k.r + 9.f) * (k.r + 9.f)) {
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
        fBtnFlutes = { 344, 42, 108, 22 }; fBtnNadaswaram = { 462, 42, 128, 22 };
        fBtnPresetPrev = { 688, 22, 30, 22 }; fBtnPresetNext = { 906, 22, 30, 22 };
        fBtnTheme = { 720, 46, 214, 22 };

        const float tabW = 86.f, tabGap = 6.f;
        const float startX = 480.f - (kInstCount * tabW + (kInstCount - 1) * tabGap) * 0.5f;
        for (int i = 0; i < kInstCount; ++i) fInstTabRects[i] = { startX + i * (tabW + tabGap), 238.f, tabW, 24.f };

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

        fToggleLegato = { 454, 336, 20, 34 }; fToggleOttu = { 736, 336, 20, 34 };
        fWheelPitch   = { 30,  434, 32, 68 }; fWheelMod   = { 76,  434, 32, 68 };
    }

    void selectInstrument(int idx) {
        idx = static_cast<int>(clampf(static_cast<float>(idx), 0.f, static_cast<float>(kInstCount - 1)));
        setParamFromUI(kParamInstrument, static_cast<float>(idx));
    }

    void setParamFromUI(int idx, float val) {
        fParams[idx] = val;
        editParameter(idx, true);
        setParameterValue(idx, val);
        editParameter(idx, false);
        repaint();
    }

    void drawText(const char* txt, float x, float y, float scale, RGB col, int align, float sw) {
        const size_t len = std::strlen(txt);
        const float step = 6.0f * scale;
        const float totalW = (len > 0) ? (static_cast<float>(len) * step - 2.0f * scale) : 0.f;
        float cx = x - (align == 0 ? totalW * 0.5f : (align == 1 ? totalW : 0.f));
        const float cy = y - 3.0f * scale;
        strokeColor(col.r, col.g, col.b, 240); strokeWidth(sw);
        for (size_t i = 0; i < len; ++i) {
            const char* s = getGlyphStrokes(txt[i]);
            bool penDown = false;
            beginPath();
            while (*s) {
                if (*s == '|') { penDown = false; ++s; }
                else if (*s >= '0' && *s <= '9' && s[1] >= '0' && s[1] <= '9') {
                    const float gx = cx + static_cast<float>(s[0] - '0') * scale;
                    const float gy = cy + static_cast<float>(s[1] - '0') * scale;
                    if (!penDown) { moveTo(gx, gy); penDown = true; } else lineTo(gx, gy);
                    s += 2;
                } else ++s;
            }
            stroke();
            cx += step;
        }
    }

    void drawSketchBox(float x, float y, float w, float h, float r, RGB fillC, RGB inkC, float sw, bool doFill) {
        if (doFill) { beginPath(); roundedRect(x, y, w, h, r); fillColor(fillC.r, fillC.g, fillC.b, 255); fill(); }
        beginPath(); roundedRect(x, y, w, h, r); strokeColor(inkC.r, inkC.g, inkC.b, 225); strokeWidth(sw); stroke();
        beginPath(); roundedRect(x + 0.8f, y + 0.6f, w - 1.2f, h - 1.0f, r); strokeColor(inkC.r, inkC.g, inkC.b, 70); strokeWidth(0.9f); stroke();
    }

    void drawButton(const RectF& r, const char* label, bool active, const ThemePalette& th) {
        if (active) { beginPath(); roundedRect(r.x, r.y, r.w, r.h, 3.5f); fillColor(th.accent.r, th.accent.g, th.accent.b, 95); fill(); }
        drawSketchBox(r.x, r.y, r.w, r.h, 3.5f, th.panel, active ? th.accent : th.ink, active ? 2.1f : 1.3f, false);
        drawText(label, r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.32f, active ? th.ink : th.inkSoft, 0, active ? 1.6f : 1.2f);
    }

    void drawToggle(const RectF& r, const char* label, bool on, const ThemePalette& th) {
        drawSketchBox(r.x, r.y, r.w, r.h, 9.f, th.bg, on ? th.accent : th.ink, 1.5f, true);
        const float ky = on ? (r.y + 10.f) : (r.y + r.h - 10.f);
        beginPath(); circle(r.x + r.w * 0.5f, ky, 6.5f);
        fillColor(on ? th.accent.r : th.inkSoft.r, on ? th.accent.g : th.inkSoft.g, on ? th.accent.b : th.inkSoft.b, 255); fill();
        drawText(label, r.x + r.w * 0.5f, r.y + r.h + 24.f, 1.15f, on ? th.ink : th.inkSoft, 0, 1.2f);
    }

    void drawKnob(float cx, float cy, float r, float norm, const char* label, bool showShruti, const ThemePalette& th) {
        beginPath(); circle(cx, cy, r);
        fillColor(th.bg.r, th.bg.g, th.bg.b, 255); fill();
        strokeColor(th.ink.r, th.ink.g, th.ink.b, 220); strokeWidth(1.6f); stroke();

        const float startA = 135.f * kPi / 180.f, endA = startA + (270.f * kPi / 180.f) * norm;
        beginPath();
        for (int s = 0; s <= 24; ++s) {
            const float a = startA + (endA - startA) * (static_cast<float>(s) / 24.f);
            const float px = cx + std::cos(a) * (r + 4.f), py = cy + std::sin(a) * (r + 4.f);
            if (s == 0) moveTo(px, py); else lineTo(px, py);
        }
        strokeColor(th.accent.r, th.accent.g, th.accent.b, 235); strokeWidth(2.6f); stroke();

        beginPath(); moveTo(cx, cy); lineTo(cx + std::cos(endA) * (r - 3.f), cy + std::sin(endA) * (r - 3.f));
        strokeColor(th.ink.r, th.ink.g, th.ink.b, 240); strokeWidth(2.2f); stroke();
        beginPath(); circle(cx, cy, 2.5f); fillColor(th.ink.r, th.ink.g, th.ink.b, 255); fill();

        if (showShruti) {
            const int sIdx = static_cast<int>(clampf(std::round(fParams[kParamShruti]), 0.f, 11.f));
            drawText(kShrutiNames[sIdx], cx, cy + r + 13.f, 1.15f, th.accent, 0, 1.3f);
            drawText(label, cx, cy + r + 27.f, 1.1f, th.inkSoft, 0, 1.1f);
        } else {
            drawText(label, cx, cy + r + 22.f, 1.15f, th.ink, 0, 1.15f);
        }
    }

    void drawFormantCurve(float x, float y, float w, float h, bool isReed, const ThemePalette& th) {
        drawSketchBox(x, y, w, h, 3.f, th.bg, th.inkSoft, 1.2f, true);
        const float res = fParams[kParamResonance], warm = fParams[kParamWarmth];
        const float p1 = isReed ? 0.34f : 0.25f, p2 = isReed ? 0.68f : 0.56f;
        beginPath();
        for (int i = 0; i <= 28; ++i) {
            const float t = static_cast<float>(i) / 28.f;
            const float g1 = std::exp(-((t - p1) * (t - p1)) / 0.018f) * (0.35f + res * 0.45f);
            const float g2 = std::exp(-((t - p2) * (t - p2)) / 0.022f) * (isReed ? (0.4f + res * 0.45f) : (0.18f + res * 0.25f));
            const float amp = clampf((0.18f + g1 + g2) * (1.f - t * (0.25f + warm * 0.45f)), 0.05f, 0.94f);
            const float px = x + 3.f + t * (w - 6.f), py = y + h - 4.f - amp * (h - 8.f);
            if (i == 0) moveTo(px, py); else lineTo(px, py);
        }
        strokeColor(th.accent.r, th.accent.g, th.accent.b, 235); strokeWidth(2.0f); stroke();
    }

    void drawLiveWaveform(float x, float cy, float w, const ThemePalette& th) {
        const float level = fParams[kParamAudioLevel];
        const float idleAmt = (fParams[kParamOttuOn] >= 0.5f) ? 4.f : 1.5f;
        beginPath();
        for (int i = 0; i < 64; ++i) {
            const float t = static_cast<float>(i) / 63.f;
            const float hist = fWaveHist[(fWaveIdx + i) & 63];
            const float wave = std::sin(t * 28.f + fAnimPhase) * (hist * 46.f + level * 14.f + idleAmt) * std::sin(t * kPi);
            if (i == 0) moveTo(x + t * w, cy + wave); else lineTo(x + t * w, cy + wave);
        }
        strokeColor(th.inkSoft.r, th.inkSoft.g, th.inkSoft.b, 120); strokeWidth(1.3f); stroke();
    }

    void drawFluteSketch(float x, float y, bool hi, const ThemePalette& th) {
        const RGB col = hi ? th.ink : th.inkSoft;
        const int a = hi ? 240 : 120;
        const float len = 340.f;
        beginPath(); moveTo(x, y + 12.f); lineTo(x + len, y - 16.f); lineTo(x + len + 2.f, y - 2.f); lineTo(x + 2.f, y + 26.f); closePath();
        fillColor(th.bg.r, th.bg.g, th.bg.b, hi ? 235 : 150); fill();
        strokeColor(col.r, col.g, col.b, a); strokeWidth(hi ? 2.0f : 1.2f); stroke();

        const float binds[3] = { 28.f, 255.f, 320.f };
        for (int b = 0; b < 3; ++b) {
            const float bx = x + binds[b], by = y + 12.f - (binds[b] / len) * 28.f;
            beginPath(); moveTo(bx, by); lineTo(bx + 2.f, by + 14.f);
            strokeColor(th.accent.r, th.accent.g, th.accent.b, a); strokeWidth(4.0f); stroke();
        }
        const float holes[8] = { 54.f, 118.f, 144.f, 170.f, 198.f, 224.f, 276.f, 300.f };
        for (int h = 0; h < 8; ++h) {
            beginPath(); circle(x + holes[h], y + 19.f - (holes[h] / len) * 28.f, h == 0 ? 4.2f : 3.3f);
            fillColor(col.r, col.g, col.b, a); fill();
        }
    }

    void drawNadaswaramSketch(float x, float y, bool hi, const ThemePalette& th) {
        const RGB col = hi ? th.ink : th.inkSoft;
        const int a = hi ? 245 : 125;
        beginPath(); moveTo(x - 24.f, y + 15.f); lineTo(x + 6.f, y + 12.f);
        strokeColor(th.accent.r, th.accent.g, th.accent.b, a); strokeWidth(2.6f); stroke();

        beginPath();
        moveTo(x + 6.f, y + 8.f); lineTo(x + 250.f, y - 22.f); lineTo(x + 312.f, y - 46.f);
        lineTo(x + 324.f, y - 2.f); lineTo(x + 254.f, y - 4.f); lineTo(x + 8.f, y + 18.f); closePath();
        fillColor(th.bg.r, th.bg.g, th.bg.b, hi ? 240 : 155); fill();
        strokeColor(col.r, col.g, col.b, a); strokeWidth(hi ? 2.1f : 1.3f); stroke();

        beginPath(); ellipse(x + 318.f, y - 24.f, 8.f, 23.f);
        strokeColor(col.r, col.g, col.b, a); strokeWidth(hi ? 2.0f : 1.2f); stroke();

        const float rings[2] = { 248.f, 286.f };
        for (int r = 0; r < 2; ++r) {
            beginPath(); moveTo(x + rings[r], y - 22.f - r * 12.f); lineTo(x + rings[r] + 4.f, y - 4.f + r * 2.f);
            strokeColor(th.accent.r, th.accent.g, th.accent.b, a); strokeWidth(3.0f); stroke();
        }
        for (int h = 0; h < 7; ++h) {
            beginPath(); circle(x + 68.f + h * 24.f, y + 6.f - h * 2.7f, 2.8f);
            fillColor(col.r, col.g, col.b, a); fill();
        }
    }

    void drawWheel(const RectF& r, float val, const char* label, const ThemePalette& th) {
        drawSketchBox(r.x, r.y, r.w, r.h, 6.f, th.bg, th.ink, 1.5f, true);
        const float barY = r.y + 8.f + (1.f - clampf(val, 0.f, 1.f)) * (r.h - 16.f);
        beginPath(); roundedRect(r.x + 3.f, barY - 4.f, r.w - 6.f, 8.f, 2.f);
        fillColor(th.accent.r, th.accent.g, th.accent.b, 220); fill();
        drawText(label, r.x + r.w * 0.5f, r.y + r.h + 12.f, 1.15f, th.ink, 0, 1.2f);
    }

    void drawKeyboard(float x, float y, float w, float h, const ThemePalette& th) {
        static const int kW[14] = { 0,2,4,5,7,9,11, 12,14,16,17,19,21,23 };
        const float kw = w / 14.f;
        for (int i = 0; i < 14; ++i) {
            const bool act = (fActiveKeyNote == 48 + kW[i]);
            beginPath(); rect(x + i * kw, y, kw, h);
            if (act) fillColor(th.accent.r, th.accent.g, th.accent.b, 140);
            else     fillColor(th.keyWhite.r, th.keyWhite.g, th.keyWhite.b, 255);
            fill(); strokeColor(th.ink.r, th.ink.g, th.ink.b, 210); strokeWidth(1.3f); stroke();
        }
        static const int kBN[10] = { 49,51, 54,56,58, 61,63, 66,68,70 };
        static const float kBP[10] = { 0.68f,1.68f, 3.68f,4.68f,5.68f, 7.68f,8.68f, 10.68f,11.68f,12.68f };
        for (int i = 0; i < 10; ++i) {
            const bool act = (fActiveKeyNote == kBN[i]);
            beginPath(); roundedRect(x + kBP[i] * kw, y, kw * 0.62f, h * 0.60f, 2.f);
            if (act) fillColor(th.accent.r, th.accent.g, th.accent.b, 235);
            else     fillColor(th.keyBlack.r, th.keyBlack.g, th.keyBlack.b, 255);
            fill(); strokeColor(th.ink.r, th.ink.g, th.ink.b, 230); strokeWidth(1.1f); stroke();
        }
    }

    int hitTestKeyboard(float mx, float my, float x, float y, float w, float h) const {
        if (mx < x || mx > x + w || my < y || my > y + h) return -1;
        const float kw = w / 14.f;
        static const int kBN[10] = { 49,51, 54,56,58, 61,63, 66,68,70 };
        static const float kBP[10] = { 0.68f,1.68f, 3.68f,4.68f,5.68f, 7.68f,8.68f, 10.68f,11.68f,12.68f };
        if (my <= y + h * 0.60f) {
            for (int i = 0; i < 10; ++i) {
                const float bx = x + kBP[i] * kw;
                if (mx >= bx && mx <= bx + kw * 0.62f) return kBN[i];
            }
        }
        static const int kW[14] = { 0,2,4,5,7,9,11, 12,14,16,17,19,21,23 };
        const int idx = static_cast<int>((mx - x) / kw);
        return (idx >= 0 && idx < 14) ? (48 + kW[idx]) : -1;
    }

    float fParams[kParamCount];
    float fWaveHist[64];
    int fWaveIdx = 0, fTheme = 0, fDragKnob = -1, fActiveKeyNote = -1;
    float fAnimPhase = 0.f, fDragStartY = 0.f, fDragStartVal = 0.f;
    bool fDragModWheel = false;

    RectF fBtnFlutes, fBtnNadaswaram, fBtnPresetPrev, fBtnPresetNext, fBtnTheme;
    RectF fInstTabRects[kInstCount], fToggleLegato, fToggleOttu, fWheelPitch, fWheelMod;
    KnobDef fKnobs[kKnobCount];

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NaadhamUI)
};

UI* createUI() { return new NaadhamUI(); }

END_NAMESPACE_DISTRHO
