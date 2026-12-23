// raw-radio-studio — Reference A/B panel (P4-3c, docs/UX_AB_REFERENCE.md).
//
// A compact 56 px painted bar shown in MainComponent's right column directly
// above the bottom panel (Mixer / Inputs) — NOT inside MixerPanel (its 220 px /
// 22 px header budget is unchanged) and NOT in `editlock::lockedPanels`: the
// panel owns the A/B measurement lock, so `Cancel` must stay clickable while
// `isEditLockedByAbMeasurement()` is true. Foreign offline renders reach it via
// `setExportBusy(true)`, which makes every control inert while values stay
// visible. A/B state is transient monitoring state — nothing here is persisted.
//
// Pure geometry/state/formatting lives in `ui/AbReferenceUiModel.h`; this
// component only paints cached data and forwards one gesture to one Session
// call on the message thread. Never touches the audio thread.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>

#include "studio/Session.h"
#include "ui/AbReferenceUiModel.h"
#include "ui/UiText.h"

namespace rrs
{
    class ReferenceAbPanel final : public juce::Component,
                                   public juce::TooltipClient,
                                   private juce::ChangeListener,
                                   private juce::Timer
    {
    public:
        static constexpr int preferredHeight = abrefui::panelHeight;

        explicit ReferenceAbPanel (Session&);
        ~ReferenceAbPanel() override;

        /** Routes status messages to the host status line (errors are copyable). */
        std::function<void (const juce::String& message, bool isError)> onStatus;

        /** `Load default` / `WAV...`: MainComponent owns the FileChooser and
            LastDirectoryStore. When `onLoadDefault` is unset (headless tests)
            `loadDefaultReference()` performs the load directly. */
        std::function<void()> onLoadDefault;
        std::function<void()> onChooseFile;

        /** Foreign offline render (session/stems/region) busy flag. Own A/B
            measurement lock is read from the Session, never from this flag. */
        void setExportBusy (bool busy);

        /** Local load error text (row 2 `Reference error: ...`); empty clears it. */
        void showLoadError (const juce::String& error);

        /** Re-reads Session + local UI state; repaints only when visible data changed. */
        void syncFromSession();

        /** One gesture = one Session call (or the host's load/choose callback). */
        void performAction (abrefui::AbPanelAction action);

        /** Headless-friendly load paths used by MainComponent and tests. */
        bool loadDefaultReference();
        bool loadReferenceFile (const juce::File& file,
                                ab_reference::AbSource source
                                    = ab_reference::AbSource::userFile);

        bool isActionEnabled (abrefui::AbPanelAction action) const noexcept
        {
            return abrefui::actionEnabled (action, state);
        }

        const abrefui::AbPanelState& getState() const noexcept { return state; }
        const abrefui::AbPanelLayout& getLayout() const noexcept { return layout; }
        const juce::String& getRow2Text() const noexcept { return row2Text; }
        const juce::String& getDeltasText() const noexcept { return deltasText; }
        const juce::String& getMetaText() const noexcept { return metaText; }
        const juce::String& getFileNameText() const noexcept { return fileNameText; }
        const juce::String& getProvenanceTipText() const noexcept { return provenanceTipText; }
        bool isRow2Error() const noexcept { return row2IsError; }
        bool isMetaVisible() const noexcept { return row3Layout.metaVisible; }
        int getSyncChangeCountForTests() const noexcept { return syncChangeCount; }
        bool isDeltasEllipsized() const noexcept { return row3Layout.deltasEllipsis; }
        std::optional<abrefui::AbScope> getPinnedScope() const noexcept { return pinned; }
        abrefui::AbScope getEffectiveScope() const noexcept
        {
            return abrefui::resolveScope (state.selectionAvailable, pinned).scope;
        }

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        juce::String getTooltip() override;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void timerCallback() override;
        void handleMeasurementDone (bool ok, const juce::String& error);
        void resetReferenceLocalState();
        juce::String effectiveLoadErrorText (const ab_reference::AbReferenceInfo& info) const;

        Session& session;
        std::optional<abrefui::AbScope> pinned;
        std::optional<abrefui::AbScope> lastSyncedPinned;
        std::optional<abrefui::AbScope> comparisonScope;
        bool cancelRequested = false;

        struct PendingMeasurement
        {
            double startSeconds = 0.0;
            double endSeconds = 0.0;
            abrefui::AbScope scope = abrefui::AbScope::session;
        };
        std::optional<PendingMeasurement> pending;

        juce::String localLoadError;
        juce::String measurementError;
        juce::String lastReportedInfoError;
        bool exportBusy = false;

        int lastSessionSerial = -1;
        bool haveLastReference = false;
        juce::String lastReferenceFile;
        int lastReferenceSource = -1;
        float frozenProgress = 0.0f;

        ab_reference::AbReferenceInfo cachedInfo;
        ab_reference::AbComparison cachedComparison;
        abrefui::AbPanelState state;
        abrefui::AbPanelLayout layout;
        abrefui::Row3Layout row3Layout;

        juce::String row2Text;
        bool row2IsError = false;
        juce::String deltasText;
        juce::String metaText;
        juce::String fileNameText;
        juce::String provenanceTipText;
        juce::String row2TooltipText;

        abrefui::AbPanelAction hoveredAction = abrefui::AbPanelAction::none;
        int syncChangeCount = 0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReferenceAbPanel)
    };
}
