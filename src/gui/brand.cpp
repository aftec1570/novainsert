#include "gui/brand.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include "gui/controls.hpp"

namespace ni::gui
{
namespace
{
// The website's mark (hillsidestudio.io), flat, in 64-unit coordinates: a dark disc with a gold ring, three hill curves, a spark.
constexpr double kCurveW[3] = { 2.6, 1.9, 1.4 }, kCurveA[3] = { 1.0, 0.72, 0.48 };
constexpr double kSpark[8][2] = { { 32, 9 }, { 33.5, 18.5 }, { 43, 20 }, { 33.5, 21.5 }, { 32, 31 }, { 30.5, 21.5 }, { 21, 20 }, { 30.5, 18.5 } };
// aged print: worn brass instead of bright gold, a dimmed spark, specks and a few fine scratches on top
constexpr int kDisc[3] = { 24, 24, 26 }, kGold[3] = { 158, 138, 98 }, kSparkRgb[3] = { 200, 194, 176 };
constexpr int kWearDark[3] = { 40, 40, 42 }, kWearLight[3] = { 215, 212, 204 };

struct Wear { double x0, y0, x1, y1, w, a; bool light, speck; };   // a speck is a segment of zero length (a dot of diameter w)
std::vector<Wear> wear()
{
    std::vector<Wear> out;
    std::uint32_t s = 0x4e6f7661u;   // "Nova": the same sequence as the Nova70 faceplate
    auto rnd = [&s] { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0; };
    for (int i = 0; i < 90; ++i)   // rubbed-off specks, denser towards the rim
    {
        const double ang = rnd() * 6.283185307179586, rr = 31.5 * std::sqrt (0.2 + 0.8 * rnd());
        const double x = 32 + rr * std::cos (ang), y = 32 + rr * std::sin (ang);
        const double w = 0.8 + 1.8 * rnd(), a = 0.6 + 0.4 * rnd();
        out.push_back ({ x, y, x, y, w, a, false, true });
    }
    for (int i = 0; i < 22; ++i)   // light dust
    {
        const double x = 2 + 60 * rnd(), y = 2 + 60 * rnd();
        const double w = 0.5 + 0.9 * rnd(), a = 0.25 + 0.35 * rnd();
        out.push_back ({ x, y, x, y, w, a, true, true });
    }
    for (int i = 0; i < 5; ++i)   // light hairline scratches
    {
        const double x = 6 + 52 * rnd(), y = 6 + 52 * rnd(), ang = rnd() * 3.14159, len = 10 + 18 * rnd();
        const double w = 0.4 + 0.3 * rnd(), a = 0.22 + 0.25 * rnd();
        out.push_back ({ x, y, x + len * std::cos (ang), y + len * std::sin (ang), w, a, true, false });
    }
    return out;
}

// curve i (0 top .. 2 bottom) as a polyline, cut to the disc (radius 29 around 32,32): two cubic segments, as on the website
std::vector<juce::Point<double>> curve (int i)
{
    static const double C[3][14] = { { 0, 45, 13, 45, 20, 23, 32, 23, 43, 23, 47, 37, 64, 35 },
                                     { 0, 52, 15, 52, 24, 34, 36, 34, 47, 34, 51, 45, 64, 44 },
                                     { 0, 59, 17, 59, 28, 45, 40, 45, 51, 45, 55, 53, 64, 52 } };
    std::vector<juce::Point<double>> out;
    const double* c = C[std::clamp (i, 0, 2)];
    for (int seg = 0; seg < 2; ++seg)
    {
        const double* q = c + seg * 6;   // start point, then the two controls and the end
        for (int k = seg == 0 ? 0 : 1; k <= 48; ++k)
        {
            const double t = k / 48.0, u = 1 - t, a = u * u * u, b = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t;
            const juce::Point<double> p { a * q[0] + b * q[2] + d * q[4] + e * q[6], a * q[1] + b * q[3] + d * q[5] + e * q[7] };
            if ((p.x - 32) * (p.x - 32) + (p.y - 32) * (p.y - 32) <= 29.0 * 29.0) out.push_back (p);
        }
    }
    return out;
}

juce::Colour rgb (const int* c, double alpha = 1.0) { return juce::Colour ((juce::uint8) c[0], (juce::uint8) c[1], (juce::uint8) c[2], (float) alpha); }

juce::Font badgeFont() { return uiFont (10.5f, false, 0.12f); }
constexpr const char* kBadgeText = "hillsidestudio.io";
} // namespace

void drawHillsideLogo (juce::Graphics& g, juce::Point<float> centre, float ringRadius)
{
    const float k = ringRadius / 30.0f, ox = centre.x - 32.0f * k, oy = centre.y - 32.0f * k;
    auto pt = [&] (double x, double y) { return juce::Point<float> (ox + (float) x * k, oy + (float) y * k); };
    juce::Graphics::ScopedSaveState state (g);

    g.setColour (rgb (kDisc));
    g.fillEllipse (ox + 2 * k, oy + 2 * k, 60 * k, 60 * k);
    for (int i = 0; i < 3; ++i)   // the curves blended onto the disc so they stay opaque
    {
        const auto pts = curve (i);
        if (pts.size() < 2) continue;
        juce::Path p;
        for (size_t j = 0; j < pts.size(); ++j) { const auto q = pt (pts[j].x, pts[j].y); if (j) p.lineTo (q); else p.startNewSubPath (q); }
        const double a = kCurveA[i];
        g.setColour (juce::Colour ((juce::uint8) std::lround (kDisc[0] + (kGold[0] - kDisc[0]) * a), (juce::uint8) std::lround (kDisc[1] + (kGold[1] - kDisc[1]) * a),
                                   (juce::uint8) std::lround (kDisc[2] + (kGold[2] - kDisc[2]) * a)));
        g.strokePath (p, juce::PathStrokeType ((float) kCurveW[i] * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (rgb (kGold));
    g.drawEllipse (ox + 2 * k, oy + 2 * k, 60 * k, 60 * k, 2 * k);
    {
        juce::Path spark;
        for (int j = 0; j < 8; ++j) { const auto q = pt (kSpark[j][0], kSpark[j][1]); if (j) spark.lineTo (q); else spark.startNewSubPath (q); }
        spark.closeSubPath();
        g.setColour (rgb (kSparkRgb));
        g.fillPath (spark);
    }
    for (const Wear& w : wear())   // the wear: specks and scratches
    {
        g.setColour (rgb (w.light ? kWearLight : kWearDark, w.a));
        if (w.speck)
        {
            const auto c = pt (w.x0, w.y0);
            const float d = (float) w.w * k;
            g.fillEllipse (c.x - d * 0.5f, c.y - d * 0.5f, d, d);
        }
        else
            g.drawLine (juce::Line<float> (pt (w.x0, w.y0), pt (w.x1, w.y1)), (float) w.w * k);
    }
}

// ---- BrandBadge ----
BrandBadge::BrandBadge()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip ("hillsidestudio.io: opens the Hillside Studios website in your browser");
}

int BrandBadge::idealWidth() const
{
    return 1 + (int) std::ceil (2.0f * kRingR) + 1 + 5 + juce::GlyphArrangement::getStringWidthInt (badgeFont(), kBadgeText) + 1;
}

void BrandBadge::paint (juce::Graphics& g)
{
    const float cy = (float) getHeight() * 0.5f;
    drawHillsideLogo (g, { 1.0f + kRingR, cy }, kRingR);
    g.setFont (badgeFont());
    g.setColour (hover_ ? ink::cream : ink::label);
    const int x = 1 + (int) std::ceil (2.0f * kRingR) + 1 + 5;
    g.drawText (kBadgeText, x, 0, getWidth() - x, getHeight(), juce::Justification::centredLeft, false);
}

void BrandBadge::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown() || ! getLocalBounds().contains (e.getPosition())) return;
    if (onClick) onClick();
    else juce::URL (kBrandUrl).launchInDefaultBrowser();
}

// ---- NoticePart / UpdateNotice ----
NoticePart::NoticePart (Kind k) : kind_ (k) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

static juce::Font noticeFont (NoticePart::Kind k)
{
    return k == NoticePart::Kind::Link ? uiFont (10.0f, true, 0.2f) : uiFont (11.0f, false, 0.1f);
}

int NoticePart::idealWidth() const
{
    return kind_ == Kind::Close ? 16 : juce::GlyphArrangement::getStringWidthInt (noticeFont (kind_), text_) + 2;
}

void NoticePart::paint (juce::Graphics& g)
{
    const auto c = kind_ == Kind::Close ? (hover_ ? ink::warn : ink::warn.withAlpha (0.75f)) : (hover_ && kind_ == Kind::Link ? ink::warn.brighter (0.25f) : ink::warn);
    g.setColour (c);
    if (kind_ == Kind::Close)
    {
        const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (7.0f, 7.0f);
        g.drawLine (r.getX(), r.getY(), r.getRight(), r.getBottom(), 1.4f);
        g.drawLine (r.getX(), r.getBottom(), r.getRight(), r.getY(), 1.4f);
        return;
    }
    g.setFont (noticeFont (kind_));
    g.drawText (text_, getLocalBounds(), juce::Justification::centredLeft, false);
    if (kind_ == Kind::Link)   // DOWNLOAD is underlined
    {
        const float w = (float) juce::GlyphArrangement::getStringWidthInt (noticeFont (kind_), text_);
        const float y = (float) getHeight() * 0.5f + 6.5f;
        g.fillRect (0.0f, y, w, 1.0f);
    }
}

void NoticePart::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mouseWasDraggedSinceMouseDown() && getLocalBounds().contains (e.getPosition()) && onClick) onClick();
}

UpdateNotice::UpdateNotice()
{
    text_.setTooltip ("A newer NovaInsert release is available on GitHub. Click to open its page in your browser");
    download_.setTooltip ("DOWNLOAD: opens the release page on GitHub in your browser");
    close_.setTooltip ("Dismiss: hides this notice until a still newer release comes out");
    download_.setText ("DOWNLOAD");
    text_.onClick = download_.onClick = [this] { if (onOpen) onOpen(); };
    close_.onClick = [this] { if (onDismiss) onDismiss(); };
    for (auto* p : { &text_, &download_, &close_ }) addAndMakeVisible (p);
    setVisible (false);
}

int UpdateNotice::idealWidth() const { return text_.idealWidth() + 10 + download_.idealWidth() + 4 + close_.idealWidth(); }

void UpdateNotice::layoutParts()
{
    const int h = getHeight();
    int x = 0;
    text_.setBounds (x, 0, text_.idealWidth(), h); x += text_.getWidth() + 10;
    download_.setBounds (x, 0, download_.idealWidth(), h); x += download_.getWidth() + 4;
    close_.setBounds (x, 0, close_.idealWidth(), h);
}

void UpdateNotice::resized() { layoutParts(); }

void UpdateNotice::setNotice (bool show, const juce::String& text)
{
    if (text != shown_) { shown_ = text; text_.setText (text); layoutParts(); }
    if (isVisible() != show) setVisible (show);
}
} // namespace ni::gui
