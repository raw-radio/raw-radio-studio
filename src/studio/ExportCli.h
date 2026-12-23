// raw-radio-studio — CLI validation for the mastering render flags (pure).
//
// FR-MST-2/7: `--normalise-lufs`, `--true-peak` and `--plain-render` only make
// sense for a render (`--export-session` or `--export-regions`). Without one
// they used to be silently ignored (the process would even open the GUI), so a
// typo looked like a successful run. The rule lives here — free of the engine
// and the CLI parser — so the unit binary covers it and `main()` cannot drift
// from the shipped contract:
//
//   * a mastering flag without `--export-session`/`--export-regions` is an error;
//   * `--plain-render` cannot be combined with `--normalise-lufs`/`--true-peak`.

#pragma once

#include <juce_core/juce_core.h>

namespace rrs::exportcli
{
    /** Which render/mastering flags the command line carried. */
    struct RenderFlags
    {
        bool exportSession = false;
        bool exportRegions = false;
        bool normaliseLufs = false;
        bool truePeak = false;
        bool plainRender = false;
    };

    struct Validation
    {
        bool ok = true;
        /** Short reason without the "error: " prefix; empty when ok. */
        juce::String error;
    };

    /** Validates the mastering/render flag combination (see header note).
        The message names the flags actually given so the operator sees exactly
        what was wrong. */
    inline Validation validateRenderFlags (const RenderFlags& flags)
    {
        if (! flags.exportSession && ! flags.exportRegions)
        {
            juce::String names;
            const auto add = [&names] (const char* name)
            {
                if (names.isNotEmpty())
                    names += "/";

                names += name;
            };

            if (flags.normaliseLufs)
                add ("--normalise-lufs");

            if (flags.truePeak)
                add ("--true-peak");

            if (flags.plainRender)
                add ("--plain-render");

            if (names.isNotEmpty())
                return { false, names + " need --export-session or --export-regions" };
        }

        if (flags.plainRender && (flags.normaliseLufs || flags.truePeak))
            return { false, "--plain-render cannot be combined with "
                             "--normalise-lufs/--true-peak" };

        return {};
    }

    /** Same rule over the raw argument list (the form `main()` uses so the check
        runs BEFORE `--version`, `--measure`, `--list-plugins` and every selftest
        mode — a mastering flag can never be silently swallowed by an early
        headless path). */
    inline Validation validateRenderFlagsFromArgs (const juce::StringArray& args)
    {
        RenderFlags flags;
        flags.exportSession = args.contains ("--export-session");
        flags.exportRegions = args.contains ("--export-regions");
        flags.normaliseLufs = args.contains ("--normalise-lufs");
        flags.truePeak = args.contains ("--true-peak");
        flags.plainRender = args.contains ("--plain-render");
        return validateRenderFlags (flags);
    }
}
