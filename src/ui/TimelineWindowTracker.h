// raw-radio-studio — the take-frozen timeline window (JIT).
//
// The arrangement draws the whole session fitted across the viewport, and the
// timeline LENGTH grows with the transport while recording — so re-fitting it every
// frame re-scaled every x on screen and the already-recorded wave visibly slid left
// (measured on the old code: the take's left edge moved −11 px in 0.47 s ≈ 1 px per
// frame at 30 Hz). This tracker keeps the window STABLE for the duration of a take:
//
//   * the span is frozen at the value that was in effect when the take started,
//   * when the head reaches the right edge the window advances in WHOLE PAGES — one
//     discrete jump per page, never a continuous re-scale,
//   * the freeze is REBUILT for a different take, and in particular for a take that
//     starts LEFT of the frozen window (rewind / "go to start" between takes):
//     without that rule the page loop could only ever push the origin right and the
//     new take would sit entirely off-screen,
//   * the freeze is RELEASED as soon as the transport stops recording (stop, pause,
//     or the take ending) — so the view returns to the normal full-timeline fit, at
//     the price of ONE unavoidable jump at the stop.
//
// Pure state machine (no JUCE components, no engine): unit-tested directly, and
// driven once per frame by the window so painting and hit-testing share one value.

#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

#include "ui/TimelineMapping.h"

namespace rrs::timeline_view
{
    class TakeFrozenWindow
    {
    public:
        /** Recomputes the window from the current take state.

            `recording` is the transport recording flag; `takeActive`/`takeStart`/
            `takeEnd` describe the active take (its range), and `displayLength` is the
            normal, unfrozen length (the whole-timeline fit) to fall back to. */
        const Window& update (bool recording, bool takeActive, juce::int64 takeId,
                              double takeStart, double takeEnd, double displayLength)
        {
            return updateWithWindow (recording, takeActive, takeId, takeStart, takeEnd,
                                     fromLength (displayLength));
        }

        /** Same state machine, but the span to freeze comes from `baseWindow`
            (the user's current zoom/pan) instead of the whole-timeline fit. R3 made
            the span a USER setting, so a take must freeze THAT span — deriving it
            from the growing session length would squeeze every clip on screen,
            exactly the re-fit R3 removed. When the take's start lies outside
            `baseWindow`, the window is shifted minimally so the take is visible. */
        const Window& updateWithWindow (bool recording, bool takeActive, juce::int64 takeId,
                                        double takeStart, double takeEnd, Window baseWindow)
        {
            if (! takeActive || takeId == 0)
            {
                // No take range: if the transport is still RECORDING the range is
                // momentarily unavailable (a starved message thread, a device change
                // in progress) — hold the frozen window rather than re-scaling the
                // recorded part. Only a real end (stop/pause) releases it.
                if (recording && frozen)
                    return current;

                frozen = false;
                frozenTakeStart = -1.0;
                current = baseWindow;
                return current;
            }

            // SAME TAKE = same identity AND same start. The identity (the engine's
            // recording file) is what makes this robust: a NEW take rebuilds the freeze
            // even when it starts at the same time as the previous one — without that,
            // a window already paged past the start would hide the new take completely
            // (the blocker this rule exists for). Within one take nothing ever rebuilds,
            // not even after a page flip moved the origin past the take's start.
            const bool sameTake = frozen && takeId == frozenTakeId
                                  && std::abs (takeStart - frozenTakeStart) < 1.0e-6;

            if (! sameTake)
            {
                // Freeze the user's current span. `displayLength`/`baseWindow` already
                // contain the session floor, and the take's start is brought inside the
                // window below so the whole start is visible.
                frozen = true;
                frozenTakeId = takeId;
                frozenTakeStart = takeStart;
                current = baseWindow;

                if (current.spanSeconds <= 0.0)
                    current = fromLength (juce::jmax (baseWindow.spanSeconds, takeStart));

                const auto margin = current.spanSeconds * 0.05;

                if (takeStart < current.originSeconds + margin
                    || takeStart > current.originSeconds + current.spanSeconds - margin)
                    current.originSeconds = juce::jmax (0.0, takeStart - margin);
            }

            // Whole-page advance so the head stays visible without ever re-scaling what
            // is already recorded.
            while (takeEnd > current.originSeconds + current.spanSeconds)
                current.originSeconds += current.spanSeconds;

            return current;
        }

        /** The window to draw and to hit-test with (valid until the next `update`). */
        const Window& window() const noexcept      { return current; }

        /** True while a take is holding the span frozen. */
        bool isFrozen() const noexcept             { return frozen; }

        /** The window the current freeze was built for (-1 when not frozen). */
        double frozenStart() const noexcept        { return frozenTakeStart; }

        /** The take identity the current freeze belongs to (0 when not frozen). */
        juce::int64 frozenId() const noexcept      { return frozenTakeId; }

    private:
        Window current { 0.0, 1.0 };
        bool frozen = false;
        double frozenTakeStart = -1.0;
        juce::int64 frozenTakeId = 0;
    };
}
