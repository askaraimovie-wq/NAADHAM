#ifndef DISTRHO_PLUGIN_INFO_H_INCLUDED
#define DISTRHO_PLUGIN_INFO_H_INCLUDED

#define DISTRHO_PLUGIN_BRAND   "Noise Mu6ix"
#define DISTRHO_PLUGIN_NAME    "N6 NAADHAM"
#define DISTRHO_PLUGIN_URI     "https://noisemu6ix.studio/plugins/naadham"
#define DISTRHO_PLUGIN_CLAP_ID "studio.noisemu6ix.naadham"

#define DISTRHO_PLUGIN_HAS_UI          1
#define DISTRHO_PLUGIN_IS_RT_SAFE      1
#define DISTRHO_PLUGIN_IS_SYNTH        1
#define DISTRHO_PLUGIN_NUM_INPUTS      0
#define DISTRHO_PLUGIN_NUM_OUTPUTS     2
#define DISTRHO_PLUGIN_WANT_MIDI_INPUT 1
#define DISTRHO_PLUGIN_WANT_PROGRAMS   1

#define DISTRHO_UI_USE_NANOVG          1
#define DISTRHO_UI_DEFAULT_WIDTH       960
#define DISTRHO_UI_DEFAULT_HEIGHT      540
#define DISTRHO_UI_USER_RESIZABLE      0

enum NaadhamParameters {
    kParamInstrument = 0, // 0=Venu, 1=Bansuri, 2=Folk, 3=Bari, 4=Timiri, 5=Shehnai
    kParamPressure,       // Breath / Reed Pressure
    kParamChiffBuzz,      // Flute Attack Chiff / Nadaswaram Reed Buzz
    kParamOverblow,       // Harmonic Overblow / Brassiness
    kParamJaaru,          // Carnatic Pitch Scoop
    kParamKampita,        // Carnatic Vibrato / Gamakam
    kParamGlide,          // Legato Portamento Speed
    kParamLegato,         // Mono Legato Toggle (0 or 1)
    kParamResonance,      // Wood Body Formant Resonance
    kParamWarmth,         // Tone Warmth / Damping
    kParamOttuOn,         // Ottu Drone Switch (0 or 1)
    kParamShruti,         // Ottu Drone Root Note (0=C .. 11=B)
    kParamHall,           // Temple Hall Reverb Amount
    kParamMix,            // Master Output Level
    kParamModWheel,       // CC1 Expression / Mod Wheel
    kParamAudioLevel,     // Output Parameter: Live Waveform Meter
    kParamCount
};

enum NaadhamInstruments {
    kInstVenu = 0,
    kInstBansuri,
    kInstFolk,
    kInstBari,
    kInstTimiri,
    kInstShehnai,
    kInstCount
};

#endif
