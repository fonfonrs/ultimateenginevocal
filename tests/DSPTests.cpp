// Testes numéricos dos módulos DSP. Executa processamento real e verifica o resultado.
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cstdio>
#include <random>

#include "DSP/Compressor.h"
#include "DSP/DeEsser.h"
#include "DSP/NoiseGate.h"
#include "DSP/Saturation.h"
#include "DSP/StereoReverb.h"
#include "DSP/StereoWidth.h"
#include "DSP/TempoDelay.h"
#include "DSP/MicrophoneModel.h"
#include "DSP/PlosiveReducer.h"
#include "DSP/MidSide.h"

using namespace UVE::DSP;

static int failures = 0;
static int passes = 0;

static void check(bool ok, const char* name)
{
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
    ok ? ++passes : ++failures;
}

static double rmsDb(const juce::AudioBuffer<float>& b, int ch, int start, int n)
{
    double sum = 0.0;
    for (int i = start; i < start + n; ++i)
        sum += (double) b.getSample(ch, i) * b.getSample(ch, i);
    return 10.0 * std::log10(std::max(sum / n, 1.0e-20));
}

static bool allFinite(const juce::AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite(b.getSample(ch, i))) return false;
    return true;
}

static juce::AudioBuffer<float> sine(int ch, int n, float freq, float amp, double sr, int startSample = 0)
{
    juce::AudioBuffer<float> b(ch, n);
    for (int c = 0; c < ch; ++c)
        for (int i = 0; i < n; ++i)
            b.setSample(c, i, amp * std::sin(2.0 * juce::MathConstants<double>::pi * freq * (i + startSample) / sr));
    return b;
}

// ---------------------------------------------------------------- Compressor
static void testCompressorSteadyState()
{
    const double sr = 48000.0;
    const int n = (int) (2.0 * sr);
    Compressor comp;
    comp.prepare(sr);
    Compressor::Settings s;
    s.model = Compressor::Model::VCA;
    s.thresholdDb = -18.f; s.ratio = 4.f; s.attackMs = 1.f; s.releaseMs = 50.f; s.kneeDb = 0.f; s.makeupDb = 0.f;
    comp.setSettings(s);

    auto buf = sine(2, n, 1000.f, 0.9f, sr);
    const double inDb = rmsDb(buf, 0, n - 24000, 24000);
    comp.process(buf, true);
    const double outDb = rmsDb(buf, 0, n - 24000, 24000);

    // Detector RMS: sinal de pico 0.9 tem RMS 0.636 (-3.9 dB). Excesso sobre -18 dB = 14.1 dB.
    // Redução esperada = (1 - 1/4) * 14.1 = 10.6 dB.
    const double expected = 0.75 * (inDb + 18.0);
    const double reduction = inDb - outDb;
    std::printf("      compressor reduction measured = %.2f dB (expected %.2f)\n", reduction, expected);
    check(std::abs(reduction - expected) < 0.5, "Compressor VCA: redução de ganho em regime permanente confere com a razão");
    check(std::abs(comp.getGainReductionDb() - (float) expected) < 0.7f, "Compressor: medidor de gain reduction confere");
}

static void testCompressorBelowThreshold()
{
    const double sr = 48000.0;
    const int n = 48000;
    Compressor comp;
    comp.prepare(sr);
    Compressor::Settings s;
    s.thresholdDb = -18.f; s.ratio = 8.f;
    comp.setSettings(s);
    auto buf = sine(2, n, 1000.f, 0.01f, sr);
    const double before = rmsDb(buf, 0, 0, n);
    comp.process(buf, true);
    const double after = rmsDb(buf, 0, 0, n);
    check(std::abs(before - after) < 0.05, "Compressor: sinal abaixo do threshold passa sem alteração");
}

static void testCompressorModelsDiffer()
{
    const double sr = 48000.0;
    // Rajada forte seguida de tom fraco: o tempo de recuperação define o resultado.
    const int burst = (int) (0.5 * sr), tail = (int) (0.4 * sr);
    const int n = burst + tail;

    auto run = [&](Compressor::Model model)
    {
        Compressor c;
        c.prepare(sr);
        Compressor::Settings s;
        s.model = model;
        s.thresholdDb = -18.f; s.ratio = 4.f; s.attackMs = 10.f; s.releaseMs = 120.f; s.kneeDb = 6.f;
        c.setSettings(s);
        auto b = sine(2, n, 1000.f, 0.9f, sr);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = burst; i < n; ++i)
                b.setSample(ch, i, 0.12f * std::sin(2.0 * juce::MathConstants<double>::pi * 1000.0 * i / sr));
        c.process(b, true);
        return rmsDb(b, 0, burst + (int) (0.05 * sr), (int) (0.1 * sr));
    };

    const double fet = run(Compressor::Model::FET);
    const double opt = run(Compressor::Model::Optical);
    const double vca = run(Compressor::Model::VCA);
    std::printf("      recovery level dB  FET=%.2f  VCA=%.2f  Optical=%.2f\n", fet, vca, opt);
    check(opt < fet - 0.5, "Compressor Optical recupera mais devagar que FET (liberação dependente do programa)");
    check(std::abs(fet - vca) > 0.2, "Compressor FET e VCA têm resposta diferente");
}

// ---------------------------------------------------------------- Noise gate
static void testGateSilencesNoiseAndKeepsAttack()
{
    const double sr = 48000.0;
    const int n = (int) (1.0 * sr);
    const int onset = (int) (0.5 * sr);

    NoiseGate gate;
    gate.prepare(sr, 2);
    NoiseGate::Settings s;
    s.thresholdDb = -40.f; s.rangeDb = -60.f; s.attackMs = 1.f; s.releaseMs = 100.f;
    gate.setSettings(s);

    juce::AudioBuffer<float> buf(2, n);
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> dist(-0.001f, 0.001f);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < n; ++i)
            buf.setSample(ch, i, i < onset ? dist(rng) : 0.5f);

    gate.process(buf, true);

    const int latency = gate.getLatencySamples();
    check(latency > 0, "Noise gate: lookahead reportado ao host");
    check(rmsDb(buf, 0, onset - 24000, 20000) < -70.0, "Noise gate: ruído entre frases atenuado abaixo de -70 dB");
    check(std::abs(buf.getSample(0, onset + latency + 20) - 0.5f) < 0.05f,
          "Noise gate: início do sinal não é cortado (lookahead abre o gate antes)");
    check(allFinite(buf), "Noise gate: saída finita");
}

// ---------------------------------------------------------------- De-esser
static void testDeEsserSelective()
{
    const double sr = 48000.0;
    const int n = (int) (1.0 * sr);

    DeEsser d;
    d.prepare(sr, 2);
    DeEsser::Settings s;
    s.frequencyHz = 6500.f; s.thresholdDb = -22.f; s.amount = 1.f; s.rangeDb = 12.f;
    d.setSettings(s);

    auto sibilant = sine(2, n, 8000.f, 0.5f, sr);
    const double inHigh = rmsDb(sibilant, 0, n - 24000, 24000);
    d.process(sibilant, true);
    const double outHigh = rmsDb(sibilant, 0, n - 24000, 24000);
    std::printf("      de-esser reduction at 8 kHz = %.2f dB\n", inHigh - outHigh);
    check(inHigh - outHigh > 3.0, "De-esser: reduz sibilância em 8 kHz");

    DeEsser d2;
    d2.prepare(sr, 2);
    d2.setSettings(s);
    auto lowTone = sine(2, n, 500.f, 0.5f, sr);
    const double inLow = rmsDb(lowTone, 0, n - 24000, 24000);
    d2.process(lowTone, true);
    const double outLow = rmsDb(lowTone, 0, n - 24000, 24000);
    check(std::abs(inLow - outLow) < 0.5, "De-esser: tom grave (500 Hz) não é afetado");
}

// ---------------------------------------------------------------- Saturation
static void testSaturationTypes()
{
    const double sr = 48000.0;
    const int n = 24000;
    const char* names[] = { "Tube", "Tape", "Transistor" };
    for (int t = 0; t < 3; ++t)
    {
        Saturation sat;
        sat.prepare(sr, n, 2);
        Saturation::Settings s;
        s.type = (Saturation::Type) t;
        s.driveDb = 24.f; s.toneDb = 0.f; s.mixPct = 100.f; s.outputDb = -6.f;
        sat.setSettings(s);

        auto buf = sine(2, n, 1000.f, 0.8f, sr);
        sat.process(buf, true);

        float peak = 0.f;
        for (int i = 0; i < n; ++i) peak = std::max(peak, std::abs(buf.getSample(0, i)));
        const bool ok = allFinite(buf) && peak < 1.5f && peak > 0.1f;
        char msg[160];
        std::snprintf(msg, sizeof msg, "Saturation %s: drive alto gera saída finita e limitada (peak=%.3f)", names[t], peak);
        check(ok, msg);
    }
}

static void testSaturationBypassAlignment()
{
    const double sr = 48000.0;
    const int n = 24000;
    Saturation sat;
    sat.prepare(sr, n, 2);
    Saturation::Settings s;
    sat.setSettings(s);

    auto input = sine(2, n, 1000.f, 0.5f, sr);
    auto buf = input;
    sat.process(buf, false);

    const int lat = sat.getLatencySamples();
    check(lat > 0, "Saturation: latência do oversampling reportada");

    double errSum = 0.0, refSum = 0.0;
    for (int i = lat + 100; i < n; ++i)
    {
        const double e = buf.getSample(0, i) - input.getSample(0, i - lat);
        errSum += e * e;
        refSum += (double) input.getSample(0, i - lat) * input.getSample(0, i - lat);
    }
    const double relErrDb = 10.0 * std::log10(errSum / std::max(refSum, 1e-12));
    std::printf("      bypass alignment error = %.1f dB relative to signal\n", relErrDb);
    check(relErrDb < -40.0, "Saturation desligada: sinal sai alinhado e sem coloração (erro < -40 dB)");
}

// ---------------------------------------------------------------- Delay
static void testTempoDelayTiming()
{
    const double sr = 48000.0;
    const int n = 30000;

    TempoDelay d;
    d.prepare(sr, 2);
    TempoDelay::Settings s;
    s.division = TempoDelay::Division::Eighth;
    s.bpm = 120.f;               // 1/8 em 120 BPM = 0,25 s = 12000 amostras
    s.feedbackPct = 0.f;
    s.mixPct = 100.f;
    s.widthPct = 100.f;
    s.mode = TempoDelay::Mode::Stereo;
    s.lowCutHz = 20.f;
    s.highCutHz = 20000.f;
    d.setSettings(s);

    juce::AudioBuffer<float> buf(2, n);
    buf.clear();
    buf.setSample(0, 100, 1.f);
    buf.setSample(1, 100, 1.f);
    d.process(buf, true);

    int peakIndex = 0;
    float peak = 0.f;
    for (int i = 0; i < n; ++i)
        if (std::abs(buf.getSample(0, i)) > peak) { peak = std::abs(buf.getSample(0, i)); peakIndex = i; }

    std::printf("      echo found at sample %d (expected 12100)\n", peakIndex);
    check(std::abs(peakIndex - 12100) <= 3, "Delay: 1/8 em 120 BPM gera eco no tempo exato");
}

static void testTempoDelayChangesWithBpm()
{
    const double sr = 48000.0;
    const int n = 30000;
    TempoDelay d;
    d.prepare(sr, 2);
    TempoDelay::Settings s;
    s.division = TempoDelay::Division::Quarter;
    s.bpm = 60.f;                // 1/4 em 60 BPM = 1 s = 48000 amostras (acima do buffer de teste)
    s.mixPct = 100.f;
    d.setSettings(s);
    juce::AudioBuffer<float> buf(2, n);
    buf.clear();
    buf.setSample(0, 10, 1.f); buf.setSample(1, 10, 1.f);
    d.process(buf, true);
    float maxAbs = 0.f;
    for (int i = 0; i < n; ++i) maxAbs = std::max(maxAbs, std::abs(buf.getSample(0, i)));
    check(maxAbs < 0.5f, "Delay: 1/4 em 60 BPM não produz eco antes de 1 s");
}

// ---------------------------------------------------------------- Reverb
static void testReverbTail()
{
    const double sr = 48000.0;
    const int n = (int) (3.0 * sr);
    StereoReverb r;
    r.prepare(sr, n, 2);
    StereoReverb::Settings s;
    s.mode = StereoReverb::Mode::Plate;
    s.decayPct = 60.f; s.mixPct = 100.f; s.preDelayMs = 0.f;
    r.setSettings(s);

    juce::AudioBuffer<float> buf(2, n);
    buf.clear();
    buf.setSample(0, 0, 1.f); buf.setSample(1, 0, 1.f);
    r.process(buf, true);

    const double early = rmsDb(buf, 0, 0, (int) (0.5 * sr));
    const double late = rmsDb(buf, 0, (int) (2.0 * sr), (int) (0.5 * sr));  // 2.0-2.5 s
    std::printf("      reverb early = %.1f dB, late = %.1f dB\n", early, late);
    check(allFinite(buf), "Reverb: saída finita");
    const double tail1s = rmsDb(buf, 0, (int) (1.0 * sr), (int) (0.5 * sr));
    check(tail1s > -100.0, "Reverb: cauda ainda presente em 1 s (decay 60%)");
    check(late < early, "Reverb: cauda decai ao longo do tempo");
}

// ---------------------------------------------------------------- Stereo width
static void testStereoWidth()
{
    const int n = 10000;   // maior que o tempo de suavização (50 ms em 48 kHz)

    // Sinal mono (L = R): largura 0 % não deve alterar nada.
    StereoWidth w;
    w.prepare(48000.0);
    w.setWidthPercent(0.f);
    juce::AudioBuffer<float> mono(2, n);
    for (int i = 0; i < n; ++i) { const float v = 0.3f * std::sin(0.05f * i); mono.setSample(0, i, v); mono.setSample(1, i, v); }
    const juce::AudioBuffer<float> before = mono;
    w.process(mono, true);
    float maxDiff = 0.f;
    for (int i = 0; i < n; ++i) maxDiff = std::max(maxDiff, std::abs(mono.getSample(0, i) - before.getSample(0, i)));
    check(maxDiff < 1e-4f, "Width: sinal mono (L=R) não sofre alteração de fase ou nível");

    // Sinal puramente lateral com largura 0 % deve virar mono (saídas iguais e próximas de zero).
    StereoWidth w2;
    w2.prepare(48000.0);
    w2.setWidthPercent(0.f);
    juce::AudioBuffer<float> st(2, n);
    for (int i = 0; i < n; ++i) { st.setSample(0, i, 0.5f); st.setSample(1, i, -0.5f); }
    w2.process(st, true);
    check(std::abs(st.getSample(0, n - 1)) < 0.05f && std::abs(st.getSample(1, n - 1)) < 0.05f,
          "Width 0%: sinal totalmente lateral vira mono");
}

// ---------------------------------------------------------------- Mono and sample rates
static void testMonoAndRates()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const int n = (int) sr;
        Compressor c; c.prepare(sr);
        Compressor::Settings cs; cs.model = Compressor::Model::Optical; c.setSettings(cs);
        auto m = sine(1, n, 440.f, 0.9f, sr);
        c.process(m, true);

        NoiseGate g; g.prepare(sr, 1);
        g.setSettings({});
        g.process(m, true);

        check(allFinite(m), sr == 44100.0 ? "Mono e 44.1 kHz: processamento finito"
                         : sr == 48000.0 ? "Mono e 48 kHz: processamento finito"
                         : "Mono e 96 kHz: processamento finito");
    }
}


// ---------------------------------------------------------------- Rap preset chain (repro)
static void testRapPresetChainBlocks()
{
    for (double sr : { 44100.0, 48000.0 })
    for (int blockSize : { 512, 1024 })
    {
        const int total = (int) (2.0 * sr);
        const int maxBlock = blockSize;

        NoiseGate gate; gate.prepare(sr, 2);
        NoiseGate::Settings gs; gs.thresholdDb = -48.f; gs.rangeDb = -30.f; gs.attackMs = 2.f; gs.releaseMs = 80.f;
        gate.setSettings(gs);

        DeEsser de; de.prepare(sr, 2);
        DeEsser::Settings ds; ds.frequencyHz = 6500.f; ds.thresholdDb = -22.f; ds.amount = 0.45f; ds.rangeDb = 6.f;
        de.setSettings(ds);

        Compressor comp; comp.prepare(sr);
        Compressor::Settings cs; cs.model = Compressor::Model::VCA; cs.thresholdDb = -16.f; cs.ratio = 3.5f;
        cs.attackMs = 8.f; cs.releaseMs = 110.f; cs.kneeDb = 6.f; cs.makeupDb = 3.f;
        comp.setSettings(cs);

        Saturation sat; sat.prepare(sr, maxBlock, 2);
        Saturation::Settings ss; ss.type = Saturation::Type::Tube; ss.driveDb = 3.f; ss.mixPct = 25.f;
        sat.setSettings(ss);

        StereoReverb rev; rev.prepare(sr, maxBlock, 2);
        StereoReverb::Settings rs; rs.mode = StereoReverb::Mode::Room; rs.decayPct = 15.f; rs.mixPct = 8.f; rs.preDelayMs = 10.f;
        rev.setSettings(rs);

        juce::AudioBuffer<float> whole = sine(2, total, 220.f, 0.3f, sr);
        bool finite = true;
        float peakOut = 0.f;
        juce::AudioBuffer<float> block(2, blockSize);
        for (int start = 0; start + blockSize <= total; start += blockSize)
        {
            for (int ch = 0; ch < 2; ++ch)
                block.copyFrom(ch, 0, whole, ch, start, blockSize);
            gate.process(block, true);
            de.process(block, true);
            comp.process(block, true);
            sat.process(block, true);
            rev.process(block, true);
            if (! allFinite(block)) finite = false;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < blockSize; ++i)
                    peakOut = std::max(peakOut, std::abs(block.getSample(ch, i)));
        }

        char msg[200];
        std::snprintf(msg, sizeof msg, "Rap chain sr=%.0f block=%d: finito=%s peak=%.4f",
                      sr, blockSize, finite ? "sim" : "NAO", peakOut);
        check(finite && peakOut > 0.01f, msg);
    }
}


// ---------------------------------------------------------------- Reverb with block smaller than prepared size
static void testReverbSmallerBlocks()
{
    const double sr = 48000.0;
    const int total = 48000;
    const int block = 512;

    auto run = [&](int maxBlock)
    {
        StereoReverb r;
        r.prepare(sr, maxBlock, 2);
        StereoReverb::Settings s;
        s.mode = StereoReverb::Mode::Room; s.decayPct = 15.f; s.mixPct = 100.f; s.preDelayMs = 10.f;
        r.setSettings(s);
        auto whole = sine(2, total, 220.f, 0.3f, sr);
        juce::AudioBuffer<float> b(2, block);
        float peak = 0.f;
        for (int start = 0; start + block <= total; start += block)
        {
            for (int ch = 0; ch < 2; ++ch) b.copyFrom(ch, 0, whole, ch, start, block);
            r.process(b, true);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i) peak = std::max(peak, std::abs(b.getSample(ch, i)));
        }
        return peak;
    };

    const float matched = run(block);     // preparado com o mesmo tamanho do bloco
    const float oversized = run(4096);    // preparado maior que o bloco (caso do host)
    std::printf("      reverb peak matched=%.4f  oversized-prep=%.4f\n", matched, oversized);
    check(std::abs(matched - oversized) < 1e-4f,
          "Reverb: resultado independe do tamanho preparado (bloco menor que o preparado)");
}

// ------------------------------------------ Independência do tamanho de bloco
// Mesmo módulo, mesmo sinal, blocos de tamanhos diferentes (menores que o preparado).
// O resultado precisa ser idêntico: se o módulo processar o buffer inteiro, diverge.
template <typename Module, typename Settings>
static juce::AudioBuffer<float> runInChunks(Module& m, const Settings& s, const juce::AudioBuffer<float>& input,
                                            int chunk, bool withSettings)
{
    juce::AudioBuffer<float> out = input;
    (void) withSettings;
    int pos = 0;
    while (pos < out.getNumSamples())
    {
        const int n = std::min(chunk, out.getNumSamples() - pos);
        juce::AudioBuffer<float> part(2, n);
        for (int ch = 0; ch < 2; ++ch) part.copyFrom(ch, 0, out, ch, pos, n);
        m.process(part, true);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom(ch, pos, part, ch, 0, n);
        pos += n;
    }
    (void) s;
    return out;
}

static void testBlockSizeIndependence()
{
    const double sr = 48000.0;
    const int total = 48000;               // 1 s
    const int prepared = 512;              // tamanho máximo preparado
    const auto input = sine(2, total, 330.f, 0.4f, sr);

    // Reverb
    {
        StereoReverb::Settings rs;
        rs.mode = StereoReverb::Mode::Room; rs.decayPct = 40.f; rs.mixPct = 50.f; rs.preDelayMs = 10.f;
        StereoReverb a; a.prepare(sr, prepared, 2); a.setSettings(rs);
        StereoReverb b; b.prepare(sr, prepared, 2); b.setSettings(rs);
        auto outA = runInChunks(a, rs, input, 512, true);
        auto outB = runInChunks(b, rs, input, 137, true);
        float maxDiff = 0.f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < total; ++i)
                maxDiff = std::max(maxDiff, std::abs(outA.getSample(ch, i) - outB.getSample(ch, i)));
        std::printf("      reverb max diff between block sizes = %.6f\n", maxDiff);
        check(maxDiff < 1e-4f && allFinite(outB), "Reverb: resultado independe do tamanho do bloco (137 vs 512)");
    }

    // Delay
    {
        TempoDelay::Settings ds;
        ds.division = TempoDelay::Division::Eighth; ds.bpm = 120.f; ds.feedbackPct = 40.f; ds.mixPct = 30.f;
        TempoDelay a; a.prepare(sr, 2); a.setSettings(ds);
        TempoDelay b; b.prepare(sr, 2); b.setSettings(ds);
        auto outA = runInChunks(a, ds, input, 512, true);
        auto outB = runInChunks(b, ds, input, 137, true);
        float maxDiff = 0.f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < total; ++i)
                maxDiff = std::max(maxDiff, std::abs(outA.getSample(ch, i) - outB.getSample(ch, i)));
        std::printf("      delay max diff between block sizes = %.6f\n", maxDiff);
        check(maxDiff < 1e-4f && allFinite(outB), "Delay: resultado independe do tamanho do bloco (137 vs 512)");
    }
}

// ---------------------------------------------------------------- Microphone model
static double gainAt(const juce::AudioBuffer<float>& in, const juce::AudioBuffer<float>& out, float freq, double sr)
{
    const int n = in.getNumSamples();
    const int start = n / 2;
    const int len = n - start;
    return rmsDb(out, 0, start, len) - rmsDb(in, 0, start, len);
}

static void testMicrophoneModel()
{
    const double sr = 48000.0;
    const int n = (int) (1.0 * sr);
    const int flat = 0, u87 = 2;   // índices dos perfis (Flat e Neumann U 87)

    // 1) Origem Flat -> destino U87: 6 kHz deve subir perto de +2,5 dB (valor do perfil).
    {
        MicrophoneModel m;
        m.prepare(sr, 2);
        MicrophoneModel::Settings s; s.source = flat; s.target = u87; s.intensityPct = 100.f;
        m.setSettings(s);
        auto in = sine(2, n, 6000.f, 0.1f, sr);
        auto out = in;
        m.process(out, true);
        const double g = gainAt(in, out, 6000.f, sr);
        std::printf("      mic Flat->U87 gain at 6 kHz = %.2f dB (profile +2.5)\n", g);
        check(std::abs(g - 2.5) < 0.8, "Microfone: correção de 6 kHz segue o perfil de destino");
    }

    // 2) Intensidade 0 % não altera o sinal.
    {
        MicrophoneModel m;
        m.prepare(sr, 2);
        MicrophoneModel::Settings s; s.source = flat; s.target = u87; s.intensityPct = 0.f;
        m.setSettings(s);
        auto in = sine(2, n, 6000.f, 0.1f, sr);
        auto out = in;
        m.process(out, true);
        const double g = gainAt(in, out, 6000.f, sr);
        check(std::abs(g) < 0.05, "Microfone: intensidade 0 % não altera o sinal");
    }

    // 3) Mesma origem e destino: nenhuma correção.
    {
        MicrophoneModel m;
        m.prepare(sr, 2);
        MicrophoneModel::Settings s; s.source = u87; s.target = u87; s.intensityPct = 100.f;
        m.setSettings(s);
        auto in = sine(2, n, 6000.f, 0.1f, sr);
        auto out = in;
        m.process(out, true);
        const double g = gainAt(in, out, 6000.f, sr);
        check(std::abs(g) < 0.05, "Microfone: origem igual ao destino não altera o sinal");
    }

    // 4) Saída finita com todos os controles no máximo.
    {
        MicrophoneModel m;
        m.prepare(sr, 2);
        MicrophoneModel::Settings s; s.source = 1; s.target = 7; s.intensityPct = 100.f;
        s.proximityDb = 6.f; s.presenceDb = 6.f; s.airDb = 6.f; s.characterPct = 100.f; s.outputDb = 12.f;
        m.setSettings(s);
        auto buf = sine(2, n, 200.f, 0.9f, sr);
        m.process(buf, true);
        check(allFinite(buf), "Microfone: saída finita com todos os controles no máximo");
    }
}

// ---------------------------------------------------------------- Plosive reducer
static void testPlosiveReducer()
{
    const double sr = 48000.0;
    const int n = (int) (1.0 * sr);
    auto low = sine(2, n, 50.f, 0.8f, sr);
    auto high = sine(2, n, 1000.f, 0.2f, sr);

    PlosiveReducer::Settings s; s.thresholdDb = -18.f; s.rangeDb = 10.f;

    juce::AudioBuffer<float> highOnly = high;
    PlosiveReducer prHigh; prHigh.prepare(sr, 2); prHigh.setSettings(s);
    prHigh.process(highOnly, true);
    const double highIn = rmsDb(high, 0, n - 24000, 24000);
    const double highOut = rmsDb(highOnly, 0, n - 24000, 24000);
    std::printf("      plosive: 1 kHz change = %.2f dB\n", highOut - highIn);
    check(std::abs(highOut - highIn) < 0.5, "Plosivas: agudo (1 kHz) não é alterado");

    juce::AudioBuffer<float> lowOnly = low;
    PlosiveReducer prLow; prLow.prepare(sr, 2); prLow.setSettings(s);
    prLow.process(lowOnly, true);
    const double lowIn = rmsDb(low, 0, n - 24000, 24000);
    const double lowOut = rmsDb(lowOnly, 0, n - 24000, 24000);
    std::printf("      plosive: 50 Hz reduction = %.2f dB\n", lowIn - lowOut);
    check(lowIn - lowOut > 3.0, "Plosivas: grave forte (50 Hz) é reduzido");
    check(allFinite(lowOnly) && allFinite(highOnly), "Plosivas: saída finita");
}

// ---------------------------------------------------------------- Mid/Side
static void testMidSide()
{
    const int n = 1000;
    juce::AudioBuffer<float> st(2, n);
    for (int i = 0; i < n; ++i) { st.setSample(0, i, 0.3f * std::sin(0.1f * i)); st.setSample(1, i, -0.1f * std::cos(0.07f * i)); }
    const auto original = st;

    UVE::DSP::encodeMidSide(st);
    UVE::DSP::decodeMidSide(st);
    float maxErr = 0.f;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < n; ++i)
            maxErr = std::max(maxErr, std::abs(st.getSample(ch, i) - original.getSample(ch, i)));
    check(maxErr < 1e-6f, "Mid/Side: codificação e decodificação são exatas (ida e volta)");

    juce::AudioBuffer<float> mono(2, n);
    for (int i = 0; i < n; ++i) { const float v = 0.4f * std::sin(0.05f * i); mono.setSample(0, i, v); mono.setSample(1, i, v); }
    UVE::DSP::encodeMidSide(mono);
    float maxSide = 0.f;
    for (int i = 0; i < n; ++i) maxSide = std::max(maxSide, std::abs(mono.getSample(1, i)));
    check(maxSide < 1e-6f, "Mid/Side: sinal mono gera lado zero");
}

int main()
{
    testCompressorSteadyState();
    testCompressorBelowThreshold();
    testCompressorModelsDiffer();
    testGateSilencesNoiseAndKeepsAttack();
    testDeEsserSelective();
    testSaturationTypes();
    testSaturationBypassAlignment();
    testTempoDelayTiming();
    testTempoDelayChangesWithBpm();
    testReverbTail();
    testStereoWidth();
    testMonoAndRates();
    testRapPresetChainBlocks();
    testBlockSizeIndependence();
    testMicrophoneModel();
    testPlosiveReducer();
    testMidSide();
    testReverbSmallerBlocks();

    std::printf("\n%d passed, %d failed\n", passes, failures);
    return failures == 0 ? 0 : 1;
}
