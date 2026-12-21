#include "Compressor.h"
#include "DSPUtils.h"

namespace UVE::DSP
{
    void Compressor::prepare(double sr)
    {
        sampleRate = sr;
        rmsCoef = timeCoef(10.f, sr);
        reset();
    }

    void Compressor::reset() noexcept
    {
        rmsState = 0.f;
        gainReduction = 0.f;
        gainReductionDisplay.store(0.f);
    }

    void Compressor::setSettings(const Settings& s) noexcept
    {
        settings = s;
        makeupLinear = dbToLin(s.makeupDb);
    }

    // Curva de ganho com joelho suave (função quadrática no joelho).
    float Compressor::computeReduction(float levelDb, float thresholdDb, float kneeDb, float ratio) noexcept
    {
        const float slope = 1.f - 1.f / std::max(1.f, ratio);
        const float over = levelDb - thresholdDb;

        if (kneeDb < 0.01f)
            return over > 0.f ? slope * over : 0.f;

        if (2.f * over < -kneeDb)
            return 0.f;

        if (2.f * std::abs(over) <= kneeDb)
        {
            const float t = over + kneeDb * 0.5f;
            return slope * t * t / (2.f * kneeDb);
        }

        return slope * over;
    }

    void Compressor::process(juce::AudioBuffer<float>& buffer, bool enabled) noexcept
    {
        if (! enabled)
        {
            gainReductionDisplay.store(0.f);
            return;
        }

        const int numChannels = juce::jmin(buffer.getNumChannels(), 2);
        const int numSamples = buffer.getNumSamples();
        const bool isFET = settings.model == Model::FET;
        const bool isVCA = settings.model == Model::VCA;
        const bool isOptical = settings.model == Model::Optical;

        // Parâmetros efetivos por modelo.
        const float attackMs = settings.attackMs * (isFET ? 0.5f : (isOptical ? 1.5f : 1.f));
        const float releaseMs = settings.releaseMs * (isFET ? 0.7f : 1.f);
        const float kneeDb = settings.kneeDb * (isFET ? 0.5f : (isOptical ? 1.5f : 1.f));
        const float attackCoef = timeCoef(attackMs, sampleRate);
        const float thr = settings.thresholdDb;
        const float ratio = std::max(1.f, settings.ratio);
        const float invSumScale = numChannels > 0 ? 1.f / (float) numChannels : 1.f;

        float gr = gainReduction;

        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.f, sumSquares = 0.f;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float x = buffer.getReadPointer(ch)[i];
                peak = std::max(peak, std::abs(x));
                sumSquares += x * x;
            }

            float detector;
            if (isVCA)
            {
                rmsState = rmsCoef * rmsState + (1.f - rmsCoef) * sumSquares * invSumScale;
                detector = std::sqrt(rmsState);
            }
            else
            {
                detector = peak;
            }

            const float levelDb = linToDb(detector);
            const float target = computeReduction(levelDb, thr, kneeDb, ratio);

            if (target > gr)
            {
                gr = attackCoef * gr + (1.f - attackCoef) * target;
            }
            else
            {
                // Liberação dependente do programa no modelo Optical.
                const float relMs = releaseMs * (isOptical ? (1.f + gr * 0.1f) : 1.f);
                const float releaseCoef = timeCoef(relMs, sampleRate);
                gr = releaseCoef * gr + (1.f - releaseCoef) * target;
            }

            const float gain = makeupLinear * dbToLin(-gr);
            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer(ch);
                data[i] *= gain;
            }
        }

        gainReduction = gr;
        gainReductionDisplay.store(gr);
    }
}
