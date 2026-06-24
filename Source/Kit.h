#pragma once
#include <JuceHeader.h>
#include <map>
#include <memory>
#include "DrumVoice.h"

class Kit
{
public:
    bool loadFromFolder (const juce::File& folder)
    {
        pieces.clear();
        kitName = {};

        auto manifest = folder.getChildFile ("kit.json");
        if (! manifest.existsAsFile()) return false;

        auto json = juce::JSON::parse (manifest.loadFileAsString());
        auto* obj = json.getDynamicObject();
        if (obj == nullptr) return false;

        kitName = obj->getProperty ("kitName").toString();

        juce::AudioFormatManager formats;
        formats.registerBasicFormats();

        auto pieceArray = obj->getProperty ("pieces");
        if (! pieceArray.isArray()) return false;

        for (auto& pieceVar : *pieceArray.getArray())
        {
            auto* p = pieceVar.getDynamicObject();
            if (p == nullptr) continue;

            const int note = (int) p->getProperty ("midiNote");
            auto piece = std::make_unique<DrumPiece>();

            auto layerArray = p->getProperty ("layers");
            if (! layerArray.isArray()) continue;

            for (auto& layerVar : *layerArray.getArray())
            {
                auto* l = layerVar.getDynamicObject();
                if (l == nullptr) continue;

                auto wav = folder.getChildFile (l->getProperty ("file").toString());
                std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (wav));
                if (reader == nullptr) continue;

                SampleLayer layer;
                layer.sourceSampleRate = reader->sampleRate;
                layer.minVelocity = (int) l->getProperty ("minVel");
                layer.maxVelocity = (int) l->getProperty ("maxVel");
                layer.buffer.setSize ((int) reader->numChannels, (int) reader->lengthInSamples);
                reader->read (&layer.buffer, 0, (int) reader->lengthInSamples, 0, true, true);

                piece->addLayer (std::move (layer), (int) l->getProperty ("variantGroup"));
            }

            pieces[note] = std::move (piece);
        }
        return ! pieces.empty();
    }

    DrumPiece* pieceForNote (int midiNote)
    {
        auto it = pieces.find (midiNote);
        return it != pieces.end() ? it->second.get() : nullptr;
    }

    juce::String getKitName() const { return kitName; }

private:
    std::map<int, std::unique_ptr<DrumPiece>> pieces;
    juce::String kitName;
};