// raw-radio-studio — concert recording setup model (Epic 9, R2-A3).

#include "ConcertRecordSetup.h"

namespace rrs
{
    juce::StringArray ConcertRecordSetup::presetIds()
    {
        return ConcertSessionPlan::presetIds();
    }

    juce::StringArray ConcertRecordSetup::presetRoles (const juce::String& presetId)
    {
        return ConcertSessionPlan::presetRoles (presetId);
    }

    juce::StringArray ConcertRecordSetup::defaultRolesForChannelCount (int channels)
    {
        const auto count = juce::jlimit (1, 32, channels);

        for (auto& presetId : ConcertSessionPlan::presetIds())
        {
            const auto preset = ConcertSessionPlan::presetRoles (presetId);

            if (preset.size() == count)
                return preset;
        }

        juce::StringArray generic;

        for (int i = 1; i <= count; ++i)
            generic.add (ConcertSessionPlan::defaultRole (i));

        return generic;
    }

    void ConcertRecordSetup::applyPreset (const juce::String& id)
    {
        presetId = id;

        if (id == "custom")
            return;

        const auto preset = ConcertSessionPlan::presetRoles (id);

        if (! preset.isEmpty())
            roles = preset;
    }

    ConcertRecordSetup::Parsed ConcertRecordSetup::parseRoles() const
    {
        Parsed parsed;

        if (roles.isEmpty())
        {
            parsed.error = "A concert session needs at least one channel role.";
            return parsed;
        }

        if (roles.size() > 32)
        {
            parsed.error = "A concert session supports at most 32 channels.";
            return parsed;
        }

        juce::StringArray seen;

        for (int i = 0; i < roles.size(); ++i)
        {
            const auto raw = roles[i].trim();
            const auto role = ConcertSessionPlan::sanitizeRole (raw);

            if (raw.isEmpty())
                parsed.warnings.add ("Channel " + juce::String (i + 1)
                                     + " has no role; using \"" + role + "\".");
            else if (role != raw)
                parsed.warnings.add ("Channel " + juce::String (i + 1) + " role \"" + raw
                                     + "\" will be saved as \"" + role + "\".");

            if (seen.contains (role, true))
            {
                parsed.error = "Duplicate channel role \"" + role
                             + "\" (file names must be unique).";
                return parsed;
            }

            seen.add (role);

            ConcertChannel channel;
            channel.index = i + 1;
            channel.role = role;
            channel.name = role;
            channel.hardwareInput = i + 1;
            parsed.channels.push_back (channel);
        }

        return parsed;
    }

    ConcertRecordSetup::Preview ConcertRecordSetup::preview() const
    {
        Preview result;
        const auto parsed = parseRoles();

        result.error = parsed.error;
        result.warnings = parsed.warnings;

        for (auto& channel : parsed.channels)
        {
            result.normalisedRoles.add (channel.role);
            result.fileNames.add (ConcertSessionPlan::fileNameForChannel (channel.index, channel.role));
        }

        return result;
    }

    ConcertRecordSetup::SpaceInfo ConcertRecordSetup::space (juce::int64 freeBytes) const
    {
        SpaceInfo info;
        info.freeBytes = freeBytes;

        const auto channels = juce::jlimit (0, 32, roles.size());
        const auto seconds = durationMinutes > 0.0 ? durationMinutes * 60.0
                                                   : ConcertSessionPlan::defaultReservationSeconds;

        ConcertSessionPlan::checkFreeSpaceFor (channels, seconds, freeBytes,
                                               info.message, info.neededBytes, info.reserveBytes);
        info.fits = info.message.isEmpty();
        return info;
    }

    ConcertSessionRequest ConcertRecordSetup::makeRequest (const juce::File& parentDirectory,
                                                           bool synchronousHashes) const
    {
        ConcertSessionRequest request;
        request.parentDirectory = parentDirectory;
        request.concert = concert;
        request.slug = slug;
        request.presetId = presetId;
        request.roles = roles;
        request.synchronousHashes = synchronousHashes;
        request.durationLimitSeconds = durationMinutes > 0.0 ? durationMinutes * 60.0 : 0.0;
        return request;
    }

    juce::String ConcertRecordSetup::formatRemaining (double limitMinutes, double elapsedSeconds)
    {
        if (limitMinutes <= 0.0)
            return {};

        const auto remaining = juce::jmax (0.0, limitMinutes * 60.0 - juce::jmax (0.0, elapsedSeconds));
        const auto totalSeconds = (int) std::floor (remaining + 0.5);
        const auto minutes = totalSeconds / 60;
        const auto seconds = totalSeconds % 60;

        return juce::String (minutes).paddedLeft ('0', 2) + ":" + juce::String (seconds).paddedLeft ('0', 2);
    }
}
