#pragma once

#include <vector>

#include "gurobi_c++.h"
#include "graph.h"

// Solves TSP_P on x̂: find a minimum-cost closed walk on the support graph
// of x̂ that visits every node and uses every 1-edge at least once.
//
// A walk is described by y_e = number of times edge e is used:
//   y_e in {0, 1, 2}                 (a minimal walk never uses an edge 3 times)
//   y_e >= 1          for 1-edges    (the requirement of TSP_P)
//   y(δ(v)) = 2 z_v   for all nodes  (even degree, z_v integer)
//   y(δ(S)) >= 2      for all S      (connectivity, added lazily in a callback)
//
// The model is built once; only the objective changes between calls.
class TspPSolver {
public:
    TspPSolver(const GRBEnv& env, const Graph& xHat);

    // Returns TSP_P(cost) and stores the optimal walk in `walk` (y_e per edge).
    double solve(const std::vector<double>& cost, std::vector<int>& walk);

private:
    const Graph& xHat;
    GRBModel model;
    std::vector<GRBVar> y;
};
