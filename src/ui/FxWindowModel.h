// raw-radio-studio — unified FX window model (C3, pure).
//
// The testable half of `FxPanel`'s C3 redesign («внешний плагин — как встроенный»):
//   * window geometry (preferred/minimum size, saved-size sanitation and the
//     overlay clamp; persistence keys for the app settings file),
//   * the Track/Clip source model and the chain view model (built-ins first,
//     then hosted plugins, with their badges and missing state),
//   * the right-hand state machine (built-in sliders / embedded editor / separate
//     window / no editor / creation error / missing plugin / empty / no clips),
//   * action enablement rules (the clip 5-plugin limit, missing plugins, busy),
//   * the embedded-editor host layout (fixed vs resizable + constrainer),
//   * the English UI strings from docs/UX_FX_WINDOW.md §1.6 (ASCII only — the
//     brand font has no glyphs for typographic punctuation).
//
// Pure: no engine, no GUI, no audio-thread calls. Unit-tested in tests/test_studio.cpp.

#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>

#include "ui/UiText.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace rrs::fxwin
{
    //==============================================================================
    // Geometry and persistence
    constexpr int preferredWidth = 1000;
    constexpr int preferredHeight = 640;
    constexpr int minWidth = 840;
    constexpr int minHeight = 560;

    /** Saved sizes above this are treated as garbage (not a real window). */
    constexpr int maxPlausibleSavedDimension = 100000;

    /** App-settings keys (`juce::PropertiesFile` of MainComponent). Size and
        position are persisted (`ui.fxWindowX` / `ui.fxWindowY` added in P0-2;
        old files without them fall back to a centred window). */
    inline constexpr const char* windowWidthKey = "ui.fxWindowWidth";
    inline constexpr const char* windowHeightKey = "ui.fxWindowHeight";
    inline constexpr const char* windowXKey = "ui.fxWindowX";
    inline constexpr const char* windowYKey = "ui.fxWindowY";

    /** The theme's layout constants used by FxPanel/MainComponent. */
    constexpr int titleHeight = 36;
    constexpr int chainColumnWidth = 260;
    constexpr int chainRowHeight = 24;
    constexpr int rightHeaderHeight = 32;
    constexpr int footerHeight = 22;
    constexpr int bottomZoneHeight = 124;
    constexpr int actionRowHeight = 28;
    constexpr int statusHeight = 22;
    constexpr int editorInset = 8;
    constexpr int resizeBorder = 6;
    constexpr int resizeCorner = 12;
    constexpr int clipPluginLimit = 5;

    /** Title-row lanes: the right strip (source chips + clip combo + counter) is
        reserved at a fixed width, so the title text can never draw underneath it
        and the chips do not jump between Track and Clip. */
    constexpr int titleChipWidth = 68;
    constexpr int titleChipGap = 4;
    constexpr int titleClipBoxWidth = 240;
    constexpr int titleControlGap = 8;
    constexpr int titleCounterWidth = 44;
    constexpr int titleRightStripWidth = titleCounterWidth + titleControlGap
                                         + titleClipBoxWidth + titleControlGap
                                         + titleChipWidth + titleChipGap + titleChipWidth
                                         + titleChipGap + titleChipWidth;

    struct WindowSize
    {
        int width = preferredWidth;
        int height = preferredHeight;
    };

    inline WindowSize defaultWindowSize() noexcept
    {
        return { preferredWidth, preferredHeight };
    }

    /** Missing keys (0), negatives and absurd values fall back to the preferred size. */
    inline bool isPlausibleSavedDimension (int value) noexcept
    {
        return value > 0 && value <= maxPlausibleSavedDimension;
    }

    inline WindowSize readSavedWindowSize (int savedWidth, int savedHeight) noexcept
    {
        if (! isPlausibleSavedDimension (savedWidth) || ! isPlausibleSavedDimension (savedHeight))
            return defaultWindowSize();

        return { savedWidth, savedHeight };
    }

    /** Clamps a desired size to [min 840x560 ... overlay area]. When the overlay
        itself is smaller than the minimum the overlay wins (never exceeds the
        parent; the minimum yields to the available area). */
    inline WindowSize clampWindowSize (WindowSize desired, int overlayWidth,
                                       int overlayHeight) noexcept
    {
        const int maxW = std::max (0, overlayWidth);
        const int maxH = std::max (0, overlayHeight);
        const int minW = std::min (minWidth, maxW);
        const int minH = std::min (minHeight, maxH);

        return { std::clamp (desired.width, minW, maxW),
                 std::clamp (desired.height, minH, maxH) };
    }

    //==============================================================================
    // Source, clip formatting and chain view model
    enum class Source
    {
        Track,
        Clip,
        Master
    };

    struct TitleRowLayout
    {
        juce::Rectangle<int> titleText;
        juce::Rectangle<int> trackChip;
        juce::Rectangle<int> clipChip;
        juce::Rectangle<int> masterChip;
        juce::Rectangle<int> clipBox;
        juce::Rectangle<int> counter;
        bool clipControlsVisible = false;
    };

    /** Splits the painted title row into the title text area and the right-hand
        control strip. The strip is removed from the RIGHT of the row (never laid
        out over the title text). */
    inline TitleRowLayout layoutTitleRow (juce::Rectangle<int> titleArea, Source source)
    {
        TitleRowLayout layout;
        layout.clipControlsVisible = source == Source::Clip;

        auto row = titleArea;

        if (row.getWidth() <= 0)
        {
            layout.titleText = row;
            return layout;
        }

        const int stripWidth = std::min (titleRightStripWidth, row.getWidth());
        auto strip = row.removeFromRight (stripWidth);
        layout.titleText = row;

        layout.trackChip = strip.removeFromLeft (titleChipWidth)
                               .withSizeKeepingCentre (titleChipWidth, 24);
        strip.removeFromLeft (titleChipGap);
        layout.clipChip = strip.removeFromLeft (titleChipWidth)
                              .withSizeKeepingCentre (titleChipWidth, 24);
        strip.removeFromLeft (titleChipGap);
        layout.masterChip = strip.removeFromLeft (titleChipWidth)
                                .withSizeKeepingCentre (titleChipWidth, 24);
        strip.removeFromLeft (titleControlGap);
        layout.clipBox = strip.removeFromLeft (titleClipBoxWidth)
                             .withSizeKeepingCentre (titleClipBoxWidth, 24);
        strip.removeFromLeft (titleControlGap);
        layout.counter = strip.removeFromLeft (titleCounterWidth)
                             .withSizeKeepingCentre (titleCounterWidth, 18);

        return layout;
    }

    /** `M:SS.s` (minutes unbounded); negatives/NaN clamp to 0. */
    inline juce::String formatClipTime (double seconds)
    {
        if (! std::isfinite (seconds) || seconds < 0.0)
            seconds = 0.0;

        const auto totalTenths = (juce::int64) std::llround (seconds * 10.0);
        const auto minutes = totalTenths / 600;
        const auto secs = (totalTenths / 10) % 60;
        const auto tenths = totalTenths % 10;

        return juce::String::formatted ("%lld:%02lld.%lld", (long long) minutes, (long long) secs,
                                        (long long) tenths);
    }

    /** `<name>  M:SS.s-M:SS.s` (ASCII dash; a MIDI clip carries the disabled suffix). */
    inline juce::String clipItemLabel (const juce::String& name, double startSeconds,
                                       double endSeconds, bool isMidi = false)
    {
        auto label = name + "  " + formatClipTime (startSeconds) + "-"
                     + formatClipTime (endSeconds);

        if (isMidi)
            label << tr (TextKey::Fx_MidiNoPlugins);

        return label;
    }

    /** `vendor / name`, or just `name` when the vendor is empty. */
    inline juce::String externalLabel (const juce::String& vendor, const juce::String& name)
    {
        const auto v = vendor.trim();
        return v.isNotEmpty() ? v + " / " + name : name;
    }

    /** Format badge: `VST` for empty/VST*, `AU` for AudioUnit/AU, `LV2` for LV2;
        a missing plugin always reads `Missing`. */
    inline juce::String externalBadge (const juce::String& format, bool missing)
    {
        if (missing)
            return tr (TextKey::Fx_BadgeMissing);

        const auto f = format.trim().toUpperCase();

        if (f.isEmpty() || f.startsWith ("VST"))
            return "VST";

        if (f == "AU" || f.contains ("AUDIOUNIT") || f.contains ("AUDIO UNIT"))
            return "AU";

        if (f.startsWith ("LV2"))
            return "LV2";

        return f;
    }

    struct BuiltinRef
    {
        juce::String typeId;
        juce::String displayName;
        bool enabled = true;   ///< P1-4: false = bypassed (`Plugin::isEnabled()`)
    };

    struct ExternalRef
    {
        juce::String vendor;
        juce::String name;
        juce::String format;
        bool missing = false;
        bool enabled = true;   ///< P1-4: false = bypassed
        bool isInstrument = false;   ///< P2-2d: synth/instrument (no Automation view)
    };

    struct ChainEntry
    {
        bool builtin = false;
        bool missing = false;
        int index = 0;          ///< built-in index OR external-plugin index (in its own list)
        juce::String typeId;    ///< built-in type id (empty for external)
        juce::String label;
        juce::String badge;
        juce::String format;    ///< hosted plugin format (empty for built-in)
        bool enabled = true;    ///< P1-4: false = bypassed (dimmed row)
        juce::String vendor;    ///< external identity (empty for built-in)
        juce::String name;      ///< external identity (empty for built-in)
        bool isInstrument = false;   ///< P2-2d: no Automation view / AUTO badge
    };

    /** Engine order: all built-ins first, then hosted plugins. */
    inline std::vector<ChainEntry> buildChain (const std::vector<BuiltinRef>& builtins,
                                               const std::vector<ExternalRef>& externals)
    {
        std::vector<ChainEntry> entries;
        entries.reserve (builtins.size() + externals.size());

        for (const auto& b : builtins)
        {
            ChainEntry e;
            e.builtin = true;
            e.index = (int) entries.size();
            e.typeId = b.typeId;
            e.label = b.displayName.isNotEmpty() ? b.displayName : b.typeId;
            e.badge = tr (TextKey::Fx_BadgeBuiltIn);
            e.enabled = b.enabled;
            entries.push_back (std::move (e));
        }

        for (const auto& x : externals)
        {
            ChainEntry e;
            e.builtin = false;
            e.index = (int) entries.size() - (int) builtins.size();
            e.missing = x.missing;
            e.format = x.format;
            e.vendor = x.vendor;
            e.name = x.name;
            e.label = externalLabel (x.vendor, x.name);
            e.badge = externalBadge (x.format, x.missing);
            e.enabled = x.enabled;
            e.isInstrument = x.isInstrument;
            entries.push_back (std::move (e));
        }

        return entries;
    }

    inline juce::String titleText (int trackIndex, const juce::String& trackName)
    {
        if (trackIndex < 0)
            return "FX";

        auto text = "FX - TRK " + juce::String (trackIndex + 1);

        if (trackName.isNotEmpty())
            text << " " << trackName;

        return text;
    }

    inline juce::String masterTitle()
    {
        return tr (TextKey::Fx_TitleMaster);
    }

    inline juce::String sourceHint (Source source, int trackIndex)
    {
        if (source == Source::Master)
            return tr (TextKey::Fx_SourceHintMaster);

        if (source == Source::Clip)
            return tr (TextKey::Fx_SourceHintClip);

        return tr (TextKey::Fx_SourceHintTrack,
                   { { "n", juce::String (juce::jmax (0, trackIndex) + 1) } });
    }

    inline juce::String chainCaption (Source source, int count,
                                      int limit = clipPluginLimit)
    {
        const auto n = juce::jmax (0, count);

        if (source == Source::Master)
            return tr (TextKey::Fx_ChainCaptionMaster, { { "n", juce::String (n) } });

        if (source == Source::Clip)
            return tr (TextKey::Fx_ChainCaptionClip,
                       { { "n", juce::String (n) }, { "limit", juce::String (limit) } });

        return tr (TextKey::Fx_ChainCaptionTrack, { { "n", juce::String (n) } });
    }

    inline juce::String counterText (int count)
    {
        return juce::String (juce::jmax (0, count)) + "/" + juce::String (clipPluginLimit);
    }

    inline juce::String counterTooltip (int count)
    {
        return tr (TextKey::Fx_CounterTooltip,
                   { { "n", juce::String (juce::jmax (0, count)) },
                     { "limit", juce::String (clipPluginLimit) } });
    }

    inline bool isAtClipLimit (int engineCount, int limit = clipPluginLimit) noexcept
    {
        return engineCount >= limit;
    }

    /** Only clips have the 5-plugin limit; tracks are unlimited. */
    inline bool sourceAtLimit (Source source, int clipEngineCount,
                               int limit = clipPluginLimit) noexcept
    {
        return source == Source::Clip && isAtClipLimit (clipEngineCount, limit);
    }

    inline juce::String emptyChainTitle (Source source)
    {
        if (source == Source::Master)
            return tr (TextKey::Fx_EmptyChainTitleMaster);

        return source == Source::Clip ? tr (TextKey::Fx_EmptyChainTitleClip)
                                      : tr (TextKey::Fx_EmptyChainTitleTrack);
    }

    inline juce::String emptyChainBody()
    {
        return tr (TextKey::Fx_EmptyChainBody);
    }

    //==============================================================================
    // Editor slot key (the in-window editor is recreated only when this changes)
    struct EditorKey
    {
        Source source = Source::Track;
        int trackIndex = -1;
        juce::String clipId;    ///< stable clip id (Clip only)
        bool builtin = false;
        int index = -1;
        juce::String typeId;    ///< built-in type id (empty for external)

        bool isValid() const noexcept
        {
            if (source == Source::Master)
                return index >= 0;

            return trackIndex >= 0 && index >= 0
                   && (source == Source::Track || clipId.isNotEmpty());
        }
    };

    inline bool operator== (const EditorKey& a, const EditorKey& b)
    {
        return a.source == b.source && a.trackIndex == b.trackIndex
               && a.clipId == b.clipId && a.builtin == b.builtin && a.index == b.index
               && a.typeId == b.typeId;
    }

    inline bool operator!= (const EditorKey& a, const EditorKey& b)
    {
        return ! (a == b);
    }

    //==============================================================================
    // Right-hand state machine
    enum class PanelState
    {
        NoSession,
        NoTrack,
        NoAudioClips,
        EmptyChain,
        Builtin,
        EmbeddedEditor,
        SeparateWindow,
        NoInWindowEditor,
        EditorError,
        Missing
    };

    struct PanelInputs
    {
        bool hasSession = false;
        bool hasTrack = false;
        Source source = Source::Track;
        bool clipAvailable = true;      ///< Clip source: an audio clip is resolved
        bool hasSelection = false;
        bool selectedBuiltin = false;
        bool selectedMissing = false;
        bool hasEmbeddedEditor = false;
        bool editorWindowOpen = false;
        bool editorCreateFailed = false;
    };

    inline PanelState decidePanelState (const PanelInputs& in) noexcept
    {
        if (! in.hasSession)
            return PanelState::NoSession;

        if (in.source != Source::Master && ! in.hasTrack)
            return PanelState::NoTrack;

        if (in.source == Source::Clip && ! in.clipAvailable)
            return PanelState::NoAudioClips;

        if (! in.hasSelection)
            return PanelState::EmptyChain;

        if (in.selectedBuiltin)
            return PanelState::Builtin;

        if (in.selectedMissing)
            return PanelState::Missing;

        if (in.editorWindowOpen)
            return PanelState::SeparateWindow;

        if (in.editorCreateFailed)
            return PanelState::EditorError;

        if (in.hasEmbeddedEditor)
            return PanelState::EmbeddedEditor;

        return PanelState::NoInWindowEditor;
    }

    inline juce::String panelTitle (PanelState state, Source source)
    {
        switch (state)
        {
            case PanelState::NoSession:        return tr (TextKey::Common_NoOpenSession);
            case PanelState::NoTrack:          return tr (TextKey::Fx_PanelNoTrack);
            case PanelState::NoAudioClips:     return tr (TextKey::Fx_PanelNoAudioClips);
            case PanelState::EmptyChain:       return emptyChainTitle (source);
            case PanelState::SeparateWindow:   return tr (TextKey::Fx_PanelSeparateWindow);
            case PanelState::NoInWindowEditor: return tr (TextKey::Fx_NoInWindowEditorTitle);
            case PanelState::EditorError:      return tr (TextKey::Fx_EditorErrorTitle);
            case PanelState::Missing:          return tr (TextKey::Fx_MissingTitle);
            case PanelState::Builtin:
            case PanelState::EmbeddedEditor:
            default:                           return {};
        }
    }

    inline juce::String panelBody (PanelState state)
    {
        switch (state)
        {
            case PanelState::NoAudioClips:
                return tr (TextKey::Fx_NoAudioClipsBody);

            case PanelState::EmptyChain:
                return emptyChainBody();

            case PanelState::NoInWindowEditor:
                return tr (TextKey::Fx_NoInWindowEditorBody);

            case PanelState::Missing:
                return tr (TextKey::Fx_MissingBody);

            case PanelState::NoSession:
            case PanelState::NoTrack:
            case PanelState::Builtin:
            case PanelState::EmbeddedEditor:
            case PanelState::SeparateWindow:
            case PanelState::EditorError:
            default:
                return {};
        }
    }

    /** True when the state draws the bordered card (vs. plain centred hint). */
    inline bool panelIsCard (PanelState state) noexcept
    {
        return state == PanelState::NoAudioClips || state == PanelState::SeparateWindow
               || state == PanelState::NoInWindowEditor || state == PanelState::EditorError
               || state == PanelState::Missing;
    }

    inline juce::String footerText (PanelState state)
    {
        if (state == PanelState::Builtin)
            return tr (TextKey::Fx_FooterBuiltin);

        if (state == PanelState::EmbeddedEditor || state == PanelState::SeparateWindow)
            return tr (TextKey::Fx_FooterNativeEditor);

        return {};
    }

    //==============================================================================
    // Action enablement
    struct ActionEnablement
    {
        bool chainList = false;
        bool builtinBox = false;
        bool addBuiltin = false;
        bool addPlugin = false;
        bool remove = false;
        bool close = false;
    };

    inline ActionEnablement computeActionEnablement (bool hasSource, bool busy,
                                                     int builtinItemCount, bool hasSelection,
                                                     bool atLimit) noexcept
    {
        const bool items = builtinItemCount > 0;

        ActionEnablement e;
        e.chainList  = hasSource && ! busy;
        e.builtinBox = hasSource && ! busy && items && ! atLimit;
        e.addBuiltin = hasSource && ! busy && items && ! atLimit;
        e.addPlugin  = hasSource && ! busy && ! atLimit;
        e.remove     = hasSource && ! busy && hasSelection;
        e.close      = ! busy;
        return e;
    }

    inline bool canOpenInWindow (bool selectedExternal, bool selectedMissing, bool windowOpen,
                                 bool busy) noexcept
    {
        return selectedExternal && ! selectedMissing && ! windowOpen && ! busy;
    }

    inline bool canInsertFromPicker (bool hasSelection, bool sourceAtLimitNow,
                                     bool busy) noexcept
    {
        return hasSelection && ! sourceAtLimitNow && ! busy;
    }

    /** Whether the selected plugin's editor may be created on this refresh. A
        missing plugin never creates one; a missing -> available transition (same
        EditorKey) must not stay blocked by the previous attempt. */
    inline bool shouldAttemptEditor (bool selectedMissing, bool windowOpen,
                                     bool alreadyAttempted) noexcept
    {
        return ! selectedMissing && ! windowOpen && ! alreadyAttempted;
    }

    inline juce::String pickerTitle (Source source, int trackIndex,
                                     const juce::String& trackName,
                                     const juce::String& clipName);

    /** The insert target captured when the plugin picker opens. The picker is
        modal but the Session can still change beneath it (a clip disappears, a
        track is removed), so Insert always goes to the captured target, never to
        whichever source/track happens to be current when Insert is pressed. */
    struct PickerTarget
    {
        bool valid = false;
        Source source = Source::Track;
        int trackIndex = -1;
        juce::String clipId;
        int clipIndex = -1;
        juce::String title;
    };

    inline PickerTarget makePickerTarget (Source source, int trackIndex,
                                          const juce::String& clipId, int clipIndex,
                                          const juce::String& trackName,
                                          const juce::String& clipName)
    {
        PickerTarget target;
        target.source = source;
        target.trackIndex = trackIndex;
        target.clipId = source == Source::Clip ? clipId : juce::String();
        target.clipIndex = source == Source::Clip ? clipIndex : -1;
        target.valid = source == Source::Master
                       || (trackIndex >= 0
                           && (source == Source::Track
                               || (source == Source::Clip && clipId.isNotEmpty())));
        target.title = pickerTitle (source, trackIndex, trackName, clipName);
        return target;
    }

    /** Validates a captured picker target against the CURRENT session. An empty
        result means the insert may proceed (Clip uses `resolvedClipIndex`). */
    inline juce::String pickerTargetError (const PickerTarget& target, bool hasSession,
                                           int numTracks, int resolvedClipIndex,
                                           bool resolvedClipIsAudio)
    {
        if (! hasSession)
            return tr (TextKey::Common_NoOpenSession);

        if (! target.valid)
            return tr (TextKey::Fx_PickerTargetNoTarget);

        if (target.source == Source::Master)
            return {};

        if (target.trackIndex < 0 || target.trackIndex >= numTracks)
            return tr (TextKey::Fx_PickerTargetNoTrack);

        if (target.source == Source::Clip)
        {
            if (target.clipId.isEmpty())
                return tr (TextKey::Fx_PickerTargetNoClip);

            if (resolvedClipIndex < 0 || ! resolvedClipIsAudio)
                return tr (TextKey::Fx_PickerTargetClipGone);
        }

        return {};
    }

    inline juce::String pickerTitle (Source source, int trackIndex,
                                     const juce::String& trackName,
                                     const juce::String& clipName)
    {
        if (source == Source::Master)
            return tr (TextKey::Fx_PickerTitleMaster);

        if (source == Source::Clip)
            return tr (TextKey::Fx_PickerTitleClip, { { "name", clipName } });

        auto text = tr (TextKey::Fx_PickerTitleTrack,
                        { { "n", juce::String (juce::jmax (0, trackIndex) + 1) } });

        if (trackName.isNotEmpty())
            text << " " << trackName;

        return text;
    }

    inline juce::String pickerEmptyText()
    {
        return tr (TextKey::Fx_PickerEmpty);
    }

    inline juce::String pickerHint()
    {
        return tr (TextKey::Fx_PickerHint);
    }

    inline juce::String scanningText (int knownCount)
    {
        return tr (TextKey::Fx_ScanningText,
                   { { "n", juce::String (juce::jmax (0, knownCount)) } });
    }

    inline juce::String pickerItemLabel (const juce::String& vendor, const juce::String& name,
                                         const juce::String& format)
    {
        auto label = externalLabel (vendor, name);

        if (format.isNotEmpty())
            label << "  (" << format << ")";

        return label;
    }

    //==============================================================================
    // Editor host layout (fixed native size vs. resizable within its constrainer)
    //
    // P0-1 (fit-or-hide): the native editor view (VST3/AU NSView, XEmbed, HWND) is
    // drawn by the OS above the JUCE component tree, so a Viewport can NOT clip it.
    // The editor is therefore either shown WHOLLY inside the viewport or hidden:
    //   * the editor container never exceeds the viewport (no editor scroll),
    //   * `fit` is true only when the fixed editor (or the resizable minimum) fits
    //     inside `viewport - 2 * inset`,
    //   * when `! fit` the panel hides the embedded editor (`setVisible(false)`,
    //     the slot keeps ownership) and shows the "does not fit" card instead.
    struct EditorHostLayout
    {
        int containerWidth = 0;
        int containerHeight = 0;
        int editorX = 0;
        int editorY = 0;
        int editorWidth = 0;
        int editorHeight = 0;
        bool fit = false;
    };

    inline EditorHostLayout layoutEditorHost (int viewportWidth, int viewportHeight,
                                              int nativeWidth, int nativeHeight, bool resizable,
                                              int constrainerMinWidth, int constrainerMinHeight,
                                              int constrainerMaxWidth, int constrainerMaxHeight,
                                              int inset = editorInset) noexcept
    {
        const int vw = std::max (0, viewportWidth);
        const int vh = std::max (0, viewportHeight);
        const int safeInset = std::max (0, inset);

        EditorHostLayout layout;
        layout.containerWidth = vw;
        layout.containerHeight = vh;

        if (resizable)
        {
            const int minW = std::max (1, constrainerMinWidth > 0 ? constrainerMinWidth : 40);
            const int minH = std::max (1, constrainerMinHeight > 0 ? constrainerMinHeight : 40);
            const int maxW = constrainerMaxWidth > 0 ? std::max (minW, constrainerMaxWidth)
                                                     : 0x3fffffff;
            const int maxH = constrainerMaxHeight > 0 ? std::max (minH, constrainerMaxHeight)
                                                      : 0x3fffffff;

            const int availW = std::max (0, vw - 2 * safeInset);
            const int availH = std::max (0, vh - 2 * safeInset);

            const int w = std::clamp (availW, minW, maxW);
            const int h = std::clamp (availH, minH, maxH);

            layout.editorWidth = w;
            layout.editorHeight = h;
            layout.editorX = safeInset;
            layout.editorY = safeInset;
            layout.fit = (w + 2 * safeInset <= vw) && (h + 2 * safeInset <= vh);
        }
        else
        {
            const int w = std::max (1, nativeWidth);
            const int h = std::max (1, nativeHeight);

            layout.editorWidth = w;
            layout.editorHeight = h;

            const bool fitsWidth = w + 2 * safeInset <= vw;
            const bool fitsHeight = h + 2 * safeInset <= vh;
            layout.editorX = fitsWidth ? (vw - w) / 2 : safeInset;
            layout.editorY = safeInset;
            layout.fit = fitsWidth && fitsHeight;
        }

        return layout;
    }

    /** What the FX panel does with the editor host on this layout: the editor is
        visible only when it fits wholly in the viewport; otherwise it is hidden
        (never destroyed) and the "does not fit" card (with Open in window) is
        shown instead. */
    struct EditorHostPresentation
    {
        bool editorVisible = false;
        bool showFitCard = false;
    };

    inline EditorHostPresentation presentEditorHost (bool hasEditor,
                                                     const EditorHostLayout& layout) noexcept
    {
        EditorHostPresentation presentation;
        presentation.editorVisible = hasEditor && layout.fit;
        presentation.showFitCard = hasEditor && ! layout.fit;
        return presentation;
    }

    /** True when an editor that resized ITSELF (resizable plugin inside its
        constrainer) still fits wholly inside the viewport with the inset. */
    inline bool editorBoundsFitViewport (juce::Rectangle<int> editorBounds, int viewportWidth,
                                         int viewportHeight, int inset = editorInset) noexcept
    {
        const int vw = std::max (0, viewportWidth);
        const int vh = std::max (0, viewportHeight);
        const int safeInset = std::max (0, inset);

        return editorBounds.getWidth() > 0 && editorBounds.getHeight() > 0
               && editorBounds.getX() >= 0 && editorBounds.getY() >= 0
               && editorBounds.getRight() <= vw && editorBounds.getBottom() <= vh
               && editorBounds.getWidth() + 2 * safeInset <= vw
               && editorBounds.getHeight() + 2 * safeInset <= vh;
    }

    /** Card title when the embedded editor is larger than the FX viewport. */
    inline juce::String editorTooLargeTitle (int width, int height)
    {
        return tr (TextKey::Fx_EditorTooLargeTitle,
                   { { "w", juce::String (juce::jmax (0, width)) },
                     { "h", juce::String (juce::jmax (0, height)) } });
    }

    inline juce::String editorTooLargeBody()
    {
        return tr (TextKey::Fx_EditorTooLargeBody);
    }

    //==============================================================================
    // Status / notice strings
    inline juce::String removedStatus (const juce::String& label, const juce::String& undoKey)
    {
        return tr (TextKey::Fx_RemovedStatus,
                   { { "label", label }, { "key", undoKey } });
    }

    inline juce::String addedStatus (const juce::String& label)
    {
        return tr (TextKey::Fx_AddedStatus, { { "label", label } });
    }

    inline juce::String clipGoneNotice()
    {
        return tr (TextKey::Fx_ClipGoneNotice);
    }

    inline juce::String clipLimitNotice()
    {
        return tr (TextKey::Fx_ClipLimitNotice);
    }

    inline juce::String clipLimitTooltip()
    {
        return tr (TextKey::Fx_ClipLimitTooltip);
    }

    inline juce::String busyText()
    {
        return tr (TextKey::Fx_BusyText);
    }
} // namespace rrs::fxwin
