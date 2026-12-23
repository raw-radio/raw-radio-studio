// raw-radio-studio — reference A/B monitor plugin (see header; FR-AB-1..5).

#include "AbReferencePlugin.h"

#include "AbCrossfade.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>

namespace rrs
{
    namespace te = tracktion;

    namespace
    {
        constexpr double defaultReferenceSampleRate = 48000.0;
        constexpr int loaderSleepMs = 1;

        void sleepMs (int ms)
        {
            std::this_thread::sleep_for (std::chrono::milliseconds (ms));
        }
    }

    struct AbReferencePlugin::Impl
    {
        // ~1.36 s at 48 kHz: large enough that the 1 ms loader wake-up never lets
        // the consumer underrun in steady playback, small enough for a fast
        // prefill after load/seek.
        static constexpr std::size_t ringCapacity = 65536;
        static constexpr std::size_t ringMask = ringCapacity - 1;

        std::vector<float> ringL, ringR;

        // --- stream setup (message/audio thread atomics) -----------------------
        std::atomic<double> sampleRate { defaultReferenceSampleRate };
        /** Sample rate the currently published stream was generated for (0 =
            none); the consumer only adopts a stream whose rate matches the
            current session rate (M3). */
        std::atomic<double> streamRate { 0.0 };
        std::atomic<bool> hasReference { false };
        std::atomic<bool> loaderFailed { false };
        std::atomic<std::uint32_t> streamEpoch { 0 };

        // --- SPSC ring / producer-consumer handshake ---------------------------
        std::atomic<juce::int64> writePos { 0 };
        std::atomic<juce::int64> readPos { 0 };
        std::atomic<std::uint32_t> requestSerial { 0 };
        std::atomic<juce::int64> requestPosition { 0 };
        std::atomic<std::uint32_t> publishedSerial { 0 };
        std::atomic<bool> consumerStopped { true };
        std::atomic<juce::int64> referenceTotalSamples { 0 };
        std::atomic<int> blocksActive { 0 };
        std::atomic<bool> resetInProgress { false };

        // --- audio-thread-only state -------------------------------------------
        std::uint32_t seenEpoch = 0;
        bool synced = false;
        juce::int64 nextExpectedSample = -1;
        bool needResync = true;
        bool underrunThisBlock = false;
        float crossfadeWeight = 0.0f;
        float refFadeInGain = 1.0f;
        float lastRefContribution[2] { 0.0f, 0.0f };
        float refHoldValue[2] { 0.0f, 0.0f };
        int refUnavailableFadeRemaining = 0;
        int refUnavailableFadeTotal = 0;

        // --- controls (message thread writes, audio thread reads) --------------
        std::atomic<int> monitorMode { (int) ab_reference::AbMonitorMode::mix };
        std::atomic<float> mixMatchGain { 1.0f };
        std::atomic<float> refMatchGain { 1.0f };
        std::atomic<bool> masterMuted { false };
        std::atomic<bool> suspended { false };

        // --- counters ----------------------------------------------------------
        std::atomic<std::uint64_t> consumedSamples { 0 };
        std::atomic<std::uint64_t> underruns { 0 };
        std::atomic<std::uint64_t> resyncs { 0 };

        // --- loader thread -----------------------------------------------------
        juce::File referenceFile;
        std::thread loaderThread;
        std::atomic<bool> loaderStop { false };

        Impl()
        {
            ringL.assign (ringCapacity, 0.0f);
            ringR.assign (ringCapacity, 0.0f);
        }

        ~Impl()
        {
            stopLoader();
        }

        void stopLoader()
        {
            loaderStop.store (true, std::memory_order_release);

            if (loaderThread.joinable())
                loaderThread.join();
        }

        void resetAudioStateForEpoch (std::uint32_t epoch) noexcept
        {
            seenEpoch = epoch;
            synced = false;
            nextExpectedSample = -1;
            needResync = true;
            underrunThisBlock = false;
            crossfadeWeight = 0.0f;
            refFadeInGain = 1.0f;
            lastRefContribution[0] = lastRefContribution[1] = 0.0f;
            refHoldValue[0] = refHoldValue[1] = 0.0f;
            refUnavailableFadeRemaining = 0;
            refUnavailableFadeTotal = 0;
        }

        /** Producer side: waits until the consumer is not reading the ring (or has
            acknowledged the new epoch, or the bounded timeout elapsed — then no
            callbacks are running and nobody reads it anyway). */
        bool waitForConsumerReset()
        {
            // Dekker-style handshake with the audio thread (seq_cst): the loader
            // raises `resetInProgress` BEFORE waiting for `blocksActive == 0`; the
            // audio callback increments `blocksActive` BEFORE checking the flag.
            // So either the loader sees the active block and waits for it, or the
            // callback sees the flag and does not touch the ring.
            resetInProgress.store (true, std::memory_order_seq_cst);

            for (;;)
            {
                if (loaderStop.load (std::memory_order_acquire))
                {
                    resetInProgress.store (false, std::memory_order_seq_cst);
                    return false;
                }

                if (blocksActive.load (std::memory_order_seq_cst) <= 0)
                    return true;

                sleepMs (1);
            }
        }

        void requestResyncFromAudioThread (juce::int64 position) noexcept
        {
            consumerStopped.store (true, std::memory_order_release);
            requestPosition.store (position, std::memory_order_relaxed);
            requestSerial.fetch_add (1, std::memory_order_acq_rel);
            synced = false;
            nextExpectedSample = position;
            needResync = true;
            resyncs.fetch_add (1, std::memory_order_relaxed);
        }
    };

   #if RRS_STUDIO_TEST_HOOKS
    namespace loader_test_hooks
    {
        std::mutex& mutex()
        {
            static std::mutex m;
            return m;
        }

        int& openDelayMs()
        {
            static int value = 0;
            return value;
        }

        int getOpenDelayMs()
        {
            const std::lock_guard<std::mutex> lock (mutex());
            return openDelayMs();
        }
    }
   #endif

    namespace
    {
        /** Background stream loader: opens the reference read-only, resamples it
            to the session rate (linear interpolation in this thread — never on
            the audio callback), maps channels stereo->stereo / mono->L+R / first
            two of a wider file, and fills the bounded ring buffer with
            backpressure. Resyncs (seek/loop/transport jump) seek the reader to
            the requested sample offset and restart the stream. */
        void runLoaderThread (AbReferencePlugin::Impl& impl, juce::File file)
        {
            using Impl = AbReferencePlugin::Impl;
            constexpr int cacheFrames = 4096;

           #if RRS_STUDIO_TEST_HOOKS
            {
                int delayMs = loader_test_hooks::getOpenDelayMs();

                while (delayMs > 0 && ! impl.loaderStop.load (std::memory_order_acquire))
                {
                    const int slice = juce::jmin (10, delayMs);
                    sleepMs (slice);
                    delayMs -= slice;
                }
            }
           #endif

            if (impl.loaderStop.load (std::memory_order_acquire))
                return;

            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatReader> reader (
                wav.createReaderFor (new juce::FileInputStream (file), true));

            if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
            {
                // The probe succeeded but the file is gone/unreadable now: report
                // the failure instead of silently leaving a dead "loaded" reference.
                impl.loaderFailed.store (true, std::memory_order_release);
                impl.hasReference.store (false, std::memory_order_release);
                impl.consumerStopped.store (true, std::memory_order_release);
                impl.streamEpoch.fetch_add (1, std::memory_order_acq_rel);
                return;
            }

            impl.loaderFailed.store (false, std::memory_order_release);

            const double srcRate = reader->sampleRate;
            const juce::int64 srcLength = reader->lengthInSamples;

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

                const int n = (int) juce::jmin ((juce::int64) cacheFrames, srcLength - index);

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

            std::uint32_t localSerial = 0;

            while (! impl.loaderStop.load (std::memory_order_acquire))
            {
                const auto serial = impl.requestSerial.load (std::memory_order_acquire);

                if (serial == localSerial)
                {
                    sleepMs (loaderSleepMs);
                    continue;
                }

                if (! impl.waitForConsumerReset())
                    return;

                // Re-read the serial: a newer request may have superseded this one
                // while we waited for the consumer to stop.
                const auto currentSerial = impl.requestSerial.load (std::memory_order_acquire);

                if (currentSerial != serial)
                    continue;

                localSerial = serial;

                const auto dstRate = impl.sampleRate.load (std::memory_order_relaxed) > 0.0
                                         ? impl.sampleRate.load (std::memory_order_relaxed)
                                         : defaultReferenceSampleRate;
                const double ratio = srcRate / dstRate;
                const auto totalSession = (juce::int64) std::llround (
                    (double) srcLength * dstRate / srcRate);
                const auto targetSession = juce::jmax ((juce::int64) 0,
                                                       impl.requestPosition.load (
                                                           std::memory_order_relaxed));

                impl.referenceTotalSamples.store (totalSession, std::memory_order_release);
                impl.streamRate.store (dstRate, std::memory_order_release);
                impl.writePos.store (0, std::memory_order_relaxed);
                impl.readPos.store (0, std::memory_order_relaxed);
                impl.resetInProgress.store (false, std::memory_order_seq_cst);

                const auto remaining = juce::jmax ((juce::int64) 0, totalSession - targetSession);
                const auto publishAt = juce::jmin (remaining,
                                                   (juce::int64) Impl::ringCapacity);

                double srcPos = (double) targetSession * ratio;
                juce::int64 produced = 0;
                bool published = publishAt <= 0;

                if (published)
                    impl.publishedSerial.store (localSerial, std::memory_order_release);

                bool superseded = false;

                while (! impl.loaderStop.load (std::memory_order_acquire) && produced < remaining)
                {
                    if (impl.requestSerial.load (std::memory_order_acquire) != localSerial)
                    {
                        superseded = true;
                        break;
                    }

                    if (produced - impl.readPos.load (std::memory_order_acquire)
                        >= (juce::int64) Impl::ringCapacity)
                    {
                        sleepMs (loaderSleepMs);
                        continue;
                    }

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

                    const auto slot = (std::size_t) produced & Impl::ringMask;
                    impl.ringL[slot] = l;
                    impl.ringR[slot] = r;
                    ++produced;
                    impl.writePos.store (produced, std::memory_order_release);
                    srcPos += ratio;

                    if (! published && produced >= publishAt)
                    {
                        impl.publishedSerial.store (localSerial, std::memory_order_release);
                        published = true;
                    }
                }

                if (superseded)
                    continue;

                if (! published)
                    impl.publishedSerial.store (localSerial, std::memory_order_release);

                // Wait for a new resync request (or shutdown) once the whole span
                // is buffered. The consumer keeps draining the ring at its pace.
                while (! impl.loaderStop.load (std::memory_order_acquire)
                       && impl.requestSerial.load (std::memory_order_acquire) == localSerial)
                    sleepMs (loaderSleepMs);
            }
        }
    }

    //==============================================================================
    AbReferencePlugin::AbReferencePlugin (te::PluginCreationInfo info)
        : te::Plugin (info),
          impl (std::make_unique<Impl>())
    {
    }

    AbReferencePlugin::~AbReferencePlugin()
    {
        if (impl != nullptr)
            impl->stopLoader();
    }

    juce::ValueTree AbReferencePlugin::create()
    {
        juce::ValueTree v (te::IDs::PLUGIN);
        v.setProperty (te::IDs::type, xmlTypeName, nullptr);
        return v;
    }

    void AbReferencePlugin::initialise (const te::PluginInitialisationInfo& info)
    {
        const double rate = info.sampleRate > 0.0 ? info.sampleRate : defaultReferenceSampleRate;
        const double previous = impl->sampleRate.load (std::memory_order_acquire);
        impl->sampleRate.store (rate, std::memory_order_release);

        // M3: a rate change invalidates the stream generated for the old rate
        // (the consumer also checks `streamRate` against the current rate).
        // Re-initialising at the SAME rate must not reset playback sync.
        if (std::abs (rate - previous) > 0.5
            && impl->hasReference.load (std::memory_order_acquire))
        {
            impl->streamEpoch.fetch_add (1, std::memory_order_acq_rel);
            impl->consumerStopped.store (true, std::memory_order_release);

            // Ask the loader to regenerate the stream at the new rate (from the
            // stream start; the audio thread re-syncs to the current playhead on
            // the next block if it is elsewhere).
            impl->requestPosition.store (0, std::memory_order_release);
            impl->requestSerial.fetch_add (1, std::memory_order_acq_rel);
        }
    }

    void AbReferencePlugin::deinitialise()
    {
    }

    te::Plugin::BusLayout AbReferencePlugin::getBusses() const
    {
        return te::Plugin::BusLayout::singlePassThrough();
    }

    int AbReferencePlugin::getNumOutputChannelsGivenInputs (int numInputs)
    {
        return juce::jmax (0, numInputs);
    }

    bool AbReferencePlugin::loadReference (const juce::File& file, juce::String& error)
    {
        error.clear();

        auto info = ab_reference::loadAbReference (file, ab_reference::AbSource::userFile,
                                                   &error);

        if (! info.isValid())
        {
            if (error.isEmpty())
                error = info.error.isNotEmpty() ? info.error
                                                : juce::String ("Could not open the reference WAV.");

            return false;
        }

        impl->stopLoader();
        impl->loaderStop.store (false, std::memory_order_release);
        impl->referenceFile = file;
        impl->loaderFailed.store (false, std::memory_order_release);
        impl->streamRate.store (0.0, std::memory_order_release);
        impl->hasReference.store (true, std::memory_order_release);
        impl->monitorMode.store ((int) ab_reference::AbMonitorMode::mix,
                                 std::memory_order_release);
        impl->mixMatchGain.store (1.0f, std::memory_order_release);
        impl->refMatchGain.store (1.0f, std::memory_order_release);
        impl->consumedSamples.store (0, std::memory_order_relaxed);
        impl->underruns.store (0, std::memory_order_relaxed);
        impl->resyncs.store (0, std::memory_order_relaxed);

        impl->streamEpoch.fetch_add (1, std::memory_order_acq_rel);
        impl->referenceTotalSamples.store (0, std::memory_order_release);
        impl->writePos.store (0, std::memory_order_relaxed);
        impl->readPos.store (0, std::memory_order_relaxed);
        impl->publishedSerial.store (0, std::memory_order_release);
        impl->requestPosition.store (0, std::memory_order_release);
        impl->requestSerial.store (1, std::memory_order_release);

        auto fileCopy = file;
        impl->loaderThread = std::thread ([this, fileCopy]
        {
            runLoaderThread (*impl, fileCopy);
        });

        return true;
    }

    void AbReferencePlugin::clearReference()
    {
        impl->stopLoader();
        impl->hasReference.store (false, std::memory_order_release);
        impl->loaderFailed.store (false, std::memory_order_release);
        impl->streamRate.store (0.0, std::memory_order_release);
        impl->monitorMode.store ((int) ab_reference::AbMonitorMode::mix,
                                 std::memory_order_release);
        impl->mixMatchGain.store (1.0f, std::memory_order_release);
        impl->refMatchGain.store (1.0f, std::memory_order_release);
        impl->referenceTotalSamples.store (0, std::memory_order_release);
        impl->streamEpoch.fetch_add (1, std::memory_order_acq_rel);
        impl->consumerStopped.store (true, std::memory_order_release);
    }

    bool AbReferencePlugin::hasReference() const noexcept
    {
        return impl->hasReference.load (std::memory_order_acquire);
    }

    bool AbReferencePlugin::hasReferenceLoadError() const noexcept
    {
        return impl->loaderFailed.load (std::memory_order_acquire);
    }

   #if RRS_STUDIO_TEST_HOOKS
    void AbReferencePlugin::setLoaderOpenDelayMsForTests (int delayMs)
    {
        const std::lock_guard<std::mutex> lock (loader_test_hooks::mutex());
        loader_test_hooks::openDelayMs() = juce::jmax (0, delayMs);
    }

    void AbReferencePlugin::clearLoaderTestHooksForTests()
    {
        const std::lock_guard<std::mutex> lock (loader_test_hooks::mutex());
        loader_test_hooks::openDelayMs() = 0;
    }
   #endif

    void AbReferencePlugin::setMonitorMode (ab_reference::AbMonitorMode mode) noexcept
    {
        impl->monitorMode.store ((int) mode, std::memory_order_release);
    }

    ab_reference::AbMonitorMode AbReferencePlugin::getMonitorMode() const noexcept
    {
        return impl->monitorMode.load (std::memory_order_acquire)
                       == (int) ab_reference::AbMonitorMode::reference
                   ? ab_reference::AbMonitorMode::reference
                   : ab_reference::AbMonitorMode::mix;
    }

    void AbReferencePlugin::setLoudnessMatchDb (double mixGainDb,
                                                double referenceGainDb) noexcept
    {
        const auto clampGain = [] (double db)
        {
            if (! std::isfinite (db) || db > 0.0)
                return 0.0f;

            return (float) db;
        };

        impl->mixMatchGain.store (juce::Decibels::decibelsToGain (clampGain (mixGainDb)),
                                  std::memory_order_release);
        impl->refMatchGain.store (juce::Decibels::decibelsToGain (clampGain (referenceGainDb)),
                                  std::memory_order_release);
    }

    double AbReferencePlugin::getMixMatchGainDb() const noexcept
    {
        return (double) juce::Decibels::gainToDecibels (
            impl->mixMatchGain.load (std::memory_order_acquire), -100.0f);
    }

    double AbReferencePlugin::getReferenceMatchGainDb() const noexcept
    {
        return (double) juce::Decibels::gainToDecibels (
            impl->refMatchGain.load (std::memory_order_acquire), -100.0f);
    }

    void AbReferencePlugin::setMasterMuted (bool shouldMute) noexcept
    {
        impl->masterMuted.store (shouldMute, std::memory_order_release);
    }

    void AbReferencePlugin::setSuspendedForRender (bool shouldSuspend) noexcept
    {
        impl->suspended.store (shouldSuspend, std::memory_order_release);
    }

    bool AbReferencePlugin::isSuspendedForRender() const noexcept
    {
        return impl->suspended.load (std::memory_order_acquire);
    }

    bool AbReferencePlugin::waitForReferenceReadyForTests (int timeoutMs) const
    {
        const auto deadline = std::chrono::steady_clock::now()
                              + std::chrono::milliseconds (juce::jmax (0, timeoutMs));

        for (;;)
        {
            if (! impl->hasReference.load (std::memory_order_acquire)
                || impl->loaderFailed.load (std::memory_order_acquire))
                return false;

            const auto request = impl->requestSerial.load (std::memory_order_acquire);
            const double rate = impl->sampleRate.load (std::memory_order_acquire);
            const double streamRate = impl->streamRate.load (std::memory_order_acquire);
            const bool rateOk = streamRate > 0.0 && std::abs (streamRate - rate) <= 0.5;
            const auto published = impl->publishedSerial.load (std::memory_order_acquire);

            if (published != request)
            {
                // waiting
            }
            else if (rateOk && impl->referenceTotalSamples.load (std::memory_order_acquire) > 0)
                return true;

            if (std::chrono::steady_clock::now() >= deadline)
                return false;

            sleepMs (1);
        }
    }

    std::uint64_t AbReferencePlugin::getConsumedReferenceSamples() const noexcept
    {
        return impl->consumedSamples.load (std::memory_order_relaxed);
    }

    std::uint64_t AbReferencePlugin::getUnderrunCount() const noexcept
    {
        return impl->underruns.load (std::memory_order_relaxed);
    }

    std::uint64_t AbReferencePlugin::getResyncCount() const noexcept
    {
        return impl->resyncs.load (std::memory_order_relaxed);
    }

    void AbReferencePlugin::applyToBuffer (const te::PluginRenderContext& rc)
    {
        // FR-AB-4: the reference never enters an offline render (WavExport, stems,
        // regions, the mastering render). The live monitor plugin is bypassed in
        // render mode; the render output is the mix only.
        if (rc.isRendering || edit.isRendering())
            return;

        auto& state = *impl;

        struct ActiveBlockGuard
        {
            explicit ActiveBlockGuard (std::atomic<int>& counter)
                : active (counter)
            {
                active.fetch_add (1, std::memory_order_seq_cst);
            }

            ~ActiveBlockGuard()
            {
                active.fetch_sub (1, std::memory_order_seq_cst);
            }

            std::atomic<int>& active;
        } activeBlock (state.blocksActive);

        // Epoch handshake: a new reference load/clear resets the audio-thread state
        // and acknowledges so the loader may safely reset the ring.
        const auto epoch = state.streamEpoch.load (std::memory_order_acquire);

        if (epoch != state.seenEpoch)
        {
            state.resetAudioStateForEpoch (epoch);
            state.consumerStopped.store (true, std::memory_order_release);
        }

        if (rc.destBuffer == nullptr || rc.bufferNumSamples <= 0)
            return;

        if (state.suspended.load (std::memory_order_acquire)
            || ! state.hasReference.load (std::memory_order_acquire))
        {
            if (state.synced)
            {
                state.synced = false;
                state.consumerStopped.store (true, std::memory_order_release);
            }

            state.needResync = true;
            state.nextExpectedSample = -1;
            state.crossfadeWeight = 0.0f;
            state.refFadeInGain = 1.0f;
            state.lastRefContribution[0] = state.lastRefContribution[1] = 0.0f;
            state.refUnavailableFadeRemaining = 0;
            return;
        }

        const int start = juce::jmax (0, rc.bufferStartSample);
        const int n = juce::jmin (rc.bufferNumSamples,
                                  rc.destBuffer->getNumSamples() - start);

        if (n <= 0)
            return;

        if (! rc.isPlaying)
        {
            if (state.synced)
            {
                state.synced = false;
                state.consumerStopped.store (true, std::memory_order_release);
            }

            state.nextExpectedSample = -1;
            state.needResync = true;
            return;
        }

        const double sampleRate = state.sampleRate.load (std::memory_order_relaxed);
        const auto sr = sampleRate > 0.0 ? sampleRate : defaultReferenceSampleRate;
        const int fadeSamples = ab_crossfade::fadeSamplesFor (sr);
        const float fadeStep = fadeSamples > 0 ? 1.0f / (float) fadeSamples : 1.0f;

        const double editStartSeconds = rc.editTime.getStart().inSeconds();
        const auto blockStartSample = (juce::int64) std::llround (editStartSeconds * sr);

        const bool resetInProgress = state.resetInProgress.load (std::memory_order_seq_cst);
        const double streamRate = state.streamRate.load (std::memory_order_acquire);
        const bool streamRateMatches = streamRate > 0.0 && std::abs (streamRate - sr) <= 0.5;

        // --- transport jump / first block: fade the old reference out, resync ---
        if (state.synced
            && (blockStartSample != state.nextExpectedSample || resetInProgress
                || ! streamRateMatches))
        {
            state.synced = false;
            state.consumerStopped.store (true, std::memory_order_release);
            state.needResync = true;
            state.refHoldValue[0] = state.lastRefContribution[0];
            state.refHoldValue[1] = state.lastRefContribution[1];
            state.refUnavailableFadeRemaining = fadeSamples;
            state.refUnavailableFadeTotal = fadeSamples;
            state.resyncs.fetch_add (1, std::memory_order_relaxed);
        }

        const auto total = state.referenceTotalSamples.load (std::memory_order_acquire);

        // --- not synced: adopt a published stream or request a resync ----------
        if (! state.synced)
        {
            const auto request = state.requestSerial.load (std::memory_order_acquire);
            const auto published = state.publishedSerial.load (std::memory_order_acquire);

            if (published == request && ! streamRateMatches && ! resetInProgress)
            {
                // M3: the published stream was generated for another sample rate
                // (loaded before the first initialise or after a rate change):
                // ask the loader to regenerate it at the current rate.
                state.requestResyncFromAudioThread (blockStartSample);
            }
            else if (published == request && ! resetInProgress && total > 0)
            {
                const auto target = state.requestPosition.load (std::memory_order_relaxed);

                if (blockStartSample >= total)
                {
                    // Reference ended before this position: tail silence.
                    state.synced = true;
                    state.nextExpectedSample = blockStartSample;
                    state.consumerStopped.store (false, std::memory_order_release);
                    state.refFadeInGain = 0.0f;
                    state.needResync = false;
                }
                else
                {
                    const auto read = state.readPos.load (std::memory_order_relaxed);
                    const auto write = state.writePos.load (std::memory_order_acquire);
                    const auto desired = blockStartSample - target;

                    if (desired >= read && desired <= write)
                    {
                        state.readPos.store (desired, std::memory_order_release);
                        state.synced = true;
                        state.nextExpectedSample = blockStartSample;
                        state.consumerStopped.store (false, std::memory_order_release);
                        state.refFadeInGain = 0.0f;
                        state.needResync = false;
                    }
                    else
                    {
                        state.requestResyncFromAudioThread (blockStartSample);
                    }
                }
            }
            else if (published != request)
            {
                const auto target = state.requestPosition.load (std::memory_order_relaxed);

                // A pending prefill is useful while the block start stays inside
                // the ring window; otherwise ask the loader for the current spot.
                if (target > blockStartSample
                    || blockStartSample - target > (juce::int64) Impl::ringCapacity)
                {
                    state.requestResyncFromAudioThread (blockStartSample);
                }
            }
        }

        // --- process the block --------------------------------------------------
        const int channels = juce::jmin (2, rc.destBuffer->getNumChannels());
        float* channelPointers[2] { nullptr, nullptr };

        for (int ch = 0; ch < channels; ++ch)
            channelPointers[ch] = rc.destBuffer->getWritePointer (ch, start);

        const float mixGain = state.mixMatchGain.load (std::memory_order_relaxed);
        const float refGain = state.refMatchGain.load (std::memory_order_relaxed);
        const bool muted = state.masterMuted.load (std::memory_order_acquire);
        const float targetWeight = state.monitorMode.load (std::memory_order_relaxed)
                                           == (int) ab_reference::AbMonitorMode::reference
                                       ? 1.0f
                                       : 0.0f;

        const bool wasSynced = state.synced;

        for (int i = 0; i < n; ++i)
        {
            const auto sampleIndex = blockStartSample + i;

            float refL = 0.0f;
            float refR = 0.0f;
            bool gotReference = false;

            if (state.synced && sampleIndex < total)
            {
                const auto read = state.readPos.load (std::memory_order_relaxed);
                const auto write = state.writePos.load (std::memory_order_acquire);

                if (read < write)
                {
                    const auto slot = (std::size_t) read & Impl::ringMask;
                    refL = state.ringL[slot];
                    refR = state.ringR[slot];
                    state.readPos.store (read + 1, std::memory_order_release);
                    gotReference = true;
                    state.consumedSamples.fetch_add (1, std::memory_order_relaxed);
                }
                else
                {
                    state.underruns.fetch_add (1, std::memory_order_relaxed);
                    state.underrunThisBlock = true;
                }
            }

            float refContribL = 0.0f;
            float refContribR = 0.0f;

            // Crossfade weight always follows the target (equal-gain 1 - w, w).
            state.crossfadeWeight = ab_crossfade::step (state.crossfadeWeight, targetWeight,
                                                        fadeStep);
            const float w = ab_crossfade::referenceWeight (state.crossfadeWeight);

            // A seek/resync fade-out may overlap a fade-in of the new stream:
            // the held previous contribution ramps down while the new reference
            // ramps up (click-free across a jump even when the old stream was
            // buffered and the new position adopts immediately).
            float holdL = 0.0f;
            float holdR = 0.0f;
            bool fadingOut = state.refUnavailableFadeRemaining > 0;

            if (fadingOut)
            {
                const float gain = state.refUnavailableFadeTotal > 0
                                       ? (float) state.refUnavailableFadeRemaining
                                             / (float) state.refUnavailableFadeTotal
                                       : 0.0f;
                holdL = state.refHoldValue[0] * gain;
                holdR = state.refHoldValue[1] * gain;
                --state.refUnavailableFadeRemaining;
            }

            if (gotReference)
            {
                state.refFadeInGain = juce::jmin (1.0f, state.refFadeInGain + fadeStep);
                refContribL = refL * refGain * w * state.refFadeInGain + holdL;
                refContribR = refR * refGain * w * state.refFadeInGain + holdR;
                state.lastRefContribution[0] = refContribL;
                state.lastRefContribution[1] = refContribR;
            }
            else
            {
                if (! fadingOut
                    && (state.lastRefContribution[0] != 0.0f
                        || state.lastRefContribution[1] != 0.0f))
                {
                    state.refHoldValue[0] = state.lastRefContribution[0];
                    state.refHoldValue[1] = state.lastRefContribution[1];
                    state.refUnavailableFadeRemaining = fadeSamples;
                    state.refUnavailableFadeTotal = fadeSamples;
                    holdL = state.refHoldValue[0];
                    holdR = state.refHoldValue[1];
                    fadingOut = true;
                    --state.refUnavailableFadeRemaining;
                }

                refContribL = holdL;
                refContribR = holdR;

                if (state.refUnavailableFadeRemaining <= 0)
                {
                    state.lastRefContribution[0] = 0.0f;
                    state.lastRefContribution[1] = 0.0f;
                }
            }

            if (channels > 0)
            {
                const float mixL = channelPointers[0][i];
                const float mixContribL = mixL * mixGain * (1.0f - w);
                channelPointers[0][i] = muted ? 0.0f : (mixContribL + refContribL);
            }

            if (channels > 1)
            {
                const float mixR = channelPointers[1][i];
                const float mixContribR = mixR * mixGain * (1.0f - w);
                channelPointers[1][i] = muted ? 0.0f : (mixContribR + refContribR);
            }
        }

        if (wasSynced && state.synced)
            state.nextExpectedSample = blockStartSample + n;

        if (state.underrunThisBlock)
        {
            state.underrunThisBlock = false;
            state.synced = false;
            state.needResync = true;
            state.nextExpectedSample = -1;
            state.consumerStopped.store (true, std::memory_order_release);
            state.resyncs.fetch_add (1, std::memory_order_relaxed);
        }
    }
}
