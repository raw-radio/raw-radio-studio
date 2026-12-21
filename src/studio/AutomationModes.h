// raw-radio-studio — automation modes and write-on-move rules (P2-1b; FR-AUT-3/4).
//
// Pure (juce_core only, no engine, no GUI) so the unit-test binary can cover the
// mode mapping and the punch-out rules without Tracktion.
//
// The engine (`tracktion_AutomationMode.h`, pinned Tracktion Engine 3.5.0) defines
// `AutomationMode { read, touch, latch, write }`; this enum mirrors it 1:1 (Session
// converts with explicit switches). The mode is stored PER TARGET on the track
// (`Track::automationMode`; a track's volume and pan share it; the master track has
// its own) and is persisted in the `.tracktionedit`; default is `read`.
//
// Write-on-move applicability (FR-AUT-4; UX default 6 — no automation writes during a
// concert/studio take): only while the transport plays, the target is in a non-Read
// mode, and the transport is not recording. Punch-out rules mirror the engine's
// `AutomationRecordManager`: touch/write punch out at gesture end; latch keeps
// writing until the transport stops; write switches the target to latch on punch-out.

#pragma once

#include <juce_core/juce_core.h>

#include <optional>

namespace rrs::automation
{
    /** The automated parameter mode (engine `AutomationMode`, 1:1). */
    enum class Mode
    {
        read,
        touch,
        latch,
        write
    };

    inline bool isValidMode (Mode mode) noexcept
    {
        return mode == Mode::read || mode == Mode::touch || mode == Mode::latch
               || mode == Mode::write;
    }

    /** The engine's string id ("read" / "touch" / "latch" / "write"). */
    inline const char* modeName (Mode mode) noexcept
    {
        switch (mode)
        {
            case Mode::read:  return "read";
            case Mode::touch: return "touch";
            case Mode::latch: return "latch";
            case Mode::write: return "write";
        }

        return "read";
    }

    /** Strict parser of the engine id; anything else -> nullopt. */
    inline std::optional<Mode> modeFromString (const juce::String& text) noexcept
    {
        if (text == "read")  return Mode::read;
        if (text == "touch") return Mode::touch;
        if (text == "latch") return Mode::latch;
        if (text == "write") return Mode::write;

        return std::nullopt;
    }

    /** FR-AUT-4 / UX default 6: moving a fader/pan records only while the transport
        is playing, the target is in a writing mode, and no take is recording. */
    inline bool writesOnValueChange (bool playing, Mode mode, bool isRecording) noexcept
    {
        return playing && ! isRecording && isValidMode (mode) && mode != Mode::read;
    }

    // Test-only helpers (kept in this pure header so the unit binary can assert the
    // documented contract; the engine's AutomationRecordManager performs the actual
    // punch-out): touch and write punch out on gesture end; latch keeps writing until
    // the transport stops; write switches the target to latch (`write -> latch`).
    inline bool punchesOutOnGestureEnd (Mode mode) noexcept
    {
        return mode == Mode::touch || mode == Mode::write;
    }

    inline Mode modeAfterGesturePunchOut (Mode mode) noexcept
    {
        return mode == Mode::write ? Mode::latch : mode;
    }
}
