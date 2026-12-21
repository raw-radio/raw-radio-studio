// raw-radio-studio — MONITOR limiter as a real Edit master plugin.

#include "MonitorLimiterPlugin.h"

namespace rrs
{
    namespace te = tracktion;

    MonitorLimiterPlugin::MonitorLimiterPlugin (te::PluginCreationInfo info)
        : te::Plugin (info)
    {
        limiterEnabled.referTo (state, juce::Identifier ("rrsLimiterEnabled"), nullptr);
        limiterCeilingDb.referTo (state, juce::Identifier ("rrsLimiterCeilingDb"), nullptr);
        masterMuted.referTo (state, juce::Identifier ("rrsMasterMuted"), nullptr);
    }

    juce::ValueTree MonitorLimiterPlugin::create (bool enabled, float ceilingDb)
    {
        juce::ValueTree v (te::IDs::PLUGIN);
        v.setProperty (te::IDs::type, xmlTypeName, nullptr);
        v.setProperty ("rrsLimiterEnabled", enabled, nullptr);
        v.setProperty ("rrsLimiterCeilingDb", (double) ceilingDb, nullptr);
        return v;
    }

    void MonitorLimiterPlugin::initialise (const te::PluginInitialisationInfo& info)
    {
        // The master bus is stereo, but limit up to 32 channels so any wider graph
        // is still held. No allocation: the limiter keeps scalars only.
        limiter.prepare (info.sampleRate, juce::jmax (1, info.blockSizeSamples), 32);
        limiter.setCeilingDb ((float) (double) limiterCeilingDb.get());
        limiter.setEnabled (limiterEnabled.get());
    }

    void MonitorLimiterPlugin::deinitialise() {}

    void MonitorLimiterPlugin::applyToBuffer (const te::PluginRenderContext& rc)
    {
        if (rc.destBuffer == nullptr || rc.bufferNumSamples <= 0)
            return;

        const auto start = juce::jmax (0, rc.bufferStartSample);
        const auto n = juce::jmin (rc.bufferNumSamples,
                                   rc.destBuffer->getNumSamples() - start);

        if (n <= 0)
            return;

        const auto channels = juce::jmin (rc.destBuffer->getNumChannels(), 32);

        // P2-1a master mute: the FINAL output must be silence even with an active
        // master volume automation curve (this plugin runs BEFORE that volume node:
        // silence * gain is still silence). Applies to monitoring AND offline render,
        // before the render bypass and the plugin's own enabled flag.
        if (masterMuted.get())
        {
            for (int ch = 0; ch < channels; ++ch)
                juce::FloatVectorOperations::clear (rc.destBuffer->getWritePointer (ch) + start, n);

            return;
        }

        // Offline render must be untouched: normalisation (R6) sets the level.
        if (rc.isRendering || edit.isRendering())
            return;

        // Respect the engine's own plugin bypass (user disabled the insert).
        if (! isEnabled())
            return;

        // The plugin runs BEFORE `Edit::getMasterVolumePlugin()` in the graph, so
        // compensate that gain: the FINAL output is what must hit the ceiling.
        float masterDb = 0.0f;

        if (auto mv = edit.getMasterVolumePlugin())
            masterDb = mv->getVolumeDb();

        float* pointers[32] {};

        for (int ch = 0; ch < channels; ++ch)
            pointers[ch] = rc.destBuffer->getWritePointer (ch) + start;

        if (! limiterEnabled.get())
        {
            // Owner contract: with LIM OFF the output is still protected by a HARD
            // clamp at 0 dBFS (final), i.e. internal 0 dB - master gain.
            const auto hardCeiling = juce::Decibels::decibelsToGain (-masterDb);

            for (int ch = 0; ch < channels; ++ch)
                for (int i = 0; i < n; ++i)
                    pointers[ch][i] = juce::jlimit (-hardCeiling, hardCeiling, pointers[ch][i]);

            return;
        }

        limiter.setEnabled (true);
        limiter.setCeilingDb ((float) (double) limiterCeilingDb.get() - masterDb);
        limiter.process (pointers, channels, n);
    }

    te::Plugin::BusLayout MonitorLimiterPlugin::getBusses() const
    {
        return te::Plugin::BusLayout::singleInOut (te::ChannelConfiguration::stereo(),
                                                   te::ChannelConfiguration::none());
    }

    void MonitorLimiterPlugin::setLimiterEnabled (bool shouldEnable)
    {
        limiterEnabled = shouldEnable;
        limiter.setEnabled (shouldEnable);
    }

    bool MonitorLimiterPlugin::isLimiterEnabled() const
    {
        return limiterEnabled.get();
    }

    void MonitorLimiterPlugin::setCeilingDb (float db)
    {
        const auto clamped = juce::jlimit (MonitorLimiter::minCeilingDb,
                                           MonitorLimiter::maxCeilingDb, db);
        limiterCeilingDb = (double) clamped;
        limiter.setCeilingDb (clamped);
    }

    float MonitorLimiterPlugin::getCeilingDb() const
    {
        return (float) (double) limiterCeilingDb.get();
    }

    void MonitorLimiterPlugin::setMasterMuted (bool shouldMute)
    {
        if (masterMuted.get() != shouldMute)
            masterMuted.setValue (shouldMute, nullptr);
    }

    bool MonitorLimiterPlugin::isMasterMuted() const
    {
        return masterMuted.get();
    }
}
