// raw-radio-studio — apply a parsed JSON mix recipe through the Session (engine side).
//
// Owner request 2026-12-14: the mix must be repeatable headlessly, so this is the ONE
// place that turns a `mixrecipe::Recipe` into Session calls. It adds no engine: every
// step uses an existing API (fader/pan/mute/solo, master gain, cue mixes and their
// sends, `insertPlugin`) and the plugin identity list (`Session::getTrackPlugins`).
//
// Idempotency (a recipe is re-applied after every tweak, so it must converge):
//   * a bus is a cue mix found BY NAME — an existing one is reused, never duplicated;
//   * the return track is always routed back to the MASTER mix (`createCueMix`
//     prefers a free hardware pair for monitoring, which is not part of a mix);
//   * a plugin whose (vendor, name) is already in a track's chain is SKIPPED, so
//     re-running the same recipe does not stack duplicates.
//
// Failures are collected (one `error: …` line each) and the recipe is then NOT saved:
// the fader/pan/mute/send state of a failed run is not written to the project. (The
// structural steps `createCueMix`/`insertPlugin` persist themselves through their
// existing Session API — that is pre-existing behaviour, not something this layer
// adds.) On success the caller's one `save()` + audit copy is done here.
//
// Message thread only. Nothing here touches the audio thread or the cm `raw/`.

#pragma once

#include <JuceHeader.h>

#include "studio/MixRecipe.h"

namespace rrs
{
    class PluginHost;
    class Session;

    namespace mixrecipe
    {
        /** What one application did. `ok` == no errors. */
        struct Outcome
        {
            bool ok = false;
            int tracks = 0;    ///< `tracks[]` entries applied.
            int buses = 0;     ///< `buses[]` entries created OR reused.
            int sends = 0;     ///< `sends[]` entries applied.
            int plugins = 0;   ///< plugins actually inserted (skipped ones are not counted).
            juce::StringArray warnings;
            juce::StringArray errors;
        };

        /** Applies `recipe` to `session`, looking plugins up in `host`'s scanned list.
            Persists once (save + audit copy) on success only. */
        Outcome apply (Session& session, const Recipe& recipe, PluginHost& host);
    }
}
