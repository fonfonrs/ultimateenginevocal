#include "Saturation.h"

namespace UVE::DSP
{
    void Saturation::prepare(double sr, int maxBlockSize, int maxChannels)
    {
        sampleRate = sr;
        channels = juce::jlimit(1, 2, maxChannels);

        oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
            (size_t) channels, 1,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        oversampling->initProcessing((size_t) maxBlockSize);

        latencySamples = (int) std::lround((double) oversampling->getLatencyInSamples());
        for (auto& d : dryDelay)
            d.prepare(latencySamples + 4);

        dryBuffer.setSize(channels, maxBlockSize);
        toneCoef = 1.f - std::exp(-2.f * juce::MathConstants<float>::pi * 1000.f / (float) sr);
        for (auto& f : dcBlock)
            f.setHighpass(sr, 20.0, 0.707);

        reset();
    }

    void Saturation::reset() noexcept
    {
        if (oversampling) oversampling->reset();
        for (auto& d : dryDelay) d.reset();
        for (auto& f : dcBlock) f.reset();
        toneState[0] = toneState[1] = 0.f;
    }

    void Saturation::setSettings(const Settings& s) noexcept
    {
        settings = s;
        driveLinear = dbToLin(s.driveDb);
        toneGain = dbToLin(s.toneDb);
        mix = juce::jlimit(0.f, 1.f, s.mixPct * 0.01f);
        outputLinear = dbToLin(s.outputDb);
    }

    float Saturation::shape(float x) const noexcept
    {
        switch (settings.type)
        {
            case Type::Tube:
            {
                constexpr float bias = 0.12f;
                return std::tanh(x + bias) - std::tanh(bias);
            }
            case Type::Tape:
                return std::tanh(x);
            case Type::Transistor:
                return juce::jlimit(-1.f, 1.f, 1.5f * x - 0.5f * x * x * x);
        }
        return x;
    }

    void Saturation::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        const int numChannels = juce::jmin(buffer.getNumChannels(), channels);
        const int numSamples = buffer.getNumSamples();

        // Cópia do sinal seco, alinhada ao caminho com oversampling.
        for (int ch = 0; ch < numChannels; ++ch)
            dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

        juce::dsp::AudioBlock<float> block(buffer);
        auto upsampled = oversampling->processSamplesUp(block);

        if (enabled)
        {
            for (size_t ch = 0; ch < upsampled.getNumChannels(); ++ch)
            {
                float* d = upsampled.getChannelPointer(ch);
                for (size_t i = 0; i < upsampled.getNumSamples(); ++i)
                    d[i] = shape(d[i] * driveLinear);
            }
        }

        oversampling->processSamplesDown(block);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            const auto* dry = dryBuffer.getReadPointer(ch);

            for (int i = 0; i < numSamples; ++i)
            {
                float wet = data[i];

                if (enabled)
                {
                    wet = dcBlock[ch].process(wet);

                    // Inclinação de tom: separa graves (lowpass de 1 kHz) e agudos.
                    toneState[ch] += toneCoef * (wet - toneState[ch]);
                    const float high = wet - toneState[ch];
                    wet = toneState[ch] + high * toneGain;
                }

                const float delayedDry = dryDelay[ch].read((float) latencySamples);
                dryDelay[ch].push(dry[i]);

                const float effectiveMix = enabled ? mix : 0.f;
                data[i] = (delayedDry * (1.f - effectiveMix) + wet * effectiveMix) * (enabled ? outputLinear : 1.f);
            }
        }
    }
}
