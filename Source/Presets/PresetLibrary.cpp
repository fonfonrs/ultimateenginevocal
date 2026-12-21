#include "PresetLibrary.h"
#include "../Parameters/ParameterIDs.h"

namespace UVE
{
    const std::vector<FactoryPreset>& getFactoryPresets()
    {
        // Notas: Tipo de banda EQ: 0 Bell, 1 Low Shelf, 2 High Shelf, 3 High Pass, 4 Low Pass, 5 Notch.
        static const std::vector<FactoryPreset> presets {
            { "Rap Vocal", "Rap", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 85 },
                { "eq3Gain", -2.5f }, { "eq5Gain", 2.5f },
                { "gateOn", 1 }, { "gateThreshold", -48 }, { "gateRange", -30 },
                { "deEsserOn", 1 }, { "deEsserFreq", 6500 }, { "deEsserThreshold", -22 }, { "deEsserAmount", 45 }, { "deEsserRange", 6 },
                { "compOn", 1 }, { "compModel", 1 }, { "compThreshold", -16 }, { "compRatio", 3.5f }, { "compAttack", 8 }, { "compRelease", 110 }, { "compKnee", 6 }, { "compMakeup", 3 },
                { "satOn", 1 }, { "satType", 0 }, { "satDrive", 3 }, { "satMix", 25 },
                { "revOn", 1 }, { "revMode", 0 }, { "revDecay", 15 }, { "revPreDelay", 10 }, { "revMix", 8 } } },

            { "Trap Vocal", "Trap", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 100 },
                { "eq3Gain", -3 }, { "eq8Gain", 1.5f },
                { "deEsserOn", 1 }, { "deEsserThreshold", -20 }, { "deEsserAmount", 50 },
                { "compOn", 1 }, { "compModel", 0 }, { "compThreshold", -14 }, { "compRatio", 6 }, { "compAttack", 2 }, { "compRelease", 60 }, { "compMakeup", 4 },
                { "satOn", 1 }, { "satType", 2 }, { "satDrive", 6 }, { "satTone", 2 }, { "satMix", 35 },
                { "dlyOn", 1 }, { "dlyDivision", 1 }, { "dlyFeedback", 30 }, { "dlyMix", 18 }, { "dlyWidth", 70 },
                { "revOn", 1 }, { "revMode", 1 }, { "revDecay", 30 }, { "revPreDelay", 15 }, { "revMix", 12 } } },

            { "Melodic Rap", "Rap", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 90 },
                { "deEsserOn", 1 }, { "deEsserThreshold", -24 }, { "deEsserAmount", 40 },
                { "compOn", 1 }, { "compModel", 2 }, { "compThreshold", -20 }, { "compRatio", 2.5f }, { "compAttack", 15 }, { "compRelease", 220 }, { "compMakeup", 2 },
                { "satOn", 1 }, { "satType", 1 }, { "satDrive", 2 }, { "satMix", 20 },
                { "dlyOn", 1 }, { "dlyDivision", 0 }, { "dlyFeedback", 30 }, { "dlyMix", 15 },
                { "revOn", 1 }, { "revMode", 2 }, { "revDecay", 45 }, { "revPreDelay", 25 }, { "revSize", 60 }, { "revMix", 18 } } },

            { "Drill Vocal", "Drill", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 120 },
                { "eq4Gain", 2 },
                { "gateOn", 1 }, { "gateThreshold", -42 },
                { "deEsserOn", 1 }, { "deEsserFreq", 7000 }, { "deEsserThreshold", -20 }, { "deEsserAmount", 60 },
                { "compOn", 1 }, { "compModel", 0 }, { "compThreshold", -15 }, { "compRatio", 5 }, { "compAttack", 4 }, { "compRelease", 70 }, { "compMakeup", 3 },
                { "satOn", 1 }, { "satType", 2 }, { "satDrive", 8 }, { "satMix", 30 },
                { "revOn", 1 }, { "revMode", 0 }, { "revDecay", 15 }, { "revMix", 6 } } },

            { "Aggressive Vocal", "Aggressive", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 110 },
                { "eq5Gain", 3 },
                { "gateOn", 1 }, { "gateThreshold", -40 },
                { "deEsserOn", 1 }, { "deEsserThreshold", -20 }, { "deEsserAmount", 55 }, { "deEsserRange", 10 },
                { "compOn", 1 }, { "compModel", 0 }, { "compThreshold", -20 }, { "compRatio", 8 }, { "compAttack", 1 }, { "compRelease", 50 }, { "compKnee", 2 }, { "compMakeup", 5 },
                { "satOn", 1 }, { "satType", 2 }, { "satDrive", 14 }, { "satTone", 3 }, { "satMix", 60 } } },

            { "Clean Vocal", "Clean", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 80 },
                { "deEsserOn", 1 }, { "deEsserThreshold", -24 }, { "deEsserAmount", 35 },
                { "gateOn", 1 }, { "gateThreshold", -55 }, { "gateRange", -25 },
                { "compOn", 1 }, { "compModel", 1 }, { "compThreshold", -22 }, { "compRatio", 2.5f }, { "compAttack", 20 }, { "compRelease", 150 }, { "compKnee", 8 }, { "compMakeup", 2 } } },

            { "Vocal Presence", "Presence", {
                { "eq5Freq", 2500 }, { "eq5Gain", 3 }, { "eq5Q", 1.2f },
                { "eq7Gain", 2 },
                { "deEsserOn", 1 }, { "deEsserThreshold", -22 },
                { "compOn", 1 }, { "compModel", 1 }, { "compThreshold", -18 }, { "compRatio", 3 }, { "compAttack", 10 }, { "compRelease", 100 }, { "compMakeup", 2 },
                { "satOn", 1 }, { "satType", 1 }, { "satDrive", 4 }, { "satTone", 2 }, { "satMix", 20 } } },

            { "Warm Vocal", "Warm", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 90 },
                { "eq2On", 1 }, { "eq2Type", 1 }, { "eq2Freq", 200 }, { "eq2Gain", 1.5f },
                { "eq8On", 1 }, { "eq8Type", 2 }, { "eq8Freq", 10000 }, { "eq8Gain", -2 },
                { "compOn", 1 }, { "compModel", 2 }, { "compThreshold", -18 }, { "compRatio", 2.5f }, { "compAttack", 15 }, { "compRelease", 180 }, { "compMakeup", 2 },
                { "satOn", 1 }, { "satType", 0 }, { "satDrive", 5 }, { "satTone", -1 }, { "satMix", 35 },
                { "revOn", 1 }, { "revMode", 1 }, { "revDecay", 25 }, { "revMix", 10 } } },

            { "Airy Vocal", "Airy", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 100 },
                { "eq8On", 1 }, { "eq8Type", 2 }, { "eq8Freq", 12000 }, { "eq8Gain", 3 },
                { "compOn", 1 }, { "compModel", 1 }, { "compThreshold", -20 }, { "compRatio", 2 },
                { "dlyOn", 1 }, { "dlyDivision", 2 }, { "dlyFeedback", 25 }, { "dlyMix", 12 }, { "dlyHighCut", 9000 },
                { "revOn", 1 }, { "revMode", 1 }, { "revDecay", 50 }, { "revPreDelay", 30 }, { "revDamping", 25 }, { "revMix", 25 }, { "revHighCut", 14000 } } },

            { "Background Vocals", "Background", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 200 },
                { "deEsserOn", 1 }, { "deEsserThreshold", -26 }, { "deEsserAmount", 40 },
                { "compOn", 1 }, { "compModel", 1 }, { "compThreshold", -22 }, { "compRatio", 2 },
                { "revOn", 1 }, { "revMode", 2 }, { "revDecay", 60 }, { "revPreDelay", 40 }, { "revSize", 70 }, { "revDamping", 60 }, { "revMix", 35 }, { "revLowCut", 250 }, { "revHighCut", 6000 },
                { "widthOn", 1 }, { "widthAmount", 150 } } },

            { "Adlibs", "Adlibs", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 150 },
                { "compOn", 1 }, { "compModel", 0 }, { "compThreshold", -18 }, { "compRatio", 4 }, { "compAttack", 3 }, { "compRelease", 60 },
                { "dlyOn", 1 }, { "dlyDivision", 2 }, { "dlyFeedback", 40 }, { "dlyMix", 35 }, { "dlyMode", 1 }, { "dlyWidth", 90 },
                { "revOn", 1 }, { "revMode", 0 }, { "revDecay", 25 }, { "revMix", 15 } } },

            { "Vocal Bus", "Bus", {
                { "eq1On", 1 }, { "eq1Type", 3 }, { "eq1Freq", 60 },
                { "deEsserOn", 1 }, { "deEsserThreshold", -20 }, { "deEsserAmount", 30 },
                { "compOn", 1 }, { "compModel", 1 }, { "compThreshold", -14 }, { "compRatio", 2 }, { "compAttack", 30 }, { "compRelease", 200 }, { "compKnee", 10 }, { "compMakeup", 1 },
                { "satOn", 1 }, { "satType", 0 }, { "satDrive", 2 }, { "satMix", 20 },
                { "widthOn", 1 }, { "widthAmount", 110 },
                { "revOn", 1 }, { "revMode", 0 }, { "revDecay", 15 }, { "revMix", 5 } } },
        };
        return presets;
    }

    void resetAllParameters(juce::AudioProcessorValueTreeState& apvts)
    {
        for (auto* p : apvts.processor.getParameters())
            p->setValueNotifyingHost(p->getDefaultValue());
    }

    void applyPreset(juce::AudioProcessorValueTreeState& apvts, const FactoryPreset& preset)
    {
        resetAllParameters(apvts);

        for (const auto& [id, value] : preset.values)
        {
            if (auto* param = apvts.getParameter(id))
                param->setValueNotifyingHost(param->convertTo0to1(value));
        }
    }
}
