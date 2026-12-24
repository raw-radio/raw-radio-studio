// raw-radio-studio — mentor context export (R7-1, FR-MM-16).
//
// Gathers the read-only `mentor::Context` from an open `Session` (a concert
// session imported from a `StudioProject`) and writes `studio/mentor/context.json`
// atomically (temp sibling + rename).
//
// Read-only contract: the caller opens the session with `persist = false`; this
// module never mutates the Edit, never writes `raw/`/`record.json` and never
// touches `<studio>/session.tracktionedit` or `notes.json` — its only write is
// the context file itself. Metrics come from existing `*.report.json` files under
// `<studio>/Renders` (read only); nothing is measured or rendered here.

#pragma once

#include <juce_core/juce_core.h>

#include <vector>

#include "studio/MentorContext.h"

namespace rrs
{
    class Session;
    class StudioProject;
}

namespace rrs::mentor
{
    /** Default destination: `<root>/studio/mentor/context.json`. */
    juce::File defaultContextFile (const StudioProject& project);

    /** Builds the context from the open session (read-only; message thread only).
        `out` is filled even when warnings are present. Returns false only when
        there is nothing to describe (null Session/StudioProject — never in the CLI). */
    bool buildContext (const Session& session, const StudioProject& project, Context& out);

    /** Serialises `context` deterministically and writes it atomically to
        `destination` (creating the parent directory). On failure the previous file
        is left untouched and `error` explains why. */
    bool writeContextFile (const juce::File& destination, const Context& context,
                           juce::String& error);

    /** `buildContext` + `writeContextFile`. An empty `destination` uses
        `defaultContextFile(project)`. Returns false with `error` on failure. */
    bool exportContext (const Session& session, const StudioProject& project,
                        const juce::File& destination, juce::String& error);
}
