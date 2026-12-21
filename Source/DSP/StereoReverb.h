#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "DSPUtils.h"

namespace UVE::DSP
{
    // Reverb estéreo baseado no juce::dsp::Reverb (algoritmo Freeverb, domínio público).
    // Os modos Room, Plate, Hall e Chamber mudam tamanho e amortecimento de referência.
    // Não é um algoritmo comercial: é uma base sólida, marcada como limitação no README.
    class StereoReverb
    {
    public:
        enum class Mode { Room = 0, Plate = 1, Hall = 2, Chamber = 3 };

        struct Settings
        {
            Mode mode = Mode::Plate;
            float decayPct = 40.f;
            float preDelayMs = 20.f;
            float sizePct = 50.f;
            float dampingPct = 50.f;
            float widthPct = 100.f;
            float mixPct = 20.f;
            float lowCutHz = 150.f;
            float highCutHz = 9000.f;
        };

        void prepare(double sampleRate, int maxBlockSize, int maxChannels);
        void reset() noexcept;
        void setSettings(const Settings& s) noexcept;
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;

    private:
        double sampleRate = 44100.0;
        int channels = 2;
        Settings settings;
        juce::dsp::Reverb reverb;
        juce::AudioBuffer<float> wetBuffer;
        DelayBuffer preDelay[2];
        Biquad highpass[2], lowpass[2];
        float preDelaySamples = 1.f;
    };
}
