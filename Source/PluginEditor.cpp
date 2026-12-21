#include "PluginEditor.h"
#include "Presets/PresetLibrary.h"
#include "Parameters/ParameterIDs.h"
#include "DSP/MicrophoneModel.h"

namespace UVE
{
    namespace
    {
        using Knob = UI::KnobSpec;
        using Combo = UI::ComboSpec;

        // Página EQ: curva + espectro e as 8 bandas.
        class EQPage : public juce::Component
        {
        public:
            explicit EQPage(UVEProcessor& p) : vts(p.apvts)
            {
                msButton.setClickingTogglesState(true);
                addAndMakeVisible(msButton);
                msAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, ID::eqMidSide, msButton);
                const juce::StringArray types { "Bell", "Low Shelf", "High Shelf", "High Pass", "Low Pass", "Notch" };

                for (int i = 0; i < ID::eqBandCount; ++i)
                {
                    auto& b = bands[(size_t) i];
                    const auto prefix = juce::String(ID::eqPrefix) + juce::String(i + 1);

                    b.title.setText("BAND " + juce::String(i + 1), juce::dontSendNotification);
                    b.title.setJustificationType(juce::Justification::centred);
                    b.title.setColour(juce::Label::textColourId, UI::Colours::textDim);
                    addAndMakeVisible(b.title);

                    b.type.addItemList(types, 1);
                    addAndMakeVisible(b.type);
                    b.on.setClickingTogglesState(true);
                    b.on.setButtonText("ON");
                    addAndMakeVisible(b.on);

                    for (auto* s : { &b.freq, &b.gain, &b.q })
                    {
                        s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
                        s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 14);
                        addAndMakeVisible(*s);
                    }

                    using V = juce::AudioProcessorValueTreeState;
                    b.freqAtt = std::make_unique<V::SliderAttachment>(vts, prefix + "Freq", b.freq);
                    b.gainAtt = std::make_unique<V::SliderAttachment>(vts, prefix + "Gain", b.gain);
                    b.qAtt    = std::make_unique<V::SliderAttachment>(vts, prefix + "Q", b.q);
                    b.typeAtt = std::make_unique<V::ComboBoxAttachment>(vts, prefix + "Type", b.type);
                    b.onAtt   = std::make_unique<V::ButtonAttachment>(vts, prefix + "On", b.on);
                }
            }

            void resized() override
            {
                auto area = getLocalBounds().reduced(6);
                msButton.setBounds(area.removeFromTop(26).removeFromRight(150).reduced(0, 2));
                area.removeFromTop(6);

                const int colW = area.getWidth() / ID::eqBandCount;
                for (int i = 0; i < ID::eqBandCount; ++i)
                {
                    auto& b = bands[(size_t) i];
                    auto col = area.removeFromLeft(colW).reduced(3);
                    b.title.setBounds(col.removeFromTop(16));
                    b.on.setBounds(col.removeFromTop(18).withSizeKeepingCentre(60, 18));
                    b.type.setBounds(col.removeFromTop(22));
                    const int third = col.getHeight() / 3;
                    b.freq.setBounds(col.removeFromTop(third));
                    b.gain.setBounds(col.removeFromTop(third));
                    b.q.setBounds(col);
                }
            }

        private:
            struct Band
            {
                juce::Label title;
                juce::Slider freq, gain, q;
                juce::ComboBox type;
                juce::TextButton on;
                std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAtt, gainAtt, qAtt;
                std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAtt;
                std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt;
            };

            juce::AudioProcessorValueTreeState& vts;
            juce::TextButton msButton { "MID / SIDE" };
            std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> msAtt;
            std::array<Band, ID::eqBandCount> bands;
        };

        // Fábrica: aceita listas entre chaves (make_unique não as encaminha).
        std::unique_ptr<UI::ModulePanel> panel(juce::AudioProcessorValueTreeState& vts,
                                               const char* title, const char* onId,
                                               std::vector<UI::KnobSpec> knobs,
                                               std::vector<UI::ComboSpec> combos = {})
        {
            return std::make_unique<UI::ModulePanel>(vts, juce::String(title), onId, knobs, combos);
        }

        // Página de um grupo de módulos, dispostos lado a lado.
        class ModuleRow : public juce::Component
        {
        public:
            void addPanel(std::unique_ptr<UI::ModulePanel> p, float weight)
            {
                addAndMakeVisible(*p);
                weights.push_back(weight);
                panels.push_back(std::move(p));
            }

            void resized() override
            {
                float total = 0.f;
                for (auto w : weights) total += w;
                auto area = getLocalBounds().reduced(6);
                for (size_t i = 0; i < panels.size(); ++i)
                {
                    const int w = (int) (area.getWidth() * (weights[i] / total));
                    panels[i]->setBounds(area.removeFromLeft(w).reduced(5));
                }
            }

        private:
            std::vector<std::unique_ptr<UI::ModulePanel>> panels;
            std::vector<float> weights;
        };

        std::unique_ptr<juce::Component> makeDynamicsPage(juce::AudioProcessorValueTreeState& vts)
        {
            auto row = std::make_unique<ModuleRow>();
            row->addPanel(panel(vts, "NOISE GATE", ID::gateOn,
                {
                    Knob { ID::gateThreshold, "THRESH" }, Knob { ID::gateRange, "RANGE" },
                    Knob { ID::gateAttack, "ATTACK" }, Knob { ID::gateRelease, "RELEASE" },
                    Knob { ID::gateRatio, "RATIO" }
                },
                { Combo { ID::gateMode, { "Gate", "Expander" }, "MODE" } }), 1.f);
            row->addPanel(panel(vts, "PLOSIVE", ID::plsOn,
                { Knob { ID::plsThreshold, "THRESH" }, Knob { ID::plsRange, "RANGE" } }), 0.8f);
            row->addPanel(panel(vts, "DE-ESSER", ID::deEsserOn,
                {
                    Knob { ID::deEsserFreq, "FREQ" }, Knob { ID::deEsserThreshold, "THRESH" },
                    Knob { ID::deEsserAmount, "AMOUNT" }, Knob { ID::deEsserRange, "RANGE" }
                }), 1.f);
            return row;
        }

        std::unique_ptr<juce::Component> makeColorPage(juce::AudioProcessorValueTreeState& vts)
        {
            auto row = std::make_unique<ModuleRow>();
            row->addPanel(panel(vts, "SATURATION / EXCITER", ID::satOn,
                {
                    Knob { ID::satDrive, "DRIVE" }, Knob { ID::satTone, "TONE" },
                    Knob { ID::satMix, "MIX" }, Knob { ID::satOutput, "OUTPUT" }
                },
                { Combo { ID::satType, { "Tube", "Tape", "Transistor" }, "TYPE" } }), 1.f);
            return row;
        }

        std::unique_ptr<juce::Component> makeMicPage(juce::AudioProcessorValueTreeState& vts)
        {
            auto row = std::make_unique<ModuleRow>();
            row->addPanel(panel(vts, "MICROPHONE (APROX. TONAL)", ID::micOn,
                {
                    Knob { ID::micIntensity, "INTENSITY" }, Knob { ID::micCharacter, "CHARACTER" },
                    Knob { ID::micProximity, "PROXIMITY" }, Knob { ID::micPresence, "PRESENCE" },
                    Knob { ID::micAir, "AIR" }, Knob { ID::micOutput, "OUTPUT" }
                },
                { Combo { ID::micSource, DSP::getMicProfileNames(), "SOURCE" },
                  Combo { ID::micTarget, DSP::getMicProfileNames(), "TARGET" } }), 1.f);
            return row;
        }

        std::unique_ptr<juce::Component> makeSpacePage(juce::AudioProcessorValueTreeState& vts)
        {
            auto row = std::make_unique<ModuleRow>();
            row->addPanel(panel(vts, "REVERB (AJUSTES)", ID::revOn,
                {
                    Knob { ID::revSize, "SIZE" }, Knob { ID::revDamping, "DAMPING" },
                    Knob { ID::revWidth, "WIDTH" }, Knob { ID::revLowCut, "LOW CUT" },
                    Knob { ID::revHighCut, "HIGH CUT" }
                }), 1.2f);
            row->addPanel(panel(vts, "DELAY (AJUSTES)", ID::dlyOn,
                { Knob { ID::dlyLowCut, "LOW CUT" }, Knob { ID::dlyHighCut, "HIGH CUT" } }), 0.8f);
            row->addPanel(panel(vts, "STEREO WIDTH", ID::widthOn,
                { Knob { ID::widthAmount, "WIDTH" } }), 0.7f);
            return row;
        }
    }

    namespace
    {
        juce::File userPresetFolder()
        {
            return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                       .getChildFile("UltimateVocalEngine").getChildFile("Presets");
        }

        void drawCard(juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
        {
            auto f = r.toFloat();
            g.setColour(UI::Colours::panel);
            g.fillRoundedRectangle(f, 10.f);
            g.setColour(UI::Colours::panelEdge);
            g.drawRoundedRectangle(f.reduced(0.5f), 10.f, 1.f);
            g.setColour(UI::Colours::textMain);
            g.setFont(juce::FontOptions(12.f, juce::Font::bold));
            g.drawText(title, r.getX() + 14, r.getY() + 8, r.getWidth() - 28, 18, juce::Justification::centredLeft);
        }

        void placeKnob(juce::Slider& s, juce::Label& l, juce::Rectangle<int> r)
        {
            l.setBounds(r.removeFromTop(16));
            s.setBounds(r);
        }
    }

    void UVEEditor::saveUserPreset()
    {
        const auto folder = userPresetFolder();
        folder.createDirectory();
        const auto file = folder.getChildFile("Preset " + juce::Time::getCurrentTime().formatted("%Y-%m-%d %H-%M-%S") + ".xml");
        if (auto xml = processor.apvts.copyState().createXml())
        {
            if (xml->writeTo(file))
            {
                currentUserFile = file;
                currentPreset = -1;
            }
        }
        refreshNameAndButtons();
    }

    void UVEEditor::loadUserPresetFile(const juce::File& file)
    {
        if (auto xml = juce::XmlDocument::parse(file))
        {
            processor.apvts.replaceState(juce::ValueTree::fromXml(*xml));
            currentUserFile = file;
            currentPreset = -1;
        }
        refreshNameAndButtons();
    }

    void UVEEditor::showUserPresetMenu()
    {
        const auto files = userPresetFolder().findChildFiles(juce::File::findFiles, false, "*.xml");

        juce::PopupMenu menu;
        if (files.isEmpty())
            menu.addItem(-1, "(nenhum preset salvo)", false, false);
        for (int i = 0; i < files.size(); ++i)
            menu.addItem(i + 1, files[i].getFileNameWithoutExtension());

        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&loadButton),
            [safe = juce::Component::SafePointer<UVEEditor>(this), files](int result)
            {
                if (safe == nullptr || result <= 0 || result > files.size())
                    return;
                safe->loadUserPresetFile(files[result - 1]);
            });
    }

    void UVEEditor::deleteCurrentUserPreset()
    {
        if (currentUserFile.existsAsFile())
            currentUserFile.deleteFile();
        currentUserFile = juce::File();
        refreshNameAndButtons();
    }

    void UVEEditor::applyPresetIndex(int index)
    {
        const auto& presets = getFactoryPresets();
        if (index < 0 || index >= (int) presets.size())
            return;
        currentPreset = index;
        currentUserFile = juce::File();
        applyPreset(processor.apvts, presets[(size_t) index]);
        refreshNameAndButtons();
    }

    void UVEEditor::refreshNameAndButtons()
    {
        const auto& presets = getFactoryPresets();
        if (currentUserFile != juce::File())
            presetNameLabel.setText(currentUserFile.getFileNameWithoutExtension(), juce::dontSendNotification);
        else if (currentPreset >= 0 && currentPreset < (int) presets.size())
            presetNameLabel.setText(presets[(size_t) currentPreset].name, juce::dontSendNotification);
        else
            presetNameLabel.setText("Sem preset", juce::dontSendNotification);

        deleteButton.setEnabled(currentUserFile != juce::File());
    }

    UVEEditor::UVEEditor(UVEProcessor& p)
        : AudioProcessorEditor(&p), processor(p), scope(p), display(p), chain(p.apvts), flow(p.apvts)
    {
        setLookAndFeel(&laf);

        auto& vts = processor.apvts;

        // ---- Cabeçalho ----
        prevButton.onClick = [this]
        {
            const int n = (int) getFactoryPresets().size();
            applyPresetIndex(currentPreset <= 0 ? n - 1 : currentPreset - 1);
        };
        nextButton.onClick = [this]
        {
            const int n = (int) getFactoryPresets().size();
            applyPresetIndex((currentPreset + 1) % n);
        };
        headerSaveButton.onClick = [this] { saveUserPreset(); };
        deleteButton.onClick = [this] { deleteCurrentUserPreset(); };
        deleteButton.setEnabled(false);

        presetNameLabel.setJustificationType(juce::Justification::centred);
        presetNameLabel.setFont(juce::FontOptions(15.f, juce::Font::bold));
        presetNameLabel.setColour(juce::Label::textColourId, UI::Colours::textMain);

        onButton.setClickingTogglesState(true);
        onButton.setToggleState(! processor.apvts.getRawParameterValue(ID::bypass)->load(), juce::dontSendNotification);
        onButton.onClick = [this]
        {
            if (auto* param = processor.apvts.getParameter(ID::bypass))
                param->setValueNotifyingHost(onButton.getToggleState() ? 0.f : 1.f);
        };

        for (auto* c : std::initializer_list<juce::Component*> { &prevButton, &nextButton, &presetNameLabel,
                                                                 &headerSaveButton, &deleteButton, &onButton })
            addAndMakeVisible(*c);

        // ---- Barra lateral ----
        presetsTitle.setText("PRESETS", juce::dontSendNotification);
        presetsTitle.setFont(juce::FontOptions(12.f, juce::Font::bold));
        presetsTitle.setColour(juce::Label::textColourId, UI::Colours::textMain);
        addAndMakeVisible(presetsTitle);

        presetModel.onPick = [this](int row) { applyPresetIndex(row); };
        presetList.setModel(&presetModel);
        presetList.setRowHeight(34);
        presetList.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        presetList.setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(presetList);

        loadButton.onClick = [this] { showUserPresetMenu(); };
        sidebarSaveButton.onClick = [this] { saveUserPreset(); };
        addAndMakeVisible(loadButton);
        addAndMakeVisible(sidebarSaveButton);

        // ---- Vocal processing: input, output, mix ----
        for (auto pair : { std::make_pair(&inputKnob, &inputLabel), std::make_pair(&outputKnob, &outputLabel), std::make_pair(&mixKnob, &mixLabel) })
        {
            pair.first->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            pair.first->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 16);
            addAndMakeVisible(*pair.first);
            pair.second->setJustificationType(juce::Justification::centred);
            pair.second->setFont(juce::FontOptions(11.f, juce::Font::bold));
            pair.second->setColour(juce::Label::textColourId, UI::Colours::textDim);
            addAndMakeVisible(*pair.second);
        }
        inputLabel.setText("INPUT", juce::dontSendNotification);
        outputLabel.setText("OUTPUT", juce::dontSendNotification);
        mixLabel.setText("MIX", juce::dontSendNotification);
        inputAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, ID::inputGain, inputKnob);
        outputAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, ID::outputGain, outputKnob);
        mixAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, ID::mix, mixKnob);

        // ---- EQ: atalhos LOW / MID / HIGH (bandas 2, 4 e 7) ----
        for (auto pair : { std::make_pair(&lowKnob, &lowLabel), std::make_pair(&midKnob, &midLabel), std::make_pair(&highKnob, &highLabel) })
        {
            pair.first->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            pair.first->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 14);
            addAndMakeVisible(*pair.first);
            pair.second->setJustificationType(juce::Justification::centred);
            pair.second->setFont(juce::FontOptions(10.f, juce::Font::bold));
            pair.second->setColour(juce::Label::textColourId, UI::Colours::textDim);
            addAndMakeVisible(*pair.second);
        }
        lowLabel.setText("LOW 200 HZ", juce::dontSendNotification);
        midLabel.setText("MID 1 KHZ", juce::dontSendNotification);
        highLabel.setText("HIGH 10 KHZ", juce::dontSendNotification);
        lowAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "eq2Gain", lowKnob);
        midAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "eq4Gain", midKnob);
        highAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "eq7Gain", highKnob);

        addAndMakeVisible(scope);
        addAndMakeVisible(display);
        addAndMakeVisible(chain);
        addAndMakeVisible(flow);

        // ---- Cartões inferiores ----
        compPanel = panel(vts, "COMPRESSOR", ID::compOn,
            {
                Knob { ID::compThreshold, "THRESH" }, Knob { ID::compRatio, "RATIO" },
                Knob { ID::compAttack, "ATTACK" }, Knob { ID::compRelease, "RELEASE" },
                Knob { ID::compKnee, "KNEE" }, Knob { ID::compMakeup, "MAKEUP" }
            },
            { Combo { ID::compModel, { "FET", "VCA", "Optical" }, "MODEL" } });
        reverbPanel = panel(vts, "REVERB", ID::revOn,
            {
                Knob { ID::revDecay, "DECAY" }, Knob { ID::revPreDelay, "PRE-DLY" }, Knob { ID::revMix, "MIX" }
            },
            { Combo { ID::revMode, { "Room", "Plate", "Hall", "Chamber" }, "MODE" } });
        delayPanel = panel(vts, "DELAY", ID::dlyOn,
            {
                Knob { ID::dlyMix, "MIX" }, Knob { ID::dlyFeedback, "FEEDBACK" }, Knob { ID::dlyWidth, "WIDTH" }
            },
            { Combo { ID::dlyDivision, { "1/4", "1/8", "1/8 Dotted", "1/16" }, "DIVISION" },
              Combo { ID::dlyMode, { "Stereo", "Ping Pong" }, "MODE" } });
        addAndMakeVisible(*compPanel);
        addAndMakeVisible(*reverbPanel);
        addAndMakeVisible(*delayPanel);

        // ---- Abas ----
        eqPage       = std::make_unique<EQPage>(processor);
        dynamicsPage = makeDynamicsPage(vts);
        colorPage    = makeColorPage(vts);
        micPage      = makeMicPage(vts);
        spacePage    = makeSpacePage(vts);

        tabs.addTab("EQ BANDS", UI::Colours::panel, eqPage.get(), false);
        tabs.addTab("DYNAMICS", UI::Colours::panel, dynamicsPage.get(), false);
        tabs.addTab("COLOR", UI::Colours::panel, colorPage.get(), false);
        tabs.addTab("MIC", UI::Colours::panel, micPage.get(), false);
        tabs.addTab("SPACE", UI::Colours::panel, spacePage.get(), false);
        addAndMakeVisible(tabs);

        refreshNameAndButtons();

        setResizable(true, true);
        setResizeLimits(1100, 900, 1900, 1300);
        setSize(1280, 1040);

        startTimerHz(30);
    }

    UVEEditor::~UVEEditor()
    {
        stopTimer();
        presetList.setModel(nullptr);
        tabs.clearTabs();
        setLookAndFeel(nullptr);
    }

    void UVEEditor::timerCallback()
    {
        const float in = processor.inputPeak.load();
        const float out = processor.outputPeak.load();
        const float gr = processor.compressorGainReduction.load();
        displayIn = in > displayIn ? in : displayIn * 0.9f;
        displayOut = out > displayOut ? out : displayOut * 0.9f;
        displayGR = gr > displayGR ? gr : displayGR * 0.92f;

        // O botão ON reflete o estado real do bypass (também quando muda por automação).
        const bool active = processor.apvts.getRawParameterValue(ID::bypass)->load() < 0.5f;
        if (onButton.getToggleState() != active)
            onButton.setToggleState(active, juce::dontSendNotification);

        repaint(meterArea);
    }

    void UVEEditor::paint(juce::Graphics& g)
    {
        g.fillAll(UI::Colours::background);

        // Cabeçalho
        g.setColour(UI::Colours::accent);
        g.setFont(juce::FontOptions(34.f, juce::Font::bold));
        g.drawText("UVE", 18, 14, 90, 44, juce::Justification::centredLeft);
        g.setColour(UI::Colours::textMain);
        g.setFont(juce::FontOptions(16.f, juce::Font::bold));
        g.drawText("ULTIMATE VOCAL ENGINE", 110, 16, 300, 20, juce::Justification::centredLeft);
        g.setColour(UI::Colours::textDim);
        g.setFont(juce::FontOptions(10.f));
        g.drawText("PROFESSIONAL VOCAL MIXING", 110, 36, 300, 14, juce::Justification::centredLeft);

        // Medidor de nível do cabeçalho (ícone)
        g.setColour(UI::Colours::accent);
        for (int i = 0; i < 4; ++i)
            g.fillRoundedRectangle((float) (getWidth() - 226 + i * 9), (float) (46 - (i + 1) * 6), 5.f, (float) ((i + 1) * 6), 1.5f);

        g.setColour(UI::Colours::panelEdge);
        g.drawHorizontalLine(70, 0.f, (float) getWidth());

        // Barra lateral
        auto side = juce::Rectangle<int>(12, 84, 240, getHeight() - 84 - 46);
        drawCard(g, side, "");

        // Cartões
        drawCard(g, vocalRect, "VOCAL PROCESSING");
        drawCard(g, levelsRect, "LEVELS");
        drawCard(g, eqRect, "EQ");

        // Medidores
        if (! meterArea.isEmpty())
        {
            auto drawBar = [&g](juce::Rectangle<int> r, float fill01, bool isGR, const juce::String& name)
            {
                g.setColour(UI::Colours::knobBody);
                g.fillRoundedRectangle(r.toFloat(), 3.f);
                const float h = juce::jlimit(0.f, 1.f, fill01) * (float) r.getHeight();
                juce::Rectangle<float> fill = isGR
                    ? juce::Rectangle<float>((float) r.getX(), (float) r.getY(), (float) r.getWidth(), h)
                    : juce::Rectangle<float>((float) r.getX(), (float) r.getBottom() - h, (float) r.getWidth(), h);
                g.setColour(isGR ? UI::Colours::textMain.withAlpha(0.85f)
                                 : (fill01 > 0.99f ? juce::Colours::red : UI::Colours::accent));
                g.fillRoundedRectangle(fill, 3.f);
                g.setColour(UI::Colours::textDim);
                g.setFont(juce::FontOptions(10.f));
                g.drawText(name, r.getX() - 10, r.getBottom() + 2, r.getWidth() + 20, 14, juce::Justification::centred);
            };

            const int barW = 30;
            const int gap = (meterArea.getWidth() - 3 * barW) / 4;
            const int barH = meterArea.getHeight() - 20;
            drawBar({ meterArea.getX() + gap, meterArea.getY(), barW, barH },
                    juce::Decibels::gainToDecibels(displayIn, -60.f) / 60.f + 1.f, false, "IN");
            drawBar({ meterArea.getX() + 2 * gap + barW, meterArea.getY(), barW, barH },
                    juce::Decibels::gainToDecibels(displayOut, -60.f) / 60.f + 1.f, false, "OUT");
            drawBar({ meterArea.getX() + 3 * gap + 2 * barW, meterArea.getY(), barW, barH },
                    displayGR / 24.f, true, "GR");
        }

        // Rodapé
        g.setColour(UI::Colours::textDim);
        g.setFont(juce::FontOptions(10.f));
        g.drawText("UVE v1.0.0  |  Ultimate Vocal Engine", 16, getHeight() - 30, 400, 20, juce::Justification::centredLeft);
        g.drawText("PROFESSIONAL VOCAL PROCESSING", 0, getHeight() - 30, getWidth(), 20, juce::Justification::centred);
        g.setColour(UI::Colours::accent);
        g.drawText("PROCESSAMENTO EM TEMPO REAL", getWidth() - 316, getHeight() - 30, 300, 20, juce::Justification::centredRight);
    }

    void UVEEditor::resized()
    {
        // ---- Cabeçalho: controles alinhados à direita e ao centro ----
        {
            const int W = getWidth();
            prevButton.setBounds(330, 22, 34, 28);
            presetNameLabel.setBounds(370, 22, W - 370 - 490, 28);
            nextButton.setBounds(W - 490 + 6, 22, 34, 28);
            headerSaveButton.setBounds(W - 448, 22, 60, 28);
            deleteButton.setBounds(W - 384, 22, 50, 28);
            onButton.setBounds(W - 318, 22, 92, 28);
        }

        auto area = juce::Rectangle<int>(0, 70, getWidth(), getHeight() - 70 - 36);

        // ---- Barra lateral ----
        auto side = juce::Rectangle<int>(12, 84, 240, getHeight() - 84 - 46);
        {
            auto s = side.reduced(12, 12);
            presetsTitle.setBounds(s.removeFromTop(20));
            auto buttons = s.removeFromBottom(36);
            loadButton.setBounds(buttons.removeFromLeft(buttons.getWidth() / 2).reduced(0, 0).reduced(0, 0));
            sidebarSaveButton.setBounds(buttons.reduced(2, 0));
            presetList.setBounds(s.reduced(0, 6));
        }

        // ---- Área principal ----
        auto main = juce::Rectangle<int>(264, 84, getWidth() - 276, getHeight() - 84 - 46);

        auto topRow = main.removeFromTop(180);
        vocalRect = topRow.removeFromLeft((int) (topRow.getWidth() * 0.56f));
        topRow.removeFromLeft(12);
        levelsRect = topRow;
        main.removeFromTop(12);

        auto midRow = main.removeFromTop(270);
        scopeRect = midRow.removeFromLeft((int) (midRow.getWidth() * 0.56f));
        midRow.removeFromLeft(12);
        chainRect = midRow;
        main.removeFromTop(12);

        auto bottomRow = main.removeFromTop(250);
        const int cardW = (bottomRow.getWidth() - 3 * 12) / 4;
        eqRect = bottomRow.removeFromLeft(cardW);
        bottomRow.removeFromLeft(12);
        compRect = bottomRow.removeFromLeft(cardW);
        bottomRow.removeFromLeft(12);
        reverbRect = bottomRow.removeFromLeft(cardW);
        bottomRow.removeFromLeft(12);
        delayRect = bottomRow;
        main.removeFromTop(12);
        tabsRect = main;

        // Vocal processing: três knobs
        {
            auto r = vocalRect.reduced(14, 12).withTrimmedTop(24);
            const int kw = r.getWidth() / 3;
            placeKnob(inputKnob, inputLabel, r.removeFromLeft(kw).reduced(4, 0));
            placeKnob(outputKnob, outputLabel, r.removeFromLeft(kw).reduced(4, 0));
            placeKnob(mixKnob, mixLabel, r.reduced(4, 0));
        }

        // Levels: as barras são desenhadas no paint dentro desta área
        meterArea = levelsRect.reduced(20, 12).withTrimmedTop(24);

        // Scope e cadeia
        scope.setBounds(scopeRect);
        {
            auto chainHalf = chainRect;
            chain.setBounds(chainHalf.removeFromLeft((int) (chainHalf.getWidth() * 0.5f)));
            chainHalf.removeFromLeft(12);
            flow.setBounds(chainHalf);
        }

        // EQ: display e três knobs
        {
            auto r = eqRect.reduced(12, 10).withTrimmedTop(24);
            auto knobRow = r.removeFromBottom(96);
            display.setBounds(r.reduced(0, 2));
            const int kw = knobRow.getWidth() / 3;
            placeKnob(lowKnob, lowLabel, knobRow.removeFromLeft(kw).reduced(2));
            placeKnob(midKnob, midLabel, knobRow.removeFromLeft(kw).reduced(2));
            placeKnob(highKnob, highLabel, knobRow.reduced(2));
        }

        compPanel->setBounds(compRect);
        reverbPanel->setBounds(reverbRect);
        delayPanel->setBounds(delayRect);

        tabs.setBounds(tabsRect);
    }
}
