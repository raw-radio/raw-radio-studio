// raw-radio-studio — UI classification of a single-region export outcome (pure).
//
// P4-2 review fix: the Markup panel used its own `cancelRequested` flag to decide
// between "cancelled" and an error/success report. A render that FAILED while the
// user pressed Cancel, or one that COMPLETED (`done`) before the cancel landed,
// was misreported as "Export cancelled" — hiding the real error or the written
// file. The panel now classifies from what the exporter actually returned:
//
//   * no errors + at least one written file  -> Success (even if Cancel was clicked);
//   * every error is a `... Cancelled` entry -> Cancelled (user cancel);
//   * any other error (or nothing written, no error) -> Error — a real failure is
//     never masked as cancelled, and a partial batch with an error is an Error.

#pragma once

#include <juce_core/juce_core.h>

namespace rrs::regionexportui
{
    enum class RegionExportOutcomeKind
    {
        success,
        cancelled,
        error
    };

    /** True for the exporter's cancel marker: `"Cancelled"` or the per-file
        `error: <name>: Cancelled` line (exact suffix, case-sensitive). */
    inline bool isRegionExportCancelledError (const juce::String& error)
    {
        const auto trimmed = error.trim();
        const bool exact = trimmed == juce::String ("Cancelled");
        const bool suffixed = trimmed.endsWith ("Cancelled");
        return exact || suffixed;
    }

    /** Classifies one region export from its actual outcome (see header note).
        `writtenCount` is the number of files rendered into `outcome.written`. */
    inline RegionExportOutcomeKind classifyRegionExportOutcome (const juce::StringArray& errors,
                                                                int writtenCount) noexcept
    {
        if (errors.isEmpty())
            return writtenCount > 0 ? RegionExportOutcomeKind::success
                                    : RegionExportOutcomeKind::error;

        if (writtenCount == 0)
        {
            bool allCancelled = true;

            for (const auto& error : errors)
                if (! isRegionExportCancelledError (error))
                {
                    allCancelled = false;
                    break;
                }

            if (allCancelled)
                return RegionExportOutcomeKind::cancelled;
        }

        return RegionExportOutcomeKind::error;
    }
}
