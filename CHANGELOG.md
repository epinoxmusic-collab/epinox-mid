# Changelog

## 0.1.0 — 2026-11-30
Reconstrução do projeto (o código-fonte anterior não estava acessível; só havia o handoff e os binários do probe).
- MIDI Core, Music Theory (escalas extensíveis, PitchClassSet, Motif), Rhythm Engine, export SMF.
- Bass e Sub Bass determinísticos (seed), com testes.
- Plugin VST3 instrumento (MIDI in/out), UI verde neon com piano roll, export e drag de `.mid`.
- CI (Windows MSVC + Linux GCC) e instalador Inno Setup com `[InstallDelete]`.
- O `Motif.h` já inclui `<stdexcept>` (pendência do handoff).
