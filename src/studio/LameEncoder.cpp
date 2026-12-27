// raw-radio-studio — RAII wrapper around the vendored LAME 3.100 encoder.

#include "LameEncoder.h"

#include <algorithm>
#include <memory>

#include "lame.h"

namespace rrs
{
    struct LameEncoder::Impl
    {
        lame_global_flags* gf = nullptr;
        std::vector<unsigned char> scratch;

        ~Impl()
        {
            if (gf != nullptr)
            {
                lame_close (gf);
                gf = nullptr;
            }
        }
    };

    LameEncoder::LameEncoder()
        : impl (new Impl())
    {
    }

    LameEncoder::~LameEncoder()
    {
        delete impl;
        impl = nullptr;
    }

    bool LameEncoder::configure (int sampleRate, int numChannels, juce::String& error)
    {
        error.clear();
        configured = false;
        channels = numChannels;
        sampleRateOut = sampleRate;

        if (impl == nullptr || impl->gf != nullptr)
        {
            error = "The MP3 encoder is already configured.";
            return false;
        }

        if (numChannels != 1 && numChannels != 2)
        {
            error = "MP3 export supports mono and stereo only.";
            return false;
        }

        if (sampleRate < 32000)
        {
            error = "MP3 320 kbps export requires a sample rate of at least 32 kHz.";
            return false;
        }

        auto* gf = lame_init();

        if (gf == nullptr)
        {
            error = "lame_init failed.";
            return false;
        }

        impl->gf = gf;

        // MPEG-1 (32/44.1/48 kHz). Higher rates are converted to 48 kHz;
        // 32/44.1/48 kHz stay as the WAV's rate.
        const int outRate = sampleRate > 48000 ? 48000 : sampleRate;
        sampleRateOut = outRate;

        lame_set_in_samplerate (gf, sampleRate);
        lame_set_out_samplerate (gf, outRate);
        lame_set_num_channels (gf, numChannels);
        lame_set_mode (gf, numChannels == 1 ? MONO : JOINT_STEREO);

        // CBR 320 kbps: vbr_off + fixed bitrate; no VBR/Info tag frame.
        lame_set_VBR (gf, vbr_off);
        lame_set_brate (gf, 320);
        lame_set_quality (gf, 2);
        lame_set_bWriteVbrTag (gf, 0);
        lame_set_write_id3tag_automatic (gf, 0);
        bitrateKbps = 320;

        if (lame_init_params (gf) < 0)
        {
            error = "lame_init_params failed.";
            lame_close (gf);
            impl->gf = nullptr;
            return false;
        }

        impl->scratch.resize (65536 + 4096);
        configured = true;
        return true;
    }

    bool LameEncoder::encodeFloatBlock (const float* left, const float* right,
                                        int numSamples, std::vector<std::uint8_t>& out,
                                        juce::String& error)
    {
        if (! configured || impl == nullptr || impl->gf == nullptr)
        {
            error = "The MP3 encoder is not configured.";
            return false;
        }

        if (left == nullptr || numSamples <= 0)
            return true;

        const float* rightChannel = (channels == 2 && right != nullptr) ? right : left;
        const int needed = (int) ((std::size_t) numSamples * 5 / 4) + 7200 + 64;

        if ((int) impl->scratch.size() < needed)
            impl->scratch.resize ((std::size_t) needed);

        const int written = lame_encode_buffer_ieee_float (
            impl->gf, left, rightChannel, numSamples, impl->scratch.data(),
            (int) impl->scratch.size());

        if (written < 0)
        {
            error = "LAME encoding failed (" + juce::String (written) + ").";
            return false;
        }

        out.insert (out.end(), impl->scratch.begin(), impl->scratch.begin() + written);
        return true;
    }

    bool LameEncoder::flush (std::vector<std::uint8_t>& out, juce::String& error)
    {
        if (! configured || impl == nullptr || impl->gf == nullptr)
        {
            error = "The MP3 encoder is not configured.";
            return false;
        }

        if (impl->scratch.size() < 7200 + 64)
            impl->scratch.resize (7200 + 64);

        const int written = lame_encode_flush (impl->gf, impl->scratch.data(),
                                               (int) impl->scratch.size());

        if (written < 0)
        {
            error = "LAME flush failed (" + juce::String (written) + ").";
            return false;
        }

        out.insert (out.end(), impl->scratch.begin(), impl->scratch.begin() + written);
        return true;
    }
}
