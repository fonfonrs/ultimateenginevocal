#include "PlosiveReducer.h"

namespace UVE::DSP
{
    void PlosiveReducer::prepare(double sampleRate, int maxChannels)
    {
        sr = sampleRate;
        channels = juce::jlimit(1, 2, maxChannels);
        for (auto& f : lowpass) f.setLowpass(sr, 120.0, 0.707);
        envAttack = timeCoef(1.f, sr);
        envRelease = timeCoef(40.f, sr);
        grAttack = timeCoef(2.f, sr);
        grRelease = timeCoef(80.f, sr);
        reset();
    }

    void PlosiveReducer::reset() noexcept
    {
        for (auto& f : lowpass) f.reset();
        envelope = 0.f;
        gain = 0.f;
    }

    void PlosiveReducer::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        if (! enabled)
            return;

        const int numChannels = juce::jmin(buffer.getNumChannels(), channels);
        const int numSamples = buffer.getNumSamples();
        const float slope = 0.75f;   // 1:4 sobre o grave acima do threshold

        float env = envelope, gr = gain;
        for (int i = 0; i < numSamples; ++i)
        {
            float low[2] { 0.f, 0.f };
            float detector = 0.f;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                low[ch] = lowpass[ch].process(buffer.getReadPointer(ch)[i]);
                detector = std::max(detector, std::abs(low[ch]));
            }

            const float coef = detector > env ? envAttack : envRelease;
            env = coef * env + (1.f - coef) * detector;

            const float over = linToDb(env) - settings.thresholdDb;
            const float target = over > 0.f ? std::min(settings.rangeDb, over * slope) : 0.f;
            const float grCoef = target > gr ? grAttack : grRelease;
            gr = grCoef * gr + (1.f - grCoef) * target;

            const float g = dbToLin(-gr);
            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer(ch);
                data[i] = data[i] - low[ch] + low[ch] * g;
            }
        }
        envelope = env;
        gain = gr;
    }
}
