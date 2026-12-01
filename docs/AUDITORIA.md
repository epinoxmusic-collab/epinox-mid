# Auditoria (2026-11-30)
- O repo estava vazio; o código anterior (`Rhythm.h`, `PitchClassSet.h`, `Probe.cpp`, `TestMain.cpp`, CMakeLists) não estava acessível.
- Restavam: handoff (build.yml, .iss, HANDOFF.md) e binários do probe (JUCE 9.0.6, MSVC 14.52).
- Do probe: EpinoxProbeInst (instrumento) abre no Ableton 12; EpinoxProbeMidiFx (efeito MIDI) não abre.
- Decisão: reconstruir o core com os mesmos nomes/namespaces do handoff (`epinox::theory`, `Motif.h`, `Rhythm.h`, `PitchClassSet.h`)
  e fazer o plugin real como instrumento VST3.
- Pendentes de teste no Ableton: (1) saída MIDI via "MIDI From"; (2) arrastar o `.mid` para criar clip.
