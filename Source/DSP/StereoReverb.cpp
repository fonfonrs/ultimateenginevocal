#include "StereoReverb.h"

namespace UVE::DSP
{
    void StereoReverb::prepare(double sr, int maxBlockSize, int maxChannels)
    {
        sampleRate = sr;
        channels = juce::jlimit(1, 2, maxChannels);

        // O reverb roda sempre em estéreo; entrada mono é espelhada e a saída reduzida.
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sr;
        spec.maximumBlockSize = (juce::uint32) maxBlockSize;
        spec.numChannels = 2;
        reverb.prepare(spec);

        for (auto& d : preDelay)
            d.prepare((int) (0.25 * sr));   // pré-delay de até 250 ms
        wetBuffer.setSize(2, maxBlockSize);
        reset();
    }

    void StereoReverb::reset() noexcept
    {
        reverb.reset();
        for (auto& d : preDelay) d.reset();
        for (auto& f : highpass) f.reset();
        for (auto& f : lowpass) f.reset();
    }

    void StereoReverb::setSettings(const Settings& s) noexcept
    {
        settings = s;

        // Escalas por modo: tamanho de sala e amortecimento típicos de cada família.
        static constexpr float modeSize[4] { 0.55f, 0.90f, 1.00f, 0.75f };
        static constexpr float modeDamping[4] { 0.80f, 0.40f, 1.00f, 0.90f };
        const int m = juce::jlimit(0, 3, (int) s.mode);

        const float decay = juce::jlimit(0.f, 1.f, s.decayPct * 0.01f);
        const float size = juce::jlimit(0.f, 1.f, s.sizePct * 0.01f);
        const float damping = juce::jlimit(0.f, 1.f, s.dampingPct * 0.01f) * modeDamping[m];

        juce::dsp::Reverb::Parameters p;
        p.roomSize = juce::jlimit(0.f, 1.f, 0.1f + decay * 0.85f * modeSize[m] * (0.75f + 0.25f * size));
        p.damping = juce::jlimit(0.f, 1.f, damping);
        p.width = juce::jlimit(0.f, 1.f, s.widthPct * 0.01f);
        p.wetLevel = 1.f;
        p.dryLevel = 0.f;
        p.freezeMode = 0.f;
        reverb.setParameters(p);

        preDelaySamples = juce::jlimit(1.f, 0.25f * (float) sampleRate,
                                       s.preDelayMs * 0.001f * (float) sampleRate);

        for (int ch = 0; ch < 2; ++ch)
        {
            highpass[ch].setHighpass(sampleRate, s.lowCutHz, 0.707);
            lowpass[ch].setLowpass(sampleRate, s.highCutHz, 0.707);
        }
    }

    void StereoReverb::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        if (! enabled)
            return;

        const int numChannels = juce::jmin(buffer.getNumChannels(), channels);
        const int numSamples = buffer.getNumSamples();
        const float mix = juce::jlimit(0.f, 1.f, settings.mixPct * 0.01f);

        // Caminho úmido sempre com 2 canais (mono é copiado para os dois).
        for (int ch = 0; ch < 2; ++ch)
            wetBuffer.copyFrom(ch, 0, buffer, juce::jmin(ch, numChannels - 1), 0, numSamples);

        // Pré-delay no caminho úmido.
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                float* w = wetBuffer.getWritePointer(ch);
                const float x = w[i];
                w[i] = preDelay[ch].read(preDelaySamples);
                preDelay[ch].push(x);
            }
        }

        {
            // Processa apenas as amostras do bloco atual, não o buffer inteiro alocado.
            juce::dsp::AudioBlock<float> block = juce::dsp::AudioBlock<float>(wetBuffer).getSubBlock(0, (size_t) numSamples);
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            reverb.process(ctx);
        }

        // Filtros de corte no caminho úmido: controla graves e agudos da cauda.
        for (int ch = 0; ch < 2; ++ch)
        {
            float* w = wetBuffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
                w[i] = lowpass[ch].process(highpass[ch].process(w[i]));
        }

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* out = buffer.getWritePointer(ch);
            const auto* wet = wetBuffer.getReadPointer(ch);   // mono usa o canal esquerdo
            for (int i = 0; i < numSamples; ++i)
                out[i] = out[i] * (1.f - mix) + wet[i] * mix;
        }
    }
}
