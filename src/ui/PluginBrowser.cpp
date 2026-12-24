// raw-radio-studio — plugin browser (Epic 3).

#include "PluginBrowser.h"

#include "studio/BuiltinEffects.h"

#include "ui/BrandColours.h"
#include "ui/BrandFonts.h"
#include "ui/EngineStatusText.h"
#include "ui/UiText.h"

namespace rrs
{
    namespace te = tracktion;

    PluginBrowser::PluginBrowser (PluginHost& hostRef, Session& sessionRef)
        : host (hostRef), session (sessionRef)
    {
        addAndMakeVisible (trackBox);
        addAndMakeVisible (kindBox);
        addAndMakeVisible (search);
        addAndMakeVisible (knownLabel);
        addAndMakeVisible (knownList);
        addAndMakeVisible (trackPluginLabel);
        addAndMakeVisible (trackPluginBox);
        addAndMakeVisible (statusLabel);
        addAndMakeVisible (presetsLabel);
        addAndMakeVisible (presetSelectLabel);
        addAndMakeVisible (presetBox);
        addAndMakeVisible (presetNameLabel);
        addAndMakeVisible (presetName);

        for (auto* button : { &scanButton, &refreshButton, &insertButton,
                              &openButton, &removeButton, &savePresetButton, &loadPresetButton,
                              &closeButton })
            addAndMakeVisible (*button);

        // Section headers (semi-bold) + inline field labels. Each label lives in
        // its own laid-out row so it can never slide under another control.
        for (auto* label : { &knownLabel, &trackPluginLabel, &presetsLabel })
        {
            label->setFont (brand::uiSemiBold (12.0f));
            label->setColour (juce::Label::textColourId, brand::textSecondary);
            label->setJustificationType (juce::Justification::centredLeft);
        }

        knownLabel.setText (tr (TextKey::Plugin_AvailablePlugins), juce::dontSendNotification);
        trackPluginLabel.setText (tr (TextKey::Plugin_TrackPluginLabel), juce::dontSendNotification);
        presetsLabel.setText (tr (TextKey::Plugin_PresetsLabel), juce::dontSendNotification);

        for (auto* label : { &presetSelectLabel, &presetNameLabel })
        {
            label->setFont (brand::uiRegular (12.0f));
            label->setColour (juce::Label::textColourId, brand::textTertiary);
            label->setJustificationType (juce::Justification::centredLeft);
        }

        presetSelectLabel.setText (tr (TextKey::Plugin_PresetSelectLabel), juce::dontSendNotification);
        presetNameLabel.setText (tr (TextKey::Plugin_NewPresetLabel), juce::dontSendNotification);

        // Discoverability (UX): the preset section is labelled and each row has a
        // tooltip, so Save/Load preset are not hidden controls.
        presetsLabel.setTooltip (tr (TextKey::Plugin_SavedPresetsTip));
        presetSelectLabel.setTooltip (tr (TextKey::Plugin_PickSavedPresetTip));
        presetNameLabel.setTooltip (tr (TextKey::Plugin_TypePresetNameTip));

        trackBox.setTooltip (tr (TextKey::Plugin_TrackBoxTip));
        kindBox.addItem (tr (TextKey::Plugin_KindEffects), 1);
        kindBox.addItem (tr (TextKey::Plugin_KindInstruments), 2);
        kindBox.setSelectedId (1, juce::dontSendNotification);
        kindBox.setTooltip (tr (TextKey::Plugin_KindTip));
        kindBox.onChange = [this] { statusNotice.clear(); refreshKnownList(); updateStatus(); };
        search.setTextToShowWhenEmpty (tr (TextKey::Plugin_SearchHint), brand::textTertiary);
        search.setFont (brand::uiRegular (14.0f));
        search.onTextChange = [this] { refreshKnownList(); };

        knownList.setRowHeight (26);
        knownList.setColour (juce::ListBox::backgroundColourId, brand::bgWindow);
        knownList.setColour (juce::ListBox::outlineColourId, brand::border);
        knownList.setOutlineThickness (1);

        trackPluginBox.setTooltip (tr (TextKey::Plugin_TrackPluginsTip));

        // FR-MIX-6: user presets for the selected plugin.
        presetBox.setTooltip (tr (TextKey::Plugin_UserPresetsTip));
        presetName.setTextToShowWhenEmpty (tr (TextKey::Plugin_PresetNameHint), brand::textTertiary);
        presetName.setFont (brand::uiRegular (14.0f));
        presetName.setTooltip (tr (TextKey::Plugin_PresetNameTip));

        statusLabel.setFont (brand::uiRegular (12.0f));
        statusLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        statusLabel.setJustificationType (juce::Justification::centredLeft);

        builtinLabel.setText (tr (TextKey::Plugin_BuiltinLabel), juce::dontSendNotification);
        builtinLabel.setFont (brand::uiRegular (12.0f));
        builtinLabel.setColour (juce::Label::textColourId, brand::textSecondary);
        builtinLabel.setTooltip (tr (TextKey::Plugin_BuiltinTip));
        builtinBox.setTooltip (tr (TextKey::Plugin_BuiltinBoxTip));

        for (int i = 0; i < (int) rrs::builtin::effects().size(); ++i)
            builtinBox.addItem (rrs::builtin::effects()[(size_t) i].displayName, i + 1);

        builtinBox.setSelectedId (1, juce::dontSendNotification);
        insertBuiltinButton.setTooltip (tr (TextKey::Plugin_InsertBuiltinTip));
        insertBuiltinButton.onClick = [this] { insertSelectedBuiltin(); };

        addAndMakeVisible (builtinLabel);
        addAndMakeVisible (builtinBox);
        addAndMakeVisible (insertBuiltinButton);

        scanButton.setTooltip (tr (TextKey::Plugin_ScanTip));
        refreshButton.setTooltip (tr (TextKey::Plugin_RefreshTip));
        insertButton.setTooltip (tr (TextKey::Plugin_InsertTip));
        openButton.setTooltip (tr (TextKey::Plugin_OpenTip));
        removeButton.setTooltip (tr (TextKey::Plugin_RemoveTip));
        savePresetButton.setTooltip (tr (TextKey::Plugin_SavePresetTip));
        loadPresetButton.setTooltip (tr (TextKey::Plugin_LoadPresetTip));
        closeButton.setTooltip (tr (TextKey::Plugin_CloseTip));

        // A manual track change becomes the remembered target too: otherwise a
        // later refresh whose selectedTrackProvider returns -1 would fall back to
        // the stale pendingTargetTrack and silently move the insert elsewhere.
        trackBox.onChange = [this]
        {
            statusNotice.clear();
            pendingTargetTrack = selectedTrackIndex();
            refreshTrackPlugins();
            updateStatus();
        };

        // When a different plugin on the track is selected, its preset list is
        // the one shown.
        trackPluginBox.onChange = [this] { refreshPresets(); updateStatus(); };
        presetBox.onChange = [this] { updatePresetControls(); };
        presetName.onTextChange = [this] { updatePresetControls(); };
        presetName.onReturnKey = [this] { savePresetClicked(); };
        savePresetButton.onClick = [this] { savePresetClicked(); };
        loadPresetButton.onClick = [this] { loadPresetClicked(); };
        scanButton.onClick = [this]
        {
            if (host.isScanning())
                return;

            statusNotice.clear();
            scanning = true;
            updateStatus();

            juce::Component::SafePointer<PluginBrowser> safe (this);
            host.startScan (true, [safe] (int, juce::String)
                            {
                                if (auto* self = safe.getComponent())
                                {
                                    self->scanning = false;
                                    self->refreshKnownList();
                                    self->updateStatus();
                                }
                            });
        };
        refreshButton.onClick = [this] { statusNotice.clear(); refreshKnownList(); updateStatus(); };
        insertButton.onClick = [this] { insertSelected(); };
        openButton.onClick = [this] { openSelectedTrackPlugin(); };
        removeButton.onClick = [this] { removeSelectedTrackPlugin(); };
        closeButton.onClick = [this] { if (onClose) onClose(); };

        // A simple poll keeps the scan progress / status fresh without a timer
        // member (the panel is only visible while the user is in it).
        refreshTrackList();
        refreshKnownList();
        refreshTrackPlugins();
        updateStatus();

        startTimerHz (5);
    }

    PluginBrowser::~PluginBrowser()
    {
        stopTimer();
    }

    void PluginBrowser::refresh()
    {
        refreshTrackList();
        refreshKnownList();
        refreshTrackPlugins();
        updateStatus();
    }

    void PluginBrowser::timerCallback()
    {
        // Keep the scan progress / status line live while the panel is open.
        if (isShowing())
            updateStatus();
    }

    //==============================================================================
    void PluginBrowser::paint (juce::Graphics& g)
    {
        g.fillAll (brand::bgPanel);
        g.setColour (brand::border);
        g.drawRect (getLocalBounds(), 1);

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiSemiBold (16.0f));
        g.drawText (tr (TextKey::Plugin_BrowserTitle), getLocalBounds().removeFromTop (34).reduced (14, 0),
                    juce::Justification::centredLeft);
    }

    void PluginBrowser::resized()
    {
        // Spacing scale (mirrors the rest of the app): 4 / 8 / 12 / 16.
        constexpr int margin = 14;
        constexpr int gap = 8;
        constexpr int labelH = 16;
        constexpr int labelFieldGap = 4;
        constexpr int sectionGap = 12;
        constexpr int rowH = 28;
        constexpr int actionW = 100;
        constexpr int fieldLabelW = 64;
        constexpr int listActionH = 32;

        // Height of the bottom block (track plugin + presets + actions), fixed so
        // it always fits and can never overlap the known-plugin list above it.
        constexpr int lowerBlockH = labelH + labelFieldGap + rowH // track plugin
                                    + sectionGap
                                    + labelH + labelFieldGap + rowH + 6 + rowH // presets
                                    + sectionGap
                                    + listActionH;

        auto area = getLocalBounds().reduced (margin);
        area.removeFromTop (34); // title (painted)

        // Track selector + kind + search.
        auto top = area.removeFromTop (30);
        trackBox.setBounds (top.removeFromLeft (juce::jmin (220, top.getWidth() / 2)));
        top.removeFromLeft (gap);
        kindBox.setBounds (top.removeFromLeft (120));
        top.removeFromLeft (gap);
        search.setBounds (top);

        area.removeFromTop (gap);

        // Bottom block, anchored so it can never overlap the known list.
        auto lower = area.removeFromBottom (lowerBlockH);
        area.removeFromBottom (gap);

        // --- Track's existing plugins ---
        trackPluginLabel.setBounds (lower.removeFromTop (labelH));
        lower.removeFromTop (labelFieldGap);
        trackPluginBox.setBounds (lower.removeFromTop (rowH));
        lower.removeFromTop (sectionGap);

        // --- Presets: select + Load, then name + Save (explicit rows) ---
        presetsLabel.setBounds (lower.removeFromTop (labelH));
        lower.removeFromTop (labelFieldGap);

        auto presetRow = lower.removeFromTop (rowH);
        presetSelectLabel.setBounds (presetRow.removeFromLeft (fieldLabelW));
        presetRow.removeFromLeft (gap);
        loadPresetButton.setBounds (presetRow.removeFromRight (actionW));
        presetRow.removeFromRight (gap);
        presetBox.setBounds (presetRow);

        lower.removeFromTop (6);

        auto saveRow = lower.removeFromTop (rowH);
        presetNameLabel.setBounds (saveRow.removeFromLeft (fieldLabelW));
        saveRow.removeFromLeft (gap);
        savePresetButton.setBounds (saveRow.removeFromRight (actionW));
        saveRow.removeFromRight (gap);
        presetName.setBounds (saveRow);

        lower.removeFromTop (sectionGap);

        // --- Track-plugin actions, with Close on the right ---
        auto actions = lower.removeFromTop (listActionH);
        closeButton.setBounds (actions.removeFromRight (90));
        actions.removeFromRight (gap);
        openButton.setBounds (actions.removeFromLeft (90));
        actions.removeFromLeft (gap);
        removeButton.setBounds (actions.removeFromLeft (100));

        // --- Known-plugin list (middle), actions below it with a real gap ---
        knownLabel.setBounds (area.removeFromTop (labelH));
        area.removeFromTop (labelFieldGap);

        auto listActions = area.removeFromBottom (listActionH);
        area.removeFromBottom (gap); // keeps Scan/Refresh off the list border

        // Built-in effects row: above the list actions, under the known-plugin list.
        auto builtinRow = area.removeFromBottom (rowH);
        area.removeFromBottom (gap);
        builtinLabel.setBounds (builtinRow.removeFromLeft (fieldLabelW));
        builtinRow.removeFromLeft (gap);
        insertBuiltinButton.setBounds (builtinRow.removeFromRight (120));
        builtinRow.removeFromRight (gap);
        builtinBox.setBounds (builtinRow);

        knownList.setBounds (area);

        scanButton.setBounds (listActions.removeFromLeft (90));
        listActions.removeFromLeft (gap);
        refreshButton.setBounds (listActions.removeFromLeft (100));
        listActions.removeFromLeft (gap);
        insertButton.setBounds (listActions.removeFromLeft (90));
        listActions.removeFromLeft (gap);
        statusLabel.setBounds (listActions);
    }

    //==============================================================================
    int PluginBrowser::selectedTrackIndex() const
    {
        const auto id = trackBox.getSelectedId();
        return id > 0 ? id - 1 : -1;
    }

    void PluginBrowser::setTargetTrack (int trackIndex)
    {
        if (trackIndex < 0 || trackIndex >= session.getNumAudioTracks())
            return;

        pendingTargetTrack = trackIndex;

        if (juce::isPositiveAndBelow (trackIndex, trackBox.getNumItems()))
        {
            trackBox.setSelectedId (trackIndex + 1, juce::dontSendNotification);
            refreshTrackPlugins();
            updateStatus();
        }
    }

    int PluginBrowser::getTargetTrackIndex() const
    {
        return selectedTrackIndex();
    }

    void PluginBrowser::refreshTrackList()
    {
        // The timeline selection is authoritative on refresh: the browser must
        // follow it rather than defaulting to track 0 (the mic input), which is
        // what made an instrument insert hit the input track.
        int requested = pendingTargetTrack;

        if (selectedTrackProvider != nullptr)
        {
            const auto selected = selectedTrackProvider();

            if (selected >= 0)
                requested = selected;
        }

        // Preserve the user's current track selection across a refresh (e.g. a
        // timer/`refresh()` or a session change): only fall back to the first
        // track when the previous selection no longer exists.
        const auto previousId = trackBox.getSelectedId();

        trackBox.clear (juce::dontSendNotification);

        const auto numTracks = session.getNumAudioTracks();

        for (int i = 0; i < numTracks; ++i)
        {
            auto name = session.getTrackName (i);

            if (name.isEmpty())
                name = tr (TextKey::Plugin_TrackFallback, { { "n", juce::String (i + 1) } });

            trackBox.addItem (name, i + 1);
        }

        if (numTracks > 0)
        {
            // Nothing from the timeline and nothing remembered: the FIRST AUDIO track
            // (a MIDI track or a cue return is not a sensible default for an insert).
            auto firstAudio = 0;

            for (int i = 0; i < numTracks; ++i)
                if (! session.isMidiTrack (i) && ! session.isCueReturnTrack (i))
                {
                    firstAudio = i;
                    break;
                }

            int idToSelect = previousId;

            if (juce::isPositiveAndBelow (requested, numTracks))
                idToSelect = requested + 1;
            else if (! juce::isPositiveAndBelow (previousId - 1, numTracks))
                idToSelect = firstAudio + 1;

            trackBox.setSelectedId (idToSelect, juce::dontSendNotification);
        }

        // The chosen track drives the plugin/preset views.
        refreshTrackPlugins();
    }

    void PluginBrowser::refreshKnownList()
    {
        const bool instruments = kindBox.getSelectedId() == 2;
        known = host.getKnownPlugins (search.getText(),
                                      instruments ? PluginHost::PluginFilter::instrumentsOnly
                                                  : PluginHost::PluginFilter::effectsOnly);
        knownLabel.setText (instruments ? tr (TextKey::Plugin_AvailableInstruments)
                                        : tr (TextKey::Plugin_AvailableEffects),
                            juce::dontSendNotification);
        knownList.updateContent();
        knownList.deselectAllRows();
    }

    void PluginBrowser::refreshTrackPlugins()
    {
        // Preserve the current plugin selection across a refresh; default to the
        // first plugin so the preset list has something to show.
        const auto previousId = trackPluginBox.getSelectedId();

        trackPluginBox.clear (juce::dontSendNotification);

        const auto index = selectedTrackIndex();
        const auto count = session.getNumPlugins (index);

        for (int i = 0; i < count; ++i)
        {
            const auto info = session.getPluginInfo (index, i);
            auto label = info.name;

            if (info.format.isNotEmpty())
                label << "  (" << info.format << ")";

            if (info.missing)
                label << tr (TextKey::Plugin_MissingSuffix);

            trackPluginBox.addItem (label, i + 1);
        }

        if (count > 0)
        {
            const auto idToSelect = juce::isPositiveAndBelow (previousId - 1, count) ? previousId : 1;
            trackPluginBox.setSelectedId (idToSelect, juce::dontSendNotification);
        }

        refreshPresets();
    }

    int PluginBrowser::selectedPluginIndex() const
    {
        const auto id = trackPluginBox.getSelectedId();
        return id > 0 ? id - 1 : -1;
    }

    void PluginBrowser::refreshPresets()
    {
        // Preserve the visible preset across a refresh when it still exists.
        const auto previous = presetBox.getText();

        presetBox.clear (juce::dontSendNotification);

        const auto index = selectedTrackIndex();
        const auto plugin = selectedPluginIndex();

        if (index >= 0 && plugin >= 0)
        {
            const auto names = session.listPluginPresets (index, plugin);

            for (int i = 0; i < names.size(); ++i)
                presetBox.addItem (names[i], i + 1);
        }

        for (int i = 0; i < presetBox.getNumItems(); ++i)
            if (presetBox.getItemText (i) == previous)
            {
                presetBox.setSelectedId (i + 1, juce::dontSendNotification);
                break;
            }

        updatePresetControls();
    }

    void PluginBrowser::updatePresetControls()
    {
        const bool hasPlugin = selectedTrackIndex() >= 0 && selectedPluginIndex() >= 0;
        savePresetButton.setEnabled (hasPlugin
                                     && PluginPresets::isValidPresetName (presetName.getText()));
        loadPresetButton.setEnabled (hasPlugin && presetBox.getSelectedId() > 0);
    }

    void PluginBrowser::savePresetClicked()
    {
        const auto index = selectedTrackIndex();
        const auto plugin = selectedPluginIndex();
        auto name = presetName.getText().trim();

        if (name.isEmpty())
            name = presetBox.getText().trim();

        if (index < 0 || plugin < 0)
        {
            statusLabel.setText (tr (TextKey::Plugin_SelectPluginFirst), juce::dontSendNotification);
            return;
        }

        if (session.savePluginPreset (index, plugin, name))
        {
            presetName.clear();
            refreshPresets();

            for (int i = 0; i < presetBox.getNumItems(); ++i)
                if (presetBox.getItemText (i) == name)
                {
                    presetBox.setSelectedId (i + 1, juce::dontSendNotification);
                    break;
                }

            statusLabel.setText (tr (TextKey::Plugin_SavedPreset, { { "name", name } }), juce::dontSendNotification);
        }
        else
        {
            statusLabel.setText (localizeEngineMessage (session.getLastError()),
                                     juce::dontSendNotification);
        }

        updatePresetControls();
    }

    void PluginBrowser::loadPresetClicked()
    {
        const auto index = selectedTrackIndex();
        const auto plugin = selectedPluginIndex();
        const auto name = presetBox.getText().trim();

        if (index < 0 || plugin < 0 || name.isEmpty())
        {
            statusLabel.setText (tr (TextKey::Plugin_SelectPresetFirst), juce::dontSendNotification);
            return;
        }

        if (session.loadPluginPreset (index, plugin, name))
            statusLabel.setText (tr (TextKey::Plugin_LoadedPreset, { { "name", name } }), juce::dontSendNotification);
        else
            statusLabel.setText (localizeEngineMessage (session.getLastError()),
                                     juce::dontSendNotification);

        updatePresetControls();
    }

    void PluginBrowser::setStatusNotice (const juce::String& text)
    {
        statusNotice = text;
        updateStatus();
    }

    void PluginBrowser::updateStatus()
    {
        const auto index = selectedTrackIndex();
        juce::String text;

        if (statusNotice.isNotEmpty())
        {
            statusLabel.setText (statusNotice, juce::dontSendNotification);
            return;
        }

        if (scanning || host.isScanning())
        {
            const auto progress = host.getProgress();
            text = tr (TextKey::Plugin_Scanning)
                 + (progress >= 0.0f ? " (" + juce::String (juce::roundToInt (progress * 100.0f)) + "%)" : juce::String())
                 + (host.getCurrentPluginName().isNotEmpty() ? ": " + host.getCurrentPluginName() : juce::String());
        }
        else
        {
            text = tr (TextKey::Plugin_KnownPlugins,
                       { { "n", juce::String (host.getNumKnownPlugins()) } });

            if (index >= 0)
                text << "   |   "
                     << tr (TextKey::Plugin_InsertedCount,
                            { { "track", session.getTrackName (index) },
                              { "n", juce::String (session.getNumPlugins (index)) } });
        }

        statusLabel.setText (text, juce::dontSendNotification);
    }

    //==============================================================================
    int PluginBrowser::getNumRows()
    {
        return known.size();
    }

    void PluginBrowser::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool rowIsSelected)
    {
        if (! juce::isPositiveAndBelow (row, known.size()))
            return;

        if (rowIsSelected)
        {
            g.setColour (brand::accentMuted);
            g.fillRect (0, 0, width, height);
        }

        const auto& d = known.getReference (row);

        g.setColour (brand::textPrimary);
        g.setFont (brand::uiRegular (13.0f));
        g.drawText (d.name, 8, 0, width - 120, height, juce::Justification::centredLeft);

        g.setColour (brand::textTertiary);
        g.setFont (brand::uiRegular (11.0f));
        g.drawText (d.manufacturerName + "  " + d.pluginFormatName, width - 200, 0, 192, height,
                    juce::Justification::centredRight);
    }

    void PluginBrowser::listBoxItemDoubleClicked (int, const juce::MouseEvent&)
    {
        insertSelected();
    }

    //==============================================================================
    void PluginBrowser::insertSelected()
    {
        const auto row = knownList.getSelectedRow();
        const auto index = selectedTrackIndex();

        if (! juce::isPositiveAndBelow (row, known.size()) || index < 0)
        {
            updateStatus();
            return;
        }

        const bool instrumentMode = kindBox.getSelectedId() == 2;
        const auto& desc = known.getReference (row);

        if (instrumentMode)
        {
            const bool ok = session.insertInstrumentPlugin (index, desc);

            if (ok)
            {
                const auto instrumentTrack = session.getLastInstrumentInsertTrack();
                const bool createdTrack = session.lastInstrumentInsertCreatedTrack();

                // Rebuild the list so the auto-created MIDI track appears, then
                // point at where the instrument actually landed.
                refreshTrackList();

                if (juce::isPositiveAndBelow (instrumentTrack, session.getNumAudioTracks()))
                {
                    pendingTargetTrack = instrumentTrack;
                    trackBox.setSelectedId (instrumentTrack + 1, juce::dontSendNotification);
                }

                refreshTrackPlugins();
                trackPluginBox.setSelectedId (session.getNumPlugins (instrumentTrack),
                                              juce::dontSendNotification);

                // Requirement: notify clearly when an input-track insert spawned a
                // new MIDI track, so the engineer knows the mic path is intact.
                if (createdTrack && onInstrumentTrackCreated != nullptr)
                    onInstrumentTrackCreated (instrumentTrack);
            }
            else
            {
                statusLabel.setText (localizeEngineMessage (session.getLastError()),
                                     juce::dontSendNotification);
            }

            updateStatus();
            return;
        }

        const bool ok = session.insertPlugin (index, desc, -1);

        if (ok)
        {
            refreshTrackPlugins();
            trackPluginBox.setSelectedId (session.getNumPlugins (index), juce::dontSendNotification);
        }
        else
        {
            statusLabel.setText (localizeEngineMessage (session.getLastError()),
                                     juce::dontSendNotification);
        }

        updateStatus();
    }

    void PluginBrowser::insertSelectedBuiltin()
    {
        const auto index = selectedTrackIndex();
        const auto& types = rrs::builtin::effects();
        const auto row = builtinBox.getSelectedId() - 1;

        if (! juce::isPositiveAndBelow (row, (int) types.size()))
        {
            setStatusNotice (tr (TextKey::Plugin_SelectBuiltinFirst));
            return;
        }

        // No silent exits: an insert without a target says WHY it did nothing.
        if (index < 0)
        {
            setStatusNotice (tr (TextKey::Plugin_SelectTrackFirst));
            return;
        }

        const auto& type = types[(size_t) row];
        juce::String error;

        if (session.insertBuiltinPlugin (index, type.typeId, error))
        {
            refreshTrackPlugins();
            setStatusNotice (tr (TextKey::Plugin_InsertedBuiltin,
                                 { { "name", type.displayName },
                                   { "track", session.getTrackName (index) } }));
        }
        else
        {
            setStatusNotice (tr (TextKey::Plugin_BuiltinInsertFailed,
                                 { { "error", localizeEngineMessage (error) } }));
        }
    }

    void PluginBrowser::openSelectedTrackPlugin()
    {
        const auto index = selectedTrackIndex();
        const auto plugin = trackPluginBox.getSelectedId() - 1;

        if (index >= 0 && plugin >= 0)
            session.showPluginEditor (index, plugin);
    }

    void PluginBrowser::removeSelectedTrackPlugin()
    {
        const auto index = selectedTrackIndex();

        if (index < 0)
        {
            updateStatus();
            return;
        }

        const auto plugin = selectedPluginIndex();

        // An external effect/synth lives in the external-plugin list and is
        // removed by index. The instrument slot, however, may hold a *built-in*
        // instrument, which is not an `ExternalPlugin` and therefore never shows
        // in that list (selectedPluginIndex() == -1). Route that case through
        // `removeInstrument`, which also restores a converted input track's
        // marker/monitoring — so removing the instrument from the UI brings the
        // mic back (review follow-up).
        if (plugin >= 0)
        {
            if (! session.removePlugin (index, plugin))
                statusLabel.setText (localizeEngineMessage (session.getLastError()),
                                     juce::dontSendNotification);
        }
        else if (session.trackHasInstrument (index))
        {
            if (! session.removeInstrument (index))
                statusLabel.setText (localizeEngineMessage (session.getLastError()),
                                     juce::dontSendNotification);
        }

        refreshTrackPlugins();
        updateStatus();
    }
}
