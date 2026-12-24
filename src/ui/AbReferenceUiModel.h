// raw-radio-studio — reference A/B panel model (P4-3c, FR-AB-1..5).
//
// The pure, headless-testable half of `ReferenceAbPanel` (docs/UX_AB_REFERENCE.md):
//   * panel state derivation and priority (measurement lock > foreign render >
//     load error > empty/loaded/measured),
//   * action visibility / enablement / tooltips,
//   * `T` hotkey decision (MIX <-> REF),
//   * measurement-done classification (`ok` > exact `"Cancelled"` > error),
//   * scope pinning (`Session` / `Selection`) and span selection,
//   * the compact 56 px bar geometry (284 px working content min), overflow
//     tiers and hit-testing,
//   * row 2/3 text composition and numeric formatters (ASCII, one decimal).
//
// No engine, no audio thread, no file I/O (only the pure `ab_reference`/font
// formatters); unit-tested in tests/test_studio.cpp.

#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>

#include "studio/AbReference.h"
#include "ui/BrandFonts.h"
#include "ui/EngineStatusText.h"
#include "ui/MasterMeterModel.h"
#include "ui/UiText.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace rrs::abrefui
{
    //==============================================================================
    // Geometry constants (docs/UX_AB_REFERENCE.md §1.2)
    inline constexpr int panelHeight = 56;
    inline constexpr int row1Height = 22;
    inline constexpr int row2Height = 14;
    inline constexpr int row3Height = 14;
    inline constexpr int padX = 10;
    inline constexpr int padY = 3;
    inline constexpr int chipHeight = 22;
    inline constexpr float chipRadius = 4.0f;
    inline constexpr int chipPadX = 16;
    inline constexpr int badgeHeight = 18;
    inline constexpr int badgeMinWidth = 30;
    inline constexpr int badgePadX = 12;
    inline constexpr int sourceHeight = 18;
    inline constexpr int sourcePadX = 12;
    inline constexpr int progressHeight = 2;
    inline constexpr int toggleMinWidth = 36;
    inline constexpr int compactLoadWidth = 36;

    inline constexpr int gapBadgeSource = 6;
    inline constexpr int gapSourceName = 6;
    inline constexpr int gapNameControls = 8;
    inline constexpr int gapWithinSegment = 2;
    inline constexpr int gapBetweenGroups = 8;
    inline constexpr int gapMeasureClear = 4;
    inline constexpr int gapLoadChoose = 4;
    inline constexpr int nameMinWidth = 48;
    inline constexpr int row3Gap = 12;

    /** Vertical space the bar takes from the arrangement when shown: the bar
        plus the 6 px gap above the bottom panel. */
    inline constexpr int panelGap = 6;
    /** The arrangement keeps at least this much height or the bar is hidden. */
    inline constexpr int minArrangementHeight = 80;
    inline constexpr int visibleMinHeight = panelHeight + panelGap + minArrangementHeight;

    /** Working content width at the minimum window 1100x820 (right column
        708 px minus the bar's 2 x 10 px inner padding is 688; the budgets in
        the UX spec are computed on 684 px). */
    inline constexpr int minContentWidth = 684;
    inline constexpr int tooltipWidthBudget = 360;

    //==============================================================================
    // State, actions and classification
    enum class AbScope
    {
        session,
        selection
    };

    enum class AbPanelAction
    {
        none,
        loadDefault,
        chooseFile,
        scopeSession,
        scopeSelection,
        toggleMix,
        toggleRef,
        measure,
        cancel,
        clear
    };

    enum class AbPanelKind
    {
        hidden,
        empty,
        loadError,
        loaded,
        measuring,
        cancelling,
        measured
    };

    enum class MeasurementDoneKind
    {
        success,
        cancelled,
        error
    };

    enum class AbHotkeyAction
    {
        notHandled,
        consume,
        toggle
    };

    struct AbPanelState
    {
        bool hasEdit = false;
        bool concertMode = false;       ///< concert recording session -> hidden
        bool hasAudioTracks = false;
        bool hasReference = false;      ///< Session::hasAbReference()
        bool loadError = false;         ///< no usable reference + load failure
        bool measurementError = false;  ///< last measurement refused/failed
        bool exportBusy = false;        ///< foreign offline render owns the Edit
        bool selectionAvailable = false;
        bool defaultAvailable = false;  ///< concert-master project root present
        bool hasFileName = false;       ///< provenance file name to show
        std::optional<ab_reference::AbSource> source;
        ab_reference::AbMonitorMode mode = ab_reference::AbMonitorMode::mix;
        bool comparisonValid = false;
        bool locked = false;            ///< Session::isEditLockedByAbMeasurement()
        bool cancelRequested = false;
        float progress = 0.0f;
    };

    /** Visibility rule from docs/UX_AB_REFERENCE.md §1.1. `availableHeight` is
        the free space above the bottom panel (`bottom.getHeight()` in
        MainComponent::resized() before the bar is carved out). */
    struct VisibilityInput
    {
        bool hasEdit = false;
        bool hasAudioTracks = false;
        bool hasAbReference = false;
        bool concertMode = false;
        int availableHeight = 0;
    };

    inline bool panelShouldBeVisible (const VisibilityInput& input) noexcept
    {
        return input.hasEdit && ! input.concertMode
               && (input.hasAudioTracks || input.hasAbReference)
               && input.availableHeight >= visibleMinHeight;
    }

    /** Derives the visual state kind (priority: lock > loadError > empty/loaded/measured). */
    inline AbPanelKind panelKind (const AbPanelState& state) noexcept
    {
        if (! state.hasEdit || state.concertMode
            || (! state.hasAudioTracks && ! state.hasReference))
            return AbPanelKind::hidden;

        if (state.locked)
            return state.cancelRequested ? AbPanelKind::cancelling : AbPanelKind::measuring;

        if (! state.hasReference)
            return state.loadError ? AbPanelKind::loadError : AbPanelKind::empty;

        return state.comparisonValid ? AbPanelKind::measured : AbPanelKind::loaded;
    }

    /** `ok` wins over a cancel flag; otherwise only the exact Session cancel
        marker `"Cancelled"` counts as cancelled — anything else is an error. */
    inline MeasurementDoneKind classifyMeasurementDone (bool ok, const juce::String& error) noexcept
    {
        if (ok)
            return MeasurementDoneKind::success;

        if (error == "Cancelled")
            return MeasurementDoneKind::cancelled;

        return MeasurementDoneKind::error;
    }

    //==============================================================================
    // Scope and span
    struct ScopeResolution
    {
        AbScope scope = AbScope::session;
        std::optional<AbScope> pinned;
    };

    /** `effectiveScope(hasSelection, pinned) = hasSelection ? pinned(or Selection) : Session`.
        When the selection disappears a pinned Selection is cleared (and Session wins). */
    inline ScopeResolution resolveScope (bool hasSelection,
                                        std::optional<AbScope> pinned) noexcept
    {
        if (! hasSelection)
            return { AbScope::session, std::nullopt };

        return { pinned.value_or (AbScope::selection), pinned };
    }

    inline AbScope effectiveScope (bool hasSelection, std::optional<AbScope> pinned) noexcept
    {
        return resolveScope (hasSelection, pinned).scope;
    }

    struct SpanRange
    {
        double startSeconds = 0.0;
        double endSeconds = 0.0;
        bool valid = false;
    };

    /** Builds the `[start, end]` handed to `Session::startAbMeasurement`. The
        Session still validates (and returns its EN reason on refusal). */
    inline SpanRange chooseMeasurementSpan (bool hasSelection, AbScope scope,
                                            double selectionStartSeconds,
                                            double selectionEndSeconds,
                                            double editLengthSeconds) noexcept
    {
        SpanRange span;
        const bool lengthFinitePositive = std::isfinite (editLengthSeconds)
                                          && editLengthSeconds > 0.0;

        if (scope == AbScope::selection && hasSelection)
        {
            if (! std::isfinite (selectionStartSeconds)
                || ! std::isfinite (selectionEndSeconds))
                return span;

            span.startSeconds = std::min (selectionStartSeconds, selectionEndSeconds);
            span.endSeconds = std::max (selectionStartSeconds, selectionEndSeconds);

            if (lengthFinitePositive)
            {
                span.startSeconds = std::clamp (span.startSeconds, 0.0, editLengthSeconds);
                span.endSeconds = std::clamp (span.endSeconds, 0.0, editLengthSeconds);
            }
            else
            {
                span.startSeconds = std::max (0.0, span.startSeconds);
                span.endSeconds = std::max (0.0, span.endSeconds);
            }
        }
        else
        {
            span.startSeconds = 0.0;
            span.endSeconds = editLengthSeconds;
        }

        span.valid = std::isfinite (span.startSeconds) && std::isfinite (span.endSeconds)
                     && span.startSeconds >= 0.0 && span.endSeconds > span.startSeconds;
        return span;
    }

    //==============================================================================
    // Hotkey T (MIX <-> REF)
    /** m2: pure modifier check used by MainComponent::keyPressed (Ctrl included
        on macOS) so the Ctrl+T guard is unit-testable without JUCE GUI. */
    inline bool abHotkeyModifiersClear (bool shiftDown, bool ctrlDown, bool altDown,
                                        bool commandDown) noexcept
    {
        return ! (shiftDown || ctrlDown || altDown || commandDown);
    }

    inline bool isAbHotkeyEligible (bool hasAbReference, bool anyModifier,
                                    bool transportHotkeysAllowed, bool exportBusy) noexcept
    {
        return hasAbReference && ! anyModifier && transportHotkeysAllowed && ! exportBusy;
    }

    /** Pure decision for the `T` hotkey. Without a reference (or under a
        modifier / closed transport gate / export lock) the key is NOT consumed.
        A held key (`isRepeat`) is consumed as a no-op. */
    inline AbHotkeyAction decideAbHotkey (int keyCode, bool hasAbReference, bool anyModifier,
                                          bool transportHotkeysAllowed, bool exportBusy,
                                          bool isRepeat) noexcept
    {
        if (keyCode != 't' && keyCode != 'T')
            return AbHotkeyAction::notHandled;

        if (! isAbHotkeyEligible (hasAbReference, anyModifier, transportHotkeysAllowed, exportBusy))
            return AbHotkeyAction::notHandled;

        return isRepeat ? AbHotkeyAction::consume : AbHotkeyAction::toggle;
    }

    //==============================================================================
    // Action visibility / enablement / tooltips
    inline bool actionVisible (AbPanelAction action, const AbPanelState& state) noexcept
    {
        const auto kind = panelKind (state);

        if (kind == AbPanelKind::hidden)
            return false;

        switch (action)
        {
            case AbPanelAction::loadDefault:
            case AbPanelAction::chooseFile:
                return true;

            case AbPanelAction::clear:
                return state.hasReference || kind == AbPanelKind::loadError;

            case AbPanelAction::scopeSession:
            case AbPanelAction::scopeSelection:
            case AbPanelAction::toggleMix:
            case AbPanelAction::toggleRef:
                return state.hasReference;

            case AbPanelAction::measure:
                return state.hasReference && ! state.locked;

            case AbPanelAction::cancel:
                return state.locked;

            case AbPanelAction::none:
                break;
        }

        return false;
    }

    inline bool actionEnabled (AbPanelAction action, const AbPanelState& state) noexcept
    {
        if (! actionVisible (action, state))
            return false;

        const auto kind = panelKind (state);

        if (state.locked)
        {
            // During an A/B measurement only Cancel is active; it is disabled
            // as soon as the first click set `cancelRequested` (cancelling).
            return action == AbPanelAction::cancel && ! state.cancelRequested
                   && kind == AbPanelKind::measuring;
        }

        // A foreign offline render (session/stems/region) makes every control
        // inert; values stay visible.
        if (state.exportBusy)
            return false;

        switch (action)
        {
            case AbPanelAction::loadDefault:
                return state.hasEdit && state.defaultAvailable;

            case AbPanelAction::chooseFile:
                return state.hasEdit;

            case AbPanelAction::clear:
                return state.hasReference || kind == AbPanelKind::loadError;

            case AbPanelAction::scopeSession:
                return state.hasReference;

            case AbPanelAction::scopeSelection:
                return state.hasReference && state.selectionAvailable;

            case AbPanelAction::toggleMix:
            case AbPanelAction::toggleRef:
                return state.hasReference;

            case AbPanelAction::measure:
                return state.hasReference && state.hasEdit;

            case AbPanelAction::none:
                break;
        }

        return false;
    }

    inline juce::String actionTooltip (AbPanelAction action, const AbPanelState& state)
    {
        if (! actionEnabled (action, state))
        {
            if (state.exportBusy && ! state.locked)
                return tr (TextKey::Fx_BusyText);

            if (action == AbPanelAction::loadDefault && ! state.defaultAvailable)
                return tr (TextKey::Ab_NoProjectTip);

            if (action == AbPanelAction::scopeSelection && ! state.selectionAvailable)
                return tr (TextKey::Ab_ScopeTip);
        }

        switch (action)
        {
            case AbPanelAction::loadDefault:    return tr (TextKey::Ab_LoadDefaultTip);
            case AbPanelAction::chooseFile:     return tr (TextKey::Ab_ChooseTip);
            case AbPanelAction::scopeSession:
            case AbPanelAction::scopeSelection: return tr (TextKey::Ab_ScopeTip);
            case AbPanelAction::toggleMix:
            case AbPanelAction::toggleRef:      return tr (TextKey::Ab_ToggleTip);
            case AbPanelAction::measure:        return tr (TextKey::Ab_MeasureTip);
            case AbPanelAction::cancel:         return tr (TextKey::Ab_CancelTip);
            case AbPanelAction::clear:          return tr (TextKey::Ab_ClearTip);
            case AbPanelAction::none:           break;
        }

        return {};
    }

    //==============================================================================
    // Formatters and string builders (docs/UX_AB_REFERENCE.md §3.5)
    inline int abTextWidth (const juce::Font& font, const juce::String& text)
    {
        return juce::GlyphArrangement::getStringWidthInt (font, text);
    }

    inline juce::String formatAbSpanTime (double seconds)
    {
        if (! std::isfinite (seconds) || seconds < 0.0)
            seconds = 0.0;

        int tenths = (int) std::floor (seconds * 10.0 + 0.5);

        if (tenths < 0)
            tenths = 0;

        const int hours = tenths / 36000;
        tenths %= 36000;
        const int minutes = tenths / 600;
        tenths %= 600;
        const int secs = tenths / 10;
        const int frac = tenths % 10;

        if (hours > 0)
            return juce::String (hours) + ":" + juce::String (minutes).paddedLeft ('0', 2)
                   + ":" + juce::String (secs).paddedLeft ('0', 2) + "." + juce::String (frac);

        return juce::String (minutes) + ":" + juce::String (secs).paddedLeft ('0', 2) + "."
               + juce::String (frac);
    }

    inline juce::String formatAbDuration (double seconds)
    {
        return formatAbSpanTime (seconds);
    }

    inline juce::String formatAbRateKhz (double sampleRate)
    {
        if (! std::isfinite (sampleRate) || sampleRate <= 0.0)
            return "--";

        const double khz = sampleRate / 1000.0;
        const double rounded = std::round (khz);

        if (std::abs (khz - rounded) < 0.005)
            return juce::String ((int) std::llround (rounded));

        return juce::String (khz, 1);
    }

    inline juce::String formatAbUtcShort (const juce::String& isoUtc)
    {
        const auto text = isoUtc.trim();

        if (text.length() >= 16)
        {
            if (text[10] == 'T')
                return text.substring (0, 10) + " " + text.substring (11, 16);

            return text.substring (0, 16);
        }

        return text;
    }

    inline int formatAbPercentValue (float progress)
    {
        const float clamped = juce::jlimit (0.0f, 1.0f, std::isfinite (progress) ? progress : 0.0f);
        return (int) std::lround (clamped * 100.0f);
    }

    inline juce::String scopeLabel (AbScope scope)
    {
        return tr (scope == AbScope::selection ? TextKey::Ab_ScopeSelection
                                               : TextKey::Ab_ScopeSession);
    }

    inline juce::String sourceLabel (ab_reference::AbSource source)
    {
        switch (source)
        {
            case ab_reference::AbSource::projectMaster: return tr (TextKey::Ab_SourceMaster);
            case ab_reference::AbSource::projectMix:    return tr (TextKey::Ab_SourceMix);
            case ab_reference::AbSource::userFile:      return tr (TextKey::Ab_SourceUser);
        }

        return tr (TextKey::Ab_SourceUser);
    }

    inline juce::String measuredLine (const ab_reference::AbComparison& comparison, AbScope scope)
    {
        using namespace ab_reference;

        const auto refLufs = mastermeter::formatLufs ((float) comparison.referenceMeasured.integratedLufs,
                                                      comparison.referenceMeasured.valid);
        const auto refTp = mastermeter::formatTruePeak ((float) comparison.referenceMeasured.truePeakDb,
                                                        comparison.referenceMeasured.valid);
        const auto mixLufs = mastermeter::formatLufs ((float) comparison.mixMeasured.integratedLufs,
                                                      comparison.mixMeasured.valid);
        const auto mixTp = mastermeter::formatTruePeak ((float) comparison.mixMeasured.truePeakDb,
                                                        comparison.mixMeasured.valid);
        const auto label = comparison.evaluated.label.isNotEmpty()
                               ? comparison.evaluated.label
                               : scopeLabel (scope);

        return tr (TextKey::Ab_MeasuredLine,
                   { { "refLufs", refLufs },
                     { "refTp", refTp },
                     { "mixLufs", mixLufs },
                     { "mixTp", mixTp },
                     { "start", formatAbSpanTime (comparison.evaluated.startSeconds) },
                     { "end", formatAbSpanTime (comparison.evaluated.endSeconds) },
                     { "scope", label } });
    }

    inline juce::String deltasLine (const ab_reference::AbComparison& comparison)
    {
        return tr (TextKey::Ab_DeltasLine,
                   { { "dLufs", ab_reference::formatAbDeltaLufs (comparison.deltaLufs) },
                     { "dTp", ab_reference::formatAbDeltaTruePeak (comparison.deltaTruePeakDb) },
                     { "gain", ab_reference::formatAbMatchedGain (comparison.matchedGainDb) } });
    }

    inline juce::String metaLine (const ab_reference::AbReferenceInfo& info)
    {
        return tr (TextKey::Ab_Meta,
                   { { "rate", formatAbRateKhz (info.sampleRate) },
                     { "ch", juce::String (info.channels) },
                     { "dur", formatAbDuration (info.durationSeconds) },
                     { "date", formatAbUtcShort (info.modifiedUtc) } });
    }

    inline juce::String provenanceTip (const ab_reference::AbReferenceInfo& info)
    {
        return tr (TextKey::Ab_ProvTip,
                   { { "path", info.file.getFullPathName() },
                     { "date", formatAbUtcShort (info.modifiedUtc) } });
    }

    inline juce::String measuringLine (double startSeconds, double endSeconds, AbScope scope,
                                       float progress)
    {
        return tr (TextKey::Ab_Measuring,
                   { { "start", formatAbSpanTime (startSeconds) },
                     { "end", formatAbSpanTime (endSeconds) },
                     { "scope", scopeLabel (scope) },
                     { "pct", juce::String (formatAbPercentValue (progress)) } });
    }

    inline juce::String failedLine (const juce::String& error)
    {
        return tr (TextKey::Ab_Failed, { { "error", localizeEngineMessage (error) } });
    }

    inline juce::String loadFailedLine (const juce::String& error)
    {
        return tr (TextKey::Ab_LoadFailed, { { "error", localizeEngineMessage (error) } });
    }

    inline juce::String loadedStatus (const juce::String& fileName)
    {
        return tr (TextKey::Ab_LoadedStatus, { { "name", fileName } });
    }

    inline juce::String clearedStatus()
    {
        return tr (TextKey::Ab_ClearedStatus);
    }

    inline juce::String cancelledStatus()
    {
        return tr (TextKey::Ab_CancelledStatus);
    }

    inline juce::String measuredStatus (const ab_reference::AbComparison& comparison)
    {
        return tr (TextKey::Ab_MeasuredStatus,
                   { { "dLufs", ab_reference::formatAbDeltaLufs (comparison.deltaLufs) },
                     { "dTp", ab_reference::formatAbDeltaTruePeak (comparison.deltaTruePeakDb) },
                     { "gain", ab_reference::formatAbMatchedGain (comparison.matchedGainDb) } });
    }

    //==============================================================================
    // Row 2 / row 3 composition
    struct AbStatusInputs
    {
        AbPanelKind kind = AbPanelKind::hidden;
        bool hasReference = false;
        juce::String measurementError;
        juce::String loadErrorText;
        ab_reference::AbComparison comparison;
        ab_reference::AbReferenceInfo info;
        AbScope comparisonScope = AbScope::session;
        double pendingStart = 0.0;
        double pendingEnd = 0.0;
        AbScope pendingScope = AbScope::session;
        float progress = 0.0f;
    };

    struct AbRowTexts
    {
        juce::String row2;
        bool row2IsError = false;
        juce::String deltas;
        juce::String meta;
    };

    inline AbRowTexts composeRows (const AbStatusInputs& in)
    {
        AbRowTexts out;

        if (in.kind == AbPanelKind::hidden)
            return out;

        if (in.kind == AbPanelKind::empty)
        {
            out.row2 = tr (TextKey::Ab_EmptyHint);
        }
        else if (in.kind == AbPanelKind::loadError)
        {
            out.row2 = loadFailedLine (in.loadErrorText);
            out.row2IsError = true;
        }
        else if (in.kind == AbPanelKind::measuring)
        {
            out.row2 = measuringLine (in.pendingStart, in.pendingEnd, in.pendingScope,
                                      in.progress);
        }
        else if (in.kind == AbPanelKind::cancelling)
        {
            out.row2 = tr (TextKey::Ab_Cancelling);
        }
        else
        {
            // loaded / measured (with optional error surfaces)
            if (in.measurementError.isNotEmpty())
            {
                out.row2 = failedLine (in.measurementError);
                out.row2IsError = true;
            }
            else if (in.loadErrorText.isNotEmpty())
            {
                out.row2 = loadFailedLine (in.loadErrorText);
                out.row2IsError = true;
            }
            else if (in.kind == AbPanelKind::measured && in.comparison.valid)
            {
                out.row2 = measuredLine (in.comparison, in.comparisonScope);
            }
            else
            {
                out.row2 = tr (TextKey::Ab_NotMeasured);
            }

            if (in.hasReference && in.kind == AbPanelKind::measured && in.comparison.valid)
                out.deltas = deltasLine (in.comparison);
        }

        // Row 3 meta stays visible (dim) in every non-hidden state with valid
        // reference info, including measuring/cancelling and loadError.
        if (in.info.isValid())
            out.meta = metaLine (in.info);

        return out;
    }

    //==============================================================================
    // Layout (56 px bar, three rows, painted chips)
    struct AbPanelLayout
    {
        juce::Rectangle<int> panel;
        juce::Rectangle<int> content;
        juce::Rectangle<int> row1;
        juce::Rectangle<int> row2;
        juce::Rectangle<int> row3;

        juce::Rectangle<int> badge;
        juce::Rectangle<int> source;
        juce::Rectangle<int> name;
        bool showName = false;

        juce::Rectangle<int> scopeSession;
        juce::Rectangle<int> scopeSelection;
        juce::Rectangle<int> toggleMix;
        juce::Rectangle<int> toggleRef;
        juce::Rectangle<int> measure;
        juce::Rectangle<int> cancel;
        juce::Rectangle<int> clear;
        juce::Rectangle<int> loadDefault;
        juce::Rectangle<int> choose;

        juce::Rectangle<int> progressTrack;
        juce::Rectangle<int> progressFill;

        bool showScopeGroup = false;
        bool compactLoadIcons = false;
    };

    struct Row3Layout
    {
        juce::Rectangle<int> deltas;
        juce::Rectangle<int> meta;
        bool metaVisible = false;
        bool deltasEllipsis = false;
    };

    namespace detail
    {
        struct LayoutItem
        {
            AbPanelAction action = AbPanelAction::none;
            int width = 0;
            int gapBefore = 0;
        };

        inline int chipWidthFor (const juce::String& text, int pad, int minWidth = 0)
        {
            const int raw = abTextWidth (brand::uiSemiBold (10.0f), text) + pad;
            return juce::jmax (minWidth, raw);
        }

        inline int sourceChipWidth (const juce::String& text)
        {
            return abTextWidth (brand::uiSemiBold (9.0f), text) + sourcePadX;
        }

        inline int clusterWidth (const std::vector<LayoutItem>& items) noexcept
        {
            int total = 0;

            for (const auto& item : items)
                total += item.width + item.gapBefore;

            return total;
        }

        inline std::vector<LayoutItem> buildItems (AbPanelKind kind, const AbPanelState& state,
                                                   bool hideScope, bool compactLoad)
        {
            std::vector<LayoutItem> items;
            const auto add = [&items] (AbPanelAction action, int width, int gapBefore)
            {
                items.push_back ({ action, width, gapBefore });
            };

            const int loadWidth = compactLoad ? compactLoadWidth
                                              : chipWidthFor (tr (TextKey::Ab_LoadDefault), chipPadX);
            const juce::String chooseText = state.hasReference ? tr (TextKey::Ab_Choose)
                                                              : tr (TextKey::Ab_ChooseEmpty);
            const int chooseWidth = compactLoad ? compactLoadWidth
                                                : chipWidthFor (chooseText, chipPadX);

            if (kind == AbPanelKind::empty)
            {
                add (AbPanelAction::loadDefault, loadWidth, 0);
                add (AbPanelAction::chooseFile, chooseWidth, gapLoadChoose);
                return items;
            }

            if (kind == AbPanelKind::loadError)
            {
                add (AbPanelAction::clear, chipWidthFor (tr (TextKey::Ab_Clear), chipPadX), 0);
                add (AbPanelAction::loadDefault, loadWidth, gapBetweenGroups);
                add (AbPanelAction::chooseFile, chooseWidth, gapLoadChoose);
                return items;
            }

            // Reference loaded (loaded / measured / measuring / cancelling).
            if (! hideScope)
            {
                add (AbPanelAction::scopeSession,
                     chipWidthFor (tr (TextKey::Ab_ScopeSession), chipPadX), 0);
                add (AbPanelAction::scopeSelection,
                     chipWidthFor (tr (TextKey::Ab_ScopeSelection), chipPadX), gapWithinSegment);
            }

            add (AbPanelAction::toggleMix,
                 chipWidthFor (tr (TextKey::Ab_ToggleMix), chipPadX, toggleMinWidth),
                 hideScope ? 0 : gapBetweenGroups);
            add (AbPanelAction::toggleRef,
                 chipWidthFor (tr (TextKey::Ab_ToggleRef), chipPadX, toggleMinWidth),
                 gapWithinSegment);

            if (state.locked)
                add (AbPanelAction::cancel, chipWidthFor (tr (TextKey::Common_Cancel), chipPadX),
                     gapBetweenGroups);
            else
                add (AbPanelAction::measure, chipWidthFor (tr (TextKey::Ab_Measure), chipPadX),
                     gapBetweenGroups);

            add (AbPanelAction::clear, chipWidthFor (tr (TextKey::Ab_Clear), chipPadX),
                 gapMeasureClear);
            add (AbPanelAction::loadDefault, loadWidth, gapBetweenGroups);
            add (AbPanelAction::chooseFile, chooseWidth, gapLoadChoose);
            return items;
        }

        inline juce::Rectangle<int>& rectFor (AbPanelLayout& layout, AbPanelAction action) noexcept
        {
            switch (action)
            {
                case AbPanelAction::scopeSession:   return layout.scopeSession;
                case AbPanelAction::scopeSelection: return layout.scopeSelection;
                case AbPanelAction::toggleMix:      return layout.toggleMix;
                case AbPanelAction::toggleRef:      return layout.toggleRef;
                case AbPanelAction::measure:        return layout.measure;
                case AbPanelAction::cancel:         return layout.cancel;
                case AbPanelAction::clear:          return layout.clear;
                case AbPanelAction::loadDefault:    return layout.loadDefault;
                case AbPanelAction::chooseFile:     return layout.choose;
                case AbPanelAction::none:           break;
            }

            return layout.measure; // unreachable for valid actions
        }
    }

    inline AbPanelLayout layout (juce::Rectangle<int> bounds, const AbPanelState& state)
    {
        AbPanelLayout out;
        out.panel = bounds;
        out.content = bounds.reduced (padX, padY);

        auto column = out.content;
        out.row1 = column.removeFromTop (row1Height);
        out.row2 = column.removeFromTop (row2Height);
        out.row3 = column;

        out.progressTrack = { bounds.getX(), bounds.getBottom() - progressHeight,
                              bounds.getWidth(), progressHeight };
        const int fillWidth = (int) std::lround (
            (double) juce::jlimit (0.0f, 1.0f, state.progress)
            * (double) juce::jmax (0, out.progressTrack.getWidth()));
        out.progressFill = { out.progressTrack.getX(), out.progressTrack.getY(),
                             juce::jlimit (0, out.progressTrack.getWidth(), fillWidth),
                             progressHeight };

        const auto kind = panelKind (state);

        if (kind == AbPanelKind::hidden || out.row1.getWidth() <= 0)
            return out;

        const int rowLeft = out.row1.getX();
        const int rowRight = out.row1.getRight();
        const int width = out.row1.getWidth();

        // Badge (always visible).
        const auto badgeText = tr (TextKey::Ab_Badge);
        const int badgeTextW = abTextWidth (brand::uiSemiBold (10.0f), badgeText);
        const int badgeW = juce::jmin (width, juce::jmax (badgeMinWidth, badgeTextW + badgePadX));
        out.badge = { rowLeft, out.row1.getY() + (row1Height - badgeHeight) / 2, badgeW,
                      badgeHeight };

        // Provenance: source chip + file name (flex, ellipsis; hidden below 48 px).
        const bool provenance = state.hasReference || state.source.has_value()
                                || state.hasFileName;
        int leftCursor = out.badge.getRight();
        int sourceW = 0;

        if (provenance && state.source.has_value())
        {
            const auto srcText = sourceLabel (*state.source);
            sourceW = detail::sourceChipWidth (srcText);
            const int sx = leftCursor + gapBadgeSource;

            if (sx + sourceW <= rowRight)
            {
                out.source = { sx, out.row1.getY() + (row1Height - sourceHeight) / 2,
                               sourceW, sourceHeight };
                leftCursor = out.source.getRight();
            }
            else
            {
                sourceW = 0;
            }
        }

        bool hideScope = false;
        bool compactLoad = false;
        auto items = detail::buildItems (kind, state, hideScope, compactLoad);
        int clusterW = detail::clusterWidth (items);
        const int leftFixed = leftCursor - rowLeft;
        const int minNameNeeded = (state.hasFileName ? gapSourceName + nameMinWidth : 0);

        if (clusterW > width - leftFixed - minNameNeeded && kind != AbPanelKind::empty
            && kind != AbPanelKind::loadError)
        {
            // Overflow tier 1: hide the whole scope group (span stays in row 2/3).
            hideScope = true;
            items = detail::buildItems (kind, state, hideScope, compactLoad);
            clusterW = detail::clusterWidth (items);

            if (clusterW > width - leftFixed - minNameNeeded)
            {
                // Overflow tier 2: load buttons lose their text (icon-only).
                compactLoad = true;
                items = detail::buildItems (kind, state, hideScope, compactLoad);
                clusterW = detail::clusterWidth (items);
            }
        }

        out.showScopeGroup = state.hasReference && kind != AbPanelKind::empty
                             && kind != AbPanelKind::loadError && ! hideScope;
        out.compactLoadIcons = compactLoad;

        int x = rowRight - clusterW;

        if (x < rowLeft)
        {
            // Extreme width below the working range: keep every rect inside the
            // row (clipped) rather than drawing outside the bar.
            x = rowLeft;

            for (const auto& item : items)
            {
                x += item.gapBefore;
                auto& rect = detail::rectFor (out, item.action);
                const int available = juce::jmax (0, rowRight - x);
                const int w = juce::jmin (item.width, available);
                rect = { x, out.row1.getY(), w, chipHeight };
                x += item.width;
            }
        }
        else
        {
            const int controlsStart = x;

            for (const auto& item : items)
            {
                x += item.gapBefore;
                auto& rect = detail::rectFor (out, item.action);
                rect = { x, out.row1.getY(), item.width, chipHeight };
                x += item.width;
            }

            // File name gets the space between the source chip and the controls.
            if (provenance && state.hasFileName)
            {
                const int nameLeft = leftCursor + (sourceW > 0 ? gapSourceName : 0);
                const int nameRight = controlsStart - gapNameControls;

                if (nameRight - nameLeft >= nameMinWidth)
                {
                    out.name = { nameLeft, out.row1.getY(), nameRight - nameLeft, row1Height };
                    out.showName = true;
                }
            }
        }

        return out;
    }

    inline juce::Rectangle<int> rectForAction (const AbPanelLayout& layout,
                                               AbPanelAction action) noexcept
    {
        switch (action)
        {
            case AbPanelAction::scopeSession:   return layout.scopeSession;
            case AbPanelAction::scopeSelection: return layout.scopeSelection;
            case AbPanelAction::toggleMix:      return layout.toggleMix;
            case AbPanelAction::toggleRef:      return layout.toggleRef;
            case AbPanelAction::measure:        return layout.measure;
            case AbPanelAction::cancel:         return layout.cancel;
            case AbPanelAction::clear:          return layout.clear;
            case AbPanelAction::loadDefault:    return layout.loadDefault;
            case AbPanelAction::chooseFile:     return layout.choose;
            case AbPanelAction::none:           break;
        }

        return {};
    }

    /** Only visible control rects participate; enabled check is separate. */
    inline AbPanelAction hitTest (const AbPanelLayout& layout, juce::Point<int> point) noexcept
    {
        const AbPanelAction actions[] = {
            AbPanelAction::scopeSession, AbPanelAction::scopeSelection,
            AbPanelAction::toggleMix, AbPanelAction::toggleRef,
            AbPanelAction::measure, AbPanelAction::cancel,
            AbPanelAction::clear, AbPanelAction::loadDefault, AbPanelAction::chooseFile
        };

        for (auto action : actions)
        {
            const auto rect = rectForAction (layout, action);

            if (! rect.isEmpty() && rect.contains (point))
                return action;
        }

        return AbPanelAction::none;
    }

    inline Row3Layout layoutRow3 (juce::Rectangle<int> row3, const juce::String& deltasText,
                                  const juce::String& metaText)
    {
        Row3Layout out;

        if (row3.isEmpty())
            return out;

        const int deltasW = deltasText.isEmpty()
                                ? 0
                                : abTextWidth (brand::monoRegular (10.0f), deltasText);
        const int metaW = metaText.isEmpty() ? 0 : abTextWidth (brand::monoRegular (9.0f), metaText);

        if (metaText.isEmpty())
        {
            out.deltas = row3;
            out.deltasEllipsis = deltasW > row3.getWidth();
            return out;
        }

        if (deltasText.isEmpty())
        {
            if (metaW <= row3.getWidth())
            {
                out.meta = row3.withLeft (row3.getRight() - metaW);
                out.metaVisible = true;
            }
            return out;
        }

        if (deltasW + row3Gap + metaW <= row3.getWidth())
        {
            out.meta = row3.removeFromRight (metaW);
            out.metaVisible = true;
            row3.removeFromRight (row3Gap);
            out.deltas = row3;
            out.deltasEllipsis = deltasW > out.deltas.getWidth();
            return out;
        }

        // Not enough width: meta is hidden first, deltas keep their own row
        // (ellipsis only at extreme widths below the working range).
        out.deltas = row3;
        out.deltasEllipsis = deltasW > row3.getWidth();
        return out;
    }
}
