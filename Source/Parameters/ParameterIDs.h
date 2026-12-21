#pragma once

// IDs de parâmetros. São gravados nos projetos do DAW: NUNCA renomear
// nem reutilizar um ID com outro significado. Novos parâmetros = novos IDs.

namespace UVE::ID
{
    // Globais
    inline constexpr const char* inputGain  = "inputGain";   // dB, -24..+24
    inline constexpr const char* outputGain = "outputGain";  // dB, -24..+24
    inline constexpr const char* mix        = "mix";         // %, 0..100
    inline constexpr const char* bypass     = "bypass";      // bool

    // EQ paramétrico: 8 bandas. Nomes montados como eq1Freq, eq1Gain, eq1Q, eq1Type, eq1On.
    inline constexpr int eqBandCount = 8;
    inline constexpr const char* eqPrefix = "eq";

    // Noise control
    inline constexpr const char* gateOn        = "gateOn";        // bool
    inline constexpr const char* gateMode      = "gateMode";      // 0 Gate, 1 Expander
    inline constexpr const char* gateThreshold = "gateThreshold"; // dB, -80..0
    inline constexpr const char* gateRange     = "gateRange";     // dB, -60..0
    inline constexpr const char* gateAttack    = "gateAttack";    // ms
    inline constexpr const char* gateRelease   = "gateRelease";   // ms
    inline constexpr const char* gateRatio     = "gateRatio";     // 1..8 (expander)

    // De-esser
    inline constexpr const char* deEsserOn        = "deEsserOn";
    inline constexpr const char* deEsserFreq      = "deEsserFreq";      // Hz
    inline constexpr const char* deEsserThreshold = "deEsserThreshold"; // dB
    inline constexpr const char* deEsserAmount    = "deEsserAmount";    // %
    inline constexpr const char* deEsserRange     = "deEsserRange";     // dB máx.

    // Compressor
    inline constexpr const char* compOn        = "compOn";
    inline constexpr const char* compModel     = "compModel";     // 0 FET, 1 VCA, 2 Optical
    inline constexpr const char* compThreshold = "compThreshold"; // dB
    inline constexpr const char* compRatio     = "compRatio";
    inline constexpr const char* compAttack    = "compAttack";    // ms
    inline constexpr const char* compRelease   = "compRelease";   // ms
    inline constexpr const char* compKnee      = "compKnee";      // dB
    inline constexpr const char* compMakeup    = "compMakeup";    // dB

    // Saturação / exciter
    inline constexpr const char* satOn     = "satOn";
    inline constexpr const char* satType   = "satType";   // 0 Tube, 1 Tape, 2 Transistor
    inline constexpr const char* satDrive  = "satDrive";  // dB
    inline constexpr const char* satTone   = "satTone";   // dB
    inline constexpr const char* satMix    = "satMix";    // %
    inline constexpr const char* satOutput = "satOutput"; // dB

    // Delay sincronizado
    inline constexpr const char* dlyOn       = "dlyOn";
    inline constexpr const char* dlyDivision = "dlyDivision"; // 0 1/4, 1 1/8, 2 1/8 pontuada, 3 1/16
    inline constexpr const char* dlyFeedback = "dlyFeedback"; // %
    inline constexpr const char* dlyMix      = "dlyMix";      // %
    inline constexpr const char* dlyWidth    = "dlyWidth";    // %
    inline constexpr const char* dlyMode     = "dlyMode";     // 0 Stereo, 1 Ping Pong
    inline constexpr const char* dlyLowCut   = "dlyLowCut";   // Hz
    inline constexpr const char* dlyHighCut  = "dlyHighCut";  // Hz

    // Reverb
    inline constexpr const char* revOn       = "revOn";
    inline constexpr const char* revMode     = "revMode";     // 0 Room, 1 Plate, 2 Hall, 3 Chamber
    inline constexpr const char* revDecay    = "revDecay";    // %
    inline constexpr const char* revPreDelay = "revPreDelay"; // ms
    inline constexpr const char* revSize     = "revSize";     // %
    inline constexpr const char* revDamping  = "revDamping";  // %
    inline constexpr const char* revWidth    = "revWidth";    // %
    inline constexpr const char* revMix      = "revMix";      // %
    inline constexpr const char* revLowCut   = "revLowCut";   // Hz
    inline constexpr const char* revHighCut  = "revHighCut";  // Hz

    // Plosivas
    inline constexpr const char* plsOn        = "plsOn";
    inline constexpr const char* plsThreshold = "plsThreshold"; // dB
    inline constexpr const char* plsRange     = "plsRange";     // dB máx.

    // EQ Mid/Side (todo o EQ em M/S quando ligado)
    inline constexpr const char* eqMidSide = "eqMidSide";

    // Microfone (aproximação tonal)
    inline constexpr const char* micOn        = "micOn";
    inline constexpr const char* micSource    = "micSource";    // índice do perfil de origem
    inline constexpr const char* micTarget    = "micTarget";    // índice do perfil de destino
    inline constexpr const char* micIntensity = "micIntensity"; // %
    inline constexpr const char* micProximity = "micProximity"; // dB, 0..6
    inline constexpr const char* micPresence  = "micPresence";  // dB, -6..6
    inline constexpr const char* micAir       = "micAir";       // dB, -6..6
    inline constexpr const char* micCharacter = "micCharacter"; // %
    inline constexpr const char* micOutput    = "micOutput";    // dB, -12..12

    // Largura estéreo
    inline constexpr const char* widthOn     = "widthOn";
    inline constexpr const char* widthAmount = "widthAmount"; // %, 0..200
}
