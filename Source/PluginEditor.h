#pragma once
#include "PluginProcessor.h"
#include "BinaryData.h"

class XYPadComponent : public juce::Component
{
public:
    XYPadComponent (juce::RangedAudioParameter& xParam, juce::RangedAudioParameter& yParam);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override { updateFromMouse (e); }
    void mouseDrag (const juce::MouseEvent& e) override { updateFromMouse (e); }
private:
    void updateFromMouse (const juce::MouseEvent& e);
    juce::RangedAudioParameter& paramX;
    juce::RangedAudioParameter& paramY;
};

class SolarPanAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SolarPanAudioProcessorEditor (SolarPanAudioProcessor&);
    ~SolarPanAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    SolarPanAudioProcessor& processor;
    juce::Typeface::Ptr nexaBold, nexaLight;
    std::unique_ptr<juce::Drawable> logoDrawable;
    XYPadComponent xyPad;
    juce::Slider zoneSlider, phaseSlider, distSlider;
    juce::Slider atnSlider, prxSlider, widSlider, difSlider, bfeSlider;
    juce::Slider inGainSlider, outGainSlider;
    juce::ToggleButton panBypassBtn, zoneBypassBtn, distBypassBtn, limiterBtn, globalBypassBtn;
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    std::vector<std::unique_ptr<ButtonAtt>> buttonAtts;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolarPanAudioProcessorEditor)
};
