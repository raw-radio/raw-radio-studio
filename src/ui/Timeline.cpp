// raw-radio-studio — basic clickable timeline + playhead (see Timeline.h).

#include "Timeline.h"

#include "TimelineMapping.h"

#include "BrandColours.h"
#include "BrandFonts.h"

#include <cmath>

namespace rrs
{
    Timeline::Timeline (Session& sessionRef)
        : session (sessionRef)
    {
        setTooltip ("Click or drag to move the playhead. Shift-drag to select a "
                    "region, then use Export region.");
    }

    //==============================================================================
    int Timeline::xForTime (double seconds, rrs::timeline_view::Window window,
                            juce::Rectangle<int> area) noexcept
    {
        return timeline_view::xForTime (seconds, window, area);
    }

    double Timeline::timeForX (int x, rrs::timeline_view::Window window,
                               juce::Rectangle<int> area) noexcept
    {
        return timeline_view::timeForX (x, window, area);
    }

    void Timeline::setWindow (rrs::timeline_view::Window newWindow)
    {
        window = newWindow;
    }

    void Timeline::setMarkers (std::vector<rrs::markers::MarkerSpan> markersToDraw)
    {
        markers = std::move (markersToDraw);
    }

    //==============================================================================
    void Timeline::seekFromX (int x)
    {
        if (! isEnabled() || session.getEdit() == nullptr)
            return;

        session.setPositionSeconds (timeForX (x, window, getLocalBounds()));
        repaint();
    }

    void Timeline::mouseDown (const juce::MouseEvent& e)
    {
        // A plain click ON a marker flag jumps the playhead to it (the flag is drawn
        // exactly where `xForMarker` says, so the hit zone is its own 5 px). Shift is
        // left alone: it starts a region selection, marker under the pointer or not.
        if (! e.mods.isShiftDown())
        {
            const auto bounds = getLocalBounds();
            const auto hitZone = 5;

            for (auto& span : markers)
            {
                if (! rrs::markers::inWindow (span, window))
                    continue;

                if (std::abs (rrs::markers::xForMarker (span.startSeconds, window, bounds)
                              - e.getPosition().x) <= hitZone)
                {
                    session.setPositionSeconds (span.startSeconds);
                    repaint();
                    return;
                }
            }
        }

        // Shift-drag creates an export region (FR-EXP-2); a plain click keeps
        // the existing scrub/seek behaviour and clears any stale selection.
        if (e.mods.isShiftDown())
        {
            selecting = true;
            selectAnchorSeconds = timeForX (e.getPosition().x, window, getLocalBounds());
            session.setSelectionSeconds (selectAnchorSeconds, selectAnchorSeconds);
        }
        else
        {
            selecting = false;
            session.clearSelection();
            scrubbing = true;
            seekFromX (e.getPosition().x);
        }

        repaint();
    }

    void Timeline::mouseDrag (const juce::MouseEvent& e)
    {
        if (selecting)
        {
            session.setSelectionSeconds (selectAnchorSeconds,
                                         timeForX (e.getPosition().x, window, getLocalBounds()));
            repaint();
            return;
        }

        if (scrubbing)
            seekFromX (e.getPosition().x);
    }

    void Timeline::mouseUp (const juce::MouseEvent&)
    {
        scrubbing = false;
        selecting = false;
    }

    //==============================================================================
    double Timeline::chooseTickStep (double length, int widthPx) noexcept
    {
        static constexpr double steps[] = { 1.0, 2.0, 5.0, 10.0, 15.0, 30.0,
                                            60.0, 120.0, 300.0, 600.0, 900.0, 1800.0, 3600.0 };
        constexpr int numSteps = (int) (sizeof (steps) / sizeof (steps[0]));
        const auto maxTicks = juce::jmax (2, widthPx / 70);

        for (int i = 0; i < numSteps; ++i)
            if (length / steps[i] <= (double) maxTicks)
                return steps[i];

        return steps[numSteps - 1];
    }

    juce::String Timeline::formatRulerTime (double seconds)
    {
        const auto total = (int) std::lround (juce::jmax (0.0, seconds));
        return juce::String::formatted ("%d:%02d", total / 60, total % 60);
    }

    //==============================================================================
    void Timeline::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds();
        const auto enabled = isEnabled();

        g.setColour (brand::bgPanel);
        g.fillRoundedRectangle (bounds.toFloat(), 6.0f);

        if (session.getEdit() == nullptr)
        {
            g.setColour (brand::textTertiary);
            g.setFont (brand::uiRegular (11.0f));
            g.drawText ("Timeline", bounds.reduced (10, 0), juce::Justification::centredLeft);
            return;
        }

        const auto length   = juce::jmax (timeline_view::minSpanSeconds, window.spanSeconds);
        const auto position = session.getPositionSeconds();

        // Region selection (FR-EXP-2): a translucent accent band with solid
        // edge lines, drawn under the ticks so the ruler stays legible.
        if (session.hasSelection())
        {
            const auto sx = (float) xForTime (session.getSelectionStartSeconds(), window, bounds);
            const auto ex = (float) xForTime (session.getSelectionEndSeconds(), window, bounds);
            const auto selRect = juce::Rectangle<float> (sx, (float) bounds.getY(),
                                                         juce::jmax (1.0f, ex - sx),
                                                         (float) bounds.getHeight());

            g.setColour (brand::accent.withAlpha (0.22f));
            g.fillRect (selRect);

            g.setColour (brand::accent.withAlpha (0.9f));
            g.fillRect (juce::Rectangle<float> (sx, (float) bounds.getY(), 1.5f,
                                                (float) bounds.getHeight()));
            g.fillRect (juce::Rectangle<float> (ex - 1.5f, (float) bounds.getY(), 1.5f,
                                                (float) bounds.getHeight()));

            // Show the region duration when the band is wide enough to read.
            if (selRect.getWidth() > 64.0f)
            {
                g.setColour (brand::textPrimary);
                g.setFont (brand::monoRegular (9.0f));
                g.drawText (formatRulerTime (session.getSelectionEndSeconds()
                                             - session.getSelectionStartSeconds()),
                            selRect.toNearestInt().reduced (4, 0),
                            juce::Justification::centred);
            }
        }

        // Markers / regions (cm import). Regions paint a translucent band with their
        // name, point markers get a small flag; both use the SAME window and x map as
        // the clips. Labels are pre-cut to their slot (`placeMarkers`), so they never
        // overlap a neighbour; the playhead is drawn last and stays on top.
        {
            rrs::markers::fillPlacements (markers, window, bounds, markerPlacements);

            g.setFont (brand::monoRegular (9.0f));

            for (auto& placement : markerPlacements)
                if (placement.region)
                {
                    const auto x1 = (float) placement.x;
                    const auto x2 = (float) juce::jmax (placement.x + 1, placement.endX);

                    g.setColour (brand::remote.withAlpha (0.16f));
                    g.fillRect (juce::Rectangle<float> (x1, (float) bounds.getY(),
                                                        x2 - x1, (float) bounds.getHeight()));

                    g.setColour (brand::remote.withAlpha (0.6f));
                    g.fillRect (juce::Rectangle<float> (x1, (float) bounds.getY(), 1.0f,
                                                        (float) bounds.getHeight()));
                    g.fillRect (juce::Rectangle<float> (x2 - 1.0f, (float) bounds.getY(), 1.0f,
                                                        (float) bounds.getHeight()));
                }

            for (auto& placement : markerPlacements)
            {
                if (placement.region)
                    continue;

                const auto x = (float) placement.x;

                g.setColour (brand::remote);
                g.fillRect (juce::Rectangle<float> (x, (float) bounds.getY(), 1.0f,
                                                    (float) bounds.getHeight()));

                // Flag: a small pennant hanging from the top edge.
                juce::Path flag;
                flag.addTriangle (x, (float) bounds.getY(), x + 5.0f, (float) bounds.getY(),
                                  x, (float) bounds.getY() + 6.0f);
                g.fillPath (flag);
            }

        }

        // Ticks + labels.
        const auto step = chooseTickStep (length, bounds.getWidth());
        const auto tickY = (float) bounds.getBottom() - 7.0f;

        g.setFont (brand::monoRegular (9.0f));

        // Ticks run across the WINDOW (which is frozen during a take), so they line up
        // with the clips the lanes draw for the same times.
        for (double t = window.originSeconds; t <= window.originSeconds + length + 1.0e-6; t += step)
        {
            const auto tx = (float) xForTime (t, window, bounds);

            g.setColour (enabled ? brand::border : brand::border.withAlpha (0.4f));
            g.fillRect (juce::Rectangle<float> (tx, tickY, 1.0f, 4.0f));

            g.setColour (enabled ? brand::textTertiary : brand::textDisabled);
            g.drawText (formatRulerTime (t),
                        juce::Rectangle<int> ((int) tx - 26, bounds.getY() + 2, 52, 12),
                        juce::Justification::centred);
        }

        // Marker/region labels LAST (after the tick labels), each on its own small
        // backdrop: an imported marker's name stays readable and two labels can never
        // run into each other (their slots were cut by `placeMarkers`).
        g.setFont (brand::monoRegular (9.0f));

        for (auto& placement : markerPlacements)
        {
            if (! placement.labelVisible)
                continue;

            const auto textWidth = (int) std::ceil ((float) placement.label.length()
                                                    * rrs::markers::approxCharWidthPx);
            const auto width = juce::jlimit (1, juce::jmax (1, placement.labelBudgetPx),
                                             textWidth + 4);

            const juce::Rectangle<int> labelRect (placement.labelX, bounds.getY() + 1,
                                                  width, 12);

            g.setColour (brand::bgWindow.withAlpha (0.88f));
            g.fillRoundedRectangle (labelRect.toFloat(), 2.0f);

            g.setColour (brand::remote);
            g.drawText (placement.label, labelRect.reduced (2, 0),
                        juce::Justification::centredLeft, true);
        }

        // Playhead: a full-height line with a small triangular head so it reads
        // as a transport marker, not a tick.
        // Same rule as the lanes: a playhead left of the (frozen) window is not drawn
        // rather than pinned to the left edge.
        if (position < window.originSeconds)
            return;

        const auto px = (float) xForTime (position, window, bounds);
        const auto head = (float) bounds.getY();

        g.setColour (enabled ? brand::accent : brand::textDisabled);
        g.fillRect (juce::Rectangle<float> (px - 1.0f, (float) bounds.getY(), 2.0f, (float) bounds.getHeight()));

        juce::Path marker;
        marker.addTriangle (px - 5.0f, head, px + 5.0f, head, px, head + 6.0f);
        g.fillPath (marker);
    }
}
