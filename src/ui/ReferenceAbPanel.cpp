// raw-radio-studio — Reference A/B panel (see header; P4-3c).

#include "ReferenceAbPanel.h"

#include "BrandColours.h"
#include "BrandFonts.h"

#include <cmath>

namespace rrs
{
    namespace
    {
        juce::String chipLabel (abrefui::AbPanelAction action, const abrefui::AbPanelState& state)
        {
            switch (action)
            {
                case abrefui::AbPanelAction::scopeSession:   return tr (TextKey::Ab_ScopeSession);
                case abrefui::AbPanelAction::scopeSelection: return tr (TextKey::Ab_ScopeSelection);
                case abrefui::AbPanelAction::toggleMix:      return tr (TextKey::Ab_ToggleMix);
                case abrefui::AbPanelAction::toggleRef:      return tr (TextKey::Ab_ToggleRef);
                case abrefui::AbPanelAction::measure:        return tr (TextKey::Ab_Measure);
                case abrefui::AbPanelAction::cancel:         return tr (TextKey::Common_Cancel);
                case abrefui::AbPanelAction::clear:          return tr (TextKey::Ab_Clear);
                case abrefui::AbPanelAction::loadDefault:    return tr (TextKey::Ab_LoadDefault);
                case abrefui::AbPanelAction::chooseFile:
                    return state.hasReference ? tr (TextKey::Ab_Choose)
                                              : tr (TextKey::Ab_ChooseEmpty);
                case abrefui::AbPanelAction::none:           break;
            }

            return {};
        }

        bool samePanelState (const abrefui::AbPanelState& a, const abrefui::AbPanelState& b) noexcept
        {
            return a.hasEdit == b.hasEdit && a.concertMode == b.concertMode
                   && a.hasAudioTracks == b.hasAudioTracks
                   && a.hasReference == b.hasReference && a.loadError == b.loadError
                   && a.measurementError == b.measurementError && a.exportBusy == b.exportBusy
                   && a.selectionAvailable == b.selectionAvailable
                   && a.defaultAvailable == b.defaultAvailable
                   && a.hasFileName == b.hasFileName && a.source == b.source
                   && a.mode == b.mode && a.comparisonValid == b.comparisonValid
                   && a.locked == b.locked && a.cancelRequested == b.cancelRequested
                   && a.progress == b.progress;
        }

        void drawCompactFolderIcon (juce::Graphics& g, juce::Rectangle<int> area, juce::Colour colour)
        {
            const auto r = area.toFloat().reduced ((float) area.getWidth() * 0.30f,
                                                   (float) area.getHeight() * 0.32f);
            juce::Path path;
            path.startNewSubPath (r.getX(), r.getY() + 2.0f);
            path.lineTo (r.getX() + r.getWidth() * 0.42f, r.getY() + 2.0f);
            path.lineTo (r.getX() + r.getWidth() * 0.52f, r.getY() + 3.5f);
            path.lineTo (r.getRight(), r.getY() + 3.5f);
            path.lineTo (r.getRight(), r.getBottom());
            path.lineTo (r.getX(), r.getBottom());
            path.closeSubPath();
            g.setColour (colour);
            g.strokePath (path, juce::PathStrokeType (1.2f));
        }
    }

    ReferenceAbPanel::ReferenceAbPanel (Session& sessionRef)
        : session (sessionRef)
    {
        setWantsKeyboardFocus (false);
        setMouseClickGrabsKeyboardFocus (false);
        session.addChangeListener (this);
        syncFromSession();
        startTimerHz (15);
    }

    ReferenceAbPanel::~ReferenceAbPanel()
    {
        stopTimer();
        session.removeChangeListener (this);
    }

    void ReferenceAbPanel::setExportBusy (bool busy)
    {
        if (exportBusy == busy)
            return;

        exportBusy = busy;
        syncFromSession();
    }

    void ReferenceAbPanel::showLoadError (const juce::String& error)
    {
        localLoadError = error;
        syncFromSession();
    }

    void ReferenceAbPanel::resetReferenceLocalState()
    {
        pinned.reset();
        lastSyncedPinned.reset();
        comparisonScope.reset();
        cancelRequested = false;
        pending.reset();
        localLoadError.clear();
        measurementError.clear();
        lastReportedInfoError.clear();
        haveLastReference = false;
        lastReferenceFile.clear();
        lastReferenceSource = -1;
        frozenProgress = 0.0f;
    }

    juce::String ReferenceAbPanel::effectiveLoadErrorText (
        const ab_reference::AbReferenceInfo& info) const
    {
        // m1: once the reference is gone (async loader failure), its info.error
        // is authoritative — a stale local load error must not mask it.
        if (! session.hasAbReference() && info.error.isNotEmpty())
            return info.error;

        return localLoadError.isNotEmpty() ? localLoadError : info.error;
    }

    void ReferenceAbPanel::syncFromSession()
    {
        const int serial = session.getSessionSerial();

        if (serial != lastSessionSerial)
        {
            lastSessionSerial = serial;
            resetReferenceLocalState();
        }

        const auto previousInfo = cachedInfo;
        cachedInfo = session.getAbReferenceInfo();
        cachedComparison = session.getAbComparison();

        abrefui::AbPanelState next;
        next.hasEdit = session.getEdit() != nullptr;
        next.concertMode = session.isConcertRecordingSession();
        next.hasAudioTracks = session.getNumAudioTracks() > 0;
        next.hasReference = session.hasAbReference();

        const auto infoPath = cachedInfo.file.getFullPathName();
        const bool infoFilePresent = infoPath.isNotEmpty();
        const int sourceIndex = (int) cachedInfo.source;

        if (next.hasReference)
        {
            if (! haveLastReference || infoPath != lastReferenceFile
                || sourceIndex != lastReferenceSource)
            {
                // New reference (or first sight): reset the span/scope pin and
                // stale errors; Session already cleared its comparison.
                pinned.reset();
                comparisonScope.reset();
                localLoadError.clear();
                measurementError.clear();
                haveLastReference = true;
                lastReferenceFile = infoPath;
                lastReferenceSource = sourceIndex;
            }
        }
        else if (haveLastReference)
        {
            // The reference went away (Clear, loader failure or session change).
            pinned.reset();
            comparisonScope.reset();
            haveLastReference = false;
            lastReferenceFile.clear();
            lastReferenceSource = -1;

            if (! session.isEditLockedByAbMeasurement())
            {
                pending.reset();
                cancelRequested = false;
            }
        }

        const bool locked = session.isEditLockedByAbMeasurement();

        if (! locked && cancelRequested)
            cancelRequested = false;

        const auto infoError = cachedInfo.error;

        if (! next.hasReference && infoError.isNotEmpty())
            localLoadError.clear();

        next.loadError = ! next.hasReference
                         && (infoError.isNotEmpty() || localLoadError.isNotEmpty());
        next.measurementError = measurementError.isNotEmpty();
        next.exportBusy = exportBusy;
        next.selectionAvailable = session.hasSelection();
        // M1: a pinned Selection must not "resurrect" when a new selection
        // appears later — losing the selection clears the pin (resolveScope).
        pinned = abrefui::resolveScope (next.selectionAvailable, pinned).pinned;
        const bool pinnedChanged = lastSyncedPinned != pinned;
        lastSyncedPinned = pinned;
        next.defaultAvailable = session.isConcertSession()
                                && session.getStudioProject() != nullptr;

        if (infoFilePresent)
        {
            next.source = cachedInfo.source;
            next.hasFileName = true;
        }

        next.mode = session.getAbMonitorMode();
        next.comparisonValid = cachedComparison.valid;
        next.locked = locked;
        next.cancelRequested = cancelRequested;

        if (locked)
        {
            if (cancelRequested)
            {
                next.progress = frozenProgress;
            }
            else
            {
                const float progress = session.getAbMeasurementProgress();
                const float clamped = std::isfinite (progress)
                                          ? juce::jlimit (0.0f, 1.0f, progress)
                                          : 0.0f;
                next.progress = clamped;
                frozenProgress = clamped;
            }
        }
        else
        {
            next.progress = 0.0f;
        }

        const auto oldState = state;
        const auto oldLayout = layout;
        const auto oldRow2 = row2Text;
        const bool oldRow2Error = row2IsError;
        const auto oldDeltas = deltasText;
        const auto oldMeta = metaText;
        const auto oldFileName = fileNameText;
        const auto oldProvenanceTip = provenanceTipText;
        const auto oldInfoPath = previousInfo.file.getFullPathName();

        state = next;
        layout = abrefui::layout (getLocalBounds(), state);

        abrefui::AbStatusInputs inputs;
        inputs.kind = abrefui::panelKind (state);
        inputs.hasReference = state.hasReference;
        inputs.measurementError = measurementError;
        inputs.loadErrorText = effectiveLoadErrorText (cachedInfo);
        inputs.comparison = cachedComparison;
        inputs.info = cachedInfo;
        inputs.comparisonScope = comparisonScope.value_or (
            abrefui::resolveScope (state.selectionAvailable, pinned).scope);

        if (pending.has_value())
        {
            inputs.pendingStart = pending->startSeconds;
            inputs.pendingEnd = pending->endSeconds;
            inputs.pendingScope = pending->scope;
        }
        else
        {
            inputs.pendingStart = 0.0;
            inputs.pendingEnd = session.getEdit() != nullptr
                                    ? session.getEdit()->getLength().inSeconds()
                                    : 0.0;
            inputs.pendingScope = abrefui::resolveScope (state.selectionAvailable, pinned).scope;
        }

        inputs.progress = state.progress;

        const auto rows = abrefui::composeRows (inputs);
        row2Text = rows.row2;
        row2IsError = rows.row2IsError;
        deltasText = rows.deltas;
        metaText = rows.meta;
        row2TooltipText = rows.row2;
        fileNameText = infoFilePresent ? cachedInfo.file.getFileName() : juce::String();
        provenanceTipText = infoFilePresent ? abrefui::provenanceTip (cachedInfo)
                                            : juce::String();
        row3Layout = abrefui::layoutRow3 (layout.row3, deltasText, metaText);

        const bool changed = ! samePanelState (oldState, state) || oldLayout.panel != layout.panel
                             || oldRow2 != row2Text || oldRow2Error != row2IsError
                             || oldDeltas != deltasText || oldMeta != metaText
                             || oldFileName != fileNameText
                             || oldProvenanceTip != provenanceTipText
                             || oldInfoPath != infoPath
                             || pinnedChanged;

        if (changed)
        {
            ++syncChangeCount;
            repaint();
        }

        // m3: an asynchronous loader failure (info.error, no local load error)
        // is reported to the status line exactly once per error text.
        const bool asyncLoadError = ! next.hasReference && infoError.isNotEmpty()
                                    && localLoadError.isEmpty()
                                    && infoError != lastReportedInfoError;

        if (next.hasReference || infoError.isEmpty())
            lastReportedInfoError.clear();

        if (asyncLoadError && onStatus != nullptr)
        {
            lastReportedInfoError = infoError;
            onStatus (abrefui::loadFailedLine (infoError), true);
        }
    }

    void ReferenceAbPanel::resized()
    {
        syncFromSession();
    }

    void ReferenceAbPanel::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        syncFromSession();
    }

    void ReferenceAbPanel::timerCallback()
    {
        syncFromSession();
    }

    void ReferenceAbPanel::handleMeasurementDone (bool ok, const juce::String& error)
    {
        const auto scope = pending.has_value()
                               ? pending->scope
                               : abrefui::resolveScope (session.hasSelection(), pinned).scope;
        pending.reset();
        cancelRequested = false;

        switch (abrefui::classifyMeasurementDone (ok, error))
        {
            case abrefui::MeasurementDoneKind::success:
                measurementError.clear();
                comparisonScope = scope;

                if (onStatus != nullptr)
                    onStatus (abrefui::measuredStatus (session.getAbComparison()), false);
                break;

            case abrefui::MeasurementDoneKind::cancelled:
                if (onStatus != nullptr)
                    onStatus (abrefui::cancelledStatus(), false);
                break;

            case abrefui::MeasurementDoneKind::error:
                measurementError = error;

                if (onStatus != nullptr)
                    onStatus (abrefui::failedLine (error), true);
                break;
        }

        syncFromSession();
    }

    bool ReferenceAbPanel::loadDefaultReference()
    {
        syncFromSession();

        if (! abrefui::actionEnabled (abrefui::AbPanelAction::loadDefault, state))
            return false;

        if (! session.isConcertSession() || session.getStudioProject() == nullptr)
            return false;

        const auto root = session.getStudioProject()->getRoot();
        ab_reference::AbSource source = ab_reference::AbSource::userFile;
        juce::String error;
        const auto file = ab_reference::findDefaultAbReference (root, &source, &error);

        if (file == juce::File())
        {
            showLoadError (error);

            if (onStatus != nullptr)
                onStatus (abrefui::loadFailedLine (error), true);

            syncFromSession();
            return false;
        }

        return loadReferenceFile (file, source);
    }

    bool ReferenceAbPanel::loadReferenceFile (const juce::File& file,
                                              ab_reference::AbSource source)
    {
        syncFromSession();

        if (! abrefui::actionEnabled (abrefui::AbPanelAction::chooseFile, state))
            return false;

        juce::String error;

        if (session.loadAbReference (file, error, source))
        {
            localLoadError.clear();
            measurementError.clear();
            pending.reset();
            cancelRequested = false;
            pinned.reset();
            comparisonScope.reset();

            if (onStatus != nullptr)
                onStatus (abrefui::loadedStatus (file.getFileName()), false);

            syncFromSession();
            return true;
        }

        showLoadError (error);

        if (onStatus != nullptr)
            onStatus (abrefui::loadFailedLine (error), true);

        syncFromSession();
        return false;
    }

    void ReferenceAbPanel::performAction (abrefui::AbPanelAction action)
    {
        if (action == abrefui::AbPanelAction::none)
            return;

        syncFromSession();

        if (! abrefui::actionEnabled (action, state))
            return;

        switch (action)
        {
            case abrefui::AbPanelAction::loadDefault:
                if (onLoadDefault != nullptr)
                    onLoadDefault();
                else
                    loadDefaultReference();
                return;

            case abrefui::AbPanelAction::chooseFile:
                if (onChooseFile != nullptr)
                    onChooseFile();
                return;

            case abrefui::AbPanelAction::scopeSession:
                pinned = abrefui::AbScope::session;
                break;

            case abrefui::AbPanelAction::scopeSelection:
                pinned = abrefui::AbScope::selection;
                break;

            case abrefui::AbPanelAction::toggleMix:
                session.setAbMonitorMode (ab_reference::AbMonitorMode::mix);
                break;

            case abrefui::AbPanelAction::toggleRef:
                session.setAbMonitorMode (ab_reference::AbMonitorMode::reference);
                break;

            case abrefui::AbPanelAction::measure:
            {
                const auto scope = abrefui::resolveScope (session.hasSelection(), pinned);
                pinned = scope.pinned;

                const auto span = abrefui::chooseMeasurementSpan (
                    session.hasSelection(), scope.scope,
                    session.getSelectionStartSeconds(), session.getSelectionEndSeconds(),
                    session.getEdit() != nullptr ? session.getEdit()->getLength().inSeconds()
                                                 : 0.0);

                PendingMeasurement nextPending;
                nextPending.startSeconds = span.startSeconds;
                nextPending.endSeconds = span.endSeconds;
                nextPending.scope = scope.scope;

                measurementError.clear();
                pending.reset();
                cancelRequested = false;
                frozenProgress = 0.0f;

                juce::String error;
                juce::Component::SafePointer<ReferenceAbPanel> safe (this);
                const bool started = session.startAbMeasurement (
                    span.startSeconds, span.endSeconds, error,
                    [safe] (bool ok, const juce::String& doneError)
                    {
                        if (safe != nullptr)
                            safe->handleMeasurementDone (ok, doneError);
                    });

                if (started)
                {
                    pending = nextPending;
                }
                else
                {
                    measurementError = error;

                    if (onStatus != nullptr)
                        onStatus (abrefui::failedLine (error), true);
                }
                break;
            }

            case abrefui::AbPanelAction::cancel:
                cancelRequested = true;
                frozenProgress = state.progress;
                session.cancelAbMeasurement();
                break;

            case abrefui::AbPanelAction::clear:
                session.clearAbReference();
                pinned.reset();
                comparisonScope.reset();
                measurementError.clear();
                localLoadError.clear();
                pending.reset();
                cancelRequested = false;

                if (onStatus != nullptr)
                    onStatus (abrefui::clearedStatus(), false);
                break;

            case abrefui::AbPanelAction::none:
                return;
        }

        syncFromSession();
    }

    void ReferenceAbPanel::mouseMove (const juce::MouseEvent& e)
    {
        const auto action = abrefui::hitTest (layout, e.getPosition());
        const auto nextHover = action != abrefui::AbPanelAction::none
                                       && abrefui::actionEnabled (action, state)
                                   ? action
                                   : abrefui::AbPanelAction::none;

        if (nextHover != hoveredAction)
        {
            hoveredAction = nextHover;
            repaint();
        }

        setMouseCursor (hoveredAction != abrefui::AbPanelAction::none
                            ? juce::MouseCursor::PointingHandCursor
                            : juce::MouseCursor::NormalCursor);
    }

    void ReferenceAbPanel::mouseExit (const juce::MouseEvent&)
    {
        if (hoveredAction != abrefui::AbPanelAction::none)
        {
            hoveredAction = abrefui::AbPanelAction::none;
            repaint();
        }

        setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    void ReferenceAbPanel::mouseDown (const juce::MouseEvent& e)
    {
        const auto action = abrefui::hitTest (layout, e.getPosition());

        if (action != abrefui::AbPanelAction::none)
            performAction (action);
    }

    juce::String ReferenceAbPanel::getTooltip()
    {
        const auto point = getMouseXYRelative();
        const auto kind = abrefui::panelKind (state);

        if (kind == abrefui::AbPanelKind::hidden)
            return {};

        const auto action = abrefui::hitTest (layout, point);

        if (action != abrefui::AbPanelAction::none)
            return abrefui::actionTooltip (action, state);

        if (! layout.badge.isEmpty() && layout.badge.contains (point))
        {
            if (provenanceTipText.isNotEmpty() && state.hasFileName && ! layout.showName)
                return provenanceTipText;

            return tr (TextKey::Ab_BadgeTip);
        }

        if (! layout.source.isEmpty() && layout.source.contains (point))
            return provenanceTipText.isNotEmpty() ? provenanceTipText
                                                  : tr (TextKey::Ab_BadgeTip);

        if (! layout.name.isEmpty() && layout.name.contains (point))
            return provenanceTipText;

        if (row3Layout.metaVisible && row3Layout.meta.contains (point))
            return provenanceTipText;

        if (! row3Layout.deltas.isEmpty() && row3Layout.deltas.contains (point))
            return tr (TextKey::Ab_DeltasTip);

        if (! layout.row2.isEmpty() && layout.row2.contains (point) && row2TooltipText.isNotEmpty())
            return row2TooltipText;

        return {};
    }

    void ReferenceAbPanel::paint (juce::Graphics& g)
    {
        const auto full = getLocalBounds();

        if (full.isEmpty())
            return;

        g.setColour (brand::bgPanel);
        g.fillRoundedRectangle (full.toFloat(), 8.0f);

        const auto kind = abrefui::panelKind (state);

        if (kind == abrefui::AbPanelKind::hidden)
            return;

        const bool busyDim = state.exportBusy;

        // --- Badge ------------------------------------------------------------
        if (! layout.badge.isEmpty())
        {
            const bool errorBadge = kind == abrefui::AbPanelKind::loadError;
            const bool refBadge = state.hasReference && ! errorBadge;

            juce::Colour fill = brand::bgTertiary;
            juce::Colour stroke = brand::border;
            juce::Colour text = brand::textSecondary;

            if (errorBadge)
            {
                fill = brand::record.withAlpha (0.22f);
                stroke = brand::record;
                text = brand::recordHover;
            }
            else if (refBadge)
            {
                fill = brand::accentMuted;
                stroke = brand::accent;
                text = brand::textPrimary;
            }

            g.setColour (fill);
            g.fillRoundedRectangle (layout.badge.toFloat(), abrefui::chipRadius);
            g.setColour (stroke);
            g.drawRoundedRectangle (layout.badge.toFloat().reduced (0.5f),
                                    abrefui::chipRadius, 1.0f);
            g.setColour (text);
            g.setFont (brand::uiSemiBold (10.0f));
            g.drawText (tr (TextKey::Ab_Badge), layout.badge, juce::Justification::centred, true);
        }

        // --- Source chip ------------------------------------------------------
        if (! layout.source.isEmpty() && state.source.has_value())
        {
            g.setColour (brand::bgTertiary);
            g.fillRoundedRectangle (layout.source.toFloat(), abrefui::chipRadius);
            g.setColour (brand::border);
            g.drawRoundedRectangle (layout.source.toFloat().reduced (0.5f),
                                    abrefui::chipRadius, 1.0f);
            g.setColour (busyDim ? brand::textDisabled : brand::textSecondary);
            g.setFont (brand::uiSemiBold (9.0f));
            g.drawText (abrefui::sourceLabel (*state.source), layout.source,
                        juce::Justification::centred, true);
        }

        // --- File name (flex, ellipsis) --------------------------------------
        if (layout.showName && ! layout.name.isEmpty())
        {
            g.setColour (busyDim ? brand::textTertiary : brand::textPrimary);
            g.setFont (brand::uiMedium (11.0f));
            g.drawText (fileNameText, layout.name, juce::Justification::centredLeft, true);
        }

        // --- Controls ---------------------------------------------------------
        const auto scope = abrefui::resolveScope (state.selectionAvailable, pinned).scope;
        const bool mouseDown = juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown();

        const abrefui::AbPanelAction actions[] = {
            abrefui::AbPanelAction::scopeSession, abrefui::AbPanelAction::scopeSelection,
            abrefui::AbPanelAction::toggleMix, abrefui::AbPanelAction::toggleRef,
            abrefui::AbPanelAction::measure, abrefui::AbPanelAction::cancel,
            abrefui::AbPanelAction::clear, abrefui::AbPanelAction::loadDefault,
            abrefui::AbPanelAction::chooseFile
        };

        for (auto action : actions)
        {
            const auto rect = abrefui::rectForAction (layout, action);

            if (rect.isEmpty())
                continue;

            const bool enabled = abrefui::actionEnabled (action, state);
            const bool hovered = enabled && hoveredAction == action;
            const bool pressed = hovered && mouseDown;

            bool active = false;

            if (action == abrefui::AbPanelAction::scopeSession)
                active = scope == abrefui::AbScope::session;
            else if (action == abrefui::AbPanelAction::scopeSelection)
                active = scope == abrefui::AbScope::selection;
            else if (action == abrefui::AbPanelAction::toggleMix)
                active = state.mode == ab_reference::AbMonitorMode::mix;
            else if (action == abrefui::AbPanelAction::toggleRef)
                active = state.mode == ab_reference::AbMonitorMode::reference;

            juce::Colour fill = brand::bgTertiary;
            juce::Colour stroke = brand::border;
            juce::Colour text = brand::textSecondary;

            if (! enabled)
            {
                fill = brand::bgTertiary;
                stroke = brand::border;
                text = brand::textDisabled;
            }
            else if (action == abrefui::AbPanelAction::cancel)
            {
                fill = brand::record.withAlpha (hovered || pressed ? 0.30f : 0.18f);
                stroke = brand::record;
                text = brand::recordHover;
            }
            else if (active)
            {
                fill = brand::accentMuted;
                stroke = brand::accent;
                text = brand::textPrimary;
            }
            else if (pressed)
            {
                fill = brand::bgElevated;
                stroke = brand::borderHover;
                text = brand::textPrimary;
            }
            else if (hovered)
            {
                fill = brand::bgTertiary;
                stroke = brand::borderHover;
                text = brand::textPrimary;
            }

            g.setColour (fill);
            g.fillRoundedRectangle (rect.toFloat(), abrefui::chipRadius);
            g.setColour (stroke);
            g.drawRoundedRectangle (rect.toFloat().reduced (0.5f), abrefui::chipRadius, 1.0f);

            if (layout.compactLoadIcons
                && (action == abrefui::AbPanelAction::loadDefault
                    || action == abrefui::AbPanelAction::chooseFile))
            {
                drawCompactFolderIcon (g, rect, text);
            }
            else
            {
                g.setColour (text);
                g.setFont (brand::uiSemiBold (10.0f));
                g.drawText (chipLabel (action, state), rect, juce::Justification::centred,
                            true);
            }
        }

        // --- Measurement progress underline ----------------------------------
        if (state.locked && (kind == abrefui::AbPanelKind::measuring
                             || kind == abrefui::AbPanelKind::cancelling))
        {
            juce::Path clip;
            clip.addRoundedRectangle (full.toFloat(), 8.0f);
            juce::Graphics::ScopedSaveState saved (g);

            if (g.reduceClipRegion (clip))
            {
                g.setColour (brand::bgTertiary);
                g.fillRect (layout.progressTrack);
                g.setColour (brand::accent);
                g.fillRect (layout.progressFill);
            }
        }

        // --- Row 2 ------------------------------------------------------------
        if (! layout.row2.isEmpty() && row2Text.isNotEmpty())
        {
            const bool mono = kind == abrefui::AbPanelKind::measuring
                              || kind == abrefui::AbPanelKind::measured;
            juce::Colour colour = brand::textSecondary;

            if (busyDim)
                colour = brand::textTertiary;
            else if (row2IsError)
                colour = brand::errorText;
            else if (kind == abrefui::AbPanelKind::empty)
                colour = brand::textTertiary;

            g.setColour (colour);
            g.setFont (mono ? brand::monoRegular (10.0f) : brand::uiRegular (10.0f));
            g.drawText (row2Text, layout.row2, juce::Justification::centredLeft, true);
        }

        // --- Row 3: deltas (left) + meta (right) -----------------------------
        if (! deltasText.isEmpty() && ! row3Layout.deltas.isEmpty())
        {
            g.setColour (busyDim ? brand::textTertiary : brand::textPrimary);
            g.setFont (brand::monoRegular (10.0f));
            g.drawText (deltasText, row3Layout.deltas, juce::Justification::centredLeft, true);
        }

        if (row3Layout.metaVisible && ! metaText.isEmpty() && ! row3Layout.meta.isEmpty())
        {
            g.setColour (busyDim ? brand::textDisabled : brand::textTertiary);
            g.setFont (brand::monoRegular (9.0f));
            g.drawText (metaText, row3Layout.meta, juce::Justification::centredRight, true);
        }
    }
}
