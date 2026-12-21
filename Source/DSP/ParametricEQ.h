#pragma once

#include <array>
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Parameters/ParameterIDs.h"

namespace UVE
{
    // Tipos de banda. A ordem é parte do contrato com o parâmetro "eqNType".
    enum class EQBandType { Bell = 0, LowShelf, HighShelf, HighPass, LowPass, Notch };

    struct EQBandParams
    {
        float freq = 1000.f;
        float gainDb = 0.f;
        float q = 0.707f;
        EQBandType type = EQBandType::Bell;
        bool on = false;
    };

    // EQ paramétrico de 8 bandas com biquads do juce::dsp.
    // Cada canal tem seus próprios filtros (o estado do IIR não pode ser compartilhado).
    class ParametricEQ
    {
    public:
        explicit ParametricEQ(juce::AudioProcessorValueTreeState& apvts);

        void prepare(const juce::dsp::ProcessSpec& spec);
        void reset();
        void process(juce::AudioBuffer<float>& buffer);

        // Utilitários compartilhados com a interface (curva de resposta).
        static EQBandParams readBand(const juce::AudioProcessorValueTreeState& apvts, int band);
        static juce::dsp::IIR::Coefficients<float>::Ptr makeBandCoefficients(const EQBandParams& p, double sampleRate);

    private:
        void updateCoefficients();

        juce::AudioProcessorValueTreeState& apvts;

        static constexpr int maxChannels = 2;
        juce::dsp::IIR::Filter<float> filters[maxChannels][ID::eqBandCount];

        double sampleRate = 44100.0;
        int numChannels = 0;

        // 5 campos por banda: freq, gain, q, type, on. Só recalcula quando algo muda.
        std::array<float, ID::eqBandCount * 5> lastParams {};
        bool forceUpdate = true;
    };
}
