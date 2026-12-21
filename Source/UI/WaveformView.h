#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <array>
#include "UVELookAndFeel.h"
#include "../PluginProcessor.h"

namespace UVE::UI
{
    // Forma de onda real: entrada (cinza) e saída (verde), decimadas pelo processador.
    class WaveformView : public juce::Component, private juce::Timer
    {
    public:
        explicit WaveformView(UVEProcessor& p) : processor(p)
        {
            inRing.fill(0.f);
            outRing.fill(0.f);
            startTimerHz(30);
        }

        ~WaveformView() override { stopTimer(); }

        void paint(juce::Graphics& g) override
        {
            auto area = getLocalBounds().toFloat();
            g.setColour(Colours::panel);
            g.fillRoundedRectangle(area, 10.f);
            g.setColour(Colours::panelEdge);
            g.drawRoundedRectangle(area.reduced(0.5f), 10.f, 1.f);

            // Linha central e grade horizontal.
            const float mid = area.getCentreY();
            g.setColour(Colours::panelEdge.withAlpha(0.7f));
            g.drawHorizontalLine((int) mid, 10.f, area.getWidth() - 10.f);
            for (float f : { 0.25f, 0.75f })
                g.drawHorizontalLine((int) (area.getHeight() * f), 10.f, area.getWidth() - 10.f);

            auto plot = [&](const std::array<float, ringSize>& ring, juce::Colour colour, float scale)
            {
                juce::Path path;
                const float w = area.getWidth() - 20.f;
                const float h = area.getHeight() - 20.f;
                for (int j = 0; j < ringSize; ++j)
                {
                    const float x = 10.f + w * (float) j / (float) (ringSize - 1);
                    const float v = juce::jlimit(-1.f, 1.f, ring[(size_t) ((head + j) % ringSize)] * scale);
                    const float y = mid - v * h * 0.45f;
                    if (j == 0) path.startNewSubPath(x, y);
                    else path.lineTo(x, y);
                }
                g.setColour(colour);
                g.strokePath(path, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved));
            };

            plot(inRing, juce::Colour(0x66ffffff), 1.f);
            plot(outRing, Colours::accent, 1.f);
        }

    private:
        static constexpr int ringSize = 512;

        void timerCallback() override
        {
            std::array<float, 1024> tmpIn, tmpOut;
            int got;
            while ((got = processor.pullWaveformSamples(tmpIn.data(), tmpOut.data(), 1024)) > 0)
            {
                for (int i = 0; i < got; ++i)
                {
                    inRing[(size_t) head] = tmpIn[(size_t) i];
                    outRing[(size_t) head] = tmpOut[(size_t) i];
                    head = (head + 1) % ringSize;
                }
            }
            repaint();
        }

        UVEProcessor& processor;
        std::array<float, ringSize> inRing, outRing;
        int head = 0;
    };
}
