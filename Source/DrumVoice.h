#pragma once
#include <JuceHeader.h>
#include <vector>

// One playable layer: a single sample for a velocity range.
struct SampleLayer
{
    juce::AudioBuffer<float> buffer;
    double sourceSampleRate = 44100.0;
    int minVelocity = 0;
    int maxVelocity = 127;
};

// One drum piece (e.g. snare): layers across velocity, with round-robin variants per group.
class DrumPiece
{
public:
    void addLayer (SampleLayer layer, int variantGroup)
    {
        if (variantGroup >= (int) variants.size())
            variants.resize ((size_t) variantGroup + 1);
        variants[(size_t) variantGroup].push_back (std::move (layer));
    }

    const SampleLayer* selectSample (int velocity)
    {
        for (auto& group : variants)
        {
            if (group.empty()) continue;
            if (velocity >= group.front().minVelocity && velocity <= group.front().maxVelocity)
            {
                int idx = roundRobinIndex % (int) group.size();
                roundRobinIndex = (roundRobinIndex + 1) % (int) group.size();
                return &group[(size_t) idx];
            }
        }
        return nullptr;
    }

private:
    std::vector<std::vector<SampleLayer>> variants; // [velocityGroup][roundRobinVariant]
    int roundRobinIndex = 0;
};

// A single active voice. Pool these for polyphony.
class DrumVoice
{
public:
    void start (const SampleLayer* layer, float gain)
    {
        current = layer;
        playPos = 0;
        active = (layer != nullptr);
        level = gain;
    }

    bool render (juce::AudioBuffer<float>& output, int startSample, int numSamples)
    {
        if (! active || current == nullptr) return false;

        const int srcChannels = current->buffer.getNumChannels();
        const int srcLength    = current->buffer.getNumSamples();
        const int outChannels  = output.getNumChannels();

        for (int s = 0; s < numSamples; ++s)
        {
            if (playPos >= srcLength) { active = false; break; }
            for (int ch = 0; ch < outChannels; ++ch)
            {
                const int srcCh = juce::jmin (ch, srcChannels - 1);
                const float sample = current->buffer.getSample (srcCh, playPos) * level;
                output.addSample (ch, startSample + s, sample);
            }
            ++playPos;
        }
        return active;
    }

    bool isActive() const { return active; }

private:
    const SampleLayer* current = nullptr;
    int playPos = 0;
    bool active = false;
    float level = 1.0f;
};