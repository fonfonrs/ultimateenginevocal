#include "DeEsser.h"

namespace UVE::DSP
{
    void DeEsser::prepare(double sr, int maxChannels)
    {
        sampleRate = sr;
        channels = juce::jlimit(1, 2, maxChannels);
        envAttack = timeCoef(0.5f, sr);
        envRelease = timeCoef(40.f, sr);
        grAttack = timeCoef(1.f, sr);
        grRelease = timeCoef(60.f, sr);
        lastFrequency = -1.0;
        reset();
    }

    void DeEsser::reset() noexcept
    {
        for (auto& f : bandpass) f.reset();
        envelope = 0.f;
        gainReduction = 0.f;
        grDisplay = 0.f;
    }

    void DeEsser::setSettings(const Settings& s) noexcept
    {
        settings = s;
        if (s.frequencyHz != lastFrequency)
        {
            for (auto& f : bandpass)
                f.setBandpass(sampleRate, s.frequencyHz, 1.5);
            lastFrequency = s.frequencyHz;
        }
    }

    void DeEsser::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        if (! enabled)
        {
            grDisplay = 0.f;
            return;
        }

        const int numChannels = juce::jmin(buffer.getNumChannels(), channels);
        const int numSamples = buffer.getNumSamples();
        const float ratio = 1.f + juce::jlimit(0.f, 1.f, settings.amount) * 9.f;
        const float slope = 1.f - 1.f / ratio;

        float gr = gainReduction;
        float env = envelope;

        for (int i = 0; i < numSamples; ++i)
        {
            float band[2] { 0.f, 0.f };
            float detector = 0.f;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float x = buffer.getReadPointer(ch)[i];
                band[ch] = bandpass[ch].process(x);
                detector = std::max(detector, std::abs(band[ch]));
            }

            const float coef = detector > env ? envAttack : envRelease;
            env = coef * env + (1.f - coef) * detector;

            const float over = linToDb(env) - settings.thresholdDb;
            const float target = over > 0.f ? std::min(settings.rangeDb, over * slope) : 0.f;

            const float grCoef = target > gr ? grAttack : grRelease;
            gr = grCoef * gr + (1.f - grCoef) * target;

            const float gain = dbToLin(-gr);
            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer(ch);
                // Remove apenas a componente de sibilância e a reaplica atenuada.
                data[i] = data[i] - band[ch] + band[ch] * gain;
            }
        }

        envelope = env;
        gainReduction = gr;
        grDisplay = gr;
    }
}
