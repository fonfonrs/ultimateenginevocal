#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

namespace UVE::DSP
{
    // Compressor com três comportamentos distintos:
    //  FET     : detector de pico, ataque muito rápido, joelho mais duro, liberação rápida.
    //  VCA     : detector RMS (~10 ms), tempos fiéis aos ajustes, curva linear e transparente.
    //  Optical : detector de pico, ataque mais lento e liberação dependente do programa
    //            (quanto mais redução, mais lenta a recuperação), joelho mais macio.
    class Compressor
    {
    public:
        enum class Model { FET = 0, VCA = 1, Optical = 2 };

        struct Settings
        {
            Model model = Model::VCA;
            float thresholdDb = -18.f;
            float ratio = 3.f;
            float attackMs = 10.f;
            float releaseMs = 120.f;
            float kneeDb = 6.f;
            float makeupDb = 0.f;
        };

        void prepare(double sampleRate);
        void reset() noexcept;
        void setSettings(const Settings& newSettings) noexcept;
        void process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept;

        // Redução de ganho atual, em dB positivos (para o medidor da interface).
        float getGainReductionDb() const noexcept { return gainReductionDisplay.load(); }

    private:
        static float computeReduction(float levelDb, float thresholdDb, float kneeDb, float ratio) noexcept;

        double sampleRate = 44100.0;
        Settings settings;
        float rmsState = 0.f;
        float gainReduction = 0.f;
        float rmsCoef = 0.99f;
        float makeupLinear = 1.f;
        std::atomic<float> gainReductionDisplay { 0.f };
    };
}
