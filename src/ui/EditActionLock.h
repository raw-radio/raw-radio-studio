// raw-radio-studio — "the Edit is owned by an offline render" lock (pure, testable).
//
// An offline render (`EditRenderer`) reads the Edit AND its in-process plugins, so
// while one runs NOTHING may mutate the Edit: not a button, not a shortcut, not a
// menu item. That rule used to be spelled per call site (`exportInProgress` here,
// `stemsInProgress` there) and the Markup panel's region render slipped through
// (review B1: Undo/Redo/Split/Delete/Duplicate/Loop/Crossfade/Stretch stayed live
// during a region export).
//
// The decision lives here, as a pure function, so it is unit-tested (the GUI component
// is not part of any test binary) and every call site shares ONE definition:
//
//     MainComponent::anyExportBusy() == editlock::editActionsLocked (a, b, c)
//
// Anything that mutates or replaces the Edit must gate on it.

#pragma once

namespace rrs::editlock
{
    /** True while ANY offline render owns the Edit: a full/session export, a stems
        batch, or the Markup panel's single-region render. */
    inline bool editActionsLocked (bool sessionExport, bool stemsExport,
                                   bool regionExport) noexcept
    {
        return sessionExport || stemsExport || regionExport;
    }
}
