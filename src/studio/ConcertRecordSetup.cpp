// raw-radio-studio — concert recording setup model (Epic 9, R2-A3).

#include "ConcertRecordSetup.h"

#include <algorithm>

namespace rrs
{
    namespace
    {
        bool isPairRolePair (const juce::String& left, const juce::String& right)
        {
            // Adjacent `*_l` / `*_r` roles (room_l/room_r, board_l/board_r, oh_l/oh_r…).
            if (! left.endsWith ("_l") || ! right.endsWith ("_r"))
                return false;

            return left.dropLastCharacters (2) == right.dropLastCharacters (2);
        }
    }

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

    void ConcertRecordSetup::configureForDevice (int inputs)
    {
        const auto count = juce::jlimit (1, 32, inputs);
        const auto presetRolesForCount = defaultRolesForChannelCount (count);

        rows.clear();
        rows.reserve ((size_t) count);

        for (int i = 0; i < count; ++i)
        {
            ChannelRow row;
            row.hardwareInput = i + 1;
            row.enabled = true;
            row.role = i < presetRolesForCount.size() ? presetRolesForCount[i]
                                                      : ConcertSessionPlan::defaultRole (i + 1);
            rows.push_back (row);
        }

        prunePairs();
    }

    void ConcertRecordSetup::applyPreset (const juce::String& id)
    {
        presetId = id;

        if (id == "custom")
            return;

        const auto preset = ConcertSessionPlan::presetRoles (id);

        if (preset.isEmpty())
            return;

        // A preset describes its OWN channel list; when the device has at least
        // that many inputs it selects exactly those and names them, keeping the
        // identity input map (the cm presets are 1..N).
        if ((int) rows.size() < preset.size())
            configureForDevice ((int) preset.size());

        for (size_t i = 0; i < rows.size(); ++i)
        {
            const auto inPreset = (int) i < preset.size();
            rows[i].enabled = inPreset;
            rows[i].role = inPreset ? preset[(int) i] : juce::String();
            rows[i].paired = false;
        }

        // Auto-pair adjacent `*_l`/`*_r` neighbours (room_l/room_r, board_l/board_r…).
        for (size_t i = 0; i + 1 < rows.size(); ++i)
            if (rows[i].enabled && rows[i + 1].enabled
                && isPairRolePair (ConcertSessionPlan::sanitizeRole (rows[i].role),
                                   ConcertSessionPlan::sanitizeRole (rows[i + 1].role)))
                rows[i].paired = true;
    }

    void ConcertRecordSetup::selectAll (bool shouldSelect)
    {
        for (auto& row : rows)
        {
            row.enabled = shouldSelect;

            if (! shouldSelect)
                row.paired = false;
        }
    }

    void ConcertRecordSetup::invertSelection()
    {
        for (auto& row : rows)
            row.enabled = ! row.enabled;

        prunePairs();
    }

    bool ConcertRecordSetup::setPaired (int rowIndex, bool shouldPair)
    {
        if (rowIndex < 0 || rowIndex + 1 >= (int) rows.size())
            return false;

        if (shouldPair && (! rows[(size_t) rowIndex].enabled || ! rows[(size_t) rowIndex + 1].enabled))
            return false;

        // A row belongs to at most one pair: clear the neighbours' flags.
        if (rowIndex > 0)
            rows[(size_t) rowIndex - 1].paired = false;

        if (rowIndex + 2 < (int) rows.size())
            rows[(size_t) rowIndex + 2].paired = false;

        rows[(size_t) rowIndex].paired = shouldPair;
        return true;
    }

    bool ConcertRecordSetup::isPaired (int rowIndex) const
    {
        return rowIndex >= 0 && rowIndex + 1 < (int) rows.size()
            && rows[(size_t) rowIndex].paired
            && rows[(size_t) rowIndex].enabled
            && rows[(size_t) rowIndex + 1].enabled;
    }

    void ConcertRecordSetup::prunePairs()
    {
        for (size_t i = 0; i < rows.size(); ++i)
            if (rows[i].paired && ! isPaired ((int) i))
                rows[i].paired = false;
    }

    int ConcertRecordSetup::getSelectedCount() const
    {
        return (int) std::count_if (rows.begin(), rows.end(),
                                    [] (const ChannelRow& r) { return r.enabled; });
    }

    std::vector<const ConcertRecordSetup::ChannelRow*> ConcertRecordSetup::selectedRows() const
    {
        std::vector<const ChannelRow*> selected;

        for (auto& row : rows)
            if (row.enabled)
                selected.push_back (&row);

        return selected;
    }

    ConcertRecordSetup::Parsed ConcertRecordSetup::parseRoles() const
    {
        Parsed parsed;

        const auto selected = selectedRows();

        if (selected.empty())
        {
            parsed.error = "Select at least one input to record.";
            parsed.duplicateRows.assign (rows.size(), false);
            return parsed;
        }

        if ((int) selected.size() > 32)
        {
            parsed.error = "A concert session supports at most 32 channels.";
            parsed.duplicateRows.assign (rows.size(), false);
            return parsed;
        }

        parsed.duplicateRows.assign (rows.size(), false);

        juce::StringArray seen;

        for (size_t i = 0; i < selected.size(); ++i)
        {
            const auto* row = selected[i];
            const auto raw = row->role.trim();
            const auto role = ConcertSessionPlan::sanitizeRole (raw);
            const auto rowIndex = (int) (row - rows.data());

            if (role == "unknown" || role.isEmpty())
            {
                if (parsed.error.isEmpty())
                {
                    parsed.error = "Input " + juce::String (row->hardwareInput)
                                 + " has no usable role name.";
                    parsed.errorRow = rowIndex;
                }

                parsed.duplicateRows[(size_t) rowIndex] = true;
                continue;
            }

            if (raw.isNotEmpty() && role != raw)
                parsed.warnings.add ("Input " + juce::String (row->hardwareInput) + " role \""
                                     + raw + "\" will be saved as \"" + role + "\".");

            if (seen.contains (role, true))
            {
                if (parsed.error.isEmpty())
                {
                    parsed.error = "Duplicate channel role \"" + role
                                 + "\" (file names must be unique).";
                    parsed.errorRow = rowIndex;
                }

                parsed.duplicateRows[(size_t) rowIndex] = true;
                continue;
            }

            seen.add (role);

            ConcertChannel channel;
            channel.index = (int) i + 1;    // session channel = selection order
            channel.role = role;
            channel.name = role;
            channel.hardwareInput = row->hardwareInput;
            parsed.channels.push_back (channel);
        }

        return parsed;
    }

    ConcertRecordSetup::Preview ConcertRecordSetup::preview() const
    {
        Preview result;
        const auto parsed = parseRoles();

        result.error = parsed.error;
        result.errorRow = parsed.errorRow;
        result.warnings = parsed.warnings;
        result.duplicateRows = parsed.duplicateRows;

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

        const auto channels = juce::jlimit (0, 32, getSelectedCount());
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
        request.synchronousHashes = synchronousHashes;
        request.durationLimitSeconds = durationMinutes > 0.0 ? durationMinutes * 60.0 : 0.0;

        for (auto* row : selectedRows())
        {
            request.roles.add (row->role);
            request.names.add (row->role);
            request.inputs.push_back (row->hardwareInput);
        }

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

    juce::var ConcertRecordSetup::toVar() const
    {
        auto* root = new juce::DynamicObject();
        root->setProperty ("concert", concert);
        root->setProperty ("slug", slug);
        root->setProperty ("durationMinutes", durationMinutes);
        root->setProperty ("presetId", presetId);

        juce::Array<juce::var> jsonRows;

        for (auto& row : rows)
        {
            auto* entry = new juce::DynamicObject();
            entry->setProperty ("input", row.hardwareInput);
            entry->setProperty ("enabled", row.enabled);
            entry->setProperty ("role", row.role);
            entry->setProperty ("paired", row.paired);
            jsonRows.add (juce::var (entry));
        }

        root->setProperty ("rows", juce::var (jsonRows));
        return juce::var (root);
    }

    bool ConcertRecordSetup::fromVar (const juce::var& value, ConcertRecordSetup& setup,
                                      juce::String& error)
    {
        auto* root = value.getDynamicObject();

        if (root == nullptr)
        {
            error = "not an object";
            return false;
        }

        setup.concert = root->getProperty ("concert").toString();
        setup.slug = root->getProperty ("slug").toString();
        setup.durationMinutes = juce::jmax (0.0, (double) root->getProperty ("durationMinutes"));
        setup.presetId = root->getProperty ("presetId").toString();
        setup.rows.clear();

        if (auto* jsonRows = root->getProperty ("rows").getArray())
        {
            for (auto& entry : *jsonRows)
            {
                ChannelRow row;
                row.hardwareInput = (int) entry.getProperty (juce::Identifier ("input"), juce::var (0));
                row.enabled = (bool) entry.getProperty (juce::Identifier ("enabled"), juce::var (false));
                row.role = entry.getProperty (juce::Identifier ("role"), juce::var()).toString();
                row.paired = (bool) entry.getProperty (juce::Identifier ("paired"), juce::var (false));

                if (row.hardwareInput >= 1 && row.hardwareInput <= 32)
                    setup.rows.push_back (row);
            }
        }

        std::sort (setup.rows.begin(), setup.rows.end(),
                   [] (const ChannelRow& a, const ChannelRow& b)
                   { return a.hardwareInput < b.hardwareInput; });

        setup.prunePairs();
        return true;
    }
}
