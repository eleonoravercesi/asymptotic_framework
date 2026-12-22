#pragma once

#include <vector>

#include "graph.h"

struct GapHatResult {
    double value;              // \widehat{Gap}(x̂)
    std::vector<double> cost;  // an optimal cost ĉ, normalized so that ĉ·x̂ = 1
    std::vector<int> walk;     // an optimal TSP_P walk for that cost
    int iterations;
};

// Computes \widehat{Gap}(x̂) = max { TSP_P(ĉ) / ĉ·x̂ : ĉ >= 0 } by row generation.
//
// Master LP:    max t
//               s.t. ĉ·x̂ = 1,  ĉ >= 0,
//                    t <= ĉ·y   for every walk y generated so far.
// Separation:   compute TSP_P(ĉ*) at the master optimum (t*, ĉ*).
//               If TSP_P(ĉ*) < t* - tolerance, add its walk to the master and repeat;
//               otherwise t* = \widehat{Gap}(x̂).
// If verbose, the bounds of every iteration are printed.
GapHatResult computeGapHat(const Graph& xHat, bool verbose = true, double tolerance = 1e-6);

// Computes \widehat{Gap}_0(x̂) = max { TSP_P(ĉ) / ĉ·x̂ : ĉ >= 0, ĉ(e) = 0 on every fractional edge },
// with the same row generation (the costs of the fractional edges are fixed to 0).
// By Lemma 4.3, x is fractional negligible if and only if \widehat{Gap}_0(x̂) = \widehat{Gap}(x̂).
// Throws if x̂ has no 1-edges: then no cost satisfies ĉ·x̂ = 1 and \widehat{Gap}_0 is not defined.
GapHatResult computeGapHat0(const Graph& xHat, bool verbose = true, double tolerance = 1e-6);
