# EPINOX MIDI

Sistema inteligente de composição MIDI para Techno, Melodic Techno e Progressive Techno.
Plugin VST3 (JUCE, C++20) para Ableton Live 12, com um core de teoria musical independente de JUCE.

**EPINOX MUSIC TECHNOLOGY** — Technology with purpose. Music without limits.

## Estado (v0.3.0)
| Fase | Módulo | Estado |
|---|---|---|
| 1 | MIDI Core (notas, pistas, export SMF) | feito, testado |
| 1 | Music Theory (escalas extensíveis, PitchClassSet, Motif) | feito, testado |
| 1 | Rhythm Engine (euclidiano, swing, humanize) | feito, testado |
| 2 | Bass Generator, Sub Bass Generator | feito (core), testado |
| 2–3 | Plugin VST3 instrumento com saída MIDI, piano roll 4 pistas, export/drag `.mid` | compila e o CI passa; **não testado no Ableton** |
| 3 | Lead Generator, Arp Generator (+ progressão harmônica compartilhada) | feito (core), testado |
| 3+ | Vertentes (9), Randomize por vertente, lead sequenciado, BREATH | feito (core), testado |
| 4–7 | Chords, Pads, Full Composition, inteligência, distribuição | pendente |

## Estrutura
- `include/epinox/` — core (só headers, C++ padrão): `Midi.h`, `MidiFile.h`, `Rng.h`, `PitchClassSet.h`, `Scale.h`, `Motif.h`, `Rhythm.h`, `GenParams.h`, `Harmony.h`, `Genre.h`, `Randomize.h`, `Generators.h` (Bass/Sub), `Lead.h`, `Arp.h`, `Composition.h`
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
O VST3 sai em `build-plugin/plugin/EpinoxMidi_artefacts/Release/VST3/`. O CI (GitHub Actions) gera também o `EpinoxMidi-Setup.exe`.

## CLI
```
epinox_gen --key F --scale "Minor" --bpm 132 --bars 8 --density 0.6 --variation 0.4 --arp-dir updown --seed 7 --out demo.mid
epinox_gen --genre Trance --random 1 --bars 8 --seed 5 --out trance.mid
```

## Plugin no Ableton
Instrumento VST3 (o Ableton não abre VST3 declarado como "MIDI effect"). Coloque numa faixa MIDI e, em outra faixa MIDI,
escolha "MIDI From" = EPINOX MIDI (canal 1 = Bass, 2 = Sub, 3 = Lead, 4 = Arp). Ou arraste o botão "DRAG MIDI" para uma faixa.

## Interface
O alvo visual está em `docs/ui-mockup.png`. A v0.3 implementa o painel Bass/Sub/Lead/Arp com vertentes, randomize e piano roll; o restante do mockup entra junto com os módulos das fases 4 a 6.
