// raw-radio-studio — localised refusal text for Session errors.
//
// `Session` is UI-free and carries canonical English messages (e.g. the
// FR-CAP-31 concert channel-lock refusal). The UI maps that canonical value to
// its localised key; any other error is shown verbatim.

#pragma once

#include "studio/Session.h"
#include "ui/UiText.h"

namespace rrs
{
    inline bool isConcertChannelLockRefusal (const Session& session)
    {
        return session.getLastError() == Session::concertChannelLockedMessage();
    }

    inline juce::String sessionRefusalText (const Session& session)
    {
        if (isConcertChannelLockRefusal (session))
            return tr (TextKey::Concert_ChannelLockedStatus);

        return session.getLastError();
    }
}
