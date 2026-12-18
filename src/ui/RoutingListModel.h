// raw-radio-studio — the PURE routing-list model (Epic 9, stage R4b / S1).
//
// The Inputs rows grow the three routing lists of FR-RTM-10 — `Rec` (IN -> REC),
// `Track` (IN -> TRK, the R2b assignment) and `Mon` + level (IN -> MON) — and every
// decision they make (what the toggle shows, which record channel a new cell takes,
// which tap a monitor cell uses, what a level step means, when a duplicate badge
// appears) is a pure function over the two models here. GUI-free and unit-tested, so
// the panel only wires widgets to it and to the thin `Session` update API.
//
// v1 facts (owner decisions, spec 1.14.0): an input offers ONE tap, `post-trim`
// (there is no input fader/FX stage yet), the MON bus is the only path that monitors
// an input, and enabling a MON cell never turns monitoring ON (FR-RTM-13).

#pragma once

#include <juce_core/juce_core.h>

#include "studio/InputTrackModel.h"
#include "ui/UiText.h"
#include "studio/RoutingModel.h"

namespace rrs::routinglist
{
    //==============================================================================
    /** What the `Rec` control of one input row shows (FR-RTM-3/16). */
    struct RecordState
    {
        /** A REC cell for this input exists and is enabled. */
        bool assigned = false;
        /** Ordinal of that cell among the ENABLED REC cells, 1-based (the record
            channel); 0 when the input does not record. */
        int recordChannel = 0;
        /** REC cells that point at this input, enabled or not (0 or 1 in a model built
            through `addSend`; a disabled cell is kept by the model on purpose). */
        int cells = 0;
    };

    /** Reads the REC side of the matrix for one hardware input. Sparse input numbers
        and DISABLED cells are handled by walking the sends in model order. */
    inline RecordState recordStateFor (const routing::RoutingModel& routing,
                                       int hardwareInput) noexcept
    {
        RecordState state;

        if (hardwareInput <= 0)
            return state;

        int enabledChannels = 0;

        for (auto& send : routing.getSends())
        {
            if (send.receiver != routing::Receiver::REC
                || send.source.kind != routing::SourceKind::Input)
                continue;

            const bool mine = send.source.index == hardwareInput;

            // The record channel is the ordinal among the ENABLED cells, so a DISABLED
            // cell does NOT hold a channel: switching it off moves the enabled cells
            // below it down by one number (the unit test pins REC 3 disabled ->
            // REC 7 reports channel 1 instead of 2), and re-enabling it moves them
            // back. The disabled cell itself stays in the list (`cells`) so the row's
            // `Rec` toggle can switch it on again instead of losing its place.
            if (send.enabled)
                ++enabledChannels;

            if (! mine)
                continue;

            ++state.cells;

            if (send.enabled)
            {
                state.assigned = true;
                state.recordChannel = enabledChannels;
            }
        }

        return state;
    }

    //==============================================================================
    /** How the IN -> TRK side looks for one input (R2b assignment, not a send). */
    struct TrackAssignment
    {
        /** First MODEL track bound to this input, 0 when none (`None`). */
        int trackIndex = 0;
        /** How many model tracks point at it — an input may feed two tracks
            (duplicate take, FR-RTM-6), which is a warning, never an error. */
        int boundCount = 0;
    };

    inline TrackAssignment trackForInput (const InputTrackModel& model,
                                          int hardwareInput) noexcept
    {
        TrackAssignment assignment;

        if (hardwareInput <= 0)
            return assignment;

        for (auto& track : model.getTracks())
            if (track.inputHardware == hardwareInput)
            {
                if (assignment.trackIndex == 0)
                    assignment.trackIndex = track.index;

                ++assignment.boundCount;
            }

        return assignment;
    }

    /** The record channel a NEW `IN -> REC` cell would take: one past the enabled
        REC cells (FR-RTM-3: one source per record channel). When `hardwareInput`
        already records, its own channel is returned. */
    inline int nextFreeRecordChannel (const routing::RoutingModel& routing,
                                      int hardwareInput = 0) noexcept
    {
        const auto state = recordStateFor (routing, hardwareInput);

        if (state.assigned)
            return state.recordChannel;

        int enabledCells = 0;

        for (auto& send : routing.getSends())
            if (send.receiver == routing::Receiver::REC && send.enabled
                && send.source.kind == routing::SourceKind::Input)
                ++enabledCells;

        return enabledCells + 1;
    }

    /** The MON cell to install when the row's `Mon` control changes state.

        An input cell is `post-trim` (v1: the input's only tap), a track cell
        `post-fader` (FR-RTM-7). An existing cell keeps its level and mute, so
        switching MON off and on again does not reset the engineer's level; OFF is a
        DISABLED cell (the level survives), which is also what the matrix shows. */
    inline routing::Send monitorToggleSend (const routing::RoutingModel& routing,
                                            routing::Source source, bool on) noexcept
    {
        routing::Send send;
        send.receiver = routing::Receiver::MON;
        send.source = source;
        send.tap = source.kind == routing::SourceKind::Input ? routing::Tap::PostTrim
                                                             : routing::Tap::PostFader;
        send.enabled = on;
        send.gainDb = 0.0f;

        if (const auto* existing = routing.findSend (routing::Receiver::MON, source))
        {
            send.gainDb = existing->gainDb;
            send.mute = existing->mute;
        }

        return send;
    }

    /** One step of a MON level control: snapped to the frozen 0.5 dB grid, stepped and
        clamped to -60…+6 (FR-RTM-4/11). The bottom detent is a -60 dB level; the
        per-source mute is a separate control, not part of the step.
        The widget is a JUCE slider configured with the same 0.5 dB interval, so this is
        the pure form of the rule — used by the tests to drive a drag deterministically
        (it is a helper, not a call the slider makes). */
    inline float stepMonitorLevel (float currentDb, float deltaSteps) noexcept
    {
        return routing::snapMonitorDb (routing::snapMonitorDb (currentDb)
                                       + deltaSteps * routing::monitorDbStep);
    }

    /** Badge text for an input row's routing lists, empty when nothing is off.
        Two REAL situations (no hypothetical ones): an ENABLED REC cell on an input that
        is no longer enabled (nothing can record from it), and the FR-RTM-6 duplicate
        take — one input feeding two ARMED tracks (two files, warned on the track rows
        too). A cell the engineer switched OFF does not warn: `Rec` is off, there is
        nothing to say. */
    inline juce::String duplicateRecordBadge (const routing::RoutingModel& routing,
                                              const InputTrackModel& model,
                                              int hardwareInput)
    {
        if (hardwareInput <= 0)
            return {};

        if (recordStateFor (routing, hardwareInput).assigned)
        {
            const auto* input = model.findInput (hardwareInput);

            if (input == nullptr || ! input->enabled)
                return tr (TextKey::RoutingList_NoInput);
        }

        if (model.isDuplicateArmedInput (hardwareInput))
            return tr (TextKey::RoutingList_DupeTake);

        return {};
    }
}
