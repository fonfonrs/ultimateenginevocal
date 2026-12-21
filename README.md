# Ultimate Vocal Engine — Versão 0.2

Plugin VST3 de mixagem vocal. Esta versão tem processamento DSP real em todos os módulos listados abaixo.

## O que está implementado e foi testado

Compilação verificada: o alvo VST3 (`Ultimate Vocal Engine.so` no Linux) compila sem erros e sem avisos do código do projeto. Os testes numéricos (`tests/DSPTests.cpp`) rodam e passam: **26 de 26**. Os resultados estão em `tests/RESULTADOS_TESTES.txt`.

| Módulo | Implementação | Testado |
|---|---|---|
| EQ paramétrico 8 bandas | Bell, Low/High Shelf, High/Low Pass, Notch (biquads do JUCE). Curva de resposta em tempo real calculada com os mesmos coeficientes do DSP. Analisador de espectro (FFT 2048, janela Hann). | Compila; a curva e o espectro não foram vistos na tela |
| Noise gate / expander | Gate ou expander com lookahead de 5 ms (não corta o início das palavras). Threshold, range, attack, release e ratio. | Sim: ruído atenuado abaixo de -70 dB; início do sinal preservado |
| De-esser | Split-band: passa-banda de 2–12 kHz no detector e na atuação. Frequência, threshold, amount e range. | Sim: 8 kHz reduzido em 4 dB; 500 Hz sem alteração |
| Compressor | Três modelos com comportamentos distintos. FET: pico e ataque rápido. VCA: RMS (~10 ms), tempos fiéis. Optical: pico, ataque mais lento e liberação dependente do programa. Joelho e makeup. Medidor de gain reduction. | Sim: redução de 10,6 dB confere com a razão 4:1; Optical recupera mais devagar que FET |
| Saturação / exciter | Tube, Tape, Transistor. Oversampling 2x (half-band do JUCE). Drive, tone, mix, output. Alinhamento de latência. | Sim: saídas finitas e limitadas; bypass alinhado |
| Delay sincronizado | Divisões 1/4, 1/8, 1/8 pontuada, 1/16 sincronizadas ao BPM do host. Feedback filtrado (low/high cut). Modo ping-pong. Largura. | Sim: eco de 1/8 em 120 BPM aparece na amostra 12100 (exata) |
| Reverb | Room, Plate, Hall, Chamber (juce::dsp::Reverb). Pré-delay, decay, size, damping, width, mix, low/high cut. | Sim: cauda presente e decaindo |
| Largura estéreo | Mid/side, 0–200 %. Sinal mono (L=R) não sofre alteração. | Sim |
| Presets | 12 presets de fábrica (Rap, Trap, Melodic Rap, Drill, Aggressive, Clean, Presence, Warm, Airy, Background, Adlibs, Vocal Bus). Cada um configura parâmetros reais. | Sim: todos os 56 IDs usados existem |
| Parâmetros e automação | Todos os parâmetros com IDs fixos, registrados no AudioProcessorValueTreeState, automatizáveis. Estado salvo no projeto. | Registro verificado; automação no FL Studio não |
| Latência | Gate lookahead + oversampling reportados ao host. Sinal seco alinhado no mix global. | Sim (saturação e gate) |

## Atualização: módulos adicionados depois

- **Microfone (aproximação tonal):** origem e destino entre 8 perfis, intensidade, proximidade, presença, ar, caráter e saída. **Os perfis são aproximações ilustrativas (marcados com *), não medições.** Substitua por medições reais quando tiver dados.
- **Redução de plosivas:** atenua só o grave abaixo de 120 Hz, quando ele ultrapassa o threshold.
- **EQ Mid/Side:** botão MID / SIDE na aba EQ. Todo o EQ passa a atuar em M e S.
- **Salvar e carregar presets:** botões SAVE e LOAD salvam o estado completo em `%APPDATA%\UltimateVocalEngine\Presets`. O nome é automático (data e hora).
- Testes: 42 de 42 passam.

## Limitações conhecidas (não implementadas nesta versão)

- **Noise reduction espectral:** não implementado. Breath control é coberto pelo modo Expander do gate, com range limitado.
- **Tune (correção de afinação):** removido do escopo a seu pedido. Não implementado.
- **Reverb e delay:** mantidos como estão. Você usa Valhalla e Waves para isso.
- **Reverb:** baseado no algoritmo Freeverb do JUCE (domínio público). Não é um algoritmo comercial. O tempo de decaimento depende da escala do parâmetro Decay, e a faixa é mais curta nos valores baixos.
- **Edição de bandas por arrasto na curva:** não implementada. As bandas são ajustadas pelos knobs.
- **Alocação na thread de áudio:** ao mudar um tipo ou frequência de banda do EQ, os coeficientes são recriados, o que aloca memória. Não ocorre em regime, só quando você mexe nos parâmetros.
- **Sample rates e buffers:** testados em 44,1, 48 e 96 kHz no processamento mono. O processamento estéreo com buffers grandes não foi medido em CPU.
- **Interface:** compila, mas não foi visualmente inspecionada. O layout pode precisar de ajustes de tamanho e de legibilidade.
- **Windows e FL Studio:** a compilação foi feita no Linux. O alvo Windows e o carregamento no FL Studio ainda precisam ser testados no seu computador.

## Como compilar (Windows)

```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Para compilar só os testes DSP (rápido, sem interface):

```bash
cmake --build build --config Release --target UVETests
build\UVETests_artefacts\Release\UVETests.exe
```

O CMake baixa o JUCE sozinho. Se a tag `8.0.6` não existir mais, troque o `GIT_TAG` no `CMakeLists.txt`.

## Instalar no FL Studio

Copie `Ultimate Vocal Engine.vst3` (gerado em `build\UltimateVocalEngine_artefacts\Release\VST3\`) para `C:\Program Files\Common Files\VST3\`. No FL Studio, atualize o Plugin Database.

## O que testar primeiro no FL Studio

1. O plugin carrega sem travar o programa.
2. Cada módulo liga e desliga pelo botão ON, e o som muda.
3. Os presets aplicam valores e você ouve a diferença.
4. Salvar o projeto, fechar e reabrir mantém os ajustes.
5. Automatizar um knob (por exemplo, o Mix) move o som.
6. Usar o Delay com o BPM do projeto: 1/8 deve bater no tempo.
7. Relatar qualquer clique, pop ou travamento, com o passo exato.

## Build na nuvem (sem instalar nada no seu computador)

O arquivo `.github/workflows/windows-build.yml` compila o projeto no GitHub Actions (Windows, x64, Visual Studio 2022), roda os testes DSP e gera o VST3 pronto para instalar.

1. Crie um repositório no GitHub (pode ser privado) e envie a pasta `UltimateVocalEngine` para ele.
2. Abra a aba **Actions** do repositório e aguarde o workflow "Build Windows VST3" terminar (sai verde se compilar e os testes passarem).
3. Na execução concluída, baixe o artefato **UltimateVocalEngine-VST3-Windows-x64**. Ele contém:
   - `UltimateVocalEngine-VST3-Windows-x64.zip`: extraia e copie a pasta `Ultimate Vocal Engine.vst3` para `C:\Program Files\Common Files\VST3\`.
   - `tests_output.txt`: resultado dos testes DSP.
4. No FL Studio, atualize o Plugin Database.

Para gerar um download permanente, crie uma tag `v0.2.0` no repositório: o workflow publica o ZIP na página de releases.

## Build automático na nuvem (sem instalar nada no seu computador)

O projeto inclui o workflow `.github/workflows/build-windows.yml`. Ele roda no GitHub, em uma máquina Windows x64 com Visual Studio 2022, e faz três coisas: compila o VST3, roda os testes DSP e publica o `.vst3` para download.

Passo a passo:

1. Crie uma conta no GitHub (gratuita) e um repositório novo, privado ou público.
2. Envie o conteúdo da pasta `UltimateVocalEngine` para o repositório, incluindo a pasta `.github`. Pode ser pela interface web (arrastar os arquivos) ou pelo GitHub Desktop.
3. Abra a aba **Actions** do repositório. O workflow roda sozinho a cada `push`. Se não rodar, clique em "Build VST3 (Windows x64)" e depois em **Run workflow**.
4. Espere terminar (costuma levar de 10 a 25 minutos na primeira vez, porque o JUCE é baixado e compilado).
5. Se o workflow ficar verde, abra a execução, role até **Artifacts** e baixe `UltimateVocalEngine-VST3-Windows`. Também há `resultados-dos-testes` com o relatório dos testes.
6. Extraia o ZIP. Dentro há a pasta `Ultimate Vocal Engine.vst3`. Copie essa pasta inteira para `C:\Program Files\Common Files\VST3\`.
7. No FL Studio, atualize o Plugin Database e procure o plugin.

Se o workflow ficar vermelho, abra o passo que falhou e copie a mensagem de erro para me enviar.

Limitações desse processo: o Windows SmartScreen pode avisar que o arquivo não é assinado. O plugin não tem assinatura digital, então o aviso é esperado. Se o repositório for privado, os minutos gratuitos do GitHub Actions são limitados por mês.
