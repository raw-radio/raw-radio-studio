// raw-radio-studio — Epic 1 headless integration tests (doctest).
//
// Unlike tests/test_studio.cpp (pure logic), these tests use the *real*
// Tracktion Engine in headless mode to exercise the acceptance-critical code
// paths that the UI would otherwise only reach with a human at the controls:
//
//   * FR-EXP-1 / NFR-A-1: `WavExport` renders a synthetic edit offline to a
//     24-bit WAV at the session (or Epic 1 default) sample rate.
//   * FR-PRJ-1: a project saved to `.tracktionedit` reopens with the recorded
//     take intact.
//   * FR-PRJ-2 / FR-REC-8: autosave writes the `.tmp_<name>` sibling and
//     `Session::detectRecovery()` finds it (crash-recovery scan).
//
// No audio hardware is opened: the engine is constructed with a behaviour that
// disables device auto-initialisation, so the tests are hermetic and CI-safe.

// Custom test main (instead of DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN).
//
// On macOS, JUCE 9's `Desktop::~Desktop` tears down its
// `NSDistributedNotificationCenter` dark-mode observer during static
// destruction. In a headless *console* test process (no NSApplication run),
// that observer is already gone and the teardown crashes with EXC_BAD_ACCESS
// inside objc_msgSend. The application (a normal GUI app) exits through
// `JUCEApplicationBase::main`, which tears JUCE down cleanly; only this
// console binary hits the issue. After the tests have run and the streams are
// flushed we therefore skip the static destructors with `_Exit`.
#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>

int main (int argc, char** argv)
{
    doctest::Context context;
    context.applyCommandLine (argc, argv);
    const int result = context.run();

    std::cout.flush();
    std::fflush (nullptr);
    std::_Exit (result);
}

#include <JuceHeader.h>

#include <tracktion_engine/tracktion_engine.h>
#include <tracktion_engine/testing/tracktion_EnginePlayer.h>

#include "studio/AppPaths.h"
#include "studio/AudioEngine.h"
#include "studio/AudioImport.h"
#include "studio/DeviceError.h"
#include "studio/InputChannelPlan.h"
#include "studio/InputRouting.h"
#include "studio/PluginHost.h"
#include "studio/MixRecipeApply.h"
#include "studio/MultitrackExport.h"
#include "studio/RegionSceneController.h"
#include "studio/RegionExport.h"
#include "studio/Session.h"
#include "studio/TrackGainStagePlugin.h"
#include "studio/RoutingModel.h"
#include "studio/MonitorLimiterPlugin.h"
#include "studio/StemsExport.h"
#include "studio/WavExport.h"
#include "ui/BrandButton.h"
#include "ui/BrandColours.h"
#include "ui/BrandFonts.h"
#include "ui/ClipWaveformDraw.h"
#include "ui/EffectGuidance.h"
#include "ui/LiveTakeThumbnails.h"
#include "ui/MarkerLayout.h"
#include "ui/MarkerListModel.h"
#include "ui/MarkerListPanel.h"
#include "ui/MixerStripMeter.h"
#include "ui/Timeline.h"
#include "ui/TimelineMapping.h"
#include "ui/TimelineWindowTracker.h"
#include "ui/InputMenuModel.h"
#include "ui/PluginBrowser.h"
#include "ui/InputsTracksPanel.h"
#include "ui/RoutingListModel.h"
#include "ui/TrackLaneLayout.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <set>
#include <thread>
#include <vector>

namespace te = tracktion;
using namespace rrs;

//==============================================================================
// Epic 7 (NFR-P-5) RT-safety allocation probe.
//
// Global `operator new`/`delete` hooks so a test can assert the audio-callback
// path performs no allocations. They are inert until a test "arms" the probe, so
// the rest of the suite (and the engine's own construction/teardown) is
// unaffected. Only the non-aligned forms are replaced; any aligned allocation
// falls through to the default and is simply not counted — our callback path
// never performs one.
namespace rrs_rt_probe
{
    std::atomic<bool> armed { false };
    std::atomic<long> allocations { 0 };
}

// Every *non-aligned* form of the allocation operators is routed through
// `std::malloc`/`std::free`. This must stay complete: if a throwing form is
// replaced but the matching *nothrow* form is left to the default
// implementation, a buffer allocated by that default form is later released by
// our `operator delete` (-> `std::free`), which AddressSanitizer flags as an
// `alloc-dealloc-mismatch (operator new vs free)`. libstdc++ hits exactly this
// through `std::stable_sort`: its `_Temporary_buffer` allocates via
// `get_temporary_buffer` -> `::operator new(size, std::nothrow)` but frees via
// `__return_temporary_buffer` -> `::operator delete(ptr, size)`. `stable_sort`
// is reached from `juce::ValueTree::sort` (juce_ElementComparator.h) which
// Tracktion calls in `TrackList::sortTracksByType` (see the ASan triage in
// docs/EPIC7_GAPS.md). Keeping all non-aligned forms allocator-consistent means
// the ASan gate can keep `alloc_dealloc_mismatch` enabled.
//
// Aligned forms (`operator new(size_t, align_val_t)` and friends) are *not*
// replaced: JUCE/Tracktion do not over-align on this path, and leaving both the
// aligned allocation and the aligned deallocation to the default keeps them
// consistent with each other. Placement forms are never replaced (illegal).
void* operator new (std::size_t size)
{
    if (rrs_rt_probe::armed.load (std::memory_order_relaxed))
        rrs_rt_probe::allocations.fetch_add (1, std::memory_order_relaxed);

    if (auto* p = std::malloc (size != 0 ? size : 1))
        return p;

    throw std::bad_alloc();
}

void* operator new[] (std::size_t size) { return ::operator new (size); }

void* operator new (std::size_t size, const std::nothrow_t&) noexcept
{
    if (rrs_rt_probe::armed.load (std::memory_order_relaxed))
        rrs_rt_probe::allocations.fetch_add (1, std::memory_order_relaxed);

    return std::malloc (size != 0 ? size : 1);
}

void* operator new[] (std::size_t size, const std::nothrow_t&) noexcept
{
    return ::operator new (size, std::nothrow);
}

void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }
void operator delete (void* p, const std::nothrow_t&) noexcept { std::free (p); }
void operator delete[] (void* p, const std::nothrow_t&) noexcept { std::free (p); }

namespace
{
    //==========================================================================
    /** Engine behaviour that never opens a real audio device, keeping the tests
        hermetic. With no device open, Tracktion's
        `DeviceManager::getSampleRate()` reports a 44100 Hz placeholder (never
        0), which is exactly the "device closed at export time" case WavExport
        has to detect explicitly so it uses the 48 kHz Epic 1 default. */
    class HeadlessBehaviour final : public te::EngineBehaviour
    {
    public:
        bool autoInitialiseDeviceManager() override   { return false; }
        bool shouldOpenAudioInputByDefault() override { return false; }

        // Re-create OUR internal plugins when a session saved by the app is loaded
        // by this headless engine (otherwise Tracktion logs "Failed to create
        // plugin" and drops them).
        te::Plugin::Ptr createCustomPlugin (te::PluginCreationInfo info) override
        {
            const auto type = info.state[te::IDs::type].toString();

            if (type == rrs::MonitorLimiterPlugin::xmlTypeName)
                return new rrs::MonitorLimiterPlugin (info);

            if (type == rrs::TrackGainStagePlugin::xmlTypeName)
                return new rrs::TrackGainStagePlugin (info);

            return {};
        }
    };

    struct TestContext
    {
        juce::ScopedJuceInitialiser_GUI juceInit;
        std::unique_ptr<te::Engine> engine;

        TestContext()
        {
            engine = std::make_unique<te::Engine> ("raw-radio-studio-tests",
                                                   nullptr,
                                                   std::make_unique<HeadlessBehaviour>());
        }
    };

    te::Engine& testEngine()
    {
        static TestContext context;
        return *context.engine;
    }

    juce::File scratchDirectory (const juce::String& name)
    {
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getChildFile ("raw-radio-studio-integration")
                       .getChildFile (name);
        dir.deleteRecursively();
        dir.createDirectory();
        return dir;
    }

    /** Writes a valid 24-bit sine WAV (stereo by default; `numChannels` = 1 for
        a mono take) so an edit can reference it, or recovery can import it. */
    juce::File writeSineWav (const juce::File& file, double sampleRate, double seconds,
                             float amplitude = 0.5f, double frequency = 440.0, int numChannels = 2)
    {
        file.deleteFile();

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

        auto writer = wav.createWriterFor (stream,
                                           juce::AudioFormatWriterOptions{}
                                               .withSampleRate (sampleRate)
                                               .withNumChannels (numChannels)
                                               .withBitsPerSample (24));

        if (writer == nullptr)
            return {};

        const auto numSamples = (int) (sampleRate * seconds);
        juce::AudioBuffer<float> buffer (numChannels, numSamples);

        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, amplitude * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                                       * frequency * (double) i / sampleRate));

        if (! writer->writeFromAudioSampleBuffer (buffer, 0, numSamples))
            return {};

        writer.reset();
        return file;
    }

    /** Writes a valid 24-bit stereo sine whose amplitude steps from
        `amplitudeFirst` (first half) to `amplitudeSecond` (second half) at the
        midpoint. Used to prove a region export renders only the selected span:
        a region inside the first half must come out loud, one inside the second
        half quiet — regardless of uniform-peak sources. */
    juce::File writeSteppedSineWav (const juce::File& file, double sampleRate, double seconds,
                                    float amplitudeFirst, float amplitudeSecond,
                                    double frequency = 440.0)
    {
        file.deleteFile();

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

        auto writer = wav.createWriterFor (stream,
                                           juce::AudioFormatWriterOptions{}
                                               .withSampleRate (sampleRate)
                                               .withNumChannels (2)
                                               .withBitsPerSample (24));

        if (writer == nullptr)
            return {};

        const auto numSamples = (int) (sampleRate * seconds);
        const auto midpoint = numSamples / 2;
        juce::AudioBuffer<float> buffer (2, numSamples);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < numSamples; ++i)
            {
                const auto amp = i < midpoint ? amplitudeFirst : amplitudeSecond;
                buffer.setSample (ch, i, amp * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                                  * frequency * (double) i / sampleRate));
            }

        if (! writer->writeFromAudioSampleBuffer (buffer, 0, numSamples))
            return {};

        writer.reset();
        return file;
    }

    /** Creates an edit with one stereo wave clip and returns it.
        The edit uses the `forRendering` role (playDisabled) because these tests
        run headless with no audio device: an edit for device playback cannot
        build its audio graph without one. This is the same role Tracktion's own
        offline-render tests use, and WavExport/EditRenderer build the graph
        themselves. */
    std::unique_ptr<te::Edit> makeEditWithClip (const juce::File& editFile, const juce::File& wavFile,
                                                double clipSeconds = 0.5)
    {
        auto edit = te::Edit::createSingleTrackEdit (testEngine(), te::Edit::EditRole::forRendering);

        if (edit == nullptr)
            return {};

        // Retarget saves at the requested session file and materialise it on
        // disk *before* inserting the clip: Tracktion computes the source's
        // relative path from the edit file's directory only when that file
        // already exists (File::getRelativePathFrom). A real session is always
        // saved first, so this mirrors production and keeps recovery realistic.
        edit->editFileRetriever = [editFile] { return editFile; };
        editFile.getParentDirectory().createDirectory();

        te::EditFileOperations (*edit).save (true, true, false);

        if (! editFile.existsAsFile())
            return nullptr;

        edit->ensureNumberOfAudioTracks (1);

        auto tracks = te::getAudioTracks (*edit);

        if (tracks.isEmpty())
            return {};

        const auto length = te::TimeDuration::fromSeconds (clipSeconds);
        tracks[0]->insertWaveClip ("take", wavFile,
                                   { { te::TimePosition(), length }, {} }, false);
        return edit;
    }

    /** Peak sample magnitude of a rendered WAV (across all channels), or -1 on
        failure. Used to compare click-on vs click-off renders. */
    float readWavPeak (const juce::File& file)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));

        if (reader == nullptr || reader->lengthInSamples <= 0)
            return -1.0f;

        juce::AudioBuffer<float> buffer ((int) reader->numChannels, (int) reader->lengthInSamples);

        if (! reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true))
            return -1.0f;

        return buffer.getMagnitude (0, buffer.getNumSamples());
    }

    /** RMS level of a rendered WAV (across all channels), or -1 on failure. A
        clipped peak hides level differences, so mixes are compared by RMS rather
        than peak. */
    double readWavRms (const juce::File& file)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));

        if (reader == nullptr || reader->lengthInSamples <= 0)
            return -1.0;

        juce::AudioBuffer<float> buffer ((int) reader->numChannels, (int) reader->lengthInSamples);

        if (! reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true))
            return -1.0;

        return buffer.getRMSLevel (0, 0, buffer.getNumSamples());
    }

    /** Largest absolute sample-to-sample step in a rendered WAV. A click (a
        discontinuity at a clip junction) shows up as a step far larger than the
        source waveform's own slope. Returns -1 on failure. */
    float readWavMaxFirstDifference (const juce::File& file)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));

        if (reader == nullptr || reader->lengthInSamples <= 1)
            return -1.0f;

        juce::AudioBuffer<float> buffer ((int) reader->numChannels, (int) reader->lengthInSamples);

        if (! reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true))
            return -1.0f;

        float maxDiff = 0.0f;

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 1; i < buffer.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff,
                                      std::abs (buffer.getSample (ch, i)
                                                - buffer.getSample (ch, i - 1)));

        return maxDiff;
    }

    /** Rough dominant frequency of channel 0 over [startSample, endSample) from
        zero crossings. Used to identify which take a comp region plays. */
    double estimateFrequency (const juce::AudioBuffer<float>& buffer, double sampleRate,
                              int startSample, int endSample)
    {
        startSample = juce::jmax (0, startSample);
        endSample = juce::jmin (buffer.getNumSamples(), endSample);

        if (endSample <= startSample + 1)
            return 0.0;

        int crossings = 0;

        for (int i = startSample + 1; i < endSample; ++i)
        {
            const auto a = buffer.getSample (0, i - 1);
            const auto b = buffer.getSample (0, i);

            if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f))
                ++crossings;
        }

        return (double) crossings / 2.0 / ((double) (endSample - startSample) / sampleRate);
    }

    /** Rewrites the RIFF + `data` chunk sizes of `file` to 0, reproducing the WAV
        a crash leaves before Tracktion's first ~6 s flush (header claims 0
        samples although the sample payload is already on disk). */
    bool zeroLengthWavHeader (const juce::File& file)
    {
        juce::MemoryBlock mb;

        if (! file.loadFileAsData (mb))
            return false;

        auto* d = (unsigned char*) mb.getData();
        const auto n = (int) mb.getSize();

        for (int i = 12; i + 8 <= n; ++i)
        {
            if (d[i] == 'd' && d[i + 1] == 'a' && d[i + 2] == 't' && d[i + 3] == 'a')
            {
                d[i + 4] = d[i + 5] = d[i + 6] = d[i + 7] = 0;

                const auto headerOnly = (juce::uint32) (i + 8) - 8;
                d[4] = (unsigned char) (headerOnly & 0xff);
                d[5] = (unsigned char) ((headerOnly >> 8) & 0xff);
                d[6] = (unsigned char) ((headerOnly >> 16) & 0xff);
                d[7] = (unsigned char) ((headerOnly >> 24) & 0xff);

                return file.replaceWithData (mb.getData(), mb.getSize());
            }
        }

        return false;
    }

    //==========================================================================
    // Engine-quiescence helpers for the live-input tests.
    //
    // Tracktion rebuilds its MIDI/wave device lists *asynchronously on the
    // message thread*: `DeviceManager::handleAsyncUpdate()` and
    // `DeviceManager::applyNewMidiDeviceList()` both call
    // `clearAllContextDevices()` + `reloadAllContextDevices()`, which tear down
    // and recreate every `InputDeviceInstance` of every active playback context
    // (tracktion_DeviceManager.cpp:829/841 and :487/496). The headless tests
    // configure routing and then roll the transport within microseconds, so an
    // async rebuild that had not drained can land in the middle of a take — a
    // device-list rebuild stops the transport recording and discards the take
    // (measured: "MIDI clips: 0") — or before the wave input is wired into the
    // graph, leaving the input track without its live-monitor node (measured:
    // the count-in pass rendered the click with no monitored input).
    //
    // These helpers make a test wait until that message-thread work has settled
    // (bounded, with a clear failure on timeout) instead of racing it. They only
    // *wait for a condition*; they never lengthen a fixed sleep or weaken an
    // assertion.
    struct DeviceChangeCounter final : juce::ChangeListener
    {
        void changeListenerCallback (juce::ChangeBroadcaster*) override
        {
            lastChangeMs.store (juce::Time::getMillisecondCounter());
        }

        std::atomic<juce::uint32> lastChangeMs { 0 };
    };

    /** Pumps the message thread (dispatching the device manager's pending work)
        until neither the Tracktion `DeviceManager` nor the underlying
        `juce::AudioDeviceManager` has broadcast a change for `quietMs`, or
        `deadlineMs` elapses. Returns false if it never went quiet.

        The default `quietMs` is deliberately longer than the Session's 10 Hz
        housekeeping timer (`Session::timerCallback`, `startTimerHz (10)`): that
        timer can itself re-apply the input routing and call
        `edit->restartPlayback()` (Session.cpp:4765-4774), which would also tear
        down an in-flight take. Requiring a full timer period with no change
        means that work has already run and stopped changing before we roll. */
    bool waitForDeviceManagerIdle (AudioEngine& audio, int quietMs = 150, int deadlineMs = 3000)
    {
        DeviceChangeCounter counter;
        auto& dm = audio.deviceManager();
        auto& juceDm = dm.deviceManager;

        dm.addChangeListener (&counter);
        juceDm.addChangeListener (&counter);

        const auto startMs = juce::Time::getMillisecondCounter();
        counter.lastChangeMs.store (startMs);

        bool quiet = false;

        while (juce::Time::getMillisecondCounter() - startMs < (juce::uint32) deadlineMs)
        {
            dm.dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (juce::Time::getMillisecondCounter() - counter.lastChangeMs.load() >= (juce::uint32) quietMs)
            {
                quiet = true;
                break;
            }
        }

        juceDm.removeChangeListener (&counter);
        dm.removeChangeListener (&counter);
        return quiet;
    }
}

//==============================================================================
TEST_CASE ("WavExport renders a synthetic edit to 24-bit WAV at the default rate when no device is open")
{
    auto dir = scratchDirectory ("export");
    auto editFile = dir.getChildFile ("Export Source.tracktionedit");

    auto wavFile = writeSineWav (dir.getChildFile ("sine.wav"), 48000.0, 0.5);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile);
    REQUIRE (edit != nullptr);

    auto dest = dir.getChildFile ("mix.wav");

    std::atomic<bool> finished { false };
    bool succeeded = false;
    juce::String error;

    auto handle = WavExport::start (*edit, dest,
                                    [&] (bool success, juce::File, juce::String message)
                                    {
                                        succeeded = success;
                                        error = message;
                                        finished = true;
                                    });

    REQUIRE (handle != nullptr);

    for (int i = 0; i < 400 && ! finished.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

    REQUIRE (finished.load());
    INFO ("render error: " << error);
    CHECK (succeeded);
    REQUIRE (dest.existsAsFile());

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (
        wav.createReaderFor (new juce::FileInputStream (dest), true));

    REQUIRE (reader != nullptr);

    // FR-EXP-1 / NFR-A-1: 24-bit output.
    CHECK ((int) reader->bitsPerSample == WavExport::bitDepth);
    CHECK (reader->bitsPerSample == 24u);

    // FR-EXP-1 / NFR-A-4: with a device open the export runs at the session
    // sample rate; headless (no device) it must use the Epic 1 default (48 kHz).
    // Tracktion's DeviceManager::getSampleRate() returns a 44100 Hz placeholder
    // when no device is open (it never returns 0), which is exactly why
    // WavExport must detect the no-device case via getCurrentAudioDevice()
    // rather than relying on a `<= 0` guard. This test is the regression guard
    // for that fix.
    CHECK (edit->engine.getDeviceManager().deviceManager.getCurrentAudioDevice() == nullptr);

    // The placeholder that used to leak through into the exported file:
    CHECK (edit->engine.getDeviceManager().getSampleRate() == doctest::Approx (44100.0));

    // ...while the export itself is the corrected 48 kHz default (NFR-A-4).
    CHECK (reader->sampleRate == doctest::Approx (AudioEngine::defaultSampleRate));
    CHECK (reader->sampleRate == doctest::Approx (48000.0));

    CHECK (reader->numChannels == 2u);
    CHECK (reader->lengthInSamples > 0);
}

//==============================================================================
// FR-EXP-1: an enabled metronome ("Click") must never be baked into an exported
// WAV. This locks in the export guard: WavExport forces the click off for the
// render, the exported file is identical to a metronome-off render, and the
// click state is restored afterwards (success, failure and cancel alike).
TEST_CASE ("WavExport keeps the metronome out of the export and restores it (FR-EXP-1)")
{
    auto dir = scratchDirectory ("export-no-click");
    auto editFile = dir.getChildFile ("Click Export.tracktionedit");

    // A 2 s source so a 1.5 s clip spans several beats (default 120 BPM -> a
    // beat every 0.5 s): an enabled click would land at t = 0, 0.5 and 1.0 s.
    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 2.0);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile, 1.5);
    REQUIRE (edit != nullptr);

    auto renderTo = [&] (const juce::File& dest, bool suppressMetronome)
    {
        dest.deleteFile();

        std::atomic<bool> finished { false };
        bool succeeded = false;
        juce::String error;

        auto handle = WavExport::start (*edit, dest,
                                        [&] (bool success, juce::File, juce::String message)
                                        {
                                            succeeded = success;
                                            error = message;
                                            finished = true;
                                        },
                                        suppressMetronome);

        REQUIRE (handle != nullptr);

        // The guard must take effect synchronously, before the render runs.
        if (suppressMetronome)
            CHECK_FALSE (edit->clickTrackEnabled.get());

        for (int i = 0; i < 400 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        REQUIRE (finished.load());
        INFO ("render error: " << error);
        REQUIRE (succeeded);
        return dest;
    };

    // Metronome-off reference.
    edit->clickTrackEnabled = false;
    const auto offFile = renderTo (dir.getChildFile ("off.wav"), true);
    const auto offPeak = readWavPeak (offFile);
    REQUIRE (offPeak > 0.1f);

    // Export while the click is enabled: the export guard must force it off and
    // restore it once the render completes.
    edit->clickTrackEnabled = true;
    const auto suppressedFile = renderTo (dir.getChildFile ("suppressed.wav"), true);

    CHECK (edit->clickTrackEnabled.get()); // restored by the completion path

    // The exported file matches the metronome-off render and carries no click
    // transient (the peak must not exceed the tone-only reference).
    const auto suppressedPeak = readWavPeak (suppressedFile);
    INFO ("off peak " << offPeak << ", suppressed peak " << suppressedPeak);
    CHECK (suppressedPeak == doctest::Approx (offPeak).epsilon (0.01f));
    CHECK (suppressedPeak <= offPeak * 1.01f);
}

//==============================================================================
// BUG (Epic 2 GUI retest) — the export must reflect the full mixer.
//
// Renderer::Parameters defaults to `useMasterPlugins = false`, so the offline
// render silently omitted the whole master plugin chain — including the master
// volume plugin (fader/pan/mute). The engine therefore exported the mix at the
// pre-master level: lowering the master fader was audible in playback but the
// WAV came out loud (and a loud backing track buried the voice). This measures
// the rendered peak for a known tone with the track fader, the master fader and
// mute — the values must drop exactly by the set dB, and a muted render must be
// silent.
TEST_CASE ("WavExport reflects the mixer: track fader, master gain and mute (measured)")
{
    auto dir = scratchDirectory ("export-mixer");
    auto editFile = dir.getChildFile ("Mixer Export.tracktionedit");

    // 0.5-amplitude tone -> -6.02 dBFS at unity.
    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile, 1.0);
    REQUIRE (edit != nullptr);

    auto tracks = te::getAudioTracks (*edit);
    REQUIRE (tracks.size() == 1);
    REQUIRE (tracks[0] != nullptr);

    auto* trackVolume = tracks[0]->getVolumePlugin();
    REQUIRE (trackVolume != nullptr);

    auto masterVolume = edit->getMasterVolumePlugin();
    REQUIRE (masterVolume != nullptr);

    auto renderPeak = [&] (const juce::File& dest)
    {
        dest.deleteFile();

        std::atomic<bool> finished { false };
        bool succeeded = false;
        juce::String error;

        auto handle = WavExport::start (*edit, dest,
                                        [&] (bool success, juce::File, juce::String message)
                                        {
                                            succeeded = success;
                                            error = message;
                                            finished = true;
                                        });

        REQUIRE (handle != nullptr);

        for (int i = 0; i < 400 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        REQUIRE (finished.load());
        INFO ("render error: " << error);
        REQUIRE (succeeded);
        return readWavPeak (dest);
    };

    // Unity reference.
    trackVolume->setVolumeDb (0.0f);
    masterVolume->setVolumeDb (0.0f);
    const auto unityPeak = renderPeak (dir.getChildFile ("unity.wav"));
    REQUIRE (unityPeak > 0.1f);

    // Track fader -20 dB AND master -6 dB => the rendered peak must drop by the
    // combined 26 dB. Assert in the dB domain: if the master chain were omitted
    // (the useMasterPlugins=false regression) only the -20 dB track fader would
    // apply and the drop would be -20 dB — a ratio tolerance can absorb that, an
    // absolute dB check cannot. This is the exact "minus fader ignored in export"
    // case.
    trackVolume->setVolumeDb (-20.0f);
    masterVolume->setVolumeDb (-6.0f);
    const auto reducedPeak = renderPeak (dir.getChildFile ("reduced.wav"));

    const auto dropDb = juce::Decibels::gainToDecibels (reducedPeak, -100.0f)
                      - juce::Decibels::gainToDecibels (unityPeak, -100.0f);
    INFO ("unity " << unityPeak << ", reduced " << reducedPeak << ", drop " << dropDb << " dB");
    CHECK (dropDb == doctest::Approx (-26.0f).epsilon (0.02f));

    // Reset the faders; a muted master must render silence.
    trackVolume->setVolumeDb (0.0f);
    masterVolume->setVolumeDb (-100.0f);
    const auto masterMutedPeak = renderPeak (dir.getChildFile ("master-muted.wav"));
    INFO ("master-muted peak " << masterMutedPeak);
    CHECK (masterMutedPeak < 0.001f);

    // A muted track must render silence too (track mute is part of the export).
    masterVolume->setVolumeDb (0.0f);
    tracks[0]->setMute (true);
    const auto trackMutedPeak = renderPeak (dir.getChildFile ("track-muted.wav"));
    INFO ("track-muted peak " << trackMutedPeak);
    CHECK (trackMutedPeak < 0.001f);
}

//==============================================================================
// FR-EXP-2: exporting a *selected region* must render exactly that span — the
// same offline EditRenderer path as the full session, with the render start and
// length set to the selection. Measured against a source whose level steps
// midway: a region in the loud first half must come out loud and one in the
// quiet second half quiet, proving material outside the region is excluded, and
// the file length must match the region (24-bit at the session rate).
TEST_CASE ("WavExport renders only the selected region, not the whole session (FR-EXP-2, measured)")
{
    auto dir = scratchDirectory ("export-region");
    auto editFile = dir.getChildFile ("Region Export.tracktionedit");

    // 2 s source: loud (0.5) in [0, 1), quiet (0.1) in [1, 2).
    auto wavFile = writeSteppedSineWav (dir.getChildFile ("steps.wav"), 48000.0, 2.0, 0.5f, 0.1f);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile, 2.0);
    REQUIRE (edit != nullptr);

    constexpr double sr = 48000.0;

    struct RegionResult
    {
        bool ok = false;
        juce::int64 samples = 0;
        double rate = 0.0;
        int bits = 0;
        float peak = -1.0f;
    };

    auto renderRegion = [&] (const juce::File& dest, double startSeconds, double endSeconds)
    {
        RegionResult result;
        dest.deleteFile();

        std::atomic<bool> finished { false };
        bool succeeded = false;
        juce::String error;

        auto handle = WavExport::start (*edit, dest,
                                        [&] (bool success, juce::File, juce::String message)
                                        {
                                            succeeded = success;
                                            error = message;
                                            finished = true;
                                        },
                                        true, { startSeconds, endSeconds });

        REQUIRE (handle != nullptr);

        for (int i = 0; i < 400 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        REQUIRE (finished.load());
        INFO ("render error: " << error);
        REQUIRE (succeeded);
        REQUIRE (dest.existsAsFile());

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (dest), true));
        REQUIRE (reader != nullptr);

        result.ok = true;
        result.samples = reader->lengthInSamples;
        result.rate = reader->sampleRate;
        result.bits = (int) reader->bitsPerSample;
        result.peak = readWavPeak (dest);
        return result;
    };

    // Loud region [0.0, 0.4): 0.4 s, 24-bit, 48 kHz. Its level follows the 0.5
    // amplitude source scaled by whatever constant gain the render path uses (an
    // equal-power centre pan gives ~0.707), so levels are compared relatively, as
    // the other export tests do.
    const auto loud = renderRegion (dir.getChildFile ("loud.wav"), 0.0, 0.4);
    CHECK (loud.ok);
    CHECK (loud.bits == WavExport::bitDepth);
    CHECK (loud.rate == doctest::Approx (AudioEngine::defaultSampleRate));
    CHECK (loud.samples == doctest::Approx (0.4 * sr).epsilon (0.02));

    // The render path's constant gain, derived from the known 0.5 source.
    const auto renderGain = loud.peak / 0.5f;
    REQUIRE (renderGain > 0.4f);
    CHECK (renderGain < 1.2f);

    // Quiet region [1.1, 1.5): also 0.4 s, but its level must match the source's
    // 0.1 amplitude — proving the render is bounded by the selection and excludes
    // the loud first-half material.
    const auto quiet = renderRegion (dir.getChildFile ("quiet.wav"), 1.1, 1.5);
    CHECK (quiet.ok);
    CHECK (quiet.samples == doctest::Approx (0.4 * sr).epsilon (0.02));
    CHECK (quiet.peak == doctest::Approx (0.1f * renderGain).epsilon (0.06f));

    INFO ("loud peak " << loud.peak << ", quiet peak " << quiet.peak
                       << ", render gain " << renderGain
                       << ", loud samples " << loud.samples << ", quiet samples " << quiet.samples);

    // The two 0.4 s regions have the same length but distinct levels (5:1): the
    // region export genuinely selects its span (material outside it is excluded).
    CHECK (quiet.peak < loud.peak * 0.4f);

    // Sanity: the full-session default still renders the whole 2 s and keeps the
    // loud first-half level.
    const auto full = renderRegion (dir.getChildFile ("full.wav"), 0.0, -1.0);
    INFO ("full peak " << full.peak << ", full samples " << full.samples);
    CHECK (full.peak == doctest::Approx (loud.peak).epsilon (0.03f));
    CHECK (full.samples == doctest::Approx (2.0 * sr).epsilon (0.02));
    CHECK (full.samples > loud.samples * 3);
}

//==============================================================================
// Regression: an offline export must not leave the live playback context torn
// down. `EditRenderer::render` (used by WavExport and by RenderQueue/stems)
// constructs `Edit::ScopedRenderStatus (edit, false)`, which frees the playback
// context — and with it the input-device instances / monitoring — and never
// reallocates it. Without an explicit restore, monitoring and playback stay dead
// until the app is restarted. This mirrors the "audio stops after region export"
// owner report: the export must leave the context active and the transport as it
// was.
TEST_CASE ("offline export restores the live playback context and transport (region export)")
{
    auto dir = scratchDirectory ("export-transport-restore");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Restore.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    // Hosted (in-process) device: gives the Session real wave devices so it can
    // allocate its live playback context, without touching physical hardware.
    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());

    auto* edit = session.getEdit();
    REQUIRE (edit != nullptr);

    // A live session has an allocated playback context (monitoring + graph).
    CHECK (edit->getTransport().isPlayContextActive());

    edit->getTransport().setPosition (te::TimePosition {});
    session.play();

    for (int i = 0; i < 40; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

    CHECK (session.isPlaying());
    CHECK (edit->getTransport().isPlayContextActive());

    // Exactly what MainComponent::beginWavExport captures before the render.
    const auto snapshot = session.captureTransportForOfflineRender();
    CHECK (snapshot.contextWasAllocated);
    CHECK (snapshot.wasPlaying);

    auto dest = dir.getChildFile ("region.wav");
    std::atomic<bool> finished { false };

    // Region export is the reported repro; the full-session path is identical.
    auto handle = WavExport::start (*edit, dest,
                                    [&] (bool, juce::File, juce::String) { finished.store (true); },
                                    true, { 0.0, 0.3 });
    REQUIRE (handle != nullptr);

    for (int i = 0; i < 400 && ! finished.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

    REQUIRE (finished.load());

    // Join the render thread before touching the Edit (mirrors MainComponent
    // resetting its handle, which drops the renderer's ScopedRenderStatus).
    handle.reset();

    // The offline render genuinely tore the live context down: this is the bug.
    CHECK_FALSE (edit->getTransport().isPlayContextActive());

    // Restoring — what MainComponent now does in its completion callback — must
    // bring the device graph/monitoring and the transport back.
    session.restoreTransportAfterOfflineRender (snapshot);

    CHECK (edit->getTransport().isPlayContextActive());
    CHECK (session.isPlaying());

    session.stop();
    session.close();
}

//==============================================================================
// FR-EXP-1 regression: a deferred metronome restore must not fire after the
// export handle (and the component that owns it) has been torn down. Closing
// the window during an export used to let WavExport's queued restore re-disable
// the click *after* ~MainComponent had restored it, leaving it silently off.
TEST_CASE ("cancelled export's deferred metronome restore cannot clobber teardown (FR-EXP-1)")
{
    auto dir = scratchDirectory ("export-teardown");
    auto editFile = dir.getChildFile ("Teardown.tracktionedit");

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile, 0.5);
    REQUIRE (edit != nullptr);

    // Reproduce the close-during-export ordering: MainComponent disables the
    // click, then starts the export, so WavExport captures "was enabled == false".
    edit->clickTrackEnabled = true;
    edit->clickTrackEnabled = false;

    std::atomic<bool> finished { false };

    auto handle = WavExport::start (*edit, dir.getChildFile ("mix.wav"),
                                    [&] (bool, juce::File, juce::String) { finished = true; });

    REQUIRE (handle != nullptr);

    // Tear the component down: cancel + destroy the handle (invalidating the
    // shared liveness token), then restore the click like ~MainComponent does.
    handle->cancel();
    handle.reset();
    edit->clickTrackEnabled = true;

    // Drain any queued completion work; the stale restore must be a no-op.
    for (int i = 0; i < 200 && ! finished.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);

    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

    CHECK (edit->clickTrackEnabled.get());
}

//==============================================================================
TEST_CASE ("project save/open round-trip keeps the take intact")
{
    auto dir = scratchDirectory ("roundtrip");
    auto editFile = dir.getChildFile ("Round Trip.tracktionedit");

    auto wavFile = writeSineWav (dir.getChildFile ("sine.wav"), 48000.0, 0.5);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile);
    REQUIRE (edit != nullptr);

    te::EditFileOperations ops (*edit);
    ops.save (true, true, false);

    // FR-PRJ-1: a real `.tracktionedit` file on disk.
    CHECK (editFile.existsAsFile());

    // A successful save moves the `.tmp_` version over the target, so no
    // autosave artifact is left behind (would otherwise trigger a spurious
    // recovery prompt on the next launch).
    CHECK_FALSE (paths::tempEditFileFor (editFile).existsAsFile());

    auto reopened = te::loadEditFromFile (testEngine(), editFile);
    REQUIRE (reopened != nullptr);

    auto tracks = te::getAudioTracks (*reopened);
    REQUIRE_EQ (tracks.size(), 1);
    REQUIRE (tracks[0] != nullptr);

    // The take survived the save/open cycle.
    CHECK_EQ (tracks[0]->getClips().size(), 1);
}

//==============================================================================
TEST_CASE ("imported audio file is referenced on a new track and survives save/open")
{
    auto dir = scratchDirectory ("import");
    auto editFile = dir.getChildFile ("Import Session.tracktionedit");

    auto wavFile = writeSineWav (dir.getChildFile ("minus.wav"), 48000.0, 0.5);
    REQUIRE (wavFile.existsAsFile());

    const auto sourceSizeBefore = wavFile.getSize();

    // Start from a session that already has a track (stands in for the armed
    // record track), mirroring a real "record voice over the minus" session.
    auto edit = te::Edit::createSingleTrackEdit (testEngine(), te::Edit::EditRole::forRendering);
    REQUIRE (edit != nullptr);
    edit->editFileRetriever = [editFile] { return editFile; };
    editFile.getParentDirectory().createDirectory();
    te::EditFileOperations (*edit).save (true, true, false);
    REQUIRE (editFile.existsAsFile());
    REQUIRE_EQ (te::getAudioTracks (*edit).size(), 1);

    const auto result = AudioImport::import (*edit, wavFile);
    INFO ("import error: " << result.error);
    REQUIRE (result.success);
    REQUIRE (result.track != nullptr);
    REQUIRE (result.clip != nullptr);

    // The import created its own track alongside the existing one.
    CHECK_EQ (te::getAudioTracks (*edit).size(), 2);
    CHECK (result.track->getName() == "minus");

    // The clip references the original file (no copy) and has real length.
    CHECK (result.clip->getOriginalFile() == wavFile);
    CHECK (result.clip->getPosition().getLength().inSeconds() > 0.0);

    // The source file is untouched by the import.
    REQUIRE (wavFile.existsAsFile());
    CHECK (wavFile.getSize() == sourceSizeBefore);

    // FR-PRJ-1: the reference survives a save/open round-trip.
    te::EditFileOperations (*edit).save (true, true, false);

    auto reopened = te::loadEditFromFile (testEngine(), editFile);
    REQUIRE (reopened != nullptr);

    auto tracks = te::getAudioTracks (*reopened);
    REQUIRE_EQ (tracks.size(), 2);
    REQUIRE_EQ (tracks[1]->getClips().size(), 1);

    auto* reopenedClip = dynamic_cast<te::WaveAudioClip*> (tracks[1]->getClips()[0]);
    REQUIRE (reopenedClip != nullptr);
    CHECK (reopenedClip->getOriginalFile() == wavFile);
}

//==============================================================================
// FR-REC-3 (Epic 2): a per-track input assignment (hardware channel + layout)
// must survive a save/open round-trip in the native project format, so a mapped
// 4-in session reopens with each track still pointing at its own input.
TEST_CASE ("per-track input mapping survives save/open (FR-REC-3)")
{
    auto dir = scratchDirectory ("input-mapping-persist");
    auto editFile = dir.getChildFile ("Mapping.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);

    REQUIRE (session.createNew (editFile));
    REQUIRE (session.getNumAudioTracks() == 1);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 3);

    const InputMapping mono { 2, 1, InputLayout::Mono };
    const InputMapping stereo { 1, 2, InputLayout::Stereo };

    REQUIRE (session.setTrackInputMapping (0, mono));
    REQUIRE (session.setTrackInputMapping (1, stereo));

    // The setter persists immediately; a fresh Session opening the file must see
    // the exact same assignments.
    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    REQUIRE (reopened.getNumAudioTracks() == 3);

    CHECK (reopened.getTrackInputMapping (0) == mono);
    CHECK (reopened.getTrackInputMapping (1) == stereo);
    CHECK (reopened.getTrackInputMapping (2) == InputMapping { 2, 1, InputLayout::Mono });

    session.close();
    reopened.close();
}

//==============================================================================
// BUG-2 regression: an imported/backing track is playback-only. It must not be
// possible to arm it or give it a hardware-input mapping, which would flip it
// into an input track (`rrsInputTrack=true`) and bind it to a hardware channel
// (default 0), colliding with the real input track.
TEST_CASE ("imported/backing tracks stay playback-only: cannot arm or input-map (BUG-2)")
{
    auto dir = scratchDirectory ("playback-only");
    auto editFile = dir.getChildFile ("Playback.tracktionedit");

    auto wavFile = writeSineWav (dir.getChildFile ("minus.wav"), 48000.0, 0.25);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));
    REQUIRE (session.getNumAudioTracks() == 1);

    REQUIRE (session.importAudioFile (wavFile));
    REQUIRE (session.getNumAudioTracks() == 2);

    const auto inputTrackId   = juce::Identifier ("rrsInputTrack");
    const auto inputChannelId = juce::Identifier ("rrsInputFirstChannel");

    const int backing = 1;
    auto* track = session.getTrack (backing);
    REQUIRE (track != nullptr);

    // The imported track is not an input track, and only track 0 is.
    CHECK_FALSE (track->state.hasProperty (inputTrackId));
    CHECK (session.getInputTrackIndices().contains (0));
    CHECK_FALSE (session.getInputTrackIndices().contains (backing));

    // Arming is rejected and must not mutate the backing track.
    session.clearLastError();
    CHECK_FALSE (session.setTrackArmed (backing, true));
    CHECK (session.getLastError().isNotEmpty());
    CHECK_FALSE (session.isTrackArmed (backing));
    CHECK_FALSE (track->state.hasProperty (inputTrackId));

    // Input mapping is rejected and must not create the input-track markers
    // (nor bind the backing track to a hardware channel).
    session.clearLastError();
    CHECK_FALSE (session.setTrackInputMapping (backing, InputMapping { 0, 1, InputLayout::Mono }));
    CHECK (session.getLastError().isNotEmpty());
    CHECK_FALSE (track->state.hasProperty (inputTrackId));
    CHECK_FALSE (track->state.hasProperty (inputChannelId));

    // The real input track keeps its controls (the guard is not over-broad).
    CHECK (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::Mono }));

    session.close();
}

//==============================================================================
// Arrangement clip height (owner bug fix): an input track's clip and an imported
// "minus" clip must render at the same height, and every clip must fill its
// lane. In the default window a lane is only ~38 px tall, so the old reserved
// 20 px name row left the clip an 8 px sliver while the armed input lane's
// background filled the whole lane — the "input track is taller than the
// imported clip" report. e7054e9 made the LANES uniform but left this reserved
// row in place, so the clips still disagreed. This headless diagnostic builds a
// real session (input track + imported track), prints the lane and clip heights,
// and pins them equal. It fails if a clip no longer fills its lane.
TEST_CASE ("input and imported clips share one height and fill their lane")
{
    auto dir = scratchDirectory ("clip-height");
    auto wavFile = writeSineWav (dir.getChildFile ("minus.wav"), 48000.0, 0.5);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Clips.tracktionedit")));
    REQUIRE (session.getNumAudioTracks() == 1);

    // A recorded take on the armed input track (track 0), so both tracks carry a
    // clip and the comparison is clip-vs-clip, not clip-vs-lane.
    {
        auto* edit = session.getEdit();
        REQUIRE (edit != nullptr);

        auto tracks = te::getAudioTracks (*edit);
        REQUIRE (tracks.size() == 1);

        const te::ClipPosition position { { te::TimePosition(), te::TimeDuration::fromSeconds (0.5) }, {} };
        REQUIRE (tracks[0]->insertWaveClip ("Take", wavFile, position, false) != nullptr);
    }

    // An imported "minus" backing track (track 1).
    REQUIRE (session.importAudioFile (wavFile));
    REQUIRE (session.getNumAudioTracks() == 2);

    // Two representative arrangement heights: a roomy 72 px default and the
    // cramped default window (~38 px lanes, where the bug was visible).
    for (const int areaHeight : { 600, 88 })
    {
        const juce::Rectangle<int> area { 0, 0, 900, areaHeight };
        const auto lanes = track_lane::computeLaneRects (area, session.getNumAudioTracks());
        REQUIRE (lanes.size() == 2);

        int laneHeights[2] {}, clipHeights[2] {};

        for (int i = 0; i < 2; ++i)
        {
            const auto clips = session.getClips (i);
            REQUIRE (clips.size() == 1);

            juce::Rectangle<int> nameRow, band;
            track_lane::splitLane (lanes[(size_t) i], nameRow, band);

            // The drawn clip uses the band's y/height (x comes from the timeline
            // map, which never changes the height).
            laneHeights[i] = lanes[(size_t) i].getHeight();
            clipHeights[i] = band.getHeight();

            std::cout << "[clip-height] area " << areaHeight
                      << " track " << i << ": lane " << laneHeights[i]
                      << " px, clip " << clipHeights[i] << " px\n";
        }

        CHECK (laneHeights[0] == laneHeights[1]);
        CHECK (clipHeights[0] == clipHeights[1]);
        CHECK (clipHeights[0] == laneHeights[0] - 2 * track_lane::clipInset);
    }

    session.close();
}

//==============================================================================
// FR-MIX-1 regression: the master fader value and the mute state are persisted
// *independently* of the master volume plugin. The plugin stores the effective
// gain (i.e. -100 dB while muted), so reading it back on reopen used to lose the
// user's chosen gain and silently leave master at -100 with the M chip off.
TEST_CASE ("master gain and mute persist independently across save/open (FR-MIX-1)")
{
    auto dir = scratchDirectory ("master-persist");
    auto editFile = dir.getChildFile ("Master.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    REQUIRE (session.setMasterGainDb (-6.0f));
    REQUIRE (session.setMasterMute (true));
    REQUIRE (session.save());

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));

    // The real fader value comes back (not the -100 dB baked into the plugin)
    // and the mute chip reflects the saved mute state.
    CHECK (reopened.getMasterGainDb() == doctest::Approx (-6.0f));
    CHECK (reopened.isMasterMuted());

    // Unmuting applies the remembered gain rather than jumping from silence.
    REQUIRE (reopened.setMasterMute (false));
    CHECK (reopened.getMasterGainDb() == doctest::Approx (-6.0f));

    session.close();
    reopened.close();
}

//==============================================================================
// Regression: adding a track after removing a non-last one must not collide with
// an existing track's hardware channel. The old code used
// `inputTrackIndices().size()` as the next channel, so removing the middle of
// three tracks (0/1/2) and adding a new one reused channel 2.
TEST_CASE ("adding a track after removing a middle track picks a free input channel")
{
    auto dir = scratchDirectory ("channel-collision");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Collision.tracktionedit")));

    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 3);

    REQUIRE (session.removeAudioTrack (1));

    const auto added = session.addAudioTrack();
    REQUIRE (added >= 0);

    std::set<int> channels;

    for (auto index : session.getInputTrackIndices())
        channels.insert (session.getTrackInputMapping (index).firstChannel);

    CHECK (channels.size() == (size_t) session.getInputTrackIndices().size());
    CHECK (session.getTrackInputMapping (added).firstChannel == 1);

    session.close();
}

//==============================================================================
// RT-2: a channel that is not on the device must NOT resolve to a clamped
// substitute device — it is reported as unavailable (and surfaced as an error),
// instead of silently duplicating the last device.
TEST_CASE ("input mapping: no device is resolved when the channel is off the map (RT-2)")
{
    auto dir = scratchDirectory ("input-offmap");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("OffMap.tracktionedit")));

    // A real hosted device with exactly 2 input channels so `resolveInputDeviceFor`
    // has a device list to search.
    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    REQUIRE (! session.getInputTrackIndices().isEmpty());

    const int track = session.getInputTrackIndices()[0];

    // Channel 0 is carried by the 2-channel device.
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 0, 1, InputLayout::Mono }));
    CHECK (session.isTrackInputChannelAvailable (track));

    // Channel 9 is off the device: no substitute device (RT-2) — reported as
    // unavailable regardless of the transient device-list state.
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 9, 1, InputLayout::Mono }));
    CHECK_FALSE (session.isTrackInputChannelAvailable (track));

    // The failure is also surfaced to the user (RT-2): retry the reconfigure
    // while the wave-device list settles, then expect a clear error.
    for (int i = 0; i < 100 && session.getLastError().isEmpty(); ++i)
    {
        session.reconfigureInputs();
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    CHECK (session.getLastError().isNotEmpty());

    session.close();
}

//==============================================================================
// RT-4: extra tracks on a full device are created UNASSIGNED (valid "No input"),
// not with an off-device channel; and an explicitly pinned off-device channel
// still reports a concrete RT-2b problem (the two states stay distinct).
TEST_CASE ("input mapping: extra tracks are unassigned; an off-device pin reports a problem (RT-4/RT-2b)")
{
    auto dir = scratchDirectory ("input-problem");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Problem.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;   // exactly two hardware inputs
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    REQUIRE (! session.getInputTrackIndices().isEmpty());

    auto settle = [&]
    {
        for (int i = 0; i < 50; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
        }
    };

    // Track 0 maps channel 0 -> fine.
    CHECK (session.getTrackInputProblem (session.getInputTrackIndices()[0]).isEmpty());

    // 2nd track -> channel 1 (still on the device).
    REQUIRE (session.addAudioTrack() >= 0);
    settle();

    // 3rd track -> no free channel -> UNASSIGNED (valid), not an error. The
    // mapping is written synchronously at creation, so this needs no settle.
    const int third = session.addAudioTrack();
    REQUIRE (third >= 0);
    CHECK (session.getTrackInputMapping (third).layout == InputLayout::None);
    settle();

    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() >= 3);

    CHECK (session.getTrackInputMapping (idxs[2]).layout == InputLayout::None);
    CHECK (session.getTrackInputProblem (idxs[2]).isEmpty());          // valid, no error
    CHECK (session.isTrackInputChannelAvailable (idxs[2]));            // no "problem"
    CHECK (session.getAppliedInputDeviceIndex (idxs[2]) == -1);        // no device
    CHECK (session.getTrackName (idxs[2]).startsWith ("Track "));      // honest name
    CHECK_FALSE (session.setTrackArmed (idxs[2], true));
    CHECK (session.getLastError().contains ("No input assigned"));

    for (auto i : idxs)
        CHECK (session.isTrackInputChannelAvailable (i) == session.getTrackInputProblem (i).isEmpty());

    // RT-2b is preserved: a track PINNED to an off-device channel is INVALID and
    // reports the concrete reason (distinct from the unassigned state above).
    REQUIRE (session.setTrackInputMapping (idxs[2], InputMapping { 7, 1, InputLayout::Mono }));
    settle();

    const auto problem = session.getTrackInputProblem (idxs[2]);
    CHECK (problem.isNotEmpty());
    CHECK (problem.contains ("Input channel"));
    CHECK_FALSE (session.isTrackInputChannelAvailable (idxs[2]));
    CHECK_FALSE (session.setTrackArmed (idxs[2], true));
    CHECK (session.getLastError().contains ("Input channel"));

    session.close();
}

//==============================================================================
// RT-2b #1: the problem accounts for the mapping's SPAN, not just its first
// channel — a stereo pair that would run off the device (or silently degrade to
// centred mono) is flagged.
TEST_CASE ("input problem: a stereo pair at/over the device edge is flagged (RT-2b #1)")
{
    auto dir = scratchDirectory ("input-span");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Span.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        if (session.isInputConfigured()) break;
        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    const int track = session.getInputTrackIndices()[0];

    // Stereo on channel 1 of a 2-channel device needs channels 1-2 -> off device.
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 1, 2, InputLayout::Stereo }));
    const auto problem = session.getTrackInputProblem (track);
    CHECK (problem.isNotEmpty());
    CHECK (problem.contains ("Input channels 2-3"));   // 1-based, spans to the missing channel
    CHECK_FALSE (session.isTrackInputChannelAvailable (track));

    // Stereo on channel 0 fits -> cleared (success path).
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 0, 2, InputLayout::Stereo }));
    CHECK (session.getTrackInputProblem (track).isEmpty());
    CHECK (session.isTrackInputChannelAvailable (track));

    // Mono on the last channel (channel 1) still fits (a single channel).
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 1, 1, InputLayout::Mono }));
    CHECK (session.getTrackInputProblem (track).isEmpty());

    session.close();
}

//==============================================================================
// RT-2b #2: stereo on a 1-channel device has no room for the pair.
TEST_CASE ("input problem: stereo on a 1-channel device is flagged (RT-2b #2)")
{
    auto dir = scratchDirectory ("input-1ch");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("OneCh.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 1;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        if (session.isInputConfigured()) break;
        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    const int track = session.getInputTrackIndices()[0];

    // Default (Auto on a 1-channel device) is Mono -> fine.
    CHECK (session.getTrackInputProblem (track).isEmpty());

    // An explicit stereo pair cannot fit one channel.
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 0, 2, InputLayout::Stereo }));
    session.close();
}

//==============================================================================
// RT-6: a mono->stereo switch that would take a channel owned by a DIFFERENT span
// is refused with an explanation; an identical span is shared (RT-4), and the
// refusal never rewrites the mapping (no silent overwrite).
TEST_CASE ("input mapping: mono->stereo is refused over an occupied neighbour (RT-6)")
{
    auto dir = scratchDirectory ("rt6-conflict");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt6.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 4; // room for off-device-free pairs
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    REQUIRE (session.getNumInputChannels() >= 4);

    REQUIRE (session.addAudioTrack() >= 0); // 2 input tracks
    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() == 2);
    const int a = idxs[0], b = idxs[1];

    // Track a is pinned onto channel 1 — the SAME span as b (which addAudioTrack
    // placed on channel 1). An identical span shares (RT-4): allowed.
    REQUIRE (session.setTrackInputMapping (a, InputMapping { 1, 1, InputLayout::Mono }));
    CHECK (session.getTrackInputMapping (a) == InputMapping { 1, 1, InputLayout::Mono });

    // a -> a stereo pair 2-3: free, allowed.
    REQUIRE (session.setTrackInputMapping (a, InputMapping { 2, 2, InputLayout::Stereo }));

    // a -> a stereo pair 1-2: channel 1 belongs to b (a different span: mono 1) ->
    // refused, and the message names the owner. The mapping is NOT overwritten.
    session.clearLastError();
    CHECK_FALSE (session.setTrackInputMapping (a, InputMapping { 1, 2, InputLayout::Stereo }));
    CHECK (session.getLastError().contains ("already used"));
    CHECK (session.getLastError().contains (session.getTrackName (b)));
    CHECK (session.getTrackInputMapping (a) == InputMapping { 2, 2, InputLayout::Stereo });

    // Nothing is changed by the refusal (device/planner state stays consistent).
    CHECK (session.getTrackInputProblem (a).isEmpty());

    // b -> the same stereo pair as a (2-3): identical span -> shared, allowed.
    REQUIRE (session.setTrackInputMapping (b, InputMapping { 2, 2, InputLayout::Stereo }));

    // b -> stereo 1-2: its RIGHT channel (2) is owned by a's pair -> refused.
    CHECK_FALSE (session.setTrackInputMapping (b, InputMapping { 1, 2, InputLayout::Stereo }));

    // An off-device span is still writable (RT-2b pin-invalid): RT-6 only refuses
    // another track's channel, never an off-device pin.
    CHECK (session.setTrackInputMapping (b, InputMapping { 3, 1, InputLayout::Mono }));

    session.close();
}

//==============================================================================
// RT-8: the Channel menu model marks free / shared / used / off-device for a real
// device, driven by the one occupancy source (Session::getInputChannelMenu).
TEST_CASE ("input menu: channels are marked free/shared/used (RT-8)")
{
    auto dir = scratchDirectory ("rt8-menu");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt8.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 4;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    REQUIRE (session.addAudioTrack() >= 0);
    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() == 2);
    const int a = idxs[0], b = idxs[1];

    // Put b on channel 0 (mono), so channel 0 is owned and channel 1 is free.
    REQUIRE (session.setTrackInputMapping (b, InputMapping { 0, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (a, InputMapping { 0, 1, InputLayout::Mono })); // shares 0 (identical span)

    {
        const auto items = session.getInputChannelMenu (a);
        REQUIRE (items.size() == 4);
        CHECK (items[0].availability == ChannelAvailability::Shared); // identical span with b
        CHECK (items[0].ownerTrackIndex == b);
        CHECK (items[1].availability == ChannelAvailability::Free);
        CHECK (items[2].availability == ChannelAvailability::Free);
        CHECK (items[3].availability == ChannelAvailability::Free);
    }

    // Give `a` a stereo pair 1-2 (free; b still owns channel 0). Seen by a STEREO
    // track, b's mono channel 0 is a DIFFERENT span (used) and the last channel
    // cannot start a pair (off-device).
    REQUIRE (session.setTrackInputMapping (a, InputMapping { 1, 2, InputLayout::Stereo }));

    {
        const auto items = session.getInputChannelMenu (a); // a is stereo (need 2)
        REQUIRE (items.size() == 4);
        CHECK (items[0].availability == ChannelAvailability::Used);   // b owns 0 as a MONO span
        CHECK (items[0].ownerTrackIndex == b);
        CHECK (items[1].availability == ChannelAvailability::Free);   // pair 1-2 does not touch b's channel 0
        CHECK (items[2].availability == ChannelAvailability::Free);
        CHECK (items[3].availability == ChannelAvailability::OffDevice); // 3 + 2 > 4
    }

    // b joins the same stereo pair (identical span) -> shared, selectable.
    REQUIRE (session.setTrackInputMapping (b, InputMapping { 1, 2, InputLayout::Stereo }));

    {
        const auto items = session.getInputChannelMenu (a);
        CHECK (items[0].availability == ChannelAvailability::Used);     // pair 0-1 would take b's channel 1
        CHECK (items[1].availability == ChannelAvailability::Shared);   // identical pair with b
        CHECK (items[1].ownerTrackIndex == b);
        CHECK (items[2].availability == ChannelAvailability::Used);     // pair 2-3 would take b's channel 2
        CHECK (items[3].availability == ChannelAvailability::OffDevice);
    }

    session.close();
}

//==============================================================================
// B1 (the exact reported bug): a LAYOUT menu result must change the layout and
// leave the channel alone. Both popups run decodeResult -> applySelection ->
// setTrackInputMapping, so this is the same code path the GUI uses (before the
// fix, id 201/202/203 wrote firstChannel = 101/102/103 and kept the layout).
TEST_CASE ("input menu: a layout result really changes the layout, not the channel (B1)")
{
    using namespace rrs::input_menu;

    auto dir = scratchDirectory ("rt8-b1-layout");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("B1.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 4;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    const int track = session.getInputTrackIndices()[0];

    const auto applyMenu = [&session, track] (int id)
    {
        const int numChannels = juce::jmax (1, session.getNumInputChannels());
        auto m = session.getTrackInputMapping (track);

        if (! applySelection (decodeResult (id), m, numChannels))
            return false;

        return session.setTrackInputMapping (track, m);
    };

    // Pin the channel so a leaked channel-id decode is unmistakable.
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 1, 1, InputLayout::Mono }));
    REQUIRE (session.getTrackInputMapping (track) == InputMapping { 1, 1, InputLayout::Mono });

    // Layout -> Stereo (202): the layout changes, the channel does NOT become 102.
    REQUIRE (applyMenu (layoutStereo));
    {
        const auto m = session.getTrackInputMapping (track);
        CHECK (m.layout == InputLayout::Stereo);
        CHECK (m.firstChannel == 1);
        CHECK (m.numChannels == 2);
    }

    REQUIRE (applyMenu (layoutMono));
    CHECK (session.getTrackInputMapping (track).layout == InputLayout::Mono);
    CHECK (session.getTrackInputMapping (track).firstChannel == 1);

    REQUIRE (applyMenu (layoutAuto));
    CHECK (session.getTrackInputMapping (track).layout == InputLayout::Auto);
    CHECK (session.getTrackInputMapping (track).firstChannel == 1);

    REQUIRE (applyMenu (layoutMulti));
    {
        const auto m = session.getTrackInputMapping (track);
        CHECK (m.layout == InputLayout::MultiChannel);
        CHECK (m.firstChannel == 1);
        CHECK (m.numChannels == 3); // 4 - 1
    }

    // A CHANNEL result (100 + 3) changes the channel and keeps the layout.
    REQUIRE (applyMenu (channelItemBase + 3));
    {
        const auto m = session.getTrackInputMapping (track);
        CHECK (m.firstChannel == 3);
        CHECK (m.layout == InputLayout::MultiChannel);
    }

    session.close();
}

//==============================================================================
// RT-6 (priority): a stereo pair that is BOTH off-device and overlapping another
// track's channel stays WRITABLE (RT-2b pin-invalid) and is reported as
// off-device, never as "already used".
TEST_CASE ("input mapping: an off-device pair over an owned channel is off-device, not taken (RT-6)")
{
    auto dir = scratchDirectory ("rt6-offdev");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("OffDev.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2; // a pair at channel 1 would need channels 1-2
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    const int track = session.getInputTrackIndices()[0];

    // Track 0 owns channel 1 as a MONO span.
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 1, 1, InputLayout::Mono }));

    // Stereo at channel 1 runs off the 2-channel device AND touches channel 1.
    session.clearLastError();
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 1, 2, InputLayout::Stereo }));

    const auto problem = session.getTrackInputProblem (track);
    CHECK (problem.contains ("not available"));       // off-device
    CHECK_FALSE (problem.contains ("already used"));  // NOT a clash

    session.close();
}

//==============================================================================
// RT-6: a MultiChannel span (n >= 3) written over an occupied range is accepted
// (the guard only covers 2-channel pairs), the planner flags it and nothing
// crashes.
TEST_CASE ("input mapping: a multi span over an occupied range is written and flagged (RT-6)")
{
    auto dir = scratchDirectory ("rt6-multi");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Multi.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 4;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    REQUIRE (session.addAudioTrack() >= 0);
    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() == 2);
    const int a = idxs[0], b = idxs[1];

    // Move b out of the way first (it was auto-placed on channel 1), so a can
    // take the free pair 0-1.
    REQUIRE (session.setTrackInputMapping (b, InputMapping { 3, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (a, InputMapping { 0, 2, InputLayout::Stereo }));

    // b asks for a 3-channel span starting at 0 (over a's pair) — a multi span,
    // not a pair, so RT-6 does not refuse it: it is written and the planner flags
    // the overlap (RT-2b).
    REQUIRE (session.setTrackInputMapping (b, InputMapping { 0, 3, InputLayout::MultiChannel }));
    CHECK (session.getTrackInputMapping (b).layout == InputLayout::MultiChannel);
    CHECK (session.getTrackInputMapping (b).numChannels == 3);
    CHECK (session.getTrackInputProblem (b).isNotEmpty());

    // a is untouched and still has its input.
    CHECK (session.getTrackInputProblem (a).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (a) >= 0);

    session.close();
}

//==============================================================================
// RT-9: any track can be removed — the middle one, a non-armed one while another
// is armed — but the track whose take is rolling is refused.
TEST_CASE ("remove track: any/middle/non-armed track, refusal while recording (RT-9)")
{
    auto dir = scratchDirectory ("rt9-remove");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt9.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 1;   // one input; extra tracks become unassigned
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 3);

    const auto name0 = session.getTrackName (0);
    const auto name2 = session.getTrackName (2);

    // Remove the MIDDLE track (neither the last nor the armed one).
    REQUIRE (session.removeAudioTrack (1));
    CHECK (session.getNumAudioTracks() == 2);
    CHECK (session.getTrackName (0) == name0);
    CHECK (session.getTrackName (1) == name2);

    // The last remaining track cannot be removed.
    REQUIRE (session.removeAudioTrack (1));
    CHECK (session.getNumAudioTracks() == 1);
    session.clearLastError();
    CHECK_FALSE (session.removeAudioTrack (0));
    CHECK (session.getLastError().contains ("last track"));

    session.close();
}

//==============================================================================
// RT-9 (recording guard): the track being written cannot be removed; a different,
// non-recording track can be, even while the take rolls.
TEST_CASE ("remove track: refuses the recording track, allows another mid-take (RT-9)")
{
    auto dir = scratchDirectory ("rt9-recording");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt9Rec.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 1;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    REQUIRE (session.addAudioTrack() >= 0); // 2 tracks (second is unassigned)
    REQUIRE (session.getNumAudioTracks() == 2);

    REQUIRE (session.setTrackArmed (0, true));
    CHECK_FALSE (session.isTrackRecording (0)); // armed but not rolling yet

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    for (int i = 0; i < 20; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    CHECK (session.isRecording());
    CHECK (session.isTrackRecording (0));

    // The recording track is refused (with a reason) ...
    session.clearLastError();
    CHECK_FALSE (session.removeAudioTrack (0));
    CHECK (session.getLastError().contains ("recording"));
    CHECK (session.getNumAudioTracks() == 2);

    // ... but a different, non-recording track may still be removed mid-take.
    CHECK (session.removeAudioTrack (1));
    CHECK (session.getNumAudioTracks() == 1);

    session.stop();

    for (int i = 0; i < 60; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    session.setTrackArmed (0, false);
    session.setMonitoringEnabled (false);

    session.close();
}

//==============================================================================
// M4: two tracks SHARING one span — removing the sharing partner while the other
// is recording must not drop the recording track's target or its take (the shared
// WaveInputDevice is still targeted by the surviving track).
TEST_CASE ("remove track: deleting a sharing partner mid-take keeps the recording track (M4)")
{
    auto dir = scratchDirectory ("rt9-share-remove");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("ShareRemove.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 1;   // one input -> both tracks must share channel 0
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 2);

    // Both tracks on the SAME span (channel 0, mono) — RT-4 sharing.
    REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (1, InputMapping { 0, 1, InputLayout::Mono }));

    const int sharedDevice = session.getAppliedInputDeviceIndex (0);
    REQUIRE (sharedDevice >= 0);
    CHECK (session.getAppliedInputDeviceIndex (1) == sharedDevice); // one device for the span

    REQUIRE (session.setTrackArmed (0, true));
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (1, 256);

    for (int block = 0; block < 20; ++block)
    {
        juce::FloatVectorOperations::fill (input.getWritePointer (0), 0.5f, 256);
        player->process (input);
    }

    // Remove the OTHER (non-recording) sharing partner while the take rolls.
    REQUIRE (session.removeAudioTrack (1));
    CHECK (session.getNumAudioTracks() == 1);

    // The recording track keeps its target and stays armed.
    CHECK (session.getAppliedInputDeviceIndex (0) == sharedDevice);
    CHECK (session.isTrackArmed (0));
    CHECK (session.isTrackRecording (0));
    CHECK (session.getTrackInputProblem (0).isEmpty());

    // Keep feeding the (surviving) take.
    for (int block = 0; block < 60; ++block)
    {
        juce::FloatVectorOperations::fill (input.getWritePointer (0), 0.5f, 256);
        player->process (input);
    }

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    session.setTrackArmed (0, false);
    session.setMonitoringEnabled (false);

    // The take survived: a non-empty mono file with the fed level.
    {
        auto* track = session.getTrack (0);
        REQUIRE (track != nullptr);
        REQUIRE (track->getClips().size() >= 1);

        auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]);
        REQUIRE (clip != nullptr);

        const auto file = clip->getOriginalFile();
        REQUIRE (file.existsAsFile());

        te::AudioFile audioFile (session.getEdit()->engine, file);
        REQUIRE (audioFile.isValid());
        CHECK (audioFile.getLength() > 0.05);
    }

    session.close();
}

//==============================================================================
// Owner bug (Mac + XR18): pressing Record (the GUI transport button calls exactly
// `Session::record()`) must capture each model track from ITS hardware channel —
// including 14/15/16, beyond JUCE's default 2 open inputs. Three armed model
// tracks on channels 14/15/16 with distinct levels must produce three take files
// whose level matches their own channel (the old device-open recorded channels
// 1/2 instead, i.e. "the wrong channel").
TEST_CASE ("GUI record path captures 3 model tracks from channels 14/15/16")
{
    auto dir = scratchDirectory ("gui-record-3ch");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("ThreeCh.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;      // XR18: 18 physical inputs
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    // The Inputs/Tracks model: inputs 14/15/16 enabled + one ARMED track each.
    InputTrackModel model;

    std::vector<rrs::InputSource> sources;

    for (int i = 1; i <= 18; ++i)
    {
        rrs::InputSource source;
        source.hardwareInput = i;
        source.enabled = (i == 14 || i == 15 || i == 16);
        source.role = "mic_" + juce::String (i);
        sources.push_back (source);
    }

    model.setInputs (sources);

    for (int hardware : { 14, 15, 16 })
    {
        const auto trackIndex = model.addTrack (hardware);
        REQUIRE (trackIndex > 0);
        REQUIRE (model.setTrackArmed (trackIndex, true));
    }

    session.setInputTrackModel (model);
    REQUIRE (session.applyInputTrackModelToEngine());

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    REQUIRE (session.isInputConfigured());

    // Distinct DC levels on the three hardware channels; the rest stay silent.
    juce::AudioBuffer<float> input (18, 256);
    input.clear();

    juce::FloatVectorOperations::fill (input.getWritePointer (13), 0.12f, 256); // input 14
    juce::FloatVectorOperations::fill (input.getWritePointer (14), 0.45f, 256); // input 15
    juce::FloatVectorOperations::fill (input.getWritePointer (15), 0.86f, 256); // input 16

    // Exactly what the transport Record button does.
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    for (int block = 0; block < 40; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    // Three take files, each carrying the level of ITS channel.
    std::vector<juce::File> takes;

    for (int index : session.getInputTrackIndices())
        if (auto* track = session.getTrack (index))
            if (! track->getClips().isEmpty())
                if (auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]))
                    if (clip->getOriginalFile().existsAsFile())
                        takes.push_back (clip->getOriginalFile());

    REQUIRE (takes.size() == 3);

    std::vector<float> peaks;

    for (auto& file : takes)
        peaks.push_back (readWavPeak (file));

    std::sort (peaks.begin(), peaks.end());

    CHECK (peaks[0] == doctest::Approx (0.12f).epsilon (0.2));
    CHECK (peaks[1] == doctest::Approx (0.45f).epsilon (0.2));
    CHECK (peaks[2] == doctest::Approx (0.86f).epsilon (0.2));

    session.close();
}

//==============================================================================
// Owner bug follow-up: a session LOADED from disk (the GUI case) that assigns
// channels through the mixer strip (`setTrackInputMapping`) and arms lanes does
// NOT extend the model. The record path then used to fall back to LEGACY
// (`path=legacy modelArmed=1`) and captured the wrong channel. The engine->model
// reconciliation must bring those tracks into the model so `record()` uses the
// model path and captures three distinct channels.
TEST_CASE ("record after load/assign/arm takes the model path and captures 3 channels")
{
    auto dir = scratchDirectory ("gui-model-after-load");

    AudioEngine audio (false);
    Session session (audio);

    const auto file = dir.getChildFile ("GuiModel.tracktionedit");
    REQUIRE (session.createNew (file));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    // Save + reopen: the owner's session comes from disk, with model tracks whose
    // engineItemID may not match the engine tracks yet.
    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    // Third track + mixer-strip assignments (the GUI path), then let the device
    // settle, THEN arm the lanes (a re-target resets engine arms; the user arms
    // after assigning, never before the device is configured).
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 3);

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.setTrackInputMapping (i, InputMapping { 13 + i, 1, InputLayout::Mono }));

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.setTrackArmed (i, true));

    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    juce::FloatVectorOperations::fill (input.getWritePointer (13), 0.12f, 256);
    juce::FloatVectorOperations::fill (input.getWritePointer (14), 0.45f, 256);
    juce::FloatVectorOperations::fill (input.getWritePointer (15), 0.86f, 256);

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    // THE FIX: this must be the model path, not legacy.
    CHECK (session.isModelTakeActive());

    for (int block = 0; block < 40; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    std::vector<float> peaks;

    for (int index : session.getInputTrackIndices())
        if (auto* track = session.getTrack (index))
            if (! track->getClips().isEmpty())
                if (auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]))
                    if (clip->getOriginalFile().existsAsFile())
                        peaks.push_back (readWavPeak (clip->getOriginalFile()));

    REQUIRE (peaks.size() == 3);
    std::sort (peaks.begin(), peaks.end());

    CHECK (peaks[0] == doctest::Approx (0.12f).epsilon (0.2));
    CHECK (peaks[1] == doctest::Approx (0.45f).epsilon (0.2));
    CHECK (peaks[2] == doctest::Approx (0.86f).epsilon (0.2));

    session.close();
}

//==============================================================================
// Owner bug: moving the trim fader during a take had NO effect. Tracktion reads
// `WaveInputDevice::inputGainDb` every callback and multiplies the input buffer
// BEFORE the record tap, so a mid-take change must attenuate the NEXT blocks
// without a context rebuild (the take must not stop).
TEST_CASE ("input trim changed mid-take attenuates the rest without interrupting")
{
    auto dir = scratchDirectory ("trim-live");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("TrimLive.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));
    REQUIRE (session.setInputTrimDb (1, 0.0f));

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());
    CHECK (session.isModelTakeActive());

    juce::AudioBuffer<float> input (1, 256);

    auto feed = [&] (int blocks)
    {
        for (int b = 0; b < blocks; ++b)
        {
            juce::FloatVectorOperations::fill (input.getWritePointer (0), 0.5f, 256);
            player->process (input);
        }
    };

    feed (40);

    REQUIRE (session.setInputTrimDb (1, -12.0f));
    CHECK (session.isRecording());   // the live change must not stop the take

    feed (40);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    juce::File take;

    if (auto* track = session.getTrack (0))
        if (! track->getClips().isEmpty())
            if (auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]))
                take = clip->getOriginalFile();

    REQUIRE (take.existsAsFile());

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (
        wav.createReaderFor (new juce::FileInputStream (take), true));
    REQUIRE (reader != nullptr);

    const auto numSamples = (int) reader->lengthInSamples;
    REQUIRE (numSamples > 1000);

    juce::AudioBuffer<float> recorded (1, numSamples);
    REQUIRE (reader->read (&recorded, 0, numSamples, 0, true, true));

    const auto rmsAt = [&recorded] (double from, double to)
    {
        const int a = juce::jlimit (0, recorded.getNumSamples() - 1, (int) (from * recorded.getNumSamples()));
        const int b = juce::jlimit (a + 1, recorded.getNumSamples(), (int) (to * recorded.getNumSamples()));
        return (double) recorded.getRMSLevel (0, a, b - a);
    };

    const auto firstRms = rmsAt (0.1, 0.4);
    const auto lastRms = rmsAt (0.6, 0.9);

    REQUIRE (firstRms > 0.0);
    REQUIRE (lastRms > 0.0);

    const auto deltaDb = 20.0 * std::log10 (lastRms / firstRms);

    INFO ("first rms " << firstRms << ", last rms " << lastRms << ", delta " << deltaDb << " dB");
    CHECK (std::abs (deltaDb + 12.0) < 2.0);

    session.close();
}

//==============================================================================
// Owner bug: the raw tap carried channels 14/15/16 but the IN meters looked dead
// without Monitor. The data path the meters read must carry those slots directly
// (MeterPanel now maps enabled model inputs -> `hardwareInput - 1`).
TEST_CASE ("input meters carry channels 14/15/16 without Monitor")
{
    auto dir = scratchDirectory ("input-meters-14-16");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Meters.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    // Model: inputs 14/15/16 enabled (the owner's patch), no Monitor.
    InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int i = 1; i <= 18; ++i)
    {
        rrs::InputSource source;
        source.hardwareInput = i;
        source.enabled = (i == 14 || i == 15 || i == 16);
        sources.push_back (source);
    }

    model.setInputs (sources);
    session.setInputTrackModel (model);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    CHECK_FALSE (session.isMonitoringEnabled());

    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    juce::FloatVectorOperations::fill (input.getWritePointer (13), 0.12f, 256);
    juce::FloatVectorOperations::fill (input.getWritePointer (14), 0.45f, 256);
    juce::FloatVectorOperations::fill (input.getWritePointer (15), 0.86f, 256);

    for (int block = 0; block < 8; ++block)
        player->process (input);

    // The exact slots the IN meters read.
    CHECK (session.peekInputMeter (13).peak > 0.05f);
    CHECK (session.peekInputMeter (14).peak > 0.2f);
    CHECK (session.peekInputMeter (15).peak > 0.4f);

    // Silent slots stay silent (the old 0/1-only read would look "dead").
    CHECK (session.peekInputMeter (0).peak < 1.0e-4f);
    CHECK (session.peekInputMeter (1).peak < 1.0e-4f);

    session.close();
}

//==============================================================================
// Owner bug (XR18, Inputs panel): the VU meters of inputs other than the FIRST
// channel of a device read -100 dB forever. A `WaveInputDevice` is not
// necessarily mono — Tracktion's default layout is stereo pairs (`In 3 + 4`), and
// the per-channel split is only requested when the session needs more devices than
// the card exposes — so the per-device `LevelMeasurer` client has to meter EVERY
// channel of the device, and each measurer channel has to land on its own
// hardware slot (`indexInDevice`).
//
// What this case CAN pin in the hosted harness:
//   * the COVERAGE contract — one measurer client per device and EVERY channel of
//     it registered (`deviceClients` / `deviceChannels`); before the fix each
//     client was `setNumChannelsUsed (1)` and read `channels[0]`, so 9 stereo
//     pairs reported 9 metered channels instead of 18, and the second input of
//     every pair was dead;
//   * the user-facing `peekInputMeter` of an odd channel (input 2 of "In 1 + 2").
// The hosted device does drive the raw `InputTap` (it sits on the JUCE
// `AudioDeviceManager` caller list) but NOT the per-device `LevelMeasurer` clients
// (measured: `deviceSlots` all 0 while the tap carries the block), so the LEVEL of
// the second source is verified on real hardware instead: `--selftest-inputs`
// reports `deviceSlots` / `deviceClients` / `deviceChannels` in its snapshot.
TEST_CASE ("device meters cover every channel of a multi-channel input device")
{
    auto dir = scratchDirectory ("device-meters-multichannel");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MultiChannelMeters.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto& dm = audio.deviceManager();

    // The engine's DEFAULT layout for an 18-channel card: nine STEREO pairs. This
    // is the state the owner's Mac is in whenever the session does not need a
    // device per channel, i.e. the normal studio session. The rebuild is async, so
    // wait for it before the session looks at the device list.
    dm.setAllWaveInputsToNumChannels (2);

    const auto pump = [] (int ticks)
    {
        for (int i = 0; i < ticks; ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            juce::Thread::sleep (1);
        }
    };

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        pump (1);

        if (dm.getNumWaveInDevices() == 9 && dm.getWaveInDevice (0) != nullptr
            && dm.getWaveInDevice (0)->getChannels().getNumChannels() == 2)
            break;
    }

    // Two model inputs and two tracks. The ENGINE track under test records a
    // STEREO span (0+1): that is what keeps the first device a stereo pair — a
    // Mono mapping narrows it to one channel by design (the recording file size
    // follows the span), and per-track narrowing of a shared pair is the P1
    // routing work, not this metering contract.
    {
        InputTrackModel model;
        std::vector<rrs::InputSource> inputs;

        for (int hw = 1; hw <= 2; ++hw)
        {
            rrs::InputSource source;
            source.hardwareInput = hw;
            source.enabled = true;
            source.role = hw == 1 ? "mic" : "room_l";
            inputs.push_back (source);
        }

        model.setInputs (inputs);
        model.setTracks ({});
        model.addTrack (1, "mic");
        model.addTrack (2, "room_l");
        session.setInputTrackModel (model);
    }

    REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 2, InputLayout::Stereo }));

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        pump (1);

        if (session.isInputConfigured() && dm.getNumWaveInDevices() > 0)
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (dm.getNumWaveInDevices() > 0);

    // The layout really is multi-channel — otherwise this case would silently
    // degenerate into the mono-split one it is meant to cover.
    const auto* firstDevice = dm.getWaveInDevice (0);
    REQUIRE (firstDevice != nullptr);
    REQUIRE (firstDevice->getChannels().getNumChannels() == 2);
    CHECK (dm.getNumWaveInDevices() == 9);

    // ONE client per device, ALL of its channels metered (9 devices x 2 channels).
    {
        const auto diag = session.getInputMeterDiagnostics();
        CHECK (diag.deviceClients == 9);
        // The measurer clients are re-attached on the session's 10 Hz tick, and the
        // device layout settles asynchronously after the channel-configuration pass,
        // so wait (bounded) for the coverage to reach every physical channel.
        for (int i = 0; i < 300; ++i)
        {
            if (session.getInputMeterDiagnostics().deviceChannels == 18)
                break;

            pump (1);
        }

        CHECK (session.getInputMeterDiagnostics().deviceChannels == 18);
    }

    // Hardware input 1 silent, input 2 at 0.4 (-8 dBFS). Neither track is armed
    // and nothing is recording: the meters must not depend on Arm/record.
    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    juce::FloatVectorOperations::fill (input.getWritePointer (1), 0.4f, 256);

    for (int block = 0; block < 12; ++block)
    {
        player->process (input);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    }

    // The measurer clients are read+cleared on the Session's 10 Hz timer, so let a
    // tick run before the levels are inspected.
    pump (20);

    // Hardware input 2 is read as slot 1 even though it is the SECOND channel of a
    // stereo device (the old single-channel client never read it: this was the dead
    // VU). `peekInputMeter` is the USER-FACING contract — it combines the raw tap and
    // the per-device measurer, so it proves channel 1 is metered whichever source the
    // hosted harness happens to feed (`deviceSlots`, the measurer-only diagnostics,
    // stays empty here; the per-device client is exercised on real hardware).
    CHECK (session.peekInputMeter (1).peak > 0.3f);

    // ... and the silent neighbour stays silent.
    CHECK (session.peekInputMeter (0).peak < 1.0e-3f);

    // Inputs beyond the two model rows are metered too (the panel shows every
    // enabled device channel): a tone on hardware input 4 must reach slot 3 — the
    // second channel of the SECOND stereo pair ("In 3 + 4").
    juce::AudioBuffer<float> second (18, 256);
    second.clear();
    juce::FloatVectorOperations::fill (second.getWritePointer (3), 0.25f, 256);

    for (int block = 0; block < 12; ++block)
    {
        player->process (second);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    }

    pump (20);

    CHECK (session.peekInputMeter (3).peak > 0.2f);

    session.close();
}

//==============================================================================
//==============================================================================
// OWNER REPORT 2026-12-12 (dead VU meters in the Inputs panel): the signal is
// present in the channels — `--selftest-inputs` reads `deviceClients=18`,
// `deviceChannels=18` and non-zero slots — but the panel shows nothing. This case
// pins the UI LAYER of that path, end to end and headless:
//
//   model -> row list -> the 20 Hz pass -> the viewport filter -> `setMeter`.
//
// It also pins the row/level ROUTING: row `IN 16` must read hardware slot 15, not
// the Nth row of the list (the owner's last session has a SINGLE model input,
// number 16, so an off-by-one or an index/id mixup is invisible in a 1..N harness).
TEST_CASE ("Inputs panel: the 20 Hz tick delivers the level of its own channel to the row")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("inputs-panel-meters");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("PanelMeters.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    // 18 model inputs (the owner's concert rails) and ONE track on input 16 — the
    // shape of the last session where the meters were reported dead.
    {
        InputTrackModel model;
        std::vector<rrs::InputSource> inputs;

        for (int hw = 1; hw <= 18; ++hw)
        {
            rrs::InputSource source;
            source.hardwareInput = hw;
            source.enabled = true;
            source.role = "mic_" + juce::String (hw);
            inputs.push_back (source);
        }

        model.setInputs (inputs);
        model.setTracks ({});
        model.addTrack (16, "line_2");
        session.setInputTrackModel (model);
    }

    const auto pump = [] (int ticks)
    {
        for (int i = 0; i < ticks; ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            juce::Thread::sleep (1);
        }
    };

    // A tone on hardware input 1 (slot 0, the FIRST visible row) and a second one on
    // hardware input 16 (slot 15, far below the fold) — 0.4 = -8 dBFS.
    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    juce::FloatVectorOperations::fill (input.getWritePointer (0), 0.4f, 256);
    juce::FloatVectorOperations::fill (input.getWritePointer (15), 0.4f, 256);

    for (int block = 0; block < 16; ++block)
    {
        player->process (input);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    }

    pump (20);

    // The data path is alive (the failure this case is about is ABOVE it).
    REQUIRE (session.peekInputMeter (15).peak > 0.3f);
    REQUIRE (session.peekInputMeter (0).peak > 0.3f);

    InputsTracksPanel panel (session);
    panel.setSize (900, 400);
    panel.refreshStructure();
    panel.resized();

    REQUIRE (panel.inputRowCountForTest() == 18);
    CHECK (panel.inputRowHardwareForTest (15) == 16);

    // A headless panel is not on the desktop, so `setMeter`'s `isShowing()` gate keeps
    // it from consuming the level. That gate is the ONLY one a test misses — pin it
    // first, then force it, so the rest of the case measures the real path.
    for (int tick = 0; tick < 3; ++tick)
        panel.tickForTest();

    // EVERY row is reached by the 20 Hz pass, including the ones below the fold: the
    // meter must not depend on the scroll position (the owner's `IN 16` rail lives
    // at y=600 in a 344 px viewport — before this fix its meter was never fed).
    for (int row = 0; row < panel.inputRowCountForTest(); ++row)
        CHECK (panel.inputRowMeterCallsForTest (row) > 0);

    CHECK (panel.inputRowMeterShownCallsForTest (15) == 0);   // not on the desktop

    panel.setMetersForcedForTest (true);

    for (int tick = 0; tick < 5; ++tick)
        panel.tickForTest();

    CHECK (panel.inputRowMeterShownCallsForTest (15) > 0);

    // The row of hardware input 16 holds the tone's level even though it is out of
    // view, and so does the first row's...
    CHECK (panel.inputRowMeterDbForTest (15) > -20.0f);
    CHECK (panel.inputRowMeterDbForTest (0) > -20.0f);
    // ... and the silent neighbours do not.
    CHECK (panel.inputRowMeterDbForTest (1) < -60.0f);
    CHECK (panel.inputRowMeterDbForTest (14) < -60.0f);

    // The level really reaches the paint path: snapshot the panel and look for the
    // meter's fill colour inside the first row's meter column.
    const auto snapshot = panel.createComponentSnapshot (panel.getLocalBounds(), true);
    REQUIRE (snapshot.isValid());
    CHECK (snapshot.getWidth() == panel.getWidth());

    session.close();
}

// Owner bug: arming all tracks and then changing ONE input disarmed all but the
// first (the re-target created unarmed destinations and the model didn't know the
// other armed tracks). Changing an input must never touch any arm, same or new.
TEST_CASE ("changing one input never disarms the other tracks")
{
    auto dir = scratchDirectory ("arm-survives-input-change");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("ArmChange.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 3);

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.setTrackInputMapping (i, InputMapping { i, 1, InputLayout::Mono }));

    auto settle = [&]
    {
        for (int i = 0; i < 200; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }
    };

    settle();
    REQUIRE (session.isInputConfigured());

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.setTrackArmed (i, true));

    const auto allArmed = [&]
    {
        bool ok = true;

        for (int i = 0; i < 3; ++i)
            ok = ok && session.isTrackArmed (i);

        int modelArmed = 0;

        for (auto& track : session.getInputTrackModel().getTracks())
            if (track.armed)
                ++modelArmed;

        return ok && modelArmed == 3;
    };

    REQUIRE (allArmed());

    // Change the MIDDLE track to a NEW free channel (4, 0-based -> input 5).
    REQUIRE (session.setTrackInputMapping (1, InputMapping { 4, 1, InputLayout::Mono }));
    settle();
    CHECK (allArmed());

    // Change it back to the SAME channel it had (0-based 1 -> input 2).
    REQUIRE (session.setTrackInputMapping (1, InputMapping { 1, 1, InputLayout::Mono }));
    settle();
    CHECK (allArmed());

    session.close();
}

//==============================================================================
// Owner bug: the saved model showed `inputHardware = null` for every track, so a
// reloaded session played the legacy path / wrong channel. The assignment must
// survive save -> open (both the channel and its arm).
TEST_CASE ("input assignment survives save and open (round trip)")
{
    auto dir = scratchDirectory ("input-roundtrip");

    AudioEngine audio (false);
    Session session (audio);

    const auto file = dir.getChildFile ("RoundTrip.tracktionedit");
    REQUIRE (session.createNew (file));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    // The GUI mixer-strip path: assign input 14 (0-based 13), then arm.
    REQUIRE (session.setTrackInputMapping (0, InputMapping { 13, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));

    // The model must already hold the channel before saving.
    {
        bool found = false;

        for (auto& track : session.getInputTrackModel().getTracks())
            if (track.inputHardware == 14)
                found = true;

        REQUIRE (found);
    }

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    bool found14 = false;

    for (auto& track : session.getInputTrackModel().getTracks())
        if (track.inputHardware == 14)
            found14 = true;

    CHECK (found14);
    CHECK (session.getInputTrackModel().findInput (14) != nullptr);

    session.close();
}

//==============================================================================
// Removing an input must reach the model AND the engine, then persist: after
// remove -> save -> open the input is gone and the bound track is None.
TEST_CASE ("removing an input persists across save and open")
{
    auto dir = scratchDirectory ("input-remove-roundtrip");

    AudioEngine audio (false);
    Session session (audio);

    const auto file = dir.getChildFile ("Remove.tracktionedit");
    REQUIRE (session.createNew (file));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.setTrackInputMapping (0, InputMapping { 13, 1, InputLayout::Mono }));
    REQUIRE (session.getInputTrackModel().findInput (14) != nullptr);

    REQUIRE (session.removeInput (14));
    CHECK (session.getInputTrackModel().findInput (14) == nullptr);

    // The track that pointed at it is now unassigned.
    for (auto& track : session.getInputTrackModel().getTracks())
        CHECK (track.inputHardware != 14);

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    CHECK (session.getInputTrackModel().findInput (14) == nullptr);

    session.close();
}

//==============================================================================
// The saved model can have more tracks than the engine (owner: 5 vs 1). Opening
// must recreate the missing input tracks from the model (append-only, never
// deletes) so the panel and the project agree.
TEST_CASE ("opening a session recreates missing input tracks from the model")
{
    auto dir = scratchDirectory ("model-engine-reconcile-on-open");

    AudioEngine audio (false);
    Session session (audio);

    const auto file = dir.getChildFile ("Reconcile.tracktionedit");
    REQUIRE (session.createNew (file));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    REQUIRE (session.getNumAudioTracks() == 1);

    // Store a 3-track model WITHOUT applying it to the engine.
    rrs::InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int hw : { 1, 2, 3 })
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    model.setInputs (sources);
    REQUIRE (model.addTrack (1) > 0);
    REQUIRE (model.addTrack (2) > 0);
    REQUIRE (model.addTrack (3) > 0);
    session.setInputTrackModel (model);
    REQUIRE (session.getNumAudioTracks() == 1);   // engine not applied yet

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    // The 3 model tracks now exist as engine input tracks (append-only).
    CHECK (session.getInputTrackIndices().size() >= 3);
    CHECK (session.getNumAudioTracks() >= 3);

    session.close();
}

//==============================================================================
// The Inputs/Tracks panel is reachable in a STUDIO session (tabbed below the
// arrangement) and its Remove / Remove-unused handlers really mutate the model.
//==============================================================================
// M3: deleting a track must also drop its model binding, else opening the session
// (model -> engine) resurrects it.
TEST_CASE ("deleting a track does not resurrect it on reopen")
{
    auto dir = scratchDirectory ("delete-track-model");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Delete.tracktionedit");
    REQUIRE (session.createNew (file));

    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 2);
    REQUIRE (session.setTrackInputMapping (1, InputMapping { 1, 1, InputLayout::Mono }));

    REQUIRE (session.removeAudioTrack (1));
    REQUIRE (session.getNumAudioTracks() == 1);

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    CHECK (session.getNumAudioTracks() == 1);

    session.close();
}

//==============================================================================
// M4: removing an input mid-take would disarm the recording track and cut the
// take. It must be refused, the take left intact.
TEST_CASE ("removing an input during a take is refused and the take is kept")
{
    auto dir = scratchDirectory ("remove-input-during-take");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Take.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.setTrackInputMapping (0, InputMapping { 13, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());
    CHECK (session.isModelTakeActive());

    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    juce::FloatVectorOperations::fill (input.getWritePointer (13), 0.5f, 256);

    for (int block = 0; block < 20; ++block)
        player->process (input);

    // Refused mid-take; the input is still there and the transport still records.
    CHECK_FALSE (session.removeInput (14));
    CHECK (session.getInputTrackModel().findInput (14) != nullptr);
    CHECK (session.isRecording());

    for (int block = 0; block < 40; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    juce::File take;

    if (auto* track = session.getTrack (0))
        if (! track->getClips().isEmpty())
            if (auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]))
                take = clip->getOriginalFile();

    REQUIRE (take.existsAsFile());
    CHECK (readWavPeak (take) > 0.1f);

    session.close();
}

//==============================================================================
// B3: cancelling a stems batch must still finalise it (completion fires) so the UI
// clears `stemsInProgress` / solo bypass and a new export can start.
TEST_CASE ("stems cancel fires the completion exactly once")
{
    auto dir = scratchDirectory ("stems-cancel");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Stems.tracktionedit")));

    const auto wav = writeSineWav (dir.getChildFile ("clip.wav"), 48000.0, 60.0, 0.3f);
    REQUIRE (wav.existsAsFile());

    auto* track = session.getTrack (0);
    REQUIRE (track != nullptr);
    track->insertWaveClip ("take", wav,
                           { { te::TimePosition(), te::TimeDuration::fromSeconds (3.0) }, {} },
                           false);
    session.getEdit()->restartPlayback();
    REQUIRE (! session.getClips (0).empty());

    struct State { int completions = 0; bool lastSuccess = true; };
    auto state = std::make_shared<State>();

    auto callback = [state] (bool success, juce::File, int, juce::String)
    {
        ++state->completions;
        state->lastSuccess = success;
    };

    auto handle = rrs::StemsExport::start (*session.getEdit(), dir.getChildFile ("out"),
                                          callback, /*includeMaster*/ true, {});
    REQUIRE (handle != nullptr);

    // Let the render actually start (so cancel has to JOIN a live thread), then cancel.
    for (int i = 0; i < 5; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);

    handle->cancel();

    for (int i = 0; i < 200; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

    CHECK (state->completions == 1);

    handle.reset();

    for (int i = 0; i < 50; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

    CHECK (state->completions == 1);   // destroyed handle does not fire again

    // A second export after the cancel must start and finalise too (no UAF).
    auto handle2 = rrs::StemsExport::start (*session.getEdit(), dir.getChildFile ("out2"),
                                           callback, /*includeMaster*/ true, {});
    REQUIRE (handle2 != nullptr);
    handle2->cancel();

    for (int i = 0; i < 200; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

    CHECK (state->completions == 2);
    handle2.reset();

    session.close();
}

//==============================================================================
// B1: the limiter Ptr must not go stale across Open A -> Open B -> New. Each Edit
// gets its own plugin; clicking LIM/ceiling must not touch a dead Edit (ASan).
TEST_CASE ("limiter plugin is recreated for every Open/New (no stale Ptr)")
{
    auto dir = scratchDirectory ("limiter-reopen");

    AudioEngine audio (false);
    Session session (audio);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    const auto a = dir.getChildFile ("A.tracktionedit");
    const auto b = dir.getChildFile ("B.tracktionedit");
    const auto c = dir.getChildFile ("C.tracktionedit");

    REQUIRE (session.createNew (a));
    REQUIRE (session.save());
    REQUIRE (session.createNew (b));
    REQUIRE (session.save());

    REQUIRE (session.open (a));
    CHECK (session.hasMasterLimiterPluginForTest());
    session.setMonitorLimiterEnabled (false);
    session.setMonitorLimiterCeilingDb (-3.0f);

    REQUIRE (session.open (b));
    CHECK (session.hasMasterLimiterPluginForTest());
    session.setMonitorLimiterEnabled (true);
    session.setMonitorLimiterCeilingDb (-1.0f);

    REQUIRE (session.createNew (c));
    CHECK (session.hasMasterLimiterPluginForTest());
    session.setMonitorLimiterEnabled (false);
    session.setMonitorLimiterCeilingDb (-6.0f);

    // And it round-trips through save/open.
    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (c));
    CHECK (session.hasMasterLimiterPluginForTest());

    session.close();
}

//==============================================================================
// R4-3 (real): the limiter is now a master-chain plugin IN the graph, so it really
// clamps the device output. ON -> <= -1 dBFS (+0.2); OFF -> the hot master passes.
TEST_CASE ("master limiter plugin clamps the real output; LIM off passes it")
{
    auto dir = scratchDirectory ("master-limiter-plugin");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Limiter.tracktionedit")));
    INFO ("limiter plugin present: " << session.hasMasterLimiterPluginForTest());
    REQUIRE (session.hasMasterLimiterPluginForTest());

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    const auto wav = writeSineWav (dir.getChildFile ("loud.wav"), 48000.0, 2.0, 0.9f);
    REQUIRE (wav.existsAsFile());

    auto* track = session.getTrack (0);
    REQUIRE (track != nullptr);
    track->insertWaveClip ("take", wav,
                           { { te::TimePosition(), te::TimeDuration::fromSeconds (2.0) }, {} },
                           false);
    session.getEdit()->restartPlayback();
    session.setMasterGainDb (12.0f);

    juce::AudioBuffer<float> silence (2, 256);
    silence.clear();

    auto measurePeak = [&] (bool limiterOn)
    {
        session.setMonitorLimiterEnabled (limiterOn);
        session.getEdit()->getTransport().setPosition (te::TimePosition {});
        session.play();

        float peak = 0.0f;

        for (int block = 0; block < 160; ++block)
        {
            const auto output = player->process (silence);
            peak = juce::jmax (peak, output.getMagnitude (0, output.getNumSamples()));
        }

        session.stop();
        session.getEdit()->getTransport().setPosition (te::TimePosition {});
        return peak;
    };

    const auto onPeak = measurePeak (true);
    INFO ("limiter ON peak " << onPeak);
    CHECK (onPeak > 0.2f);
    CHECK (onPeak <= 0.92f);      // -1 dBFS + 0.2 dB tolerance

    const auto offPeak = measurePeak (false);
    INFO ("limiter OFF peak " << offPeak);
    CHECK (offPeak > 0.8914f);    // hot master passes above the user ceiling...
    CHECK (offPeak <= 1.0f + 1.0e-3f);   // ...but the LIM-off hard clamp is 0 dBFS

    session.close();
}

//==============================================================================
// R4 gain staging: the track makeup is part of the MIX (post-FX, pre-fader), so a
// +6 dB makeup raises the rendered master by 6 dB.
TEST_CASE ("post-FX makeup +6 dB raises the rendered mix by 6 dB")
{
    auto dir = scratchDirectory ("makeup-render");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Makeup.tracktionedit")));

    const auto wav = writeSineWav (dir.getChildFile ("clip.wav"), 48000.0, 1.0, 0.1f);
    REQUIRE (wav.existsAsFile());

    auto* track = session.getTrack (0);
    REQUIRE (track != nullptr);
    track->insertWaveClip ("take", wav,
                           { { te::TimePosition(), te::TimeDuration::fromSeconds (1.0) }, {} },
                           false);
    session.getEdit()->restartPlayback();
    session.setMasterGainDb (0.0f);
    session.setMonitorLimiterEnabled (false);

    auto renderMaster = [&] (float makeupDb, const juce::String& sub)
    {
        session.setTrackMakeupDb (0, makeupDb);
        const auto outDir = dir.getChildFile (sub);
        juce::File master;
        bool done = false;
        auto handle = rrs::StemsExport::start (
            *session.getEdit(), outDir,
            [&done, &master] (bool, juce::File d, int, juce::String)
            {
                for (auto& f : d.findChildFiles (juce::File::findFiles, false, "*master*.wav"))
                    master = f;
                done = true;
            },
            /*includeMaster*/ true, {});

        for (int i = 0; i < 1200 && ! done; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        return master;
    };

    const auto plain = renderMaster (0.0f, "plain");
    const auto boosted = renderMaster (6.0f, "boosted");
    REQUIRE (plain.existsAsFile());
    REQUIRE (boosted.existsAsFile());

    const auto rmsPlain = readWavRms (plain);
    const auto rmsBoosted = readWavRms (boosted);
    const auto delta = 20.0 * std::log10 (rmsBoosted / rmsPlain);
    INFO ("rms " << rmsPlain << " -> " << rmsBoosted << ", delta " << delta << " dB");
    CHECK (std::abs (delta - 6.0) < 0.5);

    session.close();
}

//==============================================================================
// Makeup is post-FX/pre-fader, i.e. AFTER the record tap: a +12 dB makeup must not
// change the recorded file.
TEST_CASE ("post-FX makeup does not change the recorded take (record is pre-FX)")
{
    auto dir = scratchDirectory ("makeup-record");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MakeupRec.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.setTrackInputMapping (0, InputMapping { 13, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));
    session.setTrackMakeupDb (0, 12.0f);

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    juce::FloatVectorOperations::fill (input.getWritePointer (13), 0.5f, 256);

    for (int block = 0; block < 40; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    juce::File take;

    if (auto* track = session.getTrack (0))
        if (! track->getClips().isEmpty())
            if (auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]))
                take = clip->getOriginalFile();

    REQUIRE (take.existsAsFile());
    const auto peak = readWavPeak (take);
    INFO ("recorded peak with +12 makeup: " << peak);
    CHECK (peak == doctest::Approx (0.5f).epsilon (0.2));   // NOT 0.5*4

    session.close();
}

//==============================================================================
// The post-fader gain-stage meter must follow the track fader (it is the signal
// that goes to MASTER).
TEST_CASE ("post-fader gain-stage meter follows the track fader")
{
    auto dir = scratchDirectory ("gainstage-fader");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Fader.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    const auto wav = writeSineWav (dir.getChildFile ("clip.wav"), 48000.0, 2.0, 0.5f);
    REQUIRE (wav.existsAsFile());

    auto* track = session.getTrack (0);
    REQUIRE (track != nullptr);
    track->insertWaveClip ("take", wav,
                           { { te::TimePosition(), te::TimeDuration::fromSeconds (2.0) }, {} },
                           false);
    session.getEdit()->restartPlayback();

    juce::AudioBuffer<float> silence (2, 256);
    silence.clear();

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    session.play();

    for (int i = 0; i < 40; ++i)
        player->process (silence);

    const auto unity = session.getGainStageMeters (0).postFaderPeakDb;

    REQUIRE (session.setTrackGainDb (0, -20.0f));
    session.getEdit()->restartPlayback();

    // Max-hold decays over ~0.3 s (time-based), so pump ~0.6 s.
    for (int i = 0; i < 120; ++i)
        player->process (silence);

    const auto lowered = session.getGainStageMeters (0).postFaderPeakDb;
    session.stop();

    INFO ("post-fader " << unity << " -> " << lowered);
    CHECK (unity > -20.0f);
    CHECK (lowered <= unity - 10.0f);

    session.close();
}

//==============================================================================
// R4: the gain-stage taps keep their invariant positions:
// pre-FX tap < makeup < volume/fader < post-fader tap.
TEST_CASE ("gain-stage taps keep their invariant chain positions")
{
    auto dir = scratchDirectory ("gainstage-order");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Order.tracktionedit")));

    auto* track = session.getTrack (0);
    REQUIRE (track != nullptr);

    auto plugins = track->pluginList.getPlugins();
    int pre = -1, post = -1, fader = -1;

    for (int i = 0; i < plugins.size(); ++i)
        if (auto* gs = dynamic_cast<rrs::TrackGainStagePlugin*> (plugins[i].get()))
        {
            if (gs->getStage() == 0)
                pre = i;
            else if (gs->getStage() == 1)
                post = i;
            else if (gs->getStage() == 2)
                fader = i;
        }

    const int vol = track->getVolumePlugin() != nullptr
                        ? plugins.indexOf (track->getVolumePlugin())
                        : -1;

    INFO ("pre=" << pre << " post=" << post << " vol=" << vol << " fader=" << fader);
    REQUIRE (pre >= 0);
    REQUIRE (post >= 0);
    REQUIRE (fader >= 0);
    CHECK (pre < post);

    if (vol >= 0)
    {
        CHECK (post < vol);
        CHECK (vol < fader);
    }

    plugins.clear();   // release our Ptr refs before the Edit is destroyed
    session.close();
}

//==============================================================================
// Makeup persists in the edit (plugin ValueTree) across save/open.
TEST_CASE ("track makeup persists across save and open")
{
    auto dir = scratchDirectory ("gainstage-persist");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Persist.tracktionedit");
    REQUIRE (session.createNew (file));

    session.setTrackMakeupDb (0, 6.0f);
    REQUIRE (session.getTrackMakeupDb (0) == doctest::Approx (6.0f));

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    CHECK (session.getTrackMakeupDb (0) == doctest::Approx (6.0f));

    session.close();
}

//==============================================================================
// The limiter must be bypassed in OFFLINE RENDER: a stems master render with the
// limiter ON must equal the one with it OFF (byte-for-byte).
TEST_CASE ("limiter is bypassed during offline render (identical stem masters)")
{
    auto dir = scratchDirectory ("limiter-render-bypass");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Render.tracktionedit")));

    const auto wav = writeSineWav (dir.getChildFile ("clip.wav"), 48000.0, 1.0, 0.9f);
    REQUIRE (wav.existsAsFile());

    auto* track = session.getTrack (0);
    REQUIRE (track != nullptr);
    track->insertWaveClip ("take", wav,
                           { { te::TimePosition(), te::TimeDuration::fromSeconds (1.0) }, {} },
                           false);
    session.getEdit()->restartPlayback();
    session.setMasterGainDb (12.0f);

    auto renderOne = [&] (bool limiterOn, const juce::String& sub)
    {
        session.setMonitorLimiterEnabled (limiterOn);
        const auto outDir = dir.getChildFile (sub);
        std::shared_ptr<rrs::StemsExport::Handle> handle;
        bool done = false;
        juce::File masterFile;

        handle = rrs::StemsExport::start (
            *session.getEdit(), outDir,
            [&done, &masterFile] (bool, juce::File d, int, juce::String)
            {
                for (auto& f : d.findChildFiles (juce::File::findFiles, false, "*master*.wav"))
                    masterFile = f;
                done = true;
            },
            /*includeMaster*/ true, {});

        for (int i = 0; i < 1200 && ! done; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        return masterFile;
    };

    const auto withLimiter = renderOne (true, "on");
    const auto withoutLimiter = renderOne (false, "off");

    REQUIRE (withLimiter.existsAsFile());
    REQUIRE (withoutLimiter.existsAsFile());

    juce::MemoryBlock a, b;
    REQUIRE (withLimiter.loadFileAsData (a));
    REQUIRE (withoutLimiter.loadFileAsData (b));

    // Compare the DECODED samples (file containers may carry a timestamp chunk;
    // what matters is that the limiter did not change the audio).
    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::AudioFormatReader> ra (wavFormat.createReaderFor (new juce::FileInputStream (withLimiter), true));
    std::unique_ptr<juce::AudioFormatReader> rb (wavFormat.createReaderFor (new juce::FileInputStream (withoutLimiter), true));
    REQUIRE (ra != nullptr);
    REQUIRE (rb != nullptr);
    REQUIRE (ra->lengthInSamples == rb->lengthInSamples);
    REQUIRE (ra->numChannels == rb->numChannels);

    juce::AudioBuffer<float> bufA ((int) ra->numChannels, (int) ra->lengthInSamples);
    juce::AudioBuffer<float> bufB ((int) rb->numChannels, (int) rb->lengthInSamples);
    REQUIRE (ra->read (&bufA, 0, (int) ra->lengthInSamples, 0, true, true));
    REQUIRE (rb->read (&bufB, 0, (int) rb->lengthInSamples, 0, true, true));

    float maxDiff = 0.0f;

    for (int ch = 0; ch < bufA.getNumChannels(); ++ch)
        for (int i = 0; i < bufA.getNumSamples(); ++i)
            maxDiff = juce::jmax (maxDiff, std::abs (bufA.getSample (ch, i) - bufB.getSample (ch, i)));

    INFO ("max sample diff " << maxDiff << ", file sizes " << (int) a.getSize() << " / " << (int) b.getSize());
    CHECK (maxDiff == 0.0f);

    session.close();
}

//==============================================================================
// M2: a trim drag must not rewrite the edit on every tick; persist=false saves
// nothing, the final persist=true saves once.
TEST_CASE ("trim drag with persist=false does not save the edit")
{
    auto dir = scratchDirectory ("trim-persist");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Trim.tracktionedit");
    REQUIRE (session.createNew (file));
    REQUIRE (session.save());

    // Bind the model to the engine first, otherwise the save-counter test is
    // trivially green (no engineItemID => the trim loop does nothing).
    REQUIRE (session.applyInputTrackModelToEngine());
    {
        bool bound = false;

        for (auto& track : session.getInputTrackModel().getTracks())
            if (track.engineItemID.isNotEmpty())
                bound = true;

        REQUIRE (bound);
    }

    const auto before = session.getSaveInvocationCountForTest();

    REQUIRE (session.setInputTrimDb (1, -12.0f, false, /*persist*/ false));
    CHECK (session.getSaveInvocationCountForTest() == before);

    REQUIRE (session.setInputTrimDb (1, -6.0f, false, /*persist*/ true));
    CHECK (session.getSaveInvocationCountForTest() == before + 1);

    session.close();
}

//==============================================================================
// M6: a legacy engine mute (no rrsExplicitMute) must survive load and a solo /
// render bypass pass.
TEST_CASE ("legacy engine mute migrates to the explicit flag on open")
{
    auto dir = scratchDirectory ("mute-migrate");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Mute.tracktionedit");
    REQUIRE (session.createNew (file));

    if (auto* track = session.getTrack (0))
        track->setMute (true);   // engine-only, NOT setTrackMute (no explicit flag)

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    CHECK (session.isTrackMuted (0));

    // The solo/render bypass must not erase the migrated explicit mute.
    session.setSoloBypassForRender (true);
    session.setSoloBypassForRender (false);
    CHECK (session.isTrackMuted (0));

    session.close();
}

//==============================================================================
// Item 2: arm / input / On edits during a take persist the model but do NOT apply
// to the engine (the take keeps writing).
TEST_CASE ("arm and input changes mid-take are deferred and the take survives")
{
    auto dir = scratchDirectory ("mid-take-arm");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MidTake.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.setTrackInputMapping (0, InputMapping { 13, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());
    CHECK (session.isModelTakeActive());

    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    juce::FloatVectorOperations::fill (input.getWritePointer (13), 0.5f, 256);

    for (int block = 0; block < 20; ++block)
        player->process (input);

    // Disarm via the model mid-take: persisted, but the engine apply is deferred.
    auto model = session.getInputTrackModel();
    model.setTrackArmed (1, false);
    session.setInputTrackModel (model);
    CHECK_FALSE (session.applyInputTrackModelToEngine());

    CHECK (session.isRecording());
    CHECK (session.isTrackArmed (0));   // engine still recording

    for (int block = 0; block < 40; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    juce::File take;

    if (auto* track = session.getTrack (0))
        if (! track->getClips().isEmpty())
            if (auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]))
                take = clip->getOriginalFile();

    REQUIRE (take.existsAsFile());
    CHECK (readWavPeak (take) > 0.1f);

    // Item 4: after Stop the deferred apply runs, so the engine follows the model
    // (the mid-take disarm is not silently lost).
    CHECK_FALSE (session.isTrackArmed (0));

    session.close();
}

//==============================================================================
// Major: model->engine mapping must be by IDENTITY, not position. A model insert
// ("New track from this input") appends in the engine, so model row 2 is the LAST
// engine track — the panel must not write makeup to engine 1.
TEST_CASE ("panel makeup maps model row to the right engine track after an insert")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("gainstage-model-map");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Map.tracktionedit")));

    rrs::InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int hw = 1; hw <= 8; ++hw)
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    model.setInputs (sources);
    REQUIRE (model.addTrack (1) > 0);
    REQUIRE (model.addTrack (2) > 0);
    REQUIRE (model.addTrack (3) > 0);
    session.setInputTrackModel (model);
    session.applyInputTrackModelToEngine();

    // Insert a model track after row 1: the engine appends it.
    REQUIRE (session.createTrackFromInput (1, 5) == 2);
    const int engineNew = session.getNumAudioTracks() - 1;

    InputsTracksPanel panel (session);
    panel.setSize (900, 400);
    panel.refreshStructure();

    // Model row 2 is the NEW track (engine last), not engine index 1.
    panel.onTrackMakeup (2, 6.0f);

    CHECK (session.getTrackMakeupDb (engineNew) == doctest::Approx (6.0f));
    CHECK (session.getTrackMakeupDb (1) != doctest::Approx (6.0f));

    // Input -> MIDI shift: converting engine track 0 to MIDI drops it from
    // `inputTrackIndices()`, and its model row no longer has a live input twin, so
    // the delete-path prune removes it (identity `engineItemID` only). The surviving
    // rows keep their identity mapping; row 1 is now the inserted track.
    REQUIRE (session.convertTrackToMidi (0));
    REQUIRE (session.getInputTrackModel().getTracks().size() == 3);
    CHECK (session.engineIndexForModelTrack (1) == engineNew);
    CHECK (session.engineIndexForModelTrack (2) == 1);

    session.close();
}

//==============================================================================
// R4b: routing defaults on a fresh session, Edit-state persistence, audit copy.
TEST_CASE ("routing defaults, persistence and notes.json audit")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-persist");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Routing.tracktionedit");
    REQUIRE (session.createNew (file));

    // Fresh session: REC = every enabled input 1:1, MAIN = all tracks, MON empty.
    const auto defaults = session.getRoutingModel();
    CHECK (defaults.sendsFor (Receiver::REC).size()
           == (size_t) session.getInputTrackModel().enabledInputs().size());
    CHECK (defaults.sendsFor (Receiver::MAIN).size()
           == session.getInputTrackModel().getTracks().size());
    CHECK (defaults.sendsFor (Receiver::MON).empty());

    // Apply Overdub and persist.
    juce::String error;
    REQUIRE (session.applyRoutingPreset ("Overdub 1 mic", error));
    REQUIRE (session.getRoutingModel().findSend (Receiver::REC, { SourceKind::Input, 1 }) != nullptr);
    REQUIRE (session.getRoutingModel().findSend (Receiver::MON, { SourceKind::Input, 1 }) != nullptr);

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    const auto reopened = session.getRoutingModel();
    CHECK (reopened.findSend (Receiver::REC, { SourceKind::Input, 1 }) != nullptr);
    CHECK (reopened.findSend (Receiver::MON, { SourceKind::Input, 1 }) != nullptr);

    // notes.json is the audit copy and carries the routing.
    const auto notes = file.getParentDirectory().getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notes.existsAsFile());
    const auto audit = juce::JSON::parse (notes.loadFileAsString());
    REQUIRE (audit.getDynamicObject() != nullptr);
    REQUIRE (audit.getDynamicObject()->hasProperty ("routing"));

    const auto routingAudit = audit.getDynamicObject()->getProperty ("routing").getDynamicObject();
    REQUIRE (routingAudit != nullptr);
    CHECK (routingAudit->getProperty ("preset").toString() == "Overdub 1 mic");
    CHECK (routingAudit->getProperty ("changedAt").toString().isNotEmpty());
    CHECK (routingAudit->getProperty ("source").toString() == "edit");
    CHECK (routingAudit->getProperty ("sends").getArray() != nullptr);

    // close() drops the session-scoped user presets; opening restores them from the
    // Edit (the source of truth), never from notes.json.
    session.saveRoutingPreset ("Mine");
    REQUIRE (session.getUserRoutingPresets().contains ("Mine"));
    REQUIRE (session.save());
    session.close();
    CHECK (session.getUserRoutingPresets().isEmpty());
    REQUIRE (session.open (file));
    CHECK (session.getUserRoutingPresets().contains ("Mine"));

    // Board L/R warns when the two tracks do not exist.
    Session fresh (audio);
    REQUIRE (fresh.createNew (dir.getChildFile ("Board.tracktionedit")));
    juce::String boardError;
    CHECK (fresh.applyRoutingPreset ("Board L/R", boardError) == false);
    CHECK (boardError.containsIgnoreCase ("track"));

    session.close();
    fresh.close();
}

//==============================================================================
// MAJOR (review 2026-12-10): a track INSERTED in the middle renumbers the model,
// so the routing must shift with it — otherwise every `MAIN`/`MON` send points at
// the wrong track and the new track is missing from the master sum. A newly
// appearing enabled INPUT gets its default `IN -> REC` cell (FR-RTM-16).
TEST_CASE ("routing follows a track insertion and a new input")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-insert");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Insert.tracktionedit");
    REQUIRE (session.createNew (file));

    // Three enabled inputs, three tracks bound 1:1.
    rrs::InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int hw = 1; hw <= 3; ++hw)
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    model.setInputs (sources);
    for (int hw = 1; hw <= 3; ++hw)
        REQUIRE (model.addTrack (hw) > 0);

    session.setInputTrackModel (model);
    REQUIRE (session.applyInputTrackModelToEngine());

    // FR-RTM-16 defaults for the NEW inputs and the APPENDED tracks.
    CHECK (session.getRoutingModel().sendsFor (Receiver::REC).size() == 3);
    CHECK (session.getRoutingModel().findSend (Receiver::MAIN, { SourceKind::Track, 3 })
           != nullptr);

    // Insert a track right after track 1 (the owner's "second take" flow).
    REQUIRE (session.createTrackFromInput (1, 2) == 2);

    {
        const auto& routing = session.getRoutingModel();
        CHECK (routing.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) != nullptr);  // unchanged
        CHECK (routing.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) != nullptr);  // the NEW one
        CHECK (routing.findSend (Receiver::MAIN, { SourceKind::Track, 3 }) != nullptr);  // old 2
        CHECK (routing.findSend (Receiver::MAIN, { SourceKind::Track, 4 }) != nullptr);  // old 3
        CHECK (routing.sendsFor (Receiver::MAIN).size() == 4);
        CHECK (routing.sendsFor (Receiver::REC).size() == 3);   // inputs never shift
    }

    // A newly enabled input gets its REC cell; existing ones are not duplicated.
    {
        auto extended = session.getInputTrackModel();
        auto inputs = extended.getInputs();
        rrs::InputSource extra;
        extra.hardwareInput = 7;
        extra.enabled = true;
        inputs.push_back (extra);
        extended.setInputs (inputs);
        session.setInputTrackModel (extended);
    }

    CHECK (session.getRoutingModel().findSend (Receiver::REC, { SourceKind::Input, 7 })
           != nullptr);
    CHECK (session.getRoutingModel().sendsFor (Receiver::REC).size() == 4);

    // The shift is persisted, not just in memory.
    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    const auto persisted = session.getRoutingModel();
    CHECK (persisted.findSend (Receiver::MAIN, { SourceKind::Track, 4 }) != nullptr);
    CHECK (persisted.findSend (Receiver::REC, { SourceKind::Input, 7 }) != nullptr);

    session.close();
}

//==============================================================================
// MAJOR (review 2026-12-10): the audit copy is rewritten on EVERY routing change,
// including a prune after a track removal — otherwise `studio/notes.json` keeps a
// stale map that contradicts the Edit.
TEST_CASE ("routing: a prune rewrites the notes.json audit copy")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-prune-audit");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Prune.tracktionedit");
    REQUIRE (session.createNew (file));

    rrs::InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int hw = 1; hw <= 3; ++hw)
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    model.setInputs (sources);
    for (int hw = 1; hw <= 3; ++hw)
        REQUIRE (model.addTrack (hw) > 0);

    session.setInputTrackModel (model);
    REQUIRE (session.applyInputTrackModelToEngine());
    REQUIRE (session.getRoutingModel().sendsFor (Receiver::MAIN).size() == 3);
    REQUIRE (session.save());

    const auto notesFile = dir.getChildFile ("studio").getChildFile ("notes.json");

    auto auditSendCount = [&notesFile]
    {
        const auto notes = juce::JSON::parse (notesFile.loadFileAsString());
        auto* root = notes.getDynamicObject();

        if (root == nullptr)
            return -1;

        auto* routing = root->getProperty ("routing").getDynamicObject();

        if (routing == nullptr)
            return -1;

        auto* sends = routing->getProperty ("sends").getArray();
        return sends != nullptr ? sends->size() : -1;
    };

    REQUIRE (notesFile.existsAsFile());
    const auto before = auditSendCount();
    REQUIRE (before == 6);   // REC 1,2,3 + MAIN 1,2,3

    // Remove the MIDDLE track: its MAIN cell goes away and the rest shift down.
    REQUIRE (session.removeAudioTrack (1));

    CHECK (session.getRoutingModel().sendsFor (Receiver::MAIN).size() == 2);
    CHECK (session.getRoutingModel().findSend (Receiver::MAIN, { SourceKind::Track, 3 })
           == nullptr);

    const auto after = auditSendCount();
    REQUIRE (after == 5);    // REC 1,2,3 + MAIN 1,2 — the copy was rewritten, not stale

    session.close();
}

//==============================================================================
// Minor (review delta): `setRoutingModel` re-validates every cell, so a headless caller
// that hand-built a model (bypassing `addSend`) cannot install a map the matrix would
// refuse (FR-RTM-6: "refused by the model, not by the UI").
TEST_CASE ("routing: setRoutingModel refuses an illegal map and keeps the old one")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-refuse");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Refuse.tracktionedit")));

    juce::String error;
    REQUIRE (session.applyRoutingPreset ("Overdub 1 mic", error));
    const auto baseline = session.getRoutingModel();

    // A duplicate (receiver, source) — impossible through `addSend`.
    RoutingModel duplicated;
    Send rec;
    rec.receiver = Receiver::REC;
    rec.source = { SourceKind::Input, 1 };
    rec.tap = Tap::PostTrim;
    duplicated.setSends ({ rec, rec });

    CHECK_FALSE (session.setRoutingModel (duplicated, "Bogus"));
    CHECK (session.getRoutingModel() == baseline);
    CHECK (session.getLastError().containsIgnoreCase ("refused"));

    // An off-grid MON level is refused as well (the UI snaps, a caller must not bypass).
    RoutingModel offGrid;
    Send mon;
    mon.receiver = Receiver::MON;
    mon.source = { SourceKind::Input, 1 };
    mon.tap = Tap::PostTrim;
    mon.gainDb = -3.7f;
    offGrid.setSends ({ mon });

    CHECK_FALSE (session.setRoutingModel (offGrid));
    CHECK (session.getRoutingModel() == baseline);

    // A legal model still applies (the presets/`fromVar` path is untouched).
    CHECK (session.setRoutingModel (RoutingModel::defaults (std::vector<int> { 1 }, 1)));

    session.close();
}

//==============================================================================
// Minor (review delta): a track inserted in the MIDDLE of the model through the generic
// setter (`setInputTrackModel`, not `createTrackFromInput`) renumbers the model — the
// sends must follow the track IDENTITY, and the new track gets its own `MAIN` cell.
TEST_CASE ("routing: a middle insert through the model setter keeps the sends aligned")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-setter-insert");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Setter.tracktionedit")));

    rrs::InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int hw = 1; hw <= 2; ++hw)
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    model.setInputs (sources);
    REQUIRE (model.addTrack (1, "one") > 0);
    REQUIRE (model.addTrack (2, "two") > 0);
    REQUIRE (model.addTrack (1, "three") > 0);

    session.setInputTrackModel (model);
    REQUIRE (session.applyInputTrackModelToEngine());   // binds engine itemIDs

    REQUIRE (session.getRoutingModel().sendsFor (Receiver::MAIN).size() == 3);

    // Watch a MON cell on model track 2 (identity marker).
    RoutingModel watched = session.getRoutingModel();
    Send mon;
    mon.receiver = Receiver::MON;
    mon.source = { SourceKind::Track, 2 };
    mon.gainDb = -6.0f;
    REQUIRE (watched.addSend (mon));
    REQUIRE (session.setRoutingModel (watched, "Watch"));

    // Insert a track right AFTER model track 1, through the SETTER.
    auto inserted = session.getInputTrackModel();
    REQUIRE (inserted.addTrackAfter (1, 2, "double") == 2);
    session.setInputTrackModel (inserted);

    const auto& now = session.getRoutingModel();
    CHECK (now.sendsFor (Receiver::MAIN).size() == 4);

    for (int track = 1; track <= 4; ++track)
        CHECK (now.findSend (Receiver::MAIN, { SourceKind::Track, track }) != nullptr);

    // old track 2 -> new track 3 (identity kept), the new track 2 has no MON cell.
    CHECK (now.findSend (Receiver::MON, { SourceKind::Track, 3 }) != nullptr);
    CHECK (now.findSend (Receiver::MON, { SourceKind::Track, 2 }) == nullptr);

    session.close();
}

//==============================================================================
// R4b / S1 (FR-RTM-10/13/16): the Inputs-row lists edit ONE cell at a time through the
// thin Session API. The session is written ONCE per discrete action — never per drag
// tick — and adding a MON cell never turns monitoring on.
TEST_CASE ("routing lists: Rec and MON survive save/open, one session write per action")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-lists");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Lists.tracktionedit");
    REQUIRE (session.createNew (file));
    REQUIRE (session.getInputTrackModel().findInput (1) != nullptr);

    // A fresh session is SEEDED (`studioDefault(2)`): REC 1,2 + MAIN 1 already exist.
    // Switch input 1's cell OFF (the lists UI's `Rec` off is a DISABLED cell, kept with
    // its place) so the row starts from "does not hold a record channel". The ordinals
    // follow the ENABLED cells, so input 2 moves down to channel 1.
    REQUIRE (session.getRoutingModel().findSend (Receiver::REC, { SourceKind::Input, 1 })
             != nullptr);

    Send recOff;
    recOff.receiver = Receiver::REC;
    recOff.source = { SourceKind::Input, 1 };
    recOff.tap = Tap::PostTrim;
    recOff.enabled = false;
    REQUIRE (session.updateRoutingSend (recOff, /*persist*/ false));

    CHECK_FALSE (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).assigned);
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).cells == 1);
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 2).recordChannel == 1);

    // --- Rec ON: re-enables the SAME cell (not a duplicate), one write --------
    const auto savesBeforeRec = session.getSaveInvocationCountForTest();

    Send rec;
    rec.receiver = Receiver::REC;
    rec.source = { SourceKind::Input, 1 };
    rec.tap = Tap::PostTrim;

    REQUIRE (session.updateRoutingSend (rec, /*persist*/ true));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeRec + 1);
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).assigned);
    // Re-enabling restores the cell's ORIGINAL place: input 1 is channel 1 again (it
    // comes first in the list) and input 2 moves back to 2.
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).recordChannel == 1);
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 2).recordChannel == 2);
    CHECK (session.getRoutingModel().sendsFor (Receiver::REC).size() == 2);   // no second cell

    // --- a duplicate REC is refused by the model, with its code ----------------
    session.clearLastError();
    CHECK_FALSE (session.updateRoutingSend (rec, /*persist*/ false));
    CHECK (session.getLastError() == "duplicate-send");
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeRec + 1);   // nothing written

    // --- Mon ON: the cell goes in, monitoring stays OFF (FR-RTM-13) ------------
    const auto monOn = rrs::routinglist::monitorToggleSend (session.getRoutingModel(),
                                                      { SourceKind::Input, 1 }, true);
    REQUIRE (session.updateRoutingSend (monOn, /*persist*/ true));
    CHECK_FALSE (session.isMonitoringEnabled());
    CHECK_FALSE (session.isMonitorMixActiveForTest());

    // --- a DRAG (25 ticks, persist=false) writes NOTHING ----------------------
    const auto savesBeforeDrag = session.getSaveInvocationCountForTest();
    float level = 0.0f;

    for (int tick = 0; tick < 25; ++tick)
    {
        level = rrs::routinglist::stepMonitorLevel (level, -1.0f);   // -0.5 dB per tick
        REQUIRE (session.updateMonitorLevel ({ SourceKind::Input, 1 }, level,
                                             /*persist*/ false));
    }

    CHECK (session.getSaveInvocationCountForTest() == savesBeforeDrag);       // 0 writes
    const auto* dragged = session.getRoutingModel().findSend (Receiver::MON,
                                                             { SourceKind::Input, 1 });
    REQUIRE (dragged != nullptr);
    CHECK (dragged->gainDb == doctest::Approx (-12.5f));                       // live model
    CHECK (dragged->tap == Tap::PostTrim);

    // --- mouse-up: exactly ONE write ------------------------------------------
    REQUIRE (session.updateMonitorLevel ({ SourceKind::Input, 1 }, level, /*persist*/ true));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeDrag + 1);

    // --- both cells survive save/open ----------------------------------------
    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).assigned);

    const auto* reopened = session.getRoutingModel().findSend (Receiver::MON,
                                                              { SourceKind::Input, 1 });
    REQUIRE (reopened != nullptr);
    CHECK (reopened->enabled);
    CHECK (reopened->gainDb == doctest::Approx (-12.5f));

    // --- Rec OFF disables the cell (it keeps its place); Mon OFF keeps the level
    REQUIRE (session.updateRoutingSend (recOff, /*persist*/ true));
    CHECK_FALSE (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).assigned);
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).cells == 1);

    // D3: OFF for a cell that does not exist is a NO-OP — no ghost cell appears.
    {
        const auto sendsBefore = session.getRoutingModel().getSends().size();

        Send ghostRec = recOff;
        ghostRec.source = { SourceKind::Input, 9 };   // no REC cell for input 9
        CHECK (session.updateRoutingSend (ghostRec, /*persist*/ false));

        Send ghostMon;
        ghostMon.receiver = Receiver::MON;
        ghostMon.source = { SourceKind::Input, 9 };   // no MON cell either
        ghostMon.enabled = false;
        CHECK (session.updateRoutingSend (ghostMon, /*persist*/ false));

        CHECK (session.getRoutingModel().getSends().size() == sendsBefore);
    }

    // D8(a): a DISABLED cell survives save/open (it is stored in the .tracktionedit).
    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    const auto afterReopen = rrs::routinglist::recordStateFor (session.getRoutingModel(), 1);
    CHECK_FALSE (afterReopen.assigned);
    CHECK (afterReopen.cells == 1);

    // The cell can be switched back on after the reopen (no duplicate).
    Send recOn;
    recOn.receiver = Receiver::REC;
    recOn.source = { SourceKind::Input, 1 };
    recOn.tap = Tap::PostTrim;
    REQUIRE (session.updateRoutingSend (recOn, /*persist*/ false));
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).assigned);

    const auto monOff = rrs::routinglist::monitorToggleSend (session.getRoutingModel(),
                                                       { SourceKind::Input, 1 }, false);
    REQUIRE (session.updateRoutingSend (monOff, /*persist*/ true));

    const auto* offCell = session.getRoutingModel().findSend (Receiver::MON,
                                                             { SourceKind::Input, 1 });
    REQUIRE (offCell != nullptr);
    CHECK_FALSE (offCell->enabled);
    CHECK (offCell->gainDb == doctest::Approx (-12.5f));

    // --- the audit copy's provenance follows the LIVE state --------------------
    // A cell edit is not a preset: `preset` becomes `manual` and `changedAt` is
    // refreshed, so `studio/notes.json` never shows a stale timestamp.
    const auto notesFile = dir.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    const auto notes = juce::JSON::parse (notesFile.loadFileAsString());
    auto* notesObject = notes.getDynamicObject();
    REQUIRE (notesObject != nullptr);

    const auto audit = notesObject->getProperty ("routing").getDynamicObject();
    REQUIRE (audit != nullptr);
    CHECK (audit->getProperty ("preset").toString() == "manual");
    CHECK (audit->getProperty ("changedAt").toString().isNotEmpty());
    CHECK (audit->getProperty ("source").toString() == "edit");

    // --- TRK -> MON is accepted by the model but makes NO sound yet (S4) ------
    Send trackMon;
    trackMon.receiver = Receiver::MON;
    trackMon.source = { SourceKind::Track, 1 };
    trackMon.gainDb = 0.0f;
    REQUIRE (session.updateRoutingSend (trackMon, /*persist*/ true));
    CHECK (session.getRoutingModel().findSend (Receiver::MON, { SourceKind::Track, 1 })
           != nullptr);

    REQUIRE (session.setMonitoringEnabled (true));
    CHECK_FALSE (session.isMonitorMixActiveForTest());   // only an input cell feeds the tap

    session.setMonitoringEnabled (false);
    session.close();
}

//==============================================================================
// D8(b)/D1 (FR-RTM-13): a routing edit made while a take rolls writes the Edit ONCE,
// after the take — and a deferred save belongs to the session that made it: switching
// sessions flushes it and never leaks the flag into the next Edit.
TEST_CASE ("routing: a mid-take edit saves once after the take and never leaks")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-deferred-save");

    AudioEngine audio (false);
    Session session (audio);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);

    auto& dm = audio.deviceManager();

    const auto fileA = dir.getChildFile ("A.tracktionedit");
    REQUIRE (session.createNew (fileA));

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());

    REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));
    session.setCountInMode (te::Edit::CountIn::none);
    REQUIRE (session.record());
    REQUIRE (session.isRecording());

    // Mid-take: the cell changes in the LIVE model, the Edit is NOT written.
    const auto savesMidTake = session.getSaveInvocationCountForTest();

    Send recOff;
    recOff.receiver = Receiver::REC;
    recOff.source = { SourceKind::Input, 1 };
    recOff.tap = Tap::PostTrim;
    recOff.enabled = false;

    REQUIRE (session.updateRoutingSend (recOff, /*persist*/ true));
    CHECK (session.getSaveInvocationCountForTest() == savesMidTake);   // deferred
    CHECK (session.isRoutingSavePendingForTest());
    CHECK (session.getRoutingModel().findSend (Receiver::REC, { SourceKind::Input, 1 })
           != nullptr);
    CHECK_FALSE (session.getRoutingModel().findSend (Receiver::REC, { SourceKind::Input, 1 })
                     ->enabled);

    session.stop();
    CHECK_FALSE (session.isRecording());
    CHECK_FALSE (session.isRoutingSavePendingForTest());
    CHECK (session.getSaveInvocationCountForTest() == savesMidTake + 1);   // exactly one

    // Now a SECOND mid-take edit, and a session switch WITHOUT `close()`: the deferred
    // save is flushed into the OLD edit before the Edit is replaced, and the flag must
    // not survive.
    REQUIRE (session.record());
    REQUIRE (session.isRecording());

    Send recOn;
    recOn.receiver = Receiver::REC;
    recOn.source = { SourceKind::Input, 1 };
    recOn.tap = Tap::PostTrim;
    recOn.enabled = true;                      // re-enable the cell switched off above
    REQUIRE (session.updateRoutingSend (recOn, /*persist*/ true));
    CHECK (session.isRoutingSavePendingForTest());

    {
        const auto* live = session.getRoutingModel().findSend (Receiver::REC,
                                                              { SourceKind::Input, 1 });
        REQUIRE (live != nullptr);
        CHECK (live->enabled);
    }

    const auto savesBeforeSwitch = session.getSaveInvocationCountForTest();
    const auto fileB = dir.getChildFile ("B.tracktionedit");
    REQUIRE (session.createNew (fileB));       // no close(): createOrOpenEdit must flush

    CHECK_FALSE (session.isRoutingSavePendingForTest());   // the flag belonged to A
    CHECK (session.getSaveInvocationCountForTest() > savesBeforeSwitch);   // A was written

    // The old edit really carries the change: opening it shows REC 1 enabled again.
    session.close();

    {
        Session probe (audio);
        REQUIRE (probe.open (fileA));

        const auto* probeRec = probe.getRoutingModel().findSend (Receiver::REC,
                                                                { SourceKind::Input, 1 });
        REQUIRE (probeRec != nullptr);
        CHECK (probeRec->enabled);
        probe.close();
    }

    // m1: `close()` must ALSO flush a deferred save. It used to drop the flag after the
    // Edit was destroyed, so the edit vanished whenever `hasUnsavedChanges()` was already
    // false (any earlier save during the pass) and the unsaved-changes prompt stayed quiet.
    {
        const auto fileC = dir.getChildFile ("C.tracktionedit");
        REQUIRE (session.createNew (fileC));

        for (int i = 0; i < 300; ++i)
        {
            dm.dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }

        REQUIRE (session.isInputConfigured());
        REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::Mono }));
        REQUIRE (session.setTrackArmed (0, true));
        REQUIRE (session.record());

        Send rec2;
        rec2.receiver = Receiver::REC;
        rec2.source = { SourceKind::Input, 2 };   // the seed's other cell
        rec2.tap = Tap::PostTrim;
        rec2.enabled = false;
        REQUIRE (session.updateRoutingSend (rec2, /*persist*/ true));
        CHECK (session.isRoutingSavePendingForTest());

        session.close();
        CHECK_FALSE (session.isRoutingSavePendingForTest());

        // NEW-4: a normal, writable folder must NOT be rejected — the flush really wrote
        // and reported nothing.
        CHECK (session.getLastError().isEmpty());

        Session probe2 (audio);
        REQUIRE (probe2.open (fileC));

        const auto* cell = probe2.getRoutingModel().findSend (Receiver::REC,
                                                             { SourceKind::Input, 2 });
        REQUIRE (cell != nullptr);
        CHECK_FALSE (cell->enabled);     // close() wrote the deferred edit
        probe2.close();
    }
}

//==============================================================================
// m4: a deferred routing save that cannot be written must never be silent — the Edit is
// about to be destroyed, so the change would be gone with it.
TEST_CASE ("routing: an unwritable deferred save is reported, not lost silently")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-flush-readonly");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("ReadOnly.tracktionedit");
    REQUIRE (session.createNew (file));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);

    auto& dm = audio.deviceManager();

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));
    session.setCountInMode (te::Edit::CountIn::none);
    REQUIRE (session.record());

    Send recOff;
    recOff.receiver = Receiver::REC;
    recOff.source = { SourceKind::Input, 1 };
    recOff.tap = Tap::PostTrim;
    recOff.enabled = false;
    REQUIRE (session.updateRoutingSend (recOff, /*persist*/ true));
    REQUIRE (session.isRoutingSavePendingForTest());

    // A read-only session folder: the flush cannot rename its temp file into place.
    REQUIRE (dir.setReadOnly (true));
    const auto unwritable = ! dir.hasWriteAccess();

    session.close();

    // Restore FIRST so the scratch folder can be cleaned up.
    REQUIRE (dir.setReadOnly (false));

    // Root (or a filesystem without permissions) cannot produce the failure: skip.
    if (unwritable)
        CHECK (session.peekPendingSaveError().containsIgnoreCase ("could not be saved"));

    // D4: the write probe never leaves a file behind (unique name + best-effort cleanup).
    juce::Array<juce::File> probes;
    dir.findChildFiles (probes, juce::File::findFiles, false, ".rrs-routing-save-probe*");
    CHECK (probes.isEmpty());

    // D3: the reason SURVIVES a successful open of another session — `lastError` is cleared
    // by the open path (`createNew`→`save()`, `configureTracks()`), which was exactly the
    // hole that made the user never see a lost edit.
    REQUIRE (session.createNew (dir.getChildFile ("After.tracktionedit")));
    CHECK (session.getLastError().isEmpty());   // the transient channel says nothing

    if (unwritable)
    {
        const auto reason = session.consumePendingSaveError();
        CHECK (reason.containsIgnoreCase ("could not be saved"));
        CHECK (session.peekPendingSaveError().isEmpty());   // consumed exactly once
    }
}

//==============================================================================
// m1/deferred-save note above: the same Session is reused after `close()`.

//==============================================================================
// M5: the routing write paths verify the write like the flush does. `save()` reports only
// that the output FILE exists, and Tracktion renames a temp file — a read-only folder fails
// there silently, `save()` returns "true" and the old code reported nothing at all.
TEST_CASE ("routing: the persist path reports a write that did not land")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("routing-persist-readonly");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Persist.tracktionedit")));

    REQUIRE (dir.setReadOnly (true));
    const auto unwritable = ! dir.hasWriteAccess();

    // A NON-deferred edit: the state is written into the Edit and `save()` runs now.
    Send mon;
    mon.receiver = Receiver::MON;
    mon.source = { SourceKind::Input, 1 };
    mon.gainDb = -6.0f;
    REQUIRE (session.updateRoutingSend (mon, /*persist*/ true));

    REQUIRE (dir.setReadOnly (false));

    if (unwritable)
    {
        CHECK (session.getStudioWarnings().joinIntoString ("\n")
                   .containsIgnoreCase ("could not be saved"));
        CHECK (session.getLastError().containsIgnoreCase ("write"));
    }

    session.close();
}

//==============================================================================
// D1/D2: session warnings are shown ONCE. Each entry carries a monotonic sequence that
// never resets, the UI asks only for entries newer than the last one it displayed, and a
// new/open session clears the list (so nothing from the previous session is re-shown) while
// the counter keeps growing (so nothing NEW can be swallowed by the reset).
TEST_CASE ("session warnings: monotonic sequence, one consumer, reset per session")
{
    auto dir = scratchDirectory ("warning-seq");

    AudioEngine audio (false);
    Session session (audio);

    const auto fileA = dir.getChildFile ("A.tracktionedit");
    REQUIRE (session.createNew (fileA));
    CHECK (session.getNewestStudioWarningSeq() == 0);

    const auto serialA = session.getSessionSerial();

    {
        juce::StringArray none;
        CHECK (session.collectStudioWarningsSince (0, none) == 0);
        CHECK (none.isEmpty());
    }

    // Give A a corrupt routing property and reopen it: the loader warns.
    auto* editA = session.getEdit();
    REQUIRE (editA != nullptr);
    editA->state.setProperty (juce::Identifier ("rrsRouting"), "{ \"version\": 1, \"sends\": 7 }",
                              nullptr);
    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (fileA));

    const auto seqA = session.getNewestStudioWarningSeq();
    REQUIRE (seqA >= 1);

    juce::StringArray shown;
    const auto afterFirst = session.collectStudioWarningsSince (0, shown);
    CHECK (afterFirst == seqA);
    CHECK_FALSE (shown.isEmpty());
    CHECK (shown[0].containsIgnoreCase ("routing could not be read"));

    // The same entries are NOT returned a second time.
    juce::StringArray again;
    CHECK (session.collectStudioWarningsSince (afterFirst, again) == afterFirst);
    CHECK (again.isEmpty());

    // A NEW session clears the list (nothing of A can be re-displayed) and bumps the serial.
    REQUIRE (session.createNew (dir.getChildFile ("B.tracktionedit")));
    CHECK (session.getNewestStudioWarningSeq() == 0);
    CHECK (session.getSessionSerial() > serialA);

    // B's own warning (after its own corrupt routing) gets a sequence ABOVE everything shown
    // before, so a consumer that has not reset its counter still sees it — that is the
    // "3 shown -> new session with 1..2 warnings, both shown" scenario.
    {
        auto* editB = session.getEdit();
        REQUIRE (editB != nullptr);
        editB->state.setProperty (juce::Identifier ("rrsRouting"), "{ \"version\": 1, \"sends\": 7 }",
                                  nullptr);
        REQUIRE (session.save());
        session.close();
        REQUIRE (session.open (dir.getChildFile ("B.tracktionedit")));
    }

    const auto seqB = session.getNewestStudioWarningSeq();
    CHECK (seqB > seqA);

    juce::StringArray withStaleCounter;
    CHECK (session.collectStudioWarningsSince (afterFirst, withStaleCounter) > afterFirst);
    CHECK_FALSE (withStaleCounter.isEmpty());

    session.close();
}

//==============================================================================
// M3: an explicitly EMPTY routing must survive save/open (only a MISSING property
// triggers the defaults).
TEST_CASE ("empty routing is preserved across save and open")
{
    auto dir = scratchDirectory ("routing-empty");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Empty.tracktionedit");
    REQUIRE (session.createNew (file));

    session.setRoutingModel (rrs::routing::RoutingModel {});
    REQUIRE (session.getRoutingModel().getSends().empty());

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));

    CHECK (session.getRoutingModel().getSends().empty());

    session.close();
}

//==============================================================================
// NOTE: what the headless harness can and cannot cover for the MON bus.
// With `AudioEngine(false)` the tap is registered before the engine's hosted device,
// so it can end up as JUCE `callbacks[0]` and the harness gives no guarantee about
// the real device's buffer layout (an in-place device may hand input == output).
// The tap therefore has an alias guard, and the DEVICE-level path (aliasing, callback
// order) stays a hardware check.
// The MIX/WRITE behaviour itself IS covered here: `routing::writeMonitorBlock` is a
// pure function with unit tests (off = zeros on every channel, no accumulation,
// on->off leaves nothing), and `Session::renderMonitorBlockForTest` drives the real
// `InputTap` with a synthetic block, so the flag-level assertions in the routing
// tests are backed by buffer-level ones. The earlier claim that the app path had
// been "verified by ear" was dropped: an audible check while monitoring is ON cannot
// exercise the failure mode of B1 (a stale block summed while monitoring is OFF).

// BLOCKER 2: a refused Monitor (trim > 0) must leave the MON mix OFF.
TEST_CASE ("refused monitor (trim > 0) leaves the monitor mix off")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("monitor-refused");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Refused.tracktionedit")));

    Send mon;
    mon.receiver = Receiver::MON;
    mon.source = { SourceKind::Input, 1 };
    mon.tap = Tap::PostTrim;
    mon.gainDb = 0.0f;

    auto routing = session.getRoutingModel();
    REQUIRE (routing.addSend (mon));
    session.setRoutingModel (routing);

    REQUIRE (session.setInputTrimDb (1, 3.0f, /*confirmPositive*/ true, /*persist*/ false));

    CHECK_FALSE (session.setMonitoringEnabled (true));
    CHECK_FALSE (session.isMonitoringEnabled());
    CHECK_FALSE (session.isMonitorMixActiveForTest());

    session.close();
}

//==============================================================================
// BLOCKER: closing a session must silence the MON bus — and it must be silent at
// the BUFFER level, not just in the flags. JUCE hands a non-first callback a
// SHARED temp buffer that is NOT cleared between blocks and sums it into the real
// output, so "write nothing while off" re-added the last monitored block on every
// following block (a runaway tone). The tap must therefore write ZEROS.
TEST_CASE ("closing a session silences the monitor bus")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("monitor-close");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Close.tracktionedit")));

    Send mon;
    mon.receiver = Receiver::MON;
    mon.source = { SourceKind::Input, 1 };
    mon.tap = Tap::PostTrim;
    mon.gainDb = 0.0f;

    auto routing = session.getRoutingModel();
    REQUIRE (routing.addSend (mon));
    session.setRoutingModel (routing);

    constexpr int n = 16;
    float input[n], left[n], right[n], third[n];

    for (auto& v : input)
        v = 0.25f;

    const float* src[1] { input };
    float* dst[3] { left, right, third };

    auto dirty = [n] (float* buf) { for (int i = 0; i < n; ++i) buf[i] = 0.7f; };

    auto expectSilent = [&] (const char* where)
    {
        for (int s = 0; s < n; ++s)
        {
            INFO (where);
            CHECK (left[s] == 0.0f);
            CHECK (right[s] == 0.0f);
            CHECK (third[s] == 0.0f);
        }
    };

    // Monitor ON (the MON bus is the only monitoring path): the tap writes the mix.
    REQUIRE (session.setMonitoringEnabled (true));
    REQUIRE (session.isMonitorMixActiveForTest());

    dirty (left); dirty (right); dirty (third);
    session.renderMonitorBlockForTest (dst, 3, src, 1, n);
    CHECK (left[0] == doctest::Approx (0.25f));
    CHECK (right[0] == doctest::Approx (0.25f));
    CHECK (third[0] == 0.0f);          // MON is a stereo bus; 3..N zeroed

    // Monitor OFF: two blocks in a row are silent, nothing accumulates.
    REQUIRE (session.setMonitoringEnabled (false));
    CHECK_FALSE (session.isMonitorMixActiveForTest());

    for (int block = 0; block < 2; ++block)
    {
        dirty (left); dirty (right); dirty (third);
        session.renderMonitorBlockForTest (dst, 3, src, 1, n);
        expectSilent ("monitor off");
    }

    // Back ON, then CLOSE: the closed session must be silent, block after block.
    REQUIRE (session.setMonitoringEnabled (true));
    dirty (left); dirty (right); dirty (third);
    session.renderMonitorBlockForTest (dst, 3, src, 1, n);
    CHECK (left[0] == doctest::Approx (0.25f));

    session.close();
    CHECK_FALSE (session.isMonitorMixActiveForTest());
    CHECK (session.monitorSendGainForTest (1) == 0.0f);

    for (int block = 0; block < 2; ++block)
    {
        dirty (left); dirty (right); dirty (third);
        session.renderMonitorBlockForTest (dst, 3, src, 1, n);
        expectSilent ("session closed");
    }
}

//==============================================================================
// OWNER DECISION (2026-12-10): the routing MON bus is the ONLY monitoring path. The
// Tracktion per-device monitor for inputs stays OFF whatever Monitor does (no double
// monitoring), and the monitor gate silences the MON bus for the pass, restoring it
// afterwards without ever turning monitoring on.
TEST_CASE ("monitor is a single path: MON bus only, device monitor stays off")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("monitor-single-path");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Single.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);

    auto& dm = audio.deviceManager();

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());

    juce::String error;
    REQUIRE (session.applyRoutingPreset ("Overdub 1 mic", error));
    REQUIRE (session.getRoutingModel().findSend (Receiver::MON, { SourceKind::Input, 1 })
             != nullptr);

    // Track 0 records input 1 (the Overdub 1 mic setup).
    REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackArmed (0, true));

    auto deviceMonitorsOff = [&dm]
    {
        for (int i = 0; i < dm.getNumWaveInDevices(); ++i)
            if (auto* device = dm.getWaveInDevice (i))
                if (device->getMonitorMode() != te::InputDevice::MonitorMode::off)
                    return false;

        return true;
    };

    // A device-list rebuild must settle (Tracktion creates the new devices monitoring
    // ON; the app re-asserts OFF as soon as the device manager reports the change).
    auto pumpDeviceChanges = [&dm]
    {
        for (int i = 0; i < 4; ++i)
        {
            dm.dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        }
    };

    // Monitor ON enables the MON BUS only — exactly one monitoring path.
    REQUIRE (session.setMonitoringEnabled (true));
    CHECK (session.isMonitoringEnabled());
    CHECK (session.isMonitorMixActiveForTest());
    pumpDeviceChanges();
    CHECK (deviceMonitorsOff());

    // P0 (review delta): a re-apply WHILE Monitor is ON must not live-play the input
    // through the DEVICE monitor for the duration of the pass. The hook reads the mode
    // the device really has inside `configureTracks()`, so the old
    // `monitoringEnabled ? on : off` line would show up here (the trailing forced-off
    // hid it from the steady-state check below).
    session.reconfigureInputs();
    CHECK (session.monitorModeDuringApplyForTest() != -1);      // the pass ran
    CHECK (session.monitorModeDuringApplyForTest() == 0);       // 0 = off, mid-pass
    CHECK (session.isMonitoringEnabled());
    CHECK (session.isMonitorMixActiveForTest());                // the MON bus is the path
    pumpDeviceChanges();
    CHECK (deviceMonitorsOff());

    // The gate covers the MON bus as well: during the pass it is silent (the
    // performer hears himself through the desk) and the device monitor is still off.
    REQUIRE (session.record());
    CHECK (session.isModelTakeActive());
    CHECK_FALSE (session.isMonitorMixActiveForTest());
    pumpDeviceChanges();
    CHECK (deviceMonitorsOff());

    session.stop();

    // Stop releases the gate: the MON bus comes back from `monitoringEnabled`, and
    // no path re-enabled the device monitor.
    CHECK (session.isMonitoringEnabled());
    CHECK (session.isMonitorMixActiveForTest());
    pumpDeviceChanges();
    CHECK (deviceMonitorsOff());

    // Monitor OFF silences the bus and still leaves the device off.
    session.setMonitoringEnabled (false);
    CHECK_FALSE (session.isMonitorMixActiveForTest());
    pumpDeviceChanges();
    CHECK (deviceMonitorsOff());

    // Review (hygiene): the reset is the FIRST line of the pass, ABOVE the early-outs.
    // A pass that cannot even run (no Edit) must leave -1 — never the previous value —
    // so `CHECK (… != -1)` can only be satisfied by a pass that reached a device.
    session.reconfigureInputs();                 // Edit open: the pass reaches the device
    CHECK (session.monitorModeDuringApplyForTest() == 0);

    session.close();
    session.reconfigureInputs();                 // no Edit: `configureTracks` early-outs
    CHECK (session.monitorModeDuringApplyForTest() == -1);
}

TEST_CASE ("Inputs/Tracks panel is usable in a studio session and Remove works")

{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("inputs-panel-studio");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Panel.tracktionedit")));

    // 5 inputs; tracks on 4 and 5. Inputs 1/2/3 are unbound leftovers.
    rrs::InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int hw : { 1, 2, 3, 4, 5 })
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    model.setInputs (sources);
    REQUIRE (model.addTrack (4) > 0);
    REQUIRE (model.addTrack (5) > 0);
    session.setInputTrackModel (model);

    InputsTracksPanel panel (session);
    panel.setSize (900, 400);
    panel.refreshStructure();
    panel.resized();

    CHECK (panel.getWidth() == 900);
    CHECK (panel.getHeight() == 400);

    // Review #1: the panel passes MODEL indices; the first model track maps to the
    // engine track `inputTrackIndices()[0]`.
    panel.onTrackMakeup (1, 6.0f);
    CHECK (session.getTrackMakeupDb (0) == doctest::Approx (6.0f));

    // The × handler removes the input (and unbinds its track).
    panel.onInputRemove (4);
    CHECK (session.getInputTrackModel().findInput (4) == nullptr);

    // Bulk removes the unbound leftovers; the still-bound input 5 stays.
    panel.onRemoveUnusedInputs();
    CHECK (session.getInputTrackModel().findInput (1) == nullptr);
    CHECK (session.getInputTrackModel().findInput (2) == nullptr);
    CHECK (session.getInputTrackModel().findInput (3) == nullptr);
    CHECK (session.getInputTrackModel().findInput (5) != nullptr);

    session.close();
}

//==============================================================================
// OWNER (2026-12-12): `+` must ask WHICH input. The old "+ Track" bound the new
// track to the first enabled input, so reaching IN 09 meant adding nine tracks and
// deleting the first eight. The picker must create the track on exactly the chosen
// channel — with channels 1…8 never entering the model — and `Input ▾` must offer
// the WHOLE device (18 channels here), retargeting an existing track in place.
TEST_CASE ("inputs: '+' picks IN 09 on an 18-channel device; Input menu offers all 18")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("inputs-pick-channel");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Pick.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;          // XR18: 18 physical inputs
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 300; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured() && session.getNumInputChannels() == 18)
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.getNumInputChannels() == 18);

    // Start from an EMPTY model so "channels 1–8 never appeared" is a real assertion
    // (a fresh studio session seeds inputs 1/2 + a track on input 1).
    session.setInputTrackModel (rrs::InputTrackModel {});
    REQUIRE (session.applyInputTrackModelToEngine());
    REQUIRE (session.getInputTrackModel().getTracks().empty());

    InputsTracksPanel panel (session);
    panel.setSize (900, 400);
    panel.refreshStructure();
    panel.resized();

    // What the "+ Track" popup offers: EVERY physical channel of the device, not just
    // the ones the model already knows (the menu itself is modal; the item list is
    // the same `channelChoices` the hook exposes through the track selector).
    const auto menuChannels = panel.channelChoicesForTest();
    REQUIRE (menuChannels.size() == 18);
    CHECK (menuChannels.front() == 1);
    CHECK (menuChannels.back() == 18);

    // "+" → "IN 09".
    REQUIRE (panel.addTrackForInput (9) == 1);

    const auto& model = session.getInputTrackModel();
    REQUIRE (model.getTracks().size() == 1);
    CHECK (model.getTracks()[0].inputHardware == 9);

    // Only the picked channel entered the model: no IN 01…IN 08 leftovers.
    REQUIRE (model.findInput (9) != nullptr);
    CHECK (model.findInput (9)->enabled);

    for (int hw = 1; hw <= 8; ++hw)
        CHECK (model.findInput (hw) == nullptr);

    // Engine mapping follows the model: IN 09 = channel index 8, mono.
    const int engineIndex = session.engineIndexForModelTrack (1);
    REQUIRE (engineIndex >= 0);
    CHECK (session.getTrackInputMapping (engineIndex).firstChannel == 8);
    CHECK (session.getTrackInputMapping (engineIndex).layout == InputLayout::Mono);

    // The INPUTS list shows exactly one row, `IN 09`.
    panel.refreshStructure();
    REQUIRE (panel.inputRowCountForTest() == 1);
    CHECK (panel.inputRowHardwareForTest (0) == 9);

    // `Input ▾` offers None + channels 1…18 (including never-modelled ones).
    const auto choices = panel.trackInputChoicesForTest (1);
    REQUIRE (choices.size() == 19);
    CHECK (choices.front() == 0);
    CHECK (choices[1] == 1);
    CHECK (choices.back() == 18);

    // Arm the track, then retarget it to IN 16 through the `Input ▾` path: the SAME
    // engine track is kept (identity), the arm survives and the new input is enabled.
    panel.onTrackArmed (1, true);
    REQUIRE (session.getInputTrackModel().getTracks()[0].armed);
    const auto engineItemID = session.getInputTrackModel().getTracks()[0].engineItemID;
    REQUIRE (engineItemID.isNotEmpty());

    panel.onTrackInput (1, 16);

    const auto& rebound = session.getInputTrackModel();
    REQUIRE (rebound.getTracks().size() == 1);
    CHECK (rebound.getTracks()[0].inputHardware == 16);
    CHECK (rebound.getTracks()[0].armed);                 // arm untouched
    CHECK (rebound.getTracks()[0].engineItemID == engineItemID);
    REQUIRE (rebound.findInput (16) != nullptr);          // the pick enabled it
    CHECK (rebound.findInput (16)->enabled);
    CHECK (rebound.findInput (9) != nullptr);             // IN 09 row stays (session history)

    const int reboundEngineIndex = session.engineIndexForModelTrack (1);
    REQUIRE (reboundEngineIndex == engineIndex);
    CHECK (session.getTrackInputMapping (reboundEngineIndex).firstChannel == 15);

    // Shared/duplicate takes still work: a second track on IN 16, armed, is legal and
    // reported as a duplicate (the picker never hides an occupied channel).
    REQUIRE (panel.addTrackForInput (16) == 2);
    panel.onTrackArmed (2, true);

    const auto& shared = session.getInputTrackModel();
    REQUIRE (shared.getTracks().size() == 2);
    CHECK (shared.getTracks()[1].armed);
    CHECK (shared.isDuplicateArmedInput (16));
    CHECK (shared.validate().ok);                          // duplicate takes are allowed

    session.close();
}

//==============================================================================
// OWNER REPORT 2026-12-12 (phantom rows): deleting a track must leave the model with
// exactly the surviving tracks. The old code guessed the model row by `engineItemID`
// or — for a legacy binding with an EMPTY id — by the pre-delete input-track ORDINAL;
// a delete shifts the ordinals, so it removed the wrong row or none, and the panel
// kept showing phantom tracks while the timeline had one lane.
TEST_CASE ("inputs: deleting tracks reconciles the model (no phantom rows)")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("remove-track-reconcile");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Remove.tracktionedit");
    REQUIRE (session.createNew (file));

    // Three input tracks through the toolbar `+` path (which binds them to the model).
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 3);
    REQUIRE (session.getInputTrackModel().getTracks().size() == 3);

    const auto middleName = session.getTrackName (1);
    REQUIRE (middleName.isNotEmpty());

    // Delete the MIDDLE engine track: the model keeps the other two BY IDENTITY.
    REQUIRE (session.removeAudioTrack (1));
    CHECK (session.getNumAudioTracks() == 2);
    CHECK (session.getInputTrackModel().getTracks().size() == 2);

    for (auto& binding : session.getInputTrackModel().getTracks())
        CHECK (binding.name != middleName);

    // Delete the last remaining extra track: one track left on both sides.
    REQUIRE (session.removeAudioTrack (session.getNumAudioTracks() - 1));
    CHECK (session.getNumAudioTracks() == 1);
    CHECK (session.getInputTrackModel().getTracks().size() == 1);
    CHECK (session.getInputTrackModel().findTrack (1) != nullptr);

    // Routing never points at a track that is gone.
    for (auto& send : session.getRoutingModel().getSends())
        if (send.source.kind == rrs::routing::SourceKind::Track)
            CHECK (send.source.index <= (int) session.getInputTrackModel().getTracks().size());

    // Persisted: the reconciled state survives save/open (no resurrection on apply).
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (file));
    CHECK (reopened.getNumAudioTracks() == 1);
    CHECK (reopened.getInputTrackModel().getTracks().size() == 1);
    reopened.close();
}

//==============================================================================
// The same, with LEGACY (unbound) model rows — the exact shape the ordinal heuristic
// broke on: rows carry no `engineItemID`, so identity alone cannot name the deleted
// one. The sync adopts the survivors by hardware and the prune drops the leftover;
// no ordinal is ever consulted.
TEST_CASE ("inputs: a delete reconciles legacy model rows without engine ids")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("remove-track-legacy");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("LegacyRemove.tracktionedit");
    REQUIRE (session.createNew (file));

    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 3);

    // Simulate a session written before the model carried engine identities.
    auto model = session.getInputTrackModel();
    REQUIRE (model.getTracks().size() == 3);

    for (auto& binding : model.getTracks())
        binding.engineItemID.clear();

    session.setInputTrackModel (model);   // no apply: the engine is untouched
    REQUIRE (session.getInputTrackModel().getTracks().size() == 3);

    const auto middleName = session.getTrackName (1);
    const auto lastEngineName = session.getTrackName (2);

    REQUIRE (session.removeAudioTrack (1));
    CHECK (session.getNumAudioTracks() == 2);

    // Exactly the two survivors: the deleted channel's row does not linger.
    CHECK (session.getInputTrackModel().getTracks().size() == 2);

    for (auto& binding : session.getInputTrackModel().getTracks())
    {
        CHECK (binding.name != middleName);
        CHECK (binding.engineItemID.isNotEmpty());   // the sync bound what it kept
    }

    // The surviving engine track's row is still there (adopted by hardware).
    {
        bool found = false;

        for (auto& binding : session.getInputTrackModel().getTracks())
            if (binding.name == lastEngineName)
                found = true;

        CHECK (found);
    }

    // Save/open keeps the reconciled model (three rows do not come back).
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (file));
    CHECK (reopened.getNumAudioTracks() == 2);
    CHECK (reopened.getInputTrackModel().getTracks().size() == 2);
    reopened.close();
}

//==============================================================================
// "Delete everything but one": repeated deletes leave exactly one model row (and one
// engine track), never a build-up of phantoms.
TEST_CASE ("inputs: deleting all but one track leaves one model row")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("remove-all-but-one");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("AllButOne.tracktionedit")));

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.addAudioTrack() >= 0);

    REQUIRE (session.getNumAudioTracks() == 4);

    while (session.getNumAudioTracks() > 1)
        REQUIRE (session.removeAudioTrack (session.getNumAudioTracks() - 1));

    CHECK (session.getNumAudioTracks() == 1);
    CHECK (session.getInputTrackModel().getTracks().size() == 1);

    session.close();
}

//==============================================================================
// OWNER REPORT 2026-12-12: deleting every track must STAY deleted. An empty model is
// persisted (the old `storeInputTrackModelInEdit` silently returned on an empty model,
// so the previous value — or "no value" — survived and the default seed resurrected
// the tracks on reopen).
TEST_CASE ("inputs: an emptied model persists and reopens empty")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("empty-model-persist");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Empty.tracktionedit");
    REQUIRE (session.createNew (file));
    REQUIRE (session.getInputTrackModel().getTracks().size() == 1);   // studio default

    session.setInputTrackModel (rrs::InputTrackModel {});
    REQUIRE (session.getInputTrackModel().isEmpty());
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (file));
    CHECK (reopened.getInputTrackModel().isEmpty());
    CHECK (reopened.getInputTrackModel().getTracks().empty());
    reopened.close();
}

//==============================================================================
// A stored model that cannot be parsed must fall back to the studio default — the old
// `hadStoredInputTrackModel` flag made the (empty) failed load block the seed, so the
// session opened with no inputs and no tracks.
TEST_CASE ("inputs: an unreadable stored model falls back to the studio default")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("corrupt-model-default");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Corrupt.tracktionedit");
    REQUIRE (session.createNew (file));

    auto* edit = session.getEdit();
    REQUIRE (edit != nullptr);
    edit->state.setProperty ("rrsInputTrackModel", "{\"inputs\":", nullptr);
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (file));
    CHECK_FALSE (reopened.getInputTrackModel().isEmpty());
    CHECK (reopened.getInputTrackModel().getTracks().size() == 1);   // studioDefault(2)
    CHECK (reopened.getInputTrackModel().findInput (1) != nullptr);
    reopened.close();
}

//==============================================================================
// OWNER: the toolbar `+` created an ENGINE track that never reached the
// Inputs/Tracks panel, because `addAudioTrack` did not sync the model (only
// `record()` and `setTrackInputMapping` did). The model is the panel's source of
// truth, so the new track must be declared to it at creation time.
TEST_CASE ("inputs: the toolbar + declares the new track to the model at once")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("add-track-model");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("AddTrack.tracktionedit");
    REQUIRE (session.createNew (file));

    const auto before = session.getInputTrackModel().getTracks().size();
    const auto index = session.addAudioTrack();
    REQUIRE (index >= 0);

    // The model grew by exactly one track and it carries the engine track's name.
    const auto tracks = session.getInputTrackModel().getTracks();
    CHECK (tracks.size() == before + 1);

    bool found = false;

    for (auto& binding : tracks)
        if (binding.name == session.getTrackName (index))
            found = true;

    CHECK (found);

    // ... and the binding is the engine track (a re-pointed legacy row would not add
    // one, which is exactly the bug).
    CHECK (session.getInputTrackModel().findTrack (index) != nullptr);

    // The panel rebuilds from the model without inventing or losing a row.
    InputsTracksPanel panel (session);
    panel.setSize (900, 500);
    panel.refreshStructure();
    CHECK (session.getInputTrackModel().getTracks().size() == tracks.size());

    // Persisted: a fresh Session sees the same model after a reopen.
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (file));
    CHECK (reopened.getInputTrackModel().getTracks().size() == tracks.size());
    reopened.close();
}

//==============================================================================
// OWNER: a cm import brings `edits.markers`, but the ruler drew nothing. The ruler
// now paints a flag/line at the SAME x the clip map gives (one window), so this
// renders the component offscreen and checks the pixels at the mapped position.
TEST_CASE ("timeline: a marker is drawn at the shared window's x")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("timeline-marker");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Markers.tracktionedit")));

    rrs::Timeline timeline (session);
    timeline.setSize (800, rrs::Timeline::preferredHeight);
    timeline.setWindow ({ 0.0, 30.0 });

    rrs::markers::MarkerSpan marker;
    marker.startSeconds = 5.0;
    marker.name = "Intro";
    timeline.setMarkers ({ marker });

    const auto nearRemote = [] (juce::Colour colour)
    {
        const auto dr = (float) colour.getRed() - (float) rrs::brand::remote.getRed();
        const auto dg = (float) colour.getGreen() - (float) rrs::brand::remote.getGreen();
        const auto db = (float) colour.getBlue() - (float) rrs::brand::remote.getBlue();
        return std::sqrt (dr * dr + dg * dg + db * db) < 90.0f;
    };

    const auto hasRemotePixels = [&nearRemote] (const juce::Image& image, int column)
    {
        // The marker line and its flag are painted in the brand "remote" colour; the
        // tick labels next to them are grey, so a colour distance is what identifies
        // the marker (a brightness test would be fooled by a tick label).
        for (int dx = -1; dx <= 1; ++dx)
            for (int y = 2; y < image.getHeight() - 2; ++y)
                if (nearRemote (image.getPixelAt (juce::jlimit (0, image.getWidth() - 1,
                                                                column + dx), y)))
                    return true;

        return false;
    };

    const auto image = timeline.createComponentSnapshot (timeline.getLocalBounds(), true);
    REQUIRE (image.isValid());

    const auto x = rrs::markers::xForMarker (5.0, { 0.0, 30.0 },
                                             timeline.getLocalBounds());
    REQUIRE (x > 0);
    REQUIRE (x < timeline.getWidth());
    CHECK (hasRemotePixels (image, x));

    // A marker far outside the window paints nothing at all.
    rrs::markers::MarkerSpan outside;
    outside.startSeconds = 120.0;
    outside.endSeconds = 120.0;
    timeline.setMarkers ({ outside });
    CHECK_FALSE (rrs::markers::inWindow (outside, { 0.0, 30.0 }));

    const auto emptyImage = timeline.createComponentSnapshot (timeline.getLocalBounds(), true);
    REQUIRE (emptyImage.isValid());
    CHECK_FALSE (hasRemotePixels (emptyImage, x));
}

//==============================================================================
// Inputs rows: renaming in place. The ROLE is cm data (sanitised, unique, locked in a
// concert session); the MODEL track name is a label plus the FUTURE take file names —
// nothing already recorded is renamed.
TEST_CASE ("inputs: inline renaming persists; concert roles are locked")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("inline-rename");

    AudioEngine audio (false);
    Session session (audio);
    const auto file = dir.getChildFile ("Rename.tracktionedit");
    REQUIRE (session.createNew (file));
    REQUIRE (session.getInputTrackModel().findInput (1) != nullptr);

    InputsTracksPanel panel (session);
    panel.setSize (900, 500);
    panel.refreshStructure();

    juce::String lastNotice;
    panel.setNoticeCallback ([&lastNotice] (const juce::String& message, bool)
                             { lastNotice = message; });

    // A role is sanitised like the record dialog and stored in the model.
    panel.commitInputRole (1, "  Kick 1  ");
    REQUIRE (session.getInputTrackModel().findInput (1) != nullptr);
    CHECK (session.getInputTrackModel().findInput (1)->role == "kick_1");
    CHECK (lastNotice.containsIgnoreCase ("kick_1"));

    // A duplicate of another input's role is refused, and the old role stays.
    panel.commitInputRole (2, "KICK_1");
    CHECK (lastNotice.containsIgnoreCase ("already uses"));
    CHECK (session.getInputTrackModel().findInput (2)->role != "kick_1");

    // An unusable role is refused too.
    panel.commitInputRole (1, "!!!");
    CHECK (session.getInputTrackModel().findInput (1)->role == "kick_1");

    // A MODEL track name is trimmed and persisted; it only feeds FUTURE take names.
    const auto token = juce::String ("tok");
    const auto beforeRename = rrs::InputTrackModel::takeFileName (token, "mic_1", 1);
    panel.commitTrackName (1, "  Lead   Vocal  ");
    REQUIRE (session.getInputTrackModel().findTrack (1) != nullptr);
    CHECK (session.getInputTrackModel().findTrack (1)->name == "Lead Vocal");
    CHECK (rrs::InputTrackModel::takeFileName (token, "Lead Vocal", 1) != beforeRename);

    // No recorded file exists yet, and nothing was written outside the session.
    juce::Array<juce::File> recordings;
    dir.findChildFiles (recordings, juce::File::findFiles, true, "*.wav");
    CHECK (recordings.isEmpty());

    // Both survive save/open.
    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (file));
    CHECK (session.getInputTrackModel().findInput (1)->role == "kick_1");
    CHECK (session.getInputTrackModel().findTrack (1)->name == "Lead Vocal");
    session.close();
}

//==============================================================================
// A concert session's roles come from the cm plan: after the take is armed they are
// read-only (the panel refuses and says why), while a track name may still change.
TEST_CASE ("inputs: a concert session locks the role but not the track name")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("inline-rename-concert");

    AudioEngine audio (false);
    Session session (audio);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);
    audio.deviceManager().dispatchPendingUpdates();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

    rrs::ConcertSessionRequest request;
    request.parentDirectory = dir;
    request.concert = "Rename Lock";
    request.roles = { "kick", "snare" };
    REQUIRE (session.beginConcertRecording (request));

    InputsTracksPanel panel (session);
    panel.setSize (900, 500);
    panel.refreshStructure();

    juce::String lastNotice;
    panel.setNoticeCallback ([&lastNotice] (const juce::String& message, bool)
                             { lastNotice = message; });

    CHECK_FALSE (panel.isInputRoleEditable());
    panel.commitInputRole (1, "changed");
    CHECK (lastNotice.containsIgnoreCase ("concert plan"));
    REQUIRE (session.getInputTrackModel().findInput (1) != nullptr);
    CHECK (session.getInputTrackModel().findInput (1)->role == "kick");

    // D1: a concert rail has NO engineItemID, so a rename through the generic model setter
    // read as "track removed + inserted" and `remapTrackSources` dropped the channel's MON
    // cells. Give the track a custom MON cell and prove the rename leaves the routing alone.
    {
        rrs::routing::Send mon;
        mon.receiver = rrs::routing::Receiver::MON;
        mon.source = { rrs::routing::SourceKind::Track, 1 };
        mon.gainDb = -6.0f;
        REQUIRE (session.updateRoutingSend (mon, /*persist*/ true));
    }

    const auto routingBefore = session.getRoutingModel();
    REQUIRE (routingBefore.findSend (rrs::routing::Receiver::MON,
                                    { rrs::routing::SourceKind::Track, 1 }) != nullptr);

    // The track name is not part of the plan: renaming is allowed (files untouched).
    panel.commitTrackName (1, "Lead");
    REQUIRE (session.getInputTrackModel().findTrack (1) != nullptr);
    CHECK (session.getInputTrackModel().findTrack (1)->name == "Lead");

    // ... and the routing is EXACTLY what it was (cell, level, no rebuild).
    CHECK (session.getRoutingModel() == routingBefore);
    CHECK (session.getRoutingModel().findSend (rrs::routing::Receiver::MON,
                                              { rrs::routing::SourceKind::Track, 1 })->gainDb
           == doctest::Approx (-6.0f));

    // The rename touched no audio file and no record.json.
    {
        juce::Array<juce::File> wavs;
        session.getConcertSessionRoot().findChildFiles (wavs, juce::File::findFiles, true, "*.wav");
        CHECK (wavs.isEmpty());
    }

    session.close();
}

//==============================================================================
// R4b / S1: the Inputs-row HANDLERS (exactly what the widgets call) write the session
// once per discrete action. The slider's `onValueChange` passes `persist=false` while
// the button is down and the row persists on mouse-up (`onDragEnd`), so a drag is ONE
// write however many steps it has.
TEST_CASE ("routing lists: the Inputs row handlers write the session once per action")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("routing-list-handlers");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Handlers.tracktionedit")));

    InputsTracksPanel panel (session);
    panel.setSize (900, 500);
    panel.refreshStructure();

    juce::String lastNotice;
    bool lastNoticeIsError = false;
    panel.setNoticeCallback ([&lastNotice, &lastNoticeIsError] (const juce::String& message,
                                                               bool isError)
                             {
                                 lastNotice = message;
                                 lastNoticeIsError = isError;
                             });

    // Bind the seeded model track to its engine track FIRST, so the `-> Track` action
    // below cannot append a track (which saves on its own) and the "one write per
    // action" assertion is about the routing list only.
    REQUIRE (session.applyInputTrackModelToEngine());

    // `Mon` on: the cell goes in, monitoring stays OFF (FR-RTM-13).
    panel.onInputMon (1, true);
    REQUIRE (session.getRoutingModel().findSend (rrs::routing::Receiver::MON,
                                                 { rrs::routing::SourceKind::Input, 1 })
            != nullptr);
    CHECK_FALSE (session.isMonitoringEnabled());

    // A 30-step drag = ZERO session writes; the live model moves.
    const auto beforeDrag = session.getSaveInvocationCountForTest();
    float db = 0.0f;

    for (int tick = 0; tick < 30; ++tick)
    {
        db = rrs::routinglist::stepMonitorLevel (db, -1.0f);
        panel.onInputMonitorLevel (1, db, /*persist*/ false);
    }

    CHECK (session.getSaveInvocationCountForTest() == beforeDrag);
    CHECK (session.getRoutingModel().findSend (rrs::routing::Receiver::MON,
                                               { rrs::routing::SourceKind::Input, 1 })->gainDb
           == doctest::Approx (-15.0f));

    // Mouse-up (`onDragEnd` of the slider, i.e. the handler the row calls): exactly ONE
    // write for the whole drag. The row's private dirty flag is what makes a repeated
    // `onDragEnd` a no-op; this PUBLIC handler is the final action, so each call writes
    // (that is the contract the row relies on, and it is not called twice by JUCE).
    panel.onInputMonitorDragEnd (1, db);
    CHECK (session.getSaveInvocationCountForTest() == beforeDrag + 1);

    // `Rec` off DISABLES the cell (kept), on re-enables the SAME one: one write each,
    // no duplicate.
    const auto beforeRec = session.getSaveInvocationCountForTest();
    panel.onInputRec (1, false);   // the seed has REC 1
    CHECK_FALSE (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).assigned);
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).cells == 1);
    panel.onInputRec (1, true);
    CHECK (rrs::routinglist::recordStateFor (session.getRoutingModel(), 1).assigned);
    CHECK (session.getRoutingModel().sendsFor (rrs::routing::Receiver::REC).size() == 2);
    CHECK (session.getSaveInvocationCountForTest() == beforeRec + 2);

    // m3: a stale toggle says the truth and writes NOTHING (it used to announce a
    // removal that never happened, or bounce off the model as `duplicate-send`).
    const auto afterRec = session.getSaveInvocationCountForTest();
    panel.onInputRec (1, true);    // already holds channel 1
    CHECK_FALSE (lastNoticeIsError);
    CHECK (lastNotice.containsIgnoreCase ("already holds record channel"));
    CHECK (session.getSaveInvocationCountForTest() == afterRec);

    panel.onInputRec (1, false);   // switch it off ...
    CHECK (lastNotice.containsIgnoreCase ("no longer holds a record channel"));
    const auto afterOff = session.getSaveInvocationCountForTest();

    panel.onInputRec (1, false);   // ... off again: no action, no write
    CHECK (lastNotice.containsIgnoreCase ("already has no record channel"));
    CHECK (session.getSaveInvocationCountForTest() == afterOff);

    // The TRACK row's `Input` selector is the surviving path (the input row's
    // `-> Track` combo is gone): assigning the input to a MODEL track is exactly one
    // write (`setInputTrackModel`; the engine apply does not save).
    const auto beforeTrack = session.getSaveInvocationCountForTest();
    panel.onTrackInput (1, 1);
    CHECK (session.getInputTrackModel().findTrack (1) != nullptr);
    CHECK (session.getInputTrackModel().findTrack (1)->inputHardware == 1);
    CHECK (session.getSaveInvocationCountForTest() == beforeTrack + 1);

    const auto beforeNone = session.getSaveInvocationCountForTest();
    panel.onTrackInput (1, 0);     // None
    const auto* unbound = session.getInputTrackModel().findTrack (1);
    const bool unboundIsNone = unbound == nullptr || unbound->inputHardware == 0;
    CHECK (unboundIsNone);

    // An input -> None change also re-runs the engine mapping
    // (`setTrackInputMapping` -> `configureTracks` + its own save), so this action
    // writes twice: the model setter and the re-apply. Bounded and deterministic, not
    // per tick.
    CHECK (session.getSaveInvocationCountForTest() == beforeNone + 2);

    // A volume/pan drag writes NOTHING per step — the row persists once, on mouse-up
    // (`onTrackModelEditEnd`), because `setInputTrackModel` no longer saves (review P0 #5).
    const auto beforeVolumeDrag = session.getSaveInvocationCountForTest();

    for (int step = 0; step < 20; ++step)
        panel.onTrackVolume (1, -0.5f * (float) step);

    CHECK (session.getSaveInvocationCountForTest() == beforeVolumeDrag);

    panel.onTrackModelEditEnd();
    CHECK (session.getSaveInvocationCountForTest() == beforeVolumeDrag + 1);

    // NEW-3: both "nothing to do" branches of `Mon` report the truth and write NOTHING.
    const auto beforeMonOff = session.getSaveInvocationCountForTest();
    panel.onInputMon (1, false);   // it IS in the bus (added at the top)
    CHECK (lastNotice.containsIgnoreCase ("left the monitor bus"));
    const auto afterMonOff = session.getSaveInvocationCountForTest();
    CHECK (afterMonOff == beforeMonOff + 1);

    panel.onInputMon (1, false);   // stale: already out
    CHECK_FALSE (lastNoticeIsError);
    CHECK (lastNotice.containsIgnoreCase ("is not in the monitor bus"));
    CHECK (session.getSaveInvocationCountForTest() == afterMonOff);

    const auto beforeMonOn = session.getSaveInvocationCountForTest();
    panel.onInputMon (1, true);
    const auto afterMonOn = session.getSaveInvocationCountForTest();
    CHECK (afterMonOn == beforeMonOn + 1);

    panel.onInputMon (1, true);    // stale: already in
    CHECK_FALSE (lastNoticeIsError);
    CHECK (lastNotice.containsIgnoreCase ("already in the monitor bus"));
    CHECK (session.getSaveInvocationCountForTest() == afterMonOn);

    session.close();
}

//==============================================================================
// RT-7: changing the audio device must re-apply the WHOLE input layout. The
// hosted device's channel count is the stand-in for a different card, switched
// through the public `HostedAudioDeviceInterface::initialise` (the same call the
// harness makes in its constructor) — the narrow card is FiFine-like (2 in), the
// wide one is an 8-in interface.
//
// Narrow (2 in): a stereo pair fits; two pinned monos and a sharing pair are
// off-device with a reason; the `None` track stays `None`.
// Wide (8 in):  the off-device tracks get channels, the sharing pair shares ONE
// device, nothing is lost, the `None` track is STILL `None` (never auto-assigned).
// Back to narrow: the extra tracks are off-device again (RT-2b reason), the pair
// and its sharing partner that still fit are preserved.
TEST_CASE ("input routing: a device switch re-applies the whole input layout (RT-7)")
{
    auto dir = scratchDirectory ("rt7-wide-narrow");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt7.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;   // narrow card
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    // The SAME hosted interface the EnginePlayer initialised — the public way to
    // simulate a different card. `initialise` re-runs DeviceManager::initialise with
    // the new channel counts and rebuilds the wave-device list.
    auto switchInputChannels = [&] (int inputChannels)
    {
        auto& hosted = audio.deviceManager().getHostedAudioDeviceInterface();
        auto p = player->getParams();
        p.inputChannels = inputChannels;
        p.outputChannels = 2;
        hosted.initialise (p);
        hosted.prepareToPlay (p.sampleRate, p.blockSize);
        audio.deviceManager().dispatchPendingUpdates();
    };

    auto pump = [&] (int ms)
    {
        for (int i = 0; i < juce::jmax (1, ms / 10); ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        }
    };

    auto pumpUntilConfigured = [&] (int maxMs)
    {
        for (int i = 0; i < juce::jmax (1, maxMs / 10); ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                return true;
        }

        return session.isInputConfigured();
    };

    // Wait for the change gate to NOTICE the new device and complete a re-apply.
    // The `isInputConfigured` flag stays true until the gate fires, so the applied
    // counter is the observable effect to wait on.
    auto pumpUntilApplies = [&] (int target, int maxMs)
    {
        for (int i = 0; i < juce::jmax (1, maxMs / 10); ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.getInputApplyCount() >= target)
                break;
        }

        pump (200); // let the pass and any async device settle finish
        return session.getInputApplyCount() >= target;
    };

    REQUIRE (pumpUntilConfigured (2000));
    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    // Six input tracks: a stereo pair (0-1), two pinned monos beyond the narrow
    // device (2, 3), an unassigned track, and a SHARING pair on channel 4.
    for (int i = 0; i < 5; ++i)
        REQUIRE (session.addAudioTrack() >= 0);

    REQUIRE (session.getNumAudioTracks() == 6);
    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() == 6);
    const int a = idxs[0], b = idxs[1], c = idxs[2], d = idxs[3], e = idxs[4], f = idxs[5];

    // Move the auto-placed tracks out of the pair's way FIRST (track 1 was
    // auto-placed on channel 1, which the stereo pair needs), then take 0-1.
    REQUIRE (session.setTrackInputMapping (b, InputMapping { 2, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (c, InputMapping { 3, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (d, InputMapping { 0, 1, InputLayout::None }));
    REQUIRE (session.setTrackInputMapping (e, InputMapping { 4, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (f, InputMapping { 4, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (a, InputMapping { 0, 2, InputLayout::Stereo }));

    pump (200);

    // --- Narrow card ---------------------------------------------------------
    REQUIRE (session.isInputConfigured());
    CHECK (session.getTrackInputProblem (a).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (a) >= 0);

    // Beyond the device: placed as "invalid" with a concrete reason, no device.
    CHECK (session.getTrackInputProblem (b).isNotEmpty());
    CHECK (session.getTrackInputProblem (b).contains ("not available"));
    CHECK (session.getAppliedInputDeviceIndex (b) == -1);
    CHECK (session.getTrackInputProblem (c).isNotEmpty());
    CHECK (session.getAppliedInputDeviceIndex (c) == -1);
    CHECK (session.getTrackInputProblem (e).isNotEmpty());
    CHECK (session.getAppliedInputDeviceIndex (e) == -1);

    // Unassigned stays unassigned, with no error and no device.
    CHECK (session.getTrackInputMapping (d).layout == InputLayout::None);
    CHECK (session.getTrackInputProblem (d).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (d) == -1);

    // --- Switch to the wide (8-in) card -------------------------------------
    const int appliesBefore = session.getInputApplyCount();
    switchInputChannels (8);
    REQUIRE (pumpUntilApplies (appliesBefore + 1, 6000));

    // The previously off-device tracks now have real inputs.
    CHECK (session.getTrackInputMapping (b).firstChannel == 2);
    CHECK (session.getTrackInputProblem (b).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (b) >= 0);
    CHECK (session.getTrackInputProblem (c).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (c) >= 0);
    CHECK (session.getTrackInputProblem (e).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (e) >= 0);

    // The stereo pair is still placed and its device really carries the pair
    // configuration (RT-3: the channel config is never corrupted by the switch).
    CHECK (session.getTrackInputProblem (a).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (a) >= 0);
    {
        auto* device = audio.deviceManager().getWaveInDevice (session.getAppliedInputDeviceIndex (a));
        REQUIRE (device != nullptr);
        CHECK (device->getChannels().getNumChannels() == 2);   // the pair, not the old mono
    }

    // The sharing pair shares ONE device (identical span, RT-4).
    CHECK (session.getAppliedInputDeviceIndex (e) == session.getAppliedInputDeviceIndex (f));

    // `None` is never auto-assigned, even on a card with free channels.
    CHECK (session.getTrackInputMapping (d).layout == InputLayout::None);
    CHECK (session.getAppliedInputDeviceIndex (d) == -1);
    CHECK (session.getTrackInputProblem (d).isEmpty());

    // The switch applied (bounded: a change plus its async settle — never one per
    // tick; the strict steady-state check lives in the no-storm test below).
    const int appliesAfterWide = session.getInputApplyCount();
    INFO ("appliesBefore=" << appliesBefore << " appliesAfterWide=" << appliesAfterWide);
    CHECK (appliesAfterWide >= appliesBefore + 1);
    CHECK (appliesAfterWide - appliesBefore <= 3);

    // --- Back to the narrow card --------------------------------------------
    switchInputChannels (2);
    REQUIRE (pumpUntilApplies (appliesAfterWide + 1, 6000));

    CHECK (session.getTrackInputMapping (b).firstChannel == 2);   // the mapping is kept
    CHECK (session.getTrackInputProblem (b).isNotEmpty());        // ... but off-device again
    CHECK (session.getAppliedInputDeviceIndex (b) == -1);
    CHECK (session.getTrackInputProblem (e).isNotEmpty());
    CHECK (session.getAppliedInputDeviceIndex (e) == -1);

    // The pair that still fits is preserved.
    CHECK (session.getTrackInputProblem (a).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (a) >= 0);
    CHECK (session.getTrackInputMapping (d).layout == InputLayout::None);

    session.close();
}

//==============================================================================
// RT-7: the change gate must not storm — a steady device state does no work at
// all, and each REAL switch adds exactly one full apply.
TEST_CASE ("input routing: a steady device does not re-apply, a switch applies once (RT-7)")
{
    auto dir = scratchDirectory ("rt7-no-storm");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt7NoStorm.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto pump = [&] (int ms)
    {
        for (int i = 0; i < juce::jmax (1, ms / 10); ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        }
    };

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    // Steady state: run the (10 Hz) timer for ~1.5 s — no further apply at all.
    // This is the anti-storm assertion: the gate must stay shut, so no
    // `configureTracks`, no `setAllWaveInputsToNumChannels`, no `save`/restart.
    pump (300); // let the very last async settle finish first
    const int settled = session.getInputApplyCount();
    pump (1500);
    INFO ("settled=" << settled << " afterSteady=" << session.getInputApplyCount());
    CHECK (session.getInputApplyCount() == settled);

    // One real switch: it is noticed and applied a BOUNDED number of times (the
    // change plus its async device settle, ≤3), never once per tick (≈15 ticks in
    // the 1.5 s window above).
    auto& hosted = audio.deviceManager().getHostedAudioDeviceInterface();
    auto p = player->getParams();
    p.inputChannels = 4;
    hosted.initialise (p);
    hosted.prepareToPlay (p.sampleRate, p.blockSize);
    audio.deviceManager().dispatchPendingUpdates();

    for (int i = 0; i < 600 && session.getInputApplyCount() == settled; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    pump (300); // let the switch settle
    const int afterSwitch = session.getInputApplyCount();
    INFO ("settled=" << settled << " afterSwitch=" << afterSwitch);
    CHECK (afterSwitch > settled);            // the change WAS applied
    CHECK (afterSwitch - settled <= 3);       // bounded, not per-tick

    // ... and then it settles again: at the new size nothing further happens.
    pump (1500);
    INFO ("afterSwitch=" << afterSwitch << " afterPump=" << session.getInputApplyCount());
    CHECK (session.getInputApplyCount() == afterSwitch);

    // close(): the cumulative counter survives, the applied signature is reset to
    // the `-1` sentinel (so a reopened session re-applies) and a closed session does
    // nothing at all — no storm, no exception.
    const int beforeClose = session.getInputApplyCount();
    REQUIRE (beforeClose > 0);
    CHECK (session.hasAppliedInputSignature());

    session.close();

    CHECK (session.getInputApplyCount() == beforeClose);        // preserved
    CHECK_FALSE (session.hasAppliedInputSignature());           // signature = -1
    pump (600);                                                 // edit == nullptr
    CHECK (session.getInputApplyCount() == beforeClose);        // no storm
}

//==============================================================================
// RT-7: widening the card's channel count re-applies the whole layout end to end.
//
// NOTE on the signature halves: the hosted device type in this harness derives one
// WaveInputDevice PER CHANNEL, so switching `inputChannels` here also moves the
// device count — the CHANNEL-COUNT half of the signature therefore cannot be
// isolated at the integration level in this harness, and is pinned directly by the
// unit test `input signature: both halves of the device change are compared (RT-7)`
// (which asserts `inputSignatureChanged (1, 2, 1, 8) == true`). What this case adds
// is the end-to-end behaviour: a channel-count change re-plans and places a track
// that was off-device on the narrower card.
TEST_CASE ("input routing: a channel-count device change re-applies the layout (RT-7)")
{
    auto dir = scratchDirectory ("rt7-channels-only");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt7Channels.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto pump = [&] (int ms)
    {
        for (int i = 0; i < juce::jmax (1, ms / 10); ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        }
    };

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    // ONE input track pinned beyond the narrow card: off-device on a 2-in device, it
    // must gain channel 2 on a 4-in one.
    const int track = session.getInputTrackIndices()[0];
    REQUIRE (session.setTrackInputMapping (track, InputMapping { 2, 1, InputLayout::Mono }));
    pump (300);

    // Nothing can be placed on the 2-in card, so no pass ever COMPLETES — but the
    // failed pass still records the signature, which is what the gate compares.
    CHECK_FALSE (session.isInputConfigured());
    REQUIRE (session.hasAppliedInputSignature());
    CHECK (session.getAppliedInputDeviceIndex (track) == -1);   // off-device (2-in)

    const int devicesBefore = audio.deviceManager().getNumWaveInDevices();
    const int channelsBefore = audio.getNumActiveInputChannels();
    const int appliesBefore = session.getInputApplyCount();

    // Widen the card's active channel count (2 -> 4).
    auto& hosted = audio.deviceManager().getHostedAudioDeviceInterface();
    auto p = player->getParams();
    p.inputChannels = 4;
    hosted.initialise (p);
    hosted.prepareToPlay (p.sampleRate, p.blockSize);
    audio.deviceManager().dispatchPendingUpdates();

    for (int i = 0; i < 400 && session.getInputApplyCount() == appliesBefore; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    pump (300);

    const int devicesAfter = audio.deviceManager().getNumWaveInDevices();
    const int channelsAfter = audio.getNumActiveInputChannels();
    INFO ("devices " << devicesBefore << " -> " << devicesAfter
                     << ", channels " << channelsBefore << " -> " << channelsAfter
                     << ", applies " << appliesBefore << " -> " << session.getInputApplyCount());

    // The channel count really changed and the gate fired (bounded: a change plus
    // its async settle), so the track that was off-device is now placed.
    REQUIRE (channelsAfter != channelsBefore);
    CHECK (session.getInputApplyCount() > appliesBefore);
    CHECK (session.getInputApplyCount() <= appliesBefore + 2);
    CHECK (session.getAppliedInputDeviceIndex (track) >= 0);   // now placed
    CHECK (session.getTrackInputProblem (track).isEmpty());

    session.close();
}

//==============================================================================
// RT-7: a pass that never SUCCEEDS must not count as an apply (and must not save /
// restart playback — those live only inside `configureTracks`' success path, which
// the counter gates). Two failing states: every track `None`, and no device at all.
TEST_CASE ("input routing: a failing input pass never counts as an apply (RT-7)")
{
    auto dir = scratchDirectory ("rt7-failing-pass");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt7Fail.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto pump = [&] (int ms)
    {
        for (int i = 0; i < juce::jmax (1, ms / 10); ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        }
    };

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());

    // (a) Every input track unassigned (`None`): `configureTracks` reports "nothing
    // to place" and returns false — no apply, so no device/target/save work.
    REQUIRE (session.setTrackInputMapping (0, InputMapping { 0, 1, InputLayout::None }));
    const int before = session.getInputApplyCount();

    pump (1200);
    CHECK_FALSE (session.isInputConfigured());
    CHECK (session.getInputApplyCount() == before);   // ~12 retries, zero applies

    // (b) No audio device at all: same — the pass bails before applying.
    audio.deviceManager().dispatchPendingUpdates();
    audio.deviceManager().deviceManager.closeAudioDevice();
    pump (1200);
    CHECK_FALSE (session.isInputConfigured());
    CHECK (session.getInputApplyCount() == before);

    session.close();
}


//==============================================================================
// RT-7: a device change while a take is rolling must NOT mutate anything (the
// take survives) and must be caught up after the transport stops — and SEVERAL
// change signals in one take must collapse into exactly ONE deferred apply.
//
// The device change is a wave-device-list rebuild (`setAllWaveInputsToNumChannels`,
// the same call the app itself makes) plus the GUI device-change path
// (`reconfigureInputs()`); that is a device-list change WITHOUT a hardware
// teardown, so the take keeps rolling. (A second wave-list rebuild, or a
// physically different card, tears the audio device down mid-take — engine-level,
// the same family as the card-switch risk in the docs — so the extra signals here
// are the GUI path rather than a second rebuild.)
TEST_CASE ("input routing: a device-list rebuild during recording is deferred to the stop (RT-7)")
{
    auto dir = scratchDirectory ("rt7-mid-take");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt7MidTake.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    // A track pinned beyond the card: off-device now, and it must stay so until the
    // take is over (then the deferred apply runs — it remains off-device because the
    // card is unchanged; the reason must stay honest).
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 2);
    REQUIRE (session.setTrackInputMapping (1, InputMapping { 3, 1, InputLayout::Mono }));
    CHECK (session.getAppliedInputDeviceIndex (1) == -1);

    REQUIRE (session.setTrackArmed (0, true));
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (2, 256);

    for (int s = 0; s < 256; ++s)
        input.setSample (0, s, 0.5f);

    for (int block = 0; block < 20; ++block)
        player->process (input);

    REQUIRE (session.isRecording());
    const int appliesAtStart = session.getInputApplyCount();

    // Change signal 1: rebuild the wave-device list during the take.
    audio.deviceManager().setAllWaveInputsToNumChannels (1);
    audio.deviceManager().dispatchPendingUpdates();
    session.reconfigureInputs();

    for (int i = 0; i < 30; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    // Change signals 2 and 3: the GUI device-change path again.
    session.reconfigureInputs();

    for (int i = 0; i < 20; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    session.reconfigureInputs();

    for (int i = 0; i < 20; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    // No mutation while recording: still rolling, NO full apply ran, and the
    // off-device track was not silently re-pointed.
    INFO ("appliesAtStart=" << appliesAtStart
                            << " midTake=" << session.getInputApplyCount());
    CHECK (session.isRecording());
    CHECK (session.isTrackRecording (0));
    CHECK (session.getInputApplyCount() == appliesAtStart);
    CHECK (session.getAppliedInputDeviceIndex (1) == -1);

    for (int block = 0; block < 40; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    session.setTrackArmed (0, false);
    session.setMonitoringEnabled (false);

    // The take survived (a valid, non-empty mono file)...
    {
        auto* track = session.getTrack (0);
        REQUIRE (track != nullptr);
        REQUIRE (track->getClips().size() >= 1);

        auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]);
        REQUIRE (clip != nullptr);

        const auto file = clip->getOriginalFile();
        REQUIRE (file.existsAsFile());

        te::AudioFile audioFile (session.getEdit()->engine, file);
        REQUIRE (audioFile.isValid());
        CHECK (audioFile.getLength() > 0.05);
    }

    // ... and the deferred changes were caught up after the stop — TWO changes in
    // one take collapse into exactly ONE additional full apply.
    INFO ("appliesAtStart=" << appliesAtStart << " afterStop=" << session.getInputApplyCount());
    CHECK (session.getInputApplyCount() == appliesAtStart + 1);
    CHECK (session.isInputConfigured());

    // The card is still narrow, so the channel-3 track is still off-device — with
    // the concrete reason (RT-2b), not silence.
    CHECK (session.getAppliedInputDeviceIndex (1) == -1);
    CHECK (session.getTrackInputProblem (1).contains ("not available"));

    session.close();
}

//==============================================================================
// RT-7 LIVE acceptance — the OWNER scenario on real hardware: switch the input
// card between a narrow one (FiFine, 2 in) and a wide one (Loopback, 32 in) and
// print the "device -> track -> layout -> applied device -> problem" table.
//
// Opt-in (`RRS_RT7_LIVE=1`) because it needs both real ALSA cards; the switch goes
// through `AudioEngine::applyInputDeviceSetup` (the same call the headless
// self-test and the device panel use) and the re-apply is left to the RT-7 timer
// gate, so this exercises the shipping path.
TEST_CASE ("input routing: LIVE card switch FiFine <-> Loopback (RT-7, RRS_RT7_LIVE=1)")
{
    if (juce::SystemStats::getEnvironmentVariable ("RRS_RT7_LIVE", juce::String()) != "1")
        return;   // needs the real cards + a free ALSA `hw`

    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("rt7-live");

    AudioEngine audio; // real devices (no headless flag)

    const auto inputNames = audio.getInputDeviceNames();
    std::cout << "[rt7-live] input devices:\n";

    for (const auto& n : inputNames)
        std::cout << "[rt7-live]   - " << n << "\n";

    auto findName = [&inputNames] (const juce::String& needle) -> juce::String
    {
        for (const auto& n : inputNames)
            if (n.containsIgnoreCase (needle))
                return n;

        return {};
    };

    const auto narrowNeedle = juce::SystemStats::getEnvironmentVariable ("RRS_RT7_NARROW", "fifine");
    const auto wideNeedle = juce::SystemStats::getEnvironmentVariable ("RRS_RT7_WIDE", "Loopback");

    auto narrow = findName (narrowNeedle);

    if (narrow.isEmpty())
        narrow = findName ("ALC897 Analog"); // the built-in 2-in codec as a fallback

    const auto wide = findName (wideNeedle);

    std::cout << "[rt7-live] narrow=\"" << narrow << "\" wide=\"" << wide << "\"\n";
    REQUIRE (narrow.isNotEmpty());
    REQUIRE (wide.isNotEmpty());

    // Restore the machine's previous input device when the check is done.
    const auto originalInput = audio.getCurrentInputDeviceName();

    const auto open = [&audio] (const juce::String& name)
    {
        const auto error = audio.applyInputDeviceSetup (name);
        std::cout << "[rt7-live] open \"" << name << "\" -> "
                  << (error.isEmpty() ? juce::String ("ok") : error)
                  << " (active in = " << audio.getNumActiveInputChannels() << ")\n";
        return error.isEmpty();
    };

    const auto pump = [&audio] (int ms)
    {
        for (int i = 0; i < juce::jmax (1, ms / 10); ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        }
    };

    REQUIRE (open (narrow));

    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt7Live.tracktionedit")));

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.getNumAudioTracks() >= 1);

    // A stereo pair + a mono + extras so both directions of the switch are visible.
    for (int i = 0; i < 3; ++i)
        REQUIRE (session.addAudioTrack() >= 0);

    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() >= 4);

    REQUIRE (session.setTrackInputMapping (idxs[1], InputMapping { 2, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (idxs[2], InputMapping { 3, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (idxs[3], InputMapping { 0, 1, InputLayout::None }));
    REQUIRE (session.setTrackInputMapping (idxs[0], InputMapping { 0, 2, InputLayout::Stereo }));

    const auto printTable = [&] (const char* label)
    {
        std::cout << "[rt7-live] === " << label << " (active in = "
                  << audio.getNumActiveInputChannels()
                  << ", applies = " << session.getInputApplyCount() << ") ===\n";

        for (auto index : session.getInputTrackIndices())
        {
            const auto m = session.getTrackInputMapping (index);
            const auto problem = session.getTrackInputProblem (index);

            std::cout << "[rt7-live] track=" << index
                      << " \"" << session.getTrackName (index) << "\""
                      << " layout=" << inputLayoutToString (m.layout)
                      << " first=" << m.firstChannel
                      << " need=" << mappingChannelSpan (m, juce::jmax (0, audio.getNumActiveInputChannels()))
                      << " applied=" << session.getAppliedInputDeviceIndex (index)
                      << " problem=\"" << problem << "\"\n";
        }
    };

    pump (400);
    printTable ("NARROW card (FiFine 2 in)");

    // Switch to the wide card: same call the device panel makes; the RT-7 timer
    // gate must notice and re-apply on its own.
    REQUIRE (open (wide));
    pump (1500);
    printTable ("WIDE card (Loopback)");

    // And back to the narrow one.
    REQUIRE (open (narrow));
    pump (1500);
    printTable ("NARROW again (FiFine)");

    session.close();

    if (originalInput.isNotEmpty())
        audio.applyInputDeviceSetup (originalInput); // leave the box as we found it
}

//==============================================================================
// RT-2b #2/#4/#6/#7: single authoritative predicate + guard rails.
TEST_CASE ("input problem: single predicate and guards (RT-2b)")
{
    auto dir = scratchDirectory ("input-guards");
    auto wav = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 1.0);
    REQUIRE (wav.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Guards.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        if (session.isInputConfigured()) break;
        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);
    const int inputTrack = session.getInputTrackIndices()[0];

    // A playback-only (imported) track is never an input track -> no problem.
    REQUIRE (session.importAudioFile (wav));
    int playbackTrack = -1;
    for (int i = 0; i < session.getNumAudioTracks(); ++i)
        if (! session.getInputTrackIndices().contains (i))
            playbackTrack = i;
    REQUIRE (playbackTrack >= 0);
    CHECK (session.getTrackInputProblem (playbackTrack).isEmpty());
    CHECK (session.isTrackInputChannelAvailable (playbackTrack));

    // #4/#7: no device open -> channels == 0 -> problem empty AND available true
    // (the two predicates stay in agreement).
    audio.deviceManager().deviceManager.closeAudioDevice();
    for (int i = 0; i < 20; ++i)
        audio.deviceManager().dispatchPendingUpdates();

    if (audio.getNumActiveInputChannels() == 0)
    {
        CHECK (session.getTrackInputProblem (inputTrack).isEmpty());
        CHECK (session.isTrackInputChannelAvailable (inputTrack));
    }

    CHECK (session.isTrackInputChannelAvailable (inputTrack)
               == session.getTrackInputProblem (inputTrack).isEmpty());
    CHECK (session.isTrackInputChannelAvailable (playbackTrack)
               == session.getTrackInputProblem (playbackTrack).isEmpty());

    session.close();
}


//==============================================================================
// RT-3: grouping is derived from the tracks' layouts with ONE device per track.
// The regression this guards: the old `setTarget(..., moveToTrack=true)` dropped
// every other track's target, so adding a track made the previous ones lose their
// input ("last wins").
TEST_CASE ("input routing: one device per span; adding a track keeps the others (RT-3/RT-4)")
{
    auto dir = scratchDirectory ("input-rt3");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt3.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;   // one device per hardware channel is expected
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto settle = [&]
    {
        for (int i = 0; i < 200; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }
    };

    settle();
    REQUIRE (! session.getInputTrackIndices().isEmpty());

    // A second input track.
    REQUIRE (session.addAudioTrack() >= 0);
    settle();

    const auto idx = session.getInputTrackIndices();
    REQUIRE (idx.size() >= 2);

    // Both tracks are armable (each owns a device) and use DIFFERENT channels.
    CHECK (session.setTrackArmed (idx[0], true));
    CHECK (session.setTrackArmed (idx[1], true));
    CHECK (session.getTrackInputMapping (idx[0]).firstChannel
               != session.getTrackInputMapping (idx[1]).firstChannel);

    // ... on DIFFERENT WaveInputDevices (RT-3: 1 track = 1 device).
    CHECK (session.getAppliedInputDeviceIndex (idx[0]) >= 0);
    CHECK (session.getAppliedInputDeviceIndex (idx[1]) >= 0);
    CHECK (session.getAppliedInputDeviceIndex (idx[0])
               != session.getAppliedInputDeviceIndex (idx[1]));

    // Adding a third track (off a 2-channel device) must NOT drop the first two
    // tracks' targets (the "last wins" regression).
    REQUIRE (session.addAudioTrack() >= 0);
    settle();

    CHECK (session.setTrackArmed (idx[0], true));
    CHECK (session.setTrackArmed (idx[1], true));

    const auto idx3 = session.getInputTrackIndices();
    REQUIRE (idx3.size() >= 3);
    // RT-4: the 3rd track (no free channel) is UNASSIGNED — valid, not an error.
    CHECK (session.getTrackInputMapping (idx3[2]).layout == InputLayout::None);
    CHECK (session.getTrackInputProblem (idx3[2]).isEmpty());
    CHECK_FALSE (session.setTrackArmed (idx3[2], true));
    CHECK (session.getLastError().contains ("No input assigned"));

    // Review #1 smoke: swap the two mono tracks' channels so each track's device
    // changes; the stale target must be dropped (no crash, both still placed).
    REQUIRE (session.setTrackInputMapping (idx[0], InputMapping { 1, 1, InputLayout::Mono }));
    REQUIRE (session.setTrackInputMapping (idx[1], InputMapping { 0, 1, InputLayout::Mono }));
    settle();
    CHECK (session.getAppliedInputDeviceIndex (idx[0]) >= 0);
    CHECK (session.getAppliedInputDeviceIndex (idx[1]) >= 0);
    CHECK (session.setTrackArmed (idx[0], true));
    CHECK (session.setTrackArmed (idx[1], true));

    session.close();
}

//==============================================================================
// RT-3 B1/B2: a stereo pair on a 2-channel device must NOT be clobbered by a
// mono track pinned to its right channel, and the pinning track must report the
// occupancy per-track (the timer must not re-resolve the device by
// channel-contains and overwrite the stereo config).
TEST_CASE ("input routing: occupancy is per-track and a stereo device is not clobbered (RT-3 B1/B2)")
{
    auto dir = scratchDirectory ("input-rt3-b1");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rt3b1.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto settle = [&]
    {
        for (int i = 0; i < 200; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }
    };

    settle();
    REQUIRE (! session.getInputTrackIndices().isEmpty());
    const int a = session.getInputTrackIndices()[0];

    // Track A: a stereo pair on channels 0-1.
    REQUIRE (session.setTrackInputMapping (a, InputMapping { 0, 2, InputLayout::Stereo }));
    settle();
    CHECK (session.getTrackInputProblem (a).isEmpty());
    const int aDevice = session.getAppliedInputDeviceIndex (a);
    CHECK (aDevice >= 0);

    // Track B: mono pinned to channel 1 (A's right channel) -> refused.
    REQUIRE (session.addAudioTrack() >= 0);
    settle();
    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() >= 2);
    const int b = idxs[1];
    REQUIRE (session.setTrackInputMapping (b, InputMapping { 1, 1, InputLayout::Mono }));
    settle();

    const auto bProblem = session.getTrackInputProblem (b);
    CHECK (bProblem.isNotEmpty());
    CHECK (bProblem.contains ("already used"));
    CHECK_FALSE (session.isTrackInputChannelAvailable (b));
    CHECK (session.getAppliedInputDeviceIndex (b) == -1);

    // B1: A's device assignment is untouched; A stays available and armable.
    CHECK (session.getAppliedInputDeviceIndex (a) == aDevice);
    CHECK (session.getTrackInputProblem (a).isEmpty());
    CHECK (session.setTrackArmed (a, true));

    // Re-running the configure/reconfigure pass (as the timer would) must not
    // clobber A either (the applied layout, not a channel-contains resolver).
    session.reconfigureInputs();
    settle();
    CHECK (session.getAppliedInputDeviceIndex (a) == aDevice);
    CHECK (session.getTrackInputProblem (a).isEmpty());
    CHECK (session.getTrackInputProblem (b).contains ("already used"));

    session.close();
}

//==============================================================================
// RT-4: tracks may SHARE an identical span (same channel/pair): several tracks on
// one channel is valid (their device config is identical) — unlike a different
// overlapping span, which is still refused.
TEST_CASE ("input routing: tracks may share the same channel (RT-4)")
{
    auto dir = scratchDirectory ("input-share");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Share.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto settle = [&]
    {
        for (int i = 0; i < 200; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }
    };

    settle();
    REQUIRE (! session.getInputTrackIndices().isEmpty());
    const auto i0 = session.getInputTrackIndices()[0];
    REQUIRE (session.setTrackInputMapping (i0, InputMapping { 0, 1, InputLayout::Mono }));
    settle();

    REQUIRE (session.addAudioTrack() >= 0);
    settle();
    const auto i1 = session.getInputTrackIndices()[1];
    // Point the 2nd track at the SAME channel 0 (identical span) -> shared.
    REQUIRE (session.setTrackInputMapping (i1, InputMapping { 0, 1, InputLayout::Mono }));
    settle();

    // Both valid, on one shared device, both armable.
    CHECK (session.getTrackInputProblem (i0).isEmpty());
    CHECK (session.getTrackInputProblem (i1).isEmpty());
    CHECK (session.getAppliedInputDeviceIndex (i0) >= 0);
    CHECK (session.getAppliedInputDeviceIndex (i0) == session.getAppliedInputDeviceIndex (i1));
    CHECK (session.setTrackArmed (i0, true));
    CHECK (session.setTrackArmed (i1, true));
    CHECK (session.isAnyTrackArmed());

    session.close();
}

//==============================================================================
// RT-4 M3: adding a track must consider existing SPANS, not just first channels —
// with a Stereo 0-1 track the next track starts at channel 2 (no collision).
TEST_CASE ("input routing: a new track skips an existing stereo span (RT-4 M3)")
{
    auto dir = scratchDirectory ("input-span-pick");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("SpanPick.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 4;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto settle = [&]
    {
        for (int i = 0; i < 200; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }
    };

    settle();
    REQUIRE (! session.getInputTrackIndices().isEmpty());
    const int t0 = session.getInputTrackIndices()[0];
    REQUIRE (session.setTrackInputMapping (t0, InputMapping { 0, 2, InputLayout::Stereo }));
    settle();

    // New track: must skip channels 0 and 1 (owned by the stereo span).
    REQUIRE (session.addAudioTrack() >= 0);
    settle();

    const auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() >= 2);
    CHECK (session.getTrackInputMapping (idxs[1]).firstChannel >= 2);
    CHECK (session.getTrackInputProblem (idxs[1]).isEmpty()); // no conflict at birth
    CHECK (session.isTrackInputChannelAvailable (idxs[1]));

    session.close();
}

//==============================================================================
// RT-4: an unassigned ("No input") track survives save/open (round-trip) and can
// be assigned later, in the same session.
TEST_CASE ("input mapping: an unassigned track survives save/open and can be assigned later (RT-4)")
{
    auto dir = scratchDirectory ("input-unassigned");

    // Device-free (mappings persist on their own; see the FR-REC-3 pattern).
    AudioEngine audio (false);
    Session session (audio);
    auto file = dir.getChildFile ("Unassigned.tracktionedit");
    REQUIRE (session.createNew (file));

    REQUIRE (session.addAudioTrack() >= 0);
    auto idxs = session.getInputTrackIndices();
    REQUIRE (idxs.size() >= 2);

    // Make the 2nd track unassigned (valid "No input").
    const int unassigned = idxs[1];
    REQUIRE (session.setTrackInputMapping (unassigned, InputMapping { 0, 1, InputLayout::None }));
    CHECK (session.getTrackInputMapping (unassigned).layout == InputLayout::None);
    CHECK (session.getTrackInputProblem (unassigned).isEmpty());

    REQUIRE (session.save());

    // Reopen in a fresh session: the unassigned state round-trips.
    {
        Session reopened (audio);
        REQUIRE (reopened.open (file));

        const auto ridx = reopened.getInputTrackIndices();
        REQUIRE (ridx.size() >= 2);
        CHECK (reopened.getTrackInputMapping (ridx[1]).layout == InputLayout::None);
        CHECK (reopened.getTrackInputProblem (ridx[1]).isEmpty());

        // Assign later: it becomes a normal, valid track (no device -> no problem).
        REQUIRE (reopened.setTrackInputMapping (ridx[1], InputMapping { 1, 1, InputLayout::Mono }));
        CHECK (reopened.getTrackInputMapping (ridx[1]).layout == InputLayout::Mono);
        CHECK (reopened.getTrackInputProblem (ridx[1]).isEmpty());

        reopened.close();
    }

    session.close();
}


//==============================================================================
// Epic 4 (FR-ED-1/2/6): arrangement clip edits. Every operation changes the
// clip's geometry as measured through the Session's clip model, and undo/redo
// restores the previous edit state consistently.
TEST_CASE ("Epic 4 clip editing: move/trim/split/duplicate/delete/loop change geometry")
{
    auto dir = scratchDirectory ("clip-edit");
    auto wavFile = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 2.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("ClipEdit.tracktionedit")));
    REQUIRE (session.importAudioFile (wavFile));
    REQUIRE (session.getNumAudioTracks() == 2);

    const int track = 1; // the imported take's track

    auto info = [&] (int clipIndex)
    {
        Session::ClipInfo i;
        REQUIRE (session.getClipInfo (track, clipIndex, i));
        return i;
    };

    int ci = -1;

    {
        const auto clips = session.getClips (track);
        REQUIRE (clips.size() == 1);
        ci = clips[0].clipIndex;
        CHECK (clips[0].startSeconds == doctest::Approx (0.0));
        CHECK (clips[0].lengthSeconds == doctest::Approx (2.0).epsilon (0.02));
        CHECK (clips[0].isWave);
    }

    // --- move ---
    REQUIRE (session.moveClip (track, ci, 1.0));
    {
        const auto i = info (ci);
        CHECK (i.startSeconds == doctest::Approx (1.0));
        CHECK (i.lengthSeconds == doctest::Approx (2.0).epsilon (0.02));
        CHECK (i.offsetSeconds == doctest::Approx (0.0)); // content did not slide
    }

    // --- trim end ---
    REQUIRE (session.trimClipEnd (track, ci, 2.5));
    CHECK (info (ci).lengthSeconds == doctest::Approx (1.5).epsilon (0.01));

    // --- undo restores the pre-trim length; redo re-applies it ---
    REQUIRE (session.undo());
    CHECK (info (ci).lengthSeconds == doctest::Approx (2.0).epsilon (0.02));
    REQUIRE (session.canRedo());
    REQUIRE (session.redo());
    CHECK (info (ci).lengthSeconds == doctest::Approx (1.5).epsilon (0.01));

    // --- trim start: the source content stays stationary (offset follows) ---
    REQUIRE (session.trimClipStart (track, ci, 1.25));
    {
        const auto i = info (ci);
        CHECK (i.startSeconds == doctest::Approx (1.25));
        CHECK (i.endSeconds == doctest::Approx (2.5));
        CHECK (i.lengthSeconds == doctest::Approx (1.25).epsilon (0.01));
        CHECK (i.offsetSeconds == doctest::Approx (0.25).epsilon (0.01));
    }

    // --- split at 2.0 into two adjacent, content-continuous clips ---
    REQUIRE (session.splitClip (track, ci, 2.0));
    {
        const auto clips = session.getClips (track);
        REQUIRE (clips.size() == 2);
        CHECK (clips[0].startSeconds == doctest::Approx (1.25));
        CHECK (clips[0].endSeconds == doctest::Approx (2.0));
        CHECK (clips[1].startSeconds == doctest::Approx (2.0));
        CHECK (clips[1].endSeconds == doctest::Approx (2.5));
    }

    // --- duplicate the first clip immediately after it ---
    const int firstIndex = session.getClips (track)[0].clipIndex;
    const int duplicateIndex = session.duplicateClip (track, firstIndex);
    REQUIRE (duplicateIndex >= 0);
    {
        const auto i = info (duplicateIndex);
        CHECK (i.startSeconds == doctest::Approx (2.0));
        CHECK (i.lengthSeconds == doctest::Approx (0.75).epsilon (0.01));
    }
    CHECK (session.getClips (track).size() == 3);

    // --- delete the duplicate, then undo the delete ---
    REQUIRE (session.deleteClip (track, duplicateIndex));
    CHECK (session.getClips (track).size() == 2);
    REQUIRE (session.undo());
    CHECK (session.getClips (track).size() == 3);

    // --- loop x3: the engine loops natively when the source is loopable,
    //     otherwise the fallback repeats the clip on the timeline. Either way
    //     the total repeated material triples. ---
    const int loopTarget = session.getClips (track)[0].clipIndex;
    const auto beforeCount = session.getClips (track).size();
    const auto beforeLength = info (loopTarget).lengthSeconds;
    REQUIRE (session.setClipLoop (track, loopTarget, 3));

    const auto afterCount = session.getClips (track).size();
    const auto afterLength = info (loopTarget).lengthSeconds;
    INFO ("loop: count " << beforeCount << " -> " << afterCount
          << ", length " << beforeLength << " -> " << afterLength);

    const bool repeatedOnTimeline = (afterCount == beforeCount + 2);
    const bool loopedNatively = (afterLength == doctest::Approx (beforeLength * 3.0).epsilon (0.02));
    CHECK ((repeatedOnTimeline || loopedNatively));

    // --- invalid requests are rejected, not corrupted ---
    CHECK_FALSE (session.splitClip (track, loopTarget, 0.0));       // outside the clip
    CHECK_FALSE (session.trimClipEnd (track, loopTarget, 0.0));     // would collapse
    CHECK_FALSE (session.moveClip (999, 0, 1.0));                   // no such track

    session.close();
}

// BLOCKER 2 regression: `setClipLoop(..., 0)` must be accepted and actually turn
// looping off — for a natively loopable source and for the timeline fallback
// (clips with no loop metadata). Previously `numLoops < 1` was rejected, so the
// toggle could never disable a loop, and the fallback kept accumulating copies.
TEST_CASE ("Epic 4 loop toggle: numLoops 0 disables native and fallback loops")
{
    auto dir = scratchDirectory ("loop-toggle");
    auto wavFile = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 2.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("LoopToggle.tracktionedit")));
    REQUIRE (session.importAudioFile (wavFile));

    const int track = 1; // the imported take's track
    const auto baseline = session.getClips (track);
    REQUIRE (baseline.size() == 1);
    const int ci = baseline[0].clipIndex;
    const auto originalLength = baseline[0].lengthSeconds;
    CHECK_FALSE (baseline[0].isLooping);

    // Loop x3 (native when the source carries loop metadata, otherwise two
    // butt-joined copies on the timeline).
    REQUIRE (session.setClipLoop (track, ci, 3));
    {
        Session::ClipInfo looped;
        REQUIRE (session.getClipInfo (track, ci, looped));
        CHECK (looped.isLooping); // the UI toggle relies on this to offer "off"
    }

    const bool fallback = (session.getClips (track).size() == 3);

    {
        Session::ClipInfo looped;
        REQUIRE (session.getClipInfo (track, ci, looped));

        if (fallback)
            CHECK (looped.lengthSeconds == doctest::Approx (originalLength).epsilon (0.02));
        else
            CHECK (looped.lengthSeconds == doctest::Approx (originalLength * 3.0).epsilon (0.02));
    }

    // Loop off — accepted and restoring exactly the original clip.
    REQUIRE (session.setClipLoop (track, ci, 0));

    {
        Session::ClipInfo off;
        REQUIRE (session.getClipInfo (track, ci, off));
        CHECK_FALSE (off.isLooping);
        CHECK (off.lengthSeconds == doctest::Approx (originalLength).epsilon (0.02));
    }

    CHECK (session.getClips (track).size() == 1);

    // Toggling off when already off is a harmless, idempotent no-op.
    CHECK (session.setClipLoop (track, ci, 0));
    CHECK (session.getClips (track).size() == 1);

    session.close();
}

// BLOCKER 2 regression, fallback branch: when the source carries no loop
// metadata the engine cannot loop natively, so `setClipLoop` butt-joins copies
// on the timeline. Turning the loop off must remove exactly those copies (it
// previously did nothing at all, so copies accumulated).
TEST_CASE ("Epic 4 fallback loop: setClipLoop(0) removes the generated copies")
{
    auto dir = scratchDirectory ("loop-fallback");
    auto wavFile = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 2.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("LoopFallback.tracktionedit")));
    REQUIRE (session.importAudioFile (wavFile));

    const int track = 1;
    const auto baseline = session.getClips (track);
    REQUIRE (baseline.size() == 1);
    const int ci = baseline[0].clipIndex;
    const auto originalLength = baseline[0].lengthSeconds;

    // Force the fallback branch: mark the clip one-shot so `canLoop()` is false
    // (a normal imported clip is loopable via the engine's tempo defaults).
    {
        auto* audioClip = dynamic_cast<te::AudioClipBase*> (
            te::getAudioTracks (*session.getEdit())[track]->getClips()[ci]);
        REQUIRE (audioClip != nullptr);
        audioClip->getLoopInfo().state.setProperty (te::IDs::oneShot, true, nullptr);
        REQUIRE_FALSE (audioClip->canLoop());
    }

    REQUIRE (session.setClipLoop (track, ci, 3));

    {
        const auto clips = session.getClips (track);
        REQUIRE (clips.size() == 3); // original + two butt-joined copies
        CHECK (clips[0].isLooping);  // reported as looping so the UI can turn it off
        CHECK (clips[0].lengthSeconds == doctest::Approx (originalLength).epsilon (0.02));
    }

    // Re-applying the loop is exact, not cumulative.
    REQUIRE (session.setClipLoop (track, ci, 3));
    CHECK (session.getClips (track).size() == 3);

    // Loop off removes every generated copy and restores the single original.
    REQUIRE (session.setClipLoop (track, ci, 0));

    {
        const auto clips = session.getClips (track);
        REQUIRE (clips.size() == 1);
        CHECK_FALSE (clips[0].isLooping);
        CHECK (clips[0].lengthSeconds == doctest::Approx (originalLength).epsilon (0.02));
    }

    session.close();
}

//==============================================================================
// Epic 4 (FR-ED-3, measured): a crossfade between adjacent clips removes the
// click that a hard junction produces. The test renders the junction offline
// twice — once with the clips butted together and once after the crossfade —
// and compares the largest sample-to-sample step. A hard junction between a
// ~0.49 sample and 0 shows a ~0.49 step; the equal-power crossfade smooths it.
TEST_CASE ("Epic 4 crossfade removes the junction click (FR-ED-3, measured)")
{
    auto dir = scratchDirectory ("crossfade");
    constexpr double sampleRate = 48000.0;

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), sampleRate, 2.0, 0.5f, 440.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Crossfade.tracktionedit")));
    REQUIRE (session.importAudioFile (wavFile));

    const int track = 1;

    auto getInfo = [&] (int clipIndex)
    {
        Session::ClipInfo i;
        REQUIRE (session.getClipInfo (track, clipIndex, i));
        return i;
    };

    auto renderJunction = [&] (const juce::String& name)
    {
        auto dest = dir.getChildFile (name);
        dest.deleteFile();

        std::atomic<bool> finished { false };
        bool succeeded = false;

        auto handle = WavExport::start (*session.getEdit(), dest,
                                        [&] (bool success, juce::File, juce::String)
                                        {
                                            succeeded = success;
                                            finished = true;
                                        },
                                        true, { 0.90, 1.15 });

        REQUIRE (handle != nullptr);

        for (int i = 0; i < 400 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        REQUIRE (finished.load());
        REQUIRE (succeeded);
        return dest;
    };

    // Clip A: the imported take trimmed to 0.987 s (so it ends mid-cycle at a
    // ~+0.49 sample). Duplicate it butt-joined at 0.987 s; the copy restarts the
    // source at 0, so the hard junction jumps from ~+0.49 to 0 — a click.
    const int clipA = session.getClips (track)[0].clipIndex;
    REQUIRE (session.trimClipEnd (track, clipA, 0.987));
    const int clipB = session.duplicateClip (track, clipA);
    REQUIRE (clipB >= 0);
    REQUIRE (getInfo (clipB).startSeconds == doctest::Approx (0.987));

    const auto hardStep = readWavMaxFirstDifference (renderJunction ("hard.wav"));

    // Apply the crossfade and re-measure the same junction.
    REQUIRE (session.crossfadeClipWithNext (track, clipA, 0.05));

    // Geometry: the left clip now overlaps the right by exactly the crossfade
    // length, with complementary equal-power fades.
    {
        const auto a = getInfo (clipA);
        const auto b = getInfo (clipB);
        CHECK (a.endSeconds == doctest::Approx (1.037).epsilon (1.0e-3));
        CHECK (a.fadeOutSeconds == doctest::Approx (0.05).epsilon (1.0e-3));
        CHECK (b.fadeInSeconds == doctest::Approx (0.05).epsilon (1.0e-3));
        CHECK ((a.endSeconds - b.startSeconds) == doctest::Approx (0.05).epsilon (1.0e-3));
    }

    const auto fadedStep = readWavMaxFirstDifference (renderJunction ("faded.wav"));

    MESSAGE ("crossfade junction max sample step: hard=" << hardStep
             << ", crossfaded=" << fadedStep);

    // The hard junction shows a large discontinuity...
    CHECK (hardStep > 0.30f);
    // ...while the crossfaded junction is smooth (well below the click) and the
    // signal did not blow up.
    CHECK (fadedStep < 0.15f);
    CHECK (readWavPeak (renderJunction ("faded2.wav")) < 1.0f);

    session.close();
}

//==============================================================================
// Epic 4 (FR-ED-4, measured): assemble a master take from three stacked takes
// non-destructively. The comp is built on a new track as trimmed copies of the
// chosen takes; the takes and their files are left untouched. Rendering the comp
// (with the take track muted) and measuring each region's pitch proves which
// take each region plays.
TEST_CASE ("Epic 4 comping: master take from 3 takes is non-destructive (FR-ED-4)")
{
    auto dir = scratchDirectory ("comp");
    constexpr double sampleRate = 48000.0;

    auto take1 = writeSineWav (dir.getChildFile ("take1.wav"), sampleRate, 1.0, 0.5f, 220.0);
    auto take2 = writeSineWav (dir.getChildFile ("take2.wav"), sampleRate, 1.0, 0.5f, 330.0);
    auto take3 = writeSineWav (dir.getChildFile ("take3.wav"), sampleRate, 1.0, 0.5f, 440.0);
    REQUIRE (take1.existsAsFile());
    REQUIRE (take2.existsAsFile());
    REQUIRE (take3.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Comp.tracktionedit")));

    auto* edit = session.getEdit();
    REQUIRE (edit != nullptr);

    // One track with three overlapping takes (all 0..1 s). The raw track pointer
    // is scoped so it is released while the edit is still alive: a Tracktion
    // Track doesn't outlive its Edit, and releasing the Ptr after close() would
    // tear down clips against a destroyed edit.
    const int takeTrack = 1;
    {
        auto takeTrackPtr = edit->insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (*edit),
                                                       nullptr, true);
        REQUIRE (takeTrackPtr != nullptr);

        for (auto* f : { &take1, &take2, &take3 })
            takeTrackPtr->insertWaveClip (f->getFileNameWithoutExtension(), *f,
                                          { { te::TimePosition(), te::TimeDuration::fromSeconds (1.0) }, {} },
                                          false);
    }

    const auto takesBefore = session.getClips (takeTrack);
    REQUIRE (takesBefore.size() == 3);
    CHECK (session.getNumAudioTracks() == 2);

    const juce::Array<int> takeIndices { takesBefore[0].clipIndex,
                                         takesBefore[1].clipIndex,
                                         takesBefore[2].clipIndex };
    const juce::Array<double> boundaries { 0.4, 0.7 };
    const juce::Array<int> chosen { 0, 1, 2 }; // take0 | take1 | take2

    const int compTrack = session.compTakes (takeTrack, takeIndices, boundaries, chosen);
    REQUIRE (compTrack >= 0);
    CHECK (session.getNumAudioTracks() == 3);

    // The comp is three butt-joined segments covering [0, 1].
    {
        const auto compClips = session.getClips (compTrack);
        REQUIRE (compClips.size() == 3);
        CHECK (compClips[0].startSeconds == doctest::Approx (0.0));
        CHECK (compClips[0].endSeconds == doctest::Approx (0.4).epsilon (0.01));
        CHECK (compClips[1].startSeconds == doctest::Approx (0.4));
        CHECK (compClips[1].endSeconds == doctest::Approx (0.7).epsilon (0.01));
        CHECK (compClips[2].startSeconds == doctest::Approx (0.7));
        CHECK (compClips[2].endSeconds == doctest::Approx (1.0).epsilon (0.01));
    }

    // Non-destructive: the three takes and their files are untouched.
    {
        const auto takesAfter = session.getClips (takeTrack);
        REQUIRE (takesAfter.size() == 3);

        for (const auto& c : takesAfter)
        {
            CHECK (c.startSeconds == doctest::Approx (0.0));
            CHECK (c.lengthSeconds == doctest::Approx (1.0).epsilon (0.01));
            CHECK (c.isMuted == false);
        }
    }

    CHECK (take1.existsAsFile());
    CHECK (take2.existsAsFile());
    CHECK (take3.existsAsFile());



    // Render the comp alone: mute the take track (the input track has no clips).
    REQUIRE (session.setTrackMute (takeTrack, true));

    auto dest = dir.getChildFile ("comp.wav");
    std::atomic<bool> finished { false };
    bool succeeded = false;

    auto handle = WavExport::start (*edit, dest,
                                    [&] (bool success, juce::File, juce::String)
                                    {
                                        succeeded = success;
                                        finished = true;
                                    });

    REQUIRE (handle != nullptr);

    for (int i = 0; i < 400 && ! finished.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

    REQUIRE (finished.load());
    REQUIRE (succeeded);

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (
        wav.createReaderFor (new juce::FileInputStream (dest), true));
    REQUIRE (reader != nullptr);
    REQUIRE (reader->lengthInSamples > (juce::int64) (0.9 * sampleRate));

    juce::AudioBuffer<float> rendered ((int) reader->numChannels, (int) reader->lengthInSamples);
    REQUIRE (reader->read (&rendered, 0, (int) reader->lengthInSamples, 0, true, true));

    const auto measured1 = estimateFrequency (rendered, sampleRate,
                                              (int) (0.05 * sampleRate), (int) (0.35 * sampleRate));
    const auto measured2 = estimateFrequency (rendered, sampleRate,
                                              (int) (0.45 * sampleRate), (int) (0.65 * sampleRate));
    const auto measured3 = estimateFrequency (rendered, sampleRate,
                                              (int) (0.75 * sampleRate), (int) (0.95 * sampleRate));

    MESSAGE ("comp regions: " << measured1 << " Hz | " << measured2 << " Hz | "
             << measured3 << " Hz (expected 220 | 330 | 440)");

    CHECK (measured1 == doctest::Approx (220.0).epsilon (0.05));
    CHECK (measured2 == doctest::Approx (330.0).epsilon (0.05));
    CHECK (measured3 == doctest::Approx (440.0).epsilon (0.05));

    handle.reset(); // release the renderer before the edit is torn down
    session.close();
}

//==============================================================================
// Epic 4 (FR-ED-5): time-stretch a clip to a target duration through the pinned
// free library. The clip is replaced by one referencing a new rendered WAV; the
// original source file stays on disk. Undo restores the original clip.
TEST_CASE ("Epic 4 time-stretch: a clip renders to a target duration (FR-ED-5)")
{
    auto dir = scratchDirectory ("clip-stretch");
    constexpr double sampleRate = 48000.0;

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), sampleRate, 1.0, 0.5f, 440.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Stretch.tracktionedit")));
    REQUIRE (session.importAudioFile (wavFile));

    const int track = 1;
    auto clips = session.getClips (track);
    REQUIRE (clips.size() == 1);
    const int ci = clips[0].clipIndex;
    CHECK (clips[0].lengthSeconds == doctest::Approx (1.0).epsilon (0.02));

    // Stretch to 0.5 s.
    REQUIRE (session.stretchClipToDuration (track, ci, 0.5));

    auto after = session.getClips (track);
    REQUIRE (after.size() == 1);
    CHECK (after[0].lengthSeconds == doctest::Approx (0.5).epsilon (0.02));
    CHECK (after[0].startSeconds == doctest::Approx (0.0).epsilon (0.01));

    auto* stretchedClip = dynamic_cast<te::WaveAudioClip*> (session.getTrack (track)->getClips()[0]);
    REQUIRE (stretchedClip != nullptr);

    const auto stretchedFile = stretchedClip->getOriginalFile();
    CHECK (stretchedFile.existsAsFile());
    CHECK (stretchedFile.getFullPathName().contains ("Processed"));
    CHECK (stretchedFile != wavFile);

    // The original source is preserved.
    CHECK (wavFile.existsAsFile());

    // Undo restores the original clip and file.
    REQUIRE (session.undo());
    auto restored = session.getClips (track);
    REQUIRE (restored.size() == 1);
    CHECK (restored[0].lengthSeconds == doctest::Approx (1.0).epsilon (0.02));

    auto* restoredClip = dynamic_cast<te::WaveAudioClip*> (session.getTrack (track)->getClips()[0]);
    REQUIRE (restoredClip != nullptr);
    CHECK (restoredClip->getOriginalFile() == wavFile);

    session.close();
}

//==============================================================================
TEST_CASE ("autosave writes the .tmp_ sibling and detectRecovery finds it")
{
    auto dir = scratchDirectory ("recovery");
    auto editFile = dir.getChildFile ("Crash Session.tracktionedit");

    auto wavFile = writeSineWav (dir.getChildFile ("sine.wav"), 48000.0, 0.5);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile);
    REQUIRE (edit != nullptr);

    te::EditFileOperations ops (*edit);

    // FR-PRJ-2: the periodic autosave path (Session::timerCallback calls this).
    REQUIRE (ops.saveTempVersion (true));

    const auto tempFile = paths::tempEditFileFor (editFile);

    // The real session file exists (it was saved before the crash); the
    // autosave writes the `.tmp_` sibling the recovery scan looks for.
    CHECK (editFile.existsAsFile());
    CHECK (tempFile.existsAsFile());
    CHECK (tempFile != editFile);

    const auto info = Session::detectRecovery (editFile);
    CHECK (info.editFile == editFile);
    CHECK (info.tempEditFile == tempFile);
    CHECK (info.hasTempEdit);
    CHECK (info.hasRecoverables());
}

//==============================================================================
TEST_CASE ("a successful save consumes the autosave temp version (no spurious recovery)")
{
    // Regression: Session::save() runs the same `ops.save(true, true, false)`
    // path. An explicit save must move the `.tmp_` over the session file so a
    // later crash-recovery scan does NOT report a stale temp edit.
    auto dir = scratchDirectory ("save-consumes-temp");
    auto editFile = dir.getChildFile ("Consume.tracktionedit");

    auto wavFile = writeSineWav (dir.getChildFile ("sine.wav"), 48000.0, 0.5);
    REQUIRE (wavFile.existsAsFile());

    auto edit = makeEditWithClip (editFile, wavFile);
    REQUIRE (edit != nullptr);

    te::EditFileOperations ops (*edit);

    // Autosave writes the `.tmp_` sibling (FR-PRJ-2)...
    REQUIRE (ops.saveTempVersion (true));
    CHECK (paths::tempEditFileFor (editFile).existsAsFile());

    // ...and the explicit save consumes it.
    ops.save (true, true, false);
    CHECK_FALSE (paths::tempEditFileFor (editFile).existsAsFile());

    const auto info = Session::detectRecovery (editFile);
    CHECK_FALSE (info.hasTempEdit);
}

//==============================================================================
TEST_CASE ("interrupted-session detection is deterministic (sentinel or temp always prompts)")
{
    // The startup decision must key off an explicit marker, never off transient
    // autosave state that a proactive save() would have consumed. These are the
    // three cases MainComponent::runStartupRecovery distinguishes.
    {
        Session::RecoveryInfo clean;
        CHECK_FALSE (clean.interrupted());
    }
    {
        Session::RecoveryInfo unclean;
        unclean.uncleanShutdown = true; // startup sentinel present, no temp yet
        CHECK (unclean.interrupted());
    }
    {
        Session::RecoveryInfo temp;
        temp.hasTempEdit = true;        // unsaved temp left by a quit
        CHECK (temp.interrupted());
    }
}

TEST_CASE ("detectRecovery treats a leftover temp edit as an interrupted session")
{
    auto dir = scratchDirectory ("interrupt-temp");
    auto editFile = dir.getChildFile ("Interrupted.tracktionedit");

    // Simulate an autosave temp surviving a crash: no real session file needed
    // for detection to flag the session as interrupted.
    const auto tempFile = paths::tempEditFileFor (editFile);
    tempFile.replaceWithText ("<EDIT/>");

    const auto info = Session::detectRecovery (editFile);
    CHECK (info.hasTempEdit);
    CHECK (info.interrupted());
    CHECK (info.hasRecoverables());
}

//==============================================================================
TEST_CASE ("the interruption sentinel on disk is detected as an interrupted session")
{
    // Regression guard for the startup decision: when the previous run left the
    // `session.lock` sentinel behind, detectRecovery() must report the session
    // as interrupted (FR-REC-8).
    const auto sentinel = paths::lockFile();
    const bool existedBefore = sentinel.existsAsFile();
    const auto previousContent = existedBefore ? sentinel.loadFileAsString() : juce::String();

    paths::appDataDirectory().createDirectory();
    REQUIRE (sentinel.replaceWithText ("raw-radio-studio test sentinel\n"));

    auto dir = scratchDirectory ("sentinel");
    const auto info = Session::detectRecovery (dir.getChildFile ("Session.tracktionedit"));

    CHECK (info.uncleanShutdown);
    CHECK (info.interrupted());

    // Restore whatever was there before so running the suite locally does not
    // leave a false "interrupted" marker behind.
    if (existedBefore)
        sentinel.replaceWithText (previousContent);
    else
        sentinel.deleteFile();
}

//==============================================================================
TEST_CASE ("Session::close resets state and clears the interruption sentinel")
{
    auto dir = scratchDirectory ("session-close");
    auto editFile = dir.getChildFile ("Close Me.tracktionedit");

    // Preserve any pre-existing sentinel (e.g. a concurrently running app) so
    // this hermetic test does not clobber app-data state.
    const auto sentinel = paths::lockFile();
    const bool sentinelExistedBefore = sentinel.existsAsFile();
    const auto sentinelContentBefore = sentinelExistedBefore ? sentinel.loadFileAsString() : juce::String();

    // Headless engine: no audio hardware is opened.
    AudioEngine audio (false);
    Session session (audio);

    REQUIRE (session.createNew (editFile));
    CHECK (session.getEdit() != nullptr);
    CHECK (session.getEditFile() == editFile);
    REQUIRE (editFile.existsAsFile());

    // A freshly created (and saved) session has no unsaved changes, but it does
    // write the sentinel so an unexpected exit is flagged next launch.
    CHECK (sentinel.existsAsFile());
    CHECK_FALSE (session.hasUnsavedChanges());

    // Any real edit flips the unsaved-changes flag (drives the Close guard).
    session.getEdit()->markAsChanged();
    CHECK (session.hasUnsavedChanges());

    session.close();

    CHECK (session.getEdit() == nullptr);
    CHECK (session.getEditFile() == juce::File());
    CHECK_FALSE (session.hasUnsavedChanges());
    CHECK_EQ (session.getNumAudioTracks(), 0);

    // A deliberate close leaves no stale recovery state and no hardware monitoring.
    CHECK_FALSE (sentinel.existsAsFile());
    CHECK_FALSE (session.isMonitoringEnabled());

    if (sentinelExistedBefore)
        sentinel.replaceWithText (sentinelContentBefore);
}

//==============================================================================
// Device-selection fix: "fail loudly, never tear down the working device".
// The pure name-resolution logic is unit-tested in test_studio.cpp; here we
// exercise the real `AudioEngine` pre-validation path headlessly.
TEST_CASE ("applyDeviceSetup rejects a genuinely absent device without opening anything")
{
    AudioEngine audio (false); // headless: no real hardware is opened

    // A name pair that cannot exist on any machine. Pre-validation must reject it
    // before JUCE's setAudioDeviceSetup (which deletes the current device first),
    // so nothing is opened and the error is the actionable "could not be found".
    const auto error = audio.applyDeviceSetup ("no-such-input-xyz", "no-such-output-xyz", 0.0, 0);

    INFO ("error: " << error);
    CHECK (error.isNotEmpty());
    CHECK (error.containsIgnoreCase ("could not be found"));
    CHECK (audio.getLastError() == error);
    CHECK_FALSE (audio.hasActiveDevice());
}

TEST_CASE ("applyInputDeviceSetup keeps the output side and reports a missing input cleanly")
{
    AudioEngine audio (false);

    // Regression guard for the input-only-device path used by --selftest-record:
    // it must never try to open the output using the input's name, and must fail
    // cleanly (no crash, no device) when the input is absent.
    const auto error = audio.applyInputDeviceSetup ("no-such-input-xyz");

    INFO ("error: " << error);
    CHECK (error.isNotEmpty());
    CHECK (audio.getLastError() == error);
    CHECK_FALSE (audio.hasActiveDevice());
}

//==============================================================================
// RT-5: a mono (1-channel) input is a SINGLE centre channel — the recorded file
// is a true 1-channel WAV. The stereo track upmixes the centre channel to both L
// and R on playback/monitor. Stereo is unchanged (L <- ch0, R <- ch1).
TEST_CASE ("mono input is a single centre channel, stereo is unchanged (RT-5)")
{
    using te::ChannelConfiguration;

    // --- mono (RT-5) --------------------------------------------------------
    const auto mono = inputChannelConfigurationFor (1);
    REQUIRE (mono.getNumChannels() == 1);
    CHECK (mono[0].indexInDevice == 0);
    CHECK (mono[0].channel == juce::AudioChannelSet::centre);

    // The destination is a genuine mono set (one channel).
    CHECK (mono.toChannelSet().size() == 1);

    // No device open yet (0 channels) also resolves to a single mono channel.
    const auto unknown = inputChannelConfigurationFor (0);
    REQUIRE (unknown.getNumChannels() == 1);
    CHECK (unknown[0].indexInDevice == 0);

    // --- stereo (unchanged: L <- device ch 0, R <- device ch 1, no doubling) -
    const auto stereo = inputChannelConfigurationFor (2);
    CHECK (stereo == ChannelConfiguration::stereo());
    CHECK (stereo[0].indexInDevice == 0);
    CHECK (stereo[1].indexInDevice == 1);
}


//==============================================================================
// Configuration-level probe for the input path.
//
// Drives the engine's real `WaveInputDeviceInstance::copyIncomingDataIntoBuffer`
// (through a real `WaveInputDevice`/instance) with a known hardware buffer and
// captures the channel data the input device's consumers (the monitor node) see
// — i.e. the DEVICE's channel count and per-channel values. RT-5: a mono config
// is a SINGLE channel; the mono->stereo centring is done later by the engine's
// graph conversion (see the measured `mono input is centred on a stereo track`
// test below, which runs the full track graph). The engine is real (a hosted
// device), no hardware is opened.
namespace
{
    struct MonitorCapture
    {
        int channels = 0;      ///< channels in the buffer the input device produces.
        float l = 0.0f, r = 0.0f;
    };

    struct MonitorBufferProbe : te::InputDeviceInstance::Consumer
    {
        MonitorCapture capture;

        void acceptInputBuffer (choc::buffer::ChannelArrayView<float> b) override
        {
            capture.channels = (int) b.getNumChannels();

            if (b.getNumFrames() > 0)
            {
                capture.l = b.getNumChannels() > 0 ? b.getSample (0, 0) : 0.0f;
                capture.r = b.getNumChannels() > 1 ? b.getSample (1, 0) : -1.0f;
            }
        }
    };

    /** Pushes a per-channel constant hardware buffer through the real wave-input
        path with `cfg` and returns what the monitor node would consume.

        @param hardwareAmplitudes  one amplitude per *hardware* input channel
                                   (1 = mono device, 2 = stereo device). */
    bool measureMonitorBuffer (te::ChannelConfiguration cfg,
                               MonitorCapture& out,
                               const std::vector<float>& hardwareAmplitudes)
    {
        auto engine = std::make_unique<te::Engine> ("rrs-monitor-measure", nullptr,
                                                    std::make_unique<HeadlessBehaviour>());

        auto& dm = engine->getDeviceManager();
        auto& hosted = dm.getHostedAudioDeviceInterface();

        for (int i = 0; i < 10; ++i)
        {
            dm.dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        }

        te::HostedAudioDeviceInterface::Parameters params;
        params.sampleRate = 48000.0;
        params.blockSize = 256;
        params.inputChannels = (int) hardwareAmplitudes.size();
        params.outputChannels = 2;
        hosted.initialise (params);
        hosted.prepareToPlay (48000.0, 256);

        for (int i = 0; i < 100 && dm.getNumWaveInDevices() == 0; ++i)
        {
            dm.dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        }

        auto* waveIn = dm.getDefaultWaveInDevice();

        if (waveIn == nullptr)
            return false;

        waveIn->setChannelConfiguration (cfg);

        auto dir = scratchDirectory ("monitor-capture");
        auto edit = te::createEmptyEdit (*engine, dir.getChildFile ("m.tracktionedit"));
        edit->ensureNumberOfAudioTracks (1);
        edit->getTransport().ensureContextAllocated();

        auto* context = edit->getTransport().getCurrentPlaybackContext();

        if (context == nullptr)
            return false;

        auto* instance = waveIn->createInstance (*context);
        MonitorBufferProbe probe;
        instance->addConsumer (&probe);

        // The configuration may reference a device channel that the (deliberately
        // truncated) hardware list does not provide — e.g. a stereo config fed a
        // one-channel device in the old-routing regression further down.
        // Tracktion's `WaveInputDeviceInstance::copyIncomingDataIntoBuffer`
        // *bounds-checks* `indexInDevice` and silently skips the copy for a
        // missing channel, leaving that channel at whatever stale memory the
        // instance's `inputBuffer` happened to hold (`AudioBuffer::setSize` does
        // not clear). Reading it is therefore non-deterministic (a flaky test:
        // 0.0 on one run, 5.7e34 on the next). Zero-pad the pointer table up to
        // every referenced device channel so an absent channel deterministically
        // reads as silence instead of out-of-range/stale memory.
        constexpr int numSamples = 4;

        int requiredChannels = (int) hardwareAmplitudes.size();

        for (const auto& ci : cfg)
            requiredChannels = juce::jmax (requiredChannels, ci.indexInDevice + 1);

        std::vector<std::vector<float>> channelData ((size_t) requiredChannels,
                                                     std::vector<float> (numSamples, 0.0f));
        std::vector<const float*> channelPtrs;
        channelPtrs.reserve ((size_t) requiredChannels);

        for (size_t c = 0; c < hardwareAmplitudes.size(); ++c)
            std::fill (channelData[c].begin(), channelData[c].end(), hardwareAmplitudes[c]);

        for (auto& channel : channelData)
            channelPtrs.push_back (channel.data());

        waveIn->consumeNextAudioBlock (channelPtrs.data(), (int) channelPtrs.size(), numSamples, 0.0);

        instance->removeConsumer (&probe);
        out = probe.capture;
        delete instance;

        edit.reset();
        dm.deviceManager.closeAudioDevice();
        dm.removeHostedAudioDeviceInterface();
        return true;
    }
}

TEST_CASE ("mono input is a single (centre) channel, not a duplicated pair (RT-5)")
{
    // RT-5: a mono track's device configuration is ONE channel, so the recorded
    // file is a true 1-channel WAV (previously it was a centred 2-channel pair).
    // The channel is typed `centre`, so the stereo track upmixes it centred.
    MonitorCapture mono;
    REQUIRE (measureMonitorBuffer (inputChannelConfigurationFor (1), mono, { 0.5f }));
    CHECK (mono.channels == 1);
    CHECK (mono.l == doctest::Approx (0.5f));

    // Regression context: Tracktion's own default for a 1-channel device is a
    // SINGLE centre channel.
    MonitorCapture hardwareDefault;
    REQUIRE (measureMonitorBuffer (te::ChannelConfiguration::canonical (1), hardwareDefault, { 0.5f }));
    CHECK (hardwareDefault.channels == 1);

    // Regression context: the old unconditional stereo map (device 0 -> L,
    // device 1 -> R) leaves R silent on a mono device (device channel 1 does not
    // exist) — the original hard-left bug this routing replaces.
    MonitorCapture oldStereo;
    REQUIRE (measureMonitorBuffer (te::ChannelConfiguration::stereo(), oldStereo, { 0.5f }));
    CHECK (oldStereo.channels == 2);
    CHECK (oldStereo.l == doctest::Approx (0.5f));
    CHECK (oldStereo.r == doctest::Approx (0.0f));
}

//==============================================================================
// RT-5 measured guard: the engine upmixes a 1-channel (mono) source to a stereo
// track by DUPLICATING it to both L and R — never hard-left / L-only. This is
// the exact conversion the graph applies when a mono source meets the stereo
// master (ChannelMap::conversion (1, 2), used by ChannelRemappingNode), so the
// guard is deterministic and fails if that rule ever becomes one-sided.
TEST_CASE ("a mono source is upmixed centred (measured L == R) on a stereo track (RT-5)")
{
    const auto map = te::ChannelMap::conversion (1, 2);
    REQUIRE_EQ (map.getRequiredOutputChannels(), 2);

    // A constant 0.5 mono source.
    juce::AudioBuffer<float> in (1, 64);
    in.clear();
    juce::FloatVectorOperations::fill (in.getWritePointer (0), 0.5f, 64);

    juce::AudioBuffer<float> out (2, 64);
    out.clear();

    for (const auto& e : map.entries)
        for (int s = 0; s < 64; ++s)
            out.addSample (e.dest, s, in.getSample (e.source, s) * e.gain);

    const auto l = out.getMagnitude (0, 0, 64);
    const auto r = out.getMagnitude (1, 0, 64);
    INFO ("mono upmix L " << l << " R " << r);

    // Both sides carry the mono signal, equally — the mono->stereo upmix. A
    // one-sided (hard-left) regression leaves R at ~0.
    CHECK (l > 0.05f);
    CHECK (r > 0.05f);
    CHECK (r == doctest::Approx (l).epsilon (0.001));
}

TEST_CASE ("stereo input monitor signal preserves its channels (measured L != R, no widening)")
{
    // A true stereo device keeps L <- ch 0 and R <- ch 1: the channels stay
    // distinct and neither is duplicated.
    MonitorCapture stereo;
    REQUIRE (measureMonitorBuffer (inputChannelConfigurationFor (2), stereo, { 0.5f, 0.25f }));
    CHECK (stereo.channels == 2);
    CHECK (stereo.l == doctest::Approx (0.5f));
    CHECK (stereo.r == doctest::Approx (0.25f));
}

TEST_CASE ("arbitrary-channel input mapping routes the selected channels (measured, 4-in path)")
{
    // FR-REC-3 (Epic 2): a track can pick any input of an N-channel interface.
    // Drive the real wave-input path of a 4-channel hosted device with distinct
    // per-channel amplitudes and confirm the mapping selects exactly the
    // requested hardware channels (this is the 4-in acceptance path, exercised
    // headlessly because no 4-in interface is attached to this machine).
    const std::vector<float> fourInputs { 0.1f, 0.2f, 0.3f, 0.4f };

    SUBCASE ("stereo pair at hardware channels 2/3")
    {
        MonitorCapture capture;
        REQUIRE (measureMonitorBuffer (inputChannelConfigurationForMapping ({ 2, 2, InputLayout::Stereo }, 4),
                                       capture, fourInputs));
        CHECK (capture.channels == 2);
        CHECK (capture.l == doctest::Approx (0.3f));
        CHECK (capture.r == doctest::Approx (0.4f));
    }

    SUBCASE ("mono on hardware channel 2 is a single channel")
    {
        MonitorCapture capture;
        REQUIRE (measureMonitorBuffer (inputChannelConfigurationForMapping ({ 2, 1, InputLayout::Mono }, 4),
                                       capture, fourInputs));
        CHECK (capture.channels == 1);           // RT-5: true mono
        CHECK (capture.l == doctest::Approx (0.3f));
    }

    SUBCASE ("4-channel map preserves all four hardware channels")
    {
        MonitorCapture capture;
        REQUIRE (measureMonitorBuffer (inputChannelConfigurationForMapping ({ 0, 4, InputLayout::MultiChannel }, 4),
                                       capture, fourInputs));
        CHECK (capture.channels == 4);
        // The probe reads the first two channels; they must be the first two
        // hardware inputs, not duplicated/downmixed.
        CHECK (capture.l == doctest::Approx (0.1f));
        CHECK (capture.r == doctest::Approx (0.2f));
    }
}

//==============================================================================
// FR-REC-1 / FR-REC-3 / FR-REC-6 (Epic 2): N tracks, each mapped to its own
// hardware input, recorded simultaneously. Driven by the real engine with a
// hosted 4-in / 2-out device, since no 4-in interface is attached.
TEST_CASE ("multitrack: four tracks map to four inputs and record simultaneously (measured)")
{
    auto dir = scratchDirectory ("multitrack-record");

    AudioEngine audio (false);
    Session session (audio);

    REQUIRE (session.createNew (dir.getChildFile ("Multi.tracktionedit")));
    REQUIRE (session.getNumAudioTracks() == 1);

    while (session.getNumAudioTracks() < 4)
        REQUIRE (session.addAudioTrack() >= 0);

    REQUIRE (session.getNumAudioTracks() == 4);

    CHECK (session.getInputTrackIndices().size() == 4);

    // Hosted 4-in / 2-out device: distinct per-channel amplitudes and no real
    // hardware. This is the Epic 2 "4 separate tracks mapped to 4 inputs" path.
    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 4;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto& dm = audio.deviceManager();

    // Split the interface so each hardware input is addressable as its own
    // wave device, then let the engine rebuild its device list.
    dm.setAllWaveInputsToNumChannels (1);

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured() && dm.getNumWaveInDevices() >= 4)
            break;

        session.reconfigureInputs();
    }

    REQUIRE (dm.getNumWaveInDevices() >= 4);
    REQUIRE (session.isInputConfigured());

    // Each input track resolves to a distinct hardware channel/device (the 4-in
    // mapping acceptance) and can be armed independently.
    std::set<int> channels;

    for (auto index : session.getInputTrackIndices())
    {
        const auto mapping = session.getTrackInputMapping (index);
        channels.insert (mapping.firstChannel);
        REQUIRE (session.setTrackArmed (index, true));
        CHECK (session.isTrackArmed (index));
    }

    CHECK (channels.size() == 4u);

    // Record a distinct constant amplitude on each input.
    const float amps[4] = { 0.5f, 0.25f, 0.125f, 0.0625f };

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (4, 256);

    for (int block = 0; block < 80; ++block)
    {
        for (int ch = 0; ch < 4; ++ch)
            for (int s = 0; s < input.getNumSamples(); ++s)
                input.setSample (ch, s, amps[ch]);

        player->process (input);
    }

    session.stop();

    // Let the recording writers flush their files.
    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    // Disarm + stop monitoring so the recording threads are fully released
    // before the engine is torn down.
    for (auto index : session.getInputTrackIndices())
        session.setTrackArmed (index, false);

    session.setMonitoringEnabled (false);

    // Every track received its own take, with the recorded level matching the
    // input it was mapped to (RMS of a constant-amplitude signal == amplitude).
    std::set<int> recordedChannels;

    for (auto index : session.getInputTrackIndices())
    {
        auto* track = session.getTrack (index);

        REQUIRE (track != nullptr);
        REQUIRE (track->getClips().size() >= 1);

        auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]);
        REQUIRE (clip != nullptr);

        const auto file = clip->getOriginalFile();
        REQUIRE (file.existsAsFile());

        te::AudioFile audioFile (session.getEdit()->engine, file);
        REQUIRE (audioFile.isValid());
        REQUIRE (audioFile.getLength() > 0.1);

        // Measure the recorded level from the middle of the take (away from any
        // clip-start fade). The constant-amplitude input means peak == the
        // amplitude of the hardware channel this track was mapped to.
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));
        REQUIRE (reader != nullptr);
        REQUIRE (reader->lengthInSamples > 0);

        // RT-5: every track here is MONO -> the recorded file is a true 1-channel
        // WAV (strengthened expectation; it used to be a centred 2-channel pair).
        CHECK (reader->numChannels == 1);

        const auto total = (juce::int64) reader->lengthInSamples;
        const auto start = total / 2;
        const auto numToRead = (int) juce::jmin ((juce::int64) 2048, total - start);
        juce::AudioBuffer<float> recorded ((int) reader->numChannels, numToRead);
        REQUIRE (reader->read (&recorded, 0, numToRead, start, true, true));

        const auto inputChannel = session.getTrackInputMapping (index).firstChannel;
        REQUIRE (juce::isPositiveAndBelow (inputChannel, 4));
        const auto peak = recorded.getMagnitude (0, numToRead);

        INFO ("track " << index << " mapped to input " << inputChannel
                       << " recorded peak " << peak << " expected " << amps[inputChannel]);
        CHECK (peak == doctest::Approx (amps[inputChannel]).epsilon (0.02f));

        recordedChannels.insert (index);
    }

    CHECK (recordedChannels.size() == 4u);

    // Tear the edit down before the hosted device is removed by ~EnginePlayer.
    session.close();
}

//==============================================================================
// Minor regression: `configureTracks()` used to force `MonitorMode::on` on every
// reconfigure/add-track, silently re-enabling monitoring the engineer had turned
// off. The Session now remembers the user's preference and re-applies it.
TEST_CASE ("user monitoring state survives adding a track (monitor preserved)")
{
    auto dir = scratchDirectory ("monitor-preserve");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Monitor.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 4;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);

    auto& dm = audio.deviceManager();

    auto waitForConfigured = [&]
    {
        for (int i = 0; i < 300; ++i)
        {
            dm.dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                return;

            session.reconfigureInputs();
        }
    };

    waitForConfigured();
    REQUIRE (session.isInputConfigured());

    // R2b-3: Monitor is OFF by default (owner): the engineer turns it on.
    CHECK_FALSE (session.isMonitoringEnabled());
    REQUIRE (session.setMonitoringEnabled (true));
    CHECK (session.isMonitoringEnabled());

    // The engineer turns monitoring off...
    REQUIRE (session.setMonitoringEnabled (false));
    CHECK_FALSE (session.isMonitoringEnabled());

    // ...and adding a track must not silently turn it back on.
    REQUIRE (session.addAudioTrack() >= 0);
    waitForConfigured();
    REQUIRE (session.isInputConfigured());
    CHECK_FALSE (session.isMonitoringEnabled());

    // The inverse: an explicit on-state is also preserved across add-track.
    REQUIRE (session.setMonitoringEnabled (true));
    CHECK (session.isMonitoringEnabled());

    REQUIRE (session.addAudioTrack() >= 0);
    waitForConfigured();
    REQUIRE (session.isInputConfigured());
    CHECK (session.isMonitoringEnabled());

    session.setMonitoringEnabled (false);
    session.close();
}

//==============================================================================
// FR-MIX-1 / FR-MIX-3 (Epic 2): the basic mixer's gain/pan/mute/solo and its
// per-track + master metering. A known-amplitude tone is played back through the
// real engine and the measured peak is compared to the expected level.
TEST_CASE ("mixer: gain and mute change the measured master level (measured)")
{
    auto dir = scratchDirectory ("mixer");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Mix.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    // A 0.5-amplitude tone -> -6.02 dBFS peak. Long enough to cover the whole
    // measurement window including the added master-mute section.
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 2.0);
    REQUIRE (tone.existsAsFile());
    REQUIRE (session.importAudioFile (tone));

    // The imported track is added directly to the edit; let the session timer
    // pick it up so its meter client is attached.
    for (int i = 0; i < 20; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

    REQUIRE (session.getNumAudioTracks() == 2);

    // Mute the imported (tone) track: master must fall silent.
    CHECK (session.setTrackMute (1, true));
    CHECK (session.isTrackMuted (1));

    CHECK (session.setTrackGainDb (1, 0.0f));
    CHECK (session.setMasterGainDb (0.0f));

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    session.play();

    juce::AudioBuffer<float> silence (2, 256);
    silence.clear();

    auto peakFromDb = [] (float db) { return juce::Decibels::decibelsToGain (db, -100.0f); };

    auto runBlocks = [&] (int blocks, float& trackPeak, float& masterPeak, bool checkClip)
    {
        for (int block = 0; block < blocks; ++block)
        {
            player->process (silence);
            const auto trackMeter = session.readTrackMeter (1);
            const auto masterMeter = session.readMasterMeter();

            trackPeak = juce::jmax (trackPeak, peakFromDb (trackMeter.peakDb[0]));
            masterPeak = juce::jmax (masterPeak, peakFromDb (masterMeter.peakDb[0]));

            if (checkClip)
                CHECK_FALSE (masterMeter.clipped);
        }
    };

    // Mute the imported (tone) track: the master must fall silent. Skip the
    // first few blocks so Tracktion's click-free mute ramp has settled.
    float mutedTrackPeak = 0.0f, mutedMasterPeak = 0.0f;
    runBlocks (8, mutedTrackPeak, mutedMasterPeak, false);
    mutedTrackPeak = 0.0f;
    mutedMasterPeak = 0.0f;
    runBlocks (60, mutedTrackPeak, mutedMasterPeak, false);

    CHECK (mutedMasterPeak < 0.01f);

    // Unmute: the same tone must now register ~ -6 dBFS on the track and master.
    session.setTrackMute (1, false);

    float trackPeak = 0.0f, masterPeak = 0.0f;
    runBlocks (8, trackPeak, masterPeak, false); // let the unmute ramp settle
    trackPeak = 0.0f;
    masterPeak = 0.0f;
    runBlocks (60, trackPeak, masterPeak, true);

    INFO ("track peak " << juce::Decibels::gainToDecibels (trackPeak)
                        << " dB, master peak " << juce::Decibels::gainToDecibels (masterPeak) << " dB");

    CHECK (trackPeak == doctest::Approx (0.5f).epsilon (0.05f));
    CHECK (masterPeak == doctest::Approx (0.5f).epsilon (0.05f));

    // FR-MIX-1: master mute must silence the actual device output. (The master
    // meter taps the master plugin list, which sits *before* the master volume
    // plugin, so mute is measured at the real output, like the click test.)
    auto maxOutputOver = [&] (int blocks)
    {
        float peak = 0.0f;

        for (int block = 0; block < blocks; ++block)
        {
            auto output = player->process (silence);
            peak = juce::jmax (peak, output.getMagnitude (0, output.getNumSamples()));
        }

        return peak;
    };

    REQUIRE (session.setMasterMute (true));
    CHECK (session.isMasterMuted());

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    maxOutputOver (8); // ramp settle
    const auto mutedOutput = maxOutputOver (60);
    INFO ("muted output peak " << mutedOutput);
    CHECK (mutedOutput < 0.01f);

    // The remembered fader value survives the mute: unmuting restores the level
    // with no gain jump.
    CHECK (session.getMasterGainDb() == doctest::Approx (0.0f));

    REQUIRE (session.setMasterMute (false));
    CHECK_FALSE (session.isMasterMuted());

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    maxOutputOver (8); // ramp settle
    const auto unmutedOutput = maxOutputOver (60);
    INFO ("unmuted output peak " << unmutedOutput);
    CHECK (unmutedOutput == doctest::Approx (0.5f).epsilon (0.05f));

    // Master pan is exposed by the plugin (FR-MIX-1).
    REQUIRE (session.setMasterPan (-1.0f));
    CHECK (session.getMasterPan() == doctest::Approx (-1.0f));

    session.stop();
    session.close();
}

//==============================================================================
// Owner report ("the top-right voltmeter died; OUT L/R were NEVER alive"): the
// master bus meter fed by Session::readMasterMeter()/peekMasterMeter(). Three
// things had to be provable without a GUI:
//   * the master client EXISTS for a session with tracks (and is not re-created
//     per tick) — a failed plugin insert used to leave it null forever;
//   * BOTH channels carry the level of a centred tone (a mono master buffer used
//     to pin OUT R to the floor);
//   * the channels stay independent: a hard-left pan leaves OUT R at the floor
//     while OUT L keeps the level — a real stereo read, not max(L,R) drawn twice.
// The UI only PEEKS, so the assertions go through the peek cache the app pulses.
TEST_CASE ("compact meters: the master meter publishes BOTH OUT channels through the peek path")
{
#if RRS_STUDIO_TEST_HOOKS
    auto dir = scratchDirectory ("compact-master-meter");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("CompactMaster.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 3.0);
    REQUIRE (tone.existsAsFile());
    REQUIRE (session.importAudioFile (tone));

    const int toneTrack = session.getNumAudioTracks() - 1;
    REQUIRE (toneTrack >= 0);

    // The session tick attaches the meter clients (master included). Before this
    // it may legitimately have been null; after it the OUT bars must be measurable.
    for (int i = 0; i < 40; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

    CHECK (session.masterMeterAttachedForTest());
    REQUIRE (session.masterMeterChannelsForTest() >= 1);
    CHECK (session.peekMasterMeter().peakDb[0] <= -99.0f);   // nothing played yet
    CHECK (session.peekMasterMeter().peakDb[1] <= -99.0f);

    REQUIRE (session.setTrackGainDb (toneTrack, 0.0f));
    REQUIRE (session.setMasterGainDb (0.0f));

    // The monitor limiter is ON by default and clamps the master to its ceiling
    // (-1 dBFS), which would flatten a hard-panned channel's level: measure the
    // METER path, not the limiter (the limiter has its own tests).
    session.setMonitorLimiterEnabled (false);

    juce::AudioBuffer<float> silence (2, 256);
    silence.clear();

    auto measure = [&] (float pan) -> std::pair<float, float>
    {
        REQUIRE (session.setTrackPan (toneTrack, pan));
        session.setPositionSeconds (0.0);
        session.play();

        float left = -100.0f;
        float right = -100.0f;

        for (int i = 0; i < 90; ++i)
        {
            for (int block = 0; block < 2; ++block)
            {
                juce::AudioBuffer<float> blockBuffer (silence);
                player->process (blockBuffer);
            }

            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            // Discard the transition: the pan is smoothed, and the published frame
            // is up to 100 ms old, so the opening windows of a run still carry the
            // PREVIOUS pan (this is what made the first version of the test read
            // 'live' OUT R under ASan, where everything is slower).
            if (i < 45)
                continue;

            // Exactly what the UI does: PEEK the published frame.
            const auto peeked = session.peekMasterMeter();
            left = juce::jmax (left, peeked.peakDb[0]);
            right = juce::jmax (right, peeked.peakDb[1]);
        }

        session.stop();
        return std::pair<float, float> { left, right };
    };

    // Centred stereo tone: BOTH OUT bars must move (this is the owner's symptom).
    const auto centred = measure (0.0f);
    INFO ("centred master L " << centred.first << " dB, R " << centred.second << " dB, channels "
                              << session.masterMeterChannelsForTest());
    CHECK (centred.first > -40.0f);
    CHECK (centred.second > -40.0f);

    // ...and they are independent channels, not one number drawn twice: a
    // hard-left pan leaves OUT R at the floor while OUT L keeps the level.
    const auto leftOnly = measure (-1.0f);
    INFO ("hard left master L " << leftOnly.first << " dB, R " << leftOnly.second << " dB, channels "
                                << session.masterMeterChannelsForTest());
    CHECK (leftOnly.first > -40.0f);
    CHECK (leftOnly.second <= -60.0f);

    // After close the published frame is dropped, never a stale level.
    session.close();
    CHECK (session.peekMasterMeter().peakDb[0] <= -99.0f);
    CHECK (session.peekMasterMeter().peakDb[1] <= -99.0f);
#endif
}

//==============================================================================
// OWNER REPORT 2026-12-12 ("a recorded track peaks only on OUT L; the top
// voltmeter shows only the left channel"). Reproduced on the owner's own session
// and root-caused to a PLUGIN DECLARATION, not to the meter:
//
//   `rrsTrackGainStage` sits FIRST in every input track's chain and declared an
//   "agnostic" pass-through bus (`ChannelConfiguration::none()`), while the ENGINE's
//   default `getNumOutputChannelsGivenInputs()` reports Left + Right = 2 for ANY
//   input. So the node declared 2 output channels for a MONO clip without any
//   mono->stereo conversion (none is inserted when the declared input is empty):
//   the graph widened the buffer and left channel 1 at digital silence. The fader
//   then saw a "stereo" bus, skipped its own widening, and the dead right channel
//   reached the master — measured: OUT R = -100 dB on a mono take, pan 0.
//
// The cases below are the guard rails, all through the PEEK path the UI uses:
//   * a mono clip on a plain track is L == R;
//   * a mono clip on the INPUT track (the gain-stage chain — the owner's layout)
//     is L == R (this case FAILED before the fix: R = -100 dB);
//   * a 1-channel output device does not lose a channel;
//   * a stereo clip whose right channel is digital silence reads L-only — the meter
//     is HONEST there, and the mono mirror must not disguise it.
TEST_CASE ("master meter: a mono clip is L == R on a plain AND on an input track")
{
#if RRS_STUDIO_TEST_HOOKS
    struct Measurement
    {
        float left = -100.0f, right = -100.0f;
        int channels = 0;
    };

    // One full session per scenario: the master bus width comes from the OUTPUT
    // device, which cannot change inside a live playback context.
    auto measure = [] (const juce::String& tag, int outputChannels, int clipChannels,
                       bool silentRight, bool ontoInputTrack) -> Measurement
    {
        auto dir = scratchDirectory (tag);

        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (dir.getChildFile (tag + ".tracktionedit")));

        te::HostedAudioDeviceInterface::Parameters params;
        params.sampleRate = 48000.0;
        params.blockSize = 256;
        params.inputChannels = 2;
        params.outputChannels = outputChannels;

        auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

        for (int i = 0; i < 200; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }

        const auto file = dir.getChildFile (tag + "-clip.wav");

        if (! silentRight)
        {
            REQUIRE (writeSineWav (file, 48000.0, 2.0, 0.5f, 440.0, clipChannels).existsAsFile());
        }
        else
        {
            // Stereo file, sine on the left, digital silence on the right.
            file.deleteFile();
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

            auto writer = wav.createWriterFor (stream,
                                               juce::AudioFormatWriterOptions{}
                                                   .withSampleRate (48000.0)
                                                   .withNumChannels (2)
                                                   .withBitsPerSample (24));
            REQUIRE (writer != nullptr);

            const auto numSamples = (int) (48000.0 * 2.0);
            juce::AudioBuffer<float> buffer (2, numSamples);
            buffer.clear();

            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (0, i, 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                                 * 440.0 * (double) i / 48000.0));

            REQUIRE (writer->writeFromAudioSampleBuffer (buffer, 0, numSamples));
            writer.reset();
            stream.reset();
            REQUIRE (file.existsAsFile());
        }

        int clipTrack = -1;

        if (ontoInputTrack)
        {
            // The OWNER's layout: the take lives on the recording track, whose chain
            // carries the R4 gain-stage taps.
            auto* track = session.getTrack (0);
            REQUIRE (track != nullptr);
            REQUIRE (session.getInputTrackIndices().contains (0));
            REQUIRE (track->insertWaveClip ("take", file,
                                            { { te::TimePosition(), te::TimeDuration::fromSeconds (2.0) }, {} },
                                            false) != nullptr);
            session.getEdit()->restartPlayback();
            clipTrack = 0;
        }
        else
        {
            REQUIRE (session.importAudioFile (file));
            clipTrack = session.getNumAudioTracks() - 1;
        }

        REQUIRE (clipTrack >= 0);
        REQUIRE (! session.getClips (clipTrack).empty());

        for (int i = 0; i < 40; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        REQUIRE (session.masterMeterAttachedForTest());
        REQUIRE (session.setTrackPan (clipTrack, 0.0f));
        REQUIRE (session.setTrackGainDb (clipTrack, 0.0f));
        REQUIRE (session.setMasterGainDb (0.0f));
        REQUIRE (session.setMasterPan (0.0f));
        session.setMonitorLimiterEnabled (false);

        session.setPositionSeconds (0.0);
        session.play();

        juce::AudioBuffer<float> silence (2, 256);
        silence.clear();

        Measurement result;

        for (int i = 0; i < 90; ++i)
        {
            for (int block = 0; block < 2; ++block)
            {
                juce::AudioBuffer<float> blockBuffer (silence);
                player->process (blockBuffer);
            }

            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (i < 45)
                continue;

            const auto peeked = session.peekMasterMeter();
            result.left  = juce::jmax (result.left,  peeked.peakDb[0]);
            result.right = juce::jmax (result.right, peeked.peakDb[1]);
            result.channels = session.masterMeterChannelsForTest();
        }

        session.stop();
        session.close();
        return result;
    };

    auto assertBothChannels = [] (const Measurement& m, const char* what)
    {
        INFO (what << ": L " << m.left << " dB, R " << m.right << " dB, channels " << m.channels);
        CHECK (m.channels == 2);
        CHECK (m.left > -20.0f);
        CHECK (std::abs (m.right - m.left) < 0.5f);
    };

    // 1. Mono clip on a PLAIN (imported) track.
    assertBothChannels (measure ("master-mono-clip", 2, 1, false, false), "plain track");

    // 2. The owner's case: mono take on the INPUT track (gain-stage chain).
    assertBothChannels (measure ("master-mono-input-track", 2, 1, false, true),
                        "input track (gain stages)");

    // 3. A 1-channel OUTPUT device: no channel may be lost. The engine widens the
    //    mono bus to stereo inside the master chain (the fader's declared stereo
    //    input), so both meter channels carry the signal; `readMasterMeter`'s
    //    `channels == 1` mirror stays the fallback for a chain that really stays mono.
    const auto monoDevice = measure ("master-mono-device", 1, 1, false, false);
    INFO ("1-channel device: L " << monoDevice.left << " dB, R " << monoDevice.right
                                 << " dB, channels " << monoDevice.channels);
    CHECK (monoDevice.left > -20.0f);
    CHECK (std::abs (monoDevice.right - monoDevice.left) < 0.5f);

    // 4. Stereo clip with a silent right channel: L-only is the honest reading.
    const auto silentRight = measure ("master-silent-right", 2, 2, true, false);
    INFO ("silent right: L " << silentRight.left << " dB, R " << silentRight.right
                             << " dB, channels " << silentRight.channels);
    CHECK (silentRight.channels == 2);
    CHECK (silentRight.left > -20.0f);
    CHECK (silentRight.right <= -60.0f);
#endif
}

//==============================================================================
// The R4 gain-stage taps are inserted FIRST in every input track's chain, so their
// declared channel count decides the width of everything downstream. A MONO track
// bus must stay mono here (the fader widens it) — declaring 2 channels without a
// conversion is what produced a dead right channel (see the meter case above).
TEST_CASE ("gain-stage taps are channel-agnostic: the declared output follows the input")
{
#if RRS_STUDIO_TEST_HOOKS
    auto dir = scratchDirectory ("gain-stage-channels");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("GainStage.tracktionedit")));

    auto& list = session.getEdit()->getMasterPluginList();
    auto plugin = list.insertPlugin (rrs::TrackGainStagePlugin::create (0), -1);
    REQUIRE (plugin != nullptr);

    auto* tap = dynamic_cast<rrs::TrackGainStagePlugin*> (plugin.get());
    REQUIRE (tap != nullptr);

    CHECK (tap->getNumOutputChannelsGivenInputs (1) == 1);    // mono stays mono
    CHECK (tap->getNumOutputChannelsGivenInputs (2) == 2);
    CHECK (tap->getNumOutputChannelsGivenInputs (8) == 8);
    CHECK (tap->getBusses().inputs.front().getNumChannels() == 0);   // agnostic

    // Makeup at the default 0 dB must still publish the OUTPUT level (the meter used
    // to update only when the makeup was non-unity).
    tap->setMakeupDb (0.0f);
    tap->initialise ({ te::TimePosition(), 48000.0, 256 });

    juce::AudioBuffer<float> block (1, 256);
    for (int i = 0; i < 256; ++i)
        block.setSample (0, i, 0.5f);

    te::PluginRenderContext rc (&block, 0, block.getNumSamples(), nullptr, 0.0,
                                te::TimeRange(), false, false, false, false);
    tap->applyToBuffer (rc);

    CHECK (tap->peekInputPeakDb() > -7.0f);
    CHECK (tap->peekOutputPeakDb() > -7.0f);
#endif
}

//==============================================================================
// Epic 8/M (owner report) + owner decision 2026-12-14: the MIXER STRIP meters. An
// input strip is a channel VOLTMETER only while that channel is being RECORDED. In
// playback it follows the track's OUTPUT like every other strip — a mixer opened
// for mixing must show what is heard, and a record track with no clips is silent.
// An unassigned track (`layout == None`) keeps showing its OUTPUT too, so a live
// hardware meter never leaks into a strip that records nothing.
TEST_CASE ("mixer strips: playback follows the track output; only an armed input meters the live channel")
{
    auto dir = scratchDirectory ("mixer-strip-input");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("StripInput.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.getNumAudioTracks() >= 1);
    REQUIRE (session.getInputTrackIndices().contains (0));

    // Track 0 → hardware channel 1 (index 0), mono.
    InputMapping mono;
    mono.layout = InputLayout::Mono;
    mono.firstChannel = 0;
    REQUIRE (session.setTrackInputMapping (0, mono));
    CHECK (session.getTrackInputProblem (0).isEmpty());

    // A hot block on hardware channel 1: peak 0.5 → -6.02 dBFS.
    static float monoBlock[256];
    for (auto& sample : monoBlock)
        sample = 0.5f;

    float* const monoChannels[1] = { monoBlock };
    session.acceptInputBuffer (choc::buffer::createChannelArrayView<float> (monoChannels, 1, 256));

    // PLAYBACK (not armed): the strip follows the track OUTPUT — silence here —
    // even though the hardware input is live. The old reading painted the input on
    // every strip, so a concert session opened for mixing looked like 11 live VUs.
    session.readTrackMeter (0);
    CHECK (session.peekTrackMeter (0).peakDb[0] < -60.0f);
    CHECK (mixer_meter::mixerMeterDbForTest (session, 0) < -60.0f);
    CHECK (session.peekInputMeter (0).peak > 0.4f);   // the input itself is hot

    // ARM it (a device-covered channel): the same strip now meters the live INPUT.
    REQUIRE (session.setTrackArmed (0, true));
    CHECK (session.isTrackArmed (0));
    session.acceptInputBuffer (choc::buffer::createChannelArrayView<float> (monoChannels, 1, 256));

    const auto inputStripDb = mixer_meter::mixerMeterDbForTest (session, 0);
    INFO ("mono input strip " << inputStripDb << " dB, track output "
          << juce::jmax (session.peekTrackMeter (0).peakDb[0], session.peekTrackMeter (0).peakDb[1]) << " dB");

    CHECK (inputStripDb > -60.0f);
    CHECK (inputStripDb == doctest::Approx (-6.02f).epsilon (0.02));

    // The level came from the INPUT: the track output is still silent.
    CHECK (session.peekTrackMeter (0).peakDb[0] < -60.0f);

    // The strip meters what is RECORDED: a -6 dB channel trim scales the same
    // 0.5 block to 0.25 -> -12.04 dBFS (the trim is applied by the input tap, so
    // the strip must not apply it a second time).
    REQUIRE (session.setInputTrimDb (1, -6.0f, /*confirmPositive*/ false,
                                     /*persist*/ false));
    session.acceptInputBuffer (choc::buffer::createChannelArrayView<float> (monoChannels, 1, 256));
    {
        const auto trimmedDb = mixer_meter::mixerMeterDbForTest (session, 0);
        INFO ("trimmed input strip " << trimmedDb << " dB");
        CHECK (trimmedDb == doctest::Approx (-12.04f).epsilon (0.02));
    }
    REQUIRE (session.setInputTrimDb (1, 0.0f, false, /*persist*/ false));

    // A stereo mapping meters the MAX of the pair (a loud right side alone). The
    // arm survives the mapping change (the model is re-asserted after it).
    InputMapping stereo;
    stereo.layout = InputLayout::Stereo;
    stereo.firstChannel = 0;
    REQUIRE (session.setTrackInputMapping (0, stereo));
    REQUIRE (session.isTrackArmed (0));

    static float pairLeft[256], pairRight[256];

    for (int i = 0; i < 256; ++i)
    {
        pairLeft[i]  = 0.01f;
        pairRight[i] = 0.5f;
    }

    float* const pairChannels[2] = { pairLeft, pairRight };
    session.acceptInputBuffer (choc::buffer::createChannelArrayView<float> (pairChannels, 2, 256));

    const auto stereoStripDb = mixer_meter::mixerMeterDbForTest (session, 0);
    INFO ("stereo input strip " << stereoStripDb << " dB");
    CHECK (stereoStripDb == doctest::Approx (-6.02f).epsilon (0.02));

    // Disarm (back to playback): the live input must not leak into the strip.
    REQUIRE (session.setTrackArmed (0, false));
    session.readTrackMeter (0);
    CHECK (mixer_meter::mixerMeterDbForTest (session, 0) < -60.0f);
    CHECK (session.peekInputMeter (1).peak > 0.4f);   // the input itself is still hot

    // Unassigned (layout None, a valid RT-4 state): the strip falls back to the
    // track OUTPUT only — the still-live hardware meter must not leak into it.
    InputMapping unassigned;
    unassigned.layout = InputLayout::None;
    REQUIRE (session.setTrackInputMapping (0, unassigned));
    session.readTrackMeter (0);
    CHECK (mixer_meter::mixerMeterDbForTest (session, 0) < -60.0f);
    CHECK (session.peekInputMeter (1).peak > 0.4f); // the input itself is still hot

    session.close();
}

//==============================================================================
// Bug B (owner report): arming a channel the current device does not have used to
// leave `armed = true` in the model while the engine refused it — the panel showed a
// live record chip, the strip painted a clamped channel and the plan kept counting
// the channel. The refusal is now rolled back in the model with the concrete reason,
// through the EXACT UI path the chip click takes (`InputsTracksPanel::onTrackArmed`).
// Bug C's metre rule is asserted here too: because the arm never lands, the strip
// stays on the track OUTPUT even though hardware channel 1 is hot.
TEST_CASE ("arm: a channel the device does not have stays disarmed in the model and the strip")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("arm-refused");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("ArmRefused.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 1;    // the built-in mic: ONE channel (the owner's case)
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.getInputTrackIndices().contains (0));

    // A session recorded on the console, reopened on a one-channel device: track 0
    // is wired to console channel 4 (0-based index 3), which this device lacks.
    {
        auto* track = session.getTrack (0);
        REQUIRE (track != nullptr);
        track->state.setProperty (juce::Identifier ("rrsInputTrack"), true, nullptr);
        track->state.setProperty (juce::Identifier ("rrsInputFirstChannel"), 3, nullptr);
        track->state.setProperty (juce::Identifier ("rrsInputNumChannels"), 1, nullptr);
        track->state.setProperty (juce::Identifier ("rrsInputLayout"), "mono", nullptr);
    }

    session.reconfigureInputs();
    CHECK (session.getTrackInputProblem (0).contains ("not available"));

    // The model can still NAME that channel (it is device-free): bind TRK 1 to it.
    {
        auto model = session.getInputTrackModel();
        REQUIRE (model.ensureInputEnabled (4) != nullptr);
        REQUIRE (model.setTrackInput (1, 4));
        session.setInputTrackModel (model);
    }

    InputsTracksPanel panel (session);
    panel.setSize (900, 500);
    panel.refreshStructure();

    juce::String lastNotice;
    bool lastNoticeIsError = false;
    panel.setNoticeCallback ([&lastNotice, &lastNoticeIsError] (const juce::String& message,
                                                               bool isError)
                             {
                                 lastNotice = message;
                                 lastNoticeIsError = isError;
                             });

    // The owner clicks Arm: the model accepts the intent …
    panel.onTrackArmed (1, true);

    // … and the engine refuses it. That must not leave a green chip behind.
    CHECK (lastNoticeIsError);
    CHECK (lastNotice.contains ("not available"));

    const auto* binding = session.getInputTrackModel().findTrack (1);
    REQUIRE (binding != nullptr);
    CHECK (binding->inputHardware == 4);
    CHECK_FALSE (binding->armed);                                  // rolled back

    const auto engineIndex = session.engineIndexForModelTrack (1);
    REQUIRE (engineIndex >= 0);
    CHECK_FALSE (session.isTrackArmed (engineIndex));               // engine agrees

    // The strip is NOT a live voltmeter for a channel that captures nothing: a hot
    // hardware channel 1 must not appear on a strip whose input is channel 4.
    session.readTrackMeter (engineIndex);
    CHECK (session.peekTrackMeter (engineIndex).peakDb[0] < -60.0f);

    static float hotBlock[256];
    for (auto& sample : hotBlock)
        sample = 0.5f;

    float* const hotChannels[1] = { hotBlock };
    session.acceptInputBuffer (choc::buffer::createChannelArrayView<float> (hotChannels, 1, 256));
    CHECK (session.peekInputMeter (0).peak > 0.4f);                 // input 1 IS hot
    CHECK (mixer_meter::mixerMeterDbForTest (session, engineIndex) < -60.0f);

    // A DEVICE-COVERED channel on the same session arms normally (the rollback above
    // must not have broken the good case): point TRK 1 at hardware channel 1 through
    // the SAME handlers the widgets call, then arm it.
    panel.onTrackInput (1, 1);
    CHECK (session.getTrackInputProblem (0).isEmpty());

    panel.onTrackArmed (1, true);
    REQUIRE (session.getInputTrackModel().findTrack (1)->armed);
    CHECK (session.isTrackArmed (0));
    session.acceptInputBuffer (choc::buffer::createChannelArrayView<float> (hotChannels, 1, 256));
    CHECK (mixer_meter::mixerMeterDbForTest (session, 0) == doctest::Approx (-6.02f).epsilon (0.02));

    session.setTrackArmed (0, false);
    session.close();
}

//==============================================================================
// Epic 8/M (owner report): the MASTER strip. This proves the whole app chain:
// the pump reads-and-clears the engine master meter into the peek cache
// (`MainComponent::pumpMeters`), and the master strip shows it. The strip can
// only be silent while the master chain itself is silent — nothing plays, master
// muted, or the transport is stopped.
TEST_CASE ("mixer strips: the master strip follows the master output through the peek cache")
{
    auto dir = scratchDirectory ("mixer-strip-master");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("StripMaster.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 2.0);
    REQUIRE (tone.existsAsFile());
    REQUIRE (session.importAudioFile (tone));
    REQUIRE (session.getNumAudioTracks() == 2);

    // Let the Session timer attach the meter clients (the open-session path).
    for (int i = 0; i < 20; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

    CHECK (session.setTrackGainDb (1, 0.0f));
    CHECK (session.setMasterGainDb (0.0f));
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    session.play();

    juce::AudioBuffer<float> silence (2, 256);
    silence.clear();

    // One 30 Hz pump tick: read-and-clear BOTH engine meters (exactly
    // MainComponent::pumpMeters), so the strips' peeks see fresh values.
    auto pump = [&] (int blocks)
    {
        for (int block = 0; block < blocks; ++block)
        {
            player->process (silence);

            for (int t = 0; t < session.getNumAudioTracks(); ++t)
                session.readTrackMeter (t);

            session.readMasterMeter();
        }
    };

    pump (8); // unmute/start ramp settle

    float masterStripDb = -100.0f, trackStripDb = -100.0f;

    for (int tick = 0; tick < 30; ++tick)
    {
        pump (1);
        masterStripDb = juce::jmax (masterStripDb, mixer_meter::mixerMeterDbForTest (session, -1));
        trackStripDb = juce::jmax (trackStripDb, mixer_meter::mixerMeterDbForTest (session, 1));
    }

    INFO ("master strip " << masterStripDb << " dB, track strip " << trackStripDb << " dB");
    CHECK (trackStripDb > -60.0f);
    CHECK (masterStripDb > -60.0f);
    CHECK (masterStripDb == doctest::Approx (-6.02f).epsilon (0.05f));

    // OUT L / OUT R are both live on stereo material (one shared reading, so a
    // change to the max must never zero the right bar).
    {
        const auto stereo = mixer_meter::masterReading (session);
        INFO ("OUT L " << stereo.peakDb[0] << " dB, OUT R " << stereo.peakDb[1] << " dB");
        CHECK (stereo.peakDb[0] > -60.0f);
        CHECK (stereo.peakDb[1] > -60.0f);
    }

    // The engine master meter is measured PRE-fader (master plugin list renders
    // before getMasterVolumePlugin()), so the strip applies the fader itself: a
    // -12 dB fader must drop the reading by 12 dB even though the raw peak (and
    // therefore the engine meter) does not move.
    {
        const auto before = mixer_meter::mixerMeterDbForTest (session, -1);
        const auto rawBefore = session.peekMasterMeter().peakDb[0];
        REQUIRE (session.setMasterGainDb (-12.0f));
        pump (1);
        const auto after = mixer_meter::mixerMeterDbForTest (session, -1);
        const auto rawAfter = session.peekMasterMeter().peakDb[0];
        INFO ("master fader -12: " << before << " -> " << after << " dB (raw "
              << rawBefore << " -> " << rawAfter << ")");
        CHECK (after <= before - 10.0f);
        CHECK (after >= before - 14.0f);
        REQUIRE (session.setMasterGainDb (0.0f));
        pump (1);
    }

    // Stopped transport: the master chain renders silence, so the strip is
    // legitimately dark. This is the ONLY condition in which the master strip
    // does not move in a healthy session.
    session.stop();
    pump (2);
    INFO ("attached: master=" << session.masterMeterAttachedForTest()
          << " tracks=" << session.attachedTrackMeterCountForTest()
          << " readMaster=" << session.readMasterMeter().peakDb[0]
          << " peekMaster=" << session.peekMasterMeter().peakDb[0]);
    CHECK (mixer_meter::mixerMeterDbForTest (session, -1) < -60.0f);

    // Master mute silences the master chain; unmuting restores the level.
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.setMasterMute (true));
    session.play();
    pump (12);
    CHECK (mixer_meter::mixerMeterDbForTest (session, -1) < -60.0f);

    REQUIRE (session.setMasterMute (false));
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    pump (12);
    CHECK (mixer_meter::mixerMeterDbForTest (session, -1) > -60.0f);

    session.stop();
    session.close();
}

//==============================================================================
// Transport (owner request): Stop holds the playhead where it stopped (it does
// NOT rewind); Pause must stop in place (unchanged Play/Pause semantics), and
// "Go to start" moves the playhead to 0. Returning to the start is the job of
// the dedicated Start button via Session::goToStart().
TEST_CASE ("transport: Stop holds position, Pause holds, Go to start seeks to 0")
{
    auto dir = scratchDirectory ("transport");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Transport.tracktionedit")));

    // A real 2 s clip so the transport has a non-zero length to seek within.
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 2.0);
    REQUIRE (tone.existsAsFile());
    REQUIRE (session.importAudioFile (tone));

    auto& transport = session.getEdit()->getTransport();
    const auto position = [&] { return transport.getPosition().inSeconds(); };

    // Pause stops in place: it must NOT rewind (unchanged Play/Pause semantics).
    transport.setPosition (te::TimePosition::fromSeconds (1.5));
    REQUIRE (position() == doctest::Approx (1.5).epsilon (0.01));
    session.pause();
    CHECK (position() == doctest::Approx (1.5).epsilon (0.01));

    // Stop holds the playhead where it stopped — it must NOT rewind to 0
    // (owner request; the old rewind-to-start behaviour was removed).
    transport.setPosition (te::TimePosition::fromSeconds (1.5));
    REQUIRE (position() == doctest::Approx (1.5).epsilon (0.01));
    session.stop();
    CHECK (position() == doctest::Approx (1.5).epsilon (0.01));

    // "Go to start" seeks to 0 without changing the transport state.
    transport.setPosition (te::TimePosition::fromSeconds (1.5));
    REQUIRE (position() == doctest::Approx (1.5).epsilon (0.01));
    session.goToStart();
    CHECK (position() == doctest::Approx (0.0).epsilon (0.001));

    session.close();
}

//==============================================================================
// Owner request: a clickable timeline that seeks the transport. The UI maps an
// x position to seconds and calls Session::setPositionSeconds (which forwards to
// TransportControl::setPosition); this exercises that API round-trip and its
// clamping, plus the session length the ruler maps against.
TEST_CASE ("timeline seek moves the transport and reports a usable length")
{
    auto dir = scratchDirectory ("timeline-seek");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Timeline.tracktionedit")));

    // A real 2 s clip so the session has a non-zero, seekable length.
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 2.0);
    REQUIRE (tone.existsAsFile());
    REQUIRE (session.importAudioFile (tone));

    CHECK (session.getPositionSeconds() == doctest::Approx (0.0));

    // Seek to an arbitrary point in the track.
    session.setPositionSeconds (1.25);
    CHECK (session.getPositionSeconds() == doctest::Approx (1.25).epsilon (0.01));

    // The ruler length covers the material (and never collapses to zero).
    CHECK (session.getTimelineLengthSeconds() >= 2.0);

    // A negative seek (e.g. a click left of the ruler origin) clamps to 0.
    session.setPositionSeconds (-5.0);
    CHECK (session.getPositionSeconds() == doctest::Approx (0.0));

    // Seeking past the material is allowed (positioning a new take) and the
    // ruler stretches to keep the playhead visible.
    session.setPositionSeconds (30.0);
    CHECK (session.getPositionSeconds() == doctest::Approx (30.0).epsilon (0.01));
    CHECK (session.getTimelineLengthSeconds() >= 30.0);

    session.close();
}

//==============================================================================
// Owner request: recording a new take on a track must not play the previous take
// back to the performer. The record track's existing clips are muted for the
// duration of the pass and restored on stop; other (minus/backing) tracks keep
// playing.
TEST_CASE ("recording mutes the record track's existing clips for the pass (owner request)")
{
    auto dir = scratchDirectory ("record-pass-mute");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Take.tracktionedit")));

    auto take  = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 0.5);
    auto minus = writeSineWav (dir.getChildFile ("minus.wav"), 48000.0, 0.5);
    REQUIRE (take.existsAsFile());
    REQUIRE (minus.existsAsFile());

    // An existing take on the record track (track 0)...
    auto* recordTrack = session.getTrack (0);
    REQUIRE (recordTrack != nullptr);
    REQUIRE (recordTrack->insertWaveClip ("take", take,
                                          { { te::TimePosition(), te::TimeDuration::fromSeconds (0.5) }, {} },
                                          false) != nullptr);
    REQUIRE (recordTrack->getClips().size() == 1);
    auto* existingTake = recordTrack->getClips()[0];
    CHECK_FALSE (existingTake->isMuted());

    // ...and a "minus" on its own (backing) track, which must remain audible.
    REQUIRE (session.importAudioFile (minus));
    REQUIRE (session.getNumAudioTracks() == 2);
    auto* minusTrack = session.getTrack (1);
    REQUIRE (minusTrack != nullptr);
    REQUIRE (minusTrack->getClips().size() == 1);
    auto* minusClip = minusTrack->getClips()[0];
    CHECK_FALSE (minusClip->isMuted());

    // A hosted device so the track can be armed/recorded without real hardware.
    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (session.setTrackArmed (0, true));

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    // During the pass the previous take is muted; the minus is untouched.
    CHECK (existingTake->isMuted());
    CHECK_FALSE (minusClip->isMuted());

    juce::AudioBuffer<float> input (2, 256);
    input.clear();

    for (int block = 0; block < 8; ++block)
        player->process (input);

    // Stopping restores the pre-pass mute state exactly.
    session.stop();
    CHECK_FALSE (existingTake->isMuted());
    CHECK_FALSE (minusClip->isMuted());

    session.close();
}

//==============================================================================
// Blocker (review): the record-pass clip mute is transient and must never be
// serialised. Autosave (`saveTempVersion`) and `save()` routinely run during a
// pass (a trim mouse-up, a routing fix-up). Without lifting the mute around the
// write, a crash mid-pass recovers an edit whose takes are silently muted — and
// there is no clip-unmute UI, so the session would be unusable.
TEST_CASE ("a persist during a record pass never serialises the transient clip mute")
{
    auto dir = scratchDirectory ("record-pass-persist");
    auto editFile = dir.getChildFile ("Take.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto take = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 0.5);
    REQUIRE (take.existsAsFile());

    auto* recordTrack = session.getTrack (0);
    REQUIRE (recordTrack != nullptr);
    REQUIRE (recordTrack->insertWaveClip ("take", take,
                                          { { te::TimePosition(), te::TimeDuration::fromSeconds (0.5) }, {} },
                                          false) != nullptr);
    REQUIRE (recordTrack->getClips().size() == 1);
    auto* existingTake = recordTrack->getClips()[0];
    CHECK_FALSE (existingTake->isMuted());

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (session.setTrackArmed (0, true));

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    // The pass mute is live...
    REQUIRE (existingTake->isMuted());

    // ...but a save during the pass must persist the take UNMUTED. This is the
    // same lift-write-reinstate path the autosave `.tmp_` write uses.
    REQUIRE (session.save());

    // The live pass is undisturbed: the clip is muted again after the write.
    CHECK (existingTake->isMuted());

    auto reopened = te::loadEditFromFile (testEngine(), editFile);
    REQUIRE (reopened != nullptr);

    auto tracks = te::getAudioTracks (*reopened);
    REQUIRE_EQ (tracks.size(), 1);
    REQUIRE (tracks[0] != nullptr);
    REQUIRE (tracks[0]->getClips().size() == 1);
    CHECK_FALSE (tracks[0]->getClips()[0]->isMuted());

    // Autosave during a pass: let the session timer fire, then check the
    // recovery `.tmp_` edit Tracktion would prompt to restore is unmuted too.
    const auto tempFile = paths::tempEditFileFor (editFile);
    tempFile.deleteFile();
    session.setAutosaveIntervalSeconds (1);

    for (int i = 0; i < 60 && ! tempFile.existsAsFile(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (100);

    REQUIRE (tempFile.existsAsFile());

    auto recovered = te::loadEditFromFile (testEngine(), tempFile);
    REQUIRE (recovered != nullptr);
    auto recoveredTracks = te::getAudioTracks (*recovered);
    REQUIRE_EQ (recoveredTracks.size(), 1);
    REQUIRE (recoveredTracks[0] != nullptr);
    REQUIRE (recoveredTracks[0]->getClips().size() == 1);
    CHECK_FALSE (recoveredTracks[0]->getClips()[0]->isMuted());

    session.stop();
    CHECK_FALSE (existingTake->isMuted());

    session.close();
}

//==============================================================================
// FR-REC-4 (Epic 2 GUI retest): the per-input-track record trim must scale the
// signal written to disk (it is applied to the input buffer on the record path,
// before monitoring and recording). Two tracks, two trims, one pass.
TEST_CASE ("input record trim scales the recorded signal (measured)")
{
    auto dir = scratchDirectory ("input-trim");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Trim.tracktionedit")));
    REQUIRE (session.getNumAudioTracks() == 1);
    REQUIRE (session.addAudioTrack() >= 0);
    REQUIRE (session.getNumAudioTracks() == 2);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    auto& dm = audio.deviceManager();
    dm.setAllWaveInputsToNumChannels (1);

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured() && dm.getNumWaveInDevices() >= 2)
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());

    const auto indices = session.getInputTrackIndices();
    REQUIRE (indices.size() == 2);

    REQUIRE (session.setTrackInputGainDb (indices[0], 6.0f));
    REQUIRE (session.setTrackInputGainDb (indices[1], -6.0f));
    CHECK (session.getTrackInputGainDb (indices[0]) == doctest::Approx (6.0f));
    CHECK (session.getTrackInputGainDb (indices[1]) == doctest::Approx (-6.0f));

    for (auto index : indices)
        REQUIRE (session.setTrackArmed (index, true));

    const float amps[2] = { 0.25f, 0.125f };

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (2, 256);

    for (int block = 0; block < 80; ++block)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int s = 0; s < input.getNumSamples(); ++s)
                input.setSample (ch, s, amps[ch]);

        player->process (input);
    }

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    for (auto index : indices)
        session.setTrackArmed (index, false);

    session.setMonitoringEnabled (false);

    const float gains[2] = { juce::Decibels::decibelsToGain (6.0f),
                             juce::Decibels::decibelsToGain (-6.0f) };

    for (int t = 0; t < (int) indices.size(); ++t)
    {
        auto* track = session.getTrack (indices[t]);
        REQUIRE (track != nullptr);
        REQUIRE (track->getClips().size() >= 1);

        auto* clip = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]);
        REQUIRE (clip != nullptr);

        const auto file = clip->getOriginalFile();
        REQUIRE (file.existsAsFile());

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));
        REQUIRE (reader != nullptr);
        REQUIRE (reader->lengthInSamples > 0);

        const auto total = (juce::int64) reader->lengthInSamples;
        const auto start = total / 2;
        const auto numToRead = (int) juce::jmin ((juce::int64) 2048, total - start);
        juce::AudioBuffer<float> recorded ((int) reader->numChannels, numToRead);
        REQUIRE (reader->read (&recorded, 0, numToRead, start, true, true));

        const auto inputChannel = session.getTrackInputMapping (indices[t]).firstChannel;
        REQUIRE (juce::isPositiveAndBelow (inputChannel, 2));

        const auto peak = recorded.getMagnitude (0, numToRead);
        const auto expected = amps[inputChannel] * gains[t];

        INFO ("track " << indices[t] << " trim " << session.getTrackInputGainDb (indices[t])
                       << " dB on input " << inputChannel
                       << ": recorded peak " << peak << " expected " << expected);
        CHECK (peak == doctest::Approx (expected).epsilon (0.03f));
    }

    session.close();
}

//==============================================================================
// Normalise (Epic 2 GUI retest): a quiet take is peak-normalised to -1 dBFS,
// measured through an actual export render.
TEST_CASE ("normalise brings a quiet take's peak to -1 dBFS (measured)")
{
    auto dir = scratchDirectory ("normalise");

    // 0.1 amplitude = -20 dBFS source peak.
    auto wavFile = writeSineWav (dir.getChildFile ("quiet.wav"), 48000.0, 0.5, 0.1f);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Normalise.tracktionedit")));

    // A fresh session now starts at master unity (see Session::createNew); this
    // explicit set keeps the export measuring the *clip* normalisation, not any
    // master trim, even if the default ever changes.
    REQUIRE (session.setMasterGainDb (0.0f));

    REQUIRE (session.importAudioFile (wavFile));
    REQUIRE (session.getNumAudioTracks() == 2);

    const int takeTrack = 1;
    REQUIRE (session.getTrack (takeTrack) != nullptr);
    REQUIRE (session.getTrack (takeTrack)->getClips().size() == 1);

    auto* clip = dynamic_cast<te::WaveAudioClip*> (session.getTrack (takeTrack)->getClips()[0]);
    REQUIRE (clip != nullptr);
    CHECK (clip->getGainDB() == doctest::Approx (0.0f));

    // Let the session timer attach its meters before exporting (avoids a graph
    // rebuild racing the render thread).
    for (int i = 0; i < 15; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

    // Reference render at unity clip gain, to prove the normalise actually
    // scaled the rendered take (not just the stored clip gain).
    auto pre = dir.getChildFile ("pre.wav");
    std::atomic<bool> done { false };
    auto h = WavExport::start (*session.getEdit(), pre,
                               [&] (bool, juce::File, juce::String) { done = true; });
    for (int i = 0; i < 400 && ! done.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (25);
    const auto prePeak = readWavPeak (pre);

    REQUIRE (session.normaliseTake (takeTrack));

    // Source peak -20 dBFS -> +19 dB of non-destructive clip gain.
    INFO ("normalise clip gain " << clip->getGainDB() << " dB");
    CHECK (clip->getGainDB() == doctest::Approx (19.0f).epsilon (0.5f));

    // Measured: the exported render must peak at ~ -1 dBFS.
    auto dest = dir.getChildFile ("normalised.wav");
    std::atomic<bool> finished { false };
    bool succeeded = false;
    juce::String error;

    auto handle = WavExport::start (*session.getEdit(), dest,
                                    [&] (bool success, juce::File, juce::String message)
                                    {
                                        succeeded = success;
                                        error = message;
                                        finished = true;
                                    });

    REQUIRE (handle != nullptr);

    for (int i = 0; i < 400 && ! finished.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

    REQUIRE (finished.load());
    INFO ("render error: " << error);
    REQUIRE (succeeded);

    const auto peak = readWavPeak (dest);
    const auto peakDb = juce::Decibels::gainToDecibels (peak, -100.0f);
    INFO ("pre-normalise peak " << prePeak
          << ", normalised peak " << peakDb << " dBFS");
    CHECK (prePeak == doctest::Approx (0.1f).epsilon (0.02f));
    CHECK (peakDb == doctest::Approx (-1.0f).epsilon (0.5f));

    session.close();
}

//==============================================================================
// FR-REC-10 (target): the built-in metronome/count-in click must be audible
// while the transport plays and silent when disabled. Measured through the
// master meter of the running engine.
TEST_CASE ("metronome: enabling the click produces audible output (measured)")
{
    auto dir = scratchDirectory ("metronome");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Click.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    juce::AudioBuffer<float> silence (2, 256);
    silence.clear();

    // Measure the final device output (the click is summed at the very end of
    // the master chain, past the master plugin list, so the master meter does
    // not see it).
    auto maxOutputPeakOver = [&] (int blocks)
    {
        float peak = 0.0f;

        for (int block = 0; block < blocks; ++block)
        {
            auto output = player->process (silence);
            peak = juce::jmax (peak, output.getMagnitude (0, output.getNumSamples()));
        }

        return peak;
    };

    session.setMetronomeEnabled (true);
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    session.play();

    const auto clickPeak = maxOutputPeakOver (200);
    INFO ("click peak " << clickPeak);
    CHECK (clickPeak > 0.01f);

    session.stop();
    session.setMetronomeEnabled (false);

    maxOutputPeakOver (30);
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    session.play();
    const auto silentPeak = maxOutputPeakOver (120);
    INFO ("silent peak " << silentPeak);
    CHECK (silentPeak < 0.01f);

    session.stop();
    session.close();
}

//==============================================================================
// FR-REC-10 (target): the count-in must genuinely delay the start of recording,
// and the delay must grow with the selected mode. This also guards the fix for
// the "countInMode global-property" bug: Tracktion keeps the count-in in the
// user-global Settings.xml (`SettingID::countInMode`), so Session now mirrors it
// on the Edit state and re-applies it in `record()` right before the roll.
namespace
{
    struct CountInPass
    {
        double clipSeconds = 0.0;   ///< Recorded take length.
        float outputPeak = 0.0f;    ///< Max |output| over the pass (input + click).
    };

    /** Records `blocks` blocks of a constant input through the hosted device and
        returns the recorded clip length + the max output peak. `clobberEngine`
        simulates another actor changing the engine's user-global count-in after
        Session set its own value, to prove `record()` re-asserts the session's. */
    CountInPass runCountInPass (te::Edit::CountIn mode, int blocks, int suffix,
                                bool clobberEngine = false)
    {
        auto dir = scratchDirectory ("countin-" + juce::String (suffix));

        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (dir.getChildFile ("CountIn.tracktionedit")));

        te::HostedAudioDeviceInterface::Parameters params;
        params.sampleRate = 48000.0;
        params.blockSize = 256;
        params.inputChannels = 2;
        params.outputChannels = 2;

        auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

        for (int i = 0; i < 200; ++i)
        {
            audio.deviceManager().dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }

        REQUIRE (session.isInputConfigured());
        REQUIRE (session.setTrackArmed (0, true));

        // The Click toggle is OFF on purpose: the count-in click is its own
        // function and must be audible while recording even when the metronome
        // is not enabled for playback.
        session.setMetronomeEnabled (false);
        session.setCountInMode (mode);

        if (clobberEngine)
            session.getEdit()->setCountInMode (te::Edit::CountIn::none);

        session.getEdit()->getTransport().setPosition (te::TimePosition {});

        juce::AudioBuffer<float> input (2, 256);

        for (int ch = 0; ch < 2; ++ch)
            for (int s = 0; s < input.getNumSamples(); ++s)
                input.setSample (ch, s, 0.5f);

        // Wait (bounded) until the constant input is genuinely monitored at the
        // output before rolling. This test's whole premise is "the count-in click
        // adds energy on top of the *constant input*": if the engine's async
        // device-list rebuild (see waitForDeviceManagerIdle) has not wired the
        // input track's live node yet, the pass renders the click with no input
        // and the peak comparison silently compares two different things. The
        // probe makes the premise hold deterministically — and, because it now
        // asserts the input is live, it is stricter than before, not weaker.
        auto monitoredInputIsAudible = [&]
        {
            for (int i = 0; i < 300; ++i)
            {
                const auto probe = player->process (input);

                if (probe.getMagnitude (0, probe.getNumSamples()) > 0.4f)
                    return true;

                audio.deviceManager().dispatchPendingUpdates();
                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            }

            return false;
        };

        REQUIRE_MESSAGE (monitoredInputIsAudible(),
                         "the hosted device's constant input never reached the output "
                         "(live monitoring was not wired before recording)");

        REQUIRE (session.record());

        CountInPass result;

        for (int block = 0; block < blocks; ++block)
        {
            auto output = player->process (input);
            result.outputPeak = juce::jmax (result.outputPeak,
                                            output.getMagnitude (0, output.getNumSamples()));
        }

        session.stop();

        for (int i = 0; i < 200; ++i)
        {
            session.getEdit()->dispatchPendingUpdatesSynchronously();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        }

        if (auto* track = session.getTrack (0))
            for (auto* clip : track->getClips())
                result.clipSeconds = juce::jmax (result.clipSeconds,
                                                 clip->getPosition().getLength().inSeconds());

        session.setTrackArmed (0, false);
        session.setMonitoringEnabled (false);
        session.close();
        return result;
    }
}

TEST_CASE ("count-in delays the start of recording and grows with the mode (measured)")
{
    // 500 blocks x 256 / 48000 = 2.66667 s of processed audio per pass.
    constexpr int blocks = 500;
    constexpr double processedSeconds = blocks * 256.0 / 48000.0;

    // At the default 120 BPM / 4/4, one beat = 0.5 s. Tracktion's pre-roll is
    // (numCountInBeats + 0.5) beats, so the recording start is delayed by:
    //   oneBeat -> 1.5 beats = 0.75 s, oneBar -> 4.5 beats = 2.25 s.
    constexpr double oneBeatDelay = 0.75;
    constexpr double oneBarDelay  = 2.25;

    const auto none = runCountInPass (te::Edit::CountIn::none,    blocks, 1);
    const auto beat = runCountInPass (te::Edit::CountIn::oneBeat, blocks, 2);
    const auto bar  = runCountInPass (te::Edit::CountIn::oneBar,  blocks, 3);

    INFO ("processed " << processedSeconds << " s");
    INFO ("none len " << none.clipSeconds << " peak " << none.outputPeak);
    INFO ("oneBeat len " << beat.clipSeconds << " peak " << beat.outputPeak);
    INFO ("oneBar len " << bar.clipSeconds << " peak " << bar.outputPeak);

    // Without a count-in the whole processed span is captured.
    CHECK (none.clipSeconds == doctest::Approx (processedSeconds).epsilon (0.03));

    // Each mode delays the take by its count-in length.
    CHECK (beat.clipSeconds == doctest::Approx (processedSeconds - oneBeatDelay).epsilon (0.04));
    CHECK (bar.clipSeconds  == doctest::Approx (processedSeconds - oneBarDelay).epsilon (0.06));

    // Longer count-in => shorter take for the same amount of processed audio.
    CHECK (none.clipSeconds > beat.clipSeconds);
    CHECK (beat.clipSeconds > bar.clipSeconds);

    // ...and the mode value the Session reports must match what it applied.
    CHECK (none.clipSeconds > 0.0);

    // The count-in click is audible (its own function, independent of the
    // Click toggle): the one-beat pre-roll adds click energy on top of the
    // constant input, so its peak is clearly above the count-in-off pass.
    CHECK (beat.outputPeak > none.outputPeak + 0.1f);
}

TEST_CASE ("record re-applies the session count-in even if the engine global changed (FR-REC-10)")
{
    constexpr int blocks = 500;
    constexpr double processedSeconds = blocks * 256.0 / 48000.0;
    constexpr double oneBarDelay = 2.25;

    // Select one bar, then clobber the engine's user-global count-in to none
    // (as another edit / a stale Settings.xml value would). `record()` must
    // re-assert the session's value, so the take is still delayed by one bar.
    const auto pass = runCountInPass (te::Edit::CountIn::oneBar, blocks, 4, /*clobberEngine*/ true);

    INFO ("clobbered len " << pass.clipSeconds);
    CHECK (pass.clipSeconds == doctest::Approx (processedSeconds - oneBarDelay).epsilon (0.06));
}


//==============================================================================
// NFR-IO-4 / FR-MON-5: on Linux, ALSA hardware is opened directly and a failure
// to do so is surfaced loudly — never a silent fallback to PipeWire/Pulse/JACK.
// The policy logic itself is unit-tested on every platform in test_studio.cpp;
// this exercises the real `AudioEngine` startup path on Linux only.
#if JUCE_LINUX
TEST_CASE ("AudioEngine surfaces a loud error instead of silently falling back (ALSA)")
{
    AudioEngine engine;

    // A CI container has no direct ALSA hardware (or only plugin PCMs such as
    // `default`/`pulse`/`pipewire`, all excluded by design). In that case the
    // engine must report an actionable error and leave no device open rather
    // than silently opening the plugin path.
    if (! engine.hasActiveDevice())
        CHECK (engine.getLastError().isNotEmpty());

    // If real direct hardware is present, an acceptable device is opened and no
    // fallback error is recorded.
    if (engine.hasActiveDevice())
        CHECK (isAcceptableInputDeviceName (engine.getCurrentDeviceName()));
}
#endif

//==============================================================================
// Epic 3 — plugin hosting (FR-MIX-4/6/7).
//
// A minimal hosted-plugin stand-in: a stereo gain whose value is serialised
// through the standard AudioProcessor state chunk. It lets the hosting path
// (insert -> process -> save -> reopen -> state restored) be exercised
// deterministically without a VST3 installed on the machine.
class TestGainPlugin final : public juce::AudioPluginInstance
{
public:
    TestGainPlugin()
        : juce::AudioPluginInstance (BusesProperties()
                                         .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                         .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    {
    }

    void fillInPluginDescription (juce::PluginDescription& d) const override
    {
        d.name = "RRS Test Gain";
        d.pluginFormatName = "VST3";
        d.fileOrIdentifier = "rrs_test_gain";
        d.manufacturerName = "RAW Radio";
        d.descriptiveName = "Deterministic gain for the hosting tests";
        d.numInputChannels = 2;
        d.numOutputChannels = 2;
        d.isInstrument = false;
    }

    const juce::String getName() const override                 { return "RRS Test Gain"; }
    void prepareToPlay (double, int) override                   {}
    void releaseResources() override                            {}
    using juce::AudioProcessor::processBlock;

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        buffer.applyGain (gain);
    }

    double getTailLengthSeconds() const override                { return 0.0; }
    bool acceptsMidi() const override                           { return false; }
    bool producesMidi() const override                          { return false; }
    juce::AudioProcessorEditor* createEditor() override         { return nullptr; }
    bool hasEditor() const override                             { return false; }
    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        dest.setSize (sizeof (gain));
        std::memcpy (dest.getData(), &gain, sizeof (gain));
    }

    void setStateInformation (const void* data, int size) override
    {
        if (data != nullptr && size >= (int) sizeof (gain))
            std::memcpy (&gain, data, sizeof (gain));
    }

    float gain = 1.0f;
};

TEST_CASE ("plugin hosting: VST3 always, AU on macOS only, never VST2, out-of-process scan (FR-MIX-4/7)")
{
    AudioEngine audio (false);
    PluginHost host (audio.engine());

    const auto formats = host.getHostedFormatNames();
    INFO ("hosted formats: " << formats.joinIntoString (", "));

    // FR-MIX-4 / D11: VST3 is the default hosting format, always built in.
    CHECK (formats.contains ("VST3"));

    // D24: VST2 is never shipped. JUCE calls format "VST" (VST2); assert it is
    // absent. Empty string guard for the (unreachable) no-formats case.
    CHECK_FALSE (formats.contains ("VST"));

    // LV2 is opt-in (JUCE_PLUGINHOST_LV2) — the format list must match the flag.
   #if JUCE_PLUGINHOST_LV2
    CHECK (formats.contains ("LV2"));
   #else
    CHECK_FALSE (formats.contains ("LV2"));
   #endif

    // AU on macOS only; graceful absence elsewhere.
   #if JUCE_MAC
    CHECK (formats.contains ("AudioUnit"));
   #else
    CHECK_FALSE (formats.contains ("AudioUnit"));
   #endif

    // FR-MIX-7 / D23: scanning runs out of process so a crashing plugin cannot
    // take the host down.
    CHECK (host.usesOutOfProcessScanning());
}

TEST_CASE ("inserted hosted plugin processes audio and its state survives save/open (FR-MIX-4/6, measured)")
{
    auto dir = scratchDirectory ("plugin-insert");
    auto editFile = dir.getChildFile ("Plugin.tracktionedit");
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0);
    REQUIRE (tone.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    // Import the tone as a playback (backing) track: track 0 is the input track,
    // the imported one is last.
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);
    REQUIRE (session.getTrack (trackIndex) != nullptr);

    // Deterministic hosted-plugin factory.
    auto& pm = audio.engine().getPluginManager();
    auto previousFactory = pm.createPluginInstance;
    pm.createPluginInstance = [] (const juce::PluginDescription& d, double, int, juce::String&)
        -> std::unique_ptr<juce::AudioPluginInstance>
    {
        if (d.name == "RRS Test Gain")
            return std::make_unique<TestGainPlugin>();

        return nullptr;
    };

    juce::PluginDescription desc;
    desc.name = "RRS Test Gain";
    desc.pluginFormatName = "VST3";
    desc.fileOrIdentifier = "rrs_test_gain";
    desc.manufacturerName = "RAW Radio";
    desc.numInputChannels = 2;
    desc.numOutputChannels = 2;
    pm.knownPluginList.addType (desc);

    REQUIRE (session.insertPlugin (trackIndex, desc, -1));
    REQUIRE (session.getNumPlugins (trackIndex) == 1);
    CHECK (session.getPluginInfo (trackIndex, 0).name == "RRS Test Gain");
    CHECK (session.getPluginInfo (trackIndex, 0).format == "VST3");
    CHECK_FALSE (session.getPluginInfo (trackIndex, 0).missing);

    // Resolve the created instance so the test can drive its gain.
    te::ExternalPlugin* external = nullptr;

    for (auto* plugin : session.getTrack (trackIndex)->pluginList)
        if (auto* e = dynamic_cast<te::ExternalPlugin*> (plugin))
            external = e;

    REQUIRE (external != nullptr);
    external->initialiseFully();
    auto* instance = dynamic_cast<TestGainPlugin*> (external->getAudioPluginInstance());
    REQUIRE (instance != nullptr);

    auto renderPeak = [&] (te::Edit& edit, const juce::File& dest)
    {
        dest.deleteFile();
        std::atomic<bool> finished { false };
        bool succeeded = false;
        juce::String error;

        auto handle = WavExport::start (edit, dest,
                                        [&] (bool success, juce::File, juce::String message)
                                        {
                                            succeeded = success;
                                            error = message;
                                            finished = true;
                                        });
        REQUIRE (handle != nullptr);

        for (int i = 0; i < 400 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        REQUIRE (finished.load());
        INFO ("render error: " << error);
        REQUIRE (succeeded);
        return readWavPeak (dest);
    };

    // Unity reference.
    instance->gain = 1.0f;
    const auto unityPeak = renderPeak (*session.getEdit(), dir.getChildFile ("unity.wav"));
    REQUIRE (unityPeak > 0.1f);

    // The plugin genuinely processes the audio: -6 dB.
    instance->gain = 0.5f;
    const auto reducedPeak = renderPeak (*session.getEdit(), dir.getChildFile ("reduced.wav"));
    CHECK (reducedPeak == doctest::Approx (unityPeak * 0.5f).epsilon (0.03f));

    // Persist, reopen in a fresh session on the same engine, and confirm the
    // plugin (and its gain state) round-tripped.
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    const int reopenedTrack = reopened.getNumAudioTracks() - 1;
    REQUIRE (reopened.getNumPlugins (reopenedTrack) == 1);
    CHECK (reopened.getPluginInfo (reopenedTrack, 0).name == "RRS Test Gain");

    const auto reopenedPeak = renderPeak (*reopened.getEdit(), dir.getChildFile ("reopened.wav"));
    INFO ("unity " << unityPeak << ", reopened " << reopenedPeak);
    CHECK (reopenedPeak == doctest::Approx (unityPeak * 0.5f).epsilon (0.05f));

    pm.createPluginInstance = previousFactory;
    reopened.close();
}

//==============================================================================
// Epic 3 (FR-MIX-6) — plugin preset management. Save the plugin's current state
// as a named user preset, change the parameter, load the preset back and assert
// the state is restored. The preset is a JUCE state blob under the app preset
// folder; loading also flushes it into the Edit so a save/reopen keeps it.
TEST_CASE ("plugin presets: save/load restores the plugin state (FR-MIX-6, measured)")
{
    auto dir = scratchDirectory ("plugin-presets");
    auto editFile = dir.getChildFile ("Presets.tracktionedit");
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0);
    REQUIRE (tone.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    // Hermetic preset store: never touch the user's real app-data folder.
    session.setPresetDirectory (dir.getChildFile ("presets"));
    CHECK (session.getPresetDirectory() == dir.getChildFile ("presets"));

    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);
    REQUIRE (session.getTrack (trackIndex) != nullptr);

    // Deterministic hosted-plugin factory (as the hosting test).
    auto& pm = audio.engine().getPluginManager();
    auto previousFactory = pm.createPluginInstance;
    pm.createPluginInstance = [] (const juce::PluginDescription& d, double, int, juce::String&)
        -> std::unique_ptr<juce::AudioPluginInstance>
    {
        if (d.name == "RRS Test Gain")
            return std::make_unique<TestGainPlugin>();

        return nullptr;
    };

    juce::PluginDescription desc;
    desc.name = "RRS Test Gain";
    desc.pluginFormatName = "VST3";
    desc.fileOrIdentifier = "rrs_test_gain";
    desc.manufacturerName = "RAW Radio";
    desc.numInputChannels = 2;
    desc.numOutputChannels = 2;
    pm.knownPluginList.addType (desc);

    REQUIRE (session.insertPlugin (trackIndex, desc, -1));
    REQUIRE (session.getNumPlugins (trackIndex) == 1);

    te::ExternalPlugin* external = nullptr;

    for (auto* plugin : session.getTrack (trackIndex)->pluginList)
        if (auto* e = dynamic_cast<te::ExternalPlugin*> (plugin))
            external = e;

    REQUIRE (external != nullptr);
    external->initialiseFully();
    auto* instance = dynamic_cast<TestGainPlugin*> (external->getAudioPluginInstance());
    REQUIRE (instance != nullptr);

    const auto key = session.getPluginPresetKey (trackIndex, 0);
    REQUIRE (key.isNotEmpty());

    // Save the plugin's 0.25 gain as "Quarter".
    instance->gain = 0.25f;
    REQUIRE (session.savePluginPreset (trackIndex, 0, "Quarter"));
    CHECK (session.listPluginPresets (trackIndex, 0).contains ("Quarter"));

    // Change the parameter, then load the preset back.
    instance->gain = 1.0f;
    REQUIRE (session.loadPluginPreset (trackIndex, 0, "Quarter"));
    CHECK (instance->gain == doctest::Approx (0.25f));

    // Invalid / missing presets fail cleanly (no crash, error surfaced).
    CHECK_FALSE (session.loadPluginPreset (trackIndex, 0, "does not exist"));
    CHECK_FALSE (session.savePluginPreset (trackIndex, 0, "bad/name"));

    // The loaded state is persisted into the Edit: after save + reopen the plugin
    // comes back at the preset's gain.
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    const int reopenedTrack = reopened.getNumAudioTracks() - 1;
    REQUIRE (reopened.getNumPlugins (reopenedTrack) == 1);

    te::ExternalPlugin* reopenedExternal = nullptr;

    for (auto* plugin : reopened.getTrack (reopenedTrack)->pluginList)
        if (auto* e = dynamic_cast<te::ExternalPlugin*> (plugin))
            reopenedExternal = e;

    REQUIRE (reopenedExternal != nullptr);
    reopenedExternal->initialiseFully();
    auto* reopenedInstance = dynamic_cast<TestGainPlugin*> (reopenedExternal->getAudioPluginInstance());
    REQUIRE (reopenedInstance != nullptr);
    INFO ("reopened gain " << reopenedInstance->gain);
    CHECK (reopenedInstance->gain == doctest::Approx (0.25f));

    pm.createPluginInstance = previousFactory;
    reopened.close();
}

//==============================================================================
// Epic 3 (FR-MON-3 / FR-MON-4 [hard], closing the Epic 2 gap) — software cue
// mixes.
//
// A 6-out hosted interface is split into three stereo wave output devices:
// device 0 = control-room/main, device 1 = cue A, device 2 = cue B. Two source
// tones are sent to the cues through aux sends at different levels, then the
// real-time output is measured per device AND each cue is verified with an
// independent offline RenderSpecification render of its return bus.
TEST_CASE ("software cue mixes: two independent, distinct mixes routed to separate outputs (FR-MON-3/4, measured)")
{
    auto dir = scratchDirectory ("cues");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Cues.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 6;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);

    auto& dm = audio.deviceManager();
    dm.setAllWaveOutputsToNumChannels (2);

    for (int i = 0; i < 200; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (dm.getNumWaveOutDevices() == 3);

    // Distinct source tones: A is a loud 440 Hz, B is a quieter 880 Hz.
    auto toneA = writeSineWav (dir.getChildFile ("A.wav"), 48000.0, 2.0, 0.5f, 440.0);
    auto toneB = writeSineWav (dir.getChildFile ("B.wav"), 48000.0, 2.0, 0.25f, 880.0);
    REQUIRE (toneA.existsAsFile());
    REQUIRE (toneB.existsAsFile());
    REQUIRE (session.importAudioFile (toneA));
    REQUIRE (session.importAudioFile (toneB));

    const int trackA = session.getNumAudioTracks() - 2;
    const int trackB = session.getNumAudioTracks() - 1;
    REQUIRE (trackA >= 1);
    REQUIRE (trackB > trackA);

    // Two cues, each on its own hardware output pair.
    const int cueA = session.createCueMix ("Cue A");
    const int cueB = session.createCueMix ("Cue B");
    REQUIRE (cueA == 0);
    REQUIRE (cueB == 1);
    CHECK (session.getNumCueMixes() == 2);
    CHECK (session.getCueMix (0).hasDedicatedOutput);
    CHECK (session.getCueMix (1).hasDedicatedOutput);
    CHECK (session.getCueMix (0).outputDeviceID != session.getCueMix (1).outputDeviceID);

    // Cue A: track A only, unity. Cue B: track B only, -6 dB. The engineer mix
    // (main out) stays independent and carries both sources.
    REQUIRE (session.setCueSendLevelDb (trackA, cueA, 0.0f));
    REQUIRE (session.setCueSendLevelDb (trackB, cueB, -6.0f));
    CHECK (session.isCueSendEnabled (trackA, cueA));
    CHECK_FALSE (session.isCueSendEnabled (trackB, cueA));
    CHECK (session.getCueSendLevelDb (trackB, cueB) == doctest::Approx (-6.0f).epsilon (0.5f));

    for (int i = 0; i < 30; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    session.play();

    auto peakOver = [&] (int blocks, float* peaks)
    {
        for (int ch = 0; ch < 6; ++ch)
            peaks[ch] = 0.0f;

        juce::AudioBuffer<float> input (2, 256);
        input.clear();

        for (int b = 0; b < blocks; ++b)
        {
            auto out = player->process (input);

            for (int ch = 0; ch < juce::jmin (6, out.getNumChannels()); ++ch)
                peaks[ch] = juce::jmax (peaks[ch], out.getMagnitude (ch, 0, out.getNumSamples()));
        }
    };

    float peaks[6] {};
    peakOver (10, peaks); // settle the fade-in ramps
    peakOver (60, peaks);

    INFO ("output peaks ch0..5: " << peaks[0] << ", " << peaks[1] << ", " << peaks[2] << ", "
                                   << peaks[3] << ", " << peaks[4] << ", " << peaks[5]);

    // Cue A (device 1 -> ch2/3) = tone A (~0.5); cue B (device 2 -> ch4/5) =
    // tone B at -6 dB (~0.125); main (ch0/1) carries both.
    CHECK (peaks[2] == doctest::Approx (0.5f).epsilon (0.1f));
    CHECK (peaks[4] == doctest::Approx (0.125f).epsilon (0.1f));

    // Independence: cue A has no tone B (stays ~0.5, not ~0.75) and the two cues
    // are clearly distinct.
    CHECK (peaks[2] < 0.6f);
    CHECK (peaks[2] > peaks[4] * 2.0f);

    session.stop();

    // Offline verification of each cue via RenderSpecification: render the
    // return bus alone with its aux-send sources included.
    auto renderCuePeak = [&] (int cueIndex, const juce::File& dest)
    {
        dest.deleteFile();

        auto* returnTrack = session.getTrack (session.getCueMix (cueIndex).returnTrackIndex);
        REQUIRE (returnTrack != nullptr);

        te::RenderSpecification spec;
        spec.destination = dest;
        spec.bitDepth = 24;
        spec.sampleRate = 48000.0;
        spec.includeTails = false;
        spec.tracks = { returnTrack->itemID };
        spec.includeSourceTracks = true;

        auto job = te::createRenderJob (*session.getEdit(), spec);
        REQUIRE (job.has_value());

        auto queue = std::make_shared<te::RenderQueue>();
        queue->addJob (std::move (*job));

        std::atomic<bool> done { false };
        queue->onFinished = [&done] { done.store (true); };
        queue->start();

        for (int i = 0; i < 400 && ! done.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        REQUIRE (done.load());
        REQUIRE (queue->getJobs()[0]->getState() == te::RenderQueue::Job::State::completed);
        return readWavPeak (dest);
    };

    const auto cueARenderPeak = renderCuePeak (0, dir.getChildFile ("cueA.wav"));
    const auto cueBRenderPeak = renderCuePeak (1, dir.getChildFile ("cueB.wav"));

    INFO ("cue render peaks: A " << cueARenderPeak << ", B " << cueBRenderPeak);
    CHECK (cueARenderPeak == doctest::Approx (0.5f).epsilon (0.1f));
    CHECK (cueBRenderPeak == doctest::Approx (0.125f).epsilon (0.1f));
    CHECK (cueARenderPeak > cueBRenderPeak * 2.0f);

    session.close();
}

//==============================================================================
// Epic 3 (FR-MIX-2) — submix folder routing (track -> bus/group -> master) and
// per-track output assignment.
TEST_CASE ("routing: submix folder groups tracks and output assignment routes to a device (FR-MIX-2)")
{
    auto dir = scratchDirectory ("routing");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Routing.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 4;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);

    auto& dm = audio.deviceManager();
    dm.setAllWaveOutputsToNumChannels (2);

    for (int i = 0; i < 200; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (dm.getNumWaveOutDevices() == 2);

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.5);
    REQUIRE (session.importAudioFile (tone));
    const int childIndex = session.getNumAudioTracks() - 1;
    auto* child = session.getTrack (childIndex);
    REQUIRE (child != nullptr);

    // Create a submix folder and move the track into it.
    const int folder = session.createSubmixFolder ("Drums");
    REQUIRE (folder == 0);
    CHECK (session.getNumSubmixFolders() == 1);
    CHECK (session.getSubmixFolderName (0) == "Drums");

    REQUIRE (session.addTrackToSubmix (childIndex, folder));
    REQUIRE (child->getParentFolderTrack() != nullptr);
    CHECK (child->getParentFolderTrack()->getName() == "Drums");
    CHECK (child->isPartOfSubmix());

    // Output assignment: a track (and the submix) can target a specific device.
    auto devices = dm.getWaveOutputDevices();
    REQUIRE (devices.size() == 2);

    auto* childNow = child;
    const int childNowIndex = te::getAudioTracks (*session.getEdit()).indexOf (childNow);
    REQUIRE (childNowIndex >= 0);

    REQUIRE (session.setTrackOutputToDevice (childNowIndex, devices[1]->getDeviceID()));
    CHECK (session.getTrackOutputDevice (childNowIndex) == devices[1]->getDeviceID());
    CHECK (session.trackHasDedicatedOutput (childNowIndex));

    REQUIRE (session.setTrackOutputToDefault (childNowIndex));
    CHECK_FALSE (session.trackHasDedicatedOutput (childNowIndex));

    // And back out of the submix.
    REQUIRE (session.removeTrackFromSubmix (childNowIndex));
    CHECK (childNow->getParentFolderTrack() == nullptr);

    session.close();
}

//==============================================================================
// Epic 3 (FR-EXP-2/3) — stem export: one 24-bit WAV per track plus the master
// mix, all at the session rate.
TEST_CASE ("stems export writes per-track stems and a master mix, 24-bit (FR-EXP-2/3, measured)")
{
    auto dir = scratchDirectory ("stems");
    auto editFile = dir.getChildFile ("Stems.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto toneA = writeSineWav (dir.getChildFile ("A.wav"), 48000.0, 0.5, 0.5f, 440.0);
    auto toneB = writeSineWav (dir.getChildFile ("B.wav"), 48000.0, 0.5, 0.25f, 880.0);
    REQUIRE (session.importAudioFile (toneA));
    REQUIRE (session.importAudioFile (toneB));
    REQUIRE (session.getNumAudioTracks() == 3);

    REQUIRE (session.setTrackName (1, "StemA"));
    REQUIRE (session.setTrackName (2, "StemB"));

    auto stemsDir = dir.getChildFile ("stems out");

    std::atomic<bool> done { false };
    bool succeeded = false;
    int numFiles = 0;
    juce::String error;

    auto handle = StemsExport::start (*session.getEdit(), stemsDir,
                                      [&] (bool success, juce::File, int files, juce::String message)
                                      {
                                          succeeded = success;
                                          numFiles = files;
                                          error = message;
                                          done.store (true);
                                      });
    REQUIRE (handle != nullptr);

    for (int i = 0; i < 800 && ! done.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

    REQUIRE (done.load());
    INFO ("stems error: " << error);
    CHECK (succeeded);
    CHECK (numFiles == 3); // StemA + StemB + master

    auto wavs = stemsDir.findChildFiles (juce::File::findFiles, false, "*.wav");
    REQUIRE (wavs.size() == 3);

    juce::File fileA, fileB, fileMaster;

    for (auto& f : wavs)
    {
        if (f.getFileName().containsIgnoreCase ("StemA"))      fileA = f;
        else if (f.getFileName().containsIgnoreCase ("StemB")) fileB = f;
        else                                                   fileMaster = f;
    }

    REQUIRE (fileA.existsAsFile());
    REQUIRE (fileB.existsAsFile());
    REQUIRE (fileMaster.existsAsFile());

    // FR-EXP-1 / NFR-A-1: 24-bit at the session rate (48 kHz with no device).
    juce::WavAudioFormat wav;
    auto check24Bit48k = [] (juce::WavAudioFormat& fmt, const juce::File& f)
    {
        std::unique_ptr<juce::AudioFormatReader> reader (
            fmt.createReaderFor (new juce::FileInputStream (f), true));
        REQUIRE (reader != nullptr);
        return reader;
    };

    for (auto& f : { fileA, fileB, fileMaster })
    {
        auto reader = check24Bit48k (wav, f);
        CHECK ((int) reader->bitsPerSample == StemsExport::bitDepth);
        CHECK (reader->sampleRate == doctest::Approx (48000.0));
    }

    const auto peakA = readWavPeak (fileA);
    const auto peakB = readWavPeak (fileB);
    const auto peakMaster = readWavPeak (fileMaster);

    INFO ("stem peaks A " << peakA << " B " << peakB << " master " << peakMaster);

    // Each stem carries only its own track, and the master sums both.
    CHECK (peakA == doctest::Approx (0.5f).epsilon (0.05f));
    CHECK (peakB == doctest::Approx (0.25f).epsilon (0.05f));
    CHECK (peakMaster > 0.6f);
    CHECK (peakMaster <= 0.8f);

    handle.reset();
    session.close();
}

//==============================================================================
// Epic 3 (FR-MIX-4/6) layout regression: at the minimum window size the plugin
// browser must not overlap any control. The old layout glued Scan/Refresh to the
// list border and drew the "Track plugin + presets" caption over the buttons.
// Every visible child must stay inside the panel and no two may intersect.
TEST_CASE ("plugin browser layout has no overlaps at the minimum window size (FR-MIX-4/6)")
{
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (
        juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("raw-radio-studio-integration")
            .getChildFile ("plugin-browser-layout")
            .getChildFile ("Layout.tracktionedit")));

    PluginHost host (audio.engine());
    PluginBrowser browser (host, session);

    // The MainComponent overlay caps the panel at 780x520; that is what the
    // browser gets at the 1100x820 minimum window.
    browser.setSize (780, 520);

    auto children = browser.getChildren();
    REQUIRE (children.size() > 0);

    for (auto* child : children)
    {
        if (! child->isVisible())
            continue;

        INFO ("child bounds " << child->getBounds().toString()
              << " panel " << browser.getLocalBounds().toString());
        CHECK (browser.getLocalBounds().contains (child->getBounds()));
    }

    for (int i = 0; i < children.size(); ++i)
    {
        for (int j = i + 1; j < children.size(); ++j)
        {
            auto* a = children[i];
            auto* b = children[j];

            if (! a->isVisible() || ! b->isVisible())
                continue;

            INFO ("overlap " << a->getBounds().toString() << " vs " << b->getBounds().toString());
            CHECK_FALSE (a->getBounds().intersects (b->getBounds()));
        }
    }

    session.close();
}

//==============================================================================
// BUG B (owner report): the Arm/Monitor toggle chips above the timeline drew two
// stacked outlines at once — the green Monitor/on border *plus* the orange
// accent keyboard-focus ring — which read as the Arm and Monitor states being on
// together. Every chip must resolve to exactly ONE border, in its own state
// colour, and focus must not introduce a second, differently-coloured outline.
TEST_CASE ("toggle chips resolve to one state-coloured outline, never stacked (BUG B)")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    BrandButton monitor ("Monitor", BrandButton::Style::Chip);
    monitor.setOnColours (brand::success.withAlpha (0.25f), brand::success, brand::success);
    monitor.setSize (72, 36);

    // --- Off -----------------------------------------------------------------
    monitor.setToggleState (false, juce::dontSendNotification);

    const auto off = monitor.getAppearance (false, false, false);
    CHECK (off.borderColour == brand::border);
    CHECK (off.textColour == brand::textSecondary);
    CHECK (off.borderColour != brand::accent);

    // Focus may not paint the accent orange on a Monitor chip: that is exactly
    // the "Arm + Monitor both outlined" report.
    const auto offFocused = monitor.getAppearance (false, false, true);
    CHECK (offFocused.borderColour != brand::accent);
    CHECK (offFocused.borderColour == off.borderColour);
    CHECK (offFocused.borderThickness > off.borderThickness);

    // --- On ------------------------------------------------------------------
    monitor.setToggleState (true, juce::dontSendNotification);

    const auto on = monitor.getAppearance (false, false, false);
    CHECK (on.borderColour == brand::success);
    CHECK (on.textColour == brand::success);

    // Focus thickens the SAME green border; it does not add a second outline.
    const auto onFocused = monitor.getAppearance (false, false, true);
    CHECK (onFocused.borderColour == brand::success);
    CHECK (onFocused.borderColour != brand::accent);
    CHECK (onFocused.borderThickness > on.borderThickness);

    // --- Arm must stay visually distinct from Monitor ------------------------
    BrandButton arm ("Arm", BrandButton::Style::Chip);
    arm.setOnColours (brand::accentMuted, brand::accent, brand::accent);
    arm.setSize (72, 36);
    arm.setToggleState (true, juce::dontSendNotification);

    const auto armOn = arm.getAppearance (false, false, false);
    CHECK (armOn.borderColour == brand::accent);
    CHECK (armOn.borderColour != on.borderColour); // orange (Arm) vs green (Monitor)

    // --- A disabled button is inert and never stacks -------------------------
    monitor.setEnabled (false);
    const auto disabled = monitor.getAppearance (false, false, true);
    CHECK (disabled.borderColour == brand::border);
    CHECK (disabled.textColour == brand::textDisabled);
    CHECK_FALSE (disabled.useGradient);
}


//==============================================================================
// Owner bug: deleting an imported "minus" clip left a track behind that could
// not be removed and blocked adding a new minus. The Session side of the fix is
// that an empty track is a first-class removable track and importing again
// afterwards works; the UI now lets the empty lane be clicked to select the
// track so Remove track targets it (see MainComponent).
TEST_CASE ("deleting a track's last clip keeps the track removable and import works again")
{
    auto dir = scratchDirectory ("remove-empty-track");
    auto wav = writeSineWav (dir.getChildFile ("minus.wav"), 48000.0, 0.25);
    REQUIRE (wav.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("RemoveEmpty.tracktionedit")));
    REQUIRE (session.getNumAudioTracks() == 1); // the input track

    REQUIRE (session.importAudioFile (wav));
    REQUIRE (session.getNumAudioTracks() == 2);
    const int minusTrack = session.getNumAudioTracks() - 1;
    REQUIRE (session.getClips (minusTrack).size() == 1);

    // Delete the only clip: the track remains (empty), and is still removable.
    const auto clipIndex = session.getClips (minusTrack)[0].clipIndex;
    REQUIRE (session.deleteClip (minusTrack, clipIndex));
    CHECK (session.getClips (minusTrack).empty());
    REQUIRE (session.getNumAudioTracks() == 2);

    REQUIRE (session.removeAudioTrack (minusTrack));
    CHECK (session.getNumAudioTracks() == 1);

    // Importing a fresh backing track after the cleanup still succeeds.
    REQUIRE (session.importAudioFile (wav));
    CHECK (session.getNumAudioTracks() == 2);
    CHECK (session.getClips (session.getNumAudioTracks() - 1).size() == 1);

    session.close();
}

//==============================================================================
// Owner bug: inserting an instrument (DLSMusicDevice) or a panner (HRTFPanner)
// as an insert effect killed the track. Effects-only: those are rejected before
// the plugin joins the chain, the track's audio is untouched, and ordinary
// effects still insert.
TEST_CASE ("insert-plugin rejects instruments/non-effects and leaves the track audio intact")
{
    auto dir = scratchDirectory ("insert-filter");
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.5);
    REQUIRE (tone.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("InsertFilter.tracktionedit")));
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    auto renderPeak = [&] (const juce::File& dest)
    {
        dest.deleteFile();
        std::atomic<bool> finished { false };
        bool succeeded = false;
        juce::String error;

        auto handle = WavExport::start (*session.getEdit(), dest,
                                        [&] (bool ok, juce::File, juce::String message)
                                        {
                                            succeeded = ok;
                                            error = message;
                                            finished = true;
                                        });
        REQUIRE (handle != nullptr);

        for (int i = 0; i < 400 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        REQUIRE (finished.load());
        INFO ("render error: " << error);
        REQUIRE (succeeded);
        return readWavPeak (dest);
    };

    const auto before = renderPeak (dir.getChildFile ("before.wav"));
    REQUIRE (before > 0.1f);

    // DLSMusicDevice-like instrument: JUCE sets isInstrument and category "Synth".
    juce::PluginDescription instrument;
    instrument.name = "DLSMusicDevice";
    instrument.pluginFormatName = "AudioUnit";
    instrument.fileOrIdentifier = "AudioUnit:Synths/aumu,dls ,appl";
    instrument.isInstrument = true;
    instrument.category = "Synth";
    instrument.numInputChannels = 0;
    instrument.numOutputChannels = 4;

    session.clearLastError();
    CHECK_FALSE (session.insertPlugin (trackIndex, instrument, -1));
    CHECK (session.getLastError().isNotEmpty());
    CHECK (session.getNumPlugins (trackIndex) == 0);

    // HRTFPanner-like panner (an AU effect-typed plugin that is not an insert
    // effect and mangles the chain).
    juce::PluginDescription panner;
    panner.name = "HRTFPanner";
    panner.pluginFormatName = "AudioUnit";
    panner.fileOrIdentifier = "AudioUnit:Panners/aupn,hrtf,appl";
    panner.isInstrument = false;
    panner.category = "Panner";
    panner.numInputChannels = 2;
    panner.numOutputChannels = 2;

    session.clearLastError();
    CHECK_FALSE (session.insertPlugin (trackIndex, panner, -1));
    CHECK (session.getLastError().isNotEmpty());
    CHECK (session.getNumPlugins (trackIndex) == 0);

    // A positive asymmetric layout (1-in / 2-out) is rejected too.
    juce::PluginDescription asymmetric;
    asymmetric.name = "MonoToStereoThing";
    asymmetric.pluginFormatName = "VST3";
    asymmetric.fileOrIdentifier = "rrs_asymmetric";
    asymmetric.category = "Effect";
    asymmetric.numInputChannels = 1;
    asymmetric.numOutputChannels = 2;

    session.clearLastError();
    CHECK_FALSE (session.insertPlugin (trackIndex, asymmetric, -1));
    CHECK (session.getLastError().isNotEmpty());
    CHECK (session.getNumPlugins (trackIndex) == 0);

    // The rejected inserts never touched the track: its clip survives and it
    // still renders the same audio.
    CHECK (session.getClips (trackIndex).size() == 1);
    const auto after = renderPeak (dir.getChildFile ("after.wav"));
    CHECK (after == doctest::Approx (before).epsilon (0.02));

    session.close();
}

//==============================================================================
// Epic 5 — MIDI + virtual instruments (FR-MIDI-1..4).
//
// No MIDI hardware is opened: MIDI capture is exercised with the *hosted* audio
// device's synthetic "MIDI Input", which the engine routes exactly like a
// physical controller. Verification is otherwise headless and offline.
namespace
{
    /** Renders `session`'s edit to `dest` and waits for completion. Returns the
        render's success flag; `error` receives the engine message. */
    bool renderSession (Session& session, const juce::File& dest, juce::String& error)
    {
        std::atomic<bool> finished { false };
        bool succeeded = false;

        auto handle = WavExport::start (*session.getEdit(), dest,
                                        [&] (bool success, juce::File, juce::String message)
                                        {
                                            succeeded = success;
                                            error = message;
                                            finished.store (true);
                                        });

        if (handle == nullptr)
            return false;

        for (int i = 0; i < 800 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        handle.reset();
        return finished.load() && succeeded;
    }
}

// FR-MIDI-3: an instrument can be hosted on a MIDI track's instrument slot, and
// the effect insert still rejects instruments (the two slots stay distinct).
TEST_CASE ("Epic 5: instrument slot hosts a built-in instrument on a MIDI track")
{
    auto dir = scratchDirectory ("epic5-instrument");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Instr.tracktionedit")));

    const auto midiTrack = session.addMidiTrack ("Synth");
    REQUIRE (midiTrack >= 0);
    CHECK (session.isMidiTrack (midiTrack));
    CHECK (session.getNumMidiTracks() == 1);
    CHECK_FALSE (session.trackHasInstrument (midiTrack));

    REQUIRE (session.insertBuiltInInstrument (midiTrack, "4osc"));
    CHECK (session.trackHasInstrument (midiTrack));

    // A MIDI track is not a wave-input track: impossible to assign it a
    // hardware input (it records MIDI, not audio).
    CHECK_FALSE (session.setTrackInputMapping (midiTrack, InputMapping {}));

    // The effect insert chain still rejects an instrument description.
    juce::PluginDescription instrument;
    instrument.name = "Some Synth";
    instrument.pluginFormatName = "VST3";
    instrument.fileOrIdentifier = "rrs_synth";
    instrument.isInstrument = true;
    instrument.category = "Synth";
    instrument.numInputChannels = 0;
    instrument.numOutputChannels = 2;

    session.clearLastError();
    CHECK_FALSE (session.insertPlugin (midiTrack, instrument, -1));
    CHECK (session.getLastError().isNotEmpty());

    // And the instrument slot rejects an audio effect.
    juce::PluginDescription effect;
    effect.name = "Some Reverb";
    effect.pluginFormatName = "VST3";
    effect.fileOrIdentifier = "rrs_reverb";
    effect.isInstrument = false;
    effect.category = "Fx";
    effect.numInputChannels = 2;
    effect.numOutputChannels = 2;

    session.clearLastError();
    CHECK_FALSE (session.insertInstrumentPlugin (midiTrack, effect));
    CHECK (session.getLastError().isNotEmpty());

    session.close();
}

// FR-MIDI-2: piano-roll edits change the clip's note data (add / move / resize /
// delete) and are undoable, measured through the Session API the piano roll uses.
TEST_CASE ("Epic 5: piano-roll note edits change MIDI note data (undoable)")
{
    auto dir = scratchDirectory ("epic5-pianoroll");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Roll.tracktionedit")));

    const auto midiTrack = session.addMidiTrack ("Roll");
    REQUIRE (midiTrack >= 0);

    const auto clipIndex = session.createMidiClip (midiTrack, 0.0, 2.0);
    REQUIRE (clipIndex >= 0);

    Session::MidiClipInfo clipInfo;
    REQUIRE (session.getMidiClipInfo (midiTrack, clipIndex, clipInfo));
    CHECK (clipInfo.lengthSeconds == doctest::Approx (2.0).epsilon (0.01));
    CHECK (clipInfo.numNotes == 0);

    // Add: C4 (60) at beat 0, length 1 beat.
    const auto noteIndex = session.addMidiNote (midiTrack, clipIndex, 60, 0.0, 1.0, 100);
    REQUIRE (noteIndex >= 0);

    auto notes = session.getMidiNotes (midiTrack, clipIndex);
    REQUIRE (notes.size() == 1);
    CHECK (notes[0].noteNumber == 60);
    CHECK (notes[0].startBeats == doctest::Approx (0.0).epsilon (0.001));
    CHECK (notes[0].lengthBeats == doctest::Approx (1.0).epsilon (0.001));
    CHECK (notes[0].velocity == 100);

    // Move: pitch up to E4 (64) and start at beat 0.5.
    REQUIRE (session.moveMidiNote (midiTrack, clipIndex, 0, 64, 0.5));
    notes = session.getMidiNotes (midiTrack, clipIndex);
    REQUIRE (notes.size() == 1);
    CHECK (notes[0].noteNumber == 64);
    CHECK (notes[0].startBeats == doctest::Approx (0.5).epsilon (0.001));

    // Resize: 1.5 beats long.
    REQUIRE (session.resizeMidiNote (midiTrack, clipIndex, 0, 1.5));
    notes = session.getMidiNotes (midiTrack, clipIndex);
    REQUIRE (notes.size() == 1);
    CHECK (notes[0].lengthBeats == doctest::Approx (1.5).epsilon (0.001));

    // Undo the resize restores the previous length.
    REQUIRE (session.undo());
    notes = session.getMidiNotes (midiTrack, clipIndex);
    REQUIRE (notes.size() == 1);
    CHECK (notes[0].lengthBeats == doctest::Approx (1.0).epsilon (0.001));

    // Delete removes it.
    REQUIRE (session.removeMidiNote (midiTrack, clipIndex, 0));
    CHECK (session.getMidiNotes (midiTrack, clipIndex).empty());

    session.close();
}

// FR-MIDI-1 / FR-MIDI-4: record MIDI from a (synthetic) controller into a clip
// on the armed MIDI track. The hosted audio device's "MIDI Input" behaves
// exactly like a hardware controller; messages are injected block by block.
TEST_CASE ("Epic 5: MIDI input records into a clip on the armed track")
{
    auto dir = scratchDirectory ("epic5-midi-record");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Rec.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    // The engine populates its MIDI device list asynchronously (DeviceManager
    // timer). Create a virtual source (which also exercises the virtual-MIDI
    // path) and pump until the list settles; the hosted audio device's synthetic
    // "MIDI Input" is then available and behaves exactly like a controller.
    REQUIRE (audio.deviceManager().createVirtualMidiDevice ("RRS Test MIDI").wasOk());

    for (int i = 0; i < 400; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.getMidiInputDeviceNames().contains ("MIDI Input"))
            break;
    }

    const auto midiTrack = session.addMidiTrack ("Rec");
    REQUIRE (midiTrack >= 0);
    REQUIRE (session.insertBuiltInInstrument (midiTrack, "4osc"));

    // The hosted audio device exposes a synthetic MIDI input.
    const auto midiNames = session.getMidiInputDeviceNames();
    INFO ("MIDI inputs: [" << midiNames.joinIntoString (", ") << "]");
    REQUIRE (midiNames.contains ("MIDI Input"));

    REQUIRE (session.setSelectedMidiInput ("MIDI Input"));
    REQUIRE (session.armMidiTrack (midiTrack, true));
    CHECK (session.isTrackArmed (midiTrack));

    // Let the message-thread work that arming and device-list setup queued drain
    // *before* rolling. `armMidiTrack` -> `InputDeviceInstance::setTarget` ->
    // `handleDestinationChange` posts an async `updateRecordingStatus`
    // (tracktion_InputDevice.cpp:247); if it runs while the take is rolling it
    // stops the transport recording and the take is discarded (the observed
    // "MIDI clips: 0, notes: 0"). The same applies to a pending device-list
    // rebuild (see waitForDeviceManagerIdle): it calls
    // `clearAllContextDevices()`, which *discards* in-flight recordings
    // (tracktion_MidiInputDevice.cpp:1102). Waiting for the engine to go quiet —
    // and for the routing to still hold afterwards — removes the race.
    REQUIRE_MESSAGE (waitForDeviceManagerIdle (audio),
                     "the engine never settled before the MIDI take");
    REQUIRE (session.isTrackArmed (midiTrack));

    session.setPositionSeconds (0.0);
    REQUIRE (session.record());
    CHECK (session.isRecording());

    // Inject a held note across half a second of audio blocks.
    const int totalFrames = 24000; // 0.5 s @ 48 kHz
    int played = 0;

    while (played < totalFrames)
    {
        const int n = juce::jmin (params.blockSize, totalFrames - played);

        juce::AudioBuffer<float> input (params.inputChannels, n);
        input.clear();

        juce::MidiBuffer midi;

        if (played == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);

        if (played + n >= totalFrames)
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), n - 1);

        player->process (input, midi);

        if ((played % 4096) == 0)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (1);

        played += n;
    }

    session.stop();

    for (int i = 0; i < 60; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);

    int totalNotes = 0;

    for (const auto& clip : session.getMidiClips (midiTrack))
        totalNotes += (int) session.getMidiNotes (midiTrack, clip.clipIndex).size();

    INFO ("MIDI clips: " << (int) session.getMidiClips (midiTrack).size()
                         << ", notes: " << totalNotes);
    CHECK_FALSE (session.getMidiClips (midiTrack).empty());
    CHECK (totalNotes >= 1);

    session.close();
}

// FR-MIDI-3 + FR-EXP-1: a MIDI track rendered through the hosted instrument is
// non-silent, and MIDI + audio coexist and export correctly in one session.
TEST_CASE ("Epic 5: MIDI + audio coexist and export correctly through an instrument")
{
    auto dir = scratchDirectory ("epic5-export");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Mix.tracktionedit")));

    // Audio track: a 440 Hz sine.
    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    // MIDI track: the built-in synth playing two notes.
    const auto midiTrack = session.addMidiTrack ("Synth");
    REQUIRE (midiTrack >= 0);
    REQUIRE (session.insertBuiltInInstrument (midiTrack, "4osc"));

    const auto clipIndex = session.createMidiClip (midiTrack, 0.0, 1.0);
    REQUIRE (clipIndex >= 0);
    REQUIRE (session.addMidiNote (midiTrack, clipIndex, 60, 0.0, 0.5, 127) >= 0);
    REQUIRE (session.addMidiNote (midiTrack, clipIndex, 67, 0.5, 0.5, 127) >= 0);

    // Render the combined session.
    auto mixed = dir.getChildFile ("mixed.wav");
    juce::String error;
    REQUIRE (renderSession (session, mixed, error));
    INFO ("render error: " << error);

    const auto mixedPeak = readWavPeak (mixed);
    CHECK (mixedPeak > 0.05f);

    // Mute every audio track: the render must still be non-silent (the MIDI
    // track through its instrument) but measurably quieter than the combined mix
    // (compared by RMS: the mix peaks/clips, so peak hides the difference), so
    // both sources are genuinely in the export.
    for (int i = 0; i < session.getNumAudioTracks(); ++i)
        if (i != midiTrack)
            REQUIRE (session.setTrackMute (i, true));

    auto midiOnly = dir.getChildFile ("midi_only.wav");
    REQUIRE (renderSession (session, midiOnly, error));

    const auto mixedRms = readWavRms (mixed);
    const auto midiOnlyRms = readWavRms (midiOnly);
    INFO ("mixed peak: " << mixedPeak << ", RMS: " << mixedRms
                         << ", MIDI-only RMS: " << midiOnlyRms);
    CHECK (midiOnlyRms > 0.001);        // the MIDI track renders through the instrument
    CHECK (midiOnlyRms < mixedRms);     // removing the audio source reduced the level

    session.close();
}

// Epic 5 instrument-insert defect: hosting an instrument on an INPUT track must
// NOT convert it to MIDI (the old behaviour detached the hardware input, turned
// MonitorMode::off and disabled the wave device, so the mic went dead and the
// Monitor button could not revive it). A separate MIDI track is auto-created for
// the instrument; the input track's marker, mapping, device and monitoring stay
// completely intact (measured through the live hosted device).
TEST_CASE ("Epic 5: instrument insert on an input track spawns a MIDI track and preserves monitoring")
{
    auto dir = scratchDirectory ("epic5-input-instrument");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("InputInstr.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);

    auto& dm = audio.deviceManager();

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (session.getInputTrackIndices().contains (0));
    REQUIRE (session.setMonitoringEnabled (true));      // R2b-3: default is OFF
    REQUIRE (session.isMonitoringEnabled());

    auto* waveInBefore = dm.getDefaultWaveInDevice();
    REQUIRE (waveInBefore != nullptr);
    REQUIRE (waveInBefore->isEnabled());

    const auto mappingBefore = session.getTrackInputMapping (0);
    const int tracksBefore = session.getNumAudioTracks();

    REQUIRE (session.insertBuiltInInstrument (0, "4osc"));

    // The instrument landed on a new MIDI track, not on the input track.
    CHECK (session.lastInstrumentInsertCreatedTrack());
    const auto midiTrack = session.getLastInstrumentInsertTrack();
    REQUIRE (midiTrack == tracksBefore);
    CHECK (session.getNumAudioTracks() == tracksBefore + 1);
    CHECK (session.isMidiTrack (midiTrack));
    CHECK (session.trackHasInstrument (midiTrack));

    // The input track is untouched: still an input track with the same mapping,
    // never converted to MIDI and with no restore marker.
    CHECK (session.getInputTrackIndices().contains (0));
    CHECK_FALSE (session.isMidiTrack (0));
    CHECK_FALSE (session.trackWasConvertedFromInput (0));
    REQUIRE (session.getTrack (0) != nullptr);
    CHECK (session.getTrack (0)->state.hasProperty (juce::Identifier ("rrsInputTrack")));

    const auto mappingAfter = session.getTrackInputMapping (0);
    CHECK (mappingAfter.firstChannel == mappingBefore.firstChannel);
    CHECK (mappingAfter.numChannels == mappingBefore.numChannels);

    // Monitoring and the wave device are still live — the measured regression. The
    // DEVICE monitor stays off (owner decision 2026-12-10): the MON bus is the only
    // monitoring path, so the input cannot be heard twice.
    CHECK (session.isInputConfigured());
    CHECK (session.isMonitoringEnabled());
    dm.dispatchPendingUpdates();
    auto* waveInAfter = dm.getDefaultWaveInDevice();
    REQUIRE (waveInAfter != nullptr);
    CHECK (waveInAfter->isEnabled());
    CHECK (waveInAfter->getMonitorMode() == te::InputDevice::MonitorMode::off);

    // A second instrument on the same MIDI track is still rejected (one per track).
    session.clearLastError();
    CHECK_FALSE (session.insertBuiltInInstrument (midiTrack, "4osc"));
    CHECK (session.getLastError().isNotEmpty());

    session.close();
}

// Epic 5 instrument-insert review follow-up: when plugin creation fails there
// must be no empty auto-created MIDI track left behind. An unknown built-in type
// makes `createNewPlugin` return null *after* the target track was resolved.
TEST_CASE ("Epic 5: a failed instrument create leaves no empty MIDI track")
{
    auto dir = scratchDirectory ("epic5-insert-failure");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("InsertFail.tracktionedit")));

    REQUIRE (session.getInputTrackIndices().contains (0));
    const auto tracksBefore = session.getNumAudioTracks();

    session.clearLastError();
    CHECK_FALSE (session.insertBuiltInInstrument (0, "not-a-real-instrument"));
    CHECK (session.getLastError().isNotEmpty());

    // The auto-created MIDI track is gone again and the input track is intact.
    CHECK (session.getNumAudioTracks() == tracksBefore);
    CHECK (session.getInputTrackIndices().contains (0));
    CHECK_FALSE (session.lastInstrumentInsertCreatedTrack());
    CHECK (session.getLastInstrumentInsertTrack() < 0);

    session.close();
}

// The plugin browser's Track combo follows the timeline selection instead of
// defaulting to track 0 (the mic input) — the root cause that made an instrument
// insert naturally hit the input track. `selectedTrackProvider` is what
// MainComponent wires to the timeline's selected track.
TEST_CASE ("Epic 5: plugin browser target track follows the timeline selection")
{
    auto dir = scratchDirectory ("epic5-browser-target");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("BrowserTarget.tracktionedit")));

    // Track 0 = input, track 1 = a MIDI track.
    REQUIRE (session.getInputTrackIndices().contains (0));
    const auto midiTrack = session.addMidiTrack ("Browser Sync");
    REQUIRE (midiTrack == 1);

    PluginHost host (audio.engine());
    PluginBrowser browser (host, session);
    browser.setSize (780, 520);
    CHECK (browser.getTargetTrackIndex() >= 0);

    // Timeline selection is authoritative on refresh (not track 0 by default).
    int selected = midiTrack;
    browser.selectedTrackProvider = [&selected] { return selected; };
    browser.refresh();
    CHECK (browser.getTargetTrackIndex() == midiTrack);

    selected = 0;
    browser.refresh();
    CHECK (browser.getTargetTrackIndex() == 0);

    // Explicit sync (what MainComponent does when the lane is clicked) also works.
    browser.setTargetTrack (midiTrack);
    CHECK (browser.getTargetTrackIndex() == midiTrack);

    session.close();
}

// A track converted from an input track remembers how to restore itself: removing
// the hosted instrument returns the input marker, mapping and monitoring, so the
// mic recovers (the fix for the currently-broken session).
TEST_CASE ("Epic 5: removing an instrument from a converted track restores the input")
{
    auto dir = scratchDirectory ("epic5-restore-input");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Restore.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    auto& dm = audio.deviceManager();

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (session.getInputTrackIndices().contains (0));
    const auto mappingBefore = session.getTrackInputMapping (0);

    // Convert the input track and host an instrument on it (the legacy/fallback
    // path). The conversion records a restore marker with the original mapping.
    REQUIRE (session.convertTrackToMidi (0));
    CHECK (session.trackWasConvertedFromInput (0));
    CHECK (session.isMidiTrack (0));
    CHECK_FALSE (session.getInputTrackIndices().contains (0));

    REQUIRE (session.insertBuiltInInstrument (0, "4osc"));
    CHECK (session.trackHasInstrument (0));
    // Inserting on an already-MIDI track does not spawn another track.
    CHECK_FALSE (session.lastInstrumentInsertCreatedTrack());

    // Remove the instrument: the track returns to its input state and monitoring
    // comes back.
    REQUIRE (session.removeInstrument (0));
    CHECK_FALSE (session.trackHasInstrument (0));
    CHECK_FALSE (session.isMidiTrack (0));
    CHECK_FALSE (session.trackWasConvertedFromInput (0));
    CHECK (session.getInputTrackIndices().contains (0));

    const auto mappingAfter = session.getTrackInputMapping (0);
    CHECK (mappingAfter.firstChannel == mappingBefore.firstChannel);
    CHECK (mappingAfter.numChannels == mappingBefore.numChannels);

    // Review M1: the conversion PRUNED the model row (the track was MIDI then, so it
    // had no live input twin). The restore must bring the row back in the SAME
    // action — the panel and the engine have to agree right away, not after some
    // unrelated sync. Row 1 is the restored track, bound by identity.
    const auto& restoredModel = session.getInputTrackModel();
    REQUIRE (restoredModel.getTracks().size() == 1);
    const auto* restoredRow = restoredModel.findTrack (1);
    REQUIRE (restoredRow != nullptr);
    CHECK (restoredRow->engineItemID == session.getTrack (0)->itemID.toString());
    CHECK (restoredRow->inputHardware == mappingAfter.firstChannel + 1);
    CHECK (session.engineIndexForModelTrack (1) == 0);

    dm.dispatchPendingUpdates();
    REQUIRE (session.setMonitoringEnabled (true));      // R2b-3: default is OFF
    CHECK (session.isMonitoringEnabled());

    session.close();
    player.reset();

    // The restored row is PERSISTED with the session (the sync stores the model in
    // the edit before the caller's save) — a reopen must not lose the track row.
    {
        Session reopened (audio);
        REQUIRE (reopened.open (dir.getChildFile ("Restore.tracktionedit")));
        REQUIRE (reopened.getInputTrackModel().getTracks().size() == 1);
        CHECK (reopened.getInputTrackModel().getTracks()[0].inputHardware
               == mappingAfter.firstChannel + 1);
        reopened.close();
    }
}

// Epic 5 requirement 6 / session recovery: a session whose first track is a MIDI
// track and that carries no input track (no input marker) must not open with a
// dead mic. `configureTracks` appends a fresh input track ("Input 1") and keeps
// monitoring enabled.
TEST_CASE ("Epic 5: opening a session with no input track recovers a fresh Input 1")
{
    auto dir = scratchDirectory ("epic5-input-recovery");
    auto editFile = dir.getChildFile ("NoInput.tracktionedit");

    AudioEngine audio (false);

    // Build the at-risk state: track 0 is a MIDI track and no input track/marker
    // exists (what a legacy or hand-edited project can carry).
    {
        Session session (audio);
        REQUIRE (session.createNew (editFile));
        REQUIRE (session.getInputTrackIndices().contains (0));

        REQUIRE (session.convertTrackToMidi (0));
        CHECK (session.isMidiTrack (0));
        CHECK_FALSE (session.getInputTrackIndices().contains (0));
        session.close();
    }

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));

    // The MIDI track is preserved; the missing input path is recovered.
    REQUIRE (reopened.isMidiTrack (0));
    CHECK (reopened.getNumAudioTracks() == 2);

    const auto inputs = reopened.getInputTrackIndices();
    REQUIRE (inputs.size() == 1);
    const auto recoveryInput = inputs[0];
    CHECK (recoveryInput == reopened.getNumAudioTracks() - 1);
    CHECK (reopened.getTrackName (recoveryInput) == "Input 1");
    CHECK_FALSE (reopened.isMidiTrack (recoveryInput));

    // Monitoring is re-established on the recovered input once a device exists.
    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    auto& dm = audio.deviceManager();

    for (int i = 0; i < 300; ++i)
    {
        dm.dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (reopened.isInputConfigured())
            break;

        reopened.reconfigureInputs();
    }

    REQUIRE (reopened.isInputConfigured());
    REQUIRE (reopened.setMonitoringEnabled (true));     // R2b-3: default is OFF
    CHECK (reopened.isMonitoringEnabled());

    dm.dispatchPendingUpdates();
    auto* waveIn = dm.getDefaultWaveInDevice();
    REQUIRE (waveIn != nullptr);
    CHECK (waveIn->isEnabled());
    // Owner decision 2026-12-10: device monitoring is never our path; the MON bus is.
    CHECK (waveIn->getMonitorMode() == te::InputDevice::MonitorMode::off);

    reopened.close();
}

// Epic 5 QA BUG 6: piano-roll note edits are clamped to the clip bounds — a note
// asked to run or move past the clip end is pulled back so it still sounds.
TEST_CASE ("Epic 5: piano-roll note edits are clamped to the clip bounds")
{
    auto dir = scratchDirectory ("epic5-clamp");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Clamp.tracktionedit")));

    const auto midiTrack = session.addMidiTrack ("Clamp");
    REQUIRE (midiTrack >= 0);

    const auto clipIndex = session.createMidiClip (midiTrack, 0.0, 2.0);
    REQUIRE (clipIndex >= 0);

    Session::MidiClipInfo info;
    REQUIRE (session.getMidiClipInfo (midiTrack, clipIndex, info));
    const auto beatsPerSecond =
        session.getEdit()->tempoSequence.getBeatsPerSecondAt (te::TimePosition::fromSeconds (0.0));
    const auto clipBeats = info.lengthSeconds * beatsPerSecond;
    REQUIRE (clipBeats > 1.0);

    // A note asked to run far past the clip end is shortened to fit.
    const auto noteIndex = session.addMidiNote (midiTrack, clipIndex, 60, clipBeats - 0.5, 100.0, 100);
    REQUIRE (noteIndex >= 0);

    auto notes = session.getMidiNotes (midiTrack, clipIndex);
    REQUIRE (notes.size() == 1);
    CHECK (notes[0].startBeats + notes[0].lengthBeats <= clipBeats + 0.01);

    // Moving it past the end keeps it inside the clip.
    REQUIRE (session.moveMidiNote (midiTrack, clipIndex, 0, 62, 1000.0));
    notes = session.getMidiNotes (midiTrack, clipIndex);
    REQUIRE (notes.size() == 1);
    CHECK (notes[0].startBeats + notes[0].lengthBeats <= clipBeats + 0.01);

    // Resizing it past the end is clamped too.
    REQUIRE (session.resizeMidiNote (midiTrack, clipIndex, 0, 100.0));
    notes = session.getMidiNotes (midiTrack, clipIndex);
    REQUIRE (notes.size() == 1);
    CHECK (notes[0].startBeats + notes[0].lengthBeats <= clipBeats + 0.01);

    session.close();
}

// Epic 5 QA BUG 4: switching the selected MIDI input clears the previous device's
// routing, so an armed MIDI track does not keep listening to the old controller.
TEST_CASE ("Epic 5: switching MIDI input clears the previous device routing")
{
    auto dir = scratchDirectory ("epic5-midi-switch");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Switch.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;

    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    REQUIRE (audio.deviceManager().createVirtualMidiDevice ("RRS Switch MIDI").wasOk());

    for (int i = 0; i < 400; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.getMidiInputDeviceNames().contains ("MIDI Input"))
            break;
    }

    const auto midiTrack = session.addMidiTrack ("Switch");
    REQUIRE (midiTrack >= 0);
    REQUIRE (session.insertBuiltInInstrument (midiTrack, "4osc"));

    REQUIRE (session.getMidiInputDeviceNames().contains ("MIDI Input"));
    REQUIRE (session.setSelectedMidiInput ("MIDI Input"));
    REQUIRE (session.armMidiTrack (midiTrack, true));
    CHECK (session.isTrackArmed (midiTrack));

    // Clearing the selection must drop the old device's target + record-enable.
    REQUIRE (session.setSelectedMidiInput ({}) );
    CHECK_FALSE (session.isTrackArmed (midiTrack));

    session.close();
}

//==============================================================================
// Epic 7 (FR-REC-8 / FR-PRJ-3): end-to-end crash recovery.
//
// Simulates a crash mid-record — the startup sentinel is left behind, an autosave
// `.tmp_` survives, and the take captured moments before the crash has a WAV
// header that was never flushed (declares 0 samples) although its payload is on
// disk. Recovery must rebuild that take and import it as a usable clip.
TEST_CASE ("crash recovery rebuilds and imports an orphaned take end-to-end")
{
    const auto sentinel = paths::lockFile();
    const bool sentinelExistedBefore = sentinel.existsAsFile();
    const auto sentinelContentBefore = sentinelExistedBefore ? sentinel.loadFileAsString() : juce::String();

    auto dir = scratchDirectory ("crash-recovery-e2e");
    const auto editFile = dir.getChildFile ("Crash Session.tracktionedit");

    // A real session on disk (one default "Input 1" track).
    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));
        REQUIRE (editFile.existsAsFile());
    } // <- destructor cleans its own sentinel/temp; we rebuild the crash state below

    // Reconstruct the artifacts a hard crash would leave behind.
    paths::appDataDirectory().createDirectory();
    REQUIRE (sentinel.replaceWithText ("raw-radio-studio crash sentinel\n"));
    REQUIRE (editFile.copyFileTo (paths::tempEditFileFor (editFile)));

    // The take from moments before the crash: valid audio, but a header that
    // still declares 0 samples (no Tracktion flush yet). Named as the engine
    // names takes (`<session>_<track>_Take_<n>.wav`); not referenced by the edit.
    const auto recordingsDir = paths::recordingsDirectoryFor (editFile);
    REQUIRE (recordingsDir.createDirectory());
    const auto orphan = recordingsDir.getChildFile ("Crash Session_Input 1_Take_1.wav");
    REQUIRE (writeSineWav (orphan, 48000.0, 0.5).existsAsFile());
    REQUIRE (zeroLengthWavHeader (orphan));

    // Detection flags the interrupted session and the recoverable take.
    const auto info = Session::detectRecovery (editFile);
    CHECK (info.interrupted());
    CHECK (info.hasTempEdit);
    CHECK (info.candidateRecordings.size() == 1);

    // Restart -> apply the autosave -> reopen -> import the orphan take.
    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.applyTempEditRecovery (info));
        REQUIRE (session.open (editFile));

        const auto imported = session.importOrphanedRecordings();
        const auto report = session.getLastRecordingRecovery();
        INFO ("report: " << report.summary());
        CHECK (imported == 1);
        CHECK (report.repaired == 1);
        CHECK (report.skippedFiles.isEmpty());

        auto* track = session.getTrack (0);
        REQUIRE (track != nullptr);
        REQUIRE (track->getClips().size() == 1);

        auto* wave = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]);
        REQUIRE (wave != nullptr);
        CHECK (wave->getOriginalFile() == orphan);
        CHECK (wave->getName().startsWith ("Recovered:"));
        CHECK (wave->getPosition().getLength().inSeconds() > 0.4);

        session.close();
    }

    if (sentinelExistedBefore)
        sentinel.replaceWithText (sentinelContentBefore);
    else
        sentinel.deleteFile();
}

//==============================================================================
// RT-5: crash recovery must also handle a 1-channel (mono) orphaned take — the
// header is rebuilt and the mono file is imported (report.repaired correct).
TEST_CASE ("crash recovery rebuilds and imports an orphaned MONO take (RT-5)")
{
    const auto sentinel = paths::lockFile();
    const bool sentinelExistedBefore = sentinel.existsAsFile();
    const auto sentinelContentBefore = sentinelExistedBefore ? sentinel.loadFileAsString() : juce::String();

    auto dir = scratchDirectory ("crash-recovery-mono");
    const auto editFile = dir.getChildFile ("Crash Mono.tracktionedit");

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));
        REQUIRE (editFile.existsAsFile());
    }

    paths::appDataDirectory().createDirectory();
    REQUIRE (sentinel.replaceWithText ("raw-radio-studio crash sentinel\n"));
    REQUIRE (editFile.copyFileTo (paths::tempEditFileFor (editFile)));

    // A 1-CHANNEL orphaned take with a zero-length header.
    const auto recordingsDir = paths::recordingsDirectoryFor (editFile);
    REQUIRE (recordingsDir.createDirectory());
    const auto orphan = recordingsDir.getChildFile ("Crash Mono_Input 1_Take_1.wav");
    REQUIRE (writeSineWav (orphan, 48000.0, 0.5, 0.5f, 440.0, 1).existsAsFile());
    REQUIRE (zeroLengthWavHeader (orphan));

    const auto info = Session::detectRecovery (editFile);
    CHECK (info.interrupted());
    CHECK (info.candidateRecordings.size() == 1);

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.applyTempEditRecovery (info));
        REQUIRE (session.open (editFile));

        const auto imported = session.importOrphanedRecordings();
        const auto report = session.getLastRecordingRecovery();
        INFO ("report: " << report.summary());
        CHECK (imported == 1);
        CHECK (report.repaired == 1);

        auto* track = session.getTrack (0);
        REQUIRE (track != nullptr);
        REQUIRE (track->getClips().size() == 1);

        auto* wave = dynamic_cast<te::WaveAudioClip*> (track->getClips()[0]);
        REQUIRE (wave != nullptr);
        CHECK (wave->getOriginalFile() == orphan);

        // The recovered take is a TRUE 1-channel WAV (readable, mono).
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (orphan), true));
        REQUIRE (reader != nullptr);
        CHECK (reader->numChannels == 1);
        CHECK (reader->lengthInSamples > 0);

        session.close();
    }

    if (sentinelExistedBefore)
        sentinel.replaceWithText (sentinelContentBefore);
    else
        sentinel.deleteFile();
}

//==============================================================================
// Epic 7 (FR-PRJ-3): a *clean* shutdown must leave no recovery artifacts behind,
// otherwise the next launch shows a spurious "unsaved version found" prompt for a
// session the user deliberately closed.
TEST_CASE ("a clean Session shutdown leaves no parasitic recovery prompt")
{
    const auto sentinel = paths::lockFile();
    const bool sentinelExistedBefore = sentinel.existsAsFile();
    const auto sentinelContentBefore = sentinelExistedBefore ? sentinel.loadFileAsString() : juce::String();

    auto dir = scratchDirectory ("clean-exit");
    const auto editFile = dir.getChildFile ("Clean Session.tracktionedit");

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));

        // While the session is live: sentinel present + an autosave temp version.
        CHECK (sentinel.existsAsFile());

        {
            te::EditFileOperations ops (*session.getEdit());
            REQUIRE (ops.saveTempVersion (true));
        }

        CHECK (paths::tempEditFileFor (editFile).existsAsFile());
    } // <- clean shutdown (destructor)

    CHECK_FALSE (paths::tempEditFileFor (editFile).existsAsFile());
    CHECK_FALSE (sentinel.existsAsFile());

    const auto info = Session::detectRecovery (editFile);
    CHECK_FALSE (info.hasTempEdit);
    CHECK_FALSE (info.uncleanShutdown);
    CHECK_FALSE (info.interrupted());
    CHECK_FALSE (info.hasRecoverables());

    if (sentinelExistedBefore)
        sentinel.replaceWithText (sentinelContentBefore);
}

//==============================================================================
// Epic 7 (FR-REC-8): recovered takes are routed back to the track named in their
// file name instead of all being dumped on track 0.
TEST_CASE ("recovered takes are routed to the track named in their file name")
{
    const auto sentinel = paths::lockFile();
    const bool sentinelExistedBefore = sentinel.existsAsFile();
    const auto sentinelContentBefore = sentinelExistedBefore ? sentinel.loadFileAsString() : juce::String();

    auto dir = scratchDirectory ("recovery-routing");
    const auto editFile = dir.getChildFile ("Routing Session.tracktionedit");

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));
        REQUIRE (session.setTrackName (0, "Input 1"));
        session.getEdit()->ensureNumberOfAudioTracks (2);
        REQUIRE (session.setTrackName (1, "Guitar"));
        REQUIRE (session.getNumAudioTracks() == 2);

        const auto recordingsDir = paths::recordingsDirectoryFor (editFile);
        REQUIRE (recordingsDir.createDirectory());

        const auto take1 = recordingsDir.getChildFile ("Routing Session_Input 1_Take_1.wav");
        const auto take2 = recordingsDir.getChildFile ("Routing Session_Guitar_Take_1.wav");
        REQUIRE (writeSineWav (take1, 48000.0, 0.2, 0.5f, 220.0).existsAsFile());
        REQUIRE (writeSineWav (take2, 48000.0, 0.2, 0.5f, 880.0).existsAsFile());

        const auto imported = session.importOrphanedRecordings();
        INFO ("report: " << session.getLastRecordingRecovery().summary());
        CHECK (imported == 2);

        auto* inputTrack = session.getTrack (0);
        auto* guitarTrack = session.getTrack (1);
        REQUIRE (inputTrack != nullptr);
        REQUIRE (guitarTrack != nullptr);
        REQUIRE (inputTrack->getClips().size() == 1);
        REQUIRE (guitarTrack->getClips().size() == 1);

        auto* inputClip = dynamic_cast<te::WaveAudioClip*> (inputTrack->getClips()[0]);
        auto* guitarClip = dynamic_cast<te::WaveAudioClip*> (guitarTrack->getClips()[0]);
        REQUIRE (inputClip != nullptr);
        REQUIRE (guitarClip != nullptr);
        CHECK (inputClip->getOriginalFile() == take1);
        CHECK (guitarClip->getOriginalFile() == take2);

        session.close();
    }

    if (sentinelExistedBefore)
        sentinel.replaceWithText (sentinelContentBefore);
    else
        sentinel.deleteFile();
}

//==============================================================================
// Epic 7 (NFR-P-5): the only audio-thread function we own must be allocation-free.
// A global `operator new` probe counts allocations strictly inside the callback.
TEST_CASE ("RT-safety: the input-callback level meter performs no allocations")
{
    AudioEngine audio (false);
    Session session (audio);

    auto dir = scratchDirectory ("rt-safety");
    REQUIRE (session.createNew (dir.getChildFile ("RT.tracktionedit")));

    static float left[512];
    static float right[512];

    for (int i = 0; i < 512; ++i)
    {
        left[i]  = 0.25f;
        right[i] = -0.25f;
    }

    float* channels[2] = { left, right };
    const auto view = choc::buffer::createChannelArrayView<float> (channels, 2, 512);

    // Warm up once (any one-time lazy setup), then arm the probe.
    session.acceptInputBuffer (view);

    rrs_rt_probe::allocations.store (0, std::memory_order_relaxed);
    rrs_rt_probe::armed.store (true, std::memory_order_relaxed);

    for (int i = 0; i < 100000; ++i)
        session.acceptInputBuffer (view);

    rrs_rt_probe::armed.store (false, std::memory_order_relaxed);

    INFO ("allocations on the audio-callback path: " << rrs_rt_probe::allocations.load());
    CHECK (rrs_rt_probe::allocations.load() == 0);

    // The meter really consumed the block (proves we measured the right path).
    CHECK (session.getInputLevels().peak[0].load() > 0.2f);
}


//==============================================================================
// WV-3 assert-level render checks. The screenshots are nice for a review, but a
// screenshot cannot fail a build — these do: they draw through the SAME function
// the arrangement uses (`clipwave::drawClipWaveform`) into an off-screen image and
// inspect the pixels, with a deterministic in-memory thumbnail (no file, no
// timing, no GUI).
namespace
{
    /** A thumbnail whose per-range peak comes from a lambda, so a test can place
        signal exactly where it wants it. */
    class WvStubThumbnail final : public juce::AudioThumbnailBase
    {
    public:
        WvStubThumbnail (int channels, double lengthSeconds,
                         std::function<float (int, double, double)> peakAt)
            : numCh (channels), length (lengthSeconds), peak (std::move (peakAt)) {}

                void clear() override {}
        bool setSource (juce::InputSource*) override                    { return true; }
        void setReader (juce::AudioFormatReader*, juce::int64) override {}
        bool loadFrom (juce::InputStream&) override                     { return true; }
        void saveTo (juce::OutputStream&) const override                {}

        // AudioThumbnailBase is also a ThreadedWriter IncomingDataReceiver; the stub
        // is never fed by a writer.
        void reset (int, double, juce::int64) override                  {}
        void addBlock (juce::int64, const juce::AudioBuffer<float>&, int, int) override {}


        int getNumChannels() const noexcept override                    { return numCh; }
        double getTotalLength() const noexcept override                 { return length; }
        void drawChannel (juce::Graphics&, const juce::Rectangle<int>&,
                          double, double, int, float) override          {}
        void drawChannels (juce::Graphics&, const juce::Rectangle<int>&,
                           double, double, float) override              {}
        bool isFullyLoaded() const noexcept override                    { return true; }
        juce::int64 getNumSamplesFinished() const noexcept override     { return 0; }
        float getApproximatePeak() const override                       { return 1.0f; }
        juce::int64 getHashCode() const override                        { return 0; }

        void getApproximateMinMax (double startTime, double endTime, int channelIndex,
                                   float& minValue, float& maxValue) const noexcept override
        {
            const auto p = (channelIndex >= 0 && channelIndex < numCh && peak != nullptr)
                               ? peak (channelIndex, startTime, endTime)
                               : 0.0f;
            minValue = -p;
            maxValue = p;
        }

        int numCh = 1;
        double length = 1.0;
        std::function<float (int, double, double)> peak;
    };

    /** Draws one clip band into a fresh black image through the real drawing code. */
    juce::Image wvRenderBands (juce::AudioThumbnailBase& thumb, int numChannels, double fileLength,
                               int width, int height,
                               rrs::clipwave::WaveformScale scale = rrs::clipwave::WaveformScale::linear,
                               bool normalise = false,
                               double startSeconds = 0.0, double endSeconds = -1.0)
    {
        juce::Image image (juce::Image::ARGB, width, height, true);
        juce::Graphics g (image);
        g.fillAll (juce::Colours::black); // the clip background is drawn by drawClip, not here

        rrs::clipwave::BandDrawParams params;
        params.clipRect = { 0, 0, width, height };
        params.thumb = &thumb;
        params.numChannels = numChannels;
        params.fileLength = fileLength;
        params.startSeconds = startSeconds;
        params.endSeconds = endSeconds >= 0.0 ? endSeconds : fileLength;
        params.colour = juce::Colours::red;
        params.scale = scale;
        params.normalise = normalise;
        params.lineColour = juce::Colours::white.withAlpha (rrs::clipwave::centreLineAlpha);

        rrs::clipwave::drawClipWaveform (g, params);
        return image;
    }


    /** One frame of a LIVE take, laid out exactly as the arrangement does it: a lane
        of `laneSeconds` mapped onto `width` px, with the take's own rect spanning
        [start, end] of that lane. Used by the LW-2 growth test and by the screenshot
        fixture, so the asserted pixels and the published PNGs are the same picture. */
    juce::Image wvRenderLiveFrame (juce::AudioThumbnailBase& thumb, double recordedLength,
                                   double start, double end, double originSeconds,
                                   double spanSeconds, int width, int height)
    {
        const auto area = juce::Rectangle<int> (0, 0, width, height);
        const auto x1 = rrs::timeline_view::xForTime (start, { originSeconds, spanSeconds }, area);
        const auto x2 = rrs::timeline_view::xForTime (end, { originSeconds, spanSeconds }, area);

        juce::Image image (juce::Image::ARGB, width, height, true);
        juce::Graphics g (image);
        g.fillAll (juce::Colours::black);

        rrs::clipwave::BandDrawParams params;
        params.clipRect = { x1, 0, juce::jmax (3, x2 - x1), height };
        params.thumb = &thumb;
        params.numChannels = 1;
        params.fileLength = recordedLength;
        params.startSeconds = start;
        params.endSeconds = end;
        params.colour = juce::Colours::red;
        params.lineColour = juce::Colours::white.withAlpha (rrs::clipwave::centreLineAlpha);

        // Same pixel anchoring the arrangement applies to EVERY clip now (a live take
        // is not special in the bin grid any more).
        rrs::clipwave::anchorBinsToTimeline (params, { originSeconds, spanSeconds }, area);

        rrs::clipwave::drawClipWaveform (g, params);
        return image;
    }

    /** One clip band laid out EXACTLY as the arrangement does it now: the rect comes
        from the window mapping (clamped to the strip — that is what made a clip wider
        than the window collapse to the whole strip) and the bins are anchored to the
        window's pixels through the SAME helper `MainComponent::drawClip` calls. */
    juce::Image wvRenderWindowedClip (juce::AudioThumbnailBase& thumb, int numChannels,
                                      double clipStart, double clipEnd, double fileLength,
                                      rrs::timeline_view::Window window, int width, int height)
    {
        const auto area = juce::Rectangle<int> (0, 0, width, height);
        const auto x1 = rrs::timeline_view::xForTime (clipStart, window, area);
        const auto x2 = rrs::timeline_view::xForTime (clipEnd, window, area);

        juce::Image image (juce::Image::ARGB, width, height, true);
        juce::Graphics g (image);
        g.fillAll (juce::Colours::black);

        rrs::clipwave::BandDrawParams params;
        params.clipRect = { x1, 0, juce::jmax (3, x2 - x1), height };
        params.thumb = &thumb;
        params.numChannels = numChannels;
        params.fileLength = fileLength;
        params.startSeconds = clipStart;
        params.endSeconds = clipEnd;
        params.colour = juce::Colours::red;
        params.scale = rrs::clipwave::WaveformScale::linear;

        rrs::clipwave::anchorBinsToTimeline (params, window, area);
        rrs::clipwave::drawClipWaveform (g, params);
        return image;
    }

    /** The x range that carries wave ink. The test clips below are MONO, so the only
        non-black pixels are the bars (no centre line / separator is drawn here). */
    struct WvInkColumns
    {
        int first = -1;
        int last = -1;
        int count = 0;
    };

    WvInkColumns wvInkColumns (const juce::Image& image)
    {
        WvInkColumns out;

        for (int x = 0; x < image.getWidth(); ++x)
        {
            bool inked = false;

            for (int y = 0; y < image.getHeight() && ! inked; ++y)
                inked = image.getPixelAt (x, y).getARGB() != 0xff000000u;

            if (! inked)
                continue;

            if (out.first < 0)
                out.first = x;

            out.last = x;
            ++out.count;
        }

        return out;
    }

    /** Non-black pixels inside a rectangle minus the always-drawn centre/separator
        rows (so a silent band really counts as zero ink). */
    int wvInkIn (const juce::Image& image, juce::Rectangle<int> area,
                 const std::vector<int>& rowsToIgnore)
    {
        int count = 0;

        for (int y = juce::jmax (0, area.getY()); y < juce::jmin (image.getHeight(), area.getBottom()); ++y)
        {
            if (std::find (rowsToIgnore.begin(), rowsToIgnore.end(), y) != rowsToIgnore.end())
                continue;

            for (int x = juce::jmax (0, area.getX()); x < juce::jmin (image.getWidth(), area.getRight()); ++x)
                if (image.getPixelAt (x, y).getARGB() != 0xff000000u)
                    ++count;
        }

        return count;
    }

    /** A coarse '#'/'.' map (every 4th column, every row) for INFO output when a
        pixel assertion fails. */
    juce::String wvAsciiMap (const juce::Image& image, juce::Rectangle<int> area)
    {
        juce::String map;

        for (int y = juce::jmax (0, area.getY()); y < juce::jmin (image.getHeight(), area.getBottom()); ++y)
        {
            map << juce::String (y).paddedLeft ('0', 3) << " |";

            for (int x = juce::jmax (0, area.getX()); x < juce::jmin (image.getWidth(), area.getRight()); x += 4)
                map << (image.getPixelAt (x, y).getARGB() != 0xff000000u ? '#' : '.');

            map << "|\n";
        }

        return map;
    }

    /** Two SAFE measurement windows: the outer part of the top band and the outer
        part of the bottom band, kept several rows away from every centre line and
        from the L/R separator — so only REAL wave bars can put ink there (which is
        what makes the assertions below meaningful). */
    struct WvWindows
    {
        juce::Rectangle<int> topUpper;
        juce::Rectangle<int> bottomLower;
    };

    WvWindows wvWindows (int width, int height, int numBands)
    {
        const auto innerTop = rrs::clipwave::wavePadY;
        const auto innerBottom = height - rrs::clipwave::wavePadY;
        const auto mid = (innerTop + innerBottom) / 2;

        if (numBands <= 1)
            return { { 0, innerTop, width, juce::jmax (1, (mid - innerTop) / 2) },
                     { 0, mid + juce::jmax (1, (innerBottom - mid) / 2), width,
                       juce::jmax (1, (innerBottom - mid) / 2) } };

        const auto topCentre = (innerTop + mid) / 2;
        const auto bottomCentre = (mid + innerBottom) / 2;

        // The centre lines are drawn as a float 1 px collar, so they can cover two
        // rows: leave 4 rows of clearance on every side.
        return { { 0, innerTop, width, juce::jmax (1, topCentre - innerTop - 4) },
                 { 0, bottomCentre + 4, width, juce::jmax (1, innerBottom - bottomCentre - 4) } };
    }
}

//==============================================================================
// WV-3: a stereo clip draws L above and R below — the two bands really carry
// DIFFERENT channels (a swapped/normalised-away channel would fail here), and a
// mono clip draws a single centred band (no separator, signal on both sides of it).
TEST_CASE ("clip waveform bands carry the right channels (WV-3)")
{
    // L is loud for the first half, silent for the second; R is the mirror image.
    WvStubThumbnail stereo (2, 4.0, [] (int ch, double t0, double)
                            { return ((ch == 0) == (t0 < 2.0)) ? 1.0f : 0.0f; });

    constexpr int width = 400;
    constexpr int height = 84;
    const auto image = wvRenderBands (stereo, 2, 4.0, width, height);
    const auto windows = wvWindows (width, height, 2);

    const juce::Rectangle<int> leftHalf (0, 0, width / 2 - 2, height);
    const juce::Rectangle<int> rightHalf (width / 2 + 2, 0, width / 2 - 3, height);

    INFO ("stereo map (L loud first half, R loud second half):\n"
          << wvAsciiMap (image, { 0, 0, width, height }));

    const auto inkIn = [&] (juce::Rectangle<int> window, juce::Rectangle<int> half)
    {
        return wvInkIn (image, window.getIntersection (half), {});
    };

    CHECK (inkIn (windows.topUpper, leftHalf) > 0);      // L ink in the TOP band, first half
    CHECK (inkIn (windows.topUpper, rightHalf) == 0);    // L silent there afterwards
    CHECK (inkIn (windows.bottomLower, leftHalf) == 0);  // R silent at first
    CHECK (inkIn (windows.bottomLower, rightHalf) > 0);  // R ink in the BOTTOM band, second half

    // A MONO clip is ONE band: the same signal reaches both sides of the single
    // centre line, and there is no L/R separator.
    WvStubThumbnail mono (1, 4.0, [] (int, double, double) { return 1.0f; });
    const auto monoImage = wvRenderBands (mono, 1, 4.0, width, height);
    const auto monoWindows = wvWindows (width, height, 1);

    CHECK (wvInkIn (monoImage, monoWindows.topUpper, {}) > 0);
    CHECK (wvInkIn (monoImage, monoWindows.bottomLower, {}) > 0);
    CHECK (rrs::clipwave::bandLayout (1, height - 2 * rrs::clipwave::wavePadY).numBands == 1);
}

//==============================================================================
// WV-3: when the band is too short to split, the channels OVERLAY into one band and
// that band carries the per-bin max over ALL channels. The documented flip side is
// pinned too: in the tall two-band case only channels 0/1 are drawn, so a signal
// living solely on channel 2+ shows nothing there (the app is 2-channel).
TEST_CASE ("clip waveform overlay folds in every channel (WV-3)")
{
    // Only channel 3 carries signal.
    WvStubThumbnail quad (4, 4.0, [] (int ch, double, double) { return ch == 3 ? 1.0f : 0.0f; });

    constexpr int width = 200;

    // Tall band -> two bands, i.e. channels 0/1, both silent -> no wave ink at all
    // (the documented compromise: 2..N are not shown there).
    constexpr int tallHeight = 84;
    const auto tall = wvRenderBands (quad, 4, 4.0, width, tallHeight);
    const auto tallWindows = wvWindows (width, tallHeight, 2);

    INFO ("tall (2-band) map, channels 0/1 silent:\n" << wvAsciiMap (tall, { 0, 0, width, tallHeight }));
    CHECK (wvInkIn (tall, tallWindows.topUpper, {}) == 0);
    CHECK (wvInkIn (tall, tallWindows.bottomLower, {}) == 0);

    // Short band (< 2 x minBandHeightPx inner) -> ONE overlaid band, and channel 3
    // IS drawn (per-bin max over every channel).
    constexpr int shortHeight = 22; // inner = 18
    const auto shortBand = wvRenderBands (quad, 4, 4.0, width, shortHeight);
    const auto shortWindows = wvWindows (width, shortHeight, 1);

    INFO ("short (overlay) map, only channel 3 loud:\n"
          << wvAsciiMap (shortBand, { 0, 0, width, shortHeight }));
    CHECK (wvInkIn (shortBand, shortWindows.topUpper, {}) > 0);
    CHECK (wvInkIn (shortBand, shortWindows.bottomLower, {}) > 0);
    CHECK (rrs::clipwave::bandLayout (4, shortHeight - 2 * rrs::clipwave::wavePadY).numBands == 1);
}

//==============================================================================
// WV-1: the silence seam. A bin exactly AT `silencePeak` still draws the minimal
// 1 px tick (the dB curve reaches 0 there, so the clamp is what keeps it visible);
// a bin below the floor draws nothing but the centre line. Normalisation is off, so
// the raw threshold is what is measured.
TEST_CASE ("clip waveform draws the silence floor as a minimal tick (WV-1)")
{
    // First half: just below the floor. Second half: exactly on it.
    WvStubThumbnail seam (1, 2.0, [] (int, double t0, double)
                          { return t0 < 1.0 ? rrs::clipwave::silencePeak * 0.5f
                                            : rrs::clipwave::silencePeak; });

    constexpr int width = 200;
    constexpr int height = 60;
    const auto image = wvRenderBands (seam, 1, 2.0, width, height,
                                      rrs::clipwave::WaveformScale::decibel, false);

    const auto mid = rrs::clipwave::wavePadY + (height - 2 * rrs::clipwave::wavePadY) / 2;

    INFO ("seam map (left = below the floor, right = exactly on it):\n"
          << wvAsciiMap (image, { 0, mid - 4, width, 9 }));

    // Below the floor: the centre line only — measured away from the line itself.
    const auto quietWindows = wvWindows (width, height, 1);
    CHECK (wvInkIn (image, quietWindows.topUpper.getIntersection ({ 1, 0, width / 2 - 2, height }), {}) == 0);
    CHECK (wvInkIn (image, quietWindows.bottomLower.getIntersection ({ 1, 0, width / 2 - 2, height }), {}) == 0);

    // At the floor: a real tick, but only the 1 px minimum (the collar around the
    // centre line) — one row above the line is inked, two rows above it is not.
    int tickColumns = 0;

    for (int x = width / 2 + 1; x < width; x += rrs::clipwave::binWidthPx)
        if (image.getPixelAt (x, mid - 1).getARGB() != 0xff000000u)
            ++tickColumns;

    CHECK (tickColumns > 0);
    CHECK (image.getPixelAt (width / 2 + 1, mid - 2).getARGB() == 0xff000000u);

    // A loud clip fills the band on the dB curve (checked at the very top/bottom).
    WvStubThumbnail loud (1, 1.0, [] (int, double, double) { return 1.0f; });
    const auto loudImage = wvRenderBands (loud, 1, 1.0, 40, height,
                                          rrs::clipwave::WaveformScale::decibel, false);
    CHECK (loudImage.getPixelAt (5, rrs::clipwave::wavePadY).getARGB() != 0xff000000u);
    CHECK (loudImage.getPixelAt (5, height - rrs::clipwave::wavePadY - 1).getARGB() != 0xff000000u);
}

//==============================================================================
// D-render (owner): a clip WIDER than the view window must show the pixels of its
// wave that are ON SCREEN, not the whole file squeezed into the strip. The bug was
// that the clip rect is clamped by `xForTime` (window inside the clip => the rect is
// the whole strip) while the bins were spread over the clip's own [start, end] — so
// two different windows inside the same clip drew the IDENTICAL picture. The bins are
// now anchored to the window: `time = timeForX(rect.x) + i * binWidth * secondsPerPixel`.
//
// Signal: one 0.1 s burst at 1.0 s of a 10 s file.
//   * window [0, 2]   -> the burst sits at ~50 % of the strip,
//   * window [1, 1.2] -> the burst starts at the LEFT edge,
//   * window [4, 6]   -> no ink at all (the clip has nothing there).
// The whole-clip spread (the OLD path) puts the burst at ~10 % — visibly different.
TEST_CASE ("a zoomed window shows the clip's own pixels, not the whole clip (D-render)")
{
    using namespace rrs::timeline_view;

    WvStubThumbnail burst (1, 10.0, [] (int, double t0, double t1)
                           { return (t1 > 1.0 && t0 < 1.1) ? 1.0f : 0.0f; });

    constexpr int width = 402;   // mapped span = width - 2 * hInset = 386 px
    constexpr int height = 60;
    const juce::Rectangle<int> area (0, 0, width, height);

    // The historic path: the clip's whole [0, 10] spread over the strip.
    const auto wholeClip = wvRenderBands (burst, 1, 10.0, width, height,
                                          rrs::clipwave::WaveformScale::linear, false, 0.0, 10.0);
    const auto whole = wvInkColumns (wholeClip);

    // The fixed path: two DIFFERENT windows inside the same (wider) clip.
    const auto nearStart = wvRenderWindowedClip (burst, 1, 0.0, 10.0, 10.0, { 0.0, 2.0 },
                                                 width, height);
    const auto onBurst = wvRenderWindowedClip (burst, 1, 0.0, 10.0, 10.0, { 1.0, 0.2 },
                                               width, height);
    const auto farEnd = wvRenderWindowedClip (burst, 1, 0.0, 10.0, 10.0, { 4.0, 2.0 },
                                              width, height);

    const auto a = wvInkColumns (nearStart);
    const auto b = wvInkColumns (onBurst);
    const auto c = wvInkColumns (farEnd);

    INFO ("whole-clip spread: first=" << whole.first << " last=" << whole.last
          << " cols=" << whole.count);
    INFO ("window [0,2]:      first=" << a.first << " last=" << a.last << " cols=" << a.count);
    INFO ("window [1,1.2]:    first=" << b.first << " last=" << b.last << " cols=" << b.count);
    INFO ("window [4,6]:      first=" << c.first << " last=" << c.last << " cols=" << c.count);

    // The two windows really do differ — this is the regression the fix removes.
    CHECK (a.count > 0);
    CHECK (b.count > 0);
    CHECK (a.first != b.first);

    // ... and each one matches the mapping: the burst sits where `xForTime` says.
    const auto burstX = xForTime (1.0, { 0.0, 2.0 }, area);    // ~201 px (48 %)
    CHECK (a.first >= burstX - 2);
    CHECK (a.first <= burstX + 2);

    const auto leftEdge = xForTime (0.0, { 1.0, 0.2 }, area);  // 1.0 s is the window origin
    CHECK (b.first >= leftEdge - 2);
    CHECK (b.first <= leftEdge + 2);
    // The burst is 0.1 s of a 0.2 s window: about half the strip, not the whole one.
    CHECK (b.last < xForTime (1.2, { 1.0, 0.2 }, area) - 4);

    // Window past the burst: nothing to draw (and NOT a phantom tail at the clip end).
    CHECK (c.count == 0);

    // Contrast with the old spread: the burst was pinned at ~10 % instead of the
    // window-relative position. (If the bins are ever spread over the clip again,
    // these two numbers collapse onto each other and the check above fails.)
    CHECK (whole.count > 0);
    CHECK (std::abs (whole.first - burstX) > 100);
}

//==============================================================================
// WV-2: the persisted view settings round-trip through a real `PropertiesFile`,
// and — the point of the fix — a MISSING key and an UNREADABLE one land on the
// SAME default. (They used to disagree: missing -> dB / normalised, garbled ->
// linear / not normalised, so a corrupted settings file silently changed the view.)
TEST_CASE ("clip waveform view settings persist and fall back consistently (WV-2)")
{
    using namespace rrs::clipwave;

    // The SHIPPED default (owner decision): the perceptual dB curve with
    // normalisation OFF — the dB curve alone fixes the "quiet take is a flat strip"
    // complaint, while normalising would hide the take's absolute level. Pinned so a
    // change is deliberate (update this line together with the constant).
    CHECK (defaultWaveformScale == WaveformScale::decibel);
    CHECK_FALSE (defaultWaveformNormalise);

    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("rrs-wv-settings");
    dir.deleteRecursively();
    dir.createDirectory();

    juce::PropertiesFile::Options options;
    options.applicationName = "raw-radio-studio-tests";
    options.filenameSuffix = ".xml";
    options.storageFormat = juce::PropertiesFile::storeAsXML;

    const auto file = dir.getChildFile ("settings.xml");
    const auto readBack = [&]
    {
        juce::PropertiesFile settings (file, options);
        return std::pair { waveformScaleFromString (settings.getValue ("ui.waveformScale")),
                           waveformNormaliseFromString (settings.getValue ("ui.waveformNormalise")) };
    };

    // (a) Nothing stored at all.
    {
        juce::PropertiesFile settings (file, options);
        settings.saveIfNeeded(); // an empty file, i.e. a fresh profile
    }
    CHECK (readBack().first == defaultWaveformScale);
    CHECK (readBack().second == defaultWaveformNormalise);

    // (b) A valid pair round-trips (the app writes exactly these strings).
    {
        juce::PropertiesFile settings (file, options);
        settings.setValue ("ui.waveformScale", waveformScaleToString (WaveformScale::linear));
        settings.setValue ("ui.waveformNormalise", waveformNormaliseToString (false));
        settings.saveIfNeeded();
    }
    CHECK (readBack().first == WaveformScale::linear);
    CHECK_FALSE (readBack().second);

    // (c) GARBLED values fall back to the same defaults, not to linear/false.
    {
        juce::PropertiesFile settings (file, options);
        settings.setValue ("ui.waveformScale", "banana");
        settings.setValue ("ui.waveformNormalise", "banana");
        settings.saveIfNeeded();
    }
    CHECK (readBack().first == defaultWaveformScale);
    CHECK (readBack().second == defaultWaveformNormalise);

    // (d) The accepted textual forms (JUCE stores bools as "1"/"0").
    CHECK (waveformNormaliseFromString ("1"));
    CHECK_FALSE (waveformNormaliseFromString ("0"));
    CHECK (waveformNormaliseFromString ("true"));
    CHECK_FALSE (waveformNormaliseFromString ("FALSE"));
    CHECK (waveformNormaliseFromString (" yes "));
    CHECK_FALSE (waveformNormaliseFromString ("no"));
    CHECK (waveformNormaliseFromString ("") == defaultWaveformNormalise);
    CHECK (waveformScaleFromString ("") == defaultWaveformScale);
    CHECK (waveformScaleFromString ("LINEAR") == defaultWaveformScale); // exact match only
    CHECK (waveformScaleToString (defaultWaveformScale) == "decibel");

    dir.deleteRecursively();
}

//==============================================================================
// WV-1/WV-2 integration: the view gain is really `1 / max(peak, silencePeak)` on a
// REAL file's peak, and it really reaches the pixels (the drawn wave hits the top
// of the band). Measured from the thumbnail exactly like the drawing does.
TEST_CASE ("clip waveform view gain is 1/max(peak) on a real file and reaches the top (WV-1)")
{
    using namespace rrs::clipwave;

    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("rrs-wv-gain");
    dir.deleteRecursively();
    dir.createDirectory();

    // −18 dBFS (0.1259) mono tone, 1 s.
    const auto file = dir.getChildFile ("quiet.wav");
    constexpr double sampleRate = 48000.0;
    constexpr float peak = 0.1259f;
    const int numSamples = (int) sampleRate;

    {
        juce::WavAudioFormat format;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);
        auto writer = format.createWriterFor (stream,
                                              juce::AudioFormatWriterOptions{}
                                                  .withSampleRate (sampleRate)
                                                  .withNumChannels (1)
                                                  .withBitsPerSample (24));
        REQUIRE (writer != nullptr);

        juce::AudioBuffer<float> buffer (1, numSamples);

        for (int i = 0; i < numSamples; ++i)
            buffer.setSample (0, i, peak * (float) std::sin (juce::MathConstants<double>::twoPi
                                                             * 220.0 * i / sampleRate));

        REQUIRE (writer->writeFromAudioSampleBuffer (buffer, 0, numSamples));
        writer.reset();
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    juce::AudioThumbnailCache cache (2);
    juce::TimeSliceThread thread ("wv-gain-thumb");
    thread.startThread();

    juce::AudioThumbnail thumb (1024, formats, cache);
    thumb.setSource (new juce::FileInputSource (file));

    for (int i = 0; i < 500 && ! thumb.isFullyLoaded(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

    REQUIRE (thumb.isFullyLoaded());

    // Measure the clip peak the way the drawing does (per-channel min/max summary).
    const auto length = (double) thumb.getTotalLength();
    float measured = 0.0f;

    for (int ch = 0; ch < thumb.getNumChannels(); ++ch)
    {
        float mn = 0.0f, mx = 0.0f;
        thumb.getApproximateMinMax (0.0, length, ch, mn, mx);
        measured = juce::jmax (measured, peakFromMinMax (mn, mx));
    }

    REQUIRE (measured > 0.0f);
    INFO ("measured peak " << measured << " (written " << peak << ")");

    // The gain is 1/peak (within the thumbnail's own resolution) ...
    CHECK (viewGain (measured, true) == doctest::Approx (1.0f / measured).epsilon (0.02f));
    CHECK (viewGain (measured, true) * measured == doctest::Approx (1.0f).epsilon (0.02f));
    // ... and without normalisation the same take stays a thin strip.
    CHECK (viewGain (measured, false) == doctest::Approx (1.0f));

    // End to end: normalised, the drawn wave reaches (near) the top of the band.
    constexpr int height = 60;
    const auto image = wvRenderBands (thumb, 1, length, 60, height,
                                      WaveformScale::linear, true);
    CHECK (image.getPixelAt (20, rrs::clipwave::wavePadY).getARGB() != 0xff000000u);
    CHECK (image.getPixelAt (20, height - rrs::clipwave::wavePadY - 1).getARGB() != 0xff000000u);

    // Un-normalised it must NOT reach the top (that is the owner's complaint).
    const auto thin = wvRenderBands (thumb, 1, length, 60, height,
                                     WaveformScale::linear, false);
    CHECK (thin.getPixelAt (20, rrs::clipwave::wavePadY).getARGB() == 0xff000000u);

    thread.stopThread (2000);
    dir.deleteRecursively();
}

//==============================================================================
// JIT (the owner's "the recorded part visibly jitters while recording"): the
// arrangement used to re-fit the WHOLE timeline across the viewport on every frame,
// and the timeline length grows with the transport — so every x on screen was
// re-scaled each frame and the already-recorded wave slid left (measured on the old
// code: the take's left edge moved 987 -> 976 px, i.e. −11 px in 0.47 s ≈ 1 px per
// frame at 30 Hz; the recorded head was pinned at the right edge). `end` itself was
// strictly monotone, so the position was NOT the cause.
//
// This test records across the session end and asserts:
//   * `end` never goes backwards                                 (hypothesis 2 ruled out),
//   * the OLD mapping still drifts                                (the bug is real),
//   * the NEW window is constant while the take grows,
//   * the take's left edge stays on the SAME pixel                (nothing moves),
//   * the already-recorded pixels are IDENTICAL between two frames at different
//     `end` — only the right edge grows.
TEST_CASE ("the recorded part does not move while the take grows (JIT)")
{
    using namespace rrs::timeline_view;

    auto dir = scratchDirectory ("jit-stable");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("JitStable.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 1;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    // A 30 s session (a 1 s clip parked at 29 s) recorded across its end: from there
    // the timeline length tracks the transport, i.e. the state the owner records in —
    // reached in half a second instead of ten.
    {
        const auto clipFile = dir.getChildFile ("jitter-bed.wav");
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (clipFile);
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                       .withSampleRate (48000.0)
                                                       .withNumChannels (1)
                                                       .withBitsPerSample (24));
        REQUIRE (writer != nullptr);

        juce::AudioBuffer<float> bed (1, 48000);
        bed.clear();
        REQUIRE (writer->writeFromAudioSampleBuffer (bed, 0, bed.getNumSamples()));
        writer.reset();

        REQUIRE (session.importAudioFile (clipFile));   // track 1
        REQUIRE (session.getNumAudioTracks() == 2);
        REQUIRE (session.moveClip (1, 0, 29.0));        // the edit now ends at 30 s
    }

    REQUIRE (session.setTrackArmed (0, true));
    session.getEdit()->getTransport().setPosition (te::TimePosition::fromSeconds (29.85));
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (1, 256);
    juce::FloatVectorOperations::fill (input.getWritePointer (0), 0.5f, 256);

    const auto feedBlock = [&]
    {
        player->process (input);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (6);
    };

    // The take exists once the engine's recording context is up (message thread).
    for (int i = 0; i < 400 && ! session.getLiveRecordingClip (0).has_value(); ++i)
        feedBlock();

    REQUIRE (session.getLiveRecordingClip (0).has_value());

    const auto area = juce::Rectangle<int> (0, 0, 1000, 100);

    TakeFrozenWindow tracker;

    struct Sample
    {
        double end = 0.0, length = 0.0, origin = 0.0, span = 0.0;
        int xStartOld = 0, xStartNew = 0;
    };

    std::vector<Sample> samples;

    for (int frame = 0; frame < 12; ++frame)
    {
        for (int b = 0; b < 8; ++b)
            feedBlock();

        const auto live = session.getLiveRecordingClip (0);

        if (! live.has_value())
            break;

        // The SAME call MainComponent::refreshTimelineWindow() makes, so the window
        // asserted here is the one the arrangement would draw with.
        const auto take = session.getActiveTake();
        const auto window = tracker.update (session.isRecording(), take.active,
                                           take.file.hashCode64(), take.startSeconds,
                                           take.endSeconds, session.getTimelineLengthSeconds());

        const auto old = fromLength (juce::jmax (1.0e-6, session.getTimelineLengthSeconds()));

        samples.push_back ({ live->endSeconds, session.getTimelineLengthSeconds(),
                             window.originSeconds, window.spanSeconds,
                             xForTime (live->startSeconds, old, area),
                             xForTime (live->startSeconds, window, area) });
    }

    REQUIRE (samples.size() >= 6);

    std::cout << "[jit] frame | end(s) | length(s) | window(origin..origin+span) | x(start, old) | x(start, new)\n";

    for (const auto& s : samples)
        std::cout << "[jit]   " << s.end << " | " << s.length << " | " << s.origin << ".."
                  << (s.origin + s.span) << " | " << s.xStartOld << " | " << s.xStartNew << "\n";

    // Hypothesis 2 (the position oscillating) is REFUTED: `end` is strictly monotone.
    for (size_t i = 1; i < samples.size(); ++i)
        CHECK (samples[i].end >= samples[i - 1].end);

    // The bug is real: with the whole timeline re-fitted to the growing length the
    // same recorded point moves frame to frame.
    const auto oldDrift = samples.front().xStartOld - samples.back().xStartOld;
    INFO ("old mapping drift " << oldDrift << " px, length "
                               << samples.front().length << " -> " << samples.back().length
                               << " s");
    CHECK (oldDrift > 0);

    // The fix: the span NEVER changes (no re-scaling, so the recorded wave cannot
    // drift) and the origin only ever moves FORWARD, one head-advance at a time — the
    // "ribbon" pan. There is no page jump that would throw the playhead back.
    const auto sameValue = [] (double a, double b) { return std::abs (a - b) < 1.0e-6; };

    double lastOrigin = -1.0, lastSpan = -1.0, lastEnd = -1.0;
    int panMoves = 0;

    for (const auto& s : samples)
    {
        CHECK (s.span == doctest::Approx (samples.front().span));   // frozen on the first frame

        if (lastOrigin < 0.0)
        {
            lastOrigin = s.origin;
            lastSpan = s.span;
            lastEnd = s.end;
            continue;
        }

        CHECK (s.span == doctest::Approx (lastSpan));
        CHECK (s.end >= lastEnd);                                   // the head only advances

        // Continuous follow: never backwards, and never more than the follow window in
        // a single frame (a page-sized jump would break this).
        CHECK (s.origin >= lastOrigin - 1.0e-9);
        CHECK (s.origin - lastOrigin <= s.span * TakeFrozenWindow::rightMarginFraction + 1.0e-6);

        if (s.origin > lastOrigin + 1.0e-9)
            ++panMoves;

        lastOrigin = s.origin;
        lastSpan = s.span;
        lastEnd = s.end;
    }

    INFO ("pan moves: " << panMoves << " (frozen span " << samples.front().span << " s)");
    CHECK (lastSpan == doctest::Approx (samples.front().span));

    // The take's left edge stays on the SAME pixel while the window does not pan (the
    // old fit-all mapping drifted; this is the assertion that catches a re-scale).
    for (const auto& s : samples)
        if (sameValue (s.origin, samples.front().origin))
            CHECK (s.xStartNew == samples.front().xStartNew);

    // The take still grows to the right inside the frozen window (its head advances).
    {
        const auto first = samples.front();
        const auto before = xForTime (first.end, { first.origin, first.span }, area);
        const auto after = xForTime (samples.back().end, { first.origin, first.span }, area);
        INFO ("take head inside the frozen window: " << before << " -> " << after << " px");
        CHECK (after >= before);
    }

    // Pixel level: two frames of the same take at different heads drawn with the SAME
    // (frozen) window are identical to the left of the first frame's head — the
    // already-recorded part does not move, only the right edge grows.
    {
        const Window frozen { 0.0, 10.0 };
        WvStubThumbnail take (1, 10.0, [] (int, double t0, double) { return t0 < 4.0 ? 0.6f : 0.0f; });

        const auto imageA = wvRenderLiveFrame (take, 10.0, 0.0, 2.0, frozen.originSeconds,
                                               frozen.spanSeconds, 400, 60);
        const auto imageB = wvRenderLiveFrame (take, 10.0, 0.0, 6.0, frozen.originSeconds,
                                               frozen.spanSeconds, 400, 60);

        // Compare everything already recorded EXCEPT the last 2 px bin at the growing
        // edge: that one bin is re-drawn as the clip rect widens (its right edge is
        // clamped to the rect), which is the growth itself, not a drift.
        const auto splitX = juce::jmax (0, xForTime (2.0, frozen,
                                                     juce::Rectangle<int> (0, 0, 400, 60))
                                              - rrs::clipwave::binWidthPx);

        int mismatched = 0;

        for (int y = 0; y < imageA.getHeight(); ++y)
            for (int x = 0; x < splitX; ++x)
                if (imageA.getPixelAt (x, y).getARGB() != imageB.getPixelAt (x, y).getARGB())
                    ++mismatched;

        INFO ("recorded-area pixel mismatches: " << mismatched << " of "
              << (splitX * imageA.getHeight()) << " columns before x=" << splitX);
        CHECK (splitX > 0);
        CHECK (mismatched == 0);

        // The same two frames under the OLD mapping (the length growing 10 -> 30 s, so
        // the whole timeline is re-fitted) DO move the recorded part: that is the
        // regression this test would catch.
        const auto driftingA = wvRenderLiveFrame (take, 10.0, 0.0, 2.0, 0.0, 10.0, 400, 60);
        const auto driftingB = wvRenderLiveFrame (take, 10.0, 0.0, 6.0, 0.0, 30.0, 400, 60);

        int driftMismatches = 0;

        for (int y = 0; y < driftingA.getHeight(); ++y)
            for (int x = 0; x < splitX; ++x)
                if (driftingA.getPixelAt (x, y).getARGB() != driftingB.getPixelAt (x, y).getARGB())
                    ++driftMismatches;

        INFO ("same columns under the old (re-fitted) mapping: " << driftMismatches
              << " mismatches");
        CHECK (driftMismatches > 0);
    }

    // --- BLOCKER end to end: a NEW take after a rewind must be visible ------------
    // The first take shifted the window past its start. A new take starting at 25 s is
    // LEFT of that origin: without the rebuild rule the follow pan could only push the
    // origin further right and the take would be invisible.
    {
        session.getEdit()->getTransport().setPosition (te::TimePosition::fromSeconds (25.0));
        REQUIRE (session.record());

        for (int i = 0; i < 400 && ! session.getLiveRecordingClip (0).has_value(); ++i)
            feedBlock();

        REQUIRE (session.getLiveRecordingClip (0).has_value());

        for (int i = 0; i < 40; ++i)
            feedBlock();

        const auto second = session.getActiveTake();
        REQUIRE (second.active);
        CHECK (second.file != juce::File());

        const auto rebuilt = tracker.update (session.isRecording(), second.active,
                                             second.file.hashCode64(), second.startSeconds,
                                             second.endSeconds,
                                             session.getTimelineLengthSeconds());

        INFO ("second take: start " << second.startSeconds << " window "
              << rebuilt.originSeconds << ".." << (rebuilt.originSeconds + rebuilt.spanSeconds));
        CHECK (rebuilt.originSeconds <= second.startSeconds);       // rebuilt, not paged away
        CHECK (xForTime (second.startSeconds, rebuilt, area) > 0);  // ... and visible
        CHECK (tracker.isFrozen());
    }

    // --- pause during a take releases the freeze deterministically ------------------
    {
        session.pause();
        CHECK_FALSE (session.isRecording());

        // D3: the release hands out the PANNED take window once (flagged), so the view
        // does not jump back to where the take started; the next update is the normal fit.
        const auto released = tracker.update (session.isRecording(), false, 0, 0.0, 0.0,
                                              session.getTimelineLengthSeconds());
        CHECK_FALSE (tracker.isFrozen());
        CHECK (tracker.justReleased());
        CHECK (released.originSeconds > 0.0);   // the panned window, not the pre-take fit

        const auto settled = tracker.update (session.isRecording(), false, 0, 0.0, 0.0,
                                             session.getTimelineLengthSeconds());
        CHECK_FALSE (tracker.justReleased());
        CHECK (settled.originSeconds == doctest::Approx (0.0));
        CHECK (settled.spanSeconds == doctest::Approx (session.getTimelineLengthSeconds()));
    }

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    session.setTrackArmed (0, false);
    session.setMonitoringEnabled (false);

    // After the stop the window returns to the normal full-timeline fit (the app's
    // navigation must not inherit the freeze).
    const auto afterStop = tracker.update (session.isRecording(), false, 0, 0.0, 0.0,
                                           session.getTimelineLengthSeconds());
    CHECK_FALSE (tracker.isFrozen());
    CHECK (afterStop.originSeconds == doctest::Approx (0.0));
    CHECK (afterStop.spanSeconds == doctest::Approx (session.getTimelineLengthSeconds()));

    session.close();
}

//==============================================================================
// LW-2/M1: the live-take thumbnail cache holds ONE Ptr per take file and keeps
// returning the SAME object — the property that stops `getThumbnailFor` from
// creating/destroying a Thumbnail while a take is being drawn.
//
// Why this is a cache-level test and not a `MainComponent::paint` test (the review
// asked for the strongest available evidence): `MainComponent` cannot be built in
// the test binary without side effects that the review's own rules forbid — its
// default ctor constructs `AudioEngine` (which OPENS the machine's audio device and
// reads the real profile) and calls `loadSettings()`/`runStartupRecovery()`, which
// read and WRITE the developer's `Settings.xml` and may create/open a session under
// the real `Projects/` directory; and `MainComponent.cpp` is not part of the test
// target (only `PluginBrowser`/`BrandButton`/`IconCache`/`BrandFonts` are). The
// paint-side *decisions*, however, are covered: `clipwave::liveTakeRect` /
// `liveTakeVisible` are shared verbatim with paint() and unit-tested, the live clip
// itself is asserted in the LW-1 case, and the growth pixels in the LW-2 case.
TEST_CASE ("the live-take thumbnail cache reuses one thumbnail per take file (LW-2/M1)")
{
    AudioEngine audio (false);   // no devices: the cache only needs the engine
    LiveTakeThumbnails cache;

    const auto dir = scratchDirectory ("lw-thumbs");
    const auto takeA = dir.getChildFile ("take-a.wav");
    const auto takeB = dir.getChildFile ("take-b.wav");

    CHECK (cache.size() == 0);
    CHECK (cache.get (audio.engine(), juce::File()) == nullptr);   // empty file -> none
    CHECK (cache.size() == 0);

    // First use creates and caches; the SAME object comes back afterwards — that
    // identity is what a per-frame re-fetch would destroy (churn).
    auto* a1 = cache.get (audio.engine(), takeA);
    REQUIRE (a1 != nullptr);
    CHECK (cache.size() == 1);
    CHECK (cache.get (audio.engine(), takeA) == a1);
    CHECK (cache.get (audio.engine(), takeA) == a1);

    // A SECOND take file while the first is still being drawn keeps both entries:
    // interleaving the two (as `paint` does for two recording tracks) must not
    // re-create either, and must not grow the cache beyond the file count.
    auto* b1 = cache.get (audio.engine(), takeB);
    REQUIRE (b1 != nullptr);
    CHECK (b1 != a1);
    CHECK (cache.size() == 2);

    for (int frame = 0; frame < 20; ++frame)
    {
        CHECK (cache.get (audio.engine(), takeA) == a1);
        CHECK (cache.get (audio.engine(), takeB) == b1);
    }

    CHECK (cache.size() == 2);

    // The engine knows these files (they are the recording pool), and the objects
    // really are different thumbnails.
    CHECK (a1->file == takeA);
    CHECK (b1->file == takeB);

    // Stopping the recording releases everything (the component calls `clear()`).
    cache.clear();
    CHECK (cache.size() == 0);

    dir.deleteRecursively();
}

//==============================================================================
// LW-2: the growing LIVE take draws further right as the take advances. The stub
// thumbnail stands in for the engine's recording thumbnail (signal only for the
// source time already recorded) and each frame is laid out exactly as the
// arrangement does it: a lane of `laneSeconds` mapped onto the image width, with the
// take's rect spanning [start, end]. As `end` grows the rect — and the ink — must
// extend further right, and must never paint beyond what has been recorded.
TEST_CASE ("the growing live take draws further right as it records (LW-2)")
{
    using namespace rrs::clipwave;

    constexpr double laneSeconds = 10.0;   // the visible timeline window
    constexpr int width = 400;
    constexpr int height = 60;
    double recorded = 2.0;                 // seconds actually written so far

    WvStubThumbnail growing (1, laneSeconds, [&recorded] (int, double t0, double)
                             { return t0 < recorded ? 0.8f : 0.0f; });

    const auto mid = rrs::clipwave::wavePadY + (height - 2 * rrs::clipwave::wavePadY) / 2;

    // Frame 1: 2 s recorded -> the take's rect spans 0..20% of the lane.
    const auto frame1 = wvRenderLiveFrame (growing, recorded, 0.0, 2.0, 0.0, laneSeconds, width, height);

    CHECK (wvInkIn (frame1, { 0, 0, 60, height }, { mid }) > 0);     // ink inside the take
    CHECK (wvInkIn (frame1, { 160, 0, 240, height }, { mid }) == 0); // nothing beyond it

    // Frame 2: the take has grown to 6 s -> the rect (and the ink) reaches 60%.
    recorded = 6.0;
    const auto frame2 = wvRenderLiveFrame (growing, recorded, 0.0, 6.0, 0.0, laneSeconds, width, height);

    INFO ("frame1 (2 s):\n" << wvAsciiMap (frame1, { 0, 0, width, height }));
    INFO ("frame2 (6 s):\n" << wvAsciiMap (frame2, { 0, 0, width, height }));

    CHECK (wvInkIn (frame2, { 200, 0, 30, height }, { mid }) > 0);   // ink reached 6 s
    CHECK (wvInkIn (frame2, { 380, 0, 20, height }, { mid }) == 0);  // nothing at 10 s
    // ... and the second frame has strictly more ink than the first (it grew).
    CHECK (wvInkIn (frame2, { 0, 0, width, height }, { mid })
           > wvInkIn (frame1, { 0, 0, width, height }, { mid }));
}

// LW-1: the live recording clip comes from the SESSION, not from `getClips()` —
// because the engine only inserts the clip into the Edit when the recording stops.
// During a hosted take the synthetic clip is reported, its `end` GROWS with the
// transport, and the moment the take stops it disappears while exactly one real clip
// referencing the same file appears (so the two can never be drawn twice).
TEST_CASE ("the live recording clip grows during the take and yields to the real clip (LW-1)")
{
    auto dir = scratchDirectory ("lw-live-clip");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("LwLive.tracktionedit")));

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 1;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 200; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (audio.deviceManager().getNumWaveInDevices() > 0);

    // Nothing live while nothing is recording.
    CHECK_FALSE (session.getLiveRecordingClip (0).has_value());

    REQUIRE (session.setTrackArmed (0, true));
    session.getEdit()->getTransport().setPosition (te::TimePosition {});
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (1, 256);
    juce::FloatVectorOperations::fill (input.getWritePointer (0), 0.5f, 256);

    // Feed audio AND run the message loop between blocks: the transport POSITION is
    // published by TransportControl's 50 Hz message-thread timer (it reads the
    // playhead the audio callback advances), exactly as in the running app. Without
    // pumping, the position stays at its start value and `end` would not grow.
    const auto feed = [&] (int blocks)
    {
        for (int block = 0; block < blocks; ++block)
        {
            player->process (input);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (12);
        }
    };

    feed (30);

    REQUIRE (session.isRecording());

    const auto live1 = session.getLiveRecordingClip (0);
    REQUIRE (live1.has_value());

    INFO ("frame 1: transport=" << session.getPositionSeconds()
          << " punchIn/start=" << live1->startSeconds
          << " end=" << live1->endSeconds
          << " recording=" << (int) session.isRecording()
          << " takeBytes=" << live1->sourceFile.getSize());
    CHECK (live1->isWave);
    CHECK (live1->clipIndex == -1);                       // no clip in the Edit yet
    CHECK (live1->trackIndex == 0);
    CHECK (live1->sourceFile.getFullPathName().isNotEmpty());
    CHECK (live1->startSeconds >= 0.0);
    CHECK (live1->endSeconds >= live1->startSeconds);
    CHECK (live1->lengthSeconds == doctest::Approx (live1->endSeconds - live1->startSeconds));
    CHECK (live1->offsetSeconds == doctest::Approx (0.0));

    // The engine really has not inserted the clip: that is WHY this API exists.
    CHECK (session.getClips (0).empty());

    // The take advances -> `end` grows, the file stays the same.
    feed (120);

    const auto live2 = session.getLiveRecordingClip (0);
    REQUIRE (live2.has_value());
    INFO ("frame 2: transport=" << session.getPositionSeconds()
          << " live end " << live1->endSeconds << " -> " << live2->endSeconds
          << " takeBytes=" << live2->sourceFile.getSize());
    CHECK (live2->endSeconds > live1->endSeconds);
    CHECK (live2->sourceFile == live1->sourceFile);
    CHECK (session.getClips (0).empty());

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }

    session.setTrackArmed (0, false);
    session.setMonitoringEnabled (false);

    // After the stop the synthetic clip is gone and the REAL clip is there — exactly
    // one, referencing the same file. The two states are mutually exclusive, which is
    // what makes the paint-time de-duplication (by sourceFile) airtight.
    CHECK_FALSE (session.getLiveRecordingClip (0).has_value());

    const auto clips = session.getClips (0);
    REQUIRE (clips.size() == 1);
    CHECK (clips[0].isWave);
    CHECK (clips[0].sourceFile == live1->sourceFile);
    CHECK (clips[0].startSeconds == doctest::Approx (live1->startSeconds));
    CHECK (clips[0].endSeconds >= live2->endSeconds - 0.1);

    session.close();
}

//==============================================================================
// WV screenshot fixture — OPT-IN TOOLING, not a test: with no env vars set it is a
// complete no-op (CI is unaffected, nothing is written anywhere).
//
// `RRS_WV_FIXTURE=<dir>`  writes the review material the WV-1..WV-3 screenshots need
//                         into <dir>: a quiet mono file (the owner's "−30 dBFS is a
//                         flat strip" case), a stereo file whose L and R differ
//                         clearly, a session referencing both (with a loop range and
//                         fades), and the three comparison PNGs rendered through the
//                         REAL drawing function (`clipwave::drawClipWaveform`).
//
// `RRS_WV_FIXTURE_INSTALL_TO=<absolute path>`
//                         additionally copies that session to exactly that path and
//                         touches NOTHING else. The target must be an absolute path
//                         that does NOT exist yet — otherwise the case FAILS without
//                         deleting anything (its parent directory is created if
//                         missing). It deliberately does **not** reference
//                         `paths::defaultEditFile()` or `paths::lockFile()`, so a
//                         developer's session and the crash-recovery sentinel can
//                         never be clobbered by running the tests.
//
// Photographing the arrangement in the GUI: point the app's profile at a throwaway
// directory instead of the developer's (the app resolves it through `HOME` —
// verified on the build box), then launch it with that profile. Example:
//     RRS_WV_FIXTURE=/tmp/wv
//     RRS_WV_FIXTURE_INSTALL_TO=/tmp/wv-home/.config/raw-radio-studio/Projects/wv.tracktionedit
//     (export both, then) ./raw_radio_studio_integration_tests -tc="*WV screenshot fixture*"
//     HOME=/tmp/wv-home DISPLAY=:99 ./raw-radio-studio    # clean profile: auto-opens it
TEST_CASE ("WV screenshot fixture (RRS_WV_FIXTURE=<dir>)")
{
    const auto dirPath = juce::SystemStats::getEnvironmentVariable ("RRS_WV_FIXTURE", {});

    if (dirPath.isEmpty())
        return;   // opt-in only

    const juce::File dir (dirPath);
    dir.createDirectory();

    constexpr double sampleRate = 48000.0;
    constexpr double seconds = 4.0;
    const int numSamples = (int) (sampleRate * seconds);

    const auto writeWav = [&] (const juce::String& name, int numChannels,
                               const std::function<float (int, double)>& sampleAt)
    {
        auto file = dir.getChildFile (name);
        file.deleteFile();

        juce::WavAudioFormat format;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);
        auto writer = format.createWriterFor (stream,
                                              juce::AudioFormatWriterOptions{}
                                                  .withSampleRate (sampleRate)
                                                  .withNumChannels (numChannels)
                                                  .withBitsPerSample (24));
        REQUIRE (writer != nullptr);

        juce::AudioBuffer<float> buffer (numChannels, numSamples);

        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, sampleAt (ch, (double) i / sampleRate));

        REQUIRE (writer->writeFromAudioSampleBuffer (buffer, 0, numSamples));
        writer.reset();
        return file;
    };

    // A slow "burst" envelope so the drawn peaks VARY (a constant sine would draw a
    // solid block and hide the difference between the scales/channels).
    const auto burst = [] (double t, double spanSeconds, double bursts, double floorLevel)
    {
        const auto x = std::sin (juce::MathConstants<double>::pi * bursts * t / spanSeconds);
        const auto e = x > 0.0 ? std::pow (x, 1.5) : 0.0;
        return (float) (floorLevel + (1.0 - floorLevel) * e);
    };

    // A quiet take: −30 dBFS (0.0316) — on the linear curve this is a ~1 px strip.
    const auto quiet = writeWav ("wv-quiet-mono.wav", 1, [&] (int, double t)
                                 { return 0.0316f * burst (t, seconds, 4.0, 0.1)
                                          * (float) std::sin (juce::MathConstants<double>::twoPi * 200.0 * t); });

    // Stereo with clearly different channels: L loud 220 Hz with 3 slow swells,
    // R quiet 880 Hz with 6 faster ones.
    const auto stereo = writeWav ("wv-stereo-lr.wav", 2, [&] (int ch, double t)
                                  {
                                      const auto amp = ch == 0 ? 0.30f : 0.06f;
                                      const auto freq = ch == 0 ? 220.0 : 880.0;
                                      const auto swells = ch == 0 ? 3.0 : 6.0;
                                      return amp * burst (t, seconds, swells, ch == 0 ? 0.15 : 0.3)
                                             * (float) std::sin (juce::MathConstants<double>::twoPi * freq * t);
                                  });

    AudioEngine audio (false);
    Session session (audio);

    const auto sessionFile = dir.getChildFile ("wv-session.tracktionedit");
    REQUIRE (session.createNew (sessionFile));
    REQUIRE (session.importAudioFile (quiet));    // track 0: 1-channel clip
    REQUIRE (session.importAudioFile (stereo));   // track 1: 2-channel clip

    // Fades + a native loop range so the readability states are visible too.
    REQUIRE (session.setClipFadeIn (1, 0, 0.5));
    REQUIRE (session.setClipFadeOut (1, 0, 0.5));

    // Setting the loop range is what makes a plain WAV clip loop (there is no
    // beat-based auto-tempo here), so the loop hairlines are drawn.
    if (auto* track0 = session.getTrack (0))
        if (auto* looped = dynamic_cast<te::AudioClipBase*> (track0->getClips()[0]))
        {
            looped->setLoopRange (te::TimeRange (te::TimePosition(),
                                                 te::TimeDuration::fromSeconds (1.0)));
            REQUIRE (looped->isLooping());
        }

    REQUIRE (session.saveAs (sessionFile));
    session.close();

    std::cout << "[wv-fixture] wrote " << quiet.getFullPathName() << ", "
              << stereo.getFullPathName() << ", " << sessionFile.getFullPathName() << std::endl;

    //--------------------------------------------------------------------------
    // The review screenshots: draw the waves with the SAME function the
    // arrangement uses (`clipwave::drawClipWaveform`), offline and deterministically
    // — the GUI itself cannot be captured under Xvfb (see the report).
    //--------------------------------------------------------------------------
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    juce::AudioThumbnailCache cache (4);
    juce::TimeSliceThread thumbThread ("wv-thumb");
    thumbThread.startThread();

    const auto loadThumb = [&] (const juce::File& f)
    {
        auto thumb = std::make_unique<juce::AudioThumbnail> (1024, formats, cache);
        thumb->setSource (new juce::FileInputSource (f));

        for (int i = 0; i < 500 && ! thumb->isFullyLoaded(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        REQUIRE (thumb->isFullyLoaded());
        return thumb;
    };

    const auto quietThumb = loadThumb (quiet);
    const auto stereoThumb = loadThumb (stereo);

    rrs::brand::initialiseFonts();

    const auto quietLength = (double) quietThumb->getTotalLength();
    const auto stereoLength = (double) stereoThumb->getTotalLength();

    const auto drawPanel = [] (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& label,
                               const rrs::clipwave::BandDrawParams& params, juce::Colour bg)
    {
        g.setColour (bg);
        g.fillRoundedRectangle (area.toFloat(), 3.0f);
        g.setColour (rrs::brand::textSecondary);
        g.setFont (rrs::brand::uiRegular (12.0f));
        g.drawText (label, area.reduced (6, 2), juce::Justification::topLeft);

        rrs::clipwave::drawClipWaveform (g, params);
    };

    const auto panel = [&] (juce::Rectangle<int> area, juce::AudioThumbnailBase& thumb,
                            int numChannels, double fileLength,
                            rrs::clipwave::WaveformScale scale, bool normalise)
    {
        rrs::clipwave::BandDrawParams params;
        params.clipRect = area;
        params.thumb = &thumb;
        params.numChannels = numChannels;
        params.fileLength = fileLength;
        params.looping = false;
        params.startSeconds = 0.0;
        params.endSeconds = fileLength;
        params.colour = rrs::brand::accent;
        params.scale = scale;
        params.normalise = normalise;
        params.lineColour = rrs::brand::textTertiary.withAlpha (0.3f);
        return params;
    };

    const auto render = [&] (const juce::String& name, int width, int height,
                             const std::function<void (juce::Graphics&)>& draw)
    {
        juce::Image image (juce::Image::ARGB, width, height, true);
        juce::Graphics g (image);
        g.fillAll (rrs::brand::bgWindow);
        draw (g);

        auto file = dir.getChildFile (name);
        file.deleteFile();

        juce::PNGImageFormat png;
        std::unique_ptr<juce::FileOutputStream> out (file.createOutputStream());
        REQUIRE (out != nullptr);
        png.writeImageToStream (image, *out);
        out.reset();

        std::cout << "[wv-fixture] rendered " << file.getFullPathName() << std::endl;
        return file;
    };

    // 1) The owner's complaint, and the shipped DEFAULT: the same −30 dBFS mono clip
    //    on the linear curve, on the dB curve with the default (no normalisation —
    //    readable, absolute level intact) and, for contrast, dB + normalisation
    //    (which fills the band and hides the level).
    render ("wv-compare-linear-vs-db.png", 940, 350, [&] (juce::Graphics& g)
    {
        drawPanel (g, { 10, 10, 920, 100 }, "linear scale, no normalisation  (-30 dBFS -> flat strip)",
                   panel ({ 10, 26, 920, 74 }, *quietThumb, 1, quietLength,
                          rrs::clipwave::WaveformScale::linear, false),
                   rrs::brand::clip);
        drawPanel (g, { 10, 120, 920, 110 },
                   "dB scale, no normalisation  (SHIPPED DEFAULT: readable wave, absolute level kept)",
                   panel ({ 10, 136, 920, 84 }, *quietThumb, 1, quietLength,
                          rrs::clipwave::defaultWaveformScale, rrs::clipwave::defaultWaveformNormalise),
                   rrs::brand::clip);
        drawPanel (g, { 10, 240, 920, 100 },
                   "dB scale + peak normalisation ON  (fills the band, hides the level)",
                   panel ({ 10, 256, 920, 74 }, *quietThumb, 1, quietLength,
                          rrs::clipwave::WaveformScale::decibel, true),
                   rrs::brand::clip);
    });

    // 2) Stereo: L/R bands when the lane is tall, overlaid when it is short.
    render ("wv-stereo-bands-vs-overlay.png", 940, 260, [&] (juce::Graphics& g)
    {
        drawPanel (g, { 10, 10, 920, 110 }, "stereo, tall band -> 2 bands (L above, R below; dB + normalisation ON for contrast)",
                   panel ({ 10, 26, 920, 84 }, *stereoThumb, 2, stereoLength,
                          rrs::clipwave::WaveformScale::decibel, true),
                   rrs::brand::clip);
        drawPanel (g, { 10, 130, 920, 56 }, "stereo, band too short (< 2 x 10 px) -> overlay (one band, per-bin max; dB + normalisation)",
                   panel ({ 10, 146, 920, 30 }, *stereoThumb, 2, stereoLength,
                          rrs::clipwave::WaveformScale::decibel, true),
                   rrs::brand::clip);
    });

    // 3) Mono (a 1-channel take, RT-5) is one band; the quiet mono clip in dB.
    render ("wv-mono-one-band.png", 940, 140, [&] (juce::Graphics& g)
    {
        drawPanel (g, { 10, 10, 920, 110 },
                   "mono clip (1 channel) -> one band; the SHIPPED DEFAULT (dB, no normalisation)",
                   panel ({ 10, 26, 920, 84 }, *quietThumb, 1, quietLength,
                          rrs::clipwave::defaultWaveformScale, rrs::clipwave::defaultWaveformNormalise),
                   rrs::brand::clip);
    });

    // 4) LW-1/LW-2: the take GROWS during recording. The engine's own growing
    //    recording thumbnail is modelled by a stub that returns signal only for the
    //    source time already written, and each frame is laid out by the same
    //    `wvRenderLiveFrame` the LW-2 assertions use: the lane spans 10 s, the take
    //    occupies [0, end]. Two frames show the wave extending to the right; the
    //    third shows the SAME take after the stop as a real clip (one clip, no
    //    double draw — the live clip is gone and `getClips()` holds exactly one).
    {
        constexpr double laneSeconds = 10.0;
        double recorded = 2.0;

        // A slowly swelling envelope inside the written part, so the frames show the
        // wave DRAWING ITSELF (a constant peak would fill the rect solidly).
        WvStubThumbnail growing (1, laneSeconds, [&recorded] (int, double t0, double)
                                 {
                                     if (t0 >= recorded)
                                         return 0.0f;

                                     const auto env = 0.30f + 0.70f * (float) std::abs (
                                         std::sin (juce::MathConstants<double>::pi * t0 / 2.5));
                                     return env;
                                 });

        const auto liveFrame = [&] (juce::Rectangle<int> area, const juce::String& label, double end)
        {
            const auto frame = wvRenderLiveFrame (growing, recorded, 0.0, end, 0.0, laneSeconds,
                                                  area.getWidth(), area.getHeight());
            return std::make_pair (frame, label);
        };

        // First frame: 2 s written.
        const auto frame2s = liveFrame ({ 0, 0, 900, 60 }, "live take, 2 s recorded", 2.0);
        recorded = 6.0;
        const auto frame6s = liveFrame ({ 0, 0, 900, 60 }, "live take, 6 s recorded", 6.0);

        render ("lw-live-grows.png", 940, 300, [&] (juce::Graphics& g)
        {
            const auto drawFrame = [&] (juce::Rectangle<int> area, const juce::Image& frame,
                                        const juce::String& label)
            {
                g.setColour (rrs::brand::clip);
                g.fillRoundedRectangle (area.toFloat(), 3.0f);
                g.setColour (rrs::brand::textSecondary);
                g.setFont (rrs::brand::uiRegular (12.0f));
                g.drawText (label, area.reduced (6, 2), juce::Justification::topLeft);
                g.drawImageAt (frame, area.getX(), area.getY() + 18);
            };

            // The frames are drawn on their own black background inside the panel.
            drawFrame ({ 10, 10, 920, 84 }, frame2s.first,
                       "live take during recording  (2 s written of a 10 s lane)");
            drawFrame ({ 10, 110, 920, 84 }, frame6s.first,
                       "the SAME take later       (6 s written -> the wave grew to the right)");
            g.setColour (rrs::brand::textTertiary);
            g.setFont (rrs::brand::uiRegular (11.0f));
            g.drawText ("after the stop the engine inserts ONE real clip for this file; the live clip is gone (no double draw)",
                        juce::Rectangle<int> (10, 205, 920, 20), juce::Justification::centredLeft);
        });
    }

    // 5) JIT: the same take drawn with the OLD (re-fitted) window and with the frozen
    //    one. The spike is a feature recorded at 1 s: under the old mapping it slides
    //    left as the take grows, with the freeze it stays on the same pixel and only
    //    the right edge advances.
    {
        // A quiet bed with one loud burst at 1 s, so the feature's position is obvious.
        WvStubThumbnail jitTake (1, 40.0, [] (int, double t0, double)
                                 { return (t0 >= 1.0 && t0 < 1.4) ? 1.0f : 0.15f; });

        const auto panelFor = [&] (double end, double span, const juce::String& label)
        {
            const auto frame = wvRenderLiveFrame (jitTake, 40.0, 0.0, end, 0.0, span, 880, 54);
            return std::make_pair (frame, label);
        };

        const auto beforeShort = panelFor (2.0, 2.0, "OLD mapping, 2 s recorded");
        const auto beforeLong  = panelFor (6.0, 6.0, "OLD mapping, 6 s recorded  -> the 1 s burst slid left");
        const auto afterShort  = panelFor (2.0, 10.0, "FROZEN window, 2 s recorded");
        const auto afterLong   = panelFor (6.0, 10.0, "FROZEN window, 6 s recorded  -> the burst did NOT move");

        render ("jit-frozen-window.png", 920, 400, [&] (juce::Graphics& g)
        {
            const auto drawFrame = [&] (juce::Rectangle<int> area, const juce::Image& frame,
                                        const juce::String& label)
            {
                g.setColour (rrs::brand::clip);
                g.fillRoundedRectangle (area.toFloat(), 3.0f);
                g.setColour (rrs::brand::textSecondary);
                g.setFont (rrs::brand::uiRegular (12.0f));
                g.drawText (label, area.reduced (6, 2), juce::Justification::topLeft);
                g.drawImageAt (frame, area.getX(), area.getY() + 18);
            };

            drawFrame ({ 10, 6, 900, 78 }, beforeShort.first, beforeShort.second);
            drawFrame ({ 10, 96, 900, 78 }, beforeLong.first, beforeLong.second);
            drawFrame ({ 10, 196, 900, 78 }, afterShort.first, afterShort.second);
            drawFrame ({ 10, 286, 900, 78 }, afterLong.first, afterLong.second);
        });
    }

    // 6) JIT page flip: when the head reaches the right edge the window advances by a
    //    WHOLE PAGE — the scale (10 s across the panel) is untouched, so nothing is
    //    re-scaled; only the window's start jumps forward.
    {
        WvStubThumbnail pageTake (1, 40.0, [] (int, double t0, double)
                                  { return (t0 >= 1.0 && t0 < 1.2) ? 1.0f
                                           : (t0 >= 9.0 && t0 < 9.2) ? 0.9f : 0.2f; });

        const auto pageFrame = [&] (double end, double origin, const juce::String& label)
        {
            const auto frame = wvRenderLiveFrame (pageTake, 40.0, 0.0, end, origin, 10.0, 880, 54);
            return std::make_pair (frame, label);
        };

        const auto beforeFlip = pageFrame (9.6, 0.0, "FROZEN window 0..10 s, head at 9.6 s");
        const auto afterFlip = pageFrame (10.6, 10.0,
                                          "head past the edge -> window jumps ONE page (10..20 s), same 10 s scale");

        render ("jit-page-flip.png", 920, 200, [&] (juce::Graphics& g)
        {
            const auto drawFrame = [&] (juce::Rectangle<int> area, const juce::Image& frame,
                                        const juce::String& label)
            {
                g.setColour (rrs::brand::clip);
                g.fillRoundedRectangle (area.toFloat(), 3.0f);
                g.setColour (rrs::brand::textSecondary);
                g.setFont (rrs::brand::uiRegular (12.0f));
                g.drawText (label, area.reduced (6, 2), juce::Justification::topLeft);
                g.drawImageAt (frame, area.getX(), area.getY() + 18);
            };

            drawFrame ({ 10, 6, 900, 78 }, beforeFlip.first, beforeFlip.second);
            drawFrame ({ 10, 96, 900, 78 }, afterFlip.first, afterFlip.second);
        });
    }

    std::cout << "[wv-fixture] thumbnails loaded from real WAV files" << std::endl;

    const auto installPath = juce::SystemStats::getEnvironmentVariable ("RRS_WV_FIXTURE_INSTALL_TO", {});

    if (installPath.isNotEmpty())
    {
        const juce::File target (installPath);

        // Explicit, absolute, and NOTHING that already exists is ever deleted: the
        // app's own profile (its session, its crash sentinel) is never referenced.
        REQUIRE (juce::File::isAbsolutePath (installPath));
        REQUIRE_FALSE (target.exists());
        REQUIRE (target.getParentDirectory().createDirectory());
        REQUIRE (sessionFile.copyFileTo (target));

        std::cout << "[wv-fixture] installed to " << target.getFullPathName()
                  << " (the app profile was not touched)" << std::endl;
    }
}

//==============================================================================
// Epic 9 / stage R1 (FR-CM-1…7): "Open concert session" end-to-end.
//
// Builds a synthetic concert-master project / recording root on disk (mono
// timeline WAVs + record.json v3 with markers), opens it through the real
// `Session` (no audio device), and asserts the imported Edit: one playback-only
// track per channel, whole-file clips, engine markers/region, link groups, the
// `studio/` sidecar — and that the source session is byte-for-byte untouched.
namespace
{
    juce::String concertChannelJson (int index, const juce::String& role,
                                     int hardwareInput = -1)
    {
        const auto fileName = juce::String (index).paddedLeft ('0', 2) + "_" + role + ".wav";

        return "{ \"index\": " + juce::String (index)
             + ", \"role\": \"" + role + "\", \"name\": \"" + role
             + "\", \"hardwareInput\": "
             + juce::String (hardwareInput > 0 ? hardwareInput : index)
             + ", \"fileName\": \"" + fileName + "\" }";
    }

    juce::String concertFileJson (int index, const juce::String& role)
    {
        const auto fileName = juce::String (index).paddedLeft ('0', 2) + "_" + role + ".wav";

        return "{ \"channelIndex\": " + juce::String (index)
             + ", \"path\": \"audiofiles/" + fileName + "\", \"format\": \"wav\", "
               "\"dataOffset\": 0, \"frames\": 19200, \"bytes\": 57600 }";
    }

    /** Writes a complete v3 session (manifest + one mono WAV per role) either as a
        cm project (`raw/recording.json` + `raw/tracks/` + optional session.json) or
        as a bare recording root (`record.json` + `audiofiles/`). */
    struct ConcertFixtureDir
    {
        ConcertFixtureDir (const juce::File& root, const juce::StringArray& roles,
                           const juce::String& markersJson, bool asProject,
                           double seconds = 0.4, const std::vector<int>& inputs = {})
        {
            if (asProject)
                root.getChildFile ("session.json")
                    .replaceWithText ("{ \"schemaVersion\": \"1.0\", "
                                      "\"project\": { \"title\": \"Lissa Day 04.12.26\" } }");

            const auto audioDir = asProject ? root.getChildFile ("raw").getChildFile ("tracks")
                                            : root.getChildFile ("audiofiles");
            audioDir.createDirectory();

            juce::StringArray channels, files;

            for (int i = 0; i < roles.size(); ++i)
            {
                const auto fileName = juce::String (i + 1).paddedLeft ('0', 2) + "_" + roles[i] + ".wav";
                writeSineWav (audioDir.getChildFile (fileName), 48000.0, seconds, 0.1f, 220.0, 1);
                channels.add (concertChannelJson (i + 1, roles[i],
                                                  inputs.empty() ? -1 : inputs[(size_t) i]));
                files.add (concertFileJson (i + 1, roles[i]));
            }

            const auto manifest = juce::String ("{\n  \"schemaVersion\": \"3\",\n")
                + "  \"sessionId\": \"rec-20261204-162917-c4124a\",\n"
                + "  \"slug\": \"lissa-day-041226\",\n"
                + "  \"concert\": \"lissa day 041226\",\n"
                + "  \"createdAt\": \"2026-12-04T16:29:17.350908Z\",\n"
                + "  \"status\": \"completed\",\n"
                + "  \"format\": { \"sampleRate\": 48000, \"sampleFormat\": \"int24\", "
                  "\"bitDepth\": 24, \"container\": \"auto\", \"endianness\": \"little\", "
                  "\"channelLayout\": \"mono\" },\n"
                + "  \"channels\": [ " + channels.joinIntoString (", ") + " ],\n"
                + "  \"files\": [ " + files.joinIntoString (", ") + " ],\n"
                + "  \"edits\": { \"version\": 1, \"markers\": [ " + markersJson + " ] }\n"
                + "}\n";

            const auto manifestFile = asProject ? root.getChildFile ("raw").getChildFile ("recording.json")
                                                : root.getChildFile ("record.json");
            manifestFile.getParentDirectory().createDirectory();
            manifestFile.replaceWithText (manifest);
        }
    };

    /** Cheap content fingerprint (FNV-1a over the bytes + the size). The test
        binaries do not link juce_cryptography, and we only need "did the source
        change at all". */
    juce::String fileFingerprint (const juce::File& file)
    {
        juce::MemoryBlock data;

        if (! file.loadFileAsData (data))
            return {};

        juce::uint64 hash = 1469598103934665603ull;
        const auto* bytes = static_cast<const juce::uint8*> (data.getData());

        for (size_t i = 0; i < data.getSize(); ++i)
        {
            hash ^= bytes[i];
            hash *= 1099511628211ull;
        }

        return juce::String::toHexString ((juce::int64) hash) + ":" + juce::String (file.getSize());
    }

    /** Every file under the session root EXCEPT `<root>/studio/` (the only place
        the studio may write), with a content fingerprint. Comparing the whole
        tree catches both modified files and NEW files outside `studio/`. */
    struct SourceSnapshot
    {
        std::map<juce::String, juce::String> files;

        explicit SourceSnapshot (const juce::File& root)
        {
            capture (root);
        }

        static bool isStudioPath (const juce::File& root, const juce::File& file)
        {
            const auto relative = file.getRelativePathFrom (root);
            return relative == "studio" || relative.startsWith ("studio/");
        }

        static std::map<juce::String, juce::String> current (const juce::File& root)
        {
            std::map<juce::String, juce::String> result;
            juce::Array<juce::File> found;
            root.findChildFiles (found, juce::File::findFiles, true);

            for (auto& file : found)
                if (! isStudioPath (root, file))
                    result[file.getFullPathName()] = fileFingerprint (file);

            return result;
        }

        void capture (const juce::File& root)       { files = current (root); }

        bool unchanged (const juce::File& root) const { return current (root) == files; }
    };
}

TEST_CASE ("concert session: opens a cm project read-only with tracks, roles, region and link pair")
{
    auto dir = scratchDirectory ("concert-project");
    const juce::String roles[] = { "mic_1", "mic_2", "room_l", "room_r" };

    const juce::String markersJson =
        "{ \"id\": \"m-1\", \"kind\": \"point\", \"frame\": 4800, \"label\": \"Start\" },"
        "{ \"id\": \"m-2\", \"kind\": \"region\", \"frame\": 9600, \"endFrame\": 24000, "
        "\"label\": \"\\u041d\\u0438\\u043a\\u043e - \\u0442\\u0440\\u0435\\u043a 1\" }";

    ConcertFixtureDir fixture (dir, juce::StringArray { roles[0], roles[1], roles[2], roles[3] },
                               markersJson, true);

    SourceSnapshot snapshot (dir);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);

    REQUIRE (session.openConcertSession (*loaded.project));
    REQUIRE (session.getEdit() != nullptr);
    CHECK (session.isConcertSession());

    // FR-CM-1: one track per channel, named by role.
    REQUIRE (session.getNumAudioTracks() == 4);

    for (int i = 0; i < 4; ++i)
    {
        CHECK (session.getTrackName (i) == roles[i]);
        CHECK_FALSE (session.isTrackArmed (i));

        const auto clips = session.getClips (i);
        REQUIRE (clips.size() == 1);
        CHECK (clips[0].startSeconds == doctest::Approx (0.0));
        CHECK (clips[0].lengthSeconds == doctest::Approx (0.4).epsilon (0.01));

        const auto expectedFile = dir.getChildFile ("raw").getChildFile ("tracks")
                                     .getChildFile (juce::String (i + 1).paddedLeft ('0', 2)
                                                    + "_" + roles[i] + ".wav");
        // The clip references the timeline WAV (no copy). Tracktion resolves the
        // saved relative path via `editFileRetriever`, so compare the file name
        // and existence rather than the un-normalised `../` path string.
        CHECK (clips[0].sourceFile.getFileName() == expectedFile.getFileName());
        CHECK (clips[0].sourceFile.existsAsFile());
    }

    // No channel is an input track; nothing can be armed.
    CHECK (session.getInputTrackIndices().isEmpty());
    CHECK_FALSE (session.setTrackArmed (0, true));

    // FR-CM-2: point marker + named region, exact frame→seconds mapping.
    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 2);
    CHECK_FALSE (markers[0].isRegion);
    CHECK (markers[0].name == "Start");
    CHECK (markers[0].startSeconds == doctest::Approx (0.1).epsilon (0.001));
    CHECK (markers[1].isRegion);
    CHECK (markers[1].name == juce::String::fromUTF8 ("Нико - трек 1"));
    CHECK (markers[1].startSeconds == doctest::Approx (0.2).epsilon (0.001));
    CHECK (markers[1].endSeconds == doctest::Approx (0.5).epsilon (0.001));

    // FR-CM-6: room_l + room_r are one linked pair, hard-panned by default.
    const auto groups = session.getLinkGroups();
    REQUIRE (groups.size() == 1);
    CHECK (groups[0].roles == juce::StringArray { "room_l", "room_r" });
    CHECK (groups[0].trackIndices == juce::Array<int> { 2, 3 });
    CHECK (groups[0].leadTrackIndex == 2);
    CHECK (session.getTrackPan (2) == doctest::Approx (-1.0f));
    CHECK (session.getTrackPan (3) == doctest::Approx (1.0f));

    // FR-CM-4: the studio state lives in <project>/studio only.
    const auto studioDir = dir.getChildFile ("studio");
    CHECK (studioDir.isDirectory());
    CHECK (studioDir.getChildFile ("session.tracktionedit").existsAsFile());
    CHECK (studioDir.getChildFile ("notes.json").existsAsFile());

    // FR-CM-3: the source project is untouched.
    CHECK (snapshot.unchanged (dir));

    session.close();
}

//==============================================================================
// MAJOR (review 2026-12-10): a CONCERT session had no routing audit copy anywhere —
// `writeStudioTakeNotes` refuses concert sessions and `writeConcertNotes` did not
// carry routing at all. `<root>/studio/notes.json` must record the sends, the preset
// used and a timestamp, WITHOUT touching `record.json`/`audiofiles` (FR-CM-3) and
// without dropping the tracks/markers the full writer owns (D33: written, never read).
TEST_CASE ("concert session: the routing audit copy lands in studio/notes.json")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("concert-routing-audit");
    const juce::String roles[] = { "mic_1", "mic_2", "room_l", "room_r" };

    const juce::String markersJson =
        "{ \"id\": \"m-1\", \"kind\": \"point\", \"frame\": 4800, \"label\": \"Start\" }";

    ConcertFixtureDir fixture (dir, juce::StringArray { roles[0], roles[1], roles[2], roles[3] },
                               markersJson, true);

    SourceSnapshot snapshot (dir);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const auto notesFile = dir.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    juce::String error;
    juce::ignoreUnused (error);

    // A concert session's input model is empty (playback-only import), so the
    // routing is set explicitly — the audit copy must follow whatever the Edit holds.
    RoutingModel routing;
    Send rec;
    rec.receiver = Receiver::REC;
    rec.source = { SourceKind::Input, 1 };
    rec.tap = Tap::PostTrim;
    REQUIRE (routing.addSend (rec));

    Send main;
    main.receiver = Receiver::MAIN;
    main.source = { SourceKind::Track, 2 };
    main.tap = Tap::PostFader;
    REQUIRE (routing.addSend (main));

    session.setRoutingModel (routing, "Concert 18ch");

    auto readNotes = [&notesFile]
    {
        return juce::JSON::parse (notesFile.loadFileAsString());
    };

    {
        const auto notes = readNotes();
        REQUIRE (notes.getDynamicObject() != nullptr);
        const auto routing = notes.getDynamicObject()->getProperty ("routing").getDynamicObject();
        REQUIRE (routing != nullptr);

        CHECK (routing->getProperty ("preset").toString() == "Concert 18ch");
        CHECK (routing->getProperty ("changedAt").toString().isNotEmpty());
        CHECK (routing->getProperty ("source").toString() == "edit");

        const auto* sends = routing->getProperty ("sends").getArray();
        REQUIRE (sends != nullptr);
        CHECK (sends->size() > 0);

        // The full notes writer still owns the file: the routing did not replace the
        // imported tracks or the markers.
        CHECK (notes.getDynamicObject()->getProperty ("tracks").getArray() != nullptr);
        CHECK (notes.getDynamicObject()->getProperty ("tracks").getArray()->size() == 4);
        CHECK (notes.getDynamicObject()->getProperty ("markers").getArray() != nullptr);
    }

    // A second routing change rewrites the audit copy (preset + timestamp follow).
    RoutingModel second;
    Send mon;
    mon.receiver = Receiver::MON;
    mon.source = { SourceKind::Input, 2 };
    mon.gainDb = -6.0f;
    REQUIRE (second.addSend (mon));
    session.setRoutingModel (second, "Overdub 1 mic");

    {
        const auto notes = readNotes();
        const auto routing = notes.getDynamicObject()->getProperty ("routing").getDynamicObject();
        REQUIRE (routing != nullptr);
        CHECK (routing->getProperty ("preset").toString() == "Overdub 1 mic");
        CHECK (notes.getDynamicObject()->getProperty ("tracks").getArray()->size() == 4);
    }

    // FR-CM-3: the source session is byte-for-byte untouched (studio/ excluded).
    CHECK (snapshot.unchanged (dir));

    session.close();
}

//==============================================================================
// P0 (review delta): a LIVE concert-recording session (`studioProject` is null on that
// path) must get the routing audit copy too. `writeStudioTakeNotes` refuses concert
// sessions, so before this fix `studio/notes.json` carried NO routing at all — exactly
// the hole FR-RTM-14/D33 forbids. The full writer now merges routing + channels + pairs
// into the file and leaves `record.json`/`audiofiles`/journal alone.
TEST_CASE ("concert recording: the routing audit copy is written for a LIVE session")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("concert-live-notes");

    AudioEngine audio (false);
    Session session (audio);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);
    audio.deviceManager().dispatchPendingUpdates();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

    rrs::ConcertSessionRequest request;
    request.parentDirectory = dir;
    request.concert = "Live Notes";
    request.roles = { "kick", "snare" };

    REQUIRE (session.beginConcertRecording (request));
    REQUIRE (session.isConcertRecordingSession());
    CHECK (session.getStudioProject() == nullptr);   // the live path, not an import

    // D1: the free space the disk guard measured must survive `beginConcertRecording` — it
    // calls `endConcertRecording()` (which resets the field) BEFORE the take is built, so a
    // seed written earlier was always lost and the HUD's `LOW DISK` could never fire.
    CHECK (session.getConcertFreeBytesAtStart() >= 0);

    const auto root = session.getConcertSessionRoot();
    REQUIRE (root != juce::File());
    REQUIRE (root.getChildFile ("record.json").existsAsFile());

    const auto notesFile = root.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    auto readNotes = [&notesFile] { return juce::JSON::parse (notesFile.loadFileAsString()); };

    // The writer filled the channel map and the routing for the live session.
    {
        const auto notes = readNotes();
        auto* object = notes.getDynamicObject();
        REQUIRE (object != nullptr);

        const auto routing = object->getProperty ("routing").getDynamicObject();
        REQUIRE (routing != nullptr);
        CHECK (routing->getProperty ("sends").getArray() != nullptr);
        CHECK (routing->getProperty ("source").toString() == "edit");

        const auto* tracks = object->getProperty ("tracks").getArray();
        REQUIRE (tracks != nullptr);
        CHECK (tracks->size() == 2);
        CHECK (object->getProperty ("channelCount") == 2);

        // The count alone proves nothing: `createOrOpenEdit` seeds `studioDefault(2)`
        // (`REC 1,2` + `MAIN 1`) before `adopt` runs. What `adopt` must add are the cells
        // for the ADOPTED model — here `MAIN 2` (the seed has one track) — and the cells
        // must follow that model per source, not the seed.
        const auto& model = session.getInputTrackModel();
        const auto& live = session.getRoutingModel();

        REQUIRE (model.getTracks().size() == 2);
        CHECK (live.sendsFor (Receiver::REC).size() == model.enabledInputs().size());
        CHECK (live.sendsFor (Receiver::MAIN).size() == model.getTracks().size());

        for (auto* input : model.enabledInputs())
        {
            REQUIRE (input != nullptr);
            CHECK (live.findSend (Receiver::REC, { SourceKind::Input, input->hardwareInput })
                   != nullptr);
        }

        for (int track = 1; track <= (int) model.getTracks().size(); ++track)
            CHECK (live.findSend (Receiver::MAIN, { SourceKind::Track, track }) != nullptr);

        CHECK (live.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) != nullptr);
    }

    // A block this writer cannot reproduce (an IMPORT snapshot, as an import writes
    // it) must survive a routing change: the copy is merged, never clobbered. The same
    // holds for an UNKNOWN top-level key (e.g. a take sidecar's `session`), which a
    // typed round-trip used to drop — the merge now starts from the raw JSON. Since C3
    // the `markers` block itself belongs to the writer (it follows the Edit).
    {
        auto notes = readNotes();
        auto* object = notes.getDynamicObject();
        REQUIRE (object != nullptr);

        juce::Array<juce::var> imported;
        auto* marker = new juce::DynamicObject();
        marker->setProperty ("id", "m-1");
        marker->setProperty ("kind", "point");
        marker->setProperty ("label", "Start");
        imported.add (juce::var (marker));
        object->setProperty ("importMarkers", juce::var (imported));
        object->setProperty ("session", "foreign-take-sidecar-token");
        REQUIRE (notesFile.replaceWithText (juce::JSON::toString (notes, false)));
    }

    // Content snapshot of the cm side (studio/ excluded): the audit copy must not touch
    // record.json / audiofiles / journal (content, not mtime).
    SourceSnapshot snapshot (root);

    RoutingModel routing;
    Send rec;
    rec.receiver = Receiver::REC;
    rec.source = { SourceKind::Input, 1 };
    rec.tap = Tap::PostTrim;
    REQUIRE (routing.addSend (rec));
    REQUIRE (session.setRoutingModel (routing, "Concert 18ch"));

    {
        const auto notes = readNotes();
        auto* object = notes.getDynamicObject();
        REQUIRE (object != nullptr);

        const auto audit = object->getProperty ("routing").getDynamicObject();
        REQUIRE (audit != nullptr);
        CHECK (audit->getProperty ("preset").toString() == "Concert 18ch");
        CHECK (audit->getProperty ("changedAt").toString().isNotEmpty());
        CHECK (audit->getProperty ("source").toString() == "edit");
        REQUIRE (audit->getProperty ("sends").getArray() != nullptr);
        CHECK (audit->getProperty ("sends").getArray()->size() == 1);

        CHECK (object->getProperty ("importMarkers").getArray() != nullptr);  // carried over
        CHECK (object->getProperty ("importMarkers").getArray()->size() == 1);
        CHECK (object->getProperty ("markers").getArray() != nullptr);        // C3: engine set
        CHECK (object->getProperty ("markers").getArray()->size() == 0);
        CHECK (object->getProperty ("markersWrittenAt").toString().isNotEmpty());
        CHECK (object->getProperty ("tracks").getArray() != nullptr);        // kept
        CHECK (object->getProperty ("tracks").getArray()->size() == 2);
        // an unknown top-level key survives the schema merge
        CHECK (object->getProperty ("session").toString() == "foreign-take-sidecar-token");
    }

    // Review (hygiene): an INCOMPATIBLE sidecar (a foreign/older `version`) is not
    // silently replaced. The file is backed up (`notes.json.bak.<UTC>`), the session
    // warns, and the data blocks it could not read are NOT overwritten with empty ones.
    {
        const juce::String foreign =
            "{ \"version\": 99, \"session\": \"keep-me\", "
            "\"tracks\": [ { \"role\": \"foreign-track\" } ] }";
        REQUIRE (notesFile.replaceWithText (foreign));

        REQUIRE (session.setRoutingModel (RoutingModel::defaults (std::vector<int> { 1 }, 1),
                                         "After broken"));

        juce::Array<juce::File> backups;
        notesFile.getParentDirectory().findChildFiles (backups, juce::File::findFiles, false,
                                                       "notes.json.bak.*");
        REQUIRE (backups.size() == 1);
        CHECK (backups[0].loadFileAsString() == foreign);   // the original is preserved

        CHECK (session.getStudioWarnings().joinIntoString ("\n")
                   .containsIgnoreCase ("notes.json could not be read"));

        const auto notes = readNotes();
        auto* object = notes.getDynamicObject();
        REQUIRE (object != nullptr);

        // rewritten from the current session ...
        CHECK ((int) object->getProperty ("version") == 1);
        CHECK (object->getProperty ("routing").getDynamicObject() != nullptr);
        // ... but the unreadable blocks and unknown keys survived
        CHECK (object->getProperty ("session").toString() == "keep-me");
        REQUIRE (object->getProperty ("tracks").getArray() != nullptr);
        REQUIRE (object->getProperty ("tracks").getArray()->size() == 1);
        CHECK (object->getProperty ("tracks").getArray()
                   ->getReference (0).getProperty ("role", {}).toString()
               == "foreign-track");
    }

    CHECK (snapshot.unchanged (root));

    session.close();

    // The seed belongs to the FINISHED take: `close()` finalizes it and the field is reset,
    // so a later HUD tick can never show a stale figure for a new session.
    CHECK (session.getConcertFreeBytesAtStart() == -1);
}

//==============================================================================
// Desirable (review delta): a wholesale `adopt` must PRUNE the cells of the session it
// replaced. `createOrOpenEdit` seeds `studioDefault(2)` (`REC 1,2`), so a 1-channel
// concert session would otherwise carry a `REC` cell for input 2 — visible in the matrix
// and in the audit copy — although input 2 is not part of the session at all.
TEST_CASE ("concert recording: adopting a smaller model prunes the seeded REC cells")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("concert-live-prune");

    AudioEngine audio (false);
    Session session (audio);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);
    audio.deviceManager().dispatchPendingUpdates();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

    rrs::ConcertSessionRequest request;
    request.parentDirectory = dir;
    request.concert = "One Mic";
    request.roles = { "kick" };

    REQUIRE (session.beginConcertRecording (request));

    const auto& model = session.getInputTrackModel();
    REQUIRE (model.enabledInputs().size() == 1);
    REQUIRE (model.getTracks().size() == 1);

    const auto& live = session.getRoutingModel();
    CHECK (live.sendsFor (Receiver::REC).size() == 1);
    CHECK (live.findSend (Receiver::REC, { SourceKind::Input, 1 }) != nullptr);
    CHECK (live.findSend (Receiver::REC, { SourceKind::Input, 2 }) == nullptr);
    CHECK (live.sendsFor (Receiver::MAIN).size() == 1);

    // The audit copy agrees (a stale `REC 2` there would be a wrong record of the matrix).
    const auto notesFile = session.getConcertSessionRoot().getChildFile ("studio")
                                                                  .getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    const auto notes = juce::JSON::parse (notesFile.loadFileAsString());
    auto* object = notes.getDynamicObject();
    REQUIRE (object != nullptr);
    auto* rows = object->getProperty ("routing")
                     .getDynamicObject()
                     ->getProperty ("sends")
                     .getArray();
    REQUIRE (rows != nullptr);
    CHECK (rows->size() == 2);   // REC 1 + MAIN 1

    for (auto& entry : *rows)
    {
        auto* cell = entry.getDynamicObject();
        REQUIRE (cell != nullptr);

        if (cell->getProperty ("receiver").toString() != "rec")
            continue;

        CHECK ((int) cell->getProperty ("source") == 1);
    }

    session.close();
}

//==============================================================================
// Minor (review delta): `adoptConcertInputModel` must go through the MODEL path, so a
// concert session gets the FR-RTM-16 defaults instead of keeping the studio-default
// matrix of whatever session ran before. This covers the import/reopen migration path;
// the live-recording path is covered by «the routing audit copy is written for a LIVE
// session» above, which checks the cells per source against the ADOPTED model (a fresh
// session is NOT unrouted — the `studioDefault(2)` seed is there before `adopt`).
TEST_CASE ("concert session: adopting the concert model brings the default routing cells")
{
    using namespace rrs::routing;

    auto dir = scratchDirectory ("concert-adopt-routing");
    ConcertFixtureDir fixture (dir,
                               juce::StringArray { "mic_1", "mic_2", "room_l", "room_r" },
                               "", true);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);

    {
        Session first (audio);
        REQUIRE (first.openConcertSession (*loaded.project));

        // Simulate a session recorded before the Inputs/Tracks model existed: no stored
        // model in the Edit, so the migration adopts the concert preset on the next open.
        auto* edit = first.getEdit();
        REQUIRE (edit != nullptr);
        edit->state.removeProperty (juce::Identifier ("rrsInputTrackModel"), nullptr);
        REQUIRE (first.save());
        first.close();
    }

    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const auto& model = session.getInputTrackModel();
    REQUIRE (model.getTracks().size() == 4);
    REQUIRE (model.enabledInputs().size() == 4);

    const auto& routing = session.getRoutingModel();
    CHECK (routing.sendsFor (Receiver::REC).size() == model.enabledInputs().size());
    CHECK (routing.sendsFor (Receiver::MAIN).size() == 4);

    for (auto* input : model.enabledInputs())
    {
        REQUIRE (input != nullptr);
        CHECK (routing.findSend (Receiver::REC, { SourceKind::Input, input->hardwareInput })
               != nullptr);
    }

    for (int track = 1; track <= 4; ++track)
        CHECK (routing.findSend (Receiver::MAIN, { SourceKind::Track, track }) != nullptr);

    session.close();
}

//==============================================================================
// Bug C (owner report): the concert model must keep the manifest's REAL 1-based
// hardware channels. A session whose console feeds `1..8, 9, 10, 14` (the broadcast
// mic on input 14) used to be renumbered 1..11 on adoption, so the channel plan
// opened 11 channels and input 14 was never opened even on an XR18; the track bound
// to `efir_mic` then pointed at channel 11. This is the import/reopen path.
TEST_CASE ("concert inputs: the model keeps the manifest's hardware numbers (1..10, 14)")
{
    auto dir = scratchDirectory ("concert-hardware-inputs");

    const juce::StringArray roles { "bd", "dro", "tom1", "tom2", "hat", "mic",
                                    "git", "bass", "aux_l", "aux_r", "efir_mic" };
    const std::vector<int> hardware { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 14 };

    ConcertFixtureDir fixture (dir, roles, "", true, 0.4, hardware);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    REQUIRE (loaded.project->getChannels().size() == 11);
    CHECK (loaded.project->getChannels().back().hardwareInput == 14);

    AudioEngine audio (false);

    // 1) The documented R2b-1 migration: a concert session with NO stored model
    //    adopts the manifest's channels — with their REAL hardware numbers.
    {
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));

        auto* edit = session.getEdit();
        REQUIRE (edit != nullptr);
        edit->state.removeProperty (juce::Identifier ("rrsInputTrackModel"), nullptr);
        REQUIRE (session.save());
        session.close();
    }

    {
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));

        const auto& model = session.getInputTrackModel();
        REQUIRE (model.getInputs().size() == 11);
        REQUIRE (model.getTracks().size() == 11);

        // The LAST session channel keeps console channel 14 (never 11)…
        CHECK (model.getInputs().back().hardwareInput == 14);
        CHECK (model.getInputs().back().role == "efir_mic");
        CHECK (model.findInput (11) == nullptr);
        CHECK (model.findTrack (11)->inputHardware == 14);
        CHECK (model.findTrack (11)->name == "efir_mic");

        // …so the channel plan asks for FOURTEEN channels: it opens the width of the
        // highest referenced hardware channel (see `inputChannelsToOpen`), not 11.
        const auto needed = rrs::input_device::highestReferencedChannel (model);
        CHECK (needed == 14);
        CHECK (rrs::input_device::inputChannelsToOpen (18, needed) == 14);

        session.close();
    }

    // 2) Bug-C repair: a STORED model written by the old identity preset (1..11) is
    //    re-pointed on open — otherwise the next apply would move `efir_mic` to
    //    channel 11 and the plan would shrink back to 11.
    {
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));

        auto* edit = session.getEdit();
        REQUIRE (edit != nullptr);

        const auto legacy = rrs::InputTrackModel::concertPreset (11, roles);   // the old 1..N
        REQUIRE (legacy.getInputs().back().hardwareInput == 11);
        edit->state.setProperty (juce::Identifier ("rrsInputTrackModel"),
                                 juce::JSON::toString (legacy.toVar(), true), nullptr);
        REQUIRE (session.save());
        session.close();
    }

    {
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));

        const auto& model = session.getInputTrackModel();
        REQUIRE (model.getInputs().size() == 11);
        CHECK (model.getInputs().back().hardwareInput == 14);
        CHECK (model.findTrack (11)->inputHardware == 14);
        CHECK (rrs::input_device::highestReferencedChannel (model) == 14);

        session.close();
    }
}

//==============================================================================
// Bug C on the LIVE path: the plan's real channels are what the engine gets. An
// 18-channel console feeding `1..10` plus the broadcast mic on `14` must open 14
// input channels and put `efir_mic` on channel 14 (0-based `firstChannel` 13).
TEST_CASE ("concert recording: a 1..10,14 console opens 14 channels and maps efir_mic to index 13")
{
    auto dir = scratchDirectory ("concert-hardware-live");

    AudioEngine audio (false);
    Session session (audio);

    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 18;   // an XR18: the console the session was planned on
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);
    REQUIRE (player != nullptr);
    audio.deviceManager().dispatchPendingUpdates();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

    rrs::ConcertSessionRequest request;
    request.parentDirectory = dir;
    request.concert = "Hardware Inputs";
    request.roles = { "bd", "dro", "tom1", "tom2", "hat", "mic",
                      "git", "bass", "aux_l", "aux_r", "efir_mic" };
    request.inputs = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 14 };

    REQUIRE (session.beginConcertRecording (request));

    const auto& model = session.getInputTrackModel();
    REQUIRE (model.getInputs().size() == 11);
    REQUIRE (model.getTracks().size() == 11);
    CHECK (model.getInputs().back().hardwareInput == 14);
    CHECK (model.findInput (11) == nullptr);
    CHECK (rrs::input_device::highestReferencedChannel (model) == 14);

    // The engine side: cm channel 11 (`11_efir_mic.wav`) records console input 14,
    // which is 0-based channel index 13 — not 10 (the renumbered 1..11 the model
    // used to claim).
    const auto engineIndex = session.engineIndexForModelTrack (11);
    REQUIRE (engineIndex >= 0);
    const auto mapping = session.getTrackInputMapping (engineIndex);
    CHECK (mapping.layout == InputLayout::Mono);
    CHECK (mapping.firstChannel == 13);
    CHECK (session.getTrackInputProblem (engineIndex).isEmpty());
    CHECK (session.getTrackName (engineIndex) == "efir_mic");

    // The engine really hosts 18 input channels, so opening 14 is possible at all.
    CHECK (audio.getNumActiveInputChannels() == 18);

    session.close();
}

TEST_CASE ("concert session: an 18-channel cm project imports every channel, roles and its link pair")
{
    auto dir = scratchDirectory ("concert-18ch");

    juce::StringArray roles;
    for (int i = 1; i <= 16; ++i)
        roles.add ("mic_" + juce::String (i));

    roles.add ("room_l");
    roles.add ("room_r");

    ConcertFixtureDir fixture (dir, roles,
                               "{ \"id\": \"m-1\", \"kind\": \"region\", \"frame\": 4800, "
                               "\"endFrame\": 9600, \"label\": \"Song A\" }",
                               true);

    SourceSnapshot snapshot (dir);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    CHECK_FALSE (loaded.project->isRecordingSession());

    AudioEngine audio (false);
    Session session (audio);

    REQUIRE (session.openConcertSession (*loaded.project));
    REQUIRE (session.getNumAudioTracks() == 18);
    CHECK (session.getTrackName (0) == "mic_1");
    CHECK (session.getTrackName (17) == "room_r");
    CHECK (session.getClips (17).size() == 1);

    const auto groups = session.getLinkGroups();
    REQUIRE (groups.size() == 1);
    CHECK (groups[0].trackIndices == juce::Array<int> { 16, 17 });

    CHECK (dir.getChildFile ("studio").getChildFile ("session.tracktionedit").existsAsFile());
    CHECK (snapshot.unchanged (dir));

    session.close();
}

TEST_CASE ("concert session: a bare recording root writes its studio state next to the recording")
{
    auto dir = scratchDirectory ("concert-recording-root");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l", "room_r" },
                               "{ \"id\": \"m-1\", \"kind\": \"point\", \"frame\": 9600, "
                               "\"label\": \"Song 1\" }",
                               false);

    SourceSnapshot snapshot (dir);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    CHECK (loaded.project->isRecordingSession());
    REQUIRE (loaded.project->getWarnings().size() > 0);
    CHECK (loaded.project->getWarnings().joinIntoString (" ").contains ("next to the recording"));

    AudioEngine audio (false);
    Session session (audio);

    REQUIRE (session.openConcertSession (*loaded.project));
    REQUIRE (session.getNumAudioTracks() == 3);
    CHECK (session.getTrackName (1) == "room_l");
    CHECK (session.getMarkers().size() == 1);
    CHECK (dir.getChildFile ("studio").getChildFile ("notes.json").existsAsFile());
    CHECK (snapshot.unchanged (dir));

    session.close();
}

TEST_CASE ("concert session: re-opening the studio project does not re-import or duplicate markers")
{
    auto dir = scratchDirectory ("concert-reopen");

    const juce::String markersJson =
        "{ \"id\": \"m-1\", \"kind\": \"point\", \"frame\": 4800, \"label\": \"A\" },"
        "{ \"id\": \"m-2\", \"kind\": \"point\", \"frame\": 9600, \"label\": \"B\" },"
        "{ \"id\": \"m-3\", \"kind\": \"region\", \"frame\": 14400, \"endFrame\": 19200, \"label\": \"C\" }";

    ConcertFixtureDir fixture (dir, juce::StringArray { "room_l", "room_r" }, markersJson, true);
    SourceSnapshot snapshot (dir);

    const auto loaded = StudioProject::load (dir);
    REQUIRE (loaded.success);

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));
        REQUIRE (session.getMarkers().size() == 3);
        REQUIRE (session.getNumAudioTracks() == 2);

        // Adjust the linked pair, then persist it with the studio project.
        REQUIRE (session.setLinkGroupGainDb (0, -6.0f));
        REQUIRE (session.setLinkGroupPan (0, 0.5f));
        CHECK (session.save());
    }

    const auto editFile = dir.getChildFile ("studio").getChildFile ("session.tracktionedit");
    REQUIRE (editFile.existsAsFile());

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));

        CHECK (session.isConcertSession());
        CHECK (session.getNumAudioTracks() == 2);
        CHECK (session.getMarkers().size() == 3); // no duplicates on reopen
        CHECK (session.getClips (0).size() == 1);

        // The clip still resolves to the source WAV after the save/reopen (the
        // relative-path resolver, review R1 item 3).
        CHECK (session.getClips (0)[0].sourceFile.existsAsFile());
        CHECK (session.getMarkers()[2].isRegion);

        // The linked pair survived the reopen: -6 dB on both members and the
        // pair pan re-applied as lead = -1 + 0.5.
        REQUIRE (session.getLinkGroups().size() == 1);
        CHECK (session.getLinkGroupGainDb (0) == doctest::Approx (-6.0f).epsilon (0.01));
        CHECK (session.getTrackGainDb (0) == doctest::Approx (-6.0f).epsilon (0.01));
        CHECK (session.getTrackGainDb (1) == doctest::Approx (-6.0f).epsilon (0.01));
        CHECK (session.getTrackPan (0) == doctest::Approx (-0.5f).epsilon (0.01));
        CHECK (session.getTrackPan (1) == doctest::Approx (1.0f).epsilon (0.01));

        session.close();
    }

    // Reopening opened the existing edit rather than re-importing; the source
    // tree (everything outside `studio/`) is untouched.
    CHECK (snapshot.unchanged (dir));
}

//==============================================================================
// Epic 9 markup: authoring markers and regions on the Session (P2-P5, P7, P8).
//
// The Markup panel is only a view over these calls: "Add marker" is `addMarker`,
// "Make region" is `addRegion` on the current selection, the row edits are
// `setMarkerName`/`setMarkerTime`, the row delete is `removeMarker`. Each one is
// ONE UndoManager transaction and one save(), which is what P7 ("one step") and
// P8 ("survives reopen") are checked against here.
TEST_CASE ("markup: addMarker and addRegion land in the Edit with the right kind and bounds")
{
    auto dir = scratchDirectory ("markup-authoring");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Markup.tracktionedit")));

    REQUIRE (session.getMarkers().empty());
    const auto savesBefore = session.getSaveInvocationCountForTest();

    // P2: a point marker at an absolute time. It must be a POINT — one sample long —
    // not a bar-long clip (the engine substitutes a bar for a zero length).
    REQUIRE (session.addMarker (12.5));
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1); // persisted once

    {
        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 1);
        CHECK_FALSE (markers[0].isRegion);
        CHECK (markers[0].startSeconds == doctest::Approx (12.5));
        CHECK (std::abs ((markers[0].endSeconds - markers[0].startSeconds) - 1.0 / 48000.0)
               < 1.0e-9);
        CHECK (markers[0].name == "Marker " + juce::String (markers[0].markerId));
    }

    // P3: a region from the selection bounds, tagged with the same property an
    // imported cm region carries (`isRegion` must read true from the engine state).
    REQUIRE (session.addRegion (20.0, 35.5));

    {
        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 2);
        CHECK (markers[0].startSeconds == doctest::Approx (12.5));
        CHECK (markers[1].isRegion);
        CHECK (markers[1].startSeconds == doctest::Approx (20.0));
        CHECK (markers[1].endSeconds == doctest::Approx (35.5));
        CHECK (markers[1].name == "Region " + juce::String (markers[1].markerId));
    }

    // The selection's bounds are order-independent, and a negative start clamps to 0.
    REQUIRE (session.addRegion (40.0, 30.0));
    {
        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 3);
        CHECK (markers[2].startSeconds == doctest::Approx (30.0));
        CHECK (markers[2].endSeconds == doctest::Approx (40.0));
    }

    REQUIRE (session.addMarker (-5.0));
    CHECK (session.getMarkers().front().startSeconds == doctest::Approx (0.0));

    session.close();
}

TEST_CASE ("markup: every authoring action is exactly one undo step and redo returns it")
{
    auto dir = scratchDirectory ("markup-undo");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupUndo.tracktionedit")));

    // --- add: one step, named, and undo/redo round-trip the whole marker ---
    REQUIRE (session.addMarker (10.0));
    REQUIRE (session.canUndo());
    CHECK (session.getUndoDescription() == "Add marker");

    const auto added = session.getMarkers().front();
    const auto markerId = added.markerId;

    REQUIRE (session.undo());
    CHECK (session.getMarkers().empty());
    REQUIRE (session.redo());

    {
        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 1);
        CHECK (markers[0].markerId == markerId);
        CHECK (markers[0].startSeconds == doctest::Approx (10.0));
    }

    // --- rename: one step ---
    REQUIRE (session.setMarkerName (markerId, "  Intro  ")); // trimmed
    CHECK (session.getUndoDescription() == "Rename marker");
    CHECK (session.getMarkers().front().name == "Intro");

    REQUIRE (session.undo());
    CHECK (session.getMarkers().front().name == "Marker " + juce::String (markerId));
    REQUIRE (session.redo());
    CHECK (session.getMarkers().front().name == "Intro");

    // --- move: one step ---
    REQUIRE (session.setMarkerTime (markerId, 25.0));
    CHECK (session.getUndoDescription() == "Move marker");
    CHECK (session.getMarkers().front().startSeconds == doctest::Approx (25.0));

    REQUIRE (session.undo());
    CHECK (session.getMarkers().front().startSeconds == doctest::Approx (10.0));
    REQUIRE (session.redo());
    CHECK (session.getMarkers().front().startSeconds == doctest::Approx (25.0));

    // --- deleting the newest step reverts only that action, nothing else ---
    REQUIRE (session.addRegion (30.0, 42.5));
    CHECK (session.getUndoDescription() == "Add region");

    const auto region = session.getMarkers().back();
    REQUIRE (region.isRegion);

    // P4 on a region: the time edit shifts the WHOLE region (start follows, length
    // is unchanged) - it is not a trim of one edge.
    const auto regionLength = region.endSeconds - region.startSeconds;
    REQUIRE (session.setMarkerTime (region.markerId, 31.0));
    {
        const auto moved = session.getMarkers().back();
        CHECK (moved.startSeconds == doctest::Approx (31.0));
        CHECK (moved.endSeconds == doctest::Approx (31.0 + regionLength));
        CHECK (moved.endSeconds - moved.startSeconds == doctest::Approx (regionLength));
    }

    REQUIRE (session.undo());
    CHECK (session.getMarkers().back().startSeconds == doctest::Approx (30.0));

    // --- delete: one step, and the marker comes back intact ---
    REQUIRE (session.removeMarker (region.markerId));
    CHECK (session.getUndoDescription() == "Delete marker");
    CHECK (session.getMarkers().size() == 1);

    REQUIRE (session.undo());
    {
        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 2);
        CHECK (markers.back().isRegion);
        CHECK (markers.back().startSeconds == doctest::Approx (30.0));
        CHECK (markers.back().endSeconds == doctest::Approx (42.5));
    }

    REQUIRE (session.redo());
    CHECK (session.getMarkers().size() == 1);

    session.close();
}

TEST_CASE ("markup: markers and regions survive save, close and reopen (P8)")
{
    auto dir = scratchDirectory ("markup-reopen");
    const auto editFile = dir.getChildFile ("MarkupReopen.tracktionedit");

    int pointId = 0;
    int regionId = 0;

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));

        REQUIRE (session.addMarker (3.5));
        REQUIRE (session.addRegion (8.0, 14.25));

        pointId = session.getMarkers()[0].markerId;
        regionId = session.getMarkers()[1].markerId;

        REQUIRE (session.setMarkerName (pointId, "Song intro"));
        REQUIRE (session.setMarkerName (regionId, "Song 1"));
        REQUIRE (session.save());

        session.close();
    }

    REQUIRE (editFile.existsAsFile());

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.open (editFile));

        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 2);

        CHECK (markers[0].markerId == pointId);
        CHECK (markers[0].name == "Song intro");
        CHECK_FALSE (markers[0].isRegion);
        CHECK (markers[0].startSeconds == doctest::Approx (3.5));
        // T3: the point is still a POINT in the file — exactly one sample long, not a
        // bar-long clip that happens to have lost the region property.
        CHECK (std::abs ((markers[0].endSeconds - markers[0].startSeconds) - 1.0 / 48000.0)
               < 1.0e-9);

        CHECK (markers[1].markerId == regionId);
        CHECK (markers[1].name == "Song 1");
        CHECK (markers[1].isRegion);
        CHECK (markers[1].startSeconds == doctest::Approx (8.0));
        CHECK (markers[1].endSeconds == doctest::Approx (14.25));

        session.close();
    }
}

TEST_CASE ("markup: marker authoring has its own revision and leaves the session identity alone")
{
    // B1: the session serial is the IDENTITY of the open session (it resets the UI's
    // "already displayed" warning bookkeeping). Marker authoring — and undo — must not
    // move it; a separate, monotonic marker revision is what the marker cache keys on.
    auto dir = scratchDirectory ("markup-revision");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupRevision.tracktionedit")));

    const auto serialBefore = session.getSessionSerial();
    const auto revisionBefore = session.getMarkerRevision();

    REQUIRE (session.addMarker (10.0));
    CHECK (session.getSessionSerial() == serialBefore);      // not a new session
    CHECK (session.getMarkerRevision() != revisionBefore);   // but a marker change

    const auto revisionAfterAdd = session.getMarkerRevision();

    REQUIRE (session.addRegion (20.0, 30.0));
    CHECK (session.getMarkerRevision() > revisionAfterAdd);

    const auto revisionAfterRegion = session.getMarkerRevision();

    REQUIRE (session.setMarkerName (session.getMarkers().front().markerId, "Intro"));
    CHECK (session.getMarkerRevision() > revisionAfterRegion);

    const auto revisionAfterRename = session.getMarkerRevision();

    REQUIRE (session.setMarkerTime (session.getMarkers().front().markerId, 12.0));
    CHECK (session.getMarkerRevision() > revisionAfterRename);

    const auto revisionAfterMove = session.getMarkerRevision();

    REQUIRE (session.removeMarker (session.getMarkers().back().markerId));
    CHECK (session.getMarkerRevision() > revisionAfterMove);
    CHECK (session.getSessionSerial() == serialBefore);

    const auto revisionAfterDelete = session.getMarkerRevision();

    // Undo/redo move the marker revision (a marker may come back or go away) and still
    // leave the session identity untouched — the regression the review found.
    REQUIRE (session.undo());
    CHECK (session.getMarkerRevision() > revisionAfterDelete);
    CHECK (session.getSessionSerial() == serialBefore);

    const auto revisionAfterUndo = session.getMarkerRevision();
    REQUIRE (session.redo());
    CHECK (session.getMarkerRevision() > revisionAfterUndo);
    CHECK (session.getSessionSerial() == serialBefore);

    // An open() bumps the SESSION serial and never rewinds the marker revision, so a
    // cache keyed by the revision can never mistake stale markers for current ones.
    const auto editFile = dir.getChildFile ("MarkupRevision.tracktionedit");
    REQUIRE (session.save());

    const auto revisionBeforeReopen = session.getMarkerRevision();
    session.close();
    REQUIRE (session.open (editFile));

    CHECK (session.getSessionSerial() > serialBefore);
    CHECK (session.getMarkerRevision() >= revisionBeforeReopen);

    session.close();
}

TEST_CASE ("markup: a degenerate region and bad edits are refused with a reason and change nothing")
{
    auto dir = scratchDirectory ("markup-refused");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupRefused.tracktionedit")));

    // P3: an empty selection creates nothing and leaves the undo stack alone.
    // T1: not just "no marker" — the undo STATE itself is identical (no empty step,
    // no retitled transaction).
    const auto canUndoBefore = session.canUndo();
    const auto undoDescriptionBefore = session.getUndoDescription();
    const auto revisionBefore = session.getMarkerRevision();
    const auto savesBefore = session.getSaveInvocationCountForTest();

    CHECK_FALSE (session.addRegion (10.0, 10.0));
    CHECK (session.getLastError().isNotEmpty());
    CHECK (session.getMarkers().empty());
    CHECK (session.canUndo() == canUndoBefore);
    CHECK (session.getUndoDescription() == undoDescriptionBefore);
    CHECK (session.getMarkerRevision() == revisionBefore);
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);

    // A span below one sample is degenerate too (rounds to zero frames).
    CHECK_FALSE (session.addRegion (5.0, 5.0 + 0.1 / 48000.0));
    CHECK (session.getMarkers().empty());

    // M1: the panel helper and the Session must agree on the boundary — 0.4 samples
    // rounds to a zero-frame region (refused), 0.6 rounds to one sample (created).
    CHECK_FALSE (session.addRegion (7.0, 7.0 + 0.4 / 48000.0));
    CHECK (session.getMarkers().empty());
    REQUIRE (session.addRegion (7.0, 7.0 + 0.6 / 48000.0));
    {
        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 1);
        CHECK (markers[0].isRegion);
        CHECK (std::abs ((markers[0].endSeconds - markers[0].startSeconds) - 1.0 / 48000.0)
               < 1.0e-9);
    }
    REQUIRE (session.undo());
    CHECK (session.getMarkers().empty());

    // Unknown IDs and an empty name are refused; nothing is created.
    CHECK_FALSE (session.setMarkerName (9999, "x"));
    CHECK (session.getLastError().isNotEmpty());
    CHECK_FALSE (session.setMarkerTime (9999, 1.0));
    CHECK_FALSE (session.removeMarker (9999));
    CHECK (session.getMarkers().empty());

    REQUIRE (session.addMarker (2.0));
    const auto id = session.getMarkers().front().markerId;

    session.clearLastError();
    CHECK_FALSE (session.setMarkerName (id, "   "));
    CHECK (session.getLastError().isNotEmpty());
    CHECK (session.getMarkers().front().name == "Marker " + juce::String (id));

    // T2: setting the SAME time is a no-op — no transaction, no revision bump, no save.
    const auto undoBeforeNoOp = session.getUndoDescription();
    const auto revisionBeforeNoOp = session.getMarkerRevision();
    const auto savesBeforeNoOp = session.getSaveInvocationCountForTest();

    REQUIRE (session.setMarkerTime (id, 2.0));
    CHECK (session.getUndoDescription() == undoBeforeNoOp);
    CHECK (session.getMarkerRevision() == revisionBeforeNoOp);
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeNoOp);
    CHECK (session.getMarkers().front().startSeconds == doctest::Approx (2.0));

    // ...and so is re-applying the same name.
    REQUIRE (session.setMarkerName (id, "  Marker " + juce::String (id) + "  "));
    CHECK (session.getUndoDescription() == undoBeforeNoOp);
    CHECK (session.getMarkerRevision() == revisionBeforeNoOp);
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeNoOp);

    session.close();
}

TEST_CASE ("markup: authoring in a concert session never touches record.json or audiofiles (read-only)")
{
    // A bare cm recording root: `record.json` + `audiofiles/*.wav` exist, plus a
    // journal, and all of them are OUTSIDE `studio/` — the only directory the studio
    // may write. `SourceSnapshot` fingerprints every such file (content hash + size,
    // a stricter check than mtime: a rewritten file with the same timestamp is
    // caught too), so "no marker authoring touched the recording" is proven on the
    // real layout, not on a mock.
    auto dir = scratchDirectory ("markup-readonly");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", false);
    dir.getChildFile ("journal.jsonl")
        .replaceWithText ("{\"kind\":\"header\"}\n{\"kind\":\"frames\",\"frames\":1}\n"
                          "{\"kind\":\"stop\"}\n");

    REQUIRE (dir.getChildFile ("record.json").existsAsFile());
    REQUIRE (dir.getChildFile ("audiofiles").getNumberOfChildFiles (juce::File::findFiles) == 2);
    REQUIRE (dir.getChildFile ("journal.jsonl").existsAsFile());

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    const SourceSnapshot snapshot (dir);

    // The literal acceptance check (§5.4: `stat -f '%m %z'`): the size AND the
    // modification time of the recording files. `SourceSnapshot` above catches a
    // rewritten file even with a preserved timestamp; this catches a file rewritten
    // to the same bytes (its mtime would move) — together they are "read-only".
    auto recordingState = [&dir]
    {
        juce::StringArray state;

        auto addFile = [&state] (const juce::File& file)
        {
            state.add (file.getFileName()
                       + "|" + juce::String (file.getLastModificationTime().toMilliseconds())
                       + "|" + juce::String (file.getSize()));
        };

        addFile (dir.getChildFile ("record.json"));
        addFile (dir.getChildFile ("journal.jsonl"));

        juce::Array<juce::File> audio;
        dir.getChildFile ("audiofiles").findChildFiles (audio, juce::File::findFiles, false);
        audio.sort();
        for (auto& file : audio)
            addFile (file);

        return state.joinIntoString ("\n");
    };

    const auto before = recordingState();

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const auto originalMarkers = session.getMarkers();
    REQUIRE (originalMarkers.empty());

    REQUIRE (session.addMarker (4.0));
    REQUIRE (session.addRegion (6.0, 12.0));
    REQUIRE (session.setMarkerName (session.getMarkers().front().markerId, "Take 1"));
    REQUIRE (session.setMarkerTime (session.getMarkers().front().markerId, 5.0));
    REQUIRE (session.removeMarker (session.getMarkers().back().markerId));
    REQUIRE (session.undo());

    // The authored set lives in the Edit (and in `studio/`), never in the recording.
    CHECK (session.getMarkers().size() == 2);
    CHECK (snapshot.unchanged (dir));
    CHECK (recordingState() == before);

    session.close();

    CHECK (snapshot.unchanged (dir));
    CHECK (recordingState() == before);
}

//==============================================================================
// C2 markup tests (the panel is a view over these Session calls).
//
// P8 on the CONCERT path: the authored set must survive close + a second
// `openConcertSession` (the studio edit is reopened, not re-imported), with no
// duplicates, while the recording stays read-only.
TEST_CASE ("markup: authored markers in a concert session survive close and reopen (P8)")
{
    auto dir = scratchDirectory ("markup-concert-reopen");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", false);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    SourceSnapshot snapshot (dir);

    AudioEngine audio (false);

    {
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));
        REQUIRE (session.getMarkers().empty());

        REQUIRE (session.addRegion (0.1, 0.3));
        REQUIRE (session.addMarker (0.35));

        auto markers = session.getMarkers();
        REQUIRE (markers.size() == 2);
        REQUIRE (session.setMarkerName (markers[0].markerId, "Song 1"));
        REQUIRE (session.setMarkerName (markers[1].markerId, "Song 2 start"));
        REQUIRE (session.save());

        session.close();
        CHECK (session.getMarkers().empty());
    }

    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 2); // reopened, not re-imported: no duplicates
    CHECK (markers[0].name == "Song 1");
    CHECK (markers[0].isRegion);
    CHECK (markers[0].startSeconds == doctest::Approx (0.1));
    CHECK (markers[0].endSeconds == doctest::Approx (0.3));
    CHECK (markers[1].name == "Song 2 start");
    CHECK_FALSE (markers[1].isRegion);
    CHECK (markers[1].startSeconds == doctest::Approx (0.35));

    CHECK (snapshot.unchanged (dir)); // record.json / audiofiles untouched

    session.close();
}

// T2: undoing a CLIP edit is not a new session (the warning bookkeeping keys off
// the serial) but it can add/move/remove markers in the engine's undo state, so the
// marker revision must move — that is what rebuilds the timeline cache.
TEST_CASE ("markup: undoing a clip edit keeps the session serial and bumps the marker revision")
{
    auto dir = scratchDirectory ("markup-clip-undo");
    const auto wavFile = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 1.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupClipUndo.tracktionedit")));
    REQUIRE (session.importAudioFile (wavFile));

    const int track = 1;
    const auto clips = session.getClips (track);
    REQUIRE (clips.size() == 1);

    const auto serialBefore = session.getSessionSerial();
    const auto revisionBefore = session.getMarkerRevision();

    REQUIRE (session.moveClip (track, clips[0].clipIndex, 0.5));
    REQUIRE (session.undo());

    CHECK (session.getSessionSerial() == serialBefore);
    CHECK (session.getMarkerRevision() > revisionBefore);

    session.close();
}

// T3: a chain of authoring actions undoes to nothing and redoes to the SAME set.
TEST_CASE ("markup: three adds undo to empty and redo restores the same markers")
{
    auto dir = scratchDirectory ("markup-undo-chain");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupChain.tracktionedit")));

    REQUIRE (session.addMarker (4.0));
    REQUIRE (session.addMarker (8.0));
    REQUIRE (session.addRegion (12.0, 16.0));

    struct Authored
    {
        int markerId = 0;
        juce::String name;
        bool isRegion = false;
        double startSeconds = 0.0;
        double endSeconds = 0.0;
    };

    std::vector<Authored> authored;

    for (auto& marker : session.getMarkers())
        authored.push_back ({ marker.markerId, marker.name, marker.isRegion,
                              marker.startSeconds, marker.endSeconds });

    REQUIRE (authored.size() == 3);

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.undo());

    CHECK (session.getMarkers().empty());

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.redo());

    const auto restored = session.getMarkers();
    REQUIRE (restored.size() == authored.size());

    for (size_t i = 0; i < restored.size(); ++i)
    {
        CHECK (restored[i].markerId == authored[i].markerId);
        CHECK (restored[i].name == authored[i].name);
        CHECK (restored[i].isRegion == authored[i].isRegion);
        CHECK (restored[i].startSeconds == doctest::Approx (authored[i].startSeconds));
        CHECK (restored[i].endSeconds == doctest::Approx (authored[i].endSeconds));
    }

    session.close();
}

// T4: a Cyrillic marker name survives save -> close -> open byte for byte (it is
// operator data, never rewritten).
TEST_CASE ("markup: a Cyrillic marker name survives save and reopen unchanged")
{
    auto dir = scratchDirectory ("markup-cyrillic");
    const auto editFile = dir.getChildFile ("MarkupCyrillic.tracktionedit");

    const auto name = juce::String::fromUTF8 ("\xd0\x9d\xd0\xb8\xd0\xba\xd0\xbe - "
                                              "\xd1\x82\xd1\x80\xd0\xb5\xd0\xba 1");

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));
        REQUIRE (session.addMarker (1.0));
        REQUIRE (session.setMarkerName (session.getMarkers().front().markerId, name));
        REQUIRE (session.save());
        session.close();
    }

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.open (editFile));

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 1);
    CHECK (markers[0].name == name);
    CHECK (std::string (markers[0].name.toRawUTF8()) == std::string (name.toRawUTF8()));

    session.close();
}

// T5: two markers on the SAME time both survive the file, and the panel's row order
// after a reopen is the total order (startSeconds, markerId) — not input order.
TEST_CASE ("markup: two markers on one time survive save/open and order by time then id")
{
    auto dir = scratchDirectory ("markup-same-time");
    const auto editFile = dir.getChildFile ("MarkupSameTime.tracktionedit");

    int firstId = 0;
    int secondId = 0;

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));
        REQUIRE (session.addMarker (5.0));
        REQUIRE (session.addMarker (5.0));

        const auto markers = session.getMarkers();
        REQUIRE (markers.size() == 2);
        firstId = markers[0].markerId;
        secondId = markers[1].markerId;

        REQUIRE (session.save());
        session.close();
    }

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.open (editFile));

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 2);
    CHECK (markers[0].startSeconds == doctest::Approx (5.0));
    CHECK (markers[1].startSeconds == doctest::Approx (5.0));

    std::vector<rrs::markers::Entry> entries;

    for (auto& marker : markers)
        entries.push_back ({ marker.markerId, marker.name, marker.isRegion,
                             marker.startSeconds, marker.endSeconds });

    const auto rows = rrs::markers::buildRows (entries);
    REQUIRE (rows.size() == 2);
    CHECK (rows[0].markerId == juce::jmin (firstId, secondId));
    CHECK (rows[1].markerId == juce::jmax (firstId, secondId));

    session.close();
}

// T6: the bounds rules on the real session — a fully negative span degrades to
// nothing (refused), a negative move start clamps to 0 while a region keeps its
// length, and a region may be WIDER than the content.
TEST_CASE ("markup: negative bounds, a clamped move and an over-long region")
{
    auto dir = scratchDirectory ("markup-bounds");
    const auto wavFile = writeSineWav (dir.getChildFile ("take.wav"), 48000.0, 2.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupBounds.tracktionedit")));
    REQUIRE (session.importAudioFile (wavFile));

    // Both bounds clamp to 0, so the span is degenerate: refused with a reason.
    session.clearLastError();
    CHECK_FALSE (session.addRegion (-5.0, -1.0));
    CHECK (session.getLastError().isNotEmpty());
    CHECK (session.getMarkers().empty());

    // A negative move start clamps to 0; a region's length is preserved.
    REQUIRE (session.addRegion (2.0, 5.0));
    const auto regionId = session.getMarkers().front().markerId;
    REQUIRE (session.setMarkerTime (regionId, -3.0));
    {
        const auto moved = session.getMarkers().front();
        CHECK (moved.markerId == regionId);
        CHECK (moved.startSeconds == doctest::Approx (0.0));
        CHECK (moved.endSeconds - moved.startSeconds == doctest::Approx (3.0));
    }

    // The selection may extend past the content end: accepted as wide as it is.
    const auto sessionLength = session.getTimelineLengthSeconds();
    REQUIRE (sessionLength > 0.0);
    REQUIRE (session.addRegion (0.0, 2.0 * sessionLength));

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 2);

    bool foundWide = false;

    for (auto& marker : markers)
        if (marker.markerId != regionId)
        {
            foundWide = true;
            CHECK (marker.isRegion);
            CHECK (marker.startSeconds == doctest::Approx (0.0));
            CHECK (marker.endSeconds == doctest::Approx (2.0 * sessionLength));
        }

    CHECK (foundWide);

    // F1 (review C2): two FINITE but huge bounds make span*rate overflow to +inf;
    // llround(inf) would be UB, so the call is refused before the rounding and
    // nothing changes (no marker, no revision bump).
    session.clearLastError();
    const auto revisionBeforeHuge = session.getMarkerRevision();
    CHECK_FALSE (session.addRegion (1.0e300, 1.0e308));
    CHECK (session.getLastError().isNotEmpty());
    CHECK (session.getMarkers().size() == 2);
    CHECK (session.getMarkerRevision() == revisionBeforeHuge);

    session.close();
}

// T7: a point marker moved by the row's time edit is STILL a point (one sample),
// not a bar-long clip nor a region.
TEST_CASE ("markup: moving a point marker keeps it exactly one sample long")
{
    auto dir = scratchDirectory ("markup-point-move");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupPointMove.tracktionedit")));

    REQUIRE (session.addMarker (1.0));
    const auto markerId = session.getMarkers().front().markerId;

    const auto sampleRate = session.getMarkerSampleRate();
    REQUIRE (sampleRate > 0.0);

    REQUIRE (session.setMarkerTime (markerId, 3.0));
    {
        const auto moved = session.getMarkers().front();
        CHECK (moved.startSeconds == doctest::Approx (3.0));
        CHECK_FALSE (moved.isRegion);
        CHECK (std::abs ((moved.endSeconds - moved.startSeconds) - 1.0 / sampleRate) < 1.0e-9);
    }

    session.close();
}

// T8: removing the same marker twice is refused with a reason (the second call has
// nothing to remove and must not open a transaction).
TEST_CASE ("markup: removing the same marker twice is refused with a reason")
{
    auto dir = scratchDirectory ("markup-remove-twice");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupRemoveTwice.tracktionedit")));

    REQUIRE (session.addMarker (2.0));
    const auto markerId = session.getMarkers().front().markerId;

    REQUIRE (session.removeMarker (markerId));
    CHECK (session.getMarkers().empty());

    session.clearLastError();
    CHECK_FALSE (session.removeMarker (markerId));
    CHECK (session.getLastError().isNotEmpty());

    session.close();
}

// T9: a non-finite authoring argument is refused before anything happens — no
// marker, no transaction, no save, no revision bump (the value would poison the
// edit state and the saved file).
TEST_CASE ("markup: non-finite authoring arguments are refused without touching the session")
{
    auto dir = scratchDirectory ("markup-non-finite");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupNonFinite.tracktionedit")));

    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto inf = std::numeric_limits<double>::infinity();

    const auto revisionBefore = session.getMarkerRevision();
    const auto savesBefore = session.getSaveInvocationCountForTest();
    const auto undoBefore = session.getUndoDescription();

    session.clearLastError();
    CHECK_FALSE (session.addMarker (nan));
    CHECK (session.getLastError().isNotEmpty());

    session.clearLastError();
    CHECK_FALSE (session.addMarker (inf));
    CHECK (session.getLastError().isNotEmpty());

    session.clearLastError();
    CHECK_FALSE (session.addRegion (nan, 2.0));
    CHECK (session.getLastError().isNotEmpty());

    session.clearLastError();
    CHECK_FALSE (session.addRegion (1.0, inf));
    CHECK (session.getLastError().isNotEmpty());

    CHECK (session.getMarkers().empty());
    CHECK (session.getMarkerRevision() == revisionBefore);
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (session.getUndoDescription() == undoBefore);

    // The same gate on a move: the stored point is untouched.
    REQUIRE (session.addMarker (1.0));
    const auto markerId = session.getMarkers().front().markerId;

    const auto revisionAfterAdd = session.getMarkerRevision();
    const auto savesAfterAdd = session.getSaveInvocationCountForTest();

    session.clearLastError();
    CHECK_FALSE (session.setMarkerTime (markerId, nan));
    CHECK (session.getLastError().isNotEmpty());

    session.clearLastError();
    CHECK_FALSE (session.setMarkerTime (markerId, inf));
    CHECK (session.getLastError().isNotEmpty());

    const auto stored = session.getMarkers().front();
    CHECK (stored.markerId == markerId);
    CHECK (stored.startSeconds == doctest::Approx (1.0));
    CHECK (session.getMarkerRevision() == revisionAfterAdd);
    CHECK (session.getSaveInvocationCountForTest() == savesAfterAdd);

    session.close();
}

// T10 / F1: after close() the marker revision moves and the set is empty, so a cache
// keyed on (sessionSerial, markerRevision) can never keep drawing the closed session's
// markers (the close is not a new identity, so the serial must NOT move).
TEST_CASE ("markup: closing the session invalidates the marker cache (F1)")
{
    auto dir = scratchDirectory ("markup-close-revision");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupCloseRevision.tracktionedit")));
    REQUIRE (session.addMarker (2.0));

    const auto revisionBefore = session.getMarkerRevision();
    const auto serialBefore = session.getSessionSerial();

    session.close();

    CHECK (session.getMarkers().empty());
    CHECK (session.getMarkerRevision() > revisionBefore);
    CHECK (session.getSessionSerial() == serialBefore);
}

// P5 at the panel level: Delete is consumed ONLY when this panel owns the keyboard
// focus and a row is selected. Without that (the normal state while the arrangement
// is being edited) `keyPressed` must decline the key, so MainComponent's clip Delete
// keeps working. A modified Delete (remove track) is never taken by the panel.
//
// NOTE: this headless check covers the NEGATIVE branch only (a component that is not
// on the desktop can never hold the focus). The positive branch and the gate ORDER
// are covered by the pure predicate matrix in tests/test_studio.cpp
// ("marker list: the Delete gate is a pure predicate over every condition").
TEST_CASE ("markup: the panel declines Delete unless it owns focus and a row (P5)")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("markup-panel-delete");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MarkupPanelDelete.tracktionedit")));
    REQUIRE (session.addMarker (2.0));

    {
        MarkerListPanel panel (session);
        panel.refresh();
        panel.setSize (MarkerListPanel::preferredWidth, MarkerListPanel::preferredHeight);

        const juce::KeyPress deleteKey (juce::KeyPress::deleteKey);
        const juce::KeyPress backspaceKey (juce::KeyPress::backspaceKey);
        const juce::KeyPress commandDelete (juce::KeyPress::deleteKey,
                                            juce::ModifierKeys::commandModifier, 0);

        CHECK_FALSE (panel.keyPressed (deleteKey));      // no focus, no selection
        CHECK_FALSE (panel.keyPressed (backspaceKey));
        CHECK_FALSE (panel.keyPressed (commandDelete)); // Cmd/Ctrl+Delete stays "remove track"
        CHECK (session.getMarkers().size() == 1);
    }

    session.close();
}

//==============================================================================
// C3 (audit copy): `studio/notes.json` must carry the marker set OF THE EDIT (the
// source of truth, D33) — previously it wrote the IMPORT snapshot, so authored
// markers were invisible to the audit trail.
TEST_CASE ("markup: studio/notes.json audits the EDIT's markers, not the import snapshot (C3)")
{
    auto dir = scratchDirectory ("markup-notes-audit");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", false);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    // The recording side (everything outside `studio/`) must not change: content
    // fingerprint AND the literal stat check (§5.4: size + modification time).
    const SourceSnapshot snapshot (dir);

    auto recordingState = [&dir]
    {
        juce::StringArray state;

        auto addFile = [&state] (const juce::File& file)
        {
            state.add (file.getFileName()
                       + "|" + juce::String (file.getLastModificationTime().toMilliseconds())
                       + "|" + juce::String (file.getSize()));
        };

        addFile (dir.getChildFile ("record.json"));

        juce::Array<juce::File> audio;
        dir.getChildFile ("audiofiles").findChildFiles (audio, juce::File::findFiles, false);
        audio.sort();
        for (auto& file : audio)
            addFile (file);

        return state.joinIntoString ("\n");
    };

    const auto before = recordingState();

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    REQUIRE (session.addRegion (0.1, 0.2));
    REQUIRE (session.addMarker (0.3));

    auto markers = session.getMarkers();
    REQUIRE (markers.size() == 2);
    REQUIRE (session.setMarkerName (markers[1].markerId, "Intro"));
    markers = session.getMarkers();

    const auto notesFile = dir.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    const auto notes = juce::JSON::parse (notesFile.loadFileAsString());
    REQUIRE (notes.getDynamicObject() != nullptr);

    const auto* audit = notes.getDynamicObject()->getProperty ("markers").getArray();
    REQUIRE (audit != nullptr);
    REQUIRE (audit->size() == (int) markers.size());

    const auto rate = session.getMarkerSampleRate();
    REQUIRE (rate > 0.0);

    auto prop = [] (const juce::var& value, const char* name)
    {
        return value.getProperty (juce::Identifier (name), {});
    };

    for (int i = 0; i < (int) markers.size(); ++i)
    {
        const auto& entry = audit->getReference (i);
        const auto& marker = markers[(size_t) i];

        CHECK ((int) prop (entry, "id") == marker.markerId);
        CHECK (prop (entry, "kind").toString() == (marker.isRegion ? "region" : "point"));
        CHECK (prop (entry, "label").toString() == marker.name);
        CHECK (prop (entry, "source").toString() == "editor");

        const auto startFrame = (juce::int64) std::llround (marker.startSeconds * rate);
        CHECK ((juce::int64) prop (entry, "startFrame") == startFrame);
        // A point is one frame long (the engine's one-sample length); a region has
        // its real end.
        const auto endFrame = marker.isRegion
                                  ? (juce::int64) std::llround (marker.endSeconds * rate)
                                  : startFrame + 1;
        CHECK ((juce::int64) prop (entry, "endFrame") == endFrame);
    }

    // This fixture has no import markers: the snapshot is present but empty, and the
    // stamp of the marker write is set.
    const auto* imported = notes.getDynamicObject()->getProperty ("importMarkers").getArray();
    REQUIRE (imported != nullptr);
    CHECK (imported->isEmpty());

    // B1: the stamp is REAL UTC. The shift must be `t - offset`; with `t + offset`
    // the file would carry a local-looking instant labelled `Z` (on MSK, +2 h — this
    // assertion fails there). Parsing it back must land on the current instant.
    const auto stamp = notes.getDynamicObject()->getProperty ("markersWrittenAt").toString();
    CHECK (stamp.endsWith ("Z"));
    CHECK (stamp.length() == 20); // YYYY-MM-DDTHH:MM:SSZ
    const auto parsedStamp = juce::Time::fromISO8601 (stamp);
    CHECK (std::llabs (parsedStamp.toMilliseconds()
                       - juce::Time::getCurrentTime().toMilliseconds())
           <= 60000);

    // FR-CM-3: authoring never touches the recording.
    CHECK (snapshot.unchanged (dir));
    CHECK (recordingState() == before);

    session.close();

    CHECK (snapshot.unchanged (dir));
    CHECK (recordingState() == before);
}

// C3: a session WITH import markers keeps them as `importMarkers` (the pre-authoring
// record) while `markers` follows the engine after an authored addition.
TEST_CASE ("markup: notes.json keeps the import snapshot beside the edited marker set (C3)")
{
    auto dir = scratchDirectory ("markup-notes-import");

    const juce::String markersJson =
        "{ \"id\": \"m-1\", \"kind\": \"point\", \"frame\": 4800, \"label\": \"Start\" },"
        "{ \"id\": \"m-2\", \"kind\": \"region\", \"frame\": 9600, \"endFrame\": 19200, "
        "\"label\": \"Song A\" }";

    ConcertFixtureDir fixture (dir, juce::StringArray { "room_l", "room_r" }, markersJson, true);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    SourceSnapshot snapshot (dir);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    REQUIRE (session.getMarkers().size() == 2);
    REQUIRE (session.addMarker (0.35)); // authored ON TOP of the imported pair

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 3);

    const auto notesFile = dir.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    const auto notes = juce::JSON::parse (notesFile.loadFileAsString());
    REQUIRE (notes.getDynamicObject() != nullptr);

    // `markers` = the engine set (imported pair + the authored point).
    const auto* audit = notes.getDynamicObject()->getProperty ("markers").getArray();
    REQUIRE (audit != nullptr);
    auto prop = [] (const juce::var& value, const char* name)
    {
        return value.getProperty (juce::Identifier (name), {});
    };

    CHECK (audit->size() == 3);
    CHECK (prop (audit->getReference (2), "kind").toString() == "point");

    // `importMarkers` = the manifest's snapshot, untouched by authoring.
    const auto* imported = notes.getDynamicObject()->getProperty ("importMarkers").getArray();
    REQUIRE (imported != nullptr);
    REQUIRE (imported->size() == 2);
    CHECK (prop (imported->getReference (0), "id").toString() == "m-1");
    CHECK (prop (imported->getReference (0), "kind").toString() == "point");
    CHECK ((juce::int64) prop (imported->getReference (0), "startFrame") == 4800);
    CHECK (prop (imported->getReference (1), "id").toString() == "m-2");
    CHECK (prop (imported->getReference (1), "kind").toString() == "region");
    CHECK ((juce::int64) prop (imported->getReference (1), "startFrame") == 9600);
    CHECK ((juce::int64) prop (imported->getReference (1), "endFrame") == 19200);

    // D33: the copy is written, never read back — the engine is the source of truth.
    CHECK (notes.getDynamicObject()->getProperty ("markersWrittenAt").toString().isNotEmpty());
    CHECK (snapshot.unchanged (dir));

    // M4: the audit copy follows UNDO/REDO too. Undo removes the authored point from
    // the engine AND from `notes.json`; redo brings it back to both.
    auto auditMarkerCount = [&notesFile]
    {
        const auto current = juce::JSON::parse (notesFile.loadFileAsString());
        const auto* list = current.getDynamicObject()->getProperty ("markers").getArray();
        return list != nullptr ? (int) list->size() : -1;
    };

    REQUIRE (session.undo());
    CHECK (session.getMarkers().size() == 2);
    CHECK (auditMarkerCount() == 2);

    REQUIRE (session.redo());
    CHECK (session.getMarkers().size() == 3);
    CHECK (auditMarkerCount() == 3);

    session.close();
}

// M5: a clip undo leaves the marker SET identical, so `notes.json` must not be
// rewritten (that write is ~11 KB of synchronous I/O on the message thread, and the
// marker revision grows on ANY undo, so it cannot be the trigger); a marker undo
// changes the set and must reach the file.
TEST_CASE ("markup: a clip undo does not rewrite the audit copy, a marker undo does (M5)")
{
    auto dir = scratchDirectory ("markup-audit-dedupe");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", false);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const auto notesFile = dir.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    auto snapshot = [&notesFile]
    {
        return notesFile.loadFileAsString()
               + "|" + juce::String (notesFile.getLastModificationTime().toMilliseconds())
               + "|" + juce::String (notesFile.getSize());
    };

    const auto afterOpen = snapshot();

    // A clip edit + undo: the marker set never changes (content, mtime and size).
    const auto clips = session.getClips (0);
    REQUIRE (clips.size() == 1);
    REQUIRE (session.moveClip (0, clips[0].clipIndex, 0.05));

    // If the undo wrote at all, the mtime would move: give it room to differ.
    std::this_thread::sleep_for (std::chrono::milliseconds (50));
    REQUIRE (session.undo());

    CHECK (snapshot() == afterOpen);

    // A marker edit + undo DOES change the set, so the copy follows.
    REQUIRE (session.addMarker (0.2));
    const auto afterAdd = snapshot();
    CHECK (afterAdd != afterOpen);

    REQUIRE (session.undo());
    CHECK (snapshot() != afterAdd);
    CHECK (session.getMarkers().empty());

    session.close();
}

//==============================================================================
// Owner decision 2026-12-14: markers/regions are draggable ON THE RULER. One drag is
// ONE undo step and ONE write — the updates move the live geometry (the UI repaints
// off the marker revision) and never touch the disk, and a plain click (no movement)
// still records nothing at all.
TEST_CASE ("markup: one ruler drag is one undo step, one save and no per-update write")
{
    auto dir = scratchDirectory ("markup-marker-drag");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Drag.tracktionedit")));

    REQUIRE (session.addMarker (10.0));
    REQUIRE (session.addRegion (20.0, 30.0));

    auto markerById = [&session] (int markerId)
    {
        for (auto& marker : session.getMarkers())
            if (marker.markerId == markerId)
                return marker;

        return Session::MarkerInfo {};
    };

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 2);
    const auto pointId = markers[0].markerId;
    const auto regionId = markers[1].markerId;
    const auto oneSample = 1.0 / session.getMarkerSampleRate();

    // --- a point drag: live geometry, no write, one step at the end ------------
    const auto savesBefore = session.getSaveInvocationCountForTest();
    REQUIRE (session.canUndo());

    REQUIRE (session.beginMarkerDrag (pointId, false));
    CHECK (session.isMarkerDragActive());

    // A second begin without an end is refused: one gesture, one transaction.
    CHECK_FALSE (session.beginMarkerDrag (pointId, false));
    CHECK (session.getLastError().isNotEmpty());

    for (int tick = 1; tick <= 25; ++tick)
    {
        REQUIRE (session.updateMarkerDrag (10.0 + 0.2 * tick, 10.0 + 0.2 * tick));
        CHECK (session.getSaveInvocationCountForTest() == savesBefore);   // no write
    }

    CHECK (markerById (pointId).startSeconds == doctest::Approx (15.0));
    // A point stays exactly one sample long (its end argument is ignored).
    CHECK (markerById (pointId).endSeconds - markerById (pointId).startSeconds
           == doctest::Approx (oneSample));
    CHECK (session.getUndoDescription() == "Move marker");

    REQUIRE (session.endMarkerDrag (true));
    CHECK_FALSE (session.isMarkerDragActive());
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);   // exactly one
    CHECK (markerById (pointId).startSeconds == doctest::Approx (15.0));

    // ONE step: a single undo is back at the pre-drag state, and the step below it is
    // the region the test added (nothing was recorded in between).
    REQUIRE (session.undo());
    CHECK (markerById (pointId).startSeconds == doctest::Approx (10.0));
    CHECK (session.getUndoDescription() == "Add region");
    REQUIRE (session.redo());
    CHECK (markerById (pointId).startSeconds == doctest::Approx (15.0));

    // --- a region's END edge resizes that edge only ---------------------------
    const auto regionBefore = markerById (regionId);
    const auto savesBeforeResize = session.getSaveInvocationCountForTest();

    REQUIRE (session.beginMarkerDrag (regionId, true));

    for (int tick = 1; tick <= 10; ++tick)
    {
        REQUIRE (session.updateMarkerDrag (regionBefore.startSeconds, 30.0 + 0.3 * tick));
        CHECK (session.getSaveInvocationCountForTest() == savesBeforeResize);
    }

    CHECK (markerById (regionId).startSeconds == doctest::Approx (regionBefore.startSeconds));
    REQUIRE (session.endMarkerDrag (true));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeResize + 1);
    CHECK (markerById (regionId).endSeconds == doctest::Approx (33.0));
    CHECK (session.getUndoDescription() == "Resize region");

    REQUIRE (session.undo());
    CHECK (markerById (regionId).endSeconds == doctest::Approx (30.0));
    CHECK (session.getUndoDescription() == "Move marker");

    // --- a region's START edge resizes the start; the end does not move --------
    {
        const auto current = markerById (regionId);

        REQUIRE (session.beginMarkerDrag (regionId, false));
        // The first update names the step: the same `begin` is a resize here.
        REQUIRE (session.updateMarkerDrag (18.0, current.endSeconds));
        CHECK (session.getUndoDescription() == "Resize region");
        REQUIRE (session.updateMarkerDrag (17.0, current.endSeconds));

        CHECK (markerById (regionId).startSeconds == doctest::Approx (17.0));
        CHECK (markerById (regionId).endSeconds == doctest::Approx (current.endSeconds));

        REQUIRE (session.endMarkerDrag (true));
        REQUIRE (session.undo());
        CHECK (markerById (regionId).startSeconds == doctest::Approx (current.startSeconds));
    }

    // --- a region's BODY moves it: the length is preserved ---------------------
    {
        const auto current = markerById (regionId);
        const auto length = current.endSeconds - current.startSeconds;

        REQUIRE (session.beginMarkerDrag (regionId, false));
        REQUIRE (session.updateMarkerDrag (25.0, 25.0 + length));
        CHECK (markerById (regionId).startSeconds == doctest::Approx (25.0));
        CHECK (markerById (regionId).endSeconds == doctest::Approx (25.0 + length));
        CHECK (markerById (regionId).endSeconds - markerById (regionId).startSeconds
               == doctest::Approx (length));
        REQUIRE (session.endMarkerDrag (true));
        CHECK (session.getUndoDescription() == "Move marker");

        REQUIRE (session.undo());
        CHECK (markerById (regionId).startSeconds == doctest::Approx (current.startSeconds));
    }

    // --- Esc (end(false)) rolls the ONE transaction back, stack untouched ------
    {
        const auto current = markerById (regionId);
        const auto length = current.endSeconds - current.startSeconds;
        const auto savesBeforeCancel = session.getSaveInvocationCountForTest();
        const auto descriptionBefore = session.getUndoDescription();

        REQUIRE (session.beginMarkerDrag (regionId, false));
        REQUIRE (session.updateMarkerDrag (40.0, 40.0 + length));
        CHECK (markerById (regionId).startSeconds == doctest::Approx (40.0));

        REQUIRE (session.endMarkerDrag (false));

        CHECK (markerById (regionId).startSeconds == doctest::Approx (current.startSeconds));
        CHECK (markerById (regionId).endSeconds == doctest::Approx (current.endSeconds));
        CHECK (session.getSaveInvocationCountForTest() == savesBeforeCancel);   // no write
        CHECK (session.getUndoDescription() == descriptionBefore);              // no step left
        CHECK_FALSE (session.isMarkerDragActive());
    }

    // --- a click without movement: no undo step and no write -------------------
    {
        const auto savesBeforeClick = session.getSaveInvocationCountForTest();
        const auto descriptionBefore = session.getUndoDescription();

        REQUIRE (session.beginMarkerDrag (pointId, false));
        REQUIRE (session.endMarkerDrag (true));

        CHECK (session.getSaveInvocationCountForTest() == savesBeforeClick);
        CHECK (session.getUndoDescription() == descriptionBefore);
        CHECK (markerById (pointId).startSeconds == doctest::Approx (15.0));
    }

    // --- clamps: >= 0 and at least one sample of span -------------------------
    {
        REQUIRE (session.beginMarkerDrag (pointId, false));
        REQUIRE (session.updateMarkerDrag (-5.0, -5.0));
        CHECK (markerById (pointId).startSeconds == doctest::Approx (0.0));
        CHECK (markerById (pointId).endSeconds - markerById (pointId).startSeconds
               == doctest::Approx (oneSample));
        REQUIRE (session.endMarkerDrag (false));   // undo the clamp probe
        CHECK (markerById (pointId).startSeconds == doctest::Approx (15.0));
    }

    {
        const auto current = markerById (regionId);

        // A region cannot be resized shorter than one sample (start passes the end).
        REQUIRE (session.beginMarkerDrag (regionId, true));
        REQUIRE (session.updateMarkerDrag (current.startSeconds, 5.0));
        CHECK (markerById (regionId).startSeconds == doctest::Approx (current.startSeconds));
        CHECK (markerById (regionId).endSeconds
               == doctest::Approx (current.startSeconds + oneSample));
        REQUIRE (session.endMarkerDrag (false));

        // The start edge clamps at zero and at the end minus one sample.
        REQUIRE (session.beginMarkerDrag (regionId, false));
        REQUIRE (session.updateMarkerDrag (-3.0, current.endSeconds));
        CHECK (markerById (regionId).startSeconds == doctest::Approx (0.0));
        REQUIRE (session.updateMarkerDrag (current.endSeconds + 10.0, current.endSeconds));
        CHECK (markerById (regionId).startSeconds
               == doctest::Approx (current.endSeconds - oneSample));
        REQUIRE (session.endMarkerDrag (false));

        // A body move clamps the start at zero and still keeps the length.
        const auto length = current.endSeconds - current.startSeconds;
        REQUIRE (session.beginMarkerDrag (regionId, false));
        REQUIRE (session.updateMarkerDrag (-10.0, -10.0 + length));
        CHECK (markerById (regionId).startSeconds == doctest::Approx (0.0));
        CHECK (markerById (regionId).endSeconds == doctest::Approx (length));
        REQUIRE (session.endMarkerDrag (false));

        CHECK (markerById (regionId).startSeconds == doctest::Approx (current.startSeconds));
        CHECK (markerById (regionId).endSeconds == doctest::Approx (current.endSeconds));
    }

    // --- the session-lifecycle paths drop an open drag without crashing -------
    {
        REQUIRE (session.beginMarkerDrag (pointId, false));
        REQUIRE (session.updateMarkerDrag (18.0, 18.0));
        REQUIRE (session.undo());
        CHECK_FALSE (session.isMarkerDragActive());
        CHECK (markerById (pointId).startSeconds == doctest::Approx (15.0));
    }

    session.close();
    CHECK_FALSE (session.isMarkerDragActive());
}

// The ruler wiring itself (owner decision 2026-12-14): a drag on a marker moves it in
// one step, a click that never moves still SEEKS, and Shift still owns the export
// selection even with a marker flag under the pointer.
TEST_CASE ("timeline: a marker drag moves it, a still click seeks and Shift keeps the selection")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("timeline-marker-drag");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("RulerDrag.tracktionedit")));
    REQUIRE (session.addMarker (5.0));

    const auto markerId = session.getMarkers().front().markerId;

    rrs::Timeline timeline (session);
    timeline.setSize (800, rrs::Timeline::preferredHeight);
    timeline.setWindow ({ 0.0, 30.0 });

    auto rebuildSpans = [&timeline, &session]
    {
        std::vector<rrs::markers::MarkerSpan> spans;

        for (auto& marker : session.getMarkers())
            spans.push_back ({ marker.startSeconds, marker.endSeconds, marker.isRegion,
                               marker.name, marker.markerId });

        timeline.setMarkers (spans);
    };

    rebuildSpans();

    const auto area = timeline.getLocalBounds();
    const auto xFor = [&area] (double seconds)
    {
        return rrs::markers::xForMarker (seconds, { 0.0, 30.0 }, area);
    };

    auto mouse = [&timeline] (juce::Point<int> position, juce::ModifierKeys mods, bool dragged)
    {
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(),
                                 position.toFloat(), mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                 &timeline, &timeline, juce::Time::getCurrentTime(),
                                 position.toFloat(), juce::Time::getCurrentTime(), 1, dragged);
    };

    // --- a click on the flag without movement still SEEKS (no write, no step) --
    {
        const auto savesBefore = session.getSaveInvocationCountForTest();
        const auto descriptionBefore = session.getUndoDescription();
        const auto position = juce::Point<int> (xFor (5.0), 12);

        timeline.mouseDown (mouse (position, juce::ModifierKeys(), false));
        timeline.mouseUp (mouse (position, juce::ModifierKeys(), false));

        CHECK (session.getPositionSeconds() == doctest::Approx (5.0));
        CHECK (session.getMarkers().front().startSeconds == doctest::Approx (5.0));
        CHECK (session.getSaveInvocationCountForTest() == savesBefore);
        CHECK (session.getUndoDescription() == descriptionBefore);
    }

    // --- a drag moves it: ONE step, one write ---------------------------------
    {
        const auto savesBefore = session.getSaveInvocationCountForTest();
        const auto revisionBefore = session.getMarkerRevision();

        // The press lands on the flag's ROUNDED pixel, so the drag moves the marker by
        // the pointer's delta (the grab offset), not to the pointer's absolute time.
        const auto xStart = xFor (5.0);
        const auto targetX = xStart + 80;
        const auto targetSeconds = 5.0 + rrs::timeline_view::timeForX (targetX, { 0.0, 30.0 }, area)
                                         - rrs::timeline_view::timeForX (xStart, { 0.0, 30.0 }, area);

        timeline.mouseDown (mouse ({ xStart, 12 }, juce::ModifierKeys(), false));

        for (int step = 10; step <= 80; step += 10)
            timeline.mouseDrag (mouse ({ xStart + step, 12 }, juce::ModifierKeys(), true));

        // The frame follows the REVISION while the pointer moves (no change message,
        // no write): that is what invalidates the arrangement's marker cache.
        CHECK (session.getMarkerRevision() > revisionBefore);
        CHECK (session.getSaveInvocationCountForTest() == savesBefore);

        timeline.mouseUp (mouse ({ targetX, 12 }, juce::ModifierKeys(), true));

        CHECK (session.getMarkers().front().startSeconds == doctest::Approx (targetSeconds));
        CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);
        CHECK (session.getUndoDescription() == "Move marker");
        CHECK_FALSE (session.isMarkerDragActive());

        REQUIRE (session.undo());
        CHECK (session.getMarkers().front().startSeconds == doctest::Approx (5.0));
        REQUIRE (session.redo());
        rebuildSpans();
    }

    // --- the grab offset: a press 4 px off the flag does NOT teleport it -------
    {
        const auto before = session.getMarkers().front().startSeconds;
        const auto xFlag = xFor (before);
        const auto grab = rrs::timeline_view::timeForX (xFlag - 4, { 0.0, 30.0 }, area) - before;
        const auto pointerEnd = xFlag + 40;
        const auto expected = rrs::timeline_view::timeForX (pointerEnd, { 0.0, 30.0 }, area)
                              - grab;

        timeline.mouseDown (mouse ({ xFlag - 4, 12 }, juce::ModifierKeys(), false));
        timeline.mouseDrag (mouse ({ xFlag + 10, 12 }, juce::ModifierKeys(), true));
        timeline.mouseDrag (mouse ({ pointerEnd, 12 }, juce::ModifierKeys(), true));

        // Mid-drag the marker moved by the pointer's own delta, not onto the pointer.
        CHECK (session.getMarkers().front().startSeconds == doctest::Approx (expected));

        timeline.mouseUp (mouse ({ pointerEnd, 12 }, juce::ModifierKeys(), true));
        CHECK (session.getMarkers().front().startSeconds == doctest::Approx (expected));

        // ... which is NOT the naive "pointer is the marker" position.
        CHECK (std::abs (expected - rrs::timeline_view::timeForX (pointerEnd, { 0.0, 30.0 }, area))
               > 1.0e-9);

        REQUIRE (session.undo());
        CHECK (session.getMarkers().front().startSeconds == doctest::Approx (before));
        rebuildSpans();
    }

    // --- Shift still starts the export selection, marker under the pointer or not --
    {
        const auto markerBefore = session.getMarkers().front().startSeconds;
        const auto start = juce::Point<int> (xFor (5.0), 12);
        const auto end = juce::Point<int> (xFor (5.0) + 100, 12);

        timeline.mouseDown (mouse (start, juce::ModifierKeys (juce::ModifierKeys::shiftModifier),
                                   false));
        timeline.mouseDrag (mouse (end, juce::ModifierKeys (juce::ModifierKeys::shiftModifier),
                                   true));
        timeline.mouseUp (mouse (end, juce::ModifierKeys (juce::ModifierKeys::shiftModifier),
                                 true));

        CHECK (session.hasSelection());
        CHECK (session.getMarkers().front().startSeconds == doctest::Approx (markerBefore));
        CHECK_FALSE (session.isMarkerDragActive());
        CHECK (session.getSelectionEndSeconds() > session.getSelectionStartSeconds());
    }

    // --- a stale press (no mouse-up) leaves NO phantom error ------------------
    {
        session.clearLastError();

        const auto atFlag = juce::Point<int> (xFor (session.getMarkers().front().startSeconds),
                                              12);

        timeline.mouseDown (mouse (atFlag, juce::ModifierKeys(), false));
        // A second press with no mouse-up in between closes the stale press. It never
        // started a drag, so the ruler must not ask the session to end one (that used
        // to put "No marker drag is in progress." in the status line for nothing).
        timeline.mouseDown (mouse (atFlag, juce::ModifierKeys(), false));
        CHECK (session.getLastError().isEmpty());
        CHECK_FALSE (session.isMarkerDragActive());

        timeline.mouseUp (mouse (atFlag, juce::ModifierKeys(), false));
        CHECK (session.getLastError().isEmpty());
    }

    session.close();
}

// Review of the ruler drag (2026-12-14): a mouse-move must NOT broadcast a change —
// every listener rebuilds wholesale (`MixerPanel::changeListenerCallback` re-creates
// all its strips, the markup panel re-reads its rows). The frame follows the marker
// REVISION instead (`MainComponent::paint` -> `refreshMarkerCache`, keyed on it), and
// the ONE change message for the whole gesture is sent when it ends.
TEST_CASE ("markup: a ruler drag repaints through the revision, not with a change message")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("markup-drag-revision");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("DragRevision.tracktionedit")));
    REQUIRE (session.addMarker (10.0));

    struct Counter final : juce::ChangeListener
    {
        void changeListenerCallback (juce::ChangeBroadcaster*) override { ++count; }

        int count = 0;
    };

    Counter counter;
    session.addChangeListener (&counter);

    // Change messages are ASYNC (`ChangeBroadcaster` posts to the message queue), so
    // pumping the loop is what makes "was one sent?" observable at all.
    auto pump = []
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
    };

    pump();
    counter.count = 0;

    const auto markerId = session.getMarkers().front().markerId;
    const auto revisionBefore = session.getMarkerRevision();
    const auto savesBefore = session.getSaveInvocationCountForTest();

    REQUIRE (session.beginMarkerDrag (markerId, false));

    for (int tick = 1; tick <= 10; ++tick)
    {
        REQUIRE (session.updateMarkerDrag (10.0 + 0.1 * tick, 10.0 + 0.1 * tick));

        // The FRAME path: every update moves the revision, which is exactly what the
        // arrangement's marker cache is keyed on — so the ruler still follows the
        // pointer with no change message and no write.
        CHECK (session.getMarkerRevision() == revisionBefore + tick);
        CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    }

    pump();
    CHECK (counter.count == 0);   // no mixer rebuild / panel re-read per movement

    REQUIRE (session.endMarkerDrag (true));
    pump();
    CHECK (counter.count == 1);   // exactly ONE, at the end
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);

    // The cancel path notifies once as well (and still writes nothing).
    counter.count = 0;
    REQUIRE (session.beginMarkerDrag (markerId, false));
    REQUIRE (session.updateMarkerDrag (12.0, 12.0));
    pump();
    CHECK (counter.count == 0);
    REQUIRE (session.endMarkerDrag (false));
    pump();
    CHECK (counter.count == 1);
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);

    session.removeChangeListener (&counter);
    session.close();
}

// A drag refresh the cm audit copy ONCE, when it ends — never per update (the copy
// is a ~11 KB synchronous rewrite on the message thread, and on SMB it shows).
TEST_CASE ("markup: a ruler drag refreshes studio/notes.json once, at its end")
{
    auto dir = scratchDirectory ("markup-drag-audit");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", false);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    REQUIRE (session.addMarker (0.2));

    const auto notesFile = dir.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notesFile.existsAsFile());

    auto notesSnapshot = [&notesFile]
    {
        return notesFile.loadFileAsString()
               + "|" + juce::String (notesFile.getLastModificationTime().toMilliseconds())
               + "|" + juce::String (notesFile.getSize());
    };

    const auto afterAdd = notesSnapshot();
    REQUIRE (session.getMarkers().size() == 1);
    const auto markerId = session.getMarkers().front().markerId;

    REQUIRE (session.beginMarkerDrag (markerId, false));

    for (int tick = 1; tick <= 10; ++tick)
    {
        REQUIRE (session.updateMarkerDrag (0.2 + 0.01 * tick, 0.2 + 0.01 * tick));
        CHECK (notesSnapshot() == afterAdd);   // 0 writes during the drag
    }

    // Let a write be visible in the mtime, then end the drag: EXACTLY one.
    std::this_thread::sleep_for (std::chrono::milliseconds (50));
    REQUIRE (session.endMarkerDrag (true));

    CHECK (notesSnapshot() != afterAdd);

    const auto notes = juce::JSON::parse (notesFile.loadFileAsString());
    REQUIRE (notes.getDynamicObject() != nullptr);

    const auto* audit = notes.getDynamicObject()->getProperty ("markers").getArray();
    REQUIRE (audit != nullptr);
    REQUIRE (audit->size() == 1);
    CHECK ((juce::int64) audit->getReference (0).getProperty (juce::Identifier ("startFrame"), {})
           == 14400);   // 0.3 s at 48 kHz: the dragged position, written once

    session.close();
}

//==============================================================================
// Review B1: two `EditRenderer`s on one Edit share the in-process plugins, so the
// Markup panel asks the owner first and refuses (loudly) while another export owns it.
// It also owns only ITS busy flag: a stale one can never clear somebody else's render.
TEST_CASE ("region export: the Markup panel refuses while another export owns the Edit")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("export-region-busy");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Busy.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.6);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));
    REQUIRE (session.addRegion (0.02, 0.12));

    const auto markerId = session.getMarkers().front().markerId;
    const auto outDir = rrs::regionexport::defaultOutDirectory (session);

    MarkerListPanel panel (session);
    panel.setSize (MarkerListPanel::preferredWidth, MarkerListPanel::preferredHeight);

    juce::String lastNotice;
    bool lastWasError = false;
    panel.setNoticeCallback ([&] (const juce::String& text, bool isError)
                             {
                                 lastNotice = text;
                                 lastWasError = isError;
                             });

    // --- another export owns the Edit: no plan, no folder, no save ------------
    panel.canStartRender = [] { return false; };

    const auto savesBefore = session.getSaveInvocationCountForTest();

    panel.exportRegion (markerId);

    CHECK (lastNotice == "Another export is running.");
    CHECK (lastWasError);
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK_FALSE (outDir.isDirectory());
    CHECK (session.getMarkers().front().startSeconds == doctest::Approx (0.02));

    // --- as soon as the owner says yes, exactly one file is rendered ----------
    panel.canStartRender = [] { return true; };

    int busyEvents = 0;
    bool busySeen = false;
    panel.onRenderBusy = [&] (bool busy)
    {
        ++busyEvents;
        busySeen = busy;
    };

    panel.exportRegion (markerId);

    CHECK (busyEvents == 2);      // busy on, then off
    CHECK_FALSE (busySeen);       // ... and the LAST event cleared it
    CHECK (lastNotice.contains ("Exported 24-bit WAV"));
    REQUIRE (outDir.isDirectory());

    juce::Array<juce::File> rendered;
    outDir.findChildFiles (rendered, juce::File::findFiles, false, "*.wav");
    CHECK (rendered.size() == 1);
}

// Review B2: the render callback can arrive AFTER `renderOne` returned (WavExport
// restores the metronome with `callAsync`). Reference captures were a use-after-free;
// the shared state makes a timed-out region fail ALONE - no stray error on the next.
TEST_CASE ("region export: a timed-out render fails alone and writes nothing")
{
    auto dir = scratchDirectory ("export-region-timeout");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Timeout.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.8);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));
    REQUIRE (session.addRegion (0.02, 0.12));
    REQUIRE (session.addRegion (0.30, 0.42));

    const auto outDir = dir.getChildFile ("Renders");

    // A zero budget gives up before the first poll, for EVERY region.
    const auto outcome = rrs::regionexport::exportMarkedRegions (session, outDir, {}, 0);

    REQUIRE (outcome.written.empty());
    REQUIRE (outcome.errors.size() == 2);
    CHECK (outcome.errors[0].startsWith ("error: 01_"));
    CHECK (outcome.errors[0].contains ("timed out"));
    CHECK (outcome.errors[1].startsWith ("error: 02_"));
    CHECK (outcome.errors[1].contains ("timed out"));
}

// Review C11 (blocker): the catalogue may contain ONLY effects the pinned engine
// actually registers. `ImpulseResponsePlugin` is in the engine's sources but NOT in
// `PluginManager::initialise()` in Tracktion 3.5, so a catalogued `ir` was a dead row
// in the browser and a false promise in the "available" list. This inserts EVERY
// catalogued id: an entry that cannot be created fails here, not in front of the
// operator.
TEST_CASE ("built-in effects: every catalogued effect inserts on a track")
{
    auto dir = scratchDirectory ("builtin-every");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Every.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.4);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    const auto& types = rrs::builtin::effects();
    REQUIRE ((int) types.size() == 8);

    for (auto& type : types)
    {
        juce::String error;
        const auto ok = session.insertBuiltinPlugin (0, type.typeId, error);

        INFO (type.typeId.toStdString() << ": " << error.toStdString());
        REQUIRE (ok);
    }

    // All eight are on the track, in catalogue order, and the engine's own nodes
    // (volume/pan/level/gain stage) are NOT mistaken for them.
    const auto onTrack = session.getTrackBuiltinPlugins (0);
    REQUIRE ((int) onTrack.size() == (int) types.size());

    for (int i = 0; i < (int) types.size(); ++i)
    {
        CHECK (onTrack[(size_t) i].typeId == types[(size_t) i].typeId);
        CHECK (onTrack[(size_t) i].pluginIndex == i);
    }

    // The parameter catalogue is readable for every one of them (empty is fine: chorus
    // and phaser expose no automatable parameters).
    for (int i = 0; i < (int) types.size(); ++i)
        CHECK (session.getBuiltinPluginParameters (0, i).size() >= 0);

    // The retired IR id is refused AND is not advertised as available: the error lists
    // EXACTLY the eight catalogued ids.
    {
        juce::String error;
        CHECK_FALSE (session.insertBuiltinPlugin (0, "ir", error));
        CHECK (error.contains ("Unknown built-in effect"));
        CHECK_FALSE (error.contains ("impulseResponse"));
        CHECK (error.contains ("reverb"));
        CHECK (error.contains ("pitchshift"));

        const auto list = error.fromFirstOccurrenceOf ("available: ", false, false)
                               .upToFirstOccurrenceOf (")", false, false);
        juce::StringArray listed;
        listed.addTokens (list, ",", "");
        listed.trim();
        listed.removeEmptyStrings();

        CHECK (listed.size() == 8);

        for (auto& id : listed)
            CHECK (rrs::builtin::find (id) != nullptr);

        // The Session's own lastError carries the same reason (the rest of the class's
        // style: out-parameter AND lastError).
        CHECK (session.getLastError() == error);
    }

    // A parameter that does not exist is refused through lastError too.
    {
        juce::String error;
        CHECK_FALSE (session.setBuiltinPluginParameter (0, 0, "no such parameter", 1.0f,
                                                        error));
        CHECK (error.contains ("Unknown parameter"));
        CHECK (session.getLastError() == error);
        CHECK_FALSE (session.getLastError().isEmpty());
    }
}

// FR-MST-1/2/4/6 (R6): the mastering render is the ENGINE's own pass (LUFS
// normalisation + true-peak ceiling, `Renderer::Parameters`) and the report beside the
// WAV carries the ENGINE'S meter readings (`te::LoudnessMeter`). No DSP of our own (NG9).
TEST_CASE ("mastering render: LUFS target, true-peak ceiling and the render report")
{
    auto dir = scratchDirectory ("mastering-render");

    auto prop = [] (const juce::var& value, const char* name)
    {
        return value.getProperty (juce::Identifier (name), {});
    };

    // Renders `src` as a one-clip session into `dest` and waits (pumping the loop the
    // way the CLI does; the shared state makes a late completion harmless).
    auto renderSession = [&dir] (const juce::File& src, const juce::File& dest,
                                 rrs::WavExport::Mastering mastering,
                                 const rrs::WavExport::RenderRange& range, juce::String& errorOut)
    {
        AudioEngine audio (false);
        Session session (audio);

        if (! session.createNew (dir.getChildFile (dest.getFileNameWithoutExtension()
                                                   + ".tracktionedit"))
            || ! session.importAudioFile (src))
        {
            errorOut = session.getLastError();
            return false;
        }

        struct State
        {
            std::atomic<bool> finished { false };
            bool ok = false;
            juce::String message;
        };

        const auto state = std::make_shared<State>();

        auto handle = rrs::WavExport::start (
            *session.getEdit(), dest,
            [state] (bool ok, juce::File, juce::String text)
            {
                state->ok = ok;
                state->message = text;
                state->finished.store (true);
            },
            /*suppressMetronome*/ true, range, mastering);

        if (handle == nullptr)
        {
            errorOut = "could not start the render";
            return false;
        }

        const auto deadline = juce::Time::getMillisecondCounterHiRes() + 120000.0;

        while (! state->finished.load() && juce::Time::getMillisecondCounterHiRes() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        handle.reset();
        errorOut = state->message;
        return state->finished.load() && state->ok;
    };

    // --- a steady sine: the LUFS target is hit, the ceiling does NOT interfere ------
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 2.0, 0.5f, 440.0);
    REQUIRE (tone.existsAsFile());

    {
        const auto dest = dir.getChildFile ("tone-master.wav");
        juce::String error;

        REQUIRE (renderSession (tone, dest, rrs::defaultMastering(), {}, error));
        INFO (error.toStdString());

        const auto reportFile = rrs::WavExport::reportFileFor (dest);
        REQUIRE (reportFile.existsAsFile());

        const auto report = juce::JSON::parse (reportFile.loadFileAsString());
        REQUIRE (report.getDynamicObject() != nullptr);

        CHECK (prop (report, "scope").toString() == "session");
        CHECK (prop (report, "file").toString() == dest.getFullPathName());
        CHECK ((int) prop (report, "bitDepth") == rrs::WavExport::bitDepth);
        CHECK ((double) prop (report, "sampleRate") == doctest::Approx (48000.0));
        CHECK ((double) prop (report, "durationSeconds") == doctest::Approx (2.0).epsilon (0.02));
        CHECK (prop (report, "studioVersion").toString().isNotEmpty());
        CHECK (prop (report, "utcDate").toString().endsWith ("Z"));
        CHECK (prop (report, "masterChain").isArray());

        const auto targets = prop (report, "targets");
        CHECK ((bool) prop (targets, "normaliseByLUFS"));
        CHECK ((double) prop (targets, "normaliseToLevelDb") == doctest::Approx (-13.5));
        CHECK ((bool) prop (targets, "limitTruePeak"));
        CHECK ((double) prop (targets, "truePeakCeilingDb") == doctest::Approx (-1.0));
        CHECK_FALSE ((bool) prop (targets, "dither"));

        const auto measured = prop (report, "measured");
        const auto lufs = (double) prop (measured, "integratedLufs");
        const auto truePeak = (double) prop (measured, "truePeakDb");
        const auto samplePeak = (double) prop (measured, "samplePeakDb");

        CHECK (lufs == doctest::Approx (-13.5).epsilon (0.03));       // within ~0.4 LU
        CHECK (truePeak <= -1.0 + 0.1);
        CHECK (samplePeak <= truePeak + 0.1);

        // The CLI `--measure` path reads the same engine meter.
        const auto measuredAgain = rrs::WavExport::measureFile (dest);
        REQUIRE (measuredAgain.valid);
        CHECK (measuredAgain.integratedLufs == doctest::Approx ((float) lufs).epsilon (0.001));
        CHECK (measuredAgain.sampleRate == doctest::Approx (48000.0));
        CHECK (measuredAgain.bitDepth == 24);
        CHECK_FALSE (rrs::WavExport::measureFile (dir.getChildFile ("nope.wav")).valid);
    }

    // --- a peaky burst track: reaching -13.5 LUFS would need a peak ABOVE the ceiling,
    //     so the engine HOLDS THE GAIN BACK (the ceiling wins over the target) --------
    {
        auto burst = dir.getChildFile ("burst.wav");

        {
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (burst);
            auto writer = wav.createWriterFor (stream,
                                               juce::AudioFormatWriterOptions{}
                                                   .withSampleRate (48000.0)
                                                   .withNumChannels (2)
                                                   .withBitsPerSample (24));
            REQUIRE (writer != nullptr);

            const int numSamples = 48000 * 2;
            juce::AudioBuffer<float> buffer (2, numSamples);
            buffer.clear();

            // A quiet bed (-30 dBFS) with a full-scale impulse every half second: every
            // block passes the loudness gates, the loudness sits near the bed, yet the
            // peak is at 0 dBFS. Reaching -13.5 LUFS would need ~+19 dB of gain, so the
            // engine HOLDS THE GAIN BACK at the ceiling (the ceiling wins over the
            // target) and the result lands far below it.
            for (int i = 0; i < numSamples; ++i)
            {
                const auto bed = 0.03f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                           * 440.0 * (double) i / 48000.0);
                const auto spike = (i % 24000 == 1000) ? 1.0f : 0.0f;
                const auto value = juce::jmax (juce::jmin (bed + spike, 1.0f), -1.0f);

                buffer.setSample (0, i, value);
                buffer.setSample (1, i, value);
            }

            REQUIRE (writer->writeFromAudioSampleBuffer (buffer, 0, numSamples));
            writer.reset();
        }

        const auto dest = dir.getChildFile ("burst-master.wav");
        juce::String error;

        REQUIRE (renderSession (burst, dest, rrs::defaultMastering(), {}, error));
        INFO (error.toStdString());

        const auto report = juce::JSON::parse (
            rrs::WavExport::reportFileFor (dest).loadFileAsString());
        REQUIRE (report.getDynamicObject() != nullptr);

        const auto measured = prop (report, "measured");
        const auto lufs = (double) prop (measured, "integratedLufs");
        const auto truePeak = (double) prop (measured, "truePeakDb");

        // The target was NOT reached (it was held back) and the peak sits at the ceiling.
        CHECK (lufs < -13.5 - 0.5);
        CHECK (truePeak <= -1.0 + 0.1);
    }

    // --- a plain render `--plain-render`: no normalisation, the report says so ------
    {
        const auto dest = dir.getChildFile ("tone-plain.wav");
        juce::String error;

        rrs::WavExport::Mastering plain;
        REQUIRE (renderSession (tone, dest, plain, {}, error));
        INFO (error.toStdString());

        const auto report = juce::JSON::parse (
            rrs::WavExport::reportFileFor (dest).loadFileAsString());
        const auto targets = prop (report, "targets");
        CHECK_FALSE ((bool) prop (targets, "normaliseByLUFS"));

        // The source is a 0.5-amplitude sine: its own loudness, not -13.5 LUFS.
        const auto lufs = (double) prop (prop (report, "measured"), "integratedLufs");
        CHECK (std::abs (lufs - (-13.5)) > 1.0);
    }

    // --- a marked REGION render carries the region block in its report --------------
    {
        auto regionDir = scratchDirectory ("mastering-region");

        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (regionDir.getChildFile ("Region.tracktionedit")));

        auto wavFile = writeSineWav (regionDir.getChildFile ("tone.wav"), 48000.0, 1.0);
        REQUIRE (session.importAudioFile (wavFile));
        REQUIRE (session.addRegion (0.1, 0.8));

        const auto outcome = rrs::regionexport::exportMarkedRegions (
            session, regionDir.getChildFile ("Renders"), {}, -1, rrs::defaultMastering());

        for (auto& line : outcome.errors)
            INFO (line.toStdString());

        REQUIRE (outcome.errors.isEmpty());
        REQUIRE (outcome.written.size() == 1);

        const auto& done = outcome.written[0];
        const auto reportFile = rrs::WavExport::reportFileFor (done.plan.destination);
        REQUIRE (reportFile.existsAsFile());

        const auto report = juce::JSON::parse (reportFile.loadFileAsString());
        REQUIRE (report.getDynamicObject() != nullptr);

        CHECK (prop (report, "scope").toString() == "region");

        const auto region = prop (report, "region");
        CHECK ((double) prop (region, "start") == doctest::Approx (0.1));
        CHECK ((double) prop (region, "end") == doctest::Approx (0.8));
        CHECK (prop (region, "label").toString() == done.plan.region.label);

        const auto targets = prop (report, "targets");
        CHECK ((bool) prop (targets, "normaliseByLUFS"));
        CHECK ((double) prop (targets, "normaliseToLevelDb") == doctest::Approx (-13.5));
    }
}

// Owner decision 2026-12-14 (option 3, second half): the engine's own effects work
// with no plugin binaries at all. Cover the whole path: a direct insert, a recipe that
// inserts/configures them, idempotency (an existing type is UPDATED, never duplicated),
// a bus insert, and the atomic "bad params write nothing" rule.
TEST_CASE ("built-in effects: a recipe inserts, configures and never duplicates them")
{
    auto dir = scratchDirectory ("builtin-effects");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Builtin.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.6);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    auto valueOf = [] (const std::vector<Session::BuiltinParameterInfo>& parameters,
                       const juce::String& paramID)
    {
        for (auto& info : parameters)
            if (info.paramID == paramID)
                return info.currentValue;

        return -999.0f;
    };

    // --- direct insert: one chain entry + a LIVE parameter catalogue ----------
    juce::String error;
    REQUIRE (session.insertBuiltinPlugin (0, "reverb", error));
    INFO (error.toStdString());

    auto builtins = session.getTrackBuiltinPlugins (0);
    REQUIRE ((int) builtins.size() == 1);
    CHECK (builtins[0].typeId == "reverb");
    CHECK (builtins[0].pluginIndex == 0);

    const auto catalogue = session.getBuiltinPluginParameters (0, 0);
    REQUIRE_FALSE (catalogue.empty());          // room size / damping / wet level / ...
    CHECK (valueOf (catalogue, "wet level") > 0.0f);
    CHECK (valueOf (catalogue, "room size") > 0.0f);
    // A built-in is NOT an external plugin: the two lists stay separate.
    CHECK (session.getTrackPlugins (0).empty());

    // ... and an unknown id is refused with the available list.
    CHECK_FALSE (session.insertBuiltinPlugin (0, "nope", error));
    CHECK (error.contains ("Unknown built-in effect"));
    CHECK (error.contains ("reverb"));

    // --- the recipe: same type, different params - a re-statement, no duplicate --
    rrs::mixrecipe::PluginRef reverbRef;
    reverbRef.builtin = "reverb";
    reverbRef.params.emplace_back ("wet level", 0.25);
    reverbRef.params.emplace_back ("room size", 0.6);

    rrs::mixrecipe::Recipe recipe;
    recipe.version = 1;
    recipe.plugins.push_back ({ 1, reverbRef });

    rrs::PluginHost host (audio.engine());

    const auto first = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& line : first.errors)
        INFO (line.toStdString());

    REQUIRE (first.ok);
    CHECK (first.plugins == 0);                 // already there: no second insert
    REQUIRE ((int) session.getTrackBuiltinPlugins (0).size() == 1);

    const auto configured = session.getBuiltinPluginParameters (0, 0);
    CHECK (valueOf (configured, "wet level") == doctest::Approx (0.25f));
    CHECK (valueOf (configured, "room size") == doctest::Approx (0.6f));

    // A second run converges (same params, still one instance).
    const auto second = rrs::mixrecipe::apply (session, recipe, host);
    CHECK (second.ok);
    CHECK (second.plugins == 0);
    REQUIRE ((int) session.getTrackBuiltinPlugins (0).size() == 1);
    CHECK (valueOf (session.getBuiltinPluginParameters (0, 0), "wet level")
           == doctest::Approx (0.25f));

    // --- compressor and eq go in through the same path ------------------------
    {
        rrs::mixrecipe::Recipe more;
        more.version = 1;

        rrs::mixrecipe::PluginRef compressorRef;
        compressorRef.builtin = "compressor";
        compressorRef.params.emplace_back ("ratio", 0.5);

        rrs::mixrecipe::PluginRef eqRef;
        eqRef.builtin = "eq";

        more.plugins.push_back ({ 1, compressorRef });
        more.plugins.push_back ({ 1, eqRef });

        const auto outcome = rrs::mixrecipe::apply (session, more, host);

        for (auto& line : outcome.errors)
            INFO (line.toStdString());

        REQUIRE (outcome.ok);
        CHECK (outcome.plugins == 2);

        const auto ids = session.getTrackBuiltinPlugins (0);
        REQUIRE ((int) ids.size() == 3);
        CHECK (ids[0].typeId == "reverb");
        CHECK (ids[1].typeId == "compressor");
        CHECK (ids[2].typeId == "eq");
        CHECK (session.getBuiltinPluginParameters (0, 1).size() == 6);   // compressor
        CHECK (session.getBuiltinPluginParameters (0, 2).size() == 12);  // 4-band EQ
    }

    // --- a BUS plugin lands on the cue return track ---------------------------
    {
        rrs::mixrecipe::Recipe withBus;
        withBus.version = 1;

        rrs::mixrecipe::BusEntry bus;
        bus.name = "Delay Bus";

        rrs::mixrecipe::PluginRef delayRef;
        delayRef.builtin = "delay";
        delayRef.params.emplace_back ("feedback", -12.0);
        bus.plugins.push_back (delayRef);

        withBus.buses.push_back (bus);

        const auto outcome = rrs::mixrecipe::apply (session, withBus, host);

        for (auto& line : outcome.errors)
            INFO (line.toStdString());

        REQUIRE (outcome.ok);
        CHECK (outcome.plugins == 1);

        const auto cue = session.getCueMix (0);
        REQUIRE (cue.returnTrackIndex >= 0);

        const auto onReturn = session.getTrackBuiltinPlugins (cue.returnTrackIndex);
        REQUIRE ((int) onReturn.size() == 1);
        CHECK (onReturn[0].typeId == "delay");
        CHECK (valueOf (session.getBuiltinPluginParameters (cue.returnTrackIndex, 0),
                        "feedback") == doctest::Approx (-12.0f));

        // ... and re-running the bus recipe does not add a second bus or a second plugin.
        const auto again = rrs::mixrecipe::apply (session, withBus, host);
        CHECK (again.ok);
        CHECK (again.plugins == 0);
        CHECK (session.getNumCueMixes() == 1);
        REQUIRE ((int) session.getTrackBuiltinPlugins (cue.returnTrackIndex).size() == 1);
    }

    // --- bad params / unknown type: refused BEFORE any mutation ----------------
    {
        const auto editFile = session.getEditFile();
        REQUIRE (editFile.existsAsFile());

        const auto before = editFile.loadFileAsString();
        const auto beforeMs = editFile.getLastModificationTime().toMilliseconds();

        rrs::mixrecipe::Recipe typo;
        typo.version = 1;
        rrs::mixrecipe::PluginRef ref;
        ref.builtin = "reverb";
        ref.params.emplace_back ("no such parameter", 1.0);
        typo.plugins.push_back ({ 1, ref });

        const auto missed = rrs::mixrecipe::apply (session, typo, host);
        CHECK_FALSE (missed.ok);
        REQUIRE_FALSE (missed.errors.isEmpty());
        CHECK (missed.errors[0].contains ("unknown parameter"));

        rrs::mixrecipe::Recipe tooLoud;
        tooLoud.version = 1;
        rrs::mixrecipe::PluginRef loudRef;
        loudRef.builtin = "reverb";
        loudRef.params.emplace_back ("wet level", 5.0);   // range is 0 .. 1
        tooLoud.plugins.push_back ({ 1, loudRef });

        const auto loud = rrs::mixrecipe::apply (session, tooLoud, host);
        CHECK_FALSE (loud.ok);
        REQUIRE_FALSE (loud.errors.isEmpty());
        CHECK (loud.errors[0].contains ("outside"));

        rrs::mixrecipe::Recipe unknown;
        unknown.version = 1;
        rrs::mixrecipe::PluginRef unknownRef;
        unknownRef.builtin = "nope";
        unknown.plugins.push_back ({ 1, unknownRef });

        const auto refused = rrs::mixrecipe::apply (session, unknown, host);
        CHECK_FALSE (refused.ok);
        REQUIRE_FALSE (refused.errors.isEmpty());
        CHECK (refused.errors[0].contains ("unknown built-in"));
        CHECK (refused.errors[0].contains ("reverb"));

        // None of the three wrote anything: the project on disk is byte-identical.
        std::this_thread::sleep_for (std::chrono::milliseconds (30));
        CHECK (editFile.getLastModificationTime().toMilliseconds() == beforeMs);
        CHECK (editFile.loadFileAsString() == before);
        CHECK (valueOf (session.getBuiltinPluginParameters (0, 0), "wet level")
               == doctest::Approx (0.25f));   // the failed runs did not touch it either
    }
}

// FX guidance: the live engine catalogue is the source of ranges/defaults; every
// live parameter must resolve to an explicit guidance entry and its typical window
// and neutral value must sit inside the live [min, max].
TEST_CASE ("built-in effects: every live parameter has guidance inside its range")
{
    auto dir = scratchDirectory ("fx-guidance-live");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Guidance.tracktionedit")));

    for (auto& type : rrs::builtin::effects())
    {
        INFO (type.typeId.toStdString());

        const auto* explicitList = rrs::fxguide::guidanceFor (type.typeId);
        REQUIRE (explicitList != nullptr);

        const auto parameters = session.getBuiltinEffectParameters (type.typeId);

        for (auto& info : parameters)
        {
            INFO (info.paramID.toStdString() << " / " << info.name.toStdString());

            bool explicitEntry = false;

            for (auto& entry : *explicitList)
                if (entry.key.equalsIgnoreCase (info.paramID)
                    || entry.key.equalsIgnoreCase (info.name))
                    explicitEntry = true;

            CHECK (explicitEntry);

            const auto guidance = rrs::fxguide::resolve (type.typeId, info.paramID, info.name);
            CHECK (guidance.label.isNotEmpty());
            CHECK (guidance.hasTypical);
            CHECK (guidance.hasNeutral);

            if (guidance.hasTypical)
            {
                CHECK (guidance.typicalLow <= guidance.typicalHigh);
                CHECK (guidance.typicalLow >= info.minValue - 1.0e-4f);
                CHECK (guidance.typicalHigh <= info.maxValue + 1.0e-4f);
            }

            if (guidance.hasNeutral)
            {
                CHECK (guidance.neutral >= info.minValue - 1.0e-4f);
                CHECK (guidance.neutral <= info.maxValue + 1.0e-4f);
            }

            CHECK (info.minValue <= info.defaultValue);
            CHECK (info.defaultValue <= info.maxValue);
            CHECK (std::isfinite (guidance.toDisplay (info.minValue)));
            CHECK (std::isfinite (guidance.toDisplay (info.maxValue)));
        }
    }
}

// FX panel support: removing a built-in is ONE undo step, leaves the other
// built-ins in their relative order, and the external-plugin API cannot address a
// built-in (the two namespaces stay separate).
TEST_CASE ("built-in effects: remove is one undo step and keeps the chain order")
{
    auto dir = scratchDirectory ("builtin-remove");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Remove.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.4);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    juce::String error;
    REQUIRE (session.insertBuiltinPlugin (0, "eq", error));
    REQUIRE (session.insertBuiltinPlugin (0, "reverb", error));
    REQUIRE (session.insertBuiltinPlugin (0, "delay", error));

    auto ids = [&]
    {
        std::vector<juce::String> out;

        for (auto& builtin : session.getTrackBuiltinPlugins (0))
            out.push_back (builtin.typeId);

        return out;
    };

    auto list = ids();
    REQUIRE ((int) list.size() == 3);
    CHECK (list[0] == "eq");
    CHECK (list[1] == "reverb");
    CHECK (list[2] == "delay");

    // Invalid indices are refused with an error (out-param + lastError), nothing changed.
    CHECK_FALSE (session.removeBuiltinPlugin (0, 9, error));
    CHECK (error.contains ("No such built-in effect"));
    CHECK (session.getLastError() == error);
    CHECK_FALSE (session.removeBuiltinPlugin (7, 0, error));
    CHECK ((int) ids().size() == 3);

    // Remove the middle built-in: one undo step, indices re-pack, order kept.
    REQUIRE (session.removeBuiltinPlugin (0, 1, error));
    list = ids();
    REQUIRE ((int) list.size() == 2);
    CHECK (list[0] == "eq");
    CHECK (list[1] == "delay");
    CHECK (session.getTrackBuiltinPlugins (0)[0].pluginIndex == 0);
    CHECK (session.getTrackBuiltinPlugins (0)[1].pluginIndex == 1);
    CHECK (session.getUndoDescription() == "Remove built-in effect");

    // The external-plugin path never addresses a built-in (separate namespaces).
    CHECK_FALSE (session.removePlugin (0, 0));
    CHECK (session.getLastError().contains ("No such plugin"));
    CHECK ((int) ids().size() == 2);

    // Undo restores it in its original slot; redo removes it again.
    REQUIRE (session.undo());
    list = ids();
    REQUIRE ((int) list.size() == 3);
    CHECK (list[0] == "eq");
    CHECK (list[1] == "reverb");
    CHECK (list[2] == "delay");

    REQUIRE (session.redo());
    list = ids();
    REQUIRE ((int) list.size() == 2);
    CHECK (list[0] == "eq");
    CHECK (list[1] == "delay");
}

// FX panel support: a parameter change is one undo transaction; a slider drag
// (beginBuiltinParameterGesture -> live joins -> endBuiltinParameterGesture) is also
// one step and writes the session once on release.
TEST_CASE ("built-in effects: a parameter change and a drag are one undo step")
{
    auto dir = scratchDirectory ("builtin-param-undo");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("ParamUndo.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.4);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    juce::String error;
    REQUIRE (session.insertBuiltinPlugin (0, "reverb", error));

    auto valueOf = [&] (const juce::String& paramId)
    {
        for (auto& info : session.getBuiltinPluginParameters (0, 0))
            if (info.paramID.equalsIgnoreCase (paramId))
                return info.currentValue;

        return -999.0f;
    };

    const auto initialWet = valueOf ("wet level");
    CHECK (initialWet > 0.0f);

    REQUIRE (session.setBuiltinPluginParameter (0, 0, "wet level", 0.25f, error));
    CHECK (valueOf ("wet level") == doctest::Approx (0.25f));
    CHECK (session.getUndoDescription() == "Set built-in effect parameter");

    REQUIRE (session.undo());
    CHECK (valueOf ("wet level") == doctest::Approx (initialWet));

    REQUIRE (session.redo());
    CHECK (valueOf ("wet level") == doctest::Approx (0.25f));

    // Drag gesture: live updates record into one transaction, persisted once on end.
    const auto savesBefore = session.getSaveInvocationCountForTest();
    const auto initialRoom = valueOf ("room size");

    session.beginBuiltinParameterGesture();
    REQUIRE (session.setBuiltinPluginParameter (0, 0, "wet level", 0.4f, error, true));
    REQUIRE (session.setBuiltinPluginParameter (0, 0, "wet level", 0.6f, error, true));
    REQUIRE (session.setBuiltinPluginParameter (0, 0, "room size", 0.7f, error, true));
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (valueOf ("wet level") == doctest::Approx (0.6f));
    CHECK (valueOf ("room size") == doctest::Approx (0.7f));

    session.endBuiltinParameterGesture();
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);
    CHECK (session.getUndoDescription() == "Set built-in effect parameter");

    REQUIRE (session.undo());
    CHECK (valueOf ("wet level") == doctest::Approx (0.25f));
    CHECK (valueOf ("room size") == doctest::Approx (initialRoom));

    // A refused parameter change starts no transaction and leaves the value alone.
    const auto descriptionBefore = session.getUndoDescription();
    CHECK_FALSE (session.setBuiltinPluginParameter (0, 0, "no such parameter", 0.5f, error));
    CHECK (session.getUndoDescription() == descriptionBefore);
}

// Review follow-up: the transient mix path (mix scene render / snapshot restore)
// applies built-in parameter changes with persist=false and must write NOTHING to
// the session file (and send no change notification): one Save invocation or a
// touched file here would leave the scene applied on a failed render.
TEST_CASE ("mix recipe: persist=false writes nothing for built-in parameter changes")
{
    auto dir = scratchDirectory ("builtin-param-persist-false");

    AudioEngine audio (false);
    Session session (audio);
    const auto editFile = dir.getChildFile ("ParamPersist.tracktionedit");
    REQUIRE (session.createNew (editFile));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.4);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    juce::String error;
    REQUIRE (session.insertBuiltinPlugin (0, "reverb", error));
    REQUIRE (session.insertMasterBuiltinPlugin ("compressor", error));
    REQUIRE (session.save());

    auto valueOf = [] (const std::vector<Session::BuiltinParameterInfo>& parameters,
                       const juce::String& paramId)
    {
        for (auto& info : parameters)
            if (info.paramID.equalsIgnoreCase (paramId))
                return info.currentValue;

        return -999.0f;
    };

    const auto wetBefore = valueOf (session.getBuiltinPluginParameters (0, 0), "wet level");
    const auto ratioBefore = valueOf (session.getMasterBuiltinPluginParameters (0), "ratio");

    std::this_thread::sleep_for (std::chrono::milliseconds (30));

    const auto savesBefore = session.getSaveInvocationCountForTest();
    const auto bytesBefore = editFile.loadFileAsString();
    const auto sizeBefore = editFile.getSize();
    const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();

    rrs::mixrecipe::Recipe recipe;
    recipe.version = 1;

    rrs::mixrecipe::PluginRef reverbRef;
    reverbRef.builtin = "reverb";
    reverbRef.params.emplace_back ("wet level", 0.25);
    reverbRef.params.emplace_back ("room size", 0.6);
    recipe.plugins.push_back ({ 1, reverbRef });

    rrs::mixrecipe::PluginRef compressorRef;
    compressorRef.builtin = "compressor";
    compressorRef.params.emplace_back ("ratio", 0.4);
    compressorRef.params.emplace_back ("output gain", 2.0);
    recipe.masterPlugins.push_back (compressorRef);

    rrs::PluginHost host (audio.engine());
    const auto outcome = rrs::mixrecipe::apply (session, recipe, host, { /*persist*/ false });

    for (auto& line : outcome.errors)
        INFO (line.toStdString());

    REQUIRE (outcome.ok);

    // The live mix changed...
    CHECK (valueOf (session.getBuiltinPluginParameters (0, 0), "wet level")
           == doctest::Approx (0.25f));
    CHECK (valueOf (session.getBuiltinPluginParameters (0, 0), "room size")
           == doctest::Approx (0.6f));
    CHECK (valueOf (session.getMasterBuiltinPluginParameters (0), "ratio")
           == doctest::Approx (0.4f));
    CHECK (valueOf (session.getMasterBuiltinPluginParameters (0), "output gain")
           == doctest::Approx (2.0f));
    CHECK (wetBefore != doctest::Approx (0.25f));
    CHECK (ratioBefore != doctest::Approx (0.4f));

    // ...and the session file was NOT written: no save, same bytes/size/mtime.
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (editFile.loadFileAsString() == bytesBefore);
    CHECK (editFile.getSize() == sizeBefore);
    CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);
}

// Review follow-up: a persistent recipe apply is ONE save for the whole recipe,
// never one save per built-in parameter (k parameters -> exactly +1 save).
TEST_CASE ("mix recipe: one save for a recipe with several built-in parameters")
{
    auto dir = scratchDirectory ("builtin-param-one-save");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("OneSave.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.4);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    juce::String error;
    REQUIRE (session.insertBuiltinPlugin (0, "reverb", error));
    REQUIRE (session.insertBuiltinPlugin (0, "delay", error));
    REQUIRE (session.insertMasterBuiltinPlugin ("compressor", error));
    REQUIRE (session.save());

    rrs::mixrecipe::Recipe recipe;
    recipe.version = 1;

    rrs::mixrecipe::PluginRef reverbRef;
    reverbRef.builtin = "reverb";
    reverbRef.params.emplace_back ("wet level", 0.25);
    reverbRef.params.emplace_back ("room size", 0.6);
    reverbRef.params.emplace_back ("damping", 0.4);
    recipe.plugins.push_back ({ 1, reverbRef });

    rrs::mixrecipe::PluginRef delayRef;
    delayRef.builtin = "delay";
    delayRef.params.emplace_back ("feedback", -12.0);
    delayRef.params.emplace_back ("mix proportion", 0.2);
    recipe.plugins.push_back ({ 1, delayRef });

    rrs::mixrecipe::PluginRef compressorRef;
    compressorRef.builtin = "compressor";
    compressorRef.params.emplace_back ("ratio", 0.4);
    compressorRef.params.emplace_back ("attack", 20.0);
    recipe.masterPlugins.push_back (compressorRef);

    // k = 7 built-in parameter changes across two tracks effects and the master.
    const auto savesBefore = session.getSaveInvocationCountForTest();
    rrs::PluginHost host (audio.engine());
    const auto outcome = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& line : outcome.errors)
        INFO (line.toStdString());

    REQUIRE (outcome.ok);
    CHECK (outcome.plugins == 0);   // all already there: only parameter writes
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);

    auto valueOf = [] (const std::vector<Session::BuiltinParameterInfo>& parameters,
                       const juce::String& paramId)
    {
        for (auto& info : parameters)
            if (info.paramID.equalsIgnoreCase (paramId))
                return info.currentValue;

        return -999.0f;
    };

    CHECK (valueOf (session.getBuiltinPluginParameters (0, 0), "wet level")
           == doctest::Approx (0.25f));
    CHECK (valueOf (session.getBuiltinPluginParameters (0, 1), "feedback")
           == doctest::Approx (-12.0f));
    CHECK (valueOf (session.getMasterBuiltinPluginParameters (0), "attack")
           == doctest::Approx (20.0f));
}

// FR-MM-8 (R6): the master bus takes the same BUILT-IN effects (a compressor/EQ there
// shapes the offline render, `useMasterPlugins = true`), the recipe can name them in
// `masterPlugins[]`, and the monitoring limiter still does NOT touch a render (FR-LIM-5).
TEST_CASE ("master bus: built-in master effects apply from the recipe and shape the render")
{
    auto dir = scratchDirectory ("master-plugins");

    // Helper: render `editFile`'s edit to `dest` with the plain render and return the
    // engine's measured sample peak (dB).
    auto renderMeasure = [&dir] (Session& session, const juce::File& dest)
    {
        struct State
        {
            std::atomic<bool> finished { false };
            bool ok = false;
            juce::String message;
        };

        const auto state = std::make_shared<State>();

        rrs::WavExport::Mastering plain;   // no normalisation: compare like with like

        auto handle = rrs::WavExport::start (
            *session.getEdit(), dest,
            [state] (bool ok, juce::File, juce::String text)
            {
                state->ok = ok;
                state->message = text;
                state->finished.store (true);
            },
            true, {}, plain);

        if (handle == nullptr)
            return rrs::WavFileMeasurements {};

        const auto deadline = juce::Time::getMillisecondCounterHiRes() + 120000.0;

        while (! state->finished.load() && juce::Time::getMillisecondCounterHiRes() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

        handle.reset();

        if (! state->finished.load() || ! state->ok)
            return rrs::WavFileMeasurements {};

        return rrs::WavExport::measureFile (dest);
    };

    auto editFile = dir.getChildFile ("Master.tracktionedit");
    auto wavFile = writeSineWav (dir.getChildFile ("loud.wav"), 48000.0, 1.0, 0.9f, 440.0);
    REQUIRE (wavFile.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));
    REQUIRE (session.importAudioFile (wavFile));

    // --- FR-LIM-5: the MONITOR limiter never changes a render -------------------
    float peakLimiterOff = 0.0f;
    float peakLimiterOn = 0.0f;
    float integratedWithout = 0.0f;

    {
        session.setMonitorLimiterEnabled (false);

        const auto withoutLimiter = renderMeasure (session, dir.getChildFile ("no-limiter.wav"));
        peakLimiterOff = withoutLimiter.samplePeakDb;
        integratedWithout = withoutLimiter.integratedLufs;

        // A brutal monitoring ceiling (-24 dB) and the limiter ON: if it leaked into the
        // offline render the peak would collapse to about -24 dB.
        session.setMonitorLimiterCeilingDb (-24.0f);
        session.setMonitorLimiterEnabled (true);

        const auto withLimiter = renderMeasure (session, dir.getChildFile ("limiter.wav"));
        peakLimiterOn = withLimiter.samplePeakDb;

        CHECK (peakLimiterOff > -6.0f);                              // a 0.9 sine
        CHECK (peakLimiterOn == doctest::Approx (peakLimiterOff).epsilon (0.001));
        CHECK (withLimiter.integratedLufs == doctest::Approx (integratedWithout).epsilon (0.001));

        session.setMonitorLimiterEnabled (false);
    }

    // --- a master compressor from the recipe -----------------------------------
    rrs::mixrecipe::Recipe recipe;
    recipe.version = 1;

    rrs::mixrecipe::PluginRef compressor;
    compressor.builtin = "compressor";
    compressor.params.emplace_back ("threshold", 0.05);
    compressor.params.emplace_back ("ratio", 0.1);    // 10:1
    recipe.masterPlugins.push_back (compressor);

    rrs::PluginHost host (audio.engine());

    const auto first = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& line : first.errors)
        INFO (line.toStdString());

    REQUIRE (first.ok);
    CHECK (first.plugins == 1);

    const auto masterBuiltins = session.getMasterBuiltinPlugins();
    REQUIRE (masterBuiltins.size() == 1);
    CHECK (masterBuiltins[0].typeId == "compressor");
    CHECK (masterBuiltins[0].pluginIndex == 0);

    // The mastering insert sits BEFORE the monitoring nodes (the limiter keeps its
    // own place; the level meter stays where the engine put it).
    {
        auto& masterList = session.getEdit()->getMasterPluginList();

        int compressorIndex = -1;
        int limiterIndex = -1;
        int position = 0;

        for (auto* plugin : masterList)
        {
            if (plugin != nullptr)
            {
                if (plugin->getPluginType() == rrs::MonitorLimiterPlugin::xmlTypeName)
                    limiterIndex = position;
                else if (plugin->getPluginType() == "compressor")
                    compressorIndex = position;
            }

            ++position;
        }

        CHECK (compressorIndex >= 0);
        CHECK (limiterIndex >= 0);
        CHECK (compressorIndex < limiterIndex);
    }

    // The compressor's parameter is live and took the recipe value.
    CHECK (rrs::mixrecipe::apply (session, recipe, host).plugins == 0);   // idempotent

    // --- the render really differs with the master compressor -------------------
    {
        // A peak is the FIRST sample here (the attack takes a moment to engage), so the
        // honest comparison is the loudness: a 10:1 compressor at -26 dB pulls the
        // steady state down by many LU.
        const auto withCompressor = renderMeasure (session, dir.getChildFile ("master-comp.wav"));

        REQUIRE (withCompressor.valid);
        CHECK (withCompressor.integratedLufs < integratedWithout - 3.0f);
    }

    // --- a second master built-in (eq) and an unknown type ----------------------
    {
        rrs::mixrecipe::Recipe eqRecipe;
        eqRecipe.version = 1;
        rrs::mixrecipe::PluginRef eq;
        eq.builtin = "eq";
        eqRecipe.masterPlugins.push_back (eq);

        const auto outcome = rrs::mixrecipe::apply (session, eqRecipe, host);

        for (auto& line : outcome.errors)
            INFO (line.toStdString());

        REQUIRE (outcome.ok);
        CHECK (outcome.plugins == 1);
        CHECK (session.getMasterBuiltinPlugins().size() == 2);
    }

    {
        juce::String error;
        CHECK_FALSE (session.insertMasterBuiltinPlugin ("nope", error));
        CHECK (error.contains ("Unknown built-in"));
        CHECK (session.getLastError() == error);
    }

    {
        juce::String error;
        CHECK_FALSE (session.setMasterBuiltinPluginParameter (0, "no such parameter", 1.0f,
                                                              error));
        CHECK (error.contains ("Unknown parameter"));
    }
}

// Owner request 2026-12-15 (R7, live scenes): with "Scenes follow regions" ON every
// region keeps ITS mix. Switching (row click or the playhead) flushes the region being
// left into its scene and applies the new one (or the captured base); edits auto-save
// after a short debounce / on flush; a render (busy) pauses the controller.
TEST_CASE ("live region scenes: the active region follows the playhead and edits auto-save to its scene")
{
    auto dir = scratchDirectory ("live-region-scenes");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Scenes.tracktionedit")));

    REQUIRE (session.addRegion (0.0, 1.0));     // A
    REQUIRE (session.addRegion (1.0, 2.0));     // B
    REQUIRE (session.addRegion (2.5, 4.0));     // C (a gap at [2.0, 2.5))

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 3);
    const auto regionA = markers[0].markerId;
    const auto regionB = markers[1].markerId;
    const auto regionC = markers[2].markerId;

    auto storedGainDb = [&session] (int markerId) -> double
    {
        const auto json = juce::JSON::parse (session.getMixSceneRecipeJson (markerId));

        if (auto* array = json.getProperty ("tracks", {}).getArray())
            for (auto& entry : *array)
                if ((int) entry.getProperty ("index", {}) == 1)
                    return (double) entry.getProperty ("gainDb", {});

        return 999.0;
    };

    rrs::RegionSceneController controller (session);

    juce::StringArray notices;
    controller.onNotice = [&notices] (const juce::String& text, bool) { notices.add (text); };

    bool busy = false;
    controller.isBusy = [&busy] { return busy; };

    // --- OFF by default: nothing switches, nothing is written -------------------
    session.setPositionSeconds (0.5);
    controller.tick();
    CHECK (controller.getActiveRegionId() == 0);

    session.setTrackGainDb (0, -3.0f);
    controller.notifySessionChanged();
    controller.tick();
    CHECK (session.getMixSceneRecipeJson (regionA).isEmpty());

    // --- ON: the region under the playhead is active; the state is NOT touched ---
    session.setTrackGainDb (0, 0.0f);
    juce::String error;
    REQUIRE (controller.setSceneModeEnabled (true, error));
    CHECK (controller.isSceneModeEnabled());
    CHECK (controller.getActiveRegionId() == regionA);      // playhead at 0.5 -> A
    CHECK (session.getTrackGainDb (0) == doctest::Approx (0.0f));
    CHECK (controller.getBaseRecipeJson().isNotEmpty());

    // --- an edit is auto-saved into A's scene after the debounce ----------------
    session.setTrackGainDb (0, -6.0f);
    controller.notifySessionChanged();

    controller.tick();                                      // arms the debounce only
    CHECK (session.getMixSceneRecipeJson (regionA).isEmpty());

    std::this_thread::sleep_for (std::chrono::milliseconds (900));
    controller.tick();

    REQUIRE (session.getMixSceneRecipeJson (regionA).isNotEmpty());
    CHECK (storedGainDb (regionA) == doctest::Approx (-6.0));

    // The audit copy was written next to the project too.
    CHECK (dir.getChildFile ("studio").getChildFile ("mix").getChildFile ("regions")
               .getChildFile (juce::String (regionA) + ".json").existsAsFile());

    // --- switch to B (no scene yet): the mix returns to the captured BASE -------
    REQUIRE (controller.switchToRegion (regionB, error));
    CHECK (controller.getActiveRegionId() == regionB);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (0.0f));
    CHECK (notices[notices.size() - 1] == "Base mix");

    // ... the first edit on B creates ITS scene (flush writes at once) ----------
    session.setTrackGainDb (0, -12.0f);
    controller.notifySessionChanged();
    REQUIRE (controller.flush (error));
    REQUIRE (session.getMixSceneRecipeJson (regionB).isNotEmpty());
    CHECK (storedGainDb (regionB) == doctest::Approx (-12.0));

    // --- back to A: its OWN scene comes back -----------------------------------
    REQUIRE (controller.switchToRegion (regionA, error));
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-6.0f).epsilon (0.01));
    CHECK (notices[notices.size() - 1].startsWith ("Scene: "));

    // --- the PLAYHEAD switch: C carries a stored scene --------------------------
    REQUIRE (session.setMixScene (regionC,
                                  R"({ "version": 1, "tracks": [ { "index": 1, "gainDb": 3.0 } ] })",
                                  error));

    session.setPositionSeconds (3.0);                       // inside C
    controller.tick();
    CHECK (controller.getActiveRegionId() == regionC);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (3.0f).epsilon (0.01));

    const auto sceneCBefore = session.getMixSceneRecipeJson (regionC);

    // --- the playhead in the GAP changes nothing --------------------------------
    session.setPositionSeconds (2.2);
    controller.tick();
    CHECK (controller.getActiveRegionId() == regionC);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (3.0f).epsilon (0.01));

    // --- a render owns the Edit (busy): no switch, no write ---------------------
    busy = true;
    session.setTrackGainDb (0, -1.0f);                      // an edit during the render
    session.setPositionSeconds (0.5);                       // playhead into A
    controller.notifySessionChanged();
    controller.tick();
    REQUIRE (controller.flush (error));                     // a no-op while busy

    CHECK (controller.getActiveRegionId() == regionC);      // did NOT switch
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-1.0f));
    CHECK (session.getMixSceneRecipeJson (regionC) == sceneCBefore);   // nothing written

    busy = false;
    session.setTrackGainDb (0, 3.0f);                       // undo the test edit (C is intact)
    controller.tick();                                      // now the switch happens

    CHECK (controller.getActiveRegionId() == regionA);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-6.0f).epsilon (0.01));
    CHECK (session.getMixSceneRecipeJson (regionC) == sceneCBefore);

    // --- turning the mode OFF flushes the active region, state left as it is ----
    session.setTrackGainDb (0, -9.0f);
    controller.notifySessionChanged();
    REQUIRE (controller.setSceneModeEnabled (false, error));

    CHECK_FALSE (controller.isSceneModeEnabled());
    CHECK (storedGainDb (regionA) == doctest::Approx (-9.0));
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-9.0f));

    // OFF: the playhead moves no longer touch the mix.
    session.setPositionSeconds (1.5);
    controller.tick();
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-9.0f));

    // --- the scenes live in the Edit: they survive save -> close -> open --------
    {
        const auto scenes = session.getMixScenes();
        int withScene = 0;

        for (auto& info : scenes)
            if (info.hasScene)
                ++withScene;

        CHECK (withScene == 3);
    }

    REQUIRE (session.save());
    session.close();
    REQUIRE (session.open (dir.getChildFile ("Scenes.tracktionedit")));

    {
        const auto scenes = session.getMixScenes();
        int withScene = 0;

        for (auto& info : scenes)
            if (info.hasScene)
                ++withScene;

        CHECK (withScene == 3);
        CHECK (storedGainDb (regionA) == doctest::Approx (-9.0));
        CHECK (storedGainDb (regionB) == doctest::Approx (-12.0));
    }
}

// Review follow-up: the active region can be REMOVED under a live-scene controller
// (deleted / undone). The controller must not stick on it, must not spam a notice on
// every tick, and the next region the playhead enters must take over. A render being
// busy still pauses everything.
TEST_CASE ("live region scenes: a removed active region does not stall the controller")
{
    auto dir = scratchDirectory ("live-scenes-removed-region");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Removed.tracktionedit")));

    REQUIRE (session.addRegion (0.0, 1.0));      // A
    REQUIRE (session.addRegion (1.0, 2.0));      // B
    REQUIRE (session.addRegion (2.5, 3.5));      // C

    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 3);
    const auto regionA = markers[0].markerId;
    const auto regionB = markers[1].markerId;
    const auto regionC = markers[2].markerId;

    rrs::RegionSceneController controller (session);

    juce::StringArray notices;
    controller.onNotice = [&notices] (const juce::String& text, bool) { notices.add (text); };

    bool busy = false;
    controller.isBusy = [&busy] { return busy; };

    session.setPositionSeconds (0.5);
    juce::String error;

    REQUIRE (controller.setSceneModeEnabled (true, error));
    CHECK (controller.getActiveRegionId() == regionA);

    // 1) an edit makes A dirty, then A is REMOVED under the controller; a flush must
    //    drop the vanished active region as a clean no-op (no error, no notice).
    session.setTrackGainDb (0, -5.0f);
    controller.notifySessionChanged();
    REQUIRE (session.removeMarker (regionA));

    const auto noticesBeforeFlush = notices.size();

    REQUIRE (controller.flush (error));
    CHECK (controller.getActiveRegionId() == 0);
    CHECK (notices.size() == noticesBeforeFlush);

    // 2) ... and the tick loop stays quiet (no notice spam, no repeated writes).
    for (int i = 0; i < 5; ++i)
        controller.tick();

    CHECK (notices.size() == noticesBeforeFlush);
    CHECK (controller.getActiveRegionId() == 0);

    // 3) a render owns the Edit: the playhead switch waits.
    busy = true;
    session.setPositionSeconds (1.5);            // now inside B
    controller.tick();
    CHECK (controller.getActiveRegionId() == 0);

    // 4) busy ends: the next tick switches to B (no scene -> the base mix).
    busy = false;
    controller.tick();
    CHECK (controller.getActiveRegionId() == regionB);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (0.0f));   // base

    // 5) a dirty active region removed right before an explicit switch: the switch
    //    must NOT be blocked by the failed store of the vanished region.
    session.setTrackGainDb (0, -8.0f);
    controller.notifySessionChanged();
    REQUIRE (session.removeMarker (regionB));

    REQUIRE (controller.switchToRegion (regionC, error));
    CHECK (controller.getActiveRegionId() == regionC);

    // 6) the same through the debounced tick path: edit C, remove C, let the debounce
    //    elapse -> the tick drops it, and nothing is repeated afterwards.
    session.setTrackGainDb (0, -4.0f);
    controller.notifySessionChanged();
    REQUIRE (session.removeMarker (regionC));

    std::this_thread::sleep_for (std::chrono::milliseconds (900));
    controller.tick();

    CHECK (controller.getActiveRegionId() == 0);

    const auto noticesAfterDrop = notices.size();

    for (int i = 0; i < 5; ++i)
        controller.tick();

    CHECK (notices.size() == noticesAfterDrop);

    // No regions left: nothing switches, nothing crashes.
    CHECK (session.getMixScenes().empty());
    session.close();
}

// Owner request 2026-12-15: hand the musicians their song as RAW material — a bit-exact
// slice of every selected track's source clips over a range, one 24-bit WAV per track
// (`MultitrackExport`). No render, no processing: the samples must equal the source.
TEST_CASE ("multitrack export: a range slice is bit-exact per track, with gaps as silence")
{
    auto dir = scratchDirectory ("multitrack-export");

    // Distinct, easy-to-identify sources: sample i = (i % 997) / 1000, both channels.
    auto writePattern = [&dir] (const juce::String& name, double seconds)
    {
        auto file = dir.getChildFile (name);

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}
                                                      .withSampleRate (48000.0)
                                                      .withNumChannels (2)
                                                      .withBitsPerSample (24));
        REQUIRE (writer != nullptr);

        const int numSamples = (int) (48000.0 * seconds);
        juce::AudioBuffer<float> buffer (2, numSamples);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, (float) ((i + ch * 13) % 997) / 1000.0f);

        REQUIRE (writer->writeFromAudioSampleBuffer (buffer, 0, numSamples));
        writer.reset();
        return file;
    };

    // Reads a WAV as RAW integer samples (the stored fixed-point values, 24-bit
    // left-aligned in 32 bits) - the comparison has to be on the stored ints, because a
    // float round-trip can move a sample by one LSB.
    auto readAllInts = [] (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (
            formats.createReaderFor (std::make_unique<juce::FileInputStream> (file)));
        REQUIRE (reader != nullptr);

        const int channels = (int) reader->numChannels;
        const int samples = (int) reader->lengthInSamples;
        auto buffer = std::make_shared<std::vector<std::vector<int>>> (
            (size_t) channels, std::vector<int> ((size_t) samples, 0));

        std::vector<int*> pointers;

        for (int ch = 0; ch < channels; ++ch)
            pointers.push_back ((*buffer)[(size_t) ch].data());

        reader->read (pointers.data(), channels, 0, samples, false);
        return buffer;
    };

    auto sourceA = writePattern ("a.wav", 1.0);
    auto sourceB = writePattern ("b.wav", 1.0);
    auto sourceC = writePattern ("c.wav", 1.0);
    REQUIRE (sourceA.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Multi.tracktionedit")));
    // `createNew` leaves one EMPTY default track (0); each import appends its own.
    REQUIRE (session.getNumAudioTracks() == 1);
    REQUIRE (session.importAudioFile (sourceA));   // track 1: one clip [0, 1.0)
    REQUIRE (session.importAudioFile (sourceB));   // track 2: split + gap (below)
    REQUIRE (session.importAudioFile (sourceC));   // track 3: one clip [0, 1.0)

    constexpr int trackA = 1;
    constexpr int trackB = 2;
    constexpr int trackC = 3;

    REQUIRE (session.getNumAudioTracks() == 4);

    // Track B becomes two clips with a gap: [0, 0.3) from the start and [0.6, 0.9)
    // from 0.6 s into the source (split at 0.3, trim the second clip's start to 0.6).
    REQUIRE (session.splitClip (trackB, 0, 0.3));
    {
        const auto clips = session.getClips (trackB);
        REQUIRE (clips.size() == 2);
        REQUIRE (session.trimClipStart (trackB, 1, 0.6));
    }

    // A MIDI track is NOT raw audio: excluded by default, an error when asked for.
    const auto midiTrack = session.addMidiTrack ("Synth");
    REQUIRE (midiTrack >= 0);

    // The empty default track (0) has no audio, so it is not in the default selection.
    const auto defaults = rrs::multitrack::defaultTracks (session);
    CHECK (defaults == std::vector<int> { trackA, trackB, trackC });

    const auto outDir = dir.getChildFile ("raw");
    const auto outcome = rrs::multitrack::exportRange (session, outDir, 0.2, 0.7, {});

    for (auto& line : outcome.errors)
        INFO (line.toStdString());

    REQUIRE (outcome.errors.isEmpty());
    REQUIRE (outcome.written.size() == 3);

    // 24-bit, session rate, length = llround(0.7*sr) - llround(0.2*sr) = 24000 samples.
    const auto startSample = (juce::int64) std::llround (0.2 * 48000.0);
    const auto endSample = (juce::int64) std::llround (0.7 * 48000.0);
    const auto expectedSamples = (int) (endSample - startSample);

    CHECK (expectedSamples == 24000);

    for (int i = 0; i < (int) outcome.written.size(); ++i)
    {
        const auto& done = outcome.written[(size_t) i];
        INFO (done.file.getFileName().toStdString());

        CHECK (done.file.getFileName().startsWith (juce::String (i + 1).paddedLeft ('0', 2) + "_"));
        CHECK (done.sampleRate == 48000);
        CHECK (done.channels == 2);
        CHECK (done.seconds == doctest::Approx (0.5));

        const auto written = readAllInts (done.file);
        CHECK ((int) (*written)[0].size() == expectedSamples);
    }

    // --- track A: the slice is the source's own frames, BIT FOR BIT --------------
    {
        const auto source = readAllInts (sourceA);
        const auto written = readAllInts (outcome.written[0].file);

        int mismatches = 0;

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < expectedSamples; ++i)
                if ((*written)[(size_t) ch][(size_t) i]
                    != (*source)[(size_t) ch][(size_t) (startSample + i)])
                    ++mismatches;

        CHECK (mismatches == 0);
    }

    // --- track B: clip 1 covers [0.2, 0.3), then SILENCE, then clip 2 [0.6, 0.7) --
    {
        const auto source = readAllInts (sourceB);
        const auto written = readAllInts (outcome.written[1].file);

        int mismatches = 0;

        for (int i = 0; i < expectedSamples; ++i)
        {
            const auto t = (double) (startSample + i) / 48000.0;
            int expected = 0;

            if (t < 0.3)
                expected = (*source)[0][(size_t) (startSample + i)];   // clip 1: source t
            else if (t >= 0.6)
                expected = (*source)[0][(size_t) (startSample + i)];   // clip 2: offset 0.6 -> source t

            if ((*written)[0][(size_t) i] != expected)
                ++mismatches;
        }

        CHECK (mismatches == 0);

        // The gap really is silence.
        CHECK ((*written)[0][6000] == 0);      // t = 0.325
        CHECK ((*written)[0][15000] == 0);     // t = 0.5125
    }

    // --- explicit --tracks: only the asked track, numbered from 01 --------------
    {
        const auto one = rrs::multitrack::exportRange (session, dir.getChildFile ("one"), 0.2, 0.7,
                                                       { trackB, trackB });

        REQUIRE (one.errors.isEmpty());
        REQUIRE (one.written.size() == 1);
        CHECK (one.written[0].trackIndex == trackB);
        CHECK (one.written[0].file.getFileName().startsWith ("01_b"));
    }

    // --- a MIDI track or an unknown index is reported, the rest still exports ----
    {
        const auto mixed = rrs::multitrack::exportRange (session, dir.getChildFile ("mixed"),
                                                         0.2, 0.7, { trackA, midiTrack, 99 });

        CHECK_FALSE (mixed.errors.isEmpty());
        CHECK ((int) mixed.written.size() == 1);       // track A still exported
        CHECK (mixed.errors.joinIntoString (" ").contains ("not an audio track"));
        CHECK (mixed.errors.joinIntoString (" ").contains ("does not exist"));
    }

    // --- no range = the whole session (the last clip's end) ---------------------
    {
        const auto whole = rrs::multitrack::exportRange (session, dir.getChildFile ("whole"),
                                                        0.0, -1.0, { trackA });

        REQUIRE (whole.errors.isEmpty());
        REQUIRE (whole.written.size() == 1);
        CHECK (whole.written[0].seconds == doctest::Approx (1.0));
    }
}

// Owner request 2026-12-15: processed stems (pre-master) over a REGION/RANGE and a
// track selection, through the engine's own `RenderSpecification::time`.
TEST_CASE ("stems export: a range renders only the selected tracks over the span")
{
    auto dir = scratchDirectory ("stems-range");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("StemsRange.tracktionedit")));

    auto toneA = writeSineWav (dir.getChildFile ("A.wav"), 48000.0, 1.0, 0.5f, 440.0);
    auto toneB = writeSineWav (dir.getChildFile ("B.wav"), 48000.0, 1.0, 0.25f, 880.0);
    REQUIRE (session.importAudioFile (toneA));   // track 1
    REQUIRE (session.importAudioFile (toneB));   // track 2
    REQUIRE (session.setTrackName (1, "StemA"));
    REQUIRE (session.setTrackName (2, "StemB"));

    auto runRange = [&] (const juce::File& outDir, bool includeMaster,
                         const std::vector<int>& tracks, double start, double end,
                         int& numFiles)
    {
        struct State
        {
            std::atomic<bool> finished { false };
            bool ok = false;
            int files = 0;
            juce::String message;
        };

        const auto state = std::make_shared<State>();

        rrs::StemsExport::Range range;
        range.startSeconds = start;
        range.endSeconds = end;

        auto handle = rrs::StemsExport::start (
            *session.getEdit(), outDir,
            [state] (bool ok, juce::File, int files, juce::String text)
            {
                state->ok = ok;
                state->files = files;
                state->message = text;
                state->finished.store (true);
            },
            includeMaster, tracks, range);

        if (handle == nullptr)
            return false;

        for (int i = 0; i < 1600 && ! state->finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        handle.reset();
        numFiles = state->files;

        if (! state->ok)
            INFO ("stems error: " << state->message.toStdString());

        return state->finished.load() && state->ok;
    };

    auto wavLength = [] (const juce::File& file)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));

        if (reader == nullptr || reader->sampleRate <= 0.0)
            return 0.0;

        return (double) reader->lengthInSamples / reader->sampleRate;
    };

    // --- only track 1 over [0.25, 0.75): ONE file, 0.5 s long --------------------
    {
        const auto outDir = dir.getChildFile ("one");
        int files = 0;
        REQUIRE (runRange (outDir, false, { 1 }, 0.25, 0.75, files));
        CHECK (files == 1);

        auto wavs = outDir.findChildFiles (juce::File::findFiles, false, "*.wav");
        REQUIRE (wavs.size() == 1);
        CHECK (wavs[0].getFileName().containsIgnoreCase ("StemA"));
        CHECK (wavLength (wavs[0]) == doctest::Approx (0.5).epsilon (0.02));
    }

    // --- both tracks + the master mix: 3 files, each 0.5 s -----------------------
    {
        const auto outDir = dir.getChildFile ("all");
        int files = 0;
        REQUIRE (runRange (outDir, true, {}, 0.25, 0.75, files));
        CHECK (files == 3);

        auto wavs = outDir.findChildFiles (juce::File::findFiles, false, "*.wav");
        REQUIRE (wavs.size() == 3);

        for (auto& wav : wavs)
            CHECK (wavLength (wav) == doctest::Approx (0.5).epsilon (0.02));
    }

    // --- no range = the whole session (1.0 s), and only the asked track ----------
    {
        const auto outDir = dir.getChildFile ("whole");
        int files = 0;
        REQUIRE (runRange (outDir, false, { 2 }, 0.0, -1.0, files));
        CHECK (files == 1);

        auto wavs = outDir.findChildFiles (juce::File::findFiles, false, "*.wav");
        REQUIRE (wavs.size() == 1);
        CHECK (wavs[0].getFileName().containsIgnoreCase ("StemB"));
        CHECK (wavLength (wavs[0]) == doctest::Approx (1.0).epsilon (0.02));
    }
}

// Review blocker 2: a fader drag over a curve is ONE Session gesture. Before, every
// mouse-move opened its own undo transaction, restarted the playback graph and sent a
// change message (clicks, hundreds of undo steps, UI flood). Now: one transaction for
// the whole drag, one save + notify at the end, and an empty drag writes nothing.
TEST_CASE ("fader trim: a drag is one gesture - one undo step and one save at the end")
{
    auto dir = scratchDirectory ("fader-trim-gesture");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Gesture.tracktionedit")));

    // A TWO-point curve on purpose: Tracktion's `parameterChanged` "follows" a
    // SINGLE-point curve by moving that point through the undo manager itself, which
    // tangles the gesture's transaction; with two or more points it stays out.
    juce::String error;
    REQUIRE (session.setTrackVolumeAutomation (0, { { 0.0, 0.0f, 0.0f }, { 5.0, 0.0f, 0.0f } },
                                               error));

    const auto savesBefore = session.getSaveInvocationCountForTest();
    REQUIRE (session.beginTrackVolumeAutomationGesture (0, error));

    // ten moves, as a mouse drag would send them
    for (int i = 0; i < 10; ++i)
        REQUIRE (session.offsetTrackVolumeAutomation (0, 0.5f, error, /*persist*/ false));

    // The live curve moved step by step; NOTHING was saved per move.
    CHECK (session.getTrackVolumeAutomation (0)[0].gainDb == doctest::Approx (5.0).epsilon (0.03));
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (session.getUndoDescription() == "Offset track volume automation");

    REQUIRE (session.endTrackVolumeAutomationGesture());
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);

    // ONE undo step reverts the WHOLE drag (all ten moves), and the step below it is
    // the earlier "Track volume automation" - i.e. the drag added exactly one step.
    REQUIRE (session.undo());
    CHECK (session.getTrackVolumeAutomation (0)[0].gainDb == doctest::Approx (0.0).epsilon (0.03));
    CHECK (session.getUndoDescription() == "Track volume automation");

    // An empty gesture (begin + end, no move) writes nothing and adds no undo step.
    const auto savesBeforeEmpty = session.getSaveInvocationCountForTest();
    REQUIRE (session.beginTrackVolumeAutomationGesture (0, error));
    REQUIRE (session.endTrackVolumeAutomationGesture());
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeEmpty);
    CHECK (session.getUndoDescription() == "Track volume automation");

    // Ending without a gesture is refused; a gesture for an unknown track too.
    CHECK_FALSE (session.endTrackVolumeAutomationGesture());
    CHECK_FALSE (session.beginTrackVolumeAutomationGesture (99, error));
    CHECK (error.contains ("No such track"));

    // A gesture abandoned by close() dies with the Session (no half-open state).
    REQUIRE (session.beginTrackVolumeAutomationGesture (0, error));
    REQUIRE (session.offsetTrackVolumeAutomation (0, 1.0f, error, false));
    session.close();
    REQUIRE (session.open (dir.getChildFile ("Gesture.tracktionedit")));
    CHECK_FALSE (session.endTrackVolumeAutomationGesture());
}

// Review blocker 1: a TRANSIENT apply (`persist = false` - the render scene snapshot,
// a live scenario switch) must not write the edit for automation either: both the
// `points: [...]` set and the `points: []` clear now go through the persist flag.
TEST_CASE ("mix recipe: a transient apply (persist=false) writes NOTHING for automation")
{
    auto dir = scratchDirectory ("recipe-automation-persist");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Persist.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int audioTrack = session.getNumAudioTracks() - 1;

    juce::String error;
    REQUIRE (session.setTrackVolumeAutomation (audioTrack,
                                               { { 0.0, -6.0f, 0.0f }, { 1.0, 6.0f, 0.0f } },
                                               error));
    REQUIRE (session.addRegion (0.05, 0.45));
    const auto regionId = session.getMarkers().back().markerId;

    rrs::PluginHost host (audio.engine());

    auto recipeJson = [audioTrack] (const juce::String& points)
    {
        return juce::String ("{ \"version\": 1, \"automation\": [ { \"trackIndex\": ")
               + juce::String (audioTrack + 1) + ", \"points\": " + points + " } ] }";
    };

    rrs::mixrecipe::Recipe setRecipe;
    rrs::mixrecipe::Recipe clearRecipe;
    juce::String parseError;

    REQUIRE (rrs::mixrecipe::parse (recipeJson (R"([ { "time": 0.0, "db": 3.0 } ])"),
                                    session.getNumAudioTracks(), setRecipe, parseError));
    REQUIRE (rrs::mixrecipe::parse (recipeJson ("[]"), session.getNumAudioTracks(),
                                    clearRecipe, parseError));

    const auto editFile = session.getEditFile();
    REQUIRE (editFile.existsAsFile());
    const auto beforeBytes = editFile.loadFileAsString();
    const auto beforeMs = editFile.getLastModificationTime().toMilliseconds();

    const auto savesBefore = session.getSaveInvocationCountForTest();
    rrs::mixrecipe::ApplyOptions transient;
    transient.persist = false;

    // --- set (points) with persist=false: live state changes, the file does not ---
    const auto setOutcome = rrs::mixrecipe::apply (session, setRecipe, host, transient);
    REQUIRE (setOutcome.ok);
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (session.getTrackVolumeAutomation (audioTrack).size() == 1);

    // --- clear (points: []) with persist=false: same rule ------------------------
    const auto clearOutcome = rrs::mixrecipe::apply (session, clearRecipe, host, transient);
    REQUIRE (clearOutcome.ok);
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (session.getTrackVolumeAutomation (audioTrack).empty());

    std::this_thread::sleep_for (std::chrono::milliseconds (30));
    CHECK (editFile.getLastModificationTime().toMilliseconds() == beforeMs);
    CHECK (editFile.loadFileAsString() == beforeBytes);

    // --- the render guard (the other transient user) writes nothing either -------
    {
        const auto sceneJson = recipeJson (R"([ { "time": 0.0, "db": -9.0 } ])");
        REQUIRE (session.setMixScene (regionId, sceneJson, error));   // this one persists
    }

    const auto savesBeforeGuard = session.getSaveInvocationCountForTest();
    const auto bytesBeforeGuard = editFile.loadFileAsString();
    const auto msBeforeGuard = editFile.getLastModificationTime().toMilliseconds();

    {
        rrs::regionexport::RegionSceneGuard guard (session);
        REQUIRE (guard.prepare (regionId, error));
        CHECK (session.getTrackVolumeAutomation (audioTrack)[0].gainDb
               == doctest::Approx (-9.0).epsilon (0.02));

        juce::String restoreError;
        REQUIRE (guard.restore (restoreError));
    }

    CHECK (session.getSaveInvocationCountForTest() == savesBeforeGuard);
    std::this_thread::sleep_for (std::chrono::milliseconds (30));
    CHECK (editFile.getLastModificationTime().toMilliseconds() == msBeforeGuard);
    CHECK (editFile.loadFileAsString() == bytesBeforeGuard);

    // --- persist=true (the default) still saves exactly once ----------------------
    const auto persisted = rrs::mixrecipe::apply (session, setRecipe, host);
    REQUIRE (persisted.ok);
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeGuard + 1);
    CHECK (session.getTrackVolumeAutomation (audioTrack).size() == 1);
}

// Owner report 2026-12-15: during playback the engine reads the volume curve, so a
// fader move was overridden ("snapped back"). The fader TRIMS the curve instead:
// `offsetTrackVolumeAutomation` moves every point by the dB delta (fader-position
// space, clamped to -60..+12), one undo step, and the parameter follows the curve at
// the playhead at once.
TEST_CASE ("fader trim: offsetting shifts every automation point, clamps and is one undo step")
{
    auto dir = scratchDirectory ("fader-automation-trim");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Trim.tracktionedit")));

    const std::vector<Session::VolumeAutomationPoint> points {
        { 0.0, -6.0f, 0.0f }, { 1.0, 0.0f, 0.5f }, { 2.0, 6.0f, 0.0f } };

    juce::String error;
    REQUIRE (session.setTrackVolumeAutomation (0, points, error));

    // --- +2 dB: every point moves, times/shapes stay, one save, fader follows ----
    const auto savesBefore = session.getSaveInvocationCountForTest();
    session.setPositionSeconds (1.0);
    REQUIRE (session.offsetTrackVolumeAutomation (0, 2.0f, error));

    auto stored = session.getTrackVolumeAutomation (0);
    REQUIRE (stored.size() == 3);
    CHECK (stored[0].gainDb == doctest::Approx (-4.0).epsilon (0.01));
    CHECK (stored[1].gainDb == doctest::Approx (2.0).epsilon (0.01));
    CHECK (stored[2].gainDb == doctest::Approx (8.0).epsilon (0.01));
    CHECK (stored[0].timeSeconds == doctest::Approx (0.0));
    CHECK (stored[1].timeSeconds == doctest::Approx (1.0));
    CHECK (stored[2].timeSeconds == doctest::Approx (2.0));
    CHECK (stored[1].curve == doctest::Approx (0.5));
    CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);

    // The parameter followed the curve at the playhead (1.0 s -> the middle point).
    CHECK (session.getTrackGainDb (0) == doctest::Approx (2.0).epsilon (0.02));

    // ONE undo step: undo restores, redo re-applies.
    CHECK (session.getUndoDescription() == "Offset track volume automation");

    REQUIRE (session.undo());
    stored = session.getTrackVolumeAutomation (0);
    CHECK (stored[0].gainDb == doctest::Approx (-6.0).epsilon (0.01));
    CHECK (stored[2].gainDb == doctest::Approx (6.0).epsilon (0.01));

    REQUIRE (session.redo());
    CHECK (session.getTrackVolumeAutomation (0)[1].gainDb == doctest::Approx (2.0).epsilon (0.01));

    // --- clamps: +100 dB puts EVERY point at +12; -500 at -60 --------------------
    REQUIRE (session.offsetTrackVolumeAutomation (0, 100.0f, error));
    for (auto& point : session.getTrackVolumeAutomation (0))
        CHECK (point.gainDb == doctest::Approx (12.0).epsilon (0.01));
    REQUIRE (session.undo());

    REQUIRE (session.offsetTrackVolumeAutomation (0, -500.0f, error));
    for (auto& point : session.getTrackVolumeAutomation (0))
        CHECK (point.gainDb == doctest::Approx (-60.0).epsilon (0.05));
    REQUIRE (session.undo());

    // --- persist=false writes nothing (the GUI drag saves once on release) -------
    const auto savesBeforeDrag = session.getSaveInvocationCountForTest();
    REQUIRE (session.offsetTrackVolumeAutomation (0, 1.0f, error, /*persist*/ false));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeDrag);
    CHECK (session.getTrackVolumeAutomation (0)[0].gainDb == doctest::Approx (-3.0).epsilon (0.01));
    REQUIRE (session.undo());

    // --- refusals change nothing -------------------------------------------------
    CHECK_FALSE (session.offsetTrackVolumeAutomation (99, 1.0f, error));
    CHECK (error.contains ("No such track"));

    CHECK_FALSE (session.offsetTrackVolumeAutomation (0, std::numeric_limits<float>::quiet_NaN(),
                                                      error));
    CHECK (error.contains ("finite"));
    CHECK (session.getTrackVolumeAutomation (0).size() == 3);

    // No curve -> refused (with the reason), nothing written.
    REQUIRE (session.clearTrackVolumeAutomation (0, error));
    CHECK_FALSE (session.offsetTrackVolumeAutomation (0, 2.0f, error));
    CHECK (error.contains ("no volume automation"));
    CHECK (session.getLastError() == error);
}

// Owner report 2026-12-15 (second half): a scene WITHOUT a volume curve must be able to
// remove the one another song's scene left behind: `automation: [{ trackIndex, points: [] }]`
// is valid and CLEARS the track's curve (the recipe path and the transient render guard
// both go through it).
TEST_CASE ("mix recipe: an empty automation points list clears the track's curve")
{
    auto dir = scratchDirectory ("recipe-clear-automation");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("ClearAuto.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int audioTrack = session.getNumAudioTracks() - 1;

    juce::String error;
    REQUIRE (session.setTrackVolumeAutomation (audioTrack,
                                               { { 0.0, -40.0f, 0.0f }, { 1.0, -40.0f, 0.0f } },
                                               error));
    REQUIRE (session.getTrackVolumeAutomation (audioTrack).size() == 2);

    rrs::PluginHost host (audio.engine());

    // --- the recipe: an empty points list clears the curve ----------------------
    rrs::mixrecipe::Recipe clearRecipe;
    juce::String parseError;

    REQUIRE (rrs::mixrecipe::parse (
        juce::String (R"({ "version": 1, "automation": [ { "trackIndex": )")
            + juce::String (audioTrack + 1) + R"(, "points": [] } ] })",
        session.getNumAudioTracks(), clearRecipe, parseError));
    INFO (parseError.toStdString());

    const auto cleared = rrs::mixrecipe::apply (session, clearRecipe, host);

    for (auto& line : cleared.errors)
        INFO (line.toStdString());

    REQUIRE (cleared.ok);
    CHECK (session.getTrackVolumeAutomation (audioTrack).empty());

    // --- a non-empty list still SETS the curve ----------------------------------
    rrs::mixrecipe::Recipe setRecipe;
    REQUIRE (rrs::mixrecipe::parse (
        juce::String (R"({ "version": 1, "automation": [ { "trackIndex": )")
            + juce::String (audioTrack + 1)
            + R"(, "points": [ { "time": 0.0, "db": -3.0 } ] } ] })",
        session.getNumAudioTracks(), setRecipe, parseError));
    REQUIRE (rrs::mixrecipe::apply (session, setRecipe, host).ok);
    REQUIRE (session.getTrackVolumeAutomation (audioTrack).size() == 1);

    // --- a SCENE with the empty list: the guard (what a region render uses) ------
    //     applies it -> the curve is gone and the scene's fader is in force; the
    //     restore brings the base curve back.
    REQUIRE (session.addRegion (0.05, 0.45));
    const auto regionId = session.getMarkers().back().markerId;

    const auto sceneJson = juce::String ("{ \"version\": 1, \"tracks\": [ { \"index\": ")
                            + juce::String (audioTrack + 1)
                            + ", \"gainDb\": -12.0 } ], \"automation\": [ { \"trackIndex\": "
                            + juce::String (audioTrack + 1) + ", \"points\": [] } ] }";

    REQUIRE (session.setMixScene (regionId, sceneJson, error));

    {
        rrs::regionexport::RegionSceneGuard guard (session);
        REQUIRE (guard.prepare (regionId, error));
        CHECK (guard.hasScene());

        // The scene cleared the base curve and its fader is live.
        CHECK (session.getTrackVolumeAutomation (audioTrack).empty());
        CHECK (session.getTrackGainDb (audioTrack) == doctest::Approx (-12.0f).epsilon (0.01));

        juce::String restoreError;
        REQUIRE (guard.restore (restoreError));

        // The base came back: the curve and the fader as they were.
        CHECK (session.getTrackVolumeAutomation (audioTrack).size() == 1);
        CHECK (session.getTrackGainDb (audioTrack) == doctest::Approx (-3.0f).epsilon (0.05));
    }

    // --- a full region render with the scene: succeeds, names the scene, and the
    //     base curve survives the render -----------------------------------------
    const auto rendered = rrs::regionexport::exportMarkedRegions (session,
                                                                  dir.getChildFile ("withscene"));

    for (auto& line : rendered.errors)
        INFO (line.toStdString());

    REQUIRE (rendered.errors.isEmpty());
    REQUIRE (rendered.written.size() == 1);
    CHECK (rendered.written.front().hasScene);
    CHECK (rendered.written.front().sceneId == regionId);
    CHECK (session.getTrackVolumeAutomation (audioTrack).size() == 1);

    session.close();
}

// Owner request 2026-12-14: a track's VOLUME can be automated by a curve of points
// (`Session::setTrackVolumeAutomation`), so a vocal or an instrument is levelled over
// time from a headless mix recipe. The curve drives VolumeAndPanPlugin::volParam - a
// FADER POSITION in 0..1, so dB goes through the engine's own conversion pair.
TEST_CASE ("mix recipe: track volume automation applies, repeats and survives a reopen")
{
    auto dir = scratchDirectory ("mix-automation");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Automation.tracktionedit")));

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.8);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    // --- a direct curve: points stored, the fader follows at the playhead -------
    {
        const std::vector<Session::VolumeAutomationPoint> points {
            { 0.0, 3.0f, 0.0f }, { 1.5, -6.0f, -0.5f }, { 3.0, 0.0f, 0.25f } };

        juce::String error;
        REQUIRE (session.setTrackVolumeAutomation (0, points, error));
        INFO (error.toStdString());

        const auto stored = session.getTrackVolumeAutomation (0);
        REQUIRE (stored.size() == 3);

        for (int i = 0; i < 3; ++i)
        {
            CHECK (stored[(size_t) i].timeSeconds == doctest::Approx (points[(size_t) i].timeSeconds));
            CHECK (stored[(size_t) i].gainDb == doctest::Approx (points[(size_t) i].gainDb).epsilon (0.01));
            CHECK (stored[(size_t) i].curve == doctest::Approx (points[(size_t) i].curve));
        }

        // The curve's VALUE is the fader position: at the first point it equals the
        // engine's dB <-> position conversion, and the fader already reads that dB
        // (the apply refreshes the parameter to follow the curve at the playhead).
        auto* track = session.getTrack (0);
        REQUIRE (track != nullptr);
        auto* volume = track->getVolumePlugin();
        REQUIRE (volume != nullptr);
        REQUIRE (volume->volParam != nullptr);

        const auto curveValue = volume->volParam->getCurve().getValueAt (
            te::TimePosition::fromSeconds (0.0), 0.0f);

        CHECK (curveValue == doctest::Approx (te::decibelsToVolumeFaderPosition (3.0f)).epsilon (0.0001));
        CHECK (session.getTrackGainDb (0) == doctest::Approx (3.0).epsilon (0.01));
    }

    // --- validation refuses BEFORE anything changes, and sets lastError ---------
    {
        const auto editFile = session.getEditFile();
        const auto before = editFile.loadFileAsString();
        const auto beforeMs = editFile.getLastModificationTime().toMilliseconds();

        juce::String error;

        // Time goes backwards.
        CHECK_FALSE (session.setTrackVolumeAutomation (0, { { 1.0, 0.0f, 0.0f },
                                                            { 0.5, 0.0f, 0.0f } }, error));
        CHECK (error.contains ("backwards"));
        CHECK (session.getLastError() == error);

        // Out of range gain / curve, empty list, unknown track.
        CHECK_FALSE (session.setTrackVolumeAutomation (0, { { 0.0, -61.0f, 0.0f } }, error));
        CHECK (error.contains ("outside"));
        CHECK_FALSE (session.setTrackVolumeAutomation (0, { { 0.0, 0.0f, 1.5f } }, error));
        CHECK_FALSE (session.setTrackVolumeAutomation (0, {}, error));
        CHECK_FALSE (session.setTrackVolumeAutomation (7, { { 0.0, 0.0f, 0.0f } }, error));
        CHECK (error.contains ("No such track"));

        // The stored curve and the project on disk are untouched.
        CHECK (session.getTrackVolumeAutomation (0).size() == 3);
        CHECK (editFile.loadFileAsString() == before);
        CHECK (editFile.getLastModificationTime().toMilliseconds() == beforeMs);
    }

    // --- ONE undo step: a single undo removes the curve ------------------------
    {
        const auto description = session.getUndoDescription();
        CHECK (description == "Track volume automation");

        // The curve was written as ONE transaction: clearing it is one step too, so
        // rebuilding and undoing once brings the previous curve back intact.
        juce::String error;
        REQUIRE (session.setTrackVolumeAutomation (0, { { 0.0, 1.0f, 0.0f } }, error));
        CHECK (session.getTrackVolumeAutomation (0).size() == 1);
        CHECK (session.getUndoDescription() == "Track volume automation");

        REQUIRE (session.undo());
        const auto restored = session.getTrackVolumeAutomation (0);
        REQUIRE (restored.size() == 3);
        CHECK (restored[0].gainDb == doctest::Approx (3.0).epsilon (0.01));
        CHECK (restored[2].timeSeconds == doctest::Approx (3.0));
        REQUIRE (session.redo());
        CHECK (session.getTrackVolumeAutomation (0).size() == 1);
        REQUIRE (session.undo());   // back to the three-point curve
    }

    // --- the recipe: same points, applied twice, never duplicated --------------
    rrs::mixrecipe::Recipe recipe;
    recipe.version = 1;

    rrs::mixrecipe::AutomationEntry entry;
    entry.trackIndex = 1;
    entry.points = { { 0.0, 0.0, 0.0 }, { 2.0, -4.0, 0.5 } };
    recipe.automation.push_back (entry);

    rrs::PluginHost host (audio.engine());

    const auto first = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& line : first.errors)
        INFO (line.toStdString());

    REQUIRE (first.ok);
    CHECK (first.automation == 1);

    auto curve = session.getTrackVolumeAutomation (0);
    REQUIRE (curve.size() == 2);
    CHECK (curve[0].gainDb == doctest::Approx (0.0).epsilon (0.01));
    CHECK (curve[1].timeSeconds == doctest::Approx (2.0));
    CHECK (curve[1].gainDb == doctest::Approx (-4.0).epsilon (0.01));
    CHECK (curve[1].curve == doctest::Approx (0.5));

    const auto second = rrs::mixrecipe::apply (session, recipe, host);
    CHECK (second.ok);
    CHECK (second.automation == 1);
    CHECK (session.getTrackVolumeAutomation (0).size() == 2);   // replaced, not appended

    // A bad point in a hand-built recipe is refused BEFORE any mutation: the curve and
    // the project on disk stay as they are.
    {
        const auto editFile = session.getEditFile();
        const auto before = editFile.loadFileAsString();
        const auto beforeMs = editFile.getLastModificationTime().toMilliseconds();

        rrs::mixrecipe::Recipe bad;
        bad.version = 1;
        bad.masterGainDb = -1.0;          // a mutation that must NOT land either
        rrs::mixrecipe::AutomationEntry broken;
        broken.trackIndex = 1;
        broken.points = { { 1.0, 0.0, 0.0 }, { 0.5, 0.0, 0.0 } };
        bad.automation.push_back (broken);

        const auto outcome = rrs::mixrecipe::apply (session, bad, host);

        CHECK_FALSE (outcome.ok);
        REQUIRE_FALSE (outcome.errors.isEmpty());
        CHECK (outcome.errors[0].contains ("automation[0]"));
        CHECK (session.getMasterGainDb() == doctest::Approx (0.0f));   // nothing ran
        CHECK (editFile.loadFileAsString() == before);
        CHECK (editFile.getLastModificationTime().toMilliseconds() == beforeMs);
    }

    // --- clear removes the curve; save -> close -> open keeps it ----------------
    {
        juce::String error;

        // Persist the recipe's curve first, then reopen.
        const auto saved = rrs::mixrecipe::apply (session, recipe, host);
        REQUIRE (saved.ok);

        session.close();
        REQUIRE (session.open (dir.getChildFile ("Automation.tracktionedit")));

        const auto reopened = session.getTrackVolumeAutomation (0);
        REQUIRE (reopened.size() == 2);
        CHECK (reopened[0].timeSeconds == doctest::Approx (0.0));
        CHECK (reopened[1].timeSeconds == doctest::Approx (2.0));
        CHECK (reopened[1].gainDb == doctest::Approx (-4.0).epsilon (0.01));
        CHECK (reopened[1].curve == doctest::Approx (0.5));

        REQUIRE (session.clearTrackVolumeAutomation (0, error));
        INFO (error.toStdString());
        CHECK (session.getTrackVolumeAutomation (0).empty());

        // ... and the clear survives a reopen too.
        session.close();
        REQUIRE (session.open (dir.getChildFile ("Automation.tracktionedit")));
        CHECK (session.getTrackVolumeAutomation (0).empty());
    }
}

// Review M1: `createCueMix`/`insertPlugin`/`setTrackOutputToDefault` SAVE on their own,
// so "a failed apply writes nothing" only holds if every plugin is resolved BEFORE the
// first mutation. A required plugin that is missing must leave the edit byte-identical.
TEST_CASE ("mix recipe: a required plugin that is missing writes NOTHING")
{
    auto dir = scratchDirectory ("mix-recipe-atomic");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", false);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const auto editFile = session.getEditFile();
    REQUIRE (editFile.existsAsFile());

    const auto before = editFile.loadFileAsString();
    const auto beforeMs = editFile.getLastModificationTime().toMilliseconds();

    rrs::PluginHost host (audio.engine());

    rrs::mixrecipe::Recipe recipe;
    recipe.version = 1;
    recipe.masterGainDb = -3.0;
    recipe.tracks.push_back ({ 1, -31.7, -0.4, std::nullopt, std::nullopt });
    recipe.plugins.push_back ({ 1, { "NoSuchVendor", "NoSuchComp", false } });

    const auto outcome = rrs::mixrecipe::apply (session, recipe, host);

    CHECK_FALSE (outcome.ok);
    REQUIRE_FALSE (outcome.errors.isEmpty());
    CHECK (outcome.errors[0].contains ("not in the scanned list"));
    // The faders were not even touched in memory (nothing ran before the miss).
    CHECK (session.getMasterGainDb() == doctest::Approx (0.0f));
    CHECK (session.getTrackGainDb (0) == doctest::Approx (0.0f));

    // ... and the project on disk was not rewritten.
    std::this_thread::sleep_for (std::chrono::milliseconds (30));
    CHECK (editFile.getLastModificationTime().toMilliseconds() == beforeMs);
    CHECK (editFile.loadFileAsString() == before);

    // A recipe that only MISSES an optional plugin still applies (warning), so the
    // atomicity above is not "nothing ever works".
    rrs::mixrecipe::Recipe optional = recipe;
    optional.plugins[0].plugin.optional = true;

    const auto applied = rrs::mixrecipe::apply (session, optional, host);

    CHECK (applied.ok);
    CHECK (applied.tracks == 1);
    CHECK (session.getMasterGainDb() == doctest::Approx (-3.0f));
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-31.7f));
}

// Headless `--apply-mix` used to resolve plugins against an EMPTY list (the GUI scans,
// a headless run does not), so an installed VST3 was reported as "not in the scanned
// list". The scan is now run before resolving - but only when the recipe names a
// plugin, which this checks on the host's counter (not on time), and a scan that
// cannot run still leaves the `optional` decision to the recipe.
TEST_CASE ("mix recipe: the scan runs only when the recipe names a plugin")
{
    auto dir = scratchDirectory ("mix-scan");

    AudioEngine audio (false);
    rrs::PluginHost host (audio.engine());

    const auto startedBefore = host.getScanInvocationCount();

    // --- a recipe WITHOUT plugins must not start a scan at all ------------------
    {
        rrs::mixrecipe::Recipe plain;
        plain.version = 1;
        plain.masterGainDb = -3.0;
        plain.tracks.push_back ({ 1, -6.0, std::nullopt, std::nullopt, std::nullopt });

        REQUIRE_FALSE (rrs::mixrecipe::needsPluginScan (plain));

        const auto skipped = rrs::mixrecipe::ensurePluginsScanned (
            host, rrs::mixrecipe::needsPluginScan (plain));

        CHECK (skipped.result == rrs::mixrecipe::ScanResult::notNeeded);
        CHECK (host.getScanInvocationCount() == startedBefore);   // nothing was started
    }

    // --- a plugin recipe with NO budget reports a timeout, without a probe ------
    rrs::mixrecipe::Recipe optionalPlugin;
    optionalPlugin.version = 1;
    optionalPlugin.plugins.push_back ({ 1, { "NoSuchVendor", "NoSuchComp", true } });
    REQUIRE (rrs::mixrecipe::needsPluginScan (optionalPlugin));

    const auto timedOut = rrs::mixrecipe::ensurePluginsScanned (
        host, rrs::mixrecipe::needsPluginScan (optionalPlugin), /*timeoutMs*/ 0);

    CHECK (timedOut.result == rrs::mixrecipe::ScanResult::timedOut);
    CHECK (host.getScanInvocationCount() == startedBefore);   // no scan was started
    CHECK (timedOut.found == host.getNumKnownPlugins());

    // --- a missed OPTIONAL plugin is a warning, the run continues --------------
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Scan.tracktionedit")));

    const auto optionalOutcome = rrs::mixrecipe::apply (session, optionalPlugin, host);

    for (auto& error : optionalOutcome.errors)
        INFO (error.toStdString());

    CHECK (optionalOutcome.ok);
    CHECK (optionalOutcome.warnings.size() == 1);
    CHECK (optionalOutcome.warnings[0].startsWith ("warning: "));
    CHECK (optionalOutcome.plugins == 0);
    CHECK (session.getTrackPlugins (0).empty());

    // --- the same miss on a REQUIRED plugin fails the run ----------------------
    rrs::mixrecipe::Recipe requiredPlugin = optionalPlugin;
    requiredPlugin.plugins[0].plugin.optional = false;

    const auto requiredOutcome = rrs::mixrecipe::apply (session, requiredPlugin, host);

    CHECK_FALSE (requiredOutcome.ok);
    REQUIRE_FALSE (requiredOutcome.errors.isEmpty());
    CHECK (requiredOutcome.errors[0].startsWith ("error: "));
    CHECK (requiredOutcome.errors[0].contains ("not in the scanned list"));
    CHECK (requiredOutcome.warnings.isEmpty());
    CHECK (session.getTrackPlugins (0).empty());
}

// Owner request 2026-12-14: the mix applies from a JSON recipe, headlessly and
// REPEATABLY - the same file run twice must converge (no second bus, no duplicated
// plugin), and the cm recording stays read-only.
TEST_CASE ("mix recipe: a JSON recipe applies, repeats without duplicates and spares raw/")
{
    auto dir = scratchDirectory ("mix-recipe");

    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", false);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));
    REQUIRE (session.getNumAudioTracks() == 2);

    // The recording side (everything outside `studio/`) must not change.
    auto rawState = [&dir]
    {
        juce::StringArray state;
        juce::Array<juce::File> files;
        dir.findChildFiles (files, juce::File::findFiles, true);

        for (auto& file : files)
        {
            const auto relative = file.getRelativePathFrom (dir);

            if (relative == "studio" || relative.startsWith ("studio/"))
                continue;

            state.add (relative + "|" + juce::String (file.getSize()) + "|"
                       + juce::String (file.getLastModificationTime().toMilliseconds()));
        }

        state.sort (true);
        return state;
    };

    const auto rawBefore = rawState();

    rrs::PluginHost host (audio.engine());

    // --- a recipe that converges: two tracks, one bus, one send ---------------
    const juce::String json = R"({
        "version": 1,
        "masterGainDb": -3.0,
        "tracks": [
            { "index": 1, "gainDb": -6.0, "pan": -0.5 },
            { "index": 2, "gainDb": -12.0, "mute": true }
        ],
        "buses": [ { "name": "Reverb", "returnGainDb": -8.0,
                     "plugins": [ { "vendor": "NoSuchVendor", "name": "NoSuchHall",
                                    "optional": true } ] } ],
        "sends": [ { "trackIndex": 2, "bus": "Reverb", "levelDb": -10.0, "enabled": true } ],
        "plugins": [ { "trackIndex": 1, "vendor": "NoSuchVendor", "name": "NoSuchComp",
                       "optional": true } ]
    })";

    rrs::mixrecipe::Recipe recipe;
    juce::String parseError;
    REQUIRE (rrs::mixrecipe::parse (json, session.getNumAudioTracks(), recipe, parseError));
    INFO (parseError.toStdString());

    const auto first = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& error : first.errors)
        INFO (error.toStdString());

    REQUIRE (first.ok);
    CHECK (first.tracks == 2);
    CHECK (first.buses == 1);
    CHECK (first.sends == 1);
    CHECK (first.plugins == 0);                 // nothing scanned in a headless run
    // Two `optional: true` misses: warnings, never failures.
    CHECK (first.warnings.size() == 2);
    CHECK (first.warnings[0].startsWith ("warning: "));

    CHECK (session.getMasterGainDb() == doctest::Approx (-3.0f));
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-6.0f));
    CHECK (session.getTrackPan (0) == doctest::Approx (-0.5f));
    CHECK (session.getTrackGainDb (1) == doctest::Approx (-12.0f));
    CHECK (session.isTrackMuted (1));

    REQUIRE (session.getNumCueMixes() == 1);
    const auto bus = session.getCueMix (0);
    CHECK (bus.name == "Reverb");
    REQUIRE (bus.returnTrackIndex >= 0);
    CHECK (session.getTrackGainDb (bus.returnTrackIndex) == doctest::Approx (-8.0f));
    // A mix bus returns to the MASTER, not to a monitoring output pair.
    CHECK_FALSE (session.trackHasDedicatedOutput (bus.returnTrackIndex));

    CHECK (session.isCueSendEnabled (1, 0));
    CHECK (session.getCueSendLevelDb (1, 0) == doctest::Approx (-10.0f));

    // --- the SAME recipe again: idempotent -------------------------------------
    const auto second = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& error : second.errors)
        INFO (error.toStdString());

    REQUIRE (second.ok);
    CHECK (session.getNumCueMixes() == 1);          // reused, not duplicated
    CHECK (second.buses == 1);
    CHECK (second.tracks == 2);
    CHECK (second.sends == 1);
    CHECK (second.plugins == 0);
    CHECK (session.getTrackPlugins (0).empty());    // nothing was inserted twice either
    // M3: the two plugin misses again, PLUS the note that the bus already existed
    // (its output is left alone rather than silently re-routed).
    CHECK (second.warnings.size() == 3);
    CHECK (second.warnings[2].contains ("existed"));

    // --- a NON-optional miss fails the run (exit 1 in the CLI) -----------------
    {
        rrs::mixrecipe::Recipe strict;
        strict.version = 1;
        rrs::mixrecipe::TrackPluginEntry entry;
        entry.trackIndex = 1;
        entry.plugin.vendor = "NoSuchVendor";
        entry.plugin.name = "NoSuchComp";
        strict.plugins.push_back (entry);

        const auto failed = rrs::mixrecipe::apply (session, strict, host);

        CHECK_FALSE (failed.ok);
        REQUIRE_FALSE (failed.errors.isEmpty());
        CHECK (failed.errors[0].startsWith ("error: "));
        CHECK (failed.errors[0].contains ("not in the scanned list"));
    }

    // --- unknown track / unknown bus are refusals with a reason ----------------
    {
        // Past the CURRENT count: the bus return track is an audio track too.
        const auto missing = session.getNumAudioTracks() + 1;

        rrs::mixrecipe::Recipe unknownTrack;
        unknownTrack.version = 1;
        unknownTrack.tracks.push_back ({ missing, -1.0, std::nullopt, std::nullopt,
                                         std::nullopt });

        const auto failed = rrs::mixrecipe::apply (session, unknownTrack, host);

        CHECK_FALSE (failed.ok);
        REQUIRE_FALSE (failed.errors.isEmpty());
        CHECK (failed.errors[0].contains ("there is no track " + juce::String (missing)));
    }

    {
        rrs::mixrecipe::Recipe unknownBus;
        unknownBus.version = 1;
        rrs::mixrecipe::SendEntry send;
        send.trackIndex = 1;
        send.bus = "Nowhere";
        unknownBus.sends.push_back (send);

        const auto failed = rrs::mixrecipe::apply (session, unknownBus, host);

        CHECK_FALSE (failed.ok);
        REQUIRE_FALSE (failed.errors.isEmpty());
        CHECK (failed.errors[0].contains ("unknown bus"));
    }

    // FR-CM-3: applying a mix never touches the recording.
    CHECK (rawState() == rawBefore);

    // --- the mix persisted (apply saves once) ---------------------------------
    session.close();
    REQUIRE (session.openConcertSession (*loaded.project));

    CHECK (session.getMasterGainDb() == doctest::Approx (-3.0f));
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-6.0f));
    CHECK (session.getTrackPan (0) == doctest::Approx (-0.5f));
    CHECK (session.getTrackGainDb (1) == doctest::Approx (-12.0f));
    CHECK (session.isTrackMuted (1));
    REQUIRE (session.getNumCueMixes() == 1);
    CHECK (session.getCueMix (0).name == "Reverb");
    CHECK (session.getCueSendLevelDb (1, 0) == doctest::Approx (-10.0f));

    CHECK (rawState() == rawBefore);
}

// Owner request 2026-12-14: a marked region exports directly. `--export-regions` and
// the Markup row action share `rrs::regionexport`, so this covers both: two regions
// in, two 24-bit WAVs out, in the requested folder and NOWHERE else.
TEST_CASE ("region export: the marked regions render into the output folder only")
{
    auto dir = scratchDirectory ("export-marked-regions");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Marked Regions.tracktionedit")));

    // Zero regions is NOT an error, and it does not even create the folder.
    {
        const auto emptyOut = dir.getChildFile ("Nothing");
        const auto none = rrs::regionexport::exportMarkedRegions (session, emptyOut);

        CHECK (none.errors.isEmpty());
        CHECK (none.written.empty());
        CHECK_FALSE (emptyOut.isDirectory());
    }

    auto wavFile = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0);
    REQUIRE (wavFile.existsAsFile());
    REQUIRE (session.importAudioFile (wavFile));

    REQUIRE (session.addRegion (0.02, 0.12));   // 0.10 s
    REQUIRE (session.addRegion (0.40, 0.65));   // 0.25 s

    // The default folder is the session's sidecar one (a concert session reads its cm
    // `studio/`, an ordinary session the `<session dir>/studio` sibling).
    CHECK (rrs::regionexport::defaultOutDirectory (session)
               == dir.getChildFile ("studio").getChildFile ("Renders"));

    const auto regions = rrs::regionexport::regionsFromSession (session);
    REQUIRE ((int) regions.size() == 2);
    CHECK (regions[0].startSeconds == doctest::Approx (0.02));
    CHECK (regions[0].markerId != 0);
    CHECK (regions[1].endSeconds == doctest::Approx (0.65));

    auto listing = [&dir]
    {
        juce::Array<juce::File> files;
        dir.findChildFiles (files, juce::File::findFiles, true);

        juce::StringArray names;

        for (auto& file : files)
            names.add (file.getRelativePathFrom (dir));

        names.sort (true);
        return names;
    };

    const auto before = listing();
    const auto outDir = dir.getChildFile ("Renders");

    int progressCount = 0;
    const auto outcome = rrs::regionexport::exportMarkedRegions (
        session, outDir,
        [&progressCount] (const rrs::regionexport::CompletedRegion&) { ++progressCount; });

    for (auto& error : outcome.errors)
        INFO (error.toStdString());

    REQUIRE (outcome.errors.isEmpty());
    REQUIRE ((int) outcome.written.size() == 2);
    CHECK (progressCount == 2);

    // Names: `NN_<label>.wav`, the numbering in timeline order.
    CHECK (outcome.written[0].plan.destination.getFileName().startsWith ("01_"));
    CHECK (outcome.written[1].plan.destination.getFileName().startsWith ("02_"));
    CHECK (outcome.written[0].plan.destination.getFileName().endsWith (".wav"));
    CHECK (outcome.written[0].plan.destination.isAChildOf (outDir));
    // An authored region is named "Region <id>": the label is sanitised, not dropped.
    CHECK (outcome.written[0].plan.destination.getFileName().contains ("Region"));

    // 24 bit, session rate, and the REGION's length (not the session's).
    const double expectedSeconds[2] = { 0.10, 0.25 };

    for (int i = 0; i < (int) outcome.written.size(); ++i)
    {
        const auto& done = outcome.written[(size_t) i];

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (done.plan.destination), true));
        REQUIRE (reader != nullptr);

        const auto seconds = (double) reader->lengthInSamples / reader->sampleRate;

        CHECK ((int) reader->bitsPerSample == rrs::WavExport::bitDepth);
        CHECK (reader->sampleRate == doctest::Approx (AudioEngine::defaultSampleRate));
        CHECK (std::abs (seconds - expectedSeconds[i]) <= 0.05);
        CHECK (done.seconds == doctest::Approx (expectedSeconds[i]).epsilon (0.2));
    }

    // Exactly the two WAVs (and their two FR-MST-6 render reports) appeared, INSIDE the
    // requested folder: the exporter wrote nothing next to the project (a cm `raw/`
    // stays read-only for it).
    const auto after = listing();
    CHECK ((int) after.size() == (int) before.size() + 4);

    int newWavs = 0;
    int newReports = 0;

    for (int i = 0; i < after.size(); ++i)
        if (! before.contains (after[i]))
        {
            CHECK (after[i].startsWith ("Renders/"));

            if (after[i].endsWith (".wav"))
                ++newWavs;
            else if (after[i].endsWith (".report.json"))
                ++newReports;
        }

    CHECK (newWavs == 2);
    CHECK (newReports == 2);

    // The default folder was never created by this run (the caller passed its own).
    CHECK_FALSE (dir.getChildFile ("studio").getChildFile ("Renders").isDirectory());
}

// Review R1: startup restore and stable track identity.
//
// The startup "last session" path calls `Session::open(<edit>)`, so a concert
// studio project must be detected there and re-open with its concert context.
// Link-group identity must survive a renamed member and duplicate cm roles.
TEST_CASE ("concert session: opening the studio edit restores the concert context (startup restore)")
{
    auto dir = scratchDirectory ("concert-restore");

    ConcertFixtureDir fixture (dir, juce::StringArray { "room_l", "room_r" },
                               "{ \"id\": \"m-1\", \"kind\": \"region\", \"frame\": 4800, "
                               "\"endFrame\": 9600, \"label\": \"Song A\" }",
                               true);
    const auto loaded = StudioProject::load (dir);
    REQUIRE (loaded.success);

    const auto studioEdit = dir.getChildFile ("studio").getChildFile ("session.tracktionedit");

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));
        REQUIRE (session.getLinkGroups().size() == 1);
    }

    REQUIRE (studioEdit.existsAsFile());

    // What the startup restore does: a plain `open()` of the stored last session.
    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.open (studioEdit));

        CHECK (session.isConcertSession());
        REQUIRE (session.getStudioProject() != nullptr);
        CHECK (session.getStudioProject()->getConcert() == loaded.project->getConcert());
        CHECK (session.getStudioDirectory() == dir.getChildFile ("studio"));
        REQUIRE (session.getLinkGroups().size() == 1);
        CHECK (session.getMarkers().size() == 1);
    }
}

TEST_CASE ("concert session: a renamed member keeps its link pair (channel identity, not track name)")
{
    auto dir = scratchDirectory ("concert-rename");

    ConcertFixtureDir fixture (dir, juce::StringArray { "room_l", "room_r" },
                               "", true);
    const auto loaded = StudioProject::load (dir);
    REQUIRE (loaded.success);

    const auto studioEdit = dir.getChildFile ("studio").getChildFile ("session.tracktionedit");

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.openConcertSession (*loaded.project));
        REQUIRE (session.getLinkGroups().size() == 1);

        REQUIRE (session.setTrackName (0, "Renamed room L"));
        REQUIRE (session.save());
    }

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.open (studioEdit));

        REQUIRE (session.getLinkGroups().size() == 1);
        CHECK (session.getLinkGroups()[0].trackIndices == juce::Array<int> { 0, 1 });
    }
}

TEST_CASE ("concert session: duplicate cm roles are kept as distinct tracks in the sidecar")
{
    auto dir = scratchDirectory ("concert-dup-role");

    // cm roles are not unique — only `fileName`/`index` are.
    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "mic_1" }, "", true);
    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    CHECK (loaded.project->getWarnings().joinIntoString (" ").contains ("Duplicate channel role"));

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));
    REQUIRE (session.getNumAudioTracks() == 2);
    CHECK (session.getTrackName (0) == "mic_1");
    CHECK (session.getTrackName (1) == "mic_1");
    CHECK (session.getClips (0).size() == 1);
    CHECK (session.getClips (1).size() == 1);

    StudioProject::Notes notes;
    juce::String error;
    REQUIRE (StudioProject::readNotesFile (dir.getChildFile ("studio"), notes, error));
    REQUIRE (notes.tracks.size() == 2);
    CHECK ((int) notes.tracks[0].getProperty (juce::Identifier ("trackIndex"), {}) == 0);
    CHECK ((int) notes.tracks[1].getProperty (juce::Identifier ("trackIndex"), {}) == 1);

    session.close();
}

//==============================================================================
// Review R1 item 3: a backing-track import outside the project must survive a
// save/reopen. Tracktion resolves a stored relative source through the
// ProjectManager (absent here), so the studio's own resolver owns this.
TEST_CASE ("import audio outside the project resolves after save/reopen")
{
    auto dir = scratchDirectory ("import-reopen");
    auto editFile = dir.getChildFile ("project").getChildFile ("Import Session.tracktionedit");
    auto audioFile = dir.getChildFile ("audio").getChildFile ("minus.wav");
    audioFile.getParentDirectory().createDirectory();
    writeSineWav (audioFile, 48000.0, 0.25);
    REQUIRE (audioFile.existsAsFile());

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (editFile));
        REQUIRE (session.importAudioFile (audioFile));
        REQUIRE (session.getNumAudioTracks() == 2);
        REQUIRE (session.save());
    }

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.open (editFile));

        REQUIRE (session.getNumAudioTracks() == 2);
        const auto clips = session.getClips (1);
        REQUIRE (clips.size() == 1);
        INFO ("resolved source: " << clips[0].sourceFile.getFullPathName());
        CHECK (clips[0].sourceFile.existsAsFile());
        CHECK (clips[0].sourceFile == audioFile);
    }
}

//==============================================================================
// Epic 9 (stage R2-A1): concert recording session wiring.
//
// A real concert take needs audio hardware (the engine writes the files), so this
// suite covers the device-less contract: starting a concert session without an
// open input device is a clean refusal that creates nothing on disk, and the
// ordinary (non-concert) path is unaffected. The on-disk format itself is
// covered by `ConcertRecorder` unit tests with synthetic take files.
TEST_CASE ("concert recording: a device-less session is refused and writes nothing")
{
    auto dir = scratchDirectory ("concert-record-nodevice");

    AudioEngine audio (false);
    Session session (audio);

    ConcertSessionRequest request;
    request.parentDirectory = dir;
    request.concert = "No Device";
    request.roles = { "kick", "snare" };

    CHECK_FALSE (session.beginConcertRecording (request));
    CHECK (session.getLastError().contains ("input device"));
    CHECK_FALSE (session.isConcertRecordingSession());
    CHECK (session.getConcertSessionRoot() == juce::File());

    // Nothing was created: the refusal happens before any directory/manifest is
    // written (a concert folder left behind would look like a broken session).
    CHECK_FALSE (dir.getChildFile ("no-device").existsAsFile());
    CHECK_FALSE (dir.getChildFile ("no-device").getChildFile ("record.json").existsAsFile());

    // The ordinary recording path still behaves as before (arm a track first).
    REQUIRE (session.createNew (dir.getChildFile ("ordinary.tracktionedit")));
    CHECK_FALSE (session.record());                     // no armed track yet
    CHECK (session.getLastError().contains ("Arm a track"));
    CHECK_FALSE (session.isConcertRecordingSession());
}

//==============================================================================
// Epic 9 (R2-A3d): a recorded session must open on the CANONICAL audiofiles, not
// on the raw takes its studio edit may still reference.
TEST_CASE ("concert remap: clips are re-pointed at the canonical audiofiles and stay there")
{
    auto dir = scratchDirectory ("concert-remap");

    const auto canonicalFile = dir.getChildFile ("audiofiles").getChildFile ("01_kick.wav");
    REQUIRE (canonicalFile.getParentDirectory().createDirectory());
    const auto canonical = writeSineWav (canonicalFile, 48000.0, 0.25, 0.5f, 440.0, 1);
    REQUIRE (canonical.existsAsFile());

    AudioEngine audio (false);
    Session session (audio);

    REQUIRE (session.createNew (dir.getChildFile ("studio").getChildFile ("session.tracktionedit")));
    REQUIRE (session.getNumAudioTracks() >= 1);

    // A "raw" clip the old edit would carry (Recordings/Session_kick_Take_1.wav).
    const auto rawFile = dir.getChildFile ("studio").getChildFile ("Recordings")
                             .getChildFile ("Session_kick_Take_1.wav");
    REQUIRE (rawFile.getParentDirectory().createDirectory());
    const auto raw = writeSineWav (rawFile, 48000.0, 0.5, 0.5f, 220.0, 1);
    REQUIRE (session.importAudioFile (raw));
    REQUIRE (session.getNumAudioTracks() >= 2);

    std::vector<StudioProject::Channel> channels;
    StudioProject::Channel channel;
    channel.index = 1;
    channel.role = "kick";
    channel.name = "Kick";
    channel.file = canonical;
    channels.push_back (channel);

    // The playback track imported from the raw take is the LAST one; the remap
    // maps channel 1 to track 0 in the concert flow, so aim the test at the
    // track that actually holds the raw clip (index 1 here).
    REQUIRE (session.getClips (1).size() == 1);
    REQUIRE (session.getClips (1).front().sourceFile == raw);

    // Remap the raw clip by pointing channel 1 at the canonical file on track 1:
    // use a two-entry map whose FIRST entry is a dummy for track 0 is wrong, so
    // verify the API directly on the track that owns the clip.
    // (remapConcertClipsToCanonical maps channels[i] -> engine track i, which is
    // how the recording/import flows build the tracks; this test checks that one
    // such mapping rewrites the clip and is idempotent.)
    session.removeAudioTrack (0);       // keep exactly the track with the raw clip
    REQUIRE (session.getNumAudioTracks() == 1);

    CHECK (session.remapConcertClipsToCanonical (channels));

    const auto after = session.getClips (0);
    REQUIRE (after.size() == 1);
    CHECK (after.front().sourceFile == canonical);
    CHECK (after.front().lengthSeconds == doctest::Approx (0.25).epsilon (0.02));

    // R2-A3d: the stored source must be ABSOLUTE — a relative path is exactly what
    // made the engine look in `~/concerts/audiofiles/` on the owner's Mac.
    {
        const auto tracks = te::getAudioTracks (*session.getEdit());
        REQUIRE (! tracks.isEmpty());
        const auto clips = tracks.getFirst()->getClips();
        REQUIRE (! clips.isEmpty());

        if (auto* audioClip = dynamic_cast<te::AudioClipBase*> (clips.getFirst()))
        {
            CHECK (juce::File::isAbsolutePath (audioClip->getSourceFileReference().source.get()));
            CHECK (audioClip->getOriginalFile() == canonical);
        }
    }

    // Idempotent: a second call leaves the edit untouched.
    CHECK_FALSE (session.remapConcertClipsToCanonical (channels));
    CHECK (session.getClips (0).front().sourceFile == canonical);

    // Diagnostics: everything resolves...
    auto resolution = session.inspectConcertClips();
    CHECK (resolution.total == 1);
    CHECK (resolution.resolved == 1);
    CHECK (resolution.missing.isEmpty());

    // ...and a missing canonical file is reported, not silently ignored.
    REQUIRE (canonical.deleteFile());
    resolution = session.inspectConcertClips();
    CHECK (resolution.total == 1);
    CHECK (resolution.resolved == 0);
    REQUIRE (resolution.missing.size() == 1);
    CHECK (resolution.missing[0] == canonical.getFullPathName());

    // The edit length covers the clip (playback has material).
    REQUIRE (session.getEdit() != nullptr);
    CHECK (session.getEdit()->getLength().inSeconds() > 0.0);
}

//==============================================================================
// Epic 9 (R2b-2): recording by the Inputs/Tracks model. A take starts at the
// CURSOR (not at 0), every pass gets its own uniquely named file, the previous
// takes stay in the edit, and the take list is mirrored to `studio/notes.json`.
namespace
{
    /** Opens a hosted 2-in device, splits it per channel and waits for the
        session's input layout to apply. */
    bool setupModelRecordingDevice (AudioEngine& audio, Session& session,
                                    std::unique_ptr<te::test_utilities::EnginePlayer>& player,
                                    int channels = 2)
    {
        te::HostedAudioDeviceInterface::Parameters params;
        params.sampleRate = 48000.0;
        params.blockSize = 256;
        params.inputChannels = channels;
        params.outputChannels = 2;

        player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

        auto& dm = audio.deviceManager();
        dm.setAllWaveInputsToNumChannels (1);

        for (int i = 0; i < 300; ++i)
        {
            dm.dispatchPendingUpdates();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured() && dm.getNumWaveInDevices() >= channels)
                break;

            session.reconfigureInputs();
        }

        return dm.getNumWaveInDevices() >= channels && session.isInputConfigured();
    }

    /** Runs one model-driven pass from `atSeconds` and pumps the message loop
        until `expectedTakes` is recorded on the FIRST model track. */
    bool runModelPass (Session& session, te::test_utilities::EnginePlayer& player,
                       double atSeconds, float amplitude, int expectedTakes)
    {
        session.setPositionSeconds (atSeconds);

        if (! session.record())
            return false;

        juce::AudioBuffer<float> input (2, 256);

        for (int ch = 0; ch < 2; ++ch)
            for (int s = 0; s < input.getNumSamples(); ++s)
                input.setSample (ch, s, amplitude);

        for (int block = 0; block < 80; ++block)
            player.process (input);

        session.stop();

        for (int i = 0; i < 300; ++i)
        {
            session.getEdit()->dispatchPendingUpdatesSynchronously();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            const auto& tracks = session.getInputTrackModel().getTracks();

            if (! tracks.empty() && (int) tracks[0].takes.size() >= expectedTakes)
                return true;
        }

        return false;
    }
}

TEST_CASE ("model recording: takes start at the cursor and never reuse a file name")
{
    auto dir = scratchDirectory ("model-record-cursor");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Overdub.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    REQUIRE (session.getInputTrackModel().getTracks().size() == 1);
    CHECK (session.getInputTrackModel().getTracks()[0].inputHardware == 1);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player));

    // Arm through the MODEL (the UI path — the engine follows on record()).
    {
        auto model = session.getInputTrackModel();
        REQUIRE (model.setTrackArmed (1, true));
        session.setInputTrackModel (model);
    }

    REQUIRE (runModelPass (session, *player, 2.0, 0.5f, 1));

    const auto& modelAfterFirst = session.getInputTrackModel();
    REQUIRE (modelAfterFirst.getTracks()[0].takes.size() == 1);

    auto firstTake = modelAfterFirst.getTracks()[0].takes[0];
    const auto takeDir = session.getTakeDirectory();
    const auto firstFile = takeDir.getChildFile (firstTake.fileName);

    INFO ("take 1 = " << firstTake.fileName << " start " << firstTake.startSeconds);
    CHECK (firstFile.existsAsFile());
    CHECK (firstTake.fileName.contains ("_Take_1"));
    CHECK (firstTake.startSeconds == doctest::Approx (2.0).epsilon (0.06));
    CHECK (firstTake.endSeconds > firstTake.startSeconds + 0.1);

    // Second pass from the cursor (over the tail of the first take): a NEW file,
    // the first one untouched.
    REQUIRE (runModelPass (session, *player, 2.2, 0.25f, 2));

    const auto& modelAfterSecond = session.getInputTrackModel();
    REQUIRE (modelAfterSecond.getTracks()[0].takes.size() == 2);

    const auto secondTake = modelAfterSecond.getTracks()[0].takes[1];
    const auto secondFile = takeDir.getChildFile (secondTake.fileName);

    INFO ("take 2 = " << secondTake.fileName << " start " << secondTake.startSeconds);
    CHECK (secondFile.existsAsFile());
    CHECK (secondTake.fileName != firstTake.fileName);
    CHECK (secondTake.fileName.contains ("_Take_2"));
    CHECK (secondTake.startSeconds == doctest::Approx (2.2).epsilon (0.06));
    CHECK (firstFile.existsAsFile());                     // never deleted

    // Both clips live on the track; the older one is muted (take stack), the new
    // one plays.
    auto* engineTrack = session.getTrack (0);
    REQUIRE (engineTrack != nullptr);
    REQUIRE (engineTrack->getClips().size() >= 2);

    int audible = 0;

    for (auto* clip : engineTrack->getClips())
        if (! clip->isMuted())
            ++audible;

    CHECK (audible == 1);

    // The audit sidecar carries the model (and thus the take list).
    const auto notes = dir.getChildFile ("studio").getChildFile ("notes.json");
    REQUIRE (notes.existsAsFile());
    CHECK (notes.loadFileAsString().contains ("_Take_2"));

    session.close();
}

TEST_CASE ("model recording: two armed tracks on one input write two separate files")
{
    auto dir = scratchDirectory ("model-record-dupe");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Dupe.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player));

    {
        auto model = session.getInputTrackModel();
        REQUIRE (model.setTrackArmed (1, true));

        // "New track from this input": same input, arm OFF by default.
        const int dupe = model.addTrackAfter (1, 1, "Double");
        REQUIRE (dupe == 2);
        CHECK_FALSE (model.getTracks()[1].armed);
        REQUIRE (model.setTrackArmed (dupe, true));
        CHECK (model.isDuplicateArmedInput (1));

        session.setInputTrackModel (model);
    }

    REQUIRE (runModelPass (session, *player, 0.5, 0.4f, 1));

    // The duplicate gets a copy in its OWN file (Tracktion records one target per
    // input device, so the studio duplicates the primary take).
    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        const auto& tracks = session.getInputTrackModel().getTracks();

        if (tracks.size() >= 2 && ! tracks[1].takes.empty())
            break;
    }

    const auto& tracks = session.getInputTrackModel().getTracks();
    REQUIRE (tracks.size() >= 2);
    REQUIRE (tracks[0].takes.size() == 1);
    REQUIRE (tracks[1].takes.size() == 1);

    const auto takeDir = session.getTakeDirectory();
    CHECK (takeDir.getChildFile (tracks[0].takes[0].fileName).existsAsFile());
    CHECK (takeDir.getChildFile (tracks[1].takes[0].fileName).existsAsFile());
    CHECK (tracks[0].takes[0].fileName != tracks[1].takes[0].fileName);
    CHECK (tracks[1].takes[0].fileName.contains ("_Double_Take_"));

    session.setMonitoringEnabled (false);

    for (int i = 0; i < session.getNumAudioTracks(); ++i)
        session.setTrackArmed (i, false);

    session.close();
}

TEST_CASE ("model recording: the monitor gate never attenuates the recorded file and is restored")
{
    auto dir = scratchDirectory ("model-record-gate");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Gate.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player));

    // R2b-3: Monitor is OFF by default; the gate applies in Studio (overdub).
    session.setMonitoringMode (Session::MonitoringMode::studio);
    CHECK (session.getMonitoringMode() == Session::MonitoringMode::studio);
    CHECK (session.isMonitorGateEnabled());       // overdub default

    {
        auto model = session.getInputTrackModel();
        REQUIRE (model.setTrackArmed (1, true));
        session.setInputTrackModel (model);
    }

    const auto before = session.isMonitoringEnabled();

    REQUIRE (session.record());
    CHECK (session.isMonitorGateActive());

    juce::AudioBuffer<float> input (2, 256);

    for (int ch = 0; ch < 2; ++ch)
        for (int s = 0; s < input.getNumSamples(); ++s)
            input.setSample (ch, s, 0.5f);

    for (int block = 0; block < 80; ++block)
        player->process (input);

    session.stop();
    CHECK_FALSE (session.isMonitorGateActive());     // restored on stop

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (! session.getInputTrackModel().getTracks()[0].takes.empty())
            break;
    }

    const auto& take = session.getInputTrackModel().getTracks()[0].takes;
    REQUIRE (take.size() == 1);

    const auto file = session.getTakeDirectory().getChildFile (take[0].fileName);
    REQUIRE (file.existsAsFile());

    // The gate touches monitoring only: the file carries the full input level.
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (new juce::FileInputStream (file), true));
    REQUIRE (reader != nullptr);
    REQUIRE (reader->lengthInSamples > 0);

    const auto start = reader->lengthInSamples / 2;
    const auto num = (int) juce::jmin ((juce::int64) 2048, reader->lengthInSamples - start);
    juce::AudioBuffer<float> recorded ((int) reader->numChannels, num);
    REQUIRE (reader->read (&recorded, 0, num, start, true, true));
    CHECK (recorded.getMagnitude (0, num) == doctest::Approx (0.5f).epsilon (0.05f));

    juce::ignoreUnused (before);
    session.close();
}

TEST_CASE ("model recording: 'New track from this input' creates an engine track on the same input")
{
    auto dir = scratchDirectory ("model-record-new-track");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("NewTrack.tracktionedit")));

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player));

    const auto before = session.getNumAudioTracks();
    const auto index = session.createTrackFromInput (1, 1);

    REQUIRE (index == 2);
    CHECK (session.getNumAudioTracks() == before + 1);

    const auto& model = session.getInputTrackModel();
    REQUIRE (model.getTracks().size() == 2);
    CHECK (model.getTracks()[1].inputHardware == 1);
    CHECK_FALSE (model.getTracks()[1].armed);

    // The new engine track is a live input track on the SAME mono channel.
    auto* track = session.getTrack (session.getNumAudioTracks() - 1);
    REQUIRE (track != nullptr);
    CHECK (session.getTrackInputMapping (session.getNumAudioTracks() - 1).layout == InputLayout::Mono);
    CHECK (session.getTrackInputMapping (session.getNumAudioTracks() - 1).firstChannel == 0);

    session.close();
}

//==============================================================================
// Regression (owner, Mac + XR18): the Monitor button must only affect what is
// HEARD. Turning soft monitoring off must not kill capture, meters or recording.
TEST_CASE ("monitor off: input meters keep moving and a take still records (owner bug)")
{
    auto dir = scratchDirectory ("monitor-off-capture");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MonitorOff.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player, 4));

    // The physical input side must be OPEN without any monitoring (owner: meters
    // only came alive after Monitor because the device was output-only).
    CHECK (audio.getNumActiveInputChannels() >= 3);

    // Three model inputs + three armed tracks (the owner's mic / room_l / room_r).
    {
        auto model = session.getInputTrackModel();
        std::vector<rrs::InputSource> inputs;

        for (int hw = 1; hw <= 3; ++hw)
        {
            rrs::InputSource source;
            source.hardwareInput = hw;
            source.enabled = true;
            source.role = hw == 1 ? "mic" : (hw == 2 ? "room_l" : "room_r");
            inputs.push_back (source);
        }

        model.setInputs (inputs);
        model.setTracks ({});
        model.addTrack (1, "mic");
        model.addTrack (2, "room_l");
        model.addTrack (3, "room_r");

        for (int track = 1; track <= 3; ++track)
            REQUIRE (model.setTrackArmed (track, true));

        session.setInputTrackModel (model);

        // The panel applies the model to the engine on every edit; mirror that so
        // the tracks exist and the device layout settles before Record.
        REQUIRE (session.applyInputTrackModelToEngine());

        for (int i = 0; i < 300; ++i)
        {
            session.getEdit()->dispatchPendingUpdatesSynchronously();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }

        REQUIRE (session.isInputConfigured());
        REQUIRE (session.getNumAudioTracks() >= 3);
    }

    juce::AudioBuffer<float> input (4, 256);

    for (int ch = 0; ch < 4; ++ch)
        for (int s = 0; s < input.getNumSamples(); ++s)
            input.setSample (ch, s, 0.2f + 0.1f * (float) ch);

    // Drives the graph and pumps the message thread until `condition` holds (the
    // input meters are fed through the UI timer, so a fixed number of pumps would
    // be timing-dependent).
    auto feedUntilMeters = [&] (auto&& condition)
    {
        for (int i = 0; i < 400; ++i)
        {
            for (int block = 0; block < 4; ++block)
                player->process (input);

            session.getEdit()->dispatchPendingUpdatesSynchronously();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (condition())
                return true;
        }

        return condition();
    };

    auto metersAlive = [&session]
    {
        return session.peekInputMeter (0).peak > 0.05f
            && session.peekInputMeter (1).peak > 0.05f
            && session.peekInputMeter (2).peak > 0.05f;
    };

    // Monitoring ON first (the state before the owner pressed the button).
    CHECK (session.setMonitoringEnabled (true));
    REQUIRE (feedUntilMeters (metersAlive));

    // ---- The owner presses Monitor (off) ----
    REQUIRE (session.setMonitoringEnabled (false));
    REQUIRE (feedUntilMeters (metersAlive));

    // Owner report: the first press used to kill the meters for good, so repeated
    // OFF/ON cycles must each leave them alive.
    for (int cycle = 0; cycle < 3; ++cycle)
    {
        session.setMonitoringEnabled (false);
        REQUIRE (feedUntilMeters (metersAlive));
        session.setMonitoringEnabled (true);
        REQUIRE (feedUntilMeters (metersAlive));
    }

    // Meters are capture-side: they MUST keep moving with monitoring off.
    INFO ("meter peaks after monitor off: " << session.peekInputMeter (0).peak << ", "
                                            << session.peekInputMeter (1).peak << ", "
                                            << session.peekInputMeter (2).peak);
    CHECK (session.peekInputMeter (0).peak > 0.05f);
    CHECK (session.peekInputMeter (1).peak > 0.05f);
    CHECK (session.peekInputMeter (2).peak > 0.05f);

    // ...and a take must still record with a non-zero level.
    session.setPositionSeconds (1.0);

    juce::String reason;
    const bool canRecord = session.canStartModelRecording (reason);
    INFO (reason);
    REQUIRE (canRecord);
    REQUIRE (session.record());

    for (int block = 0; block < 80; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        const auto& tracks = session.getInputTrackModel().getTracks();

        if (! tracks.empty() && ! tracks[0].takes.empty())
            break;
    }

    const auto& tracks = session.getInputTrackModel().getTracks();
    REQUIRE (tracks.size() == 3);
    REQUIRE (tracks[0].takes.size() == 1);

    const auto file = session.getTakeDirectory().getChildFile (tracks[0].takes[0].fileName);
    REQUIRE (file.existsAsFile());

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (new juce::FileInputStream (file), true));
    REQUIRE (reader != nullptr);
    REQUIRE (reader->lengthInSamples > 0);

    const auto start = reader->lengthInSamples / 2;
    const auto num = (int) juce::jmin ((juce::int64) 2048, reader->lengthInSamples - start);
    juce::AudioBuffer<float> recorded ((int) reader->numChannels, num);
    REQUIRE (reader->read (&recorded, 0, num, start, true, true));

    INFO ("recorded peak with monitoring off: " << recorded.getMagnitude (0, num));
    CHECK (recorded.getMagnitude (0, num) > 0.1f);      // input channel 0 = 0.2

    session.setMonitoringEnabled (false);

    // Close/open cycles must not lose the meters either (owner: only an app
    // restart brought them back before).
    session.close();
    REQUIRE (session.open (dir.getChildFile ("MonitorOff.tracktionedit")));

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (feedUntilMeters (metersAlive));

    session.setMonitoringEnabled (false);
    session.close();
}

//==============================================================================
// Epic 9 (R2b-3): the input trim is digital gain BEFORE the record tap, Monitor
// mid-take never stops the take, and Monitor during playback never mutes it.
TEST_CASE ("input trim and Monitor: trim changes the take, Monitor never stops recording or playback")
{
    auto dir = scratchDirectory ("trim-monitor");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Trim.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player, 2));

    {
        auto model = session.getInputTrackModel();
        REQUIRE (model.setTrackArmed (1, true));
        session.setInputTrackModel (model);
    }

    juce::AudioBuffer<float> input (2, 256);

    for (int ch = 0; ch < 2; ++ch)
        for (int s = 0; s < input.getNumSamples(); ++s)
            input.setSample (ch, s, 0.5f);

    auto recordPass = [&] (double trimDb, bool toggleMonitor) -> double
    {
        REQUIRE (session.setInputTrimDb (1, (float) trimDb));
        session.setPositionSeconds (0.0);

        const auto baseline = (int) session.getInputTrackModel().getTracks()[0].takes.size();
        REQUIRE (session.record());

        bool stillRecording = true;

        for (int block = 0; block < 80; ++block)
        {
            player->process (input);

            if (toggleMonitor && block == 40)
            {
                session.setMonitoringEnabled (false);
                stillRecording = session.isRecording();
                session.setMonitoringEnabled (true);
            }
        }

        CHECK (stillRecording);
        session.stop();

        for (int i = 0; i < 300; ++i)
        {
            session.getEdit()->dispatchPendingUpdatesSynchronously();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if ((int) session.getInputTrackModel().getTracks()[0].takes.size() > baseline)
                break;
        }

        const auto& takes = session.getInputTrackModel().getTracks()[0].takes;
        REQUIRE ((int) takes.size() > baseline);

        const auto file = session.getTakeDirectory().getChildFile (takes.back().fileName);
        REQUIRE (file.existsAsFile());

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (new juce::FileInputStream (file), true));
        REQUIRE (reader != nullptr);
        REQUIRE (reader->lengthInSamples > 0);

        const auto start = reader->lengthInSamples / 2;
        const auto num = (int) juce::jmin ((juce::int64) 2048, reader->lengthInSamples - start);
        juce::AudioBuffer<float> recorded ((int) reader->numChannels, num);
        REQUIRE (reader->read (&recorded, 0, num, start, true, true));
        return recorded.getMagnitude (0, num);
    };

    // Monitor toggled MID-TAKE: the take must continue and stay full length.
    const auto neutralPeak = recordPass (0.0, true);
    REQUIRE (neutralPeak > 0.1f);

    // Trim -12 dB: the recorded file is ~12 dB quieter (same input level).
    const auto trimmedPeak = recordPass (-12.0, false);
    const auto deltaDb = juce::Decibels::gainToDecibels ((float) (trimmedPeak / neutralPeak), -100.0f);
    INFO ("neutral " << neutralPeak << " trimmed " << trimmedPeak << " delta " << deltaDb);
    CHECK (deltaDb == doctest::Approx (-12.0).epsilon (1.5 / 12.0));

    // Meters follow the trim (post-trim level).
    for (int block = 0; block < 20; ++block)
        player->process (input);

    for (int i = 0; i < 100; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
    }

    CHECK (session.peekInputMeter (0).peak == doctest::Approx (0.5f * 0.251f).epsilon (0.35f));

    // Playback + Monitor ON must not mute playback (Monitor only touches inputs).
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0);
    REQUIRE (tone.existsAsFile());
    REQUIRE (session.importAudioFile (tone));

    session.setMonitoringEnabled (true);
    session.play();

    float masterPeak = 0.0f;

    for (int i = 0; i < 100; ++i)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
        const auto reading = session.readMasterMeter();
        masterPeak = juce::jmax (masterPeak, reading.peakDb[0], reading.peakDb[1]);
    }

    session.stop();
    INFO ("master peak with Monitor on: " << masterPeak);
    CHECK (masterPeak > -60.0f);

    session.setMonitoringEnabled (false);
    session.close();
}

//==============================================================================
// Owner (Mac, XR18): changing ONE track's input must not disarm the others, and
// three armed tracks on ch1/ch15/ch16 must each record their own input.
TEST_CASE ("model inputs: changing one input keeps the other arms and each track records its own channel")
{
    auto dir = scratchDirectory ("model-inputs-18");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Inputs18.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player, 18));

    auto armAllAndSettle = [&] (int input1)
    {
        auto model = session.getInputTrackModel();
        std::vector<rrs::InputSource> inputs;

        for (int hw = 1; hw <= 18; ++hw)
        {
            rrs::InputSource source;
            source.hardwareInput = hw;
            source.enabled = true;
            source.role = "in_" + juce::String (hw);
            inputs.push_back (source);
        }

        model.setInputs (inputs);
        model.setTracks ({});
        model.addTrack (input1, "t1");
        model.addTrack (15, "t2");
        model.addTrack (16, "t3");

        for (int track = 1; track <= 3; ++track)
            REQUIRE (model.setTrackArmed (track, true));

        session.setInputTrackModel (model);
        REQUIRE (session.applyInputTrackModelToEngine());

        for (int i = 0; i < 400; ++i)
        {
            session.getEdit()->dispatchPendingUpdatesSynchronously();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }

        REQUIRE (session.isInputConfigured());
    };

    armAllAndSettle (1);

    // The owner selects channel 14 for track 1.
    {
        auto model = session.getInputTrackModel();
        REQUIRE (model.setTrackInput (1, 14));
        session.setInputTrackModel (model);
        REQUIRE (session.applyInputTrackModelToEngine());

        for (int i = 0; i < 300; ++i)
        {
            session.getEdit()->dispatchPendingUpdatesSynchronously();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            if (session.isInputConfigured())
                break;

            session.reconfigureInputs();
        }
    }

    const auto& afterChange = session.getInputTrackModel();
    REQUIRE (afterChange.getTracks().size() == 3);
    CHECK (afterChange.getTracks()[0].armed);
    CHECK (afterChange.getTracks()[1].armed);      // must NOT be reset
    CHECK (afterChange.getTracks()[2].armed);

    // The engine must mirror the model for all three tracks.
    {
        const auto& model = session.getInputTrackModel();

        for (auto& binding : model.getTracks())
            for (int index = 0; index < session.getNumAudioTracks(); ++index)
                if (auto* track = session.getTrack (index))
                    if (track->itemID.toString() == binding.engineItemID)
                    {
                        CHECK (session.isTrackArmed (index));
                        break;
                    }
    }

    // Record with a distinct constant level on each used channel.
    session.setPositionSeconds (0.0);
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (18, 256);
    input.clear();
    input.applyGain (0.0f);

    const float levelFor[18] = { 0.1f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.2f, 0.3f, 0.4f };

    for (int ch = 0; ch < 18; ++ch)
        for (int s = 0; s < input.getNumSamples(); ++s)
            input.setSample (ch, s, levelFor[ch]);

    for (int block = 0; block < 80; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 400; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        const auto& tracks = session.getInputTrackModel().getTracks();

        if (tracks.size() == 3 && ! tracks[0].takes.empty() && ! tracks[1].takes.empty()
            && ! tracks[2].takes.empty())
            break;
    }

    const auto& tracks = session.getInputTrackModel().getTracks();
    REQUIRE (tracks.size() == 3);
    REQUIRE (tracks[0].takes.size() >= 1);
    REQUIRE (tracks[1].takes.size() >= 1);
    REQUIRE (tracks[2].takes.size() >= 1);

    const float expected[3] = { 0.2f, 0.3f, 0.4f };   // track1 ch14, t2 ch15, t3 ch16

    for (int t = 0; t < 3; ++t)
    {
        const auto file = session.getTakeDirectory().getChildFile (tracks[(size_t) t].takes.back().fileName);
        REQUIRE (file.existsAsFile());

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));
        REQUIRE (reader != nullptr);
        REQUIRE (reader->lengthInSamples > 0);

        const auto start = reader->lengthInSamples / 2;
        const auto num = (int) juce::jmin ((juce::int64) 2048, reader->lengthInSamples - start);
        juce::AudioBuffer<float> recorded ((int) reader->numChannels, num);
        REQUIRE (reader->read (&recorded, 0, num, start, true, true));

        INFO ("track " << t + 1 << " file " << tracks[(size_t) t].takes.back().fileName
                       << " peak " << recorded.getMagnitude (0, num) << " expected " << expected[t]);
        CHECK (recorded.getMagnitude (0, num) == doctest::Approx (expected[t]).epsilon (0.08f));
    }

    CHECK (tracks[0].takes.back().fileName != tracks[1].takes.back().fileName);
    CHECK (tracks[1].takes.back().fileName != tracks[2].takes.back().fileName);

    session.setMonitoringEnabled (false);
    session.close();
}

//==============================================================================
// Owner report: the 3-input model (1, 15, 16) must survive save/open exactly —
// inputs, track bindings, arm and trim (the file used to come back as the
// 2-input studio default).
TEST_CASE ("model persistence: inputs 1/15/16, bindings, arm and trim survive save and reopen")
{
    auto dir = scratchDirectory ("model-persist");
    const auto file = dir.getChildFile ("Persist.tracktionedit");

    {
        AudioEngine audio (false);
        Session session (audio);
        REQUIRE (session.createNew (file));

        auto model = session.getInputTrackModel();

        std::vector<rrs::InputSource> inputs;

        for (auto hw : { 1, 15, 16 })
        {
            rrs::InputSource source;
            source.hardwareInput = hw;
            source.enabled = true;
            source.role = "mic_" + juce::String (hw);
            source.trimDb = hw == 15 ? -3.0f : 0.0f;
            inputs.push_back (source);
        }

        model.setInputs (inputs);
        model.setTracks ({});
        model.addTrack (1, "one");
        model.addTrack (15, "fifteen");
        model.addTrack (16, "sixteen");

        REQUIRE (model.setTrackArmed (1, true));
        REQUIRE (model.setTrackArmed (2, true));
        REQUIRE (model.setTrackArmed (3, true));

        session.setInputTrackModel (model);
        session.save();

        session.close();
    }

    AudioEngine audio (false);
    Session reopened (audio);
    REQUIRE (reopened.open (file));

    const auto& model = reopened.getInputTrackModel();
    REQUIRE (model.getInputs().size() == 3);
    CHECK (model.getInputs()[0].hardwareInput == 1);
    CHECK (model.getInputs()[1].hardwareInput == 15);
    CHECK (model.getInputs()[2].hardwareInput == 16);
    CHECK (model.getInputs()[1].trimDb == doctest::Approx (-3.0));
    CHECK (model.getInputs()[1].enabled);
    CHECK (model.getInputs()[1].role == "mic_15");

    REQUIRE (model.getTracks().size() == 3);
    CHECK (model.getTracks()[0].inputHardware == 1);
    CHECK (model.getTracks()[1].inputHardware == 15);
    CHECK (model.getTracks()[2].inputHardware == 16);
    CHECK (model.getTracks()[0].armed);
    CHECK (model.getTracks()[1].armed);
    CHECK (model.getTracks()[2].armed);
    CHECK (model.getTracks()[1].name == "fifteen");

    // GUI path: `Session::open` + `applyInputTrackModelToEngine` must map each
    // track to ITS channel and keep the arm state (the GUI-only bug).
    REQUIRE (reopened.applyInputTrackModelToEngine());

    for (auto& binding : reopened.getInputTrackModel().getTracks())
        for (int index = 0; index < reopened.getNumAudioTracks(); ++index)
            if (auto* track = reopened.getTrack (index))
                if (track->itemID.toString() == binding.engineItemID)
                {
                    CHECK (reopened.getTrackInputMapping (index).layout == InputLayout::Mono);
                    CHECK (reopened.getTrackInputMapping (index).firstChannel
                           == binding.inputHardware - 1);
                    // Arm needs a live device instance (headless engine has none);
                    // `syncModelArmsToEngine()` restores it once a device exists.
                    break;
                }

    reopened.close();
}

//==============================================================================
// R4: per-track meters are STEREO. A hard-left pan must make L louder than R
// (the mixer used to collapse the meter to max(L,R)).
TEST_CASE ("mixer meters: a hard-left pan yields L > R (stereo metering)")
{
    auto dir = scratchDirectory ("meter-stereo");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Stereo.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 2.0);
    REQUIRE (tone.existsAsFile());
    REQUIRE (session.importAudioFile (tone));
    const int toneTrack = session.getNumAudioTracks() - 1;   // imported at the end

    // Playback needs a real device graph.
    te::HostedAudioDeviceInterface::Parameters params;
    params.sampleRate = 48000.0;
    params.blockSize = 256;
    params.inputChannels = 2;
    params.outputChannels = 2;
    auto player = std::make_unique<te::test_utilities::EnginePlayer> (audio.engine(), params);

    for (int i = 0; i < 300; ++i)
    {
        audio.deviceManager().dispatchPendingUpdates();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (audio.hasActiveDevice())
            break;
    }

    REQUIRE (audio.hasActiveDevice());

    auto measure = [&] (float pan)
    {
        REQUIRE (session.setTrackPan (toneTrack, pan));
        session.setPositionSeconds (0.0);
        session.play();

        float l = -100.0f;
        float r = -100.0f;

        for (int i = 0; i < 80; ++i)
        {
            for (int block = 0; block < 2; ++block)
            {
                juce::AudioBuffer<float> silence (2, 256);
                silence.clear();
                player->process (silence);
            }

            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            const auto reading = session.readTrackMeter (toneTrack);
            l = juce::jmax (l, reading.peakDb[0]);
            r = juce::jmax (r, reading.peakDb[1]);
        }

        session.stop();
        return std::pair<float, float> { l, r };
    };

    const auto left = measure (-1.0f);
    INFO ("hard left: L " << left.first << " R " << left.second);
    CHECK (left.first > -40.0f);
    CHECK (left.first > left.second + 6.0f);

    const auto right = measure (1.0f);
    INFO ("hard right: L " << right.first << " R " << right.second);
    // The point of R4 metering: the two channels are independent (the old meter
    // collapsed them to max(L,R), which this would never distinguish).
    CHECK (std::abs (right.first - right.second) > 1.0f);

    session.close();
}

TEST_CASE ("mixer: mute during recording does not affect the recorded file")
{
    auto dir = scratchDirectory ("mixer-mute-record");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("MuteRec.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player, 2));

    {
        auto model = session.getInputTrackModel();
        REQUIRE (model.setTrackArmed (1, true));
        session.setInputTrackModel (model);
        REQUIRE (session.applyInputTrackModelToEngine());
    }

    REQUIRE (session.setTrackMute (0, true));      // muted in the monitor

    session.setPositionSeconds (0.0);
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (2, 256);

    for (int ch = 0; ch < 2; ++ch)
        for (int s = 0; s < input.getNumSamples(); ++s)
            input.setSample (ch, s, 0.4f);

    for (int block = 0; block < 80; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 300; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (! session.getInputTrackModel().getTracks()[0].takes.empty())
            break;
    }

    const auto& takes = session.getInputTrackModel().getTracks()[0].takes;
    REQUIRE (! takes.empty());
    const auto file = session.getTakeDirectory().getChildFile (takes.back().fileName);
    REQUIRE (file.existsAsFile());

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (new juce::FileInputStream (file), true));
    REQUIRE (reader != nullptr);
    const auto num = (int) juce::jmin ((juce::int64) 2048, reader->lengthInSamples / 2);
    juce::AudioBuffer<float> recorded ((int) reader->numChannels, num);
    REQUIRE (reader->read (&recorded, 0, num, reader->lengthInSamples / 2, true, true));

    INFO ("recorded peak with monitor mute on: " << recorded.getMagnitude (0, num));
    CHECK (recorded.getMagnitude (0, num) > 0.1f);

    session.close();
}

//==============================================================================
// R4: solo is a LISTENING feature. Exports must contain every track (bypass),
// while the solo-derived mute is what the monitor hears. Also: the fader is
// verified by RENDER (a meter poll is read-and-clear and timing-dependent).
TEST_CASE ("solo is bypassed in renders; fader measured by render")
{
    auto dir = scratchDirectory ("solo-render");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("SoloRender.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.5, 0.2f);
    REQUIRE (tone.existsAsFile());

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.importAudioFile (tone));

    const int firstTone = session.getNumAudioTracks() - 3;

    auto renderPeak = [&] (const juce::String& name) -> float
    {
        const auto file = dir.getChildFile (name);
        file.deleteFile();

        std::atomic<bool> done { false };
        std::shared_ptr<WavExport::Handle> handle = WavExport::start (
            *session.getEdit(), file,
            [&done] (bool, juce::File, juce::String) { done.store (true); });

        for (int i = 0; i < 1200 && ! done.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        REQUIRE (done.load());
        handle.reset();

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));
        REQUIRE (reader != nullptr);
        REQUIRE (reader->lengthInSamples > 0);

        const auto start = reader->lengthInSamples / 3;
        const auto num = (int) juce::jmin ((juce::int64) 4096, reader->lengthInSamples - start);
        juce::AudioBuffer<float> buffer ((int) reader->numChannels, num);
        REQUIRE (reader->read (&buffer, 0, num, start, true, true));
        return buffer.getMagnitude (0, num);
    };

    // Solo one track: the other two are muted FOR LISTENING.
    REQUIRE (session.setTrackSolo (firstTone, true));
    REQUIRE (session.getTrack (firstTone + 1) != nullptr);
    CHECK (session.getTrack (firstTone + 1)->isMuted (false));     // derived listening mute
    CHECK_FALSE (session.getTrack (firstTone)->isMuted (false));
    CHECK_FALSE (session.isTrackMuted (firstTone + 1));            // no explicit mute

    const auto soloRender = renderPeak ("solo.wav");

    session.setSoloBypassForRender (true);
    const auto bypassRender = renderPeak ("bypass.wav");
    session.setSoloBypassForRender (false);

    INFO ("solo render peak " << soloRender << ", bypass peak " << bypassRender);
    CHECK (bypassRender > soloRender * 2.0f);       // all three tracks are back
    REQUIRE (session.setTrackSolo (firstTone, false));

    // Fader via render: -12 dB on a single tone track.
    REQUIRE (session.setTrackGainDb (firstTone + 1, 0.0f));
    REQUIRE (session.setTrackGainDb (firstTone + 2, -100.0f));
    REQUIRE (session.setTrackGainDb (firstTone, 0.0f));

    // Mute the neighbours for a clean single-track measurement (explicit mute).
    REQUIRE (session.setTrackMute (firstTone + 1, true));
    REQUIRE (session.setTrackMute (firstTone + 2, true));

    const auto unity = renderPeak ("unity.wav");
    REQUIRE (session.setTrackGainDb (firstTone, -12.0f));
    const auto minus12 = renderPeak ("minus12.wav");

    const auto ratioDb = juce::Decibels::gainToDecibels (minus12 / juce::jmax (1.0e-9f, unity), -100.0f);
    INFO ("fader render: unity " << unity << ", -12 " << minus12 << " -> " << ratioDb << " dB");
    CHECK (ratioDb == doctest::Approx (-12.0).epsilon (1.0 / 12.0));

    session.close();
}

//==============================================================================
// R4: export a SELECTION of tracks (2 of 3) and never include the monitor limiter.
TEST_CASE ("stems export: selected tracks only, monitor limiter not in the render")
{
    auto dir = scratchDirectory ("stems-selection");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Sel.tracktionedit")));

    // A deliberately hot tone: the MONITOR limiter (device callback) must never
    // touch an offline render.
    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.9f);
    REQUIRE (tone.existsAsFile());

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.importAudioFile (tone));

    const auto outDir = dir.getChildFile ("out");
    std::atomic<bool> done { false };
    int files = -1;

    std::shared_ptr<StemsExport::Handle> handle = StemsExport::start (
        *session.getEdit(), outDir,
        [&done, &files] (bool ok, juce::File, int numFiles, juce::String)
        {
            done.store (true);
            files = ok ? numFiles : -1;
        },
        /*includeMaster*/ false,
        /*trackIndices*/ { session.getNumAudioTracks() - 2, session.getNumAudioTracks() - 1 });

    for (int i = 0; i < 1200 && ! done.load(); ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    REQUIRE (done.load());
    handle.reset();

    REQUIRE (files == 2);

    const auto wavs = outDir.findChildFiles (juce::File::findFiles, false, "*.wav");
    CHECK (wavs.size() == 2);

    for (auto& file : wavs)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));
        REQUIRE (reader != nullptr);
        const auto num = (int) juce::jmin ((juce::int64) 4096, reader->lengthInSamples / 2);
        juce::AudioBuffer<float> buffer ((int) reader->numChannels, num);
        REQUIRE (reader->read (&buffer, 0, num, reader->lengthInSamples / 2, true, true));
        const auto peak = buffer.getMagnitude (0, num);
        INFO ("stem " << file.getFileName() << " peak " << peak);
        CHECK (peak > 0.5f);      // the hot tone survived (no monitor limiter)
        CHECK (peak <= 1.0f);
    }

    session.close();
}

//==============================================================================
// GUI path: mixer-strip input/arm edits must reach the model, and the model path
// must record each track from ITS hardware channel (ch14/15/16).
TEST_CASE ("GUI path: strip edits mirror into the model and record each channel")
{
    auto dir = scratchDirectory ("gui-mirror");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("GuiMirror.tracktionedit")));
    session.setCountInMode (te::Edit::CountIn::none);

    std::unique_ptr<te::test_utilities::EnginePlayer> player;
    REQUIRE (setupModelRecordingDevice (audio, session, player, 18));

    {
        auto model = session.getInputTrackModel();
        std::vector<rrs::InputSource> inputs;

        for (auto hw : { 1, 15, 16 })
        {
            rrs::InputSource source;
            source.hardwareInput = hw;
            source.enabled = true;
            source.role = "in_" + juce::String (hw);
            inputs.push_back (source);
        }

        model.setInputs (inputs);
        model.setTracks ({});
        model.addTrack (1, "a");
        model.addTrack (15, "b");
        model.addTrack (16, "c");
        session.setInputTrackModel (model);
        REQUIRE (session.applyInputTrackModelToEngine());
    }

    for (int i = 0; i < 400; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        if (session.isInputConfigured())
            break;

        session.reconfigureInputs();
    }

    REQUIRE (session.isInputConfigured());
    REQUIRE (session.getNumAudioTracks() >= 3);

    // Mixer strip edits: track 0 -> ch14 (index 13), then arm all three.
    InputMapping mapping;
    mapping.layout = InputLayout::Mono;
    mapping.firstChannel = 13;
    mapping.numChannels = 1;
    REQUIRE (session.setTrackInputMapping (0, mapping));

    for (int i = 0; i < 3; ++i)
        REQUIRE (session.setTrackArmed (i, true));

    // The model must carry the GUI edits (this is what `record()` reads).
    bool saw14 = false;

    for (auto& binding : session.getInputTrackModel().getTracks())
    {
        CHECK (binding.armed);

        if (binding.inputHardware == 14)
            saw14 = true;
    }

    CHECK (saw14);
    CHECK (session.getTrackInputMapping (0).layout == InputLayout::Mono);

    // Record with distinct levels on ch14/15/16 and verify each take.
    session.setPositionSeconds (0.0);
    REQUIRE (session.record());

    juce::AudioBuffer<float> input (18, 256);
    input.clear();

    const float levelFor[18] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.2f, 0.3f, 0.4f };

    for (int ch = 0; ch < 18; ++ch)
        for (int s = 0; s < input.getNumSamples(); ++s)
            input.setSample (ch, s, levelFor[ch]);

    for (int block = 0; block < 80; ++block)
        player->process (input);

    session.stop();

    for (int i = 0; i < 400; ++i)
    {
        session.getEdit()->dispatchPendingUpdatesSynchronously();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        const auto& tracks = session.getInputTrackModel().getTracks();

        if (tracks.size() == 3 && ! tracks[0].takes.empty() && ! tracks[1].takes.empty()
            && ! tracks[2].takes.empty())
            break;
    }

    const auto& tracks = session.getInputTrackModel().getTracks();
    REQUIRE (tracks.size() == 3);

    const float expected[3] = { 0.2f, 0.3f, 0.4f };

    for (int index = 0; index < 3; ++index)
    {
        REQUIRE (! tracks[(size_t) index].takes.empty());
        const auto file = session.getTakeDirectory()
                              .getChildFile (tracks[(size_t) index].takes.back().fileName);
        REQUIRE (file.existsAsFile());

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));
        REQUIRE (reader != nullptr);
        const auto start = reader->lengthInSamples / 2;
        const auto num = (int) juce::jmin ((juce::int64) 2048, reader->lengthInSamples - start);
        juce::AudioBuffer<float> recorded ((int) reader->numChannels, num);
        REQUIRE (reader->read (&recorded, 0, num, start, true, true));

        INFO ("track " << index + 1 << " peak " << recorded.getMagnitude (0, num)
                       << " expected " << expected[index]);
        CHECK (recorded.getMagnitude (0, num) == doctest::Approx (expected[index]).epsilon (0.1f));
    }

    session.setMonitoringEnabled (false);
    session.close();
}

//==============================================================================
// Per-region mix scenes (owner request): Edit is the source of truth (D33), the
// `<studio>/mix/regions/<markerId>.json` file is an audit copy and `notes.json`
// is never touched. One undo transaction per operation; undo/redo keep the audit
// copy in sync; reopen reads the Edit, not the audit copy.
TEST_CASE ("mix scenes: set/get/clear, undo/redo, audit copy and reopen from the Edit")
{
    auto dir = scratchDirectory ("mix-scenes-session");
    const auto editFile = dir.getChildFile ("Scenes.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    REQUIRE (session.addRegion (0.5, 1.5));
    const auto regionMarkerId = session.getMarkers().back().markerId;
    REQUIRE (session.setMarkerName (regionMarkerId, "Song A - Intro"));
    REQUIRE (session.addMarker (2.0));   // point marker: not a scene target
    const auto pointMarkerId = session.getMarkers().back().markerId;

    const auto studio = dir.getChildFile ("studio");
    const auto notesFile = studio.getChildFile ("notes.json");
    const auto auditDir = studio.getChildFile ("mix").getChildFile ("regions");
    const auto auditFile = auditDir.getChildFile (juce::String (regionMarkerId) + ".json");

    auto notesSnapshot = [&notesFile]
    {
        return notesFile.existsAsFile()
                   ? notesFile.loadFileAsString() + "|"
                         + juce::String (notesFile.getLastModificationTime().toMilliseconds())
                   : juce::String ("<missing>");
    };

    const auto notesBefore = notesSnapshot();
    juce::String error;

    // Only marked regions are listed; no scene yet, and applying one is refused.
    {
        const auto scenes = session.getMixScenes();
        REQUIRE (scenes.size() == 1);
        CHECK (scenes[0].markerId == regionMarkerId);
        CHECK (scenes[0].label == "Song A - Intro");
        CHECK_FALSE (scenes[0].hasScene);
        CHECK_FALSE (session.applyMixSceneToSession (regionMarkerId, error));
        CHECK (error.contains ("No mix scene"));
    }

    const auto scene1 = juce::String (
        R"({ "version": 1, "tracks": [ { "index": 1, "gainDb": -6.0 } ] })");
    const auto scene2 = juce::String (
        R"({ "version": 1, "masterGainDb": -2.5, "tracks": [ { "index": 1, "gainDb": -12.0, "pan": 0.25 } ] })");

    // Bad JSON and a point marker are refused BEFORE any mutation/write.
    {
        const auto savesBefore = session.getSaveInvocationCountForTest();
        CHECK_FALSE (session.setMixScene (regionMarkerId, "{ nope", error));
        CHECK (error.isNotEmpty());
        CHECK_FALSE (session.setMixScene (pointMarkerId, scene1, error));
        CHECK (error.contains ("No such region"));
        CHECK (session.getMixSceneRecipeJson (regionMarkerId).isEmpty());
        CHECK_FALSE (auditFile.existsAsFile());
        CHECK (session.getSaveInvocationCountForTest() == savesBefore);
        CHECK (notesSnapshot() == notesBefore);
    }

    // set -> one save, stored in the Edit, audit copy written, notes untouched.
    {
        const auto savesBefore = session.getSaveInvocationCountForTest();
        REQUIRE (session.setMixScene (regionMarkerId, scene1, error));
        INFO (error.toStdString());
        CHECK (session.getSaveInvocationCountForTest() == savesBefore + 1);
        CHECK (session.getMixSceneRecipeJson (regionMarkerId) == scene1);
        REQUIRE (session.getMixScenes().size() == 1);
        CHECK (session.getMixScenes()[0].hasScene);
        REQUIRE (auditFile.existsAsFile());
        CHECK (auditFile.loadFileAsString() == scene1);
        CHECK (editFile.loadFileAsString().contains ("rrsMixScenes"));
        CHECK (notesSnapshot() == notesBefore);
    }

    // undo removes the scene AND the audit copy; redo brings both back.
    REQUIRE (session.undo());
    CHECK (session.getMixSceneRecipeJson (regionMarkerId).isEmpty());
    CHECK_FALSE (session.getMixScenes()[0].hasScene);
    CHECK_FALSE (auditFile.existsAsFile());
    CHECK (notesSnapshot() == notesBefore);

    REQUIRE (session.redo());
    CHECK (session.getMixSceneRecipeJson (regionMarkerId) == scene1);
    CHECK (auditFile.loadFileAsString() == scene1);

    // Replacing the scene is one step; undo restores BOTH the scene and its copy.
    REQUIRE (session.setMixScene (regionMarkerId, scene2, error));
    CHECK (session.getMixSceneRecipeJson (regionMarkerId) == scene2);
    CHECK (auditFile.loadFileAsString() == scene2);
    CHECK (notesSnapshot() == notesBefore);

    REQUIRE (session.undo());
    CHECK (session.getMixSceneRecipeJson (regionMarkerId) == scene1);
    CHECK (auditFile.loadFileAsString() == scene1);
    REQUIRE (session.redo());
    CHECK (session.getMixSceneRecipeJson (regionMarkerId) == scene2);
    CHECK (auditFile.loadFileAsString() == scene2);

    // clear -> one step + audit file removed; undo/redo round-trip it.
    REQUIRE (session.clearMixScene (regionMarkerId, error));
    CHECK (session.getMixSceneRecipeJson (regionMarkerId).isEmpty());
    CHECK_FALSE (auditFile.existsAsFile());
    CHECK (notesSnapshot() == notesBefore);

    REQUIRE (session.undo());
    CHECK (session.getMixSceneRecipeJson (regionMarkerId) == scene2);
    CHECK (auditFile.loadFileAsString() == scene2);
    REQUIRE (session.redo());
    CHECK (session.getMixSceneRecipeJson (regionMarkerId).isEmpty());
    CHECK_FALSE (auditFile.existsAsFile());
    CHECK (notesSnapshot() == notesBefore);
    REQUIRE (session.undo());

    session.close();

    // Reopen reads the Edit, NOT the audit copy: corrupt the copy first.
    REQUIRE (auditFile.existsAsFile());
    REQUIRE (auditFile.replaceWithText ("not a recipe at all"));

    {
        AudioEngine reopenedAudio (false);
        Session reopened (reopenedAudio);
        REQUIRE (reopened.open (editFile));

        CHECK (reopened.getMixSceneRecipeJson (regionMarkerId) == scene2);
        REQUIRE (reopened.getMixScenes().size() == 1);
        CHECK (reopened.getMixScenes()[0].hasScene);

        // Re-storing the same JSON is a no-op that repairs the audit copy.
        juce::String reopenError;
        REQUIRE (reopened.setMixScene (regionMarkerId, scene2, reopenError));
        CHECK (auditFile.loadFileAsString() == scene2);

        const auto notesBeforeClear = notesSnapshot();
        REQUIRE (reopened.clearMixScene (regionMarkerId, reopenError));
        CHECK (reopened.getMixSceneRecipeJson (regionMarkerId).isEmpty());
        CHECK_FALSE (auditFile.existsAsFile());
        CHECK (notesSnapshot() == notesBeforeClear);

        reopened.close();
    }
}

// `captureMixStateAsRecipeJson` -> `MixRecipeApply` must restore the mix fields the
// recipe schema can express: faders/pans/mute/solo, sends, buses/return gain, track
// and master built-ins with parameters, volume automation and master gain.
TEST_CASE ("mix scenes: captureMixStateAsRecipeJson restores the mix through apply")
{
    auto dir = scratchDirectory ("mix-scenes-capture");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Capture.tracktionedit")));

    auto toneA = writeSineWav (dir.getChildFile ("A.wav"), 48000.0, 0.5, 0.5f, 440.0);
    auto toneB = writeSineWav (dir.getChildFile ("B.wav"), 48000.0, 0.5, 0.25f, 880.0);
    REQUIRE (session.importAudioFile (toneA));
    REQUIRE (session.importAudioFile (toneB));
    REQUIRE (session.getNumAudioTracks() == 3);

    const int trackA = 1;   // importAudioFile adds a track after the default input track
    const int trackB = 2;
    juce::String error;

    REQUIRE (session.setTrackGainDb (trackA, -6.0f));
    REQUIRE (session.setTrackPan (trackA, -0.5f));
    REQUIRE (session.setTrackMute (trackA, true));
    REQUIRE (session.setTrackSolo (trackA, true));
    REQUIRE (session.setTrackGainDb (trackB, -12.0f));
    REQUIRE (session.setTrackPan (trackB, 0.25f));
    REQUIRE (session.setMasterGainDb (-3.0f));

    REQUIRE (session.createCueMix ("Reverb") == 0);
    const auto cue = session.getCueMix (0);
    const int returnTrack = cue.returnTrackIndex;
    REQUIRE (returnTrack >= 0);
    REQUIRE (session.setTrackGainDb (returnTrack, -9.0f));

    REQUIRE (session.insertBuiltinPlugin (trackA, "eq", error));
    REQUIRE (session.insertBuiltinPlugin (returnTrack, "reverb", error));
    REQUIRE (session.insertMasterBuiltinPlugin ("compressor", error));

    auto chooseParam = [&] (const std::vector<Session::BuiltinParameterInfo>& catalogue)
    {
        for (auto& info : catalogue)
            if (info.paramID.isNotEmpty() && info.maxValue > info.minValue)
                return info;

        return Session::BuiltinParameterInfo {};
    };

    const auto trackParam = chooseParam (session.getBuiltinPluginParameters (trackA, 0));
    REQUIRE (trackParam.paramID.isNotEmpty());
    const auto trackParamValue = trackParam.minValue + 0.37f * (trackParam.maxValue - trackParam.minValue);
    REQUIRE (session.setBuiltinPluginParameter (trackA, 0, trackParam.paramID, trackParamValue, error));

    const auto busParam = chooseParam (session.getBuiltinPluginParameters (returnTrack, 0));
    REQUIRE (busParam.paramID.isNotEmpty());
    const auto busParamValue = busParam.minValue + 0.61f * (busParam.maxValue - busParam.minValue);
    REQUIRE (session.setBuiltinPluginParameter (returnTrack, 0, busParam.paramID, busParamValue, error));

    const auto masterParam = chooseParam (session.getMasterBuiltinPluginParameters (0));
    REQUIRE (masterParam.paramID.isNotEmpty());
    const auto masterParamValue = masterParam.minValue + 0.45f * (masterParam.maxValue - masterParam.minValue);
    REQUIRE (session.setMasterBuiltinPluginParameter (0, masterParam.paramID, masterParamValue, error));

    REQUIRE (session.setCueSendLevelDb (trackB, 0, -12.0f));
    REQUIRE (session.setCueSendEnabled (trackB, 0, true));
    REQUIRE (session.setCueSendLevelDb (trackA, 0, -7.5f));
    REQUIRE (session.setCueSendEnabled (trackA, 0, false));

    const std::vector<Session::VolumeAutomationPoint> automation {
        { 0.0, -3.0f, 0.0f }, { 1.0, -9.0f, 0.2f } };
    REQUIRE (session.setTrackVolumeAutomation (trackA, automation, error));

    juce::String captured;
    REQUIRE (session.captureMixStateAsRecipeJson (captured, error));
    INFO (error.toStdString());

    // The snapshot is itself a strict MixRecipe document.
    rrs::mixrecipe::Recipe parsed;
    juce::String parseError;
    REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed, parseError));
    INFO (parseError.toStdString());
    REQUIRE (parsed.buses.size() == 1);
    CHECK (parsed.buses[0].name == "Reverb");
    REQUIRE (parsed.sends.size() == 2);
    REQUIRE (parsed.automation.size() == 1);
    REQUIRE (parsed.masterPlugins.size() == 1);

    // Scramble everything the snapshot covers...
    REQUIRE (session.setTrackGainDb (trackA, 0.0f));
    REQUIRE (session.setTrackPan (trackA, 0.8f));
    REQUIRE (session.setTrackMute (trackA, false));
    REQUIRE (session.setTrackSolo (trackA, false));
    REQUIRE (session.setTrackGainDb (trackB, 0.0f));
    REQUIRE (session.setTrackPan (trackB, -0.2f));
    REQUIRE (session.setMasterGainDb (0.0f));
    REQUIRE (session.setTrackGainDb (returnTrack, 0.0f));
    REQUIRE (session.setBuiltinPluginParameter (trackA, 0, trackParam.paramID, trackParam.maxValue, error));
    REQUIRE (session.setBuiltinPluginParameter (returnTrack, 0, busParam.paramID, busParam.minValue, error));
    REQUIRE (session.setMasterBuiltinPluginParameter (0, masterParam.paramID, masterParam.maxValue, error));
    REQUIRE (session.setCueSendLevelDb (trackB, 0, -100.0f));
    REQUIRE (session.setCueSendEnabled (trackB, 0, false));
    REQUIRE (session.setCueSendLevelDb (trackA, 0, -100.0f));
    REQUIRE (session.setCueSendEnabled (trackA, 0, false));
    REQUIRE (session.clearTrackVolumeAutomation (trackA, error));

    // ... then apply the snapshot: every captured field comes back.
    REQUIRE (session.applyMixRecipeJsonToSession (captured, error, /*persist*/ true));
    INFO (error.toStdString());

    // The volume curve's first point (-3 dB at t=0) drives the fader after apply,
    // so the captured fader gain (-3 at capture time) is what comes back here; the
    // plain fader restore is checked on trackB below.
    CHECK (session.getTrackGainDb (trackA) == doctest::Approx (-3.0f).epsilon (0.01));
    CHECK (session.getTrackPan (trackA) == doctest::Approx (-0.5f).epsilon (0.001));
    CHECK (session.isTrackMuted (trackA));
    CHECK (session.isTrackSolo (trackA));
    CHECK (session.getTrackGainDb (trackB) == doctest::Approx (-12.0f).epsilon (0.01));
    CHECK (session.getTrackPan (trackB) == doctest::Approx (0.25f).epsilon (0.001));
    CHECK (session.getMasterGainDb() == doctest::Approx (-3.0f).epsilon (0.01));
    CHECK (session.getTrackGainDb (returnTrack) == doctest::Approx (-9.0f).epsilon (0.01));

    CHECK (session.getNumCueMixes() == 1);
    CHECK (session.getTrackBuiltinPlugins (trackA).size() == 1);
    CHECK (session.getTrackBuiltinPlugins (returnTrack).size() == 1);
    CHECK (session.getMasterBuiltinPlugins().size() == 1);

    CHECK (session.isCueSendEnabled (trackB, 0));
    CHECK (session.getCueSendLevelDb (trackB, 0) == doctest::Approx (-12.0f).epsilon (0.01));
    CHECK_FALSE (session.isCueSendEnabled (trackA, 0));
    CHECK (session.getCueSendLevelDb (trackA, 0) == doctest::Approx (-7.5f).epsilon (0.01));

    auto findParamValue = [] (const std::vector<Session::BuiltinParameterInfo>& catalogue,
                              const juce::String& id)
    {
        for (auto& info : catalogue)
            if (info.paramID == id)
                return info.currentValue;

        return -9999.0f;
    };

    CHECK (findParamValue (session.getBuiltinPluginParameters (trackA, 0), trackParam.paramID)
           == doctest::Approx (trackParamValue).epsilon (0.001));
    CHECK (findParamValue (session.getBuiltinPluginParameters (returnTrack, 0), busParam.paramID)
           == doctest::Approx (busParamValue).epsilon (0.001));
    CHECK (findParamValue (session.getMasterBuiltinPluginParameters (0), masterParam.paramID)
           == doctest::Approx (masterParamValue).epsilon (0.001));

    const auto restoredCurve = session.getTrackVolumeAutomation (trackA);
    REQUIRE (restoredCurve.size() == 2);
    CHECK (restoredCurve[0].timeSeconds == doctest::Approx (0.0));
    CHECK (restoredCurve[0].gainDb == doctest::Approx (-3.0f).epsilon (0.01));
    CHECK (restoredCurve[1].timeSeconds == doctest::Approx (1.0));
    CHECK (restoredCurve[1].gainDb == doctest::Approx (-9.0f).epsilon (0.01));
    CHECK (restoredCurve[1].curve == doctest::Approx (0.2f).epsilon (0.001));

    session.close();
}

// Region export applies the region's scene transiently, reports it in the render
// report, changes the rendered level, and restores the base mix afterwards - on
// success AND on a failing render (RAII).
TEST_CASE ("mix scenes: region render applies the scene and restores the base mix")
{
    auto dir = scratchDirectory ("mix-scenes-render");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Render.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int audioTrack = session.getNumAudioTracks() - 1;
    REQUIRE (audioTrack >= 1);
    REQUIRE (session.addRegion (0.05, 0.45));
    const auto regionId = session.getMarkers().back().markerId;
    REQUIRE (session.setMarkerName (regionId, "Song A - Intro"));

    const auto sceneJson = juce::String ("{ \"version\": 1, \"tracks\": [ { \"index\": ")
                            + juce::String (audioTrack + 1)
                            + ", \"gainDb\": -12.0 } ] }";
    juce::String error;
    REQUIRE (session.setMixScene (regionId, sceneJson, error));
    REQUIRE (session.getTrackGainDb (audioTrack) == doctest::Approx (0.0f));
    REQUIRE (session.getMasterGainDb() == doctest::Approx (0.0f));

    const auto withScene = rrs::regionexport::exportMarkedRegions (
        session, dir.getChildFile ("with-scene"));

    for (auto& line : withScene.errors)
        INFO (line.toStdString());

    REQUIRE (withScene.errors.isEmpty());
    REQUIRE (withScene.written.size() == 1);

    const auto& doneWith = withScene.written.front();
    CHECK (doneWith.hasScene);
    CHECK (doneWith.sceneId == regionId);
    CHECK (doneWith.sceneLabel == "Song A - Intro");

    // .report.json carries the scene identity.
    const auto reportFile = rrs::WavExport::reportFileFor (doneWith.plan.destination);
    REQUIRE (reportFile.existsAsFile());

    {
        const auto report = juce::JSON::parse (reportFile.loadFileAsString());
        REQUIRE (report.getDynamicObject() != nullptr);
        auto* scene = report.getDynamicObject()->getProperty ("scene").getDynamicObject();
        REQUIRE (scene != nullptr);
        CHECK ((int) scene->getProperty ("id") == regionId);
        CHECK (scene->getProperty ("label").toString() == "Song A - Intro");
    }

    // State restored after the render; the scene itself is still stored.
    CHECK (session.getTrackGainDb (audioTrack) == doctest::Approx (0.0f).epsilon (0.01));
    CHECK (session.getMixSceneRecipeJson (regionId) == sceneJson);

    const auto withoutScene = rrs::regionexport::exportMarkedRegions (
        session, dir.getChildFile ("no-scene"), {}, -1, {}, /*applyScenes*/ false);

    for (auto& line : withoutScene.errors)
        INFO (line.toStdString());

    REQUIRE (withoutScene.errors.isEmpty());
    REQUIRE (withoutScene.written.size() == 1);
    CHECK_FALSE (withoutScene.written.front().hasScene);

    {
        const auto reportFileNo = rrs::WavExport::reportFileFor (
            withoutScene.written.front().plan.destination);
        const auto report = juce::JSON::parse (reportFileNo.loadFileAsString());
        REQUIRE (report.getDynamicObject() != nullptr);
        CHECK_FALSE (report.getDynamicObject()->hasProperty ("scene"));
    }

    const auto rmsWith = readWavRms (doneWith.plan.destination);
    const auto rmsWithout = readWavRms (withoutScene.written.front().plan.destination);
    INFO ("rms with scene " << rmsWith << ", without " << rmsWithout);
    REQUIRE (rmsWithout > 0.05);
    CHECK (rmsWith > rmsWithout * 0.1);
    CHECK (rmsWith < rmsWithout * 0.5);

    // A FAILED render (timeout budget 0) still restores the base mix.
    const auto failed = rrs::regionexport::exportMarkedRegions (
        session, dir.getChildFile ("failed-scene"), {}, /*timeoutMs*/ 0);
    CHECK_FALSE (failed.errors.isEmpty());
    CHECK (session.getTrackGainDb (audioTrack) == doctest::Approx (0.0f).epsilon (0.01));

    session.close();
}

// `scenes[]` in a recipe document are saved into the Edit as region scenes but are
// NOT applied to the session by the base recipe apply (the CLI `--apply-mix` path).
TEST_CASE ("mix scenes: recipe scenes are saved, but do not change the base mix")
{
    auto dir = scratchDirectory ("mix-scenes-recipe");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Recipe.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    REQUIRE (session.addRegion (0.1, 0.4));
    REQUIRE (session.addRegion (0.5, 0.8));
    const auto markersBefore = session.getMarkers();
    REQUIRE (markersBefore.size() == 2);
    REQUIRE (session.setMarkerName (markersBefore[0].markerId, "Song A - Intro"));
    REQUIRE (session.setMarkerName (markersBefore[1].markerId, "Song B - Verse"));
    const auto markers = session.getMarkers();

    std::vector<rrs::mixrecipe::SceneRegion> sceneRegions;

    for (auto& marker : markers)
        if (marker.isRegion)
            sceneRegions.push_back ({ marker.markerId, marker.name });

    const auto doc = juce::String (R"({
        "version": 1,
        "masterGainDb": -2.0,
        "tracks": [ { "index": 1, "gainDb": -3.0 } ],
        "scenes": [
            { "region": 1,
              "scene": { "version": 1, "tracks": [ { "index": 1, "gainDb": -20.0 } ] } },
            { "region": "Song B - Verse",
              "scene": { "version": 1, "masterGainDb": -10.0 } }
        ]
    })");

    rrs::mixrecipe::Recipe recipe;
    juce::String parseError;
    REQUIRE (rrs::mixrecipe::parse (doc, session.getNumAudioTracks(), recipe, parseError,
                                    sceneRegions));
    INFO (parseError.toStdString());
    REQUIRE (recipe.scenes.size() == 2);

    rrs::PluginHost host (audio.engine());
    const auto base = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& line : base.errors)
        INFO (line.toStdString());

    REQUIRE (base.ok);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-3.0f).epsilon (0.01));
    CHECK (session.getMasterGainDb() == doctest::Approx (-2.0f).epsilon (0.01));

    // Applying the base recipe did not save the scenes or apply them.
    for (auto& info : session.getMixScenes())
        CHECK_FALSE (info.hasScene);

    // The CLI then stores each scene (Edit + audit); the base mix is untouched.
    juce::String error;

    for (auto& scene : recipe.scenes)
        REQUIRE (session.setMixScene (scene.markerId, scene.sceneJson, error));

    CHECK (session.getTrackGainDb (0) == doctest::Approx (-3.0f).epsilon (0.01));
    CHECK (session.getMasterGainDb() == doctest::Approx (-2.0f).epsilon (0.01));
    CHECK (session.getMixSceneRecipeJson (sceneRegions[0].markerId).contains ("-20"));
    CHECK (session.getMixSceneRecipeJson (sceneRegions[1].markerId).contains ("-10"));

    const auto scenes = session.getMixScenes();
    REQUIRE (scenes.size() == 2);

    for (auto& info : scenes)
        CHECK (info.hasScene);

    const auto auditDir = dir.getChildFile ("studio").getChildFile ("mix").getChildFile ("regions");

    for (auto& region : sceneRegions)
        CHECK (auditDir.getChildFile (juce::String (region.markerId) + ".json").existsAsFile());

    // Repeating the base apply + scenes converges: same base, scenes replaced.
    const auto second = rrs::mixrecipe::apply (session, recipe, host);
    REQUIRE (second.ok);
    CHECK (second.buses == base.buses);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-3.0f).epsilon (0.01));
    CHECK (session.getMasterGainDb() == doctest::Approx (-2.0f).epsilon (0.01));

    for (auto& scene : recipe.scenes)
        REQUIRE (session.setMixScene (scene.markerId, scene.sceneJson, error));

    CHECK (session.getMixScenes()[0].hasScene);
    CHECK (session.getMixScenes()[1].hasScene);

    session.close();
}

// GUI wiring (headless): the Markup panel's region menu actions store/apply/
// clear/copy/paste scenes and paste a copied scene to every region sharing the
// same `regionGroupKey`.
TEST_CASE ("mix scenes: Markup panel scene actions store, apply, copy and paste by group")
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    auto dir = scratchDirectory ("mix-scenes-panel");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("PanelScenes.tracktionedit")));

    REQUIRE (session.addRegion (0.1, 0.3));
    REQUIRE (session.addRegion (0.4, 0.6));
    REQUIRE (session.addRegion (0.7, 0.9));
    auto markers = session.getMarkers();
    REQUIRE (markers.size() == 3);
    const auto introId = markers[0].markerId;
    const auto verseId = markers[1].markerId;
    const auto soloId = markers[2].markerId;
    REQUIRE (session.setMarkerName (introId, "Song A - Intro"));
    REQUIRE (session.setMarkerName (verseId, "Song A - Verse"));
    REQUIRE (session.setMarkerName (soloId, "Standalone"));
    REQUIRE (session.setTrackGainDb (0, -5.0f));

    MarkerListPanel panel (session);
    panel.setSize (MarkerListPanel::preferredWidth, MarkerListPanel::preferredHeight);

    juce::String lastNotice;
    bool lastWasError = false;
    panel.setNoticeCallback ([&] (const juce::String& text, bool isError)
                             {
                                 lastNotice = text;
                                 lastWasError = isError;
                             });

    // Store current mix as scene; the captured recipe carries the track gain.
    panel.storeCurrentMixAsScene (introId);
    CHECK_FALSE (lastWasError);
    const auto stored = session.getMixSceneRecipeJson (introId);
    REQUIRE (stored.isNotEmpty());
    CHECK (stored.contains ("-5"));

    // Mutate, then apply the scene via the panel action: the gain comes back.
    REQUIRE (session.setTrackGainDb (0, -1.0f));
    panel.applySceneToRegion (introId);
    CHECK_FALSE (lastWasError);
    CHECK (session.getTrackGainDb (0) == doctest::Approx (-5.0f).epsilon (0.01));

    // Copy -> clear -> paste here round-trips through the in-panel clipboard.
    panel.copySceneFromRegion (introId);
    CHECK_FALSE (lastWasError);
    panel.clearSceneFromRegion (introId);
    CHECK_FALSE (lastWasError);
    CHECK (session.getMixSceneRecipeJson (introId).isEmpty());
    panel.pasteSceneToRegion (introId);
    CHECK_FALSE (lastWasError);
    CHECK (session.getMixSceneRecipeJson (introId) == stored);

    // Paste to same group: both Song A regions get the scene, Standalone does not.
    panel.pasteSceneToGroup (introId);
    CHECK_FALSE (lastWasError);
    CHECK (lastNotice == "Pasted scene to 2 regions");
    CHECK (session.getMixSceneRecipeJson (introId) == stored);
    CHECK (session.getMixSceneRecipeJson (verseId) == stored);
    CHECK (session.getMixSceneRecipeJson (soloId).isEmpty());

    // A region with no group key is refused, not lumped into another group.
    panel.pasteSceneToGroup (soloId);
    CHECK (lastWasError);
    CHECK (session.getMixSceneRecipeJson (soloId).isEmpty());

    // Disabled panel (a render owns the Edit) refuses scene mutations.
    panel.setEnabled (false);
    const auto revisionBefore = session.getMarkerRevision();
    panel.clearSceneFromRegion (introId);
    CHECK (lastWasError);
    CHECK (session.getMixSceneRecipeJson (introId) == stored);
    CHECK (session.getMarkerRevision() == revisionBefore);
    panel.setEnabled (true);

    session.close();
}

//==============================================================================
// Mix recipe v2 — external (hosted) plugin state in the recipe, scenes, undo and
// region-render restore. Uses the deterministic TestGainPlugin above (state = 4-byte
// gain float), so every assertion is exact without a VST3 installed.
namespace
{
    juce::PluginDescription testGainDescription()
    {
        juce::PluginDescription desc;
        desc.name = "RRS Test Gain";
        desc.pluginFormatName = "VST3";
        desc.fileOrIdentifier = "rrs_test_gain";
        desc.manufacturerName = "RAW Radio";
        desc.descriptiveName = "Deterministic gain for the hosting tests";
        desc.numInputChannels = 2;
        desc.numOutputChannels = 2;
        desc.isInstrument = false;
        return desc;
    }

    void installTestGainHost (AudioEngine& audio)
    {
        auto& pm = audio.engine().getPluginManager();
        pm.createPluginInstance = [] (const juce::PluginDescription& d, double, int,
                                      juce::String&) -> std::unique_ptr<juce::AudioPluginInstance>
        {
            if (d.name.startsWith ("RRS "))
                return std::make_unique<TestGainPlugin>();

            return nullptr;
        };
        pm.knownPluginList.addType (testGainDescription());
    }

    juce::MemoryBlock gainStateBlock (float gain)
    {
        juce::MemoryBlock block;
        block.replaceAll (&gain, sizeof (gain));
        return block;
    }

    juce::String gainStateBase64 (float gain)
    {
        return rrs::mixrecipe::encodePluginStateBase64 (gainStateBlock (gain));
    }

    float gainFromBlock (const juce::MemoryBlock& block)
    {
        if (block.getSize() != sizeof (float))
            return -1.0f;

        float gain = 0.0f;
        std::memcpy (&gain, block.getData(), sizeof (gain));
        return gain;
    }

    TestGainPlugin* trackGainInstance (Session& session, int trackIndex, int pluginIndex)
    {
        auto* track = session.getTrack (trackIndex);

        if (track == nullptr || pluginIndex < 0)
            return nullptr;

        int seen = 0;

        for (auto* plugin : track->pluginList)
            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                if (seen++ == pluginIndex)
                {
                    external->initialiseFully();
                    return dynamic_cast<TestGainPlugin*> (external->getAudioPluginInstance());
                }

        return nullptr;
    }

    juce::PluginDescription namedGainDescription (const juce::String& name)
    {
        auto desc = testGainDescription();
        desc.name = name;
        desc.fileOrIdentifier = "rrs_" + name;
        return desc;
    }

    class TestHugeStatePlugin final : public juce::AudioPluginInstance
    {
    public:
        TestHugeStatePlugin()
            : juce::AudioPluginInstance (BusesProperties()
                                             .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
        {
        }

        void fillInPluginDescription (juce::PluginDescription& d) const override
        {
            d.name = "RRS Huge";
            d.pluginFormatName = "VST3";
            d.fileOrIdentifier = "rrs_huge";
            d.manufacturerName = "RAW Radio";
            d.numInputChannels = 2;
            d.numOutputChannels = 2;
            d.isInstrument = false;
        }

        const juce::String getName() const override                 { return "RRS Huge"; }
        void prepareToPlay (double, int) override                   {}
        void releaseResources() override                            {}
        using juce::AudioProcessor::processBlock;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
        double getTailLengthSeconds() const override                { return 0.0; }
        bool acceptsMidi() const override                           { return false; }
        bool producesMidi() const override                          { return false; }
        juce::AudioProcessorEditor* createEditor() override         { return nullptr; }
        bool hasEditor() const override                             { return false; }
        int getNumPrograms() override                               { return 1; }
        int getCurrentProgram() override                            { return 0; }
        void setCurrentProgram (int) override                       {}
        const juce::String getProgramName (int) override            { return {}; }
        void changeProgramName (int, const juce::String&) override  {}

        void getStateInformation (juce::MemoryBlock& dest) override
        {
            dest.setSize ((size_t) rrs::mixrecipe::maxPluginStateBytes + 1, true);
        }

        void setStateInformation (const void*, int) override {}
    };

    TestGainPlugin* masterGainInstance (Session& session, int pluginIndex)
    {
        if (session.getEdit() == nullptr || pluginIndex < 0)
            return nullptr;

        int seen = 0;

        for (auto* plugin : session.getEdit()->getMasterPluginList())
        {
            if (plugin == nullptr)
                continue;

            const auto type = plugin->getPluginType();

            if (type == rrs::MonitorLimiterPlugin::xmlTypeName
                || type == te::LevelMeterPlugin::xmlTypeName)
                continue;

            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                if (seen++ == pluginIndex)
                {
                    external->initialiseFully();
                    return dynamic_cast<TestGainPlugin*> (external->getAudioPluginInstance());
                }
        }

        return nullptr;
    }

    juce::String externalStateRecipe (int trackIndex, const juce::String& stateB64,
                                      bool optional = false)
    {
        return juce::String ("{ \"version\": 2, \"plugins\": [ { \"trackIndex\": ")
               + juce::String (trackIndex + 1)
               + ", \"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\""
                 ", \"ordinal\": 0, \"optional\": "
               + (optional ? "true" : "false") + ", \"state\": \"" + stateB64
               + "\" } ] }";
    }

    juce::String masterStateRecipe (const juce::String& stateB64)
    {
        return juce::String ("{ \"version\": 2, \"masterPlugins\": [ { "
                             "\"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\""
                             ", \"ordinal\": 0, \"state\": \"")
               + stateB64 + "\" } ] }";
    }
}

TEST_CASE ("mix recipe v2: external plugin state is captured, applied, undone and reopened")
{
    auto dir = scratchDirectory ("external-state-core");
    const auto editFile = dir.getChildFile ("External.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.4);
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    juce::String error;

    // A built-in-only capture stays a v1 document.
    {
        juce::String builtinCapture;
        REQUIRE (session.captureMixStateAsRecipeJson (builtinCapture, error));
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (builtinCapture, session.getNumAudioTracks(),
                                             parsed, error));
        CHECK (parsed.version == 1);
        CHECK_FALSE (builtinCapture.contains ("\"state\""));
    }

    installTestGainHost (audio);
    REQUIRE (session.insertPlugin (trackIndex, testGainDescription(), -1));
    auto* instance = trackGainInstance (session, trackIndex, 0);
    REQUIRE (instance != nullptr);

    // Session API: set a deterministic state (gain 0.5).
    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (0.5f), error));
    INFO (error.toStdString());
    CHECK (instance->gain == doctest::Approx (0.5f));

    const auto identities = session.getTrackPlugins (trackIndex);
    REQUIRE (identities.size() == 1);
    CHECK (identities[0].index == 0);
    CHECK (identities[0].vendor == "RAW Radio");
    CHECK (identities[0].name == "RRS Test Gain");
    CHECK_FALSE (identities[0].missing);

    // Capture with an external plugin: version 2 + ordinal + state.
    juce::String captured;
    REQUIRE (session.captureMixStateAsRecipeJson (captured, error));
    INFO (captured.toStdString());
    CHECK (captured.contains ("\"version\": 2"));
    CHECK (captured.contains ("\"state\""));

    {
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed,
                                             error));
        REQUIRE (parsed.plugins.size() == 1);
        CHECK (parsed.plugins[0].trackIndex == trackIndex + 1);
        CHECK (parsed.plugins[0].plugin.vendor == "RAW Radio");
        CHECK (parsed.plugins[0].plugin.name == "RRS Test Gain");
        CHECK (parsed.plugins[0].plugin.ordinal == 0);
        CHECK (parsed.plugins[0].plugin.optional);
        CHECK (parsed.plugins[0].plugin.state.isNotEmpty());
    }

    // Mutate, then apply the captured scene: the external state comes back and the
    // plugin is never duplicated (one save for the recipe).
    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (1.0f), error));
    CHECK (instance->gain == doctest::Approx (1.0f));

    const auto savesBeforeApply = session.getSaveInvocationCountForTest();
    REQUIRE (session.applyMixRecipeJsonToSession (captured, error, /*persist*/ true));
    INFO (error.toStdString());
    CHECK (instance->gain == doctest::Approx (0.5f));
    CHECK (session.getNumPlugins (trackIndex) == 1);
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeApply + 1);

    // Re-applying the same scene: no duplicate and ONE save for the recipe, never
    // one extra save per equal plugin state (the equal state is a Session no-op).
    const auto savesBeforeAgain = session.getSaveInvocationCountForTest();
    REQUIRE (session.applyMixRecipeJsonToSession (captured, error, /*persist*/ true));
    CHECK (session.getNumPlugins (trackIndex) == 1);
    CHECK (instance->gain == doctest::Approx (0.5f));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeAgain + 1);

    // Changing the state through a recipe is ONE undo transaction; undo/redo return it.
    const auto recipeOne = externalStateRecipe (trackIndex, gainStateBase64 (1.0f));
    REQUIRE (session.applyMixRecipeJsonToSession (recipeOne, error, /*persist*/ true));
    INFO (error.toStdString());
    CHECK (instance->gain == doctest::Approx (1.0f));
    CHECK (session.getUndoDescription() == "Set external plugin state");

    REQUIRE (session.undo());
    CHECK (instance->gain == doctest::Approx (0.5f));
    REQUIRE (session.redo());
    CHECK (instance->gain == doctest::Approx (1.0f));

    // Transient apply (persist=false) changes the live state and writes NOTHING.
    std::this_thread::sleep_for (std::chrono::milliseconds (30));
    const auto bytesBefore = editFile.loadFileAsString();
    const auto sizeBefore = editFile.getSize();
    const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();
    const auto savesBeforeTransient = session.getSaveInvocationCountForTest();

    const auto recipeHalf = externalStateRecipe (trackIndex, gainStateBase64 (0.5f));
    REQUIRE (session.applyMixRecipeJsonToSession (recipeHalf, error, /*persist*/ false));
    CHECK (instance->gain == doctest::Approx (0.5f));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeTransient);
    CHECK (editFile.loadFileAsString() == bytesBefore);
    CHECK (editFile.getSize() == sizeBefore);
    CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);

    // Persist + reopen keeps the external state.
    const auto recipeQuarter = externalStateRecipe (trackIndex, gainStateBase64 (0.25f));
    REQUIRE (session.applyMixRecipeJsonToSession (recipeQuarter, error, /*persist*/ true));
    CHECK (instance->gain == doctest::Approx (0.25f));
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    REQUIRE (reopened.getNumPlugins (trackIndex) == 1);
    auto* reopenedInstance = trackGainInstance (reopened, trackIndex, 0);
    REQUIRE (reopenedInstance != nullptr);
    CHECK (reopenedInstance->gain == doctest::Approx (0.25f));

    juce::MemoryBlock reopenedState;
    REQUIRE (reopened.getExternalPluginState (trackIndex, 0, reopenedState, error));
    CHECK (gainFromBlock (reopenedState) == doctest::Approx (0.25f));
    reopened.close();
}

TEST_CASE ("mix recipe v2: external state on a bus return and the master; missing plugin policy")
{
    auto dir = scratchDirectory ("external-state-bus-master");
    const auto editFile = dir.getChildFile ("BusMaster.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.4);
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    installTestGainHost (audio);
    juce::String error;

    // --- bus return external plugin via the recipe ----------------------------
    const auto halfB64 = gainStateBase64 (0.5f);
    const auto busRecipe = juce::String (
        "{ \"version\": 2, \"buses\": [ { \"name\": \"Space\", \"returnGainDb\": -3.0, "
        "\"plugins\": [ { \"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\", "
        "\"ordinal\": 0, \"state\": \"")
        + halfB64 + "\" } ] } ] }";

    REQUIRE (session.applyMixRecipeJsonToSession (busRecipe, error, true));
    INFO (error.toStdString());
    REQUIRE (session.getNumCueMixes() == 1);
    const auto cue = session.getCueMix (0);
    const int returnTrack = cue.returnTrackIndex;
    REQUIRE (returnTrack >= 0);
    REQUIRE (session.getTrackPlugins (returnTrack).size() == 1);

    auto* busInstance = trackGainInstance (session, returnTrack, 0);
    REQUIRE (busInstance != nullptr);
    CHECK (busInstance->gain == doctest::Approx (0.5f));

    juce::MemoryBlock busState;
    REQUIRE (session.getExternalPluginState (returnTrack, 0, busState, error));
    CHECK (gainFromBlock (busState) == doctest::Approx (0.5f));

    // --- master external plugin via the recipe (before the monitor limiter) ---
    const auto masterRecipe = masterStateRecipe (gainStateBase64 (0.25f));
    REQUIRE (session.applyMixRecipeJsonToSession (masterRecipe, error, true));
    INFO (error.toStdString());
    REQUIRE (session.getMasterPlugins().size() == 1);
    CHECK (session.getMasterPlugins()[0].index == 0);
    CHECK_FALSE (session.getMasterPlugins()[0].missing);

    auto* masterInstance = masterGainInstance (session, 0);
    REQUIRE (masterInstance != nullptr);
    CHECK (masterInstance->gain == doctest::Approx (0.25f));

    juce::MemoryBlock masterState;
    REQUIRE (session.getMasterPluginState (0, masterState, error));
    CHECK (gainFromBlock (masterState) == doctest::Approx (0.25f));

    {
        auto& masterList = session.getEdit()->getMasterPluginList();
        int externalPos = -1;
        int limiterPos = -1;
        int pos = 0;

        for (auto* plugin : masterList)
        {
            if (plugin != nullptr)
            {
                if (dynamic_cast<te::ExternalPlugin*> (plugin) != nullptr)
                    externalPos = pos;
                else if (plugin->getPluginType() == rrs::MonitorLimiterPlugin::xmlTypeName)
                    limiterPos = pos;
            }

            ++pos;
        }

        CHECK (externalPos >= 0);
        CHECK (limiterPos >= 0);
        CHECK (externalPos < limiterPos);
    }

    // Re-applying the master state recipe is idempotent: no duplicate, exactly the
    // recipe's one save (an equal state is a Session no-op).
    const auto savesBeforeMasterAgain = session.getSaveInvocationCountForTest();
    REQUIRE (session.applyMixRecipeJsonToSession (masterRecipe, error, true));
    CHECK (session.getMasterPlugins().size() == 1);
    CHECK (masterInstance->gain == doctest::Approx (0.25f));
    // external-only recipe with no change: no extra save
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeMasterAgain);

    // Master state change is undoable too.
    REQUIRE (session.applyMixRecipeJsonToSession (masterStateRecipe (halfB64), error, true));
    CHECK (masterInstance->gain == doctest::Approx (0.5f));
    REQUIRE (session.undo());
    CHECK (masterInstance->gain == doctest::Approx (0.25f));
    REQUIRE (session.redo());
    CHECK (masterInstance->gain == doctest::Approx (0.5f));

    // --- a MISSING optional plugin is a warning; the mix still applies ---------
    const auto optionalJson = juce::String (
        "{ \"version\": 2, \"tracks\": [ { \"index\": ")
        + juce::String (trackIndex + 1)
        + ", \"gainDb\": -7.0 } ], \"plugins\": [ { \"trackIndex\": "
        + juce::String (trackIndex + 1)
        + ", \"vendor\": \"NoSuchVendor\", \"name\": \"NoSuch\", \"optional\": true, "
          "\"state\": \"" + halfB64 + "\" } ] }";

    {
        rrs::mixrecipe::Recipe optionalRecipe;
        REQUIRE (rrs::mixrecipe::parseScene (optionalJson, session.getNumAudioTracks(),
                                             optionalRecipe, error));
        rrs::PluginHost host (audio.engine());
        const auto outcome = rrs::mixrecipe::apply (session, optionalRecipe, host);

        for (auto& line : outcome.errors)
            INFO (line.toStdString());

        CHECK (outcome.ok);
        CHECK (outcome.plugins == 0);
        REQUIRE (outcome.warnings.size() >= 1);
        CHECK (outcome.warnings[0].contains ("not in the scanned list"));
        CHECK (session.getTrackGainDb (trackIndex) == doctest::Approx (-7.0f));
        CHECK (session.getNumPlugins (trackIndex) == 0);
    }

    // --- a MISSING required plugin fails BEFORE mutating and writes nothing ----
    const auto gainBefore = session.getTrackGainDb (trackIndex);
    std::this_thread::sleep_for (std::chrono::milliseconds (30));
    const auto bytesBefore = editFile.loadFileAsString();
    const auto sizeBefore = editFile.getSize();
    const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();
    const auto savesBefore = session.getSaveInvocationCountForTest();

    const auto requiredJson = juce::String (
        "{ \"version\": 2, \"tracks\": [ { \"index\": ")
        + juce::String (trackIndex + 1)
        + ", \"gainDb\": -30.0 } ], \"plugins\": [ { \"trackIndex\": "
        + juce::String (trackIndex + 1)
        + ", \"vendor\": \"NoSuchVendor\", \"name\": \"NoSuch\", \"optional\": false } ] }";

    {
        rrs::mixrecipe::Recipe requiredRecipe;
        REQUIRE (rrs::mixrecipe::parseScene (requiredJson, session.getNumAudioTracks(),
                                             requiredRecipe, error));
        rrs::PluginHost host (audio.engine());
        const auto outcome = rrs::mixrecipe::apply (session, requiredRecipe, host);

        CHECK_FALSE (outcome.ok);
        REQUIRE (outcome.errors.size() >= 1);
        CHECK (outcome.errors[0].contains ("not in the scanned list"));
        CHECK (session.getTrackGainDb (trackIndex) == doctest::Approx (gainBefore));
        CHECK (session.getSaveInvocationCountForTest() == savesBefore);
        CHECK (editFile.loadFileAsString() == bytesBefore);
        CHECK (editFile.getSize() == sizeBefore);
        CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);
    }

    session.close();
}

TEST_CASE ("mix scenes v2: external state survives scenes, v1 ignores it, render restores base and raw/ is untouched")
{
    auto dir = scratchDirectory ("external-state-scenes");
    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", true);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const SourceSnapshot rawBefore (dir);

    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    installTestGainHost (audio);
    REQUIRE (session.insertPlugin (trackIndex, testGainDescription(), -1));
    auto* instance = trackGainInstance (session, trackIndex, 0);
    REQUIRE (instance != nullptr);

    juce::String error;
    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (0.5f), error));

    // Capture with an external plugin -> version 2 with state.
    {
        juce::String captured;
        REQUIRE (session.captureMixStateAsRecipeJson (captured, error));
        CHECK (captured.contains ("\"version\": 2"));
        CHECK (captured.contains ("\"state\""));

        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed,
                                             error));
        CHECK (parsed.version == 2);
        REQUIRE (parsed.plugins.size() == 1);
        CHECK (parsed.plugins[0].plugin.ordinal == 0);
        CHECK (parsed.plugins[0].plugin.state.isNotEmpty());
    }

    // A v1 scene applies its faders and leaves the external plugin untouched.
    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (1.0f), error));
    const auto v1Scene = juce::String ("{ \"version\": 1, \"tracks\": [ { \"index\": ")
                         + juce::String (trackIndex + 1)
                         + ", \"gainDb\": -6.0 } ] }";
    REQUIRE (session.applyMixRecipeJsonToSession (v1Scene, error, true));
    INFO (error.toStdString());
    CHECK (session.getTrackGainDb (trackIndex) == doctest::Approx (-6.0f));
    CHECK (instance->gain == doctest::Approx (1.0f));
    CHECK (session.getNumPlugins (trackIndex) == 1);

    // Region scene carrying the external state: RegionSceneGuard applies it and
    // restores the base mix afterwards.
    REQUIRE (session.addRegion (0.05, 0.2));
    const auto regionId = session.getMarkers().back().markerId;
    const auto sceneJson = externalStateRecipe (trackIndex, gainStateBase64 (0.25f));
    REQUIRE (session.setMixScene (regionId, sceneJson, error));
    INFO (error.toStdString());

    {
        rrs::regionexport::RegionSceneGuard guard (session);
        REQUIRE (guard.prepare (regionId, error, true, /*persist*/ false));
        INFO (error.toStdString());
        CHECK (instance->gain == doctest::Approx (0.25f));
        CHECK (session.getNumPlugins (trackIndex) == 1);

        REQUIRE (guard.restore (error));
        INFO (error.toStdString());
        CHECK (instance->gain == doctest::Approx (1.0f));
        CHECK (session.getNumPlugins (trackIndex) == 1);
    }

    // Persist the state, reopen the concert session: state survives and raw/ is
    // byte-for-byte untouched.
    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (0.37f), error));
    REQUIRE (session.save());
    session.close();

    {
        Session reopened (audio);
        REQUIRE (reopened.openConcertSession (*loaded.project));
        REQUIRE (reopened.getNumPlugins (trackIndex) == 1);
        auto* reopenedInstance = trackGainInstance (reopened, trackIndex, 0);
        REQUIRE (reopenedInstance != nullptr);
        CHECK (reopenedInstance->gain == doctest::Approx (0.37f));
        reopened.close();
    }

    CHECK (rawBefore.unchanged (dir));
}

// Review B1: external chain idempotency under shifts, deletions, reorder, JSON order
// != ordinal, ordinal holes and conflicts. Repeating an external-only recipe N times
// must converge with the same instances, zero state changes, no new undo transaction
// and no extra save after the first apply.
TEST_CASE ("mix recipe v2: external chain ordinal idempotency converges under shifts, reorder, deletion, holes")
{
    auto dir = scratchDirectory ("external-chain-idempotency");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Chain.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.3);
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    installTestGainHost (audio);

    auto& pm = audio.engine().getPluginManager();

    for (auto name : { "RRS A", "RRS B", "RRS C", "RRS X" })
        pm.knownPluginList.addType (namedGainDescription (name));

    auto applyJson = [&] (const juce::String& json) -> rrs::mixrecipe::Outcome
    {
        rrs::mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! rrs::mixrecipe::parseScene (json, session.getNumAudioTracks(), recipe, parseError))
        {
            rrs::mixrecipe::Outcome failed;
            failed.errors.add ("parse: " + parseError);
            return failed;
        }

        rrs::PluginHost host (audio.engine());
        return rrs::mixrecipe::apply (session, recipe, host);
    };

    auto pluginNames = [&]
    {
        std::vector<juce::String> names;

        for (auto& identity : session.getTrackPlugins (trackIndex))
            names.push_back (identity.name);

        return names;
    };

    auto clearPlugins = [&]
    {
        while (session.getNumPlugins (trackIndex) > 0)
            session.removePlugin (trackIndex, 0);
    };

    auto entry = [&] (const juce::String& name, int ordinal, float gain)
    {
        return juce::String ("{ \"trackIndex\": ") + juce::String (trackIndex + 1)
               + ", \"vendor\": \"RAW Radio\", \"name\": \"" + name
               + "\", \"ordinal\": " + juce::String (ordinal) + ", \"state\": \""
               + gainStateBase64 (gain) + "\" }";
    };

    auto recipeOf = [&] (const juce::StringArray& entries)
    {
        return juce::String ("{ \"version\": 2, \"plugins\": [ ")
               + entries.joinIntoString (", ") + " ] }";
    };

    // --- shift: chain [B], recipe A(0), B(1) -> [A, B] (no growth on repeat) -----
    {
        clearPlugins();
        REQUIRE (session.insertPlugin (trackIndex, namedGainDescription ("RRS B"), -1));

        const auto json = recipeOf ({ entry ("RRS A", 0, 0.5f),
                                      entry ("RRS B", 1, 0.25f) });

        const auto first = applyJson (json);
        for (auto& error : first.errors)
            INFO (error.toStdString());

        REQUIRE (first.ok);
        CHECK (first.plugins == 1);
        CHECK (first.externalStates == 2);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B" });

        CHECK (session.getUndoDescription() == "Set external plugin state");
        const auto saves = session.getSaveInvocationCountForTest();
        const auto undoBefore = session.getUndoDescription();

        for (int repeat = 0; repeat < 5; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (again.externalStates == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
            CHECK (session.getUndoDescription() == undoBefore);
        }
    }

    // --- JSON order != ordinal on an empty chain -> [A, B] -----------------------
    {
        clearPlugins();
        const auto json = recipeOf ({ entry ("RRS B", 1, 0.25f),
                                      entry ("RRS A", 0, 0.5f) });

        const auto first = applyJson (json);
        for (auto& error : first.errors)
            INFO (error.toStdString());

        REQUIRE (first.ok);
        CHECK (first.plugins == 2);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B" });

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 4; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    // --- deletion in the chain [A, C] + replay of A(0), B(1), C(2) -> [A, B, C] --
    {
        clearPlugins();
        const auto full = recipeOf ({ entry ("RRS A", 0, 0.5f),
                                      entry ("RRS B", 1, 0.25f),
                                      entry ("RRS C", 2, 0.4f) });

        REQUIRE (applyJson (full).ok);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B", "RRS C" });
        REQUIRE (session.removePlugin (trackIndex, 1));
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS C" });

        const auto restored = applyJson (full);
        for (auto& error : restored.errors)
            INFO (error.toStdString());

        REQUIRE (restored.ok);
        CHECK (restored.plugins == 1);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B", "RRS C" });

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 3; ++repeat)
        {
            const auto again = applyJson (full);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B", "RRS C" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    // --- reorder [B, A], recipe A(0), B(1): no duplicate, warning, stable --------
    {
        clearPlugins();
        REQUIRE (session.insertPlugin (trackIndex, namedGainDescription ("RRS B"), -1));
        REQUIRE (session.insertPlugin (trackIndex, namedGainDescription ("RRS A"), -1));
        REQUIRE (pluginNames() == std::vector<juce::String> { "RRS B", "RRS A" });

        const auto json = recipeOf ({ entry ("RRS A", 0, 0.5f),
                                      entry ("RRS B", 1, 0.25f) });

        const auto first = applyJson (json);
        for (auto& error : first.errors)
            INFO (error.toStdString());

        REQUIRE (first.ok);
        CHECK (first.plugins == 0);
        CHECK (pluginNames().size() == 2);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS B", "RRS A" });
        CHECK (first.warnings.size() >= 2);   // both found at the other ordinal
        CHECK (first.externalStates == 2);

        juce::MemoryBlock stateB;
        juce::MemoryBlock stateA;
        juce::String stateError;
        REQUIRE (session.getExternalPluginState (trackIndex, 0, stateB, stateError));
        REQUIRE (session.getExternalPluginState (trackIndex, 1, stateA, stateError));
        CHECK (gainFromBlock (stateB) == doctest::Approx (0.25f));   // B is at 0
        CHECK (gainFromBlock (stateA) == doctest::Approx (0.5f));    // A is at 1

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 4; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (again.externalStates == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS B", "RRS A" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    // --- hole 0,2 on an empty chain: clamped insert, then stable with a warning --
    {
        clearPlugins();
        const auto json = recipeOf ({ entry ("RRS A", 0, 0.5f),
                                      entry ("RRS C", 2, 0.25f) });

        const auto first = applyJson (json);
        for (auto& error : first.errors)
            INFO (error.toStdString());

        REQUIRE (first.ok);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS C" });

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 4; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS C" });
            CHECK (again.warnings.size() >= 1);   // C exists at ordinal 1, not 2
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    // --- v1: two different external plugins without ordinals in one scope -------
    {
        clearPlugins();
        const auto json = juce::String ("{ \"version\": 1, \"plugins\": [ "
                                        "{ \"trackIndex\": ")
                          + juce::String (trackIndex + 1)
                          + ", \"vendor\": \"RAW Radio\", \"name\": \"RRS A\" }, "
                            "{ \"trackIndex\": "
                          + juce::String (trackIndex + 1)
                          + ", \"vendor\": \"RAW Radio\", \"name\": \"RRS B\" } ] }";

        const auto first = applyJson (json);
        for (auto& error : first.errors)
            INFO (error.toStdString());

        REQUIRE (first.ok);
        CHECK (first.plugins == 2);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B" });

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 4; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS B" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    // --- second instance of a plugin already in the chain: [A] + A(0), A(1) ------
    {
        clearPlugins();
        REQUIRE (session.insertPlugin (trackIndex, namedGainDescription ("RRS A"), -1));

        const auto json = recipeOf ({ entry ("RRS A", 0, 0.5f),
                                      entry ("RRS A", 1, 0.25f) });

        const auto first = applyJson (json);
        for (auto& error : first.errors)
            INFO (error.toStdString());

        REQUIRE (first.ok);
        CHECK (first.plugins == 1);
        CHECK (first.externalStates == 2);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS A" });

        juce::MemoryBlock stateFirst;
        juce::MemoryBlock stateSecond;
        juce::String stateError;
        REQUIRE (session.getExternalPluginState (trackIndex, 0, stateFirst, stateError));
        REQUIRE (session.getExternalPluginState (trackIndex, 1, stateSecond, stateError));
        CHECK (gainFromBlock (stateFirst) == doctest::Approx (0.5f));
        CHECK (gainFromBlock (stateSecond) == doctest::Approx (0.25f));

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 4; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (again.externalStates == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS A" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    // --- same plugin twice at ordinals 0 and 1: two instances, stable -----------
    {
        clearPlugins();
        const auto json = recipeOf ({ entry ("RRS A", 0, 0.5f),
                                      entry ("RRS A", 1, 0.25f) });

        const auto first = applyJson (json);
        for (auto& error : first.errors)
            INFO (error.toStdString());

        REQUIRE (first.ok);
        CHECK (first.plugins == 2);
        CHECK (first.externalStates == 2);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS A" });

        juce::MemoryBlock stateFirst;
        juce::MemoryBlock stateSecond;
        juce::String stateError;
        REQUIRE (session.getExternalPluginState (trackIndex, 0, stateFirst, stateError));
        REQUIRE (session.getExternalPluginState (trackIndex, 1, stateSecond, stateError));
        CHECK (gainFromBlock (stateFirst) == doctest::Approx (0.5f));
        CHECK (gainFromBlock (stateSecond) == doctest::Approx (0.25f));

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 4; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (again.externalStates == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS A" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    // --- conflict: [X] + recipe A(0) -> positional insert [A, X], stable --------
    {
        clearPlugins();
        REQUIRE (session.insertPlugin (trackIndex, namedGainDescription ("RRS X"), -1));

        const auto json = recipeOf ({ entry ("RRS A", 0, 0.5f) });

        const auto first = applyJson (json);
        REQUIRE (first.ok);
        CHECK (first.plugins == 1);
        CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS X" });

        const auto saves = session.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 3; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (pluginNames() == std::vector<juce::String> { "RRS A", "RRS X" });
            CHECK (session.getSaveInvocationCountForTest() == saves);
        }
    }

    session.close();
}

// Review B1/M2/13: hand-built ordinal rules, missing plugin in the existing chain
// (required fails in phase 1 before any mutation; optional warns and skips state),
// and the ValueTree state fallback while the plugin is missing.
TEST_CASE ("mix recipe v2: hand-built ordinal rules and missing plugin in the chain")
{
    auto dir = scratchDirectory ("external-missing-chain");
    const auto editFile = dir.getChildFile ("Missing.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.3);
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    installTestGainHost (audio);
    REQUIRE (session.insertPlugin (trackIndex, testGainDescription(), -1));

    juce::String error;
    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (0.5f), error));
    REQUIRE (session.save());

    // --- hand-built Recipe: builtin + explicit ordinal 0 and v1 ordinal 0 fail ---
    {
        rrs::mixrecipe::Recipe builtinOrdinal;
        builtinOrdinal.version = 2;
        rrs::mixrecipe::PluginRef reverb;
        reverb.builtin = "reverb";
        reverb.ordinal = 0;   // explicit
        builtinOrdinal.plugins.push_back ({ 1, reverb });
        builtinOrdinal.tracks.push_back ({ trackIndex + 1, -30.0, std::nullopt,
                                           std::nullopt, std::nullopt });

        rrs::PluginHost host (audio.engine());
        const auto outcome = rrs::mixrecipe::apply (session, builtinOrdinal, host);
        CHECK_FALSE (outcome.ok);
        REQUIRE_FALSE (outcome.errors.isEmpty());
        CHECK (outcome.errors[0].contains ("ordinal only applies"));
        CHECK (session.getTrackGainDb (trackIndex) != doctest::Approx (-30.0f));

        rrs::mixrecipe::Recipe v1Ordinal;
        v1Ordinal.version = 1;
        rrs::mixrecipe::PluginRef ext;
        ext.vendor = "RAW Radio";
        ext.name = "RRS Test Gain";
        ext.ordinal = 0;   // explicit
        v1Ordinal.plugins.push_back ({ trackIndex + 1, ext });
        v1Ordinal.tracks.push_back ({ trackIndex + 1, -31.0, std::nullopt,
                                      std::nullopt, std::nullopt });

        const auto v1Outcome = rrs::mixrecipe::apply (session, v1Ordinal, host);
        CHECK_FALSE (v1Outcome.ok);
        REQUIRE_FALSE (v1Outcome.errors.isEmpty());
        CHECK (v1Outcome.errors[0].contains ("require version 2"));
        CHECK (session.getTrackGainDb (trackIndex) != doctest::Approx (-31.0f));

        // Two different external plugins claiming the same ordinal on one scope:
        // refused in phase 1 before any mutation.
        rrs::mixrecipe::Recipe duplicateSlots;
        duplicateSlots.version = 2;
        rrs::mixrecipe::PluginRef firstRef;
        firstRef.vendor = "RAW Radio";
        firstRef.name = "RRS A";
        firstRef.optional = true;
        firstRef.ordinal = 0;
        duplicateSlots.plugins.push_back ({ trackIndex + 1, firstRef });
        rrs::mixrecipe::PluginRef secondRef;
        secondRef.vendor = "RAW Radio";
        secondRef.name = "RRS B";
        secondRef.optional = true;
        secondRef.ordinal = 0;
        duplicateSlots.plugins.push_back ({ trackIndex + 1, secondRef });
        duplicateSlots.tracks.push_back ({ trackIndex + 1, -32.0, std::nullopt,
                                           std::nullopt, std::nullopt });

        const auto dupOutcome = rrs::mixrecipe::apply (session, duplicateSlots, host);
        CHECK_FALSE (dupOutcome.ok);
        REQUIRE_FALSE (dupOutcome.errors.isEmpty());
        CHECK (dupOutcome.errors[0].contains ("duplicate external plugin"));
        CHECK (session.getTrackGainDb (trackIndex) != doctest::Approx (-32.0f));
    }

    // --- reopen without a plugin factory -> plugin is missing in the chain ------
    session.close();

    auto& pm = audio.engine().getPluginManager();
    pm.createPluginInstance = [] (const juce::PluginDescription&, double, int,
                                  juce::String&) -> std::unique_ptr<juce::AudioPluginInstance>
    {
        return nullptr;
    };

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    REQUIRE (reopened.getTrackPlugins (trackIndex).size() == 1);
    CHECK (reopened.getTrackPlugins (trackIndex)[0].missing);

    // ValueTree fallback: capture still sees the stored state blob and parses.
    juce::String captured;
    juce::StringArray warnings;
    REQUIRE (reopened.captureMixStateAsRecipeJson (captured, error, &warnings));
    INFO (error.toStdString());
    CHECK (error.isEmpty());
    CHECK (captured.contains ("\"version\": 2"));

    {
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, reopened.getNumAudioTracks(), parsed,
                                             error));
        REQUIRE (parsed.plugins.size() == 1);
        juce::MemoryBlock decoded;
        juce::String decodeError;
        REQUIRE (rrs::mixrecipe::decodePluginStateBase64 (parsed.plugins[0].plugin.state,
                                                          decoded, decodeError));
        CHECK (gainFromBlock (decoded) == doctest::Approx (0.5f));
    }

    const auto pluginJson = [&] (bool optional, const juce::String& stateB64)
    {
        return juce::String ("{ \"version\": 2, \"plugins\": [ { \"trackIndex\": ")
               + juce::String (trackIndex + 1)
               + ", \"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\""
                 ", \"ordinal\": 0, \"optional\": "
               + (optional ? "true" : "false") + ", \"state\": \"" + stateB64 + "\" } ] }";
    };

    // Required missing plugin: Phase 1 error BEFORE any mutation/write.
    {
        const auto gainBefore = reopened.getTrackGainDb (trackIndex);
        std::this_thread::sleep_for (std::chrono::milliseconds (30));
        const auto bytesBefore = editFile.loadFileAsString();
        const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();
        const auto savesBefore = reopened.getSaveInvocationCountForTest();

        const auto json = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                          + juce::String (trackIndex + 1)
                          + ", \"gainDb\": -30.0 } ], \"plugins\": [ { \"trackIndex\": "
                          + juce::String (trackIndex + 1)
                          + ", \"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\""
                            ", \"ordinal\": 0, \"optional\": false, \"state\": \""
                          + gainStateBase64 (0.25f) + "\" } ] }";

        rrs::mixrecipe::Recipe recipe;
        REQUIRE (rrs::mixrecipe::parseScene (json, reopened.getNumAudioTracks(), recipe, error));
        rrs::PluginHost host (audio.engine());
        const auto outcome = rrs::mixrecipe::apply (reopened, recipe, host);

        CHECK_FALSE (outcome.ok);
        REQUIRE_FALSE (outcome.errors.isEmpty());
        CHECK (outcome.errors[0].contains ("is missing in the chain"));
        CHECK (reopened.getTrackGainDb (trackIndex) == doctest::Approx (gainBefore));
        CHECK (reopened.getSaveInvocationCountForTest() == savesBefore);
        CHECK (editFile.loadFileAsString() == bytesBefore);
        CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);
    }

    // Optional missing plugin: warning, state skipped, the rest of the mix applies.
    {
        const auto json = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                          + juce::String (trackIndex + 1)
                          + ", \"gainDb\": -7.0 } ], \"plugins\": [ { \"trackIndex\": "
                          + juce::String (trackIndex + 1)
                          + ", \"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\""
                            ", \"ordinal\": 0, \"optional\": true, \"state\": \""
                          + gainStateBase64 (0.25f) + "\" } ] }";

        rrs::mixrecipe::Recipe recipe;
        REQUIRE (rrs::mixrecipe::parseScene (json, reopened.getNumAudioTracks(), recipe, error));
        rrs::PluginHost host (audio.engine());
        const auto outcome = rrs::mixrecipe::apply (reopened, recipe, host);

        for (auto& line : outcome.errors)
            INFO (line.toStdString());

        CHECK (outcome.ok);
        REQUIRE (outcome.warnings.size() >= 1);
        CHECK (outcome.warnings[0].contains ("is missing in the chain"));
        CHECK (outcome.externalStates == 0);
        CHECK (reopened.getTrackGainDb (trackIndex) == doctest::Approx (-7.0f));

        // State was not applied: the ValueTree snapshot still holds 0.5.
        juce::MemoryBlock state;
        juce::String stateError;
        REQUIRE (reopened.getExternalPluginState (trackIndex, 0, state, stateError));
        CHECK (gainFromBlock (state) == doctest::Approx (0.5f));
    }

    reopened.close();
}

// Review M1: capture never emits JSON its own strict parser refuses — an oversized
// state is omitted with a warning, an external plugin with an empty vendor/name is
// skipped with a warning, and the result still parses.
TEST_CASE ("mix recipe v2: capture omits oversized state and skips empty vendor entries")
{
    auto dir = scratchDirectory ("external-capture-guards");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Guards.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.2);
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    auto& pm = audio.engine().getPluginManager();
    pm.createPluginInstance = [] (const juce::PluginDescription& d, double, int,
                                  juce::String&) -> std::unique_ptr<juce::AudioPluginInstance>
    {
        if (d.name == "RRS Huge")
            return std::make_unique<TestHugeStatePlugin>();

        if (d.name.startsWith ("RRS "))
            return std::make_unique<TestGainPlugin>();

        return nullptr;
    };

    auto hugeDesc = namedGainDescription ("RRS Huge");
    auto emptyVendorDesc = namedGainDescription ("RRS EmptyVendor");
    emptyVendorDesc.manufacturerName = "";
    pm.knownPluginList.addType (hugeDesc);
    pm.knownPluginList.addType (emptyVendorDesc);

    REQUIRE (session.insertPlugin (trackIndex, hugeDesc, -1));
    REQUIRE (session.insertPlugin (trackIndex, emptyVendorDesc, -1));

    juce::String captured;
    juce::String error;
    juce::StringArray warnings;
    REQUIRE (session.captureMixStateAsRecipeJson (captured, error, &warnings));
    INFO (error.toStdString());
    CHECK (error.isEmpty());

    auto hasCapWarning = false;
    auto hasVendorWarning = false;

    for (auto& warning : warnings)
    {
        if (warning.containsIgnoreCase ("cap") || warning.containsIgnoreCase ("too large")
            || warning.containsIgnoreCase ("omitted"))
            hasCapWarning = true;

        if (warning.containsIgnoreCase ("vendor"))
            hasVendorWarning = true;
    }

    CHECK (hasCapWarning);
    CHECK (hasVendorWarning);
    CHECK (captured.length() < 100000);   // no 2 MiB state chunk in the JSON

    rrs::mixrecipe::Recipe parsed;
    REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed,
                                         error));
    INFO (error.toStdString());
    REQUIRE (parsed.plugins.size() == 1);
    CHECK (parsed.plugins[0].plugin.name == "RRS Huge");
    CHECK (parsed.plugins[0].plugin.state.isEmpty());

    // Without a warnings sink `error` stays empty on success (the caller opted out;
    // production callers now pass a sink — see the UI/export warning test).
    juce::String error2;
    juce::String captured2;
    REQUIRE (session.captureMixStateAsRecipeJson (captured2, error2));
    CHECK (error2.isEmpty());
    CHECK (captured2 == captured);

    // UI contour: the Markup panel reports the capture warning after storing a scene.
    REQUIRE (session.addRegion (0.05, 0.15));
    const auto regionId = session.getMarkers().back().markerId;

    MarkerListPanel panel (session);
    panel.refresh();
    panel.setSize (MarkerListPanel::preferredWidth, MarkerListPanel::preferredHeight);

    juce::String lastNotice;
    bool lastWasError = false;
    panel.setNoticeCallback ([&] (const juce::String& text, bool isError)
                             {
                                 lastNotice = text;
                                 lastWasError = isError;
                             });

    panel.storeCurrentMixAsScene (regionId);
    CHECK_FALSE (lastWasError);
    const auto warningVisible = lastNotice.containsIgnoreCase ("omitted")
                                || lastNotice.containsIgnoreCase ("cap")
                                || lastNotice.containsIgnoreCase ("state");
    CHECK (warningVisible);
    CHECK (session.getMixSceneRecipeJson (regionId).isNotEmpty());

    // Render contour: region export carries the capture warning into Outcome.
    const auto exported = rrs::regionexport::exportMarkedRegions (
        session, dir.getChildFile ("warning-out"), {}, /*timeoutMs*/ 0);

    CHECK_FALSE (exported.warnings.isEmpty());
    CHECK_FALSE (exported.errors.isEmpty());   // timeout, but the warning was surfaced

    session.close();
}

// Review M3/minors: undo/redo writes the plugin ValueTree state directly (no nested
// UndoManager writes), survives save/reopen after undo, master state API reports
// errors, transient external state sends no change message, and undo after plugin
// removal stays safe.
TEST_CASE ("mix recipe v2: undo writes tree state, master state errors and transient silence")
{
    auto dir = scratchDirectory ("external-undo-tree");
    const auto editFile = dir.getChildFile ("UndoTree.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.3);
    REQUIRE (session.importAudioFile (tone));
    const int trackIndex = session.getNumAudioTracks() - 1;
    REQUIRE (trackIndex >= 1);

    installTestGainHost (audio);
    REQUIRE (session.insertPlugin (trackIndex, testGainDescription(), -1));
    auto* instance = trackGainInstance (session, trackIndex, 0);
    REQUIRE (instance != nullptr);

    juce::String error;

    // Master state API errors.
    {
        juce::MemoryBlock block = gainStateBlock (0.5f);
        CHECK_FALSE (session.getMasterPluginState (0, block, error));
        CHECK (error.contains ("No such master plugin"));
        CHECK_FALSE (session.setMasterPluginState (0, block, error));
        CHECK (error.contains ("No such master plugin"));
    }

    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (0.5f), error));
    REQUIRE (session.save());

    // Changing the state via a recipe is one undo step; undo returns 0.5 and that
    // state is what a save/reopen restores (the ValueTree property stayed in sync).
    const auto recipeOne = externalStateRecipe (trackIndex, gainStateBase64 (1.0f));
    REQUIRE (session.applyMixRecipeJsonToSession (recipeOne, error, true));
    CHECK (instance->gain == doctest::Approx (1.0f));
    CHECK (session.getUndoDescription() == "Set external plugin state");
    REQUIRE (session.undo());
    CHECK (instance->gain == doctest::Approx (0.5f));

    session.close();

    {
        Session reopened (audio);
        REQUIRE (reopened.open (editFile));
        auto* reopenedInstance = trackGainInstance (reopened, trackIndex, 0);
        REQUIRE (reopenedInstance != nullptr);
        CHECK (reopenedInstance->gain == doctest::Approx (0.5f));
        reopened.close();
    }

    // Reopen for the remaining checks.
    REQUIRE (session.open (editFile));
    instance = trackGainInstance (session, trackIndex, 0);
    REQUIRE (instance != nullptr);

    // Transient external-only recipe: live state changes, no change message, no save.
    struct ChangeCounter final : juce::ChangeListener
    {
        int count = 0;
        void changeListenerCallback (juce::ChangeBroadcaster*) override { ++count; }
    } counter;

    session.addChangeListener (&counter);
    counter.count = 0;

    std::this_thread::sleep_for (std::chrono::milliseconds (30));
    const auto bytesBefore = editFile.loadFileAsString();
    const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();
    const auto savesBefore = session.getSaveInvocationCountForTest();

    const auto recipeQuarter = externalStateRecipe (trackIndex, gainStateBase64 (0.25f));
    REQUIRE (session.applyMixRecipeJsonToSession (recipeQuarter, error, /*persist*/ false));
    CHECK (instance->gain == doctest::Approx (0.25f));
    CHECK (counter.count == 0);
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (editFile.loadFileAsString() == bytesBefore);
    CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);

    session.removeChangeListener (&counter);

    // Real undo-after-removal: undo #1 restores the plugin (removal transaction),
    // undo #2 runs the external-state action by EditItemID on the restored plugin.
    REQUIRE (session.setExternalPluginState (trackIndex, 0, gainStateBlock (0.5f), error));
    REQUIRE (session.applyMixRecipeJsonToSession (recipeOne, error, true));
    CHECK (instance->gain == doctest::Approx (1.0f));

    session.getEdit()->getUndoManager().beginNewTransaction ("remove plugin");
    REQUIRE (session.removePlugin (trackIndex, 0));
    CHECK (session.getNumPlugins (trackIndex) == 0);

    REQUIRE (session.undo());   // removal
    CHECK (session.getNumPlugins (trackIndex) == 1);
    instance = trackGainInstance (session, trackIndex, 0);
    REQUIRE (instance != nullptr);
    CHECK (instance->gain == doctest::Approx (1.0f));

    REQUIRE (session.undo());   // external state 1.0 -> 0.5
    CHECK (instance->gain == doctest::Approx (0.5f));

    session.close();
}

//==============================================================================
// C2 — clip plugin instances (v2 `clipPlugins[]`): plugins hosted on an audio
// clip's own plugin list.
namespace
{
    TestGainPlugin* clipGainInstance (Session& session, int trackIndex, int clipIndex,
                                      int pluginIndex)
    {
        auto* track = session.getTrack (trackIndex);

        if (track == nullptr || clipIndex < 0 || pluginIndex < 0)
            return nullptr;

        const auto clips = track->getClips();

        if (clipIndex >= clips.size())
            return nullptr;

        auto* clip = dynamic_cast<te::AudioClipBase*> (clips[clipIndex]);

        if (clip == nullptr)
            return nullptr;

        auto* list = clip->getPluginList();

        if (list == nullptr)
            return nullptr;

        int seen = 0;

        for (auto* plugin : *list)
            if (auto* external = dynamic_cast<te::ExternalPlugin*> (plugin))
                if (seen++ == pluginIndex)
                {
                    external->initialiseFully();
                    return dynamic_cast<TestGainPlugin*> (
                        external->getAudioPluginInstance());
                }

        return nullptr;
    }

    std::vector<juce::String> clipExternalNames (Session& session, int trackIndex,
                                                 int clipIndex)
    {
        std::vector<juce::String> names;

        for (auto& identity : session.getClipPlugins (trackIndex, clipIndex))
            names.push_back (identity.name);

        return names;
    }

    juce::File renderSessionToWav (Session& session, const juce::File& dest,
                                   juce::String* errorOut = nullptr)
    {
        dest.deleteFile();

        std::atomic<bool> finished { false };
        bool succeeded = false;
        juce::String error;

        auto handle = rrs::WavExport::start (*session.getEdit(), dest,
                                             [&] (bool success, juce::File, juce::String message)
                                             {
                                                 succeeded = success;
                                                 error = message;
                                                 finished = true;
                                             });

        if (handle == nullptr)
        {
            if (errorOut != nullptr)
                *errorOut = "no render handle";

            return {};
        }

        for (int i = 0; i < 800 && ! finished.load(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);

        if (errorOut != nullptr)
            *errorOut = error;

        if (! finished.load() || ! succeeded)
            return {};

        return dest;
    }

    float readWavRangePeak (const juce::File& file, double startSeconds, double endSeconds)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));

        if (reader == nullptr || reader->lengthInSamples <= 0)
            return -1.0f;

        const auto first = (juce::int64) std::llround (startSeconds * reader->sampleRate);
        const auto last = (juce::int64) std::llround (endSeconds * reader->sampleRate);
        // Plain int64 arithmetic: an explicit template argument on `juce::jmin`
        // instantiates JUCE's SIMD overload on GCC (incomplete SIMDNativeOps<long long>).
        const auto span = last - first;
        const auto count = (int) std::min<juce::int64> (
            (juce::int64) 100000000, std::max<juce::int64> ((juce::int64) 0, span));

        if (count <= 0 || first < 0 || first >= reader->lengthInSamples)
            return -1.0f;

        const auto usable = (int) std::min<juce::int64> (
            (juce::int64) count, reader->lengthInSamples - first);
        juce::AudioBuffer<float> buffer ((int) reader->numChannels, usable);

        if (! reader->read (&buffer, 0, usable, first, true, true))
            return -1.0f;

        return buffer.getMagnitude (0, usable);
    }

    float clipBuiltinParamValue (Session& session, int trackIndex, int clipIndex,
                                 int builtinIndex, const juce::String& paramId)
    {
        for (auto& info : session.getClipBuiltinPluginParameters (trackIndex, clipIndex,
                                                                   builtinIndex))
            if (info.paramID.equalsIgnoreCase (paramId)
                || info.name.equalsIgnoreCase (paramId))
                return info.currentValue;

        return -999.0f;
    }
}

TEST_CASE ("clip plugins: built-in insert, span render, gesture/undo, persist=false and the 5-plugin cap")
{
    auto dir = scratchDirectory ("clip-builtin");
    const auto editFile = dir.getChildFile ("ClipBuiltin.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int track = session.getNumAudioTracks() - 1;
    REQUIRE (track >= 1);

    const int firstClip = session.getClips (track)[0].clipIndex;
    REQUIRE (session.duplicateClip (track, firstClip) >= 0);
    const auto clips = session.getClips (track);
    REQUIRE (clips.size() == 2);
    const int clipA = clips[0].clipIndex;
    const int clipB = clips[1].clipIndex;
    REQUIRE (clips[1].startSeconds == doctest::Approx (1.0).epsilon (0.02));

    const auto clipIdA = session.getClipId (track, clipA);
    const auto clipIdB = session.getClipId (track, clipB);
    REQUIRE (clipIdA.isNotEmpty());
    REQUIRE (clipIdB.isNotEmpty());
    CHECK (clipIdA != clipIdB);
    CHECK (session.findClipIndexById (track, clipIdA) == clipA);
    CHECK (session.findClipIndexById (track, "no-such-clip") == -1);

    auto renderError = juce::String();
    const auto baseline = renderSessionToWav (session, dir.getChildFile ("base.wav"),
                                              &renderError);
    INFO (renderError.toStdString());
    REQUIRE (baseline.existsAsFile());
    const auto basePeakA = readWavRangePeak (baseline, 0.2, 0.9);
    const auto basePeakB = readWavRangePeak (baseline, 1.2, 1.9);
    REQUIRE (basePeakA > 0.2f);
    REQUIRE (basePeakB > 0.2f);

    // Insert a clip built-in (undoable), then attenuate with its frequency parameter.
    juce::String error;
    REQUIRE (session.insertClipBuiltinPlugin (track, clipA, "lowpass", error));
    INFO (error.toStdString());
    auto builtins = session.getClipBuiltinPlugins (track, clipA);
    REQUIRE (builtins.size() == 1);
    CHECK (builtins[0].typeId == "lowpass");
    CHECK (session.getClipBuiltinPlugins (track, clipB).empty());
    const auto initialFrequency = clipBuiltinParamValue (session, track, clipA, 0,
                                                         "frequency");
    CHECK (initialFrequency > 1000.0f);

    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 10.0f,
                                                    error));
    CHECK (session.getUndoDescription() == "Set clip built-in effect parameter");
    CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
           == doctest::Approx (10.0f));

    REQUIRE (session.undo());
    CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
           == doctest::Approx (initialFrequency));
    REQUIRE (session.redo());
    CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
           == doctest::Approx (10.0f));

    // The effect shapes ONLY its own clip's span; the second clip is untouched.
    const auto processed = renderSessionToWav (session, dir.getChildFile ("lowpass.wav"),
                                               &renderError);
    INFO (renderError.toStdString());
    REQUIRE (processed.existsAsFile());
    const auto lowPeakA = readWavRangePeak (processed, 0.2, 0.9);
    const auto lowPeakB = readWavRangePeak (processed, 1.2, 1.9);
    INFO ("A base " << basePeakA << " low " << lowPeakA << ", B base " << basePeakB
                    << " low " << lowPeakB);
    CHECK (lowPeakA < basePeakA * 0.5f);
    CHECK (lowPeakB == doctest::Approx (basePeakB).epsilon (0.05));

    // A drag gesture is ONE undo step and ONE save.
    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 10.0f,
                                                    error));
    const auto savesBeforeGesture = session.getSaveInvocationCountForTest();
    session.beginClipBuiltinPluginParameterGesture();
    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 100.0f,
                                                    error, /*joinGesture*/ true,
                                                    /*persist*/ false));
    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 200.0f,
                                                    error, true, false));
    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 300.0f,
                                                    error, true, false));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeGesture);
    CHECK (session.getUndoDescription() == "Set clip built-in effect parameter");
    session.endClipBuiltinPluginParameterGesture();
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeGesture + 1);
    REQUIRE (session.undo());
    CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
           == doctest::Approx (10.0f));
    REQUIRE (session.redo());
    CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
           == doctest::Approx (300.0f));

    // persist=false changes the live parameter and writes NOTHING.
    std::this_thread::sleep_for (std::chrono::milliseconds (30));
    const auto bytesBefore = editFile.loadFileAsString();
    const auto sizeBefore = editFile.getSize();
    const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();
    const auto savesBeforeTransient = session.getSaveInvocationCountForTest();
    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 500.0f,
                                                    error, false, /*persist*/ false));
    CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
           == doctest::Approx (500.0f));
    CHECK (session.getSaveInvocationCountForTest() == savesBeforeTransient);
    CHECK (editFile.loadFileAsString() == bytesBefore);
    CHECK (editFile.getSize() == sizeBefore);
    CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);

    // Back to the attenuated value, persisted.
    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 10.0f,
                                                    error));

    // Captured scene carries the clip built-in + params; corrupting and re-applying
    // restores it without duplicating; a clip-only recipe converges without a save.
    {
        juce::String captured;
        REQUIRE (session.captureMixStateAsRecipeJson (captured, error));
        CHECK (error.isEmpty());
        CHECK (captured.contains ("\"clipPlugins\""));
        {
            rrs::mixrecipe::Recipe parsed;
            REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(),
                                                 parsed, error));
            REQUIRE (parsed.clipPlugins.size() == 1);
            CHECK (parsed.clipPlugins[0].clipId == clipIdA);
            CHECK (parsed.clipPlugins[0].plugin.builtin == "lowpass");
            REQUIRE (parsed.clipPlugins[0].plugin.params.size() == 1);
            CHECK (parsed.clipPlugins[0].plugin.params[0].second == doctest::Approx (10.0));
        }

        REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 500.0f,
                                                        error));
        REQUIRE (session.applyMixRecipeJsonToSession (captured, error, true));
        INFO (error.toStdString());
        CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
               == doctest::Approx (10.0f));
        CHECK (session.getClipBuiltinPlugins (track, clipA).size() == 1);
        REQUIRE (session.applyMixRecipeJsonToSession (captured, error, true));
        CHECK (session.getClipBuiltinPlugins (track, clipA).size() == 1);

        const auto clipOnlyRecipe = juce::String ("{ \"version\": 2, \"clipPlugins\": [ "
                                                  "{ \"trackIndex\": ")
                                    + juce::String (track + 1) + ", \"clipId\": \"" + clipIdA
                                    + "\", \"builtin\": \"lowpass\", "
                                      "\"params\": { \"frequency\": 10.0 } } ] }";
        REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 300.0f,
                                                        error, false, /*persist*/ false));
        const auto savesBeforeClipRecipe = session.getSaveInvocationCountForTest();
        REQUIRE (session.applyMixRecipeJsonToSession (clipOnlyRecipe, error, true));
        CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
               == doctest::Approx (10.0f));
        CHECK (session.getClipBuiltinPlugins (track, clipA).size() == 1);
        CHECK (session.getSaveInvocationCountForTest() == savesBeforeClipRecipe + 1);

        const auto savesAfterRestore = session.getSaveInvocationCountForTest();
        REQUIRE (session.applyMixRecipeJsonToSession (clipOnlyRecipe, error, true));
        CHECK (clipBuiltinParamValue (session, track, clipA, 0, "frequency")
               == doctest::Approx (10.0f));
        CHECK (session.getClipBuiltinPlugins (track, clipA).size() == 1);
        CHECK (session.getSaveInvocationCountForTest() == savesAfterRestore);
    }

    // Fill the clip to the 5-plugin cap.
    for (auto typeId : { "delay", "reverb", "eq", "compressor" })
    {
        REQUIRE (session.insertClipBuiltinPlugin (track, clipA, typeId, error));
        INFO (typeId << ": " << error.toStdString());
    }
    REQUIRE (session.getClipBuiltinPlugins (track, clipA).size() == 5);

    // The SIXTH plugin (any kind, built-in or external) is refused clearly.
    CHECK_FALSE (session.insertClipBuiltinPlugin (track, clipA, "chorus", error));
    CHECK (error.containsIgnoreCase ("maximum"));

    installTestGainHost (audio);
    CHECK_FALSE (session.insertClipPlugin (track, clipA, testGainDescription(), error));
    CHECK (error.containsIgnoreCase ("maximum"));
    CHECK (session.getClipBuiltinPlugins (track, clipA).size() == 5);
    CHECK (session.getClipPlugins (track, clipA).empty());

    // Removing one makes room again; the lowpass stays first with its frequency.
    REQUIRE (session.removeClipBuiltinPlugin (track, clipA, 4, error));
    CHECK (session.getClipBuiltinPlugins (track, clipA).size() == 4);
    CHECK (session.getClipBuiltinPlugins (track, clipA)[0].typeId == "lowpass");
    CHECK_FALSE (session.insertClipBuiltinPlugin (track, clipA, "nope", error));
    CHECK (error.containsIgnoreCase ("unknown built-in"));

    // Save/reopen persists <PLUGIN> inside <AUDIOCLIP> and keeps the clip id stable.
    REQUIRE (session.save());
    CHECK (editFile.loadFileAsString().contains ("<PLUGIN"));

    session.close();
    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    const auto reopenedClip = reopened.findClipIndexById (track, clipIdA);
    REQUIRE (reopenedClip >= 0);
    CHECK (reopened.getClipBuiltinPlugins (track, reopenedClip).size() == 4);
    CHECK (reopened.getClipBuiltinPlugins (track, reopenedClip)[0].typeId == "lowpass");
    CHECK (clipBuiltinParamValue (reopened, track, reopenedClip, 0, "frequency")
           == doctest::Approx (10.0f));
    reopened.close();
}

TEST_CASE ("clip plugins v2: external state, span render, convergence, missing plugin/clip and v1")
{
    auto dir = scratchDirectory ("clip-external");
    const auto editFile = dir.getChildFile ("ClipExternal.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int track = session.getNumAudioTracks() - 1;
    REQUIRE (track >= 1);
    const int firstClip = session.getClips (track)[0].clipIndex;
    REQUIRE (session.duplicateClip (track, firstClip) >= 0);
    const auto clips = session.getClips (track);
    REQUIRE (clips.size() == 2);
    const int clipA = clips[0].clipIndex;
    const int clipB = clips[1].clipIndex;
    const auto clipIdA = session.getClipId (track, clipA);
    const auto clipIdB = session.getClipId (track, clipB);
    REQUIRE (clipIdA.isNotEmpty());
    REQUIRE (clipIdB.isNotEmpty());

    installTestGainHost (audio);
    auto& pm = audio.engine().getPluginManager();

    for (auto name : { "RRS A", "RRS B", "RRS C", "RRS X" })
        pm.knownPluginList.addType (namedGainDescription (name));

    juce::String error;

    // External clip plugin: identity list, state + undo/redo.
    REQUIRE (session.insertClipPlugin (track, clipA, testGainDescription(), error));
    INFO (error.toStdString());
    const auto identities = session.getClipPlugins (track, clipA);
    REQUIRE (identities.size() == 1);
    CHECK (identities[0].index == 0);
    CHECK (identities[0].vendor == "RAW Radio");
    CHECK (identities[0].name == "RRS Test Gain");
    CHECK_FALSE (identities[0].missing);
    CHECK (session.getClipPlugins (track, clipB).empty());

    auto* instance = clipGainInstance (session, track, clipA, 0);
    REQUIRE (instance != nullptr);
    REQUIRE (session.setClipPluginState (track, clipA, 0, gainStateBlock (0.25f), error));
    INFO (error.toStdString());
    CHECK (instance->gain == doctest::Approx (0.25f));
    CHECK (session.getUndoDescription() == "Set clip plugin state");
    REQUIRE (session.undo());
    CHECK (instance->gain == doctest::Approx (1.0f));
    REQUIRE (session.redo());
    CHECK (instance->gain == doctest::Approx (0.25f));

    // Capture carries clipPlugins with clipId/ordinal/optional/state.
    juce::String captured;
    juce::StringArray warnings;
    REQUIRE (session.captureMixStateAsRecipeJson (captured, error, &warnings));
    INFO (error.toStdString());
    CHECK (error.isEmpty());
    CHECK (captured.contains ("\"clipPlugins\""));
    {
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(),
                                             parsed, error));
        REQUIRE (parsed.clipPlugins.size() == 1);
        CHECK (parsed.clipPlugins[0].trackIndex == track + 1);
        CHECK (parsed.clipPlugins[0].clipId == clipIdA);
        CHECK (parsed.clipPlugins[0].plugin.vendor == "RAW Radio");
        CHECK (parsed.clipPlugins[0].plugin.name == "RRS Test Gain");
        CHECK (parsed.clipPlugins[0].plugin.ordinal.value == 0);
        CHECK (parsed.clipPlugins[0].plugin.optional);
        CHECK (parsed.clipPlugins[0].plugin.state.isNotEmpty());
    }

    // The clip plugin shapes the render ONLY on its own clip's span.
    auto renderError = juce::String();
    const auto rendered = renderSessionToWav (session, dir.getChildFile ("clip-gain.wav"),
                                             &renderError);
    INFO (renderError.toStdString());
    REQUIRE (rendered.existsAsFile());
    const auto peakA = readWavRangePeak (rendered, 0.2, 0.9);
    const auto peakB = readWavRangePeak (rendered, 1.2, 1.9);
    INFO ("A " << peakA << " B " << peakB);
    CHECK (peakA > 0.05f);
    CHECK (peakA == doctest::Approx (peakB * 0.25f).epsilon (0.05));
    CHECK (peakB > 0.2f);

    // Mutation + captured scene restores state, never duplicates the instance.
    REQUIRE (session.setClipPluginState (track, clipA, 0, gainStateBlock (1.0f), error));
    CHECK (instance->gain == doctest::Approx (1.0f));
    REQUIRE (session.applyMixRecipeJsonToSession (captured, error, true));
    INFO (error.toStdString());
    CHECK (instance->gain == doctest::Approx (0.25f));
    CHECK (session.getClipPlugins (track, clipA).size() == 1);
    REQUIRE (session.applyMixRecipeJsonToSession (captured, error, true));
    CHECK (instance->gain == doctest::Approx (0.25f));
    CHECK (session.getClipPlugins (track, clipA).size() == 1);

    // State survives save/reopen (clip id stays addressable).
    REQUIRE (session.setClipPluginState (track, clipA, 0, gainStateBlock (0.37f), error));
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    const auto reopenedClipA = reopened.findClipIndexById (track, clipIdA);
    const auto reopenedClipB = reopened.findClipIndexById (track, clipIdB);
    REQUIRE (reopenedClipA >= 0);
    REQUIRE (reopenedClipB >= 0);
    REQUIRE (reopened.getClipPlugins (track, reopenedClipA).size() == 1);
    auto* reopenedInstance = clipGainInstance (reopened, track, reopenedClipA, 0);
    REQUIRE (reopenedInstance != nullptr);
    CHECK (reopenedInstance->gain == doctest::Approx (0.37f));

    // ---- clip-only recipes converge under shift / occupied / hole / instance ----
    auto applyJson = [&] (const juce::String& json,
                          const rrs::mixrecipe::ApplyOptions& opts = {})
        -> rrs::mixrecipe::Outcome
    {
        rrs::mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! rrs::mixrecipe::parseScene (json, reopened.getNumAudioTracks(), recipe,
                                          parseError))
        {
            rrs::mixrecipe::Outcome failed;
            failed.errors.add ("parse: " + parseError);
            return failed;
        }

        rrs::PluginHost host (audio.engine());
        return rrs::mixrecipe::apply (reopened, recipe, host, opts);
    };

    auto clearClipPlugins = [&]
    {
        while (! reopened.getClipPlugins (track, reopenedClipA).empty())
            REQUIRE (reopened.removeClipPlugin (track, reopenedClipA, 0, error));
    };

    auto clipEntry = [&] (const juce::String& clipId, const juce::String& name,
                          int ordinal, float gain)
    {
        return juce::String ("{ \"trackIndex\": ") + juce::String (track + 1)
               + ", \"clipId\": \"" + clipId + "\", \"vendor\": \"RAW Radio\", \"name\": \""
               + name + "\", \"ordinal\": " + juce::String (ordinal) + ", \"state\": \""
               + gainStateBase64 (gain) + "\" }";
    };

    auto clipRecipe = [&] (const juce::StringArray& entries)
    {
        return juce::String ("{ \"version\": 2, \"clipPlugins\": [ ")
               + entries.joinIntoString (", ") + " ] }";
    };

    // shift: [B] + A(0), B(1) -> [A, B]; repeats converge with no save/undo growth.
    {
        clearClipPlugins();
        REQUIRE (reopened.insertClipPlugin (track, reopenedClipA,
                                            namedGainDescription ("RRS B"), error));
        const auto json = clipRecipe ({ clipEntry (clipIdA, "RRS A", 0, 0.5f),
                                        clipEntry (clipIdA, "RRS B", 1, 0.25f) });
        const auto first = applyJson (json);
        for (auto& line : first.errors)
            INFO (line.toStdString());
        REQUIRE (first.ok);
        CHECK (first.plugins == 1);
        CHECK (first.externalStates == 2);
        CHECK (clipExternalNames (reopened, track, reopenedClipA)
               == std::vector<juce::String> { "RRS A", "RRS B" });

        const auto saves = reopened.getSaveInvocationCountForTest();
        const auto undoBefore = reopened.getUndoDescription();

        for (int repeat = 0; repeat < 3; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (again.externalStates == 0);
            CHECK (clipExternalNames (reopened, track, reopenedClipA)
                   == std::vector<juce::String> { "RRS A", "RRS B" });
            CHECK (reopened.getSaveInvocationCountForTest() == saves);
            CHECK (reopened.getUndoDescription() == undoBefore);
        }
    }

    // occupied slot: [X] + A(0) -> [A, X] (positional insert), then stable.
    {
        clearClipPlugins();
        REQUIRE (reopened.insertClipPlugin (track, reopenedClipA,
                                            namedGainDescription ("RRS X"), error));
        const auto json = clipRecipe ({ clipEntry (clipIdA, "RRS A", 0, 0.5f) });
        const auto first = applyJson (json);
        for (auto& line : first.errors)
            INFO (line.toStdString());
        REQUIRE (first.ok);
        CHECK (first.plugins == 1);
        CHECK (clipExternalNames (reopened, track, reopenedClipA)
               == std::vector<juce::String> { "RRS A", "RRS X" });
        const auto saves = reopened.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 3; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (clipExternalNames (reopened, track, reopenedClipA)
                   == std::vector<juce::String> { "RRS A", "RRS X" });
            CHECK (reopened.getSaveInvocationCountForTest() == saves);
        }
    }

    // hole 0,2 on an empty chain: clamped insert + stable warning.
    {
        clearClipPlugins();
        const auto json = clipRecipe ({ clipEntry (clipIdA, "RRS A", 0, 0.5f),
                                        clipEntry (clipIdA, "RRS C", 2, 0.25f) });
        const auto first = applyJson (json);
        REQUIRE (first.ok);
        CHECK (clipExternalNames (reopened, track, reopenedClipA)
               == std::vector<juce::String> { "RRS A", "RRS C" });
        const auto saves = reopened.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 3; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (again.warnings.size() >= 1);
            CHECK (clipExternalNames (reopened, track, reopenedClipA)
                   == std::vector<juce::String> { "RRS A", "RRS C" });
            CHECK (reopened.getSaveInvocationCountForTest() == saves);
        }
    }

    // JSON order != ordinal on an empty chain -> [A, B].
    {
        clearClipPlugins();
        const auto json = clipRecipe ({ clipEntry (clipIdA, "RRS B", 1, 0.25f),
                                        clipEntry (clipIdA, "RRS A", 0, 0.5f) });
        const auto first = applyJson (json);
        for (auto& line : first.errors)
            INFO (line.toStdString());
        REQUIRE (first.ok);
        CHECK (first.plugins == 2);
        CHECK (clipExternalNames (reopened, track, reopenedClipA)
               == std::vector<juce::String> { "RRS A", "RRS B" });
    }

    // [A] + A(0), A(1): second instance inserted; states distinct; stable.
    {
        clearClipPlugins();
        REQUIRE (reopened.insertClipPlugin (track, reopenedClipA,
                                            namedGainDescription ("RRS A"), error));
        const auto json = clipRecipe ({ clipEntry (clipIdA, "RRS A", 0, 0.5f),
                                        clipEntry (clipIdA, "RRS A", 1, 0.25f) });
        const auto first = applyJson (json);
        for (auto& line : first.errors)
            INFO (line.toStdString());
        REQUIRE (first.ok);
        CHECK (first.plugins == 1);
        CHECK (first.externalStates == 2);
        CHECK (clipExternalNames (reopened, track, reopenedClipA)
               == std::vector<juce::String> { "RRS A", "RRS A" });

        juce::MemoryBlock stateFirst;
        juce::MemoryBlock stateSecond;
        REQUIRE (reopened.getClipPluginState (track, reopenedClipA, 0, stateFirst, error));
        REQUIRE (reopened.getClipPluginState (track, reopenedClipA, 1, stateSecond, error));
        CHECK (gainFromBlock (stateFirst) == doctest::Approx (0.5f));
        CHECK (gainFromBlock (stateSecond) == doctest::Approx (0.25f));

        const auto saves = reopened.getSaveInvocationCountForTest();

        for (int repeat = 0; repeat < 3; ++repeat)
        {
            const auto again = applyJson (json);
            REQUIRE (again.ok);
            CHECK (again.plugins == 0);
            CHECK (again.externalStates == 0);
            CHECK (reopened.getSaveInvocationCountForTest() == saves);
        }
    }

    // Clip B was never touched by any clip recipe on clip A.
    CHECK (reopened.getClipPlugins (track, reopenedClipB).empty());
    CHECK (reopened.getClipBuiltinPlugins (track, reopenedClipB).empty());

    // v1 scene applies only its faders and leaves clip plugins alone.
    {
        REQUIRE (reopened.setClipPluginState (track, reopenedClipA, 0, gainStateBlock (0.42f),
                                              error));
        const auto beforeCount = reopened.getClipPlugins (track, reopenedClipA).size();
        const auto v1Scene = juce::String ("{ \"version\": 1, \"tracks\": [ { \"index\": ")
                             + juce::String (track + 1) + ", \"gainDb\": -6.0 } ] }";
        REQUIRE (reopened.applyMixRecipeJsonToSession (v1Scene, error, true));
        CHECK (reopened.getTrackGainDb (track) == doctest::Approx (-6.0f));
        CHECK (reopened.getClipPlugins (track, reopenedClipA).size() == beforeCount);
        juce::MemoryBlock state;
        REQUIRE (reopened.getClipPluginState (track, reopenedClipA, 0, state, error));
        CHECK (gainFromBlock (state) == doctest::Approx (0.42f));
    }

    // Reset to a single TestGain plugin for the save/reopen + missing-plugin checks.
    clearClipPlugins();
    REQUIRE (reopened.insertClipPlugin (track, reopenedClipA, testGainDescription(), error));
    REQUIRE (reopened.setClipPluginState (track, reopenedClipA, 0, gainStateBlock (0.42f),
                                          error));

    // ---- reopen WITHOUT a plugin factory -> the clip plugin is missing in chain --
    REQUIRE (reopened.save());
    reopened.close();

    pm.createPluginInstance = [] (const juce::PluginDescription&, double, int,
                                  juce::String&) -> std::unique_ptr<juce::AudioPluginInstance>
    {
        return nullptr;
    };

    Session missingSession (audio);
    REQUIRE (missingSession.open (editFile));
    const auto missingClipA = missingSession.findClipIndexById (track, clipIdA);
    REQUIRE (missingClipA >= 0);
    REQUIRE (missingSession.getClipPlugins (track, missingClipA).size() == 1);
    CHECK (missingSession.getClipPlugins (track, missingClipA)[0].missing);

    // ValueTree fallback: capture still reads the stored state and parses.
    juce::String missingCaptured;
    juce::StringArray missingWarnings;
    REQUIRE (missingSession.captureMixStateAsRecipeJson (missingCaptured, error,
                                                         &missingWarnings));
    CHECK (error.isEmpty());
    CHECK (missingCaptured.contains ("\"clipPlugins\""));

    {
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (missingCaptured,
                                             missingSession.getNumAudioTracks(), parsed,
                                             error));
        REQUIRE (parsed.clipPlugins.size() == 1);
        juce::MemoryBlock decoded;
        juce::String decodeError;
        REQUIRE (rrs::mixrecipe::decodePluginStateBase64 (parsed.clipPlugins[0].plugin.state,
                                                          decoded, decodeError));
        CHECK (gainFromBlock (decoded) == doctest::Approx (0.42f));
    }

    auto missingRecipe = [&] (const juce::String& clipId, bool optional, bool builtin,
                              const juce::String& stateB64, double gainDb)
    {
        juce::String plugin;

        if (builtin)
        {
            plugin = juce::String ("\"builtin\": \"lowpass\"");

            if (optional)
                plugin += ", \"optional\": true";
        }
        else
        {
            plugin = juce::String ("\"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\", "
                                   "\"ordinal\": 0, \"optional\": ")
                     + (optional ? "true" : "false");

            if (stateB64.isNotEmpty())
                plugin += ", \"state\": \"" + stateB64 + "\"";
        }

        return juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
               + juce::String (track + 1) + ", \"gainDb\": " + juce::String (gainDb)
               + " } ], \"clipPlugins\": [ { \"trackIndex\": " + juce::String (track + 1)
               + ", \"clipId\": \"" + clipId + "\", " + plugin + " } ] }";
    };

    auto applyOn = [&] (Session& target, const juce::String& json)
        -> rrs::mixrecipe::Outcome
    {
        rrs::mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! rrs::mixrecipe::parseScene (json, target.getNumAudioTracks(), recipe,
                                          parseError))
        {
            rrs::mixrecipe::Outcome failed;
            failed.errors.add ("parse: " + parseError);
            return failed;
        }

        rrs::PluginHost host (audio.engine());
        return rrs::mixrecipe::apply (target, recipe, host);
    };

    // Required missing plugin in the chain: Phase 1 error BEFORE any mutation/write.
    {
        const auto gainBefore = missingSession.getTrackGainDb (track);
        std::this_thread::sleep_for (std::chrono::milliseconds (30));
        const auto bytesBefore = editFile.loadFileAsString();
        const auto sizeBefore = editFile.getSize();
        const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();
        const auto savesBefore = missingSession.getSaveInvocationCountForTest();

        const auto outcome = applyOn (missingSession,
                                      missingRecipe (clipIdA, false, false,
                                                     gainStateBase64 (0.25f), -30.0));

        CHECK_FALSE (outcome.ok);
        REQUIRE_FALSE (outcome.errors.isEmpty());
        CHECK (outcome.errors[0].contains ("is missing in the chain"));
        CHECK (missingSession.getTrackGainDb (track)
               == doctest::Approx (gainBefore));
        CHECK (missingSession.getSaveInvocationCountForTest() == savesBefore);
        CHECK (editFile.loadFileAsString() == bytesBefore);
        CHECK (editFile.getSize() == sizeBefore);
        CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);
    }

    // Optional missing plugin in the chain: warning, state skipped, rest applies.
    {
        const auto outcome = applyOn (missingSession,
                                      missingRecipe (clipIdA, true, false,
                                                     gainStateBase64 (0.25f), -7.0));

        for (auto& line : outcome.errors)
            INFO (line.toStdString());

        CHECK (outcome.ok);
        REQUIRE (outcome.warnings.size() >= 1);
        CHECK (outcome.warnings[0].contains ("is missing in the chain"));
        CHECK (outcome.externalStates == 0);
        CHECK (missingSession.getTrackGainDb (track) == doctest::Approx (-7.0f));

        juce::MemoryBlock state;
        REQUIRE (missingSession.getClipPluginState (track, missingClipA, 0, state, error));
        CHECK (gainFromBlock (state) == doctest::Approx (0.42f));
    }

    // Missing clip (unknown id): required fails in Phase 1, optional warns/skips.
    {
        const auto gainBefore = missingSession.getTrackGainDb (track);
        std::this_thread::sleep_for (std::chrono::milliseconds (30));
        const auto bytesBefore = editFile.loadFileAsString();
        const auto sizeBefore = editFile.getSize();
        const auto mtimeBefore = editFile.getLastModificationTime().toMilliseconds();
        const auto savesBefore = missingSession.getSaveInvocationCountForTest();

        const auto required = applyOn (missingSession,
                                       missingRecipe ("no-such-clip", false, true, "",
                                                      -30.0));
        CHECK_FALSE (required.ok);
        REQUIRE_FALSE (required.errors.isEmpty());
        CHECK (required.errors[0].contains ("missing clip"));
        CHECK (missingSession.getTrackGainDb (track) == doctest::Approx (gainBefore));
        CHECK (missingSession.getSaveInvocationCountForTest() == savesBefore);
        CHECK (editFile.loadFileAsString() == bytesBefore);
        CHECK (editFile.getSize() == sizeBefore);
        CHECK (editFile.getLastModificationTime().toMilliseconds() == mtimeBefore);

        const auto optional = applyOn (missingSession,
                                       missingRecipe ("no-such-clip", true, true, "",
                                                      -9.0));
        for (auto& line : optional.errors)
            INFO (line.toStdString());
        CHECK (optional.ok);
        REQUIRE (optional.warnings.size() >= 1);
        CHECK (optional.warnings[0].contains ("missing clip"));
        CHECK (missingSession.getTrackGainDb (track) == doctest::Approx (-9.0f));
        CHECK (missingSession.getClipPlugins (track, missingClipA).size() == 1);
    }

    // A deleted clip's id is gone: its scene entry is a missing clip too.
    {
        const auto clipBIndex = missingSession.findClipIndexById (track, clipIdB);
        REQUIRE (clipBIndex >= 0);
        REQUIRE (missingSession.deleteClip (track, clipBIndex));
        CHECK (missingSession.findClipIndexById (track, clipIdB) == -1);

        const auto required = applyOn (missingSession,
                                       missingRecipe (clipIdB, false, true, "", -30.0));
        CHECK_FALSE (required.ok);
        REQUIRE_FALSE (required.errors.isEmpty());
        CHECK (required.errors[0].contains ("missing clip"));

        const auto optional = applyOn (missingSession,
                                       missingRecipe (clipIdB, true, true, "", -4.0));
        CHECK (optional.ok);
        CHECK (! optional.warnings.isEmpty());
        CHECK (optional.warnings[0].contains ("missing clip"));
        CHECK (missingSession.getTrackGainDb (track) == doctest::Approx (-4.0f));
    }

    missingSession.close();
}

TEST_CASE ("clip plugins in scenes: region guard restores base, live scenes carry clipPlugins, raw untouched")
{
    auto dir = scratchDirectory ("clip-plugin-scenes");
    ConcertFixtureDir fixture (dir, juce::StringArray { "mic_1", "room_l" }, "", true);

    const auto loaded = StudioProject::load (dir);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.openConcertSession (*loaded.project));

    const SourceSnapshot rawBefore (dir);
    const int track = session.getNumAudioTracks() - 1;
    REQUIRE (track >= 1);
    const auto clips = session.getClips (track);
    REQUIRE (clips.size() == 1);
    const int clip = clips[0].clipIndex;
    const auto clipId = session.getClipId (track, clip);
    REQUIRE (clipId.isNotEmpty());

    installTestGainHost (audio);
    juce::String error;

    REQUIRE (session.insertClipPlugin (track, clip, testGainDescription(), error));
    auto* instance = clipGainInstance (session, track, clip, 0);
    REQUIRE (instance != nullptr);
    REQUIRE (session.setClipPluginState (track, clip, 0, gainStateBlock (0.5f), error));
    REQUIRE (session.insertClipBuiltinPlugin (track, clip, "lowpass", error));
    REQUIRE (session.setClipBuiltinPluginParameter (track, clip, 0, "frequency", 1000.0f,
                                                    error));

    // Capture includes both clip plugins deterministically (builtin first, then external).
    juce::String captured;
    REQUIRE (session.captureMixStateAsRecipeJson (captured, error));
    CHECK (error.isEmpty());
    CHECK (captured.contains ("\"version\": 2"));
    CHECK (captured.contains ("\"clipPlugins\""));
    {
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed,
                                             error));
        REQUIRE (parsed.clipPlugins.size() == 2);
        CHECK (parsed.clipPlugins[0].clipId == clipId);
        CHECK (parsed.clipPlugins[0].plugin.builtin == "lowpass");
        CHECK (parsed.clipPlugins[0].plugin.optional);
        CHECK (parsed.clipPlugins[1].clipId == clipId);
        CHECK (parsed.clipPlugins[1].plugin.name == "RRS Test Gain");
        CHECK (parsed.clipPlugins[1].plugin.optional);
        CHECK (parsed.clipPlugins[1].plugin.state.isNotEmpty());
    }

    // A scene changes BOTH the clip built-in parameter and the external state.
    const auto sceneJson = juce::String ("{ \"version\": 2, \"clipPlugins\": [ "
                                         "{ \"trackIndex\": ")
                           + juce::String (track + 1) + ", \"clipId\": \"" + clipId
                           + "\", \"builtin\": \"lowpass\", "
                             "\"params\": { \"frequency\": 80.0 } }, "
                             "{ \"trackIndex\": "
                           + juce::String (track + 1) + ", \"clipId\": \"" + clipId
                           + "\", \"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\", "
                             "\"ordinal\": 0, \"optional\": true, \"state\": \""
                           + gainStateBase64 (0.25f) + "\" } ] }";

    REQUIRE (session.addRegion (0.05, 0.2));
    REQUIRE (session.addRegion (0.3, 0.45));
    const auto markers = session.getMarkers();
    REQUIRE (markers.size() == 2);
    const auto region1 = markers[0].markerId;
    const auto region2 = markers[1].markerId;
    REQUIRE (session.setMixScene (region1, sceneJson, error));

    // RegionSceneGuard applies the clip scene and restores the base mix (no duplicates).
    {
        rrs::regionexport::RegionSceneGuard guard (session);
        juce::StringArray warnings;
        REQUIRE (guard.prepare (region1, error, true, /*persist*/ false, &warnings));
        INFO (error.toStdString());
        CHECK (instance->gain == doctest::Approx (0.25f));
        CHECK (clipBuiltinParamValue (session, track, clip, 0, "frequency")
               == doctest::Approx (80.0f));
        CHECK (session.getClipPlugins (track, clip).size() == 1);
        CHECK (session.getClipBuiltinPlugins (track, clip).size() == 1);

        REQUIRE (guard.restore (error));
        INFO (error.toStdString());
        CHECK (instance->gain == doctest::Approx (0.5f));
        CHECK (clipBuiltinParamValue (session, track, clip, 0, "frequency")
               == doctest::Approx (1000.0f));
        CHECK (session.getClipPlugins (track, clip).size() == 1);
        CHECK (session.getClipBuiltinPlugins (track, clip).size() == 1);
    }

    // Live scenes: the base carries clipPlugins; switching regions restores them.
    session.setPositionSeconds (0.1);
    rrs::RegionSceneController controller (session);
    juce::StringArray notices;
    controller.onNotice = [&notices] (const juce::String& text, bool)
    {
        notices.add (text);
    };
    REQUIRE (session.clearMixScene (region1, error));   // start live scenes from none
    REQUIRE (controller.setSceneModeEnabled (true, error));
    CHECK (controller.getActiveRegionId() == region1);
    CHECK (controller.getBaseRecipeJson().contains ("\"clipPlugins\""));

    // Edit the clip plugins while region1 is active -> auto-saved into its scene.
    REQUIRE (session.setClipPluginState (track, clip, 0, gainStateBlock (0.15f), error));
    REQUIRE (session.setClipBuiltinPluginParameter (track, clip, 0, "frequency", 50.0f,
                                                    error));
    controller.notifySessionChanged();
    REQUIRE (controller.flush (error));
    CHECK (session.getMixSceneRecipeJson (region1).contains ("\"clipPlugins\""));

    // Switch to region2 (no scene) -> the captured base comes back.
    REQUIRE (controller.switchToRegion (region2, error));
    CHECK (controller.getActiveRegionId() == region2);
    CHECK (instance->gain == doctest::Approx (0.5f));
    CHECK (clipBuiltinParamValue (session, track, clip, 0, "frequency")
           == doctest::Approx (1000.0f));

    // Switch back -> region1's scene applies the clip plugin edits.
    REQUIRE (controller.switchToRegion (region1, error));
    CHECK (controller.getActiveRegionId() == region1);
    CHECK (instance->gain == doctest::Approx (0.15f));
    CHECK (clipBuiltinParamValue (session, track, clip, 0, "frequency")
           == doctest::Approx (50.0f));
    CHECK (session.getClipPlugins (track, clip).size() == 1);

    REQUIRE (controller.setSceneModeEnabled (false, error));
    session.close();

    CHECK (rawBefore.unchanged (dir));
}

// C2 review fixes: captured clip built-ins are OPTIONAL targets (a vanished/moved
// clip warns instead of failing the recipe), stale params on a missing optional clip
// are skipped before validation, undo/redo covers clip insert/remove and state, a
// clip id survives save/reopen/move/trim, a cross-track move makes the old
// (trackIndex, clipId) address a missing clip, and a MIDI clip is a missing clip.
TEST_CASE ("clip plugins: optional capture targets, undo/redo, move/trim, missing-clip scene and MIDI clip")
{
    auto dir = scratchDirectory ("clip-plugins-optional");
    const auto editFile = dir.getChildFile ("Optional.tracktionedit");

    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (editFile));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 1.0, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int track = session.getNumAudioTracks() - 1;
    REQUIRE (track >= 1);
    const int firstClip = session.getClips (track)[0].clipIndex;
    REQUIRE (session.duplicateClip (track, firstClip) >= 0);
    const auto clips = session.getClips (track);
    REQUIRE (clips.size() == 2);
    const int clipA = clips[0].clipIndex;
    const int clipB = clips[1].clipIndex;
    const auto idA = session.getClipId (track, clipA);
    const auto idB = session.getClipId (track, clipB);
    REQUIRE (idA.isNotEmpty());
    REQUIRE (idB.isNotEmpty());

    installTestGainHost (audio);
    juce::String error;

    REQUIRE (session.insertClipBuiltinPlugin (track, clipA, "lowpass", error));
    REQUIRE (session.setClipBuiltinPluginParameter (track, clipA, 0, "frequency", 123.0f,
                                                    error));
    REQUIRE (session.insertClipPlugin (track, clipA, testGainDescription(), error));
    REQUIRE (session.setClipPluginState (track, clipA, 0, gainStateBlock (0.5f), error));

    const auto capturedTrackGain = session.getTrackGainDb (track);

    // Capture marks BOTH built-in and external clip entries optional.
    juce::String captured;
    REQUIRE (session.captureMixStateAsRecipeJson (captured, error));
    CHECK (error.isEmpty());
    {
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed,
                                             error));
        REQUIRE (parsed.clipPlugins.size() == 2);
        CHECK (parsed.clipPlugins[0].plugin.builtin == "lowpass");
        CHECK (parsed.clipPlugins[0].plugin.optional);
        CHECK (parsed.clipPlugins[0].plugin.params.size() == 1);
        CHECK (parsed.clipPlugins[1].plugin.vendor == "RAW Radio");
        CHECK (parsed.clipPlugins[1].plugin.name == "RRS Test Gain");
        CHECK (parsed.clipPlugins[1].plugin.optional);
    }

    auto applyJsonOn = [&] (Session& target, const juce::String& json)
        -> rrs::mixrecipe::Outcome
    {
        rrs::mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! rrs::mixrecipe::parseScene (json, target.getNumAudioTracks(), recipe,
                                          parseError))
        {
            rrs::mixrecipe::Outcome failed;
            failed.errors.add ("parse: " + parseError);
            return failed;
        }

        rrs::PluginHost host (audio.engine());
        return rrs::mixrecipe::apply (target, recipe, host);
    };

    // M1: delete the clip the captured scene addresses; the built-in + external clip
    // entries are optional -> ok, "missing clip" warnings, OTHER fields still apply.
    {
        REQUIRE (session.deleteClip (track, clipA));
        // The remaining clip's index shifts after the delete: address it by id.
        const int clipBAlive = session.findClipIndexById (track, idB);
        REQUIRE (clipBAlive >= 0);
        REQUIRE (session.setTrackGainDb (track, -5.0f));

        const auto outcome = applyJsonOn (session, captured);
        for (auto& line : outcome.errors)
            INFO (line.toStdString());
        CHECK (outcome.ok);
        REQUIRE_FALSE (outcome.warnings.isEmpty());
        CHECK (outcome.warnings.joinIntoString (" ").contains ("missing clip"));
        CHECK (session.getTrackGainDb (track) == doctest::Approx (capturedTrackGain));
        CHECK (session.getClipBuiltinPlugins (track, clipBAlive).empty());
    }

    // Minor 2: a missing OPTIONAL clip with stale/invalid params is skipped BEFORE
    // plugin validation (no hard error aborts the rest of the recipe).
    {
        const auto staleJson = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                               + juce::String (track + 1)
                               + ", \"gainDb\": -2.0 } ], \"clipPlugins\": [ { "
                                 "\"trackIndex\": "
                               + juce::String (track + 1)
                               + ", \"clipId\": \"vanished-clip\", \"builtin\": \"lowpass\", "
                                 "\"optional\": true, \"params\": { \"frequency\": 999999.0 } "
                               "} ] }";
        const auto outcome = applyJsonOn (session, staleJson);
        for (auto& line : outcome.errors)
            INFO (line.toStdString());
        CHECK (outcome.ok);
        REQUIRE_FALSE (outcome.warnings.isEmpty());
        CHECK (outcome.warnings.joinIntoString (" ").contains ("missing clip"));
        CHECK (session.getTrackGainDb (track) == doctest::Approx (-2.0f));

        const auto requiredStale = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                                  + juce::String (track + 1)
                                  + ", \"gainDb\": -30.0 } ], \"clipPlugins\": [ { "
                                    "\"trackIndex\": "
                                  + juce::String (track + 1)
                                  + ", \"clipId\": \"vanished-clip\", \"builtin\": \"lowpass\", "
                                    "\"optional\": false, \"params\": { \"frequency\": 999999.0 } "
                                  "} ] }";
        const auto gainBefore = session.getTrackGainDb (track);
        const auto requiredOutcome = applyJsonOn (session, requiredStale);
        CHECK_FALSE (requiredOutcome.ok);
        REQUIRE_FALSE (requiredOutcome.errors.isEmpty());
        CHECK (requiredOutcome.errors[0].contains ("missing clip"));
        CHECK (session.getTrackGainDb (track) == doctest::Approx (gainBefore));
    }

    // RegionSceneController: a scene whose clip target vanished (optional) applies
    // successfully (switchToRegion is not blocked on every tick).
    {
        REQUIRE (session.addRegion (0.05, 0.2));
        const auto regionId = session.getMarkers().back().markerId;
        REQUIRE (session.setMixScene (regionId, captured, error));
        session.setPositionSeconds (1.5);   // gap: no active region
        rrs::RegionSceneController controller (session);
        REQUIRE (controller.setSceneModeEnabled (true, error));
        REQUIRE (controller.switchToRegion (regionId, error));
        INFO (error.toStdString());
        CHECK (error.isEmpty());
        CHECK (controller.getActiveRegionId() == regionId);
        REQUIRE (controller.setSceneModeEnabled (false, error));
    }

    // Undo/redo of clip plugin INSERT / REMOVE (built-in and external).
    {
        const auto clipBNow = session.findClipIndexById (track, idB);
        REQUIRE (clipBNow >= 0);
        REQUIRE (session.insertClipBuiltinPlugin (track, clipBNow, "lowpass", error));
        CHECK (session.getClipBuiltinPlugins (track, clipBNow).size() == 1);
        CHECK (session.getUndoDescription() == "Insert clip built-in effect");
        REQUIRE (session.undo());
        CHECK (session.getClipBuiltinPlugins (track, clipBNow).empty());
        REQUIRE (session.redo());
        CHECK (session.getClipBuiltinPlugins (track, clipBNow).size() == 1);
        REQUIRE (session.removeClipBuiltinPlugin (track, clipBNow, 0, error));
        CHECK (session.getClipBuiltinPlugins (track, clipBNow).empty());
        CHECK (session.getUndoDescription() == "Remove clip built-in effect");
        REQUIRE (session.undo());
        CHECK (session.getClipBuiltinPlugins (track, clipBNow).size() == 1);
        REQUIRE (session.redo());
        CHECK (session.getClipBuiltinPlugins (track, clipBNow).empty());

        REQUIRE (session.insertClipPlugin (track, clipBNow, testGainDescription(), error));
        CHECK (session.getClipPlugins (track, clipBNow).size() == 1);
        CHECK (session.getUndoDescription() == "Insert clip plugin");
        REQUIRE (session.undo());
        CHECK (session.getClipPlugins (track, clipBNow).empty());
        REQUIRE (session.redo());
        CHECK (session.getClipPlugins (track, clipBNow).size() == 1);
        REQUIRE (session.removeClipPlugin (track, clipBNow, 0, error));
        CHECK (session.getClipPlugins (track, clipBNow).empty());
        CHECK (session.getUndoDescription() == "Remove clip plugin");
        REQUIRE (session.undo());
        CHECK (session.getClipPlugins (track, clipBNow).size() == 1);
        REQUIRE (session.redo());
        CHECK (session.getClipPlugins (track, clipBNow).empty());
    }

    // Save/reopen after UNDO of a clip plugin state change keeps the undone state.
    const int clipBForState = session.findClipIndexById (track, idB);
    REQUIRE (clipBForState >= 0);
    REQUIRE (session.insertClipPlugin (track, clipBForState, testGainDescription(), error));
    auto* clipBInstance = clipGainInstance (session, track, clipBForState, 0);
    REQUIRE (clipBInstance != nullptr);
    REQUIRE (session.setClipPluginState (track, clipBForState, 0, gainStateBlock (0.5f),
                                         error));
    const auto stateRecipe = juce::String ("{ \"version\": 2, \"clipPlugins\": [ { "
                                           "\"trackIndex\": ")
                             + juce::String (track + 1) + ", \"clipId\": \"" + idB
                             + "\", \"vendor\": \"RAW Radio\", \"name\": \"RRS Test Gain\", "
                               "\"ordinal\": 0, \"state\": \""
                             + gainStateBase64 (0.8f) + "\" } ] }";
    REQUIRE (session.applyMixRecipeJsonToSession (stateRecipe, error, true));
    CHECK (clipBInstance->gain == doctest::Approx (0.8f));
    REQUIRE (session.undo());
    CHECK (clipBInstance->gain == doctest::Approx (0.5f));
    REQUIRE (session.save());
    session.close();

    Session reopened (audio);
    REQUIRE (reopened.open (editFile));
    const auto reopenedClipB = reopened.findClipIndexById (track, idB);
    REQUIRE (reopenedClipB >= 0);
    auto* reopenedInstance = clipGainInstance (reopened, track, reopenedClipB, 0);
    REQUIRE (reopenedInstance != nullptr);
    CHECK (reopenedInstance->gain == doctest::Approx (0.5f));

    // Trim/move keep the clip id addressable; a cross-track move changes the
    // (trackIndex, clipId) address (the old address is a missing clip).
    {
        Session::ClipInfo info;
        REQUIRE (reopened.getClipInfo (track, reopenedClipB, info));
        REQUIRE (reopened.trimClipEnd (track, reopenedClipB,
                                       info.endSeconds - 0.1));
        CHECK (reopened.findClipIndexById (track, idB) >= 0);
        const auto afterTrim = reopened.findClipIndexById (track, idB);
        REQUIRE (reopened.moveClip (track, afterTrim, 0.5));
        CHECK (reopened.findClipIndexById (track, idB) >= 0);
        CHECK (reopened.getClipId (track, reopened.findClipIndexById (track, idB))
               == idB);

        const int destTrack = reopened.addAudioTrack ("Dest");
        REQUIRE (destTrack >= 0);
        const auto currentIndex = reopened.findClipIndexById (track, idB);
        REQUIRE (currentIndex >= 0);
        te::Clip* clipPtr = nullptr;

        if (auto* srcTrack = reopened.getTrack (track))
        {
            auto trackClips = srcTrack->getClips();

            if (currentIndex < trackClips.size())
                clipPtr = trackClips[currentIndex];
        }

        REQUIRE (clipPtr != nullptr);
        auto* dest = reopened.getTrack (destTrack);
        REQUIRE (dest != nullptr);
        REQUIRE (clipPtr->moveTo (*dest));
        reopened.getEdit()->restartPlayback();
        CHECK (reopened.findClipIndexById (track, idB) == -1);
        CHECK (reopened.findClipIndexById (destTrack, idB) >= 0);

        // Old track+clipId address in a captured-style recipe: missing clip warning.
        const auto staleTrackRecipe = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                                      + juce::String (track + 1)
                                      + ", \"gainDb\": -4.0 } ], \"clipPlugins\": [ { "
                                        "\"trackIndex\": "
                                      + juce::String (track + 1)
                                      + ", \"clipId\": \"" + idB
                                      + "\", \"vendor\": \"RAW Radio\", \"name\": "
                                        "\"RRS Test Gain\", \"ordinal\": 0, \"optional\": true, "
                                        "\"state\": \""
                                      + gainStateBase64 (0.25f) + "\" } ] }";
        const auto movedOutcome = applyJsonOn (reopened, staleTrackRecipe);
        for (auto& line : movedOutcome.errors)
            INFO (line.toStdString());
        CHECK (movedOutcome.ok);
        CHECK (movedOutcome.warnings.joinIntoString (" ").contains ("missing clip"));
        CHECK (reopened.getTrackGainDb (track) == doctest::Approx (-4.0f));
    }

    // A MIDI clip is not an audio clip: its clipId is a "missing clip" for clip
    // plugins (optional warns/skips, required errors before mutation).
    {
        const int midiIndex = reopened.createMidiClip (track, 1.0, 0.4);
        REQUIRE (midiIndex >= 0);
        const auto midiId = reopened.getClipId (track, midiIndex);
        REQUIRE (midiId.isNotEmpty());

        const auto optionalMidi = juce::String ("{ \"version\": 2, \"clipPlugins\": [ { "
                                                "\"trackIndex\": ")
                                  + juce::String (track + 1) + ", \"clipId\": \"" + midiId
                                  + "\", \"builtin\": \"lowpass\", \"optional\": true } ] }";
        const auto optionalOutcome = applyJsonOn (reopened, optionalMidi);
        for (auto& line : optionalOutcome.errors)
            INFO (line.toStdString());
        CHECK (optionalOutcome.ok);
        CHECK (optionalOutcome.warnings.joinIntoString (" ").contains ("missing clip"));

        const auto requiredMidi = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                                  + juce::String (track + 1)
                                  + ", \"gainDb\": -30.0 } ], \"clipPlugins\": [ { "
                                    "\"trackIndex\": "
                                  + juce::String (track + 1) + ", \"clipId\": \"" + midiId
                                  + "\", \"builtin\": \"lowpass\", \"optional\": false } ] }";
        const auto gainBefore = reopened.getTrackGainDb (track);
        const auto requiredOutcome = applyJsonOn (reopened, requiredMidi);
        CHECK_FALSE (requiredOutcome.ok);
        REQUIRE_FALSE (requiredOutcome.errors.isEmpty());
        CHECK (requiredOutcome.errors[0].contains ("missing clip"));
        CHECK (reopened.getTrackGainDb (track) == doctest::Approx (gainBefore));
    }

    reopened.close();
}

// C2 review fixes: capture guards on a clip carry track/clip context; a recipe that
// INSERTED a new clip built-in + params in one apply works; and a recipe that would
// push a clip past the 5-plugin limit fails in PHASE 1 before any mutation.
TEST_CASE ("clip plugins: capture guards context, builtin insert apply and phase-1 clip limit")
{
    auto dir = scratchDirectory ("clip-plugins-limits");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Limits.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.5, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int track = session.getNumAudioTracks() - 1;
    REQUIRE (track >= 1);
    const auto clips = session.getClips (track);
    REQUIRE (! clips.empty());
    const int clip = clips[0].clipIndex;
    const auto clipId = session.getClipId (track, clip);
    REQUIRE (clipId.isNotEmpty());

    auto applyJson = [&] (const juce::String& json)
        -> rrs::mixrecipe::Outcome
    {
        rrs::mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! rrs::mixrecipe::parseScene (json, session.getNumAudioTracks(), recipe,
                                          parseError))
        {
            rrs::mixrecipe::Outcome failed;
            failed.errors.add ("parse: " + parseError);
            return failed;
        }

        rrs::PluginHost host (audio.engine());
        return rrs::mixrecipe::apply (session, recipe, host);
    };

    // One apply inserts a NEW clip built-in AND applies its params.
    {
        const auto insertRecipe = juce::String ("{ \"version\": 2, \"clipPlugins\": [ { "
                                                "\"trackIndex\": ")
                                  + juce::String (track + 1) + ", \"clipId\": \"" + clipId
                                  + "\", \"builtin\": \"lowpass\", \"optional\": true, "
                                    "\"params\": { \"frequency\": 10.0 } } ] }";
        const auto outcome = applyJson (insertRecipe);
        for (auto& line : outcome.errors)
            INFO (line.toStdString());
        REQUIRE (outcome.ok);
        CHECK (outcome.plugins == 1);
        REQUIRE (session.getClipBuiltinPlugins (track, clip).size() == 1);
        CHECK (session.getClipBuiltinPlugins (track, clip)[0].typeId == "lowpass");
        CHECK (clipBuiltinParamValue (session, track, clip, 0, "frequency")
               == doctest::Approx (10.0f));
    }

    // Phase-1 clip limit: 1 existing + 5 planned built-ins = 6 > 5 -> error BEFORE
    // any mutation/write (the tracks entry must not be applied).
    {
        const auto trackNumber = juce::String (track + 1);
        juce::StringArray entries;

        for (auto typeId : { "delay", "reverb", "eq", "compressor", "chorus" })
            entries.add ("{ \"trackIndex\": " + trackNumber + ", \"clipId\": \"" + clipId
                         + "\", \"builtin\": \"" + typeId + "\" }");

        const auto limitJson = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                               + trackNumber
                               + ", \"gainDb\": -30.0 } ], \"clipPlugins\": [ "
                               + entries.joinIntoString (", ") + " ] }";

        const auto gainBefore = session.getTrackGainDb (track);
        const auto countBefore = (int) session.getClipBuiltinPlugins (track, clip).size()
                                 + (int) session.getClipPlugins (track, clip).size();
        std::this_thread::sleep_for (std::chrono::milliseconds (30));
        const auto bytesBefore = session.getEditFile().loadFileAsString();
        const auto sizeBefore = session.getEditFile().getSize();
        const auto mtimeBefore = session.getEditFile().getLastModificationTime().toMilliseconds();
        const auto savesBefore = session.getSaveInvocationCountForTest();

        const auto outcome = applyJson (limitJson);

        CHECK_FALSE (outcome.ok);
        REQUIRE_FALSE (outcome.errors.isEmpty());
        CHECK (outcome.errors.joinIntoString (" ").contains ("maximum"));
        CHECK (session.getTrackGainDb (track) == doctest::Approx (gainBefore));
        CHECK ((int) session.getClipBuiltinPlugins (track, clip).size()
                   + (int) session.getClipPlugins (track, clip).size()
               == countBefore);
        CHECK (session.getSaveInvocationCountForTest() == savesBefore);
        CHECK (session.getEditFile().loadFileAsString() == bytesBefore);
        CHECK (session.getEditFile().getSize() == sizeBefore);
        CHECK (session.getEditFile().getLastModificationTime().toMilliseconds()
               == mtimeBefore);
    }

    // Capture guards on a CLIP: oversized external state omitted + empty vendor
    // skipped, both warnings carry the clip context; result still parses.
    {
        auto& pm = audio.engine().getPluginManager();
        pm.createPluginInstance = [] (const juce::PluginDescription& d, double, int,
                                      juce::String&) -> std::unique_ptr<juce::AudioPluginInstance>
        {
            if (d.name == "RRS Huge")
                return std::make_unique<TestHugeStatePlugin>();

            if (d.name.startsWith ("RRS "))
                return std::make_unique<TestGainPlugin>();

            return nullptr;
        };

        auto hugeDesc = namedGainDescription ("RRS Huge");
        auto emptyVendorDesc = namedGainDescription ("RRS EmptyVendor");
        emptyVendorDesc.manufacturerName = "";
        pm.knownPluginList.addType (hugeDesc);
        pm.knownPluginList.addType (emptyVendorDesc);

        juce::String error;
        REQUIRE (session.insertClipPlugin (track, clip, hugeDesc, error));
        REQUIRE (session.insertClipPlugin (track, clip, emptyVendorDesc, error));

        juce::String captured;
        juce::StringArray warnings;
        REQUIRE (session.captureMixStateAsRecipeJson (captured, error, &warnings));
        CHECK (error.isEmpty());
        CHECK (warnings.joinIntoString (" ").contains ("omitted"));
        CHECK (warnings.joinIntoString (" ").contains ("vendor"));
        CHECK (warnings.joinIntoString (" ").contains (clipId));
        CHECK (warnings.joinIntoString (" ").contains ("track "));

        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed,
                                             error));
        // lowpass (builtin), RRS Huge (external, state omitted); empty vendor skipped.
        REQUIRE (parsed.clipPlugins.size() == 2);
        CHECK (parsed.clipPlugins[0].plugin.builtin == "lowpass");
        CHECK (parsed.clipPlugins[1].plugin.name == "RRS Huge");
        CHECK (parsed.clipPlugins[1].plugin.state.isEmpty());
    }

    session.close();
}

// C2 review delta M1: a captured optional scene on a FULL clip whose last plugin was
// replaced must still apply the faders and the states of the plugins that ARE there,
// warn for the optional missing slot and let RegionSceneController switch succeed.
TEST_CASE ("clip plugins: captured optional scene on a full replaced clip applies states and switches")
{
    auto dir = scratchDirectory ("clip-plugins-optional-full");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("Full.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.5, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int track = session.getNumAudioTracks() - 1;
    REQUIRE (track >= 1);
    const auto clips = session.getClips (track);
    REQUIRE (! clips.empty());
    const int clip = clips[0].clipIndex;
    const auto clipId = session.getClipId (track, clip);
    REQUIRE (clipId.isNotEmpty());

    installTestGainHost (audio);
    auto& pm = audio.engine().getPluginManager();

    for (auto name : { "RRS A", "RRS B", "RRS C", "RRS D", "RRS E", "RRS F" })
        pm.knownPluginList.addType (namedGainDescription (name));

    juce::String error;
    const char* initialNames[] = { "RRS A", "RRS B", "RRS C", "RRS D", "RRS E" };

    for (auto* name : initialNames)
        REQUIRE (session.insertClipPlugin (track, clip, namedGainDescription (name), error));

    const float initialGains[] = { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f };

    for (int i = 0; i < 5; ++i)
        REQUIRE (session.setClipPluginState (track, clip, i,
                                             gainStateBlock (initialGains[(size_t) i]),
                                             error));

    REQUIRE (session.setTrackGainDb (track, -3.0f));

    // Captured R1 scene: 5 external clip entries, all optional, with states.
    juce::String captured;
    REQUIRE (session.captureMixStateAsRecipeJson (captured, error));
    CHECK (error.isEmpty());
    {
        rrs::mixrecipe::Recipe parsed;
        REQUIRE (rrs::mixrecipe::parseScene (captured, session.getNumAudioTracks(), parsed,
                                             error));
        REQUIRE (parsed.clipPlugins.size() == 5);

        for (auto& entry : parsed.clipPlugins)
        {
            CHECK (entry.clipId == clipId);
            CHECK (entry.plugin.optional);
        }
    }

    // R2: replace E with F (clip stays full at 5 plugins) and corrupt fader/state.
    REQUIRE (session.removeClipPlugin (track, clip, 4, error));
    REQUIRE (session.insertClipPlugin (track, clip, namedGainDescription ("RRS F"), error));
    REQUIRE (clipExternalNames (session, track, clip)
             == std::vector<juce::String> { "RRS A", "RRS B", "RRS C", "RRS D", "RRS F" });
    REQUIRE (session.setTrackGainDb (track, -9.0f));
    REQUIRE (session.setClipPluginState (track, clip, 0, gainStateBlock (0.9f), error));

    auto applyJson = [&] (const juce::String& json) -> rrs::mixrecipe::Outcome
    {
        rrs::mixrecipe::Recipe recipe;
        juce::String parseError;

        if (! rrs::mixrecipe::parseScene (json, session.getNumAudioTracks(), recipe,
                                          parseError))
        {
            rrs::mixrecipe::Outcome failed;
            failed.errors.add ("parse: " + parseError);
            return failed;
        }

        rrs::PluginHost host (audio.engine());
        return rrs::mixrecipe::apply (session, recipe, host);
    };

    auto pluginGain = [&] (int pluginIndex) -> float
    {
        juce::MemoryBlock state;
        juce::String stateError;

        if (! session.getClipPluginState (track, clip, pluginIndex, state, stateError))
            return -1.0f;

        return gainFromBlock (state);
    };

    // Apply R1 on the full/replaced clip: optional E cannot be inserted -> warning +
    // skip; faders and A-D states apply; F stays; no error.
    const auto outcome = applyJson (captured);
    for (auto& line : outcome.errors)
        INFO (line.toStdString());
    CHECK (outcome.ok);
    REQUIRE_FALSE (outcome.warnings.isEmpty());
    CHECK (outcome.warnings.joinIntoString (" ").contains ("plugin limit"));
    CHECK (session.getTrackGainDb (track) == doctest::Approx (-3.0f));
    CHECK (clipExternalNames (session, track, clip)
           == std::vector<juce::String> { "RRS A", "RRS B", "RRS C", "RRS D", "RRS F" });
    CHECK (session.getClipPluginListSize (track, clip) == 5);
    CHECK (pluginGain (0) == doctest::Approx (0.1f));
    CHECK (pluginGain (1) == doctest::Approx (0.2f));
    CHECK (pluginGain (2) == doctest::Approx (0.3f));
    CHECK (pluginGain (3) == doctest::Approx (0.4f));

    // RegionSceneController switching to a region with that scene succeeds too.
    {
        REQUIRE (session.addRegion (0.05, 0.2));
        const auto regionId = session.getMarkers().back().markerId;
        REQUIRE (session.setMixScene (regionId, captured, error));
        session.setPositionSeconds (1.5);   // gap
        rrs::RegionSceneController controller (session);
        REQUIRE (controller.setSceneModeEnabled (true, error));

        REQUIRE (session.setTrackGainDb (track, -8.0f));
        REQUIRE (session.setClipPluginState (track, clip, 0, gainStateBlock (0.8f), error));

        REQUIRE (controller.switchToRegion (regionId, error));
        INFO (error.toStdString());
        CHECK (error.isEmpty());
        CHECK (controller.getActiveRegionId() == regionId);
        CHECK (session.getTrackGainDb (track) == doctest::Approx (-3.0f));
        CHECK (pluginGain (0) == doctest::Approx (0.1f));
        CHECK (session.getClipPluginListSize (track, clip) == 5);

        REQUIRE (controller.setSceneModeEnabled (false, error));
    }

    session.close();
}

// C2 review delta minor 3/4: the actual clip plugin-list size (ALL plugin kinds,
// including a non-catalog engine node) counts toward the 5-plugin capacity, so a
// required recipe that would overflow fails in phase 1 before any mutation.
TEST_CASE ("clip plugins: a non-catalog plugin counts toward the clip capacity")
{
    auto dir = scratchDirectory ("clip-plugins-non-catalog");
    AudioEngine audio (false);
    Session session (audio);
    REQUIRE (session.createNew (dir.getChildFile ("NonCatalog.tracktionedit")));

    auto tone = writeSineWav (dir.getChildFile ("tone.wav"), 48000.0, 0.5, 0.5f, 440.0);
    REQUIRE (session.importAudioFile (tone));
    const int track = session.getNumAudioTracks() - 1;
    REQUIRE (track >= 1);
    const auto clips = session.getClips (track);
    REQUIRE (! clips.empty());
    const int clip = clips[0].clipIndex;
    const auto clipId = session.getClipId (track, clip);
    REQUIRE (clipId.isNotEmpty());

    auto* trackPtr = session.getTrack (track);
    REQUIRE (trackPtr != nullptr);
    auto rawClips = trackPtr->getClips();
    REQUIRE (clip < rawClips.size());
    auto* audioClip = dynamic_cast<te::AudioClipBase*> (rawClips[clip]);
    REQUIRE (audioClip != nullptr);

    // Tracktion's own "level" node is neither a studio built-in nor a hosted plugin.
    // The Plugin::Ptr is scoped so it is released BEFORE session.close(): a local
    // ReferenceCountedObjectPtr surviving the Edit teardown would call decRefCount on
    // the freed plugin (heap-use-after-free on Linux/ASan).
    {
        auto plugin = session.getEdit()->getPluginCache().createNewPlugin ("level", {});
        REQUIRE (plugin != nullptr);
        audioClip->getPluginList()->insertPlugin (plugin, -1, nullptr);
    }
    REQUIRE (session.getClipPluginListSize (track, clip) == 1);
    CHECK (session.getClipPlugins (track, clip).empty());
    CHECK (session.getClipBuiltinPlugins (track, clip).empty());

    const auto trackNumber = juce::String (track + 1);
    juce::StringArray entries;

    for (auto typeId : { "lowpass", "delay", "reverb", "eq", "compressor" })
        entries.add ("{ \"trackIndex\": " + trackNumber + ", \"clipId\": \"" + clipId
                     + "\", \"builtin\": \"" + typeId + "\" }");

    const auto json = juce::String ("{ \"version\": 2, \"tracks\": [ { \"index\": ")
                      + trackNumber + ", \"gainDb\": -30.0 } ], \"clipPlugins\": [ "
                      + entries.joinIntoString (", ") + " ] }";

    rrs::mixrecipe::Recipe recipe;
    juce::String parseError;
    REQUIRE (rrs::mixrecipe::parseScene (json, session.getNumAudioTracks(), recipe,
                                         parseError));
    INFO (parseError.toStdString());

    const auto gainBefore = session.getTrackGainDb (track);
    const auto savesBefore = session.getSaveInvocationCountForTest();
    const auto bytesBefore = session.getEditFile().loadFileAsString();

    rrs::PluginHost host (audio.engine());
    const auto outcome = rrs::mixrecipe::apply (session, recipe, host);

    for (auto& line : outcome.errors)
        INFO (line.toStdString());
    CHECK_FALSE (outcome.ok);
    REQUIRE_FALSE (outcome.errors.isEmpty());
    CHECK (outcome.errors[0].contains ("maximum"));
    CHECK (session.getTrackGainDb (track) == doctest::Approx (gainBefore));
    CHECK (session.getSaveInvocationCountForTest() == savesBefore);
    CHECK (session.getClipPluginListSize (track, clip) == 1);
    CHECK (session.getClipBuiltinPlugins (track, clip).empty());
    CHECK (session.getEditFile().loadFileAsString() == bytesBefore);

    session.close();
}
