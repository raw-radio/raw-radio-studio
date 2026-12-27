// raw-radio-studio — RAII wrapper around the vendored LAME 3.100 encoder.
//
// No I/O here: the wrapper configures LAME (sample rate follows the WAV for
// 32 / 44.1 / 48 kHz; >48 kHz is resampled to 48 kHz; <32 kHz is rejected;
// 320 kbps CBR, joint stereo or mono, quality 2, no VBR tag, no automatic ID3)
// and appends encoded bytes
// into caller-provided buffers. `LameEncoder` owns one `lame_global_flags` and
// closes it in its destructor (`lame_close`) — every exit path frees it, so an
// ASan/LSan run stays clean.
//
// Dynamic link only: libmp3lame is a SEPARATE shared library (`raw_radio_lame`,
// LGPL-2.0-or-later; `gain_analysis.c` is LGPL-2.1-or-later). The encoder
// sources contain no decoder (mpglib is not compiled).

#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <vector>

namespace rrs
{
    class LameEncoder
    {
    public:
        LameEncoder();
        ~LameEncoder();

        LameEncoder (const LameEncoder&) = delete;
        LameEncoder& operator= (const LameEncoder&) = delete;

        /** Configures the encoder: `sampleRate` (>= 32000; >48 kHz resampled
            to 48 kHz), `numChannels` (1 or 2), 320 kbps CBR, quality 2, joint
            stereo (mono input -> MONO), bWriteVbrTag=0, automatic ID3 off.
            Returns false + `error`. */
        bool configure (int sampleRate, int numChannels, juce::String& error);

        bool isConfigured() const noexcept { return configured; }
        int getSampleRate() const noexcept { return sampleRateOut; }
        int getChannels() const noexcept { return channels; }
        int getBitrateKbps() const noexcept { return bitrateKbps; }

        /** Encodes a block of float samples (range +-1 full scale). `right` may
            be null/equal to `left` for mono. Appends encoded bytes to `out`. */
        bool encodeFloatBlock (const float* left, const float* right, int numSamples,
                               std::vector<std::uint8_t>& out, juce::String& error);

        /** Flushes the encoder's internal buffers (pads the last frame). */
        bool flush (std::vector<std::uint8_t>& out, juce::String& error);

    private:
        struct Impl;
        Impl* impl = nullptr;
        bool configured = false;
        int sampleRateOut = 48000;
        int channels = 2;
        int bitrateKbps = 320;
    };
}
