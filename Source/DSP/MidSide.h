#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace UVE::DSP
{
    // Conversão L/R <-> M/S in place. Canal 0 vira M (mid), canal 1 vira S (side).
    // Sinal mono (L = R) gera S = 0, então a conversão não altera nada nele.
    inline void encodeMidSide(juce::AudioBuffer<float>& buffer) noexcept
    {
        if (buffer.getNumChannels() < 2) return;
        auto* l = buffer.getWritePointer(0);
        auto* r = buffer.getWritePointer(1);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float m = 0.5f * (l[i] + r[i]);
            const float s = 0.5f * (l[i] - r[i]);
            l[i] = m;
            r[i] = s;
        }
    }

    inline void decodeMidSide(juce::AudioBuffer<float>& buffer) noexcept
    {
        if (buffer.getNumChannels() < 2) return;
        auto* m = buffer.getWritePointer(0);
        auto* s = buffer.getWritePointer(1);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float l = m[i] + s[i];
            const float r = m[i] - s[i];
            m[i] = l;
            s[i] = r;
        }
    }
}
