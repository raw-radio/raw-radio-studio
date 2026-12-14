// raw-radio-studio — marker / region placement on the timeline (pure, header-only).
//
// R4 prerequisite (owner report 2026-12-12): a cm import brings `edits.markers` with it,
// but the studio only counted them in the status line — nothing was drawn, so imported
// markers "did not light up". This helper is the ONE place that maps a marker/region
// (seconds) to an x on the ruler or a lane band, using the same `timeline_view::Window`
// as the ruler, the clips and the playhead, so a marker can never drift from the clip it
// marks. Positions are pure maths — unit-tested without a component, allocation-free
// except the small result vector the caller explicitly asks for.
//
// Scope: RENDERING + HIT-TESTING. The ruler hit-test (`hitTest`) says which part of
// a marker a click grabbed (its flag, a region's edge or a region's body), so a drag
// can move/resize it; creating/renaming and writing the result back to the Edit is
// the Session's job (`beginMarkerDrag`/`updateMarkerDrag`/`endMarkerDrag`).

#pragma once

#include <juce_graphics/juce_graphics.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "ui/TimelineMapping.h"

namespace rrs::markers
{
    /** One marker or region as the timeline draws it, in SECONDS. Regions carry an
        `endSeconds` past `startSeconds`; a point marker has both equal. */
    struct MarkerSpan
    {
        double startSeconds = 0.0;
        double endSeconds = 0.0;
        bool isRegion = false;
        juce::String name;
        /** The engine marker id (`Session::MarkerInfo::markerId`), so a hit can be
            handed back to the authoring API. Not part of the placement maths. */
        int markerId = 0;

        bool isRange() const noexcept
        {
            return isRegion && endSeconds > startSeconds + 1.0e-9;
        }
    };

    /** Approximate advance per character for the ruler's mono font (`monoRegular (9)`).
        The placement maths and the painter use the SAME constant, so a label's budget
        and the text that is actually drawn agree. */
    inline constexpr float approxCharWidthPx = 5.6f;

    /** Narrowest label slot worth drawing: anything tighter is just noise. */
    inline constexpr int minLabelPx = 24;

    /** Horizontal gap kept between a marker's flag and its label / the next marker. */
    inline constexpr int labelGapPx = 6;

    /** Longest label we ever draw (a runaway cm title must not eat the ruler). */
    inline constexpr int maxLabelChars = 48;

    /** True when the marker/region overlaps the visible window (a point just at the
        right edge counts, so the flag stays hittable while scrolling past it). */
    inline bool inWindow (const MarkerSpan& span, timeline_view::Window window) noexcept
    {
        // A point marker is a point even when `endSeconds` still holds its default 0:
        // only a range contributes a second edge.
        const auto start = std::min (span.startSeconds,
                                     span.isRange() ? span.endSeconds : span.startSeconds);
        const auto end = std::max (span.startSeconds,
                                   span.isRange() ? span.endSeconds : span.startSeconds);
        const auto windowEnd = window.originSeconds + window.spanSeconds;

        return end >= window.originSeconds && start <= windowEnd;
    }

    /** The x at which `seconds` sits — literally the ruler/clip map, so the three can
        never disagree about where a marker goes. */
    inline int xForMarker (double seconds, timeline_view::Window window,
                           juce::Rectangle<int> area) noexcept
    {
        return timeline_view::xForTime (seconds, window, area);
    }

    // --- Grab offset of a drag (owner review of the ruler drag, 2026-12-14) --------
    //
    // The grab zone is a 5 px half-width, so a press almost never lands exactly on the
    // flag/edge. Mapping the pointer to a time and moving the marker THERE would
    // teleport it by up to 5 px the instant the drag starts; the offset between the
    // pointer and the grabbed edge is therefore remembered at the press and subtracted
    // from every update, so the object stays under the cursor.

    /** Time distance (seconds) from the grabbed marker edge to the pointer at the
        press (`downX`). Positive when the press was right of the edge. */
    inline double grabOffsetSeconds (double edgeSeconds, timeline_view::Window window,
                                     juce::Rectangle<int> area, int downX) noexcept
    {
        return timeline_view::timeForX (downX, window, area) - edgeSeconds;
    }

    /** The edge time a drag at `x` asks for, given the offset captured at the press:
        the inverse of `grabOffsetSeconds`, so `draggedSeconds (downX, ...)` returns the
        edge the user grabbed (no jump) and later x values move it 1:1 with the pointer. */
    inline double draggedSeconds (int x, timeline_view::Window window,
                                  juce::Rectangle<int> area, double grabOffset) noexcept
    {
        return timeline_view::timeForX (x, window, area) - grabOffset;
    }

    /** Label text: the marker's own name when it has one, else its start as `m:ss`
        (ASCII only — the UI gate rejects anything else). */
    inline juce::String labelFor (const MarkerSpan& span)
    {
        auto name = span.name.trim();

        if (name.isNotEmpty())
            return name.substring (0, maxLabelChars);

        const auto total = (int) std::lround (juce::jmax (0.0, span.startSeconds));
        return juce::String (total / 60) + ":" + juce::String (total % 60).paddedLeft ('0', 2);
    }

    /** Cuts `text` so it fits `budgetPx` at `charPx` per character, appending "..".
        Returns an empty string when even two characters do not fit — the caller then
        draws the flag without a label. */
    inline juce::String fitLabel (const juce::String& text, int budgetPx, float charPx)
    {
        if (text.isEmpty() || budgetPx <= 0 || charPx <= 0.0f)
            return {};

        const auto maxChars = (int) std::floor ((double) budgetPx / (double) charPx);

        if (maxChars >= text.length())
            return text;

        if (maxChars < 3)
            return {};

        return text.substring (0, maxChars - 2) + "..";
    }

    /** Half-width (px) of the ruler's grab zone: the same 5 px the click-to-seek on
        a marker flag always used, now shared by the hit-test and the drag. */
    inline constexpr int hitTolerancePx = 5;

    /** What a click on the RULER grabbed. `index` points back into the caller's span
        vector; `none` means "not a marker" (the ruler keeps its seek/scrub). */
    struct Hit
    {
        enum class Kind
        {
            none,
            pointFlag,
            regionStart,
            regionEnd,
            regionBody
        };

        Kind kind = Kind::none;
        int index = -1;

        bool isMarker() const noexcept { return kind != Kind::none; }
    };

    /** Pure 1-D hit-test of the ruler strip at `x`. Priority is FLAG first, then a
        region's EDGES, then its BODY, so a narrow region is still grabbable by its
        edges (its body is not offered when it is thinner than 2x `hitTolerancePx`)
        and a flag packed against a region never loses to the region's band.

        Geometry is the SAME `xForMarker` map the painter uses, so the zone a click
        hits is exactly the zone the user sees. An edge whose time is outside the
        window is NOT hittable even though `xForTime` would clamp it onto the strip
        border (dragging an edge the user cannot see would edit blind), while an
        edge that lands exactly ON the window boundary stays hittable. Nearest wins;
        a tie keeps the earlier marker (and, within one region, its start edge). */
    inline Hit hitTest (const std::vector<MarkerSpan>& spans, timeline_view::Window window,
                        juce::Rectangle<int> area, int x) noexcept
    {
        Hit hit;
        const auto windowEnd = window.originSeconds + window.spanSeconds;

        auto bestDistance = hitTolerancePx + 1;

        auto take = [&hit, &bestDistance] (Hit::Kind kind, int index, int distance)
        {
            if (distance <= hitTolerancePx && distance < bestDistance)
            {
                hit.kind = kind;
                hit.index = index;
                bestDistance = distance;
            }
        };

        // 1. Point-marker flags (regions draw no flag: their edges are offered below).
        for (int i = 0; i < (int) spans.size(); ++i)
        {
            const auto& span = spans[(size_t) i];

            if (span.isRange() || ! inWindow (span, window))
                continue;

            take (Hit::Kind::pointFlag, i,
                  std::abs (xForMarker (span.startSeconds, window, area) - x));
        }

        if (hit.isMarker())
            return hit;

        auto edgeInWindow = [window, windowEnd] (double seconds)
        {
            return seconds >= window.originSeconds - 1.0e-9 && seconds <= windowEnd + 1.0e-9;
        };

        // 2. Region edges: the start is offered before the end on a tie.
        for (int i = 0; i < (int) spans.size(); ++i)
        {
            const auto& span = spans[(size_t) i];

            if (! span.isRange() || ! inWindow (span, window))
                continue;

            if (edgeInWindow (span.startSeconds))
                take (Hit::Kind::regionStart, i,
                      std::abs (xForMarker (span.startSeconds, window, area) - x));

            if (edgeInWindow (span.endSeconds))
                take (Hit::Kind::regionEnd, i,
                      std::abs (xForMarker (span.endSeconds, window, area) - x));
        }

        if (hit.isMarker())
            return hit;

        // 3. Region bodies: a band thinner than twice the tolerance offers no body.
        const auto bodyInset = hitTolerancePx;

        for (int i = 0; i < (int) spans.size(); ++i)
        {
            const auto& span = spans[(size_t) i];

            if (! span.isRange() || ! inWindow (span, window))
                continue;

            const auto startX = xForMarker (span.startSeconds, window, area);
            const auto endX = xForMarker (span.endSeconds, window, area);

            if (endX - startX < 2 * bodyInset)
                continue;

            if (x >= startX + bodyInset && x <= endX - bodyInset)
            {
                hit.kind = Hit::Kind::regionBody;
                hit.index = i;
                return hit;
            }
        }

        return hit;
    }

    /** One drawable marker: where its flag/line sits, and the label slot (already cut
        to width, so the painter never overruns its neighbours). */
    struct Placement
    {
        int index = 0;              // into the caller's span vector
        int x = 0;                  // start x (clamped to `area`)
        int endX = 0;               // region end x (== x for a point marker)
        bool region = false;
        int labelX = 0;
        int labelBudgetPx = 0;
        bool labelVisible = false;
        juce::String label;
    };

    /** Places every marker/region that overlaps `window`, ordered left to right. A
        label starts right of its flag and is clipped at the NEXT marker (or the area's
        right edge), so labels never overlap; the ones that cannot fit `minLabelPx` are
        simply not drawn (their flag/line still is). `index` points back into `spans`.

        `fillPlacements` reuses `out`'s capacity, so the paint path allocates nothing
        after the first frames (the window changes every frame during a take's pan).
        `placeMarkers` is the allocating convenience form used by tests. */
    inline void fillPlacements (const std::vector<MarkerSpan>& spans, timeline_view::Window window,
                                juce::Rectangle<int> area, std::vector<Placement>& out)
    {
        out.clear();

        for (int i = 0; i < (int) spans.size(); ++i)
        {
            const auto& span = spans[(size_t) i];

            if (! inWindow (span, window))
                continue;

            Placement placement;
            placement.index = i;
            placement.region = span.isRange();
            placement.x = xForMarker (span.startSeconds, window, area);
            placement.endX = placement.region ? xForMarker (span.endSeconds, window, area)
                                              : placement.x;
            out.push_back (placement);
        }

        std::stable_sort (out.begin(), out.end(),
                          [] (const Placement& a, const Placement& b) { return a.x < b.x; });

        const auto rightEdge = area.getRight() - labelGapPx;

        for (int i = 0; i < (int) out.size(); ++i)
        {
            auto& placement = out[(size_t) i];
            const auto& span = spans[(size_t) placement.index];

            placement.labelX = placement.x + 3;

            // The slot ends before the NEXT flag (no overlap, ever) and, for a region,
            // before its own end line.
            auto slotEnd = (i + 1 < (int) out.size())
                               ? out[(size_t) i + 1].x - labelGapPx
                               : rightEdge;

            if (placement.region)
                slotEnd = std::min (slotEnd, placement.endX - 2);

            placement.labelBudgetPx = slotEnd - placement.labelX;

            if (placement.labelBudgetPx >= minLabelPx)
            {
                auto label = fitLabel (labelFor (span), placement.labelBudgetPx,
                                       approxCharWidthPx);

                if (label.isNotEmpty())
                {
                    placement.label = label;
                    placement.labelVisible = true;
                }
            }
        }
    }

    inline std::vector<Placement> placeMarkers (const std::vector<MarkerSpan>& spans,
                                                timeline_view::Window window,
                                                juce::Rectangle<int> area)
    {
        std::vector<Placement> placements;
        fillPlacements (spans, window, area, placements);
        return placements;
    }
}
