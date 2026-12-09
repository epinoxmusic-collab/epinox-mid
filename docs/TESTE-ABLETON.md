# Roteiro de teste no Ableton Live 12 (versão final)

**Windows:** instale o `EpinoxMidi-Setup.exe` do artefato `epinox-midi-vst3` do último CI verde (o instalador copia
`EpinoxMidi.vst3` para `C:\Program Files\Common Files\VST3`).
**Mac:** instale o `EpinoxMidi-Mac.pkg` do artefato `epinox-midi-mac` (copia o VST3 para `/Library/Audio/Plug-Ins/VST3`). O pacote não é
notarizado: se o macOS bloquear, botão direito no `.pkg` > *Abrir*, ou Ajustes do Sistema > Privacidade e Segurança > *Abrir mesmo assim*.
Em *Settings > Plug-ins* (Mac: *Preferences > Plug-ins*), ative os VST3 de sistema e clique em **Rescan**.
Use um projeto **novo** (um projeto antigo pode restaurar o estado salvo de uma versão velha).

## 1. Carregar e interface
1. Crie uma faixa MIDI, coloque o `EPINOX MIDI` como instrumento. A janela deve abrir inteira (1100×740), sem cortes.
2. Confira: cabeçalho neon, barra superior (preset com setas, KEY, SCALE, GENERATE, LENGTH, INTENSITY), menu lateral à esquerda, abas de seção, piano roll, painel LAYERS à direita, faixa de controles, rodapé.
3. Em um projeto novo, `CHORDS`, `PADS`, `LEAD` e `ARP` devem estar ligados, e o piano roll deve ter 6 cores.
4. Clique em cada botão do menu lateral (COMPOSER, HARMONY, RHYTHM, ARP, STRUCTURE): os controles da faixa inferior devem trocar.

## 2. Gerar e tocar (teste 1 pendente: MIDI From por canal)
1. Toque o transporte. O plugin emite MIDI sincronizado ao playhead, em loop pelo número de compassos.
2. Crie 6 faixas de instrumento e, em cada uma, escolha em *MIDI From*: a faixa do EPINOX MIDI e o canal: 1 Bass, 2 Sub, 3 Lead, 4 Arp, 5 Chords, 6 Pads (e 10 para a Percussão, se ligar `Drums` no painel LAYERS; use um Drum Rack). Cada faixa deve tocar só a sua linha.
3. Deixe 4 ou 8 compassos em loop por 1 minuto. Não deve haver nota presa nem falha na volta do loop (a primeira nota da volta toca inteira).
4. Mexa em DENSITY, TENSION e outros sliders **durante** a reprodução: não deve ficar nota presa.
5. Pare o transporte: todas as notas devem soltar.

## 3. Exportar (teste 2 pendente: arrastar o .mid)
1. `EXPORT MIDI` grava em `Documentos\Epinox`. Abra o arquivo: deve ter 6 trilhas além da de tempo.
2. Arraste o botão `DRAG MIDI TO A TRACK` para uma faixa MIDI: deve criar um clip.

## 4. Recursos
- Vertente: troque pelo seletor e pelas setas; o preset aplica BPM sugerido, escala e densidade.
- `PRESET` (página COMPOSER): escolha alguns dos 101 presets de fábrica (pelo menos um de cada vertente); a vertente, a tonalidade, a escala, o tamanho e os controles mudam, e o rodapé mostra o BPM sugerido (ajuste o BPM do Ableton). Presets com percussão ligam a camada Drums.
- `RANDOMIZE` muda tonalidade, escala e controles dentro da vertente; `GENERATE` muda só a seed.
- `VARIATION`: mantém os acordes e muda os padrões. `LOCK HARMONY` (página HARMONY) trava a progressão.
- `EVOLUTION`: o volume cresce a cada frase de 4 compassos, com viradas de oitava no fim.
- `GROOVE` e `HUMANIZE`: acentos e microtiming, sem criar pausas.
- STRUCTURE > `ARRANGEMENT` com 16 ou 32 compassos: aparecem as abas Intro, Build, Drop, Break, Outro. Clicar numa aba mostra só a seção.
- LAYERS: ligue e desligue as 6 pistas.
- `BREATH` em 0 não pode gerar nenhuma pausa; só acima de 0.
- Salve o projeto, feche e reabra: os controles devem voltar como estavam.

## O que anotar se algo falhar
Versão (aparece no cabeçalho), o que você fez, o que esperava e o que aconteceu; uma captura de tela ajuda.
