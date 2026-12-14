// raw-radio-studio — see MixerStripMeter.h.

#include "MixerStripMeter.h"

#include "MeterBallistics.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace rrs
{
    namespace mixer_meter
    {
        namespace
        {
            /** Floor of a "no signal" reading, dBFS (shared with the strips). */
            constexpr float silentDb = MeterBallistics::floorDb;

            /** Same full-scale test Tracktion's LevelMeasurer uses for overload. */
            constexpr float maxLinear = 0.999f;

            /** Mute is modelled by the engine as -100 dB on the volume plugin; the
                meter reports the pre-fader peak, so a muted master must be floored
                here too (additive dB would leave a hot reading visible while silent). */
            constexpr float muteGainDb = -100.0f;

            /** True when this input strip must meter the LIVE hardware input; every
                other state meters the track's playback OUTPUT (owner decision: the
                channel voltmeter is a RECORDING aid, the playback meters are the
                output meters).

                All four terms are the app's own source of truth, never a local
                guess: the mapping says an input is assigned (RT-4: `None` is a valid
                playback state), the active device channel count says an input side
                is open at all, and `getTrackInputProblem()` is the SAME planner
                verdict the arm chip and the recorder use (RT-2b #2) — a channel the
                device does not cover has no signal to meter. The arm is the last
                term: a take is `isRecording() && isTrackArmed()`, so "armed" is
                exactly "this input is what the track is capturing". */
            bool metersLiveInput (const Session& session, int trackIndex)
            {
                if (session.getTrackInputMapping (trackIndex).layout == InputLayout::None)
                    return false;

                if (session.getNumInputChannels() <= 0)
                    return false;

                if (session.getTrackInputProblem (trackIndex).isNotEmpty())
                    return false;

                return session.isTrackArmed (trackIndex);
            }
        }

        float inputPeakLinear (const Session& session, int trackIndex)
        {
            const auto mapping = session.getTrackInputMapping (trackIndex);

            // Unassigned: the track has no hardware input at all, so the strip
            // shows its output only (RT-4: a valid state, not an error).
            if (mapping.layout == InputLayout::None)
                return 0.0f;

            // `mappedChannelsFor` is the SAME resolution the engine uses to build
            // the record channels (Auto -> device default, Stereo -> the pair), so
            // the strip meters exactly the channels that are being captured. The
            // peek already includes the channel trim (see InputTap).
            const auto channels = mappedChannelsFor (mapping, session.getNumInputChannels());

            float peak = 0.0f;

            for (const auto& channel : channels)
                peak = juce::jmax (peak, session.peekInputMeter (channel.deviceChannel).peak);

            return peak;
        }

        Session::MeterReading masterReading (const Session& session)
        {
            auto reading = session.peekMasterMeter();

            // The master LevelMeterPlugin is processed before `getMasterVolumePlugin()`
            // (see the header), so the raw peak is pre-fader: apply the fader here.
            const auto gainDb = session.isMasterMuted() ? muteGainDb
                                                        : session.getMasterGainDb();

            for (auto& db : reading.peakDb)
                db += gainDb;

            return reading;
        }

        Session::MeterReading readStrip (const Session& session, int trackIndex, bool isInput)
        {
            if (trackIndex < 0)
                return masterReading (session);

            // Input strips are a channel VOLTMETER while the channel is being
            // recorded; in playback (the normal state of a concert session) the strip
            // follows the track's output like every other strip, so the mixer shows
            // what is heard. See `metersLiveInput()` for the exact rule.
            if (! isInput || ! metersLiveInput (session, trackIndex))
                return session.peekTrackMeter (trackIndex);

            const auto inputPeak = inputPeakLinear (session, trackIndex);
            const auto inputDb = juce::Decibels::gainToDecibels (inputPeak, silentDb);

            Session::MeterReading reading;
            reading.peakDb[0] = inputDb;
            reading.peakDb[1] = inputDb;
            reading.clipped   = inputPeak >= maxLinear;
            return reading;
        }

#if RRS_STUDIO_TEST_HOOKS
        float mixerMeterDbForTest (const Session& session, int trackIndex)
        {
            const bool isInput = trackIndex >= 0
                                 && session.getInputTrackIndices().contains (trackIndex);

            const auto reading = readStrip (session, trackIndex, isInput);
            return juce::jmax (reading.peakDb[0], reading.peakDb[1]);
        }
#endif
    }
}
