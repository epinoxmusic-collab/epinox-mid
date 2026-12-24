# Changelog

## 1.1.0 — 2026-12-24
Pacote techno: 30 presets novos (total 131). Gerador, parâmetros e os 101 presets anteriores iguais à 1.0.7. Build e instalador para Windows e Mac.
- 30 presets de techno: 16 em Techno (Peak Time, Hard/Schranz, Hardgroove, Acid, Industrial, Dub, Hypnotic), 7 em Melodic Techno, 4 em Minimal e 3 em Progressive.
- Downloads do GitHub com a versão no nome: `EPINOX-MIDI-v1.1.0-Windows` e `EPINOX-MIDI-v1.1.0-Mac` (e as imagens da interface).
- Testes: núcleo 28.068.362 verificações e `EpinoxPluginCheck` 104.907 no Linux, 0 falhas (os 131 presets geram composições diferentes entre si e carregam no plugin).
- Não testado: no Ableton e num Mac real.

## 1.0.7 — 2026-12-24
Marca nova, no padrão do SHUTTER FX e do MOTION FX. Gerador, presets e parâmetros iguais à 1.0.6. Build e instalador para Windows e Mac.
- Cabeçalho: logo **EPINOX** (imagem embutida) e, ao lado, **MIDI** em letras finas e geométricas em verde neon, com a mesma largura, a mesma altura e a mesma base do EPINOX. O letreiro antigo ("EPINOX MIDI / EPINOX MUSIC" e o anel) foi retirado da arte de capa; a paisagem continua.
- Verde da marca unificado com os outros plugins Epinox (`#39ff6a`, fundo `#06080a`).
- Marca num arquivo compartilhado entre os plugins Epinox (`plugin/EpinoxBrand.h`).
- Instaladores: `EPINOX-MIDI-v1.0.7-Windows-Setup.exe` e `EPINOX-MIDI-v1.0.7-Mac.pkg`.
- Não testado: no Ableton e num Mac real.

## Infra — 2026-12-24 (sem nova versão do plugin; continua 1.0.6)
- Instaladores com o nome do plugin e a versão no arquivo: `EPINOX-MIDI-v1.0.6-Windows-Setup.exe`, `EPINOX-MIDI-v1.0.6-Mac.pkg` e `EPINOX-MIDI-v1.0.6-Mac-VST3.zip` (antes `EpinoxMidi-Setup.exe` / `EpinoxMidi-Mac.pkg`). A versão vem do `AppVersion` do `.iss` (Windows) e do `CMakeLists.txt` (Mac).

## 1.0.6 — 2026-12-24
Corrige o fechamento do Ableton no Windows ao abrir o plugin (causa confirmada nos relatórios de crash do PC do Giliard). Gerador, presets, parâmetros e aparência iguais à 1.0.5. Build e instalador para Windows e Mac.
- **Causa:** os 9 relatórios de crash com plugins Epinox abertos (EPINOX MIDI 1.0.0, MOTION FX 1.1.0 e VOX ENGINE 0.19.x, de 13/12 a 24/12) param no mesmo lugar: `nvwgf2umx.dll`, o driver de vídeo da NVIDIA (versão 353.62, de 2015, placa GT 750M), chamado pelo Direct2D (`d2d1.dll`) que o JUCE 8 usa para desenhar a janela do plugin. Os outros plugins (Serum etc.) não usam esse caminho, por isso só os Epinox derrubavam o Live.
- **Correção:** no Windows a janela agora é desenhada por software (GDI), sem a placa de vídeo. O build ajusta o JUCE fixo e para com erro se o trecho mudar; o editor confere de novo ao abrir e grava no log qual renderizador ficou (`janela: renderizador Software Renderer`).
- CI: o `EpinoxPluginCheck` abre uma janela de verdade no Windows e falha se ela não estiver no renderizador por software.
- Mac não muda (não usa Direct2D).
- Os plugins EPINOX MOTION FX e EPINOX VOX ENGINE têm a mesma causa e precisam da mesma correção nos repositórios deles (não estão acessíveis daqui).
- Não testado: no PC do Giliard e no Ableton. A interface por software pode ficar um pouco mais lenta em zoom alto.

## 1.0.5 — 2026-12-20
Compatibilidade com o Ableton Live 10.1 ou mais novo (antes o alvo declarado era só o Live 12). Gerador, presets, parâmetros e interface idênticos à 1.0.4. Build e instalador para Windows e Mac.
- **Mac:** o mínimo caiu de macOS 11 para **macOS 10.13** na parte Intel do binário universal (a parte Apple Silicon continua no macOS 11, que é o primeiro com esse chip). Com macOS 11 o plugin não abria em Macs com macOS 10.13 a 10.15, onde o Live 10 costuma rodar. O `.pkg` agora recusa instalar abaixo do 10.13 em vez de instalar um plugin que não abre.
- **Windows:** o instalador agora exige Windows 10 (1607) ou mais novo, que é o mínimo do JUCE usado; antes instalava num Windows 7/8 onde o plugin não abriria.
- CI: confere no binário do Mac que a parte Intel está em 10.13 e a Apple Silicon em 11.0; falha se não estiver.
- Limites que não dependem do plugin: o **Live 10.0.x não abre VST3** (o suporte a VST3 chegou no Live 10.1), então é preciso atualizar para o 10.1 ou mais novo (gratuito para quem tem o Live 10). O Live 10 é só Intel: num Mac Apple Silicon ele roda pelo Rosetta e carrega a parte Intel do plugin.
- Não testado: Ableton Live 10/11, Mac real com macOS 10.13 a 10.15 e o crash do Live 12.0.1 (continua aguardando reteste com o log da 1.0.4).

## 1.0.4 — 2026-12-13
Correção de robustez após relato de fechamento do Ableton Live 12.0.1 ao carregar/usar o plugin. A causa exata ainda NÃO foi confirmada (não reproduzível fora do Ableton); esta versão remove os riscos concretos encontrados e acrescenta um log para identificar a causa se o problema continuar. Não testado no Ableton. Build e instalador para Windows e Mac.
- Nenhuma exceção atravessa mais para o host: `regenerate`, o timer, `setStateInformation` e `processBlock` capturam erros (o núcleo lança `std::invalid_argument` em casos inválidos; antes isso derrubaria o programa). Em erro, a composição anterior continua tocando.
- O zoom não é mais gravado no `ValueTree` do estado (outra thread, como o salvamento do Ableton, podia lê-lo ao mesmo tempo): agora fica em um atomic e entra no estado salvo como atributo.
- Arquivo do zoom e geração de área da tela protegidos contra erro; nada é gravado em disco ao fechar a janela.
- `processBlock` ignora blocos de 0 amostras; a reserva de eventos subiu de 8.192 para 65.536 (menos alocação na thread de áudio).
- Log de diagnóstico: `%APPDATA%\Epinox\epinox-log.txt` (Windows) e `~/Library/Application Support/Epinox/epinox-log.txt` (Mac): criação do plugin, prepareToPlay, criação/fechamento da janela, primeiro bloco de áudio e qualquer erro capturado.
- CI (`EpinoxPluginCheck`): novo teste de estresse de 6 s no Windows e no Mac, com o áudio rodando em outra thread enquanto parâmetros aleatórios (inclusive extremos), presets, sorteios, salvar/restaurar estado e troca de páginas acontecem ao mesmo tempo; falha se o log registrar qualquer erro.

## 1.0.3 — 2026-12-13
Só CI e versão; plugin idêntico. Build e instalador para Windows e Mac.
- CI: o pluginval no Windows não rodava na 1.0.2 (`unzip` não existe no Git Bash; o passo informativo falhou em silêncio). Agora descompacta com PowerShell. No Mac o pluginval já havia passado (nível 5).

## 1.0.2 — 2026-12-13
Só CI e versão; plugin idêntico ao da 1.0.1. Build e instalador para Windows e Mac.
- CI: novo passo informativo com o pluginval (nível 5, sem testes de janela) no Windows e no Mac, para checar o VST3 num validador externo. Não bloqueia o build; o resultado aparece no log do job.

## 1.0.1 — 2026-12-13
Somente testes e versão; nenhum gerador, preset, parâmetro ou comportamento do plugin mudou. Build e instalador para Windows e Mac (CI: `windows` e `macos`).
- Testes dos presets mais rígidos: mínimo de 10 presets por vertente (antes 6) e nenhum preset pode ser cópia de outro (mesma vertente, tom, escala, tamanho, BPM, densidade, variação e clima). Auditoria dos 101 presets: nomes únicos, nenhuma cópia, BPM dentro da faixa de cada vertente.

## 1.0.0 — 2026-12-12
Nota (2026-12-13, só CI, plugin idêntico): o JUCE agora é baixado numa versão exata (commit 70ab2db, a mesma que passou nos builds de Windows e Mac), em vez do branch principal; assim o build não quebra se o JUCE mudar.
Versão final do roteiro: acabamento e validação. Nenhum gerador, preset ou parâmetro musical mudou. Build e instalador para Windows e Mac (CI: `windows` e `macos`).
- **Validação automática do plugin no CI** (`plugin/PluginCheck.cpp`, roda no Windows e no Mac a cada build; se falhar, o build falha). Usa o processador de verdade com um host falso:
  - reprodução por 2 loops: notas tocadas, canais 1 a 6 (sem percussão por padrão), velocity válida, nenhum note-on duplicado, nenhum note-off perdido, nenhuma nota presa depois do stop, silêncio com o host parado;
  - CCs: nenhum CC nos valores padrão; nível (CC7), pan (CC10) e efeitos (CC91, 94, 93, 74) só quando o valor muda, nos canais certos; voltar ao padrão também envia;
  - trocar a composição durante a reprodução (nova seed, variação, sorteio) sem nota presa;
  - estado salvo e restaurado (seed, nível e zoom);
  - os 101 presets de fábrica: aplicam, geram e tocam sem nota presa;
  - interface em 8 zooms (50% a 125%) e nas 7 páginas do menu: nada fora da janela, nenhuma sobreposição de controles, texto cabendo em botões, toggles e listas.
  Resultado: 103.135 verificações, 0 falhas, nos dois sistemas.
- A validação achou textos largos demais nas listas (nomes de preset, escalas, vertente): fontes e larguras ajustadas. O resto do layout passou sem ajuste.
- Dicas (tooltips) dos controles agora aparecem ao passar o mouse.
- Faixa de parâmetros: pequenas correções de altura para não encostar na barra de status.
- Núcleo: 28 milhões de verificações, 0 falhas; ASan/UBSan limpo.
- O que a validação automática não cobre: aparência (cores, brilho, arte), arrastar arquivos para o Ableton e o comportamento dentro do Ableton e de um Mac real. Isso é o teste final do usuário, em `docs/TESTE-ABLETON.md`.

## 0.18.0 — 2026-12-12
Três recursos novos; a interface do mockup, os controles, os presets e a geração musical continuam como na v0.17.0. Build e instalador para Windows e Mac (CI: `windows` e `macos`).
- **Zoom da interface:** botão ZOOM no canto superior direito (50%, 60%, 70%, 80%, 90%, 100%, 110%, 125%). Todo o layout (cabeçalho, piano roll, painéis, textos, botões) escala junto, 16:9. 100% = 1440x810. O zoom fica salvo no projeto e no computador; na primeira vez o plugin escolhe o maior zoom que cabe na tela. Arrastar o canto da janela também funciona (mínimo 50%).
- **Salvar como:** botão SALVAR COMO... (coluna da direita da faixa de parâmetros) abre a janela de salvar do sistema para escolher pasta e nome do `.mid`. EXPORTAR MIDI e o arrastar continuam como antes.
- **Gerar em lote** (menu Exportar): QUANTIDADE (2 a 50), CAMADA (Melodia Principal, Acordes, Baixo, Sub, Arpejo, Pads, Percussão ou Composição completa) e MESMOS ACORDES. GERAR LOTE cria N versões, cada uma com seed e variação diferentes (`include/epinox/Batch.h`, determinístico). Destinos: SALVAR LOTE... (escolhe a pasta; arquivos numerados, ex.: `Lead_01_seed3027.mid`) ou ARRASTE OS N PARA O ABLETON (arrasta todos os arquivos de uma vez).
- Núcleo: `batchParams` e `batchComposition`. Seed muda em passos de 7919 (sem repetição até 10000 itens); variação percorre 0,10 a 0,90 pela razão áurea (sem repetição). Não mexe nos geradores nem insere pausas (breath continua o que o usuário definiu).
- Testes: seeds e variações sem repetição, 20 leads todos diferentes em cada um dos 9 estilos, grade contínua do lead (sem pausas), acordes iguais no lote travado, determinismo byte a byte, cada camada isolada, máscara de camadas. Mutações de propósito (seed fixa, variação fixa, sem travar harmonia, filtro de pista invertido) detectadas; ASan/UBSan limpo; 28 milhões de verificações, 0 falhas.
- Limite do VST3: o plugin só emite MIDI nos 16 canais dele, então não dá para mandar 20 gerações para 20 pistas ao vivo; por isso o lote vai em arquivos. O que o Ableton faz ao receber vários arquivos soltos de uma vez ainda não foi testado.
- Não testado no Ableton: interface nova só verificada pela compilação no CI.

## 0.17.0 — 2026-12-11
Interface completa no layout do mockup (`docs/ui-mockup.png`), numa só entrega. A geração musical e os presets não mudaram. Build e instalador para Windows e Mac (CI: `windows` e `macos`). O mockup mostra "v1.0.0": esta entrega é a **v0.17.0**.
- A interface inteira é desenhada nas proporções do mockup (1672x941) e escala com a janela (16:9, padrão 1440x810, de 960x540 a 1920x1080).
- Cabeçalho com a arte espacial do mockup (recorte embutido no plugin), logo EPINOX MIDI e "COMPOSE · CREATE · INSPIRE"; o número da versão aparece sobre a arte e no rodapé.
- Barra superior: PRESET (estrela, nome, setas anterior/próximo), TONALIDADE, ESCALA, botão GERAR redondo com play, DURAÇÃO (m:ss calculado com o BPM do host) e INTENSIDADE com porcentagem, slider e medidor.
- Menu lateral com ícones: Composer, Progressão, Arpejos, Percussão, Estrutura, FX & Atmosfera, Exportar. Cada item mostra seus controles na faixa abaixo do piano roll.
- Piano roll: teclado à esquerda, régua de tempo em m:ss, grade, notas coloridas por camada, faixa de percussão e playhead (posição do host). Abas de seção sempre visíveis.
- Painel CAMADAS: bolinha liga/desliga, nome, slider de nível e knob de pan para as 7 camadas.
- EFEITOS GLOBAIS: knobs Reverb, Delay, Chorus e Filter.
- Rodapé: ESTILO DE COMPOSIÇÃO (arte e descrição por vertente, com setas e lista), visualizador da atividade da composição, EXPORTAR MIDI e INSPIRAÇÃO INFINITA (sorteia tonalidade, escala e controles). VARIAÇÃO e o botão de arrastar o .mid ficam na faixa de parâmetros.
- Novos parâmetros (salvos no projeto): nível (CC7) e pan (CC10) por camada, no canal da camada; Reverb CC91, Delay CC94, Chorus CC93 e Filter CC74 em todos os canais. Só são enviados quando o valor muda. O que cada instrumento faz com esses CCs depende dele; o plugin não gera áudio.
- Sem estes CCs, nada muda na geração: os novos parâmetros não regeneram a composição.
- Não testado no Ableton: o layout só foi verificado pela compilação no CI.

## 0.16.0 — 2026-12-11
Interface, passo 1 de 7 rumo ao mockup (`docs/ui-mockup.png`). Build e instalador para Windows e Mac (CI: `windows` e `macos`). O núcleo musical não mudou.
- Janela 16:9 redimensionável (1280x720 por padrão, de 960x540 a 1920x1080, proporção travada).
- Menu lateral com 7 itens em português: Composer, Progressão, Arpejos, Percussão, Estrutura, FX & Atmosfera, Exportar. Percussão agrupa Swing, Groove, Humanizar e Respiro. FX & Atmosfera ainda é só um aviso (os efeitos chegam na v0.20.0).
- Abas de seção (Tudo, Intro, Build, Drop...) sempre visíveis, também com o arranjo desligado (então só dão zoom no trecho).
- Botão GERAR (antes GENERATE, com pouco contraste): verde sólido com texto preto.
- Rótulos principais em português; textos em UTF-8 (`/utf-8` no MSVC).
- Ferramenta de desenvolvimento `EpinoxUiSnapshot`: o CI renderiza o editor sem janela e anexa um PNG de cada página (artefatos `epinox-ui-windows` e `epinox-ui-mac`).
- Não testado no Ableton: o layout só foi conferido pelas capturas do CI.

## 0.15.0 — 2026-12-09
Presets de fábrica: lote 4, mais 30 (total 101). Build e instalador para Windows e Mac (CI: `windows` e `macos`).
- Techno: Iron Cathedral, Pressure Drop, Warehouse 303, Black Lotus.
- Melodic Techno: Glass Horizon, Ghost Signal, Velvet Dawn, Echo Chamber.
- Progressive House: Coastal Drive, Amber Sky, Twilight Express.
- House: Disco Elevator, Basement Soul, Piano Fever.
- Deep House: Midnight Velvet, Harbor Lights, Slow Burn.
- Tribal: Obsidian Ritual, Sahara Pulse, War Dance.
- Afro House: Accra Nights, Zulu Sunrise, Kora Dreams.
- Minimal: Clockwork, Static Bloom, Cold Circuit.
- Trance: Aurora Gate, Crystal Pulse, Hyperdrive, Silver Rain.
- Todos com BPM sugerido na faixa da vertente. `--preset` do CLI vai de 0 a 100.
- Testes: 101 nomes únicos, valores válidos, nenhum preset gera a mesma composição que outro. Mutações de propósito (BPM fora da vertente, nome repetido) detectadas. Suíte com 28 milhões de verificações, limpa em ASan/UBSan.
- Só dados: a interface e o plugin são os da v0.14.0.
- Roteiro da interface (mockup): como esta versão usou o número 0.15.0, os blocos da interface passam a ser v0.16.0 (janela 16:9, menu em português, abas de seção), v0.17.0 (cabeçalho e barra superior), v0.18.0 (piano roll), v0.19.0 (camadas), v0.20.0 (efeitos globais e páginas), v0.21.0 (rodapé) e v1.0.0 (acabamento).

## 0.14.0 — 2026-12-08
Presets de fábrica: lote 3, mais 30 (total 71). Build e instalador para Windows e Mac (CI: `windows` e `macos`).
- Techno: Concrete Jungle, Strobe Tunnel, Hard Groove, Dystopia.
- Melodic Techno: Aurora Veil, Silent Cathedral, Moonlit Run, Stardust.
- Progressive House: Golden Hour, Night Bus, Skyline Drift.
- House: Garage Heat, Sunday Brunch, Warehouse Soul, Jackin Groove.
- Deep House: Blue Hour, Rooftop Lounge, Smoky Basement.
- Tribal: Ancestral Fire, Dust Storm, Temple Run.
- Afro House: Baobab Groove, Lagos Nights, Marimba Sun.
- Minimal: Glitch Garden, Pinstripe, Tiny Machines.
- Trance: Sunrise Gate, Acid Dreams, Stellar Rush.
- Todos com BPM sugerido na faixa da vertente. `--preset` do CLI vai de 0 a 70. Cada vertente tem agora pelo menos 6 presets.
- Testes: 71 nomes únicos, valores válidos, nenhum preset gera a mesma composição que outro. Mutações de propósito (BPM fora da vertente, nome repetido entre lotes) detectadas. Suíte com 28 milhões de verificações, limpa em ASan/UBSan.
- Só dados: a interface e o plugin são os da v0.13.0.

## 0.13.0 — 2026-12-08
Build e instalador para Windows **e** Mac (regra permanente do projeto).
- Novo job `macos` no CI: testes do core com AppleClang, plugin VST3 universal (arm64 + x86_64, macOS 11+), assinatura ad hoc, verificação (`lipo`, `codesign --verify`) e instalador `EpinoxMidi-Mac.pkg` (instala em `/Library/Audio/Plug-Ins/VST3`; um `postinstall` remove a quarentena do bundle). Também gera `EpinoxMidi-Mac-VST3.zip`. Artefato: `epinox-midi-mac`.
- Windows continua com `EpinoxMidi-Setup.exe` (artefato `epinox-midi-vst3`). O número da versão vem de um único lugar (`CMakeLists.txt`) e vai para os dois instaladores.
- CMake: no macOS força binário universal e alvo mínimo 11.0.
- `CLAUDE.md`, README e `docs/TESTE-ABLETON.md` com a regra e as instruções de instalação do Mac. Limite honesto: sem conta Apple Developer o pacote não é assinado com Developer ID nem notarizado, então o macOS pode pedir "Abrir mesmo assim".
- Não testado em Mac real: o build do Mac só foi validado pelo CI (esta versão é a primeira com esse job).

## 0.12.0 — 2026-12-08
Presets de fábrica: lote 2, mais 30 (total 41).
- Techno: Industrial Pulse, Rave Bunker, Rolling Tunnel, Acid Rain, Berlin Basement.
- Melodic Techno: Afterglow, Northern Lights, Crystal Horizon, Midnight Drive.
- Progressive House: Sunset Boulevard, Deep Forest, Horizon Line.
- House: Chicago Classic, Piano House, Funky Disco.
- Deep House: Late Night Lounge, Velvet Room, Ocean Drive.
- Tribal: Jungle Drums, Shaman Dance, Desert Caravan.
- Afro House: Savanna Sunrise, Kalimba Dreams, Nile Echoes.
- Minimal: Click and Cut, Micro Groove, Tech Minimal Loop.
- Trance: Euphoria, Neon Skyline, Psy Odyssey.
- Todos com BPM sugerido dentro da faixa da vertente, tamanho de 8 a 32 compassos, percussão ligada, arranjo por seções nos de 16 compassos ou mais (e em Rave Bunker). `--preset` do CLI agora vai de 0 a 40; o seletor `PRESET` do plugin lista todos.
- Testes: cada vertente tem pelo menos 3 presets, nomes únicos, valores válidos, e nenhum preset gera a mesma composição que outro. Mutações de propósito (BPM fora da vertente, nome repetido) detectadas. Suíte com 28 milhões de verificações, limpa em ASan/UBSan.
- Não testado no Ableton: o lote só muda dados (a mesma interface da v0.11.0).

## 0.11.0 — 2026-12-08
Presets de fábrica, como o seletor "Preset" do mockup.
- `Presets.h`: 11 presets com nome (Melodic Techno Cosmos, Dark Warehouse, Peak Time Driver, Hypnotic Minimal, Sunrise Progressive, Deep Midnight, Soulful Groove, Tribal Ritual, Afro Sunset, Uplifting Trance, Cinematic Intro). Cada um define vertente, tonalidade, escala, tamanho, BPM sugerido, densidade, variação, swing, tensão, complexidade, groove, humanize, evolução, clima, arranjo e percussão. A seed, as oitavas e o `BREATH` do usuário são preservados e a harmonia travada é solta.
- Plugin: seletor `PRESET` na página COMPOSER (o BPM sugerido aparece no rodapé; o plugin segue o BPM do host). CLI: `--preset N` (um `--bpm` explícito vence o do preset).
- Testes: ~28 milhões de verificações. Nomes únicos, valores válidos, BPM coerente com a vertente, composição gerada e determinística para cada preset. Mutações de propósito (preset sem escala, sem arranjo, sem clima) detectadas (11, 5 e 8 falhas); duas delas só foram pegas depois de o teste passar a conferir todos os campos aplicados. Limpo em ASan/UBSan.
- Não testado no Ableton: o plugin compila (arquivos do plugin checados localmente; build completo no CI).

## 0.10.0 — 2026-12-08
Camada de Percussão do mockup.
- `Drums.h`: pista `Drums` no **canal MIDI 10** (mapa GM: kick 36, rim 37, snare 38, clap 39, hat fechado 42, hat aberto 46, conga 63/64, shaker 70). Bumbo em todas as batidas; clap nas batidas 2 e 4 (snare no Trance, nada no Tribal/Afro House); hat aberto no contratempo; hats fantasma (ou shaker em House, Deep House e Afro House) por densidade e seed; congas euclidianas em Tribal e Afro House; rim em densidade alta nas demais; virada no último compasso de cada frase, por `variation`. Swing, Groove, Humanize e Evolution valem para a percussão.
- Desligada por padrão (`Drums` no painel LAYERS do plugin, `--drums 1` no CLI), então a composição continua com 6 pistas. No arranjo por seções a percussão toca em tudo menos no Breakdown.
- As pausas fazem parte do padrão rítmico da percussão (não é uma linha melódica contínua); a regra de "sem respiros" vale para as linhas melódicas e continua valendo para elas.
- Teste: uma virada duplicava o clap da batida 4 (nota repetida na mesma altura); corrigido. Quatro mutações de propósito foram detectadas (72, 49, 234 e 9.752 falhas; a do canal só foi pega depois de trocar a constante por um valor literal no teste). Suíte: 28 milhões de verificações, limpa em ASan/UBSan.
- Não testado no Ableton: o plugin compila (arquivos do plugin checados localmente; build completo no CI).

## 0.9.1 — 2026-12-07
Fase 7: estabilidade. Três bugs de reprodução do loop corrigidos e testados.
- **Primeira nota da volta do loop era cortada** quando a última nota da pista terminava exatamente no fim do loop e tinha a mesma altura da primeira (comum no baixo na tônica e nas notas em comum dos pads): o note-off saía depois do note-on no mesmo instante. Agora o off sai antes.
- **Nota presa com bloco de áudio grande** (render/exportação): se o note-on e o note-off caíam no mesmo bloco, o off era ignorado. Corrigido.
- **Nota presa ao mexer num parâmetro durante a reprodução:** a composição nova substituía a antiga sem soltar o que estava soando. Agora o plugin solta as notas na troca. Também ignora o pré-roll (ppq negativo).
- O agendamento foi extraído para `Playback.h` (sem JUCE) e o plugin usa a mesma função, o que permitiu testá-lo: o resultado não depende do tamanho do bloco (um bloco gigante, blocos minúsculos e blocos típicos dão os mesmos eventos), on/off sempre se alternam, nada fica preso depois de três voltas, e a emenda do loop está coberta. Quatro mutações de propósito foram detectadas (45, 2742, 92 e 84 falhas).
- Novo teste de estresse: 2.500 combinações aleatórias de todos os parâmetros (vertente, escala, 1 a 64 compassos, fórmulas de compasso de 1 a 16 tempos, todos os liga/desliga) verificando alturas, velocities, limites do loop, monofonia, ordem das notas, exportação SMF e determinismo. Não achou bugs no gerador. A suíte (22 milhões de verificações) também passa limpa em ASan/UBSan.
- Novo `docs/TESTE-ABLETON.md`: roteiro do teste final no Ableton.
- Não testado no Ableton: o plugin compila (arquivos do plugin checados localmente; build completo no CI).

## 0.9.0 — 2026-12-07
Fase 6 concluída: Smart Variation e Pattern Evolution.
- **Smart Variation** (`smartVariation`, botão `VARIATION`, `--variant N`): trava a progressão na seed atual (`lockHarmony` + `harmonySeed`) e sorteia uma seed nova, então os acordes ficam iguais e baixo, lead, arp e ritmo dos acordes mudam. Vale também para o `GENERATE` enquanto `LOCK HARMONY` estiver ligado. Mesma entrada, mesma saída.
- **Pattern Evolution** (`Evolution.h`, slider `EVOLUTION`, `--evolve`): dinâmica crescente dentro de cada frase de 4 compassos (velocity +0, +6, +12, +18 com 1,0) e, no último compasso da frase, a última batida do Lead e do Arp pode subir uma oitava. Só mexe em velocity e oitava (mesma classe de altura): nenhuma nota é criada ou removida e o ritmo não muda. Com 0 a saída é idêntica à anterior (padrão 0).
- Observação: a progressão também depende de `variation`; a travada vale para a mesma `variation`.
- Testes: ~673 mil verificações. Cinco mutações de propósito (harmonia ignorando a trava, variação sem mudar a seed, dinâmica sem efeito, virada fora do fim da frase, virada de 7 semitons) foram detectadas (974, 10, 72, 494 e 62 falhas). Suíte também limpa em ASan/UBSan.
- Plugin: slider `EVOLUTION` (página COMPOSER), `LOCK HARMONY` (página HARMONY) e botão `VARIATION` no rodapé.
- Não testado no Ableton: o plugin compila (arquivos do plugin checados localmente; build completo no CI).

## 0.8.0 — 2026-12-07
Interface redesenhada na direção de `docs/ui-mockup.png`.
- Janela 1100×740. Cabeçalho neon (EPINOX MIDI / EPINOX MUSIC / COMPOSE · CREATE · INSPIRE).
- Barra superior: vertente/preset com setas `<` `>`, tonalidade, escala, botão `GENERATE` (nova seed), duração em compassos e `INTENSITY` (= densidade).
- Menu lateral com 5 páginas que trocam a faixa de controles abaixo do piano roll: COMPOSER (Mood, Complexity, Variation, Seed), HARMONY (Tension, Bass Octave, Bass Follows Chords, Sequenced Lead), RHYTHM (Swing, Groove, Humanize, Breath), ARP (direção, oitavas), STRUCTURE (Arrangement).
- Abas de seção sobre o piano roll: `ALL` mais Intro, Build, Drop, Break, Outro quando o arranjo está ligado; clicar numa aba mostra só aquela seção.
- Painel `LAYERS` com liga/desliga por pista (novos `Bass` e `Sub Bass`, além de Lead, Arp, Chords, Pads) e resumo do padrão atual.
- Rodapé: `RANDOMIZE`, `EXPORT MIDI`, arrastar o `.mid`. Notas do piano roll com brilho suave.
- Core: `generateComposition` ganhou `withBass` e `withSub` (teste novo); parâmetros `bassOn` e `subOn`.
- Não há ainda no plugin: preset salvo por nome, intensidade com espectro, efeitos globais (Reverb/Delay/Chorus/Filter) e percussão do mockup; o plugin só gera MIDI.
- Não testado no Ableton: o layout compila (arquivos do plugin checados localmente; build completo no CI), mas não consegui abrir a janela aqui, então o visual precisa da sua conferência.

## 0.7.1 — 2026-12-07
Correção.
- Teste de Complexity percorria uma composição temporária (`gerar(...).tracks[0].notes`), deixando a referência solta (comportamento indefinido; o MSVC falhou no CI do 0.7.0 e o GCC passou por sorte). Agora a composição é guardada numa variável. A v0.7.0 não deve ser usada: o job do Windows falhou, então não há instalador dela.
- CI: novo passo com AddressSanitizer + UndefinedBehaviorSanitizer no job Linux.
- Plugin: o subtítulo da janela mostrava "v0.4" fixo; agora mostra a versão real do build.

## 0.7.0 — 2026-12-03
Fase 6 (parte 2): Mood e Complexity.
- `GenParams::mood` (Dark, Neutral, Bright) e `complexity` (0..1, neutro em 0,5), aplicados por `effectiveParams()` no início de `generateComposition`. **Complexity** soma `0,5 × (complexity − 0,5)` à variação (baixo, lead, arp, sub saem mais da tônica) e à tensão (acordes com mais 7ªs e 9ªs). **Mood** soma à tensão: Dark +0,25, Bright −0,15. Com Neutral e 0,5 a saída é idêntica à anterior.
- `Randomize` respeita o Mood: Dark sorteia entre as escalas escuras da vertente (Phrygian, Harmonic Minor, Locrian) e Bright entre as claras (Major, Lydian, Mixolydian, Pentatonic); se a vertente não tem escala daquele clima, usa todas as dela.
- Plugin: seletor `MOOD` e slider `COMPLEXITY`. CLI: `--mood dark|neutral|bright`, `--complexity`.
- Testes: ~655 mil verificações. Quatro mutações de propósito (Mood sem efeito, Complexity sem efeito, composição ignorando os parâmetros efetivos, Randomize ignorando o Mood) foram detectadas (3, 1, 2 e 99 falhas).
- Mood e Complexity só ajustam tensão e variação; não mudam a escala escolhida pelo usuário nem criam pausas.
- Ainda não feito na Fase 6: Smart Variation e Pattern Evolution.
- Não testado no Ableton: o plugin compila (arquivos do plugin checados localmente; build completo no CI).

## 0.6.0 — 2026-12-03
Fase 6 (parte 1): Groove e Humanize.
- `Humanize.h`: **GROOVE** acentua a grade de semicolcheias (batida forte > contratempo > fraca) e atrasa levemente as semicolcheias fracas das pistas monofônicas; sem aleatoriedade. **HUMANIZE** varia timing (até ±0,03 beat) e velocity (±14) de forma determinística pela seed; notas que começam juntas (acordes, pads) recebem o mesmo desvio.
- Os dois só mexem em velocity e microtiming: não criam nem removem notas, não mudam alturas (a regra "sem respiros" continua valendo), o fim de cada nota não passa do original (o arranjo por seções continua respeitado) e as pistas monofônicas nunca se sobrepõem. Com 0 a saída é idêntica à anterior (padrão 0).
- Plugin: sliders `GROOVE` e `HUMANIZE`. CLI: `--groove`, `--humanize`.
- Testes: ~655 mil verificações. Quatro mutações de propósito (acordes sem timing comum, sem clamp monofônico, groove invertido, fim da nota movido) foram detectadas (9, 59, 1 e 280 falhas).
- Ainda não feito na Fase 6: Mood, Complexity, Smart Variation e Pattern Evolution.
- Não testado no Ableton: o plugin compila (arquivos do plugin checados localmente; build completo no CI).

## 0.5.0 — 2026-12-03
Fase 5: Full Composition Engine.
- **Baixo e Sub seguem a harmonia** (`BASS FOLLOWS CHORDS`, `bassFollowsHarmony`): a fundamental de cada compasso vem da mesma progressão de Lead/Arp/Chords/Pads. Padrão por vertente: ligado em Melodic Techno, Progressive House, House, Deep House, Afro House e Trance; desligado em Techno, Tribal e Minimal (continuam na tônica). A quantidade de golpes do baixo não muda.
- **Arranjo por seções** (`Arrangement.h`, `ARRANGEMENT`, desligado por padrão): Intro, Build, Drop, Breakdown, Build 2, Drop 2 e Outro, em blocos de 4 compassos (32 compassos = 4,4,8,4,4,8). Cada seção liga só algumas pistas; os Drops têm as 6. Com menos de 4 compassos há um único Drop. Dentro de uma seção ativa a pista não tem pausas e nenhuma nota passa do fim da seção.
- Compassos: opções do plugin agora 1, 2, 4, 8, 16, 32 e 64.
- CLI: `--follow 0|1` (padrão da vertente) e `--arrange 0|1`.
- Testes: ~616 mil verificações. Mutações de propósito (baixo ignorando a harmonia: 792 falhas; máscara das seções ignorada: 16.189 falhas) e os testes pegaram as duas.
- Não testado no Ableton: o plugin compila (arquivos do plugin checados localmente; build completo no CI).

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
