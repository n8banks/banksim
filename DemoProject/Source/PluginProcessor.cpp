/*
  ==============================================================================

	PluginProcessor.cpp
	Created: 24 Jun 2026

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

DemoProjectAudioProcessor::DemoProjectAudioProcessor()
	: AudioProcessor (BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
		  .withInput ("Input", juce::AudioChannelSet::stereo(), true)
#endif
		  .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
	  )
{
}

DemoProjectAudioProcessor::~DemoProjectAudioProcessor() = default;

const juce::String DemoProjectAudioProcessor::getName() const
{
	return JucePlugin_Name;
}

bool DemoProjectAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
	return true;
#else
	return false;
#endif
}

bool DemoProjectAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
	return true;
#else
	return false;
#endif
}

bool DemoProjectAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
	return true;
#else
	return false;
#endif
}

double DemoProjectAudioProcessor::getTailLengthSeconds() const
{
	return 0.0;
}

int DemoProjectAudioProcessor::getNumPrograms()
{
	return 1;
}

int DemoProjectAudioProcessor::getCurrentProgram()
{
	return 0;
}

void DemoProjectAudioProcessor::setCurrentProgram (int)
{
}

const juce::String DemoProjectAudioProcessor::getProgramName (int)
{
	return {};
}

void DemoProjectAudioProcessor::changeProgramName (int, const juce::String&)
{
}

void DemoProjectAudioProcessor::prepareToPlay (double, int)
{
}

void DemoProjectAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool DemoProjectAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
	juce::ignoreUnused (layouts);
	return true;
#else
	if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
		&& layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
		return false;

#if ! JucePlugin_IsSynth
	if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
		return false;
#endif

	return true;
#endif
}
#endif

void DemoProjectAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
											  juce::MidiBuffer& midiMessages)
{
	juce::ignoreUnused (midiMessages);
	juce::ScopedNoDenormals noDenormals;

	for (auto channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
		buffer.clear (channel, 0, buffer.getNumSamples());

    for (int channel=0; channel < buffer.getNumChannels(); ++channel)
    {
        float *channelData = buffer.getWritePointer(channel);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float originalSample = channelData[sample] * 1.5f;

            channelData[sample] = std::clamp(originalSample, -1.0f, -1.0f);
        }
    }
        
}

bool DemoProjectAudioProcessor::hasEditor() const
{
	return true;
}

juce::AudioProcessorEditor* DemoProjectAudioProcessor::createEditor()
{
	return new DemoProjectAudioProcessorEditor (*this);
}

void DemoProjectAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
	juce::ignoreUnused (destData);
}

void DemoProjectAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
	juce::ignoreUnused (data, sizeInBytes);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
	return new DemoProjectAudioProcessor();
}
