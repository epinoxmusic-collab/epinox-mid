// Validacao automatica do plugin (nao faz parte do plugin): roda o processador de verdade, com um host falso, e confere
// MIDI de saida, notas presas, CCs, estado salvo, os presets de fabrica e o layout da interface em varios zooms.
// Sai com codigo != 0 se algo falhar. Uso: EpinoxPluginCheck
#include <juce_audio_utils/juce_audio_utils.h>

#include <map>
#include <set>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "EpinoxLog.h"

#include <atomic>
#include <chrono>
#include <thread>

static int g_checks = 0, g_fail = 0;
#define EXPECT(cond, ...)                                                                                       \
    do {                                                                                                        \
        ++g_checks;                                                                                             \
        if (!(cond)) {                                                                                          \
            ++g_fail;                                                                                           \
            std::printf("FALHOU linha %d: %s  %s\n", __LINE__, #cond, juce::String(__VA_ARGS__).toRawUTF8());   \
        }                                                                                                       \
    } while (0)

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

struct FakeHost final : juce::AudioPlayHead {
    double ppq = 0.0, bpm = 128.0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo i;
        i.setIsPlaying(playing);
        i.setBpm(bpm);
        i.setPpqPosition(ppq);
        return i;
    }
};

struct Seen {
    std::map<std::pair<int, int>, int> sounding;  // (canal 1..16, nota) -> contagem
    int ons = 0, offs = 0, ccs = 0, doubleOn = 0, strayOff = 0, badVel = 0;
    std::set<int> channels;
    std::vector<juce::MidiMessage> ccMsgs;
};

static constexpr int kBlock = 512;
static constexpr double kSr = 48000.0;

static void runBlocks(EpinoxProcessor& p, FakeHost& h, int n, Seen& s) {
    juce::AudioBuffer<float> buf(2, kBlock);
    juce::MidiBuffer midi;
    for (int i = 0; i < n; ++i) {
        buf.clear();
        midi.clear();
        p.processBlock(buf, midi);
        for (const auto meta : midi) {
            const auto m = meta.getMessage();
            if (m.isNoteOn()) {
                ++s.ons;
                s.channels.insert(m.getChannel());
                if (m.getVelocity() < 1 || m.getVelocity() > 127) ++s.badVel;
                if (s.sounding[{m.getChannel(), m.getNoteNumber()}]++ > 0) ++s.doubleOn;
            } else if (m.isNoteOff()) {
                ++s.offs;
                auto& c = s.sounding[{m.getChannel(), m.getNoteNumber()}];
                if (c == 0) ++s.strayOff; else --c;
            } else if (m.isController()) {
                ++s.ccs;
                s.ccMsgs.push_back(m);
            }
        }
        if (h.playing) h.ppq += kBlock * h.bpm / 60.0 / kSr;
    }
}
static int stuck(const Seen& s) {
    int n = 0;
    for (const auto& kv : s.sounding) n += kv.second;
    return n;
}

// ---- layout: nada sai da janela, nada se sobrepoe, e o texto cabe nos botoes e listas
static float textWidth(const juce::String& t, float h, bool bold = false) {
    juce::GlyphArrangement ga;
    ga.addLineOfText(juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)), t, 0.0f, 0.0f);
    return ga.getBoundingBox(0, -1, true).getWidth();
}

static void checkLayout(EpinoxEditor& ed, int pct, int page) {
    const float s = static_cast<float>(ed.getWidth()) / 1672.0f;
    const auto tag = juce::String("zoom ") + juce::String(pct) + "% pagina " + juce::String(page + 1);
    std::vector<juce::Component*> vis;
    for (int i = 0; i < ed.getNumChildComponents(); ++i) {
        auto* c = ed.getChildComponent(i);
        if (c->isVisible() && !c->getBounds().isEmpty() && dynamic_cast<juce::TooltipWindow*>(c) == nullptr) vis.push_back(c);
    }
    const auto win = ed.getLocalBounds().expanded(1);
    for (auto* c : vis) EXPECT(win.contains(c->getBounds()), tag + ": fora da janela: " + c->getName() + " " + c->getBounds().toString());
    for (std::size_t a = 0; a < vis.size(); ++a)
        for (std::size_t b = a + 1; b < vis.size(); ++b) {
            const auto ia = vis[a]->getBounds().reduced(1), ib = vis[b]->getBounds().reduced(1);
            EXPECT(!ia.intersects(ib), tag + ": sobreposicao " + vis[a]->getBounds().toString() + " x " + vis[b]->getBounds().toString());
        }
    for (auto* c : vis) {
        if (auto* tb = dynamic_cast<juce::TextButton*>(c)) {
            const auto need = textWidth(tb->getButtonText(), 14.0f * s, true) + 16.0f * s;
            EXPECT(need <= static_cast<float>(tb->getWidth()), tag + ": texto nao cabe no botao '" + tb->getButtonText() + "' (" + juce::String(need, 1) + " > " + juce::String(tb->getWidth()) + ")");
        } else if (auto* tg = dynamic_cast<juce::ToggleButton*>(c)) {
            const bool layer = static_cast<int>(tg->getProperties().getWithDefault("layer", -1)) >= 0;
            const float need = layer ? 8.0f * s * 2.0f + 12.0f * s + 2.0f + textWidth(tg->getButtonText(), 13.5f * s)
                                     : 15.0f * s + 12.0f * s + textWidth(tg->getButtonText(), 12.0f * s, true);
            EXPECT(need <= static_cast<float>(tg->getWidth()), tag + ": texto nao cabe no toggle '" + tg->getButtonText() + "' (" + juce::String(need, 1) + " > " + juce::String(tg->getWidth()) + ")");
        } else if (auto* cb = dynamic_cast<juce::ComboBox*>(c); cb != nullptr && !static_cast<bool>(cb->getProperties().getWithDefault("textHidden", false))) {
            const float u = static_cast<float>(cb->getProperties().getWithDefault("fontU", 15.0));
            const bool bold = cb->getProperties().getWithDefault("bold", false);
            for (int i = 0; i < cb->getNumItems(); ++i) {
                const float need = textWidth(cb->getItemText(i), u * s, bold) + 26.0f * s;
                EXPECT(need <= static_cast<float>(cb->getWidth()), tag + ": item nao cabe na lista '" + cb->getItemText(i) + "' (" + juce::String(need, 1) + " > " + juce::String(cb->getWidth()) + ")");
            }
        }
    }
}

int main() {
    juce::ScopedJuceInitialiser_GUI gui;

    // ---------------- 1. reproducao: notas, canais, sem notas presas, sem CC espurio
    {
        EpinoxProcessor p;
        p.setRateAndBufferSizeDetails(kSr, kBlock);  // o host faz isso antes de prepareToPlay
        p.prepareToPlay(kSr, kBlock);
        FakeHost host;
        p.setPlayHead(&host);
        pump(150);
        Seen s;
        runBlocks(p, host, 1600, s);  // ~2 loops
        EXPECT(s.ons > 100, "notas tocadas: " + juce::String(s.ons));
        EXPECT(s.ons >= s.offs && s.ons - s.offs < 40, "on/off: " + juce::String(s.ons) + "/" + juce::String(s.offs));
        EXPECT(s.doubleOn == 0 && s.strayOff == 0 && s.badVel == 0, "double on / off perdido / velocity invalida");
        EXPECT(s.ccs == 0, "CC espurio nos valores padrao: " + juce::String(s.ccs));
        for (int ch : s.channels) EXPECT(ch >= 1 && ch <= 6, "canal inesperado " + juce::String(ch));  // padrao: sem percussao
        host.playing = false;  // parar solta tudo
        runBlocks(p, host, 2, s);
        EXPECT(stuck(s) == 0, "notas presas depois do stop: " + juce::String(stuck(s)));
        const int before = s.ons;
        runBlocks(p, host, 50, s);  // parado: silencio
        EXPECT(s.ons == before, "tocou com o host parado");

        // ---------------- 2. CCs: nivel, pan e efeitos, so quando muda
        Seen c;
        p.apvts.getParameter("lvLead")->setValueNotifyingHost(0.5f);
        p.apvts.getParameter("pnBass")->setValueNotifyingHost(0.0f);
        p.apvts.getParameter("fxReverb")->setValueNotifyingHost(1.0f);
        runBlocks(p, host, 1, c);
        int lead7 = 0, bass10 = 0, rev91 = 0;
        for (const auto& m : c.ccMsgs) {
            if (m.getControllerNumber() == 7 && m.getChannel() == 3) { ++lead7; EXPECT(m.getControllerValue() == juce::roundToInt(0.5f * 127.0f), "CC7 lead"); }
            if (m.getControllerNumber() == 10 && m.getChannel() == 1) { ++bass10; EXPECT(m.getControllerValue() == 0, "CC10 baixo"); }
            if (m.getControllerNumber() == 91) { ++rev91; EXPECT(m.getControllerValue() == 127, "CC91 valor"); }
        }
        EXPECT(lead7 == 1 && bass10 == 1 && rev91 == 7 && c.ccs == 9, "CCs enviados: lead7=" + juce::String(lead7) + " bass10=" + juce::String(bass10) + " rev91=" + juce::String(rev91) + " total=" + juce::String(c.ccs));
        Seen again;
        runBlocks(p, host, 3, again);
        EXPECT(again.ccs == 0, "CC repetido sem mudanca: " + juce::String(again.ccs));
        p.apvts.getParameter("lvLead")->setValueNotifyingHost(p.apvts.getParameter("lvLead")->convertTo0to1(juce::jmax(0.001f, 0.8f)));  // volta ao padrao: tambem envia
        Seen back;
        runBlocks(p, host, 1, back);
        EXPECT(back.ccs == 1, "voltar ao padrao envia o CC: " + juce::String(back.ccs));
        p.apvts.getParameter("fxReverb")->setValueNotifyingHost(0.0f);
        p.apvts.getParameter("pnBass")->setValueNotifyingHost(0.5f);

        // ---------------- 3. troca de composicao durante a reproducao nao deixa nota presa
        host.playing = true;
        host.ppq = 0.0;
        Seen r;
        runBlocks(p, host, 300, r);
        for (int i = 0; i < 6; ++i) {
            if (i % 3 == 0) p.randomizeSeed();
            else if (i % 3 == 1) p.smartVariation();
            else p.randomizeAll();
            pump(120);
            runBlocks(p, host, 120, r);
        }
        host.playing = false;
        runBlocks(p, host, 2, r);
        EXPECT(stuck(r) == 0, "notas presas depois de trocar a composicao: " + juce::String(stuck(r)));
        EXPECT(r.doubleOn == 0 && r.strayOff == 0, "double on / off perdido ao trocar a composicao");

        // ---------------- 4. estado salvo e restaurado (inclui o zoom)
        p.apvts.getParameter("seed")->setValueNotifyingHost(p.apvts.getParameter("seed")->convertTo0to1(1234.0f));
        p.setUiZoom(70);
        juce::MemoryBlock mb;
        p.getStateInformation(mb);
        EpinoxProcessor q;
        q.setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
        EXPECT(juce::roundToInt(q.apvts.getRawParameterValue("seed")->load()) == 1234, "seed restaurada");
        EXPECT(q.uiZoom() == 70, "zoom restaurado");
        EXPECT(juce::roundToInt(q.apvts.getRawParameterValue("lvLead")->load() * 100.0f) == 80, "nivel restaurado");
    }

    // ---------------- 5. os 101 presets de fabrica: aplicam, geram e tocam sem erro
    {
        EpinoxProcessor p;
        p.setRateAndBufferSizeDetails(kSr, kBlock);
        p.prepareToPlay(kSr, kBlock);
        FakeHost host;
        p.setPlayHead(&host);
        const int n = static_cast<int>(epinox::gen::factoryPresets().size());
        EXPECT(n == 101, "presets: " + juce::String(n));
        for (int i = 0; i < n; ++i) {
            p.applyFactoryPreset(i);
            pump(60);
            host.playing = true;
            host.ppq = 0.0;
            Seen s;
            runBlocks(p, host, 700, s);  // um loop
            host.playing = false;
            runBlocks(p, host, 2, s);
            EXPECT(s.ons > 10, "preset " + juce::String(i) + " sem notas");
            EXPECT(stuck(s) == 0 && s.doubleOn == 0 && s.strayOff == 0, "preset " + juce::String(i) + ": nota presa/duplicada");
            EXPECT(!p.snapshot().tracks.empty(), "preset sem pistas");
        }
        std::printf("presets verificados: %d\n", n);
    }

    // ---------------- 6. interface: criar, redimensionar e conferir o layout (zooms e paginas)
    {
        EpinoxProcessor p;
        p.setUiZoom(50);
        std::unique_ptr<juce::AudioProcessorEditor> base(p.createEditor());
        auto* ed = dynamic_cast<EpinoxEditor*>(base.get());
        EXPECT(ed != nullptr, "createEditor");
        if (ed != nullptr) {
            EXPECT(ed->getWidth() == 720 && ed->getHeight() == 405, "zoom salvo (50%) nao aplicado: " + juce::String(ed->getWidth()));
            pump(300);
            for (int pct : {50, 60, 70, 80, 90, 100, 110, 125}) {
                ed->setSize(juce::roundToInt(1440.0 * pct / 100.0), juce::roundToInt(810.0 * pct / 100.0));
                for (int page = 0; page < 7; ++page) {
                    ed->selectPage(page);
                    checkLayout(*ed, pct, page);
                    const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
                    EXPECT(img.isValid() && img.getWidth() == ed->getWidth(), "snapshot");
                }
            }
        }
    }

    // ---------------- 7. estresse como num host de verdade: audio em outra thread enquanto a interface mexe em tudo
    {
        epinox_log::file().deleteFile();
        EpinoxProcessor p;
        p.setRateAndBufferSizeDetails(kSr, kBlock);
        p.prepareToPlay(kSr, kBlock);
        FakeHost host;
        p.setPlayHead(&host);
        std::atomic<bool> stop{false};
        std::atomic<int> blocks{0};
        std::thread audio([&] {
            juce::AudioBuffer<float> buf(2, kBlock);
            juce::MidiBuffer midi;
            while (!stop.load()) {
                buf.clear();
                midi.clear();
                p.processBlock(buf, midi);
                host.ppq += kBlock * host.bpm / 60.0 / kSr;  // so esta thread mexe no host
                ++blocks;
                std::this_thread::sleep_for(std::chrono::microseconds(300));
            }
        });
        juce::Random rnd(12345);
        const auto t0 = juce::Time::getMillisecondCounter();
        int rounds = 0;
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        while (juce::Time::getMillisecondCounter() - t0 < 6000) {
            for (auto* prm : p.getParameters())
                if (rnd.nextInt(4) == 0) prm->setValueNotifyingHost(rnd.nextInt(5) == 0 ? (rnd.nextBool() ? 0.0f : 1.0f) : rnd.nextFloat());
            switch (rnd.nextInt(7)) {
                case 0: p.randomizeAll(); break;
                case 1: p.applyFactoryPreset(rnd.nextInt(101)); break;
                case 2: p.smartVariation(); break;
                case 3: p.selectGenre(rnd.nextInt(9)); break;
                case 4: {
                    juce::MemoryBlock mb;
                    p.getStateInformation(mb);
                    p.setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
                    break;
                }
                case 5: (void) p.snapshot(); break;
                default: p.regenerate(); break;
            }
            if (auto* e = dynamic_cast<EpinoxEditor*>(ed.get())) e->selectPage(rnd.nextInt(7));
            pump(10);
            ++rounds;
        }
        ed.reset();
        stop = true;
        audio.join();
        std::printf("estresse: %d rodadas, %d blocos de audio\n", rounds, blocks.load());
        EXPECT(rounds > 20 && blocks.load() > 100, "estresse nao rodou");
        const auto log = epinox_log::file().existsAsFile() ? epinox_log::file().loadFileAsString() : juce::String();
        EXPECT(!log.contains("ERRO"), "log com erro: " + log.fromFirstOccurrenceOf("ERRO", true, false).upToFirstOccurrenceOf("\n", false, false));
    }
#if JUCE_WINDOWS
    // ---------------- 8. janela de verdade no Windows: tem que abrir com o renderizador por software (v1.0.6)
    {
        EpinoxProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
        ed->addToDesktop(juce::ComponentPeer::windowHasTitleBar);
        ed->setVisible(true);
        pump(300);
        auto* peer = ed->getPeer();
        EXPECT(peer != nullptr, "janela nao abriu");
        if (peer != nullptr) {
            const auto name = peer->getAvailableRenderingEngines()[peer->getCurrentRenderingEngine()];
            std::printf("renderizador da janela: %s\n", name.toRawUTF8());
            EXPECT(name == "Software Renderer", "renderizador errado: " + name);
        }
        ed->removeFromDesktop();
    }
#endif
    std::printf("%d verificacoes, %d falhas\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
