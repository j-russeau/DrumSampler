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
            // Within this group, gather every layer whose velocity range contains
            // the incoming velocity. Layers in a group may cover different ranges
            // (e.g. soft/hard) or share one range (true round-robin variants).
            std::vector<size_t> matches;
            for (size_t i = 0; i < group.size(); ++i)
                if (velocity >= group[i].minVelocity && velocity <= group[i].maxVelocity)
                    matches.push_back (i);

            if (matches.empty()) continue;

            // Round-robin across the matching layers (a single match always
            // returns itself; multiple matches cycle as before).
            const int idx = roundRobinIndex % (int) matches.size();
            roundRobinIndex = (roundRobinIndex + 1) % (int) matches.size();
            return &group[matches[(size_t) idx]];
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
    void start (const SampleLayer* layer, float gain, juce::uint64 stamp, double hostSampleRate)
    {
        current = layer;
        playPos = 0.0;
        active = (layer != nullptr);
        level = gain;
        startStamp = stamp;

        // Resampling ratio: source samples to advance per output sample.
        // 1.0 means source and host rates match (no pitch change).
        playbackRatio = 1.0;
        if (layer != nullptr && hostSampleRate > 0.0)
            playbackRatio = layer->sourceSampleRate / hostSampleRate;
    }

    // Monotonic order in which this voice was last started; used for oldest-voice stealing.
    juce::uint64 getStartStamp() const { return startStamp; }

    bool render (juce::AudioBuffer<float>& output, int startSample, int numSamples)
    {
        if (! active || current == nullptr) return false;

        const int srcChannels = current->buffer.getNumChannels();
        const int srcLength    = current->buffer.getNumSamples();
        const int outChannels  = output.getNumChannels();

        for (int s = 0; s < numSamples; ++s)
        {
            const int pos0 = (int) playPos;          // floor of the fractional read position
            if (pos0 >= srcLength) { active = false; break; }

            const float frac = (float) (playPos - (double) pos0);
            const int pos1   = pos0 + 1;

            for (int ch = 0; ch < outChannels; ++ch)
            {
                const int srcCh = juce::jmin (ch, srcChannels - 1);
                const float a = current->buffer.getSample (srcCh, pos0);
                // Linear interpolation; clamp the upper tap to the last available sample.
                const float b = (pos1 < srcLength) ? current->buffer.getSample (srcCh, pos1) : a;
                const float sample = (a + frac * (b - a)) * level;
                output.addSample (ch, startSample + s, sample);
            }
            playPos += playbackRatio;
        }
        return active;
    }

    bool isActive() const { return active; }

private:
    const SampleLayer* current = nullptr;
    double playPos = 0.0;        // fractional read position into the source buffer
    double playbackRatio = 1.0;  // source samples advanced per output sample
    bool active = false;
    float level = 1.0f;
    juce::uint64 startStamp = 0;
};