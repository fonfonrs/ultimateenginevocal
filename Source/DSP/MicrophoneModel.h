#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>
#include "DSPUtils.h"

namespace UVE::DSP
{
    // Perfil tonal de microfone: ganho em dB em 8 frequências fixas.
    // IMPORTANTE: são APROXIMAÇÕES TONAIS ilustrativas, não medições reais.
    // Substituir por IRs ou curvas medidas quando houver dados confiáveis.
    struct MicProfile
    {
        juce::String name;
        std::array<float, 8> gainDb;
    };

    inline constexpr std::array<float, 8> micBandHz { 80.f, 200.f, 500.f, 1500.f, 3000.f, 6000.f, 10000.f, 14000.f };

    const std::vector<MicProfile>& getMicProfiles();
    juce::StringArray getMicProfileNames();

    // Transforma a resposta tonal de um microfone de origem na de um de destino:
    // aplica (destino - origem) em 8 bandas, com intensidade ajustável, mais
    // ajustes de proximidade, presença, ar e um caráter de saturação suave.
    class MicrophoneModel
    {
    public:
        struct Settings
        {
            int source = 1;
            int target = 2;
            float intensityPct = 100.f;
            float proximityDb = 0.f;
            float presenceDb = 0.f;
            float airDb = 0.f;
            float characterPct = 0.f;
            float outputDb = 0.f;
        };

        void prepare(double sampleRate, int maxChannels);
        void reset() noexcept;
        void setSettings(const Settings& s) noexcept;
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;

    private:
        double sr = 44100.0;
        int channels = 2;
        Settings settings;
        Biquad bands[2][8];
        Biquad proximity[2], presence[2], air[2];
        float character = 0.f;
        float outputLinear = 1.f;
    };
}
