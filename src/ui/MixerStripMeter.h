// raw-radio-studio — the level source of a MIXER strip (Epic 2, FR-MIX-3).
//
// The lane mini-meters and the mixer strips both read the engine's per-track
// read-and-clear meter through `Session::peekTrackMeter` — the cache
// MainComponent pumps at ~30 Hz. That is the level of the track's OUTPUT.
//
// An INPUT strip is a channel VOLTMETER only while that channel is being
// RECORDED; everywhere else it follows the track's output. Playback is what the
// mixer is for, and a record track with no clips has a silent output — the
// old input-only reading made every strip look dead the moment a concert session
// was opened for mixing (owner decision 2026-12-14: "микшер: выход трека в
// плейбеке, вход — только при записи"). The rule is therefore:
//   * master bus            -> `masterReading()`;
//   * input strip that is ARMED on a mapping the device really covers
//                           -> the live INPUT (plus the channel trim);
//   * everything else (not armed, unassigned `layout == None`, no input device,
//     or a channel outside the device) -> the track's OUTPUT (`peekTrackMeter`).
// "Covered by the device" is `getTrackInputProblem(trackIndex).isEmpty()` — the
// same planner verdict the arm chip uses — never the clamped channel the input
// tap would fall back to: an off-device channel captures nothing, so its strip
// must not paint channel 1 as if it were that input.
//
// The input reading already carries the channel's digital TRIM: the raw device tap
// (`InputTap`) scales every sample by the model trim before pushing the level, so
// the strip meters exactly what is being recorded. Nothing is multiplied here — an
// extra trim would double-apply it.
//
// The MASTER bus reading has the opposite problem: its LevelMeterPlugin sits in
// the master plugin list, which Tracktion renders BEFORE `getMasterVolumePlugin()`
// (EditNodeBuilder: master list, then the volume plugin). The fader therefore did
// not move the VU. `masterReading()` applies the current master gain (and mute) to
// the cached peak so the meter follows the fader; OUT L/R (CompactMeters) and the
// right-hand panel read through the same helper, so they can never disagree.
//
// UI thread only. The input read is a non-destructive atomic peek
// (`Session::peekInputMeter`): it never clears the engine meter, so it cannot
// steal a level from the recording HUD or the Inputs panel.

#pragma once

#include "studio/Session.h"

namespace rrs
{
    namespace mixer_meter
    {
        /** Linear peak of the live hardware input behind `trackIndex`, max over
            every channel the track's mapping covers (a stereo pair is the max of
            both). Already includes the channel trim (see the file comment). 0 when
            the mapping is unassigned (`layout == None`) or the track has no
            mapping at all. */
        float inputPeakLinear (const Session& session, int trackIndex);

        /** Master-bus level with the master fader applied: the cached engine peak
            (`peekMasterMeter`, measured pre-fader) plus `getMasterGainDb()`, or the
            mute floor when the master is muted. Never clears an engine meter. */
        Session::MeterReading masterReading (const Session& session);

        /** The reading a strip paints: the master bus for `trackIndex < 0`, the
            live INPUT while the track is armed on a device-covered mapping, else the
            track's OUTPUT level. Never clears an engine meter. */
        Session::MeterReading readStrip (const Session& session, int trackIndex, bool isInput);

#if RRS_STUDIO_TEST_HOOKS
        /** Test hook: the level (dB, max over the two bar channels) the mixer
            paints on the strip of `trackIndex`; a negative index means the master
            strip. Requires the cache to be pumped first
            (`Session::readTrackMeter` / `readMasterMeter`) — exactly like the app. */
        float mixerMeterDbForTest (const Session& session, int trackIndex);
#endif
    }
}
