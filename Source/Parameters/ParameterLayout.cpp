#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterIDs.h"
#include "../PluginProcessor.h"
#include "../DSP/MicrophoneModel.h"

namespace UVE
{
    namespace
    {
        using Params = std::vector<std::unique_ptr<juce::RangedAudioParameter>>;

        void addFloat(Params& p, const char* id, const char* name,
                      float lo, float hi, float def, float skew = 1.f, float step = 0.01f)
        {
            p.push_back(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID { id, 1 }, name,
                juce::NormalisableRange<float>(lo, hi, step, skew), def));
        }

        void addBool(Params& p, const char* id, const char* name, bool def)
        {
            p.push_back(std::make_unique<juce::AudioParameterBool>(
                juce::ParameterID { id, 1 }, name, def));
        }

        void addChoice(Params& p, const char* id, const char* name,
                       const juce::StringArray& choices, int def)
        {
            p.push_back(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { id, 1 }, name, choices, def));
        }
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        Params params;

        // Globais
        addFloat(params, ID::inputGain,  "Input Gain",  -24.f, 24.f, 0.f);
        addFloat(params, ID::outputGain, "Output Gain", -24.f, 24.f, 0.f);
        addFloat(params, ID::mix,        "Mix",          0.f, 100.f, 100.f, 1.f, 0.1f);
        addBool (params, ID::bypass,     "Bypass", false);

        // EQ: 8 bandas
        const juce::StringArray typeNames { "Bell", "Low Shelf", "High Shelf",
                                            "High Pass", "Low Pass", "Notch" };
        const float defaultFreqs[ID::eqBandCount] { 80.f, 200.f, 500.f, 1000.f,
                                                    2500.f, 5000.f, 10000.f, 16000.f };

        for (int band = 1; band <= ID::eqBandCount; ++band)
        {
            const auto idx = juce::String(band);
            const auto base = juce::String(ID::eqPrefix) + idx;
            const auto nameBase = "EQ " + idx + " ";

            addFloat(params, (base + "Freq").toRawUTF8(), (nameBase + "Freq").toRawUTF8(),
                     20.f, 20000.f, defaultFreqs[band - 1], 0.25f, 0.01f);
            addFloat(params, (base + "Gain").toRawUTF8(), (nameBase + "Gain").toRawUTF8(),
                     -18.f, 18.f, 0.f);
            addFloat(params, (base + "Q").toRawUTF8(), (nameBase + "Q").toRawUTF8(),
                     0.1f, 18.f, 0.707f, 0.5f, 0.001f);
            addChoice(params, (base + "Type").toRawUTF8(), (nameBase + "Type").toRawUTF8(),
                      typeNames, 0);
            addBool(params, (base + "On").toRawUTF8(), (nameBase + "On").toRawUTF8(), band <= 4);
        }

        // Noise control
        addBool  (params, ID::gateOn, "Gate On", false);
        addChoice(params, ID::gateMode, "Gate Mode", { "Gate", "Expander" }, 0);
        addFloat (params, ID::gateThreshold, "Gate Threshold", -80.f, 0.f, -45.f);
        addFloat (params, ID::gateRange,     "Gate Range",     -60.f, 0.f, -40.f);
        addFloat (params, ID::gateAttack,    "Gate Attack",     0.1f, 50.f, 1.f, 0.4f);
        addFloat (params, ID::gateRelease,   "Gate Release",    5.f, 1000.f, 120.f, 0.4f);
        addFloat (params, ID::gateRatio,     "Gate Ratio",      1.f, 8.f, 2.f);

        // De-esser
        addBool  (params, ID::deEsserOn, "De-Esser On", false);
        addFloat (params, ID::deEsserFreq, "De-Esser Freq", 2000.f, 12000.f, 6500.f, 0.5f, 1.f);
        addFloat (params, ID::deEsserThreshold, "De-Esser Threshold", -60.f, 0.f, -22.f);
        addFloat (params, ID::deEsserAmount, "De-Esser Amount", 0.f, 100.f, 50.f, 1.f, 0.1f);
        addFloat (params, ID::deEsserRange, "De-Esser Range", 0.f, 18.f, 8.f);

        // Compressor
        addBool  (params, ID::compOn, "Compressor On", false);
        addChoice(params, ID::compModel, "Compressor Model", { "FET", "VCA", "Optical" }, 1);
        addFloat (params, ID::compThreshold, "Comp Threshold", -60.f, 0.f, -18.f);
        addFloat (params, ID::compRatio,     "Comp Ratio",      1.f, 20.f, 3.f, 0.5f);
        addFloat (params, ID::compAttack,    "Comp Attack",   0.05f, 200.f, 10.f, 0.4f);
        addFloat (params, ID::compRelease,   "Comp Release",     5.f, 2000.f, 120.f, 0.4f);
        addFloat (params, ID::compKnee,      "Comp Knee",        0.f, 12.f, 6.f);
        addFloat (params, ID::compMakeup,    "Comp Makeup",    -12.f, 24.f, 0.f);

        // Saturation
        addBool  (params, ID::satOn, "Saturation On", false);
        addChoice(params, ID::satType, "Saturation Type", { "Tube", "Tape", "Transistor" }, 0);
        addFloat (params, ID::satDrive,  "Sat Drive",  0.f, 24.f, 6.f);
        addFloat (params, ID::satTone,   "Sat Tone",  -6.f, 6.f, 0.f);
        addFloat (params, ID::satMix,    "Sat Mix",    0.f, 100.f, 100.f, 1.f, 0.1f);
        addFloat (params, ID::satOutput, "Sat Output", -12.f, 12.f, 0.f);

        // Delay
        addBool  (params, ID::dlyOn, "Delay On", false);
        addChoice(params, ID::dlyDivision, "Delay Division", { "1/4", "1/8", "1/8 Dotted", "1/16" }, 1);
        addFloat (params, ID::dlyFeedback, "Delay Feedback", 0.f, 95.f, 35.f);
        addFloat (params, ID::dlyMix,      "Delay Mix",      0.f, 100.f, 25.f);
        addFloat (params, ID::dlyWidth,    "Delay Width",    0.f, 100.f, 80.f);
        addChoice(params, ID::dlyMode, "Delay Mode", { "Stereo", "Ping Pong" }, 0);
        addFloat (params, ID::dlyLowCut,  "Delay Low Cut",   20.f, 1000.f, 120.f, 0.4f);
        addFloat (params, ID::dlyHighCut, "Delay High Cut", 1000.f, 20000.f, 7000.f, 0.4f);

        // Reverb
        addBool  (params, ID::revOn, "Reverb On", false);
        addChoice(params, ID::revMode, "Reverb Mode", { "Room", "Plate", "Hall", "Chamber" }, 1);
        addFloat (params, ID::revDecay,    "Rev Decay",     0.f, 100.f, 40.f);
        addFloat (params, ID::revPreDelay, "Rev Pre-Delay", 0.f, 200.f, 20.f);
        addFloat (params, ID::revSize,     "Rev Size",      0.f, 100.f, 50.f);
        addFloat (params, ID::revDamping,  "Rev Damping",   0.f, 100.f, 50.f);
        addFloat (params, ID::revWidth,    "Rev Width",     0.f, 100.f, 100.f);
        addFloat (params, ID::revMix,      "Rev Mix",       0.f, 100.f, 20.f);
        addFloat (params, ID::revLowCut,   "Rev Low Cut",  20.f, 1000.f, 150.f, 0.4f);
        addFloat (params, ID::revHighCut,  "Rev High Cut", 1000.f, 20000.f, 9000.f, 0.4f);

        // Plosivas
        addBool (params, ID::plsOn, "Plosive On", false);
        addFloat(params, ID::plsThreshold, "Plosive Threshold", -40.f, 0.f, -18.f);
        addFloat(params, ID::plsRange, "Plosive Range", 0.f, 18.f, 10.f);

        // EQ Mid/Side
        addBool (params, ID::eqMidSide, "EQ Mid/Side", false);

        // Microfone
        addBool  (params, ID::micOn, "Mic On", false);
        addChoice(params, ID::micSource, "Mic Source", DSP::getMicProfileNames(), 1);
        addChoice(params, ID::micTarget, "Mic Target", DSP::getMicProfileNames(), 2);
        addFloat (params, ID::micIntensity, "Mic Intensity", 0.f, 100.f, 100.f, 1.f, 0.1f);
        addFloat (params, ID::micProximity, "Mic Proximity", 0.f, 6.f, 0.f);
        addFloat (params, ID::micPresence,  "Mic Presence", -6.f, 6.f, 0.f);
        addFloat (params, ID::micAir,       "Mic Air", -6.f, 6.f, 0.f);
        addFloat (params, ID::micCharacter, "Mic Character", 0.f, 100.f, 0.f, 1.f, 0.1f);
        addFloat (params, ID::micOutput,    "Mic Output", -12.f, 12.f, 0.f);

        // Largura estéreo
        addBool (params, ID::widthOn, "Width On", false);
        addFloat(params, ID::widthAmount, "Width", 0.f, 200.f, 100.f);

        return { params.begin(), params.end() };
    }
}
