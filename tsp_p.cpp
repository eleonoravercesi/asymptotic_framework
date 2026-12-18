#include "tsp_p.h"

#include <cmath>
#include <stdexcept>

// Gurobi calls this every time it finds a new integer solution.
// If the edges used by the walk do not connect all the nodes, we cut the
// solution off with y(δ(S)) >= 2 for every connected component S.
class ConnectivityCallback : public GRBCallback {
public:
    ConnectivityCallback(const Graph& g, const std::vector<GRBVar>& y) : g(g), y(y) {}

protected:
    void callback() override {
        if (where != GRB_CB_MIPSOL) {
            return;
        }

        std::vector<bool> used(g.edges.size());
        for (int e = 0; e < (int) g.edges.size(); ++e) {
            used[e] = getSolution(y[e]) > 0.5;
        }
        std::vector<int> component = connectedComponents(g, used);

        int numComponents = 0;
        for (int c : component) {
            numComponents = std::max(numComponents, c + 1);
        }
        if (numComponents == 1) {
            return;  // connected: the solution is a valid walk
        }

        for (int S = 0; S < numComponents; ++S) {
            GRBLinExpr cut = 0;
            for (int e = 0; e < (int) g.edges.size(); ++e) {
                bool uInS = (component[g.edges[e].u] == S);
                bool vInS = (component[g.edges[e].v] == S);
                if (uInS != vInS) {
                    cut += y[e];
                }
            }
            addLazy(cut >= 2);
        }
    }

private:
    const Graph& g;
    const std::vector<GRBVar>& y;
};

TspPSolver::TspPSolver(const GRBEnv& env, const Graph& xHat) : xHat(xHat), model(env) {
    // Solve every MIP to proven optimality: TSP_P must be exact.
    model.set(GRB_DoubleParam_MIPGap, 0.0);
    model.set(GRB_IntParam_LazyConstraints, 1);

    // y_e in {0, 1, 2}, and y_e >= 1 on the 1-edges.
    for (const Edge& e : xHat.edges) {
        double lowerBound = isOneEdge(e) ? 1.0 : 0.0;
        y.push_back(model.addVar(lowerBound, 2.0, 0.0, GRB_INTEGER));
    }

    for (int v = 0; v < xHat.numNodes; ++v) {
        GRBLinExpr degree = 0;
        for (int e = 0; e < (int) xHat.edges.size(); ++e) {
            if (xHat.edges[e].u == v || xHat.edges[e].v == v) {
                degree += y[e];
            }
        }
        // Even degree: y(δ(v)) = 2 z_v.
        GRBVar z = model.addVar(0.0, GRB_INFINITY, 0.0, GRB_INTEGER);
        model.addConstr(degree == 2 * z);
        // Every node is visited: the connectivity cut for S = {v}.
        model.addConstr(degree >= 2);
    }
}

double TspPSolver::solve(const std::vector<double>& cost, std::vector<int>& walk) {
    GRBLinExpr objective = 0;
    for (int e = 0; e < (int) xHat.edges.size(); ++e) {
        objective += cost[e] * y[e];
    }
    model.setObjective(objective, GRB_MINIMIZE);

    ConnectivityCallback callback(xHat, y);
    model.setCallback(&callback);
    model.optimize();
    model.setCallback(nullptr);

    if (model.get(GRB_IntAttr_Status) != GRB_OPTIMAL) {
        throw std::runtime_error("TSP_P was not solved to optimality.");
    }

    // Read the walk and compute its cost.
    walk.assign(xHat.edges.size(), 0);
    double value = 0.0;
    for (int e = 0; e < (int) xHat.edges.size(); ++e) {
        walk[e] = (int) std::lround(y[e].get(GRB_DoubleAttr_X));
        value += cost[e] * walk[e];
    }
    return value;
}
