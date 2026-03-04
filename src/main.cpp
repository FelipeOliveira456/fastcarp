// FastCARP CLI - load instance, run heuristic (optional loop with --time), print solution.
// Usage: fastcarp <instance_file> <capacity> [--time T] [--alpha A] [--psi P]

#include "InstanceLoader.hpp"
#include "FastCarp.hpp"
#include "Types.hpp"
#include "Digraph.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>

static void printUsage(const char* prog) {
    std::cerr << "Usage: " << (prog ? prog : "fastcarp") << " <instance_file> <capacity> [--time T] [--alpha A] [--psi P]\n";
    std::cerr << "  --time T   runtime limit in seconds (default 0 = initial solution only)\n";
    std::cerr << "  --alpha A  safety factor for CutLimit (default 1.0)\n";
    std::cerr << "  --psi P    inner optimisation iterations (default 5)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    std::string instanceFile = argv[1];
    double capacity = std::atof(argv[2]);
    if (capacity <= 0) {
        std::cerr << "Error: capacity must be positive.\n";
        return 1;
    }

    double timeLimit = 0.0;
    double alpha = 1.0;
    int psi = 5;

    for (int i = 3; i < argc; ++i) {
        if (std::strcmp(argv[i], "--time") == 0 && i + 1 < argc) {
            timeLimit = std::atof(argv[++i]);
            if (timeLimit < 0) timeLimit = 0;
        } else if (std::strcmp(argv[i], "--alpha") == 0 && i + 1 < argc) {
            alpha = std::atof(argv[++i]);
            if (alpha <= 0) alpha = 1.0;
        } else if (std::strcmp(argv[i], "--psi") == 0 && i + 1 < argc) {
            psi = std::atoi(argv[++i]);
            if (psi < 1) psi = 1;
        }
    }

    FastCARP fastcarp(capacity, alpha, psi);
    if (!fastcarp.run(instanceFile, timeLimit)) {
        std::cerr << "Error: failed to load instance (file missing or malformed).\n";
        return 1;
    }

    const auto& routes = fastcarp.getBestRoutes();
    double totalCost = fastcarp.getBestCost();

    std::cout << "cost: " << totalCost << "\nroutes: " << routes.size() << "\n";
    for (size_t k = 0; k < routes.size(); ++k) {
        const auto& r = routes[k];
        std::cout << "route " << (k + 1) << ": demand " << r.demand << " cost " << r.duration << "\n";
        for (size_t i = 0; i < r.arcs.size(); ++i)
            std::cout << (i ? " " : "") << r.arcs[i];
        std::cout << "\n";
    }
    return 0;
}
