// raw-radio-studio — automation lane geometry and pure curve maths (P2-1d; FR-AUT-6).
//
// Pure (JUCE geometry + core only, no engine, no GUI): the single source of truth for
//   * the 64 px automation lane row (header 22 + curve band 38 + 2+2 padding)
//     inserted into the vertical lane stack RIGHT UNDER the selected track, and the
//     master lane as the LAST row of the stack,
//   * the vertical stack helpers (`rows`, `trackRects`, `maxScrollOffset`,
//     `clampScrollOffset`, `visibleRowRange`, `trackIndexAtY`) — with both lanes
//     closed the track rectangles are BIT-IDENTICAL to
//     `track_lane::computeLaneRects` (the presets 56/72/96 and `uniformLaneHeight`
//     are untouched: opening a lane never compresses the tracks, it only makes the
//     stack 64 px taller and grows `maxScrollOffset` by 64),
//   * the header control layout (parameter chips / mode combo / snap combo / close)
//     shared by paint() and the hit-tests,
//   * the time <-> x map (the SAME window + trackTimelineArea as clips and the ruler)
//     and the value <-> y map (the fader law from FaderTaper.h for volume, linear
//     for pan),
//   * point / Bézier-handle hit zones in SCREEN pixels (independent of zoom),
//   * the engine-compatible curve evaluation and Bézier handle position
//     (`getValueAt` / `getBezierHandle` mirroring Tracktion 3.5's `AutomationCurve` +
//     `tracktion_Bezier.h`: the control point is the engine's `jlimit(-1,1,curve*2)`,
//     the plateau ends use the raw `curve`, so what is drawn matches the sound).
//
// Never touched from the audio thread. Unit-tested in tests/test_studio.cpp.

#pragma once

#include <juce_graphics/juce_graphics.h>

#include "studio/AutomationMap.h"
#include "ui/FaderTaper.h"
#include "ui/TimelineMapping.h"
#include "ui/TrackLaneLayout.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace rrs::autocurve
{
    //==========================================================================
    // Tracktion Engine 3.5 `tracktion_Bezier.h` + `AutomationCurve` semantics
    // (pure, mirrored exactly). The engine curve stores the CURVE VALUE (volume:
    // fader position 0..1; pan: native -1..+1) — every helper below converts
    // parameter units to curve values through `automation::valueToCurveValue`
    // before applying the bezier maths and back through
    // `automation::curveValueToValue` on the way out. NOTE the engine's
    // `AutomationCurve::getBezierPoint(index)` passes `jlimit(-1, 1, curve * 2)` as
    // the bezier control while `getBezierEnds(index)` uses the RAW curve — both are
    // reproduced here (the factor 2 is what makes the bend match the engine).

    inline std::pair<double, double> bezierPoint (double x1, double y1, double x2, double y2,
                                                  double c) noexcept
    {
        if (y2 > y1)
        {
            const auto run = x2 - x1;
            const auto rise = y2 - y1;
            const auto xc = x1 + run / 2.0;
            const auto yc = y1 + rise / 2.0;
            return { xc - run / 2.0 * -c, yc + rise / 2.0 * -c };
        }

        const auto run = x2 - x1;
        const auto rise = y1 - y2;
        const auto xc = x1 + run / 2.0;
        const auto yc = y2 + rise / 2.0;
        return { xc - run / 2.0 * -c, yc - rise / 2.0 * -c };
    }

    struct BezierEnds
    {
        double x1 = 0.0, y1 = 0.0, x2 = 0.0, y2 = 0.0;
    };

    inline BezierEnds bezierEnds (double x1, double y1, double x2, double y2, double c) noexcept
    {
        BezierEnds ends;
        const auto minic = (std::abs (c) - 0.5) * 2.0;
        const auto run = minic * (x2 - x1);
        const auto rise = minic * ((y2 > y1) ? (y2 - y1) : (y1 - y2));

        if (c > 0.0)
        {
            ends.x1 = x1 + run;
            ends.y1 = (float) y1;
            ends.x2 = x2;
            ends.y2 = (float) ((y1 < y2) ? (y2 - rise) : (y2 + rise));
        }
        else
        {
            ends.x1 = x1;
            ends.y1 = (float) ((y1 < y2) ? (y1 + rise) : (y1 - rise));
            ends.x2 = x2 - run;
            ends.y2 = (float) y2;
        }

        return ends;
    }

    inline double bezierYFromX (double x, double x1, double y1, double xb, double yb,
                                double x2, double y2) noexcept
    {
        if (x1 == x2 || y1 == y2)
            return y1;

        if (x <= x1)
            return y1;

        if (x >= x2)
            return y2;

        const auto a = x1 - 2.0 * xb + x2;
        const auto b = -2.0 * x1 + 2.0 * xb;
        const auto c = x1 - x;
        double t = 0.0;

        if (a == 0.0)
        {
            t = (b != 0.0) ? (-c / b) : 0.0;
        }
        else
        {
            const auto disc = std::sqrt (juce::jmax (0.0, b * b - 4.0 * a * c));
            t = (-b + disc) / (2.0 * a);

            if (t < 0.0 || t > 1.0)
                t = (-b - disc) / (2.0 * a);
        }

        t = juce::jlimit (0.0, 1.0, t);
        return (std::pow (1.0 - t, 2.0) * y1) + 2.0 * t * (1.0 - t) * yb
               + std::pow (t, 2.0) * y2;
    }

    inline double bezierXFromT (double t, double x1, double xb, double x2) noexcept
    {
        if (x1 == x2)
            return (x1 + x2) / 2.0 * t + x1;

        return (std::pow (1.0 - t, 2.0) * x1) + 2.0 * t * (1.0 - t) * xb
               + std::pow (t, 2.0) * x2;
    }

    /** Engine time-base curve value at `timeSeconds` (curve-value domain), mirroring
        `AutomationCurve::getValueAt`: flat before the first and after the last point,
        linear for `curve == 0`, quadratic for `|curve| <= 0.5` and the ends+bezier
        form for `|curve| > 0.5`. `pointAt (index)` supplies point `index` (a vector
        or a drag-preview accessor — no vector copy needed). */
    template <typename PointAt>
    inline float curveValueAtCore (int count, automation::Parameter parameter,
                                   double timeSeconds, float fallbackCurveValue,
                                   PointAt pointAt) noexcept
    {
        if (count <= 0)
            return fallbackCurveValue;

        // `nextIndexAfter` (time-based, `TimePosition` overload): first point with
        // time >= t (equal times: the first one wins).
        int index = count;

        for (int i = 0; i < count; ++i)
            if (pointAt (i).timeSeconds >= timeSeconds)
            {
                index = i;
                break;
            }

        if (index <= 0)
            return automation::valueToCurveValue (parameter, pointAt (0).value);

        if (index >= count)
            return automation::valueToCurveValue (parameter, pointAt (count - 1).value);

        const auto p1 = pointAt (index - 1);
        const auto p2 = pointAt (index);

        const double time1 = p1.timeSeconds;
        const double time2 = p2.timeSeconds;
        const float curve1 = p1.curve;
        const float value1 = automation::valueToCurveValue (parameter, p1.value);
        const float value2 = automation::valueToCurveValue (parameter, p2.value);

        if (curve1 == 0.0f)
        {
            if (time2 == time1)
                return value1;

            const auto alpha = (float) ((timeSeconds - time1) / (time2 - time1));
            return value1 + alpha * (value2 - value1);
        }

        // Engine `AutomationCurve::getBezierPoint(index)`: control uses curve * 2.
        const auto controlCurve = juce::jlimit (-1.0, 1.0, (double) curve1 * 2.0);

        if (curve1 >= -0.5f && curve1 <= 0.5f)
        {
            auto bp = bezierPoint (time1, value1, time2, value2, controlCurve);
            return (float) bezierYFromX (timeSeconds, time1, value1, bp.first, bp.second,
                                         time2, value2);
        }

        // Engine `getBezierEnds(index)` uses the RAW curve.
        const auto ends = bezierEnds (time1, value1, time2, value2, curve1);

        if (timeSeconds >= time1 && timeSeconds <= ends.x1)
            return value1;

        if (timeSeconds >= ends.x2 && timeSeconds <= time2)
            return value2;

        auto bp = bezierPoint (time1, value1, time2, value2, controlCurve);
        return (float) bezierYFromX (timeSeconds, ends.x1, ends.y1, bp.first, bp.second,
                                     ends.x2, ends.y2);
    }

    inline float curveValueAt (const std::vector<automation::Point>& points,
                               automation::Parameter parameter, double timeSeconds,
                               float fallbackCurveValue) noexcept
    {
        return curveValueAtCore ((int) points.size(), parameter, timeSeconds,
                                 fallbackCurveValue,
                                 [&points] (int i) -> const automation::Point&
                                 { return points[(size_t) i]; });
    }

    /** Curve value in PARAMETER units (dB for volume, -1..+1 for pan). The `Core`
        overload takes a point accessor (used by the lane paint for the drag
        preview — one preview point instead of copying the whole curve). */
    template <typename PointAt>
    inline float valueAtCore (int count, automation::Parameter parameter, double timeSeconds,
                              float fallbackValue, PointAt pointAt) noexcept
    {
        if (count <= 0)
            return fallbackValue;

        const auto fallbackCurve = automation::valueToCurveValue (parameter, fallbackValue);
        return automation::curveValueToValue (
            parameter, curveValueAtCore (count, parameter, timeSeconds, fallbackCurve, pointAt));
    }

    inline float valueAt (const std::vector<automation::Point>& points,
                          automation::Parameter parameter, double timeSeconds,
                          float fallbackValue) noexcept
    {
        return valueAtCore ((int) points.size(), parameter, timeSeconds, fallbackValue,
                            [&points] (int i) -> const automation::Point&
                            { return points[(size_t) i]; });
    }

    struct HandlePosition
    {
        bool valid = false;
        double timeSeconds = 0.0;
        float value = 0.0f;   ///< PARAMETER units
    };

    /** Handle position of the segment `(x1,y1)-(x2,y2)` with shape `curve`, in
        parameter units. Factored out so a drag preview can evaluate a candidate
        curve without copying the curve points. */
    inline HandlePosition shapeHandleFor (automation::Parameter parameter, double x1,
                                          float value1, double x2, float value2,
                                          float curve) noexcept
    {
        HandlePosition out;

        const double y1 = automation::valueToCurveValue (parameter, value1);
        const double y2 = automation::valueToCurveValue (parameter, value2);
        const double c = automation::clampCurve (curve);
        // Engine `AutomationCurve::getBezierPoint(index)`: control uses curve * 2;
        // `getBezierEnds(index)` uses the raw curve.
        const auto controlCurve = juce::jlimit (-1.0, 1.0, c * 2.0);
        std::pair<double, double> handle { (x1 + x2) / 2.0, (y1 + y2) / 2.0 };

        if (x1 == x2 || y1 == y2 || c == 0.0)
        {
            handle = { (x1 + x2) / 2.0, (y1 + y2) / 2.0 };
        }
        else if (c >= -0.5 && c <= 0.5)
        {
            const auto bp = bezierPoint (x1, y1, x2, y2, controlCurve);
            const auto x = bezierXFromT (0.5, x1, bp.first, x2);
            const auto y = bezierYFromX (x, x1, y1, bp.first, bp.second, x2, y2);
            handle = { x, y };
        }
        else if (c > -1.0 && c < 1.0)
        {
            const auto ends = bezierEnds (x1, y1, x2, y2, c);
            const auto bp = bezierPoint (x1, y1, x2, y2, controlCurve);
            const auto x = bezierXFromT (0.5, ends.x1, bp.first, ends.x2);
            const auto y = bezierYFromX (x, ends.x1, ends.y1, bp.first, bp.second,
                                         ends.x2, ends.y2);
            handle = { x, y };
        }
        else
        {
            const auto ends = bezierEnds (x1, y1, x2, y2, c);
            handle = { ends.x1, ends.y1 };
        }

        out.valid = true;
        out.timeSeconds = handle.first;
        out.value = automation::curveValueToValue (parameter, (float) handle.second);
        return out;
    }

    /** Engine `AutomationCurve::getBezierHandle(index)` in parameter units. Only a
        point that has a right neighbour has a shape handle. */
    inline HandlePosition shapeHandle (const std::vector<automation::Point>& points,
                                       automation::Parameter parameter, int index) noexcept
    {
        if (index < 0 || index + 1 >= (int) points.size())
            return {};

        const auto& p1 = points[(size_t) index];
        const auto& p2 = points[(size_t) (index + 1)];
        return shapeHandleFor (parameter, p1.timeSeconds, p1.value, p2.timeSeconds, p2.value,
                               p1.curve);
    }
}

namespace rrs::autolane
{
    //==========================================================================
    // Fixed lane geometry (UX_AUTOMATION §2.1): 64 = 2 + 22 + 38 + 2.
    inline constexpr int laneHeight = 64;
    inline constexpr int headerHeight = 22;
    inline constexpr int curveBandHeight = 38;
    inline constexpr int verticalPadding = 2;   ///< top padding (and bottom, so 2+2)

    inline constexpr int headerControlHeight = 18;
    inline constexpr int closeButtonSize = 18;
    inline constexpr int comboWidth = 84;
    inline constexpr int comboMinWidth = 64;
    inline constexpr int chipPaddingX = 8;      ///< chip width = text + 16

    inline constexpr int pointMarkerRadius = 4;
    inline constexpr float pointHoverRadius = 4.5f;
    inline constexpr int selectedPointRadius = 5;
    inline constexpr int pointHitRadius = 9;    ///< screen px, independent of zoom
    inline constexpr int shapeHandleHalfSize = 3;   ///< diamond 6x6
    inline constexpr int shapeHandleHitRadius = 8;
    inline constexpr int minGapPixels = 2;
    inline constexpr double minGapSecondsFloor = 0.001;
    inline constexpr double shapeHandlePixelsPerUnit = 50.0;
    inline constexpr float laneMaxVolumeDb = 6.0f;   ///< edit clamp (+6 dB top)

    /** P2-2d: the lane value axis. `normalized` is the plugin-parameter axis
        (0..1 linear, no fader law / pan labels). */
    enum class ValueAxis
    {
        volume,
        pan,
        normalized
    };

    inline ValueAxis axisForParameter (automation::Parameter parameter) noexcept
    {
        return parameter == automation::Parameter::Volume ? ValueAxis::volume : ValueAxis::pan;
    }

    inline constexpr bool isNormalisedAxis (ValueAxis axis) noexcept
    {
        return axis == ValueAxis::normalized;
    }

    //==========================================================================
    // Stack rows (track / automation / master)

    enum class RowKind
    {
        track,
        automation,
        master
    };

    struct Row
    {
        RowKind kind = RowKind::track;
        int trackIndex = -1;   ///< track index for track rows; selected track for the lane; -1 master
        juce::Rectangle<int> rect;
    };

    struct StackParams
    {
        int numTracks = 0;
        int selectedTrackIndex = -1;
        int scrollOffsetY = 0;
        int preset = 1;
        bool trackLaneOpen = false;
        bool masterLaneOpen = false;
    };

    inline bool showsTrackLane (const StackParams& p) noexcept
    {
        return p.trackLaneOpen && p.numTracks > 0 && p.selectedTrackIndex >= 0
               && p.selectedTrackIndex < p.numTracks;
    }

    inline int extraLaneHeight (const StackParams& p) noexcept
    {
        return (showsTrackLane (p) ? laneHeight : 0) + (p.masterLaneOpen ? laneHeight : 0);
    }

    /** Total content height of the stack (margins + (possibly changed) tracks + 64 px
        per open lane). With both lanes closed this equals
        `track_lane::laneStackHeight (numTracks, uniformLaneHeight (area.getHeight(), ...))`. */
    inline int laneStackHeight (juce::Rectangle<int> area, const StackParams& p) noexcept
    {
        const auto h = track_lane::uniformLaneHeight (area.getHeight(), p.numTracks, p.preset);
        return track_lane::laneStackHeight (juce::jmax (0, p.numTracks), h) + extraLaneHeight (p);
    }

    inline int maxScrollOffset (juce::Rectangle<int> area, const StackParams& p) noexcept
    {
        return juce::jmax (0, laneStackHeight (area, p) - juce::jmax (0, area.getHeight()));
    }

    inline int clampScrollOffset (int offset, juce::Rectangle<int> area,
                                  const StackParams& p) noexcept
    {
        return juce::jlimit (0, maxScrollOffset (area, p), juce::jmax (0, offset));
    }

    inline bool needsScroll (juce::Rectangle<int> area, const StackParams& p) noexcept
    {
        return maxScrollOffset (area, p) > 0;
    }

    /** One row per track (+ the 64 px lane row under the selected track when open,
        + the master lane as the last row when open). With both flags false the track
        rectangles are BIT-IDENTICAL to `track_lane::computeLaneRects` (regression
        guaranteed by the unit test). The track row height stays
        `uniformLaneHeight (area.getHeight(), numTracks, preset)` — the lanes are never
        compressed by an open automation lane. */
    inline std::vector<Row> rows (juce::Rectangle<int> area, const StackParams& params)
    {
        std::vector<Row> out;

        if (area.getWidth() <= 0 || area.getHeight() <= 0)
            return out;

        const auto width = area.getWidth() - 2 * track_lane::hMargin;

        if (width <= 0)
            return out;

        const bool showTrack = showsTrackLane (params);
        const bool showMaster = params.masterLaneOpen;

        if (params.numTracks <= 0 && ! showMaster)
            return out;

        const auto height = track_lane::uniformLaneHeight (area.getHeight(), params.numTracks,
                                                           params.preset);
        const auto x = area.getX() + track_lane::hMargin;
        int y = area.getY() + track_lane::vMargin - juce::jmax (0, params.scrollOffsetY);

        out.reserve ((size_t) juce::jmax (0, params.numTracks) + 2);

        for (int i = 0; i < juce::jmax (0, params.numTracks); ++i)
        {
            out.push_back ({ RowKind::track, i, { x, y, width, height } });
            y += height;

            if (showTrack && params.selectedTrackIndex == i)
            {
                out.push_back ({ RowKind::automation, params.selectedTrackIndex,
                                 { x, y, width, laneHeight } });
                y += laneHeight;
            }
        }

        if (showMaster)
            out.push_back ({ RowKind::master, -1, { x, y, width, laneHeight } });

        return out;
    }

    inline std::vector<juce::Rectangle<int>> trackRects (const std::vector<Row>& stack)
    {
        std::vector<juce::Rectangle<int>> rects;

        for (const auto& row : stack)
            if (row.kind == RowKind::track)
                rects.push_back (row.rect);

        return rects;
    }

    inline const Row* findRow (const std::vector<Row>& stack, RowKind kind) noexcept
    {
        for (const auto& row : stack)
            if (row.kind == kind)
                return &row;

        return nullptr;
    }

    inline const Row* automationRow (const std::vector<Row>& stack) noexcept
    {
        return findRow (stack, RowKind::automation);
    }

    inline const Row* masterRow (const std::vector<Row>& stack) noexcept
    {
        return findRow (stack, RowKind::master);
    }

    /** Index of the row whose rectangle contains `y` (component coordinates), or -1. */
    inline int rowIndexAtY (const std::vector<Row>& stack, int y) noexcept
    {
        for (int i = 0; i < (int) stack.size(); ++i)
            if (y >= stack[(size_t) i].rect.getY() && y < stack[(size_t) i].rect.getBottom())
                return i;

        return -1;
    }

    /** Spec alias (UX_AUTOMATION §1.3) for `rowIndexAtY`. */
    inline int rowAtY (const std::vector<Row>& stack, int y) noexcept
    {
        return rowIndexAtY (stack, y);
    }

    /** Track index under `y` (component coordinates), or -1 over a lane row / outside.
        With both lanes closed this is consistent with `track_lane::laneIndexAtY`. */
    inline int trackIndexAtY (const std::vector<Row>& stack, int y) noexcept
    {
        const auto index = rowIndexAtY (stack, y);

        if (index < 0 || stack[(size_t) index].kind != RowKind::track)
            return -1;

        return stack[(size_t) index].trackIndex;
    }

    /** Spec alias (UX_AUTOMATION §1.3): the track lane under `y` (never a lane row). */
    inline int laneIndexAtY (const std::vector<Row>& stack, int y) noexcept
    {
        return trackIndexAtY (stack, y);
    }

    /** Half-open [first, last) range of rows whose rectangle vertically intersects
        `area`. Paint uses it to skip off-screen rows. */
    inline std::pair<int, int> visibleRowRange (const std::vector<Row>& stack,
                                                juce::Rectangle<int> area) noexcept
    {
        int first = (int) stack.size();
        int last = 0;

        for (int i = 0; i < (int) stack.size(); ++i)
        {
            const auto& r = stack[(size_t) i].rect;

            if (r.getBottom() > area.getY() && r.getY() < area.getBottom())
            {
                first = juce::jmin (first, i);
                last = juce::jmax (last, i + 1);
            }
        }

        if (first >= (int) stack.size() || last <= first)
            return { 0, 0 };

        return { first, last };
    }

    /** Spec alias (UX_AUTOMATION §1.3) for `visibleRowRange`. */
    inline std::pair<int, int> visibleLaneRange (const std::vector<Row>& stack,
                                                 juce::Rectangle<int> area) noexcept
    {
        return visibleRowRange (stack, area);
    }

    //==========================================================================
    // Lane anatomy

    /** Header strip: lane.y + 2 padding, 22 px tall. */
    inline juce::Rectangle<int> laneHeader (juce::Rectangle<int> lane) noexcept
    {
        return { lane.getX(), lane.getY() + verticalPadding, lane.getWidth(), headerHeight };
    }

    /** Curve band: right of the shared 112 px gutter, 38 px tall. Its left edge is
        the x of time 0 on the timeline map (`timelineAreaFor` + hInset). */
    inline juce::Rectangle<int> curveBandFor (juce::Rectangle<int> lane) noexcept
    {
        return { lane.getX() + track_lane::gutterWidth,
                 lane.getY() + verticalPadding + headerHeight,
                 juce::jmax (0, lane.getWidth() - track_lane::gutterWidth),
                 curveBandHeight };
    }

    /** Spec name (UX_AUTOMATION §1.3) for the lane's curve band. */
    inline juce::Rectangle<int> laneCurveBand (juce::Rectangle<int> lane) noexcept
    {
        return curveBandFor (lane);
    }

    /** Hover-readout tooltip rectangle inside the curve band: clamped to the band
        (width never exceeds the band width, x/y kept 2 px inside). Shared by the
        paint and the hover-repaint path so a narrow lane cannot overflow right. */
    inline juce::Rectangle<int> tooltipRectInBand (juce::Rectangle<int> band,
                                                   juce::Point<int> anchor, int textWidth,
                                                   int height = 16) noexcept
    {
        const int w = juce::jmin (juce::jmax (1, textWidth),
                                  juce::jmax (1, band.getWidth() - 4));
        const int x = juce::jlimit (band.getX() + 2,
                                    juce::jmax (band.getX() + 2, band.getRight() - w - 2),
                                    anchor.x - w / 2);
        int y = anchor.y - height - 8;

        if (y < band.getY() + 2)
            y = anchor.y + 10;

        y = juce::jlimit (band.getY() + 2,
                          juce::jmax (band.getY() + 2, band.getBottom() - height - 2), y);
        return { x, y, w, height };
    }

    /** Left gutter (label / value axis) of the lane row: inert for clicks. */
    inline juce::Rectangle<int> laneGutter (juce::Rectangle<int> lane) noexcept
    {
        return { lane.getX(), lane.getY(),
                 juce::jmin (track_lane::gutterWidth, lane.getWidth()), laneHeight };
    }

    //==========================================================================
    // Header controls (hit rectangles are pure; MainComponent measures the chip
    // text widths from the brand font and passes them in)

    struct HeaderMetrics
    {
        int paramChipWidth[2] { 44, 44 };
        int paramCount = 2;
        int modeWidth = comboWidth;
        int snapWidth = comboWidth;
        /** P2-2d: `FX v` chip (text + 16 + 10 chevron). 0 = lane has no FX chip
            (pair lane / default test metrics). `fxChipMinWidth` is text + 8: when
            less than that remains the chip rect stays empty (not drawn/clicked). */
        int fxChipWidth = 0;
        int fxChipMinWidth = 0;
    };

    inline constexpr int fxChipChevronWidth = 10;

    struct HeaderLayout
    {
        juce::Rectangle<int> lane;
        juce::Rectangle<int> header;
        juce::Rectangle<int> gutter;
        juce::Rectangle<int> curveBand;
        juce::Rectangle<int> closeButton;
        juce::Rectangle<int> modeCombo;
        juce::Rectangle<int> snapCombo;
        juce::Rectangle<int> paramChip[2];
        juce::Rectangle<int> fxChip;
        int paramCount = 0;
    };

    /** Right-aligned controls inside the header: `[param0][param1][FX v] [mode] [snap] [x]`
        (FX chip only when `metrics.fxChipWidth > 0`). Combos are 84 px wide and
        shrink (down to 64, then to whatever fits) when the lane is very narrow;
        nothing ever goes left of `lane.x + gutterWidth + 4`. Chips are laid out
        right-to-left FX -> Pan -> Vol (UX §2.6). */
    inline HeaderLayout layoutHeader (juce::Rectangle<int> lane,
                                      const HeaderMetrics& metrics) noexcept
    {
        HeaderLayout out;
        out.lane = lane;
        out.header = laneHeader (lane);
        out.gutter = laneGutter (lane);
        out.curveBand = curveBandFor (lane);
        out.paramCount = juce::jlimit (0, 2, metrics.paramCount);

        const int cy = out.header.getCentreY();
        const int minLeft = lane.getX() + track_lane::gutterWidth + 4;
        int right = lane.getRight() - 4;

        auto rowFor = [cy] (int x, int w, int h)
        {
            return juce::Rectangle<int> (x, cy - h / 2, juce::jmax (0, w), h);
        };

        // Close button (18x18) at the right edge.
        {
            const int w = juce::jmin (closeButtonSize, juce::jmax (0, right - minLeft));
            out.closeButton = rowFor (right - w, w, closeButtonSize);
            right -= w + 4;
        }

        auto takeSlot = [&] (int desired, int minWidth)
        {
            const int available = juce::jmax (0, right - minLeft);
            int w = juce::jmin (desired, available);

            if (available >= minWidth)
                w = juce::jmax (minWidth, w);

            w = juce::jmin (w, available);
            const auto r = rowFor (right - w, w, headerControlHeight);
            right -= w + 4;
            return r;
        };

        out.snapCombo = takeSlot (metrics.snapWidth, comboMinWidth);
        out.modeCombo = takeSlot (metrics.modeWidth, comboMinWidth);

        auto takeChip = [&] (int desired)
        {
            const int available = juce::jmax (0, right - minLeft);
            const int w = juce::jmin (desired, available);
            const auto r = rowFor (right - w, w, headerControlHeight);
            right -= w;
            return r;
        };

        // FX chip sits immediately left of the mode combo (4 px gap from takeSlot),
        // then the parameter chips follow with a 2 px gap.
        if (out.paramCount >= 2 && metrics.fxChipWidth > 0)
        {
            const int available = juce::jmax (0, right - minLeft);
            const int minVisible = metrics.fxChipMinWidth > 0
                                       ? metrics.fxChipMinWidth
                                       : juce::jmax (0, metrics.fxChipWidth - fxChipChevronWidth) + 8;

            if (available >= minVisible)
            {
                const int w = juce::jmin (metrics.fxChipWidth, available);
                out.fxChip = rowFor (right - w, w, headerControlHeight);
                right -= w + 2;
            }
        }

        if (out.paramCount >= 2)
        {
            out.paramChip[1] = takeChip (metrics.paramChipWidth[1]);
            right -= 2;
            out.paramChip[0] = takeChip (metrics.paramChipWidth[0]);
        }
        else if (out.paramCount == 1)
        {
            out.paramChip[0] = takeChip (metrics.paramChipWidth[0]);
        }

        return out;
    }

    enum class HeaderPart
    {
        none,
        gutter,
        param0,
        param1,
        fxChip,
        mode,
        snap,
        close
    };

    inline HeaderPart headerPartAt (const HeaderLayout& layout, juce::Point<int> p) noexcept
    {
        if (! layout.lane.contains (p))
            return HeaderPart::none;

        if (p.x < layout.lane.getX() + track_lane::gutterWidth)
            return HeaderPart::gutter;

        if (! layout.header.contains (p))
            return HeaderPart::none;

        if (layout.closeButton.contains (p))
            return HeaderPart::close;

        if (layout.modeCombo.contains (p))
            return HeaderPart::mode;

        if (layout.snapCombo.contains (p))
            return HeaderPart::snap;

        if (! layout.fxChip.isEmpty() && layout.fxChip.contains (p))
            return HeaderPart::fxChip;

        if (layout.paramCount > 0 && layout.paramChip[0].contains (p))
            return HeaderPart::param0;

        if (layout.paramCount > 1 && layout.paramChip[1].contains (p))
            return HeaderPart::param1;

        return HeaderPart::none;
    }

    //==========================================================================
    // Time <-> x (same Window + trackTimelineArea as clips / ruler / playhead)

    inline juce::Rectangle<int> timelineLayer (juce::Rectangle<int> trackLaneArea) noexcept
    {
        return track_lane::timelineAreaFor (trackLaneArea);
    }

    inline int xForTime (double seconds, timeline_view::Window window,
                         juce::Rectangle<int> trackLaneArea) noexcept
    {
        return timeline_view::xForTime (seconds, window, timelineLayer (trackLaneArea));
    }

    inline double timeForX (int x, timeline_view::Window window,
                            juce::Rectangle<int> trackLaneArea) noexcept
    {
        return timeline_view::timeForX (x, window, timelineLayer (trackLaneArea));
    }

    /** `minGap` in seconds (UX §3.5): at least 1 ms AND at least 2 screen px at the
        current zoom (so points can sit closer at deep zoom, never closer than 1 ms). */
    inline double minGapSeconds (timeline_view::Window window,
                                 juce::Rectangle<int> trackLaneArea) noexcept
    {
        const auto layer = timelineLayer (trackLaneArea);
        const auto spanPx = (double) juce::jmax (1, layer.getWidth() - 2 * timeline_view::hInset);
        return juce::jmax (minGapSecondsFloor, window.spanSeconds * (double) minGapPixels / spanPx);
    }

    //==========================================================================
    // Value <-> y (volume: the FR-MX-1 fader law; pan: linear L..R;
    // normalized: linear 0..1 for plugin parameters — P2-2d)

    // P2-1d legacy overloads (volume/pan parameter). Kept as the source of truth
    // for the two values below; the axis overloads delegate to them.
    inline float valueToAxisPosition (automation::Parameter parameter, float value) noexcept
    {
        if (parameter == automation::Parameter::Volume)
        {
            auto db = value;

            if (std::isnan (db))
                db = 0.0f;

            return fader::level.dbToPos (db);
        }

        return (juce::jlimit (automation::minPan, automation::maxPan, value) + 1.0f) * 0.5f;
    }

    /** Pixel y for a value inside `band` (bottom = mute detent / L, top = +6 dB / R).
        Values above +6 dB (legacy recipe range) are drawn clamped to the top. */
    inline float yForValue (automation::Parameter parameter, float value,
                            juce::Rectangle<int> band) noexcept
    {
        const auto pos = juce::jlimit (0.0f, 1.0f, valueToAxisPosition (parameter, value));
        return (float) band.getBottom() - pos * (float) band.getHeight();
    }

    /** Parameter value for a pixel y (edit clamp: volume [-60 dB .. +6 dB] — the
        fader bottom reads as the mute detent during the edit; pan -1..+1). */
    inline float valueForY (automation::Parameter parameter, float y,
                            juce::Rectangle<int> band) noexcept
    {
        const auto h = (float) juce::jmax (1, band.getHeight());
        const auto pos = juce::jlimit (0.0f, 1.0f, ((float) band.getBottom() - y) / h);

        if (parameter == automation::Parameter::Volume)
            return juce::jlimit (automation::minVolumeDb, laneMaxVolumeDb,
                                 fader::level.posToDb (pos));

        return juce::jlimit (automation::minPan, automation::maxPan, pos * 2.0f - 1.0f);
    }

    inline float valueToAxisPosition (ValueAxis axis, float value) noexcept
    {
        if (axis == ValueAxis::volume)
            return valueToAxisPosition (automation::Parameter::Volume, value);

        if (axis == ValueAxis::pan)
            return valueToAxisPosition (automation::Parameter::Pan, value);

        if (std::isnan (value))
            return 0.0f;

        return juce::jlimit (0.0f, 1.0f, value);
    }

    inline float yForValue (ValueAxis axis, float value, juce::Rectangle<int> band) noexcept
    {
        if (axis == ValueAxis::volume)
            return yForValue (automation::Parameter::Volume, value, band);

        if (axis == ValueAxis::pan)
            return yForValue (automation::Parameter::Pan, value, band);

        const auto pos = juce::jlimit (0.0f, 1.0f, valueToAxisPosition (ValueAxis::normalized,
                                                                        value));
        return (float) band.getBottom() - pos * (float) band.getHeight();
    }

    inline float valueForY (ValueAxis axis, float y, juce::Rectangle<int> band) noexcept
    {
        if (axis == ValueAxis::volume)
            return valueForY (automation::Parameter::Volume, y, band);

        if (axis == ValueAxis::pan)
            return valueForY (automation::Parameter::Pan, y, band);

        const auto h = (float) juce::jmax (1, band.getHeight());
        const auto pos = juce::jlimit (0.0f, 1.0f, ((float) band.getBottom() - y) / h);
        return pos;
    }

    /** P2-2d: curve value at `timeSeconds` for the plugin (normalized 0..1) axis.
        The pan curve mapping is affine (pan = 2n-1) and the Bézier/linear maths is
        affine in y, so evaluating the engine-compatible curve in the pan domain
        gives the exact normalized value back without duplicating the bezier code. */
    template <typename PointAt>
    inline float valueAtAxisCore (int count, ValueAxis axis, double timeSeconds,
                                  float fallbackValue, PointAt pointAt) noexcept
    {
        if (axis == ValueAxis::volume)
            return autocurve::valueAtCore (count, automation::Parameter::Volume, timeSeconds,
                                           fallbackValue, pointAt);

        if (axis == ValueAxis::pan)
            return autocurve::valueAtCore (count, automation::Parameter::Pan, timeSeconds,
                                           fallbackValue, pointAt);

        if (count <= 0)
            return juce::jlimit (0.0f, 1.0f, std::isfinite (fallbackValue) ? fallbackValue : 0.0f);

        const auto panAt = [pointAt] (int i) -> automation::Point
        {
            auto point = pointAt (i);
            const auto n = std::isfinite (point.value) ? juce::jlimit (0.0f, 1.0f, point.value)
                                                       : 0.0f;
            point.value = n * 2.0f - 1.0f;
            return point;
        };
        const auto fallbackN = std::isfinite (fallbackValue)
                                   ? juce::jlimit (0.0f, 1.0f, fallbackValue)
                                   : 0.0f;
        const auto panValue = autocurve::valueAtCore (count, automation::Parameter::Pan,
                                                      timeSeconds, fallbackN * 2.0f - 1.0f,
                                                      panAt);
        return juce::jlimit (0.0f, 1.0f, (panValue + 1.0f) * 0.5f);
    }

    inline float valueAtAxis (const std::vector<automation::Point>& points, ValueAxis axis,
                              double timeSeconds, float fallbackValue) noexcept
    {
        return valueAtAxisCore ((int) points.size(), axis, timeSeconds, fallbackValue,
                                [&points] (int i) -> const automation::Point&
                                { return points[(size_t) i]; });
    }

    /** P2-2d: shape handle position on the normalized axis (parameter units). */
    inline autocurve::HandlePosition shapeHandleForAxis (ValueAxis axis, double x1,
                                                         float value1, double x2,
                                                         float value2, float curve) noexcept
    {
        if (axis == ValueAxis::volume)
            return autocurve::shapeHandleFor (automation::Parameter::Volume, x1, value1, x2,
                                              value2, curve);

        if (axis == ValueAxis::pan)
            return autocurve::shapeHandleFor (automation::Parameter::Pan, x1, value1, x2,
                                              value2, curve);

        const auto v1 = std::isfinite (value1) ? juce::jlimit (0.0f, 1.0f, value1) : 0.0f;
        const auto v2 = std::isfinite (value2) ? juce::jlimit (0.0f, 1.0f, value2) : 0.0f;
        auto handle = autocurve::shapeHandleFor (automation::Parameter::Pan, x1, v1 * 2.0f - 1.0f,
                                                 x2, v2 * 2.0f - 1.0f, curve);

        if (handle.valid)
            handle.value = juce::jlimit (0.0f, 1.0f, (handle.value + 1.0f) * 0.5f);

        return handle;
    }

    inline autocurve::HandlePosition shapeHandleAxis (
        const std::vector<automation::Point>& points, ValueAxis axis, int index) noexcept
    {
        if (index < 0 || index + 1 >= (int) points.size())
            return {};

        const auto& p1 = points[(size_t) index];
        const auto& p2 = points[(size_t) (index + 1)];
        return shapeHandleForAxis (axis, p1.timeSeconds, p1.value, p2.timeSeconds, p2.value,
                                   p1.curve);
    }

    //--------------------------------------------------------------------------
    // Two Bezier handles ("whiskers") per SELECTED point in the TE model.
    //
    // Tracktion's `AutomationCurve` stores ONE scalar `curve` per point describing
    // the segment to the NEXT point (`i -> i+1`). A selected point therefore owns:
    //   * an out-handle (if `i+1 < size`) that edits `points[i].curve`
    //     (the segment to the right), and
    //   * an in-handle (if `i > 0`) that edits `points[i-1].curve`
    //     (the segment to the left).
    // Both are the same engine shape handle of their segment (`shapeHandleAxis`
    // with the segment's left point), so dragging either end changes the one scalar
    // of that segment and the drawn diamond reflects it. Edge points have only the
    // handle of the segment they actually touch; a single point has none.
    enum class ShapeHandleSide
    {
        incoming,
        outgoing
    };

    /** Selected point that owns a handle dragged from a segment's curve-owner
        (`curvePointIndex`): an OUT-handle belongs to the curve owner, an IN-handle
        belongs to the point at the segment's right end (owner + 1). Pure so the
        MainComponent drag wiring is unit-testable (C8). */
    inline int shapeHandleDragSelectedPoint (int curvePointIndex,
                                             ShapeHandleSide side) noexcept
    {
        return side == ShapeHandleSide::incoming ? curvePointIndex + 1 : curvePointIndex;
    }

    /** Preview substitution for the shape-handle drag in the lane paint: only the
        curve-owner point's `curve` changes while dragging; every other point is
        returned unchanged (C8 — pure wiring helper, unit-tested). */
    inline automation::Point shapeDragPreviewPoint (const automation::Point& point, int index,
                                                    int dragCurvePointIndex,
                                                    float previewCurve) noexcept
    {
        if (index != dragCurvePointIndex)
            return point;

        auto preview = point;
        preview.curve = previewCurve;
        return preview;
    }

    struct ShapeHandleReference
    {
        int selectedPointIndex = -1;   ///< selected point the handle is drawn for
        int curvePointIndex = -1;      ///< point whose `curve` the handle edits
        ShapeHandleSide side = ShapeHandleSide::outgoing;
    };

    /** Curve-owner point index for the selected point's `side` handle, or -1 when
        that handle does not exist (first point has no in-handle, last has no
        out-handle, out-of-range index/none points -> -1). */
    inline int shapeHandleCurvePointIndex (int selectedPointIndex, int pointCount,
                                           ShapeHandleSide side) noexcept
    {
        if (selectedPointIndex < 0 || selectedPointIndex >= pointCount)
            return -1;

        if (side == ShapeHandleSide::incoming)
            return selectedPointIndex > 0 ? selectedPointIndex - 1 : -1;

        return selectedPointIndex + 1 < pointCount ? selectedPointIndex : -1;
    }

    /** All handles visible for the selected point (incoming first, then outgoing). */
    inline std::vector<ShapeHandleReference> shapeHandleReferences (int selectedPointIndex,
                                                                    int pointCount)
    {
        std::vector<ShapeHandleReference> out;

        for (const auto side : { ShapeHandleSide::incoming, ShapeHandleSide::outgoing })
        {
            const auto curveIndex = shapeHandleCurvePointIndex (selectedPointIndex, pointCount,
                                                                side);

            if (curveIndex >= 0)
                out.push_back ({ selectedPointIndex, curveIndex, side });
        }

        return out;
    }

    inline std::vector<ShapeHandleReference> shapeHandleReferences (
        const std::vector<automation::Point>& points, int selectedPointIndex)
    {
        return shapeHandleReferences (selectedPointIndex, (int) points.size());
    }

    /** Engine handle position for the selected point's incoming segment (edits
        `selected-1.curve`); invalid at the first point / empty / single curve. */
    inline autocurve::HandlePosition incomingShapeHandleAxis (
        const std::vector<automation::Point>& points, ValueAxis axis,
        int selectedIndex) noexcept
    {
        return shapeHandleAxis (
            points, axis,
            shapeHandleCurvePointIndex (selectedIndex, (int) points.size(),
                                        ShapeHandleSide::incoming));
    }

    /** Engine handle position for the selected point's outgoing segment (edits
        `selected.curve`); invalid at the last point. */
    inline autocurve::HandlePosition outgoingShapeHandleAxis (
        const std::vector<automation::Point>& points, ValueAxis axis,
        int selectedIndex) noexcept
    {
        return shapeHandleAxis (
            points, axis,
            shapeHandleCurvePointIndex (selectedIndex, (int) points.size(),
                                        ShapeHandleSide::outgoing));
    }

    inline autocurve::HandlePosition shapeHandleForSelectionAxis (
        const std::vector<automation::Point>& points, ValueAxis axis, int selectedIndex,
        ShapeHandleSide side) noexcept
    {
        return side == ShapeHandleSide::incoming
                   ? incomingShapeHandleAxis (points, axis, selectedIndex)
                   : outgoingShapeHandleAxis (points, axis, selectedIndex);
    }

    inline autocurve::HandlePosition shapeHandleForSelectionAxis (
        const std::vector<automation::Point>& points, automation::Parameter parameter,
        int selectedIndex, ShapeHandleSide side) noexcept
    {
        return shapeHandleForSelectionAxis (points, axisForParameter (parameter),
                                            selectedIndex, side);
    }

    //==========================================================================
    // Point / shape-handle hit zones (screen pixels, independent of zoom)

    inline juce::Point<float> pointPixel (const automation::Point& point, ValueAxis axis,
                                          timeline_view::Window window,
                                          juce::Rectangle<int> trackLaneArea,
                                          juce::Rectangle<int> curveBand) noexcept
    {
        return { (float) autolane::xForTime (point.timeSeconds, window, trackLaneArea),
                 yForValue (axis, point.value, curveBand) };
    }

    inline juce::Point<float> pointPixel (const automation::Point& point,
                                          automation::Parameter parameter,
                                          timeline_view::Window window,
                                          juce::Rectangle<int> trackLaneArea,
                                          juce::Rectangle<int> curveBand) noexcept
    {
        return pointPixel (point, axisForParameter (parameter), window, trackLaneArea,
                           curveBand);
    }

    inline int pointIndexAtAxis (const std::vector<automation::Point>& points, ValueAxis axis,
                                 juce::Point<int> mouse, timeline_view::Window window,
                                 juce::Rectangle<int> trackLaneArea,
                                 juce::Rectangle<int> curveBand,
                                 float hitRadius = (float) pointHitRadius) noexcept
    {
        int bestIndex = -1;
        float bestDistance = 0.0f;
        const auto radiusSq = hitRadius * hitRadius;

        for (int i = 0; i < (int) points.size(); ++i)
        {
            const auto px = pointPixel (points[(size_t) i], axis, window, trackLaneArea,
                                        curveBand);
            const auto dx = px.x - (float) mouse.x;
            const auto dy = px.y - (float) mouse.y;
            const auto distSq = dx * dx + dy * dy;

            if (distSq > radiusSq)
                continue;

            if (bestIndex < 0 || distSq < bestDistance)
            {
                bestIndex = i;
                bestDistance = distSq;
            }
        }

        return bestIndex;
    }

    inline int pointIndexAt (const std::vector<automation::Point>& points,
                             automation::Parameter parameter, juce::Point<int> mouse,
                             timeline_view::Window window,
                             juce::Rectangle<int> trackLaneArea,
                             juce::Rectangle<int> curveBand,
                             float hitRadius = (float) pointHitRadius) noexcept
    {
        return pointIndexAtAxis (points, axisForParameter (parameter), mouse, window,
                                 trackLaneArea, curveBand, hitRadius);
    }

    inline juce::Point<float> shapeHandlePixel (const std::vector<automation::Point>& points,
                                                ValueAxis axis, int index,
                                                timeline_view::Window window,
                                                juce::Rectangle<int> trackLaneArea,
                                                juce::Rectangle<int> curveBand) noexcept
    {
        const auto handle = shapeHandleAxis (points, axis, index);

        if (! handle.valid)
            return {};

        return { (float) autolane::xForTime (handle.timeSeconds, window, trackLaneArea),
                 yForValue (axis, handle.value, curveBand) };
    }

    inline juce::Point<float> shapeHandlePixel (const std::vector<automation::Point>& points,
                                                automation::Parameter parameter, int index,
                                                timeline_view::Window window,
                                                juce::Rectangle<int> trackLaneArea,
                                                juce::Rectangle<int> curveBand) noexcept
    {
        return shapeHandlePixel (points, axisForParameter (parameter), index, window,
                                 trackLaneArea, curveBand);
    }

    inline juce::Point<float> shapeHandlePixelForSelection (
        const std::vector<automation::Point>& points, ValueAxis axis, int selectedIndex,
        ShapeHandleSide side, timeline_view::Window window,
        juce::Rectangle<int> trackLaneArea, juce::Rectangle<int> curveBand) noexcept
    {
        const auto handle = shapeHandleForSelectionAxis (points, axis, selectedIndex, side);

        if (! handle.valid)
            return {};

        return { (float) autolane::xForTime (handle.timeSeconds, window, trackLaneArea),
                 yForValue (axis, handle.value, curveBand) };
    }

    inline juce::Point<float> shapeHandlePixelForSelection (
        const std::vector<automation::Point>& points, automation::Parameter parameter,
        int selectedIndex, ShapeHandleSide side, timeline_view::Window window,
        juce::Rectangle<int> trackLaneArea, juce::Rectangle<int> curveBand) noexcept
    {
        return shapeHandlePixelForSelection (points, axisForParameter (parameter),
                                             selectedIndex, side, window, trackLaneArea,
                                             curveBand);
    }

    struct ShapeHandleHitInfo
    {
        bool hit = false;
        int selectedPointIndex = -1;   ///< selected point the handle belongs to
        int curvePointIndex = -1;      ///< point whose `curve` a drag edits (segment start)
        ShapeHandleSide side = ShapeHandleSide::outgoing;
        float distanceSq = 0.0f;
    };

    /** Nearest of the selected point's in/out handles within `hitRadius` screen px.
        In-handle edits the previous point's curve (segment i-1 -> i), out-handle
        edits the selected point's curve (segment i -> i+1). */
    inline ShapeHandleHitInfo shapeHandleHitInfoAxis (
        const std::vector<automation::Point>& points, ValueAxis axis, int selectedIndex,
        juce::Point<int> mouse, timeline_view::Window window,
        juce::Rectangle<int> trackLaneArea, juce::Rectangle<int> curveBand,
        float hitRadius = (float) shapeHandleHitRadius) noexcept
    {
        ShapeHandleHitInfo best;
        const auto radiusSq = hitRadius * hitRadius;

        for (const auto side : { ShapeHandleSide::incoming, ShapeHandleSide::outgoing })
        {
            const auto curveIndex = shapeHandleCurvePointIndex (
                selectedIndex, (int) points.size(), side);

            if (curveIndex < 0)
                continue;

            const auto handle = shapeHandleAxis (points, axis, curveIndex);

            if (! handle.valid)
                continue;

            const auto x = (float) autolane::xForTime (handle.timeSeconds, window,
                                                      trackLaneArea);
            const auto y = yForValue (axis, handle.value, curveBand);
            const auto dx = x - (float) mouse.x;
            const auto dy = y - (float) mouse.y;
            const auto distSq = dx * dx + dy * dy;

            if (distSq > radiusSq)
                continue;

            // C6 tie-break: an exact distance tie keeps the FIRST side tested —
            // `incoming` comes before `outgoing` in the loop, so a coincident
            // handle pair resolves to the in-handle deterministically.
            if (! best.hit || distSq < best.distanceSq)
            {
                best.hit = true;
                best.selectedPointIndex = selectedIndex;
                best.curvePointIndex = curveIndex;
                best.side = side;
                best.distanceSq = distSq;
            }
        }

        return best;
    }

    inline bool shapeHandleHitAxis (const std::vector<automation::Point>& points, ValueAxis axis,
                                    int selectedIndex, juce::Point<int> mouse,
                                    timeline_view::Window window,
                                    juce::Rectangle<int> trackLaneArea,
                                    juce::Rectangle<int> curveBand,
                                    float hitRadius = (float) shapeHandleHitRadius) noexcept
    {
        return shapeHandleHitInfoAxis (points, axis, selectedIndex, mouse, window,
                                       trackLaneArea, curveBand, hitRadius)
            .hit;
    }

    /** P2-1d fix: one curve-band hit-test with the documented priority
        (point -> Bézier handle -> empty band), shared by hover, mouse-down and
        double-click so they can never disagree. The handles belong to the
        `selectedPointIndex` that is effective at the START of the gesture (a
        mouse-down must not clear the selection before testing the handle). Both
        the selected point's in and out handles are tested. */
    struct CurveBandHit
    {
        int pointIndex = -1;       ///< point under the mouse (priority 1)
        int shapeHandle = -1;      ///< point whose `curve` the hit handle edits (priority 2)
        int shapeSelectedPoint = -1;   ///< selected point whose in/out handle was hit
        ShapeHandleSide shapeSide = ShapeHandleSide::outgoing;
    };

    inline CurveBandHit hitTestCurveBand (
        const std::vector<automation::Point>& points, ValueAxis axis, int selectedPointIndex,
        juce::Point<int> mouse, timeline_view::Window window,
        juce::Rectangle<int> trackLaneArea, juce::Rectangle<int> curveBand,
        float pointRadius = (float) pointHitRadius,
        float handleRadius = (float) shapeHandleHitRadius) noexcept
    {
        CurveBandHit hit;
        hit.pointIndex = pointIndexAtAxis (points, axis, mouse, window, trackLaneArea,
                                           curveBand, pointRadius);

        if (hit.pointIndex >= 0)
            return hit;

        const auto info = shapeHandleHitInfoAxis (points, axis, selectedPointIndex, mouse,
                                                  window, trackLaneArea, curveBand,
                                                  handleRadius);

        if (info.hit)
        {
            hit.shapeHandle = info.curvePointIndex;
            hit.shapeSelectedPoint = info.selectedPointIndex;
            hit.shapeSide = info.side;
        }

        return hit;
    }

    /** Pure mouse-down decision for the curve band with the given selection BEFORE
        the click (point -> Bézier handle -> clear selection). Extracted so the
        selection-clearing regression (handle hovered but not grabbable) is covered
        without a GUI. */
    enum class CurveBandMouseDownAction
    {
        clearSelection,
        dragPoint,
        dragHandle
    };

    struct CurveBandMouseDownDecision
    {
        CurveBandMouseDownAction action = CurveBandMouseDownAction::clearSelection;
        int pointIndex = -1;   ///< dragged point (dragPoint) or handle's curve owner (dragHandle)
        int selectedPointIndex = -1;   ///< selected point owning the dragged handle
        ShapeHandleSide handleSide = ShapeHandleSide::outgoing;
    };

    /** Decision from an already-computed hit (C3: one hit-test per click —
        mouse-down uses the same `CurveBandHit` for the popup branch and the
        point/handle/clear decision). */
    inline CurveBandMouseDownDecision decideCurveBandMouseDown (
        const CurveBandHit& hit) noexcept
    {
        if (hit.pointIndex >= 0)
        {
            CurveBandMouseDownDecision decision;
            decision.action = CurveBandMouseDownAction::dragPoint;
            decision.pointIndex = hit.pointIndex;
            return decision;
        }

        if (hit.shapeHandle >= 0)
        {
            CurveBandMouseDownDecision decision;
            decision.action = CurveBandMouseDownAction::dragHandle;
            decision.pointIndex = hit.shapeHandle;
            decision.selectedPointIndex = hit.shapeSelectedPoint;
            decision.handleSide = hit.shapeSide;
            return decision;
        }

        return {};
    }

    inline CurveBandMouseDownDecision decideCurveBandMouseDown (
        const std::vector<automation::Point>& points, ValueAxis axis, int selectedPointIndex,
        juce::Point<int> mouse, timeline_view::Window window,
        juce::Rectangle<int> trackLaneArea, juce::Rectangle<int> curveBand,
        float pointRadius = (float) pointHitRadius,
        float handleRadius = (float) shapeHandleHitRadius) noexcept
    {
        return decideCurveBandMouseDown (
            hitTestCurveBand (points, axis, selectedPointIndex, mouse, window,
                              trackLaneArea, curveBand, pointRadius, handleRadius));
    }

    /** True when `mouse` is within `hitRadius` screen px of either of the selected
        point's Bézier handles (incoming / outgoing segment). */
    inline bool shapeHandleHit (const std::vector<automation::Point>& points,
                                automation::Parameter parameter, int selectedIndex,
                                juce::Point<int> mouse, timeline_view::Window window,
                                juce::Rectangle<int> trackLaneArea,
                                juce::Rectangle<int> curveBand,
                                float hitRadius = (float) shapeHandleHitRadius) noexcept
    {
        return shapeHandleHitAxis (points, axisForParameter (parameter), selectedIndex, mouse,
                                   window, trackLaneArea, curveBand, hitRadius);
    }
}
