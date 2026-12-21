#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "UI/UVELookAndFeel.h"
#include "UI/EQDisplay.h"
#include "UI/WaveformView.h"
#include "UI/ChainPanel.h"
#include "UI/ModulePanel.h"
#include "UI/PresetListModel.h"

namespace UVE
{
    class UVEEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
    {
    public:
        explicit UVEEditor(UVEProcessor&);
        ~UVEEditor() override;

        void paint(juce::Graphics&) override;
        void resized() override;

    private:
        void timerCallback() override;
        void applyPresetIndex(int index);
        void saveUserPreset();
        void showUserPresetMenu();
        void loadUserPresetFile(const juce::File& file);
        void deleteCurrentUserPreset();
        void refreshNameAndButtons();

        UVEProcessor& processor;
        UI::UVELookAndFeel laf;

        // Cabeçalho
        juce::TextButton prevButton { "<" }, nextButton { ">" };
        juce::Label presetNameLabel;
        juce::TextButton headerSaveButton { "SAVE" }, deleteButton { "DEL" };
        juce::TextButton onButton { "ON" };

        // Barra lateral
        juce::Label presetsTitle;
        UI::PresetListModel presetModel;
        juce::ListBox presetList;
        juce::TextButton loadButton { "LOAD" }, sidebarSaveButton { "SAVE" };

        // Vocal processing (ganhos e mix)
        juce::Slider inputKnob, outputKnob, mixKnob;
        juce::Label inputLabel, outputLabel, mixLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAtt, outputAtt, mixAtt;

        // Áreas dos cartões (preenchidas em resized)
        juce::Rectangle<int> vocalRect, levelsRect, eqRect, chainRect, scopeRect, compRect, reverbRect, delayRect, tabsRect;
        juce::Rectangle<int> meterArea;

        // Visualizações
        UI::WaveformView scope;
        UI::EQDisplay display;
        UI::ChainPanel chain;
        UI::FlowView flow;

        // EQ: três controles de atalho (bandas 2, 4 e 7)
        juce::Slider lowKnob, midKnob, highKnob;
        juce::Label lowLabel, midLabel, highLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowAtt, midAtt, highAtt;

        // Módulos dos cartões de baixo
        std::unique_ptr<UI::ModulePanel> compPanel, reverbPanel, delayPanel;

        // Abas
        juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
        std::unique_ptr<juce::Component> eqPage, dynamicsPage, colorPage, micPage, spacePage;

        int currentPreset = -1;
        juce::File currentUserFile;
        float displayIn = 0.f, displayOut = 0.f, displayGR = 0.f;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UVEEditor)
    };
}
