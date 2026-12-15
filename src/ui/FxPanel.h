// raw-radio-studio — per-track FX panel (built-in effects + parameter guidance).
//
// A themed in-window overlay (shown by MainComponent) for one track's FX chain:
//   * the chain list in order: built-in effects first, then hosted plugins,
//   * Add built-in / Remove / Edit (external plugins open their own window),
//   * for a selected built-in: one slider per live parameter (range comes from
//     the engine, the human label/unit/typical window/hint come from
//     `ui/EffectGuidance.h`). The guidance bar under each slider marks the
//     typical window (green), the outside (red) and the default/neutral tick;
//     double-click or Reset returns to the default; hover shows the hint.
//
// A slider drag is ONE undo step: the drag opens a Session parameter gesture on
// press, updates the plugin live, and commits once on release. Every edit goes
// through the Session on the message thread; the panel is disabled as a whole
// while an offline render owns the Edit (`editlock::lockedPanels`).
//
// UI-only; never touches the audio thread.

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "studio/Session.h"
#include "ui/BrandButton.h"

namespace rrs
{
    class ParamRow;

    class FxPanel final : public juce::Component,
                          private juce::ListBoxModel,
                          private juce::ChangeListener
    {
    public:
        static constexpr int preferredWidth = 760;
        static constexpr int preferredHeight = 500;

        explicit FxPanel (Session&);
        ~FxPanel() override;

        std::function<void()> onClose;

        /** Routes refusals/errors to the host status line too. */
        std::function<void (const juce::String& message, bool isError)> onNotice;

        /** Points the panel at a track (engine track index). Out-of-range indices
            show an empty "no track" state. Call refresh() after setting. */
        void setTrack (int trackIndex);
        int getTrackIndex() const noexcept { return trackIndex; }

        /** Re-reads the chain and the selected effect's parameters from the
            Session. Call when shown and on Session change messages. */
        void refresh();

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        struct ChainEntry
        {
            bool builtin = false;
            int index = 0;        ///< built-in index OR external-plugin index
            juce::String typeId;  ///< built-in type id (empty for external)
            juce::String label;
        };

        int getNumRows() override;
        void paintListBoxItem (int row, juce::Graphics&, int width, int height,
                               bool rowIsSelected) override;
        void selectedRowsChanged (int lastRowSelected) override;

        void changeListenerCallback (juce::ChangeBroadcaster*) override;

        void rebuildChain();
        void rebuildParameters();
        void updateParameterValues();
        void updateControls();
        void clearParameterRows();
        void setStatus (const juce::String& text, bool isError);

        const ChainEntry* selectedEntry() const;
        bool selectedIsBuiltin() const;
        bool selectedIsExternal() const;

        void addBuiltin();
        void removeSelected();
        void editSelected();

        void applyParameterLive (const juce::String& paramId, float raw);
        void applyParameterCommit (const juce::String& paramId, float raw);
        void beginParameterGesture();
        void endParameterGesture();

        Session& session;
        int trackIndex = -1;
        bool updating = false;

        juce::String titleText { "FX" };
        juce::String chainCaption { "Chain" };
        juce::String paramsCaption { "Parameters" };
        juce::String statusText;
        bool statusIsError = false;

        std::vector<ChainEntry> entries;
        int selectedRow = -1;

        // Which built-in the currently visible parameter rows belong to.
        int paramTrackIndex = -1;
        int paramBuiltinIndex = -1;
        juce::String paramTypeId;

        juce::ListBox chainList { "fx-chain", this };
        juce::ComboBox builtinBox;
        BrandButton addBuiltinButton { "Add built-in", BrandButton::Style::Primary };
        BrandButton removeButton { "Remove" };
        BrandButton editButton { "Edit" };
        BrandButton closeButton { "Close" };

        juce::Label statusLabel;

        juce::Rectangle<int> chainCaptionBounds;
        juce::Rectangle<int> paramsCaptionBounds;

        juce::Viewport paramViewport;
        juce::Component paramContent;
        juce::Label paramsHint;
        std::vector<std::unique_ptr<ParamRow>> paramRows;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxPanel)
    };
}
