# EPINOX MIDI - passagem de contexto

Repositório: `giliardteste01-prog/epinox-mid` (privado), branch `main`.
Projeto: plugin VST3 de inteligência musical (JUCE, C++20) para Ableton Live 12 e outras DAWs,
com Scale Engine, suporte microtonal e geradores Techno. Desenvolvimento no Windows; CI no GitHub Actions (MSVC).

## Estrutura conhecida do repositório
- `CMakeLists.txt` (raiz): alvo `epinox_tests` (core em C++ padrão, sem JUCE)
- `include/epinox/`: `Motif.h`, `Rhythm.h`, `PitchClassSet.h` (namespace `epinox::theory`)
- `tests/TestMain.cpp`
- `prototype/CMakeLists.txt` + `Probe.cpp`: probe com dois VST3 (EpinoxProbeInst e EpinoxProbeMidiFx)
- `external/JUCE`: clonado pelo CI (`git clone --depth 1`), não fica no repositório
- `.github/workflows/build.yml`: job `windows`
- `EpinoxProbe.iss` (raiz): script do instalador (Inno Setup 6)

## O que já foi resolvido
1. Build do core falhava no MSVC (VS 2026): `Motif.h` usava `std::back_inserter` sem `<iterator>`.
   Corrigido com `<algorithm>`, `<iterator>`, `<numeric>`, `<vector>`.
   Ainda falta `#include <stdexcept>` no `Motif.h` (usa `std::invalid_argument`). Hoje vem de carona; vale incluir.
2. Probe falhava no CMake ("A C compiler is required..."): havia duas linhas `project()`.
   Agora é uma só: `project(EpinoxProbe VERSION 0.0.1 LANGUAGES C CXX)`. Build #5 ficou verde (~13 min).
3. Instalador: `EpinoxProbe.iss` + passo "Build installer (Inno Setup)" no `build.yml`.
   O erro 183 na instalação vinha de um arquivo solto `EpinoxProbeInst.vst3` copiado à mão em
   `C:\Program Files\Common Files\VST3`. O `.iss` agora tem `[InstallDelete]` que apaga cópias antigas.

## Resultados do probe no Ableton Live 12
- EpinoxProbeInst (`IS_SYNTH TRUE`): lista, carrega e abre a interface.
- EpinoxProbeMidiFx (`IS_MIDI_EFFECT TRUE`): lista, mas "This VST3 plug-in could not be opened",
  mesmo numa faixa MIDI vazia. Conclusão: o plugin real deve ser instrumento VST3, não efeito MIDI.
- Ainda NÃO testados: (1) a saída MIDI do EpinoxProbeInst chega a outra faixa via "MIDI From"?
  (2) arrastar o `.mid` da caixa do plugin para uma faixa cria um clip?

## Próximos passos sugeridos
1. Confirmar no repositório que `EpinoxProbe.iss` tem `[InstallDelete]` e que o `build.yml` (anexo) está igual.
2. Rodar o CI e conferir que `EpinoxProbe-Setup.exe` sai em Artifacts.
3. Preparar o alvo do plugin real como instrumento VST3 (`IS_SYNTH TRUE`, MIDI in/out) no CMake.
4. Depois dos Testes 1 e 2, decidir entre saída MIDI direta e arrastar `.mid` como caminho principal.

## Observações
- No `build.yml`, o shell padrão é bash (para parar no primeiro comando que falha).
- Cada build completo leva ~13 min porque o JUCE compila inteiro.
- O instalador não é assinado (SmartScreen avisa) e pede administrador.
