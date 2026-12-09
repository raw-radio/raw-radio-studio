// raw-radio-studio — input/output device selection resolution (Epic 1).
//
// Pure, header-only helper so the "which device names does an apply actually
// open?" decision can be unit-tested without an audio device.
//
// Fixes the device-selection bug where the panel offered a single list and the
// selected *input* device name was copied into `outputDeviceName`. On any device
// whose input and output names differ (a USB mic, or the Mac built-in mic vs
// speakers) that injected a non-existent output name and the whole setup failed,
// tearing down the working device (playback stopped). Full-duplex devices whose
// names happened to match (Bluetooth headsets) worked by luck.
//
// The resolver keeps the two sides independent and treats an empty request as
// "leave the current device on this side untouched":
//
//   * selecting an input-only device (a mic) keeps the existing output device;
//   * selecting an output-only device keeps the existing input device;
//   * the input name is NEVER copied into the output (or vice versa).

#pragma once

#include <juce_core/juce_core.h>

namespace rrs
{
    /** The effective input/output device names an apply should open. */
    struct DeviceSelection
    {
        juce::String input;
        juce::String output;
    };

    /** Resolves the effective device-name pair for an apply.

        @param requestedInput   user-selected input name ("" = keep current)
        @param requestedOutput  user-selected output name ("" = keep current)
        @param currentInput     the input device currently in use (may be "")
        @param currentOutput    the output device currently in use (may be "")
    */
    inline DeviceSelection resolveDeviceNames (const juce::String& requestedInput,
                                               const juce::String& requestedOutput,
                                               const juce::String& currentInput,
                                               const juce::String& currentOutput)
    {
        DeviceSelection selection;
        selection.input  = requestedInput.isNotEmpty()  ? requestedInput  : currentInput;
        selection.output = requestedOutput.isNotEmpty() ? requestedOutput : currentOutput;
        return selection;
    }
}

//==============================================================================
// Persisted audio-device setup (Settings.xml `audio_device_setup`).
//
// Tracktion persists the last device setup, but its restore is not guaranteed to
// happen before the app touches the device (measured on macOS: the built-in
// mic/speakers were opened while Settings.xml still asked for XR18). These pure
// helpers parse the persisted element and decide whether a reopen is needed, so
// the decision is unit-testable and the app never silently keeps the wrong device.
namespace rrs::device_setup
{
    struct Persisted
    {
        bool valid = false;
        juce::String typeName;
        juce::String inputName;
        juce::String outputName;
        double sampleRate = 0.0;
        int bufferSize = 0;
    };

    /** Parses a `<DEVICESETUP …/>` element (null-safe). */
    inline Persisted parse (const juce::XmlElement* setup)
    {
        Persisted persisted;

        if (setup == nullptr || ! setup->hasTagName ("DEVICESETUP"))
            return persisted;

        persisted.typeName = setup->getStringAttribute ("deviceType");
        persisted.inputName = setup->getStringAttribute ("audioInputDeviceName");
        persisted.outputName = setup->getStringAttribute ("audioOutputDeviceName");
        persisted.sampleRate = setup->getDoubleAttribute ("audioDeviceRate", 0.0);
        persisted.bufferSize = setup->getIntAttribute ("audioDeviceBufferSize", 0);
        persisted.valid = persisted.inputName.isNotEmpty() || persisted.outputName.isNotEmpty();
        return persisted;
    }

    /** True when the persisted setup asks for a device other than the one that is
        open. An unset side (empty name) never forces a reopen. */
    inline bool needsReopen (const Persisted& persisted,
                             const juce::String& currentInput,
                             const juce::String& currentOutput) noexcept
    {
        if (! persisted.valid)
            return false;

        if (persisted.inputName.isNotEmpty() && persisted.inputName != currentInput)
            return true;

        if (persisted.outputName.isNotEmpty() && persisted.outputName != currentOutput)
            return true;

        return false;
    }

    /** One-line description for the startup log (`XR18/XR18 @48000 hw`). */
    inline juce::String describe (const Persisted& persisted)
    {
        const auto input = persisted.inputName.isNotEmpty() ? persisted.inputName : juce::String ("-");
        const auto output = persisted.outputName.isNotEmpty() ? persisted.outputName : juce::String ("-");

        juce::String text;
        text << input << "/" << output;

        if (persisted.sampleRate > 0.0)
            text << " @" << (int) persisted.sampleRate;

        if (persisted.bufferSize > 0)
            text << " / " << persisted.bufferSize;

        return text;
    }

    /** Heuristic: does this OUTPUT device name look like the computer's built-in
        speakers? Monitoring live mics into them is the feedback recipe, so the
        caller warns/blocks. Headphones and external interfaces return false. Pure
        and unit-tested (case-insensitive). */
    inline bool looksLikeBuiltInSpeakers (const juce::String& outputDeviceName)
    {
        const auto name = outputDeviceName.toLowerCase();

        if (name.isEmpty())
            return false;

        return name.contains ("speaker")
            || name.contains ("built-in output")
            || name.contains ("built-in audio")
            || name.contains ("builtin")
            || name.contains ("internal")
            || name.contains ("macbook");
    }
}
