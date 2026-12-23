// raw-radio-studio — lifecycle stage of one WAV export + pure cancel policy.
//
// Kept free of Tracktion/JUCE so the unit binary can cover the cancel decision
// (FR-MST-4, P4-2 review): when the user clicks Cancel in the progress dialog,
// the stage decides whether the queued completion must deliver the real error
// (`failed`), the files are already installed (`done` -> finish as SUCCESS, not
// "cancelled") or the render must be cancelled and cleaned up as cancelled.

#pragma once

namespace rrs
{
    /** Lifecycle of one export handle (P4-1). `rendering` is the engine offline
        render; `measuring` is the background engine-meter measurement + report
        write (never on the message thread); `done`/`failed`/`cancelled` are
        terminal. */
    enum class WavRenderStage
    {
        rendering,
        measuring,
        done,
        cancelled,
        failed
    };

    /** What the UI's Cancel click must do for a handle in this stage. */
    enum class WavCancelDecision
    {
        /** Cancel + join + clean up and report "cancelled". */
        cancelAndReportCancelled,
        /** The WAV+report are already installed (`done`): finish as success. */
        finishAsSuccess,
        /** Already failed: let the queued completion deliver the real error. */
        waitForCompletion
    };

    inline WavCancelDecision wavCancelDecisionFor (WavRenderStage stage) noexcept
    {
        switch (stage)
        {
            case WavRenderStage::done:   return WavCancelDecision::finishAsSuccess;
            case WavRenderStage::failed: return WavCancelDecision::waitForCompletion;
            case WavRenderStage::rendering:
            case WavRenderStage::measuring:
            case WavRenderStage::cancelled:
                break;
        }

        return WavCancelDecision::cancelAndReportCancelled;
    }
}
