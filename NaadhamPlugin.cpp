#include "DistrhoPlugin.hpp"
#include "NaadhamDSP.h"

START_NAMESPACE_DISTRHO

class NaadhamPlugin : public Plugin {
public:
    NaadhamPlugin()
        : Plugin(kParamCount, kInstCount, 0)
    {
        fEngine.init(getSampleRate());
        loadProgram(kInstBari);
    }

protected:
    const char* getLabel() const override {
        return "N6_NAADHAM";
    }

    const char* getDescription() const override {
        return "Traditional South Indian Flutes and Nadaswaram Physical Modeling Synthesizer";
    }

    const char* getMaker() const override {
        return "Noise Mu6ix Studio";
    }

    const char* getLicense() const override {
        return "MIT";
    }

    uint32_t getVersion() const override {
        return d_version(1, 0, 0);
    }

    int64_t getUniqueId() const override {
        return d_cconst('N', '6', 'N', 'D');
    }

    void initParameter(uint32_t index, Parameter& p) override {
        p.hints = kParameterIsAutomatable;
        switch (index) {
            case kParamInstrument:
                p.hints |= kParameterIsInteger;
                p.name = "Instrument"; p.symbol = "instrument";
                p.ranges.def = 3.f; p.ranges.min = 0.f; p.ranges.max = 5.f;
                break;
            case kParamPressure:
                p.name = "Pressure"; p.symbol = "pressure";
                p.ranges.def = 0.72f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamChiffBuzz:
                p.name = "Chiff / Buzz"; p.symbol = "chiff_buzz";
                p.ranges.def = 0.45f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamOverblow:
                p.name = "Overblow"; p.symbol = "overblow";
                p.ranges.def = 0.35f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamJaaru:
                p.name = "Jaaru"; p.symbol = "jaaru";
                p.ranges.def = 0.42f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamKampita:
                p.name = "Kampita"; p.symbol = "kampita";
                p.ranges.def = 0.38f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamGlide:
                p.name = "Glide"; p.symbol = "glide";
                p.ranges.def = 0.28f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamLegato:
                p.hints |= kParameterIsBoolean;
                p.name = "Legato"; p.symbol = "legato";
                p.ranges.def = 1.f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamResonance:
                p.name = "Resonance"; p.symbol = "resonance";
                p.ranges.def = 0.65f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamWarmth:
                p.name = "Warmth"; p.symbol = "warmth";
                p.ranges.def = 0.50f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamOttuOn:
                p.hints |= kParameterIsBoolean;
                p.name = "Ottu Drone"; p.symbol = "ottu_on";
                p.ranges.def = 0.f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamShruti:
                p.hints |= kParameterIsInteger;
                p.name = "Shruti"; p.symbol = "shruti";
                p.ranges.def = 0.f; p.ranges.min = 0.f; p.ranges.max = 11.f;
                break;
            case kParamHall:
                p.name = "Temple Hall"; p.symbol = "hall";
                p.ranges.def = 0.38f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamMix:
                p.name = "Mix"; p.symbol = "mix";
                p.ranges.def = 0.80f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamModWheel:
                p.name = "Mod Wheel"; p.symbol = "mod_wheel";
                p.ranges.def = 0.85f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            case kParamAudioLevel:
                p.hints = kParameterIsOutput;
                p.name = "Audio Level"; p.symbol = "audio_level";
                p.ranges.def = 0.f; p.ranges.min = 0.f; p.ranges.max = 1.f;
                break;
            default:
                break;
        }
    }

    void initProgramName(uint32_t index, String& programName) override {
        static const char* kProgNames[kInstCount] = {
            "Carnatic Venu",
            "Bass Bansuri",
            "Tamil Folk Flute",
            "Bari Nadaswaram",
            "Timiri Nadaswaram",
            "Royal Shehnai"
        };
        if (index < kInstCount) programName = kProgNames[index];
    }

    float getParameterValue(uint32_t index) const override {
        return (index < kParamCount) ? fParams[index] : 0.f;
    }

    void setParameterValue(uint32_t index, float value) override {
        if (index >= kParamCount || index == kParamAudioLevel) return;
        fParams[index] = value;
        fEngine.setParam(static_cast<int>(index), value);
    }

    void loadProgram(uint32_t index) override {
        if (index >= kInstCount) return;
        // Instrument-specific musical defaults
        static const float kDefaults[kInstCount][10] = {
            // press, chiff, overb, jaaru, kamp, glide, res,  warm, hall,  mix
            { 0.72f, 0.42f, 0.36f, 0.35f, 0.40f, 0.24f, 0.62f, 0.44f, 0.36f, 0.82f }, // Venu
            { 0.68f, 0.58f, 0.28f, 0.48f, 0.45f, 0.42f, 0.58f, 0.68f, 0.46f, 0.84f }, // Bansuri
            { 0.75f, 0.64f, 0.44f, 0.52f, 0.34f, 0.30f, 0.68f, 0.52f, 0.38f, 0.82f }, // Folk
            { 0.78f, 0.52f, 0.48f, 0.46f, 0.42f, 0.32f, 0.72f, 0.48f, 0.42f, 0.78f }, // Bari
            { 0.82f, 0.60f, 0.56f, 0.40f, 0.46f, 0.25f, 0.76f, 0.34f, 0.40f, 0.76f }, // Timiri
            { 0.74f, 0.46f, 0.38f, 0.50f, 0.52f, 0.38f, 0.70f, 0.56f, 0.48f, 0.80f }  // Shehnai
        };

        setParameterValue(kParamInstrument, static_cast<float>(index));
        setParameterValue(kParamPressure,   kDefaults[index][0]);
        setParameterValue(kParamChiffBuzz,  kDefaults[index][1]);
        setParameterValue(kParamOverblow,   kDefaults[index][2]);
        setParameterValue(kParamJaaru,      kDefaults[index][3]);
        setParameterValue(kParamKampita,    kDefaults[index][4]);
        setParameterValue(kParamGlide,      kDefaults[index][5]);
        setParameterValue(kParamLegato,     1.0f);
        setParameterValue(kParamResonance,  kDefaults[index][6]);
        setParameterValue(kParamWarmth,     kDefaults[index][7]);
        setParameterValue(kParamOttuOn,     0.0f);
        setParameterValue(kParamShruti,     0.0f);
        setParameterValue(kParamHall,       kDefaults[index][8]);
        setParameterValue(kParamMix,        kDefaults[index][9]);
        setParameterValue(kParamModWheel,   0.85f);
        fParams[kParamAudioLevel] = 0.f;
    }

    void sampleRateChanged(double newSampleRate) override {
        fEngine.init(newSampleRate);
        for (int i = 0; i < kParamAudioLevel; ++i) {
            fEngine.setParam(i, fParams[i]);
        }
    }

    void activate() override {
        fEngine.resetState();
    }

    void run(const float**, float** outputs, uint32_t frames,
             const MidiEvent* midiEvents, uint32_t midiEventCount) override
    {
        float* outL = outputs[0];
        float* outR = outputs[1];
        uint32_t framePos = 0;
        float peak = 0.f;

        for (uint32_t e = 0; e < midiEventCount; ++e) {
            const MidiEvent& ev = midiEvents[e];
            if (ev.frame > framePos && ev.frame <= frames) {
                const float p = fEngine.processBlock(outL + framePos, outR + framePos, ev.frame - framePos);
                if (p > peak) peak = p;
                framePos = ev.frame;
            }
            if (ev.size >= 2) {
                const uint8_t status = ev.data[0] & 0xF0;
                const uint8_t d1 = ev.data[1];
                const uint8_t d2 = (ev.size >= 3) ? ev.data[2] : 0;

                if (status == 0x90 && d2 > 0) {
                    fEngine.noteOn(d1, static_cast<float>(d2) / 127.f);
                } else if (status == 0x80 || (status == 0x90 && d2 == 0)) {
                    fEngine.noteOff(d1);
                } else if (status == 0xB0) {
                    if (d1 == 1) { // Mod Wheel CC1
                        const float mw = static_cast<float>(d2) / 127.f;
                        fParams[kParamModWheel] = mw;
                        fEngine.setParam(kParamModWheel, mw);
                    } else if (d1 == 123 || d1 == 120) {
                        fEngine.allNotesOff();
                    }
                } else if (status == 0xE0) {
                    const int bend14 = (static_cast<int>(d2) << 7) | static_cast<int>(d1);
                    const float norm = (static_cast<float>(bend14) - 8192.f) / 8192.f;
                    fEngine.setPitchBend(norm);
                }
            }
        }

        if (framePos < frames) {
            const float p = fEngine.processBlock(outL + framePos, outR + framePos, frames - framePos);
            if (p > peak) peak = p;
        }

        fParams[kParamAudioLevel] = fParams[kParamAudioLevel] * 0.65f + peak * 0.35f;
    }

private:
    NaadhamCore::Engine fEngine;
    float fParams[kParamCount] = {0};

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NaadhamPlugin)
};

Plugin* createPlugin() {
    return new NaadhamPlugin();
}

END_NAMESPACE_DISTRHO
