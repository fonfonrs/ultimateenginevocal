#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace UVE::DSP
{
    // Largura estéreo mid/side: 0 % = mono, 100 % = original, 200 % = lateral dobrada.
    // Para sinal mono (L = R) o componente lateral é zero: nenhuma alteração de fase.
    class StereoWidth
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            smoothed.reset(sampleRate, 0.05);
            smoothed.setCurrentAndTargetValue(1.f);
        }

        void setWidthPercent(float percent) noexcept
        {
            smoothed.setTargetValue(juce::jlimit(0.f, 2.f, percent * 0.01f));
        }

        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
        {
            if (! enabled || buffer.getNumChannels() < 2)
                return;

            auto* left = buffer.getWritePointer(0);
            auto* right = buffer.getWritePointer(1);
            const int n = buffer.getNumSamples();

            for (int i = 0; i < n; ++i)
            {
                const float w = smoothed.getNextValue();
                const float mid = 0.5f * (left[i] + right[i]);
                const float side = 0.5f * (left[i] - right[i]) * w;
                left[i] = mid + side;
                right[i] = mid - side;
            }
        }

    private:
        juce::SmoothedValue<float> smoothed { 1.f };
    };
}
