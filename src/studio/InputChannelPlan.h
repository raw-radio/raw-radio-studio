// raw-radio-studio — how many hardware input channels to open (Epic 9).
//
// Owner bug (Mac + XR18): the audio device was opened with JUCE's DEFAULT input
// channel count (2 on CoreAudio), so only device channels 0/1 reached the audio
// callback. Everything assigned to 14/15/16 was dead: the meters stayed at zero
// and the "recording" captured channels 1/2 instead of the selected ones. The
// device must be opened with a channel mask that covers the channels the model
// actually uses (XR18: all of them).
//
// Engine-free (juce_core only) so the arithmetic is unit-testable without a
// device. `AudioEngine::openInputChannels` and `Session::ensureInputChannelsOpen`
// build the mask from these helpers; nothing here touches hardware.

#pragma once

#include <juce_core/juce_core.h>

#include "studio/InputTrackModel.h"

namespace rrs::input_device
{
    /** Highest 1-based hardware input the model references: any ENABLED input
        source plus every track's assigned input. 0 when the model needs no live
        input at all (a playback-only session). */
    inline int highestReferencedChannel (const InputTrackModel& model) noexcept
    {
        int highest = 0;

        for (const auto& source : model.getInputs())
            if (source.enabled)
                highest = juce::jmax (highest, source.hardwareInput);

        for (const auto& track : model.getTracks())
            if (track.inputHardware > 0)
                highest = juce::jmax (highest, track.inputHardware);

        return highest;
    }

    /** How many input channels to open: enough for `neededChannels` (1-based
        highest used channel), but never fewer than a stereo default and never
        more than the device exposes. 0 means "do not open the input side".
        Clamped to `maxChannels` (the meter/DSP ceiling). */
    inline int inputChannelsToOpen (int availableChannels, int neededChannels,
                                    int maxChannels = 32) noexcept
    {
        if (availableChannels <= 0 || neededChannels <= 0)
            return 0;

        const int wanted = juce::jmax (2, neededChannels);
        return juce::jlimit (1, juce::jmin (availableChannels, maxChannels), wanted);
    }

    /** Contiguous channel mask `[0, count)` — exactly what
        `AudioDeviceSetup::inputChannels` expects when
        `useDefaultInputChannels` is false. */
    inline juce::BigInteger inputChannelMask (int count)
    {
        juce::BigInteger mask;

        if (count > 0)
            mask.setRange (0, count, true);

        return mask;
    }
}
