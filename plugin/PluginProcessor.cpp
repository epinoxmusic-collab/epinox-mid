#include "PluginProcessor.h"
#include "EpinoxLog.h"

#include <algorithm>
#include <cmath>

#include "PluginEditor.h"

namespace {
const char* const kKeyNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
const int kBarOptions[7] = {1, 2, 4, 8, 16, 32, 64};
constexpr int kBuiltinScales = epinox::theory::ScaleId::MinorPentatonic + 1;

namespace id {
const char* const key = "key";
const char* const scale = "scale";
const char* const bars = "bars";
const char* const density = "density";
const char* const variation = "variation";
const char* const swing = "swing";
const char* const octave = "octave";
const char* const seed = "seed";
const char* const leadOn = "leadOn";
const char* const arpOn = "arpOn";
const char* const arpDir = "arpDir";
const char* const arpOcts = "arpOcts";
const char* const genre = "genre";
const char* const breath = "breath";
const char* const groove = "groove";
const char* const mood = "mood";
const char* const bassOn = "bassOn";
const char* const evolve = "evolve";
const char* const lockHarmony = "lockHarmony";
const char* const harmonySeed = "harmonySeed";
const char* const subOn = "subOn";
const char* const drumsOn = "drumsOn";
const char* const complexity = "complexity";
const char* const humanize = "humanize";
const char* const leadSeq = "leadSeq";
const char* const chordsOn = "chordsOn";
const char* const padsOn = "padsOn";
const char* const tension = "tension";
const char* const bassFollow = "bassFollow";
const char* const arrange = "arrange";
}  // namespace id

const char* const kAllIds[] = {id::key,  id::scale,  id::bars,   id::density, id::variation, id::swing,
                               id::octave, id::seed, id::leadOn, id::arpOn,   id::arpDir,    id::arpOcts, id::genre, id::breath, id::leadSeq,
                               id::chordsOn, id::padsOn, id::tension, id::bassFollow, id::arrange, id::groove, id::humanize, id::mood, id::complexity, id::bassOn, id::subOn, id::evolve, id::lockHarmony, id::harmonySeed, id::drumsOn};
}  // namespace

// Marca "sujo" quando qualquer parametro muda (pode ser chamado da thread de audio).
class EpinoxProcessor::ParamWatcher final : private juce::AudioProcessorValueTreeState::Listener {
public:
    explicit ParamWatcher(EpinoxProcessor& p) : owner_(p) {
        for (auto* pid : kAllIds) owner_.apvts.addParameterListener(pid, this);
    }
    ~ParamWatcher() override {
        for (auto* pid : kAllIds) owner_.apvts.removeParameterListener(pid, this);
    }

private:
    void parameterChanged(const juce::String&, float) override { owner_.dirty_ = true; }
    EpinoxProcessor& owner_;
};

juce::AudioProcessorValueTreeState::ParameterLayout EpinoxProcessor::createLayout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    StringArray keys;
    for (auto* k : kKeyNames) keys.add(k);
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{id::key, 1}, "Key", keys, 0));

    StringArray scales;
    for (int i = 0; i < kBuiltinScales; ++i)
        scales.add(epinox::theory::ScaleLibrary::instance().get(i).name);
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{id::scale, 1}, "Scale", scales,
                                                      epinox::theory::ScaleId::Minor));

    StringArray bars;
    for (int b : kBarOptions) bars.add(String(b));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{id::bars, 1}, "Bars", bars, 2));

    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::density, 1}, "Density",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.6f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::variation, 1}, "Variation",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.3f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::swing, 1}, "Swing",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<AudioParameterInt>(ParameterID{id::octave, 1}, "Octave", 1, 4, 2));
    layout.add(std::make_unique<AudioParameterInt>(ParameterID{id::seed, 1}, "Seed", 0, 9999, 1));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::leadOn, 1}, "Lead", true));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::arpOn, 1}, "Arp", true));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{id::arpDir, 1}, "Arp Direction",
                                                      StringArray{"Up", "Down", "Up/Down", "Random"}, 0));
    layout.add(std::make_unique<AudioParameterInt>(ParameterID{id::arpOcts, 1}, "Arp Octaves", 1, 3, 2));

    StringArray genres;
    for (int g = 0; g < epinox::gen::kGenreCount; ++g)
        genres.add(epinox::gen::genreProfile(static_cast<epinox::gen::Genre>(g)).name);
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{id::genre, 1}, "Genre", genres, 0));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::breath, 1}, "Breath",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::leadSeq, 1}, "Lead Sequenced", true));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::chordsOn, 1}, "Chords", true));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::padsOn, 1}, "Pads", true));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::tension, 1}, "Tension",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.4f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::evolve, 1}, "Evolution",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::lockHarmony, 1}, "Lock Harmony", false));
    layout.add(std::make_unique<AudioParameterInt>(ParameterID{id::harmonySeed, 1}, "Harmony Seed", 0, 9999, 1));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::bassOn, 1}, "Bass", true));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::subOn, 1}, "Sub Bass", true));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::drumsOn, 1}, "Drums", false));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{id::mood, 1}, "Mood",
                                                      StringArray{"Dark", "Neutral", "Bright"}, 1));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::complexity, 1}, "Complexity",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::groove, 1}, "Groove",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id::humanize, 1}, "Humanize",
                                                     NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::bassFollow, 1}, "Bass Follows Chords", false));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{id::arrange, 1}, "Arrangement", false));
    for (const auto& l : kLayerDefs) {
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{l.level, 1}, String("Level ") + l.level,
                                                         NormalisableRange<float>(0.0f, 1.0f, 0.01f), kLevelDefault));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{l.pan, 1}, String("Pan ") + l.pan,
                                                         NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    }
    for (const auto& f : kFxDefs)
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{f.id, 1}, f.id,
                                                         NormalisableRange<float>(0.0f, 1.0f, 0.01f), f.def));
    return layout;
}

EpinoxProcessor::EpinoxProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "EPINOX_MIDI_STATE", createLayout()) {
    watcher_ = std::make_unique<ParamWatcher>(*this);
    for (std::size_t i = 0; i < 7; ++i) {
        ccParams_[i] = apvts.getRawParameterValue(kLayerDefs[i].level);
        ccParams_[7 + i] = apvts.getRawParameterValue(kLayerDefs[i].pan);
        lastCc_[i] = juce::roundToInt(kLevelDefault * 127.0f);
        lastCc_[7 + i] = juce::roundToInt(0.5f * 127.0f);
    }
    for (std::size_t i = 0; i < 4; ++i) {
        ccParams_[14 + i] = apvts.getRawParameterValue(kFxDefs[i].id);
        lastCc_[14 + i] = juce::roundToInt(kFxDefs[i].def * 127.0f);
    }
    epinox_log::write("processador criado");
    regenerate();
    startTimerHz(20);
}

EpinoxProcessor::~EpinoxProcessor() {
    epinox_log::write("processador destruido");
    stopTimer();
    watcher_.reset();
}

epinox::gen::GenParams EpinoxProcessor::currentParams() const {
    epinox::gen::GenParams p;
    const int key = juce::roundToInt(apvts.getRawParameterValue(id::key)->load());
    const int scale = juce::roundToInt(apvts.getRawParameterValue(id::scale)->load());
    const int barsIdx = juce::roundToInt(apvts.getRawParameterValue(id::bars)->load());
    p.scale = epinox::theory::Scale(key, juce::jlimit(0, kBuiltinScales - 1, scale));
    p.bars = kBarOptions[juce::jlimit(0, 6, barsIdx)];
    p.beatsPerBar = 4;
    p.density = apvts.getRawParameterValue(id::density)->load();
    p.variation = apvts.getRawParameterValue(id::variation)->load();
    p.swing = apvts.getRawParameterValue(id::swing)->load();
    p.octave = juce::roundToInt(apvts.getRawParameterValue(id::octave)->load());
    p.seed = static_cast<std::uint64_t>(juce::roundToInt(apvts.getRawParameterValue(id::seed)->load()));
    p.arpDirection = static_cast<epinox::gen::ArpDirection>(
        juce::jlimit(0, 3, juce::roundToInt(apvts.getRawParameterValue(id::arpDir)->load())));
    p.arpOctaves = juce::jlimit(1, 3, juce::roundToInt(apvts.getRawParameterValue(id::arpOcts)->load()));
    p.genre = static_cast<epinox::gen::Genre>(juce::jlimit(
        0, epinox::gen::kGenreCount - 1, juce::roundToInt(apvts.getRawParameterValue(id::genre)->load())));
    p.breath = apvts.getRawParameterValue(id::breath)->load();
    p.tension = apvts.getRawParameterValue(id::tension)->load();
    p.groove = apvts.getRawParameterValue(id::groove)->load();
    p.evolve = apvts.getRawParameterValue(id::evolve)->load();
    p.lockHarmony = apvts.getRawParameterValue(id::lockHarmony)->load() > 0.5f;
    p.harmonySeed = static_cast<std::uint64_t>(juce::roundToInt(apvts.getRawParameterValue(id::harmonySeed)->load()));
    p.mood = static_cast<epinox::gen::Mood>(juce::jlimit(0, 2, juce::roundToInt(apvts.getRawParameterValue(id::mood)->load())));
    p.complexity = apvts.getRawParameterValue(id::complexity)->load();
    p.humanize = apvts.getRawParameterValue(id::humanize)->load();
    p.leadSequenced = apvts.getRawParameterValue(id::leadSeq)->load() > 0.5f;
    p.bassFollowsHarmony = apvts.getRawParameterValue(id::bassFollow)->load() > 0.5f;
    p.arrange = apvts.getRawParameterValue(id::arrange)->load() > 0.5f;
    return p;
}

void EpinoxProcessor::regenerate() {
    dirty_ = false;
    try {
    const auto p = currentParams();
    const bool withLead = apvts.getRawParameterValue(id::leadOn)->load() > 0.5f;
    const bool withArp = apvts.getRawParameterValue(id::arpOn)->load() > 0.5f;
    const bool withChords = apvts.getRawParameterValue(id::chordsOn)->load() > 0.5f;
    const bool withPads = apvts.getRawParameterValue(id::padsOn)->load() > 0.5f;
    const bool withDrums = apvts.getRawParameterValue(id::drumsOn)->load() > 0.5f;
    const bool withBass = apvts.getRawParameterValue(id::bassOn)->load() > 0.5f;
    const bool withSub = apvts.getRawParameterValue(id::subOn)->load() > 0.5f;
    auto comp = epinox::gen::generateComposition(p, lastBpm_.load(), withLead, withArp, withChords, withPads, withBass, withSub, withDrums);
    {
        const juce::SpinLock::ScopedLockType sl(lock_);
        comp_ = std::move(comp);
        loopBeats_ = static_cast<double>(p.bars * p.beatsPerBar);
    }
    flushPending_ = true;
    ++generation_;
    } catch (const std::exception& e) {  // nunca deixa uma excecao atravessar para o host: mantem a composicao anterior
        epinox_log::write(juce::String("ERRO em regenerate: ") + e.what());
    } catch (...) {
        epinox_log::write("ERRO em regenerate (desconhecido)");
    }
}

void EpinoxProcessor::randomizeSeed() {
    if (auto* prm = apvts.getParameter(id::seed)) {
        const int value = juce::Random::getSystemRandom().nextInt(10000);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost(prm->convertTo0to1(static_cast<float>(value)));
        prm->endChangeGesture();
    }
}

namespace {
void setPlain(juce::AudioProcessorValueTreeState& s, const char* pid, float plain) {
    if (auto* prm = s.getParameter(pid)) {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost(prm->convertTo0to1(plain));
        prm->endChangeGesture();
    }
}
}  // namespace

// SMART VARIATION: mantem os acordes (trava a progressao na seed atual) e sorteia padroes novos.
void EpinoxProcessor::smartVariation() {
    const auto v = epinox::gen::smartVariation(currentParams(), juce::Random::getSystemRandom().nextInt(100000) + 1);
    setPlain(apvts, id::harmonySeed, static_cast<float>(v.harmonySeed));
    setPlain(apvts, id::lockHarmony, 1.0f);
    setPlain(apvts, id::seed, static_cast<float>(v.seed));
}

// Aplica no plugin um conjunto de parametros gerado pelo core.
static void writeParams(juce::AudioProcessorValueTreeState& s, const epinox::gen::GenParams& g, bool withKeyAndSeed) {
    if (withKeyAndSeed) {
        setPlain(s, id::key, static_cast<float>(g.scale.root()));
        setPlain(s, id::seed, static_cast<float>(g.seed));
    }
    setPlain(s, id::scale, static_cast<float>(g.scale.id()));
    setPlain(s, id::density, static_cast<float>(g.density));
    setPlain(s, id::variation, static_cast<float>(g.variation));
    setPlain(s, id::swing, static_cast<float>(g.swing));
    setPlain(s, id::arpDir, static_cast<float>(static_cast<int>(g.arpDirection)));
    setPlain(s, id::arpOcts, static_cast<float>(g.arpOctaves));
    setPlain(s, id::leadSeq, g.leadSequenced ? 1.0f : 0.0f);
    setPlain(s, id::bassFollow, g.bassFollowsHarmony ? 1.0f : 0.0f);
}

void EpinoxProcessor::randomizeAll() {
    epinox::Rng rng(static_cast<std::uint64_t>(juce::Random::getSystemRandom().nextInt64()));
    const auto cur = currentParams();
    writeParams(apvts, epinox::gen::randomizeParams(cur, cur.genre, rng), true);  // breath e oitavas ficam como estao
}

// PRESET de fabrica: aplica vertente, tonalidade, escala, tamanho, clima e todos os controles do preset.
void EpinoxProcessor::applyFactoryPreset(int index) {
    const auto& f = epinox::gen::factoryPreset(index);
    const auto p = epinox::gen::applyFactoryPreset(currentParams(), index);
    setPlain(apvts, id::genre, static_cast<float>(static_cast<int>(p.genre)));
    writeParams(apvts, p, false);  // tonalidade e seed ficam; a tonalidade do preset e gravada abaixo
    setPlain(apvts, id::key, static_cast<float>(p.scale.root()));
    int barsIdx = 0;
    for (int i = 0; i < 7; ++i) if (kBarOptions[i] == p.bars) barsIdx = i;
    setPlain(apvts, id::bars, static_cast<float>(barsIdx));
    setPlain(apvts, id::tension, static_cast<float>(p.tension));
    setPlain(apvts, id::mood, static_cast<float>(static_cast<int>(p.mood)));
    setPlain(apvts, id::complexity, static_cast<float>(p.complexity));
    setPlain(apvts, id::groove, static_cast<float>(p.groove));
    setPlain(apvts, id::humanize, static_cast<float>(p.humanize));
    setPlain(apvts, id::evolve, static_cast<float>(p.evolve));
    setPlain(apvts, id::arrange, p.arrange ? 1.0f : 0.0f);
    setPlain(apvts, id::lockHarmony, 0.0f);
    setPlain(apvts, id::drumsOn, f.drums ? 1.0f : 0.0f);
}

void EpinoxProcessor::selectGenre(int genreIndex) {
    const auto g = static_cast<epinox::gen::Genre>(juce::jlimit(0, epinox::gen::kGenreCount - 1, genreIndex));
    setPlain(apvts, id::genre, static_cast<float>(static_cast<int>(g)));
    writeParams(apvts, epinox::gen::genreDefaults(currentParams(), g), false);  // mantem tonalidade e seed
}

void EpinoxProcessor::timerCallback() {
    if (blockLogged_.exchange(true) == false && !firstBlock_.load()) epinox_log::write("primeiro processBlock executado");
    if (errorPending_.exchange(false)) epinox_log::write("ERRO capturado em processBlock");
    if (dirty_.load()) regenerate();
}

epinox::midi::Composition EpinoxProcessor::snapshot() const {
    const juce::SpinLock::ScopedLockType sl(lock_);
    return comp_;
}

bool EpinoxProcessor::writeMidiFile(const juce::File& file) const {
    auto comp = snapshot();
    comp.bpm = std::clamp(lastBpm_.load(), 20.0, 400.0);
    try {
        const auto bytes = epinox::midi::toSmf(comp);
        file.getParentDirectory().createDirectory();
        return file.replaceWithData(bytes.data(), bytes.size());
    } catch (const std::exception&) {
        return false;
    }
}

juce::String EpinoxProcessor::describePattern() const {
    const auto p = currentParams();
    return juce::String(epinox::gen::genreProfile(p.genre).name) + " " + kKeyNames[p.scale.root()] + " " + p.scale.def().name + "  |  " + juce::String(p.bars) +
           " bars  |  seed " + juce::String(static_cast<int>(p.seed));
}

void EpinoxProcessor::prepareToPlay(double sr, int block) {
    epinox_log::write("prepareToPlay sr=" + juce::String(sr) + " bloco=" + juce::String(block));
    events_.reserve(65536);
    for (auto& ch : sounding_) ch.fill(false);
    lastEndPpq_ = -1.0;
    wasPlaying_ = false;
}

bool EpinoxProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

// Nivel (CC7) e pan (CC10) por camada e efeitos globais (CC91/94/93/74 em todas as camadas): so quando o valor muda.
void EpinoxProcessor::sendControllerChanges(juce::MidiBuffer& midi) {
    for (std::size_t i = 0; i < 18; ++i) {
        const int v = juce::jlimit(0, 127, juce::roundToInt(ccParams_[i]->load() * 127.0f));
        if (v == lastCc_[i]) continue;
        lastCc_[i] = v;
        if (i < 14) {
            const auto& l = kLayerDefs[i % 7];
            midi.addEvent(juce::MidiMessage::controllerEvent(l.channel + 1, i < 7 ? 7 : 10, v), 0);
        } else {
            for (const auto& l : kLayerDefs) midi.addEvent(juce::MidiMessage::controllerEvent(l.channel + 1, kFxDefs[i - 14].cc, v), 0);
        }
    }
}

void EpinoxProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    firstBlock_ = false;
    try {
        processBlockImpl(buffer, midi);
    } catch (...) {  // nunca deixa uma excecao atravessar para o host
        midi.clear();
        errorPending_ = true;
    }
}

void EpinoxProcessor::processBlockImpl(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    buffer.clear();   // o plugin nao gera audio
    midi.clear();     // e um gerador: nao repassa a entrada
    sendControllerChanges(midi);
    lastBlockMs_ = juce::Time::getMillisecondCounter();

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0) return;
    auto releaseAll = [this, &midi]() {
        for (int ch = 0; ch < 16; ++ch)
            for (int n = 0; n < 128; ++n)
                if (sounding_[static_cast<std::size_t>(ch)][static_cast<std::size_t>(n)]) {
                    midi.addEvent(juce::MidiMessage::noteOff(ch + 1, n), 0);
                    sounding_[static_cast<std::size_t>(ch)][static_cast<std::size_t>(n)] = false;
                }
    };

    bool playing = false;
    double ppq = 0.0, bpm = 0.0;
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            playing = pos->getIsPlaying();
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q; else playing = false;
        }
    }
    if (bpm > 0.0) lastBpm_ = bpm; else bpm = lastBpm_.load();
    playPpq_ = playing ? ppq : -1.0;

    if (!playing) {
        if (wasPlaying_) releaseAll();
        wasPlaying_ = false;
        lastEndPpq_ = -1.0;
        return;
    }

    const double sr = getSampleRate();
    if (sr <= 0.0 || bpm <= 0.0) return;
    const double beatsPerSample = bpm / 60.0 / sr;
    const double p0 = ppq;
    const double p1 = p0 + numSamples * beatsPerSample;

    // salto de transporte (loop do host, reposicionamento): silencia o que estava soando
    if (wasPlaying_ && lastEndPpq_ >= 0.0 && std::abs(p0 - lastEndPpq_) > 1e-3) releaseAll();
    wasPlaying_ = true;
    lastEndPpq_ = p1;
    if (flushPending_.exchange(false)) releaseAll();  // composicao trocada: solta o que ainda soava do padrao antigo

    const juce::SpinLock::ScopedTryLockType tl(lock_);
    if (!tl.isLocked()) return;  // a composicao esta sendo trocada; pula este bloco
    const double loop = loopBeats_;
    if (loop <= 0.0) return;

    const auto toSample = [&](double beat) {
        return juce::jlimit(0, numSamples - 1, static_cast<int>((beat - p0) / beatsPerSample));
    };
    if (p1 <= 0.0) return;  // pre-roll do host: nada a tocar ainda
    // eventos do bloco em ordem de tempo (off antes de on): ver Playback.h
    epinox::playback::collect(comp_, loop, p0, p1, events_);
    epinox::playback::resolve(events_, sounding_, [&](const epinox::playback::Event& e) {
        if (e.isOn)
            midi.addEvent(juce::MidiMessage::noteOn(e.channel + 1, e.pitch, static_cast<juce::uint8>(e.velocity)),
                          toSample(e.beat));
        else
            midi.addEvent(juce::MidiMessage::noteOff(e.channel + 1, e.pitch), toSample(e.beat));
    });
}

juce::AudioProcessorEditor* EpinoxProcessor::createEditor() {
    epinox_log::write("createEditor");
    return new EpinoxEditor(*this);
}

void EpinoxProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto xml = apvts.copyState().createXml()) {
        xml->setAttribute("uiZoom", uiZoom_.load());
        copyXmlToBinary(*xml, destData);
    }
}

void EpinoxProcessor::setStateInformation(const void* data, int sizeInBytes) {
    try {
        if (auto xml = getXmlFromBinary(data, sizeInBytes))
            if (xml->hasTagName(apvts.state.getType())) {
                uiZoom_ = xml->getIntAttribute("uiZoom", 0);
                xml->removeAttribute("uiZoom");
                apvts.replaceState(juce::ValueTree::fromXml(*xml));
            }
    } catch (...) {
        epinox_log::write("ERRO em setStateInformation");
    }
    regenerate();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EpinoxProcessor(); }
