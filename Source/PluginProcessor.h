#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include "DSP/ParametricEQ.h"
#include "DSP/Compressor.h"
#include "DSP/DeEsser.h"
#include "DSP/NoiseGate.h"
#include "DSP/Saturation.h"
#include "DSP/StereoReverb.h"
#include "DSP/StereoWidth.h"
#include "DSP/MicrophoneModel.h"
#include "DSP/PlosiveReducer.h"
#include "DSP/MidSide.h"
#include "DSP/TempoDelay.h"
#include "DSP/DSPUtils.h"

namespace UVE
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    class UVEProcessor : public juce::AudioProcessor
    {
    public:
        UVEProcessor();
        ~UVEProcessor() override = default;

        void prepareToPlay(double sampleRate, int samplesPerBlock) override;
        void releaseResources() override;
        bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
        void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override { return true; }

        const juce::String getName() const override { return "Ultimate Vocal Engine"; }
        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        double getTailLengthSeconds() const override { return 3.0; }

        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram(int) override {}
        const juce::String getProgramName(int) override { return {}; }
        void changeProgramName(int, const juce::String&) override {}

        void getStateInformation(juce::MemoryBlock& destData) override;
        void setStateInformation(const void* data, int sizeInBytes) override;

        // Medidores lidos pela interface (lineares).
        std::atomic<float> inputPeak { 0.f };
        std::atomic<float> outputPeak { 0.f };
        std::atomic<float> compressorGainReduction { 0.f };
        std::atomic<double> hostBpm { 120.0 };
        std::atomic<double> currentSampleRate { 44100.0 };

        // Leitura do analisador de espectro (chamada na thread da interface).
        int pullSpectrumSamples(float* destination, int maxSamples) noexcept;

        // Forma de onda (entrada e saída, decimada por 4) para a interface.
        int pullWaveformSamples(float* inputDst, float* outputDst, int maxSamples) noexcept;

        // Latência total reportada ao host (gate lookahead + oversampling).
        int getLatencyForHost() const noexcept { return latencySamples; }

        juce::AudioProcessorValueTreeState apvts;

    private:
        void processChunk(juce::AudioBuffer<float>& buffer);

        ParametricEQ eq;
        DSP::NoiseGate gate;
        DSP::MicrophoneModel mic;
        DSP::PlosiveReducer plosive;
        DSP::DeEsser deEsser;
        DSP::Compressor compressor;
        DSP::Saturation saturation;
        DSP::TempoDelay delay;
        DSP::StereoReverb reverb;
        DSP::StereoWidth width;

        juce::dsp::Gain<float> inputGain;
        juce::dsp::Gain<float> outputGain;

        juce::AudioBuffer<float> dryBuffer;
        DSP::DelayBuffer dryDelay[2];
        int latencySamples = 0;
        int maxBlockSize = 512;

        // FIFO sem bloqueio para o analisador de espectro (mono, pós-processamento).
        juce::AbstractFifo spectrumFifo { 8192 };
        std::array<float, 8192> spectrumStorage {};

        juce::AbstractFifo waveFifo { 4096 };
        std::array<float, 4096> waveInStorage {}, waveOutStorage {};

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UVEProcessor)
    };
}
