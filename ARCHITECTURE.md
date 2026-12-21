# Ultimate Vocal Engine — Arquitetura Técnica

Plugin VST3 de mixagem vocal, escopo exclusivo de mixagem (sem pitch correction).

## 1. Licenças e dependências

| Item | Condição verificada | Decisão |
|---|---|---|
| JUCE (framework) | Tier **Starter**: gratuito para receita/financiamento anual até US$ 20.000. **Indie**: até US$ 300.000 (pago). **Pro**: sem limite (pago). Os módulos JUCE são dual-licensed (GPLv3/AGPL ou licença comercial): para distribuir um plugin proprietário de código fechado é preciso ter licença JUCE válida, inclusive a Starter. | Começar com Starter. Migrar para Indie ao passar do limite (a troca é simples, sem recriar o produto). |
| VST3 SDK (Steinberg) | Distribuir um VST3 proprietário em binário exige enviar o acordo de licença VST3 à Steinberg. Não há cobrança para plugins comuns, mas o processo é obrigatório. | Preencher o acordo antes do lançamento. |
| JUCE DSP module | Parte do próprio JUCE (mesma licença). | Usar para filtros biquad, convolução, FFT e utilitários de ganho. |
| Freeverb | Domínio público. | Base inicial do reverb (com melhorias próprias depois). |
| Algoritmos próprios (compressores, saturação, de-esser, microfones) | Código original. | Desenvolvimento próprio, sem bibliotecas com GPL. |
| FFTW | GPL: evitar. | Usar a FFT do JUCE. |
| Medições de microfones | Sem dados confiáveis, não inventar. | Perfis paramétricos marcados como aproximação tonal. |

**Atenção:** não vincular nenhuma biblioteca GPL ao código do plugin. Antes de vender, verificar a licença vigente no site oficial do JUCE e o acordo da Steinberg, porque as condições podem mudar.

**Versão do JUCE:** não consegui confirmar nesta sessão o lançamento oficial do JUCE 9 nem as condições dele. O projeto foi preparado para a linha 8.x. Ao confirmar a versão 9 no site oficial, a troca exige ajuste mínimo no `CMakeLists.txt`.

## 2. Estrutura de pastas

```
UltimateVocalEngine/
├── CMakeLists.txt
├── ARCHITECTURE.md
└── Source/
    ├── PluginProcessor.h/.cpp     Host do plugin: cadeia de processamento, bypass, medidores
    ├── PluginEditor.h/.cpp        Interface gráfica (redimensionável)
    ├── Parameters/
    │   ├── ParameterIDs.h         IDs únicos e imutáveis (são salvos nos projetos do DAW)
    │   └── ParameterLayout.cpp    Definição de faixas, valores padrão e unidades
    ├── DSP/
    │   ├── ModuleBase.h           Interface comum de todos os processadores
    │   ├── InputOutputStage.h     Input/Output gain e medidores
    │   └── ParametricEQ.h/.cpp    Equalizador paramétrico de 8 bandas (primeira entrega)
    ├── UI/
    │   ├── UVELookAndFeel.h       Identidade visual: knobs, cores, tipografia
    │   └── ModulePanel.h          Painel reutilizável de cada módulo
    └── Presets/                   (próxima etapa) gerenciamento e presets em JSON
```

## 3. Separação de responsabilidades

- **DSP:** nenhum código de interface. Cada processador recebe `prepare()`, `process()` e `reset()`, e lê os parâmetros através de valores atômicos (sem alocação e sem bloqueio na thread de áudio).
- **Parâmetros:** um único `AudioProcessorValueTreeState` define todos os IDs. A UI e o DSP usam os mesmos IDs, e a automação do DAW funciona diretamente.
- **Interface:** lê e escreve apenas via `SliderAttachment`/`ComboBoxAttachment`. Nenhum processador conhece a UI.
- **Presets:** serializam o estado do `ValueTree` (JSON) e aplicam valores pelos mesmos IDs.
- **Host:** o `PluginProcessor` monta a cadeia na ordem definida e cuida de bypass, medição e latência.

## 4. Cadeia de processamento

```
Input Gain → [Noise Control] → [Microfone] → [De-esser] → [EQ] → [Compressor] → [Saturação/Exciter]
          → [Delay] → [Reverb] → [Width] → Output Gain
                                  + Mix global (dry/wet)
```

A ordem é configurável em versões futuras. Cada módulo tem bypass individual.

## 5. Parâmetros (primeira entrega)

Definidos em `ParameterIDs.h`. Regras:
- IDs nunca mudam depois de publicados (quebrariam projetos salvos).
- Novos parâmetros ganham IDs novos; nunca reutilizar um ID com outro significado.
- Versionamento do parâmetro (`ParameterID` com versão) desde o início.

## 6. Roadmap de entrega

| Etapa | Conteúdo | Status nesta entrega |
|---|---|---|
| 1 | Estrutura JUCE + VST3 + CMake | Entregue (sem compilação verificada) |
| 2 | Interface premium redimensionável | Base entregue (tema e knobs) |
| 3 | Parâmetros e automação | Entregue |
| 4 | EQ paramétrico 8 bandas | Entregue (DSP real com biquads do JUCE) |
| 5 | Compressor FET / VCA / Optical | Próxima |
| 6 | De-esser | Próxima |
| 7 | Saturação e Exciter | Pendente |
| 8 | Reverb e Delay | Pendente |
| 9 | Microphone Modeling (paramétrico) | Pendente |
| 10 | Noise Reduction e demais | Pendente |
| 11 | Sistema de presets por gênero | Pendente |
| 12 | Testes de áudio, compatibilidade com FL Studio, build final | Pendente |

## 7. Critérios de qualidade (para cada módulo)

- Sem alocação, lock ou I/O na thread de áudio.
- Sem cliques ao mudar parâmetros (suavização com `SmoothedValue`).
- Testado com sample rates 44.1, 48, 96 kHz e buffers de 32 a 2048 amostras.
- Estéreo e mono.
- Sem artefatos ao ligar e desligar bypass.

## 8. Limitações conhecidas desta entrega

- Código **não compilado nem testado em áudio** neste ambiente. O primeiro passo no seu computador é compilar e validar.
- Não há medição real de microfones: os perfis serão aproximações tonais.
- Mid/Side e EQ por canal ainda não estão implementados no EQ desta versão.
