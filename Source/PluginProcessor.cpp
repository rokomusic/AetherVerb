#include "PluginProcessor.h"

using FP = juce::AudioParameterFloat;
using Range = juce::NormalisableRange<float>;
using Attr = juce::AudioParameterFloatAttributes;

juce::AudioProcessorValueTreeState::ParameterLayout AetherVerbProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&l] (const char* id, const char* name, Range r, float def, const char* unit)
    {
        l.add (std::make_unique<FP> (juce::ParameterID { id, 1 }, name, r, def, Attr().withLabel (unit)));
    };

    add ("mix",      "Mix",         Range (0.0f, 100.0f, 0.1f),          35.0f,   "%");
    add ("decay",    "Decay",       Range (0.2f, 30.0f, 0.01f, 0.4f),    6.0f,    "s");
    add ("predelay", "Pre-Delay",   Range (0.0f, 500.0f, 0.1f, 0.5f),    20.0f,   "ms");
    add ("size",     "Size",        Range (0.5f, 2.0f, 0.01f),           1.0f,    "x");
    add ("diffusion","Diffusion",   Range (0.0f, 100.0f, 0.1f),          75.0f,   "%");
    add ("damp",     "High Damp",   Range (500.0f, 20000.0f, 1.0f, 0.3f), 6000.0f, "Hz");
    add ("lowcut",   "Low Cut",     Range (20.0f, 1000.0f, 1.0f, 0.3f),  100.0f,  "Hz");
    add ("moddepth", "Mod Depth",   Range (0.0f, 100.0f, 0.1f),          40.0f,   "%");
    add ("modrate",  "Mod Rate",    Range (0.05f, 5.0f, 0.01f, 0.4f),    0.5f,    "Hz");
    add ("width",    "Width",       Range (0.0f, 150.0f, 0.1f),          100.0f,  "%");
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "freeze", 1 }, "Freeze", false));
    return l;
}

AetherVerbProcessor::AetherVerbProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pMix      = apvts.getRawParameterValue ("mix");
    pDecay    = apvts.getRawParameterValue ("decay");
    pPre      = apvts.getRawParameterValue ("predelay");
    pSize     = apvts.getRawParameterValue ("size");
    pDiff     = apvts.getRawParameterValue ("diffusion");
    pDamp     = apvts.getRawParameterValue ("damp");
    pLowCut   = apvts.getRawParameterValue ("lowcut");
    pModDepth = apvts.getRawParameterValue ("moddepth");
    pModRate  = apvts.getRawParameterValue ("modrate");
    pWidth    = apvts.getRawParameterValue ("width");
    pFreeze   = apvts.getRawParameterValue ("freeze");
}

void AetherVerbProcessor::prepareToPlay (double sampleRate, int)
{
    reverb.prepare (sampleRate);
}

bool AetherVerbProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AetherVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2) return;

    av::Params p;
    p.mix        = pMix->load() * 0.01f;
    p.decaySec   = pDecay->load();
    p.preDelayMs = pPre->load();
    p.size       = pSize->load();
    p.diffusion  = pDiff->load() * 0.01f;
    p.dampHz     = pDamp->load();
    p.lowCutHz   = pLowCut->load();
    p.modDepth   = pModDepth->load() * 0.01f;
    p.modRate    = pModRate->load();
    p.width      = pWidth->load() * 0.01f;
    p.freeze     = pFreeze->load() > 0.5f;
    reverb.setParams (p);

    reverb.process (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples());
}

double AetherVerbProcessor::getTailLengthSeconds() const { return (double) pDecay->load(); }

juce::AudioProcessorEditor* AetherVerbProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}

void AetherVerbProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AetherVerbProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AetherVerbProcessor(); }
