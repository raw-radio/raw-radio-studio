// raw-radio-studio — routing matrix model (R4b-1).

#include "RoutingModel.h"

#include <algorithm>

namespace rrs::routing
{
    juce::String receiverToString (Receiver r)
    {
        return r == Receiver::REC ? "rec" : (r == Receiver::MON ? "mon" : "main");
    }

    juce::String tapToString (Tap t)
    {
        return t == Tap::PostTrim ? "post-trim" : (t == Tap::PreFader ? "pre-fader" : "post-fader");
    }

    Receiver receiverFromString (const juce::String& s)
    {
        if (s == "rec")  return Receiver::REC;
        if (s == "main") return Receiver::MAIN;
        return Receiver::MON;
    }

    Tap tapFromString (const juce::String& s)
    {
        if (s == "pre-fader")  return Tap::PreFader;
        if (s == "post-fader") return Tap::PostFader;
        return Tap::PostTrim;
    }

    bool RoutingModel::normaliseAndValidate (Send& s, juce::String& error)
    {
        // Normalise meaningless cells (v1 has no input FX): REC/MAIN carry no
        // level/mute; an input MON cell is post-trim, a track MON cell post-fader.
        if (s.receiver != Receiver::MON)
        {
            s.gainDb = 0.0f;
            s.mute = false;
        }
        else
        {
            s.tap = s.source.kind == SourceKind::Input ? Tap::PostTrim : Tap::PostFader;
        }

        if (s.source.index <= 0)
        {
            error = "bad-source";
            return false;
        }

        // REC: inputs only, post-trim, one source per record channel.
        if (s.receiver == Receiver::REC)
        {
            if (s.source.kind != SourceKind::Input)
            {
                error = "bad-source";
                return false;
            }

            if (s.tap != Tap::PostTrim)
            {
                error = "bad-tap";
                return false;
            }
        }

        // MON: inputs and tracks; all three taps; level on the frozen grid.
        if (s.receiver == Receiver::MON)
        {
            if (s.gainDb < minMonitorDb || s.gainDb > maxMonitorDb)
            {
                error = "bad-level";
                return false;
            }

            if (! isOnMonitorGrid (s.gainDb))
            {
                error = "bad-level";
                return false;
            }
        }

        // MAIN: tracks only, post-fader.
        if (s.receiver == Receiver::MAIN)
        {
            if (s.source.kind != SourceKind::Track)
            {
                error = "bad-source";
                return false;
            }

            if (s.tap != Tap::PostFader)
            {
                error = "bad-tap";
                return false;
            }
        }

        return true;
    }

    bool RoutingModel::addSend (const Send& send, Validation* result)
    {
        auto fail = [result] (const juce::String& error)
        {
            if (result != nullptr)
            {
                result->ok = false;
                result->error = error;
            }

            return false;
        };

        if (result != nullptr)
            *result = {};

        auto s = send;
        juce::String error;

        if (! normaliseAndValidate (s, error))
            return fail (error);

        // Duplicate (receiver, source) is forbidden. IN->TRK is a different
        // relation and is not considered here.
        if (findSend (s.receiver, s.source) != nullptr)
            return fail ("duplicate-send");

        sends.push_back (s);
        return true;
    }

    bool RoutingModel::removeSend (Receiver receiver, const Source& source)
    {
        const auto before = sends.size();
        sends.erase (std::remove_if (sends.begin(), sends.end(),
                                     [&] (const Send& s)
                                     { return s.receiver == receiver && s.source == source; }),
                     sends.end());
        return sends.size() != before;
    }

    const Send* RoutingModel::findSend (Receiver receiver, const Source& source) const
    {
        for (auto& s : sends)
            if (s.receiver == receiver && s.source == source)
                return &s;

        return nullptr;
    }

    std::vector<Send> RoutingModel::sendsFor (Receiver receiver) const
    {
        std::vector<Send> out;

        for (auto& s : sends)
            if (s.receiver == receiver)
                out.push_back (s);

        return out;
    }

    bool RoutingModel::upsertMonitorSend (const Send& send, Validation* result)
    {
        if (result != nullptr)
            *result = {};

        auto copy = send;
        copy.receiver = Receiver::MON;
        copy.tap = copy.source.kind == SourceKind::Input ? Tap::PostTrim : Tap::PostFader;

        if (copy.source.index <= 0)
        {
            if (result != nullptr)
            {
                result->ok = false;
                result->error = "bad-source";
            }
            return false;
        }

        if (copy.gainDb < minMonitorDb || copy.gainDb > maxMonitorDb)
        {
            if (result != nullptr)
            {
                result->ok = false;
                result->error = "bad-level";
            }
            return false;
        }

        copy.gainDb = snapMonitorDb (copy.gainDb);

        if (auto* existing = const_cast<Send*> (findSend (Receiver::MON, send.source)))
        {
            *existing = copy;
            return true;
        }

        return addSend (copy, result);
    }

    bool RoutingModel::setMonitorEnabled (const Source& source, bool enabled)
    {
        if (auto* s = const_cast<Send*> (findSend (Receiver::MON, source)))
        {
            s->enabled = enabled;
            return true;
        }

        return false;
    }

    bool RoutingModel::setSendEnabled (Receiver receiver, const Source& source, bool enabled)
    {
        if (auto* s = const_cast<Send*> (findSend (receiver, source)))
        {
            s->enabled = enabled;
            return true;
        }

        return false;
    }

    bool RoutingModel::setMonitorLevel (const Source& source, float gainDb)
    {
        if (auto* s = const_cast<Send*> (findSend (Receiver::MON, source)))
        {
            // The UI level is on the frozen 0.5 dB grid (FR-RTM-4/11); snapping here
            // keeps a slider/caller off-grid value out of the model.
            s->gainDb = snapMonitorDb (gainDb);
            return true;
        }

        return false;
    }

    bool RoutingModel::setMonitorMute (const Source& source, bool mute)
    {
        if (auto* s = const_cast<Send*> (findSend (Receiver::MON, source)))
        {
            s->mute = mute;
            return true;
        }

        return false;
    }

    juce::var RoutingModel::toVar() const
    {
        juce::Array<juce::var> list;

        for (auto& s : sends)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("receiver", receiverToString (s.receiver));
            o->setProperty ("kind", s.source.kind == SourceKind::Input ? "input" : "track");
            o->setProperty ("source", s.source.index);
            o->setProperty ("tap", tapToString (s.tap));
            o->setProperty ("enabled", s.enabled);
            o->setProperty ("gainDb", (double) s.gainDb);
            o->setProperty ("mute", s.mute);
            list.add (juce::var (o));
        }

        auto* root = new juce::DynamicObject();
        root->setProperty ("version", 1);
        root->setProperty ("sends", juce::var (list));
        return juce::var (root);
    }

    bool RoutingModel::fromVar (const juce::var& value, juce::String& error)
    {
        auto* root = value.getDynamicObject();

        if (root == nullptr)
        {
            error = "routing is not a JSON object";
            return false;
        }

        // A routing whose `sends` is present but is NOT a list is corrupt: the old
        // code returned "true" with an empty model and the user's whole map silently
        // vanished. An ABSENT `sends` (a legacy/partial object) still means "no
        // cells"; an array that is present but whose every entry is illegal is
        // reported too — a deliberate empty `[]` stays legal (M3).
        const auto sendsValue = root->getProperty (juce::Identifier ("sends"));
        auto* list = sendsValue.getArray();

        if (list == nullptr && ! sendsValue.isVoid())
        {
            error = "routing.sends is not a list";
            return false;
        }

        RoutingModel parsed;
        int rejected = 0;

        if (list != nullptr)
        {
            for (auto& entry : *list)
            {
                auto* o = entry.getDynamicObject();

                if (o == nullptr)
                {
                    ++rejected;
                    continue;
                }

                Send s;
                s.receiver = receiverFromString (o->getProperty ("receiver").toString());
                s.source.kind = o->getProperty ("kind").toString() == "track"
                                    ? SourceKind::Track : SourceKind::Input;
                s.source.index = (int) o->getProperty ("source");
                s.tap = tapFromString (o->getProperty ("tap").toString());

                // A cell without an explicit `enabled` is ENABLED: that matches the
                // `Send` default and `addSend`, and the old `(bool) var()` turned
                // every hand-written/legacy cell into a silently disabled one.
                s.enabled = o->hasProperty (juce::Identifier ("enabled"))
                                ? (bool) o->getProperty ("enabled") : true;
                s.gainDb = (float) (double) o->getProperty ("gainDb");
                s.mute = (bool) o->getProperty ("mute");

                // A level written by an older build (or a hand-edited file) may sit off
                // the frozen 0.5 dB grid: SNAP it instead of dropping the whole cell —
                // a session must never lose a MON send on open. `addSend` itself still
                // refuses off-grid values, so the UI/headless path cannot introduce one.
                if (s.receiver == Receiver::MON)
                    s.gainDb = snapMonitorDb (s.gainDb);

                // Re-validate so a hand-edited file cannot carry illegal cells.
                if (! parsed.addSend (s))
                    ++rejected;
            }

            if (list->size() > 0 && parsed.sends.empty())
            {
                error = "routing.sends has no valid cells";
                return false;
            }
        }

        sends = std::move (parsed.sends);
        return true;
    }

    juce::var RoutingModel::toAuditVar (const juce::String& presetName,
                                        const juce::String& changedAtIso) const
    {
        auto result = toVar();

        if (auto* root = result.getDynamicObject())
        {
            root->setProperty ("preset", presetName);
            root->setProperty ("changedAt", changedAtIso);
            // D33: the audit copy is written, never read back.
            root->setProperty ("source", "edit");
        }

        return result;
    }

    namespace
    {
        /** Input numbers are a SET in the model: a corrupt `rrsInputTrackModel`
            can carry duplicates, and feeding those to `defaults()` produced
            duplicate `(REC, IN n)` cells — a direct bypass of FR-RTM-6. */
        std::vector<int> dedupeInputNumbers (const std::vector<int>& numbers)
        {
            std::vector<int> result;
            result.reserve (numbers.size());

            for (int hw : numbers)
                if (hw > 0 && std::find (result.begin(), result.end(), hw) == result.end())
                    result.push_back (hw);

            return result;
        }
    }

    RoutingModel RoutingModel::defaults (int enabledInputs, int tracks)
    {
        std::vector<int> numbers;
        numbers.reserve ((size_t) juce::jmax (0, enabledInputs));

        for (int i = 1; i <= enabledInputs; ++i)
            numbers.push_back (i);

        return defaults (numbers, tracks);
    }

    RoutingModel RoutingModel::defaults (const std::vector<int>& inputNumbers, int tracks)
    {
        RoutingModel m;

        for (int hw : dedupeInputNumbers (inputNumbers))
        {
            Send rec;
            rec.receiver = Receiver::REC;
            rec.source = { SourceKind::Input, hw };
            rec.tap = Tap::PostTrim;
            m.sends.push_back (rec);
        }

        for (int i = 1; i <= tracks; ++i)
        {
            Send main;
            main.receiver = Receiver::MAIN;
            main.source = { SourceKind::Track, i };
            main.tap = Tap::PostFader;
            m.sends.push_back (main);
        }

        return m;
    }

    void RoutingModel::prune (const std::vector<int>& inputNumbers, int trackCount)
    {
        pruneInputs (inputNumbers);

        sends.erase (std::remove_if (sends.begin(), sends.end(),
                                     [trackCount] (const Send& s)
                                     {
                                         return s.source.kind == SourceKind::Track
                                             && (s.source.index <= 0 || s.source.index > trackCount);
                                     }),
                     sends.end());
    }

    void RoutingModel::pruneInputs (const std::vector<int>& allInputNumbers)
    {
        // Deduplicated first: the allowed list is a SET (a corrupt model may carry
        // the same input twice and prune must stay deterministic).
        const auto allowedNumbers = dedupeInputNumbers (allInputNumbers);

        auto allowed = [&] (int hw)
        {
            return std::find (allowedNumbers.begin(), allowedNumbers.end(), hw)
                != allowedNumbers.end();
        };

        sends.erase (std::remove_if (sends.begin(), sends.end(),
                                     [&] (const Send& s)
                                     { return s.source.kind == SourceKind::Input
                                           && ! allowed (s.source.index); }),
                     sends.end());
    }

    void RoutingModel::shiftAfterTrackRemoval (int removedTrackModelIndex)
    {
        sends.erase (std::remove_if (sends.begin(), sends.end(),
                                     [&] (const Send& s)
                                     {
                                         return s.source.kind == SourceKind::Track
                                             && s.source.index == removedTrackModelIndex;
                                     }),
                     sends.end());

        for (auto& s : sends)
            if (s.source.kind == SourceKind::Track
                && s.source.index > removedTrackModelIndex)
                --s.source.index;
    }

    void RoutingModel::shiftAfterTrackInsertion (int insertedTrackModelIndex)
    {
        if (insertedTrackModelIndex <= 0)
            return;

        // The model renumbers its tracks on insert, so every send at or after the
        // insertion point must move UP by one to keep pointing at the same track.
        // The freed index belongs to the new track (which gets its own default
        // `MAIN` cell via `ensureDefaultMainSend`), so no duplicate can appear.
        for (auto& s : sends)
            if (s.source.kind == SourceKind::Track
                && s.source.index >= insertedTrackModelIndex)
                ++s.source.index;
    }

    void RoutingModel::remapTrackSources (const std::vector<int>& oldToNewModelIndex)
    {
        auto lookup = [&oldToNewModelIndex] (int oldIndex) -> int
        {
            if (oldIndex <= 0 || (size_t) oldIndex >= oldToNewModelIndex.size())
                return 0;

            return oldToNewModelIndex[(size_t) oldIndex];
        };

        // Drop the cells of tracks that no longer exist ...
        sends.erase (std::remove_if (sends.begin(), sends.end(),
                                     [&] (const Send& s)
                                     {
                                         return s.source.kind == SourceKind::Track
                                             && lookup (s.source.index) <= 0;
                                     }),
                     sends.end());

        // ... and re-point the rest at the same track in the new numbering.
        for (auto& s : sends)
            if (s.source.kind == SourceKind::Track)
                s.source.index = lookup (s.source.index);
    }

    bool RoutingModel::ensureDefaultRecSend (int hardwareInput)
    {
        if (hardwareInput <= 0 || findSend (Receiver::REC, { SourceKind::Input, hardwareInput }) != nullptr)
            return false;

        Send rec;
        rec.receiver = Receiver::REC;
        rec.source = { SourceKind::Input, hardwareInput };
        rec.tap = Tap::PostTrim;

        Validation validation;

        if (! addSend (rec, &validation))
            return false;

        return true;
    }

    bool RoutingModel::ensureDefaultMainSend (int trackModelIndex)
    {
        if (trackModelIndex <= 0 || findSend (Receiver::MAIN, { SourceKind::Track, trackModelIndex }) != nullptr)
            return false;

        Send main;
        main.receiver = Receiver::MAIN;
        main.source = { SourceKind::Track, trackModelIndex };
        main.tap = Tap::PostFader;

        Validation validation;

        if (! addSend (main, &validation))
            return false;

        return true;
    }

    RoutingModel RoutingModel::concert18ch (int inputs, int tracks)
    {
        return defaults (inputs, tracks);
    }

    RoutingModel RoutingModel::concert18ch (const std::vector<int>& inputNumbers, int tracks)
    {
        return defaults (inputNumbers, tracks);
    }

    RoutingModel RoutingModel::overdub1Mic (int firstInput, int minusTrack)
    {
        RoutingModel m;

        Send rec;
        rec.receiver = Receiver::REC;
        rec.source = { SourceKind::Input, firstInput };
        rec.tap = Tap::PostTrim;
        m.sends.push_back (rec);

        Send monIn;
        monIn.receiver = Receiver::MON;
        monIn.source = { SourceKind::Input, firstInput };
        monIn.tap = Tap::PostTrim;
        monIn.gainDb = 0.0f;
        m.sends.push_back (monIn);

        // NOTE: the "minus" track -> MON cell is NOT included: track sources are
        // accepted by the model but not wired to the audio monitor yet (the engine
        // writes its output after our callback; needs a per-track send ring).

        Send main;
        main.receiver = Receiver::MAIN;
        main.source = { SourceKind::Track, minusTrack };
        main.tap = Tap::PostFader;
        m.sends.push_back (main);

        return m;
    }

    RoutingModel RoutingModel::boardLR (int trackL, int trackR)
    {
        RoutingModel m;

        for (int i = 0; i < 2; ++i)
        {
            Send rec;
            rec.receiver = Receiver::REC;
            rec.source = { SourceKind::Input, i + 1 };
            rec.tap = Tap::PostTrim;
            m.sends.push_back (rec);
        }

        for (int t : { trackL, trackR })
        {
            if (t <= 0)
                continue;

            Send main;
            main.receiver = Receiver::MAIN;
            main.source = { SourceKind::Track, t };
            main.tap = Tap::PostFader;
            m.sends.push_back (main);
        }

        return m;
    }
}
