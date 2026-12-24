# EPINOX MIDI

Sistema inteligente de composição MIDI para Techno, Melodic Techno e Progressive Techno.
Plugin VST3 (JUCE, C++20) para Ableton Live 10.1 ou mais novo (10.1, 11 e 12), com um core de teoria musical independente de JUCE.

**EPINOX MUSIC TECHNOLOGY** — Technology with purpose. Music without limits.

## Estado (v1.1.0)
| Fase | Módulo | Estado |
|---|---|---|
| 1 | MIDI Core (notas, pistas, export SMF) | feito, testado |
| 1 | Music Theory (escalas extensíveis, PitchClassSet, Motif) | feito, testado |
| 1 | Rhythm Engine (euclidiano, swing, humanize) | feito, testado |
| 2 | Bass Generator, Sub Bass Generator | feito (core), testado |
| 2–3 | Plugin VST3 instrumento com saída MIDI, piano roll 4 pistas, export/drag `.mid` | compila e o CI passa; **não testado no Ableton** |
| 3 | Lead Generator, Arp Generator (+ progressão harmônica compartilhada) | feito (core), testado |
| 3+ | Vertentes (9), Randomize por vertente, lead sequenciado, BREATH | feito (core), testado |
| 4 | Chord Generator, Pad Generator (condução de vozes, tensão/resolução) | feito (core), testado |
| 5 | Full Composition Engine: baixo/sub seguem a harmonia, arranjo por seções (Intro, Build, Drop, Breakdown, Outro), até 64 compassos | feito (core), testado |
| 6 | Groove e Humanize (só velocity e microtiming) | feito (core), testado |
| 6 | Mood e Complexity (ajustam tensão e variação; Mood também orienta o Randomize) | feito (core), testado |
| 6 | Smart Variation (mesmos acordes, padrões novos) e Pattern Evolution (dinâmica por frase, viradas de oitava) | feito (core), testado |
| 7 | Percussão (kick, clap, hats, congas por vertente; canal 10) | feito (core), testado |
| 7 | 101 presets de fábrica com nome (lotes de 11, 30, 30 e 30) (seletor `PRESET`, `--preset N`) | feito (core), testado |
| 7 | Teste de estresse (2.500 combinações), agendamento do loop testado, roteiro de teste no Ableton (`docs/TESTE-ABLETON.md`) | feito (core), testado |
| 7 | Validação final no Ableton | pendente (depende do usuário) |

## Estrutura
- `include/epinox/` — core (só headers, C++ padrão): `Midi.h`, `MidiFile.h`, `Rng.h`, `PitchClassSet.h`, `Scale.h`, `Motif.h`, `Rhythm.h`, `GenParams.h`, `Harmony.h`, `Genre.h`, `Randomize.h`, `Generators.h` (Bass/Sub), `Lead.h`, `Arp.h`, `Chords.h` (Chords/Pads), `Arrangement.h` (seções), `Humanize.h` (groove/humanize), `Evolution.h` (evolução por frase), `Playback.h` (agendamento do loop), `Drums.h` (percussão), `Presets.h` (presets de fábrica), `Composition.h`
- `tests/TestMain.cpp` — testes do core (`epinox_tests`)
- `tools/epinox_gen.cpp` — CLI que gera um `.mid` (Bass + Sub) sem DAW
- `plugin/` — plugin VST3 (JUCE)
- `EpinoxMidi.iss` — instalador Inno Setup
- `docs/` — auditoria e handoff original

## Compilar (Windows, PowerShell)
Requisitos: Visual Studio com "Desenvolvimento para desktop com C++", CMake 3.22+, Git, Inno Setup 6.
```
git clone --depth 1 https://github.com/juce-framework/JUCE external/JUCE
cmake -S . -B build-core
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
cmake -S . -B build-plugin -DEPINOX_BUILD_PLUGIN=ON
cmake --build build-plugin --config Release --target EpinoxMidi_VST3
```
O VST3 sai em `build-plugin/plugin/EpinoxMidi_artefacts/Release/VST3/`. O CI (GitHub Actions) gera também o `EPINOX-MIDI-v<versão>-Windows-Setup.exe`.

## CLI
```
epinox_gen --key F --scale "Minor" --bpm 132 --bars 8 --density 0.6 --variation 0.4 --arp-dir updown --seed 7 --out demo.mid
epinox_gen --genre Trance --random 1 --bars 8 --seed 5 --out trance.mid
```

## Plugin no Ableton
Instrumento VST3 (o Ableton não abre VST3 declarado como "MIDI effect"). Coloque numa faixa MIDI e, em outra faixa MIDI,
escolha "MIDI From" = EPINOX MIDI (canal 1 = Bass, 2 = Sub, 3 = Lead, 4 = Arp, 5 = Chords, 6 = Pads). Ou arraste o botão "DRAG MIDI" para uma faixa.

## Interface
O alvo visual está em `docs/ui-mockup.png`. A v1.0.0 fecha o roteiro: validação automática do plugin no CI (Windows e Mac) e dicas nos controles. A v0.18.0 acrescentou zoom da interface (50% a 125%), "Salvar como..." e geração em lote (`include/epinox/Batch.h`). A v0.17.0 entregou a interface completa do mockup (arte do cabeçalho, barra superior, menu, piano roll com teclado e régua, camadas com nível/pan, efeitos globais, rodapé). A v0.9 (interface da v0.8) reorganizou a interface no layout do mockup (barra superior, menu lateral, abas de seção, painel de camadas) e implementa o painel Bass/Sub/Lead/Arp/Chords/Pads com vertentes, randomize e piano roll; o restante do mockup entra junto com a fase 7.

## Instalação (Windows e Mac)
O plugin é sempre entregue para os dois sistemas. O CI (`.github/workflows/build.yml`) gera:
- **Windows:** `EPINOX-MIDI-v<versão>-Windows-Setup.exe` (artefato `EPINOX-MIDI-v<versão>-Windows`), instala em `C:\Program Files\Common Files\VST3`.
- **Mac:** `EPINOX-MIDI-v<versão>-Mac.pkg` (artefato `EPINOX-MIDI-v<versão>-Mac`), binário universal Apple Silicon + Intel, macOS 10.13 ou mais novo (Apple Silicon: macOS 11+), instala em `/Library/Audio/Plug-Ins/VST3`. Também há `EPINOX-MIDI-v<versão>-Mac-VST3.zip` com o bundle, para instalação manual.
- O pacote do Mac é assinado só "ad hoc" (sem Apple Developer ID e sem notarização). Se o macOS bloquear o instalador, clique com o botão direito no `.pkg` e escolha *Abrir*, ou vá em Ajustes do Sistema > Privacidade e Segurança > *Abrir mesmo assim*. Notarizar exige uma conta Apple Developer paga.
