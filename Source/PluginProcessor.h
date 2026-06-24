#pragma once
#include <JuceHeader.h>
#include <array>
#include "DrumVoice.h"
#include "Kit.h"

class DrumSamplerProcessor : public juce::AudioProcessor
{
public:
    DrumSamplerProcessor();
    ~DrumSamplerProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DrumSampler"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    bool loadKit (const juce::File& folder);
    juce::String getLoadedKitName() const { return loadedKitName; }

private:
    void renderVoices (juce::AudioBuffer<float>& buffer, int start, int num);
    DrumVoice* findFreeVoice();

    Kit kit;
    static constexpr int kMaxVoices = 64;
    std::array<DrumVoice, kMaxVoices> voices;
    double currentSampleRate = 44100.0;
    juce::uint64 voiceStartCounter = 0; // monotonic stamp source for voice start order
    juce::String loadedKitName;
    juce::String loadedKitPath;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumSamplerProcessor)
};  