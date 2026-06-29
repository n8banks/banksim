/*
	==============================================================================

		PluginEditor.cpp
		Created: 24 Jun 2026

	==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

DemoProjectAudioProcessorEditor::DemoProjectAudioProcessorEditor (DemoProjectAudioProcessor& p)
		: AudioProcessorEditor (&p), audioProcessor (p)
{
		setSize (420, 240);
}

DemoProjectAudioProcessorEditor::~DemoProjectAudioProcessorEditor() = default;

void DemoProjectAudioProcessorEditor::paint (juce::Graphics& g)
{
		g.fillAll (juce::Colours::black);

		g.setColour (juce::Colours::white);
		g.setFont (juce::FontOptions (20.0f));
		g.drawFittedText ("DemoProject", getLocalBounds(), juce::Justification::centred, 1);
}

void DemoProjectAudioProcessorEditor::resized()
{
		juce::ignoreUnused (audioProcessor);
}
