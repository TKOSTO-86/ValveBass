#include "PluginEditor.h"

namespace
{
const juce::Colour kAmber { 0xffe8a33d }, kCream { 0xfff2e6c9 };

juce::Colour colourOf (uint32_t argb) { return juce::Colour (argb); }

void styleLabel (juce::Label& l, const juce::String& text, juce::Colour col, float size = 12.0f,
                 juce::Justification j = juce::Justification::centred, bool bold = true)
{
    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (j);
    l.setColour (juce::Label::textColourId, col);
    l.setFont (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

float paramValue (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    if (auto* p = s.getRawParameterValue (id)) return p->load();
    return 0.0f;
}
}

namespace ui
{
void Knob::init (juce::Component& parent, APVTS& st, const juce::String& id, const juce::String& text,
                 juce::Slider::SliderStyle style, juce::Colour accent, juce::Colour textCol, int textBoxW)
{
    slider.setSliderStyle (style);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, textBoxW, 16);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0x66000000));
    slider.setColour (juce::Slider::thumbColourId, textCol);
    slider.setColour (juce::Slider::trackColourId, accent);
    slider.setColour (juce::Slider::backgroundColourId, juce::Colour (0x55000000));
    slider.setColour (juce::Slider::textBoxTextColourId, textCol);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    parent.addAndMakeVisible (slider);
    styleLabel (label, text, textCol, 11.0f);
    parent.addAndMakeVisible (label);
    att = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
}

void Toggle::init (juce::Component& parent, APVTS& st, const juce::String& id, const juce::String& text,
                   juce::Colour accent, juce::Colour textCol)
{
    button.setButtonText (text);
    button.setColour (juce::ToggleButton::textColourId, textCol);
    button.setColour (juce::ToggleButton::tickColourId, accent);
    parent.addAndMakeVisible (button);
    att = std::make_unique<APVTS::ButtonAttachment> (st, id, button);
}

void Combo::init (juce::Component& parent, APVTS& st, const juce::String& id, const juce::StringArray& itemsIn)
{
    box.addItemList (itemsIn, 1);
    parent.addAndMakeVisible (box);
    att = std::make_unique<APVTS::ComboBoxAttachment> (st, id, box);
}

//==============================================================================
// Faceplate drawing helpers
namespace
{
using juce::Colour;
using juce::Graphics;
using juce::Rectangle;

constexpr float kPi = juce::MathConstants<float>::pi;

Colour skinText (int skin) { return skin == 1 ? Colour (0xff1c1d20) : Colour (0xffeceae2); }

void drawJack (Graphics& g, float cx, float cy)
{
    g.setColour (Colour (0xff0c0c0c)); g.fillEllipse (cx - 13, cy - 13, 26, 26);
    g.setGradientFill (juce::ColourGradient (Colour (0xfff2f2f2), cx - 9, cy - 9, Colour (0xff7a7c82), cx + 9, cy + 9, false));
    g.fillEllipse (cx - 10, cy - 10, 20, 20);
    g.setColour (Colour (0xff0b0b0b)); g.fillEllipse (cx - 5.5f, cy - 5.5f, 11, 11);
    g.setColour (Colour (0xff4a4a4d)); g.drawEllipse (cx - 5.5f, cy - 5.5f, 11, 11, 1.0f);
}

void drawJewel (Graphics& g, float cx, float cy, Colour c)
{
    g.setColour (Colour (0xff0c0c0c)); g.fillEllipse (cx - 13, cy - 13, 26, 26);
    g.setGradientFill (juce::ColourGradient (c.brighter (0.6f), cx - 4, cy - 5, c.darker (0.7f), cx + 8, cy + 9, true));
    g.fillEllipse (cx - 10, cy - 10, 20, 20);
    g.setColour (juce::Colours::white.withAlpha (0.55f)); g.fillEllipse (cx - 6, cy - 7, 6, 4);
}

void drawPowerSwitch (Graphics& g, float cx, float cy)
{
    g.setColour (Colour (0xff0c0c0c)); g.fillEllipse (cx - 11, cy - 11, 22, 22);
    g.setGradientFill (juce::ColourGradient (Colour (0xfff0f0f0), cx - 8, cy - 8, Colour (0xff7a7c82), cx + 8, cy + 8, false));
    g.fillEllipse (cx - 8, cy - 8, 16, 16);
    g.setColour (Colour (0xff2c2d30)); g.fillRoundedRectangle (cx - 2.5f, cy - 13, 5, 16, 2.0f);
    g.setColour (Colour (0xffc9cbd0)); g.fillRoundedRectangle (cx - 2.5f, cy - 13, 5, 6, 2.0f);
}

void drawVents (Graphics& g, Rectangle<float> r, int n, Colour c)
{
    const float sw = r.getWidth() / (float) (n * 2 - 1);
    g.setColour (c);
    for (int i = 0; i < n; ++i) g.fillRoundedRectangle (r.getX() + (float) i * 2.0f * sw, r.getY(), sw, r.getHeight(), sw * 0.5f);
}

void drawChromeBar (Graphics& g, Rectangle<float> r, float corner = 5.0f)
{
    g.setGradientFill (juce::ColourGradient (Colour (0xfff6f6f8), r.getX(), r.getY(), Colour (0xff6e7076), r.getRight(), r.getY(), false));
    g.fillRoundedRectangle (r, corner);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.drawRoundedRectangle (r, corner, 1.0f);
}

void drawBadge (Graphics& g, Rectangle<float> r, bool dark)
{
    g.setColour (dark ? Colour (0xff1a1a1c) : Colour (0xffe6e7ea)); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (dark ? Colour (0xffb8bac0) : Colour (0xff2d3a6d)); g.drawRoundedRectangle (r.reduced (1.5f), 3.0f, 1.2f);
    g.setColour (dark ? Colour (0xfff0f0f2) : Colour (0xff2d3a6d));
    g.setFont (juce::FontOptions (r.getHeight() * 0.54f, juce::Font::bold));
    g.drawText ("MESA", r.withTrimmedBottom (r.getHeight() * 0.28f).toNearestInt(), juce::Justification::centred);
    g.setFont (juce::FontOptions (r.getHeight() * 0.22f, juce::Font::plain));
    g.drawText ("ENGINEERING", r.withTrimmedTop (r.getHeight() * 0.68f).toNearestInt(), juce::Justification::centred);
}

void drawText (Graphics& g, const juce::String& t, float x, float y, float w, float h, float size, Colour c,
               juce::Justification j = juce::Justification::centred, int style = juce::Font::bold)
{
    g.setColour (c); g.setFont (juce::FontOptions (size, style));
    g.drawText (t, Rectangle<float> (x, y, w, h).toNearestInt(), j);
}

/** Draws the faceplate of the given skin (1 M-Pulse, 2 M9 Carbine, 3 Big Block) inside f. Controls are placed on top by AmpPanel. */
void paintFaceplate (Graphics& g, int skin, Rectangle<float> f)
{
    if (f.isEmpty()) return;
    const float W = f.getWidth(), H = f.getHeight();
    auto X = [&] (float fx) { return f.getX() + fx * W; };
    auto Y = [&] (float fy) { return f.getY() + fy * H; };

    if (skin == 1)   // ---------------------------------------------------------------- M-Pulse 600: silver panel, black control plates
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xffe0e1e4), f.getX(), f.getY(), Colour (0xffb9bbc0), f.getX(), f.getBottom(), false));
        g.fillRoundedRectangle (f, 5.0f);
        for (float yy = f.getY() + 3; yy < f.getBottom() - 2; yy += 3.0f)
        { g.setColour ((((int) yy) & 1 ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f)); g.drawHorizontalLine ((int) yy, f.getX() + 4, f.getRight() - 4); }
        g.setColour (Colour (0xff6d6f75)); g.drawRoundedRectangle (f.reduced (0.5f), 5.0f, 1.3f);
        drawChromeBar (g, { X (0.014f), Y (0.07f), 0.034f * W, 0.86f * H });
        drawChromeBar (g, { X (0.952f), Y (0.07f), 0.034f * W, 0.86f * H });

        const Colour dark (0xff131315);
        g.setColour (dark);
        g.fillRoundedRectangle ({ X (0.113f), Y (0.52f), 0.226f * W, 0.40f * H }, 4.0f);
        g.fillRoundedRectangle ({ X (0.662f), Y (0.52f), 0.222f * W, 0.40f * H }, 4.0f);
        drawText (g, "FOUR-STAGE VACUUM TUBE PREAMPLIFIER", X (0.113f), Y (0.835f), 0.226f * W, 12, 7.5f, Colour (0xfff2f2f2));
        drawText (g, "COMPRESSION", X (0.670f), Y (0.835f), 0.10f * W, 12, 7.5f, Colour (0xfff2f2f2));
        drawText (g, "MASTER VOLUMES", X (0.778f), Y (0.835f), 0.10f * W, 12, 7.5f, Colour (0xfff2f2f2));

        g.setColour (Colour (0xff3b3d44).withAlpha (0.55f));
        g.drawRoundedRectangle ({ X (0.378f), Y (0.06f), 0.246f * W, 0.88f * H }, 6.0f, 1.2f);
        drawText (g, "SEMI PARAMETRIC EQUALIZER", X (0.378f), Y (0.905f), 0.246f * W, 12, 7.5f, Colour (0xff25262a));
        for (int i = 0; i < 5; ++i) drawText (g, "0 dB", X (0.396f + 0.0525f * (float) i) - 20, Y (0.30f) - 30, 40, 10, 7.5f, Colour (0xff25262a));

        drawVents (g, { X (0.143f), Y (0.20f), 0.162f * W, 0.28f * H }, 10, Colour (0xff1b1b1d));
        drawVents (g, { X (0.690f), Y (0.20f), 0.125f * W, 0.28f * H }, 7, Colour (0xff1b1b1d));
        drawBadge (g, { X (0.5f) - 44, Y (0.04f), 88, 22 }, false);
        g.setColour (Colour (0xff4b3fa8)); g.setFont (juce::FontOptions (21.0f, juce::Font::bold | juce::Font::italic));
        g.drawText ("M-PULSE", Rectangle<float> (X (0.113f), Y (0.04f), 130, 26).toNearestInt(), juce::Justification::centredLeft);
        g.setColour (Colour (0xff8a8c93)); g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
        g.drawText ("600", Rectangle<float> (X (0.113f) + 100, Y (0.04f), 60, 26).toNearestInt(), juce::Justification::centredLeft);
        drawText (g, "SIMUL STATE POWER", X (0.70f), Y (0.07f), 0.16f * W, 12, 8.0f, Colour (0xff6d6f75), juce::Justification::centred, juce::Font::italic);
        drawJack (g, X (0.084f), Y (0.30f));
        drawText (g, "INPUT", X (0.084f) - 25, Y (0.30f) - 28, 50, 10, 7.5f, Colour (0xff25262a));
        drawJewel (g, X (0.92f), Y (0.30f), Colour (0xff4aa3ff));
        drawPowerSwitch (g, X (0.92f), Y (0.72f));
        drawText (g, "POWER", X (0.92f) - 25, Y (0.72f) + 14, 50, 10, 7.5f, Colour (0xff25262a));
    }
    else if (skin == 2)   // ---------------------------------------------------------- M9 Carbine: black panel, 9-band slider window
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xff2a2a2d), f.getX(), f.getY(), Colour (0xff101012), f.getX(), f.getBottom(), false));
        g.fillRoundedRectangle (f, 5.0f);
        g.setColour (Colour (0xff4a4a4f)); g.drawRoundedRectangle (f.reduced (0.5f), 5.0f, 1.3f);
        for (float xx : { 0.022f, 0.955f })
        {
            auto r = Rectangle<float> (X (xx), Y (0.10f), 0.023f * W, 0.80f * H);
            g.setGradientFill (juce::ColourGradient (Colour (0xff6c6d73), r.getX(), r.getY(), Colour (0xff1d1d20), r.getRight(), r.getY(), false));
            g.fillRoundedRectangle (r, 5.0f);
        }
        drawVents (g, { X (0.235f), Y (0.20f), 0.10f * W, 0.30f * H }, 5, Colour (0xff050505));
        drawVents (g, { X (0.700f), Y (0.20f), 0.14f * W, 0.30f * H }, 7, Colour (0xff050505));

        auto win = Rectangle<float> (X (0.378f), Y (0.17f), 0.244f * W, 0.76f * H);
        g.setColour (Colour (0xff070708)); g.fillRoundedRectangle (win, 3.0f);
        g.setColour (Colour (0xff5d5d63)); g.drawRoundedRectangle (win, 3.0f, 1.2f);
        drawBadge (g, { X (0.5f) - 44, Y (0.035f), 88, 22 }, true);
        g.setColour (Colour (0xffd5d6da));
        drawText (g, "TRANS-CLASS POWER", X (0.115f), Y (0.06f), 0.20f * W, 11, 8.0f, Colour (0xffc9cad0), juce::Justification::centredLeft, juce::Font::italic);
        drawText (g, "Vacuum Tube Preamplifier  /  MOSFET Power", X (0.115f), Y (0.115f), 0.25f * W, 11, 7.0f, Colour (0xff9fa0a6), juce::Justification::centredLeft, juce::Font::italic);
        g.setColour (Colour (0xfff0eee6)); g.setFont (juce::FontOptions (25.0f, juce::Font::bold | juce::Font::italic));
        g.drawText ("M9 CARBINE", Rectangle<float> (X (0.70f), Y (0.03f), 0.22f * W, 34).toNearestInt(), juce::Justification::centredRight);
        drawJack (g, X (0.083f), Y (0.30f));
        drawText (g, "INPUT", X (0.083f) - 25, Y (0.30f) - 28, 50, 10, 7.5f, Colour (0xffb9bac0));
        drawJewel (g, X (0.93f), Y (0.28f), Colour (0xffa070ff));
        drawPowerSwitch (g, X (0.93f), Y (0.72f));
        drawText (g, "POWER", X (0.93f) - 25, Y (0.72f) + 14, 50, 10, 7.5f, Colour (0xffb9bac0));
    }
    else   // ---------------------------------------------------------------------- Big Block 750: black panel, chrome grille, plate of knobs
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xff222225), f.getX(), f.getY(), Colour (0xff0d0d0f), f.getX(), f.getBottom(), false));
        g.fillRoundedRectangle (f, 5.0f);
        g.setColour (Colour (0xff55565b)); g.drawRoundedRectangle (f.reduced (0.5f), 5.0f, 1.3f);
        drawChromeBar (g, { X (0.008f), Y (0.10f), 0.026f * W, 0.80f * H }, 7.0f);
        drawChromeBar (g, { X (0.966f), Y (0.10f), 0.026f * W, 0.80f * H }, 7.0f);

        auto grille = Rectangle<float> (X (0.22f), Y (0.07f), 0.58f * W, 0.27f * H);
        drawChromeBar (g, grille, 4.0f);
        drawVents (g, { grille.getX() + 8, grille.getY() + 6, 0.235f * W, grille.getHeight() - 12 }, 24, Colour (0xff1a1a1c));
        drawVents (g, { X (0.545f), grille.getY() + 6, 0.245f * W, grille.getHeight() - 12 }, 24, Colour (0xff1a1a1c));
        drawBadge (g, { X (0.5f) - 52, grille.getCentreY() - 15, 104, 30 }, true);

        drawText (g, "M-PULSE", X (0.075f), Y (0.07f), 0.12f * W, 16, 13.0f, Colour (0xffe8e9ec), juce::Justification::centredLeft, juce::Font::bold | juce::Font::italic);
        drawText (g, "SIMUL STATE BASS AMPLIFIER", X (0.075f), Y (0.17f), 0.14f * W, 10, 6.5f, Colour (0xff9fa0a6), juce::Justification::centredLeft, juce::Font::plain);
        g.setColour (Colour (0xffe8e9ec)); g.setFont (juce::FontOptions (22.0f, juce::Font::bold | juce::Font::italic));
        g.drawText ("BIG BLOCK 750", Rectangle<float> (X (0.805f), Y (0.07f), 0.155f * W, 28).toNearestInt(), juce::Justification::centredRight);

        drawJack (g, X (0.097f), Y (0.47f)); drawJack (g, X (0.153f), Y (0.47f));
        drawText (g, "INPUT", X (0.097f) - 25, Y (0.47f) - 29, 50, 10, 7.5f, Colour (0xffd4d5d9));
        drawText (g, "TUNER", X (0.153f) - 25, Y (0.47f) - 29, 50, 10, 7.5f, Colour (0xffd4d5d9));
        g.setColour (Colour (0xff8d8f96).withAlpha (0.85f));
        g.drawRoundedRectangle ({ X (0.250f), Y (0.50f), 0.520f * W, 0.43f * H }, 6.0f, 1.2f);
        drawText (g, "8-STAGE VACUUM TUBE PREAMPLIFIER", X (0.250f), Y (0.86f), 0.52f * W, 12, 7.5f, Colour (0xfff2f2f2));
        drawPowerSwitch (g, X (0.868f), Y (0.34f));
        drawText (g, "POWER", X (0.868f) - 25, Y (0.34f) + 14, 50, 10, 7.5f, Colour (0xffd4d5d9));
        drawJewel (g, X (0.925f), Y (0.34f), Colour (0xff4a7bff));
    }
}
} // namespace

void FaceLnF::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float d = std::min (b.getWidth(), b.getHeight()), r = d * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);

    Colour hi, lo, ring, pointer;
    if (style == 0)      { hi = Colour (0xfff4f4f6); lo = Colour (0xff9a9ca2); ring = Colour (0xff5d5f65); pointer = Colour (0xff202226); }
    else if (style == 1) { hi = Colour (0xff4d4d52); lo = Colour (0xff0b0b0d); ring = Colour (0xff000000); pointer = Colour (0xfff4f4f4); }
    else                 { hi = Colour (0xfffbfbfc); lo = Colour (0xff767980); ring = Colour (0xff34363a); pointer = Colour (0xff17181a); }

    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (c.x - r + 1.5f, c.y - r + 2.5f, d, d);
    g.setGradientFill (juce::ColourGradient (hi, c.x - r * 0.45f, c.y - r * 0.55f, lo, c.x + r * 0.55f, c.y + r * 0.75f, true));
    g.fillEllipse (c.x - r, c.y - r, d, d);
    g.setColour (ring); g.drawEllipse (c.x - r, c.y - r, d, d, 1.5f);
    const float r2 = r * 0.70f;
    g.setGradientFill (juce::ColourGradient (lo.brighter (0.15f), c.x - r2 * 0.5f, c.y - r2 * 0.6f, hi.darker (0.1f), c.x + r2 * 0.6f, c.y + r2 * 0.7f, true));
    g.fillEllipse (c.x - r2, c.y - r2, r2 * 2.0f, r2 * 2.0f);
    g.setColour (ring.withAlpha (0.55f)); g.drawEllipse (c.x - r2, c.y - r2, r2 * 2.0f, r2 * 2.0f, 1.0f);

    juce::Path p; p.addRoundedRectangle (-1.8f, -r * 0.94f, 3.6f, r * 0.62f, 1.4f);
    g.setColour (pointer); g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

void FaceLnF::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = (float) x + (float) w * 0.5f, top = (float) y + 2.0f, bot = (float) (y + h) - 2.0f;
    g.setColour (Colour (0xff000000)); g.fillRoundedRectangle (cx - 2.5f, top, 5.0f, bot - top, 2.5f);
    g.setColour (juce::Colours::white.withAlpha (0.16f)); g.drawLine (cx, top + 2, cx, bot - 2, 1.0f);
    const float mid = (float) y + (float) h * 0.5f;
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.drawLine (cx - 9, mid, cx - 4, mid, 1.0f); g.drawLine (cx + 4, mid, cx + 9, mid, 1.0f);
    const float cw = std::min ((float) w - 1.0f, 22.0f), ch = 12.0f;
    Rectangle<float> cap (cx - cw * 0.5f, pos - ch * 0.5f, cw, ch);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (cap.translated (0, 1.5f), 2.0f);
    g.setGradientFill (juce::ColourGradient (Colour (0xffd9dade), cap.getX(), cap.getY(), Colour (0xff6f7176), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 2.0f);
    g.setColour (Colour (0xff1a1a1c)); g.drawRoundedRectangle (cap, 2.0f, 1.0f);
    g.drawLine (cap.getX() + 3, cap.getCentreY(), cap.getRight() - 3, cap.getCentreY(), 1.3f);
}

void FaceLnF::drawToggleButton (Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const auto r = b.getLocalBounds().toFloat();
    auto sw = Rectangle<float> (0, 0, 32, 15).withCentre ({ r.getCentreX(), r.getY() + 10.0f });
    const bool on = b.getToggleState();
    const auto accent = b.findColour (juce::ToggleButton::tickColourId);
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (sw.translated (0, 1.5f), 7.5f);
    g.setColour (on ? accent : Colour (0xff2b2c30)); g.fillRoundedRectangle (sw, 7.5f);
    g.setColour (juce::Colours::black.withAlpha (0.75f)); g.drawRoundedRectangle (sw, 7.5f, 1.2f);
    const float tx = on ? sw.getRight() - 9.0f : sw.getX() + 9.0f;
    g.setGradientFill (juce::ColourGradient (Colour (0xfff2f2f4), tx - 3, sw.getY(), Colour (0xff80828a), tx + 3, sw.getBottom(), false));
    g.fillEllipse (tx - 6.0f, sw.getCentreY() - 6.0f, 12.0f, 12.0f);
    g.setColour (Colour (0xff2a2b2e)); g.drawEllipse (tx - 6.0f, sw.getCentreY() - 6.0f, 12.0f, 12.0f, 1.0f);
    g.setColour (b.findColour (juce::ToggleButton::textColourId));
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), r.withTrimmedTop (21.0f).toNearestInt(), juce::Justification::centredTop);
}

//==============================================================================
AmpPanel::AmpPanel (APVTS& s) : state (s)
{
    juce::StringArray names;
    for (int i = 0; i < tube::kNumAmps; ++i) names.add (tube::ampSpec (i).name);
    amp.init (*this, s, "amp", names);
    amp.box.onChange = [this] { rebuild(); };
    addAndMakeVisible (brand);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 2) { applyPreset (id - 2); presetBox.setSelectedId (1, juce::dontSendNotification); }
    };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (presetNote);
    rebuild();
}

void AmpPanel::applyPreset (int index)
{
    const auto& spec = tube::ampSpec (model);
    if (index < 0 || index >= (int) spec.presets.size()) return;
    const auto& p = spec.presets[(size_t) index];
    auto set = [this] (const juce::String& id, float realValue)
    {
        if (auto* prm = state.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (realValue));
            prm->endChangeGesture();
        }
    };
    for (int i = 0; i < 10; ++i) { set ("k" + juce::String (i + 1), p.k[i]); set ("s" + juce::String (i + 1), p.s[i]); }
    for (int i = 0; i < 5; ++i) set ("f" + juce::String (i + 1), p.f[i]);
    for (int i = 0; i < 6; ++i) set ("w" + juce::String (i + 1), (float) p.w[i]);
    set ("sel", (float) p.sel);
    if (p.cab >= 0) set ("cabtype", (float) p.cab);
    if (p.mic >= 0) set ("mictype", (float) p.mic);
    if (p.micPos >= 0.0f) set ("micpos", p.micPos);
    if (p.micDist >= 0.0f) set ("micdist", p.micDist);
    styleLabel (presetNote, juce::String (p.name) + ":  " + p.note, juce::Colour (0xffe8e2d0).withAlpha (0.8f), 12.0f,
                juce::Justification::topLeft, false);
}

void AmpPanel::rebuild()
{
    items.clear();
    model = std::clamp (amp.box.getSelectedItemIndex(), 0, tube::kNumAmps - 1);
    const auto& spec = tube::ampSpec (model);
    const auto accent = colourOf (spec.accent), text = colourOf (spec.text);
    const bool skinned = spec.skin != 0;
    styleLabel (brand, spec.brand, juce::Colour (0xffe8e2d0).withAlpha (0.7f), 11.0f, juce::Justification::centredLeft);

    presetBox.clear (juce::dontSendNotification);
    presetBox.addItem ("Reference settings...", 1);
    for (size_t i = 0; i < spec.presets.size(); ++i) presetBox.addItem (spec.presets[i].name, (int) i + 2);
    presetBox.setSelectedId (1, juce::dontSendNotification);
    presetBox.setVisible (! spec.presets.empty());
    styleLabel (presetNote, spec.presets.empty() ? "" : "Pick a reference setting above to load dial positions, cab and mic. "
                "They are starting points read from the clip photos and trimmed against the clip's spectrum; adjust to taste.",
                juce::Colour (0xffe8e2d0).withAlpha (0.55f), 12.0f, juce::Justification::topLeft, false);

    for (const auto& c : spec.controls)
    {
        auto it = std::make_unique<Item>();
        it->spec = c;
        const bool placed = skinned && c.x >= 0.0f;
        const auto labelCol = c.lblCol != 0 ? juce::Colour (c.lblCol) : skinText (spec.skin == 1 ? 1 : 2);
        switch (c.kind)
        {
            case tube::CtlKind::Knob:
                it->knob = std::make_unique<Knob>();
                it->knob->init (*this, state, c.id, c.label, juce::Slider::RotaryVerticalDrag, accent, text);
                if (placed)
                {
                    auto& k = *it->knob;
                    k.slider.setLookAndFeel (&lnfFor (spec.skin));
                    k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                    k.slider.setPopupDisplayEnabled (true, true, this);
                    k.slider.setRotaryParameters (kPi * 1.25f, kPi * 2.75f, true);
                    styleLabel (k.label, c.label, labelCol, 9.5f);
                    k.label.setVisible (c.lbl != 2 && c.label[0] != 0);
                    if (c.items[0] != 0)
                    {
                        const auto names = juce::StringArray::fromTokens (c.items, "|", "");
                        k.slider.textFromValueFunction = [names] (double v) { return names[std::clamp ((int) std::lround (v), 0, names.size() - 1)]; };
                    }
                }
                break;
            case tube::CtlKind::Slider:
                it->knob = std::make_unique<Knob>();
                it->knob->init (*this, state, c.id, c.label, juce::Slider::LinearVertical, accent, text, 44);
                if (placed)
                {
                    auto& k = *it->knob;
                    k.slider.setLookAndFeel (&lnfFor (spec.skin));
                    k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                    k.slider.setPopupDisplayEnabled (true, true, this);
                    styleLabel (k.label, c.label, labelCol, 8.5f);
                }
                else if (c.freqId[0] != 0)
                {
                    it->freq = std::make_unique<Knob>();
                    it->freq->init (*this, state, c.freqId, "FREQ", juce::Slider::RotaryVerticalDrag, accent, text, 44);
                }
                break;
            case tube::CtlKind::Switch:
                it->sw = std::make_unique<Toggle>();
                it->sw->init (*this, state, c.id, c.label, accent, text);
                if (placed)
                {
                    it->sw->button.setLookAndFeel (&lnfFor (spec.skin));
                    it->sw->button.setColour (juce::ToggleButton::textColourId, skinText (spec.skin == 1 ? 1 : 2));
                }
                break;
            case tube::CtlKind::Select:
            {
                it->sel = std::make_unique<Combo>();
                it->sel->init (*this, state, c.id, juce::StringArray::fromTokens (c.items, "|", ""));
                it->caption = std::make_unique<juce::Label>();
                styleLabel (*it->caption, c.label, text, 11.0f);
                addAndMakeVisible (*it->caption);
                break;
            }
        }
        items.push_back (std::move (it));
    }
    resized();
    repaint();
}

void AmpPanel::paint (juce::Graphics& g)
{
    const auto& spec = tube::ampSpec (model);
    auto r = getLocalBounds().toFloat();
    g.setColour (colourOf (spec.bg)); g.fillRoundedRectangle (r, 8.0f);
    if (spec.skin != 0) { paintFaceplate (g, spec.skin, face); return; }
    g.setColour (colourOf (spec.panel)); g.fillRoundedRectangle (r.reduced (6.0f), 6.0f);
    g.setColour (colourOf (spec.accent).withAlpha (0.8f));
    g.fillRect (r.reduced (6.0f).removeFromTop (3.0f));
}

void AmpPanel::resized()
{
    const auto& spec = tube::ampSpec (model);
    auto area = getLocalBounds().reduced (18, 14);
    auto head = area.removeFromTop (30);
    amp.box.setBounds (head.removeFromLeft (260).reduced (0, 2));
    head.removeFromLeft (14);
    presetBox.setBounds (head.removeFromRight (300).reduced (0, 2));
    head.removeFromRight (10);
    brand.setBounds (head);
    area.removeFromTop (6);

    if (spec.skin != 0)
    {
        const int w = area.getWidth(), h = (int) std::lround ((float) w * spec.aspect);
        face = area.removeFromTop (h).toFloat();
        for (auto& it : items)
        {
            const auto& c = it->spec;
            if (c.x < 0.0f) continue;
            const float cx = face.getX() + c.x * face.getWidth(), cy = face.getY() + c.y * face.getHeight(), d = c.d;
            switch (c.kind)
            {
                case tube::CtlKind::Knob:
                    it->knob->slider.setBounds ((int) (cx - d * 0.5f), (int) (cy - d * 0.5f), (int) d, (int) d);
                    it->knob->label.setBounds ((int) (cx - 46), (int) (c.lbl == 1 ? cy + d * 0.5f + 1 : cy - d * 0.5f - 13), 92, 12);
                    break;
                case tube::CtlKind::Slider:
                    it->knob->slider.setBounds ((int) (cx - 12), (int) (cy - d * 0.5f), 24, (int) d);
                    it->knob->label.setBounds ((int) (cx - 15), (int) (cy + d * 0.5f + 1), 30, 11);
                    break;
                case tube::CtlKind::Switch:
                    it->sw->button.setBounds ((int) (cx - 36), (int) (cy - 10), 72, 36);
                    break;
                default: break;
            }
        }
        area.removeFromTop (14);
        presetNote.setBounds (area.removeFromTop (70));
        return;
    }
    face = {};
    presetNote.setBounds ({});

    std::vector<Item*> knobs, sliders, switches, selects;
    for (auto& it : items)
    {
        switch (it->spec.kind)
        {
            case tube::CtlKind::Knob:   knobs.push_back (it.get()); break;
            case tube::CtlKind::Slider: sliders.push_back (it.get()); break;
            case tube::CtlKind::Switch: switches.push_back (it.get()); break;
            case tube::CtlKind::Select: selects.push_back (it.get()); break;
        }
    }

    // knobs: up to 8 per row
    const int perRow = 8;
    const int rows = knobs.empty() ? 0 : ((int) knobs.size() + perRow - 1) / perRow;
    const int knobH = sliders.empty() ? 170 : 130;
    for (int r = 0; r < rows; ++r)
    {
        auto row = area.removeFromTop (knobH);
        const int inRow = std::min (perRow, (int) knobs.size() - r * perRow);
        const int w = std::min (row.getWidth() / std::max (inRow, 1), 130);
        for (int i = 0; i < inRow; ++i)
        {
            auto col = row.removeFromLeft (w);
            auto* k = knobs[(size_t) (r * perRow + i)];
            k->knob->label.setBounds (col.removeFromTop (22));
            k->knob->slider.setBounds (col);
        }
    }

    // switches + selectors on one strip
    auto strip = area.removeFromTop (38).reduced (0, 4);
    for (auto* s : selects)
    {
        s->caption->setBounds (strip.removeFromLeft (80));
        s->sel->box.setBounds (strip.removeFromLeft (130).reduced (0, 1));
        strip.removeFromLeft (14);
    }
    for (auto* s : switches) { s->sw->button.setBounds (strip.removeFromLeft (124)); }

    // sliders along the bottom
    if (! sliders.empty())
    {
        area.removeFromTop (4);
        const int w = std::min (area.getWidth() / (int) sliders.size(), 92);
        for (auto* s : sliders)
        {
            auto col = area.removeFromLeft (w);
            if (s->freq) { s->freq->label.setBounds (col.removeFromTop (14)); s->freq->slider.setBounds (col.removeFromTop (64)); }
            s->knob->label.setBounds (col.removeFromBottom (16));
            s->knob->slider.setBounds (col);
        }
    }
}

//==============================================================================
PedalPanel::PedalPanel (APVTS& s, int slotIndex) : slot (slotIndex)
{
    juce::StringArray names;
    for (int i = 0; i < tube::kNumFx; ++i) names.add (tube::fxInfo (i).name);
    const juce::String id = "s" + juce::String (slot + 1);
    type.init (*this, s, id + "type", names);
    on.init (*this, s, id + "on", "ON", kAmber, kCream);
    for (int k = 0; k < tube::kMaxKnobs; ++k)
        knobs[(size_t) k].init (*this, s, id + "p" + juce::String (k + 1), "", juce::Slider::RotaryVerticalDrag,
                                kAmber, juce::Colour (0xfff5f5f5), 52);
    type.box.onChange = [this] { refresh(); };
    styleLabel (title, slot < 4 ? "PEDAL " + juce::String (slot + 1) + "  -  BEFORE AMP" : "EFFECT " + juce::String (slot - 3) + "  -  AFTER CAB",
                kCream.withAlpha (0.7f), 12.0f, juce::Justification::centredLeft);
    addAndMakeVisible (title);
    refresh();
}

void PedalPanel::refresh()
{
    const auto& info = tube::fxInfo (type.box.getSelectedItemIndex());
    for (int k = 0; k < tube::kMaxKnobs; ++k)
    {
        auto& kn = knobs[(size_t) k];
        const bool used = k < info.knobs;
        kn.slider.setVisible (used); kn.label.setVisible (used);
        if (used) kn.label.setText (info.labels[k], juce::dontSendNotification);
    }
    resized(); repaint();
}

void PedalPanel::paint (juce::Graphics& g)
{
    const auto& info = tube::fxInfo (type.box.getSelectedItemIndex());
    g.setColour (juce::Colour (0xff17120d)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    auto body = getLocalBounds().toFloat().reduced (60.0f, 54.0f);
    body.setHeight (body.getHeight() - 8.0f);
    const auto col = colourOf (info.color);
    g.setGradientFill (juce::ColourGradient (col.brighter (0.15f), body.getX(), body.getY(), col.darker (0.35f), body.getX(), body.getBottom(), false));
    g.fillRoundedRectangle (body, 14.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawRoundedRectangle (body, 14.0f, 2.0f);
    // footswitch + LED
    g.setColour (juce::Colour (0xffc7c7c7)); g.fillEllipse (body.getCentreX() - 22, body.getBottom() - 56, 44, 44);
    g.setColour (juce::Colour (0xff6a6a6a)); g.drawEllipse (body.getCentreX() - 22, body.getBottom() - 56, 44, 44, 3.0f);
    g.setColour (on.button.getToggleState() && info.knobs > 0 ? juce::Colour (0xffff3030) : juce::Colour (0xff501010));
    g.fillEllipse (body.getCentreX() - 6, body.getY() + 12, 12, 12);
    const bool light = col.getPerceivedBrightness() > 0.6f;
    g.setColour (light ? juce::Colours::black : juce::Colours::white);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText (info.name, body.withTrimmedTop (28.0f).withHeight (28.0f).toNearestInt(), juce::Justification::centred);
}

void PedalPanel::resized()
{
    auto area = getLocalBounds().reduced (16, 10);
    auto top = area.removeFromTop (30);
    title.setBounds (top.removeFromLeft (230));
    type.box.setBounds (top.removeFromLeft (330).reduced (0, 2));
    top.removeFromLeft (10);
    on.button.setBounds (top.removeFromLeft (80));

    auto body = getLocalBounds().reduced (60, 54);
    body.removeFromTop (62); body.removeFromBottom (70);
    const int n = tube::fxInfo (type.box.getSelectedItemIndex()).knobs;
    if (n == 0) return;
    const int perRow = n > 4 ? (n + 1) / 2 : n, rows = n > 4 ? 2 : 1;
    const int rowH = body.getHeight() / rows;
    for (int r = 0; r < rows; ++r)
    {
        auto row = body.removeFromTop (rowH);
        const int inRow = std::min (perRow, n - r * perRow);
        const int w = std::min (row.getWidth() / std::max (inRow, 1), 120);
        row.reduce ((row.getWidth() - w * inRow) / 2, 0);
        for (int i = 0; i < inRow; ++i)
        {
            auto col = row.removeFromLeft (w);
            auto& k = knobs[(size_t) (r * perRow + i)];
            k.label.setBounds (col.removeFromTop (18));
            k.slider.setBounds (col);
        }
    }
}

//==============================================================================
CabPanel::CabPanel (APVTS& s)
{
    juce::StringArray cabs, mics, rooms;
    for (int i = 0; i < tube::kNumCabs; ++i) cabs.add (tube::cabModel (i).name);
    for (int i = 0; i < tube::kNumMics; ++i) mics.add (tube::micModel (i).name);
    for (int i = 0; i < tube::RoomMic::kNumRooms; ++i) rooms.add (tube::RoomMic::roomName (i));
    const auto text = kCream;
    cabOn.init (*this, s, "cab", "CABINET ON", kAmber, text);
    cab.init (*this, s, "cabtype", cabs);
    mic.init (*this, s, "mictype", mics);
    roomType.init (*this, s, "roomtype", rooms);
    pos.init (*this, s, "micpos", "MIC POSITION", juce::Slider::RotaryVerticalDrag, kAmber, text);
    dist.init (*this, s, "micdist", "MIC DISTANCE", juce::Slider::RotaryVerticalDrag, kAmber, text);
    tweeter.init (*this, s, "tweeter", "TWEETER", juce::Slider::RotaryVerticalDrag, kAmber, text);
    roomLevel.init (*this, s, "roomlevel", "ROOM LEVEL", juce::Slider::RotaryVerticalDrag, kAmber, text);
    roomDist.init (*this, s, "roomdist", "ROOM DISTANCE", juce::Slider::RotaryVerticalDrag, kAmber, text);
    roomTone.init (*this, s, "roomtone", "ROOM TONE", juce::Slider::RotaryVerticalDrag, kAmber, text);
    styleLabel (cabLabel, "CABINET", text, 12.0f, juce::Justification::centredRight);
    styleLabel (micLabel, "MICROPHONE", text, 12.0f, juce::Justification::centredRight);
    styleLabel (roomLabel, "ROOM / AMBIENCE MIC", kAmber, 12.0f, juce::Justification::centredLeft);
    styleLabel (roomTypeLabel, "ROOM", text, 12.0f, juce::Justification::centredRight);
    for (auto* l : { &cabLabel, &micLabel, &roomLabel, &roomTypeLabel }) addAndMakeVisible (l);
}

void CabPanel::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xff17120d)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    g.setColour (kAmber.withAlpha (0.35f));
    g.drawLine (20.0f, 250.0f, (float) getWidth() - 20.0f, 250.0f, 1.0f);
}

void CabPanel::resized()
{
    auto area = getLocalBounds().reduced (20, 12);
    auto r0 = area.removeFromTop (28);
    cabOn.button.setBounds (r0.removeFromLeft (200));
    auto r1 = area.removeFromTop (30);
    cabLabel.setBounds (r1.removeFromLeft (110)); cab.box.setBounds (r1.removeFromLeft (330).reduced (4, 2));
    auto r2 = area.removeFromTop (30);
    micLabel.setBounds (r2.removeFromLeft (110)); mic.box.setBounds (r2.removeFromLeft (330).reduced (4, 2));
    area.removeFromTop (6);
    auto knobs = area.removeFromTop (150);
    for (auto* k : { &pos, &dist, &tweeter })
    {
        auto col = knobs.removeFromLeft (130);
        k->label.setBounds (col.removeFromTop (20)); k->slider.setBounds (col);
    }
    area.removeFromTop (22);
    auto r3 = area.removeFromTop (28);
    roomLabel.setBounds (r3.removeFromLeft (220));
    roomTypeLabel.setBounds (r3.removeFromLeft (60)); roomType.box.setBounds (r3.removeFromLeft (150).reduced (4, 2));
    auto rk = area.removeFromTop (150);
    for (auto* k : { &roomLevel, &roomDist, &roomTone })
    {
        auto col = rk.removeFromLeft (130);
        k->label.setBounds (col.removeFromTop (20)); k->slider.setBounds (col);
    }
}

//==============================================================================
InputPanel::InputPanel (APVTS& s, tube::Tuner& t) : state (s), tuner (t)
{
    tunerOn.init (*this, s, "tuner", "TUNER ON  (mutes output)", kAmber, kCream);
    inch.init (*this, s, "inch", { "Left", "Right", "Left + Right" });
    trim.init (*this, s, "input", "INPUT TRIM", juce::Slider::RotaryVerticalDrag, kAmber, kCream);
    ref.init (*this, s, "tuneref", "REFERENCE A4", juce::Slider::RotaryVerticalDrag, kAmber, kCream);
    styleLabel (inLabel, "INPUT CHANNEL", kCream, 12.0f, juce::Justification::centredRight);
    addAndMakeVisible (inLabel);
}

void InputPanel::timerCallback()
{
    const auto r = tuner.detect (paramValue (state, "tuneref"));
    if (r.valid) { result = r; holdFrames = 12; }
    else if (holdFrames > 0) --holdFrames;
    else result.valid = false;
    repaint();
}

void InputPanel::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xff17120d)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    auto box = juce::Rectangle<float> (20.0f, 60.0f, 520.0f, 250.0f);
    g.setColour (juce::Colour (0xff0b0907)); g.fillRoundedRectangle (box, 10.0f);
    g.setColour (kAmber.withAlpha (0.5f)); g.drawRoundedRectangle (box, 10.0f, 1.5f);

    const bool on = paramValue (state, "tuner") > 0.5f;
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.setColour (on ? kAmber : kCream.withAlpha (0.4f));
    g.drawText (on ? "TUNER ACTIVE - OUTPUT MUTED" : "TUNER (switch on to mute the output while tuning)", box.removeFromTop (30.0f).toNearestInt(), juce::Justification::centred);

    if (result.valid)
    {
        const bool inTune = std::abs (result.cents) < 4.0f;
        g.setColour (inTune ? juce::Colour (0xff59d96a) : kCream);
        g.setFont (juce::FontOptions (84.0f, juce::Font::bold));
        g.drawText (juce::String (tube::Tuner::noteName (result.midi)), box.removeFromTop (110.0f).toNearestInt(), juce::Justification::centred);
        g.setFont (juce::FontOptions (16.0f));
        g.setColour (kCream.withAlpha (0.8f));
        g.drawText (juce::String (result.freq, 1) + " Hz     " + juce::String (result.cents, 1) + " cents", box.removeFromTop (24.0f).toNearestInt(), juce::Justification::centred);

        auto bar = box.reduced (30.0f, 10.0f).withHeight (36.0f);
        g.setColour (juce::Colour (0xff2a231b)); g.fillRoundedRectangle (bar, 6.0f);
        g.setColour (kCream.withAlpha (0.5f)); g.fillRect (bar.getCentreX() - 1.0f, bar.getY(), 2.0f, bar.getHeight());
        const float x = bar.getCentreX() + std::clamp (result.cents, -50.0f, 50.0f) / 50.0f * (bar.getWidth() * 0.5f - 8.0f);
        g.setColour (inTune ? juce::Colour (0xff59d96a) : kAmber);
        g.fillRoundedRectangle (x - 5.0f, bar.getY() + 3.0f, 10.0f, bar.getHeight() - 6.0f, 3.0f);
        g.setFont (juce::FontOptions (11.0f)); g.setColour (kCream.withAlpha (0.6f));
        g.drawText ("flat", bar.toNearestInt().withTrimmedRight (bar.getWidth() - 40), juce::Justification::centredLeft);
        g.drawText ("sharp", bar.toNearestInt().withTrimmedLeft (bar.getWidth() - 40), juce::Justification::centredRight);
    }
    else
    {
        g.setColour (kCream.withAlpha (0.35f));
        g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
        g.drawText ("play a note", box.reduced (0, 40).toNearestInt(), juce::Justification::centred);
    }
}

void InputPanel::resized()
{
    auto area = getLocalBounds().reduced (20, 12);
    tunerOn.button.setBounds (area.removeFromTop (30).removeFromLeft (260));
    area.removeFromTop (290);
    auto r = area.removeFromTop (30);
    inLabel.setBounds (r.removeFromLeft (130)); inch.box.setBounds (r.removeFromLeft (150).reduced (4, 2));
    auto side = getLocalBounds().reduced (20, 20).removeFromRight (280);
    auto k1 = side.removeFromTop (150), k2 = side.removeFromTop (150);
    trim.label.setBounds (k1.removeFromTop (20)); trim.slider.setBounds (k1);
    ref.label.setBounds (k2.removeFromTop (20)); ref.slider.setBounds (k2);
}

//==============================================================================
OutputPanel::OutputPanel (APVTS& s)
{
    diMode.init (*this, s, "dimode", { "Off", "Pre-EQ (clean)", "Post-EQ (preamp)" });
    split.init (*this, s, "displit", "SPLIT: L = DI, R = AMP / CAB", kAmber, kCream);
    output.init (*this, s, "output", "OUTPUT", juce::Slider::RotaryVerticalDrag, kAmber, kCream);
    diLevel.init (*this, s, "dilevel", "DI LEVEL", juce::Slider::RotaryVerticalDrag, kAmber, kCream);
    diBlend.init (*this, s, "diblend", "DI / CAB BLEND", juce::Slider::RotaryVerticalDrag, kAmber, kCream);
    styleLabel (diLabel, "DI MODE", kCream, 12.0f, juce::Justification::centredRight);
    addAndMakeVisible (diLabel);
}

void OutputPanel::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xff17120d)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    g.setColour (kCream.withAlpha (0.55f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawFittedText ("DI: Pre-EQ taps the clean signal after your pedals. Post-EQ taps the amp after its preamp, EQ and compressor, before the power stage. "
                      "Blend 0 = amp/cab only, 10 = DI only. Split mode sends the DI to the left channel and the amp/cab to the right, for recording both.",
                      juce::Rectangle<int> (20, getHeight() - 70, getWidth() - 40, 56), juce::Justification::topLeft, 3);
}

void OutputPanel::resized()
{
    auto area = getLocalBounds().reduced (20, 14);
    auto r = area.removeFromTop (30);
    diLabel.setBounds (r.removeFromLeft (100)); diMode.box.setBounds (r.removeFromLeft (200).reduced (4, 2));
    r.removeFromLeft (20); split.button.setBounds (r.removeFromLeft (300));
    area.removeFromTop (10);
    auto knobs = area.removeFromTop (170);
    for (auto* k : { &output, &diLevel, &diBlend })
    {
        auto col = knobs.removeFromLeft (150);
        k->label.setBounds (col.removeFromTop (20)); k->slider.setBounds (col);
    }
}

//==============================================================================
ChainStrip::ChainStrip (APVTS& s) : state (s) { startTimerHz (10); }

juce::Rectangle<float> ChainStrip::tileBounds (int i) const
{
    const float gap = 14.0f, w = ((float) getWidth() - gap * (kTiles + 1)) / (float) kTiles;
    return { gap + (float) i * (w + gap), 8.0f, w, (float) getHeight() - 16.0f };
}

void ChainStrip::paint (juce::Graphics& g)
{
    for (int i = 0; i < kTiles; ++i)
    {
        const auto r = tileBounds (i);
        if (i < kTiles - 1)
        {
            const float y = r.getCentreY();
            g.setColour (kCream.withAlpha (0.35f));
            g.drawLine (r.getRight(), y, r.getRight() + 14.0f, y, 2.0f);
        }
        juce::String name; juce::Colour col (0xff2c2620); bool power = false, hasLed = false, lit = false;
        const int slot = slotOfTile (i);
        if (slot >= 0)
        {
            const int type = (int) paramValue (state, "s" + juce::String (slot + 1) + "type");
            const auto& info = tube::fxInfo (type);
            name = type == 0 ? "empty" : info.name; col = type == 0 ? juce::Colour (0xff25201a) : colourOf (info.color);
            hasLed = type > 0; lit = paramValue (state, "s" + juce::String (slot + 1) + "on") > 0.5f; power = hasLed;
        }
        else if (i == 0) { name = paramValue (state, "tuner") > 0.5f ? "TUNER ON" : "INPUT / TUNER"; col = juce::Colour (0xff3a3128); }
        else if (i == 5) { name = tube::ampSpec ((int) paramValue (state, "amp")).name; col = colourOf (tube::ampSpec ((int) paramValue (state, "amp")).accent).darker (0.5f); }
        else if (i == 6) { name = paramValue (state, "cab") > 0.5f ? "CAB & MIC" : "CAB (off)"; col = juce::Colour (0xff4a3b2a); }
        else { name = "OUTPUT / DI"; col = juce::Colour (0xff3a3128); }

        g.setColour (col.withMultipliedBrightness (power && ! lit ? 0.5f : 1.0f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (i == selected ? kAmber : juce::Colours::black.withAlpha (0.6f));
        g.drawRoundedRectangle (r.reduced (1.0f), 8.0f, i == selected ? 3.0f : 1.5f);
        const bool light = col.getPerceivedBrightness() > 0.62f;
        g.setColour (light ? juce::Colours::black : juce::Colours::white);
        g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
        g.drawFittedText (name, r.reduced (6.0f, 18.0f).toNearestInt(), juce::Justification::centred, 3, 0.8f);
        if (hasLed)
        {
            g.setColour (lit ? juce::Colour (0xffff3030) : juce::Colour (0xff501010));
            g.fillEllipse (r.getX() + 7.0f, r.getY() + 7.0f, 10.0f, 10.0f);
        }
        g.setColour ((light ? juce::Colours::black : juce::Colours::white).withAlpha (0.5f));
        g.setFont (juce::FontOptions (9.5f));
        g.drawText (i == 0 ? "IN" : i == 5 ? "AMP" : i == 6 ? "CAB" : i == 11 ? "OUT" : (slot < 4 ? "PRE" : "POST"),
                    r.toNearestInt().withTrimmedLeft (22).removeFromTop (18), juce::Justification::centredLeft);
    }
}

void ChainStrip::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < kTiles; ++i)
    {
        const auto r = tileBounds (i);
        if (! r.contains (e.position)) continue;
        const int slot = slotOfTile (i);
        if (slot >= 0 && juce::Rectangle<float> (r.getX(), r.getY(), 24.0f, 24.0f).contains (e.position))
        {
            if (auto* p = state.getParameter ("s" + juce::String (slot + 1) + "on"))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
                p->endChangeGesture();
            }
            return;
        }
        selected = i;
        if (onSelect) onSelect (i);
        repaint();
        return;
    }
}
} // namespace ui

//==============================================================================
ValveBassEditor::ValveBassEditor (ValveBassProcessor& p)
    : AudioProcessorEditor (&p), proc (p), strip (p.apvts), inputPanel (p.apvts, p.tuner),
      ampPanel (p.apvts), cabPanel (p.apvts), outPanel (p.apvts)
{
    for (int s = 0; s < kNumSlots; ++s)
    {
        pedals[(size_t) s] = std::make_unique<ui::PedalPanel> (p.apvts, s);
        addChildComponent (*pedals[(size_t) s]);
    }
    for (auto* c : std::initializer_list<juce::Component*> { &inputPanel, &ampPanel, &cabPanel, &outPanel })
        addChildComponent (c);
    addAndMakeVisible (strip);
    strip.onSelect = [this] (int tile) { select (tile); };
    setSize (1100, 680);
    select (5);
}

void ValveBassEditor::select (int tile)
{
    if (current) current->setVisible (false);
    switch (tile)
    {
        case 0:  current = &inputPanel; break;
        case 5:  current = &ampPanel; break;
        case 6:  current = &cabPanel; break;
        case 11: current = &outPanel; break;
        default: current = pedals[(size_t) (tile >= 1 && tile <= 4 ? tile - 1 : tile - 3)].get(); break;
    }
    strip.selected = tile;
    current->setVisible (true);
    resized();
}

void ValveBassEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2118), 0, 0, juce::Colour (0xff120d09), 0, (float) getHeight(), false));
    g.fillAll();
    g.setColour (kAmber);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("VALVEBASS", 20, 8, 300, 30, juce::Justification::centredLeft);
    g.setColour (kCream.withAlpha (0.5f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("click a block to edit it   |   click the red LED on a pedal to switch it on / off", 20, 36, 600, 16, juce::Justification::centredLeft);
}

void ValveBassEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (58);
    strip.setBounds (area.removeFromTop (96));
    area.reduce (10, 6);
    for (auto* c : std::initializer_list<juce::Component*> { &inputPanel, &ampPanel, &cabPanel, &outPanel })
        c->setBounds (area);
    for (auto& p : pedals) p->setBounds (area);
}
