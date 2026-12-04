// Brand badge and update notice for the top band of the editor (housing y 6..26, between the corner screws).
//  - BrandBadge: the Hillside logo (the website's mark, drawn as an aged print) followed by "hillsidestudio.io"; logo and
//    lettering are one link to the website.
//  - UpdateNotice: "NovaInsert 1.5.2 is available", DOWNLOAD and a small x (dismiss), shown only while a newer release is known.
// JUCE-only and independent of the processor, so tools/gui_snapshot renders them.
#pragma once
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace ni::gui
{
inline constexpr const char* kBrandUrl = "https://hillsidestudio.io";

// The Hillside mark in its own 64-unit box (y down), scaled so the gold ring (radius 30 units) has radius `ringRadius` px
// around `centre`: dark disc, three hill curves blended from the disc towards gold, the ring, the spark, and the wear (specks
// and fine scratches from a fixed pseudo-random sequence, the same on every platform).
void drawHillsideLogo (juce::Graphics&, juce::Point<float> centre, float ringRadius);

class BrandBadge final : public juce::Component, public juce::SettableTooltipClient
{
public:
    BrandBadge();
    int idealWidth() const;
    std::function<void()> onClick;   // default (empty): opens kBrandUrl in the default browser
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover_ = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover_ = false; repaint(); }

    static constexpr float kRingR = 8.0f;

private:
    bool hover_ = false;
};

// one clickable piece of the notice line (text, DOWNLOAD, x)
class NoticePart final : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Kind { Text, Link, Close };
    explicit NoticePart (Kind k);
    void setText (const juce::String& t) { text_ = t; repaint(); }
    int idealWidth() const;
    std::function<void()> onClick;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover_ = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover_ = false; repaint(); }

private:
    Kind kind_;
    juce::String text_;
    bool hover_ = false;
};

class UpdateNotice final : public juce::Component
{
public:
    UpdateNotice();
    void setNotice (bool show, const juce::String& text);   // text: "NovaInsert 1.5.2 is available"
    std::function<void()> onOpen, onDismiss;                // the text and DOWNLOAD open the release page; x dismisses this version
    void resized() override;
    int idealWidth() const;

private:
    void layoutParts();
    NoticePart text_ { NoticePart::Kind::Text }, download_ { NoticePart::Kind::Link }, close_ { NoticePart::Kind::Close };
    juce::String shown_;
};
} // namespace ni::gui
