#include "PluginEditor.h"
#include "EpinoxLog.h"

#include <BinaryData.h>

#include "EpinoxBrand.h"

#include <algorithm>
#include <cmath>

#include "epinox/Arrangement.h"
#include "epinox/Batch.h"

namespace {
// ---- paleta (verde neon sobre preto, como o mockup)
const juce::Colour kBg(0xff06080a), kNeon(0xff39ff6a), kMint(0xff3dffb0), kDim(0xff86998a), kText(0xffe6f0e8);
const juce::Colour kGold(0xffffc83d);

juce::Font fontOf(float h, int style = juce::Font::plain) { return juce::Font(juce::FontOptions(h, style)); }
juce::String T(const char* utf8) { return juce::String::fromUTF8(utf8); }  // textos em portugues (UTF-8)

// cor de cada camada (mesma ordem de kLayerDefs: lead, acordes, baixo, sub, arp, pads, percussao)
const juce::Colour kLayerColours[7] = {juce::Colour(0xff39ff6a), juce::Colour(0xff4da6ff), juce::Colour(0xffb36bff),
                                       juce::Colour(0xff00c2a8), juce::Colour(0xffffa21f), juce::Colour(0xffff6fae),
                                       juce::Colour(0xffffd54a)};

juce::Colour trackColour(const std::string& name) {
    if (name == "Lead") return kLayerColours[0];
    if (name == "Chords") return kLayerColours[1];
    if (name == "Bass") return kLayerColours[2];
    if (name == "Sub Bass") return kLayerColours[3];
    if (name == "Arp") return kLayerColours[4];
    if (name == "Pads") return kLayerColours[5];
    return kLayerColours[6];
}

// contorno com brilho
void glowRRect(juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c, float width, float strength = 1.0f) {
    for (int i = 3; i >= 1; --i) {
        g.setColour(c.withAlpha(0.05f * strength * static_cast<float>(4 - i)));
        g.drawRoundedRectangle(r.expanded(static_cast<float>(i) * 1.6f), radius + static_cast<float>(i) * 1.6f, 1.6f);
    }
    g.setColour(c.withAlpha(0.75f));
    g.drawRoundedRectangle(r, radius, width);
}

// painel de vidro escuro com borda verde e brilho
void glassPanel(juce::Graphics& g, juce::Rectangle<float> r, float radius, float glow = 1.0f) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xe0102016), r.getX(), r.getY(), juce::Colour(0xf0040806), r.getX(),
                                           r.getBottom(), false));
    g.fillRoundedRectangle(r, radius);
    g.setColour(juce::Colours::white.withAlpha(0.05f));
    g.drawHorizontalLine(static_cast<int>(r.getY() + 1.5f), r.getX() + radius * 0.6f, r.getRight() - radius * 0.6f);
    glowRRect(g, r.reduced(0.5f), radius, kNeon.withAlpha(0.55f), 1.1f, glow);
}

void glowDot(juce::Graphics& g, juce::Point<float> c, float rad, juce::Colour col, bool filled) {
    if (filled) {
        for (int i = 3; i >= 1; --i) {
            g.setColour(col.withAlpha(0.10f * static_cast<float>(4 - i)));
            g.fillEllipse(c.x - rad - static_cast<float>(i) * 2.0f, c.y - rad - static_cast<float>(i) * 2.0f,
                          (rad + static_cast<float>(i) * 2.0f) * 2.0f, (rad + static_cast<float>(i) * 2.0f) * 2.0f);
        }
        g.setColour(col);
        g.fillEllipse(c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.45f));
        g.fillEllipse(c.x - rad * 0.55f, c.y - rad * 0.65f, rad * 0.7f, rad * 0.7f);
    } else {
        g.setColour(col.withAlpha(0.55f));
        g.drawEllipse(c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f, 1.4f);
    }
}

// ---- icones de linha
enum Icon { IWave, IGrid, IDiamond, IDrum, ILayers, IGear, IDownload, IStar, INote, IScale, IClock, IBars, ICube, IEye };

void drawIcon(juce::Graphics& g, int kind, juce::Rectangle<float> r, juce::Colour c, float sc) {
    g.setColour(c);
    const float t = std::max(1.2f, 1.6f * sc);
    const float cx = r.getCentreX(), cy = r.getCentreY();
    const float u = std::min(r.getWidth(), r.getHeight()) * 0.5f;
    juce::Path p;
    switch (kind) {
        case IWave: {
            const float hs[7] = {0.25f, 0.6f, 0.95f, 0.5f, 0.8f, 0.4f, 0.2f};
            for (int i = 0; i < 7; ++i) {
                const float x = cx + static_cast<float>(i - 3) * u * 0.3f, h = hs[i] * u;
                g.drawLine(x, cy - h, x, cy + h, t);
            }
            break;
        }
        case IGrid: {
            auto b = r.withSizeKeepingCentre(u * 1.5f, u * 1.7f);
            g.drawRoundedRectangle(b, u * 0.15f, t);
            g.drawLine(b.getX() + b.getWidth() * 0.38f, b.getY(), b.getX() + b.getWidth() * 0.38f, b.getBottom(), t);
            g.drawLine(b.getX(), b.getY() + b.getHeight() * 0.34f, b.getRight(), b.getY() + b.getHeight() * 0.34f, t);
            g.drawLine(b.getX() + b.getWidth() * 0.38f, b.getY() + b.getHeight() * 0.67f, b.getRight(),
                       b.getY() + b.getHeight() * 0.67f, t);
            break;
        }
        case IDiamond: {
            p.startNewSubPath(cx, cy - u * 0.95f);
            p.lineTo(cx + u * 0.95f, cy);
            p.lineTo(cx, cy + u * 0.95f);
            p.lineTo(cx - u * 0.95f, cy);
            p.closeSubPath();
            g.strokePath(p, juce::PathStrokeType(t, juce::PathStrokeType::curved));
            g.drawLine(cx, cy - u * 0.5f, cx, cy + u * 0.5f, t);
            g.drawLine(cx - u * 0.5f, cy, cx + u * 0.5f, cy, t);
            break;
        }
        case IDrum: {
            g.drawEllipse(cx - u * 0.85f, cy - u * 0.45f, u * 1.7f, u * 0.9f, t);
            g.drawLine(cx - u * 0.85f, cy, cx - u * 0.85f, cy + u * 0.6f, t);
            g.drawLine(cx + u * 0.85f, cy, cx + u * 0.85f, cy + u * 0.6f, t);
            g.drawLine(cx - u * 0.5f, cy - u * 0.9f, cx + u * 0.1f, cy - u * 0.2f, t);
            g.drawLine(cx + u * 0.5f, cy - u * 0.9f, cx - u * 0.1f, cy - u * 0.2f, t);
            break;
        }
        case ILayers: {
            for (int i = 0; i < 3; ++i) {
                const float y = cy + static_cast<float>(i - 1) * u * 0.55f;
                juce::Path d;
                d.startNewSubPath(cx - u * 0.95f, y);
                d.lineTo(cx, y - u * 0.4f);
                d.lineTo(cx + u * 0.95f, y);
                d.lineTo(cx, y + u * 0.4f);
                d.closeSubPath();
                g.strokePath(d, juce::PathStrokeType(t));
            }
            break;
        }
        case IGear: {
            g.drawEllipse(cx - u * 0.38f, cy - u * 0.38f, u * 0.76f, u * 0.76f, t);
            for (int i = 0; i < 8; ++i) {
                const float a = static_cast<float>(i) * juce::MathConstants<float>::pi / 4.0f;
                g.drawLine(cx + std::cos(a) * u * 0.62f, cy + std::sin(a) * u * 0.62f, cx + std::cos(a) * u * 0.92f,
                           cy + std::sin(a) * u * 0.92f, t * 1.5f);
            }
            g.drawEllipse(cx - u * 0.62f, cy - u * 0.62f, u * 1.24f, u * 1.24f, t);
            break;
        }
        case IDownload: {
            g.drawLine(cx, cy - u * 0.9f, cx, cy + u * 0.3f, t * 1.2f);
            p.startNewSubPath(cx - u * 0.45f, cy - u * 0.15f);
            p.lineTo(cx, cy + u * 0.4f);
            p.lineTo(cx + u * 0.45f, cy - u * 0.15f);
            g.strokePath(p, juce::PathStrokeType(t * 1.2f, juce::PathStrokeType::curved));
            g.drawLine(cx - u * 0.9f, cy + u * 0.85f, cx + u * 0.9f, cy + u * 0.85f, t * 1.2f);
            g.drawLine(cx - u * 0.9f, cy + u * 0.4f, cx - u * 0.9f, cy + u * 0.85f, t * 1.2f);
            g.drawLine(cx + u * 0.9f, cy + u * 0.4f, cx + u * 0.9f, cy + u * 0.85f, t * 1.2f);
            break;
        }
        case IStar: {
            p.addStar({cx, cy + u * 0.05f}, 5, u * 0.42f, u * 0.98f, -juce::MathConstants<float>::halfPi);
            g.fillPath(p);
            break;
        }
        case INote: {
            g.drawLine(cx + u * 0.3f, cy - u * 0.85f, cx + u * 0.3f, cy + u * 0.5f, t * 1.2f);
            g.drawLine(cx + u * 0.3f, cy - u * 0.85f, cx + u * 0.85f, cy - u * 0.55f, t * 1.2f);
            g.fillEllipse(cx - u * 0.5f, cy + u * 0.25f, u * 0.95f, u * 0.7f);
            break;
        }
        case IScale: {
            auto b = r.withSizeKeepingCentre(u * 1.7f, u * 1.7f);
            g.drawRoundedRectangle(b, u * 0.12f, t);
            for (int i = 1; i < 4; ++i) {
                const float y = b.getY() + b.getHeight() * static_cast<float>(i) / 4.0f;
                g.drawLine(b.getX(), y, b.getRight(), y, t * 0.8f);
            }
            g.drawLine(cx, b.getY(), cx, b.getBottom(), t * 0.8f);
            g.fillRect(b.getX() + b.getWidth() * 0.12f, b.getY() + b.getHeight() * 0.3f, b.getWidth() * 0.3f, b.getHeight() * 0.12f);
            break;
        }
        case IClock: {
            g.drawEllipse(cx - u * 0.85f, cy - u * 0.85f, u * 1.7f, u * 1.7f, t);
            g.drawLine(cx, cy, cx, cy - u * 0.55f, t);
            g.drawLine(cx, cy, cx + u * 0.4f, cy + u * 0.2f, t);
            g.drawLine(cx - u * 0.2f, cy - u * 1.05f, cx + u * 0.2f, cy - u * 1.05f, t);
            break;
        }
        case IBars: {
            const float hs[4] = {0.45f, 0.7f, 0.95f, 0.6f};
            for (int i = 0; i < 4; ++i) {
                const float x = cx + static_cast<float>(i - 1) * u * 0.5f - u * 0.25f;
                g.fillRect(x, cy + u * 0.9f - hs[i] * u * 1.8f, u * 0.32f, hs[i] * u * 1.8f);
            }
            break;
        }
        case ICube: {
            p.startNewSubPath(cx, cy - u * 0.95f);
            p.lineTo(cx + u * 0.85f, cy - u * 0.45f);
            p.lineTo(cx + u * 0.85f, cy + u * 0.5f);
            p.lineTo(cx, cy + u * 0.95f);
            p.lineTo(cx - u * 0.85f, cy + u * 0.5f);
            p.lineTo(cx - u * 0.85f, cy - u * 0.45f);
            p.closeSubPath();
            g.strokePath(p, juce::PathStrokeType(t));
            g.drawLine(cx - u * 0.85f, cy - u * 0.45f, cx, cy, t);
            g.drawLine(cx + u * 0.85f, cy - u * 0.45f, cx, cy, t);
            g.drawLine(cx, cy, cx, cy + u * 0.95f, t);
            break;
        }
        case IEye: {
            p.startNewSubPath(cx - u, cy);
            p.quadraticTo(cx, cy - u * 1.1f, cx + u, cy);
            p.quadraticTo(cx, cy + u * 1.1f, cx - u, cy);
            g.strokePath(p, juce::PathStrokeType(t));
            g.fillEllipse(cx - u * 0.28f, cy - u * 0.28f, u * 0.56f, u * 0.56f);
            break;
        }
        default: break;
    }
}

void drawChevronArrow(juce::Graphics& g, juce::Rectangle<float> r, bool left, juce::Colour c, float sc) {
    juce::Path p;
    const float s = r.getHeight() * 0.28f, cx = r.getCentreX(), cy = r.getCentreY();
    if (left) { p.startNewSubPath(cx + s * 0.5f, cy - s); p.lineTo(cx - s * 0.5f, cy); p.lineTo(cx + s * 0.5f, cy + s); }
    else      { p.startNewSubPath(cx - s * 0.5f, cy - s); p.lineTo(cx + s * 0.5f, cy); p.lineTo(cx - s * 0.5f, cy + s); }
    g.setColour(c);
    g.strokePath(p, juce::PathStrokeType(std::max(1.4f, 2.0f * sc), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::String noteName(int pitch) {
    static const char* n[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return juce::String(n[pitch % 12]) + juce::String(pitch / 12 - 1);
}
bool isBlackKey(int pitch) {
    const int k = pitch % 12;
    return k == 1 || k == 3 || k == 6 || k == 8 || k == 10;
}

// arte de cada estilo (procedural): ceu, planeta com anel e montanhas
void drawGenreArt(juce::Graphics& g, juce::Rectangle<float> r, int genre) {
    struct Pal { juce::uint32 top, bottom, planet; };
    static const Pal pal[9] = {{0xff1a1a2e, 0xff3d3d6b, 0xff9a9ac0}, {0xff0b0a2a, 0xff5b2ea6, 0xff7ad0ff},
                               {0xff2a0a1a, 0xffff7a4a, 0xffffd29a}, {0xff3a1005, 0xffe8a030, 0xffffe08a},
                               {0xff03121f, 0xff0d6c7c, 0xff6fe6d8}, {0xff2a1205, 0xffb5541c, 0xffe8b070},
                               {0xff06240f, 0xffd7a21a, 0xff6fe68a}, {0xff101010, 0xff6a6a6a, 0xffe6e6e6},
                               {0xff050a2a, 0xffd22ad2, 0xff5ffcff}};
    const auto& pl = pal[juce::jlimit(0, 8, genre)];
    juce::Path clip;
    clip.addRoundedRectangle(r, r.getHeight() * 0.12f);
    g.saveState();
    g.reduceClipRegion(clip);
    g.setGradientFill(juce::ColourGradient(juce::Colour(pl.top), r.getX(), r.getY(), juce::Colour(pl.bottom), r.getX(), r.getBottom(), false));
    g.fillRect(r);
    for (int i = 0; i < 18; ++i) {  // estrelas (deterministicas)
        const unsigned h = static_cast<unsigned>(i * 2654435761u + static_cast<unsigned>(genre) * 40503u);
        const float x = r.getX() + static_cast<float>(h % 997u) / 997.0f * r.getWidth();
        const float y = r.getY() + static_cast<float>((h >> 10) % 613u) / 613.0f * r.getHeight() * 0.7f;
        g.setColour(juce::Colours::white.withAlpha(0.25f + 0.5f * static_cast<float>((h >> 20) % 7u) / 7.0f));
        g.fillEllipse(x, y, 1.6f, 1.6f);
    }
    const auto pc = juce::Point<float>(r.getX() + r.getWidth() * 0.66f, r.getY() + r.getHeight() * 0.42f);
    const float pr = r.getHeight() * 0.27f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(pl.planet).brighter(0.3f), pc.x - pr * 0.4f, pc.y - pr * 0.4f,
                                           juce::Colour(pl.planet).darker(0.8f), pc.x + pr, pc.y + pr, true));
    g.fillEllipse(pc.x - pr, pc.y - pr, pr * 2.0f, pr * 2.0f);
    g.setColour(juce::Colour(pl.planet).withAlpha(0.7f));
    g.drawEllipse(pc.x - pr * 1.7f, pc.y - pr * 0.35f, pr * 3.4f, pr * 0.7f, 1.2f);
    juce::Path m;  // montanhas
    m.startNewSubPath(r.getX(), r.getBottom());
    m.lineTo(r.getX(), r.getY() + r.getHeight() * 0.8f);
    m.lineTo(r.getX() + r.getWidth() * 0.18f, r.getY() + r.getHeight() * 0.58f);
    m.lineTo(r.getX() + r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.78f);
    m.lineTo(r.getX() + r.getWidth() * 0.45f, r.getY() + r.getHeight() * 0.64f);
    m.lineTo(r.getX() + r.getWidth() * 0.62f, r.getY() + r.getHeight() * 0.85f);
    m.lineTo(r.getRight(), r.getY() + r.getHeight() * 0.7f);
    m.lineTo(r.getRight(), r.getBottom());
    m.closeSubPath();
    g.setColour(juce::Colours::black.withAlpha(0.85f));
    g.fillPath(m);
    g.restoreState();
    g.setColour(kNeon.withAlpha(0.5f));
    g.drawRoundedRectangle(r.reduced(0.5f), r.getHeight() * 0.12f, 1.0f);
}

const char* const kGenreDesc[9] = {
    "Hipnótico, industrial e direto para a pista.", "Atmosférico, emocional, progressivo.",
    "Evolução lenta, camadas e clima de viagem.",   "Groove clássico, swing e calor de pista.",
    "Acordes suaves, baixo quente e noturno.",      "Percussão ritual, repetição e transe.",
    "Ritmo orgânico, vocal e percussão africana.",  "Espaço, detalhes sutis e groove seco.",
    "Melodias épicas, arpejos e tensão crescente."};
}  // namespace

// ---------------------------------------------------------------- look & feel
class EpinoxEditor::Look final : public juce::LookAndFeel_V4 {
public:
    float scale = 1.0f;

    Look() {
        setColour(juce::ComboBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        setColour(juce::ComboBox::textColourId, kText);
        setColour(juce::ComboBox::arrowColourId, kNeon);
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff0b130e));
        setColour(juce::PopupMenu::textColourId, kText);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, kNeon.withAlpha(0.28f));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::Slider::thumbColourId, kNeon);
        setColour(juce::Slider::trackColourId, kNeon);
        setColour(juce::Slider::textBoxTextColourId, kText);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::Label::textColourId, kDim);
        setColour(juce::TextButton::textColourOffId, kText);
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }

    juce::Font getLabelFont(juce::Label&) override { return fontOf(12.0f * scale); }
    juce::Font getComboBoxFont(juce::ComboBox& b) override {
        const float u = static_cast<float>(b.getProperties().getWithDefault("fontU", 15.0));
        return fontOf(u * scale, b.getProperties().getWithDefault("bold", false) ? juce::Font::bold : juce::Font::plain);
    }
    juce::Font getPopupMenuFont() override { return fontOf(14.0f); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return fontOf(14.0f * scale, juce::Font::bold); }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override {
        label.setBounds(2, 0, std::max(4, box.getWidth() - static_cast<int>(22.0f * scale)), box.getHeight());
        label.setFont(getComboBoxFont(box));
    }

    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override {
        const auto r = juce::Rectangle<float>(0, 0, static_cast<float>(w), static_cast<float>(h));
        if (box.getProperties().getWithDefault("boxed", false)) {
            g.setColour(juce::Colour(0xff070d09));
            g.fillRoundedRectangle(r.reduced(0.5f), 7.0f * scale);
            g.setColour(kNeon.withAlpha(box.isMouseOver() ? 0.8f : 0.45f));
            g.drawRoundedRectangle(r.reduced(0.5f), 7.0f * scale, 1.0f);
        } else if (box.isMouseOver()) {
            g.setColour(kNeon.withAlpha(0.08f));
            g.fillRoundedRectangle(r, 6.0f * scale);
        }
        juce::Path p;
        const float cx = r.getRight() - 11.0f * scale, cy = r.getCentreY(), s = 4.2f * scale;
        p.startNewSubPath(cx - s, cy - s * 0.5f);
        p.lineTo(cx, cy + s * 0.5f);
        p.lineTo(cx + s, cy - s * 0.5f);
        g.setColour(kNeon);
        g.strokePath(p, juce::PathStrokeType(std::max(1.4f, 1.8f * scale), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle,
                          juce::Slider&) override {
        const float cy = static_cast<float>(y) + static_cast<float>(h) * 0.5f;
        const float thick = std::max(2.0f, 3.0f * scale), rad = std::max(4.0f, 6.0f * scale);
        const float left = static_cast<float>(x) + rad, right = static_cast<float>(x + w) - rad;
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.fillRoundedRectangle(left, cy - thick * 0.5f, right - left, thick, thick * 0.5f);
        const float px = juce::jlimit(left, right, pos);
        for (int i = 3; i >= 1; --i) {
            g.setColour(kNeon.withAlpha(0.07f * static_cast<float>(4 - i)));
            g.fillRoundedRectangle(left, cy - thick * 0.5f - static_cast<float>(i), px - left, thick + static_cast<float>(i) * 2.0f, thick);
        }
        g.setColour(kNeon);
        g.fillRoundedRectangle(left, cy - thick * 0.5f, px - left, thick, thick * 0.5f);
        glowDot(g, {px, cy}, rad, kNeon, true);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
        const float size = static_cast<float>(std::min(w, h));
        const auto c = juce::Point<float>(static_cast<float>(x) + static_cast<float>(w) * 0.5f, static_cast<float>(y) + static_cast<float>(h) * 0.5f);
        const float rad = size * 0.5f - 2.0f;
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff14201a), c.x, c.y - rad, juce::Colour(0xff050907), c.x, c.y + rad, false));
        g.fillEllipse(c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f);
        const float ar = rad - 2.0f * scale;
        const float thick = std::max(1.6f, 2.4f * scale);
        juce::Path track, val;
        track.addCentredArc(c.x, c.y, ar, ar, 0.0f, a0, a1, true);
        g.setColour(juce::Colours::white.withAlpha(0.2f));
        g.strokePath(track, juce::PathStrokeType(thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float ang = a0 + pos * (a1 - a0);
        val.addCentredArc(c.x, c.y, ar, ar, 0.0f, a0, ang, true);
        g.setColour(kNeon.withAlpha(0.25f));
        g.strokePath(val, juce::PathStrokeType(thick * 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(kNeon);
        g.strokePath(val, juce::PathStrokeType(thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(kText);
        g.drawLine(c.x + std::sin(ang) * rad * 0.18f, c.y - std::cos(ang) * rad * 0.18f, c.x + std::sin(ang) * rad * 0.62f,
                   c.y - std::cos(ang) * rad * 0.62f, std::max(1.4f, 2.0f * scale));
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(1.0f);
        const float rad = 9.0f * scale;
        if (b.getToggleState()) {
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1fbf55), r.getX(), r.getY(), juce::Colour(0xff0b5a28), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, rad);
            glowRRect(g, r, rad, kNeon, 1.3f, 1.6f);
        } else {
            g.setGradientFill(juce::ColourGradient(juce::Colour(down ? 0xff12301c : 0xff0e1a13), r.getX(), r.getY(), juce::Colour(0xff060b08), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, rad);
            g.setColour(kNeon.withAlpha(over ? 0.6f : 0.28f));
            g.drawRoundedRectangle(r, rad, 1.0f);
        }
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override {
        const auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const auto lc = b.getProperties().getWithDefault("layer", -1);
        if (static_cast<int>(lc) >= 0) {  // camada: bolinha com brilho + nome
            const auto col = kLayerColours[juce::jlimit(0, 6, static_cast<int>(lc))];
            const float rad = 8.0f * scale;
            glowDot(g, {r.getX() + rad + 2.0f, r.getCentreY()}, rad, col, on);
            g.setColour(on ? kText : kDim);
            g.setFont(fontOf(13.5f * scale));
            g.drawText(b.getButtonText(), r.withTrimmedLeft(rad * 2.0f + 12.0f * scale), juce::Justification::centredLeft, true);
            return;
        }
        const float box = 15.0f * scale;  // caixa de selecao
        const auto bx = juce::Rectangle<float>(r.getX() + 2.0f, r.getCentreY() - box * 0.5f, box, box);
        g.setColour(on ? kNeon.withAlpha(0.25f) : juce::Colour(0xff070d09));
        g.fillRoundedRectangle(bx, 4.0f * scale);
        g.setColour(kNeon.withAlpha(over ? 0.9f : 0.6f));
        g.drawRoundedRectangle(bx, 4.0f * scale, 1.2f);
        if (on) {
            juce::Path p;
            p.startNewSubPath(bx.getX() + box * 0.22f, bx.getCentreY());
            p.lineTo(bx.getX() + box * 0.43f, bx.getBottom() - box * 0.25f);
            p.lineTo(bx.getRight() - box * 0.2f, bx.getY() + box * 0.25f);
            g.setColour(kNeon);
            g.strokePath(p, juce::PathStrokeType(std::max(1.4f, 2.0f * scale)));
        }
        g.setColour(kText);
        g.setFont(fontOf(12.0f * scale, juce::Font::bold));
        g.drawText(b.getButtonText(), r.withTrimmedLeft(box + 10.0f * scale), juce::Justification::centredLeft, true);
    }
};

// ---------------------------------------------------------------- piano roll
PianoRollView::PianoRollView(EpinoxProcessor& p) : proc_(p) { startTimerHz(25); }

void PianoRollView::timerCallback() {
    if (seenGeneration_ != proc_.generation()) {
        seenGeneration_ = proc_.generation();
        comp_ = proc_.snapshot();
        repaint();
    }
    const double ph = proc_.playheadBeats();
    double pos = -1.0;
    if (ph >= 0.0) {
        const double loop = static_cast<double>(proc_.currentParams().bars) * 4.0;
        pos = std::fmod(ph, loop);
    }
    if (std::abs(pos - playhead_) > 1e-6) {
        playhead_ = pos;
        repaint();
    }
}

void PianoRollView::paint(juce::Graphics& g) {
    const float sc = scale_;
    const auto r = getLocalBounds().toFloat();
    glassPanel(g, r.reduced(1.0f), 14.0f * sc);

    const double bpm = std::max(20.0, proc_.lastBpm());
    const int bpb = std::max(1, comp_.beatsPerBar);
    const double total = std::max(1.0, static_cast<double>(proc_.currentParams().bars * bpb));
    int lo = 127, hi = 0;
    bool anyDrums = false;
    for (const auto& t : comp_.tracks) {
        if (t.name == "Drums") { anyDrums = anyDrums || !t.notes.empty(); continue; }
        for (const auto& n : t.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    }
    if (hi < lo) { lo = 48; hi = 72; }
    lo -= 1; hi += 1;
    while (hi - lo < 23) { if ((hi - lo) % 2 == 0) --lo; else ++hi; }  // no minimo 2 oitavas: linhas nao ficam enormes
    lo = std::max(0, lo); hi = std::min(127, hi);

    const double v0 = viewEnd_ > viewStart_ ? viewStart_ : 0.0;
    const double v1 = viewEnd_ > viewStart_ ? std::min(viewEnd_, total) : total;
    const double span = std::max(1.0, v1 - v0);

    const float pad = 10.0f * sc, rulerH = 30.0f * sc, kbW = 62.0f * sc, laneH = anyDrums ? 46.0f * sc : 0.0f;
    const float gx = r.getX() + pad + kbW + 3.0f * sc, gr = r.getRight() - pad;
    const float gy = r.getY() + rulerH + 4.0f * sc;
    const float gridBottom = r.getBottom() - pad - laneH - (anyDrums ? 6.0f * sc : 0.0f);
    const float gw = gr - gx, gh = std::max(10.0f, gridBottom - gy);
    const float pxBeat = gw / static_cast<float>(span);
    const float rowH = gh / static_cast<float>(hi - lo + 1);

    // regua de tempo (m:ss) e linhas verticais
    {
        const double t0 = v0 * 60.0 / bpm, t1 = v1 * 60.0 / bpm;
        const double steps[] = {1, 2, 5, 10, 15, 30, 60, 120, 300};
        double step = 300;
        for (double s : steps) if ((t1 - t0) / s <= 8.0) { step = s; break; }
        g.setFont(fontOf(12.0f * sc));
        for (double t = std::ceil(t0 / step) * step; t <= t1 + 1e-9; t += step) {
            const float x = gx + static_cast<float>((t * bpm / 60.0 - v0)) * pxBeat;
            const int sec = static_cast<int>(std::lround(t));
            g.setColour(kDim);
            g.drawText(juce::String(sec / 60) + ":" + juce::String(sec % 60).paddedLeft('0', 2),
                       juce::Rectangle<float>(x - 30.0f * sc, r.getY() + 8.0f * sc, 60.0f * sc, 16.0f * sc), juce::Justification::centred);
            g.setColour(kNeon.withAlpha(0.12f));
            g.drawVerticalLine(static_cast<int>(x), gy, gridBottom + (anyDrums ? laneH + 6.0f * sc : 0.0f));
        }
    }

    g.saveState();
    g.reduceClipRegion(juce::Rectangle<float>(r.getX(), gy - 1.0f, r.getWidth(), r.getBottom() - gy).toNearestInt());

    // teclado e fundo das linhas
    for (int p = lo; p <= hi; ++p) {
        const float y = gridBottom - static_cast<float>(p - lo + 1) * rowH;
        const bool black = isBlackKey(p);
        g.setColour(black ? juce::Colours::black.withAlpha(0.35f) : kNeon.withAlpha(0.025f));
        g.fillRect(gx, y, gw, rowH);
        g.setColour(juce::Colour(0xffe9ede9));  // tecla branca de fundo
        g.fillRect(r.getX() + pad, y, kbW, std::max(1.0f, rowH - 0.6f));
        if (black) {
            g.setColour(juce::Colour(0xff0a0c0a));
            g.fillRect(r.getX() + pad, y, kbW * 0.62f, std::max(1.0f, rowH - 0.6f));
        }
        if (p % 12 == 0 && rowH > 6.0f * sc) {
            g.setColour(juce::Colour(0xff203020));
            g.setFont(fontOf(std::min(rowH * 0.95f, 10.0f * sc)));
            g.drawText(noteName(p), juce::Rectangle<float>(r.getX() + pad + kbW * 0.55f, y, kbW * 0.43f, rowH), juce::Justification::centredRight);
        }
    }
    // linhas de compasso e de batida
    for (int beat = static_cast<int>(std::ceil(v0)); beat <= static_cast<int>(v1); ++beat) {
        const bool bar = beat % bpb == 0;
        g.setColour(juce::Colours::white.withAlpha(bar ? 0.14f : 0.045f));
        g.drawVerticalLine(static_cast<int>(gx + static_cast<float>(beat - v0) * pxBeat), gy, gridBottom);
    }
    // notas por camada
    for (const auto& t : comp_.tracks) {
        if (t.name == "Drums") continue;
        const auto colour = trackColour(t.name);
        for (const auto& n : t.notes) {
            if (n.end() <= v0 || n.start >= v1 || n.pitch < lo || n.pitch > hi) continue;
            const float x = gx + static_cast<float>(n.start - v0) * pxBeat;
            const float y = gridBottom - static_cast<float>(n.pitch - lo + 1) * rowH;
            const float nw = std::max(2.0f, static_cast<float>(n.length) * pxBeat - 1.0f);
            const float nh = std::max(2.0f, rowH - 1.0f);
            g.setColour(colour.withAlpha(0.20f));
            g.fillRoundedRectangle(x - 1.5f, y - 1.5f, nw + 3.0f, nh + 3.0f, 3.0f);
            g.setColour(colour.withAlpha(0.95f));
            g.fillRoundedRectangle(x, y, nw, nh, 2.0f);
        }
    }
    // faixa de percussao
    if (anyDrums) {
        const float ly = gridBottom + 6.0f * sc;
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(gx, ly, gw, laneH, 4.0f * sc);
        for (const auto& t : comp_.tracks) {
            if (t.name != "Drums") continue;
            for (const auto& n : t.notes) {
                if (n.start >= v1 || n.start < v0) continue;
                const float x = gx + static_cast<float>(n.start - v0) * pxBeat;
                const float f = n.pitch == 36 ? 1.0f : (n.pitch == 38 || n.pitch == 39) ? 0.82f : (n.pitch == 46 || n.pitch == 42) ? 0.5f : 0.62f;
                const float h = std::max(2.0f, laneH * f * static_cast<float>(n.velocity) / 127.0f);
                g.setColour(kNeon.withAlpha(0.28f));
                g.fillRect(x - 1.0f, ly + laneH - h - 1.0f, std::max(3.0f, pxBeat * 0.12f) + 2.0f, h + 1.0f);
                g.setColour(kNeon);
                g.fillRect(x, ly + laneH - h, std::max(2.0f, pxBeat * 0.12f), h);
            }
        }
    }
    // playhead
    if (playhead_ >= v0 && playhead_ <= v1) {
        const float x = gx + static_cast<float>(playhead_ - v0) * pxBeat;
        g.setColour(kMint.withAlpha(0.9f));
        g.drawLine(x, r.getY() + 20.0f * sc, x, r.getBottom() - pad * 0.5f, std::max(1.2f, 1.6f * sc));
        juce::Path tri;
        tri.addTriangle(x - 6.0f * sc, r.getY() + 14.0f * sc, x + 6.0f * sc, r.getY() + 14.0f * sc, x, r.getY() + 23.0f * sc);
        g.fillPath(tri);
    }
    g.restoreState();
}

// ---------------------------------------------------------------- drag handle
void DragHandle::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0e1a13), r.getX(), r.getY(), juce::Colour(0xff060b08), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 9.0f * scale_);
    g.setColour(kNeon.withAlpha(0.7f));
    g.drawRoundedRectangle(r, 9.0f * scale_, 1.2f);
    g.setColour(kNeon);
    g.setFont(fontOf(12.0f * scale_, juce::Font::bold));
    g.drawText(label_, getLocalBounds(), juce::Justification::centred, true);
    if (!isEnabled()) {
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(r, 9.0f * scale_);
    }
}

void DragHandle::mouseDrag(const juce::MouseEvent& e) {
    if (e.getDistanceFromDragStart() < 6 || !provider_) return;
    const auto files = provider_();
    if (!files.isEmpty()) juce::DragAndDropContainer::performExternalDragDropOfFiles(files, false, this);
}

// ---------------------------------------------------------------- editor
juce::Rectangle<int> EpinoxEditor::R(float x, float y, float w, float h) const {
    return {juce::roundToInt(x * s_), juce::roundToInt(y * s_), juce::roundToInt(w * s_), juce::roundToInt(h * s_)};
}

EpinoxEditor::EpinoxEditor(EpinoxProcessor& p)
    : AudioProcessorEditor(&p), proc_(p), look_((epinox_log::write("editor: construindo"), std::make_unique<Look>())),
      drag_(T("ARRASTE O MIDI PARA UMA PISTA"),
            [this] {
                const auto f = tempMidiFile();
                return proc_.writeMidiFile(f) ? juce::StringArray(f.getFullPathName()) : juce::StringArray();
            }),
      batchDrag_(T("ARRASTE O LOTE"), [this] { return batchFiles_; }),
      roll_(p) {
    setLookAndFeel(look_.get());
    header_ = juce::ImageFileFormat::loadFrom(BinaryData::header_jpg, static_cast<size_t>(BinaryData::header_jpgSize));
    logo_ = juce::ImageCache::getFromMemory(BinaryData::epinoxlogo_png, BinaryData::epinoxlogo_pngSize);

    // ---------------- combos
    {
        const char* names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        for (int i = 0; i < 12; ++i) keyBox_.addItem(names[i], i + 1);
        for (int i = 0; i <= epinox::theory::ScaleId::MinorPentatonic; ++i)
            scaleBox_.addItem(epinox::theory::ScaleLibrary::instance().get(i).name, i + 1);
        const int bars[7] = {1, 2, 4, 8, 16, 32, 64};
        for (int i = 0; i < 7; ++i) barsBox_.addItem(juce::String(bars[i]) + (bars[i] == 1 ? " compasso" : " compassos"), i + 1);
        moodBox_.addItemList({"Escuro", "Neutro", "Claro"}, 1);
        arpDirBox_.addItem("Subindo", 1);
        arpDirBox_.addItem("Descendo", 2);
        arpDirBox_.addItem("Sobe e desce", 3);
        arpDirBox_.addItem(T("Aleatório"), 4);
    }
    for (std::size_t i = 0; i < epinox::gen::factoryPresets().size(); ++i)
        presetBox_.addItem(epinox::gen::factoryPresets()[i].name, static_cast<int>(i) + 1);
    presetBox_.setTextWhenNothingSelected(T("Presets de fábrica"));
    presetBox_.onChange = [this] {
        const int idx = presetBox_.getSelectedItemIndex();
        if (idx < 0) return;
        proc_.applyFactoryPreset(idx);
        const auto& f = epinox::gen::factoryPreset(idx);
        status_.setText(juce::String("Preset: ") + f.name + "  |  BPM sugerido " + juce::String(f.bpm) +
                            (f.drums ? "  |  percussão ligada (canal 10)" : ""),
                        juce::dontSendNotification);
    };
    presetBox_.getProperties().set("fontU", 13.5);
    keyBox_.getProperties().set("fontU", 16.0);
    scaleBox_.getProperties().set("fontU", 13.0);
    barsBox_.getProperties().set("fontU", 15.0);
    barsBox_.getProperties().set("textHidden", true);
    barsBox_.setColour(juce::ComboBox::textColourId, juce::Colours::transparentBlack);  // o texto (m:ss) e desenhado no paint
    for (auto* c : {&moodBox_, &arpDirBox_}) {
        c->getProperties().set("boxed", true);
        c->getProperties().set("fontU", 13.0);
    }
    for (auto* c : {&presetBox_, &keyBox_, &scaleBox_, &barsBox_, &moodBox_, &arpDirBox_}) addAndMakeVisible(c);

    // vertente (rodape): ao escolher, aplica o preset dela. Sem ComboBoxAttachment de proposito: o attachment dispara
    // onChange tambem quando o host/estado salvo muda o parametro, e isso nao pode sobrescrever os controles.
    for (int g = 0; g < epinox::gen::kGenreCount; ++g)
        genreBox_.addItem(epinox::gen::genreProfile(static_cast<epinox::gen::Genre>(g)).name, g + 1);
    genreBox_.setSelectedItemIndex(juce::roundToInt(proc_.apvts.getRawParameterValue("genre")->load()), juce::dontSendNotification);
    genreBox_.getProperties().set("fontU", 18.0);
    genreBox_.getProperties().set("bold", true);
    genreBox_.onChange = [this] {
        const int idx = genreBox_.getSelectedItemIndex();
        if (idx < 0) return;
        proc_.selectGenre(idx);
        const auto& pr = epinox::gen::genreProfile(static_cast<epinox::gen::Genre>(idx));
        status_.setText(juce::String(pr.name) + ": preset aplicado  |  BPM sugerido " + juce::String(pr.bpmMin) + "-" + juce::String(pr.bpmMax),
                        juce::dontSendNotification);
    };
    addAndMakeVisible(genreBox_);

    // ---------------- sliders de parametros
    for (auto* s : {&density_, &evolve_, &variation_, &complexity_, &seed_, &tension_, &octave_, &swing_, &groove_, &humanize_, &breath_, &arpOcts_}) {
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        addAndMakeVisible(*s);
    }
    density_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    seed_.setNumDecimalPlacesToDisplay(0);
    octave_.setNumDecimalPlacesToDisplay(0);
    arpOcts_.setNumDecimalPlacesToDisplay(0);

    // camadas e efeitos
    for (std::size_t i = 0; i < 7; ++i) {
        layerBtns_[i].getProperties().set("layer", static_cast<int>(i));
        addAndMakeVisible(layerBtns_[i]);
        levelS_[i].setSliderStyle(juce::Slider::LinearHorizontal);
        levelS_[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        levelS_[i].setTooltip("Nível da camada (MIDI CC7)");
        panS_[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        panS_[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        panS_[i].setTooltip("Pan da camada (MIDI CC10)");
        panS_[i].setDoubleClickReturnValue(true, 0.5);
        addAndMakeVisible(levelS_[i]);
        addAndMakeVisible(panS_[i]);
    }
    const char* fxTips[4] = {"Reverb (MIDI CC91)", "Delay (MIDI CC94)", "Chorus (MIDI CC93)", "Filter (MIDI CC74)"};
    for (std::size_t i = 0; i < 4; ++i) {
        fxS_[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        fxS_[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        fxS_[i].setTooltip(fxTips[i]);
        addAndMakeVisible(fxS_[i]);
    }

    // toggles da faixa de parametros
    leadSeqBtn_.setButtonText("LEAD SEQUENCIADO");
    bassFollowBtn_.setButtonText("BAIXO SEGUE OS ACORDES");
    arrangeBtn_.setButtonText(T("ARRANJO POR SEÇÕES"));
    lockBtn_.setButtonText("TRAVAR HARMONIA");
    lockBtn_.setTooltip("Trava a progressão: GERAR e VARIAÇÃO mudam os padrões mas mantêm os acordes");
    leadSeqBtn_.setTooltip("Lead toca todos os passos, sem pausas");
    bassFollowBtn_.setTooltip("Baixo e sub tocam a fundamental do acorde de cada compasso");
    arrangeBtn_.setTooltip("Arranjo por seções: Intro, Build, Drop, Break, Outro (use 16+ compassos)");
    for (auto* b : {&leadSeqBtn_, &bassFollowBtn_, &arrangeBtn_, &lockBtn_}) addAndMakeVisible(*b);

    arrangeNote_.setText("Divide a faixa em Intro, Build, Drop, Break e Outro. Use 16 compassos ou mais.", juce::dontSendNotification);
    fxNote_.setText(T("Reverb, Delay, Chorus e Filter (painel EFEITOS GLOBAIS, à direita) e o nível/pan de cada camada são enviados como MIDI CC "
                      "(91, 94, 93, 74, 7 e 10) para o instrumento que recebe o MIDI."),
                    juce::dontSendNotification);
    for (auto* n : {&arrangeNote_, &fxNote_}) {
        n->setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(*n);
    }
    status_.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(status_);

    // ---------------- menu lateral (cada botao mostra um grupo de controles na faixa abaixo do piano roll)
    const juce::String pageNames[7] = {"Composer", T("Progressão"), "Arpejos", T("Percussão"), "Estrutura", T("FX & Atmosfera"), "Exportar"};
    const int pageIcons[7] = {IWave, IGrid, IDiamond, IDrum, ILayers, IGear, IDownload};
    for (int i = 0; i < 7; ++i) {
        auto& b = pageBtns_[static_cast<std::size_t>(i)];
        b.setRadioGroupId(1);
        b.setClickingTogglesState(true);
        const auto name = pageNames[i];
        const int icon = pageIcons[i];
        b.setPainter([this, name, icon](juce::Graphics& g, juce::Rectangle<float> r, bool over, bool, bool on) {
            r = r.reduced(1.0f);
            const float rad = 12.0f * s_;
            if (on) {
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1c7a3c), r.getX(), r.getY(), juce::Colour(0xff0a3a1b), r.getX(), r.getBottom(), false));
                g.fillRoundedRectangle(r, rad);
                glowRRect(g, r, rad, kNeon, 1.4f, 1.8f);
            } else if (over) {
                g.setColour(kNeon.withAlpha(0.07f));
                g.fillRoundedRectangle(r, rad);
                g.setColour(kNeon.withAlpha(0.35f));
                g.drawRoundedRectangle(r, rad, 1.0f);
            }
            drawIcon(g, icon, juce::Rectangle<float>(r.getX() + 16.0f * s_, r.getCentreY() - 15.0f * s_, 30.0f * s_, 30.0f * s_), on ? juce::Colours::white : kMint, s_);
            g.setColour(on ? juce::Colours::white : kText);
            g.setFont(fontOf(15.0f * s_, on ? juce::Font::bold : juce::Font::plain));
            g.drawText(name, r.withTrimmedLeft(62.0f * s_), juce::Justification::centredLeft, true);
        });
        b.onClick = [this, i] { showPage(i); };
        addAndMakeVisible(b);
    }
    pages_ = {
        {{"CLIMA", &moodBox_}, {"COMPLEXIDADE", &complexity_}, {T("VARIAÇÃO"), &variation_}, {"SEED", &seed_}, {T("EVOLUÇÃO"), &evolve_}},
        {{T("TENSÃO"), &tension_}, {"OITAVA DO BAIXO", &octave_}, {"", &bassFollowBtn_}, {"", &leadSeqBtn_}, {"", &lockBtn_}},
        {{T("DIREÇÃO"), &arpDirBox_}, {"OITAVAS", &arpOcts_}},
        {{"SWING", &swing_}, {"GROOVE", &groove_}, {"HUMANIZAR", &humanize_}, {"RESPIRO", &breath_}},
        {{"", &arrangeBtn_}, {"", &arrangeNote_}},
        {{"", &fxNote_}},
        {{"QUANTIDADE", &batchQty_}, {"CAMADA", &batchLayerBox_}, {"", &batchKeepBtn_}, {"", &batchGenBtn_}, {"", &batchSaveBtn_}, {"", &batchDrag_}},
    };

    // ---------------- attachments
    auto a = [this](auto& ptr, const char* id, auto& comp) {
        using AttachT = typename std::remove_reference_t<decltype(ptr)>::element_type;
        ptr = std::make_unique<AttachT>(proc_.apvts, id, comp);
    };
    a(keyA_, "key", keyBox_);       a(scaleA_, "scale", scaleBox_);   a(barsA_, "bars", barsBox_);
    a(moodA_, "mood", moodBox_);    a(arpDirA_, "arpDir", arpDirBox_);
    a(densityA_, "density", density_);       a(variationA_, "variation", variation_);
    a(complexityA_, "complexity", complexity_); a(seedA_, "seed", seed_);
    a(tensionA_, "tension", tension_);       a(octaveA_, "octave", octave_);
    a(swingA_, "swing", swing_);             a(grooveA_, "groove", groove_);
    a(humanizeA_, "humanize", humanize_);    a(breathA_, "breath", breath_);
    a(arpOctsA_, "arpOcts", arpOcts_);
    a(leadSeqA_, "leadSeq", leadSeqBtn_);    a(bassFollowA_, "bassFollow", bassFollowBtn_);
    a(arrangeA_, "arrange", arrangeBtn_);
    a(evolveA_, "evolve", evolve_);          a(lockA_, "lockHarmony", lockBtn_);
    const char* layerNames[7] = {"Melodia Principal", "Acordes", "Baixo", "Sub", "Arpejo", "Pads", "Percussão"};
    for (std::size_t i = 0; i < 7; ++i) {
        layerBtns_[i].setButtonText(T(layerNames[i]));
        a(layerA_[i], kLayerDefs[i].on, layerBtns_[i]);
        a(levelA_[i], kLayerDefs[i].level, levelS_[i]);
        a(panA_[i], kLayerDefs[i].pan, panS_[i]);
    }
    for (std::size_t i = 0; i < 4; ++i) {
        fxS_[i].setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        a(fxA_[i], kFxDefs[i].id, fxS_[i]);
    }
    for (auto& s : panS_) s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);

    // ---------------- botoes
    generateBtn_.setPainter([this](juce::Graphics& g, juce::Rectangle<float> r, bool over, bool down, bool) {
        const auto c = r.getCentre();
        const float rad = std::min(r.getWidth(), r.getHeight()) * 0.5f - 6.0f * s_;
        for (int i = 4; i >= 1; --i) {
            g.setColour(kNeon.withAlpha(0.06f * static_cast<float>(5 - i)));
            g.fillEllipse(c.x - rad - static_cast<float>(i) * 3.0f * s_, c.y - rad - static_cast<float>(i) * 3.0f * s_,
                          (rad + static_cast<float>(i) * 3.0f * s_) * 2.0f, (rad + static_cast<float>(i) * 3.0f * s_) * 2.0f);
        }
        g.setGradientFill(juce::ColourGradient(juce::Colour(down ? 0xff1a6a33 : 0xff145a2b), c.x, c.y - rad, juce::Colour(0xff031208), c.x, c.y + rad, false));
        g.fillEllipse(c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f);
        g.setColour(over ? kMint : kNeon);
        g.drawEllipse(c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f, std::max(2.0f, 3.2f * s_));
        juce::Path tri;  // play
        const float t = rad * 0.45f;
        tri.addTriangle(c.x - t * 0.7f, c.y - t, c.x - t * 0.7f, c.y + t, c.x + t * 1.1f, c.y);
        g.setColour(over ? juce::Colours::white : kNeon);
        g.fillPath(tri);
    });
    generateBtn_.onClick = [this] { proc_.randomizeSeed(); };
    generateBtn_.setTooltip("GERAR: nova seed (mesma tonalidade, escala e controles)");

    auto arrow = [this](PaintButton& b, bool left) {
        b.setPainter([this, left](juce::Graphics& g, juce::Rectangle<float> r, bool over, bool, bool) {
            drawChevronArrow(g, r, left, over ? juce::Colours::white : kText, s_);
        });
        addAndMakeVisible(b);
    };
    arrow(presetPrev_, true);
    arrow(presetNext_, false);
    arrow(genrePrev_, true);
    arrow(genreNext_, false);
    presetPrev_.onClick = [this] {
        const int n = presetBox_.getNumItems(), cur = presetBox_.getSelectedItemIndex();
        presetBox_.setSelectedItemIndex(cur < 0 ? n - 1 : (cur + n - 1) % n, juce::sendNotificationSync);
    };
    presetNext_.onClick = [this] {
        const int n = presetBox_.getNumItems(), cur = presetBox_.getSelectedItemIndex();
        presetBox_.setSelectedItemIndex(cur < 0 ? 0 : (cur + 1) % n, juce::sendNotificationSync);
    };
    genrePrev_.onClick = [this] {
        const int n = epinox::gen::kGenreCount;
        genreBox_.setSelectedItemIndex((genreBox_.getSelectedItemIndex() + n - 1) % n, juce::sendNotificationSync);
    };
    genreNext_.onClick = [this] {
        genreBox_.setSelectedItemIndex((genreBox_.getSelectedItemIndex() + 1) % epinox::gen::kGenreCount, juce::sendNotificationSync);
    };

    auto panelButton = [this](PaintButton& b, int icon, const juce::String& title, const juce::String& sub, float titleU) {
        b.setPainter([this, icon, title, sub, titleU](juce::Graphics& g, juce::Rectangle<float> r, bool over, bool down, bool) {
            glassPanel(g, r.reduced(1.0f), 26.0f * s_, over ? 1.8f : 1.0f);
            if (down) { g.setColour(kNeon.withAlpha(0.12f)); g.fillRoundedRectangle(r.reduced(2.0f), 24.0f * s_); }
            drawIcon(g, icon, juce::Rectangle<float>(r.getX() + 28.0f * s_, r.getCentreY() - 20.0f * s_, 40.0f * s_, 40.0f * s_), kNeon, s_);
            g.setColour(juce::Colours::white);
            g.setFont(fontOf(titleU * s_, juce::Font::bold));
            g.drawText(title, juce::Rectangle<float>(r.getX() + 88.0f * s_, r.getCentreY() - 24.0f * s_, r.getWidth() - 96.0f * s_, 24.0f * s_), juce::Justification::centredLeft, true);
            g.setColour(kDim);
            g.setFont(fontOf(12.5f * s_));
            g.drawText(sub, juce::Rectangle<float>(r.getX() + 88.0f * s_, r.getCentreY() + 2.0f * s_, r.getWidth() - 96.0f * s_, 20.0f * s_), juce::Justification::centredLeft, true);
        });
        addAndMakeVisible(b);
    };
    panelButton(exportBtn_, IDownload, "EXPORTAR MIDI", T("Pronto para produção"), 17.0f);
    panelButton(inspireBtn_, IBars, T("INSPIRAÇÃO INFINITA"), "Sortear tudo", 14.0f);
    exportBtn_.setTooltip("Salva o .mid em Documentos/Epinox");
    inspireBtn_.setTooltip("Sorteia tonalidade, escala e controles dentro da vertente");
    exportBtn_.onClick = [this] {
        const auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Epinox");
        auto name = proc_.describePattern().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 #|");
        name = name.replace("|", "-").replace("#", "s").trim().replace("  ", " ").replace(" ", "_");
        const auto file = dir.getChildFile("EpinoxMidi_" + name + ".mid");
        status_.setText(proc_.writeMidiFile(file) ? "Salvo: " + file.getFullPathName() : T("Não foi possível salvar o arquivo"),
                        juce::dontSendNotification);
    };
    inspireBtn_.onClick = [this] {
        proc_.randomizeAll();
        status_.setText("Sortear: tonalidade, escala e controles sorteados dentro da vertente", juce::dontSendNotification);
    };
    variationBtn_.setButtonText(T("VARIAÇÃO"));
    variationBtn_.setTooltip("Variação inteligente: mantém os acordes e gera padrões novos");
    variationBtn_.onClick = [this] {
        proc_.smartVariation();
        status_.setText(T("Variação: mesmos acordes, padrões novos (progressão travada)"), juce::dontSendNotification);
    };
    density_.onValueChange = [this] { repaint(R(1150, 258, 500, 80)); };
    for (auto* c : {&variationBtn_}) addAndMakeVisible(c);
    addAndMakeVisible(generateBtn_);
    addAndMakeVisible(drag_);
    addAndMakeVisible(roll_);

    // ---------------- salvar como e lote (v0.18.0)
    saveAsBtn_.setButtonText(T("SALVAR COMO..."));
    saveAsBtn_.setTooltip("Abre a janela de salvar: escolha a pasta e o nome do arquivo .mid");
    saveAsBtn_.onClick = [this] { saveAs(); };
    batchQty_.setSliderStyle(juce::Slider::LinearHorizontal);
    batchQty_.setRange(2.0, 50.0, 1.0);
    batchQty_.setValue(20.0, juce::dontSendNotification);
    batchQty_.setNumDecimalPlacesToDisplay(0);
    batchQty_.setTooltip("Quantas gerações no lote (2 a 50)");
    for (const char* n : {"Melodia Principal", "Acordes", "Baixo", "Sub", "Arpejo", "Pads", "Percussão", "Composição completa"})
        batchLayerBox_.addItem(T(n), batchLayerBox_.getNumItems() + 1);
    batchLayerBox_.setSelectedItemIndex(0, juce::dontSendNotification);
    batchLayerBox_.getProperties().set("boxed", true);
    batchLayerBox_.getProperties().set("fontU", 13.0);
    batchKeepBtn_.setToggleState(true, juce::dontSendNotification);
    batchKeepBtn_.setTooltip("Trava a progressão: todas as gerações usam os mesmos acordes (só o fim de frase pode mudar)");
    batchGenBtn_.setButtonText("GERAR LOTE");
    batchGenBtn_.setTooltip("Gera N versões com seed e variação diferentes em cada uma");
    batchGenBtn_.onClick = [this] { generateBatch(); };
    batchSaveBtn_.setButtonText(T("SALVAR LOTE..."));
    batchSaveBtn_.setTooltip("Escolha uma pasta: os arquivos numerados são gravados nela");
    batchSaveBtn_.onClick = [this] { saveBatch(); };
    batchSaveBtn_.setEnabled(false);
    batchDrag_.setEnabled(false);
    batchDrag_.setTooltip("Arraste todos os arquivos do lote de uma vez para o Ableton");
    for (auto* c : std::initializer_list<juce::Component*>{&batchQty_, &batchLayerBox_, &batchKeepBtn_, &batchGenBtn_, &batchSaveBtn_, &batchDrag_, &saveAsBtn_})
        addAndMakeVisible(c);

    // zoom da interface (porcentagem da janela de 1440x810)
    zoomBtn_.setPainter([this](juce::Graphics& g, juce::Rectangle<float> r, bool over, bool, bool) {
        glassPanel(g, r.reduced(1.0f), 14.0f * s_, over ? 1.8f : 0.8f);
        g.setColour(kDim);
        g.setFont(fontOf(11.0f * s_, juce::Font::bold));
        g.drawText("ZOOM", r.withTrimmedLeft(14.0f * s_), juce::Justification::centredLeft, true);
        g.setColour(kText);
        g.setFont(fontOf(14.0f * s_, juce::Font::bold));
        g.drawText(juce::String(zoomPercent()) + "%", r.withTrimmedRight(30.0f * s_), juce::Justification::centredRight, true);
        juce::Path p;
        const float cx = r.getRight() - 16.0f * s_, cy = r.getCentreY(), a = 4.5f * s_;
        p.startNewSubPath(cx - a, cy - a * 0.5f);
        p.lineTo(cx, cy + a * 0.5f);
        p.lineTo(cx + a, cy - a * 0.5f);
        g.setColour(kNeon);
        g.strokePath(p, juce::PathStrokeType(std::max(1.4f, 1.8f * s_), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    });
    zoomBtn_.setTooltip("Tamanho da janela do plugin");
    zoomBtn_.onClick = [this] {
        juce::PopupMenu m;
        const int cur = zoomPercent();
        for (int pct : {50, 60, 70, 80, 90, 100, 110, 125}) m.addItem(pct, juce::String(pct) + "%", true, pct == cur);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&zoomBtn_), [this](int pct) {
            if (pct > 0) setZoomPercent(pct);
        });
    };
    addAndMakeVisible(zoomBtn_);

    pageBtns_[0].setToggleState(true, juce::dontSendNotification);

    // janela 16:9 redimensionavel (1440x810 = 100%); o zoom escolhido fica salvo no projeto e no computador
    constrainer_.setMinimumSize(720, 405);
    constrainer_.setMaximumSize(1920, 1080);
    constrainer_.setFixedAspectRatio(16.0 / 9.0);
    setConstrainer(&constrainer_);
    setResizable(true, true);
    {
        int pct = proc_.uiZoom();
        if (pct < 40 || pct > 134) {
            try {
                const auto zf = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Epinox").getChildFile("ui-zoom.txt");
                if (zf.existsAsFile()) pct = zf.loadFileAsString().trim().getIntValue();
            } catch (...) {
            }
        }
        if (pct < 40 || pct > 134) {  // primeira vez: o maior zoom que cabe na tela
            pct = 50;
            if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
                const auto a = d->userBounds;
                for (int c : {50, 60, 70, 80, 90, 100, 110, 125})
                    if (1440 * c / 100 <= a.getWidth() * 9 / 10 && 810 * c / 100 <= a.getHeight() * 85 / 100) pct = c;
            }
        }
        setSize(juce::roundToInt(1440.0 * pct / 100.0), juce::roundToInt(810.0 * pct / 100.0));
    }
    showPage(0);
    rebuildSections();
    updateActivity();
    startTimerHz(5);
    epinox_log::write("editor criado " + juce::String(getWidth()) + "x" + juce::String(getHeight()));
}

void EpinoxEditor::parentHierarchyChanged() {
    juce::AudioProcessorEditor::parentHierarchyChanged();
#if JUCE_WINDOWS
    try {
        if (auto* peer = getPeer()) {
            if (peer->getCurrentRenderingEngine() != 0) peer->setCurrentRenderingEngine(0);
            const auto names = peer->getAvailableRenderingEngines();
            epinox_log::write("janela: renderizador " + names[peer->getCurrentRenderingEngine()]);
        }
    } catch (...) {
        epinox_log::write("ERRO ao escolher o renderizador");
    }
#endif
}

EpinoxEditor::~EpinoxEditor() {
    epinox_log::write("editor fechado");
    stopTimer();
    proc_.setUiZoom(zoomPercent());
    if (batchDir_ != juce::File()) batchDir_.deleteRecursively();
    setLookAndFeel(nullptr);
}

int EpinoxEditor::zoomPercent() const { return juce::roundToInt(static_cast<double>(getWidth()) * 100.0 / 1440.0); }

void EpinoxEditor::setZoomPercent(int pct) {
    pct = juce::jlimit(40, 134, pct);
    proc_.setUiZoom(pct);
    try {
        const auto zf = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Epinox").getChildFile("ui-zoom.txt");
        zf.getParentDirectory().createDirectory();
        zf.replaceWithText(juce::String(pct));
    } catch (...) {
    }
    setSize(juce::roundToInt(1440.0 * pct / 100.0), juce::roundToInt(810.0 * pct / 100.0));
    status_.setText("Zoom: " + juce::String(pct) + "%", juce::dontSendNotification);
}

// SALVAR COMO: janela de salvar do sistema; a pessoa escolhe a pasta e o nome do arquivo .mid
void EpinoxEditor::saveAs() {
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Epinox");
    if (!dir.isDirectory()) dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    auto name = proc_.describePattern().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 #|");
    name = name.replace("|", "-").replace("#", "s").trim().replace("  ", " ").replace(" ", "_");
    chooser_ = std::make_unique<juce::FileChooser>("Salvar MIDI", dir.getChildFile("EpinoxMidi_" + name + ".mid"), "*.mid", true);
    chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this](const juce::FileChooser& fc) {
                              auto f = fc.getResult();
                              if (f == juce::File()) return;  // cancelado
                              if (!f.hasFileExtension("mid")) f = f.withFileExtension("mid");
                              status_.setText(proc_.writeMidiFile(f) ? "Salvo: " + f.getFullPathName() : T("Não foi possível salvar o arquivo"),
                                              juce::dontSendNotification);
                          });
}

// GERAR LOTE: N versoes (seed e variacao diferentes em cada uma), gravadas numa pasta temporaria.
// Depois: SALVAR LOTE copia para uma pasta escolhida; ARRASTE O LOTE solta todos de uma vez no Ableton.
void EpinoxEditor::generateBatch() {
    const int n = juce::jlimit(2, 50, juce::roundToInt(static_cast<float>(batchQty_.getValue())));
    const int layer = batchLayerBox_.getSelectedItemIndex();  // 0..6 = kLayerDefs, 7 = completa
    const char* tracks[7] = {"Lead", "Chords", "Bass", "Sub Bass", "Arp", "Pads", "Drums"};
    const char* names[8] = {"Lead", "Acordes", "Baixo", "Sub", "Arpejo", "Pads", "Percussao", "Composicao"};
    const std::string only = layer >= 0 && layer < 7 ? tracks[layer] : std::string();
    const bool keep = batchKeepBtn_.getToggleState();
    const auto params = proc_.currentParams();
    const double bpm = std::clamp(proc_.lastBpm(), 20.0, 400.0);
    epinox::gen::LayerMask mask;
    mask.lead = proc_.apvts.getRawParameterValue(kLayerDefs[0].on)->load() > 0.5f;
    mask.chords = proc_.apvts.getRawParameterValue(kLayerDefs[1].on)->load() > 0.5f;
    mask.bass = proc_.apvts.getRawParameterValue(kLayerDefs[2].on)->load() > 0.5f;
    mask.sub = proc_.apvts.getRawParameterValue(kLayerDefs[3].on)->load() > 0.5f;
    mask.arp = proc_.apvts.getRawParameterValue(kLayerDefs[4].on)->load() > 0.5f;
    mask.pads = proc_.apvts.getRawParameterValue(kLayerDefs[5].on)->load() > 0.5f;
    mask.drums = proc_.apvts.getRawParameterValue(kLayerDefs[6].on)->load() > 0.5f;

    if (batchDir_ != juce::File()) batchDir_.deleteRecursively();
    batchDir_ = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("EpinoxMidi").getChildFile("lote_" + juce::String(juce::Time::currentTimeMillis()));
    batchDir_.createDirectory();
    batchFiles_.clear();
    const int width = juce::jmax(2, juce::String(n).length());
    for (int i = 0; i < n; ++i) {
        try {
            auto comp = epinox::gen::batchComposition(params, i, keep, bpm, mask, only);
            comp.bpm = bpm;
            const auto bytes = epinox::midi::toSmf(comp);
            const auto seed = static_cast<int>(epinox::gen::batchParams(params, i, keep).seed);
            const auto file = batchDir_.getChildFile(juce::String(names[layer >= 0 && layer < 7 ? layer : 7]) + "_" +
                                                     juce::String(i + 1).paddedLeft('0', width) + "_seed" + juce::String(seed) + ".mid");
            if (file.replaceWithData(bytes.data(), bytes.size())) batchFiles_.add(file.getFullPathName());
        } catch (const std::exception&) {
        }
    }
    const bool ok = !batchFiles_.isEmpty();
    batchSaveBtn_.setEnabled(ok);
    batchDrag_.setEnabled(ok);
    batchDrag_.setLabel(juce::String("ARRASTE OS ") + juce::String(batchFiles_.size()) + " PARA O ABLETON");
    status_.setText(ok ? juce::String("Lote pronto: ") + juce::String(batchFiles_.size()) + " arquivos (" + names[layer >= 0 && layer < 7 ? layer : 7] +
                             "). Salve numa pasta ou arraste todos de uma vez."
                       : T("Não foi possível gerar o lote"),
                    juce::dontSendNotification);
}

void EpinoxEditor::saveBatch() {
    if (batchFiles_.isEmpty()) return;
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Epinox");
    if (!dir.isDirectory()) dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    chooser_ = std::make_unique<juce::FileChooser>("Escolha a pasta para salvar o lote", dir, "", true);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this](const juce::FileChooser& fc) {
        const auto target = fc.getResult();
        if (target == juce::File() || !target.isDirectory()) return;  // cancelado
        int saved = 0;
        for (const auto& path : batchFiles_) {
            const juce::File src(path);
            if (src.existsAsFile() && src.copyFileTo(target.getChildFile(src.getFileName()))) ++saved;
        }
        status_.setText(juce::String("Lote salvo: ") + juce::String(saved) + " de " + juce::String(batchFiles_.size()) + " arquivos em " +
                            target.getFullPathName(),
                        juce::dontSendNotification);
    });
}

void EpinoxEditor::selectPage(int page) {
    const int i = juce::jlimit(0, static_cast<int>(pageBtns_.size()) - 1, page);
    pageBtns_[static_cast<std::size_t>(i)].setToggleState(true, juce::dontSendNotification);
    showPage(i);
}

void EpinoxEditor::showPage(int page) {
    page_ = juce::jlimit(0, static_cast<int>(pages_.size()) - 1, page);
    for (std::size_t i = 0; i < pages_.size(); ++i)
        for (const auto& it : pages_[i]) it.comp->setVisible(static_cast<int>(i) == page_);
    if (page_ == 6)
        status_.setText(T("Lote: escolha a quantidade e a camada, clique em GERAR LOTE; depois salve numa pasta ou arraste todos para o Ableton."), juce::dontSendNotification);
    resized();
    repaint();
}

void EpinoxEditor::rebuildSections() {
    const auto p = proc_.currentParams();
    sectionBars_ = p.bars;
    sectionBtns_.clear();
    std::vector<juce::String> tabs{"Tudo"};  // as abas ficam sempre visiveis; com o arranjo desligado elas apenas dao zoom no trecho
    for (const auto& s : epinox::gen::makeArrangement(p.bars)) tabs.push_back(juce::String(s.name));
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        auto b = std::make_unique<juce::TextButton>(tabs[i]);
        b->setRadioGroupId(2);
        b->setClickingTogglesState(true);
        b->onClick = [this, i] { selectSection(static_cast<int>(i)); };
        addAndMakeVisible(*b);
        sectionBtns_.push_back(std::move(b));
    }
    sectionSelected_ = 0;
    sectionBtns_[0]->setToggleState(true, juce::dontSendNotification);
    roll_.setView(0.0, 0.0);
    resized();
}

void EpinoxEditor::selectSection(int index) {
    sectionSelected_ = index;
    if (index <= 0) { roll_.setView(0.0, 0.0); return; }
    const auto secs = epinox::gen::makeArrangement(sectionBars_);
    if (static_cast<std::size_t>(index - 1) >= secs.size()) { roll_.setView(0.0, 0.0); return; }
    const auto& s = secs[static_cast<std::size_t>(index - 1)];
    const double bpb = proc_.currentParams().beatsPerBar;
    roll_.setView(s.startBar * bpb, (s.startBar + s.bars) * bpb);
}

// atividade de notas ao longo da composicao: alimenta o medidor da barra superior e o visualizador do rodape
void EpinoxEditor::updateActivity() {
    const auto comp = proc_.snapshot();
    const double total = std::max(1.0, static_cast<double>(proc_.currentParams().bars * std::max(1, comp.beatsPerBar)));
    activity_.fill(0.0f);
    for (const auto& t : comp.tracks)
        for (const auto& n : t.notes) {
            const int bin = juce::jlimit(0, static_cast<int>(activity_.size()) - 1, static_cast<int>(n.start / total * static_cast<double>(activity_.size())));
            activity_[static_cast<std::size_t>(bin)] += static_cast<float>(n.velocity) / 127.0f;
        }
    const float mx = *std::max_element(activity_.begin(), activity_.end());
    if (mx > 0.0f) for (auto& v : activity_) v /= mx;
}

void EpinoxEditor::timerCallback() {
    const int g = juce::roundToInt(proc_.apvts.getRawParameterValue("genre")->load());
    if (genreBox_.getSelectedItemIndex() != g) genreBox_.setSelectedItemIndex(g, juce::dontSendNotification);
    const auto p = proc_.currentParams();
    if (p.bars != sectionBars_) rebuildSections();
    if (seenGeneration_ != proc_.generation()) {
        seenGeneration_ = proc_.generation();
        updateActivity();
        repaint();
    }
    if (g != shownGenre_) { shownGenre_ = g; repaint(); }
    const double bpm = proc_.lastBpm();
    if (std::abs(bpm - shownBpm_) > 1e-6) { shownBpm_ = bpm; repaint(R(950, 258, 200, 80)); }
}

juce::File EpinoxEditor::tempMidiFile() const {
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("EpinoxMidi")
        .getChildFile("EpinoxMidi_" + juce::String(juce::Time::currentTimeMillis()) + ".mid");
}

void EpinoxEditor::paint(juce::Graphics& g) {
    const float s = s_;
    auto txt = [&g, s](const juce::String& str, float x, float y, float w, float h, float u, juce::Colour c, int just = juce::Justification::centredLeft,
                       int style = juce::Font::plain) {
        g.setColour(c);
        g.setFont(fontOf(u * s, style));
        g.drawText(str, juce::Rectangle<float>(x * s, y * s, w * s, h * s), just, true);
    };
    auto rf = [this](float x, float y, float w, float h) { return R(x, y, w, h).toFloat(); };

    // fundo preto com brilho verde nos cantos
    g.fillAll(kBg);
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.13f), 0.0f, static_cast<float>(getHeight()), juce::Colours::transparentBlack, static_cast<float>(getWidth()) * 0.3f, static_cast<float>(getHeight()) * 0.7f, true));
    g.fillAll();
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.10f), static_cast<float>(getWidth()), static_cast<float>(getHeight()), juce::Colours::transparentBlack, static_cast<float>(getWidth()) * 0.7f, static_cast<float>(getHeight()) * 0.7f, true));
    g.fillAll();

    // cabecalho: arte espacial do mockup, esmaecendo para o preto
    if (header_.isValid()) {
        const auto hr = rf(0, 0, 1672, 215);
        g.drawImage(header_, hr, juce::RectanglePlacement::stretchToFit);
        g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack, 0.0f, hr.getY() + hr.getHeight() * 0.55f, kBg, 0.0f, hr.getBottom(), false));
        g.fillRect(hr);
    }
    // marca: logo EPINOX + MIDI em letras finas, mesma largura e mesma base (EpinoxBrand.h, igual nos plugins Epinox)
    epinox::brand::drawHeader(g, logo_, rf(64, 34, 323, 100), "MIDI", "", s, true);
    txt(juce::String("v") + JucePlugin_VersionString, 68, 146, 200, 18, 13.0f, kMint.withAlpha(0.85f));

    // ---- barra superior
    glassPanel(g, rf(18, 252, 1637, 88), 30.0f * s);
    glassPanel(g, rf(725, 236, 212, 108), 44.0f * s, 1.6f);
    auto iconBox = [&](float x, float y, int icon, juce::Colour c) {
        glassPanel(g, rf(x, y, 48, 50), 11.0f * s, 0.6f);
        drawIcon(g, icon, rf(x + 9, y + 9, 30, 32), c, s);
    };
    iconBox(60, 270, IStar, kGold);
    iconBox(373, 270, INote, kNeon);
    iconBox(551, 270, IScale, kNeon);
    iconBox(973, 270, IClock, kNeon);
    iconBox(1165, 270, IBars, kNeon);
    txt("PRESET", 118, 264, 150, 16, 11.0f, kDim);
    txt("TONALIDADE", 428, 264, 100, 16, 11.0f, kDim);
    txt("ESCALA", 608, 264, 100, 16, 11.0f, kDim);
    txt(T("DURAÇÃO"), 1030, 264, 100, 16, 11.0f, kDim);
    txt("INTENSIDADE", 1220, 264, 120, 16, 11.0f, kDim);
    txt("GERAR", 725, 306, 212, 26, 17.0f, kText, juce::Justification::centred, juce::Font::bold);
    {
        const auto cp = proc_.currentParams();
        const double secs = static_cast<double>(cp.bars * cp.beatsPerBar) * 60.0 / std::max(20.0, proc_.lastBpm());
        const int sec = static_cast<int>(std::lround(secs));
        txt(juce::String(sec / 60) + ":" + juce::String(sec % 60).paddedLeft('0', 2) + " min", 1032, 284, 100, 30, 16.0f, kText);
        txt(juce::String(juce::roundToInt(static_cast<float>(density_.getValue()) * 100.0f)) + "%", 1220, 284, 60, 30, 17.0f, kText);
    }
    // medidor de intensidade: barras com a atividade da composicao, limitadas pela intensidade
    {
        const auto m = rf(1430, 268, 195, 56);
        const int n = 48;
        const float bw = m.getWidth() / static_cast<float>(n);
        const float inten = 0.25f + 0.75f * static_cast<float>(density_.getValue());
        for (int i = 0; i < n; ++i) {
            const float v = activity_[static_cast<std::size_t>(i * 2)];
            const float h = std::max(2.0f * s, m.getHeight() * (0.12f + 0.88f * v) * inten);
            g.setGradientFill(juce::ColourGradient(kMint, 0.0f, m.getBottom() - h, kNeon.darker(0.4f), 0.0f, m.getBottom(), false));
            g.fillRect(m.getX() + static_cast<float>(i) * bw, m.getBottom() - h, std::max(1.0f, bw - 1.2f * s), h);
        }
    }

    // ---- menu lateral, piano roll e faixa de parametros
    glassPanel(g, rf(18, 352, 189, 378), 24.0f * s);
    glassPanel(g, rf(222, 656, 1068, 94), 16.0f * s);
    {
        const auto& items = pages_[static_cast<std::size_t>(page_)];
        for (std::size_t i = 0; i < items.size() && i < cellRects_.size(); ++i)
            if (items[i].label.isNotEmpty())
                txt(items[i].label, static_cast<float>(cellRects_[i].getX()) / s, static_cast<float>(cellRects_[i].getY()) / s,
                    static_cast<float>(cellRects_[i].getWidth()) / s, static_cast<float>(cellRects_[i].getHeight()) / s, 10.5f, kDim, juce::Justification::centredLeft, juce::Font::bold);
    }

    // ---- camadas e efeitos globais
    glassPanel(g, rf(1308, 352, 347, 430), 24.0f * s);
    txt("CAMADAS", 1333, 364, 200, 30, 19.0f, juce::Colours::white);
    drawIcon(g, IEye, rf(1604, 368, 22, 20), kMint, s);
    glassPanel(g, rf(1330, 654, 303, 34), 10.0f * s, 0.6f);
    drawIcon(g, ICube, rf(1340, 660, 22, 22), kMint, s);
    txt("EFEITOS GLOBAIS", 1372, 654, 220, 34, 13.5f, kText);
    {
        const float cx[4] = {1362, 1443, 1523, 1603};
        const char* nm[4] = {"Reverb", "Delay", "Chorus", "Filter"};
        for (int i = 0; i < 4; ++i) txt(nm[i], cx[i] - 38, 748, 76, 18, 12.0f, kText, juce::Justification::centred);
    }

    // ---- rodape
    glassPanel(g, rf(18, 752, 142, 140), 26.0f * s);
    txt("EPINOX", 38, 770, 110, 28, 21.0f, kText);
    txt("MUSIC", 38, 797, 110, 28, 21.0f, kText);
    txt(juce::String("v") + JucePlugin_VersionString, 38, 852, 110, 18, 12.0f, kDim);

    glassPanel(g, rf(170, 765, 385, 130), 28.0f * s);
    drawIcon(g, INote, rf(184, 779, 18, 18), kNeon, s);
    txt(T("ESTILO DE COMPOSIÇÃO"), 208, 777, 260, 22, 13.0f, kText);
    drawGenreArt(g, rf(208, 806, 104, 78), juce::jlimit(0, 8, genreBox_.getSelectedItemIndex()));
    {
        const int gi = juce::jlimit(0, 8, genreBox_.getSelectedItemIndex());
        g.setColour(kDim);
        g.setFont(fontOf(12.5f * s));
        g.drawFittedText(T(kGenreDesc[gi]), R(331, 846, 192, 40), juce::Justification::topLeft, 3);
    }

    glassPanel(g, rf(562, 776, 512, 114), 44.0f * s, 0.8f);
    {  // visualizador: atividade da composicao, espelhada
        const auto v = rf(584, 788, 468, 90);
        const int n = static_cast<int>(activity_.size());
        const float bw = v.getWidth() / static_cast<float>(n);
        for (int i = 0; i < n; ++i) {
            const float a = activity_[static_cast<std::size_t>(i)];
            const float h = std::max(2.0f * s, v.getHeight() * (0.10f + 0.90f * a) * 0.5f);
            g.setGradientFill(juce::ColourGradient(kMint, 0.0f, v.getCentreY() - h, kNeon.darker(0.5f), 0.0f, v.getCentreY(), false));
            g.fillRect(v.getX() + static_cast<float>(i) * bw, v.getCentreY() - h, std::max(1.0f, bw - 1.4f * s), h);
            g.setColour(kNeon.withAlpha(0.35f));
            g.fillRect(v.getX() + static_cast<float>(i) * bw, v.getCentreY(), std::max(1.0f, bw - 1.4f * s), h * 0.55f);
        }
    }
}

void EpinoxEditor::resized() {
    s_ = static_cast<float>(getWidth()) / 1672.0f;
    look_->scale = s_;
    roll_.setUiScale(s_);
    drag_.setUiScale(s_);

    // barra superior
    presetBox_.setBounds(R(112, 281, 172, 36));
    presetPrev_.setBounds(R(284, 288, 26, 28));
    presetNext_.setBounds(R(312, 288, 26, 28));
    keyBox_.setBounds(R(424, 281, 104, 36));
    scaleBox_.setBounds(R(602, 281, 124, 36));
    generateBtn_.setBounds(R(774, 206, 124, 124));
    barsBox_.setBounds(R(1026, 281, 108, 36));
    density_.setBounds(R(1283, 292, 127, 30));

    // menu lateral
    for (std::size_t i = 0; i < pageBtns_.size(); ++i)
        pageBtns_[i].setBounds(R(26, 366.0f + static_cast<float>(i) * 51.5f, 173, 46));

    // abas de secao e piano roll
    if (!sectionBtns_.empty()) {
        const float tw = 1040.0f / static_cast<float>(sectionBtns_.size());
        for (std::size_t i = 0; i < sectionBtns_.size(); ++i)
            sectionBtns_[i]->setBounds(R(245.0f + static_cast<float>(i) * tw, 357, tw - 6.0f, 38));
    }
    roll_.setBounds(R(222, 400, 1068, 250));

    // faixa de parametros da pagina atual: 3 colunas x 2 linhas
    cellRects_.clear();
    {
        const auto& items = pages_[static_cast<std::size_t>(page_)];
        for (std::size_t i = 0; i < items.size(); ++i) {
            const float cx = 242.0f + 283.0f * static_cast<float>(i % 3), cy = 664.0f + 36.0f * static_cast<float>(i / 3);
            auto* comp = items[i].comp;
            if (items[i].label.isEmpty()) {
                cellRects_.emplace_back();
                if (comp == &arrangeNote_) comp->setBounds(R(242, 704, 850, 24));
                else if (comp == &fxNote_) comp->setBounds(R(242, 664, 850, 62));
                else comp->setBounds(R(cx, cy, 275, 32));
            } else {
                cellRects_.push_back(R(cx, cy, 96, 32));
                const bool combo = dynamic_cast<juce::ComboBox*>(comp) != nullptr;
                comp->setBounds(R(cx + 98, cy + 2, combo ? 172 : 180, 28));
                if (auto* sl = dynamic_cast<juce::Slider*>(comp))
                    sl->setTextBoxStyle(juce::Slider::TextBoxRight, false, juce::roundToInt(46.0f * s_), juce::roundToInt(22.0f * s_));
            }
        }
    }
    variationBtn_.setBounds(R(1108, 662, 168, 26));
    saveAsBtn_.setBounds(R(1108, 691, 168, 26));
    drag_.setBounds(R(1108, 720, 168, 26));
    zoomBtn_.setBounds(R(1478, 16, 160, 34));
    status_.setBounds(R(242, 730, 850, 18));

    // camadas
    for (std::size_t i = 0; i < 7; ++i) {
        const float y = 408.0f + 34.0f * static_cast<float>(i);
        layerBtns_[i].setBounds(R(1330, y + 4, 152, 26));
        levelS_[i].setBounds(R(1488, y + 4, 98, 26));
        panS_[i].setBounds(R(1594, y, 36, 34));
    }
    {
        const float cx[4] = {1362, 1443, 1523, 1603};
        for (std::size_t i = 0; i < 4; ++i) fxS_[i].setBounds(R(cx[i] - 22, 698, 44, 44));
    }

    // rodape
    genrePrev_.setBounds(R(178, 836, 24, 32));
    genreNext_.setBounds(R(526, 836, 24, 32));
    genreBox_.setBounds(R(326, 808, 196, 36));
    exportBtn_.setBounds(R(1085, 798, 262, 90));
    inspireBtn_.setBounds(R(1370, 792, 285, 102));
}
