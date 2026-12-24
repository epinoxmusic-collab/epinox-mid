# Roteiro de teste no Ableton Live (10.1, 11 e 12)

**Versões do Ableton (v1.0.5):** o plugin precisa do Live **10.1 ou mais novo** (o 10.0 não abre VST3; o update para o 10.1 é gratuito). No Live 10/11, ative o VST3 em *Preferências → Plug-ins → Use VST3 Plug-in System Folders* e clique em *Rescan*. Se puder, repita os passos abaixo em cada versão que você usa e anote qual versão do Live e do sistema.

**Windows:** instale o `EPINOX-MIDI-v<versão>-Windows-Setup.exe` do artefato `EPINOX-MIDI-v<versão>-Windows` do último CI verde (o instalador copia
`EpinoxMidi.vst3` para `C:\Program Files\Common Files\VST3`).
**Mac:** instale o `EPINOX-MIDI-v<versão>-Mac.pkg` do artefato `EPINOX-MIDI-v<versão>-Mac` (copia o VST3 para `/Library/Audio/Plug-Ins/VST3`). O pacote não é
notarizado: se o macOS bloquear, botão direito no `.pkg` > *Abrir*, ou Ajustes do Sistema > Privacidade e Segurança > *Abrir mesmo assim*.
Em *Settings > Plug-ins* (Mac: *Preferences > Plug-ins*), ative os VST3 de sistema e clique em **Rescan**.
Use um projeto **novo** (um projeto antigo pode restaurar o estado salvo de uma versão velha).

## 1. Carregar e interface
1. Crie uma faixa MIDI, coloque o `EPINOX MIDI` como instrumento. A janela deve abrir inteira (1440×810, 16:9), sem cortes; arraste o canto inferior direito para redimensionar (a proporção fica travada).
2. Compare com `docs/ui-mockup.png`: arte espacial no cabeçalho com o logo, barra superior (PRESET com setas, TONALIDADE, ESCALA, GERAR redondo, DURAÇÃO, INTENSIDADE com medidor), menu lateral com ícones, abas de seção, piano roll com teclado e régua de tempo, painel CAMADAS (slider + knob), EFEITOS GLOBAIS (Reverb, Delay, Chorus, Filter), rodapé (ESTILO DE COMPOSIÇÃO, visualizador, EXPORTAR MIDI, INSPIRAÇÃO INFINITA). O número da versão (v0.17.0) aparece sobre a arte e no rodapé.
3. Em um projeto novo, as camadas Melodia Principal, Acordes, Baixo, Sub, Arpejo e Pads devem estar ligadas (Percussão desligada), e o piano roll deve ter notas de várias cores.
4. Clique em cada item do menu lateral (Composer, Progressão, Arpejos, Percussão, Estrutura, FX & Atmosfera, Exportar): os controles da faixa abaixo do piano roll devem trocar.
5. Redimensione a janela: tudo escala junto, sem sobreposição. Tire uma captura de tela se algo estiver torto.
6. Com o transporte tocando, o playhead (linha verde) deve andar no piano roll; a régua mostra o tempo em m:ss.
7. CAMADAS: o slider de cada linha é o nível (CC7) e o knob é o pan (CC10); EFEITOS GLOBAIS enviam CC91 (Reverb), CC94 (Delay), CC93 (Chorus) e CC74 (Filter). Para ver o efeito, ponha um instrumento que responda a CC (ou um *Expression Control*/*CC Control* do Max for Live) na faixa que recebe o MIDI.

## 2. Gerar e tocar (teste 1 pendente: MIDI From por canal)
1. Toque o transporte. O plugin emite MIDI sincronizado ao playhead, em loop pelo número de compassos.
2. Crie 6 faixas de instrumento e, em cada uma, escolha em *MIDI From*: a faixa do EPINOX MIDI e o canal: 1 Bass, 2 Sub, 3 Lead, 4 Arp, 5 Chords, 6 Pads (e 10 para a Percussão, se ligar `Drums` no painel LAYERS; use um Drum Rack). Cada faixa deve tocar só a sua linha.
3. Deixe 4 ou 8 compassos em loop por 1 minuto. Não deve haver nota presa nem falha na volta do loop (a primeira nota da volta toca inteira).
4. Mexa em INTENSIDADE, TENSÃO e outros sliders **durante** a reprodução: não deve ficar nota presa.
5. Pare o transporte: todas as notas devem soltar.

## 3. Exportar (teste 2 pendente: arrastar o .mid)
1. `EXPORTAR MIDI` grava em `Documentos\Epinox`. Abra o arquivo: deve ter 6 trilhas além da de tempo.
2. Arraste o botão `ARRASTE O MIDI PARA UMA PISTA` para uma faixa MIDI: deve criar um clip.

## 4. Recursos
- Vertente: troque no rodapé (ESTILO DE COMPOSIÇÃO) pelo nome ou pelas setas; o preset aplica BPM sugerido, escala e densidade.
- `PRESET` (barra superior; setas passam de um preset para o outro): escolha alguns dos 101 presets de fábrica (pelo menos um de cada vertente); a vertente, a tonalidade, a escala, o tamanho e os controles mudam, e o rodapé mostra o BPM sugerido (ajuste o BPM do Ableton). Presets com percussão ligam a camada Drums.
- `INSPIRAÇÃO INFINITA` (rodapé) muda tonalidade, escala e controles dentro da vertente; `GERAR` muda só a seed.
- `VARIAÇÃO` (faixa de parâmetros): mantém os acordes e muda os padrões. `TRAVAR HARMONIA` (Progressão) trava a progressão.
- `EVOLUÇÃO`: o volume cresce a cada frase de 4 compassos, com viradas de oitava no fim.
- `GROOVE` e `HUMANIZAR` (Percussão): acentos e microtiming, sem criar pausas.
- Estrutura > `ARRANJO POR SEÇÕES` com 16 ou 32 compassos: aparecem as abas Intro, Build, Drop, Break, Outro. Clicar numa aba mostra só a seção.
- CAMADAS: ligue e desligue as 7 pistas.
- `RESPIRO` (Percussão) em 0 não pode gerar nenhuma pausa; só acima de 0.
- Salve o projeto, feche e reabra: os controles devem voltar como estavam.

## 0. O que o CI já validou na v1.0.0 (não precisa testar de novo)
Notas sem travar, CCs, estado salvo, os 101 presets e o layout em 8 zooms (sem sobreposição e sem texto cortado), no Windows e no Mac. O que só você consegue conferir: a **aparência** (compare com `docs/ui-mockup.png`), o **arrastar** para o Ableton (um arquivo e o lote) e o comportamento dentro do Ableton.

## 5. Zoom, salvar como e lote (v0.18.0, valem na v1.0.0)
1. **Zoom:** clique em ZOOM (canto superior direito) e escolha 50%, 70%, 100%, 125%. A janela muda de tamanho e tudo escala junto (textos, botões, piano roll). Feche e reabra o plugin: o zoom escolhido deve voltar.
2. **Salvar como:** clique em SALVAR COMO... (coluna da direita, abaixo de VARIAÇÃO): abre a janela de salvar; escolha pasta e nome. O arquivo deve abrir no Ableton (arraste para uma pista MIDI).
3. **Lote:** menu **Exportar** > QUANTIDADE 20, CAMADA Melodia Principal, MESMOS ACORDES ligado > **GERAR LOTE**. A barra de status diz "Lote pronto: 20 arquivos".
   - **SALVAR LOTE...**: escolha uma pasta; devem aparecer 20 arquivos `Lead_01_seedNNNN.mid` a `Lead_20_...`. Abra 3 ou 4 no Ableton: devem ser leads diferentes sobre os mesmos acordes.
   - **ARRASTE OS 20 PARA O ABLETON**: arraste esse botão para uma área vazia do Arrangement e, em outro teste, para uma faixa MIDI/slot do Session. Anote o que o Ableton fez (uma pista por arquivo? um clip por slot? só o primeiro?). Se não aceitar vários de uma vez, use SALVAR LOTE e arraste os arquivos da pasta.
4. Mude CAMADA para Percussão ou Composição completa e gere outro lote; mude QUANTIDADE para 5 e 50.

## O que anotar se algo falhar
Versão (aparece no cabeçalho), o que você fez, o que esperava e o que aconteceu; uma captura de tela ajuda.

## 6. Se o Ableton fechar sozinho (v1.0.4)
Mande estes itens:
1. Arquivo de log do plugin: Windows `%APPDATA%\Epinox\epinox-log.txt`; Mac `~/Library/Application Support/Epinox/epinox-log.txt`. A última linha mostra até onde o plugin chegou.
2. Relatório de crash do Ableton: Windows `%APPDATA%\Ableton\Live 12.0.1\Preferences\Crash` (pasta mais recente, arquivos `Log.txt` e `.dmp`); Mac `~/Library/Application Support/Ableton/Live 12.0.1/Preferences/Crash` e `~/Library/Logs/DiagnosticReports` (arquivos `Live*.ips`).
3. Sistema (Windows 10/11 ou versão do macOS; Mac Intel ou Apple Silicon) e em que momento fechou: ao arrastar o plugin para a pista, ao abrir a janela, ao dar play, ao mexer em algo específico.
