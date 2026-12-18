#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#include "gap_hat.h"
#include "graph.h"
#include "gurobi_c++.h"

// A single vertex (edge-list file): print everything in detail.
static void runSingleVertex(const std::string& path) {
    Graph x = readGraph(path);
    std::cout << "Vertex x: ";
    printGraph(x);

    Graph xHat = buildXHat(x);
    std::cout << "\nx̂ (1-paths collapsed): ";
    printGraph(xHat);
    std::cout << "\n";

    GapHatResult result = computeGapHat(xHat);

    std::cout << "\n\\widehat{Gap}(x̂) = " << result.value
              << "   (" << result.iterations << " iterations)\n";
    std::cout << "\nOptimal cost ĉ (normalized, ĉ·x̂ = 1) and optimal walk:\n";
    for (int e = 0; e < (int) xHat.edges.size(); ++e) {
        const Edge& edge = xHat.edges[e];
        std::cout << "  e" << e << " = {" << edge.u << ", " << edge.v << "}"
                  << "   c = " << result.cost[e]
                  << "   used " << result.walk[e] << " times\n";
    }
}

// Seconds elapsed since `start`.
static double secondsSince(std::chrono::steady_clock::time_point start) {
    std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
    return elapsed.count();
}

// Redraws a progress bar on the current line, e.g.
//   [##########----------]  3/6  50%  elapsed 1.2 s
static void printProgress(int done, int total, double elapsed) {
    const int width = 40;
    int filled = (total == 0) ? width : width * done / total;
    std::cout << "\r[" << std::string(filled, '#') << std::string(width - filled, '-') << "]  "
              << done << "/" << total << "  " << (total == 0 ? 100 : 100 * done / total) << "%"
              << "  elapsed " << std::setprecision(1) << elapsed << " s" << std::flush;
}

// A list of vertices (CSV file): the results are written to
// output/<input name>_gap_hat.csv, while a progress bar shows the advancement.
static void runVertexList(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open file " + path);
    }

    // Read all the rows first, to know how many there are.
    std::vector<std::string> rows;
    std::string line;
    std::getline(input, line);  // skip the header "n,xi"
    while (std::getline(input, line)) {
        if (!line.empty()) {
            rows.push_back(line);
        }
    }

    std::filesystem::create_directories("output");
    std::filesystem::path outputPath =
            std::filesystem::path("output") / (std::filesystem::path(path).stem().string() + "_gap_hat.csv");
    std::ofstream output(outputPath);
    output << "n,xi,n_hat,m_hat,gap_hat,iterations,runtime_s,error\n";

    std::cout << std::fixed;
    auto totalStart = std::chrono::steady_clock::now();
    int skipped = 0;
    printProgress(0, (int) rows.size(), 0.0);

    for (int row = 0; row < (int) rows.size(); ++row) {
        const std::string& text = rows[row];
        std::string n = text.substr(0, text.find(','));
        std::string xi = text.substr(text.find(',') + 1);

        auto start = std::chrono::steady_clock::now();
        try {
            Graph x = parseVertexRow(text);
            Graph xHat = buildXHat(x);
            GapHatResult result = computeGapHat(xHat, false);
            double runtime = secondsSince(start);

            output << n << "," << xi << "," << xHat.numNodes << "," << xHat.edges.size() << ","
                   << std::setprecision(10) << result.value << "," << result.iterations << ","
                   << std::setprecision(6) << runtime << ",\n";
        } catch (const std::exception& e) {
            // e.g. a vertex with no fractional edges: x̂ is not defined.
            skipped++;
            output << n << "," << xi << ",,,,,,\"" << e.what() << "\"\n";
        }
        output.flush();  // results are on disk even if the run is interrupted

        printProgress(row + 1, (int) rows.size(), secondsSince(totalStart));
    }

    std::cout << "\n\nProcessed " << rows.size() << " vertices";
    if (skipped > 0) {
        std::cout << " (" << skipped << " skipped, see the error column)";
    }
    std::cout << "\nTotal runtime: " << std::setprecision(3) << secondsSince(totalStart) << " s\n";
    std::cout << "Results written to " << outputPath.string() << "\n";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <vertex file (.txt) | list of vertices (.csv)>\n";
        return 1;
    }
    std::string path = argv[1];
    bool isList = path.size() >= 4 && path.substr(path.size() - 4) == ".csv";

    try {
        if (isList) {
            runVertexList(path);
        } else {
            runSingleVertex(path);
        }
    } catch (const GRBException& e) {
        std::cerr << "Gurobi error " << e.getErrorCode() << ": " << e.getMessage() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
