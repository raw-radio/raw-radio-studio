// raw-radio-studio — bus / send UI pure model (P3-1, A3).
//
// The testable half of the mixer's software cue buses:
//   * send level/dB mapping (shared with the mixer strips and the bus panel),
//   * the per-strip send row geometry (chip + level bar + dB read-out never
//     overlap and always stay inside the row),
//   * labels/tooltips in the EN/RU catalog (never hard-coded text).
//
// Pure: juce_core/juce_graphics + FaderTaper + UiText only; no Session, no GUI.
// Unit-tested in tests/test_studio.cpp.

#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>

#include <cmath>
#include <vector>

#include "ui/FaderTaper.h"
#include "ui/UiText.h"

namespace rrs::busmodel
{
    inline constexpr float minSendDb = -100.0f;
    inline constexpr float maxSendDb = 12.0f;

    /** Fixed-slot constants for one compact send row in a track strip. */
    inline constexpr int sendRowHeight = 12;
    inline constexpr int sendRowGap = 2;
    inline constexpr int sendChipWidth = 18;
    inline constexpr int sendValueWidth = 30;
    inline constexpr int maxSendRows = 3;

    /** Session send range clamp (-100 .. +12 dB; non-finite -> -100 = off). */
    inline float clampSendDb (float db) noexcept
    {
        if (! std::isfinite (db))
            return minSendDb;

        return juce::jlimit (minSendDb, maxSendDb, db);
    }

    /** Compact read-out for a send level: "-inf" (off/<= -100) or one decimal dB.
        The unit suffix is appended by the painter through the catalog. */
    inline juce::String sendDbText (float db)
    {
        const auto clamped = clampSendDb (db);

        if (clamped <= minSendDb + 0.05f)
            return tr (TextKey::Bus_DbInf);

        return juce::String (clamped, 1);
    }

    /** Fader-travel position for a send level (the same linear-dB law as the
        level faders; -100 dB sits at the bottom detent). */
    inline float sendDbToPos (float db) noexcept
    {
        const auto clamped = clampSendDb (db);

        if (clamped <= minSendDb + 0.05f)
            return 0.0f;

        return fader::level.dbToPos (clamped);
    }

    /** Inverse of `sendDbToPos`: position 0 is the off detent (-100 dB). */
    inline float sendPosToDb (float pos) noexcept
    {
        const auto p = juce::jlimit (0.0f, 1.0f, pos);

        if (p <= 0.001f)
            return minSendDb;

        const auto db = fader::level.posToDb (p);
        return clampSendDb (std::isfinite (db) ? db : minSendDb);
    }

    /** Geometry of one send row inside a track strip. */
    struct SendRowLayout
    {
        juce::Rectangle<int> row;
        juce::Rectangle<int> chip;
        juce::Rectangle<int> bar;
        juce::Rectangle<int> value;
    };

    inline SendRowLayout layoutSendRow (juce::Rectangle<int> row)
    {
        SendRowLayout layout;
        layout.row = row;

        auto inner = row;
        const int chipW = juce::jmin (sendChipWidth, juce::jmax (0, inner.getWidth()));
        layout.chip = inner.removeFromLeft (chipW).reduced (1, 1);

        const int valueW = juce::jmin (sendValueWidth, juce::jmax (0, inner.getWidth()));
        layout.value = inner.removeFromRight (valueW).reduced (1, 0);
        layout.bar = inner.reduced (2, 2);
        return layout;
    }

    /** Stacks up to `maxSendRows` send rows from the top of `area` (the area is
        reduced by what was consumed). Returns one layout per visible bus. */
    inline std::vector<SendRowLayout> layoutSendRows (juce::Rectangle<int>& area, int busCount)
    {
        std::vector<SendRowLayout> rows;
        const int count = juce::jlimit (0, maxSendRows, busCount);

        for (int i = 0; i < count; ++i)
        {
            if (area.getHeight() < sendRowHeight)
                break;

            auto row = area.removeFromTop (sendRowHeight);
            rows.push_back (layoutSendRow (row));

            if (area.getHeight() >= sendRowGap)
                area.removeFromTop (sendRowGap);
        }

        return rows;
    }

    /** Header caption: "Bus 1" / "Bus 2" default name when the operator adds a
        bus without typing a name. */
    /** Stable neutral bus name written into the project (NOT localised): the
        project data must not depend on the UI language. */
    inline juce::String defaultBusName (int ordinal)
    {
        return applyPlaceholders (uiText (TextKey::Bus_DefaultName, UiLanguage::En),
                                  { { "n", juce::String (juce::jmax (1, ordinal)) } });
    }

    /** Selected/active bus summary caption (list panel). */
    inline juce::String busCountText (int count)
    {
        return tr (TextKey::Bus_Count, { { "n", juce::String (juce::jmax (0, count)) } });
    }

    inline juce::String listenButtonText (bool listening)
    {
        return listening ? tr (TextKey::Bus_StopListenButton)
                         : tr (TextKey::Bus_ListenButton);
    }

    inline juce::String listenStatusText (const juce::String& busName, bool listening)
    {
        return listening ? tr (TextKey::Bus_ListeningStatus, { { "name", busName } })
                         : tr (TextKey::Bus_ListenOffStatus);
    }

    inline juce::String sendChipText (int busOrdinal)
    {
        return "S" + juce::String (juce::jmax (1, busOrdinal));
    }

    inline juce::String sendTooltip (const juce::String& trackName, const juce::String& busName)
    {
        return tr (TextKey::Bus_SendTooltip, { { "track", trackName }, { "bus", busName } });
    }
}
