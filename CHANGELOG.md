# Changelog

## 0.4.0 — 2026-12-02
Fase 4: Chords e Pads.
- `Chords.h`: **Chord Generator** com condução de vozes (a cada compasso escolhe a inversão e a oitava que menos movem as notas em relação ao acorde anterior) e ritmo por vertente: `Offbeat` (stabs nos contratempos), `Stabs` (euclidiano sincopado) ou `Sustained` (dois acordes longos por compasso). O padrão é fixo em todos os compassos, sem pausas sorteadas.
- **Pad Generator**: um acorde aberto por compasso (a segunda voz sobe uma oitava), sustentado o compasso inteiro, sem pausas entre acordes.
- **Tensão e resolução** (`TENSION`): o início de cada frase de 4 compassos é uma tríade (repouso) e a tensão cresce (sétima, nona) até o último compasso, que leva ao repouso da frase seguinte.
- Chords e Pads leem a mesma progressão que Lead e Arp. Canais MIDI: Chords = 5, Pads = 6.
- Plugin: liga/desliga Chords e Pads, slider `TENSION`, piano roll com 6 cores. CLI: `--chords`, `--pads`, `--tension`.
- Testes: ~464 mil verificações. Quebrei de propósito a condução de vozes e a regra de resolução e os testes falharam (19 e 216 falhas), então cobrem esses comportamentos.
- Não testado no Ableton: o plugin compila e o CI passa.

## 0.3.0 — 2026-12-01
Vertentes, Randomize completo e fim das pausas indesejadas.
- **Sem respiros por padrão:** o Arp fazia pausas sorteadas pela `variation` e o Lead tinha lacunas do ritmo euclidiano, o que quebrava linhas sequenciadas. Agora só existe pausa se o usuário aumentar `BREATH` (padrão 0), e nunca no primeiro passo do compasso.
- **Lead sequenciado** (`SEQUENCED LEAD`): toca todos os passos da grade (semicolcheias ou colcheias, conforme a densidade), sem nenhuma pausa. Padrão ligado em Techno, Minimal e Trance; desligado nas demais vertentes (lead por frases).
- **Vertentes** (`Genre.h`): Techno, Melodic Techno, Progressive House, House, Deep House, Tribal, Afro House, Minimal e Trance. Cada uma muda de fato a geração (estilo rítmico do baixo: offbeat, rolling, sincopado ou esparso; taxa do arpejo; densidade do lead; progressões harmônicas) e traz faixas de BPM, densidade, variação, swing e escalas. São aproximações estilizadas, ajustáveis na tabela de `Genre.h`.
- **Plugin:** seletor de vertente (aplica o preset ao escolher), `RANDOMIZE` (sorteia tonalidade, escala, densidade, variação, swing, direção do arp e seed dentro da vertente), `NEW SEED` (só a seed), `BREATH` e `SEQUENCED LEAD`.
- **CLI:** `--genre`, `--breath`, `--lead-seq`, `--random`.
- Testes: ~283 mil verificações (inclui: sem pausas sem breath, grade contínua do lead e do arp, estilos de baixo, randomize dentro do perfil).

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
