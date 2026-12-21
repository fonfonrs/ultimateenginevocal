#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <iterator>
#include <memory>
#include <vector>
#include "UVELookAndFeel.h"
#include "../Parameters/ParameterIDs.h"

namespace UVE::UI
{
    // Cadeia de efeitos: cada módulo é um botão que liga e desliga o módulo.
    // A ordem mostrada é a ordem real de processamento.
    class ChainPanel : public juce::Component
    {
    public:
        explicit ChainPanel(juce::AudioProcessorValueTreeState& vts)
        {
            struct Row { const char* name; const char* id; };
            static const Row rows[] {
                { "1  NOISE GATE",       ID::gateOn },
                { "2  MIC MODEL",        ID::micOn },
                { "3  PLOSIVE",          ID::plsOn },
                { "4  DE-ESSER",         ID::deEsserOn },
                { "5  EQ  (8 BANDAS)",   nullptr },
                { "6  COMPRESSOR",       ID::compOn },
                { "7  SATURATION",       ID::satOn },
                { "8  DELAY",            ID::dlyOn },
                { "9  REVERB",           ID::revOn },
                { "10 STEREO WIDTH",     ID::widthOn },
            };

            for (const auto& r : rows)
            {
                if (r.id != nullptr)
                {
                    auto button = std::make_unique<juce::TextButton>(r.name);
                    button->setClickingTogglesState(true);
                    addAndMakeVisible(*button);
                    attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, r.id, *button));
                    items.push_back(std::move(button));
                }
                else
                {
                    auto label = std::make_unique<juce::Label>(juce::String(), r.name);
                    label->setJustificationType(juce::Justification::centredLeft);
                    label->setColour(juce::Label::textColourId, Colours::textDim);
                    label->setColour(juce::Label::backgroundColourId, Colours::panelEdge.withAlpha(0.35f));
                    addAndMakeVisible(*label);
                    items.push_back(std::move(label));
                }
            }
        }

        void paint(juce::Graphics& g) override
        {
            auto area = getLocalBounds().toFloat();
            g.setColour(Colours::panel);
            g.fillRoundedRectangle(area, 10.f);
            g.setColour(Colours::panelEdge);
            g.drawRoundedRectangle(area.reduced(0.5f), 10.f, 1.f);

            g.setColour(Colours::textMain);
            g.setFont(juce::FontOptions(12.f, juce::Font::bold));
            g.drawText("CADEIA DE EFEITOS", 14, 8, getWidth() - 28, 18, juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced(10).withTrimmedTop(24);
            const int n = (int) items.size();
            if (n == 0) return;
            const int rowH = (area.getHeight() - (n - 1) * 3) / n;
            for (auto& item : items)
                item->setBounds(area.removeFromTop(rowH)), area.removeFromTop(3);
        }

    private:
        std::vector<std::unique_ptr<juce::Component>> items;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> attachments;
    };
}

namespace UVE::UI
{
    // Diagrama do fluxo de processamento, na ordem real. Cada caixa acende quando o módulo está ligado.
    class FlowView : public juce::Component, private juce::Timer
    {
    public:
        explicit FlowView(juce::AudioProcessorValueTreeState& v) : vts(v)
        {
            startTimerHz(10);
        }

        ~FlowView() override { stopTimer(); }

        void paint(juce::Graphics& g) override
        {
            struct Stage { const char* name; const char* id; };
            static const Stage stages[] {
                { "GATE", ID::gateOn }, { "MIC", ID::micOn }, { "PLOSIVE", ID::plsOn }, { "DE-ESS", ID::deEsserOn },
                { "EQ", nullptr }, { "COMP", ID::compOn }, { "SAT", ID::satOn }, { "DELAY", ID::dlyOn },
                { "REVERB", ID::revOn }, { "WIDTH", ID::widthOn }
            };

            auto whole = getLocalBounds().toFloat();
            g.setColour(Colours::panel);
            g.fillRoundedRectangle(whole, 10.f);
            g.setColour(Colours::panelEdge);
            g.drawRoundedRectangle(whole.reduced(0.5f), 10.f, 1.f);
            g.setColour(Colours::textMain);
            g.setFont(juce::FontOptions(12.f, juce::Font::bold));
            g.drawText("FLUXO", 14, 8, getWidth() - 28, 18, juce::Justification::centredLeft);

            const int cols = 2;
            const int rows = ((int) std::size(stages) + cols - 1) / cols;
            auto area = getLocalBounds().reduced(8, 4).withTrimmedTop(24).toFloat();
            const float cw = area.getWidth() / (float) cols;
            const float rh = area.getHeight() / (float) rows;

            for (int i = 0; i < (int) std::size(stages); ++i)
            {
                const int r = i / cols, c = i % cols;
                auto box = juce::Rectangle<float>(area.getX() + c * cw, area.getY() + r * rh, cw, rh).reduced(4.f, 3.f);
                const bool on = stages[i].id == nullptr || vts.getRawParameterValue(stages[i].id)->load() > 0.5f;

                g.setColour(on ? Colours::accent.withAlpha(0.14f) : Colours::panelEdge.withAlpha(0.35f));
                g.fillRoundedRectangle(box, 6.f);
                g.setColour(on ? Colours::accent : Colours::panelEdge);
                g.drawRoundedRectangle(box.reduced(0.5f), 6.f, 1.f);
                g.setColour(on ? Colours::textMain : Colours::textDim);
                g.setFont(juce::FontOptions(10.f, juce::Font::bold));
                g.drawText(stages[i].name, box.toNearestInt(), juce::Justification::centred);
            }
        }

    private:
        void timerCallback() override { repaint(); }

        juce::AudioProcessorValueTreeState& vts;
    };
}
