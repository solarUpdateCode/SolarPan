#pragma once
#include <JuceHeader.h>

class SolarPanAudioProcessor : public juce::AudioProcessor
{
public:
    SolarPanAudioProcessor();
    ~SolarPanAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SolarPan"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default Init"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::atomic<float> currentInputLevel { 0.0f };
    std::atomic<float> currentGainReduction { 0.0f };

private:
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> itdDelayL { 256 }, itdDelayR { 256 };
    juce::dsp::IIR::Filter<float> elevationFilterL, elevationFilterR;
    juce::dsp::IIR::Filter<float> zoneFilterL, zoneFilterR;
    juce::dsp::IIR::Filter<float> airAbsFilterL, airAbsFilterR;
    juce::dsp::IIR::Filter<float> proxFilterL, proxFilterR;
    juce::dsp::IIR::Filter<float> bfeFilterL, bfeFilterR;
    juce::dsp::Reverb diffusionReverb;
    juce::dsp::Limiter<float> safetyLimiter;

    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolarPanAudioProcessor)
};
