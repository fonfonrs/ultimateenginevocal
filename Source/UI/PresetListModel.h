#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "UVELookAndFeel.h"
#include "../Presets/PresetLibrary.h"

namespace UVE::UI
{
    // Lista de presets de fábrica na barra lateral.
    struct PresetListModel : juce::ListBoxModel
    {
        std::function<void(int)> onPick;

        int getNumRows() override { return (int) getFactoryPresets().size(); }

        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override
        {
            if (row < 0 || row >= getNumRows()) return;
            const auto& preset = getFactoryPresets()[(size_t) row];

            if (selected)
            {
                g.setColour(Colours::accent.withAlpha(0.16f));
                g.fillRoundedRectangle(4.f, 2.f, (float) w - 8.f, (float) h - 4.f, 8.f);
            }

            g.setColour(selected ? Colours::accent : Colours::textMain);
            g.setFont(juce::FontOptions(13.f, selected ? juce::Font::bold : juce::Font::plain));
            g.drawText(preset.name, 16, 0, w - 90, h, juce::Justification::centredLeft);

            g.setColour(Colours::textDim);
            g.setFont(juce::FontOptions(10.f));
            g.drawText(preset.category, w - 80, 0, 66, h, juce::Justification::centredRight);
        }

        void listBoxItemClicked(int row, const juce::MouseEvent&) override
        {
            if (onPick) onPick(row);
        }
    };
}
