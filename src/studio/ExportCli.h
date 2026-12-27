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
        // MP3 companion flags (owner: MP3 is on by default for mix renders).
        bool mp3 = false;
        bool noMp3 = false;
        bool mp3Tags = false;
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

            if (flags.mp3)
                add ("--mp3");

            if (flags.noMp3)
                add ("--no-mp3");

            if (flags.mp3Tags)
                add ("--mp3-tags");

            if (names.isNotEmpty())
                return { false, names + " need --export-session or --export-regions" };
        }

        if (flags.plainRender && (flags.normaliseLufs || flags.truePeak))
            return { false, "--plain-render cannot be combined with "
                             "--normalise-lufs/--true-peak" };

        if (flags.mp3 && flags.noMp3)
            return { false, "--mp3 cannot be combined with --no-mp3" };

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
        flags.mp3 = args.contains ("--mp3");
        flags.noMp3 = args.contains ("--no-mp3");
        flags.mp3Tags = args.contains ("--mp3-tags");
        return validateRenderFlags (flags);
    }

    /** R7-1 (FR-MM-16): `--export-context [<file>]` exports the mentor context
        for an OPEN session (`--open-project`). It is a standalone read-only
        export: it needs `--open-project` and cannot be combined with `--verify`,
        `--apply-mix`, authoring or render/export/mastering flags (a typo would
        otherwise silently run a different mode). Pure, so the unit binary pins
        the contract and `main()` cannot drift from it. */
    inline Validation validateExportContextFromArgs (const juce::StringArray& args)
    {
        if (! args.contains ("--export-context"))
            return {};

        if (! args.contains ("--open-project"))
            return { false, "--export-context needs --open-project <project-or-recording-dir>" };

        const char* const conflicts[] = {
            "--verify", "--apply-mix", "--add-marker", "--add-region",
            "--export-session", "--export-regions", "--export-multitrack",
            "--export-stems", "--include-master", "--normalise-lufs", "--true-peak",
            "--plain-render", "--mp3", "--no-mp3", "--mp3-tags",
            "--region", "--range", "--tracks", "--no-scenes",
            // Early headless modes (before `--open-project` is reached): without
            // listing them `--export-context --list-plugins` would exit 0 without
            // exporting a context. `--version` is included for the same reason.
            "--version", "--list-devices", "--list-plugins", "--measure",
            "--selftest-plugin-scan", "--selftest-time-stretch", "--selftest-midi",
            "--selftest-record", "--selftest-multitrack", "--selftest-concert-session",
            "--selftest-inputs", "--selftest-playback", "--record-session",
            "--rebuild-from-record", "--bench-project"
        };

        juce::String names;

        for (auto* flag : conflicts)
        {
            if (! args.contains (flag))
                continue;

            if (names.isNotEmpty())
                names += "/";

            names += flag;
        }

        if (names.isNotEmpty())
            return { false, "--export-context cannot be combined with " + names };

        return {};
    }
}
