// raw-radio-studio — live master LUFS meter plugin (see the header).

#include "LoudnessMeterPlugin.h"

#include <algorithm>

namespace rrs
{
    namespace te = tracktion;

    LoudnessMeterPlugin::LoudnessMeterPlugin (te::PluginCreationInfo info)
        : te::Plugin (info)
    {
    }

    juce::ValueTree LoudnessMeterPlugin::create()
    {
        juce::ValueTree v (te::IDs::PLUGIN);
        v.setProperty (te::IDs::type, xmlTypeName, nullptr);
        return v;
    }

    void LoudnessMeterPlugin::initialise (const te::PluginInitialisationInfo& info)
    {
        prepared = false;

        if (info.sampleRate <= 0.0 || info.blockSizeSamples <= 0)
            return;

        const int maxBlock = juce::jmax (256, info.blockSizeSamples);
        meter.prepare (info.sampleRate, 2, maxBlock);

        scratchSamples = juce::jmax (maxBlock, 2048);

        for (auto& channel : scratch)
            channel.assign ((size_t) scratchSamples, 0.0f);

        prepared = true;
    }

    void LoudnessMeterPlugin::deinitialise()
    {
        prepared = false;
    }

    te::Plugin::BusLayout LoudnessMeterPlugin::getBusses() const
    {
        return te::Plugin::BusLayout::singlePassThrough();
    }

    int LoudnessMeterPlugin::getNumOutputChannelsGivenInputs (int numInputs)
    {
        return juce::jmax (0, numInputs);
    }

    void LoudnessMeterPlugin::applyToBuffer (const te::PluginRenderContext& rc)
    {
        // Offline renders must not feed (or disturb) the live monitor meter.
        if (! prepared || rc.isRendering || edit.isRendering() || rc.destBuffer == nullptr
            || rc.bufferNumSamples <= 0)
            return;

        const int start = juce::jmax (0, rc.bufferStartSample);
        const int total = juce::jmin (rc.bufferNumSamples,
                                      rc.destBuffer->getNumSamples() - start);

        if (total <= 0)
            return;

        const int channels = juce::jlimit (1, 2, rc.destBuffer->getNumChannels());
        const int chunkCapacity = juce::jmax (1, scratchSamples);

        // The master volume plugin runs AFTER the master plugin list: compensate
        // its gain on the scratch copy so the read-out matches what is heard.
        float masterDb = 0.0f;

        if (auto mv = edit.getMasterVolumePlugin())
            masterDb = mv->getVolumeDb();

        const auto gain = juce::Decibels::decibelsToGain (masterDb);

        for (int offset = 0; offset < total;)
        {
            const int n = juce::jmin (chunkCapacity, total - offset);

            for (int ch = 0; ch < channels; ++ch)
            {
                const auto* source = rc.destBuffer->getReadPointer (ch, start + offset);
                auto& dest = scratch[ch];
                for (int i = 0; i < n; ++i)
                    dest[(size_t) i] = source[i] * gain;
            }

            const float* pointers[2] { scratch[0].data(), scratch[1].data() };

            if (channels == 1)
                pointers[1] = pointers[0];

            meter.process (pointers, channels, n);
            offset += n;
        }
    }

    te::LoudnessMeter::Readings LoudnessMeterPlugin::getReadings() const noexcept
    {
        return meter.getReadings();
    }

    void LoudnessMeterPlugin::requestReset() noexcept
    {
        meter.requestReset();
    }
}
