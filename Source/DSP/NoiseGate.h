#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "DSPUtils.h"

namespace UVE::DSP
{
    // Gate / expander com lookahead de 5 ms: o detector enxerga o sinal antes
    // de ele chegar à saída, então a abertura acontece antes da palavra começar.
    class NoiseGate
    {
    public:
        enum class Mode { Gate = 0, Expander = 1 };

        struct Settings
        {
            Mode mode = Mode::Gate;
            float thresholdDb = -45.f;
            float rangeDb = -40.f;   // atenuação máxima (negativa)
            float attackMs = 1.f;
            float releaseMs = 120.f;
            float ratio = 2.f;       // usado só no expander
        };

        static constexpr float lookaheadMs = 5.f;

        void prepare(double sampleRate, int maxChannels);
        void reset() noexcept;
        void setSettings(const Settings& s) noexcept;
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;
        int getLatencySamples() const noexcept { return lookaheadSamples; }

    private:
        double sampleRate = 44100.0;
        int channels = 2;
        int lookaheadSamples = 1;
        DelayBuffer delays[2];
        Settings settings;
        float envelope = 0.f;
        float gain = 1.f;
        float envRelease = 0.f;
    };
}
