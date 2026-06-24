#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DrumSamplerEditor : public juce::AudioProcessorEditor
{
public:
    explicit DrumSamplerEditor (DrumSamplerProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    DrumSamplerProcessor& proc;
    juce::TextButton loadButton { "Load Kit Folder" };
    juce::Label status;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumSamplerEditor)
};