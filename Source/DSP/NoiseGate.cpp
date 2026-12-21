#include "NoiseGate.h"

namespace UVE::DSP
{
    void NoiseGate::prepare(double sr, int maxChannels)
    {
        sampleRate = sr;
        channels = juce::jlimit(1, 2, maxChannels);
        lookaheadSamples = std::max(1, (int) std::round(lookaheadMs * 0.001 * sr));
        for (auto& d : delays)
            d.prepare(lookaheadSamples + 2);
        envRelease = timeCoef(30.f, sr);
        reset();
    }

    void NoiseGate::reset() noexcept
    {
        for (auto& d : delays) d.reset();
        envelope = 0.f;
        gain = 1.f;
    }

    void NoiseGate::setSettings(const Settings& s) noexcept
    {
        settings = s;
    }

    void NoiseGate::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        const int numChannels = juce::jmin(buffer.getNumChannels(), channels);
        const int numSamples = buffer.getNumSamples();
        const float openCoef = timeCoef(settings.attackMs, sampleRate);
        const float closeCoef = timeCoef(settings.releaseMs, sampleRate);
        const float range = std::min(0.f, settings.rangeDb);
        const float expRatio = std::max(1.f, settings.ratio);
        const bool isExpander = settings.mode == Mode::Expander;

        float env = envelope;
        float g = gain;

        for (int i = 0; i < numSamples; ++i)
        {
            // Detector no sinal atual (à frente da saída, por causa do lookahead).
            float detector = 0.f;
            for (int ch = 0; ch < numChannels; ++ch)
                detector = std::max(detector, std::abs(buffer.getReadPointer(ch)[i]));

            env = std::max(detector, env * envRelease);
            const float levelDb = linToDb(env);

            float targetDb = 0.f;
            if (enabled && levelDb < settings.thresholdDb)
            {
                targetDb = isExpander
                    ? std::max(range, (levelDb - settings.thresholdDb) * (expRatio - 1.f))
                    : range;
            }

            const float target = dbToLin(targetDb);
            const float coef = target > g ? openCoef : closeCoef;
            g = coef * g + (1.f - coef) * target;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer(ch);
                const float delayed = delays[ch].read((float) lookaheadSamples);
                delays[ch].push(data[i]);
                data[i] = delayed * g;
            }
        }

        envelope = env;
        gain = g;
    }
}
