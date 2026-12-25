// raw-radio-studio - session model (Epic 1 walking skeleton + Epic 2 multitrack).

#include "AbReferencePlugin.h"
#include "LoudnessMeterPlugin.h"
#include "MonitorLimiterPlugin.h"
#include "PluginSettingsTransfer.h"
#include "Session.h"
#include "ConcertGuards.h"
#include "PunchPlan.h"

#include "BuiltinEffects.h"
#include "MixRecipe.h"
#include "MixRecipeApply.h"
#include "PluginHost.h"

#include "AppPaths.h"
#include "AutomationCurveMatch.h"
#include "AudioImport.h"
#include "GainStageHints.h"
#include "InputChannelPlan.h"
#include "InputGrouping.h"
#include "MonitorLimiterPlugin.h"
#include "TrackGainStagePlugin.h"
#include "InputRouting.h"
#include "PluginSelection.h"
#include "TimeStretch.h"
#include "UnicodeNfc.h"
#include "WavExport.h"
#include "WavRepair.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <functional>
#include <limits>
#include <mutex>
#include <set>
#include <thread>

namespace rrs
{
    class CueSendLevelUndoAction final : public juce::UndoableAction
    {
    public:
        CueSendLevelUndoAction (Session& sessionRef, tracktion::EditItemID trackIdRef,
                                int busRef, float oldDbRef, float newDbRef)
            : session (sessionRef), trackId (trackIdRef), busNumber (busRef),
              oldDb (oldDbRef), newDb (newDbRef) {}

        bool perform() override
        {
            session.applyCueSendLevelDirect (trackId, busNumber, newDb);
            return true;
        }

        bool undo() override
        {
            session.applyCueSendLevelDirect (trackId, busNumber, oldDb);
            return true;
        }

        int getSizeInUnits() override { return (int) sizeof (*this); }

    private:
        Session& session;
        tracktion::EditItemID trackId;
        int busNumber = -1;
        float oldDb = 0.0f;
        float newDb = 0.0f;
    };


    namespace te = tracktion;

    /** Shared control block for the background A/B measurement (FR-AB-3): the
        offline render of the mix runs via `WavExport` and its completion arrives
        on the message thread; the worker thread streams/measures the reference
        and then measures the rendered temp WAV. Owned by `Session::abMeasurement`
        and by the worker; never dereferences a destroyed Session. */
    struct AbMeasurementState
    {
        std::atomic<bool> cancel { false };
        std::atomic<bool> shutdown { false };
        std::atomic<bool> sessionAlive { true };
        std::atomic<bool> finished { false };
        std::atomic<float> progress { 0.0f };

        std::mutex mutex;
        std::condition_variable cv;
        bool renderFinished = false;
        bool renderOk = false;
        juce::String renderError;

        juce::File tempWav;
        juce::File tempReport;
        std::shared_ptr<WavExport::Handle> exportHandle;

        juce::File referenceFile;
        double startSeconds = 0.0;
        double endSeconds = 0.0;
        double sessionRate = 48000.0;
        std::uint64_t referenceSerial = 0;

        ab_reference::AbMeasurements referenceMeasured;

        // M1: offline-render isolation snapshot (restored on completion/cancel/
        // shutdown like MainComponent::beginWavExport / RegionExport).
        bool renderIsolated = false;
        const tracktion::Edit* transportEdit = nullptr;
        bool transportContextWasAllocated = false;
        bool transportWasPlaying = false;
        bool transportWasRecording = false;
        double transportPositionSeconds = 0.0;
        bool soloBypassWasActive = false;
        ab_reference::AbMonitorMode abMonitorModeBefore = ab_reference::AbMonitorMode::mix;
        std::uint64_t abReferenceSerialBefore = 0;

        // M1: true only when Solo was actually lifted for this measurement.
        bool soloBypassLiftedForMeasurement = false;

        // WavExport's metronome suppression toggles the CLICKTRACK state child;
        // capture its exact property value and the dirty flag so a measurement
        // leaves no trace in the Edit state / unsaved-changes flag.
        bool clickTrackExisted = false;
        bool clickTrackHadActiveProperty = false;
        juce::var clickTrackActiveBefore;
        bool transportHadPosition = false;
        juce::var transportPositionBefore;
        bool editHadLastSignificantChange = false;
        juce::var editLastSignificantChangeBefore;
        bool editDirtyBefore = false;

        std::thread worker;
    };

    namespace
    {
        /** Protected system master inserts that are never user plugins, never
            mix data (recipes/scenes), never automatable and never removable:
            the monitor limiter, the engine's level meter, the live loudness
            meter and the reference A/B monitor. */
        bool isSystemMasterPluginType (const juce::String& type)
        {
            return type == MonitorLimiterPlugin::xmlTypeName
                   || type == te::LevelMeterPlugin::xmlTypeName
                   || type == LoudnessMeterPlugin::xmlTypeName
                   || type == AbReferencePlugin::xmlTypeName;
        }

       #if RRS_STUDIO_TEST_HOOKS
        namespace concert_build_test_hooks
        {
            std::atomic<bool>& failFlag() noexcept
            {
                static std::atomic<bool> flag { false };
                return flag;
            }
        }

        namespace ab_test_hooks
        {
            std::mutex& mutex()
            {
                static std::mutex m;
                return m;
            }

            int& delayMs()
            {
                static int value = 0;
                return value;
            }

            int getDelayMs()
            {
                const std::lock_guard<std::mutex> lock (mutex());
                return delayMs();
            }
        }
       #endif

        struct AbSpanMeasureOutcome
        {
            ab_reference::AbMeasurements measurements;
            bool cancelled = false;
            juce::String error;
        };

        /** Streams the reference over [startSeconds, endSeconds] of the shared
            timeline (reference t -> t; shorter file = silence tail) through the
            engine's `te::LoudnessMeter`, read-only. Linear resampling to the
            session rate happens here on the worker thread (never in the audio
            callback). Cooperative cancel + test-hook delay. */
        AbSpanMeasureOutcome measureReferenceSpan (
            const juce::File& file, double startSeconds, double endSeconds,
            double sessionRate, float leftGain, float rightGain,
            const std::function<void (float)>& onProgress,
            const std::function<bool()>& shouldCancel)
        {
            AbSpanMeasureOutcome outcome;

            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatReader> reader (
                wav.createReaderFor (new juce::FileInputStream (file), true));

            if (reader == nullptr || reader->lengthInSamples <= 0
                || reader->sampleRate <= 0.0 || sessionRate <= 0.0)
            {
                outcome.error = "Could not read the reference WAV: "
                                + file.getFullPathName();
                return outcome;
            }

            const auto totalOut = (juce::int64) std::llround (
                (endSeconds - startSeconds) * sessionRate);

            if (totalOut <= 0)
            {
                outcome.error = "The evaluation range is empty.";
                return outcome;
            }

            constexpr int blockSize = 4096;
            constexpr int cacheFrames = 4096;
            const double srcRate = reader->sampleRate;
            const juce::int64 srcLength = reader->lengthInSamples;
            const double ratio = srcRate / sessionRate;
            const double startSource = startSeconds * srcRate;

            juce::AudioBuffer<float> cache (2, cacheFrames);
            juce::int64 cacheStart = 0;
            int cacheLen = 0;

            const auto ensureCache = [&] (juce::int64 index) -> bool
            {
                if (index >= 0 && index >= cacheStart && index < cacheStart + cacheLen)
                    return true;

                cacheLen = 0;

                if (index < 0 || index >= srcLength)
                    return false;

                const int n = (int) juce::jmin ((juce::int64) cacheFrames,
                                                srcLength - index);

                if (n <= 0)
                    return false;

                if (! reader->read (&cache, 0, n, index, true, true))
                    return false;

                cacheStart = index;
                cacheLen = n;
                return true;
            };

            const auto sampleAt = [&] (juce::int64 index, float& l, float& r)
            {
                l = 0.0f;
                r = 0.0f;

                if (index < 0 || index >= srcLength)
                    return;

                if (! ensureCache (index))
                    return;

                const auto offset = (int) (index - cacheStart);
                l = cache.getSample (0, offset);
                r = cache.getSample (1, offset);
            };

            te::LoudnessMeter meter;
            meter.prepare (sessionRate, 2, blockSize);
            juce::AudioBuffer<float> block (2, blockSize);

            const auto numBlocks = (totalOut + blockSize - 1) / blockSize;
            int perBlockDelayMs = 0;
           #if RRS_STUDIO_TEST_HOOKS
            {
                const int totalDelayMs = ab_test_hooks::getDelayMs();

                if (totalDelayMs > 0 && numBlocks > 0)
                    perBlockDelayMs = juce::jmax (
                        1, (int) (totalDelayMs / juce::jmax ((juce::int64) 1, numBlocks)));
            }
           #endif

            juce::int64 done = 0;

            while (done < totalOut)
            {
                if (shouldCancel && shouldCancel())
                {
                    outcome.cancelled = true;
                    return outcome;
                }

                if (perBlockDelayMs > 0)
                {
                    int remaining = perBlockDelayMs;

                    while (remaining > 0)
                    {
                        if (shouldCancel && shouldCancel())
                        {
                            outcome.cancelled = true;
                            return outcome;
                        }

                        const int slice = juce::jmin (5, remaining);
                        std::this_thread::sleep_for (std::chrono::milliseconds (slice));
                        remaining -= slice;
                    }
                }

                const int n = (int) juce::jmin ((juce::int64) blockSize, totalOut - done);

                for (int i = 0; i < n; ++i)
                {
                    const double srcPos = startSource + (double) (done + i) * ratio;
                    float l = 0.0f;
                    float r = 0.0f;

                    if (srcPos < (double) srcLength)
                    {
                        const auto index = (juce::int64) std::floor (srcPos);
                        const auto frac = (float) (srcPos - (double) index);
                        float l0 = 0.0f, r0 = 0.0f, l1 = 0.0f, r1 = 0.0f;
                        sampleAt (index, l0, r0);

                        if (frac > 1.0e-6f)
                        {
                            sampleAt (index + 1, l1, r1);
                            l = l0 + (l1 - l0) * frac;
                            r = r0 + (r1 - r0) * frac;
                        }
                        else
                        {
                            l = l0;
                            r = r0;
                        }
                    }

                    block.setSample (0, i, l * leftGain);
                    block.setSample (1, i, r * rightGain);
                }

                meter.process (block.getArrayOfReadPointers(), 2, n);
                done += n;

                if (onProgress && totalOut > 0)
                    onProgress ((float) ((double) done / (double) totalOut));
            }

            if (shouldCancel && shouldCancel())
            {
                outcome.cancelled = true;
                return outcome;
            }

            meter.flush();
            const auto readings = meter.getReadings();

            outcome.measurements.integratedLufs = readings.integratedLufs;
            outcome.measurements.truePeakDb = readings.truePeakDb;
            outcome.measurements.valid = readings.integratedValid
                                         && std::isfinite (readings.integratedLufs)
                                         && std::isfinite (readings.truePeakDb);

            if (! outcome.measurements.valid)
                outcome.error = "Could not measure the reference over the evaluated span.";
            return outcome;
        }
    }

    /** One built-in parameter change as an undo action. The engine's attached
        CachedValue records the state-property change in the same transaction (its
        perform() runs inside us), while this action makes undo/redo refresh the
        LIVE automatable parameter (Reverb/Delay/Low-pass do not listen for the
        property change, so their atomic value would otherwise stay stale). */
    struct BuiltinParameterUndoAction final : public juce::UndoableAction
    {
        BuiltinParameterUndoAction (Session& sessionToUse, bool masterList, int track,
                                    int builtin, juce::String id, float oldValueToUse,
                                    float newValueToUse)
            : session (&sessionToUse), master (masterList), trackIndex (track),
              builtinIndex (builtin), paramId (std::move (id)), oldValue (oldValueToUse),
              newValue (newValueToUse)
        {
        }

        bool perform() override { return apply (newValue); }
        bool undo() override    { return apply (oldValue); }
        int getSizeInUnits() override { return (int) sizeof (*this) + 64; }

        Session* session = nullptr;
        bool master = false;
        int trackIndex = -1;
        int builtinIndex = -1;
        juce::String paramId;
        float oldValue = 0.0f;
        float newValue = 0.0f;

    private:
        bool apply (float value)
        {
            return session != nullptr
                   && session->applyBuiltinParameterDirect (trackIndex, builtinIndex, master,
                                                            paramId, value);
        }
    };

    /** One external plugin parameter value change as an undo action (P2-2a). The
        engine's external automatable parameter forwards `setParameter` to the
        wrapped `AudioProcessorParameter`, so the direct apply refreshes the live
        plugin; the curve guard is kept here too. */
    struct ExternalPluginParameterUndoAction final : public juce::UndoableAction
    {
        ExternalPluginParameterUndoAction (Session& sessionToUse,
                                           Session::PluginParameterTarget targetToUse,
                                           float oldValueToUse, float newValueToUse)
            : session (&sessionToUse), target (std::move (targetToUse)),
              oldValue (oldValueToUse), newValue (newValueToUse)
        {
        }

        bool perform() override { return apply (newValue); }
        bool undo() override    { return apply (oldValue); }
        int getSizeInUnits() override { return (int) sizeof (*this) + 256; }

        Session* session = nullptr;
        Session::PluginParameterTarget target;
        float oldValue = 0.0f;
        float newValue = 0.0f;

    private:
        bool apply (float value)
        {
            return session != nullptr
                   && session->applyExternalPluginParameterDirect (target, value);
        }
    };

    /** One external-plugin state change as an undo action: perform/undo/redo
        restore the plugin's live state AND its ValueTree snapshot. */
    struct ExternalPluginStateUndoAction final : public juce::UndoableAction
    {
        ExternalPluginStateUndoAction (Session& sessionToUse, bool masterList,
                                       int trackIndexToUse,
                                       tracktion::EditItemID trackIdToUse,
                                       tracktion::EditItemID pluginIdToUse,
                                       const juce::MemoryBlock& oldState,
                                       const juce::MemoryBlock& newState)
            : session (&sessionToUse), master (masterList), trackIndex (trackIndexToUse),
              trackId (trackIdToUse), pluginId (pluginIdToUse), oldBytes (oldState),
              newBytes (newState)
        {
        }

        bool perform() override { return apply (newBytes); }
        bool undo() override    { return apply (oldBytes); }
        int getSizeInUnits() override
        {
            return (int) (sizeof (*this) + oldBytes.getSize() + newBytes.getSize());
        }

        Session* session = nullptr;
        bool master = false;
        int trackIndex = -1;
        tracktion::EditItemID trackId;
        tracktion::EditItemID pluginId;
        juce::MemoryBlock oldBytes, newBytes;

    private:
        bool apply (const juce::MemoryBlock& bytes)
        {
            return session != nullptr
                   && session->applyExternalPluginStateDirect (trackIndex, master, trackId,
                                                               pluginId, bytes);
        }
    };

    /** One clip external-plugin state change as an undo action: addressed by clip +
        plugin EditItemID (never by chain index). */
    struct ClipPluginStateUndoAction final : public juce::UndoableAction
    {
        ClipPluginStateUndoAction (Session& sessionToUse,
                                   tracktion::EditItemID clipIdToUse,
                                   tracktion::EditItemID pluginIdToUse,
                                   const juce::MemoryBlock& oldState,
                                   const juce::MemoryBlock& newState)
            : session (&sessionToUse), clipId (clipIdToUse),
              pluginId (pluginIdToUse), oldBytes (oldState), newBytes (newState)
        {
        }

        bool perform() override { return apply (newBytes); }
        bool undo() override    { return apply (oldBytes); }
        int getSizeInUnits() override
        {
            return (int) (sizeof (*this) + oldBytes.getSize() + newBytes.getSize());
        }

        Session* session = nullptr;
        tracktion::EditItemID clipId;
        tracktion::EditItemID pluginId;
        juce::MemoryBlock oldBytes, newBytes;

    private:
        bool apply (const juce::MemoryBlock& bytes)
        {
            return session != nullptr
                   && session->applyClipPluginStateDirect (clipId, pluginId, bytes);
        }
    };

    /** One clip built-in parameter change as an undo action: addressed by clip +
        plugin EditItemID + paramID (never by index). */
    struct ClipBuiltinParameterUndoAction final : public juce::UndoableAction
    {
        ClipBuiltinParameterUndoAction (Session& sessionToUse,
                                        tracktion::EditItemID clipIdToUse,
                                        tracktion::EditItemID pluginIdToUse,
                                        juce::String id, float oldValueToUse,
                                        float newValueToUse)
            : session (&sessionToUse), clipId (clipIdToUse), pluginId (pluginIdToUse),
              paramId (std::move (id)), oldValue (oldValueToUse), newValue (newValueToUse)
        {
        }

        bool perform() override { return apply (newValue); }
        bool undo() override    { return apply (oldValue); }
        int getSizeInUnits() override { return (int) sizeof (*this) + 64; }

        Session* session = nullptr;
        tracktion::EditItemID clipId;
        tracktion::EditItemID pluginId;
        juce::String paramId;
        float oldValue = 0.0f;
        float newValue = 0.0f;

    private:
        bool apply (float value)
        {
            return session != nullptr
                   && session->applyClipBuiltinParameterDirect (clipId, pluginId, paramId,
                                                                 value);
        }
    };

    namespace
    {
        // Per-track state properties. Stored on the Track's ValueTree so the
        // input mapping survives save/open in the native project format.
        const juce::Identifier idInputTrack   { "rrsInputTrack" };
        const juce::Identifier idFirstChannel { "rrsInputFirstChannel" };
        const juce::Identifier idNumChannels  { "rrsInputNumChannels" };
        const juce::Identifier idLayout       { "rrsInputLayout" };
        const juce::Identifier idInputGainDb  { "rrsInputGainDb" };

        // Epic 5: marks an engine audio track as a MIDI/instrument track (no
        // hardware-input mapping; may host an instrument; records MIDI). Stored
        // on the Track's ValueTree so it survives save/open.
        const juce::Identifier idMidiTrack    { "rrsMidiTrack" };

        // Epic 9: marks an imported, playback-only track (concert-master channel
        // or imported backing track). Such a track has no hardware input, so the
        // Epic 1 "track 0 is the record track" fallback and the input bootstrap in
        // `configureTracks` must skip it - otherwise opening a concert session
        // would turn its first channel into a live input track.
        const juce::Identifier idPlaybackTrack { "rrsPlaybackTrack" };

        // Epic 9: stable concert-session identity. cm roles are NOT unique (only
        // `fileName`/`index` are), so link groups, the notes sidecar and marker
        // ownership key on the recorded channel index, never on the track name
        // (which the user may rename).
        const juce::Identifier idStudioChannel { "rrsStudioChannel" };
        const juce::Identifier idInputTrackModel { "rrsInputTrackModel" };
        const juce::Identifier idRouting { "rrsRouting" };
        const juce::Identifier idRoutingPresets { "rrsRoutingPresets" };
        // R2b-2: where the performer is monitored (console / studio) and the
        // owner's monitor gate (do not soft-monitor the input being recorded).
        const juce::Identifier idMonitoringMode { "rrsMonitoringMode" };
        const juce::Identifier idMonitorGate { "rrsMonitorGate" };
        // R4-3: monitor-only limiter state { enabled, ceilingDb }.
        const juce::Identifier idMonitorLimiter { "rrsMonitorLimiter" };
        // Explicit (user) mute, kept apart from the solo-derived listening mute.
        const juce::Identifier idExplicitMute { "rrsExplicitMute" };

        // Epic 9: marks an engine marker clip as an imported REGION. Tracktion has
        // no point/region flag, and the engine substitutes a bar for a zero-length
        // marker, so the length cannot distinguish a one-sample region from a
        // point marker reliably.
        const juce::Identifier idStudioRegion { "rrsStudioRegion" };

        // Per-region mix scenes: one root state property holding a JSON array of
        // `{ markerId, recipe }` entries. The Edit is the source of truth (D33);
        // `<studio>/mix/regions/<markerId>.json` is only an audit copy.
        const juce::Identifier idMixScenes { "rrsMixScenes" };

        // Per-session mastering targets (P4-4): one root state property holding a
        // JSON object with five keys (normaliseByLUFS, normaliseToLevelDb,
        // limitTruePeak, truePeakCeilingDb, dither=false). Not mix data: never in
        // recipes/scenes/notes.json/app settings.
        const juce::Identifier idMasteringTargets { "rrsMasteringTargets" };

        // When an input track is deliberately converted to a MIDI track (legacy
        // sessions, or the fallback path when a fresh MIDI track cannot be
        // created), the original input mapping is snapshotted here so removing
        // the instrument can restore the track to its input state - marker +
        // channel mapping + monitoring - instead of leaving a dead mic. Only
        // tracks carrying `idRestoreAsInput` are restored (native MIDI tracks
        // added via `addMidiTrack` are never touched).
        const juce::Identifier idRestoreAsInput      { "rrsRestoreAsInput" };
        const juce::Identifier idRestoreFirstChannel { "rrsRestoreInputFirstChannel" };
        const juce::Identifier idRestoreNumChannels  { "rrsRestoreInputNumChannels" };
        const juce::Identifier idRestoreLayout       { "rrsRestoreInputLayout" };
        const juce::Identifier idRestoreInputGainDb  { "rrsRestoreInputGainDb" };

        // Epic 5: the MIDI input device name selected for routing, stored on the
        // Edit state tree so the selection survives save/open.
        const juce::Identifier idMidiInput     { "rrsMidiInput" };

        // Per-session count-in. Tracktion stores the count-in in the user-global
        // Settings.xml, so the app keeps its own copy on the Edit state tree to
        // make it survive save/open and to re-apply it at record start.
        const juce::Identifier idCountInMode  { "rrsCountInMode" };

        // Fallback clip looping (clips whose source carries no loop metadata —
        // the engine can't loop them natively, so `setClipLoop` butt-joins
        // copies on the timeline). These mark the fallback loop so it can be
        // turned off again deterministically and survive save/open:
        //   * idLoopCount on the *looped original* - total passes (> 1).
        //   * idLoopSource on each *generated copy* - the item ID of that
        //     original, so the copies belonging to it can be found and removed.
        const juce::Identifier idLoopCount  { "rrsLoopCount" };
        const juce::Identifier idLoopSource { "rrsLoopSource" };

        // Record trim range: enough to rescue a quiet mic without absurd boosts.
        // +6 dB is the SINGLE ceiling shared by the model, the device gain and the
        // UI (M1: the UI used to allow +24 while the model clamped to +6, so a +12
        // value silently became +6 on the next model apply).
        constexpr float minInputGainDb = -24.0f;
        constexpr float maxInputGainDb =  6.0f;

        // Smallest timeline ruler length (seconds) so an empty edit still has a
        // usable, clickable strip and no division by zero.
        constexpr double minimumTimelineSeconds = 10.0;

        /** Peak sample magnitude of an audio file, using the engine's read
            formats, or 0 when it cannot be read.

            KNOWN LIMITATION: this scans the whole file synchronously on the
            calling (message) thread, so normalising a long take briefly blocks
            the UI. A future revision should move the scan onto a background
            thread with a progress/locked state. Never called on the audio
            thread. */
        float readFilePeak (te::Engine& engine, const juce::File& file)
        {
            if (! file.existsAsFile())
                return 0.0f;

            std::unique_ptr<juce::AudioFormatReader> reader (
                engine.getAudioFileFormatManager().readFormatManager.createReaderFor (file));

            if (reader == nullptr || reader->lengthInSamples <= 0)
                return 0.0f;

            constexpr int blockSize = 8192;
            const auto numChannels = juce::jmax (1, (int) reader->numChannels);
            juce::AudioBuffer<float> buffer (numChannels, blockSize);

            float peak = 0.0f;
            const auto total = reader->lengthInSamples;

            for (juce::int64 pos = 0; pos < total; pos += blockSize)
            {
                const auto n = (int) juce::jmin ((juce::int64) blockSize, total - pos);

                if (! reader->read (&buffer, 0, n, pos, true, true))
                    break;

                peak = juce::jmax (peak, buffer.getMagnitude (0, n));
            }

            return peak;
        }

        /** The most recent wave clip on a track, chosen by timeline position so
            the result is deterministic - Tracktion's `getClips()` order is not
            guaranteed to be chronological. A tie on the start time is broken by
            the source file name so repeated calls always pick the same take. */
        te::WaveAudioClip* latestWaveClip (te::AudioTrack& track)
        {
            te::WaveAudioClip* latest = nullptr;

            for (auto* clip : track.getClips())
            {
                auto* wave = dynamic_cast<te::WaveAudioClip*> (clip);

                if (wave == nullptr)
                    continue;

                if (latest == nullptr)
                {
                    latest = wave;
                    continue;
                }

                const auto candidateStart = wave->getPosition().getStart();
                const auto latestStart    = latest->getPosition().getStart();

                if (candidateStart > latestStart
                    || (candidateStart == latestStart
                        && wave->getOriginalFile().getFileName()
                               > latest->getOriginalFile().getFileName()))
                    latest = wave;
            }

            return latest;
        }

        // Master fader state. Stored on the Edit's root ValueTree so the user's
        // chosen fader gain and the mute state survive save/open independently of
        // the master volume plugin, whose gain bakes the effective (muted) value.
        const juce::Identifier idMasterGain  { "rrsMasterGainDb" };
        const juce::Identifier idMasterMuted { "rrsMasterMuted" };

        // Software cue-mix markers, stored on each cue's return/bus track so the
        // cue set (names, aux-bus numbers) survives save/open with the project.
        const juce::Identifier idCueReturn { "rrsCueReturn" };
        const juce::Identifier idCueBus    { "rrsCueBus" };
        const juce::Identifier idCueName   { "rrsCueName" };

        /** Reads a string-valued member of a JSON object into `out` (Epic 9
            `studio/notes.json` sidecar). Missing/non-string leaves it empty. */
        void readStringMember (const juce::var& object, const char* name, juce::String& out)
        {
            if (auto* dynamic = object.getDynamicObject())
                if (auto* value = dynamic->getProperties().getVarPointer (juce::Identifier (name)))
                    out = value->toString();
        }

        /** UTC ISO-8601 (`YYYY-MM-DDTHH:MM:SSZ`) for the audit copy's marker stamp.
            JUCE has no UTC field accessor, so the epoch instant is shifted by the
            NEGATIVE local UTC offset and formatted: localtime (t - offset) == gmtime (t)
            (the shift must be t - offset; t + offset would add the offset twice). */
        juce::String utcNowIso8601()
        {
            const auto now = juce::Time::getCurrentTime();
            const juce::Time shifted (now.toMilliseconds()
                                      - juce::int64 (now.getUTCOffsetSeconds()) * 1000);
            return shifted.formatted ("%Y-%m-%dT%H:%M:%SZ");
        }
    }

    //==============================================================================
    namespace
    {
        /** RRS_DEBUG_GUI=1 enables the GUI-path diagnostic log ([dbg] ...). It is
            deliberately off by default so a normal run stays quiet. */
        bool guiDebugEnabled()
        {
            static const bool enabled =
                juce::SystemStats::getEnvironmentVariable ("RRS_DEBUG_GUI", "0") == "1";
            return enabled;
        }

        void dbg (const juce::String& text)
        {
            if (guiDebugEnabled())
                std::cerr << "[dbg] " << text.toStdString() << std::endl;
        }

        juce::String modelSummary (const InputTrackModel& model)
        {
            juce::String text ("model: inputs=[");
            bool first = true;

            for (auto& input : model.getInputs())
            {
                text << (first ? "" : " ") << "(" << input.hardwareInput << ","
                     << (input.enabled ? 1 : 0) << "," << juce::String (input.trimDb, 1) << ")";
                first = false;
            }

            text << "] tracks=[";
            first = true;

            for (auto& track : model.getTracks())
            {
                text << (first ? "" : " ") << "(" << track.index << ","
                     << (track.armed ? 1 : 0) << "," << track.inputHardware << ")";
                first = false;
            }

            return text << "]";
        }
    }

    Session::Session (AudioEngine& engineRef)
        : audio (engineRef)
    {
        // Raw device tap for the input meters (see `InputTap`). Registered for the
        // whole Session lifetime: the device callback list is independent of
        // edits, playback contexts and monitor modes.
        for (auto& gain : inputTrimGain)
            gain.store (1.0f, std::memory_order_relaxed);

        inputTap = std::make_unique<InputTap> (inputLevels, inputTrimGain);
        audio.deviceManager().deviceManager.addAudioCallback (inputTap.get());

        // Owner decision (2026-12-10): the Tracktion DEVICE monitor is never our
        // monitoring path (the routing MON bus is), but Tracktion creates/re-creates
        // input devices monitoring ON. React to device-list changes on the message
        // thread and force it off again right there (see changeListenerCallback).
        audio.deviceManager().deviceManager.addChangeListener (this);
    }

    Session::~Session()
    {
        stopTimer();

        resetCueListenStateForEditReplacement();

        if (edit != nullptr && monitoringBypassActive)
            clearMonitoringBypass();

        audio.deviceManager().deviceManager.removeChangeListener (this);

        if (inputTap != nullptr)
        {
            audio.deviceManager().deviceManager.removeAudioCallback (inputTap.get());
            inputTap.reset();
        }

        // A concert session must never be left claiming "recording": finalize its
        // manifest while the Edit (and the engine's take files) still exist.
        endConcertRecording();

        // The recording namer is owned by the ENGINE (which outlives this
        // Session): drop it before any member dies, otherwise the lambda's
        // captured `this` would outlive the object.
        audio.behaviour().setRecordingNamer (nullptr);

        // C3: destroy the in-window FX editor while its plugin instance (inside
        // the Edit) is still alive, before the Edit is torn down.
        releaseEmbeddedEditor();

        detachMeters();
        // Device level-measurer clients live in the engine's WaveInputDevices
        // (which outlive this Session): drop them BEFORE any member dies, or the
        // audio callback would call into a destroyed Session.
        detachDeviceMeters();
        endRecordPassMutes();

        if (edit != nullptr)
        {
            // A *clean* shutdown must leave no recovery artifacts behind. The quit
            // path (MainComponent::requestQuit) has already prompted for unsaved
            // work, so writing an autosave temp version here would make the next
            // launch show a spurious "an unsaved version was found" recovery
            // prompt for a session the user deliberately closed (the old
            // unconditional `saveTempVersion` bug).
            //
            // Drop the temp version (exactly like Session::close does) and clear
            // the sentinel, so only a real crash - where this destructor never
            // runs - is ever flagged as interrupted (FR-REC-8 / FR-PRJ-3).
            // The EditFileOperations object must be destroyed *before* the Edit:
            // its destructor touches the Edit's engine/project manager.
            {
                te::EditFileOperations ops (*edit);
                ops.deleteTempVersion();
            }
            resetAbSessionStateForEditReplacement();
            masterLimiterPlugin = nullptr;
            masterLoudnessPlugin = nullptr;
            masterAbPlugin = nullptr;
            edit.reset();
        }

        clearInterruptionMarker();
    }

    //==============================================================================
    bool Session::createNew (const juce::File& requestedFile)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        // A new session must not inherit the previous session's region selection:
        // the bounds are transient UI state, so a stale [start, end] would
        // highlight/render a region that no longer exists (FR-EXP-2).
        clearSelection();

        auto file = requestedFile != juce::File() ? requestedFile : paths::defaultEditFile();

        if (! file.getParentDirectory().createDirectory())
        {
            lastError = "Could not create the sessions directory:\n" + file.getParentDirectory().getFullPathName();
            return false;
        }

        if (! createOrOpenEdit (file, false))
            return false;

        // Tracktion's `createEmptyEdit` gives a brand-new Edit a master default of
        // -3 dB (`Edit::Options::defaultMasterVolumedB`). RAW Radio sessions start
        // at unity so the mixer and the exported WAV are predictable (a fresh
        // session's render matches the engineer's monitoring with no hidden trim).
        // Reopened projects keep their stored master gain, restored in
        // `createOrOpenEdit`.
        setMasterGainDb (0.0f);

        writeInterruptionMarker();
        configureTracks();
        save();
        notifyChanged();
        return true;
    }

    bool Session::open (const juce::File& file)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (! file.existsAsFile())
        {
            lastError = "Session file does not exist:\n" + file.getFullPathName();
            return false;
        }

        // Epic 9 (FR-CM-4): a saved concert studio project under
        // `<root>/studio/session.tracktionedit` re-opens with its concert context
        // (provenance, link groups, studio project), not as an anonymous session.
        // This is the path the startup "last session" restore and the ordinary
        // Open chooser take.
        juce::File concertRoot;

        if (isConcertStudioEdit (file, concertRoot))
        {
            const auto loaded = StudioProject::load (concertRoot);

            if (loaded.success)
                return openConcertSession (*loaded.project);

            // The mix is the user's work and must still open; the source session
            // being unreadable is reported, not fatal.
            const auto sourceError = loaded.error;
            const bool opened = openEditFile (file);

            if (opened)
                lastError = "The concert source is unavailable, opened the saved mix only.\n" + sourceError;

            return opened;
        }

        return openEditFile (file);
    }

    bool Session::openEditFile (const juce::File& file, bool markInterruption)
    {
        // Drop the previous session's region selection (transient, not
        // serialised): otherwise the region highlight and Export-region would
        // use times from the session that was just replaced (FR-EXP-2).
        clearSelection();

        if (! createOrOpenEdit (file, true))
            return false;

        if (markInterruption)
            writeInterruptionMarker();

        configureTracks();
        notifyChanged();
        return true;
    }

    bool Session::isConcertStudioEdit (const juce::File& sessionFile, juce::File& rootOut)
    {
        if (! sessionFile.getFileName().equalsIgnoreCase ("session.tracktionedit"))
            return false;

        const auto studioDirectory = sessionFile.getParentDirectory();

        if (! studioDirectory.getFileName().equalsIgnoreCase ("studio"))
            return false;

        const auto root = studioDirectory.getParentDirectory();

        if (! root.getChildFile ("raw").getChildFile ("recording.json").existsAsFile()
            && ! root.getChildFile ("record.json").existsAsFile())
            return false;

        rootOut = root;
        return true;
    }

    // `loadIfExists == false` makes this a genuine "New": even if the chosen file
    // exists it is not loaded, an empty Edit is created (and then saved over it).
    // "Open" passes true so an existing session is loaded.
    bool Session::createOrOpenEdit (const juce::File& file, bool loadIfExists)
    {
        // A concert recording session belongs to the Edit being replaced:
        // finalize its manifest first so the folder is never left "recording".
        endConcertRecording();

        // A drag belongs to the Edit that is about to be replaced: forget it (it
        // holds a marker ID, never a clip pointer, so there is nothing to unwind).
        cancelMarkerDrag();

        // Same for an open automation offset gesture and an open write pass (they
        // die with the Edit).
        abortAutomationPassForEditReplacement();
        offsetGesture = {};

        // Open built-in parameter drags die with the Edit too (track and clip scopes).
        builtinGestureActive = false;
        builtinGestureDirty = false;
        clipBuiltinGestureActive = false;
        clipBuiltinGestureDirty = false;

        // C3: an in-window FX editor belongs to THIS Edit's plugin instance; drop
        // it before the Edit is replaced (destroy-before-create on the message thread).
        releaseEmbeddedEditor();

        endRecordPassMutes();
        // Epic 8 phase 5c (M3): the punch prep (clip mutes + tracked Clip::Ptrs)
        // belongs to the Edit being replaced — drop the tracking here so no
        // pointer to the old Edit survives.
        punchPrepActive = false;
        punchPrepMutedClips.clear();
        punchPrepTakeSpans.clear();
        punchPrepWindow = {};
        inputLevels.reset();
        deviceInputLevels.reset();
        // Detach meter clients BEFORE the Edit (and its LevelMeasurer plugins) is
        // destroyed, or the next detach reads freed measurers (ASan UAF on
        // Open A -> New B).
        detachMeters();
        detachDeviceMeters();

        // D1: a routing save deferred during a take belongs to the Edit that is about to
        // be REPLACED. Write it NOW even if the transport still rolls — `save()` lifts the
        // pass mutes itself, and the take dies with the Edit anyway — then clear the flag
        // so it can never leak into the next session (a stale flag would save the new Edit
        // spuriously and the old one would lose the edit). A failed write lands in the
        // sticky `pendingSaveError`, never swallowed (D1/D3).
        flushPendingRoutingSave();
        routingSavePending = false;
        pendingTrackRenames.clear();

        // D2: the warnings belong to the session being replaced. Cleared BEFORE anything of
        // the new session runs, so the warnings IT raises (an unreadable routing, a
        // sanitised model, …) are the ones the UI will see. The sequence counter keeps
        // growing, so nothing older can be displayed again.
        clearStudioWarnings();
        ++sessionSerial;

        resetCueListenStateForEditReplacement();
        cueSendGestureActive = false;
        cueSendGestureDirty = false;

        resetAbSessionStateForEditReplacement();
        masterLimiterPlugin = nullptr;
        masterLoudnessPlugin = nullptr;
        masterAbPlugin = nullptr;
        edit.reset();

        // A concert import belongs to the Edit being replaced; `openConcertSession`
        // re-establishes it after this call.
        studioProject.reset();
        linkGroups.clear();

        auto& engine = audio.engine();

        if (loadIfExists && file.existsAsFile())
            edit = te::loadEditFromFile (engine, file);
        else
            edit = te::createEmptyEdit (engine, file);

        if (edit == nullptr)
        {
            lastError = "Failed to open or create the session:\n" + file.getFullPathName();
            editFile = juce::File();
            return false;
        }

        editFile = file;
        edit->playInStopEnabled = true;
        inputsConfigured = false;

        // Epic 8 phase 5a: loop range and punch-in/out are persisted in the Edit's
        // TRANSPORT state, but the two ACTIVE flags are transient intents: an opened
        // session must not unexpectedly start playing in a loop or recording in
        // punch mode. Keep the saved loop POINTS (the band still shows the region),
        // reset the flags. `setLoopEnabled`/punch are re-engaged explicitly.
        if ((bool) edit->getTransport().looping)
            edit->getTransport().looping = false;

        if ((bool) edit->recordingPunchInOut)
            edit->recordingPunchInOut = false;

        // P2-1b (FR-AUT-3): automation read/write are always on in the studio; a
        // foreign Edit saved with `automationRead=false`/`automationWrite=false`
        // must not silence curves or write-on-move.
        forceAutomationReadWriteFlags();

        // FR-AUT-7: an automation curve whose parameter no longer exists must not be
        // fatal — report it and keep going (playback uses the static value).
        warnAboutOrphanAutomationCurves();

        // Resolve relative media paths against this session file. Tracktion only
        // does that through the ProjectManager (we have no project), so without an
        // explicit resolver a saved relative source - exactly what a concert
        // session produces (`../raw/tracks/NN_role.wav`, FR-CM-4 portable
        // project) - would resolve against the process CWD and be lost on reopen.
        applyRelativePathResolver (file);

        // R2b-1: the Inputs/Tracks model lives in the edit state.
        loadInputTrackModelFromEdit();

        // R2b-2: a studio session with NO model adopts the studio default (inputs
        // 1..2 enabled, one track on input 1). A VALID stored model is authoritative
        // even when it is empty (the owner deleted every track); only a missing or
        // unreadable state gets the seed. Concert projects and playback-only imports
        // keep their own (empty) model: they are not recorded this way.
        if (inputTrackModel.isEmpty()
            && (! hadStoredInputTrackModel || storedInputModelUnreadable)
            && ! isConcertRecordingSession() && ! hasPlaybackOnlyTracks())
        {
            inputTrackModel = InputTrackModel::studioDefault (2);
            storeInputTrackModelInEdit();
        }

        // Restore the app-level master state. The real fader gain and the mute
        // state are read from their own Edit-state properties so they stay
        // independent of the master volume plugin (which stores -100 dB while
        // muted). Sessions written before those properties existed fall back to
        // the plugin gain with mute off.
        if (edit->state.hasProperty (idMasterGain) || edit->state.hasProperty (idMasterMuted))
        {
            masterGainDb = juce::jlimit (-100.0f, 12.0f,
                                         (float) (double) edit->state.getProperty (idMasterGain, 0.0));
            masterMuted  = (bool) edit->state.getProperty (idMasterMuted, false);
        }
        else
        {
            masterGainDb = 0.0f;

            if (auto volume = edit->getMasterVolumePlugin())
                masterGainDb = juce::jlimit (-100.0f, 12.0f, volume->getVolumeDb());

            masterMuted = false;
        }

        // Normalise the plugin to the restored state (no-op when already
        // consistent, so opening an unchanged session stays clean).
        applyMasterGain();

        // Count-in (FR-REC-10) is a per-session property. Restore it from the
        // Edit state and re-apply it to the engine, whose own copy lives in the
        // user-global Settings.xml. Sessions written before the property existed
        // seed from the engine's current value so behaviour is unchanged for
        // them, while every subsequent change is saved with the project.
        if (edit->state.hasProperty (idCountInMode))
            countInMode = static_cast<te::Edit::CountIn> (
                juce::jlimit (0, (int) te::Edit::CountIn::oneBeat,
                              (int) edit->state.getProperty (idCountInMode, 0)));
        else
            countInMode = edit->getCountInMode();

        edit->setCountInMode (countInMode);

        // Epic 5: re-enable the persisted MIDI input device so a reopened
        // session is ready to record MIDI without re-selecting the device.
        if (auto selectedMidi = edit->state.getProperty (idMidiInput).toString(); selectedMidi.isNotEmpty())
            if (auto* device = findMidiInputByName (selectedMidi))
                device->setEnabled (true);

        // Direct recorded takes into <sessionDir>/Recordings/.
        audio.behaviour().setRecordingsDirectory (paths::recordingsDirectoryFor (file));

        // R2b-2: predictable, unique take names (`<session>_<track>_Take_<n>.wav`)
        // and the persisted monitor mode/gate.
        installStudioTakeNamer();
        loadMonitoringStateFromEdit();
        loadMonitorLimiterState();

        // M6: migrate a legacy engine mute into the EXPLICIT-mute flag. Older
        // sessions have Tracktion's mute with no `rrsExplicitMute`; without this,
        // `isTrackMuted` reads false and the next solo-bypass pass erases it.
        migrateLegacyMutes();
        ensureTrackGainStagePlugins();
        loadRoutingFromEdit();

        std::cerr << "[device] startup input channels: " << audio.getNumActiveInputChannels()
                  << std::endl;
        ensureInputChannelsOpen();

        // The saved model can hold more input tracks than the project (owner: 5 vs
        // 1) — the panel and the project then disagree. Recreate the missing input
        // tracks on open, but ONLY in that narrow case: an ordinary session
        // (equal counts) is untouched, a session with no input track keeps the
        // existing `configureTracks` recovery, and concert/playback projects (which
        // have their own rails) are never rewired.
        if (loadIfExists
            && ! hasPlaybackOnlyTracks()
            && inputTrackIndices().size() > 0
            && inputTrackModel.getTracks().size() > (size_t) inputTrackIndices().size())
            applyInputTrackModelToEngine();

        startTimerHz (10);
        lastAutosaveMs = juce::Time::getMillisecondCounterHiRes();
        refreshMetersIfNeeded();

        // A deferred save of the session being REPLACED is not reported through
        // `lastError` any more (this path clears it); it lives in `pendingSaveError` until
        // the UI consumes it (D1/D3).
        clearLastError();

        return true;
    }

    juce::String Session::getSessionName() const
    {
        return editFile != juce::File() ? editFile.getFileNameWithoutExtension()
                                        : juce::String ("No session");
    }

    //==============================================================================
    tracktion::AudioTrack* Session::getTrack (int index) const
    {
        if (edit == nullptr)
            return nullptr;

        const auto tracks = te::getAudioTracks (*edit);

        if (! juce::isPositiveAndBelow (index, tracks.size()))
            return nullptr;

        return tracks[index];
    }

    tracktion::AudioTrack* Session::getTrack() const
    {
        return getTrack (0);
    }

    int Session::getNumAudioTracks() const
    {
        return edit != nullptr ? te::getAudioTracks (*edit).size() : 0;
    }

    juce::String Session::getTrackName (int index) const
    {
        if (auto* track = getTrack (index))
            return track->getName();

        return {};
    }

    bool Session::setTrackName (int index, const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("rename a track"))
            return false;

        auto* track = getTrack (index);

        if (track == nullptr)
            return false;

        track->setName (name);
        notifyChanged();
        return true;
    }

    //==============================================================================
    bool Session::isInputTrack (const te::AudioTrack& track) const
    {
        return (bool) track.state.getProperty (idInputTrack, false);
    }

    void Session::applyRelativePathResolver (const juce::File& sessionFile)
    {
        if (edit == nullptr)
            return;

        // Tracktion's own resolution goes through the ProjectManager (this app has
        // no project), so a saved relative source would be resolved against the
        // process CWD and lost on reopen. Tracktion has TWO relative conventions,
        // decided by `File::getRelativePathFrom` at save time, which treats its
        // argument as a directory only when that file does NOT exist yet (`File`
        // normalises `..` lexically, so the file component is cancelled):
        //   * edit file already saved (capture/import, later saves) - path is
        //     relative to the session DIRECTORY (`Recordings/Take.wav`,
        //     `../audio/minus.wav`);
        //   * edit file not yet on disk (the first concert import) - path is
        //     relative to the session FILE (`../../raw/tracks/NN_role.wav`).
        // Prefer the directory form (the common case) and fall back to the file
        // form when only that resolves. The `existsAsFile` probes are bounded
        // stats; the engine resolves sources on load/prepare, not in the audio
        // callback (the callback plays already-open files).
        edit->filePathResolver = [sessionFile] (const juce::String& path) -> juce::File
        {
            if (juce::File::isAbsolutePath (path))
                return juce::File (path);

            const auto byDirectory = sessionFile.getParentDirectory().getChildFile (path);

            if (byDirectory.existsAsFile())
                return byDirectory;

            const auto byFile = sessionFile.getChildFile (path);

            return byFile.existsAsFile() ? byFile : byDirectory;
        };
    }

    bool Session::isPlaybackOnlyTrack (const te::AudioTrack& track)
    {
        return (bool) track.state.getProperty (idPlaybackTrack, false);
    }

    bool Session::hasPlaybackOnlyTracks() const
    {
        if (edit == nullptr)
            return false;

        for (auto* track : te::getAudioTracks (*edit))
            if (isPlaybackOnlyTrack (*track))
                return true;

        return false;
    }

    juce::Array<int> Session::inputTrackIndices() const
    {
        juce::Array<int> indices;

        if (edit == nullptr)
            return indices;

        const auto tracks = te::getAudioTracks (*edit);

        for (int i = 0; i < tracks.size(); ++i)
            if (isInputTrack (*tracks[i]))
                indices.add (i);

        // Back-compat: an Epic 1 session (or one opened before this version)
        // has no markers; the first track is the record track. Epic 5: a MIDI
        // track is never an input track, so it is not chosen here. Epic 9: a
        // playback-only track (concert channel / imported backing track) is never
        // promoted to the record track either.
        if (indices.isEmpty() && ! tracks.isEmpty() && ! isMidiTrack (*tracks[0])
            && ! isPlaybackOnlyTrack (*tracks[0]))
            indices.add (0);

        return indices;
    }

    //==============================================================================
    // MIDI / instrument tracks (Epic 5)
    bool Session::isMidiTrack (const te::AudioTrack& track) const
    {
        return (bool) track.state.getProperty (idMidiTrack, false);
    }

    bool Session::isMidiTrack (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);
        return track != nullptr && isMidiTrack (*track);
    }

    int Session::getNumMidiTracks() const
    {
        int count = 0;

        if (edit != nullptr)
            for (auto* track : te::getAudioTracks (*edit))
                if (isMidiTrack (*track))
                    ++count;

        return count;
    }

    int Session::addMidiTrack (const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("add a track"))
            return -1;

        if (edit == nullptr)
        {
            lastError = "Open a session before adding tracks.";
            return -1;
        }

        const auto index = createMidiTrackInternal (name);

        if (index < 0)
        {
            lastError = "Could not create the MIDI track.";
            return -1;
        }

        commitStructural();
        clearLastError();
        return index;
    }

    tracktion::WaveInputDevice* Session::resolveInputDeviceFor (const InputMapping& mapping) const
    {
        // RT-4: an unassigned (`None`) track resolves to NO device - otherwise a
        // `firstChannel==0` None track would resolve to device 0 and let trim /
        // monitoring / shared-detection touch another track's device.
        if (mapping.layout == InputLayout::None)
            return nullptr;

        auto& dm = audio.deviceManager();
        const auto numDevices = dm.getNumWaveInDevices();

        if (numDevices <= 0)
            return nullptr;

        // Prefer the device that actually carries the requested hardware channel
        // (with mono grouping every channel is its own device; with the default
        // stereo-pair grouping both channels of a pair resolve to one device).
        for (int i = 0; i < numDevices; ++i)
            if (auto* device = dm.getWaveInDevice (i))
                if (device->getChannels().containsDeviceChannel (mapping.firstChannel))
                    return device;

        // RT-2: no device carries the channel -> return null. There used to be a
        // silent clamp to `getWaveInDevice(jlimit(0, count-1, firstChannel))`,
        // which made "input 3" duplicate "input 2" (and `getWaveInDevice` does no
        // bounds check of its own). Callers must now treat null as "channel not
        // on the device" instead of silently substituting one.
        return nullptr;
    }

    InputMapping Session::readTrackMapping (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return {};

        const auto indices = inputTrackIndices();
        const auto ordinal = juce::jmax (0, indices.indexOf (trackIndex));

        InputMapping mapping;
        mapping.firstChannel = (int) track->state.getProperty (idFirstChannel, ordinal);
        mapping.numChannels  = juce::jmax (1, (int) track->state.getProperty (idNumChannels, 1));

        const auto layoutText = track->state.getProperty (idLayout, ordinal == 0 ? "auto" : "mono").toString();
        mapping.layout = inputLayoutFromString (layoutText);

        // A track created outside addAudioTrack (e.g. a crash-recovered Epic 1
        // session) still maps to a real channel.
        mapping.firstChannel = juce::jmax (0, mapping.firstChannel);
        return mapping;
    }

    void Session::writeTrackMapping (te::AudioTrack& track, const InputMapping& mapping)
    {
        track.state.setProperty (idInputTrack, true, nullptr);
        track.state.setProperty (idFirstChannel, mapping.firstChannel, nullptr);
        track.state.setProperty (idNumChannels, juce::jmax (1, mapping.numChannels), nullptr);
        track.state.setProperty (idLayout, inputLayoutToString (mapping.layout), nullptr);
    }

    InputMapping Session::getTrackInputMapping (int trackIndex) const
    {
        return readTrackMapping (trackIndex);
    }

    std::vector<SpanOwner> Session::inputSpans (int excludeTrack) const
    {
        // The spans of the ASSIGNED input tracks (RT-1/RT-6): the single occupancy
        // source for the conflict check (setTrackInputMapping) and the Channel menu
        // (getInputChannelMenu). `None` tracks occupy nothing and are skipped.
        const int deviceChannels = juce::jmax (0, audio.getNumActiveInputChannels());

        std::vector<SpanOwner> spans;

        for (auto index : inputTrackIndices())
        {
            if (index == excludeTrack)
                continue;

            const auto mapping = readTrackMapping (index);
            const int need = mappingChannelSpan (mapping, deviceChannels);

            if (need <= 0)
                continue;

            spans.push_back ({ mapping.firstChannel, need, index });
        }

        return spans;
    }

    bool Session::canSetTrackInputMapping (int trackIndex, const InputMapping& mapping,
                                           juce::String* reason) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr || ! isInputTrack (*track))
        {
            if (reason != nullptr)
                *reason = "Only input tracks can be assigned a hardware input.";

            return false;
        }

        const int deviceChannels = juce::jmax (0, audio.getNumActiveInputChannels());
        const int need = mappingChannelSpan (mapping, deviceChannels);

        // Unassigned occupies nothing; with no device open there is nothing to
        // conflict with either (the planner surfaces an off-device reason later).
        if (need <= 0 || deviceChannels <= 0)
            return true;

        const auto occupancy = buildSpanOccupancy (inputSpans (trackIndex), deviceChannels);
        const auto check = checkSpanOccupancy (mapping.firstChannel, need, deviceChannels, occupancy);

        // RT-6/I6 refuses exactly the case the owner named: switching to a STEREO
        // PAIR (a 2-channel span) whose pair would take a channel owned by another
        // track. Two deliberate non-refusals:
        //   * an identical span shares (RT-4) - `check` already reports None;
        //   * a mono/multi span overlapping an owned channel stays writable so the
        //     planner can report it as a per-track problem (RT-2b pin-invalid) —
        //     the pre-RT-6 behaviour those tests pin.
        if (need != 2 || check.conflict != SpanConflict::OwnedByOther)
            return true;

        if (reason != nullptr)
        {
            // Reuse the planner's wording (describeInputProblem) so the refusal and
            // the per-track problem read identically - one message source (RT-3 M1).
            rrs::TrackLayoutResult r;
            r.trackIndex = trackIndex;
            r.firstChannel = mapping.firstChannel;
            r.need = need;
            r.layout = planLayoutFor (mapping.layout, deviceChannels);
            r.placed = false;
            r.error = InputGroupingError::OccupiedNeighbour;
            r.ownerTrackIndex = check.ownerTrackIndex;
            r.conflictChannel = check.conflictChannel;
            *reason = describeInputProblem (r);
        }

        return false;
    }

    std::vector<ChannelMenuItem> Session::getInputChannelMenu (int trackIndex) const
    {
        const int deviceChannels = getNumInputChannels();

        // No device open: keep the historical single, unmarked channel so the menu
        // is never empty (assignment still works; the planner flags it later).
        if (deviceChannels <= 0)
            return { ChannelMenuItem { 0, ChannelAvailability::Free, -1 } };

        const auto mapping = readTrackMapping (trackIndex);
        int proposedNeed = mappingChannelSpan (mapping, deviceChannels);

        // An unassigned track offers single channels (its span is not defined yet).
        if (proposedNeed <= 0)
            proposedNeed = 1;

        return channelMenuModel (proposedNeed, deviceChannels, inputSpans (trackIndex));
    }

    bool Session::isTrackRecording (int trackIndex) const
    {
        return isRecording() && isTrackArmed (trackIndex);
    }

    void Session::detachTrackFromHardwareInput (int trackIndex)
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr || ! isInputTrack (*track))
            return;

        // Remember how to turn this track back into an input track *before* the
        // mapping is cleared. Removing the instrument from the converted track
        // restores the input marker, channel mapping, trim and monitoring from
        // this snapshot (requirement: a conversion must never be a one-way trip
        // that kills the mic). Native MIDI tracks (added via `addMidiTrack`)
        // never carry this marker, so only converted tracks are ever restored.
        const auto previousMapping = readTrackMapping (trackIndex);
        track->state.setProperty (idRestoreAsInput, true, nullptr);
        track->state.setProperty (idRestoreFirstChannel, previousMapping.firstChannel, nullptr);
        track->state.setProperty (idRestoreNumChannels, juce::jmax (1, previousMapping.numChannels), nullptr);
        track->state.setProperty (idRestoreLayout, inputLayoutToString (previousMapping.layout), nullptr);
        track->state.setProperty (idRestoreInputGainDb, (double) getTrackInputGainDb (trackIndex), nullptr);

        // Drop the engine-side wave routing first: the instance keeps targeting
        // this track otherwise, even after the state marker is gone (the QA
        // "input + MIDI" dual state).
        auto* waveIn = resolveInputDeviceFor (previousMapping);

        if (waveIn != nullptr)
        {
            for (auto* instance : edit->getAllInputDevices())
                if (&instance->getInputDevice() == waveIn)
                    juce::ignoreUnused (instance->removeTarget (track->itemID, &edit->getUndoManager()));

            // Silence/disable the device only when no other input track still
            // maps to it - with multitrack, one device can back several tracks.
            bool shared = false;

            for (auto index : inputTrackIndices())
                if (index != trackIndex && resolveInputDeviceFor (readTrackMapping (index)) == waveIn)
                    shared = true;

            if (! shared)
            {
                waveIn->setMonitorMode (te::InputDevice::MonitorMode::off);
                waveIn->setEnabled (false);
            }
        }

        // Clear the input-track marker and mapping so `inputTrackIndices()` no
        // longer returns the track.
        track->state.removeProperty (idInputTrack, nullptr);
        track->state.removeProperty (idFirstChannel, nullptr);
        track->state.removeProperty (idNumChannels, nullptr);
        track->state.removeProperty (idLayout, nullptr);
        track->state.removeProperty (idInputGainDb, nullptr);

        // The live input assignment no longer matches the Edit: force the next
        // configureTracks() to rebuild it (otherwise the flag could stay true
        // after the conversion until some unrelated reconfiguration).
        inputsConfigured = false;
    }

    bool Session::convertTrackToMidi (int trackIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr || ! isInputTrack (*track))
        {
            lastError = "Only an input track can be converted to a MIDI track.";
            return false;
        }

        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        // Detaching snapshots the input mapping into the restore marker, so this
        // conversion is reversible: removing the hosted instrument returns the
        // track to its input state (monitoring included) rather than killing it.
        detachTrackFromHardwareInput (trackIndex);
        track->state.setProperty (idMidiTrack, true, nullptr);

        // Detaching leaves its model row without a live input twin: drop that row
        // (engineItemID-only, so an unbound rail is never eaten).
        if (prunePhantomModelTracks() > 0)
        {
            storeInputTrackModelInEdit();
            pruneRoutingToModel();
        }

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::trackWasConvertedFromInput (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);
        return track != nullptr && (bool) track->state.getProperty (idRestoreAsInput, false);
    }

    bool Session::restoreInputStateFromMarker (int trackIndex)
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr || ! trackWasConvertedFromInput (trackIndex))
            return false;

        InputMapping mapping;
        mapping.firstChannel = juce::jmax (0, (int) track->state.getProperty (idRestoreFirstChannel, 0));
        mapping.numChannels  = juce::jmax (1, (int) track->state.getProperty (idRestoreNumChannels, 1));
        mapping.layout = inputLayoutFromString (track->state.getProperty (idRestoreLayout, "auto").toString());

        const auto gainDb = (float) (double) track->state.getProperty (idRestoreInputGainDb, 0.0);

        // Restore the input marker + mapping first, then drop the MIDI marker, so
        // the track is an input track again (never both).
        writeTrackMapping (*track, mapping);
        track->state.setProperty (idInputGainDb, (double) gainDb, nullptr);
        track->state.removeProperty (idMidiTrack, nullptr);

        track->state.removeProperty (idRestoreAsInput, nullptr);
        track->state.removeProperty (idRestoreFirstChannel, nullptr);
        track->state.removeProperty (idRestoreNumChannels, nullptr);
        track->state.removeProperty (idRestoreLayout, nullptr);
        track->state.removeProperty (idRestoreInputGainDb, nullptr);

        // Re-enable the wave device, re-target the track and re-apply monitoring.
        // Persisting is left to the caller, which already saves/sends once after
        // the instrument removal; save()ing here too duplicated the round-trip.
        inputsConfigured = false;
        configureTracks();

        // Review M1: `convertTrackToMidi` prunes the model row that lost its engine
        // twin (the track was MIDI then). The restore makes the track an ENGINE input
        // again, so its row must come back BEFORE the caller saves — otherwise the
        // panel shows no track for a live input (and the model does not match the
        // engine) until some unrelated sync. The sync re-adopts/creates the row,
        // persists it and audits, exactly like the delete path does. Never while
        // `applyInputTrackModelToEngine` walks the model (it holds a reference).
        if (! applyingInputModelToEngine)
            syncModelWithEngineInputTracks();

        return true;
    }

    int Session::createMidiTrackInternal (const juce::String& name)
    {
        if (edit == nullptr)
            return -1;

        auto track = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit), nullptr, true);

        if (track == nullptr)
            return -1;

        track->state.setProperty (idMidiTrack, true, nullptr);
        track->setName (name.isNotEmpty() ? name
                                          : ("MIDI " + juce::String (getNumMidiTracks())));
        return getNumAudioTracks() - 1;
    }

    int Session::getNumInputChannels() const
    {
        return audio.getNumActiveInputChannels();
    }

    TrackBinding* Session::modelBindingForEngineTrack (int trackIndex)
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return nullptr;

        for (auto& binding : inputTrackModel.getTracks())
            if (binding.engineItemID.isNotEmpty()
                && binding.engineItemID == track->itemID.toString())
                return &binding;

        const auto ordinal = inputTrackIndices().indexOf (trackIndex) + 1;
        return ordinal > 0 ? inputTrackModel.findTrack (ordinal) : nullptr;
    }

    bool Session::setTrackInputMapping (int trackIndex, const InputMapping& mapping)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        // Only record/input tracks may carry a hardware-input mapping. Without
        // this guard an imported/backing track could be turned into an input
        // track (`rrsInputTrack=true`) and bound to a hardware channel (default
        // 0), colliding with the real input track.
        if (! isInputTrack (*track))
        {
            lastError = "Only input tracks can be assigned a hardware input.";
            return false;
        }

        // FR-CAP-31: remapping/layout change of a channel during an active
        // concert recording would stop or redirect its take file.
        if (isConcertChannelLocked())
        {
            if (readTrackMapping (trackIndex) == mapping)
                return true;

            lastError = concertguard::channelLockedMessage;
            return false;
        }

        // RT-6: refuse a layout change whose span overlaps a channel owned by a
        // DIFFERENT span (an identical span is shared - RT-4). The mapping is not
        // written, so the previous assignment is untouched (no silent overwrite).
        {
            juce::String conflict;

            if (! canSetTrackInputMapping (trackIndex, mapping, &conflict))
            {
                lastError = conflict.isNotEmpty() ? conflict
                                                  : "This input cannot be assigned.";
                return false;
            }
        }

        // Owner bug: changing ONE input re-targeted the playback context and the
        // engine created UNARMED destinations, while the model did not yet know the
        // other armed engine tracks — so all but the first lost their arm. Capture
        // the current engine arms into the model FIRST; `configureTracks()` below
        // re-applies them from the (now complete) model via `syncModelArmsToEngine`.
        if (! applyingInputModelToEngine)
            syncModelWithEngineInputTracks();

        writeTrackMapping (*track, mapping);

        // GUI: the mixer strip / lane input menu edits the ENGINE track directly.
        // Mirror it into the Inputs/Tracks model - the model stays the source of
        // truth for the panel AND for `record()`.
        if (auto* binding = modelBindingForEngineTrack (trackIndex))
        {
            const auto hardware = mapping.layout == InputLayout::None
                                      ? 0 : mapping.firstChannel + 1;

            if (binding->inputHardware != hardware)
            {
                binding->inputHardware = hardware;

                // Selecting a channel on a strip must also make it a usable model
                // input (the owner picked 14 while the model only had 1/15/16).
                if (hardware > 0)
                {
                    if (auto* input = inputTrackModel.findInput (hardware))
                        input->enabled = true;
                    else
                    {
                        InputSource source;
                        source.hardwareInput = hardware;
                        source.enabled = true;
                        source.role = "mic_" + juce::String (hardware);
                        auto inputs = inputTrackModel.getInputs();
                        inputs.push_back (source);
                        inputTrackModel.setInputs (inputs);
                        binding = inputTrackModel.findTrack (binding->index);
                    }
                }

                storeInputTrackModelInEdit();
                dbg ("model<-engine: track " + juce::String (binding->index)
                     + " input " + juce::String (hardware));
            }
        }

        // The engine track follows the MODEL's name (the model knows the real input,
        // so the mixer cannot claim "Input 2" for a channel that is `IN 05`). The old
        // code renamed after the ordinal; custom engine names are still respected when
        // the model has none.
        if (auto* binding = modelBindingForEngineTrack (trackIndex))
            if (binding->name.isNotEmpty() && track->getName() != binding->name)
                track->setName (binding->name);

        inputsConfigured = false;
        configureTracks();

        // RT-7 follow-up (recording-guard hole): NEVER restart playback while a take
        // is rolling - a restart can disturb/drop it. `configureTracks` already
        // refuses mid-take, so the new mapping stays pending (`inputsConfigured ==
        // false`) and the timer's full pass applies it right after the transport
        // stops, i.e. the mapping is remembered but nothing is mutated now.
        if (! isRecording())
            edit->restartPlayback();

        save();
        notifyChanged();
        return true;
    }

    //==============================================================================
    // Per-input-track record gain / trim (FR-REC-4)
    bool Session::setTrackInputGainDb (int trackIndex, float db, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr || ! isInputTrack (*track))
        {
            lastError = "Only input tracks have a record trim.";
            return false;
        }

        const auto clamped = juce::jlimit (minInputGainDb, maxInputGainDb, db);
        track->state.setProperty (idInputGainDb, (double) clamped, nullptr);

        // Mirror the engine track gain into the MODEL trim for its input, so the
        // two authorities cannot disagree: a model-path take re-applies
        // `applyInputTrackModelToEngine` and would otherwise reset a gain set on the
        // mixer strip to the model's stale 0 dB (owner: trim had no effect).
        const auto mapping = readTrackMapping (trackIndex);

        if (mapping.layout != InputLayout::None)
        {
            const auto hardware = juce::jlimit (1, 32, mapping.firstChannel + 1);

            if (inputTrackModel.findInput (hardware) != nullptr)
                if (inputTrackModel.setInputTrimDb (hardware, clamped))
                    storeInputTrackModelInEdit();

            // Apply to the live device now so monitoring and the next take both pick
            // it up without a reconfigure. The engine applies it on the audio thread
            // (plain gain multiply), so this is RT-safe. Apply to EVERY device
            // carrying the channel (stereo pair + split mono), not just the first.
            applyInputTrimToChannel (mapping.firstChannel,
                                     juce::jmax (1, mapping.numChannels), clamped);
        }

        // Persisting rewrites the whole `.tracktionedit`. During a UI drag the
        // caller passes `persist=false` on every mouse-move and saves once on
        // mouse-up, so the live gain still tracks the pointer without writing the
        // file per frame.
        if (persist)
            save();

        notifyChanged();
        return true;
    }

    float Session::getTrackInputGainDb (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return 0.0f;

        return juce::jlimit (minInputGainDb, maxInputGainDb,
                             (float) (double) track->state.getProperty (idInputGainDb, 0.0));
    }

    //==============================================================================
    // Take normalisation (peak-normalise a recorded clip, non-destructive).
    bool Session::normaliseTake (int trackIndex, float targetPeakDb, NormaliseResult* result)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        // The most recent wave clip on the track is the take to normalise,
        // chosen by timeline position (deterministic) rather than clip-list order.
        auto* take = latestWaveClip (*track);

        if (take == nullptr)
        {
            lastError = "No recorded take to normalise on this track.";
            return false;
        }

        const auto peak = readFilePeak (edit->engine, take->getOriginalFile());

        if (peak <= 0.0f)
        {
            lastError = "Could not read the take's audio to normalise it.";
            return false;
        }

        const auto peakDb = juce::Decibels::gainToDecibels (peak, -100.0f);
        const auto requestedGainDb = targetPeakDb - peakDb;

        // Tracktion clamps clip gain to [-100, +24] dB. A very quiet take (or a
        // target requiring more than +24 dB) is limited, so the take may fall
        // short of the requested target - report the achieved value instead of
        // assuming it landed on target.
        constexpr float minClipGainDb = -100.0f;
        constexpr float maxClipGainDb = 24.0f;
        const auto appliedGainDb = juce::jlimit (minClipGainDb, maxClipGainDb, requestedGainDb);

        take->setGainDB (appliedGainDb);

        if (result != nullptr)
        {
            result->appliedGainDb  = appliedGainDb;
            result->achievedPeakDb = peakDb + appliedGainDb;
            result->clamped        = std::abs (appliedGainDb - requestedGainDb) > 0.01f;
        }

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::normaliseLatestTake (float targetPeakDb, NormaliseResult* result)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
            return false;

        const auto rows = te::getAudioTracks (*edit);
        const auto inputIndices = inputTrackIndices();

        auto hasWaveClip = [] (te::AudioTrack* track)
        {
            return latestWaveClip (*track) != nullptr;
        };

        // Prefer the tracked takes (input tracks), newest channel last.
        for (int i = inputIndices.size() - 1; i >= 0; --i)
            if (auto* track = rows[inputIndices[i]])
                if (hasWaveClip (track))
                    return normaliseTake (inputIndices[i], targetPeakDb, result);

        // Fall back to any track that carries a wave clip.
        for (int i = rows.size() - 1; i >= 0; --i)
            if (hasWaveClip (rows[i]))
                return normaliseTake (i, targetPeakDb, result);

        lastError = "No recorded take to normalise.";
        return false;
    }

    //==============================================================================
    // Drops just one track's input target on every device (never another track's).
    static void releaseInputTargets (te::Edit& edit, const te::AudioTrack& track)
    {
        for (auto* instance : edit.getAllInputDevices())
            if (instance != nullptr)
                juce::ignoreUnused (instance->removeTarget (track.itemID, nullptr));
    }

    bool Session::configureTracks()
    {
#if RRS_STUDIO_TEST_HOOKS
        // FIRST line of the pass (before every early-out): a test asserting "this pass
        // ran and left the device off" must see -1 when the pass did not reach a device
        // — including the `edit == nullptr` / recording / no-device exits. Without the
        // reset the hook kept the value of an EARLIER pass and such an assertion could
        // never fail.
        monitorModeDuringApply = -1;
#endif

        if (edit == nullptr)
            return false;

        refreshMetersIfNeeded();

        // RT-3: never (re)group channels, re-target devices or rebuild the
        // wave-device list while a take is rolling - that drops or skips the
        // recording. timerCallback retries configureTracks() once the transport
        // stops (inputsConfigured stays false meanwhile).
        if (isRecording())
            return false;

        // Epic 1: a brand-new session starts with one input track. Note that
        // `createEmptyEdit` already adds a default track, so we mark/rename the
        // existing first track rather than only handling the zero-track case.
        // Epic 9: an imported concert session is playback-only - it must never
        // gain an input track (or have a channel converted into one) on open.
        if (! hasPlaybackOnlyTracks())
        {
            auto tracks = te::getAudioTracks (*edit);

            if (tracks.isEmpty())
            {
                auto track = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit), nullptr, true);

                if (track == nullptr)
                {
                    lastError = "Could not create the audio track.";
                    return false;
                }

                track->setName ("Input 1");
                writeTrackMapping (*track, InputMapping { 0, 1, InputLayout::Auto });
            }
            else
            {
                bool anyMarked = false;

                for (auto* track : tracks)
                    if (isInputTrack (*track))
                        anyMarked = true;

                // An opened Epic 1 session (or a default edit) has no markers:
                // track 0 is the record track. Epic 5: when track 0 is a MIDI
                // track (no audio-input track exists), add a fresh input track
                // rather than mutating the MIDI track into one.
                if (! anyMarked)
                {
                    if (isMidiTrack (*tracks[0]))
                    {
                        auto track = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit),
                                                                nullptr, true);

                        if (track != nullptr)
                        {
                            track->setName ("Input 1");
                            writeTrackMapping (*track, InputMapping { 0, 1, InputLayout::Auto });
                        }
                    }
                    else
                    {
                        tracks[0]->setName ("Input 1");
                        writeTrackMapping (*tracks[0], InputMapping { 0, 1, InputLayout::Auto });
                    }
                }
            }
        }

        const auto indices = inputTrackIndices();
        const int numInputTracks = indices.size();

        auto& dm = audio.deviceManager();

        // Epic 9: a concert session is playback-only. There is nothing to bind
        // and nothing to retry, so record the (empty) input state explicitly —
        // including the device signature - instead of returning false here 10
        // times a second (which the timer would answer with a save each tick).
        if (numInputTracks == 0 && hasPlaybackOnlyTracks())
        {
            appliedWaveDeviceCount = dm.getNumWaveInDevices();
            appliedInputChannelCount = juce::jmax (0, audio.getNumActiveInputChannels());
            inputsConfigured = true;
            return true;
        }

        const int deviceChannels = juce::jmax (0, audio.getNumActiveInputChannels());

        // Snapshot the previous device assignment BEFORE clearing, so a placed
        // track whose device changed can drop its stale target (review #1: a
        // placed track on a new device must not keep feeding from the old one).
        const std::map<int, int> previousTrackDevice = appliedTrackDevice;

        // The per-track status is rebuilt from scratch on every (re)configure.
        inputTrackProblems.clear();
        appliedTrackDevice.clear();
        appliedSpanDevice.clear();
        appliedSpanRepTrack.clear();

        // RT-7: invalidate the change signature until this pass records a new one.
        // `inputApplyCount` is deliberately NOT reset here (it is cumulative).
        appliedWaveDeviceCount = -1;
        appliedInputChannelCount = -1;

        // Nothing to route until a device is open (headless / interface opening):
        // not an error, keep retrying (timerCallback).
        if (deviceChannels <= 0 || dm.getNumWaveInDevices() <= 0)
            return false;

        // Derive the grouping from the tracks' layouts - one WaveInputDevice per
        // track ("1 track = 1 channel or 1 stereo pair"). If the engine exposed
        // fewer devices than we need, ask for per-channel devices (bounded, and
        // never during a take - see the guard at the top of configureTracks).
        const int neededDevices = juce::jmin (deviceChannels, numInputTracks);

        if (dm.getNumWaveInDevices() < neededDevices)
        {
            if (splitRequestAttempts++ < 2)
            {
                dm.setAllWaveInputsToNumChannels (1);
                return false; // async rebuild - retry next tick
            }

            lastError = "Not enough input devices on the current audio interface.";
            return false;
        }

        splitRequestAttempts = 0;

        // ONE rule (RT-1's `planInputLayout`): span validity, occupancy and the
        // per-track reason all come from the pure planner - Session must not
        // re-implement them (RT-3 M1/M2).
        std::vector<TrackInputRequest> requests;
        requests.reserve ((size_t) numInputTracks);

        for (auto index : indices)
        {
            const auto mapping = readTrackMapping (index);
            TrackInputRequest request;
            request.trackIndex = index;
            request.layout = mapping.layout;
            request.requestedChannel = mapping.firstChannel;
            request.needOverride = mapping.layout == InputLayout::MultiChannel ? mapping.numChannels : 0;
            requests.push_back (request);
        }

        const auto layoutPlan = planInputLayout (requests, deviceChannels);

        std::map<int, const TrackLayoutResult*> plannedByTrack;
        for (const auto& t : layoutPlan.tracks)
            plannedByTrack[t.trackIndex] = &t;

        // Record the per-track problems first, so even a fully-failed pass surfaces
        // the reasons (RT-2b / RT-3 B2/M2).
        juce::String firstProblem;

        for (auto index : indices)
        {
            const auto it = plannedByTrack.find (index);

            if (it == plannedByTrack.end() || it->second->placed)
                continue;

            const auto message = describeInputProblem (*it->second);

            if (message.isNotEmpty())
            {
                inputTrackProblems[index] = message;

                if (firstProblem.isEmpty())
                    firstProblem = message;
            }
        }

        bool anyAssigned = false;

        const int deviceCount = dm.getNumWaveInDevices();
        std::vector<char> deviceUsed ((size_t) deviceCount, 0); // one device per SPAN

        for (auto index : indices)
        {
            auto* track = getTrack (index);
            const auto it = plannedByTrack.find (index);

            // Unplaced = unassigned (None) or a problem: no target. Unassigned is
            // clean (no problem recorded); a problem was recorded above.
            if (track == nullptr || it == plannedByTrack.end() || ! it->second->placed)
            {
                if (track != nullptr)
                    releaseInputTargets (*edit, *track);

                continue;
            }

            const auto& planned = *it->second;
            const auto mapping = readTrackMapping (index);
            const std::pair<int, int> span { planned.firstChannel, planned.need };

            // RT-4: a device is allocated per SPAN, not per track, so two tracks
            // that share an identical span share one device (their channel
            // configuration is identical - no conflict). `appliedSpanDevice` IS
            // the lookup (single source; cleared at the top of this pass).
            const auto sharedSpan = appliedSpanDevice.find (span);
            const bool firstForSpan = sharedSpan == appliedSpanDevice.end();
            int chosen = -1;

            if (firstForSpan)
            {
                for (int d = 0; d < deviceCount && chosen < 0; ++d)
                    if (! deviceUsed[(size_t) d])
                        if (auto* dev = dm.getWaveInDevice (d))
                            if (dev->getChannels().containsDeviceChannel (planned.firstChannel))
                                chosen = d;

                for (int d = 0; d < deviceCount && chosen < 0; ++d)
                    if (! deviceUsed[(size_t) d])
                        chosen = d;

                if (chosen < 0)
                {
                    releaseInputTargets (*edit, *track);
                    inputTrackProblems[index] = "No free input device for this track.";

                    if (firstProblem.isEmpty())
                        firstProblem = inputTrackProblems[index];

                    continue;
                }

                deviceUsed[(size_t) chosen] = 1;
                appliedSpanDevice[span] = chosen;
                appliedSpanRepTrack[span] = index;
            }
            else
            {
                chosen = sharedSpan->second;
            }

            appliedTrackDevice[index] = chosen;

            // If this track's device CHANGED (or it had none before), drop its old
            // target first so it never feeds from two devices at once.
            {
                const auto prev = previousTrackDevice.find (index);

                if (prev == previousTrackDevice.end() || prev->second != chosen)
                    releaseInputTargets (*edit, *track);
            }

            auto* device = dm.getWaveInDevice (chosen);

            if (device == nullptr)
                continue;

            if (firstForSpan)
            {
                // The channel configuration is a property of the DEVICE, built from
                // this span's mapping. Shared tracks have an identical config, so
                // configuring it once per span is safe and sufficient.
                device->setChannelConfiguration (inputChannelConfigurationForMapping (mapping, deviceChannels));

                // INVARIANT (owner decision, spec 1.14.0): Tracktion's device monitor
                // for inputs is ALWAYS off — `monitoringEnabled` drives the routing
                // MON bus only. This line used to read `monitoringEnabled ? on : off`,
                // which live-played the microphone through the device monitor for the
                // WHOLE pass on every re-apply (an input/track edit with Monitor ON =
                // the input heard twice, comb-filtered) because the forced-off only ran
                // at the very end of `configureTracks`.
                device->setMonitorMode (te::InputDevice::MonitorMode::off);
                device->setInputGainDb (getTrackInputGainDb (index));

#if RRS_STUDIO_TEST_HOOKS
                // Test-only: the mode the device REALLY has at this point of the pass
                // (a regression to `monitoringEnabled ? on : off` shows up here, even
                // though the trailing `enforceDeviceMonitorOff()` would hide it later).
                monitorModeDuringApply = (int) device->getMonitorMode();
#endif

                if (! device->isEnabled())
                    device->setEnabled (true); // may schedule an async device-list rebuild

                if (dm.getNumWaveInDevices() != deviceCount)
                {
                    // The list changed under us: drop the half-built map and retry
                    // with the fresh list (a FULL re-apply after a rebuild is RT-7).
                    appliedTrackDevice.clear();
                    appliedSpanDevice.clear();
                    appliedSpanRepTrack.clear();
                    return false;
                }

                device = dm.getWaveInDevice (chosen);

                if (device == nullptr)
                    continue;
            }

            // moveToTrack = false: never drop another track's target (and shared
            // spans legitimately add several targets to one device).
            for (auto* instance : edit->getAllInputDevices())
                if (&instance->getInputDevice() == device)
                    if (auto result = instance->setTarget (track->itemID, false, &edit->getUndoManager(), 0);
                        ! result)
                        lastError = result.error();

            anyAssigned = true;
        }

        // RT-7: record the input "signature" of this pass so the timer can tell a
        // REAL device change (device list or ACTIVE INPUT CHANNEL COUNT) from a
        // steady state. Both parts matter: switching cards can keep the same number
        // of WaveInputDevices while the channel count changes (2 -> 8 -> 2), and
        // only the channel count drives off-device / "No input" resolution.
        appliedWaveDeviceCount = dm.getNumWaveInDevices();
        appliedInputChannelCount = juce::jmax (0, audio.getNumActiveInputChannels());

        // An empty device list (headless tests / no interface) is not an error.
        if (! anyAssigned)
        {
            if (firstProblem.isNotEmpty())
                lastError = firstProblem;

            return false;
        }

        edit->getTransport().ensureContextAllocated();
        edit->restartPlayback();

        inputsConfigured = true;
        ++inputApplyCount;

        // Tracktion re-targets create UNARMED destinations; the model is the
        // source of truth, so re-assert it (owner: changing one input disarmed all).
        syncModelArmsToEngine();

        // R4 gain staging: ensure the pre/post/fader taps exist on every track.
        ensureTrackGainStagePlugins();

        // Owner decision (2026-12-10): (re)building the input layout may have
        // re-created wave devices with Tracktion's default monitor ON; the routing
        // MON bus is the only monitoring path, so force the device monitor off again.
        enforceDeviceMonitorOff();

        // A channel missing/occupied is a real, user-facing error (RT-2b);
        // report it instead of clearing it with the success path.
        if (firstProblem.isNotEmpty())
            lastError = firstProblem;
        else
            clearLastError();

        return true;
    }

    int Session::addAudioTrack (const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("add a track"))
            return -1;

        if (edit == nullptr)
        {
            lastError = "Open a session before adding tracks.";
            return -1;
        }

        // FR-CAP-31: the concert namer maps audio-track order to channel index;
        // adding a track during the take would shift/overflow that mapping.
        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return -1;
        }

        const auto ordinals = inputTrackIndices();

        // Going multitrack: a lone Epic 1 record track maps the whole device
        // (Auto -> stereo); once a second track is added it must become an
        // explicit single hardware channel so the tracks do not overlap.
        if (ordinals.size() >= 1)
        {
            for (auto existing : inputTrackIndices())
            {
                auto mapping = readTrackMapping (existing);

                if (mapping.layout == InputLayout::Auto)
                {
                    mapping.layout = InputLayout::Mono;
                    writeTrackMapping (*getTrack (existing), mapping);
                }
            }
        }

        // Lowest hardware channel not covered by any ASSIGNED input track's SPAN
        // (RT-4 M3): a Stereo 0-1 track owns BOTH channels 0 and 1, so the next
        // track must start at 2 (not collide). `None` tracks hold no channel.
        const int deviceChannels = juce::jmax (0, audio.getNumActiveInputChannels());
        const int spanChannels = juce::jmax (1, deviceChannels);

        std::set<int> usedChannels;

        for (auto index : inputTrackIndices())
        {
            const auto mapping = readTrackMapping (index);

            if (mapping.layout == InputLayout::None)
                continue;

            // The track's real span: Mono -> 1, Stereo -> 2, MultiChannel -> its
            // own `numChannels` (`channelsPerLayout(planLayoutFor(...))` returns 2
            // for MultiChannel, so the count must be taken from the mapping).
            const int need = mapping.layout == InputLayout::MultiChannel
                                 ? juce::jmax (1, mapping.numChannels)
                                 : channelsPerLayout (planLayoutFor (mapping.layout, spanChannels));

            for (int c = 0; c < need; ++c)
                usedChannels.insert (mapping.firstChannel + c);
        }

        int nextChannel = 0;

        while (usedChannels.count (nextChannel) > 0)
            ++nextChannel;

        // RT-4: NEVER block track creation. With no free hardware channel the new
        // track is created in the valid, unassigned `None` state (assign later);
        // it is not given an off-device channel (which would be an error).
        const bool unassigned = deviceChannels > 0 && nextChannel >= deviceChannels;

        const auto ordinal = ordinals.size();

        auto track = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit), nullptr, true);

        if (track == nullptr)
        {
            lastError = "Could not create the audio track.";
            return -1;
        }

        InputMapping mapping;
        mapping.numChannels = 1;

        if (unassigned)
        {
            mapping.layout = InputLayout::None;
            mapping.firstChannel = 0;
        }
        else
        {
            mapping.firstChannel = nextChannel;
            mapping.layout = ordinal == 0 ? InputLayout::Auto : InputLayout::Mono;
        }

        writeTrackMapping (*track, mapping);
        // Never name an engine track after a TRACK ORDINAL (`Input 2`) — the mixer
        // would claim a channel that may be a different one (review P0 #4). Custom
        // names win; otherwise the ordinal-only `Track N`. The model, which records
        // the real input, names it in `applyInputTrackModelToEngine`.
        track->setName (name.isNotEmpty()
                            ? name
                            : "Track " + juce::String (ordinal + 1));

        // OWNER: `+` created an ENGINE track that the Inputs/Tracks panel never showed —
        // the model (its source of truth) was only synced from `record()` and
        // `setTrackInputMapping`. Declare the new track to the model HERE, before the
        // save, so it gets its binding, its default routing cell (the sync also persists
        // and audits, like every other model path) and appears in the panel at once.
        //
        // NEVER while `applyInputTrackModelToEngine` is walking the model: that function
        // holds a REFERENCE into `inputTrackModel.getTracks()` and calls us to append a
        // track for a model binding with no engine twin, so appending here would realloc
        // the vector mid-iteration (heap-use-after-free). In that path the model already
        // owns the track — there is nothing to sync.
        if (! applyingInputModelToEngine)
            syncModelWithEngineInputTracks();

        inputsConfigured = false;
        configureTracks();
        save();
        notifyChanged();

        ensureTrackGainStagePlugins();
        return getNumAudioTracks() - 1;
    }

    bool Session::removeAudioTrack (int index)
    {
        if (rejectAbMeasurementMutation ("remove a track"))
            return false;

        if (edit == nullptr)
            return false;

        // FR-CAP-31: removing a channel during the concert take would stop its
        // take file and make finalize() trim every other channel to the shortest.
        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        auto* track = getTrack (index);

        if (track == nullptr || getNumAudioTracks() <= 1)
        {
            lastError = "Cannot remove the last track.";
            return false;
        }

        // RT-9: removing a track mid-take would drop the take and its file. Refuse
        // for the track that is actually being written (recording + armed), not for
        // every track - the others may be removed even while a take rolls.
        if (isTrackRecording (index))
        {
            lastError = "Cannot remove a track while it is recording. Stop the take first.";
            return false;
        }

        // M3: the model is the source of truth on open, so a deleted engine track
        // must lose its model binding too — otherwise `applyInputTrackModelToEngine`
        // resurrects it (and it reappears after save/open).
        //
        // OWNER REPORT 2026-12-12 (phantoms): the old code GUESSED the row —
        // `engineItemID`, else the pre-delete input-track ORDINAL. A delete shifts the
        // ordinals, so the guess removed the WRONG row or none at all, and the rest sat
        // in the panel as phantom tracks while the timeline showed one lane. Reconcile
        // against the ENGINE instead: the sync re-binds/adopts by itemID or hardware,
        // then `prunePhantomModelTracks` drops whatever no longer has a live track.
        // Neither runs while `applyInputTrackModelToEngine` is walking the model (it
        // holds a reference into the tracks vector).
        // C3: a track deletion destroys its plugins; drop any in-window editor first.
        releaseEmbeddedEditor();
        // B1: detach meter clients before the track (and its LevelMeasurer) is
        // destroyed; configureTracks() below re-attaches to the remaining tracks.
        detachMeters();
        edit->deleteTrack (track);

        // Reconcile against the ENGINE (the review's note: the sync may ADOPT rows and
        // renumber them, so the prune below takes its own snapshot AFTER this call).
        syncModelWithEngineInputTracks();

        if (prunePhantomModelTracks() > 0)
        {
            storeInputTrackModelInEdit();
            pruneRoutingToModel();
        }

        inputsConfigured = false;
        configureTracks();
        save();
        notifyChanged();
        return true;
    }

    int Session::prunePhantomModelTracks()
    {
        // Concerts keep their rails: a model row there carries no engine identity, and
        // even a bound one may describe a planned channel, not a live studio track.
        if (edit == nullptr || applyingInputModelToEngine
            || isConcertSession() || isConcertRecordingSession())
            return 0;

        // Live engine INPUT tracks by identity. A model row that names an engine track
        // outside this set describes a track that was deleted (or converted to MIDI).
        juce::StringArray liveIDs;

        for (auto engineIndex : inputTrackIndices())
            if (auto* engineTrack = getTrack (engineIndex))
                liveIDs.addIfNotAlreadyThere (engineTrack->itemID.toString());

        // A model row is a phantom when it names an engine track that is gone, OR when
        // it is UNBOUND after the caller's sync. This is not a guess: the sync has
        // already adopted every row it could onto a live track (by itemID, then
        // hardware), so a row STILL without an identity has no engine track at all
        // (the legacy binding the ordinal heuristic used to mis-delete). The exception
        // is a DEFERRED apply: while a take rolls (or an apply is queued) a model-only
        // row is the operator's pending track, not a phantom.
        const bool unboundRowsMayBePending = isRecording() || pendingModelApply;

        // SNAPSHOT of the rows, taken AFTER the caller's sync: the sync may adopt rows
        // and renumber them, and iterating the live vector while `removeTrack()`
        // renumbers it would visit the wrong entries.
        std::vector<int> orphans;

        for (const auto& binding : inputTrackModel.getTracks())
        {
            if (binding.engineItemID.isNotEmpty())
            {
                if (! liveIDs.contains (binding.engineItemID))
                    orphans.push_back (binding.index);
            }
            else if (! unboundRowsMayBePending)
            {
                orphans.push_back (binding.index);
            }
        }

        // Highest index first: removing a row never renumbers the rows BELOW it, so
        // each `shiftAfterTrackRemoval` uses the index that is current at that moment —
        // exactly one shift per removed row (no double shift), and every surviving
        // row keeps its routing sends.
        int removed = 0;

        for (auto it = orphans.rbegin(); it != orphans.rend(); ++it)
            if (inputTrackModel.removeTrack (*it))
            {
                routingModel.shiftAfterTrackRemoval (*it);
                ++removed;
            }

        return removed;
    }

    //==============================================================================
    bool Session::importAudioFile (const juce::File& sourceFile)
    {
        if (rejectAbMeasurementMutation ("import audio"))
            return false;

        if (edit == nullptr)
        {
            lastError = "Open a session before importing.";
            return false;
        }

        const auto result = AudioImport::import (*edit, sourceFile);

        if (! result.success)
        {
            lastError = result.error;
            return false;
        }

        edit->restartPlayback();
        const bool saved = save();
        notifyChanged();

        if (! saved)
            return false;

        clearLastError();
        return true;
    }

    //==============================================================================
    // Concert-master session import (Epic 9 / stage R1)
    //
    // Contract: docs/STUDIO_SPEC.md §3.9.2 (FR-CM-1…7). The source session is
    // read-only; every write goes to `<root>/studio/`.
    bool Session::openConcertSession (const StudioProject& project, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        clearSelection();
        clearStudioWarnings();
        resetCueListenStateForEditReplacement();

        const auto studioDir = project.getStudioDirectory();
        const auto studioEditFile = studioDir.getChildFile ("session.tracktionedit");
        const bool reopen = studioEditFile.existsAsFile();

        if (! persist && ! reopen)
        {
            // Read-only diagnostic path (`--verify`): build the Edit in memory
            // and never touch `<root>/studio/`.
            if (! createOrOpenEdit (studioEditFile, false))
                return false;

            if (! buildConcertEdit (project))
            {
                // B1: the partial Edit stays alive on this read-only path; keep
                // the meters detached (metersTrackCount == -1) so no stale client
                // can outlive a later refresh/close.
                detachMeters();
                return false;
            }

            setMasterGainDb (0.0f);
        }
        else
        {
            if (! studioDir.isDirectory() && ! studioDir.createDirectory())
            {
                lastError = "Could not create the studio directory:\n" + studioDir.getFullPathName();
                return false;
            }

            if (reopen)
            {
                // FR-CM-4: re-opening the same session opens the existing studio
                // project instead of re-importing (no marker duplicates). Use the
                // plain path here - `open()` would recurse into this function.
                if (! openEditFile (studioEditFile, persist))
                    return false;

                if (getNumAudioTracks() == 0)
                {
                    lastError = "The studio project for this session has no tracks:\n"
                              + studioEditFile.getFullPathName()
                              + "\nDelete the studio folder to re-import the session.";
                    return false;
                }
            }
            else
            {
                if (! createOrOpenEdit (studioEditFile, false))
                    return false;

                if (! buildConcertEdit (project))
                {
                    // B1: detach before the partial Edit (and its measurers) is freed.
                    detachMeters();
                    resetAbSessionStateForEditReplacement();
                    masterLimiterPlugin = nullptr;
                    masterLoudnessPlugin = nullptr;
                    masterAbPlugin = nullptr;
                    edit.reset();
                    editFile = juce::File();
                    return false;
                }

                // Unity master like every fresh RAW Radio session (createNew does
                // the same); a reopened studio project keeps its stored value.
                setMasterGainDb (0.0f);

                if (! save())
                    return false;
            }
        }

        studioProject = std::make_unique<StudioProject> (project);
        restoreLinkGroups (project);

        if (persist)
            writeInterruptionMarker();

        // R2b-1 migration: an existing concert session (recorded before the
        // Inputs/Tracks model existed) gets all its channels as enabled inputs and
        // one track per input, exactly like a fresh concert preset — with the REAL
        // 1-based device channels of the manifest (`hardwareInput`; a manifest
        // without the field falls back to the channel ordinal, i.e. identity).
        if (persist && inputTrackModel.isEmpty())
        {
            juce::StringArray roles;
            std::vector<int> hardwareInputs;

            for (auto& channel : project.getChannels())
            {
                roles.add (channel.role);
                hardwareInputs.push_back (channel.hardwareInput > 0 ? channel.hardwareInput
                                                                    : channel.index);
            }

            adoptConcertInputModel (hardwareInputs, roles);
            storeInputTrackModelInEdit();
            save();
        }
        else if (persist && ! inputTrackModel.isEmpty())
        {
            // Bug-C repair for a model stored by the OLD identity preset: it numbered
            // the session channels 1..11 even though the console fed `efir_mic` from
            // input 14, so the channel plan opened 11 channels and the next apply
            // would have moved the track to channel 11. Re-point it at the manifest's
            // real channels (no-op unless the model is provably that preset's output).
            std::vector<int> hardwareInputs;

            for (auto& channel : project.getChannels())
                hardwareInputs.push_back (channel.hardwareInput > 0 ? channel.hardwareInput
                                                                    : channel.index);

            if (inputTrackModel.repairLegacyConcertInputs (hardwareInputs))
            {
                storeInputTrackModelInEdit();
                save();
                addStudioWarning ("Input numbers were taken from the session manifest: the "
                                  "model was numbered 1..N by an older build.");
                std::cerr << "[session] input model re-pointed at the manifest's hardware "
                             "inputs" << std::endl;
            }
        }

        // R2-A3d: a playback-only session must be audible: keep/reopen the audio
        // device and allocate the playback context (nothing is armed here, so no
        // input path is needed for playback).
        if (persist)
            ensureAudioDeviceOpen();

        configureTracks();

        // R2-A3d: the studio edit of a recorded session can still reference the
        // RAW take files (`studio/Recordings/*` from an ordinary record pass, or
        // the deleted `.take/` segments). Point every channel at the canonical
        // `audiofiles/NN_<role>.wav` from `record.json` (or `raw/tracks` for a cm
        // project) - idempotent, and it never touches an already canonical clip.
        if (persist)
        {
            const auto remapped = remapConcertClipsToCanonical (project.getChannels());

            if (remapped)
            {
                addStudioWarning ("Clip sources were re-pointed at the canonical "
                                    "audiofiles/*.wav of the session.");
                std::cerr << "[session] clip sources re-pointed at absolute audiofiles/*.wav"
                          << std::endl;
            }

            const auto resolution = inspectConcertClips();

            if (! resolution.missing.isEmpty())
            {
                addStudioWarning ("Missing audio for " + juce::String (resolution.missing.size())
                                    + " clip(s), e.g. " + resolution.missing[0]);
                lastError = "Missing audio: " + resolution.missing[0];
            }
        }

        notifyChanged();

        // The sidecar is the audit trail for a reopened project; failing to write
        // it is reported in `lastError` but does not invalidate the open session.
        if (persist && ! writeStudioNotes())
            return true;

        clearLastError();
        return true;
    }

    bool Session::buildConcertEdit (const StudioProject& project)
    {
        resetCueListenStateForEditReplacement();

        // P4-3c (LevelMeasurer UAF): `createOrOpenEdit` already attached the
        // track meter client to the default track that `createEmptyEdit` added.
        // That track is deleted below, so detach the clients FIRST — otherwise
        // `trackMeters` keeps a dangling `LevelMeasurer*` (the imported track
        // count is still 1, so `refreshMetersIfNeeded` would not re-attach) and
        // `Session::close()`/meter reads touch freed memory.
        detachMeters();

        // `createEmptyEdit` adds one default (input) track. A concert session is
        // playback-only, so start from an empty track list.
        for (auto* track : te::getAudioTracks (*edit))
            edit->deleteTrack (track);

        for (auto& channel : project.getChannels())
        {
            auto track = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit),
                                                    nullptr, true);

            if (track == nullptr)
            {
                lastError = "Could not create a track for channel \"" + channel.role + "\".";
                // B1: keep meters detached; the caller either resets the Edit or
                // leaves it live with metersTrackCount == -1 (safe to refresh later).
                return false;
            }

           #if RRS_STUDIO_TEST_HOOKS
            if (concert_build_test_hooks::failFlag().load (std::memory_order_acquire))
            {
                lastError = "Forced concert build failure (test hook).";
                return false;
            }
           #endif

            // Playback-only: no hardware input, never armable/input-mappable.
            // The channel index is the stable identity (cm roles may repeat and
            // the user may rename the track).
            track->state.setProperty (idPlaybackTrack, true, nullptr);
            track->state.setProperty (idStudioChannel, channel.index, nullptr);
            track->setName (channel.role.isNotEmpty() ? channel.role : channel.name);

            // FR-CM-1: the cm timeline is already flattened into `raw/tracks`, so
            // one whole-file clip from 0 is the entire import - `edits.clips` is
            // provenance and is deliberately not re-applied.
            const auto length = te::TimeDuration::fromSeconds (channel.lengthSeconds);
            const te::ClipPosition position { { te::TimePosition(), length }, {} };
            auto clip = track->insertWaveClip (channel.role, channel.file, position, false);

            if (clip == nullptr)
            {
                lastError = "Could not reference the channel audio:\n" + channel.file.getFullPathName();
                // B1: meters stay detached (see track == nullptr above).
                return false;
            }

            clip->setName (channel.name.isNotEmpty() ? channel.name : channel.role);
        }

        // FR-CM-2: `edits.markers` → engine markers/regions. Frames are integer
        // and the session is fixed at 48 kHz, so the mapping is exact.
        auto& markerManager = edit->getMarkerManager();
        int markerNumber = 1;

        for (auto& source : project.getMarkers())
        {
            const auto start = te::TimePosition::fromSamples (source.startFrame, 48000.0);
            const auto regionLength = source.endFrame > source.startFrame ? source.endFrame - source.startFrame : 1;
            const auto length = source.isRegion()
                                    ? te::TimeDuration::fromSamples (regionLength, 48000.0)
                                    : te::TimeDuration::fromSamples (1, 48000.0);

            auto marker = markerManager.createMarker (markerNumber++, start, length,
                                                      te::Clip::syncAbsolute, nullptr);

            if (marker == nullptr)
            {
                // Metadata only: never fail the import, report it instead.
                addStudioWarning ("Could not import marker \""
                                    + (source.label.isNotEmpty() ? source.label : source.id) + "\".");
                continue;
            }

            marker->setName (source.label.isNotEmpty() ? source.label : source.id);

            if (source.isRegion())
                marker->state.setProperty (idStudioRegion, true, nullptr);
        }

        // FR-CM-6: the import default is a hard-panned linked pair for `*_l`/`*_r`.
        auto trackForRole = [this, &project] (const juce::String& role) -> int
        {
            for (auto& channel : project.getChannels())
                if (channel.role.equalsIgnoreCase (role))
                    return findTrackIndexByChannel (channel.index);

            return -1;
        };

        for (auto& group : project.getLinkGroups())
        {
            for (int i = 0; i < group.roles.size(); ++i)
            {
                const auto trackIndex = trackForRole (group.roles[i]);

                if (trackIndex < 0)
                    continue;

                setTrackPan (trackIndex, i == 0 ? -1.0f : 1.0f);
            }
        }

        // Re-attach the meters to the imported tracks (detachMeters above reset
        // the track-count cache, so this builds fresh clients for the new tracks).
        refreshMetersIfNeeded();
        edit->restartPlayback();
        return true;
    }

    int Session::findTrackIndexByRole (const juce::String& role) const
    {
        const auto count = getNumAudioTracks();

        for (int i = 0; i < count; ++i)
            if (getTrackName (i) == role)
                return i;

        return -1;
    }

    int Session::findTrackIndexByChannel (int channelIndex) const
    {
        const auto count = getNumAudioTracks();

        for (int i = 0; i < count; ++i)
            if (auto* track = getTrack (i))
                if ((int) track->state.getProperty (idStudioChannel, -1) == channelIndex)
                    return i;

        return -1;
    }

    juce::File Session::getStudioDirectory() const
    {
        return studioProject != nullptr ? studioProject->getStudioDirectory() : juce::File();
    }

    std::vector<Session::LinkedTrackGroup> Session::getLinkGroups() const
    {
        return linkGroups;
    }

    void Session::restoreLinkGroups (const StudioProject& project)
    {
        linkGroups.clear();

        auto isValidConcertTrack = [this] (int trackIndex) -> bool
        {
            auto* track = getTrack (trackIndex);
            return track != nullptr && isPlaybackOnlyTrack (*track)
                   && track->state.hasProperty (idStudioChannel);
        };

        StudioProject::Notes notes;
        juce::String notesError;

        if (StudioProject::readNotesFile (project.getStudioDirectory(), notes, notesError))
        {
            for (auto& value : notes.linkGroups)
            {
                LinkedTrackGroup group;
                readStringMember (value, "id", group.id);
                readStringMember (value, "kind", group.kind);

                const auto rolesValue = value.getProperty (juce::Identifier ("roles"), {});

                if (auto* roles = rolesValue.getArray())
                    for (auto& role : *roles)
                        group.roles.add (role.toString());

                bool valid = ! group.roles.isEmpty();

                juce::String leadRole;
                readStringMember (value, "leadRole", leadRole);

                const auto indicesValue = value.getProperty (juce::Identifier ("trackIndices"), {});

                if (auto* indices = indicesValue.getArray())
                {
                    for (auto& index : *indices)
                    {
                        const auto trackIndex = (int) index;

                        if ((index.isInt() || index.isInt64()) && trackIndex >= 0
                            && trackIndex < getNumAudioTracks() && isValidConcertTrack (trackIndex))
                            group.trackIndices.add (trackIndex);
                        else
                            valid = false;
                    }
                }
                else
                {
                    valid = false;
                }

                if (group.trackIndices.size() != group.roles.size())
                    valid = false;

                if (valid)
                {
                    // Identity is the recorded channel index, never the track name:
                    // renaming a member must not break the pair.
                    const auto leadPosition = juce::jmax (0, group.roles.indexOf (leadRole));
                    group.leadTrackIndex = group.trackIndices[juce::jmin (leadPosition,
                                                                         group.trackIndices.size() - 1)];
                    linkGroups.push_back (group);
                }
            }
        }

        if (! linkGroups.empty())
            return;

        // No usable sidecar: rebuild the import defaults from the source session.
        // Resolve a role to its channel index first - roles may repeat, but the
        // channel index is unique by definition.
        auto channelIndexForRole = [&project] (const juce::String& role) -> int
        {
            for (auto& channel : project.getChannels())
                if (channel.role.equalsIgnoreCase (role))
                    return channel.index;

            return -1;
        };

        for (auto& source : project.getLinkGroups())
        {
            LinkedTrackGroup group;
            group.id = source.id;
            group.kind = source.kind;
            group.roles = source.roles;

            for (auto& role : source.roles)
            {
                const auto trackIndex = findTrackIndexByChannel (channelIndexForRole (role));

                if (trackIndex >= 0)
                    group.trackIndices.add (trackIndex);
            }

            if (group.trackIndices.size() != group.roles.size())
                continue;

            group.leadTrackIndex = group.trackIndices[0];
            linkGroups.push_back (group);
        }
    }

    bool Session::setLinkGroupGainDb (int groupIndex, float db)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (! juce::isPositiveAndBelow (groupIndex, (int) linkGroups.size()))
            return false;

        const auto clamped = juce::jlimit (-100.0f, 12.0f, db);
        bool applied = false;

        for (auto trackIndex : linkGroups[(size_t) groupIndex].trackIndices)
            applied = setTrackGainDb (trackIndex, clamped) || applied;

        return applied;
    }

    float Session::getLinkGroupGainDb (int groupIndex) const
    {
        if (! juce::isPositiveAndBelow (groupIndex, (int) linkGroups.size()))
            return 0.0f;

        const auto lead = linkGroups[(size_t) groupIndex].leadTrackIndex;
        return lead >= 0 ? getTrackGainDb (lead) : 0.0f;
    }

    bool Session::setLinkGroupPan (int groupIndex, float pan)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (! juce::isPositiveAndBelow (groupIndex, (int) linkGroups.size()))
            return false;

        const auto& group = linkGroups[(size_t) groupIndex];

        if (group.trackIndices.isEmpty())
            return false;

        const auto shifted = juce::jlimit (-1.0f, 1.0f, pan);
        bool applied = false;

        for (int i = 0; i < group.trackIndices.size(); ++i)
        {
            // 0 = import default (first member hard left, last hard right);
            // panning the pair shifts both members together.
            const auto base = group.trackIndices.size() == 1
                                  ? 0.0f
                                  : (i == 0 ? -1.0f : 1.0f);
            applied = setTrackPan (group.trackIndices[i], juce::jlimit (-1.0f, 1.0f, base + shifted))
                      || applied;
        }

        return applied;
    }

    float Session::getLinkGroupPan (int groupIndex) const
    {
        if (! juce::isPositiveAndBelow (groupIndex, (int) linkGroups.size()))
            return 0.0f;

        const auto& group = linkGroups[(size_t) groupIndex];

        if (group.leadTrackIndex < 0)
            return 0.0f;

        // Inverse of the default mapping: the lead (left) sits at -1 + pan.
        return juce::jlimit (-1.0f, 1.0f, getTrackPan (group.leadTrackIndex) + 1.0f);
    }

    std::vector<Session::MarkerInfo> Session::getMarkers() const
    {
        std::vector<MarkerInfo> result;

        if (edit == nullptr)
            return result;

        // A tick of the session rate's worth of samples marks a point marker; the
        // kind is authoritative for imported regions (see idStudioRegion), the
        // length is only the fallback for markers created before this property.
        const auto sampleRate = getMarkerSampleRate();

        for (auto* marker : edit->getMarkerManager().getMarkers())
        {
            if (marker == nullptr)
                continue;

            MarkerInfo info;
            info.markerId = marker->getMarkerID();
            info.name = marker->getName();
            info.startSeconds = marker->getPosition().getStart().inSeconds();
            info.endSeconds = info.startSeconds + marker->getPosition().getLength().inSeconds();
            info.isRegion = marker->state.hasProperty (idStudioRegion)
                            || marker->getPosition().getLength().inSeconds() > 1.5 / sampleRate;
            result.push_back (info);
        }

        std::sort (result.begin(), result.end(),
                   [] (const MarkerInfo& a, const MarkerInfo& b) { return a.startSeconds < b.startSeconds; });

        return result;
    }

    //==============================================================================
    // Marker & region authoring (Epic 9 markup). Message-thread only; one undo
    // transaction + one save() per call, so P2–P5 undo exactly like a clip edit.
    double Session::getMarkerSampleRate() const
    {
        if (studioProject != nullptr)
            return (double) studioProject->getSampleRate();

        // The project default (FR-A-2). getMarkers() classifies a point with the same
        // rate (either the imported one or this constant), so "one sample long" means
        // the same thing on both sides — and it does not drift with the live device.
        return 48000.0;
    }

    te::MarkerClip* Session::findMarkerClip (int markerId) const
    {
        if (edit == nullptr)
            return nullptr;

        return edit->getMarkerManager().getMarkerByID (markerId);
    }

    void Session::afterMarkerEdit()
    {
        if (edit == nullptr)
            return;

        // The ruler/timeline rebuild their marker cache off the marker revision
        // (MainComponent::refreshMarkerCache); the session identity deliberately does
        // NOT move here — an edit is not a new session, and the UI resets its warning
        // bookkeeping on a new serial. `save()` persists the marker into the
        // .tracktionedit (FR-CM-4); the change message lets every listener refresh.
        ++markerRevision;
        save();

        // C3: the audit copy must show the CURRENT set — `studio/notes.json` takes
        // `markers` from the Edit, so an authoring action refreshes it here (concert
        // and recording sessions only; an ordinary session has no cm sidecar).
        writeMarkerAuditCopy();

        // P1-1: keep the scene audit files in step with the marker set (a removed
        // region's scene file is pruned; an undo restores it with the map entry).
        syncMixSceneAuditFiles();

        notifyChanged();
    }

    bool Session::addMarker (double atSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        // T9: a non-finite time (NaN/Inf) would poison the clip's ValueTree and the
        // saved file, so it is refused here - before any transaction, save or
        // revision bump (nothing changes at all).
        if (! std::isfinite (atSeconds))
        {
            lastError = "The marker position is not a finite number.";
            return false;
        }

        if (edit->getMarkerTrack() == nullptr)
        {
            lastError = "This session has no marker track.";
            return false;
        }

        const auto position = te::TimePosition::fromSeconds (juce::jmax (0.0, atSeconds));
        // Exactly one sample: a zero length would make the engine substitute a bar
        // (MarkerManager::createMarker), i.e. silently create a region instead.
        const auto length = te::TimeDuration::fromSamples (1, getMarkerSampleRate());

        edit->getUndoManager().beginNewTransaction ("Add marker");

        // The marker ID is taken explicitly so the default name can use it; it is the
        // same free ID the engine's own initialise would have picked.
        const auto markerId = edit->getMarkerManager().getNextUniqueID();

        auto marker = edit->getMarkerManager().createMarker (markerId, position, length,
                                                             te::Clip::syncAbsolute, nullptr);

        if (marker == nullptr)
        {
            lastError = "Could not create the marker.";
            return false;
        }

        // The engine's own default is "Marker <id>"; naming it here keeps the label
        // ours and puts the name in the SAME transaction as the creation.
        marker->setName ("Marker " + juce::String (markerId));

        // No `clearLastError()` here: `afterMarkerEdit()` saves, and a failed write
        // must stay visible (a successful save clears it itself).
        afterMarkerEdit();
        return true;
    }

    bool Session::addRegion (double startSeconds, double endSeconds)
    {
        if (rejectAbMeasurementMutation ("add a region"))
            return false;

        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        // T9: see addMarker - both bounds are checked BEFORE the clamp/swap, where a
        // NaN would make `end < start` and `jmax` behave unpredictably.
        if (! std::isfinite (startSeconds) || ! std::isfinite (endSeconds))
        {
            lastError = "The region bounds are not finite numbers.";
            return false;
        }

        if (edit->getMarkerTrack() == nullptr)
        {
            lastError = "This session has no marker track.";
            return false;
        }

        // The selection is order-independent (FR-EXP-2 semantics) and cannot start
        // before zero.
        auto start = juce::jmax (0.0, startSeconds);
        auto end = juce::jmax (0.0, endSeconds);

        if (end < start)
            std::swap (start, end);

        const auto sampleRate = getMarkerSampleRate();
        // ONE gate, shared with the panel (`markers::isUsableRegionSpan`): the span
        // rounds to a whole number of samples and must be at least one. A sub-sample
        // selection is degenerate — it would round to a zero-length clip.
        //
        // F1 (review C2): the ARGUMENTS are finite here, but their PRODUCT need not
        // be — two huge (yet finite) bounds make `span * sampleRate` overflow to
        // +inf, and `std::llround (inf)` is undefined behaviour. So the frame count
        // is checked BEFORE the rounding: non-finite, or beyond int64, is refused
        // with nothing changed (no transaction, no save, no revision bump).
        const auto spanFrames = std::abs (end - start) * sampleRate;

        if (! std::isfinite (spanFrames)
            || spanFrames >= (double) std::numeric_limits<juce::int64>::max())
        {
            lastError = "The region is too long.";
            return false;
        }

        const auto frames = (juce::int64) std::llround (spanFrames);

        if (frames < 1)
        {
            // P3: a degenerate selection creates nothing — and does not open a
            // transaction, so the undo stack stays untouched.
            lastError = "Select a range first: a region needs at least one sample.";
            return false;
        }

        const auto position = te::TimePosition::fromSeconds (start);
        const auto length = te::TimeDuration::fromSamples (juce::int64 (frames), sampleRate);

        edit->getUndoManager().beginNewTransaction ("Add region");

        const auto markerId = edit->getMarkerManager().getNextUniqueID();

        auto marker = edit->getMarkerManager().createMarker (markerId, position, length,
                                                             te::Clip::syncAbsolute, nullptr);

        if (marker == nullptr)
        {
            lastError = "Could not create the region.";
            return false;
        }

        marker->setName ("Region " + juce::String (markerId));
        // The property is what makes an authored region indistinguishable from an
        // imported cm one (idStudioRegion, FR-CM-2/F); undoable like the rest.
        marker->state.setProperty (idStudioRegion, true, &edit->getUndoManager());

        // No `clearLastError()` here: `afterMarkerEdit()` saves, and a failed write
        // must stay visible (a successful save clears it itself).
        afterMarkerEdit();
        return true;
    }

    bool Session::setMarkerName (int markerId, const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        auto* marker = findMarkerClip (markerId);

        if (marker == nullptr)
        {
            lastError = "No such marker.";
            return false;
        }

        const auto trimmed = name.trim();

        if (trimmed.isEmpty())
        {
            // Refused with nothing changed: no transaction, no save.
            lastError = "A marker name cannot be empty.";
            return false;
        }

        if (marker->getName() == trimmed)
        {
            clearLastError(); // already so: no transaction, no save
            return true;
        }

        edit->getUndoManager().beginNewTransaction ("Rename marker");
        marker->setName (trimmed);

        // No `clearLastError()` here: `afterMarkerEdit()` saves, and a failed write
        // must stay visible (a successful save clears it itself).
        afterMarkerEdit();
        return true;
    }

    bool Session::setMarkerTime (int markerId, double startSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        auto* marker = findMarkerClip (markerId);

        if (marker == nullptr)
        {
            lastError = "No such marker.";
            return false;
        }

        // T9: a non-finite target is refused like in addMarker (no transaction, no save).
        if (! std::isfinite (startSeconds))
        {
            lastError = "The marker position is not a finite number.";
            return false;
        }

        const auto target = juce::jmax (0.0, startSeconds);

        if (std::abs (target - marker->getPosition().getStart().inSeconds()) < 1.0e-9)
        {
            clearLastError(); // no move, no transaction
            return true;
        }

        edit->getUndoManager().beginNewTransaction ("Move marker");
        // P4: a region moves AS A WHOLE — keepLength=true shifts both edges, so the
        // start follows and the length never changes; a point keeps its one sample.
        // preserveSync=true matches how the import places markers (positions are
        // absolute, not bar/beat relative).
        marker->setStart (te::TimePosition::fromSeconds (target), true, true);

        // No `clearLastError()` here: `afterMarkerEdit()` saves, and a failed write
        // must stay visible (a successful save clears it itself).
        afterMarkerEdit();
        return true;
    }

    bool Session::removeMarker (int markerId)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        auto* marker = findMarkerClip (markerId);

        if (marker == nullptr)
        {
            lastError = "No such marker.";
            return false;
        }

        edit->getUndoManager().beginNewTransaction ("Delete marker");
        // Undo-aware: `removeFromParent()` removes the marker's ValueTree through the
        // Edit's UndoManager, which is exactly why this is one step. The `marker`
        // pointer is dead after this call — never touch it again.
        marker->removeFromParent();

        // P1-1: prune the removed marker's mix scene in the SAME transaction so a
        // deleted region never leaves an orphan scene (and a future marker reusing
        // the id can never inherit it); the audit file is removed by the sync below.
        {
            auto scenes = readMixScenesMap();

            if (scenes.erase (markerId) > 0)
                storeMixScenesMap (scenes, "Delete marker", /*beginTransaction*/ false);
        }

        // No `clearLastError()` here: `afterMarkerEdit()` saves, and a failed write
        // must stay visible (a successful save clears it itself).
        afterMarkerEdit();
        return true;
    }

    //==============================================================================
    // Ruler drag (owner decision 2026-12-14): ONE transaction for the whole drag,
    // live geometry without a write, one save + one audit refresh at the end.
    void Session::cancelMarkerDrag() noexcept
    {
        markerDrag = MarkerDrag {};
    }

    bool Session::beginMarkerDrag (int markerId, bool fromEnd)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        if (markerDrag.active)
        {
            // One drag at a time: a second transaction would make the undo step
            // ambiguous (and the first drag's original geometry would be lost).
            lastError = "A marker drag is already in progress.";
            return false;
        }

        auto* marker = findMarkerClip (markerId);

        if (marker == nullptr)
        {
            lastError = "No such marker.";
            return false;
        }

        MarkerDrag drag;
        drag.active = true;
        drag.markerId = markerId;
        drag.fromEnd = fromEnd;
        // Same classification `getMarkers()` uses, so the drag agrees with what the
        // panel and the ruler call a region.
        drag.isRegion = marker->state.hasProperty (idStudioRegion)
                        || marker->getPosition().getLength().inSeconds()
                               > 1.5 / getMarkerSampleRate();
        drag.originalStart = marker->getPosition().getStart().inSeconds();
        drag.originalEnd = drag.originalStart
                           + marker->getPosition().getLength().inSeconds();

        // JUCE creates the transaction object on the FIRST recorded change, so a
        // click that never calls `updateMarkerDrag` leaves no undo step behind. A
        // gesture on a region's END edge is a resize by definition; the other cases
        // are renamed by the first update (a region's start edge resizes, its body
        // moves).
        edit->getUndoManager().beginNewTransaction (drag.isRegion && fromEnd ? "Resize region"
                                                                            : "Move marker");

        markerDrag = drag;
        clearLastError();
        return true;
    }

    bool Session::updateMarkerDrag (double startSeconds, double endSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        if (! markerDrag.active)
        {
            lastError = "No marker drag is in progress.";
            return false;
        }

        auto* marker = findMarkerClip (markerDrag.markerId);

        if (marker == nullptr)
        {
            // The marker died under the drag (undo/close in another window): forget
            // the gesture instead of writing to a stale ID.
            cancelMarkerDrag();
            lastError = "No such marker.";
            return false;
        }

        if (! std::isfinite (startSeconds) || ! std::isfinite (endSeconds))
        {
            lastError = "The marker position is not a finite number.";
            return false;
        }

        const auto sampleRate = getMarkerSampleRate();
        const auto oneSample = 1.0 / sampleRate;

        enum class Mode { move, resizeStart, resizeEnd };

        auto mode = Mode::move;

        if (markerDrag.isRegion)
        {
            if (markerDrag.fromEnd)
            {
                mode = Mode::resizeEnd;
            }
            else if (std::abs (endSeconds - markerDrag.originalEnd) <= 0.5 * oneSample)
            {
                // The caller kept the original end, so this is the START edge: the
                // end stays put (a resize, not a move of the whole region).
                mode = Mode::resizeStart;
            }
        }

        const auto originalLength = markerDrag.originalEnd - markerDrag.originalStart;

        auto newStart = markerDrag.originalStart;
        auto newEnd = markerDrag.originalEnd;

        switch (mode)
        {
            case Mode::move:
                // A point and a region body both keep their length; only the start
                // of a point is used (`endSeconds` is ignored for it by contract).
                newStart = juce::jmax (0.0, startSeconds);
                newEnd = newStart + originalLength;
                break;

            case Mode::resizeStart:
                newStart = juce::jlimit (0.0, markerDrag.originalEnd - oneSample,
                                         startSeconds);
                break;

            case Mode::resizeEnd:
                // At least one sample of span, and the start never moves.
                newEnd = juce::jmax (markerDrag.originalStart + oneSample, endSeconds);
                break;
        }

        const auto nowStart = marker->getPosition().getStart().inSeconds();
        const auto nowEnd = nowStart + marker->getPosition().getLength().inSeconds();

        if (std::abs (newStart - nowStart) < 1.0e-9 && std::abs (newEnd - nowEnd) < 1.0e-9)
            return true;   // nothing moved: no action, no repaint

        // The first real change names the drag's ONE step (a region's start edge is
        // a resize even though `begin` could not know it).
        edit->getUndoManager().setCurrentTransactionName (mode == Mode::move ? "Move marker"
                                                                             : "Resize region");

        if (mode == Mode::resizeEnd)
        {
            // preserveSync=true leaves the offset alone; only the end moves.
            marker->setEnd (te::TimePosition::fromSeconds (newEnd), true);
        }
        else
        {
            // preserveSync=true matches how the import places markers (absolute);
            // keepLength moves a region AS A WHOLE, and trims the start edge when the
            // gesture is a resize (the end then stays exactly where it was).
            marker->setStart (te::TimePosition::fromSeconds (newStart), true,
                              mode == Mode::move);
        }

        markerDrag.changed = true;

        // Live repaint only, and NOT through a change message: every listener rebuilds
        // wholesale (the mixer re-creates all its strips, the markup panel re-reads its
        // rows), which is far too heavy for a mouse-move rate. The ruler repaints off
        // `getMarkerRevision()` — `MainComponent::paint` calls `refreshMarkerCache()`,
        // which is keyed on it, and the frame timer repaints the ruler and the lanes
        // anyway. The disk stays untouched until `endMarkerDrag` (one save, one audit
        // entry, ONE change message).
        ++markerRevision;
        return true;
    }

    bool Session::endMarkerDrag (bool commit)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (! markerDrag.active)
        {
            lastError = "No marker drag is in progress.";
            return false;
        }

        const auto drag = markerDrag;
        cancelMarkerDrag();   // never leaves a drag open, whatever happens below

        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        if (! drag.changed)
        {
            // A click without movement: no transaction was created (nothing to undo)
            // and nothing was written.
            clearLastError();
            return true;
        }

        if (! commit)
        {
            // Esc: roll exactly the drag's one transaction back. The undo manager is
            // used directly (not `Session::undo()`), so a cancel writes neither the
            // edit nor the audit copy — the disk still holds the pre-drag state.
            if (! edit->getUndoManager().undo())
            {
                lastError = "Could not cancel the marker drag.";
                return false;
            }

            ++markerRevision;
            notifyChanged();
            clearLastError();
            return true;
        }

        // One drag = one write and one audit refresh (the updates wrote nothing).
        ++markerRevision;
        save();
        writeMarkerAuditCopy();

        // Seal the step: the UndoManager keeps appending to the current set until a
        // new transaction starts, so a later edit that does not open one itself could
        // otherwise become part of this drag and be undone with it.
        edit->getUndoManager().beginNewTransaction();

        notifyChanged();
        return true;
    }

    juce::Array<juce::var> Session::markerAuditVar() const
    {
        juce::Array<juce::var> result;
        const auto sampleRate = getMarkerSampleRate();

        for (auto& marker : getMarkers())
        {
            const auto startFrame = (juce::int64) std::llround (marker.startSeconds * sampleRate);

            juce::DynamicObject::Ptr object (new juce::DynamicObject());
            object->setProperty ("id", marker.markerId);
            object->setProperty ("kind", marker.isRegion ? "region" : "point");
            object->setProperty ("label", marker.name);
            object->setProperty ("startFrame", startFrame);
            // A point's length is exactly one sample (Session::addMarker), so its end
            // is one frame past the start; a region carries its real end.
            object->setProperty ("endFrame", marker.isRegion
                                                 ? (juce::int64) std::llround (marker.endSeconds * sampleRate)
                                                 : startFrame + 1);
            object->setProperty ("startSeconds", marker.startSeconds);
            object->setProperty ("endSeconds", marker.isRegion ? marker.endSeconds
                                                               : marker.startSeconds);
            object->setProperty ("source", "editor");
            result.add (juce::var (object.get()));
        }

        return result;
    }

    void Session::writeMarkerAuditCopy()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        // M5: `undo`/`redo` move the marker revision for ANY edit, including a clip
        // edit that leaves the marker set identical — and this write is a synchronous
        // ~11 KB file rewrite on the message thread (on SMB, a visible stall). The
        // signature says whether the SET changed, so an unrelated undo is a no-op.
        const auto signature = markerAuditSignature();

        if (signature == lastMarkerAuditSignature)
            return;

        // An IMPORTED concert/recording session: the full notes writer owns the file
        // and now takes `markers` from the Edit, so the copy follows authoring.
        if (studioProject != nullptr)
        {
            writeStudioNotes();
            return;
        }

        // A LIVE concert recording (`studioProject` is null on that path): its own
        // writer merges the marker block into `<root>/studio/notes.json`. An ordinary
        // session has no cm sidecar (its take-sidecar shape is another writer's) and
        // this call is a no-op there.
        writeConcertRecordingNotes();
    }

    //==============================================================================
    // Per-session mastering targets (P4-4)
    WavExportMastering Session::getMasteringSettings() const
    {
        if (edit == nullptr)
            return defaultMastering();

        const auto value = edit->state.getProperty (idMasteringTargets);
        juce::String text;

        if (value.isString())
            text = value.toString();
        else if (value.getDynamicObject() != nullptr)
            text = juce::JSON::toString (value, false);

        return masteringtargets::fromJson (text);
    }

    bool Session::setMasteringSettings (const WavExportMastering& settingsIn,
                                        juce::String& error)
    {
        if (rejectAbMeasurementMutation ("change mastering targets", &error))
            return false;

        error.clear();

        auto settings = masteringtargets::toWavExportMastering (settingsIn);

        if (! masteringtargets::validate (settings, error))
        {
            lastError = error;
            return false;
        }

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        // Stored targets are canonicalised to the dialog/JSON precision (0.1 dB),
        // so the dialog display, the equality check (no-op) and the property
        // always agree. CLI overrides never go through this step (the report
        // records the exact override value that was rendered).
        settings = masteringtargets::canonicalize (settings);

        if (masteringtargets::sameSettings (getMasteringSettings(), settings))
        {
            clearLastError();
            return true;   // no change: no transaction, no save
        }

        const bool wasDirty = edit->hasChangedSinceSaved();
        const auto previous = edit->state.getProperty (idMasteringTargets);
        const auto priorError = lastError;

        beginUndoTransaction ("Mastering settings");
        edit->state.setProperty (idMasteringTargets,
                                 masteringtargets::toJson (settings),
                                 &edit->getUndoManager());

        // Quiet save (no modal) that also lifts monitoring bypass / bus-listen
        // first (same contract as `save()`): transient monitoring state must
        // never leak into the .tracktionedit. Success requires the Edit to be
        // clean afterwards (a failed temp-file rename leaves it dirty).
        const bool saved = saveInternalQuietLiftingTransients();

        if (! saved)
        {
            // Roll back ONLY this transaction: removes the failed step from the
            // undo history and never leaves it on the redo stack (a redo must not
            // be able to apply targets that were never written).
            const bool rolledBack = edit->getUndoManager().undoCurrentTransactionOnly();

            if (! rolledBack)
                edit->state.setProperty (idMasteringTargets, previous, nullptr);

            if (! wasDirty)
                edit->resetChangedStatus();

            // Use the engine's fresh reason when it produced one for THIS attempt;
            // otherwise a fixed static text (never a stale/empty message).
            error = (lastError.isNotEmpty() && lastError != priorError)
                        ? lastError
                        : juce::String ("Could not save the session.");
            lastError = error;
            return false;
        }

        notifyChanged();
        return true;
    }

    //==============================================================================
    // Per-region mix scenes
    std::map<int, juce::String> Session::readMixScenesMap() const
    {
        std::map<int, juce::String> scenes;

        if (edit == nullptr)
            return scenes;

        const auto text = edit->state.getProperty (idMixScenes).toString();

        if (text.trim().isEmpty())
            return scenes;

        const auto parsed = juce::JSON::parse (text);

        if (const auto* array = parsed.getArray())
        {
            for (int i = 0; i < array->size(); ++i)
            {
                auto* object = array->getReference (i).getDynamicObject();

                if (object == nullptr)
                    continue;

                const auto id = object->getProperty ("markerId").toString().getIntValue();

                if (id <= 0)
                    continue;

                const auto recipe = object->getProperty ("recipe").toString();

                if (recipe.trim().isEmpty())
                    continue;

                scenes[id] = recipe;
            }
        }

        return scenes;
    }

    void Session::storeMixScenesMap (const std::map<int, juce::String>& scenes,
                                     const juce::String& transactionName,
                                     bool beginTransaction)
    {
        if (edit == nullptr)
            return;

        juce::Array<juce::var> array;

        for (auto& [markerId, recipe] : scenes)
        {
            juce::DynamicObject::Ptr object (new juce::DynamicObject());
            object->setProperty ("markerId", markerId);
            object->setProperty ("recipe", recipe);
            array.add (juce::var (object.get()));
        }

        const auto text = juce::JSON::toString (juce::var (array), false);

        if (beginTransaction)
            beginUndoTransaction (transactionName);

        edit->state.setProperty (idMixScenes, text, &edit->getUndoManager());
    }

    juce::File Session::mixScenesDirectory() const
    {
        if (edit == nullptr)
            return {};

        if (studioProject != nullptr)
            return studioProject->getStudioDirectory().getChildFile ("mix").getChildFile ("regions");

        if (editFile == juce::File())
            return {};

        const auto parent = editFile.getParentDirectory();
        const auto studio = parent.getFileName().equalsIgnoreCase ("studio")
                                ? parent
                                : parent.getChildFile ("studio");

        return studio.getChildFile ("mix").getChildFile ("regions");
    }

    bool Session::writeMixSceneAuditFile (int markerId, const juce::String& recipeJson,
                                          juce::String& error) const
    {
        error.clear();

        const auto dir = mixScenesDirectory();

        if (dir == juce::File())
        {
            error = "No studio directory for the mix scene audit copy.";
            return false;
        }

        if (! dir.isDirectory() && ! dir.createDirectory())
        {
            error = "Could not create " + dir.getFullPathName();
            return false;
        }

        const auto target = dir.getChildFile (juce::String (markerId) + ".json");
        const auto temp = target.getSiblingFile (target.getFileName() + ".tmp."
                                                 + juce::Uuid().toString());

        if (! temp.replaceWithText (recipeJson))
        {
            temp.deleteFile();
            error = "Could not write " + temp.getFullPathName();
            return false;
        }

        if (! temp.moveFileTo (target))
        {
            target.deleteFile();

            if (! temp.moveFileTo (target))
            {
                temp.deleteFile();
                error = "Could not replace " + target.getFullPathName();
                return false;
            }
        }

        return true;
    }

    bool Session::removeMixSceneAuditFile (int markerId, juce::String& error) const
    {
        error.clear();

        const auto dir = mixScenesDirectory();

        if (dir == juce::File())
            return true;

        const auto file = dir.getChildFile (juce::String (markerId) + ".json");

        if (file.existsAsFile() && ! file.deleteFile())
        {
            error = "Could not delete " + file.getFullPathName();
            return false;
        }

        return true;
    }

    void Session::syncMixSceneAuditFiles() const
    {
        if (edit == nullptr)
            return;

        const auto scenes = readMixScenesMap();
        const auto dir = mixScenesDirectory();

        if (dir == juce::File())
            return;

        std::set<int> present;
        juce::String ignoredError;

        for (auto& [markerId, recipe] : scenes)
        {
            present.insert (markerId);

            const auto file = dir.getChildFile (juce::String (markerId) + ".json");

            if (! file.existsAsFile() || file.loadFileAsString() != recipe)
                writeMixSceneAuditFile (markerId, recipe, ignoredError);
        }

        if (dir.isDirectory())
        {
            juce::Array<juce::File> files;
            dir.findChildFiles (files, juce::File::findFiles, false, "*.json");

            for (auto& file : files)
            {
                const auto base = file.getFileNameWithoutExtension();

                if (! base.containsOnly ("0123456789"))
                    continue;

                if (present.count (base.getIntValue()) == 0)
                    file.deleteFile();
            }
        }
    }

    bool Session::isRegionMarker (int markerId) const
    {
        for (auto& marker : getMarkers())
            if (marker.markerId == markerId && marker.isRegion)
                return true;

        return false;
    }

    std::vector<Session::MixSceneInfo> Session::getMixScenes() const
    {
        const auto scenes = readMixScenesMap();
        std::vector<MixSceneInfo> result;

        for (auto& marker : getMarkers())
            if (marker.isRegion)
                result.push_back ({ marker.markerId, marker.name,
                                    scenes.count (marker.markerId) > 0 });

        return result;
    }

    bool Session::setMixScene (int markerId, const juce::String& recipeJson, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (! isRegionMarker (markerId))
        {
            error = lastError = "No such region.";
            return false;
        }

        mixrecipe::Recipe parsed;
        juce::String parseError;

        if (! mixrecipe::parseScene (recipeJson, getNumAudioTracks(), parsed, parseError))
        {
            error = lastError = parseError;
            return false;
        }

        auto scenes = readMixScenesMap();
        const auto existing = scenes.find (markerId);

        if (existing != scenes.end() && existing->second == recipeJson)
        {
            juce::String auditError;

            if (! writeMixSceneAuditFile (markerId, recipeJson, auditError))
            {
                error = lastError = auditError;
                return false;
            }

            clearLastError();
            return true;
        }

        scenes[markerId] = recipeJson;
        storeMixScenesMap (scenes, "Set region mix scene");
        ++markerRevision;

        const bool saved = save();
        juce::String auditError;
        const bool auditWritten = writeMixSceneAuditFile (markerId, recipeJson, auditError);
        notifyChanged();

        if (! saved)
        {
            error = lastError;
            return false;
        }

        if (! auditWritten)
        {
            error = lastError = auditError;
            return false;
        }

        clearLastError();
        return true;
    }

    bool Session::clearMixScene (int markerId, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (! isRegionMarker (markerId))
        {
            error = lastError = "No such region.";
            return false;
        }

        auto scenes = readMixScenesMap();
        auto existing = scenes.find (markerId);

        if (existing == scenes.end())
        {
            juce::String auditError;

            if (! removeMixSceneAuditFile (markerId, auditError))
            {
                error = lastError = auditError;
                return false;
            }

            clearLastError();
            return true;
        }

        scenes.erase (existing);
        storeMixScenesMap (scenes, "Clear region mix scene");
        ++markerRevision;

        const bool saved = save();
        juce::String auditError;
        const bool auditRemoved = removeMixSceneAuditFile (markerId, auditError);
        notifyChanged();

        if (! saved)
        {
            error = lastError;
            return false;
        }

        if (! auditRemoved)
        {
            error = lastError = auditError;
            return false;
        }

        clearLastError();
        return true;
    }

    bool Session::setMixScenes (const std::map<int, juce::String>& scenes, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        // Validate EVERY entry BEFORE mutating anything.
        for (auto& [markerId, recipeJson] : scenes)
        {
            if (! isRegionMarker (markerId))
            {
                error = lastError = "No such region.";
                return false;
            }

            if (recipeJson.isNotEmpty())
            {
                mixrecipe::Recipe parsed;
                juce::String parseError;

                if (! mixrecipe::parseScene (recipeJson, getNumAudioTracks(), parsed,
                                             parseError))
                {
                    error = lastError = parseError;
                    return false;
                }
            }
        }

        auto all = readMixScenesMap();
        bool changed = false;

        for (auto& [markerId, recipeJson] : scenes)
        {
            if (recipeJson.isEmpty())
            {
                if (all.erase (markerId) > 0)
                    changed = true;
                continue;
            }

            const auto existing = all.find (markerId);

            if (existing == all.end() || existing->second != recipeJson)
            {
                all[markerId] = recipeJson;
                changed = true;
            }
        }

        if (! changed)
        {
            syncMixSceneAuditFiles();
            clearLastError();
            return true;
        }

        storeMixScenesMap (all, "Set region mix scenes");
        ++markerRevision;
        const bool saved = save();
        syncMixSceneAuditFiles();
        notifyChanged();

        if (! saved)
        {
            error = lastError;
            return false;
        }

        clearLastError();
        return true;
    }

    bool Session::applyPluginSettingsToScenes (int sourceMarkerId,
                                               const std::vector<int>& targetMarkerIds,
                                               const plugintransfer::PluginSelector& selector,
                                               juce::String& error,
                                               juce::StringArray* warnings,
                                               plugintransfer::TransferReport* reportOut)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        plugintransfer::TransferReport aggregate;

        auto addWarning = [&] (const juce::String& text)
        {
            aggregate.warnings.add (text);

            if (warnings != nullptr)
                warnings->add (text);
        };

        auto publishReport = [&] ()
        {
            if (reportOut != nullptr)
                *reportOut = aggregate;
        };

        juce::String sourceJson;

        if (sourceMarkerId <= 0)
        {
            CaptureOptions captureOptions;
            captureOptions.fullChains = true;
            juce::String captureError;

            juce::StringArray captureWarnings;

            if (! captureMixStateAsRecipeJson (sourceJson, captureError, &captureWarnings,
                                               captureOptions))
            {
                error = lastError = captureError.isNotEmpty()
                                        ? captureError
                                        : juce::String ("Could not capture the current mix.");
                return false;
            }

            for (auto& warning : captureWarnings)
                addWarning (warning);
        }
        else
        {
            if (! isRegionMarker (sourceMarkerId))
            {
                error = lastError = "No such region.";
                return false;
            }

            sourceJson = getMixSceneRecipeJson (sourceMarkerId);

            if (sourceJson.isEmpty())
            {
                error = lastError = "No mix scene for the source region.";
                return false;
            }
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (sourceJson, getNumAudioTracks(), sourceRecipe,
                                     parseError))
        {
            error = lastError = parseError;
            return false;
        }

        juce::String extractError;
        const auto settings = plugintransfer::extractPluginSettings (sourceRecipe, selector,
                                                                     &extractError);

        if (! settings.has_value())
        {
            error = lastError = extractError.isNotEmpty()
                                    ? extractError
                                    : juce::String ("The selected plugin is not in the source scene.");
            return false;
        }

        std::map<int, juce::String> changedScenes;

        for (int targetId : targetMarkerIds)
        {
            if (! isRegionMarker (targetId))
            {
                ++aggregate.skipped;
                addWarning ("skipped: unknown region " + juce::String (targetId));
                continue;
            }

            const auto targetJson = getMixSceneRecipeJson (targetId);

            if (targetJson.isEmpty())
            {
                ++aggregate.skipped;
                addWarning ("skipped: region " + juce::String (targetId)
                            + " has no scene");
                continue;
            }

            mixrecipe::Recipe targetRecipe;

            if (! mixrecipe::parseScene (targetJson, getNumAudioTracks(), targetRecipe,
                                         parseError))
            {
                ++aggregate.skipped;
                addWarning ("skipped: region " + juce::String (targetId)
                            + " has an invalid scene: " + parseError);
                continue;
            }

            const auto report = plugintransfer::applyPluginSettings (targetRecipe, *settings,
                                                                     selector.scope);

            aggregate.skipped += report.skipped;
            aggregate.incompatible += report.incompatible;

            for (auto& warning : report.warnings)
                addWarning (warning);

            if (! report.changed)
                continue;

            if (! plugintransfer::validateRecipe (targetRecipe, getNumAudioTracks(),
                                                  parseError))
            {
                error = lastError = "region " + juce::String (targetId) + ": "
                                    + parseError;
                return false;
            }

            aggregate.changed = true;
            aggregate.applied += report.applied;
            changedScenes[targetId] = mixrecipe::toJson (targetRecipe);
        }

        if (changedScenes.empty())
        {
            publishReport();
            clearLastError();
            return true;
        }

        if (! setMixScenes (changedScenes, error))
            return false;

        publishReport();
        clearLastError();
        return true;
    }

    bool Session::applyChainToScenes (int sourceMarkerId,
                                      const std::vector<int>& targetMarkerIds,
                                      const plugintransfer::ScopeAddress& scope,
                                      juce::String& error, juce::StringArray* warnings,
                                      plugintransfer::TransferReport* reportOut)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        plugintransfer::TransferReport aggregate;

        auto addWarning = [&] (const juce::String& text)
        {
            aggregate.warnings.add (text);

            if (warnings != nullptr)
                warnings->add (text);
        };

        auto publishReport = [&] ()
        {
            if (reportOut != nullptr)
                *reportOut = aggregate;
        };

        juce::String sourceJson;

        if (sourceMarkerId <= 0)
        {
            CaptureOptions captureOptions;
            captureOptions.fullChains = true;
            juce::String captureError;

            juce::StringArray captureWarnings;

            if (! captureMixStateAsRecipeJson (sourceJson, captureError, &captureWarnings,
                                               captureOptions))
            {
                error = lastError = captureError.isNotEmpty()
                                        ? captureError
                                        : juce::String ("Could not capture the current mix.");
                return false;
            }

            for (auto& warning : captureWarnings)
                addWarning (warning);
        }
        else
        {
            if (! isRegionMarker (sourceMarkerId))
            {
                error = lastError = "No such region.";
                return false;
            }

            sourceJson = getMixSceneRecipeJson (sourceMarkerId);

            if (sourceJson.isEmpty())
            {
                error = lastError = "No mix scene for the source region.";
                return false;
            }
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (sourceJson, getNumAudioTracks(), sourceRecipe,
                                     parseError))
        {
            error = lastError = parseError;
            return false;
        }

        juce::String chainError;
        const auto chain = plugintransfer::extractChain (sourceRecipe, scope, &chainError);

        if (! chain.has_value())
        {
            error = lastError = chainError.isNotEmpty()
                                    ? chainError
                                    : juce::String ("Could not extract the source chain.");
            return false;
        }

        std::map<int, juce::String> changedScenes;

        for (int targetId : targetMarkerIds)
        {
            if (! isRegionMarker (targetId))
            {
                ++aggregate.skipped;
                addWarning ("skipped: unknown region " + juce::String (targetId));
                continue;
            }

            const auto targetJson = getMixSceneRecipeJson (targetId);

            if (targetJson.isEmpty())
            {
                ++aggregate.skipped;
                addWarning ("skipped: region " + juce::String (targetId)
                            + " has no scene");
                continue;
            }

            mixrecipe::Recipe targetRecipe;

            if (! mixrecipe::parseScene (targetJson, getNumAudioTracks(), targetRecipe,
                                         parseError))
            {
                ++aggregate.skipped;
                addWarning ("skipped: region " + juce::String (targetId)
                            + " has an invalid scene: " + parseError);
                continue;
            }

            juce::String applyError;
            const auto report = plugintransfer::applyChain (
                targetRecipe, scope, *chain, sourceRecipe.pluginsExact,
                /*exactChains*/ true, getNumAudioTracks(), &applyError);

            aggregate.skipped += report.skipped;
            aggregate.incompatible += report.incompatible;

            for (auto& warning : report.warnings)
                addWarning (warning);

            if (applyError.isNotEmpty())
            {
                error = lastError = "region " + juce::String (targetId) + ": "
                                    + applyError;
                return false;
            }

            if (! report.changed)
                continue;

            if (! plugintransfer::validateRecipe (targetRecipe, getNumAudioTracks(),
                                                  parseError))
            {
                error = lastError = "region " + juce::String (targetId) + ": "
                                    + parseError;
                return false;
            }

            aggregate.changed = true;
            aggregate.applied += report.applied;
            changedScenes[targetId] = mixrecipe::toJson (targetRecipe);
        }

        if (changedScenes.empty())
        {
            publishReport();
            clearLastError();
            return true;
        }

        if (! setMixScenes (changedScenes, error))
            return false;

        publishReport();
        clearLastError();
        return true;
    }

    bool Session::applyPluginSettingsFromRecipe (const mixrecipe::Recipe& sourceRecipe,
                                                 const plugintransfer::PluginSelector& selector,
                                                 int targetTrackIndex, juce::String& error,
                                                 juce::StringArray* warnings, bool persist)
    {
        juce::String extractError;
        const auto settings = plugintransfer::extractPluginSettings (sourceRecipe, selector,
                                                                     &extractError);

        if (! settings.has_value())
        {
            error = lastError = extractError.isNotEmpty()
                                    ? extractError
                                    : juce::String ("The selected plugin is not in the source scene.");
            return false;
        }

        return applyPluginSettingsToTrackCore (*settings, selector, targetTrackIndex, error,
                                               warnings, persist);
    }

    bool Session::applyPluginSettingsToTrackCore (const plugintransfer::PluginSettings& settings,
                                                  const plugintransfer::PluginSelector& selector,
                                                  int targetTrackIndex, juce::String& error,
                                                  juce::StringArray* warnings, bool persist)
    {
        auto addWarning = [&] (const juce::String& text)
        {
            if (warnings != nullptr)
                warnings->add (text);
        };

        bool changed = false;
        bool mutated = false;
        std::unique_ptr<juce::ScopedValueSetter<int>> undoGuard;

        auto beginSettingsTransaction = [&] ()
        {
            if (undoGuard != nullptr || edit == nullptr)
                return;

            edit->getUndoManager().beginNewTransaction ("Apply plugin settings");
            undoGuard = std::make_unique<juce::ScopedValueSetter<int>> (
                undoTransactionOverrideDepth, undoTransactionOverrideDepth + 1);
        };

        auto rollback = [&] ()
        {
            if (mutated && edit != nullptr)
            {
                edit->getUndoManager().undo();
                edit->restartPlayback();
                notifyChanged();
            }

            mutated = false;
            changed = false;
        };

        if (settings.builtin)
        {
            // Copy the vector: a pointer into the temporary `getTrackBuiltinPlugins()`
            // result would dangle immediately (UAF).
            const auto builtins = getTrackBuiltinPlugins (targetTrackIndex);
            int builtinIndex = -1;
            bool wasEnabled = true;

            for (auto& info : builtins)
                if (info.typeId == settings.typeId)
                {
                    builtinIndex = info.pluginIndex;
                    wasEnabled = info.enabled;
                    break;
                }

            if (builtinIndex < 0)
            {
                addWarning ("skipped: incompatible plugin - no built-in \""
                            + settings.typeId + "\" in target track "
                            + juce::String (targetTrackIndex + 1));
                clearLastError();
                return true;
            }

            const bool hasTransferable =
                ! settings.params.empty() || settings.enabled.has_value()
                || settings.sourceExact;

            if (! hasTransferable)
            {
                addWarning ("skipped: incompatible - no transferable settings for built-in \""
                            + settings.typeId + "\"");
                clearLastError();
                return true;
            }

            beginSettingsTransaction();
            juce::String failure;

            for (auto& [paramId, value] : settings.params)
            {
                const auto catalogue = getBuiltinPluginParameters (targetTrackIndex,
                                                                  builtinIndex);
                const Session::BuiltinParameterInfo* info = nullptr;

                for (auto& candidate : catalogue)
                    if (candidate.paramID.equalsIgnoreCase (paramId)
                        || candidate.name.equalsIgnoreCase (paramId))
                    {
                        info = &candidate;
                        break;
                    }

                if (info == nullptr)
                {
                    // Let the Session setter produce the standard "Unknown parameter"
                    // error without mutating anything.
                    juce::String paramError;

                    if (! setBuiltinPluginParameter (targetTrackIndex, builtinIndex, paramId,
                                                     (float) value, paramError,
                                                     /*joinGesture*/ false,
                                                     /*persist*/ false))
                        failure = paramError;

                    if (failure.isNotEmpty())
                        break;

                    continue;
                }

                const float clamped = juce::jlimit (info->minValue, info->maxValue,
                                                    (float) value);

                if (info->currentValue == clamped)
                    continue;   // equal value: no action, no change

                juce::String paramError;

                if (! setBuiltinPluginParameter (targetTrackIndex, builtinIndex, paramId,
                                                 (float) value, paramError,
                                                 /*joinGesture*/ false, /*persist*/ false))
                {
                    failure = paramError;
                    break;
                }

                mutated = true;
                changed = true;
            }

            if (failure.isEmpty() && (settings.enabled.has_value()
                                      || settings.sourceExact))
            {
                const bool targetEnabled = settings.enabled.value_or (true);

                if (wasEnabled != targetEnabled)
                {
                    juce::String enabledError;

                    if (! setBuiltinPluginEnabled (targetTrackIndex, builtinIndex,
                                                   targetEnabled, enabledError, false))
                        failure = enabledError;
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isNotEmpty())
            {
                rollback();
                error = lastError = failure;
                return false;
            }
        }
        else
        {
            const auto identities = getTrackPlugins (targetTrackIndex);
            int externalIndex = -1;
            bool wasEnabled = true;

            for (auto& identity : identities)
                if (! identity.isInstrument
                    && identity.vendor.trim() == settings.vendor.trim()
                    && identity.name.trim() == settings.name.trim()
                    && (selector.ordinal < 0 || identity.index == selector.ordinal))
                {
                    externalIndex = identity.index;
                    wasEnabled = identity.enabled;
                    break;
                }

            if (externalIndex < 0)
                for (auto& identity : identities)
                    if (! identity.isInstrument
                        && identity.vendor.trim() == settings.vendor.trim()
                        && identity.name.trim() == settings.name.trim())
                    {
                        externalIndex = identity.index;
                        wasEnabled = identity.enabled;
                        break;
                    }

            if (externalIndex < 0)
            {
                addWarning ("skipped: incompatible plugin - no external \""
                            + settings.vendor + " / " + settings.name
                            + "\" in target track " + juce::String (targetTrackIndex + 1));
                clearLastError();
                return true;
            }

            const bool hasTransferable = settings.state.isNotEmpty()
                                         || settings.enabled.has_value()
                                         || settings.sourceExact;

            if (! hasTransferable)
            {
                addWarning ("skipped: incompatible - no transferable settings for external \""
                            + settings.vendor + " / " + settings.name + "\"");
                clearLastError();
                return true;
            }

            auto blocksEqual = [] (const juce::MemoryBlock& a, const juce::MemoryBlock& b)
            {
                return a.getSize() == b.getSize()
                       && (a.getSize() == 0
                           || std::memcmp (a.getData(), b.getData(), a.getSize()) == 0);
            };

            juce::MemoryBlock stateBytes;

            if (settings.state.isNotEmpty())
            {
                juce::String stateError;

                if (! mixrecipe::decodePluginStateBase64 (settings.state, stateBytes,
                                                          stateError))
                {
                    error = lastError = stateError;
                    return false;
                }
            }

            beginSettingsTransaction();
            juce::String failure;

            if (settings.state.isNotEmpty())
            {
                juce::MemoryBlock oldState;
                juce::String readError;
                const bool haveOldState = getExternalPluginState (targetTrackIndex,
                                                                   externalIndex, oldState,
                                                                   readError);

                if (! haveOldState || ! blocksEqual (oldState, stateBytes))
                {
                    juce::String stateApplyError;

                    if (! setExternalPluginState (targetTrackIndex, externalIndex,
                                                  stateBytes, stateApplyError,
                                                  /*persist*/ false))
                    {
                        failure = stateApplyError;
                    }
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isEmpty() && (settings.enabled.has_value()
                                      || settings.sourceExact))
            {
                const bool targetEnabled = settings.enabled.value_or (true);

                if (wasEnabled != targetEnabled)
                {
                    juce::String enabledError;

                    if (! setPluginEnabled (targetTrackIndex, externalIndex, targetEnabled,
                                            enabledError, false))
                    {
                        addWarning ("warning: could not set enabled: " + enabledError);
                    }
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isNotEmpty())
            {
                rollback();
                error = lastError = failure;
                return false;
            }
        }

        if (changed)
        {
            if (edit != nullptr)
                edit->restartPlayback();

            if (persist)
            {
                if (! save())
                {
                    error = lastError;
                    return false;
                }
            }

            notifyChanged();
        }

        undoGuard.reset();
        clearLastError();
        return true;
    }

    bool Session::applyPluginSettingsToClip (const mixrecipe::Recipe& sourceRecipe,
                                             const plugintransfer::PluginSelector& selector,
                                             int targetTrackIndex,
                                             const juce::String& targetClipId,
                                             juce::String& error, juce::StringArray* warnings,
                                             bool persist)
    {
        juce::String extractError;
        const auto settings = plugintransfer::extractPluginSettings (sourceRecipe, selector,
                                                                     &extractError);

        if (! settings.has_value())
        {
            error = lastError = extractError.isNotEmpty()
                                    ? extractError
                                    : juce::String ("The selected plugin is not in the source scene.");
            return false;
        }

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (targetTrackIndex < 0 || targetTrackIndex >= getNumAudioTracks())
        {
            error = lastError = "No such target track.";
            return false;
        }

        const int clipIndex = findClipIndexById (targetTrackIndex, targetClipId);
        auto* clip = clipIndex >= 0 ? audioClipAt (targetTrackIndex, clipIndex) : nullptr;

        if (clip == nullptr)
        {
            error = lastError = "The target clip no longer exists.";
            return false;
        }

        auto addWarning = [&] (const juce::String& text)
        {
            if (warnings != nullptr)
                warnings->add (text);
        };

        bool changed = false;
        bool mutated = false;
        std::unique_ptr<juce::ScopedValueSetter<int>> undoGuard;

        auto beginSettingsTransaction = [&] ()
        {
            if (undoGuard != nullptr || edit == nullptr)
                return;

            edit->getUndoManager().beginNewTransaction ("Apply plugin settings");
            undoGuard = std::make_unique<juce::ScopedValueSetter<int>> (
                undoTransactionOverrideDepth, undoTransactionOverrideDepth + 1);
        };

        auto rollback = [&] ()
        {
            if (mutated && edit != nullptr)
            {
                edit->getUndoManager().undo();
                edit->restartPlayback();
                notifyChanged();
            }

            mutated = false;
            changed = false;
        };

        if (settings->builtin)
        {
            const auto builtins = getClipBuiltinPlugins (targetTrackIndex, clipIndex);
            int builtinIndex = -1;
            bool wasEnabled = true;

            for (auto& info : builtins)
                if (info.typeId == settings->typeId)
                {
                    builtinIndex = info.pluginIndex;
                    wasEnabled = info.enabled;
                    break;
                }

            if (builtinIndex < 0)
            {
                addWarning ("skipped: incompatible plugin - no built-in \""
                            + settings->typeId + "\" in the target clip");
                clearLastError();
                return true;
            }

            const bool hasTransferable = ! settings->params.empty()
                                         || settings->enabled.has_value()
                                         || settings->sourceExact;

            if (! hasTransferable)
            {
                addWarning ("skipped: incompatible - no transferable settings for built-in \""
                            + settings->typeId + "\"");
                clearLastError();
                return true;
            }

            beginSettingsTransaction();
            juce::String failure;

            for (auto& [paramId, value] : settings->params)
            {
                const auto catalogue = getClipBuiltinPluginParameters (
                    targetTrackIndex, clipIndex, builtinIndex);
                const Session::BuiltinParameterInfo* info = nullptr;

                for (auto& candidate : catalogue)
                    if (candidate.paramID.equalsIgnoreCase (paramId)
                        || candidate.name.equalsIgnoreCase (paramId))
                    {
                        info = &candidate;
                        break;
                    }

                if (info != nullptr)
                {
                    const auto clamped = juce::jlimit (info->minValue, info->maxValue,
                                                       (float) value);

                    if (info->currentValue == clamped)
                        continue;
                }

                juce::String paramError;

                if (! setClipBuiltinPluginParameter (targetTrackIndex, clipIndex, builtinIndex,
                                                     paramId, (float) value, paramError, false,
                                                     false))
                {
                    failure = paramError;
                    break;
                }

                mutated = true;
                changed = true;
            }

            if (failure.isEmpty()
                && (settings->enabled.has_value() || settings->sourceExact))
            {
                const bool targetEnabled = settings->enabled.value_or (true);

                if (wasEnabled != targetEnabled)
                {
                    juce::String enabledError;

                    if (! setClipBuiltinPluginEnabled (targetTrackIndex, clipIndex, builtinIndex,
                                                       targetEnabled, enabledError, false))
                        failure = enabledError;
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isNotEmpty())
            {
                rollback();
                error = lastError = failure;
                return false;
            }
        }
        else
        {
            const auto identities = getClipPlugins (targetTrackIndex, clipIndex);
            int externalIndex = -1;
            bool wasEnabled = true;

            for (auto& identity : identities)
                if (! identity.isInstrument
                    && identity.vendor.trim() == settings->vendor.trim()
                    && identity.name.trim() == settings->name.trim()
                    && (selector.ordinal < 0 || identity.index == selector.ordinal))
                {
                    externalIndex = identity.index;
                    wasEnabled = identity.enabled;
                    break;
                }

            if (externalIndex < 0)
                for (auto& identity : identities)
                    if (! identity.isInstrument
                        && identity.vendor.trim() == settings->vendor.trim()
                        && identity.name.trim() == settings->name.trim())
                    {
                        externalIndex = identity.index;
                        wasEnabled = identity.enabled;
                        break;
                    }

            if (externalIndex < 0)
            {
                addWarning ("skipped: incompatible plugin - no external \""
                            + settings->vendor + " / " + settings->name
                            + "\" in the target clip");
                clearLastError();
                return true;
            }

            const bool hasTransferable = settings->state.isNotEmpty()
                                         || settings->enabled.has_value()
                                         || settings->sourceExact;

            if (! hasTransferable)
            {
                addWarning ("skipped: incompatible - no transferable settings for external \""
                            + settings->vendor + " / " + settings->name + "\"");
                clearLastError();
                return true;
            }

            juce::MemoryBlock stateBytes;

            if (settings->state.isNotEmpty())
            {
                juce::String stateError;

                if (! mixrecipe::decodePluginStateBase64 (settings->state, stateBytes,
                                                          stateError))
                {
                    error = lastError = stateError;
                    return false;
                }
            }

            beginSettingsTransaction();
            juce::String failure;

            if (settings->state.isNotEmpty())
            {
                juce::MemoryBlock currentState;
                juce::String readError;
                const bool haveCurrent = getClipPluginState (targetTrackIndex, clipIndex,
                                                             externalIndex, currentState,
                                                             readError);

                if (! haveCurrent || currentState != stateBytes)
                {
                    juce::String stateApplyError;

                    if (! setClipPluginState (targetTrackIndex, clipIndex, externalIndex,
                                              stateBytes, stateApplyError, false))
                        failure = stateApplyError;
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isEmpty()
                && (settings->enabled.has_value() || settings->sourceExact))
            {
                const bool targetEnabled = settings->enabled.value_or (true);

                if (wasEnabled != targetEnabled)
                {
                    juce::String enabledError;

                    if (! setClipPluginEnabled (targetTrackIndex, clipIndex, externalIndex,
                                                targetEnabled, enabledError, false))
                        addWarning ("warning: could not set enabled: " + enabledError);
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isNotEmpty())
            {
                rollback();
                error = lastError = failure;
                return false;
            }
        }

        if (changed)
        {
            if (edit != nullptr)
                edit->restartPlayback();

            if (persist)
            {
                if (! save())
                {
                    error = lastError;
                    return false;
                }
            }

            notifyChanged();
        }

        undoGuard.reset();
        clearLastError();
        return true;
    }

    bool Session::applyPluginSettingsToMaster (const mixrecipe::Recipe& sourceRecipe,
                                               const plugintransfer::PluginSelector& selector,
                                               juce::String& error, juce::StringArray* warnings,
                                               bool persist)
    {
        juce::String extractError;
        const auto settings = plugintransfer::extractPluginSettings (sourceRecipe, selector,
                                                                     &extractError);

        if (! settings.has_value())
        {
            error = lastError = extractError.isNotEmpty()
                                    ? extractError
                                    : juce::String ("The selected plugin is not in the source scene.");
            return false;
        }

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto addWarning = [&] (const juce::String& text)
        {
            if (warnings != nullptr)
                warnings->add (text);
        };

        bool changed = false;
        bool mutated = false;
        std::unique_ptr<juce::ScopedValueSetter<int>> undoGuard;

        auto beginSettingsTransaction = [&] ()
        {
            if (undoGuard != nullptr || edit == nullptr)
                return;

            edit->getUndoManager().beginNewTransaction ("Apply plugin settings");
            undoGuard = std::make_unique<juce::ScopedValueSetter<int>> (
                undoTransactionOverrideDepth, undoTransactionOverrideDepth + 1);
        };

        auto rollback = [&] ()
        {
            if (mutated && edit != nullptr)
            {
                edit->getUndoManager().undo();
                edit->restartPlayback();
                notifyChanged();
            }

            mutated = false;
            changed = false;
        };

        if (settings->builtin)
        {
            const auto builtins = getMasterBuiltinPlugins();
            int builtinIndex = -1;
            bool wasEnabled = true;

            for (auto& info : builtins)
                if (info.typeId == settings->typeId)
                {
                    builtinIndex = info.pluginIndex;
                    wasEnabled = info.enabled;
                    break;
                }

            if (builtinIndex < 0)
            {
                addWarning ("skipped: incompatible plugin - no built-in \""
                            + settings->typeId + "\" in the master chain");
                clearLastError();
                return true;
            }

            const bool hasTransferable = ! settings->params.empty()
                                         || settings->enabled.has_value()
                                         || settings->sourceExact;

            if (! hasTransferable)
            {
                addWarning ("skipped: incompatible - no transferable settings for built-in \""
                            + settings->typeId + "\"");
                clearLastError();
                return true;
            }

            beginSettingsTransaction();
            juce::String failure;

            for (auto& [paramId, value] : settings->params)
            {
                const auto catalogue = getMasterBuiltinPluginParameters (builtinIndex);
                const Session::BuiltinParameterInfo* info = nullptr;

                for (auto& candidate : catalogue)
                    if (candidate.paramID.equalsIgnoreCase (paramId)
                        || candidate.name.equalsIgnoreCase (paramId))
                    {
                        info = &candidate;
                        break;
                    }

                if (info != nullptr)
                {
                    const auto clamped = juce::jlimit (info->minValue, info->maxValue,
                                                       (float) value);

                    if (info->currentValue == clamped)
                        continue;
                }

                juce::String paramError;

                if (! setMasterBuiltinPluginParameter (builtinIndex, paramId, (float) value,
                                                       paramError, false, false))
                {
                    failure = paramError;
                    break;
                }

                mutated = true;
                changed = true;
            }

            if (failure.isEmpty()
                && (settings->enabled.has_value() || settings->sourceExact))
            {
                const bool targetEnabled = settings->enabled.value_or (true);

                if (wasEnabled != targetEnabled)
                {
                    juce::String enabledError;

                    if (! setMasterBuiltinPluginEnabled (builtinIndex, targetEnabled,
                                                         enabledError, false))
                        failure = enabledError;
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isNotEmpty())
            {
                rollback();
                error = lastError = failure;
                return false;
            }
        }
        else
        {
            const auto identities = getMasterPlugins();
            int externalIndex = -1;
            bool wasEnabled = true;

            for (auto& identity : identities)
                if (! identity.isInstrument
                    && identity.vendor.trim() == settings->vendor.trim()
                    && identity.name.trim() == settings->name.trim()
                    && (selector.ordinal < 0 || identity.index == selector.ordinal))
                {
                    externalIndex = identity.index;
                    wasEnabled = identity.enabled;
                    break;
                }

            if (externalIndex < 0)
                for (auto& identity : identities)
                    if (! identity.isInstrument
                        && identity.vendor.trim() == settings->vendor.trim()
                        && identity.name.trim() == settings->name.trim())
                    {
                        externalIndex = identity.index;
                        wasEnabled = identity.enabled;
                        break;
                    }

            if (externalIndex < 0)
            {
                addWarning ("skipped: incompatible plugin - no external \""
                            + settings->vendor + " / " + settings->name
                            + "\" in the master chain");
                clearLastError();
                return true;
            }

            const bool hasTransferable = settings->state.isNotEmpty()
                                         || settings->enabled.has_value()
                                         || settings->sourceExact;

            if (! hasTransferable)
            {
                addWarning ("skipped: incompatible - no transferable settings for external \""
                            + settings->vendor + " / " + settings->name + "\"");
                clearLastError();
                return true;
            }

            juce::MemoryBlock stateBytes;

            if (settings->state.isNotEmpty())
            {
                juce::String stateError;

                if (! mixrecipe::decodePluginStateBase64 (settings->state, stateBytes,
                                                          stateError))
                {
                    error = lastError = stateError;
                    return false;
                }
            }

            beginSettingsTransaction();
            juce::String failure;

            if (settings->state.isNotEmpty())
            {
                juce::MemoryBlock currentState;
                juce::String readError;
                const bool haveCurrent = getMasterPluginState (externalIndex, currentState,
                                                               readError);

                if (! haveCurrent || currentState != stateBytes)
                {
                    juce::String stateApplyError;

                    if (! setMasterPluginState (externalIndex, stateBytes, stateApplyError,
                                               false))
                        failure = stateApplyError;
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isEmpty()
                && (settings->enabled.has_value() || settings->sourceExact))
            {
                const bool targetEnabled = settings->enabled.value_or (true);

                if (wasEnabled != targetEnabled)
                {
                    juce::String enabledError;

                    if (! setMasterPluginEnabled (externalIndex, targetEnabled, enabledError,
                                                  false))
                        addWarning ("warning: could not set enabled: " + enabledError);
                    else
                    {
                        mutated = true;
                        changed = true;
                    }
                }
            }

            if (failure.isNotEmpty())
            {
                rollback();
                error = lastError = failure;
                return false;
            }
        }

        if (changed)
        {
            if (edit != nullptr)
                edit->restartPlayback();

            if (persist)
            {
                if (! save())
                {
                    error = lastError;
                    return false;
                }
            }

            notifyChanged();
        }

        undoGuard.reset();
        clearLastError();
        return true;
    }

    bool Session::resolveBusReturnTrack (const juce::String& busName, int& returnTrackIndex,
                                         juce::String& error) const
    {
        const auto trimmed = busName.trim();

        for (int i = 0; i < getNumCueMixes(); ++i)
        {
            const auto info = getCueMix (i);

            if (info.name.trim() == trimmed && info.returnTrackIndex >= 0
                && info.returnTrackIndex < getNumAudioTracks())
            {
                returnTrackIndex = info.returnTrackIndex;
                return true;
            }
        }

        error = "No such cue bus: \"" + busName + "\"";
        return false;
    }

    bool Session::applyPluginSettingsRecipeToScope (const juce::String& sourceRecipeJson,
                                                    const plugintransfer::PluginSelector& selector,
                                                    const plugintransfer::ScopeAddress& targetScope,
                                                    juce::String& error,
                                                    juce::StringArray* warnings, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (sourceRecipeJson, std::numeric_limits<int>::max(),
                                     sourceRecipe, parseError))
        {
            error = lastError = parseError;
            return false;
        }

        switch (targetScope.kind)
        {
            case plugintransfer::ScopeAddress::Kind::track:
            {
                const int target = targetScope.trackIndex - 1;

                if (target < 0 || target >= getNumAudioTracks())
                {
                    error = lastError = "No such target track.";
                    return false;
                }

                return applyPluginSettingsFromRecipe (sourceRecipe, selector, target, error,
                                                      warnings, persist);
            }

            case plugintransfer::ScopeAddress::Kind::bus:
            {
                int target = -1;

                if (! resolveBusReturnTrack (targetScope.busName, target, error))
                {
                    lastError = error;
                    return false;
                }

                return applyPluginSettingsFromRecipe (sourceRecipe, selector, target, error,
                                                      warnings, persist);
            }

            case plugintransfer::ScopeAddress::Kind::master:
                return applyPluginSettingsToMaster (sourceRecipe, selector, error, warnings,
                                                    persist);

            case plugintransfer::ScopeAddress::Kind::clip:
                return applyPluginSettingsToClip (sourceRecipe, selector,
                                                  targetScope.trackIndex - 1,
                                                  targetScope.clipId, error, warnings, persist);
        }

        error = lastError = "Unsupported target scope.";
        return false;
    }

    bool Session::applyPluginSettingsToTrack (int sourceMarkerId,
                                               const plugintransfer::PluginSelector& selector,
                                               int targetTrackIndex, juce::String& error,
                                               juce::StringArray* warnings, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (targetTrackIndex < 0 || targetTrackIndex >= getNumAudioTracks())
        {
            error = lastError = "No such target track.";
            return false;
        }

        juce::String sourceJson;

        if (sourceMarkerId <= 0)
        {
            CaptureOptions captureOptions;
            captureOptions.fullChains = true;
            juce::String captureError;

            if (! captureMixStateAsRecipeJson (sourceJson, captureError, warnings,
                                               captureOptions))
            {
                error = lastError = captureError.isNotEmpty()
                                        ? captureError
                                        : juce::String ("Could not capture the current mix.");
                return false;
            }
        }
        else
        {
            if (! isRegionMarker (sourceMarkerId))
            {
                error = lastError = "No such region.";
                return false;
            }

            sourceJson = getMixSceneRecipeJson (sourceMarkerId);

            if (sourceJson.isEmpty())
            {
                error = lastError = "No mix scene for the source region.";
                return false;
            }
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (sourceJson, getNumAudioTracks(), sourceRecipe,
                                     parseError))
        {
            error = lastError = parseError;
            return false;
        }

        return applyPluginSettingsFromRecipe (sourceRecipe, selector, targetTrackIndex, error,
                                              warnings, persist);
    }

    bool Session::applyPluginSettingsRecipeToTrack (const juce::String& sourceRecipeJson,
                                                    const plugintransfer::PluginSelector& selector,
                                                    int targetTrackIndex, juce::String& error,
                                                    juce::StringArray* warnings, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (targetTrackIndex < 0 || targetTrackIndex >= getNumAudioTracks())
        {
            error = lastError = "No such target track.";
            return false;
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        // The snapshot is a caller-supplied recipe document (the in-process FX
        // clipboard lives in the UI/MainComponent, never in Session): its source
        // track references are not bounded by THIS session's track count — only the
        // live target is.
        if (! mixrecipe::parseScene (sourceRecipeJson, std::numeric_limits<int>::max(),
                                     sourceRecipe, parseError))
        {
            error = lastError = parseError;
            return false;
        }

        return applyPluginSettingsFromRecipe (sourceRecipe, selector, targetTrackIndex, error,
                                              warnings, persist);
    }

    bool Session::applyChainFromRecipe (const mixrecipe::Recipe& sourceRecipe,
                                        const plugintransfer::ScopeAddress& sourceScope,
                                        int targetTrackIndex, juce::String& error,
                                        juce::StringArray* warnings, bool persist)
    {
        auto addWarning = [&] (const juce::String& text)
        {
            if (warnings != nullptr)
                warnings->add (text);
        };

        if (! sourceRecipe.pluginsExact)
        {
            error = lastError = "The source chain is sparse (pluginsExact is false); "
                                "copy a chain only from a full snapshot.";
            return false;
        }

        juce::String chainError;
        const auto chain = plugintransfer::extractChain (sourceRecipe, sourceScope,
                                                         &chainError);

        if (! chain.has_value())
        {
            error = lastError = chainError.isNotEmpty()
                                    ? chainError
                                    : juce::String ("Could not extract the source chain.");
            return false;
        }

        auto findKnownDescription = [this] (const juce::String& vendor,
                                            const juce::String& name)
            -> std::optional<juce::PluginDescription>
        {
            if (edit == nullptr)
                return std::nullopt;

            for (auto& d : edit->engine.getPluginManager().knownPluginList.getTypes())
                if (d.manufacturerName.trim() == vendor.trim()
                    && d.name.trim() == name.trim())
                    return d;

            return std::nullopt;
        };

        // Build the desired chains, validating every external plugin BEFORE any
        // mutation (a required missing plugin fails with nothing changed).
        struct DesiredBuiltin
        {
            int refIndex = -1;
            mixrecipe::PluginRef ref;
            bool matched = false;
            bool insert = false;
        };
        struct DesiredExternal
        {
            int refIndex = -1;
            mixrecipe::PluginRef ref;
            juce::PluginDescription description;
            bool matched = false;
            bool insert = false;
        };

        std::vector<DesiredBuiltin> desiredBuiltins;
        std::vector<DesiredExternal> desiredExternals;

        for (int i = 0; i < (int) chain->size(); ++i)
        {
            auto ref = chain->at ((size_t) i);

            if (ref.isBuiltin())
            {
                desiredBuiltins.push_back ({ i, ref, false, false });
                continue;
            }

            const auto description = findKnownDescription (ref.vendor, ref.name);

            if (description.has_value() && description->isInstrument)
            {
                addWarning ("skipped: instrument \"" + ref.vendor + " / " + ref.name
                            + "\" is not transferred (the target instrument is preserved)");
                continue;
            }

            if (description.has_value())
            {
                desiredExternals.push_back ({ i, ref, *description, false, false });
                continue;
            }

            if (ref.optional)
            {
                addWarning ("skipped: external plugin \"" + ref.vendor + " / " + ref.name
                            + "\" is not in the known-plugin list");
                continue;
            }

            error = lastError = "plugin \"" + ref.vendor + " / " + ref.name
                                + "\" is not in the known-plugin list.";
            return false;
        }

        std::stable_sort (desiredExternals.begin(), desiredExternals.end(),
                          [] (const DesiredExternal& a, const DesiredExternal& b)
                          {
                              return a.ref.ordinal.value < b.ref.ordinal.value;
                          });

        if (desiredBuiltins.empty() && desiredExternals.empty())
        {
            addWarning ("skipped: no copyable plugins in the source chain");
            clearLastError();
            return true;
        }

        // Snapshot the target's EFFECT chain (never its instrument / synth plugins).
        auto* targetTrack = getTrack (targetTrackIndex);
        std::vector<int> synthExternalIndices;
        int externalCounter = 0;

        if (targetTrack != nullptr)
        {
            for (auto* plugin : targetTrack->pluginList)
            {
                auto* external = dynamic_cast<te::ExternalPlugin*> (plugin);

                if (external == nullptr)
                    continue;

                if (plugin->isSynth() || external->desc.isInstrument)
                    synthExternalIndices.push_back (externalCounter);

                ++externalCounter;
            }
        }

        auto isSynthExternalIndex = [&synthExternalIndices] (int index)
        {
            return std::find (synthExternalIndices.begin(), synthExternalIndices.end(),
                              index)
                   != synthExternalIndices.end();
        };

        const auto allCurrentExternal = getTrackPlugins (targetTrackIndex);
        std::vector<Session::PluginIdentity> currentExternals;

        for (auto& identity : allCurrentExternal)
            if (! isSynthExternalIndex (identity.index))
                currentExternals.push_back (identity);

        const auto currentBuiltins = getTrackBuiltinPlugins (targetTrackIndex);

        // Exact matching (same rules as MixRecipeApply's exact chain planner).
        std::vector<bool> builtinUsed (currentBuiltins.size(), false);

        for (auto& desired : desiredBuiltins)
        {
            int found = -1;

            for (int k = 0; k < (int) currentBuiltins.size(); ++k)
                if (! builtinUsed[(size_t) k]
                    && currentBuiltins[(size_t) k].typeId == desired.ref.builtin)
                {
                    found = k;
                    break;
                }

            if (found >= 0)
            {
                builtinUsed[(size_t) found] = true;
                desired.matched = true;
            }
            else
            {
                desired.insert = true;
            }
        }

        std::vector<int> removeBuiltinIndices;

        for (int k = 0; k < (int) currentBuiltins.size(); ++k)
            if (! builtinUsed[(size_t) k])
                removeBuiltinIndices.push_back (currentBuiltins[(size_t) k].pluginIndex);

        std::sort (removeBuiltinIndices.rbegin(), removeBuiltinIndices.rend());

        std::vector<bool> externalUsed (currentExternals.size(), false);

        for (auto& desired : desiredExternals)
        {
            const int found = mixrecipe::selectExactExternalIndex (currentExternals,
                                                                   externalUsed,
                                                                   desired.ref);

            if (found >= 0)
            {
                externalUsed[(size_t) found] = true;
                desired.matched = true;
            }
            else
            {
                desired.insert = true;
            }
        }

        std::vector<int> removeExternalIndices;

        for (int k = 0; k < (int) currentExternals.size(); ++k)
            if (! externalUsed[(size_t) k])
                removeExternalIndices.push_back (currentExternals[(size_t) k].index);

        std::sort (removeExternalIndices.rbegin(), removeExternalIndices.rend());

        bool changed = false;
        bool mutated = false;
        juce::String failure;

        edit->getUndoManager().beginNewTransaction ("Apply plugin chain");
        const juce::ScopedValueSetter<int> undoGuard (undoTransactionOverrideDepth,
                                                      undoTransactionOverrideDepth + 1);

        {
            ScopedWriteSuppression suppression (*this);

            // 1) Remove only the extra EFFECT plugins (the instrument is preserved).
            for (int index : removeExternalIndices)
            {
                if (! removePlugin (targetTrackIndex, index))
                {
                    failure = lastError.isNotEmpty() ? lastError
                                                     : juce::String ("Could not remove plugin.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            for (int index : removeBuiltinIndices)
            {
                if (failure.isNotEmpty())
                    break;

                juce::String removeError;

                if (! removeBuiltinPlugin (targetTrackIndex, index, removeError))
                {
                    failure = removeError;
                    break;
                }

                mutated = true;
                changed = true;
            }

            // 2) Insert missing built-ins.
            for (auto& desired : desiredBuiltins)
            {
                if (failure.isNotEmpty())
                    break;

                if (! desired.insert)
                    continue;

                juce::String insertError;

                if (! insertBuiltinPlugin (targetTrackIndex, desired.ref.builtin,
                                           insertError))
                {
                    failure = insertError;
                    break;
                }

                mutated = true;
                changed = true;
            }

            // 3) Insert missing externals (positional; ordinal adjusted past the
            //    preserved instrument external plugins). LIMITATION: this assumes the
            //    instrument's external plugin(s) sit BEFORE the effects in the track's
            //    external chain (the Tracktion/studio convention: instruments first).
            //    A track with an external instrument positioned after FX would need
            //    ordinal remapping per position.
            const int synthCount = (int) synthExternalIndices.size();

            for (auto& desired : desiredExternals)
            {
                if (failure.isNotEmpty())
                    break;

                if (! desired.insert)
                    continue;

                const int ordinal = juce::jmax (0, desired.ref.ordinal.value + synthCount);

                if (! insertPluginAtExternalOrdinal (targetTrackIndex,
                                                     desired.description, ordinal))
                {
                    failure = lastError.isNotEmpty()
                                  ? lastError
                                  : juce::String ("Could not insert external plugin.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            if (failure.isNotEmpty())
            {
                // Roll back the whole partial apply (one undo transaction) and do
                // NOT save anything on failure.
                if (mutated)
                {
                    edit->getUndoManager().undo();
                    edit->restartPlayback();
                }

                changed = false;
            }
            else
            {
                // 4) Params / state / enabled on the final chains (matched instances
                //    are reused in place — no re-creation, state preserved).
                const auto finalBuiltins = getTrackBuiltinPlugins (targetTrackIndex);
                std::map<juce::String, std::vector<int>> builtinQueue;

                for (auto& info : finalBuiltins)
                    builtinQueue[info.typeId].push_back (info.pluginIndex);

                for (auto& desired : desiredBuiltins)
                {
                    auto& queue = builtinQueue[desired.ref.builtin];

                    if (queue.empty())
                    {
                        failure = "The built-in \"" + desired.ref.builtin
                                  + "\" disappeared from the target track.";
                        break;
                    }

                    const int builtinIndex = queue.front();
                    queue.erase (queue.begin());
                    bool currentEnabled = true;

                    for (auto& info : finalBuiltins)
                        if (info.pluginIndex == builtinIndex)
                        {
                            currentEnabled = info.enabled;
                            break;
                        }

                    for (auto& [paramId, value] : desired.ref.params)
                    {
                        const auto catalogue = getBuiltinPluginParameters (
                            targetTrackIndex, builtinIndex);
                        const Session::BuiltinParameterInfo* info = nullptr;

                        for (auto& candidate : catalogue)
                            if (candidate.paramID.equalsIgnoreCase (paramId)
                                || candidate.name.equalsIgnoreCase (paramId))
                            {
                                info = &candidate;
                                break;
                            }

                        if (info != nullptr)
                        {
                            const auto clamped = juce::jlimit (info->minValue,
                                                               info->maxValue,
                                                               (float) value);

                            if (info->currentValue == clamped)
                                continue;
                        }

                        juce::String paramError;

                        if (! setBuiltinPluginParameter (targetTrackIndex, builtinIndex,
                                                         paramId, (float) value,
                                                         paramError, false, false))
                        {
                            failure = paramError;
                            break;
                        }

                        mutated = true;
                        changed = true;
                    }

                    if (failure.isNotEmpty())
                        break;

                    const bool targetEnabled = desired.ref.enabled.value_or (true);

                    if (currentEnabled != targetEnabled)
                    {
                        juce::String enabledError;

                        if (! setBuiltinPluginEnabled (targetTrackIndex, builtinIndex,
                                                       targetEnabled, enabledError,
                                                       false))
                            addWarning ("warning: could not set enabled: " + enabledError);
                        else
                        {
                            mutated = true;
                            changed = true;
                        }
                    }
                }

                if (failure.isEmpty())
                {
                    const auto allFinalExternal = getTrackPlugins (targetTrackIndex);
                    std::vector<Session::PluginIdentity> finalExternals;

                    for (auto& identity : allFinalExternal)
                        if (! isSynthExternalIndex (identity.index))
                            finalExternals.push_back (identity);

                    std::vector<bool> finalUsed (finalExternals.size(), false);

                    for (auto& desired : desiredExternals)
                    {
                        const int found = mixrecipe::selectExactExternalIndex (
                            finalExternals, finalUsed, desired.ref);

                        if (found < 0)
                        {
                            failure = "The external plugin \"" + desired.ref.vendor
                                      + " / " + desired.ref.name
                                      + "\" disappeared from the target track.";
                            break;
                        }

                        finalUsed[(size_t) found] = true;
                        const auto& identity = finalExternals[(size_t) found];
                        const int actualIndex = identity.index;

                        if (desired.ref.state.isNotEmpty())
                        {
                            juce::MemoryBlock stateBytes;
                            juce::String stateError;

                            if (! mixrecipe::decodePluginStateBase64 (desired.ref.state,
                                                                      stateBytes,
                                                                      stateError))
                            {
                                failure = stateError;
                                break;
                            }

                            juce::MemoryBlock currentState;
                            juce::String readError;
                            const bool haveCurrent = getExternalPluginState (
                                targetTrackIndex, actualIndex, currentState, readError);

                            if (! haveCurrent || currentState != stateBytes)
                            {
                                juce::String stateApplyError;

                                if (! setExternalPluginState (targetTrackIndex, actualIndex,
                                                              stateBytes, stateApplyError,
                                                              false))
                                {
                                    failure = stateApplyError;
                                    break;
                                }

                                mutated = true;
                                changed = true;
                            }
                        }

                        const bool targetEnabled = desired.ref.enabled.value_or (true);

                        if (identity.enabled != targetEnabled)
                        {
                            juce::String enabledError;

                            if (! setPluginEnabled (targetTrackIndex, actualIndex,
                                                    targetEnabled, enabledError, false))
                                addWarning ("warning: could not set enabled: "
                                            + enabledError);
                            else
                            {
                                mutated = true;
                                changed = true;
                            }
                        }
                    }
                }

                if (failure.isNotEmpty() && mutated)
                {
                    edit->getUndoManager().undo();
                    edit->restartPlayback();
                    changed = false;
                }
            }
        }

        if (failure.isNotEmpty())
        {
            // NEVER save a failed/partial chain transfer.
            error = lastError = failure;
            return false;
        }

        if (changed)
        {
            if (persist)
            {
                if (! save())
                {
                    error = lastError;
                    return false;
                }
            }

            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::applyChainToTrack (int sourceMarkerId,
                                     const plugintransfer::ScopeAddress& sourceScope,
                                     int targetTrackIndex, juce::String& error,
                                     juce::StringArray* warnings, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (targetTrackIndex < 0 || targetTrackIndex >= getNumAudioTracks())
        {
            error = lastError = "No such target track.";
            return false;
        }

        juce::String sourceJson;

        if (sourceMarkerId <= 0)
        {
            CaptureOptions captureOptions;
            captureOptions.fullChains = true;
            juce::String captureError;

            if (! captureMixStateAsRecipeJson (sourceJson, captureError, warnings,
                                               captureOptions))
            {
                error = lastError = captureError.isNotEmpty()
                                        ? captureError
                                        : juce::String ("Could not capture the current mix.");
                return false;
            }
        }
        else
        {
            if (! isRegionMarker (sourceMarkerId))
            {
                error = lastError = "No such region.";
                return false;
            }

            sourceJson = getMixSceneRecipeJson (sourceMarkerId);

            if (sourceJson.isEmpty())
            {
                error = lastError = "No mix scene for the source region.";
                return false;
            }
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (sourceJson, getNumAudioTracks(), sourceRecipe,
                                     parseError))
        {
            error = lastError = parseError;
            return false;
        }

        return applyChainFromRecipe (sourceRecipe, sourceScope, targetTrackIndex, error,
                                     warnings, persist);
    }

    bool Session::applyChainRecipeToTrack (const juce::String& sourceRecipeJson,
                                           const plugintransfer::ScopeAddress& sourceScope,
                                           int targetTrackIndex, juce::String& error,
                                           juce::StringArray* warnings, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (targetTrackIndex < 0 || targetTrackIndex >= getNumAudioTracks())
        {
            error = lastError = "No such target track.";
            return false;
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        // Caller-supplied recipe snapshot (FX clipboard is UI-owned): its source
        // track references are not bounded by this session's track count.
        if (! mixrecipe::parseScene (sourceRecipeJson, std::numeric_limits<int>::max(),
                                     sourceRecipe, parseError))
        {
            error = lastError = parseError;
            return false;
        }

        return applyChainFromRecipe (sourceRecipe, sourceScope, targetTrackIndex, error,
                                     warnings, persist);
    }

    bool Session::applyChainToClip (const mixrecipe::Recipe& sourceRecipe,
                                    const plugintransfer::ScopeAddress& sourceScope,
                                    int targetTrackIndex, const juce::String& targetClipId,
                                    juce::String& error, juce::StringArray* warnings,
                                    bool persist)
    {
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (! sourceRecipe.pluginsExact)
        {
            error = lastError = "The source chain is sparse (pluginsExact is false); "
                                "copy a chain only from a full snapshot.";
            return false;
        }

        juce::String chainError;
        const auto chain = plugintransfer::extractChain (sourceRecipe, sourceScope,
                                                         &chainError);

        if (! chain.has_value())
        {
            error = lastError = chainError.isNotEmpty()
                                    ? chainError
                                    : juce::String ("Could not extract the source chain.");
            return false;
        }

        if (targetTrackIndex < 0 || targetTrackIndex >= getNumAudioTracks())
        {
            error = lastError = "No such target track.";
            return false;
        }

        const int clipIndex = findClipIndexById (targetTrackIndex, targetClipId);
        auto* clip = clipIndex >= 0 ? audioClipAt (targetTrackIndex, clipIndex) : nullptr;

        if (clip == nullptr)
        {
            error = lastError = "The target clip no longer exists.";
            return false;
        }

        auto addWarning = [&] (const juce::String& text)
        {
            if (warnings != nullptr)
                warnings->add (text);
        };

        auto findKnownDescription = [this] (const juce::String& vendor,
                                            const juce::String& name)
            -> std::optional<juce::PluginDescription>
        {
            if (edit == nullptr)
                return std::nullopt;

            for (auto& d : edit->engine.getPluginManager().knownPluginList.getTypes())
                if (d.manufacturerName.trim() == vendor.trim()
                    && d.name.trim() == name.trim())
                    return d;

            return std::nullopt;
        };

        struct DesiredBuiltin
        {
            mixrecipe::PluginRef ref;
            bool matched = false;
            bool insert = false;
        };
        struct DesiredExternal
        {
            mixrecipe::PluginRef ref;
            juce::PluginDescription description;
            juce::MemoryBlock stateBytes;
            bool hasState = false;
            bool matched = false;
            bool insert = false;
        };

        std::vector<DesiredBuiltin> desiredBuiltins;
        std::vector<DesiredExternal> desiredExternals;

        for (int i = 0; i < (int) chain->size(); ++i)
        {
            auto ref = chain->at ((size_t) i);

            if (ref.isBuiltin())
            {
                desiredBuiltins.push_back ({ ref, false, false });
                continue;
            }

            const auto description = findKnownDescription (ref.vendor, ref.name);

            if (description.has_value() && description->isInstrument)
            {
                addWarning ("skipped: instrument \"" + ref.vendor + " / " + ref.name
                            + "\" is not transferred");
                continue;
            }

            if (description.has_value())
            {
                DesiredExternal desired;
                desired.ref = ref;
                desired.description = *description;

                if (ref.state.isNotEmpty())
                {
                    juce::String stateError;

                    if (! mixrecipe::decodePluginStateBase64 (ref.state, desired.stateBytes,
                                                              stateError))
                    {
                        error = lastError = stateError;
                        return false;
                    }

                    desired.hasState = true;
                }

                desiredExternals.push_back (std::move (desired));
                continue;
            }

            if (ref.optional)
            {
                addWarning ("skipped: external plugin \"" + ref.vendor + " / " + ref.name
                            + "\" is not in the known-plugin list");
                continue;
            }

            error = lastError = "plugin \"" + ref.vendor + " / " + ref.name
                                + "\" is not in the known-plugin list.";
            return false;
        }

        std::stable_sort (desiredExternals.begin(), desiredExternals.end(),
                          [] (const DesiredExternal& a, const DesiredExternal& b)
                          {
                              return a.ref.ordinal.value < b.ref.ordinal.value;
                          });

        if (desiredBuiltins.empty() && desiredExternals.empty())
        {
            addWarning ("skipped: no copyable plugins in the source chain");
            clearLastError();
            return true;
        }

        const auto currentBuiltins = getClipBuiltinPlugins (targetTrackIndex, clipIndex);
        const auto currentExternals = getClipPlugins (targetTrackIndex, clipIndex);
        const int listSize = getClipPluginListSize (targetTrackIndex, clipIndex);
        const int unknownCount = juce::jmax (0, listSize - (int) currentBuiltins.size()
                                                   - (int) currentExternals.size());
        const int limit = edit->engine.getEngineBehaviour().getEditLimits().maxPluginsOnClip;
        const int desiredCount = (int) desiredBuiltins.size() + (int) desiredExternals.size();

        if (desiredCount + unknownCount > limit)
        {
            error = lastError = "The target clip limit reached: "
                                + juce::String (desiredCount + unknownCount)
                                + " plugins (max " + juce::String (limit) + ").";
            return false;
        }

        std::vector<bool> builtinUsed (currentBuiltins.size(), false);

        for (auto& desired : desiredBuiltins)
        {
            int found = -1;

            for (int k = 0; k < (int) currentBuiltins.size(); ++k)
                if (! builtinUsed[(size_t) k]
                    && currentBuiltins[(size_t) k].typeId == desired.ref.builtin)
                {
                    found = k;
                    break;
                }

            if (found >= 0)
            {
                builtinUsed[(size_t) found] = true;
                desired.matched = true;
            }
            else
            {
                desired.insert = true;
            }
        }

        std::vector<int> removeBuiltinIndices;

        for (int k = 0; k < (int) currentBuiltins.size(); ++k)
            if (! builtinUsed[(size_t) k])
                removeBuiltinIndices.push_back (currentBuiltins[(size_t) k].pluginIndex);

        std::sort (removeBuiltinIndices.rbegin(), removeBuiltinIndices.rend());

        std::vector<bool> externalUsed (currentExternals.size(), false);

        for (auto& desired : desiredExternals)
        {
            const int found = mixrecipe::selectExactExternalIndex (currentExternals,
                                                                   externalUsed, desired.ref);

            if (found >= 0)
            {
                externalUsed[(size_t) found] = true;
                desired.matched = true;
            }
            else
            {
                desired.insert = true;
            }
        }

        std::vector<int> removeExternalIndices;

        for (int k = 0; k < (int) currentExternals.size(); ++k)
            if (! externalUsed[(size_t) k])
                removeExternalIndices.push_back (currentExternals[(size_t) k].index);

        std::sort (removeExternalIndices.rbegin(), removeExternalIndices.rend());

        bool changed = false;
        bool mutated = false;
        juce::String failure;

        edit->getUndoManager().beginNewTransaction ("Apply plugin chain");
        const juce::ScopedValueSetter<int> undoGuard (undoTransactionOverrideDepth,
                                                      undoTransactionOverrideDepth + 1);

        {
            ScopedWriteSuppression suppression (*this);

            for (int index : removeExternalIndices)
            {
                if (! removeClipPlugin (targetTrackIndex, clipIndex, index, error))
                {
                    failure = error.isNotEmpty() ? error
                                                 : juce::String ("Could not remove clip plugin.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            for (int index : removeBuiltinIndices)
            {
                if (failure.isNotEmpty())
                    break;

                if (! removeClipBuiltinPlugin (targetTrackIndex, clipIndex, index, error))
                {
                    failure = error.isNotEmpty()
                                  ? error
                                  : juce::String ("Could not remove clip built-in effect.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            for (auto& desired : desiredBuiltins)
            {
                if (failure.isNotEmpty())
                    break;

                if (! desired.insert)
                    continue;

                if (! insertClipBuiltinPlugin (targetTrackIndex, clipIndex,
                                               desired.ref.builtin, error))
                {
                    failure = error.isNotEmpty()
                                  ? error
                                  : juce::String ("Could not insert clip built-in effect.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            for (auto& desired : desiredExternals)
            {
                if (failure.isNotEmpty())
                    break;

                if (! desired.insert)
                    continue;

                if (! insertClipPluginAtExternalOrdinal (targetTrackIndex, clipIndex,
                                                         desired.description,
                                                         desired.ref.ordinal.value, error))
                {
                    failure = error.isNotEmpty()
                                  ? error
                                  : juce::String ("Could not insert external clip plugin.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            if (failure.isEmpty())
            {
                const auto finalBuiltins = getClipBuiltinPlugins (targetTrackIndex, clipIndex);
                std::map<juce::String, std::vector<int>> builtinQueue;

                for (auto& info : finalBuiltins)
                    builtinQueue[info.typeId].push_back (info.pluginIndex);

                for (auto& desired : desiredBuiltins)
                {
                    auto& queue = builtinQueue[desired.ref.builtin];

                    if (queue.empty())
                    {
                        failure = "The built-in \"" + desired.ref.builtin
                                  + "\" disappeared from the target clip.";
                        break;
                    }

                    const int builtinIndex = queue.front();
                    queue.erase (queue.begin());
                    bool currentEnabled = true;

                    for (auto& info : finalBuiltins)
                        if (info.pluginIndex == builtinIndex)
                        {
                            currentEnabled = info.enabled;
                            break;
                        }

                    for (auto& [paramId, value] : desired.ref.params)
                    {
                        const auto catalogue = getClipBuiltinPluginParameters (
                            targetTrackIndex, clipIndex, builtinIndex);
                        const Session::BuiltinParameterInfo* info = nullptr;

                        for (auto& candidate : catalogue)
                            if (candidate.paramID.equalsIgnoreCase (paramId)
                                || candidate.name.equalsIgnoreCase (paramId))
                            {
                                info = &candidate;
                                break;
                            }

                        if (info != nullptr)
                        {
                            const auto clamped = juce::jlimit (info->minValue, info->maxValue,
                                                               (float) value);

                            if (info->currentValue == clamped)
                                continue;
                        }

                        juce::String paramError;

                        if (! setClipBuiltinPluginParameter (targetTrackIndex, clipIndex,
                                                             builtinIndex, paramId,
                                                             (float) value, paramError, false,
                                                             false))
                        {
                            failure = paramError;
                            break;
                        }

                        mutated = true;
                        changed = true;
                    }

                    if (failure.isNotEmpty())
                        break;

                    const bool targetEnabled = desired.ref.enabled.value_or (true);

                    if (currentEnabled != targetEnabled)
                    {
                        juce::String enabledError;

                        if (! setClipBuiltinPluginEnabled (targetTrackIndex, clipIndex,
                                                           builtinIndex, targetEnabled,
                                                           enabledError, false))
                            addWarning ("warning: could not set enabled: " + enabledError);
                        else
                        {
                            mutated = true;
                            changed = true;
                        }
                    }
                }

                if (failure.isEmpty())
                {
                    const auto finalExternals = getClipPlugins (targetTrackIndex, clipIndex);
                    std::vector<bool> finalUsed (finalExternals.size(), false);

                    for (auto& desired : desiredExternals)
                    {
                        const int found = mixrecipe::selectExactExternalIndex (
                            finalExternals, finalUsed, desired.ref);

                        if (found < 0)
                        {
                            failure = "The external plugin \"" + desired.ref.vendor + " / "
                                      + desired.ref.name
                                      + "\" disappeared from the target clip.";
                            break;
                        }

                        finalUsed[(size_t) found] = true;
                        const auto& identity = finalExternals[(size_t) found];
                        const int actualIndex = identity.index;

                        if (desired.hasState)
                        {
                            juce::MemoryBlock currentState;
                            juce::String readError;
                            const bool haveCurrent = getClipPluginState (
                                targetTrackIndex, clipIndex, actualIndex, currentState,
                                readError);

                            if (! haveCurrent || currentState != desired.stateBytes)
                            {
                                juce::String stateApplyError;

                                if (! setClipPluginState (targetTrackIndex, clipIndex,
                                                          actualIndex, desired.stateBytes,
                                                          stateApplyError, false))
                                {
                                    failure = stateApplyError;
                                    break;
                                }

                                mutated = true;
                                changed = true;
                            }
                        }

                        const bool targetEnabled = desired.ref.enabled.value_or (true);

                        if (identity.enabled != targetEnabled)
                        {
                            juce::String enabledError;

                            if (! setClipPluginEnabled (targetTrackIndex, clipIndex,
                                                        actualIndex, targetEnabled,
                                                        enabledError, false))
                                addWarning ("warning: could not set enabled: "
                                            + enabledError);
                            else
                            {
                                mutated = true;
                                changed = true;
                            }
                        }
                    }
                }
            }
        }

        if (failure.isNotEmpty())
        {
            if (mutated)
            {
                edit->getUndoManager().undo();
                edit->restartPlayback();
            }

            error = lastError = failure;
            return false;
        }

        if (changed)
        {
            if (persist)
            {
                if (! save())
                {
                    error = lastError;
                    return false;
                }
            }

            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::applyChainToMaster (const mixrecipe::Recipe& sourceRecipe,
                                      const plugintransfer::ScopeAddress& sourceScope,
                                      juce::String& error, juce::StringArray* warnings,
                                      bool persist)
    {
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (! sourceRecipe.pluginsExact)
        {
            error = lastError = "The source chain is sparse (pluginsExact is false); "
                                "copy a chain only from a full snapshot.";
            return false;
        }

        juce::String chainError;
        const auto chain = plugintransfer::extractChain (sourceRecipe, sourceScope,
                                                         &chainError);

        if (! chain.has_value())
        {
            error = lastError = chainError.isNotEmpty()
                                    ? chainError
                                    : juce::String ("Could not extract the source chain.");
            return false;
        }

        auto addWarning = [&] (const juce::String& text)
        {
            if (warnings != nullptr)
                warnings->add (text);
        };

        auto findKnownDescription = [this] (const juce::String& vendor,
                                            const juce::String& name)
            -> std::optional<juce::PluginDescription>
        {
            if (edit == nullptr)
                return std::nullopt;

            for (auto& d : edit->engine.getPluginManager().knownPluginList.getTypes())
                if (d.manufacturerName.trim() == vendor.trim()
                    && d.name.trim() == name.trim())
                    return d;

            return std::nullopt;
        };

        struct DesiredBuiltin
        {
            mixrecipe::PluginRef ref;
            bool matched = false;
            bool insert = false;
        };
        struct DesiredExternal
        {
            mixrecipe::PluginRef ref;
            juce::PluginDescription description;
            juce::MemoryBlock stateBytes;
            bool hasState = false;
            bool matched = false;
            bool insert = false;
        };

        std::vector<DesiredBuiltin> desiredBuiltins;
        std::vector<DesiredExternal> desiredExternals;

        for (int i = 0; i < (int) chain->size(); ++i)
        {
            auto ref = chain->at ((size_t) i);

            if (ref.isBuiltin())
            {
                desiredBuiltins.push_back ({ ref, false, false });
                continue;
            }

            const auto description = findKnownDescription (ref.vendor, ref.name);

            if (description.has_value() && description->isInstrument)
            {
                addWarning ("skipped: instrument \"" + ref.vendor + " / " + ref.name
                            + "\" is not transferred");
                continue;
            }

            if (description.has_value())
            {
                DesiredExternal desired;
                desired.ref = ref;
                desired.description = *description;

                if (ref.state.isNotEmpty())
                {
                    juce::String stateError;

                    if (! mixrecipe::decodePluginStateBase64 (ref.state, desired.stateBytes,
                                                              stateError))
                    {
                        error = lastError = stateError;
                        return false;
                    }

                    desired.hasState = true;
                }

                desiredExternals.push_back (std::move (desired));
                continue;
            }

            if (ref.optional)
            {
                addWarning ("skipped: external plugin \"" + ref.vendor + " / " + ref.name
                            + "\" is not in the known-plugin list");
                continue;
            }

            error = lastError = "plugin \"" + ref.vendor + " / " + ref.name
                                + "\" is not in the known-plugin list.";
            return false;
        }

        std::stable_sort (desiredExternals.begin(), desiredExternals.end(),
                          [] (const DesiredExternal& a, const DesiredExternal& b)
                          {
                              return a.ref.ordinal.value < b.ref.ordinal.value;
                          });

        if (desiredBuiltins.empty() && desiredExternals.empty())
        {
            addWarning ("skipped: no copyable plugins in the source chain");
            clearLastError();
            return true;
        }

        const auto currentBuiltins = getMasterBuiltinPlugins();
        const auto currentExternals = getMasterPlugins();
        auto& masterList = edit->getMasterPluginList();
        int systemCount = (int) masterList.size() - (int) currentBuiltins.size()
                          - (int) currentExternals.size();
        bool hasLimiter = false;

        for (auto* plugin : masterList)
            if (plugin != nullptr
                && plugin->getPluginType() == MonitorLimiterPlugin::xmlTypeName)
            {
                hasLimiter = true;
                break;
            }

        if (! hasLimiter)
            ++systemCount;

        const int limit = edit->engine.getEngineBehaviour().getEditLimits().maxNumMasterPlugins;
        const int desiredCount = (int) desiredBuiltins.size() + (int) desiredExternals.size();

        if (desiredCount + systemCount > limit)
        {
            error = lastError = "The master chain limit reached: "
                                + juce::String (desiredCount + systemCount) + " plugins (max "
                                + juce::String (limit) + ").";
            return false;
        }

        std::vector<bool> builtinUsed (currentBuiltins.size(), false);

        for (auto& desired : desiredBuiltins)
        {
            int found = -1;

            for (int k = 0; k < (int) currentBuiltins.size(); ++k)
                if (! builtinUsed[(size_t) k]
                    && currentBuiltins[(size_t) k].typeId == desired.ref.builtin)
                {
                    found = k;
                    break;
                }

            if (found >= 0)
            {
                builtinUsed[(size_t) found] = true;
                desired.matched = true;
            }
            else
            {
                desired.insert = true;
            }
        }

        std::vector<int> removeBuiltinIndices;

        for (int k = 0; k < (int) currentBuiltins.size(); ++k)
            if (! builtinUsed[(size_t) k])
                removeBuiltinIndices.push_back (currentBuiltins[(size_t) k].pluginIndex);

        std::sort (removeBuiltinIndices.rbegin(), removeBuiltinIndices.rend());

        std::vector<bool> externalUsed (currentExternals.size(), false);

        for (auto& desired : desiredExternals)
        {
            const int found = mixrecipe::selectExactExternalIndex (currentExternals,
                                                                   externalUsed, desired.ref);

            if (found >= 0)
            {
                externalUsed[(size_t) found] = true;
                desired.matched = true;
            }
            else
            {
                desired.insert = true;
            }
        }

        std::vector<int> removeExternalIndices;

        for (int k = 0; k < (int) currentExternals.size(); ++k)
            if (! externalUsed[(size_t) k])
                removeExternalIndices.push_back (currentExternals[(size_t) k].index);

        std::sort (removeExternalIndices.rbegin(), removeExternalIndices.rend());

        bool changed = false;
        bool mutated = false;
        juce::String failure;

        edit->getUndoManager().beginNewTransaction ("Apply plugin chain");
        const juce::ScopedValueSetter<int> undoGuard (undoTransactionOverrideDepth,
                                                      undoTransactionOverrideDepth + 1);

        {
            ScopedWriteSuppression suppression (*this);

            for (int index : removeExternalIndices)
            {
                if (! removeMasterPlugin (index, error))
                {
                    failure = error.isNotEmpty()
                                  ? error
                                  : juce::String ("Could not remove master plugin.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            for (int index : removeBuiltinIndices)
            {
                if (failure.isNotEmpty())
                    break;

                if (! removeMasterBuiltinPlugin (index, error))
                {
                    failure = error.isNotEmpty()
                                  ? error
                                  : juce::String ("Could not remove master built-in effect.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            for (auto& desired : desiredBuiltins)
            {
                if (failure.isNotEmpty())
                    break;

                if (! desired.insert)
                    continue;

                if (! insertMasterBuiltinPlugin (desired.ref.builtin, error))
                {
                    failure = error.isNotEmpty()
                                  ? error
                                  : juce::String ("Could not insert master built-in effect.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            for (auto& desired : desiredExternals)
            {
                if (failure.isNotEmpty())
                    break;

                if (! desired.insert)
                    continue;

                if (! insertMasterPlugin (desired.description, error,
                                          desired.ref.ordinal.value))
                {
                    failure = error.isNotEmpty()
                                  ? error
                                  : juce::String ("Could not insert external master plugin.");
                    break;
                }

                mutated = true;
                changed = true;
            }

            if (failure.isEmpty())
            {
                const auto finalBuiltins = getMasterBuiltinPlugins();
                std::map<juce::String, std::vector<int>> builtinQueue;

                for (auto& info : finalBuiltins)
                    builtinQueue[info.typeId].push_back (info.pluginIndex);

                for (auto& desired : desiredBuiltins)
                {
                    auto& queue = builtinQueue[desired.ref.builtin];

                    if (queue.empty())
                    {
                        failure = "The built-in \"" + desired.ref.builtin
                                  + "\" disappeared from the master chain.";
                        break;
                    }

                    const int builtinIndex = queue.front();
                    queue.erase (queue.begin());
                    bool currentEnabled = true;

                    for (auto& info : finalBuiltins)
                        if (info.pluginIndex == builtinIndex)
                        {
                            currentEnabled = info.enabled;
                            break;
                        }

                    for (auto& [paramId, value] : desired.ref.params)
                    {
                        const auto catalogue = getMasterBuiltinPluginParameters (builtinIndex);
                        const Session::BuiltinParameterInfo* info = nullptr;

                        for (auto& candidate : catalogue)
                            if (candidate.paramID.equalsIgnoreCase (paramId)
                                || candidate.name.equalsIgnoreCase (paramId))
                            {
                                info = &candidate;
                                break;
                            }

                        if (info != nullptr)
                        {
                            const auto clamped = juce::jlimit (info->minValue, info->maxValue,
                                                               (float) value);

                            if (info->currentValue == clamped)
                                continue;
                        }

                        juce::String paramError;

                        if (! setMasterBuiltinPluginParameter (builtinIndex, paramId,
                                                               (float) value, paramError,
                                                               false, false))
                        {
                            failure = paramError;
                            break;
                        }

                        mutated = true;
                        changed = true;
                    }

                    if (failure.isNotEmpty())
                        break;

                    const bool targetEnabled = desired.ref.enabled.value_or (true);

                    if (currentEnabled != targetEnabled)
                    {
                        juce::String enabledError;

                        if (! setMasterBuiltinPluginEnabled (builtinIndex, targetEnabled,
                                                             enabledError, false))
                            addWarning ("warning: could not set enabled: " + enabledError);
                        else
                        {
                            mutated = true;
                            changed = true;
                        }
                    }
                }

                if (failure.isEmpty())
                {
                    const auto finalExternals = getMasterPlugins();
                    std::vector<bool> finalUsed (finalExternals.size(), false);

                    for (auto& desired : desiredExternals)
                    {
                        const int found = mixrecipe::selectExactExternalIndex (
                            finalExternals, finalUsed, desired.ref);

                        if (found < 0)
                        {
                            failure = "The external plugin \"" + desired.ref.vendor + " / "
                                      + desired.ref.name
                                      + "\" disappeared from the master chain.";
                            break;
                        }

                        finalUsed[(size_t) found] = true;
                        const auto& identity = finalExternals[(size_t) found];
                        const int actualIndex = identity.index;

                        if (desired.hasState)
                        {
                            juce::MemoryBlock currentState;
                            juce::String readError;
                            const bool haveCurrent = getMasterPluginState (actualIndex,
                                                                           currentState,
                                                                           readError);

                            if (! haveCurrent || currentState != desired.stateBytes)
                            {
                                juce::String stateApplyError;

                                if (! setMasterPluginState (actualIndex, desired.stateBytes,
                                                            stateApplyError, false))
                                {
                                    failure = stateApplyError;
                                    break;
                                }

                                mutated = true;
                                changed = true;
                            }
                        }

                        const bool targetEnabled = desired.ref.enabled.value_or (true);

                        if (identity.enabled != targetEnabled)
                        {
                            juce::String enabledError;

                            if (! setMasterPluginEnabled (actualIndex, targetEnabled,
                                                          enabledError, false))
                                addWarning ("warning: could not set enabled: "
                                            + enabledError);
                            else
                            {
                                mutated = true;
                                changed = true;
                            }
                        }
                    }
                }
            }
        }

        if (failure.isNotEmpty())
        {
            if (mutated)
            {
                edit->getUndoManager().undo();
                edit->restartPlayback();
            }

            error = lastError = failure;
            return false;
        }

        if (changed)
        {
            if (persist)
            {
                if (! save())
                {
                    error = lastError;
                    return false;
                }
            }

            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::applyChainRecipeToScope (const juce::String& sourceRecipeJson,
                                           const plugintransfer::ScopeAddress& sourceScope,
                                           const plugintransfer::ScopeAddress& targetScope,
                                           juce::String& error, juce::StringArray* warnings,
                                           bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        mixrecipe::Recipe sourceRecipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (sourceRecipeJson, std::numeric_limits<int>::max(),
                                     sourceRecipe, parseError))
        {
            error = lastError = parseError;
            return false;
        }

        switch (targetScope.kind)
        {
            case plugintransfer::ScopeAddress::Kind::track:
            {
                const int target = targetScope.trackIndex - 1;

                if (target < 0 || target >= getNumAudioTracks())
                {
                    error = lastError = "No such target track.";
                    return false;
                }

                return applyChainFromRecipe (sourceRecipe, sourceScope, target, error,
                                             warnings, persist);
            }

            case plugintransfer::ScopeAddress::Kind::bus:
            {
                int target = -1;

                if (! resolveBusReturnTrack (targetScope.busName, target, error))
                {
                    lastError = error;
                    return false;
                }

                return applyChainFromRecipe (sourceRecipe, sourceScope, target, error,
                                             warnings, persist);
            }

            case plugintransfer::ScopeAddress::Kind::master:
                return applyChainToMaster (sourceRecipe, sourceScope, error, warnings, persist);

            case plugintransfer::ScopeAddress::Kind::clip:
                return applyChainToClip (sourceRecipe, sourceScope,
                                         targetScope.trackIndex - 1, targetScope.clipId,
                                         error, warnings, persist);
        }

        error = lastError = "Unsupported target scope.";
        return false;
    }

    juce::String Session::getMixSceneRecipeJson (int markerId) const
    {
        const auto scenes = readMixScenesMap();
        const auto it = scenes.find (markerId);
        return it != scenes.end() ? it->second : juce::String();
    }

    std::map<int, juce::String> Session::getMixSceneRecipes() const
    {
        return readMixScenesMap();
    }

    bool Session::captureMixStateAsRecipeJson (juce::String& outJson, juce::String& error,
                                               juce::StringArray* warnings,
                                               const CaptureOptions& options) const
    {
        outJson.clear();
        error.clear();

        if (edit == nullptr)
        {
            error = "No open session.";
            return false;
        }

        // The strict parser is the contract: never emit an external entry the parser
        // would refuse (empty vendor/name) or a state over its 2 MiB cap. Such cases
        // are skipped/omitted and reported, never silently.
        juce::StringArray localWarnings;

        auto noteWarning = [&] (const juce::String& message)
        {
            (warnings != nullptr ? *warnings : localWarnings).add (message);
        };

        auto appendExternal = [&] (std::vector<mixrecipe::PluginRef>& target,
                                   const PluginIdentity& identity, int trackForState,
                                   bool master, int clipIndex = -1,
                                   const juce::String& context = {})
        {
            const auto vendor = identity.vendor.trim();
            const auto name = identity.name.trim();
            const auto suffix = context.isNotEmpty() ? " on " + context : juce::String();

            if (vendor.isEmpty() || name.isEmpty())
            {
                noteWarning ("warning: skipped external plugin with empty vendor/name at "
                             "ordinal " + juce::String (identity.index) + suffix);
                return;
            }

            mixrecipe::PluginRef reference;
            reference.vendor = vendor;
            reference.name = name;
            reference.ordinal = identity.index;
            reference.optional = true;

            if (! identity.enabled)
                reference.enabled = false;

            juce::MemoryBlock state;
            juce::String stateError;
            const bool read = clipIndex >= 0
                                  ? getClipPluginState (trackForState, clipIndex,
                                                        identity.index, state, stateError)
                                  : master
                                        ? getMasterPluginState (identity.index, state,
                                                                stateError)
                                        : getExternalPluginState (trackForState,
                                                                  identity.index, state,
                                                                  stateError);

            if (! read)
            {
                noteWarning ("warning: could not read state of external plugin \""
                             + vendor + " / " + name + "\"" + suffix + ": " + stateError);
            }
            else if (state.getSize() > (size_t) mixrecipe::maxPluginStateBytes)
            {
                noteWarning ("warning: state of external plugin \"" + vendor + " / "
                             + name + "\"" + suffix + " is " + juce::String (state.getSize())
                             + " bytes, over the " + juce::String (mixrecipe::maxPluginStateBytes)
                             + " byte recipe cap; state omitted");
            }
            else if (state.getSize() > 0)
            {
                reference.state = mixrecipe::encodePluginStateBase64 (state);
            }

            target.push_back (std::move (reference));
        };

        // Some plugins return non-deterministic state chunks; a capture may therefore
        // differ run to run even when nothing was edited. (Known limitation.)
        mixrecipe::Recipe recipe;
        recipe.masterGainDb = juce::jlimit (mixrecipe::minGainDb, mixrecipe::maxGainDb,
                                            (double) getMasterGainDb());

        // P2-2c (v5): plugin parameter automation curves — only non-empty ones are
        // captured (normalized 0..1 values). Track entries cover every non-return
        // track (a return track is captured under scope "bus" by its cue-mix name);
        // the master has scope "master". Every captured entry is `optional: true`
        // (a missing plugin/parameter on another machine is a warning + skip).
        auto appendPluginCurve = [&] (mixrecipe::PluginAutomationScope scope,
                                      int trackIndex1, const juce::String& busName,
                                      bool builtin, const juce::String& typeId, int index,
                                      const juce::String& vendor, const juce::String& name,
                                      int ordinal, const juce::String& paramId,
                                      const std::vector<PluginAutomationPoint>& curve)
        {
            if (curve.empty())
                return;

            mixrecipe::PluginAutomationEntry entry;
            entry.scope = scope;

            if (scope == mixrecipe::PluginAutomationScope::track)
                entry.trackIndex = trackIndex1;
            else if (scope == mixrecipe::PluginAutomationScope::bus)
                entry.bus = busName;

            if (builtin)
            {
                entry.builtin = typeId;
                entry.index = juce::jmax (0, index);
            }
            else
            {
                entry.vendor = vendor;
                entry.name = name;
                entry.ordinal = juce::jmax (0, ordinal);
            }

            entry.paramId = paramId;
            entry.optional = true;

            for (auto& point : curve)
                entry.points.push_back (
                    { juce::jmax (0.0, point.timeSeconds),
                      juce::jlimit (0.0, 1.0, (double) point.value),
                      juce::jlimit (mixrecipe::minAutomationCurve,
                                    mixrecipe::maxAutomationCurve, (double) point.curve) });

            recipe.pluginAutomation.push_back (std::move (entry));
        };

        auto appendTrackPluginAutomation = [&] (int trackIndex,
                                                mixrecipe::PluginAutomationScope scope,
                                                int trackIndex1, const juce::String& busName,
                                                const juce::String& context)
        {
            if (getEdit() == nullptr || trackIndex < 0)
                return;

            std::map<juce::String, int> builtinOccurrence;

            for (auto& builtin : getTrackBuiltinPlugins (trackIndex))
            {
                const int occurrence = builtinOccurrence[builtin.typeId]++;

                for (auto& parameter : getTrackPluginAutomatableParameters (
                         trackIndex, true, builtin.pluginIndex))
                {
                    if (parameter.paramID.isEmpty())
                        continue;

                    PluginParameterTarget target;
                    target.master = false;
                    target.trackIndex = trackIndex;
                    target.builtin = true;
                    target.typeId = builtin.typeId;
                    target.pluginIndex = builtin.pluginIndex;
                    target.paramID = parameter.paramID;
                    const auto curve = getPluginParameterAutomation (target);
                    appendPluginCurve (scope, trackIndex1, busName, true, builtin.typeId,
                                       occurrence, {}, {}, 0, parameter.paramID, curve);
                }
            }

            for (auto& identity : getTrackPlugins (trackIndex))
            {
                std::vector<std::pair<juce::String, std::vector<PluginAutomationPoint>>>
                    curves;

                for (auto& parameter : getTrackPluginAutomatableParameters (
                         trackIndex, false, identity.index))
                {
                    if (parameter.paramID.isEmpty())
                        continue;

                    PluginParameterTarget target;
                    target.master = false;
                    target.trackIndex = trackIndex;
                    target.builtin = false;
                    target.vendor = identity.vendor;
                    target.name = identity.name;
                    target.pluginIndex = identity.index;
                    target.paramID = parameter.paramID;
                    auto curve = getPluginParameterAutomation (target);

                    if (! curve.empty())
                        curves.emplace_back (parameter.paramID, std::move (curve));
                }

                if (curves.empty())
                    continue;

                const auto vendor = identity.vendor.trim();
                const auto name = identity.name.trim();

                if (vendor.isEmpty() || name.isEmpty())
                {
                    noteWarning ("warning: skipped plugin automation of an external "
                                 "plugin with empty vendor/name at ordinal "
                                 + juce::String (identity.index) + " on " + context);
                    continue;
                }

                for (auto& [paramId, curve] : curves)
                    appendPluginCurve (scope, trackIndex1, busName, false, {}, 0, vendor,
                                       name, identity.index, paramId, curve);
            }
        };

        auto appendMasterPluginAutomation = [&] ()
        {
            if (getEdit() == nullptr)
                return;

            std::map<juce::String, int> builtinOccurrence;

            for (auto& builtin : getMasterBuiltinPlugins())
            {
                const int occurrence = builtinOccurrence[builtin.typeId]++;

                for (auto& parameter :
                     getMasterPluginAutomatableParameters (true, builtin.pluginIndex))
                {
                    if (parameter.paramID.isEmpty())
                        continue;

                    PluginParameterTarget target;
                    target.master = true;
                    target.trackIndex = -1;
                    target.builtin = true;
                    target.typeId = builtin.typeId;
                    target.pluginIndex = builtin.pluginIndex;
                    target.paramID = parameter.paramID;
                    const auto curve = getPluginParameterAutomation (target);
                    appendPluginCurve (mixrecipe::PluginAutomationScope::master, 0, {}, true,
                                       builtin.typeId, occurrence, {}, {}, 0,
                                       parameter.paramID, curve);
                }
            }

            for (auto& identity : getMasterPlugins())
            {
                std::vector<std::pair<juce::String, std::vector<PluginAutomationPoint>>>
                    curves;

                for (auto& parameter :
                     getMasterPluginAutomatableParameters (false, identity.index))
                {
                    if (parameter.paramID.isEmpty())
                        continue;

                    PluginParameterTarget target;
                    target.master = true;
                    target.trackIndex = -1;
                    target.builtin = false;
                    target.vendor = identity.vendor;
                    target.name = identity.name;
                    target.pluginIndex = identity.index;
                    target.paramID = parameter.paramID;
                    auto curve = getPluginParameterAutomation (target);

                    if (! curve.empty())
                        curves.emplace_back (parameter.paramID, std::move (curve));
                }

                if (curves.empty())
                    continue;

                const auto vendor = identity.vendor.trim();
                const auto name = identity.name.trim();

                if (vendor.isEmpty() || name.isEmpty())
                {
                    noteWarning ("warning: skipped plugin automation of an external "
                                 "plugin with empty vendor/name at ordinal "
                                 + juce::String (identity.index) + " on the master");
                    continue;
                }

                for (auto& [paramId, curve] : curves)
                    appendPluginCurve (mixrecipe::PluginAutomationScope::master, 0, {}, false,
                                       {}, 0, vendor, name, identity.index, paramId, curve);
            }
        };

        const int numTracks = getNumAudioTracks();
        std::vector<int> cueReturnTracks;
        std::vector<int> nonReturnTracks;

        for (int cue = 0; cue < getNumCueMixes(); ++cue)
            if (const auto info = getCueMix (cue); info.returnTrackIndex >= 0)
                cueReturnTracks.push_back (info.returnTrackIndex);

        // v4 (P2-1c; FR-AUT-1/7): a linked pair owns its curves. A pair's volume/pan
        // curve is captured ONCE into `pairAutomation[]` by `LinkedTrackGroup::id`,
        // and its members are NOT duplicated into the per-member `automation[]` /
        // `panAutomation[]` arrays (two curves for one parameter is a conflict the
        // apply validation refuses). Legacy per-member volume curves of a member whose
        // pair has NO volume curve stay in `automation[]` (v1-v3 compatibility).
        // Canonical read: `getPairAutomation` reads the curve from the lead member.
        const auto linkGroups = getLinkGroups();
        std::vector<int> groupOfTrack (static_cast<size_t> (numTracks), -1);
        std::vector<bool> groupHasVolumeCurve (linkGroups.size(), false);

        for (int g = 0; g < (int) linkGroups.size(); ++g)
            for (int trackIndex : linkGroups[(size_t) g].trackIndices)
                if (trackIndex >= 0 && trackIndex < numTracks)
                    groupOfTrack[(size_t) trackIndex] = g;

        for (int g = 0; g < (int) linkGroups.size(); ++g)
        {
            const auto volume = getPairAutomation (g, AutomationParameter::Volume);
            const auto pan = getPairAutomation (g, AutomationParameter::Pan);

            if (volume.empty() && pan.empty())
                continue;

            const auto pairId = linkGroups[(size_t) g].id.trim();

            if (pairId.isEmpty())
            {
                noteWarning ("warning: skipped automation of a link group with an empty id");
                continue;
            }

            mixrecipe::PairAutomationEntry entry;
            entry.pairId = pairId;
            // A captured snapshot stays applicable outside this concert session (the
            // pair is missing there): unknown pair = warning + skip, like clips.
            entry.optional = true;

            if (! volume.empty())
            {
                std::vector<mixrecipe::AutomationPoint> points;
                points.reserve (volume.size());

                for (auto& point : volume)
                    points.push_back (
                        { point.timeSeconds,
                          juce::jlimit (mixrecipe::minAutomationDb,
                                        mixrecipe::maxAutomationDb, (double) point.value),
                          juce::jlimit (mixrecipe::minAutomationCurve,
                                        mixrecipe::maxAutomationCurve,
                                        (double) point.curve) });

                entry.volume = std::move (points);
                groupHasVolumeCurve[(size_t) g] = true;
            }

            if (! pan.empty())
            {
                std::vector<mixrecipe::PanAutomationPoint> points;
                points.reserve (pan.size());

                for (auto& point : pan)
                    points.push_back (
                        { point.timeSeconds,
                          juce::jlimit (mixrecipe::minPan, mixrecipe::maxPan,
                                        (double) point.value),
                          juce::jlimit (mixrecipe::minAutomationCurve,
                                        mixrecipe::maxAutomationCurve,
                                        (double) point.curve) });

                entry.pan = std::move (points);
            }

            recipe.pairAutomation.push_back (std::move (entry));
        }

        for (int i = 0; i < numTracks; ++i)
        {
            if (std::find (cueReturnTracks.begin(), cueReturnTracks.end(), i) != cueReturnTracks.end())
                continue;

            nonReturnTracks.push_back (i);

            mixrecipe::TrackEntry track;
            track.index = i + 1;
            track.gainDb = juce::jlimit (mixrecipe::minGainDb, mixrecipe::maxGainDb,
                                         (double) getTrackGainDb (i));
            track.pan = juce::jlimit (mixrecipe::minPan, mixrecipe::maxPan,
                                      (double) getTrackPan (i));
            track.mute = isTrackMuted (i);
            track.solo = isTrackSolo (i);
            recipe.tracks.push_back (std::move (track));

            for (auto& builtin : getTrackBuiltinPlugins (i))
            {
                mixrecipe::PluginRef reference;
                reference.builtin = builtin.typeId;

                if (! builtin.enabled)
                    reference.enabled = false;

                for (auto& parameter : getBuiltinPluginParameters (i, builtin.pluginIndex))
                    if (parameter.paramID.isNotEmpty())
                        reference.params.emplace_back (parameter.paramID,
                                                       (double) parameter.currentValue);

                recipe.plugins.push_back ({ i + 1, std::move (reference) });
            }

            // External (hosted) insert chain: identity + ordinal + live/ValueTree
            // state so a scene/snapshot restores the plugin exactly. Always optional:
            // a missing plugin on another machine is a warning, not a dead render.
            for (auto& identity : getTrackPlugins (i))
            {
                std::vector<mixrecipe::PluginRef> refs;
                appendExternal (refs, identity, i, false);

                for (auto& reference : refs)
                    recipe.plugins.push_back ({ i + 1, std::move (reference) });
            }

            // v5: plugin parameter curves of the track's built-in / external effects.
            appendTrackPluginAutomation (i, mixrecipe::PluginAutomationScope::track, i + 1,
                                         {}, "track " + juce::String (i + 1));

            // A pair's volume curve was captured into `pairAutomation[]`; only a
            // pair member whose pair has NO volume curve keeps the legacy per-member
            // `automation[]` entry (and a non-pair track as before).
            const auto groupIndex = groupOfTrack[(size_t) i];

            if (groupIndex < 0
                || (groupIndex < (int) groupHasVolumeCurve.size()
                    && ! groupHasVolumeCurve[(size_t) groupIndex]))
            {
                const auto curve = getTrackVolumeAutomation (i);

                if (! curve.empty())
                {
                    mixrecipe::AutomationEntry entry;
                    entry.trackIndex = i + 1;

                    for (auto& point : curve)
                        entry.points.push_back (
                            { point.timeSeconds,
                              juce::jlimit (mixrecipe::minAutomationDb,
                                            mixrecipe::maxAutomationDb, (double) point.gainDb),
                              juce::jlimit (mixrecipe::minAutomationCurve,
                                            mixrecipe::maxAutomationCurve, (double) point.curve) });

                    recipe.automation.push_back (std::move (entry));
                }
            }

            // v4: per-track pan curve; linked-pair members never carry a per-track
            // pan curve (the pair owns it in `pairAutomation[].pan`).
            if (groupIndex < 0)
            {
                const auto panCurve = getTrackAutomation (i, AutomationParameter::Pan);

                if (! panCurve.empty())
                {
                    mixrecipe::PanAutomationEntry entry;
                    entry.trackIndex = i + 1;

                    for (auto& point : panCurve)
                        entry.points.push_back (
                            { point.timeSeconds,
                              juce::jlimit (mixrecipe::minPan, mixrecipe::maxPan,
                                            (double) point.value),
                              juce::jlimit (mixrecipe::minAutomationCurve,
                                            mixrecipe::maxAutomationCurve,
                                            (double) point.curve) });

                    recipe.panAutomation.push_back (std::move (entry));
                }
            }
        }

        for (int cue = 0; cue < getNumCueMixes(); ++cue)
        {
            const auto info = getCueMix (cue);
            mixrecipe::BusEntry bus;
            bus.name = info.name;

            if (info.returnTrackIndex >= 0)
            {
                bus.returnGainDb = juce::jlimit (mixrecipe::minGainDb, mixrecipe::maxGainDb,
                                                 (double) getTrackGainDb (info.returnTrackIndex));

                for (auto& builtin : getTrackBuiltinPlugins (info.returnTrackIndex))
                {
                    mixrecipe::PluginRef reference;
                    reference.builtin = builtin.typeId;

                    if (! builtin.enabled)
                        reference.enabled = false;

                    for (auto& parameter : getBuiltinPluginParameters (info.returnTrackIndex,
                                                                        builtin.pluginIndex))
                        if (parameter.paramID.isNotEmpty())
                            reference.params.emplace_back (parameter.paramID,
                                                           (double) parameter.currentValue);

                    bus.plugins.push_back (std::move (reference));
                }

                for (auto& identity : getTrackPlugins (info.returnTrackIndex))
                    appendExternal (bus.plugins, identity, info.returnTrackIndex, false);

                // v5: a cue-mix return track's plugin parameter curves are captured
                // under scope "bus" by the cue-mix name (never duplicated as a track).
                appendTrackPluginAutomation (info.returnTrackIndex,
                                             mixrecipe::PluginAutomationScope::bus, 0,
                                             info.name, "bus \"" + info.name + "\"");
            }

            recipe.buses.push_back (std::move (bus));

            if (info.busNumber < 0)
                continue;

            for (auto trackIndex : nonReturnTracks)
            {
                const auto enabled = isCueSendEnabled (trackIndex, cue);
                const auto level = (double) getCueSendLevelDb (trackIndex, cue);

                if (! enabled && level <= mixrecipe::minSendLevelDb + 0.1)
                    continue;

                mixrecipe::SendEntry send;
                send.trackIndex = trackIndex + 1;
                send.bus = info.name;
                send.levelDb = juce::jlimit (mixrecipe::minSendLevelDb,
                                             mixrecipe::maxSendLevelDb, level);
                send.enabled = enabled;
                recipe.sends.push_back (std::move (send));
            }
        }

        for (auto& builtin : getMasterBuiltinPlugins())
        {
            mixrecipe::PluginRef reference;
            reference.builtin = builtin.typeId;

            if (! builtin.enabled)
                reference.enabled = false;

            for (auto& parameter : getMasterBuiltinPluginParameters (builtin.pluginIndex))
                if (parameter.paramID.isNotEmpty())
                    reference.params.emplace_back (parameter.paramID,
                                                   (double) parameter.currentValue);

            recipe.masterPlugins.push_back (std::move (reference));
        }

        for (auto& identity : getMasterPlugins())
            appendExternal (recipe.masterPlugins, identity, -1, true);

        // v5: master-chain plugin parameter curves (built-in + external effects).
        appendMasterPluginAutomation();

        // Clip plugins: AUDIO clips of every track (engine track order, then clips
        // sorted by timeline start, then plugin chain order) — deterministic output.
        for (int trackIndex = 0; trackIndex < numTracks; ++trackIndex)
        {
            for (auto& clipInfo : getClips (trackIndex))
            {
                const auto clipIndex = clipInfo.clipIndex;
                auto* audioClip = audioClipAt (trackIndex, clipIndex);

                if (audioClip == nullptr)
                    continue;

                const auto clipId = getClipId (trackIndex, clipIndex);

                if (options.fullChains)
                {
                    // v3 exact snapshot: clipEdits only for clips whose gain/pan/
                    // source offset/pitch differ from the defaults.
                    const auto gain = (double) audioClip->getGainDB();
                    const auto pan = (double) audioClip->getPan();
                    const auto offset = audioClip->getPosition().offset.inSeconds();
                    const auto pitch = (double) audioClip->getPitchChange();

                    if (std::abs (gain) > 1.0e-4 || std::abs (pan) > 1.0e-4
                        || std::abs (offset) > 1.0e-6 || std::abs (pitch) > 1.0e-4)
                    {
                        mixrecipe::ClipEditEntry edit;
                        edit.trackIndex = trackIndex + 1;
                        edit.clipId = clipId;
                        edit.optional = true;

                        if (std::abs (gain) > 1.0e-4)
                            edit.gainDb = juce::jlimit (mixrecipe::minGainDb,
                                                       mixrecipe::maxGainDb, gain);

                        if (std::abs (pan) > 1.0e-4)
                            edit.pan = juce::jlimit (mixrecipe::minPan, mixrecipe::maxPan,
                                                     pan);

                        if (std::abs (offset) > 1.0e-6)
                            edit.offsetSeconds = juce::jmax (0.0, offset);

                        if (std::abs (pitch) > 1.0e-4)
                            edit.pitchSemitones = juce::jlimit (mixrecipe::minPitchSemitones,
                                                                mixrecipe::maxPitchSemitones,
                                                                pitch);

                        recipe.clipEdits.push_back (std::move (edit));
                    }
                }

                if (clipId.isEmpty())
                {
                    noteWarning ("warning: skipped a clip on track "
                                 + juce::String (trackIndex + 1)
                                 + " with an empty clip id");
                    continue;
                }

                for (auto& builtin : getClipBuiltinPlugins (trackIndex, clipIndex))
                {
                    mixrecipe::PluginRef reference;
                    reference.builtin = builtin.typeId;
                    // A clip is an OPTIONAL scene target (clipId does not survive
                    // split/duplicate/recreate or a move to another track), exactly
                    // like a captured external clip plugin: a missing clip must be a
                    // warning in apply, never a dead recipe/render.
                    reference.optional = true;

                    if (! builtin.enabled)
                        reference.enabled = false;

                    for (auto& parameter : getClipBuiltinPluginParameters (
                             trackIndex, clipIndex, builtin.pluginIndex))
                        if (parameter.paramID.isNotEmpty())
                            reference.params.emplace_back (
                                parameter.paramID, (double) parameter.currentValue);

                    recipe.clipPlugins.push_back (
                        { trackIndex + 1, clipId, std::move (reference) });
                }

                for (auto& identity : getClipPlugins (trackIndex, clipIndex))
                {
                    std::vector<mixrecipe::PluginRef> refs;
                    const auto clipContext = "track " + juce::String (trackIndex + 1)
                                             + " clip \"" + clipId + "\"";
                    appendExternal (refs, identity, trackIndex, false, clipIndex,
                                    clipContext);

                    for (auto& reference : refs)
                        recipe.clipPlugins.push_back (
                            { trackIndex + 1, clipId, std::move (reference) });
                }
            }
        }

        // v4: master volume / pan curves (only non-empty ones; both come from the
        // engine's master parameters, the same source the recipe applies back).
        {
            const auto masterVolume = getMasterAutomation (AutomationParameter::Volume);

            if (! masterVolume.empty())
            {
                std::vector<mixrecipe::AutomationPoint> points;
                points.reserve (masterVolume.size());

                for (auto& point : masterVolume)
                    points.push_back (
                        { point.timeSeconds,
                          juce::jlimit (mixrecipe::minAutomationDb,
                                        mixrecipe::maxAutomationDb, (double) point.value),
                          juce::jlimit (mixrecipe::minAutomationCurve,
                                        mixrecipe::maxAutomationCurve, (double) point.curve) });

                recipe.masterAutomation.volume = std::move (points);
            }

            const auto masterPan = getMasterAutomation (AutomationParameter::Pan);

            if (! masterPan.empty())
            {
                std::vector<mixrecipe::PanAutomationPoint> points;
                points.reserve (masterPan.size());

                for (auto& point : masterPan)
                    points.push_back (
                        { point.timeSeconds,
                          juce::jlimit (mixrecipe::minPan, mixrecipe::maxPan,
                                        (double) point.value),
                          juce::jlimit (mixrecipe::minAutomationCurve,
                                        mixrecipe::maxAutomationCurve, (double) point.curve) });

                recipe.masterAutomation.pan = std::move (points);
            }
        }

        if (options.fullChains)
            recipe.pluginsExact = true;

        outJson = mixrecipe::toJson (recipe);
        return true;
    }

    bool Session::applyMixRecipeJsonToSession (const juce::String& recipeJson,
                                               juce::String& error, bool persist,
                                               juce::StringArray* warnings)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! mixrecipe::parseScene (recipeJson, getNumAudioTracks(), recipe, parseError))
        {
            error = lastError = parseError;
            return false;
        }

        PluginHost host (audio.engine());
        const auto outcome = mixrecipe::apply (*this, recipe, host, { persist });

        for (auto& warning : outcome.warnings)
            if (warnings != nullptr)
                warnings->add (warning);

        if (! outcome.ok)
        {
            error = lastError = outcome.errors.joinIntoString ("\n");
            return false;
        }

        clearLastError();
        return true;
    }

    bool Session::applyMixSceneToSession (int markerId, juce::String& error, bool persist,
                                          juce::StringArray* warnings)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        const auto recipeJson = getMixSceneRecipeJson (markerId);

        if (recipeJson.isEmpty())
        {
            error = lastError = "No mix scene for this region.";
            return false;
        }

        return applyMixRecipeJsonToSession (recipeJson, error, persist, warnings);
    }

    juce::String Session::markerAuditSignature() const
    {
        juce::String signature;
        const auto sampleRate = getMarkerSampleRate();

        for (auto& marker : getMarkers())
        {
            const auto startFrame = (juce::int64) std::llround (marker.startSeconds * sampleRate);
            const auto endFrame = marker.isRegion
                                      ? (juce::int64) std::llround (marker.endSeconds * sampleRate)
                                      : startFrame + 1;

            signature << marker.markerId << ':' << (marker.isRegion ? 'R' : 'P') << ':'
                      << startFrame << ':' << endFrame << ':' << marker.name << '\n';
        }

        return signature;
    }

    bool Session::writeStudioNotes()
    {
        if (studioProject == nullptr)
            return false;

        const auto& project = *studioProject;

        StudioProject::Notes notes;
        notes.studioVersion = RAW_RADIO_STUDIO_VERSION;
        notes.sourceKind = project.isRecordingSession() ? "recording-session" : "concert-project";
        notes.sourceRoot = project.getRoot().getFullPathName();
        notes.recordingFile = project.getRecordingJson().getRelativePathFrom (project.getRoot());
        notes.schemaVersion = project.getSchemaVersion();
        notes.slug = project.getSlug();
        notes.concert = project.getConcert();
        notes.createdAt = project.getCreatedAt();
        notes.status = project.getStatus();
        notes.sampleRate = project.getSampleRate();
        notes.channelCount = (int) project.getChannels().size();
        notes.warnings = project.getWarnings();

        for (auto& warning : studioWarnings)
            notes.warnings.addIfNotAlreadyThere (warning);

        for (auto& channel : project.getChannels())
        {
            juce::DynamicObject::Ptr object (new juce::DynamicObject());
            const auto trackIndex = findTrackIndexByChannel (channel.index);
            object->setProperty ("trackIndex", trackIndex >= 0 ? trackIndex
                                                               : findTrackIndexByRole (channel.role));
            object->setProperty ("channelIndex", channel.index);
            object->setProperty ("role", channel.role);
            object->setProperty ("name", channel.name);
            object->setProperty ("file", channel.file.getRelativePathFrom (project.getRoot()));
            notes.tracks.add (juce::var (object.get()));
        }

        // R2b-1: the Inputs/Tracks model is the audit copy of what the session
        // records from (enabled inputs, track bindings, arm).
        if (! inputTrackModel.isEmpty())
            notes.inputTrackModel = inputTrackModel.toVar();

        // R4b / FR-RTM-14: the routing matrix audit copy (sends + the preset that
        // produced them + a timestamp). Written for concert/recording sessions too —
        // the Edit stays the source of truth and the copy is never read back (D33).
        notes.routing = routingAuditVar();

        // C3: `markers` is the marker set OF THE EDIT (the source of truth, D33),
        // refreshed by every authoring action — not the import snapshot, which used
        // to make authored markup invisible to the audit copy. `importMarkers` keeps
        // the manifest's `edits.markers` as the pre-authoring record in its original
        // shape; the copy is written, never read back.
        notes.markers = markerAuditVar();
        notes.markersWrittenAt = utcNowIso8601();

        for (auto& marker : project.getMarkers())
        {
            juce::DynamicObject::Ptr object (new juce::DynamicObject());
            object->setProperty ("id", marker.id);
            object->setProperty ("kind", marker.kind);
            object->setProperty ("label", marker.label);
            object->setProperty ("startFrame", marker.startFrame);
            object->setProperty ("endFrame", marker.endFrame);
            object->setProperty ("startSeconds", marker.startSeconds (project.getSampleRate()));
            object->setProperty ("endSeconds", marker.isRegion()
                                                   ? marker.endSeconds (project.getSampleRate())
                                                   : marker.startSeconds (project.getSampleRate()));
            notes.importMarkers.add (juce::var (object.get()));
        }

        for (auto& group : linkGroups)
        {
            juce::DynamicObject::Ptr object (new juce::DynamicObject());
            object->setProperty ("id", group.id);
            object->setProperty ("kind", group.kind);

            juce::StringArray roles (group.roles);
            juce::Array<juce::var> roleList;

            for (auto& role : roles)
                roleList.add (role);
            object->setProperty ("roles", roleList);

            juce::Array<juce::var> indexList;
            for (auto trackIndex : group.trackIndices)
                indexList.add (trackIndex);
            object->setProperty ("trackIndices", indexList);

            object->setProperty ("leadRole", group.leadTrackIndex >= 0
                                                 ? getTrackName (group.leadTrackIndex)
                                                 : juce::String());
            notes.linkGroups.add (juce::var (object.get()));
        }

        juce::String error;

        if (! StudioProject::writeNotesFile (project.getStudioDirectory(), notes, error))
        {
            lastError = error;
            return false;
        }

        // M5: remember which marker set this file now audits (see writeMarkerAuditCopy).
        lastMarkerAuditSignature = markerAuditSignature();
        return true;
    }

    //==============================================================================
    void Session::reconfigureInputs()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        inputsConfigured = false;

        if (configureTracks())
            save();

        notifyChanged();
    }

    bool Session::isTrackInputChannelAvailable (int trackIndex) const
    {
        // RT-2b #2: ONE authoritative predicate - available == "no problem".
        // (It used to consult the transiently-rebuilt wave-device list and could
        // disagree with getTrackInputProblem.)
        return getTrackInputProblem (trackIndex).isEmpty();
    }

    juce::String Session::getTrackInputProblem (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr || ! isInputTrack (*track))
            return {};

        // RT-3 M1/M2: the per-track reason is computed once per configureTracks
        // from the SAME planner that places the tracks (occupancy aware), so the
        // predicate can never disagree with the applied layout. Absent => ok.
        const auto it = inputTrackProblems.find (trackIndex);
        return it != inputTrackProblems.end() ? it->second : juce::String();
    }

    int Session::getAppliedInputDeviceIndex (int trackIndex) const
    {
        if (edit == nullptr)
            return -1; // closed session: never report a stale index (review #4)

        const auto it = appliedTrackDevice.find (trackIndex);
        return it != appliedTrackDevice.end() ? it->second : -1;
    }

    juce::String Session::describeInputProblem (const rrs::TrackLayoutResult& r) const
    {
        switch (r.error)
        {
            case InputGroupingError::ChannelOffDevice:
            {
                const int channels = juce::jmax (0, audio.getNumActiveInputChannels());
                const auto inputsText = juce::String (channels) + " input"
                                      + (channels == 1 ? "" : "s");
                // Long long so a pathological channel index cannot overflow.
                const long long lo = (long long) r.conflictChannel + 1;
                const long long hi = lo + juce::jmax (0, r.need - 1);

                if (r.need == 2)
                    return "Input channels " + juce::String (lo) + "-" + juce::String (hi)
                         + " are not available: the current device has only " + inputsText + ".";

                return "Input channel " + juce::String (lo)
                     + " is not available: the current device has only " + inputsText + ".";
            }

            case InputGroupingError::ChannelOccupied:
            case InputGroupingError::OccupiedNeighbour:
            {
                const long long ch = (long long) r.conflictChannel + 1;
                juce::String owner;

                if (juce::isPositiveAndBelow (r.ownerTrackIndex, getNumAudioTracks()))
                    owner = " (track \"" + getTrackName (r.ownerTrackIndex) + "\")";

                return "Input channel " + juce::String (ch)
                     + " is already used by another track" + owner + ".";
            }

            case InputGroupingError::NoFreeChannel:
                return "No free input channel on the current device.";

            case InputGroupingError::NoDevice:
            case InputGroupingError::InvalidTrackIndex:
            case InputGroupingError::None:
            default:
                return {}; // no persistent problem to show
        }
    }

    //==============================================================================
    bool Session::setTrackArmed (int trackIndex, bool shouldBeArmed)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No track to arm.";
            return false;
        }

        // FR-CAP-31: disarming a channel during an active concert recording stops
        // its take file while the other channels keep growing. Re-arming (the
        // recorder's own restart path) stays allowed.
        if (isConcertChannelLocked() && ! shouldBeArmed)
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        // Epic 5: a MIDI/instrument track arms its MIDI input instead of a wave
        // input.
        if (isMidiTrack (*track))
            return armMidiTrack (trackIndex, shouldBeArmed);

        // Imported/backing tracks are playback-only: arming them would try to
        // bind them to a hardware input (and used to mutate them into input
        // tracks). Reject clearly instead.
        if (! isInputTrack (*track))
        {
            lastError = "Only input tracks can be armed for recording.";
            return false;
        }

        bool found = false;

        for (auto* instance : edit->getAllInputDevices())
        {
            if (te::isOnTargetTrack (*instance, *track, 0))
            {
                instance->setRecordingEnabled (track->itemID, shouldBeArmed);
                found = true;
            }
        }

        if (found)
        {
            if (auto* binding = modelBindingForEngineTrack (trackIndex))
                if (binding->armed != shouldBeArmed)
                {
                    binding->armed = shouldBeArmed;
                    storeInputTrackModelInEdit();
                    dbg ("model<-engine: track " + juce::String (binding->index)
                         + " armed " + juce::String (shouldBeArmed ? 1 : 0));
                }
        }

        if (! found)
        {
            // Prefer the concrete, stable reason (channel/pair off the device)
            // over the generic message, so the user knows WHY (RT-2b D1).
            const auto problem = getTrackInputProblem (trackIndex);

            if (problem.isNotEmpty())
                lastError = problem;
            else if (readTrackMapping (trackIndex).layout == InputLayout::None)
                lastError = "No input assigned. Assign an input to this track first.";
            else if (audio.getNumActiveInputChannels() <= 0)
                lastError = "No input device is open. Choose one in the Device panel.";
            else
                lastError = "The track has no input device assigned.";

            return false;
        }

        notifyChanged();
        return true;
    }

    bool Session::isTrackArmed (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return false;

        if (isMidiTrack (*track))
            return isMidiTrackArmed (trackIndex);

        for (auto* instance : edit->getAllInputDevices())
            if (te::isOnTargetTrack (*instance, *track, 0))
                if (instance->isRecordingEnabled (track->itemID))
                    return true;

        return false;
    }

    bool Session::isAnyTrackArmed() const
    {
        for (int index = 0; index < getNumAudioTracks(); ++index)
            if (isTrackArmed (index))
                return true;

        return false;
    }

    void Session::forceDeviceMonitorOff()
    {
        // The Tracktion DEVICE monitor is NEVER our monitoring path (owner decision
        // 2026-12-10 / spec 1.14.0): the routing MON bus is. There is deliberately no
        // "on" variant of this function — a caller cannot switch the device monitor on
        // by accident. Tracktion itself creates input devices monitoring ON, so this
        // covers EVERY wave input device, not only the ones the matrix references.
        // `setMonitorMode` early-returns when the mode is already off (cheap, and it
        // only restarts the transports when it really changes).
        auto& dm = audio.deviceManager();

        for (int i = 0; i < dm.getNumWaveInDevices(); ++i)
            if (auto* device = dm.getWaveInDevice (i))
                device->setMonitorMode (te::InputDevice::MonitorMode::off);
    }

    void Session::enforceDeviceMonitorOff()
    {
        // OWNER DECISION (2026-12-10): the Tracktion per-device monitor is NEVER our
        // monitoring path — the routing MON bus is. Tracktion re-creates wave input
        // devices with monitoring ON (`HostedAudioDeviceInterface::initialise` does it
        // explicitly; a device reload resets the property), so every device (re)build
        // must force it off again or an input would be heard TWICE as soon as a MON
        // cell is active. `setMonitorMode` early-returns when the mode is unchanged
        // (cheap), but it restarts the transports when it does change — so never call
        // this during a take (FR-RTM-13: a routing/monitor change must not stop one).
        if (edit == nullptr || isRecording() || modelTakeActive)
            return;

        forceDeviceMonitorOff();
    }

    bool Session::setMonitoringEnabled (bool shouldMonitor, bool confirmSpeakers)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        // SAFETY (P0): monitoring live mics into the computer's built-in speakers
        // is the feedback recipe (owner: "generated signal in the left speaker").
        // Block it unless the caller confirmed (the UI shows a dialog first).
        if (shouldMonitor && ! confirmSpeakers && audio.isBuiltInSpeakersOutput())
        {
            lastError = "Monitoring into the built-in speakers can feed back. "
                        "Connect headphones or an external interface, or confirm to "
                        "continue anyway.";
            monitoringEnabled = false;
            monitoringMode = MonitoringMode::console;
            refreshMonitorMix();
            notifyChanged();
            return false;
        }

        // Remember the preference so a later reconfigure/add-track respects it.
        monitoringEnabled = shouldMonitor;

        // ONE source of truth for the two surfaces (the Monitor button and the
        // Console/Studio selector): monitoring ON == Studio, OFF == Console. Only
        // the soft monitor changes - capture, meters and recording are unaffected.
        monitoringMode = shouldMonitor ? MonitoringMode::studio : MonitoringMode::console;
        storeMonitoringStateInEdit();

        // SAFETY (P0): monitoring + a boosted input is the feedback recipe. Refuse
        // to raise the monitor level above 0 dB unless the trim was confirmed
        // explicitly (the trim dialog already forces headphones).
        if (shouldMonitor)
        {
            for (auto& source : inputTrackModel.getInputs())
                if (source.trimDb > 0.01f)
                {
                    lastError = "Monitoring is blocked: input "
                              + juce::String (source.hardwareInput)
                              + " has a trim above 0 dB. Lower the trim (or confirm it) "
                                "before monitoring.";
                    monitoringEnabled = false;
                    monitoringMode = MonitoringMode::console;
                    refreshMonitorMix();
                    notifyChanged();
                    return false;
                }
        }

        // OWNER DECISION (2026-12-10): the routing MON bus (`monitorOn`, applied by
        // `refreshMonitorMix`) is the ONLY monitoring path in v1. Tracktion's
        // per-device monitor for inputs stays OFF whatever this button does, so
        // turning monitoring ON never calls `InputDevice::setMonitorMode` — and a
        // take is never restarted by the Monitor button (FR-RTM-13).
        //
        // Turning monitoring OFF still forces the device monitor off as an
        // idempotent safety net (a control surface / an older build's persisted
        // state could have left it on, which would double the input). That call
        // goes through `restartAllTransports`, so during a pass it is deferred
        // (`monitorApplyPending`); the MON-bus half below is immediate.
        if (isRecording() || modelTakeActive)
        {
            monitorApplyPending = monitorApplyPending || ! shouldMonitor;
        }
        else
        {
            enforceDeviceMonitorOff();
        }

        refreshMonitorMix();
        notifyChanged();
        return true;
    }

    bool Session::isMonitoringEnabled() const
    {
        // The INTENT is the source of truth (Monitor button / Console-Studio
        // selector). The device-level monitor mode is only HOW it is applied, and
        // probing it made the button/selector disagree with the session after a
        // device rebuild (owner bug: "monitoring off" still reported on).
        return monitoringEnabled;
    }

    void Session::play()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit != nullptr)
        {
            std::cerr << "[playback] play(): contextBefore="
                      << (int) edit->getTransport().isPlayContextActive()
                      << " shouldPlay=" << (int) edit->shouldPlay()
                      << " rendering=" << (int) edit->isRendering()
                      << " length=" << edit->getLength().inSeconds() << std::endl;

            // P2-1b: a Write-mode target with an existing curve is punched in at
            // play start; open the ONE pass transaction before the engine records.
            if (! isPlaying())
                beginAutomationPassForPlayStart();

            edit->getTransport().play (false);
            armPendingMasterAutoWriteGestures();

            std::cerr << "[playback] play(): playing=" << (int) edit->getTransport().isPlaying()
                      << " contextAfter=" << (int) edit->getTransport().isPlayContextActive()
                      << std::endl;
        }
    }

    void Session::pause()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (concertRecorder != nullptr && concertRecorder->isActive() && isRecording())
            concertUserStopped = true;

        if (edit != nullptr)
        {
            endRecordPassMutes();
            edit->getTransport().stop (false, false);

            // P2-2d follow-up (P2-2b m6): an offline render owns the Edit — a
            // transport stop raised by the render thread must not seal/save the pass.
            if (! edit->isRendering())
                finishAutomationPassAfterTransportStop (/*saveIfDirty*/ true);

            if (automationWriteSuspendedForRecording)
                restoreAutomationWriteAfterRecording();
        }
    }

    void Session::stop()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit == nullptr)
            return;

        if (concertRecorder != nullptr && concertRecorder->isActive() && isRecording())
            concertUserStopped = true;

        endRecordPassMutes();
        endMonitorGate();
        applyPendingMonitorChange();
        edit->getTransport().stop (false, false);

        // P2-1b: a transport stop punches out latch/write passes and seals the pass
        // (one save when anything was recorded). P2-2d: never finalize/during an
        // offline render (it owns the Edit and the timer finishes the pass later).
        if (! edit->isRendering())
            finishAutomationPassAfterTransportStop (/*saveIfDirty*/ true);

        if (automationWriteSuspendedForRecording)
            restoreAutomationWriteAfterRecording();

        // Item 4: re-apply a model change deferred during the take now that the
        // transport stopped (disarm/input edits must reach the engine).
        applyPendingModelChanges();

        // A routing save deferred during the take is written now that nothing rolls
        // (FR-RTM-13: the take itself is never disturbed, the edit is not lost).
        applyPendingRoutingSave();
        applyPendingTrackRenames();

        // Stop holds the playhead where it stopped (owner request): it does NOT
        // rewind. Returning to 0 is the job of the dedicated Go-to-start button
        // (`goToStart()`), so a take can be reviewed from its stop position and
        // the transport restarted from the top explicitly.
    }

    void Session::goToStart()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit != nullptr)
            edit->getTransport().setPosition (te::TimePosition());
    }

    //==============================================================================
    // Concert-master recording session (Epic 9, stage R2-A1)
    //
    // The studio writes one take per concert session: the engine's take files are
    // named by the installed `RecordingNamer` into `<root>/audiofiles/NN_<role>.wav`
    // and a `ConcertRecorder` keeps `record.json`/`journal.jsonl` in step. Nothing
    // here touches the audio thread; the namer runs on the message thread inside
    // `WaveInputDevice::prepareToRecordTarget`.
    void Session::installConcertRecordingNamer()
    {
        audio.behaviour().setRecordingNamer ([this] (te::Track& track, const juce::String& fileExtension) -> juce::File
        {
            if (concertRecorder == nullptr || ! concertRecorder->isActive() || edit == nullptr)
                return {};

            if (fileExtension.isNotEmpty() && ! fileExtension.equalsIgnoreCase (".wav"))
                return {};

            auto* audioTrack = dynamic_cast<te::AudioTrack*> (&track);

            if (audioTrack == nullptr || ! isInputTrack (*audioTrack))
                return {};

            const auto index = te::getAudioTracks (*edit).indexOf (audioTrack);

            if (index < 0)
                return {};

            // Track order == channel order: `beginConcertRecording` created exactly
            // one mono input track per channel. Every engine restart (graph
            // rebuild) writes a NEW segment file, so the take is never truncated.
            const int channelIndex = index + 1;
            const auto file = concertRecorder->segmentFileFor (channelIndex,
                                                               concertRecorder->getSegmentIndex());

            if (file == juce::File())
                return {};

            if (channelIndex == 1)
                std::cerr << "[record] take segment " << concertRecorder->getSegmentIndex()
                          << " -> " << file.getFileName().toStdString() << std::endl;

            concertRecorder->noteTakeFile (channelIndex, file);
            return file;
        });
    }

    void Session::removeConcertRecordingNamer()
    {
        // Back to the studio take namer (`<session>_<track>_Take_<n>.wav`; it is
        // a no-op while a concert recorder still owns the session).
        audio.behaviour().setRecordingNamer (nullptr);
        installStudioTakeNamer();
    }

    void Session::applyConcertRecordingFormat()
    {
        concertDeviceBitDepths.clear();

        auto& dm = audio.deviceManager();

        for (int i = 0; i < dm.getNumWaveInDevices(); ++i)
        {
            auto* device = dm.getWaveInDevice (i);

            if (device == nullptr)
                continue;

            const int previous = device->getBitDepth();

            if (previous == 24)
                continue;

            concertDeviceBitDepths.push_back ({ i, previous });
            device->setBitDepth (24);
        }
    }

    void Session::restoreConcertRecordingFormat()
    {
        auto& dm = audio.deviceManager();

        for (const auto& entry : concertDeviceBitDepths)
            if (entry.first < dm.getNumWaveInDevices())
                if (auto* device = dm.getWaveInDevice (entry.first))
                    if (device->getBitDepth() == 24)
                        device->setBitDepth (entry.second);

        concertDeviceBitDepths.clear();
    }

    bool Session::isConcertChannelLocked() const noexcept
    {
        return ! concertChannelSetupInProgress
            && concertguard::channelLockActive (concertRecorder != nullptr,
                                                concertRecorder != nullptr
                                                    && concertRecorder->isActive());
    }

    const char* Session::concertChannelLockedMessage() noexcept
    {
        return concertguard::channelLockedMessage;
    }

    bool Session::beginConcertRecording (const ConcertSessionRequest& requestIn)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        lastError.clear();

        if (isRecording())
        {
            lastError = "Stop the current take before starting a concert session.";
            return false;
        }

        if (! audio.hasActiveDevice() || audio.getNumActiveInputChannels() <= 0)
        {
            lastError = "Open an input device with at least one channel before "
                        "recording a concert session.";
            return false;
        }

        auto request = requestIn;

#if JUCE_MAC
        request.deviceBackend = "coreaudio";
#elif JUCE_LINUX
        request.deviceBackend = "alsa";
#else
        request.deviceBackend = "none";
#endif

        const auto deviceName = audio.getCurrentDeviceName();
        request.deviceName = deviceName.isNotEmpty() ? deviceName : juce::String ("Audio interface");
        request.deviceKind = deviceName.containsIgnoreCase ("XR18") ? juce::String ("XR18")
                                                                    : juce::String ("audio-interface");
        request.deviceId = deviceName;
        request.bufferFrames = audio.getCurrentBufferSize();
        request.sampleRate = juce::roundToInt (audio.getCurrentSampleRate());

        if (request.sampleRate <= 0)
            request.sampleRate = 48000;

        ConcertSessionPlan plan;
        juce::StringArray planWarnings;

        if (! ConcertSessionPlan::fromRequest (request, plan, lastError, planWarnings))
            return false;

        const int channels = (int) plan.getChannels().size();

        // FR-CAP-10/22: refuse before a single byte is written when the volume
        // cannot hold the take plus head-room. The measured value also seeds the HUD's
        // estimate baseline (it must not run `statvfs` while the take rolls).
        juce::int64 seedFreeBytes = -1;
        {
            juce::String spaceError;
            juce::int64 neededBytes = 0, reserveBytes = 0;
            const auto freeBytes = plan.getRoot().getBytesFreeOnVolume();

            if (! plan.checkFreeSpace (freeBytes, spaceError, neededBytes, reserveBytes))
            {
                lastError = spaceError;
                return false;
            }

            seedFreeBytes = freeBytes;
        }

        int highestInput = 0;

        for (auto& channel : plan.getChannels())
            highestInput = juce::jmax (highestInput, channel.hardwareInput);

        if (highestInput > audio.getNumActiveInputChannels()
            || channels > audio.getNumActiveInputChannels())
        {
            lastError = "The session needs device input " + juce::String (highestInput)
                      + " (" + juce::String (channels) + " channel(s)) but the open device "
                        "exposes only "
                      + juce::String (audio.getNumActiveInputChannels()) + " input(s).";
            return false;
        }

        // Replaces the current Edit: the caller has already cleared the
        // unsaved-changes prompt (UI) or is headless.
        endConcertRecording();

        const auto studioDirectory = plan.getRoot().getChildFile ("studio");

        if (! studioDirectory.createDirectory())
        {
            lastError = "Could not create the session's studio folder:\n"
                      + studioDirectory.getFullPathName();
            return false;
        }

        const auto studioEditFile = studioDirectory.getChildFile ("session.tracktionedit");

        if (! createOrOpenEdit (studioEditFile, false))
            return false;

        setMasterGainDb (0.0f);

        // B1: createOrOpenEdit() attached the meter client to the default track;
        // detach before deleting it (configureTracks() below re-attaches).
        detachMeters();

        // One mono input track per channel, in channel order. Track order IS the
        // channel identity (the namer maps track index -> channel index).
        for (auto* track : te::getAudioTracks (*edit))
            edit->deleteTrack (track);

        for (auto& channel : plan.getChannels())
        {
            auto track = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit),
                                                    nullptr, true);

            if (track == nullptr)
            {
                lastError = "Could not create the track for channel \"" + channel.role + "\".";
                detachMeters();
                resetAbSessionStateForEditReplacement();
                masterLimiterPlugin = nullptr;
                masterLoudnessPlugin = nullptr;
                masterAbPlugin = nullptr;
                edit.reset();
                return false;
            }

            track->setName (channel.role);

            // The session channel index (NN) is 1..N in selection order; the
            // hardware input stays the REAL device input (sparse selections keep
            // their mapping, cm reads `channels[].hardwareInput`).
            writeTrackMapping (*track, InputMapping { channel.hardwareInput - 1, 1, InputLayout::Mono });
            track->state.setProperty (idStudioChannel, channel.index, nullptr);
        }

        // Stereo pairs: track index == plan channel order - 1.
        concertPairs.clear();

        for (auto& pair : plan.getPairs())
        {
            int left = -1, right = -1;

            for (size_t i = 0; i < plan.getChannels().size(); ++i)
            {
                if (plan.getChannels()[i].hardwareInput == pair.first)
                    left = (int) plan.getChannels()[i].index - 1;

                if (plan.getChannels()[i].hardwareInput == pair.second)
                    right = (int) plan.getChannels()[i].index - 1;
            }

            if (left >= 0 && right >= 0 && left != right)
                concertPairs.push_back ({ juce::jmin (left, right), juce::jmax (left, right) });
        }

        inputsConfigured = false;
        configureTracks();

        // cm files are 24-bit int: force the depth for this take and restore the
        // user's setting when the session ends.
        applyConcertRecordingFormat();

        // The engine may still be building its wave-device list (asynchronous):
        // arming then fails on a perfectly healthy device, so a failure is NOT
        // fatal here - the timer retries and `record()` retries once more.
        concertArmPending = ! armConcertTracks();

        auto recorder = std::make_unique<ConcertRecorder> (plan);
        juce::String beginError;

        if (! recorder->begin (beginError))
        {
            lastError = beginError;
            restoreConcertRecordingFormat();
            return false;
        }

        for (auto& warning : planWarnings)
            addStudioWarning (warning);

        concertRecorder = std::move (recorder);
        concertSessionRoot = plan.getRoot();
        concertRequest = request;
        hasConcertRequest = true;

        // D1: seed the HUD's free-space baseline at the LAST point before the take is live.
        // `endConcertRecording()` resets the field and is called from `createOrOpenEdit` too
        // (which runs between the disk guard and here), so any earlier assignment is lost —
        // and the HUD would always see "unknown", never firing `LOW DISK`.
        concertFreeBytesAtStart = seedFreeBytes;
        concertUserStopped = false;
        concertTakeFinalized = false;
        concertTakeRolled = false;
        concertSettling = false;
        lastDeviceSignature = deviceSignature();
        deviceStableSinceMs = juce::Time::currentTimeMillis();
        concertSettleBytes = -1;
        concertSettleSinceMs = 0;
        clearStudioWarnings();

        installConcertRecordingNamer();

        // Concert = the performer is heard through the desk only: the studio never
        // soft-monitors it (monitor gate / console mode).
        setMonitoringMode (MonitoringMode::console);

        {
            // Internal setup under the FR-CAP-31 channel lock: the concert model
            // replaces the previous session's model and its tracks are built from
            // the plan here, before any operator edit is possible.
            struct SetupGuard
            {
                explicit SetupGuard (bool& flagRef) : flag (flagRef) { flag = true; }
                ~SetupGuard() { flag = false; }
                bool& flag;
            } setupGuard (concertChannelSetupInProgress);

            juce::StringArray roles;
            std::vector<int> hardwareInputs;

            for (auto& channel : plan.getChannels())
            {
                roles.add (channel.role);
                hardwareInputs.push_back (channel.hardwareInput > 0 ? channel.hardwareInput
                                                                    : channel.index);
            }

            adoptConcertInputModel (hardwareInputs, roles);

            if (! concertPairs.empty())
                applyConcertPairFolders();
        }

        // The audit copy (channels + pairs + routing) is written for a LIVE session too:
        // `studio/notes.json` must not be the one place with no routing record
        // (FR-RTM-14). Runs after `adoptConcertInputModel`, so the model is in it.
        writeConcertRecordingNotes();

        // FR-CAP-31: the plan's track setup is not a user edit. Seal and clear the
        // setup transactions so Cmd+Z / Undo — even after finalize, when the channel
        // lock is released — can never remove a concert rail (track index IS channel
        // index) or break the plan's mapping. User edits made afterwards stay undoable.
        edit->getUndoManager().clearUndoHistory();
        edit->getUndoManager().beginNewTransaction();

        save();
        notifyChanged();
        return true;
    }

    bool Session::retakeConcertRecording (juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();
        lastError.clear();

        if (! isConcertRecordingSession() || ! hasConcertRequest)
        {
            error = "This is not a live concert recording session.";
            lastError = error;
            return false;
        }

        if (isRecording())
        {
            error = "Stop the recording before starting a retake.";
            lastError = error;
            return false;
        }

        if (! concertTakeFinalized)
        {
            error = "The concert session has no finished take to replace.";
            lastError = error;
            return false;
        }

        // Every check runs BEFORE a single old file is touched: a refusal must leave
        // the finished take intact (device gone, disk too full, folder not writable).
        const auto storedRequest = concertRequest;
        const auto root = concertSessionRoot;

        if (! audio.hasActiveDevice() || audio.getNumActiveInputChannels() <= 0)
        {
            error = "Open an input device with at least one channel before "
                    "recording a concert session.";
            lastError = error;
            return false;
        }

        ConcertSessionPlan plan;
        juce::StringArray planWarnings;

        if (! ConcertSessionPlan::fromRequest (storedRequest, plan, error, planWarnings))
        {
            lastError = error;
            return false;
        }

        const int channels = (int) plan.getChannels().size();

        {
            juce::String spaceError;
            juce::int64 neededBytes = 0, reserveBytes = 0;
            const auto freeBytes = plan.getRoot().getBytesFreeOnVolume();

            if (! plan.checkFreeSpace (freeBytes, spaceError, neededBytes, reserveBytes))
            {
                error = spaceError;
                lastError = error;
                return false;
            }
        }

        int highestInput = 0;

        for (auto& channel : plan.getChannels())
            highestInput = juce::jmax (highestInput, channel.hardwareInput);

        if (highestInput > audio.getNumActiveInputChannels()
            || channels > audio.getNumActiveInputChannels())
        {
            error = "The session needs device input " + juce::String (highestInput)
                  + " (" + juce::String (channels) + " channel(s)) but the open device "
                    "exposes only "
                  + juce::String (audio.getNumActiveInputChannels()) + " input(s).";
            lastError = error;
            return false;
        }

        if (! root.isDirectory() || ! root.hasWriteAccess())
        {
            error = "The session folder is not writable:\n" + root.getFullPathName();
            lastError = error;
            return false;
        }

        // All checks passed. Tear the old take down and remove ONLY its own artifacts:
        //   record.json, journal.jsonl, the planned channel WAVs and audiofiles/.take/.
        // Unknown files in the root/audiofiles (sentinel/foreign files) are kept.
        if (edit != nullptr)
            edit->getTransport().stop (false, false);

        endConcertRecording();

        const auto audioDirectory = plan.getAudioDirectory();
        bool deleteFailed = false;

        auto removeOwned = [&deleteFailed] (const juce::File& file)
        {
            if (! file.exists())
                return;

            if (! file.deleteRecursively() && file.exists())
                deleteFailed = true;
        };

        removeOwned (plan.getRecordFile());
        removeOwned (plan.getJournalFile());

        for (auto& channel : plan.getChannels())
            removeOwned (audioDirectory.getChildFile (
                ConcertSessionPlan::fileNameForChannel (channel.index, channel.role)));

        removeOwned (audioDirectory.getChildFile (".take"));

        if (deleteFailed)
        {
            error = "Could not remove the previous take's files from:\n"
                  + root.getFullPathName();
            lastError = error;
            return false;
        }

        // Rebuild the session in the SAME folder (new Edit, no clips, cursor 0,
        // tracks/roles/arming/console monitoring, fresh record.json/journal).
        if (! beginConcertRecording (storedRequest))
        {
            error = lastError.isNotEmpty() ? lastError : "Could not prepare the concert retake.";
            return false;
        }

        setPositionSeconds (0.0);
        return true;
    }

    juce::String Session::deviceSignature() const
    {
        auto& dm = audio.deviceManager();

        juce::String signature;
        signature << audio.getNumActiveInputChannels()
                  << '/' << dm.getNumWaveInDevices()
                  << '/' << dm.getNumMidiInDevices()
                  << '/' << dm.getNumMidiOutDevices()
                  << '/' << (int) audio.getCurrentSampleRate()
                  << '/' << audio.getCurrentBufferSize();
        return signature;
    }

    void Session::logConcertDeviceChange (const juce::String& previous,
                                          const juce::String& current) const
    {
        std::cerr << "[record] context rebuild: devices " << previous.toStdString()
                  << " -> " << current.toStdString() << std::endl;
    }

    bool Session::isConcertRecordingReady() const noexcept
    {
        if (concertRecorder == nullptr || concertArmPending || ! inputsConfigured)
            return false;

        if (audio.getCurrentSampleRate() <= 0.0 || audio.getNumActiveInputChannels() <= 0)
            return false;

        // Tracktion builds the wave-device list asynchronously AFTER the device is
        // open; recording with an empty list guarantees a mid-take rebuild.
        if (audio.deviceManager().getNumWaveInDevices() <= 0)
            return false;

        // The device/MIDI list must have been quiet for a moment: Tracktion's
        // asynchronous MIDI scan re-initialises the device list, and any reload
        // during a take discards it.
        constexpr juce::int64 stableForMs = 1500;
        const auto now = juce::Time::currentTimeMillis();
        return deviceStableSinceMs > 0 && now - deviceStableSinceMs >= stableForMs;
    }

    int Session::getConcertPairPartner (int trackIndex) const noexcept
    {
        for (auto& pair : concertPairs)
        {
            if (pair.first == trackIndex)
                return pair.second;

            if (pair.second == trackIndex)
                return pair.first;
        }

        return -1;
    }

    bool Session::isConcertPairLeader (int trackIndex) const noexcept
    {
        for (auto& pair : concertPairs)
            if (pair.first == trackIndex)
                return true;

        return false;
    }

    bool Session::applyConcertPairFolders()
    {
        if (edit == nullptr || concertPairs.empty())
            return false;

        auto audioTracks = te::getAudioTracks (*edit);
        bool created = false;

        for (auto& pair : concertPairs)
        {
            if (pair.first < 0 || pair.second >= audioTracks.size())
                continue;

            auto* left = audioTracks[pair.first];
            auto* right = audioTracks[pair.second];

            if (left == nullptr || right == nullptr)
                continue;

            // One submix folder per pair: both mono tracks live inside it, so an
            // insert on the pair is not duplicated per channel.
            auto folder = edit->insertNewFolderTrack (te::TrackInsertPoint (left, nullptr),
                                                      nullptr, /*asSubmix=*/true);

            if (folder == nullptr)
                continue;

            folder->setName ("pair " + left->getName() + " + " + right->getName());
            folder->state.setProperty (juce::Identifier ("rrsConcertPair"), true, nullptr);

            edit->moveTrack (te::Track::Ptr (left), te::TrackInsertPoint (folder.get(), nullptr));
            edit->moveTrack (te::Track::Ptr (right), te::TrackInsertPoint (folder.get(), left));
            created = true;
        }

        if (created)
            notifyChanged();

        return created;
    }

    bool Session::writeConcertRecordingNotes()
    {
        // Target directory: `<root>/studio` while the take is running, else the edit's
        // own `studio/` folder (a finished recording keeps its notes next to the take).
        juce::File studioDir;

        if (concertSessionRoot != juce::File())
            studioDir = concertSessionRoot.getChildFile ("studio");
        else if (editFile != juce::File()
                 && editFile.getParentDirectory().getFileName() == "studio")
            studioDir = editFile.getParentDirectory();

        if (studioDir == juce::File())
            return false;

        // Only a recording-session layout is ours: an ordinary studio session has its
        // own take sidecar writer (`writeStudioTakeNotes`).
        const bool looksLikeRecordingSession =
            concertRecorder != nullptr || ! concertPairs.empty()
            || studioDir.getParentDirectory().getChildFile ("record.json").existsAsFile();

        if (! looksLikeRecordingSession)
            return false;

        if (! studioDir.createDirectory())
            return false;

        // D33: `notes.json` is an AUDIT copy — written, never read as state. MERGE with
        // whatever is already there, so a routing edit does not erase blocks another
        // writer owns (markers/track map from an import, pairs written earlier). The
        // merge is at the SCHEMA level too: the raw JSON is the base and only the keys
        // this writer owns are overwritten, so an unknown top-level key (e.g. a take
        // sidecar's `session`) survives instead of being dropped by a typed round-trip.
        StudioProject::Notes notes;
        juce::String readError;
        const auto notesFile = studioDir.getChildFile ("notes.json");
        const bool sidecarExisted = notesFile.existsAsFile();
        auto merged = juce::JSON::parse (notesFile);

        const bool typedRead = StudioProject::readNotesFile (studioDir, notes, readError);

        // A file that EXISTS but could not be read (broken JSON, a foreign/older
        // `version`, not a Notes object at all) may still hold data this writer cannot
        // reproduce — markers, an imported track map. It is preserved as
        // `notes.json.bak.<UTC>` and the caller is told; its unreadable data blocks are
        // carried over instead of being replaced by the empty typed values. A MISSING
        // file is simply created: that is the normal first write of a session.
        const bool keepUnreadDataBlocks = sidecarExisted && ! typedRead;

        if (keepUnreadDataBlocks)
        {
            backupAuditSidecar (notesFile);

            addStudioWarning (
                "studio/notes.json could not be read (" + readError
                + "); it was backed up and rewritten from the current session.");
        }

        if (merged.getDynamicObject() == nullptr)
            merged = notes.toVar();   // nothing valid on disk: start from a fresh object

        notes.studioVersion = RAW_RADIO_STUDIO_VERSION;
        notes.sourceKind = "recording-session";
        notes.sourceRoot = studioDir.getParentDirectory().getFullPathName();
        notes.recordingFile = "record.json";

        // R4b / FR-RTM-14: the routing audit block (sends + preset + timestamp). This
        // is the case that had NO record at all: `studioProject` is null for a live
        // concert recording, so the take-sidecar writer (which refuses concert
        // sessions) never ran and the routing vanished with the session.
        notes.routing = routingAuditVar();

        // C3: `markers` is the marker set OF THE EDIT (authored markup included) —
        // this writer owns it now. An `importMarkers` snapshot on disk belongs to the
        // import and is carried over untouched (a live session has no import snapshot
        // to reproduce); see the merge below.
        notes.markers = markerAuditVar();
        notes.markersWrittenAt = utcNowIso8601();

        // An EMPTY model means "this session has not adopted one yet", so an existing
        // `inputTrackModel` in the file (written by an earlier import / an earlier state)
        // is deliberately LEFT ALONE: the audit copy must never lose a block because a
        // transient live state has no model.
        if (! inputTrackModel.isEmpty())
            notes.inputTrackModel = inputTrackModel.toVar();

        // Robust channel count: one model track per cm channel. The old
        // `concertPairs.size() * 2` is wrong as soon as pairs and channels disagree
        // (pairs are a stereo VIEW, the channel list is the session), e.g. after
        // finalize when the plan is gone but the pairs remain.
        const int channels = concertRecorder != nullptr
                                 ? (int) concertRecorder->getPlan().getChannels().size()
                                 : (int) inputTrackModel.getTracks().size();

        if (channels > 0)
            notes.channelCount = channels;

        // The channel map, when the plan is known (a live session). FILLS `tracks` only
        // when the file has none: an import's map stays authoritative. Skipped entirely
        // when an existing sidecar could not be read — we do not know what its map was,
        // so it is carried over rather than replaced (see `keepUnreadDataBlocks`).
        if (! keepUnreadDataBlocks && concertRecorder != nullptr && notes.tracks.isEmpty())
        {
            for (auto& channel : concertRecorder->getPlan().getChannels())
            {
                auto* object = new juce::DynamicObject();
                object->setProperty ("trackIndex", channel.index - 1);
                object->setProperty ("channelIndex", channel.index);
                object->setProperty ("role", channel.role);
                object->setProperty ("name", channel.name.isNotEmpty() ? channel.name
                                                                      : channel.role);
                object->setProperty ("file",
                                     "audiofiles/"
                                         + ConcertSessionPlan::fileNameForChannel (channel.index,
                                                                                  channel.role));
                notes.tracks.add (juce::var (object));
            }
        }

        if (! concertPairs.empty())
        {
            // This writer owns the `pair_*` groups of a live session; any other group
            // (e.g. one restored by an import) is preserved.
            juce::Array<juce::var> kept;

            for (auto& entry : notes.linkGroups)
            {
                auto* object = entry.getDynamicObject();
                const auto id = object != nullptr ? object->getProperty ("id").toString()
                                                  : juce::String();

                if (! id.startsWith ("pair_"))
                    kept.add (entry);
            }

            notes.linkGroups = kept;

            for (auto& pair : concertPairs)
            {
                const auto leftRole = getTrackName (pair.first);
                const auto rightRole = getTrackName (pair.second);

                auto* group = new juce::DynamicObject();
                group->setProperty ("id", "pair_" + leftRole);
                group->setProperty ("kind", "stereo_pair");
                group->setProperty ("leadRole", leftRole);

                juce::Array<juce::var> roles;
                roles.add (leftRole);
                roles.add (rightRole);
                group->setProperty ("roles", juce::var (roles));

                juce::Array<juce::var> indices;
                indices.add (pair.first);
                indices.add (pair.second);
                group->setProperty ("trackIndices", juce::var (indices));

                notes.linkGroups.add (juce::var (group));
            }
        }

        // Write the merged object (typed blocks refreshed, unknown keys preserved).
        //
        // A FAILED typed read means we have no data for `tracks`/`markers`/`linkGroups`:
        // writing the (empty) typed values would erase what the file still holds, so an
        // empty array never overwrites those data blocks in that case.
        for (auto& warning : studioWarnings)
            notes.warnings.addIfNotAlreadyThere (warning);

        auto fresh = notes.toVar();

        auto isEmptyArray = [] (const juce::var& value)
        {
            if (auto* array = value.getArray())
                return array->isEmpty();

            return false;
        };

        if (auto* target = merged.getDynamicObject())
        {
            if (auto* source = fresh.getDynamicObject())
            {
                for (auto& property : source->getProperties())
                {
                    const auto name = property.name.toString();
                    const bool isDataBlock = name == "tracks" || name == "importMarkers"
                                          || name == "linkGroups";

                    if (keepUnreadDataBlocks && isDataBlock && isEmptyArray (property.value))
                        continue;

                    target->setProperty (property.name, property.value);
                }
            }
        }

        if (! notesFile.replaceWithText (juce::JSON::toString (merged, false)))
        {
            lastError = "Could not write the studio sidecar:\n" + notesFile.getFullPathName();
            return false;
        }

        // M5: remember which marker set this file now audits (see writeMarkerAuditCopy).
        lastMarkerAuditSignature = markerAuditSignature();
        return true;
    }

    void Session::backupAuditSidecar (const juce::File& file)
    {
        if (! file.existsAsFile())
            return;

        // `notes.json.bak.<UTC>` — the same shape/policy as the project's `.m3u` backups:
        // an incompatible sidecar is preserved (never silently replaced) and the newest 5
        // copies are kept.
        const auto stamp = juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S");
        const auto backup = file.getSiblingFile (file.getFileName() + ".bak." + stamp);

        if (! file.copyFileTo (backup))
        {
            dbg ("notes: could not back " + file.getFileName() + " up to "
                 + backup.getFileName());
            return;
        }

        juce::Array<juce::File> backups;
        file.getParentDirectory().findChildFiles (backups, juce::File::findFiles, false,
                                                  file.getFileName() + ".bak.*");

        // UTC timestamps sort lexicographically; oldest first.
        std::sort (backups.begin(), backups.end(),
                   [] (const juce::File& a, const juce::File& b)
                   { return a.getFileName() < b.getFileName(); });

        for (int i = 0; i < backups.size() - 5; ++i)
            backups.getReference (i).deleteFile();
    }

    bool Session::armConcertTracks()
    {
        if (edit == nullptr)
            return false;

        for (int i = 0; i < getNumAudioTracks(); ++i)
            if (! setTrackArmed (i, true))
            {
                const auto problem = getTrackInputProblem (i);
                lastError = "Could not arm \"" + getTrackName (i) + "\": "
                          + (problem.isNotEmpty() ? problem
                                                  : juce::String ("no input device assigned yet."));
                return false;
            }

        clearLastError();
        return true;
    }

    void Session::pollConcertRecording()
    {
        if (concertRecorder == nullptr || concertRecorder->isFinalized())
            return;

        concertRecorder->tick();

        if (! concertRecorder->isActive())
            return;

        // FR-CAP-28: a prepared session (Open) whose take has NOT begun yet must not
        // be finalized as failed when the device disappears: it stays prepared and
        // waits for the device; Record works once the device is back. Only a take
        // that really rolled reacts to the loss below.
        const bool concertTakeBegun = isRecording() || concertTakeRolled
                                      || concertRecorder->hasTakeStarted()
                                      || concertRecorder->hasTakeFiles();
        const bool concertDeviceGone = ! audio.hasActiveDevice()
                                       || audio.getCurrentSampleRate() <= 0.0
                                       || audio.deviceManager().getNumWaveInDevices() <= 0;

        if (! concertTakeBegun)
        {
            deviceGoneSinceMs = 0;

            // A device change drops the engine's arm flags. Remember to re-arm the
            // prepared channels once the device is back, so Record works right away.
            if (concertDeviceGone)
                concertArmPending = true;
        }

        // FR-CAP-20/21: the audio device disappeared (unplugged, driver dropped,
        // sample rate gone). Stop and finalize immediately - never keep a "take"
        // that would silently record nothing.
        // FR-CAP-20/21. A graph rebuild keeps the wave-device list alive (the
        // restart path handles it); a LOST device empties it (and/or the audio
        // device itself is closed). Require the condition to persist for a moment
        // so a one-tick blip during a rebuild is not mistaken for a loss.
        if (concertTakeBegun && ! concertUserStopped && ! concertTakeFinalized
            && concertRecorder->isActive())
        {
            const auto nowMs = juce::Time::currentTimeMillis();

            if (! concertDeviceGone)
            {
                deviceGoneSinceMs = 0;
            }
            else
            {
                if (deviceGoneSinceMs == 0)
                    deviceGoneSinceMs = nowMs;

                if (nowMs - deviceGoneSinceMs < 250)
                    return;     // give the engine a tick to come back
            }
        }

        if (concertTakeBegun && ! concertUserStopped && ! concertTakeFinalized
            && concertRecorder->isActive() && concertDeviceGone)
        {
            deviceGoneSinceMs = 0;
            concertRecorder->noteDeviceLost ("audio-device-disappeared");
            concertRecorder->flushAndSync();

            if (edit != nullptr)
                edit->getTransport().stop (false, false);

            if (! concertRecorder->finalize (concertRecorder->getPlan().getSynchronousHashes()))
                addStudioWarning ("The concert manifest could not be finalized: "
                                                     + concertRecorder->getLastError());

            for (auto& warning : concertRecorder->getWarnings())
                addStudioWarning (warning);

            concertTakeFinalized = true;
            concertSettling = false;
            concertRestartPending = false;
            removeConcertRecordingNamer();
            restoreConcertRecordingFormat();
            notifyChanged();
            return;
        }

        if (isRecording())
        {
            concertTakeRolled = true;
            concertSettling = false;
            return;
        }

        // The engine discards the running recording (and unlinks its file) on any
        // playback-graph/device-list rebuild. The recorder preserved the segment
        // through its hard-link twin; restart the capture into a new segment
        // instead of ending the take. A deliberate Stop/Pause does NOT restart.
        if (concertRestartPending
            || (concertRecorder->segmentLost() && ! concertUserStopped && ! concertTakeFinalized))
        {
            if (! concertUserStopped && ! concertTakeFinalized && restartConcertTake())
                return;

            addStudioWarning (
                "The take could not be restarted after the audio device was rebuilt.");
            concertSettling = false;
        }

        // A take shorter than one timer tick may stop before `isRecording()` was
        // ever seen true: the take files prove it rolled.
        if (! concertTakeRolled && concertRecorder->hasTakeFiles())
            concertTakeRolled = true;

        // Not rolling: finalize once the engine has closed the take files. The
        // stop is asynchronous (Tracktion's RecordStopper), so wait for the byte
        // count to settle instead of trusting `isRecording() == false` alone.
        if (! concertTakeRolled)
            return;

        const auto now = juce::Time::currentTimeMillis();
        const auto bytes = concertRecorder->getTotalBytes();

        if (! concertSettling)
        {
            concertSettling = true;
            concertSettleSinceMs = now;
            concertSettleBytes = bytes;
            concertSettleBytesAtMs = now;
            return;
        }

        if (bytes != concertSettleBytes)
        {
            concertSettleBytes = bytes;
            concertSettleBytesAtMs = now;
            return;
        }

        const bool settled = now - concertSettleBytesAtMs >= 400;
        const bool timedOut = now - concertSettleSinceMs >= 5000;

        if (! settled && ! timedOut)
            return;

        // A headless run exits right after this, so the digests must be there when
        // `record.json` is written; the GUI keeps the background pass (it must not
        // hash gigabytes on the message thread).
        const bool synchronousHashes = concertRecorder->getPlan().getSynchronousHashes();

        if (! concertRecorder->finalize (synchronousHashes))
            addStudioWarning ("The concert manifest could not be finalized: "
                                                 + concertRecorder->getLastError());

        for (auto& warning : concertRecorder->getWarnings())
            addStudioWarning (warning);

        if (concertRecorder->wasInterrupted())
            addStudioWarning (
                "The engine rebuilt the audio context during the take; the recording was "
                "restarted and the lost part is reported in the journal (take.gap).");

        // R2-A3d: the engine's clips still point at the take segments, which the
        // assembly just deleted. Re-point them at the canonical files so the
        // studio edit plays back after the take.
        {
            std::vector<StudioProject::Channel> canonical;

            for (auto& channel : concertRecorder->getPlan().getChannels())
            {
                StudioProject::Channel entry;
                entry.index = channel.index;
                entry.role = channel.role;
                entry.name = channel.name;
                entry.file = concertRecorder->getPlan().fileForChannel (channel.index);
                canonical.push_back (entry);
            }

            remapConcertClipsToCanonical (canonical);
        }

        concertTakeFinalized = true;
        concertSettling = false;
        removeConcertRecordingNamer();
        restoreConcertRecordingFormat();
        notifyChanged();
    }

    bool Session::restartConcertTake()
    {
        if (concertRecorder == nullptr || edit == nullptr)
            return false;

        const auto now = juce::Time::currentTimeMillis();

        if (! concertRestartPending)
        {
            constexpr int maxSegments = 200;

            if (concertRecorder->getSegmentIndex() >= maxSegments)
                return false;

            // `beginSegment` records the restart and resets the per-segment state.
            concertRecorder->beginSegment (concertRecorder->getSegmentIndex() + 1);

            concertRestartPending = true;
            concertRestartDeadlineMs = now + 15000;

            std::cerr << "[record] take lost at " << concertRecorder->getTakeFrames()
                      << " frames; restarting into segment "
                      << concertRecorder->getSegmentIndex() << std::endl;

            edit->getTransport().stop (false, false);

            // The device list was rebuilt: re-apply the layout, then re-arm.
            inputsConfigured = false;
            configureTracks();
        }

        if (now > concertRestartDeadlineMs)
        {
            std::cerr << "[record] take restart timed out; finalizing what was recorded" << std::endl;
            concertRestartPending = false;
            return false;
        }

        // Do not roll again while the engine is still rebuilding its device list:
        // the fresh recording would be discarded immediately (which loses the
        // segment before the recorder can protect it).
        if (! isConcertRecordingReady())
            return true;

        if (! armConcertTracks())
        {
            // The engine may need another tick to recreate the input instances.
            concertArmPending = true;
            std::cerr << "[record] take restart deferred (tracks not armable: "
                      << lastError.toStdString() << ")" << std::endl;
            return true;
        }

        concertRestartPending = false;
        concertArmPending = false;
        concertTakeRolled = false;
        concertSettling = false;

        // `allowRecordingIfNoInputsArmed` is required after a rebuild: the
        // recreated input instances are not "recording" yet, and the engine would
        // otherwise silently refuse to roll (it only shows a UI warning).
        suspendAutomationWriteForRecording();
        edit->getTransport().record (false, /*allowRecordingIfNoInputsArmed=*/true);
        if (! isRecording())
            restoreAutomationWriteAfterRecording();

        if (! isRecording())
        {
            std::cerr << "[record] take restart deferred (transport did not roll)" << std::endl;
            return true;
        }

        std::cerr << "[record] take restarted (segment "
                  << concertRecorder->getSegmentIndex() << ")" << std::endl;
        return true;
    }

    void Session::endConcertRecording()
    {
        if (concertRecorder != nullptr)
        {
            if (concertRecorder->isActive())
            {
                if (edit != nullptr)
                    edit->getTransport().stop (false, false);

                concertRecorder->finalize (false);

                for (auto& warning : concertRecorder->getWarnings())
                    addStudioWarning (warning);
            }

            concertRecorder.reset();
        }

        removeConcertRecordingNamer();
        restoreConcertRecordingFormat();

        // MIDI is restored by the caller AFTER the Edit is gone: re-enabling a
        // MIDI device rebuilds the playback context, which deadlocks while the
        // meters/edit are being torn down.
        concertSessionRoot = juce::File();
        concertRequest = ConcertSessionRequest();
        hasConcertRequest = false;
        concertPairs.clear();
        concertFreeBytesAtStart = -1;
        concertUserStopped = false;
        concertTakeFinalized = false;
        concertTakeRolled = false;
        concertArmPending = false;
        lastDeviceSignature.clear();
        deviceStableSinceMs = 0;
        concertSettling = false;
        concertSettleBytes = -1;
        concertSettleBytesAtMs = 0;
        concertSettleSinceMs = 0;
    }

    //==============================================================================
    // Timeline position / seek (Epic 4 groundwork: a clickable timeline).
    double Session::getPositionSeconds() const
    {
        return edit != nullptr ? edit->getTransport().getPosition().inSeconds() : 0.0;
    }

    void Session::setPositionSeconds (double seconds)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit == nullptr)
            return;

        edit->getTransport().setPosition (te::TimePosition::fromSeconds (juce::jmax (0.0, seconds)));
    }

    //==============================================================================
    // Offline-render transport preservation.
    //
    // Root cause of the "audio dies after an export" bug: `EditRenderer::render`
    // (used by WavExport and by RenderQueue/stems) constructs
    // `Edit::ScopedRenderStatus (edit, false)`. That constructor calls
    // `transport.freePlaybackContext()`, and because `shouldReallocateOnDestruction`
    // is false it never rebuilds the context afterwards. The playback context owns
    // the live `EditPlaybackContext` (output graph + input-device instances), so
    // freeing it silences monitoring and playback and nothing reallocates it until
    // the app is restarted. WavExport runs its render on a background thread, so it
    // cannot safely reallocate on the render thread; the app instead captures this
    // snapshot on the message thread before the render and restores it from the
    // (message-thread) completion callback.
    Session::OfflineRenderTransportState Session::captureTransportForOfflineRender() const
    {
        OfflineRenderTransportState state;

        if (edit == nullptr)
            return state;

        const auto& transport = edit->getTransport();
        state.edit = edit.get();
        state.contextWasAllocated = transport.isPlayContextActive();
        state.wasPlaying = transport.isPlaying();
        state.wasRecording = transport.isRecording();
        state.positionSeconds = transport.getPosition().inSeconds();
        return state;
    }

    void Session::restoreTransportAfterOfflineRender (const OfflineRenderTransportState& state)
    {
        if (edit == nullptr || state.edit != edit.get())
            return;

        auto& transport = edit->getTransport();

        // Restore the playhead first so the rebuilt graph starts from where the
        // engineer left it, then rebuild the live playback context. Reallocating
        // the context also re-creates the input-device instances, restoring input
        // monitoring - the part that stayed dead until a restart before this fix.
        transport.setPosition (te::TimePosition::fromSeconds (juce::jmax (0.0, state.positionSeconds)));
        transport.ensureContextAllocated();

        // Resume what was running. `ensureContextAllocated` rebuilds the graph but
        // does not roll the transport, so the play/record flag has to be re-asserted
        // (it was cleared by `freePlaybackContext()` -> `clearPlayingFlags()`).
        if (state.wasRecording)
        {
            suspendAutomationWriteForRecording();
            transport.record (false);
        }
        else if (state.wasPlaying)
        {
            // P2-1b: if playback was stopped while the offline render tore the
            // context down, the pass opened before the render belongs to that stop —
            // seal it first, then open a fresh pass for the resumed roll so the
            // engine's Write punch-in can never write outside an "Automation pass".
            if (automationPass.active && ! isPlaying())
                finishAutomationPassAfterTransportStop (/*saveIfDirty*/ true);

            beginAutomationPassForPlayStart();
            transport.play (false);
            armPendingMasterAutoWriteGestures();
        }

        edit->restartPlayback();
    }

    double Session::getTimelineLengthSeconds() const
    {
        if (edit == nullptr)
            return minimumTimelineSeconds;

        // Cover the material, the playhead (so seeking past the last clip stays
        // visible) and a small floor so an empty edit still has a ruler.
        return juce::jmax (minimumTimelineSeconds,
                           edit->getLength().inSeconds(),
                           getPositionSeconds());
    }

    //==============================================================================
    // Loop range and loop playback (Epic 8 phase 5a, E8-5.1)
    bool Session::rejectLoopStateMutation (const juce::String& action, juce::String& error)
    {
        if (rejectAbMeasurementMutation (action, &error))
            return true;

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return true;
        }

        // A take rolling / its pass still open: changing loop state would either
        // cut the take (Tracktion stops recording on a `looping` change) or change
        // the engine's record rules mid-pass.
        if (isRecording() || recordPassActive || modelTakeActive)
        {
            error = lastError = "Cannot change loop range or loop playback while recording. Stop the take first.";
            return true;
        }

        // A concert RECORDING session's channel plan owns the transport (the
        // recorded channels must all stay the same length, FR-CAP-31). Loop state
        // is not offered there; an ordinary concert studio session (playback/mix)
        // may use loop playback like any other.
        if (isConcertRecordingSession())
        {
            error = lastError = "Loop range and loop playback are not available in a concert recording session.";
            return true;
        }

        return false;
    }

    bool Session::setLoopRange (double startSeconds, double endSeconds, juce::String& error)
    {
        error.clear();

        if (rejectLoopStateMutation ("change the loop range", error))
            return false;

        if (! looprange::isFinite (startSeconds) || ! looprange::isFinite (endSeconds))
        {
            error = lastError = "The loop range must be finite.";
            return false;
        }

        const auto maxEnd = getTimelineLengthSeconds();
        const auto range = looprange::clampToTimeline (startSeconds, endSeconds, maxEnd);

        if (! looprange::isValid (range, maxEnd))
        {
            error = lastError = "The loop range must be inside the timeline.";
            return false;
        }

        // Tracktion stores the loop points in the Edit's TRANSPORT state (not the
        // undo manager) and clamps to its own maximum, so the range persists with
        // the session without becoming an undo step. The CachedValue write has
        // `um=nullptr` and does NOT mark the Edit dirty — mark it here so the
        // autosave, quit guard and save paths actually see the new range.
        const auto before = getLoopRange();
        edit->getTransport().setLoopRange (te::TimeRange::between (
            te::TimePosition::fromSeconds (range.start),
            te::TimePosition::fromSeconds (range.end)));
        const auto after = getLoopRange();

        if (std::abs (after.start - before.start) > 1.0e-9
            || std::abs (after.end - before.end) > 1.0e-9)
            edit->markAsChanged();

        clearLastError();
        notifyChanged();
        return true;
    }

    bool Session::clearLoopRange (juce::String& error)
    {
        error.clear();

        if (rejectLoopStateMutation ("change the loop range", error))
            return false;

        auto& transport = edit->getTransport();
        const auto before = getLoopRange();
        const bool wasLooping = (bool) transport.looping;
        const bool wasPunch = (bool) edit->recordingPunchInOut;

        transport.setLoopRange (te::TimeRange::between (te::TimePosition(), te::TimePosition()));

        if (wasLooping)
            transport.looping = false;

        // Epic 8 phase 5c: the punch window IS the loop range — clearing the
        // range disarms punch with it (R2).
        if (wasPunch)
            edit->recordingPunchInOut = false;

        if (wasLooping || wasPunch
            || std::abs (before.start) > 1.0e-9 || std::abs (before.end) > 1.0e-9)
            edit->markAsChanged();

        clearLastError();
        notifyChanged();
        return true;
    }

    looprange::LoopRange Session::getLoopRange() const
    {
        if (edit == nullptr)
            return {};

        const auto stored = edit->getTransport().getLoopRange();
        const auto a = stored.getStart().inSeconds();
        const auto b = stored.getEnd().inSeconds();

        // `TimeRange::between` keeps the two positions as given; order them here so
        // the model always reports `start <= end` even for an engine-set range.
        return { juce::jmin (a, b), juce::jmax (a, b) };
    }

    bool Session::hasLoopRange() const
    {
        return edit != nullptr && looprange::isUsable (getLoopRange());
    }

    bool Session::setLoopEnabled (bool enabled, juce::String& error)
    {
        error.clear();

        if (rejectLoopStateMutation ("change loop playback", error))
            return false;

        if (enabled && ! hasLoopRange())
        {
            error = lastError = "Set a loop range first.";
            return false;
        }

        // Epic 8 phase 5c: loop playback and punch are mutually exclusive (R2).
        if (enabled && isPunchInOutEnabled())
        {
            error = lastError = "Disarm punch in/out before turning loop playback on.";
            return false;
        }

        auto& transport = edit->getTransport();

        if ((bool) transport.looping != enabled)
        {
            // `looping` is persisted in the Edit's TRANSPORT state (same as the
            // range), so the change is a real edit: mark it dirty (no undo).
            transport.looping = enabled;
            edit->markAsChanged();
        }

        clearLastError();
        notifyChanged();
        return true;
    }

    bool Session::isLoopEnabled() const
    {
        return edit != nullptr && (bool) edit->getTransport().looping;
    }

    bool Session::rejectPunchStateMutation (const juce::String& action, juce::String& error)
    {
        if (rejectAbMeasurementMutation (action, &error))
            return true;

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return true;
        }

        if (isRecording() || recordPassActive || modelTakeActive)
        {
            error = lastError = "Cannot change punch in/out while recording. Stop the take first.";
            return true;
        }

        if (isConcertRecordingSession())
        {
            error = lastError = "Punch in/out is not available in a concert recording session.";
            return true;
        }

        return false;
    }

    bool Session::setPunchInOutEnabled (bool enabled, juce::String& error)
    {
        error.clear();

        if (rejectPunchStateMutation ("change punch in/out", error))
            return false;

        if (enabled)
        {
            if (! hasLoopRange())
            {
                error = lastError = "Set a punch range first.";
                return false;
            }

            // R3: minimum punch window 1.0 s (the engine's own punch-out threshold
            // is 0.5 s — see `punch::minWindowSeconds`).
            if (! punch::punchWindowUsable (getLoopRange(), punch::minWindowSeconds))
            {
                error = lastError = "The punch range must be at least 1 second long.";
                return false;
            }
        }

        auto& transport = edit->getTransport();
        bool changed = false;

        // R2: arming punch turns loop playback off (mutual exclusion).
        if (enabled && (bool) transport.looping)
        {
            transport.looping = false;
            changed = true;
        }

        if ((bool) edit->recordingPunchInOut != enabled)
        {
            // The flag lives in the Edit's TRANSPORT state (CachedValue with
            // `um=nullptr`, like the loop points): mark the Edit dirty ourselves
            // so autosave/save see it; no undo step.
            edit->recordingPunchInOut = enabled;
            changed = true;
        }

        if (changed)
            edit->markAsChanged();

        clearLastError();
        notifyChanged();
        return true;
    }

    bool Session::isPunchInOutEnabled() const
    {
        return edit != nullptr && (bool) edit->recordingPunchInOut;
    }

    juce::String Session::describeEngineRecordRefusal() const
    {
        if (edit == nullptr)
            return "The audio engine refused to start recording.";

        const auto& transport = edit->getTransport();

        // Same order and wording as Tracktion's `TransportControl::performRecord`:
        // the loop length is checked before the loop/punch conflict.
        //
        // NOTE (E8-5b): with `Session::record()` refusing while loop playback is
        // active (decision A: loop recording deferred), these looping branches are
        // no longer reachable through `record()`; they are kept as a defensive,
        // engine-faithful diagnostic mirror (so `describeEngineRecordRefusal()`
        // still reports what Tracktion itself would refuse for a given state).
        if ((bool) transport.looping)
        {
            if (transport.getLoopRange().getLength().inSeconds() < 2.0)
                return "To record in loop mode, the length of loop must be greater than 2 seconds.";

            if ((bool) edit->recordingPunchInOut)
                return "Recording can be done in either loop mode or punch in/out mode, but not both at the same time!";
        }

        return "The audio engine refused to start recording.";
    }

    //==============================================================================
    // Region selection (FR-EXP-2)
    void Session::setSelectionSeconds (double startSeconds, double endSeconds)
    {
        const auto a = juce::jmax (0.0, startSeconds);
        const auto b = juce::jmax (0.0, endSeconds);

        selectionStartSeconds = juce::jmin (a, b);
        selectionEndSeconds   = juce::jmax (a, b);

        if (selectionEndSeconds <= selectionStartSeconds)
            clearSelection();
    }

    void Session::clearSelection()
    {
        selectionStartSeconds = 0.0;
        selectionEndSeconds   = 0.0;
    }

    //==============================================================================
    // Arrangement clip editing (Epic 4 - FR-ED-1/2/3/6)
    namespace
    {
        /** Minimum clip length after a trim/split, so a clip can never collapse
            to zero samples (which the engine would reject or render oddly). */
        constexpr double minClipSeconds = 1.0e-3;
    }

    te::Clip* Session::clipAt (int trackIndex, int clipIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr || clipIndex < 0)
            return nullptr;

        auto clips = track->getClips();

        if (clipIndex >= clips.size())
            return nullptr;

        return clips[clipIndex];
    }

    te::AudioClipBase* Session::audioClipAt (int trackIndex, int clipIndex) const
    {
        return dynamic_cast<te::AudioClipBase*> (clipAt (trackIndex, clipIndex));
    }

    void Session::afterClipEdit()
    {
        if (edit == nullptr)
            return;

        // A clip edit changes the graph; rebuild it, persist, and notify the UI.
        commitStructural();
    }

    std::vector<Session::ClipInfo> Session::getClips (int trackIndex) const
    {
        std::vector<ClipInfo> infos;
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return infos;

        const auto clips = track->getClips();
        infos.reserve ((size_t) clips.size());

        for (int i = 0; i < clips.size(); ++i)
        {
            ClipInfo info;
            info.trackIndex = trackIndex;
            info.clipIndex = i;

            if (fillClipInfo (*clips[i], info))
                infos.push_back (std::move (info));
        }

        std::sort (infos.begin(), infos.end(),
                   [] (const ClipInfo& a, const ClipInfo& b)
                   {
                       if (a.startSeconds < b.startSeconds)
                           return true;

                       if (b.startSeconds < a.startSeconds)
                           return false;

                       return a.clipIndex < b.clipIndex;
                   });

        return infos;
    }

    bool Session::fillClipInfo (te::Clip& clip, ClipInfo& info) const
    {
        const auto pos = clip.getPosition();

        info.name = clip.getName();
        info.startSeconds = pos.time.getStart().inSeconds();
        info.endSeconds = pos.time.getEnd().inSeconds();
        info.lengthSeconds = pos.time.getLength().inSeconds();
        info.offsetSeconds = pos.offset.inSeconds();
        // Native engine looping, or a fallback timeline loop: both must report
        // as looping so the UI toggle offers "disable" (and does not keep
        // accumulating copies).
        info.isLooping = clip.isLooping()
                         || clip.state.hasProperty (idLoopCount)
                         || clip.state.hasProperty (idLoopSource);
        info.isMuted = clip.isMuted();

        if (auto* audioClip = dynamic_cast<te::AudioClipBase*> (&clip))
        {
            info.isWave = true;
            info.fadeInSeconds = audioClip->getFadeIn().inSeconds();
            info.fadeOutSeconds = audioClip->getFadeOut().inSeconds();
            info.gainDb = audioClip->getGainDB();
            info.pan = audioClip->getPan();
            info.pitchSemitones = audioClip->getPitchChange();
        }

        // Epic 8 phase 2: expose the source file so the UI can draw a waveform
        // (the live recording file during takes, the original file otherwise).
        if (auto* wave = dynamic_cast<te::WaveAudioClip*> (&clip))
            info.sourceFile = wave->getOriginalFile();

        return true;
    }

    bool Session::getClipInfo (int trackIndex, int clipIndex, ClipInfo& info) const
    {
        auto* clip = clipAt (trackIndex, clipIndex);

        if (clip == nullptr)
            return false;

        info = ClipInfo();
        info.trackIndex = trackIndex;
        info.clipIndex = clipIndex;
        return fillClipInfo (*clip, info);
    }

    void Session::clampLiveTakeToPunchWindow (double& startSeconds, double& endSeconds) const
    {
        if (! isPunchInOutEnabled())
            return;

        const auto range = getLoopRange();

        if (! looprange::isUsable (range))
            return;

        startSeconds = juce::jmax (startSeconds, range.start);
        endSeconds = juce::jmin (endSeconds, range.end);
        endSeconds = juce::jmax (startSeconds, endSeconds);
    }

    Session::ActiveTake Session::getActiveTake() const
    {
        ActiveTake take;

        if (edit == nullptr || ! isRecording())
            return take;

        double earliestStart = 0.0;

        for (auto* instance : edit->getAllInputDevices())
        {
            if (instance == nullptr)
                continue;

            for (auto target : instance->getTargets())
            {
                if (! instance->isRecording (target))
                    continue;

                // Same rule as `getLiveRecordingClip`: a context without a file yet is
                // not a take, so a window freeze can never start a frame early.
                const auto file = instance->getRecordingFile (target);

                if (file == juce::File())
                    continue;

                auto start = juce::jmax (0.0, instance->getPunchInTime (target).inSeconds());
                auto head = juce::jmax (start, getPositionSeconds());

                // Epic 8 phase 5c: the same punch-window clamp as `getLiveRecordingClip`.
                clampLiveTakeToPunchWindow (start, head);

                if (! take.active)
                {
                    take.active = true;
                    take.file = file;
                    earliestStart = start;
                    take.startSeconds = start;
                    take.endSeconds = head;
                    continue;
                }

                // The EARLIEST take drives the window (and provides its identity); the
                // latest head drives the page advance.
                if (start < earliestStart)
                {
                    earliestStart = start;
                    take.file = file;
                }

                take.startSeconds = juce::jmin (take.startSeconds, start);
                take.endSeconds = juce::jmax (take.endSeconds, head);
            }
        }

        return take;
    }

    std::optional<Session::ClipInfo> Session::getLiveRecordingClip (int trackIndex) const
    {
        if (edit == nullptr)
            return std::nullopt;

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return std::nullopt;

        for (auto* instance : edit->getAllInputDevices())
        {
            if (instance == nullptr || ! instance->isRecording (track->itemID))
                continue;

            const auto file = instance->getRecordingFile (track->itemID);

            if (file == juce::File())
                return std::nullopt;

            ClipInfo info;
            info.trackIndex = trackIndex;
            info.clipIndex = -1;   // no clip in the Edit yet - that is the whole point
            info.isWave = true;
            info.sourceFile = file;

            // The punch-in time is what `WaveInputDevice::applyLastRecording` stamps
            // on the real clip at stop (and it already falls back to the transport
            // start when there is no punch range), so the synthetic take and the
            // eventual real clip share their left edge.
            auto startSeconds = instance->getPunchInTime (track->itemID).inSeconds();
            auto endSeconds = getPositionSeconds();

            // Epic 8 phase 5c: with punch armed the engine's punch-in time is
            // `loopStart - 0.5` (the pre-roll) while the real clip is cut to
            // `[max(punchIn, loopStart), loopEnd]` — show the same geometry live.
            clampLiveTakeToPunchWindow (startSeconds, endSeconds);

            info.startSeconds = juce::jmax (0.0, startSeconds);
            info.endSeconds = juce::jmax (info.startSeconds, endSeconds);
            info.lengthSeconds = info.endSeconds - info.startSeconds;
            info.offsetSeconds = 0.0;

            return info;
        }

        return std::nullopt;
    }

    bool Session::moveClip (int trackIndex, int clipIndex, double newStartSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = clipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr)
            return false;

        edit->getUndoManager().beginNewTransaction ("Move clip");
        // A move keeps the clip's length and content: preserveSync=false leaves
        // the source offset untouched, keepLength=true moves both edges.
        clip->setStart (te::TimePosition::fromSeconds (juce::jmax (0.0, newStartSeconds)),
                        false, true);
        afterClipEdit();
        return true;
    }

    bool Session::trimClipStart (int trackIndex, int clipIndex, double newStartSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = clipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr)
            return false;

        const auto pos = clip->getPosition();
        const auto start = pos.time.getStart().inSeconds();
        const auto end = pos.time.getEnd().inSeconds();
        const auto target = juce::jmax (0.0, newStartSeconds);

        if (target >= end - minClipSeconds || std::abs (target - start) < 1.0e-9)
            return false;

        edit->getUndoManager().beginNewTransaction ("Trim clip start");
        // preserveSync=true: the source content stays stationary in time, so the
        // edge reveals/hides audio instead of sliding it (offset follows the edge).
        clip->setStart (te::TimePosition::fromSeconds (target), true, false);
        afterClipEdit();
        return true;
    }

    bool Session::trimClipEnd (int trackIndex, int clipIndex, double newEndSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = clipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr)
            return false;

        const auto pos = clip->getPosition();
        const auto start = pos.time.getStart().inSeconds();
        const auto end = pos.time.getEnd().inSeconds();
        const auto target = newEndSeconds;

        if (target <= start + minClipSeconds || std::abs (target - end) < 1.0e-9)
            return false;

        edit->getUndoManager().beginNewTransaction ("Trim clip end");
        // preserveSync=true keeps the source content stationary.
        clip->setEnd (te::TimePosition::fromSeconds (target), true);
        afterClipEdit();
        return true;
    }

    bool Session::splitClip (int trackIndex, int clipIndex, double timeSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);
        te::Clip::Ptr original (clipAt (trackIndex, clipIndex));

        if (edit == nullptr || track == nullptr || original == nullptr)
            return false;

        const auto pos = original->getPosition();
        const auto start = pos.time.getStart().inSeconds();
        const auto end = pos.time.getEnd().inSeconds();

        if (timeSeconds <= start + minClipSeconds || timeSeconds >= end - minClipSeconds)
            return false;

        edit->getUndoManager().beginNewTransaction ("Split clip");

        // Insert a copy at the original position (it keeps the original's
        // settings), then trim the left clip's end and the copy's start so they
        // meet at the split point with the same source content.
        auto* copy = te::insertClipCopy (*track, te::ClipCopy::fromClip (*original)
                                                   .withNewItemID (*edit));

        if (copy == nullptr)
            return false;

        copy->setStart (te::TimePosition::fromSeconds (timeSeconds), true, false);
        original->setEnd (te::TimePosition::fromSeconds (timeSeconds), true);

        afterClipEdit();
        return true;
    }

    int Session::duplicateClip (int trackIndex, int clipIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return -1;
        auto* track = getTrack (trackIndex);
        te::Clip::Ptr original (clipAt (trackIndex, clipIndex));

        if (edit == nullptr || track == nullptr || original == nullptr)
            return -1;

        const auto newStart = original->getPosition().time.getEnd();

        edit->getUndoManager().beginNewTransaction ("Duplicate clip");

        auto* copy = te::insertClipCopy (*track, te::ClipCopy::fromClip (*original)
                                                   .withNewItemID (*edit));

        if (copy == nullptr)
            return -1;

        // Place the copy immediately after the original (pure move, keep length).
        copy->setStart (newStart, false, true);

        afterClipEdit();

        const auto clips = track->getClips();

        for (int i = 0; i < clips.size(); ++i)
            if (clips[i] == copy)
                return i;

        return -1;
    }

    bool Session::deleteClip (int trackIndex, int clipIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = clipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr)
            return false;

        // C3: an in-window editor on this clip's plugin must not outlive the clip.
        releaseEmbeddedEditorIfOwnedByClip (clip->itemID);

        edit->getUndoManager().beginNewTransaction ("Delete clip");
        clip->removeFromParent();
        afterClipEdit();
        return true;
    }

    bool Session::setClipLoop (int trackIndex, int clipIndex, int numLoops)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);
        te::Clip::Ptr original (clipAt (trackIndex, clipIndex));

        if (edit == nullptr || track == nullptr || original == nullptr)
            return false;

        if (auto* audioClip = dynamic_cast<te::AudioClipBase*> (original.get()))
        {
            // Native looping when the source carries loop information (beat
            // markers/tempo); otherwise fall through to timeline repetition.
            // `numLoops <= 1` disables the loop (the UI passes 0 to toggle off).
            if (audioClip->canLoop())
            {
                if (numLoops <= 1)
                {
                    if (! audioClip->isLooping())
                        return true; // Already off - no empty undo transaction.

                    edit->getUndoManager().beginNewTransaction ("Loop clip");
                    audioClip->disableLooping();
                }
                else
                {
                    edit->getUndoManager().beginNewTransaction ("Loop clip");
                    audioClip->setNumberOfLoops (numLoops);
                }

                afterClipEdit();
                return true;
            }
        }

        // No loop metadata: repeat the clip on the timeline `numLoops` times.
        // Find the loop's root first: the selected clip may itself be one of the
        // generated copies, in which case the operation belongs to its original.
        auto* root = original.get();

        if (root->state.hasProperty (idLoopSource))
        {
            const auto sourceId = root->state.getProperty (idLoopSource).toString();

            for (auto* candidate : track->getClips())
                if (candidate->itemID.toString() == sourceId)
                {
                    root = candidate;
                    break;
                }
        }

        if (numLoops <= 1)
        {
            // Disable: remove every generated copy of this loop and clear the
            // original's marker. Idempotent when already off (no transaction).
            juce::Array<te::Clip*> copies;
            const auto rootId = root->itemID.toString();

            for (auto* candidate : track->getClips())
                if (candidate != root
                    && candidate->state.getProperty (idLoopSource).toString() == rootId)
                    copies.add (candidate);

            if (copies.isEmpty() && ! root->state.hasProperty (idLoopCount))
                return true; // Nothing to repeat.

            edit->getUndoManager().beginNewTransaction ("Loop clip");

            for (auto* copy : copies)
            {
                releaseEmbeddedEditorIfOwnedByClip (copy->itemID);
                copy->removeFromParent();
            }

            root->state.removeProperty (idLoopCount, &edit->getUndoManager());

            afterClipEdit();
            return true;
        }

        edit->getUndoManager().beginNewTransaction ("Loop clip");

        const auto rootId = root->itemID.toString();
        const auto rootName = root->getName();

        // Drop copies from a previous fallback loop first: `numLoops` is the
        // exact total, so re-enabling without an intervening off must not
        // accumulate another round of copies.
        {
            juce::Array<te::Clip*> staleCopies;

            for (auto* candidate : track->getClips())
                if (candidate != root
                    && candidate->state.getProperty (idLoopSource).toString() == rootId)
                    staleCopies.add (candidate);

            for (auto* copy : staleCopies)
            {
                releaseEmbeddedEditorIfOwnedByClip (copy->itemID);
                copy->removeFromParent();
            }
        }

        auto nextStart = root->getPosition().time.getEnd();
        const auto length = root->getPosition().time.getLength();

        for (int i = 1; i < numLoops; ++i)
        {
            auto* copy = te::insertClipCopy (*track, te::ClipCopy::fromClip (*root)
                                                       .withNewItemID (*edit));

            if (copy == nullptr)
                return false;

            copy->setStart (nextStart, false, true);
            copy->setName (rootName + " (loop " + juce::String (i + 1) + ")");
            copy->state.setProperty (idLoopSource, rootId, &edit->getUndoManager());
            nextStart = nextStart + length;
        }

        // Mark the original last, *after* the copies were taken from its state,
        // so idLoopCount does not leak into the copies (they identify the loop
        // through idLoopSource).
        root->state.setProperty (idLoopCount, numLoops, &edit->getUndoManager());

        afterClipEdit();
        return true;
    }

    bool Session::setClipMuted (int trackIndex, int clipIndex, bool shouldMute)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = clipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr)
            return false;

        edit->getUndoManager().beginNewTransaction (shouldMute ? "Mute clip" : "Unmute clip");
        clip->setMuted (shouldMute);
        afterClipEdit();
        return true;
    }

    //==============================================================================
    // P1-1 clip edits (v3 clipEdits[]): gain / pan / source offset / pitch.
    float Session::getClipGainDb (int trackIndex, int clipIndex) const
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        return clip != nullptr ? clip->getGainDB() : 0.0f;
    }

    bool Session::setClipGainDb (int trackIndex, int clipIndex, float db, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = audioClipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr || ! std::isfinite (db))
            return false;

        const auto clamped = juce::jlimit (-60.0f, 12.0f, db);

        if (std::abs (clip->getGainDB() - clamped) < 1.0e-5f)
            return true;

        edit->getUndoManager().beginNewTransaction ("Clip gain");
        clip->setGainDB (clamped);

        if (persist)
            afterClipEdit();
        else if (isWriteSuppressed())
            notifyChanged();
        else
        {
            if (edit != nullptr)
                edit->restartPlayback();

            notifyChanged();
        }

        return true;
    }

    float Session::getClipPan (int trackIndex, int clipIndex) const
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        return clip != nullptr ? clip->getPan() : 0.0f;
    }

    bool Session::setClipPan (int trackIndex, int clipIndex, float panValue, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = audioClipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr || ! std::isfinite (panValue))
            return false;

        const auto clamped = juce::jlimit (-1.0f, 1.0f, panValue);

        if (std::abs (clip->getPan() - clamped) < 1.0e-5f)
            return true;

        edit->getUndoManager().beginNewTransaction ("Clip pan");
        clip->setPan (clamped);

        if (persist)
            afterClipEdit();
        else if (isWriteSuppressed())
            notifyChanged();
        else
        {
            if (edit != nullptr)
                edit->restartPlayback();

            notifyChanged();
        }

        return true;
    }

    double Session::getClipOffsetSeconds (int trackIndex, int clipIndex) const
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        return clip != nullptr ? clip->getPosition().offset.inSeconds() : 0.0;
    }

    bool Session::setClipOffsetSeconds (int trackIndex, int clipIndex, double seconds,
                                        bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = audioClipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr || ! std::isfinite (seconds))
            return false;

        const auto clamped = juce::jmax (0.0, seconds);

        if (std::abs (clip->getPosition().offset.inSeconds() - clamped) < 1.0e-9)
            return true;

        edit->getUndoManager().beginNewTransaction ("Clip offset");
        clip->setOffset (te::TimeDuration::fromSeconds (clamped));

        if (persist)
            afterClipEdit();
        else if (isWriteSuppressed())
            notifyChanged();
        else
        {
            if (edit != nullptr)
                edit->restartPlayback();

            notifyChanged();
        }

        return true;
    }

    float Session::getClipPitchSemitones (int trackIndex, int clipIndex) const
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        return clip != nullptr ? clip->getPitchChange() : 0.0f;
    }

    bool Session::setClipPitchSemitones (int trackIndex, int clipIndex, float semitones,
                                         bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* clip = audioClipAt (trackIndex, clipIndex);

        if (edit == nullptr || clip == nullptr || ! std::isfinite (semitones))
            return false;

        const auto clamped = juce::jlimit (-24.0f, 24.0f, semitones);

        if (std::abs (clip->getPitchChange() - clamped) < 1.0e-5f)
            return true;

        edit->getUndoManager().beginNewTransaction ("Clip pitch");
        clip->setPitchChange (clamped);

        if (persist)
            afterClipEdit();
        else if (isWriteSuppressed())
            notifyChanged();
        else
        {
            if (edit != nullptr)
                edit->restartPlayback();

            notifyChanged();
        }

        return true;
    }

    bool Session::setClipFadeIn (int trackIndex, int clipIndex, double seconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* audioClip = audioClipAt (trackIndex, clipIndex);

        if (edit == nullptr || audioClip == nullptr || seconds < 0.0)
            return false;

        edit->getUndoManager().beginNewTransaction ("Clip fade in");
        audioClip->setFadeIn (te::TimeDuration::fromSeconds (seconds));
        afterClipEdit();
        return true;
    }

    bool Session::setClipFadeOut (int trackIndex, int clipIndex, double seconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* audioClip = audioClipAt (trackIndex, clipIndex);

        if (edit == nullptr || audioClip == nullptr || seconds < 0.0)
            return false;

        edit->getUndoManager().beginNewTransaction ("Clip fade out");
        audioClip->setFadeOut (te::TimeDuration::fromSeconds (seconds));
        afterClipEdit();
        return true;
    }

    double Session::getClipFadeIn (int trackIndex, int clipIndex) const
    {
        if (auto* audioClip = audioClipAt (trackIndex, clipIndex))
            return audioClip->getFadeIn().inSeconds();

        return 0.0;
    }

    double Session::getClipFadeOut (int trackIndex, int clipIndex) const
    {
        if (auto* audioClip = audioClipAt (trackIndex, clipIndex))
            return audioClip->getFadeOut().inSeconds();

        return 0.0;
    }

    bool Session::crossfadeClipWithNext (int trackIndex, int clipIndex, double seconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);
        te::Clip::Ptr left (clipAt (trackIndex, clipIndex));

        if (edit == nullptr || track == nullptr || left == nullptr
            || ! (seconds > minClipSeconds))
            return false;

        auto* leftAudio = dynamic_cast<te::AudioClipBase*> (left.get());

        if (leftAudio == nullptr)
            return false;

        // Nearest clip to the right on the same track.
        const auto leftStart = left->getPosition().time.getStart().inSeconds();
        te::Clip* right = nullptr;

        for (auto* candidate : track->getClips())
        {
            if (candidate == left.get())
                continue;

            const auto candidateStart = candidate->getPosition().time.getStart().inSeconds();

            if (candidateStart < leftStart - 1.0e-9)
                continue;

            if (right == nullptr
                || candidateStart < right->getPosition().time.getStart().inSeconds())
                right = candidate;
        }

        if (right == nullptr)
        {
            lastError = "No adjacent clip to the right to crossfade with.";
            return false;
        }

        auto* rightAudio = dynamic_cast<te::AudioClipBase*> (right);

        if (rightAudio == nullptr)
            return false;

        const auto junction = right->getPosition().time.getStart();

        edit->getUndoManager().beginNewTransaction ("Crossfade clips");

        // Extend the left clip so the two overlap by `seconds`, then apply
        // complementary equal-power (convex) fades across the overlap.
        left->setEnd (junction + te::TimeDuration::fromSeconds (seconds), true);
        leftAudio->setFadeOutType (te::AudioFadeCurve::convex);
        rightAudio->setFadeInType (te::AudioFadeCurve::convex);
        leftAudio->setFadeOut (te::TimeDuration::fromSeconds (seconds));
        rightAudio->setFadeIn (te::TimeDuration::fromSeconds (seconds));

        afterClipEdit();
        return true;
    }

    //==============================================================================
    // Comping (FR-ED-4): assemble a master take on a new track, non-destructively.
    int Session::compTakes (int sourceTrackIndex,
                            const juce::Array<int>& takeClipIndices,
                            const juce::Array<double>& boundariesSeconds,
                            const juce::Array<int>& chosenTakes)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return -1;
        if (edit == nullptr || takeClipIndices.isEmpty() || chosenTakes.isEmpty())
            return -1;

        if (boundariesSeconds.size() != chosenTakes.size() - 1)
        {
            lastError = "A comp needs exactly one fewer boundary than chosen takes.";
            return -1;
        }

        if (getTrack (sourceTrackIndex) == nullptr)
        {
            lastError = "No such take track.";
            return -1;
        }

        // Resolve the takes and find the span they cover.
        std::vector<te::Clip::Ptr> takes ((size_t) takeClipIndices.size());
        double spanStart = std::numeric_limits<double>::max();
        double spanEnd = std::numeric_limits<double>::lowest();

        for (int i = 0; i < takeClipIndices.size(); ++i)
        {
            te::Clip::Ptr clip (clipAt (sourceTrackIndex, takeClipIndices[i]));

            if (clip == nullptr)
            {
                lastError = "Comp take not found.";
                return -1;
            }

            const auto pos = clip->getPosition();
            spanStart = juce::jmin (spanStart, pos.time.getStart().inSeconds());
            spanEnd = juce::jmax (spanEnd, pos.time.getEnd().inSeconds());
            takes[(size_t) i] = clip;
        }

        for (auto t : chosenTakes)
            if (t < 0 || t >= takeClipIndices.size())
            {
                lastError = "Comp chose a take that does not exist.";
                return -1;
            }

        double previous = spanStart;

        for (auto boundary : boundariesSeconds)
        {
            if (! (boundary > previous && boundary < spanEnd))
            {
                lastError = "Comp boundaries must be ascending and inside the takes.";
                return -1;
            }

            previous = boundary;
        }

        edit->getUndoManager().beginNewTransaction ("Comp takes");

        auto compTrack = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit),
                                                    nullptr, true);

        if (compTrack == nullptr)
        {
            lastError = "Could not create the comp track.";
            return -1;
        }

        compTrack->setName ("Comp");

        const int numRegions = chosenTakes.size();

        for (int region = 0; region < numRegions; ++region)
        {
            const auto regionStart = (region == 0) ? spanStart
                                                   : boundariesSeconds[region - 1];
            const auto regionEnd = (region == numRegions - 1) ? spanEnd
                                                              : boundariesSeconds[region];

            te::Clip& anchor = *takes[(size_t) chosenTakes[region]];

            // Trimmed copy referencing the take's original file: the take and its
            // file are never touched (non-destructive).
            auto* segment = te::insertClipCopy (*compTrack,
                                                te::ClipCopy::fromClip (anchor)
                                                    .withNewItemID (*edit));

            if (segment == nullptr)
            {
                lastError = "Could not insert a comp segment.";
                return -1;
            }

            segment->setStart (te::TimePosition::fromSeconds (regionStart), true, false);
            segment->setEnd (te::TimePosition::fromSeconds (regionEnd), true);
            segment->setName (anchor.getName() + " comp");
        }

        afterClipEdit();

        const auto tracks = te::getAudioTracks (*edit);

        for (int i = 0; i < tracks.size(); ++i)
            if (tracks[i] == compTrack.get())
                return i;

        return -1;
    }

    int Session::getClipTakeCount (int trackIndex, int clipIndex) const
    {
        if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clipAt (trackIndex, clipIndex)))
            return wave->getNumTakes (true);

        return 0;
    }

    juce::StringArray Session::getClipTakeDescriptions (int trackIndex, int clipIndex) const
    {
        if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clipAt (trackIndex, clipIndex)))
            return wave->getTakeDescriptions();

        return {};
    }

    //==============================================================================
    // Time-stretch (FR-ED-5): render the clip's visible region to a new file.
    bool Session::stretchClipToDuration (int trackIndex, int clipIndex, double targetSeconds,
                                         double semitones)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);
        te::Clip::Ptr clip (clipAt (trackIndex, clipIndex));

        if (edit == nullptr || track == nullptr || clip == nullptr)
            return false;

        auto* wave = dynamic_cast<te::WaveAudioClip*> (clip.get());

        if (wave == nullptr)
        {
            lastError = "Only wave clips can be time-stretched.";
            return false;
        }

        if (! std::isfinite (targetSeconds) || targetSeconds <= minClipSeconds)
        {
            lastError = "The target duration must be positive.";
            return false;
        }

        const auto originalFile = wave->getOriginalFile();

        if (! originalFile.existsAsFile())
        {
            lastError = "The clip's source file is missing: " + originalFile.getFullPathName();
            return false;
        }

        const auto clipInfo = [&]
        {
            ClipInfo i;
            getClipInfo (trackIndex, clipIndex, i);
            return i;
        }();

        // Read the visible region of the source file.
        auto& readManager = edit->engine.getAudioFileFormatManager().readFormatManager;
        std::unique_ptr<juce::AudioFormatReader> reader (readManager.createReaderFor (originalFile));

        if (reader == nullptr || reader->lengthInSamples <= 0)
        {
            lastError = "Could not read the clip's source file.";
            return false;
        }

        const auto fileSampleRate = reader->sampleRate;
        const auto numChannels = (int) reader->numChannels;
        const auto startSample = (juce::int64) std::llround (clipInfo.offsetSeconds * fileSampleRate);
        const auto available = reader->lengthInSamples - startSample;

        if (startSample < 0 || available <= 0 || numChannels <= 0)
        {
            lastError = "The clip region is empty.";
            return false;
        }

        auto regionSamples = (juce::int64) std::llround (clipInfo.lengthSeconds * fileSampleRate);
        regionSamples = juce::jlimit ((juce::int64) 1, available, regionSamples);

        juce::AudioBuffer<float> region (numChannels, (int) regionSamples);
        region.clear();

        if (! reader->read (&region, 0, (int) regionSamples, startSample, true, true))
        {
            lastError = "Could not read the clip region.";
            return false;
        }

        const auto stretched = TimeStretch::stretchToDuration (region, fileSampleRate,
                                                               targetSeconds, semitones);

        if (! stretched.ok)
        {
            lastError = stretched.error;
            return false;
        }

        // Write the result next to the session, under Processed/.
        auto outputDir = editFile != juce::File()
                             ? editFile.getParentDirectory().getChildFile ("Processed")
                             : juce::File::getSpecialLocation (juce::File::tempDirectory)
                                   .getChildFile ("raw-radio-studio-processed");

        if (! outputDir.createDirectory())
        {
            lastError = "Could not create the processed-audio directory.";
            return false;
        }

        const auto baseName = originalFile.getFileNameWithoutExtension() + "-stretch";
        auto outputFile = outputDir.getChildFile (baseName + ".wav");

        for (int suffix = 2; outputFile.existsAsFile(); ++suffix)
            outputFile = outputDir.getChildFile (baseName + "-" + juce::String (suffix) + ".wav");

        {
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (outputFile);

            auto writer = wav.createWriterFor (stream,
                                               juce::AudioFormatWriterOptions{}
                                                   .withSampleRate (stretched.sampleRate)
                                                   .withNumChannels (stretched.audio.getNumChannels())
                                                   .withBitsPerSample (24));

            if (writer == nullptr
                || ! writer->writeFromAudioSampleBuffer (stretched.audio, 0, stretched.audio.getNumSamples()))
            {
                lastError = "Could not write the stretched audio file.";
                return false;
            }
        }

        // Replace the clip with one referencing the new file (the original file
        // stays on disk untouched).
        releaseEmbeddedEditorIfOwnedByClip (clip->itemID);

        edit->getUndoManager().beginNewTransaction ("Time-stretch clip");

        const auto startSeconds = clipInfo.startSeconds;
        const auto clipName = clip->getName();

        clip->removeFromParent();

        auto newClip = track->insertWaveClip (clipName, outputFile,
                                              { { te::TimePosition::fromSeconds (startSeconds),
                                                  te::TimeDuration::fromSeconds (targetSeconds) },
                                                {} },
                                              false);

        if (newClip == nullptr)
        {
            lastError = "Could not insert the stretched clip.";
            return false;
        }

        newClip->setName (clipName);

        afterClipEdit();
        return true;
    }

    //==============================================================================
    // P2-1a: undoing/redoing an automation edit restores the curve state, but the
    // engine refreshes parameter values to follow the curve asynchronously. The
    // `save()` at the end of undo/redo calls `Edit::flushState()`, whose
    // `saveChangedParametersToState()` writes the parameter's explicit value with the
    // UndoManager whenever it differs from the current (curve-driven) value. Right
    // after UndoManager::undo()/redo() a new empty transaction is armed, so that
    // write would become a stray empty undo step and wipe the redo stack (the
    // master-volume curve at an explicit 0 dB fader reproduces it). Refresh every
    // automatable parameter to follow its (restored) curve FIRST, so the flush sees
    // the same values the curve already had and records nothing.
    void Session::refreshAutomationAfterUndoRedo()
    {
        if (edit == nullptr)
            return;

        const auto position = edit->getTransport().getPosition();

        edit->visitAllAutomatableParams (true, [position] (te::AutomatableParameter& parameter)
        {
            parameter.updateToFollowCurve (position);
        });

        // Neutralise the flush that the following `save()` performs: compute the
        // same `parameters` explicit-value stream that `saveChangedParametersToState`
        // would write (for every plugin's parameters — tracks, clips, master volume,
        // master chain, plus modifiers) and write it to the owner state WITHOUT the
        // undo manager. `Edit::flushState()` then sees the property already equal to
        // what it would set (or already absent) and records no stray undo action.
        struct ParameterGroup
        {
            juce::ValueTree parent;
            std::vector<te::AutomatableParameter*> params;
        };

        std::vector<ParameterGroup> groups;

        auto record = [&groups] (te::AutomatableParameter& parameter)
        {
            for (auto& group : groups)
                if (group.parent == parameter.parentState)
                {
                    if (std::find (group.params.begin(), group.params.end(), &parameter)
                        == group.params.end())
                        group.params.push_back (&parameter);

                    return;
                }

            groups.push_back ({ parameter.parentState, { &parameter } });
        };

        for (auto* plugin : te::getAllPlugins (*edit, true))
            if (plugin != nullptr)
                plugin->visitAllAutomatableParams (record);

        edit->visitAllAutomatableParams (true, record);

        for (auto& group : groups)
        {
            juce::MemoryOutputStream stream;

            for (auto* parameter : group.params)
                if (parameter->getCurrentValue() != parameter->getCurrentExplicitValue())
                {
                    stream.writeString (parameter->paramID);
                    stream.writeFloat (parameter->getCurrentExplicitValue());
                }

            stream.flush();

            if (stream.getDataSize() > 0)
                group.parent.setProperty (te::IDs::parameters, stream.getMemoryBlock(), nullptr);
            else
                group.parent.removeProperty (te::IDs::parameters, nullptr);
        }
    }

    bool Session::undo()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
            return false;

        // FR-CAP-31: undo/redo may remove a concert track (breaking track ->
        // channel) or stop the transport mid-take (`undoOrRedo` stops playback).
        // Refuse without touching the undo stack while the channel lock is active.
        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        if (! edit->getUndoManager().canUndo())
            return false;

        // An undo under an open drag would pop a step the drag did not write: drop
        // the drag first (an ID, not a pointer — nothing dangles).
        cancelMarkerDrag();

        // An undo/redo under an open fader gesture would pop a half-written step.
        abortAutomationPassForUndoRedo();
        offsetGesture = {};
        builtinGestureActive = false;
        builtinGestureDirty = false;
        clipBuiltinGestureActive = false;
        clipBuiltinGestureDirty = false;
        // C3: an undo may remove the plugin that owns the in-window editor; drop
        // it before the Edit mutates so no editor outlives its instance.
        releaseEmbeddedEditor();
        edit->undo();
        refreshAutomationAfterUndoRedo();
        edit->restartPlayback();
        // An undone action may have added, moved or removed a marker, and the timeline
        // rebuilds its marker cache only when the marker revision moves (P7). The
        // SESSION serial stays untouched: undoing a clip edit must not look like a new
        // session (that is what used to reset the UI's warning bookkeeping).
        ++markerRevision;
        save();

        // C3: an undone/redone marker edit changes the SET, so the audit copy follows
        // (no-op outside concert/recording sessions).
        writeMarkerAuditCopy();
        syncMixSceneAuditFiles();

        notifyChanged();
        return true;
    }

    bool Session::redo()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
            return false;

        // FR-CAP-31: see undo(): never mutate the concert plan or the transport
        // through the undo stack while the channel lock is active.
        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        if (! edit->getUndoManager().canRedo())
            return false;

        // See undo(): a redo under an open drag must not leave the gesture armed.
        cancelMarkerDrag();

        abortAutomationPassForUndoRedo();
        offsetGesture = {};
        builtinGestureActive = false;
        builtinGestureDirty = false;
        clipBuiltinGestureActive = false;
        clipBuiltinGestureDirty = false;
        // C3: see undo() — never let an in-window editor outlive its instance.
        releaseEmbeddedEditor();
        edit->redo();
        refreshAutomationAfterUndoRedo();
        edit->restartPlayback();
        // See undo(): a redone marker edit has to reach the timeline's marker cache.
        ++markerRevision;
        save();
        writeMarkerAuditCopy();
        syncMixSceneAuditFiles();
        notifyChanged();
        return true;
    }

    bool Session::canUndo() const
    {
        return edit != nullptr && edit->getUndoManager().canUndo();
    }

    bool Session::canRedo() const
    {
        return edit != nullptr && edit->getUndoManager().canRedo();
    }

    juce::String Session::getUndoDescription() const
    {
        return edit != nullptr ? edit->getUndoManager().getUndoDescription() : juce::String();
    }

    juce::String Session::getRedoDescription() const
    {
        return edit != nullptr ? edit->getUndoManager().getRedoDescription() : juce::String();
    }

    bool Session::record()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (edit == nullptr)
            return false;

        // Epic 8 phase 5b (decision A): loop recording is deferred — v1 records
        // with loop playback OFF (loop = playback, punch = recording). Refuse
        // before ANY record-pass state is opened (mutes, gate, automation
        // suspension, model flag), on both the model and the legacy path.
        if (isLoopEnabled())
        {
            lastError = "Stop loop playback before recording. Loop recording is not available yet.";
            dbg ("record: refused while loop playback is on");
            return false;
        }

        // Epic 8 phase 5c (punch-in/out): every refusal happens BEFORE any
        // pass-state change (mutes / monitor gate / automation / model flag /
        // `preparePunchTracks`). The loop guard above runs first (5b).
        if (isPunchInOutEnabled())
        {
            if (isConcertRecordingSession())
            {
                lastError = "Punch in/out is not available in a concert recording session.";
                dbg ("record: punch refused (concert recording)");
                return false;
            }

            if (! hasLoopRange())
            {
                lastError = "Set a punch range first.";
                dbg ("record: punch refused (no range)");
                return false;
            }

            const auto range = getLoopRange();

            if (! punch::punchWindowUsable (range, punch::minWindowSeconds))
            {
                lastError = "The punch range must be at least 1 second long.";
                dbg ("record: punch refused (window too short)");
                return false;
            }

            if (punch::punchDeadZone (getPositionSeconds(), range))
            {
                lastError = "Move the cursor before the punch-out.";
                dbg ("record: punch refused (cursor in the dead zone)");
                return false;
            }
        }

        // A concert session records exactly one take: cm appends further takes to
        // the same WAV (FR-CLP-02), which the studio does not implement yet - and
        // Tracktion would truncate the existing take. Refuse instead of destroying
        // the recording.
        if (concertTakeFinalized)
        {
            lastError = "This concert session already holds its take. Start a new "
                        "concert session to record another one.";
            return false;
        }

        concertUserStopped = false;

        // Owner bug: pressing Record right after assigning inputs 14/15/16 must
        // not capture the stereo default. Open the needed hardware channels now
        // (the timer also does this, but a take can start before its next tick).
        ensureInputChannelsOpen();

        // A concert take records every preset channel in one pass: make sure the
        // tracks are armed (the first attempt may have run before the engine built
        // its wave-device list) and that the engine's device list has settled —
        // starting inside an asynchronous rebuild discards the take.
        if (concertRecorder != nullptr && concertTakeFinalized == false)
        {
            // A device rebuild can silently clear the engine's arm flags on a
            // prepared (Open) session: re-arm before refusing the take.
            if (concertArmPending || ! isAnyTrackArmed())
            {
                if (! armConcertTracks())
                    return false;

                concertArmPending = false;
            }

            if (! isConcertRecordingReady())
            {
                lastError = "The audio device is still initialising; the concert take "
                            "has not started. Try again in a moment.";
                return false;
            }
        }

        // R2b-2: an ordinary (studio) session records by the Inputs/Tracks model —
        // from the CURRENT transport position, into NEW takes - as soon as a MODEL
        // track is armed (the panel path). A session with no armed model track
        // keeps the legacy engine-level path untouched.
        //
        // OWNER BUG (`path=legacy modelArmed=1`): a legacy session can have an
        // armed ENGINE input track whose engine->model bridge lost the itemID, so
        // `modelBindingForEngineTrack` returns null and the guard below rejected the
        // model path — the take then ran legacy (wrong channel / trim not applied).
        // Bring every engine input track into the model FIRST, then decide.
        syncModelWithEngineInputTracks();
        dbg ("record: after-sync " + modelSummary (inputTrackModel));

        // Apply the record trim on BOTH paths before the take: legacy tracks carry
        // their own gain, the model its per-input trim (owner: trim had no effect
        // during a legacy take because it was only applied in the model path).
        applyRecordTrimToDevices();

        bool modelArmed = false;
        int armedModelTracks = 0;

        for (auto& binding : inputTrackModel.getTracks())
            if (binding.armed && (binding.engineItemID.isNotEmpty()
                                  || binding.index <= (int) inputTrackIndices().size()))
            {
                modelArmed = true;
                ++armedModelTracks;
            }

        juce::Array<int> unmatchedEngineTracks;

        for (int index = 0; index < getNumAudioTracks(); ++index)
        {
            auto* track = getTrack (index);

            // MIDI/instrument tracks are not model input tracks: they never force
            // the legacy path (their MIDI arm stays on the engine side).
            if (track == nullptr || isMidiTrack (*track))
                continue;

            if (isTrackArmed (index) && modelBindingForEngineTrack (index) == nullptr)
            {
                modelArmed = false;
                unmatchedEngineTracks.add (index + 1);
            }
        }

        // GUI entry-point diagnostic (RRS_DEBUG_GUI=1): with zero `[dbg] record:`
        // lines before this, there was no way to tell whether the transport button
        // reached `record()` at all. This line proves it and shows which path ran.
        dbg ("record: path=" + juce::String (concertRecorder != nullptr ? "concert"
                                                : (modelArmed ? "model" : "legacy"))
             + " modelArmed=" + juce::String (armedModelTracks)
             + " engineArmed=" + juce::String (isAnyTrackArmed() ? 1 : 0)
             + " engineTracks=" + juce::String (getNumAudioTracks())
             + " inputs=" + juce::String (audio.getNumActiveInputChannels()));

        if (concertRecorder == nullptr && ! modelArmed)
        {
            juce::String list;

            for (auto index : unmatchedEngineTracks)
                list << (list.isEmpty() ? "" : ",") << index;

            juce::String reason;

            if (armedModelTracks == 0 && unmatchedEngineTracks.isEmpty())
                reason = "no armed model track";
            else if (! unmatchedEngineTracks.isEmpty())
                reason = "armed engine track not in model";
            else
                reason = "model/path mismatch";

            dbg ("record: model path rejected: " + reason + " (unmatched=[" + list + "])");
        }

        if (concertRecorder == nullptr && modelArmed)
        {
            // Epic 8 phase 5c: punch is audio/model only. An armed MIDI/instrument
            // track records on the legacy engine path (probe P10: the engine would
            // punch the MIDI clip but there is no take stack / split+mute prep) —
            // refuse before any pass-state change.
            if (isPunchInOutEnabled())
            {
                bool anyArmedMidi = false;

                for (int index = 0; index < getNumAudioTracks(); ++index)
                    if (auto* track = getTrack (index))
                        if (isMidiTrack (*track) && isTrackArmed (index))
                            anyArmedMidi = true;

                if (anyArmedMidi)
                {
                    lastError = "Punch in/out is only available for audio input tracks (not MIDI/legacy).";
                    dbg ("record: punch refused (armed MIDI track)");
                    return false;
                }
            }

            return startModelTake();
        }

        if (! isAnyTrackArmed())
        {
            lastError = "Arm a track before recording.";
            return false;
        }

        if (isPunchInOutEnabled())
        {
            lastError = "Punch in/out is only available for audio input tracks (not MIDI/legacy).";
            dbg ("record: punch refused (legacy path)");
            return false;
        }

        // Mute the armed record tracks' existing clips BEFORE the transport
        // rolls: a new take must not play the previous take back to the
        // performer, and muting first also keeps the old-take audio out of the
        // first block of monitoring. Other (backing/minus) tracks keep playing.
        // The pending take-file list belongs to THIS pass (legacy takes are not
        // captured through the model, so a stale name must never leak into the
        // next model pass or the pass-mute skip).
        pendingTakeFiles.clear();
        beginRecordPassMutes();

        // Re-assert the session's count-in on the engine immediately before the
        // roll. The engine keeps it in the user-global Settings.xml, so without
        // this a value changed elsewhere would silently alter this take's
        // pre-roll (the "count-in mode not applied to the edit" bug).
        edit->setCountInMode (countInMode);

        suspendAutomationWriteForRecording();
        edit->getTransport().record (false, /*allowRecordingIfNoInputsArmed=*/concertRecorder != nullptr);

        if (! isRecording())
        {
            // Defect 1 (E8-5.0 probe): Tracktion's `record()` can refuse WITHOUT an
            // exception (loop+punch conflict, loop shorter than 2 s, no playable
            // context): the call returns normally with `isRecording()` false. Never
            // report success then — roll back the pass mutes/automation suspension
            // taken above and report the reason.
            endRecordPassMutes();

            if (automationWriteSuspendedForRecording)
                restoreAutomationWriteAfterRecording();

            pendingTakeFiles.clear();
            lastError = describeEngineRecordRefusal();
            dbg ("record: refused by engine: " + lastError);
            return false;
        }

        ++recordSerial;
        return true;
    }

    void Session::beginRecordPassMutes()
    {
        if (edit == nullptr || recordPassActive)
            return;

        recordPassActive = true;

        // Every armed track - wave input or MIDI/instrument - has its existing
        // clips muted for the pass so a new take is not played back to the
        // performer (Epic 5: this includes MIDI takes).
        for (int index = 0; index < getNumAudioTracks(); ++index)
        {
            if (! isTrackArmed (index))
                continue;

            auto* track = getTrack (index);

            if (track == nullptr)
                continue;

            for (auto* clip : track->getClips())
            {
                if (clip == nullptr || clip->isMuted())
                    continue; // already muted: leave it (and don't restore it)

                // Defect 2 (E8-5.0 probe): a take the engine already inserted during
                // THIS pass (an engine-side stop landed before the pass was torn
                // down, e.g. a `looping` change -> `stopIfRecording`) is not a
                // pre-pass clip. Muting it would silence the fresh take for good —
                // `recordPassClips` only unmutes at the end of the pass, and the
                // new take's clip outlives it.
                if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clip))
                {
                    const auto fileName = wave->getOriginalFile().getFileName();

                    if (fileName.isNotEmpty() && pendingTakeFiles.contains (fileName))
                        continue;
                }

                clip->setMuted (true);
                recordPassClips.push_back ({ tracktion::Clip::Ptr (clip) });
            }
        }
    }

    void Session::endRecordPassMutes()
    {
        // Only clips that were unmuted at the start of the pass are collected,
        // so restoring to unmuted is exact (a clip the user had already muted is
        // never touched).
        for (auto& entry : recordPassClips)
            if (entry.clip != nullptr)
                entry.clip->setMuted (false);

        recordPassClips.clear();
        recordPassActive = false;
    }

    bool Session::isPlaying() const
    {
        return edit != nullptr && edit->getTransport().isPlaying();
    }

    bool Session::isRecording() const
    {
        return edit != nullptr && edit->getTransport().isRecording();
    }

    Session::ActiveTakeView Session::getActiveTakeView() const
    {
        ActiveTakeView view;

        if (edit == nullptr || ! isRecording() || recordSerial <= 0)
            return view;

        double earliest = std::numeric_limits<double>::max();
        double latest = 0.0;
        bool found = false;

        for (auto index : inputTrackIndices())
            if (auto live = getLiveRecordingClip (index))
            {
                earliest = juce::jmin (earliest, live->startSeconds);
                latest = juce::jmax (latest, live->endSeconds);
                found = true;
            }

        if (! found)
            return view;

        view.active = true;
        view.id = recordSerial;
        view.startSeconds = juce::jmax (0.0, earliest);
        view.endSeconds = juce::jmax (view.startSeconds, latest);
        return view;
    }

    //==============================================================================
    // Basic mixer (FR-MIX-1/3)
    bool Session::setTrackGainDb (int trackIndex, float db)
    {
        if (rejectAbMeasurementMutation ("change a track gain"))
            return false;

        auto* track = getTrack (trackIndex);

        if (auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr)
        {
            // P2-1a: a curve-driven parameter is not overwritten by the static mixer
            // setter (the engine would move a single-point curve's point to the
            // explicit value). Keep the curve and follow it at the playhead.
            if (auto* parameter = volume->volParam.get();
                parameter != nullptr && parameter->hasAutomationPoints())
            {
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
                notifyChanged();
                return true;
            }

            volume->setVolumeDb (juce::jlimit (-100.0f, 12.0f, db));
            notifyChanged();
            return true;
        }

        return false;
    }

    float Session::getTrackGainDb (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr)
            return volume->getVolumeDb();

        return 0.0f;
    }

    bool Session::setTrackPan (int trackIndex, float pan)
    {
        if (rejectAbMeasurementMutation ("change a track pan"))
            return false;

        auto* track = getTrack (trackIndex);

        if (auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr)
        {
            // P2-1a: see setTrackGainDb — a pan curve is never overwritten/moved by
            // the static pan setter; the fader follows the curve at the playhead.
            if (auto* parameter = volume->panParam.get();
                parameter != nullptr && parameter->hasAutomationPoints())
            {
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
                notifyChanged();
                return true;
            }

            volume->setPan (juce::jlimit (-1.0f, 1.0f, pan));
            notifyChanged();
            return true;
        }

        return false;
    }

    float Session::getTrackPan (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr)
            return volume->getPan();

        return 0.0f;
    }

    bool Session::setTrackMute (int trackIndex, bool shouldMute)
    {
        if (rejectAbMeasurementMutation ("change a track mute"))
            return false;

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return false;

        // The EXPLICIT mute is remembered separately from the solo-derived one, so
        // un-soloing restores exactly what the engineer muted.
        track->state.setProperty (idExplicitMute, shouldMute, nullptr);

        const bool derived = ! soloBypassForRender && hasSoloedTrack() && ! track->isSolo (false);
        track->setMute (shouldMute || derived);
        notifyChanged();
        return true;
    }

    bool Session::isTrackMuted (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        // Explicit mute only: the solo-derived listening mute must not light the
        // strip's "M" (and must not become sticky).
        return track != nullptr && (bool) track->state.getProperty (idExplicitMute, false);
    }

    void Session::setSoloBypassForRender (bool bypass)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        // Tracktion's offline renderer honours SOLO itself (it renders only the
        // soloed tracks), so the bypass must lift the solo FLAGS, not just the
        // derived mutes. The previous solo state is restored afterwards.
        if (bypass && ! soloBypassForRender)
        {
            soloLiftedForRender.clear();

            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->isSolo (false))
                    {
                        soloLiftedForRender.push_back (index);
                        track->setSolo (false);
                    }
        }
        else if (! bypass && soloBypassForRender)
        {
            for (auto index : soloLiftedForRender)
                if (auto* track = getTrack (index))
                    track->setSolo (true);

            soloLiftedForRender.clear();
        }

        soloBypassForRender = bypass;

        for (int index = 0; index < getNumAudioTracks(); ++index)
            if (auto* track = getTrack (index))
            {
                const bool explicitMute = (bool) track->state.getProperty (idExplicitMute, false);
                const bool derived = ! soloBypassForRender && hasSoloedTrack() && ! track->isSolo (false);
                track->setMute (explicitMute || derived);
            }
    }

    bool Session::hasSoloedTrack() const
    {
        for (int index = 0; index < getNumAudioTracks(); ++index)
            if (auto* track = getTrack (index))
                if (track->isSolo (false))
                    return true;

        return false;
    }

    bool Session::setTrackSolo (int trackIndex, bool shouldSolo)
    {
        if (rejectAbMeasurementMutation ("change a track solo"))
            return false;

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return false;

        track->setSolo (shouldSolo);

        // Recompute the LISTENING mutes for every track (solo silences the rest).
        setSoloBypassForRender (soloBypassForRender);
        notifyChanged();
        return true;
    }

    bool Session::isTrackSolo (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);
        return track != nullptr && track->isSolo (true);
    }

    //==============================================================================
    // Automation (P2-1a; FR-AUT-1/2/5/7). Curves are the engine's AutomationCurves on
    // the AutomatableParameters; parameter units <-> curve values go through the ONE
    // converter in AutomationMap.h. Legacy track-volume methods below are wrappers
    // over the generic track API.
    namespace
    {
        using AutomationParameter = Session::AutomationParameter;
        using AutomationPoint = Session::AutomationPoint;

        te::AutomatableParameter* trackAutomationParameter (te::AudioTrack& track,
                                                            AutomationParameter parameter)
        {
            auto* volume = track.getVolumePlugin();

            if (volume == nullptr)
                return nullptr;

            return parameter == AutomationParameter::Volume ? volume->volParam.get()
                                                            : volume->panParam.get();
        }

        te::AutomatableParameter* masterAutomationParameter (te::Edit& editToUse,
                                                             AutomationParameter parameter)
        {
            auto volume = editToUse.getMasterVolumePlugin();

            if (volume == nullptr)
                return nullptr;

            return parameter == AutomationParameter::Volume ? volume->volParam.get()
                                                            : volume->panParam.get();
        }

        juce::String automationParameterLabel (AutomationParameter parameter)
        {
            return juce::String (parameter == AutomationParameter::Volume ? "volume" : "pan");
        }

        bool setAutomationError (juce::String& error, juce::String& lastError,
                                 const juce::String& message)
        {
            error = message;
            lastError = message;
            return false;
        }

        bool validateAutomationPoints (AutomationParameter parameter,
                                       const std::vector<AutomationPoint>& points,
                                       juce::String& error, juce::String& lastError)
        {
            const auto problem = automation::validatePoints (parameter, points);

            if (problem.isEmpty())
                return true;

            return setAutomationError (error, lastError, problem);
        }

        /** Undo transaction names: `Track volume automation`, `Clear track volume
            automation`, `Offset track volume automation` (legacy wording kept), and
            the pan / master / pair equivalents. */
        juce::String automationTransactionName (const char* scopeCapital,
                                                AutomationParameter parameter,
                                                const char* verb = nullptr)
        {
            if (verb == nullptr)
                return juce::String (scopeCapital) + " " + automationParameterLabel (parameter)
                       + " automation";

            return juce::String (verb) + " " + juce::String (scopeCapital).toLowerCase() + " "
                   + automationParameterLabel (parameter) + " automation";
        }

        /** Rewrites one parameter's curve from `points` (inside an open undo
            transaction). For a pair pan curve the point value is the pair shift and
            is expanded to this member's native pan (clamp(base + shift)). */
        void writeAutomationCurve (te::AutomatableParameter& parameterToWrite,
                                   AutomationParameter family,
                                   const std::vector<AutomationPoint>& points,
                                   int memberIndex, int memberCount, bool expandPairPan,
                                   juce::UndoManager* um)
        {
            auto& curve = parameterToWrite.getCurve();
            curve.clear (um);

            for (auto& point : points)
            {
                auto value = point.value;

                if (expandPairPan && family == AutomationParameter::Pan)
                    value = automation::expandPairPan (value, memberIndex, memberCount);

                curve.addPoint (te::TimePosition::fromSeconds (point.timeSeconds),
                                automation::valueToCurveValue (family, value), point.curve, um);
            }

            // A written curve is always active; master mute is enforced by the
            // master-chain mute node, not by bypassing this curve.
            curve.bypass = false;
        }

        /** Raw engine curve points (time in seconds, native curve value, shape) —
            the ONE read loop every curve reader (volume/pan and plugin-normalised)
            maps from. */
        struct EngineCurvePoint
        {
            double timeSeconds = 0.0;
            float value = 0.0f;
            float curve = 0.0f;
        };

        std::vector<EngineCurvePoint> readEngineCurvePoints (
            const te::AutomatableParameter& parameter, const te::Edit& editToRead)
        {
            const auto& curve = parameter.getCurve();
            std::vector<EngineCurvePoint> points;
            points.reserve ((size_t) juce::jmax (0, curve.getNumPoints()));

            for (int i = 0; i < curve.getNumPoints(); ++i)
            {
                const auto stored = curve.getPoint (i);
                EngineCurvePoint point;
                point.timeSeconds = te::toTime (stored.time, editToRead.tempoSequence).inSeconds();
                point.value = stored.value;
                point.curve = stored.curve;
                points.push_back (point);
            }

            return points;
        }

        std::vector<AutomationPoint> readAutomationCurve (te::Edit& editToRead,
                                                          te::AutomatableParameter& parameterToRead,
                                                          AutomationParameter family)
        {
            std::vector<AutomationPoint> points;

            for (const auto& stored : readEngineCurvePoints (parameterToRead, editToRead))
            {
                AutomationPoint point;
                point.timeSeconds = stored.timeSeconds;
                point.value = automation::curveValueToValue (family, stored.value);
                point.curve = stored.curve;
                points.push_back (point);
            }

            return points;
        }

        /** Applies a delta to every point of one curve in place (clamped in parameter
            units; returns true when a point actually changed). */
        bool offsetCurvePoints (te::AutomatableParameter& parameterToOffset,
                                AutomationParameter family, float delta, juce::UndoManager* um)
        {
            auto& curve = parameterToOffset.getCurve();
            const auto count = curve.getNumPoints();
            bool moved = false;

            for (int i = 0; i < count; ++i)
            {
                const auto stored = curve.getPoint (i);
                const auto value = automation::curveValueToValue (family, stored.value);
                const auto newValue = automation::valueToCurveValue (family, value + delta);

                if (newValue == stored.value)
                    continue;

                curve.setPointValue (i, newValue, um);
                moved = true;
            }

            return moved;
        }

        /** True when two curves are the same (points/timing/shape) within the
            Session API no-op tolerance (`CurveTolerance::apiNoOp`: 1e-6 — tighter
            than the 1e-4 `MixRecipeApply` recipe snapshot tolerance): a re-apply or
            an offset that clamps to nothing must be a no-op (no undo step, no save). */
        bool sameAutomationPoints (const std::vector<AutomationPoint>& a,
                                   const std::vector<AutomationPoint>& b)
        {
            return curvematch::curvesMatch (a, b, curvematch::CurveTolerance::apiNoOp);
        }
    }

    bool Session::isTrackInLinkGroup (int trackIndex) const
    {
        for (auto& group : linkGroups)
            if (group.trackIndices.contains (trackIndex))
                return true;

        return false;
    }

    bool Session::setTrackAutomation (int trackIndex, AutomationParameter parameter,
                                      const std::vector<AutomationPoint>& points,
                                      juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        return setTrackAutomationInternal (trackIndex, parameter, points, error, persist,
                                           /*allowLinkedPairMember*/ false);
    }

    bool Session::setTrackAutomationInternal (int trackIndex, AutomationParameter parameter,
                                              const std::vector<AutomationPoint>& points,
                                              juce::String& error, bool persist,
                                              bool allowLinkedPairMember)
    {
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return setAutomationError (error, lastError, "No such track.");

        // FR-AUT-1: a linked pair has ONE curve set — a member cannot be written
        // individually through the generic API (use setPairAutomation). Only the
        // legacy track-volume recipe wrappers bypass this for backward compatibility.
        if (! allowLinkedPairMember && isTrackInLinkGroup (trackIndex))
            return setAutomationError (error, lastError,
                                       "Track belongs to a linked pair; use the pair automation API.");

        if (! validateAutomationPoints (parameter, points, error, lastError))
            return false;

        auto* parameterToWrite = trackAutomationParameter (*track, parameter);

        if (parameterToWrite == nullptr)
            return setAutomationError (error, lastError, "This track has no "
                                                            + automationParameterLabel (parameter)
                                                            + " parameter.");

        auto* um = &edit->getUndoManager();

        // ONE undo step for the whole curve: clear + add share the transaction.
        um->beginNewTransaction (automationTransactionName ("Track", parameter));
        writeAutomationCurve (*parameterToWrite, parameter, points, 0, 1, false, um);

        // Make the fader follow the curve at the playhead RIGHT NOW.
        parameterToWrite->updateToFollowCurve (edit->getTransport().getPosition());

        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::clearTrackAutomation (int trackIndex, AutomationParameter parameter,
                                        juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        return clearTrackAutomationInternal (trackIndex, parameter, error, persist,
                                             /*allowLinkedPairMember*/ false);
    }

    bool Session::clearTrackAutomationInternal (int trackIndex, AutomationParameter parameter,
                                                juce::String& error, bool persist,
                                                bool allowLinkedPairMember)
    {
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return setAutomationError (error, lastError, "No such track.");

        if (! allowLinkedPairMember && isTrackInLinkGroup (trackIndex))
            return setAutomationError (error, lastError,
                                       "Track belongs to a linked pair; use the pair automation API.");

        auto* parameterToClear = trackAutomationParameter (*track, parameter);

        if (parameterToClear == nullptr)
            return setAutomationError (error, lastError, "This track has no "
                                                            + automationParameterLabel (parameter)
                                                            + " parameter.");

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction (automationTransactionName ("Track", parameter, "Clear"));
        parameterToClear->getCurve().clear (um);
        parameterToClear->updateToFollowCurve (edit->getTransport().getPosition());

        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::offsetTrackAutomation (int trackIndex, AutomationParameter parameter,
                                         float delta, juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        return offsetTrackAutomationInternal (trackIndex, parameter, delta, error, persist,
                                              /*allowLinkedPairMember*/ false);
    }

    bool Session::offsetTrackAutomationInternal (int trackIndex, AutomationParameter parameter,
                                                 float delta, juce::String& error, bool persist,
                                                 bool allowLinkedPairMember)
    {
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! std::isfinite (delta))
            return setAutomationError (error, lastError, "The offset is not a finite number.");

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return setAutomationError (error, lastError, "No such track.");

        if (! allowLinkedPairMember && isTrackInLinkGroup (trackIndex))
            return setAutomationError (error, lastError,
                                       "Track belongs to a linked pair; use the pair automation API.");

        auto* parameterToOffset = trackAutomationParameter (*track, parameter);

        if (parameterToOffset == nullptr)
            return setAutomationError (error, lastError, "This track has no "
                                                            + automationParameterLabel (parameter)
                                                            + " parameter.");

        auto& curve = parameterToOffset->getCurve();

        if (curve.getNumPoints() <= 0)
            return setAutomationError (error, lastError, "This track has no "
                                                            + automationParameterLabel (parameter)
                                                            + " automation to trim.");

        auto* um = &edit->getUndoManager();
        const auto inGesture = isOffsetGestureActiveFor (AutomationScope::track, trackIndex, parameter);

        // ONE undo step for the trim. Inside a fader-drag GESTURE the transaction was
        // opened by `begin…Gesture` and every move joins it (so the whole drag is one
        // undo step). Each point's VALUE is changed IN PLACE (`setPointValue`): no
        // clear + re-add, so a gesture with many moves stays a clean sequence of
        // property changes that undo/redo replays reliably.
        if (! inGesture)
            um->beginNewTransaction (automationTransactionName ("Track", parameter, "Offset"));

        const bool moved = offsetCurvePoints (*parameterToOffset, parameter, delta, um);
        curve.bypass = false;

        if (inGesture)
        {
            // A mouse-move inside the drag: NO restart (a full graph rebuild per event
            // clicked and dropped), no save, no change message - `end…Gesture` writes.
            // The curve edits already notify the parameter (`valueTreePropertyChanged`
            // -> `curveHasChanged`), so playback hears them on the next block; the
            // message-thread value is refreshed ONCE in `end…Gesture` - calling
            // `updateToFollowCurve` per move would record into the drag's transaction
            // and made its undo unplayable.
            if (moved)
                offsetGesture.changed = true;

            lastError.clear();
            return true;
        }

        // Outside a gesture: the fader follows the curve at the playhead right away
        // (the engine reads it on the next block during playback).
        parameterToOffset->updateToFollowCurve (edit->getTransport().getPosition());

        edit->restartPlayback();

        if (persist)
            save();

        notifyChanged();
        lastError.clear();
        return true;
    }

    std::vector<Session::AutomationPoint> Session::getTrackAutomation (
        int trackIndex, AutomationParameter parameter) const
    {
        if (edit == nullptr)
            return {};

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return {};

        auto* parameterToRead = trackAutomationParameter (*track, parameter);

        if (parameterToRead == nullptr)
            return {};

        return readAutomationCurve (*edit, *parameterToRead, parameter);
    }

    bool Session::setMasterAutomation (AutomationParameter parameter,
                                       const std::vector<AutomationPoint>& points,
                                       juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! validateAutomationPoints (parameter, points, error, lastError))
            return false;

        auto* parameterToWrite = masterAutomationParameter (*edit, parameter);

        if (parameterToWrite == nullptr)
            return setAutomationError (error, lastError, "This session has no master "
                                                            + automationParameterLabel (parameter)
                                                            + " parameter.");

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction (automationTransactionName ("Master", parameter));
        writeAutomationCurve (*parameterToWrite, parameter, points, 0, 1, false, um);

        if (parameter == AutomationParameter::Volume)
        {
            // Follows the curve at the playhead (the master-chain mute node keeps
            // master mute winning regardless of the curve).
            applyMasterGain();
        }
        else
        {
            parameterToWrite->updateToFollowCurve (edit->getTransport().getPosition());
        }

        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::clearMasterAutomation (AutomationParameter parameter, juce::String& error,
                                         bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        auto* parameterToClear = masterAutomationParameter (*edit, parameter);

        if (parameterToClear == nullptr)
            return setAutomationError (error, lastError, "This session has no master "
                                                            + automationParameterLabel (parameter)
                                                            + " parameter.");

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction (automationTransactionName ("Master", parameter, "Clear"));
        parameterToClear->getCurve().clear (um);

        if (parameter == AutomationParameter::Volume)
            applyMasterGain();
        else
            parameterToClear->updateToFollowCurve (edit->getTransport().getPosition());

        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::offsetMasterAutomation (AutomationParameter parameter, float delta,
                                          juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! std::isfinite (delta))
            return setAutomationError (error, lastError, "The offset is not a finite number.");

        auto* parameterToOffset = masterAutomationParameter (*edit, parameter);

        if (parameterToOffset == nullptr)
            return setAutomationError (error, lastError, "This session has no master "
                                                            + automationParameterLabel (parameter)
                                                            + " parameter.");

        auto& curve = parameterToOffset->getCurve();

        if (curve.getNumPoints() <= 0)
            return setAutomationError (error, lastError, "This session has no master "
                                                            + automationParameterLabel (parameter)
                                                            + " automation to trim.");

        auto* um = &edit->getUndoManager();
        const auto inGesture = isOffsetGestureActiveFor (AutomationScope::master, -1, parameter);

        if (! inGesture)
            um->beginNewTransaction (automationTransactionName ("Master", parameter, "Offset"));

        const bool moved = offsetCurvePoints (*parameterToOffset, parameter, delta, um);
        curve.bypass = false;

        if (inGesture)
        {
            // Same gesture rules as the track trim: no save/notify/restart per move;
            // `endAutomationOffsetGesture` writes once.
            if (moved)
                offsetGesture.changed = true;

            lastError.clear();
            return true;
        }

        if (parameter == AutomationParameter::Volume)
            applyMasterGain();
        else
            parameterToOffset->updateToFollowCurve (edit->getTransport().getPosition());

        edit->restartPlayback();

        if (persist)
            save();

        notifyChanged();
        lastError.clear();
        return true;
    }

    std::vector<Session::AutomationPoint> Session::getMasterAutomation (
        AutomationParameter parameter) const
    {
        if (edit == nullptr)
            return {};

        auto* parameterToRead = masterAutomationParameter (*edit, parameter);

        if (parameterToRead == nullptr)
            return {};

        return readAutomationCurve (*edit, *parameterToRead, parameter);
    }

    namespace
    {
        struct PairAutomationTarget
        {
            te::AutomatableParameter* parameter = nullptr;
            int memberIndex = 0;
        };

        /** Resolves every member of the link group BEFORE any mutation. Returns an
            error message (empty on success). */
        juce::String resolvePairAutomationTargets (const Session& session, int groupIndex,
                                                   Session::AutomationParameter parameter,
                                                   std::vector<PairAutomationTarget>& targets,
                                                   int& memberCount)
        {
            targets.clear();
            memberCount = 0;

            const auto groups = session.getLinkGroups();

            if (! juce::isPositiveAndBelow (groupIndex, (int) groups.size()))
                return "No such link group.";

            const auto& group = groups[(size_t) groupIndex];

            if (group.trackIndices.isEmpty())
                return "The linked pair has no tracks.";

            memberCount = group.trackIndices.size();

            for (int i = 0; i < memberCount; ++i)
            {
                auto* track = session.getTrack (group.trackIndices[i]);

                if (track == nullptr)
                    return "No such track.";

                auto* target = trackAutomationParameter (*track, parameter);

                if (target == nullptr)
                    return "Track " + juce::String (group.trackIndices[i] + 1) + " has no "
                           + automationParameterLabel (parameter) + " parameter.";

                targets.push_back ({ target, i });
            }

            return {};
        }
    }

    bool Session::setPairAutomation (int groupIndex, AutomationParameter parameter,
                                     const std::vector<AutomationPoint>& points,
                                     juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        // Resolve the group and members before validating/mutating anything (a bad
        // group is an error even with a valid curve).
        if (! juce::isPositiveAndBelow (groupIndex, (int) linkGroups.size()))
            return setAutomationError (error, lastError, "No such link group.");

        if (! validateAutomationPoints (parameter, points, error, lastError))
            return false;

        std::vector<PairAutomationTarget> targets;
        int memberCount = 0;
        const auto resolveError = resolvePairAutomationTargets (*this, groupIndex, parameter,
                                                                targets, memberCount);

        if (resolveError.isNotEmpty())
            return setAutomationError (error, lastError, resolveError);

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction (automationTransactionName ("Pair", parameter));

        for (auto& target : targets)
            writeAutomationCurve (*target.parameter, parameter, points, target.memberIndex,
                                  memberCount, parameter == AutomationParameter::Pan, um);

        for (auto& target : targets)
            target.parameter->updateToFollowCurve (edit->getTransport().getPosition());

        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::clearPairAutomation (int groupIndex, AutomationParameter parameter,
                                       juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        std::vector<PairAutomationTarget> targets;
        int memberCount = 0;
        const auto resolveError = resolvePairAutomationTargets (*this, groupIndex, parameter,
                                                                targets, memberCount);

        if (resolveError.isNotEmpty())
            return setAutomationError (error, lastError, resolveError);

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction (automationTransactionName ("Pair", parameter, "Clear"));

        for (auto& target : targets)
        {
            target.parameter->getCurve().clear (um);
            target.parameter->updateToFollowCurve (edit->getTransport().getPosition());
        }

        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::offsetPairAutomation (int groupIndex, AutomationParameter parameter,
                                        float delta, juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! std::isfinite (delta))
            return setAutomationError (error, lastError, "The offset is not a finite number.");

        std::vector<PairAutomationTarget> targets;
        int memberCount = 0;
        const auto resolveError = resolvePairAutomationTargets (*this, groupIndex, parameter,
                                                                targets, memberCount);

        if (resolveError.isNotEmpty())
            return setAutomationError (error, lastError, resolveError);

        // Offset in the SHIFT space of the canonical pair curve, not on each
        // member's already-expanded (and possibly clamped) value: for pan a member
        // at the clamp edge would otherwise lose the offset and break the pair.
        const auto canonical = getPairAutomation (groupIndex, parameter);

        if (canonical.empty())
            return setAutomationError (error, lastError, "This linked pair has no "
                                                            + automationParameterLabel (parameter)
                                                            + " automation to trim.");

        std::vector<AutomationPoint> shifted;
        shifted.reserve (canonical.size());

        for (auto& point : canonical)
        {
            AutomationPoint moved = point;
            moved.value = automation::clampValue (parameter, point.value + delta);
            shifted.push_back (moved);
        }

        // Review follow-up (P2-1c): an offset that clamps to the exact same curve (every
        // point already at its edge) is a NO-OP — no undo transaction, no save, no
        // change message, no graph restart. Repeating a trim at the limit must not grow
        // the undo stack.
        if (sameAutomationPoints (canonical, shifted))
        {
            lastError.clear();
            return true;
        }

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction (automationTransactionName ("Pair", parameter, "Offset"));

        for (auto& target : targets)
        {
            writeAutomationCurve (*target.parameter, parameter, shifted, target.memberIndex,
                                  memberCount, parameter == AutomationParameter::Pan, um);
            target.parameter->updateToFollowCurve (edit->getTransport().getPosition());
        }

        edit->restartPlayback();

        if (persist)
            save();

        notifyChanged();
        lastError.clear();
        return true;
    }

    std::vector<Session::AutomationPoint> Session::getPairAutomation (
        int groupIndex, AutomationParameter parameter) const
    {
        if (edit == nullptr)
            return {};

        if (! juce::isPositiveAndBelow (groupIndex, (int) linkGroups.size()))
            return {};

        const auto& group = linkGroups[(size_t) groupIndex];

        if (group.trackIndices.isEmpty())
            return {};

        std::vector<PairAutomationTarget> targets;
        int memberCount = 0;
        const auto resolveError = resolvePairAutomationTargets (*this, groupIndex, parameter,
                                                                targets, memberCount);

        if (resolveError.isNotEmpty() || targets.empty())
            return {};

        // Canonical pair curve: points/timing/shape from the lead member (first member
        // when unset). Pan values are collapsed across ALL members (a clamped member
        // loses the excess; the non-saturated one carries the shift).
        int leadPosition = group.trackIndices.indexOf (group.leadTrackIndex);

        if (leadPosition < 0)
            leadPosition = 0;

        te::AutomatableParameter* leadParameter = nullptr;

        for (auto& target : targets)
            if (target.memberIndex == leadPosition)
            {
                leadParameter = target.parameter;
                break;
            }

        if (leadParameter == nullptr)
            return {};

        auto& leadCurve = leadParameter->getCurve();
        const auto count = leadCurve.getNumPoints();

        if (count <= 0)
            return {};

        bool samePointCount = parameter == AutomationParameter::Pan && memberCount > 1;

        if (samePointCount)
            for (auto& target : targets)
                if (target.parameter->getCurve().getNumPoints() != count)
                {
                    samePointCount = false;
                    break;
                }

        std::vector<AutomationPoint> points;
        points.reserve ((size_t) count);

        for (int i = 0; i < count; ++i)
        {
            const auto leadStored = leadCurve.getPoint (i);
            AutomationPoint point;
            point.timeSeconds = te::toTime (leadStored.time, edit->tempoSequence).inSeconds();
            point.value = automation::curveValueToValue (parameter, leadStored.value);
            point.curve = leadStored.curve;

            if (parameter == AutomationParameter::Pan && memberCount > 1)
            {
                if (samePointCount)
                {
                    std::vector<float> values ((size_t) memberCount, 0.0f);

                    for (auto& target : targets)
                    {
                        if (target.memberIndex >= 0 && target.memberIndex < memberCount)
                            values[(size_t) target.memberIndex] = automation::curveValueToValue (
                                parameter, target.parameter->getCurve().getPoint (i).value);
                    }

                    point.value = automation::collapsePairPan (values.data(), memberCount);
                }
                else
                {
                    // Members diverged (legacy per-member recipe write): invert the
                    // lead member's own base as far as it goes.
                    point.value = std::clamp (
                        point.value - automation::pairPanBase (leadPosition, memberCount),
                        automation::minPan, automation::maxPan);
                }
            }

            points.push_back (point);
        }

        return points;
    }

    //==============================================================================
    // P2-1d: point-level curve editing for the automation lane (FR-AUT-5/6).
    // Each public call is ONE undo transaction with its own descriptive name and one
    // save at `persist=true`; validation happens before any mutation.

    namespace
    {
        /** The ONE plugin-curve reader (normalised 0..1 points). */
        std::vector<pluginparam::Point> readPluginCurve (
            const te::AutomatableParameter& parameter, const te::Edit& edit)
        {
            std::vector<pluginparam::Point> points;

            for (const auto& stored : readEngineCurvePoints (parameter, edit))
            {
                pluginparam::Point point;
                point.timeSeconds = stored.timeSeconds;
                point.value = pluginparam::nativeToNormalised (parameter.valueRange,
                                                               stored.value);
                point.curve = stored.curve;
                points.push_back (point);
            }

            return points;
        }

        /** The ONE plugin-curve writer (clear + add points; the transaction,
            persist, bypass and `updateToFollowCurve` stay at the call sites). */
        void writePluginCurve (te::AutomatableParameter& parameter,
                               const std::vector<pluginparam::Point>& points,
                               juce::UndoManager* um)
        {
            auto& curve = parameter.getCurve();
            curve.clear (um);

            for (const auto& point : points)
                curve.addPoint (
                    te::TimePosition::fromSeconds (point.timeSeconds),
                    pluginparam::normalisedToNative (parameter.valueRange, point.value),
                    point.curve, um);
        }
    }

    bool Session::hasAutomationTarget (const AutomationCurveTarget& target) const
    {
        if (edit == nullptr)
            return false;

        switch (target.kind)
        {
            case AutomationTargetKind::track:
            {
                auto* track = getTrack (target.index);
                return track != nullptr
                       && trackAutomationParameter (*track, target.parameter) != nullptr;
            }

            case AutomationTargetKind::master:
                return masterAutomationParameter (*edit, target.parameter) != nullptr;

            case AutomationTargetKind::pair:
            {
                std::vector<PairAutomationTarget> targets;
                int memberCount = 0;
                return resolvePairAutomationTargets (*this, target.index, target.parameter,
                                                     targets, memberCount)
                    .isEmpty();
            }

            case AutomationTargetKind::plugin:
                return hasPluginParameterTarget (target.plugin);
        }

        return false;
    }

    std::vector<Session::AutomationPoint> Session::getAutomationPoints (
        const AutomationCurveTarget& target) const
    {
        switch (target.kind)
        {
            case AutomationTargetKind::track:
                return getTrackAutomation (target.index, target.parameter);

            case AutomationTargetKind::master:
                return getMasterAutomation (target.parameter);

            case AutomationTargetKind::pair:
                return getPairAutomation (target.index, target.parameter);

            case AutomationTargetKind::plugin:
            {
                std::vector<AutomationPoint> points;

                for (auto& point : getPluginParameterAutomation (target.plugin))
                    points.push_back ({ point.timeSeconds, point.value, point.curve });

                return points;
            }
        }

        return {};
    }

    bool Session::readAutomationTargetPoints (const AutomationCurveTarget& target,
                                              std::vector<AutomationPoint>& points,
                                              juce::String& error)
    {
        error.clear();
        points.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (automationPass.active)
            return setAutomationError (error, lastError,
                                       "An automation write pass is active; finish it first.");

        switch (target.kind)
        {
            case AutomationTargetKind::track:
            {
                auto* track = getTrack (target.index);

                if (track == nullptr)
                    return setAutomationError (error, lastError, "No such track.");

                if (isTrackInLinkGroup (target.index))
                    return setAutomationError (error, lastError,
                                               "Track belongs to a linked pair; use the pair automation API.");

                auto* parameterToRead = trackAutomationParameter (*track, target.parameter);

                if (parameterToRead == nullptr)
                    return setAutomationError (error, lastError,
                                               "This track has no "
                                                   + automationParameterLabel (target.parameter)
                                                   + " parameter.");

                points = readAutomationCurve (*edit, *parameterToRead, target.parameter);
                break;
            }

            case AutomationTargetKind::master:
            {
                auto* parameterToRead = masterAutomationParameter (*edit, target.parameter);

                if (parameterToRead == nullptr)
                    return setAutomationError (error, lastError,
                                               "This session has no master "
                                                   + automationParameterLabel (target.parameter)
                                                   + " parameter.");

                points = readAutomationCurve (*edit, *parameterToRead, target.parameter);
                break;
            }

            case AutomationTargetKind::pair:
            {
                std::vector<PairAutomationTarget> targets;
                int memberCount = 0;
                const auto resolveError = resolvePairAutomationTargets (
                    *this, target.index, target.parameter, targets, memberCount);

                if (resolveError.isNotEmpty())
                    return setAutomationError (error, lastError, resolveError);

                points = getPairAutomation (target.index, target.parameter);
                break;
            }

            case AutomationTargetKind::plugin:
            {
                juce::String resolveError;
                auto* parameter = resolvePluginParameterTarget (target.plugin, resolveError);

                if (parameter == nullptr)
                    return setAutomationError (error, lastError, resolveError);

                for (const auto& stored : readPluginCurve (*parameter, *edit))
                    points.push_back ({ stored.timeSeconds, stored.value, stored.curve });

                break;
            }
        }

        lastError.clear();
        return true;
    }

    bool Session::writeAutomationTargetCurve (const AutomationCurveTarget& target,
                                              const std::vector<AutomationPoint>& points,
                                              const juce::String& transactionName,
                                              juce::String& error, bool persist)
    {
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (automationPass.active)
            return setAutomationError (error, lastError,
                                       "An automation write pass is active; finish it first.");

        std::vector<pluginparam::Point> pluginPoints;

        if (target.kind == AutomationTargetKind::plugin)
        {
            pluginPoints.reserve (points.size());

            for (auto& point : points)
                pluginPoints.push_back ({ point.timeSeconds, point.value, point.curve });

            const auto problem = pluginparam::validatePoints (pluginPoints);

            if (problem.isNotEmpty())
                return setAutomationError (error, lastError, problem);
        }
        else if (! points.empty()
                 && ! validateAutomationPoints (target.parameter, points, error, lastError))
        {
            return false;
        }

        juce::UndoManager* um = &edit->getUndoManager();

        switch (target.kind)
        {
            case AutomationTargetKind::track:
            {
                auto* track = getTrack (target.index);

                if (track == nullptr)
                    return setAutomationError (error, lastError, "No such track.");

                if (isTrackInLinkGroup (target.index))
                    return setAutomationError (error, lastError,
                                               "Track belongs to a linked pair; use the pair automation API.");

                auto* parameterToWrite = trackAutomationParameter (*track, target.parameter);

                if (parameterToWrite == nullptr)
                    return setAutomationError (error, lastError,
                                               "This track has no "
                                                   + automationParameterLabel (target.parameter)
                                                   + " parameter.");

                um->beginNewTransaction (transactionName);
                writeAutomationCurve (*parameterToWrite, target.parameter, points, 0, 1, false, um);
                parameterToWrite->updateToFollowCurve (edit->getTransport().getPosition());
                break;
            }

            case AutomationTargetKind::master:
            {
                auto* parameterToWrite = masterAutomationParameter (*edit, target.parameter);

                if (parameterToWrite == nullptr)
                    return setAutomationError (error, lastError,
                                               "This session has no master "
                                                   + automationParameterLabel (target.parameter)
                                                   + " parameter.");

                um->beginNewTransaction (transactionName);
                writeAutomationCurve (*parameterToWrite, target.parameter, points, 0, 1, false, um);

                if (target.parameter == AutomationParameter::Volume)
                    applyMasterGain();
                else
                    parameterToWrite->updateToFollowCurve (edit->getTransport().getPosition());
                break;
            }

            case AutomationTargetKind::pair:
            {
                std::vector<PairAutomationTarget> targets;
                int memberCount = 0;
                const auto resolveError = resolvePairAutomationTargets (
                    *this, target.index, target.parameter, targets, memberCount);

                if (resolveError.isNotEmpty())
                    return setAutomationError (error, lastError, resolveError);

                um->beginNewTransaction (transactionName);

                for (auto& pairTarget : targets)
                    writeAutomationCurve (*pairTarget.parameter, target.parameter, points,
                                          pairTarget.memberIndex, memberCount,
                                          target.parameter == AutomationParameter::Pan, um);

                for (auto& pairTarget : targets)
                    pairTarget.parameter->updateToFollowCurve (
                        edit->getTransport().getPosition());
                break;
            }

            case AutomationTargetKind::plugin:
            {
                juce::String resolveError;
                auto* parameter = resolvePluginParameterTarget (target.plugin, resolveError);

                if (parameter == nullptr)
                    return setAutomationError (error, lastError, resolveError);

                if (curvematch::curvesMatch (readPluginCurve (*parameter, *edit),
                                             pluginPoints,
                                             curvematch::CurveTolerance::apiNoOp))
                {
                    lastError.clear();
                    return true;   // identical curve: no undo, no save
                }

                um->beginNewTransaction (transactionName);
                writePluginCurve (*parameter, pluginPoints, um);
                parameter->getCurve().bypass = false;
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
                break;
            }
        }

        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::addAutomationPoint (const AutomationCurveTarget& target, double timeSeconds,
                                      float value, float curve, int& newIndex,
                                      juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        newIndex = -1;
        std::vector<AutomationPoint> points;

        if (! readAutomationTargetPoints (target, points, error))
            return false;

        if (! std::isfinite (timeSeconds) || timeSeconds < 0.0)
            return setAutomationError (error, lastError, "The point time must be >= 0.");

        if (! std::isfinite (value) || ! std::isfinite (curve))
            return setAutomationError (error, lastError, "The point is not a finite number.");

        AutomationPoint point;
        point.timeSeconds = timeSeconds;
        point.value = value;
        point.curve = curve;

        int index = (int) points.size();

        for (int i = 0; i < (int) points.size(); ++i)
            if (points[(size_t) i].timeSeconds > timeSeconds)
            {
                index = i;
                break;
            }

        points.insert (points.begin() + index, point);

        if (! writeAutomationTargetCurve (target, points, "Add automation point", error, persist))
            return false;

        newIndex = index;
        return true;
    }

    bool Session::moveAutomationPoint (const AutomationCurveTarget& target, int pointIndex,
                                       double timeSeconds, float value, juce::String& error,
                                       bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        std::vector<AutomationPoint> points;

        if (! readAutomationTargetPoints (target, points, error))
            return false;

        if (! juce::isPositiveAndBelow (pointIndex, (int) points.size()))
            return setAutomationError (error, lastError, "No such automation point.");

        if (! std::isfinite (timeSeconds) || timeSeconds < 0.0)
            return setAutomationError (error, lastError, "The point time must be >= 0.");

        if (! std::isfinite (value))
            return setAutomationError (error, lastError, "The point is not a finite number.");

        // Same values (within the curve tolerances) = NO-OP: no undo step, no save,
        // no graph restart (like `sameAutomationPoints`/clear on an empty curve).
        const auto& existingPoint = points[(size_t) pointIndex];

        if (std::abs (existingPoint.timeSeconds - timeSeconds) <= 1.0e-9
            && std::abs (existingPoint.value - value) <= 1.0e-6f)
        {
            lastError.clear();
            return true;
        }

        points[(size_t) pointIndex].timeSeconds = timeSeconds;
        points[(size_t) pointIndex].value = value;

        if (! writeAutomationTargetCurve (target, points, "Move automation point", error, persist))
            return false;

        return true;
    }

    bool Session::setAutomationPointCurve (const AutomationCurveTarget& target, int pointIndex,
                                           float curve, juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        std::vector<AutomationPoint> points;

        if (! readAutomationTargetPoints (target, points, error))
            return false;

        if (! juce::isPositiveAndBelow (pointIndex, (int) points.size()))
            return setAutomationError (error, lastError, "No such automation point.");

        if (! std::isfinite (curve))
            return setAutomationError (error, lastError, "The point is not a finite number.");

        // Same shape = NO-OP (no undo step, no save).
        if (std::abs (points[(size_t) pointIndex].curve - curve) <= 1.0e-6f)
        {
            lastError.clear();
            return true;
        }

        points[(size_t) pointIndex].curve = curve;

        if (! writeAutomationTargetCurve (target, points, "Curve shape", error, persist))
            return false;

        return true;
    }

    bool Session::deleteAutomationPoint (const AutomationCurveTarget& target, int pointIndex,
                                         juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        std::vector<AutomationPoint> points;

        if (! readAutomationTargetPoints (target, points, error))
            return false;

        if (! juce::isPositiveAndBelow (pointIndex, (int) points.size()))
            return setAutomationError (error, lastError, "No such automation point.");

        points.erase (points.begin() + pointIndex);

        if (! writeAutomationTargetCurve (target, points, "Delete automation point", error,
                                          persist))
            return false;

        return true;
    }

    bool Session::clearAutomationCurve (const AutomationCurveTarget& target, juce::String& error,
                                        bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        std::vector<AutomationPoint> points;

        if (! readAutomationTargetPoints (target, points, error))
            return false;

        if (points.empty())
        {
            lastError.clear();
            return true;   // already empty: no undo step, no save (UX §3.4)
        }

        if (! writeAutomationTargetCurve (target, {}, "Clear automation curve", error, persist))
            return false;

        return true;
    }

    //==============================================================================
    // Track volume automation — legacy wrappers over the generic track core above
    // (the undo wording and every validation error stay exactly as before). They
    // intentionally BYPASS the linked-pair refusal of the generic API so existing
    // recipes/`automation[]` keep applying to a pair member (recipe v4, P2-1c, will
    // close that per-member conflict).

    bool Session::setTrackVolumeAutomation (int trackIndex,
                                            const std::vector<VolumeAutomationPoint>& points,
                                            juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        std::vector<AutomationPoint> generic;
        generic.reserve (points.size());

        for (auto& point : points)
            generic.push_back ({ point.timeSeconds, point.gainDb, point.curve });

        return setTrackAutomationInternal (trackIndex, AutomationParameter::Volume, generic,
                                           error, persist, /*allowLinkedPairMember*/ true);
    }

    bool Session::clearTrackVolumeAutomation (int trackIndex, juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        return clearTrackAutomationInternal (trackIndex, AutomationParameter::Volume, error,
                                             persist, /*allowLinkedPairMember*/ true);
    }

    bool Session::offsetTrackVolumeAutomation (int trackIndex, float deltaDb, juce::String& error,
                                               bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        return offsetTrackAutomationInternal (trackIndex, AutomationParameter::Volume, deltaDb,
                                              error, persist, /*allowLinkedPairMember*/ true);
    }

    bool Session::beginTrackVolumeAutomationGesture (int trackIndex, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        // Legacy track-volume view of the generalized offset gesture (P2-1b): same
        // transaction name ("Offset track volume automation"), same validation and
        // error strings; a pair member stays allowed for backward compatibility.
        return beginAutomationOffsetGestureInternal (AutomationScope::track, trackIndex,
                                                     AutomationParameter::Volume, error,
                                                     /*allowLinkedPairMember*/ true);
    }

    bool Session::endTrackVolumeAutomationGesture()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        return endAutomationOffsetGesture();
    }

    //==============================================================================
    // P2-1b: generalized automation offset gesture (Read + curve trim; FR-AUT-4 UX
    // §4.4). Track volume keeps the legacy wrapper wording above; track pan, master
    // volume and master pan use this path. A pair's offset gesture stays with the
    // pair automation API.
    bool Session::isOffsetGestureActiveFor (AutomationScope scope, int trackIndex,
                                            AutomationParameter parameter) const noexcept
    {
        if (! offsetGesture.active || offsetGesture.scope != scope
            || offsetGesture.parameter != parameter)
            return false;

        return scope == AutomationScope::master || offsetGesture.trackIndex == trackIndex;
    }

    bool Session::beginAutomationOffsetGesture (AutomationScope scope, int trackIndex,
                                                AutomationParameter parameter,
                                                juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        return beginAutomationOffsetGestureInternal (scope, trackIndex, parameter, error,
                                                     /*allowLinkedPairMember*/ false);
    }

    bool Session::beginAutomationOffsetGestureInternal (AutomationScope scope, int trackIndex,
                                                        AutomationParameter parameter,
                                                        juce::String& error,
                                                        bool allowLinkedPairMember)
    {
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (automationPass.active)
            return setAutomationError (error, lastError,
                                       "An automation write pass is active; finish it first.");

        if (scope == AutomationScope::track)
        {
            auto* track = getTrack (trackIndex);

            if (track == nullptr)
                return setAutomationError (error, lastError, "No such track.");

            if (! allowLinkedPairMember && isTrackInLinkGroup (trackIndex))
                return setAutomationError (error, lastError,
                                           "Track belongs to a linked pair; use the pair automation API.");

            if (trackAutomationParameter (*track, parameter) == nullptr)
                return setAutomationError (error, lastError, "This track has no "
                                                                + automationParameterLabel (parameter)
                                                                + " parameter.");
        }
        else
        {
            if (masterAutomationParameter (*edit, parameter) == nullptr)
                return setAutomationError (error, lastError, "This session has no master "
                                                                + automationParameterLabel (parameter)
                                                                + " parameter.");
        }

        // An abandoned gesture must not leak into this one.
        if (offsetGesture.active)
            endAutomationOffsetGesture();

        offsetGesture = {};
        offsetGesture.active = true;
        offsetGesture.scope = scope;
        offsetGesture.trackIndex = scope == AutomationScope::master ? -1 : trackIndex;
        offsetGesture.parameter = parameter;

        // The ONE transaction the whole drag shares. JUCE creates it on the first
        // recorded change, so a gesture that moves nothing leaves no undo step.
        const auto scopeName = scope == AutomationScope::master ? "Master" : "Track";
        edit->getUndoManager().beginNewTransaction (
            automationTransactionName (scopeName, parameter, "Offset"));
        lastError.clear();
        return true;
    }

    bool Session::offsetAutomation (AutomationScope scope, int trackIndex,
                                    AutomationParameter parameter, float delta,
                                    juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        if (scope == AutomationScope::master)
            return offsetMasterAutomation (parameter, delta, error, persist);

        return offsetTrackAutomationInternal (trackIndex, parameter, delta, error, persist,
                                              /*allowLinkedPairMember*/ false);
    }

    bool Session::endAutomationOffsetGesture()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (! offsetGesture.active)
            return false;

        const auto changed = offsetGesture.changed;
        offsetGesture = {};

        if (! changed || edit == nullptr)
            return true;   // an empty drag writes nothing

        // Seal the drag's ONE transaction (the next edit starts its own step).
        // The message-thread value is NOT refreshed with `updateToFollowCurve` here:
        // Tracktion records through the undo manager inside it, which turned the
        // drag's undo into an unplayable step (and an empty transaction on top). The
        // curve edits already notify the parameter (`curveHasChanged`) and during
        // playback the audio side drives the value from the curve every block - which
        // is exactly the state a fader drag can happen in.
        edit->getUndoManager().beginNewTransaction();

        save();
        notifyChanged();
        return true;
    }

    //==============================================================================
    // P2-1b: automation modes (FR-AUT-3) — per target (`Track::automationMode`;
    // volume and pan share it; the master track separately), persisted in the Edit,
    // never touching curve points.
    namespace
    {
        te::AutomationMode toEngineAutomationMode (Session::AutomationMode mode)
        {
            switch (mode)
            {
                case Session::AutomationMode::read:  return te::AutomationMode::read;
                case Session::AutomationMode::touch: return te::AutomationMode::touch;
                case Session::AutomationMode::latch: return te::AutomationMode::latch;
                case Session::AutomationMode::write: return te::AutomationMode::write;
            }

            return te::AutomationMode::read;
        }

        Session::AutomationMode fromEngineAutomationMode (te::AutomationMode mode)
        {
            switch (mode)
            {
                case te::AutomationMode::read:  return Session::AutomationMode::read;
                case te::AutomationMode::touch: return Session::AutomationMode::touch;
                case te::AutomationMode::latch: return Session::AutomationMode::latch;
                case te::AutomationMode::write: return Session::AutomationMode::write;
            }

            return Session::AutomationMode::read;
        }

        /** P2-2b/P2-2d: identity of a plugin write target (the optional plugin/typeId
            strings are part of the identity and compared trimmed/case-insensitively,
            consistent with capture/parse/apply). */
        bool samePluginWriteTarget (const Session::PluginParameterTarget& a,
                                    const Session::PluginParameterTarget& b) noexcept
        {
            if (a.master != b.master || a.trackIndex != b.trackIndex
                || a.builtin != b.builtin || a.pluginIndex != b.pluginIndex
                || a.paramID != b.paramID || a.clipIndex != b.clipIndex)
                return false;

            return pluginparam::sameIdentity (a, b);
        }

        /** Defined later in this file (P2-2a helper); forward-declared for the
            play-start punch-in scan. */
        bool isProtectedPluginForAutomation (te::Plugin& plugin);

        /** Defined later in this file (P2-2 review D5); forward-declared for the
            play-start punch-in scan. */
        bool listHasActiveAutomationCurve (te::PluginList& list);
    }

    Session::AutomationMode Session::automationModeFor (AutomationScope scope, int trackIndex) const
    {
        if (edit == nullptr)
            return AutomationMode::read;

        if (scope == AutomationScope::master)
        {
            if (auto* masterTrack = edit->getMasterTrack())
                return fromEngineAutomationMode (masterTrack->automationMode.get());

            return AutomationMode::read;
        }

        if (auto* track = getTrack (trackIndex))
            return fromEngineAutomationMode (track->automationMode.get());

        return AutomationMode::read;
    }

    Session::AutomationMode Session::getAutomationMode (int trackIndex) const
    {
        return automationModeFor (AutomationScope::track, trackIndex);
    }

    Session::AutomationMode Session::getMasterAutomationMode() const
    {
        return automationModeFor (AutomationScope::master, -1);
    }

    bool Session::setAutomationMode (int trackIndex, AutomationMode mode, juce::String& error,
                                     bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! automation::isValidMode (mode))
            return setAutomationError (error, lastError, "Invalid automation mode.");

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return setAutomationError (error, lastError, "No such track.");

        if (automationPass.active)
            return setAutomationError (error, lastError,
                                       "An automation write pass is active; finish it first.");

        const auto engineMode = toEngineAutomationMode (mode);

        if (track->automationMode.get() == engineMode)
        {
            lastError.clear();
            return true;
        }

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction ("Automation mode");
        track->automationMode = engineMode;

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::setMasterAutomationMode (AutomationMode mode, juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! automation::isValidMode (mode))
            return setAutomationError (error, lastError, "Invalid automation mode.");

        auto* masterTrack = edit->getMasterTrack();

        if (masterTrack == nullptr)
            return setAutomationError (error, lastError, "No such master track.");

        if (automationPass.active)
            return setAutomationError (error, lastError,
                                       "An automation write pass is active; finish it first.");

        const auto engineMode = toEngineAutomationMode (mode);

        if (masterTrack->automationMode.get() == engineMode)
        {
            lastError.clear();
            return true;
        }

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction ("Automation mode");
        masterTrack->automationMode = engineMode;

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    //==============================================================================
    // P2-1b: write-on-move (FR-AUT-4/5). The engine's AutomationRecordManager does
    // the point recording on the message thread (10 Hz flush, simplify on punch-out);
    // the Session owns the ONE pass transaction ("Automation pass") and the save.
    te::AutomatableParameter* Session::resolveAutomationParameter (
        AutomationScope scope, int trackIndex, AutomationParameter parameter) const
    {
        if (edit == nullptr)
            return nullptr;

        if (scope == AutomationScope::master)
            return masterAutomationParameter (*edit, parameter);

        if (auto* track = getTrack (trackIndex))
            return trackAutomationParameter (*track, parameter);

        return nullptr;
    }

    bool Session::isAutomationRecording (int trackIndex,
                                         AutomationParameter parameter) const
    {
        auto* ap = resolveAutomationParameter (AutomationScope::track, trackIndex, parameter);
        return ap != nullptr && ap->isCurrentlyRecording();
    }

    bool Session::isAutomationRecording (int trackIndex) const
    {
        return isAutomationRecording (trackIndex, AutomationParameter::Volume)
               || isAutomationRecording (trackIndex, AutomationParameter::Pan);
    }

    bool Session::isMasterAutomationRecording (AutomationParameter parameter) const
    {
        auto* ap = resolveAutomationParameter (AutomationScope::master, -1, parameter);
        return ap != nullptr && ap->isCurrentlyRecording();
    }

    bool Session::isMasterAutomationRecording() const
    {
        return isMasterAutomationRecording (AutomationParameter::Volume)
               || isMasterAutomationRecording (AutomationParameter::Pan);
    }

    float Session::getAutomationValue (AutomationScope scope, int trackIndex,
                                       AutomationParameter parameter) const
    {
        if (auto* ap = resolveAutomationParameter (scope, trackIndex, parameter))
            return automation::curveValueToValue (parameter, ap->getCurrentValue());

        return 0.0f;
    }

    void Session::forceAutomationReadWriteFlags()
    {
        if (edit == nullptr)
            return;

        auto& manager = edit->getAutomationRecordManager();

        if (! manager.isReadingAutomation())
            manager.setReadingAutomation (true);

        if (! manager.isWritingAutomation())
            manager.setWritingAutomation (true);
    }

    void Session::beginAutomationPassForPlayStart()
    {
        // NOTE: no `isPlaying()` guard here: `restoreTransportAfterOfflineRender`
        // calls this to make sure a pass exists before re-asserting `transport.play`
        // (the transport may still report playing after the render freed the context).
        // `Session::play()` guards with `! isPlaying()` itself.
        if (edit == nullptr || automationPass.active)
            return;

        bool anyTrackWrite = false;

        for (int index = 0; index < getNumAudioTracks(); ++index)
        {
            if (automationModeFor (AutomationScope::track, index) != AutomationMode::write)
                continue;

            auto* track = getTrack (index);

            if (track == nullptr)
                continue;

            if (auto* volume = track->getVolumePlugin())
            {
                const bool volCurve = volume->volParam != nullptr && volume->volParam->hasAutomationPoints();
                const bool panCurve = volume->panParam != nullptr && volume->panParam->hasAutomationPoints();

                if (volCurve || panCurve)
                {
                    anyTrackWrite = true;
                    break;
                }
            }

            // P2-2b: the engine's `punchInWriteParams` also punches in every
            // automatable plugin parameter on a Write-mode track (owner track =
            // this track), so a plugin curve opens the same pass at play start.
            if (listHasActiveAutomationCurve (track->pluginList))
            {
                anyTrackWrite = true;
                break;
            }

            if (anyTrackWrite)
                break;
        }

        const bool masterWrite = automationModeFor (AutomationScope::master, -1) == AutomationMode::write;
        const bool masterVolCurve = masterWrite
                                    && ! getMasterAutomation (AutomationParameter::Volume).empty();
        const bool masterPanCurve = masterWrite
                                    && ! getMasterAutomation (AutomationParameter::Pan).empty();

        if (! anyTrackWrite && ! masterVolCurve && ! masterPanCurve)
            return;

        automationPass = {};
        automationPass.active = true;
        automationPass.autoPunchIn = true;
        automationPass.persist = true;
        automationPass.startSeconds = edit->getTransport().getPosition().inSeconds();
        automationPass.masterWriteLatch = masterWrite;
        automationPass.masterAutoPunchInPending[0] = masterVolCurve;
        automationPass.masterAutoPunchInPending[1] = masterPanCurve;
        automationPass.pendingMasterAutoGestures = masterVolCurve || masterPanCurve;

        // ONE transaction for the whole pass. JUCE creates it on the first engine
        // action (10 Hz flush / punch-out); an empty pass leaves nothing behind.
        edit->getUndoManager().beginNewTransaction ("Automation pass");
    }

    void Session::armPendingMasterAutoWriteGestures()
    {
        if (edit == nullptr || ! automationPass.active
            || ! automationPass.pendingMasterAutoGestures || ! isPlaying())
            return;

        // The engine's `punchInWriteParams` only reaches plugins with an owner track,
        // so the master's parameters are punched in here (Write mode + existing curve).
        // NOTE: the master is only "punched in" once the parameter actually records.
        for (int i = 0; i < 2; ++i)
        {
            if (! automationPass.masterAutoPunchInPending[i]
                || automationPass.masterAutoGestureOpen[i])
                continue;

            const auto parameter = i == 0 ? AutomationParameter::Volume : AutomationParameter::Pan;
            automationPass.masterAutoPunchInPending[i] = false;

            if (auto* ap = masterAutomationParameter (*edit, parameter))
            {
                ap->parameterChangeGestureBegin();
                automationPass.masterAutoGestureOpen[i] = true;

                if (ap->isCurrentlyRecording())
                    automationPass.masterPunchedIn = true;
            }
        }

        automationPass.pendingMasterAutoGestures = false;
    }

    void Session::recordAutomationPassActivity()
    {
        if (! automationPass.active || edit == nullptr)
            return;

        auto& manager = edit->getAutomationRecordManager();

        if (manager.isRecordingAutomation())
            automationPass.sawRecording = true;

        if (automationPass.plugin)
        {
            // P2-2b: plugin parameter pass — the engine reports recording per
            // parameter (`isCurrentlyRecording` / `isParameterRecording`).
            juce::String resolveError;
            auto* parameter = resolvePluginParameterTarget (automationPass.pluginTarget,
                                                            resolveError);

            if (parameter != nullptr
                && (parameter->isCurrentlyRecording()
                    || manager.isParameterRecording (parameter)))
                automationPass.sawRecording = true;
        }
        else if (automationPass.scope == AutomationScope::master)
        {
            if (isMasterAutomationRecording (automationPass.parameter))
            {
                automationPass.sawRecording = true;
                automationPass.masterPunchedIn = true;
            }
        }
        else if (isAutomationRecording (automationPass.trackIndex, automationPass.parameter))
        {
            automationPass.sawRecording = true;
        }

        // Write punch-in for the master (any parameter) — only recorded targets may
        // later mirror the write -> latch switch.
        if (automationPass.masterWriteLatch
            && (isMasterAutomationRecording (AutomationParameter::Volume)
                || isMasterAutomationRecording (AutomationParameter::Pan)))
        {
            automationPass.sawRecording = true;
            automationPass.masterPunchedIn = true;
        }
    }

    void Session::endAutomationPassEngineGestures()
    {
        if (! automationPass.active || edit == nullptr)
            return;

        // Capture whether a master parameter actually recorded BEFORE ending the
        // gestures/punch-out (a master Write target is only mirrored to Latch when it
        // really wrote something in this pass).
        if (isMasterAutomationRecording (AutomationParameter::Volume)
            || isMasterAutomationRecording (AutomationParameter::Pan))
            automationPass.masterPunchedIn = true;

        if (automationPass.gestureOpen)
        {
            if (automationPass.plugin)
            {
                juce::String resolveError;

                if (auto* parameter = resolvePluginParameterTarget (automationPass.pluginTarget,
                                                                     resolveError))
                    parameter->parameterChangeGestureEnd();
            }
            else
            {
                if (auto* ap = resolveAutomationParameter (automationPass.scope,
                                                           automationPass.trackIndex,
                                                           automationPass.parameter))
                    ap->parameterChangeGestureEnd();

                if (automationPass.scope == AutomationScope::master)
                {
                    const auto index = static_cast<int> (automationPass.parameter);

                    if (index >= 0 && index < 2)
                        automationPass.masterAutoGestureOpen[index] = false;
                }
            }

            automationPass.gestureOpen = false;
        }

        // Any still-open master write-punch-in gesture (never adopted by a drag).
        for (int i = 0; i < 2; ++i)
        {
            if (! automationPass.masterAutoGestureOpen[i])
                continue;

            const auto parameter = i == 0 ? AutomationParameter::Volume : AutomationParameter::Pan;

            if (auto* ap = masterAutomationParameter (*edit, parameter))
                ap->parameterChangeGestureEnd();

            automationPass.masterAutoGestureOpen[i] = false;
        }
    }

    bool Session::beginAutomationWrite (AutomationScope scope, int trackIndex,
                                        AutomationParameter parameter, juce::String& error,
                                        bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (isRecording())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded while a take is rolling.");

        if (! isPlaying())
            return setAutomationError (error, lastError,
                                       "The transport is not playing; automation is not recorded.");

        if (edit->isRendering())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded during an offline render.");

        auto* parameterToWrite = resolveAutomationParameter (scope, trackIndex, parameter);

        if (parameterToWrite == nullptr)
        {
            if (scope == AutomationScope::master)
                return setAutomationError (error, lastError, "This session has no master "
                                                                + automationParameterLabel (parameter)
                                                                + " parameter.");

            if (getTrack (trackIndex) == nullptr)
                return setAutomationError (error, lastError, "No such track.");

            return setAutomationError (error, lastError, "This track has no "
                                                            + automationParameterLabel (parameter)
                                                            + " parameter.");
        }

        if (scope == AutomationScope::track && isTrackInLinkGroup (trackIndex))
            return setAutomationError (error, lastError,
                                       "Track belongs to a linked pair; use the pair automation API.");

        const auto mode = automationModeFor (scope, trackIndex);

        if (! automation::writesOnValueChange (isPlaying(), mode, isRecording()))
            return setAutomationError (error, lastError,
                                       "Automation mode is Read; nothing is recorded.");

        // An offset gesture cannot overlap a write pass.
        if (offsetGesture.active)
            endAutomationOffsetGesture();

        if (automationPass.active && automationPass.plugin)
            return setAutomationError (error, lastError,
                                       "An automation write pass is already active.");

        if (automationPass.active)
        {
            const bool sameTarget = automationPass.scope == scope
                                    && automationPass.parameter == parameter
                                    && (scope == AutomationScope::master
                                        || automationPass.trackIndex == trackIndex);

            // Same open gesture: idempotent (never a second gestureBegin — the engine
            // asserts one gesture at a time per parameter).
            if (automationPass.gestureOpen)
            {
                if (sameTarget)
                {
                    lastError.clear();
                    return true;
                }

                return setAutomationError (error, lastError,
                                           "An automation write pass is already active.");
            }

            // Adopt the open pass (Write play-start punch-in, or latch continuing after
            // its previous gesture): the transaction is already open.
            if (! automationPass.autoPunchIn && ! sameTarget)
                return setAutomationError (error, lastError,
                                           "An automation write pass is already active.");

            automationPass.scope = scope;
            automationPass.trackIndex = scope == AutomationScope::master ? -1 : trackIndex;
            automationPass.parameter = parameter;
            automationPass.persist = persist;
            automationPass.gestureOpen = true;
            // Keep `dirty`/`sawRecording` from a previous gesture of the same pass
            // (latch re-arm): the pass is saved once at its end, never lost here.

            // Make sure the master Write play-start punch-in gesture exists before
            // checking whether it is already open (it is armed right after play).
            armPendingMasterAutoWriteGestures();

            // The master's Write play-start punch-in already began the engine gesture.
            const int masterIndex = scope == AutomationScope::master
                                        ? static_cast<int> (parameter)
                                        : -1;
            const bool engineGestureAlreadyOpen = masterIndex >= 0 && masterIndex < 2
                                                  && automationPass.masterAutoGestureOpen[masterIndex];

            if (! engineGestureAlreadyOpen)
                parameterToWrite->parameterChangeGestureBegin();

            if (scope == AutomationScope::master && parameterToWrite->isCurrentlyRecording())
                automationPass.masterPunchedIn = true;

            auto& manager = edit->getAutomationRecordManager();
            automationPass.sawRecording = automationPass.sawRecording
                                          || manager.isRecordingAutomation()
                                          || parameterToWrite->isCurrentlyRecording();
            lastError.clear();
            return true;
        }

        automationPass = {};
        automationPass.active = true;
        automationPass.scope = scope;
        automationPass.trackIndex = scope == AutomationScope::master ? -1 : trackIndex;
        automationPass.parameter = parameter;
        automationPass.gestureOpen = true;
        automationPass.persist = persist;
        automationPass.startSeconds = edit->getTransport().getPosition().inSeconds();
        automationPass.masterWriteLatch = scope == AutomationScope::master
                                          && mode == AutomationMode::write;

        // ONE transaction for the whole pass; JUCE creates it on the first engine
        // action, so a pass that records nothing leaves no undo step.
        edit->getUndoManager().beginNewTransaction ("Automation pass");

        parameterToWrite->parameterChangeGestureBegin();

        if (scope == AutomationScope::master && parameterToWrite->isCurrentlyRecording())
            automationPass.masterPunchedIn = true;

        auto& manager = edit->getAutomationRecordManager();
        automationPass.sawRecording = manager.isRecordingAutomation()
                                      || parameterToWrite->isCurrentlyRecording();
        lastError.clear();
        return true;
    }

    bool Session::updateAutomationWrite (AutomationScope scope, int trackIndex,
                                         AutomationParameter parameter, float value,
                                         juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (automationPass.active && automationPass.plugin)
            return setAutomationError (error, lastError,
                                       "An automation write pass is already active.");

        if (! automationPass.active || ! automationPass.gestureOpen
            || automationPass.scope != scope || automationPass.parameter != parameter
            || (scope == AutomationScope::track && automationPass.trackIndex != trackIndex))
            return setAutomationError (error, lastError,
                                       "No automation write gesture is active for this parameter.");

        if (isRecording())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded while a take is rolling.");

        if (! isPlaying())
            return setAutomationError (error, lastError,
                                       "The transport is not playing; automation is not recorded.");

        if (edit->isRendering())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded during an offline render.");

        if (! std::isfinite (value))
            return setAutomationError (error, lastError, "The value is not a finite number.");

        auto* parameterToWrite = resolveAutomationParameter (scope, trackIndex, parameter);

        if (parameterToWrite == nullptr)
            return setAutomationError (error, lastError, "The automation parameter is not available.");

        float curveValue = 0.0f;

        if (parameter == AutomationParameter::Volume)
        {
            // Volume parameter units are dB; -100 (and anything below) is the mute
            // detent = fader position 0.
            curveValue = value <= -100.0f
                             ? 0.0f
                             : automation::valueToCurveValue (parameter, value);
        }
        else
        {
            curveValue = automation::valueToCurveValue (parameter, value);
        }

        const auto oldValue = parameterToWrite->getCurrentValue();

        // The engine records the value into the pass transaction (message thread only;
        // playing + writing flag). Never a save/restart/curve refresh here.
        parameterToWrite->setParameter (curveValue, juce::sendNotification);

        auto& manager = edit->getAutomationRecordManager();
        automationPass.sawRecording = automationPass.sawRecording
                                      || manager.isRecordingAutomation()
                                      || parameterToWrite->isCurrentlyRecording();

        if (scope == AutomationScope::master
            && (parameterToWrite->isCurrentlyRecording()
                || manager.isParameterRecording (parameterToWrite)))
            automationPass.masterPunchedIn = true;

        if (parameterToWrite->getCurrentValue() != oldValue)
            automationPass.dirty = true;

        lastError.clear();
        return true;
    }

    bool Session::endAutomationWrite (AutomationScope scope, int trackIndex,
                                      AutomationParameter parameter, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! automationPass.active || automationPass.plugin
            || automationPass.scope != scope
            || automationPass.parameter != parameter
            || (scope == AutomationScope::track && automationPass.trackIndex != trackIndex))
            return setAutomationError (error, lastError,
                                       "No automation write gesture is active for this parameter.");

        if (automationPass.gestureOpen)
        {
            if (scope == AutomationScope::master && isMasterAutomationRecording (parameter))
                automationPass.masterPunchedIn = true;

            if (auto* ap = resolveAutomationParameter (scope, trackIndex, parameter))
                ap->parameterChangeGestureEnd();

            automationPass.gestureOpen = false;

            if (scope == AutomationScope::master)
            {
                const auto index = static_cast<int> (parameter);

                if (index >= 0 && index < 2)
                    automationPass.masterAutoGestureOpen[index] = false;
            }

            // The engine's punch-out switches a TRACK's mode write -> latch via its
            // owner track; master parameters have no owner track, so mirror it here
            // ONLY when the master actually recorded in this pass (inside the pass
            // transaction, so undo reverts the mode too).
            if (automationPass.masterWriteLatch && automationPass.masterPunchedIn
                && automationModeFor (AutomationScope::master, -1) == AutomationMode::write)
                if (auto* masterTrack = edit->getMasterTrack())
                    masterTrack->automationMode = te::AutomationMode::latch;
        }

        auto& manager = edit->getAutomationRecordManager();

        // Latch (or another auto-punched parameter) is still recording: the pass
        // stays open until the transport stops; no save yet.
        if (manager.isRecordingAutomation())
        {
            recordAutomationPassActivity();
            lastError.clear();
            return true;
        }

        finishAutomationPass (/*saveIfDirty*/ true);
        lastError.clear();
        return true;
    }

    //==============================================================================
    // P2-2b: plugin parameter write-on-move (FR-AUT-8 phase 2). Track effect
    // parameters share Track::automationMode with volume/pan; the pass is the SAME
    // "Automation pass" transaction, written through the engine's
    // AutomatableParameter gesture + setParameter (native value via
    // pluginparam::normalisedToNative). Master plugin parameters refuse write.
    bool Session::beginPluginAutomationWrite (const PluginParameterTarget& target,
                                              juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (target.master)
            return setAutomationError (error, lastError,
                                       "Master plugin parameters do not support write-on-move.");

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return setAutomationError (error, lastError, resolveError);

        if (isRecording())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded while a take is rolling.");

        if (! isPlaying())
            return setAutomationError (error, lastError,
                                       "The transport is not playing; automation is not recorded.");

        if (edit->isRendering())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded during an offline render.");

        const auto mode = automationModeFor (AutomationScope::track, target.trackIndex);

        if (! automation::writesOnValueChange (isPlaying(), mode, isRecording()))
            return setAutomationError (error, lastError,
                                       "Automation mode is Read; nothing is recorded.");

        // An offset gesture cannot overlap a write pass.
        if (offsetGesture.active)
            endAutomationOffsetGesture();

        if (automationPass.active)
        {
            // A volume/pan gesture may not overlap a plugin pass.
            if (automationPass.plugin && automationPass.gestureOpen)
            {
                if (samePluginWriteTarget (automationPass.pluginTarget, target))
                {
                    lastError.clear();
                    return true;
                }

                return setAutomationError (error, lastError,
                                           "An automation write pass is already active.");
            }

            if (automationPass.plugin)
            {
                // Same latch-continuing plugin target may re-arm its gesture.
                if (! samePluginWriteTarget (automationPass.pluginTarget, target))
                    return setAutomationError (error, lastError,
                                               "An automation write pass is already active.");
            }
            else
            {
                // A volume/pan gesture is open, or an existing non-auto pass belongs
                // to another target: refuse.
                if (automationPass.gestureOpen || ! automationPass.autoPunchIn)
                    return setAutomationError (error, lastError,
                                               "An automation write pass is already active.");
            }

            // Adopt the open pass (Write play-start punch-in or latch re-arm).
            automationPass.plugin = true;
            automationPass.pluginTarget = target;
            automationPass.scope = AutomationScope::track;
            automationPass.trackIndex = target.trackIndex;
            automationPass.parameter = AutomationParameter::Volume;
            automationPass.persist = persist;
            automationPass.gestureOpen = true;

            parameter->parameterChangeGestureBegin();

            auto& manager = edit->getAutomationRecordManager();
            automationPass.sawRecording = automationPass.sawRecording
                                          || manager.isRecordingAutomation()
                                          || parameter->isCurrentlyRecording()
                                          || manager.isParameterRecording (parameter);
            lastError.clear();
            return true;
        }

        automationPass = {};
        automationPass.active = true;
        automationPass.plugin = true;
        automationPass.pluginTarget = target;
        automationPass.scope = AutomationScope::track;
        automationPass.trackIndex = target.trackIndex;
        automationPass.parameter = AutomationParameter::Volume;
        automationPass.gestureOpen = true;
        automationPass.persist = persist;
        automationPass.startSeconds = edit->getTransport().getPosition().inSeconds();

        // ONE transaction for the whole pass; JUCE creates it on the first engine
        // action, so a pass that records nothing leaves no undo step.
        edit->getUndoManager().beginNewTransaction ("Automation pass");

        parameter->parameterChangeGestureBegin();

        auto& manager = edit->getAutomationRecordManager();
        automationPass.sawRecording = manager.isRecordingAutomation()
                                      || parameter->isCurrentlyRecording()
                                      || manager.isParameterRecording (parameter);
        lastError.clear();
        return true;
    }

    bool Session::updatePluginAutomationWrite (const PluginParameterTarget& target,
                                               float normalisedValue, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! automationPass.active || ! automationPass.plugin
            || ! automationPass.gestureOpen
            || ! samePluginWriteTarget (automationPass.pluginTarget, target))
            return setAutomationError (error, lastError,
                                       "No automation write gesture is active for this parameter.");

        if (isRecording())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded while a take is rolling.");

        if (! isPlaying())
            return setAutomationError (error, lastError,
                                       "The transport is not playing; automation is not recorded.");

        if (edit->isRendering())
            return setAutomationError (error, lastError,
                                       "Automation is not recorded during an offline render.");

        if (! std::isfinite (normalisedValue))
            return setAutomationError (error, lastError, "The value is not a finite number.");

        if (normalisedValue < pluginparam::minNormalised
            || normalisedValue > pluginparam::maxNormalised)
            return setAutomationError (error, lastError,
                                       "The normalised value " + juce::String (normalisedValue, 3)
                                           + " is outside 0 .. 1.");

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return setAutomationError (error, lastError,
                                       resolveError.isEmpty() ? "The automation parameter is not available."
                                                              : resolveError);

        const auto oldValue = parameter->getCurrentValue();
        const auto native = pluginparam::normalisedToNative (parameter->valueRange,
                                                             normalisedValue);

        // The engine records the value into the pass transaction (message thread
        // only; playing + writing flag). Never a save/restart/curve refresh here.
        parameter->setParameter (native, juce::sendNotification);

        auto& manager = edit->getAutomationRecordManager();
        automationPass.sawRecording = automationPass.sawRecording
                                      || manager.isRecordingAutomation()
                                      || parameter->isCurrentlyRecording()
                                      || manager.isParameterRecording (parameter);

        if (parameter->getCurrentValue() != oldValue)
            automationPass.dirty = true;

        lastError.clear();
        return true;
    }

    bool Session::endPluginAutomationWrite (const PluginParameterTarget& target,
                                            juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! automationPass.active || ! automationPass.plugin
            || ! samePluginWriteTarget (automationPass.pluginTarget, target))
            return setAutomationError (error, lastError,
                                       "No automation write gesture is active for this parameter.");

        if (automationPass.gestureOpen)
        {
            juce::String resolveError;

            if (auto* parameter = resolvePluginParameterTarget (automationPass.pluginTarget,
                                                                 resolveError))
                parameter->parameterChangeGestureEnd();

            automationPass.gestureOpen = false;
        }

        auto& manager = edit->getAutomationRecordManager();

        // Latch (or another auto-punched parameter) is still recording: the pass
        // stays open until the transport stops; no save yet.
        if (manager.isRecordingAutomation()
            || isPluginParameterAutomationRecording (automationPass.pluginTarget))
        {
            recordAutomationPassActivity();
            lastError.clear();
            return true;
        }

        finishAutomationPass (/*saveIfDirty*/ true);
        lastError.clear();
        return true;
    }

    bool Session::isPluginParameterAutomationRecording (const PluginParameterTarget& target) const
    {
        if (edit == nullptr)
            return false;

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return false;

        auto& manager = edit->getAutomationRecordManager();
        return parameter->isCurrentlyRecording() || manager.isParameterRecording (parameter);
    }

    float Session::getPluginParameterAutomationValue (const PluginParameterTarget& target) const
    {
        if (edit == nullptr)
            return 0.0f;

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return 0.0f;

        return pluginparam::nativeToNormalised (parameter->valueRange,
                                                parameter->getCurrentValue());
    }

    bool Session::finishAutomationPass (bool saveIfDirty)
    {
        if (! automationPass.active)
            return false;

        const auto pass = automationPass;
        bool dirty = pass.dirty || pass.sawRecording;

        if (edit != nullptr)
        {
            auto& manager = edit->getAutomationRecordManager();
            auto& um = edit->getUndoManager();

            if (manager.isRecordingAutomation())
                dirty = true;

            // Actual actions performed in the OPEN transaction (not the name of the
            // last completed one: a previous pass called "Automation pass" must not
            // make a new empty pass dirty).
            if (um.getNumActionsInCurrentTransaction() > 0)
                dirty = true;

            // Seal the pass transaction before any further action can join it.
            um.beginNewTransaction();
        }

        automationPass = {};

        if (edit != nullptr && dirty)
        {
            // Same synchronisation as after undo/redo: parameters follow the (new)
            // curve and the explicit `parameters` stream is pre-synced WITHOUT the undo
            // manager so the save's flush records no stray transaction.
            refreshAutomationAfterUndoRedo();

            if (saveIfDirty && pass.persist)
                save();

            notifyChanged();
        }

        return dirty;
    }

    void Session::finishAutomationPassAfterTransportStop (bool saveIfDirty)
    {
        if (! automationPass.active || edit == nullptr)
        {
            automationPass = {};
            return;
        }

        // End every engine gesture the pass owns, then punch out whatever still
        // records (latch / auto-punched params) — the engine's transport-change
        // listener does the same asynchronously; doing it synchronously guarantees the
        // actions land in the pass transaction before it is sealed.
        endAutomationPassEngineGestures();
        edit->getAutomationRecordManager().punchOut (false);

        if (automationPass.masterWriteLatch && automationPass.masterPunchedIn
            && automationModeFor (AutomationScope::master, -1) == AutomationMode::write)
            if (auto* masterTrack = edit->getMasterTrack())
                masterTrack->automationMode = te::AutomationMode::latch;

        finishAutomationPass (saveIfDirty);
    }

    void Session::abortAutomationPassForEditReplacement()
    {
        if (automationPass.active && edit != nullptr)
        {
            endAutomationPassEngineGestures();
            edit->getAutomationRecordManager().punchOut (false);
            edit->getUndoManager().beginNewTransaction();
        }

        automationPass = {};
        offsetGesture = {};
        automationWriteSuspendedForRecording = false;
    }

    void Session::abortAutomationPassForUndoRedo()
    {
        if (! automationPass.active)
            return;

        if (edit != nullptr)
        {
            endAutomationPassEngineGestures();
            edit->getAutomationRecordManager().punchOut (false);

            if (automationPass.masterWriteLatch && automationPass.masterPunchedIn
                && automationModeFor (AutomationScope::master, -1) == AutomationMode::write)
                if (auto* masterTrack = edit->getMasterTrack())
                    masterTrack->automationMode = te::AutomationMode::latch;
        }

        // No beginNewTransaction(): the upcoming undo()/redo() must pop this pass.
        automationPass = {};
    }

    void Session::suspendAutomationWriteForRecording()
    {
        if (edit == nullptr)
            return;

        // P2-2d follow-up (P2-2b m6): never touch/finalize the pass while an
        // offline render owns the Edit.
        if (edit->isRendering())
            return;

        if (automationPass.active)
            finishAutomationPassAfterTransportStop (/*saveIfDirty*/ true);

        auto& manager = edit->getAutomationRecordManager();

        if (manager.isRecordingAutomation())
            manager.punchOut (false);

        if (manager.isWritingAutomation())
            manager.setWritingAutomation (false);

        automationWriteSuspendedForRecording = true;
    }

    void Session::restoreAutomationWriteAfterRecording()
    {
        automationWriteSuspendedForRecording = false;

        if (edit != nullptr)
        {
            auto& manager = edit->getAutomationRecordManager();

            if (! manager.isWritingAutomation())
                manager.setWritingAutomation (true);
        }
    }

    std::vector<Session::VolumeAutomationPoint> Session::getTrackVolumeAutomation (
        int trackIndex) const
    {
        std::vector<VolumeAutomationPoint> legacy;

        for (auto& point : getTrackAutomation (trackIndex, AutomationParameter::Volume))
            legacy.push_back ({ point.timeSeconds, point.value, point.curve });

        return legacy;
    }

    bool Session::setMasterGainDb (float db)
    {
        if (rejectAbMeasurementMutation ("change the master gain"))
            return false;

        if (edit == nullptr)
            return false;

        masterGainDb = juce::jlimit (-100.0f, 12.0f, db);
        applyMasterGain();
        storeMasterState();
        notifyChanged();
        return true;
    }

    float Session::getMasterGainDb() const
    {
        return masterGainDb;
    }

    bool Session::setMasterPan (float pan)
    {
        if (rejectAbMeasurementMutation ("change the master pan"))
            return false;

        if (edit == nullptr)
            return false;

        if (auto volume = edit->getMasterVolumePlugin())
        {
            // P2-1a: a master pan curve is never overwritten/moved by the static
            // setter (the engine would move a single-point curve's point).
            if (auto parameter = edit->getMasterPanParameter();
                parameter != nullptr && parameter->hasAutomationPoints())
            {
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
                notifyChanged();
                return true;
            }

            volume->setPan (juce::jlimit (-1.0f, 1.0f, pan));
            notifyChanged();
            return true;
        }

        return false;
    }

    float Session::getMasterPan() const
    {
        if (edit != nullptr)
            if (auto volume = edit->getMasterVolumePlugin())
                return volume->getPan();

        return 0.0f;
    }

    bool Session::setMasterMute (bool shouldMute)
    {
        if (rejectAbMeasurementMutation ("change the master mute"))
            return false;

        if (edit == nullptr)
            return false;

        if (shouldMute)
        {
            // The mute node must exist in the master chain before we claim muted:
            // fail closed (no state change, error set) when it could not be created.
            ensureMasterLimiterPlugin();

            if (masterLimiterPlugin == nullptr)
            {
                lastError = "Could not create the master mute node in the master chain.";
                return false;
            }
        }

        masterMuted = shouldMute;
        applyMasterGain();
        storeMasterState();
        notifyChanged();
        return true;
    }

    bool Session::isMasterMuted() const
    {
        return masterMuted;
    }

    // Tracktion has no dedicated master mute node. Mute is applied by the
    // `MonitorLimiterPlugin` in the master chain, which zeroes the master bus in
    // monitoring AND offline rendering (`setMasterMuted`). That plugin runs BEFORE
    // `Edit::getMasterVolumePlugin()`, so neither the fader nor an active master
    // VOLUME AUTOMATION CURVE can override the mute: silence * gain is still
    // silence. The fader value itself stays in `masterGainDb` (the plugin stores the
    // real fader gain, never -100 dB) and the root properties `idMasterGain` /
    // `idMasterMuted` remain the source of truth for reopen.
    void Session::applyMasterGain()
    {
        if (edit == nullptr)
            return;

        if (auto volume = edit->getMasterVolumePlugin())
        {
            if (auto parameter = volume->volParam; parameter != nullptr
                                                   && parameter->hasAutomationPoints())
            {
                // A master volume curve drives the gain: do NOT write the static
                // fader value to the parameter here — the engine would move a
                // single-point curve's point to that explicit value.
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
            }
            else
            {
                volume->setVolumeDb (masterGainDb);
            }
        }

        syncMasterMuteToPlugin();
    }

    void Session::syncMasterMuteToPlugin()
    {
        if (edit == nullptr)
            return;

        // Master mute silences BOTH the mix and the reference A/B source: the mute
        // node (MonitorLimiterPlugin) zeroes the master buffer and the A/B plugin
        // gets the same flag (the A/B insert sits AFTER the limiter, so without it
        // the reference would bypass the mute). Scanning the live master list also
        // covers a limiter that applyMasterGain meets before it is cached.
        for (auto* plugin : edit->getMasterPluginList())
        {
            if (auto* limiter = dynamic_cast<MonitorLimiterPlugin*> (plugin))
                limiter->setMasterMuted (masterMuted);
            else if (auto* ab = dynamic_cast<AbReferencePlugin*> (plugin))
                ab->setMasterMuted (masterMuted);
        }
    }

    // The master volume plugin gain alone is not the source of truth for mute
    // (older builds stored -100 dB while muted, and the P2-1a mute node keeps the
    // real fader gain), so the real fader gain and the mute state are written to
    // the Edit's root state tree as first-class properties.
    void Session::storeMasterState()
    {
        if (edit == nullptr)
            return;

        edit->state.setProperty (idMasterGain, (double) masterGainDb, nullptr);
        edit->state.setProperty (idMasterMuted, masterMuted, nullptr);
    }

    //==============================================================================
    // Plugin hosting (FR-MIX-4/6, Epic 3)
    namespace
    {
        /** The `index`-th hosted (external) plugin on a track, skipping the
            engine's built-in volume/pan and level-meter plugins. */
        te::ExternalPlugin* externalPluginAt (te::AudioTrack& track, int index)
        {
            if (index < 0)
                return nullptr;

            int seen = 0;

            for (auto* plugin : track.pluginList)
                if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                    if (seen++ == index)
                        return external;

            return nullptr;
        }

        /** The `index`-th hosted (external) plugin on the master chain, excluding
            the monitoring limiter and the engine's level meter. */
        te::ExternalPlugin* masterExternalPluginAt (te::Edit& editToSearch, int index)
        {
            if (index < 0)
                return nullptr;

            int seen = 0;

            for (auto* plugin : editToSearch.getMasterPluginList())
            {
                if (plugin == nullptr)
                    continue;

                const auto type = plugin->getPluginType();

                if (isSystemMasterPluginType (type))
                    continue;

                if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                    if (seen++ == index)
                        return external;
            }

            return nullptr;
        }

        bool externalMissing (te::ExternalPlugin& external)
        {
            return external.isMissing() || external.getLoadError().isNotEmpty();
        }

        /** Makes sure a hosted plugin has its live instance before an editor (or
            its window) is asked to create a component. */
        void ensureExternalInstance (te::ExternalPlugin& external)
        {
            if (! externalMissing (external) && external.getAudioPluginInstance() == nullptr)
                external.initialiseFully();
        }

        /** Distinguishes "plugin has no editor" (null + no error) from a
            throwing createEditor. Ownership of a created editor stays with the
            caller (the Session slot). */
        struct EditorAcquireResult
        {
            std::unique_ptr<te::Plugin::EditorComponent> editor;
            juce::String error;
        };

        EditorAcquireResult createPluginEditorSafely (te::ExternalPlugin& external)
        {
            EditorAcquireResult result;

            try
            {
                result.editor = external.createEditor();
            }
            catch (...)
            {
                result.editor.reset();
                result.error = "Could not create the plugin editor.";
            }

            return result;
        }

        juce::MemoryBlock readExternalState (te::ExternalPlugin& external)
        {
            juce::MemoryBlock state;

            if (! external.isMissing())
            {
                if (auto* instance = external.getAudioPluginInstance())
                {
                    instance->suspendProcessing (true);
                    instance->getStateInformation (state);
                    instance->suspendProcessing (false);

                    if (state.getSize() > 0)
                        return state;
                }
            }

            // No live instance / missing: keep the Edit's own snapshot so a capture
            // does not silently drop the plugin state.
            external.getPluginStateFromTree (state);
            return state;
        }

        /** The `index`-th hosted (external) plugin on an AUDIO clip's own plugin list,
            or nullptr. */
        te::ExternalPlugin* clipExternalPluginAt (te::AudioClipBase& clip, int index)
        {
            if (index < 0)
                return nullptr;

            auto* list = clip.getPluginList();

            if (list == nullptr)
                return nullptr;

            int seen = 0;

            for (auto* plugin : *list)
                if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                    if (seen++ == index)
                        return external;

            return nullptr;
        }

        /** Finds an AUDIO clip by its persistent EditItemID across the edit. */
        te::AudioClipBase* findAudioClipById (te::Edit& editToSearch,
                                              te::EditItemID clipId)
        {
            if (clipId.isInvalid())
                return nullptr;

            for (auto* track : te::getAudioTracks (editToSearch))
                if (track != nullptr)
                    for (auto* clip : track->getClips())
                        if (clip != nullptr && clip->itemID == clipId)
                            return dynamic_cast<te::AudioClipBase*> (clip);

            return nullptr;
        }
    }

    int Session::getNumPlugins (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return 0;

        int count = 0;

        for (auto* plugin : track->pluginList)
            if (dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr)
                ++count;

        return count;
    }

    Session::PluginInfo Session::getPluginInfo (int trackIndex, int pluginIndex) const
    {
        PluginInfo info;
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return info;

        if (auto* external = externalPluginAt (*track, pluginIndex))
        {
            info.name = external->getName();
            info.format = external->desc.pluginFormatName;
            info.missing = external->isMissing() || external->getLoadError().isNotEmpty();
        }

        return info;
    }

    std::vector<Session::PluginIdentity> Session::getTrackPlugins (int trackIndex) const
    {
        std::vector<PluginIdentity> plugins;
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return plugins;

        // HOSTED plugins only: the engine's own volume/pan, level-meter and gain-stage
        // nodes are not "plugins" to the operator (see getNumPlugins).
        for (auto* plugin : track->pluginList)
            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                plugins.push_back ({ external->desc.manufacturerName, external->desc.name,
                                     (int) plugins.size(), externalMissing (*external),
                                     external->desc.pluginFormatName, isPluginEnabledForData (*external),
                                     plugin->isSynth() || external->desc.isInstrument });

        return plugins;
    }

    std::vector<Session::PluginIdentity> Session::getMasterPlugins() const
    {
        std::vector<PluginIdentity> plugins;

        if (edit == nullptr)
            return plugins;

        for (auto* plugin : edit->getMasterPluginList())
        {
            if (plugin == nullptr)
                continue;

            const auto type = plugin->getPluginType();

            if (isSystemMasterPluginType (type))
                continue;

            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                plugins.push_back ({ external->desc.manufacturerName, external->desc.name,
                                     (int) plugins.size(), externalMissing (*external),
                                     external->desc.pluginFormatName, isPluginEnabledForData (*external) });
        }

        return plugins;
    }

    bool Session::getExternalPluginState (int trackIndex, int pluginIndex,
                                          juce::MemoryBlock& out, juce::String& error) const
    {
        out.reset();
        error.clear();

        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = "No such plugin.";
            return false;
        }

        out = readExternalState (*external);
        return true;
    }

    bool Session::applyExternalPluginStateDirect (int trackIndex, bool master,
                                                  te::EditItemID trackId,
                                                  te::EditItemID pluginId,
                                                  const juce::MemoryBlock& state)
    {
        if (edit == nullptr)
            return false;

        te::ExternalPlugin* external = nullptr;

        if (master)
        {
            for (auto* plugin : edit->getMasterPluginList())
                if (auto* candidate = dynamic_cast<te::ExternalPlugin*> (plugin);
                    candidate != nullptr && candidate->itemID == pluginId)
                {
                    external = candidate;
                    break;
                }
        }
        else
        {
            te::AudioTrack* track = nullptr;

            // Address the track by EditItemID first (survives a reorder / an earlier
            // track removal); fall back to the index only when the ID is unavailable.
            for (auto* audioTrack : te::getAudioTracks (*edit))
                if (audioTrack != nullptr && audioTrack->itemID == trackId)
                {
                    track = audioTrack;
                    break;
                }

            if (track == nullptr && trackIndex >= 0)
                track = getTrack (trackIndex);

            if (track != nullptr)
                for (auto* plugin : track->pluginList)
                    if (auto* candidate = dynamic_cast<te::ExternalPlugin*> (plugin);
                        candidate != nullptr && candidate->itemID == pluginId)
                    {
                        external = candidate;
                        break;
                    }
        }

        auto* instance = external != nullptr ? external->getAudioPluginInstance() : nullptr;

        if (external == nullptr || instance == nullptr)
            return false;

        // Undo/redo must not write through the UndoManager again: apply the state to
        // the live instance and update the plugin's ValueTree state property directly
        // with a nullptr UndoManager (same encoding Tracktion uses).
        instance->suspendProcessing (true);
        instance->setStateInformation (state.getData(), (int) state.getSize());
        instance->suspendProcessing (false);

        if (state.getSize() > 0)
            external->state.setProperty (te::IDs::state, state.toBase64Encoding(), nullptr);
        else
            external->state.removeProperty (te::IDs::state, nullptr);

        // Keep the program number in sync too. KNOWN LIMITATION: a bus-layout change
        // and Tracktion's changed-parameter markers are normally flushed by
        // `flushPluginStateToValueTree`, which must not run inside undo/redo (it writes
        // through the UndoManager). The raw state chunk is restored on reopen, so the
        // live instance and the plugin state agree; the layout property may lag until
        // the next normal save.
        if (instance->getNumPrograms() > 0)
            external->state.setProperty (te::IDs::programNum, instance->getCurrentProgram(),
                                         nullptr);

        return true;
    }

    bool Session::setExternalPluginState (int trackIndex, int pluginIndex,
                                          const juce::MemoryBlock& state, juce::String& error,
                                          bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;

        if (edit == nullptr || external == nullptr)
        {
            error = lastError = "No such plugin.";
            return false;
        }

        auto* instance = external->getAudioPluginInstance();

        if (instance == nullptr)
        {
            external->initialiseFully();
            instance = external->getAudioPluginInstance();
        }

        if (instance == nullptr)
        {
            error = lastError = "The plugin has no live instance.";
            return false;
        }

        const auto current = readExternalState (*external);

        if (current.getSize() == state.getSize()
            && (state.getSize() == 0
                || std::memcmp (current.getData(), state.getData(), state.getSize()) == 0))
        {
            clearLastError();
            return true;   // equal bytes: no undo step, no save, no change message
        }

        beginUndoTransaction ("Set external plugin state");
        edit->getUndoManager().perform (new ExternalPluginStateUndoAction (
            *this, false, trackIndex, track->itemID, external->itemID, current, state));

        if (persist)
        {
            save();
            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::getMasterPluginState (int pluginIndex, juce::MemoryBlock& out,
                                        juce::String& error) const
    {
        out.reset();
        error.clear();

        auto* external = edit != nullptr ? masterExternalPluginAt (*edit, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = "No such master plugin.";
            return false;
        }

        out = readExternalState (*external);
        return true;
    }

    bool Session::setMasterPluginState (int pluginIndex, const juce::MemoryBlock& state,
                                        juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        auto* external = edit != nullptr ? masterExternalPluginAt (*edit, pluginIndex) : nullptr;

        if (edit == nullptr || external == nullptr)
        {
            error = lastError = "No such master plugin.";
            return false;
        }

        auto* instance = external->getAudioPluginInstance();

        if (instance == nullptr)
        {
            external->initialiseFully();
            instance = external->getAudioPluginInstance();
        }

        if (instance == nullptr)
        {
            error = lastError = "The plugin has no live instance.";
            return false;
        }

        const auto current = readExternalState (*external);

        if (current.getSize() == state.getSize()
            && (state.getSize() == 0
                || std::memcmp (current.getData(), state.getData(), state.getSize()) == 0))
        {
            clearLastError();
            return true;
        }

        beginUndoTransaction ("Set master plugin state");
        edit->getUndoManager().perform (new ExternalPluginStateUndoAction (
            *this, true, -1, te::EditItemID(), external->itemID, current, state));

        if (persist)
        {
            save();
            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::insertMasterPlugin (const juce::PluginDescription& description,
                                      juce::String& error, int externalOrdinal)
    {
        error.clear();
        if (rejectAbMeasurementMutation ("insert a master plugin", &error))
            return false;


        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        if (auto reason = plugin_selection::insertRejectionReason (description.isInstrument,
                                                                   description.category,
                                                                   description.numInputChannels,
                                                                   description.numOutputChannels);
            reason.isNotEmpty())
        {
            error = lastError = reason;
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (te::ExternalPlugin::xmlTypeName,
                                                              description);

        if (plugin == nullptr)
        {
            error = lastError = "Could not create plugin: " + description.name;
            return false;
        }

        if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin.get()))
        {
            if (auto* instance = external->getAudioPluginInstance())
            {
                if (auto reason = plugin_selection::insertRejectionReason (
                        description.isInstrument, description.category,
                        instance->getTotalNumInputChannels(),
                        instance->getTotalNumOutputChannels());
                    reason.isNotEmpty())
                {
                    error = lastError = reason;
                    return false;
                }
            }
        }

        ensureMasterLimiterPlugin();

        auto& list = edit->getMasterPluginList();
        int insertIndex = 0;

        if (externalOrdinal >= 0)
        {
            int seen = 0;

            for (auto* existing : list)
            {
                if (existing != nullptr
                    && dynamic_cast<te::ExternalPlugin*> (existing) != nullptr)
                {
                    if (seen == externalOrdinal)
                        break;

                    ++seen;
                }

                ++insertIndex;
            }
        }
        else
        {
            for (auto* existing : list)
            {
                if (existing != nullptr
                    && existing->getPluginType() == MonitorLimiterPlugin::xmlTypeName)
                    break;

                ++insertIndex;
            }
        }

        // When the requested ordinal is past the external chain, append before the
        // monitor limiter rather than after it.
        if (insertIndex >= list.size())
        {
            insertIndex = 0;

            for (auto* existing : list)
            {
                if (existing != nullptr
                    && existing->getPluginType() == MonitorLimiterPlugin::xmlTypeName)
                    break;

                ++insertIndex;
            }
        }

        beginUndoTransaction ("Insert master plugin");
        list.insertPlugin (plugin, insertIndex, nullptr);

        bool present = false;

        for (auto* existing : list)
            if (existing == plugin.get())
            {
                present = true;
                break;
            }

        if (! present)
        {
            error = lastError = "Could not add plugin to the master chain: "
                                + description.name;
            return false;
        }

        commitStructural();
        clearLastError();
        return true;
    }


    //==============================================================================
    // Built-in (Tracktion) effects. Same FX-zone placement rule as an external insert
    // (`insertPlugin`): user FX live between the pre-FX tap and the post-FX makeup/
    // fader, so the FX/F meters and the fader order stay honest.
    namespace
    {
        /** The built-in effect at `builtinIndex` (index AMONG built-ins) of a plugin
            list, or nullptr. The engine's own volume/pan/level/gain-stage nodes are
            excluded by the catalogue lookup, so they can never be addressed as
            "built-ins". */
        te::Plugin* builtinEffectInList (te::PluginList& list, int builtinIndex)
        {
            int seen = 0;

            for (auto* plugin : list)
            {
                if (plugin == nullptr || dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr)
                    continue;

                if (rrs::builtin::findByXmlTypeName (plugin->getPluginType()) == nullptr)
                    continue;

                if (seen == builtinIndex)
                    return plugin;

                ++seen;
            }

            return nullptr;
        }

        te::Plugin* builtinEffectAt (te::AudioTrack& track, int builtinIndex)
        {
            return builtinEffectInList (track.pluginList, builtinIndex);
        }

        std::vector<Session::BuiltinParameterInfo> collectBuiltinParameters (te::Plugin& plugin)
        {
            std::vector<Session::BuiltinParameterInfo> parameters;

            for (auto* parameter : plugin.getAutomatableParameters())
            {
                if (parameter == nullptr)
                    continue;

                const auto range = parameter->getValueRange();

                Session::BuiltinParameterInfo info;
                info.paramID = parameter->paramID;
                info.name = parameter->getParameterName();
                info.minValue = range.getStart();
                info.maxValue = range.getEnd();
                info.defaultValue = parameter->getDefaultValue()
                                        .value_or (parameter->getCurrentValue());
                info.currentValue = parameter->getCurrentValue();
                parameters.push_back (std::move (info));
            }

            return parameters;
        }

        /** P2-2a: engine-internal nodes that are NEVER automatable plugin
            parameters (mixer volume/pan, level meter, master monitor limiter and
            loudness meter). Belt and braces: the catalogue/external lookups already
            skip them. */
        bool isProtectedPluginForAutomation (te::Plugin& plugin)
        {
            const auto type = plugin.getPluginType();

            return type == te::VolumeAndPanPlugin::xmlTypeName
                   || isSystemMasterPluginType (type);
        }

        std::vector<Session::PluginParameterInfo> collectPluginParameterInfo (te::Plugin& plugin)
        {
            std::vector<Session::PluginParameterInfo> parameters;
            juce::StringArray seenParamIDs;

            for (auto* parameter : plugin.getAutomatableParameters())
            {
                if (parameter == nullptr || ! parameter->isParameterActive())
                    continue;

                if (parameter->paramID.isEmpty())
                    continue;

                // Duplicate paramIDs keep the FIRST active parameter.
                if (seenParamIDs.contains (parameter->paramID))
                    continue;

                seenParamIDs.add (parameter->paramID);

                const auto range = parameter->valueRange;
                Session::PluginParameterInfo info;
                info.paramID = parameter->paramID;
                info.name = parameter->getParameterName();
                info.minValue = range.getRange().getStart();
                info.maxValue = range.getRange().getEnd();
                info.defaultValue = parameter->getDefaultValue()
                                        .value_or (parameter->getCurrentValue());
                info.currentValue = parameter->getCurrentValue();
                info.normalizedValue = pluginparam::nativeToNormalised (range, info.currentValue);
                info.hasCurve = parameter->hasAutomationPoints();
                info.active = parameter->isParameterActive();
                parameters.push_back (std::move (info));
            }

            return parameters;
        }
    }

    te::Plugin* Session::resolvePluginForAutomation (const PluginParameterTarget& target,
                                                     juce::String& error) const
    {
        error.clear();

        if (edit == nullptr)
        {
            error = "No open session.";
            return nullptr;
        }

        if (target.clipIndex >= 0)
        {
            error = "Clip plugin parameter automation is not supported.";
            return nullptr;
        }

        auto* track = target.master ? nullptr : getTrack (target.trackIndex);

        if (! target.master && track == nullptr)
        {
            error = "No such track.";
            return nullptr;
        }

        te::Plugin* plugin = nullptr;

        if (target.builtin)
        {
            plugin = builtinEffectInList (target.master ? edit->getMasterPluginList()
                                                        : track->pluginList,
                                          target.pluginIndex);

            if (plugin != nullptr && target.typeId.isNotEmpty())
            {
                const auto* type = rrs::builtin::findByXmlTypeName (plugin->getPluginType());

                if (type == nullptr
                    || ! pluginparam::sameBuiltinIdentity (type->typeId, target.typeId))
                    plugin = nullptr;
            }
        }
        else if (auto* external = target.master
                                      ? masterExternalPluginAt (*edit, target.pluginIndex)
                                      : externalPluginAt (*track, target.pluginIndex))
        {
            const auto vendor = target.vendor.trim();
            const auto name = target.name.trim();

            if ((vendor.isEmpty()
                 || pluginparam::identityFieldMatches (external->desc.manufacturerName,
                                                       vendor))
                && (name.isEmpty()
                    || pluginparam::identityFieldMatches (external->desc.name, name)))
                plugin = external;
        }

        if (plugin == nullptr)
        {
            error = "No such plugin.";
            return nullptr;
        }

        if (isProtectedPluginForAutomation (*plugin))
        {
            error = "Plugin parameter automation is not supported for protected plugins.";
            return nullptr;
        }

        if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
        {
            if (external->isSynth() || external->desc.isInstrument)
            {
                error = "Plugin parameter automation is not supported for instrument plugins.";
                return nullptr;
            }
        }
        else if (plugin->isSynth())
        {
            error = "Plugin parameter automation is not supported for instrument plugins.";
            return nullptr;
        }

        return plugin;
    }

    te::AutomatableParameter* Session::resolvePluginParameterTarget (
        const PluginParameterTarget& target, juce::String& error) const
    {
        auto* plugin = resolvePluginForAutomation (target, error);

        if (plugin == nullptr)
            return nullptr;

        for (auto* parameter : plugin->getAutomatableParameters())
        {
            if (parameter == nullptr || ! parameter->isParameterActive())
                continue;

            if (parameter->paramID.isEmpty())
                continue;

            if (parameter->paramID == target.paramID)
                return parameter;
        }

        error = "No such plugin parameter.";
        return nullptr;
    }

    bool Session::applyExternalPluginParameterDirect (const PluginParameterTarget& target,
                                                      float nativeValue)
    {
        if (edit == nullptr)
            return false;

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return false;

        if (parameter->hasAutomationPoints())
        {
            parameter->updateToFollowCurve (edit->getTransport().getPosition());
            return true;
        }

        parameter->setParameter (nativeValue, juce::sendNotification);
        return true;
    }

    std::vector<Session::PluginParameterInfo> Session::getPluginAutomatableParameters (
        const PluginParameterTarget& target) const
    {
        juce::String resolveError;
        auto* plugin = resolvePluginForAutomation (target, resolveError);

        if (plugin == nullptr)
            return {};

        return collectPluginParameterInfo (*plugin);
    }

    std::vector<Session::PluginParameterInfo> Session::getTrackPluginAutomatableParameters (
        int trackIndex, bool builtin, int pluginIndex) const
    {
        PluginParameterTarget target;
        target.master = false;
        target.trackIndex = trackIndex;
        target.builtin = builtin;
        target.pluginIndex = pluginIndex;
        return getPluginAutomatableParameters (target);
    }

    std::vector<Session::PluginParameterInfo> Session::getMasterPluginAutomatableParameters (
        bool builtin, int pluginIndex) const
    {
        PluginParameterTarget target;
        target.master = true;
        target.trackIndex = -1;
        target.builtin = builtin;
        target.pluginIndex = pluginIndex;
        return getPluginAutomatableParameters (target);
    }

    bool Session::hasPluginParameterTarget (const PluginParameterTarget& target) const
    {
        if (edit == nullptr)
            return false;

        juce::String resolveError;
        return resolvePluginParameterTarget (target, resolveError) != nullptr;
    }

    std::vector<Session::PluginAutomationPoint> Session::getPluginParameterAutomation (
        const PluginParameterTarget& target) const
    {
        if (edit == nullptr)
            return {};

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return {};

        return readPluginCurve (*parameter, *edit);
    }

    bool Session::setPluginParameterAutomation (const PluginParameterTarget& target,
                                                const std::vector<PluginAutomationPoint>& points,
                                                juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (automationPass.active)
            return setAutomationError (error, lastError,
                                       "An automation write pass is active; finish it first.");

        const auto problem = pluginparam::validatePoints (points);

        if (problem.isNotEmpty())
            return setAutomationError (error, lastError, problem);

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return setAutomationError (error, lastError, resolveError);

        // P2-2d follow-up (P2-2a review): an identical curve is a NO-OP — no undo
        // transaction, no save, no playback restart (same contract as point CRUD
        // and the clear-on-empty path).
        if (curvematch::curvesMatch (readPluginCurve (*parameter, *edit), points,
                                     curvematch::CurveTolerance::apiNoOp))
        {
            lastError.clear();
            return true;
        }

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction ("Plugin parameter automation");
        writePluginCurve (*parameter, points, um);
        parameter->getCurve().bypass = false;
        parameter->updateToFollowCurve (edit->getTransport().getPosition());
        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::clearPluginParameterAutomation (const PluginParameterTarget& target,
                                                  juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (automationPass.active)
            return setAutomationError (error, lastError,
                                       "An automation write pass is active; finish it first.");

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return setAutomationError (error, lastError, resolveError);

        // An already empty curve is a NO-OP (no undo step, no save, no restart).
        if (parameter->getCurve().getNumPoints() == 0)
        {
            lastError.clear();
            return true;
        }

        auto* um = &edit->getUndoManager();
        um->beginNewTransaction ("Clear plugin parameter automation");
        parameter->getCurve().clear (um);
        parameter->updateToFollowCurve (edit->getTransport().getPosition());
        edit->restartPlayback();

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    bool Session::setPluginParameterValue (const PluginParameterTarget& target,
                                           float normalisedValue, juce::String& error,
                                           bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
            return setAutomationError (error, lastError, "No open session.");

        if (! std::isfinite (normalisedValue))
            return setAutomationError (error, lastError, "The value is not a finite number.");

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return setAutomationError (error, lastError, resolveError);

        // Static setter guard (same contract as setTrackGainDb / built-in static
        // setters): a curve-driven parameter is never overwritten — keep the curve
        // and follow it at the playhead, no undo, no save.
        if (parameter->hasAutomationPoints())
        {
            parameter->updateToFollowCurve (edit->getTransport().getPosition());
            notifyChanged();
            lastError.clear();
            return true;
        }

        const auto native = pluginparam::normalisedToNative (parameter->valueRange,
                                                             normalisedValue);

        // P2-2d follow-up: epsilon comparison (no empty undo/save when the value
        // already equals, not raw ==).
        if (pluginparam::valuesClose (parameter->getCurrentValue(), native))
        {
            lastError.clear();
            return true;
        }

        if (target.builtin)
        {
            if (target.master)
                return setMasterBuiltinPluginParameter (target.pluginIndex, parameter->paramID,
                                                        native, error, /*joinGesture*/ false,
                                                        persist);

            return setBuiltinPluginParameter (target.trackIndex, target.pluginIndex,
                                              parameter->paramID, native, error,
                                              /*joinGesture*/ false, persist);
        }

        beginUndoTransaction ("Set plugin parameter");

        if (! edit->getUndoManager().perform (new ExternalPluginParameterUndoAction (
                *this, target, parameter->getCurrentValue(), native)))
            return setAutomationError (error, lastError,
                                       "Could not set the plugin parameter.");

        if (persist)
        {
            save();
            notifyChanged();
        }

        lastError.clear();
        return true;
    }

    juce::String Session::formatPluginParameterValue (const PluginParameterTarget& target,
                                                      float normalisedValue) const
    {
        const auto fallback = pluginparam::formatNormalizedFallback (normalisedValue);

        if (edit == nullptr)
            return fallback;

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return fallback;

        const auto clamped = std::isfinite (normalisedValue)
                                 ? juce::jlimit (0.0f, 1.0f, normalisedValue)
                                 : 0.0f;
        const auto native = pluginparam::normalisedToNative (parameter->valueRange, clamped);
        auto text = parameter->valueToString (native);

        if (text.isEmpty())
            return fallback;

        return text;
    }

    bool Session::nativeToNormalisedPluginParameter (const PluginParameterTarget& target,
                                                     float nativeValue, float& normalisedOut) const
    {
        normalisedOut = 0.0f;

        if (edit == nullptr)
            return false;

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return false;

        normalisedOut = pluginparam::nativeToNormalised (parameter->valueRange, nativeValue);
        return true;
    }

    bool Session::normalisedToNativePluginParameter (const PluginParameterTarget& target,
                                                     float normalisedValue, float& nativeOut) const
    {
        nativeOut = 0.0f;

        if (edit == nullptr)
            return false;

        juce::String resolveError;
        auto* parameter = resolvePluginParameterTarget (target, resolveError);

        if (parameter == nullptr)
            return false;

        nativeOut = pluginparam::normalisedToNative (parameter->valueRange, normalisedValue);
        return true;
    }

    juce::String Session::serializePluginParameterTarget (const PluginParameterTarget& target) const
    {
        if (edit == nullptr || target.paramID.isEmpty())
            return {};

        juce::String resolveError;

        if (resolvePluginParameterTarget (target, resolveError) == nullptr)
            return {};

        pluginparam::PersistedTarget persisted;

        if (target.builtin)
        {
            const auto builtins = target.master ? getMasterBuiltinPlugins()
                                                : getTrackBuiltinPlugins (target.trackIndex);
            juce::String typeId = target.typeId;
            int occurrence = 0;

            for (const auto& info : builtins)
            {
                if (info.pluginIndex == target.pluginIndex)
                {
                    if (typeId.isEmpty())
                        typeId = info.typeId;

                    break;
                }

                if (info.typeId.equalsIgnoreCase (typeId))
                    ++occurrence;
            }

            if (typeId.isEmpty())
                return {};

            persisted = pluginparam::persistedTargetFor (target, occurrence);
            persisted.typeId = typeId;
            return pluginparam::formatPersistedPluginTarget (persisted);
        }

        auto* plugin = resolvePluginForAutomation (target, resolveError);

        if (plugin == nullptr)
            return {};

        auto* external = dynamic_cast<te::ExternalPlugin*> (plugin);

        if (external == nullptr)
            return {};

        persisted = pluginparam::persistedTargetFor (target, 0);
        persisted.vendor = external->desc.manufacturerName;
        persisted.name = external->desc.name;
        return pluginparam::formatPersistedPluginTarget (persisted);
    }

    bool Session::resolvePersistedPluginParameterTarget (bool master, int trackIndex,
                                                         const juce::String& persisted,
                                                         PluginParameterTarget& out) const
    {
        if (edit == nullptr)
            return false;

        const auto parsed = pluginparam::parsePersistedPluginTarget (persisted);

        if (! parsed.has_value())
            return false;

        std::vector<PluginParameterInfo> parameters;
        const auto findParam = [&parameters] (const juce::String& paramId)
        {
            for (auto& info : parameters)
                if (info.paramID == paramId)
                    return true;

            return false;
        };

        if (parsed->builtin)
        {
            const auto builtins = master ? getMasterBuiltinPlugins()
                                         : getTrackBuiltinPlugins (trackIndex);
            int occurrence = 0;
            int pluginIndex = -1;
            juce::String canonicalTypeId;

            for (const auto& info : builtins)
            {
                if (! info.typeId.trim().equalsIgnoreCase (parsed->typeId.trim()))
                    continue;

                if (occurrence == parsed->occurrence)
                {
                    pluginIndex = info.pluginIndex;
                    canonicalTypeId = info.typeId;
                    break;
                }

                ++occurrence;
            }

            if (pluginIndex < 0)
                return false;

            parameters = master ? getMasterPluginAutomatableParameters (true, pluginIndex)
                                : getTrackPluginAutomatableParameters (trackIndex, true,
                                                                       pluginIndex);

            if (! findParam (parsed->paramId))
                return false;

            PluginParameterTarget target;
            pluginparam::fillTargetFromPersisted (*parsed, target);
            target.master = master;
            target.trackIndex = master ? -1 : trackIndex;
            target.builtin = true;
            target.typeId = canonicalTypeId;
            target.pluginIndex = pluginIndex;
            target.paramID = parsed->paramId;
            target.clipIndex = -1;
            out = target;
            return true;
        }

        const auto externals = master ? getMasterPlugins() : getTrackPlugins (trackIndex);
        int occurrence = 0;
        int pluginIndex = -1;
        juce::String canonicalVendor, canonicalName;

        for (const auto& identity : externals)
        {
            if (! identity.vendor.trim().equalsIgnoreCase (parsed->vendor.trim())
                || ! identity.name.trim().equalsIgnoreCase (parsed->name.trim()))
                continue;

            if (occurrence == parsed->occurrence)
            {
                pluginIndex = identity.index;
                canonicalVendor = identity.vendor;
                canonicalName = identity.name;
                break;
            }

            ++occurrence;
        }

        if (pluginIndex < 0)
            return false;

        parameters = master ? getMasterPluginAutomatableParameters (false, pluginIndex)
                            : getTrackPluginAutomatableParameters (trackIndex, false,
                                                                   pluginIndex);

        if (! findParam (parsed->paramId))
            return false;

        PluginParameterTarget target;
        pluginparam::fillTargetFromPersisted (*parsed, target);
        target.master = master;
        target.trackIndex = master ? -1 : trackIndex;
        target.builtin = false;
        target.vendor = canonicalVendor;
        target.name = canonicalName;
        target.pluginIndex = pluginIndex;
        target.paramID = parsed->paramId;
        target.clipIndex = -1;
        out = target;
        return true;
    }

    namespace
    {
        /** One plugin's active automatable parameter carries a curve. */
        bool pluginHasActiveAutomationCurve (te::Plugin& plugin)
        {
            for (auto* parameter : plugin.getAutomatableParameters())
                if (parameter != nullptr && parameter->isParameterActive()
                    && parameter->paramID.isNotEmpty() && parameter->hasAutomationPoints())
                    return true;

            return false;
        }

        /** Any non-protected effect plugin of a chain carries a parameter curve. */
        bool listHasActiveAutomationCurve (te::PluginList& list)
        {
            for (auto* plugin : list)
            {
                if (plugin == nullptr || isProtectedPluginForAutomation (*plugin))
                    continue;

                if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                {
                    if (external->isSynth() || external->desc.isInstrument)
                        continue;
                }
                else if (plugin->isSynth())
                {
                    continue;
                }

                if (pluginHasActiveAutomationCurve (*plugin))
                    return true;
            }

            return false;
        }
    }

    bool Session::hasTrackPluginAutomationCurve (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return false;

        return listHasActiveAutomationCurve (track->pluginList);
    }

    bool Session::hasMasterPluginAutomationCurve() const
    {
        if (edit == nullptr)
            return false;

        return listHasActiveAutomationCurve (edit->getMasterPluginList());
    }

    // NOTE: deliberately different from `listHasActiveAutomationCurve`: this
    // check does NOT filter protected nodes or instruments (the engine can record
    // any active parameter), and asks for recording state rather than existing
    // curve points.
    bool Session::isAnyTrackPluginParameterRecording (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return false;

        auto& manager = edit->getAutomationRecordManager();

        auto anyRecording = [&] (te::Plugin* plugin)
        {
            if (plugin == nullptr)
                return false;

            for (auto* parameter : plugin->getAutomatableParameters())
            {
                if (parameter == nullptr || ! parameter->isParameterActive()
                    || parameter->paramID.isEmpty())
                    continue;

                if (parameter->isCurrentlyRecording()
                    || manager.isParameterRecording (parameter))
                    return true;
            }

            return false;
        };

        for (auto* plugin : track->pluginList)
            if (anyRecording (plugin))
                return true;

        return false;
    }

    std::vector<Session::BuiltinPluginInfo> Session::getTrackBuiltinPlugins (int trackIndex) const
    {
        std::vector<BuiltinPluginInfo> builtins;
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return builtins;

        for (auto* plugin : track->pluginList)
        {
            if (plugin == nullptr || dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr)
                continue;

            if (const auto* type = rrs::builtin::findByXmlTypeName (plugin->getPluginType()))
                builtins.push_back ({ type->typeId, plugin->getPluginType(),
                                      (int) builtins.size(), isPluginEnabledForData (*plugin) });
        }

        return builtins;
    }

    bool Session::insertBuiltinPlugin (int trackIndex, const juce::String& typeId,
                                       juce::String& error)
    {
        error.clear();
        if (rejectAbMeasurementMutation ("insert a built-in effect", &error))
            return false;


        if (edit == nullptr)
        {
            error = "No open session.";
            lastError = error;
            return false;
        }

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
        {
            error = "No such track.";
            lastError = error;
            return false;
        }

        const auto* type = rrs::builtin::find (typeId);

        if (type == nullptr)
        {
            error = "Unknown built-in effect \"" + typeId + "\" (available: "
                    + rrs::builtin::availableIds() + ")";
            lastError = error;
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (type->xmlTypeName, {});

        if (plugin == nullptr)
        {
            error = "Could not create the built-in effect: " + type->displayName;
            lastError = error;
            return false;
        }

        ensureTrackGainStagePlugins();

        int pluginIndex = track->pluginList.size();

        if (auto* pre = findGainStagePlugin (trackIndex, 0); pre != nullptr
            || findGainStagePlugin (trackIndex, 1) != nullptr
            || findGainStagePlugin (trackIndex, 2) != nullptr)
        {
            auto* upperPlugin = findGainStagePlugin (trackIndex, 1);

            if (upperPlugin == nullptr)
                upperPlugin = findGainStagePlugin (trackIndex, 2);

            const int lower = pre != nullptr ? track->pluginList.indexOf (pre) + 1 : 0;
            const int upper = upperPlugin != nullptr ? track->pluginList.indexOf (upperPlugin)
                                                     : track->pluginList.size();
            pluginIndex = rrs::gainstage::fxInsertIndex (lower, upper, upper);
        }

        // Exactly ONE undo step for the insert (the plugin's state joins the track's).
        beginUndoTransaction ("Insert built-in effect");
        track->pluginList.insertPlugin (plugin, pluginIndex, nullptr);

        commitStructural();
        lastError.clear();
        return true;
    }

    bool Session::removeBuiltinPlugin (int trackIndex, int builtinIndex, juce::String& error)
    {
        error.clear();
        if (rejectAbMeasurementMutation ("remove a built-in effect", &error))
            return false;


        if (edit == nullptr)
        {
            error = "No open session.";
            lastError = error;
            return false;
        }

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
        {
            error = "No such track.";
            lastError = error;
            return false;
        }

        auto* plugin = builtinEffectAt (*track, builtinIndex);

        if (plugin == nullptr)
        {
            error = "No such built-in effect.";
            lastError = error;
            return false;
        }

        // ONE undo step: the plugin's state leaves the track's ValueTree.
        beginUndoTransaction ("Remove built-in effect");
        plugin->deleteFromParent();

        commitStructural();
        lastError.clear();
        return true;
    }

    std::vector<Session::BuiltinParameterInfo> Session::getBuiltinPluginParameters (
        int trackIndex, int pluginIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return {};

        if (auto* plugin = builtinEffectAt (*track, pluginIndex))
            return collectBuiltinParameters (*plugin);

        return {};
    }

    std::vector<Session::BuiltinParameterInfo> Session::getBuiltinEffectParameters (
        const juce::String& typeId) const
    {
        if (edit == nullptr)
            return {};

        const auto* type = rrs::builtin::find (typeId);

        if (type == nullptr)
            return {};

        // A SCRATCH instance: created in the plugin cache, never inserted into a track,
        // so the Edit's tree (and the project on disk) is untouched. It only exists to
        // read the parameter catalogue before anything is mutated.
        auto plugin = edit->getPluginCache().createNewPlugin (type->xmlTypeName, {});

        if (plugin == nullptr)
            return {};

        return collectBuiltinParameters (*plugin);
    }

    bool Session::applyBuiltinParameterDirect (int trackIndex, int pluginIndex, bool master,
                                               const juce::String& nameOrId, float value)
    {
        if (edit == nullptr)
            return false;

        te::Plugin* plugin = nullptr;

        if (master)
        {
            plugin = builtinEffectInList (edit->getMasterPluginList(), pluginIndex);
        }
        else if (auto* track = getTrack (trackIndex))
        {
            plugin = builtinEffectAt (*track, pluginIndex);
        }

        if (plugin == nullptr)
            return false;

        const auto wanted = nameOrId.trim();

        for (auto* parameter : plugin->getAutomatableParameters())
        {
            if (parameter == nullptr)
                continue;

            if (! parameter->paramID.equalsIgnoreCase (wanted)
                && ! parameter->getParameterName().equalsIgnoreCase (wanted))
                continue;

            // P2-2a: a curve-driven parameter is never overwritten by the static
            // setter (the engine would move a single-point curve's point); keep the
            // curve and follow it at the playhead.
            if (parameter->hasAutomationPoints())
            {
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
                return true;
            }

            const auto range = parameter->getValueRange();
            parameter->setParameter (juce::jlimit (range.getStart(), range.getEnd(), value),
                                     juce::sendNotification);
            return true;
        }

        return false;
    }

    void Session::beginBuiltinParameterGesture (const juce::String& transactionName)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        builtinGestureActive = false;
        builtinGestureDirty = false;

        if (edit == nullptr)
            return;

        beginUndoTransaction (transactionName);
        builtinGestureActive = true;
    }

    void Session::endBuiltinParameterGesture()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        if (! builtinGestureActive)
            return;

        builtinGestureActive = false;

        if (! builtinGestureDirty || edit == nullptr)
        {
            builtinGestureDirty = false;
            return;
        }

        builtinGestureDirty = false;
        save();
        notifyChanged();
    }

    bool Session::setBuiltinPluginParameter (int trackIndex, int pluginIndex,
                                             const juce::String& nameOrId, float value,
                                             juce::String& error, bool joinGesture,
                                             bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        auto* track = getTrack (trackIndex);
        auto* plugin = track != nullptr ? builtinEffectAt (*track, pluginIndex) : nullptr;

        if (plugin == nullptr)
        {
            error = "No such built-in effect.";
            lastError = error;
            return false;
        }

        const auto wanted = nameOrId.trim();

        for (auto* parameter : plugin->getAutomatableParameters())
        {
            if (parameter == nullptr)
                continue;

            if (! parameter->paramID.equalsIgnoreCase (wanted)
                && ! parameter->getParameterName().equalsIgnoreCase (wanted))
                continue;

            // P2-2a static setter guard: keep a plugin parameter curve untouched and
            // refresh the value to follow it at the playhead (no undo, no save).
            if (parameter->hasAutomationPoints())
            {
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
                notifyChanged();
                lastError.clear();
                return true;
            }

            const auto range = parameter->getValueRange();
            const auto clamped = juce::jlimit (range.getStart(), range.getEnd(), value);
            const auto oldValue = parameter->getCurrentValue();

            if (pluginparam::valuesClose (oldValue, clamped))
            {
                lastError.clear();
                return true;
            }

            const bool inGesture = joinGesture && builtinGestureActive;

            if (! inGesture)
                beginUndoTransaction ("Set built-in effect parameter");

            edit->getUndoManager().perform (new BuiltinParameterUndoAction (
                *this, false, trackIndex, pluginIndex, parameter->paramID, oldValue, clamped));

            if (inGesture)
            {
                builtinGestureDirty = true;
            }
            else if (persist)
            {
                save();
                notifyChanged();
            }

            lastError.clear();
            return true;
        }

        error = "Unknown parameter \"" + wanted + "\"";
        lastError = error;
        return false;
    }

    std::vector<Session::BuiltinPluginInfo> Session::getMasterBuiltinPlugins() const
    {
        std::vector<BuiltinPluginInfo> builtins;

        if (edit == nullptr)
            return builtins;

        for (auto* plugin : edit->getMasterPluginList())
        {
            if (plugin == nullptr || dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr)
                continue;

            if (const auto* type = rrs::builtin::findByXmlTypeName (plugin->getPluginType()))
                builtins.push_back ({ type->typeId, plugin->getPluginType(),
                                      (int) builtins.size(), isPluginEnabledForData (*plugin) });
        }

        return builtins;
    }

    std::vector<Session::BuiltinParameterInfo> Session::getMasterBuiltinPluginParameters (int pluginIndex) const
    {
        if (edit == nullptr)
            return {};

        if (auto* plugin = builtinEffectInList (edit->getMasterPluginList(), pluginIndex))
            return collectBuiltinParameters (*plugin);

        return {};
    }

    bool Session::insertMasterBuiltinPlugin (const juce::String& typeId, juce::String& error)
    {
        error.clear();
        if (rejectAbMeasurementMutation ("insert a master built-in effect", &error))
            return false;


        if (edit == nullptr)
        {
            error = "No open session.";
            lastError = error;
            return false;
        }

        const auto* type = rrs::builtin::find (typeId);

        if (type == nullptr)
        {
            error = "Unknown built-in effect \"" + typeId + "\" (available: "
                    + rrs::builtin::availableIds() + ")";
            lastError = error;
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (type->xmlTypeName, {});

        if (plugin == nullptr)
        {
            error = "Could not create the built-in effect: " + type->displayName;
            lastError = error;
            return false;
        }

        // The monitor limiter is LAST in the master chain; a mastering insert goes
        // BEFORE it (and `ensureMasterLimiterPlugin` keeps its own bookkeeping sane).
        ensureMasterLimiterPlugin();

        auto& list = edit->getMasterPluginList();
        int insertIndex = 0;

        for (auto* existing : list)
        {
            if (existing != nullptr
                && existing->getPluginType() == MonitorLimiterPlugin::xmlTypeName)
                break;

            ++insertIndex;
        }

        beginUndoTransaction ("Insert master built-in effect");
        list.insertPlugin (plugin, insertIndex, nullptr);

        if (list.indexOf (plugin.get()) < 0)
        {
            error = lastError = "Could not add the built-in effect to the master chain: "
                                + type->displayName;
            edit->getUndoManager().beginNewTransaction();
            return false;
        }

        commitStructural();
        lastError.clear();
        return true;
    }

    bool Session::removeMasterPlugin (int pluginIndex, juce::String& error)
    {
        error.clear();
        if (rejectAbMeasurementMutation ("remove a master plugin", &error))
            return false;


        if (edit == nullptr)
        {
            error = "No open session.";
            lastError = error;
            return false;
        }

        auto* external = masterExternalPluginAt (*edit, pluginIndex);

        if (external == nullptr)
        {
            error = "No such master plugin.";
            lastError = error;
            return false;
        }

        // Never remove the protection/level nodes: the external lookup already
        // skips rrsMonitorLimiter and LevelMeterPlugin; this is a belt-and-braces
        // guard in case that list ever changes.
        const auto type = external->getPluginType();

        if (isSystemMasterPluginType (type))
        {
            error = "The monitor limiter and level meter cannot be removed.";
            lastError = error;
            return false;
        }

        releaseEmbeddedEditorIfOwnedBy (*external);
        beginUndoTransaction ("Remove master plugin");
        external->deleteFromParent();

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::removeMasterBuiltinPlugin (int builtinIndex, juce::String& error)
    {
        error.clear();
        if (rejectAbMeasurementMutation ("remove a master built-in effect", &error))
            return false;


        if (edit == nullptr)
        {
            error = "No open session.";
            lastError = error;
            return false;
        }

        auto* plugin = builtinEffectInList (edit->getMasterPluginList(), builtinIndex);

        if (plugin == nullptr)
        {
            error = "No such master built-in effect.";
            lastError = error;
            return false;
        }

        beginUndoTransaction ("Remove master built-in effect");
        plugin->deleteFromParent();

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::moveMasterBuiltinPlugin (int fromBuiltinIndex, int toBuiltinIndex,
                                           juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto& list = edit->getMasterPluginList();
        const auto builtins = getMasterBuiltinPlugins();

        if (! juce::isPositiveAndBelow (fromBuiltinIndex, (int) builtins.size())
            || ! juce::isPositiveAndBelow (toBuiltinIndex, (int) builtins.size()))
        {
            error = lastError = "No such master built-in effect.";
            return false;
        }

        if (fromBuiltinIndex == toBuiltinIndex)
            return true;

        auto* fromPlugin = builtinEffectInList (list, fromBuiltinIndex);
        auto* toPlugin = builtinEffectInList (list, toBuiltinIndex);

        if (fromPlugin == nullptr || toPlugin == nullptr)
        {
            error = lastError = "No such master built-in effect.";
            return false;
        }

        const int oldIndex = list.state.indexOf (fromPlugin->state);
        const int newIndex = list.state.indexOf (toPlugin->state);

        if (oldIndex < 0 || newIndex < 0)
        {
            error = lastError = "No such master built-in effect.";
            return false;
        }

        beginUndoTransaction ("Reorder master built-in effect");
        list.state.moveChild (oldIndex, newIndex, &edit->getUndoManager());
        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::moveMasterPlugin (int fromPluginIndex, int toPluginIndex, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto& list = edit->getMasterPluginList();
        const auto externals = getMasterPlugins();

        if (! juce::isPositiveAndBelow (fromPluginIndex, (int) externals.size())
            || ! juce::isPositiveAndBelow (toPluginIndex, (int) externals.size()))
        {
            error = lastError = "No such master plugin.";
            return false;
        }

        if (fromPluginIndex == toPluginIndex)
            return true;

        auto* fromPlugin = masterExternalPluginAt (*edit, fromPluginIndex);
        auto* toPlugin = masterExternalPluginAt (*edit, toPluginIndex);

        if (fromPlugin == nullptr || toPlugin == nullptr)
        {
            error = lastError = "No such master plugin.";
            return false;
        }

        const int oldIndex = list.state.indexOf (fromPlugin->state);
        const int newIndex = list.state.indexOf (toPlugin->state);

        if (oldIndex < 0 || newIndex < 0)
        {
            error = lastError = "No such master plugin.";
            return false;
        }

        beginUndoTransaction ("Reorder master plugin");
        list.state.moveChild (oldIndex, newIndex, &edit->getUndoManager());
        commitStructural();
        clearLastError();
        return true;
    }

    int Session::reinitialiseMissingExternalPlugins()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return 0;
        if (edit == nullptr)
            return 0;

        // No known plugins at all: a re-init would just fail again; wait for a scan.
        if (edit->engine.getPluginManager().knownPluginList.getNumTypes() <= 0)
            return 0;

        int recovered = 0;
        std::vector<te::EditItemID> tried;

        for (auto* plugin : te::getAllPlugins (*edit, true))
        {
            auto* external = dynamic_cast<te::ExternalPlugin*> (plugin);

            if (external == nullptr)
                continue;

            if (! external->isMissing() && external->getLoadError().isEmpty())
                continue;

            if (std::find (tried.begin(), tried.end(), external->itemID) != tried.end())
                continue;

            tried.push_back (external->itemID);
            external->forceFullReinitialise();

            if (! external->isMissing() && external->getAudioPluginInstance() != nullptr)
                ++recovered;
        }

        if (recovered > 0)
        {
            edit->restartPlayback();
            notifyChanged();
        }

        return recovered;
    }

    bool Session::setMasterBuiltinPluginParameter (int pluginIndex, const juce::String& nameOrId,
                                                   float value, juce::String& error,
                                                   bool joinGesture, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = "No open session.";
            lastError = error;
            return false;
        }

        auto* plugin = builtinEffectInList (edit->getMasterPluginList(), pluginIndex);

        if (plugin == nullptr)
        {
            error = "No such master built-in effect.";
            lastError = error;
            return false;
        }

        const auto wanted = nameOrId.trim();

        for (auto* parameter : plugin->getAutomatableParameters())
        {
            if (parameter == nullptr)
                continue;

            if (! parameter->paramID.equalsIgnoreCase (wanted)
                && ! parameter->getParameterName().equalsIgnoreCase (wanted))
                continue;

            // P2-2a static setter guard (master built-in): see setBuiltinPluginParameter.
            if (parameter->hasAutomationPoints())
            {
                parameter->updateToFollowCurve (edit->getTransport().getPosition());
                notifyChanged();
                lastError.clear();
                return true;
            }

            const auto range = parameter->getValueRange();
            const auto clamped = juce::jlimit (range.getStart(), range.getEnd(), value);
            const auto oldValue = parameter->getCurrentValue();

            if (pluginparam::valuesClose (oldValue, clamped))
            {
                lastError.clear();
                return true;
            }

            const bool inGesture = joinGesture && builtinGestureActive;

            if (! inGesture)
                beginUndoTransaction ("Set master built-in effect parameter");

            edit->getUndoManager().perform (new BuiltinParameterUndoAction (
                *this, true, -1, pluginIndex, parameter->paramID, oldValue, clamped));

            if (inGesture)
            {
                builtinGestureDirty = true;
            }
            else if (persist)
            {
                save();
                notifyChanged();
            }

            lastError.clear();
            return true;
        }

        error = "Unknown parameter \"" + wanted + "\"";
        lastError = error;
        return false;
    }

    //==============================================================================
    // Clip plugin instances (C2)
    juce::String Session::getClipId (int trackIndex, int clipIndex) const
    {
        auto* clip = clipAt (trackIndex, clipIndex);
        return clip != nullptr ? clip->itemID.toString() : juce::String();
    }

    bool Session::isAudioClip (int trackIndex, int clipIndex) const
    {
        return audioClipAt (trackIndex, clipIndex) != nullptr;
    }

    int Session::findClipIndexById (int trackIndex, const juce::String& clipId) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr || clipId.isEmpty())
            return -1;

        const auto clips = track->getClips();

        for (int i = 0; i < clips.size(); ++i)
            if (clips[i] != nullptr && clips[i]->itemID.toString() == clipId)
                return i;

        return -1;
    }

    std::vector<Session::PluginIdentity> Session::getClipPlugins (int trackIndex,
                                                                  int clipIndex) const
    {
        std::vector<PluginIdentity> plugins;
        auto* clip = audioClipAt (trackIndex, clipIndex);

        if (clip == nullptr)
            return plugins;

        auto* list = clip->getPluginList();

        if (list == nullptr)
            return plugins;

        for (auto* plugin : *list)
            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                plugins.push_back ({ external->desc.manufacturerName, external->desc.name,
                                     (int) plugins.size(), externalMissing (*external),
                                     external->desc.pluginFormatName, isPluginEnabledForData (*external),
                                     plugin->isSynth() || external->desc.isInstrument });

        return plugins;
    }

    int Session::getClipPluginListSize (int trackIndex, int clipIndex) const
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;
        return list != nullptr ? list->size() : 0;
    }

    bool Session::insertClipPlugin (int trackIndex, int clipIndex,
                                    const juce::PluginDescription& description,
                                    juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        return insertClipPluginAtExternalOrdinal (trackIndex, clipIndex, description, -1,
                                                  error);
    }

    bool Session::insertClipPluginAtExternalOrdinal (int trackIndex, int clipIndex,
                                                     const juce::PluginDescription& description,
                                                     int externalOrdinal, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;

        if (list == nullptr)
        {
            error = lastError = "No such clip.";
            return false;
        }

        // Effects only, same rule as the track insert chain: an instrument/panner
        // would have no audio input or mangle the clip.
        if (auto reason = plugin_selection::insertRejectionReason (
                description.isInstrument, description.category,
                description.numInputChannels, description.numOutputChannels);
            reason.isNotEmpty())
        {
            error = lastError = reason;
            return false;
        }

        const auto limits = edit->engine.getEngineBehaviour().getEditLimits();

        if (list->size() >= limits.maxPluginsOnClip)
        {
            error = lastError = "This clip already has the maximum of "
                                + juce::String (limits.maxPluginsOnClip) + " plugins.";
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (te::ExternalPlugin::xmlTypeName,
                                                              description);

        if (plugin == nullptr)
        {
            error = lastError = "Could not create plugin: " + description.name;
            return false;
        }

        if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin.get()))
        {
            if (auto* instance = external->getAudioPluginInstance())
            {
                if (auto reason = plugin_selection::insertRejectionReason (
                        description.isInstrument, description.category,
                        instance->getTotalNumInputChannels(),
                        instance->getTotalNumOutputChannels());
                    reason.isNotEmpty())
                {
                    error = lastError = reason;
                    return false;
                }
            }
        }

        int fullIndex = list->size();

        if (externalOrdinal >= 0)
        {
            int seen = 0;
            int position = 0;

            for (auto* existing : *list)
            {
                if (dynamic_cast<te::ExternalPlugin*> (existing) != nullptr)
                {
                    if (seen == externalOrdinal)
                    {
                        fullIndex = position;
                        break;
                    }

                    ++seen;
                }

                ++position;
            }
        }

        fullIndex = juce::jlimit (0, list->size(), fullIndex);

        // Heal the engine's clip-list owner track ONLY right before the insert (all
        // validation/limit refusals above leave the engine untouched). It is not
        // persisted: AudioClipBase::setParent() resets ownerTrack to null on load/move,
        // and PluginList treats a null owner as the MASTER list (maxNumMasterPlugins = 4
        // instead of maxPluginsOnClip = 5). Point it at the clip's track so the clip
        // limit applies.
        if (auto* track = getTrack (trackIndex))
            list->setTrackAndClip (track, clip);

        beginUndoTransaction ("Insert clip plugin");
        list->insertPlugin (plugin, fullIndex, nullptr);

        if (! list->contains (plugin.get()))
        {
            error = lastError = "Could not add plugin to the clip: " + description.name;
            return false;
        }

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::removeClipPlugin (int trackIndex, int clipIndex, int pluginIndex,
                                    juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = lastError = "No such clip plugin.";
            return false;
        }

        beginUndoTransaction ("Remove clip plugin");
        releaseEmbeddedEditorIfOwnedBy (*external);
        external->deleteFromParent();

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::getClipPluginState (int trackIndex, int clipIndex, int pluginIndex,
                                      juce::MemoryBlock& out, juce::String& error) const
    {
        out.reset();
        error.clear();

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = "No such clip plugin.";
            return false;
        }

        out = readExternalState (*external);
        return true;
    }

    bool Session::applyClipPluginStateDirect (te::EditItemID clipId,
                                              te::EditItemID pluginId,
                                              const juce::MemoryBlock& state)
    {
        if (edit == nullptr)
            return false;

        auto* clip = findAudioClipById (*edit, clipId);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;
        te::ExternalPlugin* external = nullptr;

        if (list != nullptr)
            for (auto* plugin : *list)
                if (auto* candidate = dynamic_cast<te::ExternalPlugin*> (plugin);
                    candidate != nullptr && candidate->itemID == pluginId)
                {
                    external = candidate;
                    break;
                }

        auto* instance = external != nullptr ? external->getAudioPluginInstance() : nullptr;

        if (external == nullptr || instance == nullptr)
            return false;

        // Undo/redo must not write through the UndoManager again: apply the state to
        // the live instance and write the plugin's ValueTree state property directly
        // (same encoding Tracktion uses).
        instance->suspendProcessing (true);
        instance->setStateInformation (state.getData(), (int) state.getSize());
        instance->suspendProcessing (false);

        if (state.getSize() > 0)
            external->state.setProperty (te::IDs::state, state.toBase64Encoding(), nullptr);
        else
            external->state.removeProperty (te::IDs::state, nullptr);

        // Keep the program number in sync too. KNOWN LIMITATION (same as the C1 track
        // external state path): a bus-layout change and Tracktion's changed-parameter
        // markers are normally flushed by `flushPluginStateToValueTree`, which must
        // not run inside undo/redo (it writes through the UndoManager). The raw state
        // chunk is restored on reopen, so the live instance and the plugin state agree;
        // the layout property may lag until the next normal save.
        if (instance->getNumPrograms() > 0)
            external->state.setProperty (te::IDs::programNum,
                                         instance->getCurrentProgram(), nullptr);

        return true;
    }

    bool Session::setClipPluginState (int trackIndex, int clipIndex, int pluginIndex,
                                      const juce::MemoryBlock& state, juce::String& error,
                                      bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;

        if (edit == nullptr || external == nullptr)
        {
            error = lastError = "No such clip plugin.";
            return false;
        }

        auto* instance = external->getAudioPluginInstance();

        if (instance == nullptr)
        {
            external->initialiseFully();
            instance = external->getAudioPluginInstance();
        }

        if (instance == nullptr)
        {
            error = lastError = "The plugin has no live instance.";
            return false;
        }

        const auto current = readExternalState (*external);

        if (current.getSize() == state.getSize()
            && (state.getSize() == 0
                || std::memcmp (current.getData(), state.getData(), state.getSize()) == 0))
        {
            clearLastError();
            return true;   // equal bytes: no undo step, no save, no change message
        }

        beginUndoTransaction ("Set clip plugin state");
        edit->getUndoManager().perform (new ClipPluginStateUndoAction (
            *this, clip->itemID, external->itemID, current, state));

        if (persist)
        {
            save();
            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::showClipPluginEditor (int trackIndex, int clipIndex, int pluginIndex)
    {
        if (edit == nullptr)
            return false;

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;

        if (external == nullptr || externalMissing (*external))
            return false;

        // One editor per instance: drop the slot's in-window editor of this
        // plugin before opening the separate window.
        releaseEmbeddedEditorIfOwnedBy (*external);

        ensureExternalInstance (*external);
        external->showWindowExplicitly();
        return isClipPluginEditorWindowOpen (trackIndex, clipIndex, pluginIndex);
    }

    //==============================================================================
    // C3 — editor slot (docs/UX_FX_WINDOW.md §3.7)
    void Session::releaseEmbeddedEditor()
    {
        embeddedEditor.reset();
        embeddedPluginId = te::EditItemID();
        embeddedClipId = te::EditItemID();
        embeddedIsClip = false;
        embeddedIsMaster = false;
    }

    void Session::releaseEmbeddedEditorIfOwnedBy (const te::ExternalPlugin& plugin)
    {
        if (embeddedEditor != nullptr && embeddedPluginId == plugin.itemID)
            releaseEmbeddedEditor();
    }

    void Session::releaseEmbeddedEditorIfOwnedByClip (te::EditItemID clipId)
    {
        if (embeddedEditor != nullptr && embeddedIsClip && embeddedClipId == clipId)
            releaseEmbeddedEditor();
    }

    bool Session::isPluginEditorWindowOpen (const te::ExternalPlugin& external)
    {
        auto* windowState = external.windowState.get();

        if (windowState == nullptr)
            return false;

        return windowState->isWindowShowing() || windowState->pluginWindow != nullptr;
    }

    bool Session::bringPluginWindowToFront (te::ExternalPlugin& external)
    {
        auto* windowState = external.windowState.get();

        if (windowState == nullptr || windowState->pluginWindow == nullptr)
            return false;

        auto* window = windowState->pluginWindow.get();

        if (auto* documentWindow = dynamic_cast<juce::DocumentWindow*> (window))
            if (documentWindow->isMinimised())
                documentWindow->setMinimised (false);

        window->setVisible (true);
        window->toFront (true);
        return windowState->isWindowShowing() || windowState->pluginWindow != nullptr;
    }

    bool Session::closePluginEditorWindow (te::ExternalPlugin& external)
    {
        auto* windowState = external.windowState.get();

        if (windowState == nullptr)
            return true;

        if (windowState->pluginWindow != nullptr)
        {
            windowState->closeWindowExplicitly();

            // closeWindowExplicitly() only deletes a VISIBLE window; a hidden one
            // must go through hideWindowForShutdown() so no stale content editor
            // stays alive (and no second editor can be created on the instance).
            if (windowState->pluginWindow != nullptr)
                windowState->hideWindowForShutdown();

            windowState->temporarilyHidden = false;
        }

        return windowState->pluginWindow == nullptr && ! windowState->isWindowShowing();
    }

    juce::Component* Session::acquirePluginEditorFor (te::ExternalPlugin& external,
                                                      bool isClip, te::EditItemID clipId,
                                                      juce::String& error, bool isMaster)
    {
        error.clear();

        if (isPluginEditorWindowOpen (external))
        {
            error = "Editor is open in a separate window.";
            return nullptr;
        }

        if (externalMissing (external))
        {
            error = "Plugin not found.";
            return nullptr;
        }

        // Idempotent for the same plugin: the existing editor is returned.
        if (embeddedEditor != nullptr && embeddedPluginId == external.itemID
            && embeddedIsClip == isClip && embeddedClipId == clipId
            && embeddedIsMaster == isMaster)
            return embeddedEditor.get();

        // Destroy-before-create: release any other embedded editor first.
        releaseEmbeddedEditor();

        ensureExternalInstance (external);

        auto result = createPluginEditorSafely (external);

        if (result.error.isNotEmpty())
        {
            error = result.error;
            return nullptr;
        }

        if (result.editor == nullptr)
            return nullptr;   // no in-window editor: valid, not an error

        embeddedEditor = std::move (result.editor);
        embeddedPluginId = external.itemID;
        embeddedClipId = clipId;
        embeddedIsClip = isClip;
        embeddedIsMaster = isMaster;
        return embeddedEditor.get();
    }

    juce::Component* Session::acquireTrackPluginEditor (int trackIndex, int pluginIndex,
                                                        juce::String& error)
    {
        error.clear();

        if (edit == nullptr)
        {
            error = "No open session.";
            return nullptr;
        }

        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = "No such plugin.";
            return nullptr;
        }

        return acquirePluginEditorFor (*external, false, te::EditItemID(), error);
    }

    juce::Component* Session::acquireClipPluginEditor (int trackIndex, int clipIndex,
                                                       int pluginIndex, juce::String& error)
    {
        error.clear();

        if (edit == nullptr)
        {
            error = "No open session.";
            return nullptr;
        }

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = clip == nullptr ? "No such clip." : "No such plugin.";
            return nullptr;
        }

        return acquirePluginEditorFor (*external, true, clip->itemID, error);
    }

    void Session::releaseTrackPluginEditor()
    {
        if (embeddedEditor != nullptr && ! embeddedIsClip && ! embeddedIsMaster)
            releaseEmbeddedEditor();
    }

    void Session::releaseClipPluginEditor()
    {
        if (embeddedEditor != nullptr && embeddedIsClip)
            releaseEmbeddedEditor();
    }

    void Session::releaseMasterPluginEditor()
    {
        if (embeddedEditor != nullptr && embeddedIsMaster)
            releaseEmbeddedEditor();
    }

    juce::Component* Session::acquireMasterPluginEditor (int pluginIndex, juce::String& error)
    {
        error.clear();

        if (edit == nullptr)
        {
            error = "No open session.";
            return nullptr;
        }

        auto* external = masterExternalPluginAt (*edit, pluginIndex);

        if (external == nullptr)
        {
            error = "No such plugin.";
            return nullptr;
        }

        return acquirePluginEditorFor (*external, false, te::EditItemID(), error, true);
    }

    bool Session::isMasterPluginEditorWindowOpen (int pluginIndex) const
    {
        auto* external = edit != nullptr ? masterExternalPluginAt (*edit, pluginIndex) : nullptr;
        return external != nullptr && isPluginEditorWindowOpen (*external);
    }

    bool Session::closeMasterPluginEditorWindow (int pluginIndex)
    {
        auto* external = edit != nullptr ? masterExternalPluginAt (*edit, pluginIndex) : nullptr;
        return external != nullptr && closePluginEditorWindow (*external);
    }

    bool Session::bringMasterPluginEditorWindowToFront (int pluginIndex)
    {
        auto* external = edit != nullptr ? masterExternalPluginAt (*edit, pluginIndex) : nullptr;
        return external != nullptr && bringPluginWindowToFront (*external);
    }

    bool Session::showMasterPluginEditor (int pluginIndex)
    {
        if (edit == nullptr)
            return false;

        auto* external = masterExternalPluginAt (*edit, pluginIndex);

        if (external == nullptr || externalMissing (*external))
            return false;

        releaseEmbeddedEditorIfOwnedBy (*external);
        ensureExternalInstance (*external);
        external->showWindowExplicitly();
        return isMasterPluginEditorWindowOpen (pluginIndex);
    }

    bool Session::isTrackPluginEditorWindowOpen (int trackIndex, int pluginIndex) const
    {
        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;
        return external != nullptr && isPluginEditorWindowOpen (*external);
    }

    bool Session::isClipPluginEditorWindowOpen (int trackIndex, int clipIndex,
                                                int pluginIndex) const
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;
        return external != nullptr && isPluginEditorWindowOpen (*external);
    }

    bool Session::closeTrackPluginEditorWindow (int trackIndex, int pluginIndex)
    {
        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;
        return external != nullptr && closePluginEditorWindow (*external);
    }

    bool Session::closeClipPluginEditorWindow (int trackIndex, int clipIndex, int pluginIndex)
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;
        return external != nullptr && closePluginEditorWindow (*external);
    }

    bool Session::bringTrackPluginEditorWindowToFront (int trackIndex, int pluginIndex)
    {
        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;
        return external != nullptr && bringPluginWindowToFront (*external);
    }

    bool Session::bringClipPluginEditorWindowToFront (int trackIndex, int clipIndex,
                                                      int pluginIndex)
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;
        return external != nullptr && bringPluginWindowToFront (*external);
    }

    std::vector<Session::BuiltinPluginInfo> Session::getClipBuiltinPlugins (int trackIndex,
                                                                            int clipIndex) const
    {
        std::vector<BuiltinPluginInfo> builtins;
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;

        if (list == nullptr)
            return builtins;

        for (auto* plugin : *list)
        {
            if (plugin == nullptr || dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr)
                continue;

            if (const auto* type = rrs::builtin::findByXmlTypeName (plugin->getPluginType()))
                builtins.push_back ({ type->typeId, plugin->getPluginType(),
                                      (int) builtins.size(), isPluginEnabledForData (*plugin) });
        }

        return builtins;
    }

    bool Session::insertClipBuiltinPlugin (int trackIndex, int clipIndex,
                                           const juce::String& typeId, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;

        if (list == nullptr)
        {
            error = lastError = "No such clip.";
            return false;
        }

        const auto* type = rrs::builtin::find (typeId);

        if (type == nullptr)
        {
            error = lastError = "Unknown built-in effect \"" + typeId + "\" (available: "
                                + rrs::builtin::availableIds() + ")";
            return false;
        }

        const auto limits = edit->engine.getEngineBehaviour().getEditLimits();

        if (list->size() >= limits.maxPluginsOnClip)
        {
            error = lastError = "This clip already has the maximum of "
                                + juce::String (limits.maxPluginsOnClip) + " plugins.";
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (type->xmlTypeName, {});

        if (plugin == nullptr)
        {
            error = lastError = "Could not create the built-in effect: "
                                + type->displayName;
            return false;
        }

        // See insertClipPluginAtExternalOrdinal: ownerTrack is not persisted and
        // setParent() resets it; set it right before the insert (after every refusal).
        if (auto* track = getTrack (trackIndex))
            list->setTrackAndClip (track, clip);

        beginUndoTransaction ("Insert clip built-in effect");
        list->insertPlugin (plugin, list->size(), nullptr);

        if (! list->contains (plugin.get()))
        {
            error = lastError = "Could not add the built-in effect to the clip: "
                                + type->displayName;
            return false;
        }

        commitStructural();
        lastError.clear();
        return true;
    }

    bool Session::removeClipBuiltinPlugin (int trackIndex, int clipIndex, int builtinIndex,
                                           juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;
        auto* plugin = list != nullptr ? builtinEffectInList (*list, builtinIndex) : nullptr;

        if (plugin == nullptr)
        {
            error = lastError = "No such clip built-in effect.";
            return false;
        }

        beginUndoTransaction ("Remove clip built-in effect");
        plugin->deleteFromParent();

        commitStructural();
        lastError.clear();
        return true;
    }

    std::vector<Session::BuiltinParameterInfo> Session::getClipBuiltinPluginParameters (
        int trackIndex, int clipIndex, int builtinIndex) const
    {
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;

        if (list == nullptr)
            return {};

        if (auto* plugin = builtinEffectInList (*list, builtinIndex))
            return collectBuiltinParameters (*plugin);

        return {};
    }

    bool Session::applyClipBuiltinParameterDirect (te::EditItemID clipId,
                                                   te::EditItemID pluginId,
                                                   const juce::String& paramId, float value)
    {
        if (edit == nullptr)
            return false;

        auto* clip = findAudioClipById (*edit, clipId);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;

        if (list == nullptr)
            return false;

        for (auto* plugin : *list)
        {
            if (plugin == nullptr || plugin->itemID != pluginId)
                continue;

            for (auto* parameter : plugin->getAutomatableParameters())
            {
                if (parameter == nullptr || ! parameter->paramID.equalsIgnoreCase (paramId))
                    continue;

                const auto range = parameter->getValueRange();
                parameter->setParameter (juce::jlimit (range.getStart(), range.getEnd(), value),
                                         juce::sendNotification);
                return true;
            }
        }

        return false;
    }

    void Session::beginClipBuiltinPluginParameterGesture (const juce::String& transactionName)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        clipBuiltinGestureActive = false;
        clipBuiltinGestureDirty = false;

        if (edit == nullptr)
            return;

        beginUndoTransaction (transactionName);
        clipBuiltinGestureActive = true;
    }

    void Session::endClipBuiltinPluginParameterGesture()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        if (! clipBuiltinGestureActive)
            return;

        clipBuiltinGestureActive = false;

        if (! clipBuiltinGestureDirty || edit == nullptr)
        {
            clipBuiltinGestureDirty = false;
            return;
        }

        clipBuiltinGestureDirty = false;
        save();
        notifyChanged();
    }

    bool Session::isPluginEnabledForData (const tracktion::Plugin& plugin) const
    {
        for (auto& id : monitoringBypassIds)
            if (id == plugin.itemID)
                return true;

        return plugin.isEnabled();
    }

    bool Session::setPluginEnabledInternal (tracktion::Plugin* plugin, bool shouldBeEnabled,
                                            const juce::String& transactionName, bool persist,
                                            juce::String& error)
    {
        error.clear();

        if (edit == nullptr || plugin == nullptr)
        {
            error = lastError = "No such plugin.";
            return false;
        }

        if (monitoringBypassActive)
            clearMonitoringBypass();

        if (plugin->isEnabled() == shouldBeEnabled)
        {
            clearLastError();
            return true;   // equal value: no undo step, no save, no change
        }

        if (! shouldBeEnabled && ! plugin->canBeDisabled())
        {
            error = lastError = "This plugin cannot be disabled.";
            return false;
        }

        beginUndoTransaction (transactionName);
        plugin->setEnabled (shouldBeEnabled);

        if (plugin->isEnabled() != shouldBeEnabled)
        {
            error = lastError = "The plugin refused the bypass change.";
            return false;
        }

        if (persist)
        {
            save();
            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::setPluginEnabled (int trackIndex, int pluginIndex, bool shouldBeEnabled,
                                    juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = lastError = "No such plugin.";
            return false;
        }

        return setPluginEnabledInternal (external, shouldBeEnabled, "Bypass plugin", persist,
                                         error);
    }

    bool Session::setBuiltinPluginEnabled (int trackIndex, int builtinIndex,
                                           bool shouldBeEnabled, juce::String& error,
                                           bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        auto* track = getTrack (trackIndex);
        auto* plugin = track != nullptr ? builtinEffectAt (*track, builtinIndex) : nullptr;

        if (plugin == nullptr)
        {
            error = lastError = "No such built-in effect.";
            return false;
        }

        return setPluginEnabledInternal (plugin, shouldBeEnabled, "Bypass built-in effect",
                                         persist, error);
    }

    bool Session::setMasterPluginEnabled (int pluginIndex, bool shouldBeEnabled,
                                          juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        auto* plugin = edit != nullptr ? masterExternalPluginAt (*edit, pluginIndex) : nullptr;

        if (plugin == nullptr)
        {
            error = lastError = "No such master plugin.";
            return false;
        }

        return setPluginEnabledInternal (plugin, shouldBeEnabled, "Bypass master plugin",
                                         persist, error);
    }

    bool Session::setMasterBuiltinPluginEnabled (int builtinIndex, bool shouldBeEnabled,
                                                 juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        auto* plugin = edit != nullptr
                           ? builtinEffectInList (edit->getMasterPluginList(), builtinIndex)
                           : nullptr;

        if (plugin == nullptr)
        {
            error = lastError = "No such master built-in effect.";
            return false;
        }

        return setPluginEnabledInternal (plugin, shouldBeEnabled,
                                         "Bypass master built-in effect", persist, error);
    }

    bool Session::setClipPluginEnabled (int trackIndex, int clipIndex, int pluginIndex,
                                        bool shouldBeEnabled, juce::String& error,
                                        bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* external = clip != nullptr ? clipExternalPluginAt (*clip, pluginIndex) : nullptr;

        if (external == nullptr)
        {
            error = lastError = "No such clip plugin.";
            return false;
        }

        return setPluginEnabledInternal (external, shouldBeEnabled, "Bypass clip plugin",
                                         persist, error);
    }

    bool Session::setClipBuiltinPluginEnabled (int trackIndex, int clipIndex,
                                               int builtinIndex, bool shouldBeEnabled,
                                               juce::String& error, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;
        auto* plugin = list != nullptr ? builtinEffectInList (*list, builtinIndex) : nullptr;

        if (plugin == nullptr)
        {
            error = lastError = "No such clip built-in effect.";
            return false;
        }

        return setPluginEnabledInternal (plugin, shouldBeEnabled,
                                         "Bypass clip built-in effect", persist, error);
    }

    bool Session::setMonitoringBypass (MonitoringBypassScope scope, int trackIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (edit == nullptr)
        {
            lastError = "No open session.";
            return false;
        }

        clearMonitoringBypass();

        if (scope == MonitoringBypassScope::none)
            return true;

        monitoringBypassTrackIndex = trackIndex;

        if ((scope == MonitoringBypassScope::trackFx
             || scope == MonitoringBypassScope::trackInstrument)
            && (trackIndex < 0 || trackIndex >= getNumAudioTracks()))
        {
            lastError = "No such track.";
            return false;
        }

        std::vector<te::Plugin*> targets;

        auto addPlugin = [&] (te::Plugin* plugin)
        {
            if (plugin == nullptr || targets.end() != std::find (targets.begin(), targets.end(), plugin))
                return;

            const auto type = plugin->getPluginType();

            if (isSystemMasterPluginType (type))
                return;

            if (! plugin->canBeDisabled() || ! plugin->isEnabled())
                return;

            targets.push_back (plugin);
        };

        auto addClipFx = [&] (int track, te::AudioClipBase& clip)
        {
            juce::ignoreUnused (track);
            auto* list = clip.getPluginList();

            if (list == nullptr)
                return;

            for (auto* plugin : *list)
                if (plugin != nullptr
                    && (dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr
                        || rrs::builtin::findByXmlTypeName (plugin->getPluginType()) != nullptr))
                    addPlugin (plugin);
        };

        auto addTrackFx = [&] (int trackIndexToScan)
        {
            auto* track = getTrack (trackIndexToScan);

            if (track == nullptr)
                return;

            for (auto* plugin : track->pluginList)
                if (plugin != nullptr
                    && (dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr
                        || rrs::builtin::findByXmlTypeName (plugin->getPluginType()) != nullptr))
                    addPlugin (plugin);

            for (auto& clipInfo : getClips (trackIndexToScan))
                if (auto* audioClip = audioClipAt (trackIndexToScan, clipInfo.clipIndex))
                    addClipFx (trackIndexToScan, *audioClip);
        };

        auto addInstrument = [&] (int trackIndexToScan)
        {
            auto* track = getTrack (trackIndexToScan);

            if (track == nullptr)
                return;

            for (auto* plugin : track->pluginList)
                if (plugin != nullptr && plugin->isSynth())
                    addPlugin (plugin);
        };

        auto addMasterFx = [&] ()
        {
            for (auto* plugin : edit->getMasterPluginList())
            {
                if (plugin == nullptr)
                    continue;

                const auto type = plugin->getPluginType();

                if (isSystemMasterPluginType (type))
                    continue;

                if (dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr
                    || rrs::builtin::findByXmlTypeName (type) != nullptr)
                    addPlugin (plugin);
            }
        };

        switch (scope)
        {
            case MonitoringBypassScope::none:
                break;
            case MonitoringBypassScope::trackFx:
                addTrackFx (trackIndex);
                break;
            case MonitoringBypassScope::trackInstrument:
                addInstrument (trackIndex);
                break;
            case MonitoringBypassScope::masterFx:
                addMasterFx();
                break;
            case MonitoringBypassScope::allFx:
                for (int t = 0; t < getNumAudioTracks(); ++t)
                {
                    addTrackFx (t);
                    addInstrument (t);
                }

                addMasterFx();
                break;
        }

        // Disable WITHOUT undo/save: a direct ValueTree property write (nullptr
        // UndoManager) so a monitoring A/B never becomes a mix edit.
        monitoringBypassScope = scope;
        monitoringBypassTrackIndex = (scope == MonitoringBypassScope::trackFx
                                      || scope == MonitoringBypassScope::trackInstrument)
                                         ? trackIndex
                                         : -1;

        for (auto* plugin : targets)
        {
            monitoringBypassIds.push_back (plugin->itemID);
            plugin->state.setProperty (te::IDs::enabled, false, nullptr);
        }

        monitoringBypassActive = true;

        if (! targets.empty() && edit != nullptr)
            edit->restartPlayback();

        notifyChanged();
        return true;
    }

    void Session::clearMonitoringBypass()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        clearMonitoringBypassInternal (/*notify*/ true);
    }

    void Session::clearMonitoringBypassInternal (bool notify, bool restartPlayback)
    {
        const bool wasActive = monitoringBypassActive;
        monitoringBypassActive = false;
        monitoringBypassScope = MonitoringBypassScope::none;
        monitoringBypassTrackIndex = -1;

        if (edit != nullptr && ! monitoringBypassIds.empty())
        {
            for (auto* plugin : te::getAllPlugins (*edit, true))
            {
                if (plugin == nullptr)
                    continue;

                for (auto& id : monitoringBypassIds)
                    if (plugin->itemID == id)
                    {
                        plugin->state.setProperty (te::IDs::enabled, true, nullptr);
                        break;
                    }
            }

            if (restartPlayback)
                edit->restartPlayback();
        }

        monitoringBypassIds.clear();

        if (wasActive && notify)
            notifyChanged();
    }

    void Session::restoreMonitoringBypassState (const std::vector<te::EditItemID>& ids,
                                                MonitoringBypassScope scope, int trackIndex,
                                                bool restartPlayback)
    {
        monitoringBypassActive = true;
        monitoringBypassScope = scope;
        monitoringBypassTrackIndex = trackIndex;
        monitoringBypassIds = ids;

        if (edit == nullptr || monitoringBypassIds.empty())
            return;

        for (auto* plugin : te::getAllPlugins (*edit, true))
        {
            if (plugin == nullptr)
                continue;

            for (auto& id : monitoringBypassIds)
                if (plugin->itemID == id)
                {
                    plugin->state.setProperty (te::IDs::enabled, false, nullptr);
                    break;
                }
        }

        if (restartPlayback)
            edit->restartPlayback();
    }

    bool Session::setClipBuiltinPluginParameter (int trackIndex, int clipIndex,
                                                 int builtinIndex, const juce::String& nameOrId,
                                                 float value, juce::String& error,
                                                 bool joinGesture, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No open session.";
            return false;
        }

        auto* clip = audioClipAt (trackIndex, clipIndex);
        auto* list = clip != nullptr ? clip->getPluginList() : nullptr;
        auto* plugin = list != nullptr ? builtinEffectInList (*list, builtinIndex) : nullptr;

        if (plugin == nullptr)
        {
            error = lastError = "No such clip built-in effect.";
            return false;
        }

        const auto wanted = nameOrId.trim();

        for (auto* parameter : plugin->getAutomatableParameters())
        {
            if (parameter == nullptr)
                continue;

            if (! parameter->paramID.equalsIgnoreCase (wanted)
                && ! parameter->getParameterName().equalsIgnoreCase (wanted))
                continue;

            const auto range = parameter->getValueRange();
            const auto clamped = juce::jlimit (range.getStart(), range.getEnd(), value);
            const auto oldValue = parameter->getCurrentValue();

            if (oldValue == clamped)
            {
                lastError.clear();
                return true;
            }

            const bool inGesture = joinGesture && clipBuiltinGestureActive;

            if (! inGesture)
                beginUndoTransaction ("Set clip built-in effect parameter");

            edit->getUndoManager().perform (new ClipBuiltinParameterUndoAction (
                *this, clip->itemID, plugin->itemID, parameter->paramID, oldValue, clamped));

            if (inGesture)
            {
                clipBuiltinGestureDirty = true;
            }
            else if (persist)
            {
                save();
                notifyChanged();
            }

            lastError.clear();
            return true;
        }

        error = "Unknown parameter \"" + wanted + "\"";
        lastError = error;
        return false;
    }

    bool Session::insertPluginInternal (int trackIndex, const juce::PluginDescription& description,
                                        int pluginIndex, int externalOrdinal)
    {
        if (rejectAbMeasurementMutation ("insert a plugin"))
            return false;

        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        // Effects only. An instrument/generator/panner inserted as an effect
        // either has no audio input or mangles the signal (owner bug: inserting
        // DLSMusicDevice / HRTFPanner killed the track). Reject *before* touching
        // the track so its audio graph is left exactly as it was.
        if (auto reason = plugin_selection::insertRejectionReason (description.isInstrument,
                                                                   description.category,
                                                                   description.numInputChannels,
                                                                   description.numOutputChannels);
            reason.isNotEmpty())
        {
            lastError = reason;
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (te::ExternalPlugin::xmlTypeName, description);

        if (plugin == nullptr)
        {
            lastError = "Could not create plugin: " + description.name;
            return false;
        }

        // Re-check against the live instance when one is already available: a
        // scanned description can carry unknown 0/0 counts, and this catches a
        // genuine layout mismatch before the plugin joins the chain. The plugin
        // reference is dropped on rejection, so nothing is inserted.
        if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin.get()))
        {
            if (auto* instance = external->getAudioPluginInstance())
            {
                if (auto reason = plugin_selection::insertRejectionReason (
                        description.isInstrument,
                        description.category,
                        instance->getTotalNumInputChannels(),
                        instance->getTotalNumOutputChannels());
                    reason.isNotEmpty())
                {
                    lastError = reason;
                    return false;
                }
            }
        }

        // ONE undo step: lazy gain-stage taps created below and the insert itself
        // both belong to this transaction (the taps count as part of the insert,
        // never as a stray untracked edit).
        beginUndoTransaction ("Insert plugin");

        // R4: user FX must live in the FX zone — after the pre-FX tap and BEFORE
        // the post-FX makeup/fader, otherwise the FX/F meters lie and the FX would
        // not follow the fader.
        ensureTrackGainStagePlugins();

        int requestedIndex = pluginIndex;

        if (requestedIndex < 0 && externalOrdinal >= 0)
        {
            // Positional external insert (recipes/scenes): resolved AFTER the
            // gain-stage taps exist so the full-list index is stable.
            int seen = 0;
            int position = 0;
            requestedIndex = -1;

            for (auto* existing : track->pluginList)
            {
                if (dynamic_cast<te::ExternalPlugin*> (existing) != nullptr)
                {
                    if (seen == externalOrdinal)
                    {
                        requestedIndex = position;
                        break;
                    }

                    ++seen;
                }

                ++position;
            }
        }

        {
            auto* pre = findGainStagePlugin (trackIndex, 0);
            auto* post = findGainStagePlugin (trackIndex, 1);
            auto* faderTap = findGainStagePlugin (trackIndex, 2);
            const int lower = pre != nullptr ? track->pluginList.indexOf (pre) + 1 : 0;

            if (post != nullptr)
            {
                const int upper = track->pluginList.indexOf (post);
                pluginIndex = rrs::gainstage::fxInsertIndex (lower, upper,
                                                             requestedIndex < 0 ? upper
                                                                                : requestedIndex);
            }
            else if (faderTap != nullptr)
            {
                const int upper = track->pluginList.indexOf (faderTap);
                pluginIndex = rrs::gainstage::fxInsertIndex (lower, upper,
                                                             requestedIndex < 0 ? upper
                                                                                : requestedIndex);
            }
            else
            {
                // ensureTrackGainStagePlugins skipped (recording/render): never
                // clamp blindly to the end; keep the request, bounded by the list.
                pluginIndex = juce::jlimit (0, track->pluginList.size(),
                                            requestedIndex < 0 ? track->pluginList.size()
                                                               : requestedIndex);
                std::cerr << "[gain-stage] taps missing; inserting FX without zone clamp"
                          << std::endl;
            }
        }

        track->pluginList.insertPlugin (plugin, pluginIndex, nullptr);

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::insertPlugin (int trackIndex, const juce::PluginDescription& description, int pluginIndex)
    {
        return insertPluginInternal (trackIndex, description, pluginIndex, -1);
    }

    bool Session::insertPluginAtExternalOrdinal (int trackIndex,
                                                 const juce::PluginDescription& description,
                                                 int externalOrdinal)
    {
        return insertPluginInternal (trackIndex, description, -1, externalOrdinal);
    }

    bool Session::removePlugin (int trackIndex, int pluginIndex)
    {
        if (rejectAbMeasurementMutation ("remove a plugin"))
            return false;

        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        auto* external = externalPluginAt (*track, pluginIndex);

        if (external == nullptr)
        {
            lastError = "No such plugin.";
            return false;
        }

        // Closes the editor window (hideWindowForShutdown) and detaches it from
        // the Edit's ValueTree so the next save drops it. C3: release an embedded
        // in-window editor of this plugin first too.
        const bool removedInstrument = external->isSynth();
        releaseEmbeddedEditorIfOwnedBy (*external);
        beginUndoTransaction ("Remove plugin");
        external->deleteFromParent();

        // Removing the last instrument from a track that was converted from an
        // input track restores the input state (marker, mapping, monitoring) —
        // only converted tracks carry the restore marker, so native MIDI tracks
        // are never touched.
        if (removedInstrument && ! trackHasInstrument (trackIndex))
            restoreInputStateFromMarker (trackIndex);

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::removeInstrument (int trackIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        // The hosted instrument is the track's first synth plugin; unlike the
        // effect insert chain this can be a built-in (internal) synth, which the
        // external-plugin path cannot address.
        te::Plugin* instrument = nullptr;

        for (auto* plugin : track->pluginList)
            if (plugin != nullptr && plugin->isSynth())
            {
                instrument = plugin;
                break;
            }

        if (instrument == nullptr)
        {
            lastError = "This track has no instrument to remove.";
            return false;
        }

        if (auto* external = dynamic_cast<te::ExternalPlugin*> (instrument))
            releaseEmbeddedEditorIfOwnedBy (*external);

        instrument->deleteFromParent();

        if (! trackHasInstrument (trackIndex))
            restoreInputStateFromMarker (trackIndex);

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::showPluginEditor (int trackIndex, int pluginIndex)
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return false;

        auto* external = externalPluginAt (*track, pluginIndex);

        if (external == nullptr || externalMissing (*external))
            return false;

        // One editor per instance: drop the slot's in-window editor of this
        // plugin before opening the separate window.
        releaseEmbeddedEditorIfOwnedBy (*external);

        ensureExternalInstance (*external);
        external->showWindowExplicitly();
        return isTrackPluginEditorWindowOpen (trackIndex, pluginIndex);
    }

    //==============================================================================
    // Instrument hosting (Epic 5 - FR-MIDI-3)
    bool Session::trackHasInstrument (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return false;

        for (auto* plugin : track->pluginList)
            if (plugin != nullptr && plugin->isSynth())
                return true;

        return false;
    }

    int Session::resolveInstrumentInsertTarget (int trackIndex, bool& createdNew)
    {
        createdNew = false;

        // A failed insert must not leave a stale "where did it go" answer behind.
        lastInstrumentInsertTrack = -1;
        lastInstrumentInsertCreatedTrackFlag = false;

        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return -1;

        // An input track is the monitoring path - never convert it just to host an
        // instrument. Put the instrument on a dedicated MIDI track instead, so the
        // input track keeps its marker, device and monitoring completely intact.
        if (! isInputTrack (*track))
            return trackIndex;

        const auto fresh = createMidiTrackInternal ({});

        if (fresh >= 0)
        {
            createdNew = true;
            return fresh;
        }

        // Could not append a MIDI track: fail the insert instead of converting
        // the input track in place. An in-place conversion would detach the
        // hardware input (a momentary mic dropout) and leave a MIDI track with no
        // instrument if the plugin then failed to load - contradicting "an insert
        // must never kill the mic".
        return -1;
    }

    void Session::discardNewInstrumentTrack (int trackIndex, bool createdNew)
    {
        if (! createdNew || edit == nullptr)
            return;

        if (auto* track = getTrack (trackIndex))
        {
            detachMeters();
            edit->deleteTrack (track);
            refreshMetersIfNeeded();
        }

        // A rolled-back insert leaves the model row it declared behind: drop it by
        // identity (never an unbound row), so the panel does not show a track the
        // engine no longer has.
        if (prunePhantomModelTracks() > 0)
        {
            storeInputTrackModelInEdit();
            pruneRoutingToModel();
        }
    }

    bool Session::insertInstrumentPlugin (int trackIndex, const juce::PluginDescription& description)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        // Instrument slot only: audio effects belong in the effect insert chain
        // on the track's Plugins panel (see studio/PluginSelection.h).
        if (auto reason = plugin_selection::instrumentRejectionReason (description.isInstrument,
                                                                       description.category);
            reason.isNotEmpty())
        {
            lastError = reason;
            return false;
        }

        // Resolve the actual destination first: an input-track target spawns a
        // separate MIDI track (monitoring is preserved); any other track hosts the
        // instrument directly. The returned index is where the insert happens.
        bool createdNew = false;
        const auto target = resolveInstrumentInsertTarget (trackIndex, createdNew);

        if (target < 0)
        {
            lastError = "Could not create a MIDI track for the instrument.";
            return false;
        }

        auto* targetTrack = getTrack (target);

        if (targetTrack == nullptr)
        {
            discardNewInstrumentTrack (target, createdNew);
            lastError = "No such track.";
            return false;
        }

        // Instrument-first chain: one instrument per track. A second insert is
        // rejected rather than silently stacking (a second synth would make the
        // audio path ambiguous). Remove the first to swap.
        if (trackHasInstrument (target))
        {
            discardNewInstrumentTrack (target, createdNew);
            lastError = "This track already hosts an instrument. "
                        "Remove it first to insert a different one.";
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (te::ExternalPlugin::xmlTypeName, description);

        if (plugin == nullptr)
        {
            // A failed create must not leave the auto-created MIDI track behind:
            // the insert failed, so the destination must not survive either.
            discardNewInstrumentTrack (target, createdNew);
            lastError = "Could not create instrument: " + description.name;
            return false;
        }

        // Insert the instrument at the head of the chain (it must generate before
        // any effect), then mark the destination as a MIDI track. The input track
        // (when the target was one) is deliberately left untouched.
        targetTrack->pluginList.insertPlugin (plugin, 0, nullptr);
        targetTrack->state.setProperty (idMidiTrack, true, nullptr);

        lastInstrumentInsertTrack = target;
        lastInstrumentInsertCreatedTrackFlag = createdNew;

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::insertBuiltInInstrument (int trackIndex, const juce::String& xmlTypeName)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        if (xmlTypeName.isEmpty())
        {
            lastError = "No instrument type was given.";
            return false;
        }

        bool createdNew = false;
        const auto target = resolveInstrumentInsertTarget (trackIndex, createdNew);

        if (target < 0)
        {
            lastError = "Could not create a MIDI track for the instrument.";
            return false;
        }

        auto* targetTrack = getTrack (target);

        if (targetTrack == nullptr)
        {
            discardNewInstrumentTrack (target, createdNew);
            lastError = "No such track.";
            return false;
        }

        // Instrument-first chain: one instrument per track (see
        // insertInstrumentPlugin).
        if (trackHasInstrument (target))
        {
            discardNewInstrumentTrack (target, createdNew);
            lastError = "This track already hosts an instrument. "
                        "Remove it first to insert a different one.";
            return false;
        }

        auto plugin = edit->getPluginCache().createNewPlugin (xmlTypeName, {});

        if (plugin == nullptr)
        {
            discardNewInstrumentTrack (target, createdNew);
            lastError = "Could not create built-in instrument: " + xmlTypeName;
            return false;
        }

        targetTrack->pluginList.insertPlugin (plugin, 0, nullptr);
        targetTrack->state.setProperty (idMidiTrack, true, nullptr);

        lastInstrumentInsertTrack = target;
        lastInstrumentInsertCreatedTrackFlag = createdNew;

        commitStructural();
        clearLastError();
        return true;
    }

    //==============================================================================
    // MIDI input (Epic 5 - FR-MIDI-1/FR-MIDI-4)
    juce::StringArray Session::getMidiInputDeviceNames() const
    {
        juce::StringArray names;

        if (edit == nullptr)
            return names;

        for (auto& device : audio.deviceManager().getMidiInDevices())
            if (device != nullptr)
                names.add (device->getName());

        return names;
    }

    int Session::getNumMidiInputDevices() const
    {
        return edit != nullptr ? (int) audio.deviceManager().getMidiInDevices().size() : 0;
    }

    te::MidiInputDevice* Session::findMidiInputByName (const juce::String& name) const
    {
        if (edit == nullptr || name.isEmpty())
            return nullptr;

        for (auto& device : audio.deviceManager().getMidiInDevices())
            if (device != nullptr && device->getName() == name)
                return device.get();

        return nullptr;
    }

    bool Session::setMidiInputDeviceEnabled (int index, bool enabled)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto devices = audio.deviceManager().getMidiInDevices();

        if (! juce::isPositiveAndBelow (index, (int) devices.size()))
        {
            lastError = "No such MIDI input device.";
            return false;
        }

        auto& device = devices[(size_t) index];

        if (device == nullptr)
            return false;

        device->setEnabled (enabled);
        audio.deviceManager().dispatchPendingUpdates();
        clearLastError();
        notifyChanged();
        return true;
    }

    juce::String Session::getSelectedMidiInputName() const
    {
        return edit != nullptr ? edit->state.getProperty (idMidiInput).toString() : juce::String();
    }

    bool Session::setSelectedMidiInput (const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
            return false;

        const auto previous = getSelectedMidiInputName();

        // Switching (or clearing) the selection drops the previous device's
        // targets and record-enables, so an armed MIDI track cannot keep
        // listening to the old controller (Epic 5 QA: after switching input, the
        // armed track stayed on the old device).
        if (previous.isNotEmpty() && previous != name)
        {
            if (auto* oldDevice = findMidiInputByName (previous))
            {
                for (auto* instance : edit->getAllInputDevices())
                {
                    if (&instance->getInputDevice() != oldDevice)
                        continue;

                    for (auto target : instance->getTargets())
                    {
                        instance->setRecordingEnabled (target, false);
                        juce::ignoreUnused (instance->removeTarget (target, &edit->getUndoManager()));
                    }
                }
            }
        }

        edit->state.setProperty (idMidiInput, name, nullptr);

        if (name.isNotEmpty())
            if (auto* device = findMidiInputByName (name))
                device->setEnabled (true);

        audio.deviceManager().dispatchPendingUpdates();
        save();
        notifyChanged();
        clearLastError();
        return true;
    }

    bool Session::armMidiTrack (int trackIndex, bool shouldArm)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No track to arm.";
            return false;
        }

        if (! isMidiTrack (*track))
        {
            lastError = "Only MIDI tracks can be armed with a MIDI input.";
            return false;
        }

        // Resolve the selected MIDI input, falling back to the first device so a
        // fresh session can arm without an explicit selection.
        auto* device = findMidiInputByName (getSelectedMidiInputName());

        if (device == nullptr)
        {
            auto devices = audio.deviceManager().getMidiInDevices();

            if (! devices.empty())
                device = devices.front().get();

            if (device != nullptr)
                edit->state.setProperty (idMidiInput, device->getName(), nullptr);
        }

        if (device == nullptr)
        {
            lastError = "No MIDI input device is available.";
            return false;
        }

        device->setEnabled (true);

        // The playback graph owns the input-device instances, so rebuild it (and
        // flush the pending device updates) *before* enumerating: a just-enabled
        // controller otherwise has no instance yet and the route spuriously
        // fails. Retried once because the device list is rebuilt asynchronously.
        auto routeToTrack = [&]() -> bool
        {
            bool routed = false;

            for (auto* instance : edit->getAllInputDevices())
            {
                if (dynamic_cast<te::MidiInputDevice*> (&instance->getInputDevice()) == nullptr)
                    continue;

                if (&instance->getInputDevice() != device)
                    continue;

                if (auto result = instance->setTarget (track->itemID, true, &edit->getUndoManager(), 0); ! result)
                {
                    lastError = result.error();
                    continue;
                }

                instance->setRecordingEnabled (track->itemID, shouldArm);
                routed = true;
            }

            return routed;
        };

        edit->restartPlayback();
        audio.deviceManager().dispatchPendingUpdates();

        bool found = routeToTrack();

        if (! found)
        {
            edit->restartPlayback();
            audio.deviceManager().dispatchPendingUpdates();
            found = routeToTrack();
        }

        if (! found)
        {
            lastError = "Could not route the MIDI input to the track.";
            return false;
        }

        clearLastError();
        notifyChanged();
        return true;
    }

    bool Session::isMidiTrackArmed (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return false;

        for (auto* instance : edit->getAllInputDevices())
        {
            if (dynamic_cast<te::MidiInputDevice*> (&instance->getInputDevice()) == nullptr)
                continue;

            if (te::isOnTargetTrack (*instance, *track, 0)
                && instance->isRecordingEnabled (track->itemID))
                return true;
        }

        return false;
    }

    //==============================================================================
    // MIDI clips + piano-roll note editing (Epic 5 - FR-MIDI-2)
    te::MidiClip* Session::midiClipAt (int trackIndex, int clipIndex) const
    {
        return dynamic_cast<te::MidiClip*> (clipAt (trackIndex, clipIndex));
    }

    int Session::createMidiClip (int trackIndex, double startSeconds, double lengthSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return -1;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return -1;
        }

        if (lengthSeconds <= 0.0)
        {
            lastError = "A MIDI clip must have a positive length.";
            return -1;
        }

        const auto start = juce::jmax (0.0, startSeconds);
        const auto range = te::TimeRange { te::TimePosition::fromSeconds (start),
                                           te::TimePosition::fromSeconds (start + lengthSeconds) };

        edit->getUndoManager().beginNewTransaction ("Create MIDI clip");

        auto clip = track->insertMIDIClip (range, nullptr);

        if (clip == nullptr)
        {
            lastError = "Could not create the MIDI clip.";
            return -1;
        }

        track->state.setProperty (idMidiTrack, true, nullptr);
        afterClipEdit();
        clearLastError();
        return track->getClips().indexOf (clip.get());
    }

    std::vector<Session::MidiClipInfo> Session::getMidiClips (int trackIndex) const
    {
        std::vector<MidiClipInfo> infos;
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return infos;

        const auto clips = track->getClips();

        for (int i = 0; i < clips.size(); ++i)
        {
            auto* midi = dynamic_cast<te::MidiClip*> (clips[i]);

            if (midi == nullptr)
                continue;

            MidiClipInfo info;
            info.trackIndex = trackIndex;
            info.clipIndex = i;
            info.name = midi->getName();
            info.startSeconds = midi->getPosition().time.getStart().inSeconds();
            info.lengthSeconds = midi->getPosition().time.getLength().inSeconds();
            info.isMuted = midi->isMuted();
            info.numNotes = midi->getSequence().getNumNotes();
            infos.push_back (std::move (info));
        }

        std::sort (infos.begin(), infos.end(),
                   [] (const MidiClipInfo& a, const MidiClipInfo& b)
                   {
                       if (a.startSeconds < b.startSeconds)
                           return true;

                       if (b.startSeconds < a.startSeconds)
                           return false;

                       return a.clipIndex < b.clipIndex;
                   });

        return infos;
    }

    bool Session::getMidiClipInfo (int trackIndex, int clipIndex, MidiClipInfo& info) const
    {
        auto* midi = midiClipAt (trackIndex, clipIndex);

        if (midi == nullptr)
            return false;

        info = MidiClipInfo();
        info.trackIndex = trackIndex;
        info.clipIndex = clipIndex;
        info.name = midi->getName();
        info.startSeconds = midi->getPosition().time.getStart().inSeconds();
        info.lengthSeconds = midi->getPosition().time.getLength().inSeconds();
        info.isMuted = midi->isMuted();
        info.numNotes = midi->getSequence().getNumNotes();
        return true;
    }

    std::vector<Session::MidiNoteInfo> Session::getMidiNotes (int trackIndex, int clipIndex) const
    {
        std::vector<MidiNoteInfo> notes;
        auto* midi = midiClipAt (trackIndex, clipIndex);

        if (midi == nullptr)
            return notes;

        const auto& sequence = midi->getSequence().getNotes();
        notes.reserve ((size_t) sequence.size());

        for (auto* note : sequence)
        {
            if (note == nullptr)
                continue;

            MidiNoteInfo info;
            info.noteNumber = note->getNoteNumber();
            info.velocity = note->getVelocity();
            info.startBeats = note->getStartBeat().inBeats();
            info.lengthBeats = note->getLengthBeats().inBeats();
            notes.push_back (info);
        }

        return notes;
    }

    double Session::midiClipLengthInBeats (const te::MidiClip& clip) const
    {
        if (edit == nullptr)
            return 0.0;

        // The note sequence's beat space starts at 0 relative to the clip, so the
        // usable length is the clip's timeline span converted to beats. Used to
        // clamp piano-roll edits to the clip bounds (notes past the clip end
        // would otherwise never sound).
        const auto range = edit->tempoSequence.toBeats (clip.getPosition().time);
        return juce::jmax (0.0, range.getLength().inBeats());
    }

    int Session::addMidiNote (int trackIndex, int clipIndex, int noteNumber,
                              double startBeats, double lengthBeats, int velocity)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return -1;
        auto* midi = midiClipAt (trackIndex, clipIndex);

        if (edit == nullptr || midi == nullptr)
        {
            lastError = "No such MIDI clip.";
            return -1;
        }

        // Clamp to the clip: a note (start + length) past the clip end is silent.
        const auto clipBeats = midiClipLengthInBeats (*midi);
        const auto requestedLength = juce::jmax (0.01, lengthBeats);
        auto start = juce::jmax (0.0, startBeats);
        auto length = requestedLength;

        if (clipBeats > 0.0)
        {
            start = juce::jmin (start, juce::jmax (0.0, clipBeats - 0.01));
            length = juce::jmin (requestedLength, juce::jmax (0.01, clipBeats - start));
        }

        edit->getUndoManager().beginNewTransaction ("Add MIDI note");

        auto* note = midi->getSequence().addNote (juce::jlimit (0, 127, noteNumber),
                                                  te::BeatPosition::fromBeats (start),
                                                  te::BeatDuration::fromBeats (length),
                                                  juce::jlimit (1, 127, velocity),
                                                  0, &edit->getUndoManager());

        if (note == nullptr)
        {
            lastError = "Could not add the MIDI note.";
            return -1;
        }

        afterClipEdit();
        clearLastError();
        return midi->getSequence().getNotes().indexOf (note);
    }

    bool Session::moveMidiNote (int trackIndex, int clipIndex, int noteIndex,
                                int newNoteNumber, double newStartBeats)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* midi = midiClipAt (trackIndex, clipIndex);

        if (edit == nullptr || midi == nullptr)
            return false;

        auto& notes = midi->getSequence().getNotes();

        if (! juce::isPositiveAndBelow (noteIndex, notes.size()))
        {
            lastError = "No such MIDI note.";
            return false;
        }

        edit->getUndoManager().beginNewTransaction ("Move MIDI note");
        auto* note = notes[noteIndex];
        const auto length = note->getLengthBeats();

        // Clamp the start so the moved note stays inside the clip (end <= length).
        auto startBeats = juce::jmax (0.0, newStartBeats);
        const auto clipBeats = midiClipLengthInBeats (*midi);

        if (clipBeats > 0.0)
            startBeats = juce::jmin (startBeats, juce::jmax (0.0, clipBeats - length.inBeats()));

        note->setNoteNumber (juce::jlimit (0, 127, newNoteNumber), &edit->getUndoManager());
        note->setStartAndLength (te::BeatPosition::fromBeats (startBeats), length,
                                 &edit->getUndoManager());
        afterClipEdit();
        clearLastError();
        return true;
    }

    bool Session::resizeMidiNote (int trackIndex, int clipIndex, int noteIndex, double newLengthBeats)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* midi = midiClipAt (trackIndex, clipIndex);

        if (edit == nullptr || midi == nullptr)
            return false;

        auto& notes = midi->getSequence().getNotes();

        if (! juce::isPositiveAndBelow (noteIndex, notes.size()))
        {
            lastError = "No such MIDI note.";
            return false;
        }

        edit->getUndoManager().beginNewTransaction ("Resize MIDI note");
        auto* note = notes[noteIndex];
        const auto start = note->getStartBeat();

        // Clamp the length so the note cannot extend past the clip end.
        auto length = juce::jmax (0.01, newLengthBeats);
        const auto clipBeats = midiClipLengthInBeats (*midi);

        if (clipBeats > 0.0)
            length = juce::jmin (length, juce::jmax (0.01, clipBeats - start.inBeats()));

        note->setStartAndLength (start, te::BeatDuration::fromBeats (length),
                                 &edit->getUndoManager());
        afterClipEdit();
        clearLastError();
        return true;
    }

    bool Session::removeMidiNote (int trackIndex, int clipIndex, int noteIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* midi = midiClipAt (trackIndex, clipIndex);

        if (edit == nullptr || midi == nullptr)
            return false;

        auto& notes = midi->getSequence().getNotes();

        if (! juce::isPositiveAndBelow (noteIndex, notes.size()))
        {
            lastError = "No such MIDI note.";
            return false;
        }

        edit->getUndoManager().beginNewTransaction ("Delete MIDI note");
        midi->getSequence().removeNote (*notes[noteIndex], &edit->getUndoManager());
        afterClipEdit();
        clearLastError();
        return true;
    }

    bool Session::setMidiClipLength (int trackIndex, int clipIndex, double lengthSeconds)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* midi = midiClipAt (trackIndex, clipIndex);

        if (edit == nullptr || midi == nullptr || lengthSeconds <= 0.0)
            return false;

        const auto start = midi->getPosition().time.getStart().inSeconds();
        return trimClipEnd (trackIndex, clipIndex, start + lengthSeconds);
    }

    //==============================================================================
    // Plugin preset management (FR-MIX-6)
    juce::String Session::getPluginPresetKey (int trackIndex, int pluginIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return {};

        if (auto* external = externalPluginAt (*track, pluginIndex))
            return PluginPresets::keyFor (external->desc.name,
                                          external->desc.pluginFormatName,
                                          external->desc.fileOrIdentifier);

        return {};
    }

    bool Session::savePluginPreset (int trackIndex, int pluginIndex, const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;
        auto* instance = external != nullptr ? external->getAudioPluginInstance() : nullptr;

        if (external == nullptr || instance == nullptr)
        {
            lastError = "No such plugin.";
            return false;
        }

        if (! PluginPresets::isValidPresetName (name))
        {
            lastError = "Enter a preset name (no path separators).";
            return false;
        }

        // Message-thread only: the plugin serialises its own state synchronously.
        juce::MemoryBlock state;
        instance->getStateInformation (state);

        if (! presets.savePreset (getPluginPresetKey (trackIndex, pluginIndex), name, state))
        {
            lastError = "Could not write the preset to disk.";
            return false;
        }

        clearLastError();
        return true;
    }

    juce::StringArray Session::listPluginPresets (int trackIndex, int pluginIndex) const
    {
        return presets.listPresets (getPluginPresetKey (trackIndex, pluginIndex));
    }

    bool Session::loadPluginPreset (int trackIndex, int pluginIndex, const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);
        auto* external = track != nullptr ? externalPluginAt (*track, pluginIndex) : nullptr;
        auto* instance = external != nullptr ? external->getAudioPluginInstance() : nullptr;

        if (external == nullptr || instance == nullptr)
        {
            lastError = "No such plugin.";
            return false;
        }

        juce::MemoryBlock state;

        if (! presets.loadPreset (getPluginPresetKey (trackIndex, pluginIndex), name, state))
        {
            lastError = "Could not read the preset.";
            return false;
        }

        instance->setStateInformation (state.getData(), (int) state.getSize());

        // Push the applied state back into the Edit's ValueTree (and its bus
        // layout) so save/open and the offline render see the loaded preset.
        external->flushPluginStateToValueTree();

        if (edit != nullptr)
            edit->restartPlayback();

        save();
        notifyChanged();
        clearLastError();
        return true;
    }

    void Session::setPresetDirectory (const juce::File& rootDirectory)
    {
        presets.setRootDirectory (rootDirectory);
    }

    juce::File Session::getPresetDirectory() const
    {
        return presets.getRootDirectory();
    }

    //==============================================================================
    // Routing: output assignment + submix folders + aux sends (FR-MIX-2, Epic 3)
    namespace
    {
        struct CueReturn
        {
            te::AudioTrack* track = nullptr;
            int bus = -1;
            juce::String name;
        };

        /** All cue return/bus tracks, in engine order (positional cue index). */
        std::vector<CueReturn> collectCueReturns (te::Edit& edit)
        {
            std::vector<CueReturn> returns;

            for (auto* track : te::getAudioTracks (edit))
                if ((bool) track->state.getProperty (idCueReturn, false))
                    returns.push_back ({ track,
                                         (int) track->state.getProperty (idCueBus, -1),
                                         track->state.getProperty (idCueName, track->getName()).toString() });

            return returns;
        }

        te::AuxSendPlugin* findAuxSend (te::AudioTrack& track, int bus)
        {
            for (auto* plugin : track.pluginList)
                if (auto* send = dynamic_cast<te::AuxSendPlugin*> (plugin))
                    if (send->getBusNumber() == bus)
                        return send;

            return nullptr;
        }

        /** The hardware output pair a cue return is currently routed to (stable
            device ID), or an empty string when it uses the default/main output. */
        juce::String cueReturnOutputDeviceID (te::AudioTrack& track)
        {
            if (auto* device = track.getOutput().getOutputDevice (false))
                return device->getDeviceID();

            return {};
        }

        /** Default cue output pair: device 0 is the control-room/main out, so a
            cue takes the first output pair not already claimed by another cue
            return. Returns an empty string when no free pair exists (the cue then
            falls back to the main output - "not physically separable" per
            EPIC2_GAPS).

            Choosing the first *free* pair (rather than `returns.size() + 1`)
            means that after a cue is removed a newly added cue reuses the freed
            pair instead of colliding with another cue's output. */
        juce::String defaultCueOutputDeviceID (AudioEngine& audio,
                                               const std::vector<CueReturn>& returns)
        {
            const auto devices = audio.deviceManager().getWaveOutputDevices();
            const auto numDevices = devices.size();

            // Only the main out exists: no separable cue pair is available.
            if (numDevices <= 1)
                return {};

            // Device 0 is the control room / main out - never hand it to a cue.
            juce::StringArray claimed;
            claimed.add (devices[0]->getDeviceID());

            for (auto& cue : returns)
                if (cue.track != nullptr)
                    claimed.addIfNotAlreadyThere (cueReturnOutputDeviceID (*cue.track));

            for (size_t i = 1; i < numDevices; ++i)
                if (! claimed.contains (devices[i]->getDeviceID()))
                    return devices[i]->getDeviceID();

            return {};
        }
    }

    juce::StringArray Session::getAvailableOutputDeviceIDs() const
    {
        juce::StringArray ids;

        for (auto* device : audio.deviceManager().getWaveOutputDevices())
            ids.add (device->getDeviceID());

        return ids;
    }

    juce::StringArray Session::getAvailableOutputDeviceNames() const
    {
        juce::StringArray names;

        for (auto* device : audio.deviceManager().getWaveOutputDevices())
            names.add (device->getName() + " (" + juce::String (device->getChannels().getNumChannels())
                       + "ch)");

        return names;
    }

    bool Session::setTrackOutputToDevice (int trackIndex, const juce::String& deviceID)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        if (deviceID.isEmpty())
            return setTrackOutputToDefault (trackIndex);

        if (! getAvailableOutputDeviceIDs().contains (deviceID))
        {
            lastError = "No such output device.";
            return false;
        }

        track->getOutput().setOutputToDeviceID (deviceID);
        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::setTrackOutputToDefault (int trackIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        track->getOutput().setOutputToDefaultDevice (false);
        commitStructural();
        clearLastError();
        return true;
    }

    juce::String Session::getTrackOutputDevice (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return {};

        // `getOutputDeviceID()` returns the resolved device's *name*; return its
        // stable ID instead so callers can match it against getAvailableOutputDeviceIDs().
        if (auto* device = track->getOutput().getOutputDevice (false))
            return device->getDeviceID();

        return track->getOutput().getOutputDeviceID();
    }

    bool Session::trackHasDedicatedOutput (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return false;

        auto& output = track->getOutput();
        return ! output.usesDefaultAudioOut() && ! output.usesDefaultMIDIOut()
            && ! output.outputsToNone();
    }

    //==============================================================================
    namespace
    {
        juce::Array<te::FolderTrack*> submixFolders (te::Edit& edit)
        {
            juce::Array<te::FolderTrack*> folders;

            for (auto* folder : te::getTracksOfType<te::FolderTrack> (edit, true))
                if (folder != nullptr && folder->isSubmixFolder())
                    folders.add (folder);

            return folders;
        }
    }

    int Session::createSubmixFolder (const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return -1;
        if (edit == nullptr)
        {
            lastError = "Open a session before adding a submix.";
            return -1;
        }

        auto folder = edit->insertNewFolderTrack (te::TrackInsertPoint::getEndOfTracks (*edit), nullptr, true);

        if (folder == nullptr)
        {
            lastError = "Could not create the submix folder.";
            return -1;
        }

        folder->setName (name.isNotEmpty() ? name
                                           : ("Bus " + juce::String (getNumSubmixFolders() + 1)));

        commitStructural();
        clearLastError();
        return getNumSubmixFolders() - 1;
    }

    int Session::getNumSubmixFolders() const
    {
        return edit != nullptr ? submixFolders (*edit).size() : 0;
    }

    juce::String Session::getSubmixFolderName (int folderIndex) const
    {
        if (edit == nullptr)
            return {};

        auto folders = submixFolders (*edit);

        if (! juce::isPositiveAndBelow (folderIndex, folders.size()))
            return {};

        return folders[folderIndex]->getName();
    }

    bool Session::addTrackToSubmix (int trackIndex, int folderIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        auto folders = submixFolders (*edit);

        if (! juce::isPositiveAndBelow (folderIndex, folders.size()))
        {
            lastError = "No such submix folder.";
            return false;
        }

        te::Track::Ptr trackPtr (track);
        edit->moveTrack (trackPtr, te::TrackInsertPoint (folders[folderIndex]->itemID, {}));
        // m1: moving a track changes the track order; re-bind the meter clients
        // immediately so readTrackMeter never reads another track's meter.
        refreshMetersIfNeeded();

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::removeTrackFromSubmix (int trackIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr || track->getParentFolderTrack() == nullptr)
        {
            lastError = "The track is not in a submix.";
            return false;
        }

        te::Track::Ptr trackPtr (track);
        edit->moveTrack (trackPtr, te::TrackInsertPoint::getEndOfTracks (*edit));
        // m1: track order changed — re-bind the meter clients now.
        refreshMetersIfNeeded();

        commitStructural();
        clearLastError();
        return true;
    }

    int Session::getTrackSubmixFolder (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return -1;

        auto* parent = track->getParentFolderTrack();

        if (parent == nullptr)
            return -1;

        return submixFolders (*edit).indexOf (parent);
    }

    //==============================================================================
    // Software cue mixes (FR-MON-3 / FR-MON-4)
    int Session::getNumCueMixes() const
    {
        return edit != nullptr ? (int) collectCueReturns (*edit).size() : 0;
    }

    int Session::createCueMix (const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return -1;
        if (edit == nullptr)
        {
            lastError = "Open a session before adding a cue.";
            return -1;
        }

        if (listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ true);

        beginUndoTransaction ("Create bus");
        const auto returns = collectCueReturns (*edit);

        int nextBus = 0;

        for (auto& cue : returns)
            nextBus = juce::jmax (nextBus, cue.bus + 1);

        auto track = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit), nullptr, true);

        if (track == nullptr)
        {
            lastError = "Could not create the cue return track.";
            edit->getUndoManager().beginNewTransaction();
            return -1;
        }

        const auto cueName = name.isNotEmpty() ? name
                                               : ("Cue " + juce::String ((int) returns.size() + 1));
        track->setName (cueName);
        track->state.setProperty (idCueReturn, true, nullptr);
        track->state.setProperty (idCueBus, nextBus, nullptr);
        track->state.setProperty (idCueName, cueName, nullptr);

        // The cue's aux-return bus: sums every AuxSend whose bus number matches.
        auto plugin = edit->getPluginCache().createNewPlugin (te::AuxReturnPlugin::xmlTypeName, {});

        if (auto* ret = dynamic_cast<te::AuxReturnPlugin*> (plugin.get()))
            ret->busNumber = nextBus;

        if (plugin != nullptr)
            track->pluginList.insertPlugin (plugin, -1, nullptr);

        // Route to the first free hardware output pair when present.
        if (auto deviceID = defaultCueOutputDeviceID (audio, returns); deviceID.isNotEmpty())
            track->getOutput().setOutputToDeviceID (deviceID);

        commitStructural();
        clearLastError();
        return (int) returns.size();
    }

    bool Session::removeCueMix (int cueIndex)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (edit == nullptr)
            return false;

        auto returns = collectCueReturns (*edit);

        if (! juce::isPositiveAndBelow (cueIndex, (int) returns.size()))
        {
            lastError = "No such cue mix.";
            return false;
        }

        if (listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ true);

        // C3: the cue-return track is an ordinary audio track whose pluginList can
        // host an embedded FX editor — drop it before the track (and plugins) go.
        releaseEmbeddedEditor();
        beginUndoTransaction ("Remove bus");
        detachMeters();
        edit->deleteTrack (returns[(size_t) cueIndex].track);
        refreshMetersIfNeeded();
        commitStructural();
        clearLastError();
        return true;
    }

    Session::CueMixInfo Session::getCueMix (int cueIndex) const
    {
        CueMixInfo info;

        if (edit == nullptr)
            return info;

        auto returns = collectCueReturns (*edit);

        if (! juce::isPositiveAndBelow (cueIndex, (int) returns.size()))
            return info;

        auto& cue = returns[(size_t) cueIndex];
        info.index = cueIndex;
        info.name = cue.name;
        info.busNumber = cue.bus;
        info.returnTrackIndex = te::getAudioTracks (*edit).indexOf (cue.track);
        info.outputDeviceID = getTrackOutputDevice (info.returnTrackIndex);
        info.hasDedicatedOutput = ! cue.track->getOutput().usesDefaultAudioOut()
                               && ! cue.track->getOutput().outputsToNone();
        return info;
    }

    bool Session::setCueMixName (int cueIndex, const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (edit == nullptr)
            return false;

        auto returns = collectCueReturns (*edit);

        if (! juce::isPositiveAndBelow (cueIndex, (int) returns.size()) || name.isEmpty())
            return false;

        returns[(size_t) cueIndex].track->setName (name);
        returns[(size_t) cueIndex].track->state.setProperty (idCueName, name, nullptr);
        save();
        notifyChanged();
        return true;
    }

    bool Session::setCueMixOutputDevice (int cueIndex, const juce::String& deviceID)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (edit == nullptr)
            return false;

        auto returns = collectCueReturns (*edit);

        if (! juce::isPositiveAndBelow (cueIndex, (int) returns.size()))
        {
            lastError = "No such cue mix.";
            return false;
        }

        auto* track = returns[(size_t) cueIndex].track;

        if (deviceID.isEmpty())
            track->getOutput().setOutputToDefaultDevice (false);
        else if (! getAvailableOutputDeviceIDs().contains (deviceID))
        {
            lastError = "No such output device.";
            return false;
        }
        else
            track->getOutput().setOutputToDeviceID (deviceID);

        commitStructural();
        clearLastError();
        return true;
    }

    bool Session::isCueReturnTrack (int trackIndex) const
    {
        auto* track = getTrack (trackIndex);

        return track != nullptr && (bool) track->state.getProperty (idCueReturn, false);
    }

    float Session::getCueSendLevelDb (int trackIndex, int cueIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return -100.0f;

        const auto returns = collectCueReturns (*edit);

        if (! juce::isPositiveAndBelow (cueIndex, (int) returns.size()))
            return -100.0f;

        if (auto* send = findAuxSend (*track, returns[(size_t) cueIndex].bus))
            return juce::jlimit (-100.0f, 12.0f, send->getGainDb());

        return -100.0f;
    }

    bool Session::isCueSendEnabled (int trackIndex, int cueIndex) const
    {
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
            return false;

        const auto returns = collectCueReturns (*edit);

        if (! juce::isPositiveAndBelow (cueIndex, (int) returns.size()))
            return false;

        if (auto* send = findAuxSend (*track, returns[(size_t) cueIndex].bus))
            return send->isEnabled();

        return false;
    }

    bool Session::setCueSendEnabled (int trackIndex, int cueIndex, bool shouldEnable,
                                     bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        // The cue return must exist before a send can target its bus.
        if (auto info = getCueMix (cueIndex); info.busNumber < 0)
        {
            lastError = "No such cue mix.";
            return false;
        }

        if (persist && ! cueSendGestureActive)
            beginUndoTransaction ("Set cue send");

        auto* send = findAuxSend (*track, getCueMix (cueIndex).busNumber);

        if (send == nullptr && shouldEnable)
        {
            // Create the send at the end of the plugin chain so it is post-fader
            // (the spec's default), and start it at unity.
            auto plugin = edit->getPluginCache().createNewPlugin (te::AuxSendPlugin::xmlTypeName, {});

            if (auto* newSend = dynamic_cast<te::AuxSendPlugin*> (plugin.get()))
            {
                newSend->busNumber = getCueMix (cueIndex).busNumber;
                newSend->setGainDb (0.0f);
                track->pluginList.insertPlugin (plugin, -1, nullptr);
                send = newSend;
            }
        }

        if (send != nullptr)
            send->setEnabled (shouldEnable);

        if (persist)
        {
            commitStructural();
            edit->getUndoManager().beginNewTransaction();
        }
        else
        {
            if (cueSendGestureActive)
                cueSendGestureDirty = true;

            notifyChanged();
        }

        clearLastError();
        return true;
    }

    bool Session::setCueSendLevelDb (int trackIndex, int cueIndex, float db,
                                     bool persist, bool enableIfDisabled)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        auto* track = getTrack (trackIndex);

        if (edit == nullptr || track == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        const auto info = getCueMix (cueIndex);

        if (info.busNumber < 0)
        {
            lastError = "No such cue mix.";
            return false;
        }

        if (persist && ! cueSendGestureActive)
            beginUndoTransaction ("Set cue send level");

        auto* send = findAuxSend (*track, info.busNumber);

        if (send == nullptr)
        {
            auto plugin = edit->getPluginCache().createNewPlugin (te::AuxSendPlugin::xmlTypeName, {});

            if (auto* newSend = dynamic_cast<te::AuxSendPlugin*> (plugin.get()))
            {
                newSend->busNumber = info.busNumber;
                track->pluginList.insertPlugin (plugin, -1, nullptr);
                newSend->setEnabled (enableIfDisabled);
                send = newSend;
            }
        }

        if (send == nullptr)
        {
            lastError = "Could not create the cue send.";
            return false;
        }

        const float clamped = juce::jlimit (-100.0f, 12.0f, db);
        const float oldDb = send->getGainDb();

        if (enableIfDisabled && ! send->isEnabled())
            send->setEnabled (true);

        if ((persist || cueSendGestureActive) && std::abs (oldDb - clamped) > 0.0005f)
        {
            edit->getUndoManager().perform (new CueSendLevelUndoAction (
                *this, track->itemID, info.busNumber, oldDb, clamped));
        }
        else if (! cueSendGestureActive)
        {
            send->setGainDb (clamped);
        }

        if (persist)
        {
            commitStructural();
            edit->getUndoManager().beginNewTransaction();
        }
        else
        {
            if (cueSendGestureActive)
                cueSendGestureDirty = true;

            notifyChanged();
        }

        clearLastError();
        return true;
    }

    void Session::beginCueSendGesture()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit == nullptr || cueSendGestureActive)
            return;

        cueSendGestureActive = false;
        cueSendGestureDirty = false;
        beginUndoTransaction ("Set cue send");
        cueSendGestureActive = true;
    }

    void Session::endCueSendGesture()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (! cueSendGestureActive)
            return;

        cueSendGestureActive = false;

        if (edit == nullptr)
            return;

        edit->getUndoManager().beginNewTransaction();

        if (cueSendGestureDirty)
        {
            cueSendGestureDirty = false;
            save();
            notifyChanged();
        }

        cueSendGestureDirty = false;
    }

    void Session::applyCueSendLevelDirect (const te::EditItemID& trackId, int busNumber,
                                           float db)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit == nullptr)
            return;

        for (auto* track : te::getAudioTracks (*edit))
        {
            if (track == nullptr || track->itemID != trackId)
                continue;

            if (auto* send = findAuxSend (*track, busNumber))
                send->setGainDb (juce::jlimit (-100.0f, 12.0f, db));

            return;
        }
    }

    //==============================================================================
    // A3 "listen to bus": transient cue-monitoring of one return track.
    //
    // The return is routed to the DEFAULT (main) output and every other track's
    // direct output is set to NONE ("bus track mode": the track's plugin chain
    // still runs, so its aux sends keep feeding the return, but its direct signal
    // is not summed into the main output). Mix mute flags and the project's undo
    // history are never touched, and every original output device is restored by
    // clearCueMixListening()/save()/close().
    namespace
    {
        juce::ValueTree trackOutputDeviceNode (te::AudioTrack& track)
        {
            auto outputState = track.getOutput().state;

            if (! outputState.isValid())
                return {};

            return outputState.getChildWithName (te::IDs::DEVICE);
        }
    }

    bool Session::writeTrackOutputNameTransient (te::AudioTrack& trackRef, const juce::String& name)
    {
        auto* track = &trackRef;

        if (track == nullptr)
            return false;

        auto node = trackOutputDeviceNode (*track);

        if (! node.isValid())
        {
            // TrackOutput::initialise() creates it; be defensive for a fresh track.
            auto outputState = track->getOutput().state;

            if (! outputState.isValid())
                return false;

            node = outputState.getOrCreateChildWithName (te::IDs::DEVICE, nullptr);
        }

        if (! node.isValid())
            return false;

        node.setProperty (te::IDs::name, name, nullptr);
        return true;
    }

    bool Session::setCueMixListening (int cueIndex, bool shouldListen)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (edit == nullptr)
        {
            lastError = "Open a session before listening to a bus.";
            return false;
        }

        if (! shouldListen)
        {
            if (listeningCueMixIndex == cueIndex)
                clearCueMixListening();

            return true;
        }

        auto returns = collectCueReturns (*edit);

        if (! juce::isPositiveAndBelow (cueIndex, (int) returns.size()))
        {
            lastError = "No such cue mix.";
            return false;
        }

        if (listeningCueMixIndex == cueIndex)
            return true;

        if (listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ false);

        const int targetReturnTrack = te::getAudioTracks (*edit).indexOf (returns[(size_t) cueIndex].track);
        const auto defaultDevice = te::DeviceManager::getDefaultAudioOutDeviceName (false);

        cueListenSavedOutputs.clear();
        const int numTracks = getNumAudioTracks();

        for (int i = 0; i < numTracks; ++i)
        {
            auto* track = getTrack (i);

            if (track == nullptr)
                continue;

            auto node = trackOutputDeviceNode (*track);
            const auto original = node.isValid() ? node.getProperty (te::IDs::name).toString()
                                                 : juce::String();

            cueListenSavedOutputs.push_back ({ track->itemID, original });
            const auto desired = (i == targetReturnTrack) ? defaultDevice : juce::String ("(none)");
            writeTrackOutputNameTransient (*track, desired);
        }

        listeningCueMixIndex = cueIndex;
        edit->restartPlayback();
        clearLastError();
        notifyChanged();
        return true;
    }

    bool Session::isCueMixListening (int cueIndex) const
    {
        return listeningCueMixIndex >= 0 && listeningCueMixIndex == cueIndex;
    }

    void Session::clearCueMixListening()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        clearCueMixListeningInternal (/*notify*/ true, /*restartPlayback*/ true);
    }

    void Session::clearCueMixListeningInternal (bool notify, bool restartPlayback)
    {
        const bool wasActive = listeningCueMixIndex >= 0;

        if (edit != nullptr)
        {
            for (auto& saved : cueListenSavedOutputs)
            {
                for (auto* track : te::getAudioTracks (*edit))
                    if (track != nullptr && track->itemID == saved.trackId)
                    {
                        writeTrackOutputNameTransient (*track, saved.deviceName);
                        break;
                    }
            }

            if (wasActive && restartPlayback)
                edit->restartPlayback();
        }

        cueListenSavedOutputs.clear();
        listeningCueMixIndex = -1;

        if (wasActive && notify)
            notifyChanged();
    }

    void Session::resetCueListenStateForEditReplacement()
    {
        if (edit != nullptr && listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ false);

        cueListenSavedOutputs.clear();
        listeningCueMixIndex = -1;
    }

    //==============================================================================
    // Count-in / metronome (FR-REC-10)
    void Session::setMetronomeEnabled (bool shouldEnable)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit == nullptr)
            return;

        edit->clickTrackEnabled = shouldEnable;
        notifyChanged();
    }

    bool Session::isMetronomeEnabled() const
    {
        return edit != nullptr && edit->clickTrackEnabled.get();
    }

    void Session::setMetronomeRecordingOnly (bool recordingOnly)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit != nullptr)
        {
            edit->clickTrackRecordingOnly = recordingOnly;
            notifyChanged();
        }
    }

    bool Session::isMetronomeRecordingOnly() const
    {
        return edit != nullptr && edit->clickTrackRecordingOnly.get();
    }

    void Session::setCountInMode (te::Edit::CountIn mode)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        // Clamp to the known enum range (0..4) so a persisted/garbage value can
        // never index a bad switch arm in `getNumCountInBeats()`.
        const auto clamped = static_cast<te::Edit::CountIn> (
            juce::jlimit (0, (int) te::Edit::CountIn::oneBeat, (int) mode));

        countInMode = clamped;

        if (edit != nullptr)
        {
            // Apply immediately (so `getCountInBeats()`/the transport see it) and
            // persist on the Edit state so it survives save/open.
            edit->setCountInMode (clamped);
            edit->state.setProperty (idCountInMode, (int) clamped, nullptr);
        }

        notifyChanged();
    }

    tracktion::Edit::CountIn Session::getCountInMode() const
    {
        return edit != nullptr ? countInMode : te::Edit::CountIn::none;
    }

    int Session::getCountInBeats() const
    {
        return edit != nullptr ? edit->getNumCountInBeats() : 0;
    }

    void Session::setMetronomeVolume (float gain)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit != nullptr)
        {
            edit->setClickTrackVolume (juce::jlimit (0.2f, 1.0f, gain));
            notifyChanged();
        }
    }

    float Session::getMetronomeVolume() const
    {
        return edit != nullptr ? edit->getClickTrackVolume() : 0.5f;
    }

    void Session::beginUndoTransaction (const juce::String& transactionName)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        if (edit == nullptr || undoTransactionOverrideDepth > 0)
            return;

        edit->getUndoManager().beginNewTransaction (transactionName);
    }

    //==============================================================================
    void Session::notifyChanged()
    {
        if (writeSuppressionDepth > 0)
        {
            suppressedChangePending = true;
            return;
        }

        sendChangeMessage();
    }

    void Session::commitStructural()
    {
        if (writeSuppressionDepth > 0)
        {
            suppressedChangePending = true;
            suppressedRestartPending = true;
            return;
        }

        if (edit != nullptr)
            edit->restartPlayback();

        save();
        sendChangeMessage();
    }

    void Session::beginWriteSuppression()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        ++writeSuppressionDepth;
    }

    void Session::endWriteSuppression()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (writeSuppressionDepth <= 0)
            return;

        if (--writeSuppressionDepth > 0)
            return;

        const bool changed = suppressedChangePending;
        const bool restart = suppressedRestartPending;
        suppressedChangePending = false;
        suppressedRestartPending = false;

        if (restart && edit != nullptr)
            edit->restartPlayback();

        if (changed)
            sendChangeMessage();
    }

    bool Session::save()
    {
        if (rejectAbMeasurementMutation ("save the session"))
            return false;

        // A transient monitoring bypass must never leak into the project: lift it
        // (restoring the real `enabled` values) before the Edit is serialised.
        if (monitoringBypassActive)
            clearMonitoringBypass();

        // A transient bus-listen mode is monitoring-only too: restore the real
        // output routing before the Edit is serialised.
        if (listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ false);

        return saveInternal (/*warnOfFailure*/ true);
    }

    bool Session::saveInternalQuietLiftingTransients()
    {
        // A transient monitoring bypass must never leak into the project: lift it
        // (restoring the real `enabled` values) before the Edit is serialised.
        if (monitoringBypassActive)
            clearMonitoringBypass();

        // A transient bus-listen mode is monitoring-only too: restore the real
        // output routing before the Edit is serialised.
        if (listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ false);

        const auto stampBefore = editFile != juce::File()
                                     ? editFile.getLastModificationTime()
                                     : juce::Time();
        const bool saved = saveInternal (/*warnOfFailure*/ false);

        if (! saved || edit == nullptr)
            return false;

        if (editFile == juce::File())
            return true;

        // A failed temp-file rename leaves the OLD file in place, so saveInternal
        // still reports true. Verify the write the same way saveVerified() does:
        // timestamp moved, or the folder accepted a real probe and the Edit is
        // clean (the dirty flag comes from async undo messages, so flush them).
        const bool fileStillThere = editFile.existsAsFile();

        if (fileStillThere && editFile.getLastModificationTime() != stampBefore)
            return true;

        const auto probe = editFile.getSiblingFile (".rrs-mastering-save-probe-"
                                                    + juce::Uuid().toString());
        const bool probeWrote = probe.replaceWithText ("probe");
        probe.deleteFile();

        edit->getUndoManager().dispatchPendingMessages();

        if (fileStillThere && probeWrote && ! edit->hasChangedSinceSaved())
            return true;

        lastError = probeWrote ? "the write did not land (the temp file was not renamed)"
                               : "the session folder did not accept a write";
        return false;
    }

    bool Session::saveInternal (bool warnOfFailure)
    {
        if (abMeasurement != nullptr)
        {
            lastError = "Cannot save the session while an A/B measurement is running.";
            return false;
        }

        if (edit == nullptr || editFile == juce::File())
            return false;

        if (writeSuppressionDepth > 0)
            return true;   // transient structural apply: the caller saves once after

        ++saveInvocationCount;

        te::EditFileOperations ops (*edit);

        // A transient record-pass clip mute must never reach the file: lift it
        // for the write and reinstate it after (see withRecordPassMutesLifted).
        // `warnOfFailure` is false for the deferred routing flush: that path reports the
        // failure itself, and Tracktion's modal alert would be a second dialog (and, in
        // headless runs, an alert window with no desktop to live on).
        withRecordPassMutesLifted ([&] { ops.save (warnOfFailure, true, false); });

        if (! editFile.existsAsFile())
        {
            lastError = "Failed to save the session:\n" + editFile.getFullPathName();
            return false;
        }

        clearLastError();

        // m2: the routing state lives IN the Edit, so any successful full save satisfies
        // a deferred routing write — no second `.tracktionedit` rewrite on a natural stop
        // (`captureModelTakes()` saves, then the timer's `applyPendingRoutingSave` is a
        // no-op instead of writing the same file again).
        routingSavePending = false;
        return true;
    }

    bool Session::saveAs (const juce::File& file)
    {
        if (edit == nullptr)
            return false;
        if (rejectAbMeasurementMutation ("save the session"))
            return false;


        if (monitoringBypassActive)
            clearMonitoringBypass();

        if (listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ false);

        if (! file.getParentDirectory().createDirectory())
        {
            lastError = "Could not create the destination directory:\n" + file.getParentDirectory().getFullPathName();
            return false;
        }

        te::EditFileOperations ops (*edit);
        withRecordPassMutesLifted ([&] { ops.saveAs (file, true, nullptr); });

        if (! file.existsAsFile())
        {
            lastError = "Failed to save the session as:\n" + file.getFullPathName();
            return false;
        }

        // NEW-5: a Save-As writes the whole Edit, so it satisfies a deferred routing save
        // exactly like `save()` does (no extra rewrite afterwards).
        routingSavePending = false;

        // Retarget subsequent saves, temp versions (autosave/recovery) and
        // relative-path resolution at the new file. Without this, Tracktion keeps
        // writing back to the original path and recovery scans the wrong place.
        edit->editFileRetriever = [file] { return file; };
        applyRelativePathResolver (file);

        editFile = file;
        audio.behaviour().setRecordingsDirectory (paths::recordingsDirectoryFor (file));
        installStudioTakeNamer();
        loadMonitoringStateFromEdit();
        loadMonitorLimiterState();

        // M6: migrate a legacy engine mute into the EXPLICIT-mute flag. Older
        // sessions have Tracktion's mute with no `rrsExplicitMute`; without this,
        // `isTrackMuted` reads false and the next solo-bypass pass erases it.
        migrateLegacyMutes();
        ensureTrackGainStagePlugins();
        loadRoutingFromEdit();

        std::cerr << "[device] startup input channels: " << audio.getNumActiveInputChannels()
                  << std::endl;
        ensureInputChannelsOpen();
        splitRequestAttempts = 0; // fresh session: reset the split-retry budget
        notifyChanged();
        clearLastError();
        return true;
    }

    //==============================================================================
    void Session::close()
    {
        if (listeningCueMixIndex >= 0)
            clearCueMixListeningInternal (/*notify*/ false, /*restartPlayback*/ false);

        if (monitoringBypassActive)
            clearMonitoringBypass();

        monitoringBypassIds.clear();
        listeningCueMixIndex = -1;
        cueListenSavedOutputs.clear();
        cueSendGestureActive = false;
        cueSendGestureDirty = false;

        // Hardware monitoring is a *device-level* setting (WaveInputDevice), not
        // part of the Edit, so it would survive the teardown below and leave the
        // microphone live-monitored in the "No session" state (feedback risk).
        // Force it off explicitly, before the early-out, so the Monitor button
        // also ends up OFF in the UI. This is a device teardown, not a user
        // preference change, so the remembered preference is left intact.
        forceDeviceMonitorOff();

        // The selection is transient UI state tied to the Edit: clear it before
        // the early-out so a later open/new never sees stale region bounds.
        clearSelection();

        // An unfinished ruler drag dies with the session (it holds a marker ID).
        cancelMarkerDrag();

        abortAutomationPassForEditReplacement();
        offsetGesture = {};
        builtinGestureActive = false;
        builtinGestureDirty = false;
        clipBuiltinGestureActive = false;
        clipBuiltinGestureDirty = false;

        // C3: destroy the in-window FX editor before the Edit it belongs to goes.
        releaseEmbeddedEditor();

        if (edit == nullptr)
            return;

        // F1: the marker set of the closed session is gone, so a cache keyed by
        // `(sessionSerial, markerRevision)` must not keep drawing it. The serial stays
        // (a close is not a new session) and the revision is monotonic, so bumping it
        // here is the ONE signal every marker consumer already listens to:
        // `MainComponent::refreshMarkerCache` rebuilds (and pushes an empty set to the
        // ruler) on the next paint, and the paint path only reads `markerSpans`. No
        // second "clear" flag is needed — and `getMarkers()` is empty from here on.
        ++markerRevision;
        lastMarkerAuditSignature.clear();

        stopTimer();
        detachMeters();

        // Restore any clips muted for an in-progress record pass before the Edit
        // is torn down, so the saved/closed state never carries a stale mute.
        endRecordPassMutes();
        endMonitorGate();
        modelTakeActive = false;
        if (guiDebugEnabled())
        {
            juce::String armed;

            for (auto& binding : inputTrackModel.getTracks())
                if (binding.armed)
                    armed << (armed.isEmpty() ? "" : ",") << binding.index << "@" << binding.inputHardware;

            dbg ("record: armedModel=[" + armed + "] concert="
                 + juce::String (concertRecorder != nullptr ? 1 : 0));
        }

        pendingTakeFiles.clear();

        // Halt playback/recording before the Edit is torn down.
        const bool wasRecordingPunch = isPunchInOutEnabled() && isRecording();
        edit->getTransport().stop (false, false);

        // Epic 8 phase 5c (M3): an aborted/partial punch prep must never leave the
        // window muted in the saved state. If the transport was still rolling when
        // close was pressed, the engine just inserted the take clip, so the prep
        // mutes stay (the take replaces them); otherwise restore them (R1 partial
        // take handling included) and save once.
        finishPunchPrep (wasRecordingPunch);

        // A concert recording session is finalized (never left "recording") while
        // its Edit and take files still exist.
        endConcertRecording();

        // m1: a routing save deferred during a take belongs to THIS Edit. `close()` is a
        // deliberate action, so the edit must hit the disk before the Edit is destroyed —
        // otherwise `hasUnsavedChanges()` is already false and the change would vanish
        // without the unsaved-changes prompt ever asking. A failure lands in
        // `pendingSaveError` (D1/D3), which the UI shows once.
        flushPendingRoutingSave();
        clearStudioWarnings();   // the warnings belong to the session that just ended

        // Drop any autosave temp version *before* the Edit goes away: a
        // deliberately-closed project must leave no stale recovery artifact
        // behind (otherwise the next launch would prompt for a resolved session).
        // Scoped so EditFileOperations is destroyed before the Edit it references
        // (its destructor touches the Edit's engine/project manager).
        {
            te::EditFileOperations ops (*edit);
            ops.deleteTempVersion();
        }

        resetAbSessionStateForEditReplacement();
        masterLimiterPlugin = nullptr;
        masterLoudnessPlugin = nullptr;
        masterAbPlugin = nullptr;
        edit.reset();
        editFile = juce::File();
        inputsConfigured = false;
        masterGainDb = 0.0f;
        masterMuted = false;

        // Session-scoped monitoring state must not leak into the closed session
        // (the next open restores it from its own edit state).
        monitoringEnabled = false;
        monitoringMode = MonitoringMode::studio;
        monitorGateEnabled = true;
        monitorGateActive = false;
        monitorApplyPending = false;
        routingSavePending = false;

        // P0: a closed session must SILENCE the monitor bus. The Session object
        // lives on ("No session"), and its InputTap keeps summing input into the
        // output unless we clear the sends + the on flag here. Dropping the routing
        // is what makes the tap write ZEROS (never the last monitored block) into
        // every device output channel from now on.
        routingModel = {};
        routingPresets.clear();
        lastRoutingPresetName.clear();
        lastRoutingChangedAt.clear();
        refreshMonitorMix();

        inputLevels.reset();
        deviceInputLevels.reset();
        detachDeviceMeters();

        // Drop the applied input layout (review #4/#5): getAppliedInputDeviceIndex
        // must not return a stale index for a closed session, and a new session
        // must not start with an exhausted split-retry budget.
        appliedTrackDevice.clear();
        appliedSpanDevice.clear();
        appliedSpanRepTrack.clear();
        inputTrackProblems.clear();
        appliedWaveDeviceCount = -1;
        appliedInputChannelCount = -1;
        splitRequestAttempts = 0;

        // The session is gone: clear the sentinel so a crash while empty does not
        // masquerade as an interrupted session.
        clearInterruptionMarker();

        // The flush reports through `pendingSaveError`; `lastError` is transient session
        // state and is cleared as before.
        clearLastError();

        notifyChanged();
    }

    bool Session::hasUnsavedChanges() const
    {
        return edit != nullptr && edit->hasChangedSinceSaved();
    }

    //==============================================================================
    void Session::setAutosaveIntervalSeconds (int seconds)
    {
        autosaveIntervalSeconds = juce::jmax (0, seconds);
    }

    //==============================================================================
    Session::RecoveryInfo Session::detectRecovery (const juce::File& file)
    {
        RecoveryInfo info;
        info.editFile = file;
        info.tempEditFile = paths::tempEditFileFor (file);
        info.hasTempEdit = info.tempEditFile.existsAsFile();
        info.uncleanShutdown = paths::lockFile().existsAsFile();

        if (info.uncleanShutdown)
        {
            const auto recordingsDir = paths::recordingsDirectoryFor (file);

            if (recordingsDir.isDirectory())
                info.candidateRecordings = recordingsDir.findChildFiles (juce::File::findFiles, false, "*.wav");
        }

        return info;
    }

    bool Session::applyTempEditRecovery (const RecoveryInfo& info)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (! info.hasTempEdit || ! info.tempEditFile.existsAsFile())
            return false;

        juce::File target = info.editFile != juce::File() ? info.editFile : paths::defaultEditFile();
        target.getParentDirectory().createDirectory();

        if (target.existsAsFile())
        {
            const auto backup = target.getSiblingFile (target.getFileNameWithoutExtension()
                                                       + ".recovered-backup.tracktionedit");
            backup.deleteFile();
            target.copyFileTo (backup);
        }

        target.deleteFile();

        if (! info.tempEditFile.copyFileTo (target))
            return false;

        info.tempEditFile.deleteFile();
        return true;
    }

    juce::Array<juce::File> Session::findReferencedRecordings() const
    {
        juce::Array<juce::File> files;

        if (edit == nullptr)
            return files;

        for (auto* track : te::getAudioTracks (*edit))
        {
            for (auto* clip : track->getClips())
            {
                if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clip))
                    files.addIfNotAlreadyThere (wave->getOriginalFile());
            }
        }

        return files;
    }

    juce::String Session::RecordingRecoveryReport::summary() const
    {
        juce::StringArray parts;

        if (imported > 0)
            parts.add ("recovered " + juce::String (imported) + " take(s)");
        if (repaired > 0)
            parts.add ("rebuilt " + juce::String (repaired) + " WAV header(s)");
        if (! skippedFiles.isEmpty())
            parts.add ("skipped " + juce::String (skippedFiles.size()) + " file(s)");

        return parts.isEmpty() ? juce::String ("nothing to recover") : parts.joinIntoString (", ");
    }

    tracktion::AudioTrack* Session::trackForRecoveredTake (const juce::String& fileNameWithoutExtension) const
    {
        // Recording file names are `<session>_<track>_Take_<n>.wav` (see
        // StudioEngineBehaviour::getFileForNewAudioRecording). Matching the
        // `_<track>_Take_` infix against the live track names routes each take
        // back to the track it was captured on; the trailing `_Take_` keeps the
        // match unambiguous even when one track name is a prefix of another
        // (`Input 1` vs `Input 10`). Takes with no recognisable track name fall
        // back to track 0 (the Epic 1 input track), preserving the old behaviour.
        int bestIndex = -1;
        int bestLength = 0;

        for (int i = 0; i < getNumAudioTracks(); ++i)
        {
            if (auto* track = getTrack (i))
            {
                const auto name = track->getName();

                if (name.isEmpty())
                    continue;

                const auto needle = "_" + name + "_Take_";

                if (fileNameWithoutExtension.contains (needle) && needle.length() > bestLength)
                {
                    bestIndex = i;
                    bestLength = needle.length();
                }
            }
        }

        return bestIndex >= 0 ? getTrack (bestIndex) : getTrack (0);
    }

    int Session::importOrphanedRecordings()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return 0;
        lastRecordingRecovery = {};

        if (edit == nullptr || editFile == juce::File())
            return 0;

        const auto recordingsDir = paths::recordingsDirectoryFor (editFile);

        if (! recordingsDir.isDirectory())
            return 0;

        if (getTrack (0) == nullptr)
            return 0;

        const auto referenced = findReferencedRecordings();

        // `findChildFiles` returns filesystem order, which is not chronological.
        // Sort by modification time (file name as tie-breaker) so recovered takes
        // are laid down the timeline in the order they were recorded.
        auto orphanFiles = recordingsDir.findChildFiles (juce::File::findFiles, false, "*.wav");

        std::sort (orphanFiles.begin(), orphanFiles.end(),
                   [] (const juce::File& a, const juce::File& b)
                   {
                       const auto ta = a.getLastModificationTime();
                       const auto tb = b.getLastModificationTime();

                       return ta != tb ? ta < tb : a.getFileName() < b.getFileName();
                   });

        // The next free timeline position per engine track, so recovered takes on
        // the same track never overlap at time 0.
        std::vector<te::TimePosition> nextStartByTrack ((size_t) getNumAudioTracks());

        for (auto& file : orphanFiles)
        {
            if (referenced.contains (file))
                continue;

            // FR-REC-8 (Epic 7): a crash before Tracktion's first ~6 s flush leaves
            // a WAV whose header still declares 0 samples although the sample data
            // is already on disk. Rebuild the RIFF/`data` sizes from the real file
            // length so the take is recovered instead of silently dropped. This
            // removes the Epic 1 "unrecoverable first window" limitation.
            const auto repair = wavrepair::repairTruncatedHeader (file);

            if (repair.wasRepaired())
                ++lastRecordingRecovery.repaired;

            te::AudioFile audioFile (edit->engine, file);

            if (! audioFile.isValid() || audioFile.getLength() <= 0.0)
            {
                // Explicit, reportable decision: skip a take only when there is
                // genuinely nothing usable on disk (empty / corrupt / unreadable
                // header). Never the old silent `continue`.
                juce::String reason;

                if (repair.status == wavrepair::Result::Status::notRiff)
                    reason = "not a readable WAV";
                else if (repair.status == wavrepair::Result::Status::failed)
                    reason = repair.detail.isNotEmpty() ? repair.detail : "header could not be repaired";
                else if (repair.dataBytes <= 0)
                    reason = "no audio data recorded";
                else
                    reason = "the engine could not open the take";

                lastRecordingRecovery.skippedFiles.add (file.getFileName() + " (" + reason + ")");
                continue;
            }

            auto* track = trackForRecoveredTake (file.getFileNameWithoutExtension());

            if (track == nullptr)
            {
                lastRecordingRecovery.skippedFiles.add (file.getFileName() + " (no destination track)");
                continue;
            }

            const auto trackIndex = te::getAudioTracks (*edit).indexOf (track);

            if (! juce::isPositiveAndBelow (trackIndex, (int) nextStartByTrack.size()))
            {
                lastRecordingRecovery.skippedFiles.add (file.getFileName() + " (no destination track)");
                continue;
            }

            auto& nextStart = nextStartByTrack[(size_t) trackIndex];
            const auto length = te::TimeDuration::fromSeconds (audioFile.getLength());
            const te::ClipPosition position { { nextStart, length }, {} };

            if (auto clip = track->insertWaveClip (file.getFileNameWithoutExtension(), file,
                                                   position, false))
            {
                clip->setName ("Recovered: " + file.getFileNameWithoutExtension());
                nextStart = nextStart + length;
                ++lastRecordingRecovery.imported;
                lastRecordingRecovery.importedFiles.add (file.getFileName());
            }
            else
            {
                lastRecordingRecovery.skippedFiles.add (file.getFileName() + " (could not place clip)");
            }
        }

        if (lastRecordingRecovery.imported > 0)
        {
        commitStructural();
        }

        return lastRecordingRecovery.imported;
    }

    void Session::finaliseInProgressRecordingHeaders()
    {
        if (edit == nullptr || editFile == juce::File() || ! isRecording())
            return;

        // Concert takes live in `<root>/audiofiles/.take/` (segments), not in the
        // session's `Recordings/` folder: repair/flush those too, so the audio and
        // its header hit the disk at this timer's period (<= 2 s, FR-CAP-9/12).
        if (concertRecorder != nullptr && concertRecorder->isActive())
        {
            for (auto& file : concertRecorder->activeSegmentFiles())
                (void) wavrepair::repairTruncatedHeader (file);

            concertRecorder->flushAndSync();
        }

        const auto recordingsDir = paths::recordingsDirectoryFor (editFile);

        if (! recordingsDir.isDirectory())
            return;

        // While a take is being written, its WAV header is still the placeholder
        // Tracktion wrote at creation (declares 0 samples) until its first ~6 s
        // flush. Finalising it here - on the message thread, never the audio
        // thread - makes the on-disk file a valid WAV at any point, shrinking the
        // crash-loss window from ~6 s to this timer's period. Completed takes are
        // already consistent and are left untouched.
        for (auto& file : recordingsDir.findChildFiles (juce::File::findFiles, false, "*.wav"))
            (void) wavrepair::repairTruncatedHeader (file);
    }

    bool Session::setInputTrackModel (const InputTrackModel& model)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        // FR-CAP-31: during a concert recording all channels stay on the plan's
        // tracks/mapping until Stop; editing enabled/armed/Input/mapping or the
        // track list would stop one take file and make finalize() trim the others
        // to the shortest. Volume/pan/name/trim edits stay allowed.
        if (isConcertChannelLocked()
            && concertguard::modelChangeAffectsChannelRecording (inputTrackModel, model))
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        dbg (modelSummary (model));

        // FR-RTM-16: a NEWLY enabled input brings its default `IN -> REC` cell, and a
        // NEW track its `TRK -> MAIN` cell. Diffed deliberately (never "any input
        // without a REC cell"): a routing the engineer emptied on purpose must stay
        // empty, and a pruned cell is a decision, not a gap.
        std::vector<int> newInputs;

        for (auto* input : model.enabledInputs())
        {
            if (input == nullptr)
                continue;

            const auto* before = inputTrackModel.findInput (input->hardwareInput);

            if (before == nullptr || ! before->enabled)
                newInputs.push_back (input->hardwareInput);
        }

        // TRACK identity diff (M1 class): this setter can insert/remove tracks in the
        // MIDDLE of the model too (a headless caller, a preset import), and the model
        // renumbers its tracks. Matching by identity — the engine `itemID`, or
        // name+input for a legacy unbound track — gives the old index -> new index map
        // the routing must follow (a count-based shift would silently re-point sends).
        // A COPY: the assignment below replaces `inputTrackModel`, which would leave a
        // reference into the old vector dangling.
        const auto previousTracks = inputTrackModel.getTracks();
        std::vector<int> oldToNew ((size_t) previousTracks.size() + 1, 0);  // 1-based
        std::vector<char> claimed (model.getTracks().size(), 0);
        bool trackStructureChanged = false;

        for (size_t oi = 0; oi < previousTracks.size(); ++oi)
        {
            for (size_t ni = 0; ni < model.getTracks().size(); ++ni)
            {
                if (claimed[ni] != 0)
                    continue;

                const auto& oldBinding = previousTracks[oi];
                const auto& newBinding = model.getTracks()[ni];

                const bool sameEngineTrack = oldBinding.engineItemID.isNotEmpty()
                                          && oldBinding.engineItemID == newBinding.engineItemID;
                const bool sameLegacyTrack = oldBinding.engineItemID.isEmpty()
                                          && newBinding.engineItemID.isEmpty()
                                          && oldBinding.name == newBinding.name
                                          && oldBinding.inputHardware == newBinding.inputHardware;

                if (! sameEngineTrack && ! sameLegacyTrack)
                    continue;

                oldToNew[oi + 1] = (int) ni + 1;
                claimed[ni] = 1;

                if ((int) ni + 1 != (int) oi + 1)
                    trackStructureChanged = true;

                break;
            }

            if (oldToNew[oi + 1] == 0)
                trackStructureChanged = true;   // the track disappeared
        }

        inputTrackModel = model;

        bool routingChanged = false;

        if (trackStructureChanged)
        {
            routingModel.remapTrackSources (oldToNew);
            routingChanged = true;
        }

        for (int hw : newInputs)
            routingChanged = routingModel.ensureDefaultRecSend (hw) || routingChanged;

        // A track that appeared anywhere in the model (inserted in the middle as well —
        // the old code only handled appends) gets its default MAIN post-fader cell.
        for (size_t ni = 0; ni < model.getTracks().size(); ++ni)
            if (claimed[ni] == 0)
                routingChanged = routingModel.ensureDefaultMainSend ((int) ni + 1)
                                 || routingChanged;

        if (routingChanged)
        {
            storeRoutingInEdit();
            refreshMonitorMix();
        }

        storeInputTrackModelInEdit();

        if (routingChanged)
            writeRoutingAuditCopy();

        // NO `save()` here (review P0 #5): this setter runs once PER SLIDER STEP
        // (`onTrackVolume` / `onTrackPan`), and rewriting the whole `.tracktionedit`
        // 20 times a second is the stutter. The model is stored in the Edit state
        // above; the DISCRETE caller persists — the panel saves on mouse-up /
        // action end (`InputsTracksPanel::applyModel`), and `setTrackInputMapping`
        // saves on its own when the engine mapping changes.
        notifyChanged();
        return true;
    }

    void Session::adoptConcertInputModel (int channels, const juce::StringArray& roles)
    {
        const auto count = juce::jlimit (0, 32, channels);
        std::vector<int> hardwareInputs;

        for (int i = 1; i <= count; ++i)
            hardwareInputs.push_back (i);

        adoptConcertInputModel (hardwareInputs, roles);
    }

    void Session::adoptConcertInputModel (const std::vector<int>& hardwareInputs,
                                          const juce::StringArray& roles)
    {
        // Route through the SAME path as the panel: adopting the concert model brings
        // the default routing cells (FR-RTM-16), so a concert session does not keep the
        // studio-default matrix (`REC 1..2` / `MAIN 1`) of the previous session. This
        // used to assign the model directly and skip every default.
        const auto model = InputTrackModel::concertPreset (hardwareInputs, roles);

        if (edit == nullptr)
        {
            inputTrackModel = model;
            return;
        }

        setInputTrackModel (model);

        // A wholesale adoption REPLACES the model, so cells of the session it replaced
        // must go: a fresh session is seeded with `studioDefault(2)` (`REC 1,2` +
        // `MAIN 1`), so a take with FEWER channels (e.g. one) would otherwise keep
        // `REC 2` in the matrix and in the audit although input 2 is not part of this
        // session. (Adopted inputs keep their REAL 1-based device channels — a cm
        // manifest feeding 1..10, 14 yields inputs 1..10 and 14, so the channel plan
        // opens 14 channels and the track on 14 records channel 14.) Disabling an input
        // keeps its cell (that is a user decision) — removing it does not.
        pruneRoutingToModel();
    }

    //==============================================================================
    void Session::storeRoutingInEdit()
    {
        if (edit == nullptr)
            return;

        edit->state.setProperty (idRouting, juce::JSON::toString (routingModel.toVar(), true),
                                 nullptr);

        juce::Array<juce::var> presetList;

        for (auto& p : routingPresets)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("name", p.name);
            o->setProperty ("routing", p.model.toVar());
            presetList.add (juce::var (o));
        }

        edit->state.setProperty (idRoutingPresets, juce::JSON::toString (juce::var (presetList), true),
                                 nullptr);
    }

    void Session::addStudioWarning (const juce::String& message)
    {
        if (message.isEmpty() || studioWarnings.contains (message))
            return;

        studioWarnings.add (message);
        studioWarningSeqs.add (++studioWarningSeqCounter);
    }

    void Session::clearStudioWarnings()
    {
        // The counter is NOT reset: a session that is cleared and then collects a new
        // warning must yield a seq ABOVE everything the UI has already displayed.
        studioWarnings.clear();
        studioWarningSeqs.clear();
    }

    // FR-AUT-7: curves live inside the Edit as AUTOMATIONCURVE children of their
    // parameter owner's state (a plugin's ValueTree, keyed by `paramID`). A curve for
    // a parameter that does not exist (renamed/removed plugin parameter, hand-edited
    // state, an older build) is ignored by the engine; the project must still open,
    // with the problem reported as a warning (never deleted, never fatal).
    void Session::warnAboutOrphanAutomationCurves()
    {
        ignoredOrphanAutomationCurveCount = 0;

        if (edit == nullptr)
            return;

        struct LiveParameterKey
        {
            juce::ValueTree parent;
            juce::String paramId;
            juce::String paramName;
        };

        std::vector<LiveParameterKey> live;

        auto record = [&live] (te::AutomatableParameter& parameter)
        {
            live.push_back ({ parameter.parentState, parameter.paramID,
                              parameter.getParameterName() });
        };

        edit->visitAllAutomatableParams (true, record);

        // Clip plugin parameters are not part of Edit::visitAllAutomatableParams(true);
        // collect them so a legitimate clip-plugin curve is not reported as orphan.
        for (auto* track : te::getAudioTracks (*edit))
        {
            if (track == nullptr)
                continue;

            for (auto* clip : track->getClips())
            {
                auto* audioClip = dynamic_cast<te::AudioClipBase*> (clip);

                if (audioClip == nullptr)
                    continue;

                if (auto* list = audioClip->getPluginList())
                    for (auto* plugin : *list)
                        if (plugin != nullptr)
                            plugin->visitAllAutomatableParams (record);
            }
        }

        auto isLive = [&live] (const juce::ValueTree& parent, const juce::ValueTree& curveState)
        {
            const auto paramId = curveState.getProperty (te::IDs::paramID).toString();
            const auto legacyName = curveState.getProperty (te::IDs::name).toString();

            for (auto& entry : live)
                if (entry.parent == parent)
                {
                    // Matches AutomatableParameter::getState: paramID first, then the
                    // legacy `name` fallback for curves written before paramID existed.
                    if (paramId.isNotEmpty() && entry.paramId == paramId)
                        return true;

                    if (legacyName.isNotEmpty() && entry.paramName == legacyName)
                        return true;
                }

            return false;
        };

        std::function<void (const juce::ValueTree&)> visit = [&] (const juce::ValueTree& node)
        {
            for (int i = 0; i < node.getNumChildren(); ++i)
            {
                const auto child = node.getChild (i);

                if (child.hasType (te::IDs::AUTOMATIONCURVE))
                {
                    if (! isLive (child.getParent(), child))
                    {
                        auto paramId = child.getProperty (te::IDs::paramID).toString();

                        if (paramId.isEmpty())
                            paramId = child.getProperty (te::IDs::name).toString();

                        if (paramId.isEmpty())
                            paramId = "<unnamed>";

                        ignoredOrphanAutomationCurveCount++;
                        addStudioWarning ("warning: ignored orphan automation curve for "
                                          "missing parameter '" + paramId + "'");
                    }

                    continue;   // never descend into the curve's points
                }

                visit (child);
            }
        };

        visit (edit->state);
    }

    int Session::collectStudioWarningsSince (int lastSeq, juce::StringArray& out) const
    {
        int newest = lastSeq;

        for (int i = 0; i < studioWarnings.size() && i < studioWarningSeqs.size(); ++i)
            if (studioWarningSeqs[i] > lastSeq)
            {
                out.add (studioWarnings[i]);
                newest = juce::jmax (newest, studioWarningSeqs[i]);
            }

        return newest;
    }

    juce::String Session::consumePendingSaveError()
    {
        auto reason = pendingSaveError;
        pendingSaveError.clear();
        return reason;
    }

    void Session::loadRoutingFromEdit()
    {
        routingPresets.clear();

        if (edit == nullptr)
            return;

        // Distinguish "no property" (migration -> defaults) from "property exists
        // with an empty sends[]" (a deliberately empty routing must stay empty).
        const bool hasRouting = edit->state.hasProperty (idRouting);
        bool loaded = false;

        if (hasRouting)
        {
            juce::String error;
            const auto parsed = juce::JSON::parse (edit->state.getProperty (idRouting).toString());

            if (routingModel.fromVar (parsed, error))
            {
                loaded = true;
            }
            else
            {
                // Never a silent EMPTY map: a corrupt property falls back to the model
                // defaults (stored back into the Edit) and the user is told.
                addStudioWarning ("The saved routing could not be read ("
                                                     + error + "); model defaults were applied.");
                dbg ("routing: could not load (" + error + "), applying defaults");
            }
        }

        if (! loaded)
        {
            std::vector<int> inputNumbers;

            for (auto* input : inputTrackModel.enabledInputs())
                if (input != nullptr)
                    inputNumbers.push_back (input->hardwareInput);

            routingModel = routing::RoutingModel::defaults (inputNumbers,
                                                            (int) inputTrackModel.getTracks().size());
            storeRoutingInEdit();
        }

        const auto presetsJson = juce::JSON::parse (
            edit->state.getProperty (idRoutingPresets).toString());

        if (auto* list = presetsJson.getArray())
        {
            for (auto& entry : *list)
            {
                auto* o = entry.getDynamicObject();

                if (o == nullptr)
                    continue;

                routing::Preset preset;
                preset.name = o->getProperty ("name").toString();
                juce::String error;

                if (preset.name.isNotEmpty()
                    && preset.model.fromVar (o->getProperty ("routing"), error))
                    routingPresets.push_back (preset);
            }
        }

        refreshMonitorMix();
    }

    bool Session::setRoutingModel (const routing::RoutingModel& model,
                                   const juce::String& presetName)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        // FR-RTM-6: the MODEL refuses an illegal map, not the UI. Every cell is
        // re-validated here, so a headless caller that hand-built a model (a duplicate
        // `(receiver, source)`, an illegal tap/source, an off-grid level) cannot
        // install it.
        //
        // A model that came from `addSend`/presets/`fromVar` is already in the model's
        // NORMALISED form (`fromVar` runs every cell through `addSend`: a REC/MAIN cell
        // loses level/mute, a MON cell's tap is forced to its only legal value — an input
        // `post-trim`, a track `post-fader` — and an off-grid level is snapped), so the
        // copy taken here is byte-identical for those sources.
        routing::RoutingModel validated;
        juce::String refusal;

        for (auto& send : model.getSends())
        {
            routing::Validation validation;

            if (! validated.addSend (send, &validation))
            {
                refusal = validation.error;
                break;
            }
        }

        if (refusal.isNotEmpty())
        {
            lastError = "The routing was refused by the model: " + refusal;
            dbg ("routing: refused (" + refusal + "), model unchanged");
            return false;
        }

        routingModel = validated;
        // D7: an unnamed application (a headless caller, a restored model) is a MANUAL
        // routing, not a preset literally named "".
        lastRoutingPresetName = presetName.isNotEmpty() ? presetName : juce::String ("manual");
        lastRoutingChangedAt = juce::Time::getCurrentTime().toISO8601 (true);
        refreshMonitorMix();
        notifyChanged();

        // Same durable path as a cell edit: the Edit state + the audit copy are written
        // now, the `save()` is deferred while a pass rolls (FR-RTM-13 covers presets
        // too — a routing change never disturbs a take).
        persistRoutingState();

        if (presetName.isNotEmpty())
            dbg ("routing: applied preset " + presetName);

        return true;
    }

    bool Session::updateRoutingSend (const routing::Send& send, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "Open a session first.";
            return false;
        }

        juce::String refusal;

        // D3: OFF for a cell that does not exist is a NO-OP. Creating a disabled ghost
        // cell would pollute the matrix and the audit with a control that was never on
        // (the lists UI can send this on a stale toggle).
        if (! send.enabled && routingModel.findSend (send.receiver, send.source) == nullptr)
        {
            clearLastError();
            return true;
        }

        // FR-CAP-31: switching a channel's REC cell off during an active concert
        // recording is one of the ways the operator can stop a channel; refuse.
        // MON/MAIN edits stay allowed (monitor/playback only).
        if (isConcertChannelLocked() && send.receiver == routing::Receiver::REC)
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        if (send.receiver == routing::Receiver::MON)
        {
            // One MON cell per source: upsert keeps level/tap/mute consistent.
            routing::Validation validation;

            if (! routingModel.upsertMonitorSend (send, &validation))
                refusal = validation.error;
        }
        else if (const auto* existing = routingModel.findSend (send.receiver, send.source))
        {
            // A stored REC/MAIN cell is never re-added:
            //  * OFF disables it (the lists UI keeps the cell with its place/level), an
            //    already-disabled cell simply stays off;
            //  * ON for an ENABLED cell is the duplicate the model must refuse;
            //  * ON for a DISABLED cell switches it back on with its stored place.
            if (! send.enabled)
            {
                if (existing->enabled)
                    routingModel.setSendEnabled (send.receiver, send.source, false);
            }
            else if (existing->enabled)
            {
                refusal = "duplicate-send";
            }
            else
            {
                // Validate a normalised copy through the model first: an illegal
                // tap/source is refused exactly like a fresh cell would be.
                routing::RoutingModel validated;
                routing::Validation validation;

                if (! validated.addSend (send, &validation))
                    refusal = validation.error;
                else
                    routingModel.setSendEnabled (send.receiver, send.source, true);
            }
        }
        else
        {
            routing::Validation validation;

            if (! routingModel.addSend (send, &validation))
                refusal = validation.error;
        }

        if (refusal.isNotEmpty())
        {
            // The model's own code, so a caller/test can match it exactly
            // (`duplicate-send`, `bad-level`, `bad-tap`, `bad-source`).
            lastError = refusal;
            dbg ("routing: cell refused (" + refusal + ")");
            return false;
        }

        clearLastError();
        markRoutingEdited();
        refreshMonitorMix();
        notifyChanged();

        if (persist)
            persistRoutingState();

        return true;
    }

    bool Session::updateMonitorLevel (routing::Source source, float gainDb, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "Open a session first.";
            return false;
        }

        // A level needs its cell: `setMonitorLevel` only edits an existing MON cell
        // (creating one here would hide a cell behind a fader).
        if (! routingModel.setMonitorLevel (source, gainDb))
        {
            lastError = "bad-source";
            return false;
        }

        clearLastError();
        markRoutingEdited();
        refreshMonitorMix();
        notifyChanged();

        if (persist)
            persistRoutingState();

        return true;
    }

    void Session::markRoutingEdited()
    {
        // The audit copy's provenance follows the LIVE state: a cell edit invalidates
        // "this came from preset X" (`manual`) and refreshes the timestamp, so
        // `studio/notes.json` never shows a `changedAt` from an older action.
        lastRoutingPresetName = "manual";
        lastRoutingChangedAt = juce::Time::getCurrentTime().toISO8601 (true);
    }

    void Session::persistRoutingState()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (edit == nullptr)
            return;

        if (lastRoutingChangedAt.isEmpty())
            lastRoutingChangedAt = juce::Time::getCurrentTime().toISO8601 (true);

        storeRoutingInEdit();
        writeRoutingAuditCopy();

        // Same rule as the input trim (`setInputTrimDb`): the state lives in the Edit
        // immediately, but rewriting the whole `.tracktionedit` mid-take is needless
        // I/O — and a routing edit must never disturb a pass (FR-RTM-13). The save is
        // applied as soon as the transport is idle (`applyPendingRoutingSave`).
        // `modelTakeActive` alone (a take that just stopped, not yet captured) is fine to
        // save: nothing is rolling any more.
        if (isRecording())
        {
            routingSavePending = true;
            return;
        }

        // D6/M5: the silent, VERIFIED save (Tracktion's own alert would be a second dialog,
        // and a parentless window in headless runs); a write that did not land is reported
        // here as a session warning, which the status line shows once.
        if (! saveVerified())
            addStudioWarning ("The routing change could not be saved: "
                              + editFile.getFullPathName()
                              + (lastError.isNotEmpty() ? " (" + lastError + ")"
                                                        : juce::String()));
    }

    void Session::applyPendingRoutingSave()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (! routingSavePending || edit == nullptr || isRecording())
            return;

        routingSavePending = false;

        // D6/M5: silent, verified save + a warning (see `persistRoutingState`).
        if (! saveVerified())
            addStudioWarning ("The routing change could not be saved: "
                              + editFile.getFullPathName()
                              + (lastError.isNotEmpty() ? " (" + lastError + ")"
                                                        : juce::String()));
    }

    bool Session::flushPendingRoutingSave()
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return false;
        if (! routingSavePending || edit == nullptr)
            return true;

        routingSavePending = false;

        if (editFile == juce::File())
            return true;

        // M5: the same verified write the routing paths use (a silent `save()` can report
        // "true" while the temp-file rename failed).
        if (saveVerified())
            return true;

        auto message = "The routing change could not be saved to " + editFile.getFullPathName();

        if (lastError.isNotEmpty())
            message << ". " << lastError;

        // D1/D3: ONE consumer. The sticky channel survives the open path (which clears
        // `lastError`); the status line shows it once via `consumePendingSaveError()`.
        pendingSaveError = message;
        dbg ("routing: " + message);
        return false;
    }

    bool Session::saveVerified()
    {
        if (edit == nullptr)
            return false;

        if (editFile == juce::File())
            return saveInternal (/*warnOfFailure*/ false);

        // NEW-4: never pre-judge writability — a share/ACL can make a permission check lie
        // about a session that saves fine, so the ATTEMPT comes first.
        const auto stampBefore = editFile.getLastModificationTime();
        // D8: `save()` only reports that the output file still EXISTS after the attempt —
        // Tracktion writes a temp file and renames it, so a failed rename leaves the old
        // file in place and `save()` still says "true". Success is judged by the timestamp.
        const bool fileStillThere = saveInternal (/*warnOfFailure*/ false);

        if (fileStillThere && editFile.getLastModificationTime() != stampBefore)
            return true;

        // No timestamp change: either the Edit was already clean, or the write failed
        // silently. Distinguish with a REAL write probe of the folder — an actual
        // create+delete cannot be fooled by SMB/ACL the way a permission flag can. D4: the
        // probe gets a UNIQUE name, its cleanup never fails the save, and only a probe that
        // did not WRITE counts as "not writable" (a stuck leftover file does not).
        const auto probe = editFile.getSiblingFile (".rrs-routing-save-probe-"
                                                    + juce::Uuid().toString());
        const bool probeWrote = probe.replaceWithText ("probe");
        probe.deleteFile();   // best effort: a stale probe must not look like a failure

        if (fileStillThere && probeWrote && ! edit->hasChangedSinceSaved())
            return true;   // nothing was pending: a clean Edit needs no write

        lastError = probeWrote ? "the write did not land (the temp file was not renamed)"
                               : "the session folder did not accept a write";
        return false;
    }

    bool Session::applyRoutingPreset (const juce::String& name, juce::String& error)
    {
        if (rejectAbMeasurementMutation ("modify the session", &error))
            return false;
        if (name == "Concert 18ch")
        {
            std::vector<int> inputNumbers;

            for (auto* input : inputTrackModel.enabledInputs())
                if (input != nullptr)
                    inputNumbers.push_back (input->hardwareInput);

            return setRoutingModel (routing::RoutingModel::concert18ch (inputNumbers,
                                                                      (int) inputTrackModel.getTracks().size()),
                                    name);
        }

        if (name == "Overdub 1 mic")
            return setRoutingModel (routing::RoutingModel::overdub1Mic (1, 1), name);

        if (name == "Board L/R")
        {
            if (inputTrackModel.getTracks().size() < 2)
            {
                error = "Board L/R needs two tracks (board_l / board_r) - create them in Tracks first.";
                return false;
            }

            return setRoutingModel (routing::RoutingModel::boardLR (1, 2), name);
        }

        for (auto& p : routingPresets)
            if (p.name == name)
                return setRoutingModel (p.model, name);

        error = "Unknown routing preset: " + name;
        return false;
    }

    juce::StringArray Session::getUserRoutingPresets() const
    {
        juce::StringArray names;

        for (auto& p : routingPresets)
            names.add (p.name);

        return names;
    }

    void Session::saveRoutingPreset (const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        if (name.trim().isEmpty())
            return;

        for (auto& p : routingPresets)
            if (p.name == name)
            {
                p.model = routingModel;
                storeRoutingInEdit();
                return;
            }

        routingPresets.push_back ({ name, routingModel });
        storeRoutingInEdit();
    }

    void Session::deleteRoutingPreset (const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        routingPresets.erase (std::remove_if (routingPresets.begin(), routingPresets.end(),
                                              [&] (const routing::Preset& p)
                                              { return p.name == name; }),
                              routingPresets.end());
        storeRoutingInEdit();
    }

    void Session::pruneRoutingToModel()
    {
        if (edit == nullptr)
            return;

        std::vector<int> inputNumbers;

        // ALL model inputs (enabled or not): disabling an input is not removing it.
        for (auto& input : inputTrackModel.getInputs())
            inputNumbers.push_back (input.hardwareInput);

        routingModel.prune (inputNumbers, (int) inputTrackModel.getTracks().size());
        storeRoutingInEdit();
        refreshMonitorMix();
        // The audit copy is rewritten on EVERY routing change (FR-RTM-14): a prune
        // after a track/input removal must not leave a stale map in notes.json.
        writeRoutingAuditCopy();
    }

    void Session::refreshMonitorMix()
    {
        if (inputTap == nullptr)
            return;

        for (auto& gain : inputTap->monitorSendGain)
            gain.store (0.0f, std::memory_order_relaxed);

        bool anyActive = false;

        for (auto& send : routingModel.getSends())
        {
            if (send.receiver != routing::Receiver::MON || ! send.enabled
                || send.source.kind != routing::SourceKind::Input || send.mute)
                continue;

            const auto hw = send.source.index;

            if (hw < 1 || hw > InputLevels::maxChannels)
                continue;

            const auto gainLin = routing::monitorCellGain (send);
            inputTap->monitorSendGain[hw - 1].store (gainLin, std::memory_order_relaxed);

            if (gainLin > 0.0f)
                anyActive = true;
        }

        // The MON bus is the ONLY monitoring path (owner decision 2026-12-10) and is
        // silent while the monitor gate holds a pass. When it goes inactive the tap
        // still writes ZEROS into the device block — never "leaves it as it was".
        inputTap->monitorOn.store (monitoringEnabled && anyActive && ! monitorGateActive,
                                   std::memory_order_relaxed);
    }

    juce::var Session::routingAuditVar() const
    {
        return routingModel.toAuditVar (lastRoutingPresetName, lastRoutingChangedAt);
    }

    void Session::writeRoutingAuditCopy()
    {
        if (studioProject != nullptr)
        {
            // An IMPORTED concert/recording session: the FULL notes writer owns
            // notes.json (it carries the tracks/markers/link groups), so the routing is
            // added to it instead of replacing the file with a take sidecar.
            writeStudioNotes();
            return;
        }

        // A LIVE concert recording (`studioProject` is null on this path): the full
        // recording-notes writer merges the routing in. Returns false when this edit is
        // not a recording-session layout (an ordinary session), which then falls
        // through to its take sidecar.
        if (writeConcertRecordingNotes())
            return;

        writeStudioTakeNotes();
    }

#if RRS_STUDIO_TEST_HOOKS
    void Session::setMonitorMixEnabledForTest (bool enabled)
    {
        if (inputTap != nullptr)
            inputTap->monitorOn.store (enabled, std::memory_order_relaxed);
    }

    bool Session::isMonitorMixActiveForTest() const
    {
        return inputTap != nullptr && inputTap->monitorOn.load (std::memory_order_relaxed);
    }

    float Session::monitorSendGainForTest (int hardwareInput) const
    {
        if (inputTap == nullptr || hardwareInput < 1 || hardwareInput > InputLevels::maxChannels)
            return -1.0f;

        return inputTap->monitorSendGain[hardwareInput - 1].load (std::memory_order_relaxed);
    }

    void Session::renderMonitorBlockForTest (float* const* dst, int numDst,
                                             const float* const* src, int numSrc, int numSamples)
    {
        if (inputTap == nullptr)
            return;

        // Exactly the audio-callback path (meter push + deterministic MON write).
        inputTap->audioDeviceIOCallbackWithContext (src, numSrc, dst, numDst, numSamples, {});
    }
#endif // RRS_STUDIO_TEST_HOOKS

    bool Session::removeInput (int hardwareInput)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        // FR-CAP-31: during an active concert recording every channel is part of
        // the plan; removing an input would stop its channel and trim the rest.
        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return false;
        }

        // M4: removing an input mid-take would disarm the track being written and
        // cut the take. Refuse; the UI surfaces lastError.
        if (isRecording() || modelTakeActive)
        {
            lastError = "Cannot remove inputs while a take is recording. Stop it first.";
            return false;
        }

        if (! inputTrackModel.removeInput (hardwareInput))
            return false;

        // Bring the engine in line (tracks that pointed at it become None) and
        // persist. Never during a take: the mapping stays pending until stop.
        applyInputTrackModelToEngine();
        storeInputTrackModelInEdit();
        syncModelArmsToEngine();
        refreshInputTrimGains();
        pruneRoutingToModel();

        if (! isRecording())
            save();

        notifyChanged();
        return true;
    }

    int Session::removeUnusedInputs()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return -1;
        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return 0;
        }

        if (isRecording() || modelTakeActive)
        {
            lastError = "Cannot remove inputs while a take is recording. Stop it first.";
            return 0;
        }

        const auto removed = inputTrackModel.removeUnusedInputs();

        if (removed <= 0)
            return 0;

        applyInputTrackModelToEngine();
        storeInputTrackModelInEdit();
        syncModelArmsToEngine();
        refreshInputTrimGains();
        pruneRoutingToModel();

        if (! isRecording())
            save();

        notifyChanged();
        return removed;
    }

    void Session::storeInputTrackModelInEdit()
    {
        if (edit == nullptr)
            return;

        // An EMPTY model is a decision, not "nothing to say": removing every track
        // must persist as empty, otherwise the property keeps the old value (or is
        // absent) and the next open seeds `studioDefault` — the deleted tracks come
        // back (owner report 2026-12-12).
        edit->state.setProperty (idInputTrackModel,
                                 juce::JSON::toString (inputTrackModel.toVar(), true),
                                 nullptr);
    }

    void Session::loadInputTrackModelFromEdit()
    {
        inputTrackModel = InputTrackModel {};
        hadStoredInputTrackModel = false;
        storedInputModelUnreadable = false;

        if (edit == nullptr)
            return;

        const auto stored = edit->state.getProperty (idInputTrackModel).toString();

        if (stored.isEmpty())
            return;

        hadStoredInputTrackModel = true;
        juce::String error;

        if (! inputTrackModel.fromVar (juce::JSON::parse (stored), error))
        {
            // Unreadable state: fall back to the studio default (the seed in
            // `createOrOpenEdit`) instead of staying empty behind a `hadStored`
            // flag that would have blocked it.
            inputTrackModel = InputTrackModel {};
            storedInputModelUnreadable = true;
            addStudioWarning ("The saved input/track model could not be read: "
                                                 + error);
            return;
        }

        // A persisted "armed but no input" track is invalid: Tracktion would bind
        // it to whatever device it finds first (owner: "records the wrong input").
        // Fix it on load (and persist the fix) instead of applying it silently.
        inputTrackModel.sanitizeArmedTracks (studioWarnings);
    }

    //==============================================================================
    // R2b-2: recording by the Inputs/Tracks model

    juce::String Session::takeSessionToken() const
    {
        return editFile != juce::File() ? editFile.getFileNameWithoutExtension()
                                        : juce::String ("Session");
    }

    juce::File Session::getTakeDirectory() const
    {
        return editFile != juce::File() ? paths::recordingsDirectoryFor (editFile)
                                        : juce::File();
    }

    void Session::storeMonitoringStateInEdit()
    {
        if (edit == nullptr)
            return;

        edit->state.setProperty (idMonitoringMode, (int) monitoringMode, nullptr);
        edit->state.setProperty (idMonitorGate, monitorGateEnabled, nullptr);
    }

    void Session::migrateLegacyMutes()
    {
        if (edit == nullptr)
            return;

        for (auto* audioTrack : te::getAudioTracks (*edit))
            if (audioTrack != nullptr && ! audioTrack->state.hasProperty (idExplicitMute)
                && audioTrack->isMuted (false))
                audioTrack->state.setProperty (idExplicitMute, true, nullptr);
    }

    void Session::loadMonitoringStateFromEdit()
    {        monitoringMode = MonitoringMode::console;   // owner default: Monitor OFF
        monitorGateEnabled = true;

        if (edit != nullptr && edit->state.hasProperty (idMonitorGate))
            monitorGateEnabled = (bool) edit->state.getProperty (idMonitorGate);

        // SAFETY (P0): soft monitoring must NEVER come up on its own - not on open,
        // not on device change, not on record. The owner enabled it once, the XR18
        // fed the studio output back into the microphones and the PA howled. It can
        // only be switched on by an explicit user action (Monitor / Studio selector).
        monitoringMode = MonitoringMode::console;
        monitoringEnabled = false;
        forceDeviceMonitorOff();
    }

    void Session::setMonitoringMode (MonitoringMode mode)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        setMonitoringEnabled (mode == MonitoringMode::studio);
    }

    void Session::setMonitorGateEnabled (bool shouldEnable)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        monitorGateEnabled = shouldEnable;

        if (! shouldEnable)
            endMonitorGate();

        storeMonitoringStateInEdit();
        notifyChanged();
    }

    void Session::beginMonitorGate()
    {
        endMonitorGate();

        if (edit == nullptr || ! monitorGateEnabled)
            return;

        // OWNER DECISION (2026-12-10): the routing MON bus is the ONLY monitoring
        // path, so the gate must silence IT for the pass (the performer hears
        // himself through the desk). Restored by `endMonitorGate` from
        // `monitoringEnabled` — the gate never turns monitoring on itself.
        monitorGateActive = true;
        refreshMonitorMix();

        // Idempotent safety only: a device monitor left ON would double the input.
        // Normally a no-op (`InputDevice::setMonitorMode` early-returns when the
        // mode is unchanged), and it runs BEFORE the roll, never during it.
        enforceDeviceMonitorOff();
    }

    void Session::endMonitorGate()
    {
        // The gate never RESTORES the tracktion device monitor (it is not our
        // monitoring path any more); it only releases the MON-bus silence.
        monitorGateActive = false;
        refreshMonitorMix();

        // A device (re)build may have happened while the gate held the pass; put the
        // device monitor back to its owner-decided state (off).
        enforceDeviceMonitorOff();
    }

    void Session::applyPendingModelChanges()
    {
        if (! pendingModelApply || edit == nullptr || isRecording())
            return;

        pendingModelApply = false;
        inputsConfigured = false;
        applyInputTrackModelToEngine();
        storeInputTrackModelInEdit();
        notifyChanged();
    }

    bool Session::applyInputTrackModelToEngine()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        // RAII: `setTrackInputMapping` below must not run the engine->model
        // reconciliation while this function iterates the model vector (it would
        // invalidate the iteration).
        struct ApplyingGuard
        {
            explicit ApplyingGuard (bool& f) : flag (f) { flag = true; }
            ~ApplyingGuard() { flag = false; }
            bool& flag;
        } applyingGuard (applyingInputModelToEngine);

        if (edit == nullptr)
        {
            lastError = "Open a session first.";
            return false;
        }

        // A concert session's tracks are the cm channel rails: they are never
        // rewired here (the concert path must stay bit-identical, R2-A1..A3e).
        if (isConcertRecordingSession())
            return true;

        // M4/B2: never re-target/re-arm the engine while a take is rolling. The
        // panel's On/arm/input edits persist the MODEL (intent) but the apply is
        // deferred to the next configureTracks after stop — the old code applied
        // immediately and disarmed the track being written (the take was cut).
        if (isRecording())
        {
            // Item 4/5: defer and report (the panel surfaces lastError).
            pendingModelApply = true;
            lastError = "Cannot change inputs/arm while a take is recording. Stop it first.";
            return false;
        }

        auto& tracks = inputTrackModel.getTracks();
        std::set<juce::String> claimed;
        std::set<int> refusedMappings;   // 1-based model tracks whose channel was refused

        for (auto& track : tracks)
            if (track.engineItemID.isNotEmpty())
                claimed.insert (track.engineItemID);

        // Model track order no longer has to mirror the engine order: each model
        // track carries the engine track's itemID. Legacy tracks (no ID yet —
        // a session from R2b-1) adopt the first unclaimed input track in order.
        auto engineIndexFor = [this] (const juce::String& itemID)
        {
            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->itemID.toString() == itemID)
                        return index;

            return -1;
        };

        bool changed = false;

        for (auto& binding : tracks)
        {
            auto engineIndex = binding.engineItemID.isNotEmpty()
                                   ? engineIndexFor (binding.engineItemID)
                                   : -1;

            if (engineIndex < 0)
            {
                const auto indices = inputTrackIndices();

                for (auto candidate : indices)
                    if (auto* track = getTrack (candidate))
                        if (claimed.insert (track->itemID.toString()).second)
                        {
                            engineIndex = candidate;
                            binding.engineItemID = track->itemID.toString();
                            changed = true;
                            break;
                        }
            }

            if (engineIndex < 0)
            {
                // No free input track to adopt: append one (never deletes).
                engineIndex = addAudioTrack (binding.name);

                if (engineIndex < 0)
                    return false;

                if (auto* track = getTrack (engineIndex))
                {
                    binding.engineItemID = track->itemID.toString();
                    claimed.insert (binding.engineItemID);
                    changed = true;
                }
            }

            auto* track = getTrack (engineIndex);

            if (track == nullptr)
                continue;

            InputMapping mapping;

            if (binding.inputHardware > 0)
            {
                mapping.layout = InputLayout::Mono;
                mapping.firstChannel = juce::jlimit (0, 31, binding.inputHardware - 1);
                mapping.numChannels = 1;
            }
            else
            {
                mapping.layout = InputLayout::None;
            }

            if (readTrackMapping (engineIndex) != mapping)
            {
                if (setTrackInputMapping (engineIndex, mapping))
                    changed = true;
                else if (mapping.layout != InputLayout::None)
                {
                    // The planner REFUSED the channel (off this device, occupied by
                    // another span). The engine track keeps its PREVIOUS channel, so
                    // arming it "for" this model input would put a live record target
                    // on the wrong hardware channel (bug B's second face). Remember it;
                    // the arming pass below refuses/rolls such an arm back, and
                    // `setTrackInputMapping` already left the concrete reason in
                    // `lastError`.
                    refusedMappings.insert (binding.index);
                }
            }

            if (binding.name.isNotEmpty() && track->getName() != binding.name)
            {
                track->setName (binding.name);
                changed = true;
            }

            // The model's per-INPUT trim is the per-track input gain Tracktion
            // applies before recording/monitoring.
            if (const auto* source = inputTrackModel.findInput (binding.inputHardware))
            {
                if (std::abs (getTrackInputGainDb (engineIndex) - source->trimDb) > 0.01f)
                {
                    setTrackInputGainDb (engineIndex, source->trimDb);
                    changed = true;
                }

                // Tracktion re-creates its WaveInputDevices on a device-list
                // rebuild, so re-assert the trim on the LIVE device here as well.
                if (auto* device = resolveInputDeviceFor (mapping))
                    if (std::abs (device->getInputGainDb() - source->trimDb) > 0.01f)
                    {
                        device->setInputGainDb (source->trimDb);
                        changed = true;
                    }
            }
        }

        refreshInputTrimGains();

        bool armRefused = false;
        juce::String refusalReason;   // first concrete reason, survives a later clear

        // A rollback is only honest when there is a LIVE input side to judge against:
        // Tracktion rebuilds its wave-input list ASYNCHRONOUSLY after every device
        // change, and a closed device has no channels at all — both are "not yet", not
        // "never", so in those states the model keeps the owner's intent and the timer
        // retries (exactly what `beginConcertRecording` relies on).
        const bool canJudgeRefusal = audio.getNumActiveInputChannels() > 0
                                     && ! edit->getAllInputDevices().isEmpty();

        // A model track whose channel the planner refused (above) keeps the engine
        // track on its OLD channel: an arm there would put the record target on the
        // wrong hardware channel, so the intent is rolled back instead of landed
        // (bug B). This runs BEFORE the per-input primaries are picked, so a duplicate
        // armed track on the same input still becomes the one the engine arms.
        if (canJudgeRefusal)
            for (auto& binding : tracks)
                if (binding.armed && refusedMappings.count (binding.index) > 0)
                {
                    binding.armed = false;
                    armRefused = true;
                    changed = true;

                    if (refusalReason.isEmpty())
                        refusalReason = lastError;
                }

        // Arming: Tracktion gives one input device ONE record target, so only the
        // FIRST armed model track per input is armed in the engine; duplicate
        // armed tracks on that input get a copy of the take at capture time.
        std::map<int, int> armedTargetByInput;

        for (auto& binding : tracks)
            if (binding.armed && binding.inputHardware > 0)
                armedTargetByInput.emplace (binding.inputHardware, binding.index);

        for (auto& binding : tracks)
        {
            auto engineIndex = binding.engineItemID.isNotEmpty()
                                   ? engineIndexFor (binding.engineItemID)
                                   : -1;

            if (engineIndex < 0)
                continue;

            bool shouldEngineArm = binding.armed;

            if (shouldEngineArm && binding.inputHardware > 0)
                if (auto found = armedTargetByInput.find (binding.inputHardware);
                    found != armedTargetByInput.end())
                    shouldEngineArm = found->second == binding.index;

            if (isTrackArmed (engineIndex) == shouldEngineArm)
                continue;

            if (setTrackArmed (engineIndex, shouldEngineArm))
            {
                changed = true;
                continue;
            }

            if (! shouldEngineArm || ! canJudgeRefusal)
                continue;

            // A model `armed` the engine really cannot honour is a LIE: the panel
            // showed a live record chip on a track that captured nothing, and every
            // later apply re-armed the same dead input (bug B). Roll the intent back —
            // together with every model track on that same dead input, since a
            // duplicate take needs that channel — and report the concrete reason.
            // `getTrackInputProblem()` is the same planner verdict the arm chip uses
            // ("Input channel 2 is not available: the current device has only 1
            // input."), so the notice and the chip can never disagree.
            const auto problem = getTrackInputProblem (engineIndex);

            if (problem.isNotEmpty())
                lastError = problem;

            if (refusalReason.isEmpty())
                refusalReason = problem.isNotEmpty() ? problem : lastError;

            binding.armed = false;

            for (auto& other : tracks)
                if (other.armed && other.inputHardware == binding.inputHardware)
                    other.armed = false;

            armRefused = true;
            changed = true;
        }

        if (changed)
        {
            storeInputTrackModelInEdit();
            notifyChanged();
        }

        // A refused arm is a failed apply: the caller (the Inputs/Tracks panel)
        // surfaces `lastError` and rebuilds from the model, so the chip follows the
        // rolled-back state instead of the click.
        if (armRefused)
        {
            if (refusalReason.isNotEmpty())
                lastError = refusalReason;

            return false;
        }

        return true;
    }

    void Session::ensureMasterLimiterPlugin()
    {
        if (edit == nullptr)
            return;

        auto& list = edit->getMasterPluginList();

        // The Ptr must belong to the CURRENT Edit: after Open/New it can be stale
        // (edit.reset() in createOrOpenEdit). Validate against the live master list
        // every call, so a second Open/New never reuses a dead plugin (B1: UAF).
        if (masterLimiterPlugin != nullptr)
        {
            bool present = false;

            for (auto p : list.getPlugins())
                if (p == masterLimiterPlugin.get())
                {
                    present = true;
                    break;
                }

            if (! present)
                masterLimiterPlugin = nullptr;
        }

        if (masterLimiterPlugin != nullptr)
            return;

        for (auto p : list.getPlugins())
            if (p != nullptr && p->getPluginType() == MonitorLimiterPlugin::xmlTypeName)
            {
                masterLimiterPlugin = p;
                return;
            }

        // Migrate the old edit-state limiter settings (idMonitorLimiter) / defaults.
        bool enabled = true;
        float ceiling = MonitorLimiter::defaultCeilingDb;

        const auto limiterJson = juce::JSON::parse (
            edit->state.getProperty (idMonitorLimiter).toString());

        if (auto* object = limiterJson.getDynamicObject())
        {
            enabled = (bool) object->getProperty (juce::Identifier ("enabled"));
            ceiling = (float) (double) object->getProperty (juce::Identifier ("ceilingDb"));
        }

        if (auto plugin = edit->getPluginCache().createNewPlugin (
                MonitorLimiterPlugin::create (enabled, ceiling)))
        {
            // LAST in the master chain: [our master plugins] -> limiter.
            list.insertPlugin (plugin, -1, nullptr);

            // insertPlugin can silently reject (master-plugin limit / canBeAdded):
            // only accept it if it is actually in the list (B7).
            for (auto p : list.getPlugins())
                if (p != nullptr && p->getPluginType() == MonitorLimiterPlugin::xmlTypeName)
                {
                    masterLimiterPlugin = p;

                    if (auto* ml = dynamic_cast<MonitorLimiterPlugin*> (p))
                    {
                        ml->setLimiterEnabled (enabled);
                        ml->setCeilingDb (ceiling);
                    }

                    return;
                }

            lastError = "Could not add the monitor limiter to the master chain.";
            std::cerr << "[device] " << lastError.toStdString() << std::endl;
        }
    }

    void Session::storeMonitorLimiterState()
    {
        if (edit == nullptr || masterLimiterPlugin == nullptr)
            return;

        auto* object = new juce::DynamicObject();
        object->setProperty ("enabled", isMonitorLimiterEnabled());
        object->setProperty ("ceilingDb", (double) getMonitorLimiterCeilingDb());
        edit->state.setProperty (idMonitorLimiter, juce::JSON::toString (juce::var (object), true),
                                 nullptr);
    }

    void Session::loadMonitorLimiterState()
    {
        ensureMasterLimiterPlugin();
        ensureMasterLoudnessPlugin();
        ensureMasterAbPlugin();

        // Fail-closed reopen (P2-1a review follow-up): a persisted `idMasterMuted=true`
        // without the master-chain mute node would claim "muted" while the master audio
        // still passes (fail-open) — the mute is implemented by zeroing the master
        // buffer in `MonitorLimiterPlugin`, never by the volume plugin. If the node
        // could not be created (e.g. the master chain is at its plugin limit) drop the
        // mute state and report it instead.
        if (masterMuted && masterLimiterPlugin == nullptr)
        {
            masterMuted = false;
            storeMasterState();
            addStudioWarning ("warning: master mute could not be restored (the master "
                              "mute node could not be created); the session is unmuted");
        }

        syncMasterMuteToPlugin();
    }

    void Session::setMonitorLimiterEnabled (bool shouldEnable)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        ensureMasterLimiterPlugin();

        if (auto* ml = dynamic_cast<MonitorLimiterPlugin*> (masterLimiterPlugin.get()))
            ml->setLimiterEnabled (shouldEnable);

        storeMonitorLimiterState();
        notifyChanged();
    }

    bool Session::isMonitorLimiterEnabled() const noexcept
    {
        if (auto* ml = dynamic_cast<MonitorLimiterPlugin*> (masterLimiterPlugin.get()))
            return ml->isLimiterEnabled();

        return false;
    }

    void Session::setMonitorLimiterCeilingDb (float db)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return;
        ensureMasterLimiterPlugin();

        if (auto* ml = dynamic_cast<MonitorLimiterPlugin*> (masterLimiterPlugin.get()))
            ml->setCeilingDb (db);

        storeMonitorLimiterState();
        notifyChanged();
    }

    float Session::getMonitorLimiterCeilingDb() const noexcept
    {
        if (auto* ml = dynamic_cast<MonitorLimiterPlugin*> (masterLimiterPlugin.get()))
            return ml->getCeilingDb();

        return MonitorLimiter::defaultCeilingDb;
    }

    float Session::peekMonitorLimiterGainReductionDb() const
    {
        if (auto* ml = dynamic_cast<MonitorLimiterPlugin*> (masterLimiterPlugin.get()))
            return ml->peekGainReductionDb();

        return 0.0f;
    }

    //==============================================================================
    // Live master loudness meter (FR-MM-9 / FR-MST-1). The engine's te::LoudnessMeter
    // lives in a pass-through master plugin (protected from remove/bypass and
    // never part of the mix data). Readings are a lock-free snapshot polled on the
    // message thread; reset uses the meter's own requestReset().
    void Session::ensureMasterLoudnessPlugin()
    {
        if (edit == nullptr)
        {
            masterLoudnessPlugin = nullptr;
            return;
        }

        auto& list = edit->getMasterPluginList();

        if (masterLoudnessPlugin != nullptr)
        {
            bool present = false;

            for (auto p : list.getPlugins())
                if (p == masterLoudnessPlugin.get())
                {
                    present = true;
                    break;
                }

            if (! present)
                masterLoudnessPlugin = nullptr;
        }

        if (masterLoudnessPlugin != nullptr)
            return;

        for (auto p : list.getPlugins())
            if (p != nullptr && p->getPluginType() == LoudnessMeterPlugin::xmlTypeName)
            {
                masterLoudnessPlugin = p;
                return;
            }

        // NOT via PluginList::insertPlugin: that calls state.addChild with the
        // Edit's UndoManager, which would make the system insert an undoable user
        // step (undo/redo would remove/duplicate the meter). Add the state child
        // without undo and read the plugin back from the list.
        if (auto plugin = edit->getPluginCache().createNewPlugin (LoudnessMeterPlugin::create()))
        {
            plugin->removeFromParent();
            list.state.addChild (plugin->state, list.state.getNumChildren(), nullptr);

            for (auto p : list.getPlugins())
                if (p != nullptr && p->getPluginType() == LoudnessMeterPlugin::xmlTypeName)
                {
                    masterLoudnessPlugin = p;
                    return;
                }
        }

        masterLoudnessPlugin = nullptr;
    }

    //==============================================================================
    // Reference A/B monitor plugin (FR-AB-1..5; P4-3). A protected system insert in
    // the master chain AFTER the loudness meter and BEFORE the master volume node
    // (never mix data, never automatable/removable, bypassed in offline renders).
    // Fail-closed: a 16-plugin master chain opens without A/B (warning) and
    // `loadAbReference` refuses cleanly instead of corrupting the chain.
    void Session::ensureMasterAbPlugin()
    {
        if (edit == nullptr)
        {
            masterAbPlugin = nullptr;
            return;
        }

        auto& list = edit->getMasterPluginList();

        if (masterAbPlugin != nullptr)
        {
            bool present = false;

            for (auto p : list.getPlugins())
                if (p == masterAbPlugin.get())
                {
                    present = true;
                    break;
                }

            if (! present)
                masterAbPlugin = nullptr;
        }

        if (masterAbPlugin != nullptr)
            return;

        for (auto p : list.getPlugins())
            if (p != nullptr && p->getPluginType() == AbReferencePlugin::xmlTypeName)
            {
                masterAbPlugin = p;

                if (auto* ab = dynamic_cast<AbReferencePlugin*> (p))
                    ab->setMasterMuted (masterMuted);

                return;
            }

        // Fail-closed: never exceed the master-chain budget (an older project at 16
        // plugins opens without A/B; the rest of the chain is untouched).
        const int limit = edit->engine.getEngineBehaviour().getEditLimits().maxNumMasterPlugins;

        if (list.size() >= limit)
        {
            masterAbPlugin = nullptr;

            if (! abInstallWarningIssued)
            {
                abInstallWarningIssued = true;
                addStudioWarning ("warning: the reference A/B monitor could not be installed "
                                  "(the master chain is full); reference A/B is unavailable");
            }

            return;
        }

        // Same no-undo child add as the loudness meter: the system insert must not
        // create an undo step (undo/redo would remove/duplicate it).
        if (auto plugin = edit->getPluginCache().createNewPlugin (AbReferencePlugin::create()))
        {
            plugin->removeFromParent();
            list.state.addChild (plugin->state, list.state.getNumChildren(), nullptr);

            for (auto p : list.getPlugins())
                if (p != nullptr && p->getPluginType() == AbReferencePlugin::xmlTypeName)
                {
                    masterAbPlugin = p;

                    if (auto* ab = dynamic_cast<AbReferencePlugin*> (p))
                        ab->setMasterMuted (masterMuted);

                    return;
                }
        }

        masterAbPlugin = nullptr;
    }

    Session::MasterLoudnessReading Session::getMasterLoudness()
    {
        MasterLoudnessReading reading;

        if (edit == nullptr)
            return reading;

        // The meter plugin is inserted at session open (loadMonitorLimiterState),
        // never lazily from this getter (a getter must not mutate the Edit/undo).
        auto* plugin = dynamic_cast<LoudnessMeterPlugin*> (masterLoudnessPlugin.get());

        if (plugin == nullptr)
            return reading;

        const auto r = plugin->getReadings();
        reading.available = true;
        reading.integratedLufs = r.integratedLufs;
        reading.shortTermLufs = r.shortTermLufs;
        reading.momentaryLufs = r.momentaryLufs;
        reading.truePeakDb = r.truePeakDb;
        reading.loudnessRangeLu = r.loudnessRangeLu;
        reading.integratedValid = r.integratedValid;
        reading.shortTermValid = r.shortTermValid;
        reading.momentaryValid = r.momentaryValid;
        reading.loudnessRangeValid = r.loudnessRangeValid;
        return reading;
    }

    void Session::resetMasterLoudness()
    {
        if (edit == nullptr)
            return;

        if (auto* plugin = dynamic_cast<LoudnessMeterPlugin*> (masterLoudnessPlugin.get()))
            plugin->requestReset();
    }

    //==============================================================================
    // Reference A/B monitoring (FR-AB-1..5; P4-3). Transient monitoring state:
    // never persisted in the Edit/notes/recipe; the reference is read-only, never
    // copied and bypassed in every offline render.
    bool Session::loadAbReference (const juce::File& file, juce::String& error,
                                   ab_reference::AbSource source)
    {
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No session is open.";
            return false;
        }

        // Validate the new reference BEFORE touching any running measurement:
        // a bad path/corrupt WAV must not cancel an in-flight A/B measurement.
        juce::String infoError;
        auto info = ab_reference::loadAbReference (file, source, &infoError);

        if (! info.isValid())
        {
            error = lastError = infoError.isNotEmpty()
                                    ? infoError
                                    : juce::String ("Could not open the reference WAV.");
            return false;
        }

        ensureMasterAbPlugin();

        auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get());

        if (plugin == nullptr)
        {
            error = lastError = "The master chain is full: the reference A/B monitor "
                                "cannot be installed. Free a master plugin slot and try again.";
            return false;
        }

        if (abMeasurement != nullptr)
            cancelAbMeasurement();

        if (! plugin->loadReference (file, error))
        {
            lastError = error;
            return false;
        }

        plugin->setMasterMuted (masterMuted);

        abReference = info;
        abMonitorMode = ab_reference::AbMonitorMode::mix;
        abLastComparison.reset();
        ++abReferenceSerial;
        plugin->setMonitorMode (ab_reference::AbMonitorMode::mix);
        plugin->setSuspendedForRender (false);
        plugin->setLoudnessMatchDb (0.0, 0.0);
        clearLastError();
        return true;
    }

    void Session::clearAbReference()
    {
        if (abMeasurement != nullptr)
            cancelAbMeasurement();

        if (auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get()))
        {
            plugin->clearReference();
            plugin->setSuspendedForRender (false);
        }

        abReference.reset();
        abMonitorMode = ab_reference::AbMonitorMode::mix;
        abLastComparison.reset();
        ++abReferenceSerial;
    }

    bool Session::hasAbReference() const noexcept
    {
        if (! abReference.has_value() || ! abReference->isValid())
            return false;

        auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get());
        return plugin != nullptr && plugin->hasReference();
    }

    ab_reference::AbReferenceInfo Session::getAbReferenceInfo() const
    {
        if (! abReference.has_value())
            return ab_reference::AbReferenceInfo {};

        auto info = *abReference;
        auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get());

        if (plugin != nullptr && plugin->hasReferenceLoadError())
            info.error = "The reference WAV could not be opened by the loader "
                         "(the file may have been removed or corrupted after it was selected): "
                         + info.file.getFullPathName();

        return info;
    }

    bool Session::setAbMonitorMode (ab_reference::AbMonitorMode mode)
    {
        if (edit == nullptr)
            return false;

        auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get());

        if (plugin == nullptr)
            return false;

        if (mode == ab_reference::AbMonitorMode::reference && ! hasAbReference())
            return false;

        abMonitorMode = mode;
        plugin->setSuspendedForRender (false);
        plugin->setMonitorMode (mode);
        return true;
    }

    ab_reference::AbMonitorMode Session::getAbMonitorMode() const noexcept
    {
        if (! hasAbReference())
            return ab_reference::AbMonitorMode::mix;

        return abMonitorMode;
    }

    bool Session::toggleAbReference()
    {
        if (! hasAbReference())
            return false;

        return setAbMonitorMode (abMonitorMode == ab_reference::AbMonitorMode::mix
                                     ? ab_reference::AbMonitorMode::reference
                                     : ab_reference::AbMonitorMode::mix);
    }

    ab_reference::AbComparison Session::getAbComparison() const
    {
        return abLastComparison.has_value() ? *abLastComparison
                                            : ab_reference::AbComparison {};
    }

    ab_reference::AbReportSnapshot Session::getAbReportSnapshot (
        const ab_reference::AbEvaluationRange& range) const
    {
        if (! abReference.has_value() || ! abLastComparison.has_value())
            return {};

        const auto& comparison = *abLastComparison;

        if (! comparison.valid)
            return {};

        auto snapshot = ab_reference::buildAbReportSnapshot (*abReference, comparison);

        if (! snapshot.valid)
            return {};

        if (! std::isfinite (range.startSeconds) || ! std::isfinite (range.endSeconds))
            return {};

        // Explicit scope/span: the comparison must have been made over the same
        // span (within 1 ms) — otherwise there is no matching A/B for this export.
        // An explicitly finite empty range (end <= start) accepts the last
        // comparison as-is.
        if (range.endSeconds > range.startSeconds)
        {
            if (std::abs (range.startSeconds - comparison.evaluated.startSeconds) > 1.0e-3
                || std::abs (range.endSeconds - comparison.evaluated.endSeconds) > 1.0e-3)
                return {};

            if (! range.label.isEmpty())
                snapshot.evaluated.label = nfc::normalize (range.label);
        }
        else if (! range.label.isEmpty())
        {
            snapshot.evaluated.label = nfc::normalize (range.label);
        }

        return snapshot;
    }

    void Session::stopAbForRender()
    {
        abMonitorMode = ab_reference::AbMonitorMode::mix;

        if (auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get()))
        {
            plugin->setMonitorMode (ab_reference::AbMonitorMode::mix);
            plugin->setSuspendedForRender (true);
        }
    }

    void Session::clearAbForRender()
    {
        if (auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get()))
            plugin->setSuspendedForRender (false);
    }

    bool Session::isAbMeasuring() const noexcept
    {
        return abMeasurement != nullptr
               && ! abMeasurement->finished.load (std::memory_order_acquire)
               && ! abMeasurement->cancel.load (std::memory_order_acquire);
    }

    float Session::getAbMeasurementProgress() const noexcept
    {
        if (abMeasurement == nullptr)
            return 0.0f;

        return abMeasurement->progress.load (std::memory_order_acquire);
    }

    void Session::cancelAbMeasurement()
    {
        if (abMeasurement == nullptr)
            return;

        abMeasurement->cancel.store (true, std::memory_order_release);
        abMeasurement->cv.notify_all();

        if (abMeasurement->exportHandle != nullptr)
            abMeasurement->exportHandle->cancel();
    }

    void Session::shutdownAbMeasurement()
    {
        if (abMeasurement == nullptr)
            return;

        auto state = abMeasurement;
        state->sessionAlive.store (false, std::memory_order_release);
        state->shutdown.store (true, std::memory_order_release);
        state->cancel.store (true, std::memory_order_release);
        state->cv.notify_all();

        if (state->exportHandle != nullptr)
            state->exportHandle->cancel();

        if (state->worker.joinable())
            state->worker.join();

        // Destroying the handle on the message thread cancels/joins the WavExport
        // renderer and cleans its own `.part-*` temps.
        state->exportHandle.reset();

        if (state->tempWav.existsAsFile())
            state->tempWav.deleteFile();

        if (state->tempReport.existsAsFile())
            state->tempReport.deleteFile();

        // Note: shutdown runs on close/new/destructor replacement — the old Edit
        // is about to be destroyed, so restoring its playback context/master
        // volume would be wrong (the normal completion path restores state).
        abMeasurement.reset();
    }

    bool Session::rejectAbMeasurementMutation (const juce::String& action,
                                               juce::String* errorOut)
    {
        if (abMeasurement == nullptr)
            return false;

        const auto message = "Cannot " + action + " while an A/B measurement is running.";
        lastError = message;

        if (errorOut != nullptr)
            *errorOut = message;

        return true;
    }

    bool Session::isEditLockedByAbMeasurement() const noexcept
    {
        return abMeasurement != nullptr;
    }

    void Session::restoreAbMeasurementRenderState (AbMeasurementState& state)
    {
        if (! state.renderIsolated)
            return;

        state.renderIsolated = false;

        if (edit == nullptr || state.transportEdit != edit.get())
            return;

        // Same restore order as beginWavExport/finishWavExport: solo listening
        // aids back, A/B monitor restored, then the live playback context and
        // transport rebuilt.
        if (state.soloBypassLiftedForMeasurement)
            setSoloBypassForRender (state.soloBypassWasActive);

        if (auto* plugin = dynamic_cast<AbReferencePlugin*> (masterAbPlugin.get()))
        {
            plugin->setSuspendedForRender (false);

            if (hasAbReference() && state.abReferenceSerialBefore == abReferenceSerial)
            {
                abMonitorMode = state.abMonitorModeBefore;
                plugin->setMonitorMode (abMonitorMode);
            }
            else
            {
                abMonitorMode = ab_reference::AbMonitorMode::mix;
                plugin->setMonitorMode (ab_reference::AbMonitorMode::mix);
            }
        }
        else
        {
            abMonitorMode = ab_reference::AbMonitorMode::mix;
        }

        if (state.transportWasPlaying || state.transportWasRecording)
        {
            OfflineRenderTransportState ts;
            ts.edit = state.transportEdit;
            ts.contextWasAllocated = state.transportContextWasAllocated;
            ts.wasPlaying = state.transportWasPlaying;
            ts.wasRecording = state.transportWasRecording;
            ts.positionSeconds = state.transportPositionSeconds;
            restoreTransportAfterOfflineRender (ts);
        }
        else if (state.transportContextWasAllocated)
        {
            // Monitoring/graph context back without moving the stopped transport
            // or arming a deferred restart timer (no state/dirty side effects).
            edit->getTransport().ensureContextAllocated();
        }

        // Remove WavExport's metronome-suppression / render ephemeral traces from
        // the Edit state and restore the unsaved-changes flag (no observable
        // side effects from a measurement).
        auto click = edit->state.getChildWithName (te::IDs::CLICKTRACK);

        if (state.clickTrackExisted)
        {
            if (click.isValid())
            {
                if (state.clickTrackHadActiveProperty)
                    click.setProperty (te::IDs::active, state.clickTrackActiveBefore, nullptr);
                else
                    click.removeProperty (te::IDs::active, nullptr);
            }
        }
        else if (click.isValid())
        {
            edit->state.removeChild (click, nullptr);
        }

        auto transportChild = edit->state.getChildWithName (te::IDs::TRANSPORT);

        if (transportChild.isValid())
        {
            const juce::Identifier positionId ("position");

            if (state.transportHadPosition)
                transportChild.setProperty (positionId, state.transportPositionBefore, nullptr);
            else
                transportChild.removeProperty (positionId, nullptr);
        }

        if (state.editHadLastSignificantChange)
            edit->state.setProperty (te::IDs::lastSignificantChange,
                                     state.editLastSignificantChangeBefore, nullptr);
        else
            edit->state.removeProperty (te::IDs::lastSignificantChange, nullptr);

        if (! state.editDirtyBefore)
            edit->resetChangedStatus();
    }

    void Session::resetAbSessionStateForEditReplacement()
    {
        shutdownAbMeasurement();
        masterAbPlugin = nullptr;
        abInstallWarningIssued = false;
        abReference.reset();
        abMonitorMode = ab_reference::AbMonitorMode::mix;
        abLastComparison.reset();
        ++abReferenceSerial;
    }

    bool Session::startAbMeasurement (double startSeconds, double endSeconds,
                                      juce::String& error,
                                      std::function<void (bool ok, const juce::String& err)> done)
    {
        error.clear();

        if (edit == nullptr)
        {
            error = lastError = "No session is open.";
            return false;
        }

        if (! hasAbReference() || ! abReference.has_value())
        {
            error = lastError = "No reference is loaded.";
            return false;
        }

        if (abMeasurement != nullptr)
        {
            error = lastError = "An A/B measurement is already running.";
            return false;
        }

        if (masterMuted)
        {
            // The temp mix render runs through the master chain; the mute node
            // zeroes it even offline, so a measurement would only measure silence.
            error = lastError = "The master is muted: unmute it before an A/B measurement.";
            return false;
        }

        if (! std::isfinite (startSeconds) || ! std::isfinite (endSeconds)
            || startSeconds < 0.0 || endSeconds <= startSeconds)
        {
            error = lastError = "The evaluation range is invalid: end must be greater than start.";
            return false;
        }

        const double sessionLength = edit->getLength().inSeconds();
        const double effectiveEnd = sessionLength > 0.0 ? juce::jmin (endSeconds, sessionLength)
                                                         : endSeconds;

        if (effectiveEnd <= startSeconds)
        {
            error = lastError = "The evaluation range is outside the session.";
            return false;
        }

        auto& deviceManager = edit->engine.getDeviceManager();
        auto sampleRate = deviceManager.getSampleRate();

        if (deviceManager.deviceManager.getCurrentAudioDevice() == nullptr
            || sampleRate <= 0.0)
            sampleRate = AudioEngine::defaultSampleRate;

        // M2 (option A): the mix temp render is measured WITH the live static
        // master volume/pan (no live parameter is touched); the reference is
        // measured through the exact same static master transform, so the
        // comparison is post-master on both sides and the matched gain (applied
        // pre-master in the monitor plugin) equalises the monitored output.
        // Master volume/pan automation makes that equivalence impossible: refuse
        // BEFORE any mutation (no undo/state/dirty/parameter changes on refusal).
        float referenceGainL = 1.0f;
        float referenceGainR = 1.0f;

        if (auto mv = edit->getMasterVolumePlugin())
        {
            const bool volCurve = mv->volParam != nullptr && mv->volParam->hasAutomationPoints();
            const bool panCurve = mv->panParam != nullptr && mv->panParam->hasAutomationPoints();
            const bool masterAutomationMode = automationModeFor (AutomationScope::master, -1)
                                              != AutomationMode::read;
            const bool masterRecording = isMasterAutomationRecording();
            const bool volPoints = ! getMasterAutomation (AutomationParameter::Volume).empty();
            const bool panPoints = ! getMasterAutomation (AutomationParameter::Pan).empty();

            if (volCurve || panCurve || masterAutomationMode || masterRecording
                || volPoints || panPoints)
            {
                error = lastError = "Disable master volume/pan automation before an A/B measurement.";
                return false;
            }

            if (mv->isEnabled())
            {
                const float sliderPos = mv->volParam != nullptr
                                            ? mv->volParam->getCurrentValue()
                                            : te::decibelsToVolumeFaderPosition (0.0f);
                const float pan = mv->panParam != nullptr
                                      ? mv->panParam->getCurrentValue()
                                      : 0.0f;
                te::getGainsFromVolumeFaderPositionAndPan (sliderPos, pan, mv->getPanLaw(),
                                                           referenceGainL, referenceGainR);
            }
        }

        const auto tempWav = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("raw-radio-studio-ab-" + juce::Uuid().toString()
                                                + ".wav");

        auto state = std::make_shared<AbMeasurementState>();

        if (edit != nullptr)
        {
            const auto click = edit->state.getChildWithName (te::IDs::CLICKTRACK);
            state->clickTrackExisted = click.isValid();

            if (click.isValid())
            {
                state->clickTrackHadActiveProperty = click.hasProperty (te::IDs::active);
                state->clickTrackActiveBefore = click.getProperty (te::IDs::active);
            }

            const auto transportChild = edit->state.getChildWithName (te::IDs::TRANSPORT);
            state->transportHadPosition = transportChild.isValid()
                                          && transportChild.hasProperty (juce::Identifier ("position"));
            state->transportPositionBefore = transportChild.isValid()
                                                 ? transportChild.getProperty (juce::Identifier ("position"))
                                                 : juce::var {};

            state->editHadLastSignificantChange = edit->state.hasProperty (te::IDs::lastSignificantChange);
            state->editLastSignificantChangeBefore = edit->state.getProperty (te::IDs::lastSignificantChange);
            state->editDirtyBefore = edit->hasChangedSinceSaved();
        }
        state->referenceFile = abReference->file;
        state->startSeconds = startSeconds;
        state->endSeconds = effectiveEnd;
        state->sessionRate = sampleRate;
        state->referenceSerial = abReferenceSerial;
        state->tempWav = tempWav;
        state->tempReport = WavExport::reportFileFor (tempWav);

        WavExportRange range;
        range.startSeconds = startSeconds;
        range.endSeconds = effectiveEnd;

        // M1: the same offline-render isolation contract as
        // MainComponent::beginWavExport / RegionExport::exportPlanned. The temp
        // render frees the live playback context, honours Solo and bypassed
        // monitoring FX unless we lift them here; every exit path restores them.
        {
            const auto transportState = captureTransportForOfflineRender();
            state->transportEdit = transportState.edit;
            state->transportContextWasAllocated = transportState.contextWasAllocated;
            state->transportWasPlaying = transportState.wasPlaying;
            state->transportWasRecording = transportState.wasRecording;
            state->transportPositionSeconds = transportState.positionSeconds;
            state->soloBypassWasActive = soloBypassForRender;
            state->soloBypassLiftedForMeasurement = (! soloBypassForRender && hasSoloedTrack());
            state->abMonitorModeBefore = abMonitorMode;
            state->abReferenceSerialBefore = abReferenceSerial;
            state->renderIsolated = true;

            clearCueMixListening();
            clearMonitoringBypass();
            stopAbForRender();

            if (state->soloBypassLiftedForMeasurement)
                setSoloBypassForRender (true);
        }

        // Plain render (no LUFS normalisation) into the OS temp directory — never
        // studio/Renders, never a deliverable. The monitor limiter/A/B bypass in
        // offline render; master plugins stay on (deliverable path).
        state->exportHandle = WavExport::start (
            *edit, tempWav,
            [state] (bool ok, juce::File, juce::String renderError)
            {
                {
                    const std::lock_guard<std::mutex> lock (state->mutex);
                    state->renderFinished = true;
                    state->renderOk = ok;
                    state->renderError = renderError;
                }

                state->cv.notify_all();
            },
            /*suppressMetronome*/ true, range, WavExportMastering {});

        if (state->exportHandle == nullptr)
        {
            if (tempWav.existsAsFile())
                tempWav.deleteFile();

            if (state->tempReport.existsAsFile())
                state->tempReport.deleteFile();

            restoreAbMeasurementRenderState (*state);
            error = lastError = "Could not start the offline mix render.";
            return false;
        }

        abMeasurement = state;
        clearLastError();

        const auto fileName = state->referenceFile;
        const auto rate = sampleRate;
        const auto effectiveStart = startSeconds;
        const auto effectiveEndCopy = effectiveEnd;
        const auto refGainL = referenceGainL;
        const auto refGainR = referenceGainR;

        state->worker = std::thread ([this, state, done, fileName, rate, effectiveStart,
                                      effectiveEndCopy, refGainL, refGainR]()
        {
            const auto shouldCancel = [state]
            {
                return state->cancel.load (std::memory_order_acquire)
                       || state->shutdown.load (std::memory_order_acquire);
            };

            const auto postFinish = [this, state, done] (bool ok, const juce::String& message,
                                                         ab_reference::AbComparison comparison,
                                                         bool hasComparison)
            {
                juce::MessageManager::callAsync (
                    [this, state, done, ok, message, comparison, hasComparison]
                    {
                        if (! state->sessionAlive.load (std::memory_order_acquire))
                            return;

                        // Destroy the WavExport handle on the message thread (joins
                        // the renderer and removes its own temp files).
                        if (state->exportHandle != nullptr)
                        {
                            state->exportHandle->cancel();
                            state->exportHandle.reset();
                        }

                        if (state->tempWav.existsAsFile())
                            state->tempWav.deleteFile();

                        if (state->tempReport.existsAsFile())
                            state->tempReport.deleteFile();

                        const bool sameReference = state->referenceSerial == abReferenceSerial;
                        const bool isCurrent = abMeasurement == state;
                        bool finalOk = ok;
                        juce::String finalMessage = message;

                        if (finalOk && ! sameReference)
                        {
                            finalOk = false;
                            finalMessage = "The reference changed during the measurement.";
                        }

                        // Unlock the Edit before restoring render state (the
                        // restore may resume playback / flush an automation pass).
                        if (isCurrent)
                            abMeasurement.reset();

                        restoreAbMeasurementRenderState (*state);

                        if (finalOk && hasComparison && isCurrent)
                        {
                            abLastComparison = comparison;

                            if (auto* plugin = dynamic_cast<AbReferencePlugin*> (
                                    masterAbPlugin.get()))
                            {
                                double mixGainDb = 0.0;
                                double refGainDb = 0.0;

                                if (comparison.valid)
                                {
                                    // Attenuation-only matching of the louder side.
                                    if (comparison.deltaLufs > 0.0)
                                        mixGainDb = comparison.matchedGainDb;
                                    else if (comparison.deltaLufs < 0.0)
                                        refGainDb = comparison.matchedGainDb;
                                }

                                plugin->setLoudnessMatchDb (mixGainDb, refGainDb);
                            }
                        }

                        state->finished.store (true, std::memory_order_release);

                        if (state->worker.joinable())
                            state->worker.join();

                        if (done)
                            done (finalOk, finalMessage);
                    });
            };

            state->progress.store (0.05f, std::memory_order_release);

            const auto refOutcome = measureReferenceSpan (
                fileName, effectiveStart, effectiveEndCopy, rate, refGainL, refGainR,
                [state] (float progress)
                {
                    state->progress.store (0.05f + 0.45f * progress,
                                           std::memory_order_release);
                },
                shouldCancel);

            if (refOutcome.cancelled || shouldCancel())
            {
                postFinish (false, "Cancelled", {}, false);
                return;
            }

            if (! refOutcome.measurements.valid)
            {
                postFinish (false,
                            refOutcome.error.isNotEmpty()
                                ? refOutcome.error
                                : juce::String ("Could not measure the reference."),
                            {}, false);
                return;
            }

            state->referenceMeasured = refOutcome.measurements;

            // Wait for the offline mix render (its completion arrives on the
            // message thread and wakes us).
            {
                std::unique_lock<std::mutex> lock (state->mutex);
                state->cv.wait (lock, [state]
                {
                    return state->renderFinished
                           || state->cancel.load (std::memory_order_acquire)
                           || state->shutdown.load (std::memory_order_acquire);
                });

                if (shouldCancel())
                {
                    lock.unlock();
                    postFinish (false, "Cancelled", {}, false);
                    return;
                }

                if (! state->renderOk)
                {
                    auto renderError = state->renderError;
                    lock.unlock();
                    postFinish (false,
                                renderError.isNotEmpty()
                                    ? renderError
                                    : juce::String ("The offline mix render failed."),
                                {}, false);
                    return;
                }
            }

            state->progress.store (0.75f, std::memory_order_release);

            if (shouldCancel())
            {
                postFinish (false, "Cancelled", {}, false);
                return;
            }

            if (! state->tempWav.existsAsFile())
            {
                postFinish (false, "The offline render produced no file.", {}, false);
                return;
            }

            const auto measuredMix = WavExport::measureFile (state->tempWav);

            if (shouldCancel())
            {
                postFinish (false, "Cancelled", {}, false);
                return;
            }

            ab_reference::AbMeasurements mixMeasured;
            mixMeasured.integratedLufs = measuredMix.integratedLufs;
            mixMeasured.truePeakDb = measuredMix.truePeakDb;
            mixMeasured.valid = measuredMix.valid
                                && std::isfinite (measuredMix.integratedLufs)
                                && std::isfinite (measuredMix.truePeakDb)
                                && (measuredMix.integratedLufs > -99.0f
                                    || measuredMix.truePeakDb > -99.0f);

            if (! mixMeasured.valid)
            {
                postFinish (false,
                            measuredMix.error.isNotEmpty()
                                ? measuredMix.error
                                : juce::String ("Could not measure the mix over the evaluated span."),
                            {}, false);
                return;
            }

            state->progress.store (0.95f, std::memory_order_release);

            ab_reference::AbEvaluationRange evaluated;
            evaluated.startSeconds = effectiveStart;
            evaluated.endSeconds = effectiveEndCopy;

            const auto comparison = ab_reference::computeAbComparison (
                mixMeasured, state->referenceMeasured, evaluated);

            if (! comparison.valid)
            {
                postFinish (false, "The A/B comparison could not be computed.", {}, false);
                return;
            }

            state->progress.store (1.0f, std::memory_order_release);
            postFinish (true, {}, comparison, true);
        });

        return true;
    }

   #if RRS_STUDIO_TEST_HOOKS
    bool Session::hasTrackMeterClientForTests (int trackIndex) const noexcept
    {
        return juce::isPositiveAndBelow (trackIndex, (int) trackMeters.size())
               && trackMeters[(size_t) trackIndex] != nullptr
               && trackMeters[(size_t) trackIndex]->measurer != nullptr;
    }

    bool Session::hasMasterMeterClientForTests() const noexcept
    {
        return masterMeter != nullptr && masterMeter->measurer != nullptr;
    }

    void Session::setConcertBuildFailForTests (bool shouldFail)
    {
        concert_build_test_hooks::failFlag().store (shouldFail, std::memory_order_release);
    }

    void Session::clearConcertBuildFailForTests()
    {
        concert_build_test_hooks::failFlag().store (false, std::memory_order_release);
    }

    void Session::setAbMeasurementTestDelayMsForTests (int totalDelayMs)
    {
        const std::lock_guard<std::mutex> lock (ab_test_hooks::mutex());
        ab_test_hooks::delayMs() = juce::jmax (0, totalDelayMs);
    }

    void Session::clearAbMeasurementTestHooksForTests()
    {
        const std::lock_guard<std::mutex> lock (ab_test_hooks::mutex());
        ab_test_hooks::delayMs() = 0;
    }
   #endif

    //==============================================================================
    tracktion::Plugin* Session::findGainStagePlugin (int trackIndex, int stage) const
    {
        auto* track = getTrack (trackIndex);

        if (track == nullptr)
            return nullptr;

        for (auto p : track->pluginList.getPlugins())
            if (auto* gs = dynamic_cast<TrackGainStagePlugin*> (p))
                if (gs->getStage() == stage)
                    return gs;

        return nullptr;
    }

    void Session::ensureTrackGainStagePlugins()
    {
        if (edit == nullptr || isRecording() || isConcertRecordingSession()
            || edit->isRendering() || ensuringGainStage)
            return;

        struct Guard { bool& b; explicit Guard (bool& v) : b (v) { b = true; } ~Guard() { b = false; } }
            guard (ensuringGainStage);

        const auto tracks = te::getAudioTracks (*edit);

        for (int index = 0; index < tracks.size(); ++index)
        {
            auto* track = tracks[index];

            if (track == nullptr || isMidiTrack (*track))
                continue;

            auto& list = track->pluginList;

            // pre-FX tap FIRST
            if (findGainStagePlugin (index, 0) == nullptr)
                if (auto plugin = edit->getPluginCache().createNewPlugin (
                        TrackGainStagePlugin::create (0)))
                    list.insertPlugin (plugin, 0, nullptr);

            // post-fader tap LAST
            if (findGainStagePlugin (index, 2) == nullptr)
                if (auto plugin = edit->getPluginCache().createNewPlugin (
                        TrackGainStagePlugin::create (2)))
                    list.insertPlugin (plugin, list.size(), nullptr);

            // post-FX makeup just BEFORE the volume/fader (VCA fallback: before the
            // fader tap if there is no volume plugin). NOTE: this only INSERTS the
            // missing taps; it does not reposition existing ones (Tracktion's
            // PluginList has no move API). User FX is kept in the zone by
            // `insertPlugin`'s clamp.
            if (findGainStagePlugin (index, 1) == nullptr)
                if (auto plugin = edit->getPluginCache().createNewPlugin (
                        TrackGainStagePlugin::create (1)))
                {
                    int insertAt = list.size();

                    if (auto* vol = track->getVolumePlugin())
                    {
                        const auto volIndex = list.indexOf (vol);

                        if (volIndex >= 0)
                            insertAt = volIndex;
                    }
                    else if (auto* fader = findGainStagePlugin (index, 2))
                    {
                        const auto faderIndex = list.indexOf (fader);

                        if (faderIndex >= 0)
                            insertAt = faderIndex;
                    }

                    list.insertPlugin (plugin, insertAt, nullptr);
                }
        }
    }

    float Session::getTrackMakeupDb (int trackIndex) const
    {
        if (auto* p = dynamic_cast<TrackGainStagePlugin*> (findGainStagePlugin (trackIndex, 1)))
            return p->getMakeupDb();

        return 0.0f;
    }

    void Session::setTrackMakeupDb (int trackIndex, float db)
    {
        if (rejectAbMeasurementMutation ("modify the session", nullptr))
            return;
        ensureTrackGainStagePlugins();

        if (auto* p = dynamic_cast<TrackGainStagePlugin*> (findGainStagePlugin (trackIndex, 1)))
        {
            p->setMakeupDb (db);
            notifyChanged();
        }
    }

    int Session::engineIndexForModelTrack (int modelIndex) const
    {
        if (edit == nullptr)
            return -1;

        const auto* binding = inputTrackModel.findTrack (modelIndex);

        if (binding == nullptr)
            return -1;

        // Identity first: robust to model/engine order differences (model insert
        // after -> engine append) and to a track that left `inputTrackIndices()`
        // (input -> MIDI).
        if (binding->engineItemID.isNotEmpty())
            for (int i = 0; i < getNumAudioTracks(); ++i)
                if (auto* track = getTrack (i))
                    if (track->itemID.toString() == binding->engineItemID)
                        return i;

        // Before the first apply a model track has no engineItemID yet: positional
        // fallback (the previous behaviour).
        const auto indices = inputTrackIndices();

        if (modelIndex < 1 || modelIndex > indices.size())
            return -1;

        return indices[modelIndex - 1];
    }

    Session::GainStageMeters Session::getGainStageMeters (int trackIndex) const
    {
        GainStageMeters m;

        if (auto* pre = dynamic_cast<TrackGainStagePlugin*> (findGainStagePlugin (trackIndex, 0)))
        {
            m.preFxAvailable = true;
            m.preFxPeakDb = pre->peekOutputPeakDb();
            m.preFxRmsDb = pre->peekOutputRmsDb();
        }

        if (auto* post = dynamic_cast<TrackGainStagePlugin*> (findGainStagePlugin (trackIndex, 1)))
        {
            m.postFxAvailable = true;
            m.makeupDb = post->getMakeupDb();
            m.postFxPeakDb = post->peekOutputPeakDb();
            m.postFxRmsDb = post->peekOutputRmsDb();
        }

        if (auto* fader = dynamic_cast<TrackGainStagePlugin*> (findGainStagePlugin (trackIndex, 2)))
        {
            m.postFaderAvailable = true;
            m.postFaderPeakDb = fader->peekOutputPeakDb();
            m.postFaderRmsDb = fader->peekOutputRmsDb();
        }

        return m;
    }

    bool Session::isMonitorFeedbackRisk() const
    {
        const auto input = audio.getCurrentInputDeviceName();
        const auto output = audio.getCurrentOutputDeviceName();
        return input.isNotEmpty() && input == output;
    }

    void Session::refreshInputTrimGains()
    {
        for (int hw = 1; hw <= InputLevels::maxChannels; ++hw)
        {
            const auto* input = inputTrackModel.findInput (hw);
            const auto db = input != nullptr ? input->trimDb : 0.0f;
            inputTrimGain[hw - 1].store (juce::Decibels::decibelsToGain (db, -60.0f),
                                         std::memory_order_relaxed);
        }
    }

    bool Session::setInputTrimDb (int hardwareInput, float db, bool confirmPositive, bool persist)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        // SAFETY (P0): a positive input trim raises the monitor level too. Above
        // 0 dB it needs an explicit confirmation from the user.
        if (db > 0.01f && ! confirmPositive)
            return false;

        if (! inputTrackModel.setInputTrimDb (hardwareInput, db))
            return false;

        refreshInputTrimGains();

        // Tracktion's input gain is applied to the device buffer BEFORE the record
        // tap and the monitor bus, so one value covers recording and monitoring.
        for (auto& binding : inputTrackModel.getTracks())
            if (binding.inputHardware == hardwareInput && binding.engineItemID.isNotEmpty())
                for (int index = 0; index < getNumAudioTracks(); ++index)
                    if (auto* track = getTrack (index))
                        if (track->itemID.toString() == binding.engineItemID)
                        {
                            setTrackInputGainDb (index, db, false);
                            break;
                        }

        // Apply to the LIVE device(s) too. Tracktion re-reads `inputGainDb` every
        // callback and multiplies the input buffer BEFORE the record tap, so this
        // changes the NEXT blocks even mid-take — no `setMonitorMode` / context
        // rebuild, so the take is not lost (owner: trim during a take did nothing).
        if (hardwareInput > 0)
            applyInputTrimToChannel (juce::jlimit (0, 31, hardwareInput - 1), 1, db);

        storeInputTrackModelInEdit();

        // Persisting rewrites the whole `.tracktionedit`; doing that on every
        // fader tick while a take rolls is needless I/O and can stutter the UI.
        // The value lives in the edit state and is saved on stop / next save.
        if (persist && ! isRecording())
            save();

        notifyChanged();
        return true;
    }

    void Session::syncModelArmsToEngine()
    {
        if (edit == nullptr || isConcertRecordingSession())
            return;

        std::map<int, int> armedTargetByInput;

        for (auto& binding : inputTrackModel.getTracks())
            if (binding.armed && binding.inputHardware > 0)
                armedTargetByInput.emplace (binding.inputHardware, binding.index);

        bool armRefused = false;

        for (auto& binding : inputTrackModel.getTracks())
        {
            if (binding.engineItemID.isEmpty())
                continue;

            auto engineIndex = -1;

            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->itemID.toString() == binding.engineItemID)
                    {
                        engineIndex = index;
                        break;
                    }

            if (engineIndex < 0)
                continue;

            bool shouldArm = binding.armed;

            if (shouldArm && binding.inputHardware > 0)
                if (auto found = armedTargetByInput.find (binding.inputHardware);
                    found != armedTargetByInput.end())
                    shouldArm = found->second == binding.index;

            if (isTrackArmed (engineIndex) == shouldArm)
                continue;

            if (setTrackArmed (engineIndex, shouldArm))
                continue;

            if (! shouldArm)
                continue;

            // Same rule as `applyInputTrackModelToEngine` (bug B): a refusal that a
            // real input device explains is permanent, so the model must not keep
            // claiming an arm that records nothing. A closed device or an empty
            // wave-input list is "not yet", never a refusal — the next pass retries.
            if (audio.getNumActiveInputChannels() <= 0
                || edit->getAllInputDevices().isEmpty())
                continue;

            const auto problem = getTrackInputProblem (engineIndex);

            if (problem.isNotEmpty())
                lastError = problem;

            binding.armed = false;

            for (auto& other : inputTrackModel.getTracks())
                if (other.armed && other.inputHardware == binding.inputHardware)
                    other.armed = false;

            armRefused = true;
        }

        if (armRefused)
        {
            storeInputTrackModelInEdit();
            notifyChanged();
        }
    }

    juce::Array<int> Session::syncModelWithEngineInputTracks()
    {
        juce::Array<int> unmatched;

        if (edit == nullptr || isConcertRecordingSession())
            return unmatched;

        // Identity binding: the ONLY binding we trust for "represented" here. The
        // ordinal fallback in `modelBindingForEngineTrack` can falsely pair an
        // armed engine track with an unrelated model track (the wrong-channel bug),
        // so reconciliation matches by itemID or hardware channel instead.
        auto hasIdentityBinding = [this] (const tracktion::AudioTrack& track)
        {
            for (auto& binding : inputTrackModel.getTracks())
                if (binding.engineItemID.isNotEmpty()
                    && binding.engineItemID == track.itemID.toString())
                    return true;

            return false;
        };

        bool changed = false;
        juce::Array<int> newInputs;   // FR-RTM-16: need their default REC cell
        juce::Array<int> newTracks;   // FR-RTM-5/16: need their default MAIN cell

        for (auto engineIndex : inputTrackIndices())
        {
            auto* track = getTrack (engineIndex);

            if (track == nullptr || hasIdentityBinding (*track))
                continue;

            const auto mapping = readTrackMapping (engineIndex);
            const int hardware = mapping.layout == InputLayout::None
                                     ? 0 : juce::jlimit (1, 32, mapping.firstChannel + 1);

            // 1) Adopt an UNBOUND model track on the same hardware channel (the
            //    engine->model bridge lost the itemID but the channel still
            //    matches); this never duplicates the owner's armed track.
            TrackBinding* target = nullptr;

            if (hardware > 0)
                for (auto& binding : inputTrackModel.getTracks())
                    if (binding.engineItemID.isEmpty() && binding.inputHardware == hardware)
                    {
                        target = &binding;
                        break;
                    }

            // 2) Adopt an unbound model track with no input at all.
            if (target == nullptr)
                for (auto& binding : inputTrackModel.getTracks())
                    if (binding.engineItemID.isEmpty() && binding.inputHardware == 0)
                    {
                        target = &binding;
                        break;
                    }

            // 3) Append a model track for this engine track.
            if (target == nullptr)
            {
                if (hardware > 0)
                {
                    if (auto* input = inputTrackModel.findInput (hardware))
                    {
                        if (! input->enabled)
                        {
                            input->enabled = true;
                            newInputs.addIfNotAlreadyThere (hardware);
                            changed = true;
                        }
                    }
                    else
                    {
                        InputSource source;
                        source.hardwareInput = hardware;
                        source.enabled = true;
                        source.role = "mic_" + juce::String (hardware);
                        auto inputs = inputTrackModel.getInputs();
                        inputs.push_back (source);
                        inputTrackModel.setInputs (inputs);
                        newInputs.addIfNotAlreadyThere (hardware);
                        changed = true;
                    }
                }

                const auto modelIndex = inputTrackModel.addTrack (hardware, track->getName());
                newTracks.add (modelIndex);
                target = inputTrackModel.findTrack (modelIndex);
            }

            if (target == nullptr)
            {
                unmatched.add (engineIndex + 1);
                continue;
            }

            target->engineItemID = track->itemID.toString();

            // Never turn OFF an arm the model already holds: a model track that is
            // armed but not yet applied to the engine (fresh session) would
            // otherwise be disarmed here, dropping the whole model path. Mirror an
            // engine arm in, but keep the model's intent.
            target->armed = target->armed || isTrackArmed (engineIndex);

            if (hardware > 0)
                target->inputHardware = hardware;

            if (target->name.isEmpty() && track->getName().isNotEmpty())
                target->name = track->getName();

            changed = true;
        }

        if (changed)
        {
            // FR-RTM-16 / FR-RTM-5: an input or track that just appeared gets its
            // default routing cell, so a track adopted from the engine is not silently
            // missing from the master sum and a new input is not missing from REC.
            bool routingChanged = false;

            for (int hw : newInputs)
                routingChanged = routingModel.ensureDefaultRecSend (hw) || routingChanged;

            for (int index : newTracks)
                if (index > 0)
                    routingChanged = routingModel.ensureDefaultMainSend (index) || routingChanged;

            if (routingChanged)
            {
                storeRoutingInEdit();
                refreshMonitorMix();
                writeRoutingAuditCopy();
            }

            storeInputTrackModelInEdit();
            notifyChanged();
        }

        return unmatched;
    }

    void Session::ensureInputChannelsOpen()
    {
        if (edit == nullptr || isConcertRecordingSession())
            return;

        // Owner bug (Mac + XR18): JUCE opens only its DEFAULT input channel count
        // (2 on CoreAudio) unless an explicit mask is requested, so device inputs
        // 14/15/16 never reach the callback — dead meters and the wrong channel
        // recorded. Open enough channels for every input the model references.
        const auto needed = input_device::highestReferencedChannel (inputTrackModel);

        // Headless/test engines drive hosted devices directly: never re-open.
        if (! audio.isUsingAudioDevices())
            return;

        if (needed <= 0)
        {
            if (lastLoggedInputChannels != -2)
            {
                lastLoggedInputChannels = -2;
                dbg ("ensureInputChannelsOpen: inputs="
                     + juce::String (audio.getNumActiveInputChannels())
                     + " modelNeedsInputs=0 (no action)");
            }

            return;
        }

        auto before = audio.getNumActiveInputChannels();

        // The GUI can come up with the physical input side closed (output-only
        // setup); the meters then have no buffers at all until Monitor opens the
        // inputs. Re-open with the current/persisted input device so metering and
        // recording work without monitoring.
        if (before <= 0)
        {
            auto input = audio.getCurrentInputDeviceName();

            if (input.isEmpty())
            {
                const auto names = audio.getInputDeviceNames();

                if (! names.isEmpty())
                    input = names[0];
            }

            if (input.isEmpty())
                return;

            // M7: a failed open retried at the 10 Hz timer storms the device and
            // logs. Throttle to one attempt per 2 s for the same device, and log
            // the failure only when the device name changes.
            const auto nowMs = juce::Time::getMillisecondCounterHiRes();

            if (input == failedInputOpenDevice && nowMs - lastInputOpenAttemptMs < 2000.0)
                return;

            lastInputOpenAttemptMs = nowMs;

            if (auto error = audio.applyInputDeviceSetup (input); error.isNotEmpty())
            {
                if (failedInputOpenDevice != input)
                    std::cerr << "[device] could not open input channels: "
                              << error.toStdString() << std::endl;

                failedInputOpenDevice = input;
                return;
            }

            failedInputOpenDevice.clear();
            before = audio.getNumActiveInputChannels();
        }

        const auto available = audio.getAvailableInputChannels();
        const auto target = input_device::inputChannelsToOpen (available, needed);

        bool reopened = false;

        // Widen to the explicit mask (channels beyond the stereo default). A no-op
        // when the exact set is already open, so this never storms every tick.
        if (target > 0 && before < target && target != failedInputChannelsTarget)
        {
            if (audio.openInputChannels (target).isNotEmpty())
                failedInputChannelsTarget = target;   // do not retry the same width
            else
            {
                reopened = true;
                failedInputChannelsTarget = -1;
            }
        }
        else if (before >= target)
        {
            failedInputChannelsTarget = -1;
        }

        const auto after = audio.getNumActiveInputChannels();

        if (lastLoggedInputChannels != after)
        {
            lastLoggedInputChannels = after;

            // One line per state change (start + every reopen). `reopened` already
            // logged N of M inside openInputChannels; avoid the duplicate here.
            if (! reopened)
                std::cerr << "[device] active input channels: " << after << " of "
                          << available << " (requested " << target << ")" << std::endl;

            dbg ("ensureInputChannelsOpen: inputs=" + juce::String (after)
                 + " needed=" + juce::String (needed)
                 + " available=" + juce::String (available)
                 + " modelNeedsInputs=1");
        }

        // Opening/re-opening the input side re-creates wave devices, and Tracktion
        // brings a new input device up monitoring ON. The routing MON bus is the only
        // monitoring path (owner decision 2026-12-10), so force it off again.
        enforceDeviceMonitorOff();
    }

    void Session::applyInputTrimToChannel (int firstChannel, int numChannels, float db)
    {
        auto& dm = audio.deviceManager();
        const auto numDevices = dm.getNumWaveInDevices();
        const auto channels = juce::jmax (1, numChannels);

        for (int i = 0; i < numDevices; ++i)
        {
            auto* device = dm.getWaveInDevice (i);

            if (device == nullptr)
                continue;

            bool carries = false;

            for (int c = 0; c < channels && ! carries; ++c)
                carries = device->getChannels().containsDeviceChannel (firstChannel + c);

            if (! carries)
                continue;

            const auto previous = device->getInputGainDb();
            device->setInputGainDb (db);

            if (guiDebugEnabled())
            {
                juce::String suffix;

                if (std::abs (previous - db) > 0.01f)
                    suffix = ", was " + juce::String (previous, 1);

                std::cerr << "[dbg] trim: applied " << juce::String (db, 1).toStdString()
                          << " dB to " << device->getName().toStdString()
                          << " (ch " << (firstChannel + 1) << suffix.toStdString() << ")"
                          << std::endl;
            }
        }
    }

    void Session::applyRecordTrimToDevices()
    {
        if (edit == nullptr)
            return;

        // The model's per-input trim first. It is the source of truth for the
        // channels it lists (model path, and any legacy track mirrored into it).
        for (auto& source : inputTrackModel.getInputs())
            if (source.enabled && source.hardwareInput > 0)
                applyInputTrimToChannel (juce::jlimit (0, 31, source.hardwareInput - 1),
                                         1, source.trimDb);

        // Legacy/engine track gains LAST: for an ordinary session the per-track
        // record gain is authoritative (the model may still hold the default 0 dB
        // on a channel whose track was trimmed on the mixer strip). In the model
        // path this is the same value `applyInputTrackModelToEngine` just set.
        for (int index = 0; index < getNumAudioTracks(); ++index)
        {
            auto* track = getTrack (index);

            if (track == nullptr || ! isInputTrack (*track))
                continue;

            const auto mapping = readTrackMapping (index);

            if (mapping.layout == InputLayout::None)
                continue;

            applyInputTrimToChannel (mapping.firstChannel,
                                     juce::jmax (1, mapping.numChannels),
                                     getTrackInputGainDb (index));
        }

        refreshInputTrimGains();
    }

    void Session::applyInputTrimToDevices()
    {
        for (auto& source : inputTrackModel.getInputs())
        {
            if (source.hardwareInput <= 0)
                continue;

            applyInputTrimToChannel (juce::jlimit (0, 31, source.hardwareInput - 1),
                                     1, source.trimDb);
        }

        refreshInputTrimGains();
    }

    void Session::syncDeviceMeters()
    {
        std::vector<tracktion::WaveInputDevice*> devices;
        auto& dm = audio.deviceManager();

        for (int i = 0; i < dm.getNumWaveInDevices(); ++i)
            if (auto* device = dm.getWaveInDevice (i))
                devices.push_back (device);

        // A rebuild can keep the SAME device pointers and only change the channel
        // configuration (e.g. 18 mono -> 9 stereo), or REMAP the same number of
        // channels onto different hardware slots. Both must re-attach, so the change
        // signature carries the full `indexInDevice` map per device, not a count
        // (review M7).
        std::vector<std::pair<tracktion::WaveInputDevice*, std::vector<int>>> signature;
        signature.reserve (devices.size());

        for (auto* device : devices)
        {
            const auto& channels = device->getChannels();
            const auto numChannels = channels.getNumChannels();

            std::vector<int> channelMap;
            channelMap.reserve ((size_t) juce::jmax (0, numChannels));

            for (int i = 0; i < numChannels; ++i)
                channelMap.push_back ((int) channels[i].indexInDevice);

            signature.emplace_back (device, std::move (channelMap));
        }

        if (signature == deviceMeterSignature)
            return;

        detachDeviceMeters();
        deviceMeterSignature = signature;

        for (size_t deviceIndex = 0; deviceIndex < devices.size(); ++deviceIndex)
        {
            auto* device = devices[deviceIndex];
            const auto& channels = device->getChannels();
            const auto numChannels = channels.getNumChannels();

            if (numChannels <= 0)
                continue;

            // EVERY channel of the device, not just `channels[0]`: a stereo-pair
            // device (`In 3 + 4`) is the engine's DEFAULT layout, so metering only
            // channel 0 left the second physical input permanently at -100 dB.
            auto meter = std::make_unique<DeviceMeterClient>();
            meter->measurer = juce::WeakReference<te::LevelMeasurer> (&device->levelMeasurer);
            meter->channels = signature[deviceIndex].second;   // exact map we compared

            meter->client.setNumChannelsUsed (numChannels);
            device->levelMeasurer.setMode (te::LevelMeasurer::peakMode);
            device->levelMeasurer.addClient (meter->client);
            deviceMeters.push_back (std::move (meter));
        }
    }

    void Session::detachDeviceMeters()
    {
        for (auto& meter : deviceMeters)
            if (meter != nullptr)
                if (auto* measurer = meter->measurer.get())
                    measurer->removeClient (meter->client);

        deviceMeters.clear();
        deviceMeterSignature.clear();
    }

    void Session::refreshDeviceMeters()
    {
        // Per hardware channel, the LOUDEST reading of every device that carries it
        // (the same channel can appear on two devices: a stereo pair and a split
        // mono one). A `max` here keeps a silent duplicate device from blanking the
        // slot the live one just filled.
        float levels[InputLevels::maxChannels] {};

        for (auto& meter : deviceMeters)
        {
            if (meter == nullptr)
                continue;

            const auto used = juce::jlimit (0, (int) meter->channels.size(),
                                            meter->client.getNumChannelsUsed());

            for (int i = 0; i < used; ++i)
            {
                const auto channel = meter->channels[(size_t) i];

                if (channel < 0 || channel >= InputLevels::maxChannels)
                    continue;

                const auto level = meter->client.getAndClearAudioLevel (i);
                const auto gain = juce::Decibels::decibelsToGain (level.dB, -100.0f);
                levels[channel] = juce::jmax (levels[channel], gain);
            }
        }

        // Slots no device covers read silence from this source; `peekInputMeter`
        // still takes the max with the raw tap, so a device that is disabled (no
        // destination, no arm) cannot blank a live hardware input.
        for (int ch = 0; ch < InputLevels::maxChannels; ++ch)
            deviceInputLevels.pushValue (ch, levels[ch]);
    }

    void Session::applyPendingMonitorChange()
    {
        if (! monitorApplyPending)
            return;

        monitorApplyPending = false;

        // Only the safety net is deferred: device monitoring is never the monitor
        // path (owner decision), so this is just an idempotent forced-off.
        enforceDeviceMonitorOff();
    }

    bool Session::renameInputTrack (int modelTrackIndex, const juce::String& name)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr)
        {
            lastError = "Open a session first.";
            return false;
        }

        auto* binding = inputTrackModel.findTrack (modelTrackIndex);
        const auto trimmed = name.trim();

        if (binding == nullptr)
        {
            lastError = "No such track.";
            return false;
        }

        if (trimmed.isEmpty())
        {
            lastError = "A track name cannot be empty.";
            return false;
        }

        // D1: ONLY the name. A model-set would re-derive identity (`engineItemID`, else
        // name+input), and a concert rail has no itemID — the rename would read as "track
        // removed + inserted", `remapTrackSources` would drop the channel's MON cells and
        // the session would be re-saved with a rebuilt monitor, even mid-take.
        binding->name = trimmed;
        storeInputTrackModelInEdit();

        if (isRecording())
        {
            // Never touch the engine mid-take: the label (and the take namer) follow after
            // the pass. The MODEL is already stored, so nothing is lost.
            pendingTrackRenames.push_back ({ modelTrackIndex, trimmed });
            notifyChanged();
            return true;
        }

        if (const auto engineIndex = engineIndexForModelTrack (modelTrackIndex); engineIndex >= 0)
            if (auto* track = getTrack (engineIndex))
                track->setName (trimmed);

        save();
        notifyChanged();
        return true;
    }

    void Session::applyPendingTrackRenames()
    {
        if (pendingTrackRenames.empty() || edit == nullptr || isRecording())
            return;

        for (auto& rename : pendingTrackRenames)
        {
            if (const auto engineIndex = engineIndexForModelTrack (rename.modelIndex);
                engineIndex >= 0)
                if (auto* track = getTrack (engineIndex))
                    track->setName (rename.name);
        }

        pendingTrackRenames.clear();
        notifyChanged();
    }

    int Session::createTrackFromInput (int afterTrackIndex, int hardwareInput)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return -1;
        if (edit == nullptr)
        {
            lastError = "Open a session first.";
            return -1;
        }

        if (isConcertChannelLocked())
        {
            lastError = concertguard::channelLockedMessage;
            return -1;
        }

        const auto modelIndex = inputTrackModel.addTrackAfter (afterTrackIndex, hardwareInput);

        if (modelIndex < 0)
        {
            lastError = "That input does not exist.";
            return -1;
        }

        // The model renumbered its tracks (the new one was inserted), so the routing
        // has to follow: shift the existing `MAIN`/`MON` send indices UP and give the
        // new track its default `MAIN` post-fader cell (FR-RTM-5/16). Without this a
        // middle insert silently re-pointed every send at the wrong track and left
        // the new track out of the master sum.
        const auto routingBefore = routingModel;
        routingModel.shiftAfterTrackInsertion (modelIndex);
        routingModel.ensureDefaultMainSend (modelIndex);
        storeRoutingInEdit();
        refreshMonitorMix();

        storeInputTrackModelInEdit();

        if (! applyInputTrackModelToEngine())
        {
            inputTrackModel.removeTrack (modelIndex);
            routingModel = routingBefore;
            storeRoutingInEdit();
            refreshMonitorMix();
            storeInputTrackModelInEdit();
            writeRoutingAuditCopy();
            notifyChanged();
            return -1;
        }

        storeInputTrackModelInEdit();
        writeRoutingAuditCopy();
        save();
        notifyChanged();
        return modelIndex;
    }

    bool Session::rebuildFromRecordingJson()
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr || editFile == juce::File())
        {
            lastError = "Open the concert project first.";
            return false;
        }

        // Concert layout: <root>/studio/<edit>, <root>/record.json + audiofiles/.
        auto root = editFile.getParentDirectory();

        if (root.getFileName() == "studio")
            root = root.getParentDirectory();

        if (! root.getChildFile ("record.json").existsAsFile())
        {
            lastError = "No record.json found in " + root.getFullPathName();
            return false;
        }

        // Backup BEFORE touching anything (owner requirement).
        const auto stamp = juce::Time::getCurrentTime().formatted ("%Y%m%d-%H%M%S");
        const auto backup = editFile.getSiblingFile (editFile.getFileName() + ".bak-" + stamp);

        if (editFile.existsAsFile() && ! editFile.copyFileTo (backup))
        {
            lastError = "Could not back the session up to " + backup.getFullPathName();
            return false;
        }

        const auto loaded = StudioProject::load (root);

        if (! loaded.success)
        {
            lastError = "record.json could not be loaded: " + loaded.error;
            return false;
        }

        if (! openConcertSession (*loaded.project))
            return false;

        lastError.clear();
        notifyChanged();
        return true;
    }

    bool Session::canStartModelRecording (juce::String& reason) const
    {
        reason.clear();

        const auto validation = inputTrackModel.validate();

        if (! validation.ok)
        {
            reason = validation.error;
            return false;
        }

        bool anyArmed = false;

        for (auto& track : inputTrackModel.getTracks())
            if (track.armed)
            {
                anyArmed = true;
                break;
            }

        if (! anyArmed)
        {
            reason = "Arm a track before recording.";
            return false;
        }

        if (edit == nullptr)
        {
            reason = "Open a session first.";
            return false;
        }

        if (audio.getNumActiveInputChannels() <= 0)
        {
            reason = "No input device is open. Choose one in the Device panel.";
            return false;
        }

        if (! isInputConfigured())
        {
            reason = "The input layout is still settling; try Record again in a moment.";
            return false;
        }

        // The engine is the last word: every armed model track must resolve to a
        // real input track, and at least ONE armed track per input must be the
        // engine's live record target (a duplicate armed track is served by a copy
        // of that take, never by a second engine target).
        auto engineIndexFor = [this] (const juce::String& itemID)
        {
            if (itemID.isEmpty())
                return -1;

            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->itemID.toString() == itemID)
                        return index;

            return -1;
        };

        std::set<int> inputsWithLiveTarget;

        for (auto& binding : inputTrackModel.getTracks())
        {
            if (! binding.armed)
                continue;

            const auto engineIndex = engineIndexFor (binding.engineItemID);

            if (engineIndex < 0)
            {
                reason = "Track " + juce::String (binding.index)
                       + " is armed but has no engine track.";
                return false;
            }

            if (isTrackArmed (engineIndex) && binding.inputHardware > 0)
                inputsWithLiveTarget.insert (binding.inputHardware);
        }

        for (auto& binding : inputTrackModel.getTracks())
        {
            if (! binding.armed)
                continue;

            if (binding.inputHardware > 0 && inputsWithLiveTarget.count (binding.inputHardware) > 0)
                continue;

            if (! isTrackArmed (engineIndexFor (binding.engineItemID)))
            {
                reason = "Track " + juce::String (binding.index)
                       + " is armed but the engine has no live input for it.";
                return false;
            }
        }

        return true;
    }

    bool Session::startModelTake()
    {
        if (! applyInputTrackModelToEngine())
            return false;

        // A track created/adopted just now drops `inputsConfigured`, and the timer
        // would normally catch up on its next tick. Try once synchronously so the
        // very first Record after adding an input works; when the engine is still
        // rebuilding its device list the take is refused with a clear message
        // instead of being silently discarded.
        if (! inputsConfigured)
        {
            // A mono split requested by the last mapping is an ASYNC device-list
            // rebuild: pump it once, then re-apply the layout.
            audio.deviceManager().dispatchPendingUpdates();
            configureTracks();
        }

        juce::String reason;

        if (! canStartModelRecording (reason))
        {
            lastError = reason;
            dbg ("record: model take refused: " + reason);
            return false;
        }

        pendingTakeFiles.clear();

        // Epic 8 phase 5c: punch prep BEFORE the roll — split the armed tracks'
        // existing clips at the EFFECTIVE window edges (B1: the muted window
        // starts at `max(in, resolvedStart)` — a cursor inside the window
        // records only `[cursor, out]`, muting from `in` would leave a silent
        // hole `[in, cursor)`) and mute the window piece (one undo step "Punch
        // in/out", one save). Then resolve the cursor: a cursor at/past
        // loopEnd + 0.1 rewinds to loopStart - 1.0 (the engine's own rewind,
        // done deterministically here). The dead zone was already refused in
        // `record()`.
        double punchRewindFrom = -1.0;

        if (isPunchInOutEnabled())
        {
            const auto range = getLoopRange();
            const auto cursor = getPositionSeconds();
            const auto resolved = punch::punchResolvedStart (cursor, range);

            preparePunchTracks (punch::effectivePunchWindow (cursor, range));

            if (std::abs (resolved - cursor) > 1.0e-6)
            {
                punchRewindFrom = cursor;
                setPositionSeconds (resolved);
            }
        }

        // Owner's monitor gate: the studio must not soft-monitor the inputs it is
        // recording (the performer hears himself through the desk). The recorded
        // file is unaffected - the gate only touches virtual monitor busses.
        beginMonitorGate();

        // Epic 8 phase 5c: a punch roll must NOT take the transient record-pass
        // mutes — the material outside the window (the pre-split outer parts)
        // stays audible; the window piece was muted by `preparePunchTracks()`.
        if (! isPunchInOutEnabled())
            beginRecordPassMutes();

        // LAST before the roll: device reloads (monitor mode / device-list rebuild)
        // reset the shared track-device properties, so the trim must be re-asserted
        // here for the recorded file to carry it.
        applyRecordTrimToDevices();

        edit->setCountInMode (countInMode);

        if (guiDebugEnabled())
        {
            juce::String info;

            for (int i = 0; i < getNumAudioTracks(); ++i)
            {
                auto* t = getTrack (i);

                if (t == nullptr || ! isInputTrack (*t))
                    continue;

                const auto m = readTrackMapping (i);
                info << " [" << i << " arm=" << (isTrackArmed (i) ? 1 : 0)
                     << " ch=" << m.firstChannel << " dev=" << getAppliedInputDeviceIndex (i) << "]";
            }

            dbg ("record: pre-roll" + info);
        }

        // Tracktion records from the CURRENT transport position: this is the
        // "record from the cursor" behaviour (nothing rewinds to 0 here).
        suspendAutomationWriteForRecording();
        edit->getTransport().record (false, false);

        if (! isRecording())
        {
            // Defect 1 (E8-5.0 probe): the engine refuses without an exception
            // (loop+punch, loop < 2 s, no playable context). Roll back everything
            // the pass opened (model flag, clip mutes, monitor gate, automation
            // write) and report the reason — never leave a phantom pass behind.
            modelTakeActive = false;
            endRecordPassMutes();
            endMonitorGate();
            applyPendingMonitorChange();

            if (automationWriteSuspendedForRecording)
                restoreAutomationWriteAfterRecording();

            // Refused after the prep: put the transport back where the cursor
            // was (the rewind must not stick) and undo the prep mutes — the
            // pass ended without a take over the window (B2).
            if (punchRewindFrom >= 0.0)
                setPositionSeconds (punchRewindFrom);

            finishPunchPrep (/*keepMutes*/ false);

            pendingTakeFiles.clear();
            lastError = describeEngineRecordRefusal();

            dbg ("record: model take refused by engine: " + lastError
                 + " recording=" + juce::String (isRecording() ? 1 : 0));
            return false;
        }

        ++recordSerial;
        modelTakeActive = true;

        dbg ("record: model take started serial=" + juce::String ((int) recordSerial)
             + " recording=" + juce::String (isRecording() ? 1 : 0));

        storeInputTrackModelInEdit();
        return true;
    }

    void Session::preparePunchTracks (looprange::LoopRange window)
    {
        punchPrepActive = false;
        punchPrepMutedClips.clear();
        punchPrepTakeSpans.clear();

        if (edit == nullptr || ! looprange::isUsable (window))
            return;

        std::vector<int> engineTracks;

        for (auto& binding : inputTrackModel.getTracks())
        {
            if (! binding.armed || binding.engineItemID.isEmpty())
                continue;

            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->itemID.toString() == binding.engineItemID)
                    {
                        engineTracks.push_back (index);
                        break;
                    }
        }

        if (engineTracks.empty())
            return;

        // Plan first over the UNMUTED clips only (already-muted clips need no
        // split/mute — a repeated roll on already prepared clips must not open
        // an empty transaction or save) so a no-op roll does nothing.
        struct TrackPlan
        {
            int engineIndex = -1;
            punch::Plan plan;
        };

        std::vector<TrackPlan> plans;

        for (const int engineIndex : engineTracks)
        {
            const auto clips = getClips (engineIndex);
            std::vector<punch::ClipSpan> spans;

            for (const auto& clip : clips)
                if (! clip.isMuted)
                    spans.push_back ({ clip.clipIndex, clip.startSeconds, clip.endSeconds });

            auto plan = punch::planPunchWindow (spans, window, minClipSeconds);

            // Only clips that still need a split or a mute count as work.
            if (! plan.splitTimes.empty() || ! plan.muteClipIndices.empty())
                plans.push_back ({ engineIndex, std::move (plan) });
        }

        if (plans.empty())
            return;

        // M5: open the "Punch in/out" transaction lazily — only when a change
        // actually lands (a no-op plan / failed inserts leave no empty step).
        bool transactionOpened = false;
        auto ensureTransaction = [&]
        {
            if (! transactionOpened)
            {
                edit->getUndoManager().beginNewTransaction ("Punch in/out");
                transactionOpened = true;
            }
        };

        bool changed = false;

        for (const auto& trackPlan : plans)
        {
            auto* engineTrack = getTrack (trackPlan.engineIndex);

            if (engineTrack == nullptr)
                continue;

            // M2: apply the per-clip plan (`splitPoints`) — one entry per clip
            // that spans a window edge; overlapping clips each have their own.
            // The input clip index stays valid (splits append copies), and a
            // clip's remaining right-hand piece is the copy of its previous cut.
            std::map<int, std::vector<double>> splitsByClip;

            for (const auto& split : trackPlan.plan.splitPoints)
                splitsByClip[split.clipIndex].push_back (split.time);

            for (auto& [clipIndex, times] : splitsByClip)
            {
                const auto clipsArray = engineTrack->getClips();

                if (clipIndex < 0 || clipIndex >= clipsArray.size())
                    continue;

                te::Clip::Ptr piece (clipsArray[clipIndex]);

                if (piece == nullptr || piece->isMuted())
                    continue;

                std::sort (times.begin(), times.end());

                for (const double t : times)
                {
                    const auto pos = piece->getPosition();
                    const auto start = pos.time.getStart().inSeconds();
                    const auto end = pos.time.getEnd().inSeconds();

                    if (! (t > start + minClipSeconds && t < end - minClipSeconds))
                        continue;

                    ensureTransaction();

                    if (auto* copy = te::insertClipCopy (*engineTrack,
                                                         te::ClipCopy::fromClip (*piece)
                                                             .withNewItemID (*edit)))
                    {
                        copy->setStart (te::TimePosition::fromSeconds (t), true, false);
                        piece->setEnd (te::TimePosition::fromSeconds (t), true);
                        changed = true;
                        piece = te::Clip::Ptr (copy);   // the remainder after `t`
                    }
                }
            }

            // Mute whatever now overlaps the open window (the middle piece(s)).
            // Pieces that only touch a boundary are left audible — the same
            // strict overlap rule the take capture uses. Track only the clips
            // THIS prep muted (user mutes are never touched), so the mutes can
            // be restored if the pass ends without a full take (B2/R1).
            for (auto* clip : engineTrack->getClips())
            {
                if (clip == nullptr || clip->isMuted())
                    continue;

                const auto pos = clip->getPosition();
                const punch::ClipSpan span { 0, pos.time.getStart().inSeconds(),
                                             pos.time.getEnd().inSeconds() };

                if (punch::clipOverlapsWindow (span, window))
                {
                    ensureTransaction();
                    clip->setMuted (true);
                    punchPrepMutedClips.push_back (clip);
                    changed = true;
                }
            }
        }

        if (! changed)
            return;

        if (! punchPrepMutedClips.empty())
        {
            punchPrepActive = true;
            punchPrepWindow = window;
            punchPrepTakeSpans.clear();
        }

        // One graph rebuild + one save, strictly BEFORE the roll (R6).
        commitStructural();
    }

    void Session::finishPunchPrep (bool keepMutes)
    {
        const bool wasActive = punchPrepActive;
        punchPrepActive = false;

        auto muted = std::move (punchPrepMutedClips);
        auto takes = std::move (punchPrepTakeSpans);
        punchPrepMutedClips.clear();
        punchPrepTakeSpans.clear();

        if (! wasActive || keepMutes || edit == nullptr)
            return;

        // B2/R1: the pass ended without a take FULLY covering the prep window —
        // restore ONLY the mutes this prep placed (user mutes were never tracked):
        //   * a tracked clip no take overlaps -> unmute it whole;
        //   * a tracked clip a take partially overlaps (manual/engine stop inside
        //     the window) -> split it at the take edges and unmute the uncovered
        //     piece(s); the covered piece stays muted so the take never duplicates
        //     the old audio (the engine's clip is `[in, stopPos]`, jlimit'ed to
        //     loopEnd — the tail `[stopPos, out]` would otherwise stay silent).
        // M4: the restore opens an EXPLICIT "Punch in/out" undo transaction so the
        // grouping is deterministic (one step even when the 350 ms JUCE timer
        // already flushed the prep transaction).
        bool transactionOpened = false;
        auto ensureTransaction = [&]
        {
            if (! transactionOpened)
            {
                edit->getUndoManager().beginNewTransaction ("Punch in/out");
                transactionOpened = true;
            }
        };

        auto spanOf = [] (const te::Clip& clip)
        {
            const auto pos = clip.getPosition();
            return punch::ClipSpan { 0, pos.time.getStart().inSeconds(),
                                     pos.time.getEnd().inSeconds() };
        };

        auto overlapsTake = [&takes] (double start, double end)
        {
            for (const auto& take : takes)
                if (take.end > start + 1.0e-6 && take.start < end - 1.0e-6)
                    return true;

            return false;
        };

        bool changed = false;

        for (auto& clipPtr : muted)
        {
            if (clipPtr == nullptr || ! clipPtr->isMuted())
                continue;

            auto* clip = clipPtr.get();
            auto* clipOwner = clip->getParent();

            if (clipOwner == nullptr)
                continue;

            const auto span = spanOf (*clip);

            if (! overlapsTake (span.start, span.end))
            {
                ensureTransaction();
                clip->setMuted (false);
                changed = true;
                continue;
            }

            std::vector<double> cuts;

            for (const auto& take : takes)
                for (const double t : { take.start, take.end })
                    if (t > span.start + minClipSeconds && t < span.end - minClipSeconds)
                        if (std::none_of (cuts.begin(), cuts.end(),
                                          [t] (double c) { return std::abs (c - t) <= 1.0e-6; }))
                            cuts.push_back (t);

            std::sort (cuts.begin(), cuts.end());

            std::vector<te::Clip::Ptr> pieces { te::Clip::Ptr (clip) };

            for (const double t : cuts)
            {
                te::Clip::Ptr target;

                for (auto& piece : pieces)
                {
                    if (piece == nullptr)
                        continue;

                    const auto ps = spanOf (*piece);

                    if (t > ps.start + minClipSeconds && t < ps.end - minClipSeconds)
                    {
                        target = piece;
                        break;
                    }
                }

                if (target == nullptr)
                    continue;

                ensureTransaction();

                if (auto* copy = te::insertClipCopy (*clipOwner,
                                                     te::ClipCopy::fromClip (*target)
                                                         .withNewItemID (*edit)))
                {
                    copy->setStart (te::TimePosition::fromSeconds (t), true, false);
                    target->setEnd (te::TimePosition::fromSeconds (t), true);
                    pieces.push_back (te::Clip::Ptr (copy));
                    changed = true;
                }
            }

            for (auto& piece : pieces)
            {
                if (piece == nullptr || ! piece->isMuted())
                    continue;

                const auto ps = spanOf (*piece);

                if (overlapsTake (ps.start, ps.end))
                    continue;   // covered by the take: stays muted

                ensureTransaction();
                piece->setMuted (false);
                changed = true;
            }
        }

        if (changed)
            commitStructural();
    }

    void Session::pollPunchRecording()
    {
        if (edit == nullptr || ! isPunchInOutEnabled() || ! isRecording() || edit->isRendering())
            return;

        const auto range = getLoopRange();

        if (! punch::punchWindowUsable (range, punch::minWindowSeconds))
            return;

        // The live playhead: the transport position CachedValue is refreshed by
        // Tracktion's own timer and can lag a tick behind the audio.
        auto position = getPositionSeconds();

        if (auto* epc = edit->getTransport().getCurrentPlaybackContext())
            position = epc->getUnloopedPosition().inSeconds();

        if (! punch::shouldAutoStopPunchRecording (true, true, false, position, range))
            return;

        dbg ("punch: auto-stop at punch-out pos=" + juce::String (position, 3));
        stop();
    }

    void Session::pollModelRecording()
    {
        if (edit == nullptr)
            return;

        // Defect 2 (E8-5.0 probe): an engine-side stop (a `looping` change ->
        // `stopIfRecording`, a seek, a `stopRecording`) ends `isRecording()` without
        // calling `Session::stop()`. The pass state (clip mutes, monitor gate,
        // suspended automation write, pending take capture) must still be torn down
        // here — BEFORE the capture's save(), or `withRecordPassMutesLifted` would
        // re-mute the just-inserted take clip. A legacy pass leaves no
        // `modelTakeActive` but still holds mutes/automation, so look at the whole
        // pass state, not only the model flag.
        const bool passOpen = modelTakeActive || recordPassActive || monitorGateActive
                              || automationWriteSuspendedForRecording;

        if (! passOpen)
            return;

        if (isRecording())
            return;

        // A count-in leaves the transport "recording" before any audio lands; the
        // pass is only over once the transport really stopped.
        if (edit->getTransport().isPlaying())
            return;

        const bool captureTake = modelTakeActive;
        modelTakeActive = false;

        endRecordPassMutes();
        endMonitorGate();
        applyPendingMonitorChange();

        // Same order as `Session::stop()`: seal an open automation pass first (it
        // may save; the record-pass mutes are already lifted and stay off because
        // the engine is not recording), then restore write mode.
        if (! edit->isRendering())
            finishAutomationPassAfterTransportStop (/*saveIfDirty*/ true);

        if (automationWriteSuspendedForRecording)
            restoreAutomationWriteAfterRecording();

        if (captureTake)
            captureModelTakes();

        // Epic 8 phase 5c (B2/R1): the prep mutes stay only if a captured take
        // FULLY covers the prep window; a no-take pass restores them, and a
        // partial take (stop inside the window) restores only the uncovered
        // piece(s) inside `finishPunchPrep`.
        bool fullCoverage = false;

        if (punchPrepActive && captureTake)
            for (const auto& take : punchPrepTakeSpans)
                if (take.start <= punchPrepWindow.start + 1.0e-6
                    && take.end >= punchPrepWindow.end - 1.0e-6)
                    fullCoverage = true;

        finishPunchPrep (fullCoverage);

        // No pending take name may survive the pass: a legacy take is never
        // captured through the model, and a stale name would otherwise suppress
        // the pass mute of that clip in a later pass.
        pendingTakeFiles.clear();
    }

    void Session::captureModelTakes()
    {
        if (edit == nullptr || isConcertRecordingSession() || pendingTakeFiles.isEmpty())
        {
            pendingTakeFiles.clear();
            return;
        }

        bool changed = false;

        // Take number parsed back from the file name (`…_Take_<n>.wav`); the namer
        // allocated it, so no extra bookkeeping is needed.
        auto takeNumberFromFile = [] (const juce::String& fileName)
        {
            const auto marker = fileName.lastIndexOfIgnoreCase ("_Take_");

            if (marker < 0)
                return 1;

            const auto digits = fileName.substring (marker + 6)
                                        .retainCharacters ("0123456789");
            return juce::jmax (1, digits.getIntValue());
        };

        struct NewTake
        {
            int trackIndex = 0;         // 1-based model index
            juce::File file;
            double start = 0.0;
            double end = 0.0;
        };

        std::vector<NewTake> newTakes;
        std::vector<te::Clip::Ptr> junkClips;

        for (auto& binding : inputTrackModel.getTracks())
        {
            auto engineIndex = -1;

            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->itemID.toString() == binding.engineItemID)
                    {
                        engineIndex = index;
                        break;
                    }

            auto* engineTrack = getTrack (engineIndex);

            if (engineTrack == nullptr)
                continue;

            for (auto* clip : engineTrack->getClips())
            {
                auto* wave = dynamic_cast<te::WaveAudioClip*> (clip);

                if (wave == nullptr)
                    continue;

                const auto file = wave->getOriginalFile();

                if (! pendingTakeFiles.contains (file.getFileName()))
                    continue;

                const bool known = std::any_of (binding.takes.begin(), binding.takes.end(),
                                                [&file] (const TakeRecord& take)
                                                { return take.fileName == file.getFileName(); });

                if (known)
                    continue;

                TakeRecord take;
                take.number = takeNumberFromFile (file.getFileName());
                take.fileName = file.getFileName();
                take.startSeconds = wave->getPosition().getStart().inSeconds();
                take.endSeconds = wave->getPosition().getEnd().inSeconds();

                // Epic 8 phase 5c (R1): a stop exactly at the punch-in makes the
                // engine insert a ZERO-LENGTH clip at loopStart (`jlimit(punchStart
                // + 0.5, loopEnd, endPos)` + `setStart(loopStart)`). That is junk:
                // drop the clip from the track and record no take (the take file
                // stays on disk; undo of the removal would need it).
                if (take.endSeconds - take.startSeconds <= 1.0e-6)
                {
                    junkClips.push_back (clip);
                    changed = true;
                    continue;
                }

                // Epic 8 phase 5c (B2/R1): collect the take span; the prep mutes
                // stay only when a take fully covers the prep window.
                if (punchPrepActive)
                    punchPrepTakeSpans.push_back ({ take.startSeconds, take.endSeconds });

                inputTrackModel.addTakeRecord (binding.index, take);
                newTakes.push_back ({ binding.index, file, take.startSeconds, take.endSeconds });
                changed = true;
            }
        }

        for (auto& junk : junkClips)
            if (junk != nullptr)
                junk->removeFromParent();

        // Duplicate takes (owner request): two ARMED tracks on one input. Tracktion
        // gives one input device ONE record target, so only the first track gets a
        // file from the engine; every other armed track on the same input receives
        // a copy of that take - its own file, its own clip, same position.
        for (auto& binding : inputTrackModel.getTracks())
        {
            if (! binding.armed || binding.inputHardware <= 0)
                continue;

            const auto primary = std::find_if (newTakes.begin(), newTakes.end(),
                                               [this, &binding] (const NewTake& take)
                                               {
                                                   const auto* other = inputTrackModel.findTrack (take.trackIndex);
                                                   return other != nullptr
                                                       && other->inputHardware == binding.inputHardware;
                                               });

            if (primary == newTakes.end())
                continue;

            if (primary->trackIndex == binding.index)
                continue;

            const bool alreadyHasTake = std::any_of (binding.takes.begin(), binding.takes.end(),
                                                     [primary] (const TakeRecord& take)
                                                     { return take.startSeconds == primary->start; });

            if (alreadyHasTake)
                continue;

            auto engineIndex = -1;

            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->itemID.toString() == binding.engineItemID)
                    {
                        engineIndex = index;
                        break;
                    }

            auto* engineTrack = getTrack (engineIndex);

            if (engineTrack == nullptr || ! primary->file.existsAsFile())
                continue;

            auto takeNumber = inputTrackModel.allocateTakeNumber (binding.index);
            auto targetName = InputTrackModel::takeFileName (takeSessionToken(), binding.name, takeNumber);
            auto target = getTakeDirectory().getChildFile (targetName);

            while (target.existsAsFile())
            {
                ++takeNumber;
                targetName = InputTrackModel::takeFileName (takeSessionToken(), binding.name, takeNumber);
                target = getTakeDirectory().getChildFile (targetName);
            }

            if (! primary->file.copyFileTo (target))
                continue;

            const auto start = te::TimePosition::fromSeconds (primary->start);
            const auto length = te::TimeDuration::fromSeconds (juce::jmax (0.05, primary->end - primary->start));

            if (engineTrack->insertWaveClip (binding.name, target, { { start, length }, {} }, false) == nullptr)
            {
                target.deleteFile();
                continue;
            }

            TakeRecord take;
            take.number = takeNumber;
            take.fileName = targetName;
            take.startSeconds = primary->start;
            take.endSeconds = primary->end;

            inputTrackModel.addTakeRecord (binding.index, take);
            changed = true;
        }

        // Non-destructive take stack: a NEW take replaces the previous one in the
        // monitoring path, so the older clips that overlap it are muted (they stay
        // in the edit and in the model - nothing is deleted).
        for (auto& newTake : newTakes)
        {
            auto* binding = inputTrackModel.findTrack (newTake.trackIndex);

            if (binding == nullptr)
                continue;

            auto engineIndex = -1;

            for (int index = 0; index < getNumAudioTracks(); ++index)
                if (auto* track = getTrack (index))
                    if (track->itemID.toString() == binding->engineItemID)
                    {
                        engineIndex = index;
                        break;
                    }

            auto* engineTrack = getTrack (engineIndex);

            if (engineTrack == nullptr)
                continue;

            for (auto* clip : engineTrack->getClips())
            {
                if (clip == nullptr || clip->isMuted())
                    continue;

                if (auto* waveClip = dynamic_cast<te::WaveAudioClip*> (clip))
                    if (waveClip->getOriginalFile() == newTake.file)
                        continue;

                const auto start = clip->getPosition().getStart().inSeconds();
                const auto end = clip->getPosition().getEnd().inSeconds();

                if (start < newTake.end && end > newTake.start)
                    clip->setMuted (true);
            }
        }

        pendingTakeFiles.clear();

        if (changed)
        {
            storeInputTrackModelInEdit();
            save();
            writeStudioTakeNotes();
            notifyChanged();
        }
    }

    bool Session::writeStudioTakeNotes()
    {
        if (editFile == juce::File() || isConcertRecordingSession())
            return false;

        // A concert/recording session's notes.json belongs to the FULL writer
        // (`writeStudioNotes`): this take sidecar would replace it and drop the
        // tracks/markers/link groups. `writeRoutingAuditCopy` picks the right one.
        if (studioProject != nullptr)
            return false;

        auto directory = editFile.getParentDirectory().getChildFile ("studio");

        if (! directory.createDirectory())
            return false;

        auto* root = new juce::DynamicObject();
        root->setProperty ("version", 1);
        root->setProperty ("session", takeSessionToken());
        root->setProperty ("inputTrackModel", inputTrackModel.toVar());
        // FR-RTM-14: the audit block carries the sends + the preset + a timestamp;
        // the Edit state is the source of truth (D33).
        root->setProperty ("routing", routingAuditVar());

        return directory.getChildFile ("notes.json")
                        .replaceWithText (juce::JSON::toString (juce::var (root), true));
    }

    void Session::installStudioTakeNamer()
    {
        audio.behaviour().setRecordingNamer ([this] (te::Track& track,
                                                     const juce::String& fileExtension) -> juce::File
        {
            // The concert namer (installed by `installConcertRecordingNamer`) owns
            // the session while a concert take is armed/finalizing.
            if (concertRecorder != nullptr)
                return {};

            if (editFile == juce::File())
                return {};

            if (fileExtension.isNotEmpty() && ! fileExtension.equalsIgnoreCase (".wav"))
                return {};

            auto* audioTrack = dynamic_cast<te::AudioTrack*> (&track);

            if (audioTrack == nullptr)
                return {};

            auto directory = paths::recordingsDirectoryFor (editFile);

            if (! directory.createDirectory())
                return {};

            // Model track that owns this engine track (by itemID; a brand-new
            // engine track may not be in the model yet and falls back to its name).
            TrackBinding* binding = nullptr;

            for (auto& candidate : inputTrackModel.getTracks())
                if (candidate.engineItemID.isNotEmpty()
                    && candidate.engineItemID == audioTrack->itemID.toString())
                {
                    binding = &candidate;
                    break;
                }

            const auto name = binding != nullptr && binding->name.isNotEmpty() ? binding->name
                                                                               : audioTrack->getName();
            auto number = binding != nullptr ? inputTrackModel.allocateTakeNumber (binding->index) : 1;
            auto file = directory.getChildFile (InputTrackModel::takeFileName (takeSessionToken(), name,
                                                                              number));

            // The model counter can lag behind files left by an older session
            // version: never hand out an existing name.
            while (file.existsAsFile())
            {
                ++number;
                file = directory.getChildFile (InputTrackModel::takeFileName (takeSessionToken(), name,
                                                                             number));
            }

            if (binding != nullptr)
                storeInputTrackModelInEdit();

            pendingTakeFiles.add (file.getFileName());
            return file;
        });
    }

    bool Session::ensureAudioDeviceOpen()
    {
        // Prefer the PERSISTED setup over "whatever happens to be open": the
        // engine can come up on the built-in devices while Settings.xml still
        // asks for the interface (measured on macOS).
        if (audio.restorePersistedDeviceIfNeeded())
            std::cerr << "[playback] re-opened the persisted device: "
                      << audio.getCurrentInputDeviceName().toStdString() << "/"
                      << audio.getCurrentOutputDeviceName().toStdString() << " @"
                      << (int) audio.getCurrentSampleRate() << std::endl;

        std::cerr << "[playback] ensure device: active=" << (int) audio.hasActiveDevice()
                  << " name=" << audio.getCurrentDeviceName().toStdString()
                  << " rate=" << audio.getCurrentSampleRate()
                  << " edit=" << (edit != nullptr ? 1 : 0)
                  << " stage=" << (edit != nullptr
                                       ? (edit->isRendering() ? "rendering"
                                                              : (edit->shouldPlay() ? "playable"
                                                                                    : "play-disabled"))
                                       : "no-edit")
                  << std::endl;

        if (audio.hasActiveDevice())
        {
            if (edit != nullptr)
            {
                edit->getTransport().ensureContextAllocated();
                edit->restartPlayback();

                std::cerr << "[playback] device already open: contextAfter="
                          << (int) edit->getTransport().isPlayContextActive() << std::endl;
            }

            return true;
        }

        // Re-open with the CURRENT (saved) setup, keeping both sides independent:
        // an empty name means "keep what is configured for that side".
        const auto inputName = audio.getCurrentInputDeviceName();
        const auto outputName = audio.getCurrentOutputDeviceName();

        const auto error = audio.applyDeviceSetup (inputName, outputName, 48000.0, 0);

        if (! audio.hasActiveDevice())
        {
            lastError = "audio device is not running: "
                      + (error.isNotEmpty() ? error : juce::String ("no device could be opened"));
            return false;
        }

        if (edit != nullptr)
        {
            edit->getTransport().ensureContextAllocated();
            edit->restartPlayback();

            std::cerr << "[playback] device reopened: contextAfter="
                      << (int) edit->getTransport().isPlayContextActive() << std::endl;
        }

        return true;
    }

    bool Session::remapConcertClipsToCanonical (const std::vector<StudioProject::Channel>& channels)
    {
        if (rejectAbMeasurementMutation ("modify the session"))
            return false;
        if (edit == nullptr || channels.empty())
            return false;

        auto audioTracks = te::getAudioTracks (*edit);
        bool changed = false;

        // Track order == channel order for a concert session (the recording path
        // builds them that way; the import path uses the same order). P1-1: EVERY
        // clip on the track is visited in place — a split/duplicated clip keeps its
        // clipId, position, length, offset, fades, loop, gain/pan/pitch and clip
        // plugins; only its source reference is re-pointed at the canonical file.
        for (size_t i = 0; i < channels.size() && i < (size_t) audioTracks.size(); ++i)
        {
            const auto& channel = channels[i];
            auto* track = audioTracks[(int) i];

            if (track == nullptr || ! channel.file.existsAsFile())
                continue;

            const auto canonical = channel.file.getFullPathName();

            double lengthSeconds = 0.0;

            {
                juce::AudioFormatManager formats;
                formats.registerBasicFormats();

                if (auto reader = std::unique_ptr<juce::AudioFormatReader> (formats.createReaderFor (channel.file)))
                    if (reader->sampleRate > 0.0)
                        lengthSeconds = (double) reader->lengthInSamples / reader->sampleRate;
            }

            if (lengthSeconds <= 0.0)
                continue;

            const auto roleLower = channel.role.trim().toLowerCase();
            const auto canonicalStem = channel.file.getFileNameWithoutExtension().toLowerCase();
            int matchedClips = 0;

            for (auto* clip : track->getClips())
            {
                auto* audioClip = dynamic_cast<te::AudioClipBase*> (clip);

                if (audioClip == nullptr)
                    continue;

                const auto stored = audioClip->getSourceFileReference().source.get();
                const auto resolved = audioClip->getOriginalFile();
                const auto storedLower = stored.toLowerCase();
                const auto resolvedNameLower = resolved.getFileName().toLowerCase();
                const auto resolvedLower = resolved.getFullPathName().toLowerCase();

                bool belongs = resolved == channel.file
                               || resolvedLower == canonical.toLowerCase()
                               || storedLower == canonical.toLowerCase();

                if (! belongs && roleLower.isNotEmpty())
                    belongs = storedLower.contains (roleLower)
                              || resolvedNameLower.contains (roleLower);

                if (! belongs && canonicalStem.isNotEmpty())
                    belongs = storedLower.contains (canonicalStem)
                              || resolvedNameLower.contains (canonicalStem);

                if (! belongs)
                {
                    if (! stored.isEmpty() && ! resolved.existsAsFile())
                        addStudioWarning ("Clip \"" + audioClip->getName()
                                          + "\" references a missing source: "
                                          + (resolved.getFullPathName().isNotEmpty()
                                                 ? resolved.getFullPathName()
                                                 : stored));
                    continue;
                }

                ++matchedClips;

                // Already canonical + absolute: nothing to do (idempotent).
                if (juce::File::isAbsolutePath (stored) && resolved == channel.file
                    && resolved.existsAsFile())
                    continue;

                // Re-point IN PLACE (keeps clipId and every clip setting).
                audioClip->getSourceFileReference().setToFile (
                    channel.file, te::SourceFileReference::PathStyle::alwaysAbsolute, false);

                // A clip longer than the canonical source is trimmed to the file length
                // (the old single-clip behaviour); split/duplicate clips shorter than
                // or equal to the source keep their exact length.
                if (lengthSeconds > 0.0
                    && audioClip->getPosition().getLength().inSeconds() > lengthSeconds + 0.001)
                    audioClip->setEnd (audioClip->getPosition().getStart()
                                       + te::TimeDuration::fromSeconds (lengthSeconds),
                                       false);

                changed = true;
            }

            // No clip on the track matched the channel (an empty track or only
            // foreign/unrelated clips): never leave it silently empty — report it
            // and insert the canonical full-length clip like the old import.
            if (matchedClips == 0)
            {
                addStudioWarning ("Track " + juce::String ((int) i + 1) + " (channel \""
                                  + channel.role + "\") has no clip matching "
                                  + channel.file.getFileName()
                                  + "; inserted the canonical clip.");

                const te::ClipPosition position {
                    { te::TimePosition(), te::TimeDuration::fromSeconds (lengthSeconds) }, {} };
                auto clip = track->insertWaveClip (channel.role, channel.file, position,
                                                   false);

                if (clip != nullptr)
                {
                    clip->getSourceFileReference().setToFile (
                        channel.file, te::SourceFileReference::PathStyle::alwaysAbsolute,
                        false);
                    clip->setName (channel.name.isNotEmpty() ? channel.name : channel.role);
                    changed = true;
                }
            }
        }

        if (changed)
        {
            edit->restartPlayback();
            save();
            notifyChanged();
        }

        return changed;
    }

    Session::ClipResolution Session::inspectConcertClips() const
    {
        ClipResolution result;

        if (edit == nullptr)
            return result;

        for (auto* track : te::getAudioTracks (*edit))
        {
            for (auto* clip : track->getClips())
            {
                if (auto* audioClip = dynamic_cast<te::AudioClipBase*> (clip))
                {
                    ++result.total;

                    const auto stored = audioClip->getSourceFileReference().source.get();
                    const auto resolved = audioClip->getOriginalFile();

                    if (resolved.existsAsFile())
                        ++result.resolved;
                    else
                        result.missing.add (resolved.getFullPathName());

                    if (! juce::File::isAbsolutePath (stored))
                        result.relativeSources.add (stored);
                }
            }
        }

        return result;
    }

    Session::ConcertStructureCheck Session::checkConcertStructure (int expectedChannels) const
    {
        ConcertStructureCheck check;
        check.clips = inspectConcertClips();

        if (edit == nullptr)
            return check;

        std::vector<int> returnTracks;

        for (int c = 0; c < getNumCueMixes(); ++c)
            if (const auto info = getCueMix (c); info.returnTrackIndex >= 0)
                returnTracks.push_back (info.returnTrackIndex);

        auto isReturnTrack = [&returnTracks] (int trackIndex)
        {
            return std::find (returnTracks.begin(), returnTracks.end(), trackIndex)
                   != returnTracks.end();
        };

        check.everyChannelHasClips = true;

        for (int i = 0; i < getNumAudioTracks(); ++i)
        {
            if (isTrackArmed (i))
                check.nothingArmed = false;

            if (isReturnTrack (i))
            {
                ++check.returnTracks;
                continue;
            }

            ++check.nonReturnTracks;
            const auto clips = getClips (i);
            check.totalClips += (int) clips.size();

            if (clips.empty())
                check.everyChannelHasClips = false;
        }

        check.tracksMatch = check.nonReturnTracks == expectedChannels;
        check.noRelativeSources = check.clips.relativeSources.isEmpty();
        // Relative stored source strings are valid (the Edit resolves them); only
        // unresolved files fail. `noRelativeSources` is informational for `--verify`.
        check.ok = check.tracksMatch && check.everyChannelHasClips && check.nothingArmed
                   && check.clips.missing.isEmpty() && check.clips.total > 0;
        return check;
    }

    //==============================================================================
    //==============================================================================
    // Raw audio-device input tap (RT-safe). Reads the hardware inputs exactly as
    // the device delivers them: independent of the monitor mode, the playback
    // context, Tracktion's input instances and `WaveInputDevice::enabled`.
    void Session::InputTap::audioDeviceIOCallbackWithContext (const float* const* inputChannelData,
                                                              int numInputChannels,
                                                              float* const* outputChannelData,
                                                              int numOutputChannels, int numSamples,
                                                              const juce::AudioIODeviceCallbackContext&)
    {
        if (numSamples <= 0)
            return;

        const auto channels = juce::jmin (numInputChannels, InputLevels::maxChannels);

        // Diagnostic: how many buffers the device actually delivered this block.
        // If input 14 is live but this is 2, the device was not opened wide enough.
        deviceInputBuffers.store (numInputChannels, std::memory_order_relaxed);

        if (inputChannelData != nullptr)
        {
            for (int ch = 0; ch < channels; ++ch)
            {
                const float* pointer = inputChannelData[ch];

                if (pointer == nullptr)
                    continue;

                const auto gain = trimGain != nullptr ? trimGain[ch].load (std::memory_order_relaxed)
                                                      : 1.0f;

                levels.pushScaled (ch, pointer, 1, numSamples, gain);
            }
        }

        if (outputChannelData == nullptr || numOutputChannels <= 0)
            return;

        // An in-place device aliases input and output: writing there (even zeros)
        // would corrupt the recorded input, so the MON write is skipped altogether.
        // Such a device cannot accumulate a stale block either — it hands the same
        // buffers to everyone.
        if (inputChannelData != nullptr)
        {
            for (int ch = 0; ch < juce::jmin (numOutputChannels, numInputChannels); ++ch)
                if (outputChannelData[ch] == inputChannelData[ch])
                    return;
        }

        // R4b MONITOR: DETERMINISTIC write of the callback's whole output block.
        // `outputChannelData` is the real output for callbacks[0] and JUCE's SHARED,
        // NOT-cleared temp buffer for every later callback (which is then summed into
        // the real output), so whatever we leave there is added again on every
        // following block. `writeMonitorBlock` therefore always overwrites every
        // channel: the mix on 0..1 when the MON bus is on, zeros everywhere else
        // (monitor off, gated, or the session closed — the old "write nothing" kept
        // the last monitored block and JUCE re-summed it as a runaway tone, P0).
        float gains[InputLevels::maxChannels] {};
        float trims[InputLevels::maxChannels] {};

        for (int ch = 0; ch < channels; ++ch)
        {
            gains[ch] = monitorSendGain[ch].load (std::memory_order_relaxed);
            trims[ch] = trimGain != nullptr ? trimGain[ch].load (std::memory_order_relaxed)
                                            : 1.0f;
        }

        routing::writeMonitorBlock (outputChannelData, numOutputChannels,
                                    inputChannelData, channels, trims, gains, numSamples,
                                    monitorOn.load (std::memory_order_relaxed));

        // NOTE: the monitor limiter/clamp for the ENGINE output is a master plugin
        // (`MonitorLimiterPlugin`), not here: a later callback only sees a temp
        // buffer and cannot limit the engine's own output.
    }


    void Session::acceptInputBuffer (choc::buffer::ChannelArrayView<float> buffer)
    {
        const auto numChannels = (int) buffer.getNumChannels();

        if (numChannels <= 0)
            return;

        for (int ch = 0; ch < juce::jmin (numChannels, InputLevels::maxChannels); ++ch)
        {
            const auto iterator = buffer.getIterator ((choc::buffer::ChannelCount) ch);
            const float* pointer = iterator.sample;
            const int stride = (int) iterator.stride;
            // Same channel trim the device tap applies, so this hook meters what
            // is actually recorded (and the mixer strip test can prove it).
            const auto gain = inputTrimGain[ch].load (std::memory_order_relaxed);
            inputLevels.pushScaled (ch, pointer, stride, (int) buffer.getNumFrames(), gain);
        }
    }

    Session::InputMeterDiagnostics Session::getInputMeterDiagnostics() const
    {
        InputMeterDiagnostics info;
        info.waveInDevices = audio.deviceManager().getNumWaveInDevices();
        info.meterClients = inputTap != nullptr ? 1 : 0;
        info.meterCountSnapshot = audio.getNumActiveInputChannels();
        info.monitoringEnabled = isMonitoringEnabled();

        for (const auto& meter : deviceMeters)
            if (meter != nullptr)
            {
                ++info.deviceClients;
                info.deviceChannels += (int) meter->channels.size();
            }

        for (int i = 0; i < info.waveInDevices; ++i)
            if (auto* device = audio.deviceManager().getWaveInDevice (i))
            {
                info.deviceEnabled.add (device->isEnabled());
                info.deviceNames.add (device->getName());
            }

        // ALL slots: a signal on hardware input 14 lives at index 13 (the old
        // 8-slot snapshot could never show it).
        for (int ch = 0; ch < InputLevels::maxChannels; ++ch)
        {
            info.tapSlots.add (inputLevels.peekPeak (ch));
            info.deviceSlots.add (deviceInputLevels.peekPeak (ch));
            info.slots.add (juce::jmax (inputLevels.peekPeak (ch), deviceInputLevels.peekPeak (ch)));
        }

        return info;
    }

    Session::InputMeterReading Session::peekInputMeter (int channel) const noexcept
    {
        // TWO independent, BOTH LIVE sources, combined with `max` so neither can
        // blank the other:
        //   * `inputLevels` — the raw hardware tap (`InputTap`): every block of the
        //     open device, all channels, independent of Arm, recording, the monitor
        //     mode, `WaveInputDevice::enabled` and Tracktion's device rebuilds. This
        //     is the PRIMARY source (the measurement instrument: `--selftest-inputs`).
        //   * `deviceInputLevels` — the per-`WaveInputDevice` `LevelMeasurer`
        //     clients (`syncDeviceMeters`, re-attached on every device-list
        //     rebuild): every channel of the device, slotted by `indexInDevice`.
        // Keep both: a torn-down Tracktion device must not blank a live input, and
        // the engine-side source is what survives on paths where the raw callback is
        // not part of the audio chain.
        return { juce::jmax (inputLevels.peekPeak (channel), deviceInputLevels.peekPeak (channel)),
                 juce::jmax (inputLevels.peekRms (channel), deviceInputLevels.peekRms (channel)) };
    }

    //==============================================================================
    // Per-track / master metering (FR-MIX-3). Clients are attached on the message
    // thread; the engine updates them on the audio thread under a spin lock and
    // we read+clear them on the UI timer (never the audio thread).
    void Session::detachMeters()
    {
        // B1 defensive: only call removeClient on a measurer that still belongs
        // to a live track/master plugin. If a path ever freed a plugin before
        // detaching, the old pointer is dangling and must not be dereferenced.
        const auto isLiveTrackMeasurer = [this] (const te::LevelMeasurer* measurer)
        {
            if (edit == nullptr || measurer == nullptr)
                return false;

            for (auto* track : te::getAudioTracks (*edit))
            {
                auto* plugin = track != nullptr ? track->getLevelMeterPlugin() : nullptr;

                if (plugin != nullptr && &plugin->measurer == measurer)
                    return true;
            }

            return false;
        };

        for (auto& meter : trackMeters)
            if (meter != nullptr && meter->measurer != nullptr
                && isLiveTrackMeasurer (meter->measurer))
                meter->measurer->removeClient (meter->client);

        trackMeters.clear();
        metersTrackCount = -1;

        if (masterMeter != nullptr && masterMeter->measurer != nullptr)
        {
            bool masterLive = false;

            if (edit != nullptr && masterMeterPlugin != nullptr)
                for (auto p : edit->getMasterPluginList().getPlugins())
                    if (p == masterMeterPlugin)
                    {
                        masterLive = (&masterMeterPlugin->measurer == masterMeter->measurer);
                        break;
                    }

            if (masterLive)
                masterMeter->measurer->removeClient (masterMeter->client);
        }

        masterMeter.reset();
        masterMeterPlugin = nullptr;
        masterMeterRetryAtMs = 0.0;

        // Drop the peek caches too, so a stale frame from the previous session /
        // track set can never be read by peekTrackMeter/peekMasterMeter.
        trackMeterCache.clear();
        masterMeterCache.clear();
    }

    void Session::attachMeters()
    {
        detachMeters();

        if (edit == nullptr)
            return;

        const auto tracks = te::getAudioTracks (*edit);
        trackMeters.reserve ((size_t) tracks.size());

        for (auto* track : tracks)
        {
            auto* meterPlugin = track->getLevelMeterPlugin();

            if (meterPlugin == nullptr)
            {
                trackMeters.push_back (nullptr);
                continue;
            }

            auto meter = std::make_unique<MeterClient>();
            meter->measurer = &meterPlugin->measurer;
            meterPlugin->measurer.setMode (te::LevelMeasurer::peakMode);
            // Pre-size the per-client storage on the message thread so the audio
            // thread never allocates on its first update.
            meter->client.setNumChannelsUsed (2);
            meterPlugin->measurer.addClient (meter->client);
            trackMeters.push_back (std::move (meter));
        }

        // Master: the client is created even with ZERO audio tracks — playback of
        // an empty arrangement must still read -inf, not "no meter at all".
        ensureMasterMeterClient();

        metersTrackCount = tracks.size();
    }

    bool Session::ensureMasterMeterPlugin()
    {
        if (edit == nullptr)
        {
            masterMeterPlugin = nullptr;
            return false;
        }

        auto& list = edit->getMasterPluginList();

        // The pointer must belong to the CURRENT Edit: after Open/New it can be
        // stale (the Edit, and with it the plugin, was destroyed).
        if (masterMeterPlugin != nullptr)
        {
            bool present = false;

            for (auto p : list.getPlugins())
                if (p == masterMeterPlugin)
                {
                    present = true;
                    break;
                }

            if (! present)
                masterMeterPlugin = nullptr;
        }

        // Reuse a meter saved into the project.
        if (masterMeterPlugin == nullptr)
            masterMeterPlugin = list.findFirstPluginOfType<te::LevelMeterPlugin>();

        if (masterMeterPlugin != nullptr)
            return true;

        // Insert one pass-through meter. `insertPlugin` can reject silently (master
        // plugin limit / canBeAddedToMaster), so the result is verified against the
        // list — the same two-step the monitor limiter uses (B7). A rejected insert
        // used to leave `masterMeter` null FOREVER (the track-count guard then never
        // re-attached) and the OUT bars dead for the whole session.
        auto created = list.insertPlugin (te::LevelMeterPlugin::create(), -1);
        masterMeterPlugin = dynamic_cast<te::LevelMeterPlugin*> (created.get());

        if (masterMeterPlugin == nullptr)
            masterMeterPlugin = list.findFirstPluginOfType<te::LevelMeterPlugin>();

        if (masterMeterPlugin == nullptr)
        {
            // Second attempt through the plugin cache (the path the limiter uses).
            if (auto plugin = edit->getPluginCache().createNewPlugin (te::LevelMeterPlugin::create()))
            {
                list.insertPlugin (plugin, -1, nullptr);
                masterMeterPlugin = list.findFirstPluginOfType<te::LevelMeterPlugin>();
            }
        }

        if (masterMeterPlugin != nullptr)
        {
            edit->restartPlayback();
            return true;
        }

        return false;
    }

    bool Session::ensureMasterMeterClient()
    {
        if (masterMeter != nullptr)
            return true;

        if (edit == nullptr)
            return false;

        // Retry throttle: the session tick calls this at 10 Hz. A permanent failure
        // must not rebuild the master chain ten times a second.
        const auto nowMs = juce::Time::getMillisecondCounterHiRes();

        if (masterMeterRetryAtMs > 0.0 && nowMs < masterMeterRetryAtMs)
            return false;

        if (! ensureMasterMeterPlugin())
        {
            masterMeterRetryAtMs = nowMs + 2000.0;

            if (! masterMeterFailureReported)
            {
                masterMeterFailureReported = true;
                // stderr only: `lastError` carries the session's own failure and
                // must not be clobbered by a (non-fatal) metering degradation.
                std::cerr << "[device] could not add the master meter to the master chain; "
                             "the OUT L/R meters stay idle (retrying every 2 s)" << std::endl;
            }

            return false;
        }

        auto meter = std::make_unique<MeterClient>();
        meter->measurer = &masterMeterPlugin->measurer;
        masterMeterPlugin->measurer.setMode (te::LevelMeasurer::peakMode);
        meter->client.setNumChannelsUsed (2);
        masterMeterPlugin->measurer.addClient (meter->client);
        masterMeter = std::move (meter);
        masterMeterRetryAtMs = 0.0;
        masterMeterFailureReported = false;

        // A fresh client has no history: drop a frame from an earlier client so the
        // OUT bars cannot keep showing a level that is no longer measured.
        masterMeterCache.clear();
        return true;
    }

    bool Session::metersMatchCurrentTracks() const
    {
        if (edit == nullptr)
            return metersTrackCount == -1 && trackMeters.empty();

        const auto tracks = te::getAudioTracks (*edit);

        if ((int) tracks.size() != metersTrackCount
            || trackMeters.size() != (size_t) tracks.size())
            return false;

        for (int i = 0; i < tracks.size(); ++i)
        {
            auto* plugin = tracks[i] != nullptr ? tracks[i]->getLevelMeterPlugin() : nullptr;
            const auto& meter = trackMeters[(size_t) i];

            if (plugin == nullptr)
            {
                if (meter != nullptr)
                    return false;
            }
            else if (meter == nullptr || meter->measurer != &plugin->measurer)
            {
                return false;
            }
        }

        // m2: the master meter client must belong to the current master meter
        // plugin (protected system insert; never removed without detachMeters).
        if (masterMeter != nullptr)
        {
            if (masterMeterPlugin == nullptr)
                return false;

            bool present = false;

            for (auto p : edit->getMasterPluginList().getPlugins())
                if (p == masterMeterPlugin)
                {
                    present = true;
                    break;
                }

            if (! present || masterMeter->measurer != &masterMeterPlugin->measurer)
                return false;
        }

        return true;
    }

    void Session::refreshMetersIfNeeded()
    {
        if (edit == nullptr)
        {
            if (metersTrackCount != -1)
                detachMeters();

            return;
        }

        if (! metersMatchCurrentTracks())
            attachMeters();
        else
            // Self-heal: the master client is (re)created on the session tick, so a
            // failed insert at attach time can never leave OUT L/R dead for the rest
            // of the session. No-op when the client already exists.
            ensureMasterMeterClient();

        // Two meter sources: the raw tap (registered for the Session lifetime) and
        // the per-device measurers (re-attached whenever Tracktion recreates its
        // WaveInputDevice objects, i.e. on every device-list rebuild).
        syncDeviceMeters();
        refreshDeviceMeters();
    }

    Session::MeterReading Session::readTrackMeter (int trackIndex)
    {
        MeterReading reading;

        if (! juce::isPositiveAndBelow (trackIndex, (int) trackMeters.size())
             || trackMeters[(size_t) trackIndex] == nullptr)
            return reading;

        auto& meter = *trackMeters[(size_t) trackIndex];
        const auto channels = meter.client.getNumChannelsUsed();

        for (int ch = 0; ch < 2; ++ch)
            if (ch < channels)
                reading.peakDb[ch] = meter.client.getAndClearAudioLevel (ch).dB;

        reading.clipped = meter.client.getAndClearOverload();

        // Publish for peekTrackMeter (lane mini-meters / mixer strips): the engine
        // meter is read-and-clear, so other consumers must read this cache instead
        // of splitting the level with a second clear.
        trackMeterCache.store (trackIndex, reading);
        return reading;
    }

    Session::MeterReading Session::peekTrackMeter (int trackIndex) const
    {
        return trackMeterCache.peek (trackIndex);
    }

    Session::MeterReading Session::readMasterMeter()
    {
        MeterReading reading;

        if (masterMeter == nullptr)
        {
            // Publish the silence: a peek consumer must never keep showing a frame
            // from a session whose meter client is gone.
            masterMeterCache.store (0, reading);
            return reading;
        }

        const auto channels = juce::jlimit (0, 2, masterMeter->client.getNumChannelsUsed());

        for (int ch = 0; ch < channels; ++ch)
            reading.peakDb[ch] = masterMeter->client.getAndClearAudioLevel (ch).dB;

        // A MONO master buffer feeds channel 0 only. The operator still hears it on
        // both sides, so mirror it instead of leaving OUT R pinned to the floor —
        // the "OUT R never moves" bug (the engine rewrites `getNumChannelsUsed`
        // with the channel count of the buffer it measured, whatever we pre-set).
        if (channels == 1)
            reading.peakDb[1] = reading.peakDb[0];

        reading.clipped = masterMeter->client.getAndClearOverload();

        masterMeterCache.store (0, reading);
        return reading;
    }

    Session::MeterReading Session::peekMasterMeter() const
    {
        return masterMeterCache.peek (0);
    }

    //==============================================================================
    void Session::changeListenerCallback (juce::ChangeBroadcaster* source)
    {
        if (source != &audio.deviceManager().deviceManager)
            return;

        enforceDeviceMonitorOff();
    }

    void Session::timerCallback()
    {
        if (edit == nullptr)
            return;

        refreshMetersIfNeeded();

        // OWNER of the master-bus read-and-clear meter. The compact top meters and
        // the mixer's master strip only PEEK it, so publishing it here (on the
        // session's own 10 Hz tick, which always runs while a session is open)
        // means OUT L/R can never depend on whether a particular UI component is
        // visible or its timer is running. The measurer accumulates the peak until
        // it is cleared, so 10 Hz loses no peaks.
        readMasterMeter();

        // Track the device/MIDI-list signature: a stable window is part of the
        // concert-take readiness gate (a reload mid-take discards the recording).
        if (concertRecorder != nullptr)
        {
            const auto signature = deviceSignature();

            if (signature != lastDeviceSignature)
            {
                if (! lastDeviceSignature.isEmpty() && concertRecorder->isActive())
                    logConcertDeviceChange (lastDeviceSignature, signature);

                lastDeviceSignature = signature;
                deviceStableSinceMs = juce::Time::currentTimeMillis();
            }
        }

        // Concert session (Epic 9, R2-A1): journal `frames` while the take rolls
        // and finalize the manifest once the transport stopped and the engine
        // closed the files.
        pollConcertRecording();

        if (guiDebugEnabled())
        {
            const auto nowMs = juce::Time::getMillisecondCounterHiRes();

            if (nowMs - lastMetersDebugMs >= 1000.0)
            {
                lastMetersDebugMs = nowMs;
                juce::String tap, peek;

                // ALL 32 slots: a signal on 14/15/16 must be visible at indices
                // 13/14/15 (the old 8-slot log could never show it).
                for (int ch = 0; ch < InputLevels::maxChannels; ++ch)
                {
                    tap << (ch ? "," : "") << juce::String (inputLevels.peekPeak (ch), 2);
                    peek << (ch ? "," : "") << juce::String (peekInputMeter (ch).peak, 2);
                }

                const auto inputBuffers = inputTap != nullptr
                                              ? inputTap->deviceInputBuffers.load (std::memory_order_relaxed)
                                              : 0;

                dbg ("meters: tap=[" + tap + "] peek=[" + peek + "]"
                     + " inputBuffers=" + juce::String (inputBuffers)
                     + " channelsActive=" + juce::String (audio.getNumActiveInputChannels()));
            }
        }

        // Epic 8 phase 5c: stop a punch roll at the window end BEFORE the teardown
        // below so the same tick can capture the take (no engine auto-stop).
        pollPunchRecording();

        // R2b-2: capture the finished model-driven take (unique file, takes list,
        // duplicate tracks, non-destructive mute of earlier overlapping takes).
        pollModelRecording();

        // Item 4: a model change deferred during a take is applied as soon as the
        // transport is no longer recording (covers engine-side stops too).
        applyPendingModelChanges();

        // A routing save deferred mid-take is written once the transport is idle.
        applyPendingRoutingSave();

        // Track names stored during a take get their engine label now.
        applyPendingTrackRenames();

        // Arming can only complete once the engine built its wave-device list.
        if (concertArmPending && concertRecorder != nullptr && ! isRecording())
        {
            if (armConcertTracks())
            {
                concertArmPending = false;
                save();
                notifyChanged();
            }
        }

        // Physical input channels must stay open for metering/recording even with
        // Monitor OFF (GUI opens output-only on some devices).
        if (! isRecording())
            ensureInputChannelsOpen();

        // Input assignment can only complete once the engine has rebuilt its
        // (asynchronous) wave device list. Retry until it succeeds, then persist.
        if (! inputsConfigured)
        {
            if (configureTracks())
            {
                save();
                notifyChanged();
            }
        }
        else
        {
            // RT-3 B1: the drift-correction MUST NOT re-resolve a device by
            // channel-contains - that returns the FIRST device carrying a channel
            // and lets a stereo device (channels c,c+1) shadow the device of a
            // track on c+1, so one track's config could be overwritten with
            // another's. Use the APPLIED layout (device -> owner track) instead.
            //
            // RT-7: CHANGE-GATED full re-apply. A real device change - the wave
            // device list was rebuilt, OR the ACTIVE INPUT CHANNEL COUNT changed
            // (a different card: 2 -> 8 -> 2 with the same device count) - drops
            // `inputsConfigured`, so the next tick re-runs the whole pass
            // (planner + channel configs + targets). When nothing changed, the
            // gate stays shut and no work/save/restartPlayback happens at all —
            // that is what keeps this from storming every tick. The signature is
            // refreshed by the successful pass itself (see configureTracks).
            //
            // Never mutate anything while a take is rolling (the take would be
            // lost): `configureTracks` returns early on `isRecording()`, so the
            // change stays pending and is caught up right after the transport
            // stops (`inputsConfigured` stays false meanwhile).
            const bool inputChanged =
                inputSignatureChanged (audio.deviceManager().getNumWaveInDevices(),
                                       juce::jmax (0, audio.getNumActiveInputChannels()),
                                       appliedWaveDeviceCount,
                                       appliedInputChannelCount);

            if (inputChanged)
                inputsConfigured = false;

            // NOTE: this is a plain guard, NOT a `return` - the rest of
            // timerCallback (FR-REC-8 header finalise, autosave, notifications)
            // must keep running during a take.
            if (! isRecording() && ! inputChanged && concertRecorder == nullptr)
            {
                bool changed = false;
                const auto hardwareChannels = juce::jmax (1, audio.getNumActiveInputChannels());

                for (const auto& entry : appliedSpanDevice)
                {
                    // Explicit bounds check (review #7): the count guard above
                    // makes this safe today, but do not rely on it.
                    if (! juce::isPositiveAndBelow (entry.second, audio.deviceManager().getNumWaveInDevices()))
                        continue;

                    auto* device = audio.deviceManager().getWaveInDevice (entry.second);

                    if (device == nullptr)
                        continue;

                    // Rebuild the shared device's config from a representative track
                    // of its span (all sharing tracks have an identical config).
                    const auto rep = appliedSpanRepTrack.find (entry.first);
                    const int repTrack = rep != appliedSpanRepTrack.end() ? rep->second : -1;
                    const auto mapping = readTrackMapping (repTrack);
                    const auto wanted = inputChannelConfigurationForMapping (mapping, hardwareChannels);

                    if (device->getChannels() != wanted)
                    {
                        device->setChannelConfiguration (wanted);
                        device->setInputGainDb (getTrackInputGainDb (repTrack));
                        changed = true;
                    }
                }

                if (changed)
                {
        commitStructural();
                }
            }
        }

        const bool playing = isPlaying();
        const bool recording = isRecording();
        const bool armed = isAnyTrackArmed();

        // P2-1b (FR-AUT-3/4/5): automation write pass lifecycle. A take never
        // records automation (engine write flag suspended for the take); otherwise a
        // pass stays open while the transport rolls (latch!) and closes on stop.
        if (recording && ! automationWriteSuspendedForRecording)
            suspendAutomationWriteForRecording();
        else if (automationWriteSuspendedForRecording && ! recording)
            restoreAutomationWriteAfterRecording();

        if (automationPass.active)
        {
            if (playing)
            {
                recordAutomationPassActivity();
                armPendingMasterAutoWriteGestures();
            }
            else if (! recording && ! edit->isRendering())
            {
                finishAutomationPassAfterTransportStop (/*saveIfDirty*/ true);
            }
        }

        if (playing != lastPlaying || recording != lastRecording || armed != lastArmed)
        {
            lastPlaying = playing;
            lastRecording = recording;
            lastArmed = armed;
            notifyChanged();
        }

        // FR-REC-8 (Epic 7): while a take is rolling, keep its WAV header valid on
        // disk so a crash at any instant leaves a recoverable file. Throttled to
        // ~1 Hz (the timer runs at 10 Hz); pure message-thread file I/O.
        if (recording)
        {
            const auto now = juce::Time::getMillisecondCounterHiRes();

            if (now - lastHeaderFinaliseMs >= 1000.0)
            {
                lastHeaderFinaliseMs = now;
                finaliseInProgressRecordingHeaders();
            }
        }

        if (autosaveIntervalSeconds > 0)
        {
            const auto now = juce::Time::getMillisecondCounterHiRes();

            if (now - lastAutosaveMs >= (double) autosaveIntervalSeconds * 1000.0)
            {
                lastAutosaveMs = now;

                if (edit->hasChangedSinceSaved())
                {
                    // Autosave can fire during a record pass or a monitoring A/B:
                    // lift the transient pass mutes AND any monitoring bypass / bus
                    // listen so the recovered `.tmp_` edit has audible takes, the real
                    // enabled values and the REAL output routing, then reinstate them.
                    //
                    // LIMITATION: PluginNode reads Plugin::isEnabled() on every audio
                    // block, so flipping `enabled=true` while the transport is PLAYING
                    // would audibly enable the bypassed plugins for the duration of the
                    // save; restoring bus-listen outputs also rebuilds the output graph.
                    // While a transient monitor state is active during playback we skip
                    // this autosave tick (the next tick after stop/clear writes the
                    // lifted real state).
                    // An A/B measurement runs an offline render on the same Edit;
                    // skip the autosave tick until it finishes (the render frees
                    // the playback context and reads the Edit concurrently).
                    if (! ((monitoringBypassActive || listeningCueMixIndex >= 0) && isPlaying())
                        && ! isAbMeasuring())
                        writeAutosaveTempVersion();
                }
            }
        }
    }

    bool Session::writeAutosaveTempVersion()
    {
        if (edit == nullptr || abMeasurement != nullptr)
            return false;

        bool saved = false;

        withCueMixListenLifted ([&]
        {
            withMonitoringBypassLifted ([&]
            {
                withRecordPassMutesLifted ([&]
                {
                    te::EditFileOperations ops (*edit);
                    saved = ops.saveTempVersion (true);
                });
            });
        });

        return saved;
    }

#if RRS_STUDIO_TEST_HOOKS
    bool Session::runAutosaveForTest()
    {
        return writeAutosaveTempVersion();
    }
#endif

    //==============================================================================
    void Session::writeInterruptionMarker()
    {
        paths::appDataDirectory().createDirectory();
        paths::lockFile().replaceWithText ("raw-radio-studio session lock\n"
                                           + juce::Time::getCurrentTime().toString (true, true, true, true) + "\n");
    }

    void Session::clearInterruptionMarker()
    {
        paths::lockFile().deleteFile();
    }
}
