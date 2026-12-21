#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <vector>
#include "UVELookAndFeel.h"

namespace UVE::UI
{
    struct KnobSpec { const char* id; const char* label; };
    struct ComboSpec { const char* id; juce::StringArray items; const char* label; };

    // Painel de um módulo: cabeçalho com botão ON (bypass individual), menus e knobs.
    class ModulePanel : public juce::Component
    {
    public:
        ModulePanel(juce::AudioProcessorValueTreeState& vts,
                    const juce::String& title,
                    const char* onParamId,
                    const std::vector<KnobSpec>& knobs,
                    const std::vector<ComboSpec>& combos = {});

        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        using Vts = juce::AudioProcessorValueTreeState;

        juce::String title;
        juce::TextButton onButton { "ON" };
        std::unique_ptr<Vts::ButtonAttachment> onAttachment;

        std::vector<std::unique_ptr<juce::Slider>> sliders;
        std::vector<std::unique_ptr<juce::Label>> knobLabels;
        std::vector<std::unique_ptr<Vts::SliderAttachment>> sliderAttachments;

        std::vector<std::unique_ptr<juce::ComboBox>> comboBoxes;
        std::vector<std::unique_ptr<juce::Label>> comboLabels;
        std::vector<std::unique_ptr<Vts::ComboBoxAttachment>> comboAttachments;
    };
}
