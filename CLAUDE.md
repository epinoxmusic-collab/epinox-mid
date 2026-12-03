# EPINOX MIDI — instruções do repositório
- Core em `include/epinox/` é C++20 padrão, header-only, sem JUCE. Mantenha assim; JUCE só em `plugin/`.
- Namespaces: `epinox::midi`, `epinox::theory`, `epinox::rhythm`, `epinox::gen`.
- Geradores devem ser deterministas (mesma seed => mesma saída) e ter testes em `tests/TestMain.cpp`.
- Antes de commitar: `cmake -S . -B build-core && cmake --build build-core && ctest --test-dir build-core`.
- O plugin deve continuar sendo instrumento VST3 (`IS_SYNTH TRUE`); efeito MIDI não abre no Ableton Live 12.
- Nenhum gerador pode inserir pausas ("respiros") por conta própria: pausa só com `breath > 0`. Linhas sequenciadas precisam ficar contínuas.
- Registre mudanças em `CHANGELOG.md`. Não marque como concluído o que não foi testado.
- JUCE vem de `external/JUCE` (clonado pelo CI, fora do git).
- Alvo visual da interface: `docs/ui-mockup.png` (menu lateral com os módulos, Full Composition Engine, controles Key/Scale/BPM/Genre/Mood/Complexity/Groove/Density/Variation/Length, piano roll multipista, transporte, Export/Import MIDI). A UI atual (v0.5) cobre Bass, Sub, Lead, Arp, Chords e Pads; evoluir em direção ao mockup conforme os módulos forem entregues.
