#ifndef NAADHAM_DSP_H_INCLUDED
#define NAADHAM_DSP_H_INCLUDED

#include <cmath>
#include <cstdint>
#include <cstring>

namespace NaadhamCore {

static constexpr double kPi    = 3.14159265358979323846;
static constexpr double kTwoPi = 6.28318530717959292;

static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static inline float midiToHz(float midiNote) {
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

// Lightweight Biquad Filter (LPF / BPF / Peak EQ)
struct Biquad {
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1 = 0.f, z2 = 0.f;

    void reset() { z1 = 0.f; z2 = 0.f; }

    void setLowPass(float sr, float freq, float q) {
        freq = clampf(freq, 25.f, sr * 0.44f);
        q = clampf(q, 0.5f, 10.f);
        const float w0 = static_cast<float>(kTwoPi) * freq / sr;
        const float cs = std::cos(w0);
        const float sn = std::sin(w0);
        const float alpha = sn / (2.f * q);
        const float a0 = 1.f + alpha;
        b0 = ((1.f - cs) * 0.5f) / a0;
        b1 = (1.f - cs) / a0;
        b2 = ((1.f - cs) * 0.5f) / a0;
        a1 = (-2.f * cs) / a0;
        a2 = (1.f - alpha) / a0;
    }

    void setBandPass(float sr, float freq, float q) {
        freq = clampf(freq, 40.f, sr * 0.44f);
        q = clampf(q, 0.5f, 12.f);
        const float w0 = static_cast<float>(kTwoPi) * freq / sr;
        const float cs = std::cos(w0);
        const float sn = std::sin(w0);
        const float alpha = sn / (2.f * q);
        const float a0 = 1.f + alpha;
        b0 = alpha / a0;
        b1 = 0.f;
        b2 = -alpha / a0;
        a1 = (-2.f * cs) / a0;
        a2 = (1.f - alpha) / a0;
    }

    void setPeak(float sr, float freq, float q, float gainDb) {
        freq = clampf(freq, 40.f, sr * 0.44f);
        q = clampf(q, 0.6f, 10.f);
        const float A = std::pow(10.f, gainDb / 40.f);
        const float w0 = static_cast<float>(kTwoPi) * freq / sr;
        const float cs = std::cos(w0);
        const float sn = std::sin(w0);
        const float alpha = sn / (2.f * q);
        const float a0 = 1.f + alpha / A;
        b0 = (1.f + alpha * A) / a0;
        b1 = (-2.f * cs) / a0;
        b2 = (1.f - alpha * A) / a0;
        a1 = (-2.f * cs) / a0;
        a2 = (1.f - alpha / A) / a0;
    }

    inline float process(float x) {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        if (std::fabs(z1) < 1e-18f) z1 = 0.f;
        if (std::fabs(z2) < 1e-18f) z2 = 0.f;
        return y;
    }
};

// Ultra-Low-CPU Stereo Temple Hall Reverb (4 Comb + 2 Allpass per channel)
struct TempleReverb {
    static constexpr int kMaxDelay = 4096;
    float combBufL[4][kMaxDelay];
    float combBufR[4][kMaxDelay];
    float apBufL[2][1024];
    float apBufR[2][1024];
    int combLenL[4] = {1557, 1617, 1491, 1422};
    int combLenR[4] = {1580, 1640, 1514, 1445};
    int apLenL[2]   = {225, 556};
    int apLenR[2]   = {248, 579};
    int combPosL[4] = {0, 0, 0, 0};
    int combPosR[4] = {0, 0, 0, 0};
    int apPosL[2]   = {0, 0};
    int apPosR[2]   = {0, 0};
    float combLpL[4] = {0.f, 0.f, 0.f, 0.f};
    float combLpR[4] = {0.f, 0.f, 0.f, 0.f};

    void init(float sr) {
        std::memset(combBufL, 0, sizeof(combBufL));
        std::memset(combBufR, 0, sizeof(combBufR));
        std::memset(apBufL, 0, sizeof(apBufL));
        std::memset(apBufR, 0, sizeof(apBufR));
        const float scale = clampf(sr / 44100.f, 0.5f, 2.2f);
        const int baseC[4] = {1557, 1617, 1491, 1422};
        const int baseA[2] = {225, 556};
        for (int i = 0; i < 4; ++i) {
            combLenL[i] = static_cast<int>(baseC[i] * scale);
            combLenR[i] = static_cast<int>((baseC[i] + 23) * scale);
            if (combLenL[i] >= kMaxDelay) combLenL[i] = kMaxDelay - 1;
            if (combLenR[i] >= kMaxDelay) combLenR[i] = kMaxDelay - 1;
            combPosL[i] = combPosR[i] = 0;
            combLpL[i] = combLpR[i] = 0.f;
        }
        for (int i = 0; i < 2; ++i) {
            apLenL[i] = static_cast<int>(baseA[i] * scale);
            apLenR[i] = static_cast<int>((baseA[i] + 23) * scale);
            if (apLenL[i] >= 1024) apLenL[i] = 1023;
            if (apLenR[i] >= 1024) apLenR[i] = 1023;
            apPosL[i] = apPosR[i] = 0;
        }
    }

    inline void process(float inMono, float hallAmt, float& outL, float& outR) {
        if (hallAmt < 0.002f) {
            outL = inMono;
            outR = inMono;
            return;
        }
        const float fb = 0.72f + hallAmt * 0.16f;
        const float damp = 0.35f;
        float sumL = 0.f, sumR = 0.f;

        for (int i = 0; i < 4; ++i) {
            const float yL = combBufL[i][combPosL[i]];
            combLpL[i] = yL * (1.f - damp) + combLpL[i] * damp;
            combBufL[i][combPosL[i]] = inMono + combLpL[i] * fb;
            if (++combPosL[i] >= combLenL[i]) combPosL[i] = 0;
            sumL += yL;

            const float yR = combBufR[i][combPosR[i]];
            combLpR[i] = yR * (1.f - damp) + combLpR[i] * damp;
            combBufR[i][combPosR[i]] = inMono + combLpR[i] * fb;
            if (++combPosR[i] >= combLenR[i]) combPosR[i] = 0;
            sumR += yR;
        }

        float wL = sumL * 0.25f;
        float wR = sumR * 0.25f;

        for (int i = 0; i < 2; ++i) {
            const float bL = apBufL[i][apPosL[i]];
            const float nL = wL + bL * 0.5f;
            apBufL[i][apPosL[i]] = nL;
            wL = bL - nL * 0.5f;
            if (++apPosL[i] >= apLenL[i]) apPosL[i] = 0;

            const float bR = apBufR[i][apPosR[i]];
            const float nR = wR + bR * 0.5f;
            apBufR[i][apPosR[i]] = nR;
            wR = bR - nR * 0.5f;
            if (++apPosR[i] >= apLenR[i]) apPosR[i] = 0;
        }

        const float wet = hallAmt * 0.42f;
        outL = inMono + wL * wet;
        outR = inMono + wR * wet;
    }
};

struct InstrumentSpec {
    bool  isReed;
    float formant1Hz, formant1Q, formant1Db;
    float formant2Hz, formant2Q, formant2Db;
    float formant3Hz, formant3Q, formant3Db;
    float noiseFreqHz, noiseQ;
    float attackMs, releaseMs;
    float baseBrightness;
};

static constexpr InstrumentSpec kSpecs[6] = {
    // 0: VENU (Carnatic Bamboo Flute)
    { false,  620.f, 1.8f,  3.5f, 1650.f, 3.0f,  5.5f, 3200.f, 2.5f,  2.5f, 3100.f, 2.2f, 26.f,  95.f, 0.72f },
    // 1: BANSURI (Deep Soulful Bass Bansuri)
    { false,  420.f, 1.6f,  5.0f,  960.f, 2.5f,  4.5f, 2100.f, 2.2f,  1.5f, 1950.f, 1.6f, 48.f, 140.f, 0.46f },
    // 2: FOLK (Tamil Rural Bamboo Flute)
    { false,  540.f, 2.0f,  4.5f, 1340.f, 3.2f,  6.5f, 2650.f, 2.8f,  3.5f, 2400.f, 1.8f, 22.f, 105.f, 0.62f },
    // 3: BARI NADASWARAM (Majestic Temple Conical Double-Reed)
    { true,   490.f, 2.0f,  4.5f, 1450.f, 3.6f, 10.5f, 2780.f, 4.0f,  9.5f, 3200.f, 2.8f, 18.f,  85.f, 0.78f },
    // 4: TIMIRI NADASWARAM (Bright High-Pitch Festival Nadaswaram)
    { true,   640.f, 2.2f,  4.0f, 1880.f, 3.8f, 11.0f, 3380.f, 4.2f, 10.0f, 3800.f, 3.0f, 14.f,  75.f, 0.90f },
    // 5: SHEHNAI (Sweet Expressive Nasal Double-Reed)
    { true,   580.f, 2.2f,  3.5f, 1720.f, 4.2f, 10.0f, 2560.f, 3.6f,  7.0f, 2900.f, 2.5f, 24.f, 110.f, 0.68f }
};

class Engine {
public:
    void init(double sampleRate) {
        sr = static_cast<float>(sampleRate > 8000.0 ? sampleRate : 44100.0);
        reverb.init(sr);
        resetState();
        updateFormants(true);
    }

    void resetState() {
        phase = 0.0;
        subPhase = 0.0;
        vibPhase = 0.0;
        driftPhase = 0.0;
        ottuPhase1 = 0.0;
        ottuPhase2 = 0.0;
        ottuPhase3 = 0.0;
        env = 0.f;
        chiffEnv = 0.f;
        scoopEnv = 0.f;
        vibDelayEnv = 0.f;
        noteCount = 0;
        gate = false;
        currentPitch = 62.f;
        targetPitch = 62.f;
        velocity = 0.8f;
        pitchBendSemis = 0.f;
        smoothExpr = 0.85f;
        rngState = 0x12345678u;
        f1.reset(); f2.reset(); f3.reset();
        dynLpf.reset(); noiseBpf.reset(); ottuLpf.reset();
        dcPrevX = 0.f; dcPrevY = 0.f;
    }

    void setParam(int index, float value) {
        switch (index) {
            case 0:  instIdx   = static_cast<int>(clampf(std::round(value), 0.f, 5.f)); formantsDirty = true; break;
            case 1:  pressure  = clampf(value, 0.f, 1.f); break;
            case 2:  chiffBuzz = clampf(value, 0.f, 1.f); break;
            case 3:  overblow  = clampf(value, 0.f, 1.f); break;
            case 4:  jaaru     = clampf(value, 0.f, 1.f); break;
            case 5:  kampita   = clampf(value, 0.f, 1.f); break;
            case 6:  glide     = clampf(value, 0.f, 1.f); break;
            case 7:  legato    = (value >= 0.5f); break;
            case 8:  resonance = clampf(value, 0.f, 1.f); formantsDirty = true; break;
            case 9:  warmth    = clampf(value, 0.f, 1.f); formantsDirty = true; break;
            case 10: ottuOn    = (value >= 0.5f); break;
            case 11: shruti    = static_cast<int>(clampf(std::round(value), 0.f, 11.f)); break;
            case 12: hall      = clampf(value, 0.f, 1.f); break;
            case 13: masterMix = clampf(value, 0.f, 1.f); break;
            case 14: modWheel  = clampf(value, 0.f, 1.f); break;
            default: break;
        }
    }

    void noteOn(int note, float vel) {
        for (int i = 0; i < noteCount; ++i) {
            if (heldNotes[i] == note) {
                for (int j = i; j < noteCount - 1; ++j) heldNotes[j] = heldNotes[j + 1];
                noteCount--;
                break;
            }
        }
        if (noteCount < 16) heldNotes[noteCount++] = note;
        else {
            for (int j = 0; j < 15; ++j) heldNotes[j] = heldNotes[j + 1];
            heldNotes[15] = note;
        }

        const bool wasPlaying = gate && (env > 0.02f);
        targetPitch = static_cast<float>(note);
        velocity = clampf(vel, 0.1f, 1.0f);

        if (!wasPlaying || !legato) {
            currentPitch = targetPitch;
            chiffEnv = 1.0f;
            scoopEnv = 1.0f;
            vibDelayEnv = 0.0f;
        } else {
            chiffEnv = clampf(chiffEnv + 0.22f, 0.f, 1.f);
            scoopEnv = 0.25f;
        }
        gate = true;
    }

    void noteOff(int note) {
        for (int i = 0; i < noteCount; ++i) {
            if (heldNotes[i] == note) {
                for (int j = i; j < noteCount - 1; ++j) heldNotes[j] = heldNotes[j + 1];
                noteCount--;
                break;
            }
        }
        if (noteCount > 0) {
            targetPitch = static_cast<float>(heldNotes[noteCount - 1]);
            if (!legato) {
                currentPitch = targetPitch;
                chiffEnv = 0.7f;
            }
        } else {
            gate = false;
        }
    }

    void allNotesOff() {
        noteCount = 0;
        gate = false;
    }

    void setPitchBend(float normalizedMinus1To1) {
        pitchBendSemis = clampf(normalizedMinus1To1, -1.f, 1.f) * 2.0f;
    }

    float processBlock(float* outL, float* outR, uint32_t frames) {
        if (formantsDirty) updateFormants(false);

        const InstrumentSpec& sp = kSpecs[instIdx];
        const float atkCoeff = 1.f - std::exp(-1.f / (sr * (sp.attackMs * 0.001f)));
        const float relCoeff = 1.f - std::exp(-1.f / (sr * (sp.releaseMs * 0.001f)));
        const float glideSec = 0.004f + glide * glide * 0.22f;
        const float glideCoeff = 1.f - std::exp(-1.f / (sr * glideSec));
        const float chiffDecay = std::exp(-1.f / (sr * (sp.isReed ? 0.024f : 0.042f)));
        const float scoopDecay = std::exp(-1.f / (sr * (0.045f + jaaru * 0.09f)));
        const float vibDelayCoeff = 1.f - std::exp(-1.f / (sr * 0.28f));

        const float exprTarget = clampf(0.20f + (pressure * 0.45f + modWheel * 0.55f) * (0.55f + velocity * 0.45f), 0.05f, 1.25f);
        const float lpfMin = sp.isReed ? 750.f : 900.f;
        const float lpfMax = sp.isReed ? 6800.f : 5600.f;
        const float warmFactor = 1.15f - warmth * 0.55f;
        const float cutoff = clampf((lpfMin + (lpfMax - lpfMin) * clampf(exprTarget * sp.baseBrightness + overblow * 0.4f, 0.f, 1.f)) * warmFactor, 320.f, sr * 0.42f);
        dynLpf.setLowPass(sr, cutoff, sp.isReed ? 1.05f : 0.78f);

        ottuLpf.setLowPass(sr, 1150.f + (1.f - warmth) * 900.f, 0.9f);
        const float ottuRootHz = midiToHz(static_cast<float>(48 + shruti));
        const float ottuInc1 = static_cast<float>(ottuRootHz / sr);
        const float ottuInc2 = static_cast<float>((ottuRootHz * 1.4983f) / sr);
        const float ottuInc3 = static_cast<float>((ottuRootHz * 2.0f) / sr);

        float blockPeak = 0.f;

        for (uint32_t i = 0; i < frames; ++i) {
            smoothExpr += (exprTarget - smoothExpr) * 0.003f;
            const float targetEnv = gate ? 1.0f : 0.0f;
            env += (targetEnv - env) * (gate ? atkCoeff : relCoeff);
            if (env < 1e-5f && !gate) env = 0.f;

            float sig = 0.f;

            if (env > 1e-5f) {
                currentPitch += (targetPitch - currentPitch) * glideCoeff;

                scoopEnv *= scoopDecay;
                const float jaaruSemis = -jaaru * (sp.isReed ? 1.45f : 1.15f) * scoopEnv;

                vibDelayEnv += (1.0f - vibDelayEnv) * vibDelayCoeff;
                const float vibHz = sp.isReed ? (5.4f + kampita * 1.4f) : (4.6f + kampita * 1.2f);
                vibPhase += vibHz / sr;
                if (vibPhase >= 1.0) vibPhase -= 1.0;

                const float rawVib = std::sin(static_cast<float>(vibPhase * kTwoPi));
                const float carnaticVib = rawVib + 0.18f * (rawVib * rawVib - 0.5f);
                const float vibDepthSemis = kampita * (0.06f + 0.42f * modWheel) * vibDelayEnv;

                driftPhase += 1.37 / sr;
                if (driftPhase >= 1.0) driftPhase -= 1.0;
                const float microDrift = std::sin(static_cast<float>(driftPhase * kTwoPi)) * 0.025f;

                const float finalMidi = currentPitch + pitchBendSemis + jaaruSemis + carnaticVib * vibDepthSemis + microDrift;
                const float freq = clampf(midiToHz(finalMidi), 45.f, sr * 0.42f);
                const double phaseInc = static_cast<double>(freq) / static_cast<double>(sr);

                phase += phaseInc;
                if (phase >= 1.0) phase -= 1.0;

                const float noise = nextNoise();
                const float filtNoise = noiseBpf.process(noise);
                chiffEnv *= chiffDecay;

                if (!sp.isReed) {
                    const float p = static_cast<float>(phase * kTwoPi);
                    const float h1 = std::sin(p);
                    const float h2 = std::sin(2.f * p + 0.15f);
                    const float h3 = std::sin(3.f * p);
                    const float h4 = std::sin(4.f * p);

                    const float ob = clampf(overblow * 0.75f + (smoothExpr - 0.5f) * 0.45f, 0.f, 1.2f);
                    const float h2Amt = (instIdx == 1 ? 0.22f : 0.38f) + ob * 0.42f;
                    const float h3Amt = (instIdx == 1 ? 0.08f : 0.18f) + ob * 0.24f;
                    const float h4Amt = (instIdx == 2 ? 0.10f : 0.05f) + ob * 0.10f;

                    float tone = h1 + h2 * h2Amt + h3 * h3Amt + h4 * h4Amt;
                    tone = std::tanh(tone * (0.75f + ob * 0.45f));

                    const float attackChiff = filtNoise * chiffEnv * (0.25f + chiffBuzz * 0.95f);
                    const float sustainAir  = filtNoise * (0.04f + chiffBuzz * (instIdx == 1 ? 0.22f : 0.14f)) * smoothExpr;

                    const float ampVib = 1.0f + rawVib * kampita * 0.08f * vibDelayEnv;
                    sig = (tone * 0.65f + attackChiff + sustainAir) * env * smoothExpr * ampVib;
                } else {
                    const float t = static_cast<float>(phase);
                    const float dt = static_cast<float>(phaseInc);

                    float saw = 2.f * t - 1.f;
                    saw -= polyBlep(t, dt);

                    const float pw = (instIdx == 5) ? 0.34f : 0.26f;
                    float t2 = t + pw;
                    if (t2 >= 1.f) t2 -= 1.f;
                    float saw2 = 2.f * t2 - 1.f - polyBlep(t2, dt);
                    float pulse = saw - saw2;

                    float rawReed = saw * 0.58f + pulse * 0.52f;

                    const float drive = 1.15f + overblow * 1.45f + chiffBuzz * 0.95f + smoothExpr * 0.65f;
                    const float bias  = 0.18f + chiffBuzz * 0.14f;
                    float reedTone = std::tanh(rawReed * drive + bias) - std::tanh(bias);

                    const float reedBuzz = filtNoise * (0.04f + chiffBuzz * 0.16f + chiffEnv * 0.35f);
                    const float ampVib = 1.0f + rawVib * kampita * 0.06f * vibDelayEnv;
                    sig = (reedTone * 0.52f + reedBuzz) * env * smoothExpr * ampVib;
                }

                sig = dynLpf.process(sig);
                sig = f1.process(sig);
                sig = f2.process(sig);
                sig = f3.process(sig);

                const float dcOut = sig - dcPrevX + 0.995f * dcPrevY;
                dcPrevX = sig;
                dcPrevY = dcOut;
                sig = dcOut;
            }

            float ottuSig = 0.f;
            if (ottuOn) {
                ottuPhase1 += ottuInc1; if (ottuPhase1 >= 1.0) ottuPhase1 -= 1.0;
                ottuPhase2 += ottuInc2; if (ottuPhase2 >= 1.0) ottuPhase2 -= 1.0;
                ottuPhase3 += ottuInc3; if (ottuPhase3 >= 1.0) ottuPhase3 -= 1.0;

                const float d1 = std::tanh((2.f * static_cast<float>(ottuPhase1) - 1.f) * 1.5f);
                const float d2 = std::tanh((2.f * static_cast<float>(ottuPhase2) - 1.f) * 1.2f);
                const float d3 = std::sin(static_cast<float>(ottuPhase3 * kTwoPi));
                ottuSig = ottuLpf.process((d1 * 0.55f + d2 * 0.35f + d3 * 0.25f) * 0.16f);
            }

            const float combined = (sig + ottuSig) * (0.25f + masterMix * 0.95f);

            float oL = 0.f, oR = 0.f;
            reverb.process(combined, hall, oL, oR);

            oL = std::tanh(oL * 0.95f);
            oR = std::tanh(oR * 0.95f);

            outL[i] = oL;
            outR[i] = oR;

            const float a = std::fabs(oL) > std::fabs(oR) ? std::fabs(oL) : std::fabs(oR);
            if (a > blockPeak) blockPeak = a;
        }

        return clampf(blockPeak, 0.f, 1.f);
    }

private:
    static inline float polyBlep(float t, float dt) {
        if (t < dt) {
            t /= dt;
            return t + t - t * t - 1.f;
        } else if (t > 1.f - dt) {
            t = (t - 1.f) / dt;
            return t * t + t + t + 1.f;
        }
        return 0.f;
    }

    inline float nextNoise() {
        uint32_t x = rngState;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rngState = x;
        return (static_cast<float>(x & 0xFFFFu) / 32768.f) - 1.f;
    }

    void updateFormants(bool force) {
        if (!force && !formantsDirty) return;
        formantsDirty = false;
        const InstrumentSpec& sp = kSpecs[instIdx];
        const float resScale = 0.35f + resonance * 1.05f;
        const float shift    = 1.12f - warmth * 0.24f;

        f1.setPeak(sr, sp.formant1Hz * shift, sp.formant1Q, sp.formant1Db * resScale);
        f2.setPeak(sr, sp.formant2Hz * shift, sp.formant2Q, sp.formant2Db * resScale);
        f3.setPeak(sr, sp.formant3Hz * shift, sp.formant3Q, sp.formant3Db * resScale);
        noiseBpf.setBandPass(sr, sp.noiseFreqHz * shift, sp.noiseQ);
    }

    float sr = 44100.f;
    int   instIdx = 3;
    float pressure = 0.72f, chiffBuzz = 0.45f, overblow = 0.35f;
    float jaaru = 0.42f, kampita = 0.38f, glide = 0.28f;
    bool  legato = true;
    float resonance = 0.65f, warmth = 0.50f;
    bool  ottuOn = false;
    int   shruti = 0;
    float hall = 0.38f, masterMix = 0.80f, modWheel = 0.85f;
    bool  formantsDirty = true;

    double phase = 0.0, subPhase = 0.0, vibPhase = 0.0, driftPhase = 0.0;
    double ottuPhase1 = 0.0, ottuPhase2 = 0.0, ottuPhase3 = 0.0;
    float  env = 0.f, chiffEnv = 0.f, scoopEnv = 0.f, vibDelayEnv = 0.f;
    float  currentPitch = 62.f, targetPitch = 62.f, velocity = 0.8f;
    float  pitchBendSemis = 0.f, smoothExpr = 0.85f;
    int    heldNotes[16] = {0};
    int    noteCount = 0;
    bool   gate = false;
    uint32_t rngState = 0x12345678u;

    Biquad f1, f2, f3, dynLpf, noiseBpf, ottuLpf;
    float  dcPrevX = 0.f, dcPrevY = 0.f;
    TempleReverb reverb;
};

} // namespace NaadhamCore

#endif
