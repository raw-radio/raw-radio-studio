// raw-radio-studio — one curve-point comparison helper with explicit named
// tolerances (P2-2 review D1; FR-AUT-2/5/7).
//
// The Session API no-op guards (set/offset/point edits) compare curves with a
// tighter tolerance (1e-6) than the MixRecipeApply idempotency snapshot (1e-4):
// recipes are persisted decimal text, the API is exact in-memory floats. Both
// policies are named here so every call site states which contract it implements.
//
// Pure (no JUCE, no engine): unit-tested in tests/test_studio.cpp.

#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace rrs::curvematch
{
    struct Tolerance
    {
        double timeEps = 0.0;
        double valueEps = 0.0;
        double curveEps = 0.0;
    };

    /** Named no-op tolerances:
        * `apiNoOp`    — Session API live curves (exact in-memory floats): 1e-6.
        * `recipeNoOp` — MixRecipeApply exact-snapshot idempotency: 1e-4. */
    struct CurveTolerance
    {
        static constexpr Tolerance apiNoOp { 1.0e-9, 1.0e-6, 1.0e-6 };
        static constexpr Tolerance recipeNoOp { 1.0e-9, 1.0e-4, 1.0e-4 };
    };

    /** Compares two curves point-by-point (same length, time/value/curve within
        `tol`). `valueOfA`/`valueOfB` project the curve value field (default
        `point.value`; legacy track-volume points carry `gainDb`). The comparison
        is intentionally performed in double (avoids float rounding asymmetry);
        the `> eps` form (not `!(<= eps)`) is kept from the original call sites. */
    template <typename PointA, typename PointB, typename ValueOfA, typename ValueOfB>
    inline bool curvesMatchWith (const std::vector<PointA>& a, const std::vector<PointB>& b,
                                 const Tolerance& tol, ValueOfA valueOfA,
                                 ValueOfB valueOfB) noexcept
    {
        if (a.size() != b.size())
            return false;

        for (size_t i = 0; i < a.size(); ++i)
        {
            if (std::abs (a[i].timeSeconds - b[i].timeSeconds) > tol.timeEps)
                return false;

            if (std::abs ((double) valueOfA (a[i]) - (double) valueOfB (b[i])) > tol.valueEps)
                return false;

            if (std::abs ((double) a[i].curve - (double) b[i].curve) > tol.curveEps)
                return false;
        }

        return true;
    }

    template <typename Point>
    inline bool curvesMatch (const std::vector<Point>& a, const std::vector<Point>& b,
                             const Tolerance& tol) noexcept
    {
        const auto valueAt = [] (const Point& point) { return point.value; };
        return curvesMatchWith (a, b, tol, valueAt, valueAt);
    }
}
