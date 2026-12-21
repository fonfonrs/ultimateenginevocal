#include "ModulePanel.h"

namespace UVE::UI
{
    ModulePanel::ModulePanel(juce::AudioProcessorValueTreeState& vts,
                             const juce::String& t,
                             const char* onParamId,
                             const std::vector<KnobSpec>& knobs,
                             const std::vector<ComboSpec>& combos)
        : title(t)
    {
        addAndMakeVisible(onButton);
        onButton.setClickingTogglesState(true);
        onAttachment = std::make_unique<Vts::ButtonAttachment>(vts, onParamId, onButton);

        for (const auto& c : combos)
        {
            auto box = std::make_unique<juce::ComboBox>();
            box->addItemList(c.items, 1);
            addAndMakeVisible(*box);

            auto label = std::make_unique<juce::Label>();
            label->setText(c.label, juce::dontSendNotification);
            label->setFont(juce::FontOptions(10.f));
            label->setColour(juce::Label::textColourId, Colours::textDim);
            addAndMakeVisible(*label);

            comboAttachments.push_back(std::make_unique<Vts::ComboBoxAttachment>(vts, c.id, *box));
            comboBoxes.push_back(std::move(box));
            comboLabels.push_back(std::move(label));
        }

        for (const auto& k : knobs)
        {
            auto slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag,
                                                         juce::Slider::TextBoxBelow);
            slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 14);
            addAndMakeVisible(*slider);

            auto label = std::make_unique<juce::Label>();
            label->setText(k.label, juce::dontSendNotification);
            label->setJustificationType(juce::Justification::centred);
            label->setFont(juce::FontOptions(10.f, juce::Font::bold));
            label->setColour(juce::Label::textColourId, Colours::textDim);
            addAndMakeVisible(*label);

            sliderAttachments.push_back(std::make_unique<Vts::SliderAttachment>(vts, k.id, *slider));
            sliders.push_back(std::move(slider));
            knobLabels.push_back(std::move(label));
        }
    }

    void ModulePanel::paint(juce::Graphics& g)
    {
        auto area = getLocalBounds().toFloat();
        g.setColour(Colours::panel);
        g.fillRoundedRectangle(area, 10.f);
        g.setColour(Colours::panelEdge);
        g.drawRoundedRectangle(area.reduced(0.5f), 10.f, 1.f);

        const bool active = onButton.getToggleState();

        // LED de atividade.
        g.setColour(active ? Colours::accent : Colours::knobRing);
        g.fillEllipse(10.f, 14.f, 6.f, 6.f);

        g.setColour(active ? Colours::textMain : Colours::textDim);
        g.setFont(juce::FontOptions(12.f, juce::Font::bold));
        g.drawText(title, 22, 8, getWidth() - 80, 18, juce::Justification::centredLeft);
    }

    void ModulePanel::resized()
    {
        auto b = getLocalBounds().reduced(8);

        auto header = b.removeFromTop(24);
        onButton.setBounds(header.removeFromRight(42).reduced(0, 3));

        // Menus (uma linha, lado a lado).
        if (! comboBoxes.empty())
        {
            auto row = b.removeFromTop(38);
            const int w = row.getWidth() / (int) comboBoxes.size();
            for (size_t i = 0; i < comboBoxes.size(); ++i)
            {
                auto cell = row.removeFromLeft(w).reduced(3, 0);
                comboLabels[i]->setBounds(cell.removeFromTop(14));
                comboBoxes[i]->setBounds(cell.removeFromTop(22));
            }
        }

        // Knobs em grade de até 4 colunas.
        const int count = (int) sliders.size();
        if (count == 0)
            return;

        const int cols = juce::jmin(4, count);
        const int rows = (count + cols - 1) / cols;
        const int cellW = b.getWidth() / cols;
        const int cellH = b.getHeight() / rows;

        for (int k = 0; k < count; ++k)
        {
            const int r = k / cols, c = k % cols;
            auto cell = juce::Rectangle<int>(b.getX() + c * cellW, b.getY() + r * cellH, cellW, cellH).reduced(2);
            knobLabels[(size_t) k]->setBounds(cell.removeFromTop(14));
            sliders[(size_t) k]->setBounds(cell);
        }
    }
}
