// raw-radio-studio - the keyboard-hotkey gates (pure, juce-free).
//
// Two classes of shortcut live in MainComponent::keyPressed() and they answer to
// DIFFERENT focus rules:
//
//   * transport / arm / record / time-zoom (Space, R, A, Home, +/-, plain Z) -
//     "focus must not get in the way of the transport": they act under ANY control's
//     focus, INCLUDING the read-only status line, and only a WRITABLE text field takes
//     them away;
//   * clip edits (S/D/L/F) - they belong to the arrangement: only MainComponent itself
//     (the timeline) may own the focus.
//
// Both gates are closed while the MIDI piano-roll overlay is open (Space/R would
// otherwise start the transport/record mid-edit).
//
// Why the rule lives here, unit-tested: the status line used to be a juce::Label and
// became a selectable, read-only juce::TextEditor. A read-only TextEditor still answers
// `dynamic_cast<juce::TextEditor*>` and still passes every key up to us EXCEPT
// Cmd+C/Cmd+A. So a naive "is the focused component a TextEditor?" test-field probe
// killed Space/R/A/Home/+/-/Z on the status line, while a "the arrangement OR the status
// line" clip gate let 'd' duplicate a clip exactly when the engineer was selecting an
// error to copy. Both regressions have the same root: the focus kind must be classified,
// never guessed from one dynamic_cast.

#pragma once

namespace rrs::hotkeys
{
    /** What owns the keyboard focus right now (`MainComponent` classifies the JUCE
        component; this enum is the juce-free half of the rule). */
    enum class Focus
    {
        /** The timeline itself (`MainComponent`): the arrangement. */
        Arrangement,
        /** The read-only, selectable status line (`statusLabel`). It consumes nothing
            but Cmd+C/Cmd+A, so it is NOT a text-field gate. */
        StatusLine,
        /** Any writable text editor (rename, search, a dialog field): it keeps every
            key for itself. */
        TextField,
        /** Anything else that can take the focus: a Button, a combo, the
            Inputs/Tracks rows, a mixer fader label... */
        OtherControl
    };

    struct Gates
    {
        /** Space / R / A / Home / + / - / plain Z. */
        bool transport = false;
        /** S / D / L / F (split, duplicate, loop, crossfade the selected clip). */
        bool clipEdit = false;
    };

    inline Gates gates (Focus focus, bool pianoRollVisible) noexcept
    {
        if (pianoRollVisible)
            return {}; // both classes closed: the MIDI overlay owns the keys

        Gates g;
        g.transport = focus != Focus::TextField;
        g.clipEdit = focus == Focus::Arrangement;
        return g;
    }
}
