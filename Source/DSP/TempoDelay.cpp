#include "TempoDelay.h"

namespace UVE::DSP
{
    float TempoDelay::beatsFor(Division d) noexcept
    {
        switch (d)
        {
            case Division::Quarter:      return 1.0f;
            case Division::Eighth:       return 0.5f;
            case Division::EighthDotted: return 0.75f;
            case Division::Sixteenth:    return 0.25f;
        }
        return 0.5f;
    }

    void TempoDelay::prepare(double sr, int maxChannels)
    {
        sampleRate = sr;
        channels = juce::jlimit(1, 2, maxChannels);
        const int maxSamples = (int) (maxDelaySeconds * sr);
        for (auto& l : line)
            l.prepare(maxSamples);
        reset();
    }

    void TempoDelay::reset() noexcept
    {
        for (auto& l : line) l.reset();
        for (auto& f : highpass) f.reset();
        for (auto& f : lowpass) f.reset();
        currentDelay = -1.f;   // reinicia no próximo setSettings
    }

    void TempoDelay::setSettings(const Settings& s) noexcept
    {
        settings = s;

        const float bpm = juce::jlimit(20.f, 300.f, s.bpm);
        const float seconds = 60.f / bpm * beatsFor(s.division);
        const float maxSamples = (float) line[0].maxDelay() - 4.f;
        targetDelay = juce::jlimit(2.f, maxSamples, seconds * (float) sampleRate);
        if (currentDelay < 0.f)
            currentDelay = targetDelay;

        for (int ch = 0; ch < 2; ++ch)
        {
            highpass[ch].setHighpass(sampleRate, s.lowCutHz, 0.707);
            lowpass[ch].setLowpass(sampleRate, s.highCutHz, 0.707);
        }
    }

    void TempoDelay::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        if (! enabled)
            return;

        const int numChannels = juce::jmin(buffer.getNumChannels(), channels);
        const int numSamples = buffer.getNumSamples();
        const bool stereo = numChannels == 2;
        const bool pingPong = stereo && settings.mode == Mode::PingPong;
        const float feedback = juce::jlimit(0.f, 0.95f, settings.feedbackPct * 0.01f);
        const float mix = juce::jlimit(0.f, 1.f, settings.mixPct * 0.01f);
        const float width = juce::jlimit(0.f, 1.f, settings.widthPct * 0.01f);

        float delayNow = currentDelay;

        for (int i = 0; i < numSamples; ++i)
        {
            // Glide suave do tempo do delay: evita zipper ao mudar BPM ou divisão.
            delayNow += 0.0005f * (targetDelay - delayNow);

            float in[2] { 0.f, 0.f };
            for (int ch = 0; ch < numChannels; ++ch)
                in[ch] = buffer.getReadPointer(ch)[i];

            // Lê os dois toques antes de escrever neste instante.
            const float tapL = line[0].read(delayNow);
            const float tapR = stereo ? line[1].read(delayNow) : tapL;

            // Feedback filtrado (graves e agudos controlados dentro do loop).
            const float fbL = lowpass[0].process(highpass[0].process(tapL));
            const float fbR = stereo ? lowpass[1].process(highpass[1].process(tapR)) : fbL;

            float writeL, writeR = 0.f;
            if (pingPong)
            {
                const float mono = 0.5f * (in[0] + in[1]);
                writeL = mono + feedback * fbR;
                writeR = mono + feedback * fbL;
            }
            else
            {
                writeL = in[0] + feedback * fbL;
                writeR = stereo ? in[1] + feedback * fbR : 0.f;
            }

            line[0].push(writeL);
            if (stereo) line[1].push(writeR);

            // Largura do efeito: mid/side sobre os toques.
            float wetL = tapL, wetR = tapR;
            if (stereo)
            {
                const float mid = 0.5f * (tapL + tapR);
                const float side = 0.5f * (tapL - tapR) * width;
                wetL = mid + side;
                wetR = mid - side;
            }

            auto* outL = buffer.getWritePointer(0);
            outL[i] = in[0] * (1.f - mix) + wetL * mix;
            if (stereo)
            {
                auto* outR = buffer.getWritePointer(1);
                outR[i] = in[1] * (1.f - mix) + wetR * mix;
            }
        }

        currentDelay = delayNow;
    }
}
