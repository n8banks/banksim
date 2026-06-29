/*
	==============================================================================

		PluginEditor.h
		Created: 24 Jun 2026

	==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class DemoProjectAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
		explicit DemoProjectAudioProcessorEditor (DemoProjectAudioProcessor&);
		~DemoProjectAudioProcessorEditor() override;

		void paint (juce::Graphics&) override;
		void resized() override;

private:
		DemoProjectAudioProcessor& audioProcessor;

		JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DemoProjectAudioProcessorEditor)
};
