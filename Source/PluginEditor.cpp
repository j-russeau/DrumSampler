#include "PluginEditor.h"

DrumSamplerEditor::DrumSamplerEditor (DrumSamplerProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    addAndMakeVisible (loadButton);
    addAndMakeVisible (status);
    status.setText ("No kit loaded.", juce::dontSendNotification);
    status.setJustificationType (juce::Justification::centredLeft);

    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Select a kit folder",
                                                       juce::File(), "*");
        auto flags = juce::FileBrowserComponent::openMode
                   | juce::FileBrowserComponent::canSelectDirectories;
        chooser->launchAsync (flags, [this] (const juce::FileChooser& fc)
        {
            auto folder = fc.getResult();
            if (folder.isDirectory() && proc.loadKit (folder))
                status.setText ("Loaded: " + proc.getLoadedKitName(), juce::dontSendNotification);
            else
                status.setText ("Failed to load kit (need kit.json + WAVs).", juce::dontSendNotification);
        });
    };

    setSize (420, 160);
}

void DrumSamplerEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e1e));
    g.setColour (juce::Colours::white);
    g.setFont (18.0f);
    g.drawText ("DrumSampler", getLocalBounds().removeFromTop (40),
                juce::Justification::centred, false);
}

void DrumSamplerEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (40);
    loadButton.setBounds (area.removeFromTop (36).reduced (0, 4));
    area.removeFromTop (8);
    status.setBounds (area.removeFromTop (28));
}