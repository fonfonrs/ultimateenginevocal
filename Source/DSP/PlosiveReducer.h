#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "DSPUtils.h"

namespace UVE::DSP
{
    // Redução de plosivas: a parte grave (abaixo de ~120 Hz) é separada do sinal
    // e atenuada só quando seu nível ultrapassa o threshold. O agudo não é tocado.
    class PlosiveReducer
    {
    public:
        struct Settings
        {
            float thresholdDb = -18.f;   // nível do grave (abaixo de 120 Hz) que dispara a redução
            float rangeDb = 10.f;        // redução máxima
        };

        void prepare(double sampleRate, int maxChannels);
        void reset() noexcept;
        void setSettings(const Settings& s) noexcept { settings = s; }
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;

    private:
        double sr = 44100.0;
        int channels = 2;
        Settings settings;
        Biquad lowpass[2];
        float envelope = 0.f, gain = 0.f;
        float envAttack = 0.f, envRelease = 0.f, grAttack = 0.f, grRelease = 0.f;
    };
}
