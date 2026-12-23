// raw-radio-studio — mastering settings dialog model (P4-4, docs/UX_MASTERING_SETTINGS.md).
//
// The pure, headless-testable half of `MasteringSettingsDialog`:
//   * dialog geometry (440x330, 14 px margins, 190/96/72 slots) as data,
//   * numeric formatting (always ASCII `.`, one decimal, signed) and strict
//     parsing (`,` accepted as `.`, range check with the shared constants),
//   * target equality and the post-OK status strings,
//   * the dialog phase (`default` / `dirty` / `plain`) and entry availability.
//
// No engine, no file I/O, no GUI widgets — unit-tested in tests/test_studio.cpp.

#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "studio/MasteringTargets.h"
#include "ui/BrandFonts.h"
#include "ui/UiText.h"

namespace rrs::masteringui
{
    //==============================================================================
    // Geometry (docs/UX_MASTERING_SETTINGS.md §1.3)
    inline constexpr int dialogWidth = 440;
    inline constexpr int dialogHeight = 330;
    inline constexpr int contentMargin = 14;
    inline constexpr int contentWidth = 412;
    inline constexpr int introHeight = 16;
    inline constexpr int rowHeight = 22;
    inline constexpr int toggleSlotWidth = 190;
    inline constexpr int fieldLabelSlotWidth = 96;
    inline constexpr int editorWidth = 72;
    inline constexpr int editorHeight = 22;
    inline constexpr int hintHeight = 12;
    inline constexpr int separatorHeight = 1;
    inline constexpr int ditherHeight = 16;
    inline constexpr int caveatHeight = 58;
    inline constexpr int messageHeight = 28;
    inline constexpr int buttonHeight = 30;
    inline constexpr int buttonWidth = 80;
    inline constexpr int buttonGap = 8;
    inline constexpr int resetButtonDefaultWidth = 150;
    inline constexpr int tooltipWidthBudget = 360;

    inline constexpr int introTop = 14;
    inline constexpr int row1Top = 38;
    inline constexpr int targetHintTop = 62;
    inline constexpr int row2Top = 80;
    inline constexpr int ceilingHintTop = 104;
    inline constexpr int separatorTop = 122;
    inline constexpr int ditherTop = 129;
    inline constexpr int caveatTop = 151;
    inline constexpr int messageTop = 217;

    struct DialogLayout
    {
        juce::Rectangle<int> intro;
        juce::Rectangle<int> normaliseToggle;
        juce::Rectangle<int> targetLabel;
        juce::Rectangle<int> targetEditor;
        juce::Rectangle<int> targetHint;
        juce::Rectangle<int> ceilingToggle;
        juce::Rectangle<int> ceilingLabel;
        juce::Rectangle<int> ceilingEditor;
        juce::Rectangle<int> ceilingHint;
        juce::Rectangle<int> separator;
        juce::Rectangle<int> dither;
        juce::Rectangle<int> caveat;
        juce::Rectangle<int> message;
        juce::Rectangle<int> resetButton;
        juce::Rectangle<int> cancelButton;
        juce::Rectangle<int> okButton;
    };

    /** Layout inside `bounds` (the dialog's own local bounds, normally 440x330).
        `resetButtonWidth` is the `BrandButton::getPreferredWidth()` of Reset. */
    inline DialogLayout layoutDialog (juce::Rectangle<int> bounds,
                                      int resetButtonWidth = resetButtonDefaultWidth)
    {
        const int x = bounds.getX();
        const int y = bounds.getY();
        const int left = x + contentMargin;
        const int right = x + bounds.getWidth() - contentMargin;
        const int width = juce::jmax (0, right - left);
        const int editorX = right - editorWidth;
        const int fieldX = editorX - 4 - fieldLabelSlotWidth;

        DialogLayout l;
        l.intro = { left, y + introTop, width, introHeight };

        l.normaliseToggle = { left, y + row1Top, toggleSlotWidth, rowHeight };
        l.targetLabel = { fieldX, y + row1Top, fieldLabelSlotWidth, rowHeight };
        l.targetEditor = { editorX, y + row1Top, editorWidth, editorHeight };
        l.targetHint = { editorX, y + targetHintTop, editorWidth, hintHeight };

        l.ceilingToggle = { left, y + row2Top, toggleSlotWidth, rowHeight };
        l.ceilingLabel = { fieldX, y + row2Top, fieldLabelSlotWidth, rowHeight };
        l.ceilingEditor = { editorX, y + row2Top, editorWidth, editorHeight };
        l.ceilingHint = { editorX, y + ceilingHintTop, editorWidth, hintHeight };

        l.separator = { left, y + separatorTop, width, separatorHeight };
        l.dither = { left, y + ditherTop, width, ditherHeight };
        l.caveat = { left, y + caveatTop, width, caveatHeight };
        l.message = { left, y + messageTop, width, messageHeight };

        const int buttonsY = y + bounds.getHeight() - contentMargin - buttonHeight;
        l.okButton = { right - buttonWidth, buttonsY, buttonWidth, buttonHeight };
        l.cancelButton = { l.okButton.getX() - buttonGap - buttonWidth, buttonsY,
                           buttonWidth, buttonHeight };
        const int resetMax = juce::jmax (0, l.cancelButton.getX() - buttonGap - left);
        l.resetButton = { left, buttonsY, juce::jmin (resetMax, juce::jmax (0, resetButtonWidth)),
                          buttonHeight };
        return l;
    }

    //==============================================================================
    // Formatting / parsing
    /** Always ASCII `.`, one decimal, negative sign kept (`-13.5`, `-1.0`, `0.0`). */
    inline juce::String formatMasteringValue (float value)
    {
        if (std::abs (value) < 0.05f)
            value = 0.0f;

        char buffer[32] {};
        std::snprintf (buffer, sizeof (buffer), "%.1f", (double) value);
        juce::String text (buffer);

        // Defensive: never show a locale decimal comma (ASCII UI only).
        return text.replaceCharacter (',', '.');
    }

    /** Strict numeric parse + range check for one dialog editor. Accepts `,` as
        `.` (via `masteringtargets::parseNumeric`); never clamps silently. */
    inline bool parseMasteringValue (const juce::String& text, bool isCeiling,
                                     float& out, TextKey& errorKey)
    {
        errorKey = isCeiling ? TextKey::Mst_InvalidCeiling : TextKey::Mst_InvalidTarget;

        double value = 0.0;

        if (! masteringtargets::parseNumeric (text, value))
            return false;

        const double minValue = isCeiling ? (double) masteringtargets::minCeilingDb
                                          : (double) masteringtargets::minTargetLufs;
        const double maxValue = isCeiling ? (double) masteringtargets::maxCeilingDb
                                          : (double) masteringtargets::maxTargetLufs;

        if (value < minValue || value > maxValue)
            return false;

        out = (float) value;
        return true;
    }

    /** Equal targets (bit-tolerant floats; dither is always false and ignored). */
    inline bool masteringTargetsEqual (const WavExportMastering& a,
                                       const WavExportMastering& b) noexcept
    {
        return masteringtargets::sameSettings (a, b);
    }

    /** Status line text after a successful save (`Mst_SavedStatus` /
        `Mst_SavedNoCeilingStatus` / `Mst_SavedPlainStatus`). */
    inline juce::String savedStatusText (const WavExportMastering& targets)
    {
        if (! targets.normaliseByLUFS)
            return tr (TextKey::Mst_SavedPlainStatus);

        if (targets.limitTruePeak)
            return tr (TextKey::Mst_SavedStatus,
                       { { "target", formatMasteringValue (targets.normaliseToLevelDb) },
                         { "ceiling", formatMasteringValue (targets.truePeakCeilingDb) } });

        return tr (TextKey::Mst_SavedNoCeilingStatus,
                   { { "target", formatMasteringValue (targets.normaliseToLevelDb) } });
    }

    //==============================================================================
    // Dialog state
    enum class DialogPhase
    {
        defaults,  ///< current fields equal the stored targets and normalise is on
        dirty,     ///< current fields differ from the stored targets
        plain      ///< normaliseByLUFS is off (plain render)
    };

    inline DialogPhase dialogPhase (const WavExportMastering& stored,
                                    const WavExportMastering& current) noexcept
    {
        if (! current.normaliseByLUFS)
            return DialogPhase::plain;

        return masteringTargetsEqual (stored, current) ? DialogPhase::defaults
                                                       : DialogPhase::dirty;
    }

    /** Entry points (toolbar button / Markup menu) are available only with an open
        session and no export/render/A-B measurement owning the Edit. */
    inline bool dialogAvailable (bool hasEdit, bool exportBusy) noexcept
    {
        return hasEdit && ! exportBusy;
    }
}
