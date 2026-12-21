#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include "../PluginProcessor.h"
#include "../DSP/ParametricEQ.h"
#include "UVELookAndFeel.h"

namespace UVE::UI
{
    // Curva de resposta do EQ (calculada com os mesmos coeficientes do DSP)
    // sobre um analisador de espectro em tempo real.
    class EQDisplay : public juce::Component, private juce::Timer
    {
    public:
        explicit EQDisplay(UVEProcessor& p) : processor(p)
        {
            startTimerHz(30);
        }

        ~EQDisplay() override { stopTimer(); }

        void paint(juce::Graphics& g) override
        {
            auto area = getLocalBounds().toFloat();
            g.setColour(Colours::panel);
            g.fillRoundedRectangle(area, 10.f);

            // Grade de frequências e de ganho.
            g.setColour(Colours::panelEdge);
            for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
                g.drawVerticalLine((int) freqToX(f), 0.f, area.getHeight());
            for (float db : { -12.f, 0.f, 12.f })
                g.drawHorizontalLine((int) dbToY(db), 0.f, area.getWidth());

            // Espectro (preenchimento suave).
            juce::Path spectrum;
            bool started = false;
            const double sr = processor.currentSampleRate.load();
            for (int bin = 1; bin < fftSize / 2; ++bin)
            {
                const float f = (float) bin * (float) sr / (float) fftSize;
                if (f < 20.f || f > 20000.f) continue;
                const float level = juce::jlimit(-90.f, 0.f, spectrumDb[(size_t) bin]);
                const float x = freqToX(f);
                const float y = juce::jmap(level, -90.f, 0.f, area.getHeight(), 0.f);
                if (! started) { spectrum.startNewSubPath(x, y); started = true; }
                else spectrum.lineTo(x, y);
            }
            if (started)
            {
                juce::Path fill = spectrum;
                fill.lineTo(area.getWidth(), area.getHeight());
                fill.lineTo(0.f, area.getHeight());
                fill.closeSubPath();
                g.setColour(Colours::knobRing.withAlpha(0.5f));
                g.fillPath(fill);
                g.setColour(Colours::knobRing);
                g.strokePath(spectrum, juce::PathStrokeType(1.f));
            }

            // Curva de resposta do EQ.
            juce::Path curve;
            for (int i = 0; i <= 200; ++i)
            {
                const float f = 20.f * std::pow(1000.f, (float) i / 200.f);
                const float db = responseDb(f, sr);
                const float x = freqToX(f);
                const float y = dbToY(juce::jlimit(-18.f, 18.f, db));
                if (i == 0) curve.startNewSubPath(x, y);
                else curve.lineTo(x, y);
            }
            g.setColour(Colours::accent);
            g.strokePath(curve, juce::PathStrokeType(2.f, juce::PathStrokeType::curved));
        }

    private:
        static constexpr int fftSize = 2048;

        float freqToX(float f) const noexcept
        {
            const float t = std::log(juce::jlimit(20.f, 20000.f, f) / 20.f) / std::log(1000.f);
            return t * (float) getWidth();
        }

        float dbToY(float db) const noexcept
        {
            return juce::jmap(db, -18.f, 18.f, (float) getHeight(), 0.f);
        }

        float responseDb(float f, double sr) const
        {
            float db = 0.f;
            for (int band = 0; band < ID::eqBandCount; ++band)
            {
                const auto p = ParametricEQ::readBand(processor.apvts, band);
                if (! p.on) continue;
                auto c = ParametricEQ::makeBandCoefficients(p, sr);
                const double mag = c->getMagnitudeForFrequency((double) f, sr);
                db += 20.f * (float) std::log10(juce::jmax(1.0e-6, mag));
            }
            return db;
        }

        void timerCallback() override
        {
            // Puxa amostras novas para o anel de análise.
            float chunk[1024];
            int got;
            while ((got = processor.pullSpectrumSamples(chunk, 1024)) > 0)
            {
                for (int i = 0; i < got; ++i)
                {
                    ring[(size_t) ringIndex] = chunk[i];
                    ringIndex = (ringIndex + 1) % fftSize;
                }
            }

            // FFT com janela de Hann sobre as últimas amostras.
            for (int i = 0; i < fftSize; ++i)
            {
                const float w = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
                const int idx = (ringIndex + i) % fftSize;
                fftData[(size_t) i] = ring[(size_t) idx] * w;
            }
            for (int i = fftSize; i < 2 * fftSize; ++i)
                fftData[(size_t) i] = 0.f;

            fft.performFrequencyOnlyForwardTransform(fftData.data());

            for (int bin = 0; bin < fftSize / 2; ++bin)
            {
                const float mag = fftData[(size_t) bin] / (float) fftSize * 2.f;
                const float db = 20.f * std::log10(juce::jmax(1.0e-9f, mag));
                // Suavização temporal para leitura estável.
                spectrumDb[(size_t) bin] = spectrumDb[(size_t) bin] * 0.6f + db * 0.4f;
            }

            repaint();
        }

        UVEProcessor& processor;
        juce::dsp::FFT fft { 11 };   // 2^11 = 2048
        std::array<float, 2 * fftSize> fftData {};
        std::array<float, fftSize> ring {};
        std::array<float, fftSize / 2> spectrumDb = []
        {
            std::array<float, fftSize / 2> a {};
            a.fill(-90.f);
            return a;
        }();
        int ringIndex = 0;
    };
}
