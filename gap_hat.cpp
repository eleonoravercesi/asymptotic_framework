#include "gap_hat.h"

#include <iomanip>
#include <iostream>
#include <stdexcept>

#include "gurobi_c++.h"
#include "tsp_p.h"

// Row generation shared by \widehat{Gap} and \widehat{Gap}_0: if zeroOnFractional,
// the cost of every fractional edge is fixed to 0.
static GapHatResult rowGeneration(const Graph& xHat, bool zeroOnFractional, bool verbose, double tolerance) {
    const int numEdges = (int) xHat.edges.size();

    // A silent Gurobi environment, shared by the master and the separation.
    GRBEnv env(true);
    env.set(GRB_IntParam_OutputFlag, 0);
    env.start();

    // ---- Master LP ----
    GRBModel master(env);
    std::vector<GRBVar> c;
    for (int e = 0; e < numEdges; ++e) {
        bool fixedToZero = zeroOnFractional && !isOneEdge(xHat.edges[e]);
        c.push_back(master.addVar(0.0, fixedToZero ? 0.0 : GRB_INFINITY, 0.0, GRB_CONTINUOUS));
    }
    GRBVar t = master.addVar(0.0, GRB_INFINITY, 1.0, GRB_CONTINUOUS);
    master.set(GRB_IntAttr_ModelSense, GRB_MAXIMIZE);

    // Normalization: ĉ·x̂ = 1.
    GRBLinExpr normalization = 0;
    for (int e = 0; e < numEdges; ++e) {
        normalization += xHat.edges[e].x * c[e];
    }
    master.addConstr(normalization == 1);

    // Adds the constraint t <= ĉ·y for a walk y.
    auto addWalk = [&](const std::vector<int>& walk) {
        GRBLinExpr walkCost = 0;
        for (int e = 0; e < numEdges; ++e) {
            walkCost += walk[e] * c[e];
        }
        master.addConstr(t <= walkCost);
    };

    // A first walk, so that the master is bounded: use every edge twice
    // (even degrees, connected, every 1-edge used).
    addWalk(std::vector<int>(numEdges, 2));

    // ---- Row generation ----
    TspPSolver tspP(env, xHat);
    GapHatResult result;
    result.iterations = 0;

    while (true) {
        result.iterations++;

        master.optimize();
        if (master.get(GRB_IntAttr_Status) != GRB_OPTIMAL) {
            throw std::runtime_error("The master LP was not solved to optimality.");
        }
        double upperBound = t.get(GRB_DoubleAttr_X);
        std::vector<double> cost(numEdges);
        for (int e = 0; e < numEdges; ++e) {
            cost[e] = c[e].get(GRB_DoubleAttr_X);
        }

        // Since ĉ·x̂ = 1, TSP_P(ĉ) is exactly the ratio attained by ĉ:
        // a lower bound on \widehat{Gap}.
        std::vector<int> walk;
        double lowerBound = tspP.solve(cost, walk);

        if (verbose) {
            std::cout << "iteration " << std::setw(3) << result.iterations
                      << "   upper bound t* = " << std::fixed << std::setprecision(6) << upperBound
                      << "   TSP_P(c*) = " << lowerBound << "\n";
        }

        if (lowerBound >= upperBound - tolerance) {
            // No walk is cheaper than t*: the master optimum is the true one.
            result.value = upperBound;
            result.cost = cost;
            result.walk = walk;
            return result;
        }
        addWalk(walk);
    }
}

GapHatResult computeGapHat(const Graph& xHat, bool verbose, double tolerance) {
    return rowGeneration(xHat, false, verbose, tolerance);
}

GapHatResult computeGapHat0(const Graph& xHat, bool verbose, double tolerance) {
    bool hasOneEdge = false;
    for (const Edge& e : xHat.edges) {
        hasOneEdge = hasOneEdge || isOneEdge(e);
    }
    if (!hasOneEdge) {
        throw std::runtime_error("x̂ has no 1-edges: \\widehat{Gap}_0 is not defined.");
    }
    return rowGeneration(xHat, true, verbose, tolerance);
}
