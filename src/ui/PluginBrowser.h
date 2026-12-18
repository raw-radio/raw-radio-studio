// raw-radio-studio — plugin browser (Epic 3, FR-MIX-4/6/7).
//
// A themed panel (shown as an in-window overlay by MainComponent) that lets the
// engineer scan for plugins, search the known-plugin list, insert a hosted
// plugin onto a track, and open/remove the plugins already on it. All actions
// are message-thread edits of the Edit; scanning runs out of process on a
// worker thread (PluginHost).
//
// UI-only; never touches the audio thread.

#pragma once

#include <JuceHeader.h>

#include <functional>

#include "studio/PluginHost.h"
#include "studio/Session.h"
#include "ui/BrandButton.h"
#include "ui/UiText.h"

namespace rrs
{
    class PluginBrowser final : public juce::Component,
                                private juce::ListBoxModel,
                                private juce::Timer
    {
    public:
        PluginBrowser (PluginHost&, Session&);
        ~PluginBrowser() override;

        /** Called when the panel's Close button is pressed. */
        std::function<void()> onClose;

        /** Supplies the timeline's currently-selected track index (or -1). When
            set, the Track combo follows the timeline selection on refresh()
            instead of defaulting to track 0. Set by MainComponent. */
        std::function<int()> selectedTrackProvider;

        /** Called when an instrument insert auto-created a new MIDI track, so the
            host can select it and show a clear status message (requirement: a
            notification when a new MIDI track is created). */
        std::function<void (int trackIndex)> onInstrumentTrackCreated;

        /** Points the Track combo at `trackIndex` (timeline selection sync).
            Out-of-range indices are ignored. */
        void setTargetTrack (int trackIndex);

        /** Engine track index the Track combo currently targets, or -1. */
        int getTargetTrackIndex() const;

        /** Re-reads the session (tracks/plugins) — call when the panel is shown. */
        void refresh();

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        //==============================================================================
        // Known-plugin list model.
        int getNumRows() override;
        void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool rowIsSelected) override;
        void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;

        void timerCallback() override;

        void refreshTrackList();
        void refreshKnownList();
        void refreshTrackPlugins();
        void refreshPresets();
        void updatePresetControls();
        void updateStatus();

        void insertSelected();
        void insertSelectedBuiltin();
        /** A one-off status line that survives the 5 Hz `updateStatus()` refresh (it is
            cleared by the next user action). */
        void setStatusNotice (const juce::String& text);
        void openSelectedTrackPlugin();
        void removeSelectedTrackPlugin();
        void savePresetClicked();
        void loadPresetClicked();

        int selectedTrackIndex() const;
        int selectedPluginIndex() const;

        PluginHost& host;
        Session& session;

        juce::ComboBox trackBox;
        /** Epic 5: Effects (insert chain) vs Instruments (MIDI track slot). */
        juce::ComboBox kindBox;
        juce::TextEditor search;
        juce::Label knownLabel;
        juce::ListBox knownList { "known", this };
        juce::Label trackPluginLabel;
        juce::ComboBox trackPluginBox;
        juce::Label statusLabel;

        // FR-MIX-6: user presets for the selected track plugin.
        juce::Label presetsLabel;
        juce::Label presetSelectLabel;
        juce::ComboBox presetBox;
        juce::Label presetNameLabel;
        juce::TextEditor presetName;

        // The engine's OWN effects: no binaries, always available (a mix can be built on
        // a machine with nothing installed). Insert only - parameters are authored by a
        // mix recipe (`--apply-mix`), v1 has no parameter editor here.
        juce::Label builtinLabel;
        juce::ComboBox builtinBox;
        BrandButton insertBuiltinButton { tr (TextKey::Plugin_InsertBuiltinButton) };

        BrandButton scanButton { tr (TextKey::Common_Scan), BrandButton::Style::Primary };
        BrandButton refreshButton { tr (TextKey::Plugin_RefreshButton) };
        BrandButton insertButton { tr (TextKey::Common_Insert) };
        BrandButton openButton { tr (TextKey::Plugin_OpenButton) };
        BrandButton removeButton { tr (TextKey::Common_Remove) };
        BrandButton savePresetButton { tr (TextKey::Plugin_SavePresetButton) };
        BrandButton loadPresetButton { tr (TextKey::Plugin_LoadPresetButton) };
        BrandButton closeButton { tr (TextKey::Common_Close) };

        juce::Array<juce::PluginDescription> known;
        juce::String statusNotice;
        bool scanning = false;

        /** Timeline-selection sync target (see setTargetTrack). -1 = none. */
        int pendingTargetTrack = -1;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginBrowser)
    };
}
