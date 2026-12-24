// raw-radio-studio — mentor context export (see MentorContextExport.h).

#include "MentorContextExport.h"

#include <algorithm>
#include <map>
#include <set>

#include "studio/BuiltinEffects.h"
#include "studio/MasteringTargets.h"
#include "studio/RenderReport.h"
#include "studio/Session.h"
#include "studio/StudioProject.h"

#ifndef RAW_RADIO_STUDIO_VERSION
 #define RAW_RADIO_STUDIO_VERSION "0.1.3-dev"
#endif

#ifndef RAW_RADIO_STUDIO_DOCS_DIR
 #define RAW_RADIO_STUDIO_DOCS_DIR ""
#endif

namespace rrs::mentor
{
    namespace
    {
        juce::String builtinDisplayName (const juce::String& typeId,
                                         const juce::String& xmlTypeName)
        {
            const auto key = xmlTypeName.isNotEmpty() ? xmlTypeName : typeId;

            if (const auto* effect = builtin::findByXmlTypeName (key))
                return effect->displayName;

            if (const auto* effect = builtin::find (typeId))
                return effect->displayName;

            return key;
        }

        PluginEntry builtinEntry (const Session::BuiltinPluginInfo& info,
                                  const std::vector<Session::BuiltinParameterInfo>& parameters)
        {
            PluginEntry entry;
            entry.builtin = true;
            entry.builtinId = info.typeId;
            entry.name = builtinDisplayName (info.typeId, info.xmlTypeName);
            entry.enabled = info.enabled;

            for (const auto& parameter : parameters)
            {
                const auto key = parameter.paramID.isNotEmpty() ? parameter.paramID
                                                                : parameter.name;

                if (key.isEmpty())
                    continue;

                entry.params.push_back ({ key, (double) parameter.currentValue });
            }

            return entry;
        }

        PluginEntry externalEntry (const Session::PluginIdentity& identity)
        {
            PluginEntry entry;
            entry.builtin = false;
            entry.format = identity.format;
            entry.vendor = identity.vendor;
            entry.name = identity.name;
            entry.enabled = identity.enabled;
            entry.missing = identity.missing;
            return entry;
        }

        std::vector<PluginEntry> collectTrackPlugins (const Session& session, int trackIndex)
        {
            std::vector<PluginEntry> plugins;

            if (trackIndex < 0 || trackIndex >= session.getNumAudioTracks())
                return plugins;

            for (const auto& info : session.getTrackBuiltinPlugins (trackIndex))
                plugins.push_back (builtinEntry (
                    info, session.getBuiltinPluginParameters (trackIndex, info.pluginIndex)));

            for (const auto& identity : session.getTrackPlugins (trackIndex))
                plugins.push_back (externalEntry (identity));

            return plugins;
        }

        std::vector<PluginEntry> collectMasterPlugins (const Session& session)
        {
            std::vector<PluginEntry> plugins;

            for (const auto& info : session.getMasterBuiltinPlugins())
                plugins.push_back (builtinEntry (
                    info, session.getMasterBuiltinPluginParameters (info.pluginIndex)));

            for (const auto& identity : session.getMasterPlugins())
                plugins.push_back (externalEntry (identity));

            return plugins;
        }

        juce::String scrubRoot (juce::String text, const juce::File& root)
        {
            const auto absolute = root.getFullPathName();

            if (absolute.isNotEmpty())
                text = text.replace (absolute, ".");

            return text;
        }

        void collectWarnings (const Session& session, const StudioProject& project,
                              const juce::File& root, juce::StringArray& warnings)
        {
            for (const auto& warning : project.getWarnings())
                warnings.add (scrubRoot (warning, root));

            for (const auto& warning : session.getStudioWarnings())
                warnings.add (scrubRoot (warning, root));
        }

        void collectMetrics (const juce::File& studioDir, std::vector<MetricEntry>& metrics)
        {
            if (studioDir == juce::File() || ! studioDir.isDirectory())
                return;

            const auto renders = studioDir.getChildFile ("Renders");

            if (! renders.isDirectory())
                return;

            juce::Array<juce::File> found;
            renders.findChildFiles (found, juce::File::findFiles, true, "*.report.json");

            std::vector<juce::File> reports (found.begin(), found.end());
            std::sort (reports.begin(), reports.end(),
                       [&renders] (const juce::File& a, const juce::File& b)
                       { return a.getRelativePathFrom (renders) < b.getRelativePathFrom (renders); });

            for (const auto& reportFile : reports)
            {
                const auto parsed = juce::JSON::parse (reportFile);
                auto* report = parsed.getDynamicObject();

                if (report == nullptr)
                    continue;

                auto* measured = report->getProperty ("measured").getDynamicObject();

                if (measured == nullptr)
                    continue; // `ok:false` / `measured:null`: no numbers to report

                MetricEntry metric;
                metric.file = fileNameOf (report->getProperty ("file").toString());

                if (metric.file.isEmpty())
                {
                    auto fallback = reportFile.getFileName();

                    if (fallback.endsWith (".report.json"))
                        fallback = fallback.dropLastCharacters (12);

                    metric.file = fallback;
                }

                metric.integratedLufs = (double) measured->getProperty ("integratedLufs");
                metric.truePeakDb = (double) measured->getProperty ("truePeakDb");
                metric.samplePeakDb = (double) measured->getProperty ("samplePeakDb");

                if (measured->hasProperty ("monoSumIntegratedLufs"))
                {
                    metric.hasMonoSumIntegratedLufs = true;
                    metric.monoSumIntegratedLufs =
                        (double) measured->getProperty ("monoSumIntegratedLufs");
                }

                if (measured->hasProperty ("monoSumTruePeakDb"))
                {
                    metric.hasMonoSumTruePeakDb = true;
                    metric.monoSumTruePeakDb = (double) measured->getProperty ("monoSumTruePeakDb");
                }

                if (measured->hasProperty ("deltaStereoMonoLu"))
                {
                    metric.hasDeltaStereoMonoLu = true;
                    metric.deltaStereoMonoLu = (double) measured->getProperty ("deltaStereoMonoLu");
                }

                metrics.push_back (std::move (metric));
            }
        }

        juce::File findGuideFile()
        {
            juce::StringArray candidates;
            const juce::String compiledDocsDir (RAW_RADIO_STUDIO_DOCS_DIR);

            if (compiledDocsDir.isNotEmpty())
                candidates.add (juce::File (compiledDocsDir)
                                    .getChildFile ("MIXING_GUIDE.md")
                                    .getFullPathName());

            candidates.add (juce::File::getCurrentWorkingDirectory()
                                .getChildFile ("docs")
                                .getChildFile ("MIXING_GUIDE.md")
                                .getFullPathName());

            auto dir = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                           .getParentDirectory();

            for (int depth = 0; depth < 10 && dir != juce::File(); ++depth)
            {
                candidates.add (dir.getChildFile ("docs")
                                    .getChildFile ("MIXING_GUIDE.md")
                                    .getFullPathName());

                const auto parent = dir.getParentDirectory();

                if (parent == dir)
                    break;

                dir = parent;
            }

            candidates.removeDuplicates (false);

            for (const auto& candidate : candidates)
            {
                const juce::File file (candidate);

                if (file.existsAsFile())
                    return file;
            }

            return {};
        }
    }

    juce::File defaultContextFile (const StudioProject& project)
    {
        return project.getStudioDirectory()
                      .getChildFile ("mentor")
                      .getChildFile ("context.json");
    }

    bool buildContext (const Session& session, const StudioProject& project, Context& out)
    {
        out = Context{};
        out.schemaVersion = schemaVersion;
        out.generatedAt = render_report::currentUtcDate();
        out.toolName = toolNameDefault;
        out.toolVersion = juce::String (RAW_RADIO_STUDIO_VERSION);

        const auto& root = project.getRoot();

        out.session.slug = project.getSlug();
        out.session.name = project.getConcert().isNotEmpty() ? project.getConcert()
                                                               : project.getSlug();
        out.session.root = ".";
        out.session.editFile = relativeInsideRoot (root, session.getEditFile());
        out.session.studioDir = relativeInsideRoot (root, project.getStudioDirectory());
        out.session.sampleRate = project.getSampleRate();
        out.session.channels = (int) project.getChannels().size();
        out.session.editLengthSeconds = session.getEdit() != nullptr
                                            ? session.getEdit()->getLength().inSeconds()
                                            : 0.0;
        out.session.source = project.isRecordingSession() ? "recording-root"
                                                          : "concert-project";

        collectWarnings (session, project, root, out.warnings);

        // Link-group membership by engine track index.
        std::map<int, juce::String> groupOfTrack;

        for (const auto& group : session.getLinkGroups())
        {
            if (group.id.isEmpty())
                continue;

            for (int trackIndex : group.trackIndices)
                groupOfTrack[trackIndex] = group.id;
        }

        const auto& channels = project.getChannels();

        for (int i = 0; i < session.getNumAudioTracks(); ++i)
        {
            if (session.isCueReturnTrack (i))
                continue; // represented under buses[]

            TrackEntry track;
            track.index = i + 1;
            track.name = session.getTrackName (i);
            track.gainDb = (double) session.getTrackGainDb (i);
            track.pan = (double) session.getTrackPan (i);
            track.muted = session.isTrackMuted (i);

            if (i >= 0 && (size_t) i < channels.size() && channels[(size_t) i].role.isNotEmpty())
            {
                track.role = channels[(size_t) i].role;
                track.hasRole = true;
            }

            if (const auto found = groupOfTrack.find (i); found != groupOfTrack.end())
            {
                track.linkedGroup = found->second;
                track.hasLinkedGroup = true;
            }

            track.plugins = collectTrackPlugins (session, i);
            track.clipsCount = (int) session.getClips (i).size();
            out.tracks.push_back (std::move (track));
        }

        const int numCues = session.getNumCueMixes();

        for (int cue = 0; cue < numCues; ++cue)
        {
            const auto info = session.getCueMix (cue);
            BusEntry bus;
            bus.name = info.name;

            if (info.returnTrackIndex >= 0)
            {
                bus.returnGainDb = (double) session.getTrackGainDb (info.returnTrackIndex);
                bus.plugins = collectTrackPlugins (session, info.returnTrackIndex);
            }

            out.buses.push_back (std::move (bus));

            for (int i = 0; i < session.getNumAudioTracks(); ++i)
            {
                if (session.isCueReturnTrack (i))
                    continue;

                const bool enabled = session.isCueSendEnabled (i, cue);
                const double levelDb = (double) session.getCueSendLevelDb (i, cue);

                if (! enabled && levelDb <= -99.9)
                    continue; // unset send — same rule as the recipe capture

                out.sends.push_back ({ i + 1, info.name, levelDb, enabled });
            }
        }

        out.masterGainDb = (double) session.getMasterGainDb();
        out.masterPlugins = collectMasterPlugins (session);

        const auto mastering = session.getMasteringSettings();
        out.masteringTargets.normaliseByLUFS = mastering.normaliseByLUFS;
        out.masteringTargets.normaliseToLevelDb = (double) mastering.normaliseToLevelDb;
        out.masteringTargets.limitTruePeak = mastering.limitTruePeak;
        out.masteringTargets.truePeakCeilingDb = (double) mastering.truePeakCeilingDb;
        out.masteringTargets.dither = mastering.dither;

        std::map<int, bool> sceneByMarker;

        for (const auto& scene : session.getMixScenes())
            sceneByMarker[scene.markerId] = scene.hasScene;

        for (const auto& marker : session.getMarkers())
        {
            if (marker.isRegion)
            {
                RegionEntry region;
                region.label = marker.name;
                region.startSeconds = marker.startSeconds;
                region.endSeconds = marker.endSeconds;
                region.markerId = marker.markerId;
                region.hasScene = sceneByMarker[marker.markerId];
                out.regions.push_back (std::move (region));
            }
            else
            {
                out.markers.push_back ({ marker.name, marker.startSeconds, marker.markerId });
            }
        }

        collectMetrics (project.getStudioDirectory(), out.metrics);

        out.guide.path = guideRelativePath;
        const auto guideFile = findGuideFile();
        out.guide.sha256 = guideFile != juce::File() ? sha256Hex (guideFile) : juce::String();

        if (out.guide.sha256.isEmpty())
            out.warnings.add ("The mixing guide (" + juce::String (guideRelativePath)
                              + ") was not found next to the build; guide.sha256 is empty.");

        return true;
    }

    bool writeContextFile (const juce::File& destination, const Context& context,
                           juce::String& error)
    {
        if (destination == juce::File())
        {
            error = "No mentor context destination given.";
            return false;
        }

        const auto text = toJson (context, /*pretty*/ true) + "\n";
        return render_report::writeTextAtomically (destination, text, error);
    }

    bool exportContext (const Session& session, const StudioProject& project,
                        const juce::File& destination, juce::String& error)
    {
        Context context;

        if (! buildContext (session, project, context))
        {
            error = "Could not build the mentor context.";
            return false;
        }

        const auto target = destination != juce::File() ? destination
                                                        : defaultContextFile (project);
        return writeContextFile (target, context, error);
    }
}
