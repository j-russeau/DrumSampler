#include "PluginProcessor.h"
#include "PluginEditor.h"

DrumSamplerProcessor::DrumSamplerProcessor()
    : AudioProcessor (BusesProperties()
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void DrumSamplerProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
}

bool DrumSamplerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

bool DrumSamplerProcessor::loadKit (const juce::File& folder)
{
    const bool ok = kit.loadFromFolder (folder);
    loadedKitName = ok ? kit.getKitName() : juce::String();
    if (ok)
        loadedKitPath = folder.getFullPathName();
    return ok;
}

void DrumSamplerProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("DrumSamplerState");
    state.setProperty ("kitPath", loadedKitPath, nullptr);

    juce::MemoryOutputStream stream (destData, false);
    state.writeToStream (stream);
}

void DrumSamplerProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ValueTree state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (! state.isValid())
        return;

    const juce::String kitPath = state.getProperty ("kitPath").toString();
    if (kitPath.isNotEmpty())
    {
        const juce::File folder (kitPath);
        if (folder.isDirectory())
            loadKit (folder);
    }
}

void DrumSamplerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    int sampleOffset = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int pos  = meta.samplePosition;

        renderVoices (buffer, sampleOffset, pos - sampleOffset);
        sampleOffset = pos;

        if (msg.isNoteOn())
        {
            if (auto* piece = kit.pieceForNote (msg.getNoteNumber()))
            {
                const int vel = msg.getVelocity();
                if (auto* layer = piece->selectSample (vel))
                {
                    const float gain = (float) vel / 127.0f;
                    if (auto* v = findFreeVoice())
                        v->start (layer, gain, voiceStartCounter++, currentSampleRate);
                }
            }
        }
    }
    renderVoices (buffer, sampleOffset, buffer.getNumSamples() - sampleOffset);
}

void DrumSamplerProcessor::renderVoices (juce::AudioBuffer<float>& buffer, int start, int num)
{
    if (num <= 0) return;
    for (auto& v : voices)
        if (v.isActive())
            v.render (buffer, start, num);
}

DrumVoice* DrumSamplerProcessor::findFreeVoice()
{
    for (auto& v : voices)
        if (! v.isActive())
            return &v;

    // No free voice: steal the one that started longest ago (smallest stamp).
    DrumVoice* oldest = &voices[0];
    for (auto& v : voices)
        if (v.getStartStamp() < oldest->getStartStamp())
            oldest = &v;
    return oldest;
}

juce::AudioProcessorEditor* DrumSamplerProcessor::createEditor()
{
    return new DrumSamplerEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrumSamplerProcessor();
}