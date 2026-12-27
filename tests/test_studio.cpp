// raw-radio-studio — Epic 1 unit tests (doctest).
//
// Scope: pure/testable logic only. Hardware-dependent behaviour (recording,
// monitoring) is verified manually — see the Epic 1 report.
//
//   * audio-device error classification (FR-MON-5 / NFR-IO-4),
//   * ALSA `hw` device-name policy (NFR-IO-4),
//   * 24-bit WAV writer round-trip (FR-EXP-1 / NFR-A-1).

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>

#include <JuceHeader.h>

#include "studio/DeviceError.h"
#include "studio/DeviceSelection.h"
#include "studio/AppPaths.h"
#include "studio/ConcertRecordSetup.h"
#include "studio/InputLevels.h"
#include "ui/StemSelection.h"
#include "ui/EditActionLock.h"
#include "ui/EffectGuidance.h"
#include "ui/FxWindowModel.h"
#include "ui/OverlayWindowGeometry.h"
#include "ui/MarkerLayout.h"
#include "ui/MarkerListModel.h"
#include "ui/TimelineMapping.h"
#include "ui/TimelineViewState.h"
#include "studio/InputTrackLayout.h"
#include "ui/RecordHudModel.h"
#include "ui/RenameModel.h"
#include "ui/StatusLinePolicy.h"
#include "ui/RuntimeDiagnostics.h"
#include "ui/HotkeyGate.h"
#include "ui/RoutingListModel.h"
#include "studio/MonitorLimiter.h"
#include "studio/InputTrackModel.h"
#include "studio/ConcertRecording.h"
#include "studio/ConcertGuards.h"
#include "studio/InputMapping.h"
#include "studio/LastDirectoryStore.h"
#include "studio/PluginPresets.h"
#include "studio/PluginSelection.h"
#include "studio/RegionExportNaming.h"
#include "studio/RegionMixScene.h"
#include "studio/RegionSceneController.h"
#include "studio/ExportSelection.h"
#include "studio/ExportCli.h"
#include "studio/MentorContext.h"
#include "studio/MasteringTargets.h"
#include "studio/Id3Tags.h"
#include "studio/ExportSettings.h"
#include "ui/MasteringSettingsModel.h"
#include "ui/ActionRowLayout.h"
#include "studio/UnicodeNfc.h"
#include "studio/WavRenderStage.h"
#include "ui/RegionExportOutcomeUi.h"
#include "studio/MixRecipe.h"
#include "studio/AutomationCurveMatch.h"
#include "studio/AutomationMap.h"
#include "studio/AutomationModes.h"
#include "studio/PluginParameterMap.h"
#include "ui/AutomationLaneLayout.h"
#include "ui/AutomationLaneModel.h"
#include "ui/AutomationSnap.h"
#include "studio/PluginSettingsTransfer.h"
#include "studio/BuiltinEffects.h"
#include "studio/StudioProject.h"
#include "studio/RenderReport.h"
#include "studio/MonoSum.h"
#include "studio/AbCrossfade.h"
#include "studio/AbReference.h"
#include "studio/TimeStretch.h"
#include "studio/WavRepair.h"
#include "ui/BrandFonts.h"
#include "ui/ClipSnap.h"
#include "ui/TimeGridSnap.h"
#include "ui/TimelineRulerControls.h"
#include "studio/LoopRangeMath.h"
#include "studio/PunchPlan.h"
#include "ui/TimelineLoopBand.h"
#include "ui/InputMeterPairs.h"
#include "ui/MeterPanelSource.h"
#include "ui/ClipWaveform.h"
#include "ui/StemSelection.h"
#include "ui/TimelineMapping.h"
#include "ui/TimelineWindowTracker.h"
#include "ui/DevicePanelLayout.h"
#include "ui/FaderTaper.h"
#include "ui/FaderDragMath.h"
#include "ui/MixerMeterModel.h"
#include "ui/IconCache.h"
#include "ui/MeterBallistics.h"
#include "ui/MixerLayout.h"
#include "ui/BusModel.h"
#include "ui/MasterMeterModel.h"
#include "ui/TrackLaneLayout.h"
#include "ui/SidebarLayout.h"
#include "studio/MeterCache.h"
#include "studio/InputGrouping.h"
#include "studio/InputChannelPlan.h"
#include "studio/GainStageHints.h"
#include "studio/RoutingModel.h"
#include "ui/InputMenuModel.h"
#include "ui/UiText.h"
#include "ui/AbReferenceUiModel.h"
#include "ui/UiLanguage.h"
#include "ui/EngineStatusText.h"
#include "ui/MixFileModel.h"
#include "ui/SceneBadgeModel.h"
#include "ui/PluginTransferUiModel.h"

#include <vector>
#include <array>
#include <set>

#include <algorithm>
#include <cmath>
#include <climits>
#include <limits>
#include <cstdlib>

#if JUCE_MAC || JUCE_LINUX
 #include <sys/stat.h>
 #include <unistd.h>
#endif
#include <cstring>
#include <memory>

using namespace rrs;

//==============================================================================
namespace
{
    int countNonTransparentPixels (const juce::Image& image)
    {
        int count = 0;
        const juce::Image::BitmapData data (image, juce::Image::BitmapData::readOnly);

        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                if (data.getPixelColour (x, y).getAlpha() > 0)
                    ++count;

        return count;
    }

    /** Counts *fully opaque* pixels whose colour does not match `tint`.

        Guards the tinting contract: an untinted SVG element (JUCE does not
        resolve the `currentColor` Phosphor ships, nor a missing fill, so such
        elements render black) stays black under `Drawable::replaceColour
        (white -> tint)` and shows as a dark "hole" on the dark theme.
        Partial-alpha antialiased edges are skipped (the alpha threshold),
        because their premultiplied colour is not a reliable signal; every pixel
        the icon actually paints solid must carry the tint. */
    int countOpaquePixelsOffTint (const juce::Image& image, juce::Colour tint,
                                  int tolerance = 16, int alphaThreshold = 250)
    {
        int count = 0;
        const juce::Image::BitmapData data (image, juce::Image::BitmapData::readOnly);

        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
            {
                const auto pixel = data.getPixelColour (x, y);

                if (pixel.getAlpha() < alphaThreshold)
                    continue;

                if (std::abs ((int) pixel.getRed() - (int) tint.getRed()) > tolerance
                    || std::abs ((int) pixel.getGreen() - (int) tint.getGreen()) > tolerance
                    || std::abs ((int) pixel.getBlue() - (int) tint.getBlue()) > tolerance)
                    ++count;
            }

        return count;
    }
}

TEST_CASE ("brand icon cache parses and tints the vendored Phosphor SVGs")
{
    auto& cache = IconCache::getInstance();

    // A vendored icon parses, tints and rasterises at 2x the requested size.
    const auto icon = cache.getIconImage ("file-plus", juce::Colours::red, 16);
    CHECK (icon.isValid());
    CHECK (icon.getWidth() == 32);
    CHECK (icon.getHeight() == 32);

    // ...and actually contains drawn (tinted) pixels, not an empty raster.
    CHECK (countNonTransparentPixels (icon) > 0);

    // Tinting contract: every opaque pixel is the requested tint. Phosphor
    // regular icons ship `fill="currentColor"` (which JUCE cannot resolve) with
    // no per-element fill, so an unnormalised element would render black and be
    // left black by `replaceColour (white -> tint)` — a dark dot on the theme.
    CHECK (countOpaquePixelsOffTint (icon, juce::Colours::red) == 0);

    // Regression: a complex multi-subpath glyph (gear-six) and a ring+dot glyph
    // (record) must be fully tinted too — render larger so there are plenty of
    // fully-opaque pixels to inspect. This is the Phosphor equivalent of the old
    // Material `radio_button_checked` bare-`<circle>` guard.
    for (const auto* name : { "gear-six", "record" })
    {
        const auto complexIcon = cache.getIconImage (name, juce::Colours::white, 48);
        REQUIRE (complexIcon.isValid());
        CHECK (countNonTransparentPixels (complexIcon) > 0);
        CHECK (countOpaquePixelsOffTint (complexIcon, juce::Colours::white) == 0);
    }

    // Every vendored resource must resolve — guards against a renamed file
    // silently yielding a blank button. These are the Phosphor Icons (regular)
    // names used by the transport / action rows, the arrangement edit row
    // (undo/redo/split/delete/duplicate/loop/crossfade/stretch) and the device
    // panel.
    for (const auto* name : { "file-plus", "folder-open", "floppy-disk", "floppy-disk-back",
                              "upload-simple", "download-simple", "x", "gear-six", "info",
                              "record", "headphones", "play", "pause", "stop", "skip-back",
                              "metronome", "timer", "plus", "trash", "waveform",
                              "arrows-clockwise",
                              "arrow-counter-clockwise", "arrow-clockwise", "scissors",
                              "copy", "repeat", "arrows-left-right", "arrows-horizontal" })
    {
        const auto rendered = cache.getIconImage (name, juce::Colours::white, 16);
        CHECK (rendered.isValid());
        CHECK (countNonTransparentPixels (rendered) > 0);
        CHECK (countOpaquePixelsOffTint (rendered, juce::Colours::white) == 0);
    }

    // Unknown names are handled gracefully (no crash, null image).
    CHECK_FALSE (cache.getIconImage ("not-a-real-icon", juce::Colours::white, 16).isValid());
}

//==============================================================================
TEST_CASE ("brand fonts register the vendored Inter + JetBrains Mono typefaces")
{
    using namespace rrs::brand;

    struct Case
    {
        FontFamily family;
        FontWeight weight;
        const char* familySubstring;
    };

    const Case cases[] =
    {
        { FontFamily::Inter,         FontWeight::Regular,  "Inter" },
        { FontFamily::Inter,         FontWeight::Medium,   "Inter" },
        { FontFamily::Inter,         FontWeight::SemiBold, "Inter" },
        { FontFamily::Inter,         FontWeight::Bold,     "Inter" },
        { FontFamily::JetBrainsMono, FontWeight::Regular,  "JetBrains Mono" },
        { FontFamily::JetBrainsMono, FontWeight::Medium,   "JetBrains Mono" },
    };

    for (const auto& c : cases)
    {
        const auto typeface = getTypeface (c.family, c.weight);
        REQUIRE (typeface != nullptr);
        CHECK (typeface->getName().containsIgnoreCase (c.familySubstring));

        // The Font built for a role must actually resolve to the vendored face
        // (not silently fall back to the default sans).
        const auto resolved = font (c.family, c.weight, 14.0f).getTypefacePtr();
        REQUIRE (resolved != nullptr);
        CHECK (resolved->getName().containsIgnoreCase (c.familySubstring));
    }
}

//==============================================================================
TEST_CASE ("device error: busy / EBUSY is classified and actionable")
{
    const auto info = classifyDeviceError ("ALSA: Cannot open device: Device or resource busy (EBUSY)");

    CHECK (info.isBusy);
    CHECK_FALSE (info.isMissing);
    CHECK (info.userMessage.isNotEmpty());
    CHECK (info.userMessage.containsIgnoreCase ("busy"));
    CHECK (info.raw.isNotEmpty());
}

TEST_CASE ("device error: missing device is classified")
{
    const auto info = classifyDeviceError ("No such device: hw:9,0");

    CHECK (info.isMissing);
    CHECK_FALSE (info.isBusy);
    CHECK (info.userMessage.isNotEmpty());
}

TEST_CASE ("device error: unknown failure keeps the raw message")
{
    constexpr const char* raw = "Some unexpected backend failure";

    const auto info = classifyDeviceError (raw);

    CHECK_FALSE (info.isBusy);
    CHECK_FALSE (info.isMissing);
    CHECK (info.userMessage == juce::String (raw));
}

TEST_CASE ("ALSA device policy excludes plugin/routed PCMs and keeps raw hardware")
{
    // JUCE's ALSA backend reports real hardware by human-readable name, never as
    // an "hw:N,M" id. This includes the analog card itself plus the `hw:` /
    // `front:` / `surround:` PCM variants; all must be accepted (NFR-IO-4).
    CHECK_FALSE (isAlsaPluginPseudoDeviceName ("HDA Intel PCH, ALC295 Analog"));
    CHECK_FALSE (isAlsaPluginPseudoDeviceName ("USB Audio Device, USB Audio"));
    CHECK_FALSE (isAlsaPluginPseudoDeviceName ("Focusrite Scarlett 4i4 4th Gen, USB Audio"));
    CHECK_FALSE (isAlsaPluginPseudoDeviceName ("HDA Intel PCH, ALC295 Analog {hw:0,0}"));
    CHECK_FALSE (isAlsaPluginPseudoDeviceName ("HDA Intel PCH, ALC295 Analog; Front output"));
    CHECK_FALSE (isAlsaPluginPseudoDeviceName ("HDA Intel PCH, ALC295 Analog; Surround output"));
    CHECK_FALSE (isAlsaPluginPseudoDeviceName (
        "HDA Intel PCH, ALC295 Analog; Direct hardware device without any conversions"));

    // JUCE-injected plugin pseudo-devices route through PipeWire/PulseAudio and
    // must be rejected so there is no silent fallback.
    CHECK (isAlsaPluginPseudoDeviceName ("Default ALSA Input"));
    CHECK (isAlsaPluginPseudoDeviceName ("Default ALSA Output"));
    CHECK (isAlsaPluginPseudoDeviceName ("Pulseaudio input"));
    CHECK (isAlsaPluginPseudoDeviceName ("Pulseaudio output"));

    // Plugin-server bridge PCMs present on a stock Ubuntu 24.04 (PipeWire) box.
    // Before the fix these passed the denylist and could be auto-selected.
    CHECK (isAlsaPluginPseudoDeviceName ("PipeWire Sound Server"));
    CHECK (isAlsaPluginPseudoDeviceName ("JACK Audio Connection Kit"));
    CHECK (isAlsaPluginPseudoDeviceName ("PulseAudio Sound Server"));

    // Software-mixing PCMs (ALSA `dmix`/`dsnoop`): described by their role,
    // sometimes surfaced by their raw id.
    CHECK (isAlsaPluginPseudoDeviceName (
        "HDA Intel PCH, ALC295 Analog; Direct sample mixing device"));
    CHECK (isAlsaPluginPseudoDeviceName (
        "HDA Intel PCH, ALC295 Analog; Direct sample snooping device"));
    CHECK (isAlsaPluginPseudoDeviceName ("dmix"));
    CHECK (isAlsaPluginPseudoDeviceName ("dsnoop"));

   #if JUCE_LINUX
    // Raw hardware stays selectable for direct recording...
    CHECK (isAcceptableInputDeviceName ("HDA Intel PCH, ALC295 Analog"));
    CHECK (isAcceptableInputDeviceName ("USB Audio Device, USB Audio"));
    CHECK (isAcceptableInputDeviceName (
        "HDA Intel PCH, ALC295 Analog; Direct hardware device without any conversions"));

    // ...but plugin/routed PCMs are rejected from the direct auto-selection, so
    // `enforceDirectAlsaOnStartup()` can never silently pick PipeWire/JACK.
    CHECK_FALSE (isAcceptableInputDeviceName ("Default ALSA Input"));
    CHECK_FALSE (isAcceptableInputDeviceName ("Pulseaudio output"));
    CHECK_FALSE (isAcceptableInputDeviceName ("PipeWire Sound Server"));
    CHECK_FALSE (isAcceptableInputDeviceName ("JACK Audio Connection Kit"));
    CHECK_FALSE (isAcceptableInputDeviceName (
        "HDA Intel PCH, ALC295 Analog; Direct sample mixing device"));
    CHECK_FALSE (isAcceptableInputDeviceName (""));

    // The output side follows the same "no silent plugin fallback" policy.
    CHECK (isAcceptableOutputDeviceName ("HDA Intel PCH, ALC295 Analog"));
    CHECK (isAcceptableOutputDeviceName ("USB Audio Device, USB Audio"));
    CHECK_FALSE (isAcceptableOutputDeviceName ("Default ALSA Output"));
    CHECK_FALSE (isAcceptableOutputDeviceName ("Pulseaudio output"));
    CHECK_FALSE (isAcceptableOutputDeviceName ("PipeWire Sound Server"));
    CHECK_FALSE (isAcceptableOutputDeviceName (""));
   #else
    // Non-Linux backends have no plugin-fallback hazard; the policy is a no-op.
    CHECK (isAcceptableInputDeviceName ("anything on this platform"));
    CHECK (isAcceptableOutputDeviceName ("anything on this platform"));
   #endif
}

//==============================================================================
TEST_CASE ("device panel always gives the status + error labels real height")
{
    // The panel must be tall enough for a multi-line device error (FR-MON-5) AND
    // for the separate input/output device selectors.
    const auto layout = computeDevicePanelLayout ({ 0, 0, 900, devicePanelHeight });

    CHECK (layout.statusLabel.getHeight() > 0);
    CHECK (layout.errorLabel.getHeight() >= 80); // ~4-5 lines at the default font
    CHECK (layout.errorLabel.getY() >= layout.statusLabel.getBottom());
    CHECK (layout.errorLabel.getBottom() <= devicePanelHeight);

    // Regression guard: at the old 170 px height the remaining area was exhausted
    // before the labels, leaving the error label with far less room.
    const auto cramped = computeDevicePanelLayout ({ 0, 0, 900, 170 });
    CHECK (cramped.errorLabel.getHeight() < layout.errorLabel.getHeight());
}

TEST_CASE ("device panel lays out independent input and output selectors")
{
    const auto layout = computeDevicePanelLayout ({ 0, 0, 900, devicePanelHeight });

    // Both selectors exist, are real, and are stacked input-above-output in
    // separate rows (the bug was a single "Device" list).
    CHECK (layout.inputBox.getHeight() > 0);
    CHECK (layout.outputBox.getHeight() > 0);
    CHECK (layout.inputBox.getY() < layout.outputBox.getY());
    CHECK (layout.inputBox.getBottom() <= layout.outputBox.getY());

    CHECK (layout.inputLabel.getWidth() > 0);
    CHECK (layout.outputLabel.getWidth() > 0);

    // ...and the output row is above the rate/buffer row.
    CHECK (layout.outputBox.getBottom() <= layout.rateBox.getY());
}

//==============================================================================
TEST_CASE ("device selection keeps input and output independent")
{
    const juce::String macMic     = "Микрофон MacBook Pro";
    const juce::String macSpeakers = "Динамики MacBook Pro";
    const juce::String usbMic      = "fifine Microphone";

    SUBCASE ("selecting an input-only device keeps the current output")
    {
        const auto sel = resolveDeviceNames (usbMic, {}, macMic, macSpeakers);

        CHECK (sel.input == usbMic);
        // Regression: the input name must NEVER be copied into the output.
        CHECK (sel.output == macSpeakers);
        CHECK (sel.output != usbMic);
    }

    SUBCASE ("selecting an output-only device keeps the current input")
    {
        const auto sel = resolveDeviceNames ({}, "External DAC", macMic, macSpeakers);

        CHECK (sel.input == macMic);
        CHECK (sel.output == "External DAC");
    }

    SUBCASE ("selecting both sets both")
    {
        const auto sel = resolveDeviceNames (usbMic, "External DAC", macMic, macSpeakers);

        CHECK (sel.input == usbMic);
        CHECK (sel.output == "External DAC");
    }

    SUBCASE ("selecting neither keeps the current pair")
    {
        const auto sel = resolveDeviceNames ({}, {}, macMic, macSpeakers);

        CHECK (sel.input == macMic);
        CHECK (sel.output == macSpeakers);
    }

    SUBCASE ("a matching full-duplex name is still allowed on both sides")
    {
        // Bluetooth headsets expose the same name for in and out; selecting it
        // on both sides is legitimate and must not be treated as a mis-copy.
        const juce::String bt = "Bluetooth Headset";
        const auto sel = resolveDeviceNames (bt, bt, macMic, macSpeakers);

        CHECK (sel.input == bt);
        CHECK (sel.output == bt);
    }

    SUBCASE ("a stale current name is passed through unchanged")
    {
        // The resolver has no view of the enumerated device list: it is a pure
        // "empty request keeps current" pass-through. If the current input is
        // stale (unplugged / renamed), it is returned verbatim; validating it
        // against the live list is the caller's job (AudioEngine::
        // applyDeviceSetup), which leaves the working device running instead of
        // tearing it down (FR-MON-5).
        const juce::String stale = "Unplugged USB Interface";

        const auto sel = resolveDeviceNames ({}, {}, stale, macSpeakers);

        CHECK (sel.input == stale);
        CHECK (sel.output == macSpeakers);
    }
}

//==============================================================================
// FR-REC-3 (Epic 2): a track can select any input device channel and a
// mono/stereo/N layout. The pure resolver must produce the right destination
// map for arbitrary channel counts and starting channels.
TEST_CASE ("input mapping resolves arbitrary channel counts and layouts")
{
    SUBCASE ("Auto on a 1-channel device is a single centre channel (RT-5)")
    {
        const auto mono = mappedChannelsFor ({ 0, 1, InputLayout::Auto }, 1);
        REQUIRE (mono.size() == 1);
        CHECK (mono[0].deviceChannel == 0);
        CHECK (mono[0].type == juce::AudioChannelSet::centre);

        // 0 channels (no device yet) also resolves to a single mono channel.
        const auto none = mappedChannelsFor ({ 0, 1, InputLayout::Auto }, 0);
        REQUIRE (none.size() == 1);
        CHECK (none[0].deviceChannel == 0);

        const auto stereo = mappedChannelsFor ({ 0, 2, InputLayout::Auto }, 2);
        REQUIRE (stereo.size() == 2);
        CHECK (stereo[0].deviceChannel == 0);
        CHECK (stereo[1].deviceChannel == 1);
    }

    SUBCASE ("Mono picks any hardware channel as a single centre channel (RT-5)")
    {
        // The 3rd input of a 4-in interface (0-based index 2) on a mono track.
        const auto cfg = mappedChannelsFor ({ 2, 1, InputLayout::Mono }, 4);
        REQUIRE (cfg.size() == 1);
        CHECK (cfg[0].deviceChannel == 2);
        CHECK (cfg[0].type == juce::AudioChannelSet::centre);
    }

    SUBCASE ("Stereo picks any adjacent hardware pair")
    {
        const auto cfg = mappedChannelsFor ({ 2, 2, InputLayout::Stereo }, 4);
        REQUIRE (cfg.size() == 2);
        CHECK (cfg[0].deviceChannel == 2);
        CHECK (cfg[1].deviceChannel == 3);
    }

    SUBCASE ("Stereo on a 1-channel device falls back to centred mono")
    {
        const auto cfg = mappedChannelsFor ({ 0, 2, InputLayout::Stereo }, 1);
        REQUIRE (cfg.size() == 2);
        CHECK (cfg[0].deviceChannel == 0);
        CHECK (cfg[1].deviceChannel == 0);
    }

    SUBCASE ("MultiChannel maps N discrete channels (4-in acceptance path)")
    {
        const auto cfg = mappedChannelsFor ({ 0, 4, InputLayout::MultiChannel }, 4);
        REQUIRE (cfg.size() == 4);
        CHECK (cfg[0].deviceChannel == 0);
        CHECK (cfg[1].deviceChannel == 1);
        CHECK (cfg[2].deviceChannel == 2);
        CHECK (cfg[3].deviceChannel == 3);

        // N is clamped to what the device actually has from `firstChannel` on.
        const auto clamped = mappedChannelsFor ({ 1, 8, InputLayout::MultiChannel }, 4);
        CHECK (clamped.size() == 3);
    }

    SUBCASE ("an out-of-range firstChannel is clamped, never UB")
    {
        const auto cfg = mappedChannelsFor ({ 9, 1, InputLayout::Mono }, 2);
        REQUIRE (cfg.size() == 1);
        CHECK (cfg[0].deviceChannel == 1);
    }

    SUBCASE ("layout string round-trips for persistence")
    {
        for (auto layout : { InputLayout::None, InputLayout::Auto, InputLayout::Mono,
                             InputLayout::Stereo, InputLayout::MultiChannel })
            CHECK (inputLayoutFromString (inputLayoutToString (layout)) == layout);
    }
}

//==============================================================================
TEST_CASE ("a simulated busy-device error is representable and visible")
{
    // Simulate the exact error the ALSA open path surfaces when PipeWire holds the
    // device; this is what DevicePanel::setError puts in the error label.
    const auto info = classifyDeviceError ("ALSA: cannot open device: Device or resource busy (EBUSY)");

    CHECK (info.isBusy);
    CHECK (info.userMessage.isNotEmpty());

    // The message is multi-line (paragraphs) and the error label reserved at the
    // real panel height is tall enough for at least four text lines, so the whole
    // actionable message is visible rather than clipped to zero height.
    const auto lineCount = juce::StringArray::fromLines (info.userMessage).size();
    CHECK (lineCount >= 3);

    const auto layout = computeDevicePanelLayout ({ 0, 0, 900, devicePanelHeight });
    CHECK (layout.errorLabel.getHeight() >= lineCount * 16);
}

//==============================================================================
TEST_CASE ("session recovery paths are derived deterministically")
{
    const juce::File editFile ("/tmp/My Session.tracktionedit");

    CHECK (paths::tempEditFileFor (editFile) == juce::File ("/tmp/.tmp_My Session"));
    CHECK (paths::recordingsDirectoryFor (editFile) == juce::File ("/tmp/Recordings"));
    CHECK (paths::tempEditFileFor ({}) == juce::File());
}

//==============================================================================
// VU meter ballistics (Epic 2 GUI retest): rise fast to a new peak, then fall
// smoothly at a bounded dB/s. The old meters multiplied by a fixed per-frame
// factor with no dt and the mixer reset its state on every change message, so
// they flickered/jittered while the engineer changed input/master volume.
TEST_CASE ("meter ballistics rise fast and release smoothly without per-block flicker")
{
    MeterBallistics meter;
    meter.reset();

    constexpr float dt = 1.0f / 30.0f;

    // Fast attack to a steady -6 dBFS.
    for (int i = 0; i < 20; ++i)
        meter.update (-6.0f, dt);

    CHECK (meter.getDb() == doctest::Approx (-6.0f).epsilon (0.05f));
    CHECK (meter.getHoldDb() == doctest::Approx (-6.0f).epsilon (0.05f));

    // Silence: the value must be monotonic non-increasing (never jumps *up*
    // between blocks — the flicker) and each step is bounded by the release rate.
    float previous = meter.getDb();

    for (int i = 0; i < 45; ++i) // 1.5 s
    {
        meter.update (MeterBallistics::floorDb, dt);
        const auto value = meter.getDb();

        CHECK (value <= previous + 1.0e-4f);
        CHECK (previous - value <= MeterBallistics::releaseDbPerSec * dt + 1.0e-3f);

        previous = value;
    }

    // ~1.5 s at 24 dB/s => ~36 dB of fall (within the 20-40 dB/s window).
    const auto fallenDb = -6.0f - meter.getDb();
    INFO ("fallen " << fallenDb << " dB in 1.5 s");
    CHECK (fallenDb > 30.0f);
    CHECK (fallenDb < 40.0f);
}

TEST_CASE ("meter ballistics are frame-rate independent (same duration, same result)")
{
    MeterBallistics slow, fast;
    slow.reset();
    fast.reset();

    for (int i = 0; i < 30; ++i)  // 1 s at 30 Hz
        slow.update (-6.0f, 1.0f / 30.0f);

    for (int i = 0; i < 60; ++i)  // 1 s at 60 Hz
        fast.update (-6.0f, 1.0f / 60.0f);

    CHECK (slow.getDb() == doctest::Approx (fast.getDb()).epsilon (0.1f));
}

//==============================================================================
// Owner request: the input / mixer level bars must use a sensible dB scale so a
// normal mic level does not read "above half". The shared display scale is
// -60..0 dBFS, linear in dB, with 0 dBFS at full scale — so half the bar is
// exactly -30 dBFS (the old -60..+6 scale put moderate levels high and left 0
// dBFS short of the top).
TEST_CASE ("meter display scale is -60..0 dBFS with -30 dBFS at half")
{
    const auto normaliseMeterDb = [] (float db) { return MeterBallistics::normaliseMeterDb (db); };

    CHECK (normaliseMeterDb (-60.0f) == doctest::Approx (0.0f));
    CHECK (normaliseMeterDb (-30.0f) == doctest::Approx (0.5f));
    CHECK (normaliseMeterDb (0.0f)   == doctest::Approx (1.0f));

    // A typical well-set mic level (-30..-18 dBFS) sits around the middle to
    // three-quarters, never pinned at the top.
    CHECK (normaliseMeterDb (-18.0f) < 0.75f);
    CHECK (normaliseMeterDb (-18.0f) > 0.5f);

    // Out-of-range values clamp at both ends (silence -> empty, >0 dBFS -> full).
    CHECK (normaliseMeterDb (-100.0f) == doctest::Approx (0.0f));
    CHECK (normaliseMeterDb (6.0f)    == doctest::Approx (1.0f));

    // Monotonic in dB (a louder signal never draws a shorter bar).
    float previous = normaliseMeterDb (-60.0f);

    for (int db = -59; db <= 0; ++db)
    {
        const auto current = normaliseMeterDb ((float) db);
        CHECK (current >= previous);
        previous = current;
    }

    // The scale endpoints are exposed for the meters to share; faders use a
    // separate taper (see FaderTaper.h) and must not be tied to this.
    CHECK (MeterBallistics::meterFloorDb == -60.0f);
    CHECK (MeterBallistics::meterCeilDb == 0.0f);
}

//==============================================================================
// Fader taper (owner request): the level travel maps linearly to decibels,
// while the record trim is shaped by a tanh S-curve. The owner found the level
// useful range compressed into the top of a -60..+6 travel, so it was narrowed
// to -40..+6 (unity ~0.870, linear-in-dB); separately, the trim dropped away
// from +24 dB too fast, so it now holds closer to the top through a documented,
// tunable bend (FaderTaper.h). 0 dB lands where the documented map puts it, the
// mapping is exactly invertible, and the bottom of a level fader is a hard mute.
TEST_CASE ("fader taper: linear level law and a non-linear S-curve trim")
{
    using rrs::fader::level;
    using rrs::fader::inputTrim;
    using rrs::fader::inputTrimBend;

    SUBCASE ("level fader: equal position steps are equal dB steps")
    {
        const auto quarter  = level.posToDb (0.25f);
        const auto half     = level.posToDb (0.50f);
        const auto threeQtr = level.posToDb (0.75f);
        const auto top      = level.posToDb (1.00f);

        // -40 .. +6 over 46 dB of travel, so each 0.25 is 11.5 dB.
        CHECK (quarter  == doctest::Approx (-28.5f));
        CHECK (half     == doctest::Approx (-17.0f));
        CHECK (threeQtr == doctest::Approx (-5.5f));
        CHECK (top      == doctest::Approx (6.0f));

        // Equal travel steps are equal dB steps: the level taper is linear in dB.
        // (The shape was never linear in amplitude — only the range changed.)
        CHECK ((half - quarter) == doctest::Approx (threeQtr - half).epsilon (1.0e-4f));
        CHECK ((threeQtr - half) == doctest::Approx (top - threeQtr).epsilon (1.0e-4f));
    }

    SUBCASE ("record trim: an S-curve holds the gain closer to the maximum")
    {
        // Range unified with the model/device ceiling (+6 dB max, M1).
        CHECK (inputTrim.floorDb == doctest::Approx (-24.0f));
        CHECK (inputTrim.maxDb == doctest::Approx (6.0f));
        CHECK (inputTrim.posToDb (0.0f) == doctest::Approx (-24.0f));
        CHECK (inputTrim.posToDb (1.0f) == doctest::Approx (6.0f));

        // 0 dB is exactly reproducible at the law's unity position.
        CHECK (inputTrim.posToDb (inputTrim.unityPos()) == doctest::Approx (0.0f).epsilon (1.0e-4f));

        // Monotonic across the whole travel (never doubles back).
        float previous = inputTrim.posToDb (0.0f);

        for (int i = 1; i <= 100; ++i)
        {
            const auto current = inputTrim.posToDb ((float) i / 100.0f);
            CHECK (current >= previous);
            previous = current;
        }

        // The documented bend is the trim's, not the level faders'.
        CHECK (inputTrimBend > 0.0f);
        CHECK (level.bend == 0.0f);
    }

    SUBCASE ("0 dB position is documented and exactly reproducible")
    {
        // (0 - -40) / (6 - -40) = 40/46 ~= 0.870.
        CHECK (level.unityPos() == doctest::Approx (40.0f / 46.0f));
        CHECK (level.posToDb (level.unityPos()) == doctest::Approx (0.0f).epsilon (1.0e-4f));

        // The owner's reported points must no longer feel like a cliff: 0.7 is
        // a usable -7.8 dB (not the old -46.2 dB) and 0.1 is -35.4 dB.
        CHECK (level.posToDb (0.7f) == doctest::Approx (-7.8f).epsilon (1.0e-4f));
        CHECK (level.posToDb (0.1f) == doctest::Approx (-35.4f).epsilon (1.0e-4f));

        // The record trim now shares the +6 dB ceiling (M1); 0 dB is where the law
        // says it is (not a hard-coded 0.5 anymore).
        CHECK (inputTrim.posToDb (inputTrim.unityPos()) == doctest::Approx (0.0f).epsilon (1.0e-4f));
        CHECK (inputTrim.posToDb (0.0f) == doctest::Approx (-24.0f));
        CHECK (inputTrim.posToDb (1.0f) == doctest::Approx (6.0f));
    }

    SUBCASE ("dB -> position is the inverse of position -> dB")
    {
        for (const float p : { 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1.0f })
        {
            const auto db = level.posToDb (p);
            CHECK (level.dbToPos (db) == doctest::Approx (p).epsilon (1.0e-4f));

            const auto trimDb = inputTrim.posToDb (p);
            CHECK (inputTrim.dbToPos (trimDb) == doctest::Approx (p).epsilon (1.0e-4f));
        }
    }

    SUBCASE ("level fader bottoms out to a mute detent; the trim does not")
    {
        const auto mute = level.posToDb (0.0f);
        CHECK (std::isinf (mute));
        CHECK (mute < 0.0f);

        // Anything at/below the floor (including -inf) reads as the bottom and
        // is reported as silent, so a mute state round-trips through the UI.
        CHECK (level.dbToPos (mute) == doctest::Approx (0.0f));
        CHECK (level.dbToPos (-100.0f) == doctest::Approx (0.0f));
        CHECK (level.isSilentDb (mute));
        CHECK (level.isSilentDb (-100.0f));
        CHECK_FALSE (level.isSilentDb (-39.0f));   // just above the -40 dB floor
        CHECK_FALSE (level.isSilentDb (0.0f));

        // The record trim is a gain control, never a mute.
        CHECK_FALSE (inputTrim.isSilentDb (inputTrim.posToDb (0.0f)));
        CHECK_FALSE (std::isinf (inputTrim.posToDb (0.0f)));
    }

    SUBCASE ("out-of-range input is clamped, never UB")
    {
        CHECK (level.posToDb (-1.0f) < 0.0f);           // clamps to p=0 -> mute
        CHECK (level.posToDb (5.0f) == doctest::Approx (6.0f));
        CHECK (level.dbToPos (-1000.0f) == doctest::Approx (0.0f));
        CHECK (level.dbToPos (1000.0f) == doctest::Approx (1.0f));
    }
}

//==============================================================================
// BUG A (owner report): on the input channel strips the level readout was drawn
// at the top of the fader travel, so the thumb covered it once the fader was
// raised. The strip must reserve a dedicated readout row above the travel; the
// thumb at the top of its throw must never intersect that row — at any window
// size.
TEST_CASE ("mixer strip reserves a level-readout row the fader thumb can never cover (BUG A)")
{
    using namespace rrs::mixer_layout;

    // `inner` is the strip column left between the control rows and the top of
    // the strip. Cover the real minimum-window strip (short) through a tall one.
    for (const int innerHeight : { 40, 56, 72, 86, 120, 200 })
    {
        juce::Rectangle<int> inner (10, 100, 80, innerHeight);
        juce::Rectangle<int> levelRow, travel;
        splitLevelAndFader (inner, levelRow, travel);

        INFO ("inner height " << innerHeight);
        REQUIRE (levelRow.getHeight() == levelReadoutHeight);
        REQUIRE_FALSE (levelRow.isEmpty());
        REQUIRE_FALSE (travel.isEmpty());

        // The readout sits strictly above the travel and is tall enough for the
        // 10 pt mono readout.
        CHECK (travel.getY() >= levelRow.getBottom());
        CHECK (levelRow.getHeight() >= 12);

        // No fader position — including the top (1.0) and out-of-range values —
        // may place the 18x6 thumb inside the readout row.
        for (const float t : { -1.0f, 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 2.0f })
        {
            const auto thumbY = faderThumbY (travel, t);
            const juce::Rectangle<float> thumb ((float) travel.getCentreX() - 9.0f, thumbY - 3.0f,
                                                18.0f, 6.0f);

            INFO ("taper pos " << t << " thumb " << thumb.toString());
            CHECK_FALSE (thumb.toNearestInt().intersects (levelRow));

            // The thumb also stays inside the fader travel itself (never spills
            // into the pan row below or the readout above).
            CHECK (thumb.getY() >= (float) travel.getY());
            CHECK (thumb.getBottom() <= (float) travel.getBottom());
        }
    }
}

//==============================================================================
// FR-ED-5: offline time-stretch / pitch-shift through the pinned MIT library.
// These tests prove the acceptance measurement directly on the DSP: the length
// changes to the requested target, the audio is still there (not silence), the
// pitch is preserved by a pure time-stretch, and an independent pitch-shift
// moves it.
namespace
{
    juce::AudioBuffer<float> makeSine (int numChannels, int numSamples,
                                       double sampleRate, double frequency,
                                       float amplitude = 0.5f)
    {
        juce::AudioBuffer<float> buffer (numChannels, numSamples);

        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i,
                                  amplitude * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                                * frequency * (double) i / sampleRate));

        return buffer;
    }

    float bufferRms (const juce::AudioBuffer<float>& buffer)
    {
        return buffer.getRMSLevel (0, 0, buffer.getNumSamples());
    }

    /** Rough dominant frequency from zero crossings on channel 0, measured over
        the middle 80% (edges carry transform ramps). */
    double estimateFrequency (const juce::AudioBuffer<float>& buffer, double sampleRate)
    {
        const auto n = buffer.getNumSamples();
        const auto start = n / 10;
        const auto end = n - n / 10;

        if (end <= start + 1)
            return 0.0;

        int crossings = 0;

        for (int i = start + 1; i < end; ++i)
        {
            const auto a = buffer.getSample (0, i - 1);
            const auto b = buffer.getSample (0, i);

            if ((a <= 0.0f && b > 0.0f) || (a >= 0.0f && b < 0.0f))
                ++crossings;
        }

        const auto seconds = (double) (end - start) / sampleRate;
        return (double) crossings / 2.0 / seconds;
    }
}

TEST_CASE ("time-stretch changes duration while preserving the signal (FR-ED-5)")
{
    constexpr double sampleRate = 48000.0;
    constexpr double frequency = 440.0;
    constexpr int inputLength = 48000; // 1.0 s

    const auto input = makeSine (2, inputLength, sampleRate, frequency, 0.5f);

    SUBCASE ("2x stretch to an exact target duration")
    {
        const auto result = TimeStretch::stretchToDuration (input, sampleRate, 2.0);

        REQUIRE (result.ok);
        CHECK (result.error.isEmpty());
        CHECK (result.sampleRate == doctest::Approx (sampleRate));
        CHECK (result.audio.getNumSamples() == 96000);
        CHECK (result.getDurationSeconds() == doctest::Approx (2.0).epsilon (1.0e-6));

        // The audio survived: RMS is in the right ballpark and the tone is not
        // doubled/halved in frequency (a pure time-stretch keeps pitch).
        const auto rms = bufferRms (result.audio);
        INFO ("stretched RMS = " << rms);
        CHECK (rms > 0.25f);
        CHECK (rms < 0.7f);

        const auto measured = estimateFrequency (result.audio, sampleRate);
        INFO ("measured frequency = " << measured);
        CHECK (measured == doctest::Approx (frequency).epsilon (0.05));
    }

    SUBCASE ("0.5x compress to an exact target duration")
    {
        const auto result = TimeStretch::stretchToDuration (input, sampleRate, 0.5);

        REQUIRE (result.ok);
        CHECK (result.audio.getNumSamples() == 24000);
        CHECK (result.getDurationSeconds() == doctest::Approx (0.5).epsilon (1.0e-6));
        CHECK (bufferRms (result.audio) > 0.25f);
    }

    SUBCASE ("pitch-shift is independent of duration")
    {
        // +12 semitones with a 1.0x time factor: same length, double the pitch.
        const auto result = TimeStretch::process (input, sampleRate, 1.0, 12.0);

        REQUIRE (result.ok);
        CHECK (result.audio.getNumSamples() == inputLength);

        const auto measured = estimateFrequency (result.audio, sampleRate);
        INFO ("pitch-shifted frequency = " << measured);
        CHECK (measured == doctest::Approx (2.0 * frequency).epsilon (0.05));
    }
}

TEST_CASE ("time-stretch rejects invalid requests instead of producing garbage")
{
    const auto input = makeSine (2, 4800, 48000.0, 440.0);

    CHECK_FALSE (TimeStretch::process (input, 48000.0, 0.0).ok);
    CHECK_FALSE (TimeStretch::process (input, 48000.0, -1.0).ok);
    CHECK_FALSE (TimeStretch::process (input, 48000.0, 100.0).ok); // far outside bounds
    CHECK_FALSE (TimeStretch::stretchToDuration (input, 48000.0, 0.0).ok);
    CHECK_FALSE (TimeStretch::stretchToDuration ({}, 48000.0, 1.0).ok);

    // A valid request still succeeds.
    CHECK (TimeStretch::process (input, 48000.0, 1.0).ok);
}

// BLOCKER 1 regression (revealed under ASan). Signalsmith's default preset uses
// a ~0.12 s window, so its output latency is ~2880 samples at 48 kHz. A clip
// shorter than that used to write the latency fold past the end of the padded
// output buffer (heap-buffer-overflow, silent in Release). The call must stay
// memory-safe and return exactly the requested length.
TEST_CASE ("time-stretch is safe for a clip shorter than the transform's latency (ASan regression)")
{
    constexpr double sampleRate = 48000.0;
    constexpr int shortLength = 512; // << output latency (~2880 @ 48 kHz)

    const auto input = makeSine (2, shortLength, sampleRate, 440.0, 0.5f);
    const auto result = TimeStretch::process (input, sampleRate, 1.0);

    REQUIRE (result.ok);
    CHECK (result.error.isEmpty());
    CHECK (result.audio.getNumSamples() == shortLength);

    bool allFinite = true;

    for (int ch = 0; ch < result.audio.getNumChannels() && allFinite; ++ch)
        for (int i = 0; i < result.audio.getNumSamples(); ++i)
            if (! std::isfinite (result.audio.getSample (ch, i)))
            {
                allFinite = false;
                break;
            }

    CHECK (allFinite);
}

//==============================================================================
TEST_CASE ("24-bit WAV export round-trips with the correct format")
{
    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("raw-radio-studio-tests");
    directory.createDirectory();

    auto file = directory.getChildFile ("export24.wav");
    file.deleteFile();

    constexpr double sampleRate = 48000.0;
    constexpr int numChannels = 2;
    constexpr int numSamples = 512;
    constexpr int expectedBitDepth = 24; // FR-EXP-1 / NFR-A-1

    juce::AudioBuffer<float> source (numChannels, numSamples);

    for (int ch = 0; ch < numChannels; ++ch)
        for (int i = 0; i < numSamples; ++i)
            source.setSample (ch, i, 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi
                                                      * (float) i * ((float) (ch + 1) / 64.0f)));

    juce::WavAudioFormat wav;

    {
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

        auto writer = wav.createWriterFor (stream,
                                           juce::AudioFormatWriterOptions{}
                                               .withSampleRate (sampleRate)
                                               .withNumChannels (numChannels)
                                               .withBitsPerSample (expectedBitDepth));

        REQUIRE (writer != nullptr);
        CHECK (writer->writeFromAudioSampleBuffer (source, 0, numSamples));
    }

    REQUIRE (file.existsAsFile());

    std::unique_ptr<juce::AudioFormatReader> reader (
        wav.createReaderFor (new juce::FileInputStream (file), true));

    REQUIRE (reader != nullptr);
    CHECK (reader->bitsPerSample == expectedBitDepth);
    CHECK (reader->numChannels == (unsigned int) numChannels);
    CHECK (reader->sampleRate == doctest::Approx (sampleRate));
    CHECK (reader->lengthInSamples == numSamples);

    juce::AudioBuffer<float> readBack (numChannels, numSamples);
    REQUIRE (reader->read (&readBack, 0, numSamples, 0, true, true));

    // 24-bit quantisation is much finer than 1e-3; the file must play back
    // identically for all practical purposes.
    for (int ch = 0; ch < numChannels; ++ch)
        for (int i = 0; i < numSamples; ++i)
            CHECK (readBack.getSample (ch, i) == doctest::Approx (source.getSample (ch, i)).epsilon (1.0e-3f));

    file.deleteFile();
}

//==============================================================================
// FR-MIX-6: the user-preset store maps a plugin to a stable, filesystem-safe
// folder key, validates names, and round-trips a state blob (save/list/load/
// delete). Pure filesystem logic — no engine.
TEST_CASE ("plugin presets store round-trips state and rejects unsafe names (FR-MIX-6)")
{
    const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("raw-radio-studio-preset-test");
    root.deleteRecursively();

    PluginPresets presets (root);
    CHECK (presets.getRootDirectory() == root);

    // A key is stable and safe (never contains a path separator).
    const auto key = PluginPresets::keyFor ("My/Fancy Plugin!", "VST3", "/p/plugin.vst3");
    CHECK (key.isNotEmpty());
    CHECK_FALSE (key.containsChar ('/'));
    CHECK_FALSE (key.containsChar ('\\'));
    CHECK (key == PluginPresets::keyFor ("My/Fancy Plugin!", "VST3", "/p/plugin.vst3"));
    CHECK (key != PluginPresets::keyFor ("Other Plugin", "VST3", "/p/plugin.vst3"));

    // Name validation.
    CHECK (PluginPresets::isValidPresetName ("Warm 80s"));
    CHECK_FALSE (PluginPresets::isValidPresetName (""));
    CHECK_FALSE (PluginPresets::isValidPresetName ("   "));
    CHECK_FALSE (PluginPresets::isValidPresetName ("a/b"));
    CHECK_FALSE (PluginPresets::isValidPresetName ("a\\b"));

    // Windows-reserved punctuation must be rejected too (the file store would
    // otherwise fail to write such a name on Windows).
    for (auto* bad : { "a*b", "a?b", "a\"b", "a<b", "a>b", "a|b", "a:b" })
        CHECK_FALSE (PluginPresets::isValidPresetName (bad));

    // Round-trip a state blob.
    const char payload[] = "preset-state-bytes";
    juce::MemoryBlock state;
    state.append (payload, sizeof (payload));

    CHECK (presets.savePreset (key, "Warm 80s", state));
    CHECK (presets.listPresets (key).contains ("Warm 80s"));

    juce::MemoryBlock loaded;
    CHECK (presets.loadPreset (key, "Warm 80s", loaded));
    CHECK (loaded.getSize() == state.getSize());
    CHECK (std::memcmp (loaded.getData(), state.getData(), state.getSize()) == 0);

    // Unknown preset / unsafe save fail cleanly.
    CHECK_FALSE (presets.loadPreset (key, "nope", loaded));
    CHECK_FALSE (presets.savePreset (key, "bad/name", state));

    CHECK (presets.deletePreset (key, "Warm 80s"));
    CHECK_FALSE (presets.listPresets (key).contains ("Warm 80s"));

    root.deleteRecursively();
}

//==============================================================================
// Last-used file-dialog directory store: the path under test is the one the UI
// depends on — the remembered directory is returned as the chooser default and
// updated after a choice, per operation kind, with a fallback when nothing is
// remembered (or the remembered folder no longer exists). Pure logic against an
// in-memory storage, so no dialog is involved.
namespace
{
    class FakeDirectoryStorage final : public LastDirectoryStore::Storage
    {
    public:
        juce::String getValue (const juce::String& key) const override
        {
            return values.getValue (key, {});
        }

        void setValue (const juce::String& key, const juce::String& value) override
        {
            values.set (key, value);
        }

        void save() override { ++saveCount; }

        juce::StringPairArray values;
        int saveCount = 0;
    };
}

TEST_CASE ("last-used file-dialog directory is remembered per operation (UI)")
{
    FakeDirectoryStorage storage;
    LastDirectoryStore store (storage);

    const auto tempRoot = juce::File::getSpecialLocation (juce::File::tempDirectory);
    const auto projects = tempRoot.getChildFile ("rrs-lastdir-projects");
    const auto exports  = tempRoot.getChildFile ("rrs-lastdir-exports");
    projects.createDirectory();
    exports.createDirectory();

    // Nothing remembered yet: the caller's fallback is used.
    CHECK (store.getDirectory (LastDirectoryStore::Kind::projects, projects) == projects);

    // A file choice remembers its parent directory, under the projects key.
    const auto projectFile = projects.getChildFile ("Song.tracktionedit");
    store.rememberFile (LastDirectoryStore::Kind::projects, projectFile);
    CHECK (storage.values.getValue (LastDirectoryStore::keyFor (LastDirectoryStore::Kind::projects), {})
           == projects.getFullPathName());
    CHECK (storage.saveCount == 1);

    // Operations are independent: another kind still falls back.
    CHECK (store.getDirectory (LastDirectoryStore::Kind::exportFile, exports) == exports);

    // The remembered directory wins over the fallback on the next chooser.
    CHECK (store.getDirectory (LastDirectoryStore::Kind::projects, exports) == projects);

    // A folder chooser (stems) records the directory directly.
    store.rememberDirectory (LastDirectoryStore::Kind::exportStems, exports);
    CHECK (store.getDirectory (LastDirectoryStore::Kind::exportStems, projects) == exports);

    // A stale remembered directory (deleted since) falls back rather than
    // opening a chooser at a missing path.
    projects.deleteRecursively();
    CHECK (store.getDirectory (LastDirectoryStore::Kind::projects, exports) == exports);

    // An empty file (dialog cancelled) is ignored: no write, no save.
    const auto savesBefore = storage.saveCount;
    store.rememberFile (LastDirectoryStore::Kind::projects, juce::File());
    CHECK (storage.saveCount == savesBefore);

    exports.deleteRecursively();
}

//==============================================================================
// Clip-edge snapping (Epic 4 UX). The core is a pure function so the exact
// behaviour the arrangement relies on — nearest edge within threshold, ties to
// the smaller time, non-positive threshold disables — is pinned here without a
// window, a mouse or an Edit.
TEST_CASE ("clip edge snapping picks the nearest boundary within the threshold")
{
    const std::vector<double> edges { 3.0, 5.0, 10.0 };

    // Genuinely near 5 -> snaps to it.
    {
        const auto r = clipsnap::snapTimeToEdges (4.8, edges, 0.5);
        CHECK (r.snapped);
        CHECK (r.time == doctest::Approx (5.0));
    }

    // Nearest of two in-range edges wins (4.2 is 0.8 from 5.0, 1.2 from 3.0 but
    // with a 1.5 threshold both are in range).
    {
        const auto r = clipsnap::snapTimeToEdges (4.2, edges, 1.5);
        CHECK (r.snapped);
        CHECK (r.time == doctest::Approx (5.0));
    }

    // Outside every threshold: unchanged and flagged as not snapped.
    {
        const auto r = clipsnap::snapTimeToEdges (7.0, edges, 0.5);
        CHECK_FALSE (r.snapped);
        CHECK (r.time == doctest::Approx (7.0));
    }

    // Exactly on the threshold edge is inclusive.
    {
        const auto r = clipsnap::snapTimeToEdges (3.5, edges, 0.5);
        CHECK (r.snapped);
        CHECK (r.time == doctest::Approx (3.0));
    }

    // A non-positive threshold disables snapping.
    CHECK_FALSE (clipsnap::snapTimeToEdges (4.9, edges, 0.0).snapped);
    CHECK_FALSE (clipsnap::snapTimeToEdges (4.9, edges, -1.0).snapped);

    // No edges: candidate is returned unchanged.
    {
        const auto r = clipsnap::snapTimeToEdges (4.9, {}, 1.0);
        CHECK_FALSE (r.snapped);
        CHECK (r.time == doctest::Approx (4.9));
    }

    // Exact tie between 3.25 and 3.75 (both 0.25 from 3.5) resolves to the
    // smaller time, independent of the order the edges were collected in.
    CHECK (clipsnap::snapTimeToEdges (3.5, { 3.75, 3.25 }, 1.0).time == doctest::Approx (3.25));
    CHECK (clipsnap::snapTimeToEdges (3.5, { 3.25, 3.75 }, 1.0).time == doctest::Approx (3.25));

    // Deterministic repeat.
    const auto a = clipsnap::snapTimeToEdges (2.9, edges, 0.5);
    const auto b = clipsnap::snapTimeToEdges (2.9, edges, 0.5);
    CHECK (a.time == doctest::Approx (b.time));
    CHECK (a.snapped == b.snapped);
}

//==============================================================================
// Epic 8 phase 4 (E8-4.2): seconds-grid snap is pure, O(1), off by default, with
// deterministic tie-breaks and an edge-wins rule; the hairline grid is hidden
// below the readable spacing.
TEST_CASE ("clip snap: grid is off by default and steps are validated")
{
    using namespace rrs::timesnap;

    CHECK_FALSE (defaultEnabled);
    CHECK (defaultSeconds == doctest::Approx (0.25));

    // Off means the effective step is 0; edge snapping stays untouched.
    CHECK (stepForSetting (false, 0.25) == 0.0);
    CHECK (stepForSetting (true, 0.25) == doctest::Approx (0.25));
    CHECK (stepForSetting (true, 0.1) == doctest::Approx (0.1));
    CHECK (stepForSetting (true, 1.0) == doctest::Approx (1.0));

    // An invalid step falls back to the default.
    CHECK (stepForSetting (true, 0.5) == doctest::Approx (0.25));
    CHECK (stepForSetting (true, 0.0) == doctest::Approx (0.25));
    CHECK (stepForSetting (true, -1.0) == doctest::Approx (0.25));

    // Persisted text: only 0.1 / 0.25 / 1; missing/garbled/"off" -> default 0.25.
    CHECK (stepFromSetting ("0.1") == doctest::Approx (0.1));
    CHECK (stepFromSetting ("0.25") == doctest::Approx (0.25));
    CHECK (stepFromSetting ("1") == doctest::Approx (1.0));
    CHECK (stepFromSetting ("") == doctest::Approx (0.25));
    CHECK (stepFromSetting ("off") == doctest::Approx (0.25));
    CHECK (stepFromSetting ("0.5") == doctest::Approx (0.25));
    CHECK (stepFromSetting ("garbage") == doctest::Approx (0.25));
    CHECK (juce::String (stepSettingName (0.1)) == "0.1");
    CHECK (juce::String (stepSettingName (0.25)) == "0.25");
    CHECK (juce::String (stepSettingName (1.0)) == "1");

    // Grid off: the combined snap leaves the candidate alone when no edge is near.
    const auto off = snapTime (1.37, 0.0, {}, 0.1);
    CHECK_FALSE (off.snapped);
    CHECK (off.time == doctest::Approx (1.37));

    // ... but edges still pull (edge snap is always on, grid or not).
    const auto edgeOnly = snapTime (1.88, 0.0, { 1.9 }, 0.1);
    CHECK (edgeOnly.snapped);
    CHECK (edgeOnly.edge);
    CHECK (edgeOnly.time == doctest::Approx (1.9));
}

TEST_CASE ("clip snap: 0.25 s snaps to nearest with deterministic ties")
{
    using namespace rrs::timesnap;

    CHECK (nearestGrid (0.0, 0.25) == doctest::Approx (0.0));
    CHECK (nearestGrid (1.06, 0.25) == doctest::Approx (1.0));
    CHECK (nearestGrid (1.2, 0.25) == doctest::Approx (1.25));
    CHECK (nearestGrid (2.6, 0.25) == doctest::Approx (2.5));
    CHECK (nearestGrid (3.9, 0.25) == doctest::Approx (4.0));

    // Exact half-way rounds UP (to the later line), in both positions.
    CHECK (nearestGrid (1.125, 0.25) == doctest::Approx (1.25));
    CHECK (nearestGrid (1.375, 0.25) == doctest::Approx (1.5));
    CHECK (nearestGrid (0.125, 0.25) == doctest::Approx (0.25));
    CHECK (nearestGrid (0.625, 0.25) == doctest::Approx (0.75));

    // 0.1 s and 1 s steps (O(1): no iteration over the session length).
    CHECK (nearestGrid (0.36, 0.1) == doctest::Approx (0.4));
    CHECK (nearestGrid (0.04, 0.1) == doctest::Approx (0.0));
    CHECK (nearestGrid (2.6, 1.0) == doctest::Approx (3.0));
    CHECK (nearestGrid (2.4, 1.0) == doctest::Approx (2.0));

    // The grid applies to a move/trim candidate through `snapTime` too.
    const auto gridOnly = snapTime (1.37, 0.25, {}, 0.05);
    CHECK (gridOnly.snapped);
    CHECK_FALSE (gridOnly.edge);
    CHECK (gridOnly.time == doctest::Approx (1.25));

    // Non-finite / non-positive inputs are safe.
    CHECK (nearestGrid (1.0, 0.0) == doctest::Approx (1.0));
    CHECK (nearestGrid (1.0, -0.25) == doctest::Approx (1.0));
}

TEST_CASE ("clip snap: edge wins when closer than grid")
{
    using namespace rrs::timesnap;

    // Candidate 1.97: grid 0.25 -> 2.0 (0.03 away); edge 1.99 is closer (0.02).
    const auto edgeWins = snapTime (1.97, 0.25, { 1.99 }, 0.1);
    CHECK (edgeWins.snapped);
    CHECK (edgeWins.edge);
    CHECK (edgeWins.time == doctest::Approx (1.99));

    // Same candidate, the grid is closer than the edge -> the grid wins.
    const auto gridWins = snapTime (1.97, 0.25, { 2.07 }, 0.2);
    CHECK (gridWins.snapped);
    CHECK_FALSE (gridWins.edge);
    CHECK (gridWins.time == doctest::Approx (2.0));

    // Equal distance: the edge wins deterministically (and keeps the historic
    // "smaller time wins" edge tie-break inside edges).
    const auto tie = snapTime (1.95, 0.25, { 1.90 }, 0.2);
    CHECK (tie.edge);
    CHECK (tie.time == doctest::Approx (1.90));

    // An edge outside the threshold is ignored even with the grid on.
    const auto farEdge = snapTime (1.30, 0.25, { 1.35 }, 0.02);
    CHECK_FALSE (farEdge.edge);
    CHECK (farEdge.time == doctest::Approx (1.25));

    // Edge snap works with the grid off (always on).
    const auto noGrid = snapTime (1.33, 0.0, { 1.35 }, 0.05);
    CHECK (noGrid.edge);
    CHECK (noGrid.time == doctest::Approx (1.35));
}

TEST_CASE ("clip snap: hairlines hidden below readable spacing")
{
    using namespace rrs::timesnap;

    // 0.25 s at 24 px/s = 6 px between lines -> readable (at the threshold).
    CHECK (hairlinesReadable (24.0, 0.25));
    CHECK (hairlinesReadable (24.0, 0.25, 6.0));
    // Below the threshold (5.75 px) -> hidden.
    CHECK_FALSE (hairlinesReadable (23.0, 0.25));
    // 0.1 s needs >= 60 px/s; 1 s needs >= 6 px/s.
    CHECK_FALSE (hairlinesReadable (59.0, 0.1));
    CHECK (hairlinesReadable (60.0, 0.1));
    CHECK (hairlinesReadable (6.0, 1.0));
    CHECK_FALSE (hairlinesReadable (5.0, 1.0));
    // Degenerate inputs never show a grid.
    CHECK_FALSE (hairlinesReadable (100.0, 0.0));
    CHECK_FALSE (hairlinesReadable (0.0, 0.25));
    CHECK_FALSE (hairlinesReadable (-10.0, 0.25));
}

//==============================================================================
// Epic 8 phase 4 (E8-4.3): ruler controls geometry + RU chip/tooltip budgets.
TEST_CASE ("timeline ruler: zoom buttons and snap chip fit inside the ruler")
{
    using namespace rrs::ruler_controls;

    const juce::Rectangle<int> bounds { 0, 0, 628, 28 };
    const auto l = layout (bounds);
    REQUIRE (l.valid);
    CHECK (bounds.contains (l.zoomOut));
    CHECK (bounds.contains (l.fit));
    CHECK (bounds.contains (l.zoomIn));
    CHECK (bounds.contains (l.snap));
    CHECK (l.zoomIn.getRight() == bounds.getRight() - rightInset);
    CHECK (l.snap.getRight() < l.zoomOut.getX());
    CHECK (l.zoomOut.getRight() < l.fit.getX());
    CHECK (l.fit.getRight() < l.zoomIn.getX());
    CHECK (l.zoomOut.getHeight() == buttonHeight);
    CHECK (l.zoomIn.getCentreY() == bounds.getCentreY());

    CHECK (hitTest (l, l.zoomOut.getCentre()) == Part::zoomOut);
    CHECK (hitTest (l, l.fit.getCentre()) == Part::fit);
    CHECK (hitTest (l, l.zoomIn.getCentre()) == Part::zoomIn);
    CHECK (hitTest (l, l.snap.getCentre()) == Part::snap);
    CHECK (hitTest (l, { 10, 4 }) == Part::none);
    CHECK (clusterBounds (l).contains (l.zoomOut));
    CHECK (clusterBounds (l).contains (l.snap));

    // Narrow ruler: the zoom cluster still fits, the snap chip is omitted.
    const auto narrow = layout ({ 0, 0, 104, 28 });
    CHECK (narrow.valid);
    CHECK (narrow.snap.isEmpty());
    CHECK (hitTest (narrow, narrow.zoomIn.getCentre()) == Part::zoomIn);
    CHECK_FALSE (layout ({ 0, 0, 90, 28 }).valid);

}

//==============================================================================
// Uniform track-lane geometry (owner bug fix). Two things had to line up:
//   * every lane shares one height (the first lane used to get a fixed 46 px and
//     later lanes were squeezed into the leftover space), and
//   * every clip FILLS its lane (the clip band used to be the lane minus a
//     reserved 20 px name row, so in the default 38 px lane an imported clip
//     collapsed to the 8 px floor while the armed input lane's background filled
//     the lane — a tall block next to a thin strip). The name is now an overlay
//     drawn on top of the clip, so input and imported clips are the same height.
TEST_CASE ("track lanes share one uniform height with clips filling them")
{
    using namespace rrs::track_lane;

    // A roomy arrangement: every lane gets the full 72 px DAW default.
    {
        const auto rects = computeLaneRects ({ 0, 0, 900, 600 }, 3);
        REQUIRE (rects.size() == 3);

        for (const auto& r : rects)
            CHECK (r.getHeight() == preferredHeight);

        // Stacked top-to-bottom, no overlap, inside the area.
        CHECK (rects[0].getY() < rects[1].getY());
        CHECK (rects[1].getY() < rects[2].getY());
        CHECK (rects[0].getBottom() == rects[1].getY());
        CHECK (rects[2].getBottom() <= 600);
    }

    // The exact input-vs-import regression: whatever the track count, the input
    // lane and the imported lane are the same height.
    {
        const auto rects = computeLaneRects ({ 0, 0, 900, 222 }, 3);
        REQUIRE (rects.size() == 3);
        CHECK (rects[0].getHeight() == rects[1].getHeight());
        CHECK (rects[1].getHeight() == rects[2].getHeight());
    }

    // A cramped arrangement no longer compresses lanes below the floor (Epic 8
    // phase 1a): every lane keeps the 56 px minimum and the stack overflows, so
    // the arrangement scrolls instead of squeezing lanes to 1–3 px.
    {
        const auto rects = computeLaneRects ({ 0, 0, 900, 120 }, 4);
        REQUIRE (rects.size() == 4);

        for (const auto& r : rects)
            CHECK (r.getHeight() == minHeight);

        const auto laneHeight = uniformLaneHeight (120, 4);
        CHECK (laneHeight == minHeight);
        CHECK (needsScroll (120, 4, laneHeight));
        CHECK (laneStackHeight (4, laneHeight) > 120);
    }

    // Degenerate inputs are handled without producing lanes.
    CHECK (computeLaneRects ({ 0, 0, 900, 300 }, 0).empty());
    CHECK (computeLaneRects ({ 0, 0, 0, 0 }, 3).empty());

    // The shared height is capped at the preferred DAW default and floored at the
    // scroll minimum (never the old 1 px squeeze).
    CHECK (uniformLaneHeight (10000, 1) == preferredHeight);
    CHECK (uniformLaneHeight (0, 3) == minHeight);

    // The clip fills its lane (uniform `clipInset` all round) and the name row is
    // an overlay INSIDE the clip band, not a reserved strip that would squeeze a
    // cramped clip down to a thin sliver.
    for (const int laneHeight : { preferredHeight, 50, 30, 18 })
    {
        juce::Rectangle<int> nameRow, clipBand;
        splitLane ({ 0, 0, 900, laneHeight }, nameRow, clipBand);

        CHECK (clipBand.getHeight() == laneHeight - 2 * clipInset);
        CHECK (clipBand.getY() == clipInset);
        CHECK (clipBand.getBottom() == laneHeight - clipInset);
        CHECK (nameRow.getY() >= clipBand.getY());
        CHECK (nameRow.getBottom() <= clipBand.getBottom());
    }
}

//==============================================================================
// Epic 8 phase 1a: lane-height presets (56/72/96, floor 56) and the vertical
// scroll model (offset clamp + the y->lane mapping that paint()/hit-tests share).
TEST_CASE ("lane-height presets and vertical scroll geometry (Epic 8 phase 1a)")
{
    using namespace rrs::track_lane;

    // Presets: compact 56 / normal 72 / large 96. Compact is 56, NOT 40 (R-A).
    CHECK (presetHeight (0) == 56);
    CHECK (presetHeight (1) == 72);
    CHECK (presetHeight (2) == 96);
    CHECK (presetCompact == minHeight);
    CHECK (isValidPreset (0));
    CHECK (isValidPreset (2));
    CHECK_FALSE (isValidPreset (3));
    CHECK_FALSE (isValidPreset (-1));

    // A non-normal preset overrides the auto height even in a short area.
    CHECK (uniformLaneHeight (200, 8, 2) == presetLarge);
    CHECK (uniformLaneHeight (200, 8, 0) == presetCompact);

    // Roomy -> full 72; many tracks in a short window -> the 56 floor, then scroll.
    CHECK (uniformLaneHeight (600, 3) == preferredHeight);
    CHECK (uniformLaneHeight (120, 8) == minHeight);

    // Content height + scroll clamping: 0 when it fits, else content - viewport.
    {
        const int laneH = uniformLaneHeight (300, 8);
        const int content = laneStackHeight (8, laneH);

        CHECK (laneH == minHeight);
        CHECK (content == 2 * vMargin + 8 * laneH);
        CHECK (maxScrollOffset (300, 8, laneH) == content - 300);
        CHECK (clampScrollOffset (-5, 300, 8, laneH) == 0);
        CHECK (clampScrollOffset (100000, 300, 8, laneH) == content - 300);
        CHECK_FALSE (needsScroll (10000, 8, preferredHeight));
        CHECK (needsScroll (300, 8, laneH));
    }

    // computeLaneRects applies the scroll offset; laneIndexAtY is its exact
    // inverse for every drawn lane, at any offset (this is what keeps the drawn
    // clip and its click hit-test in agreement).
    {
        const juce::Rectangle<int> area { 0, 0, 900, 300 };
        const int laneH = uniformLaneHeight (area.getHeight(), 8);
        const int maxOff = maxScrollOffset (area.getHeight(), 8, laneH);

        REQUIRE (laneH == minHeight);
        REQUIRE (maxOff > 0);

        for (const int offset : { 0, maxOff / 2, maxOff })
        {
            const auto rects = computeLaneRects (area, 8, offset);
            REQUIRE (rects.size() == 8);

            for (int i = 0; i < 8; ++i)
            {
                CHECK (rects[(size_t) i].getHeight() == laneH);
                const int yInArea = rects[(size_t) i].getCentreY() - area.getY();
                CHECK (laneIndexAtY (yInArea, 8, laneH, offset) == i);
            }
        }

        // The scrolled stack moves up by the offset.
        const auto atTop = computeLaneRects (area, 8, 0);
        const auto scrolled = computeLaneRects (area, 8, 40);
        CHECK (scrolled[0].getY() == atTop[0].getY() - 40);
    }

    // Visible range: from the top the first lane is visible; mid-scroll a later
    // lane becomes the first visible and the earlier lanes drop out.
    {
        const auto top = visibleLaneRange (300, 8, minHeight, 0);
        CHECK (top.first == 0);
        CHECK (top.second > 0);

        const auto mid = visibleLaneRange (300, 8, minHeight, 240);
        CHECK (mid.first > 0);
        CHECK (mid.second > mid.first);
    }

    // Degenerate inputs never crash.
    CHECK (computeLaneRects ({ 0, 0, 900, 300 }, 8, -10).size() == 8);
    CHECK (visibleLaneRange (0, 8, minHeight, 0).first == 0);
    CHECK (visibleLaneRange (0, 8, minHeight, 0).second == 0);
    CHECK (laneIndexAtY (0, 0, minHeight, 0) == -1);
}

//==============================================================================
// Epic 8 phase 1a: sidebar width clamps, section bitmask round-trip and the
// window-width-dependent effective maximum (so the transport row is never
// clipped at the 1100 px minimum window).
TEST_CASE ("sidebar geometry and section-state codec (Epic 8 phase 1a)")
{
    using namespace rrs::sidebar;

    // Width clamp.
    CHECK (clampWidth (-100) == minWidth);
    CHECK (clampWidth (9999) == maxWidth);
    CHECK (clampWidth (300) == 300);

    // Effective maximum is a function of the window width: at the 1100 px minimum
    // the sidebar may only take 360 px (not 420) so the 700 px transport row and
    // its timecode stay fully visible.
    CHECK (effectiveMaxWidth (1100) == 360);
    CHECK (effectiveMaxWidth (10000) == maxWidth);
    CHECK (effectiveMaxWidth (400) == minWidth); // never below the minimum

    // The per-window clamp also respects an explicit effective max.
    CHECK (clampWidth (420, 360) == 360);
    CHECK (clampWidth (200, 360) == minWidth);
    CHECK (clampWidth (300, 360) == 300);

    // encode/decode round-trip.
    for (const bool d : { true, false })
        for (const bool c : { true, false })
            for (const bool s : { true, false })
            {
                Sections in { d, c, s };
                const auto decoded = decodeSections (encodeSections (in));
                CHECK (decoded.device == d);
                CHECK (decoded.channels == c);
                CHECK (decoded.status == s);
            }

    // Defaults: Device + Channels open, Status collapsed.
    const auto def = Sections {};
    CHECK (def.device);
    CHECK (def.channels);
    CHECK_FALSE (def.status);

    // Malformed / short input falls back to the defaults.
    const auto empty = decodeSections ("");
    CHECK (empty.device);
    CHECK (empty.channels);
    CHECK_FALSE (empty.status);
    const auto shortIn = decodeSections ("XY"); // only 2 chars
    CHECK (shortIn.device);
    CHECK (shortIn.channels);
    CHECK_FALSE (shortIn.status);
    const auto junk = decodeSections ("DCcXY"); // extra chars: first 3 used
    CHECK (junk.device);
    CHECK (junk.channels);
    CHECK_FALSE (junk.status);
}

//==============================================================================
// Epic 8 phase 1a: the y -> lane inverse and the scroll bounds at their edges.
TEST_CASE ("laneIndexAtY and scroll bounds at the edges (Epic 8 phase 1a)")
{
    using namespace rrs::track_lane;

    const int numTracks = 4;
    const int laneH = minHeight; // 56
    const int offset = 0;

    // Just above the first lane's top (inside the vMargin band) -> -1.
    CHECK (laneIndexAtY (vMargin - 1, numTracks, laneH, offset) == -1);
    // The first lane's top pixel.
    CHECK (laneIndexAtY (vMargin, numTracks, laneH, offset) == 0);
    // Last pixel of lane 0.
    CHECK (laneIndexAtY (vMargin + laneH - 1, numTracks, laneH, offset) == 0);
    // First pixel of lane 1.
    CHECK (laneIndexAtY (vMargin + laneH, numTracks, laneH, offset) == 1);
    // Below the last lane -> -1.
    CHECK (laneIndexAtY (vMargin + numTracks * laneH, numTracks, laneH, offset) == -1);

    // With an offset the whole stack shifts up; a y above the (shifted) top
    // (y < vMargin - offset) is outside.
    CHECK (laneIndexAtY (vMargin - 21, numTracks, laneH, 20) == -1); // -15 +20 -6 = -1
    CHECK (laneIndexAtY (vMargin + 20, numTracks, laneH, 20) == 0);
    CHECK (laneIndexAtY (vMargin + 20 + laneH, numTracks, laneH, 20) == 1);

    // maxScrollOffset boundaries: at exactly maxOffset the clamp is unchanged;
    // one past it clamps back to maxOffset.
    const int content = laneStackHeight (numTracks, laneH);
    const int areaHeight = content - 30; // guarantees a positive overflow
    const int maxOff = maxScrollOffset (areaHeight, numTracks, laneH);
    CHECK (maxOff == 30);
    CHECK (clampScrollOffset (maxOff, areaHeight, numTracks, laneH) == maxOff);
    CHECK (clampScrollOffset (maxOff + 1, areaHeight, numTracks, laneH) == maxOff);

    // computeLaneRects at the boundaries of the track count.
    const juce::Rectangle<int> area { 0, 0, 900, 600 };

    {
        const auto one = computeLaneRects (area, 1);
        REQUIRE (one.size() == 1);
        CHECK (one[0].getHeight() == preferredHeight);
        CHECK (one[0].getWidth() == area.getWidth() - 2 * hMargin);
    }

    {
        const auto many = computeLaneRects ({ 0, 0, 900, 300 }, 16);
        REQUIRE (many.size() == 16);
        for (const auto& r : many)
            CHECK (r.getHeight() == minHeight);
        CHECK (needsScroll (300, 16, minHeight));
    }
}

//==============================================================================
// Epic 8 (1a follow-up): the collapse/expand handle must stay inside the column
// and never overlap the 4 px resize zone on the very edge, and must sit at the
// TOP (so it can never fall under the status/action rows).
TEST_CASE ("sidebar collapse handle geometry (Epic 8 follow-up)")
{
    using namespace rrs::sidebar;

    for (const int w : { minWidth, 320, 360, maxWidth })
    {
        const auto h = handleRectExpanded (w);
        CHECK (h.getX() >= 0);
        CHECK (h.getRight() <= w - resizeZone); // does not touch the resize zone
        CHECK (h.getY() >= 0);
        CHECK (h.getBottom() <= padding + headerHeight); // inside the first header
    }

    const auto rail = handleRectRail();
    CHECK (rail.getX() >= 0);
    CHECK (rail.getRight() <= railWidth);
    CHECK (rail.getY() == railIconPadding);           // at the TOP of the rail
    CHECK (rail.getBottom() <= railWidth);            // top area, far from the bottom
}

//==============================================================================
// Epic 8 phase 2: clip-waveform binning math (px -> time, offset/loop mapping).
TEST_CASE ("clip waveform binning (Epic 8 phase 2)")
{
    using namespace rrs::clipwave;

    // 2 px per bin; the last (partial) bin still counts.
    CHECK (binCount (0) == 0);
    CHECK (binCount (1) == 1);
    CHECK (binCount (2) == 1);
    CHECK (binCount (3) == 2);
    CHECK (binCount (100) == 50);

    // Bin edges tile the clip's [start, end] range linearly and monotonically.
    const double start = 10.0, end = 14.0;
    const int bins = binCount (8); // 4
    CHECK (bins == 4);
    CHECK (binStartSeconds (start, end, 0, bins) == doctest::Approx (10.0));
    CHECK (binEndSeconds (start, end, 0, bins) == doctest::Approx (11.0));
    CHECK (binStartSeconds (start, end, 3, bins) == doctest::Approx (13.0));
    CHECK (binEndSeconds (start, end, 3, bins) == doctest::Approx (14.0));

    for (int i = 1; i < bins; ++i)
        CHECK (binStartSeconds (start, end, i, bins) ==
               doctest::Approx (binEndSeconds (start, end, i - 1, bins)));

    // Peak from min/max and the silence threshold (~ -60 dBFS).
    CHECK (peakFromMinMax (-0.7f, 0.5f) == doctest::Approx (0.7f));
    CHECK (isSilent (0.0f));
    CHECK (isSilent (0.0005f));
    CHECK_FALSE (isSilent (0.5f));

    // Source-time mapping: linear with the clip's offset (no loop).
    CHECK (sourceTimeForBin (10.0, 10.0, 2.0, 100.0, false) == doctest::Approx (2.0));
    CHECK (sourceTimeForBin (10.0, 13.0, 2.0, 100.0, false) == doctest::Approx (5.0));
    // Clamped to the file length.
    CHECK (sourceTimeForBin (0.0, 1000.0, 0.0, 5.0, false) == doctest::Approx (5.0));

    // Looped clip: wrap per iteration (iteration = fileLength - offset).
    // offset 0, fileLength 4 -> iteration 4.
    CHECK (sourceTimeForBin (0.0, 5.0, 0.0, 4.0, true) == doctest::Approx (1.0));
    CHECK (sourceTimeForBin (0.0, 4.0, 0.0, 4.0, true) == doctest::Approx (0.0));
    CHECK (sourceTimeForBin (0.0, 9.0, 0.0, 4.0, true) == doctest::Approx (1.0));

    // Loop with an offset: iteration = fileLength - offset = 4 from offset 2.
    CHECK (sourceTimeForBin (0.0, 6.0, 2.0, 6.0, true) == doctest::Approx (4.0));
    CHECK (sourceTimeForBin (0.0, 1.0, 2.0, 6.0, true) == doctest::Approx (3.0));

    // Degenerate: offset past the file length, negative timeline, zero length.
    CHECK (sourceTimeForBin (0.0, 0.0, 10.0, 5.0, false) == doctest::Approx (5.0)); // clamped
    CHECK (sourceTimeForBin (0.0, -3.0, 0.0, 10.0, false) == doctest::Approx (0.0)); // clamped >= 0
    CHECK (sourceTimeForBin (0.0, 3.0, 0.0, 0.0, false) == doctest::Approx (3.0));   // unknown length: linear

    // Clipping / silence via min/max (a scalar isSilent alone is not enough).
    CHECK (peakFromMinMax (-1.0f, -1.0f) == doctest::Approx (1.0f));
    CHECK (peakFromMinMax (0.0f, 0.0f) == doctest::Approx (0.0f));
    CHECK (isSilent (peakFromMinMax (0.0f, 0.0f)));
    CHECK_FALSE (isSilent (peakFromMinMax (-1.0f, 1.0f)));
}

//==============================================================================
// WV-1 (owner report: "the wave is not big in amplitude … a −24 dBFS take is a flat
// strip"): the amplitude scale, the view-only peak normalisation and the channel
// band layout. Pure maths — this is what the drawing in MainComponent::drawClip
// divides up its pixels with.
TEST_CASE ("clip waveform amplitude scale, view normalisation and band layout (WV-1)")
{
    using namespace rrs::clipwave;

    // --- WaveformScale::linear is the historic `peak * halfHeight` -------------
    CHECK (displayNorm (0.0f, WaveformScale::linear) == doctest::Approx (0.0f));
    CHECK (displayNorm (0.25f, WaveformScale::linear) == doctest::Approx (0.25f));
    CHECK (displayNorm (1.0f, WaveformScale::linear) == doctest::Approx (1.0f));
    CHECK (displayNorm (1.5f, WaveformScale::linear) == doctest::Approx (1.0f));  // clamped
    CHECK (displayNorm (-0.5f, WaveformScale::linear) == doctest::Approx (0.0f));
    CHECK (displayNorm (std::numeric_limits<float>::quiet_NaN(), WaveformScale::linear) == 0.0f);

    // --- WaveformScale::decibel spreads the quiet end -------------------------
    CHECK (displayNorm (1.0f, WaveformScale::decibel) == doctest::Approx (1.0f));   // 0 dBFS
    CHECK (displayNorm (0.5f, WaveformScale::decibel) == doctest::Approx (0.8997f).epsilon (0.001f)); // −6 dBFS
    CHECK (displayNorm (0.0631f, WaveformScale::decibel) == doctest::Approx (0.6f).epsilon (0.001f)); // −24 dBFS
    CHECK (displayNorm (0.0f, WaveformScale::decibel) == doctest::Approx (0.0f));
    CHECK (displayNorm (-1.0f, WaveformScale::decibel) == doctest::Approx (0.0f));
    // The dB curve reaches exactly 0 at the silence floor (one seamless picture with
    // `isSilent`), i.e. at −60 dBFS.
    CHECK (silencePeak == doctest::Approx (0.001f));
    CHECK (displayNorm (silencePeak, WaveformScale::decibel) == doctest::Approx (0.0f));
    CHECK (displayNorm (silencePeak * 0.5f, WaveformScale::decibel) == doctest::Approx (0.0f)); // clamped

    // The owner's complaint, quantified: on a 40 px lane (halfH = 20) a −24 dBFS take
    // is ~1 px linear (0.063 * 20 = 1.26) but ~12 px on the dB scale.
    const auto halfH = 20.0f;
    CHECK (displayNorm (0.0631f, WaveformScale::linear) * halfH == doctest::Approx (1.262f).epsilon (0.001f));
    CHECK (displayNorm (0.0631f, WaveformScale::decibel) * halfH == doctest::Approx (12.0f).epsilon (0.001f));

    // Monotonic (non-decreasing) on both curves.
    for (const auto scale : { WaveformScale::linear, WaveformScale::decibel })
    {
        float previous = -1.0f;

        for (const auto peak : { 0.0f, 0.001f, 0.01f, 0.1f, 0.25f, 0.5f, 0.9f, 1.0f, 2.0f })
        {
            const auto norm = displayNorm (peak, scale);
            CHECK (norm >= previous);
            CHECK (norm >= 0.0f);
            CHECK (norm <= 1.0f);
            previous = norm;
        }
    }

    // --- View normalisation (display only) ------------------------------------
    // Off, silent, invalid: identity — nothing is invented.
    CHECK (viewGain (0.0316f, false) == doctest::Approx (1.0f));
    CHECK (viewGain (0.0316f, true) == doctest::Approx (31.6456f));   // −30 dB -> full
    CHECK (viewGain (1.0f, true) == doctest::Approx (1.0f));
    CHECK (viewGain (0.0f, true) == doctest::Approx (1.0f));          // silence
    CHECK (viewGain (0.0005f, true) == doctest::Approx (1.0f));       // below the floor
    CHECK (viewGain (-2.0f, true) == doctest::Approx (1.0f));
    CHECK (viewGain (std::numeric_limits<float>::infinity(), true) == doctest::Approx (1.0f));
    CHECK (viewGain (std::numeric_limits<float>::quiet_NaN(), true) == doctest::Approx (1.0f));
    // A clipped/hot float peak scales DOWN (never amplifies), reaching exactly 1.0.
    CHECK (viewGain (1.5f, true) * 1.5f == doctest::Approx (1.0f));
    // A whisper is capped (+40 dB), so the view cannot become pure noise.
    CHECK (viewGain (0.001f, true) == doctest::Approx (maxViewGain));
    CHECK (viewGain (0.0001f, true) == doctest::Approx (1.0f)); // below the floor

    // The gain really makes a quiet clip readable on the dB scale: −40 dB * 40 -> 0 dB.
    CHECK (displayNorm (0.01f * viewGain (0.01f, true), WaveformScale::decibel)
           == doctest::Approx (1.0f));

    // --- Band layout (WV-3) ---------------------------------------------------
    // Mono (or a clip with no channels) is always ONE band.
    CHECK (bandLayout (0, 96).numBands == 1);
    CHECK (bandLayout (1, 96).numBands == 1);
    CHECK (bandLayout (1, 96).bottomChannel == -1);

    // Stereo: L above, R below — when each half is at least `minBandHeightPx`.
    {
        const auto two = bandLayout (2, 2 * minBandHeightPx);
        CHECK (two.numBands == 2);
        CHECK (two.topChannel == 0);
        CHECK (two.bottomChannel == 1);
    }

    // Too short for two readable bands -> overlay into one.
    CHECK (bandLayout (2, 2 * minBandHeightPx - 1).numBands == 1);
    CHECK (bandLayout (2, 12).numBands == 1);
    CHECK (bandLayout (2, 12).bottomChannel == -1);

    // Wider than stereo: still L/R (channels 0/1), matching the 2-channel metering.
    {
        const auto quad = bandLayout (4, 96);
        CHECK (quad.numBands == 2);
        CHECK (quad.topChannel == 0);
        CHECK (quad.bottomChannel == 1);
        CHECK (bandLayout (8, 12).numBands == 1); // short: one overlaid band
    }

    // --- Band extents tile the band exactly, without overlap -------------------
    {
        const auto one = bandLayout (1, 41);
        CHECK (bandExtent (one, 100, 41, 0).y == 100);
        CHECK (bandExtent (one, 100, 41, 0).height == 41);
        CHECK (bandExtent (one, 100, 41, 1).y == 100);   // no second band: same picture
        CHECK (bandExtent (one, 100, 41, 1).height == 41);
    }
    {
        const auto two = bandLayout (2, 41);
        const auto top = bandExtent (two, 100, 41, 0);
        const auto bottom = bandExtent (two, 100, 41, 1);
        CHECK (top.y == 100);
        CHECK (top.height == 20);
        CHECK (bottom.y == 120);
        CHECK (bottom.height == 21);                  // the odd pixel goes to the bottom
        CHECK (top.height + bottom.height == 41);     // no gap, no overlap
    }

    // --- Persisted scale name round-trips -------------------------------------
    CHECK (waveformScaleToString (WaveformScale::linear) == "linear");
    CHECK (waveformScaleToString (WaveformScale::decibel) == "decibel");
    CHECK (waveformScaleFromString ("decibel") == WaveformScale::decibel);
    CHECK (waveformScaleFromString ("linear") == WaveformScale::linear);
    // A broken or missing value falls back to the SHIPPED default (the same one an
    // absent key gives), so a garbled settings file cannot silently change the view.
    CHECK (waveformScaleFromString ("garbage") == defaultWaveformScale);
    CHECK (waveformScaleFromString ("") == defaultWaveformScale);
    CHECK (waveformScaleFromString ("Linear") == defaultWaveformScale); // exact match
}

//==============================================================================
// JIT: the take-frozen window state machine. The window must stay STABLE inside a
// take (the span is frozen), FOLLOW the head CONTINUOUSLY once it reaches the right
// margin (owner: a ribbon — the head stays put, the content slides left; the old
// whole-page jump "threw the playhead back to the start"), be REBUILT when a new take
// starts left of the window (rewind between takes), ADOPT an operator zoom mid-take
// while STILL following (a manual zoom must never freeze the head at the edge), and
// RELEASE deterministically when the transport stops.
TEST_CASE ("take-frozen timeline window: stability, continuous follow, rebuild and release (JIT)")
{
    using namespace rrs::timeline_view;

    const auto xOf = [] (double t, const Window& w)
    {
        return xForTime (t, w, { 0, 0, 1000, 40 });
    };

    constexpr juce::int64 takeA = 0x1111;
    constexpr juce::int64 takeB = 0x2222;

    // A take that starts a third of the way into a 30 s session.
    constexpr double startA = 10.0;
    constexpr double span30 = 30.0;
    constexpr double margin = TakeFrozenWindow::rightMarginFraction;   // 0.85
    constexpr double followEdge = span30 * margin;                     // 25.5 s

    TakeFrozenWindow tracker;

    // --- Freeze on the take's span and keep it while the length grows ------------
    auto w1 = tracker.update (true, true, takeA, startA, 10.2, span30);
    CHECK (tracker.isFrozen());
    CHECK (tracker.frozenId() == takeA);
    CHECK (w1.originSeconds == doctest::Approx (0.0));
    CHECK (w1.spanSeconds == doctest::Approx (span30));

    // Same take, head still left of the margin: an IDENTICAL window — no re-scaling,
    // so the already-recorded part sits on exactly the same pixels even though the
    // timeline length grew from 30 to 32 s.
    auto w2 = tracker.update (true, true, takeA, startA, 12.0, 32.0);
    CHECK (w2.originSeconds == doctest::Approx (w1.originSeconds));
    CHECK (w2.spanSeconds == doctest::Approx (w1.spanSeconds));
    CHECK (xOf (startA, w2) == xOf (startA, w1));

    // The head crosses the right margin: the window PANS to hold it at 85 %, span
    // unchanged (no re-fit => no wave drift), and no "thrown back" jump.
    auto w3 = tracker.update (true, true, takeA, startA, 31.0, 31.0);
    CHECK (w3.originSeconds == doctest::Approx (31.0 - followEdge));   // 5.5 s
    CHECK (w3.spanSeconds == doctest::Approx (span30));
    CHECK (xOf (31.0, w3) > xOf (25.0, w3));       // the head moved right, not to 0
    CHECK (xOf (31.0, w3) > 0);                    // ... and it is on screen
    CHECK (xOf (31.0, w3) < 1000);

    // CONTINUOUS movement: several frames in a row advance the origin monotonically and
    // by no more than the head actually moved; the span never changes.
    {
        TakeFrozenWindow t;
        (void) t.update (true, true, takeA, startA, 31.0, span30);
        double previous = t.window().originSeconds;

        for (double head = 31.05; head <= 34.0; head += 0.05)
        {
            const auto w = t.update (true, true, takeA, startA, head, head);
            CHECK (w.spanSeconds == doctest::Approx (span30));
            CHECK (w.originSeconds >= previous);
            CHECK (w.originSeconds - previous <= span30 * margin + 1.0e-9);
            CHECK (w.originSeconds == doctest::Approx (head - followEdge));
            CHECK (xOf (head, w) > 0);
            previous = w.originSeconds;
        }
    }

    // A long take keeps panning (no page lattice, no jumps): origin = head - margin.
    auto w4 = tracker.update (true, true, takeA, startA, 95.0, 95.0);
    CHECK (w4.spanSeconds == doctest::Approx (span30));
    CHECK (w4.originSeconds == doctest::Approx (95.0 - followEdge));   // 69.5 s

    auto w5 = tracker.update (true, true, takeA, startA, 95.4, 95.4);
    CHECK (w5.originSeconds == doctest::Approx (95.4 - followEdge));
    CHECK (w5.spanSeconds == doctest::Approx (span30));

    // --- BLOCKER: a NEW take is rebuilt so it cannot hide off-screen --------------
    // (a) a new take at a DIFFERENT start after a rewind,
    // (b) a new take at the SAME start (the window was already panned past it).
    {
        TakeFrozenWindow t;
        (void) t.update (true, true, takeA, startA, 95.0, span30);
        REQUIRE (t.window().originSeconds == doctest::Approx (95.0 - followEdge));

        // Stop (release), then record take B at 5 s after a rewind.
        (void) t.update (false, false, 0, 0.0, 0.0, 95.0);
        CHECK_FALSE (t.isFrozen());

        const auto b = t.update (true, true, takeB, 5.0, 5.1, 95.0);
        CHECK (b.originSeconds == doctest::Approx (0.0));
        CHECK (b.spanSeconds == doctest::Approx (95.0));
        CHECK (xOf (5.0, b) > 0);
        CHECK (xOf (5.0, b) < xOf (10.0, b));
    }
    {
        TakeFrozenWindow t;
        (void) t.update (true, true, takeA, startA, 95.0, span30);
        REQUIRE (t.window().originSeconds == doctest::Approx (95.0 - followEdge));

        // The SAME start, but a different take file: without the identity rule the old
        // window (panned to ~70 s) would be kept and the take — which lives at 10 s —
        // would be invisible.
        const auto b = t.update (true, true, takeB, startA, 10.1, span30);
        CHECK (b.originSeconds == doctest::Approx (0.0));
        CHECK (xOf (startA, b) > 0);
    }

    // --- Two simultaneous takes: earliest start + latest head drive the window -----
    {
        TakeFrozenWindow t;
        (void) t.update (true, true, takeA, startA, 10.2, span30);          // track A
        const auto both = t.update (true, true, takeA, startA, 42.0, 42.0); // track B ahead

        CHECK (both.spanSeconds == doctest::Approx (span30));   // the take's span, unchanged
        CHECK (both.originSeconds == doctest::Approx (42.0 - followEdge));   // 16.5 s
        CHECK (xOf (42.0, both) > 0);                           // the latest head is visible
    }

    // --- A momentary loss of the take range while still recording must NOT rescale ---
    {
        TakeFrozenWindow t;
        const auto frozen = t.update (true, true, takeA, startA, 10.2, span30);

        const auto dropout = t.update (true, false, 0, 0.0, 0.0, 32.0);  // device change
        CHECK (t.isFrozen());
        CHECK (dropout.originSeconds == doctest::Approx (frozen.originSeconds));
        CHECK (dropout.spanSeconds == doctest::Approx (frozen.spanSeconds));

        const auto back = t.update (true, true, takeA, startA, 12.05, 32.0);
        CHECK (back.spanSeconds == doctest::Approx (frozen.spanSeconds));
        CHECK (xOf (startA, back) == xOf (startA, frozen));
    }

    // --- Release: stop OR pause (the transport no longer records) ------------------
    // D3: the release hands the PANNED window out once (and flags it) so the caller
    // can adopt it; only the NEXT update returns the caller's base view. Before the
    // fix it returned the base view immediately and the arrangement jumped back to
    // where the take started.
    {
        TakeFrozenWindow t;
        (void) t.update (true, true, takeA, startA, 31.0, span30);
        REQUIRE (t.isFrozen());
        const auto panned = t.window();
        REQUIRE (panned.originSeconds == doctest::Approx (31.0 - followEdge));

        const auto released = t.update (false, false, 0, 0.0, 0.0, 31.0);  // stop / pause
        CHECK_FALSE (t.isFrozen());
        CHECK (t.justReleased());
        CHECK (released.originSeconds == doctest::Approx (panned.originSeconds));
        CHECK (released.spanSeconds == doctest::Approx (panned.spanSeconds));

        // The next frame is an ordinary unfrozen update: the base view (which the
        // caller has now replaced with the adopted window) is returned, and the
        // release flag is consumed.
        const auto after = t.update (false, false, 0, 0.0, 0.0, 31.0);
        CHECK_FALSE (t.justReleased());
        CHECK (after.originSeconds == doctest::Approx (0.0));
        CHECK (after.spanSeconds == doctest::Approx (31.0));             // the normal fit
    }

    // --- Scrub (rewind) DURING a take: the window never moves backwards ------------
    {
        TakeFrozenWindow t;
        const auto rolling = t.update (true, true, takeA, startA, 31.0, span30);
        REQUIRE (rolling.originSeconds == doctest::Approx (31.0 - followEdge));

        // The transport is rewound inside the take: Session clamps the head to the take
        // start, so the window simply stays where it is.
        const auto rewound = t.update (true, true, takeA, startA, startA, span30);
        CHECK (rewound.originSeconds == doctest::Approx (rolling.originSeconds));
        CHECK (rewound.spanSeconds == doctest::Approx (rolling.spanSeconds));
    }

    // --- The OPERATOR zooms mid-take: the SPAN changes, the follow CONTINUES ------
    {
        TakeFrozenWindow t;
        (void) t.updateWithWindow (true, true, takeA, startA, 20.0, { 0.0, span30 });
        REQUIRE (t.window().originSeconds == doctest::Approx (0.0));

        // The operator's zoom (12 s at 8 s) is adopted for the rest of the take — and
        // the pan runs in the SAME call, so the head is at the NEW margin, not stuck.
        const auto user = t.updateWithWindow (true, true, takeA, startA, 20.0,
                                              { 8.0, 12.0 }, true);
        CHECK (user.spanSeconds == doctest::Approx (12.0));
        CHECK (user.originSeconds == doctest::Approx (20.0 - 12.0 * margin));   // 9.8 s

        // Consecutive frames: origin grows monotonically with THEIR span — the old
        // behaviour froze it here until the next take (owner report 2026-12-12).
        double previous = user.originSeconds;

        for (double head = 20.1; head <= 23.0; head += 0.1)
        {
            const auto w = t.updateWithWindow (true, true, takeA, startA, head, { 8.0, 12.0 });
            CHECK (w.spanSeconds == doctest::Approx (12.0));
            CHECK (w.originSeconds >= previous);
            CHECK (w.originSeconds == doctest::Approx (head - 12.0 * margin));
            previous = w.originSeconds;
        }

        // Stop releases the freeze; the next take follows with the base span again.
        (void) t.update (false, false, 0, 0.0, 0.0, span30);
        CHECK_FALSE (t.isFrozen());

        const auto next = t.update (true, true, takeB, 5.0, 5.1, span30);
        CHECK (next.originSeconds == doctest::Approx (0.0));

        const auto rolled = t.update (true, true, takeB, 5.0, 28.0, span30);
        CHECK (rolled.originSeconds == doctest::Approx (28.0 - span30 * margin));
        CHECK (rolled.spanSeconds == doctest::Approx (span30));
    }

    // Looking AHEAD of the head during a take (a scroll to the right) is allowed: the
    // follow only pans when the head passes the margin, it never yanks the view back.
    {
        TakeFrozenWindow t;
        (void) t.updateWithWindow (true, true, takeA, startA, 20.0, { 0.0, span30 });

        const auto ahead = t.updateWithWindow (true, true, takeA, startA, 20.0,
                                               { 40.0, 12.0 }, true);
        CHECK (ahead.originSeconds == doctest::Approx (40.0));
        CHECK (ahead.spanSeconds == doctest::Approx (12.0));
    }

    // --- Degenerate input never produces NaN/zero spans ---------------------------
    {
        TakeFrozenWindow t;
        const auto w = t.update (true, true, takeA, 0.0, 0.0, 0.0);
        CHECK (std::isfinite (w.spanSeconds));
        CHECK (w.spanSeconds > 0.0);
        CHECK (std::isfinite (w.originSeconds));
    }

    // --- A take we cannot identify (no file yet) behaves like "no range" -----------
    {
        TakeFrozenWindow t;
        (void) t.update (true, true, takeA, startA, 10.2, span30);
        REQUIRE (t.isFrozen());

        const auto unknown = t.update (true, false, 0, 0.0, 0.0, span30);
        CHECK (t.isFrozen());                                   // held, not rescaled
        CHECK (unknown.spanSeconds == doctest::Approx (span30));
    }
}

//==============================================================================
// D3 (owner): after a take the view must NOT jump back. The tracker panned the
// window with the head, but the caller's `baseWindow` (the user's zoom/pan) stayed at
// the take START; the release used to return that base, so the arrangement snapped
// back. The release now hands the panned window out once, flagged, and the caller
// adopts it — the next frame draws exactly the same mapping (no jump at all).
TEST_CASE ("a take release keeps the panned window instead of jumping back (D3)")
{
    using namespace rrs::timeline_view;

    constexpr juce::int64 take = 0x33;
    const auto area = juce::Rectangle<int> (0, 0, 1000, 40);

    TakeFrozenWindow tracker;
    ViewState view = fitAll (30.0, false);

    // Record from 5 s and roll to 40 s: the window follows the head.
    const auto base = Window { view.originSeconds, view.spanSeconds };
    (void) tracker.updateWithWindow (true, true, take, 5.0, 5.1, base);
    const auto rolling = tracker.updateWithWindow (true, true, take, 5.0, 40.0, base);
    REQUIRE (rolling.originSeconds > 1.0);
    const auto pannedOrigin = rolling.originSeconds;

    // Stop: the release is flagged and still returns the PANNED window.
    const auto released = tracker.updateWithWindow (false, false, 0, 0.0, 0.0, base);
    CHECK (tracker.justReleased());
    CHECK (released.originSeconds == doctest::Approx (pannedOrigin));

    // The caller adopts it (this is the 5-line block in `refreshTimelineWindow`).
    view.originSeconds = released.originSeconds;
    view.spanSeconds = released.spanSeconds;

    const auto next = tracker.updateWithWindow (false, false, 0, 0.0, 0.0,
                                                { view.originSeconds, view.spanSeconds });
    CHECK_FALSE (tracker.justReleased());
    CHECK (xForTime (40.0, next, area) == xForTime (40.0, released, area));
    CHECK (next.originSeconds == doctest::Approx (pannedOrigin));
}

TEST_CASE ("timeline follow: a manual view change stops the pull until F")
{
    using namespace rrs::timeline_view;

    ViewState view = fitAll (600.0, true);
    REQUIRE (view.followPlayhead);

    // Zoom in at 100 s. The span is the operator's.
    auto zoomed = zoomAt (view, 4.0, 100.0, 600.0);
    REQUIRE (zoomed.spanSeconds < view.spanSeconds);

    // Follow ON: a head far right pulls the window (the old "zoom does nothing" bug).
    const auto pulled = followPlayhead (zoomed, 500.0, 600.0);
    CHECK (pulled.originSeconds > zoomed.originSeconds);
    CHECK (pulled.spanSeconds == doctest::Approx (zoomed.spanSeconds));

    // What a manual zoom/pan now does: follow OFF. The window stays exactly where the
    // operator put it, whatever the head does.
    zoomed.followPlayhead = false;
    const auto stayed = followPlayhead (zoomed, 500.0, 600.0);
    CHECK (stayed.originSeconds == doctest::Approx (zoomed.originSeconds));
    CHECK (stayed.spanSeconds == doctest::Approx (zoomed.spanSeconds));

    // The zoom itself is intact (and zooming further still works with follow off).
    auto tighter = zoomAt (zoomed, 2.0, zoomed.originSeconds, 600.0);
    CHECK (tighter.spanSeconds == doctest::Approx (zoomed.spanSeconds / 2.0));
    CHECK_FALSE (tighter.followPlayhead);

    // `F` re-enables it: the pull is back.
    tighter.followPlayhead = true;
    const auto again = followPlayhead (tighter, 500.0, 600.0);
    CHECK (again.originSeconds > tighter.originSeconds);
    CHECK (again.spanSeconds == doctest::Approx (tighter.spanSeconds));
}

//==============================================================================
TEST_CASE ("markers: placement follows the shared timeline window")
{
    using namespace rrs::markers;
    using rrs::timeline_view::Window;

    const juce::Rectangle<int> area { 112, 0, 888, 28 };
    const Window window { 10.0, 20.0 };          // 10 s .. 30 s

    // Same map as the ruler and the clips (a marker cannot drift from its clip).
    CHECK (xForMarker (10.0, window, area) == rrs::timeline_view::xForTime (10.0, window, area));
    CHECK (xForMarker (20.0, window, area) == rrs::timeline_view::xForTime (20.0, window, area));
    CHECK (xForMarker (15.0, window, area) > xForMarker (10.0, window, area));
    CHECK (xForMarker (20.0, window, area) > xForMarker (15.0, window, area));

    // Outside the window: clamped to an edge (the flag is culled by `inWindow`).
    CHECK (xForMarker (5.0, window, area) == xForMarker (10.0, window, area));

    MarkerSpan point;
    point.startSeconds = 20.0;
    MarkerSpan region;
    region.startSeconds = 5.0;
    region.endSeconds = 12.0;
    region.isRegion = true;
    MarkerSpan late;
    late.startSeconds = 31.0;
    late.endSeconds = 40.0;
    late.isRegion = true;

    CHECK (inWindow (point, window));
    CHECK_FALSE (inWindow (late, window));
    CHECK (inWindow (region, window));            // starts before, overlaps
    CHECK_FALSE (inWindow (MarkerSpan { 9.0, 9.0, false, {} }, window));

    // Placement: only visible markers, ordered, with a label slot per marker.
    {
        MarkerSpan first;
        first.startSeconds = 10.5;
        first.name = "Intro";
        MarkerSpan second;
        second.startSeconds = 25.0;
        second.name = "Chorus";

        const auto placements = placeMarkers ({ first, second }, window, area);
        REQUIRE (placements.size() == 2);
        CHECK (placements[0].index == 0);
        CHECK (placements[1].index == 1);
        CHECK (placements[0].x < placements[1].x);
        CHECK (placements[0].labelVisible);
        CHECK (placements[0].label == "Intro");
        CHECK (placements[1].labelVisible);           // room up to the area edge
        CHECK (placements[1].label == "Chorus");
        // The label slot never crosses the next flag.
        CHECK (placements[0].labelX + placements[0].labelBudgetPx
               < placements[1].x);
    }

    // Markers packed together: the first label is squeezed out, the flags remain.
    {
        MarkerSpan a, b;
        a.startSeconds = 20.00;
        a.name = "one";
        b.startSeconds = 20.20;
        b.name = "two";

        const auto placements = placeMarkers ({ a, b }, window, area);
        REQUIRE (placements.size() == 2);
        CHECK_FALSE (placements[0].labelVisible);     // < minLabelPx to the next flag
        CHECK (placements[0].labelBudgetPx < minLabelPx);
    }

    // A region's label is capped by its own end, not by the ruler edge.
    {
        MarkerSpan r;
        r.startSeconds = 12.0;
        r.endSeconds = 12.5;
        r.isRegion = true;
        r.name = "a rather long region name";

        const auto placements = placeMarkers ({ r }, window, area);
        REQUIRE (placements.size() == 1);
        CHECK (placements[0].region);
        CHECK (placements[0].endX >= placements[0].x);
        CHECK (placements[0].labelVisible == (placements[0].labelBudgetPx >= minLabelPx));

        if (placements[0].labelVisible)
            CHECK (placements[0].label.length() < r.name.length());
    }

    // Labels: a name when present, `m:ss` otherwise; ASCII only; cut with "..".
    MarkerSpan unnamed;
    unnamed.startSeconds = 65.4;
    MarkerSpan named;
    named.startSeconds = 20.0;
    named.name = "Kick In";

    CHECK (labelFor (unnamed) == "1:05");
    CHECK (labelFor (named) == "Kick In");

    CHECK (fitLabel ("Lead Vocal", 1000, approxCharWidthPx) == "Lead Vocal");
    CHECK (fitLabel ("Lead Vocal", 17, 5.6f) == "L..");       // 3 chars fit, 1 + ".."
    CHECK (fitLabel ("Lead Vocal", 17, 5.6f).length() == 3);
    CHECK (fitLabel ("Lead Vocal", 10, 5.6f).isEmpty());      // too tight for even "X.."
    CHECK (fitLabel ("Lead Vocal", 2, 5.6f).isEmpty());

    for (auto text : { labelFor (unnamed), labelFor (named),
                       fitLabel ("Lead Vocal", 17, 5.6f) })
        for (auto character : text)
            CHECK ((int) character < 128);
}

// Owner decision 2026-12-14: the ruler's markers are grabbable — a point's flag
// moves it, a region's edge resizes it and a region's body moves it. The hit-test is
// pure (no component, no engine), and it uses the SAME x map the painter draws with,
// so the zone a click grabs is exactly the zone the user sees.
TEST_CASE ("markers: the ruler hit-test grabs flags, region edges and bodies")
{
    using namespace rrs::markers;
    using rrs::timeline_view::Window;

    const juce::Rectangle<int> area { 112, 0, 888, 28 };
    const Window window { 0.0, 30.0 };           // 0 s .. 30 s

    MarkerSpan point;
    point.startSeconds = 5.0;
    point.markerId = 7;

    MarkerSpan region;
    region.startSeconds = 12.0;
    region.endSeconds = 20.0;
    region.isRegion = true;
    region.markerId = 8;

    const std::vector<MarkerSpan> spans { point, region };

    const auto xPoint = xForMarker (point.startSeconds, window, area);
    const auto xStart = xForMarker (region.startSeconds, window, area);
    const auto xEnd = xForMarker (region.endSeconds, window, area);

    // A point flag: hit dead-on and at the tolerance edge, a miss one pixel past it.
    {
        const auto hit = hitTest (spans, window, area, xPoint);
        CHECK (hit.kind == Hit::Kind::pointFlag);
        CHECK (hit.index == 0);
        CHECK (hit.isMarker());

        CHECK (hitTest (spans, window, area, xPoint + hitTolerancePx).kind
               == Hit::Kind::pointFlag);
        CHECK (hitTest (spans, window, area, xPoint - hitTolerancePx).kind
               == Hit::Kind::pointFlag);
        CHECK (hitTest (spans, window, area, xPoint + hitTolerancePx + 1).kind
               == Hit::Kind::none);
        CHECK_FALSE (hitTest (spans, window, area, xPoint + hitTolerancePx + 1).isMarker());
    }

    // A region's edges resize their own boundary; the body in between moves it.
    {
        CHECK (hitTest (spans, window, area, xStart).kind == Hit::Kind::regionStart);
        CHECK (hitTest (spans, window, area, xStart).index == 1);
        CHECK (hitTest (spans, window, area, xEnd).kind == Hit::Kind::regionEnd);
        CHECK (hitTest (spans, window, area, xEnd).index == 1);

        const auto middle = (xStart + xEnd) / 2;
        CHECK (hitTest (spans, window, area, middle).kind == Hit::Kind::regionBody);
        CHECK (hitTest (spans, window, area, middle).index == 1);
        // The body zone stops one tolerance short of each edge (the edges own it).
        CHECK (hitTest (spans, window, area, xStart + hitTolerancePx).kind
               == Hit::Kind::regionStart);
        CHECK (hitTest (spans, window, area, xEnd - hitTolerancePx).kind
               == Hit::Kind::regionEnd);
    }

    // Priority: a point flag INSIDE a region body still wins (the flag is drawn on
    // top, so it must be the thing that is grabbed).
    {
        MarkerSpan inside = point;
        inside.startSeconds = 16.0;
        inside.markerId = 9;

        const auto hit = hitTest ({ inside, region }, window, area,
                                  xForMarker (16.0, window, area));
        CHECK (hit.kind == Hit::Kind::pointFlag);
        CHECK (hit.index == 0);
    }

    // A narrow region (< 2x tolerance) offers edges only: its body is never reported,
    // so a click that close to a boundary always resizes instead of moving it.
    {
        MarkerSpan narrow;
        narrow.startSeconds = 10.0;
        narrow.endSeconds = 10.1;
        narrow.isRegion = true;
        narrow.markerId = 10;

        const auto x1 = xForMarker (narrow.startSeconds, window, area);
        const auto x2 = xForMarker (narrow.endSeconds, window, area);
        REQUIRE (x2 > x1);
        REQUIRE (x2 - x1 < 2 * hitTolerancePx);

        CHECK (hitTest ({ narrow }, window, area, (x1 + x2) / 2).kind
               != Hit::Kind::regionBody);
        CHECK (hitTest ({ narrow }, window, area, x1).kind == Hit::Kind::regionStart);
        CHECK (hitTest ({ narrow }, window, area, x2).kind == Hit::Kind::regionEnd);
    }

    // A marker outside the window is not hittable (the painter culls it too), and a
    // region edge exactly ON the window boundary stays hittable.
    {
        MarkerSpan outside;
        outside.startSeconds = 120.0;
        outside.endSeconds = 130.0;
        outside.isRegion = true;
        outside.markerId = 11;

        CHECK_FALSE (hitTest ({ outside }, window, area, area.getRight() - 20).isMarker());

        MarkerSpan boundary;
        boundary.startSeconds = 25.0;
        boundary.endSeconds = 30.0;   // ends exactly on the window's right edge
        boundary.isRegion = true;
        boundary.markerId = 12;

        CHECK (hitTest ({ boundary }, window, area, xForMarker (30.0, window, area)).kind
               == Hit::Kind::regionEnd);
        // ... and one past the boundary (its end is off-window) is no longer an edge.
        MarkerSpan past = boundary;
        past.endSeconds = 31.0;
        CHECK (hitTest ({ past }, window, area,
                        area.getRight() - rrs::timeline_view::hInset).kind
               != Hit::Kind::regionEnd);
    }

    // An empty ruler is "none" (the caller keeps its seek/scrub).
    {
        CHECK (hitTest ({}, window, area, area.getCentreX()).kind == Hit::Kind::none);
        CHECK (hitTest ({}, window, area, 0).index == -1);
    }
}

// Review of the ruler drag (2026-12-14): the grab zone is 5 px wide, so a press is
// almost never exactly on a flag/edge. The drag keeps that offset — otherwise the
// very first update would teleport the marker onto the pointer (the "moved by up to
// 5 px" bug), and every later pixel would be off by the same amount.
TEST_CASE ("markers: a drag keeps the grab offset, so a flag never jumps")
{
    using namespace rrs::markers;
    using rrs::timeline_view::Window;

    const juce::Rectangle<int> area { 112, 0, 888, 28 };
    const Window window { 0.0, 30.0 };

    const auto xFlag = xForMarker (5.0, window, area);
    const auto secondsPerPx = 30.0 / (double) (area.getWidth() - 2 * rrs::timeline_view::hInset);

    // Pressed 4 px LEFT of the flag (inside the 5 px zone): the pointer sits BEFORE
    // the edge, so the offset is negative.
    const auto offset = grabOffsetSeconds (5.0, window, area, xFlag - 4);
    CHECK (offset < 0.0);

    // At the press the edge is STILL where it was (no jump at drag start) ...
    CHECK (draggedSeconds (xFlag - 4, window, area, offset) == doctest::Approx (5.0));
    CHECK (xForMarker (draggedSeconds (xFlag - 4, window, area, offset), window, area)
           == xFlag);

    // ... and moving the pointer 40 px right moves the edge by exactly 40 px of time
    // (the 4 px the press missed the flag by is preserved, not absorbed).
    CHECK (draggedSeconds (xFlag + 36, window, area, offset)
           - draggedSeconds (xFlag - 4, window, area, offset)
           == doctest::Approx (40.0 * secondsPerPx).epsilon (1.0e-9));

    // The regression guard: WITHOUT the offset the same press teleports the edge onto
    // the pointer (exactly the 4 px the click missed the flag by).
    CHECK (xForMarker (draggedSeconds (xFlag - 4, window, area, 0.0), window, area)
           == xFlag - 4);

    // A press on the flag carries (almost) no offset: the flag's x is a ROUNDED
    // pixel, so "within one pixel of time" is the honest bound.
    CHECK (std::abs (grabOffsetSeconds (5.0, window, area, xFlag)) < secondsPerPx);
}

// Owner request 2026-12-14: marked regions export directly, and the headless run and
// the Markup row action must agree on the file name - so the rule is pure
// (`studio/RegionExportNaming.h`) and covered here without a session or a GUI.
TEST_CASE ("region export: names are numbered, sanitised and collision-free")
{
    using namespace rrs::regionexport;

    // Numbering: one-based, padded to two digits (wider past 99).
    CHECK (baseFileName (1, "Intro") == "01_Intro");
    CHECK (baseFileName (10, "Intro") == "10_Intro");
    CHECK (baseFileName (100, "Intro") == "100_Intro");

    // A space, an illegal file-name character and a control code all become ONE
    // underscore; runs collapse and the separator is trimmed off the ends.
    CHECK (sanitizeLabel ("  Intro  ") == "Intro");
    CHECK (sanitizeLabel ("Song A / B") == "Song_A_B");
    CHECK (sanitizeLabel ("a // b") == "a_b");
    CHECK (sanitizeLabel ("12:30 live") == "12_30_live");
    CHECK (sanitizeLabel ("a\\b:c*d?e\"f<g>h|i") == "a_b_c_d_e_f_g_h_i");
    CHECK (sanitizeLabel ("a\tb") == "a_b");
    CHECK (sanitizeLabel ("a\nb") == "a_b");

    // Unicode is PRESERVED: a Cyrillic title stays readable (and its separators work).
    const auto cyrillic = juce::String::fromUTF8 ("\xd0\x92\xd1\x81\xd1\x82\xd1\x83\xd0\xbf\xd0\xbb\xd0\xb5\xd0\xbd\xd0\xb8\xd0\xb5");
    CHECK (sanitizeLabel (cyrillic) == cyrillic);
    CHECK (sanitizeLabel (cyrillic + " / " + cyrillic) == cyrillic + "_" + cyrillic);

    // Nothing usable falls back to "region".
    CHECK (sanitizeLabel ("") == juce::String (fallbackRegionLabel));
    CHECK (sanitizeLabel ("   ") == juce::String (fallbackRegionLabel));
    CHECK (sanitizeLabel ("///") == juce::String (fallbackRegionLabel));

    // A runaway cm title is capped and never keeps a dangling separator.
    const auto longLabel = sanitizeLabel (juce::String::repeatedString ("Chorus ", 40));
    CHECK (longLabel.length() <= maxLabelLength);
    CHECK_FALSE (longLabel.endsWithChar ('_'));

    // Collisions inside ONE export run get -2, -3, ... before the extension.
    juce::StringArray used;
    CHECK (uniqueFileName (baseFileName (1, sanitizeLabel ("Chorus")), used) == "01_Chorus.wav");
    CHECK (uniqueFileName (baseFileName (1, sanitizeLabel ("Chorus")), used) == "01_Chorus-2.wav");
    CHECK (uniqueFileName (baseFileName (1, sanitizeLabel ("Chorus")), used) == "01_Chorus-3.wav");
    // A different index is a different name, not a collision.
    CHECK (uniqueFileName (baseFileName (2, sanitizeLabel ("Chorus")), used) == "02_Chorus.wav");

    // The full rule, end to end: `NN_<label>.wav`.
    juce::StringArray fresh;
    CHECK (uniqueFileName (baseFileName (3, sanitizeLabel ("Song A/B")), fresh)
           == "03_Song_A_B.wav");

    // Review C2: a degenerate region must never reach the renderer - `WavExportRange`
    // reads `end <= start` as "the WHOLE session", i.e. hours into one file.
    CHECK (isExportableRegion ({ 1.0, 2.0, "A", 0 }));
    CHECK_FALSE (isExportableRegion ({ 1.0, 1.0, "A", 0 }));
    CHECK_FALSE (isExportableRegion ({ 2.0, 1.0, "A", 0 }));
    CHECK_FALSE (isExportableRegion ({ 1.0, 1.0 + 1.0e-12, "A", 0 }));   // sub-tolerance
}

// Review N1: the skipped-region line must CARRY the region name (the string used to be
// two adjacent literals, so it printed "+ span.label +" instead of the label).
TEST_CASE ("region export: the skipped-region warning names the region")
{
    using namespace rrs::regionexport;

    const auto warning = emptyRegionWarning ("Chorus");

    CHECK (warning.startsWith ("warning: skipped (empty region)"));
    CHECK (warning.contains ("Chorus"));
    CHECK (warning.endsWith ("\""));
    CHECK_FALSE (warning.contains ("span.label"));
}

// P4-2 (FR-MST-3): NFC helper — Cyrillic (Й/Ё...), Latin with diacritics,
// Hangul (algorithmic), mixed text; already-NFC text is unchanged and unknown
// code points are never corrupted.
TEST_CASE ("unicode NFC: Cyrillic, Latin, Hangul compose and unknown code points survive")
{
    using rrs::nfc::normalize;

    auto fromPoints = [] (std::initializer_list<juce::juce_wchar> points)
    {
        juce::String text;

        for (auto cp : points)
            text += juce::String::charToString (cp);

        return text;
    };

    CHECK (normalize (juce::String()).isEmpty());

    // Already NFC stays byte-identical.
    const auto alreadyNfc = fromPoints ({ 0x041F, 0x0435, 0x0441, 0x043D, 0x044F });
    CHECK (normalize (alreadyNfc) == alreadyNfc);

    // Cyrillic: Й = И + combining breve, Ё = Е + combining diaeresis (upper/lower).
    CHECK (normalize (fromPoints ({ 0x0418, 0x0306 })) == fromPoints ({ 0x0419 }));
    CHECK (normalize (fromPoints ({ 0x0438, 0x0306 })) == fromPoints ({ 0x0439 }));
    CHECK (normalize (fromPoints ({ 0x0415, 0x0308 })) == fromPoints ({ 0x0401 }));
    CHECK (normalize (fromPoints ({ 0x0435, 0x0308 })) == fromPoints ({ 0x0451 }));
    CHECK (normalize (fromPoints ({ 0x0435, 0x0308, 0x0436 }))
           == fromPoints ({ 0x0451, 0x0436 }));

    // Latin: é, ü, Å, Ž (Latin-1 Supplement and Latin Extended-A).
    CHECK (normalize (fromPoints ({ 0x0065, 0x0301 })) == fromPoints ({ 0x00E9 }));
    CHECK (normalize (fromPoints ({ 0x0075, 0x0308 })) == fromPoints ({ 0x00FC }));
    CHECK (normalize (fromPoints ({ 0x0041, 0x030A })) == fromPoints ({ 0x00C5 }));
    CHECK (normalize (fromPoints ({ 0x007A, 0x030C })) == fromPoints ({ 0x017E }));
    CHECK (normalize (fromPoints ({ 0x005A, 0x030C })) == fromPoints ({ 0x017D }));

    // Hangul: L+V+T -> 한 (U+D55C), L+V -> 가 (U+AC00).
    CHECK (normalize (fromPoints ({ 0x1112, 0x1161, 0x11AB })) == fromPoints ({ 0xD55C }));
    CHECK (normalize (fromPoints ({ 0x1100, 0x1161 })) == fromPoints ({ 0xAC00 }));

    // Cyrillic Izhitsa with double grave (U+0476/0477 = 0474/0475 + U+030F).
    CHECK (normalize (fromPoints ({ 0x0474, 0x030F })) == fromPoints ({ 0x0476 }));
    CHECK (normalize (fromPoints ({ 0x0475, 0x030F })) == fromPoints ({ 0x0477 }));

    // Canonical ordering: cedilla (ccc 202) sorts before acute (ccc 230).
    CHECK (normalize (fromPoints ({ 0x0063, 0x0301, 0x0327 }))
           == fromPoints ({ 0x00E7, 0x0301 }));

    // Unknown combining mark (outside the known blocks) is preserved verbatim and
    // does not stop a supported sequence from composing.
    CHECK (normalize (fromPoints ({ 0x0418, 0x0306, 0x05B0 }))
           == fromPoints ({ 0x0419, 0x05B0 }));

    // Invalid UTF-8: the strict decoder rejects malformed byte sequences
    // (truncated, overlong, surrogate) and `normalize` returns its input string
    // untouched. NOTE: the public normalize(juce::String) receives an already
    // valid JUCE String (juce::String is always valid UTF-8), so the early-return
    // path is verified directly on `detail::decodeUtf8` raw bytes.
    {
        const char invalidBytes[] = { '\xC3', '\x28', '\xFF', '\0' };
        const char overlongBytes[] = { '\xC0', '\xAF', '\0' };
        const char surrogateBytes[] = { '\xED', '\xA0', '\x80', '\0' };
        const char truncatedBytes[] = { '\xE2', '\x82', '\0' };
        std::vector<std::uint32_t> decoded;
        CHECK_FALSE (rrs::nfc::detail::decodeUtf8 (invalidBytes, 3, decoded));
        CHECK_FALSE (rrs::nfc::detail::decodeUtf8 (overlongBytes, 2, decoded));
        CHECK_FALSE (rrs::nfc::detail::decodeUtf8 (surrogateBytes, 3, decoded));
        CHECK_FALSE (rrs::nfc::detail::decodeUtf8 (truncatedBytes, 2, decoded));
        CHECK (rrs::nfc::detail::decodeUtf8 ("ok", 2, decoded));

        // Whatever JUCE decoded from those bytes is a valid String; normalize is
        // a no-op on it (no replacement / corruption).
        const auto invalidString = juce::String::fromUTF8 (invalidBytes, 3);
        CHECK (normalize (invalidString) == invalidString);
    }

    // Combining classes match UnicodeData (checked against unicodedata):
    // 0346 bridge above 230, 035D/035E/0360/0361 double marks 234,
    // 035C/035F/0362 233, 0345 240, 0334 1, 0327 202, 0301 230,
    // 034F/0488/0489 are ccc 0 (starters); other used blocks are exact too.
    CHECK (rrs::nfc::detail::combiningClass (0x0301) == 230);
    CHECK (rrs::nfc::detail::combiningClass (0x0327) == 202);
    CHECK (rrs::nfc::detail::combiningClass (0x0334) == 1);
    CHECK (rrs::nfc::detail::combiningClass (0x0345) == 240);
    CHECK (rrs::nfc::detail::combiningClass (0x0346) == 230);
    CHECK (rrs::nfc::detail::combiningClass (0x034F) == 0);
    CHECK (rrs::nfc::detail::combiningClass (0x035C) == 233);
    CHECK (rrs::nfc::detail::combiningClass (0x035D) == 234);
    CHECK (rrs::nfc::detail::combiningClass (0x035E) == 234);
    CHECK (rrs::nfc::detail::combiningClass (0x035F) == 233);
    CHECK (rrs::nfc::detail::combiningClass (0x0360) == 234);
    CHECK (rrs::nfc::detail::combiningClass (0x0361) == 234);
    CHECK (rrs::nfc::detail::combiningClass (0x0362) == 233);
    CHECK (rrs::nfc::detail::combiningClass (0x0483) == 230);
    CHECK (rrs::nfc::detail::combiningClass (0x0488) == 0);
    CHECK (rrs::nfc::detail::combiningClass (0x0489) == 0);
    CHECK (rrs::nfc::detail::combiningClass (0x1AB5) == 220);
    CHECK (rrs::nfc::detail::combiningClass (0x1DF6) == 232);
    CHECK (rrs::nfc::detail::combiningClass (0x20E8) == 220);
    CHECK (rrs::nfc::detail::combiningClass (0xFE27) == 220);

    // Canonical ordering + composition with 0334 (ccc 1): it sorts before the
    // acute (230) and does not block a + acute -> á; 0328 (ccc 202) sorts before
    // the acute and composes to ą (U+0105), leaving the acute after it.
    CHECK (normalize (fromPoints ({ 0x0061, 0x0301, 0x0334 }))
           == fromPoints ({ 0x00E1, 0x0334 }));
    CHECK (normalize (fromPoints ({ 0x0061, 0x0301, 0x0328 }))
           == fromPoints ({ 0x0105, 0x0301 }));

    // Mixed text: a decomposed Cyrillic word + a decomposed Latin letter.
    const auto mixed = fromPoints ({ 0x041F, 0x0435, 0x0441, 0x043D, 0x044F, 0x0020,
                                     0x0435, 0x0308, 0x0020, 0x0045, 0x0301 });
    CHECK (normalize (mixed) == fromPoints ({ 0x041F, 0x0435, 0x0441, 0x043D, 0x044F,
                                              0x0020, 0x0451, 0x0020, 0x00C9 }));

    // Unknown code points (emoji, CJK) are copied through verbatim.
    const auto exotic = fromPoints ({ 0x1F3B5, 0x4E2D, 0x6587 });
    CHECK (normalize (exotic) == exotic);
    const auto exoticMixed = fromPoints ({ 0x0418, 0x0306, 0x1F3B5 });
    CHECK (normalize (exoticMixed) == fromPoints ({ 0x0419, 0x1F3B5 }));
}

// P4-2 (FR-MST-3): region file names and report labels are NFC — an NFD label
// typed on macOS and its NFC spelling produce the same sanitised name and a
// collision (`-2`) by NFC comparison; existing naming rules are unchanged.
TEST_CASE ("region export: NFC-normalised Cyrillic labels keep names and collisions")
{
    using namespace rrs::regionexport;

    auto fromPoints = [] (std::initializer_list<juce::juce_wchar> points)
    {
        juce::String text;

        for (auto cp : points)
            text += juce::String::charToString (cp);

        return text;
    };

    const auto nfdYo = fromPoints ({ 0x0435, 0x0308 });   // е + diaeresis
    const auto nfcYo = fromPoints ({ 0x0451 });           // ё
    const auto nfdY = fromPoints ({ 0x0418, 0x0306 });    // И + breve
    const auto nfcY = fromPoints ({ 0x0419 });            // Й
    CHECK (nfdYo != nfcYo);

    CHECK (sanitizeLabel (nfdYo) == nfcYo);
    CHECK (sanitizeLabel (nfcYo) == nfcYo);
    CHECK (sanitizeLabel (nfdY) == nfcY);
    CHECK (sanitizeLabel (nfdY + " / Song A") == nfcY + "_Song_A");

    // Existing rules are unchanged.
    CHECK (sanitizeLabel ("Song A / B") == "Song_A_B");
    CHECK (sanitizeLabel ("  Intro  ") == "Intro");

    // Collisions are compared in NFC: NFD then NFC spelling gets `-2`.
    juce::StringArray used;
    CHECK (uniqueFileName (baseFileName (1, sanitizeLabel (nfdY)), used)
           == "01_" + nfcY + ".wav");
    CHECK (uniqueFileName (baseFileName (1, sanitizeLabel (nfcY)), used)
           == "01_" + nfcY + "-2.wav");
    // A raw NFD base passed straight to uniqueFileName still collides.
    CHECK (uniqueFileName ("01_" + nfdY, used) == "01_" + nfcY + "-3.wav");

    // Unknown code points survive sanitisation (only whitespace/illegal become `_`).
    const auto exotic = fromPoints ({ 0x1F3B5, 0x0020, 0x0418, 0x0306 });
    CHECK (sanitizeLabel (exotic) == fromPoints ({ 0x1F3B5, 0x005F, 0x0419 }));
}

// P4-2 (FR-MST-2/7): `--normalise-lufs` / `--true-peak` / `--plain-render` are
// only valid with a render flag (`--export-session` / `--export-regions`); the
// plain-vs-mastering conflict stays forbidden.
TEST_CASE ("export CLI: mastering flags require a render flag")
{
    using namespace rrs::exportcli;

    auto flags = [] (bool session, bool regions, bool normalise, bool truePeak, bool plain)
    {
        RenderFlags value;
        value.exportSession = session;
        value.exportRegions = regions;
        value.normaliseLufs = normalise;
        value.truePeak = truePeak;
        value.plainRender = plain;
        return value;
    };

    // Valid: no mastering flag at all, or a render flag present.
    CHECK (validateRenderFlags ({}).ok);
    CHECK (validateRenderFlags (flags (true, false, true, false, false)).ok);
    CHECK (validateRenderFlags (flags (false, true, false, true, false)).ok);
    CHECK (validateRenderFlags (flags (true, false, true, true, false)).ok);
    CHECK (validateRenderFlags (flags (true, false, false, false, true)).ok);
    CHECK (validateRenderFlags (flags (false, true, false, false, true)).ok);

    // No render flag: error (exit 2) and the message names the actual flags.
    {
        const auto result = validateRenderFlags (flags (false, false, true, false, false));
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--normalise-lufs"));
        CHECK (result.error.contains ("need --export-session or --export-regions"));
    }
    {
        const auto result = validateRenderFlags (flags (false, false, false, true, false));
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--true-peak"));
        CHECK (result.error.contains ("need --export-session or --export-regions"));
    }
    {
        const auto result = validateRenderFlags (flags (false, false, false, false, true));
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--plain-render"));
        CHECK (result.error.contains ("need --export-session or --export-regions"));
    }
    {
        const auto result = validateRenderFlags (flags (false, false, true, true, true));
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--normalise-lufs"));
        CHECK (result.error.contains ("--true-peak"));
        CHECK (result.error.contains ("--plain-render"));
    }

    // Plain render still cannot be combined with normalise/true-peak.
    {
        const auto result = validateRenderFlags (flags (true, false, true, false, true));
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("cannot be combined"));
    }
    {
        const auto result = validateRenderFlags (flags (false, true, false, true, true));
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("cannot be combined"));
    }

    // The raw argument-list helper (called by main() BEFORE --version and every
    // early headless mode): a mastering flag next to --measure / --list-plugins /
    // --version / a selftest is rejected by the same rule.
    {
        const auto result = validateRenderFlagsFromArgs (
            juce::StringArray { "--measure", "x.wav", "--normalise-lufs", "-14" });
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--normalise-lufs"));
        CHECK (result.error.contains ("need --export-session or --export-regions"));
    }
    CHECK_FALSE (validateRenderFlagsFromArgs (
        juce::StringArray { "--list-plugins", "--plain-render" }).ok);
    CHECK_FALSE (validateRenderFlagsFromArgs (
        juce::StringArray { "--version", "--true-peak", "-1" }).ok);
    CHECK (validateRenderFlagsFromArgs (juce::StringArray { "--version" }).ok);
    CHECK (validateRenderFlagsFromArgs (
        juce::StringArray { "--open-project", "x", "--export-session", "a.wav",
                            "--normalise-lufs", "-14" }).ok);
    CHECK_FALSE (validateRenderFlagsFromArgs (
        juce::StringArray { "--export-session", "a.wav", "--plain-render",
                            "--normalise-lufs", "-14" }).ok);
}

// P4-2 review: the Cancel button's decision per lifecycle stage (pure, unit-tested
// without a GUI): done = files already installed -> success; failed = queued
// completion carries the real error; live render/cancel = cancel + cleanup.
TEST_CASE ("wav export cancel decision: done is success, failed waits, live render cancels (P4-2)")
{
    using namespace rrs;

    CHECK (wavCancelDecisionFor (WavRenderStage::done)
           == WavCancelDecision::finishAsSuccess);
    CHECK (wavCancelDecisionFor (WavRenderStage::failed)
           == WavCancelDecision::waitForCompletion);
    CHECK (wavCancelDecisionFor (WavRenderStage::rendering)
           == WavCancelDecision::cancelAndReportCancelled);
    CHECK (wavCancelDecisionFor (WavRenderStage::measuring)
           == WavCancelDecision::cancelAndReportCancelled);
    CHECK (wavCancelDecisionFor (WavRenderStage::cancelled)
           == WavCancelDecision::cancelAndReportCancelled);

    // Post-join re-read (delta review): a render that FAILED between the pre-cancel
    // read and the join must deliver its real error through the queued completion
    // (never masked as "Cancelled"); `done` finishes as success; a real cancel
    // cleans up and reports cancelled.
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::rendering, WavRenderStage::failed)
           == WavCancelDecision::waitForCompletion);
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::measuring, WavRenderStage::failed)
           == WavCancelDecision::waitForCompletion);
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::failed, WavRenderStage::failed)
           == WavCancelDecision::waitForCompletion);
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::rendering, WavRenderStage::done)
           == WavCancelDecision::finishAsSuccess);
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::done, WavRenderStage::done)
           == WavCancelDecision::finishAsSuccess);
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::rendering, WavRenderStage::cancelled)
           == WavCancelDecision::cancelAndReportCancelled);
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::measuring, WavRenderStage::cancelled)
           == WavCancelDecision::cancelAndReportCancelled);
    CHECK (wavCancelDecisionAfterJoin (WavRenderStage::cancelled, WavRenderStage::cancelled)
           == WavCancelDecision::cancelAndReportCancelled);
}

TEST_CASE ("region export UI outcome: actual result beats the cancel flag (P4-2)")
{
    using namespace rrs::regionexportui;

    CHECK (isRegionExportCancelledError ("Cancelled"));
    CHECK (isRegionExportCancelledError ("error: 01_Song.wav: Cancelled"));
    CHECK_FALSE (isRegionExportCancelledError ("Cancelled by device"));
    CHECK_FALSE (isRegionExportCancelledError ("error: 01_Song.wav: disk full"));

    // Written file and no errors -> Success (even when Cancel was clicked in UI:
    // the panel no longer feeds its flag into this classification).
    CHECK (classifyRegionExportOutcome (juce::StringArray {}, 1)
           == RegionExportOutcomeKind::success);

    // A user cancel (the exporter's Cancelled entry, nothing written) -> Cancelled.
    CHECK (classifyRegionExportOutcome (juce::StringArray { "error: 01_Song.wav: Cancelled" }, 0)
           == RegionExportOutcomeKind::cancelled);
    CHECK (classifyRegionExportOutcome (juce::StringArray { "Cancelled" }, 0)
           == RegionExportOutcomeKind::cancelled);

    // A real failure while Cancel was clicked -> Error (never masked as cancelled).
    CHECK (classifyRegionExportOutcome (juce::StringArray { "error: 01_Song.wav: disk full" }, 0)
           == RegionExportOutcomeKind::error);
    CHECK (classifyRegionExportOutcome (
               juce::StringArray { "error: 01_Song.wav: disk full",
                                   "error: 01_Song.wav: Cancelled" },
               0)
           == RegionExportOutcomeKind::error);
    CHECK (classifyRegionExportOutcome (juce::StringArray { "error: 01_Song.wav: disk full" }, 1)
           == RegionExportOutcomeKind::error);

    // Nothing written and no error is not a success/cancel.
    CHECK (classifyRegionExportOutcome (juce::StringArray {}, 0)
           == RegionExportOutcomeKind::error);
}

// P4-2 (FR-MST-3): 1-based `--tracks` numbers become 0-based engine indices for
// a session/region render, and the cue-return tracks are always added so sends
// from the selected tracks reach their returns.
TEST_CASE ("track selection: 1-based CLI numbers map to engine indices and include return closure")
{
    using namespace rrs::exportsel;

    std::vector<int> indices;
    juce::String error;

    CHECK (mapTrackSelection ({ 1, 2, 7 }, 8, { 6, 5 }, indices, error));
    CHECK (error.isEmpty());
    REQUIRE (indices.size() == 4);
    CHECK (indices[0] == 0);
    CHECK (indices[1] == 1);
    CHECK (indices[2] == 6);
    CHECK (indices[3] == 5);   // return added; already-selected 6 not duplicated

    // A return track that is already selected is not duplicated.
    CHECK (mapTrackSelection ({ 2 }, 3, { 2 }, indices, error));
    REQUIRE (indices.size() == 2);
    CHECK (indices[0] == 1);
    CHECK (indices[1] == 2);

    CHECK (mapTrackSelection ({ 3 }, 3, { 2 }, indices, error));
    REQUIRE (indices.size() == 1);
    CHECK (indices[0] == 2);

    // No cue mixes: just the selected indices.
    CHECK (mapTrackSelection ({ 2 }, 3, {}, indices, error));
    REQUIRE (indices.size() == 1);
    CHECK (indices[0] == 1);

    // Out-of-range return indices are ignored.
    CHECK (mapTrackSelection ({ 1 }, 3, { 3, -1, 99 }, indices, error));
    REQUIRE (indices.size() == 1);
    CHECK (indices[0] == 0);

    // Empty selection is "no selection" (not an error).
    CHECK_FALSE (mapTrackSelection ({}, 3, { 2 }, indices, error));
    CHECK (error.isEmpty());
    CHECK (indices.empty());

    // A number outside 1..N is a usage error and yields no indices.
    CHECK_FALSE (mapTrackSelection ({ 1, 0 }, 3, { 2 }, indices, error));
    CHECK (error.contains ("track 0 does not exist (1..3)"));
    CHECK (indices.empty());

    error.clear();
    CHECK_FALSE (mapTrackSelection ({ 4 }, 3, { 2 }, indices, error));
    CHECK (error.contains ("track 4 does not exist (1..3)"));
    CHECK (indices.empty());

    CHECK_FALSE (mapTrackSelection ({ 1 }, 0, {}, indices, error));
    CHECK (error.contains ("track 1 does not exist (1..0)"));
}

// Owner request 2026-12-15 (R7): the live region scenes follow the playhead - the
// "region at a time" lookup is pure, so its edges are pinned here.
TEST_CASE ("live scenes: the playhead lands in the region that covers it")
{
    using namespace rrs::mixscene;

    // A [0, 1), B [1, 2) (touching A), C [3, 4) (gap [2, 3)), D point-like [5, 5.5).
    const std::vector<RegionWindow> regions { { 11, 0.0, 1.0 }, { 22, 1.0, 2.0 },
                                              { 33, 3.0, 4.0 }, { 44, 5.0, 5.5 } };

    CHECK (regionAt (regions, 0.0) == 11);     // at the start: inside
    CHECK (regionAt (regions, 0.5) == 11);     // inside
    CHECK (regionAt (regions, 1.0) == 22);     // touching boundary: the LATER region
    CHECK (regionAt (regions, 1.5) == 22);
    CHECK (regionAt (regions, 2.0) == 0);      // at the end: outside (half-open)
    CHECK (regionAt (regions, 2.5) == 0);      // gap between B and C
    CHECK (regionAt (regions, 3.0) == 33);
    CHECK (regionAt (regions, 3.99) == 33);
    CHECK (regionAt (regions, 4.0) == 0);
    CHECK (regionAt (regions, 5.0) == 44);
    CHECK (regionAt (regions, 5.5) == 0);
    CHECK (regionAt (regions, 100.0) == 0);
    CHECK (regionAt (regions, -1.0) == 0);     // before everything

    CHECK (regionAt ({}, 1.0) == 0);
}

// Owner request 2026-12-15: the region/range/track selection of the export flags is
// parsed by pure helpers so a typo fails as a usage error BEFORE anything is opened.
TEST_CASE ("export selection: --range, --tracks and --region parsing")
{
    using namespace rrs::exportsel;

    double start = 0.0;
    double end = -1.0;

    CHECK (parseRange ("0.5:2.25", start, end));
    CHECK (start == doctest::Approx (0.5));
    CHECK (end == doctest::Approx (2.25));

    CHECK (parseRange (" 10 : 12 ", start, end));
    CHECK (start == doctest::Approx (10.0));

    // Strict: no swap, no negative, no garbage, no empty half.
    CHECK_FALSE (parseRange ("2:1", start, end));
    CHECK_FALSE (parseRange ("1:1", start, end));
    CHECK_FALSE (parseRange ("-1:2", start, end));
    CHECK_FALSE (parseRange ("1:", start, end));
    CHECK_FALSE (parseRange (":2", start, end));
    CHECK_FALSE (parseRange ("1:2:3", start, end));
    CHECK_FALSE (parseRange ("a:b", start, end));
    CHECK_FALSE (parseRange ("", start, end));

    std::vector<int> tracks;

    CHECK (parseTrackList ("1,2,7", tracks));
    REQUIRE ((int) tracks.size() == 3);
    CHECK (tracks[0] == 1);
    CHECK (tracks[1] == 2);
    CHECK (tracks[2] == 7);

    CHECK (parseTrackList (" 3 , 1 ", tracks));
    REQUIRE ((int) tracks.size() == 2);
    CHECK (tracks[0] == 3);
    CHECK (tracks[1] == 1);

    CHECK (parseTrackList ("2,2,3", tracks));       // duplicates collapse
    CHECK ((int) tracks.size() == 2);

    CHECK_FALSE (parseTrackList ("0", tracks));
    CHECK_FALSE (parseTrackList ("-1", tracks));
    CHECK_FALSE (parseTrackList ("1,a", tracks));
    CHECK_FALSE (parseTrackList ("1,,2", tracks));
    CHECK_FALSE (parseTrackList ("", tracks));
    CHECK_FALSE (parseTrackList ("1.5", tracks));

    const std::vector<RegionRef> regions { { "Intro", 0.0, 1.0 }, { "Verse", 1.0, 3.0 } };

    CHECK (resolveRegion (regions, "1") == 0);      // 1-based position
    CHECK (resolveRegion (regions, "2") == 1);
    CHECK (resolveRegion (regions, "3") == -1);     // out of range: NOT a label
    CHECK (resolveRegion (regions, "0") == -1);
    CHECK (resolveRegion (regions, "Verse") == 1);  // exact label
    CHECK (resolveRegion (regions, " Verse ") == 1);
    CHECK (resolveRegion (regions, "verse") == -1); // labels are exact (case matters)
    CHECK (resolveRegion (regions, "nope") == -1);
    CHECK (resolveRegion ({}, "1") == -1);
}

// Owner decision 2026-12-14 (option 3, second half): the pinned engine's OWN effects
// need no binaries, so a mix can be built where nothing is installed. The catalogue is
// pure data (stable recipe ids) and is what both the browser and the recipe validate
// against - a Tracktion rename upstream must fail HERE, not silently in a mix.
TEST_CASE ("built-in effects: the studio catalogue is stable and complete")
{
    using namespace rrs::builtin;

    // EIGHT: the IR plugin is in the engine's sources but not REGISTERED by the pinned
    // PluginManager, so it must not be catalogued (review C11 - a dead row in the browser
    // and a promise the "available" list could not keep).
    CHECK (effects().size() == 8);

    juce::StringArray ids, displayNames, xmlNames;

    for (auto& type : effects())
    {
        CHECK (type.typeId.isNotEmpty());
        CHECK (type.displayName.isNotEmpty());
        CHECK (type.xmlTypeName.isNotEmpty());
        CHECK_FALSE (ids.contains (type.typeId));
        CHECK_FALSE (displayNames.contains (type.displayName));
        CHECK_FALSE (xmlNames.contains (type.xmlTypeName));

        ids.add (type.typeId);
        displayNames.add (type.displayName);
        xmlNames.add (type.xmlTypeName);
    }

    // The ids a recipe may name (stable; never renumbered or reused).
    for (auto id : { "reverb", "delay", "chorus", "phaser", "eq", "compressor",
                     "lowpass", "pitchshift" })
        CHECK (ids.contains (id));

    CHECK_FALSE (ids.contains ("ir"));
    CHECK (find ("ir") == nullptr);

    // The engine's plugin type names, pinned exactly (a rename upstream breaks here).
    CHECK (find ("eq")->xmlTypeName == "4bandEq");
    CHECK (find ("pitchshift")->xmlTypeName == "pitchShifter");
    CHECK (find ("lowpass")->xmlTypeName == "lowpass");
    CHECK (findByXmlTypeName ("impulseResponse") == nullptr);   // not registered upstream

    // Ids are case-insensitive and trimmed; an unknown one is nullptr (not a guess).
    CHECK (find ("REVERB") != nullptr);
    CHECK (find (" reverb ")->typeId == "reverb");
    CHECK (find ("nope") == nullptr);

    // Type names are unique, and the engine's own nodes are NOT built-in effects.
    CHECK (findByXmlTypeName ("4bandEq")->typeId == "eq");
    CHECK (findByXmlTypeName ("volume") == nullptr);
    CHECK (findByXmlTypeName ("auxsend") == nullptr);
    CHECK (findByXmlTypeName ("level") == nullptr);

    CHECK (availableIds().contains ("reverb"));
    CHECK (availableIds().contains ("pitchshift"));
    CHECK (availableIds().contains (", "));
    CHECK_FALSE (availableIds().contains ("ir"));
    CHECK_FALSE (availableIds().contains ("impulse"));
}

// FX guidance catalogue: every built-in type has an entry, the human conversions
// round-trip, and every explicit typical/neutral value is sane (independent of the
// live engine ranges, which the integration test checks against the real plugin).
TEST_CASE ("fx guidance: every built-in has norms and conversions round-trip")
{
    using namespace rrs::fxguide;

    CHECK (catalogue().size() == rrs::builtin::effects().size());

    for (auto& type : rrs::builtin::effects())
    {
        const auto* list = guidanceFor (type.typeId);
        REQUIRE (list != nullptr);

        for (auto& entry : *list)
        {
            CHECK (entry.key.isNotEmpty());
            CHECK (entry.label.isNotEmpty());
            CHECK (entry.hint.isNotEmpty());
            CHECK (std::isfinite (entry.typicalLow));
            CHECK (std::isfinite (entry.typicalHigh));
            CHECK (entry.typicalLow <= entry.typicalHigh);
            CHECK (std::isfinite (entry.neutral));
        }
    }

    // Chorus and Phaser expose no automatable parameters in the pinned engine.
    REQUIRE (guidanceFor ("chorus") != nullptr);
    REQUIRE (guidanceFor ("phaser") != nullptr);
    CHECK (guidanceFor ("chorus")->empty());
    CHECK (guidanceFor ("phaser")->empty());

    for (auto id : { "reverb", "delay", "eq", "compressor", "lowpass", "pitchshift" })
    {
        const auto* list = guidanceFor (id);
        REQUIRE (list != nullptr);
        CHECK_FALSE (list->empty());
    }

    // compressor threshold: linear gain <-> dB
    const auto threshold = resolve ("compressor", "threshold", "Threshold");
    CHECK (threshold.scale == Scale::GainToDb);
    CHECK (threshold.toDisplay (0.5f) == doctest::Approx (-6.0206f).epsilon (0.001));
    for (float raw : { 0.01f, 0.05f, 0.25f, 0.5f, 1.0f })
        CHECK (threshold.fromDisplay (threshold.toDisplay (raw))
               == doctest::Approx (raw).epsilon (0.0001));
    CHECK (threshold.format (dbToGain (-18.0f)).contains ("dB"));

    // compressor ratio: 1/raw <-> "N:1"
    const auto ratio = resolve ("compressor", "ratio", "Ratio");
    CHECK (ratio.scale == Scale::InverseRatio);
    CHECK (ratio.toDisplay (0.25f) == doctest::Approx (4.0f));
    for (float raw : { 0.1f, 0.25f, 0.5f, 0.8f })
        CHECK (ratio.fromDisplay (ratio.toDisplay (raw))
               == doctest::Approx (raw).epsilon (0.0001));
    CHECK (ratio.format (0.5f) == "2.0:1");
    CHECK (ratio.format (0.0f).contains ("INF"));
    CHECK (formatTypical (ratio) == "2.0:1 - 4.0:1");

    // delay mix: proportion <-> percent
    const auto mix = resolve ("delay", "mix proportion", "Mix proportion");
    CHECK (mix.scale == Scale::Percent);
    CHECK (mix.toDisplay (0.3f) == doctest::Approx (30.0f));
    CHECK (mix.fromDisplay (mix.toDisplay (0.3f)) == doctest::Approx (0.3f));

    // linear identity
    const auto freq = resolve ("lowpass", "frequency", "Frequency");
    CHECK (freq.scale == Scale::Linear);
    CHECK (freq.toDisplay (4000.0f) == doctest::Approx (4000.0f));
    CHECK (freq.fromDisplay (4000.0f) == doctest::Approx (4000.0f));

    // EQ keys match the engine's displayed names (the paramIDs carry an old
    // "Low-pass"/"High-pass" typo for the shelves; resolve checks both).
    CHECK (resolve ("eq", "Low-pass freq", "Low-shelf freq").label == "Low shelf freq");
    CHECK (resolve ("eq", "High-pass gain", "High-shelf gain").label == "High shelf gain");

    // Neutral override vs live default, and the fallback for unknown params.
    CHECK (neutralFor (threshold, 0.77f) == doctest::Approx (threshold.neutral));
    CHECK (neutralFor (threshold, 0.77f) != doctest::Approx (0.77f));

    const auto fallback = resolve ("reverb", "mystery", "Mystery");
    CHECK (fallback.label == "Mystery");
    CHECK_FALSE (fallback.hasTypical);
    CHECK_FALSE (fallback.hasNeutral);
    CHECK (fallback.hint.isEmpty());
    CHECK (neutralFor (fallback, 0.42f) == doctest::Approx (0.42f));
}

// Owner request 2026-12-14: a mix applies headlessly from a JSON recipe. The parser is
// STRICT on purpose (a silently misapplied mix is worse than a refusal): wrong schema
// version, a coerced number, an out-of-range value, a typo in a key and a 0-based track
// number are all errors that name the field.
TEST_CASE ("mix recipe: the v1 parser is strict about versions, ranges and typos")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 3;
    Recipe recipe;
    juce::String error;

    // --- a valid, full recipe parses field by field ---------------------------
    {
        const auto json = R"({
            "version": 1,
            "masterGainDb": -3.0,
            "tracks": [ { "index": 1, "gainDb": -6.5, "pan": -0.25, "mute": true, "solo": true } ],
            "buses":  [ { "name": "Reverb", "returnGainDb": -8.0,
                          "plugins": [ { "vendor": "Vendor", "name": "Hall", "optional": true } ] } ],
            "sends":  [ { "trackIndex": 2, "bus": "Reverb", "levelDb": -10.0, "enabled": true } ],
            "plugins": [ { "trackIndex": 3, "vendor": "Vendor", "name": "Comp" } ]
        })";

        REQUIRE (parse (json, numTracks, recipe, error));
        INFO (error.toStdString());
        CHECK (recipe.version == 1);
        REQUIRE (recipe.masterGainDb.has_value());
        CHECK (*recipe.masterGainDb == doctest::Approx (-3.0));
        REQUIRE (recipe.tracks.size() == 1);
        CHECK (recipe.tracks[0].index == 1);
        REQUIRE (recipe.tracks[0].gainDb.has_value());
        CHECK (*recipe.tracks[0].gainDb == doctest::Approx (-6.5));
        REQUIRE (recipe.tracks[0].pan.has_value());
        CHECK (*recipe.tracks[0].pan == doctest::Approx (-0.25));
        REQUIRE (recipe.tracks[0].mute.has_value());
        CHECK (*recipe.tracks[0].mute);
        REQUIRE (recipe.tracks[0].solo.has_value());
        CHECK (*recipe.tracks[0].solo);
        REQUIRE (recipe.buses.size() == 1);
        CHECK (recipe.buses[0].name == "Reverb");
        REQUIRE (recipe.buses[0].returnGainDb.has_value());
        CHECK (*recipe.buses[0].returnGainDb == doctest::Approx (-8.0));
        REQUIRE (recipe.buses[0].plugins.size() == 1);
        CHECK (recipe.buses[0].plugins[0].optional == true);
        REQUIRE (recipe.sends.size() == 1);
        CHECK (recipe.sends[0].trackIndex == 2);
        CHECK (recipe.sends[0].bus == "Reverb");
        REQUIRE (recipe.sends[0].levelDb.has_value());
        CHECK (*recipe.sends[0].levelDb == doctest::Approx (-10.0));
        REQUIRE (recipe.sends[0].enabled.has_value());
        CHECK (*recipe.sends[0].enabled);
        REQUIRE (recipe.plugins.size() == 1);
        CHECK (recipe.plugins[0].trackIndex == 3);
        CHECK (recipe.plugins[0].plugin.vendor == "Vendor");
        CHECK (recipe.plugins[0].plugin.name == "Comp");
        // `optional` defaults to FALSE: a missing plugin then fails the run.
        CHECK (recipe.plugins[0].plugin.optional == false);
    }

    // Everything except `version` is optional: the smallest valid recipe is empty.
    {
        REQUIRE (parse (R"({ "version": 1 })", numTracks, recipe, error));
        CHECK_FALSE (recipe.masterGainDb.has_value());
        CHECK (recipe.tracks.empty());
        CHECK (recipe.buses.empty());
        CHECK (recipe.sends.empty());
        CHECK (recipe.plugins.empty());
    }

    auto rejects = [&] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;

        const auto accepted = parse (json, numTracks, ignored, message);

        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    // Broken JSON / not an object / missing or wrong version.
    rejects ("{ ", "must be a JSON object");
    rejects ("[]", "must be a JSON object");
    rejects (R"({ "masterGainDb": 0.0 })", "version");
    rejects (R"({ "version": 6 })", "unsupported");
    rejects (R"({ "version": "1" })", "not an integer");
    rejects (R"({ "version": 1.5 })", "not an integer");

    // Numbers are never coerced from a bool or a string.
    rejects (R"({ "version": 1, "masterGainDb": true })", "masterGainDb");
    rejects (R"({ "version": 1, "masterGainDb": "-3" })", "masterGainDb");

    // Ranges.
    rejects (R"({ "version": 1, "masterGainDb": 12.5 })", "masterGainDb");
    rejects (R"({ "version": 1, "masterGainDb": -60.5 })", "masterGainDb");
    rejects (R"({ "version": 1, "tracks": [ { "index": 1, "gainDb": -61 } ] })", "gainDb");
    rejects (R"({ "version": 1, "tracks": [ { "index": 1, "pan": 1.01 } ] })", "pan");
    rejects (R"({ "version": 1, "sends": [ { "trackIndex": 1, "bus": "R", "levelDb": 13 } ] })", "levelDb");
    rejects (R"({ "version": 1, "buses": [ { "name": "R", "returnGainDb": -70 } ] })", "returnGainDb");

    // Unknown keys: a typo must not be swallowed (`gain` instead of `gainDb`).
    rejects (R"({ "version": 1, "gainDb": 0 })", "unknown key");
    rejects (R"({ "version": 1, "tracks": [ { "index": 1, "gain": 0 } ] })", "unknown key");
    rejects (R"({ "version": 1, "sends": [ { "trackIndex": 1, "bus": "R", "lvl": 0 } ] })", "unknown key");
    rejects (R"({ "version": 1, "buses": [ { "name": "R", "return": 0 } ] })", "unknown key");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N", "opt": true } ] })", "unknown key");

    // 1-BASED track numbers: 0 and numTracks + 1 are both refused.
    rejects (R"({ "version": 1, "tracks": [ { "index": 0 } ] })", "1-based");
    rejects (R"({ "version": 1, "tracks": [ { "index": 4 } ] })", "outside 1 .. 3");
    rejects (R"({ "version": 1, "sends": [ { "trackIndex": 0, "bus": "R" } ] })", "1-based");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 4, "vendor": "V", "name": "N" } ] })", "outside 1 .. 3");

    // Required strings may not be empty; booleans must be booleans.
    rejects (R"({ "version": 1, "buses": [ { "name": "" } ] })", "name");
    rejects (R"({ "version": 1, "sends": [ { "trackIndex": 1, "bus": "" } ] })", "bus");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "vendor": "", "name": "N" } ] })", "vendor");
    rejects (R"({ "version": 1, "tracks": [ { "index": 1, "mute": 1 } ] })", "mute");
    rejects (R"({ "version": 1, "tracks": [ { "index": 1, "solo": "yes" } ] })", "solo");
    rejects (R"({ "version": 1, "buses": "Reverb" })", "must be an array");

    // --- automation: track volume curves (v1 is volume only) --------------------
    {
        const auto json = R"({ "version": 1,
            "automation": [
                { "trackIndex": 2, "points": [ { "time": 0.0, "db": 3.0 },
                                               { "time": 1.5, "db": -6.0, "curve": -0.5 } ] }
            ] })";

        REQUIRE (parse (json, numTracks, recipe, error));
        REQUIRE (recipe.automation.size() == 1);
        CHECK (recipe.automation[0].trackIndex == 2);
        REQUIRE (recipe.automation[0].points.size() == 2);
        CHECK (recipe.automation[0].points[0].timeSeconds == doctest::Approx (0.0));
        CHECK (recipe.automation[0].points[0].gainDb == doctest::Approx (3.0));
        CHECK (recipe.automation[0].points[0].curve == doctest::Approx (0.0));   // default
        CHECK (recipe.automation[0].points[1].curve == doctest::Approx (-0.5));

        // The pure entry check agrees with the parser (used before any mutation).
        CHECK (automationEntryError (recipe.automation[0], numTracks).isEmpty());
        CHECK (automationEntryError (recipe.automation[0], 1).contains ("outside 1 .. 1"));
    }

    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 1.0, "db": 0.0 }, { "time": 0.5, "db": 0.0 } ] } ] })",
             "must not go backwards");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": -1.0, "db": 0.0 } ] } ] })", "must be >= 0");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 0.0, "db": -61.0 } ] } ] })", "outside");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 0.0, "db": 13.0 } ] } ] })", "outside");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 0.0, "db": 0.0, "curve": 1.5 } ] } ] })", "outside");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 0.0, "db": 0.0, "curve": -1.5 } ] } ] })", "outside");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 0.0, "db": "loud" } ] } ] })", "not a number");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": true, "db": 0.0 } ] } ] })", "not a number");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 0.0, "db": 0.0, "gain": 1 } ] } ] })", "unknown key");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [
                 { "time": 0.0, "db": 0.0 } ], "param": "volume" } ] })", "unknown key");
    // An EMPTY points list is VALID: it clears the track's volume automation.
    {
        REQUIRE (parse (R"({ "version": 1, "automation": [ { "trackIndex": 2, "points": [] } ] })",
                        numTracks, recipe, error));
        REQUIRE (recipe.automation.size() == 1);
        CHECK (recipe.automation[0].trackIndex == 2);
        CHECK (recipe.automation[0].points.empty());
        CHECK (automationEntryError (recipe.automation[0], numTracks).isEmpty());
    }

    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1 } ] })", "missing");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": {} } ] })",
             "must be an array");
    rejects (R"({ "version": 1, "automation": {} })", "must be an array");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 0, "points": [
                 { "time": 0.0, "db": 0.0 } ] } ] })", "1-based");
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 4, "points": [
                 { "time": 0.0, "db": 0.0 } ] } ] })", "outside 1 .. 3");

    // --- masterPlugins: BUILT-IN effects on the master bus (FR-MM-8) -------------
    {
        const auto json = R"({ "version": 1,
            "masterPlugins": [ { "builtin": "compressor",
                                 "params": { "threshold": 0.1, "ratio": 0.2 } },
                               { "builtin": "eq" } ] })";

        REQUIRE (parse (json, numTracks, recipe, error));
        REQUIRE (recipe.masterPlugins.size() == 2);
        CHECK (recipe.masterPlugins[0].builtin == "compressor");
        REQUIRE (recipe.masterPlugins[0].params.size() == 2);
        CHECK (recipe.masterPlugins[0].params[0].first == "threshold");
        CHECK (recipe.masterPlugins[0].params[0].second == doctest::Approx (0.1));
        CHECK (recipe.masterPlugins[1].builtin == "eq");
        CHECK (recipe.masterPlugins[1].params.empty());
    }

    rejects (R"({ "version": 1, "masterPlugins": [ { "builtin": "nope" } ] })",
             "unknown built-in");
    rejects (R"({ "version": 1, "masterPlugins": [ { "vendor": "V", "name": "N" } ] })",
             "master entries take builtin + params only");
    rejects (R"({ "version": 1, "masterPlugins": [ { "builtin": "compressor", "optional": true } ] })",
             "master entries take builtin + params only");
    rejects (R"({ "version": 1, "masterPlugins": [ { "params": {} } ] })", "missing");
    rejects (R"({ "version": 1, "masterPlugins": [ { "builtin": "compressor", "params": [] } ] })",
             "must be an object");
    rejects (R"({ "version": 1, "masterPlugins": [ { "builtin": "compressor",
                 "params": { "threshold": "hot" } } ] })", "not a number");
    rejects (R"({ "version": 1, "masterPlugins": {} })", "must be an array");

    // --- built-in effects: `builtin` XOR vendor/name, params only for built-ins ---
    {
        const auto json = R"({ "version": 1,
            "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                           "params": { "wet level": 0.25, "room size": 0.6 } } ] })";

        REQUIRE (parse (json, numTracks, recipe, error));

        REQUIRE (recipe.plugins.size() == 1);
        const auto& reference = recipe.plugins[0].plugin;

        CHECK (reference.isBuiltin());
        CHECK (reference.builtin == "reverb");
        CHECK_FALSE (reference.optional);
        CHECK (reference.vendor.isEmpty());
        REQUIRE (reference.params.size() == 2);
        CHECK (reference.params[0].first == "wet level");
        CHECK (reference.params[0].second == doctest::Approx (0.25));
    }

    // A bus plugin takes `builtin` the same way (no trackIndex inside the bus list).
    {
        const auto json = R"({ "version": 1,
            "buses": [ { "name": "R", "plugins": [ { "builtin": "delay" } ] } ] })";

        REQUIRE (parse (json, numTracks, recipe, error));
        CHECK (recipe.buses[0].plugins[0].builtin == "delay");
    }

    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                                              "vendor": "V", "name": "N" } ] })",
             "cannot be combined");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "builtin": "nope" } ] })",
             "unknown built-in");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1 } ] })",
             "needs either builtin");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "params": { "x": 1 } } ] })",
             "only a built-in");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                                              "params": { "wet level": "loud" } } ] })",
             "not a number");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                                              "params": [] } ] })",
             "must be an object");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "builtin": true } ] })",
             "must be a string");
}

// Headless apply-mix must scan the plugin list first, but ONLY when the recipe names a
// plugin (a scan walks every plugin directory). The decision is pure and covered here.
TEST_CASE ("mix recipe: only a recipe that names a plugin needs the scan")
{
    using namespace rrs::mixrecipe;

    CHECK_FALSE (needsPluginScan (Recipe {}));

    // Faders, pans, mute, a bus and a send: still no plugin anywhere.
    Recipe plain;
    plain.version = 1;
    plain.masterGainDb = -3.0;
    plain.tracks.push_back ({ 1, -6.0, std::nullopt, std::nullopt, std::nullopt });
    plain.buses.push_back ({ "Reverb", -8.0, {} });
    plain.sends.push_back ({ 2, "Reverb", -10.0, true });
    CHECK_FALSE (needsPluginScan (plain));

    // A plugin on a BUS needs it just as much as one on a track.
    auto busWithPlugin = plain;
    busWithPlugin.buses[0].plugins.push_back ({ "Vendor", "Hall", true });
    CHECK (needsPluginScan (busWithPlugin));

    Recipe trackPlugin;
    trackPlugin.version = 1;
    trackPlugin.plugins.push_back ({ 1, { "Vendor", "Comp", false } });
    CHECK (needsPluginScan (trackPlugin));

    // ... and an empty `plugins` array is still nothing to resolve.
    Recipe emptyList;
    emptyList.version = 1;
    emptyList.buses.push_back ({ "Reverb", std::nullopt, {} });
    CHECK_FALSE (needsPluginScan (emptyList));

    // A BUILT-IN effect ships with the engine: it needs no scan at all.
    Recipe builtinOnly;
    builtinOnly.version = 1;
    PluginRef builtinRef;
    builtinRef.builtin = "reverb";
    builtinOnly.plugins.push_back ({ 1, builtinRef });
    CHECK_FALSE (needsPluginScan (builtinOnly));

    Recipe busBuiltin;
    busBuiltin.version = 1;
    busBuiltin.buses.push_back ({ "Reverb", std::nullopt, { builtinRef } });
    CHECK_FALSE (needsPluginScan (busBuiltin));

    // ... while one external next to it does.
    busBuiltin.buses[0].plugins.push_back ({ "Vendor", "Comp", true, {}, {} });
    CHECK (needsPluginScan (busBuiltin));
}

// Mix recipe v2 (external plugin state in scenes): the parser accepts v1 and v2,
// keeps v1 strict (no `ordinal`/`state`, no external `params`) and validates the
// v2-only fields before anything is applied.
TEST_CASE ("mix recipe: v2 parses external state and refuses it in v1")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 3;
    Recipe recipe;
    juce::String error;

    juce::MemoryBlock bytes;
    const unsigned char sample[] = { 1, 2, 3, 4 };
    bytes.replaceAll (sample, sizeof (sample));
    const auto stateB64 = encodePluginStateBase64 (bytes);
    CHECK (stateB64 == "AQIDBA==");

    // --- v2: external plugin with ordinal + state on track, bus and master ------
    {
        const auto json = juce::String (R"({ "version": 2,
            "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                           "optional": true, "ordinal": 1, "state": ")")
                         + stateB64 + R"(" } ],
            "buses": [ { "name": "R", "plugins": [ { "vendor": "V", "name": "Reverb",
                           "ordinal": 0, "state": "AQIDBA==" } ] } ],
            "masterPlugins": [ { "vendor": "MV", "name": "MN", "ordinal": 2,
                                 "state": "AQIDBA==" },
                               { "builtin": "compressor", "params": { "ratio": 0.5 } } ]
        })";

        INFO (error.toStdString());
        REQUIRE (parse (json, numTracks, recipe, error));
        CHECK (recipe.version == 2);
        REQUIRE (recipe.plugins.size() == 1);
        CHECK (recipe.plugins[0].plugin.vendor == "V");
        CHECK (recipe.plugins[0].plugin.name == "N");
        CHECK (recipe.plugins[0].plugin.optional);
        CHECK (recipe.plugins[0].plugin.ordinal == 1);
        CHECK (recipe.plugins[0].plugin.state == stateB64);
        REQUIRE (recipe.buses.size() == 1);
        REQUIRE (recipe.buses[0].plugins.size() == 1);
        CHECK (recipe.buses[0].plugins[0].ordinal == 0);
        CHECK (recipe.buses[0].plugins[0].state == "AQIDBA==");
        REQUIRE (recipe.masterPlugins.size() == 2);
        CHECK (recipe.masterPlugins[0].vendor == "MV");
        CHECK (recipe.masterPlugins[0].name == "MN");
        CHECK (recipe.masterPlugins[0].ordinal == 2);
        CHECK (recipe.masterPlugins[0].state == "AQIDBA==");
        CHECK_FALSE (recipe.masterPlugins[0].optional);
        CHECK (recipe.masterPlugins[1].builtin == "compressor");

        juce::MemoryBlock decoded;
        juce::String decodeError;
        CHECK (decodePluginStateBase64 (recipe.plugins[0].plugin.state, decoded, decodeError));
        CHECK (decoded.getSize() == 4);

        // The JUCE MemoryBlock encoding is accepted as well (existing Edit state).
        const auto juceEncoded = bytes.toBase64Encoding();
        CHECK (decodePluginStateBase64 (juceEncoded, decoded, decodeError));
        CHECK (decoded.getSize() == 4);
    }

    auto rejects = [&] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;

        const auto accepted = parse (json, numTracks, ignored, message);

        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    // --- v1 stays strict: ordinal/state and external params are refused ----------
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "ordinal": 1 } ] })", "version 2");
    // builtin + ordinal is "only applies to external", even in a v1 document
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                                              "ordinal": 0 } ] })", "external");
    // duplicate slot regardless of vendor/name (different plugins, same ordinal)
    rejects (R"({ "version": 2, "plugins": [
                 { "trackIndex": 1, "vendor": "V1", "name": "N1", "ordinal": 0 },
                 { "trackIndex": 1, "vendor": "V2", "name": "N2", "ordinal": 0 } ] })",
             "duplicate");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "state": "AQIDBA==" } ] })", "version 2");
    rejects (R"({ "version": 1, "buses": [ { "name": "R", "plugins": [
                 { "vendor": "V", "name": "N", "state": "AQIDBA==" } ] } ] })", "version 2");
    rejects (R"({ "version": 1, "masterPlugins": [ { "vendor": "V", "name": "N" } ] })",
             "master entries take builtin + params only");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "params": { "x": 1 } } ] })",
             "only a built-in");
    rejects (R"({ "version": 6 })", "unsupported");

    // --- v1 keeps the old sequential semantics: two DIFFERENT external plugins in
    // one scope are allowed even though neither names an ordinal; identical
    // identities remain duplicates.
    {
        Recipe v1Two;
        REQUIRE (parse (R"({ "version": 1, "plugins": [
                    { "trackIndex": 1, "vendor": "V", "name": "A" },
                    { "trackIndex": 1, "vendor": "V", "name": "B" } ],
                    "buses": [ { "name": "R", "plugins": [
                    { "vendor": "V", "name": "C" },
                    { "vendor": "V", "name": "D" } ] } ] })",
                       numTracks, v1Two, error));
        CHECK (v1Two.plugins.size() == 2);
        CHECK_FALSE (v1Two.plugins[0].plugin.ordinal.specified);
        CHECK_FALSE (v1Two.plugins[1].plugin.ordinal.specified);
        CHECK (v1Two.plugins[0].plugin.ordinal.value == 0);
        CHECK (v1Two.plugins[1].plugin.ordinal.value == 1);
        REQUIRE (v1Two.buses.size() == 1);
        CHECK (v1Two.buses[0].plugins[0].ordinal.value == 0);
        CHECK (v1Two.buses[0].plugins[1].ordinal.value == 1);
        CHECK (toJson (v1Two).contains ("\"version\": 1"));
        CHECK_FALSE (toJson (v1Two).contains ("ordinal"));

        // A second identical identity without ordinals is still a duplicate.
        rejects (R"({ "version": 1, "plugins": [
                    { "trackIndex": 1, "vendor": "V", "name": "A" },
                    { "trackIndex": 1, "vendor": "V", "name": "A" } ] })", "duplicate");
    }

    // v2 without explicit ordinals gets implicit sequential ordinals; different
    // identities in one scope remain valid, explicit ordinals keep slot uniqueness.
    {
        Recipe v2Implicit;
        REQUIRE (parse (R"({ "version": 2, "masterPlugins": [
                    { "vendor": "V", "name": "A" },
                    { "vendor": "V", "name": "B" } ] })",
                       numTracks, v2Implicit, error));
        REQUIRE (v2Implicit.masterPlugins.size() == 2);
        CHECK (v2Implicit.masterPlugins[0].ordinal.value == 0);
        CHECK (v2Implicit.masterPlugins[1].ordinal.value == 1);
        CHECK_FALSE (v2Implicit.masterPlugins[1].ordinal.specified);
    }

    // --- v2 field rules ----------------------------------------------------------
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                                              "ordinal": 1 } ] })", "external");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                                              "state": "AQIDBA==" } ] })", "external");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "ordinal": 1 } ] })",
             "vendor and name");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "params": { "x": 1 } } ] })",
             "only a built-in");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "ordinal": -1 } ] })", "non-negative");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "ordinal": 1.5 } ] })", "non-negative");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "state": 123 } ] })", "string");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "state": "" } ] })", "empty");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "state": "not base64!!!" } ] })", "invalid");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "state": "2097153." } ] })", "too large");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N",
                                              "bogus": 1 } ] })", "unknown key");
    rejects (R"({ "version": 2, "masterPlugins": [ { "builtin": "compressor",
                                                     "ordinal": 1 } ] })", "external");

    // Duplicate external (scope, vendor, name, ordinal) is refused; a different
    // ordinal or another track is fine.
    rejects (R"({ "version": 2, "plugins": [
                 { "trackIndex": 1, "vendor": "V", "name": "N" },
                 { "trackIndex": 1, "vendor": "V", "name": "N" } ] })", "duplicate");
    rejects (R"({ "version": 2, "buses": [ { "name": "R", "plugins": [
                 { "vendor": "V", "name": "N" },
                 { "vendor": "V", "name": "N" } ] } ] })", "duplicate");
    rejects (R"({ "version": 2, "masterPlugins": [
                 { "vendor": "V", "name": "N" },
                 { "vendor": "V", "name": "N" } ] })", "duplicate");
    {
        REQUIRE (parse (R"({ "version": 2, "plugins": [
                    { "trackIndex": 1, "vendor": "V", "name": "N", "ordinal": 0 },
                    { "trackIndex": 1, "vendor": "V", "name": "N", "ordinal": 1 },
                    { "trackIndex": 2, "vendor": "V", "name": "N", "ordinal": 0 } ] })",
                       numTracks, recipe, error));
        CHECK (recipe.plugins.size() == 3);
    }
}

// Writer rule: a capture without external state stays a v1 document (byte-identical
// schema); version 2 appears only when an external entry carries state or ordinal > 0.
TEST_CASE ("mix recipe: toJson writes version 2 only for external state or ordinal")
{
    using namespace rrs::mixrecipe;

    // Built-in only -> version 1.
    {
        Recipe recipe;
        recipe.version = 2;   // writer decides by content, not by the field
        PluginRef reverb;
        reverb.builtin = "reverb";
        reverb.params.emplace_back ("wet level", 0.25);
        recipe.plugins.push_back ({ 1, reverb });
        PluginRef comp;
        comp.builtin = "compressor";
        recipe.masterPlugins.push_back (comp);

        const auto json = toJson (recipe);
        CHECK (json.contains ("\"version\": 1"));
        CHECK_FALSE (json.contains ("\"version\": 2"));
    }

    // External without state and ordinal 0 -> still version 1 (v1-compatible).
    {
        Recipe recipe;
        recipe.plugins.push_back ({ 1, { "Vendor", "Comp", false } });
        const auto json = toJson (recipe);
        CHECK (json.contains ("\"version\": 1"));
        CHECK_FALSE (json.contains ("ordinal"));
        CHECK_FALSE (json.contains ("state"));
    }

    // External with state -> version 2 and the state round-trips.
    {
        Recipe recipe;
        PluginRef ref;
        ref.vendor = "Vendor";
        ref.name = "Comp";
        ref.ordinal = 2;
        ref.state = "AQIDBA==";
        ref.optional = true;
        recipe.plugins.push_back ({ 1, ref });

        const auto json = toJson (recipe);
        CHECK (json.contains ("\"version\": 2"));
        CHECK (json.contains ("\"ordinal\": 2"));
        CHECK (json.contains ("\"state\": \"AQIDBA==\""));

        Recipe parsed;
        juce::String error;
        REQUIRE (parse (json, 3, parsed, error));
        INFO (error.toStdString());
        REQUIRE (parsed.plugins.size() == 1);
        CHECK (parsed.plugins[0].plugin.ordinal == 2);
        CHECK (parsed.plugins[0].plugin.state == "AQIDBA==");
        CHECK (parsed.plugins[0].plugin.optional);
    }

    // Ordinal > 0 alone (no state) -> version 2; master external state -> version 2.
    {
        Recipe recipe;
        Recipe parsed;
        juce::String error;

        recipe.masterPlugins.push_back ({ "MV", "MN", true });
        recipe.masterPlugins[0].ordinal = 1;
        const auto ordinalJson = toJson (recipe);
        CHECK (ordinalJson.contains ("\"version\": 2"));
        REQUIRE (parse (ordinalJson, 3, parsed, error));
        CHECK (parsed.masterPlugins[0].ordinal == 1);
        CHECK (parsed.masterPlugins[0].optional);

        Recipe withState;
        PluginRef masterRef;
        masterRef.vendor = "MV";
        masterRef.name = "MN";
        masterRef.state = "AQIDBA==";
        withState.masterPlugins.push_back (masterRef);
        const auto stateJson = toJson (withState);
        CHECK (stateJson.contains ("\"version\": 2"));
        REQUIRE (parse (stateJson, 3, parsed, error));
        CHECK (parsed.masterPlugins.size() == 1);
        CHECK (parsed.masterPlugins[0].state == "AQIDBA==");
    }
}

// Master external entries need the plugin scan too; built-in master effects never do.
TEST_CASE ("mix recipe: a master external plugin needs the scan")
{
    using namespace rrs::mixrecipe;

    Recipe builtinMaster;
    builtinMaster.version = 2;
    PluginRef comp;
    comp.builtin = "compressor";
    builtinMaster.masterPlugins.push_back (comp);
    CHECK_FALSE (needsPluginScan (builtinMaster));

    Recipe externalMaster;
    externalMaster.version = 2;
    PluginRef ext;
    ext.vendor = "Vendor";
    ext.name = "Limiter";
    ext.state = "AQIDBA==";
    ext.ordinal = 1;
    externalMaster.masterPlugins.push_back (ext);
    CHECK (needsPluginScan (externalMaster));
}

// Base64 state validation bounds and canonical padding: exact 2 MiB is accepted,
// 2 MiB + 1 (standard base64 and JUCE MemoryBlock form) is rejected, and tolerant
// decoders cannot smuggle non-canonical padding like "AA=A".
TEST_CASE ("mix recipe: plugin state base64 cap, canonical padding and invalids")
{
    using namespace rrs::mixrecipe;

    // Exact cap is accepted.
    juce::MemoryBlock exact ((size_t) maxPluginStateBytes, true);
    const auto exactEncoded = encodePluginStateBase64 (exact);
    CHECK (exactEncoded.isNotEmpty());

    juce::MemoryBlock decoded;
    juce::String error;
    CHECK (decodePluginStateBase64 (exactEncoded, decoded, error));
    INFO (error.toStdString());
    CHECK ((int) decoded.getSize() == maxPluginStateBytes);

    // One byte over the cap (standard base64) is refused.
    juce::MemoryBlock over ((size_t) maxPluginStateBytes + 1, true);
    const auto overEncoded = encodePluginStateBase64 (over);
    CHECK_FALSE (decodePluginStateBase64 (overEncoded, decoded, error));
    CHECK (error.containsIgnoreCase ("too large"));

    // JUCE MemoryBlock form over the cap is refused without decoding it.
    CHECK_FALSE (decodePluginStateBase64 ("2097153.", decoded, error));
    CHECK (error.containsIgnoreCase ("too large"));

    // Canonical padding only: "AA=A" decodes in some tolerant implementations but is
    // not canonical (re-encoding gives "AAA=").
    CHECK_FALSE (decodePluginStateBase64 ("AA=A", decoded, error));
    CHECK (error.containsIgnoreCase ("invalid"));
    CHECK_FALSE (decodePluginStateBase64 ("AAA", decoded, error));
    CHECK_FALSE (decodePluginStateBase64 ("", decoded, error));

    // JUCE MemoryBlock form: re-encoding must reproduce the exact text too.
    juce::MemoryBlock fourBytes (4, true);
    const auto juceCanonical = fourBytes.toBase64Encoding();
    CHECK (decodePluginStateBase64 (juceCanonical, decoded, error));
    CHECK (decoded.getSize() == 4);

    auto nonCanonical = juceCanonical;
    nonCanonical = nonCanonical.substring (0, nonCanonical.length() - 1) + "D";   // trailing padding bits
    CHECK_FALSE (decodePluginStateBase64 (nonCanonical, decoded, error));
    CHECK (error.containsIgnoreCase ("invalid"));
}

// Review B1: ONE definition of "an offline render owns the Edit" is shared by every
// guard (buttons, shortcuts, menu actions, the Markup panel asking permission). The
// predicate is pure, so the truth table - especially the region render, which used to
// slip through - is checked without a GUI.
TEST_CASE ("edit lock: any render - including a region render - locks the Edit")
{
    using namespace rrs::editlock;

    CHECK_FALSE (editActionsLocked (false, false, false));

    // A full session export, a stems batch, and the Markup panel's region render each
    // lock on their own: the region case is what review B1 was about.
    CHECK (editActionsLocked (true, false, false));
    CHECK (editActionsLocked (false, true, false));
    CHECK (editActionsLocked (false, false, true));
    CHECK (editActionsLocked (true, true, true));
    CHECK (editActionsLocked (false, true, true));
    CHECK_FALSE (editActionsLocked (false, false, false, false));
    CHECK (editActionsLocked (false, false, false, true));
    CHECK (editActionsLocked (true, false, false, true));

    // The enable states derive straight from it: no Edit actions while locked.
    for (int mask = 0; mask < 8; ++mask)
    {
        const bool locked = editActionsLocked ((mask & 1) != 0, (mask & 2) != 0,
                                               (mask & 4) != 0);
        const bool editActionsEnabled = /* session */ true && ! locked;

        CHECK (editActionsEnabled == (mask == 0));
    }
}

// The lock is only as good as its LIST: `MainComponent::refreshTransportUi` disables
// exactly these child panels while a render runs (each one writes to the Edit through
// the Session and saves it itself). The list is data so dropping an entry - and thereby
// silently re-opening authoring during a render - cannot pass unnoticed.
TEST_CASE ("edit lock: every panel that writes to the Edit is on the lock list")
{
    using namespace rrs::editlock;

    juce::StringArray listed;

    for (auto* panel : lockedPanels)
        listed.add (panel);

    CHECK (listed.size() == 7);
    CHECK (listed.contains ("inputs-tracks"));   // input/track model + save
    CHECK (listed.contains ("markup"));          // marker/region authoring + save
    CHECK (listed.contains ("piano-roll"));      // MIDI edits + save
    CHECK (listed.contains ("routing"));         // sends/submixes + save
    CHECK (listed.contains ("plugins"));         // insert/remove/presets + save
    CHECK (listed.contains ("fx"));              // built-in insert/remove/params + save
    CHECK (listed.contains ("automation"));      // automation lane point edits + save (P2-1d)
}

//==============================================================================
// Owner bug (Mac + XR18): the device was opened with JUCE's DEFAULT input count
// (2), so inputs 14/15/16 never reached the callback — dead meters and the wrong
// channel recorded. The plan must open enough channels for the model, and the raw
// tap must meter exactly those slots.
TEST_CASE ("input channel plan opens and meters the model's high channels (14/15/16)")
{
    using namespace rrs::input_device;

    InputTrackModel model;

    std::vector<rrs::InputSource> sources;

    for (int i = 1; i <= 18; ++i)
    {
        rrs::InputSource source;
        source.hardwareInput = i;
        source.enabled = (i == 14 || i == 15 || i == 16);
        sources.push_back (source);
    }

    model.setInputs (sources);

    CHECK (highestReferencedChannel (model) == 16);

    // 18 physical channels, input 16 needed -> open 16 (channels 1..16), never the
    // stereo default of 2.
    const auto open = inputChannelsToOpen (18, highestReferencedChannel (model));
    CHECK (open == 16);
    CHECK (open > 2);

    const auto mask = inputChannelMask (open);
    CHECK (mask[0]);
    CHECK (mask[13]);        // input 14
    CHECK (mask[14]);        // input 15
    CHECK (mask[15]);        // input 16
    CHECK_FALSE (mask[16]);  // input 17 not needed

    // Clamp to what the card exposes; never open the input side when no input is
    // referenced.
    CHECK (inputChannelsToOpen (2, 16) == 2);
    CHECK (inputChannelsToOpen (18, 0) == 0);

    // The raw tap meters exactly the slots the device delivers: a signal on
    // hardware channels 14/15/16 lands on slots 13/14/15 (what the dead meters
    // used to miss when only 2 channels were open).
    InputLevels levels;
    constexpr int channels = 16;
    constexpr int frames = 8;
    std::vector<std::array<float, frames>> storage ((size_t) channels);
    std::vector<const float*> pointers ((size_t) channels);

    for (int ch = 0; ch < channels; ++ch)
    {
        storage[(size_t) ch].fill (0.0f);
        pointers[(size_t) ch] = storage[(size_t) ch].data();
    }

    for (int ch = 13; ch <= 15; ++ch)
        storage[(size_t) ch].fill (0.25f + 0.25f * (float) (ch - 13));

    for (int ch = 0; ch < channels; ++ch)
        levels.push (ch, &pointers[(size_t) ch], 1, frames);

    CHECK (levels.peekPeak (12) == doctest::Approx (0.0f));
    CHECK (levels.peekPeak (13) == doctest::Approx (0.25f));
    CHECK (levels.peekPeak (14) == doctest::Approx (0.50f));
    CHECK (levels.peekPeak (15) == doctest::Approx (0.75f));
}

//==============================================================================
// R3/the timeline freeze: a take freezes the USER's current span (not a whole-
// session re-fit) and keeps it while the session length grows, so the recorded
// wave stays on fixed pixels ("content used to squeeze while recording").
TEST_CASE ("take freeze keeps the user's span unchanged while the take grows")
{
    using namespace rrs::timeline_view;

    // The user is zoomed in: origin 5 s, span 8 s (NOT the whole-session fit).
    const Window user { 5.0, 8.0 };
    constexpr juce::int64 takeId = 0x4321;
    constexpr double takeStart = 5.5;

    TakeFrozenWindow tracker;

    // Take starts (the window begins at the user's origin; the start is inside).
    const auto first = tracker.updateWithWindow (true, true, takeId, takeStart, 5.6, user);
    CHECK (tracker.isFrozen());
    CHECK (first.spanSeconds == doctest::Approx (user.spanSeconds));
    CHECK (first.originSeconds == doctest::Approx (user.originSeconds));

    // The session length grows from 9 to 40 s while recording: the span MUST NOT
    // change (that re-fit squeezed the already-recorded wave).
    for (double end = 6.0; end <= 11.0; end += 1.0)
    {
        const auto w = tracker.updateWithWindow (true, true, takeId, takeStart, end, user);
        CHECK (w.spanSeconds == doctest::Approx (user.spanSeconds));
    }

    // Head leaves the right edge: one WHOLE page, same span, never a re-scale.
    const auto paged = tracker.updateWithWindow (true, true, takeId, takeStart, 20.0, user);
    CHECK (paged.spanSeconds == doctest::Approx (user.spanSeconds));
    CHECK (paged.originSeconds > user.originSeconds);

    // Stop releases it: the PANNED window is handed out once, flagged for adoption
    // (D3 — no jump back to where the take started), then the user's base view.
    const auto released = tracker.updateWithWindow (false, false, 0, 0.0, 0.0, user);
    CHECK_FALSE (tracker.isFrozen());
    CHECK (tracker.justReleased());
    CHECK (released.spanSeconds == doctest::Approx (user.spanSeconds));
    CHECK (released.originSeconds == doctest::Approx (paged.originSeconds));

    const auto settled = tracker.updateWithWindow (false, false, 0, 0.0, 0.0, user);
    CHECK_FALSE (tracker.justReleased());
    CHECK (settled.originSeconds == doctest::Approx (user.originSeconds));
}

//==============================================================================
// JIT: the time <-> x mapping and the frozen window. The arrangement used to re-fit
// the whole timeline (whose length grows with the transport) on every frame, which
// re-scaled every x — the already-recorded wave slid left. `timeline_view::xForTime`
// takes an explicit window, so a frozen window keeps a fixed time on a fixed pixel
// no matter how the "length" changes.
TEST_CASE ("timeline mapping keeps a frozen window stable (JIT)")
{
    using namespace rrs::timeline_view;

    const juce::Rectangle<int> area { 0, 0, 1000, 40 };

    // The classic mapping: the whole timeline fitted, so the SAME time sits on
    // DIFFERENT pixels as the length grows (the drift the owner saw).
    CHECK (xForTime (2.0, fromLength (10.0), area) != xForTime (2.0, fromLength (12.0), area));

    // A frozen window: the same time stays on exactly the same pixel, and the
    // fractional positions map linearly across the span.
    const Window frozen { 0.0, 10.0 };
    CHECK (xForTime (2.0, frozen, area) == xForTime (2.0, frozen, area));
    CHECK (xForTime (0.0, frozen, area) < xForTime (5.0, frozen, area));
    CHECK (xForTime (5.0, frozen, area) < xForTime (10.0, frozen, area));

    // Origin shifts (a page flip) move everything by exactly the mapped page width and
    // do NOT change the scale: 5 s stays 5 s away from any other point.
    const Window page2 { 10.0, 10.0 };
    const auto pageWidth = xForTime (10.0, frozen, area) - xForTime (0.0, frozen, area);
    CHECK (xForTime (5.0, page2, area) == xForTime (5.0 + 10.0, frozen, area) - pageWidth);
    CHECK (xForTime (12.0, page2, area) - xForTime (10.0, page2, area)
           == xForTime (2.0, frozen, area) - xForTime (0.0, frozen, area));

    // Round-trip inside the window, and clamping outside it.
    for (const auto t : { 0.0, 1.0, 3.5, 7.25, 9.99 })
        CHECK (timeForX (xForTime (t, frozen, area), frozen, area) == doctest::Approx (t).epsilon (0.01));

    CHECK (xForTime (-5.0, frozen, area) == xForTime (0.0, frozen, area));      // left clamp
    CHECK (xForTime (50.0, frozen, area) == xForTime (10.0, frozen, area));     // right clamp
    CHECK (timeForX (area.getX() - 100, frozen, area) == doctest::Approx (0.0));
    CHECK (timeForX (area.getRight() + 100, frozen, area) == doctest::Approx (10.0));

    // Degenerate windows never divide by zero or return NaN.
    const Window empty { 0.0, 0.0 };
    CHECK (std::isfinite ((double) xForTime (1.0, empty, area)));
    CHECK (std::isfinite (timeForX (10, empty, area)));

    // The legacy length-only helpers are the same mapping with origin 0.
    CHECK (xForTime (3.0, fromLength (6.0), area) == xForTime (3.0, { 0.0, 6.0 }, area));
}

//==============================================================================
// LW-2: the live take's on-screen geometry. `paint` (drawing) and the mouse handler
// (swallowing a click so it cannot disarm the track and abort the take) share these
// helpers, so what the user sees and what swallows the click cannot disagree.
TEST_CASE ("live take rect and cull match the clip geometry (LW-2)")
{
    using namespace rrs::clipwave;

    const juce::Rectangle<int> band { 0, 40, 400, 52 };

    // The rect uses the clip band's y/height and the mapped x positions; a
    // just-started take still gets the same 3 px minimum a real clip does (so it is
    // visible and its click target exists).
    const auto fresh = liveTakeRect (200, 200, band);
    CHECK (fresh.getX() == 200);
    CHECK (fresh.getY() == 40);
    CHECK (fresh.getWidth() == 3);
    CHECK (fresh.getHeight() == 52);

    const auto grown = liveTakeRect (100, 260, band);
    CHECK (grown.getWidth() == 160);

    // A take running "backwards" (a paused/rewound transport while the take is still
    // open) can never produce a negative or zero width.
    CHECK (liveTakeRect (300, 120, band).getWidth() == 3);

    // The horizontal cull is the same one a real clip gets: visible while any part
    // of the rect lies inside the timeline area.
    const juce::Rectangle<int> timeline { 100, 0, 400, 100 };
    CHECK (liveTakeVisible ({ 100, 0, 10, 10 }, timeline));    // touching the left edge
    CHECK (liveTakeVisible ({ 495, 0, 10, 10 }, timeline));    // touching the right edge
    CHECK (liveTakeVisible ({ 490, 0, 40, 10 }, timeline));    // overlapping the right
    CHECK_FALSE (liveTakeVisible ({ 40, 0, 59, 10 }, timeline));   // ends before it
    CHECK_FALSE (liveTakeVisible ({ 501, 0, 10, 10 }, timeline));  // starts after it

    // The click guard uses the very same rect: a point inside it is swallowed, a
    // point on the lane outside it is not.
    CHECK (grown.contains (juce::Point<int> { 150, 60 }));
    CHECK_FALSE (grown.contains (juce::Point<int> { 420, 60 }));

    // And the band it is built from is the lane's clip strip (paint's own geometry).
    juce::Rectangle<int> nameRow, clipBand;
    rrs::track_lane::splitLane ({ 0, 0, 400, 96 }, nameRow, clipBand);
    const auto fromLane = liveTakeRect (10, 110, clipBand);
    CHECK (fromLane.getY() == clipBand.getY());
    CHECK (fromLane.getHeight() == clipBand.getHeight());
    CHECK (clipBand == juce::Rectangle<int> ({ 0, 0, 400, 96 })
                         .reduced (0, rrs::track_lane::clipInset));
    CHECK (clipBand.contains (nameRow));   // the name overlay is drawn ON TOP of the band
}

//==============================================================================
// Epic 8 phase 2: clip-level live-take detection (a pre-existing clip on an
// armed track must NOT be treated as the take being recorded).
TEST_CASE ("clip live-take detection (Epic 8 phase 2)")
{
    using namespace rrs::clipwave;

    const juce::File a { juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("a.wav") };
    const juce::File b { juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("b.wav") };

    CHECK (isLiveTake (true, true, a, a));       // recording, wave, file matches
    CHECK_FALSE (isLiveTake (true, true, a, b)); // a different clip on the same track
    CHECK_FALSE (isLiveTake (false, true, a, a)); // not recording
    CHECK_FALSE (isLiveTake (true, false, a, a)); // MIDI / non-wave
    CHECK_FALSE (isLiveTake (true, true, a, juce::File())); // no active recording
    CHECK_FALSE (isLiveTake (true, true, juce::File(), a)); // clip has no file
}

//==============================================================================
// Epic 8 phase 1b: the lane control band ("gutter") geometry. Every control is
// laid out inside the left `gutterWidth` px of the lane, in a fixed order, so the
// bands line up into one column and clips start at the same x on every lane.
TEST_CASE ("lane control band geometry (Epic 8 phase 1b)")
{
    using namespace rrs::track_lane;

    CHECK (gutterWidth == 112);

    // Per-height sizes (owner R-A presets 56 / 72 / 96).
    CHECK (controlMetrics (56).arm == 18);
    CHECK (controlMetrics (56).ms == 16);
    CHECK (controlMetrics (56).inputW == 24);
    CHECK (controlMetrics (72).arm == 20);
    CHECK (controlMetrics (72).ms == 18);
    CHECK (controlMetrics (72).inputW == 28);
    CHECK (controlMetrics (96).arm == 20);
    CHECK (controlMetrics (96).inputW == 28);
    CHECK (controlMetrics (56).inputVisible);

    const juce::Rectangle<int> lane { 100, 40, 800, 72 };
    const auto r = computeLaneControlRects (lane);

    // The band is the lane's clip band, left `gutterWidth` px wide.
    CHECK (r.band.getX() == lane.getX());
    CHECK (r.band.getWidth() == gutterWidth);
    CHECK (r.band.getY() == lane.getY() + clipInset);
    CHECK (r.band.getHeight() == lane.getHeight() - 2 * clipInset);

    // Every control sits inside the band, in the fixed arm/mute/solo/input order.
    CHECK (r.band.contains (r.arm));
    CHECK (r.band.contains (r.mute));
    CHECK (r.band.contains (r.solo));
    CHECK (r.band.contains (r.input));
    CHECK (r.arm.getX() < r.mute.getX());
    CHECK (r.mute.getX() < r.solo.getX());
    CHECK (r.solo.getX() < r.input.getX());
    CHECK (r.input.getX() < r.meter.getRight());

    // The clip zone starts exactly at the band's right edge.
    CHECK (r.band.getRight() == lane.getX() + gutterWidth);

    // The band follows the lane's x/hMargin from computeLaneRects (single source).
    const auto lanes = computeLaneRects ({ 0, 0, 900, 600 }, 1);
    REQUIRE (lanes.size() == 1);
    CHECK (computeLaneControlRects (lanes[0]).band.getX() == lanes[0].getX());
    CHECK (lanes[0].getX() == hMargin);
}

//==============================================================================
// Epic 8 phase 1b: x -> control hit-test. The gutter and the clip zone must not
// overlap: a point at/right of the band is the clip zone (none).
TEST_CASE ("lane control hit-test maps x to the right control (Epic 8 phase 1b)")
{
    using namespace rrs::track_lane;

    const juce::Rectangle<int> lane { 100, 40, 800, 72 };
    const auto r = computeLaneControlRects (lane);

    const auto centre = [] (juce::Rectangle<int> rect) { return rect.getCentre(); };

    CHECK (controlAt (lane, true, centre (r.arm)) == LaneControl::arm);
    CHECK (controlAt (lane, true, centre (r.mute)) == LaneControl::mute);
    CHECK (controlAt (lane, true, centre (r.solo)) == LaneControl::solo);
    CHECK (controlAt (lane, true, centre (r.input)) == LaneControl::input);
    CHECK (controlAt (lane, true, centre (r.meter)) == LaneControl::meter);

    // Left pad (inside the band, before the arm) is the empty band.
    CHECK (controlAt (lane, true, { lane.getX() + 1, r.band.getCentreY() }) == LaneControl::band);

    // The first clip-zone pixel is NOT the gutter (it is the timeline).
    CHECK (controlAt (lane, true, { lane.getX() + gutterWidth, r.band.getCentreY() }) == LaneControl::none);
    CHECK (controlAt (lane, true, { lane.getX() - 1, r.band.getCentreY() }) == LaneControl::none);

    // On a playback-only track the input chip / meter are inert (they fall back to
    // the empty band), but mute/solo still work.
    CHECK (controlAt (lane, false, centre (r.input)) == LaneControl::band);
    CHECK (controlAt (lane, false, centre (r.meter)) == LaneControl::band);
    CHECK (controlAt (lane, false, centre (r.mute)) == LaneControl::mute);
}

//==============================================================================
// Epic 8 phase 1b: the gutter column scrolls with the lanes — the control band of
// lane i keeps the same x and shifts by exactly the scroll offset.
TEST_CASE ("gutter and lanes scroll in lockstep (Epic 8 phase 1b)")
{
    using namespace rrs::track_lane;

    const juce::Rectangle<int> area { 0, 0, 900, 600 };
    const auto atTop = computeLaneRects (area, 8, 0);
    const auto scrolled = computeLaneRects (area, 8, 40);
    REQUIRE (atTop.size() == 8);
    REQUIRE (scrolled.size() == 8);

    for (int i = 0; i < 8; ++i)
    {
        const auto bandTop = computeLaneControlRects (atTop[(size_t) i]).band;
        const auto bandScrolled = computeLaneControlRects (scrolled[(size_t) i]).band;

        CHECK (bandTop.getX() == bandScrolled.getX());
        CHECK (bandTop.getHeight() == bandScrolled.getHeight());
        CHECK (bandTop.getY() - bandScrolled.getY() == 40);
    }
}

//==============================================================================
// Epic 8 phase 1b (follow-up): the read-and-clear -> peek meter cache used for
// single-owner metering (MainComponent pumps; mixer strips + lane meters peek).
TEST_CASE ("meter cache stores, peeks (silence before store) and clears (Epic 8 phase 1b)")
{
    struct FakeReading { float db = -100.0f; bool clipped = false; };

    rrs::MeterCache<FakeReading> cache;
    CHECK (cache.size() == 0);

    // Nothing stored yet (or out of range) -> silence.
    CHECK (cache.peek (0).db == doctest::Approx (-100.0f));
    CHECK (cache.peek (5).db == doctest::Approx (-100.0f));
    CHECK (cache.peek (-1).db == doctest::Approx (-100.0f));

    FakeReading r;
    r.db = -6.0f;
    r.clipped = true;
    cache.store (2, r);

    CHECK (cache.peek (2).db == doctest::Approx (-6.0f));
    CHECK (cache.peek (2).clipped);
    // Untouched indices stay silent.
    CHECK (cache.peek (0).db == doctest::Approx (-100.0f));
    CHECK (cache.peek (1).db == doctest::Approx (-100.0f));

    // Overwrite + clear (track-set change / session teardown).
    cache.store (2, FakeReading {});
    CHECK (cache.peek (2).db == doctest::Approx (-100.0f));

    cache.clear();
    CHECK (cache.size() == 0);
    CHECK (cache.peek (2).db == doctest::Approx (-100.0f));
}

//==============================================================================
// RT-1: pure input grouping + channel occupancy (one track = one channel or one
// stereo pair; explicit failures, no silent clamp).
namespace
{
    rrs::TrackInputRequest req (int track, rrs::InputLayout layout, int channel = -1)
    {
        return { track, layout, channel };
    }
}

TEST_CASE ("input grouping: one device per channel on a 4-in interface")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> requests {
        req (0, InputLayout::Mono), req (1, InputLayout::Mono),
        req (2, InputLayout::Mono), req (3, InputLayout::Mono) };

    const auto plan = planInputGrouping (requests, 4);
    REQUIRE (plan.ok);
    REQUIRE (plan.assignments.size() == 4);

    for (int i = 0; i < 4; ++i)
    {
        CHECK (plan.assignments[(size_t) i].trackIndex == i);
        CHECK (plan.assignments[(size_t) i].firstChannel == i);
        CHECK (plan.assignments[(size_t) i].layout == InputLayout::Mono);
    }

    // Cannot hand out more tracks than channels (I3): the 3rd mono track fails.
    const std::vector<TrackInputRequest> tooMany {
        req (0, InputLayout::Mono), req (1, InputLayout::Mono), req (2, InputLayout::Mono) };
    const auto over = planInputGrouping (tooMany, 2);
    CHECK_FALSE (over.ok);
    CHECK (over.error == InputGroupingError::NoFreeChannel);
    CHECK (over.errorTrackIndex == 2);
}

TEST_CASE ("input grouping: a stereo pair keeps two channels on one device")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> requests {
        req (0, InputLayout::Stereo), req (1, InputLayout::Mono), req (2, InputLayout::Mono) };

    const auto plan = planInputGrouping (requests, 4);
    REQUIRE (plan.ok);
    REQUIRE (plan.assignments.size() == 3);

    CHECK (plan.assignments[0].layout == InputLayout::Stereo);
    CHECK (plan.assignments[0].firstChannel == 0);
    CHECK (plan.assignments[1].firstChannel == 2);
    CHECK (plan.assignments[2].firstChannel == 3);

    const auto occ = channelOccupancy (plan.assignments);
    CHECK (occ.at (0) == 0);
    CHECK (occ.at (1) == 0); // the pair belongs to the same track
    CHECK (occ.at (2) == 1);
    CHECK (occ.at (3) == 2);
}

TEST_CASE ("input grouping: default is stereo for 2 and mono-per-channel for >=4")
{
    using namespace rrs;

    CHECK (defaultLayoutForDevice (1) == InputLayout::Mono);
    CHECK (defaultLayoutForDevice (2) == InputLayout::Stereo);
    CHECK (defaultLayoutForDevice (3) == InputLayout::Mono);
    CHECK (defaultLayoutForDevice (4) == InputLayout::Mono);
    CHECK (defaultLayoutForDevice (8) == InputLayout::Mono);

    // Auto on a 2-in device -> one stereo pair (I5).
    const std::vector<TrackInputRequest> twoIn { req (0, InputLayout::Auto) };
    const auto stereoPlan = planInputGrouping (twoIn, 2);
    REQUIRE (stereoPlan.ok);
    REQUIRE (stereoPlan.assignments.size() == 1);
    CHECK (stereoPlan.assignments[0].layout == InputLayout::Stereo);
    CHECK (stereoPlan.assignments[0].firstChannel == 0);

    // Auto on a >=4-in device -> one channel per track (I5).
    const std::vector<TrackInputRequest> fourIn {
        req (0, InputLayout::Auto), req (1, InputLayout::Auto), req (2, InputLayout::Auto) };
    const auto monoPlan = planInputGrouping (fourIn, 4);
    REQUIRE (monoPlan.ok);
    for (int i = 0; i < 3; ++i)
    {
        CHECK (monoPlan.assignments[(size_t) i].layout == InputLayout::Mono);
        CHECK (monoPlan.assignments[(size_t) i].firstChannel == i);
    }
}

TEST_CASE ("input grouping: occupancy reports each channel's owning track")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> requests {
        req (0, InputLayout::Stereo), req (1, InputLayout::Mono) };
    const auto plan = planInputGrouping (requests, 4);
    REQUIRE (plan.ok);

    const auto occ = channelOccupancy (plan.assignments);
    CHECK (occ.size() == 3);
    CHECK (occ.at (0) == 0);
    CHECK (occ.at (1) == 0);
    CHECK (occ.at (2) == 1);

    CHECK_FALSE (isChannelFree (occ, 0));
    CHECK_FALSE (isChannelFree (occ, 1));
    CHECK_FALSE (isChannelFree (occ, 2));
    CHECK (isChannelFree (occ, 3));
    CHECK_FALSE (isChannelFree (occ, -1)); // negative never "free"
}

TEST_CASE ("input grouping: a channel off the device is refused, not clamped")
{
    using namespace rrs;

    // Mono explicit channel beyond the device.
    const std::vector<TrackInputRequest> monoOff { req (0, InputLayout::Mono, 4) };
    const auto a = planInputGrouping (monoOff, 4);
    CHECK_FALSE (a.ok);
    CHECK (a.error == InputGroupingError::ChannelOffDevice);
    CHECK (a.errorTrackIndex == 0);

    // Stereo pair running off the device (channels 3 and 4 on a 4-ch device).
    const std::vector<TrackInputRequest> stereoOff { req (0, InputLayout::Stereo, 3) };
    const auto b = planInputGrouping (stereoOff, 4);
    CHECK_FALSE (b.ok);
    CHECK (b.error == InputGroupingError::ChannelOffDevice);
}

TEST_CASE ("input grouping: stereo is refused when a neighbour channel is taken")
{
    using namespace rrs;

    // Track 0 owns channel 1; track 1 wants a stereo pair on (0,1).
    const std::vector<TrackInputRequest> requests {
        req (0, InputLayout::Mono, 1), req (1, InputLayout::Stereo, 0) };
    const auto plan = planInputGrouping (requests, 4);
    CHECK_FALSE (plan.ok);
    CHECK (plan.error == InputGroupingError::OccupiedNeighbour);
    CHECK (plan.errorTrackIndex == 1);

    // The pure switch check agrees: switching a mono-on-1 track to stereo on 0
    // would take channel 1, owned by track 0.
    const std::vector<SpanOwner> other { SpanOwner { 1, 1, 0 } };
    CHECK (wouldConflictOnSwitchToStereo (0, 4, other));       // channel 1 owned by track 0
    CHECK_FALSE (wouldConflictOnSwitchToStereo (2, 4, other)); // 2-3 is free
    CHECK (wouldConflictOnSwitchToStereo (3, 4, other));       // pair runs off a 4-ch device

    // RT-4: an IDENTICAL span shares — a second stereo pair on 0-1 is not a
    // conflict with an existing 0-1 pair.
    const std::vector<SpanOwner> otherPair { SpanOwner { 0, 2, 0 } };
    CHECK_FALSE (wouldConflictOnSwitchToStereo (0, 4, otherPair));

    // A different-length span on the same start IS a conflict (mono 0 vs pair 0-1).
    const std::vector<SpanOwner> otherMono { SpanOwner { 0, 1, 0 } };
    CHECK (wouldConflictOnSwitchToStereo (0, 4, otherMono));
}

//==============================================================================
// RT-6: the span-aware occupancy check — sharing (RT-4) vs a real conflict.
TEST_CASE ("input occupancy: a span is shared only when it is identical (RT-6)")
{
    using namespace rrs;

    // Track 0 owns channel 1 (mono).
    const std::vector<SpanOwner> other { SpanOwner { 1, 1, 0 } };

    // Free channel (0) — no conflict.
    {
        const auto occ = buildSpanOccupancy (other, 4);
        const auto r = checkSpanOccupancy (0, 1, 4, occ);
        CHECK (r.conflict == SpanConflict::None);
    }

    // Same channel, same length (mono 1 vs mono 1) — sharing, not a conflict.
    {
        const auto occ = buildSpanOccupancy (other, 4);
        const auto r = checkSpanOccupancy (1, 1, 4, occ);
        CHECK (r.conflict == SpanConflict::None);
    }

    // Same start, DIFFERENT length (pair 1-2 vs mono 1) — conflict, owner named.
    {
        const auto occ = buildSpanOccupancy (other, 4);
        const auto r = checkSpanOccupancy (1, 2, 4, occ);
        CHECK (r.conflict == SpanConflict::OwnedByOther);
        CHECK (r.conflictChannel == 1);
        CHECK (r.ownerTrackIndex == 0);
    }

    // A pair whose right channel is owned (0-1 over a mono on 1) — conflict on 1.
    {
        const auto occ = buildSpanOccupancy (other, 4);
        const auto r = checkSpanOccupancy (0, 2, 4, occ);
        CHECK (r.conflict == SpanConflict::OwnedByOther);
        CHECK (r.conflictChannel == 1);
    }

    // Off the device — its own outcome, never an owner.
    {
        const auto occ = buildSpanOccupancy (other, 4);
        const auto r = checkSpanOccupancy (3, 2, 4, occ);
        CHECK (r.conflict == SpanConflict::OffDevice);
    }

    // An unassigned track (zero-length span) is never a conflict.
    {
        const auto occ = buildSpanOccupancy (other, 4);
        CHECK (checkSpanOccupancy (0, 0, 4, occ).conflict == SpanConflict::None);
    }

    // An identical stereo pair shares (both channels).
    {
        const std::vector<SpanOwner> pair { SpanOwner { 0, 2, 0 } };
        const auto occ = buildSpanOccupancy (pair, 4);
        CHECK (checkSpanOccupancy (0, 2, 4, occ).conflict == SpanConflict::None);
    }
}

//==============================================================================
// RT-6: the span of a mapping follows its layout (one source used by the menu and
// the conflict check).
TEST_CASE ("input mapping: the span follows the layout (RT-6)")
{
    using namespace rrs;

    CHECK (mappingChannelSpan (InputMapping { 0, 1, InputLayout::None }, 4) == 0);
    CHECK (mappingChannelSpan (InputMapping { 0, 1, InputLayout::Mono }, 4) == 1);
    CHECK (mappingChannelSpan (InputMapping { 0, 2, InputLayout::Stereo }, 4) == 2);
    CHECK (mappingChannelSpan (InputMapping { 1, 3, InputLayout::MultiChannel }, 4) == 3);
    // Auto follows the device default (4 ch -> mono per channel).
    CHECK (mappingChannelSpan (InputMapping { 0, 1, InputLayout::Auto }, 4) == 1);
    CHECK (mappingChannelSpan (InputMapping { 0, 1, InputLayout::Auto }, 2) == 2);
}

//==============================================================================
// RT-8: the Channel menu marks free / shared / used / off-device.
TEST_CASE ("input occupancy: the channel menu marks free, shared, used and off-device (RT-8)")
{
    using namespace rrs;

    // Track 0 (mono) owns channel 1; we build the menu for a MONO track.
    const std::vector<SpanOwner> other { SpanOwner { 1, 1, 0 } };
    const auto monoMenu = channelMenuModel (1, 4, other);
    REQUIRE (monoMenu.size() == 4);

    CHECK (monoMenu[0].availability == ChannelAvailability::Free);
    CHECK (monoMenu[0].ownerTrackIndex == -1);
    CHECK (monoMenu[1].availability == ChannelAvailability::Shared); // identical span
    CHECK (monoMenu[1].ownerTrackIndex == 0);
    CHECK (monoMenu[2].availability == ChannelAvailability::Free);
    CHECK (monoMenu[3].availability == ChannelAvailability::Free);

    // The same occupancy seen by a STEREO track: channel 1 is now a different span
    // (used), and the last channel cannot start a pair (off-device).
    const auto stereoMenu = channelMenuModel (2, 4, other);
    REQUIRE (stereoMenu.size() == 4);
    CHECK (stereoMenu[1].availability == ChannelAvailability::Used);
    CHECK (stereoMenu[1].ownerTrackIndex == 0);
    CHECK (stereoMenu[3].availability == ChannelAvailability::OffDevice);

    // A stereo pair owner is shared only by an identical stereo pair.
    const std::vector<SpanOwner> pair { SpanOwner { 0, 2, 0 } };
    const auto pairMenu = channelMenuModel (2, 4, pair);
    CHECK (pairMenu[0].availability == ChannelAvailability::Shared);
    CHECK (pairMenu[1].availability == ChannelAvailability::Used);
    CHECK (pairMenu[2].availability == ChannelAvailability::Free);
    CHECK (pairMenu[3].availability == ChannelAvailability::OffDevice);
}

//==============================================================================
// RT-6/RT-8: when a span is BOTH off-device and overlapping an owner, the
// off-device outcome wins (RT-2b: an off-device pin is a valid, reported state,
// never a "taken" clash).
TEST_CASE ("input occupancy: off-device wins over an owner (RT-6)")
{
    using namespace rrs;

    // Owner: mono on channel 3 (the last channel of a 4-ch device).
    const std::vector<SpanOwner> other { SpanOwner { 3, 1, 0 } };
    const auto occ = buildSpanOccupancy (other, 4);

    // A stereo pair at 3 runs off the device AND touches the owner: off-device.
    const auto check = checkSpanOccupancy (3, 2, 4, occ);
    CHECK (check.conflict == SpanConflict::OffDevice);
    CHECK (check.ownerTrackIndex == -1); // off-device blames no owner

    // ... and the Channel menu says so: channel 3 (its pair runs off-device) and
    // channel 2 (its pair would take the owner's channel 3) differ, while 1 is free.
    const auto menu = channelMenuModel (2, 4, other);
    CHECK (menu[1].availability == ChannelAvailability::Free);
    CHECK (menu[2].availability == ChannelAvailability::Used);       // pair 2-3 takes ch 3
    CHECK (menu[3].availability == ChannelAvailability::OffDevice);  // pair 3-4 off-device
}

//==============================================================================
// B1 regression: the menu id decoder must never confuse a Layout id (200..203)
// with a channel (100..199). This is the unit test whose absence let the bug ship.
TEST_CASE ("input menu: ids decode to channels vs layouts and never cross over (B1)")
{
    using namespace rrs::input_menu;

    // Channels: 100 + channel, up to (but not including) the layout base.
    for (int channel = 0; channel < 8; ++channel)
    {
        const auto sel = decodeResult (channelItemBase + channel);
        CHECK (sel.kind == MenuSelection::Kind::Channel);
        CHECK (sel.channel == channel);
    }

    // The last addressable channel and the first layout id do not overlap.
    CHECK (decodeResult (channelItemBase + 99).kind == MenuSelection::Kind::Channel);
    CHECK (decodeResult (channelItemBase + 99).channel == 99);

    // Layouts: each decodes to a Layout, never to a channel.
    const std::pair<int, InputLayout> layouts[] {
        { layoutAuto, InputLayout::Auto }, { layoutMono, InputLayout::Mono },
        { layoutStereo, InputLayout::Stereo }, { layoutMulti, InputLayout::MultiChannel } };

    for (const auto& [id, layout] : layouts)
    {
        const auto sel = decodeResult (id);
        CHECK (sel.kind == MenuSelection::Kind::Layout);
        CHECK (sel.layout == layout);
        CHECK (sel.channel == -1);                 // the B1 symptom: 201 -> channel 101
        CHECK_FALSE (sel.kind == MenuSelection::Kind::Channel);
    }

    // The exact ids from the bug report are layouts, not channels 101/102/103.
    CHECK (decodeResult (201).layout == InputLayout::Mono);
    CHECK (decodeResult (202).layout == InputLayout::Stereo);
    CHECK (decodeResult (203).layout == InputLayout::MultiChannel);

    // Dismissed / unknown ids decode to nothing.
    CHECK_FALSE (decodeResult (0).isValid());
    CHECK_FALSE (decodeResult (-1).isValid());
    CHECK_FALSE (decodeResult (204).isValid());
    CHECK_FALSE (decodeResult (99).isValid());
}

//==============================================================================
// B1: applying a menu result changes the LAYOUT for a layout id and the CHANNEL
// for a channel id — the same code path both popups use.
TEST_CASE ("input menu: applying a result changes layout vs channel correctly (B1)")
{
    using namespace rrs;
    using namespace rrs::input_menu;

    const int numChannels = 4;

    // A layout id must never touch the channel.
    {
        InputMapping m { 1, 1, InputLayout::Mono };
        CHECK (applySelection (decodeResult (layoutStereo), m, numChannels));
        CHECK (m.layout == InputLayout::Stereo);
        CHECK (m.firstChannel == 1);       // unchanged (the B1 bug wrote 102)
        CHECK (m.numChannels == 2);
    }

    const std::pair<int, InputLayout> otherLayouts[] {
        { layoutAuto, InputLayout::Auto }, { layoutMono, InputLayout::Mono },
        { layoutMulti, InputLayout::MultiChannel } };

    for (const auto& [id, layout] : otherLayouts)
    {
        InputMapping m { 1, 1, InputLayout::Mono };
        CHECK (applySelection (decodeResult (id), m, numChannels));
        CHECK (m.layout == layout);
        CHECK (m.firstChannel == 1);
    }

    // A channel id changes the channel (and assigns an unassigned track).
    {
        InputMapping m { 0, 1, InputLayout::None };
        CHECK (applySelection (decodeResult (channelItemBase + 3), m, numChannels));
        CHECK (m.firstChannel == 3);
        CHECK (m.layout == InputLayout::Mono);   // RT-4: picking assigns
        CHECK (m.numChannels == 1);
    }

    // A channel id keeps an already-set layout.
    {
        InputMapping m { 0, 2, InputLayout::Stereo };
        CHECK (applySelection (decodeResult (channelItemBase + 1), m, numChannels));
        CHECK (m.firstChannel == 1);
        CHECK (m.layout == InputLayout::Stereo);
        CHECK (m.numChannels == 2);
    }

    // Multi takes every remaining channel from `firstChannel`.
    {
        InputMapping m { 0, 1, InputLayout::Mono };
        CHECK (applySelection (decodeResult (layoutMulti), m, numChannels));
        CHECK (m.layout == InputLayout::MultiChannel);
        CHECK (m.numChannels == numChannels);
    }

    // Nothing decodes -> nothing changes.
    {
        InputMapping m { 2, 1, InputLayout::Mono };
        const auto before = m;
        CHECK_FALSE (applySelection (decodeResult (0), m, numChannels));
        CHECK (m == before);
    }
}

//==============================================================================
// RT-6: `probeLayoutAvailability` must not offer an unavailable layout and must
// not hide an available one.
TEST_CASE ("input menu: layout availability probe reflects the refusal rule (RT-6)")
{
    using namespace rrs;
    using namespace rrs::input_menu;

    const int numChannels = 4;
    const InputMapping mono { 1, 1, InputLayout::Mono };

    // Only Stereo is refused (its pair would take a channel owned by another
    // track); everything else stays available.
    const auto stereoBlocked = probeLayoutAvailability (
        mono, numChannels,
        [] (const InputMapping& probe) { return probe.layout != InputLayout::Stereo; });

    CHECK (stereoBlocked.autoLayout);
    CHECK (stereoBlocked.mono);
    CHECK_FALSE (stereoBlocked.stereo);
    CHECK (stereoBlocked.multi);

    // The probe passes the RIGHT mapping for each layout (Auto keeps the channel,
    // Stereo is a 2-channel pair, Multi spans to the device end).
    std::vector<InputMapping> seen;

    juce::ignoreUnused (probeLayoutAvailability (
        mono, numChannels,
        [&seen] (const InputMapping& probe) { seen.push_back (probe); return true; }));

    REQUIRE (seen.size() == 4u);
    CHECK (seen[0].layout == InputLayout::Auto);
    CHECK (seen[0].firstChannel == 1);
    CHECK (seen[1].layout == InputLayout::Mono);
    CHECK (seen[1].numChannels == 1);
    CHECK (seen[2].layout == InputLayout::Stereo);
    CHECK (seen[2].numChannels == 2);
    CHECK (seen[3].layout == InputLayout::MultiChannel);
    CHECK (seen[3].numChannels == numChannels - 1);
}

//==============================================================================
// M3 invariant: the planner and the standalone span occupancy give the SAME
// verdict (free / shared / taken / off-device) for the same situation — the two
// "sharing" implementations cannot silently drift.
TEST_CASE ("input grouping: the planner agrees with checkSpanOccupancy (M3 invariant)")
{
    using namespace rrs;

    // A pinned mono on channel 1 (track 0) and a pinned pair 0-1 (track 1).
    const auto plannerVerdict = [ ] (int first, int need,
                                     const std::vector<TrackInputRequest>& priorRequests,
                                     int deviceChannels)
    {
        std::vector<TrackInputRequest> requests = priorRequests;
        requests.push_back (TrackInputRequest { 99, need == 2 ? InputLayout::Stereo : InputLayout::Mono,
                                                first, need });
        const auto plan = planInputLayout (requests, deviceChannels);

        for (const auto& t : plan.tracks)
            if (t.trackIndex == 99)
                return t.error;

        return InputGroupingError::InvalidTrackIndex;
    };

    const std::vector<TrackInputRequest> prior { TrackInputRequest { 0, InputLayout::Mono, 1, 0 } };
    const std::vector<SpanOwner> occ { SpanOwner { 1, 1, 0 } };
    const auto occupancy = buildSpanOccupancy (occ, 4);

    // Free: channel 0 (mono).
    CHECK (plannerVerdict (0, 1, prior, 4) == InputGroupingError::None);
    CHECK (checkSpanOccupancy (0, 1, 4, occupancy).conflict == SpanConflict::None);

    // Shared: channel 1 (identical mono span).
    CHECK (plannerVerdict (1, 1, prior, 4) == InputGroupingError::None);
    CHECK (checkSpanOccupancy (1, 1, 4, occupancy).conflict == SpanConflict::None);

    // Taken: channel 1 as a pair (different length).
    CHECK (plannerVerdict (1, 2, prior, 4) == InputGroupingError::OccupiedNeighbour);
    CHECK (checkSpanOccupancy (1, 2, 4, occupancy).conflict == SpanConflict::OwnedByOther);

    // Off-device: a pair at channel 3.
    CHECK (plannerVerdict (3, 2, prior, 4) == InputGroupingError::ChannelOffDevice);
    CHECK (checkSpanOccupancy (3, 2, 4, occupancy).conflict == SpanConflict::OffDevice);
}

//==============================================================================
// RT-7: the input-device change signature is a PURE comparison of two halves —
// the wave-device count AND the active input-channel count. The second half is
// what catches a card that keeps the same number of WaveInputDevices but exposes
// a different number of active channels (the owner's 2 -> 8 -> 2 scenario); the
// integration tests would still pass with the device count alone, so this unit
// test is what pins the channel-count half.
TEST_CASE ("input signature: both halves of the device change are compared (RT-7)")
{
    // Nothing changed: no re-apply.
    CHECK_FALSE (inputSignatureChanged (1, 2, 1, 2));
    CHECK_FALSE (inputSignatureChanged (4, 32, 4, 32));

    // Only the DEVICE COUNT changed (a different card with the same channel count).
    CHECK (inputSignatureChanged (2, 2, 1, 2));

    // Only the ACTIVE CHANNEL COUNT changed — the same device count (the owner's
    // 2 -> 8 -> 2 switch). This is the half the integration harness alone does not
    // isolate, because switching inputChannels there also rebuilds the device list.
    CHECK (inputSignatureChanged (1, 8, 1, 2));
    CHECK (inputSignatureChanged (1, 2, 1, 8));

    // Unknown signature (session closed / never applied) — either half being the
    // `-1` sentinel counts as a change.
    CHECK (inputSignatureChanged (1, 2, -1, -1));
    CHECK (inputSignatureChanged (1, 2, 1, -1));
    CHECK (inputSignatureChanged (1, 2, -1, 2));
    CHECK (inputSignatureChanged (0, 0, -1, -1));
}

TEST_CASE ("input grouping: deterministic — the result does not depend on insertion order")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> forward {
        req (0, InputLayout::Stereo), req (1, InputLayout::Mono), req (2, InputLayout::Stereo) };
    const std::vector<TrackInputRequest> reversed {
        req (2, InputLayout::Stereo), req (1, InputLayout::Mono), req (0, InputLayout::Stereo) };

    const auto a = planInputGrouping (forward, 6);
    const auto b = planInputGrouping (reversed, 6);
    REQUIRE (a.ok);
    REQUIRE (b.ok);
    REQUIRE (a.assignments.size() == b.assignments.size());

    for (size_t i = 0; i < a.assignments.size(); ++i)
        CHECK (a.assignments[i] == b.assignments[i]);

    // RT-4: an IDENTICAL span may be shared — two mono tracks on channel 0 are
    // both valid, in either order (no "last wins").
    const std::vector<TrackInputRequest> shareA { req (1, InputLayout::Mono, 0), req (0, InputLayout::Mono, 0) };
    const std::vector<TrackInputRequest> shareB { req (0, InputLayout::Mono, 0), req (1, InputLayout::Mono, 0) };
    const auto sa = planInputGrouping (shareA, 4);
    const auto sb = planInputGrouping (shareB, 4);
    CHECK (sa.ok);
    CHECK (sb.ok);
    REQUIRE (sa.assignments.size() == 2);
    CHECK (sa.assignments[(size_t) 0] == sb.assignments[(size_t) 0]);
    CHECK (sa.assignments[(size_t) 1] == sb.assignments[(size_t) 1]);
    for (const auto& shared : sa.assignments)
        CHECK (shared.firstChannel == 0);

    // A DIFFERENT overlapping span is still refused (deterministic; owner named).
    const std::vector<TrackInputRequest> clashA { req (1, InputLayout::Stereo, 0), req (0, InputLayout::Mono, 0) };
    const std::vector<TrackInputRequest> clashB { req (0, InputLayout::Mono, 0), req (1, InputLayout::Stereo, 0) };
    const auto pa = planInputGrouping (clashA, 4);
    const auto pb = planInputGrouping (clashB, 4);
    CHECK_FALSE (pa.ok);
    CHECK_FALSE (pb.ok);
    CHECK (pa.error == InputGroupingError::OccupiedNeighbour);
    CHECK (pb.error == InputGroupingError::OccupiedNeighbour);
    CHECK (pa.errorTrackIndex == 1);
    CHECK (pb.errorTrackIndex == 1);
    CHECK (pa.assignments.empty());
    CHECK (pb.assignments.empty());
}

//==============================================================================
// RT-4: an unassigned (`InputLayout::None`) track is a valid state — it consumes
// no channel and is not an error, but it is also not placed.
TEST_CASE ("input grouping: an unassigned track is valid and not placed (RT-4)")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> reqs {
        req (0, InputLayout::Mono, 0),
        req (1, InputLayout::None),
        req (2, InputLayout::Mono, 1) };

    const auto plan = planInputLayout (reqs, 2);
    REQUIRE (plan.tracks.size() == 3);

    CHECK (plan.tracks[0].placed);
    CHECK (plan.tracks[0].firstChannel == 0);

    CHECK_FALSE (plan.tracks[1].placed);
    CHECK (plan.tracks[1].layout == InputLayout::None);
    CHECK (plan.tracks[1].error == InputGroupingError::None); // valid, no error

    CHECK (plan.tracks[2].placed);
    CHECK (plan.tracks[2].firstChannel == 1);

    // planInputGrouping ignores the unassigned track.
    const auto grouping = planInputGrouping (reqs, 2);
    CHECK (grouping.ok);
    CHECK (grouping.assignments.size() == 2);
}

//==============================================================================
// RT-1 review regressions.
TEST_CASE ("input grouping: a non-positive device channel count is NoDevice, deterministically")
{
    using namespace rrs;

    // No device + no requests.
    const std::vector<TrackInputRequest> none;
    const auto empty = planInputGrouping (none, 0);
    CHECK_FALSE (empty.ok);
    CHECK (empty.error == InputGroupingError::NoDevice);
    CHECK (empty.errorTrackIndex == -1);
    CHECK (empty.assignments.empty());

    CHECK_FALSE (planInputGrouping (none, -1).ok);
    CHECK (planInputGrouping (none, -1).error == InputGroupingError::NoDevice);

    // No device + requests: still NoDevice (not NoFreeChannel), and errorTrackIndex
    // follows the canonical (sorted) order regardless of the input order (High-2).
    const std::vector<TrackInputRequest> a { req (9, InputLayout::Mono) };
    const std::vector<TrackInputRequest> b { req (9, InputLayout::Mono), req (3, InputLayout::Mono) };
    const std::vector<TrackInputRequest> c { req (3, InputLayout::Mono), req (9, InputLayout::Mono) };

    CHECK (planInputGrouping (a, 0).error == InputGroupingError::NoDevice);
    CHECK (planInputGrouping (a, 0).errorTrackIndex == 9);
    CHECK (planInputGrouping (b, 0).errorTrackIndex == 3);
    CHECK (planInputGrouping (c, 0).errorTrackIndex == 3);
}

TEST_CASE ("input grouping: 1-channel and 3-channel devices plan")
{
    using namespace rrs;

    // 1 channel -> Mono (I5); a second track is refused (device full).
    const std::vector<TrackInputRequest> two { req (0, InputLayout::Auto), req (1, InputLayout::Auto) };
    const auto one = planInputGrouping (two, 1);
    CHECK_FALSE (one.ok);
    CHECK (one.error == InputGroupingError::NoFreeChannel);
    CHECK (one.errorTrackIndex == 1);
    CHECK (one.assignments.empty());

    // 3 channels -> Auto resolves to Mono per channel (I5): 3 tracks fit, the 4th fails.
    const std::vector<TrackInputRequest> four {
        req (0, InputLayout::Auto), req (1, InputLayout::Auto), req (2, InputLayout::Auto), req (3, InputLayout::Auto) };
    const auto three = planInputGrouping (four, 3);
    CHECK_FALSE (three.ok);
    CHECK (three.error == InputGroupingError::NoFreeChannel);
    CHECK (three.errorTrackIndex == 3);
    CHECK (three.assignments.empty());

    // A stereo pair + a mono on 3 channels is fine.
    const std::vector<TrackInputRequest> pairAndMono { req (0, InputLayout::Stereo), req (1, InputLayout::Mono) };
    const auto pm = planInputGrouping (pairAndMono, 3);
    REQUIRE (pm.ok);
    REQUIRE (pm.assignments.size() == 2);
    CHECK (pm.assignments[0].firstChannel == 0);
    CHECK (pm.assignments[0].layout == InputLayout::Stereo);
    CHECK (pm.assignments[1].firstChannel == 2);
    CHECK (pm.assignments[1].layout == InputLayout::Mono);
}

TEST_CASE ("input grouping: a negative track index is refused (B1)")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> dup { req (-1, InputLayout::Mono), req (-1, InputLayout::Mono) };
    const auto plan = planInputGrouping (dup, 4);
    CHECK_FALSE (plan.ok);
    CHECK (plan.error == InputGroupingError::InvalidTrackIndex);
    CHECK (plan.assignments.empty()); // nothing placed on the two default indices

    // Validation happens before any placement, so a later bad index still poisons the plan.
    const std::vector<TrackInputRequest> mixed { req (0, InputLayout::Mono), req (-2, InputLayout::Mono) };
    const auto m = planInputGrouping (mixed, 4);
    CHECK_FALSE (m.ok);
    CHECK (m.error == InputGroupingError::InvalidTrackIndex);
    CHECK (m.errorTrackIndex == -2);
    CHECK (m.assignments.empty());
}

TEST_CASE ("input grouping: planLayoutFor and channelsPerLayout")
{
    using namespace rrs;

    // Auto delegates to defaultLayoutForDevice (InputMapping.h): 2 -> Stereo, else Mono.
    CHECK (planLayoutFor (InputLayout::Auto, 1) == InputLayout::Mono);
    CHECK (planLayoutFor (InputLayout::Auto, 2) == InputLayout::Stereo);
    CHECK (planLayoutFor (InputLayout::Auto, 3) == InputLayout::Mono);
    CHECK (planLayoutFor (InputLayout::Auto, 8) == InputLayout::Mono);

    // RT-1 does not support N-channel groups: MultiChannel plans as a stereo pair.
    CHECK (planLayoutFor (InputLayout::MultiChannel, 8) == InputLayout::Stereo);

    // Explicit layouts pass through.
    CHECK (planLayoutFor (InputLayout::Mono, 8) == InputLayout::Mono);
    CHECK (planLayoutFor (InputLayout::Stereo, 8) == InputLayout::Stereo);

    // channelsPerLayout takes a RESOLVED layout only: Stereo -> 2, everything else -> 1.
    CHECK (channelsPerLayout (InputLayout::Stereo) == 2);
    CHECK (channelsPerLayout (InputLayout::Mono) == 1);
    CHECK (channelsPerLayout (InputLayout::Auto) == 1);
    CHECK (channelsPerLayout (InputLayout::MultiChannel) == 1);
}

TEST_CASE ("input grouping: on failure the plan carries no assignments (High-1)")
{
    using namespace rrs;

    // First stereo pair fits on 4 channels, second does not -> the whole plan is
    // empty (no half-placed assignments).
    const std::vector<TrackInputRequest> twoP { req (0, InputLayout::Stereo), req (1, InputLayout::Stereo) };
    const auto p = planInputGrouping (twoP, 2);
    CHECK_FALSE (p.ok);
    CHECK (p.error == InputGroupingError::NoFreeChannel);
    CHECK (p.assignments.empty());

    // A good placement followed by an off-device explicit channel is also empty.
    const std::vector<TrackInputRequest> mixed { req (0, InputLayout::Mono, 0), req (1, InputLayout::Mono, 4) };
    const auto m = planInputGrouping (mixed, 4);
    CHECK_FALSE (m.ok);
    CHECK (m.error == InputGroupingError::ChannelOffDevice);
    CHECK (m.assignments.empty());
}

TEST_CASE ("input grouping: requestedChannel near INT_MAX is off-device, not overflow (B3)")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> maxCh { req (0, InputLayout::Mono, INT_MAX) };
    const auto a = planInputGrouping (maxCh, 4);
    CHECK_FALSE (a.ok);
    CHECK (a.error == InputGroupingError::ChannelOffDevice); // not OccupiedNeighbour
    CHECK (a.errorTrackIndex == 0);

    const std::vector<TrackInputRequest> maxMono { req (0, InputLayout::Mono, INT_MAX - 1) };
    CHECK (planInputGrouping (maxMono, 4).error == InputGroupingError::ChannelOffDevice);

    const std::vector<TrackInputRequest> maxStereo { req (0, InputLayout::Stereo, INT_MAX) };
    CHECK (planInputGrouping (maxStereo, 4).error == InputGroupingError::ChannelOffDevice);
}

TEST_CASE ("input grouping: two stereo pairs on 4 channels")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> requests { req (0, InputLayout::Stereo), req (1, InputLayout::Stereo) };
    const auto plan = planInputGrouping (requests, 4);
    REQUIRE (plan.ok);
    REQUIRE (plan.assignments.size() == 2);
    CHECK (plan.assignments[0].firstChannel == 0);
    CHECK (plan.assignments[1].firstChannel == 2);

    const auto occ = channelOccupancy (plan.assignments);
    CHECK (occ.at (0) == 0);
    CHECK (occ.at (1) == 0);
    CHECK (occ.at (2) == 1);
    CHECK (occ.at (3) == 1);
}

TEST_CASE ("input grouping: an empty request list on a working device is ok and empty")
{
    using namespace rrs;

    const std::vector<TrackInputRequest> none;
    const auto a = planInputGrouping (none, 4);
    CHECK (a.ok);
    CHECK (a.error == InputGroupingError::None);
    CHECK (a.assignments.empty());

    CHECK (planInputGrouping (none, 2).ok);
}



//==============================================================================
// Epic 8 phase 1b: control metrics bucket boundaries (the auto height 56..72
// must bucket correctly) and the input-visible degradation rule.
TEST_CASE ("lane control metrics boundaries (Epic 8 phase 1b)")
{
    using namespace rrs::track_lane;

    // input-visible rule: < 44 hides the chip/meter.
    CHECK_FALSE (controlMetrics (43).inputVisible);
    CHECK (controlMetrics (44).inputVisible);
    CHECK (controlMetrics (56).inputVisible);

    // compact (< 64) / normal (64..83) / large (>= 84).
    CHECK (controlMetrics (63).arm == 18);
    CHECK (controlMetrics (63).ms == 16);
    CHECK (controlMetrics (64).arm == 20);
    CHECK (controlMetrics (64).ms == 18);
    CHECK (controlMetrics (83).arm == 20);
    CHECK (controlMetrics (83).inputW == 28);
    CHECK (controlMetrics (84).arm == 20);
    CHECK (controlMetrics (84).inputW == 28);
}

//==============================================================================
// Epic 8 phase 1b: points in the gaps between controls are the empty band, and
// the mini meter is nested vertically inside the band.
TEST_CASE ("lane control gaps and meter geometry (Epic 8 phase 1b)")
{
    using namespace rrs::track_lane;

    const juce::Rectangle<int> lane { 100, 40, 800, 72 };
    const auto r = computeLaneControlRects (lane);
    const int cy = r.band.getCentreY();

    // The inter-control gaps fall back to the empty band (no accidental control).
    CHECK (controlAt (lane, true, { r.arm.getRight() + 1, cy }) == LaneControl::band);  // arm|mute gap
    CHECK (controlAt (lane, true, { r.mute.getRight() + 1, cy }) == LaneControl::band); // mute|solo gap
    CHECK (controlAt (lane, true, { r.solo.getRight() + 1, cy }) == LaneControl::band); // solo|input gap

    // The meter is a tall thin bar nested in the band.
    CHECK (r.meter.getY() >= r.band.getY());
    CHECK (r.meter.getBottom() <= r.band.getBottom());
    CHECK (r.meter.getHeight() >= 6);
    CHECK (r.meter.getWidth() == controlMetrics (lane.getHeight()).meterW);
}

//==============================================================================
// Epic 8 phase 1b (HIGH): the clip zone starts EXACTLY on the gutter's right
// edge, and the timeline map's 0 s lands there too — as a function of
// hMargin / gutterWidth / laneInset (no reliance on "they happen to be 8").
TEST_CASE ("clip zone starts on the gutter right edge (Epic 8 phase 1b)")
{
    using namespace rrs::track_lane;

    const juce::Rectangle<int> area { 40, 0, 900, 400 };

    CHECK (hMargin == laneInset);

    // The gutter's right edge (== clip-zone left) for the layout's lanes.
    const auto lanes = computeLaneRects (area, 1);
    REQUIRE (lanes.size() == 1);
    CHECK (computeLaneControlRects (lanes[0]).band.getRight() == laneContentX (area));
    CHECK (laneContentX (area) == area.getX() + hMargin + gutterWidth);

    // The map area is the lane area minus the gutter; its inset lands 0 s exactly
    // on the gutter's right edge.
    CHECK (timelineAreaFor (area).getX() == area.getX() + gutterWidth);
    CHECK (timelineAreaFor (area).getX() + laneInset == laneContentX (area));
}

//==============================================================================
// Epic 8 phase 1a: the device panel only reserves space for an error while one
// is shown (the empty ~96 px error label is reclaimed in the sidebar).
TEST_CASE ("device panel reclaims the empty error space (Epic 8 phase 1a)")
{
    CHECK (devicePanelHeightFor (false) < devicePanelHeightFor (true));

    // At the compact height the status label is still laid out (not collapsed).
    const auto compact = computeDevicePanelLayout ({ 0, 0, 900, devicePanelHeightCompact }, false);
    CHECK (compact.statusLabel.getHeight() > 0);

    const auto noError = computeDevicePanelLayout ({ 0, 0, 900, devicePanelHeightCompact }, false);
    CHECK (noError.statusLabel.getHeight() > 0);
    CHECK (noError.errorLabel.isEmpty());
    CHECK (noError.inputBox.getBottom() <= noError.statusLabel.getY());

    // With an error the full panel keeps a multi-line error label.
    const auto withError = computeDevicePanelLayout ({ 0, 0, 900, devicePanelHeight }, true);
    CHECK (withError.errorLabel.getHeight() >= 80);
    CHECK (withError.errorLabel.getY() >= withError.statusLabel.getBottom());
}

//==============================================================================
// Insert-plugin eligibility (owner bug fix). Instruments/panners are not audio
// effects: DLSMusicDevice (isInstrument, category "Synth") and HRTFPanner
// (category "Panner") must be rejected from the track insert, while ordinary
// effects pass.
TEST_CASE ("insert-plugin filter rejects instruments and non-effects")
{
    using namespace rrs::plugin_selection;

    // DLSMusicDevice: JUCE sets isInstrument and category "Synth".
    CHECK (isInstrumentOrNonEffect (true, "Synth"));
    CHECK_FALSE (insertRejectionReason (true, "Synth", 0, 4).isEmpty());

    // HRTFPanner: an AU effect-typed panner (category "Panner").
    CHECK (isNonEffectCategory ("Panner"));
    CHECK_FALSE (insertRejectionReason (false, "Panner", 2, 2).isEmpty());

    // Generators / mixers / MIDI effects are non-effects too.
    CHECK (isNonEffectCategory ("Generator"));
    CHECK (isNonEffectCategory ("Mixer"));
    CHECK (isNonEffectCategory ("MidiEffects"));

    // An ordinary stereo effect passes, including one with no reported category.
    CHECK (insertRejectionReason (false, "Fx", 2, 2).isEmpty());
    CHECK (insertRejectionReason (false, "", 2, 2).isEmpty());
    CHECK (insertRejectionReason (false, "Effect", 1, 1).isEmpty());

    // An unknown category is not treated as a non-effect (no false rejects).
    CHECK_FALSE (isNonEffectCategory (""));

    // A positive asymmetric layout (1-in/2-out) is flagged; unknown 0/0 is not.
    CHECK (hasIncompatibleInsertLayout (1, 2));
    CHECK (hasIncompatibleInsertLayout (0, 2));
    CHECK_FALSE (hasIncompatibleInsertLayout (2, 2));
    CHECK_FALSE (hasIncompatibleInsertLayout (0, 0));
    CHECK_FALSE (hasIncompatibleInsertLayout (1, 1));
}

// Epic 5 (FR-MIDI-3): the MIDI track's *instrument slot* is the mirror of the
// effect insert. Instruments (synths/samplers) pass; audio effects are rejected
// so an instrument track can never host an effect in the instrument slot and the
// two slots stay mutually exclusive.
TEST_CASE ("instrument-slot filter accepts instruments and rejects effects")
{
    using namespace rrs::plugin_selection;

    // A VST3 synth: isInstrument set, category "Synth".
    CHECK (isInstrumentPlugin (true, "Synth"));
    CHECK (instrumentRejectionReason (true, "Synth").isEmpty());

    // A sampler reported by category only.
    CHECK (isInstrumentPlugin (false, "Instrument"));
    CHECK (instrumentRejectionReason (false, "Instrument").isEmpty());

    // Generators are instrument-like (they create sound).
    CHECK (isInstrumentPlugin (false, "Generator"));

    // Audio effects must not land in the instrument slot.
    CHECK_FALSE (isInstrumentPlugin (false, "Fx"));
    CHECK_FALSE (isInstrumentPlugin (false, "Effect"));
    CHECK_FALSE (isInstrumentPlugin (false, ""));
    CHECK_FALSE (instrumentRejectionReason (false, "Effect").isEmpty());

    // Panners/mixers are neither instruments nor valid effects.
    CHECK_FALSE (isInstrumentPlugin (false, "Panner"));
    CHECK_FALSE (isInstrumentPlugin (false, "Mixer"));
}

//==============================================================================
// Epic 7 (FR-REC-8): crash-safe WAV header repair.
//
// These exercise `rrs::wavrepair::repairTruncatedHeader` on real 24-bit WAVs:
// the "crash before the first Tracktion flush" state is a valid header whose
// RIFF and `data` sizes still read 0 while the sample payload is already on disk.
namespace
{
    juce::File studioUnitScratchDir (const juce::String& name)
    {
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getChildFile ("raw-radio-studio-unit")
                       .getChildFile (name);
        dir.deleteRecursively();
        dir.createDirectory();
        return dir;
    }

    /** Writes a valid 24-bit WAV with `numChannels` channels and returns its raw
        bytes. */
    juce::MemoryBlock makeValidWavBytes (const juce::File& file, double sampleRate, double seconds,
                                         int numChannels = 2)
    {
        file.deleteFile();

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

        auto writer = wav.createWriterFor (stream,
                                           juce::AudioFormatWriterOptions{}
                                               .withSampleRate (sampleRate)
                                               .withNumChannels (numChannels)
                                               .withBitsPerSample (24));

        juce::MemoryBlock bytes;

        if (writer == nullptr)
            return bytes;

        const auto numSamples = (int) (sampleRate * seconds);
        juce::AudioBuffer<float> buffer (numChannels, numSamples);

        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                                  * 440.0 * (double) i / sampleRate));

        writer->writeFromAudioSampleBuffer (buffer, 0, numSamples);
        writer.reset();

        file.loadFileAsData (bytes);
        return bytes;
    }

    /** Reads the `blockAlign` field from a WAV's `fmt ` chunk (robust to any
        chunks before `fmt `). */
    int readWavBlockAlign (const juce::File& file)
    {
        juce::MemoryBlock mb;
        file.loadFileAsData (mb);

        const auto n = (int) mb.getSize();
        const auto* d = (const unsigned char*) mb.getData();

        for (int i = 12; i + 8 <= n; ++i)
            if (d[i] == 'f' && d[i + 1] == 'm' && d[i + 2] == 't' && d[i + 3] == ' ')
                // fmt: "fmt "(4) + size(4) + audioFormat(2) + numChannels(2)
                //      + sampleRate(4) + byteRate(4) + blockAlign(2).
                if (i + 8 + 14 <= n)
                    return (int) d[i + 8 + 12] | ((int) d[i + 8 + 13] << 8);

        return -1;
    }

    /** Patches the RIFF + `data` chunk sizes to 0 (the mid-crash state) and
        writes the result to `file`. */
    bool writeZeroLengthHeaderWav (const juce::File& file, const juce::MemoryBlock& validBytes)
    {
        juce::MemoryBlock mb (validBytes);
        auto* d = (unsigned char*) mb.getData();
        const auto n = (int) mb.getSize();

        for (int i = 12; i + 8 <= n; ++i)
        {
            if (d[i] == 'd' && d[i + 1] == 'a' && d[i + 2] == 't' && d[i + 3] == 'a')
            {
                d[i + 4] = d[i + 5] = d[i + 6] = d[i + 7] = 0; // data size = 0

                const auto headerOnly = (juce::uint32) (i + 8) - 8; // RIFF size w/o payload
                d[4] = (unsigned char) (headerOnly & 0xff);
                d[5] = (unsigned char) ((headerOnly >> 8) & 0xff);
                d[6] = (unsigned char) ((headerOnly >> 16) & 0xff);
                d[7] = (unsigned char) ((headerOnly >> 24) & 0xff);

                return file.replaceWithData (mb.getData(), mb.getSize());
            }
        }

        return false;
    }

    juce::int64 readWavLengthInSamples (const juce::File& file)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader (
            wav.createReaderFor (new juce::FileInputStream (file), true));

        return reader != nullptr ? reader->lengthInSamples : -1;
    }
}

TEST_CASE ("WavRepair rebuilds a zero-length header so a crashed take becomes readable")
{
    using namespace rrs::wavrepair;

    auto dir = studioUnitScratchDir ("wavrepair");
    const auto seed = dir.getChildFile ("seed.wav");
    const auto bytes = makeValidWavBytes (seed, 48000.0, 0.25);
    REQUIRE (! bytes.isEmpty());

    const auto broken = dir.getChildFile ("Crash Session_Input 1_Take_1.wav");
    REQUIRE (writeZeroLengthHeaderWav (broken, bytes));

    // The crash state really is unreadable...
    CHECK (readWavLengthInSamples (broken) == 0);

    // ...until the header is rebuilt from the on-disk payload.
    const auto result = repairTruncatedHeader (broken);
    INFO ("repair detail: " << result.detail);
    CHECK (result.wasRepaired());
    CHECK (result.dataBytes > 0);
    CHECK (result.sampleFrames > 0);

    const auto repairedLen = readWavLengthInSamples (broken);
    CHECK (repairedLen > 0);

    // Re-running is idempotent: the header now matches the payload.
    const auto again = repairTruncatedHeader (broken);
    CHECK (again.status == wavrepair::Result::Status::consistent);
}

TEST_CASE ("WavRepair rebuilds a zero-length header on a 1-channel (mono) take (RT-5)")
{
    using namespace rrs::wavrepair;

    auto dir = studioUnitScratchDir ("wavrepair-mono");
    const auto seed = dir.getChildFile ("seed-mono.wav");
    const auto bytes = makeValidWavBytes (seed, 48000.0, 0.25, 1); // MONO
    REQUIRE (! bytes.isEmpty());

    const auto broken = dir.getChildFile ("Crash Session_Input 1_Take_1.wav");
    REQUIRE (writeZeroLengthHeaderWav (broken, bytes));

    // The crash state really is unreadable...
    CHECK (readWavLengthInSamples (broken) == 0);

    // ...until the header is rebuilt from the 1-channel payload.
    const auto result = repairTruncatedHeader (broken);
    INFO ("repair detail: " << result.detail);
    CHECK (result.wasRepaired());
    CHECK (result.dataBytes > 0);
    CHECK (result.sampleFrames > 0);

    // It reads back as a TRUE mono WAV: one channel, and the frame count matches
    // the repaired payload with the mono block-align (3 bytes for 24-bit mono).
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (
        wav.createReaderFor (new juce::FileInputStream (broken), true));
    REQUIRE (reader != nullptr);
    CHECK (reader->numChannels == 1);
    CHECK (reader->lengthInSamples == result.sampleFrames);
    CHECK (readWavBlockAlign (broken) == 3); // 24-bit mono

    // Idempotent.
    CHECK (repairTruncatedHeader (broken).status == wavrepair::Result::Status::consistent);
}

TEST_CASE ("WavRepair leaves a valid WAV and a non-WAV untouched")
{
    using namespace rrs::wavrepair;

    auto dir = studioUnitScratchDir ("wavrepair-valid");
    const auto valid = dir.getChildFile ("valid.wav");
    REQUIRE (! makeValidWavBytes (valid, 48000.0, 0.1).isEmpty());

    const auto before = valid.getSize();
    const auto result = repairTruncatedHeader (valid);
    CHECK (result.status == wavrepair::Result::Status::consistent);
    CHECK_FALSE (result.wasRepaired());
    CHECK (valid.getSize() == before);

    const auto notWav = dir.getChildFile ("notes.txt");
    notWav.replaceWithText ("this is not a wav file at all\n");
    const auto other = repairTruncatedHeader (notWav);
    CHECK (other.status == wavrepair::Result::Status::notRiff);
    CHECK_FALSE (other.wasRepaired());
    CHECK (notWav.loadFileAsString().startsWith ("this is not"));
}



//==============================================================================
// Epic 9 / stage R1 (FR-CM-1…7): concert-master session import — parser.
//
// The parser is engine-free, so these exercise the whole validation surface
// (schema version, 48 kHz, channel/file counts, missing/broken WAVs, marker and
// region shapes) plus the `studio/notes.json` sidecar round-trip without a
// Tracktion `Edit`.
namespace
{
    juce::File writeStudioChannelWav (const juce::File& file, double seconds,
                                      int numChannels = 1, double sampleRate = 48000.0)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

        auto writer = wav.createWriterFor (stream,
                                           juce::AudioFormatWriterOptions{}
                                               .withSampleRate (sampleRate)
                                               .withNumChannels (numChannels)
                                               .withBitsPerSample (24));

        if (writer == nullptr)
            return {};

        const auto numSamples = juce::jmax (1, (int) (sampleRate * seconds));
        juce::AudioBuffer<float> buffer (numChannels, numSamples);
        buffer.clear();

        if (! writer->writeFromAudioSampleBuffer (buffer, 0, numSamples))
            return {};

        writer.reset();
        return file;
    }

    juce::String channelBlock (int index, const juce::String& role, const juce::String& name,
                               int hardwareInput, const juce::String& fileName)
    {
        return "{ \"index\": " + juce::String (index)
             + ", \"role\": \"" + role
             + "\", \"name\": \"" + name
             + "\", \"hardwareInput\": " + juce::String (hardwareInput)
             + ", \"fileName\": \"" + fileName + "\" }";
    }

    juce::String fileBlock (int index, const juce::String& fileName)
    {
        return "{ \"channelIndex\": " + juce::String (index)
             + ", \"path\": \"" + fileName + "\", \"format\": \"wav\", \"dataOffset\": 0, "
               "\"frames\": 4800, \"bytes\": 14400 }";
    }

    /** A minimal but structurally complete v3 manifest for `roles`
        (`NN_<role>.wav` in `raw/tracks/`). */
    juce::String makeV3Manifest (const juce::StringArray& roles,
                                 double sampleRate,
                                 const juce::String& markersJson,
                                 int filesOverride = -1)
    {
        juce::StringArray channelArray, fileArray;

        for (int i = 0; i < roles.size(); ++i)
        {
            const auto fileName = juce::String (i + 1).paddedLeft ('0', 2) + "_" + roles[i] + ".wav";
            channelArray.add (channelBlock (i + 1, roles[i], roles[i], i + 1, fileName));

            if (filesOverride < 0 || i < filesOverride)
                fileArray.add (fileBlock (i + 1, fileName));
        }

        return juce::String ("{\n  \"schemaVersion\": \"3\",\n")
             + "  \"sessionId\": \"rec-20261204-162917-c4124a\",\n"
             + "  \"slug\": \"lissa-day-041226\",\n"
             + "  \"concert\": \"lissa day 041226\",\n"
             + "  \"createdAt\": \"2026-12-04T16:29:17.350908Z\",\n"
             + "  \"status\": \"completed\",\n"
             + "  \"format\": { \"sampleRate\": " + juce::String (sampleRate, 0)
             + ", \"sampleFormat\": \"int24\", \"bitDepth\": 24, \"container\": \"auto\", "
               "\"endianness\": \"little\", \"channelLayout\": \"mono\" },\n"
             + "  \"channels\": [ " + channelArray.joinIntoString (", ") + " ],\n"
             + "  \"files\": [ " + fileArray.joinIntoString (", ") + " ],\n"
             + "  \"edits\": { \"version\": 1, \"markers\": [ " + markersJson + " ] }\n"
             + "}\n";
    }

    struct ConcertFixture
    {
        juce::File root;

        explicit ConcertFixture (const juce::String& name, const juce::StringArray& roles,
                                 const juce::String& markersJson = {},
                                 double sampleRate = 48000.0, int filesOverride = -1)
        {
            root = studioUnitScratchDir ("studio-project-" + name);
            auto tracks = root.getChildFile ("raw").getChildFile ("tracks");

            for (int i = 0; i < roles.size(); ++i)
                writeStudioChannelWav (tracks.getChildFile (juce::String (i + 1).paddedLeft ('0', 2)
                                                            + "_" + roles[i] + ".wav"),
                                       0.1);

            const auto manifest = makeV3Manifest (roles, sampleRate, markersJson, filesOverride);
            auto manifestFile = root.getChildFile ("raw").getChildFile ("recording.json");
            manifestFile.getParentDirectory().createDirectory();
            manifestFile.replaceWithText (manifest);

            root.getChildFile ("session.json")
                .replaceWithText ("{ \"schemaVersion\": \"1.0\", \"project\": { \"title\": \"Lissa Day 04.12.26\" } }");
        }
    };
}

TEST_CASE ("StudioProject loads a v3 concert project: roles, markers, region, link group")
{
    ConcertFixture fixture ("ok", { "mic_1", "mic_2", "room_l", "room_r" },
                            "{ \"id\": \"m-1\", \"kind\": \"point\", \"frame\": 4800, \"label\": \"Start\" },"
                            "{ \"id\": \"m-2\", \"kind\": \"region\", \"frame\": 9600, "
                            "\"endFrame\": 24000, \"label\": \"\\u041d\\u0438\\u043a\\u043e - "
                            "\\u0442\\u0440\\u0435\\u043a 1\" }");

    const auto loaded = StudioProject::load (fixture.root);
    INFO (loaded.error);
    REQUIRE (loaded.success);

    const auto& project = *loaded.project;
    CHECK (project.getKind() == StudioProject::Kind::concertProject);
    CHECK (project.getRecordingJson() == fixture.root.getChildFile ("raw").getChildFile ("recording.json"));
    CHECK (project.getStudioDirectory() == fixture.root.getChildFile ("studio"));
    CHECK_FALSE (project.isRecordingSession());

    REQUIRE (project.getChannels().size() == 4);
    CHECK (project.getChannels()[0].index == 1);
    CHECK (project.getChannels()[0].role == "mic_1");
    CHECK (project.getChannels()[2].role == "room_l");
    CHECK (project.getChannels()[2].numChannels == 1);
    CHECK (project.getChannels()[2].lengthSeconds == doctest::Approx (0.1).epsilon (0.05));
    CHECK (project.getChannels()[3].file.existsAsFile());

    REQUIRE (project.getMarkers().size() == 2);
    CHECK_FALSE (project.getMarkers()[0].isRegion());
    CHECK (project.getMarkers()[0].label == "Start");
    CHECK (project.getMarkers()[0].startSeconds (48000.0) == doctest::Approx (0.1));
    CHECK (project.getMarkers()[1].isRegion());
    CHECK (project.getMarkers()[1].label == juce::String::fromUTF8 ("Нико - трек 1"));
    CHECK (project.getMarkers()[1].endSeconds (48000.0) == doctest::Approx (0.5));

    REQUIRE (project.getLinkGroups().size() == 1);
    CHECK (project.getLinkGroups()[0].id == "pair_room");
    CHECK (project.getLinkGroups()[0].roles == juce::StringArray { "room_l", "room_r" });
    CHECK (project.getLinkGroups()[0].leadRole == "room_l");

    // `session.json` supplies the human title for the read-only provenance.
    CHECK (project.getProvenanceText().contains ("Lissa Day 04.12.26"));
    CHECK (project.getProvenanceText().contains ("4 ch"));
    CHECK (project.getWarnings().isEmpty());
}

TEST_CASE ("StudioProject rejects an unsupported schema version with a re-import hint")
{
    ConcertFixture fixture ("v2", { "mic_1" });
    auto manifest = fixture.root.getChildFile ("raw").getChildFile ("recording.json");
    manifest.replaceWithText (manifest.loadFileAsString().replace ("\"schemaVersion\": \"3\"",
                                                                   "\"schemaVersion\": \"2\""));

    const auto loaded = StudioProject::load (fixture.root);
    CHECK_FALSE (loaded.success);
    CHECK (loaded.error.contains ("v3"));
    CHECK (loaded.error.contains ("cm import"));
}

TEST_CASE ("StudioProject rejects a session that is not 48 kHz (no silent resampling)")
{
    ConcertFixture fixture ("rate", { "mic_1" }, {}, 44100.0);
    const auto loaded = StudioProject::load (fixture.root);
    CHECK_FALSE (loaded.success);
    CHECK (loaded.error.contains ("48000"));
}

TEST_CASE ("StudioProject reports a channel/file count mismatch, a missing WAV and a broken WAV")
{
    SUBCASE ("channel/file count mismatch")
    {
        ConcertFixture fixture ("count", { "mic_1", "mic_2" }, {}, 48000.0, 1);
        const auto loaded = StudioProject::load (fixture.root);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("channel/file count mismatch"));
    }

    SUBCASE ("missing timeline WAV")
    {
        ConcertFixture fixture ("missing", { "mic_1" });
        fixture.root.getChildFile ("raw").getChildFile ("tracks").getChildFile ("01_mic_1.wav").deleteFile();
        const auto loaded = StudioProject::load (fixture.root);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("01_mic_1.wav"));
    }

    SUBCASE ("broken WAV")
    {
        ConcertFixture fixture ("broken", { "mic_1" });
        fixture.root.getChildFile ("raw").getChildFile ("tracks").getChildFile ("01_mic_1.wav")
            .replaceWithText ("not a wav at all");
        const auto loaded = StudioProject::load (fixture.root);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("WAV"));
    }
}

TEST_CASE ("StudioProject imports a cm-legal zero-length region as a one-sample region")
{
    // cm validates only `end_frame < frame`, so `end_frame == frame` is legal and
    // must not reject the whole session (FR-CM-2 is metadata).
    ConcertFixture fixture ("zero-region", { "mic_1" },
                            "{ \"id\": \"m-9\", \"kind\": \"region\", \"frame\": 4800, "
                            "\"endFrame\": 4800, \"label\": \"Empty\" }");

    const auto loaded = StudioProject::load (fixture.root);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    REQUIRE (loaded.project->getChannels().size() == 1);
    REQUIRE (loaded.project->getMarkers().size() == 1);
    CHECK (loaded.project->getMarkers()[0].isRegion());
    CHECK (loaded.project->getMarkers()[0].endFrame == 4801);
    CHECK (loaded.project->getWarnings().joinIntoString (" ").contains ("zero length"));
}

TEST_CASE ("StudioProject skips an inverted region and an unknown marker kind without failing the session")
{
    ConcertFixture fixture ("bad-markers", { "mic_1" },
                            "{ \"id\": \"m-1\", \"kind\": \"region\", \"frame\": 4800, "
                            "\"endFrame\": 2400, \"label\": \"Inverted\" },"
                            "{ \"id\": \"m-2\", \"kind\": \"cue\", \"frame\": 9600, "
                            "\"label\": \"Cue\" },"
                            "{ \"id\": \"m-3\", \"kind\": \"point\", \"frame\": 14400, "
                            "\"label\": \"Kept\" }");

    const auto loaded = StudioProject::load (fixture.root);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    REQUIRE (loaded.project->getMarkers().size() == 1);
    CHECK (loaded.project->getMarkers()[0].label == "Kept");
    const auto warnings = loaded.project->getWarnings().joinIntoString (" ");
    CHECK (warnings.contains ("endFrame < frame"));
    CHECK (warnings.contains ("unknown kind"));
}

TEST_CASE ("StudioProject skips a marker with an unusable frame (1e18) instead of failing")
{
    ConcertFixture fixture ("huge-frame", { "mic_1" },
                            "{ \"id\": \"m-1\", \"kind\": \"point\", "
                            "\"frame\": 1000000000000000000, \"label\": \"Huge\" }");

    const auto loaded = StudioProject::load (fixture.root);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    CHECK (loaded.project->getMarkers().empty());
    CHECK (loaded.project->getWarnings().joinIntoString (" ").contains ("no valid non-negative frame"));
}

TEST_CASE ("StudioProject rejects a manifest that is not valid JSON (NaN frame)")
{
    ConcertFixture fixture ("nan-frame", { "mic_1" },
                            "{ \"id\": \"m-1\", \"kind\": \"point\", "
                            "\"frame\": NaN, \"label\": \"NaN\" }");

    const auto loaded = StudioProject::load (fixture.root);
    CHECK_FALSE (loaded.success);
    CHECK (loaded.error.contains ("Could not parse"));
}

TEST_CASE ("StudioProject refuses a directory that is neither a cm project nor a recording root")
{
    const auto dir = studioUnitScratchDir ("studio-project-empty");
    const auto loaded = StudioProject::load (dir);
    CHECK_FALSE (loaded.success);
    CHECK (loaded.error.contains ("raw/recording.json"));
    CHECK (loaded.error.contains ("record.json"));
}

TEST_CASE ("StudioProject opens a bare recording root read-only, with an explicit warning")
{
    const auto root = studioUnitScratchDir ("recording-root");
    writeStudioChannelWav (root.getChildFile ("audiofiles").getChildFile ("01_mic_1.wav"), 0.1);
    writeStudioChannelWav (root.getChildFile ("audiofiles").getChildFile ("02_room_l.wav"), 0.1);
    writeStudioChannelWav (root.getChildFile ("audiofiles").getChildFile ("03_room_r.wav"), 0.1);

    root.getChildFile ("record.json").replaceWithText (
        makeV3Manifest ({ "mic_1", "room_l", "room_r" }, 48000.0,
                        "{ \"id\": \"m-1\", \"kind\": \"point\", \"frame\": 48000, \"label\": \"Song 1\" }"));

    const auto loaded = StudioProject::load (root);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    CHECK (loaded.project->getKind() == StudioProject::Kind::recordingSession);
    CHECK (loaded.project->isRecordingSession());
    CHECK (loaded.project->getStudioDirectory() == root.getChildFile ("studio"));
    REQUIRE (loaded.project->getChannels().size() == 3);
    CHECK (loaded.project->getChannels()[1].file.getParentDirectory() == root.getChildFile ("audiofiles"));
    REQUIRE (loaded.project->getLinkGroups().size() == 1); // room_l + room_r
    CHECK (loaded.project->getWarnings().joinIntoString (" ").contains ("next to the recording"));
}

TEST_CASE ("StudioProject warns about a degraded/failed source session status")
{
    for (auto* status : { "degraded", "failed" })
    {
        ConcertFixture fixture ("status", { "mic_1" });
        auto manifest = fixture.root.getChildFile ("raw").getChildFile ("recording.json");
        manifest.replaceWithText (manifest.loadFileAsString().replace ("\"status\": \"completed\"",
                                                                       "\"status\": \"" + juce::String (status) + "\""));

        const auto loaded = StudioProject::load (fixture.root);
        INFO (status);
        REQUIRE (loaded.success);
        CHECK (loaded.project->getWarnings().joinIntoString (" ").contains (status));
    }
}

TEST_CASE ("StudioProject ignores an unreferenced extra WAV and warns on a stereo source")
{
    ConcertFixture fixture ("stereo", { "board_l", "board_r" });
    // Replace the mono board_l with a stereo file: imported as a stereo track.
    writeStudioChannelWav (fixture.root.getChildFile ("raw").getChildFile ("tracks")
                               .getChildFile ("01_board_l.wav"),
                           0.1, 2);

    const auto loaded = StudioProject::load (fixture.root);
    REQUIRE (loaded.success);
    CHECK (loaded.project->getChannels()[0].numChannels == 2);
    CHECK (loaded.project->getWarnings().joinIntoString (" ").contains ("stereo"));
}

TEST_CASE ("StudioProject notes.json round-trips the role map, markers and link groups")
{
    const auto studioDir = studioUnitScratchDir ("studio-notes").getChildFile ("studio");

    StudioProject::Notes notes;
    notes.studioVersion = "0.1.3";
    notes.sourceKind = "concert-project";
    notes.slug = "lissa-day-041226";
    notes.concert = juce::String::fromUTF8 ("Lissa Day");
    notes.sampleRate = 48000;
    notes.channelCount = 2;

    juce::DynamicObject::Ptr track (new juce::DynamicObject());
    track->setProperty ("trackIndex", 0);
    track->setProperty ("channelIndex", 3);
    track->setProperty ("role", "room_l");
    track->setProperty ("file", "../raw/tracks/03_room_l.wav");
    notes.tracks.add (juce::var (track.get()));

    juce::DynamicObject::Ptr region (new juce::DynamicObject());
    region->setProperty ("id", "m-1");
    region->setProperty ("kind", "region");
    region->setProperty ("label", juce::String::fromUTF8 ("Нико - трек 1"));
    region->setProperty ("startFrame", (juce::int64) 52102776);
    region->setProperty ("endFrame", (juce::int64) 56912432);
    notes.markers.add (juce::var (region.get()));

    juce::DynamicObject::Ptr group (new juce::DynamicObject());
    group->setProperty ("id", "pair_room");
    group->setProperty ("kind", "stereo_pair");
    juce::Array<juce::var> roles { juce::var ("room_l"), juce::var ("room_r") };
    juce::Array<juce::var> indices { juce::var (0), juce::var (1) };
    group->setProperty ("roles", roles);
    group->setProperty ("trackIndices", indices);
    notes.linkGroups.add (juce::var (group.get()));

    juce::String error;
    REQUIRE (StudioProject::writeNotesFile (studioDir, notes, error));
    REQUIRE (error.isEmpty());

    StudioProject::Notes restored;
    REQUIRE (StudioProject::readNotesFile (studioDir, restored, error));
    CHECK (restored.version == 1);
    CHECK (restored.slug == "lissa-day-041226");
    CHECK (restored.concert == juce::String::fromUTF8 ("Lissa Day"));
    REQUIRE (restored.tracks.size() == 1);
    CHECK (restored.tracks[0].getProperty (juce::Identifier ("role"), {}).toString() == "room_l");
    REQUIRE (restored.markers.size() == 1);
    CHECK ((juce::int64) restored.markers[0].getProperty (juce::Identifier ("endFrame"), {}) == 56912432);
    REQUIRE (restored.linkGroups.size() == 1);
    CHECK (restored.linkGroups[0].getProperty (juce::Identifier ("id"), {}).toString() == "pair_room");
}

TEST_CASE ("StudioProject sanitises a role into the cm file stem")
{
    CHECK (StudioProject::fileStemForChannel (3, "Room L") == "03_room_l.wav");
    CHECK (StudioProject::fileStemForChannel (18, "vox-2!") == "18_vox_2_.wav");
    CHECK (StudioProject::fileStemForChannel (1, "") == "01_channel.wav");
}

//------------------------------------------------------------------------------
// Manifest-shape negatives (review R1): channel identity/path safety and the
// v3 structural blocks. Marker problems are warnings (tested above); everything
// that could point the import at the wrong audio is a hard error.
namespace
{
    struct RawConcertFixture
    {
        juce::File root;

        RawConcertFixture (const juce::String& name, const juce::StringArray& channelBlocks,
                           const juce::StringArray& fileBlocks, const juce::String& markersJson,
                           bool includeFormat = true)
        {
            root = studioUnitScratchDir ("studio-raw-" + name);

            juce::String manifest ("{ \"schemaVersion\": \"3\", \"slug\": \"s\", \"concert\": \"c\", ");

            if (includeFormat)
                manifest << "\"format\": { \"sampleRate\": 48000 }, ";

            manifest << "\"channels\": [ " << channelBlocks.joinIntoString (", ") << " ], "
                     << "\"files\": [ " << fileBlocks.joinIntoString (", ") << " ], "
                     << "\"edits\": { \"version\": 1, \"markers\": [ " << markersJson << " ] } }\n";

            auto file = root.getChildFile ("raw").getChildFile ("recording.json");
            file.getParentDirectory().createDirectory();
            file.replaceWithText (manifest);
        }
    };
}

TEST_CASE ("StudioProject rejects duplicate and out-of-range channel indices")
{
    SUBCASE ("duplicate index")
    {
        RawConcertFixture fixture ("dup-index",
                                   { channelBlock (1, "mic_1", "mic_1", 1, "01_mic_1.wav"),
                                     channelBlock (1, "mic_2", "mic_2", 2, "01_mic_2.wav") },
                                   { fileBlock (1, "01_mic_1.wav") }, "");
        const auto loaded = StudioProject::load (fixture.root);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("duplicate channel index"));
    }

    SUBCASE ("index above 32")
    {
        RawConcertFixture fixture ("index-33",
                                   { channelBlock (33, "mic_1", "mic_1", 1, "33_mic_1.wav") },
                                   { fileBlock (33, "33_mic_1.wav") }, "");
        const auto loaded = StudioProject::load (fixture.root);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("valid 1-based index"));
    }
}

TEST_CASE ("StudioProject rejects a missing format block and an empty channel list")
{
    SUBCASE ("missing format")
    {
        RawConcertFixture fixture ("no-format",
                                   { channelBlock (1, "mic_1", "mic_1", 1, "01_mic_1.wav") },
                                   { fileBlock (1, "01_mic_1.wav") }, "", false);
        const auto loaded = StudioProject::load (fixture.root);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("missing format"));
    }

    SUBCASE ("empty channels")
    {
        RawConcertFixture fixture ("no-channels", {}, {}, "");
        const auto loaded = StudioProject::load (fixture.root);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("channels[] is empty"));
    }
}

TEST_CASE ("StudioProject rejects a fileName that could escape the audio directory")
{
    struct Case { const char* fileName; };
    const Case cases[] = { { "../01_mic_1.wav" }, { "01_../mic_1.wav" },
                           { "01_mic/1.wav" }, { "/tmp/01_mic_1.wav" } };

    for (auto& testCase : cases)
    {
        RawConcertFixture fixture ("unsafe-name",
                                   { channelBlock (1, "mic_1", "mic_1", 1, testCase.fileName) },
                                   { fileBlock (1, "01_mic_1.wav") }, "");
        const auto loaded = StudioProject::load (fixture.root);

        INFO ("fileName: " << testCase.fileName);
        CHECK_FALSE (loaded.success);
        CHECK (loaded.error.contains ("unsafe fileName"));
    }
}

TEST_CASE ("StudioProject warns (not fails) on duplicate roles and keeps both channels")
{
    RawConcertFixture fixture ("dup-role",
                               { channelBlock (1, "mic_1", "mic_1", 1, "01_mic_1.wav"),
                                 channelBlock (2, "mic_1", "mic_1", 2, "02_mic_1.wav") },
                               { fileBlock (1, "01_mic_1.wav"), fileBlock (2, "02_mic_1.wav") },
                               "");

    writeStudioChannelWav (fixture.root.getChildFile ("raw").getChildFile ("tracks")
                               .getChildFile ("01_mic_1.wav"), 0.1);
    writeStudioChannelWav (fixture.root.getChildFile ("raw").getChildFile ("tracks")
                               .getChildFile ("02_mic_1.wav"), 0.1);

    const auto loaded = StudioProject::load (fixture.root);
    INFO (loaded.error);
    REQUIRE (loaded.success);
    REQUIRE (loaded.project->getChannels().size() == 2);
    CHECK (loaded.project->getChannels()[0].role == "mic_1");
    CHECK (loaded.project->getChannels()[1].role == "mic_1");
    CHECK (loaded.project->getWarnings().joinIntoString (" ").contains ("Duplicate channel role"));
}

TEST_CASE ("StudioProject accepts a path to the manifest instead of its directory")
{
    SUBCASE ("raw/recording.json")
    {
        ConcertFixture fixture ("manifest-path", { "mic_1" });
        const auto loaded = StudioProject::load (fixture.root.getChildFile ("raw")
                                                     .getChildFile ("recording.json"));
        INFO (loaded.error);
        REQUIRE (loaded.success);
        CHECK (loaded.project->getRoot() == fixture.root);
    }

    SUBCASE ("record.json")
    {
        const auto root = studioUnitScratchDir ("manifest-record");
        writeStudioChannelWav (root.getChildFile ("audiofiles").getChildFile ("01_mic_1.wav"), 0.1);
        root.getChildFile ("record.json").replaceWithText (makeV3Manifest ({ "mic_1" }, 48000.0, ""));

        const auto loaded = StudioProject::load (root.getChildFile ("record.json"));
        INFO (loaded.error);
        REQUIRE (loaded.success);
        CHECK (loaded.project->getRoot() == root);
        CHECK (loaded.project->isRecordingSession());
    }
}

//==============================================================================
// Epic 9 (stage R2-A1): concert-master compatible recording session.
//
// `ConcertRecording.cpp` is engine-free, so the whole on-disk contract (file
// names, record.json v3, journal.jsonl, sha256, reopening through StudioProject)
// is exercised here with synthetic take files instead of audio hardware:
// `noteTakeFile` + `tick` + `finalize` stand in for what the Tracktion take
// writer does during a real recording.
namespace
{
    /** Writes a mono 24-bit/48 kHz WAV with `frames` frames (a stand-in for the
        engine's take file). */
    juce::File writeTakeWav (const juce::File& file, juce::int64 frames,
                             double sampleRate = 48000.0, int numChannels = 1)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

        auto writer = wav.createWriterFor (stream,
                                           juce::AudioFormatWriterOptions{}
                                               .withSampleRate (sampleRate)
                                               .withNumChannels (numChannels)
                                               .withBitsPerSample (24));

        if (writer == nullptr)
            return {};

        juce::AudioBuffer<float> buffer (numChannels, (int) juce::jmax ((juce::int64) 1, frames));
        buffer.clear();

        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                buffer.setSample (ch, i, 0.01f * (float) ((i % 97) - 48));

        writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
        writer.reset();
        return file;
    }

    /** Allocated bytes on disk (`st_blocks * 512` on POSIX). */
    juce::int64 allocatedBytesOnDisk (const juce::File& file)
    {
       #if JUCE_MAC || JUCE_LINUX
        struct stat info = {};

        if (::stat (file.getFullPathName().toRawUTF8(), &info) != 0)
            return -1;

        return (juce::int64) info.st_blocks * 512;
       #else
        return file.getSize();
       #endif
    }

    /** Sparse-extends (or shrinks) a file without writing payload bytes. */
    bool resizeFileOnDisk (const juce::File& file, juce::int64 newSize)
    {
       #if JUCE_MAC || JUCE_LINUX
        return ::truncate (file.getFullPathName().toRawUTF8(), (off_t) newSize) == 0;
       #else
        return false;
       #endif
    }

    /** A RIFF/WAVE file with a `JUNK` chunk before `fmt`, so `data` does NOT sit
        at the canonical offset 44 (mirrors the `bext`/`iXML` chunks the engine
        writes). `declaredDataBytes` < 0 writes the real payload size. */
    juce::File writeWavWithJunk (const juce::File& file, juce::int64 frames,
                                 juce::int64 declaredDataBytes = -1)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();

        juce::MemoryOutputStream out;
        auto writeU32 = [&out] (juce::uint32 value)
        {
            char bytes[4] = { (char) (value & 0xff), (char) ((value >> 8) & 0xff),
                              (char) ((value >> 16) & 0xff), (char) ((value >> 24) & 0xff) };
            out.write (bytes, 4);
        };
        auto writeU16 = [&out] (juce::uint16 value)
        {
            char bytes[2] = { (char) (value & 0xff), (char) ((value >> 8) & 0xff) };
            out.write (bytes, 2);
        };

        const juce::int64 dataBytes = frames * 3;
        const juce::uint32 announced = declaredDataBytes < 0 ? (juce::uint32) dataBytes
                                                             : (juce::uint32) declaredDataBytes;

        out.write ("RIFF", 4);
        writeU32 ((juce::uint32) (4 + (8 + 36) + (8 + 16) + (8 + dataBytes)));
        out.write ("WAVE", 4);
        out.write ("JUNK", 4);
        writeU32 (36);

        for (int i = 0; i < 36; ++i)
            out.writeByte (0);

        out.write ("fmt ", 4);
        writeU32 (16);
        writeU16 (1);                       // PCM
        writeU16 (1);                       // mono
        writeU32 (48000);
        writeU32 (48000 * 3);               // byte rate
        writeU16 (3);                       // block align
        writeU16 (24);
        out.write ("data", 4);
        writeU32 (announced);

        for (juce::int64 i = 0; i < dataBytes; ++i)
            out.writeByte ((char) (i % 251 == 0 ? 7 : 0));

        out.flush();

        juce::FileOutputStream stream (file);
        stream.write (out.getData(), out.getDataSize());
        stream.flush();
        return file;
    }

    /** The required top-level keys of record.schema.json (v3). `clips` is
        required by the allOf branch, not by the `required` list. */
    const char* const requiredRecordFields[] = {
        "schemaVersion", "sessionId", "slug", "concert", "createdAt", "createdBy", "status",
        "language", "device", "format", "tap", "channels", "gainPolicy", "backup", "monitor",
        "telemetry", "journal", "files", "clips", "edits", "repair", "summary", "runbookVersion"
    };

    void checkRequiredRecordFields (const juce::var& record)
    {
        auto* object = record.getDynamicObject();
        REQUIRE (object != nullptr);

        for (auto* field : requiredRecordFields)
            CHECK_MESSAGE (object->hasProperty (field), "missing record.json field: " << field);

        for (auto& entry : object->getProperties())
        {
            bool known = false;

            for (auto* field : requiredRecordFields)
                if (entry.name.toString() == field)
                    known = true;

            CHECK_MESSAGE (known, "unexpected record.json field: " << entry.name);
        }
    }

    juce::StringArray readJournalLines (const juce::File& file)
    {
        juce::StringArray lines;
        lines.addLines (file.loadFileAsString());
        lines.removeEmptyStrings();
        return lines;
    }
}

TEST_CASE ("ConcertSessionPlan: roles, slugs and file names follow the cm convention (DATA-31..35)")
{
    using Plan = rrs::ConcertSessionPlan;

    CHECK (Plan::sanitizeRole ("kick") == "kick");
    CHECK (Plan::sanitizeRole ("Vocal 1") == "vocal_1");
    CHECK (Plan::sanitizeRole ("Room L") == "room_l");
    CHECK (Plan::sanitizeRole ("../etc") == "etc");
    CHECK (Plan::sanitizeRole ("../../passwd") == "passwd");
    CHECK (Plan::sanitizeRole ("a/b\\c") == "a_b_c");
    CHECK (Plan::sanitizeRole ("   ") == "unknown");
    CHECK (Plan::sanitizeRole ("") == "unknown");
    CHECK (Plan::sanitizeRole ("!!!") == "unknown");
    // Cyrillic is transliterated (cm's `slugify_concert` table), not dropped.
    CHECK (Plan::sanitizeRole (juce::String::fromUTF8 ("\xd0\x91\xd0\xbe\xd1\x87\xd0\xba\xd0\xb0"))
           == "bochka");
    CHECK (Plan::sanitizeRole (juce::String::fromUTF8 ("\xd0\x9c\xd0\xb8\xd0\xba\xd1\x80\xd0\xbe\xd1\x84\xd0\xbe\xd0\xbd 2"))
           == "mikrofon_2");

    CHECK (Plan::fileNameForChannel (1, "kick") == "01_kick.wav");
    CHECK (Plan::fileNameForChannel (18, "Room R") == "18_room_r.wav");
    CHECK (Plan::fileNameForChannel (7, "../x") == "07_x.wav");

    CHECK (Plan::slugify ("RAW Fest 2026") == "raw-fest-2026");
    CHECK (Plan::slugify (juce::String::fromUTF8 ("\xd0\x9b\xd0\xb8\xd1\x81\xd1\x81\xd0\xb0 Day 04.12.26"))
           == "lissa-day-04-12-26");
    CHECK (Plan::slugify ("") == "concert");

    const auto id = Plan::makeSessionId (1770000000000LL, 0x00abcdef);
    CHECK (id.startsWith ("rec-"));
    CHECK (id.length() == 26);
    CHECK (id.endsWith ("-abcdef"));

    CHECK (Plan::presetRoles ("band-18").size() == 18);
    CHECK (Plan::presetNames ("band-18").size() == 18);
    CHECK (Plan::presetRoles ("board-2") == juce::StringArray { "board_l", "board_r" });
    CHECK (Plan::presetRoles ("nope").isEmpty());
}

TEST_CASE ("ConcertSessionPlan::fromRequest sanitises roles, rejects duplicates and empty lists")
{
    const auto parent = studioUnitScratchDir ("concert-plan");
    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "RAW Fest 2026";

    SUBCASE ("an empty role list is rejected")
    {
        rrs::ConcertSessionPlan plan;
        juce::String error;
        juce::StringArray warnings;
        CHECK_FALSE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));
        CHECK (error.contains ("at least one"));
    }

    SUBCASE ("a dirty role is sanitised with a warning, not silently")
    {
        request.roles = { "Kick", "../room L" };
        rrs::ConcertSessionPlan plan;
        juce::String error;
        juce::StringArray warnings;
        INFO (error);
        REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

        REQUIRE (plan.getChannels().size() == 2);
        CHECK (plan.getChannels()[0].role == "kick");
        CHECK (plan.getChannels()[1].role == "room_l");
        CHECK (plan.getChannels()[1].name == "room_l");
        CHECK (plan.getChannels()[1].hardwareInput == 2);
        CHECK (warnings.size() == 2);
        CHECK (plan.fileForChannel (2).getFileName() == "02_room_l.wav");
        CHECK (plan.getRoot() == parent.getChildFile ("raw-fest-2026"));
    }

    SUBCASE ("duplicate roles (case-insensitively) are a session error")
    {
        request.roles = { "mic_1", "MIC 1" };
        rrs::ConcertSessionPlan plan;
        juce::String error;
        juce::StringArray warnings;
        CHECK_FALSE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));
        CHECK (error.contains ("Duplicate"));
    }

    SUBCASE ("a non-48 kHz or non-24-bit device is refused, never resampled")
    {
        request.roles = { "mic_1" };
        request.sampleRate = 44100;
        rrs::ConcertSessionPlan plan;
        juce::String error;
        juce::StringArray warnings;
        CHECK_FALSE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));
        CHECK (error.contains ("48000"));

        request.sampleRate = 48000;
        request.bitDepth = 16;
        CHECK_FALSE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));
        CHECK (error.contains ("24-bit"));
    }

    SUBCASE ("an unwritable destination is reported")
    {
        auto locked = parent.getChildFile ("locked");
        locked.createDirectory();

        if (! locked.setReadOnly (true))
        {
            MESSAGE ("skipped: cannot drop write permission");
            return;
        }

        auto nested = locked.getChildFile ("session");
        const bool stillWritable = nested.createDirectory() && nested.deleteRecursively();

        if (stillWritable)
        {
            locked.setReadOnly (false);
            MESSAGE ("skipped: running with privileges that ignore directory permissions");
            return;
        }

        rrs::ConcertSessionRequest unwritable = request;
        unwritable.roles = { "mic_1" };
        unwritable.parentDirectory = nested;

        rrs::ConcertSessionPlan plan;
        juce::String error;
        juce::StringArray warnings;

        const bool planned = rrs::ConcertSessionPlan::fromRequest (unwritable, plan, error, warnings);

        locked.setReadOnly (false);     // restore before asserting/cleanup

        CHECK_FALSE (planned);
        CHECK (error.isNotEmpty());
    }
}

TEST_CASE ("ConcertRecorder writes a cm-compatible session (record.json v3, journal.jsonl)")
{
    auto parent = studioUnitScratchDir ("concert-record");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "RAW Fest 2026";
    request.roles = { "kick", "snare", "room_l" };
    request.deviceKind = "XR18";
    request.deviceName = "Behringer XR18";
    request.deviceBackend = "alsa";
    request.deviceId = "hw:CARD=XR18";
    request.bufferFrames = 256;

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    INFO (error);
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));
    INFO (error);
    CHECK (plan.getRecordFile().existsAsFile());
    CHECK (plan.getJournalFile().existsAsFile());
    CHECK (plan.getAudioDirectory().isDirectory());

    // While recording: the document is valid but has no files/clips yet.
    {
        auto record = recorder.readRecordJson();
        checkRequiredRecordFields (record);
        CHECK (record.getProperty ("status", juce::var()).toString() == "recording");
        CHECK (record.getProperty ("files", juce::var()).getArray() != nullptr);
        CHECK (record.getProperty ("files", juce::var()).getArray()->isEmpty());
    }

    // The engine's take files, one per channel (0.25 s == 12000 frames).
    const juce::int64 frames = 12000;

    for (int i = 1; i <= 3; ++i)
    {
        const auto file = writeTakeWav (recorder.segmentFileFor (i, 1), frames);
        REQUIRE (file.existsAsFile());
        recorder.noteTakeFile (i, file);
    }

    recorder.tick();
    CHECK (recorder.hasTakeFiles());
    CHECK (recorder.getTakeFrames() == frames);

    REQUIRE (recorder.finalize (/*synchronousHashes=*/true));
    CHECK_FALSE (recorder.isActive());

    // --- record.json --------------------------------------------------------
    const auto record = recorder.readRecordJson();
    checkRequiredRecordFields (record);

    CHECK (record.getProperty ("schemaVersion", juce::var()).toString() == "3");
    CHECK (record.getProperty ("runbookVersion", juce::var()).toString() == "3");
    CHECK (record.getProperty ("slug", juce::var()).toString() == "raw-fest-2026");
    CHECK (record.getProperty ("concert", juce::var()).toString() == "RAW Fest 2026");
    CHECK (record.getProperty ("status", juce::var()).toString() == "completed");
    CHECK (record.getProperty ("language", juce::var()).toString() == "ru");
    CHECK (record.getProperty ("createdBy", juce::var()).toString().startsWith ("cm-record/"));

    const auto sessionId = record.getProperty ("sessionId", juce::var()).toString();
    CHECK (sessionId.startsWith ("rec-"));
    CHECK (sessionId.length() == 26);

    {
        const auto format = record.getProperty ("format", juce::var());
        CHECK ((int) format.getProperty ("sampleRate", juce::var()) == 48000);
        CHECK (format.getProperty ("sampleFormat", juce::var()).toString() == "int24");
        CHECK ((int) format.getProperty ("bitDepth", juce::var()) == 24);
        CHECK (format.getProperty ("endianness", juce::var()).toString() == "little");
        CHECK (format.getProperty ("channelLayout", juce::var()).toString() == "mono");

        const auto device = record.getProperty ("device", juce::var());
        CHECK (device.getProperty ("kind", juce::var()).toString() == "XR18");
        CHECK (device.getProperty ("backend", juce::var()).toString() == "alsa");
        CHECK ((int) device.getProperty ("bufferFrames", juce::var()) == 256);
    }

    {
        auto* channels = record.getProperty ("channels", juce::var()).getArray();
        REQUIRE (channels != nullptr);
        REQUIRE (channels->size() == 3);

        const juce::StringArray expectedRoles { "kick", "snare", "room_l" };
        const juce::StringArray expectedFiles { "01_kick.wav", "02_snare.wav", "03_room_l.wav" };

        for (int i = 0; i < 3; ++i)
        {
            const auto& channel = channels->getReference (i);
            CHECK ((int) channel.getProperty ("index", juce::var()) == i + 1);
            CHECK (channel.getProperty ("role", juce::var()).toString() == expectedRoles[i]);
            CHECK (channel.getProperty ("fileName", juce::var()).toString() == expectedFiles[i]);
            CHECK ((int) channel.getProperty ("hardwareInput", juce::var()) == i + 1);
            CHECK (plan.getAudioDirectory().getChildFile (expectedFiles[i]).existsAsFile());
        }
    }

    {
        auto* files = record.getProperty ("files", juce::var()).getArray();
        REQUIRE (files != nullptr);
        REQUIRE (files->size() == 3);

        for (int i = 0; i < 3; ++i)
        {
            const auto& entry = files->getReference (i);
            const auto path = entry.getProperty ("path", juce::var()).toString();
            CHECK (path == rrs::ConcertSessionPlan::relativeFilePath (i + 1, plan.getChannels()[(size_t) i].role));
            CHECK (entry.getProperty ("format", juce::var()).toString() == "wav");
            CHECK ((juce::int64) entry.getProperty ("frames", juce::var()) == frames);
            CHECK ((juce::int64) entry.getProperty ("bytes", juce::var()) == frames * 3);
            CHECK ((juce::int64) entry.getProperty ("dataOffset", juce::var()) > 0);

            const auto file = plan.getAudioDirectory().getChildFile (
                juce::File (path).getFileName());
            const auto info = rrs::ConcertRecorder::readWavInfo (file);
            REQUIRE (info.valid);
            CHECK (info.frames == frames);
            CHECK (info.dataOffset == (juce::int64) entry.getProperty ("dataOffset", juce::var()));
            CHECK (info.dataBytes == (juce::int64) entry.getProperty ("bytes", juce::var()));

            CHECK (entry.getProperty ("sha256", juce::var()).toString()
                   == rrs::ConcertRecorder::sha256OfFile (file));
            CHECK (entry.getProperty ("sha256", juce::var()).toString().length() == 64);
        }
    }

    {
        auto* clips = record.getProperty ("clips", juce::var()).getArray();
        REQUIRE (clips != nullptr);
        REQUIRE (clips->size() == 3);

        for (int i = 0; i < 3; ++i)
        {
            const auto& clip = clips->getReference (i);
            CHECK (clip.getProperty ("id", juce::var()).toString() == "c-" + juce::String (i + 1));
            CHECK ((juce::int64) clip.getProperty ("timelineStartFrame", juce::var()) == 0);
            CHECK ((juce::int64) clip.getProperty ("lengthFrames", juce::var()) == frames);
            CHECK ((juce::int64) clip.getProperty ("fadeInFrames", juce::var()) == 0);
            CHECK ((juce::int64) clip.getProperty ("fadeOutFrames", juce::var()) == 0);

            auto* channels = clip.getProperty ("channels", juce::var()).getArray();
            auto* sources = clip.getProperty ("sources", juce::var()).getArray();
            REQUIRE (channels != nullptr);
            REQUIRE (sources != nullptr);
            REQUIRE (channels->size() == 1);
            REQUIRE (sources->size() == 1);
            CHECK ((int) channels->getReference (0) == i + 1);
            CHECK ((int) sources->getReference (0).getProperty ("channel", juce::var()) == i + 1);
            CHECK ((juce::int64) sources->getReference (0).getProperty ("startFrame", juce::var()) == 0);
        }
    }

    {
        const auto edits = record.getProperty ("edits", juce::var());
        CHECK ((int) edits.getProperty ("version", juce::var()) == 1);
        auto* markers = edits.getProperty ("markers", juce::var()).getArray();
        REQUIRE (markers != nullptr);
        CHECK (markers->isEmpty());

        const auto summary = record.getProperty ("summary", juce::var());
        CHECK (summary.getProperty ("durationSec", juce::var()).isDouble());
        CHECK ((double) summary.getProperty ("durationSec", juce::var())
               == doctest::Approx ((double) frames / 48000.0).epsilon (0.001));
        CHECK (summary.getProperty ("degradedReason", juce::var()).isVoid());
        CHECK (summary.getProperty ("startedAt", juce::var()).toString().endsWith ("Z"));
        CHECK (summary.getProperty ("finishedAt", juce::var()).toString().endsWith ("Z"));

        const auto repair = record.getProperty ("repair", juce::var());
        CHECK_FALSE ((bool) repair.getProperty ("required", juce::var()));

        const auto journal = record.getProperty ("journal", juce::var());
        CHECK (journal.getProperty ("path", juce::var()).toString() == "journal.jsonl");
        CHECK ((int) journal.getProperty ("formatVersion", juce::var()) == 1);
        CHECK ((juce::int64) journal.getProperty ("framesFlushed", juce::var()) == frames);
        CHECK ((juce::int64) journal.getProperty ("lastSeq", juce::var()) > 0);
    }

    // --- journal.jsonl ------------------------------------------------------
    {
        const auto lines = readJournalLines (plan.getJournalFile());
        REQUIRE (lines.size() >= 3);

        int expectedSeq = 1;

        for (auto& line : lines)
        {
            const auto event = juce::JSON::parse (line);
            INFO (line);
            REQUIRE (event.isObject());
            CHECK ((int) event.getProperty ("v", juce::var()) == 1);
            CHECK ((int) event.getProperty ("seq", juce::var()) == expectedSeq++);
            CHECK (event.getProperty ("at", juce::var()).toString().endsWith ("Z"));
            CHECK (event.getProperty ("kind", juce::var()).toString().isNotEmpty());
        }

        CHECK (juce::JSON::parse (lines[0]).getProperty ("kind", juce::var()).toString() == "header");
        CHECK (juce::JSON::parse (lines[lines.size() - 1]).getProperty ("kind", juce::var()).toString() == "stop");

        bool sawFrames = false;

        for (auto& line : lines)
        {
            const auto event = juce::JSON::parse (line);

            if (event.getProperty ("kind", juce::var()).toString() != "frames")
                continue;

            sawFrames = true;
            auto* list = event.getProperty ("ch", juce::var()).getArray();
            REQUIRE (list != nullptr);
            REQUIRE (list->size() == 3);
            CHECK ((juce::int64) list->getReference (0).getProperty ("frames", juce::var()) == frames);
            CHECK ((juce::int64) list->getReference (0).getProperty ("writtenBytes", juce::var()) == frames * 3);
        }

        CHECK (sawFrames);

        const auto header = juce::JSON::parse (lines[0]);
        auto* headerChannels = header.getProperty ("channels", juce::var()).getArray();
        REQUIRE (headerChannels != nullptr);
        REQUIRE (headerChannels->size() == 3);
        CHECK (headerChannels->getReference (0).getProperty ("file", juce::var()).toString()
               == "audiofiles/01_kick.wav");
        CHECK ((juce::int64) headerChannels->getReference (0).getProperty ("frameBytes", juce::var()) == 3);
    }

    // --- invariant: no phantom files in the manifest ------------------------
    //
    // The bug this locks: `record.json` listed 18 files while `audiofiles/` was
    // empty (the engine had deleted the takes). Every entry must describe a file
    // that is really on disk, with the exact size/frames/digest.
    {
        auto* files = record.getProperty ("files", juce::var()).getArray();
        REQUIRE (files != nullptr);
        CHECK_FALSE (files->isEmpty());

        juce::StringArray seenNames;

        for (auto& entry : *files)
        {
            const auto relative = entry.getProperty ("path", juce::var()).toString();
            const auto file = plan.getRoot().getChildFile (relative);
            INFO (relative);
            REQUIRE (file.existsAsFile());

            const auto info = rrs::ConcertRecorder::readWavInfo (file);
            REQUIRE (info.valid);
            CHECK (info.frames == (juce::int64) entry.getProperty ("frames", juce::var()));
            CHECK (info.dataBytes == (juce::int64) entry.getProperty ("bytes", juce::var()));
            CHECK (info.dataOffset == (juce::int64) entry.getProperty ("dataOffset", juce::var()));

            // `bytes` is the payload exactly as the header declares it; the file may
            // carry at most the RIFF pad byte after it.
            const auto onDisk = file.getSize();
            const auto expected = info.dataOffset + info.dataBytes;
            CHECK (onDisk >= expected);
            CHECK (onDisk <= expected + 1);

            CHECK (entry.getProperty ("sha256", juce::var()).toString()
                   == rrs::ConcertRecorder::sha256OfFile (file));

            seenNames.add (file.getFileName());
        }

        CHECK (plan.getAudioDirectory().findChildFiles (juce::File::findFiles, false, "*.wav").size()
               == files->size());

        // `cm` rejects a session whose channel lengths differ: the assembled files
        // must all be exactly the same length, with a digest present.
        juce::int64 firstFrames = -1;

        for (auto& entry : *files)
        {
            const auto frames = (juce::int64) entry.getProperty ("frames", juce::var());
            INFO (entry.getProperty ("path", juce::var()).toString());
            CHECK (frames > 0);
            CHECK (entry.getProperty ("sha256", juce::var()).toString().length() == 64);

            if (firstFrames < 0)
                firstFrames = frames;

            CHECK (frames == firstFrames);
        }
        CHECK_FALSE (plan.getAudioDirectory().getChildFile (".take").isDirectory());
        juce::ignoreUnused (seenNames);
    }

    // --- the just-recorded session opens through StudioProject---------------
    {
        const auto loaded = rrs::StudioProject::load (plan.getRoot());
        INFO (loaded.error);
        REQUIRE (loaded.success);

        const auto& project = *loaded.project;
        CHECK (project.isRecordingSession());
        CHECK (project.getSchemaVersion() == "3");
        CHECK (project.getSlug() == "raw-fest-2026");
        CHECK (project.getStatus() == "completed");
        CHECK (project.getChannels().size() == 3);
        CHECK (project.getMarkers().empty());
        REQUIRE (project.getChannels().size() == 3);
        CHECK (project.getChannels()[0].role == "kick");
        CHECK (project.getChannels()[2].role == "room_l");
        CHECK (project.getChannels()[0].lengthSeconds
               == doctest::Approx ((double) frames / 48000.0).epsilon (0.01));

        // A bare recording root carries at most the documented "no cm project"
        // note: no structural warnings (roles, file names, files[] all agree).
        for (auto& warning : project.getWarnings())
        {
            INFO (warning);
            CHECK (warning.containsIgnoreCase ("recording session"));
        }
    }
}

TEST_CASE ("ConcertRecorder reports a missing channel as degraded and fills hashes asynchronously")
{
    auto parent = studioUnitScratchDir ("concert-degraded");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Short Set";
    request.roles = { "board_l", "board_r" };

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    INFO (error);
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    // Only the first channel produced a file.
    const auto file = writeTakeWav (recorder.segmentFileFor (1, 1), 4800);
    recorder.noteTakeFile (1, file);
    recorder.tick();

    REQUIRE (recorder.finalize (/*synchronousHashes=*/false));

    const auto record = recorder.readRecordJson();
    CHECK (record.getProperty ("status", juce::var()).toString() == "degraded");
    CHECK (record.getProperty ("summary", juce::var()).getProperty ("degradedReason", juce::var()).toString()
           == "channel-error");
    CHECK ((bool) record.getProperty ("repair", juce::var()).getProperty ("required", juce::var()));

    // The asynchronous hash pass rewrites record.json; poll for it (bounded).
    bool sawHash = false;
    const auto deadline = juce::Time::currentTimeMillis() + 5000;

    while (juce::Time::currentTimeMillis() < deadline)
    {
        const auto current = recorder.readRecordJson();
        auto* files = current.getProperty ("files", juce::var()).getArray();

        if (files != nullptr && ! files->isEmpty()
            && files->getReference (0).getProperty ("sha256", juce::var()).toString().length() == 64)
        {
            sawHash = true;
            break;
        }

        juce::Thread::sleep (20);
    }

    CHECK (sawHash);
    if (sawHash)
        CHECK (recorder.readRecordJson().getProperty ("files", juce::var()).getArray()
                   ->getReference (0).getProperty ("sha256", juce::var()).toString()
               == rrs::ConcertRecorder::sha256OfFile (plan.fileForChannel (1)));

    // A session with no audio at all is `failed`, with the empty timeline.
    auto secondParent = studioUnitScratchDir ("concert-empty");

    rrs::ConcertSessionRequest emptyRequest = request;
    emptyRequest.parentDirectory = secondParent;
    emptyRequest.concert = "Nothing Recorded";

    rrs::ConcertSessionPlan emptyPlan;
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (emptyRequest, emptyPlan, error, warnings));

    rrs::ConcertRecorder emptyRecorder (emptyPlan);
    REQUIRE (emptyRecorder.begin (error));
    REQUIRE (emptyRecorder.finalize (true));

    // FR-CAP-28 Open: a session whose take NEVER started finalizes as `planned`
    // (cm DATA-04) with no degraded reason — not a misleading `failed`.
    const auto emptyRecord = emptyRecorder.readRecordJson();
    CHECK (emptyRecord.getProperty ("status", juce::var()).toString() == "planned");
    CHECK (emptyRecord.getProperty ("summary", juce::var())
               .getProperty ("degradedReason", juce::var()).toString().isEmpty());
    CHECK_FALSE ((bool) emptyRecord.getProperty ("repair", juce::var())
                     .getProperty ("required", juce::var()));
    CHECK (emptyRecord.getProperty ("clips", juce::var()).getArray() != nullptr);
    CHECK (emptyRecord.getProperty ("clips", juce::var()).getArray()->isEmpty());
    CHECK (emptyRecord.getProperty ("files", juce::var()).getArray()->isEmpty());
    CHECK (emptyRecord.getProperty ("channels", juce::var()).getArray() != nullptr);
    CHECK (emptyRecord.getProperty ("channels", juce::var()).getArray()->size() == 2);
}

TEST_CASE ("ConcertRecorder: Open without a take finalizes as planned and keeps files intact")
{
    auto parent = studioUnitScratchDir ("concert-open-planned");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Open Only";
    request.roles = { "kick", "snare" };

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    INFO (error);
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    // An unrelated file in the session root must survive a close without a take.
    // (The session root is created by `begin`; write the sentinel after it.)
    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));
    CHECK (recorder.getTakeFrames() == 0);
    CHECK_FALSE (recorder.hasTakeFiles());
    CHECK (recorder.isActive());

    const auto sentinel = plan.getRoot().getChildFile ("keep.txt");
    REQUIRE (sentinel.replaceWithText ("do not touch"));

    // No `record()` and no synthetic take: the session is just prepared.
    REQUIRE (recorder.finalize (/*synchronousHashes=*/true));
    CHECK_FALSE (recorder.isActive());
    CHECK (recorder.isFinalized());

    const auto record = recorder.readRecordJson();
    CHECK (record.getProperty ("status", juce::var()).toString() == "planned");
    CHECK (record.getProperty ("summary", juce::var())
               .getProperty ("degradedReason", juce::var()).toString().isEmpty());
    CHECK_FALSE ((bool) record.getProperty ("repair", juce::var())
                     .getProperty ("required", juce::var()));
    CHECK (record.getProperty ("files", juce::var()).getArray() != nullptr);
    CHECK (record.getProperty ("files", juce::var()).getArray()->isEmpty());
    CHECK (record.getProperty ("clips", juce::var()).getArray() != nullptr);
    CHECK (record.getProperty ("clips", juce::var()).getArray()->isEmpty());
    CHECK (record.getProperty ("channels", juce::var()).getArray() != nullptr);
    CHECK (record.getProperty ("channels", juce::var()).getArray()->size() == 2);
    CHECK (record.getProperty ("schemaVersion", juce::var()).toString() == "3");

    // No take files were invented.
    auto wavs = plan.getRoot().getChildFile ("audiofiles").findChildFiles (
        juce::File::findFiles, true, "*.wav");
    CHECK (wavs.isEmpty());

    // The unrelated file is intact.
    CHECK (sentinel.loadFileAsString() == "do not touch");

    // The journal carries the closing `stop` event with status `planned`.
    bool sawStop = false;

    for (auto& line : readJournalLines (plan.getJournalFile()))
    {
        const auto event = juce::JSON::parse (line);

        if (event.getProperty ("kind", juce::var()).toString() == "stop")
        {
            sawStop = true;
            CHECK (event.getProperty ("status", juce::var()).toString() == "planned");
        }
    }

    CHECK (sawStop);

    // A second recorder whose take DID start (a take file was requested) but wrote
    // zero frames stays `failed` / `channel-error` (not a clean `planned` session).
    auto secondParent = studioUnitScratchDir ("concert-open-attempted");
    rrs::ConcertSessionRequest attempted = request;
    attempted.parentDirectory = secondParent;
    attempted.concert = "Attempted";
    rrs::ConcertSessionPlan attemptedPlan;
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (attempted, attemptedPlan, error, warnings));
    rrs::ConcertRecorder attemptedRecorder (attemptedPlan);
    REQUIRE (attemptedRecorder.begin (error));
    attemptedRecorder.noteTakeFile (1, attemptedRecorder.segmentFileFor (1, 1));
    REQUIRE (attemptedRecorder.finalize (true));
    const auto attemptedRecord = attemptedRecorder.readRecordJson();
    CHECK (attemptedRecord.getProperty ("status", juce::var()).toString() == "failed");
    CHECK (attemptedRecord.getProperty ("summary", juce::var())
               .getProperty ("degradedReason", juce::var()).toString() == "channel-error");
}

TEST_CASE ("ConcertRecorder reads a data offset shifted by a JUNK chunk")
{
    const auto dir = studioUnitScratchDir ("concert-wavinfo");

    const auto canonical = writeTakeWav (dir.getChildFile ("canonical.wav"), 1000);
    const auto info = rrs::ConcertRecorder::readWavInfo (canonical);
    REQUIRE (info.valid);
    CHECK (info.channels == 1);
    CHECK (info.bitsPerSample == 24);
    CHECK (info.sampleRate == 48000.0);
    CHECK (info.frames == 1000);
    CHECK (info.dataOffset >= 44);

    const auto shifted = writeWavWithJunk (dir.getChildFile ("shifted.wav"), 1000);
    const auto shiftedInfo = rrs::ConcertRecorder::readWavInfo (shifted);
    REQUIRE (shiftedInfo.valid);
    CHECK (shiftedInfo.dataOffset == 12 + 8 + 36 + 8 + 16 + 8);
    CHECK (shiftedInfo.frames == 1000);
    CHECK (shiftedInfo.dataBytes == 3000);

    // A header the writer has not finalised yet (data size 0) still yields the
    // payload frames from the file size — that is what the live journal uses.
    const auto live = writeWavWithJunk (dir.getChildFile ("live.wav"), 500, 0);
    const auto liveInfo = rrs::ConcertRecorder::readWavInfo (live);
    REQUIRE (liveInfo.valid);
    CHECK (liveInfo.frames == 500);

    CHECK_FALSE (rrs::ConcertRecorder::readWavInfo (dir.getChildFile ("missing.wav")).valid);
}

TEST_CASE ("ConcertRecorder keeps the audio when the engine deletes a take mid-recording")
{
    // Tracktion's `EditPlaybackContext::clearNodes()` (any playback-graph rebuild,
    // e.g. the asynchronous device-list rebuild on a cold start) discards the
    // recording context and deletes its file. On real hardware that produced a
    // record.json full of files while `audiofiles/` stayed empty. The recorder
    // hard-links every take as soon as it appears, so the unlink cannot free the
    // data; the finalize restores the file and marks the session degraded.
    auto parent = studioUnitScratchDir ("concert-interrupted");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Interrupted";
    request.roles = { "r01", "r02" };

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    INFO (error);
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    // Segment 1: channel 1 writes 4800 frames, channel 2 writes 2400 and is then
    // deleted by the engine (`clearNodes()` -> `deleteFile()`), exactly like the
    // real discard. The take restarts into segment 2 and both segments are
    // concatenated at finalize.
    const auto first = writeTakeWav (recorder.segmentFileFor (1, 1), 4800);
    const auto second = writeTakeWav (recorder.segmentFileFor (2, 1), 2400);
    recorder.noteTakeFile (1, first);
    recorder.noteTakeFile (2, second);
    recorder.tick();
    CHECK (recorder.getTakeFrames() == 2400);

    REQUIRE (second.deleteFile());          // the engine discards segment 1
    recorder.tick();
    CHECK (recorder.wasInterrupted());
    CHECK (recorder.segmentLost());

    // The gap is measured from the loss to the first frame of the new segment;
    // a real rebuild takes ~1 s, a test must not race the millisecond clock.
    juce::Thread::sleep (20);

    recorder.beginSegment (2);
    const auto firstB = writeTakeWav (recorder.segmentFileFor (1, 2), 1600);
    const auto secondB = writeTakeWav (recorder.segmentFileFor (2, 2), 1600);
    recorder.noteTakeFile (1, firstB);
    recorder.noteTakeFile (2, secondB);
    recorder.tick();

    // Both channels now hold segment 1 + segment 2 (getTakeFrames is the MIN).
    CHECK (recorder.getTakeFrames() == 2400 + 1600);
    CHECK_FALSE (recorder.segmentLost());
    CHECK (recorder.getRestartCount() == 1);

    REQUIRE (recorder.finalize (/*synchronousHashes=*/true));

    // The audio survived: both files are back at their manifest paths.
    for (int i = 1; i <= 2; ++i)
    {
        const auto file = plan.fileForChannel (i);
        INFO (file.getFullPathName());
        CHECK (file.existsAsFile());
    }

    const auto record = recorder.readRecordJson();

    // OWNER REPORT 2026-12-11 (XR18): the engine rebuilds its device list right after the
    // start; the restart path recovers the take and loses the first ~1.8 s. The files are
    // intact and equal-length, so this is `completed` with the loss stated — not a
    // degradation and not a repair. (Here the loss is measured at ~20 ms of a 4000-frame
    // take, i.e. well inside the startup window.)
    CHECK_FALSE (recorder.wasDeviceLost());
    CHECK (record.getProperty ("status", juce::var()).toString() == "completed");
    CHECK (record.getProperty ("summary", juce::var())
               .getProperty ("degradedReason", juce::var()).isVoid());
    CHECK_FALSE ((bool) record.getProperty ("repair", juce::var())
                          .getProperty ("required", juce::var()));
    CHECK (recorder.getDegradedCause() == "start-gap");
    CHECK (recorder.getStartGapFrames() > 0);

    auto* files = record.getProperty ("files", juce::var()).getArray();
    REQUIRE (files != nullptr);
    REQUIRE (files->size() == 2);

    // Channel 1: 4800 + 1600; channel 2: 2400 (segment 1, preserved through the
    // hard-link twin) + 1600. The assembled file is the exact concatenation.
    // Both channels are trimmed to the shortest one (4000), so cm accepts the
    // session: equal lengths are an invariant, not a coincidence.
    const juce::int64 expectedFrames[2] = { 4000, 4000 };

    for (int i = 0; i < 2; ++i)
    {
        const auto& entry = files->getReference (i);
        const auto file = plan.getRoot().getChildFile (entry.getProperty ("path", juce::var()).toString());
        INFO (file.getFullPathName());
        REQUIRE (file.existsAsFile());

        const auto info = rrs::ConcertRecorder::readWavInfo (file);
        REQUIRE (info.valid);
        CHECK (info.channels == 1);
        CHECK (info.bitsPerSample == 24);
        CHECK (info.frames == expectedFrames[i]);
        CHECK (info.frames == (juce::int64) entry.getProperty ("frames", juce::var()));
        CHECK (info.dataBytes == (juce::int64) entry.getProperty ("bytes", juce::var()));
        CHECK ((juce::int64) entry.getProperty ("bytes", juce::var()) == expectedFrames[i] * 3);
        CHECK (entry.getProperty ("sha256", juce::var()).toString()
               == rrs::ConcertRecorder::sha256OfFile (file));
    }

    CHECK (record.getProperty ("summary", juce::var())
               .getProperty ("durationSec", juce::var()).isDouble());

    // The trim is reported in the journal (cm needs equal lengths; the longest
    // channel lost 6400 - 4000 = 2400 frames here).
    {
        int trimmed = -1;

        for (auto& line : readJournalLines (plan.getJournalFile()))
        {
            const auto event = juce::JSON::parse (line);

            if (event.getProperty ("code", juce::var()).toString() == "take.trimmed")
                trimmed = (int) event.getProperty ("frames", juce::var());
        }

        CHECK (trimmed == 2400);
    }

    // Invariants, not a wall-clock count: a real rebuild costs at least one
    // block, but the exact number of gap events is the engine's business.
    CHECK (recorder.getRestartCount() >= 1);
    CHECK (recorder.getSegmentIndex() >= 2);
    REQUIRE_FALSE (recorder.getGaps().empty());

    juce::int64 gapFrames = 0;

    for (auto& gap : recorder.getGaps())
    {
        CHECK (gap.startFrame >= 0);
        CHECK (gap.frames >= 0);
        gapFrames += gap.frames;
    }

    // The assembled length is the shortest channel, and the reported duration is
    // exactly that length (cm derives everything from the file headers).
    const auto summary = record.getProperty ("summary", juce::var());
    CHECK ((double) summary.getProperty ("durationSec", juce::var())
           == doctest::Approx (4000.0 / 48000.0).epsilon (0.001));

    auto* clips = record.getProperty ("clips", juce::var()).getArray();
    REQUIRE (clips != nullptr);
    REQUIRE (clips->size() == 2);

    for (auto& clip : *clips)
        CHECK ((juce::int64) clip.getProperty ("lengthFrames", juce::var()) == 4000);

    juce::ignoreUnused (gapFrames);

    CHECK_FALSE (plan.getAudioDirectory().getChildFile (".take").isDirectory());

    // The session (a startup restart with intact files, i.e. `completed`) still opens
    // through the studio's loader.
    const auto loaded = rrs::StudioProject::load (plan.getRoot());
    INFO (loaded.error);
    REQUIRE (loaded.success);
    CHECK (loaded.project->getStatus() == "completed");
    CHECK (loaded.project->getChannels().size() == 2);
}

//==============================================================================
// Epic 9 (R2-A2): recording safety — disk guard, device loss, flush, RF64.
namespace
{
    /** Builds a minimal RF64/WAVE file the way a crashed writer leaves it: a
        `ds64` chunk with zeroed 64-bit sizes and a `data` chunk marked
        0xFFFFFFFF, but real payload bytes on disk. */
    juce::File writeRf64WithZeroedDs64 (const juce::File& file, juce::int64 frames)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();

        juce::MemoryOutputStream out;

        auto putU32 = [&out] (juce::uint32 v)
        {
            char b[4] = { (char) (v & 0xff), (char) ((v >> 8) & 0xff),
                          (char) ((v >> 16) & 0xff), (char) ((v >> 24) & 0xff) };
            out.write (b, 4);
        };
        auto putU16 = [&out] (juce::uint16 v)
        {
            char b[2] = { (char) (v & 0xff), (char) ((v >> 8) & 0xff) };
            out.write (b, 2);
        };
        auto putU64 = [&out] (juce::uint64 v)
        {
            char b[8] = {};

            for (int i = 0; i < 8; ++i)
                b[i] = (char) ((v >> (8 * i)) & 0xff);

            out.write (b, 8);
        };

        const juce::int64 dataBytes = frames * 3;

        out.write ("RF64", 4);
        putU32 (0xffffffffu);                       // RF64 marker
        out.write ("WAVE", 4);
        out.write ("ds64", 4);
        putU32 (28);
        putU64 (0);                                 // riffSize: zeroed by the crash
        putU64 (0);                                 // dataSize: zeroed
        putU64 (0);                                 // sampleCount: zeroed
        putU32 (0);                                 // tableLength (ds64 body is 28 bytes)
        out.write ("fmt ", 4);
        putU32 (16);
        putU16 (1);                                 // PCM
        putU16 (1);                                 // mono
        putU32 (48000);
        putU32 (48000 * 3);
        putU16 (3);
        putU16 (24);
        out.write ("data", 4);
        putU32 (0xffffffffu);                       // RF64 convention

        for (juce::int64 i = 0; i < dataBytes; ++i)
            out.writeByte ((char) (i % 251 == 0 ? 9 : 0));

        out.flush();

        juce::FileOutputStream stream (file);
        stream.write (out.getData(), out.getDataSize());
        stream.flush();
        return file;
    }

    juce::uint64 readU64At (const juce::File& file, juce::int64 offset)
    {
        juce::FileInputStream in (file);
        char b[8] = {};

        if (! in.setPosition (offset) || in.read (b, 8) != 8)
            return 0;

        juce::uint64 v = 0;

        for (int i = 7; i >= 0; --i)
            v = (v << 8) | (juce::uint8) b[i];

        return v;
    }
}

TEST_CASE ("ConcertSessionPlan::checkFreeSpace refuses a take that does not fit (FR-CAP-10/22)")
{
    const auto parent = studioUnitScratchDir ("concert-preflight");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Space";
    request.roles = juce::StringArray { "r01", "r02", "r03", "r04",
                                        "r05", "r06", "r07", "r08" };
    request.durationLimitSeconds = 3600.0;

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    INFO (error);
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    const auto needed = rrs::ConcertSessionPlan::bytesForSeconds (8, 3600.0);
    CHECK (needed == (juce::int64) 8 * 48000 * 3 * 3600);

    juce::int64 neededBytes = 0, reserveBytes = 0;
    CHECK (plan.checkFreeSpace (needed * 4, error, neededBytes, reserveBytes));
    CHECK (neededBytes == needed);
    CHECK (reserveBytes >= rrs::ConcertSessionPlan::minimumReserveBytes);
    CHECK (error.isEmpty());

    // One byte short of "needed + head-room" must refuse, with both numbers in
    // the message (the UI shows it verbatim).
    CHECK_FALSE (plan.checkFreeSpace (needed + reserveBytes - 1, error, neededBytes, reserveBytes));
    CHECK (error.contains ("Not enough free disk space"));
    CHECK (error.contains ("GB"));

    // Unknown duration (the `--seconds`/UI path) reserves 15 min.
    request.durationLimitSeconds = 0.0;
    rrs::ConcertSessionPlan unknown;
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, unknown, error, warnings));

    juce::int64 unknownNeeded = 0, unknownReserve = 0;
    CHECK (unknown.checkFreeSpace (juce::int64 (1) << 40, error, unknownNeeded, unknownReserve));
    CHECK (unknownNeeded == rrs::ConcertSessionPlan::bytesForSeconds (8, 900.0));
}

TEST_CASE ("wavrepair recomputes the RF64 ds64 sizes after a crash (FR-CAP-8)")
{
    const auto dir = studioUnitScratchDir ("wavrepair-rf64");
    const auto file = writeRf64WithZeroedDs64 (dir.getChildFile ("take-rf64.wav"), 1000);
    REQUIRE (file.existsAsFile());

    const auto result = rrs::wavrepair::repairTruncatedHeader (file);
    INFO (result.detail);
    REQUIRE (result.wasRepaired());
    CHECK (result.dataBytes == 3000);
    CHECK (result.sampleFrames == 1000);

    // ds64: riffSize (offset 20), dataSize (28), sampleCount (36).
    CHECK (readU64At (file, 20) == (juce::uint64) (file.getSize() - 8));
    CHECK (readU64At (file, 28) == (juce::uint64) 3000);
    CHECK (readU64At (file, 36) == (juce::uint64) 1000);

    // Idempotent: a second pass finds the header consistent.
    const auto second = rrs::wavrepair::repairTruncatedHeader (file);
    CHECK (second.status == rrs::wavrepair::Result::Status::consistent);

    // An RF64 without a leading ds64 chunk is reported, never corrupted.
    const auto brokenDir = studioUnitScratchDir ("wavrepair-rf64-broken");
    const auto broken = brokenDir.getChildFile ("no-ds64.wav");
    {
        juce::MemoryOutputStream bytes;
        bytes.write ("RF64", 4);
        bytes.write ("\xff\xff\xff\xff", 4);
        bytes.write ("WAVE", 4);
        bytes.write ("fmt ", 4);
        bytes.write ("\x10\x00\x00\x00", 4);
        char zeros[16] = {};
        bytes.write (zeros, 16);

        juce::FileOutputStream stream (broken);
        stream.write (bytes.getData(), bytes.getDataSize());
        stream.flush();
    }

    const auto brokenResult = rrs::wavrepair::repairTruncatedHeader (broken);
    INFO (brokenResult.detail);
    CHECK (brokenResult.status == rrs::wavrepair::Result::Status::failed);
}

TEST_CASE ("ConcertRecorder records a device loss and finalizes degraded (FR-CAP-20/21)")
{
    auto parent = studioUnitScratchDir ("concert-device-loss");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Lost";
    request.roles = { "r01", "r02" };

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    INFO (error);
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    const auto first = writeTakeWav (recorder.segmentFileFor (1, 1), 4800);
    const auto second = writeTakeWav (recorder.segmentFileFor (2, 1), 4800);
    recorder.noteTakeFile (1, first);
    recorder.noteTakeFile (2, second);
    recorder.tick();

    recorder.noteDeviceLost ("audio-device-disappeared");
    CHECK (recorder.wasDeviceLost());
    REQUIRE (recorder.finalize (true));

    const auto record = recorder.readRecordJson();
    CHECK (record.getProperty ("status", juce::var()).toString() == "degraded");
    CHECK (record.getProperty ("summary", juce::var())
               .getProperty ("degradedReason", juce::var()).toString()
           == "device-lost");

    CHECK (recorder.getDegradedCause() == "device-lost");

    bool sawDeviceLost = false;

    for (auto& line : readJournalLines (plan.getJournalFile()))
    {
        const auto event = juce::JSON::parse (line);

        if (event.getProperty ("code", juce::var()).toString() == "device.lost")
        {
            sawDeviceLost = true;
            CHECK (event.getProperty ("reason", juce::var()).toString().isNotEmpty());
        }
    }

    CHECK (sawDeviceLost);

    // The files are still complete and consistent.
    auto* files = record.getProperty ("files", juce::var()).getArray();
    REQUIRE (files != nullptr);
    REQUIRE (files->size() == 2);

    for (auto& entry : *files)
    {
        const auto file = plan.getRoot().getChildFile (entry.getProperty ("path", juce::var()).toString());
        REQUIRE (file.existsAsFile());
        CHECK ((juce::int64) entry.getProperty ("frames", juce::var()) == 4800);
        CHECK (entry.getProperty ("sha256", juce::var()).toString().length() == 64);
    }
}

TEST_CASE ("ConcertRecorder trims a single long segment in place (equal lengths)")
{
    auto parent = studioUnitScratchDir ("concert-trim-single");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Trim";
    request.roles = { "a", "b" };

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    // One segment per channel, but one block longer on channel 1.
    const auto first = writeTakeWav (recorder.segmentFileFor (1, 1), 4800);
    const auto second = writeTakeWav (recorder.segmentFileFor (2, 1), 4288);
    recorder.noteTakeFile (1, first);
    recorder.noteTakeFile (2, second);
    recorder.tick();

    REQUIRE (recorder.finalize (true));
    CHECK (recorder.getTrimmedFrames() == 512);

    const auto record = recorder.readRecordJson();
    auto* files = record.getProperty ("files", juce::var()).getArray();
    REQUIRE (files != nullptr);
    REQUIRE (files->size() == 2);

    for (auto& entry : *files)
    {
        const auto file = plan.getRoot().getChildFile (entry.getProperty ("path", juce::var()).toString());
        REQUIRE (file.existsAsFile());

        const auto info = rrs::ConcertRecorder::readWavInfo (file);
        REQUIRE (info.valid);
        CHECK (info.frames == 4288);
        CHECK (info.frames == (juce::int64) entry.getProperty ("frames", juce::var()));
        CHECK (file.getSize() == info.dataOffset + info.dataBytes);   // trimmed in place, no tail
    }
}

//==============================================================================
// FR-CAP-30 / FR-CAP-31: recorder reliability hotfix guards + preallocation math.
TEST_CASE ("concert guards: lock lifetime and channel-affecting model diffs (FR-CAP-31)")
{
    using namespace rrs::concertguard;

    CHECK_FALSE (channelLockActive (false, false));
    CHECK_FALSE (channelLockActive (false, true));
    CHECK_FALSE (channelLockActive (true, false));
    CHECK (channelLockActive (true, true));

    const auto before = rrs::InputTrackModel::concertPreset (2, juce::StringArray { "kick", "snare" });

    // A no-op and the explicitly allowed live edits (volume/pan/name/trim) are safe.
    CHECK_FALSE (modelChangeAffectsChannelRecording (before, before));

    {
        auto after = before;
        after.setTrackVolumeDb (1, -3.0f);
        after.setTrackPan (2, 0.5f);
        after.setTrackName (1, "Lead");
        after.setInputTrimDb (1, -4.0f);
        CHECK_FALSE (modelChangeAffectsChannelRecording (before, after));
    }

    // Inputs: enable/arm/role/hardware changes stop or remap the channel.
    {
        auto after = before;
        after.setInputEnabled (2, false);
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }
    {
        auto after = before;
        after.setInputArmed (1, true);
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }
    {
        auto after = before;
        after.setInputRole (1, "kick2");
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }
    {
        auto after = before;
        after.setTrackInput (1, 2);
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }
    {
        auto after = before;
        after.removeInput (2);
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }

    // Tracks: disarm, add or remove remap/stop a channel.
    {
        auto after = before;
        after.setTrackArmed (1, true);
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }
    {
        auto after = before;
        after.addTrack (1);
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }
    {
        auto after = before;
        after.removeTrack (2);
        CHECK (modelChangeAffectsChannelRecording (before, after));
    }

    // The canonical Session refusal and the EN UI key are the same text.
    CHECK (juce::String (rrs::uiText (rrs::TextKey::Concert_ChannelLockedStatus,
                                      rrs::UiLanguage::En))
           == juce::String (channelLockedMessage));
}

TEST_CASE ("concert prealloc planning reserves only the delta and keeps a bounded tail (FR-CAP-30)")
{
    using namespace rrs::concertguard;

    const auto want = rrs::ConcertSessionPlan::bytesForSeconds (1, rrs::ConcertSessionPlan::defaultReservationSeconds);
    const auto step = rrs::ConcertSessionPlan::bytesForSeconds (1, 300.0);
    const auto low = step / lowWaterDivisor;

    // First reservation: the full initial target, delta = total.
    {
        const auto plan = planPreallocStep (0, 1000, want, step);
        CHECK (plan.reserve);
        CHECK (plan.newReserved == want);
        CHECK (plan.delta == want);
    }

    // Still above the low-water mark: no growth, no reservation call.
    {
        const auto plan = planPreallocStep (want, want - step, want, step);
        CHECK_FALSE (plan.reserve);
        CHECK (plan.delta == 0);
    }

    // Headroom dropped to/below the low-water mark: top up to written + step,
    // passing ONLY the delta (never the running total).
    {
        const auto written = want - low + 1;
        const auto plan = planPreallocStep (want, written, want, step);
        CHECK (plan.reserve);
        CHECK (plan.newReserved == written + step);
        CHECK (plan.delta == plan.newReserved - want);
        CHECK (plan.delta > 0);
        CHECK (plan.delta <= step);
    }

    // A small initial target (a short duration limit) still reserves that target;
    // the next tick tops it up by the delta.
    {
        const auto small = rrs::ConcertSessionPlan::bytesForSeconds (1, 1.0);
        const auto first = planPreallocStep (0, 344, small, step);
        CHECK (first.reserve);
        CHECK (first.newReserved == small);
        CHECK (first.delta == small);

        const auto second = planPreallocStep (small, 300, small, step);
        CHECK (second.reserve);
        CHECK (second.newReserved == 300 + step);
        CHECK (second.delta == second.newReserved - small);
        CHECK (second.delta <= step);
    }

    // Degenerate inputs: nothing to reserve / no step.
    {
        CHECK_FALSE (planPreallocStep (0, 0, 0, step).reserve);
        CHECK_FALSE (planPreallocStep (want, want, want, 0).reserve);
    }

    // 2-hour simulation (48 kHz / 24-bit mono = 144000 B/s, tick every 10 s):
    // the tail never exceeds the initial 15-minute reserve and ends within one
    // 5-minute growth step. (The old `reserved += step` trigger at 75 % of reserved
    // advanced the reservation 4/3 faster than the writer and grew without bound.)
    {
        const juce::int64 rate = 48000 * 3;
        juce::int64 reserved = 0;
        juce::int64 maxTail = 0;
        int growths = 0;

        for (int sec = 0; sec <= 7200; sec += 10)
        {
            const auto written = (juce::int64) sec * rate;
            const auto plan = planPreallocStep (reserved, written, want, step);

            if (plan.reserve)
            {
                CHECK (plan.delta > 0);

                if (growths == 0)
                    CHECK (plan.delta == want);       // the initial 15-minute reserve
                else
                    CHECK (plan.delta <= step + rate * 10);

                CHECK (plan.newReserved > reserved);
                reserved = plan.newReserved;
                ++growths;
            }

            maxTail = juce::jmax (maxTail, reserved - written);
        }

        const auto totalWritten = (juce::int64) 7200 * rate;
        const auto fifteenMinutesPerChannel = (juce::int64) 900 * rate;
        CHECK (maxTail == want);
        CHECK (maxTail <= fifteenMinutesPerChannel);
        CHECK (reserved - totalWritten <= step);
        CHECK (reserved < totalWritten + want);
        CHECK (growths > 10);
        CHECK (maxTail * 13 <= rrs::ConcertSessionPlan::bytesForSeconds (13, 900.0));
    }
}

TEST_CASE ("concert finalize releases the preallocated tail on every channel (FR-CAP-30 / FR-FILE-08)")
{
    auto parent = studioUnitScratchDir ("concert-prealloc-release");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Prealloc Release";
    request.roles = { "kick", "snare" };
    request.durationLimitSeconds = 60.0;

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    INFO (error);
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    const juce::int64 frames = 4800;
    const auto file1 = writeTakeWav (recorder.segmentFileFor (1, 1), frames);
    const auto file2 = writeTakeWav (recorder.segmentFileFor (2, 1), frames);
    // Reference payload digests BEFORE preallocation/finalize: the final file must
    // carry exactly the same bytes (prealloc and reclaim never touch the payload).
    const auto shaBefore1 = rrs::ConcertRecorder::sha256OfFile (file1);
    const auto shaBefore2 = rrs::ConcertRecorder::sha256OfFile (file2);
    recorder.noteTakeFile (1, file1);
    recorder.noteTakeFile (2, file2);
    recorder.tick();

    const auto wanted = rrs::ConcertSessionPlan::bytesForSeconds (1, 60.0);
    const auto before1 = allocatedBytesOnDisk (file1);
    const auto before2 = allocatedBytesOnDisk (file2);
    std::cout << "[prealloc] before finalize: size=" << file1.getSize()
              << " allocated=" << before1
              << " reservedTotal=" << recorder.getPreallocatedBytes() << "\n";

    const bool preallocHappened = recorder.getPreallocatedBytes() > 0;
    if (preallocHappened)
    {
        CHECK (recorder.getPreallocatedBytes() == wanted * 2);
        CHECK (before1 > file1.getSize() + 64 * 1024);
        CHECK (before2 > file2.getSize() + 64 * 1024);
    }
    else
    {
        MESSAGE ("preallocation not supported on this filesystem; checking release only");
    }

    REQUIRE (recorder.finalize (/*synchronousHashes=*/true));

    const auto record = recorder.readRecordJson();
    CHECK (record.getProperty ("status", juce::var()).toString() == "completed");
    auto* files = record.getProperty ("files", juce::var()).getArray();
    REQUIRE (files != nullptr);
    REQUIRE (files->size() == 2);

    for (auto& entry : *files)
    {
        const auto file = plan.getRoot().getChildFile (entry.getProperty ("path", juce::var()).toString());
        REQUIRE (file.existsAsFile());

        const auto info = rrs::ConcertRecorder::readWavInfo (file);
        REQUIRE (info.valid);
        CHECK (info.frames == frames);
        CHECK (file.getSize() == info.dataOffset + info.dataBytes);

        const auto allocated = allocatedBytesOnDisk (file);
        std::cout << "[prealloc] after finalize: " << file.getFileName() << " size=" << file.getSize()
                  << " allocated=" << allocated << "\n";

        CHECK (allocated >= file.getSize());
        CHECK (allocated <= file.getSize() + 64 * 1024);

        const auto channelIndex = (int) entry.getProperty ("channelIndex", juce::var());
        const auto expectedSha = channelIndex == 1 ? shaBefore1
                                : channelIndex == 2 ? shaBefore2
                                                    : juce::String();
        CHECK (expectedSha.length() == 64);
        CHECK (entry.getProperty ("sha256", juce::var()).toString() == expectedSha);
        CHECK (rrs::ConcertRecorder::sha256OfFile (file) == expectedSha);
    }
}

TEST_CASE ("concert finalize releases preallocated tails on the multi-segment path (FR-CAP-30)")
{
    auto parent = studioUnitScratchDir ("concert-prealloc-multiseg");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Prealloc Multi";
    request.roles = { "kick", "snare" };
    request.durationLimitSeconds = 60.0;

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    const auto s1a = writeTakeWav (recorder.segmentFileFor (1, 1), 2400);
    const auto s1b = writeTakeWav (recorder.segmentFileFor (2, 1), 2400);
    recorder.noteTakeFile (1, s1a);
    recorder.noteTakeFile (2, s1b);
    recorder.tick();

    recorder.beginSegment (2);
    const auto s2a = writeTakeWav (recorder.segmentFileFor (1, 2), 2400);
    const auto s2b = writeTakeWav (recorder.segmentFileFor (2, 2), 2400);
    recorder.noteTakeFile (1, s2a);
    recorder.noteTakeFile (2, s2b);
    recorder.tick();

    REQUIRE (recorder.finalize (true));

    const auto record = recorder.readRecordJson();
    CHECK (record.getProperty ("status", juce::var()).toString() == "completed");
    auto* files = record.getProperty ("files", juce::var()).getArray();
    REQUIRE (files != nullptr);
    REQUIRE (files->size() == 2);

    for (auto& entry : *files)
    {
        const auto file = plan.getRoot().getChildFile (entry.getProperty ("path", juce::var()).toString());
        REQUIRE (file.existsAsFile());
        const auto info = rrs::ConcertRecorder::readWavInfo (file);
        REQUIRE (info.valid);
        CHECK (info.frames == 4800);
        CHECK (file.getSize() == info.dataOffset + info.dataBytes);

        const auto allocated = allocatedBytesOnDisk (file);
        CHECK (allocated >= file.getSize());
        CHECK (allocated <= file.getSize() + 64 * 1024);
    }
}

TEST_CASE ("concert prealloc growth reserves only the delta on a real file (FR-CAP-30)")
{
   #if JUCE_MAC || JUCE_LINUX
    auto parent = studioUnitScratchDir ("concert-prealloc-growth");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Prealloc Growth";
    request.roles = { "kick" };
    request.durationLimitSeconds = 1.0;     // 144000 bytes initial target

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    const auto file = writeTakeWav (recorder.segmentFileFor (1, 1), 100);
    recorder.noteTakeFile (1, file);
    recorder.tick();

    const auto small = rrs::ConcertSessionPlan::bytesForSeconds (1, 1.0);
    const auto step = rrs::ConcertSessionPlan::bytesForSeconds (1, 300.0);

    if (recorder.getPreallocatedBytes() == 0)
    {
        MESSAGE ("preallocation not supported on this filesystem; growth delta check skipped");
        recorder.finalize (true);
        return;
    }

    REQUIRE (recorder.getPreallocatedBytes() == small);

    const auto info = rrs::ConcertRecorder::readWavInfo (file);
    REQUIRE (info.valid);

    // Tick 2: the tiny 1 s target is below the 1.25 min low-water mark, so the
    // planner tops up to written + 5 min.
    recorder.tick();
    const auto reservedAfterFirstGrow = recorder.getPreallocatedBytes();
    CHECK (reservedAfterFirstGrow == (juce::int64) (file.getSize() - info.dataOffset) + step);

    // Jump the logical size close to the reservation (sparse): headroom drops
    // below the low-water mark and the next tick grows again.
    const auto logicalTarget = info.dataOffset + (reservedAfterFirstGrow - step / 4) + 1;
    REQUIRE (resizeFileOnDisk (file, logicalTarget));
    recorder.tick();

    const auto reservedAfterSecondGrow = recorder.getPreallocatedBytes();
    const auto writtenNow = logicalTarget - info.dataOffset;
    CHECK (reservedAfterSecondGrow == writtenNow + step);

    const auto allocated = allocatedBytesOnDisk (file);
    std::cout << "[prealloc] growth: written=" << writtenNow
              << " reserved=" << reservedAfterSecondGrow
              << " allocated=" << allocated << "\n";

    // The delta calls must keep total allocation within the reservation (plus the
    // small initial header/data); a total-based F_PREALLOCATE accumulates ~43 MB
    // extra here (the 2026-12-19 incident scaled up).
    CHECK (allocated >= reservedAfterSecondGrow);
    CHECK (allocated <= reservedAfterSecondGrow + 64 * 1024);

    // Finalization trims the sparse tail away and reclaims the prealloc extent.
    REQUIRE (recorder.finalize (true));
    const auto finalFile = plan.fileForChannel (1);
    REQUIRE (finalFile.existsAsFile());
    const auto finalInfo = rrs::ConcertRecorder::readWavInfo (finalFile);
    REQUIRE (finalInfo.valid);
    CHECK (finalInfo.frames == 100);
    CHECK (finalFile.getSize() == finalInfo.dataOffset + finalInfo.dataBytes);
    const auto finalAllocated = allocatedBytesOnDisk (finalFile);
    CHECK (finalAllocated <= finalFile.getSize() + 64 * 1024);
   #else
    MESSAGE ("POSIX st_blocks/truncate not available on this platform");
   #endif
}

TEST_CASE ("concert finalize keeps the channel when the prealloc tail cannot be reclaimed (best effort)")
{
   #if JUCE_MAC || JUCE_LINUX
    auto parent = studioUnitScratchDir ("concert-prealloc-readonly");

    rrs::ConcertSessionRequest request;
    request.parentDirectory = parent;
    request.concert = "Prealloc ReadOnly";
    request.roles = { "kick" };
    request.durationLimitSeconds = 60.0;

    rrs::ConcertSessionPlan plan;
    juce::String error;
    juce::StringArray warnings;
    REQUIRE (rrs::ConcertSessionPlan::fromRequest (request, plan, error, warnings));

    rrs::ConcertRecorder recorder (plan);
    REQUIRE (recorder.begin (error));

    const auto file = writeTakeWav (recorder.segmentFileFor (1, 1), 100);
    const auto shaBefore = rrs::ConcertRecorder::sha256OfFile (file);
    recorder.noteTakeFile (1, file);
    recorder.tick();

    // Make the take file read-only after the prealloc: open(O_RDWR) for the reclaim
    // now fails for a non-root operator, while the audio bytes are intact.
    if (! file.setReadOnly (true))
    {
        MESSAGE ("cannot make the take file read-only; best-effort warning path skipped");
        REQUIRE (recorder.finalize (true));
        return;
    }

    REQUIRE (recorder.finalize (/*synchronousHashes=*/true));

    const auto record = recorder.readRecordJson();
    CHECK (record.getProperty ("status", juce::var()).toString() == "completed");
    const auto finalFile = plan.fileForChannel (1);
    REQUIRE (finalFile.existsAsFile());
    const auto info = rrs::ConcertRecorder::readWavInfo (finalFile);
    REQUIRE (info.valid);
    CHECK (info.frames == 100);
    CHECK (finalFile.getSize() == info.dataOffset + info.dataBytes);
    CHECK (rrs::ConcertRecorder::sha256OfFile (finalFile) == shaBefore);

    if (::geteuid() != 0)
    {
        const auto joinedWarnings = recorder.getWarnings().joinIntoString ("\n");
        INFO (joinedWarnings);
        CHECK (joinedWarnings.containsIgnoreCase ("Could not open"));
        CHECK (joinedWarnings.containsIgnoreCase ("left intact"));
    }
    else
    {
        MESSAGE ("running as root: open(O_RDWR) on a read-only file still succeeds");
    }

    finalFile.setReadOnly (false);
   #else
    MESSAGE ("POSIX permissions not available on this platform");
   #endif
}

//==============================================================================
// Epic 9 (R2-A3): concert recording UI model (no GUI) and N-channel meters.
TEST_CASE ("ConcertRecordSetup: checkbox rows, presets, pairs, validation and preflight")
{
    rrs::ConcertRecordSetup setup;
    setup.concert = "RAW Fest 2026";

    SUBCASE ("the device inputs become rows, all selected by default")
    {
        setup.configureForDevice (18);
        REQUIRE (setup.rows.size() == 18);
        CHECK (setup.getSelectedCount() == 18);
        CHECK (setup.rows[0].hardwareInput == 1);
        CHECK (setup.rows[17].hardwareInput == 18);
        CHECK (setup.rows[0].role == "kick");        // band-18 preset matches 18 inputs
    }

    SUBCASE ("a preset names its rows, selects exactly them and auto-pairs *_l/*_r")
    {
        setup.configureForDevice (18);
        setup.applyPreset ("band-18");

        CHECK (setup.getSelectedCount() == 18);
        CHECK (setup.rows[16].role == "room_l");
        CHECK (setup.rows[17].role == "room_r");
        CHECK (setup.isPaired (16));                 // room_l + room_r
        CHECK_FALSE (setup.isPaired (0));

        const auto preview = setup.preview();
        INFO (preview.error);
        REQUIRE (preview.isValid());
        CHECK (preview.fileNames[0] == "01_kick.wav");
        CHECK (preview.fileNames[17] == "18_room_r.wav");
    }

    SUBCASE ("a sparse selection keeps the hardware map and numbers 1..N")
    {
        setup.configureForDevice (18);
        setup.selectAll (false);

        for (int index : { 0, 1, 8, 9 })
            setup.rows[(size_t) index].enabled = true;

        setup.prunePairs();

        const auto preview = setup.preview();
        INFO (preview.error);
        REQUIRE (preview.isValid());
        REQUIRE (preview.fileNames.size() == 4);
        CHECK (preview.fileNames[0] == "01_kick.wav");     // input 1
        CHECK (preview.fileNames[1] == "02_snare.wav");    // input 2
        CHECK (preview.fileNames[2] == "03_keys.wav");     // input 9
        CHECK (preview.fileNames[3] == "04_vox1.wav");     // input 10

        const auto request = setup.makeRequest (juce::File ("/tmp"), true);
        REQUIRE (request.inputs.size() == 4);
        CHECK (request.inputs[2] == 9);
        CHECK (request.inputs[3] == 10);
        CHECK (request.roles[2] == "keys");
    }

    SUBCASE ("all / none / invert and pair pruning")
    {
        setup.configureForDevice (4);
        setup.rows[0].role = "a";
        setup.rows[1].role = "b";
        setup.rows[2].role = "c";
        setup.rows[3].role = "d";
        setup.setPaired (0, true);
        CHECK (setup.isPaired (0));

        setup.selectAll (false);
        CHECK (setup.getSelectedCount() == 0);
        CHECK_FALSE (setup.isPaired (0));            // pair dropped with the selection

        setup.invertSelection();
        CHECK (setup.getSelectedCount() == 4);

        setup.setPaired (1, true);
        CHECK (setup.isPaired (1));
        setup.setPaired (2, true);                    // clears the neighbouring pair
        CHECK_FALSE (setup.isPaired (1));
        CHECK (setup.isPaired (2));
    }

    SUBCASE ("duplicates, an empty role and no selection are fatal with the row index")
    {
        setup.configureForDevice (4);
        setup.rows[0].role = "kick";
        setup.rows[1].role = "KICK";

        auto preview = setup.preview();
        CHECK_FALSE (preview.isValid());
        CHECK (preview.error.contains ("Duplicate"));
        REQUIRE (preview.duplicateRows.size() == 4);
        CHECK (preview.duplicateRows[1]);

        setup.rows[1].role = "snare";
        setup.rows[2].role = "";
        preview = setup.preview();
        CHECK_FALSE (preview.isValid());
        CHECK (preview.errorRow == 2);

        setup.rows[2].role = "hat";
        CHECK (setup.preview().isValid());

        setup.selectAll (false);
        preview = setup.preview();
        CHECK_FALSE (preview.isValid());
        CHECK (preview.error.contains ("at least one"));
    }

    SUBCASE ("settings round-trip keeps the selection, roles and pairs")
    {
        setup.configureForDevice (18);
        setup.applyPreset ("band-18");
        setup.rows[3].enabled = false;

        rrs::ConcertRecordSetup restored;
        juce::String error;
        INFO (error);
        REQUIRE (rrs::ConcertRecordSetup::fromVar (setup.toVar(), restored, error));

        REQUIRE (restored.rows.size() == 18);
        CHECK (restored.getSelectedCount() == 17);
        CHECK (restored.rows[16].role == "room_l");
        CHECK (restored.isPaired (16));
        CHECK_FALSE (restored.rows[3].enabled);
        CHECK (restored.concert == setup.concert);
    }

    SUBCASE ("the disk preflight uses the duration limit (or the 15 min reservation)")
    {
        setup.configureForDevice (2);
        setup.rows[0].role = "r01";
        setup.rows[1].role = "r02";
        setup.durationMinutes = 60.0;

        const auto needed = rrs::ConcertSessionPlan::bytesForSeconds (2, 3600.0);
        auto space = setup.space (needed * 4);
        CHECK (space.fits);
        CHECK (space.neededBytes == needed);
        CHECK (space.reserveBytes >= rrs::ConcertSessionPlan::minimumReserveBytes);

        space = setup.space (needed);
        CHECK_FALSE (space.fits);
        CHECK (space.message.contains ("Not enough free disk space"));

        setup.durationMinutes = 0.0;
        CHECK (setup.space (juce::int64 (1) << 40).neededBytes
               == rrs::ConcertSessionPlan::bytesForSeconds (2, 900.0));
    }

    SUBCASE ("default roles follow the interface channel count")
    {
        CHECK (rrs::ConcertRecordSetup::defaultRolesForChannelCount (2)
               == juce::StringArray { "board_l", "board_r" });
        CHECK (rrs::ConcertRecordSetup::defaultRolesForChannelCount (8).size() == 8);
        CHECK (rrs::ConcertRecordSetup::defaultRolesForChannelCount (18).size() == 18);

        const auto generic = rrs::ConcertRecordSetup::defaultRolesForChannelCount (5);
        REQUIRE (generic.size() == 5);
        CHECK (generic[0] == "mic_1");
        CHECK (generic[4] == "mic_5");
    }

    SUBCASE ("remaining time formatting")
    {
        CHECK (rrs::ConcertRecordSetup::formatRemaining (0.0, 10.0).isEmpty());
        CHECK (rrs::ConcertRecordSetup::formatRemaining (1.0, 0.0) == "01:00");
        CHECK (rrs::ConcertRecordSetup::formatRemaining (1.0, 30.0) == "00:30");
        CHECK (rrs::ConcertRecordSetup::formatRemaining (1.0, 90.0) == "00:00");
    }
}

TEST_CASE ("InputLevels keeps one peak/RMS slot per channel (up to 32)")
{
    rrs::InputLevels levels;
    levels.reset();

    const float mono[] = { 0.5f, -0.5f, 0.5f, -0.5f };
    const float* monoPointers[] = { mono };

    levels.push (0, monoPointers, 1, 4);
    levels.push (3, monoPointers, 1, 4);

    CHECK (levels.peekPeak (0) == doctest::Approx (0.5f));
    CHECK (levels.peekPeak (3) == doctest::Approx (0.5f));
    CHECK (levels.peekPeak (1) == doctest::Approx (0.0f));
    CHECK (levels.peekRms (0) == doctest::Approx (0.5f));

    // Out-of-range slots are ignored, never a crash.
    levels.push (32, monoPointers, 1, 4);
    levels.push (-1, monoPointers, 1, 4);
    CHECK (levels.peekPeak (32) == doctest::Approx (0.0f));

    // A stereo buffer collapses to the loudest channel for the slot.
    const float left[]  = { 0.1f, 0.1f };
    const float right[] = { 0.9f, 0.9f };
    const float* stereoPointers[] = { left, right };
    levels.push (5, stereoPointers, 2, 2);
    CHECK (levels.peekPeak (5) == doctest::Approx (0.9f));

    // A strided source (JUCE AudioBuffer layout) is honoured.
    const float interleaved[] = { 0.2f, 0.8f, 0.2f, 0.8f };   // L,R,L,R
    const float* stridePointers[] = { interleaved };
    const int strides[] = { 2 };
    levels.push (6, stridePointers, strides, 1, 2);
    CHECK (levels.peekPeak (6) == doctest::Approx (0.2f));

    // Reset clears every slot.
    levels.reset();
    CHECK (levels.peekPeak (0) == doctest::Approx (0.0f));
    CHECK (levels.peekPeak (6) == doctest::Approx (0.0f));
}

TEST_CASE ("clip move keeps its length and may go past the session end (DAW behaviour)")
{
    using rrs::clipsnap::moveRange;
    using rrs::clipsnap::timelineLengthAfterMove;

    // Moving right keeps the length exactly.
    auto moved = moveRange (10.0, 30.0, 5.0);
    CHECK (moved.start == doctest::Approx (15.0));
    CHECK (moved.length() == doctest::Approx (30.0));

    // Moving left keeps the length too.
    moved = moveRange (20.0, 10.0, -7.0);
    CHECK (moved.start == doctest::Approx (13.0));
    CHECK (moved.length() == doctest::Approx (10.0));

    // The clip cannot start before 0.
    moved = moveRange (2.0, 8.0, -5.0);
    CHECK (moved.start == doctest::Approx (0.0));
    CHECK (moved.length() == doctest::Approx (8.0));

    // Past the current end is ALLOWED (a full-length clip must be movable): the
    // model never shrinks and never clamps on the right.
    moved = moveRange (50.0, 20.0, 100.0);
    CHECK (moved.start == doctest::Approx (150.0));
    CHECK (moved.length() == doctest::Approx (20.0));

    // The timeline grows to the clip's new end (and never shrinks).
    CHECK (timelineLengthAfterMove (60.0, moved.end) == doctest::Approx (170.0));
    CHECK (timelineLengthAfterMove (200.0, 170.0) == doctest::Approx (200.0));
    CHECK (timelineLengthAfterMove (0.0, 12.5) == doctest::Approx (12.5));
}

TEST_CASE ("a clip drag pans the window and never changes the zoom (R2-A3d)")
{
    using rrs::timeline_view::Window;
    using rrs::timeline_view::panToKeepVisible;

    const Window base { 0.0, 60.0 };     // 60 s fitted across the viewport

    // The dragged clip's end is still inside: nothing moves, span untouched.
    auto window = panToKeepVisible (base, base.spanSeconds, 40.0, 1.0);
    CHECK (window.originSeconds == doctest::Approx (0.0));
    CHECK (window.spanSeconds == doctest::Approx (60.0));

    // Pushed past the right edge: the window PANS (origin moves) but the span
    // (the zoom) is EXACTLY the same — the arrangement must not re-scale.
    window = panToKeepVisible (base, base.spanSeconds, 90.0, 1.0);
    CHECK (window.spanSeconds == doctest::Approx (60.0));
    CHECK (window.originSeconds == doctest::Approx (31.0));   // 91 - 60

    // Even if the timeline length grows during the drag, the frozen span wins.
    const Window grown { 0.0, 200.0 };
    window = panToKeepVisible (grown, 60.0, 90.0, 1.0);
    CHECK (window.spanSeconds == doctest::Approx (60.0));
    CHECK (window.originSeconds == doctest::Approx (31.0));

    // seconds-per-pixel is a pure function of the span: unchanged by the pan.
    const auto areaWidth = 600.0;
    CHECK ((60.0 / areaWidth) == doctest::Approx (window.spanSeconds / areaWidth));
}

TEST_CASE ("the meter panel source never changes the panel width (R2-A3b)")
{
    using rrs::meterpanel::Source;
    using rrs::meterpanel::decide;
    using rrs::meterpanel::widthFor;

    // Recording or monitoring -> the live inputs, whatever else is happening.
    CHECK (decide (true, false, false, 0.0f, 0.0f) == Source::input);
    CHECK (decide (false, true, false, 0.0f, 0.5f) == Source::input);
    CHECK (decide (true, true, true, 0.0f, 0.5f) == Source::input);

    // Playback -> the master bus.
    CHECK (decide (false, false, true, 0.5f, 0.0f) == Source::master);
    CHECK (decide (false, false, true, 0.0f, 0.0f) == Source::master);

    // Idle: the panel stays visible (no auto-collapse), inputs by default.
    CHECK (decide (false, false, false, 0.0f, 0.0f) == Source::input);
    CHECK (decide (false, false, false, 0.2f, 0.0f) == Source::input);
    // A decaying master tail while idle still shows master.
    CHECK (decide (false, false, false, 0.0f, 0.2f) == Source::master);

    // Width depends ONLY on the user's collapse state, never on the source.
    CHECK (widthFor (false) == 180);
    CHECK (widthFor (true) == 22);
}

TEST_CASE ("IN meter bars map hardware inputs 14/15/16 to slots 13/14/15")
{
    using rrs::meterpanel::inputSlotsForHardware;

    // The old panel read slots 0/1 only; a signal on 14/15/16 was invisible.
    const auto slots = inputSlotsForHardware ({ 14, 15, 16 }, 32);
    REQUIRE (slots.size() == 3);
    CHECK (slots[0] == 13);
    CHECK (slots[1] == 14);
    CHECK (slots[2] == 15);

    // Out-of-range hardware inputs are dropped; 1-based -> 0-based.
    const auto mixed = inputSlotsForHardware ({ 1, 0, 33, 2 }, 32);
    REQUIRE (mixed.size() == 2);
    CHECK (mixed[0] == 0);
    CHECK (mixed[1] == 1);
}

//==============================================================================
// Epic 8 phase 3b: active input channels -> stable L/R pairs. Pure model tests
// (no device, no GUI).
namespace
{
    rrs::InputTrackModel makeEnabledModel (std::initializer_list<int> hardwareInputs)
    {
        rrs::InputTrackModel model;
        std::vector<rrs::InputSource> sources;

        for (int hardwareInput : hardwareInputs)
        {
            rrs::InputSource source;
            source.hardwareInput = hardwareInput;
            source.enabled = true;
            source.role = "mic_" + juce::String (hardwareInput);
            sources.push_back (source);
        }

        model.setInputs (sources);
        return model;
    }

    /** The active hardware channels in display order (L then R per stereo pair,
        the single channel per mono pair). */
    std::vector<int> shownHardwareInputs (const std::vector<rrs::input_meters::Pair>& pairs)
    {
        std::vector<int> shown;

        for (const auto& pair : pairs)
        {
            shown.push_back (pair.left.hardwareInput);

            if (pair.stereo)
                shown.push_back (pair.right.hardwareInput);
        }

        return shown;
    }
}

TEST_CASE ("input meters: only active channels are shown")
{
    using namespace rrs::input_meters;

    auto model = makeEnabledModel ({ 1, 2, 3, 4, 5, 6, 7, 8 });
    REQUIRE (model.addTrack (1) > 0);
    REQUIRE (model.addTrack (2) > 0);
    REQUIRE (model.addTrack (4) > 0);

    // In use = bound to a track (1, 2, 4). Inactive channels (3, 5, 6, 7, 8)
    // are hidden completely — no strips for them.
    const auto pairs = buildInputMeterPairs (model, 8);
    CHECK (shownHardwareInputs (pairs) == std::vector<int> { 1, 2, 4 });
    REQUIRE (pairs.size() == 2);
    CHECK (pairs[0].id == 0);
    CHECK (pairs[0].stereo);
    CHECK (pairs[1].id == 1);
    CHECK_FALSE (pairs[1].stereo);
    CHECK (pairs[1].left.hardwareInput == 4);
    CHECK (pairs[1].left.slot == 3);

    // A channel the device does not expose is hidden too (device exposes 2 in).
    const auto narrow = buildInputMeterPairs (model, 2);
    CHECK (shownHardwareInputs (narrow) == std::vector<int> { 1, 2 });
    REQUIRE (narrow.size() == 1);
    CHECK (narrow[0].stereo);

    // Offline / output-only device (0 active input channels): nothing to show.
    CHECK (buildInputMeterPairs (model, 0).empty());
    CHECK (buildInputMeterPairs (model, -1).empty());

    // Armed inputs are in use even without a track binding.
    {
        auto armed = makeEnabledModel ({ 1, 2, 3, 4 });
        REQUIRE (armed.setInputArmed (3, true));
        CHECK (shownHardwareInputs (buildInputMeterPairs (armed, 4)) == std::vector<int> { 3 });
    }

    // Nothing assigned yet: enabled inputs are shown (setup metering fallback).
    {
        const auto setup = makeEnabledModel ({ 1, 2, 3, 4 });
        CHECK (shownHardwareInputs (buildInputMeterPairs (setup, 4))
               == std::vector<int> { 1, 2, 3, 4 });
        CHECK (shownHardwareInputs (buildInputMeterPairs (setup, 2))
               == std::vector<int> { 1, 2 });
    }

    // A disabled input is hidden even when a track still points at it.
    {
        auto disabled = makeEnabledModel ({ 1, 2 });
        REQUIRE (disabled.addTrack (1) > 0);
        REQUIRE (disabled.addTrack (2) > 0);
        REQUIRE (disabled.setInputEnabled (2, false));
        CHECK (shownHardwareInputs (buildInputMeterPairs (disabled, 2))
               == std::vector<int> { 1 });
    }
}

TEST_CASE ("input meters: channels form L/R pairs; lone channel is mono")
{
    using namespace rrs::input_meters;

    auto model = makeEnabledModel ({ 1, 2, 3, 4, 5 });

    for (int hardwareInput = 1; hardwareInput <= 5; ++hardwareInput)
        REQUIRE (model.addTrack (hardwareInput) > 0);

    const auto pairs = buildInputMeterPairs (model, 5);
    REQUIRE (pairs.size() == 3);

    // 1/2 and 3/4 are stereo L/R pairs: odd hardware -> L, next even -> R.
    CHECK (pairs[0].id == 0);
    CHECK (pairs[0].stereo);
    CHECK (pairs[0].channelCount() == 2);
    CHECK (pairs[0].left.hardwareInput == 1);
    CHECK (pairs[0].left.slot == 0);
    CHECK (pairs[0].left.role == "mic_1");
    CHECK (pairs[0].right.hardwareInput == 2);
    CHECK (pairs[0].right.slot == 1);
    CHECK (pairCaption (pairs[0]) == "1/2");

    CHECK (pairs[1].id == 1);
    CHECK (pairs[1].stereo);
    CHECK (pairs[1].left.hardwareInput == 3);
    CHECK (pairs[1].right.hardwareInput == 4);

    // The lone 5th channel is MONO: one bar, not half of a stereo pair.
    CHECK (pairs[2].id == 2);
    CHECK_FALSE (pairs[2].stereo);
    CHECK (pairs[2].channelCount() == 1);
    CHECK (pairs[2].left.hardwareInput == 5);
    CHECK (pairs[2].left.slot == 4);
    CHECK (pairs[2].right.hardwareInput == 0);
    CHECK (pairCaption (pairs[2]) == "5");

    // A lone even channel (its odd partner is inactive) is mono too.
    {
        auto lone = makeEnabledModel ({ 1, 2 });
        REQUIRE (lone.addTrack (2) > 0);
        const auto lonePairs = buildInputMeterPairs (lone, 2);
        REQUIRE (lonePairs.size() == 1);
        CHECK_FALSE (lonePairs[0].stereo);
        CHECK (lonePairs[0].channelCount() == 1);
        CHECK (lonePairs[0].left.hardwareInput == 2);
        CHECK (lonePairs[0].left.slot == 1);
        CHECK (pairCaption (lonePairs[0]) == "2");
    }

    // The owner's XR18 patch (14/15/16): 14 is the R of pair 6 (its 13 is
    // inactive) -> mono; 15/16 is a real hardware pair -> stereo.
    {
        auto xr = makeEnabledModel ({ 14, 15, 16 });
        REQUIRE (xr.addTrack (14) > 0);
        REQUIRE (xr.addTrack (15) > 0);
        REQUIRE (xr.addTrack (16) > 0);
        const auto xrPairs = buildInputMeterPairs (xr, 18);
        REQUIRE (xrPairs.size() == 2);
        CHECK (xrPairs[0].id == 6);
        CHECK_FALSE (xrPairs[0].stereo);
        CHECK (xrPairs[0].left.hardwareInput == 14);
        CHECK (xrPairs[0].left.slot == 13);
        CHECK (pairCaption (xrPairs[0]) == "14");
        CHECK (xrPairs[1].id == 7);
        CHECK (xrPairs[1].stereo);
        CHECK (xrPairs[1].left.hardwareInput == 15);
        CHECK (xrPairs[1].left.slot == 14);
        CHECK (xrPairs[1].right.hardwareInput == 16);
        CHECK (xrPairs[1].right.slot == 15);
        CHECK (pairCaption (xrPairs[1]) == "15/16");

        // Optional level attachment reads the hardware slot (`hardwareInput - 1`).
        rrs::InputLevels levels;
        levels.pushValue (13, 0.25f);
        levels.pushValue (14, 0.50f);
        levels.pushValue (15, 0.75f);
        const auto metered = buildInputMeterPairs (xr, 18, &levels);
        REQUIRE (metered.size() == 2);
        CHECK (metered[0].left.peak == doctest::Approx (0.25f));
        CHECK (metered[1].left.peak == doctest::Approx (0.50f));
        CHECK (metered[1].right.peak == doctest::Approx (0.75f));
        CHECK (metered[1].left.rms == doctest::Approx (0.50f));
    }
}

TEST_CASE ("input meters: inactive channels disappear without changing pairs")
{
    using namespace rrs::input_meters;

    auto model = makeEnabledModel ({ 1, 2, 3, 4 });

    for (int hardwareInput = 1; hardwareInput <= 4; ++hardwareInput)
        REQUIRE (model.addTrack (hardwareInput) > 0);

    const auto before = buildInputMeterPairs (model, 4);
    REQUIRE (before.size() == 2);
    CHECK (before[0].id == 0);
    CHECK (before[0].stereo);
    CHECK (before[1].id == 1);
    CHECK (before[1].stereo);
    const Pair pair34Before = before[1];

    // Channel 2 goes inactive: pair 0 becomes MONO (channel 1), pair 1 (3/4)
    // is byte-for-byte unchanged — no re-pairing of 1 with 3, no reordering.
    REQUIRE (model.setInputEnabled (2, false));
    const auto after2 = buildInputMeterPairs (model, 4);
    REQUIRE (after2.size() == 2);
    CHECK (after2[0].id == 0);
    CHECK_FALSE (after2[0].stereo);
    CHECK (after2[0].left.hardwareInput == 1);
    CHECK (after2[0].channelCount() == 1);
    CHECK (after2[1] == pair34Before);

    // Channel 1 goes inactive too: pair 0 disappears, pair 1 keeps its stable
    // id (1) and position; the list does not renumber the pairs.
    REQUIRE (model.setInputEnabled (1, false));
    const auto after1 = buildInputMeterPairs (model, 4);
    REQUIRE (after1.size() == 1);
    CHECK (after1[0].id == 1);
    CHECK (after1[0] == pair34Before);

    // Channel 4 goes inactive: pair 1 becomes mono channel 3 (same id).
    REQUIRE (model.setInputEnabled (4, false));
    const auto after4 = buildInputMeterPairs (model, 4);
    REQUIRE (after4.size() == 1);
    CHECK (after4[0].id == 1);
    CHECK_FALSE (after4[0].stereo);
    CHECK (after4[0].left.hardwareInput == 3);

    // Two active channels that are NOT a hardware pair (2 and 3) stay two
    // separate mono pairs — they are never paired across the hardware boundary.
    {
        auto split = makeEnabledModel ({ 1, 2, 3, 4 });
        REQUIRE (split.addTrack (2) > 0);
        REQUIRE (split.addTrack (3) > 0);
        const auto splitPairs = buildInputMeterPairs (split, 4);
        REQUIRE (splitPairs.size() == 2);
        CHECK (splitPairs[0].id == 0);
        CHECK_FALSE (splitPairs[0].stereo);
        CHECK (splitPairs[0].left.hardwareInput == 2);
        CHECK (splitPairs[1].id == 1);
        CHECK_FALSE (splitPairs[1].stereo);
        CHECK (splitPairs[1].left.hardwareInput == 3);
    }
}


//==============================================================================
// R2-A3e: the persisted audio device must win over whatever the engine opened.
TEST_CASE ("persisted audio device setup is parsed and preferred over the open device")
{
    using namespace rrs::device_setup;

    const juce::XmlElement* xml = nullptr;
    juce::XmlElement owned ("DEVICESETUP");
    owned.setAttribute ("deviceType", "CoreAudio");
    owned.setAttribute ("audioOutputDeviceName", "XR18");
    owned.setAttribute ("audioInputDeviceName", "XR18");
    owned.setAttribute ("audioDeviceRate", "48000.0");
    owned.setAttribute ("audioDeviceBufferSize", "512");

    const auto parsed = parse (&owned);
    CHECK (parsed.valid);
    CHECK (parsed.typeName == "CoreAudio");
    CHECK (parsed.inputName == "XR18");
    CHECK (parsed.outputName == "XR18");
    CHECK (parsed.sampleRate == doctest::Approx (48000.0));
    CHECK (parsed.bufferSize == 512);
    CHECK (rrs::device_setup::describe (parsed) == "XR18/XR18 @48000 / 512");

    // The measured macOS case: built-in devices are open, XR18 is persisted.
    CHECK (needsReopen (parsed, "Microphone MacBook Pro", "Speakers MacBook Pro"));
    CHECK (needsReopen (parsed, "XR18", "Speakers MacBook Pro"));
    CHECK_FALSE (needsReopen (parsed, "XR18", "XR18"));

    // Nothing persisted -> never force a reopen (first run uses the default).
    CHECK_FALSE (parse (nullptr).valid);
    CHECK_FALSE (parse (xml).valid);
    CHECK_FALSE (needsReopen (Persisted {}, "", ""));

    // Only one side persisted: that side alone can force the reopen.
    juce::XmlElement outputOnly ("DEVICESETUP");
    outputOnly.setAttribute ("audioOutputDeviceName", "XR18");
    const auto partial = parse (&outputOnly);
    CHECK (partial.valid);
    CHECK (partial.inputName.isEmpty());
    CHECK (needsReopen (partial, "anything", "Speakers"));
    CHECK_FALSE (needsReopen (partial, "anything", "XR18"));
}

//==============================================================================
// Epic 9 (R2b-1): Inputs / Tracks model — bindings, sharing, the recording gate.
TEST_CASE ("Inputs/Tracks model: concert preset, sharing and the one-armed-track-per-input gate")
{
    using rrs::InputTrackModel;
    using rrs::InputSource;
    using rrs::TrackBinding;

    SUBCASE ("the concert preset enables every input 1:1 with one track each")
    {
        const auto model = InputTrackModel::concertPreset (18);

        REQUIRE (model.getInputs().size() == 18);
        REQUIRE (model.getTracks().size() == 18);
        CHECK (model.getInputs()[0].hardwareInput == 1);
        CHECK (model.getInputs()[0].enabled);
        CHECK (model.getInputs()[0].role == "mic_1");
        CHECK (model.getTracks()[0].inputHardware == 1);
        CHECK (model.getTracks()[17].inputHardware == 18);
        CHECK (model.validate().ok);
    }

    SUBCASE ("roles from the concert plan are used when the counts match")
    {
        const juce::StringArray roles { "kick", "snare", "room_l", "room_r" };
        const auto model = InputTrackModel::concertPreset (4, roles);

        CHECK (model.getInputs()[0].role == "kick");
        CHECK (model.getInputs()[3].role == "room_r");
        CHECK (model.getTracks()[3].name == "room_r");
    }

    SUBCASE ("the concert preset keeps the REAL hardware channels of the manifest")
    {
        // Bug C: a cm session whose console channels are 1..8, 9, 10 and 14 (the
        // broadcast mic on input 14) used to be renumbered 1..11, so the channel plan
        // opened 11 channels and nothing ever reached input 14.
        const std::vector<int> hardware { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 14 };
        const juce::StringArray roles { "bd", "dro", "tom1", "tom2", "hat", "mic",
                                        "git", "bass", "aux_l", "aux_r", "efir_mic" };

        const auto model = InputTrackModel::concertPreset (hardware, roles);

        REQUIRE (model.getInputs().size() == 11);
        REQUIRE (model.getTracks().size() == 11);

        // Inputs keep the hardware numbers (the last one is 14, not 11)…
        CHECK (model.getInputs().back().hardwareInput == 14);
        CHECK (model.getInputs().back().role == "efir_mic");
        CHECK (model.findInput (11) == nullptr);

        // …and the track bound to `efir_mic` sits on input 14, so its 0-based track
        // mapping is channel index 13 (the engine's `firstChannel`).
        const auto* efir = model.findTrack (11);
        REQUIRE (efir != nullptr);
        CHECK (efir->name == "efir_mic");
        CHECK (efir->inputHardware == 14);
        CHECK (efir->inputHardware - 1 == 13);
        CHECK (model.validate().ok);

        // Channel plan: the width comes from the HIGHEST hardware channel, so this
        // session opens 14 channels on an 18-channel console (never 11).
        const auto needed = rrs::input_device::highestReferencedChannel (model);
        CHECK (needed == 14);
        CHECK (rrs::input_device::inputChannelsToOpen (18, needed) == 14);
        CHECK (rrs::input_device::inputChannelsToOpen (1, needed) == 1);   // 1-channel mic

        // An identity preset is unchanged by the explicit form (1:1 layout, the
        // band/board presets keep their numbering).
        std::vector<int> identity { 1, 2, 3, 4 };
        CHECK (InputTrackModel::concertPreset (identity, roles) == InputTrackModel::concertPreset (4, roles));
    }

    SUBCASE ("the studio default enables 1..2 inputs and one track")
    {
        const auto two = InputTrackModel::studioDefault (2);
        REQUIRE (two.getInputs().size() == 2);
        REQUIRE (two.getTracks().size() == 1);
        CHECK (two.getTracks()[0].inputHardware == 1);

        const auto none = InputTrackModel::studioDefault (0);
        CHECK (none.getInputs().empty());
        REQUIRE (none.getTracks().size() == 1);
        CHECK (none.getTracks()[0].inputHardware == 0);   // None
        CHECK_FALSE (none.validate().ok);                 // no enabled input
    }

    SUBCASE ("duplicate recording: two armed tracks on one input are VALID (owner request)")
    {
        auto model = InputTrackModel::studioDefault (2);
        const int second = model.addTrack (1, "Double");
        REQUIRE (second == 2);
        CHECK (model.validate().ok);                      // sharing is allowed

        CHECK (model.setTrackArmed (1, true));
        CHECK (model.setTrackArmed (2, true));

        // The owner records independent duplicate takes: this must stay valid.
        CHECK (model.validate().ok);
        CHECK (model.isDuplicateArmedInput (1));
        CHECK_FALSE (model.isDuplicateArmedInput (2));

        // The `dupe` marker is only about armed shares.
        model.setTrackArmed (2, false);
        CHECK_FALSE (model.isDuplicateArmedInput (1));
        CHECK (model.validate().ok);
    }

    SUBCASE ("arming needs an enabled input; disabling an input disarms its tracks")
    {
        auto model = InputTrackModel::studioDefault (2);
        CHECK (model.setTrackArmed (1, true));
        CHECK (model.validate().ok);
        CHECK (model.setInputEnabled (1, false));
        CHECK_FALSE (model.getTracks()[0].armed);
        CHECK_FALSE (model.validate().ok);                // track points at a disabled input

        // Selecting a disabled input is refused; the enabled one is fine.
        CHECK_FALSE (model.setTrackInput (1, 1));
        CHECK (model.setTrackInput (1, 2));
        CHECK (model.validate().ok);
    }

    SUBCASE ("an armed track without an input is rejected")
    {
        auto model = InputTrackModel::studioDefault (2);
        const int none = model.addTrack (0, "Playback");
        CHECK_FALSE (model.setTrackArmed (none, true));

        // A hand-edited document may still carry that state: validation reports it.
        auto var = model.toVar();
        if (auto* object = var.getDynamicObject())
            if (auto* list = object->getProperty (juce::Identifier ("tracks")).getArray())
                if (auto* entry = list->getReference (1).getDynamicObject())
                    entry->setProperty ("armed", true);

        rrs::InputTrackModel parsed;
        juce::String error;
        REQUIRE (parsed.fromVar (var, error));
        const auto validation = parsed.validate();
        CHECK_FALSE (validation.ok);
        CHECK (validation.error.contains ("no input"));
    }

    SUBCASE ("selectable inputs are None plus every physical device channel")
    {
        // Model-only caller (no device count): the highest modelled channel bounds the
        // list, so the old contract still holds for a 3-input preset.
        const auto model = InputTrackModel::concertPreset (3);
        const auto selectable = model.selectableInputsForTrack (1);

        REQUIRE (selectable.size() == 4);
        CHECK (selectable[0] == 0);
        CHECK (selectable[1] == 1);
        CHECK (selectable[3] == 3);

        // With the DEVICE count the whole 18-channel card is offered — including
        // channels the session has not enabled or even modelled (`Input ▾` must let the
        // owner retarget a track straight to IN 16).
        auto sparse = InputTrackModel::studioDefault (18);
        sparse.setInputs ({});
        const auto allChannels = sparse.selectableInputsForTrack (1, 18);
        REQUIRE (allChannels.size() == 19);               // None + 1..18
        CHECK (allChannels[0] == 0);
        CHECK (allChannels[1] == 1);
        CHECK (allChannels[18] == 18);

        auto disabledOnly = InputTrackModel::studioDefault (2);
        REQUIRE (disabledOnly.setInputEnabled (2, false));
        const auto offered = disabledOnly.selectableInputsForTrack (1, 4);
        REQUIRE (offered.size() == 5);                    // None + 1..4
        CHECK (offered[2] == 2);                          // disabled input still offered
        CHECK (offered[4] == 4);                          // never-modelled channel too
    }

    SUBCASE ("tracksUsingInputLabel names the tracks sharing a channel")
    {
        auto model = InputTrackModel::concertPreset (4);
        CHECK (model.tracksUsingInputLabel (3) == "TRK 3");

        const auto shared = model.addTrack (3, "guard");
        REQUIRE (shared == 5);
        CHECK (model.tracksUsingInputLabel (3) == "TRK 3, TRK 5");
        CHECK (model.tracksUsingInputLabel (0).isEmpty());

        // Removing the second track updates the label; duplicate takes stay legal.
        REQUIRE (model.removeTrack (shared));
        CHECK (model.tracksUsingInputLabel (3) == "TRK 3");
    }

    SUBCASE ("ensureInputEnabled adds or re-enables exactly the picked channel")
    {
        auto model = InputTrackModel::studioDefault (2);   // inputs 1/2 enabled

        const auto* created = model.ensureInputEnabled (9);
        REQUIRE (created != nullptr);
        CHECK (created->hardwareInput == 9);
        CHECK (created->enabled);
        CHECK (created->role == "mic_9");
        REQUIRE (model.findInput (9) != nullptr);
        CHECK (model.findInput (1) != nullptr);            // nothing invented for 1..8
        CHECK (model.findInput (8) == nullptr);

        REQUIRE (model.setInputEnabled (2, false));
        const auto* reEnabled = model.ensureInputEnabled (2);
        REQUIRE (reEnabled != nullptr);
        CHECK (reEnabled->enabled);

        // The list stays ordered by channel number (IN 01 … IN N).
        const auto& inputs = model.getInputs();
        REQUIRE (inputs.size() == 3);
        CHECK (inputs[0].hardwareInput == 1);
        CHECK (inputs[1].hardwareInput == 2);
        CHECK (inputs[2].hardwareInput == 9);

        CHECK (model.ensureInputEnabled (0) == nullptr);
    }

    SUBCASE ("manifest layout match tells a concert model from a stale/default one")
    {
        const std::vector<int> hardware { 1, 2, 3, 4, 5, 9, 10, 11, 12, 14 };
        const juce::StringArray roles { "bd", "dro", "tom1", "tom2", "tom3",
                                        "aux_l", "aux_r", "hat_l", "hat_r", "efir_mic" };

        const auto concert = InputTrackModel::concertPreset (hardware, roles);
        CHECK (concert.matchesChannelLayout (hardware));
        CHECK_FALSE (concert.matchesChannelLayout ({ 1, 2, 3 }));
        // A renamed track keeps the layout (the symbol compares channels only).
        auto renamed = concert;
        renamed.setTrackName (1, "kick renamed");
        CHECK (renamed.matchesChannelLayout (hardware));

        // The studio default seed and a foreign 2-input model never match.
        const auto studioDefault = InputTrackModel::studioDefault (2);
        CHECK_FALSE (studioDefault.matchesChannelLayout (hardware));

        InputTrackModel foreign;
        foreign.ensureInputEnabled (1);
        foreign.ensureInputEnabled (15);
        foreign.addTrack (1, "mic_1");
        foreign.addTrack (15, "Track 2");
        CHECK_FALSE (foreign.matchesChannelLayout (hardware));

        // tracks[] matching is not enough: the `inputs[]` list must carry the
        // manifest's device channels too (count + presence).
        auto missingInputs = concert;
        std::vector<rrs::InputSource> partialInputs (missingInputs.getInputs().begin(),
                                                     missingInputs.getInputs().begin() + 2);
        missingInputs.setInputs (partialInputs);
        CHECK_FALSE (missingInputs.matchesChannelLayout (hardware));

        // Legacy identity preset -> repair -> the repaired layout matches.
        auto legacy = InputTrackModel::concertPreset ((int) hardware.size(), roles);
        CHECK_FALSE (legacy.matchesChannelLayout (hardware));
        CHECK (legacy.repairLegacyConcertInputs (hardware));
        CHECK (legacy.matchesChannelLayout (hardware));

        // An empty manifest never matches.
        CHECK_FALSE (concert.matchesChannelLayout ({}));
    }

    SUBCASE ("JSON round-trip keeps inputs, bindings, arm, volume and pan")
    {
        auto model = InputTrackModel::concertPreset (4);
        model.setInputArmed (2, true);
        model.setTrackVolumeDb (3, -6.5f);
        model.setTrackPan (3, -0.4f);
        model.setTrackArmed (3, true);
        model.setTrackInput (4, 2);                       // share input 2

        rrs::InputTrackModel restored;
        juce::String error;
        INFO (error);
        REQUIRE (restored.fromVar (model.toVar(), error));
        CHECK (restored == model);

        // A track pointing at an input that was missing from the list KEEPS its
        // channel: the input is auto-created/enabled (the owner's saved sessions
        // lost every `inputHardware` because the old loader nulled it here).
        auto broken = model.toVar();

        if (auto* object = broken.getDynamicObject())
            if (auto* list = object->getProperty (juce::Identifier ("tracks")).getArray())
                if (auto* entry = list->getReference (0).getDynamicObject())
                    entry->setProperty ("input", 31);

        rrs::InputTrackModel fixed;
        REQUIRE (fixed.fromVar (broken, error));
        CHECK (fixed.getTracks()[0].inputHardware == 31);
        REQUIRE (fixed.findInput (31) != nullptr);
        CHECK (fixed.findInput (31)->enabled);

        // A parse failure (no object at all) is an error.
        CHECK_FALSE (rrs::InputTrackModel {}.fromVar (juce::var(), error));

        // An EMPTY model (`{}` / empty arrays) is VALID: it is what removing every
        // track persists, and rejecting it resurrected the deleted tracks on reopen.
        {
            rrs::InputTrackModel empty;
            juce::String emptyError;

            auto emptyVar = juce::var (new juce::DynamicObject());
            emptyVar.getDynamicObject()->setProperty ("version", 1);
            emptyVar.getDynamicObject()->setProperty ("inputs", juce::Array<juce::var>());
            emptyVar.getDynamicObject()->setProperty ("tracks", juce::Array<juce::var>());

            CHECK (empty.fromVar (emptyVar, emptyError));
            CHECK (empty.isEmpty());
            CHECK (emptyError.isEmpty());
        }
    }
}

TEST_CASE ("Inputs/Tracks panel layout keeps a readable minimum and scrolls instead of squeezing")
{
    using namespace rrs::inputpanel;

    // Wide window: the two lists share the width, no horizontal scrolling.
    auto wide = layoutColumns (1000);
    CHECK_FALSE (wide.horizontalScroll);
    CHECK (wide.leftWidth >= minColumnWidth);
    CHECK (wide.rightWidth >= minColumnWidth);
    CHECK (wide.leftWidth + wide.gap + wide.rightWidth <= 1000);

    // Narrow window: both lists keep the minimum and the panel scrolls sideways
    // (the owner's complaint was rows shrinking below readability).
    auto narrow = layoutColumns (2 * minColumnWidth - 40);
    CHECK (narrow.horizontalScroll);
    CHECK (narrow.leftWidth == minColumnWidth);
    CHECK (narrow.rightWidth == minColumnWidth);

    // Exactly the minimum fits without a scrollbar.
    auto exact = layoutColumns (minColumnWidth * 2 + columnGap);
    CHECK_FALSE (exact.horizontalScroll);
    CHECK (exact.leftWidth == minColumnWidth);
    CHECK (exact.rightWidth == minColumnWidth);

    // Content width never goes below the minimum.
    CHECK (contentWidth (100, minColumnWidth) == minColumnWidth);
    CHECK (contentWidth (800, minColumnWidth) == 800);
    CHECK (contentWidth (0, minColumnWidth) == minColumnWidth);
}

TEST_CASE ("Inputs/Tracks row reserves an explicit meter column after Arm")
{
    using namespace rrs::inputpanel;

    const int roleWidth = 110;
    const int required = inputRowMinWidth (roleWidth);

    // The row is given exactly its required width: the meter keeps its full 90 px
    // and sits AFTER Arm (no overlap). The old code made it the leftover, ~0 px.
    const juce::Rectangle<int> row { 0, 0, required, 30 };
    const auto columns = layoutInputRow (row, roleWidth);

    CHECK_FALSE (columns.needsScroll);
    CHECK (columns.meter.getWidth() == rowMeterWidth);
    CHECK (columns.meter.getWidth() >= 60);
    CHECK (columns.meter.getX() >= columns.arm.getRight());
    CHECK (columns.arm.getRight() <= columns.meter.getX());
    CHECK (columns.number.getWidth() == rowNumberWidth);
    CHECK (columns.role.getWidth() == roleWidth);
    // The read-only `IN 02` cell (5 mono glyphs + padding) lives on line 2.
    CHECK (rowHardwareWidth >= 5 * 8);

    // A narrower row is flagged: the panel gives the row at least `requiredWidth`
    // and enables the horizontal scrollbar instead of drawing a 0-width meter.
    const juce::Rectangle<int> narrow { 0, 0, required - 100, 30 };
    const auto squeezed = layoutInputRow (narrow, roleWidth);
    CHECK (squeezed.needsScroll);
    CHECK (squeezed.requiredWidth == required);

    // The minimum width includes the full meter column.
    CHECK (required >= rowMeterWidth + 60);

    // R4b / S1: the SECOND line (routing lists) fits the same minimum width and does
    // not overlap the first one.
    const juce::Rectangle<int> twoLines { 0, 0, required, inputRowLineHeight * 2 };
    const auto full = layoutInputRow (twoLines, roleWidth);

    CHECK (full.requiredHeight == inputRowLineHeight * 2);
    CHECK (full.rec.getWidth() == rowRecWidth);
    // The input row shows its PHYSICAL channel read-only; the `-> Track` selector is
    // gone (the link is chosen on the track row), so the columns are one less.
    CHECK (full.hardware.getWidth() == rowHardwareWidth);
    CHECK (full.mon.getWidth() == rowMonWidth);
    CHECK (full.monLevel.getWidth() == rowMonLevelWidth);
    CHECK (full.badge.getWidth() == rowBadgeWidth);

    CHECK (full.rec.getY() >= full.number.getBottom());     // line 2 sits below line 1
    CHECK (full.hardware.getX() >= full.rec.getRight());
    CHECK (full.mon.getX() >= full.hardware.getRight());
    CHECK (full.monLevel.getX() >= full.mon.getRight());
    CHECK (full.badge.getX() >= full.monLevel.getRight());
    CHECK (full.badge.getRight() <= full.requiredWidth);    // nothing spills past the row

    // Compact and pinned: two 20 px lines = exactly 40 px per row. The scrolling budget
    // ("at the panel's 280 px ~5 rows instead of 4") lives in `InputTrackLayout.h` next
    // to the constants; this test pins only the row height, so the two cannot disagree.
    CHECK (inputRowLineHeight * 2 == 40);

    // A single-line row still lays out line 1 (old callers) with an empty line 2.
    const auto oneLine = layoutInputRow ({ 0, 0, required, inputRowLineHeight }, roleWidth);
    CHECK (oneLine.rec.isEmpty());
    CHECK (oneLine.number.getWidth() == rowNumberWidth);
}

TEST_CASE ("Inputs/Tracks bottom-panel height: expanded rules and collapsed header strip")
{
    using namespace rrs::inputpanel;

    CHECK (collapsedPanelHeight == 30);

    // Collapsed: only the compact header strip, in concert and studio mode alike.
    CHECK (inputsPanelHeight (true, 280, 400, true) == collapsedPanelHeight);
    CHECK (inputsPanelHeight (true, 280, 60, true) == collapsedPanelHeight);
    CHECK (inputsPanelHeight (true, 280, 400, false) == collapsedPanelHeight);

    // Concert expanded: min(preferred, max(80, bottom/2)).
    CHECK (inputsPanelHeight (false, 280, 400, true) == 200);
    CHECK (inputsPanelHeight (false, 280, 100, true) == 80);
    CHECK (inputsPanelHeight (false, 280, 800, true) == 280);

    // Studio expanded: min(preferred, max(80, bottom-120)).
    CHECK (inputsPanelHeight (false, 280, 400, false) == 280);
    CHECK (inputsPanelHeight (false, 280, 300, false) == 180);
    CHECK (inputsPanelHeight (false, 280, 150, false) == 80);
}

TEST_CASE ("concert finalize: the startup window split and the track-name charset")
{
    using Signals = rrs::ConcertRecorder::FinalizeSignals;

    auto finalise = [] (const Signals& signals)
    {
        juce::String reason;
        const auto status = rrs::ConcertRecorder::classifyForFinalize (signals, reason);
        return std::make_tuple (status, reason,
                                rrs::ConcertRecorder::degradedCauseForSignals (signals));
    };

    // D6: the split itself, on the boundary. Window = 5.0 s = 240 000 frames.
    {
        std::vector<rrs::ConcertRecorder::Gap> gaps;
        gaps.push_back ({ 0, 24000 });            // 0.5 s in, entirely inside
        gaps.push_back ({ 100000, 48000 });       // 2.08-3.08 s, inside
        gaps.push_back ({ 230000, 30000 });       // 4.79-5.42 s: STARTS inside, ENDS outside

        juce::int64 startFrames = 0;
        juce::int64 lateFrames = 0;
        rrs::ConcertRecorder::splitGapsByWindow (gaps, 48000, startFrames, lateFrames);

        CHECK (startFrames == 24000 + 48000);
        CHECK (lateFrames == 30000);
    }

    // A gap after the window counts as late.
    {
        std::vector<rrs::ConcertRecorder::Gap> gaps;
        gaps.push_back ({ 48000 * 30, 48000 * 2 });
        juce::int64 startFrames = 0;
        juce::int64 lateFrames = 0;
        rrs::ConcertRecorder::splitGapsByWindow (gaps, 48000, startFrames, lateFrames);
        CHECK (startFrames == 0);
        CHECK (lateFrames == 48000 * 2);
    }

    // D2: an interruption AFTER the window with NO measurable gap (the restarted segment
    // wrote no frame, so no `take.gap` exists) is still lost audio.
    {
        Signals signals;
        signals.maxFrames = 48000 * 60;
        signals.interrupted = true;
        signals.interruptedAfterWindow = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "degraded");
        CHECK (reason == "channel-error");
        CHECK (cause == "interrupted");
    }

    // ... while an interruption inside the window stays a startup note.
    {
        Signals signals;
        signals.maxFrames = 48000 * 60;
        signals.interrupted = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "completed");
        CHECK (reason.isEmpty());
        CHECK (cause == "take-restart");
    }

    // D8/D9: the track-name charset. The characters `createLegalFileName` would rewrite are
    // refused, and ALL control characters are dropped (not just CR/LF/TAB).
    using namespace rrs::rename;

    CHECK_FALSE (checkTrackName ("a/b", {}).ok);
    CHECK_FALSE (checkTrackName ("a:b", {}).ok);
    CHECK_FALSE (checkTrackName ("a*b", {}).ok);
    CHECK_FALSE (checkTrackName ("a?b", {}).ok);
    CHECK_FALSE (checkTrackName ("a\"b", {}).ok);
    CHECK_FALSE (checkTrackName ("a<b>c", {}).ok);
    CHECK_FALSE (checkTrackName ("a|b", {}).ok);
    CHECK (checkTrackName ("a/b", {}).error.contains ("\""));   // quotes the set

    CHECK (checkTrackName ("Kick\u0001Drum", {}).value == "KickDrum");
    CHECK (checkTrackName ("A\u007fB", {}).value == "AB");
    CHECK (checkTrackName ("Room  L", {}).value == "Room L");
}

TEST_CASE ("concert finalize: the reason names the REAL cause, no false device-lost")
{
    using Signals = rrs::ConcertRecorder::FinalizeSignals;

    auto finalise = [] (const Signals& signals)
    {
        juce::String reason;
        const auto status = rrs::ConcertRecorder::classifyForFinalize (signals, reason);
        return std::make_tuple (status, reason,
                                rrs::ConcertRecorder::degradedCauseForSignals (signals));
    };

    // A clean take.
    {
        Signals signals;
        signals.maxFrames = 48000 * 120;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "completed");
        CHECK (reason.isEmpty());
        CHECK (cause.isEmpty());
    }

    // A restart that lost NOTHING is completed (equal files, no gap): a studio note only.
    {
        Signals signals;
        signals.maxFrames = 48000 * 120;
        signals.restarts = 1;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "completed");
        CHECK (reason.isEmpty());
        CHECK (cause == "take-restart");
    }

    // A REAL device loss is the only `device-lost`.
    {
        Signals signals;
        signals.maxFrames = 48000 * 120;
        signals.deviceLost = true;
        signals.interrupted = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "degraded");
        CHECK (reason == "device-lost");
        CHECK (cause == "device-lost");
    }

    // OWNER REPORT 2026-12-11 (XR18): the engine rebuilds its device list ~0.9 s into every
    // take; the restart path recovers it and loses ~1.8 s at the very START. The files are
    // intact and equal-length, so this is NOT a degradation — the loss is a note.
    {
        Signals signals;
        signals.maxFrames = 48000 * 120;
        signals.interrupted = true;
        signals.gapFrames = 87984;        // the measured 1.833 s of the owner's report
        signals.startGapFrames = 87984;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "completed");
        CHECK (reason.isEmpty());
        CHECK (cause == "start-gap");
    }

    // The same restart AFTER the startup window: audio lost in the middle of the set is a
    // real degradation (the boundary is `startGapWindowSeconds`).
    {
        Signals signals;
        signals.maxFrames = 48000 * 180;  // a 3-minute take
        signals.interrupted = true;
        signals.gapFrames = 48000 * 2;
        signals.lateGapFrames = 48000 * 2;       // a 2 s hole after the start
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "degraded");
        CHECK (reason == "channel-error");
        CHECK (cause == "interrupted");
    }

    // M2: an xrun is TELEMETRY, not a degradation. The count comes from the wall clock
    // (`expected - written`), so a stalled message thread also produces one while the audio
    // is intact — degrading the take would force `cm import --accept-degraded` for nothing.
    {
        Signals signals;
        signals.maxFrames = 48000 * 120;
        signals.xruns = 2;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "completed");
        CHECK (reason.isEmpty());
        CHECK (cause.isEmpty());
    }

    // A take file the engine discarded at the START with nothing lost (the twin kept every
    // frame): completed, only a studio-side note.
    {
        Signals signals;
        signals.maxFrames = 48000 * 120;
        signals.interrupted = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "completed");
        CHECK (reason.isEmpty());
        CHECK (cause == "take-restart");
    }

    // A channel with no audio, and unequal lengths.
    {
        Signals signals;
        signals.maxFrames = 48000 * 120;
        signals.anyChannelMissing = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "degraded");
        CHECK (reason == "channel-error");
        CHECK (cause == "channel-error");

        Signals unequal;
        unequal.maxFrames = 48000 * 120;
        unequal.lengthsDiffer = true;
        CHECK (std::get<0> (finalise (unequal)) == "degraded");
        CHECK (std::get<1> (finalise (unequal)) == "channel-error");
    }

    // A take that started but produced no audio is `failed`.
    {
        Signals signals;
        signals.takeStarted = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "failed");
        CHECK (reason == "channel-error");
        CHECK (cause == "channel-error");
    }

    // A prepared session whose take never started is `planned` (FR-CAP-28 Open,
    // cm DATA-04): no failure, no degraded reason.
    {
        Signals signals;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "planned");
        CHECK (reason.isEmpty());
        CHECK (cause.isEmpty());
    }

    // A real device loss while a PREPARED session waits (take never started) is
    // NOT a failed take: closing it stays `planned` (Session also skips the
    // device-lost finalize until the take really started).
    {
        Signals signals;
        signals.deviceLost = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "planned");
        CHECK (reason.isEmpty());
        CHECK (cause.isEmpty());
    }

    // ...but a take that DID start (takeStarted) and lost the device with frames
    // stays degraded / device-lost (the active-take contract, FR-CAP-20).
    {
        Signals signals;
        signals.takeStarted = true;
        signals.maxFrames = 48000 * 10;
        signals.deviceLost = true;
        signals.interrupted = true;
        const auto [status, reason, cause] = finalise (signals);
        CHECK (status == "degraded");
        CHECK (reason == "device-lost");
        CHECK (cause == "device-lost");
    }
}

TEST_CASE ("fader drag/wheel: 0.1 dB wheel step, trackpad accumulation, fine drag")
{
    using namespace rrs::faderdrag;
    using rrs::fader::level;
    using rrs::fader::inputTrim;

    SUBCASE ("one notched wheel click = one 0.1 dB step on every platform")
    {
        for (const float rawNotch : { 0.039f, 0.234f, 0.195f, 1.0f })
        {
            WheelAccumulator up;
            CHECK (up.takeSteps (rawNotch, false) == 1);
            CHECK (up.takeSteps (-rawNotch, false) == -1);
            CHECK (up.accumulated == doctest::Approx (0.0f));
        }

        // Applying the steps: 0.1 dB per notch, quantized.
        CHECK (applyWheelDb (level, 0.0f, 1) == doctest::Approx (0.1f).epsilon (1.0e-4f));
        CHECK (applyWheelDb (level, 0.0f, -1) == doctest::Approx (-0.1f).epsilon (1.0e-4f));
        CHECK (applyWheelDb (level, -3.4f, 3) == doctest::Approx (-3.1f).epsilon (1.0e-4f));
        CHECK (applyWheelDb (level, -3.4f, 0) == doctest::Approx (-3.4f));
    }

    SUBCASE ("smooth trackpad deltas accumulate without losing fine motion")
    {
        WheelAccumulator acc;
        int steps = 0;
        const float perEvent = 0.01f;   // small smooth delta (raw)

        // 12 events * 0.01 * 8 = 0.96 < 1.0: no step yet, remainder preserved.
        for (int i = 0; i < 12; ++i)
            steps += acc.takeSteps (perEvent, true);

        CHECK (steps == 0);
        CHECK (acc.accumulated == doctest::Approx (0.96f).epsilon (1.0e-4f));

        // The 13th event pushes it over the threshold: exactly ONE 0.1 dB step,
        // and the remainder (0.04) stays for the next events.
        steps += acc.takeSteps (perEvent, true);
        CHECK (steps == 1);
        CHECK (acc.accumulated == doctest::Approx (0.04f).epsilon (1.0e-4f));

        // Reversing direction cancels the remainder instead of leaving drift.
        CHECK (acc.takeSteps (-0.01f, true) == 0);
        CHECK (acc.accumulated == doctest::Approx (-0.04f).epsilon (1.0e-4f));

        // Reset drops a mid-gesture remainder.
        acc.reset();
        CHECK (acc.accumulated == doctest::Approx (0.0f));

        // A zero delta never produces steps.
        CHECK (acc.takeSteps (0.0f, true) == 0);
        CHECK (acc.takeSteps (0.0f, false) == 0);
    }

    SUBCASE ("switching trackpad <-> notched wheel drops the stale remainder")
    {
        // A negative trackpad remainder (-0.96) must not swallow the first real
        // wheel notch (+1 step) when the input device changes.
        WheelAccumulator acc;
        for (int i = 0; i < 12; ++i)
            CHECK (acc.takeSteps (-0.01f, true) == 0);
        CHECK (acc.accumulated == doctest::Approx (-0.96f).epsilon (1.0e-4f));

        CHECK (acc.takeSteps (0.039f, false) == 1);
        CHECK (acc.accumulated == doctest::Approx (0.0f));

        // Positive trackpad remainder, then a negative notch: also not swallowed.
        WheelAccumulator other;
        for (int i = 0; i < 12; ++i)
            other.takeSteps (0.01f, true);
        CHECK (other.accumulated == doctest::Approx (0.96f).epsilon (1.0e-4f));
        CHECK (other.takeSteps (-0.234f, false) == -1);
        CHECK (other.accumulated == doctest::Approx (0.0f));

        // Notch -> smooth starts clean, then smooth accumulates normally.
        CHECK (other.takeSteps (0.234f, false) == 1);
        for (int i = 0; i < 12; ++i)
            CHECK (other.takeSteps (0.01f, true) == 0);
        CHECK (other.accumulated == doctest::Approx (0.96f).epsilon (1.0e-4f));
        CHECK (other.takeSteps (0.01f, true) == 1);
        CHECK (other.accumulated == doctest::Approx (0.04f).epsilon (1.0e-4f));
    }

    SUBCASE ("fine relative drag is 0.1 dB/px, quantized and clamped")
    {
        // Anchor 0 dB, +1 px = +0.1 dB; sub-0.05 dB motion quantizes to zero.
        CHECK (applyDragDb (level, 0.0f, 0.0f) == doctest::Approx (0.0f));
        CHECK (applyDragDb (level, 0.0f, 1.0f) == doctest::Approx (0.1f).epsilon (1.0e-4f));
        CHECK (applyDragDb (level, 0.0f, 2.0f) == doctest::Approx (0.2f).epsilon (1.0e-4f));
        CHECK (applyDragDb (level, 0.0f, 2.34f) == doctest::Approx (0.2f).epsilon (1.0e-4f));
        CHECK (applyDragDb (level, 0.0f, -1.0f) == doctest::Approx (-0.1f).epsilon (1.0e-4f));
        CHECK (applyDragDb (level, -12.0f, 10.0f) == doctest::Approx (-11.0f).epsilon (1.0e-4f));

        // Clamped to the existing ranges (level -40..+6, trim -24..+6).
        CHECK (applyDragDb (level, 5.9f, 100.0f) == doctest::Approx (level.maxDb));
        CHECK (applyDragDb (level, -39.5f, -100.0f) == doctest::Approx (level.floorDb));
        CHECK (applyDragDb (inputTrim, 5.9f, 100.0f) == doctest::Approx (inputTrim.maxDb));
        CHECK (applyDragDb (inputTrim, -23.5f, -100.0f) == doctest::Approx (inputTrim.floorDb));
        CHECK (applyWheelDb (inputTrim, 0.0f, 1) == doctest::Approx (0.1f).epsilon (1.0e-4f));
    }

    SUBCASE ("mute detent: scrolling up leaves mute, scrolling down keeps it")
    {
        const auto mute = level.posToDb (0.0f);
        REQUIRE (isMuteDb (mute));

        CHECK (applyWheelDb (level, mute, -1) == mute);
        CHECK (applyWheelDb (level, mute, 1)
               == doctest::Approx (level.floorDb + stepDb).epsilon (1.0e-4f));
        CHECK (applyDragDb (level, mute, -5.0f) == mute);
        CHECK (applyDragDb (level, mute, 1.0f)
               == doctest::Approx (level.floorDb + stepDb).epsilon (1.0e-4f));

        CHECK (quantizeDb (mute) == mute);
        CHECK (clampAndQuantize (level, mute) == mute);
        CHECK (dbEqual (mute, mute));
        CHECK_FALSE (dbEqual (0.0f, 0.1f));
        CHECK (dbEqual (0.1f, 0.1f));
    }
}

TEST_CASE ("mixer meter: mono input strips paint one column, stereo and master two")
{
    using namespace rrs::mixer_meter;

    CHECK (meterIsMono (false, true, InputLayout::Mono, 1));
    CHECK (meterIsMono (false, true, InputLayout::MultiChannel, 1));
    CHECK (meterIsMono (false, true, InputLayout::Auto, 1));

    CHECK_FALSE (meterIsMono (false, true, InputLayout::Stereo, 2));
    CHECK_FALSE (meterIsMono (false, true, InputLayout::MultiChannel, 2));
    CHECK_FALSE (meterIsMono (false, true, InputLayout::None, 0));
    CHECK_FALSE (meterIsMono (false, true, InputLayout::Auto, 2));

    // The master bus and non-input tracks are always two columns.
    CHECK_FALSE (meterIsMono (true, true, InputLayout::Mono, 1));
    CHECK_FALSE (meterIsMono (true, false, InputLayout::Mono, 1));
    CHECK_FALSE (meterIsMono (false, false, InputLayout::Mono, 1));

    // Concert mono channels are InputLayout::Mono (one column); a concert plan's
    // mapping resolves to one mapped channel.
    rrs::InputMapping concertMapping { 3, 1, InputLayout::Mono };
    const auto channels = rrs::mappedChannelsFor (concertMapping, 18);
    CHECK (channels.size() == 1);
    CHECK (meterIsMono (false, true,
                        rrs::resolveInputLayout (concertMapping.layout, 18),
                        (int) channels.size()));

    rrs::InputMapping stereoMapping { 1, 2, InputLayout::Stereo };
    CHECK (meterIsMono (false, true,
                        rrs::resolveInputLayout (stereoMapping.layout, 18),
                        (int) rrs::mappedChannelsFor (stereoMapping, 18).size()) == false);
}

TEST_CASE ("record HUD: headroom estimated from the bytes written, plus the status policy")
{
    using namespace rrs::recordhud;

    // Major-2: no `statvfs` while a take rolls — the estimate is `freeAtProbe - written`.
    CHECK (estimateFreeBytes (-1, 0, 100, 8) == -1);                 // unknown stays unknown
    CHECK (estimateFreeBytes (10'000'000'000, 0, 0, 8) == 10'000'000'000);

    // One second of 8 channels at 24-bit / 48 kHz = 1 152 000 bytes.
    CHECK (estimateFreeBytes (10'000'000'000, 0, 48000, 8)
           == 10'000'000'000 - 48000 * 8 * 3);

    // 32 channels: one hour is ~16.6 GB; the estimate never goes below zero.
    const auto hour = estimateFreeBytes (20'000'000'000, 0, 48000 * 3600, 32);
    CHECK (hour == 20'000'000'000 - (juce::int64) 48000 * 3600 * 32 * 3);
    CHECK (hour < 4'000'000'000);
    CHECK (estimateFreeBytes (1000, 0, 48000 * 3600, 32) == 0);

    // A newer probe baseline wins (the frames written before it are already accounted for).
    CHECK (estimateFreeBytes (5'000'000, 48000, 96000, 8) == 5'000'000 - 48000 * 8 * 3);

    // The estimate feeds the LOW DISK marker of the live line.
    State state;
    state.active = true;
    state.channels = 32;
    // 600 MB at 32 ch / 24-bit / 48 kHz = 600e6 / (48000*32*3) ~= 130 s (about two minutes),
    // i.e. under the five-minute threshold of `formatHud`.
    state.freeBytes = estimateFreeBytes (600'000'000, 0, 0, 32);
    CHECK (formatHud (state).contains ("LOW DISK"));

    state.freeBytes = estimateFreeBytes (60'000'000'000, 0, 0, 32);
    CHECK_FALSE (formatHud (state).contains ("LOW DISK"));

    // --- Major-1/minor 3: the status-line policy -------------------------------
    using namespace rrs::statusline;

    // No sticky: everything shows.
    CHECK (decide (Kind::Progress, false).show);
    CHECK (decide (Kind::Warning, false).show);
    CHECK (decide (Kind::Error, false).show);
    CHECK_FALSE (decide (Kind::Error, false).armTransient);

    // Sticky active: progress is suppressed, errors and warnings ALWAYS pass and arm the
    // transient window (the sticky returns afterwards).
    CHECK_FALSE (decide (Kind::Progress, true).show);
    CHECK (decide (Kind::Warning, true).show);
    CHECK (decide (Kind::Warning, true).armTransient);
    CHECK (decide (Kind::Error, true).show);
    CHECK (decide (Kind::Error, true).armTransient);
}

TEST_CASE ("hotkey gates: the status line keeps transport/zoom but never clip edits")
{
    using namespace rrs::hotkeys;
    using F = Focus;

    // The arrangement owns both classes.
    CHECK (gates (F::Arrangement, false).transport);
    CHECK (gates (F::Arrangement, false).clipEdit);

    // The read-only status line consumes nothing but Cmd+C/Cmd+A, so transport/zoom
    // (Space/R/A/Home/+/-/Z) must keep working there - and clip edits must NOT (typing
    // 'd' while copying an error must never duplicate a clip).
    CHECK (gates (F::StatusLine, false).transport);
    CHECK_FALSE (gates (F::StatusLine, false).clipEdit);

    // A focused Button/combo/lane row keeps the transport too (the owner lost Home/Fit
    // after clicking a toolbar button), and still never edits clips.
    CHECK (gates (F::OtherControl, false).transport);
    CHECK_FALSE (gates (F::OtherControl, false).clipEdit);

    // A writable text field keeps every key for itself.
    CHECK_FALSE (gates (F::TextField, false).transport);
    CHECK_FALSE (gates (F::TextField, false).clipEdit);

    // The MIDI piano-roll overlay closes both classes for every focus kind.
    for (const auto kind : { F::Arrangement, F::StatusLine, F::TextField, F::OtherControl })
    {
        CHECK_FALSE (gates (kind, true).transport);
        CHECK_FALSE (gates (kind, true).clipEdit);
    }
}

TEST_CASE ("inline rename: role rules follow the record dialog, track names are trimmed")
{
    using namespace rrs::rename;

    // Roles: the cm contract (sanitise, no `unknown`, no duplicates).
    CHECK_FALSE (checkInputRole ("", {}).ok);
    CHECK_FALSE (checkInputRole ("   ", {}).ok);
    CHECK_FALSE (checkInputRole ("!!!", {}).ok);          // sanitises to `unknown`
    CHECK (checkInputRole ("!!!", {}).error.containsIgnoreCase ("usable"));

    const auto kick = checkInputRole ("  Kick 1  ", {});
    REQUIRE (kick.ok);
    CHECK (kick.value == "kick_1");
    CHECK (kick.sanitised);

    const auto clean = checkInputRole ("room_l", { "kick_1" });
    REQUIRE (clean.ok);
    CHECK (clean.value == "room_l");
    CHECK_FALSE (clean.sanitised);

    const auto dupe = checkInputRole ("KICK_1", { "kick_1" });
    CHECK_FALSE (dupe.ok);
    CHECK (dupe.error.containsIgnoreCase ("already uses"));

    // Track names: trimmed, control characters dropped, doubles collapsed, non-empty,
    // unique, bounded.
    const auto name = checkTrackName ("  Lead   Vocal\t", {});
    REQUIRE (name.ok);
    CHECK (name.value == "Lead Vocal");
    CHECK (name.sanitised);

    CHECK_FALSE (checkTrackName ("   ", {}).ok);
    CHECK_FALSE (checkTrackName ("lead vocal", { "Lead Vocal" }).ok);
    CHECK (checkTrackName (juce::String::repeatedString ("x", 80), {}).value.length()
           == maxTrackNameLength);
    CHECK (checkTrackName ("One", { "Two" }).ok);

    // Concert sessions take their roles from the plan.
    CHECK_FALSE (canEditInputRole (true));
    CHECK (canEditInputRole (false));
    CHECK (roleLockedMessage().containsIgnoreCase ("concert plan"));

    for (auto character : roleLockedMessage())
        CHECK ((int) character < 128);
}

TEST_CASE ("record HUD: elapsed, free-space head-room, one-shot device-lost alert")
{
    using namespace rrs::recordhud;

    // Elapsed: MM:SS, H:MM:SS past an hour, never negative.
    CHECK (formatElapsed (0) == "0:00");
    CHECK (formatElapsed (-5000) == "0:00");
    CHECK (formatElapsed (59000) == "0:59");
    CHECK (formatElapsed (65000) == "1:05");
    CHECK (formatElapsed (3600000) == "1:00:00");
    CHECK (formatElapsed (3725000) == "1:02:05");

    // Free space.
    CHECK (formatBytes (-1) == "?");
    CHECK (formatBytes (512 * 1024 * 1024) == "512 MB");
    CHECK (formatBytes ((juce::int64) (42.1 * 1024.0 * 1024.0 * 1024.0)) == "42.1 GB");

    // 18 channels, 24-bit / 48 kHz = 155.52 MB per minute.
    CHECK (recordBytesPerMinute (18) == 155520000);
    CHECK (recordBytesPerMinute (0) == 0);
    CHECK (recordBytesPerMinute (-3) == 0);

    // Head-room: exactly ten minutes of space is NOT enough for ten more (10 % margin).
    const auto perMinute = recordBytesPerMinute (18);
    CHECK_FALSE (hasRoomForMinutes (perMinute * 10, 18, 10.0));
    CHECK (hasRoomForMinutes ((juce::int64) ((double) (perMinute * 10) * 1.1) + 1, 18, 10.0));
    CHECK (hasRoomForMinutes (-1, 18, 10.0));       // unknown: no false alarm
    CHECK (hasRoomForMinutes (0, 0, 10.0));         // no channels: nothing to need

    // The live line.
    State state;
    state.active = true;
    state.elapsedMs = 754000;                        // 12:34
    state.channels = 18;
    state.xruns = 2;
    state.freeBytes = (juce::int64) (42.1 * 1024.0 * 1024.0 * 1024.0);

    const auto hud = formatHud (state);
    CHECK (hud.startsWith ("REC "));
    CHECK (hud.contains ("12:34"));
    CHECK (hud.contains ("18 ch"));
    CHECK (hud.contains ("xrun 2"));
    CHECK (hud.contains ("free 42.1 GB"));
    CHECK_FALSE (hud.contains ("LOW DISK"));
    CHECK_FALSE (hud.contains ("DEVICE LOST"));

    // After a loss the head says so (the take was finalized degraded).
    state.active = false;
    state.deviceLost = true;
    CHECK (formatHud (state).startsWith ("REC DEVICE LOST"));

    // Low disk: one minute of room left for an 18-channel take.
    state.deviceLost = false;
    state.active = true;
    state.freeBytes = perMinute;
    CHECK (formatHud (state).contains ("LOW DISK"));

    // Unknown disk space never claims a shortage.
    state.freeBytes = -1;
    CHECK_FALSE (formatHud (state).contains ("LOW DISK"));

    // One alert per take.
    CHECK (shouldShowDeviceLostAlert (true, false));
    CHECK_FALSE (shouldShowDeviceLostAlert (true, true));
    CHECK_FALSE (shouldShowDeviceLostAlert (false, false));

    // The alert body: ASCII, says the files are safe, says it does not resume.
    const auto text = deviceLostAlertText (state);
    CHECK (text.contains ("degraded"));
    CHECK (text.contains ("record.json"));
    CHECK (text.contains ("concert session"));
    CHECK (text.contains ("does not resume"));

    for (auto character : text)
        CHECK ((int) character < 128);
}

TEST_CASE ("routing lists: record state, free channel, monitor toggle, level steps, badges")
{
    using namespace rrs::routing;
    using namespace rrs::routinglist;

    // Sparse REC cells: inputs 3 and 7 -> record channels 1 and 2.
    RoutingModel routing;
    Send rec3;
    rec3.receiver = Receiver::REC;
    rec3.source = { SourceKind::Input, 3 };
    rec3.tap = Tap::PostTrim;
    Send rec7;
    rec7.receiver = Receiver::REC;
    rec7.source = { SourceKind::Input, 7 };
    rec7.tap = Tap::PostTrim;
    REQUIRE (routing.addSend (rec3));
    REQUIRE (routing.addSend (rec7));

    const auto state3 = recordStateFor (routing, 3);
    CHECK (state3.assigned);
    CHECK (state3.recordChannel == 1);
    CHECK (state3.cells == 1);

    CHECK (recordStateFor (routing, 7).recordChannel == 2);
    CHECK_FALSE (recordStateFor (routing, 1).assigned);
    CHECK (recordStateFor (routing, 1).recordChannel == 0);
    CHECK_FALSE (recordStateFor (routing, 0).assigned);      // bad number: no crash

    // One past the ENABLED cells; an input that already records reports its channel.
    CHECK (nextFreeRecordChannel (routing) == 3);
    CHECK (nextFreeRecordChannel (routing, 7) == 2);

    // A DISABLED cell keeps existing but neither records nor shifts a channel.
    RoutingModel withDisabled = routing;
    auto sends = withDisabled.getSends();

    for (auto& send : sends)
        if (send.receiver == Receiver::REC && send.source.index == 3)
            send.enabled = false;

    withDisabled.setSends (sends);

    CHECK_FALSE (recordStateFor (withDisabled, 3).assigned);
    CHECK (recordStateFor (withDisabled, 3).cells == 1);
    CHECK (recordStateFor (withDisabled, 7).recordChannel == 1);
    CHECK (nextFreeRecordChannel (withDisabled) == 2);

    // --- MON toggle: post-trim for an input, post-fader for a track ---------------
    const auto on = monitorToggleSend (routing, { SourceKind::Input, 3 }, true);
    CHECK (on.receiver == Receiver::MON);
    CHECK (on.enabled);
    CHECK (on.tap == Tap::PostTrim);
    CHECK (on.gainDb == doctest::Approx (0.0f));

    CHECK (monitorToggleSend (routing, { SourceKind::Track, 2 }, true).tap == Tap::PostFader);

    // An existing cell keeps its level and mute across off -> on.
    RoutingModel monitored = routing;
    Send monCell;
    monCell.receiver = Receiver::MON;
    monCell.source = { SourceKind::Input, 3 };
    monCell.gainDb = -6.5f;
    monCell.mute = true;
    REQUIRE (monitored.upsertMonitorSend (monCell));

    const auto off = monitorToggleSend (monitored, { SourceKind::Input, 3 }, false);
    CHECK_FALSE (off.enabled);
    CHECK (off.gainDb == doctest::Approx (-6.5f));
    CHECK (off.mute);

    const auto backOn = monitorToggleSend (monitored, { SourceKind::Input, 3 }, true);
    CHECK (backOn.enabled);
    CHECK (backOn.gainDb == doctest::Approx (-6.5f));

    // --- level steps: 0.5 dB grid, clamped -60…+6 --------------------------------
    CHECK (stepMonitorLevel (-6.0f, 1.0f) == doctest::Approx (-5.5f));
    CHECK (stepMonitorLevel (-6.0f, -1.0f) == doctest::Approx (-6.5f));
    CHECK (stepMonitorLevel (-6.3f, 0.0f) == doctest::Approx (-6.5f));    // snap only
    CHECK (stepMonitorLevel (-6.3f, 1.0f) == doctest::Approx (-6.0f));
    CHECK (stepMonitorLevel (6.0f, 1.0f) == doctest::Approx (6.0f));      // high clamp
    CHECK (stepMonitorLevel (-60.0f, -1.0f) == doctest::Approx (-60.0f)); // low clamp

    // --- badges: only REAL situations --------------------------------------------
    rrs::InputTrackModel tracks;
    std::vector<rrs::InputSource> sources;

    for (int hw : { 1, 2, 3 })
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    tracks.setInputs (sources);
    REQUIRE (tracks.addTrack (1, "one") > 0);
    REQUIRE (tracks.addTrack (1, "two") > 0);

    CHECK (trackForInput (tracks, 1).trackIndex == 1);
    CHECK (trackForInput (tracks, 1).boundCount == 2);
    CHECK (trackForInput (tracks, 2).trackIndex == 0);
    CHECK (trackForInput (tracks, 0).boundCount == 0);

    // Nothing armed: no duplicate-take badge, even with two bound tracks.
    CHECK (duplicateRecordBadge (routing, tracks, 1).isEmpty());

    REQUIRE (tracks.setTrackArmed (1, true));
    REQUIRE (tracks.setTrackArmed (2, true));
    CHECK (duplicateRecordBadge (routing, tracks, 1) == "dupe take");
    CHECK (duplicateRecordBadge (routing, tracks, 2).isEmpty());

    // --- a DISABLED cell can be switched back on in place (no duplicate) ---------
    RoutingModel toggle = routing;
    REQUIRE (toggle.setSendEnabled (Receiver::REC, { SourceKind::Input, 3 }, false));
    CHECK_FALSE (recordStateFor (toggle, 3).assigned);
    CHECK (recordStateFor (toggle, 3).cells == 1);

    REQUIRE (toggle.setSendEnabled (Receiver::REC, { SourceKind::Input, 3 }, true));
    CHECK (recordStateFor (toggle, 3).assigned);
    CHECK (recordStateFor (toggle, 3).recordChannel == 1);
    CHECK (toggle.sendsFor (Receiver::REC).size() == 2);   // re-enabled, not re-added

    // No such cell: the helper says so instead of inventing one.
    CHECK_FALSE (toggle.setSendEnabled (Receiver::REC, { SourceKind::Input, 5 }, true));
    CHECK_FALSE (toggle.setSendEnabled (Receiver::MAIN, { SourceKind::Track, 9 }, false));

    // A REC cell on a DISABLED (or missing) input is flagged.
    auto withDisabledInput = tracks;
    withDisabledInput.setInputEnabled (3, false);
    CHECK (duplicateRecordBadge (routing, withDisabledInput, 3) == "no input");

    // D2: a cell the engineer switched OFF says nothing — "Rec off" is not "no input"
    // (the badge used to count DISABLED cells too, so Rec on -> Rec off -> input off
    // showed a warning for a control that is off).
    RoutingModel recOff = routing;
    REQUIRE (recOff.setSendEnabled (Receiver::REC, { SourceKind::Input, 3 }, false));
    CHECK (duplicateRecordBadge (recOff, withDisabledInput, 3).isEmpty());
    // ... while the enabled cell on the same disabled input still warns.
    CHECK (duplicateRecordBadge (routing, withDisabledInput, 3) == "no input");
    CHECK (duplicateRecordBadge (routing, tracks, 3).isEmpty());
    CHECK (duplicateRecordBadge (routing, tracks, 7) == "no input");   // REC 7, no such input
}

TEST_CASE ("model round-trip preserves a track's inputHardware and armed")
{
    using namespace rrs;

    InputTrackModel model;

    std::vector<rrs::InputSource> inputs;

    for (int hw : { 1, 2, 14, 15 })
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        source.role = "mic_" + juce::String (hw);
        inputs.push_back (source);
    }

    model.setInputs (inputs);
    REQUIRE (model.addTrack (14) > 0);
    REQUIRE (model.addTrack (15) > 0);
    REQUIRE (model.setTrackArmed (1, true));
    REQUIRE (model.setTrackArmed (2, true));

    const auto stored = model.toVar();
    REQUIRE (stored.getDynamicObject() != nullptr);
    CHECK (stored["tracks"][0]["inputHardware"].isInt());

    InputTrackModel loaded;
    juce::String error;
    REQUIRE (loaded.fromVar (stored, error));
    REQUIRE (loaded.getTracks().size() == 2);
    CHECK (loaded.getTracks()[0].inputHardware == 14);
    CHECK (loaded.getTracks()[1].inputHardware == 15);
    CHECK (loaded.getTracks()[0].armed);
    CHECK (loaded.getTracks()[1].armed);
    CHECK (loaded.findInput (14) != nullptr);
    CHECK (loaded.findInput (15) != nullptr);
}

TEST_CASE ("model load keeps a track's input even when that input was missing")
{
    using namespace rrs;

    // The owner's lost-assignment shape: a track points at input 14, but the
    // inputs list does not contain 14. The OLD loader nulled the assignment;
    // the fix auto-creates/enables the input so the channel survives.
    auto* root = new juce::DynamicObject();

    juce::Array<juce::var> inputList;
    {
        auto* e = new juce::DynamicObject();
        e->setProperty ("hardwareInput", 1);
        e->setProperty ("enabled", true);
        e->setProperty ("role", "mic_1");
        inputList.add (juce::var (e));
    }

    juce::Array<juce::var> trackList;
    {
        auto* e = new juce::DynamicObject();
        e->setProperty ("name", "Guitar");
        e->setProperty ("input", 14);
        e->setProperty ("armed", true);
        trackList.add (juce::var (e));
    }

    root->setProperty ("inputs", juce::var (inputList));
    root->setProperty ("tracks", juce::var (trackList));

    InputTrackModel loaded;
    juce::String error;
    REQUIRE (loaded.fromVar (juce::var (root), error));
    REQUIRE (loaded.getTracks().size() == 1);
    CHECK (loaded.getTracks()[0].inputHardware == 14);
    CHECK (loaded.getTracks()[0].armed);

    const auto* input = loaded.findInput (14);
    REQUIRE (input != nullptr);
    CHECK (input->enabled);
}

TEST_CASE ("removeInput drops the input and clears the tracks bound to it")
{
    using namespace rrs;

    InputTrackModel model;
    rrs::InputSource source;
    source.hardwareInput = 14;
    source.enabled = true;
    model.setInputs ({ source });
    REQUIRE (model.addTrack (14) > 0);
    REQUIRE (model.setTrackArmed (1, true));

    CHECK (model.removeInput (14));
    CHECK (model.findInput (14) == nullptr);
    REQUIRE (model.getTracks().size() == 1);
    CHECK (model.getTracks()[0].inputHardware == 0);
    CHECK_FALSE (model.getTracks()[0].armed);
    CHECK_FALSE (model.removeInput (14));
}

TEST_CASE ("compact INPUT meter resolves armed then selected then none")
{
    using namespace rrs::meterpanel;

    // Three input tracks: 0 mono ch1, 1 mono ch14, 2 stereo ch15/16.
    std::vector<TrackInputInfo> tracks (3);
    tracks[0] = { true, false, 0, 1, InputLayout::Mono };
    tracks[1] = { true, true, 13, 1, InputLayout::Mono };
    tracks[2] = { true, false, 14, 2, InputLayout::Stereo };

    // Armed wins even over the selected track.
    auto armed = resolveInputSource (tracks, 2, 32);
    CHECK (armed.available);
    CHECK (armed.trackIndex == 1);
    CHECK (armed.firstChannel == 13);
    CHECK (armed.barCount == 1);
    CHECK_FALSE (armed.stereo);
    CHECK (inputSourceCaption (armed).startsWith ("IN 14"));
    CHECK (inputSourceCaption (armed).containsIgnoreCase ("mono"));

    // No armed: selected stereo -> two bars.
    tracks[1].armed = false;
    auto selected = resolveInputSource (tracks, 2, 32);
    CHECK (selected.available);
    CHECK (selected.trackIndex == 2);
    CHECK (selected.barCount == 2);
    CHECK (selected.stereo);
    CHECK (inputSourceCaption (selected) == "IN 15/16 stereo");

    // The caption is painted in the app's MONO font, which has no U+00B7 / U+2014
    // glyphs: a non-ASCII separator renders as a garbage box in the top-bar meter
    // (owner report). Every caption must be pure ASCII, and the guard in
    // tools/check_ui_ascii.py now also catches \\uXXXX escapes (that is how the old
    // dot sneaked past the byte scan).
    {
        auto none0 = resolveInputSource (tracks, -1, 32);
        const juce::String captions[] { inputSourceCaption (armed),
                                        inputSourceCaption (selected),
                                        inputSourceCaption (none0) };

        for (const auto& caption : captions)
        {
            CHECK (caption.isNotEmpty());

            for (auto c : caption)
                CHECK (c < 128);

            CHECK (caption.containsOnly ("IN 0123456789/-monoster"));
        }

        CHECK (inputSourceCaption (none0) == "IN -");
    }

    // No armed, nothing selected -> unavailable (no fake bars).
    auto none = resolveInputSource (tracks, -1, 32);
    CHECK_FALSE (none.available);
    CHECK (none.barCount == 0);

    // A channel beyond the device -> unavailable.
    auto offDevice = resolveInputSource (tracks, 2, 8);
    CHECK_FALSE (offDevice.available);

    // Mono layout always one bar even if numChannels says 2.
    tracks[2] = { true, false, 14, 2, InputLayout::Mono };
    CHECK (resolveInputSource (tracks, 2, 32).barCount == 1);

    // Compact meters have a FIXED size (never follows transport/source).
    CHECK (compactMeterWidth == 236);
    CHECK (compactMeterHeight == 30);
}

TEST_CASE ("removeUnusedInputs keeps only bound/armed inputs and inputsInUse filters")
{
    using namespace rrs;

    InputTrackModel model;
    std::vector<rrs::InputSource> sources;

    for (int hw : { 1, 2, 10, 11, 12, 13, 14, 15, 16, 17, 18 })
    {
        rrs::InputSource source;
        source.hardwareInput = hw;
        source.enabled = true;
        sources.push_back (source);
    }

    model.setInputs (sources);

    for (int hw : { 14, 15, 16, 17, 18 })
        REQUIRE (model.addTrack (hw) > 0);

    // Input 13 is armed but not bound -> still "in use".
    REQUIRE (model.setInputArmed (13, true));

    const auto inUse = model.inputsInUse();
    CHECK (inUse.size() == 6);   // 13..18

    // Leftovers 1/2/10/11/12 are neither bound nor armed: removed.
    CHECK (model.removeUnusedInputs() == 5);
    CHECK (model.findInput (1) == nullptr);
    CHECK (model.findInput (2) == nullptr);
    CHECK (model.findInput (10) == nullptr);
    CHECK (model.findInput (11) == nullptr);
    CHECK (model.findInput (12) == nullptr);
    CHECK (model.findInput (13) != nullptr);
    CHECK (model.findInput (14) != nullptr);

    // Removal is idempotent.
    CHECK (model.removeUnusedInputs() == 0);
}

TEST_CASE ("monitor limiter ceiling cycles through -6/-3/-1/0 without sticking")
{
    using rrs::MonitorLimiter;

    float c = -1.0f;
    std::set<float> seen;

    for (int i = 0; i < 8; ++i)
    {
        seen.insert (c);
        c = MonitorLimiter::nextCeilingDb (c);
    }

    // Every supported ceiling is reachable from the default -1.
    CHECK (seen.count (-1.0f) == 1);
    CHECK (seen.count (-3.0f) == 1);
    CHECK (seen.count (-6.0f) == 1);
    CHECK (seen.count (0.0f) == 1);
}

//==============================================================================
// M6: the compact top meters are hidden when the transport row cannot hold them,
// so they never overlap the MIDI/count-in/timecode controls.
TEST_CASE ("compact meters are hidden when the transport row cannot hold them")
{
    using rrs::sidebar::showCompactMeters;
    using rrs::sidebar::transportRowMinWidth;

    CHECK_FALSE (showCompactMeters (transportRowMinWidth));
    CHECK_FALSE (showCompactMeters (transportRowMinWidth + 243));
    CHECK (showCompactMeters (transportRowMinWidth + 244));
    CHECK (showCompactMeters (1280));
}

//==============================================================================
// GR read must be NON-destructive (two panels read it); release recovers ~0.12 s.
TEST_CASE ("limiter GR peek is non-destructive and release recovers quickly")
{
    rrs::MonitorLimiter limiter;
    limiter.prepare (48000.0, 128, 1);
    limiter.setEnabled (true);
    limiter.setCeilingDb (-1.0f);

    juce::AudioBuffer<float> buffer (1, 128);

    for (int i = 0; i < 128; ++i)
        buffer.setSample (0, i, 2.0f * (i % 2 == 0 ? 1.0f : -1.0f));

    limiter.process (buffer.getArrayOfWritePointers(), 1, 128);

    const auto gr1 = limiter.peekGainReductionDb();
    const auto gr2 = limiter.peekGainReductionDb();
    CHECK (gr1 > 1.0f);
    CHECK (gr2 == doctest::Approx (gr1));   // second read does not steal it

    // Quiet material: after ~0.2 s the smoothed gain has recovered to unity.
    const int blocks = (int) std::ceil (0.2 * 48000.0 / 128.0);

    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < 128; ++i)
            buffer.setSample (0, i, 0.5f);

        limiter.process (buffer.getArrayOfWritePointers(), 1, 128);
    }

    const auto out = buffer.getMagnitude (0, 128);
    INFO ("after 0.2 s quiet: magnitude " << out << ", GR " << limiter.peekGainReductionDb());
    CHECK (out == doctest::Approx (0.5f).epsilon (0.05));
}

TEST_CASE ("gain staging: makeup suggestion is sustained, clamped and never auto-applied")
{
    using namespace rrs::gainstage;

    // -7 dB loss -> suggest +7.
    CHECK (suggestMakeupDb (-12.0f, -19.0f) == doctest::Approx (7.0f));
    // post-FX above pre-FX -> no suggestion.
    CHECK (suggestMakeupDb (-12.0f, -10.0f) == doctest::Approx (0.0f));
    // Below the 3 dB threshold -> no suggestion.
    CHECK (suggestMakeupDb (-12.0f, -14.5f) == doctest::Approx (0.0f));
    // Clamped to +24.
    CHECK (suggestMakeupDb (0.0f, -50.0f) == doctest::Approx (maxMakeupDb));

    // A 0.2 s transient does not trigger the 2 s window.
    SustainedCondition loss (lossWindowMs);

    for (int i = 0; i < 4; ++i)
        CHECK_FALSE (loss.update (true, 50.0));   // 200 ms

    CHECK_FALSE (loss.update (false, 50.0));      // transient resets

    // Sustained 2 s triggers.
    bool fired = false;

    for (int i = 0; i < 40; ++i)
        fired = loss.update (true, 50.0);

    CHECK (fired);
}

TEST_CASE ("gain staging: low-input hint needs a sustained -40 dBFS")
{
    using namespace rrs::gainstage;

    SustainedCondition low (lowInputWindowMs);
    bool fired = false;

    for (int i = 0; i < 40; ++i)
        fired = low.update (true, 100.0);

    CHECK (fired);
    CHECK (isLowInput (-45.0f, low.held()));
    CHECK_FALSE (isLowInput (-30.0f, low.held()));
    CHECK_FALSE (isLowInput (-45.0f, 1000.0));
}

TEST_CASE ("gain staging: FX insert index is clamped to the FX zone")
{
    using rrs::gainstage::fxInsertIndex;

    // inside the zone
    CHECK (fxInsertIndex (1, 5, 3) == 3);
    // append requests land just before the upper bound
    CHECK (fxInsertIndex (1, 5, -1) == 5);
    // beyond the upper bound
    CHECK (fxInsertIndex (1, 5, 9) == 5);
    // before the lower bound
    CHECK (fxInsertIndex (2, 5, 0) == 5);
    // inverted bounds (taps missing) -> lower, caller decides
    CHECK (fxInsertIndex (4, 1, 3) == 4);
}

TEST_CASE ("routing model: defaults, rules, duplicates and presets")
{
    using namespace rrs::routing;

    auto def = RoutingModel::defaults (3, 2);
    CHECK (def.sendsFor (Receiver::REC).size() == 3);
    CHECK (def.sendsFor (Receiver::MAIN).size() == 2);
    CHECK (def.sendsFor (Receiver::MON).empty());
    CHECK (def.findSend (Receiver::REC, { SourceKind::Input, 2 })->tap == Tap::PostTrim);

    // Duplicate (receiver, source) is rejected by the model.
    Validation v;
    Send dup;
    dup.receiver = Receiver::REC;
    dup.source = { SourceKind::Input, 2 };
    dup.tap = Tap::PostTrim;
    CHECK_FALSE (def.addSend (dup, &v));
    CHECK (v.error == "duplicate-send");

    // REC: input only, post-trim only.
    Send recTrack;
    recTrack.receiver = Receiver::REC;
    recTrack.source = { SourceKind::Track, 1 };
    CHECK_FALSE (def.addSend (recTrack, &v));
    CHECK (v.error == "bad-source");

    Send recPost;
    recPost.receiver = Receiver::REC;
    recPost.source = { SourceKind::Input, 3 };
    recPost.tap = Tap::PostFader;
    CHECK_FALSE (def.addSend (recPost, &v));
    CHECK (v.error == "bad-tap");

    // MON: level range; muting is not a send-level value.
    Send mon;
    mon.receiver = Receiver::MON;
    mon.source = { SourceKind::Input, 1 };
    mon.tap = Tap::PostTrim;
    mon.gainDb = 40.0f;
    CHECK_FALSE (def.addSend (mon, &v));
    CHECK (v.error == "bad-level");

    mon.gainDb = 0.0f;
    CHECK (def.addSend (mon, &v));
    CHECK (def.sendsFor (Receiver::MON).size() == 1);

    // Same source twice into MON is a duplicate.
    CHECK_FALSE (def.addSend (mon, &v));
    CHECK (v.error == "duplicate-send");

    // MAIN: tracks only, post-fader.
    Send mainInput;
    mainInput.receiver = Receiver::MAIN;
    mainInput.source = { SourceKind::Input, 1 };
    mainInput.tap = Tap::PostFader;
    CHECK_FALSE (def.addSend (mainInput, &v));
    CHECK (v.error == "bad-source");

    // Presets.
    CHECK (RoutingModel::concert18ch (18, 3).sendsFor (Receiver::REC).size() == 18);

    auto overdub = RoutingModel::overdub1Mic (1, 1);
    CHECK (overdub.findSend (Receiver::REC, { SourceKind::Input, 1 }) != nullptr);
    CHECK (overdub.findSend (Receiver::MON, { SourceKind::Input, 1 })->gainDb == doctest::Approx (0.0f));
    CHECK (overdub.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) != nullptr);
    // Track->MON is not included until it is wired to audio.
    CHECK (overdub.findSend (Receiver::MON, { SourceKind::Track, 1 }) == nullptr);

    auto board = RoutingModel::boardLR (1, 2);
    CHECK (board.findSend (Receiver::REC, { SourceKind::Input, 1 }) != nullptr);
    CHECK (board.findSend (Receiver::REC, { SourceKind::Input, 2 }) != nullptr);
    CHECK (board.sendsFor (Receiver::MAIN).size() == 2);

    // Sparse input numbers: defaults use the ACTUAL hardware numbers.
    auto sparse = RoutingModel::defaults (std::vector<int> { 14, 15, 16 }, 0);
    CHECK (sparse.findSend (Receiver::REC, { SourceKind::Input, 14 }) != nullptr);
    CHECK (sparse.findSend (Receiver::REC, { SourceKind::Input, 15 }) != nullptr);
    CHECK (sparse.findSend (Receiver::REC, { SourceKind::Input, 16 }) != nullptr);
    CHECK (sparse.findSend (Receiver::REC, { SourceKind::Input, 1 }) == nullptr);

    // Normalisation: REC/MAIN carry no level/mute; MON input is post-trim.
    Send monInput;
    monInput.receiver = Receiver::MON;
    monInput.source = { SourceKind::Input, 2 };
    monInput.tap = Tap::PostFader;
    monInput.gainDb = 0.0f;
    auto normalised = RoutingModel::defaults (1, 0);
    CHECK (normalised.addSend (monInput));
    CHECK (normalised.findSend (Receiver::MON, { SourceKind::Input, 2 })->tap == Tap::PostTrim);

    // Round-trip.
    RoutingModel restored;
    juce::String error;
    REQUIRE (restored.fromVar (overdub.toVar(), error));
    CHECK (restored == overdub);
}

TEST_CASE ("routing model: monitor cell gain is applied exactly once")
{
    using namespace rrs::routing;

    Send s;
    s.receiver = Receiver::MON;
    s.source = { SourceKind::Input, 1 };

    // Unity at 0 dB.
    s.gainDb = 0.0f;
    CHECK (monitorCellGain (s) == doctest::Approx (1.0f).epsilon (1.0e-4));

    // -6 dB once (not twice): 0.501.
    s.gainDb = -6.0f;
    CHECK (monitorCellGain (s) == doctest::Approx (0.501187f).epsilon (1.0e-3));

    // Mute = silence (not the -60 dB level detent).
    s.mute = true;
    CHECK (monitorCellGain (s) == doctest::Approx (0.0f));
}

TEST_CASE ("routing: middle-track removal shifts sends; input prune keeps disabled")
{
    using namespace rrs::routing;

    RoutingModel m;

    Send t3;
    t3.receiver = Receiver::MAIN;
    t3.source = { SourceKind::Track, 3 };
    t3.tap = Tap::PostFader;
    REQUIRE (m.addSend (t3));

    Send t4;
    t4.receiver = Receiver::MAIN;
    t4.source = { SourceKind::Track, 4 };
    t4.tap = Tap::PostFader;
    REQUIRE (m.addSend (t4));

    Send rec5;
    rec5.receiver = Receiver::REC;
    rec5.source = { SourceKind::Input, 5 };
    rec5.tap = Tap::PostTrim;
    REQUIRE (m.addSend (rec5));

    // Remove model track 2: old 3 -> 2, old 4 -> 3, a send ON 2 would vanish.
    m.shiftAfterTrackRemoval (2);
    CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) != nullptr);
    CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 3 }) != nullptr);
    CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 4 }) == nullptr);

    // A send on the removed track itself is dropped.
    RoutingModel r;
    Send t2;
    t2.receiver = Receiver::MAIN;
    t2.source = { SourceKind::Track, 2 };
    t2.tap = Tap::PostFader;
    REQUIRE (r.addSend (t2));
    r.shiftAfterTrackRemoval (2);
    CHECK (r.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) == nullptr);

    // pruneInputs drops only inputs NOT in the model list (disabled inputs stay
    // because they are still in the list).
    m.pruneInputs ({ 5 });
    CHECK (m.findSend (Receiver::REC, { SourceKind::Input, 5 }) != nullptr);
    m.pruneInputs ({ 1, 2 });
    CHECK (m.findSend (Receiver::REC, { SourceKind::Input, 5 }) == nullptr);
}

TEST_CASE ("routing: monitor block write is deterministic (off = zeros, no accumulation)")
{
    using namespace rrs::routing;

    constexpr int n = 8;
    float input[n];
    float trims[1] { 1.0f };
    float gains[1] { 1.0f };

    for (auto& v : input)
        v = 0.5f;

    const float* in[1] { input };

    // FOUR output channels: MON is a stereo bus, so 2..N must be ZEROED (they used
    // to keep whatever the previous block left there).
    float left[n], right[n], third[n], fourth[n];
    auto dirty = [] (float* dst) { for (int i = 0; i < n; ++i) dst[i] = 0.7f; };

    dirty (left); dirty (right); dirty (third); dirty (fourth);
    float* out[4] { left, right, third, fourth };

    writeMonitorBlock (out, 4, in, 1, trims, gains, n, true);
    CHECK (left[0] == doctest::Approx (0.5f));       // pure sum, dst never read
    CHECK (right[0] == doctest::Approx (0.5f));
    CHECK (third[0] == 0.0f);
    CHECK (fourth[0] == 0.0f);

    gains[0] = 0.501187f;   // -6 dB, applied exactly once
    writeMonitorBlock (out, 4, in, 1, trims, gains, n, true);
    CHECK (left[0] == doctest::Approx (0.2505f).epsilon (1.0e-3f));

    gains[0] = 0.0f;        // muted cell = silence, still written (not "left as is")
    writeMonitorBlock (out, 4, in, 1, trims, gains, n, true);
    CHECK (left[0] == 0.0f);

    // MONITOR OFF: TWO blocks in a row must both be all-zero. A stale monitored
    // block left in the shared temp buffer would be summed into the real output
    // again on every following block (P0: a runaway tone after Monitor off/close).
    for (int block = 0; block < 2; ++block)
    {
        dirty (left); dirty (right); dirty (third); dirty (fourth);
        writeMonitorBlock (out, 4, in, 1, trims, gains, n, false);

        for (int s = 0; s < n; ++s)
        {
            CHECK (left[s] == 0.0f);
            CHECK (right[s] == 0.0f);
            CHECK (third[s] == 0.0f);
            CHECK (fourth[s] == 0.0f);
        }
    }

    // ON -> OFF: nothing of the previous mix survives, and OFF -> OFF stays silent.
    gains[0] = 1.0f;
    writeMonitorBlock (out, 4, in, 1, trims, gains, n, true);
    writeMonitorBlock (out, 4, in, 1, trims, gains, n, false);
    CHECK (left[0] == 0.0f);
    CHECK (right[0] == 0.0f);

    // A NULL channel pointer is skipped, never dereferenced.
    float* withNull[3] { left, right, nullptr };
    dirty (left); dirty (right);
    writeMonitorBlock (withNull, 3, in, 1, trims, gains, n, true);
    CHECK (left[0] == doctest::Approx (0.5f));
    CHECK (right[0] == doctest::Approx (0.5f));

    // No sources at all (input buffer absent): OFF stays silent, ON writes zeros.
    writeMonitorBlock (out, 4, nullptr, 0, nullptr, nullptr, n, true);
    CHECK (left[0] == 0.0f);
    CHECK (fourth[0] == 0.0f);
}

TEST_CASE ("routing: track insertion shifts sends and defaults the new track")
{
    using namespace rrs::routing;

    // MAIN 1..3 + REC 1,2.
    auto base = RoutingModel::defaults (std::vector<int> { 1, 2 }, 3);

    SUBCASE ("insert at the beginning")
    {
        auto m = base;
        m.shiftAfterTrackInsertion (1);

        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) == nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 3 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 4 }) != nullptr);
        CHECK (m.sendsFor (Receiver::REC).size() == 2);   // inputs never shift

        CHECK (m.ensureDefaultMainSend (1));
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) != nullptr);
        CHECK (m.sendsFor (Receiver::MAIN).size() == 4);
        CHECK_FALSE (m.ensureDefaultMainSend (1));        // idempotent
    }

    SUBCASE ("insert in the middle")
    {
        auto m = base;
        m.shiftAfterTrackInsertion (2);

        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) == nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 3 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 4 }) != nullptr);

        REQUIRE (m.ensureDefaultMainSend (2));
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) != nullptr);
        CHECK (m.sendsFor (Receiver::MAIN).size() == 4);
    }

    SUBCASE ("append at the end")
    {
        auto m = base;
        m.shiftAfterTrackInsertion (4);                   // nothing to shift

        CHECK (m.sendsFor (Receiver::MAIN).size() == 3);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 3 }) != nullptr);

        REQUIRE (m.ensureDefaultMainSend (4));
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 4 }) != nullptr);
        CHECK (m.sendsFor (Receiver::MAIN).size() == 4);
    }

    SUBCASE ("a TRK -> MON cell shifts too and keeps its level")
    {
        auto m = base;

        Send mon;
        mon.receiver = Receiver::MON;
        mon.source = { SourceKind::Track, 3 };
        mon.gainDb = -6.0f;
        REQUIRE (m.addSend (mon));

        m.shiftAfterTrackInsertion (2);

        const auto* shifted = m.findSend (Receiver::MON, { SourceKind::Track, 4 });
        REQUIRE (shifted != nullptr);
        CHECK (shifted->gainDb == doctest::Approx (-6.0f));
        CHECK (m.findSend (Receiver::MON, { SourceKind::Track, 3 }) == nullptr);
    }

    SUBCASE ("a nonsense index is a no-op")
    {
        auto m = base;
        m.shiftAfterTrackInsertion (0);
        m.shiftAfterTrackInsertion (-2);
        CHECK (m == base);
    }
}

TEST_CASE ("routing model: new inputs get REC cells, missing cells are not invented")
{
    using namespace rrs::routing;

    auto m = RoutingModel::defaults (std::vector<int> { 1 }, 1);

    // Already there: nothing to do.
    CHECK_FALSE (m.ensureDefaultRecSend (1));
    CHECK (m.sendsFor (Receiver::REC).size() == 1);

    // A NEW enabled input: FR-RTM-16 default, post-trim, 1:1.
    REQUIRE (m.ensureDefaultRecSend (7));
    const auto* rec = m.findSend (Receiver::REC, { SourceKind::Input, 7 });
    REQUIRE (rec != nullptr);
    CHECK (rec->tap == Tap::PostTrim);
    CHECK (rec->enabled);
    CHECK (rec->gainDb == doctest::Approx (0.0f));
    CHECK_FALSE (m.ensureDefaultRecSend (7));         // idempotent
    CHECK_FALSE (m.ensureDefaultRecSend (0));         // bad number, no crash
    CHECK_FALSE (m.ensureDefaultRecSend (-4));

    // A NEW track: MAIN post-fader.
    REQUIRE (m.ensureDefaultMainSend (5));
    const auto* main = m.findSend (Receiver::MAIN, { SourceKind::Track, 5 });
    REQUIRE (main != nullptr);
    CHECK (main->tap == Tap::PostFader);
    CHECK_FALSE (m.ensureDefaultMainSend (5));

    // "Ensure" ADDS the cell when it is absent (that is its job — it is called for a
    // genuinely new input/track); it never invents cells for existing sources.
    RoutingModel emptied;
    CHECK (emptied.ensureDefaultRecSend (1));
    CHECK (emptied.ensureDefaultMainSend (1));
    CHECK (emptied.getSends().size() == 2);
}

TEST_CASE ("routing model: corrupt or partial JSON degrades honestly")
{
    using namespace rrs::routing;

    juce::String error;

    SUBCASE ("a cell without `enabled` loads ENABLED")
    {
        RoutingModel m;
        REQUIRE (m.fromVar (juce::JSON::parse (
                     R"({"version":1,"sends":[{"receiver":"rec","kind":"input","source":4,"tap":"post-trim"}]})"),
                 error));

        const auto* cell = m.findSend (Receiver::REC, { SourceKind::Input, 4 });
        REQUIRE (cell != nullptr);
        CHECK (cell->enabled);   // the old (bool) var() default silently disabled it
    }

    SUBCASE ("an explicit enabled:false is honoured")
    {
        RoutingModel m;
        REQUIRE (m.fromVar (juce::JSON::parse (
                     R"({"version":1,"sends":[{"receiver":"mon","kind":"input","source":1,)"
                     R"("tap":"post-trim","enabled":false,"gainDb":-6.0}]})"),
                 error));

        const auto* cell = m.findSend (Receiver::MON, { SourceKind::Input, 1 });
        REQUIRE (cell != nullptr);
        CHECK_FALSE (cell->enabled);
        CHECK (cell->gainDb == doctest::Approx (-6.0f));
    }

    SUBCASE ("`sends` that is not a list is an ERROR, not a silent empty map")
    {
        RoutingModel m;
        CHECK_FALSE (m.fromVar (juce::JSON::parse (R"({"version":1,"sends":"nope"})"), error));
        CHECK (error.isNotEmpty());
    }

    SUBCASE ("every entry illegal is an ERROR (the whole map would vanish)")
    {
        RoutingModel m;
        CHECK_FALSE (m.fromVar (juce::JSON::parse (
                         R"({"version":1,"sends":[{"receiver":"main","kind":"input","source":1},)"
                         R"({"receiver":"rec","kind":"track","source":2}]})"),
                     error));
        CHECK (error.isNotEmpty());
    }

    SUBCASE ("a deliberately empty list stays legal (M3)")
    {
        RoutingModel m;
        REQUIRE (m.addSend (Send { Receiver::MAIN, { SourceKind::Track, 1 }, Tap::PostFader,
                                   true, 0.0f, false }));
        REQUIRE (m.fromVar (juce::JSON::parse (R"({"version":1,"sends":[]})"), error));
        CHECK (m.getSends().empty());
    }

    SUBCASE ("one good cell among junk keeps the good one")
    {
        RoutingModel m;
        REQUIRE (m.fromVar (juce::JSON::parse (
                     R"({"version":1,"sends":[{"receiver":"main","kind":"input","source":1},)"
                     R"({"receiver":"rec","kind":"input","source":3,"tap":"post-trim"}]})"),
                 error));
        CHECK (m.getSends().size() == 1);
        CHECK (m.findSend (Receiver::REC, { SourceKind::Input, 3 }) != nullptr);
    }

    SUBCASE ("a missing `sends` is an empty model, a non-object is an error")
    {
        RoutingModel m;
        REQUIRE (m.fromVar (juce::JSON::parse (R"({"version":1})"), error));
        CHECK (m.getSends().empty());

        CHECK_FALSE (m.fromVar (juce::JSON::parse ("[1,2,3]"), error));
        CHECK (error.containsIgnoreCase ("object"));
    }

    SUBCASE ("the audit block round-trips as a routing (extra keys are ignored)")
    {
        RoutingModel original = RoutingModel::overdub1Mic (1, 1);
        const auto audit = original.toAuditVar ("Overdub 1 mic", "2026-12-10T10:00:00Z");

        REQUIRE (audit.getDynamicObject() != nullptr);
        CHECK (audit.getDynamicObject()->getProperty ("preset").toString() == "Overdub 1 mic");
        CHECK (audit.getDynamicObject()->getProperty ("changedAt").toString()
               == "2026-12-10T10:00:00Z");
        CHECK (audit.getDynamicObject()->getProperty ("source").toString() == "edit");

        RoutingModel restored;
        REQUIRE (restored.fromVar (audit, error));
        CHECK (restored == original);
    }

    SUBCASE ("an off-grid MON level is SNAPPED on load, never dropped")
    {
        // A build that allowed free levels could have written -3.7; opening such a
        // session must not lose the cell (it used to be rejected as `bad-level`).
        RoutingModel m;
        REQUIRE (m.fromVar (juce::JSON::parse (
                     R"({"version":1,"sends":[{"receiver":"mon","kind":"input","source":1,)"
                     R"("tap":"post-trim","gainDb":-3.7}]})"),
                 error));

        const auto* cell = m.findSend (Receiver::MON, { SourceKind::Input, 1 });
        REQUIRE (cell != nullptr);
        CHECK (cell->gainDb == doctest::Approx (-3.5f));   // nearest 0.5 dB step
        CHECK (cell->enabled);
    }

    SUBCASE ("an out-of-range MON level is clamped on load, still kept")
    {
        RoutingModel m;
        REQUIRE (m.fromVar (juce::JSON::parse (
                     R"({"version":1,"sends":[{"receiver":"mon","kind":"input","source":2,)"
                     R"("tap":"post-trim","gainDb":-80.0}]})"),
                 error));

        const auto* cell = m.findSend (Receiver::MON, { SourceKind::Input, 2 });
        REQUIRE (cell != nullptr);
        CHECK (cell->gainDb == doctest::Approx (minMonitorDb));
    }
}

TEST_CASE ("routing: remapping track sources follows an identity diff")
{
    using namespace rrs::routing;

    // MAIN 1..3 + a MON cell on track 2.
    auto base = RoutingModel::defaults (std::vector<int> { 1 }, 3);

    Send monTrack;
    monTrack.receiver = Receiver::MON;
    monTrack.source = { SourceKind::Track, 2 };
    monTrack.gainDb = -6.0f;
    REQUIRE (base.addSend (monTrack));

    SUBCASE ("insert in the middle: 1 -> 1, 2 -> 3, 3 -> 4")
    {
        auto m = base;

        // oldToNew (1-based): track 1 stays, track 2 becomes 3, track 3 becomes 4;
        // the new track 2 has no old counterpart.
        m.remapTrackSources ({ 0, 1, 3, 4 });

        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) == nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 3 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 4 }) != nullptr);

        const auto* shifted = m.findSend (Receiver::MON, { SourceKind::Track, 3 });
        REQUIRE (shifted != nullptr);
        CHECK (shifted->gainDb == doctest::Approx (-6.0f));
        CHECK (m.findSend (Receiver::MON, { SourceKind::Track, 2 }) == nullptr);
        CHECK (m.sendsFor (Receiver::REC).size() == 1);   // inputs untouched
    }

    SUBCASE ("remove in the middle: the removed track's cells are dropped")
    {
        auto m = base;

        // old 2 is gone, old 3 becomes 2.
        m.remapTrackSources ({ 0, 1, 0, 2 });

        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 2 }) != nullptr);
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 3 }) == nullptr);
        CHECK (m.findSend (Receiver::MON, { SourceKind::Track, 2 }) == nullptr);
        CHECK (m.sendsFor (Receiver::REC).size() == 1);
    }

    SUBCASE ("an unchanged map keeps the model as it is")
    {
        auto m = base;
        m.remapTrackSources ({ 0, 1, 2, 3 });
        CHECK (m == base);
    }

    SUBCASE ("an index outside the map is dropped, not kept stale")
    {
        auto m = base;
        m.remapTrackSources ({ 0, 1 });   // only track 1 is known
        CHECK (m.findSend (Receiver::MAIN, { SourceKind::Track, 1 }) != nullptr);
        CHECK (m.sendsFor (Receiver::MAIN).size() == 1);
        CHECK (m.findSend (Receiver::MON, { SourceKind::Track, 2 }) == nullptr);
    }
}

TEST_CASE ("routing defaults: duplicate input numbers never create duplicate REC cells")
{
    using namespace rrs::routing;

    // A corrupt `rrsInputTrackModel` can list the same hardware input twice; that
    // used to produce two (REC, IN n) cells — a direct bypass of FR-RTM-6.
    auto m = RoutingModel::defaults (std::vector<int> { 1, 2, 2, 1, 0, -3 }, 2);
    CHECK (m.sendsFor (Receiver::REC).size() == 2);
    CHECK (m.findSend (Receiver::REC, { SourceKind::Input, 1 }) != nullptr);
    CHECK (m.findSend (Receiver::REC, { SourceKind::Input, 2 }) != nullptr);
    CHECK (m.sendsFor (Receiver::MAIN).size() == 2);

    // pruneInputs deduplicates its allowed list too.
    m.pruneInputs ({ 2, 2, 1, 1 });
    CHECK (m.sendsFor (Receiver::REC).size() == 2);

    // Empty input list / no tracks is legal: REC is empty, MAIN is empty (FR-RTM-16).
    const auto none = RoutingModel::defaults (std::vector<int> {}, 0);
    CHECK (none.getSends().empty());
    CHECK (RoutingModel::defaults (0, 0).getSends().empty());
    CHECK (RoutingModel::defaults (-3, -7).getSends().empty());
}

TEST_CASE ("routing: MON level sits on the frozen 0.5 dB grid inside -60..+6")
{
    using namespace rrs::routing;

    Send s;
    s.receiver = Receiver::MON;
    s.source = { SourceKind::Input, 1 };

    // Bounds are accepted exactly.
    s.gainDb = minMonitorDb;
    CHECK (monitorCellGain (s) == doctest::Approx (0.001f).epsilon (1.0e-3));
    s.gainDb = maxMonitorDb;
    CHECK (monitorCellGain (s) == doctest::Approx (1.99526f).epsilon (1.0e-3));

    // Out of range and off-grid are refused by the model.
    RoutingModel m;
    s.gainDb = 6.5f;
    Validation validation;
    CHECK_FALSE (m.addSend (s, &validation));
    CHECK (validation.error == "bad-level");

    s.gainDb = -60.5f;
    CHECK_FALSE (m.addSend (s, &validation));

    s.gainDb = -6.3f;   // not a 0.5 dB step
    CHECK_FALSE (m.addSend (s, &validation));
    CHECK (validation.error == "bad-level");

    s.gainDb = -6.5f;
    REQUIRE (m.addSend (s, &validation));

    // A UI/caller level is snapped to the grid (and clamped), never stored off-grid.
    CHECK (m.setMonitorLevel ({ SourceKind::Input, 1 }, -3.3f));
    CHECK (m.findSend (Receiver::MON, { SourceKind::Input, 1 })->gainDb
           == doctest::Approx (-3.5f));
    CHECK (m.setMonitorLevel ({ SourceKind::Input, 1 }, 12.0f));
    CHECK (m.findSend (Receiver::MON, { SourceKind::Input, 1 })->gainDb
           == doctest::Approx (maxMonitorDb));

    CHECK (snapMonitorDb (-59.7f) == doctest::Approx (-59.5f));
    CHECK (snapMonitorDb (-60.4f) == doctest::Approx (minMonitorDb));   // clamped, not -60.5
    CHECK (snapMonitorDb (1.2f) == doctest::Approx (1.0f));
    CHECK (isOnMonitorGrid (-60.0f));
    CHECK (isOnMonitorGrid (6.0f));
    CHECK_FALSE (isOnMonitorGrid (6.5f));
    CHECK_FALSE (isOnMonitorGrid (-0.25f));
}

TEST_CASE ("built-in speaker output names are recognised for the monitor guard")
{
    using rrs::device_setup::looksLikeBuiltInSpeakers;

    CHECK (looksLikeBuiltInSpeakers ("MacBook Pro Speakers"));
    CHECK (looksLikeBuiltInSpeakers ("Built-in Output"));
    CHECK (looksLikeBuiltInSpeakers ("Built-in Audio"));
    CHECK_FALSE (looksLikeBuiltInSpeakers ("External Headphones"));
    CHECK_FALSE (looksLikeBuiltInSpeakers ("XR18"));
    CHECK_FALSE (looksLikeBuiltInSpeakers (""));
}

//==============================================================================
// Epic 9 (R2b-2): take bookkeeping + "New track from this input".
TEST_CASE ("Inputs/Tracks model: takes are numbered, predictable and never reused")
{
    using rrs::InputTrackModel;

    SUBCASE ("a new track can be inserted right after another track with the same input")
    {
        auto model = InputTrackModel::concertPreset (4);
        const int added = model.addTrackAfter (2, 2, "Double");

        REQUIRE (added == 3);
        REQUIRE (model.getTracks().size() == 5);
        CHECK (model.getTracks()[2].name == "Double");
        CHECK (model.getTracks()[2].inputHardware == 2);
        CHECK_FALSE (model.getTracks()[2].armed);
        CHECK (model.getTracks()[3].index == 4);     // renumbered after the insert
        CHECK (model.getTracks()[3].inputHardware == 3); // old track 3 moved down
    }

    SUBCASE ("an unknown insertion point appends and a bad input is refused")
    {
        auto model = InputTrackModel::concertPreset (2);
        const int appended = model.addTrackAfter (99, 1, "Extra");
        CHECK (appended == 3);
        CHECK (model.addTrackAfter (1, 7, "Nope") == -1);
        CHECK (model.getTracks().size() == 3);
    }

    SUBCASE ("take numbers increment and survive a JSON round-trip")
    {
        auto model = InputTrackModel::studioDefault (2);
        CHECK (model.allocateTakeNumber (1) == 1);
        CHECK (model.allocateTakeNumber (1) == 2);

        rrs::TakeRecord take;
        take.number = 2;
        take.fileName = "s_lead-take2.wav";
        take.startSeconds = 12.5;
        take.endSeconds = 18.25;
        CHECK (model.addTakeRecord (1, take));

        // A hand-edited/ahead counter is never pulled back.
        CHECK (model.allocateTakeNumber (1) == 3);
        CHECK (model.allocateTakeNumber (99) == 0);

        InputTrackModel restored;
        juce::String error;
        INFO (error);
        REQUIRE (restored.fromVar (model.toVar(), error));
        CHECK (restored == model);
        REQUIRE (restored.getTracks()[0].takes.size() == 1);
        CHECK (restored.getTracks()[0].takes[0].fileName == "s_lead-take2.wav");
        CHECK (restored.getTracks()[0].takes[0].startSeconds == doctest::Approx (12.5));
        CHECK (restored.getTracks()[0].nextTake == 4);
    }

    SUBCASE ("take file names are unique, legal and recovery-compatible")
    {
        CHECK (InputTrackModel::fileNameToken ("Lead Vox #2") == "lead-vox-2");
        CHECK (InputTrackModel::fileNameToken ("   ") == "track");
        CHECK (InputTrackModel::takeFileName ("Rap 06.12", "Lead Vox", 3)
                   == "Rap 06.12_Lead Vox_Take_3.wav");
        CHECK (InputTrackModel::takeFileName ({}, {}, 1) == "Session_Track_Take_1.wav");

        // The crash-recovery matcher keys on `_<track>_Take_`.
        CHECK (InputTrackModel::takeFileName ("S", "Input 10", 2).contains ("_Input 10_Take_"));
    }
}

//==============================================================================
// Epic 9 (R3): the arrangement's time window is a USER setting. Growing the
// session must never re-fit (squeeze) it; follow pans with the SAME span.
TEST_CASE ("Timeline view: growing the session never changes the zoom, follow pans with a fixed span")
{
    using namespace rrs::timeline_view;

    auto view = fitAll (60.0);                      // first open: whole session
    CHECK (view.spanSeconds == doctest::Approx (60.0));
    CHECK (view.originSeconds == 0.0);

    // Recording grows the session: the SPAN stays exactly the user's value.
    const auto before = view;
    view = clamp (view, 60.0);                      // same length
    CHECK (view.spanSeconds == before.spanSeconds);

    view = clamp (view, 600.0);                     // 10x longer
    CHECK (view.spanSeconds == before.spanSeconds);
    CHECK (view.spanSeconds == doctest::Approx (60.0));

    // Follow: OFF does nothing, ON pans when the head nears the right edge.
    view.followPlayhead = false;
    CHECK (followPlayhead (view, 59.9, 600.0) == view);

    view.followPlayhead = true;
    const auto panned = followPlayhead (view, 59.9, 600.0);
    CHECK (panned.spanSeconds == view.spanSeconds);          // zoom untouched
    CHECK (panned.originSeconds > view.originSeconds);       // window moved right

    // Playhead still inside the window: no movement.
    CHECK (followPlayhead (view, 10.0, 600.0) == view);

    // Explicit fit changes the span; afterwards nothing re-fits on its own.
    auto fitted = fitAll (600.0, true);
    CHECK (fitted.spanSeconds == doctest::Approx (600.0));
    CHECK (clamp (fitted, 1200.0).spanSeconds == fitted.spanSeconds);

    // Zoom keeps the anchor time stationary.
    auto zoomed = zoomAt (fitted, 2.0, 120.0, 600.0);
    CHECK (zoomed.spanSeconds == doctest::Approx (300.0));
    const auto anchorBefore = (120.0 - fitted.originSeconds) / fitted.spanSeconds;
    const auto anchorAfter = (120.0 - zoomed.originSeconds) / zoomed.spanSeconds;
    CHECK (anchorAfter == doctest::Approx (anchorBefore).epsilon (0.0001));

    // Zoom to a region, clamped to the session.
    const auto region = zoomToRange (fitted, 100.0, 130.0, 600.0);
    CHECK (region.spanSeconds > 30.0);
    CHECK (region.originSeconds <= 100.0);

    // Drag-pan keeps the span (only the origin moves).
    Window w { 0.0, 60.0 };
    const auto dragged = panToKeepVisible (w, w.spanSeconds, 75.0, 1.0);
    CHECK (dragged.spanSeconds == doctest::Approx (60.0));
    CHECK (dragged.originSeconds == doctest::Approx (16.0));

    // Scroll clamps at both ends without changing the zoom.
    const auto scrolledLeft = scrollBy (fitted, -1000.0, 600.0);
    CHECK (scrolledLeft.originSeconds == doctest::Approx (0.0));
    CHECK (scrolledLeft.spanSeconds == doctest::Approx (fitted.spanSeconds));

    // Settings round-trip.
    const auto restored = fromVar (toVar (zoomed), fitAll (10.0));
    CHECK (restored == zoomed);
}

//==============================================================================
// Owner report: a saved model with an ARMED track that has no input must be
// repaired on load (Tracktion would otherwise bind it to the first device).
TEST_CASE ("Inputs/Tracks model: armed-without-input is repaired on load")
{
    using rrs::InputTrackModel;

    // A hand-edited/legacy document: track 1 points at input 1, track 2 is "None"
    // but armed.
    const auto json = juce::JSON::parse (R"({
        "version": 1,
        "inputs": [ { "hardwareInput": 1, "enabled": true, "role": "mic_1", "armed": false, "trimDb": 0 } ],
        "tracks": [
            { "index": 1, "name": "mic_1", "input": 1, "volumeDb": 0, "pan": 0, "armed": true },
            { "index": 2, "name": "spare", "input": 0, "volumeDb": 0, "pan": 0, "armed": true }
        ]
    })");

    InputTrackModel model;
    juce::String error;
    REQUIRE (model.fromVar (json, error));

    juce::StringArray warnings;
    CHECK (model.sanitizeArmedTracks (warnings));
    CHECK_FALSE (model.getTracks()[1].armed);
    CHECK (model.getTracks()[0].armed);              // valid arm untouched
    CHECK (warnings.size() == 1);
    CHECK (model.validate().ok);
}

//==============================================================================
// OWNER REPORT 2026-12-12 ("the timeline zoom no longer does anything"): the view
// is a GLOBAL settings key, so the span fitted in a 5 h 15 min concert session
// (`ui.timelineView.span = 18905.66` — measured in the owner's settings file) is
// restored when a 38 s session is opened. `clamp` used to cap the span only at the
// 6 h hardware limit, so the session stayed 498x smaller than the viewport, and
// `+`/`-` (1.5x) or Cmd+wheel (a few percent) changed nothing a human could see.
// "Fit the whole session" must be the WIDEST view there is.
TEST_CASE ("Timeline view: a span carried over from a longer session collapses to the session")
{
    using namespace rrs::timeline_view;

    // Exactly the owner's state: a 5 h 15 min span, follow off, origin 0.
    const auto stale = fromVar (toVar (ViewState { 0.0, 18905.662145936443267, false }),
                                fitAll (10.0));
    REQUIRE (stale.spanSeconds == doctest::Approx (18905.66).epsilon (0.0001));

    // A 37.927 s session (the owner's test edit): the view is a whole-session fit.
    const auto fitted = clamp (stale, 37.927);
    CHECK (fitted.spanSeconds == doctest::Approx (37.927 * 1.05));
    CHECK (fitted.originSeconds == doctest::Approx (0.0));

    // ... and one `+` press is a REAL change: half the session gone from the view.
    const auto zoomed = zoomAt (fitted, 1.5, 19.0, 37.927);
    CHECK (zoomed.spanSeconds == doctest::Approx (fitted.spanSeconds / 1.5));

    // Zooming out stops at the fit — `-` held down can no longer walk the view into
    // a 5-hour window where nothing is visible.
    auto out = fitted;
    for (int i = 0; i < 20; ++i)
        out = zoomAt (out, 1.0 / 1.5, 19.0, 37.927);
    CHECK (out.spanSeconds == doctest::Approx (fitted.spanSeconds));
    CHECK (out.spanSeconds <= 37.927 * 1.05 + 1.0e-6);

    // The cap never grows a span that is already tighter than the session (a real
    // zoom-in survives a session that grows under it).
    const auto tight = zoomAt (fitted, 4.0, 10.0, 37.927);
    CHECK (clamp (tight, 600.0).spanSeconds == doctest::Approx (tight.spanSeconds));

    // `fitAll` itself stays the widest view (no regression on Home/Fit).
    const auto all = fitAll (37.927, true);
    CHECK (clamp (all, 37.927).spanSeconds == doctest::Approx (all.spanSeconds));
}

//==============================================================================
// OWNER REPORT 2026-12-12 ("at strong zoom I cannot scroll — panning does not
// get away from the cursor"). Three defects in the Shift+wheel pan, all provable
// on the pure state machine:
//   * macOS reports a Shift+wheel gesture on `deltaX`, so a `deltaY`-only step
//     was exactly ZERO — the view never moved;
//   * the step was `deltaY * span * 0.2`: one notch (~0.039 on macOS) moved a
//     1 s view by 8 ms = 8 px, so even a delivered pan looked dead at deep zoom;
//   * the pan left `followPlayhead` ON, and `followPlayhead()` then pulled the
//     window back to the head every frame, swallowing the pan.
TEST_CASE ("Timeline view: Shift+wheel pans on EITHER axis, a visible step, and turns follow off")
{
    using namespace rrs::timeline_view;

    constexpr double sessionLength = 600.0;   // a 10-minute session
    const auto start = ViewState { .originSeconds = 300.0,
                                   .spanSeconds = 1.0,       // deepest zoom
                                   .followPlayhead = false };

    // 1. macOS axis: the wheel arrives on deltaX only (deltaY == 0). The old code
    //    produced exactly 0 s here — the "cannot scroll" report.
    const auto macNotch = wheelPanSeconds (start.spanSeconds, 0.039f, 0.0f, false);
    CHECK (macNotch != 0.0);
    CHECK (std::abs (macNotch) >= start.spanSeconds * 0.03);   // a VISIBLE slice
    CHECK (std::abs (macNotch) <= start.spanSeconds * 0.2);

    // 2. A vertical notch (Windows/Linux mice, and macOS without the shift swap)
    //    is the same visible slice, never a whole-screen jump.
    const auto windowsNotch = wheelPanSeconds (start.spanSeconds, 0.0f, 0.234f, false);
    CHECK (std::abs (windowsNotch) >= start.spanSeconds * 0.03);
    CHECK (std::abs (windowsNotch) <= start.spanSeconds * 0.2);

    // Trackpad (smooth) deltas stay proportional and smaller per event.
    const auto trackpad = wheelPanSeconds (start.spanSeconds, 0.0f, 0.01f, true);
    CHECK (trackpad != 0.0);
    CHECK (std::abs (trackpad) < std::abs (macNotch));

    // No movement at all for a zero gesture / a degenerate span.
    CHECK (wheelPanSeconds (start.spanSeconds, 0.0f, 0.0f, false) == 0.0);
    CHECK (wheelPanSeconds (0.0, 0.5f, 0.0f, false) == 0.0);

    // 3. Follow OFF: twenty notches walk the view a real distance and the flag is
    //    cleared (a still-following view would snap back to the head every frame).
    auto view = start;
    view.followPlayhead = true;
    const auto originBefore = view.originSeconds;

    for (int i = 0; i < 20; ++i)
        view = panByWheel (view, 0.0f, 0.039f, false, sessionLength);

    CHECK_FALSE (view.followPlayhead);
    CHECK (view.spanSeconds == doctest::Approx (start.spanSeconds));     // pan never zooms
    CHECK (std::abs (view.originSeconds - originBefore) >= 0.8);         // 20 notches of 600 s
    CHECK (view.originSeconds >= 0.0);

    // Panning walks the WHOLE session (origin is not clipped to a tiny window) and
    // clamps at both ends instead of running away. At the deepest zoom one notch is
    // a few percent of the 1 s view, so crossing a 10-minute session legitimately
    // takes many of them.
    auto out = start;
    auto previous = out.originSeconds;

    for (int i = 0; i < 20000; ++i)
    {
        out = panByWheel (out, 0.039f, 0.0f, false, sessionLength);
        REQUIRE (out.originSeconds >= previous);       // never stuck, never backwards
        previous = out.originSeconds;
    }

    CHECK (out.originSeconds > sessionLength * 0.95);   // reached the far end
    CHECK (out.originSeconds <= sessionLength * 1.05 - out.spanSeconds + 1.0e-6); // still clamped

    for (int i = 0; i < 20000; ++i)
        out = panByWheel (out, -0.039f, 0.0f, false, sessionLength);
    CHECK (out.originSeconds == doctest::Approx (0.0));

    // A pan that is already inside the session is reproduced EXACTLY (no hidden
    // re-clamp): the frame after the gesture must draw what the gesture asked for.
    const auto oneStep = panByWheel (start, 0.0f, 0.039f, false, sessionLength);
    CHECK (oneStep.originSeconds == doctest::Approx (start.originSeconds
                                                     + wheelPanSeconds (1.0, 0.0f, 0.039f, false)));
}

// Owner request 2026-12-14: the time axis used to move only with Shift+wheel, so a
// plain two-finger horizontal trackpad swipe (`deltaX`, no modifier) did nothing.
// The decision is pure (`wheelIntent`), and it must not change any other gesture.
TEST_CASE ("Timeline view: a plain horizontal swipe pans time, vertical keeps the lanes")
{
    using namespace rrs::timeline_view;

    constexpr bool cmd = true;
    constexpr bool shift = true;
    constexpr bool axis = true;
    constexpr bool lanes = true;
    constexpr bool off = false;

    // NEW: no modifier, horizontal swipe over the time axis (ruler or lane area).
    CHECK (wheelIntent (0.35f, 0.0f, off, off, axis, lanes) == WheelIntent::pan);
    CHECK (wheelIntent (0.35f, 0.02f, off, off, axis, lanes) == WheelIntent::pan);   // dx dominates
    CHECK (wheelIntent (-0.35f, 0.0f, off, off, axis, off) == WheelIntent::pan);     // over the ruler
    // The SAME swipe over the lanes is a time pan, NOT a vertical lane scroll.
    CHECK (wheelIntent (0.35f, 0.0f, off, off, axis, lanes) != WheelIntent::laneScroll);

    // A vertical swipe keeps scrolling the lanes, and over the RULER it does nothing.
    CHECK (wheelIntent (0.0f, 0.4f, off, off, axis, lanes) == WheelIntent::laneScroll);
    CHECK (wheelIntent (0.02f, 0.4f, off, off, axis, lanes) == WheelIntent::laneScroll);
    CHECK (wheelIntent (0.0f, 0.4f, off, off, axis, off) == WheelIntent::ignore);
    CHECK (wheelIntent (0.0f, 0.4f, off, off, off, off) == WheelIntent::ignore);     // outside

    // Unchanged modifiers: Cmd/Ctrl zooms, Shift pans on EITHER axis.
    CHECK (wheelIntent (0.0f, 0.4f, cmd, off, axis, lanes) == WheelIntent::zoom);
    CHECK (wheelIntent (0.35f, 0.0f, cmd, off, axis, lanes) == WheelIntent::zoom);
    CHECK (wheelIntent (0.0f, 0.4f, off, shift, axis, lanes) == WheelIntent::pan);
    CHECK (wheelIntent (0.35f, 0.0f, off, shift, axis, lanes) == WheelIntent::pan);

    // The dominant axis wins by absolute value; a TIE stays vertical (as before), so
    // an ambiguous gesture scrolls lanes instead of panning time by accident.
    CHECK (wheelIntent (0.3f, 0.3f, off, off, axis, lanes) == WheelIntent::laneScroll);
    CHECK (wheelIntent (0.3f, 0.3f, off, off, axis, off) == WheelIntent::ignore);
    CHECK (wheelIntent (0.31f, 0.3f, off, off, axis, lanes) == WheelIntent::pan);

    // No drift: a trackpad's sub-threshold `deltaX` (and an empty gesture) is not a pan.
    CHECK (wheelIntent (0.00005f, 0.0f, off, off, axis, lanes) == WheelIntent::ignore);
    CHECK (wheelIntent (-0.00005f, 0.0f, off, off, axis, lanes) == WheelIntent::ignore);
    CHECK (wheelIntent (0.0f, 0.0f, off, off, axis, lanes) == WheelIntent::ignore);
    CHECK (wheelIntent (0.0f, 0.0f, cmd, shift, axis, lanes) == WheelIntent::zoom); // modifiers keep their meaning

    // The pan itself is the EXISTING maths: a horizontal swipe pans by `deltaX` and
    // turns follow off — no second implementation to drift from Shift+wheel.
    auto view = ViewState { .originSeconds = 300.0, .spanSeconds = 60.0, .followPlayhead = true };
    const auto panned = panByWheel (view, 0.35f, 0.0f, true, 600.0);

    CHECK_FALSE (panned.followPlayhead);
    CHECK (panned.spanSeconds == doctest::Approx (view.spanSeconds));
    CHECK (panned.originSeconds > view.originSeconds);   // swipe right = later material
}

TEST_CASE ("Timeline view: the recording frame update keeps the span while the session grows")
{
    using namespace rrs::timeline_view;

    auto view = fitAll (60.0, true);
    CHECK (view.spanSeconds == doctest::Approx (60.0));

    // Simulate a 60 s take: every frame grows the session and moves the playhead.
    for (int frame = 0; frame < 600; ++frame)
    {
        const auto length = 60.0 + (double) frame * 0.1;     // session grows
        const auto playhead = 59.5 + (double) frame * 0.1;

        view = updateFrame (view, true, length, playhead);
        REQUIRE (view.spanSeconds == doctest::Approx (60.0));
        CHECK (view.originSeconds >= 0.0);
    }

    // After the stop nothing re-fits either.
    const auto stopped = updateFrame (view, true, 120.0, 120.0);
    CHECK (stopped.spanSeconds == doctest::Approx (60.0));
}

//==============================================================================
// Epic 8 phase 4 (E8-4.1): follow auto-scroll only while the transport rolls.
TEST_CASE ("timeline view: follow only runs while transport rolls")
{
    using namespace rrs::timeline_view;

    CHECK_FALSE (shouldFollowTransport (false, false, true));
    CHECK_FALSE (shouldFollowTransport (false, false, false));
    CHECK (shouldFollowTransport (true, false, true));
    CHECK (shouldFollowTransport (false, true, true));
    CHECK_FALSE (shouldFollowTransport (true, false, false));
    CHECK_FALSE (shouldFollowTransport (false, true, false));

    const auto view = zoomAt (fitAll (600.0, true), 4.0, 100.0, 600.0);
    REQUIRE (view.followPlayhead);

    // Stopped: a head far right does nothing.
    const auto stopped = followPlayheadIfRolling (view, false, false, 599.0, 600.0);
    CHECK (stopped == view);

    // Playing or recording: the window pans (span fixed).
    const auto playing = followPlayheadIfRolling (view, true, false, 599.0, 600.0);
    CHECK (playing.originSeconds > view.originSeconds);
    CHECK (playing.spanSeconds == doctest::Approx (view.spanSeconds));

    const auto recording = followPlayheadIfRolling (view, false, true, 599.0, 600.0);
    CHECK (recording.originSeconds > view.originSeconds);
    CHECK (recording.spanSeconds == doctest::Approx (view.spanSeconds));

    // Follow flag off: neither playing nor recording moves the window.
    auto noFollow = view;
    noFollow.followPlayhead = false;
    CHECK (followPlayheadIfRolling (noFollow, true, false, 599.0, 600.0) == noFollow);
    CHECK (followPlayheadIfRolling (noFollow, false, true, 599.0, 600.0) == noFollow);
}

TEST_CASE ("timeline view: stopped seek does not pan")
{
    using namespace rrs::timeline_view;

    // Zoomed-in view with follow ON (the default after a fit).
    auto view = zoomAt (fitAll (600.0, true), 4.0, 100.0, 600.0);
    REQUIRE (view.followPlayhead);

    const auto originBefore = view.originSeconds;
    const auto spanBefore = view.spanSeconds;

    // Stopped seeks all over the session leave the window exactly where it was.
    for (const double head : { 0.0, 50.0, 300.0, 599.0, 500.0 })
    {
        view = followPlayheadIfRolling (view, false, false, head, 600.0);
        CHECK (view.originSeconds == doctest::Approx (originBefore));
        CHECK (view.spanSeconds == doctest::Approx (spanBefore));
        CHECK (view.followPlayhead);
    }

    // Pressing play with the head near the right edge pans again.
    const auto rolling = followPlayheadIfRolling (view, true, false, 599.0, 600.0);
    CHECK (rolling.originSeconds > originBefore);
    CHECK (rolling.spanSeconds == doctest::Approx (spanBefore));
}

TEST_CASE ("Timeline view: ruler zoom buttons stop at the view limits and detect fit")
{
    using namespace rrs::timeline_view;

    CHECK (zoomButtonStep == doctest::Approx (1.25));

    const auto fitted = fitAll (600.0, false);
    CHECK (isFitView (fitted, 600.0));
    CHECK (isFitView (clamp (fitted, 600.0), 600.0));
    CHECK (canZoomIn (fitted, 600.0));

    // Zoom out with the button step until it stops at maxSpanSeconds.
    auto out = fitted;
    for (int i = 0; i < 200; ++i)
        out = zoomAt (out, 1.0 / zoomButtonStep, 300.0, 600.0);
    CHECK (out.spanSeconds == doctest::Approx (maxSpanSeconds (600.0)));
    CHECK_FALSE (canZoomOut (out, 600.0));

    // Zoom in until the 1 s floor.
    auto in = fitted;
    for (int i = 0; i < 200; ++i)
        in = zoomAt (in, zoomButtonStep, 300.0, 600.0);
    CHECK (in.spanSeconds == doctest::Approx (minViewSpanSeconds));
    CHECK_FALSE (canZoomIn (in, 600.0));
    CHECK_FALSE (isFitView (in, 600.0));

    // A 56-minute concert still fits (explicit exception to any 4 px/s floor).
    constexpr double longSession = 56.0 * 60.0;
    const auto longFit = clamp (fitAll (longSession, false), longSession);
    CHECK (isFitView (longFit, longSession));
    CHECK (longFit.spanSeconds == doctest::Approx (longSession));
    CHECK (canZoomIn (longFit, longSession));

    // Pixel-rate helper for the range verification (usable ruler width passed in).
    CHECK (pixelsPerSecond (longFit.spanSeconds, 1000) == doctest::Approx (1000.0 / 3360.0));
    CHECK (pixelsPerSecond (minViewSpanSeconds, 1000) == doctest::Approx (1000.0));
    CHECK (pixelsPerSecond (0.0, 1000) == 0.0);
    CHECK (pixelsPerSecond (60.0, 0) == 0.0);
}

//==============================================================================
// M8: the monitor limiter must NOT raise quiet material (the old juce limiter's
// makeup added ~+3.75 dB). -30 dBFS in -> -30 dBFS out (+/-0.5 dB).
TEST_CASE ("monitor limiter leaves below-ceiling material at unity (no makeup)")
{
    rrs::MonitorLimiter limiter;
    limiter.prepare (48000.0, 512, 2);
    limiter.setEnabled (true);
    limiter.setCeilingDb (-1.0f);

    constexpr int numSamples = 512;
    juce::AudioBuffer<float> buffer (2, numSamples);
    const auto quiet = juce::Decibels::decibelsToGain (-30.0f);

    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample (ch, i, quiet * (i % 2 == 0 ? 1.0f : -1.0f));

    limiter.process (buffer.getArrayOfWritePointers(), 2, numSamples);

    const auto outDb = juce::Decibels::gainToDecibels (buffer.getMagnitude (0, numSamples), -100.0f);
    INFO ("-30 dBFS in -> " << outDb << " dBFS");
    CHECK (std::abs (outDb + 30.0f) < 0.5f);
}

//==============================================================================
// B1: a device channel that is not open hands a NULL pointer; the limiter must
// skip it (no deref/crash) and still limit the valid channels.
TEST_CASE ("monitor limiter skips NULL channel pointers (unopened device channels)")
{
    rrs::MonitorLimiter limiter;
    limiter.prepare (48000.0, 256, 2);
    limiter.setEnabled (true);
    limiter.setCeilingDb (-1.0f);

    constexpr int numSamples = 256;
    juce::AudioBuffer<float> left (1, numSamples);
    juce::AudioBuffer<float> right (1, numSamples);
    const auto overload = juce::Decibels::decibelsToGain (12.0f);

    for (int i = 0; i < numSamples; ++i)
    {
        left.setSample (0, i, overload * (i % 2 == 0 ? 1.0f : -1.0f));
        right.setSample (0, i, 0.25f);
    }

    float* channels[2] = { left.getWritePointer (0), nullptr };
    limiter.process (channels, 2, numSamples);

    CHECK (juce::Decibels::gainToDecibels (left.getMagnitude (0, numSamples)) <= -0.5f);
    CHECK (right.getMagnitude (0, numSamples) == doctest::Approx (0.25f));
}

//==============================================================================
// R4-3: the MONITOR limiter holds an overload at its ceiling; disabling it lets the
TEST_CASE ("monitor limiter: +12 dB overload is held at -1 dBFS and reports gain reduction")
{
    rrs::MonitorLimiter limiter;
    limiter.prepare (48000.0, 512, 2);
    limiter.setEnabled (true);
    limiter.setCeilingDb (-1.0f);

    constexpr int numSamples = 512;
    juce::AudioBuffer<float> buffer (2, numSamples);
    const auto overload = juce::Decibels::decibelsToGain (12.0f);   // +12 dBFS

    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample (ch, i, overload * (i % 2 == 0 ? 1.0f : -1.0f));

    float peak = 0.0f;
    float gr = 0.0f;

    // Prime the limiter (its first block only settles the detectors) then measure.
    for (int block = 0; block < 8; ++block)
    {
        // Re-fill every block: re-processing the limiter's own output would keep
        // attenuating it and the test would measure that, not the limiter.
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, overload * (i % 2 == 0 ? 1.0f : -1.0f));

        limiter.process (buffer.getArrayOfWritePointers(), 2, numSamples);
        peak = buffer.getMagnitude (0, numSamples);
        gr = juce::jmax (gr, limiter.getAndClearGainReductionDb());
    }

    const auto peakDb = juce::Decibels::gainToDecibels (peak, -100.0f);
    INFO ("peak " << peakDb << " dBFS, GR " << gr << " dB");
    CHECK (peakDb <= -0.5f);                 // never above the -1 dBTP ceiling area
    CHECK (peakDb >= -3.0f);                 // ...and not gated to silence
    CHECK (gr > 1.0f);

    // Disabled: transparent.
    limiter.setEnabled (false);
    buffer.clear();

    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample (ch, i, 0.5f);

    limiter.process (buffer.getArrayOfWritePointers(), 2, numSamples);
    CHECK (buffer.getMagnitude (0, numSamples) == doctest::Approx (0.5f));
}

//==============================================================================
// R4-4 smoke: the indices that reach StemsExport::start() are exactly the checked
// tracks (logic separated from the dialog component).
TEST_CASE ("stem selection: checked tracks map to export indices")
{
    using namespace rrs::stem_select;

    std::vector<bool> toggles { true, false, true };
    CHECK (selectedIndices (toggles) == std::vector<int> { 0, 2 });

    setAll (toggles, false);
    CHECK (selectedIndices (toggles).empty());

    setAll (toggles, true);
    CHECK (selectedIndices (toggles).size() == 3u);

    CHECK (selectedIndices ({}).empty());
}

//==============================================================================
// Epic 9 markup: the Markup panel's list logic (P1/P4) as pure functions. The GUI
// panel and the engine-side authoring are covered elsewhere; here only what can be
// checked without a session — ordering, the time format/parse round trip and the
// validation the inline editors use.
namespace
{
    rrs::markers::Entry markerEntry (int id, const juce::String& name, double start)
    {
        rrs::markers::Entry entry;
        entry.markerId = id;
        entry.name = name;
        entry.startSeconds = start;
        entry.endSeconds = start;
        return entry;
    }

    rrs::markers::Entry regionEntry (int id, const juce::String& name, double start, double end)
    {
        rrs::markers::Entry entry = markerEntry (id, name, start);
        entry.isRegion = true;
        entry.endSeconds = end;
        return entry;
    }
}

TEST_CASE ("marker list: rows are sorted by time, a point shows no duration and a region does")
{
    using namespace rrs::markers;

    const std::vector<Entry> markers {
        regionEntry (7, "Song B", 120.5, 155.25),
        markerEntry (3, "Intro", 5.0),
        markerEntry (9, "Break", 60.0)
    };

    const auto rows = buildRows (markers);

    REQUIRE (rows.size() == 3u);
    CHECK (rows[0].markerId == 3);
    CHECK (rows[1].markerId == 9);
    CHECK (rows[2].markerId == 7);

    // P1: the time column is the formatted start, in the playhead's format.
    CHECK (rows[0].timeText == "00:05.000");
    CHECK (rows[1].timeText == "01:00.000");
    CHECK (rows[2].timeText == "02:00.500");

    // A point marker has no duration to show; the engine's one-sample end is not
    // turned into a "00:00.020" row.
    CHECK_FALSE (rows[0].isRegion);
    CHECK (rows[0].lengthSeconds == doctest::Approx (0.0));
    CHECK (rows[0].lengthText.isEmpty());

    // A region reports its span, both as a number and as a formatted column.
    CHECK (rows[2].isRegion);
    CHECK (rows[2].endSeconds == doctest::Approx (155.25));
    CHECK (rows[2].lengthSeconds == doctest::Approx (34.75));
    CHECK (rows[2].lengthText == "00:34.750");
}

TEST_CASE ("marker list: rows are ordered by (time, marker id), not by input order")
{
    using namespace rrs::markers;

    // Equal start times: the marker ID breaks the tie, so the order is total and does
    // not depend on what `getMarkers()` (position-only ordering) handed in.
    const std::vector<Entry> sameTime {
        markerEntry (13, "Third in", 30.0),
        markerEntry (11, "First in", 30.0),
        markerEntry (12, "Second in", 30.0)
    };

    const auto tied = buildRows (sameTime);
    REQUIRE (tied.size() == 3u);
    CHECK (tied[0].markerId == 11);
    CHECK (tied[1].markerId == 12);
    CHECK (tied[2].markerId == 13);

    // Mixed: time wins, and only the tie inside 30.0 falls back to the ID.
    const std::vector<Entry> mixed {
        markerEntry (13, "Late A", 30.0),
        markerEntry (11, "Early", 10.0),
        markerEntry (12, "Late B", 30.0)
    };

    const auto rows = buildRows (mixed);
    REQUIRE (rows.size() == 3u);
    CHECK (rows[0].markerId == 11);
    CHECK (rows[1].markerId == 12);
    CHECK (rows[2].markerId == 13);
}

TEST_CASE ("marker list: negative times are clamped and an empty list stays empty")
{
    using namespace rrs::markers;

    CHECK (buildRows ({}).empty());

    const auto rows = buildRows ({ markerEntry (1, "Below zero", -3.5) });
    REQUIRE (rows.size() == 1u);
    CHECK (rows[0].startSeconds == doctest::Approx (0.0));
    CHECK (rows[0].timeText == "00:00.000");
}

TEST_CASE ("marker list: the time format is the playhead's, and parsing it back round-trips")
{
    using namespace rrs::markers;

    // The playhead label is `%02d:%02d.%03d` (MainComponent::formatTime): MM:SS.mmm,
    // and an H:MM:SS.mmm form once the value passes an hour (the concert is 3.5 h).
    CHECK (format (0.0) == "00:00.000");
    CHECK (format (5.25) == "00:05.250");
    CHECK (format (65.4) == "01:05.400");
    CHECK (format (3599.999) == "59:59.999");
    CHECK (format (3600.0) == "1:00:00.000");
    CHECK (format (3725.5) == "1:02:05.500");
    CHECK (format (-4.0) == "00:00.000"); // clamped, never "-00:00.000"

    // The real concert length (12 649.788 s, §3 of the handoff) keeps its milliseconds.
    CHECK (format (12649.788) == "3:30:49.788");

    for (const double seconds : { 0.0, 1.0, 5.25, 65.4, 599.999, 3599.999, 3600.0, 3725.5, 12649.788 })
    {
        const auto parsed = parseTime (format (seconds));
        INFO ("input " << seconds << " -> \"" << format (seconds) << "\"");
        REQUIRE (parsed.ok);
        CHECK (parsed.seconds == doctest::Approx (seconds).epsilon (1.0e-9));
    }
}

TEST_CASE ("marker list: parsing accepts seconds and both colon forms, and refuses garbage")
{
    using namespace rrs::markers;

    // Bare seconds.
    CHECK (parseTime ("0").seconds == doctest::Approx (0.0));
    CHECK (parseTime ("125").seconds == doctest::Approx (125.0));
    CHECK (parseTime ("  12.25  ").seconds == doctest::Approx (12.25));

    // MM:SS[.mmm] and HH:MM:SS[.mmm], with and without the fraction.
    CHECK (parseTime ("01:05").seconds == doctest::Approx (65.0));
    CHECK (parseTime ("01:05.4").seconds == doctest::Approx (65.4));
    CHECK (parseTime ("1:02:05.5").seconds == doctest::Approx (3725.5));

    // Everything else is an error with a reason, never a silent 0.
    for (const auto* text : { "", "   ", "abc", "1:2:3:4", "-5", "-1:00", "01:75", "01:05.",
                              ".5", "1..2", "1:2.", "5m", "1,5", ":30", "30:" })
    {
        const auto parsed = parseTime (juce::String (text));
        INFO ("input \"" << text << "\"");
        CHECK_FALSE (parsed.ok);
        CHECK (parsed.error.isNotEmpty());
    }
}

TEST_CASE ("marker list: a name is trimmed, may not be empty and has a length limit")
{
    using namespace rrs::markers;

    const auto empty = checkName ("   ");
    CHECK_FALSE (empty.ok);
    CHECK (empty.error.isNotEmpty());

    const auto ok = checkName ("  Song 1  ");
    REQUIRE (ok.ok);
    CHECK (ok.value == "Song 1");

    const auto atLimit = checkName (juce::String::repeatedString ("a", maxNameLength));
    CHECK (atLimit.ok);

    const auto overLimit = checkName (juce::String::repeatedString ("a", maxNameLength + 1));
    CHECK_FALSE (overLimit.ok);
    CHECK (overLimit.error.isNotEmpty());

    // M3: an UNCHANGED name is always accepted — a cm label longer than the panel's
    // limit must be re-savable as-is (renaming is not required to edit its time).
    const auto imported = "  " + juce::String::repeatedString ("b", maxNameLength + 10) + "  ";
    const auto keptLong = checkName (imported, imported.trim());
    REQUIRE (keptLong.ok);
    CHECK (keptLong.value == imported.trim());

    // ...but a NEW long name is still refused (the exemption is for the same name).
    CHECK_FALSE (checkName (juce::String::repeatedString ("b", maxNameLength + 1),
                            "Some other name")
                     .ok);

    // A long name that is only changed in whitespace counts as unchanged.
    CHECK (checkName (imported.trim(), imported).ok);
}

TEST_CASE ("marker list: a region needs at least one sample of span (P3)")
{
    using namespace rrs::markers;

    const double sr = 48000.0;
    CHECK_FALSE (isUsableRegionSpan (10.0, 10.0, sr));          // empty selection
    CHECK_FALSE (isUsableRegionSpan (10.0, 10.0 + 1.0e-9, sr)); // below one sample
    // M1: the gate is "rounds to >= 1 sample", the same arithmetic Session::addRegion
    // uses — 0.6 samples rounds to 1 (usable in BOTH places), 0.4 rounds to 0 (neither).
    CHECK_FALSE (isUsableRegionSpan (10.0, 10.0 + 0.4 / sr, sr));
    CHECK (isUsableRegionSpan (10.0, 10.0 + 0.6 / sr, sr));
    CHECK (isUsableRegionSpan (10.0, 10.0 + 1.0 / sr, sr));     // exactly one sample
    CHECK (isUsableRegionSpan (12.0, 10.0, sr));                // reversed bounds are still a span
    CHECK_FALSE (isUsableRegionSpan (10.0, 11.0, 0.0));         // no rate, no span
}

// F4 (review C2): the P5 decision is a pure predicate, so every branch is testable
// without a keyboard/focus (the integration test can only reach the negative branch).
TEST_CASE ("marker list: the Delete gate is a pure predicate over every condition")
{
    using namespace rrs::markers;

    // All conditions satisfied: both accepted keys are taken.
    CHECK (shouldTakeDelete (DeleteKeyKind::deleteForward, true, true, false, false));
    CHECK (shouldTakeDelete (DeleteKeyKind::backspace, true, true, false, false));

    // A modified key is never ours (Cmd/Ctrl+Delete is "remove track"), even when
    // everything else would allow it.
    CHECK_FALSE (shouldTakeDelete (DeleteKeyKind::deleteForward, true, true, false, true));
    CHECK_FALSE (shouldTakeDelete (DeleteKeyKind::backspace, true, true, false, true));

    // Any other key is declined.
    CHECK_FALSE (shouldTakeDelete (DeleteKeyKind::none, true, true, false, false));

    // The panel must OWN the focus (otherwise the key reaches the clip shortcuts).
    CHECK_FALSE (shouldTakeDelete (DeleteKeyKind::deleteForward, false, true, false, false));

    // The text editor owns Delete while a value is being typed.
    CHECK_FALSE (shouldTakeDelete (DeleteKeyKind::deleteForward, true, true, true, false));

    // Nothing selected: not ours either.
    CHECK_FALSE (shouldTakeDelete (DeleteKeyKind::deleteForward, true, false, false, false));

    // Every single unmet condition blocks on its own (the gate is a conjunction).
    CHECK_FALSE (shouldTakeDelete (DeleteKeyKind::none, false, false, true, true));
}

// C3 (audit copy): `notes.json` gained `importMarkers` + `markersWrittenAt`. A file
// written before those existed must still read (missing keys -> empty), and the new
// fields must round-trip.
TEST_CASE ("studio notes: an older notes.json without the marker fields still reads (C3)")
{
    using rrs::StudioProject;

    const auto old = juce::JSON::parse (juce::String (
        "{ \"version\": 1, \"sourceKind\": \"concert-project\", \"slug\": \"old\", "
        "\"markers\": [ { \"id\": \"m-1\", \"kind\": \"point\", \"label\": \"A\" } ] }"));

    StudioProject::Notes notes;
    juce::String error;
    REQUIRE (StudioProject::Notes::fromVar (old, notes, error));
    CHECK (error.isEmpty());
    REQUIRE (notes.markers.size() == 1);
    CHECK (notes.importMarkers.isEmpty());
    CHECK (notes.markersWrittenAt.isEmpty());

    notes.importMarkers.add (juce::var (new juce::DynamicObject()));
    notes.markersWrittenAt = "2026-12-13T10:00:00Z";

    StudioProject::Notes reread;
    REQUIRE (StudioProject::Notes::fromVar (notes.toVar(), reread, error));
    CHECK (reread.markers.size() == 1);
    CHECK (reread.importMarkers.size() == 1);
    CHECK (reread.markersWrittenAt == "2026-12-13T10:00:00Z");
}

//==============================================================================
// Per-region mix scenes: the group key is pure and the recipe-level `scenes[]`
// wrapper is strictly validated with the same parser as the recipe body.
TEST_CASE ("region group key: prefix before the first dash separator")
{
    using namespace rrs::mixscene;

    const auto emDash = juce::String::charToString ((juce::juce_wchar) 0x2014);

    CHECK (regionGroupKey ("Song A - Intro") == "Song A");
    CHECK (regionGroupKey ("  Song A  -  Intro  ") == "Song A");
    CHECK (regionGroupKey ("Song A " + emDash + " Intro") == "Song A");
    CHECK (regionGroupKey ("Song A - Intro - Part 2") == "Song A");
    CHECK (regionGroupKey ("Song A " + emDash + " Intro - Part 2") == "Song A");
    CHECK (regionGroupKey ("Intro - Part 2") == "Intro");
    CHECK (regionGroupKey ("No separator") == "");
    CHECK (regionGroupKey ("") == "");
    CHECK (regionGroupKey (" - Intro") == "");
    CHECK (regionGroupKey (juce::String (emDash) + " Intro") == "");
}

TEST_CASE ("mix recipe scenes: strict regions, bodies, duplicates and scan need")
{
    using namespace rrs::mixrecipe;

    const std::vector<SceneRegion> regions { { 11, "Song A - Intro" },
                                              { 22, "Song B - Verse" } };
    Recipe recipe;
    juce::String error;

    const auto valid = R"({
        "version": 1,
        "masterGainDb": -3.0,
        "scenes": [
            { "region": 1,
              "scene": { "version": 1,
                         "tracks": [ { "index": 1, "gainDb": -12.0 } ] } },
            { "region": "Song B - Verse",
              "scene": { "version": 1,
                         "plugins": [ { "trackIndex": 1, "builtin": "reverb",
                                        "params": { "wet level": 0.2 } } ] } }
        ]
    })";

    REQUIRE (parse (valid, 2, recipe, error, regions));
    INFO (error.toStdString());
    REQUIRE (recipe.scenes.size() == 2);
    CHECK (recipe.scenes[0].markerId == 11);
    CHECK (recipe.scenes[0].region == "1");
    CHECK (recipe.scenes[0].scene != nullptr);
    REQUIRE (recipe.scenes[0].scene->tracks.size() == 1);
    CHECK (recipe.scenes[0].scene->tracks[0].gainDb == doctest::Approx (-12.0));
    CHECK (recipe.scenes[1].markerId == 22);
    CHECK (recipe.scenes[1].region == "Song B - Verse");
    REQUIRE (recipe.scenes[1].scene != nullptr);
    REQUIRE (recipe.scenes[1].scene->plugins.size() == 1);
    CHECK (recipe.scenes[1].scene->plugins[0].plugin.builtin == "reverb");
    CHECK_FALSE (needsPluginScan (recipe));

    // The base recipe fields still parse alongside scenes.
    REQUIRE (recipe.masterGainDb.has_value());
    CHECK (*recipe.masterGainDb == doctest::Approx (-3.0));

    auto rejects = [&regions] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;
        const auto accepted = parse (json, 2, ignored, message, regions);
        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    // Unknown region by 1-based index and by label.
    rejects (R"({ "version": 1, "scenes": [ { "region": 3,
                 "scene": { "version": 1 } } ] })", "scenes[0].region");
    rejects (R"({ "version": 1, "scenes": [ { "region": "Nope",
                 "scene": { "version": 1 } } ] })", "unknown region");
    rejects (R"({ "version": 1, "scenes": [ { "region": 0,
                 "scene": { "version": 1 } } ] })", "1-based");
    rejects (R"({ "version": 1, "scenes": [ { "region": true,
                 "scene": { "version": 1 } } ] })", "scenes[0].region");
    rejects (R"({ "version": 1, "scenes": [ { "scene": { "version": 1 } } ] })",
             "scenes[0].region");

    // A broken scene body reports the body error under scenes[i].scene.
    rejects (R"({ "version": 1, "scenes": [ { "region": 1,
                 "scene": { "version": 1, "tracks": [ { "index": 1, "gainDb": "loud" } ] } } ] })",
             "scenes[0].scene");
    rejects (R"({ "version": 1, "scenes": [ { "region": 1, "scene": { } } ] })",
             "scenes[0].scene: version");
    rejects (R"({ "version": 1, "scenes": [ { "region": 1, "scene": 5 } ] })",
             "scenes[0].scene: must be an object");
    rejects (R"({ "version": 1, "scenes": [ { "region": 1,
                 "scene": { "version": 1, "scenes": [] } } ] })",
             "scenes[0].scene: unknown key");
    rejects (R"({ "version": 1, "scenes": [ { "region": 1 } ] })",
             "scenes[0].scene");
    rejects (R"({ "version": 1, "scenes": {} })", "must be an array");

    // Duplicates (by index and by label of the same region) are refused.
    rejects (R"({ "version": 1, "scenes": [
                 { "region": 1, "scene": { "version": 1 } },
                 { "region": 1, "scene": { "version": 1 } } ] })", "duplicate");
    rejects (R"({ "version": 1, "scenes": [
                 { "region": 1, "scene": { "version": 1 } },
                 { "region": "Song A - Intro", "scene": { "version": 1 } } ] })", "duplicate");

    // No regions supplied: any scene target is unknown.
    {
        Recipe ignored;
        juce::String message;
        CHECK_FALSE (parse (R"({ "version": 1, "scenes": [ { "region": 1,
                             "scene": { "version": 1 } } ] })", 2, ignored, message));
        CHECK (message.containsIgnoreCase ("scenes[0].region"));
    }

    // A scene naming an EXTERNAL plugin requires the plugin scan.
    {
        Recipe scanRecipe;
        juce::String scanError;
        REQUIRE (parse (R"({ "version": 1, "scenes": [ { "region": 1,
                         "scene": { "version": 1, "plugins": [
                             { "trackIndex": 1, "vendor": "V", "name": "N" } ] } } ] })",
                        2, scanRecipe, scanError, regions));
        CHECK (needsPluginScan (scanRecipe));
    }

    // parseScene refuses nested scenes.
    {
        Recipe body;
        juce::String bodyError;
        CHECK_FALSE (parseScene (R"({ "version": 1, "scenes": [] })", 2, body, bodyError));
        CHECK (bodyError.containsIgnoreCase ("unknown key"));
    }
}

// C2: clip plugin instances in recipe v2 (`clipPlugins[]`) — schema, mutual
// exclusion, clipId/track validation, per-clip ordinal/duplicate semantics, the
// toJson version rule and the scan predicate.
TEST_CASE ("mix recipe v2: clipPlugins schema, duplicates, writer rule and scan need")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 3;
    Recipe recipe;
    juce::String error;

    // --- valid: builtin + params and external + ordinal/state on the same clip --
    {
        const auto json = R"({
            "version": 2,
            "clipPlugins": [
                { "trackIndex": 2, "clipId": "  clip-A  ", "builtin": "lowpass",
                  "params": { "frequency": 120.5 } },
                { "trackIndex": 2, "clipId": "clip-A", "vendor": "V", "name": "N",
                  "optional": true, "ordinal": 1, "state": "AQIDBA==" },
                { "trackIndex": 2, "clipId": "clip-B", "vendor": "V", "name": "N" }
            ]
        })";

        INFO (error.toStdString());
        REQUIRE (parse (json, numTracks, recipe, error));
        CHECK (recipe.version == 2);
        REQUIRE (recipe.clipPlugins.size() == 3);

        const auto& builtin = recipe.clipPlugins[0];
        CHECK (builtin.trackIndex == 2);
        CHECK (builtin.clipId == "clip-A");
        CHECK (builtin.plugin.isBuiltin());
        CHECK (builtin.plugin.builtin == "lowpass");
        REQUIRE (builtin.plugin.params.size() == 1);
        CHECK (builtin.plugin.params[0].first == "frequency");
        CHECK (builtin.plugin.params[0].second == doctest::Approx (120.5));

        const auto& external = recipe.clipPlugins[1];
        CHECK (external.clipId == "clip-A");
        CHECK_FALSE (external.plugin.isBuiltin());
        CHECK (external.plugin.vendor == "V");
        CHECK (external.plugin.name == "N");
        CHECK (external.plugin.optional);
        CHECK (external.plugin.ordinal.specified);
        CHECK (external.plugin.ordinal.value == 1);
        CHECK (external.plugin.state == "AQIDBA==");

        const auto& implicit = recipe.clipPlugins[2];
        CHECK (implicit.clipId == "clip-B");
        CHECK_FALSE (implicit.plugin.ordinal.specified);
        CHECK (implicit.plugin.ordinal.value == 0);   // own clip scope starts at 0
    }

    // --- implicit ordinals are per clip and skip explicitly occupied slots ------
    {
        const auto json = R"({
            "version": 2,
            "clipPlugins": [
                { "trackIndex": 1, "clipId": "c1", "vendor": "V", "name": "A" },
                { "trackIndex": 1, "clipId": "c1", "vendor": "V", "name": "B", "ordinal": 0 },
                { "trackIndex": 1, "clipId": "c1", "vendor": "V", "name": "C" },
                { "trackIndex": 1, "clipId": "c2", "vendor": "V", "name": "A" }
            ]
        })";

        Recipe mixed;
        REQUIRE (parse (json, numTracks, mixed, error));
        REQUIRE (mixed.clipPlugins.size() == 4);
        // Explicit ordinal 0 reserves its slot, so the implicits skip it.
        CHECK_FALSE (mixed.clipPlugins[0].plugin.ordinal.specified);
        CHECK (mixed.clipPlugins[0].plugin.ordinal.value == 1);
        CHECK (mixed.clipPlugins[1].plugin.ordinal.specified);
        CHECK (mixed.clipPlugins[1].plugin.ordinal.value == 0);
        CHECK_FALSE (mixed.clipPlugins[2].plugin.ordinal.specified);
        CHECK (mixed.clipPlugins[2].plugin.ordinal.value == 2);
        CHECK_FALSE (mixed.clipPlugins[3].plugin.ordinal.specified);
        CHECK (mixed.clipPlugins[3].plugin.ordinal.value == 0);
    }

    auto rejects = [&] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;

        const auto accepted = parse (json, numTracks, ignored, message);

        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    // v1 stays strict: clipPlugins is a v2-only field.
    rejects (R"({ "version": 1, "clipPlugins": [] })", "version 2");
    rejects (R"({ "version": 1, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "lowpass" } ] })", "version 2");
    rejects (R"({ "version": 2, "clipPlugins": {} })", "must be an array");
    rejects (R"({ "version": 2, "clipPlugins": [ 5 ] })", "must be an object");

    // Required addressing fields.
    rejects (R"({ "version": 2, "clipPlugins": [ { "clipId": "c",
                 "builtin": "lowpass" } ] })", "trackIndex");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 0, "clipId": "c",
                 "builtin": "lowpass" } ] })", "1-based");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 4, "clipId": "c",
                 "builtin": "lowpass" } ] })", "outside 1 .. 3");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1,
                 "builtin": "lowpass" } ] })", "clipId");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": 7,
                 "builtin": "lowpass" } ] })", "string");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "",
                 "builtin": "lowpass" } ] })", "empty");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "  ",
                 "builtin": "lowpass" } ] })", "empty");

    // Mutual exclusion / unknown keys / validation reuse.
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "lowpass", "vendor": "V", "name": "N" } ] })", "cannot be combined");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "lowpass", "ordinal": 0 } ] })", "external");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "lowpass", "state": "AQIDBA==" } ] })", "external");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "nope" } ] })", "unknown built-in");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "vendor": "V", "name": "N", "params": { "x": 1 } } ] })", "only a built-in");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "vendor": "V", "name": "N", "state": "" } ] })", "empty");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "vendor": "V", "name": "N", "state": "AA=A" } ] })", "invalid");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "vendor": "V", "name": "N", "state": "2097153." } ] })", "too large");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "vendor": "V", "name": "N", "ordinal": -1 } ] })", "non-negative");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "vendor": "V", "name": "N", "bogus": 1 } ] })", "unknown key");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "lowpass", "params": { "frequency": "high" } } ] })", "not a number");

    // Duplicate semantics: per (track, clipId) scope.
    rejects (R"({ "version": 2, "clipPlugins": [
                 { "trackIndex": 1, "clipId": "c1", "vendor": "V", "name": "N" },
                 { "trackIndex": 1, "clipId": "c1", "vendor": "V", "name": "N" } ] })",
             "duplicate");
    rejects (R"({ "version": 2, "clipPlugins": [
                 { "trackIndex": 1, "clipId": "c1", "vendor": "V1", "name": "N1", "ordinal": 0 },
                 { "trackIndex": 1, "clipId": "c1", "vendor": "V2", "name": "N2", "ordinal": 0 } ] })",
             "duplicate");
    {
        // Same identity on another clip or another track is NOT a duplicate.
        Recipe other;
        REQUIRE (parse (R"({ "version": 2, "clipPlugins": [
                    { "trackIndex": 1, "clipId": "c1", "vendor": "V", "name": "N" },
                    { "trackIndex": 1, "clipId": "c2", "vendor": "V", "name": "N" },
                    { "trackIndex": 2, "clipId": "c1", "vendor": "V", "name": "N" } ] })",
                        numTracks, other, error));
        CHECK (other.clipPlugins.size() == 3);
    }

    // --- needsPluginScan: builtin-only clip plugins need no scan ----------------
    {
        Recipe builtinClip;
        builtinClip.version = 2;
        ClipPluginEntry entry;
        entry.trackIndex = 1;
        entry.clipId = "c";
        entry.plugin.builtin = "lowpass";
        builtinClip.clipPlugins.push_back (entry);
        CHECK_FALSE (needsPluginScan (builtinClip));

        auto externalClip = builtinClip;
        externalClip.clipPlugins[0].plugin.builtin.clear();
        externalClip.clipPlugins[0].plugin.vendor = "V";
        externalClip.clipPlugins[0].plugin.name = "N";
        CHECK (needsPluginScan (externalClip));
    }

    // --- writer: clipPlugins force version 2; round-trips through the parser ----
    {
        Recipe withClip;
        withClip.version = 1;   // writer decides by content, not the field
        ClipPluginEntry builtin;
        builtin.trackIndex = 2;
        builtin.clipId = "clip-1";
        builtin.plugin.builtin = "lowpass";
        builtin.plugin.params.emplace_back ("frequency", 200.0);
        withClip.clipPlugins.push_back (builtin);

        ClipPluginEntry external;
        external.trackIndex = 2;
        external.clipId = "clip-1";
        external.plugin.vendor = "V";
        external.plugin.name = "N";
        external.plugin.ordinal = 0;
        withClip.clipPlugins.push_back (external);

        const auto json = toJson (withClip);
        CHECK (json.contains ("\"version\": 2"));
        CHECK (json.contains ("\"clipPlugins\""));
        CHECK (json.contains ("\"clipId\": \"clip-1\""));
        CHECK (json.contains ("\"ordinal\": 0"));

        Recipe reparsed;
        REQUIRE (parse (json, numTracks, reparsed, error));
        INFO (error.toStdString());
        REQUIRE (reparsed.clipPlugins.size() == 2);
        CHECK (reparsed.clipPlugins[0].plugin.builtin == "lowpass");
        CHECK (reparsed.clipPlugins[0].plugin.params.size() == 1);
        CHECK (reparsed.clipPlugins[0].plugin.params[0].second == doctest::Approx (200.0));
        CHECK (reparsed.clipPlugins[1].plugin.ordinal.specified);
        CHECK (reparsed.clipPlugins[1].plugin.ordinal.value == 0);
    }

    // A builtin-only recipe WITHOUT clipPlugins stays a v1 document.
    {
        Recipe plainBuiltin;
        PluginRef reverb;
        reverb.builtin = "reverb";
        plainBuiltin.plugins.push_back ({ 1, reverb });
        CHECK (toJson (plainBuiltin).contains ("\"version\": 1"));
    }

    // C1 minor: a v2 document with an EXPLICIT `ordinal: 0` must round-trip as v2
    // and keep its explicit ordinal instead of rewriting to v1 and dropping it.
    {
        Recipe explicitZero;
        REQUIRE (parse (R"({ "version": 2, "plugins": [
                    { "trackIndex": 1, "vendor": "V", "name": "N", "ordinal": 0 } ] })",
                        numTracks, explicitZero, error));
        REQUIRE (explicitZero.plugins.size() == 1);
        CHECK (explicitZero.plugins[0].plugin.ordinal.specified);
        CHECK (explicitZero.plugins[0].plugin.ordinal.value == 0);

        const auto json = toJson (explicitZero);
        CHECK (json.contains ("\"version\": 2"));
        CHECK (json.contains ("\"ordinal\": 0"));

        Recipe reparsed;
        REQUIRE (parse (json, numTracks, reparsed, error));
        REQUIRE (reparsed.plugins.size() == 1);
        CHECK (reparsed.plugins[0].plugin.ordinal.specified);
        CHECK (reparsed.plugins[0].plugin.ordinal.value == 0);
    }
}

// C2 review fixes: built-in clip entries may be optional (capture marks ALL clip
// targets optional), the writer normalises implicit ordinals before emitting a v2
// document, and the scan predicate shared by apply and the CLI pre-scan.
TEST_CASE ("mix recipe v2: clipPlugins writer normalises implicit ordinals and scan predicate")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 2;
    juce::String error;

    // Built-in clip entries accept `optional: true` (see capture).
    {
        Recipe parsed;
        REQUIRE (parse (R"({ "version": 2, "clipPlugins": [
                    { "trackIndex": 1, "clipId": "c", "builtin": "lowpass",
                      "optional": true } ] })",
                        numTracks, parsed, error));
        REQUIRE (parsed.clipPlugins.size() == 1);
        CHECK (parsed.clipPlugins[0].plugin.isBuiltin());
        CHECK (parsed.clipPlugins[0].plugin.optional);
    }

    // A hand-built Recipe with several implicit external clip entries must not write
    // duplicate `ordinal: 0` (clipPlugins force v2, where the writer emits ordinal).
    {
        Recipe implicit;
        implicit.version = 2;
        ClipPluginEntry first;
        first.trackIndex = 1;
        first.clipId = "c";
        first.plugin.vendor = "V";
        first.plugin.name = "A";
        ClipPluginEntry second = first;
        second.plugin.name = "B";
        implicit.clipPlugins = { first, second };

        const auto json = toJson (implicit);
        CHECK (json.contains ("\"version\": 2"));
        CHECK (json.contains ("\"ordinal\": 1"));

        Recipe parsed;
        REQUIRE (parseScene (json, numTracks, parsed, error));
        INFO (error.toStdString());
        REQUIRE (parsed.clipPlugins.size() == 2);
        CHECK (parsed.clipPlugins[0].plugin.ordinal.value == 0);
        CHECK (parsed.clipPlugins[1].plugin.ordinal.value == 1);
        CHECK (parsed.clipPlugins[0].plugin.name == "A");
        CHECK (parsed.clipPlugins[1].plugin.name == "B");
    }

    // Shared scan predicate (MixRecipeApply + main.cpp scene pre-scan).
    {
        struct Identity
        {
            juce::String vendor, name;
            int index = 0;
            bool missing = false;
        };

        PluginRef a;
        a.vendor = "V";
        a.name = "A";
        a.ordinal = 0;
        PluginRef b;
        b.vendor = "V";
        b.name = "B";
        b.ordinal = 1;
        std::vector<const PluginRef*> refs { &a, &b };

        CHECK (externalScopeNeedsInsert (refs, std::vector<Identity> {}));
        CHECK_FALSE (externalScopeNeedsInsert (
            refs, std::vector<Identity> { { "V", "A", 0, false }, { "V", "B", 1, false } }));

        // [A] + A(0), A(1): the second instance is a planned insert.
        PluginRef a0;
        a0.vendor = "V";
        a0.name = "A";
        a0.ordinal = 0;
        PluginRef a1;
        a1.vendor = "V";
        a1.name = "A";
        a1.ordinal = 1;
        std::vector<const PluginRef*> sameIdentity { &a0, &a1 };
        CHECK (externalScopeNeedsInsert (
            sameIdentity, std::vector<Identity> { { "V", "A", 0, false } }));
        CHECK_FALSE (externalScopeNeedsInsert (
            std::vector<const PluginRef*> { &a0 },
            std::vector<Identity> { { "V", "A", 0, false } }));

        // Built-ins and built-in-only clip entries never need a scan.
        PluginRef builtin;
        builtin.builtin = "lowpass";
        CHECK_FALSE (externalScopeNeedsInsert (
            std::vector<const PluginRef*> { &builtin }, std::vector<Identity> {}));
    }

    // v2 master built-in with `optional: true` must round-trip as v2 (v1 master
    // entries only accept builtin + params, so a version:1 writer would be refused).
    {
        Recipe masterOptional;
        REQUIRE (parse (R"({ "version": 2, "masterPlugins": [
                    { "builtin": "compressor", "optional": true } ] })",
                        numTracks, masterOptional, error));
        INFO (error.toStdString());
        CHECK (masterOptional.version == 2);
        REQUIRE (masterOptional.masterPlugins.size() == 1);
        CHECK (masterOptional.masterPlugins[0].builtin == "compressor");
        CHECK (masterOptional.masterPlugins[0].optional);

        const auto json = toJson (masterOptional);
        CHECK (json.contains ("\"version\": 2"));
        CHECK (json.contains ("\"optional\": true"));
        CHECK (json.contains ("compressor"));

        Recipe reparsed;
        REQUIRE (parseScene (json, numTracks, reparsed, error));
        INFO (error.toStdString());
        REQUIRE (reparsed.masterPlugins.size() == 1);
        CHECK (reparsed.masterPlugins[0].builtin == "compressor");
        CHECK (reparsed.masterPlugins[0].optional);
    }
}

// P1-2: MixRecipe v3 — clipEdits[] (per-clip gain/pan/offset/pitch), per-plugin
// `enabled` (default true in an exact snapshot; absent = untouched in sparse) and
// `pluginsExact` (complete chain snapshot). All three refused in v1/v2.
TEST_CASE ("mix recipe v3: clipEdits and plugin enabled parse strictly and stay v3")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 3;
    Recipe recipe;
    juce::String error;

    // --- a valid v3 document: every new field ----------------------------------
    {
        const auto json = R"({
            "version": 3,
            "clipEdits": [
                { "trackIndex": 2, "clipId": " clip-A ", "gainDb": -6.5,
                  "pan": 0.25, "offsetSeconds": 1.5, "pitchSemitones": -12.0,
                  "optional": true },
                { "trackIndex": 2, "clipId": "clip-B" }
            ],
            "plugins": [
                { "trackIndex": 1, "builtin": "eq", "enabled": false },
                { "trackIndex": 1, "vendor": "V", "name": "N", "enabled": true,
                  "ordinal": 0 }
            ],
            "buses": [
                { "name": "Reverb", "plugins": [
                    { "builtin": "reverb", "enabled": false } ] }
            ],
            "masterPlugins": [
                { "builtin": "compressor", "enabled": false },
                { "vendor": "MV", "name": "MN", "ordinal": 0, "enabled": true }
            ],
            "clipPlugins": [
                { "trackIndex": 2, "clipId": "clip-A", "builtin": "lowpass",
                  "enabled": false, "optional": true }
            ]
        })";

        REQUIRE (parse (json, numTracks, recipe, error));
        INFO (error.toStdString());
        CHECK (recipe.version == 3);
        REQUIRE (recipe.clipEdits.size() == 2);
        const auto& edit = recipe.clipEdits[0];
        CHECK (edit.trackIndex == 2);
        CHECK (edit.clipId == "clip-A");
        REQUIRE (edit.gainDb.has_value());
        CHECK (*edit.gainDb == doctest::Approx (-6.5));
        REQUIRE (edit.pan.has_value());
        CHECK (*edit.pan == doctest::Approx (0.25));
        REQUIRE (edit.offsetSeconds.has_value());
        CHECK (*edit.offsetSeconds == doctest::Approx (1.5));
        REQUIRE (edit.pitchSemitones.has_value());
        CHECK (*edit.pitchSemitones == doctest::Approx (-12.0));
        CHECK (edit.optional);
        const auto& bare = recipe.clipEdits[1];
        CHECK (bare.trackIndex == 2);
        CHECK (bare.clipId == "clip-B");
        CHECK_FALSE (bare.gainDb.has_value());
        CHECK_FALSE (bare.optional);

        REQUIRE (recipe.plugins.size() == 2);
        REQUIRE (recipe.plugins[0].plugin.enabled.has_value());
        CHECK_FALSE (*recipe.plugins[0].plugin.enabled);
        REQUIRE (recipe.plugins[1].plugin.enabled.has_value());
        CHECK (*recipe.plugins[1].plugin.enabled);

        REQUIRE (recipe.buses.size() == 1);
        REQUIRE (recipe.buses[0].plugins.size() == 1);
        REQUIRE (recipe.buses[0].plugins[0].enabled.has_value());
        CHECK_FALSE (*recipe.buses[0].plugins[0].enabled);

        REQUIRE (recipe.masterPlugins.size() == 2);
        REQUIRE (recipe.masterPlugins[0].enabled.has_value());
        CHECK_FALSE (*recipe.masterPlugins[0].enabled);
        REQUIRE (recipe.masterPlugins[1].enabled.has_value());
        CHECK (*recipe.masterPlugins[1].enabled);

        REQUIRE (recipe.clipPlugins.size() == 1);
        REQUIRE (recipe.clipPlugins[0].plugin.enabled.has_value());
        CHECK_FALSE (*recipe.clipPlugins[0].plugin.enabled);

        // Writer keeps v3 and round-trips both new pieces of data.
        const auto written = toJson (recipe);
        CHECK (written.contains ("\"version\": 3"));
        CHECK (written.contains ("\"clipEdits\""));
        CHECK (written.contains ("\"enabled\": false"));
        CHECK (written.contains ("\"pitchSemitones\""));

        Recipe reparsed;
        REQUIRE (parseScene (written, numTracks, reparsed, error));
        INFO (error.toStdString());
        CHECK (reparsed.version == 3);
        REQUIRE (reparsed.clipEdits.size() == 2);
        CHECK (reparsed.clipEdits[0].clipId == "clip-A");
        REQUIRE (reparsed.clipEdits[0].pitchSemitones.has_value());
        CHECK (*reparsed.clipEdits[0].pitchSemitones == doctest::Approx (-12.0));
        REQUIRE (reparsed.plugins.size() == 2);
        CHECK (reparsed.plugins[0].plugin.enabled.has_value());
        CHECK_FALSE (*reparsed.plugins[0].plugin.enabled);
    }

    auto rejects = [&] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;
        const auto accepted = parse (json, numTracks, ignored, message);
        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    // v1/v2 refuse the v3 fields outright.
    rejects (R"({ "version": 2, "clipEdits": [] })", "version 3");
    rejects (R"({ "version": 1, "clipEdits": [] })", "version 3");
    rejects (R"({ "version": 2, "plugins": [ { "trackIndex": 1, "builtin": "eq", "enabled": false } ] })",
             "version 3");
    rejects (R"({ "version": 1, "plugins": [ { "trackIndex": 1, "vendor": "V", "name": "N", "enabled": false } ] })",
             "version 3");
    rejects (R"({ "version": 2, "masterPlugins": [ { "builtin": "eq", "enabled": false } ] })",
             "version 3");
    rejects (R"({ "version": 2, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "lowpass", "enabled": false } ] })", "version 3");

    // clipEdits strictness: addressing, duplicates, ranges, unknown keys, types.
    rejects (R"({ "version": 3, "clipEdits": {} })", "must be an array");
    rejects (R"({ "version": 3, "clipEdits": [ 5 ] })", "must be an object");
    rejects (R"({ "version": 3, "clipEdits": [ { "clipId": "c" } ] })", "trackIndex");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 0, "clipId": "c" } ] })", "1-based");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 4, "clipId": "c" } ] })", "outside 1 .. 3");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1 } ] })", "clipId");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": 7 } ] })", "string");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "  " } ] })", "empty");
    rejects (R"({ "version": 3, "clipEdits": [
                 { "trackIndex": 1, "clipId": "c" }, { "trackIndex": 1, "clipId": "c" } ] })",
             "duplicate");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "gainDb": -61 } ] })", "gainDb");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "gainDb": 13 } ] })", "gainDb");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "pan": 1.5 } ] })", "pan");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "offsetSeconds": -0.1 } ] })", "offsetSeconds");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "offsetSeconds": "0" } ] })", "offsetSeconds");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "pitchSemitones": 25 } ] })", "pitchSemitones");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "pitchSemitones": -25 } ] })", "pitchSemitones");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "optional": 1 } ] })", "optional");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "gain": 1 } ] })", "unknown key");
    rejects (R"({ "version": 3, "clipEdits": [ { "trackIndex": 1, "clipId": "c",
                 "gainDb": true } ] })", "not a number");

    // enabled must be a bool; unknown keys still refused.
    rejects (R"({ "version": 3, "plugins": [ { "trackIndex": 1, "builtin": "eq", "enabled": 0 } ] })",
             "enabled");
    rejects (R"({ "version": 3, "plugins": [ { "trackIndex": 1, "builtin": "eq", "enabled": "false" } ] })",
             "enabled");
    rejects (R"({ "version": 3, "masterPlugins": [ { "builtin": "eq", "enabled": 1 } ] })",
             "enabled");
    rejects (R"({ "version": 3, "clipPlugins": [ { "trackIndex": 1, "clipId": "c",
                 "builtin": "lowpass", "enabled": 1 } ] })", "enabled");
    rejects (R"({ "version": 3, "bogus": true })", "unknown key");
}

TEST_CASE ("mix recipe v3: pluginsExact is refused in v1/v2 and round-trips")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 2;
    Recipe recipe;
    juce::String error;

    auto rejects = [&] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;
        const auto accepted = parse (json, numTracks, ignored, message);
        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    rejects (R"({ "version": 1, "pluginsExact": true })", "version 3");
    rejects (R"({ "version": 2, "pluginsExact": true })", "version 3");
    rejects (R"({ "version": 2, "pluginsExact": false })", "version 3");
    rejects (R"({ "version": 3, "pluginsExact": 1 })", "true or false");
    rejects (R"({ "version": 3, "pluginsExact": "true" })", "true or false");

    REQUIRE (parse (R"({ "version": 3, "pluginsExact": true })", numTracks, recipe, error));
    INFO (error.toStdString());
    CHECK (recipe.version == 3);
    CHECK (recipe.pluginsExact);

    const auto json = toJson (recipe);
    CHECK (json.contains ("\"version\": 3"));
    CHECK (json.contains ("\"pluginsExact\": true"));

    Recipe reparsed;
    REQUIRE (parseScene (json, numTracks, reparsed, error));
    INFO (error.toStdString());
    CHECK (reparsed.version == 3);
    CHECK (reparsed.pluginsExact);

    // A scene body may be exact too; nested scenes stay refused.
    {
        Recipe body;
        REQUIRE (parseScene (R"({ "version": 3, "pluginsExact": true,
                    "plugins": [ { "trackIndex": 1, "builtin": "eq" } ] })",
                             numTracks, body, error));
        CHECK (body.pluginsExact);
        CHECK_FALSE (parseScene (R"({ "version": 3, "scenes": [] })", numTracks, body, error));
    }
}

TEST_CASE ("mix recipe v3: writer stays v1/v2 unless v3 data exists")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 2;
    juce::String error;

    // No v3 data: stays v1 (byte-identical shape to before).
    {
        Recipe recipe;
        recipe.version = 3;
        PluginRef reverb;
        reverb.builtin = "reverb";
        recipe.plugins.push_back ({ 1, reverb });
        const auto json = toJson (recipe);
        CHECK (json.contains ("\"version\": 1"));
        CHECK_FALSE (json.contains ("enabled"));
        CHECK_FALSE (json.contains ("pluginsExact"));
        CHECK_FALSE (json.contains ("clipEdits"));
    }

    // v2 data only (external state) still writes version 2, not 3.
    {
        Recipe recipe;
        recipe.version = 3;
        PluginRef external;
        external.vendor = "V";
        external.name = "N";
        external.state = "AQIDBA==";
        recipe.plugins.push_back ({ 1, external });
        const auto json = toJson (recipe);
        CHECK (json.contains ("\"version\": 2"));
        CHECK_FALSE (json.contains ("\"version\": 3"));
        CHECK_FALSE (json.contains ("enabled"));
    }

    // enabled:false forces version 3 and is written (only explicit values).
    {
        Recipe recipe;
        recipe.version = 2;
        PluginRef eq;
        eq.builtin = "eq";
        eq.enabled = false;
        recipe.plugins.push_back ({ 1, eq });
        const auto json = toJson (recipe);
        CHECK (json.contains ("\"version\": 3"));
        CHECK (json.contains ("\"enabled\": false"));

        Recipe reparsed;
        REQUIRE (parseScene (json, numTracks, reparsed, error));
        CHECK (reparsed.version == 3);
        REQUIRE (reparsed.plugins.size() == 1);
        REQUIRE (reparsed.plugins[0].plugin.enabled.has_value());
        CHECK_FALSE (*reparsed.plugins[0].plugin.enabled);
    }

    // clipEdits alone force version 3.
    {
        Recipe recipe;
        ClipEditEntry edit;
        edit.trackIndex = 1;
        edit.clipId = "clip-1";
        edit.gainDb = -3.0;
        recipe.clipEdits.push_back (edit);
        const auto json = toJson (recipe);
        CHECK (json.contains ("\"version\": 3"));
        CHECK (json.contains ("\"clipEdits\""));
        CHECK (json.contains ("\"clipId\": \"clip-1\""));
    }

    // pluginsExact alone forces version 3.
    {
        Recipe recipe;
        recipe.pluginsExact = true;
        CHECK (toJson (recipe).contains ("\"version\": 3"));
    }
}

// P2-1c (FR-AUT-1/7): recipe v4 adds panAutomation[], masterAutomation and
// pairAutomation[]; the writer stays minimal (v4 only when v4 data exists, v1/v2/v3
// documents stay byte-identical) and the parser refuses v4 fields in a version < 4.
TEST_CASE ("mix recipe v4: pan, master and pair automation parse, round-trip and stay v4")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 3;
    Recipe recipe;
    juce::String error;

    // --- a valid v4 document with all three new fields -------------------------
    {
        const auto json = R"({
            "version": 4,
            "panAutomation": [
                { "trackIndex": 2, "points": [
                    { "time": 0.0, "pan": -0.5 },
                    { "time": 1.5, "pan": 0.75, "curve": -0.25 } ] },
                { "trackIndex": 3, "points": [] }
            ],
            "masterAutomation": {
                "volume": { "points": [ { "time": 0.0, "db": -6.0 },
                                        { "time": 1.0, "db": 3.0, "curve": 0.5 } ] },
                "pan": { "points": [ { "time": 0.25, "pan": 0.5 } ] }
            },
            "pairAutomation": [
                { "pairId": "pair-1", "volume": { "points": [ { "time": 0.0, "db": -3.0 } ] },
                  "pan": { "points": [ { "time": 0.0, "pan": 0.25, "curve": 0.1 } ] } },
                { "pairId": "pair-2", "optional": true, "pan": { "points": [] } }
            ]
        })";

        REQUIRE (parse (json, numTracks, recipe, error));
        INFO (error.toStdString());
        CHECK (recipe.version == 4);
        REQUIRE (recipe.panAutomation.size() == 2);
        CHECK (recipe.panAutomation[0].trackIndex == 2);
        REQUIRE (recipe.panAutomation[0].points.size() == 2);
        CHECK (recipe.panAutomation[0].points[0].timeSeconds == doctest::Approx (0.0));
        CHECK (recipe.panAutomation[0].points[0].pan == doctest::Approx (-0.5));
        CHECK (recipe.panAutomation[0].points[0].curve == doctest::Approx (0.0));
        CHECK (recipe.panAutomation[0].points[1].timeSeconds == doctest::Approx (1.5));
        CHECK (recipe.panAutomation[0].points[1].pan == doctest::Approx (0.75));
        CHECK (recipe.panAutomation[0].points[1].curve == doctest::Approx (-0.25));
        CHECK (recipe.panAutomation[1].points.empty());
        CHECK (panAutomationEntryError (recipe.panAutomation[0], numTracks).isEmpty());
        CHECK (panAutomationEntryError (recipe.panAutomation[0], 1).contains ("outside 1 .. 1"));

        REQUIRE (recipe.masterAutomation.volume.has_value());
        REQUIRE (recipe.masterAutomation.volume->size() == 2);
        CHECK ((*recipe.masterAutomation.volume)[0].gainDb == doctest::Approx (-6.0));
        CHECK ((*recipe.masterAutomation.volume)[1].gainDb == doctest::Approx (3.0));
        CHECK ((*recipe.masterAutomation.volume)[1].curve == doctest::Approx (0.5));
        REQUIRE (recipe.masterAutomation.pan.has_value());
        REQUIRE (recipe.masterAutomation.pan->size() == 1);
        CHECK ((*recipe.masterAutomation.pan)[0].timeSeconds == doctest::Approx (0.25));
        CHECK ((*recipe.masterAutomation.pan)[0].pan == doctest::Approx (0.5));

        REQUIRE (recipe.pairAutomation.size() == 2);
        CHECK (recipe.pairAutomation[0].pairId == "pair-1");
        CHECK_FALSE (recipe.pairAutomation[0].optional);
        REQUIRE (recipe.pairAutomation[0].volume.has_value());
        CHECK ((*recipe.pairAutomation[0].volume)[0].gainDb == doctest::Approx (-3.0));
        REQUIRE (recipe.pairAutomation[0].pan.has_value());
        CHECK ((*recipe.pairAutomation[0].pan)[0].curve == doctest::Approx (0.1));
        CHECK (recipe.pairAutomation[1].optional);
        CHECK_FALSE (recipe.pairAutomation[1].volume.has_value());
        REQUIRE (recipe.pairAutomation[1].pan.has_value());
        CHECK (recipe.pairAutomation[1].pan->empty());
        CHECK (pairAutomationEntryError (recipe.pairAutomation[0]).isEmpty());
        CHECK (pairAutomationEntryError (recipe.pairAutomation[1]).isEmpty());
        CHECK (masterAutomationError (recipe.masterAutomation).isEmpty());
        CHECK (needsVersion4 (recipe));
        CHECK (effectiveVersion (recipe) == 4);

        // Writer: version 4 + the new fields; round-trips through the strict parser.
        const auto written = toJson (recipe);
        CHECK (written.contains ("\"version\": 4"));
        CHECK (written.contains ("\"panAutomation\""));
        CHECK (written.contains ("\"masterAutomation\""));
        CHECK (written.contains ("\"pairAutomation\""));
        CHECK (written.contains ("\"pairId\": \"pair-1\""));

        Recipe reparsed;
        REQUIRE (parseScene (written, numTracks, reparsed, error));
        INFO (error.toStdString());
        CHECK (reparsed.version == 4);
        REQUIRE (reparsed.panAutomation.size() == 2);
        CHECK (reparsed.panAutomation[0].points[1].pan == doctest::Approx (0.75));
        REQUIRE (reparsed.masterAutomation.volume.has_value());
        CHECK ((*reparsed.masterAutomation.volume)[1].gainDb == doctest::Approx (3.0));
        REQUIRE (reparsed.masterAutomation.pan.has_value());
        CHECK ((*reparsed.masterAutomation.pan)[0].timeSeconds == doctest::Approx (0.25));
        REQUIRE (reparsed.pairAutomation.size() == 2);
        CHECK (reparsed.pairAutomation[1].optional);
        REQUIRE (reparsed.pairAutomation[1].pan.has_value());
        CHECK (reparsed.pairAutomation[1].pan->empty());

        // The GUI mix.json path uses the same strict parser and accepts v4.
        Recipe viaMixFile;
        juce::String mixFileError;
        REQUIRE (rrs::mixfile::parseMixJson (json, numTracks, {}, viaMixFile, mixFileError));
        INFO (mixFileError.toStdString());
        CHECK (viaMixFile.version == 4);
        CHECK (viaMixFile.pairAutomation.size() == 2);
    }

    // --- partial masterAutomation (only volume / only pan) round-trip ----------
    {
        Recipe volumeOnly;
        REQUIRE (parse (R"({ "version": 4, "masterAutomation": { "volume": { "points": [] } } })",
                        numTracks, volumeOnly, error));
        CHECK (volumeOnly.masterAutomation.volume.has_value());
        CHECK (volumeOnly.masterAutomation.volume->empty());
        CHECK_FALSE (volumeOnly.masterAutomation.pan.has_value());
        CHECK (masterAutomationError (volumeOnly.masterAutomation).isEmpty());
        const auto written = toJson (volumeOnly);
        CHECK (written.contains ("\"version\": 4"));
        CHECK (written.contains ("\"volume\""));
        CHECK_FALSE (written.contains ("\"pan\""));
        Recipe reparsed;
        REQUIRE (parseScene (written, numTracks, reparsed, error));
        REQUIRE (reparsed.masterAutomation.volume.has_value());
        CHECK_FALSE (reparsed.masterAutomation.pan.has_value());

        Recipe panOnly;
        REQUIRE (parse (R"({ "version": 4, "masterAutomation": { "pan": { "points": [] } } })",
                        numTracks, panOnly, error));
        CHECK_FALSE (panOnly.masterAutomation.volume.has_value());
        CHECK (panOnly.masterAutomation.pan.has_value());
        const auto panWritten = toJson (panOnly);
        CHECK (panWritten.contains ("\"version\": 4"));
        CHECK (panWritten.contains ("\"pan\""));
        CHECK_FALSE (panWritten.contains ("\"volume\""));
        MasterAutomation badVolume;
        badVolume.volume = std::vector<AutomationPoint> { { 0.0, 12.5, 0.0 } };
        CHECK (masterAutomationError (badVolume).contains ("outside"));
        MasterAutomation badPan;
        badPan.pan = std::vector<PanAutomationPoint> { { 0.0, -1.5, 0.0 } };
        CHECK (masterAutomationError (badPan).contains ("outside"));
    }

    // --- writer stays minimal: v4 only when v4 data exists ----------------------
    {
        Recipe v1Only;
        PluginRef eq;
        eq.builtin = "eq";
        v1Only.plugins.push_back ({ 1, eq });
        CHECK_FALSE (needsVersion4 (v1Only));
        CHECK (effectiveVersion (v1Only) == 1);
        const auto v1Json = toJson (v1Only);
        CHECK (v1Json.contains ("\"version\": 1"));
        CHECK_FALSE (v1Json.contains ("panAutomation"));

        Recipe v3Only = v1Only;
        v3Only.plugins[0].plugin.enabled = false;
        CHECK (effectiveVersion (v3Only) == 3);
        const auto v3Json = toJson (v3Only);
        CHECK (v3Json.contains ("\"version\": 3"));
        CHECK_FALSE (v3Json.contains ("masterAutomation"));
        CHECK_FALSE (v3Json.contains ("pairAutomation"));
        CHECK_FALSE (v3Json.contains ("panAutomation"));

        Recipe v4 = v3Only;
        v4.panAutomation.push_back ({ 1, { { 0.0, 0.0, 0.0 } } });
        CHECK (needsVersion4 (v4));
        CHECK (effectiveVersion (v4) == 4);
        const auto v4Json = toJson (v4);
        CHECK (v4Json.contains ("\"version\": 4"));
        CHECK (v4Json.contains ("\"enabled\": false"));
        CHECK (v4Json.contains ("\"panAutomation\""));

        // A version 4 document with only v1 data still writes version 1.
        Recipe parsedV4 = v1Only;
        parsedV4.version = 4;
        CHECK (effectiveVersion (parsedV4) == 1);
        CHECK (toJson (parsedV4).contains ("\"version\": 1"));
    }

    auto rejects = [&] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;
        const auto accepted = parse (json, numTracks, ignored, message);
        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    // v1/v2/v3 refuse the v4 fields outright.
    rejects (R"({ "version": 3, "panAutomation": [] })", "version 4");
    rejects (R"({ "version": 2, "masterAutomation": { "pan": { "points": [] } } })", "version 4");
    rejects (R"({ "version": 1, "pairAutomation": [] })", "version 4");

    // panAutomation strictness: addressing, duplicates, ranges, types, unknown keys.
    rejects (R"({ "version": 4, "panAutomation": {} })", "must be an array");
    rejects (R"({ "version": 4, "panAutomation": [ 5 ] })", "must be an object");
    rejects (R"({ "version": 4, "panAutomation": [ { "points": [] } ] })", "trackIndex");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 0, "points": [] } ] })", "1-based");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 4, "points": [] } ] })", "outside 1 .. 3");
    rejects (R"({ "version": 4, "panAutomation": [
                 { "trackIndex": 1, "points": [] }, { "trackIndex": 1, "points": [] } ] })",
             "duplicate");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1 } ] })", "missing");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1, "points": {} } ] })",
             "must be an array");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1, "points": [ 5 ] } ] })",
             "must be an object");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1,
                 "points": [ { "time": 0.0 } ] } ] })", "not a number");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1,
                 "points": [ { "time": -1.0, "pan": 0.0 } ] } ] })", "must be >= 0");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1,
                 "points": [ { "time": 1.0, "pan": 0.0 }, { "time": 0.5, "pan": 0.0 } ] } ] })",
             "must not go backwards");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1,
                 "points": [ { "time": 0.0, "pan": 1.5 } ] } ] })", "outside");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1,
                 "points": [ { "time": 0.0, "pan": 0.0, "curve": 2.0 } ] } ] })", "outside");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1,
                 "points": [ { "time": 0.0, "pan": 0.0, "db": 1.0 } ] } ] })", "unknown key");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1,
                 "points": [ { "time": 0.0, "pan": "0" } ] } ] })", "not a number");
    rejects (R"({ "version": 4, "panAutomation": [ { "trackIndex": 1, "points": [],
                 "param": "pan" } ] })", "unknown key");

    // masterAutomation strictness.
    rejects (R"({ "version": 4, "masterAutomation": [] })", "must be an object");
    rejects (R"({ "version": 4, "masterAutomation": {} })", "needs at least one");
    rejects (R"({ "version": 4, "masterAutomation": { "bogus": {} } })", "unknown key");
    rejects (R"({ "version": 4, "masterAutomation": { "volume": [] } })", "must be an object");
    rejects (R"({ "version": 4, "masterAutomation": { "volume": { "points": [], "x": 1 } } })",
             "unknown key");
    rejects (R"({ "version": 4, "masterAutomation": { "volume": {} } })", "missing");
    rejects (R"({ "version": 4, "masterAutomation": { "volume": { "points": 7 } } })",
             "must be an array");
    rejects (R"({ "version": 4, "masterAutomation": { "volume": { "points": [ { "time": 0.0,
                 "db": 13.0 } ] } } })", "outside");
    rejects (R"({ "version": 4, "masterAutomation": { "pan": { "points": [ { "time": 0.0,
                 "pan": -1.1 } ] } } })", "outside");
    rejects (R"({ "version": 4, "masterAutomation": { "volume": { "points": [ { "time": 0.0,
                 "db": true } ] } } })", "not a number");

    // pairAutomation strictness.
    rejects (R"({ "version": 4, "pairAutomation": {} })", "must be an array");
    rejects (R"({ "version": 4, "pairAutomation": [ 5 ] })", "must be an object");
    rejects (R"({ "version": 4, "pairAutomation": [ { "volume": { "points": [] } } ] })", "pairId");
    rejects (R"({ "version": 4, "pairAutomation": [ { "pairId": 7,
                 "volume": { "points": [] } } ] })", "string");
    rejects (R"({ "version": 4, "pairAutomation": [ { "pairId": "  ",
                 "volume": { "points": [] } } ] })", "empty");
    rejects (R"({ "version": 4, "pairAutomation": [ { "pairId": "p" } ] })",
             "needs at least one");
    rejects (R"({ "version": 4, "pairAutomation": [ { "pairId": "p", "optional": 1,
                 "pan": { "points": [] } } ] })", "true or false");
    rejects (R"({ "version": 4, "pairAutomation": [
                 { "pairId": "p", "volume": { "points": [] } },
                 { "pairId": "p", "pan": { "points": [] } } ] })", "duplicate");
    rejects (R"({ "version": 4, "pairAutomation": [ { "pairId": "p",
                 "pan": { "points": [ { "time": 0.0, "pan": 3.0 } ] } } ] })", "outside");
    rejects (R"({ "version": 4, "pairAutomation": [ { "pairId": "p", "x": 1,
                 "pan": { "points": [] } } ] })", "unknown key");
    rejects (R"({ "version": 4, "pairAutomation": [ { "pairId": "p",
                 "volume": { "points": [ { "time": 0.0, "db": -61.0 } ] } } ] })", "outside");

    // Duplicate automation[] per track is now refused as well (one entry per track).
    rejects (R"({ "version": 1, "automation": [ { "trackIndex": 1, "points": [] },
                 { "trackIndex": 1, "points": [] } ] })", "duplicate");

    // Pure entry check helpers agree with the parser (hand-built recipes).
    CHECK (pairAutomationEntryError ({}) == "pairId: missing or empty");
    CHECK (pairAutomationEntryError ({ "p", std::nullopt, std::nullopt, false })
               .contains ("needs at least one"));
    CHECK (panAutomationPointsError ({ { 0.0, 2.0, 0.0 } }).contains ("outside"));
    CHECK (automationPointsError ({ { 0.0, 13.0, 0.0 } }).contains ("outside"));
    CHECK (automationPointsError ({ { 0.0, std::numeric_limits<double>::quiet_NaN(), 0.0 } })
               .contains ("not a number"));
    CHECK (panAutomationPointsError (
               { { std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0 } })
               .contains ("not a number"));
    CHECK (panAutomationPointsError (
               { { 0.0, 0.0, std::numeric_limits<double>::quiet_NaN() } })
               .contains ("not a number"));
}

// P2-2c (FR-AUT-7/8): recipe v5 adds pluginAutomation[] — plugin parameter curves on
// tracks / cue-mix returns / the master in normalized 0..1 units, strict parser and a
// minimal writer (v1..v4 documents stay byte-identical).
TEST_CASE ("mix recipe v5: pluginAutomation parse, round-trip, limits and stay v5")
{
    using namespace rrs::mixrecipe;

    constexpr int numTracks = 3;
    Recipe recipe;
    juce::String error;

    // --- valid v5 document with all three scopes --------------------------------
    {
        const auto json = R"({
            "version": 5,
            "pluginAutomation": [
                { "scope": "track", "trackIndex": 2, "builtin": "delay", "index": 1,
                  "paramId": "mix proportion",
                  "points": [ { "time": 0.0, "value": 0.25 },
                              { "time": 1.5, "value": 0.75, "curve": -0.5 } ],
                  "optional": true },
                { "scope": "bus", "bus": " Reverb ", "vendor": "RAW Radio",
                  "name": "RRS Test Auto Gain", "ordinal": 1, "paramId": "gain",
                  "points": [] },
                { "scope": "master", "builtin": "compressor", "paramId": "output gain",
                  "points": [ { "time": 0.5, "value": 0.5, "curve": 0.2 } ] }
            ]
        })";

        REQUIRE (parse (json, numTracks, recipe, error));
        INFO (error.toStdString());
        CHECK (recipe.version == 5);
        REQUIRE (recipe.pluginAutomation.size() == 3);

        const auto& trackEntry = recipe.pluginAutomation[0];
        CHECK (trackEntry.scope == PluginAutomationScope::track);
        CHECK (trackEntry.trackIndex == 2);
        CHECK (trackEntry.builtin == "delay");
        CHECK (trackEntry.index == 1);
        CHECK (trackEntry.isBuiltin());
        CHECK (trackEntry.paramId == "mix proportion");
        REQUIRE (trackEntry.points.size() == 2);
        CHECK (trackEntry.points[0].timeSeconds == doctest::Approx (0.0));
        CHECK (trackEntry.points[0].value == doctest::Approx (0.25));
        CHECK (trackEntry.points[0].curve == doctest::Approx (0.0));
        CHECK (trackEntry.points[1].timeSeconds == doctest::Approx (1.5));
        CHECK (trackEntry.points[1].value == doctest::Approx (0.75));
        CHECK (trackEntry.points[1].curve == doctest::Approx (-0.5));
        CHECK (trackEntry.optional);

        const auto& busEntry = recipe.pluginAutomation[1];
        CHECK (busEntry.scope == PluginAutomationScope::bus);
        CHECK (busEntry.bus == "Reverb");
        CHECK_FALSE (busEntry.isBuiltin());
        CHECK (busEntry.vendor == "RAW Radio");
        CHECK (busEntry.name == "RRS Test Auto Gain");
        CHECK (busEntry.ordinal == 1);
        CHECK (busEntry.paramId == "gain");
        CHECK (busEntry.points.empty());
        CHECK_FALSE (busEntry.optional);

        const auto& masterEntry = recipe.pluginAutomation[2];
        CHECK (masterEntry.scope == PluginAutomationScope::master);
        CHECK (masterEntry.isBuiltin());
        CHECK (masterEntry.builtin == "compressor");
        CHECK (masterEntry.index == 0);
        CHECK (masterEntry.paramId == "output gain");
        REQUIRE (masterEntry.points.size() == 1);
        CHECK (masterEntry.points[0].value == doctest::Approx (0.5));
        CHECK_FALSE (masterEntry.optional);

        for (auto& entry : recipe.pluginAutomation)
            CHECK (pluginAutomationEntryError (entry, numTracks).isEmpty());

        CHECK (pluginAutomationEntryError (trackEntry, 1).contains ("outside 1 .. 1"));
        CHECK (pluginAutomationPointsError ({ { 0.0, 0.5, 0.0 } }).isEmpty());
        CHECK (pluginAutomationPointsError ({ { 0.0, 1.5, 0.0 } }).contains ("outside"));
        CHECK (pluginAutomationPointsError ({ { 0.0, 0.5, 2.0 } }).contains ("outside"));
        CHECK (pluginAutomationPointsError ({ { -1.0, 0.5, 0.0 } }).contains (">= 0"));
        CHECK (pluginAutomationPointsError ({ { 1.0, 0.5, 0.0 }, { 0.5, 0.5, 0.0 } })
                   .contains ("backwards"));
        CHECK (pluginAutomationPointsError (
                   { { std::numeric_limits<double>::quiet_NaN(), 0.5, 0.0 } })
                   .contains ("not a number"));

        CHECK (needsVersion5 (recipe));
        CHECK (effectiveVersion (recipe) == 5);

        // Writer: version 5 + the new field; index/ordinal only when > 0; empty
        // points stay `[]`; round-trips through the strict parser.
        const auto written = toJson (recipe);
        CHECK (written.contains ("\"version\": 5"));
        CHECK (written.contains ("\"pluginAutomation\""));
        CHECK (written.contains ("\"scope\": \"track\""));
        CHECK (written.contains ("\"scope\": \"bus\""));
        CHECK (written.contains ("\"scope\": \"master\""));
        CHECK (written.contains ("\"builtin\": \"delay\""));
        CHECK (written.contains ("\"index\": 1"));
        CHECK (written.contains ("\"ordinal\": 1"));
        CHECK (written.contains ("\"points\": []"));
        CHECK (written.contains ("\"optional\": true"));
        CHECK_FALSE (written.contains ("\"index\": 0"));
        CHECK_FALSE (written.contains ("\"ordinal\": 0"));

        Recipe reparsed;
        REQUIRE (parseScene (written, numTracks, reparsed, error));
        INFO (error.toStdString());
        CHECK (reparsed.version == 5);
        REQUIRE (reparsed.pluginAutomation.size() == 3);
        CHECK (reparsed.pluginAutomation[0].index == 1);
        CHECK (reparsed.pluginAutomation[0].points[1].value == doctest::Approx (0.75));
        CHECK (reparsed.pluginAutomation[0].points[1].curve == doctest::Approx (-0.5));
        CHECK (reparsed.pluginAutomation[1].vendor == "RAW Radio");
        CHECK (reparsed.pluginAutomation[1].ordinal == 1);
        CHECK (reparsed.pluginAutomation[1].points.empty());
        CHECK (reparsed.pluginAutomation[2].scope == PluginAutomationScope::master);
        CHECK (reparsed.pluginAutomation[2].builtin == "compressor");

        // The GUI mix.json path uses the same strict parser and accepts v5.
        Recipe viaMixFile;
        juce::String mixFileError;
        REQUIRE (rrs::mixfile::parseMixJson (json, numTracks, {}, viaMixFile, mixFileError));
        INFO (mixFileError.toStdString());
        CHECK (viaMixFile.version == 5);
        CHECK (viaMixFile.pluginAutomation.size() == 3);
    }

    // --- a scene body may carry pluginAutomation; nested scenes stay refused -----
    {
        Recipe body;
        REQUIRE (parseScene (R"({ "version": 5, "pluginAutomation": [
                    { "scope": "master", "builtin": "eq", "paramId": "output",
                      "points": [] } ] })",
                             numTracks, body, error));
        CHECK (body.version == 5);
        REQUIRE (body.pluginAutomation.size() == 1);
        CHECK_FALSE (parseScene (R"({ "version": 5, "scenes": [] })", numTracks, body, error));
    }

    auto rejects = [&] (const juce::String& json, const juce::String& needle)
    {
        Recipe ignored;
        juce::String message;
        const auto accepted = parse (json, numTracks, ignored, message);
        INFO (json.toStdString());
        INFO (message.toStdString());
        CHECK_FALSE (accepted);
        CHECK (message.containsIgnoreCase (needle));
    };

    // Versions: pluginAutomation requires version 5; version 6 is outside 1 .. 5.
    rejects (R"({ "version": 4, "pluginAutomation": [] })", "version 5");
    rejects (R"({ "version": 1, "pluginAutomation": [] })", "version 5");
    rejects (R"({ "version": 3, "pluginAutomation": [] })", "version 5");
    rejects (R"({ "version": 6 })", "1 .. 5");
    rejects (R"({ "version": 6, "pluginAutomation": [] })", "1 .. 5");
    {
        Recipe ignored;
        juce::String message;
        CHECK_FALSE (parse (R"({ "pluginAutomation": [] })", numTracks, ignored, message));
        CHECK (message.contains ("1 .. 5"));
    }

    // Array / entry / scope strictness.
    rejects (R"({ "version": 5, "pluginAutomation": {} })", "must be an array");
    rejects (R"({ "version": 5, "pluginAutomation": [ 5 ] })", "must be an object");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "builtin": "delay",
                 "paramId": "x", "points": [] } ] })", "scope");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": 1,
                 "builtin": "delay", "paramId": "x", "points": [] } ] })", "scope");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "clip",
                 "builtin": "delay", "paramId": "x", "points": [] } ] })", "scope");
    // m3 review: the scope token is strict — whitespace is NOT trimmed.
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": " track ",
                 "trackIndex": 1, "builtin": "delay", "paramId": "x", "points": [] } ] })",
             "scope");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "track",
                 "builtin": "delay", "paramId": "x", "points": [] } ] })", "trackIndex");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "track",
                 "trackIndex": 0, "builtin": "delay", "paramId": "x", "points": [] } ] })",
             "outside");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "track",
                 "trackIndex": 4, "builtin": "delay", "paramId": "x", "points": [] } ] })",
             "outside");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "track",
                 "trackIndex": 1, "bus": "B", "builtin": "delay", "paramId": "x",
                 "points": [] } ] })", "bus");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "bus",
                 "builtin": "delay", "paramId": "x", "points": [] } ] })", "bus");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "bus", "bus": "  ",
                 "builtin": "delay", "paramId": "x", "points": [] } ] })", "bus");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "bus", "bus": "B",
                 "trackIndex": 1, "builtin": "delay", "paramId": "x", "points": [] } ] })",
             "trackIndex");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "trackIndex": 1, "builtin": "delay", "paramId": "x", "points": [] } ] })",
             "trackIndex");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master", "bus": "B",
                 "builtin": "delay", "paramId": "x", "points": [] } ] })", "bus");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "paramId": "x", "points": [] } ] })", "builtin");

    // Plugin identity branch strictness.
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "bogus", "paramId": "x", "points": [] } ] })", "unknown built-in");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "vendor": "V", "name": "N", "paramId": "x",
                 "points": [] } ] })", "builtin cannot be combined");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "ordinal": 0, "paramId": "x", "points": [] } ] })",
             "ordinal");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "index": -1, "paramId": "x", "points": [] } ] })",
             "index");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "index": 1.5, "paramId": "x", "points": [] } ] })",
             "index");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "vendor": "V", "paramId": "x", "points": [] } ] })", "vendor");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "name": "N", "paramId": "x", "points": [] } ] })", "vendor");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "vendor": "  ", "name": "N", "paramId": "x", "points": [] } ] })",
             "vendor");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "vendor": "V", "name": "  ", "paramId": "x", "points": [] } ] })",
             "name");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "vendor": "V", "name": "N", "index": 0, "paramId": "x", "points": [] } ] })",
             "index");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "vendor": "V", "name": "N", "ordinal": -1, "paramId": "x", "points": [] } ] })",
             "ordinal");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "binding": "x", "builtin": "delay", "paramId": "x", "points": [] } ] })",
             "unknown key");

    // `params`/`state`/`enabled` are forbidden on an entry.
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [], "params": {} } ] })",
             "unknown key");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [], "state": "AQ==" } ] })",
             "unknown key");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [], "enabled": false } ] })",
             "unknown key");

    // paramId / points / point strictness.
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "points": [] } ] })", "paramId");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": 7, "points": [] } ] })", "paramId");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "  ", "points": [] } ] })", "paramId");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x" } ] })", "points");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": {} } ] })", "array");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ 5 ] } ] })", "object");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ { "time": 0.0 } ] } ] })",
             "value");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ { "time": -1.0, "value": 0.5 } ] } ] })",
             ">= 0");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ { "time": 1.0, "value": 0.5 }, { "time": 0.5, "value": 0.5 } ] } ] })",
             "backwards");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ { "time": 0.0, "value": 1.5 } ] } ] })",
             "outside");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ { "time": 0.0, "value": 0.5, "curve": 2.0 } ] } ] })",
             "outside");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ { "time": 0.0, "value": 0.5, "pan": 0.0 } ] } ] })",
             "unknown key");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [ { "time": 0.0, "value": true } ] } ] })",
             "not a number");
    rejects (R"({ "version": 5, "pluginAutomation": [ { "scope": "master",
                 "builtin": "delay", "paramId": "x", "points": [], "optional": 1 } ] })",
             "optional");

    // Duplicate key (scope, target, plugin identity, paramId) is refused.
    rejects (R"({ "version": 5, "pluginAutomation": [
                 { "scope": "track", "trackIndex": 1, "builtin": "delay", "paramId": "mix proportion", "points": [] },
                 { "scope": "track", "trackIndex": 1, "builtin": "delay", "paramId": "mix proportion", "points": [] } ] })",
             "duplicate");
    rejects (R"({ "version": 5, "pluginAutomation": [
                 { "scope": "master", "vendor": "V", "name": "N", "ordinal": 0, "paramId": "gain", "points": [] },
                 { "scope": "master", "vendor": "V", "name": "N", "paramId": "gain", "points": [] } ] })",
             "duplicate");
    {
        Recipe sameScope;
        REQUIRE (parse (R"({ "version": 5, "pluginAutomation": [
                    { "scope": "master", "builtin": "delay", "paramId": "mix proportion", "points": [] },
                    { "scope": "master", "builtin": "delay", "paramId": "feedback", "points": [] },
                    { "scope": "master", "builtin": "eq", "paramId": "mix proportion", "points": [] } ] })",
                        numTracks, sameScope, error));
        CHECK (sameScope.pluginAutomation.size() == 3);
    }

    // Limits: at most 10 000 points per curve and 1000 entries.
    {
        juce::String points;
        for (int i = 0; i < 10001; ++i)
            points << (i > 0 ? "," : "") << R"({ "time": 0.0, "value": 0.5 })";

        const auto tooManyPoints = juce::String ("{ \"version\": 5, \"pluginAutomation\": [ ")
                                   + R"({ "scope": "master", "builtin": "delay", "paramId": "x", "points": [ )"
                                   + points + "] } ] }";
        rejects (tooManyPoints, "too many points");
        rejects (tooManyPoints, "10000");

        juce::String allowedPoints;
        for (int i = 0; i < 10000; ++i)
            allowedPoints << (i > 0 ? "," : "") << R"({ "time": 0.0, "value": 0.5 })";
        Recipe maxPoints;
        REQUIRE (parse (juce::String ("{ \"version\": 5, \"pluginAutomation\": [ ")
                            + R"({ "scope": "master", "builtin": "delay", "paramId": "x", "points": [ )"
                            + allowedPoints + "] } ] }",
                        numTracks, maxPoints, error));
        CHECK (maxPoints.pluginAutomation[0].points.size() == 10000);

        juce::String entries;
        for (int i = 0; i < 1001; ++i)
            entries << (i > 0 ? "," : "") << R"({ "scope": "master", "builtin": "delay", "paramId": "p)"
                    << i << R"(", "points": [] })";
        rejects (juce::String ("{ \"version\": 5, \"pluginAutomation\": [ ") + entries + " ] }",
                 "too many entries");

        juce::String allowedEntries;
        for (int i = 0; i < 1000; ++i)
            allowedEntries << (i > 0 ? "," : "") << R"({ "scope": "master", "builtin": "delay", "paramId": "p)"
                           << i << R"(", "points": [] })";
        Recipe maxEntries;
        REQUIRE (parse (juce::String ("{ \"version\": 5, \"pluginAutomation\": [ ")
                            + allowedEntries + " ] }",
                        numTracks, maxEntries, error));
        CHECK (maxEntries.pluginAutomation.size() == 1000);
    }

    // --- writer stays minimal: v5 only when pluginAutomation is non-empty --------
    {
        Recipe v1Only;
        PluginRef eq;
        eq.builtin = "eq";
        v1Only.plugins.push_back ({ 1, eq });
        CHECK_FALSE (needsVersion5 (v1Only));
        CHECK (effectiveVersion (v1Only) == 1);
        CHECK (toJson (v1Only)
               == juce::String (
                   "{\r\n"
                   "  \"version\": 1,\r\n"
                   "  \"plugins\": [\r\n"
                   "    {\r\n"
                   "      \"builtin\": \"eq\",\r\n"
                   "      \"trackIndex\": 1\r\n"
                   "    }\r\n"
                   "  ]\r\n"
                   "}"));
        CHECK_FALSE (toJson (v1Only).contains ("pluginAutomation"));

        Recipe v4Only = v1Only;
        v4Only.panAutomation.push_back ({ 1, { { 0.0, 0.0, 0.0 } } });
        CHECK_FALSE (needsVersion5 (v4Only));
        CHECK (needsVersion4 (v4Only));
        CHECK (effectiveVersion (v4Only) == 4);
        CHECK (toJson (v4Only)
               == juce::String (
                   "{\r\n"
                   "  \"version\": 4,\r\n"
                   "  \"plugins\": [\r\n"
                   "    {\r\n"
                   "      \"builtin\": \"eq\",\r\n"
                   "      \"trackIndex\": 1\r\n"
                   "    }\r\n"
                   "  ],\r\n"
                   "  \"panAutomation\": [\r\n"
                   "    {\r\n"
                   "      \"trackIndex\": 1,\r\n"
                   "      \"points\": [\r\n"
                   "        {\r\n"
                   "          \"time\": 0.0,\r\n"
                   "          \"pan\": 0.0,\r\n"
                   "          \"curve\": 0.0\r\n"
                   "        }\r\n"
                   "      ]\r\n"
                   "    }\r\n"
                   "  ]\r\n"
                   "}"));

        Recipe v5 = v4Only;
        v5.pluginAutomation.push_back ({ PluginAutomationScope::master, 0, {}, "delay", 0,
                                         {}, {}, 0, "mix proportion", {}, false });
        CHECK (needsVersion5 (v5));
        CHECK (effectiveVersion (v5) == 5);
        const auto v5Json = toJson (v5);
        CHECK (v5Json.contains ("\"version\": 5"));
        CHECK (v5Json.contains ("\"panAutomation\""));
        CHECK (v5Json.contains ("\"pluginAutomation\""));

        // A version 5 document with only v1 data still writes version 1.
        Recipe parsedV5 = v1Only;
        parsedV5.version = 5;
        CHECK (effectiveVersion (parsedV5) == 1);
        CHECK (toJson (parsedV5).contains ("\"version\": 1"));
    }

    // Hand-built entry validation agrees with the parser.
    CHECK (pluginAutomationEntryError ({}, numTracks).contains ("trackIndex"));
    CHECK (pluginAutomationEntryError ({ PluginAutomationScope::bus, 0, "  ", "delay", 0,
                                          {}, {}, 0, "x", {}, false },
                                       numTracks)
               .contains ("bus"));
    {
        PluginAutomationEntry entry;
        entry.scope = PluginAutomationScope::master;
        entry.builtin = "delay";
        entry.paramId = "x";
        entry.vendor = "V";
        CHECK (pluginAutomationEntryError (entry, numTracks)
                   .contains ("builtin cannot be combined"));
        entry.vendor.clear();
        entry.ordinal = 1;
        CHECK (pluginAutomationEntryError (entry, numTracks).contains ("ordinal"));
        entry.ordinal = 0;
        entry.builtin.clear();
        entry.index = 1;
        entry.vendor = "V";
        entry.name = "N";
        CHECK (pluginAutomationEntryError (entry, numTracks).contains ("index"));
        entry.index = 0;
        entry.paramId = "  ";
        CHECK (pluginAutomationEntryError (entry, numTracks).contains ("paramId"));
    }
}

TEST_CASE ("mix recipe v3: exact chain matching prefers exact identity and consumes duplicates")
{
    using namespace rrs::mixrecipe;

    struct FakeIdentity
    {
        juce::String vendor;
        juce::String name;
        int index = 0;
        bool missing = false;
        juce::String format;
    };

    // Externals: exact (ordinal, vendor, name) wins over another ordinal; used entries
    // are skipped; duplicate identities match one by one.
    std::vector<FakeIdentity> identities {
        { "V", "A", 0 }, { "V", "B", 1 }, { "V", "A", 2 }, { "W", "A", 3 } };

    PluginRef wanted;
    wanted.vendor = "V";
    wanted.name = "A";
    wanted.ordinal = 2;
    std::vector<bool> used (identities.size(), false);

    int match = selectExactExternalIndex (identities, used, wanted);
    REQUIRE (match == 2);
    used[(size_t) match] = true;

    // Next "V / A" falls back to the remaining identity at another ordinal (0).
    wanted.ordinal = 2;
    match = selectExactExternalIndex (identities, used, wanted);
    CHECK (match == 0);
    used[(size_t) match] = true;

    // No unused vendor/name identity: no match (never duplicates silently).
    CHECK (selectExactExternalIndex (identities, used, wanted) == -1);

    wanted.vendor = "W";
    wanted.name = "A";
    wanted.ordinal = 3;
    CHECK (selectExactExternalIndex (identities, used, wanted) == 3);

    wanted.vendor = "Other";
    CHECK (selectExactExternalIndex (identities, used, wanted) == -1);

    // Built-ins: duplicates match by type id in order, one occurrence per desired entry.
    const std::vector<juce::String> types { "eq", "reverb", "eq", "delay" };
    std::vector<bool> builtinUsed (types.size(), false);

    const int firstEq = selectExactBuiltinIndex (types, builtinUsed, "eq");
    REQUIRE (firstEq == 0);
    builtinUsed[(size_t) firstEq] = true;

    const int secondEq = selectExactBuiltinIndex (types, builtinUsed, "eq");
    REQUIRE (secondEq == 2);
    builtinUsed[(size_t) secondEq] = true;

    CHECK (selectExactBuiltinIndex (types, builtinUsed, "eq") == -1);
    CHECK (selectExactBuiltinIndex (types, builtinUsed, "reverb") == 1);
    CHECK (selectExactBuiltinIndex (types, builtinUsed, "bogus") == -1);
}

TEST_CASE ("plugin transfer: built-in params and external state copy by identity; mismatches are reported")
{
    using namespace rrs::mixrecipe;
    namespace pt = rrs::plugintransfer;

    Recipe source;
    juce::String error;
    REQUIRE (parseScene (R"({ "version": 3, "pluginsExact": true, "plugins": [
        { "trackIndex": 1, "builtin": "eq", "params": { "frequency": 120.0 },
          "optional": true },
        { "trackIndex": 1, "vendor": "V", "name": "N", "ordinal": 0,
          "state": "AQIDBA==", "enabled": false, "optional": true } ] })",
                         2, source, error));

    Recipe target;
    REQUIRE (parseScene (R"({ "version": 3, "pluginsExact": true, "plugins": [
        { "trackIndex": 1, "builtin": "eq", "params": { "frequency": 900.0 } },
        { "trackIndex": 1, "vendor": "V", "name": "N", "ordinal": 1,
          "state": "BAUGBw==", "enabled": true } ] })",
                         2, target, error));

    // --- builtin settings: params copied, target optional untouched ------------
    pt::PluginSelector builtinSelector;
    builtinSelector.scope = pt::ScopeAddress::forTrack (1);
    builtinSelector.builtin = true;
    builtinSelector.typeId = "eq";

    const auto builtinSettings = pt::extractPluginSettings (source, builtinSelector, &error);
    REQUIRE (builtinSettings.has_value());
    INFO (error.toStdString());
    CHECK (builtinSettings->typeId == "eq");
    REQUIRE (builtinSettings->params.size() == 1);
    CHECK (builtinSettings->params[0].first == "frequency");
    CHECK (builtinSettings->params[0].second == doctest::Approx (120.0));

    const auto builtinReport = pt::applyPluginSettings (target, *builtinSettings,
                                                       builtinSelector.scope);
    CHECK (builtinReport.changed);
    CHECK (builtinReport.applied == 1);
    CHECK (builtinReport.warnings.isEmpty());
    REQUIRE (target.plugins.size() == 2);
    CHECK (target.plugins[0].plugin.isBuiltin());
    CHECK (target.plugins[0].plugin.builtin == "eq");
    REQUIRE (target.plugins[0].plugin.params.size() == 1);
    CHECK (target.plugins[0].plugin.params[0].second == doctest::Approx (120.0));
    CHECK_FALSE (target.plugins[0].plugin.optional);   // source optional:true not copied
    // the external entry was not touched by the builtin transfer
    CHECK (target.plugins[1].plugin.state == "BAUGBw==");

    // --- external settings: state + enabled copied by vendor/name --------------
    pt::PluginSelector externalSelector;
    externalSelector.scope = pt::ScopeAddress::forTrack (1);
    externalSelector.builtin = false;
    externalSelector.vendor = "V";
    externalSelector.name = "N";
    externalSelector.ordinal = 0;

    const auto externalSettings = pt::extractPluginSettings (source, externalSelector,
                                                            &error);
    REQUIRE (externalSettings.has_value());
    CHECK_FALSE (externalSettings->builtin);
    CHECK (externalSettings->state == "AQIDBA==");
    REQUIRE (externalSettings->enabled.has_value());
    CHECK_FALSE (*externalSettings->enabled);

    const auto externalReport = pt::applyPluginSettings (target, *externalSettings,
                                                        externalSelector.scope);
    CHECK (externalReport.changed);
    CHECK (externalReport.applied == 1);
    REQUIRE (target.plugins.size() == 2);
    auto& targetExternal = target.plugins[1].plugin;
    CHECK_FALSE (targetExternal.isBuiltin());
    CHECK (targetExternal.state == "AQIDBA==");
    REQUIRE (targetExternal.enabled.has_value());
    CHECK_FALSE (*targetExternal.enabled);
    CHECK_FALSE (targetExternal.optional);

    // --- mismatches: never silent, never mutate --------------------------------
    pt::PluginSelector missingBuiltin = builtinSelector;
    missingBuiltin.typeId = "reverb";
    juce::String missingError;
    CHECK_FALSE (pt::extractPluginSettings (source, missingBuiltin, &missingError)
                     .has_value());
    CHECK (missingError.contains ("not found"));

    pt::PluginSettings missingSettings = *builtinSettings;
    missingSettings.typeId = "delay";
    const auto beforeJson = toJson (target);
    const auto mismatch = pt::applyPluginSettings (target, missingSettings,
                                                   builtinSelector.scope);
    CHECK_FALSE (mismatch.changed);
    CHECK (mismatch.skipped == 1);
    CHECK (mismatch.incompatible == 1);
    CHECK (mismatch.warnings.joinIntoString (" ").containsIgnoreCase ("skipped"));
    CHECK (mismatch.warnings.joinIntoString (" ").containsIgnoreCase ("incompatible"));
    CHECK (toJson (target) == beforeJson);

    pt::PluginSettings missingExternal = *externalSettings;
    missingExternal.name = "Other";
    const auto extMismatch = pt::applyPluginSettings (target, missingExternal,
                                                      externalSelector.scope);
    CHECK_FALSE (extMismatch.changed);
    CHECK (extMismatch.warnings.joinIntoString (" ").containsIgnoreCase ("incompatible"));
    CHECK (toJson (target) == beforeJson);

    // MINOR 5: a sparse source without params/state does not wipe the target data;
    // nothing is transferred and the skip is reported.
    {
        Recipe sparseSource;
        REQUIRE (parseScene (R"({ "version": 3, "plugins": [
            { "trackIndex": 1, "builtin": "eq" },
            { "trackIndex": 1, "vendor": "V", "name": "N" } ] })",
                             2, sparseSource, error));
        Recipe sparseTarget;
        REQUIRE (parseScene (R"({ "version": 3, "pluginsExact": true, "plugins": [
            { "trackIndex": 1, "builtin": "eq", "params": { "frequency": 900.0 } },
            { "trackIndex": 1, "vendor": "V", "name": "N",
              "state": "BAUGBw==" } ] })",
                             2, sparseTarget, error));
        const auto sparseBefore = toJson (sparseTarget);

        const auto noParamSettings = pt::extractPluginSettings (sparseSource,
                                                                builtinSelector, &error);
        REQUIRE (noParamSettings.has_value());
        CHECK_FALSE (noParamSettings->sourceExact);
        const auto noParamReport = pt::applyPluginSettings (sparseTarget, *noParamSettings,
                                                            builtinSelector.scope);
        CHECK_FALSE (noParamReport.changed);
        CHECK (noParamReport.skipped == 1);
        CHECK (noParamReport.warnings.joinIntoString (" ").containsIgnoreCase ("no transferable"));
        CHECK (toJson (sparseTarget) == sparseBefore);

        const auto noStateSettings = pt::extractPluginSettings (sparseSource,
                                                                externalSelector, &error);
        REQUIRE (noStateSettings.has_value());
        CHECK (noStateSettings->state.isEmpty());
        const auto noStateReport = pt::applyPluginSettings (sparseTarget, *noStateSettings,
                                                            externalSelector.scope);
        CHECK_FALSE (noStateReport.changed);
        CHECK (noStateReport.skipped == 1);
        CHECK (toJson (sparseTarget) == sparseBefore);
    }

    // MINOR 6: an EXACT source with absent enabled (= true) copied into a SPARSE target
    // whose enabled is absent must become an explicit true (absence in sparse means
    // "do not touch", so the plugin would otherwise stay bypassed).
    {
        Recipe sparseTarget;
        REQUIRE (parseScene (R"({ "version": 3, "plugins": [
            { "trackIndex": 1, "builtin": "eq", "params": { "frequency": 50.0 } },
            { "trackIndex": 1, "vendor": "V", "name": "N" } ] })",
                             2, sparseTarget, error));
        const auto sourceExactSettings = pt::extractPluginSettings (source,
                                                                    builtinSelector, &error);
        REQUIRE (sourceExactSettings.has_value());
        CHECK (sourceExactSettings->sourceExact);
        CHECK_FALSE (sourceExactSettings->enabled.has_value());
        const auto exactReport = pt::applyPluginSettings (sparseTarget,
                                                          *sourceExactSettings,
                                                          builtinSelector.scope);
        CHECK (exactReport.changed);
        CHECK (exactReport.applied == 1);
        REQUIRE (sparseTarget.plugins.size() == 2);
        REQUIRE (sparseTarget.plugins[0].plugin.enabled.has_value());
        CHECK (*sparseTarget.plugins[0].plugin.enabled);
        CHECK (sparseTarget.plugins[0].plugin.params[0].second == doctest::Approx (120.0));
    }
}

TEST_CASE ("plugin transfer: chain copy rewrites scene JSON and keeps v3 exact flag")
{
    using namespace rrs::mixrecipe;
    namespace pt = rrs::plugintransfer;

    Recipe source;
    juce::String error;
    REQUIRE (parseScene (R"({ "version": 3, "pluginsExact": true, "plugins": [
        { "trackIndex": 1, "builtin": "eq", "params": { "frequency": 250.0 } },
        { "trackIndex": 1, "vendor": "V", "name": "N", "ordinal": 0,
          "state": "AQIDBA==", "optional": true } ] })",
                         2, source, error));

    Recipe target;
    REQUIRE (parseScene (R"({ "version": 3, "pluginsExact": true, "plugins": [
        { "trackIndex": 1, "builtin": "reverb" },
        { "trackIndex": 2, "builtin": "delay" } ] })",
                         2, target, error));

    const auto chain = pt::extractChain (source, pt::ScopeAddress::forTrack (1), &error);
    REQUIRE (chain.has_value());
    CHECK (chain->size() == 2);
    CHECK (chain->at (0).builtin == "eq");
    CHECK (chain->at (1).vendor == "V");

    const auto report = pt::applyChain (target, pt::ScopeAddress::forTrack (1), *chain,
                                        /*sourceExact*/ true, /*exactChains*/ true, 2,
                                        &error);
    INFO (error.toStdString());
    CHECK (report.changed);
    CHECK (report.applied == 1);
    CHECK (target.pluginsExact);
    CHECK (target.version >= 0);

    // Track 1's old reverb chain was replaced; track 2's entry is untouched.
    int track1 = 0;
    int track2 = 0;

    for (auto& entry : target.plugins)
        (entry.trackIndex == 1 ? track1 : track2)++;

    CHECK (track1 == 2);
    CHECK (track2 == 1);
    CHECK (target.plugins[0].plugin.builtin == "eq");
    CHECK (target.plugins[1].plugin.vendor == "V");

    const auto json = toJson (target);
    CHECK (json.contains ("\"version\": 3"));
    CHECK (json.contains ("\"pluginsExact\": true"));
    CHECK_FALSE (json.contains ("reverb"));

    Recipe reparsed;
    REQUIRE (parseScene (json, 2, reparsed, error));
    INFO (error.toStdString());
    CHECK (reparsed.pluginsExact);
    CHECK (reparsed.version == 3);

    // Empty chain and unknown bus are reported, never silent.
    Recipe emptySource;
    REQUIRE (parseScene (R"({ "version": 1 })", 2, emptySource, error));
    juce::String emptyError;
    CHECK_FALSE (pt::extractChain (emptySource, pt::ScopeAddress::forTrack (1),
                                   &emptyError)
                     .has_value());
    CHECK (emptyError.contains ("no plugins"));

    const auto before = toJson (target);
    const auto busReport = pt::applyChain (target, pt::ScopeAddress::forBus ("Nope"),
                                           *chain, true, true, 2, &error);
    CHECK_FALSE (busReport.changed);
    CHECK (busReport.incompatible == 1);
    CHECK (busReport.warnings.joinIntoString (" ").containsIgnoreCase ("incompatible"));
    CHECK (toJson (target) == before);

    // BLOCKER 1: an exact chain transfer into a SPARSE target is refused and never
    // flips the target's exact flag (or mutates its chain).
    {
        Recipe sparseTarget;
        REQUIRE (parseScene (R"({ "version": 2, "plugins": [
            { "trackIndex": 1, "builtin": "reverb" } ] })",
                             2, sparseTarget, error));
        const auto sparseBefore = toJson (sparseTarget);
        const auto refused = pt::applyChain (sparseTarget, pt::ScopeAddress::forTrack (1),
                                             *chain, true, true, 2, &error);
        CHECK_FALSE (refused.changed);
        CHECK (refused.skipped == 1);
        CHECK (refused.incompatible == 1);
        CHECK (refused.warnings.joinIntoString (" ").containsIgnoreCase ("sparse"));
        CHECK_FALSE (sparseTarget.pluginsExact);
        CHECK (toJson (sparseTarget) == sparseBefore);
    }

    // ...and a SPARSE source is refused even when the target is exact.
    {
        Recipe sparseSource;
        REQUIRE (parseScene (R"({ "version": 2, "plugins": [
            { "trackIndex": 1, "builtin": "delay" } ] })",
                             2, sparseSource, error));
        const auto sparseChain = pt::extractChain (sparseSource,
                                                   pt::ScopeAddress::forTrack (1), &error);
        REQUIRE (sparseChain.has_value());
        const auto exactBefore = toJson (target);
        const auto refused = pt::applyChain (target, pt::ScopeAddress::forTrack (1),
                                             *sparseChain, /*sourceExact*/ false,
                                             /*exactChains*/ true, 2, &error);
        CHECK_FALSE (refused.changed);
        CHECK (refused.skipped == 1);
        CHECK (refused.incompatible == 1);
        CHECK (refused.warnings.joinIntoString (" ").containsIgnoreCase ("sparse"));
        CHECK (target.pluginsExact);
        CHECK (toJson (target) == exactBefore);
    }
}

//==============================================================================
// C3 — unified FX window model (docs/UX_FX_WINDOW.md)
TEST_CASE ("fx window: saved size sanitation and overlay clamp")
{
    using namespace rrs::fxwin;

    const auto def = defaultWindowSize();
    CHECK (def.width == 1000);
    CHECK (def.height == 640);
    CHECK (minWidth == 840);
    CHECK (minHeight == 560);
    CHECK (juce::String (windowWidthKey) == "ui.fxWindowWidth");
    CHECK (juce::String (windowHeightKey) == "ui.fxWindowHeight");

    CHECK (readSavedWindowSize (0, 0).width == 1000);
    CHECK (readSavedWindowSize (-10, 700).width == 1000);
    CHECK (readSavedWindowSize (1200, -1).height == 640);
    CHECK (readSavedWindowSize (maxPlausibleSavedDimension + 1, 700).width == 1000);
    CHECK (readSavedWindowSize (1200, 700).width == 1200);
    CHECK (readSavedWindowSize (1200, 700).height == 700);

    const auto minClamped = clampWindowSize ({ 600, 400 }, 1600, 1000);
    CHECK (minClamped.width == 840);
    CHECK (minClamped.height == 560);

    const auto maxClamped = clampWindowSize ({ 1900, 1200 }, 1600, 1000);
    CHECK (maxClamped.width == 1600);
    CHECK (maxClamped.height == 1000);

    const auto inside = clampWindowSize ({ 1000, 640 }, 1440, 900);
    CHECK (inside.width == 1000);
    CHECK (inside.height == 640);

    // Parent smaller than the minimum: the overlay wins (never exceeds the parent).
    const auto tiny = clampWindowSize ({ 1000, 640 }, 700, 500);
    CHECK (tiny.width == 700);
    CHECK (tiny.height == 500);
    CHECK (clampWindowSize ({ 1000, 640 }, 0, 0).width == 0);
}

TEST_CASE ("fx window: clip formatting and chain model")
{
    using namespace rrs::fxwin;

    CHECK (formatClipTime (0.0) == "0:00.0");
    CHECK (formatClipTime (12.5) == "0:12.5");
    CHECK (formatClipTime (48.2) == "0:48.2");
    CHECK (formatClipTime (125.34) == "2:05.3");
    CHECK (formatClipTime (-3.0) == "0:00.0");
    CHECK (formatClipTime (std::numeric_limits<double>::quiet_NaN()) == "0:00.0");

    CHECK (clipItemLabel ("vocal", 12.5, 48.2) == "vocal  0:12.5-0:48.2");
    CHECK (clipItemLabel ("midi", 0.0, 4.0, true).endsWith ("(MIDI - no plugins)"));
    CHECK (clipItemLabel ("midi", 0.0, 4.0, true).contains ("0:00.0-0:04.0"));

    CHECK (externalLabel ("Dragonfly", "Hall") == "Dragonfly / Hall");
    CHECK (externalLabel ("  ", "Hall") == "Hall");
    CHECK (externalBadge ("VST3", false) == "VST");
    CHECK (externalBadge ("", false) == "VST");
    CHECK (externalBadge ("AudioUnit", false) == "AU");
    CHECK (externalBadge ("AU", false) == "AU");
    CHECK (externalBadge ("LV2", false) == "LV2");
    CHECK (externalBadge ("VST3", true) == "Missing");

    std::vector<BuiltinRef> builtins { { "reverb", "Reverb" } };
    std::vector<ExternalRef> externals { { "Dragon", "Hall", "VST3", false },
                                         { "Gone", "Synth", "VST3", true } };
    const auto chain = buildChain (builtins, externals);
    REQUIRE (chain.size() == 3);
    CHECK (chain[0].builtin);
    CHECK (chain[0].index == 0);
    CHECK (chain[0].typeId == "reverb");
    CHECK (chain[0].label == "Reverb");
    CHECK (chain[0].badge == "Built-in");
    CHECK_FALSE (chain[1].builtin);
    CHECK (chain[1].index == 0);
    CHECK (chain[1].label == "Dragon / Hall");
    CHECK (chain[1].badge == "VST");
    CHECK_FALSE (chain[1].missing);
    CHECK (chain[2].index == 1);
    CHECK (chain[2].missing);
    CHECK (chain[2].badge == "Missing");

    CHECK (chainCaption (Source::Track, 2) == "Chain (2)");
    CHECK (chainCaption (Source::Clip, 2) == "Chain (2/5)");
    CHECK (chainCaption (Source::Clip, 0) == "Chain (0/5)");
    CHECK (counterText (5) == "5/5");
    CHECK (counterTooltip (2) == "2 of 5 plugin slots used (built-in + VST)");
    CHECK (titleText (2, "Vocal") == "FX - TRK 3 Vocal");
    CHECK (titleText (-1, "Vocal") == "FX");
    CHECK (sourceHint (Source::Track, 2).contains ("TRK 3"));
    CHECK (sourceHint (Source::Track, 2).contains ("whole track"));
    CHECK (sourceHint (Source::Clip, 2).contains ("only while it plays"));
    CHECK_FALSE (isAtClipLimit (4));
    CHECK (isAtClipLimit (5));
    CHECK_FALSE (sourceAtLimit (Source::Track, 5));
    CHECK (sourceAtLimit (Source::Clip, 5));
    CHECK (addedStatus ("Reverb") == "Added Reverb.");
    CHECK (removedStatus ("Reverb", "Ctrl+Z") == "Removed Reverb. Undo: Ctrl+Z.");
    CHECK (clipGoneNotice().contains ("Switched to Track"));
    CHECK (clipLimitNotice() == "Clip is at the plugin limit (5).");
    CHECK (busyText() == "Offline render in progress - editing locked");
}

TEST_CASE ("fx window: action rules, picker titles and state machine")
{
    using namespace rrs::fxwin;

    const auto enabled = computeActionEnablement (true, false, 8, true, false);
    CHECK (enabled.chainList);
    CHECK (enabled.builtinBox);
    CHECK (enabled.addBuiltin);
    CHECK (enabled.addPlugin);
    CHECK (enabled.remove);
    CHECK (enabled.close);

    const auto noSource = computeActionEnablement (false, false, 8, false, false);
    CHECK_FALSE (noSource.chainList);
    CHECK_FALSE (noSource.builtinBox);
    CHECK_FALSE (noSource.addBuiltin);
    CHECK_FALSE (noSource.addPlugin);
    CHECK_FALSE (noSource.remove);
    CHECK (noSource.close);

    const auto busy = computeActionEnablement (true, true, 8, true, false);
    CHECK_FALSE (busy.chainList);
    CHECK_FALSE (busy.builtinBox);
    CHECK_FALSE (busy.addBuiltin);
    CHECK_FALSE (busy.addPlugin);
    CHECK_FALSE (busy.remove);
    CHECK_FALSE (busy.close);

    const auto atLimit = computeActionEnablement (true, false, 8, true, true);
    CHECK_FALSE (atLimit.builtinBox);
    CHECK_FALSE (atLimit.addBuiltin);
    CHECK_FALSE (atLimit.addPlugin);
    CHECK (atLimit.remove);
    CHECK (atLimit.close);

    const auto noItems = computeActionEnablement (true, false, 0, false, false);
    CHECK_FALSE (noItems.builtinBox);
    CHECK_FALSE (noItems.addBuiltin);
    CHECK (noItems.addPlugin);
    CHECK_FALSE (noItems.remove);

    CHECK (canOpenInWindow (true, false, false, false));
    CHECK_FALSE (canOpenInWindow (true, true, false, false));
    CHECK_FALSE (canOpenInWindow (true, false, true, false));
    CHECK_FALSE (canOpenInWindow (false, false, false, false));
    CHECK_FALSE (canOpenInWindow (true, false, false, true));
    CHECK (canInsertFromPicker (true, false, false));
    CHECK_FALSE (canInsertFromPicker (false, false, false));
    CHECK_FALSE (canInsertFromPicker (true, true, false));
    CHECK_FALSE (canInsertFromPicker (true, false, true));

    CHECK (pickerTitle (Source::Track, 2, "Vocal", "") == "Add plugin - TRK 3 Vocal");
    CHECK (pickerTitle (Source::Clip, 2, "Vocal", "vocal") == "Add plugin - Clip \"vocal\"");
    CHECK (pickerTitle (Source::Master, -1, "", "") == "Add plugin - Master");
    CHECK (masterTitle() == "FX - Master");
    CHECK (sourceHint (Source::Master, -1).contains ("master bus"));
    CHECK (chainCaption (Source::Master, 3) == "Chain (3)");
    CHECK (emptyChainTitle (Source::Master).contains ("master bus"));

    // Master source works without a track and has its own picker target.
    PanelInputs masterIn;
    masterIn.hasSession = true;
    masterIn.source = Source::Master;
    CHECK (decidePanelState (masterIn) == PanelState::EmptyChain);
    masterIn.hasSelection = true;
    masterIn.selectedBuiltin = true;
    CHECK (decidePanelState (masterIn) == PanelState::Builtin);

    const auto masterTarget = makePickerTarget (Source::Master, -1, {}, -1, {}, {});
    CHECK (masterTarget.valid);
    CHECK (masterTarget.title == "Add plugin - Master");
    CHECK (pickerTargetError (masterTarget, true, 0, -1, false).isEmpty());
    CHECK (pickerEmptyText().contains ("No known plugins yet"));
    CHECK (pickerItemLabel ("Dragonfly", "Hall", "VST3") == "Dragonfly / Hall  (VST3)");

    PanelInputs in;
    CHECK (decidePanelState (in) == PanelState::NoSession);
    in.hasSession = true;
    CHECK (decidePanelState (in) == PanelState::NoTrack);
    in.hasTrack = true;
    CHECK (decidePanelState (in) == PanelState::EmptyChain);
    in.source = Source::Clip;
    in.clipAvailable = false;
    CHECK (decidePanelState (in) == PanelState::NoAudioClips);
    in.clipAvailable = true;
    in.hasSelection = true;
    in.selectedBuiltin = true;
    CHECK (decidePanelState (in) == PanelState::Builtin);
    in.selectedBuiltin = false;
    in.selectedMissing = true;
    CHECK (decidePanelState (in) == PanelState::Missing);
    in.selectedMissing = false;
    in.editorWindowOpen = true;
    CHECK (decidePanelState (in) == PanelState::SeparateWindow);
    in.editorWindowOpen = false;
    in.editorCreateFailed = true;
    CHECK (decidePanelState (in) == PanelState::EditorError);
    in.editorCreateFailed = false;
    in.hasEmbeddedEditor = true;
    CHECK (decidePanelState (in) == PanelState::EmbeddedEditor);
    in.hasEmbeddedEditor = false;
    CHECK (decidePanelState (in) == PanelState::NoInWindowEditor);

    CHECK (panelTitle (PanelState::Missing, Source::Track) == "Plugin not found.");
    CHECK (panelBody (PanelState::NoInWindowEditor).contains ("editor window"));
    CHECK (panelIsCard (PanelState::Missing));
    CHECK_FALSE (panelIsCard (PanelState::EmptyChain));
    CHECK (footerText (PanelState::Builtin).startsWith ("Drag = one undo step"));
    CHECK (footerText (PanelState::EmbeddedEditor).contains ("not undoable"));
    CHECK (footerText (PanelState::SeparateWindow).contains ("not undoable"));
    CHECK (footerText (PanelState::NoInWindowEditor).isEmpty());
}

TEST_CASE ("fx window: editor key covers source/track/clip/kind/index/type")
{
    using namespace rrs::fxwin;

    EditorKey base;
    base.source = Source::Track;
    base.trackIndex = 1;
    base.index = 0;
    base.builtin = false;
    CHECK (base.isValid());

    EditorKey other = base;
    CHECK (other == base);

    other.trackIndex = 2;
    CHECK (other != base);

    other = base;
    other.source = Source::Clip;
    other.clipId = "clip-1";
    CHECK (other.isValid());
    CHECK (other != base);

    other.index = 1;
    CHECK (other != base);

    EditorKey builtin = base;
    builtin.builtin = true;
    builtin.typeId = "reverb";
    CHECK (builtin != base);

    EditorKey another = builtin;
    another.typeId = "delay";
    CHECK (another != builtin);

    EditorKey invalid;
    invalid.trackIndex = -1;
    CHECK_FALSE (invalid.isValid());

    EditorKey clipNoId = base;
    clipNoId.source = Source::Clip;
    CHECK_FALSE (clipNoId.isValid());
}

TEST_CASE ("fx window: editor host layout (fixed vs resizable)")
{
    using namespace rrs::fxwin;

    const auto fixed = layoutEditorHost (600, 400, 300, 200, false, 0, 0, 0, 0);
    CHECK (fixed.containerWidth == 600);
    CHECK (fixed.containerHeight == 400);
    CHECK (fixed.editorX == (600 - 300) / 2);
    CHECK (fixed.editorY == 8);
    CHECK (fixed.editorWidth == 300);
    CHECK (fixed.editorHeight == 200);
    CHECK (fixed.fit);

    // A fixed editor larger than the viewport: the container still equals the
    // viewport (no editor scroll — the native view cannot be clipped by a Viewport)
    // and the layout reports `fit == false`.
    const auto fixedBig = layoutEditorHost (300, 200, 500, 400, false, 0, 0, 0, 0);
    CHECK (fixedBig.editorX == 8);
    CHECK (fixedBig.editorY == 8);
    CHECK (fixedBig.containerWidth == 300);
    CHECK (fixedBig.containerHeight == 200);
    CHECK_FALSE (fixedBig.fit);

    const auto resized = layoutEditorHost (600, 400, 300, 200, true, 180, 120, 900, 700);
    CHECK (resized.editorX == 8);
    CHECK (resized.editorY == 8);
    CHECK (resized.editorWidth == 584);
    CHECK (resized.editorHeight == 384);
    CHECK (resized.containerWidth == 600);
    CHECK (resized.containerHeight == 400);
    CHECK (resized.fit);

    const auto maxed = layoutEditorHost (1000, 500, 0, 0, true, 200, 100, 640, 320);
    CHECK (maxed.editorWidth == 640);
    CHECK (maxed.editorHeight == 320);
    CHECK (maxed.containerWidth == 1000);
    CHECK (maxed.containerHeight == 500);
    CHECK (maxed.fit);

    // Resizable whose minimum does not fit: the container is the viewport, not the
    // oversized minimum; the editor must be hidden.
    const auto minned = layoutEditorHost (300, 200, 0, 0, true, 400, 250, 900, 700);
    CHECK (minned.editorWidth == 400);
    CHECK (minned.editorHeight == 250);
    CHECK (minned.containerWidth == 300);
    CHECK (minned.containerHeight == 200);
    CHECK_FALSE (minned.fit);

    // Exact boundary: inset on both sides fits; one pixel more does not.
    const auto exact = layoutEditorHost (316, 216, 300, 200, false, 0, 0, 0, 0);
    CHECK (exact.fit);
    const auto oneOver = layoutEditorHost (315, 216, 300, 200, false, 0, 0, 0, 0);
    CHECK_FALSE (oneOver.fit);

    // Degenerate viewport: cannot fit anything.
    CHECK_FALSE (layoutEditorHost (0, 0, 300, 200, false, 0, 0, 0, 0).fit);
}

TEST_CASE ("fx window: editor host reports fit and hides a too-large editor")
{
    using namespace rrs::fxwin;

    const auto fixedBig = layoutEditorHost (300, 200, 500, 400, false, 0, 0, 0, 0);
    CHECK_FALSE (fixedBig.fit);
    CHECK (fixedBig.containerWidth <= 300);
    CHECK (fixedBig.containerHeight <= 200);

    // Too large: the editor is hidden (the slot keeps ownership) and the card is shown.
    const auto hidden = presentEditorHost (true, fixedBig);
    CHECK_FALSE (hidden.editorVisible);
    CHECK (hidden.showFitCard);

    // Enlarging the window with the SAME editor/key shows it again without recreating.
    const auto enlarged = layoutEditorHost (700, 600, 500, 400, false, 0, 0, 0, 0);
    CHECK (enlarged.fit);
    const auto shown = presentEditorHost (true, enlarged);
    CHECK (shown.editorVisible);
    CHECK_FALSE (shown.showFitCard);

    // No editor at all: no card, nothing visible.
    const auto noEditor = presentEditorHost (false, fixedBig);
    CHECK_FALSE (noEditor.editorVisible);
    CHECK_FALSE (noEditor.showFitCard);

    // Resizable minimum larger than the viewport is hidden the same way.
    const auto minned = layoutEditorHost (300, 200, 0, 0, true, 400, 250, 900, 700);
    CHECK_FALSE (minned.fit);
    const auto hiddenResizable = presentEditorHost (true, minned);
    CHECK_FALSE (hiddenResizable.editorVisible);
    CHECK (hiddenResizable.showFitCard);

    // ASCII card strings name the editor size and point to Open in window.
    CHECK (editorTooLargeTitle (500, 400) == "Editor 500x400 does not fit");
    CHECK (editorTooLargeBody() == "Enlarge the FX window or use Open in window.");

    // Resizable plugin that resized ITSELF: re-check its bounds against the viewport
    // (same fit-or-hide rule, no recreation).
    CHECK (editorBoundsFitViewport ({ 8, 8, 500, 400 }, 600, 500));
    CHECK_FALSE (editorBoundsFitViewport ({ 8, 8, 700, 400 }, 600, 500));
    CHECK (editorBoundsFitViewport ({ 8, 8, 584, 384 }, 600, 400));
    CHECK_FALSE (editorBoundsFitViewport ({ 8, 8, 585, 384 }, 600, 400));
    CHECK_FALSE (editorBoundsFitViewport ({ 8, 8, 0, 0 }, 600, 500));
    CHECK (editorBoundsFitViewport ({ 0, 0, 584, 384 }, 600, 400));
    CHECK_FALSE (editorBoundsFitViewport ({ 8, 8, 610, 400 }, 600, 500));
}

TEST_CASE ("overlay geometry: clamp keeps a window inside a shrinking area")
{
    using namespace rrs::overlaywin;

    const juce::Rectangle<int> overlay (20, 20, 1400, 860); // 1440x900 main reduced(20)
    Geometry g { 200, 150, 1000, 640 };

    auto clamped = clampToOverlay (g, overlay, 840, 560);
    CHECK (clamped.x == 200);
    CHECK (clamped.y == 150);
    CHECK (clamped.width == 1000);
    CHECK (clamped.height == 640);
    CHECK (overlay.contains (boundsOf (clamped)));

    // Shrink the main window: the window stays wholly inside and keeps the min size
    // when possible.
    const juce::Rectangle<int> small (20, 20, 600, 400);
    clamped = clampToOverlay (g, small, 840, 560);
    CHECK (clamped.width == 600);
    CHECK (clamped.height == 400);
    CHECK (clamped.x == 20);
    CHECK (clamped.y == 20);
    CHECK (small.contains (boundsOf (clamped)));

    // A moved window right/bottom is clamped back so no edge hangs outside.
    clamped = clampToOverlay ({ 1380, 840, 300, 200 }, overlay, 120, 80);
    CHECK (clamped.x == overlay.getRight() - 300);
    CHECK (clamped.y == overlay.getBottom() - 200);
    CHECK (overlay.contains (boundsOf (clamped)));

    // The minimum yields to the area when the area is smaller.
    const auto tiny = clampToOverlay ({ 0, 0, 1000, 640 }, { 0, 0, 200, 100 }, 840, 560);
    CHECK (tiny.width == 200);
    CHECK (tiny.height == 100);

    // Centred default inside the overlay.
    const auto centred = defaultCentred (overlay, 560, 420);
    CHECK (centred.width == 560);
    CHECK (centred.height == 420);
    CHECK (centred.x == overlay.getX() + (overlay.getWidth() - 560) / 2);
    CHECK (centred.y == overlay.getY() + (overlay.getHeight() - 420) / 2);
}

TEST_CASE ("overlay geometry: header drag moves and edge resize respects the minimum size")
{
    using namespace rrs::overlaywin;

    const Geometry start { 100, 80, 600, 420 };
    const juce::Rectangle<int> overlay (20, 20, 1060, 760);

    // Header drag: a >3 px move translates the window (the test checks the pure
    // translation; the gesture threshold is 3 px in the panels).
    CHECK (dragThreshold == 3);
    const auto moved = clampToOverlay (moveBy (start, 40, -25), overlay, 420, 280);
    CHECK (moved.x == 140);
    CHECK (moved.y == 55);
    CHECK (moved.width == 600);
    CHECK (moved.height == 420);

    // Right/bottom resize grows/shrinks the size.
    const auto rightGrow = resizeBy (start, edgeRight, 50, 0, 420, 280);
    CHECK (rightGrow.width == 650);
    CHECK (rightGrow.x == 100);
    const auto bottomShrink = resizeBy (start, edgeBottom, 0, -100, 420, 280);
    CHECK (bottomShrink.height == 320);
    CHECK (bottomShrink.y == 80);

    // Left/top edges keep the opposite edge anchored.
    const auto leftGrow = resizeBy (start, edgeLeft, -40, 0, 420, 280);
    CHECK (leftGrow.width == 640);
    CHECK (leftGrow.x == 60);
    const auto topShrink = resizeBy (start, edgeTop, 0, 30, 420, 280);
    CHECK (topShrink.height == 390);
    CHECK (topShrink.y == 110);

    // Minimum sizes are respected for every edge (no inversion/negative size).
    const auto minRight = resizeBy (start, edgeRight, -2000, 0, 420, 280);
    CHECK (minRight.width == 420);
    const auto minLeft = resizeBy (start, edgeLeft, 2000, 0, 420, 280);
    CHECK (minLeft.width == 420);
    CHECK (minLeft.x == 100 + 600 - 420);
    const auto minBottom = resizeBy (start, edgeBottom, 0, -2000, 420, 280);
    CHECK (minBottom.height == 280);
    const auto minTop = resizeBy (start, edgeTop, 0, 2000, 420, 280);
    CHECK (minTop.height == 280);
    CHECK (minTop.y == 80 + 420 - 280);

    // Left/top anchor + full-geometry cancel: the resized geometry carries the
    // moved origin; restoring the gesture-start geometry (cancel) returns the exact
    // original origin AND size after the overlay clamp.
    const auto leftAnchored = resizeBy (start, edgeLeft, -40, 0, 420, 280);
    CHECK (leftAnchored.x == 60);
    CHECK (leftAnchored.width == 640);
    const auto leftClamped = clampToOverlay (leftAnchored, overlay, 420, 280);
    CHECK (leftClamped.x == 60);
    CHECK (leftClamped.width == 640);
    const auto topAnchored = resizeBy (start, edgeTop, 0, -30, 420, 280);
    CHECK (topAnchored.y == 50);
    CHECK (topAnchored.height == 450);
    // A resize that pushed past the overlay is clamped, then cancelling restores the
    // whole start geometry (not just width/height, which used to leave x/y shifted).
    const auto pastEdge = clampToOverlay (resizeBy (start, edgeLeft, -300, 0, 420, 280),
                                          overlay, 420, 280);
    CHECK (pastEdge.x == overlay.getX());
    const auto cancelled = clampToOverlay (start, overlay, 420, 280);
    CHECK (cancelled.x == start.x);
    CHECK (cancelled.y == start.y);
    CHECK (cancelled.width == start.width);
    CHECK (cancelled.height == start.height);

    // A shrinking main window clamps only the DISPLAYED geometry: the preferred
    // geometry variable itself is untouched when the area grows back.
    const Geometry preferred = start;
    const auto shrunkDisplay = clampToOverlay (preferred, { 20, 20, 400, 300 }, 420, 280);
    CHECK (shrunkDisplay.width == 400);
    CHECK (preferred.width == 600);   // preferred was not mutated by the display clamp
    CHECK (preferred.height == 420);
    const auto regrownDisplay = clampToOverlay (preferred, overlay, 420, 280);
    CHECK (regrownDisplay.width == 600);
    CHECK (regrownDisplay.height == 420);

    // Header drag hit test only hits the exposed title rectangle.
    const juce::Rectangle<int> title (14, 14, 400, 36);
    CHECK (hitTitle (title, { 20, 20 }));
    CHECK_FALSE (hitTitle (title, { 500, 20 }));
    CHECK_FALSE (hitTitle (title, { 20, 100 }));

    // Edge hit zones: 6 px border, 12 px corner (matches FxWindowModel).
    CHECK (resizeBorder == 6);
    CHECK (resizeCorner == 12);
    const juce::Rectangle<int> panel (0, 0, 600, 420);
    CHECK (hitEdges (panel, { 3, 200 }) == edgeLeft);
    CHECK (hitEdges (panel, { 596, 200 }) == edgeRight);
    CHECK (hitEdges (panel, { 300, 2 }) == edgeTop);
    CHECK (hitEdges (panel, { 300, 418 }) == edgeBottom);
    CHECK (hitEdges (panel, { 2, 2 }) == (edgeLeft | edgeTop));
    CHECK (hitEdges (panel, { 598, 418 }) == (edgeRight | edgeBottom));
    CHECK (hitEdges (panel, { 300, 200 }) == 0);

    // Key naming matches the persisted keys (FX keeps its existing Width/Height).
    CHECK (settingKey (fxWindowKeyPrefix, Field::x) == "ui.fxWindowX");
    CHECK (settingKey (fxWindowKeyPrefix, Field::y) == "ui.fxWindowY");
    CHECK (settingKey (fxWindowKeyPrefix, Field::width) == "ui.fxWindowWidth");
    CHECK (settingKey (fxWindowKeyPrefix, Field::height) == "ui.fxWindowHeight");
    CHECK (settingKey (markupWindowKeyPrefix, Field::x) == "ui.markupWindowX");
    CHECK (settingKey (markupWindowKeyPrefix, Field::y) == "ui.markupWindowY");
    CHECK (settingKey (markupWindowKeyPrefix, Field::width) == "ui.markupWindowWidth");
    CHECK (settingKey (markupWindowKeyPrefix, Field::height) == "ui.markupWindowHeight");
}

TEST_CASE ("overlay geometry: missing or garbage keys fall back to the default centre")
{
    using namespace rrs::overlaywin;

    const juce::Rectangle<int> overlay (20, 20, 1400, 860);

    // Old settings (only the size keys): x/y missing (-1) -> centred.
    const auto centred = readSavedGeometry (-1, -1, 1180, 720, overlay, 560, 420, 420, 280);
    CHECK (centred.width == 1180);
    CHECK (centred.height == 720);
    CHECK (centred.x == overlay.getX() + (overlay.getWidth() - 1180) / 2);
    CHECK (centred.y == overlay.getY() + (overlay.getHeight() - 720) / 2);

    // Missing size keys -> default size, centred.
    const auto defaults = readSavedGeometry (-1, -1, 0, 0, overlay, 560, 420, 420, 280);
    CHECK (defaults.width == 560);
    CHECK (defaults.height == 420);
    CHECK (defaults.x == overlay.getX() + (overlay.getWidth() - 560) / 2);

    // Garbage size (negative / absurd) -> default size; valid position kept & clamped.
    const auto garbageSize = readSavedGeometry (30, 40, -10, 999999, overlay, 560, 420, 420, 280);
    CHECK (garbageSize.width == 560);
    CHECK (garbageSize.height == 420);
    CHECK (garbageSize.x == 30);
    CHECK (garbageSize.y == 40);

    // Garbage position -> centred.
    const auto garbagePos = readSavedGeometry (999999, -50, 600, 400, overlay, 560, 420, 420, 280);
    CHECK (garbagePos.width == 600);
    CHECK (garbagePos.height == 400);
    CHECK (garbagePos.x == overlay.getX() + (overlay.getWidth() - 600) / 2);

    // Valid saved geometry is clamped to the overlay (never hangs outside).
    const auto saved = readSavedGeometry (1390, 850, 600, 400, overlay, 560, 420, 420, 280);
    CHECK (saved.x == overlay.getRight() - 600);
    CHECK (saved.y == overlay.getBottom() - 400);
    CHECK (overlay.contains (boundsOf (saved)));
}

TEST_CASE ("region scenes: the follow-regions setting defaults off and tolerates garbage")
{
    using namespace rrs::regionscenes;

    CHECK (juce::String (followRegionsSettingKey) == "ui.scenesFollowRegions");
    CHECK_FALSE (defaultFollowRegionsEnabled);
    CHECK_FALSE (parseFollowRegionsSetting (""));
    CHECK_FALSE (parseFollowRegionsSetting ("0"));
    CHECK_FALSE (parseFollowRegionsSetting ("false"));
    CHECK_FALSE (parseFollowRegionsSetting ("maybe"));
    CHECK_FALSE (parseFollowRegionsSetting ("2"));
    CHECK_FALSE (parseFollowRegionsSetting ("truee"));
    CHECK_FALSE (parseFollowRegionsSetting ("yes"));
    CHECK (parseFollowRegionsSetting ("1"));
    CHECK (parseFollowRegionsSetting ("true"));
    CHECK (parseFollowRegionsSetting (" TRUE "));
    CHECK (parseFollowRegionsSetting ("True"));
    CHECK (serializeFollowRegionsSetting (true) == "1");
    CHECK (serializeFollowRegionsSetting (false) == "0");
    CHECK (parseFollowRegionsSetting (serializeFollowRegionsSetting (true)));
    CHECK_FALSE (parseFollowRegionsSetting (serializeFollowRegionsSetting (false)));

    // A failed restore turns the stored preference OFF (it follows the controller's
    // ACTUAL mode instead of leaving ON while the checkbox reads OFF).
    CHECK_FALSE (syncFollowRegionsPreference (true, false));
    CHECK (syncFollowRegionsPreference (false, true));
    CHECK (syncFollowRegionsPreference (true, true));
    CHECK_FALSE (syncFollowRegionsPreference (false, false));
}

TEST_CASE ("fx window: title row reserves the control strip on the right (no overlap)")
{
    using namespace rrs::fxwin;

    const juce::Rectangle<int> titleArea (14, 14, 972, 36);
    const auto trackLayout = layoutTitleRow (titleArea, Source::Track);
    const auto clipLayout = layoutTitleRow (titleArea, Source::Clip);

    // The title text gets the left part; its right edge stops at the control strip.
    CHECK (trackLayout.titleText.getX() == titleArea.getX());
    CHECK (trackLayout.titleText.getRight() == titleArea.getRight() - titleRightStripWidth);
    CHECK (trackLayout.titleText.getRight() <= trackLayout.trackChip.getX());
    CHECK (trackLayout.titleText.getWidth() > 0);

    // Chips do not jump between Track and Clip (fixed strip / segments stay put).
    CHECK (trackLayout.trackChip == clipLayout.trackChip);
    CHECK (trackLayout.clipChip == clipLayout.clipChip);
    CHECK (trackLayout.clipBox == clipLayout.clipBox);
    CHECK (trackLayout.counter == clipLayout.counter);
    CHECK_FALSE (trackLayout.clipControlsVisible);
    CHECK (clipLayout.clipControlsVisible);

    // Exact geometry inside the right strip, in order: Track, Clip, Master, clipBox, counter.
    CHECK (trackLayout.trackChip.getX() == titleArea.getRight() - titleRightStripWidth);
    CHECK (trackLayout.trackChip.getWidth() == titleChipWidth);
    CHECK (trackLayout.clipChip.getX() == trackLayout.trackChip.getRight() + titleChipGap);
    CHECK (trackLayout.masterChip.getX() == trackLayout.clipChip.getRight() + titleChipGap);
    CHECK (trackLayout.clipBox.getX() == trackLayout.masterChip.getRight() + titleControlGap);
    CHECK (trackLayout.clipBox.getWidth() == titleClipBoxWidth);
    CHECK (trackLayout.counter.getX() == trackLayout.clipBox.getRight() + titleControlGap);
    CHECK (trackLayout.counter.getRight() == titleArea.getRight());
    CHECK (trackLayout.counter.getWidth() == titleCounterWidth);

    // Every control sits inside the title row and inside the row's bounds.
    CHECK (titleArea.contains (trackLayout.trackChip));
    CHECK (titleArea.contains (trackLayout.clipChip));
    CHECK (titleArea.contains (trackLayout.masterChip));
    CHECK (titleArea.contains (trackLayout.clipBox));
    CHECK (titleArea.contains (trackLayout.counter));

    // Tiny row: never negative widths / never overlaps the title area.
    const juce::Rectangle<int> tiny (0, 0, 120, 36);
    const auto tinyLayout = layoutTitleRow (tiny, Source::Clip);
    CHECK (tinyLayout.titleText.getWidth() == 0);
    CHECK (tinyLayout.titleText.getRight() <= 0);
}

TEST_CASE ("fx window: missing plugin releases the editor attempt; picker target is captured")
{
    using namespace rrs::fxwin;

    CHECK_FALSE (shouldAttemptEditor (true, false, false));
    CHECK_FALSE (shouldAttemptEditor (false, true, false));
    CHECK_FALSE (shouldAttemptEditor (false, false, true));
    CHECK (shouldAttemptEditor (false, false, false));

    const auto target = makePickerTarget (Source::Clip, 2, "clip-1", 4, "Vocal", "vocal");
    CHECK (target.valid);
    CHECK (target.source == Source::Clip);
    CHECK (target.trackIndex == 2);
    CHECK (target.clipId == "clip-1");
    CHECK (target.clipIndex == 4);
    CHECK (target.title == "Add plugin - Clip \"vocal\"");

    // Captured title/target do not follow later UI changes.
    auto changed = target;
    changed.source = Source::Track;
    changed.clipId.clear();
    CHECK (target.title == "Add plugin - Clip \"vocal\"");

    // Valid target: error empty; vanished clip / missing track / missing session.
    CHECK (pickerTargetError (target, true, 3, 4, true).isEmpty());
    CHECK (pickerTargetError (target, false, 3, 4, true) == "No open session.");
    CHECK (pickerTargetError (target, true, 2, 4, true) == "No such track.");
    CHECK (pickerTargetError (target, true, 3, -1, false) == "The clip no longer exists.");
    CHECK (pickerTargetError (target, true, 3, 4, false) == "The clip no longer exists.");

    const auto trackTarget = makePickerTarget (Source::Track, 1, "ignored", 9, "Vocal", "");
    CHECK (trackTarget.valid);
    CHECK (trackTarget.clipId.isEmpty());
    CHECK (trackTarget.clipIndex == -1);
    CHECK (trackTarget.title == "Add plugin - TRK 2 Vocal");
    CHECK (pickerTargetError (trackTarget, true, 3, -1, false).isEmpty());

    const auto missingClipTarget = makePickerTarget (Source::Clip, 1, "", -1, "Vocal", "");
    CHECK_FALSE (missingClipTarget.valid);
    CHECK (pickerTargetError (missingClipTarget, true, 3, -1, false) == "No plugin target.");
}

//==============================================================================
// P0.5 — EN/RU UI localization catalog + language setting.
namespace
{
    struct ScopedUiLanguage
    {
        explicit ScopedUiLanguage (rrs::UiLanguage language)
            : previous (rrs::currentLanguage())
        {
            rrs::setCurrentLanguage (language);
        }

        ~ScopedUiLanguage() { rrs::setCurrentLanguage (previous); }

        rrs::UiLanguage previous;
    };

    bool containsCyrillic (const juce::String& text)
    {
        for (auto c : text)
            if (c >= 0x0400 && c <= 0x04FF)
                return true;

        return false;
    }

    bool allowedEnChar (juce::juce_wchar c)
    {
        return (c >= 0x20 && c <= 0x7E) || c == '\n' || c == '\t' || c == '\r';
    }

    bool onlyAllowedRuChars (const juce::String& text)
    {
        for (auto c : text)
            if (! ((c >= 0x20 && c <= 0x7E) || c == '\n' || c == '\t' || c == '\r'
                   || (c >= 0x0400 && c <= 0x04FF)))
                return false;

        return true;
    }

    std::vector<juce::String> placeholderNames (const juce::String& text)
    {
        std::vector<juce::String> names;
        const auto utf8 = text.toRawUTF8();
        const auto length = (int) text.length();

        for (int i = 0; i < length; ++i)
        {
            if (text[i] != '{')
                continue;

            const auto close = text.indexOfChar (i + 1, '}');

            if (close <= i + 1)
                continue;

            const auto name = text.substring (i + 1, close);
            bool valid = name.isNotEmpty();

            for (auto c : name)
                if (! juce::CharacterFunctions::isLetterOrDigit (c) && c != '_')
                    valid = false;

            if (valid)
                names.push_back (name);

            i = close;
        }

        juce::ignoreUnused (utf8);
        std::sort (names.begin(), names.end());
        return names;
    }

    int textWidth (const juce::Font& font, const juce::String& text)
    {
        return juce::GlyphArrangement::getStringWidthInt (font, text);
    }
}

TEST_CASE ("ui text: every key has non-empty EN and RU and matching placeholders")
{
    using namespace rrs;

    auto check = [] (TextKey key)
    {
        const auto en = uiText (key, UiLanguage::En);
        const auto ru = uiText (key, UiLanguage::Ru);
        INFO ("EN: " << en.toStdString() << " RU: " << ru.toStdString());
        CHECK (en.isNotEmpty());
        CHECK (ru.isNotEmpty());
        CHECK (placeholderNames (en) == placeholderNames (ru));

        for (auto c : en)
        {
            CHECK (allowedEnChar (c));
            CHECK (c <= 0x7E);
        }
    };

#define RRS_TEST_KEY(name) check (TextKey::name);
    RRS_UI_TEXT_KEYS(RRS_TEST_KEY)
#undef RRS_TEST_KEY
}

TEST_CASE ("ui language: settings parse leniently and system resolves from the locale tag")
{
    using namespace rrs;

    CHECK (parseLanguageSetting ("") == LanguageSetting::System);
    CHECK (parseLanguageSetting ("   ") == LanguageSetting::System);
    CHECK (parseLanguageSetting ("system") == LanguageSetting::System);
    CHECK (parseLanguageSetting ("SYSTEM") == LanguageSetting::System);
    CHECK (parseLanguageSetting ("garbage") == LanguageSetting::System);
    CHECK (parseLanguageSetting ("en") == LanguageSetting::En);
    CHECK (parseLanguageSetting (" EN ") == LanguageSetting::En);
    CHECK (parseLanguageSetting ("ru") == LanguageSetting::Ru);
    CHECK (parseLanguageSetting (" Ru ") == LanguageSetting::Ru);

    CHECK (languageSettingToString (LanguageSetting::System) == "system");
    CHECK (languageSettingToString (LanguageSetting::En) == "en");
    CHECK (languageSettingToString (LanguageSetting::Ru) == "ru");
    CHECK (parseLanguageSetting (languageSettingToString (LanguageSetting::Ru))
           == LanguageSetting::Ru);

    CHECK (resolveLanguage (LanguageSetting::System, "ru") == UiLanguage::Ru);
    CHECK (resolveLanguage (LanguageSetting::System, "ru-RU") == UiLanguage::Ru);
    CHECK (resolveLanguage (LanguageSetting::System, "ru_RU") == UiLanguage::Ru);
    CHECK (resolveLanguage (LanguageSetting::System, "RU-ru") == UiLanguage::Ru);
    CHECK (resolveLanguage (LanguageSetting::System, "en") == UiLanguage::En);
    CHECK (resolveLanguage (LanguageSetting::System, "en-US") == UiLanguage::En);
    CHECK (resolveLanguage (LanguageSetting::System, "de-DE") == UiLanguage::En);
    CHECK (resolveLanguage (LanguageSetting::System, "rus") == UiLanguage::En);
    CHECK (resolveLanguage (LanguageSetting::System, "") == UiLanguage::En);

    // Explicit choices win over the locale.
    CHECK (resolveLanguage (LanguageSetting::En, "ru-RU") == UiLanguage::En);
    CHECK (resolveLanguage (LanguageSetting::Ru, "en-US") == UiLanguage::Ru);
}

TEST_CASE ("ui text: current language defaults to English, switches and falls back to EN")
{
    using namespace rrs;

    CHECK (currentLanguage() == UiLanguage::En);
    CHECK (tr (TextKey::Fx_BadgeMissing) == "Missing");
    CHECK (tr (TextKey::Common_Cancel) == "Cancel");

    {
        const ScopedUiLanguage ru (UiLanguage::Ru);
        CHECK (currentLanguage() == UiLanguage::Ru);
        CHECK (tr (TextKey::Fx_BadgeMissing) == uiText (TextKey::Fx_BadgeMissing, UiLanguage::Ru));
        CHECK (containsCyrillic (tr (TextKey::Fx_BadgeMissing)));
        CHECK (tr (TextKey::Fx_AddedStatus, { { "label", "Reverb" } })
               == "Добавлено: Reverb.");
    }

    CHECK (currentLanguage() == UiLanguage::En);
    CHECK (tr (TextKey::Fx_BadgeMissing) == "Missing");

    // A locale that is neither ru nor a system choice falls back to English.
    CHECK (resolveLanguage (parseLanguageSetting ("de-DE"), "de-DE") == UiLanguage::En);
    CHECK (resolveLanguage (parseLanguageSetting ("bogus"), "ru-RU") == UiLanguage::Ru);
}

TEST_CASE ("ui text: RU strings stay within fixed-slot budgets")
{
    using namespace rrs;

    const ScopedUiLanguage ru (UiLanguage::Ru);

    // Mirror BrandButton's shared spacing constants (the unit binary does not
    // link the GUI module, so it cannot include BrandButton.h).
    constexpr int buttonPadX = 12;
    constexpr int buttonMaxWidth = 168;

    // Chips (68 px slot) — Track/Clip in the FX title, built-in/missing badges.
    const auto chipFont = brand::uiMedium (14.0f);
    const auto fitsChip = [&] (TextKey key)
    {
        return textWidth (chipFont, tr (key)) + 2 * buttonPadX <= fxwin::titleChipWidth;
    };
    CHECK (fitsChip (TextKey::Common_Track));
    CHECK (fitsChip (TextKey::Common_Clip));

    const auto badgeFont = brand::uiMedium (10.0f);
    const auto fitsBadge = [&] (TextKey key)
    {
        return textWidth (badgeFont, tr (key)) <= fxwin::titleChipWidth;
    };
    CHECK (fitsBadge (TextKey::Fx_BadgeBuiltIn));
    CHECK (fitsBadge (TextKey::Fx_BadgeMissing));

    // Buttons: preferred width (2*padX + text) never exceeds the 168 px cap.
    const TextKey buttons[] = {
        TextKey::Fx_AddBuiltinButton, TextKey::Fx_AddPluginButton,
        TextKey::Common_OpenInWindow, TextKey::Fx_BringToFrontButton,
        TextKey::Fx_EmbedButton, TextKey::Fx_RetryButton,
        TextKey::Plugin_InsertBuiltinButton, TextKey::Plugin_SavePresetButton,
        TextKey::Plugin_LoadPresetButton, TextKey::Routing_NewBus,
        TextKey::Routing_Assign, TextKey::Routing_Unassign,
        TextKey::Device_ApplyButton, TextKey::Device_RescanButton,
        TextKey::Inputs_RemoveUnusedButton, TextKey::Concert_RecordButton,
        TextKey::Concert_OpenButton,
        TextKey::Main_BtnExportRegion, TextKey::Main_BtnClearRegion,
        TextKey::Main_BtnSaveAs, TextKey::Main_BtnRemoveTrack,
        TextKey::Main_BtnTrackHeight, TextKey::Main_BtnClipWaveform,
        TextKey::Main_BtnExportStems, TextKey::Main_BtnAddTrack,
        TextKey::Main_BtnMidiTrack, TextKey::Main_BtnPianoRoll,
        TextKey::Common_Reset,
    };
    const auto buttonFont = brand::uiMedium (14.0f);

    for (auto key : buttons)
    {
        INFO ("button key " << (int) key << " text " << tr (key));
        CHECK (textWidth (buttonFont, tr (key)) + 2 * buttonPadX <= buttonMaxWidth);
    }

    // The FX action row gives some buttons explicit tighter widths.
    CHECK (textWidth (buttonFont, tr (TextKey::Fx_AddBuiltinButton)) + 2 * buttonPadX <= 112);
    CHECK (textWidth (buttonFont, tr (TextKey::Fx_AddPluginButton)) + 2 * buttonPadX <= 112);
    CHECK (textWidth (buttonFont, tr (TextKey::Common_Close)) + 2 * buttonPadX <= 84);
    CHECK (textWidth (buttonFont, tr (TextKey::Common_Remove)) + 2 * buttonPadX <= 92);
    CHECK (textWidth (buttonFont, tr (TextKey::Common_OpenInWindow)) + 2 * buttonPadX <= 124);
    CHECK (textWidth (buttonFont, tr (TextKey::Fx_EmbedButton)) + 2 * buttonPadX <= 92);
    CHECK (textWidth (buttonFont, tr (TextKey::Fx_BringToFrontButton)) + 2 * buttonPadX <= 124);

    // Status row is 22 px tall; the 12 px UI font fits with room to spare.
    CHECK (brand::uiRegular (12.0f).getHeight() <= 22.0f);

    // Epic 8 phase 4: ruler labels fit the snap chip (text + 8 px padding) and
    // the tooltips stay within the 360 px tooltip budget at 12 px UI font.
    for (const auto key : { TextKey::Timeline_FitButton, TextKey::Timeline_SnapChipOff,
                            TextKey::Timeline_SnapChipTenth, TextKey::Timeline_SnapChipQuarter,
                            TextKey::Timeline_SnapChipSecond })
    {
        INFO ("ruler label " << (int) key << " " << tr (key).toStdString());
        CHECK (textWidth (brand::uiMedium (10.0f), tr (key))
               <= (double) ruler_controls::snapChipWidth - 8.0);
    }

    for (const auto key : { TextKey::Timeline_ZoomOutTip, TextKey::Timeline_ZoomInTip,
                            TextKey::Timeline_ZoomFitTip, TextKey::Timeline_SnapTooltip })
    {
        INFO ("ruler tooltip " << (int) key << " " << tr (key).toStdString());
        CHECK (textWidth (brand::uiRegular (12.0f), tr (key)) <= 360.0);
    }

    // Guidance: labels fit the 150 px parameter label column and hints stay at
    // most two lines in the panel's right column (360 px per line budget).
    for (const auto& effect : fxguide::catalogue())
        for (const auto& param : effect.parameters)
        {
            INFO ("guidance " << param.key.toStdString());
            CHECK (textWidth (brand::uiRegular (12.0f), param.label) <= 150);
            CHECK (textWidth (brand::uiRegular (12.0f), param.hint) <= 2 * 360);
        }
}

TEST_CASE ("ui text: concert retake and inputs collapse strings")
{
    using namespace rrs;

    {
        const ScopedUiLanguage en (UiLanguage::En);
        CHECK (tr (TextKey::Concert_RetakeTitle) == "Start recording again?");
        CHECK (tr (TextKey::Concert_RetakeBody) == "Old clips will be overwritten.");
        CHECK (tr (TextKey::Inputs_CollapseTip).isNotEmpty());
        CHECK (tr (TextKey::Inputs_ExpandTip).isNotEmpty());
        CHECK (tr (TextKey::Inputs_CollapseTip) != tr (TextKey::Inputs_ExpandTip));
    }

    {
        const ScopedUiLanguage ru (UiLanguage::Ru);
        CHECK (tr (TextKey::Concert_RetakeTitle) == "Начать запись заново?");
        CHECK (tr (TextKey::Concert_RetakeBody) == "Старые клипы будут перезаписаны.");

        // Both dialog strings fit one AlertWindow message line, and the tooltips stay
        // within a normal tooltip width budget (12 px UI font).
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Concert_RetakeTitle)) <= 360);
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Concert_RetakeBody)) <= 360);
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Inputs_CollapseTip)) <= 360);
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Inputs_ExpandTip)) <= 360);

        // FR-CAP-31 guard text: fits two lines (720 px at 12 px UI font).
        CHECK (containsCyrillic (tr (TextKey::Concert_ChannelLockedStatus)));
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Concert_ChannelLockedStatus)) <= 720);
    }
}

TEST_CASE ("ui text: RU validation and notices are Cyrillic")
{
    using namespace rrs;

    const TextKey keys[] = {
        TextKey::Marker_EnterTime, TextKey::Marker_UseTimeFormat, TextKey::Marker_NotATime,
        TextKey::Marker_MinSecBelow60, TextKey::Marker_SecBelow60, TextKey::Marker_NameRequired,
        TextKey::Marker_NameTooLong, TextKey::Rename_RoleEmpty, TextKey::Rename_RoleUnusable,
        TextKey::Rename_RoleDuplicate, TextKey::Rename_TrackForbiddenChars,
        TextKey::Rename_TrackEmpty, TextKey::Rename_TrackDuplicate, TextKey::Rename_RoleLocked,
        TextKey::RoutingList_NoInput, TextKey::RoutingList_DupeTake,
        TextKey::Fx_RemovedStatus, TextKey::Fx_AddedStatus, TextKey::Fx_ClipGoneNotice,
        TextKey::Fx_ClipLimitNotice, TextKey::Fx_MissingTitle, TextKey::Fx_EditorErrorTitle,
        TextKey::Fx_NoInWindowEditorBody, TextKey::Marker_NoGroupKey,
        TextKey::Inputs_NoUnused, TextKey::Inputs_NotOnDevice, TextKey::Inputs_RecAlreadyNone,
        TextKey::Inputs_AddTrackFailed, TextKey::Inputs_RoleSetFailed,
        TextKey::Main_SessionClosed, TextKey::Main_AddedTrackProblem,
        TextKey::Main_NoInputAssignedStatus, TextKey::Main_CannotRemoveRecording,
        TextKey::Recovery_RestoreFailed,
        TextKey::Concert_RetakeTitle, TextKey::Concert_RetakeBody,
        TextKey::Concert_ChannelLockedStatus,
        TextKey::Inputs_CollapseTip, TextKey::Inputs_ExpandTip,
    };

    for (auto key : keys)
    {
        const auto text = uiText (key, UiLanguage::Ru);
        INFO (text.toStdString());
        CHECK (containsCyrillic (text));
        CHECK (onlyAllowedRuChars (text));
    }

    // Every RU entry is ASCII + U+0400..U+04FF only (no typographic punctuation
    // or emoji); this mirrors tools/check_ui_ascii.py's allowlist in the unit suite.
    auto checkChars = [] (TextKey key)
    {
        const auto text = uiText (key, UiLanguage::Ru);
        INFO (text.toStdString());
        CHECK (onlyAllowedRuChars (text));
    };

#define RRS_TEST_RU_KEY(name) checkChars (TextKey::name);
    RRS_UI_TEXT_KEYS(RRS_TEST_RU_KEY)
#undef RRS_TEST_RU_KEY
}

TEST_CASE ("ui text: brand fonts have Cyrillic glyphs for RU keys")
{
    using namespace rrs;

    std::set<juce::juce_wchar> cyrillic;
    auto collect = [] (TextKey key, std::set<juce::juce_wchar>& into)
    {
        for (auto c : uiText (key, UiLanguage::Ru))
            if (c >= 0x0400)
                into.insert (c);
    };

#define RRS_TEST_GLYPH_KEY(name) collect (TextKey::name, cyrillic);
    RRS_UI_TEXT_KEYS(RRS_TEST_GLYPH_KEY)
#undef RRS_TEST_GLYPH_KEY

    REQUIRE_FALSE (cyrillic.empty());

    struct Face
    {
        brand::FontFamily family;
        brand::FontWeight weight;
    };
    const Face faces[] = {
        { brand::FontFamily::Inter, brand::FontWeight::Regular },
        { brand::FontFamily::Inter, brand::FontWeight::Medium },
        { brand::FontFamily::Inter, brand::FontWeight::SemiBold },
        { brand::FontFamily::Inter, brand::FontWeight::Bold },
        { brand::FontFamily::JetBrainsMono, brand::FontWeight::Regular },
        { brand::FontFamily::JetBrainsMono, brand::FontWeight::Medium },
    };

    for (const auto& face : faces)
    {
        const auto typeface = brand::getTypeface (face.family, face.weight);
        REQUIRE (typeface != nullptr);

        for (auto c : cyrillic)
            if (! typeface->getNominalGlyphForCodepoint (c).has_value())
            {
                INFO ("missing glyph U+" << juce::String::toHexString ((int) c).toStdString()
                      << " in family " << (int) face.family << " weight " << (int) face.weight);
                CHECK (false);
            }
    }
}

TEST_CASE ("ui engine text: every Engine key has EN, RU and matching placeholders")
{
    using namespace rrs;

    auto check = [] (TextKey key)
    {
        const auto en = uiText (key, UiLanguage::En);
        const auto ru = uiText (key, UiLanguage::Ru);
        INFO ("EN: " << en.toStdString() << " RU: " << ru.toStdString());
        CHECK (en.isNotEmpty());
        CHECK (ru.isNotEmpty());
        CHECK (placeholderNames (en) == placeholderNames (ru));
        CHECK (containsCyrillic (ru));
        CHECK (onlyAllowedRuChars (ru));
        CHECK (en.length() <= 1000);
        CHECK (ru.length() <= juce::jmax (3 * en.length(), 64));

        for (auto c : en)
        {
            CHECK (allowedEnChar (c));
            CHECK (c <= 0x7E);
        }
    };

#define RRS_TEST_ENGINE_KEY(name) check (TextKey::name);
    RRS_ENGINE_TEXT_KEYS(RRS_TEST_ENGINE_KEY)
#undef RRS_TEST_ENGINE_KEY

    // Engine EN entries are verbatim engine text: the channel-lock canonical string
    // and the pilot Session.cpp messages must not drift from the engine.
    CHECK (uiText (TextKey::Engine_ChannelLocked, UiLanguage::En)
           == juce::String (concertguard::channelLockedMessage));
    CHECK (uiText (TextKey::Engine_NoOpenSession, UiLanguage::En) == "No open session.");
    CHECK (uiText (TextKey::Engine_OpenSessionFirst, UiLanguage::En) == "Open a session first.");
    CHECK (uiText (TextKey::Engine_OpenSessionBeforeAddingTracks, UiLanguage::En)
           == "Open a session before adding tracks.");
    CHECK (uiText (TextKey::Engine_NoSuchTrack, UiLanguage::En) == "No such track.");
    CHECK (uiText (TextKey::Engine_NoSuchRegion, UiLanguage::En) == "No such region.");
    CHECK (uiText (TextKey::Engine_NoSuchMarker, UiLanguage::En) == "No such marker.");
    CHECK (uiText (TextKey::Engine_NoSuchPlugin, UiLanguage::En) == "No such plugin.");
    CHECK (uiText (TextKey::Engine_CannotRemoveLastTrack, UiLanguage::En)
           == "Cannot remove the last track.");
    CHECK (uiText (TextKey::Engine_CouldNotCreatePlugin, UiLanguage::En)
           == "Could not create plugin: {name}");
    CHECK (uiText (TextKey::Engine_MissingAudio, UiLanguage::En)
           == "Missing audio: {path}");
    CHECK (uiText (TextKey::Engine_CouldNotCreateTrackForChannel, UiLanguage::En)
           == "Could not create a track for channel \"{name}\".");
    CHECK (uiText (TextKey::Engine_CouldNotArm, UiLanguage::En)
           == "Could not arm \"{name}\": {reason}");
}

TEST_CASE ("ui engine text: exact messages localize in RU and unknown fall back to EN")
{
    using namespace rrs;

    auto checkExact = [] (TextKey key)
    {
        const auto en = uiText (key, UiLanguage::En);

        if (! en.containsChar ('{'))
            CHECK (localizeEngineMessage (en, UiLanguage::Ru)
                   == uiText (key, UiLanguage::Ru));
    };

#define RRS_TEST_ENGINE_KEY(name) checkExact (TextKey::name);
    RRS_ENGINE_TEXT_KEYS(RRS_TEST_ENGINE_KEY)
#undef RRS_TEST_ENGINE_KEY

    {
        const ScopedUiLanguage ru (UiLanguage::Ru);
        CHECK (localizeEngineMessage ("No such track.") == "Такого трека нет.");
        CHECK (containsCyrillic (localizeEngineMessage ("Cannot remove the last track.")));
        CHECK (localizeEngineMessage ("Could not create plugin: Reverb")
               == "Не удалось создать плагин: Reverb");
    }

    // Unknown messages fall back to the canonical text in every language.
    const juce::String unknown = "Some engine failure the catalog has never seen.";
    CHECK (localizeEngineMessage (unknown, UiLanguage::Ru) == unknown);
    CHECK (localizeEngineMessage (unknown, UiLanguage::En) == unknown);
    CHECK (localizeEngineMessage ("", UiLanguage::Ru).isEmpty());

    // "where: reason": the where prefix stays verbatim, a known reason is localised.
    CHECK (localizeEngineMessage ("region 42: No such region.", UiLanguage::Ru)
           == juce::String ("region 42: ") + uiText (TextKey::Engine_NoSuchRegion, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("plugins[2].state: No such plugin.", UiLanguage::Ru)
           == juce::String ("plugins[2].state: ") + uiText (TextKey::Engine_NoSuchPlugin, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("region 42: custom refusal", UiLanguage::Ru)
           == "region 42: custom refusal");
}

TEST_CASE ("ui engine text: templates keep names, paths and numbers verbatim")
{
    using namespace rrs;

    CHECK (localizeEngineMessage ("Could not create plugin: My {Weird} Plugin 32-bit / v1.2",
                                  UiLanguage::Ru)
           == "Не удалось создать плагин: My {Weird} Plugin 32-bit / v1.2");

    const juce::String path = "/Users/me/concert audio/01_kick - copy (2).wav";
    CHECK (localizeEngineMessage ("Missing audio: " + path, UiLanguage::Ru)
           == juce::String::fromUTF8 ("Нет аудио: ") + path);

    // Cyrillic argument and spaces in a channel role stay verbatim.
    const juce::String role = juce::String::fromUTF8 (" Бочка 1 ");
    const auto roleMessage = juce::String ("Could not create a track for channel \"")
                                 + role + "\".";
    CHECK (localizeEngineMessage (roleMessage, UiLanguage::Ru)
           == juce::String::fromUTF8 ("Не удалось создать трек для канала \" Бочка 1 \"."));

    // `{name}` is never recursively localised, even when it looks like an engine error.
    CHECK (localizeEngineMessage ("Could not create plugin: No such track.", UiLanguage::Ru)
           == "Не удалось создать плагин: No such track.");

    // `{reason}` is a nested error and is localised.
    CHECK (localizeEngineMessage ("Could not arm \"Kick 1\": No such track.", UiLanguage::Ru)
           == "Не удалось подготовить канал \"Kick 1\" к записи: Такого трека нет.");

    // Two-level nesting resolves both levels.
    CHECK (localizeEngineMessage ("Could not arm \"Kick 1\": Could not create plugin: Synth",
                                  UiLanguage::Ru)
           == "Не удалось подготовить канал \"Kick 1\" к записи: "
              "Не удалось создать плагин: Synth");

    // An unknown nested reason is kept verbatim.
    CHECK (localizeEngineMessage ("Could not arm \"Kick 1\": no input device assigned yet.",
                                  UiLanguage::Ru)
           == "Не удалось подготовить канал \"Kick 1\" к записи: no input device assigned yet.");

    // Deep nesting stops at the bounded depth instead of recursing forever.
    const auto localized = localizeEngineMessage (
        "Could not arm \"L1\": Could not arm \"L2\": Could not arm \"L3\": "
        "Could not arm \"L4\": No such track.",
        UiLanguage::Ru);
    CHECK (localized.contains ("Не удалось подготовить канал \"L1\""));
    CHECK (localized.contains ("Не удалось подготовить канал \"L3\""));
    CHECK (localized.contains ("Не удалось подготовить канал \"L4\" к записи: No such track."));
}

TEST_CASE ("ui engine text: English UI returns canonical messages unchanged")
{
    using namespace rrs;

    const ScopedUiLanguage en (UiLanguage::En);

    auto checkKey = [] (TextKey key)
    {
        const auto text = uiText (key, UiLanguage::En);
        INFO (text.toStdString());
        CHECK (localizeEngineMessage (text, UiLanguage::En) == text);

        if (! text.containsChar ('{'))
            CHECK (localizeEngineMessage (text) == text);
    };

#define RRS_TEST_ENGINE_KEY(name) checkKey (TextKey::name);
    RRS_ENGINE_TEXT_KEYS(RRS_TEST_ENGINE_KEY)
#undef RRS_TEST_ENGINE_KEY

    CHECK (localizeEngineMessage ("Could not create plugin: Reverb", UiLanguage::En)
           == "Could not create plugin: Reverb");
    CHECK (localizeEngineMessage ("Could not create plugin: Reverb")
           == "Could not create plugin: Reverb");
    CHECK (localizeEngineMessage ("region 42: No such region.")
           == "region 42: No such region.");
    CHECK (localizeEngineMessage ("Could not arm \"Kick 1\": No such track.")
           == "Could not arm \"Kick 1\": No such track.");

    const juce::String unknown = "Raw engine message.";
    CHECK (localizeEngineMessage (unknown) == unknown);

    const juce::StringArray warnings { "First engine warning.", "No such track." };
    CHECK (localizeEngineMessages (warnings) == "First engine warning.  No such track.");

    const juce::StringArray empty;
    CHECK (localizeEngineMessages (empty, UiLanguage::Ru).isEmpty());
}

TEST_CASE ("ui engine text: localisation is idempotent and does not re-substitute arguments")
{
    using namespace rrs;

    auto checkIdempotent = [] (TextKey key)
    {
        const auto en = uiText (key, UiLanguage::En);

        if (! en.containsChar ('{'))
        {
            const auto once = localizeEngineMessage (en, UiLanguage::Ru);
            CHECK (localizeEngineMessage (once, UiLanguage::Ru) == once);
        }
    };

#define RRS_TEST_ENGINE_KEY(name) checkIdempotent (TextKey::name);
    RRS_ENGINE_TEXT_KEYS(RRS_TEST_ENGINE_KEY)
#undef RRS_TEST_ENGINE_KEY

    // Arguments containing placeholder syntax survive verbatim and are not
    // substituted again (single-pass substitution).
    const juce::String trickyName = "Synth {name} {path} {error}";
    const auto once = localizeEngineMessage ("Could not create plugin: " + trickyName,
                                             UiLanguage::Ru);
    CHECK (once == juce::String::fromUTF8 ("Не удалось создать плагин: ") + trickyName);
    CHECK (localizeEngineMessage (once, UiLanguage::Ru) == once);
    CHECK (localizeEngineMessage (once, UiLanguage::En) == once);

    const auto nested = localizeEngineMessage (
        "Could not arm \"ch 1\": Could not arm \"ch 2\": No such track.", UiLanguage::Ru);
    CHECK (nested == "Не удалось подготовить канал \"ch 1\" к записи: "
                     "Не удалось подготовить канал \"ch 2\" к записи: Такого трека нет.");
    CHECK (localizeEngineMessage (nested, UiLanguage::Ru) == nested);

    // Already-RU and unknown text are untouched.
    const auto ru = localizeEngineMessage ("No such plugin.", UiLanguage::Ru);
    CHECK (localizeEngineMessage (ru, UiLanguage::Ru) == ru);
    CHECK (localizeEngineMessage ("Unknown engine text", UiLanguage::Ru) == "Unknown engine text");

    const juce::StringArray messages { "No such track.", "Could not create plugin: Synth {name}" };
    const auto joined = localizeEngineMessages (messages, UiLanguage::Ru);
    CHECK (joined == "Такого трека нет.  Не удалось создать плагин: Synth {name}");
}

TEST_CASE ("ui engine text: SessionStatusText localises the channel-lock refusal")
{
    using namespace rrs;

    const juce::String canonical (concertguard::channelLockedMessage);
    CHECK (uiText (TextKey::Engine_ChannelLocked, UiLanguage::En) == canonical);
    CHECK (uiText (TextKey::Concert_ChannelLockedStatus, UiLanguage::En) == canonical);
    CHECK (uiText (TextKey::Engine_ChannelLocked, UiLanguage::Ru)
           == uiText (TextKey::Concert_ChannelLockedStatus, UiLanguage::Ru));

    // EN: canonical refusal unchanged through the SessionStatusText path.
    {
        const ScopedUiLanguage en (UiLanguage::En);
        CHECK (sessionStatusText (canonical) == canonical);
        CHECK (localizeEngineMessage (canonical) == canonical);
    }

    // RU: the refusal maps to the localised engine key (the same text the
    // sessionRefusalText wrapper returns for a locked Session).
    {
        const ScopedUiLanguage ru (UiLanguage::Ru);
        const auto localized = sessionStatusText (canonical);
        CHECK (localized == uiText (TextKey::Engine_ChannelLocked, UiLanguage::Ru));
        CHECK (containsCyrillic (localized));
        CHECK (onlyAllowedRuChars (localized));
        CHECK (sessionStatusText (localized) == localized);
        CHECK (sessionStatusText ("No such track.")
               == uiText (TextKey::Engine_NoSuchTrack, UiLanguage::Ru));
    }

    // Explicit language wins over the process current language.
    {
        const ScopedUiLanguage en (UiLanguage::En);
        CHECK (sessionStatusText (canonical, UiLanguage::Ru)
               == uiText (TextKey::Engine_ChannelLocked, UiLanguage::Ru));
    }
}

TEST_CASE ("ui engine text: Session, A/B, mastering, automation, export and plugin messages localize in RU")
{
    using namespace rrs;

    const ScopedUiLanguage ru (UiLanguage::Ru);

    auto expectExact = [] (const juce::String& en, TextKey key)
    {
        INFO (en.toStdString());
        CHECK (localizeEngineMessage (en) == uiText (key, UiLanguage::Ru));
    };

    // Session/common guards.
    expectExact ("No session is open.", TextKey::Engine_NoSessionIsOpen);
    expectExact ("No such clip.", TextKey::Engine_NoSuchClip);
    expectExact ("No such automation point.", TextKey::Engine_NoSuchAutomationPoint);
    expectExact ("No such MIDI clip.", TextKey::Engine_NoSuchMidiClip);
    CHECK (localizeEngineMessage ("Unknown engine text stays verbatim.")
           == "Unknown engine text stays verbatim.");
    expectExact ("Cannot remove a track while it is recording. Stop the take first.",
                 TextKey::Engine_CannotRemoveTrackWhileRecording);
    expectExact ("Cannot save the session while an A/B measurement is running.",
                 TextKey::Engine_CannotSaveDuringAb);
    expectExact ("Could not save the session.", TextKey::Engine_CouldNotSaveSession);

    // A/B guards and the dynamic "Cannot <action> while..." template.
    expectExact ("An A/B measurement is already running.", TextKey::Engine_AbAlreadyRunning);
    expectExact ("The master is muted: unmute it before an A/B measurement.",
                 TextKey::Engine_AbMasterMuted);
    expectExact ("Disable master volume/pan automation before an A/B measurement.",
                 TextKey::Engine_AbDisableMasterAutomation);
    expectExact ("No reference is loaded.", TextKey::Engine_NoReferenceLoaded);
    expectExact ("The reference changed during the measurement.",
                 TextKey::Engine_ReferenceChangedDuringMeasurement);

    const auto actionMessage = localizeEngineMessage (
        "Cannot change mastering targets while an A/B measurement is running.");
    const juce::String actionText = juce::String::fromUTF8 ("изменить цели мастеринга");
    CHECK (actionMessage
           == applyPlaceholders (uiText (TextKey::Engine_CannotWhileAbRunning, UiLanguage::Ru),
                                 { { "action", actionText } }));
    CHECK (actionMessage.contains (actionText));
    CHECK_FALSE (actionMessage.contains ("change mastering targets"));
    CHECK (containsCyrillic (actionMessage));

    const auto refPath = juce::String ("/tmp/show/master/show-master.wav");
    const auto loaderMessage = localizeEngineMessage (
        "The reference WAV could not be opened by the loader (the file may have been "
        "removed or corrupted after it was selected): " + refPath);
    CHECK (loaderMessage.endsWith (refPath));
    CHECK (containsCyrillic (loaderMessage));
    CHECK (onlyAllowedRuChars (loaderMessage));

    const auto refMissing = localizeEngineMessage ("Reference file does not exist: " + refPath);
    CHECK (refMissing.contains (refPath));
    CHECK (containsCyrillic (refMissing));

    // Mastering validation.
    expectExact ("The mastering target must be between -70 and 0 LUFS.",
                 TextKey::Engine_MasteringTargetRange);
    expectExact ("The true-peak ceiling must be between -30 and 0 dBTP.",
                 TextKey::Engine_MasteringTruePeakRange);

    // Automation guards, templates and warnings.
    expectExact ("Master plugin parameters do not support write-on-move.",
                 TextKey::Engine_MasterPluginNoWriteOnMove);
    expectExact ("An automation write pass is already active.",
                 TextKey::Engine_AutomationWritePassActive);
    expectExact ("An automation write pass is active; finish it first.",
                 TextKey::Engine_AutomationWritePassFinishFirst);
    expectExact ("Automation is not recorded while a take is rolling.",
                 TextKey::Engine_AutomationTakeRolling);

    const auto normalised = localizeEngineMessage (
        "The normalised value 1.250 is outside 0 .. 1.");
    CHECK (normalised.contains ("1.250"));
    CHECK (containsCyrillic (normalised));
    CHECK (normalised
           == applyPlaceholders (uiText (TextKey::Engine_AutomationNormalisedOutsideRange,
                                         UiLanguage::Ru),
                                 { { "value", "1.250" } }));

    const auto orphanWarning = localizeEngineMessage (
        "warning: ignored orphan automation curve for missing parameter 'wet level'");
    CHECK (orphanWarning.contains ("'wet level'"));
    CHECK (orphanWarning
           == applyPlaceholders (uiText (TextKey::Engine_WarningOrphanAutomationCurve,
                                         UiLanguage::Ru),
                                 { { "name", "wet level" } }));

    const auto noParam = localizeEngineMessage ("This track has no volume parameter.");
    CHECK (noParam.contains (juce::String::fromUTF8 ("громкость")));
    CHECK_FALSE (noParam.contains ("volume"));
    CHECK (containsCyrillic (noParam));

    // Input-problem templates (shown in status lines and refusals).
    CHECK (localizeEngineMessage ("Input channel 3 is already used by another track.")
           == applyPlaceholders (uiText (TextKey::Engine_InputChannelOccupied, UiLanguage::Ru),
                                 { { "n", "3" } }));
    const juce::String ownerText = juce::String::fromUTF8 ("трек \"Kick\"");
    CHECK (localizeEngineMessage (
               "Input channel 3 is already used by another track (track \"Kick\").")
           == applyPlaceholders (uiText (TextKey::Engine_InputChannelOccupiedBy,
                                         UiLanguage::Ru),
                                 { { "n", "3" }, { "owner", ownerText } }));
    const auto channelsMessage = localizeEngineMessage (
        "Input channels 3-4 are not available: the current device has only 2 inputs.");
    CHECK (channelsMessage.contains ("3-4"));
    CHECK (channelsMessage.contains (juce::String::fromUTF8 ("2 вх.")));
    const auto singleInputMessage = localizeEngineMessage (
        "Input channel 3 is not available: the current device has only 1 input.");
    CHECK (singleInputMessage.contains (juce::String::fromUTF8 ("1 вх.")));
    CHECK_FALSE (singleInputMessage.contains ("1 input"));

    // Export errors (including the file-prefixed region line and nested reasons).
    expectExact ("The selected tracks do not exist in this session.",
                 TextKey::Engine_SelectedTracksNotFound);
    expectExact ("Could not start the render. The session may be empty.",
                 TextKey::Engine_CouldNotStartRender);
    expectExact ("error: no session is open", TextKey::Engine_RegionNoSessionOpen);

    const auto regionError = localizeEngineMessage (
        "error: 01_intro.wav: Could not start the render. The session may be empty.");
    CHECK (regionError
           == applyPlaceholders (uiText (TextKey::Engine_RegionErrorWithFile, UiLanguage::Ru),
                                 { { "file", "01_intro.wav" },
                                   { "error",
                                     uiText (TextKey::Engine_CouldNotStartRender,
                                             UiLanguage::Ru) } }));
    CHECK (onlyAllowedRuChars (regionError));

    const auto nestedScene = localizeEngineMessage (
        "Region scene restore failed: Could not capture the current mix: No such track.");
    CHECK (nestedScene
           == applyPlaceholders (uiText (TextKey::Engine_RegionSceneRestoreFailed,
                                         UiLanguage::Ru),
                                 { { "error",
                                     localizeEngineMessage (
                                         "Could not capture the current mix: No such track.") } }));
    CHECK (nestedScene.contains ("Такого трека нет."));
    CHECK (localizeEngineMessage (nestedScene) == nestedScene);   // idempotent

    // Display translation of the cancel marker does not change raw classifiers:
    // every comparison/classification happens on canonical English BEFORE localisation.
    CHECK (localizeEngineMessage ("Cancelled") == uiText (TextKey::Engine_Cancelled,
                                                          UiLanguage::Ru));
    CHECK (regionexportui::isRegionExportCancelledError ("Cancelled"));
    CHECK (regionexportui::classifyRegionExportOutcome ({ "Cancelled" }, 0)
           == regionexportui::RegionExportOutcomeKind::cancelled);
    CHECK (abrefui::classifyMeasurementDone (false, "Cancelled")
           == abrefui::MeasurementDoneKind::cancelled);

    // Plugin/FX errors and yet another unknown message.
    expectExact ("Plugin not found.", TextKey::Engine_PluginNotFound);
    expectExact ("This plugin cannot be disabled.", TextKey::Engine_PluginCannotBeDisabled);
    expectExact ("The plugin refused the bypass change.", TextKey::Engine_PluginRefusedBypass);
    expectExact ("Could not set the plugin parameter.", TextKey::Engine_CouldNotSetPluginParameter);
    expectExact ("Clip plugin parameter automation is not supported.",
                 TextKey::Engine_ClipPluginAutomationUnsupported);
    expectExact ("Plugin parameter automation is not supported for protected plugins.",
                 TextKey::Engine_ProtectedPluginAutomationUnsupported);
    expectExact ("Plugin parameter automation is not supported for instrument plugins.",
                 TextKey::Engine_InstrumentPluginAutomationUnsupported);

    const auto layoutMessage = localizeEngineMessage (
        "This plugin's channel layout (1 in / 2 out) is not compatible with a stereo insert "
        "and could silence the track, so it was not inserted.");
    CHECK (layoutMessage.contains ("1"));
    CHECK (layoutMessage.contains ("2"));
    CHECK (layoutMessage
           == applyPlaceholders (uiText (TextKey::Engine_InvalidInsertLayout, UiLanguage::Ru),
                                 { { "inputs", "1" }, { "outputs", "2" } }));

    const auto builtinUnknown = localizeEngineMessage (
        "Unknown built-in effect \"flanger\" (available: eq, reverb)");
    CHECK (builtinUnknown
           == applyPlaceholders (uiText (TextKey::Engine_UnknownBuiltinEffect, UiLanguage::Ru),
                                 { { "name", "flanger" }, { "list", "eq, reverb" } }));
}

TEST_CASE ("ui engine text: UI model formatters localise nested engine errors")
{
    using namespace rrs;
    using namespace rrs::abrefui;

    const ScopedUiLanguage ru (UiLanguage::Ru);

    CHECK (failedLine ("The master is muted: unmute it before an A/B measurement.")
           == tr (TextKey::Ab_Failed,
                  { { "error", uiText (TextKey::Engine_AbMasterMuted, UiLanguage::Ru) } }));
    CHECK (loadFailedLine ("No reference is loaded.")
           == tr (TextKey::Ab_LoadFailed,
                  { { "error", uiText (TextKey::Engine_NoReferenceLoaded, UiLanguage::Ru) } }));

    // Unknown errors stay verbatim inside the localised UI template.
    const auto unknownFailed = failedLine ("some unknown failure");
    CHECK (unknownFailed.contains ("some unknown failure"));
    CHECK (containsCyrillic (unknownFailed));

    CHECK (mixfile::applyFailedStatus ("No such track.")
           == tr (TextKey::MixFile_ApplyFailed,
                  { { "error", uiText (TextKey::Engine_NoSuchTrack, UiLanguage::Ru) } }));
    CHECK (mixfile::saveFailedStatus ("Could not save the session.")
           == tr (TextKey::MixFile_SaveFailed,
                  { { "error", uiText (TextKey::Engine_CouldNotSaveSession, UiLanguage::Ru) } }));
    CHECK (mixfile::parseErrorStatus ("mix.json", "No such track.")
           == tr (TextKey::MixFile_LoadError,
                  { { "file", "mix.json" },
                    { "error", uiText (TextKey::Engine_NoSuchTrack, UiLanguage::Ru) } }));
    const auto parseWhere = mixfile::parseErrorStatus ("mix.json", "tracks[0]: No such track.");
    CHECK (parseWhere.contains ("tracks[0]"));
    CHECK (parseWhere.contains (uiText (TextKey::Engine_NoSuchTrack, UiLanguage::Ru)));

    CHECK (transferui::pasteFailedStatus ("No such target track.")
           == tr (TextKey::Fx_PasteFailed,
                  { { "error", uiText (TextKey::Engine_NoSuchTargetTrack, UiLanguage::Ru) } }));
    CHECK (transferui::copyFailedStatus ("No such plugin.")
           == tr (TextKey::Fx_CopyFailed,
                  { { "error", uiText (TextKey::Engine_NoSuchPlugin, UiLanguage::Ru) } }));

    transferui::SceneApplyResult failed;
    failed.ok = false;
    failed.error = "No such clip.";
    CHECK (transferui::sceneApplyStatus (failed)
           == tr (TextKey::Marker_ApplyFailed,
                  { { "error", uiText (TextKey::Engine_NoSuchClip, UiLanguage::Ru) } }));

    transferui::SceneApplyResult withWarnings;
    withWarnings.ok = true;
    withWarnings.applied = 1;
    withWarnings.warnings.add (
        "warning: ignored orphan automation curve for missing parameter 'p'");
    const auto warningStatus = transferui::sceneApplyStatus (withWarnings);
    CHECK (warningStatus.contains ("'p'"));
    CHECK (containsCyrillic (warningStatus));
}

TEST_CASE ("ui engine text: RU argument dictionary and prefixed/where fallbacks (P0.5b-3)")
{
    using namespace rrs;

    const ScopedUiLanguage ru (UiLanguage::Ru);

    auto placeholderText = [] (TextKey key,
                               std::initializer_list<std::pair<const char*, juce::String>> values)
    {
        return applyPlaceholders (uiText (key, UiLanguage::Ru), values);
    };

    // --- m1: RU argument dictionary at the display boundary ---------------
    const juce::String volumeText = juce::String::fromUTF8 ("громкость");
    const juce::String panText = juce::String::fromUTF8 ("панорама");

    CHECK (localizeEngineMessage ("This track has no volume parameter.")
           == placeholderText (TextKey::Engine_TrackHasNoParameter,
                               { { "parameter", volumeText } }));
    CHECK (localizeEngineMessage ("This session has no master pan parameter.")
           == placeholderText (TextKey::Engine_SessionHasNoMasterParameter,
                               { { "parameter", panText } }));
    CHECK (localizeEngineMessage ("Track 2 has no volume parameter.")
           == placeholderText (TextKey::Engine_PairMemberHasNoParameter,
                               { { "n", "2" }, { "parameter", volumeText } }));

    // Unknown argument values stay verbatim.
    const auto unknownParam = localizeEngineMessage ("This track has no gain parameter.");
    CHECK (unknownParam.contains ("gain"));
    CHECK_FALSE (unknownParam.contains ("volume"));
    CHECK (containsCyrillic (unknownParam));

    // action dictionary: known phrases translate; an unknown action is verbatim.
    CHECK (localizeEngineMessage ("Cannot add a track while an A/B measurement is running.")
           == placeholderText (TextKey::Engine_CannotWhileAbRunning,
                               { { "action", juce::String::fromUTF8 ("добавить трек") } }));
    CHECK (localizeEngineMessage ("Cannot modify the session while an A/B measurement is running.")
           == placeholderText (TextKey::Engine_CannotWhileAbRunning,
                               { { "action", juce::String::fromUTF8 ("изменить сессию") } }));
    const auto unknownAction = localizeEngineMessage (
        "Cannot frobnicate the bus while an A/B measurement is running.");
    CHECK (unknownAction.contains ("frobnicate the bus"));
    CHECK (containsCyrillic (unknownAction));

    // owner prefix `track ` -> `трек `, the quoted name stays verbatim.
    CHECK (localizeEngineMessage (
               "Input channel 2 is already used by another track (track \"Snare\").")
           == placeholderText (TextKey::Engine_InputChannelOccupiedBy,
                               { { "n", "2" },
                                 { "owner", juce::String::fromUTF8 ("трек \"Snare\"") } }));
    // Unknown owner forms stay verbatim.
    CHECK (localizeEngineMessage (
               "Input channel 2 is already used by another track (bus \"Reverb\").")
           .contains ("bus \"Reverb\""));

    // input counts: `N input(s)` -> `N вх.`; numbers stay verbatim.
    CHECK (localizeEngineMessage (
               "Input channel 4 is not available: the current device has only 2 inputs.")
           == placeholderText (TextKey::Engine_InputChannelNotAvailable,
                               { { "n", "4" }, { "inputs", juce::String::fromUTF8 ("2 вх") } }));
    CHECK (localizeEngineMessage (
               "Input channel 4 is not available: the current device has only 1 input.")
           == placeholderText (TextKey::Engine_InputChannelNotAvailable,
                               { { "n", "4" }, { "inputs", juce::String::fromUTF8 ("1 вх") } }));

    // 0 / 10 inputs keep the count verbatim.
    CHECK (localizeEngineMessage (
               "Input channel 4 is not available: the current device has only 0 inputs.")
           == placeholderText (TextKey::Engine_InputChannelNotAvailable,
                               { { "n", "4" },
                                 { "inputs", juce::String::fromUTF8 ("0 вх") } }));
    CHECK (localizeEngineMessage (
               "Input channel 4 is not available: the current device has only 10 inputs.")
           .contains (juce::String::fromUTF8 ("10 вх")));

    // session take limit phrase (m4: neutral count wording; m1: 1..9 min).
    const auto diskMessage = localizeEngineMessage (
        "Not enough free disk space for a 18-channel take of 30 min: need 12.3 GB + 3.1 GB head-room, free 5.0 GB.");
    CHECK (diskMessage.contains (juce::String::fromUTF8 ("для записи (18 кан.)")));
    CHECK (diskMessage.contains (juce::String::fromUTF8 ("на 30 мин")));
    CHECK_FALSE (diskMessage.contains (" of 30 min"));
    CHECK (onlyAllowedRuChars (diskMessage));
    const auto diskOneChannel = localizeEngineMessage (
        "Not enough free disk space for a 1-channel take of 30 min: need 0.7 GB + 0.2 GB head-room, free 0.5 GB.");
    CHECK (diskOneChannel.contains (juce::String::fromUTF8 ("для записи (1 кан.)")));
    const auto diskShortLimit = localizeEngineMessage (
        "Not enough free disk space for a 2-channel take of 1 min: need 0.1 GB + 0.1 GB head-room, free 0.0 GB.");
    CHECK (diskShortLimit.contains (juce::String::fromUTF8 ("на 1 мин")));
    CHECK_FALSE (diskShortLimit.contains (" of 1 min"));
    CHECK (onlyAllowedRuChars (diskShortLimit));
    const auto disk9Min = localizeEngineMessage (
        "Not enough free disk space for a 2-channel take of 9 min: need 0.1 GB + 0.1 GB head-room, free 0.0 GB.");
    CHECK (disk9Min.contains (juce::String::fromUTF8 ("на 9 мин")));
    CHECK_FALSE (disk9Min.contains (" of 9 min"));
    const auto disk10Min = localizeEngineMessage (
        "Not enough free disk space for a 2-channel take of 10 min: need 0.1 GB + 0.1 GB head-room, free 0.0 GB.");
    CHECK (disk10Min.contains (juce::String::fromUTF8 ("на 10 мин")));
    const auto diskMessageNoLimit = localizeEngineMessage (
        "Not enough free disk space for a 8-channel take (no duration limit: reserving 30 min): need 5.0 GB + 1.3 GB head-room, free 1.0 GB.");
    CHECK (diskMessageNoLimit.contains (juce::String::fromUTF8 ("без лимита: резерв 30 мин")));
    const auto diskMessageNoLimit1 = localizeEngineMessage (
        "Not enough free disk space for a 2-channel take (no duration limit: reserving 1 min): need 0.1 GB + 0.1 GB head-room, free 0.0 GB.");
    CHECK (diskMessageNoLimit1.contains (juce::String::fromUTF8 ("без лимита: резерв 1 мин")));

    // --- m2: trim templates, mix scene, render/export, device, session ----
    CHECK (localizeEngineMessage ("This track has no volume automation to trim.")
           == placeholderText (TextKey::Engine_TrackNoAutomationToTrim,
                               { { "label", volumeText } }));
    CHECK (localizeEngineMessage ("This session has no master pan automation to trim.")
           == placeholderText (TextKey::Engine_MasterNoAutomationToTrim,
                               { { "label", panText } }));
    CHECK (localizeEngineMessage ("This linked pair has no volume automation to trim.")
           == placeholderText (TextKey::Engine_PairNoAutomationToTrim,
                               { { "label", volumeText } }));
    CHECK (localizeEngineMessage ("No mix scene for this region.")
           == uiText (TextKey::Engine_NoMixSceneForThisRegion, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Could not remove the new destination file: /tmp/out/mix.wav")
           == placeholderText (TextKey::Engine_CouldNotRemoveNewDestination,
                               { { "path", "/tmp/out/mix.wav" } }));
    CHECK (localizeEngineMessage ("Backup is missing: /tmp/out/mix.wav.bak-1")
           == placeholderText (TextKey::Engine_BackupMissing,
                               { { "path", "/tmp/out/mix.wav.bak-1" } }));
    CHECK (localizeEngineMessage ("warning: could not remove backup file: /tmp/out/mix.wav.bak-1")
           == placeholderText (TextKey::Engine_WarnCouldNotRemoveBackupFile,
                               { { "path", "/tmp/out/mix.wav.bak-1" } }));
    CHECK (localizeEngineMessage ("No input assigned. Assign an input to this track first.")
           == uiText (TextKey::Engine_NoInputAssigned, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("No input device is open. Choose one in the Device panel.")
           == uiText (TextKey::Engine_NoInputDeviceOpen, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("The track has no input device assigned.")
           == uiText (TextKey::Engine_TrackNoInputDeviceAssigned, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Arm a track before recording.")
           == uiText (TextKey::Engine_ArmTrackBeforeRecording, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Could not start the offline render.")
           == uiText (TextKey::Engine_CouldNotStartOfflineRender, UiLanguage::Ru));

    // Newline templates keep the newline and the path verbatim.
    const auto exportDir = localizeEngineMessage ("Could not create the export directory:\n/tmp/out");
    CHECK (exportDir == placeholderText (TextKey::Engine_CouldNotCreateExportDirectory,
                                         { { "path", "/tmp/out" } }));
    CHECK (exportDir.contains ("\n"));
    const auto saveFail = localizeEngineMessage ("Failed to save the session:\n/tmp/a.tracktionedit");
    CHECK (saveFail == placeholderText (TextKey::Engine_FailedToSaveSessionNL,
                                        { { "path", "/tmp/a.tracktionedit" } }));
    CHECK (saveFail.contains ("\n"));
    CHECK (localizeEngineMessage ("Failed to save the session as:\n/tmp/b.tracktionedit")
           .contains ("/tmp/b.tracktionedit"));

    // Device errors (classifyDeviceError user messages and AudioEngine errors).
    const juce::String busyEn =
        "The audio device is busy and could not be opened.\n\nOn Linux this usually means "
        "PipeWire/PulseAudio (or another client) is holding the ALSA device. Stop the service "
        "or free the device, then retry.\n\nraw-radio-studio does NOT fall back to another "
        "backend by design.";
    const auto busyRu = localizeEngineMessage (busyEn);
    CHECK (busyRu == uiText (TextKey::Engine_DeviceBusyLong, UiLanguage::Ru));
    CHECK (containsCyrillic (busyRu));
    CHECK (localizeEngineMessage (busyRu) == busyRu);
    CHECK (localizeEngineMessage (classifyDeviceError ("No such device: hw:9,0").userMessage)
           == uiText (TextKey::Engine_DeviceNotFound, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Failed to open the audio device.")
           == uiText (TextKey::Engine_FailedToOpenAudioDevice, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Could not switch to the \"ALSA\" audio backend.")
           == placeholderText (TextKey::Engine_CouldNotSwitchAudioBackend,
                               { { "name", "ALSA" } }));
    CHECK (localizeEngineMessage (
               "Saved audio device \"Scarlett 4i4\" is not available. Choose a device in the Device panel.")
           == placeholderText (TextKey::Engine_SavedDeviceNotAvailable,
                               { { "name", "Scarlett 4i4" } }));

    // Concert/session/import representatives.
    CHECK (localizeEngineMessage ("Select at least one input to record.")
           == uiText (TextKey::Engine_SelectAtLeastOneInput, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("This is not a live concert recording session.")
           == uiText (TextKey::Engine_NotLiveConcertSession, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("A comp needs exactly one fewer boundary than chosen takes.")
           == uiText (TextKey::Engine_CompNeedsOneFewerBoundary, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Add at least one track.")
           == uiText (TextKey::Engine_AddAtLeastOneTrack, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("The file does not exist:\n/tmp/in.wav")
           == placeholderText (TextKey::Engine_FileDoesNotExistNL, { { "path", "/tmp/in.wav" } }));
    CHECK (localizeEngineMessage (
               "Unsupported audio format: x.sf2\nSupported formats: WAV, AIFF, FLAC, MP3, OGG.")
           .contains ("x.sf2"));
    const auto studioWarnings = localizeEngineMessage (
        "Skipped marker \"intro\": unknown kind \"cue\".");
    CHECK (studioWarnings.contains ("\"intro\""));
    CHECK (studioWarnings.contains ("\"cue\""));
    CHECK (containsCyrillic (studioWarnings));

    // --- prefixed `warning:` / `error:` recursion --------------------------
    CHECK (localizeEngineMessage ("warning: No such track.")
           == juce::String::fromUTF8 ("предупреждение: ")
                  + uiText (TextKey::Engine_NoSuchTrack, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("error: No such plugin.")
           == juce::String::fromUTF8 ("ошибка: ")
                  + uiText (TextKey::Engine_NoSuchPlugin, UiLanguage::Ru));
    const auto prefixedWhere = localizeEngineMessage ("warning: region 42: No such region.");
    CHECK (prefixedWhere == juce::String::fromUTF8 ("предупреждение: region 42: ")
                + uiText (TextKey::Engine_NoSuchRegion, UiLanguage::Ru));
    CHECK (localizeEngineMessage (prefixedWhere) == prefixedWhere);
    // An unknown remainder leaves the whole message verbatim.
    CHECK (localizeEngineMessage ("warning: something unknown entirely")
           == "warning: something unknown entirely");

    // --- where: reason (MixRecipe fragments, quoted names, nesting) -------
    CHECK (localizeEngineMessage ("tracks[1]: must be an object")
           == juce::String ("tracks[1]: ")
                  + uiText (TextKey::Engine_MixMustBeObject, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("plugins[0].points[2].time: missing or not a number")
           == juce::String ("plugins[0].points[2].time: ")
                  + uiText (TextKey::Engine_MixMissingOrNotNumber, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("tracks[0].plugins[0]: unknown key \"foo\"")
           == juce::String ("tracks[0].plugins[0]: ")
                  + placeholderText (TextKey::Engine_MixUnknownKey, { { "name", "foo" } }));
    CHECK (localizeEngineMessage ("scenes[0]: unknown scope \"bogus\"")
           == juce::String ("scenes[0]: ")
                  + placeholderText (TextKey::Engine_MixUnknownScope, { { "name", "bogus" } }));
    CHECK (localizeEngineMessage (
               "scenes[0]: unknown scope \"bogus\" (expected \"track\", \"bus\" or \"master\")")
           == juce::String ("scenes[0]: ")
                  + placeholderText (TextKey::Engine_MixUnknownScopeExpected,
                                     { { "name", "bogus" } }));
    CHECK (localizeEngineMessage ("version: requires version 4")
           == juce::String ("version: ")
                  + placeholderText (TextKey::Engine_MixRequiresVersion, { { "n", "4" } }));
    CHECK (localizeEngineMessage ("tracks[0].trackIndex: 7 is outside 1 .. 4 (track numbers are 1-based)")
           == juce::String ("tracks[0].trackIndex: ")
                  + placeholderText (TextKey::Engine_MixTrackNumberOutside,
                                     { { "n", "7" }, { "max", "4" } }));

    // MixRecipeApply shaped errors and warnings (prefix + where + template).
    const auto noTrack = localizeEngineMessage ("error: plugins[1]: there is no track 9");
    CHECK (noTrack == juce::String::fromUTF8 ("ошибка: ")
                  + placeholderText (TextKey::Engine_MixThereIsNoTrack,
                                     { { "where", "plugins[1]" }, { "n", "9" } }));
    CHECK (localizeEngineMessage (noTrack) == noTrack);
    CHECK (localizeEngineMessage (
               "error: tracks[2]: missing clip \"c1\" on track 3")
           == juce::String::fromUTF8 ("ошибка: ")
                  + placeholderText (TextKey::Engine_MixMissingClipOnTrack,
                                     { { "where", "tracks[2]" }, { "clip", "c1" },
                                       { "track", "3" } }));
    // Composite warning with an appended "(state skipped)" suffix has no exact
    // template -> the whole message stays canonical EN (documented fallback).
    const juce::String pluginComposite =
        "warning: plugins[0]: plugin \"Vendor\" / \"Synth\" is missing in the chain (state skipped)";
    CHECK (localizeEngineMessage (pluginComposite) == pluginComposite);

    const auto recipeFailure = localizeEngineMessage (
        "error: tracks[0]: plugin \"Vendor\" / \"Synth\" is missing in the chain");
    CHECK (recipeFailure
           == juce::String::fromUTF8 ("ошибка: ")
                  + placeholderText (TextKey::Engine_MixPluginMissingInChain,
                                     { { "where", "tracks[0]" }, { "vendor", "\"Vendor\"" },
                                       { "name", "\"Synth\"" } }));

    // `{scope}` dictionary: track N / bus "X" / master / clip "X" on track N.
    CHECK (localizeEngineMessage ("skipped: incompatible plugin - no built-in \"eq\" in track 1")
           == placeholderText (TextKey::Engine_TransferWarnNoBuiltin,
                               { { "name", "eq" },
                                 { "scope", juce::String::fromUTF8 ("трек 1") } }));
    CHECK (localizeEngineMessage (
               "skipped: incompatible plugin - no built-in \"eq\" in bus \"Reverb\"")
           == placeholderText (TextKey::Engine_TransferWarnNoBuiltin,
                               { { "name", "eq" },
                                 { "scope", juce::String::fromUTF8 ("шина \"Reverb\"") } }));
    CHECK (localizeEngineMessage ("skipped: incompatible plugin - no built-in \"eq\" in master")
           == placeholderText (TextKey::Engine_TransferWarnNoBuiltin,
                               { { "name", "eq" },
                                 { "scope", juce::String::fromUTF8 ("мастер") } }));
    CHECK (localizeEngineMessage (
               "skipped: incompatible plugin - no built-in \"eq\" in clip \"X\" on track 2")
           == placeholderText (TextKey::Engine_TransferWarnNoBuiltin,
                               { { "name", "eq" },
                                 { "scope",
                                   juce::String::fromUTF8 ("клип \"X\" на треке 2") } }));
    CHECK (localizeEngineMessage ("built-in \"eq\" not found in track 7")
           == placeholderText (TextKey::Engine_TransferBuiltinNotFound,
                               { { "name", "eq" },
                                 { "scope", juce::String::fromUTF8 ("трек 7") } }));
    CHECK (localizeEngineMessage (
               "external plugin \"Vendor / Synth\" not found in bus \"FX\"")
           == placeholderText (TextKey::Engine_TransferExternalNotFound,
                               { { "vendor", "Vendor" }, { "name", "Synth" },
                                 { "scope", juce::String::fromUTF8 ("шина \"FX\"") } }));
    CHECK (localizeEngineMessage ("the source scope master has no plugins")
           == placeholderText (TextKey::Engine_TransferSourceScopeNoPlugins,
                               { { "scope", juce::String::fromUTF8 ("мастер") } }));
    // An unknown scope token stays verbatim.
    CHECK (localizeEngineMessage ("skipped: incompatible - no transferable settings for monitor")
           .contains ("monitor"));
    CHECK (localizeEngineMessage ("warning: the plugin scan was cancelled by a quit")
           == uiText (TextKey::Engine_MixScanCancelledByQuit, UiLanguage::Ru));

    // --- m4: already-localised where prefixes never re-localise a suffix ---
    {
        const auto once = localizeEngineMessage ("Could not create plugin: No such track.");
        CHECK (once == placeholderText (TextKey::Engine_CouldNotCreatePlugin,
                                        { { "name", "No such track." } }));
        CHECK (containsCyrillic (once));
        CHECK (localizeEngineMessage (once) == once);   // idempotent despite `: No such track.`
        CHECK (localizeEngineMessage (once, UiLanguage::En) == once);
    }

    // A `where` prefix that contains Cyrillic (e.g. a localised label) keeps
    // its suffix verbatim (same guard; documented limitation).
    const juce::String cyrillicWhere = juce::String::fromUTF8 ("регион \"Интро\": No such track.");
    CHECK (localizeEngineMessage (cyrillicWhere) == cyrillicWhere);

    // Ordinary where-prefixes still localise their known suffix.
    CHECK (localizeEngineMessage ("region 42: No such track.")
           == juce::String ("region 42: ")
                  + uiText (TextKey::Engine_NoSuchTrack, UiLanguage::Ru));

    // EN UI never applies the argument dictionary.
    CHECK (localizeEngineMessage ("This track has no volume parameter.", UiLanguage::En)
           == "This track has no volume parameter.");
}

TEST_CASE ("ui text: applyPlaceholders does not re-substitute an argument")
{
    using namespace rrs;

    // A value that looks like another placeholder is emitted verbatim.
    CHECK (applyPlaceholders ("{a} and {b}", { { "a", juce::String ("{b}") },
                                              { "b", juce::String ("B") } })
           == "{b} and B");
    CHECK (applyPlaceholders ("{a}{a}", { { "a", juce::String ("{a}") } }) == "{a}{a}");
    CHECK (applyPlaceholders ("value: {name}", { { "name", juce::String ("{name}") } })
           == "value: {name}");

    // Unknown placeholders and already-substituted text stay literal.
    CHECK (applyPlaceholders ("{missing}", { { "other", juce::String ("x") } }) == "{missing}");
    CHECK (applyPlaceholders ("no placeholders", { { "a", juce::String ("x") } })
           == "no placeholders");

    // Existing catalog use keeps working: tr() substitutes once.
    const ScopedUiLanguage en (UiLanguage::En);
    CHECK (tr (TextKey::Fx_AddedStatus, { { "label", "A{label}B" } }) == "Added A{label}B.");
}

TEST_CASE ("bus model: send levels, labels and strip send-row geometry (A3/P3-1)")
{
    using namespace rrs::busmodel;

    CHECK (clampSendDb (-200.0f) == doctest::Approx (-100.0f));
    CHECK (clampSendDb (99.0f) == doctest::Approx (12.0f));
    CHECK (clampSendDb (std::numeric_limits<float>::quiet_NaN()) == doctest::Approx (-100.0f));
    CHECK (sendDbText (-100.0f) == "-inf");
    CHECK (sendDbText (-7.5f) == "-7.5");

    // Position <-> dB round-trips inside the fader travel and bottoms out to the
    // off detent (-100 dB).
    CHECK (sendDbToPos (-100.0f) == doctest::Approx (0.0f));
    CHECK (sendPosToDb (0.0f) == doctest::Approx (-100.0f));
    CHECK (sendDbToPos (0.0f) == doctest::Approx (fader::level.unityPos()).epsilon (1.0e-4f));

    for (float db : { -30.0f, -20.0f, -12.0f, -6.0f, 0.0f, 4.0f })
    {
        const float pos = sendDbToPos (db);
        CHECK (pos >= 0.0f);
        CHECK (pos <= 1.0f);
        CHECK (sendPosToDb (pos) == doctest::Approx (db).epsilon (1.0e-3f));
    }

    // One row: chip | bar | value never overlap and stay inside the row.
    const SendRowLayout layout = layoutSendRow ({ 10, 20, 64, sendRowHeight });
    CHECK (layout.chip.getRight() <= layout.bar.getX());
    CHECK (layout.bar.getRight() <= layout.value.getX());
    CHECK (layout.row.contains (layout.chip));
    CHECK (layout.row.contains (layout.bar));
    CHECK (layout.row.contains (layout.value));
    CHECK (layout.bar.getWidth() > 0);

    // Stacks up to `maxSendRows` and consumes its rows from the top.
    juce::Rectangle<int> area (0, 0, 64, 100);
    const auto rows = layoutSendRows (area, 5);
    CHECK ((int) rows.size() == maxSendRows);

    for (size_t i = 1; i < rows.size(); ++i)
        CHECK (rows[i].row.getY() >= rows[i - 1].row.getBottom() + sendRowGap - 1);

    CHECK (area.getY() == maxSendRows * (sendRowHeight + sendRowGap));

    // Labels go through the EN/RU catalog (placeholders match).
    const ScopedUiLanguage en (UiLanguage::En);
    CHECK (defaultBusName (2) == "Bus 2");
    CHECK (defaultBusName (5) == "Bus 5");
    CHECK (busCountText (3) == "Buses: 3");
    CHECK (listenButtonText (false) == "Listen");
    CHECK (listenButtonText (true) == "Stop");
    CHECK (sendChipText (1) == "S1");
    CHECK (sendTooltip ("mic", "Bus 1").contains ("mic"));
    CHECK (sendTooltip ("mic", "Bus 1").contains ("Bus 1"));
    CHECK (listenStatusText ("Bus 1", true).contains ("Bus 1"));

    const ScopedUiLanguage ru (UiLanguage::Ru);
    CHECK (defaultBusName (2) == "Bus 2");
}

TEST_CASE ("master meter model: LUFS / true-peak / GR formatting never lies (P3-2)")
{
    using namespace rrs::mastermeter;

    CHECK (formatLufs (-14.23f, true) == "-14.2");
    CHECK (formatLufs (-100.0f, false) == "--.-");
    CHECK (formatLufs (-100.0f, true) == "--.-");
    CHECK (formatLufs (std::numeric_limits<float>::quiet_NaN(), true) == "--.-");

    CHECK (formatTruePeak (-1.06f, true) == "-1.1");
    CHECK (formatTruePeak (-100.0f, true) == "-inf");
    CHECK (formatTruePeak (-100.0f, false) == "--.-");
    CHECK_FALSE (truePeakReadingValid (true, false, -100.0f));
    CHECK (formatTruePeak (-100.0f, truePeakReadingValid (true, false, -100.0f)) == "--.-");
    CHECK (truePeakReadingValid (true, false, -20.0f));
    CHECK (truePeakReadingValid (true, true, -100.0f));
    CHECK_FALSE (truePeakReadingValid (false, true, -20.0f));
    CHECK (formatTruePeak (std::numeric_limits<float>::infinity(), true) == "--.-");

    CHECK (formatGainReduction (0.0f) == "0.0");
    CHECK (formatGainReduction (3.42f) == "3.4");
    CHECK (formatGainReduction (-2.0f) == "0.0");
    CHECK (formatGainReduction (std::numeric_limits<float>::quiet_NaN()) == "0.0");

    const ScopedUiLanguage en (UiLanguage::En);
    CHECK (line (TextKey::Master_MeterIntegrated, "-14.2") == "LUFS-I -14.2");
    CHECK (line (TextKey::Master_MeterGr, "0.0") == "GR 0.0");
    CHECK (line (TextKey::Master_MeterTruePeak, "-inf") == "TP -inf");

    const ScopedUiLanguage ru (UiLanguage::Ru);
    CHECK (formatLufs (-14.2f, true) == "-14.2");
    CHECK (line (TextKey::Master_MeterGr, "0.0").contains ("GR"));
}

// P4-1 (FR-MST-1): the master strip adds a LUFS-M (momentary) row to the
// existing I/S/TP/LRA read-outs; an invalid window reads `--.-` like the others.
TEST_CASE ("master meter formatting: LUFS-M formatting and validity (P4-1)")
{
    using namespace rrs::mastermeter;
    using namespace rrs::mixer_layout;

    CHECK (formatMomentaryLufs (-23.47f, true) == "-23.5");
    CHECK (formatMomentaryLufs (-100.0f, false) == "--.-");
    CHECK (formatMomentaryLufs (-100.0f, true) == "--.-");
    CHECK (formatMomentaryLufs (std::numeric_limits<float>::quiet_NaN(), true) == "--.-");
    CHECK (formatMomentaryLufs (std::numeric_limits<float>::infinity(), true) == "--.-");

    const ScopedUiLanguage en (UiLanguage::En);
    CHECK (line (TextKey::Master_MeterMomentary, "-23.5") == "LUFS-M -23.5");
    CHECK (line (TextKey::Master_MeterMomentary, "--.-") == "LUFS-M --.-");

    const ScopedUiLanguage ru (UiLanguage::Ru);
    CHECK (line (TextKey::Master_MeterMomentary, "-23.5").contains ("LUFS-M"));

    // Five rows (I / S / M / TP / LRA) share the master read-out block; 45 px = 5*9
    // keeps the master fader travel usable at the 220 px mixer panel (was 38 px / 4 rows).
    CHECK (masterMeterRowCount == 5);
    CHECK (masterMeterRowHeight == 9);
    CHECK (masterMeterBlockHeight == 45);
    CHECK (masterMeterLineHeight (masterMeterBlockHeight) == 9);
    CHECK (masterMeterLineHeight (masterMeterBlockHeight) * masterMeterRowCount
           <= masterMeterBlockHeight);
    CHECK (masterMeterLineHeight (0) == 8);
    CHECK (masterMeterLineHeight (20) == 8);

    // Compact 220 px mixer panel budget for the master strip: the 45 px read-out
    // still leaves a usable fader travel (strip padding 4+4, name 16, meter 45,
    // buttons 20, ceiling 14, pan 18, gap 4, auto badge 14, level row 14).
    const int masterFaderTravel = 220 - 10 * 2 - 22 - 4 * 2 - 16 - masterMeterBlockHeight
                                  - 20 - 14 - 18 - 4 - 14 - levelReadoutHeight;
    CHECK (masterFaderTravel == 25);
    CHECK (masterFaderTravel > 2 * (int) faderEndInset);
}

// FR-MM-17 (P5-3.1, docs/MONO_CHECK.md §2/§3): mono fold-down arithmetic and
// delta contract. Pure helpers — loudness itself is the engine meter (NG9).
TEST_CASE ("mono check: fold-down arithmetic and stereo/mono delta (P5-3.1)")
{
    using namespace rrs::mono_sum;

    // Canonical fold mono = 0.5*(L+R): correlated keeps the channel, anti-phase
    // cancels, amplitude and sign are preserved.
    CHECK (foldGain == 0.5f);
    CHECK (foldSample (1.0f, 1.0f) == doctest::Approx (1.0f));
    CHECK (foldSample (0.5f, 0.5f) == doctest::Approx (0.5f));
    CHECK (foldSample (1.0f, -1.0f) == doctest::Approx (0.0f));
    CHECK (foldSample (-0.5f, 0.25f) == doctest::Approx (-0.125f));
    CHECK (foldSample (0.0f, 0.0f) == doctest::Approx (0.0f));

    const float left[] { 1.0f, 0.5f, -0.5f, 0.25f };
    const float right[] { 1.0f, -0.5f, 0.5f, -0.75f };
    float folded[4] { -9.0f, -9.0f, -9.0f, -9.0f };
    foldStereoToMono (left, right, folded, 4);
    CHECK (folded[0] == doctest::Approx (1.0f));
    CHECK (folded[1] == doctest::Approx (0.0f));
    CHECK (folded[2] == doctest::Approx (0.0f));
    CHECK (folded[3] == doctest::Approx (-0.25f));

    // deltaStereoMonoLu = monoSumIntegratedLufs - integratedLufs.
    CHECK (computeDeltaStereoMonoLu (-14.0f, -13.0f) == doctest::Approx (-1.0f));
    CHECK (computeDeltaStereoMonoLu (-10.0f, -10.0f) == doctest::Approx (0.0f));
    CHECK (computeDeltaStereoMonoLu (-16.0f, -13.5f) == doctest::Approx (-2.5f));

    // Non-finite operand -> 0.0 (v1 contract, raw readings stay untouched).
    const auto inf = std::numeric_limits<float>::infinity();
    const auto nan = std::numeric_limits<float>::quiet_NaN();
    CHECK (computeDeltaStereoMonoLu (nan, -13.0f) == 0.0f);
    CHECK (computeDeltaStereoMonoLu (-14.0f, nan) == 0.0f);
    CHECK (computeDeltaStereoMonoLu (inf, -13.0f) == 0.0f);
    CHECK (computeDeltaStereoMonoLu (-14.0f, -inf) == 0.0f);
}

// P4-1 (FR-MST-6): the render report model — ok/measured/measureError contract,
// masterChain versions and atomic (temp + rename) JSON replacement.
TEST_CASE ("render report: schema, measurement failure contract and atomic write (P4-1)")
{
    using namespace rrs::render_report;

    CHECK (versionOrUnknown ("") == "unknown");
    CHECK (versionOrUnknown ("   ") == "unknown");
    CHECK (versionOrUnknown (" 1.2.3 ") == "1.2.3");

    auto prop = [] (const juce::var& value, const char* name)
    {
        return value.getProperty (juce::Identifier (name), {});
    };

    // --- success report: ok:true, measured object, chain versions -------------
    ReportFields success;
    success.file = "/tmp/mix.wav";
    success.isRegion = true;
    success.regionLabel = "Region A";
    success.regionStart = 0.1;
    success.regionEnd = 0.8;
    success.hasScene = true;
    success.sceneId = 7;
    success.sceneLabel = "scene";
    success.measuredValid = true;
    success.sampleRate = 48000.0;
    success.bitDepth = 24;
    success.durationSeconds = 2.0;
    success.integratedLufs = -13.5f;
    success.truePeakDb = -1.1f;
    success.samplePeakDb = -1.2f;
    success.monoSumIntegratedLufs = -16.5f;
    success.monoSumTruePeakDb = -1.15f;
    success.deltaStereoMonoLu = -3.0f;
    success.normaliseByLUFS = true;
    success.normaliseToLevelDb = -13.5f;
    success.limitTruePeak = true;
    success.truePeakCeilingDb = -1.0f;
    success.dither = false;
    success.masterChain.push_back ({ "Mix EQ", "Vendor", "1.2.3", false });
    success.masterChain.push_back ({ "Reverb", "", "", true });
    success.studioVersion = "0.1.3";
    success.utcDate = "2026-12-23T10:00:00Z";

    const auto successText = juce::JSON::toString (buildRenderReport (success), true);
    const auto successParsed = juce::JSON::parse (successText);
    REQUIRE (successParsed.getDynamicObject() != nullptr);
    CHECK ((bool) prop (successParsed, "ok"));
    CHECK (prop (successParsed, "scope").toString() == "region");
    CHECK ((double) prop (prop (successParsed, "measured"), "integratedLufs")
           == doctest::Approx (-13.5));
    CHECK ((double) prop (prop (successParsed, "measured"), "truePeakDb")
           == doctest::Approx (-1.1));
    const auto successMeasured = prop (successParsed, "measured");
    CHECK ((double) prop (successMeasured, "monoSumIntegratedLufs")
           == doctest::Approx (-16.5));
    CHECK ((double) prop (successMeasured, "monoSumTruePeakDb")
           == doctest::Approx (-1.15));
    CHECK ((double) prop (successMeasured, "deltaStereoMonoLu")
           == doctest::Approx (-3.0));
    CHECK (prop (successParsed, "measureError").isVoid());

    const auto chain = prop (successParsed, "masterChain");
    REQUIRE (chain.isArray());
    REQUIRE (chain.size() == 2);
    CHECK (prop (chain[0], "name").toString() == "Mix EQ");
    CHECK (prop (chain[0], "version").toString() == "1.2.3");
    CHECK (prop (chain[0], "builtin").isVoid());
    CHECK ((bool) prop (chain[1], "builtin"));
    CHECK (prop (chain[1], "version").toString() == "unknown");

    // --- failed measurement: ok:false, measured:null, measureError -----------
    ReportFields failure = success;
    failure.measuredValid = false;
    failure.measureError = "forced measure failure";
    failure.integratedLufs = 0.0f;
    failure.truePeakDb = 0.0f;
    failure.samplePeakDb = 0.0f;

    const auto failureText = juce::JSON::toString (buildRenderReport (failure), true);
    const auto failureParsed = juce::JSON::parse (failureText);
    REQUIRE (failureParsed.getDynamicObject() != nullptr);
    CHECK_FALSE ((bool) prop (failureParsed, "ok"));
    CHECK (prop (failureParsed, "measured").isVoid());
    CHECK (prop (failureParsed, "measureError").toString() == "forced measure failure");
    CHECK (failureText.contains ("\"measured\": null"));
    CHECK_FALSE (failureText.contains ("\"integratedLufs\""));
    CHECK_FALSE (failureText.contains ("\"monoSumIntegratedLufs\""));
    CHECK_FALSE (failureText.contains ("\"deltaStereoMonoLu\""));
    CHECK_FALSE (successText.contains ("\"measured\": null"));

    // --- atomic write: temp + rename; previous report survives every failure --
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("raw-radio-render-report-" + juce::Uuid().toString());
    REQUIRE (dir.createDirectory());

    const auto dest = dir.getChildFile ("mix.report.json");
    REQUIRE (dest.replaceWithText ("OLD REPORT"));

    juce::String error;
    const auto temp = tempSiblingFor (dest);
    CHECK (temp.getParentDirectory() == dest.getParentDirectory());
    CHECK (temp.getFileName().contains (".part-"));
    CHECK (writeTextToTempFile (temp, "NEW REPORT", error));
    INFO (error.toStdString());
    CHECK (dest.loadFileAsString() == "OLD REPORT");   // temp write never touches it
    CHECK (installAtomically (temp, dest, error));
    CHECK_FALSE (temp.existsAsFile());
    CHECK (dest.loadFileAsString() == "NEW REPORT");

    // A temp write failure leaves the previous report byte-identical.
    const auto blocker = dir.getChildFile ("not-a-directory");
    REQUIRE (blocker.replaceWithText ("x"));
    const auto badTemp = blocker.getChildFile ("tmp.part");
    error.clear();
    CHECK_FALSE (writeTextToTempFile (badTemp, "BROKEN", error));
    CHECK (error.isNotEmpty());
    CHECK (dest.loadFileAsString() == "NEW REPORT");

    // Atomic replace convenience: success replaces, a failed temp keeps the old.
    error.clear();
    CHECK (writeTextAtomically (dest, "THIRD REPORT", error));
    CHECK (dest.loadFileAsString() == "THIRD REPORT");
    CHECK_FALSE (writeTextAtomically (blocker.getChildFile ("x.json"), "NOPE", error));
    CHECK (dest.loadFileAsString() == "THIRD REPORT");

    // --- transactional pair install (WAV + report): success swaps both, a
    //     preflight failure leaves both untouched ------------------------------
    const auto destA = dir.getChildFile ("pair.wav");
    const auto destB = dir.getChildFile ("pair.wav.report.json");
    const auto tempA = tempSiblingFor (destA);
    const auto tempB = tempSiblingFor (destB);
    REQUIRE (destA.replaceWithText ("OLD A"));
    REQUIRE (destB.replaceWithText ("OLD B"));
    REQUIRE (writeTextToTempFile (tempA, "NEW A", error));
    REQUIRE (writeTextToTempFile (tempB, "NEW B", error));

    error.clear();
    REQUIRE (installPairAtomically (tempA, destA, tempB, destB, error));
    CHECK (destA.loadFileAsString() == "NEW A");
    CHECK (destB.loadFileAsString() == "NEW B");
    CHECK_FALSE (tempA.existsAsFile());
    CHECK_FALSE (tempB.existsAsFile());

    juce::Array<juce::File> pairLeftovers;
    dir.findChildFiles (pairLeftovers, juce::File::findFiles, false, "*.bak-*");
    CHECK (pairLeftovers.isEmpty());

    // Missing second temp -> refused before touching either destination.
    REQUIRE (destA.replaceWithText ("OLD A2"));
    REQUIRE (destB.replaceWithText ("OLD B2"));
    REQUIRE (writeTextToTempFile (tempA, "NEW A2", error));
    error.clear();
    CHECK_FALSE (installPairAtomically (tempA, destA, tempB, destB, error));
    CHECK (error.isNotEmpty());
    CHECK (destA.loadFileAsString() == "OLD A2");
    CHECK (destB.loadFileAsString() == "OLD B2");
    CHECK (tempA.existsAsFile());   // caller still cleans its temps

    // Destination B is a directory -> preflight fails, both untouched.
    // Recreate tempB first: the previous success already renamed it away, and
    // `installPairAtomically` checks missing temps BEFORE destination preflight.
    REQUIRE (writeTextToTempFile (tempB, "NEW B2", error));
    const auto dirB = dir.getChildFile ("pair-dir");
    REQUIRE (dirB.createDirectory());
    error.clear();
    CHECK_FALSE (installPairAtomically (tempA, destA, tempB, dirB, error));
    CHECK (error.contains ("not a regular file"));
    CHECK (destA.loadFileAsString() == "OLD A2");
    CHECK (dirB.isDirectory());
    CHECK (tempA.existsAsFile());
    CHECK (tempB.existsAsFile());

    // Rollback with NO previous files (hadA = hadB = false): A installs, B
    // fails (an over-long filename makes the rename fail after a passing
    // preflight) -> the newly installed A is removed again.
    const auto rollbackA = dir.getChildFile ("rollback-new.wav");
    const auto rollbackB = dir.getChildFile (juce::String::repeatedString ("x", 300));
    const auto tempRollbackA = tempSiblingFor (rollbackA);
    REQUIRE_FALSE (rollbackA.existsAsFile());
    REQUIRE_FALSE (rollbackB.exists());
    REQUIRE (writeTextToTempFile (tempRollbackA, "NEW ROLLBACK A", error));
    REQUIRE (tempB.existsAsFile());
    error.clear();
    CHECK_FALSE (installPairAtomically (tempRollbackA, rollbackA, tempB, rollbackB, error));
    CHECK (error.isNotEmpty());
    CHECK_FALSE (rollbackA.existsAsFile());
    CHECK_FALSE (rollbackB.exists());
    CHECK_FALSE (tempRollbackA.existsAsFile());
    CHECK (tempB.existsAsFile());   // never installed; caller cleans it

    tempA.deleteFile();
    tempB.deleteFile();
    dir.deleteRecursively();
}

TEST_CASE ("mix file model: strict parse errors, json extension and status strings (P3-3)")
{
    using namespace rrs::mixfile;

    const auto withExt = withJsonExtension (juce::File ("/tmp/mymix"));
    CHECK (withExt.getFileName() == "mymix.json");
    CHECK (withJsonExtension (juce::File ("/tmp/mymix.json")).getFileName() == "mymix.json");

    rrs::mixrecipe::Recipe parsed;
    juce::String error;
    REQUIRE (parseMixJson (R"({ "version": 1, "masterGainDb": -3.0,
                                   "tracks": [ { "index": 1, "gainDb": -6.0 } ] })",
                           2, {}, parsed, error));
    CHECK (error.isEmpty());
    CHECK (parsed.masterGainDb.has_value());
    CHECK (*parsed.masterGainDb == doctest::Approx (-3.0));
    REQUIRE (parsed.tracks.size() == 1);
    CHECK (parsed.tracks[0].index == 1);
    CHECK (parsed.tracks[0].gainDb.value() == doctest::Approx (-6.0));

    // Field + reason errors (same strict parser as the CLI), no partial output.
    rrs::mixrecipe::Recipe untouched;
    untouched.version = 99;
    error.clear();
    CHECK_FALSE (parseMixJson (R"({ "version": 1, "tracks": [ { "index": 1, "gain": 0 } ] })",
                               2, {}, untouched, error));
    CHECK (error.contains ("unknown key"));
    CHECK (error.contains ("gain"));
    CHECK (untouched.version == 99);

    CHECK_FALSE (parseMixJson ("not json", 2, {}, untouched, error));
    CHECK (error.isNotEmpty());

    // 1-based track range is enforced.
    CHECK_FALSE (parseMixJson (R"({ "version": 1, "tracks": [ { "index": 3 } ] })",
                               2, {}, untouched, error));
    CHECK (error.contains ("outside 1 .. 2"));

    const ScopedUiLanguage en (UiLanguage::En);
    CHECK (saveItem().contains ("mix.json"));
    CHECK (loadItem().contains ("mix.json"));
    CHECK (savedStatus ("/tmp/mix.json").contains ("/tmp/mix.json"));
    CHECK (parseErrorStatus ("mix.json", "tracks[0].index: outside 1 .. 2")
           .contains ("tracks[0].index"));
    CHECK (confirmBody ("mix.json").contains ("mix.json"));

    const auto applied = appliedStatus (2, 1, 3, 4);
    CHECK (applied.contains ("2"));
    CHECK (applied.contains ("1"));
    CHECK (applied.contains ("3"));
    CHECK (applied.contains ("4"));

    const ScopedUiLanguage ru (UiLanguage::Ru);
    CHECK (saveItem().contains ("mix.json"));
}

TEST_CASE ("scene badge model: presence decides added/other/missing labels (P3-4)")
{
    using namespace rrs::scenebadge;

    Presence p;
    CHECK (decide (p) == Kind::none);
    p.addedWhileSceneActive = true;
    CHECK (decide (p) == Kind::addedByThisScene);
    p = {};
    p.inCurrentScene = false;
    CHECK (decide (p) == Kind::missingInScene);
    p.inAnotherScene = true;
    CHECK (decide (p) == Kind::onlyInAnotherScene);
    p.inCurrentScene = true;
    CHECK (decide (p) == Kind::none);

    const ScopedUiLanguage en (UiLanguage::En);
    CHECK (label (Kind::none).isEmpty());
    CHECK (label (Kind::addedByThisScene) == "this scene");
    CHECK (label (Kind::onlyInAnotherScene) == "other scene");
    CHECK (label (Kind::missingInScene) == "missing in scene");

    rrs::mixrecipe::Recipe recipe;
    recipe.version = 3;
    recipe.pluginsExact = true;
    rrs::mixrecipe::PluginRef eq;
    eq.builtin = "eq";
    recipe.plugins.push_back ({ 2, eq });
    rrs::mixrecipe::PluginRef ext;
    ext.vendor = "RAW Radio";
    ext.name = "Hall";
    recipe.masterPlugins.push_back (ext);
    rrs::mixrecipe::PluginRef clip;
    clip.builtin = "lowpass";
    recipe.clipPlugins.push_back ({ 1, "clip-1", clip });

    using S = rrs::plugintransfer::ScopeAddress;
    CHECK (recipeHasBuiltin (recipe, S::forTrack (2), "eq"));
    CHECK_FALSE (recipeHasBuiltin (recipe, S::forTrack (1), "eq"));
    CHECK (recipeHasExternal (recipe, S::forMaster(), "RAW Radio", "Hall"));
    CHECK_FALSE (recipeHasBuiltin (recipe, S::forMaster(), "eq"));
    CHECK (recipeHasBuiltin (recipe, S::forClip (1, "clip-1"), "lowpass"));
    CHECK_FALSE (recipeHasBuiltin (recipe, S::forClip (1, "other"), "lowpass"));

    const ScopedUiLanguage ru (UiLanguage::Ru);
    CHECK (label (Kind::addedByThisScene) == uiText (TextKey::Fx_SceneBadgeAdded, UiLanguage::Ru));
}

TEST_CASE ("plugin transfer ui: clipboard snapshots, choices, targets and report strings (P3-3)")
{
    using namespace rrs::transferui;
    using namespace rrs::mixrecipe;

    clearClipboard();
    CHECK (clipboard().kind == ClipboardKind::none);

    const auto sourceJson = juce::String (R"({ "version": 3, "pluginsExact": true,
        "plugins": [
            { "trackIndex": 1, "builtin": "eq", "params": { "frequency": 120.0 } },
            { "trackIndex": 1, "vendor": "RAW Radio", "name": "Hall", "ordinal": 0,
              "state": "AQIDBA==", "enabled": false } ],
        "buses": [ { "name": "Bus 1", "plugins": [ { "builtin": "delay" } ] } ],
        "masterPlugins": [ { "vendor": "RAW Radio", "name": "Master Hall" } ],
        "clipPlugins": [ { "trackIndex": 1, "clipId": "clip-1", "builtin": "lowpass" } ] })");

    Recipe parsed;
    juce::String error;
    REQUIRE (parseScene (sourceJson, 2, parsed, error));
    INFO (error.toStdString());

    // Copy settings validates the selected plugin and stores the recipe snapshot.
    rrs::plugintransfer::PluginSelector eqSelector;
    eqSelector.scope = plugintransfer::ScopeAddress::forTrack (1);
    eqSelector.builtin = true;
    eqSelector.typeId = "eq";

    CHECK (rememberSettings (sourceJson, 2, eqSelector, "4-band EQ", error));
    CHECK (error.isEmpty());
    CHECK (clipboard().kind == ClipboardKind::settings);
    CHECK (clipboard().label == "4-band EQ");
    CHECK (clipboard().recipeJson == sourceJson);
    CHECK (clipboard().selector.typeId == "eq");

    const auto savedClipboard = clipboard();
    rrs::plugintransfer::PluginSelector missing = eqSelector;
    missing.typeId = "reverb";
    error.clear();
    CHECK_FALSE (rememberSettings (sourceJson, 2, missing, "Reverb", error));
    CHECK (error.contains ("not found"));
    CHECK (clipboard().kind == ClipboardKind::settings);
    CHECK (clipboard().recipeJson == savedClipboard.recipeJson);
    CHECK (clipboard().selector.typeId == "eq");
    CHECK (clipboard().label == savedClipboard.label);

    rrs::plugintransfer::PluginSelector externalSelector;
    externalSelector.scope = plugintransfer::ScopeAddress::forTrack (1);
    externalSelector.builtin = false;
    externalSelector.vendor = "RAW Radio";
    externalSelector.name = "Hall";
    externalSelector.ordinal = 0;
    CHECK (rememberSettings (sourceJson, 2, externalSelector, "RAW Radio / Hall", error));
    CHECK (clipboard().kind == ClipboardKind::settings);
    CHECK_FALSE (clipboard().selector.builtin);

    // Copy chain stores an exact snapshot; sparse recipes / empty scopes refuse.
    CHECK (rememberChain (sourceJson, 2, plugintransfer::ScopeAddress::forTrack (1), "Track 1",
                          error));
    CHECK (clipboard().kind == ClipboardKind::chain);
    CHECK (clipboard().scope.kind == plugintransfer::ScopeAddress::Kind::track);
    CHECK (clipboard().scope.trackIndex == 1);
    const auto chainClipboard = clipboard();

    const auto sparseJson = juce::String (R"({ "version": 2, "plugins": [
        { "trackIndex": 1, "builtin": "eq" } ] })");
    error.clear();
    CHECK_FALSE (rememberChain (sparseJson, 2, plugintransfer::ScopeAddress::forTrack (1),
                                "Track 1", error));
    CHECK (error.containsIgnoreCase ("sparse"));
    CHECK (clipboard().kind == ClipboardKind::chain);
    CHECK (clipboard().recipeJson == chainClipboard.recipeJson);

    error.clear();
    CHECK_FALSE (rememberChain (sourceJson, 2,
                                plugintransfer::ScopeAddress::forTrack (2), "Track 2",
                                error));
    CHECK (error.isNotEmpty());
    CHECK (clipboard().scope.trackIndex == 1);

    // Source choices enumerate every scope of the recipe.
    const auto settingsChoices = collectSettingsChoices (parsed, 7, "Origin");
    REQUIRE (settingsChoices.size() == 5);
    CHECK (settingsChoices[0].sourceMarkerId == 7);
    CHECK (settingsChoices[0].selector.scope.kind
           == plugintransfer::ScopeAddress::Kind::track);
    CHECK (settingsChoices[0].selector.scope.trackIndex == 1);
    CHECK (settingsChoices[0].selector.builtin);
    CHECK (settingsChoices[0].selector.typeId == "eq");
    CHECK (settingsChoices[0].label.contains ("Origin"));
    CHECK_FALSE (settingsChoices[1].selector.builtin);
    CHECK (settingsChoices[1].selector.ordinal == 0);
    CHECK (settingsChoices[2].selector.scope.kind
           == plugintransfer::ScopeAddress::Kind::bus);
    CHECK (settingsChoices[2].selector.scope.busName == "Bus 1");
    CHECK (settingsChoices[3].selector.scope.kind
           == plugintransfer::ScopeAddress::Kind::master);
    CHECK (settingsChoices[4].selector.scope.kind
           == plugintransfer::ScopeAddress::Kind::clip);
    CHECK (settingsChoices[4].selector.scope.clipId == "clip-1");

    const auto chainChoices = collectChainChoices (parsed, 0, "");
    REQUIRE (chainChoices.size() == 4);
    CHECK (chainChoices[0].scope.kind == plugintransfer::ScopeAddress::Kind::track);
    CHECK (chainChoices[0].scope.trackIndex == 1);
    CHECK (chainChoices[0].label.contains ("2"));
    CHECK (chainChoices[1].scope.kind == plugintransfer::ScopeAddress::Kind::bus);
    CHECK (chainChoices[2].scope.kind == plugintransfer::ScopeAddress::Kind::master);
    CHECK (chainChoices[3].scope.kind == plugintransfer::ScopeAddress::Kind::clip);

    // Same-group targets use the region label prefix and skip scene-less regions.
    const std::vector<SceneRegionInfo> regions {
        { 1, "Song A - Intro", true }, { 2, "Song A - Verse", true },
        { 3, "Song A - Solo", false }, { 4, "Song B - X", true },
        { 5, "Standalone", true }
    };
    const auto targets = sameGroupTargets (regions, 1);
    REQUIRE (targets.size() == 1);
    CHECK (targets[0].markerId == 2);
    CHECK (targets[0].label == "Song A - Verse");
    CHECK (sameGroupTargets (regions, 5).empty());
    CHECK (sameGroupTargets (regions, 2).size() == 1);
    CHECK (sameGroupTargets (regions, 2)[0].markerId == 1);

    const auto others = otherSceneRegions (regions, 1);
    REQUIRE (others.size() == 3);
    CHECK (others[0].markerId == 2);
    CHECK (others[1].markerId == 4);
    CHECK (others[2].markerId == 5);

    // Status / report strings.
    {
        const ScopedUiLanguage en (UiLanguage::En);
        CHECK (copiedSettingsStatus ("EQ").contains ("EQ"));
        CHECK (copiedChainStatus ("Track 1").contains ("Track 1"));
        CHECK (pastedSettingsStatus ("EQ").contains ("EQ"));
        CHECK (pastedChainStatus ("Track 1").contains ("Track 1"));
        CHECK (copyFailedStatus ("bad").contains ("bad"));
        CHECK (pasteFailedStatus ("bad").contains ("bad"));
        CHECK (noClipboardStatus().isNotEmpty());

        const auto warnStatus = warningStatus ("base", { "warn", "two" });
        CHECK (warnStatus.contains ("base"));
        CHECK (warnStatus.contains (tr (TextKey::Marker_ApplySkipped, { { "n", "2" } })));
        CHECK (warningStatus ("base", {}).contains ("base"));
        CHECK (warningsTooltip ({ "warn", "two" }).contains ("warn"));
        CHECK (warningsTooltip ({ "warn", "two" }).contains ("two"));
        CHECK (statusSeparator().contains (" "));

        SceneApplyResult result;
        result.chain = false;
        result.applied = 2;
        result.skipped = 1;
        result.warnings.add ("warning: one");
        const auto message = sceneApplyStatus (result);
        CHECK (message.contains ("2"));
        CHECK (message.contains ("1"));
        CHECK (message.contains ("warning: one"));
        CHECK (message.contains (tr (TextKey::Marker_ApplySkipped, { { "n", "1" } })));

        result.chain = true;
        CHECK (sceneApplyStatus (result).contains ("2"));

        result.ok = false;
        result.error = "boom";
        CHECK (sceneApplyStatus (result).contains ("boom"));
        CHECK (dialogTitle().isNotEmpty());
        CHECK (dialogHint().isNotEmpty());
        CHECK (dialogEmpty().isNotEmpty());
        CHECK (scopeLabel (plugintransfer::ScopeAddress::forTrack (3)).contains ("3"));
        CHECK (scopeLabel (plugintransfer::ScopeAddress::forBus ("Bus 1")).contains ("Bus 1"));
        CHECK (scopeLabel (plugintransfer::ScopeAddress::forMaster()).isNotEmpty());
        CHECK (scopeLabel (plugintransfer::ScopeAddress::forClip (1, "c1")).contains ("c1"));

        // Target preselection: same-group ticks all; selected-regions intersects the
        // Markup selection when present, otherwise all.
        const std::vector<TargetChoice> targetChoices { { 2, "A - B" }, { 4, "A - C" } };
        const auto sameGroup = initialTargetSelection (targetChoices, 2, false);
        CHECK (sameGroup == std::vector<bool> { true, true });
        const auto noSelection = initialTargetSelection (targetChoices, 0, true);
        CHECK (noSelection == std::vector<bool> { true, true });
        const auto intersect = initialTargetSelection (targetChoices, 2, true);
        CHECK (intersect == std::vector<bool> { true, false });
        const auto noHit = initialTargetSelection (targetChoices, 99, true);
        CHECK (noHit == std::vector<bool> { false, false });
    }

    {
        const ScopedUiLanguage ru (UiLanguage::Ru);
        CHECK (scopeLabel (plugintransfer::ScopeAddress::forTrack (1)).contains ("1"));
        CHECK (chainChoiceLabel (plugintransfer::ScopeAddress::forMaster(), 2).contains ("2"));

        // RU width budgets for the new P3-3/P3-4 controls (actual fonts).
        const auto buttonFont = brand::uiMedium (12.0f);
        const TextKey transferButtons[] = {
            TextKey::Fx_CopySettings, TextKey::Fx_PasteSettings, TextKey::Fx_CopyChain,
            TextKey::Fx_PasteChain, TextKey::Fx_TrackTransferMenu
        };

        for (auto key : transferButtons)
        {
            INFO (tr (key).toStdString());
            CHECK (textWidth (buttonFont, tr (key)) + 24 <= 168);
        }

        const auto sceneBadgeFont = brand::uiMedium (10.0f);
        const TextKey sceneBadges[] = {
            TextKey::Fx_SceneBadgeAdded, TextKey::Fx_SceneBadgeOther,
            TextKey::Fx_SceneBadgeMissing
        };

        for (auto key : sceneBadges)
        {
            INFO (tr (key).toStdString());
            CHECK (textWidth (sceneBadgeFont, tr (key)) + 12 <= 68);
        }
    }

    clearClipboard();
}

TEST_CASE ("scene badge model: live presence against active, base and other scenes (P3-4)")
{
    using namespace rrs::scenebadge;

    auto parse = [] (const char* json)
    {
        rrs::mixrecipe::Recipe recipe;
        juce::String error;

        if (! rrs::mixrecipe::parseScene (juce::String (json), 2, recipe, error))
            return rrs::mixrecipe::Recipe {};

        return recipe;
    };

    const auto active = parse (R"({ "version": 3, "plugins": [
        { "trackIndex": 1, "builtin": "eq" },
        { "trackIndex": 1, "builtin": "reverb" } ] })");
    const auto base = parse (R"({ "version": 3, "plugins": [
        { "trackIndex": 1, "builtin": "eq" } ] })");
    const auto other = parse (R"({ "version": 3, "plugins": [
        { "trackIndex": 1, "builtin": "delay" } ] })");
    const auto other2 = parse (R"({ "version": 3, "plugins": [
        { "trackIndex": 1, "vendor": "RAW Radio", "name": "Hall" } ] })");
    REQUIRE (recipeHasBuiltin (active, plugintransfer::ScopeAddress::forTrack (1), "eq"));

    const auto scope = plugintransfer::ScopeAddress::forTrack (1);
    std::vector<const rrs::mixrecipe::Recipe*> others { &other, &other2 };

    ChainIdentity eq { true, "eq", {}, {} };
    ChainIdentity reverb { true, "reverb", {}, {} };
    ChainIdentity delay { true, "delay", {}, {} };
    ChainIdentity lowpass { true, "lowpass", {}, {} };
    ChainIdentity hall { false, {}, "RAW Radio", "Hall" };

    CHECK (badgeFor (active, &base, others, scope, eq) == Kind::none);
    CHECK (badgeFor (active, &base, others, scope, reverb) == Kind::addedByThisScene);
    CHECK (badgeFor (active, &base, others, scope, delay) == Kind::onlyInAnotherScene);
    CHECK (badgeFor (active, &base, others, scope, lowpass) == Kind::missingInScene);
    CHECK (badgeFor (active, &base, others, scope, hall) == Kind::onlyInAnotherScene);

    // Without a base snapshot an entry present in the active scene is still
    // reported as "this scene" (conservative fallback, never suppressed).
    CHECK (badgeFor (active, nullptr, others, scope, reverb) == Kind::addedByThisScene);

    // UX §8.3 dirty semantics: when the controller supplies dirty=false, even an
    // active-scene entry without a base match is NOT "this scene"; dirty=true marks
    // active-scene entries as "this scene" regardless of the base snapshot.
    CHECK (badgeFor (active, &base, others, scope, eq, false) == Kind::none);
    CHECK (badgeFor (active, &base, others, scope, eq, true) == Kind::addedByThisScene);
    CHECK (badgeFor (active, &base, others, scope, reverb, false) == Kind::none);
    CHECK (badgeFor (active, &base, others, scope, reverb, true) == Kind::addedByThisScene);
    CHECK (badgeFor (active, &base, others, scope, delay, true) == Kind::onlyInAnotherScene);
    CHECK (badgeFor (active, nullptr, others, scope, reverb, false) == Kind::none);

    // Presence flags are exposed for callers that inspect them directly.
    const auto presence = presenceFor (active, &base, others, scope, reverb);
    CHECK (presence.inCurrentScene);
    CHECK_FALSE (presence.inAnotherScene);
    CHECK (presence.addedWhileSceneActive);

    const auto missingPresence = presenceFor (active, &base, others, scope, delay);
    CHECK_FALSE (missingPresence.inCurrentScene);
    CHECK (missingPresence.inAnotherScene);
    CHECK_FALSE (missingPresence.addedWhileSceneActive);

    const ScopedUiLanguage en (UiLanguage::En);
    CHECK (tooltip (Kind::none).isEmpty());
    CHECK (tooltip (Kind::addedByThisScene) == label (Kind::addedByThisScene));
    CHECK (tooltip (Kind::onlyInAnotherScene) == label (Kind::onlyInAnotherScene));
    CHECK (tooltip (Kind::missingInScene) == label (Kind::missingInScene));

    const ScopedUiLanguage ru (UiLanguage::Ru);
    CHECK (label (Kind::missingInScene).contains ("сцене"));
    CHECK (tooltip (Kind::missingInScene) == label (Kind::missingInScene));
}

//==============================================================================
// P2-1a (FR-AUT-2): ONE converter between parameter units and the value stored in
// the engine's AutomationCurve. Volume uses the engine's own fader law (dB <->
// fader position 0..1), pan is stored natively (-1..+1) with a 0..1 UI form.
TEST_CASE ("automation map: volume converter extremes and round-trip (FR-AUT-2)")
{
    using namespace rrs::automation;

    // Volume: dB -> fader position (engine law) -> dB round-trips at the extremes.
    const auto posMinus60 = valueToCurveValue (Parameter::Volume, -60.0f);
    const auto posUnity = valueToCurveValue (Parameter::Volume, 0.0f);
    const auto posPlus12 = valueToCurveValue (Parameter::Volume, 12.0f);

    CHECK (posUnity == doctest::Approx (std::exp (-6.0f * (1.0f / 20.0f))).epsilon (1e-6));
    CHECK (posMinus60 > 0.0f);
    CHECK (posMinus60 < posUnity);
    CHECK (posPlus12 > posUnity);
    CHECK (posMinus60 < 1.0f);
    CHECK (posPlus12 > 1.0f);   // the engine fader position is allowed above 1 (+6 dB at 1)

    CHECK (curveValueToValue (Parameter::Volume, posMinus60) == doctest::Approx (-60.0f).epsilon (1e-3));
    CHECK (curveValueToValue (Parameter::Volume, posUnity) == doctest::Approx (0.0f).epsilon (1e-4));
    CHECK (curveValueToValue (Parameter::Volume, posPlus12) == doctest::Approx (12.0f).epsilon (1e-3));

    // Engine law: position 0 is -100 dB (silence).
    CHECK (curveValueToValue (Parameter::Volume, 0.0f) == doctest::Approx (-100.0f));

    // Normalised form of volume IS the fader position (the legacy +12 dB range
    // sits above position 1; the engine parameter clips at its own 0..1 range).
    CHECK (valueToNormalised (Parameter::Volume, 0.0f) == doctest::Approx (posUnity));
    CHECK (valueToNormalised (Parameter::Volume, 12.0f) == doctest::Approx (posPlus12));
    CHECK (normalisedToValue (Parameter::Volume, posUnity) == doctest::Approx (0.0f).epsilon (1e-4));
    CHECK (normalisedToValue (Parameter::Volume, posPlus12) == doctest::Approx (12.0f).epsilon (1e-3));

    // Clamps: out-of-range and non-finite values saturate (NaN -> 0).
    CHECK (clampValue (Parameter::Volume, 99.0f) == doctest::Approx (12.0f));
    CHECK (clampValue (Parameter::Volume, -999.0f) == doctest::Approx (-60.0f));
    CHECK (clampValue (Parameter::Volume, std::numeric_limits<float>::quiet_NaN()) == 0.0f);
    CHECK (valueToCurveValue (Parameter::Volume, 99.0f) == doctest::Approx (posPlus12));
    CHECK (valueToCurveValue (Parameter::Volume, -999.0f) == doctest::Approx (posMinus60));
    CHECK (clampCurve (2.0f) == 1.0f);
    CHECK (clampCurve (-3.0f) == -1.0f);
}

TEST_CASE ("automation map: pan converter extremes and round-trip (FR-AUT-2)")
{
    using namespace rrs::automation;

    // Pan: parameter units -1..+1, stored natively in the curve; normalised 0..1.
    CHECK (valueToCurveValue (Parameter::Pan, -1.0f) == doctest::Approx (-1.0f));
    CHECK (valueToCurveValue (Parameter::Pan, 0.0f) == doctest::Approx (0.0f));
    CHECK (valueToCurveValue (Parameter::Pan, 1.0f) == doctest::Approx (1.0f));
    CHECK (curveValueToValue (Parameter::Pan, -1.0f) == doctest::Approx (-1.0f));
    CHECK (curveValueToValue (Parameter::Pan, 0.25f) == doctest::Approx (0.25f));
    CHECK (curveValueToValue (Parameter::Pan, 1.0f) == doctest::Approx (1.0f));

    CHECK (valueToNormalised (Parameter::Pan, -1.0f) == doctest::Approx (0.0f));
    CHECK (valueToNormalised (Parameter::Pan, 0.0f) == doctest::Approx (0.5f));
    CHECK (valueToNormalised (Parameter::Pan, 1.0f) == doctest::Approx (1.0f));
    CHECK (normalisedToValue (Parameter::Pan, 0.0f) == doctest::Approx (-1.0f));
    CHECK (normalisedToValue (Parameter::Pan, 0.5f) == doctest::Approx (0.0f));
    CHECK (normalisedToValue (Parameter::Pan, 1.0f) == doctest::Approx (1.0f));

    for (const float pan : { -1.0f, -0.5f, 0.0f, 0.33f, 1.0f })
    {
        const auto normalised = valueToNormalised (Parameter::Pan, pan);
        CHECK (normalised >= 0.0f);
        CHECK (normalised <= 1.0f);
        CHECK (normalisedToValue (Parameter::Pan, normalised)
               == doctest::Approx (pan).epsilon (1e-5));
        CHECK (curveValueToValue (Parameter::Pan, valueToCurveValue (Parameter::Pan, pan))
               == doctest::Approx (pan).epsilon (1e-5));
    }

    CHECK (clampValue (Parameter::Pan, 5.0f) == 1.0f);
    CHECK (clampValue (Parameter::Pan, -5.0f) == -1.0f);
    CHECK (valueToNormalised (Parameter::Pan, 5.0f) == 1.0f);
    CHECK (normalisedToValue (Parameter::Pan, 2.0f) == 1.0f);
}

TEST_CASE ("automation map: validation and linked-pair pan expansion (FR-AUT-1/2/5)")
{
    using namespace rrs::automation;

    CHECK (validatePoints (Parameter::Volume, {}).contains ("at least one point"));
    CHECK (validatePoints (Parameter::Pan, {}).contains ("A pan automation"));
    CHECK (validatePoints (Parameter::Volume, { { 0.0, 0.0f, 0.0f } }).isEmpty());
    CHECK (validatePoints (Parameter::Pan, { { 0.0, -1.0f, -1.0f }, { 1.0, 1.0f, 1.0f } }).isEmpty());

    CHECK (validatePoints (Parameter::Volume, { { 0.0, -61.0f, 0.0f } }).contains ("outside"));
    CHECK (validatePoints (Parameter::Volume, { { 0.0, 13.0f, 0.0f } }).contains ("gainDb"));
    CHECK (validatePoints (Parameter::Pan, { { 0.0, 1.5f, 0.0f } }).contains ("pan"));
    CHECK (validatePoints (Parameter::Pan, { { 0.0, 0.0f, 1.5f } }).contains ("curve"));
    CHECK (validatePoints (Parameter::Pan, { { 1.0, 0.0f, 0.0f }, { 0.5, 0.0f, 0.0f } })
               .contains ("backwards"));
    CHECK (validatePoints (Parameter::Pan, { { -1.0, 0.0f, 0.0f } }).contains (">= 0"));
    CHECK (validatePoints (Parameter::Pan,
                           { { std::numeric_limits<double>::quiet_NaN(), 0.0f, 0.0f } })
               .contains ("finite"));
    CHECK (validatePoints (Parameter::Volume,
                           { { 0.0, std::numeric_limits<float>::infinity(), 0.0f } })
               .contains ("finite"));

    // Linked pair: same base rule as setLinkGroupPan (first -1, rest +1, single 0).
    CHECK (pairPanBase (0, 2) == -1.0f);
    CHECK (pairPanBase (1, 2) == 1.0f);
    CHECK (pairPanBase (0, 1) == 0.0f);

    CHECK (expandPairPan (0.0f, 0, 2) == -1.0f);
    CHECK (expandPairPan (0.0f, 1, 2) == 1.0f);
    CHECK (expandPairPan (0.5f, 0, 2) == doctest::Approx (-0.5f));
    CHECK (expandPairPan (0.5f, 1, 2) == doctest::Approx (1.0f));   // clamped
    CHECK (expandPairPan (-0.25f, 0, 2) == doctest::Approx (-1.0f)); // clamped
    CHECK (expandPairPan (0.25f, 0, 1) == doctest::Approx (0.25f));

    // Collapse reads a NON-saturated member, so the pair round-trips for every
    // shift in -1..+1 (including the clamp edges and s = 0 where both sit on their
    // base edges and the fallback is 0). Member order is group order; the lead can
    // be the second member without changing the shift.
    for (const float shift : { -1.0f, -0.75f, -0.5f, 0.0f, 0.5f, 0.75f, 1.0f })
    {
        const float values[2] { expandPairPan (shift, 0, 2), expandPairPan (shift, 1, 2) };
        const auto collapsed = collapsePairPan (values, 2);

        INFO ("shift " << shift << " -> values " << values[0] << ", " << values[1]
                       << " -> collapse " << collapsed);
        CHECK (collapsed == doctest::Approx (shift).epsilon (1e-5));
        CHECK (expandPairPan (collapsed, 0, 2) == doctest::Approx (values[0]).epsilon (1e-5));
        CHECK (expandPairPan (collapsed, 1, 2) == doctest::Approx (values[1]).epsilon (1e-5));
    }

    // Clamp-edge specifics: shift 0.5 clamps member 1; shift -0.5 clamps member 0;
    // both saturate only at s = 0 (fallback 0). A 3-member group uses +1 for all
    // members after the first.
    {
        const float plusHalf[2] { -0.5f, 1.0f };
        CHECK (collapsePairPan (plusHalf, 2) == doctest::Approx (0.5f));

        const float minusHalf[2] { -1.0f, 0.5f };
        CHECK (collapsePairPan (minusHalf, 2) == doctest::Approx (-0.5f));

        const float bothEdges[2] { -1.0f, 1.0f };
        CHECK (collapsePairPan (bothEdges, 2) == doctest::Approx (0.0f));

        const float three[3] { -1.0f, 0.5f, 0.5f };
        CHECK (collapsePairPan (three, 3) == doctest::Approx (-0.5f));

        const float threePlus[3] { -0.25f, 1.0f, 1.0f };
        CHECK (collapsePairPan (threePlus, 3) == doctest::Approx (0.75f));

        const float single[1] { 0.3f };
        CHECK (collapsePairPan (single, 1) == doctest::Approx (0.3f));
        CHECK (collapsePairPan (single, 0) == doctest::Approx (0.0f));
        CHECK (collapsePairPan (nullptr, 2) == doctest::Approx (0.0f));

        // Entirely saturated / out-of-range input is clamped to -1..+1.
        const float out[2] { -5.0f, 5.0f };
        CHECK (collapsePairPan (out, 2) == doctest::Approx (0.0f));
    }
}

// P2-2a (FR-AUT-8): plugin parameter automation units. Callers talk NORMALISED
// 0..1; the engine's NormalisableRange (min/max/skew, the parameter's own range)
// maps to the native value stored in the AutomationCurve and back.
TEST_CASE ("plugin parameter map: normalised and native conversion with skew, range, default and non-finite values (P2-2a)")
{
    using namespace rrs::pluginparam;

    const juce::NormalisableRange<float> unit (0.0f, 1.0f);
    CHECK (normalisedToNative (unit, 0.0f) == doctest::Approx (0.0f));
    CHECK (normalisedToNative (unit, 0.25f) == doctest::Approx (0.25f));
    CHECK (normalisedToNative (unit, 1.0f) == doctest::Approx (1.0f));
    CHECK (nativeToNormalised (unit, 0.0f) == doctest::Approx (0.0f));
    CHECK (nativeToNormalised (unit, 0.25f) == doctest::Approx (0.25f));
    CHECK (nativeToNormalised (unit, 1.0f) == doctest::Approx (1.0f));

    // Out-of-range saturates through the range.
    CHECK (normalisedToNative (unit, -0.5f) == doctest::Approx (0.0f));
    CHECK (normalisedToNative (unit, 1.5f) == doctest::Approx (1.0f));
    CHECK (nativeToNormalised (unit, -3.0f) == doctest::Approx (0.0f));
    CHECK (nativeToNormalised (unit, 3.0f) == doctest::Approx (1.0f));

    // NaN -> range start / 0; +/-Inf saturate.
    const auto quietNaN = std::numeric_limits<float>::quiet_NaN();
    const auto posInf = std::numeric_limits<float>::infinity();
    const auto negInf = -std::numeric_limits<float>::infinity();
    CHECK (normalisedToNative (unit, quietNaN) == doctest::Approx (0.0f));
    CHECK (normalisedToNative (unit, posInf) == doctest::Approx (1.0f));
    CHECK (normalisedToNative (unit, negInf) == doctest::Approx (0.0f));
    CHECK (nativeToNormalised (unit, quietNaN) == doctest::Approx (0.0f));
    CHECK (nativeToNormalised (unit, posInf) == doctest::Approx (1.0f));
    CHECK (nativeToNormalised (unit, negInf) == doctest::Approx (0.0f));

    // A non-unit native range (e.g. a low-pass frequency 10..22000 Hz, default 4000).
    const juce::NormalisableRange<float> frequency (10.0f, 22000.0f);
    CHECK (normalisedToNative (frequency, 0.0f) == doctest::Approx (10.0f));
    CHECK (normalisedToNative (frequency, 0.5f) == doctest::Approx (11005.0f));
    CHECK (normalisedToNative (frequency, 1.0f) == doctest::Approx (22000.0f));
    CHECK (nativeToNormalised (frequency, 10.0f) == doctest::Approx (0.0f));
    CHECK (nativeToNormalised (frequency, 22000.0f) == doctest::Approx (1.0f));
    CHECK (nativeToNormalised (frequency, 11005.0f) == doctest::Approx (0.5f).epsilon (1e-6));

    // Default value maps through the same converter and round-trips.
    const auto defaultNormalised = nativeToNormalised (frequency, 4000.0f);
    CHECK (defaultNormalised == doctest::Approx (frequency.convertTo0to1 (4000.0f)));
    CHECK (defaultNormalised > 0.0f);
    CHECK (defaultNormalised < 1.0f);
    CHECK (normalisedToNative (frequency, defaultNormalised)
           == doctest::Approx (4000.0f).epsilon (1e-2));

    // Skew is honoured (a skewed range is non-linear; the round-trip stays exact).
    const juce::NormalisableRange<float> skewed (0.0f, 1.0f, 0.0f, 0.5f);
    CHECK (skewed.convertFrom0to1 (0.25f) == doctest::Approx (0.0625f).epsilon (1e-5));
    CHECK (normalisedToNative (skewed, 0.25f) == doctest::Approx (0.0625f).epsilon (1e-5));
    CHECK (nativeToNormalised (skewed, 0.0625f) == doctest::Approx (0.25f).epsilon (1e-4));
    CHECK (normalisedToNative (skewed, 0.5f) != doctest::Approx (0.5f));

    for (const float n : { 0.0f, 0.1f, 0.25f, 0.5f, 0.75f, 1.0f })
    {
        const auto native = normalisedToNative (skewed, n);
        CHECK (nativeToNormalised (skewed, native) == doctest::Approx (n).epsilon (1e-4));
        const auto nativeFreq = normalisedToNative (frequency, n);
        CHECK (nativeToNormalised (frequency, nativeFreq) == doctest::Approx (n).epsilon (1e-5));
    }

    // Degenerate range: no division by zero.
    const juce::NormalisableRange<float> degenerate (5.0f, 5.0f);
    CHECK (normalisedToNative (degenerate, 0.5f) == doctest::Approx (5.0f));
    CHECK (nativeToNormalised (degenerate, 5.0f) == doctest::Approx (0.0f));

    CHECK (clampNormalised (-1.0f) == 0.0f);
    CHECK (clampNormalised (2.0f) == 1.0f);
    CHECK (clampNormalised (quietNaN) == 0.0f);
    CHECK (clampCurve (-2.0f) == -1.0f);
    CHECK (clampCurve (2.0f) == 1.0f);
    CHECK (clampCurve (quietNaN) == 0.0f);
}

TEST_CASE ("plugin parameter map: validation rejects non-finite, out-of-range, backwards points and enforces the point limit (P2-2a)")
{
    using namespace rrs::pluginparam;

    // Empty list is valid: it means "clear the curve".
    CHECK (validatePoints ({}).isEmpty());

    // Straight + curved + duplicate times are valid (engine allows equal times).
    CHECK (validatePoints ({ { 0.0, 0.0f, 0.0f },
                             { 1.0, 1.0f, 1.0f },
                             { 1.0, 0.5f, -1.0f } }).isEmpty());
    CHECK (validatePoints ({ { 0.0, 0.5f, 0.0f } }).isEmpty());

    // Non-finite fields.
    CHECK (validatePoints ({ { std::numeric_limits<double>::quiet_NaN(), 0.5f, 0.0f } })
               .contains ("finite"));
    CHECK (validatePoints ({ { 0.0, std::numeric_limits<float>::infinity(), 0.0f } })
               .contains ("finite"));
    CHECK (validatePoints ({ { 0.0, 0.5f, std::numeric_limits<float>::quiet_NaN() } })
               .contains ("finite"));

    // Time constraints + index in the message.
    CHECK (validatePoints ({ { -1.0, 0.5f, 0.0f } }).contains (">= 0"));
    CHECK (validatePoints ({ { 0.0, 0.5f, 0.0f }, { 2.0, 0.5f, 0.0f }, { 1.0, 0.5f, 0.0f } })
               .contains ("backwards"));
    CHECK (validatePoints ({ { 0.0, 0.5f, 0.0f }, { 2.0, 0.5f, 0.0f }, { 1.0, 0.5f, 0.0f } })
               .contains ("points[2]"));

    // Normalised value range 0..1.
    CHECK (validatePoints ({ { 0.0, -0.01f, 0.0f } }).contains ("value"));
    CHECK (validatePoints ({ { 0.0, -0.01f, 0.0f } }).contains ("outside 0 .. 1"));
    CHECK (validatePoints ({ { 0.0, 1.01f, 0.0f } }).contains ("outside 0 .. 1"));
    CHECK (validatePoints ({ { 0.0, 0.0f, 0.0f } }).isEmpty());
    CHECK (validatePoints ({ { 0.0, 1.0f, 0.0f } }).isEmpty());

    // Curve range -1..+1.
    CHECK (validatePoints ({ { 0.0, 0.5f, 1.5f } }).contains ("curve"));
    CHECK (validatePoints ({ { 0.0, 0.5f, -1.5f } }).contains ("outside -1 .. 1"));

    // Point limit: 10 000 OK, 10 001 refused with the limit named.
    std::vector<pluginparam::Point> atLimit ((size_t) maxPoints, { 0.0, 0.5f, 0.0f });
    CHECK (validatePoints (atLimit).isEmpty());
    std::vector<pluginparam::Point> overLimit ((size_t) maxPoints + 1, { 0.0, 0.5f, 0.0f });
    CHECK (validatePoints (overLimit).contains ("too many"));
    CHECK (validatePoints (overLimit).contains ("10000"));
}

// P2-1b (FR-AUT-3/4/5): pure automation-mode helpers — engine id mapping,
// write-on-move applicability (play + non-Read + not recording) and punch-out rules.
TEST_CASE ("automation modes: engine ids, write-on-move rules and punch-out mapping (P2-1b)")
{
    using namespace rrs::automation;

    for (auto mode : { Mode::read, Mode::touch, Mode::latch, Mode::write })
    {
        CHECK (isValidMode (mode));
        const auto parsed = modeFromString (modeName (mode));
        REQUIRE (parsed.has_value());
        CHECK (*parsed == mode);
    }

    CHECK (juce::String (modeName (Mode::read)) == "read");
    CHECK (juce::String (modeName (Mode::touch)) == "touch");
    CHECK (juce::String (modeName (Mode::latch)) == "latch");
    CHECK (juce::String (modeName (Mode::write)) == "write");
    CHECK_FALSE (modeFromString ("Read").has_value());
    CHECK_FALSE (modeFromString ("off").has_value());
    CHECK_FALSE (modeFromString ("").has_value());
    CHECK_FALSE (isValidMode (static_cast<Mode> (99)));

    // Write-on-move only while playing, not recording, and never in Read.
    for (auto mode : { Mode::read, Mode::touch, Mode::latch, Mode::write })
    {
        const bool writing = mode != Mode::read;
        CHECK (writesOnValueChange (true, mode, false) == writing);
        CHECK_FALSE (writesOnValueChange (false, mode, false));
        CHECK_FALSE (writesOnValueChange (true, mode, true));
        CHECK_FALSE (writesOnValueChange (false, mode, true));
    }

    // Punch-out rules mirror AutomationRecordManager: touch/write punch out on
    // gesture end; write -> latch on punch-out; read/touch/latch stay unchanged.
    CHECK_FALSE (punchesOutOnGestureEnd (Mode::read));
    CHECK (punchesOutOnGestureEnd (Mode::touch));
    CHECK_FALSE (punchesOutOnGestureEnd (Mode::latch));
    CHECK (punchesOutOnGestureEnd (Mode::write));
    CHECK (modeAfterGesturePunchOut (Mode::read) == Mode::read);
    CHECK (modeAfterGesturePunchOut (Mode::touch) == Mode::touch);
    CHECK (modeAfterGesturePunchOut (Mode::latch) == Mode::latch);
    CHECK (modeAfterGesturePunchOut (Mode::write) == Mode::latch);
}

//==============================================================================
// P2-1d — automation lane pure logic (FR-AUT-6): stack rows (64 px row under the
// selected track, master lane last; bit-identical to computeLaneRects with the lanes
// closed), header control hit zones, time/value mapping, screen-space point and
// Bézier-handle hit zones, snap, point-edit helpers and readouts.
//==============================================================================
TEST_CASE ("automation lane: rows match computeLaneRects with both lanes closed (FR-AUT-6 regression)")
{
    using namespace rrs;

    const juce::Rectangle<int> areas[] = { { 0, 0, 800, 400 }, { 0, 0, 800, 200 },
                                           { 0, 0, 800, 80 }, { 0, 0, 0, 200 } };

    for (const auto& area : areas)
        for (int numTracks = 0; numTracks <= 8; ++numTracks)
            for (int preset = 0; preset <= 2; ++preset)
            {
                const int laneHeight = track_lane::uniformLaneHeight (area.getHeight(), numTracks,
                                                                      preset);
                const int maxScroll = track_lane::maxScrollOffset (area.getHeight(), numTracks,
                                                                   laneHeight);

                for (const int scroll : { 0, 10, maxScroll / 2, maxScroll, maxScroll + 50 })
                {
                    autolane::StackParams params;
                    params.numTracks = numTracks;
                    params.selectedTrackIndex = numTracks > 0 ? 0 : -1;
                    params.scrollOffsetY = scroll;
                    params.preset = preset;
                    params.trackLaneOpen = false;
                    params.masterLaneOpen = false;

                    const auto rows = autolane::rows (area, params);
                    const auto expected = track_lane::computeLaneRects (area, numTracks, scroll,
                                                                        preset);
                    const auto actual = autolane::trackRects (rows);
                    REQUIRE (actual.size() == expected.size());

                    for (size_t i = 0; i < actual.size(); ++i)
                        CHECK (actual[i] == expected[i]);

                    CHECK (autolane::maxScrollOffset (area, params) == maxScroll);
                    CHECK (autolane::needsScroll (area, params) == (maxScroll > 0));
                    CHECK (autolane::clampScrollOffset (scroll, area, params)
                           == track_lane::clampScrollOffset (scroll, area.getHeight(), numTracks,
                                                             laneHeight));

                    if (area.getWidth() > 0 && area.getHeight() > 0)
                        for (int y = area.getY(); y < area.getBottom(); ++y)
                            CHECK (autolane::trackIndexAtY (rows, y)
                                   == track_lane::laneIndexAtY (y - area.getY(), numTracks,
                                                                laneHeight, scroll));
                }
            }
}

TEST_CASE ("automation lane: 64 px row under the selected track, master lane last, scroll grows by 64")
{
    using namespace rrs;

    const juce::Rectangle<int> area { 0, 0, 800, 200 };
    autolane::StackParams base;
    base.numTracks = 5;
    base.selectedTrackIndex = 2;
    base.preset = 1;

    const auto baseRows = autolane::rows (area, base);
    const auto baseRects = autolane::trackRects (baseRows);
    REQUIRE (baseRects.size() == 5);

    const int laneHeight = track_lane::uniformLaneHeight (area.getHeight(), 5, 1);

    // Track lane only: inserted directly under the selected track, tracks unchanged height.
    auto withTrackLane = base;
    withTrackLane.trackLaneOpen = true;
    const auto rows = autolane::rows (area, withTrackLane);
    REQUIRE (rows.size() == 6);
    CHECK (rows[0].kind == autolane::RowKind::track);
    CHECK (rows[1].kind == autolane::RowKind::track);
    CHECK (rows[2].kind == autolane::RowKind::track);
    CHECK (rows[2].trackIndex == 2);
    CHECK (rows[3].kind == autolane::RowKind::automation);
    CHECK (rows[3].trackIndex == 2);
    CHECK (rows[4].kind == autolane::RowKind::track);
    CHECK (rows[4].trackIndex == 3);

    const auto rects = autolane::trackRects (rows);
    REQUIRE (rects.size() == 5);

    for (const auto& r : rects)
        CHECK (r.getHeight() == laneHeight);

    CHECK (rects[0] == baseRects[0]);
    CHECK (rects[1] == baseRects[1]);
    CHECK (rects[2] == baseRects[2]);
    CHECK (rows[3].rect.getY() == rects[2].getBottom());
    CHECK (rows[3].rect.getHeight() == autolane::laneHeight);
    CHECK (autolane::laneHeight == 64);
    CHECK (rows[3].rect.getX() == rects[0].getX());
    CHECK (rows[3].rect.getWidth() == rects[0].getWidth());
    CHECK (rects[3].getY() == rows[3].rect.getBottom());
    CHECK (rects[3].getY() == baseRects[3].getY() + autolane::laneHeight);
    CHECK (rects[4].getY() == baseRects[4].getY() + autolane::laneHeight);

    // Scroll maximum grows by exactly 64 px for one open lane, 128 for both.
    CHECK (autolane::maxScrollOffset (area, withTrackLane)
           == autolane::maxScrollOffset (area, base) + 64);

    // Master lane: last row of the stack, still 64 px, tracks unchanged.
    auto withMaster = base;
    withMaster.masterLaneOpen = true;
    const auto masterRows = autolane::rows (area, withMaster);
    REQUIRE (masterRows.size() == 6);
    CHECK (masterRows.back().kind == autolane::RowKind::master);
    CHECK (masterRows.back().rect.getHeight() == 64);
    CHECK (autolane::trackRects (masterRows) == baseRects);
    CHECK (autolane::masterRow (masterRows) != nullptr);
    CHECK (autolane::automationRow (masterRows) == nullptr);

    auto both = base;
    both.trackLaneOpen = true;
    both.masterLaneOpen = true;
    const auto bothRows = autolane::rows (area, both);
    REQUIRE (bothRows.size() == 7);
    CHECK (bothRows.back().kind == autolane::RowKind::master);
    CHECK (bothRows[6].rect.getY() == bothRows[5].rect.getBottom());
    CHECK (autolane::maxScrollOffset (area, both)
           == autolane::maxScrollOffset (area, base) + 128);

    // No selected track -> no track lane even when the flag is open; master still works.
    auto noSelection = base;
    noSelection.selectedTrackIndex = -1;
    noSelection.trackLaneOpen = true;
    CHECK (autolane::rows (area, noSelection).size() == 5);
    noSelection.selectedTrackIndex = 99;
    CHECK (autolane::rows (area, noSelection).size() == 5);

    // Row hit-tests: the lane row is not a track; the row below maps to its track.
    CHECK (autolane::rowIndexAtY (rows, rows[3].rect.getCentreY()) == 3);
    CHECK (autolane::trackIndexAtY (rows, rows[3].rect.getCentreY()) == -1);
    CHECK (autolane::trackIndexAtY (rows, rows[4].rect.getCentreY()) == 3);

    // Header / curve band / gutter anatomy: 64 = 2 + 22 + 38 + 2.
    const auto lane = rows[3].rect;
    const auto header = autolane::laneHeader (lane);
    const auto band = autolane::curveBandFor (lane);
    const auto gutter = autolane::laneGutter (lane);
    CHECK (header.getY() == lane.getY() + 2);
    CHECK (header.getHeight() == 22);
    CHECK (band.getY() == header.getBottom());
    CHECK (band.getHeight() == 38);
    CHECK (band.getBottom() + 2 == lane.getBottom());
    CHECK (band.getX() == lane.getX() + track_lane::gutterWidth);
    CHECK (band.getWidth() == lane.getWidth() - track_lane::gutterWidth);
    CHECK (gutter.getWidth() == track_lane::gutterWidth);

    // Visible row range skips rows outside the viewport; a viewport reaching the
    // lane row includes it.
    const auto visibleTop = autolane::visibleRowRange (rows, juce::Rectangle<int> (0, 0, 800, 120));
    CHECK (visibleTop.first == 0);
    CHECK (visibleTop.second == 3);
    const auto visibleLane = autolane::visibleRowRange (rows, juce::Rectangle<int> (0, 0, 800, 238));
    CHECK (visibleLane.first == 0);
    CHECK (visibleLane.second == 4);   // includes rows[3] (the automation lane)
}

TEST_CASE ("automation lane: header controls layout and hit zones")
{
    using namespace rrs;

    const juce::Rectangle<int> lane { 8, 10, 600, 64 };
    autolane::HeaderMetrics metrics;
    metrics.paramChipWidth[0] = 40;
    metrics.paramChipWidth[1] = 44;

    const auto layout = autolane::layoutHeader (lane, metrics);
    CHECK (layout.header == autolane::laneHeader (lane));
    CHECK (layout.curveBand == autolane::curveBandFor (lane));
    CHECK (layout.paramCount == 2);

    // Right-aligned: [param0][param1] [mode] [snap] [x].
    CHECK (layout.closeButton.getRight() == lane.getRight() - 4);
    CHECK (layout.closeButton.getWidth() == 18);
    CHECK (layout.closeButton.getHeight() == 18);
    CHECK (layout.snapCombo.getRight() == layout.closeButton.getX() - 4);
    CHECK (layout.snapCombo.getWidth() == 84);
    CHECK (layout.snapCombo.getHeight() == 18);
    CHECK (layout.modeCombo.getRight() == layout.snapCombo.getX() - 4);
    CHECK (layout.modeCombo.getWidth() == 84);
    CHECK (layout.paramChip[1].getRight() == layout.modeCombo.getX() - 4);
    CHECK (layout.paramChip[1].getWidth() == 44);
    CHECK (layout.paramChip[0].getRight() == layout.paramChip[1].getX() - 2);
    CHECK (layout.paramChip[0].getWidth() == 40);
    CHECK (layout.paramChip[0].getX() >= lane.getX() + track_lane::gutterWidth + 4);
    CHECK (layout.paramChip[0].getHeight() == 18);

    for (int i = 0; i < 2; ++i)
        CHECK (layout.paramChip[i].getY() == layout.header.getCentreY() - 9);

    CHECK (autolane::headerPartAt (layout, layout.closeButton.getCentre())
           == autolane::HeaderPart::close);
    CHECK (autolane::headerPartAt (layout, layout.modeCombo.getCentre())
           == autolane::HeaderPart::mode);
    CHECK (autolane::headerPartAt (layout, layout.snapCombo.getCentre())
           == autolane::HeaderPart::snap);
    CHECK (autolane::headerPartAt (layout, layout.paramChip[0].getCentre())
           == autolane::HeaderPart::param0);
    CHECK (autolane::headerPartAt (layout, layout.paramChip[1].getCentre())
           == autolane::HeaderPart::param1);
    CHECK (autolane::headerPartAt (layout, { lane.getX() + 4, layout.header.getCentreY() })
           == autolane::HeaderPart::gutter);
    CHECK (autolane::headerPartAt (layout, layout.curveBand.getCentre())
           == autolane::HeaderPart::none);
    CHECK (autolane::headerPartAt (layout, { 0, 0 }) == autolane::HeaderPart::none);

    // A narrow lane shrinks the combos (down to / below 64) without leaving the lane.
    const juce::Rectangle<int> narrow { 0, 0, 260, 64 };
    const auto narrowLayout = autolane::layoutHeader (narrow, metrics);
    CHECK (narrowLayout.snapCombo.getX() >= narrow.getX() + track_lane::gutterWidth + 4);
    CHECK (narrowLayout.modeCombo.getX() >= narrow.getX() + track_lane::gutterWidth + 4);
    CHECK (narrowLayout.closeButton.getRight() == narrow.getRight() - 4);
    CHECK (narrowLayout.paramChip[0].isEmpty());   // no room left for the chips
    CHECK (narrowLayout.fxChip.isEmpty());
    CHECK (narrowLayout.snapCombo.getRight() <= narrowLayout.closeButton.getX() - 4);
    CHECK (narrowLayout.modeCombo.getRight() <= narrowLayout.snapCombo.getX() - 4);

    // P2-2d: track/master lanes have three chips `[Vol][Pan][FX v]`; the FX chip
    // sits next to the mode combo (4 px gap), the parameter chips follow with 2 px
    // gaps; right-to-left order is FX -> Pan -> Vol.
    {
        auto fxMetrics = metrics;
        fxMetrics.fxChipWidth = 40;
        fxMetrics.fxChipMinWidth = 19;
        const juce::Rectangle<int> wide { 8, 10, 600, 64 };
        const auto fxLayout = autolane::layoutHeader (wide, fxMetrics);
        CHECK_FALSE (fxLayout.fxChip.isEmpty());
        CHECK (fxLayout.fxChip.getWidth() == 40);
        CHECK (fxLayout.fxChip.getRight() == fxLayout.modeCombo.getX() - 4);
        CHECK (fxLayout.paramChip[1].getRight() == fxLayout.fxChip.getX() - 2);
        CHECK (fxLayout.paramChip[0].getRight() == fxLayout.paramChip[1].getX() - 2);
        CHECK (fxLayout.fxChip.getY() == fxLayout.header.getCentreY() - 9);
        CHECK (fxLayout.paramChip[0].getX() >= wide.getX() + track_lane::gutterWidth + 4);
        CHECK (autolane::headerPartAt (fxLayout, fxLayout.fxChip.getCentre())
               == autolane::HeaderPart::fxChip);
        CHECK (autolane::headerPartAt (fxLayout, fxLayout.paramChip[1].getCentre())
               == autolane::HeaderPart::param1);
        CHECK (autolane::headerPartAt (fxLayout, fxLayout.paramChip[0].getCentre())
               == autolane::HeaderPart::param0);

        // Medium width: FX + Pan fit, Vol may be clipped (never left of the gutter).
        const juce::Rectangle<int> medium { 0, 0, 420, 64 };
        const auto mediumLayout = autolane::layoutHeader (medium, fxMetrics);
        CHECK_FALSE (mediumLayout.fxChip.isEmpty());
        CHECK (mediumLayout.fxChip.getX() >= medium.getX() + track_lane::gutterWidth + 4);
        CHECK (mediumLayout.paramChip[0].getRight() <= mediumLayout.paramChip[1].getX() - 2);

        // Too narrow for the FX text + 8 px: the chip hides instead of clipping its
        // text (the parameter chips keep the old 4 px gap to the mode combo).
        auto tinyMetrics = metrics;
        tinyMetrics.fxChipWidth = 40;
        tinyMetrics.fxChipMinWidth = 40;
        const juce::Rectangle<int> tight { 0, 0, 340, 64 };
        const auto tightLayout = autolane::layoutHeader (tight, tinyMetrics);
        CHECK (tightLayout.fxChip.isEmpty());

        if (! tightLayout.paramChip[1].isEmpty())
            CHECK (tightLayout.paramChip[1].getRight() <= tightLayout.modeCombo.getX() - 4);
    }

    // Pair lane: two chips, no FX chip (metrics.fxChipWidth stays 0).
    {
        autolane::HeaderMetrics pairMetrics;
        pairMetrics.paramChipWidth[0] = 48;
        pairMetrics.paramChipWidth[1] = 48;
        pairMetrics.paramCount = 2;
        const juce::Rectangle<int> pairLane { 8, 10, 600, 64 };
        const auto pairLayout = autolane::layoutHeader (pairLane, pairMetrics);
        CHECK (pairLayout.fxChip.isEmpty());
        CHECK (pairLayout.paramChip[1].getRight() == pairLayout.modeCombo.getX() - 4);
        CHECK (pairLayout.paramChip[0].getRight() == pairLayout.paramChip[1].getX() - 2);
        CHECK (autolane::headerPartAt (pairLayout,
                                       { pairLayout.paramChip[1].getX() - 1,
                                         pairLayout.header.getCentreY() })
               == autolane::HeaderPart::none);
    }
}

TEST_CASE ("automation lane: time/value mapping round-trip and zoom-independent hit zones (FR-AUT-6)")
{
    using namespace rrs;

    const juce::Rectangle<int> area { 0, 0, 800, 400 };
    const auto layer = track_lane::timelineAreaFor (area);
    const juce::Rectangle<int> lane { 8, 20, 784, 64 };
    const auto band = autolane::curveBandFor (lane);

    const timeline_view::Window windows[] = {
        timeline_view::fromLength (100.0),
        [] { const auto v = timeline_view::zoomAt (timeline_view::fitAll (100.0), 4.0, 25.0, 100.0);
             return timeline_view::Window { v.originSeconds, v.spanSeconds }; }(),
        [] { const auto v = timeline_view::scrollBy (timeline_view::zoomAt (
                   timeline_view::fitAll (100.0), 50.0, 50.0, 100.0), 30.0, 100.0);
             return timeline_view::Window { v.originSeconds, v.spanSeconds }; }()
    };

    for (const auto& window : windows)
    {
        CHECK (autolane::xForTime (12.5, window, area)
               == timeline_view::xForTime (12.5, window, layer));
        CHECK (autolane::timeForX (200, window, area)
               == timeline_view::timeForX (200, window, layer));

        for (const double t : { 0.0, 5.0, 25.0, 50.0, 99.0 })
        {
            if (t < window.originSeconds || t > window.originSeconds + window.spanSeconds)
                continue;

            const auto x = autolane::xForTime (t, window, area);
            const auto back = autolane::timeForX (x, window, area);
            const auto pxSeconds = window.spanSeconds / (double) band.getWidth();
            CHECK (std::abs (back - t) <= pxSeconds + 1.0e-9);
        }

        CHECK (autolane::xForTime (0.0, window, area) == band.getX());
        CHECK (autolane::xForTime (window.originSeconds + window.spanSeconds, window, area)
               == band.getRight());
    }

    // minGap is at least 1 ms and 2 screen pixels at the current zoom.
    const auto gapWide = autolane::minGapSeconds (windows[0], area);
    const auto gapDeep = autolane::minGapSeconds (windows[2], area);
    CHECK (gapWide >= autolane::minGapSecondsFloor);
    CHECK (gapDeep >= autolane::minGapSecondsFloor);
    CHECK (gapWide == doctest::Approx (100.0 * 2.0 / (double) band.getWidth()));

    // Volume axis: the FR-MX-1 fader law (-inf bottom .. +6 top); +12 draws clamped.
    for (const float db : { -24.0f, -12.0f, -6.0f, 0.0f, 3.0f, 6.0f })
    {
        const auto y = autolane::yForValue (automation::Parameter::Volume, db, band);
        const auto back = autolane::valueForY (automation::Parameter::Volume, y, band);
        CHECK (back == doctest::Approx (db).epsilon (0.01));
    }

    // -40 dB sits on the fader floor (the mute detent), so it reads back as -60 dB.
    CHECK (autolane::yForValue (automation::Parameter::Volume, -40.0f, band)
           == doctest::Approx ((float) band.getBottom()));
    CHECK (autolane::valueForY (automation::Parameter::Volume, (float) band.getBottom(), band)
           == doctest::Approx (automation::minVolumeDb));
    CHECK (autolane::valueForY (automation::Parameter::Volume, (float) band.getY(), band)
           == doctest::Approx (autolane::laneMaxVolumeDb));
    CHECK (autolane::yForValue (automation::Parameter::Volume, 12.0f, band)
           == doctest::Approx ((float) band.getY()));
    CHECK (autolane::yForValue (automation::Parameter::Volume,
                                -std::numeric_limits<float>::infinity(), band)
           == doctest::Approx ((float) band.getBottom()));

    // Pan axis: linear L (-1) .. C (0) .. R (+1).
    for (const float pan : { -1.0f, -0.35f, 0.0f, 0.4f, 1.0f })
    {
        const auto y = autolane::yForValue (automation::Parameter::Pan, pan, band);
        const auto back = autolane::valueForY (automation::Parameter::Pan, y, band);
        CHECK (back == doctest::Approx (pan).epsilon (0.001));
    }

    CHECK (autolane::valueForY (automation::Parameter::Pan, (float) band.getBottom(), band)
           == doctest::Approx (-1.0f));
    CHECK (autolane::valueForY (automation::Parameter::Pan, (float) band.getY(), band)
           == doctest::Approx (1.0f));

    // Point hit zone: 9 screen px around the marker, independent of the zoom.
    const std::vector<automation::Point> points {
        { 10.0, -6.0f, 0.0f }, { 50.0, -20.0f, 0.0f } };

    for (const auto& window : { windows[0], windows[1] })
    {
        const auto px = autolane::pointPixel (points[0], automation::Parameter::Volume, window,
                                              area, band);
        const juce::Point<int> exact ((int) std::lround (px.x), (int) std::lround (px.y));
        CHECK (autolane::pointIndexAt (points, automation::Parameter::Volume, exact, window,
                                       area, band) == 0);
        CHECK (autolane::pointIndexAt (points, automation::Parameter::Volume,
                                       exact + juce::Point<int> (7, 0), window, area, band) == 0);
        CHECK (autolane::pointIndexAt (points, automation::Parameter::Volume,
                                       exact + juce::Point<int> (14, 0), window, area, band) == -1);
    }

    // Equal distances pick the smaller index.
    const std::vector<automation::Point> duplicates {
        { 10.0, -6.0f, 0.0f }, { 10.0, -6.0f, 0.0f } };
    const auto px = autolane::pointPixel (duplicates[0], automation::Parameter::Volume,
                                          windows[0], area, band);
    CHECK (autolane::pointIndexAt (duplicates, automation::Parameter::Volume,
                                   { (int) std::lround (px.x), (int) std::lround (px.y) },
                                   windows[0], area, band) == 0);

    // Shape handle: chord midpoint at curve 0; hit radius 8 px; only for a selected
    // point with a right neighbour; curve != 0 moves the handle.
    const std::vector<automation::Point> segment {
        { 10.0, -6.0f, 0.0f }, { 30.0, 0.0f, 0.0f } };
    const auto handle = autocurve::shapeHandle (segment, automation::Parameter::Volume, 0);
    REQUIRE (handle.valid);
    CHECK (handle.timeSeconds == doctest::Approx (20.0));
    const auto handlePx = autolane::shapeHandlePixel (segment, automation::Parameter::Volume, 0,
                                                      windows[0], area, band);
    const juce::Point<int> handleInt ((int) std::lround (handlePx.x),
                                      (int) std::lround (handlePx.y));
    CHECK (autolane::shapeHandleHit (segment, automation::Parameter::Volume, 0, handleInt,
                                     windows[0], area, band));
    CHECK (autolane::shapeHandleHit (segment, automation::Parameter::Volume, 0,
                                     handleInt + juce::Point<int> (6, 0), windows[0], area, band));
    CHECK_FALSE (autolane::shapeHandleHit (segment, automation::Parameter::Volume, 0,
                                           handleInt + juce::Point<int> (12, 0), windows[0], area,
                                           band));
    CHECK_FALSE (autolane::shapeHandleHit (segment, automation::Parameter::Volume, 1, handleInt,
                                           windows[0], area, band));

    // Curve shape: the engine's `getBezierPoint` uses jlimit(-1,1,curve*2), so
    // curve 0.5 at the chord midpoint of 10..30 is x = 25 (not 20).
    const auto curved = autocurve::shapeHandleFor (automation::Parameter::Volume, 10.0, -6.0f,
                                                   30.0, 0.0f, 0.5f);
    REQUIRE (curved.valid);
    CHECK (curved.timeSeconds == doctest::Approx (25.0).epsilon (0.001));
    CHECK (curved.value > -6.0f);
    CHECK (curved.value < 0.0f);
    CHECK_FALSE (curved.timeSeconds == doctest::Approx (20.0));

    // Linear curve evaluation: flat before/after, midpoint average between points.
    CHECK (autocurve::valueAt (segment, automation::Parameter::Volume, 0.0, 0.0f)
           == doctest::Approx (-6.0f).epsilon (0.01));
    // The engine curve is linear in the CURVE value (fader position for volume), not
    // in dB — the midpoint value is the average fader position converted back.
    const auto midCurveValue = (automation::valueToCurveValue (automation::Parameter::Volume, -6.0f)
                                + automation::valueToCurveValue (automation::Parameter::Volume, 0.0f))
                               * 0.5f;
    const auto midDb = automation::curveValueToValue (automation::Parameter::Volume,
                                                      midCurveValue);
    CHECK (autocurve::valueAt (segment, automation::Parameter::Volume, 20.0, 0.0f)
           == doctest::Approx (midDb).epsilon (0.01));
    CHECK (autocurve::valueAt (segment, automation::Parameter::Volume, 40.0, 0.0f)
           == doctest::Approx (0.0f).epsilon (0.01));
    CHECK (autocurve::valueAt ({}, automation::Parameter::Volume, 20.0, -7.0f)
           == doctest::Approx (-7.0f));

    // M1: engine parity pins for every curve family (-12 dB -> 0 dB over 0..2 s at
    // t = 1.0): the control point uses curve * 2, the plateau ends the raw curve.
    const std::vector<automation::Point> rampBase { { 0.0, -12.0f, 0.0f },
                                                    { 2.0, 0.0f, 0.0f } };
    struct CurveExpectation { float curve; float midDb; double handleTime; float handleDb; };
    const CurveExpectation expectations[] = {
        {  0.25f,  -8.0725f, 1.25,  -6.6255f },
        { -0.25f,  -2.5358f, 0.75,  -3.7072f },
        {  0.50f, -10.6370f, 1.50,  -8.2616f },
        { -0.50f,  -0.7895f, 0.50,  -2.3936f },
        {  0.75f, -12.0000f, 1.75, -10.0436f },
        { -0.75f,   0.0000f, 0.25,  -1.1610f },
        {  1.00f, -12.0000f, 2.00, -12.0000f },
        { -1.00f,   0.0000f, 0.00,   0.0000f }
    };

    for (const auto& expected : expectations)
    {
        auto points = rampBase;
        points[0].curve = expected.curve;
        INFO ("curve " << expected.curve);
        CHECK (autocurve::valueAt (points, automation::Parameter::Volume, 1.0, -12.0f)
               == doctest::Approx (expected.midDb).epsilon (0.001));

        const auto handle = autocurve::shapeHandle (points, automation::Parameter::Volume, 0);
        REQUIRE (handle.valid);
        CHECK (handle.timeSeconds == doctest::Approx (expected.handleTime).epsilon (0.001));
        CHECK (std::abs (handle.value - expected.handleDb) <= 0.02f);
    }

    // M-8: equal-time points — the next index is the FIRST point with time >= t
    // (TimePosition `nextIndexAfter`), so the first duplicate wins at t == time.
    const std::vector<automation::Point> duplicatesAtFive {
        { 5.0, -12.0f, 0.0f }, { 5.0, 0.0f, 0.0f }, { 6.0, -6.0f, 0.0f } };
    CHECK (autocurve::valueAt (duplicatesAtFive, automation::Parameter::Volume, 5.0, 0.0f)
           == doctest::Approx (-12.0f).epsilon (0.01));
}

TEST_CASE ("automation snap: off/0.1/0.25/1 s from zero, Alt temporarily disables")
{
    using namespace rrs::autosnap;

    CHECK (stepSeconds (Grid::off) == 0.0);
    CHECK (stepSeconds (Grid::tenth) == doctest::Approx (0.1));
    CHECK (stepSeconds (Grid::quarter) == doctest::Approx (0.25));
    CHECK (stepSeconds (Grid::second) == doctest::Approx (1.0));

    CHECK (snapTime (0.37, Grid::off) == doctest::Approx (0.37));
    CHECK (snapTime (0.34, Grid::tenth) == doctest::Approx (0.3));
    CHECK (snapTime (0.36, Grid::tenth) == doctest::Approx (0.4));
    CHECK (snapTime (0.37, Grid::quarter) == doctest::Approx (0.25));
    CHECK (snapTime (0.38, Grid::quarter) == doctest::Approx (0.5));
    CHECK (snapTime (1.6, Grid::second) == doctest::Approx (2.0));
    CHECK (snapTime (0.99, Grid::second) == doctest::Approx (1.0));
    CHECK (snapTime (0.0, Grid::quarter) == doctest::Approx (0.0));

    // Grid is measured from 0 (not from the playhead) and never goes negative.
    CHECK (snapTime (-0.4, Grid::quarter) == doctest::Approx (0.0));
    CHECK (snapTime (2.62, Grid::quarter) == doctest::Approx (2.5));
    CHECK (snapTime (std::numeric_limits<double>::quiet_NaN(), Grid::second) == doctest::Approx (0.0));

    // Alt (bypass) leaves the raw time untouched; the setting itself is unchanged.
    CHECK (snapTime (0.37, Grid::quarter, true) == doctest::Approx (0.37));
    CHECK (stepSeconds (Grid::quarter) == doctest::Approx (0.25));

    // Persisted text: off / 0.1 / 0.25 / 1; garbage/missing falls back to off.
    for (const auto grid : { Grid::off, Grid::tenth, Grid::quarter, Grid::second })
        CHECK (gridFromSetting (juce::String (gridSettingName (grid))) == grid);

    CHECK (gridFromSetting ("") == Grid::off);
    CHECK (gridFromSetting ("2") == Grid::off);
    CHECK (gridFromSetting ("bogus") == Grid::off);
    CHECK (juce::String (settingKey) == "ui.automationSnap");
}

TEST_CASE ("automation lane model: point edits clamp, keep order and respect minGap")
{
    using namespace rrs;

    const auto volume = automation::Parameter::Volume;
    const auto pan = automation::Parameter::Pan;

    // addPoint: sanitized, clamped to the lane edit range, inserted in time order
    // (after equal times, like the engine).
    std::vector<automation::Point> points;
    auto added = autolane::addPoint (volume, points, 1.0, 12.0f, 10.0, 0.001);
    REQUIRE (added.added);
    CHECK (added.index == 0);
    CHECK (points[0].value == doctest::Approx (autolane::laneMaxVolumeDb));
    CHECK (points[0].curve == doctest::Approx (0.0f));

    added = autolane::addPoint (volume, points, 3.0, -999.0f, 10.0, 0.001);
    REQUIRE (added.added);
    CHECK (added.index == 1);
    CHECK (points[1].value == doctest::Approx (automation::minVolumeDb));

    added = autolane::addPoint (volume, points, 0.5, -6.0f, 10.0, 0.001);
    REQUIRE (added.added);
    CHECK (added.index == 0);
    CHECK (points[0].timeSeconds == doctest::Approx (0.5));

    // Existing point within minGap (including the exact same time): selected instead,
    // no duplicate added.
    const int countBeforeNear = (int) points.size();
    const auto exactDup = autolane::addPoint (volume, points, 1.0, -3.0f, 10.0, 0.0);
    CHECK_FALSE (exactDup.added);
    CHECK (exactDup.index == 1);
    CHECK ((int) points.size() == countBeforeNear);

    const auto near = autolane::addPoint (volume, points, 1.0005, -1.0f, 10.0, 0.002);
    CHECK_FALSE (near.added);
    CHECK ((int) points.size() == countBeforeNear);
    CHECK (near.index >= 0);
    CHECK (points[(size_t) near.index].timeSeconds >= 0.998);
    CHECK (points[(size_t) near.index].timeSeconds <= 1.002);

    // A time between neighbours is inserted in sorted order.
    added = autolane::addPoint (volume, points, 2.0, -3.0f, 10.0, 0.001);
    REQUIRE (added.added);
    CHECK (added.index == 2);
    CHECK (points[2].timeSeconds == doctest::Approx (2.0));

    // Time clamps to [0, maxTime].
    std::vector<automation::Point> clamped;
    auto clampedAdd = autolane::addPoint (pan, clamped, -5.0, 5.0f, 10.0, 0.001);
    REQUIRE (clampedAdd.added);
    CHECK (clamped[0].timeSeconds == doctest::Approx (0.0));
    CHECK (clamped[0].value == doctest::Approx (1.0f));
    clampedAdd = autolane::addPoint (pan, clamped, 99.0, -5.0f, 10.0, 0.001);
    REQUIRE (clampedAdd.added);
    CHECK (clamped[1].timeSeconds == doctest::Approx (10.0));
    CHECK (clamped[1].value == doctest::Approx (-1.0f));

    // movePoint: clamped between neighbours with minGap; order never changes; value
    // clamped; curve preserved.
    std::vector<automation::Point> ordered {
        { 0.0, -6.0f, 0.1f }, { 1.0, -9.0f, 0.2f }, { 2.0, -12.0f, -0.3f } };

    REQUIRE (autolane::movePoint (volume, ordered, 1, 3.0, -3.0f, 10.0, 0.01));
    CHECK (ordered[1].timeSeconds == doctest::Approx (1.99));   // next.time - minGap
    CHECK (ordered[1].value == doctest::Approx (-3.0f));
    CHECK (ordered[1].curve == doctest::Approx (0.2f));
    CHECK (ordered[0].timeSeconds <= ordered[1].timeSeconds);
    CHECK (ordered[1].timeSeconds <= ordered[2].timeSeconds);

    REQUIRE (autolane::movePoint (volume, ordered, 0, -5.0, 99.0f, 10.0, 0.01));
    CHECK (ordered[0].timeSeconds == doctest::Approx (0.0));
    CHECK (ordered[0].value == doctest::Approx (autolane::laneMaxVolumeDb));

    REQUIRE (autolane::movePoint (volume, ordered, 2, 50.0, -100.0f, 10.0, 0.01));
    CHECK (ordered[2].timeSeconds == doctest::Approx (10.0));
    CHECK (ordered[2].value == doctest::Approx (automation::minVolumeDb));

    // Neighbours closer than two gaps: time stays, only the value changes.
    std::vector<automation::Point> tight { { 0.0, -6.0f, 0.0f }, { 0.002, -6.0f, 0.0f } };
    REQUIRE (autolane::movePoint (volume, tight, 0, 0.001, -2.0f, 10.0, 0.01));
    CHECK (tight[0].timeSeconds == doctest::Approx (0.0));
    CHECK (tight[0].value == doctest::Approx (-2.0f));

    CHECK_FALSE (autolane::movePoint (volume, tight, 7, 1.0, 0.0f, 10.0, 0.001));
    CHECK_FALSE (autolane::movePoint (volume, tight, -1, 1.0, 0.0f, 10.0, 0.001));

    // curve: clamped to -1..+1; equal value is a no-op.
    REQUIRE (autolane::setPointCurve (tight, 0, 5.0f));
    CHECK (tight[0].curve == doctest::Approx (1.0f));
    REQUIRE (autolane::setPointCurve (tight, 0, -5.0f));
    CHECK (tight[0].curve == doctest::Approx (-1.0f));
    CHECK_FALSE (autolane::setPointCurve (tight, 0, -1.0f));
    CHECK_FALSE (autolane::setPointCurve (tight, 4, 0.0f));

    // delete / clear.
    REQUIRE (autolane::deletePoint (ordered, 1));
    REQUIRE (ordered.size() == 2);
    CHECK (ordered[0].timeSeconds == doctest::Approx (0.0));
    CHECK (ordered[1].timeSeconds == doctest::Approx (10.0));
    CHECK_FALSE (autolane::deletePoint (ordered, 5));
    autolane::clearPoints (ordered);
    CHECK (ordered.empty());

    // Curve shape drag: 50 px = 1.0, clamped, and the handle follows the pointer.
    const juce::Rectangle<int> band { 120, 34, 488, 38 };
    std::vector<automation::Point> segment {
        { 1.0, -12.0f, 0.0f }, { 2.0, 0.0f, 0.0f } };
    const auto draggedUp = autolane::curveForHandleDrag (volume, segment, 0, 0.0f, 25.0, band);
    const auto draggedDown = autolane::curveForHandleDrag (volume, segment, 0, 0.0f, -25.0, band);
    CHECK (std::abs (draggedUp) == doctest::Approx (0.5f).epsilon (0.05));
    CHECK (draggedUp == doctest::Approx (-draggedDown).epsilon (0.001));
    // The drag direction is chosen so the drawn handle follows the pointer: after a
    // drag UP from 0 the handle's screen y must be smaller (higher) than at curve 0,
    // and a huge drag clamps to -1..+1.
    const auto upCurve = autolane::curveForHandleDrag (volume, segment, 0, 0.0f, 10.0, band);
    CHECK (upCurve < 0.0f);
    const auto baseHandle = autocurve::shapeHandleFor (volume, segment[0].timeSeconds,
                                                       segment[0].value, segment[1].timeSeconds,
                                                       segment[1].value, 0.0f);
    const auto upHandle = autocurve::shapeHandleFor (volume, segment[0].timeSeconds,
                                                     segment[0].value, segment[1].timeSeconds,
                                                     segment[1].value, upCurve);
    REQUIRE (baseHandle.valid);
    REQUIRE (upHandle.valid);
    CHECK (autolane::yForValue (volume, upHandle.value, band)
           < autolane::yForValue (volume, baseHandle.value, band));

    const auto hugeUp = autolane::curveForHandleDrag (volume, segment, 0, 0.0f, 1000.0, band);
    const auto hugeDown = autolane::curveForHandleDrag (volume, segment, 0, 0.0f, -1000.0, band);
    CHECK (std::abs (hugeUp) == doctest::Approx (1.0f));
    CHECK (std::abs (hugeDown) == doctest::Approx (1.0f));
    CHECK (hugeUp == doctest::Approx (-hugeDown));
    CHECK (autolane::curveForHandleDrag (volume, segment, 1, 0.2f, 25.0, band)
           == doctest::Approx (0.2f));   // last point: no segment, no change

    // Readouts and app-setting keys.
    CHECK (autolane::formatPointTime (12.5) == "0:12.5");
    CHECK (autolane::formatPointTime (125.34) == "2:05.3");
    CHECK (autolane::formatVolumeValue (-6.2f) == "-6.2 dB");
    CHECK (autolane::formatVolumeValue (3.0f) == "+3.0 dB");
    CHECK (autolane::formatVolumeValue (-std::numeric_limits<float>::infinity()) == "-inf");
    CHECK (autolane::formatVolumeValue (-40.0f) == "-inf");
    CHECK (autolane::formatPanValue (-0.35f) == "L 35");
    CHECK (autolane::formatPanValue (0.0f) == "C");
    CHECK (autolane::formatPanValue (0.4f) == "R 40");
    CHECK (autolane::formatPanValue (1.0f) == "R 100");
    CHECK (autolane::pointReadout (volume, 12.5, -6.2f) == "0:12.5  -6.2 dB");
    CHECK (autolane::pointReadout (pan, 5.0, 0.4f) == "0:05.0  R 40");

    CHECK (juce::String (autolane::laneOpenSettingKey) == "ui.automationLaneOpen");
    CHECK (juce::String (autolane::masterLaneOpenSettingKey) == "ui.automationMasterLaneOpen");
    CHECK (juce::String (autolane::paramSettingKey) == "ui.automationParam");
    CHECK (juce::String (autolane::masterParamSettingKey) == "ui.automationMasterParam");

    // Lane state enablement model.
    autolane::LaneState state;
    state.parameterAvailable = true;
    state.busy = false;
    state.recording = false;
    state.writeActive = false;
    state.modeEditable = true;
    CHECK (autolane::laneControlsEnabled (state));
    CHECK (autolane::laneParameterEnabled (state));
    CHECK (autolane::laneModeEnabled (state));
    CHECK (autolane::laneSnapEnabled (state));
    CHECK (autolane::laneCurveEditable (state));

    state.recording = true;
    CHECK_FALSE (autolane::laneParameterEnabled (state));
    CHECK_FALSE (autolane::laneModeEnabled (state));
    CHECK_FALSE (autolane::laneCurveEditable (state));
    CHECK (autolane::laneSnapEnabled (state));     // snap + close stay available
    CHECK (autolane::laneCloseEnabled (state));

    state.recording = false;
    state.modeEditable = false;                    // pair lane: mode selector disabled
    CHECK_FALSE (autolane::laneModeEnabled (state));
    CHECK (autolane::laneParameterEnabled (state));

    state.writeActive = true;                      // any write pass: edits + param blocked
    CHECK_FALSE (autolane::laneCurveEditable (state));
    CHECK_FALSE (autolane::laneParameterEnabled (state));
    state.writeActive = false;
    state.modeEditable = true;

    state.busy = true;
    CHECK_FALSE (autolane::laneCloseEnabled (state));
    CHECK_FALSE (autolane::laneSnapEnabled (state));

    state.busy = false;
    state.parameterAvailable = false;              // orphan lane: only close works
    CHECK (autolane::laneCloseEnabled (state));
    CHECK_FALSE (autolane::laneControlsEnabled (state));
    CHECK_FALSE (autolane::laneCurveEditable (state));
    CHECK_FALSE (autolane::laneSnapEnabled (state));
}

// P2-1d UX fix (owner bug report): mouse value placement must be able to hit the
// displayed level (e.g. -5.0 dB): value grid (0.5 dB / Shift 0.1 dB) + a magnetic
// snap to the current/static level baseline; Alt bypasses both.
TEST_CASE ("automation lane: value placement snaps to grid and base-level magnet")
{
    using namespace rrs;

    const juce::Rectangle<int> band { 120, 34, 488, 38 };
    const auto volume = autolane::ValueAxis::volume;
    const auto pan = autolane::ValueAxis::pan;
    const auto norm = autolane::ValueAxis::normalized;

    CHECK (autolane::valueSnapStep (volume, false) == doctest::Approx (0.5f));
    CHECK (autolane::valueSnapStep (volume, true) == doctest::Approx (0.1f));
    CHECK (autolane::valueSnapStep (pan, false) == doctest::Approx (0.05f));
    CHECK (autolane::valueSnapStep (pan, true) == doctest::Approx (0.01f));
    CHECK (autolane::valueSnapStep (norm, false) == doctest::Approx (0.01f));
    CHECK (autolane::valueSnapStep (norm, true) == doctest::Approx (0.001f));

    // Volume: grid 0.5 dB rounds -4.8 to -5.0 and clamps the lane range.
    CHECK (autolane::snapValueToGrid (volume, -4.8f, false) == doctest::Approx (-5.0f));
    CHECK (autolane::snapValueToGrid (volume, -4.73f, true) == doctest::Approx (-4.7f));
    CHECK (autolane::snapValueToGrid (volume, 99.0f, false)
           == doctest::Approx (autolane::laneMaxVolumeDb));
    CHECK (autolane::snapValueToGrid (volume, -999.0f, false)
           == doctest::Approx (automation::minVolumeDb));

    // Base magnet: one pixel off the baseline (pixel resolution ~1.2 dB) still
    // lands exactly on the displayed -5.0 dB; far away keeps the grid value.
    const float baseDb = -5.0f;
    const auto baseY = autolane::yForValue (volume, baseDb, band);
    const auto onePxOffRaw = autolane::valueForY (volume, baseY + 1.0f, band);
    CHECK (std::abs (onePxOffRaw - baseDb) < 2.0f);
    CHECK (autolane::resolveLaneValue (volume, onePxOffRaw, baseDb, true, false, false, band)
           == doctest::Approx (baseDb));
    CHECK (autolane::resolveLaneValue (volume, -12.0f, baseDb, true, false, false, band)
           == doctest::Approx (-12.0f));
    // Grid alone also lands on integer/half dB values (-4.8 -> -5.0).
    CHECK (autolane::resolveLaneValue (volume, -4.8f, baseDb, false, false, false, band)
           == doctest::Approx (-5.0f));

    // Shift fine mode: 0.1 dB grid and NO magnet (so -4.8 stays free next to base).
    CHECK (autolane::resolveLaneValue (volume, -4.8f, baseDb, true, false, true, band)
           == doctest::Approx (-4.8f));
    CHECK (autolane::resolveLaneValue (volume, onePxOffRaw, baseDb, true, false, true, band)
           == doctest::Approx (std::round (onePxOffRaw * 10.0f) / 10.0f).epsilon (0.001));

    // Alt bypasses both the grid and the magnet (raw value only clamped).
    CHECK (autolane::resolveLaneValue (volume, -4.83f, baseDb, true, true, false, band)
           == doctest::Approx (-4.83f));
    CHECK (autolane::resolveLaneValue (volume, 50.0f, baseDb, true, true, false, band)
           == doctest::Approx (autolane::laneMaxVolumeDb));

    // Pan: 0.05 grid, magnet to 0.20, fine 0.01; normalized 0.01 / 0.001.
    const float basePan = 0.2f;
    const auto panBaseY = autolane::yForValue (pan, basePan, band);
    const auto panOnePxOff = autolane::valueForY (pan, panBaseY + 1.0f, band);
    CHECK (autolane::resolveLaneValue (pan, panOnePxOff, basePan, true, false, false, band)
           == doctest::Approx (basePan));
    CHECK (autolane::resolveLaneValue (pan, 0.42f, basePan, true, false, false, band)
           == doctest::Approx (0.4f));
    CHECK (autolane::resolveLaneValue (pan, 0.423f, basePan, false, false, true, band)
           == doctest::Approx (0.42f).epsilon (0.001));

    const float baseNorm = 0.37f;
    CHECK (autolane::resolveLaneValue (norm, 0.374f, baseNorm, true, false, false, band)
           == doctest::Approx (0.37f));
    CHECK (autolane::resolveLaneValue (norm, 0.9f, baseNorm, true, false, false, band)
           == doctest::Approx (0.9f));
    CHECK (autolane::resolveLaneValue (norm, 0.1234f, baseNorm, false, false, true, band)
           == doctest::Approx (0.123f).epsilon (0.0005f));
    CHECK (autolane::resolveLaneValue (norm, 2.0f, baseNorm, false, false, false, band)
           == doctest::Approx (1.0f));

    // The empty-lane baseline draws at the base y inside the band and formats via
    // the existing readout helpers.
    CHECK (baseY > (float) band.getY());
    CHECK (baseY < (float) band.getBottom());
    CHECK (autolane::formatPointValue (automation::Parameter::Volume, baseDb) == "-5.0 dB");
}

// P2-1d UX fix (owner bug: the Bézier handle hovered but could not be grabbed):
// the shared curve-band hit-test must return the selected handle when the mouse
// is on it, and a point always wins over the handle.
TEST_CASE ("automation lane: curve band hit-test returns the selected Bézier handle")
{
    using namespace rrs;

    const juce::Rectangle<int> area { 0, 0, 800, 400 };
    const juce::Rectangle<int> lane { 8, 20, 784, 64 };
    const auto band = autolane::curveBandFor (lane);
    const auto window = timeline_view::fromLength (100.0);
    const auto axis = autolane::ValueAxis::volume;

    const std::vector<automation::Point> points {
        { 10.0, -6.0f, 0.0f }, { 30.0, 0.0f, 0.0f } };

    const auto handlePx = autolane::shapeHandlePixel (points, axis, 0, window, area, band);
    const juce::Point<int> handleMouse ((int) std::lround (handlePx.x),
                                        (int) std::lround (handlePx.y));
    const auto pointPx = autolane::pointPixel (points[0], axis, window, area, band);
    const juce::Point<int> pointMouse ((int) std::lround (pointPx.x),
                                       (int) std::lround (pointPx.y));

    // Selected point 0 (has a right neighbour) -> handle hit, no point hit.
    auto hit = autolane::hitTestCurveBand (points, axis, 0, handleMouse, window, area, band);
    CHECK (hit.pointIndex == -1);
    CHECK (hit.shapeHandle == 0);

    // Point hit has priority over the handle.
    hit = autolane::hitTestCurveBand (points, axis, 0, pointMouse, window, area, band);
    CHECK (hit.pointIndex == 0);
    CHECK (hit.shapeHandle == -1);

    // Nothing selected -> no handle hit (only a selected point owns its handle).
    hit = autolane::hitTestCurveBand (points, axis, -1, handleMouse, window, area, band);
    CHECK (hit.pointIndex == -1);
    CHECK (hit.shapeHandle == -1);

    // The last point has no right neighbour -> no handle.
    hit = autolane::hitTestCurveBand (points, axis, 1, handleMouse, window, area, band);
    CHECK (hit.pointIndex == -1);
    CHECK (hit.shapeHandle == -1);

    // Far from both -> empty band.
    hit = autolane::hitTestCurveBand (points, axis, 0, { (int) band.getX() + 2,
                                                         (int) band.getY() + 2 },
                                      window, area, band);
    CHECK (hit.pointIndex == -1);
    CHECK (hit.shapeHandle == -1);

    // A bent segment moves the handle; the hit-test follows the engine position.
    auto bent = points;
    bent[0].curve = 0.4f;
    const auto bentHandlePx = autolane::shapeHandlePixel (bent, axis, 0, window, area, band);
    const juce::Point<int> bentMouse ((int) std::lround (bentHandlePx.x),
                                      (int) std::lround (bentHandlePx.y));
    hit = autolane::hitTestCurveBand (bent, axis, 0, bentMouse, window, area, band);
    CHECK (hit.pointIndex == -1);
    CHECK (hit.shapeHandle == 0);

    // Drag math still moves `curve` within -1..+1 (fine drag = 0.1 dB grid nearby
    // does not affect curve shape).
    const auto dragged = autolane::curveForHandleDrag (axis, points, 0, 0.0f, 10.0, band);
    CHECK (dragged < 0.0f);
    CHECK (std::abs (dragged) <= 1.0f);

    // M-review: pure mouse-down decision with the selection BEFORE the click —
    // handle hit -> dragHandle (the bug was clearing the selection first), point
    // wins over the handle, nothing selected / empty band -> clearSelection.
    {
        auto decision = autolane::decideCurveBandMouseDown (points, axis, 0, handleMouse,
                                                            window, area, band);
        CHECK (decision.action == autolane::CurveBandMouseDownAction::dragHandle);
        CHECK (decision.pointIndex == 0);

        decision = autolane::decideCurveBandMouseDown (points, axis, 0, pointMouse, window,
                                                       area, band);
        CHECK (decision.action == autolane::CurveBandMouseDownAction::dragPoint);
        CHECK (decision.pointIndex == 0);

        decision = autolane::decideCurveBandMouseDown (points, axis, -1, handleMouse, window,
                                                       area, band);
        CHECK (decision.action == autolane::CurveBandMouseDownAction::clearSelection);

        decision = autolane::decideCurveBandMouseDown (points, axis, 0,
                                                       { (int) band.getX() + 2,
                                                         (int) band.getY() + 2 },
                                                       window, area, band);
        CHECK (decision.action == autolane::CurveBandMouseDownAction::clearSelection);
    }

    // Hover-readout tooltip stays inside the band even when the text is wider.
    {
        const auto normal = autolane::tooltipRectInBand (band, { band.getCentreX(),
                                                                 band.getCentreY() }, 120);
        CHECK (normal.getX() >= band.getX() + 2);
        CHECK (normal.getRight() <= band.getRight() - 2);
        CHECK (normal.getY() >= band.getY() + 2);
        CHECK (normal.getBottom() <= band.getBottom() - 2);

        const auto wide = autolane::tooltipRectInBand (band, { band.getCentreX(),
                                                               band.getCentreY() },
                                                       band.getWidth() + 100);
        CHECK (wide.getWidth() == juce::jmax (1, band.getWidth() - 4));
        CHECK (wide.getX() == band.getX() + 2);
        CHECK (wide.getRight() <= band.getRight() - 2);
    }
}

// P2-2d: plugin-parameter lane model — persist codec, normalized axis, lane target
// converter, fallback and master-plugin mode rules (all pure).
TEST_CASE ("automation lane model: plugin target clamp 0..1, persist round-trip, converter to AutomationCurveTarget")
{
    using namespace rrs;
    using namespace rrs::autolane;

    // --- persisted target strings (§2.6) --------------------------------------------
    {
        pluginparam::PersistedTarget builtin;
        builtin.builtin = true;
        builtin.typeId = "reverb";
        builtin.occurrence = 0;
        builtin.paramId = "wet level";

        const auto builtinStr = pluginparam::formatPersistedPluginTarget (builtin);
        CHECK (builtinStr == "builtin:reverb:0:wet%20level");

        const auto parsedBuiltin = pluginparam::parsePersistedPluginTarget (builtinStr);
        REQUIRE (parsedBuiltin.has_value());
        CHECK (parsedBuiltin->builtin);
        CHECK (parsedBuiltin->typeId == "reverb");
        CHECK (parsedBuiltin->occurrence == 0);
        CHECK (parsedBuiltin->paramId == "wet level");

        pluginparam::PersistedTarget external;
        external.builtin = false;
        external.vendor = "RAW Radio";
        external.name = "RRS Test Auto Gain";
        external.occurrence = 1;
        external.paramId = "gain";

        const auto externalStr = pluginparam::formatPersistedPluginTarget (external);
        CHECK (externalStr == "external:RAW%20Radio:RRS%20Test%20Auto%20Gain:1:gain");

        const auto parsedExternal = pluginparam::parsePersistedPluginTarget (externalStr);
        REQUIRE (parsedExternal.has_value());
        CHECK_FALSE (parsedExternal->builtin);
        CHECK (parsedExternal->vendor == "RAW Radio");
        CHECK (parsedExternal->name == "RRS Test Auto Gain");
        CHECK (parsedExternal->occurrence == 1);
        CHECK (parsedExternal->paramId == "gain");

        // Empty vendor/name components are allowed; `%` itself is encoded.
        const auto emptyVendor = pluginparam::parsePersistedPluginTarget (
            "external::Name%25:0:gain");
        REQUIRE (emptyVendor.has_value());
        CHECK (emptyVendor->vendor.isEmpty());
        CHECK (emptyVendor->name == "Name%");
        CHECK (emptyVendor->occurrence == 0);
        CHECK (emptyVendor->paramId == "gain");

        CHECK (pluginparam::percentEncodeComponent ("a-b_c.d 1%")
               == "a-b_c.d%201%25");
        const auto decoded = pluginparam::percentDecodeComponent ("a-b_c.d%201%25");
        REQUIRE (decoded.has_value());
        CHECK (*decoded == "a-b_c.d 1%");

        // Strict percent decoder: invalid UTF-8 (%FF) and NUL (%00) -> nullopt.
        CHECK_FALSE (pluginparam::percentDecodeComponent ("%FF").has_value());
        CHECK_FALSE (pluginparam::percentDecodeComponent ("a%00b").has_value());
        CHECK_FALSE (pluginparam::percentDecodeComponent ("%E0%A4").has_value());
        CHECK_FALSE (pluginparam::parsePersistedPluginTarget ("builtin:%FF:0:wet").has_value());
        CHECK_FALSE (pluginparam::parsePersistedPluginTarget ("external:a:b:0:g%00").has_value());

        // Strict parser: garbage / wrong shape -> nullopt (target absent).
        for (const char* bad : { "", "builtin", "builtin:reverb:0", "builtin::0:wet",
                                 "builtin:reverb:-1:wet", "builtin:reverb:x:wet",
                                 "builtin:reverb:0:", "external:V:N:0",
                                 "external:V:N:x:gain", "weird:a:0:b",
                                 "builtin:reverb%ZZ:0:wet", "builtin:reverb:0:wet:x" })
        {
            INFO (bad);
            CHECK_FALSE (pluginparam::parsePersistedPluginTarget (bad).has_value());
        }

        // Target <-> persisted helpers.
        pluginparam::Target target;
        target.builtin = false;
        target.vendor = "RAW Radio";
        target.name = "RRS Test Auto Gain";
        target.pluginIndex = 2;
        target.paramID = "gain";

        const auto persisted = pluginparam::persistedTargetFor (target, 0);
        CHECK (persisted.occurrence == 2);   // external ordinal == pluginIndex
        CHECK (pluginparam::formatPersistedPluginTarget (persisted)
               == "external:RAW%20Radio:RRS%20Test%20Auto%20Gain:2:gain");

        // P2-2d m4: `fillTargetFromPersisted` copies only the identity — the
        // persisted occurrence is NOT a chain index (pluginIndex stays -1).
        pluginparam::Target roundTrip;
        pluginparam::fillTargetFromPersisted (*parsedBuiltin, roundTrip);
        CHECK (roundTrip.builtin);
        CHECK (roundTrip.typeId == "reverb");
        CHECK (roundTrip.pluginIndex == -1);
        CHECK (roundTrip.paramID == "wet level");
        CHECK (roundTrip.clipIndex == -1);

        pluginparam::PersistedTarget occurrenceTwo;
        occurrenceTwo.builtin = true;
        occurrenceTwo.typeId = "reverb";
        occurrenceTwo.occurrence = 2;
        occurrenceTwo.paramId = "wet level";
        const auto parsedOccurrenceTwo = pluginparam::parsePersistedPluginTarget (
            pluginparam::formatPersistedPluginTarget (occurrenceTwo));
        REQUIRE (parsedOccurrenceTwo.has_value());
        CHECK (parsedOccurrenceTwo->occurrence == 2);

        pluginparam::Target occurrenceTarget;
        occurrenceTarget.pluginIndex = 7;
        pluginparam::fillTargetFromPersisted (*parsedOccurrenceTwo, occurrenceTarget);
        CHECK (occurrenceTarget.pluginIndex == -1);
        CHECK (occurrenceTarget.builtin);
        CHECK (occurrenceTarget.typeId == "reverb");
        CHECK (occurrenceTarget.paramID == "wet level");
    }

    // --- curve-match helper + named tolerances (P2-2 review D1) ----------------------
{
    using namespace rrs::curvematch;
    struct P { double timeSeconds; float value; float curve; };
    const std::vector<P> base { { 0.0, 0.25f, 0.0f }, { 1.5, 0.75f, -0.25f } };

    CHECK (curvesMatch (base, base, CurveTolerance::apiNoOp));
    CHECK (curvesMatch (base, base, CurveTolerance::recipeNoOp));
    {
        auto shorter = base;
        shorter.pop_back();
        CHECK_FALSE (curvesMatch (base, shorter, CurveTolerance::apiNoOp));
        CHECK_FALSE (curvesMatch (base, shorter, CurveTolerance::recipeNoOp));
    }
    {
        auto near = base;
        near[0].value += 5.0e-5f;   // within recipe 1e-4, outside API 1e-6
        CHECK_FALSE (curvesMatch (base, near, CurveTolerance::apiNoOp));
        CHECK (curvesMatch (base, near, CurveTolerance::recipeNoOp));
    }
    {
        auto nearTime = base;
        nearTime[0].timeSeconds += 5.0e-10;   // within 1e-9 both
        CHECK (curvesMatch (base, nearTime, CurveTolerance::apiNoOp));
        auto farTime = base;
        farTime[0].timeSeconds += 2.0e-9;
        CHECK_FALSE (curvesMatch (base, farTime, CurveTolerance::apiNoOp));
        CHECK_FALSE (curvesMatch (base, farTime, CurveTolerance::recipeNoOp));
    }
    {
        auto nearCurve = base;
        nearCurve[1].curve += 5.0e-5f;
        CHECK_FALSE (curvesMatch (base, nearCurve, CurveTolerance::apiNoOp));
        CHECK (curvesMatch (base, nearCurve, CurveTolerance::recipeNoOp));
        auto farCurve = base;
        farCurve[1].curve += 2.0e-4f;
        CHECK_FALSE (curvesMatch (base, farCurve, CurveTolerance::recipeNoOp));
    }
    // Near-boundary values inside each policy are accepted.
    {
        auto edge = base;
        edge[0].value = base[0].value + 9.5e-7f;
        CHECK (curvesMatch (base, edge, CurveTolerance::apiNoOp));
        edge[0].value = base[0].value + 9.5e-5f;
        CHECK (curvesMatch (base, edge, CurveTolerance::recipeNoOp));
    }
    // Extremes (empty and very large times) and NaN's `> eps` behavior preserved.
    CHECK (curvesMatch (std::vector<P> {}, std::vector<P> {}, CurveTolerance::apiNoOp));
    {
        const std::vector<P> huge { { 1.0e12, 0.0f, 1.0f }, { 1.0e12 + 1.0, 1.0f, -1.0f } };
        CHECK (curvesMatch (huge, huge, CurveTolerance::recipeNoOp));
        auto hugeShift = huge;
        hugeShift[1].timeSeconds += 1.0e-12;
        CHECK (curvesMatch (huge, hugeShift, CurveTolerance::recipeNoOp));
    }
    {
        auto nanCurve = base;
        nanCurve[0].value = std::numeric_limits<float>::quiet_NaN();
        CHECK (curvesMatch (base, nanCurve, CurveTolerance::apiNoOp));   // NaN > eps is false
        CHECK (curvesMatch (base, nanCurve, CurveTolerance::recipeNoOp));
    }
}

// --- identity helper: case-insensitive default, strict recipe mode (D3) ----------
{
    using namespace rrs::pluginparam;
    Target a;
    a.builtin = false; a.vendor = "  RAW Radio "; a.name = " RRS Gain ";
    Target b;
    b.builtin = false; b.vendor = "raw radio"; b.name = "rrs gain";
    CHECK (sameIdentity (a, b));
    CHECK_FALSE (sameIdentity (a, b, /*caseSensitive*/ true));
    b.vendor = "  RAW Radio "; b.name = " RRS Gain ";
    CHECK (sameIdentity (a, b, true));

    Target builtinA;
    builtinA.builtin = true; builtinA.typeId = " Reverb ";
    Target builtinB;
    builtinB.builtin = true; builtinB.typeId = "reverb";
    CHECK (sameIdentity (builtinA, builtinB));
    CHECK_FALSE (sameIdentity (builtinA, builtinB, true));

    Target mixed;
    mixed.builtin = true;
    mixed.vendor = "RAW Radio";
    mixed.name = "RRS Gain";
    CHECK_FALSE (sameIdentity (a, mixed));
}

// --- quantiseNormalised / readoutQuantum (D9) ------------------------------------
{
    using namespace rrs::pluginparam;
    static_assert (readoutQuantum == 1.0e-4);
    CHECK (quantiseNormalised (0.0f) == 0);
    CHECK (quantiseNormalised (1.0f) == 10000);
    CHECK (quantiseNormalised (0.37f) == 3700);
    CHECK (quantiseNormalised (0.5f) == 5000);
    CHECK (quantiseNormalised (0.00004f) == 0);
    CHECK (quantiseNormalised (0.00006f) == 1);
    CHECK (quantiseNormalised (0.00014f) == 1);
    CHECK (quantiseNormalised (0.00016f) == 2);
    CHECK (quantiseNormalised (0.99994f) == 9999);
    CHECK (quantiseNormalised (0.99996f) == 10000);
    CHECK (quantiseNormalised (0.5f + 0.000001f) == quantiseNormalised (0.5f));
}

// --- epsilon + fallback readout ---------------------------------------------------
    CHECK (pluginparam::valuesClose (0.5f, 0.5f));
    CHECK (pluginparam::valuesClose (0.5f, 0.5f + 1.0e-8f));
    CHECK_FALSE (pluginparam::valuesClose (0.5f, 0.5001f));
    CHECK_FALSE (pluginparam::valuesClose (std::numeric_limits<float>::quiet_NaN(), 0.0f));
    // m6: infinities are never close — even to themselves / a finite value.
    CHECK_FALSE (pluginparam::valuesClose (std::numeric_limits<float>::infinity(), 1.0f));
    CHECK_FALSE (pluginparam::valuesClose (std::numeric_limits<float>::infinity(),
                                           std::numeric_limits<float>::infinity()));
    CHECK_FALSE (pluginparam::valuesClose (-std::numeric_limits<float>::infinity(),
                                           -std::numeric_limits<float>::infinity()));
    CHECK (pluginparam::formatNormalizedFallback (0.37f) == "0.37");
    CHECK (pluginparam::formatNormalizedFallback (-1.0f) == "0.00");
    CHECK (pluginparam::formatNormalizedFallback (5.0f) == "1.00");
    CHECK (pluginparam::formatNormalizedFallback (0.0f) == "0.00");
    CHECK (pluginparam::formatNormalizedFallback (1.0f) == "1.00");

    // --- normalized axis 0..1 (linear, no fader law / pan labels) --------------------
    CHECK (isNormalisedAxis (ValueAxis::normalized));
    CHECK_FALSE (isNormalisedAxis (ValueAxis::volume));

    CHECK (valueToAxisPosition (ValueAxis::normalized, 0.0f) == doctest::Approx (0.0f));
    CHECK (valueToAxisPosition (ValueAxis::normalized, 0.25f) == doctest::Approx (0.25f));
    CHECK (valueToAxisPosition (ValueAxis::normalized, 1.0f) == doctest::Approx (1.0f));
    CHECK (valueToAxisPosition (ValueAxis::normalized, -3.0f) == doctest::Approx (0.0f));
    CHECK (valueToAxisPosition (ValueAxis::normalized, 3.0f) == doctest::Approx (1.0f));

    const juce::Rectangle<int> band { 112, 0, 400, 38 };

    for (const float v : { 0.0f, 0.1f, 0.25f, 0.5f, 0.73f, 1.0f })
    {
        const auto y = yForValue (ValueAxis::normalized, v, band);
        CHECK (y == doctest::Approx ((float) band.getBottom() - v * (float) band.getHeight()));
        CHECK (valueForY (ValueAxis::normalized, y, band) == doctest::Approx (v).epsilon (0.001));
    }

    CHECK (valueForY (ValueAxis::normalized, (float) band.getY(), band)
           == doctest::Approx (1.0f));
    CHECK (valueForY (ValueAxis::normalized, (float) band.getBottom(), band)
           == doctest::Approx (0.0f));
    CHECK (valueForY (ValueAxis::normalized, (float) band.getY() - 100.0f, band)
           == doctest::Approx (1.0f));
    CHECK (valueForY (ValueAxis::normalized, (float) band.getBottom() + 100.0f, band)
           == doctest::Approx (0.0f));

    // Edit clamp: normalized 0..1 (NaN -> 0).
    CHECK (clampEditValue (ValueAxis::normalized, -0.5f) == doctest::Approx (0.0f));
    CHECK (clampEditValue (ValueAxis::normalized, 1.5f) == doctest::Approx (1.0f));
    CHECK (clampEditValue (ValueAxis::normalized,
                           std::numeric_limits<float>::quiet_NaN ())
           == doctest::Approx (0.0f));
    CHECK (clampEditValue (ValueAxis::normalized, 0.42f) == doctest::Approx (0.42f));

    // Add / move / curve shape on the normalized axis.
    std::vector<automation::Point> points;
    auto added = addPoint (ValueAxis::normalized, points, 1.0, 1.7f, 10.0, 0.001);
    REQUIRE (added.added);
    CHECK (points[0].value == doctest::Approx (1.0f));

    added = addPoint (ValueAxis::normalized, points, 3.0, -0.8f, 10.0, 0.001);
    REQUIRE (added.added);
    CHECK (points[1].value == doctest::Approx (0.0f));

    REQUIRE (movePoint (ValueAxis::normalized, points, 0, 2.0, 0.25f, 10.0, 0.001));
    CHECK (points[0].timeSeconds == doctest::Approx (2.0));
    CHECK (points[0].value == doctest::Approx (0.25f));

    // Moving past the neighbour clamps to neighbour.time - minGap.
    REQUIRE (movePoint (ValueAxis::normalized, points, 0, 9.0, 5.0f, 10.0, 0.001));
    CHECK (points[0].timeSeconds == doctest::Approx (3.0 - 0.001));
    CHECK (points[0].value == doctest::Approx (1.0f));

    // Shape handle + curve evaluation in the normalized domain (linear midpoint).
    const auto handle = shapeHandleForAxis (ValueAxis::normalized, 0.0, 0.2f, 2.0, 0.8f, 0.0f);
    REQUIRE (handle.valid);
    CHECK (handle.timeSeconds == doctest::Approx (1.0));
    CHECK (handle.value == doctest::Approx (0.5f).epsilon (0.0001));

    const std::vector<automation::Point> linear { { 0.0, 0.2f, 0.0f },
                                                  { 2.0, 0.8f, 0.0f } };
    CHECK (valueAtAxis (linear, ValueAxis::normalized, 0.0, 0.0f)
           == doctest::Approx (0.2f).epsilon (0.001));
    CHECK (valueAtAxis (linear, ValueAxis::normalized, 1.0, 0.0f)
           == doctest::Approx (0.5f).epsilon (0.001));
    CHECK (valueAtAxis (linear, ValueAxis::normalized, 2.0, 0.0f)
           == doctest::Approx (0.8f).epsilon (0.001));
    CHECK (valueAtAxis (linear, ValueAxis::normalized, 5.0, 0.0f)
           == doctest::Approx (0.8f).epsilon (0.001));
    CHECK (valueAtAxis ({}, ValueAxis::normalized, 1.0, 0.37f)
           == doctest::Approx (0.37f));

    // --- settings, fallback, lane state -> CurveTarget --------------------------------
    CHECK (juce::String (laneOpenSettingKey) == "ui.automationLaneOpen");
    CHECK (juce::String (fxTargetSettingKey) == "ui.automationFxTarget");
    CHECK (juce::String (masterFxTargetSettingKey) == "ui.automationMasterFxTarget");

    CHECK (juce::String (paramSettingValue (LaneParam::volume)) == "vol");
    CHECK (juce::String (paramSettingValue (LaneParam::pan)) == "pan");
    CHECK (juce::String (paramSettingValue (LaneParam::fx)) == "fx");
    CHECK (laneParamFromSetting ("vol") == LaneParam::volume);
    CHECK (laneParamFromSetting ("pan") == LaneParam::pan);
    CHECK (laneParamFromSetting ("fx") == LaneParam::fx);
    CHECK (laneParamFromSetting ("bogus") == LaneParam::volume);
    CHECK (laneParamFromSetting ("") == LaneParam::volume);

    // Fallback: fx without a resolved target is effectively Vol (raw keys untouched).
    CHECK (effectiveLaneParam (LaneParam::fx, true) == LaneParam::fx);
    CHECK (effectiveLaneParam (LaneParam::fx, false) == LaneParam::volume);
    CHECK (effectiveLaneParam (LaneParam::pan, false) == LaneParam::pan);
    CHECK (effectiveLaneParam (LaneParam::volume, true) == LaneParam::volume);

    CHECK (laneSupportsPluginParameter (false, false));
    CHECK (laneSupportsPluginParameter (true, false));
    CHECK_FALSE (laneSupportsPluginParameter (false, true));

    pluginparam::Target pluginTarget;
    pluginTarget.master = false;
    pluginTarget.trackIndex = 2;
    pluginTarget.builtin = true;
    pluginTarget.typeId = "reverb";
    pluginTarget.pluginIndex = 0;
    pluginTarget.paramID = "wet level";

    LaneState trackFx;
    trackFx.trackIndex = 2;
    trackFx.fxActive = true;
    trackFx.pluginTarget = pluginTarget;
    const auto target = curveTargetForLane (trackFx);
    CHECK (target.kind == automation::CurveTargetKind::plugin);
    CHECK (target.plugin.builtin);
    CHECK (target.plugin.typeId == "reverb");
    CHECK (target.plugin.paramID == "wet level");
    CHECK (target.index == -1);
    CHECK (laneValueAxis (trackFx) == ValueAxis::normalized);
    CHECK (laneModeEnabled (trackFx));

    LaneState trackVol;
    trackVol.trackIndex = 1;
    trackVol.parameter = automation::Parameter::Pan;
    const auto volTarget = curveTargetForLane (trackVol);
    CHECK (volTarget.kind == automation::CurveTargetKind::track);
    CHECK (volTarget.index == 1);
    CHECK (volTarget.parameter == automation::Parameter::Pan);
    CHECK (laneValueAxis (trackVol) == ValueAxis::pan);

    LaneState masterFx;
    masterFx.isMaster = true;
    masterFx.fxActive = true;
    masterFx.modeEditable = true;
    masterFx.pluginTarget = pluginTarget;
    masterFx.pluginTarget.master = true;
    const auto masterTarget = curveTargetForLane (masterFx);
    CHECK (masterTarget.kind == automation::CurveTargetKind::plugin);
    CHECK (masterTarget.plugin.master);
    CHECK (isMasterPluginLane (masterFx));
    CHECK_FALSE (laneModeEnabled (masterFx));          // master-plugin: always disabled
    CHECK (laneModeTipKey (masterFx) == TextKey::Auto_MasterPluginNoWrite);
    CHECK (laneModeTipKey (trackFx) == TextKey::Auto_ModeTip);
    CHECK (laneCurveEditable (masterFx));              // points are still editable

    LaneState pairLane;
    pairLane.isPair = true;
    pairLane.groupIndex = 3;
    const auto pairTarget = curveTargetForLane (pairLane);
    CHECK (pairTarget.kind == automation::CurveTargetKind::pair);
    CHECK (pairTarget.index == 3);
    CHECK_FALSE (laneSupportsPluginParameter (pairLane.isMaster, pairLane.isPair));

    // Picker labels: duplicate display names get ` (k)` (1-based, ASCII).
    const auto labels = disambiguatePluginLabels ({ "Reverb", "Vendor / Comp", "Reverb",
                                                    "Other" });
    REQUIRE (labels.size() == 4);
    CHECK (labels[0] == "Reverb (1)");
    CHECK (labels[1] == "Vendor / Comp");
    CHECK (labels[2] == "Reverb (2)");
    CHECK (labels[3] == "Other");

    // P2-2d m2: FX label two-pass resolution — both plugin orders (target plugin
    // before and after the duplicate-name plugin), and same-plugin params never
    // count as a duplicate across plugins.
    {
        autolane::FxLabelPlugin targetPlugin;
        targetPlugin.pluginLabel = "Reverb";
        targetPlugin.isTarget = true;
        targetPlugin.parameters = { { "mix", "Mix" }, { "decay", "Decay" } };

        autolane::FxLabelPlugin otherPlugin;
        otherPlugin.pluginLabel = "Vendor / Comp";
        otherPlugin.parameters = { { "threshold", "Decay" }, { "ratio", "Ratio" } };

        // Target BEFORE the duplicate plugin.
        {
            juce::String name;
            bool dup = false;
            const auto label = fxPluginParamLabel ({ targetPlugin, otherPlugin }, "decay", &name,
                                                   &dup);
            CHECK (name == "Decay");
            CHECK (dup);
            CHECK (label == "Reverb - Decay");
        }

        // Target AFTER the duplicate plugin.
        {
            auto afterOther = otherPlugin;
            afterOther.isTarget = true;
            auto beforeTarget = targetPlugin;
            beforeTarget.isTarget = false;

            juce::String name;
            bool dup = false;
            const auto label = fxPluginParamLabel ({ beforeTarget, afterOther }, "threshold",
                                                   &name, &dup);
            CHECK (name == "Decay");
            CHECK (dup);
            CHECK (label == "Vendor / Comp - Decay");
        }

        // Same plugin exposing two params with the same display name is NOT a
        // cross-plugin duplicate.
        {
            autolane::FxLabelPlugin selfDup;
            selfDup.pluginLabel = "Reverb";
            selfDup.isTarget = true;
            selfDup.parameters = { { "decay", "Decay" }, { "decay2", "Decay" } };

            juce::String name;
            bool dup = false;
            const auto label = fxPluginParamLabel ({ selfDup }, "decay", &name, &dup);
            CHECK (name == "Decay");
            CHECK_FALSE (dup);
            CHECK (label == "Decay");
        }

        // Unique name -> plain parameter name; empty display name falls back to paramID.
        {
            juce::String name;
            bool dup = true;
            const auto label = fxPluginParamLabel ({ targetPlugin, otherPlugin }, "mix", &name,
                                                   &dup);
            CHECK (name == "Mix");
            CHECK_FALSE (dup);
            CHECK (label == "Mix");
        }

        autolane::FxLabelPlugin emptyName;
        emptyName.pluginLabel = "Reverb";
        emptyName.isTarget = true;
        emptyName.parameters = { { "wet", "" } };
        CHECK (fxPluginParamLabel ({ emptyName }, "wet") == "wet");
    }

    // Scene/region change invalidates the lane cache (P2-2d follow-up).
    CHECK_FALSE (sceneChangeInvalidatesLaneCache (2, 2));
    CHECK (sceneChangeInvalidatesLaneCache (2, 3));
    CHECK (sceneChangeInvalidatesLaneCache (0, 3));
}

// P2-1d: all `Auto_*` keys of UX_AUTOMATION §5.1 are in the catalog; RU fits the
// lane slots (chips, combos, badges, tooltips).
TEST_CASE ("ui text: automation lane strings fit their slots (P2-1d)")
{
    using namespace rrs;

    CHECK (uiText (TextKey::Auto_ParamFx, UiLanguage::En) == "FX");
    CHECK (uiText (TextKey::Auto_ParamFx, UiLanguage::Ru) == "FX");
    CHECK (uiText (TextKey::Auto_FxChipTip, UiLanguage::En)
           == "Choose a plugin parameter to automate");
    CHECK (uiText (TextKey::Auto_FxPickerTitle, UiLanguage::En) == "Automation parameter");
    CHECK (uiText (TextKey::Auto_FxPickerEmpty, UiLanguage::En)
           == "No automatable plugin parameters.");
    CHECK (uiText (TextKey::Auto_FxRowAutoTip, UiLanguage::En)
           == "Show the automation lane for this parameter");
    CHECK (uiText (TextKey::Auto_FxRowWriteTip, UiLanguage::En)
           == "Recording automation for this parameter");
    CHECK (uiText (TextKey::Auto_MasterPluginNoWrite, UiLanguage::En)
           == "Master plugin: no write-on-move");
    CHECK (uiText (TextKey::Auto_FxViewEditor, UiLanguage::En) == "Editor");
    CHECK (uiText (TextKey::Auto_FxViewAutomation, UiLanguage::En) == "Automation");
    CHECK (uiText (TextKey::Auto_FxParamsEmpty, UiLanguage::En) == "No automatable parameters.");

    CHECK (uiText (TextKey::Auto_Badge, UiLanguage::En) == "AUTO");
    CHECK (uiText (TextKey::Auto_Badge, UiLanguage::Ru) == "АВТО");
    CHECK (uiText (TextKey::Auto_BadgeWrite, UiLanguage::Ru) == "ЗАП");
    CHECK (uiText (TextKey::Auto_ParamMasterVolume, UiLanguage::En) == "Master Vol");
    CHECK (uiText (TextKey::Auto_PointReadout, UiLanguage::En) == "{time}  {value}");
    CHECK (uiText (TextKey::Auto_PointReadout, UiLanguage::Ru) == "{time}  {value}");
    CHECK (uiText (TextKey::Auto_BadgeTip, UiLanguage::En).contains ("{mode}"));
    CHECK (uiText (TextKey::Auto_ModeStatus, UiLanguage::Ru).contains ("{mode}"));
    CHECK (uiText (TextKey::Auto_OrphanIgnored, UiLanguage::Ru).contains ("{n}"));

    // Placeholder substitution produces the documented statuses.
    {
        const ScopedUiLanguage en (UiLanguage::En);
        CHECK (tr (TextKey::Auto_ModeStatus, { { "mode", "Touch" } })
               == "Automation mode: Touch");
        CHECK (tr (TextKey::Auto_PointReadout,
                   { { "time", "0:12.5" }, { "value", "-6.2 dB" } })
               == "0:12.5  -6.2 dB");
        CHECK (tr (TextKey::Auto_OrphanIgnored, { { "n", "2" } })
               == "Ignored automation curves for missing parameters: 2.");
    }

    const ScopedUiLanguage ru (UiLanguage::Ru);

    // Badge slot 24..34 px at uiSemiBold(8); lane label <= 112 px at uiSemiBold(10).
    CHECK (textWidth (brand::uiSemiBold (8.0f), tr (TextKey::Auto_Badge)) + 8 <= 34);
    CHECK (textWidth (brand::uiSemiBold (8.0f), tr (TextKey::Auto_BadgeWrite)) + 8 <= 34);
    CHECK (containsCyrillic (tr (TextKey::Auto_Badge)));
    CHECK (containsCyrillic (tr (TextKey::Auto_WriteFailed)));

    const auto laneLabelFont = brand::uiSemiBold (10.0f);
    CHECK (textWidth (laneLabelFont, tr (TextKey::Auto_Badge) + " TRK 99") <= 112);
    CHECK (textWidth (laneLabelFont, tr (TextKey::Auto_Badge) + " "
                                          + tr (TextKey::Mixer_Master)) <= 112);
    CHECK (textWidth (laneLabelFont, tr (TextKey::Auto_Badge) + " "
                                          + tr (TextKey::Auto_CaptionPair)) <= 112);
    CHECK (textWidth (laneLabelFont, tr (TextKey::Auto_BadgeWrite) + " TRK 99") <= 112);

    // Parameter chips: text + 16 px within the lane budgets (track <= 84, pair <= 88,
    // master <= 116) at uiMedium(11).
    const auto chipFont = brand::uiMedium (11.0f);
    const auto chipFits = [&] (TextKey key, int budget)
    {
        INFO ("chip " << tr (key).toStdString());
        return textWidth (chipFont, tr (key)) + 16 <= budget;
    };
    CHECK (chipFits (TextKey::Auto_ParamVolume, 84));
    CHECK (chipFits (TextKey::Auto_ParamPan, 84));
    CHECK (chipFits (TextKey::Auto_ParamPairVolume, 88));
    CHECK (chipFits (TextKey::Auto_ParamPairPan, 88));
    CHECK (chipFits (TextKey::Auto_ParamMasterVolume, 116));
    CHECK (chipFits (TextKey::Auto_ParamMasterPan, 116));

    // Combo slots 84 px minus the 8 px chevron area (~64 px content) at uiRegular(11).
    const auto comboFont = brand::uiRegular (11.0f);

    for (const auto key : { TextKey::Auto_ModeRead, TextKey::Auto_ModeTouch,
                            TextKey::Auto_ModeLatch, TextKey::Auto_ModeWrite })
    {
        INFO ("mode " << tr (key).toStdString());
        CHECK (textWidth (comboFont, tr (key)) <= 64);
        CHECK (containsCyrillic (tr (key)));
    }

    for (const auto key : { TextKey::Auto_SnapOff, TextKey::Auto_Snap01,
                            TextKey::Auto_Snap025, TextKey::Auto_Snap1 })
    {
        INFO ("snap " << tr (key).toStdString());
        CHECK (textWidth (comboFont, tr (key)) <= 64);
    }

    // Tooltips <= 360 px at uiRegular(12); the lane hint <= 720 px (two lines).
    const auto tipFont = brand::uiRegular (12.0f);

    for (const auto key : { TextKey::Auto_BadgeTip, TextKey::Auto_ModeTip, TextKey::Auto_SnapTip,
                            TextKey::Auto_OrphanIgnored, TextKey::Auto_EmptyLane,
                            TextKey::Auto_RecordingLock, TextKey::Auto_NotPlayingHint,
                            TextKey::Auto_OrphanLane, TextKey::Auto_WriteFailed,
                            TextKey::Auto_PassRecorded })
    {
        INFO ("tip " << tr (key).toStdString());
        CHECK (textWidth (tipFont, tr (key)) <= 360);
    }

    CHECK (textWidth (tipFont, tr (TextKey::Auto_LaneHint)) <= 720);
    CHECK (textWidth (tipFont, tr (TextKey::Auto_LaneCloseTip)) <= 360);
    CHECK (textWidth (tipFont, tr (TextKey::Auto_ShapeHandleTip)) <= 360);

    // P2-2d budgets (§5.3): FX chip <= 48 px; view chips <= 84 / <= 100 px at
    // uiMedium(11); picker/empty texts <= 264 px; new tooltips <= 360 px.
    const auto fxMedium = brand::uiMedium (11.0f);
    CHECK (textWidth (fxMedium, tr (TextKey::Auto_ParamFx)) + 16 + 10 <= 48);
    CHECK (textWidth (fxMedium, tr (TextKey::Auto_FxViewEditor)) + 16 <= 84);
    CHECK (textWidth (fxMedium, tr (TextKey::Auto_FxViewAutomation)) + 16 <= 100);

    CHECK (textWidth (brand::uiSemiBold (10.0f), tr (TextKey::Auto_FxPickerTitle)) <= 264);
    CHECK (textWidth (brand::uiRegular (11.0f), tr (TextKey::Auto_FxPickerEmpty)) <= 264);
    CHECK (textWidth (brand::uiRegular (11.0f), tr (TextKey::Auto_FxParamsEmpty)) <= 264);

    for (const auto key : { TextKey::Auto_FxChipTip, TextKey::Auto_FxRowAutoTip,
                            TextKey::Auto_FxRowWriteTip, TextKey::Auto_MasterPluginNoWrite })
    {
        INFO ("fx tip " << tr (key).toStdString());
        CHECK (textWidth (tipFont, tr (key)) <= 360);
        CHECK (containsCyrillic (tr (key)));
    }
}


// P2-1d (M2) / P2-2d: the AUTO badge respects the B/FX minimum widths on narrow
// strips; P2-2d raises the usable badge minimum to 24 px and hides it only on
// strips narrower than 54 px (24 + 2 + 12 + 2 + 14 = 54).
TEST_CASE ("mixer layout: AUTO badge keeps B and FX minimums on narrow strips (P2-1d)")
{
    using namespace rrs::mixer_layout;

    CHECK (autoBadgeMinWidth == 24);
    CHECK (autoBadgeMinStripWidth == 54);

    // P2-2d: one pass end never double-toasts `Auto_PassRecorded` within 300 ms.
    CHECK (shouldReportPassRecorded (0, 1000));
    CHECK_FALSE (shouldReportPassRecorded (1000, 1000));
    CHECK_FALSE (shouldReportPassRecorded (1000, 1100));
    CHECK_FALSE (shouldReportPassRecorded (1000, 1299));
    CHECK (shouldReportPassRecorded (1000, 1300));

    for (const int width : { 38, 46, 50 })
    {
        const juce::Rectangle<int> row { 0, 0, width, fxRowHeight };
        const auto layout = layoutTrackFxRow (row);
        INFO ("fxRow width " << width << " auto " << layout.autoWidth << " bypass "
                             << layout.bypassWidth << " fx " << layout.fxWidth);

        // B >= 12 px and FX >= 14 px allocated (visible/hit rects are reduced 1 px).
        CHECK (layout.bypassWidth >= bypassMinWidth);
        CHECK (layout.fxWidth >= fxMinWidth);
        CHECK (layout.bypass.getWidth() == layout.bypassWidth - 2);
        CHECK (layout.fx.getWidth() == layout.fxWidth - 2);

        // Strips narrower than 54 px never show the badge (no 16-23 px half-badges).
        CHECK (layout.autoWidth == 0);
        CHECK (layout.autoBadge.isEmpty());

        // Click zones = drawn rects: inside the row and never overlapping.
        CHECK (layout.fx.getX() >= row.getX());
        CHECK (layout.bypass.getRight() <= row.getRight());
        CHECK (layout.fx.getRight() <= layout.bypass.getX());
        CHECK (layout.bypassWidth + fxRowGap + layout.fxWidth == width);
    }

    // 54 px (24 + 2 + 12 + 2 + 14): badge visible with B/FX minimums intact.
    struct Expectation { int width; int autoWidth; int bypassWidth; int fxWidth; };
    for (const auto& expected : { Expectation { 54, 24, 12, 14 },
                                  Expectation { 60, 24, 12, 20 },
                                  Expectation { 61, 24, 12, 21 },
                                  Expectation { 70, 24, 14, 28 },
                                  Expectation { 100, 33, 18, 45 } })
    {
        const int width = expected.width;
        const juce::Rectangle<int> row { 0, 0, width, fxRowHeight };
        const auto layout = layoutTrackFxRow (row);
        INFO ("fxRow width " << width << " auto " << layout.autoWidth << " bypass "
                             << layout.bypassWidth << " fx " << layout.fxWidth);

        CHECK (layout.autoWidth == expected.autoWidth);
        CHECK (layout.bypassWidth == expected.bypassWidth);
        CHECK (layout.fxWidth == expected.fxWidth);
        CHECK (layout.autoWidth >= autoBadgeMinWidth);
        CHECK (layout.bypassWidth >= bypassMinWidth);
        CHECK (layout.fxWidth >= fxMinWidth);
        CHECK (layout.autoBadge.getWidth() == layout.autoWidth - 2);
        CHECK (layout.bypass.getWidth() == layout.bypassWidth - 2);
        CHECK (layout.fx.getWidth() == layout.fxWidth - 2);
        CHECK (layout.autoBadge.getRight() <= layout.fx.getX());
        CHECK (layout.fx.getRight() <= layout.bypass.getX());
        CHECK (layout.bypass.getRight() <= row.getRight());
        CHECK (layout.autoWidth + fxRowGap + layout.bypassWidth + fxRowGap
                   + layout.fxWidth
               == width);
    }
}

//==============================================================================
// P4-3a (FR-AB-1..3): reference A/B model — read-only reference discovery and
// metadata, attenuation-only loudness matching, deltas, report snapshot and
// ASCII formatters. Scratch directories only; no engine/audio device.
namespace
{
    bool writeAbTestWav (const juce::File& file, double sampleRate = 48000.0,
                         int numChannels = 2, int numSamples = 512)
    {
        if (! file.getParentDirectory().createDirectory())
            return false;

        juce::AudioBuffer<float> buffer (numChannels, numSamples);

        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, 0.25f * std::sin (0.05f * (float) i + (float) ch));

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);

        auto writer = wav.createWriterFor (stream,
                                           juce::AudioFormatWriterOptions {}
                                               .withSampleRate (sampleRate)
                                               .withNumChannels (numChannels)
                                               .withBitsPerSample (24));

        return writer != nullptr && writer->writeFromAudioSampleBuffer (buffer, 0, numSamples);
    }

    struct AbScratchDirectory
    {
        juce::File directory;

        AbScratchDirectory()
            : directory (juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("raw-radio-ab-" + juce::Uuid().toString()))
        {
            directory.createDirectory();
        }

        ~AbScratchDirectory() { directory.deleteRecursively(); }
    };

    /** Canonical 44-byte PCM WAV header with a zero-length data chunk: the
        header is well-formed (sampleRate 48000, 2 channels) but holds no
        samples — the reference probe must reject it. */
    bool writeZeroLengthWav (const juce::File& file)
    {
        juce::FileOutputStream out (file);

        if (out.failedToOpen())
            return false;

        out.write ("RIFF", 4);
        out.writeInt (36);
        out.write ("WAVE", 4);
        out.write ("fmt ", 4);
        out.writeInt (16);
        out.writeShort (1);
        out.writeShort (2);
        out.writeInt (48000);
        out.writeInt (48000 * 2 * 2);
        out.writeShort (4);
        out.writeShort (16);
        out.write ("data", 4);
        out.writeInt (0);
        out.flush();
        return ! out.getStatus().failed();
    }

    struct AbFileFingerprint
    {
        juce::String path;
        juce::int64 size = 0;
        juce::int64 modifiedMs = 0;
        juce::String md5;

        bool operator== (const AbFileFingerprint& other) const
        {
            return path == other.path && size == other.size
                   && modifiedMs == other.modifiedMs && md5 == other.md5;
        }
    };

    std::vector<AbFileFingerprint> fingerprintTree (const juce::File& root)
    {
        std::vector<AbFileFingerprint> result;
        juce::Array<juce::File> files;
        root.findChildFiles (files, juce::File::findFiles, true);
        files.sort();

        for (const auto& file : files)
            result.push_back ({ file.getFullPathName(), file.getSize(),
                                file.getLastModificationTime().toMilliseconds(),
                                juce::MD5 (file).toHexString() });

        return result;
    }
}

TEST_CASE ("A/B reference discovery: master preferred, mix fallback, order, read-only (FR-AB-1)")
{
    using namespace rrs::ab_reference;

    // Source spelling/parse pinned (report `reference.source`).
    CHECK (abSourceToString (AbSource::projectMaster) == "project-master");
    CHECK (abSourceToString (AbSource::projectMix) == "project-mix");
    CHECK (abSourceToString (AbSource::userFile) == "user");
    CHECK (abSourceFromString ("project-master") == AbSource::projectMaster);
    CHECK (abSourceFromString ("project-mix") == AbSource::projectMix);
    CHECK (abSourceFromString ("user") == AbSource::userFile);
    CHECK_FALSE (abSourceFromString ("project-master ").has_value());
    CHECK_FALSE (abSourceFromString ("").has_value());

    AbScratchDirectory scratch;
    REQUIRE (scratch.directory.isDirectory());

    // Missing/empty project: File{} + a reason, out source untouched.
    {
        AbSource source = AbSource::userFile;
        juce::String error;
        const auto missing = findDefaultAbReference (scratch.directory.getChildFile ("missing"),
                                                     &source, &error);
        CHECK (missing == juce::File {});
        CHECK (source == AbSource::userFile);
        CHECK (error.isNotEmpty());

        const auto masterDir = scratch.directory.getChildFile ("master");
        const auto mixDir = scratch.directory.getChildFile ("mix");
        REQUIRE (masterDir.createDirectory());
        REQUIRE (mixDir.createDirectory());

        error.clear();
        const auto none = findDefaultAbReference (scratch.directory, &source, &error);
        CHECK (none == juce::File {});
        CHECK (error.isNotEmpty());

        // Mix-only project: falls back to mix/.
        const auto mixFile = mixDir.getChildFile ("show-mix.wav");
        REQUIRE (writeAbTestWav (mixFile));

        error.clear();
        source = AbSource::userFile;
        const auto fromMix = findDefaultAbReference (scratch.directory, &source, &error);
        CHECK (fromMix == mixFile);
        CHECK (source == AbSource::projectMix);
        CHECK (error.isEmpty());

        // master/ holds only a non-WAV, a hidden WAV and a .part temp: ignored,
        // still falls back to mix/.
        REQUIRE (masterDir.getChildFile ("notes.txt").replaceWithText ("x"));
        const auto hidden = masterDir.getChildFile (".hidden.wav");
        const auto partTemp = masterDir.getChildFile ("take.part-1234.wav");
        REQUIRE (writeAbTestWav (hidden));
        REQUIRE (writeAbTestWav (partTemp));
        CHECK (hidden.setLastModificationTime (juce::Time (juce::int64 (1700001000) * 1000)));
        CHECK (partTemp.setLastModificationTime (juce::Time (juce::int64 (1700001001) * 1000)));

        source = AbSource::userFile;
        const auto stillMix = findDefaultAbReference (scratch.directory, &source, &error);
        CHECK (stillMix == mixFile);
        CHECK (source == AbSource::projectMix);

        // master/ wins over a newer mix/ file once a readable master exists.
        const auto masterA = masterDir.getChildFile ("a.wav");
        const auto masterB = masterDir.getChildFile ("b.WAV");   // case-insensitive ext
        REQUIRE (writeAbTestWav (masterA));
        REQUIRE (writeAbTestWav (masterB));
        CHECK (masterA.setLastModificationTime (juce::Time (juce::int64 (1700000000) * 1000)));
        CHECK (masterB.setLastModificationTime (juce::Time (juce::int64 (1700000100) * 1000)));

        const auto newestMaster = findDefaultAbReference (scratch.directory, &source, &error);
        CHECK (newestMaster == masterB);
        CHECK (source == AbSource::projectMaster);
        CHECK (error.isEmpty());

        // A newer corrupt .wav is skipped (validator opens the header).
        const auto corrupt = masterDir.getChildFile ("z-corrupt.wav");
        REQUIRE (corrupt.replaceWithText ("this is not a RIFF/WAVE file"));
        CHECK (corrupt.setLastModificationTime (juce::Time (juce::int64 (1700009999) * 1000)));
        const auto afterCorrupt = findDefaultAbReference (scratch.directory, &source, &error);
        CHECK (afterCorrupt == masterB);
        CHECK (source == AbSource::projectMaster);

        // An empty file and a well-formed zero-length WAV are skipped too.
        const auto emptyFile = masterDir.getChildFile ("z-empty.wav");
        REQUIRE (emptyFile.replaceWithText (""));
        CHECK (emptyFile.setLastModificationTime (juce::Time (juce::int64 (1700010000) * 1000)));
        const auto zeroLengthWav = masterDir.getChildFile ("z-zero.wav");
        REQUIRE (writeZeroLengthWav (zeroLengthWav));
        CHECK (zeroLengthWav.setLastModificationTime (juce::Time (juce::int64 (1700010001) * 1000)));
        const auto afterZero = findDefaultAbReference (scratch.directory, &source, &error);
        CHECK (afterZero == masterB);
        CHECK (source == AbSource::projectMaster);

        // The zero-length header is also rejected by the read-only info loader.
        juce::String zeroError;
        const auto zeroInfo = readAbReferenceInfo (zeroLengthWav, AbSource::userFile,
                                                   &zeroError);
        CHECK_FALSE (zeroInfo.isValid());
        CHECK (zeroInfo.error.isNotEmpty());
        CHECK (zeroError == zeroInfo.error);

        // Equal mtime: lexicographically smallest name wins (a.wav < b.WAV).
        CHECK (masterB.setLastModificationTime (juce::Time (juce::int64 (1700000000) * 1000)));
        // The hidden and .part files share/surpass this time but stay ignored.
        const auto tieBreak = findDefaultAbReference (scratch.directory, &source, &error);
        CHECK (tieBreak == masterA);
        CHECK (source == AbSource::projectMaster);

        // Everything is read-only: no content/size/mtime change, no new files.
        const auto before = fingerprintTree (scratch.directory);
        const auto fileCountBefore = before.size();

        const auto again = findDefaultAbReference (scratch.directory, &source, &error);
        REQUIRE (again.existsAsFile());
        juce::String infoError;
        const auto info = loadAbReference (again, source, &infoError);
        REQUIRE (info.isValid());
        CHECK (infoError.isEmpty());

        const auto after = fingerprintTree (scratch.directory);
        CHECK (after == before);
        CHECK (after.size() == fileCountBefore);
    }
}

TEST_CASE ("A/B loudness matching: attenuation-only gain, deltas, invalid edges (FR-AB-3)")
{
    using namespace rrs::ab_reference;

    // Attenuation-only: the louder side is brought down, never boosted.
    CHECK (abMatchedGainDb (-12.0, -14.0) == doctest::Approx (-2.0));
    CHECK (abMatchedGainDb (-16.0, -13.0) == doctest::Approx (-3.0));
    CHECK (abMatchedGainDb (-13.5, -13.5) == 0.0);
    CHECK_FALSE (std::signbit (abMatchedGainDb (-13.5, -13.5)));

    for (const double mixLufs : { -30.0, -14.5, -13.6, -10.0, -3.0 })
        for (const double refLufs : { -30.0, -14.5, -13.6, -10.0, -3.0 })
            CHECK (abMatchedGainDb (mixLufs, refLufs) <= 0.0);

    // Non-finite inputs / overflowed delta: no matching applied.
    CHECK (abMatchedGainDb (std::numeric_limits<double>::quiet_NaN(), -13.5) == 0.0);
    CHECK (abMatchedGainDb (-13.5, std::numeric_limits<double>::quiet_NaN()) == 0.0);
    CHECK (abMatchedGainDb (std::numeric_limits<double>::infinity(), -13.5) == 0.0);
    CHECK (abMatchedGainDb (-13.5, -std::numeric_limits<double>::infinity()) == 0.0);
    CHECK (abMatchedGainDb (1.0e308, -1.0e308) == 0.0);

    const auto measured = [] (bool valid, double lufs, double tp)
    {
        AbMeasurements m;
        m.valid = valid;
        m.integratedLufs = lufs;
        m.truePeakDb = tp;
        return m;
    };

    const AbEvaluationRange region { 12.5, 45.25, "Chorus" };

    // Mix quieter than the reference by 0.4 LU, TP 0.7 dB hotter (FR-AB-3).
    const auto quieter = computeAbComparison (measured (true, -14.0, -1.2),
                                              measured (true, -13.6, -1.9), region);
    REQUIRE (quieter.valid);
    CHECK (quieter.deltaLufs == doctest::Approx (-0.4));
    CHECK (quieter.deltaTruePeakDb == doctest::Approx (0.7));
    CHECK (quieter.matchedGainDb == doctest::Approx (-0.4));
    CHECK (quieter.matchedGainDb <= 0.0);
    CHECK (quieter.evaluated.startSeconds == doctest::Approx (12.5));
    CHECK (quieter.evaluated.endSeconds == doctest::Approx (45.25));
    CHECK (quieter.evaluated.label == "Chorus");
    CHECK (quieter.mixMeasured.valid);
    CHECK (quieter.mixMeasured.integratedLufs == doctest::Approx (-14.0));
    CHECK (quieter.referenceMeasured.valid);
    CHECK (quieter.referenceMeasured.integratedLufs == doctest::Approx (-13.6));

    // Mix louder: delta positive, the mix is attenuated (gain still <= 0).
    const auto louder = computeAbComparison (measured (true, -12.5, -1.0),
                                             measured (true, -14.5, -2.0), region);
    REQUIRE (louder.valid);
    CHECK (louder.deltaLufs == doctest::Approx (2.0));
    CHECK (louder.deltaTruePeakDb == doctest::Approx (1.0));
    CHECK (louder.matchedGainDb == doctest::Approx (-2.0));

    // Equal loudness: zero delta and zero matched gain (not -0.0).
    const auto equal = computeAbComparison (measured (true, -13.6, -1.9),
                                            measured (true, -13.6, -1.9), region);
    REQUIRE (equal.valid);
    CHECK (equal.deltaLufs == 0.0);
    CHECK (equal.deltaTruePeakDb == 0.0);
    CHECK (equal.matchedGainDb == 0.0);
    CHECK_FALSE (std::signbit (equal.matchedGainDb));

    // Invalid measurements: comparison invalid, deltas/gain 0, inputs retained.
    const struct { AbMeasurements mix; AbMeasurements ref; const char* name; } invalidCases[] = {
        { measured (false, -14.0, -1.2), measured (true, -13.6, -1.9), "mix invalid" },
        { measured (true, -14.0, -1.2), measured (false, -13.6, -1.9), "ref invalid" },
        { measured (true, -std::numeric_limits<double>::infinity(), -1.2),
          measured (true, -13.6, -1.9), "mix silence -inf LUFS" },
        { measured (true, -14.0, -1.2),
          measured (true, -std::numeric_limits<double>::infinity(), -1.9),
          "ref silence -inf LUFS" },
        { measured (true, std::numeric_limits<double>::quiet_NaN(), -1.2),
          measured (true, -13.6, -1.9), "mix NaN LUFS" },
        { measured (true, -14.0, std::numeric_limits<double>::quiet_NaN()),
          measured (true, -13.6, -1.9), "mix NaN TP" },
        { measured (true, -14.0, -1.2),
          measured (true, -13.6, std::numeric_limits<double>::infinity()),
          "ref inf TP" }
    };

    for (const auto& testCase : invalidCases)
    {
        INFO (testCase.name);
        const auto result = computeAbComparison (testCase.mix, testCase.ref, region);
        CHECK_FALSE (result.valid);
        CHECK (result.deltaLufs == 0.0);
        CHECK (result.deltaTruePeakDb == 0.0);
        CHECK (result.matchedGainDb == 0.0);
        CHECK (result.evaluated.label == "Chorus");
        CHECK (result.evaluated.startSeconds == doctest::Approx (12.5));
        CHECK (result.mixMeasured.valid == testCase.mix.valid);
        CHECK (result.referenceMeasured.valid == testCase.ref.valid);
    }

    // --- report snapshot -------------------------------------------------------
    AbReferenceInfo referenceInfo;
    referenceInfo.file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("ab-reference.wav");
    referenceInfo.source = AbSource::projectMaster;
    referenceInfo.modifiedUtc = "2026-12-01T10:20:30Z";
    referenceInfo.sampleRate = 48000.0;
    referenceInfo.channels = 2;
    referenceInfo.durationSeconds = 120.0;
    REQUIRE (referenceInfo.isValid());

    const auto snapshot = buildAbReportSnapshot (referenceInfo, quieter);
    REQUIRE (snapshot.valid);
    CHECK (snapshot.reference.measured.valid);
    CHECK (snapshot.reference.measured.integratedLufs == doctest::Approx (-13.6));
    CHECK (snapshot.reference.measured.truePeakDb == doctest::Approx (-1.9));
    CHECK (snapshot.evaluated.label == "Chorus");
    CHECK (snapshot.mixMeasured.integratedLufs == doctest::Approx (-14.0));
    CHECK (snapshot.deltaLufs == doctest::Approx (-0.4));
    CHECK (snapshot.deltaTruePeakDb == doctest::Approx (0.7));
    CHECK (snapshot.matchedGainDb == doctest::Approx (-0.4));

    auto prop = [] (const juce::var& value, const char* name)
    {
        return value.getProperty (juce::Identifier (name), {});
    };

    const auto reportVar = snapshot.toReportVar();
    REQUIRE (reportVar.getDynamicObject() != nullptr);

    const auto refVar = prop (reportVar, "reference");
    REQUIRE (refVar.getDynamicObject() != nullptr);
    CHECK (prop (refVar, "file").toString() == referenceInfo.file.getFullPathName());
    CHECK (prop (refVar, "source").toString() == "project-master");
    CHECK (prop (refVar, "modifiedUtc").toString() == "2026-12-01T10:20:30Z");
    const auto refMeasured = prop (refVar, "measured");
    CHECK ((double) prop (refMeasured, "integratedLufs") == doctest::Approx (-13.6));
    CHECK ((double) prop (refMeasured, "truePeakDb") == doctest::Approx (-1.9));
    CHECK (prop (refMeasured, "valid").isVoid());

    const auto evaluatedVar = prop (reportVar, "evaluated");
    CHECK ((double) prop (evaluatedVar, "start") == doctest::Approx (12.5));
    CHECK ((double) prop (evaluatedVar, "end") == doctest::Approx (45.25));
    CHECK (prop (evaluatedVar, "label").toString() == "Chorus");

    const auto mixVar = prop (reportVar, "mixMeasured");
    CHECK ((double) prop (mixVar, "integratedLufs") == doctest::Approx (-14.0));
    CHECK ((double) prop (mixVar, "truePeakDb") == doctest::Approx (-1.2));

    CHECK ((double) prop (reportVar, "deltaLufs") == doctest::Approx (-0.4));
    CHECK ((double) prop (reportVar, "deltaTruePeakDb") == doctest::Approx (0.7));
    CHECK ((double) prop (reportVar, "matchedGainDb") == doctest::Approx (-0.4));

    const auto reportJson = snapshot.toJsonString();
    CHECK (reportJson.isNotEmpty());
    const auto parsed = juce::JSON::parse (reportJson);
    REQUIRE (parsed.getDynamicObject() != nullptr);
    CHECK (prop (prop (parsed, "reference"), "source").toString() == "project-master");
    CHECK ((double) prop (parsed, "deltaLufs") == doctest::Approx (-0.4));

    // Invalid snapshot: void var, empty JSON.
    const AbReportSnapshot invalidSnapshot;
    CHECK (invalidSnapshot.toReportVar().isVoid());
    CHECK (invalidSnapshot.toJsonString().isEmpty());

    AbReferenceInfo brokenReference = referenceInfo;
    brokenReference.error = "open failed";
    const auto brokenSnapshot = buildAbReportSnapshot (brokenReference, quieter);
    CHECK_FALSE (brokenSnapshot.valid);
    CHECK (brokenSnapshot.toReportVar().isVoid());

    const auto invalidComparison = computeAbComparison (
        measured (true, -std::numeric_limits<double>::infinity(), -1.2),
        measured (true, -13.6, -1.9), region);
    const auto noComparisonSnapshot = buildAbReportSnapshot (referenceInfo,
                                                             invalidComparison);
    CHECK_FALSE (noComparisonSnapshot.valid);
    CHECK (noComparisonSnapshot.toJsonString().isEmpty());
}

TEST_CASE ("A/B reference info: read-only metadata and errors (FR-AB-1)")
{
    using namespace rrs::ab_reference;

    AbScratchDirectory scratch;
    REQUIRE (scratch.directory.isDirectory());

    const auto file = scratch.directory.getChildFile ("reference.wav");
    REQUIRE (writeAbTestWav (file, 48000.0, 2, 512));
    const juce::Time fixedTime (juce::int64 (1609459200000));   // 2021-01-01T00:00:00Z
    REQUIRE (file.setLastModificationTime (fixedTime));

    const auto sizeBefore = file.getSize();
    const auto mtimeBefore = file.getLastModificationTime().toMilliseconds();
    const auto md5Before = juce::MD5 (file).toHexString();

    juce::String error = "stale";
    const auto info = readAbReferenceInfo (file, AbSource::userFile, &error);
    REQUIRE (info.isValid());
    CHECK (info.error.isEmpty());
    CHECK (error.isEmpty());
    CHECK (info.file == file);
    CHECK (info.source == AbSource::userFile);
    CHECK (info.sampleRate == doctest::Approx (48000.0));
    CHECK (info.channels == 2);
    CHECK (info.durationSeconds == doctest::Approx (512.0 / 48000.0));
    CHECK (info.measured.valid == false);
    CHECK (info.modifiedUtc == "2021-01-01T00:00:00Z");

    // loadAbReference is the same read-only open (no copy, no modification).
    juce::String loadError = "stale";
    const auto loaded = loadAbReference (file, AbSource::projectMaster, &loadError);
    REQUIRE (loaded.isValid());
    CHECK (loadError.isEmpty());
    CHECK (loaded.source == AbSource::projectMaster);
    CHECK (loaded.sampleRate == doctest::Approx (48000.0));
    CHECK (loaded.channels == 2);
    CHECK (loaded.durationSeconds == doctest::Approx (info.durationSeconds));
    CHECK (loaded.modifiedUtc == info.modifiedUtc);

    CHECK (file.getSize() == sizeBefore);
    CHECK (file.getLastModificationTime().toMilliseconds() == mtimeBefore);
    CHECK (juce::MD5 (file).toHexString() == md5Before);
    CHECK (fingerprintTree (scratch.directory).size() == 1);

    // Missing file: invalid + error (returned and out parameter agree).
    juce::String missingError;
    const auto missingInfo = readAbReferenceInfo (scratch.directory.getChildFile ("missing.wav"),
                                                  AbSource::userFile, &missingError);
    CHECK_FALSE (missingInfo.isValid());
    CHECK (missingInfo.error.isNotEmpty());
    CHECK (missingError == missingInfo.error);

    // Not a WAV (plain text with a .wav name): invalid + error, file untouched.
    const auto textFile = scratch.directory.getChildFile ("not-audio.wav");
    REQUIRE (textFile.replaceWithText ("plain text, not RIFF/WAVE"));
    const auto textBefore = juce::MD5 (textFile).toHexString();
    juce::String textError;
    const auto textInfo = loadAbReference (textFile, AbSource::userFile, &textError);
    CHECK_FALSE (textInfo.isValid());
    CHECK (textInfo.error.isNotEmpty());
    CHECK (textError == textInfo.error);
    CHECK (juce::MD5 (textFile).toHexString() == textBefore);

    // Directory path: invalid + error.
    juce::String dirError;
    const auto dirInfo = readAbReferenceInfo (scratch.directory, AbSource::userFile, &dirError);
    CHECK_FALSE (dirInfo.isValid());
    CHECK (dirInfo.error.isNotEmpty());
    CHECK (dirError == dirInfo.error);

    // Default-constructed info is invalid.
    CHECK_FALSE (AbReferenceInfo {}.isValid());
}

TEST_CASE ("A/B formatting: deltas and matched gain are ASCII one-decimal (FR-AB-3)")
{
    using namespace rrs::ab_reference;

    CHECK (formatAbDeltaLufs (0.84) == "+0.8 LUFS");
    CHECK (formatAbDeltaLufs (-0.44) == "-0.4 LUFS");
    CHECK (formatAbDeltaLufs (2.0) == "+2.0 LUFS");
    CHECK (formatAbDeltaLufs (-2.0) == "-2.0 LUFS");
    CHECK (formatAbDeltaLufs (0.0) == "0.0 LUFS");
    CHECK (formatAbDeltaLufs (-0.0) == "0.0 LUFS");
    CHECK (formatAbDeltaLufs (0.04) == "0.0 LUFS");
    CHECK (formatAbDeltaLufs (-0.04) == "0.0 LUFS");
    CHECK (formatAbDeltaLufs (std::numeric_limits<double>::quiet_NaN()) == "-- LUFS");
    CHECK (formatAbDeltaLufs (std::numeric_limits<double>::infinity()) == "-- LUFS");
    CHECK (formatAbDeltaLufs (-std::numeric_limits<double>::infinity()) == "-- LUFS");
    CHECK (formatAbDeltaLufs (1.0e308) == "-- LUFS");
    CHECK (formatAbDeltaLufs (-1.0e308) == "-- LUFS");
    CHECK (formatAbDeltaLufs (std::numeric_limits<double>::max()) == "-- LUFS");
    CHECK (formatAbDeltaTruePeak (1.0e308) == "-- dBTP");
    CHECK (formatAbMatchedGain (1.0e308) == "-- dB");

    CHECK (formatAbDeltaTruePeak (1.24) == "+1.2 dBTP");
    CHECK (formatAbDeltaTruePeak (-0.34) == "-0.3 dBTP");
    CHECK (formatAbDeltaTruePeak (0.0) == "0.0 dBTP");
    CHECK (formatAbDeltaTruePeak (-0.0) == "0.0 dBTP");
    CHECK (formatAbDeltaTruePeak (std::numeric_limits<double>::quiet_NaN()) == "-- dBTP");

    CHECK (formatAbMatchedGain (-0.8) == "-0.8 dB");
    CHECK (formatAbMatchedGain (-2.0) == "-2.0 dB");
    CHECK (formatAbMatchedGain (0.0) == "0.0 dB");
    CHECK (formatAbMatchedGain (-0.0) == "0.0 dB");
    CHECK (formatAbMatchedGain (std::numeric_limits<double>::infinity()) == "-- dB");
    CHECK (formatAbMatchedGain (-std::numeric_limits<double>::infinity()) == "-- dB");

    const auto isAscii = [] (const juce::String& text)
    {
        for (const auto character : text)
            if ((juce::juce_wchar) character > 127)
                return false;

        return true;
    };

    CHECK (isAscii (formatAbDeltaLufs (-0.4)));
    CHECK (isAscii (formatAbDeltaTruePeak (0.7)));
    CHECK (isAscii (formatAbMatchedGain (-0.4)));
}

TEST_CASE ("A/B report snapshot: pretty/compact JSON and escaping round-trip (FR-AB-3)")
{
    using namespace rrs::ab_reference;

    AbReportSnapshot snapshot;
    snapshot.valid = true;
    snapshot.reference.file = juce::File ("/tmp/ref \"quoted\" \\ name.wav");
    snapshot.reference.source = AbSource::projectMaster;
    snapshot.reference.modifiedUtc = "2026-12-01T10:20:30Z";
    snapshot.reference.sampleRate = 48000.0;
    snapshot.reference.channels = 2;
    snapshot.reference.durationSeconds = 42.0;
    snapshot.reference.measured = { true, -13.6, -1.9 };

    // Cyrillic in NFD (U+0438 U+0306) + JSON metacharacters.
    const juce::String nfd = juce::String::charToString (0x0438)
                             + juce::String::charToString (0x0306);
    snapshot.evaluated.startSeconds = 1.25;
    snapshot.evaluated.endSeconds = 3.5;
    snapshot.evaluated.label = nfd + " \"track\" \\ 2";

    snapshot.mixMeasured = { true, -14.0, -1.2 };
    snapshot.deltaLufs = -0.4;
    snapshot.deltaTruePeakDb = 0.7;
    snapshot.matchedGainDb = -0.4;

    auto prop = [] (const juce::var& value, const char* name)
    {
        return value.getProperty (juce::Identifier (name), {});
    };

    const auto pretty = snapshot.toJsonString (true);
    const auto compact = snapshot.toJsonString (false);

    // JUCE's second JSON::toString argument is `allOnOneLine`: pretty = indented.
    CHECK (pretty.containsChar ('\n'));
    juce::StringArray prettyLines;
    prettyLines.addLines (pretty);
    CHECK (prettyLines.size() > 1);
    CHECK (pretty.length() > compact.length());
    CHECK_FALSE (compact.containsChar ('\n'));
    CHECK (snapshot.toJsonString().containsChar ('\n') == false);

    const auto parsedPretty = juce::JSON::parse (pretty);
    const auto parsedCompact = juce::JSON::parse (compact);
    REQUIRE (parsedPretty.getDynamicObject() != nullptr);
    REQUIRE (parsedCompact.getDynamicObject() != nullptr);

    for (const auto& parsed : { juce::var (parsedPretty), juce::var (parsedCompact) })
    {
        const auto refVar = prop (parsed, "reference");
        CHECK (prop (refVar, "file").toString() == snapshot.reference.file.getFullPathName());
        CHECK (prop (refVar, "source").toString() == "project-master");
        CHECK (prop (refVar, "modifiedUtc").toString() == "2026-12-01T10:20:30Z");
        CHECK ((double) prop (prop (refVar, "measured"), "integratedLufs")
               == doctest::Approx (-13.6));
        CHECK ((double) prop (prop (refVar, "measured"), "truePeakDb")
               == doctest::Approx (-1.9));

        const auto evaluatedVar = prop (parsed, "evaluated");
        CHECK ((double) prop (evaluatedVar, "start") == doctest::Approx (1.25));
        CHECK ((double) prop (evaluatedVar, "end") == doctest::Approx (3.5));
        CHECK (prop (evaluatedVar, "label").toString() == snapshot.evaluated.label);
        CHECK (prop (evaluatedVar, "label").toString()
                   == nfd + juce::String (" \"track\" \\ 2"));

        CHECK ((double) prop (prop (parsed, "mixMeasured"), "integratedLufs")
               == doctest::Approx (-14.0));
        CHECK ((double) prop (prop (parsed, "mixMeasured"), "truePeakDb")
               == doctest::Approx (-1.2));
        CHECK ((double) prop (parsed, "deltaLufs") == doctest::Approx (-0.4));
        CHECK ((double) prop (parsed, "deltaTruePeakDb") == doctest::Approx (0.7));
        CHECK ((double) prop (parsed, "matchedGainDb") == doctest::Approx (-0.4));
    }
}

TEST_CASE ("A/B crossfade math: equal-gain ramp is continuous and ends at exact target (FR-AB-2)")
{
    using namespace rrs::ab_crossfade;

    // Fade length at 48 kHz is ~10 ms worth of samples.
    CHECK (fadeSamplesFor (48000.0) == 480);
    CHECK (fadeSamplesFor (0.0) == 0);
    CHECK (fadeSamplesFor (48000.0, 0.0) == 0);
    CHECK (fadeSamplesFor (-1.0) == 0);

    // Ramp 0 -> 1 over N samples: strictly monotonic, bounded step, ends EXACTLY
    // on 1.0; and the reverse ramp lands exactly on 0.0.
    const int fade = 480;
    const float stepSize = 1.0f / (float) fade;

    float weight = 0.0f;
    float previous = weight;
    int steps = 0;

    while (weight < 1.0f && steps < fade * 4)
    {
        const float next = rrs::ab_crossfade::step (weight, 1.0f, stepSize);
        CHECK (next >= weight);
        CHECK (next - weight <= stepSize + 1.0e-7f);
        previous = weight;
        weight = next;
        ++steps;
    }

    CHECK (weight == 1.0f);
    CHECK (steps == fade);
    CHECK (previous < 1.0f);
    CHECK (rrs::ab_crossfade::step (weight, 1.0f, stepSize) == 1.0f);

    weight = 1.0f;
    steps = 0;

    while (weight > 0.0f && steps < fade * 4)
    {
        const float next = rrs::ab_crossfade::step (weight, 0.0f, stepSize);
        CHECK (next <= weight);
        CHECK (weight - next <= stepSize + 1.0e-7f);
        weight = next;
        ++steps;
    }

    CHECK (weight == 0.0f);
    CHECK (steps == fade);

    // A zero/negative step switches instantly to the target; targets are clamped.
    CHECK (rrs::ab_crossfade::step (0.25f, 1.0f, 0.0f) == 1.0f);
    CHECK (rrs::ab_crossfade::step (0.25f, 0.0f, -1.0f) == 0.0f);
    CHECK (rrs::ab_crossfade::step (0.5f, 5.0f, stepSize) == 0.5f + stepSize);
    CHECK (rrs::ab_crossfade::step (0.5f, -5.0f, stepSize) == 0.5f - stepSize);

    // Equal-gain weights sum to 1 and blend matches the linear ramp. The output
    // of a smooth source through the crossfade is continuous (no jump bigger
    // than the sources' own per-sample slope plus the fade step).
    for (const float w : { 0.0f, 0.001f, 0.25f, 0.5f, 0.75f, 0.999f, 1.0f })
    {
        CHECK (rrs::ab_crossfade::mixWeight (w) + rrs::ab_crossfade::referenceWeight (w)
               == doctest::Approx (1.0f));
        CHECK (rrs::ab_crossfade::blend (0.8f, -0.2f, w)
               == doctest::Approx (0.8f * (1.0f - w) + (-0.2f) * w));
    }

    CHECK (rrs::ab_crossfade::blend (0.4f, 0.7f, 0.0f) == doctest::Approx (0.4f));
    CHECK (rrs::ab_crossfade::blend (0.4f, 0.7f, 1.0f) == doctest::Approx (0.7f));

    // Continuity through the switch between two smooth sines of different
    // frequency/amplitude: the adjacent-sample jump stays bounded by the true
    // signal slopes (a hard cut would jump by up to the full amplitude sum).
    const double sr = 48000.0;
    const float a1 = 0.4f, a2 = 0.3f;
    const double f1 = 1000.0, f2 = 440.0;
    float w = 0.0f;
    float last = 0.0f;
    float maxJump = 0.0f;

    for (int i = 0; i < fade * 4; ++i)
    {
        w = rrs::ab_crossfade::step (w, i >= fade ? 1.0f : 0.0f, stepSize);

        const auto mix = a1 * (float) std::sin (2.0 * juce::MathConstants<double>::pi * f1 * i / sr);
        const auto ref = a2 * (float) std::sin (2.0 * juce::MathConstants<double>::pi * f2 * i / sr);
        const auto out = rrs::ab_crossfade::blend (mix, ref, w);

        if (i > 0)
            maxJump = juce::jmax (maxJump, std::abs (out - last));

        last = out;
    }

    INFO ("max adjacent jump " << maxJump);
    CHECK (maxJump < 0.09f);
    CHECK (maxJump > 0.01f);   // the signal really is audible, not silence

    // Fade-in gain reaches exactly 1.0 on the last sample and is monotonic.
    CHECK (rrs::ab_crossfade::fadeInGain (0, 0) == 1.0f);
    CHECK (rrs::ab_crossfade::fadeInGain (fade - 1, fade) == 1.0f);
    CHECK (rrs::ab_crossfade::fadeInGain (0, fade) == doctest::Approx (1.0f / (float) fade));
}

//==============================================================================
// P4-3c — reference A/B panel model (docs/UX_AB_REFERENCE.md).
namespace
{
    rrs::ab_reference::AbComparison sampleAbComparison()
    {
        rrs::ab_reference::AbComparison comparison;
        comparison.valid = true;
        comparison.referenceMeasured.valid = true;
        comparison.referenceMeasured.integratedLufs = -13.6;
        comparison.referenceMeasured.truePeakDb = -1.9;
        comparison.mixMeasured.valid = true;
        comparison.mixMeasured.integratedLufs = -13.4;
        comparison.mixMeasured.truePeakDb = -1.5;
        comparison.deltaLufs = 0.2;
        comparison.deltaTruePeakDb = 0.4;
        comparison.matchedGainDb = -0.2;
        comparison.evaluated = { 0.0, 210.5, "" };
        return comparison;
    }

    rrs::ab_reference::AbReferenceInfo sampleAbInfo()
    {
        rrs::ab_reference::AbReferenceInfo info;
        info.file = juce::File ("/tmp/ref-master-2026-12-18.wav");
        info.source = rrs::ab_reference::AbSource::projectMaster;
        info.modifiedUtc = "2026-12-18T21:41:07Z";
        info.sampleRate = 48000.0;
        info.channels = 2;
        info.durationSeconds = 210.5;
        return info;
    }

    rrs::abrefui::AbPanelState loadedAbState (bool selectionAvailable = false)
    {
        using namespace rrs::abrefui;
        AbPanelState state;
        state.hasEdit = true;
        state.hasAudioTracks = true;
        state.hasReference = true;
        state.defaultAvailable = true;
        state.selectionAvailable = selectionAvailable;
        state.hasFileName = true;
        state.source = rrs::ab_reference::AbSource::projectMaster;
        state.mode = rrs::ab_reference::AbMonitorMode::mix;
        return state;
    }
}

TEST_CASE ("A/B UI model: state priority, action visibility and enablement")
{
    using namespace rrs::abrefui;

    AbPanelState s;
    CHECK (panelKind (s) == AbPanelKind::hidden);

    s.hasEdit = true;
    s.hasAudioTracks = true;
    s.defaultAvailable = true;
    CHECK (panelKind (s) == AbPanelKind::empty);
    CHECK (actionVisible (AbPanelAction::loadDefault, s));
    CHECK (actionEnabled (AbPanelAction::loadDefault, s));
    CHECK (actionEnabled (AbPanelAction::chooseFile, s));
    CHECK_FALSE (actionEnabled (AbPanelAction::clear, s));
    CHECK_FALSE (actionEnabled (AbPanelAction::measure, s));
    CHECK_FALSE (actionEnabled (AbPanelAction::toggleMix, s));
    CHECK_FALSE (actionVisible (AbPanelAction::toggleRef, s));
    CHECK (actionTooltip (AbPanelAction::chooseFile, s) == tr (TextKey::Ab_ChooseTip));

    // loadDefault without a cm project is disabled with the dedicated tooltip.
    s.defaultAvailable = false;
    CHECK_FALSE (actionEnabled (AbPanelAction::loadDefault, s));
    CHECK (actionTooltip (AbPanelAction::loadDefault, s) == tr (TextKey::Ab_NoProjectTip));
    s.defaultAvailable = true;

    // loadError (no usable reference) is distinct from empty; Clear is available.
    s.loadError = true;
    CHECK (panelKind (s) == AbPanelKind::loadError);
    CHECK (actionEnabled (AbPanelAction::clear, s));
    CHECK (actionEnabled (AbPanelAction::chooseFile, s));
    CHECK_FALSE (actionEnabled (AbPanelAction::toggleRef, s));
    CHECK_FALSE (actionEnabled (AbPanelAction::measure, s));
    CHECK (actionVisible (AbPanelAction::clear, s));

    // Concert recording session and track-less empty session hide the panel.
    s.loadError = false;
    s.concertMode = true;
    CHECK (panelKind (s) == AbPanelKind::hidden);
    s.concertMode = false;
    s.hasAudioTracks = false;
    CHECK (panelKind (s) == AbPanelKind::hidden);
    s.hasReference = true;
    CHECK (panelKind (s) == AbPanelKind::loaded);
    s.hasReference = false;
    s.hasAudioTracks = true;

    // Loaded reference: all controls work; Selection needs a timeline selection.
    auto loaded = loadedAbState (false);
    CHECK (panelKind (loaded) == AbPanelKind::loaded);
    CHECK (actionEnabled (AbPanelAction::scopeSession, loaded));
    CHECK_FALSE (actionEnabled (AbPanelAction::scopeSelection, loaded));
    CHECK (actionTooltip (AbPanelAction::scopeSelection, loaded) == tr (TextKey::Ab_ScopeTip));
    CHECK (actionEnabled (AbPanelAction::toggleMix, loaded));
    CHECK (actionEnabled (AbPanelAction::toggleRef, loaded));
    CHECK (actionEnabled (AbPanelAction::measure, loaded));
    CHECK (actionEnabled (AbPanelAction::clear, loaded));
    CHECK (actionEnabled (AbPanelAction::loadDefault, loaded));
    CHECK (actionEnabled (AbPanelAction::chooseFile, loaded));
    CHECK_FALSE (actionVisible (AbPanelAction::cancel, loaded));

    auto withSelection = loadedAbState (true);
    CHECK (actionEnabled (AbPanelAction::scopeSelection, withSelection));

    // Measured keeps the same controls.
    auto measured = withSelection;
    measured.comparisonValid = true;
    CHECK (panelKind (measured) == AbPanelKind::measured);
    CHECK (actionEnabled (AbPanelAction::measure, measured));

    // Measuring: the Edit is locked by the measurement; ONLY Cancel is active.
    auto measuring = measured;
    measuring.locked = true;
    CHECK (panelKind (measuring) == AbPanelKind::measuring);
    CHECK (actionVisible (AbPanelAction::cancel, measuring));
    CHECK_FALSE (actionVisible (AbPanelAction::measure, measuring));
    CHECK (actionEnabled (AbPanelAction::cancel, measuring));
    CHECK_FALSE (actionEnabled (AbPanelAction::toggleMix, measuring));
    CHECK_FALSE (actionEnabled (AbPanelAction::clear, measuring));
    CHECK_FALSE (actionEnabled (AbPanelAction::loadDefault, measuring));
    CHECK_FALSE (actionEnabled (AbPanelAction::chooseFile, measuring));
    CHECK_FALSE (actionEnabled (AbPanelAction::scopeSession, measuring));
    CHECK (actionTooltip (AbPanelAction::clear, measuring) == tr (TextKey::Ab_ClearTip));
    CHECK (actionTooltip (AbPanelAction::cancel, measuring) == tr (TextKey::Ab_CancelTip));

    // Cancelling: Cancel is disabled after the first click (cannot repeat).
    auto cancelling = measuring;
    cancelling.cancelRequested = true;
    CHECK (panelKind (cancelling) == AbPanelKind::cancelling);
    CHECK_FALSE (actionEnabled (AbPanelAction::cancel, cancelling));
    CHECK_FALSE (actionEnabled (AbPanelAction::clear, cancelling));

    // Foreign export: every control inert with the busy tooltip; values remain.
    auto busy = measured;
    busy.exportBusy = true;
    CHECK (panelKind (busy) == AbPanelKind::measured);
    for (auto action : { AbPanelAction::loadDefault, AbPanelAction::chooseFile,
                         AbPanelAction::scopeSession, AbPanelAction::scopeSelection,
                         AbPanelAction::toggleMix, AbPanelAction::toggleRef,
                         AbPanelAction::measure, AbPanelAction::clear })
    {
        CHECK_FALSE (actionEnabled (action, busy));
        CHECK (actionTooltip (action, busy) == tr (TextKey::Fx_BusyText));
    }

    // Lock priority beats exportBusy (Cancel stays active during own measurement).
    auto lockedAndBusy = measuring;
    lockedAndBusy.exportBusy = true;
    CHECK (panelKind (lockedAndBusy) == AbPanelKind::measuring);
    CHECK (actionEnabled (AbPanelAction::cancel, lockedAndBusy));
}

TEST_CASE ("A/B UI model: measurement done classification")
{
    using namespace rrs::abrefui;

    CHECK (classifyMeasurementDone (true, "") == MeasurementDoneKind::success);
    CHECK (classifyMeasurementDone (true, "Cancelled") == MeasurementDoneKind::success);
    CHECK (classifyMeasurementDone (false, "Cancelled") == MeasurementDoneKind::cancelled);
    CHECK (classifyMeasurementDone (false, "Cancelled ") == MeasurementDoneKind::error);
    CHECK (classifyMeasurementDone (false, "cancelled") == MeasurementDoneKind::error);
    CHECK (classifyMeasurementDone (false, "The master is muted: unmute it before an A/B measurement.")
           == MeasurementDoneKind::error);
    CHECK (classifyMeasurementDone (false, "") == MeasurementDoneKind::error);
}

TEST_CASE ("A/B UI model: scope pinning and span selection")
{
    using namespace rrs::abrefui;

    CHECK (effectiveScope (false, std::nullopt) == AbScope::session);
    CHECK (effectiveScope (true, std::nullopt) == AbScope::selection);
    CHECK (effectiveScope (true, AbScope::session) == AbScope::session);
    CHECK (effectiveScope (true, AbScope::selection) == AbScope::selection);

    // Losing the selection clears a pinned Selection -> Session wins.
    const auto gone = resolveScope (false, AbScope::selection);
    CHECK (gone.scope == AbScope::session);
    CHECK_FALSE (gone.pinned.has_value());

    const auto pinnedSession = resolveScope (true, AbScope::session);
    CHECK (pinnedSession.scope == AbScope::session);
    CHECK (pinnedSession.pinned.has_value());
    CHECK (*pinnedSession.pinned == AbScope::session);

    const auto selectionSpan = chooseMeasurementSpan (true, AbScope::selection, 1.0, 2.5, 10.0);
    CHECK (selectionSpan.valid);
    CHECK (selectionSpan.startSeconds == 1.0);
    CHECK (selectionSpan.endSeconds == 2.5);

    const auto reversed = chooseMeasurementSpan (true, AbScope::selection, 2.5, 1.0, 10.0);
    CHECK (reversed.startSeconds == 1.0);
    CHECK (reversed.endSeconds == 2.5);

    const auto sessionSpan = chooseMeasurementSpan (false, AbScope::session, 1.0, 2.5, 10.0);
    CHECK (sessionSpan.valid);
    CHECK (sessionSpan.startSeconds == 0.0);
    CHECK (sessionSpan.endSeconds == 10.0);

    const auto emptySpan = chooseMeasurementSpan (false, AbScope::session, 0.0, 0.0, 0.0);
    CHECK_FALSE (emptySpan.valid);

    // M4: a Selection span is clamped to the Edit length (finite positive).
    const auto clampedEnd = chooseMeasurementSpan (true, AbScope::selection, 0.5, 2.0, 1.0);
    CHECK (clampedEnd.valid);
    CHECK (clampedEnd.startSeconds == 0.5);
    CHECK (clampedEnd.endSeconds == 1.0);

    const auto clampedStart = chooseMeasurementSpan (true, AbScope::selection, 1.5, 2.0, 1.0);
    CHECK_FALSE (clampedStart.valid);
    CHECK (clampedStart.startSeconds == 1.0);
    CHECK (clampedStart.endSeconds == 1.0);

    const auto outside = chooseMeasurementSpan (true, AbScope::selection, 2.0, 3.0, 1.0);
    CHECK_FALSE (outside.valid);
    CHECK (outside.startSeconds == 1.0);
    CHECK (outside.endSeconds == 1.0);

    const auto negativeStart = chooseMeasurementSpan (true, AbScope::selection, -1.0, 0.5, 1.0);
    CHECK (negativeStart.valid);
    CHECK (negativeStart.startSeconds == 0.0);
    CHECK (negativeStart.endSeconds == 0.5);

    const auto noLength = chooseMeasurementSpan (true, AbScope::selection, 0.5, 2.0, 0.0);
    CHECK (noLength.valid);
    CHECK (noLength.startSeconds == 0.5);
    CHECK (noLength.endSeconds == 2.0);
}

TEST_CASE ("A/B UI model: formatters and row/status builders")
{
    using namespace rrs;
    using namespace rrs::abrefui;

    CHECK (formatAbSpanTime (0.0) == "0:00.0");
    CHECK (formatAbSpanTime (210.5) == "3:30.5");
    CHECK (formatAbSpanTime (3723.0) == "1:02:03.0");
    CHECK (formatAbSpanTime (-5.0) == "0:00.0");
    CHECK (formatAbSpanTime (std::numeric_limits<double>::quiet_NaN()) == "0:00.0");
    CHECK (formatAbDuration (210.5) == "3:30.5");

    CHECK (formatAbRateKhz (48000.0) == "48");
    CHECK (formatAbRateKhz (96000.0) == "96");
    CHECK (formatAbRateKhz (44100.0) == "44.1");
    CHECK (formatAbRateKhz (88200.0) == "88.2");
    CHECK (formatAbRateKhz (0.0) == "--");

    CHECK (formatAbUtcShort ("2026-12-18T21:41:07Z") == "2026-12-18 21:41");
    CHECK (formatAbUtcShort ("garbage") == "garbage");
    CHECK (formatAbUtcShort ("2026-12-18") == "2026-12-18");
    CHECK (formatAbPercentValue (-1.0f) == 0);
    CHECK (formatAbPercentValue (0.45f) == 45);
    CHECK (formatAbPercentValue (2.0f) == 100);

    const ScopedUiLanguage en (UiLanguage::En);
    {
        const auto comparison = sampleAbComparison();
        const auto measured = measuredLine (comparison, AbScope::session);
        INFO (measured.toStdString());
        CHECK (measured.contains ("Reference -13.6 LUFS / -1.9 dBTP"));
        CHECK (measured.contains ("Mix -13.4 LUFS / -1.5 dBTP"));
        CHECK (measured.contains ("Span 0:00.0 - 3:30.5 (Session)"));

        const auto deltas = deltasLine (comparison);
        CHECK (deltas == "Mix - Reference:  +0.2 LUFS  +0.4 dBTP   Matched gain -0.2 dB");

        auto equal = comparison;
        equal.deltaLufs = 0.0;
        equal.matchedGainDb = 0.0;
        CHECK (deltasLine (equal).contains ("0.0 LUFS"));
        CHECK (deltasLine (equal).contains ("Matched gain 0.0 dB"));

        auto nonFinite = comparison;
        nonFinite.deltaLufs = std::numeric_limits<double>::quiet_NaN();
        CHECK (deltasLine (nonFinite).contains ("-- LUFS"));

        const auto info = sampleAbInfo();
        const auto meta = metaLine (info);
        CHECK (meta == "48 kHz / 2 ch / 3:30.5 / 2026-12-18 21:41 UTC");

        const auto measuring = measuringLine (0.0, 210.5, AbScope::session, 0.45f);
        CHECK (measuring == "Measuring 0:00.0 - 3:30.5 (Session)... 45%");

        const auto tip = provenanceTip (info);
        CHECK (tip.contains (info.file.getFullPathName()));
        CHECK (tip.contains ("2026-12-18 21:41 UTC"));
        CHECK (tip.contains ("read-only"));

        CHECK (sourceLabel (ab_reference::AbSource::projectMaster) == "master");
        CHECK (sourceLabel (ab_reference::AbSource::projectMix) == "mix");
        CHECK (sourceLabel (ab_reference::AbSource::userFile) == "WAV");

        CHECK (loadedStatus ("show-master.wav") == "Reference: show-master.wav");
        CHECK (clearedStatus() == "Reference cleared");
        CHECK (cancelledStatus() == "A/B measurement cancelled.");
        CHECK (measuredStatus (comparison)
               == "A/B measured: +0.2 LUFS, +0.4 dBTP, matched gain -0.2 dB");
        CHECK (failedLine ("The master is muted.")
               == "A/B measurement failed: The master is muted.");
        CHECK (loadFailedLine ("junk")
               == "Reference error: junk");
    }

    {
        const ScopedUiLanguage ru (UiLanguage::Ru);
        const auto comparison = sampleAbComparison();
        const auto measured = measuredLine (comparison, AbScope::session);
        CHECK (measured.contains ("Эталон -13.6 LUFS / -1.9 dBTP"));
        CHECK (measured.contains ("Микс -13.4 LUFS / -1.5 dBTP"));
        CHECK (measured.contains ("Диапазон 0:00.0 - 3:30.5 (Сеанс)"));
        CHECK (deltasLine (comparison).startsWith ("Микс - эталон:"));
        CHECK (metaLine (sampleAbInfo()).contains ("48 кГц / 2 кан."));
        CHECK (sourceLabel (ab_reference::AbSource::projectMaster) == "мастер");
        CHECK (sourceLabel (ab_reference::AbSource::projectMix) == "микс");
        CHECK (scopeLabel (AbScope::selection) == "Регион");
    }
}

TEST_CASE ("A/B UI model: row 2/3 composition priority")
{
    using namespace rrs;
    using namespace rrs::abrefui;

    const auto comparison = sampleAbComparison();
    const auto info = sampleAbInfo();

    AbStatusInputs empty;
    empty.kind = AbPanelKind::empty;
    CHECK (composeRows (empty).row2 == tr (TextKey::Ab_EmptyHint));
    CHECK_FALSE (composeRows (empty).row2IsError);

    AbStatusInputs loadError;
    loadError.kind = AbPanelKind::loadError;
    loadError.loadErrorText = "Could not open";
    const auto loadRows = composeRows (loadError);
    CHECK (loadRows.row2 == loadFailedLine ("Could not open"));
    CHECK (loadRows.row2IsError);

    AbStatusInputs loaded;
    loaded.kind = AbPanelKind::loaded;
    loaded.hasReference = true;
    loaded.info = info;
    const auto loadedRows = composeRows (loaded);
    CHECK (loadedRows.row2 == tr (TextKey::Ab_NotMeasured));
    CHECK (loadedRows.deltas.isEmpty());
    CHECK (loadedRows.meta == metaLine (info));

    AbStatusInputs measured;
    measured.kind = AbPanelKind::measured;
    measured.hasReference = true;
    measured.comparison = comparison;
    measured.info = info;
    measured.comparisonScope = AbScope::selection;
    const auto measuredRows = composeRows (measured);
    CHECK (measuredRows.row2 == measuredLine (comparison, AbScope::selection));
    CHECK (measuredRows.row2.contains ("(Selection)"));
    CHECK (measuredRows.deltas == deltasLine (comparison));

    // A failed measurement keeps the previous comparison's deltas in row 3.
    auto measuredError = measured;
    measuredError.measurementError = "The master is muted.";
    const auto errorRows = composeRows (measuredError);
    CHECK (errorRows.row2 == failedLine ("The master is muted."));
    CHECK (errorRows.row2IsError);
    CHECK (errorRows.deltas == deltasLine (comparison));

    // Load error over a still-valid reference: row 2 shows the error, row 3
    // keeps the deltas from the last valid comparison.
    auto loadErrorLoaded = measured;
    loadErrorLoaded.loadErrorText = "Could not open the new reference.";
    const auto loadErrorRows = composeRows (loadErrorLoaded);
    CHECK (loadErrorRows.row2 == loadFailedLine ("Could not open the new reference."));
    CHECK (loadErrorRows.row2IsError);
    CHECK (loadErrorRows.deltas == deltasLine (comparison));

    // Measuring/cancelling rows.
    AbStatusInputs measuring;
    measuring.kind = AbPanelKind::measuring;
    measuring.pendingStart = 0.0;
    measuring.pendingEnd = 210.5;
    measuring.pendingScope = AbScope::session;
    measuring.progress = 0.45f;
    measuring.info = info;
    const auto measuringRows = composeRows (measuring);
    CHECK (measuringRows.row2 == "Measuring 0:00.0 - 3:30.5 (Session)... 45%");
    CHECK (measuringRows.meta == metaLine (info));
    CHECK (measuringRows.deltas.isEmpty());

    AbStatusInputs cancelling;
    cancelling.kind = AbPanelKind::cancelling;
    cancelling.info = info;
    const auto cancellingRows = composeRows (cancelling);
    CHECK (cancellingRows.row2 == tr (TextKey::Ab_Cancelling));
    CHECK (cancellingRows.meta == metaLine (info));
    CHECK (cancellingRows.deltas.isEmpty());
}

TEST_CASE ("A/B UI model: 56 px bar layout fits 684 px content in EN and RU")
{
    using namespace rrs;
    using namespace rrs::abrefui;

    CHECK (panelHeight == 56);
    CHECK (row1Height + row2Height + row3Height + 2 * padY == panelHeight);
    CHECK (visibleMinHeight == 142);

    CHECK_FALSE (panelShouldBeVisible ({ false, true, false, false, 800 }));
    CHECK_FALSE (panelShouldBeVisible ({ true, false, false, false, 800 }));
    CHECK_FALSE (panelShouldBeVisible ({ true, true, false, true, 800 }));
    CHECK_FALSE (panelShouldBeVisible ({ true, true, true, false, visibleMinHeight - 1 }));
    CHECK (panelShouldBeVisible ({ true, true, false, false, visibleMinHeight }));
    CHECK (panelShouldBeVisible ({ true, false, true, false, visibleMinHeight }));

    const auto checkState = [&] (const AbPanelState& state, bool expectControls)
    {
        // Bounds 704 wide -> 684 px content (the UX budget width).
        const juce::Rectangle<int> bounds (0, 0, 704, 56);
        const auto l = layout (bounds, state);
        CHECK (l.content == bounds.reduced (padX, padY));
        CHECK (l.content.getWidth() == 684);
        CHECK (l.row1.getHeight() == row1Height);
        CHECK (l.row2.getHeight() == row2Height);
        CHECK (l.row3.getHeight() == row3Height);
        CHECK (l.row1.getY() == bounds.getY() + padY);
        CHECK (l.row2.getY() == l.row1.getBottom());
        CHECK (l.row3.getY() == l.row2.getBottom());
        CHECK (l.progressTrack.getHeight() == progressHeight);
        CHECK (l.progressTrack.getBottom() == bounds.getBottom());
        CHECK (l.badge.getWidth() >= badgeMinWidth);
        CHECK (l.badge.getHeight() == badgeHeight);
        REQUIRE (l.badge.getX() == l.row1.getX());

        const AbPanelAction order[] = {
            AbPanelAction::scopeSession, AbPanelAction::scopeSelection,
            AbPanelAction::toggleMix, AbPanelAction::toggleRef,
            AbPanelAction::measure, AbPanelAction::cancel,
            AbPanelAction::clear, AbPanelAction::loadDefault,
            AbPanelAction::chooseFile
        };

        juce::Rectangle<int> previous;
        bool sawControls = false;

        for (auto action : order)
        {
            const auto r = rectForAction (l, action);

            if (r.isEmpty())
                continue;

            INFO ("action " << (int) action << " rect " << r.toString().toStdString());
            CHECK (l.row1.contains (r));
            CHECK (r.getHeight() == chipHeight);
            CHECK (r.getX() >= l.row1.getX());
            CHECK (r.getRight() <= l.row1.getRight());
            CHECK (r.getWidth() > 0);

            if (! previous.isEmpty())
            {
                CHECK (r.getX() >= previous.getRight() + 2);
                CHECK (r.getX() >= previous.getRight());
            }

            if (! sawControls)
            {
                if (! l.name.isEmpty())
                    CHECK (l.name.getRight() <= r.getX());
                if (! l.source.isEmpty())
                    CHECK (l.source.getRight() <= r.getX());
            }

            previous = r;
            sawControls = true;
        }

        CHECK (sawControls == expectControls);

        if (l.showName)
        {
            CHECK (l.name.getWidth() >= nameMinWidth);
            CHECK (l.name.getHeight() == row1Height);
            CHECK (l.row1.contains (l.name));
            if (! l.source.isEmpty())
                CHECK (l.name.getX() >= l.source.getRight());
        }

        if (! l.source.isEmpty())
        {
            CHECK (l.source.getHeight() == sourceHeight);
            CHECK (l.source.getX() >= l.badge.getRight());
        }

        // Hit-testing maps the visual centres back to the same action.
        for (auto action : order)
        {
            const auto r = rectForAction (l, action);

            if (r.isEmpty())
                continue;

            CHECK (hitTest (l, r.getCentre()) == action);
        }

        CHECK (hitTest (l, { 1, 1 }) == AbPanelAction::none);
        CHECK (hitTest (l, l.row2.getCentre()) == AbPanelAction::none);
    };

    auto loaded = loadedAbState (true);
    auto measured = loaded;
    measured.comparisonValid = true;
    auto measuring = measured;
    measuring.locked = true;

    auto empty = loaded;
    empty.hasReference = false;
    empty.source.reset();
    empty.hasFileName = false;
    empty.comparisonValid = false;

    auto loadError = empty;
    loadError.loadError = true;

    for (auto language : { UiLanguage::En, UiLanguage::Ru })
    {
        const ScopedUiLanguage scoped (language);
        checkState (empty, true);
        checkState (loadError, true);
        checkState (loaded, true);
        checkState (measured, true);
        checkState (measuring, true);

        // Empty / loadError have no scope/toggle/measure/cancel group.
        const auto emptyLayout = layout ({ 0, 0, 704, 56 }, empty);
        CHECK (emptyLayout.scopeSession.isEmpty());
        CHECK (emptyLayout.toggleMix.isEmpty());
        CHECK (emptyLayout.measure.isEmpty());
        CHECK_FALSE (emptyLayout.loadDefault.isEmpty());
        CHECK_FALSE (emptyLayout.choose.isEmpty());
        CHECK (emptyLayout.source.isEmpty());
        CHECK_FALSE (emptyLayout.showName);

        const auto errorLayout = layout ({ 0, 0, 704, 56 }, loadError);
        CHECK_FALSE (errorLayout.clear.isEmpty());
        CHECK_FALSE (errorLayout.loadDefault.isEmpty());
        CHECK_FALSE (errorLayout.choose.isEmpty());
        CHECK (errorLayout.scopeSession.isEmpty());
        CHECK (errorLayout.measure.isEmpty());

        // Loaded: all controls fit and the file name keeps a usable width.
        const auto loadedLayout = layout ({ 0, 0, 704, 56 }, loaded);
        CHECK (loadedLayout.showScopeGroup);
        CHECK_FALSE (loadedLayout.compactLoadIcons);
        CHECK (loadedLayout.showName);
        CHECK (loadedLayout.name.getWidth() >= 110);
        CHECK_FALSE (loadedLayout.measure.isEmpty());
        CHECK (loadedLayout.cancel.isEmpty());

        // Measuring: Cancel takes the Measure slot; Measure is not laid out.
        const auto measuringLayout = layout ({ 0, 0, 704, 56 }, measuring);
        CHECK (measuringLayout.measure.isEmpty());
        CHECK_FALSE (measuringLayout.cancel.isEmpty());
        CHECK (measuringLayout.cancel.getX() < measuringLayout.clear.getX());

        // Progress fill scales with progress.
        auto half = measuring;
        half.progress = 0.5f;
        const auto halfLayout = layout ({ 0, 0, 704, 56 }, half);
        CHECK (halfLayout.progressFill.getWidth() == 352);
    }

    // Overflow tiers at a narrow width: never crash, controls stay in bounds.
    {
        const ScopedUiLanguage scoped (UiLanguage::En);
        const auto narrow = layout ({ 0, 0, 404, 56 }, loaded);   // 384 content
        CHECK_FALSE (narrow.showScopeGroup);
        CHECK (narrow.scopeSession.isEmpty());
        CHECK (narrow.scopeSelection.isEmpty());
        CHECK_FALSE (narrow.toggleMix.isEmpty());
        CHECK (narrow.row1.contains (narrow.toggleMix));
        CHECK (narrow.row1.contains (narrow.choose));

        const auto compact = layout ({ 0, 0, 360, 56 }, loaded);
        CHECK (compact.compactLoadIcons);
        CHECK (compact.row1.contains (compact.loadDefault));
        CHECK (compact.row1.contains (compact.choose));

        const auto tiny = layout ({ 0, 0, 220, 56 }, loaded);
        const AbPanelAction orderInLayout[] = {
            AbPanelAction::scopeSession, AbPanelAction::scopeSelection,
            AbPanelAction::toggleMix, AbPanelAction::toggleRef,
            AbPanelAction::measure, AbPanelAction::cancel, AbPanelAction::clear,
            AbPanelAction::loadDefault, AbPanelAction::chooseFile };
        for (auto action : orderInLayout)
        {
            const auto r = rectForAction (tiny, action);
            if (! r.isEmpty())
                CHECK (tiny.row1.contains (r));
        }
    }

    // Row 3: meta hides first; deltas ellipsis only below the working range.
    {
        const auto comparison = sampleAbComparison();
        const auto deltas = deltasLine (comparison);
        const auto meta = metaLine (sampleAbInfo());
        const auto wide = layoutRow3 ({ 0, 0, 684, 14 }, deltas, meta);
        CHECK (wide.metaVisible);
        CHECK_FALSE (wide.deltasEllipsis);
        CHECK (wide.deltas.getRight() <= wide.meta.getX());

        const auto medium = layoutRow3 ({ 0, 0, 320, 14 }, deltas, meta);
        CHECK_FALSE (medium.metaVisible);
        CHECK_FALSE (medium.deltasEllipsis);

        const auto narrowRow = layoutRow3 ({ 0, 0, 150, 14 }, deltas, meta);
        CHECK_FALSE (narrowRow.metaVisible);
        CHECK (narrowRow.deltasEllipsis);

        const auto onlyMeta = layoutRow3 ({ 0, 0, 684, 14 }, {}, meta);
        CHECK (onlyMeta.metaVisible);
        CHECK (onlyMeta.meta.getRight() == 684);
    }
}

TEST_CASE ("A/B UI model: T hotkey decision and guards")
{
    using namespace rrs::abrefui;

    CHECK (decideAbHotkey ('t', true, false, true, false, false) == AbHotkeyAction::toggle);
    CHECK (decideAbHotkey ('T', true, false, true, false, false) == AbHotkeyAction::toggle);
    CHECK (decideAbHotkey ('t', true, false, true, false, true) == AbHotkeyAction::consume);
    CHECK (decideAbHotkey ('t', false, false, true, false, false) == AbHotkeyAction::notHandled);
    CHECK (decideAbHotkey ('t', true, true, true, false, false) == AbHotkeyAction::notHandled);
    CHECK (decideAbHotkey ('t', true, false, false, false, false) == AbHotkeyAction::notHandled);
    CHECK (decideAbHotkey ('t', true, false, true, true, false) == AbHotkeyAction::notHandled);
    CHECK (decideAbHotkey ('x', true, false, true, false, false) == AbHotkeyAction::notHandled);
    CHECK (decideAbHotkey (32, true, false, true, false, false)
           == AbHotkeyAction::notHandled);

    // m2: the modifier predicate itself (Ctrl included, e.g. macOS Ctrl+T).
    CHECK (abHotkeyModifiersClear (false, false, false, false));
    CHECK_FALSE (abHotkeyModifiersClear (true, false, false, false));
    CHECK_FALSE (abHotkeyModifiersClear (false, true, false, false));
    CHECK_FALSE (abHotkeyModifiersClear (false, false, true, false));
    CHECK_FALSE (abHotkeyModifiersClear (false, false, false, true));
}

TEST_CASE ("A/B UI model: 38 Ab_* keys exist and stay within layout budgets")
{
    using namespace rrs;
    using namespace rrs::abrefui;

    const TextKey abKeys[] = {
        TextKey::Ab_Badge, TextKey::Ab_BadgeTip, TextKey::Ab_SourceMaster,
        TextKey::Ab_SourceMix, TextKey::Ab_SourceUser, TextKey::Ab_LoadDefault,
        TextKey::Ab_LoadDefaultTip, TextKey::Ab_NoProjectTip, TextKey::Ab_Choose,
        TextKey::Ab_ChooseEmpty, TextKey::Ab_ChooseTip, TextKey::Ab_ChooseTitle,
        TextKey::Ab_ScopeSession, TextKey::Ab_ScopeSelection, TextKey::Ab_ScopeTip,
        TextKey::Ab_ToggleMix, TextKey::Ab_ToggleRef, TextKey::Ab_ToggleTip,
        TextKey::Ab_Measure, TextKey::Ab_MeasureTip, TextKey::Ab_CancelTip,
        TextKey::Ab_Clear, TextKey::Ab_ClearTip, TextKey::Ab_EmptyHint,
        TextKey::Ab_NotMeasured, TextKey::Ab_Meta, TextKey::Ab_MeasuredLine,
        TextKey::Ab_DeltasLine, TextKey::Ab_DeltasTip, TextKey::Ab_Measuring,
        TextKey::Ab_Cancelling, TextKey::Ab_Failed, TextKey::Ab_LoadFailed,
        TextKey::Ab_LoadedStatus, TextKey::Ab_ClearedStatus, TextKey::Ab_MeasuredStatus,
        TextKey::Ab_CancelledStatus, TextKey::Ab_ProvTip
    };
    REQUIRE (sizeof (abKeys) / sizeof (abKeys[0]) == 38);

    const auto comparison = sampleAbComparison();
    const auto info = sampleAbInfo();

    for (auto language : { UiLanguage::En, UiLanguage::Ru })
    {
        const ScopedUiLanguage scoped (language);
        const auto chipFont = brand::uiSemiBold (10.0f);
        const auto chipW = [&] (TextKey key, int minWidth = 0, int extra = 0)
        {
            return juce::jmax (minWidth, abTextWidth (chipFont, tr (key)) + extra + chipPadX);
        };

        // Toggle segments (min 36), scope, action chips.
        const int mixW = chipW (TextKey::Ab_ToggleMix, toggleMinWidth);
        const int refW = chipW (TextKey::Ab_ToggleRef, toggleMinWidth);
        const int sessionW = chipW (TextKey::Ab_ScopeSession);
        const int selectionW = chipW (TextKey::Ab_ScopeSelection);
        const int measureW = chipW (TextKey::Ab_Measure);
        const int clearW = chipW (TextKey::Ab_Clear);
        const int loadW = chipW (TextKey::Ab_LoadDefault);
        const int chooseW = chipW (language == UiLanguage::En ? TextKey::Ab_ChooseEmpty
                                                             : TextKey::Ab_ChooseEmpty);
        const int chooseLoadedW = chipW (TextKey::Ab_Choose);
        const int cancelW = chipW (TextKey::Common_Cancel);

        if (language == UiLanguage::En)
        {
            CHECK (mixW <= 36);
            CHECK (refW <= 36);
            CHECK (sessionW <= 55);
            CHECK (selectionW <= 62);
            CHECK (measureW <= 59);
            CHECK (clearW <= 42);
            CHECK (loadW <= 77);
            CHECK (chooseW <= 88);
            CHECK (chooseLoadedW <= 48);
            CHECK (cancelW <= 50);
            CHECK (mixW + refW <= 72);
            CHECK (sessionW + gapWithinSegment + selectionW <= 119);
        }
        else
        {
            CHECK (mixW <= 47);
            CHECK (refW <= 59);
            CHECK (sessionW <= 47);
            CHECK (selectionW <= 52);
            CHECK (measureW <= 66);
            CHECK (clearW <= 52);
            CHECK (loadW <= 68);
            CHECK (chooseW <= 94);
            CHECK (chooseLoadedW <= 48);
            CHECK (cancelW <= 55);
            CHECK (mixW + refW <= 108);
            CHECK (sessionW + gapWithinSegment + selectionW <= 102);
        }

        // Right cluster at idle (loaded reference) stays within the 451/470 budget.
        const int cluster = sessionW + gapWithinSegment + selectionW + gapBetweenGroups
                            + mixW + gapWithinSegment + refW + gapBetweenGroups
                            + measureW + gapMeasureClear + clearW + gapBetweenGroups
                            + loadW + gapLoadChoose + chooseLoadedW;
        CHECK (cluster <= (language == UiLanguage::En ? 451 : 470));

        // Badge and source chips.
        const int badgeW = juce::jmax (badgeMinWidth,
                                       abTextWidth (chipFont, tr (TextKey::Ab_Badge)) + badgePadX);
        CHECK (badgeW <= 30);
        const auto sourceFont = brand::uiSemiBold (9.0f);
        const auto sourceW = [&] (TextKey key)
        {
            return abTextWidth (sourceFont, tr (key)) + sourcePadX;
        };
        CHECK (sourceW (TextKey::Ab_SourceMaster) <= (language == UiLanguage::En ? 42 : 45));
        CHECK (sourceW (TextKey::Ab_SourceMix) <= (language == UiLanguage::En ? 28 : 35));
        CHECK (sourceW (TextKey::Ab_SourceUser) <= 33);

        // Row 2 / row 3 budgets.
        CHECK (abTextWidth (brand::uiRegular (10.0f), tr (TextKey::Ab_EmptyHint)) <= 600);
        CHECK (abTextWidth (brand::uiRegular (10.0f), tr (TextKey::Ab_NotMeasured)) <= 300);
        CHECK (abTextWidth (brand::monoRegular (10.0f),
                          measuringLine (0.0, 210.5, AbScope::session, 0.45f))
               <= 320);
        const auto measured = measuredLine (comparison, AbScope::session);
        CHECK (abTextWidth (brand::monoRegular (10.0f), measured) <= 620);
        const auto oneHour = measuredLine (
            [] { auto c = sampleAbComparison(); c.evaluated = { 0.0, 3723.0, "" }; return c; }(),
            AbScope::session);
        CHECK (abTextWidth (brand::monoRegular (10.0f), oneHour) <= 640);

        const auto deltas = deltasLine (comparison);
        const auto meta = metaLine (info);
        const int deltasW = abTextWidth (brand::monoRegular (10.0f), deltas);
        const int metaW = abTextWidth (brand::monoRegular (9.0f), meta);
        CHECK (deltasW <= 360);
        CHECK (metaW <= 240);
        CHECK (deltasW + row3Gap + metaW <= 684);

        // Tooltips fit the 360 px width budget at 12 px.
        const TextKey tooltips[] = {
            TextKey::Ab_BadgeTip, TextKey::Ab_LoadDefaultTip, TextKey::Ab_NoProjectTip,
            TextKey::Ab_ChooseTip, TextKey::Ab_ScopeTip, TextKey::Ab_ToggleTip,
            TextKey::Ab_MeasureTip, TextKey::Ab_CancelTip, TextKey::Ab_ClearTip,
            TextKey::Ab_DeltasTip
        };

        for (auto key : tooltips)
        {
            INFO ("tooltip " << (int) key << " " << tr (key).toStdString());
            CHECK (abTextWidth (brand::uiRegular (12.0f), tr (key)) <= tooltipWidthBudget);
        }

        const auto provTip = provenanceTip (info);
        const auto lines = juce::StringArray::fromLines (provTip);
        REQUIRE (lines.size() == 2);
        CHECK (abTextWidth (brand::uiRegular (12.0f), lines[1]) <= tooltipWidthBudget);
    }
}

TEST_CASE ("last directory: reference kind is separate from every other kind")
{
    FakeDirectoryStorage storage;
    LastDirectoryStore store (storage);

    const auto tempRoot = juce::File::getSpecialLocation (juce::File::tempDirectory);
    const auto refDir = tempRoot.getChildFile ("rrs-lastdir-ref");
    const auto impDir = tempRoot.getChildFile ("rrs-lastdir-import");
    refDir.createDirectory();
    impDir.createDirectory();

    CHECK (LastDirectoryStore::keyFor (LastDirectoryStore::Kind::reference)
           == "lastDir.reference");

    const std::set<juce::String> keys {
        LastDirectoryStore::keyFor (LastDirectoryStore::Kind::projects),
        LastDirectoryStore::keyFor (LastDirectoryStore::Kind::importAudio),
        LastDirectoryStore::keyFor (LastDirectoryStore::Kind::exportFile),
        LastDirectoryStore::keyFor (LastDirectoryStore::Kind::exportStems),
        LastDirectoryStore::keyFor (LastDirectoryStore::Kind::concertSession),
        LastDirectoryStore::keyFor (LastDirectoryStore::Kind::mixFile),
        LastDirectoryStore::keyFor (LastDirectoryStore::Kind::reference)
    };
    CHECK (keys.size() == 7);

    store.rememberFile (LastDirectoryStore::Kind::importAudio,
                        impDir.getChildFile ("mix.wav"));
    store.rememberFile (LastDirectoryStore::Kind::reference,
                        refDir.getChildFile ("ref-master.wav"));
    CHECK (store.getDirectory (LastDirectoryStore::Kind::reference, impDir) == refDir);
    CHECK (store.getDirectory (LastDirectoryStore::Kind::importAudio, refDir) == impDir);

    refDir.deleteRecursively();
    impDir.deleteRecursively();
}

//==============================================================================
// P4-4: per-session mastering targets (pure model)
TEST_CASE ("Mastering settings: defaults, validation, numeric parse, JSON round-trip and CLI override precedence")
{
    using namespace rrs;
    using namespace rrs::masteringtargets;

    const auto defaults = defaultMastering();
    CHECK (defaults.normaliseByLUFS);
    CHECK (defaults.normaliseToLevelDb == doctest::Approx (-13.5f));
    CHECK (defaults.limitTruePeak);
    CHECK (defaults.truePeakCeilingDb == doctest::Approx (-1.0f));
    CHECK_FALSE (defaults.dither);

    // Validation: range endpoints are inclusive; finite only; dither is forced
    // off by the adapter.
    juce::String error;
    CHECK (validate (defaults, error));
    CHECK (error.isEmpty());

    {
        auto s = defaults;
        s.normaliseToLevelDb = minTargetLufs;
        CHECK (validate (s, error));
        s.normaliseToLevelDb = maxTargetLufs;
        CHECK (validate (s, error));
        s.normaliseToLevelDb = 0.5f;
        CHECK_FALSE (validate (s, error));
        CHECK (error == "The mastering target must be between -70 and 0 LUFS.");
        s.normaliseToLevelDb = std::numeric_limits<float>::quiet_NaN();
        CHECK_FALSE (validate (s, error));
        CHECK (error.contains ("mastering target"));
    }
    {
        auto s = defaults;
        s.truePeakCeilingDb = minCeilingDb;
        CHECK (validate (s, error));
        s.truePeakCeilingDb = maxCeilingDb;
        CHECK (validate (s, error));
        s.truePeakCeilingDb = 1.0f;
        CHECK_FALSE (validate (s, error));
        CHECK (error == "The true-peak ceiling must be between -30 and 0 dBTP.");
        s.truePeakCeilingDb = std::numeric_limits<float>::infinity();
        CHECK_FALSE (validate (s, error));
        CHECK (error.contains ("true-peak ceiling"));
    }
    {
        auto s = defaults;
        s.dither = true;
        CHECK (validate (s, error));   // range validation ignores dither
        CHECK_FALSE (toWavExportMastering (s).dither);
    }

    // Strict numeric parsing: comma accepted as decimal separator, no silent
    // clamping, no exponent/nan/inf/trailing garbage/trailing dot; locale-free
    // (ASCII digits by hand only).
    double value = 0.0;
    CHECK (parseNumeric ("-13.5", value));
    CHECK (value == doctest::Approx (-13.5));
    CHECK (parseNumeric (" -14,5 ", value));
    CHECK (value == doctest::Approx (-14.5));
    CHECK (parseNumeric ("-70", value));
    CHECK (value == doctest::Approx (-70.0));
    CHECK (parseNumeric ("0", value));
    CHECK (value == doctest::Approx (0.0));
    CHECK (parseNumeric ("+0.0", value));
    CHECK (value == doctest::Approx (0.0));
    CHECK (parseNumeric ("-0", value));
    CHECK (value == doctest::Approx (0.0));

    {
        // Very deep fractional digits are accepted (no exponent, no locale).
        CHECK (parseNumeric ("-0.000000000000000000000000000001", value));
        CHECK (value <= 0.0);
        CHECK (value > -1.0e-20);
    }
    {
        // A value beyond the double range is rejected, not clamped.
        const juce::String huge (juce::String::repeatedString ("9", 400));
        CHECK_FALSE (parseNumeric (huge, value));
        CHECK_FALSE (parseNumeric ("-" + huge, value));
    }

    for (const char* bad : { "", "   ", "abc", "-14,", "14.", "nan", "inf", "-inf",
                             "1e-3", "-.5", "1,2,3", "1.2,3", "-14 5", "--1", "12x",
                             "1e", "+", "-", ".", ",", "1e3", "1..2", "1,,2" })
    {
        INFO ("input: " << bad);
        value = 123.0;
        CHECK_FALSE (parseNumeric (juce::String (bad), value));
        CHECK (value == doctest::Approx (123.0));
    }

    // Canonical stored precision: 0.1 dB grid (what the dialog displays/JSON writes).
    {
        auto raw = defaults;
        raw.normaliseToLevelDb = -13.54f;
        raw.truePeakCeilingDb = -1.54f;
        const auto canon = canonicalize (raw);
        CHECK (canon.normaliseToLevelDb == doctest::Approx (-13.5f));
        CHECK (canon.truePeakCeilingDb == doctest::Approx (-1.5f));
        raw.normaliseToLevelDb = -13.56f;
        raw.truePeakCeilingDb = -1.56f;
        const auto canon2 = canonicalize (raw);
        CHECK (canon2.normaliseToLevelDb == doctest::Approx (-13.6f));
        CHECK (canon2.truePeakCeilingDb == doctest::Approx (-1.6f));
        CHECK_FALSE (canon2.dither);

        const auto quantizedJson = toJson (raw);
        const auto quantizedBack = fromJson (quantizedJson);
        CHECK (quantizedBack.normaliseToLevelDb == doctest::Approx (-13.6f));
        CHECK (quantizedBack.truePeakCeilingDb == doctest::Approx (-1.6f));

        // A legacy/partial JSON with extra precision is canonicalised on read.
        const auto legacy = fromJson ("{ \"normaliseToLevelDb\": -13.54,"
                                      " \"truePeakCeilingDb\": -1.54 }");
        CHECK (legacy.normaliseToLevelDb == doctest::Approx (-13.5f));
        CHECK (legacy.truePeakCeilingDb == doctest::Approx (-1.5f));
    }

    // JSON round-trip: exactly five keys, dither always false.
    auto custom = defaults;
    custom.normaliseToLevelDb = -16.0f;
    custom.limitTruePeak = false;
    custom.truePeakCeilingDb = -1.5f;
    const auto json = toJson (custom);
    const auto parsed = juce::JSON::parse (json);
    auto* object = parsed.getDynamicObject();
    REQUIRE (object != nullptr);
    CHECK (object->getProperties().size() == 5);
    CHECK ((bool) object->getProperty ("normaliseByLUFS"));
    CHECK ((double) object->getProperty ("normaliseToLevelDb") == doctest::Approx (-16.0));
    CHECK_FALSE ((bool) object->getProperty ("limitTruePeak"));
    CHECK ((double) object->getProperty ("truePeakCeilingDb") == doctest::Approx (-1.5));
    CHECK (object->getProperty ("dither").isBool());
    CHECK_FALSE ((bool) object->getProperty ("dither"));

    const auto restored = fromJson (json);
    CHECK (sameSettings (restored, custom));
    CHECK_FALSE (restored.dither);

    // Missing / broken / partial / out-of-range fields fall back per field.
    CHECK (sameSettings (fromJson (""), defaults));
    CHECK (sameSettings (fromJson ("not json"), defaults));
    CHECK (sameSettings (fromJson ("[1,2,3]"), defaults));

    {
        const auto partial = fromJson ("{ \"normaliseToLevelDb\": -16.0 }");
        CHECK (partial.normaliseByLUFS);
        CHECK (partial.normaliseToLevelDb == doctest::Approx (-16.0f));
        CHECK (partial.limitTruePeak);
        CHECK (partial.truePeakCeilingDb == doctest::Approx (-1.0f));
        CHECK_FALSE (partial.dither);
    }
    {
        const auto broken = fromJson (
            "{ \"normaliseByLUFS\": false, \"normaliseToLevelDb\": 50,"
            "  \"limitTruePeak\": \"yes\", \"truePeakCeilingDb\": 10,"
            "  \"dither\": true, \"unknown\": 1 }");
        CHECK_FALSE (broken.normaliseByLUFS);
        CHECK (broken.normaliseToLevelDb == doctest::Approx (-13.5f));
        CHECK (broken.limitTruePeak);
        CHECK (broken.truePeakCeilingDb == doctest::Approx (-1.0f));
        CHECK_FALSE (broken.dither);
    }
    {
        const auto dithered = fromJson ("{ \"dither\": true }");
        CHECK_FALSE (dithered.dither);
    }

    // Equality is float-tolerant and ignores dither.
    {
        auto a = defaults;
        auto b = defaults;
        b.dither = true;
        CHECK (sameSettings (a, b));
        b.normaliseToLevelDb = -14.0f;
        CHECK_FALSE (sameSettings (a, b));
        b = defaults;
        b.limitTruePeak = false;
        CHECK_FALSE (sameSettings (a, b));
        b = defaults;
        b.truePeakCeilingDb = -2.0f;
        CHECK_FALSE (sameSettings (a, b));
    }

    // CLI override precedence (decision 1): each flag overrides only its own
    // fields over the session base; --plain-render clears both modes.
    {
        auto base = defaults;
        base.normaliseToLevelDb = -15.0f;
        base.truePeakCeilingDb = -2.0f;

        CliOverrides none;
        CHECK (none.isEmpty());
        const auto untouched = applyCliOverrides (base, none);
        CHECK (sameSettings (untouched, base));

        CliOverrides normalise;
        normalise.hasNormalise = true;
        normalise.normaliseTarget = -12.0f;
        const auto onlyNormalise = applyCliOverrides (base, normalise);
        CHECK (onlyNormalise.normaliseByLUFS);
        CHECK (onlyNormalise.normaliseToLevelDb == doctest::Approx (-12.0f));
        CHECK (onlyNormalise.limitTruePeak);
        CHECK (onlyNormalise.truePeakCeilingDb == doctest::Approx (-2.0f));

        CliOverrides truePeak;
        truePeak.hasTruePeak = true;
        truePeak.truePeakCeiling = -0.5f;
        const auto onlyTruePeak = applyCliOverrides (base, truePeak);
        CHECK (onlyTruePeak.normaliseByLUFS);
        CHECK (onlyTruePeak.normaliseToLevelDb == doctest::Approx (-15.0f));
        CHECK (onlyTruePeak.limitTruePeak);
        CHECK (onlyTruePeak.truePeakCeilingDb == doctest::Approx (-0.5f));

        // On a plain session --true-peak overrides its own fields AND turns
        // normalisation on (UX §7.4/§10.1: the ceiling is inert without LUFS
        // mode, and a flag must never silently do nothing). The target stays the
        // session/default one.
        auto plainBase = base;
        plainBase.normaliseByLUFS = false;
        plainBase.limitTruePeak = false;
        const auto plainTruePeak = applyCliOverrides (plainBase, truePeak);
        CHECK (plainTruePeak.normaliseByLUFS);
        CHECK (plainTruePeak.limitTruePeak);
        CHECK (plainTruePeak.normaliseToLevelDb == doctest::Approx (-15.0f));
        CHECK (plainTruePeak.truePeakCeilingDb == doctest::Approx (-0.5f));
        CHECK (plainTruePeak.isMastering());

        // --normalise-lufs alone also turns LUFS mode on (ceiling stays stored).
        CliOverrides normaliseOnly;
        normaliseOnly.hasNormalise = true;
        normaliseOnly.normaliseTarget = -12.0f;
        const auto plainNormalise = applyCliOverrides (plainBase, normaliseOnly);
        CHECK (plainNormalise.normaliseByLUFS);
        CHECK_FALSE (plainNormalise.limitTruePeak);
        CHECK (plainNormalise.normaliseToLevelDb == doctest::Approx (-12.0f));

        CliOverrides plain;
        plain.plainRender = true;
        const auto plainOut = applyCliOverrides (base, plain);
        CHECK_FALSE (plainOut.normaliseByLUFS);
        CHECK_FALSE (plainOut.limitTruePeak);
        CHECK (plainOut.normaliseToLevelDb == doctest::Approx (-15.0f));
        CHECK (plainOut.truePeakCeilingDb == doctest::Approx (-2.0f));
        CHECK_FALSE (plainOut.dither);

        // Combined flags (both values override, normalise stays on).
        CliOverrides both;
        both.hasNormalise = true;
        both.normaliseTarget = -12.0f;
        both.hasTruePeak = true;
        both.truePeakCeiling = -0.5f;
        const auto bothOut = applyCliOverrides (base, both);
        CHECK (bothOut.normaliseToLevelDb == doctest::Approx (-12.0f));
        CHECK (bothOut.truePeakCeilingDb == doctest::Approx (-0.5f));
        CHECK_FALSE (bothOut.dither);
    }
}

TEST_CASE ("Mastering settings UI model: states/validation/dirty/plain")
{
    using namespace rrs;
    using namespace rrs::masteringui;

    // Always ASCII '.', one decimal, sign kept, no "-0.0".
    CHECK (formatMasteringValue (-13.5f) == "-13.5");
    CHECK (formatMasteringValue (-1.0f) == "-1.0");
    CHECK (formatMasteringValue (-14.0f) == "-14.0");
    CHECK (formatMasteringValue (0.0f) == "0.0");
    CHECK (formatMasteringValue (-0.0f) == "0.0");
    CHECK (formatMasteringValue (-69.99f) == "-70.0");

    // Strict UI parsing + ranges (comma accepted; no silent clamping).
    float value = 0.0f;
    TextKey key = TextKey::Mst_InvalidTarget;
    CHECK (parseMasteringValue ("-14,5", false, value, key));
    CHECK (value == doctest::Approx (-14.5f));
    CHECK (key == TextKey::Mst_InvalidTarget);
    CHECK (parseMasteringValue ("-70", false, value, key));
    CHECK (value == doctest::Approx (-70.0f));
    CHECK (parseMasteringValue ("0", false, value, key));
    CHECK (value == doctest::Approx (0.0f));
    CHECK (parseMasteringValue ("-1,5", true, value, key));
    CHECK (value == doctest::Approx (-1.5f));
    CHECK (key == TextKey::Mst_InvalidCeiling);
    CHECK (parseMasteringValue ("-30", true, value, key));
    CHECK (parseMasteringValue ("0", true, value, key));

    for (const char* bad : { "-75", "0.5", "abc", "", "-14,", "nan", "-70.1" })
    {
        INFO ("target input: " << bad);
        key = TextKey::Mst_InvalidCeiling;
        CHECK_FALSE (parseMasteringValue (juce::String (bad), false, value, key));
        CHECK (key == TextKey::Mst_InvalidTarget);
    }

    for (const char* bad : { "-31", "1", "abc", "", "-1.0x", "-30.1" })
    {
        INFO ("ceiling input: " << bad);
        key = TextKey::Mst_InvalidTarget;
        CHECK_FALSE (parseMasteringValue (juce::String (bad), true, value, key));
        CHECK (key == TextKey::Mst_InvalidCeiling);
    }

    // Status text picks the template by the stored booleans.
    {
        const ScopedUiLanguage en (UiLanguage::En);
        auto targets = defaultMastering();
        targets.normaliseToLevelDb = -14.0f;
        targets.truePeakCeilingDb = -1.5f;
        CHECK (savedStatusText (targets)
               == "Mastering: normalise -14.0 LUFS, ceiling -1.5 dBTP");
        targets.limitTruePeak = false;
        CHECK (savedStatusText (targets)
               == "Mastering: normalise -14.0 LUFS, no true-peak ceiling");
        targets.normaliseByLUFS = false;
        CHECK (savedStatusText (targets) == "Mastering: plain render (normalise off)");
    }
    {
        const ScopedUiLanguage ru (UiLanguage::Ru);
        auto targets = defaultMastering();
        CHECK (savedStatusText (targets)
               == "Мастеринг: нормализация -13.5 LUFS, потолок -1.0 dBTP");
        CHECK (savedStatusText (targets).contains ("LUFS"));
    }

    // Equality ignores dither; phase: default / dirty / plain.
    {
        auto stored = defaultMastering();
        stored.normaliseToLevelDb = -15.0f;
        stored.truePeakCeilingDb = -2.0f;
        CHECK (masteringTargetsEqual (stored, stored));
        auto changed = stored;
        changed.normaliseToLevelDb = -14.0f;
        CHECK_FALSE (masteringTargetsEqual (stored, changed));
        CHECK (dialogPhase (stored, stored) == DialogPhase::defaults);
        CHECK (dialogPhase (stored, changed) == DialogPhase::dirty);
        auto plain = stored;
        plain.normaliseByLUFS = false;
        CHECK (dialogPhase (stored, plain) == DialogPhase::plain);
    }

    // Entry availability: needs a session and no export/A-B measurement.
    CHECK_FALSE (dialogAvailable (false, false));
    CHECK_FALSE (dialogAvailable (true, true));
    CHECK_FALSE (dialogAvailable (false, true));
    CHECK (dialogAvailable (true, false));

    // Dialog geometry from the UX spec (440x330, 14 px margins).
    const auto l = layoutDialog ({ 0, 0, dialogWidth, dialogHeight }, 150);
    CHECK (l.intro == juce::Rectangle<int> (14, 14, 412, 16));
    CHECK (l.normaliseToggle == juce::Rectangle<int> (14, 38, 190, 22));
    CHECK (l.targetLabel == juce::Rectangle<int> (254, 38, 96, 22));
    CHECK (l.targetEditor == juce::Rectangle<int> (354, 38, 72, 22));
    CHECK (l.targetHint == juce::Rectangle<int> (354, 62, 72, 12));
    CHECK (l.ceilingToggle == juce::Rectangle<int> (14, 80, 190, 22));
    CHECK (l.ceilingLabel == juce::Rectangle<int> (254, 80, 96, 22));
    CHECK (l.ceilingEditor == juce::Rectangle<int> (354, 80, 72, 22));
    CHECK (l.ceilingHint == juce::Rectangle<int> (354, 104, 72, 12));
    CHECK (l.separator == juce::Rectangle<int> (14, 122, 412, 1));
    CHECK (l.dither == juce::Rectangle<int> (14, 129, 412, 16));
    CHECK (l.caveat == juce::Rectangle<int> (14, 151, 412, 58));
    CHECK (l.message == juce::Rectangle<int> (14, 217, 412, 28));
    CHECK (l.resetButton == juce::Rectangle<int> (14, 286, 150, 30));
    CHECK (l.cancelButton == juce::Rectangle<int> (258, 286, 80, 30));
    CHECK (l.okButton == juce::Rectangle<int> (346, 286, 80, 30));

    // A very wide Reset clamp stays inside the left slot (never overlaps Cancel).
    const auto clamped = layoutDialog ({ 0, 0, dialogWidth, dialogHeight }, 300);
    CHECK (clamped.resetButton.getRight() <= clamped.cancelButton.getX() - buttonGap);
    CHECK (clamped.resetButton.getWidth() == 236);
}

TEST_CASE ("Mastering settings UI: 28 keys exist and stay within layout budgets")
{
    using namespace rrs;

    const TextKey keys[] = {
        TextKey::Main_BtnMastering, TextKey::Main_MasteringTip,
        TextKey::Marker_MenuMastering, TextKey::Mst_DialogTitle, TextKey::Mst_Intro,
        TextKey::Mst_NormaliseLabel, TextKey::Mst_NormaliseTip, TextKey::Mst_TargetField,
        TextKey::Mst_TargetTip, TextKey::Mst_TargetRange, TextKey::Mst_CeilingLabel,
        TextKey::Mst_CeilingTip, TextKey::Mst_CeilingField, TextKey::Mst_CeilingFieldTip,
        TextKey::Mst_CeilingRange, TextKey::Mst_DitherFixed, TextKey::Mst_DitherTip,
        TextKey::Mst_HoldBackCaveat, TextKey::Mst_CliScopeNote,
        TextKey::Mst_PlainRenderHint, TextKey::Mst_InvalidTarget,
        TextKey::Mst_InvalidCeiling, TextKey::Mst_ResetDefaults, TextKey::Mst_ResetTip,
        TextKey::Mst_SavedStatus, TextKey::Mst_SavedNoCeilingStatus,
        TextKey::Mst_SavedPlainStatus, TextKey::Mst_SaveFailed
    };
    REQUIRE (sizeof (keys) / sizeof (keys[0]) == 28);

    const auto textWidth = [] (const juce::Font& font, const juce::String& text)
    {
        return juce::GlyphArrangement::getStringWidthInt (font, text);
    };

    for (auto language : { UiLanguage::En, UiLanguage::Ru })
    {
        const ScopedUiLanguage scoped (language);

        // Reset button: preferred width (2*padX + text) within the 168 px cap.
        CHECK (textWidth (brand::uiMedium (14.0f), tr (TextKey::Mst_ResetDefaults)) + 2 * 12
               <= 168);

        // Toggle labels (190 px slot, uiRegular 12).
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Mst_NormaliseLabel)) <= 190);
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Mst_CeilingLabel)) <= 190);

        // Field labels (96 px slot).
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Mst_TargetField)) <= 96);
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Mst_CeilingField)) <= 96);

        // Hints (100 px, mono 10).
        CHECK (textWidth (brand::monoRegular (10.0f), tr (TextKey::Mst_TargetRange)) <= 100);
        CHECK (textWidth (brand::monoRegular (10.0f), tr (TextKey::Mst_CeilingRange)) <= 100);

        // Intro / Dither single line (412 px, uiRegular 12).
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Mst_Intro)) <= 412);
        CHECK (textWidth (brand::uiRegular (12.0f), tr (TextKey::Mst_DitherFixed)) <= 412);

        // Caveat block: up to 2 lines each (2 x 412 px, uiRegular 11).
        CHECK (textWidth (brand::uiRegular (11.0f), tr (TextKey::Mst_HoldBackCaveat))
               <= 2 * 412);
        CHECK (textWidth (brand::uiRegular (11.0f), tr (TextKey::Mst_CliScopeNote))
               <= 2 * 412);

        // Message row (2 lines x 412, uiRegular 11).
        for (auto key : { TextKey::Mst_InvalidTarget, TextKey::Mst_InvalidCeiling,
                          TextKey::Mst_PlainRenderHint })
            CHECK (textWidth (brand::uiRegular (11.0f), tr (key)) <= 2 * 412);

        CHECK (textWidth (brand::uiRegular (11.0f),
                          applyPlaceholders (tr (TextKey::Mst_SaveFailed),
                                             { { "error", juce::String ("x") } }))
               <= 2 * 412);

        // Tooltips: <= 360 px at uiRegular 12.
        const TextKey tooltips[] = {
            TextKey::Main_MasteringTip, TextKey::Mst_NormaliseTip,
            TextKey::Mst_TargetTip, TextKey::Mst_CeilingTip,
            TextKey::Mst_CeilingFieldTip, TextKey::Mst_DitherTip, TextKey::Mst_ResetTip
        };

        for (auto key : tooltips)
        {
            INFO ("tooltip " << (int) key);
            CHECK (textWidth (brand::uiRegular (12.0f), tr (key)) <= 360);
        }

        // Status templates carry the documented units and placeholders.
        auto targets = defaultMastering();
        targets.normaliseToLevelDb = -14.0f;
        targets.truePeakCeilingDb = -1.5f;
        const auto status = masteringui::savedStatusText (targets);
        CHECK (status.contains ("LUFS"));
        CHECK (status.contains ("-14.0"));
        CHECK (status.contains ("-1.5"));
        CHECK (status.contains ("dBTP"));
        CHECK (brand::uiRegular (12.0f).getHeight() <= 22.0f);
    }

    // All 28 strings are distinct within each language.
    for (auto language : { UiLanguage::En, UiLanguage::Ru })
    {
        const ScopedUiLanguage scoped (language);
        std::set<juce::String> seen;

        for (auto key : keys)
            CHECK (seen.insert (tr (key)).second);
    }
}

TEST_CASE ("action row: mastering button keeps the 1100x820 minimum a single row")
{
    using namespace rrs;

    const auto stemsWidth = [] (const juce::String& text)
    {
        // BrandButton: 2*padX (12) + icon (16) + gap (6) + text, clamped [72,168].
        const auto width = 2 * 12 + 16 + 6
                           + juce::GlyphArrangement::getStringWidthInt (
                               brand::uiMedium (14.0f), text);
        return juce::jlimit (72, 168, width);
    };

    const auto buildEntries = [] (int stemsW)
    {
        std::vector<actionrow::Entry> entries;
        const auto addButton = [&entries, stemsW] (int width)
        {
            entries.push_back ({ width == -1 ? stemsW : width, false });
        };

        for (int i = 0; i < 5; ++i)
            addButton (32);                    // New/Open/Concert/Save/Save As
        entries.push_back ({ actionrow::dividerWidth, true });
        for (int i = 0; i < 6; ++i)
            addButton (32);                    // Close/Import/Normalise/Export/Region/Clear
        addButton (-1);                        // Stems (text + icon)
        addButton (32);                        // Mastering
        for (int i = 0; i < 9; ++i)
            addButton (32);                    // Plugins..Piano roll
        entries.push_back ({ actionrow::dividerWidth, true });
        addButton (32);                        // Settings
        addButton (32);                        // About
        return entries;
    };

    const auto checkLayout = [] (const actionrow::Result& result, int width)
    {
        CHECK (result.rows >= 1);
        CHECK (result.height == result.rows * actionrow::rowHeight
                                  + (result.rows - 1) * result.gapUsed);

        for (const auto& placement : result.placements)
        {
            INFO ("placement " << placement.x << "," << placement.y << " "
                               << placement.width);
            CHECK (placement.x >= 0);
            CHECK (placement.x + placement.width <= width);
        }

        // No two controls overlap within a row.
        for (size_t i = 0; i < result.placements.size(); ++i)
            for (size_t j = i + 1; j < result.placements.size(); ++j)
            {
                const auto& a = result.placements[i];
                const auto& b = result.placements[j];

                if (a.y != b.y)
                    continue;

                const bool separated = a.x + a.width <= b.x || b.x + b.width <= a.x;
                CHECK (separated);
            }
    };

    for (auto language : { UiLanguage::En, UiLanguage::Ru })
    {
        const ScopedUiLanguage scoped (language);
        const auto entries = buildEntries (
            stemsWidth (tr (TextKey::Main_BtnExportStems)));
        REQUIRE (entries.size() == 26);   // 24 buttons + 2 group dividers

        // 1100 px window - 2*12 outer margin = 1076 px action row.
        const auto single = actionrow::layout (0, 1076, 100, entries);
        CHECK (single.rows == 1);
        CHECK (single.height == actionrow::rowHeight);
        CHECK (single.gapUsed == actionrow::tightGap);
        checkLayout (single, 1076);

        // Narrow: wraps to multiple rows with no overlap and stays in bounds.
        const auto narrow = actionrow::layout (0, 776, 100, entries);
        CHECK (narrow.rows > 1);
        checkLayout (narrow, 776);

        // Very narrow: every control still lands inside the bounds.
        const auto tiny = actionrow::layout (0, 320, 100, entries);
        CHECK (tiny.rows > narrow.rows);
        checkLayout (tiny, 320);
    }
}

//==============================================================================
// R7-1 (FR-MM-16 / NG12): the mentor context document is a pure, deterministic
// read-only export. The agent only ever sees this file, so it must never carry a
// plugin state chunk, a secret/env value or an absolute path — and the same
// session must serialise byte-identically (except `generatedAt`).
TEST_CASE ("mentor context: schema, determinism and no secrets")
{
    using namespace rrs::mentor;

    // --- small pure helpers ------------------------------------------------
    CHECK (sha256HexBytes ("abc", 3)
           == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK (sha256HexBytes ("", 0)
           == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK (sha256HexBytes (nullptr, 4).isEmpty());
    CHECK (sha256Hex (juce::File ("/definitely/not/a/guide.html")).isEmpty());

    CHECK (relativeInsideRoot (juce::File ("/a/b"),
                               juce::File ("/a/b/studio/session.tracktionedit"))
           == "studio/session.tracktionedit");
    CHECK (relativeInsideRoot (juce::File ("/a/b"), juce::File ("/a/b")) == ".");
    CHECK (relativeInsideRoot (juce::File ("/a/b"), juce::File ("/a/other/secret.txt"))
           == "secret.txt"); // outside the root: no absolute path leaks
    CHECK (fileNameOf ("/x/y/01_song.wav") == "01_song.wav");
    CHECK (fileNameOf ("plain.wav") == "plain.wav");
    CHECK (fileNameOf ("") == "");
    CHECK (roundDecimal (-0.0000001, 3) == 0.0);
    CHECK (roundDecimal (1.23456, 3) == doctest::Approx (1.235));

    // --- a non-trivial context, with out-of-order inputs -------------------
    Context context;
    context.generatedAt = "2026-12-24T12:00:00Z";
    context.toolVersion = "0.1.3-test";
    context.session.slug = "session-1";
    context.session.name = "Test Session";
    context.session.root = ".";
    context.session.editFile = "studio/session.tracktionedit";
    context.session.studioDir = "studio";
    context.session.sampleRate = 48000;
    context.session.channels = 2;
    context.session.editLengthSeconds = 12.3456789;
    context.session.source = "concert-project";

    TrackEntry second;
    second.index = 2;
    second.name = "room_r";
    second.role = "room_r";
    second.hasRole = true;
    second.gainDb = -2.5;
    second.pan = 1.0;
    second.muted = true;
    second.linkedGroup = "pair_room";
    second.hasLinkedGroup = true;
    second.clipsCount = 1;

    PluginEntry builtinEq;
    builtinEq.builtin = true;
    builtinEq.builtinId = "eq";
    builtinEq.name = "4-band EQ";
    builtinEq.enabled = false;
    builtinEq.params.push_back ({ "gain 2", 0.25 });
    builtinEq.params.push_back ({ "low shelf freq", 80.0 });
    second.plugins.push_back (builtinEq);

    PluginEntry externalLimiter;
    externalLimiter.builtin = false;
    externalLimiter.format = "AudioUnit";
    externalLimiter.vendor = "Apple";
    externalLimiter.name = "AUPeakLimiter";
    externalLimiter.enabled = true;
    externalLimiter.missing = false;
    second.plugins.push_back (externalLimiter);

    TrackEntry first;
    first.index = 1;
    first.name = "mic_1";
    first.gainDb = -3.5;
    first.pan = -0.25;
    first.muted = false;
    first.clipsCount = 2;

    context.tracks = { second, first }; // out of order on purpose

    context.buses.push_back ({ "Reverb", -8.0, { builtinEq } });
    context.sends.push_back ({ 2, "Reverb", -10.0, true });
    context.sends.push_back ({ 1, "Reverb", -12.0, false });
    context.masterGainDb = -1.5;
    context.masterPlugins.push_back (externalLimiter);
    context.masteringTargets.normaliseByLUFS = true;
    context.masteringTargets.normaliseToLevelDb = -13.5;
    context.masteringTargets.limitTruePeak = true;
    context.masteringTargets.truePeakCeilingDb = -1.0;
    context.masteringTargets.dither = false;

    context.regions.push_back ({ "Song B", 30.0, 60.0, 9, true });
    context.regions.push_back ({ "Song A", 5.0, 20.0, 3, false });
    context.markers.push_back ({ "End", 65.0, 12 });
    context.markers.push_back ({ "Start", 0.5, 11 });

    MetricEntry metric;
    metric.file = "01_Song A.wav";
    metric.integratedLufs = -13.5123;
    metric.truePeakDb = -1.0044;
    metric.samplePeakDb = -1.23;
    metric.hasMonoSumIntegratedLufs = true;
    metric.monoSumIntegratedLufs = -13.9;
    metric.hasMonoSumTruePeakDb = true;
    metric.monoSumTruePeakDb = -1.1;
    metric.hasDeltaStereoMonoLu = true;
    metric.deltaStereoMonoLu = -0.3877;
    context.metrics.push_back (metric);

    context.warnings.add ("b warning");
    context.warnings.add ("a warning");
    context.warnings.add ("a warning");

    context.guide.path = guideRelativePath;
    context.guide.sha256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

    const auto json = toJson (context, true);
    const auto jsonAgain = toJson (context, true);
    CHECK (json == jsonAgain); // deterministic byte-for-byte

    // Only `generatedAt` may change between two exports of the same session.
    Context later = context;
    later.generatedAt = "2026-12-25T00:00:00Z";
    const auto jsonLater = toJson (later, true);
    CHECK (jsonLater != json);
    CHECK (jsonLater.replace ("2026-12-25T00:00:00Z", "2026-12-24T12:00:00Z") == json);

    const auto parsed = juce::JSON::parse (json);
    auto* root = parsed.getDynamicObject();
    REQUIRE (root != nullptr);
    CHECK ((int) root->getProperty ("schemaVersion") == 1);
    CHECK (root->getProperty ("generatedAt").toString() == "2026-12-24T12:00:00Z");

    auto* tool = root->getProperty ("tool").getDynamicObject();
    REQUIRE (tool != nullptr);
    CHECK (tool->getProperty ("name").toString() == "raw-radio-studio");
    CHECK (tool->getProperty ("version").toString() == "0.1.3-test");

    auto* session = root->getProperty ("session").getDynamicObject();
    REQUIRE (session != nullptr);
    CHECK (session->getProperty ("slug").toString() == "session-1");
    CHECK (session->getProperty ("root").toString() == ".");
    CHECK (session->getProperty ("editFile").toString() == "studio/session.tracktionedit");
    CHECK (session->getProperty ("studioDir").toString() == "studio");
    CHECK (session->getProperty ("source").toString() == "concert-project");

    // Tracks sorted by index; plugins carry identity + params + enabled only.
    auto* tracks = root->getProperty ("tracks").getArray();
    REQUIRE (tracks != nullptr);
    REQUIRE (tracks->size() == 2);
    auto* track0 = (*tracks)[0].getDynamicObject();
    auto* track1 = (*tracks)[1].getDynamicObject();
    REQUIRE (track0 != nullptr);
    REQUIRE (track1 != nullptr);
    CHECK ((int) track0->getProperty ("index") == 1);
    CHECK (track0->getProperty ("name").toString() == "mic_1");
    CHECK_FALSE (track0->hasProperty ("role"));
    CHECK_FALSE (track0->hasProperty ("linkedGroup"));
    CHECK ((int) track1->getProperty ("index") == 2);
    CHECK (track1->getProperty ("linkedGroup").toString() == "pair_room");
    CHECK (track1->getProperty ("role").toString() == "room_r");
    CHECK ((bool) track1->getProperty ("muted") == true);

    auto* plugins = track1->getProperty ("plugins").getArray();
    REQUIRE (plugins != nullptr);
    REQUIRE (plugins->size() == 2);
    auto* builtin = (*plugins)[0].getDynamicObject();
    auto* external = (*plugins)[1].getDynamicObject();
    REQUIRE (builtin != nullptr);
    REQUIRE (external != nullptr);
    CHECK (builtin->getProperty ("kind").toString() == "builtin");
    CHECK (builtin->getProperty ("builtin").toString() == "eq");
    CHECK ((bool) builtin->getProperty ("enabled") == false);
    auto* params = builtin->getProperty ("params").getDynamicObject();
    REQUIRE (params != nullptr);
    CHECK ((double) params->getProperty ("low shelf freq") == doctest::Approx (80.0));
    CHECK ((double) params->getProperty ("gain 2") == doctest::Approx (0.25));
    CHECK_FALSE (builtin->hasProperty ("state"));
    CHECK (external->getProperty ("kind").toString() == "external");
    CHECK (external->getProperty ("vendor").toString() == "Apple");
    CHECK (external->getProperty ("format").toString() == "AudioUnit");
    CHECK_FALSE (external->hasProperty ("state"));

    // Regions sorted by start, markers by time, metrics by file, warnings unique.
    auto* regions = root->getProperty ("regions").getArray();
    REQUIRE (regions != nullptr);
    REQUIRE (regions->size() == 2);
    CHECK ((*regions)[0].getDynamicObject()->getProperty ("label").toString() == "Song A");
    CHECK ((*regions)[1].getDynamicObject()->getProperty ("hasScene") == true);

    auto* markers = root->getProperty ("markers").getArray();
    REQUIRE (markers != nullptr);
    REQUIRE (markers->size() == 2);
    CHECK ((*markers)[0].getDynamicObject()->getProperty ("label").toString() == "Start");

    auto* metrics = root->getProperty ("metrics").getArray();
    REQUIRE (metrics != nullptr);
    REQUIRE (metrics->size() == 1);
    auto* metricNode = (*metrics)[0].getDynamicObject();
    auto* measured = metricNode->getProperty ("measured").getDynamicObject();
    REQUIRE (measured != nullptr);
    CHECK ((double) measured->getProperty ("integratedLufs") == doctest::Approx (-13.512));
    CHECK ((double) measured->getProperty ("deltaStereoMonoLu") == doctest::Approx (-0.388));

    auto* warnings = root->getProperty ("warnings").getArray();
    REQUIRE (warnings != nullptr);
    REQUIRE (warnings->size() == 2);
    CHECK ((*warnings)[0].toString() == "a warning");

    auto* guide = root->getProperty ("guide").getDynamicObject();
    REQUIRE (guide != nullptr);
    CHECK (guide->getProperty ("path").toString() == "docs/MIXING_GUIDE.md");
    CHECK (guide->getProperty ("sha256").toString().length() == 64);

    // No opaque plugin state, no secrets/endpoints, no absolute paths anywhere.
    CHECK_FALSE (json.contains ("\"state\""));
    CHECK_FALSE (json.contains ("base64"));
    CHECK_FALSE (json.contains ("http://"));
    CHECK_FALSE (json.contains ("https://"));
    CHECK_FALSE (json.contains ("ollama"));
    CHECK_FALSE (json.contains ("/Users/"));
    CHECK_FALSE (json.contains (juce::File::getSpecialLocation (juce::File::tempDirectory)
                                    .getFullPathName()));

    // --- empty session still yields a valid, link-stable document ----------
    Context empty;
    empty.generatedAt = "2026-12-24T12:00:00Z";
    empty.toolVersion = "0.1.3-test";
    empty.guide.sha256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

    const auto emptyParsed = juce::JSON::parse (toJson (empty, false));
    auto* emptyRoot = emptyParsed.getDynamicObject();
    REQUIRE (emptyRoot != nullptr);
    CHECK ((int) emptyRoot->getProperty ("schemaVersion") == 1);
    CHECK (emptyRoot->getProperty ("tracks").getArray()->isEmpty());
    CHECK (emptyRoot->getProperty ("buses").getArray()->isEmpty());
    CHECK (emptyRoot->getProperty ("sends").getArray()->isEmpty());
    CHECK (emptyRoot->getProperty ("regions").getArray()->isEmpty());
    CHECK (emptyRoot->getProperty ("markers").getArray()->isEmpty());
    CHECK (emptyRoot->getProperty ("metrics").getArray()->isEmpty());
    CHECK (emptyRoot->getProperty ("warnings").getArray()->isEmpty());
    CHECK (emptyRoot->getProperty ("master").getDynamicObject() != nullptr);
}

// R7-1: `--export-context` is a standalone read-only export of an open project.
TEST_CASE ("export CLI: --export-context is standalone and needs --open-project")
{
    using namespace rrs::exportcli;

    CHECK (validateExportContextFromArgs (juce::StringArray { "--version" }).ok);
    CHECK (validateExportContextFromArgs (
        juce::StringArray { "--open-project", "dir", "--export-context" }).ok);
    CHECK (validateExportContextFromArgs (
        juce::StringArray { "--open-project", "dir", "--export-context", "out.json" }).ok);
    CHECK (validateExportContextFromArgs (
        juce::StringArray { "--export-context", "out.json", "--open-project", "dir" }).ok);

    {
        const auto result = validateExportContextFromArgs (
            juce::StringArray { "--export-context" });
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--export-context needs --open-project"));
    }

    for (const auto& conflicting : { "--verify", "--apply-mix", "--add-marker", "--add-region",
                                     "--export-session", "--export-regions", "--export-multitrack",
                                     "--export-stems", "--plain-render", "--tracks",
                                     "--no-scenes" })
    {
        const auto result = validateExportContextFromArgs (
            juce::StringArray { "--open-project", "dir", "--export-context", conflicting });
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--export-context cannot be combined with"));
        CHECK (result.error.contains (conflicting));
    }

    // m1: early headless modes must not swallow `--export-context` with exit 0
    // (they run before the `--open-project` handler in main()).
    for (const auto& early : { "--version", "--list-devices", "--list-plugins", "--measure",
                               "--selftest-plugin-scan", "--selftest-time-stretch",
                               "--selftest-midi", "--selftest-record", "--selftest-multitrack",
                               "--selftest-concert-session", "--selftest-inputs",
                               "--selftest-playback", "--record-session",
                               "--rebuild-from-record", "--bench-project" })
    {
        const auto result = validateExportContextFromArgs (
            juce::StringArray { "--open-project", "dir", "--export-context", early });
        CHECK_FALSE (result.ok);
        CHECK (result.error.contains ("--export-context cannot be combined with"));
        CHECK (result.error.contains (early));
    }
}

// R7 review M1/M2/m2/m7: canonical code-point ordering (same as the Python
// verifier), path scrubbing in warnings, the -100 dB mute detent and the
// read-only source guard for the context destination.
TEST_CASE ("mentor context: code-point ordering, path scrub and -100 dB detent")
{
    using namespace rrs::mentor;

    // m2: all absolute paths in free text become `<path>`; URLs stay intact.
    CHECK (scrubAbsolutePaths ("see /Users/me/x.wav and /tmp/y")
           == "see <path> and <path>");
    CHECK (scrubAbsolutePaths ("at /Volumes/Disk/a, C:\\Music\\b.wav; "
                               "keep https://host/tmp/z")
           == "at <path>, <path>; keep https://host/tmp/z");
    CHECK (scrubAbsolutePaths ("root /custom/root/studio", juce::File ("/custom/root"))
           == "root <path>/studio");
    CHECK (scrubAbsolutePaths ("no paths 10 dB") == "no paths 10 dB");
    CHECK (scrubAbsolutePaths ("windows D:/audio/x.wav") == "windows <path>");

    // m7: the context may not be written into the read-only session source.
    CHECK (isSessionSourcePath (juce::File ("/p"), juce::File ("/p/raw/recording.json")));
    CHECK (isSessionSourcePath (juce::File ("/p"), juce::File ("/p/raw/ctx.json")));
    CHECK (isSessionSourcePath (juce::File ("/p"), juce::File ("/p/audiofiles/01_mic_1.wav")));
    CHECK (isSessionSourcePath (juce::File ("/p"), juce::File ("/p/record.json")));
    CHECK (isSessionSourcePath (juce::File ("/p"), juce::File ("/p/journal.jsonl")));
    CHECK (isSessionSourcePath (juce::File ("/p"), juce::File ("/p/report/master.json")));
    CHECK_FALSE (isSessionSourcePath (juce::File ("/p"),
                                      juce::File ("/p/studio/mentor/context.json")));
    CHECK_FALSE (isSessionSourcePath (juce::File ("/p"), juce::File ("/other/raw/x")));

    // M1: plain code-point order (Bus 10 < Bus 2, Song 10 < Song 2, "A" < "a").
    Context context;
    context.generatedAt = "2026-12-24T12:00:00Z";
    context.toolVersion = "0.1.3-test";
    context.guide.sha256 = "840f92b4bd7da6944abbb346353d0ef40ba913370bdc5918bfc81500451bc0c9";

    context.buses.push_back ({ "Bus 2", -6.0, {} });
    context.buses.push_back ({ "Bus 10", -100.0, {} });

    context.sends.push_back ({ 1, "Bus 2", -10.0, true });
    context.sends.push_back ({ 2, "Bus 10", -20.0, false });
    context.sends.push_back ({ 1, "Bus 10", -10.0, true });

    TrackEntry track;
    track.index = 1;
    track.name = "mic_1";
    track.gainDb = -100.0; // M2: fader mute detent
    track.muted = true;
    track.clipsCount = 1;
    context.tracks.push_back (track);
    context.masterGainDb = -100.0;

    for (const auto* name : { "Song 2.wav", "Song 10.wav" })
    {
        MetricEntry metric;
        metric.file = name;
        metric.integratedLufs = -13.5;
        metric.truePeakDb = -1.0;
        metric.samplePeakDb = -1.2;
        context.metrics.push_back (metric);
    }

    context.regions.push_back ({ "Song 2", 1.0, 2.0, 2, false });
    context.regions.push_back ({ "Song 10", 1.0, 2.0, 1, false });

    context.markers.push_back ({ "b", 0.5, 3 });
    context.markers.push_back ({ "A", 0.5, 1 });
    context.markers.push_back ({ "a", 0.5, 2 });

    context.warnings.add ("b note");
    context.warnings.add ("A note");
    context.warnings.add ("a note");
    context.warnings.add ("A note"); // exact duplicate only

    const auto json = toJson (context, true);
    const auto parsed = juce::JSON::parse (json);
    auto* root = parsed.getDynamicObject();
    REQUIRE (root != nullptr);

    auto stringList = [] (const juce::var& owner, const char* property, const char* key)
    {
        juce::StringArray values;
        auto* array = owner.getDynamicObject()->getProperty (property).getArray();

        if (array != nullptr)
            for (auto& element : *array)
                if (auto* object = element.getDynamicObject())
                    values.add (object->getProperty (key).toString());

        return values;
    };

    CHECK (stringList (parsed, "buses", "name") == juce::StringArray { "Bus 10", "Bus 2" });
    // track 1 first; within track 1 code-point "Bus 10" < "Bus 2".
    CHECK (stringList (parsed, "sends", "bus")
           == juce::StringArray { "Bus 10", "Bus 2", "Bus 10" });
    CHECK (stringList (parsed, "metrics", "file")
           == juce::StringArray { "Song 10.wav", "Song 2.wav" });
    CHECK (stringList (parsed, "regions", "label")
           == juce::StringArray { "Song 10", "Song 2" });
    CHECK (stringList (parsed, "markers", "label")
           == juce::StringArray { "A", "a", "b" });

    auto* warnings = root->getProperty ("warnings").getArray();
    REQUIRE (warnings != nullptr);
    REQUIRE (warnings->size() == 3);
    CHECK ((*warnings)[0].toString() == "A note");
    CHECK ((*warnings)[1].toString() == "a note");
    CHECK ((*warnings)[2].toString() == "b note");

    auto* tracks = root->getProperty ("tracks").getArray();
    REQUIRE (tracks != nullptr);
    REQUIRE (tracks->size() == 1);
    CHECK ((double) (*tracks)[0].getDynamicObject()->getProperty ("gainDb")
           == doctest::Approx (-100.0));
    auto* master = root->getProperty ("master").getDynamicObject();
    REQUIRE (master != nullptr);
    CHECK ((double) master->getProperty ("gainDb") == doctest::Approx (-100.0));
    auto* buses = root->getProperty ("buses").getArray();
    REQUIRE (buses != nullptr);
    CHECK ((double) (*buses)[0].getDynamicObject()->getProperty ("returnGainDb")
           == doctest::Approx (-100.0));
}

//==============================================================================
// Epic 8 phase 3a — runtime diagnostics model (pure): thresholds, the 2 s XRUN
// activity window, offline / unavailable formatting and the status-strip
// geometry (28 px row, zones, compact input meter). No real timers: every
// decision takes an explicit `nowMs`.
TEST_CASE ("runtime diagnostics: latency/cpu states at thresholds")
{
    using namespace rrs::diagnostics;
    const ScopedUiLanguage en (rrs::UiLanguage::En);

    // CPU thresholds (UX spec 6.2) on the QUANTISED integer percent:
    // 70..90 warn, > 90 overload.
    CHECK (cpuLevel (true, 0) == Level::ok);
    CHECK (cpuLevel (true, 23) == Level::ok);
    CHECK (cpuLevel (true, 69) == Level::ok);
    CHECK (cpuLevel (true, 70) == Level::warn);
    CHECK (cpuLevel (true, 85) == Level::warn);
    CHECK (cpuLevel (true, 90) == Level::warn);
    CHECK (cpuLevel (true, 91) == Level::overload);
    CHECK (cpuLevel (true, 99) == Level::overload);
    CHECK (cpuLevel (false, 96) == Level::offline);

    // Quantisation contract: ONE integer drives both the shown text and the level.
    auto stateAtRawCpu = [&] (float raw)
    {
        State state;
        state.deviceOpen = true;
        state.cpuPercent = quantiseCpuPercent (raw);
        return state;
    };
    {
        // 69.6 is SHOWN as 70% -> warn (never ok while the text says 70%).
        const auto s = stateAtRawCpu (69.6f);
        CHECK (s.cpuPercent == 70);
        CHECK (formatCpuValue (s) == "70%");
        CHECK (cpuLevel (s) == Level::warn);
    }
    {
        // 70.2 is SHOWN as 70% -> warn.
        const auto s = stateAtRawCpu (70.2f);
        CHECK (s.cpuPercent == 70);
        CHECK (formatCpuValue (s) == "70%");
        CHECK (cpuLevel (s) == Level::warn);
    }
    {
        // 90.2/90.4 are SHOWN as 90% -> still warn (spec: 90 is warn, > 90 overload).
        for (const float raw : { 90.2f, 90.4f })
        {
            const auto s = stateAtRawCpu (raw);
            CHECK (s.cpuPercent == 90);
            CHECK (formatCpuValue (s) == "90%");
            CHECK (cpuLevel (s) == Level::warn);
        }
    }
    {
        // 90.6 is SHOWN as 91% -> overload.
        const auto s = stateAtRawCpu (90.6f);
        CHECK (s.cpuPercent == 91);
        CHECK (formatCpuValue (s) == "91%");
        CHECK (cpuLevel (s) == Level::overload);
    }
    // Displayed number and level always agree over the whole 0..100 range.
    for (int pct = 0; pct <= 100; ++pct)
    {
        State s;
        s.deviceOpen = true;
        s.cpuPercent = pct;
        const auto shown = formatCpuValue (s).upToFirstOccurrenceOf ("%", false, false).getIntValue();
        const auto level = cpuLevel (s);
        const auto expected = pct > 90 ? Level::overload : (pct >= 70 ? Level::warn : Level::ok);
        CHECK (shown == pct);
        CHECK (level == expected);
    }

    // Raw garbage: non-finite / negative -> 0 %, above 100 -> 100 % (never 101+).
    CHECK (quantiseCpuPercent (std::numeric_limits<float>::quiet_NaN()) == 0);
    CHECK (quantiseCpuPercent (-5.0f) == 0);
    CHECK (quantiseCpuPercent (150.0f) == 100);

    // Tracktion's getCpuUsage() is a 0..1 proportion; the strip shows percent.
    CHECK (cpuPercentFromFraction (0.23) == doctest::Approx (23.0f));
    CHECK (cpuPercentFromFraction (0.0) == 0.0f);
    CHECK (cpuPercentFromFraction (-1.0) == 0.0f);
    // Tracker quantises the raw snapshot value exactly once.
    {
        Tracker tracker;
        Snapshot snap;
        snap.deviceOpen = true;
        snap.cpuPercent = 69.6f;
        tracker.update (1000, snap);
        CHECK (tracker.state().cpuPercent == 70);
        CHECK (cpuLevel (tracker.state()) == Level::warn);
        snap.cpuPercent = 90.2f;
        tracker.update (1100, snap);
        CHECK (tracker.state().cpuPercent == 90);
        CHECK (cpuLevel (tracker.state()) == Level::warn);
        snap.cpuPercent = 90.6f;
        tracker.update (1200, snap);
        CHECK (tracker.state().cpuPercent == 91);
        CHECK (cpuLevel (tracker.state()) == Level::overload);
    }

    // Latency: one decimal, clamped at 0; offline is "--".
    State state;
    state.deviceOpen = true;
    state.latencyMs = 12.34;
    CHECK (formatLatencyValue (state) == "12.3 ms");
    state.latencyMs = -3.0;
    CHECK (formatLatencyValue (state) == "0.0 ms");
    state.deviceOpen = false;
    CHECK (formatLatencyValue (state) == "--");

    // XRUN levels: 0 ok, 1..9 warn, >= 10 overload; availability respected.
    CHECK (xrunLevel (true, true, 0) == Level::ok);
    CHECK (xrunLevel (true, true, 1) == Level::warn);
    CHECK (xrunLevel (true, true, 9) == Level::warn);
    CHECK (xrunLevel (true, true, 10) == Level::overload);
    CHECK (xrunLevel (true, false, 0) == Level::unavailable);
    CHECK (xrunLevel (false, true, 5) == Level::offline);

    // Overload blink: 1 Hz, 50 % duty.
    CHECK (blinkVisible (0));
    CHECK (blinkVisible (499));
    CHECK_FALSE (blinkVisible (500));
    CHECK_FALSE (blinkVisible (999));
    CHECK (blinkVisible (1000));
}

TEST_CASE ("runtime diagnostics: xrun activity expires after 2 s")
{
    using namespace rrs::diagnostics;

    Tracker tracker;
    Snapshot snapshot;
    snapshot.deviceOpen = true;
    snapshot.latencyMs = 12.3;
    snapshot.cpuPercent = 23.0f;
    snapshot.xrunAvailable = true;
    snapshot.xrunTotal = 0;

    tracker.update (1000, snapshot);
    CHECK (tracker.state().xrunCount == 0);
    CHECK (xrunLevel (tracker.state()) == Level::ok);

    // First increase = 3 new gaps in the window -> warn.
    snapshot.xrunTotal = 3;
    tracker.update (1500, snapshot);
    CHECK (tracker.state().xrunCount == 3);
    CHECK (xrunLevel (tracker.state()) == Level::warn);
    CHECK (formatXrunValue (tracker.state()) == "3");

    // 1999 ms after the last gap: still active.
    tracker.update (3499, snapshot);
    CHECK (tracker.state().xrunCount == 3);
    CHECK (xrunLevel (tracker.state()) == Level::warn);

    // Exactly 2 s without a new gap: the window expires -> ok.
    tracker.update (3500, snapshot);
    CHECK (tracker.state().xrunCount == 0);
    CHECK (xrunLevel (tracker.state()) == Level::ok);

    // A burst reaching the overload threshold (>= 10) inside the window.
    snapshot.xrunTotal = 13;
    tracker.update (4000, snapshot);
    CHECK (tracker.state().xrunCount == 10);
    CHECK (xrunLevel (tracker.state()) == Level::overload);

    // An expired window restarts at the new delta and never merges the old count.
    tracker.update (6000, snapshot); // exactly 2 s after the burst -> expired
    CHECK (tracker.state().xrunCount == 0);
    snapshot.xrunTotal = 15;
    tracker.update (6100, snapshot);
    CHECK (tracker.state().xrunCount == 2);
    CHECK (xrunLevel (tracker.state()) == Level::warn);

    // A counter reset (device rebuild) rebaselines without counting.
    snapshot.xrunTotal = 1;
    tracker.update (6200, snapshot);
    CHECK (tracker.state().xrunCount == 2);
    snapshot.xrunTotal = 2;
    tracker.update (6300, snapshot);
    CHECK (tracker.state().xrunCount == 3);
}

TEST_CASE ("runtime diagnostics: no device is offline, not zero")
{
    using namespace rrs::diagnostics;
    const ScopedUiLanguage en (rrs::UiLanguage::En);

    Tracker tracker;
    Snapshot snapshot;
    snapshot.deviceOpen = false;
    snapshot.latencyMs = 12.3;   // stale engine reading must be ignored while closed
    snapshot.cpuPercent = 55.0f;
    snapshot.xrunAvailable = true;
    snapshot.xrunTotal = 4;
    tracker.update (1000, snapshot);

    const auto& state = tracker.state();
    CHECK_FALSE (state.deviceOpen);
    CHECK (state.latencyMs == 0.0);
    CHECK (state.cpuPercent == 0.0f);
    CHECK (state.xrunCount == 0);
    CHECK_FALSE (state.xrunAvailable);
    CHECK (cpuLevel (state) == Level::offline);
    CHECK (xrunLevel (state) == Level::offline);
    CHECK (formatLatencyValue (state) == "--");
    CHECK (formatCpuValue (state) == "--");
    CHECK (formatXrunValue (state) == "--");
    CHECK (formatTriad (state) == "LAT -- | XRUN -- | CPU --");
    CHECK_FALSE (formatTriad (state).contains ("0"));
    CHECK_FALSE (formatTriad (state).contains ("ms"));
    CHECK_FALSE (formatTriad (state).contains ("%"));

    // Opening the device later shows real values; the existing total is the
    // baseline (no phantom gap at the open).
    snapshot.deviceOpen = true;
    snapshot.xrunAvailable = true;
    snapshot.xrunTotal = 4;
    tracker.update (2000, snapshot);
    CHECK (tracker.state().deviceOpen);
    CHECK (cpuLevel (tracker.state()) == Level::ok);
    CHECK (formatLatencyValue (tracker.state()) == "12.3 ms");
    CHECK (formatCpuValue (tracker.state()) == "55%");
    CHECK (tracker.state().xrunCount == 0);
    CHECK (formatXrunValue (tracker.state()) == "0");
}

TEST_CASE ("runtime diagnostics: xrun unavailable is not a fake zero")
{
    using namespace rrs::diagnostics;
    const ScopedUiLanguage en (rrs::UiLanguage::En);

    Tracker tracker;
    Snapshot snapshot;
    snapshot.deviceOpen = true;
    snapshot.latencyMs = 8.4;
    snapshot.cpuPercent = 12.0f;
    snapshot.xrunAvailable = false;
    snapshot.xrunTotal = 0;
    tracker.update (1000, snapshot);

    CHECK_FALSE (tracker.state().xrunAvailable);
    CHECK (xrunLevel (tracker.state()) == Level::unavailable);
    CHECK (formatXrunValue (tracker.state()) == "--");
    CHECK (formatTriad (tracker.state()) == "LAT 8.4 ms | XRUN -- | CPU 12%");
    CHECK_FALSE (formatTriad (tracker.state()).contains ("XRUN 0"));

    // A total changing while unavailable must not surface a count.
    snapshot.xrunTotal = 5;
    tracker.update (1100, snapshot);
    CHECK (tracker.state().xrunCount == 0);
    CHECK (formatXrunValue (tracker.state()) == "--");
}

TEST_CASE ("runtime diagnostics: xrun source mapping, re-baseline and cap (m2/m10)")
{
    using namespace rrs::diagnostics;

    // `xrunReading` maps the raw device counter: no device / negative value
    // (backend without a counter) is unavailable, never a fake 0.
    {
        const auto off = xrunReading (false, 7);
        CHECK_FALSE (off.available);
        CHECK (off.total == 0);

        const auto missing = xrunReading (true, -1);
        CHECK_FALSE (missing.available);
        CHECK (missing.total == 0);

        const auto zero = xrunReading (true, 0);
        CHECK (zero.available);
        CHECK (zero.total == 0);

        const auto some = xrunReading (true, 7);
        CHECK (some.available);
        CHECK (some.total == 7);
    }

    // `xrunAvailable` off -> on RE-BASELINES: the total that accumulated while
    // the source was gone must not appear as a phantom burst.
    {
        Tracker tracker;
        Snapshot snap;
        snap.deviceOpen = true;
        snap.xrunAvailable = true;
        snap.xrunTotal = 5;
        tracker.update (1000, snap);            // baseline 5
        CHECK (tracker.state().xrunCount == 0);

        snap.xrunTotal = 9;
        tracker.update (1100, snap);
        CHECK (tracker.state().xrunCount == 4);
        CHECK (xrunLevel (tracker.state()) == Level::warn);

        snap.xrunAvailable = false;
        tracker.update (1200, snap);
        CHECK (tracker.state().xrunCount == 0);
        CHECK (xrunLevel (tracker.state()) == Level::unavailable);

        snap.xrunAvailable = true;
        snap.xrunTotal = 12;
        tracker.update (1300, snap);            // new baseline 12, no count
        CHECK (tracker.state().xrunCount == 0);
        CHECK (xrunLevel (tracker.state()) == Level::ok);

        snap.xrunTotal = 15;
        tracker.update (1400, snap);
        CHECK (tracker.state().xrunCount == 3);
    }

    // A huge counter jump is clamped to the display cap (no int overflow).
    {
        Tracker tracker;
        Snapshot snap;
        snap.deviceOpen = true;
        snap.xrunAvailable = true;
        snap.xrunTotal = 0;
        tracker.update (1000, snap);

        snap.xrunTotal = std::numeric_limits<int>::max();
        tracker.update (1100, snap);
        CHECK (tracker.state().xrunCount == xrunCountCap);
        CHECK (xrunLevel (tracker.state()) == Level::overload);

        snap.xrunTotal = 0;                     // reset -> baseline, no underflow
        tracker.update (1200, snap);
        CHECK (tracker.state().xrunCount == xrunCountCap);   // window still active

        snap.xrunTotal = std::numeric_limits<int>::max();
        tracker.update (1300, snap);            // clamp again
        CHECK (tracker.state().xrunCount == xrunCountCap);
    }
}

TEST_CASE ("runtime diagnostics: status strip layout at the 1100x820 minimum")
{
    using namespace rrs::status_strip;

    // The 28 px row replaces the old 22 px label; the RecordHud row above stays 18.
    CHECK (height == 28);
    CHECK (recordHudHeight == 18);

    // Window 1100x820: inner width = 1100 - 2*12 = 1076.
    const int triadWidth = 200;
    const int meterWidth = compact::reservedWidth();
    const auto strip = layout (1100 - 24, triadWidth, meterWidth);
    CHECK (strip.showTriad);
    CHECK (strip.showMeter);
    CHECK (strip.meterWidth == meterWidth);
    CHECK (strip.triadWidth == triadWidth);
    CHECK (strip.messageWidth >= minMessageWidth);
    CHECK (strip.messageWidth + strip.triadWidth + strip.meterWidth
           + 2 * (zoneGap + dividerWidth + zoneGap) == 1100 - 24);

    // Vertical budget: inner 796 = title 30 + mainRow + status stack
    // (recordHud 18 + gap 2 + status 28 + gap 4) + action row 32 + gap 8.
    const int innerHeight = 820 - 24;
    const int titleBlock = 26 + 4;
    const int bottomStack = recordHudHeight + recordHudGap + height + statusToActionGap
                            + 32 + 8;
    CHECK (innerHeight - titleBlock - bottomStack >= 400); // arrangement still ample
    CHECK (recordHudGap == 2);
    CHECK (statusToActionGap == 4);
    CHECK (dividerInsetY == 8);

    // Narrow window: the meter stays, the triad drops (message keeps its floor).
    const auto narrow = layout (360, 200, meterWidth);
    CHECK_FALSE (narrow.showTriad);
    CHECK (narrow.showMeter);
    CHECK (narrow.messageWidth >= minMessageWidth);

    // Very narrow: both zones drop; the message keeps the full row.
    const auto tiny = layout (200, 200, meterWidth);
    CHECK_FALSE (tiny.showTriad);
    CHECK_FALSE (tiny.showMeter);
    CHECK (tiny.messageWidth == 200);

    // Zero width is degenerate, never negative.
    const auto zero = layout (0, 200, meterWidth);
    CHECK (zero.messageWidth == 0);
    CHECK_FALSE (zero.showTriad);
    CHECK_FALSE (zero.showMeter);
}

TEST_CASE ("runtime diagnostics: compact input meter shows active channels in L/R pair")
{
    using namespace rrs::status_strip::compact;

    CHECK (reservedWidth() == widthFor (Mode::stereo));
    CHECK (modeFor (false, 8) == Mode::offline);
    // Output-only device (0 active input channels): quiet "--" bar, NOT "Mono".
    CHECK (modeFor (true, 0) == Mode::offline);
    CHECK (modeFor (true, -1) == Mode::offline);
    CHECK (modeFor (true, 1) == Mode::mono);
    CHECK (modeFor (true, 2) == Mode::stereo);
    CHECK (modeFor (true, 8) == Mode::stereo);

    // Stereo pair: two 6x16 bars, inside the 28 px row.
    const auto stereo = layout (10, 0, reservedWidth(), 28, true, 2);
    CHECK (stereo.mode == Mode::stereo);
    CHECK (stereo.count == 2);
    CHECK (stereo.bars[0].w == barWidth);
    CHECK (stereo.bars[1].w == barWidth);
    CHECK (stereo.bars[0].h == barHeight);
    CHECK (stereo.bars[1].h == barHeight);
    CHECK (stereo.bars[0].y >= 0);
    CHECK (stereo.bars[0].y + stereo.bars[0].h <= 28);
    CHECK (stereo.bars[0].x + stereo.bars[0].w <= stereo.bars[1].x);
    CHECK (stereo.labels[0].x + stereo.labels[0].w <= stereo.bars[0].x);
    CHECK (stereo.bars[1].x + stereo.bars[1].w <= 10 + reservedWidth());

    // Mono: one bar, never an L/R pair.
    const auto mono = layout (10, 0, reservedWidth(), 28, true, 1);
    CHECK (mono.mode == Mode::mono);
    CHECK (mono.count == 1);
    CHECK (mono.bars[0].w == barWidth);

    // Offline: one quiet bar, not a pair and not active data.
    const auto offline = layout (10, 0, reservedWidth(), 28, false, 2);
    CHECK (offline.mode == Mode::offline);
    CHECK (offline.count == 1);
    CHECK (offline.bars[0].w == barWidth);
    CHECK (offline.totalWidth < reservedWidth());
}

TEST_CASE ("runtime diagnostics: triad text fits the reserved status strip budget")
{
    using namespace rrs::diagnostics;
    const ScopedUiLanguage en (rrs::UiLanguage::En);

    State state;
    state.deviceOpen = true;
    state.latencyMs = 12.3;
    state.cpuPercent = 23.0f;
    state.xrunCount = 0;
    state.xrunAvailable = false;
    const auto triad = formatTriad (state);
    CHECK (triad == "LAT 12.3 ms | XRUN -- | CPU 23%");

    // The worst-case reserve covers the XRUN cap (4 digits: 9999), a >= 1000 ms
    // latency (9999.9) and 100 % CPU.
    const auto worst = worstCaseState();
    CHECK (worst.xrunCount == xrunCountCap);
    CHECK (worst.cpuPercent == 100);
    CHECK (worst.latencyMs >= 1000.0);
    const auto worstText = formatTriad (worst);
    CHECK (worstText.contains ("9999"));
    CHECK (worstText.contains ("100%"));

    const auto mono = brand::monoRegular (11.0f);
    const auto worstWidth = juce::GlyphArrangement::getStringWidthInt (mono, worstText);
    // At the 1100 px minimum (1076 px inner) the worst-case triad still leaves
    // the message floor and the compact meter room.
    CHECK (worstWidth + 2 * (status_strip::zoneGap + status_strip::dividerWidth
                             + status_strip::zoneGap)
           + status_strip::compact::reservedWidth()
           + status_strip::minMessageWidth <= 1100 - 24);

    // Tooltips stay inside the 360 px budget at uiRegular 12 (like the existing
    // tooltip budget test), INCLUDING the composed unavailable-XRUN tooltip the
    // status strip returns when the counter is not exposed.
    const auto tipFont = brand::uiRegular (12.0f);
    const auto composedTip = tr (TextKey::Diag_Tooltip) + " - "
                             + tr (TextKey::Diag_XrunUnavailableTooltip);
    for (auto key : { TextKey::Diag_Tooltip, TextKey::Diag_OfflineTooltip,
                      TextKey::Diag_XrunUnavailableTooltip, TextKey::Diag_MeterTooltip })
        CHECK (juce::GlyphArrangement::getStringWidthInt (tipFont, tr (key)) <= 360);
    CHECK (juce::GlyphArrangement::getStringWidthInt (tipFont, composedTip) <= 360);

    const ScopedUiLanguage ru (rrs::UiLanguage::Ru);
    for (auto key : { TextKey::Diag_Latency, TextKey::Diag_Xrun, TextKey::Diag_Cpu,
                      TextKey::Diag_Separator, TextKey::Diag_ValueUnavailable,
                      TextKey::Diag_Tooltip, TextKey::Diag_OfflineTooltip,
                      TextKey::Diag_XrunUnavailableTooltip, TextKey::Diag_MeterTooltip })
        CHECK (juce::GlyphArrangement::getStringWidthInt (tipFont, tr (key)) <= 360);
    const auto composedRu = tr (TextKey::Diag_Tooltip) + " - "
                            + tr (TextKey::Diag_XrunUnavailableTooltip);
    CHECK (juce::GlyphArrangement::getStringWidthInt (tipFont, composedRu) <= 360);

    // The RU triad keeps the same placeholders and the same structure.
    CHECK (formatTriad (state) == triad);
}

//==============================================================================
// Epic 8 phase 5a (E8-5.1): the loop range is a pure, header-only model shared
// by `Session` (validation/normalisation before `TransportControl::setLoopRange`)
// and the timeline's 6 px loop band (phase 5b). Ordered, clamped to the
// timeline, minimum duration 0.1 s, never inverted by a resize/move.
TEST_CASE ("loop range: ordered range and minimum duration")
{
    using namespace rrs::looprange;

    CHECK (minDurationSeconds == doctest::Approx (0.1));

    // Reversed input is ordered; the clamp is to `[0, maxEnd]`.
    auto r = clampToTimeline (6.0, 2.0, 10.0);
    CHECK (r.start == doctest::Approx (2.0));
    CHECK (r.end == doctest::Approx (6.0));
    CHECK (isUsable (r));
    CHECK (isValid (r, 10.0));

    r = clampToTimeline (-3.0, 12.0, 10.0);
    CHECK (r.start == doctest::Approx (0.0));
    CHECK (r.end == doctest::Approx (10.0));

    // A request shorter than the minimum grows to 0.1 s...
    r = clampToTimeline (4.0, 4.01, 10.0);
    CHECK (r.start == doctest::Approx (4.0));
    CHECK (r.end == doctest::Approx (4.1));
    CHECK (isValid (r, 10.0));

    // ...degenerate point in the middle grows right, same as a tiny span.
    r = clampToTimeline (5.0, 5.0, 10.0);
    CHECK (r.start == doctest::Approx (5.0));
    CHECK (r.end == doctest::Approx (5.1));

    // At the timeline edge it grows LEFT instead (never past maxEnd).
    r = clampToTimeline (9.95, 10.0, 10.0);
    CHECK (r.start == doctest::Approx (9.9));
    CHECK (r.end == doctest::Approx (10.0));
    r = clampToTimeline (10.0, 10.0, 10.0);
    CHECK (r.start == doctest::Approx (9.9));
    CHECK (r.end == doctest::Approx (10.0));

    // A range entirely outside the timeline is refused (empty, invalid) — not
    // collapsed into a tiny loop at the edge.
    r = clampToTimeline (20.0, 25.0, 10.0);
    CHECK_FALSE (isUsable (r));
    CHECK_FALSE (isValid (r, 10.0));
    r = clampToTimeline (-5.0, -1.0, 10.0);
    CHECK_FALSE (isUsable (r));

    // Non-finite input is refused; a timeline too short for the minimum too.
    CHECK_FALSE (isUsable (clampToTimeline (std::numeric_limits<double>::quiet_NaN(), 1.0, 10.0)));
    CHECK_FALSE (isUsable (clampToTimeline (0.0, std::numeric_limits<double>::infinity(), 10.0)));
    CHECK_FALSE (isUsable (clampToTimeline (0.0, 0.05, 0.05)));

    // Default (empty) range is not enable-able.
    CHECK_FALSE (isUsable (LoopRange {}));
    CHECK (isUsable (LoopRange { 1.0, 2.0 }));
    CHECK (isValid (LoopRange { 1.0, 2.0 }, 10.0));
    CHECK_FALSE (isValid (LoopRange { 1.0, 2.0 }, 1.5));
    CHECK_FALSE (isValid (LoopRange { 1.0, 1.05 }, 10.0));
    CHECK_FALSE (isUsable (LoopRange { -1.0, 2.0 }));

    CHECK (ordered (3.0, 1.0).start == doctest::Approx (1.0));
    CHECK (ordered (3.0, 1.0).end == doctest::Approx (3.0));
    CHECK_FALSE (isUsable (ordered (std::numeric_limits<double>::quiet_NaN(), 1.0)));
}

TEST_CASE ("loop range: creates, resizes and moves without inversion")
{
    using namespace rrs::looprange;

    const LoopRange base { 2.0, 5.0 };

    // Resize start: dragged past the end -> stops 0.1 s before it; negative -> 0.
    auto r = resizeStart (base, 9.0, 10.0);
    CHECK (r.start == doctest::Approx (4.9));
    CHECK (r.end == doctest::Approx (5.0));
    CHECK (isUsable (r));
    r = resizeStart (base, -4.0, 10.0);
    CHECK (r.start == doctest::Approx (0.0));
    CHECK (r.end == doctest::Approx (5.0));
    r = resizeStart (base, 3.25, 10.0);
    CHECK (r.start == doctest::Approx (3.25));
    CHECK (r.end == doctest::Approx (5.0));
    // Non-finite input leaves the range unchanged.
    r = resizeStart (base, std::numeric_limits<double>::quiet_NaN(), 10.0);
    CHECK (r.start == doctest::Approx (2.0));
    CHECK (r.end == doctest::Approx (5.0));

    // Resize end: dragged before the start -> stops 0.1 s after it; past the
    // timeline -> maxEnd.
    r = resizeEnd (base, 1.0, 10.0);
    CHECK (r.start == doctest::Approx (2.0));
    CHECK (r.end == doctest::Approx (2.1));
    CHECK (isUsable (r));
    r = resizeEnd (base, 99.0, 10.0);
    CHECK (r.end == doctest::Approx (10.0));
    r = resizeEnd (base, 7.5, 10.0);
    CHECK (r.start == doctest::Approx (2.0));
    CHECK (r.end == doctest::Approx (7.5));

    // Move keeps the length and stays inside `[0, maxEnd]`.
    r = move (base, 100.0, 10.0);
    CHECK (r.start == doctest::Approx (7.0));
    CHECK (r.end == doctest::Approx (10.0));
    CHECK (length (r) == doctest::Approx (3.0));
    r = move (base, -100.0, 10.0);
    CHECK (r.start == doctest::Approx (0.0));
    CHECK (r.end == doctest::Approx (3.0));
    CHECK (length (r) == doctest::Approx (3.0));
    r = move (base, 1.5, 10.0);
    CHECK (r.start == doctest::Approx (3.5));
    CHECK (r.end == doctest::Approx (6.5));

    // Move never shrinks a too-short range into inversion: it enforces the
    // minimum duration and clamps to the timeline.
    r = move (LoopRange { 1.0, 1.02 }, 0.5, 10.0);
    CHECK (length (r) == doctest::Approx (minDurationSeconds));
    CHECK (r.start == doctest::Approx (1.5));
    CHECK (r.end == doctest::Approx (1.6));

    // Non-finite fields in the stored range are sanitised (never propagate NaN).
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    auto nanRange = resizeStart (LoopRange { nan, 4.0 }, 1.0, 10.0);
    CHECK (nanRange.start == doctest::Approx (1.0));
    CHECK (nanRange.end == doctest::Approx (4.0));
    nanRange = resizeStart (LoopRange { 1.0, nan }, 0.5, 10.0);
    CHECK (std::isfinite (nanRange.start));
    CHECK (std::isfinite (nanRange.end));
    CHECK (nanRange.end >= nanRange.start);
    nanRange = resizeStart (base, nan, 10.0);              // non-finite drag value: no move
    CHECK (nanRange.start == doctest::Approx (2.0));
    CHECK (nanRange.end == doctest::Approx (5.0));
    nanRange = resizeEnd (LoopRange { nan, 3.0 }, 5.0, 10.0);
    CHECK (nanRange.start == doctest::Approx (0.0));
    CHECK (nanRange.end == doctest::Approx (5.0));
    nanRange = resizeEnd (LoopRange { 2.0, nan }, 5.0, 10.0);
    CHECK (nanRange.start == doctest::Approx (2.0));
    CHECK (nanRange.end == doctest::Approx (5.0));
    nanRange = resizeEnd (base, nan, 10.0);                // non-finite drag value: no move
    CHECK (nanRange.start == doctest::Approx (2.0));
    CHECK (nanRange.end == doctest::Approx (5.0));
    nanRange = move (LoopRange { nan, nan }, 1.0, 10.0);
    CHECK (std::isfinite (nanRange.start));
    CHECK (std::isfinite (nanRange.end));
    CHECK (nanRange.start == doctest::Approx (1.0));
    CHECK (nanRange.end == doctest::Approx (1.1));
    nanRange = move (base, nan, 10.0);                     // non-finite delta: no move
    CHECK (nanRange.start == doctest::Approx (2.0));
    CHECK (nanRange.end == doctest::Approx (5.0));

    // Non-finite / non-positive maxEnd yields the empty range (never NaN).
    CHECK_FALSE (isUsable (resizeStart (base, 1.0, nan)));
    CHECK_FALSE (isUsable (resizeStart (base, 1.0, 0.0)));
    CHECK_FALSE (isUsable (resizeEnd (base, 3.0, nan)));
    CHECK_FALSE (isUsable (resizeEnd (base, 3.0, -1.0)));
    CHECK_FALSE (isUsable (move (base, 1.0, nan)));
    CHECK_FALSE (isUsable (move (base, 1.0, 0.0)));

    // A timeline shorter than the minimum duration cannot hold 0.1 s: the resize
    // and move still keep the range inside [0, maxEnd] and never invert it.
    const auto tiny = 0.05;
    auto tinyRange = resizeStart (LoopRange { 0.0, 0.05 }, 1.0, tiny);
    CHECK (tinyRange.start == doctest::Approx (0.0));
    CHECK (tinyRange.end == doctest::Approx (tiny));
    tinyRange = resizeEnd (LoopRange { 0.01, 0.02 }, 1.0, tiny);
    CHECK (tinyRange.start == doctest::Approx (0.01));
    CHECK (tinyRange.end == doctest::Approx (tiny));
    CHECK (tinyRange.end >= tinyRange.start);
    tinyRange = resizeEnd (LoopRange { 0.04, 0.05 }, -1.0, tiny);
    CHECK (tinyRange.start == doctest::Approx (0.04));
    CHECK (tinyRange.end >= tinyRange.start);
    tinyRange = move (LoopRange { 0.01, 0.03 }, 1.0, tiny);
    CHECK (tinyRange.start == doctest::Approx (0.0));
    CHECK (tinyRange.end == doctest::Approx (tiny));
    CHECK (tinyRange.end >= tinyRange.start);
    // clampToTimeline refuses a timeline that cannot hold the minimum at all.
    CHECK_FALSE (isUsable (clampToTimeline (0.0, 0.02, tiny)));

    // Hit-test: the nearer edge wins within the tolerance, inside = move.
    CHECK (hitTest (base, 2.01, 0.05) == Handle::start);
    CHECK (hitTest (base, 4.99, 0.05) == Handle::end);
    CHECK (hitTest (base, 3.0, 0.05) == Handle::move);
    CHECK (hitTest (base, 0.0, 0.05) == Handle::none);
    CHECK (hitTest (base, 8.0, 0.05) == Handle::none);
    // Non-positive tolerance disables the edge grab.
    CHECK (hitTest (base, 2.0, 0.0) == Handle::none);
    // Nearest of two overlapping edge zones on a tiny range.
    CHECK (hitTest (LoopRange { 2.0, 2.2 }, 2.05, 0.1) == Handle::start);
    CHECK (hitTest (LoopRange { 2.0, 2.2 }, 2.16, 0.1) == Handle::end);
}

TEST_CASE ("loop range: engine refusal messages have EN/RU catalog entries")
{
    using namespace rrs;

    const ScopedUiLanguage ru (UiLanguage::Ru);

    CHECK (localizeEngineMessage ("Set a loop range first.")
           == uiText (TextKey::Engine_LoopNoRange, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("The loop range must be finite.")
           == uiText (TextKey::Engine_LoopRangeNotFinite, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("The loop range must be inside the timeline.")
           == uiText (TextKey::Engine_LoopRangeOutside, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Cannot change loop range or loop playback while recording. Stop the take first.")
           == uiText (TextKey::Engine_LoopWhileRecording, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Loop range and loop playback are not available in a concert recording session.")
           == uiText (TextKey::Engine_LoopInConcertTake, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("To record in loop mode, the length of loop must be greater than 2 seconds.")
           == uiText (TextKey::Engine_RecordLoopTooShort, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Recording can be done in either loop mode or punch in/out mode, but not both at the same time!")
           == uiText (TextKey::Engine_RecordLoopPunchConflict, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Stop loop playback before recording. Loop recording is not available yet.")
           == uiText (TextKey::Engine_RecordWhileLooping, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("The audio engine refused to start recording.")
           == uiText (TextKey::Engine_RecordRefused, UiLanguage::Ru));

    // Loop band strings exist in both languages (no empty keys).
    for (const auto key : { TextKey::Timeline_LoopBandTooltip, TextKey::Timeline_LoopMenuHeader,
                            TextKey::Timeline_LoopMenuEnable, TextKey::Timeline_LoopMenuDisable,
                            TextKey::Timeline_LoopMenuClear, TextKey::Timeline_LoopStatusOn,
                            TextKey::Timeline_LoopStatusOff, TextKey::Timeline_LoopStatusCleared })
    {
        CHECK (uiText (key, UiLanguage::En).isNotEmpty());
        CHECK (uiText (key, UiLanguage::Ru).isNotEmpty());
    }

    // The A/B action dictionary localises the two loop actions.
    const auto abRange = localizeEngineMessage ("Cannot change the loop range while an A/B measurement is running.");
    CHECK (containsCyrillic (abRange));
    CHECK (abRange.contains (juce::String::fromUTF8 ("loop-диапазон")));

    const auto abPlayback = localizeEngineMessage ("Cannot change loop playback while an A/B measurement is running.");
    CHECK (containsCyrillic (abPlayback));
    CHECK (abPlayback.contains (juce::String::fromUTF8 ("воспроизведение по кругу")));
}

//==============================================================================
// Epic 8 phase 5b (E8-5b): the timeline's 6 px loop band — geometry and pure
// gesture priority (band vs scrub / Shift selection / marker / zoom / snap).
TEST_CASE ("loop band: geometry uses the 6 px strip and 8 px handles")
{
    using namespace rrs;
    using namespace rrs::loopband;

    const juce::Rectangle<int> bounds (0, 0, 800, 28);
    const timeline_view::Window window { 0.0, 30.0 };
    const looprange::LoopRange range { 6.0, 15.0 };

    // The strip is 2 px inset from the top and exactly 6 px tall; horizontally it
    // lives inside the mapping inset.
    const auto row = bandRow (bounds);
    CHECK (row.getY() == 2);
    CHECK (row.getHeight() == 6);
    CHECK (row.getX() == timeline_view::hInset);
    CHECK (row.getRight() == bounds.getRight() - timeline_view::hInset);
    CHECK (inBandRow (bounds, { 300, 2 }));
    CHECK (inBandRow (bounds, { 300, 7 }));
    CHECK_FALSE (inBandRow (bounds, { 300, 1 }));
    CHECK_FALSE (inBandRow (bounds, { 300, 8 }));
    CHECK_FALSE (inBandRow (bounds, { 0, 4 }));       // outside the mapping inset

    const auto geometry = layout (range, window, bounds);
    REQUIRE (geometry.visible);
    CHECK (geometry.band.getY() == bounds.getY() + bandInsetTop);
    CHECK (geometry.band.getHeight() == bandHeight);
    CHECK (geometry.startX == timeline_view::xForTime (6.0, window, bounds));
    CHECK (geometry.endX == timeline_view::xForTime (15.0, window, bounds));
    CHECK (geometry.band.getX() == geometry.startX);
    CHECK (geometry.band.getWidth() == geometry.endX - geometry.startX);

    // Handles are 8x8 visual triangles centred on the edges (1 px above/below the
    // 6 px strip; gestures are still restricted to the strip rows).
    CHECK (geometry.startHandle.getWidth() == handleSize);
    CHECK (geometry.startHandle.getHeight() == handleSize);
    CHECK (geometry.startHandle.getY() == 1);
    CHECK (geometry.startHandle.getCentreX() == geometry.startX);
    CHECK (geometry.endHandle.getCentreX() == geometry.endX);

    const auto triangle = handleTriangle (geometry.startHandle);
    CHECK (triangle.getBounds().getX() == doctest::Approx ((float) geometry.startHandle.getX()));
    CHECK (triangle.getBounds().getY() == doctest::Approx ((float) geometry.startHandle.getY()));
    CHECK (triangle.getBounds().getWidth() == doctest::Approx ((float) handleSize));
    CHECK (triangle.getBounds().getHeight() == doctest::Approx ((float) handleSize));

    // A range at the very left edge clamps its start handle inside the mapping.
    const auto atZero = layout ({ 0.0, 2.0 }, window, bounds);
    REQUIRE (atZero.visible);
    CHECK (atZero.startHandle.getX() == timeline_view::hInset);

    // Unusable / entirely off-screen ranges paint nothing (never pinned to an edge).
    CHECK_FALSE (layout ({}, window, bounds).visible);
    CHECK_FALSE (layout ({ 5.0, 5.02 }, window, bounds).visible);
    CHECK_FALSE (layout ({ 100.0, 120.0 }, window, bounds).visible);
    CHECK_FALSE (layout ({ 6.0, 15.0 }, window, juce::Rectangle<int> (0, 0, 800, 7)).visible);

    // A range partly visible is clamped to the strip.
    const auto partial = layout ({ 28.0, 40.0 }, window, bounds);
    REQUIRE (partial.visible);
    CHECK (partial.band.getRight() <= bounds.getRight() - timeline_view::hInset);
}

TEST_CASE ("loop band: gesture priority (band vs scrub / Shift / marker / controls)")
{
    using namespace rrs;
    using namespace rrs::loopband;

    const juce::Rectangle<int> bounds (0, 0, 800, 28);
    const timeline_view::Window window { 0.0, 30.0 };
    const looprange::LoopRange range { 6.0, 15.0 };
    const auto geometry = layout (range, window, bounds);
    REQUIRE (geometry.visible);

    auto makeContext = [&] (juce::Point<int> position)
    {
        GestureContext context;
        context.position = position;
        context.bounds = bounds;
        context.window = window;
        context.range = range;
        context.enabled = true;
        context.hasEdit = true;
        context.hasLoopRange = true;
        return context;
    };

    const auto bandY = 4;

    // Band body click = toggle; handles = resize; Alt on either = move.
    auto context = makeContext ({ 300, bandY });
    CHECK (resolveGesture (context) == Owner::bandToggle);
    context.altDown = true;
    CHECK (resolveGesture (context) == Owner::bandMove);
    context.altDown = false;

    context = makeContext ({ geometry.startX, bandY });
    CHECK (resolveGesture (context) == Owner::bandResizeStart);
    context.altDown = true;
    CHECK (resolveGesture (context) == Owner::bandMove);
    context.altDown = false;

    context = makeContext ({ geometry.endX, bandY });
    CHECK (resolveGesture (context) == Owner::bandResizeEnd);
    context.altDown = true;
    CHECK (resolveGesture (context) == Owner::bandMove);
    context.altDown = false;

    // Handle hit zone: 8 px visual + 4 px slop horizontally; outside it the body
    // is toggle or the empty strip creates a new range.
    context = makeContext ({ geometry.startX + handleHitHalfWidth, bandY });
    CHECK (resolveGesture (context) == Owner::bandResizeStart);
    context = makeContext ({ geometry.endX - handleHitHalfWidth, bandY });
    CHECK (resolveGesture (context) == Owner::bandResizeEnd);
    context = makeContext ({ geometry.endX + handleHitHalfWidth + 1, bandY });
    CHECK (resolveGesture (context) == Owner::bandCreate);
    context = makeContext ({ geometry.startX - handleHitHalfWidth - 1, bandY });
    CHECK (resolveGesture (context) == Owner::bandCreate);

    // A short range (< 2 * handle hit half-width) splits the combined handle
    // zone at its midpoint: left = resize start, right = resize end, no toggle.
    const looprange::LoopRange tiny { 6.0, 6.2 };
    const auto tinyGeometry = layout (tiny, window, bounds);
    REQUIRE (tinyGeometry.visible);
    CHECK (tinyGeometry.endX - tinyGeometry.startX < 2 * handleHitHalfWidth);
    auto tinyContext = makeContext ({ tinyGeometry.startX + 1, bandY });
    tinyContext.range = tiny;
    CHECK (resolveGesture (tinyContext) == Owner::bandResizeStart);
    tinyContext.position.x = tinyGeometry.endX - 1;
    CHECK (resolveGesture (tinyContext) == Owner::bandResizeEnd);
    tinyContext.position.x = (tinyGeometry.startX + tinyGeometry.endX) / 2;
    CHECK (resolveGesture (tinyContext) == Owner::bandResizeStart);
    tinyContext.position.x = (tinyGeometry.startX + tinyGeometry.endX) / 2 + 1;
    CHECK (resolveGesture (tinyContext) == Owner::bandResizeEnd);
    tinyContext.position.x = tinyGeometry.endX;
    CHECK (resolveGesture (tinyContext) == Owner::bandResizeEnd);
    // Handle rows (y 1..8) are valid for the split too.
    tinyContext.position = { tinyGeometry.startX, 1 };
    CHECK (resolveGesture (tinyContext) == Owner::bandResizeStart);
    tinyContext.position = { tinyGeometry.endX, 8 };
    CHECK (resolveGesture (tinyContext) == Owner::bandResizeEnd);
    // No toggle anywhere on a short range: only resize / Alt-move.
    tinyContext.position = { tinyGeometry.startX + 1, bandY };
    tinyContext.altDown = true;
    CHECK (resolveGesture (tinyContext) == Owner::bandMove);
    tinyContext.altDown = false;
    // Outside the combined zone is empty strip -> create.
    tinyContext.position = { tinyGeometry.endX + handleHitHalfWidth + 4, bandY };
    CHECK (resolveGesture (tinyContext) == Owner::bandCreate);

    // Handle hit rows cover the 8x8 visual triangle (y 1..8), not only the 6 px
    // strip: 1 px above/below the strip still resizes when ON the handle, but
    // never creates/toggles away from the handle.
    context = makeContext ({ geometry.startX, 1 });
    CHECK (resolveGesture (context) == Owner::bandResizeStart);
    context = makeContext ({ geometry.startX, 8 });
    CHECK (resolveGesture (context) == Owner::bandResizeStart);
    context = makeContext ({ geometry.endX, 1 });
    CHECK (resolveGesture (context) == Owner::bandResizeEnd);
    context = makeContext ({ geometry.endX, 8 });
    CHECK (resolveGesture (context) == Owner::bandResizeEnd);
    context = makeContext ({ geometry.startX, 0 });
    CHECK (resolveGesture (context) == Owner::scrub);
    context = makeContext ({ geometry.startX, 9 });
    CHECK (resolveGesture (context) == Owner::scrub);

    // Empty strip (outside the range) creates; with no range the whole strip creates.
    context = makeContext ({ geometry.endX + 40, bandY });
    CHECK (resolveGesture (context) == Owner::bandCreate);
    context = makeContext ({ 300, bandY });
    context.hasLoopRange = false;
    context.range = {};
    CHECK (resolveGesture (context) == Owner::bandCreate);

    // Alt outside the band keeps the old scrub/marker owner (nothing special).
    context = makeContext ({ 300, 12 });
    context.altDown = true;
    CHECK (resolveGesture (context) == Owner::scrub);
    context.altDown = false;

    // Gestures on the band body stay in the 6 px strip: 1 px above / below is
    // not the band (unless it is a handle row — covered above).
    context = makeContext ({ 300, 1 });
    CHECK (resolveGesture (context) == Owner::scrub);
    context = makeContext ({ 300, 8 });
    CHECK (resolveGesture (context) == Owner::scrub);

    // Shift wins in the band too (export selection never broken).
    context = makeContext ({ 300, bandY });
    context.shiftDown = true;
    CHECK (resolveGesture (context) == Owner::selection);
    context.shiftDown = false;

    // A marker flag wins over the band BODY/create/toggle inside the strip;
    // the loop HANDLE zones still win over the marker; outside the strip the
    // marker is unchanged.
    context = makeContext ({ 100, bandY });          // empty strip (create zone)
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::marker);
    context = makeContext ({ 300, bandY });          // band body (toggle zone)
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::marker);
    context.altDown = true;
    CHECK (resolveGesture (context) == Owner::marker); // Alt-move body also yields
    context.altDown = false;
    context = makeContext ({ geometry.startX, bandY });
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::bandResizeStart);
    context = makeContext ({ geometry.endX, bandY });
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::bandResizeEnd);
    context = makeContext ({ geometry.startX, 1 });
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::bandResizeStart);
    context = makeContext ({ geometry.endX, 8 });
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::bandResizeEnd);
    context = makeContext ({ 300, 12 });
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::marker);
    // No range: a marker in the strip still beats band create.
    context = makeContext ({ 300, bandY });
    context.hasLoopRange = false;
    context.range = {};
    context.markerHit = true;
    CHECK (resolveGesture (context) == Owner::marker);
    context.markerHit = false;
    CHECK (resolveGesture (context) == Owner::bandCreate);

    // Right-cluster controls win over the band (their rects overlap the strip).
    const auto controlsLayout = ruler_controls::layout (bounds);
    REQUIRE (controlsLayout.valid);
    context = makeContext ({ controlsLayout.zoomIn.getCentreX(), controlsLayout.zoomIn.getY() });
    CHECK (resolveGesture (context) == Owner::zoomControls);
    context = makeContext ({ controlsLayout.zoomOut.getCentreX(), controlsLayout.zoomOut.getY() });
    CHECK (resolveGesture (context) == Owner::zoomControls);
    REQUIRE (! controlsLayout.snap.isEmpty());
    context = makeContext ({ controlsLayout.snap.getCentreX(), controlsLayout.snap.getY() });
    CHECK (resolveGesture (context) == Owner::snapChip);

    // Disabled ruler / no edit owns nothing (the ruler's fallback path handles it).
    context = makeContext ({ 300, bandY });
    context.enabled = false;
    CHECK (resolveGesture (context) == Owner::none);
    context = makeContext ({ 300, bandY });
    context.hasEdit = false;
    CHECK (resolveGesture (context) == Owner::none);

    // A ruler too narrow for the controls: no control owner, band still works.
    const juce::Rectangle<int> narrow (0, 0, 100, 28);
    GestureContext narrowContext;
    narrowContext.position = { 50, bandY };
    narrowContext.bounds = narrow;
    narrowContext.window = window;
    narrowContext.range = range;
    narrowContext.hasLoopRange = false;
    CHECK (resolveGesture (narrowContext) == Owner::bandCreate);
}

TEST_CASE ("loop band: right-click menu state hides with nothing to act on")
{
    using namespace rrs::loopband;

    // Neither a range nor loop playback: no menu at all (items disabled).
    const auto none = loopMenuState (false, false);
    CHECK_FALSE (none.visible);
    CHECK_FALSE (none.toggleEnabled);
    CHECK_FALSE (none.clearEnabled);

    // A range (even with loop playback off): menu shows, toggle and clear enabled.
    const auto rangeOnly = loopMenuState (true, false);
    CHECK (rangeOnly.visible);
    CHECK (rangeOnly.toggleEnabled);
    CHECK (rangeOnly.clearEnabled);

    // Defensive: looping on without a usable range still allows turning it off.
    const auto loopingOnly = loopMenuState (false, true);
    CHECK (loopingOnly.visible);
    CHECK (loopingOnly.toggleEnabled);
    CHECK (loopingOnly.clearEnabled);

    const auto both = loopMenuState (true, true);
    CHECK (both.visible);
    CHECK (both.toggleEnabled);
    CHECK (both.clearEnabled);
}

//==============================================================================
// Epic 8 phase 5c (E8-5c): punch-in/out plan and predicates (pure).
TEST_CASE ("punch plan: splits at in/out and mutes only the window")
{
    using namespace rrs;
    using namespace rrs::punch;

    const looprange::LoopRange window { 2.0, 5.0 };

    // One clip spanning both edges: split at 2.0 and 5.0, the clip is muted.
    auto plan = planPunchWindow ({ { 0, 0.0, 8.0 } }, window, 0.001);
    REQUIRE (plan.splitTimes.size() == 2);
    CHECK (plan.splitTimes[0] == doctest::Approx (2.0));
    CHECK (plan.splitTimes[1] == doctest::Approx (5.0));
    CHECK (plan.muteClipIndices == std::vector<int> { 0 });

    // A clip entirely inside the window: no split, muted as-is.
    plan = planPunchWindow ({ { 3, 2.2, 4.8 } }, window, 0.001);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices == std::vector<int> { 3 });

    // A clip straddling only the in edge / only the out edge: one split each.
    plan = planPunchWindow ({ { 0, 1.0, 3.5 } }, window, 0.001);
    REQUIRE (plan.splitTimes.size() == 1);
    CHECK (plan.splitTimes[0] == doctest::Approx (2.0));
    CHECK (plan.muteClipIndices == std::vector<int> { 0 });

    plan = planPunchWindow ({ { 0, 4.0, 7.0 } }, window, 0.001);
    REQUIRE (plan.splitTimes.size() == 1);
    CHECK (plan.splitTimes[0] == doctest::Approx (5.0));
    CHECK (plan.muteClipIndices == std::vector<int> { 0 });

    // Two clips: split times are sorted/unique, indices follow the input order
    // (each overlapping clip is listed once).
    plan = planPunchWindow ({ { 5, 0.0, 2.5 }, { 2, 4.5, 8.0 } }, window, 0.001);
    REQUIRE (plan.splitTimes.size() == 2);
    CHECK (plan.splitTimes[0] == doctest::Approx (2.0));
    CHECK (plan.splitTimes[1] == doctest::Approx (5.0));
    CHECK (plan.muteClipIndices == std::vector<int> { 5, 2 });

    // Unusable window / non-finite clip data: empty plan, no crash.
    CHECK (planPunchWindow ({ { 0, 0.0, 8.0 } }, {}, 0.001).splitTimes.empty());
    CHECK (planPunchWindow ({ { 0, 0.0, 8.0 } }, {}, 0.001).muteClipIndices.empty());
    CHECK (planPunchWindow ({ { 0, 0.0, 8.0 } },
                            { std::numeric_limits<double>::quiet_NaN(), 5.0 }, 0.001)
               .muteClipIndices.empty());
    CHECK (planPunchWindow ({ { 0, std::numeric_limits<double>::quiet_NaN(), 8.0 } },
                            window, 0.001)
               .splitTimes.empty());

    // Reversed window input is ordered before planning.
    plan = planPunchWindow ({ { 0, 0.0, 8.0 } }, { 5.0, 2.0 }, 0.001);
    REQUIRE (plan.splitTimes.size() == 2);
    CHECK (plan.splitTimes[0] == doctest::Approx (2.0));
    CHECK (plan.splitTimes[1] == doctest::Approx (5.0));
}

TEST_CASE ("punch plan: clips outside or touching boundaries are untouched")
{
    using namespace rrs;
    using namespace rrs::punch;

    const looprange::LoopRange window { 2.0, 5.0 };

    // Clip ending exactly at the window start / starting at the window end:
    // touching is not overlapping (strict comparison, same as the engine).
    auto plan = planPunchWindow ({ { 0, 0.0, 2.0 } }, window, 0.001);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices.empty());

    plan = planPunchWindow ({ { 1, 5.0, 8.0 } }, window, 0.001);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices.empty());

    // Clips entirely before/after the window.
    plan = planPunchWindow ({ { 0, 0.0, 1.0 }, { 1, 6.0, 9.0 } }, window, 0.001);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices.empty());

    // A clip whose edges are exactly the window edges: muted, no split.
    plan = planPunchWindow ({ { 2, 2.0, 5.0 } }, window, 0.001);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices == std::vector<int> { 2 });

    // A split that would leave a piece shorter than minClipSeconds is skipped
    // (the overlapping clip is muted whole instead of splitting a sliver off).
    plan = planPunchWindow ({ { 0, 0.0, 2.005 } }, window, 0.01);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices == std::vector<int> { 0 });

    plan = planPunchWindow ({ { 0, 0.0, 2.05 } }, window, 0.01);
    REQUIRE (plan.splitTimes.size() == 1);
    CHECK (plan.splitTimes[0] == doctest::Approx (2.0));

    plan = planPunchWindow ({ { 0, 4.995, 8.0 } }, window, 0.01);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices == std::vector<int> { 0 });

    // Zero/negative-length clips are ignored.
    plan = planPunchWindow ({ { 0, 3.0, 3.0 }, { 1, 4.0, 3.0 } }, window, 0.001);
    CHECK (plan.splitTimes.empty());
    CHECK (plan.muteClipIndices.empty());

    // Overlap predicate itself: strict at both boundaries.
    CHECK (clipOverlapsWindow ({ 0, 0.0, 8.0 }, window));
    CHECK_FALSE (clipOverlapsWindow ({ 0, 0.0, 2.0 }, window));
    CHECK_FALSE (clipOverlapsWindow ({ 0, 5.0, 8.0 }, window));
    CHECK (clipOverlapsWindow ({ 0, 1.999, 2.0 }, window) == false);
    CHECK (clipOverlapsWindow ({ 0, 1.9, 2.001 }, window));
}

TEST_CASE ("punch plan: min window and dead zone predicates")
{
    using namespace rrs;
    using namespace rrs::punch;

    CHECK (minWindowSeconds == doctest::Approx (1.0));
    CHECK (engineDeadZoneSeconds == doctest::Approx (0.5));
    CHECK (engineRewindSeconds == doctest::Approx (1.0));
    CHECK (engineRewindThresholdSeconds == doctest::Approx (0.1));

    // Window usability: loop-range usable AND >= 1.0 s by default.
    CHECK (punchWindowUsable ({ 2.0, 3.0 }));
    CHECK (punchWindowUsable ({ 2.0, 5.0 }));
    CHECK_FALSE (punchWindowUsable ({ 2.0, 2.99 }));
    CHECK_FALSE (punchWindowUsable ({ 2.0, 2.5 }));       // loop-usable, punch too short
    CHECK (punchWindowUsable ({ 2.0, 2.5 }, 0.5));        // explicit shorter minimum
    CHECK_FALSE (punchWindowUsable ({}));
    CHECK_FALSE (punchWindowUsable ({ 5.0, 2.0 }));
    CHECK_FALSE (punchWindowUsable (
        { 2.0, 2.0 + std::numeric_limits<double>::quiet_NaN() }));

    const looprange::LoopRange win { 2.0, 5.0 };

    // Dead zone = [loopEnd - 0.5, loopEnd + 0.1); before it = record as-is.
    CHECK (punchCursorZone (0.0, win) == CursorZone::beforeWindow);
    CHECK (punchCursorZone (2.0, win) == CursorZone::beforeWindow);
    CHECK (punchCursorZone (3.0, win) == CursorZone::beforeWindow);
    CHECK (punchCursorZone (4.49, win) == CursorZone::beforeWindow);
    CHECK (punchCursorZone (4.5, win) == CursorZone::deadZone);
    CHECK (punchDeadZone (4.5, win));
    CHECK (punchDeadZone (4.6, win));
    CHECK (punchDeadZone (5.0, win));
    CHECK (punchDeadZone (5.05, win));
    CHECK (punchDeadZone (5.0999, win));
    CHECK_FALSE (punchDeadZone (5.1, win));
    CHECK (punchCursorZone (5.1, win) == CursorZone::rewind);
    CHECK (punchCursorZone (6.0, win) == CursorZone::rewind);

    // Resolved start: cursor kept before the dead zone; rewind to loopStart - 1.0
    // at/past loopEnd + 0.1; clamped at 0; non-finite sanitised.
    CHECK (punchResolvedStart (0.0, win) == doctest::Approx (0.0));
    CHECK (punchResolvedStart (3.0, win) == doctest::Approx (3.0));
    CHECK (punchResolvedStart (4.4, win) == doctest::Approx (4.4));
    CHECK (punchResolvedStart (5.1, win) == doctest::Approx (1.0));
    CHECK (punchResolvedStart (6.0, win) == doctest::Approx (1.0));
    CHECK (punchResolvedStart (0.0, win, true) == doctest::Approx (1.0));
    CHECK (punchResolvedStart (6.0, { 0.5, 3.0 }) == doctest::Approx (0.0));
    CHECK (punchResolvedStart (std::numeric_limits<double>::quiet_NaN(), win)
           == doctest::Approx (0.0));

    // Auto-stop: only an armed punch roll that is recording and has reached
    // the window end; never while rendering / count-in / without a range.
    CHECK_FALSE (shouldAutoStopPunchRecording (false, true, false, 6.0, win));
    CHECK_FALSE (shouldAutoStopPunchRecording (true, false, false, 6.0, win));
    CHECK_FALSE (shouldAutoStopPunchRecording (true, true, true, 6.0, win));
    CHECK_FALSE (shouldAutoStopPunchRecording (true, true, false, 4.9, win));
    CHECK_FALSE (shouldAutoStopPunchRecording (true, true, false, -0.75, win));
    CHECK_FALSE (shouldAutoStopPunchRecording (true, true, false, 5.0 - 0.01, win));
    CHECK (shouldAutoStopPunchRecording (true, true, false, 5.0, win));
    CHECK (shouldAutoStopPunchRecording (true, true, false, 5.2, win));
    CHECK (shouldAutoStopPunchRecording (true, true, false, 5.0 - 1.0e-7, win));
    CHECK_FALSE (shouldAutoStopPunchRecording (true, true, false, 5.0, {}));
}

//==============================================================================
// Epic 8 phase 5c (E8-5c): loop-band menu punch item (pure state).
TEST_CASE ("punch menu: band loop-menu punch item and loop exclusion")
{
    using namespace rrs;
    using namespace rrs::loopband;

    // Nothing to act on: no menu.
    auto state = loopMenuState (false, false);
    CHECK_FALSE (state.visible);
    CHECK_FALSE (state.toggleEnabled);
    CHECK_FALSE (state.clearEnabled);
    CHECK_FALSE (state.punchArmed);
    CHECK_FALSE (state.punchToggleEnabled);

    // Usable punch window: loop toggle + arm punch + clear all enabled.
    state = loopMenuState (true, false, false, true);
    CHECK (state.visible);
    CHECK (state.toggleEnabled);
    CHECK (state.clearEnabled);
    CHECK_FALSE (state.punchArmed);
    CHECK (state.punchToggleEnabled);

    // Range too short for punch (< 1 s): loop and clear stay enabled, arm disabled.
    state = loopMenuState (true, false, false, false);
    CHECK (state.visible);
    CHECK (state.toggleEnabled);
    CHECK (state.clearEnabled);
    CHECK_FALSE (state.punchArmed);
    CHECK_FALSE (state.punchToggleEnabled);

    // Punch armed: disarm item enabled, loop toggle disabled, clear enabled.
    state = loopMenuState (true, false, true, false);
    CHECK (state.visible);
    CHECK_FALSE (state.toggleEnabled);
    CHECK (state.clearEnabled);
    CHECK (state.punchArmed);
    CHECK (state.punchToggleEnabled);

    // Defensive: armed punch without a usable range is still disarm-able.
    state = loopMenuState (false, false, true, false);
    CHECK (state.visible);
    CHECK_FALSE (state.toggleEnabled);
    CHECK (state.clearEnabled);
    CHECK (state.punchArmed);
    CHECK (state.punchToggleEnabled);

    // Caption rect: the full reduced band when wide enough, empty when narrow
    // or hidden.
    const juce::Rectangle<int> bounds (0, 0, 800, 28);
    const timeline_view::Window window { 0.0, 10.0 };
    const auto wide = layout ({ 1.0, 4.0 }, window, bounds);
    REQUIRE (wide.visible);
    CHECK (punchLabelRect (wide) == wide.band.reduced (2, 0));

    const auto narrow = layout ({ 1.0, 1.2 }, window, bounds);
    REQUIRE (narrow.visible);
    CHECK (narrow.band.getWidth() < punchLabelMinWidth);
    CHECK (punchLabelRect (narrow).isEmpty());
    CHECK (punchLabelRect (Geometry {}).isEmpty());
}

//==============================================================================
// Epic 8 phase 5c (E8-5c): punch in/out refusal messages and UI keys in both
// languages (canonical EN + RU table).
TEST_CASE ("punch: refusal messages have EN/RU catalog entries")
{
    using namespace rrs;

    const ScopedUiLanguage ru (UiLanguage::Ru);

    CHECK (localizeEngineMessage ("Cannot change punch in/out while recording. Stop the take first.")
           == uiText (TextKey::Engine_PunchWhileRecording, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Punch in/out is not available in a concert recording session.")
           == uiText (TextKey::Engine_PunchInConcertTake, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Set a punch range first.")
           == uiText (TextKey::Engine_PunchRangeRequired, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("The punch range must be at least 1 second long.")
           == uiText (TextKey::Engine_PunchRangeTooShort, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Disarm punch in/out before turning loop playback on.")
           == uiText (TextKey::Engine_LoopWhilePunch, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Move the cursor before the punch-out.")
           == uiText (TextKey::Engine_PunchBeforePunchOut, UiLanguage::Ru));
    CHECK (localizeEngineMessage ("Punch in/out is only available for audio input tracks (not MIDI/legacy).")
           == uiText (TextKey::Engine_PunchLegacyUnsupported, UiLanguage::Ru));

    // The A/B action phrase is in the RU argument dictionary.
    const auto abPunch = localizeEngineMessage (
        "Cannot change punch in/out while an A/B measurement is running.");
    CHECK (containsCyrillic (abPunch));
    CHECK (abPunch.contains ("punch in/out"));

    // Every EN text is distinct from its RU translation (non-empty tables).
    for (const auto key : { TextKey::Engine_PunchWhileRecording, TextKey::Engine_PunchInConcertTake,
                            TextKey::Engine_PunchRangeRequired, TextKey::Engine_PunchRangeTooShort,
                            TextKey::Engine_LoopWhilePunch, TextKey::Engine_PunchBeforePunchOut,
                            TextKey::Engine_PunchLegacyUnsupported,
                            TextKey::Timeline_LoopMenuPunchEnable,
                            TextKey::Timeline_LoopMenuPunchDisable,
                            TextKey::Timeline_LoopStatusPunchOn,
                            TextKey::Timeline_LoopStatusPunchOff,
                            TextKey::Timeline_LoopBandPunchTooltip })
    {
        const auto en = uiText (key, UiLanguage::En);
        CHECK (en.isNotEmpty());
        CHECK (uiText (key, UiLanguage::Ru).isNotEmpty());
        CHECK (uiText (key, UiLanguage::Ru) != en);
    }
}

//==============================================================================
// Epic 8 phase 5c review fixes: B1 effective window, B3 overlapping clips.
TEST_CASE ("punch plan: effective window follows the cursor (B1) and overlapping clips all split (B3)")
{
    using namespace rrs;
    using namespace rrs::punch;

    const looprange::LoopRange window { 2.0, 5.0 };

    // B1: effective muted window = [max(in, resolvedStart), out].
    auto eff = effectivePunchWindow (0.0, window);        // pre-roll before in
    CHECK (eff.start == doctest::Approx (2.0));
    CHECK (eff.end == doctest::Approx (5.0));

    eff = effectivePunchWindow (1.0, window);             // before the window
    CHECK (eff.start == doctest::Approx (2.0));
    CHECK (eff.end == doctest::Approx (5.0));

    eff = effectivePunchWindow (3.0, window);             // inside the window -> partial
    CHECK (eff.start == doctest::Approx (3.0));
    CHECK (eff.end == doctest::Approx (5.0));

    eff = effectivePunchWindow (4.4, window);             // just before the dead zone
    CHECK (eff.start == doctest::Approx (4.4));
    CHECK (eff.end == doctest::Approx (5.0));

    eff = effectivePunchWindow (6.0, window);             // rewind -> loopStart - 1.0 -> in
    CHECK (eff.start == doctest::Approx (2.0));
    CHECK (eff.end == doctest::Approx (5.0));

    eff = effectivePunchWindow (5.1, window);             // exact rewind threshold
    CHECK (eff.start == doctest::Approx (2.0));

    // A dead-zone cursor is refused by the Session before the prep; the pure
    // formula still clamps inside the window: the plan would mute only the
    // piece [4.6, 5.0] (and the window end can never be exceeded).
    eff = effectivePunchWindow (4.6, window);
    CHECK (eff.start == doctest::Approx (4.6));
    CHECK (eff.end == doctest::Approx (5.0));
    CHECK (planPunchWindow ({ { 0, 0.0, 8.0 } }, eff, 0.001).muteClipIndices
           == std::vector<int> { 0 });   // just the piece [4.6, 5.0]

    // B3: two overlapping clips spanning the window — BOTH get per-clip split
    // entries at both edges; both are muted, their outside pieces are not.
    const std::vector<ClipSpan> overlapping { { 0, 0.0, 8.0 }, { 1, 0.5, 7.0 } };
    const auto plan = planPunchWindow (overlapping, window, 0.001);

    REQUIRE (plan.splitTimes.size() == 2);
    CHECK (plan.splitTimes[0] == doctest::Approx (2.0));
    CHECK (plan.splitTimes[1] == doctest::Approx (5.0));

    REQUIRE (plan.splitPoints.size() == 4);
    CHECK (plan.splitPoints[0].clipIndex == 0);
    CHECK (plan.splitPoints[0].time == doctest::Approx (2.0));
    CHECK (plan.splitPoints[1].clipIndex == 1);
    CHECK (plan.splitPoints[1].time == doctest::Approx (2.0));
    CHECK (plan.splitPoints[2].clipIndex == 0);
    CHECK (plan.splitPoints[2].time == doctest::Approx (5.0));
    CHECK (plan.splitPoints[3].clipIndex == 1);
    CHECK (plan.splitPoints[3].time == doctest::Approx (5.0));

    CHECK (plan.muteClipIndices == std::vector<int> { 0, 1 });

    // A clip overlapping only part of the window still gets only its own edge
    // split; the other clip keeps its own entry independently.
    const auto partial = planPunchWindow ({ { 0, 0.0, 3.0 }, { 1, 4.0, 8.0 } }, window, 0.001);
    REQUIRE (partial.splitPoints.size() == 2);
    CHECK (partial.splitPoints[0].clipIndex == 0);
    CHECK (partial.splitPoints[0].time == doctest::Approx (2.0));
    CHECK (partial.splitPoints[1].clipIndex == 1);
    CHECK (partial.splitPoints[1].time == doctest::Approx (5.0));
    CHECK (partial.splitTimes == std::vector<double> { 2.0, 5.0 });
    CHECK (partial.muteClipIndices == std::vector<int> { 0, 1 });
}


// ============================================================================
// MP3 export (LAME companion): ID3v2.3 writer/reader + export settings.
// ============================================================================
TEST_CASE ("MP3 export: ID3v2.3 golden bytes, fixed frame order, deterministic")
{
    using namespace rrs::id3;

    // --- golden bytes: title "Hi" + artist "A" (both Latin-1, encoding 0) ------
    Id3Tags minimal;
    minimal.title = "Hi";
    minimal.artist = "A";
    juce::String error;
    std::vector<std::uint8_t> bytes;
    REQUIRE (buildId3v23 (minimal, bytes, error));
    INFO (error.toStdString());

    const std::vector<std::uint8_t> expected {
        'I', 'D', '3', 3, 0, 0, 0, 0, 0, 0x19,
        'T', 'I', 'T', '2', 0, 0, 0, 3, 0, 0, 0, 'H', 'i',
        'T', 'P', 'E', '1', 0, 0, 0, 2, 0, 0, 0, 'A'
    };
    CHECK (bytes == expected);

    // Determinism: same input -> identical bytes.
    std::vector<std::uint8_t> again;
    REQUIRE (buildId3v23 (minimal, again, error));
    CHECK (again == bytes);

    // --- full set: fixed frame order TIT2,TPE1,TPE2,TALB,TRCK,TYER,TCON,COMM ---
    Id3Tags full;
    full.title = "Song";
    full.artist = "Artist";
    full.albumArtist = "Album Artist";
    full.album = "Record";
    full.genre = "Rock";
    full.year = "2026";
    full.comment = "Live recording";
    full.track = 3;
    full.trackTotal = 12;

    std::vector<std::uint8_t> fullBytes;
    REQUIRE (buildId3v23 (full, fullBytes, error));
    INFO (error.toStdString());
    REQUIRE (fullBytes.size() > 10);
    CHECK (fullBytes[0] == 'I');
    CHECK (fullBytes[1] == 'D');
    CHECK (fullBytes[2] == '3');
    CHECK (fullBytes[3] == 3);
    CHECK (fullBytes[4] == 0);
    CHECK (fullBytes[5] == 0);

    auto findFrame = [&fullBytes] (const char* id)
    {
        for (std::size_t i = 10; i + 4 <= fullBytes.size(); ++i)
            if (fullBytes[i] == (std::uint8_t) id[0] && fullBytes[i + 1] == (std::uint8_t) id[1]
                && fullBytes[i + 2] == (std::uint8_t) id[2]
                && fullBytes[i + 3] == (std::uint8_t) id[3])
                return (int) i;

        return -1;
    };

    const int posTit2 = findFrame ("TIT2");
    const int posTpe1 = findFrame ("TPE1");
    const int posTpe2 = findFrame ("TPE2");
    const int posTalb = findFrame ("TALB");
    const int posTrck = findFrame ("TRCK");
    const int posTyer = findFrame ("TYER");
    const int posTcon = findFrame ("TCON");
    const int posComm = findFrame ("COMM");
    REQUIRE (posTit2 > 0);
    REQUIRE (posTpe1 > 0);
    REQUIRE (posTpe2 > 0);
    REQUIRE (posTalb > 0);
    REQUIRE (posTrck > 0);
    REQUIRE (posTyer > 0);
    REQUIRE (posTcon > 0);
    REQUIRE (posComm > 0);
    CHECK (posTit2 < posTpe1);
    CHECK (posTpe1 < posTpe2);
    CHECK (posTpe2 < posTalb);
    CHECK (posTalb < posTrck);
    CHECK (posTrck < posTyer);
    CHECK (posTyer < posTcon);
    CHECK (posTcon < posComm);
    CHECK (findFrame ("TSSE") < 0);

    // No padding: tag size equals the frame bytes exactly.
    const std::uint32_t tagSize = ((std::uint32_t) (fullBytes[6] & 0x7F) << 21)
                                  | ((std::uint32_t) (fullBytes[7] & 0x7F) << 14)
                                  | ((std::uint32_t) (fullBytes[8] & 0x7F) << 7)
                                  | (std::uint32_t) (fullBytes[9] & 0x7F);
    CHECK ((std::size_t) (10 + tagSize) == fullBytes.size());

    // Round-trip.
    const auto parsed = parseId3v23 (fullBytes.data(), fullBytes.size());
    REQUIRE (parsed.present);
    CHECK (parsed.error.isEmpty());
    CHECK (sameTags (parsed.tags, full));
    CHECK (parsed.tags.track == 3);
    CHECK (parsed.tags.trackTotal == 12);
    CHECK (parsed.totalBytes == (int) fullBytes.size());

    // --- Cyrillic / non-Latin-1 -> UTF-16LE with BOM, round-trips --------------
    Id3Tags cyrillic;
    cyrillic.title = juce::String::fromUTF8 ("\xD0\x9F\xD0\xB5\xD1\x81\xD0\xBD\xD1\x8F");
    cyrillic.artist = juce::String::fromUTF8 ("\xD0\x98\xD1\x81\xD0\xBF\xD0\xBE\xD0\xBB\xD0\xBD\xD0\xB8\xD1\x82\xD0\xB5\xD0\xBB\xD1\x8C");
    cyrillic.comment = juce::String::fromUTF8 ("\xD0\x9A\xD0\xBE\xD0\xBC\xD0\xBC\xD0\xB5\xD0\xBD\xD1\x82\xD0\xB0\xD1\x80\xD0\xB8\xD0\xB9");
    cyrillic.year = "2026";
    std::vector<std::uint8_t> cyrBytes;
    REQUIRE (buildId3v23 (cyrillic, cyrBytes, error));
    // First frame TIT2 payload starts with encoding 1, BOM FF FE.
    REQUIRE (cyrBytes.size() > 14);
    CHECK (cyrBytes[10] == 'T');
    CHECK (cyrBytes[11] == 'I');
    CHECK (cyrBytes[12] == 'T');
    CHECK (cyrBytes[13] == '2');
    CHECK (cyrBytes[20] == 1);
    CHECK (cyrBytes[21] == 0xFF);
    CHECK (cyrBytes[22] == 0xFE);
    const auto cyrParsed = parseId3v23 (cyrBytes.data(), cyrBytes.size());
    CHECK (cyrParsed.error.isEmpty());
    CHECK (sameTags (cyrParsed.tags, cyrillic));

    // --- empty fields skipped; all-empty -> no tag -----------------------------
    Id3Tags sparse;
    sparse.title = "";
    sparse.artist = "Only Artist";
    sparse.album = "  ";
    std::vector<std::uint8_t> sparseBytes;
    REQUIRE (buildId3v23 (sparse, sparseBytes, error));
    CHECK (findFrame ("TPE1") >= 0);
    {
        bool hasTit2 = false;
        for (std::size_t i = 10; i + 4 <= sparseBytes.size(); ++i)
            if (sparseBytes[i] == 'T' && sparseBytes[i + 1] == 'I'
                && sparseBytes[i + 2] == 'T' && sparseBytes[i + 3] == '2')
                hasTit2 = true;
        CHECK_FALSE (hasTit2);
    }
    const auto sparseParsed = parseId3v23 (sparseBytes.data(), sparseBytes.size());
    CHECK (sparseParsed.tags.artist == "Only Artist");
    CHECK (sparseParsed.tags.title.isEmpty());

    Id3Tags empty;
    std::vector<std::uint8_t> emptyBytes;
    REQUIRE (buildId3v23 (empty, emptyBytes, error));
    CHECK (emptyBytes.empty());
    CHECK (empty.isEmpty());

    // --- validation ------------------------------------------------------------
    auto invalid = [] (Id3Tags tags, const juce::String& expectedFragment)
    {
        juce::String err;
        std::vector<std::uint8_t> out;
        const bool ok = buildId3v23 (tags, out, err);
        CHECK_FALSE (ok);
        CHECK (err.isNotEmpty());
        CHECK (err.containsIgnoreCase (expectedFragment));
        CHECK (out.empty());
        return ok;
    };

    {
        Id3Tags bad;
        bad.year = "26";
        invalid (bad, "Year");
    }
    {
        Id3Tags bad;
        bad.year = "20xx";
        invalid (bad, "Year");
    }
    {
        Id3Tags bad;
        bad.title = "Bad" + juce::String::charToString ((juce::juce_wchar) 7) + "title";
        invalid (bad, "control");
    }
    {
        Id3Tags bad;
        bad.artist = juce::String::repeatedString ("x", 256);
        invalid (bad, "longer");
    }
    {
        Id3Tags bad;
        bad.track = 5;
        bad.trackTotal = 3;
        invalid (bad, "exceed");
    }
    {
        Id3Tags bad;
        bad.trackTotal = 5;
        invalid (bad, "track number");
    }

    // A field at exactly 255 characters is accepted.
    {
        Id3Tags ok;
        ok.comment = juce::String::repeatedString ("y", 255);
        juce::String err;
        std::vector<std::uint8_t> out;
        CHECK (buildId3v23 (ok, out, err));
    }

    // Truncated / wrong-version tag is reported, never silently misread.
    {
        const auto truncated = parseId3v23 (fullBytes.data(), 12);
        CHECK (truncated.present);
        CHECK (truncated.error.isNotEmpty());
        const std::uint8_t notId3[] = { 0, 1, 2, 3 };
        CHECK_FALSE (parseId3v23 (notId3, sizeof (notId3)).present);
    }
}

TEST_CASE ("MP3 export: per-session export settings default on, round-trip, validation and CLI precedence")
{
    using namespace rrs;
    using namespace rrs::exportsettings;

    // Missing property (empty/missing JSON) -> MP3 enabled, empty tags.
    CHECK (defaultSettings().mp3Enabled);
    CHECK (fromJson ("").mp3Enabled);
    CHECK (fromJson ("{}").mp3Enabled);
    CHECK (fromJson ("not json").mp3Enabled);
    CHECK (fromJson ("").tags.artist.isEmpty());

    ExportSettings custom;
    custom.mp3Enabled = false;
    custom.tags.title = "Concert";
    custom.tags.artist = "Band";
    custom.tags.albumArtist = "Various";
    custom.tags.album = "Live";
    custom.tags.genre = "Rock";
    custom.tags.year = "2026";
    custom.tags.comment = "raw radio";

    const auto json = toJson (custom);
    const auto back = fromJson (json);
    CHECK (sameSettings (back, custom));
    CHECK_FALSE (back.mp3Enabled);
    CHECK (back.tags.albumArtist == "Various");

    // Unknown keys ignored; partial property keeps defaults.
    CHECK (sameSettings (fromJson ("{\"mp3Enabled\": false, \"extra\": 1}"),
                         ExportSettings { false, {} }));
    CHECK (fromJson ("{\"tags\": {\"artist\": \"A\"}}").mp3Enabled);
    CHECK (fromJson ("{\"tags\": {\"artist\": \"A\"}}").tags.artist == "A");

    // Validation: year 4 digits, control chars, <=255.
    {
        ExportSettings bad;
        bad.tags.year = "202";
        juce::String error;
        CHECK_FALSE (validate (bad, error));
        CHECK (error.containsIgnoreCase ("Year"));
    }
    {
        ExportSettings bad;
        bad.tags.title = "a" + juce::String::charToString ((juce::juce_wchar) 1);
        juce::String error;
        CHECK_FALSE (validate (bad, error));
    }
    {
        ExportSettings bad;
        bad.tags.comment = juce::String::repeatedString ("z", 256);
        juce::String error;
        CHECK_FALSE (validate (bad, error));
    }
    {
        ExportSettings fine;
        fine.tags.year = "2026";
        juce::String error;
        CHECK (validate (fine, error));
    }

    // --mp3-tags JSON parsing.
    {
        ExportTagsPatch patch;
        juce::String error;
        REQUIRE (parseTagsJson (R"({"artist":"A","albumArtist":"AA","album":"Al","genre":"G","year":"2026","comment":"C","title":"T"})",
                                patch, error));
        CHECK (error.isEmpty());
        CHECK (patch.hasTitle);
        CHECK (patch.hasArtist);
        CHECK (patch.hasAlbumArtist);
        CHECK (patch.hasAlbum);
        CHECK (patch.hasGenre);
        CHECK (patch.hasYear);
        CHECK (patch.hasComment);
        CHECK (patch.values.title == "T");
        CHECK (patch.values.year == "2026");

        // Partial: only present keys override; absent keep the base.
        ExportTagsPatch partial;
        REQUIRE (parseTagsJson (R"({"artist":"New"})", partial, error));
        CHECK (partial.hasArtist);
        CHECK_FALSE (partial.hasAlbum);
        ExportTags base = custom.tags;
        const auto merged = applyPatch (base, partial);
        CHECK (merged.artist == "New");
        CHECK (merged.album == "Live");

        // Bad JSON / unknown key / non-string / invalid year are errors.
        ExportTagsPatch rejected;
        rejected.hasArtist = true;
        juce::String err;
        CHECK_FALSE (parseTagsJson ("{oops", rejected, err));
        CHECK (err.isNotEmpty());
        CHECK_FALSE (parseTagsJson (R"({"bogus":"x"})", rejected, err));
        CHECK (err.contains ("unknown key"));
        CHECK_FALSE (parseTagsJson (R"({"artist": 5})", rejected, err));
        CHECK (err.contains ("string"));
        CHECK_FALSE (parseTagsJson (R"({"year":"abc"})", rejected, err));
        CHECK (err.contains ("Year"));
        CHECK_FALSE (parseTagsJson ("[]", rejected, err));

        // A number year is accepted and stringified.
        ExportTagsPatch numeric;
        REQUIRE (parseTagsJson (R"({"year":2026})", numeric, err));
        CHECK (numeric.values.year == "2026");
    }

    // CLI precedence: CLI > session > default(on).
    {
        ExportSettings resolved;
        juce::String error;
        ExportSettingsOverride none;
        REQUIRE (resolveSettings (ExportSettings { false, custom.tags }, none, resolved, error));
        CHECK_FALSE (resolved.mp3Enabled);

        ExportSettingsOverride forceOn;
        forceOn.mp3Mode = ExportSettingsOverride::Mp3Mode::forceOn;
        REQUIRE (resolveSettings (ExportSettings { false, custom.tags }, forceOn, resolved, error));
        CHECK (resolved.mp3Enabled);

        ExportSettingsOverride forceOff;
        forceOff.mp3Mode = ExportSettingsOverride::Mp3Mode::forceOff;
        REQUIRE (resolveSettings (ExportSettings { true, custom.tags }, forceOff, resolved, error));
        CHECK_FALSE (resolved.mp3Enabled);

        ExportSettingsOverride tags;
        tags.hasTags = true;
        REQUIRE (parseTagsJson (R"({"artist":"CLI"})", tags.tagsPatch, error));
        REQUIRE (resolveSettings (ExportSettings { true, custom.tags }, tags, resolved, error));
        CHECK (resolved.tags.artist == "CLI");
        CHECK (resolved.tags.album == "Live");
    }

    // CLI flags: --mp3 / --no-mp3 / --mp3-tags require a render flag and conflict.
    {
        using namespace rrs::exportcli;
        CHECK (validateRenderFlags ({}).ok);
        CHECK (validateRenderFlagsFromArgs (
            juce::StringArray { "--open-project", "x", "--export-session", "a.wav",
                                "--no-mp3" }).ok);
        CHECK (validateRenderFlagsFromArgs (
            juce::StringArray { "--open-project", "x", "--export-regions", "--mp3-tags",
                                "{}" }).ok);

        const auto noRender = validateRenderFlagsFromArgs (
            juce::StringArray { "--open-project", "x", "--no-mp3" });
        CHECK_FALSE (noRender.ok);
        CHECK (noRender.error.contains ("--no-mp3"));
        CHECK (noRender.error.contains ("need --export-session or --export-regions"));

        const auto conflict = validateRenderFlagsFromArgs (
            juce::StringArray { "--export-session", "a.wav", "--mp3", "--no-mp3" });
        CHECK_FALSE (conflict.ok);
        CHECK (conflict.error.contains ("cannot be combined"));

        const auto contextConflict = validateExportContextFromArgs (
            juce::StringArray { "--open-project", "x", "--export-context", "--no-mp3" });
        CHECK_FALSE (contextConflict.ok);
    }
}
