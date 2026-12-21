#include "MicrophoneModel.h"

namespace UVE::DSP
{
    const std::vector<MicProfile>& getMicProfiles()
    {
        // Ordem fixa: os índices são salvos no projeto. Não reordenar.
        static const std::vector<MicProfile> profiles {
            { "Flat (neutro)",                      { 0.f,    0.f,   0.f,   0.f,   0.f,   0.f,   0.f,   0.f  } },
            { "Condensador economico (BM800)*",     { -1.f,   0.f,   0.f,   0.5f, 1.5f,  2.5f,  0.5f, -2.f } },
            { "Neumann U 87*",                      { 1.f,    0.5f,  0.f,   0.5f, 1.5f,  2.5f,  1.5f,  0.f  } },
            { "AKG C414*",                          { 0.5f,   0.f,   0.f,   0.5f, 1.f,   2.f,   2.f,   1.f  } },
            { "Shure SM7B (dinamico)*",             { 2.f,    1.5f,  0.5f, -1.f,  -1.5f, 0.f,   -1.f,  -3.f } },
            { "Rode NT1*",                          { 0.f,    0.f,   0.f,   0.5f, 1.5f,  2.5f,  2.f,   1.5f } },
            { "Audio-Technica AT2020*",             { -0.5f,  0.f,   0.5f,  1.f,  1.f,   1.5f,  2.5f,  0.5f } },
            { "Valvulado vintage*",                 { 1.5f,   1.f,   0.5f,  0.f, -0.5f, -1.f,  -1.5f, -2.f } },
        };
        return profiles;
    }

    juce::StringArray getMicProfileNames()
    {
        juce::StringArray names;
        for (const auto& p : getMicProfiles())
            names.add(p.name);
        return names;
    }

    void MicrophoneModel::prepare(double sampleRate, int maxChannels)
    {
        sr = sampleRate;
        channels = juce::jlimit(1, 2, maxChannels);
        reset();
    }

    void MicrophoneModel::reset() noexcept
    {
        for (auto& ch : bands) for (auto& b : ch) b.reset();
        for (int ch = 0; ch < 2; ++ch)
        {
            proximity[ch].reset();
            presence[ch].reset();
            air[ch].reset();
        }
    }

    void MicrophoneModel::setSettings(const Settings& s) noexcept
    {
        settings = s;
        const auto& profiles = getMicProfiles();
        const int count = (int) profiles.size();
        const auto& src = profiles[(size_t) juce::jlimit(0, count - 1, s.source)].gainDb;
        const auto& dst = profiles[(size_t) juce::jlimit(0, count - 1, s.target)].gainDb;

        const float k = juce::jlimit(0.f, 1.f, s.intensityPct * 0.01f);
        for (int b = 0; b < 8; ++b)
        {
            const double correction = (double) ((dst[(size_t) b] - src[(size_t) b]) * k);
            for (int ch = 0; ch < 2; ++ch)
                bands[ch][b].setPeaking(sr, micBandHz[(size_t) b], 1.2, correction);
        }

        for (int ch = 0; ch < 2; ++ch)
        {
            proximity[ch].setLowShelf(sr, 100.0, s.proximityDb);
            presence[ch].setPeaking(sr, 4000.0, 0.9, s.presenceDb);
            air[ch].setHighShelf(sr, 12000.0, s.airDb);
        }

        character = juce::jlimit(0.f, 1.f, s.characterPct * 0.01f);
        outputLinear = dbToLin(s.outputDb);
    }

    void MicrophoneModel::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        if (! enabled)
            return;

        const int numChannels = juce::jmin(buffer.getNumChannels(), channels);
        const int numSamples = buffer.getNumSamples();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];
                for (auto& b : bands[ch])
                    x = b.process(x);
                x = proximity[ch].process(x);
                x = presence[ch].process(x);
                x = air[ch].process(x);

                // Caráter: mistura suave com saturação (ganho de pequeno sinal = 1).
                if (character > 0.f)
                    x = (1.f - character) * x + character * std::tanh(2.f * x) * 0.5f;

                data[i] = x * outputLinear;
            }
        }
    }
}
