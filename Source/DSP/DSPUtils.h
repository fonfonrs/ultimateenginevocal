#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace UVE::DSP
{
    inline float dbToLin(float db) noexcept { return std::pow(10.f, db * 0.05f); }
    inline float linToDb(float lin) noexcept { return 20.f * std::log10(std::max(lin, 1.0e-9f)); }

    // Coeficiente de suavização exponencial para um tempo em milissegundos.
    inline float timeCoef(float ms, double sampleRate) noexcept
    {
        const float seconds = std::max(ms, 0.01f) * 0.001f;
        return std::exp(-1.f / (seconds * (float) sampleRate));
    }

    // Biquad RBJ (Audio EQ Cookbook). Coeficientes calculados sem alocação.
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0;

        void reset() noexcept { x1 = x2 = y1 = y2 = 0.0; }

        void setLowpass(double sr, double freq, double q) noexcept
        {
            const double w0 = juce::MathConstants<double>::twoPi * clampFreq(freq, sr) / sr;
            const double cw = std::cos(w0), alpha = std::sin(w0) / (2.0 * q);
            const double a0 = 1.0 + alpha;
            b0 = (1.0 - cw) * 0.5 / a0;
            b1 = (1.0 - cw) / a0;
            b2 = b0;
            a1 = -2.0 * cw / a0;
            a2 = (1.0 - alpha) / a0;
        }

        void setHighpass(double sr, double freq, double q) noexcept
        {
            const double w0 = juce::MathConstants<double>::twoPi * clampFreq(freq, sr) / sr;
            const double cw = std::cos(w0), alpha = std::sin(w0) / (2.0 * q);
            const double a0 = 1.0 + alpha;
            b0 = (1.0 + cw) * 0.5 / a0;
            b1 = -(1.0 + cw) / a0;
            b2 = b0;
            a1 = -2.0 * cw / a0;
            a2 = (1.0 - alpha) / a0;
        }

        // Passa-banda com ganho de pico 0 dB.
        void setBandpass(double sr, double freq, double q) noexcept
        {
            const double w0 = juce::MathConstants<double>::twoPi * clampFreq(freq, sr) / sr;
            const double cw = std::cos(w0), alpha = std::sin(w0) / (2.0 * q);
            const double a0 = 1.0 + alpha;
            b0 = alpha / a0;
            b1 = 0.0;
            b2 = -alpha / a0;
            a1 = -2.0 * cw / a0;
            a2 = (1.0 - alpha) / a0;
        }

        void setCoefficients(double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
        {
            b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0;
            a1 = na1 / na0; a2 = na2 / na0;
        }

        // Peaking RBJ com ganho em dB (0 dB = identidade).
        void setPeaking(double sr, double freq, double q, double gainDb) noexcept
        {
            const double A = std::pow(10.0, gainDb / 40.0);
            const double w0 = juce::MathConstants<double>::twoPi * clampFreq(freq, sr) / sr;
            const double cw = std::cos(w0), alpha = std::sin(w0) / (2.0 * q);
            setCoefficients(1.0 + alpha * A, -2.0 * cw, 1.0 - alpha * A,
                            1.0 + alpha / A, -2.0 * cw, 1.0 - alpha / A);
        }

        // Shelves RBJ (S = 1) com ganho em dB.
        void setLowShelf(double sr, double freq, double gainDb) noexcept
        {
            const double A = std::pow(10.0, gainDb / 40.0);
            const double w0 = juce::MathConstants<double>::twoPi * clampFreq(freq, sr) / sr;
            const double cw = std::cos(w0), sq = 2.0 * std::sqrt(A) * std::sin(w0) * 0.5 * std::sqrt(2.0);
            setCoefficients(A * ((A + 1) - (A - 1) * cw + sq),
                            2 * A * ((A - 1) - (A + 1) * cw),
                            A * ((A + 1) - (A - 1) * cw - sq),
                            (A + 1) + (A - 1) * cw + sq,
                            -2 * ((A - 1) + (A + 1) * cw),
                            (A + 1) + (A - 1) * cw - sq);
        }

        void setHighShelf(double sr, double freq, double gainDb) noexcept
        {
            const double A = std::pow(10.0, gainDb / 40.0);
            const double w0 = juce::MathConstants<double>::twoPi * clampFreq(freq, sr) / sr;
            const double cw = std::cos(w0), sq = 2.0 * std::sqrt(A) * std::sin(w0) * 0.5 * std::sqrt(2.0);
            setCoefficients(A * ((A + 1) + (A - 1) * cw + sq),
                            -2 * A * ((A - 1) + (A + 1) * cw),
                            A * ((A + 1) + (A - 1) * cw - sq),
                            (A + 1) - (A - 1) * cw + sq,
                            2 * ((A - 1) - (A + 1) * cw),
                            (A + 1) - (A - 1) * cw - sq);
        }

        float process(float x) noexcept
        {
            const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x;
            y2 = y1; y1 = y;
            return (float) y;
        }

    private:
        static double clampFreq(double f, double sr) noexcept
        {
            return std::clamp(f, 10.0, sr * 0.49);
        }
    };

    // Linha de atraso circular por canal, com leitura fracionária (interpolação linear).
    // Uso padrão por amostra: lê o atraso ANTES de empurrar a amostra atual.
    class DelayBuffer
    {
    public:
        void prepare(int maxDelaySamples)
        {
            buffer.assign((size_t) std::max(maxDelaySamples, 2) + 4, 0.f);
            writeIdx = 0;
        }

        void reset() noexcept
        {
            std::fill(buffer.begin(), buffer.end(), 0.f);
            writeIdx = 0;
        }

        int maxDelay() const noexcept { return (int) buffer.size() - 4; }

        float read(float delaySamples) const noexcept
        {
            const int n = (int) buffer.size();
            float pos = (float) writeIdx - delaySamples;
            while (pos < 0.f) pos += (float) n;
            int i0 = (int) pos;
            if (i0 >= n) i0 = 0;
            int i1 = i0 + 1;
            if (i1 >= n) i1 = 0;
            const float frac = pos - (float) (int) pos;
            return buffer[(size_t) i0] + frac * (buffer[(size_t) i1] - buffer[(size_t) i0]);
        }

        void push(float x) noexcept
        {
            buffer[(size_t) writeIdx] = x;
            if (++writeIdx >= (int) buffer.size()) writeIdx = 0;
        }

    private:
        std::vector<float> buffer;
        int writeIdx = 0;
    };
}
