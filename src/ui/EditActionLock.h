// raw-radio-studio — "the Edit is owned by an offline render" lock (pure, testable).
//
// An offline render (`EditRenderer`) reads the Edit AND its in-process plugins, so
// while one runs the session is LOCKED FOR EDITING. Concretely - and nothing stronger
// is claimed than what is listed here:
//
//   * MainComponent's own actions refuse: buttons, menu items, shortcuts and the
//     transport, all through `anyExportBusy()`;
//   * the panels that mutate the Edit THEMSELVES are disabled as a whole in
//     `refreshTransportUi`: the Inputs/Tracks panel (input/track model + save), the
//     Markup overlay (marker/region authoring + save), the piano-roll overlay (MIDI
//     edits), the routing panel (sends/submixes + save), the plugin browser
//     (insert/remove/presets + save) and the per-track FX panel (built-in
//     insert/remove/parameter edits + save) - see `lockedPanels`;
//   * the timeline, mixer, device panel and the transport controls are disabled too.
//
// EXCEPTION (P4-3c): `ReferenceAbPanel` is deliberately NOT in `lockedPanels`.
// It owns the A/B measurement lock itself and must keep `Cancel` clickable while
// `isEditLockedByAbMeasurement()` is true; foreign offline renders reach it via
// `setExportBusy(...)` (it is inert for those, values stay visible).
//
// The decision is a pure function so it is unit-tested (the GUI components are not
// part of any test binary) and every call site shares ONE definition:
//
//     MainComponent::anyExportBusy() == editlock::editActionsLocked (a, b, c, d)
//
// A child component added later that can write to the Edit must be added to
// `lockedPanels` AND disabled in `refreshTransportUi`; the list is data so a unit test
// catches an entry that disappears.

#pragma once

#include <array>

namespace rrs::editlock
{
    /** The child panels disabled as a WHOLE while a render owns the Edit. They keep
        painting and reading their models - only clicks stop. Kept as data so a unit
        test can assert none of them silently drops out of the lock. */
    inline constexpr std::array<const char*, 7> lockedPanels { "inputs-tracks", "markup",
                                                              "piano-roll", "routing",
                                                              "plugins", "fx",
                                                              "automation" };

    /** True while ANY offline render owns the Edit: a full/session export, a stems
        batch, the Markup panel's single-region render, or a background A/B
        measurement (its mix render). */
    inline bool editActionsLocked (bool sessionExport, bool stemsExport,
                                   bool regionExport, bool abMeasurement) noexcept
    {
        return sessionExport || stemsExport || regionExport || abMeasurement;
    }

    inline bool editActionsLocked (bool sessionExport, bool stemsExport,
                                   bool regionExport) noexcept
    {
        return editActionsLocked (sessionExport, stemsExport, regionExport, false);
    }
}
