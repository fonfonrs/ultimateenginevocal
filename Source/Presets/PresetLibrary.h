#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>

namespace UVE
{
    // Preset de fábrica: lista de (ID do parâmetro, valor em unidades reais).
    // Parâmetros não listados voltam ao padrão ao aplicar o preset.
    struct FactoryPreset
    {
        juce::String name;
        juce::String category;
        std::vector<std::pair<const char*, float>> values;
    };

    const std::vector<FactoryPreset>& getFactoryPresets();

    // Restaura todos os parâmetros ao padrão.
    void resetAllParameters(juce::AudioProcessorValueTreeState& apvts);

    // Aplica um preset (reseta antes, depois escreve os valores).
    void applyPreset(juce::AudioProcessorValueTreeState& apvts, const FactoryPreset& preset);
}
