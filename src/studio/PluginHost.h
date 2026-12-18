// raw-radio-studio — plugin hosting support (Epic 3, FR-MIX-4/6/7).
//
// Owns the *scan* side of plugin hosting: enumerating the formats JUCE was
// built with (VST3 always; LV2 opt-in; AU on macOS — never VST2, decision
// D24), scanning their default search paths, and exposing the resulting
// known-plugin list to the browser UI.
//
// Scanning is **out-of-process** (FR-MIX-7 / NFR-REL-3): Tracktion's
// `PluginManager` installs a `PluginScanHelpers::CustomScanner` on its
// `knownPluginList`, and JUCE's `PluginDirectoryScanner` drives it. For VST3
// and LADSPA each probe is performed by a child process, so a crashing or
// hung plugin cannot take the host down. This class only runs the scan on a
// background thread; it never touches the audio thread.
//
// Hosting itself is in-process (decision D23): inserting a plugin into a track
// is handled by `Session` (the plugin becomes part of the Edit and therefore
// serialises with the project).

#pragma once

#include <JuceHeader.h>

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <functional>

namespace rrs
{
    class PluginHost final : private juce::Thread
    {
    public:
        explicit PluginHost (tracktion::Engine&);
        ~PluginHost() override;

        //==============================================================================
        using CompletionCallback = std::function<void (int numFound, juce::String error)>;

        /** True while a scan is running. */
        bool isScanning() const noexcept            { return isThreadRunning(); }

        /** True once a scan ran to its natural end (not cancelled/timed out). The
            known-plugin list being non-empty is NOT the same thing after a partial
            timed-out scan. */
        bool hasCompletedScan() const noexcept       { return scanCompleted.load(); }

       #if RRS_STUDIO_TEST_HOOKS
        /** Tests cannot wait for a real system plugin scan; let them mark the flag the
            same way a natural scan completion would. Not compiled into shipping app. */
        void markScanCompletedForTest() noexcept
        {
            scanCompleted.store (true, std::memory_order_release);
        }
       #endif

        /** How many scans this host has STARTED (a no-op call while one is already
            running does not count). Diagnostic/test hook: a code path that must not
            scan (a mix recipe naming no plugin) is checked on this counter, not on
            time. */
        int getScanInvocationCount() const noexcept { return scanInvocationCount; }

        /** Overall scan progress in [0, 1], or -1 when no scan is running. */
        float getProgress() const noexcept          { return progress.load(); }

        /** The file/identifier currently being probed (for the status line). */
        juce::String getCurrentPluginName() const;

        /** Starts a scan of every hosted format's default search paths.
            `rescanExisting` also re-probes plugins already in the list.
            A no-op while a scan is already running. The callback fires on the
            message thread with the number of *newly* discovered plugins. */
        void startScan (bool rescanExisting, CompletionCallback = {});

        /** Asks a running scan to stop at the next file. Returns immediately;
            poll isScanning() for completion. */
        void cancelScan();

        //==============================================================================
        /** Which plugin kinds a browser list is for (Epic 3 effects + Epic 5
            instruments). */
        enum class PluginFilter
        {
            effectsOnly,        ///< Audio effects only (the effect insert chain).
            instrumentsOnly,    ///< Synths/samplers only (a MIDI track's instrument slot).
            all                 ///< Raw inventory.
        };

        /** The known plugins, optionally filtered by a case-insensitive search
            across name / manufacturer / format, sorted by name.

            The `filter` defaults to effects-only: the effect insert chain accepts
            audio effects only (see studio/PluginSelection.h). Pass
            `instrumentsOnly` for the MIDI instrument slot or `all` for a raw
            inventory. */
        juce::Array<juce::PluginDescription> getKnownPlugins (const juce::String& searchText = {},
                                                              PluginFilter filter = PluginFilter::effectsOnly) const;

        int getNumKnownPlugins() const;

        //==============================================================================
        /** True when the engine will scan in a child process (FR-MIX-7). */
        bool usesOutOfProcessScanning() const;

        /** The format names this build hosts (e.g. "VST3", "AudioUnit"). */
        juce::StringArray getHostedFormatNames() const;

    private:
        void run() override;

        tracktion::Engine& engine;

        std::atomic<float> progress { -1.0f };
        std::atomic<int> scanInvocationCount { 0 };
        std::atomic<bool> scanCompleted { false };
        bool rescan = false;
        CompletionCallback completion;
        mutable juce::CriticalSection nameLock;
        juce::String currentName;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginHost)
    };
}
