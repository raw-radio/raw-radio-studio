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

        // Normalise meaningless cells (v1 has no input FX): REC/MAIN carry no
        // level/mute; an input MON cell is post-trim, a track MON cell post-fader.
        auto s = send;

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
            return fail ("bad-source");

        // REC: inputs only, post-trim, one source per record channel.
        if (s.receiver == Receiver::REC)
        {
            if (s.source.kind != SourceKind::Input)
                return fail ("bad-source");

            if (s.tap != Tap::PostTrim)
                return fail ("bad-tap");
        }

        // MON: inputs and tracks; all three taps; level range.
        if (s.receiver == Receiver::MON)
        {
            if (s.gainDb < minMonitorDb || s.gainDb > maxMonitorDb)
                return fail ("bad-level");
        }

        // MAIN: tracks only, post-fader.
        if (s.receiver == Receiver::MAIN)
        {
            if (s.source.kind != SourceKind::Track)
                return fail ("bad-source");

            if (s.tap != Tap::PostFader)
                return fail ("bad-tap");
        }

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

    bool RoutingModel::setMonitorLevel (const Source& source, float gainDb)
    {
        if (auto* s = const_cast<Send*> (findSend (Receiver::MON, source)))
        {
            s->gainDb = juce::jlimit (minMonitorDb, maxMonitorDb, gainDb);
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

        sends.clear();

        if (auto* list = root->getProperty (juce::Identifier ("sends")).getArray())
        {
            for (auto& entry : *list)
            {
                auto* o = entry.getDynamicObject();

                if (o == nullptr)
                    continue;

                Send s;
                s.receiver = receiverFromString (o->getProperty ("receiver").toString());
                s.source.kind = o->getProperty ("kind").toString() == "track"
                                    ? SourceKind::Track : SourceKind::Input;
                s.source.index = (int) o->getProperty ("source");
                s.tap = tapFromString (o->getProperty ("tap").toString());
                s.enabled = (bool) o->getProperty ("enabled");
                s.gainDb = (float) (double) o->getProperty ("gainDb");
                s.mute = (bool) o->getProperty ("mute");

                // Re-validate so a hand-edited file cannot carry illegal cells.
                if (! addSend (s))
                    continue;
            }
        }

        return true;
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

        for (int hw : inputNumbers)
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
        auto allowed = [&] (int hw)
        {
            return std::find (allInputNumbers.begin(), allInputNumbers.end(), hw)
                != allInputNumbers.end();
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
