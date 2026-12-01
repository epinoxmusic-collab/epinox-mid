# Changelog

## 0.2.0 — 2026-12-01
Fase 3: Lead e Arpeggiator.
- `Harmony.h`: progressão por compasso compartilhada (Lead e Arp leem a mesma harmonia).
- `Lead.h`: motivo de 1 compasso desenvolvido em frases de 4 (repete, acompanha o acorde, inverte, contorno invertido); tempos fortes puxados para tons do acorde; monofônico.
- `Arp.h`: arpejo do acorde do compasso (4 vozes, 1 a 3 oitavas), direções Up/Down/UpDown/Random, semicolcheias ou colcheias conforme a densidade.
- `Composition.h`: `generateComposition()` monta Bass (canal 1), Sub (2), Lead (3) e Arp (4).
- `GenParams.h`: parâmetros compartilhados; `epinox_gen` ganhou `--arp-dir`, `--arp-octaves`, `--lead`, `--arp`.
- Plugin: liga/desliga Lead e Arp, direção e oitavas do Arp, piano roll com 4 cores. Compila; não testado no Ableton.
- Testes: ~183 mil verificações no core (inclui propriedades musicais: notas na escala, tons do acorde, monofonia, determinismo).

## 0.1.0 — 2026-11-30
Reconstrução do projeto (o código-fonte anterior não estava acessível; só havia o handoff e os binários do probe).
- MIDI Core, Music Theory (escalas extensíveis, PitchClassSet, Motif), Rhythm Engine, export SMF.
- Bass e Sub Bass determinísticos (seed), com testes.
- Plugin VST3 instrumento (MIDI in/out), UI verde neon com piano roll, export e drag de `.mid`.
- CI (Windows MSVC + Linux GCC) e instalador Inno Setup com `[InstallDelete]`.
- O `Motif.h` já inclui `<stdexcept>` (pendência do handoff).
