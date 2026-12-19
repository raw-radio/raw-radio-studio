// raw-radio-studio — pure mixer strip meter model (FR-MET-1).
//
// The mixer paints one meter column when the strip's source is MONO (an input
// track with a mono mapping / a concert mono channel — 1 mapped channel) and two
// L/R columns otherwise (stereo/multi tracks and the master bus). The rule is a
// pure function so it can be unit tested without JUCE/engine and shared by the
// strip layout and the painter.

#pragma once

#include "studio/InputMapping.h"

namespace rrs::mixer_meter
{
    /** True when the strip paints a SINGLE meter column.
        @param isMaster      the master strip is always stereo (two columns).
        @param isInput       only input/record strips can be mono; playback-only
                             tracks and buses stay stereo.
        @param layout        the RESOLVED input layout (Auto already resolved via
                             `resolveInputLayout`).
        @param numChannels   the NUMBER of channels the mapping resolves to
                             (`mappedChannelsFor(...).size()`): 1 = mono. */
    inline bool meterIsMono (bool isMaster, bool isInput, InputLayout layout,
                             int numChannels) noexcept
    {
        if (isMaster || ! isInput)
            return false;

        if (layout == InputLayout::Mono)
            return true;

        if (layout == InputLayout::Auto || layout == InputLayout::MultiChannel)
            return numChannels <= 1;

        return false;
    }
}
