#include "ParametricEQ.h"

namespace UVE
{
    ParametricEQ::ParametricEQ(juce::AudioProcessorValueTreeState& state)
        : apvts(state)
    {
    }

    void ParametricEQ::prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        numChannels = juce::jmin((int) spec.numChannels, maxChannels);

        for (int ch = 0; ch < maxChannels; ++ch)
            for (auto& f : filters[ch])
                f.prepare(spec);

        forceUpdate = true;
        updateCoefficients();
    }

    void ParametricEQ::reset()
    {
        for (int ch = 0; ch < maxChannels; ++ch)
            for (auto& f : filters[ch])
                f.reset();
    }

    EQBandParams ParametricEQ::readBand(const juce::AudioProcessorValueTreeState& apvts, int band)
    {
        const auto prefix = juce::String(ID::eqPrefix) + juce::String(band + 1);
        EQBandParams p;
        p.freq = apvts.getRawParameterValue(prefix + "Freq")->load();
        p.gainDb = apvts.getRawParameterValue(prefix + "Gain")->load();
        p.q = apvts.getRawParameterValue(prefix + "Q")->load();
        p.type = (EQBandType) juce::jlimit(0, 5, (int) apvts.getRawParameterValue(prefix + "Type")->load());
        p.on = apvts.getRawParameterValue(prefix + "On")->load() > 0.5f;
        return p;
    }

    juce::dsp::IIR::Coefficients<float>::Ptr ParametricEQ::makeBandCoefficients(const EQBandParams& p, double sr)
    {
        using C = juce::dsp::IIR::Coefficients<float>;
        const double freq = juce::jlimit(10.0, sr * 0.49, (double) p.freq);
        const double q = juce::jmax(0.1, (double) p.q);
        const float gainLin = juce::Decibels::decibelsToGain(p.gainDb);

        switch (p.type)
        {
            case EQBandType::Bell:      return C::makePeakFilter(sr, freq, q, gainLin);
            case EQBandType::LowShelf:  return C::makeLowShelf(sr, freq, q, gainLin);
            case EQBandType::HighShelf: return C::makeHighShelf(sr, freq, q, gainLin);
            case EQBandType::HighPass:  return C::makeHighPass(sr, freq, q);
            case EQBandType::LowPass:   return C::makeLowPass(sr, freq, q);
            case EQBandType::Notch:     return C::makeNotch(sr, freq, q);
        }
        return C::makeAllPass(sr, freq, q);
    }

    void ParametricEQ::updateCoefficients()
    {
        for (int band = 0; band < ID::eqBandCount; ++band)
        {
            const auto p = readBand(apvts, band);
            const int base = band * 5;

            const float values[5] { p.freq, p.gainDb, p.q, (float) (int) p.type, p.on ? 1.f : 0.f };
            bool changed = forceUpdate;
            for (int k = 0; k < 5 && ! changed; ++k)
                changed = lastParams[(size_t) (base + k)] != values[k];

            if (! changed)
                continue;

            for (int k = 0; k < 5; ++k)
                lastParams[(size_t) (base + k)] = values[k];

            // Banda desligada: passa-tudo, sem alterar o sinal.
            auto coeffs = p.on ? makeBandCoefficients(p, sampleRate)
                               : juce::dsp::IIR::Coefficients<float>::makeAllPass(sampleRate, 1000.0, 0.707);

            for (int ch = 0; ch < maxChannels; ++ch)
                filters[ch][band].coefficients = coeffs;
        }

        forceUpdate = false;
    }

    void ParametricEQ::process(juce::AudioBuffer<float>& buffer)
    {
        updateCoefficients();

        const int channels = juce::jmin(buffer.getNumChannels(), numChannels);
        const int samples = buffer.getNumSamples();

        for (int ch = 0; ch < channels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);

            for (int band = 0; band < ID::eqBandCount; ++band)
            {
                auto& filter = filters[ch][band];
                for (int i = 0; i < samples; ++i)
                    data[i] = filter.processSample(data[i]);
            }
        }
    }
}
