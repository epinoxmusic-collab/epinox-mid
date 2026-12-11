// Ferramenta de desenvolvimento (nao faz parte do plugin): abre o editor fora da tela, deixa a composicao ser
// gerada e salva um PNG de cada pagina do menu lateral. Uso: EpinoxUiSnapshot <pasta-de-saida> [largura]
#include <juce_audio_utils/juce_audio_utils.h>

#include "PluginEditor.h"
#include "PluginProcessor.h"

// Roda o laco de mensagens por `ms` milissegundos (timers do processador e do piano roll precisam dele).
static void pump(int ms) {
    struct Stopper final : juce::Timer {
        void timerCallback() override {
            stopTimer();
            juce::MessageManager::getInstance()->stopDispatchLoop();
        }
    } stopper;
    stopper.startTimer(ms);
    juce::MessageManager::getInstance()->runDispatchLoop();
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    const auto outDir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "ui-snapshots");
    outDir.createDirectory();
    const int width = argc > 2 ? juce::jlimit(960, 1920, juce::String(argv[2]).getIntValue()) : 1280;

    EpinoxProcessor proc;
    std::unique_ptr<juce::AudioProcessorEditor> base(proc.createEditor());
    auto* ed = dynamic_cast<EpinoxEditor*>(base.get());
    if (ed == nullptr) return 2;
    ed->setSize(width, width * 9 / 16);

    pump(1500);  // timers: gera a composicao e atualiza o piano roll

    juce::PNGImageFormat png;
    int written = 0;
    for (int page = 0; page < 7; ++page) {
        ed->selectPage(page);
        pump(200);
        const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        const auto file = outDir.getChildFile("pagina-" + juce::String(page + 1) + ".png");
        file.deleteFile();
        juce::FileOutputStream out(file);
        if (out.openedOk() && png.writeImageToStream(img, out)) ++written;
    }
    std::printf("Capturas gravadas: %d em %s\n", written, outDir.getFullPathName().toRawUTF8());
    return written == 7 ? 0 : 1;
}
