#include "PluginEditor.h"

XYPadComponent::XYPadComponent (juce::RangedAudioParameter& xP, juce::RangedAudioParameter& yP) : paramX (xP), paramY (yP) {}

void XYPadComponent::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (juce::Colour (0xFF0A111A));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (juce::Colour (0xFF00E5FF).withAlpha (0.35f));
    auto cinesafe = b.reduced (b.getWidth() * 0.14f, b.getHeight() * 0.14f);
    float dashes[] = { 4.0f, 4.0f };
    juce::Path p; p.addRectangle (cinesafe);
    juce::PathStrokeType (1.2f).createDashedStroke (p, p, dashes, 2);
    g.strokePath (p, juce::PathStrokeType (1.2f));
    float px = b.getX() + paramX.getValue() * b.getWidth();
    float py = b.getY() + (1.0f - paramY.getValue()) * b.getHeight();
    g.setColour (juce::Colour (0xFF00E5FF).withAlpha (0.4f));
    g.drawLine (b.getX(), py, b.getRight(), py, 1.0f);
    g.drawLine (px, b.getY(), px, b.getBottom(), 1.0f);
    g.setColour (juce::Colour (0xFF00E5FF).withAlpha (0.25f));
    g.fillEllipse (px - 22.0f, py - 22.0f, 44.0f, 44.0f);
    g.setColour (juce::Colour (0xFF00F0FF));
    g.fillEllipse (px - 7.0f, py - 7.0f, 14.0f, 14.0f);
    g.setColour (juce::Colour (0xFF00E5FF).withAlpha (0.7f));
    g.setFont (11.0f);
    g.drawText ("Cinesafe", b.reduced (8.0f), juce::Justification::bottomRight);
}

void XYPadComponent::updateFromMouse (const juce::MouseEvent& e)
{
    auto b = getLocalBounds().toFloat().reduced (4.0f);
    paramX.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - b.getX()) / b.getWidth()));
    paramY.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, 1.0f - ((e.position.y - b.getY()) / b.getHeight())));
    repaint();
}

SolarPanAudioProcessorEditor::SolarPanAudioProcessorEditor (SolarPanAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), xyPad (*p.apvts.getParameter ("panX"), *p.apvts.getParameter ("panY"))
{
    logoDrawable = juce::Drawable::createFromImageData (BinaryData::SolarPanLogo_svg, BinaryData::SolarPanLogo_svgSize);
    setResizable (true, true);
    setResizeLimits (860, 500, 1600, 960);
    setSize (1040, 600);
    addAndMakeVisible (xyPad);

    auto setupSlider = [this] (juce::Slider& s, const juce::String& id, juce::Slider::SliderStyle style)
    {
        s.setSliderStyle (style);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 52, 18);
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xFF00E5FF));
        s.setColour (juce::Slider::trackColourId, juce::Colour (0xFF00E5FF).withAlpha (0.6f));
        addAndMakeVisible (s);
        sliderAtts.push_back (std::make_unique<SliderAtt> (processor.apvts, id, s));
    };

    setupSlider (zoneSlider, "zone", juce::Slider::LinearVertical);
    setupSlider (phaseSlider, "phaseDiff", juce::Slider::RotaryHorizontalVerticalDrag);
    setupSlider (distSlider, "distance", juce::Slider::LinearHorizontal);
    setupSlider (atnSlider, "atn", juce::Slider::LinearVertical);
    setupSlider (prxSlider, "prx", juce::Slider::LinearVertical);
    setupSlider (widSlider, "wid", juce::Slider::LinearVertical);
    setupSlider (difSlider, "dif", juce::Slider::LinearVertical);
    setupSlider (bfeSlider, "bfe", juce::Slider::LinearVertical);
    setupSlider (inGainSlider, "inGain", juce::Slider::RotaryHorizontalVerticalDrag);
    setupSlider (outGainSlider, "outGain", juce::Slider::RotaryHorizontalVerticalDrag);

    auto setupToggle = [this] (juce::ToggleButton& b, const juce::String& id, const juce::String& text)
    {
        b.setButtonText (text);
        addAndMakeVisible (b);
        buttonAtts.push_back (std::make_unique<ButtonAtt> (processor.apvts, id, b));
    };
    setupToggle (panBypassBtn, "panBypass", "BYPASS");
    setupToggle (zoneBypassBtn, "zoneBypass", "BYPASS");
    setupToggle (distBypassBtn, "distBypass", "BYPASS");
    setupToggle (limiterBtn, "limiter", "SAFETY LIMITER");
    setupToggle (globalBypassBtn, "globalBypass", "BYPASS");
}

void SolarPanAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF12161E));
    g.setColour (juce::Colour (0xFF1A202C));
    g.fillRect (0, 0, getWidth(), 54);
    if (logoDrawable != nullptr)
        logoDrawable->drawWithin (g, juce::Rectangle<float> (14, 9, 36, 36), juce::RectanglePlacement::centred, 1.0f);
    g.setColour (juce::Colour (0xFF00E5FF));
    g.setFont (juce::Font (juce::FontOptions (26.0f).withStyle ("Bold")));
    g.drawText ("SOLARPAN", 58, 12, 220, 30, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.75f));
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("PAN MODULE (2D to 3D XY Pad)", 24, 66, 260, 20, juce::Justification::left);
    g.drawText ("ZONE MODULE", (int)(getWidth() * 0.44f), 66, 150, 20, juce::Justification::left);
    g.drawText ("DISTANCE MODULE (CLOSE | NEAR | MID | FAR | DISTANT)", (int)(getWidth() * 0.62f), 66, 360, 20, juce::Justification::left);
}

void SolarPanAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto topBar = area.removeFromTop (54).reduced (10, 10);
    globalBypassBtn.setBounds (topBar.removeFromRight (90));
    limiterBtn.setBounds (topBar.removeFromRight (140));
    auto bottomBar = area.removeFromBottom (70).reduced (20, 8);
    inGainSlider.setBounds (bottomBar.removeFromLeft (90));
    outGainSlider.setBounds (bottomBar.removeFromLeft (90));
    area.removeFromTop (30);
    auto panArea  = area.removeFromLeft ((int)(area.getWidth() * 0.44f)).reduced (14);
    auto zoneArea = area.removeFromLeft ((int)(area.getWidth() * 0.30f)).reduced (14);
    auto distArea = area.reduced (14);
    xyPad.setBounds (panArea);
    zoneSlider.setBounds (zoneArea.removeFromTop ((int)(zoneArea.getHeight() * 0.72f)));
    phaseSlider.setBounds (zoneArea);
    distSlider.setBounds (distArea.removeFromTop (70));
    int w = distArea.getWidth() / 5;
    atnSlider.setBounds (distArea.removeFromLeft (w));
    prxSlider.setBounds (distArea.removeFromLeft (w));
    widSlider.setBounds (distArea.removeFromLeft (w));
    difSlider.setBounds (distArea.removeFromLeft (w));
    bfeSlider.setBounds (distArea);
}
