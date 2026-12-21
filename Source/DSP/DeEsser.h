#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "DSPUtils.h"

namespace UVE::DSP
{
    // De-esser em modo split-band: um passa-banda isola a faixa de sibilância,
    // o detector mede essa faixa e somente ela recebe a redução de ganho.
    class DeEsser
    {
    public:
        struct Settings
        {
            float frequencyHz = 6500.f;
            float thresholdDb = -22.f;
            float amount = 0.5f;   // 0..1, define a razão de compressão (1:1 a 1:10)
            float rangeDb = 8.f;   // redução máxima em dB
        };

        void prepare(double sampleRate, int maxChannels);
        void reset() noexcept;
        void setSettings(const Settings& s) noexcept;
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;
        float getGainReductionDb() const noexcept { return grDisplay; }

    private:
        double sampleRate = 44100.0;
        int channels = 2;
        Settings settings;
        Biquad bandpass[2];
        double lastFrequency = -1.0;
        float envelope = 0.f;
        float gainReduction = 0.f;
        float envAttack = 0.f, envRelease = 0.f, grAttack = 0.f, grRelease = 0.f;
        float grDisplay = 0.f;
    };
}
