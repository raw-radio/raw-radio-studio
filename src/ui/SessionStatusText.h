// raw-radio-studio — localised status text for Session errors.
//
// `Session` is UI-free and carries canonical English messages (e.g. the
// FR-CAP-31 concert channel-lock refusal). P0.5b generalised the old
// channel-lock-only mapping into `EngineStatusText.h`: `sessionStatusText()`
// localises any known engine message for the current UI language and returns
// unknown errors verbatim. `sessionRefusalText()` stays as the back-compat
// alias used by the panels (Inputs/Tracks, Mixer, Main).
//
// `Session.h` is included here (not in EngineStatusText.h) so the engine-free
// unit binary can link EngineStatusText.cpp without Tracktion.

#pragma once

#include "studio/ConcertGuards.h"
#include "studio/Session.h"
#include "ui/EngineStatusText.h"
#include "ui/UiText.h"

namespace rrs
{
    inline bool isConcertChannelLockRefusal (const Session& session)
    {
        return session.getLastError() == juce::String (concertguard::channelLockedMessage);
    }

    /** Generalised Session status text: any known engine message is localised
        through the `Engine_*` catalogue, anything else is shown verbatim. */
    inline juce::String sessionStatusText (const Session& session)
    {
        return sessionStatusText (session.getLastError());
    }

    /** Back-compat alias (used by MainComponent, InputsTracksPanel, MixerPanel). */
    inline juce::String sessionRefusalText (const Session& session)
    {
        return sessionStatusText (session);
    }
}
