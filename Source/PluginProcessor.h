#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Reverb.h"

class AetherVerbProcessor : public juce::AudioProcessor
{
public:
    AetherVerbProcessor();
    ~AetherVerbProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AetherVerb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    av::Reverb reverb;
    std::atomic<float> *pMix, *pDecay, *pPre, *pSize, *pDiff, *pDamp, *pLowCut,
                       *pModDepth, *pModRate, *pWidth, *pFreeze;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AetherVerbProcessor)
};
