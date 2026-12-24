// raw-radio-studio — active input channels in L/R pairs (Epic 8 phase 3b).
//
// The right-hand `MeterPanel` IN mode shows ONLY the input channels that are
// actually active, grouped into stable hardware L/R pairs:
//
//   * active = the session's `InputTrackModel` inputs that are in use (enabled
//     AND bound to a track or armed), filtered to the channels the open device
//     really exposes (`activeChannelCount`, 0 = offline / output-only). When
//     nothing is assigned yet the ENABLED inputs are shown (setup metering,
//     the pre-existing MeterPanel fallback);
//   * pairs are the fixed hardware pairs (1 + 2, 3 + 4, 5 + 6, …) — the same
//     pairing Tracktion's default device layout and a stereo input span use
//     (`firstChannel` -> L, `firstChannel + 1` -> R, an odd 1-based pair start).
//     A pair with BOTH channels active is a stereo L/R pair (two bars); a pair
//     with only ONE active channel is MONO (one bar, never half of a stereo
//     pair); a pair with no active channel is hidden;
//   * the pair id is the fixed hardware pair index `(hardwareInput - 1) / 2`, so
//     toggling one channel never reorders or re-pairs the others (no flicker):
//     inactive channels simply disappear from their own pair.
//
// Pure, header-only, juce_core only (no GUI, no Tracktion Engine) so pairing is
// unit-tested without a device or a display.

#pragma once

#include <juce_core/juce_core.h>

#include "studio/InputLevels.h"
#include "studio/InputTrackModel.h"

#include <algorithm>
#include <set>
#include <vector>

namespace rrs::input_meters
{
    inline constexpr int maxChannels = InputLevels::maxChannels;

    /** One active hardware input channel. */
    struct Channel
    {
        int hardwareInput = 0;  ///< 1-based device input (1..32); 0 = none.
        int slot = -1;          ///< 0-based device slot (`hardwareInput - 1`); -1 = none.
        juce::String role;      ///< Model role/name when the model lists the input.
        float peak = 0.0f;      ///< Optional linear peak (when `levels` is passed).
        float rms = 0.0f;       ///< Optional linear RMS (when `levels` is passed).

        bool operator== (const Channel& other) const noexcept
        {
            return hardwareInput == other.hardwareInput && slot == other.slot && role == other.role;
        }
    };

    /** One stable hardware pair: two channels (L/R) when both are active, else
        one MONO channel in `left` (`stereo == false`, `right` unused). */
    struct Pair
    {
        int id = 0;             ///< Stable hardware pair id: `(firstHardware - 1) / 2`.
        bool stereo = false;    ///< True when both channels of the pair are active.
        Channel left;           ///< Stereo L (odd hardware input); for MONO the single channel.
        Channel right;          ///< Stereo R (even hardware input); only valid when `stereo`.

        int channelCount() const noexcept  { return stereo ? 2 : 1; }

        bool operator== (const Pair& other) const noexcept
        {
            return id == other.id && stereo == other.stereo && left == other.left
                   && (stereo ? right == other.right : true);
        }
    };

    //==========================================================================
    // Pure helpers (hardware input <-> slot / pair).

    inline int pairIdForHardwareInput (int hardwareInput) noexcept
    {
        if (hardwareInput <= 0 || hardwareInput > maxChannels)
            return -1;

        return (hardwareInput - 1) / 2;
    }

    inline int pairFirstHardwareInput (int pairId) noexcept
    {
        return pairId < 0 ? 0 : pairId * 2 + 1;
    }

    inline int slotForHardwareInput (int hardwareInput) noexcept
    {
        if (hardwareInput <= 0 || hardwareInput > maxChannels)
            return -1;

        return hardwareInput - 1;
    }

    inline Channel makeChannel (const InputTrackModel& model, int hardwareInput)
    {
        Channel channel;
        channel.hardwareInput = hardwareInput;
        channel.slot = slotForHardwareInput (hardwareInput);

        if (const auto* input = model.findInput (hardwareInput))
            channel.role = input->role.trim();

        return channel;
    }

    /** Human-readable caption for a pair: `"15/16"` (stereo) or `"14"` (mono).
        ASCII only (the app's mono font has no en dash / middot glyphs). */
    inline juce::String pairCaption (const Pair& pair)
    {
        if (pair.stereo)
            return juce::String (pair.left.hardwareInput) + "/"
                   + juce::String (pair.right.hardwareInput);

        return juce::String (pair.left.hardwareInput);
    }

    /** Active 1-based hardware inputs (sorted, unique): enabled model inputs
        that are in use (bound to a track or armed), filtered to the channels
        the open device exposes. With nothing assigned yet the enabled inputs
        are used instead (setup metering). `activeChannelCount <= 0` (offline /
        output-only device) yields an empty list. */
    inline std::vector<int> activeHardwareInputs (const InputTrackModel& model,
                                                  int activeChannelCount)
    {
        std::vector<int> result;

        if (activeChannelCount <= 0)
            return result;

        const int deviceLimit = juce::jlimit (0, maxChannels, activeChannelCount);
        std::vector<int> candidates = model.inputsInUse();

        if (candidates.empty())
            for (auto* input : model.enabledInputs())
                if (input != nullptr)
                    candidates.push_back (input->hardwareInput);

        std::set<int> unique;

        for (int hardwareInput : candidates)
            if (hardwareInput >= 1 && hardwareInput <= deviceLimit)
                unique.insert (hardwareInput);

        result.assign (unique.begin(), unique.end());
        return result;
    }

    /** Groups an explicit hardware input list into the fixed hardware pairs
        (1+2, 3+4, …): both channels active -> stereo L/R; one active -> mono.
        Out-of-range values are dropped, duplicates ignored. The result is
        ordered by the stable pair id. */
    inline std::vector<Pair> pairsForHardwareInputs (const InputTrackModel& model,
                                                     const std::vector<int>& hardwareInputs,
                                                     const InputLevels* levels = nullptr)
    {
        std::vector<int> inputs;
        inputs.reserve (hardwareInputs.size());

        for (int hardwareInput : hardwareInputs)
            if (hardwareInput >= 1 && hardwareInput <= maxChannels)
                inputs.push_back (hardwareInput);

        std::sort (inputs.begin(), inputs.end());
        inputs.erase (std::unique (inputs.begin(), inputs.end()), inputs.end());

        auto attachLevels = [levels] (Pair& pair)
        {
            if (levels == nullptr)
                return;

            auto apply = [levels] (Channel& channel)
            {
                if (channel.slot >= 0 && channel.slot < maxChannels)
                {
                    channel.peak = levels->peekPeak (channel.slot);
                    channel.rms = levels->peekRms (channel.slot);
                }
            };

            apply (pair.left);

            if (pair.stereo)
                apply (pair.right);
        };

        std::vector<Pair> pairs;

        for (size_t i = 0; i < inputs.size();)
        {
            const int id = pairIdForHardwareInput (inputs[i]);
            const int first = pairFirstHardwareInput (id);
            const int second = first + 1;
            const bool hasFirst = inputs[i] == first;
            const size_t next = i + (hasFirst ? 1u : 0u);
            const bool hasSecond = next < inputs.size() && inputs[next] == second;

            Pair pair;
            pair.id = id;

            if (hasFirst && hasSecond)
            {
                pair.stereo = true;
                pair.left = makeChannel (model, first);
                pair.right = makeChannel (model, second);
                i += 2;
            }
            else if (hasFirst)
            {
                pair.stereo = false;
                pair.left = makeChannel (model, first);
                ++i;
            }
            else
            {
                // Only the even (R) channel of the hardware pair is active: it
                // is shown as a MONO channel, never as a half empty pair.
                pair.stereo = false;
                pair.left = makeChannel (model, second);
                ++i;
            }

            attachLevels (pair);
            pairs.push_back (std::move (pair));
        }

        return pairs;
    }

    /** The one entry point used by the meters: active channels from the model,
        filtered to the device, grouped into stable L/R pairs (mono when a pair
        has a single active channel). When `levels` is passed each channel gets
        its current peak/RMS from that accumulator (slot `hardwareInput - 1`). */
    inline std::vector<Pair> buildInputMeterPairs (const InputTrackModel& model,
                                                   int activeChannelCount,
                                                   const InputLevels* levels = nullptr)
    {
        return pairsForHardwareInputs (model,
                                       activeHardwareInputs (model, activeChannelCount),
                                       levels);
    }
}
