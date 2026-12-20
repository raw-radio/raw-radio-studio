// raw-radio-studio — pure guards and arithmetic for the concert recorder hotfix
// (FR-CAP-30 preallocation delta + tail release, FR-CAP-31 stopped-channel lock).
//
// Engine-free and header-only so the unit tests can pin the behaviour without a
// recorder, an audio device or Tracktion.

#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>

#include "InputTrackModel.h"

namespace rrs::concertguard
{
    /** Canonical English refusal used by `Session` when an edit would stop or
        remap a channel during an active concert recording. The UI maps this
        value to the localised `Concert_ChannelLockedStatus` text. Keep in sync
        with the EN entry in `UiText.cpp` (the unit suite checks equality). */
    inline constexpr const char* channelLockedMessage =
        "During a concert take every channel records until Stop; stopping one channel would trim the others.";

    /** FR-CAP-31: the channel lock is active for the whole lifetime of the
        concert recorder (`begin`/Open until `finalize`): the plan's tracks were
        created and armed from the plan, so any edit that stops or remaps a
        channel after `begin` would make the final channel lengths differ. */
    inline constexpr bool channelLockActive (bool hasRecorder, bool recorderActive) noexcept
    {
        return hasRecorder && recorderActive;
    }

    /** FR-CAP-31: true when moving `before` -> `after` would stop or remap the
        recording of a channel. Volume, pan, track name, trim and take history
        are safe; enabling/disabling/re-arming inputs, changing a role, an input
        mapping, the track count or a track's arm is not. */
    inline bool modelChangeAffectsChannelRecording (const InputTrackModel& before,
                                                    const InputTrackModel& after) noexcept
    {
        const auto& oldInputs = before.getInputs();
        const auto& newInputs = after.getInputs();

        if (oldInputs.size() != newInputs.size())
            return true;

        for (size_t i = 0; i < oldInputs.size(); ++i)
        {
            const auto& a = oldInputs[i];
            const auto& b = newInputs[i];

            if (a.hardwareInput != b.hardwareInput || a.enabled != b.enabled
                || a.armed != b.armed || a.role != b.role)
                return true;

            // `trimDb` is deliberately NOT compared: a record trim change is
            // allowed mid-take (it scales the input, it does not stop it).
        }

        const auto& oldTracks = before.getTracks();
        const auto& newTracks = after.getTracks();

        if (oldTracks.size() != newTracks.size())
            return true;

        for (size_t i = 0; i < oldTracks.size(); ++i)
        {
            const auto& a = oldTracks[i];
            const auto& b = newTracks[i];

            if (a.index != b.index || a.inputHardware != b.inputHardware
                || a.armed != b.armed)
                return true;
        }

        // Name/volume/pan/takes/engineItemID may change freely.
        return false;
    }

    /** One preallocation decision for a growing channel segment. */
    struct PreallocStep
    {
        bool reserve = false;          ///< True when a new reservation is needed.
        juce::int64 newReserved = 0;   ///< Total reserved after this step.
        juce::int64 delta = 0;         ///< Bytes to reserve NOW (never the total).

        bool operator== (const PreallocStep& o) const noexcept
        {
            return reserve == o.reserve && newReserved == o.newReserved && delta == o.delta;
        }
    };

    /** Low-water mark before a top-up: a quarter of the growth step. */
    inline constexpr juce::int64 lowWaterDivisor = 4;

    /** FR-CAP-30: plans the reservation for a channel whose payload is
        `writtenBytes` and that already has `reservedBytes` reserved.

        * The first call reserves `initialTargetBytes` (the take's known duration
          or the 15-minute default); only if the writer is already past that
          target does it reserve `written + step` instead.
        * A growth top-up happens once the remaining headroom falls to
          `growthStepBytes / lowWaterDivisor` and tops the reservation up to
          `written + growthStepBytes`, so the tail stays bounded by one step
          (5 min) instead of growing linearly with the take (`reserved += step`
          at a 75 %-of-reserved trigger outran the writer and accumulated an
          unbounded tail).
        * `delta` is ALWAYS the difference (`newReserved - reservedBytes`), never
          the new total: macOS `F_PREALLOCATE`/`F_PEOFPOSMODE` adds the requested
          length on top of the blocks already allocated. */
    inline PreallocStep planPreallocStep (juce::int64 reservedBytes,
                                          juce::int64 writtenBytes,
                                          juce::int64 initialTargetBytes,
                                          juce::int64 growthStepBytes) noexcept
    {
        if (reservedBytes <= 0)
        {
            if (initialTargetBytes <= 0)
                return {};

            // Normally the initial target (15 min / the take limit) is well ahead
            // of the first frames. If the writer is already past it (a tiny limit
            // or a late first tick), reserve its head-room on top of what exists.
            auto target = initialTargetBytes;

            if (writtenBytes >= target && growthStepBytes > 0)
                target = writtenBytes + growthStepBytes;

            return { true, target, target };
        }

        if (growthStepBytes <= 0)
            return {};

        const auto headroom = reservedBytes - writtenBytes;

        if (headroom > growthStepBytes / lowWaterDivisor)
            return {};

        const auto target = juce::jmax (reservedBytes + 1,
                                        writtenBytes + growthStepBytes);

        return { true, target, target - reservedBytes };
    }
}
