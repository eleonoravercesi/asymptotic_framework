#include "graph.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <queue>
#include <sstream>
#include <stdexcept>

bool isOneEdge(const Edge& e) {
    return e.x > 1.0 - 1e-9;
}

// Parses a number written either as a decimal ("0.5") or as a fraction ("1/2").
static double parseValue(const std::string& text) {
    size_t slash = text.find('/');
    if (slash == std::string::npos) {
        return std::stod(text);
    }
    return std::stod(text.substr(0, slash)) / std::stod(text.substr(slash + 1));
}

Graph readGraph(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open file " + path);
    }

    // Collect the non-empty, non-comment lines.
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line[0] != '#') {
            lines.push_back(line);
        }
    }
    if (lines.empty()) {
        throw std::runtime_error("Empty file " + path);
    }

    Graph g;
    int numEdges;
    std::istringstream header(lines[0]);
    header >> g.numNodes >> numEdges;

    for (int i = 1; i <= numEdges; ++i) {
        std::istringstream row(lines.at(i));
        Edge e{};
        std::string value;
        row >> e.u >> e.v >> value;
        e.x = parseValue(value);
        g.edges.push_back(e);
    }
    return g;
}

Graph parseVertexRow(const std::string& line) {
    size_t comma = line.find(',');
    Graph g;
    g.numNodes = std::stoi(line.substr(0, comma));
    std::istringstream values(line.substr(comma + 1));

    // Upper triangle, row by row: (0,1), (0,2), ..., (0,n-1), (1,2), ...
    for (int u = 0; u < g.numNodes; ++u) {
        for (int v = u + 1; v < g.numNodes; ++v) {
            std::string value;
            if (!(values >> value)) {
                throw std::runtime_error("Too few values in line: " + line);
            }
            double x = parseValue(value);
            if (x > 1e-9) {
                g.edges.push_back({u, v, x});
            }
        }
    }
    checkDegrees(g);
    return g;
}

void checkDegrees(const Graph& g) {
    std::vector<double> degree(g.numNodes, 0.0);
    for (const Edge& e : g.edges) {
        degree[e.u] += e.x;
        degree[e.v] += e.x;
    }
    for (int v = 0; v < g.numNodes; ++v) {
        if (std::abs(degree[v] - 2.0) > 1e-9) {
            throw std::runtime_error("Node " + std::to_string(v) + " has degree "
                                     + std::to_string(degree[v]) + " instead of 2.");
        }
    }
}

Graph buildXHat(const Graph& x) {
    // incident[v] = indices of the edges touching node v.
    std::vector<std::vector<int>> incident(x.numNodes);
    for (int i = 0; i < (int) x.edges.size(); ++i) {
        incident[x.edges[i].u].push_back(i);
        incident[x.edges[i].v].push_back(i);
    }

    // A node is internal to a 1-path if it touches two 1-edges
    // (then, by the degree constraint, it touches nothing else).
    std::vector<bool> isInternal(x.numNodes, false);
    for (int v = 0; v < x.numNodes; ++v) {
        int oneEdges = 0;
        for (int i : incident[v]) {
            if (isOneEdge(x.edges[i])) {
                oneEdges++;
            }
        }
        isInternal[v] = (oneEdges == 2);
    }

    // Renumber the nodes that survive (the non-internal ones).
    std::vector<int> newIndex(x.numNodes, -1);
    Graph xHat;
    for (int v = 0; v < x.numNodes; ++v) {
        if (!isInternal[v]) {
            newIndex[v] = xHat.numNodes++;
        }
    }

    // Fractional edges are copied as they are.
    for (const Edge& e : x.edges) {
        if (!isOneEdge(e)) {
            xHat.edges.push_back({newIndex[e.u], newIndex[e.v], e.x});
        }
    }

    // Each 1-path is followed from one end node to the other,
    // and replaced by a single 1-edge.
    std::vector<bool> visited(x.edges.size(), false);
    for (int start = 0; start < x.numNodes; ++start) {
        if (isInternal[start]) {
            continue;
        }
        for (int first : incident[start]) {
            if (!isOneEdge(x.edges[first]) || visited[first]) {
                continue;
            }
            int current = start;
            int edge = first;
            while (true) {
                visited[edge] = true;
                const Edge& e = x.edges[edge];
                current = (e.u == current) ? e.v : e.u;
                if (!isInternal[current]) {
                    break;  // reached the other end node
                }
                // Move on to the other 1-edge of the internal node.
                for (int i : incident[current]) {
                    if (i != edge) {
                        edge = i;
                        break;
                    }
                }
            }
            xHat.edges.push_back({newIndex[start], newIndex[current], 1.0});
        }
    }

    // A 1-edge never visited lies on a cycle made only of 1-edges:
    // then x is not a fractional vertex, and x̂ is not defined.
    for (int i = 0; i < (int) x.edges.size(); ++i) {
        if (isOneEdge(x.edges[i]) && !visited[i]) {
            throw std::runtime_error("x has a cycle of 1-edges: x̂ is not defined.");
        }
    }
    return xHat;
}

std::vector<int> connectedComponents(const Graph& g, const std::vector<bool>& used) {
    std::vector<std::vector<int>> neighbors(g.numNodes);
    for (int i = 0; i < (int) g.edges.size(); ++i) {
        if (used[i]) {
            neighbors[g.edges[i].u].push_back(g.edges[i].v);
            neighbors[g.edges[i].v].push_back(g.edges[i].u);
        }
    }

    // Breadth-first search from every node not yet labeled.
    std::vector<int> component(g.numNodes, -1);
    int numComponents = 0;
    for (int source = 0; source < g.numNodes; ++source) {
        if (component[source] != -1) {
            continue;
        }
        std::queue<int> toVisit;
        toVisit.push(source);
        component[source] = numComponents;
        while (!toVisit.empty()) {
            int v = toVisit.front();
            toVisit.pop();
            for (int w : neighbors[v]) {
                if (component[w] == -1) {
                    component[w] = numComponents;
                    toVisit.push(w);
                }
            }
        }
        numComponents++;
    }
    return component;
}

void printGraph(const Graph& g) {
    std::cout << g.numNodes << " nodes, " << g.edges.size() << " edges\n";
    for (int i = 0; i < (int) g.edges.size(); ++i) {
        const Edge& e = g.edges[i];
        std::cout << "  e" << i << " = {" << e.u << ", " << e.v << "}  x = " << e.x << "\n";
    }
}
