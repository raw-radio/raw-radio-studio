// raw-radio-studio — mentor context model + deterministic JSON serialisation (R7-1, FR-MM-16).
//
// The out-of-app mentor (an opencode skill/agent, NG12) reads ONE exported document
// per session: `studio/mentor/context.json`. This header owns its shape (schema v1),
// the deterministic serialisation and the small pure helpers (path relativisation,
// SHA-256 of the guide). It is **engine-free** (JUCE core + cryptography only) so the
// unit binary covers the schema/determinism/secrets contract without a Tracktion
// Edit; `MentorContextExport.{h,cpp}` gathers the data from a live `Session`.
//
// Guarantees (unit-tested):
//   * deterministic — two serialisations of the same context are byte-identical
//     (sorting inside `toJson()`; the only time-varying field is `generatedAt`);
//   * canonical ordering — every list is sorted with plain code-point lexical
//     order (JUCE `String::compare` == Python `<`/`sorted`), NOT natural or
//     case-insensitive order: tracks by numeric `index`, buses `name`, sends
//     `(trackIndex, bus)`, regions `(startSeconds, endSeconds, label, markerId)`,
//     markers `(seconds, label, markerId)`, metrics `file`, warnings sorted
//     case-sensitively and deduplicated by exact string;
//   * no plugin state — plugins are described by identity/params/enabled, never a
//     base64/opaque state chunk, and no secrets/env/endpoints/private addresses;
//   * relative paths only — session paths are relative to the session root (the
//     root is always `.`); an external path degrades to its file name; warning
//     text has absolute paths scrubbed to `<path>`;
//   * numbers are rounded to fixed decimals so capture noise cannot churn the file.
//
// Schema v1 (keys in this order):
//   {
//     "schemaVersion": 1,
//     "generatedAt": "YYYY-MM-DDTHH:MM:SSZ",
//     "tool": { "name", "version" },
//     "session": { "slug", "name", "root", "editFile", "studioDir", "sampleRate",
//                  "channels", "editLengthSeconds", "source" },
//     "tracks": [ { "index", "name", "role"?, "gainDb", "pan", "muted",
//                   "linkedGroup"?, "plugins": [...], "clipsCount" } ],
//     "buses":  [ { "name", "returnGainDb", "plugins": [...] } ],
//     "sends":  [ { "trackIndex", "bus", "levelDb", "enabled" } ],
//     "master": { "gainDb", "plugins": [...], "masteringTargets": {...} },
//     "regions": [ { "label", "startSeconds", "endSeconds", "markerId", "hasScene" } ],
//     "markers": [ { "label", "seconds", "markerId" } ],
//     "metrics": [ { "file", "measured": { "integratedLufs", "truePeakDb",
//                   "samplePeakDb", "monoSumIntegratedLufs"?, "monoSumTruePeakDb"?,
//                   "deltaStereoMonoLu"? } } ],
//     "warnings": [ ... ],
//     "guide": { "path": "docs/MIXING_GUIDE.md", "sha256" }
//   }
// A plugin entry: `{ "kind": "builtin", "builtin", "name", "enabled", "params" }` or
// `{ "kind": "external", "format", "vendor", "name", "enabled", "missing" }`.
// Field notes:
//   * `session.source` is `"concert-project"` (cm project: `session.json` +
//     `raw/recording.json`) or `"recording-root"` (bare recording: `record.json`);
//   * `session.root` is always `"."` and the other session paths are relative to
//     it (`studio/...`, never absolute);
//   * `buses[]` are the cue-mix returns (each grouped with its `sends[]` entry by
//     `bus` name; return tracks are NOT listed in `tracks[]`);
//   * `sends[]` are the per-track sends into those buses (`enabled:false` only when
//     a level was set explicitly; `trackIndex` is 1-based like `tracks[].index`);
//   * gains (`tracks[].gainDb`, `buses[].returnGainDb`, `master.gainDb`) span
//     -100..+12 dB — `-100` is the fader mute detent; `sends[].levelDb` is
//     -100..+12 dB; `pan` is -1..+1.

#pragma once

#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace rrs::mentor
{
    inline constexpr int schemaVersion = 1;
    inline constexpr const char* toolNameDefault = "raw-radio-studio";
    inline constexpr const char* guideRelativePath = "docs/MIXING_GUIDE.md";

    /** Rounds to `decimals` places and normalises -0.0 to 0.0 (a non-finite value
        becomes 0.0) so equal states serialise byte-identically. */
    inline double roundDecimal (double value, int decimals)
    {
        if (! std::isfinite (value))
            return 0.0;

        const double scale = std::pow (10.0, (double) decimals);
        const double rounded = std::round (value * scale) / scale;
        return rounded == 0.0 ? 0.0 : rounded;
    }

    /** `file` expressed relative to `root` with `/` separators when it is INSIDE
        the root; the file name alone when it is not (never an absolute path). The
        root itself maps to `.`. */
    inline juce::String relativeInsideRoot (const juce::File& root, const juce::File& file)
    {
        if (file == juce::File())
            return {};

        if (root != juce::File() && file == root)
            return ".";

        if (root != juce::File())
        {
            const auto relative = file.getRelativePathFrom (root);

            if (relative.isNotEmpty()
                && relative != ".."
                && ! relative.startsWith ("../")
                && ! relative.startsWith ("..\\")
                && ! juce::File::isAbsolutePath (relative))
                return relative.replaceCharacter ('\\', '/');
        }

        return file.getFileName();
    }

    /** The last path component of a stored path string (`/` or `\` separated);
        an empty input stays empty. Used to keep report paths relative. */
    inline juce::String fileNameOf (const juce::String& path)
    {
        auto trimmed = path.trim();

        if (trimmed.isEmpty())
            return {};

        auto file = juce::File (trimmed);
        const auto name = file.getFileName();

        if (name.isNotEmpty())
            return name;

        const auto slash = juce::jmax (trimmed.lastIndexOfChar ('/'),
                                       trimmed.lastIndexOfChar ('\\'));
        return slash >= 0 ? trimmed.substring (slash + 1) : trimmed;
    }

    /** Replaces every absolute path in free text (warnings) with `<path>`: the
        session root first (when given), then any `/Users/`, `/home/`, `/root/`,
        `/tmp/`, `/private/`, `/var/`, `/etc/`, `/opt/`, `/Volumes/`, `/mnt/`,
        `/Applications/` or Windows drive path (`C:\`, `D:/`) at a token boundary.
        A URL's path segment is not touched (the char before `/` is not a boundary). */
    inline juce::String scrubAbsolutePaths (juce::String text, const juce::File& root = {})
    {
        if (text.isEmpty())
            return text;

        if (root != juce::File())
        {
            const auto absolute = root.getFullPathName();

            if (absolute.isNotEmpty())
                text = text.replace (absolute, "<path>");
        }

        static const char* const prefixes[] = {
            "/Users/", "/home/", "/root/", "/tmp/", "/private/", "/var/",
            "/etc/", "/opt/", "/Volumes/", "/mnt/", "/Applications/"
        };

        const auto isBoundary = [] (juce::juce_wchar c)
        {
            return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '(' || c == '"'
                || c == '\'' || c == '[' || c == '{' || c == ',' || c == ';' || c == '='
                || c == ':';
        };

        const auto isStop = [] (juce::juce_wchar c)
        {
            return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '"' || c == '\''
                || c == ')' || c == ']' || c == '}' || c == ',' || c == ';';
        };

        juce::String out;
        const int length = text.length();
        int index = 0;

        while (index < length)
        {
            const auto c = text[index];
            bool starts = false;

            if (c == '/' && (index == 0 || isBoundary (text[index - 1])))
            {
                const auto rest = text.substring (index);

                for (auto* prefix : prefixes)
                    if (rest.startsWith (prefix))
                    {
                        starts = true;
                        break;
                    }
            }
            else if (index + 2 < length && c >= 'A' && c <= 'Z' && text[index + 1] == ':'
                     && (text[index + 2] == '\\' || text[index + 2] == '/')
                     && (index == 0 || isBoundary (text[index - 1])))
            {
                starts = true;
            }

            if (starts)
            {
                int end = index;

                while (end < length && ! isStop (text[end]))
                    ++end;

                out << "<path>";
                index = end;
            }
            else
            {
                out << text.substring (index, index + 1);
                ++index;
            }
        }

        return out;
    }

    /** True when `file` points into the read-only source of the session
        (`raw/`, `audiofiles/`, `record.json`, `journal.jsonl`, `report/`). The
        mentor context must never be written there. */
    inline bool isSessionSourcePath (const juce::File& root, const juce::File& file)
    {
        if (root == juce::File() || file == juce::File())
            return false;

        const auto relative = file.getRelativePathFrom (root).replaceCharacter ('\\', '/');

        if (relative.isEmpty() || relative == ".." || relative.startsWith ("../")
            || juce::File::isAbsolutePath (relative))
            return false;

        return relative == "raw" || relative.startsWith ("raw/")
            || relative == "audiofiles" || relative.startsWith ("audiofiles/")
            || relative == "record.json" || relative == "journal.jsonl"
            || relative == "report" || relative.startsWith ("report/");
    }

    /** Lower-case SHA-256 hex of a byte range (empty when the data is null/size 0 —
        a genuinely empty file hashes its zero bytes via `hashBytes`). */
    inline juce::String sha256HexBytes (const void* data, size_t size)
    {
        if (data == nullptr && size > 0)
            return {};

        juce::SHA256 hash (data, size);
        return hash.toHexString();
    }

    /** Lower-case SHA-256 hex of a file's bytes; empty when the file is unreadable. */
    inline juce::String sha256Hex (const juce::File& file)
    {
        if (! file.existsAsFile())
            return {};

        juce::MemoryBlock data;

        if (! file.loadFileAsData (data))
            return {};

        return sha256HexBytes (data.getData(), data.getSize());
    }

    //==========================================================================
    struct PluginParameter
    {
        juce::String id;       ///< parameter id (or its name when the id is empty)
        double value = 0.0;    ///< the live value in the parameter's own units
    };

    struct PluginEntry
    {
        bool builtin = true;          ///< true = Tracktion built-in effect, false = hosted plugin
        juce::String builtinId;       ///< built-in: catalogue id ("eq", "compressor", ...)
        juce::String format;          ///< external: "VST3" / "AudioUnit" / "LV2"
        juce::String vendor;          ///< external vendor
        juce::String name;            ///< display / plugin name
        bool enabled = true;
        bool missing = false;         ///< external plugin uninstalled / failed to load
        std::vector<PluginParameter> params; ///< built-in only, sorted by id
    };

    struct TrackEntry
    {
        int index = 1;                ///< 1-based audio-track number (recipe addressing)
        juce::String name;
        juce::String role;            ///< concert channel role (when the session has one)
        bool hasRole = false;
        double gainDb = 0.0;
        double pan = 0.0;
        bool muted = false;
        juce::String linkedGroup;     ///< link-group id (`pair_room`, ...)
        bool hasLinkedGroup = false;
        std::vector<PluginEntry> plugins;
        int clipsCount = 0;
    };

    struct BusEntry
    {
        juce::String name;
        double returnGainDb = 0.0;
        std::vector<PluginEntry> plugins;
    };

    struct SendEntry
    {
        int trackIndex = 1;           ///< 1-based source track number
        juce::String bus;             ///< cue-mix (bus) name
        double levelDb = -100.0;
        bool enabled = false;
    };

    struct MasteringTargets
    {
        bool normaliseByLUFS = true;
        double normaliseToLevelDb = -13.5;
        bool limitTruePeak = true;
        double truePeakCeilingDb = -1.0;
        bool dither = false;
    };

    struct RegionEntry
    {
        juce::String label;
        double startSeconds = 0.0;
        double endSeconds = 0.0;
        int markerId = 0;
        bool hasScene = false;
    };

    struct MarkerEntry
    {
        juce::String label;
        double seconds = 0.0;
        int markerId = 0;
    };

    struct MetricEntry
    {
        juce::String file;            ///< rendered file name (relative, never absolute)
        double integratedLufs = 0.0;
        double truePeakDb = 0.0;
        double samplePeakDb = 0.0;
        bool hasMonoSumIntegratedLufs = false;
        double monoSumIntegratedLufs = 0.0;
        bool hasMonoSumTruePeakDb = false;
        double monoSumTruePeakDb = 0.0;
        bool hasDeltaStereoMonoLu = false;
        double deltaStereoMonoLu = 0.0;
    };

    struct SessionInfo
    {
        juce::String slug;
        juce::String name;
        juce::String root = ".";
        juce::String editFile;
        juce::String studioDir;
        int sampleRate = 48000;
        int channels = 0;
        double editLengthSeconds = 0.0;
        juce::String source;          ///< "concert-project" | "recording-root"
    };

    struct GuideInfo
    {
        juce::String path = guideRelativePath;
        juce::String sha256;
    };

    struct Context
    {
        int schemaVersion = mentor::schemaVersion;
        juce::String generatedAt;
        juce::String toolName = toolNameDefault;
        juce::String toolVersion;
        SessionInfo session;
        std::vector<TrackEntry> tracks;
        std::vector<BusEntry> buses;
        std::vector<SendEntry> sends;
        double masterGainDb = 0.0;
        std::vector<PluginEntry> masterPlugins;
        MasteringTargets masteringTargets;
        std::vector<RegionEntry> regions;
        std::vector<MarkerEntry> markers;
        std::vector<MetricEntry> metrics;
        juce::StringArray warnings;
        GuideInfo guide;
    };

    //==========================================================================
    namespace detail
    {
        inline juce::var pluginToVar (const PluginEntry& plugin)
        {
            auto* object = new juce::DynamicObject();
            object->setProperty ("kind", plugin.builtin ? "builtin" : "external");

            if (plugin.builtin)
            {
                object->setProperty ("builtin", plugin.builtinId);
                object->setProperty ("name", plugin.name);
                object->setProperty ("enabled", plugin.enabled);

                auto sorted = plugin.params;
                std::sort (sorted.begin(), sorted.end(),
                           [] (const PluginParameter& a, const PluginParameter& b)
                           {
                               return a.id.compare (b.id) < 0;
                           });

                auto* params = new juce::DynamicObject();

                for (const auto& parameter : sorted)
                    params->setProperty (parameter.id, roundDecimal (parameter.value, 6));

                object->setProperty ("params", juce::var (params));
            }
            else
            {
                object->setProperty ("format", plugin.format);
                object->setProperty ("vendor", plugin.vendor);
                object->setProperty ("name", plugin.name);
                object->setProperty ("enabled", plugin.enabled);
                object->setProperty ("missing", plugin.missing);
            }

            return juce::var (object);
        }

        inline juce::var pluginsToVar (const std::vector<PluginEntry>& plugins)
        {
            juce::Array<juce::var> array;

            for (const auto& plugin : plugins)
                array.add (pluginToVar (plugin));

            return juce::var (array);
        }
    }

    /** Deterministic JSON text of `context`: arrays are sorted by their stable keys
        (tracks by index, buses by name, sends by track/bus, regions by start/label,
        markers by time/label, metrics by file, warnings deduplicated/sorted) and
        numbers are rounded. Two calls with the same data (and `generatedAt`) return
        byte-identical strings. */
    inline juce::String toJson (const Context& context, bool pretty = true)
    {
        auto tracks = context.tracks;
        std::sort (tracks.begin(), tracks.end(),
                   [] (const TrackEntry& a, const TrackEntry& b) { return a.index < b.index; });

        auto buses = context.buses;
        std::stable_sort (buses.begin(), buses.end(),
                          [] (const BusEntry& a, const BusEntry& b)
                          { return a.name.compare (b.name) < 0; });

        auto sends = context.sends;
        std::sort (sends.begin(), sends.end(),
                   [] (const SendEntry& a, const SendEntry& b)
                   {
                       if (a.trackIndex != b.trackIndex)
                           return a.trackIndex < b.trackIndex;

                       return a.bus.compare (b.bus) < 0;
                   });

        auto regions = context.regions;
        std::sort (regions.begin(), regions.end(),
                   [] (const RegionEntry& a, const RegionEntry& b)
                   {
                       if (a.startSeconds != b.startSeconds)
                           return a.startSeconds < b.startSeconds;

                       if (a.endSeconds != b.endSeconds)
                           return a.endSeconds < b.endSeconds;

                       if (a.label != b.label)
                           return a.label.compare (b.label) < 0;

                       return a.markerId < b.markerId;
                   });

        auto markers = context.markers;
        std::sort (markers.begin(), markers.end(),
                   [] (const MarkerEntry& a, const MarkerEntry& b)
                   {
                       if (a.seconds != b.seconds)
                           return a.seconds < b.seconds;

                       if (a.label != b.label)
                           return a.label.compare (b.label) < 0;

                       return a.markerId < b.markerId;
                   });

        auto metrics = context.metrics;
        std::stable_sort (metrics.begin(), metrics.end(),
                          [] (const MetricEntry& a, const MetricEntry& b)
                          { return a.file.compare (b.file) < 0; });

        auto warnings = context.warnings;
        warnings.removeEmptyStrings();
        warnings.sort (false);

        juce::StringArray uniqueWarnings;

        for (const auto& warning : warnings)
            if (uniqueWarnings.isEmpty()
                || uniqueWarnings[uniqueWarnings.size() - 1] != warning)
                uniqueWarnings.add (warning);

        warnings = uniqueWarnings;

        auto* root = new juce::DynamicObject();
        root->setProperty ("schemaVersion", context.schemaVersion);
        root->setProperty ("generatedAt", context.generatedAt);

        {
            auto* tool = new juce::DynamicObject();
            tool->setProperty ("name", context.toolName);
            tool->setProperty ("version", context.toolVersion);
            root->setProperty ("tool", juce::var (tool));
        }

        {
            auto* session = new juce::DynamicObject();
            session->setProperty ("slug", context.session.slug);
            session->setProperty ("name", context.session.name);
            session->setProperty ("root", context.session.root);
            session->setProperty ("editFile", context.session.editFile);
            session->setProperty ("studioDir", context.session.studioDir);
            session->setProperty ("sampleRate", context.session.sampleRate);
            session->setProperty ("channels", context.session.channels);
            session->setProperty ("editLengthSeconds",
                                  roundDecimal (context.session.editLengthSeconds, 6));
            session->setProperty ("source", context.session.source);
            root->setProperty ("session", juce::var (session));
        }

        {
            juce::Array<juce::var> array;

            for (const auto& track : tracks)
            {
                auto* object = new juce::DynamicObject();
                object->setProperty ("index", track.index);
                object->setProperty ("name", track.name);

                if (track.hasRole && track.role.isNotEmpty())
                    object->setProperty ("role", track.role);

                object->setProperty ("gainDb", roundDecimal (track.gainDb, 3));
                object->setProperty ("pan", roundDecimal (track.pan, 3));
                object->setProperty ("muted", track.muted);

                if (track.hasLinkedGroup && track.linkedGroup.isNotEmpty())
                    object->setProperty ("linkedGroup", track.linkedGroup);

                object->setProperty ("plugins", detail::pluginsToVar (track.plugins));
                object->setProperty ("clipsCount", track.clipsCount);
                array.add (juce::var (object));
            }

            root->setProperty ("tracks", juce::var (array));
        }

        {
            juce::Array<juce::var> array;

            for (const auto& bus : buses)
            {
                auto* object = new juce::DynamicObject();
                object->setProperty ("name", bus.name);
                object->setProperty ("returnGainDb", roundDecimal (bus.returnGainDb, 3));
                object->setProperty ("plugins", detail::pluginsToVar (bus.plugins));
                array.add (juce::var (object));
            }

            root->setProperty ("buses", juce::var (array));
        }

        {
            juce::Array<juce::var> array;

            for (const auto& send : sends)
            {
                auto* object = new juce::DynamicObject();
                object->setProperty ("trackIndex", send.trackIndex);
                object->setProperty ("bus", send.bus);
                object->setProperty ("levelDb", roundDecimal (send.levelDb, 3));
                object->setProperty ("enabled", send.enabled);
                array.add (juce::var (object));
            }

            root->setProperty ("sends", juce::var (array));
        }

        {
            auto* master = new juce::DynamicObject();
            master->setProperty ("gainDb", roundDecimal (context.masterGainDb, 3));
            master->setProperty ("plugins", detail::pluginsToVar (context.masterPlugins));

            auto* targets = new juce::DynamicObject();
            targets->setProperty ("normaliseByLUFS",
                                  context.masteringTargets.normaliseByLUFS);
            targets->setProperty ("normaliseToLevelDb",
                                  roundDecimal (context.masteringTargets.normaliseToLevelDb, 3));
            targets->setProperty ("limitTruePeak", context.masteringTargets.limitTruePeak);
            targets->setProperty ("truePeakCeilingDb",
                                  roundDecimal (context.masteringTargets.truePeakCeilingDb, 3));
            targets->setProperty ("dither", context.masteringTargets.dither);
            master->setProperty ("masteringTargets", juce::var (targets));
            root->setProperty ("master", juce::var (master));
        }

        {
            juce::Array<juce::var> array;

            for (const auto& region : regions)
            {
                auto* object = new juce::DynamicObject();
                object->setProperty ("label", region.label);
                object->setProperty ("startSeconds", roundDecimal (region.startSeconds, 6));
                object->setProperty ("endSeconds", roundDecimal (region.endSeconds, 6));
                object->setProperty ("markerId", region.markerId);
                object->setProperty ("hasScene", region.hasScene);
                array.add (juce::var (object));
            }

            root->setProperty ("regions", juce::var (array));
        }

        {
            juce::Array<juce::var> array;

            for (const auto& marker : markers)
            {
                auto* object = new juce::DynamicObject();
                object->setProperty ("label", marker.label);
                object->setProperty ("seconds", roundDecimal (marker.seconds, 6));
                object->setProperty ("markerId", marker.markerId);
                array.add (juce::var (object));
            }

            root->setProperty ("markers", juce::var (array));
        }

        {
            juce::Array<juce::var> array;

            for (const auto& metric : metrics)
            {
                auto* object = new juce::DynamicObject();
                object->setProperty ("file", metric.file);

                auto* measured = new juce::DynamicObject();
                measured->setProperty ("integratedLufs", roundDecimal (metric.integratedLufs, 3));
                measured->setProperty ("truePeakDb", roundDecimal (metric.truePeakDb, 3));
                measured->setProperty ("samplePeakDb", roundDecimal (metric.samplePeakDb, 3));

                if (metric.hasMonoSumIntegratedLufs)
                    measured->setProperty ("monoSumIntegratedLufs",
                                           roundDecimal (metric.monoSumIntegratedLufs, 3));

                if (metric.hasMonoSumTruePeakDb)
                    measured->setProperty ("monoSumTruePeakDb",
                                           roundDecimal (metric.monoSumTruePeakDb, 3));

                if (metric.hasDeltaStereoMonoLu)
                    measured->setProperty ("deltaStereoMonoLu",
                                           roundDecimal (metric.deltaStereoMonoLu, 3));

                object->setProperty ("measured", juce::var (measured));
                array.add (juce::var (object));
            }

            root->setProperty ("metrics", juce::var (array));
        }

        {
            juce::Array<juce::var> array;

            for (const auto& warning : warnings)
                array.add (warning);

            root->setProperty ("warnings", juce::var (array));
        }

        {
            auto* guide = new juce::DynamicObject();
            guide->setProperty ("path", context.guide.path);
            guide->setProperty ("sha256", context.guide.sha256);
            root->setProperty ("guide", juce::var (guide));
        }

        return juce::JSON::toString (juce::var (root), pretty);
    }
}
