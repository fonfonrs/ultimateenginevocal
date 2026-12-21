#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "DSPUtils.h"

namespace UVE::DSP
{
    // Delay sincronizado ao BPM do projeto, com feedback filtrado e modo ping-pong.
    class TempoDelay
    {
    public:
        enum class Division { Quarter = 0, Eighth, EighthDotted, Sixteenth };
        enum class Mode { Stereo = 0, PingPong = 1 };

        struct Settings
        {
            Division division = Division::Eighth;
            float bpm = 120.f;
            float feedbackPct = 35.f;
            float mixPct = 25.f;
            float widthPct = 80.f;
            Mode mode = Mode::Stereo;
            float lowCutHz = 120.f;
            float highCutHz = 7000.f;
        };

        static constexpr float maxDelaySeconds = 2.0f;

        void prepare(double sampleRate, int maxChannels);
        void reset() noexcept;
        void setSettings(const Settings& s) noexcept;
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;

        // Tempo do delay em segundos para a configuração atual.
        static float beatsFor(Division d) noexcept;

    private:
        double sampleRate = 44100.0;
        int channels = 2;
        Settings settings;
        DelayBuffer line[2];
        Biquad highpass[2], lowpass[2];
        float currentDelay = -1.f;
        float targetDelay = 1.f;
    };
}
