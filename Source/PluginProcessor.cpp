#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters/ParameterIDs.h"

namespace UVE
{
    namespace
    {
        float param(const juce::AudioProcessorValueTreeState& vts, const char* id) noexcept
        {
            return vts.getRawParameterValue(id)->load();
        }

        bool on(const juce::AudioProcessorValueTreeState& vts, const char* id) noexcept
        {
            return param(vts, id) > 0.5f;
        }
    }

    UVEProcessor::UVEProcessor()
        : AudioProcessor(BusesProperties()
                            .withInput("Input", juce::AudioChannelSet::stereo(), true)
                            .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          apvts(*this, nullptr, "PARAMETERS", createParameterLayout()),
          eq(apvts)
    {
    }

    void UVEProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
    {
        const int channels = juce::jmax(1, getTotalNumOutputChannels());
        maxBlockSize = juce::jmax(16, samplesPerBlock);
        currentSampleRate.store(sampleRate);

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = (juce::uint32) maxBlockSize;
        spec.numChannels = (juce::uint32) channels;

        inputGain.prepare(spec);
        outputGain.prepare(spec);
        inputGain.setRampDurationSeconds(0.05);
        outputGain.setRampDurationSeconds(0.05);
        inputGain.reset();
        outputGain.reset();

        eq.prepare(spec);
        gate.prepare(sampleRate, channels);
        mic.prepare(sampleRate, channels);
        plosive.prepare(sampleRate, channels);
        deEsser.prepare(sampleRate, channels);
        compressor.prepare(sampleRate);
        saturation.prepare(sampleRate, maxBlockSize, channels);
        delay.prepare(sampleRate, channels);
        reverb.prepare(sampleRate, maxBlockSize, channels);
        width.prepare(sampleRate);

        // Latência: lookahead do gate + atraso do oversampling. O mesmo atraso
        // é aplicado ao sinal seco, para que o mix global fique alinhado.
        latencySamples = gate.getLatencySamples() + saturation.getLatencySamples();
        setLatencySamples(latencySamples);

        dryBuffer.setSize(channels, maxBlockSize);
        for (auto& d : dryDelay)
        {
            d.prepare(latencySamples + 4);
            d.reset();
        }

        spectrumFifo.reset();
        waveFifo.reset();
    }

    void UVEProcessor::releaseResources()
    {
        eq.reset();
    }

    bool UVEProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
    {
        const auto& in = layouts.getMainInputChannelSet();
        const auto& out = layouts.getMainOutputChannelSet();

        if (in != out)
            return false;

        return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    }

    void UVEProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
    {
        juce::ScopedNoDenormals noDenormals;

        // Os módulos foram preparados com maxBlockSize. Se o host mandar um bloco maior,
        // ele é processado em pedaços desse tamanho, sem estourar os buffers internos.
        const int total = buffer.getNumSamples();
        const int channels = juce::jmin(buffer.getNumChannels(), 2);

        for (int start = 0; start < total; start += maxBlockSize)
        {
            const int n = juce::jmin(maxBlockSize, total - start);

            float* pointers[2] { nullptr, nullptr };
            for (int ch = 0; ch < channels; ++ch)
                pointers[ch] = buffer.getWritePointer(ch) + start;

            juce::AudioBuffer<float> chunk;
            chunk.setDataToReferTo(pointers, channels, n);
            processChunk(chunk);
        }
    }

    void UVEProcessor::processChunk(juce::AudioBuffer<float>& buffer)
    {

        const int numSamples = juce::jmin(buffer.getNumSamples(), dryBuffer.getNumSamples());
        const int numIn = getTotalNumInputChannels();
        const int numOut = getTotalNumOutputChannels();
        const int numCh = juce::jmin(buffer.getNumChannels(), 2);

        for (int ch = numIn; ch < numOut; ++ch)
            buffer.clear(ch, 0, buffer.getNumSamples());

        // Tempo do projeto (FL Studio envia via playhead).
        if (auto* playHead = getPlayHead())
            if (auto position = playHead->getPosition())
                if (auto bpm = position->getBpm())
                    hostBpm.store(*bpm);

        // Medidor de entrada.
        float inPeak = 0.f;
        for (int ch = 0; ch < numCh; ++ch)
            inPeak = juce::jmax(inPeak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
        inputPeak.store(inPeak);

        // Sinal seco original, usado no mix global e no alinhamento de latência.
        for (int ch = 0; ch < numCh; ++ch)
            dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

        // Ganho de entrada.
        inputGain.setGainDecibels(param(apvts, ID::inputGain));
        {
            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            inputGain.process(ctx);
        }

        // ---- Cadeia de processamento ----

        // 1. Noise control (gate/expander com lookahead).
        DSP::NoiseGate::Settings gs;
        gs.mode = param(apvts, ID::gateMode) > 0.5f ? DSP::NoiseGate::Mode::Expander : DSP::NoiseGate::Mode::Gate;
        gs.thresholdDb = param(apvts, ID::gateThreshold);
        gs.rangeDb = param(apvts, ID::gateRange);
        gs.attackMs = param(apvts, ID::gateAttack);
        gs.releaseMs = param(apvts, ID::gateRelease);
        gs.ratio = param(apvts, ID::gateRatio);
        gate.setSettings(gs);
        gate.process(buffer, on(apvts, ID::gateOn));

        // 1b. Microfone: aproximação tonal de origem para destino.
        DSP::MicrophoneModel::Settings ms;
        ms.source = (int) param(apvts, ID::micSource);
        ms.target = (int) param(apvts, ID::micTarget);
        ms.intensityPct = param(apvts, ID::micIntensity);
        ms.proximityDb = param(apvts, ID::micProximity);
        ms.presenceDb = param(apvts, ID::micPresence);
        ms.airDb = param(apvts, ID::micAir);
        ms.characterPct = param(apvts, ID::micCharacter);
        ms.outputDb = param(apvts, ID::micOutput);
        mic.setSettings(ms);
        mic.process(buffer, on(apvts, ID::micOn));

        // 1c. Redução de plosivas (grave abaixo de 120 Hz).
        DSP::PlosiveReducer::Settings ps;
        ps.thresholdDb = param(apvts, ID::plsThreshold);
        ps.rangeDb = param(apvts, ID::plsRange);
        plosive.setSettings(ps);
        plosive.process(buffer, on(apvts, ID::plsOn));

        // 2. De-esser (split-band).
        DSP::DeEsser::Settings ds;
        ds.frequencyHz = param(apvts, ID::deEsserFreq);
        ds.thresholdDb = param(apvts, ID::deEsserThreshold);
        ds.amount = param(apvts, ID::deEsserAmount) * 0.01f;
        ds.rangeDb = param(apvts, ID::deEsserRange);
        deEsser.setSettings(ds);
        deEsser.process(buffer, on(apvts, ID::deEsserOn));

        // 3. EQ paramétrico de 8 bandas. Em modo Mid/Side, o EQ atua em M e S separadamente.
        const bool midSide = on(apvts, ID::eqMidSide);
        if (midSide) DSP::encodeMidSide(buffer);
        eq.process(buffer);
        if (midSide) DSP::decodeMidSide(buffer);

        // 4. Compressor (FET / VCA / Optical).
        DSP::Compressor::Settings cs;
        cs.model = (DSP::Compressor::Model) juce::jlimit(0, 2, (int) param(apvts, ID::compModel));
        cs.thresholdDb = param(apvts, ID::compThreshold);
        cs.ratio = param(apvts, ID::compRatio);
        cs.attackMs = param(apvts, ID::compAttack);
        cs.releaseMs = param(apvts, ID::compRelease);
        cs.kneeDb = param(apvts, ID::compKnee);
        cs.makeupDb = param(apvts, ID::compMakeup);
        compressor.setSettings(cs);
        compressor.process(buffer, on(apvts, ID::compOn));
        compressorGainReduction.store(compressor.getGainReductionDb());

        // 5. Saturação / exciter (com oversampling 2x).
        DSP::Saturation::Settings ss;
        ss.type = (DSP::Saturation::Type) juce::jlimit(0, 2, (int) param(apvts, ID::satType));
        ss.driveDb = param(apvts, ID::satDrive);
        ss.toneDb = param(apvts, ID::satTone);
        ss.mixPct = param(apvts, ID::satMix);
        ss.outputDb = param(apvts, ID::satOutput);
        saturation.setSettings(ss);
        saturation.process(buffer, on(apvts, ID::satOn));

        // 6. Delay sincronizado ao BPM.
        DSP::TempoDelay::Settings dls;
        dls.division = (DSP::TempoDelay::Division) juce::jlimit(0, 3, (int) param(apvts, ID::dlyDivision));
        dls.bpm = (float) hostBpm.load();
        dls.feedbackPct = param(apvts, ID::dlyFeedback);
        dls.mixPct = param(apvts, ID::dlyMix);
        dls.widthPct = param(apvts, ID::dlyWidth);
        dls.mode = param(apvts, ID::dlyMode) > 0.5f ? DSP::TempoDelay::Mode::PingPong : DSP::TempoDelay::Mode::Stereo;
        dls.lowCutHz = param(apvts, ID::dlyLowCut);
        dls.highCutHz = param(apvts, ID::dlyHighCut);
        delay.setSettings(dls);
        delay.process(buffer, on(apvts, ID::dlyOn));

        // 7. Reverb.
        DSP::StereoReverb::Settings rs;
        rs.mode = (DSP::StereoReverb::Mode) juce::jlimit(0, 3, (int) param(apvts, ID::revMode));
        rs.decayPct = param(apvts, ID::revDecay);
        rs.preDelayMs = param(apvts, ID::revPreDelay);
        rs.sizePct = param(apvts, ID::revSize);
        rs.dampingPct = param(apvts, ID::revDamping);
        rs.widthPct = param(apvts, ID::revWidth);
        rs.mixPct = param(apvts, ID::revMix);
        rs.lowCutHz = param(apvts, ID::revLowCut);
        rs.highCutHz = param(apvts, ID::revHighCut);
        reverb.setSettings(rs);
        reverb.process(buffer, on(apvts, ID::revOn));

        // 8. Largura estéreo mid/side.
        width.setWidthPercent(param(apvts, ID::widthAmount));
        width.process(buffer, on(apvts, ID::widthOn));

        // 9. Ganho de saída.
        outputGain.setGainDecibels(param(apvts, ID::outputGain));
        {
            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            outputGain.process(ctx);
        }

        // ---- Mix global e alinhamento de latência ----
        // Bypass global: a saída é o sinal seco com o mesmo atraso. A cadeia continua
        // rodando para que os estados internos não sejam quebrados ao reativar.
        const bool bypassed = param(apvts, ID::bypass) > 0.5f;
        const float wetAmount = juce::jlimit(0.f, 1.f, param(apvts, ID::mix) * 0.01f);

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* out = buffer.getWritePointer(ch);
            const auto* dry = dryBuffer.getReadPointer(ch);
            auto& line = dryDelay[ch];

            for (int i = 0; i < numSamples; ++i)
            {
                const float delayedDry = line.read((float) latencySamples);
                line.push(dry[i]);

                const float effectiveWet = bypassed ? 0.f : wetAmount;
                out[i] = delayedDry * (1.f - effectiveWet) + out[i] * effectiveWet;
            }
        }

        // ---- Forma de onda: entrada (antes de qualquer processamento) e saída, decimadas por 4 ----
        {
            int s1, n1, s2, n2;
            const int wanted = (numSamples + 3) / 4;
            waveFifo.prepareToWrite(wanted, s1, n1, s2, n2);
            int k = 0;
            auto put = [&](int slot)
            {
                const int i = k * 4;
                waveInStorage[(size_t) slot] = i < numSamples ? dryBuffer.getSample(0, i) : 0.f;
                waveOutStorage[(size_t) slot] = i < numSamples ? buffer.getSample(0, i) : 0.f;
                ++k;
            };
            for (int i = 0; i < n1; ++i) put(s1 + i);
            for (int i = 0; i < n2; ++i) put(s2 + i);
            waveFifo.finishedWrite(n1 + n2);
        }

        // ---- Medidores e espectro ----
        float outPeak = 0.f;
        for (int ch = 0; ch < numCh; ++ch)
            outPeak = juce::jmax(outPeak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
        outputPeak.store(outPeak);

        // Mono para o analisador, escrito em FIFO sem bloqueio.
        {
            int start1, size1, start2, size2;
            spectrumFifo.prepareToWrite(numSamples, start1, size1, start2, size2);
            auto writeSample = [&](int index, int i)
            {
                float mono = 0.f;
                for (int ch = 0; ch < numCh; ++ch)
                    mono += buffer.getReadPointer(ch)[i];
                spectrumStorage[(size_t) index] = mono / (float) juce::jmax(1, numCh);
            };
            int k = 0;
            for (int i = 0; i < size1; ++i) writeSample(start1 + i, k++);
            for (int i = 0; i < size2; ++i) writeSample(start2 + i, k++);
            spectrumFifo.finishedWrite(size1 + size2);
        }
    }

    int UVEProcessor::pullWaveformSamples(float* inputDst, float* outputDst, int maxSamples) noexcept
    {
        int s1, n1, s2, n2;
        const int available = juce::jmin(maxSamples, waveFifo.getNumReady());
        waveFifo.prepareToRead(available, s1, n1, s2, n2);
        int k = 0;
        for (int i = 0; i < n1; ++i) { inputDst[k] = waveInStorage[(size_t) (s1 + i)]; outputDst[k] = waveOutStorage[(size_t) (s1 + i)]; ++k; }
        for (int i = 0; i < n2; ++i) { inputDst[k] = waveInStorage[(size_t) (s2 + i)]; outputDst[k] = waveOutStorage[(size_t) (s2 + i)]; ++k; }
        waveFifo.finishedRead(n1 + n2);
        return k;
    }

    int UVEProcessor::pullSpectrumSamples(float* destination, int maxSamples) noexcept
    {
        int start1, size1, start2, size2;
        const int available = juce::jmin(maxSamples, spectrumFifo.getNumReady());
        spectrumFifo.prepareToRead(available, start1, size1, start2, size2);

        int k = 0;
        for (int i = 0; i < size1; ++i) destination[k++] = spectrumStorage[(size_t) (start1 + i)];
        for (int i = 0; i < size2; ++i) destination[k++] = spectrumStorage[(size_t) (start2 + i)];

        spectrumFifo.finishedRead(size1 + size2);
        return k;
    }

    juce::AudioProcessorEditor* UVEProcessor::createEditor()
    {
        return new UVEEditor(*this);
    }

    void UVEProcessor::getStateInformation(juce::MemoryBlock& destData)
    {
        auto state = apvts.copyState();
        std::unique_ptr<juce::XmlElement> xml(state.createXml());
        copyXmlToBinary(*xml, destData);
    }

    void UVEProcessor::setStateInformation(const void* data, int sizeInBytes)
    {
        std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
        if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UVE::UVEProcessor();
}
