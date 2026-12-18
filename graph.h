#pragma once

#include <string>
#include <vector>

// An edge {u, v} of a support graph, carrying its value x_e.
struct Edge {
    int u;
    int v;
    double x;
};

// A weighted graph: the support graph of a point x of P_SEP.
// Edges are stored as a list, so parallel edges are allowed
// (x̂ may have them after collapsing the 1-paths).
struct Graph {
    int numNodes = 0;
    std::vector<Edge> edges;
};

// True if x_e = 1.
bool isOneEdge(const Edge& e);

// Reads a graph from a text file. Format:
//   lines starting with '#' are comments
//   first line:  n m              (number of nodes, number of edges)
//   then m lines: u v x_e         (nodes are 0..n-1, x_e may be written as 1/2)
Graph readGraph(const std::string& path);

// Parses one row of a list of vertices (e.g. a list of ancestors) in CSV form:
//   n,x_01 x_02 ... x_0(n-1) x_12 ... x_(n-2)(n-1)
// i.e. the upper triangle of x in row-major order, n(n-1)/2 values separated
// by spaces (written as fractions like 1/2). Only edges with x_e > 0 are kept.
Graph parseVertexRow(const std::string& line);

// Throws if some node does not satisfy the degree constraint x(δ(v)) = 2.
void checkDegrees(const Graph& g);

// Builds x̂ from x (Definition 3.1): every 1-path of x is replaced by a
// single 1-edge between its two end nodes, and internal nodes are removed.
Graph buildXHat(const Graph& x);

// Returns, for each node, the index of its connected component in the
// subgraph made of the edges e with used[e] == true.
std::vector<int> connectedComponents(const Graph& g, const std::vector<bool>& used);

void printGraph(const Graph& g);
