#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include "DSPUtils.h"

namespace UVE::DSP
{
    // Saturação com oversampling 2x (half-band IIR do JUCE) para reduzir aliasing.
    //  Tube      : tanh assimétrico (bias), gera harmônicos pares.
    //  Tape      : tanh simétrico, harmônicos ímpares suaves.
    //  Transistor: cúbico com limitação, harmônicos ímpares mais agressivos.
    class Saturation
    {
    public:
        enum class Type { Tube = 0, Tape = 1, Transistor = 2 };

        struct Settings
        {
            Type type = Type::Tube;
            float driveDb = 0.f;
            float toneDb = 0.f;     // inclinação: negativo escurece, positivo clareia
            float mixPct = 100.f;
            float outputDb = 0.f;
        };

        void prepare(double sampleRate, int maxBlockSize, int maxChannels);
        void reset() noexcept;
        void setSettings(const Settings& s) noexcept;
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;
        int getLatencySamples() const noexcept { return latencySamples; }

    private:
        float shape(float x) const noexcept;

        double sampleRate = 44100.0;
        int channels = 2;
        int latencySamples = 0;
        Settings settings;
        float driveLinear = 1.f, toneGain = 1.f, mix = 1.f, outputLinear = 1.f;
        float toneCoef = 0.f;

        std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
        juce::AudioBuffer<float> dryBuffer;
        DelayBuffer dryDelay[2];
        Biquad dcBlock[2];
        float toneState[2] { 0.f, 0.f };
    };
}
