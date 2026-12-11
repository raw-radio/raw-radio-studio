// raw-radio-studio — the status-line policy (pure, juce-free).
//
// The bottom status line carries three kinds of message:
//   * PROGRESS — "Recording: 8 channels", "Session: <path>", an import summary;
//   * WARNING  — a studio warning (an engine rebuild during a take, a trim, an xrun);
//   * ERROR    — a refused action or a P0 safety message.
//
// A "sticky" failure (a deferred save that did not land) holds the line for a while so
// the operator notices it. The first implementation let the sticky swallow EVERYTHING —
// including the P0 "input and output are the SAME device - use HEADPHONES" warning and a
// refused Record — because `showStatus` returned early on the hold, and the warning
// channel had already advanced its "shown" sequence, so the message was lost for good.
//
// The rule is one line long and lives here, unit-tested:
//   * a sticky suppresses PROGRESS only;
//   * warnings and errors are ALWAYS shown, and while a sticky holds they own the line
//     until the transient window expires (the sticky is re-asserted afterwards).

#pragma once

namespace rrs::statusline
{
    enum class Kind
    {
        Progress,
        Warning,
        Error
    };

    struct Decision
    {
        /** Put the new message on the status line. */
        bool show = true;
        /** A sticky failure currently holds the line. */
        bool stickyActive = false;
        /** The message took the line from an active sticky: re-assert the sticky once the
            transient window expires. */
        bool armTransient = false;
    };

    inline Decision decide (Kind kind, bool stickyActive) noexcept
    {
        Decision decision;
        decision.stickyActive = stickyActive;

        if (kind == Kind::Progress)
        {
            // Progress never erases an unresolved failure.
            decision.show = ! stickyActive;
            return decision;
        }

        // Warnings and errors are never swallowed; the sticky returns after them.
        decision.show = true;
        decision.armTransient = stickyActive;
        return decision;
    }
}
