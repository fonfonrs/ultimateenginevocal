#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace UVE::UI
{
    // Paleta: preto esverdeado, painéis escuros e verde como destaque.
    namespace Colours
    {
        inline const juce::Colour background { 0xff0b0e0c };
        inline const juce::Colour panel      { 0xff131815 };
        inline const juce::Colour panelEdge  { 0xff222b25 };
        inline const juce::Colour textMain   { 0xffe9f1ea };
        inline const juce::Colour textDim    { 0xff7d8a81 };
        inline const juce::Colour accent     { 0xff3ee06c };  // verde de destaque
        inline const juce::Colour knobBody   { 0xff1c231e };
        inline const juce::Colour knobRing   { 0xff2c3730 };
    }

    class UVELookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        UVELookAndFeel()
        {
            setColour(juce::ResizableWindow::backgroundColourId, Colours::background);
            setColour(juce::Slider::textBoxTextColourId, Colours::textMain);
            setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            setColour(juce::Label::textColourId, Colours::textDim);
            setColour(juce::ComboBox::backgroundColourId, Colours::panel);
            setColour(juce::ComboBox::textColourId, Colours::textMain);
            setColour(juce::ComboBox::outlineColourId, Colours::panelEdge);
            setColour(juce::ToggleButton::textColourId, Colours::textDim);
            setColour(juce::TextButton::buttonColourId, Colours::panel);
            setColour(juce::TextButton::buttonOnColourId, Colours::accent.withAlpha(0.25f));
            setColour(juce::TextButton::textColourOffId, Colours::textDim);
            setColour(juce::TextButton::textColourOnId, Colours::textMain);
            setColour(juce::TabbedComponent::backgroundColourId, Colours::background);
            setColour(juce::TabbedButtonBar::tabTextColourId, Colours::textDim);
            setColour(juce::TabbedButtonBar::frontTextColourId, Colours::accent);
        }

        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float startAngle, float endAngle,
                              juce::Slider& slider) override
        {
            const auto bounds = juce::Rectangle<float>((float) x, (float) y,
                                                       (float) width, (float) height).reduced(4.f);
            const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto centre = bounds.getCentre();
            const auto angle  = startAngle + sliderPos * (endAngle - startAngle);

            // Sombra suave para dar profundidade.
            g.setColour(juce::Colours::black.withAlpha(0.45f));
            g.fillEllipse(centre.x - radius + 2.f, centre.y - radius + 3.f, radius * 2.f, radius * 2.f);

            // Corpo do knob com leve gradiente (aparência de hardware).
            juce::ColourGradient body(Colours::knobBody.brighter(0.08f), centre.x, centre.y - radius,
                                      Colours::knobBody.darker(0.25f), centre.x, centre.y + radius, false);
            g.setGradientFill(body);
            g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.f, radius * 2.f);

            g.setColour(Colours::knobRing);
            g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.f, radius * 2.f, 1.5f);

            // Arco de valor.
            const auto arcRadius = radius - 4.f;
            juce::Path track;
            track.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.f,
                                startAngle, endAngle, true);
            g.setColour(Colours::panelEdge);
            g.strokePath(track, juce::PathStrokeType(3.f));

            juce::Path value;
            value.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.f,
                                startAngle, angle, true);
            g.setColour(Colours::accent);
            g.strokePath(value, juce::PathStrokeType(3.f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));

            // Indicador.
            juce::Path pointer;
            pointer.addRectangle(-1.5f, -radius + 6.f, 3.f, radius * 0.45f);
            g.setColour(Colours::textMain);
            g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
        }
    };
}
