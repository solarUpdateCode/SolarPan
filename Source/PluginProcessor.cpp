#include "PluginProcessor.h"
#include "PluginEditor.h"

SolarPanAudioProcessor::SolarPanAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SolarPanAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterFloat>("panX", "Pan", -1.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("panY", "Elevation", -1.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>("panBypass", "Pan Bypass", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("zone", "Zone", -1.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("phaseDiff", "Phase/Time Diff", 0.0f, 1.0f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterBool>("zoneBypass", "Zone Bypass", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("distance", "Distance", 0.0f, 1.0f, 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("atn", "Attenuation", 0.0f, 1.0f, 0.8f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("prx", "Proximity", 0.0f, 1.0f, 0.8f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("wid", "Width Loss", 0.0f, 1.0f, 0.9f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("dif", "Distant Diffusion", 0.0f, 1.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("bfe", "BFE", 0.0f, 1.0f, 0.8f));
    p.push_back (std::make_unique<juce::AudioParameterBool>("distBypass", "Distance Bypass", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("inGain", "Input Gain", -24.0f, 24.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>("outGain", "Output Gain", -24.0f, 24.0f, 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>("limiter", "Safety Limiter", true));
    p.push_back (std::make_unique<juce::AudioParameterBool>("globalBypass", "Global Bypass", false));
    return { p.begin(), p.end() };
}

void SolarPanAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 1 };
    juce::dsp::ProcessSpec stereoSpec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    itdDelayL.prepare (spec); itdDelayR.prepare (spec);
    elevationFilterL.prepare (spec); elevationFilterR.prepare (spec);
    zoneFilterL.prepare (spec);      zoneFilterR.prepare (spec);
    airAbsFilterL.prepare (spec);    airAbsFilterR.prepare (spec);
    proxFilterL.prepare (spec);      proxFilterR.prepare (spec);
    bfeFilterL.prepare (spec);       bfeFilterR.prepare (spec);
    diffusionReverb.prepare (stereoSpec);
    safetyLimiter.prepare (stereoSpec);
    safetyLimiter.setThreshold (-0.5f);
    safetyLimiter.setRelease (50.0f);
}

bool SolarPanAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SolarPanAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (*apvts.getRawParameterValue ("globalBypass") > 0.5f) return;

    const int numSamples = buffer.getNumSamples();
    const float inGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inGain")->load());
    const float outGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outGain")->load());
    buffer.applyGain (inGain);
    currentInputLevel.store (buffer.getRMSLevel (0, 0, numSamples));

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);

    if (*apvts.getRawParameterValue ("panBypass") < 0.5f)
    {
        float panX = apvts.getRawParameterValue ("panX")->load();
        float panY = apvts.getRawParameterValue ("panY")->load();
        float phaseAmt = apvts.getRawParameterValue ("phaseDiff")->load();
        float maxItdSamples = (float)(currentSampleRate * 0.00065) * phaseAmt;
        itdDelayL.setDelay (panX > 0.0f ? panX * maxItdSamples : 0.0f);
        itdDelayR.setDelay (panX < 0.0f ? -panX * maxItdSamples : 0.0f);
        float gainL = std::cos ((panX + 1.0f) * juce::MathConstants<float>::pi * 0.25f);
        float gainR = std::sin ((panX + 1.0f) * juce::MathConstants<float>::pi * 0.25f);
        auto elevCoeff = juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, 6500.0f, 0.707f, juce::Decibels::decibelsToGain (panY * 6.0f));
        *elevationFilterL.coefficients = *elevCoeff; *elevationFilterR.coefficients = *elevCoeff;
        for (int i = 0; i < numSamples; ++i)
        {
            itdDelayL.pushSample (0, L[i]); itdDelayR.pushSample (0, R[i]);
            L[i] = elevationFilterL.processSample (itdDelayL.popSample (0) * gainL);
            R[i] = elevationFilterR.processSample (itdDelayR.popSample (0) * gainR);
        }
    }

    if (*apvts.getRawParameterValue ("zoneBypass") < 0.5f)
    {
        float zone = apvts.getRawParameterValue ("zone")->load();
        float notchGain = zone < 0.0f ? juce::Decibels::decibelsToGain (zone * 9.0f) : juce::Decibels::decibelsToGain (zone * 2.5f);
        auto zoneCoeff = juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, 3200.0f, 1.4f, notchGain);
        *zoneFilterL.coefficients = *zoneCoeff; *zoneFilterR.coefficients = *zoneCoeff;
        for (int i = 0; i < numSamples; ++i)
        {
            L[i] = zoneFilterL.processSample (L[i]);
            R[i] = zoneFilterR.processSample (R[i]);
        }
    }

    if (*apvts.getRawParameterValue ("distBypass") < 0.5f)
    {
        float dist = apvts.getRawParameterValue ("distance")->load();
        float atn  = apvts.getRawParameterValue ("atn")->load();
        float prx  = apvts.getRawParameterValue ("prx")->load();
        float wid  = apvts.getRawParameterValue ("wid")->load();
        float dif  = apvts.getRawParameterValue ("dif")->load();
        float bfe  = apvts.getRawParameterValue ("bfe")->load();

        auto airCoeff = juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, juce::jmap (dist, 19500.0f, 2200.0f));
        *airAbsFilterL.coefficients = *airCoeff; *airAbsFilterR.coefficients = *airCoeff;

        auto proxCoeff = juce::dsp::IIR::Coefficients<float>::makeLowShelf (currentSampleRate, 140.0f, 0.707f, juce::Decibels::decibelsToGain ((1.0f - dist) * prx * 8.0f));
        *proxFilterL.coefficients = *proxCoeff; *proxFilterR.coefficients = *proxCoeff;

        auto bfeCoeff = juce::dsp::IIR::Coefficients<float>::makeLowShelf (currentSampleRate, 75.0f, 0.8f, juce::Decibels::decibelsToGain (dist * bfe * 9.0f));
        *bfeFilterL.coefficients = *bfeCoeff; *bfeFilterR.coefficients = *bfeCoeff;

        float attenGain = juce::Decibels::decibelsToGain (-18.0f * dist * atn);
        float stereoWidth = 1.0f - (dist * wid * 0.85f);

        for (int i = 0; i < numSamples; ++i)
        {
            float l = bfeFilterL.processSample (proxFilterL.processSample (airAbsFilterL.processSample (L[i])));
            float r = bfeFilterR.processSample (proxFilterR.processSample (airAbsFilterR.processSample (R[i])));
            float mid = 0.5f * (l + r);
            float side = 0.5f * (l - r) * stereoWidth;
            L[i] = (mid + side) * attenGain;
            R[i] = (mid - side) * attenGain;
        }

        if (dif > 0.001f)
        {
            juce::dsp::Reverb::Parameters rp;
            rp.roomSize = juce::jlimit (0.1f, 0.98f, 0.35f + dist * 0.6f);
            rp.damping = 0.6f;
            rp.wetLevel = dist * dif * 0.65f;
            rp.dryLevel = 1.0f - (dist * dif * 0.35f);
            diffusionReverb.setParameters (rp);
            juce::dsp::AudioBlock<float> block (buffer);
            diffusionReverb.process (juce::dsp::ProcessContextReplacing<float> (block));
        }
    }

    buffer.applyGain (outGain);
    if (*apvts.getRawParameterValue ("limiter") > 0.5f)
    {
        float prePeak = buffer.getMagnitude (0, numSamples);
        juce::dsp::AudioBlock<float> block (buffer);
        safetyLimiter.process (juce::dsp::ProcessContextReplacing<float> (block));
        currentGainReduction.store (juce::jmax (0.0f, prePeak - buffer.getMagnitude (0, numSamples)));
    }
}

void SolarPanAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void SolarPanAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes)) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SolarPanAudioProcessor::createEditor() { return new SolarPanAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SolarPanAudioProcessor(); }
