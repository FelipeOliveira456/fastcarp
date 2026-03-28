// FastCARP CLI - load instance, run heuristic (optional loop with --time), print solution.
// Usage: fastcarp <instance_file> <capacity> [--time T] [--alpha A] [--psi P]
//        fastcarp --batch [--time T] [--alpha A] [--psi P]  (process instances/*.dat, write results/, report.pdf)

#include "InstanceLoader.hpp"
#include "FastCarp.hpp"
#include "RouteSerialization.hpp"
#include "ReportGenerator.hpp"
#include "Types.hpp"
#include "Digraph.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <filesystem>

static void printUsage(const char* prog) {
    std::cerr << "Usage: " << (prog ? prog : "fastcarp") << " <instance_file> <capacity> [--time T] [--alpha A] [--psi P]\n";
    std::cerr << "       " << (prog ? prog : "fastcarp") << " --batch [--time T] [--alpha A] [--psi P]\n";
    std::cerr << "  --batch    process all .dat in instances/, write results/ and results/report.pdf\n";
    std::cerr << "  --time T   runtime limit in seconds (default 0 = initial solution only)\n";
    std::cerr << "  --alpha A  safety factor for CutLimit (default 1.0)\n";
    std::cerr << "  --psi P    inner optimisation iterations (default 5)\n";
}

static std::string basenameFromPath(const std::string& path) {
    std::string name = path;
    size_t slash = name.find_last_of("/");
    if (slash != std::string::npos) name = name.substr(slash + 1);
    size_t dot = name.find_last_of('.');
    if (dot != std::string::npos && dot > 0) name = name.substr(0, dot);
    return name;
}

static int runBatch(double timeLimit, double alpha, int psi) {
    const std::string instancesDir = "instances";
    const std::string resultsDir = "results";
    std::vector<ReportRow> rows;

    if (!std::filesystem::is_directory(instancesDir)) {
        std::cerr << "Error: " << instancesDir << "/ not found or not a directory.\n";
        return 1;
    }

    std::vector<std::string> datFiles;
    for (const auto& e : std::filesystem::directory_iterator(instancesDir)) {
        if (!e.is_regular_file()) continue;
        std::string p = e.path().string();
        if (p.size() >= 4 && p.compare(p.size() - 4, 4, ".dat") == 0)
            datFiles.push_back(p);
    }

    for (const std::string& filePath : datFiles) {
        Digraph G;
        int depot = 0;
        double capacity = 0;
        int maxVehicles = -1;
        std::string name;
        double optimal = -1;
        if (!loadInstance(filePath, G, depot, capacity, &name, &optimal, &maxVehicles)) {
            rows.push_back({ basenameFromPath(filePath), name.empty() ? filePath : name, optimal, 0, "FAIL", "load error" });
            continue;
        }
        if (capacity <= 0) capacity = 100.0;

        FastCARP fastcarp(capacity, alpha, psi, maxVehicles);
        bool ok = fastcarp.runLoaded(G, depot, timeLimit);
        const auto& routes = fastcarp.getBestRoutes();
        const double giantTourCost = fastcarp.getGiantTourCost();
        const double initialCost = fastcarp.getInitialSolutionCost();
        double totalCost = fastcarp.getBestCost();
        const size_t feasibleRouteCount = expandedRouteCount(routes, fastcarp.getGraph(), depot);
        std::string feasibilityError;
        bool feasible = validateSolution(routes, fastcarp.getGraph(), depot, &feasibilityError);

        std::string basename = basenameFromPath(filePath);
        std::string outPath = resultsDir + "/" + basename + ".dat";
        std::ofstream out(outPath);
        if (out) {
            out << "giant_tour_cost " << giantTourCost
                << "\ninitial_solution_cost " << initialCost
                << "\nfinal_cost " << totalCost
                << "\ncost " << totalCost
                << "\nroutes " << feasibleRouteCount << "\n\n";
            writeRoutesToStream(out, routes, fastcarp.getGraph(), depot);
        }

        std::ostringstream details;
        details << static_cast<int>(feasibleRouteCount) << " routes";
        int steps = 0;
        for (const auto& r : routes) steps += static_cast<int>(routeToSteps(r, fastcarp.getGraph()).size());
        details << ", " << steps << " steps"
                << ", giant " << giantTourCost
                << ", final " << totalCost
                << ", improvement " << (giantTourCost - totalCost);
        if (!feasible) details << ", invalid: " << feasibilityError;
        rows.push_back({ basename, name.empty() ? basename : name, optimal, totalCost, (ok && feasible) ? "OK" : "FAIL", details.str() });
    }

    writeReport(resultsDir, rows);
    return 0;
}

int main(int argc, char* argv[]) {
    double timeLimit = 0.0;
    double alpha = 1.0;
    int psi = 5;

    if (argc >= 2 && std::strcmp(argv[1], "--batch") == 0) {
        for (int i = 2; i < argc; ++i) {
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
        return runBatch(timeLimit, alpha, psi);
    }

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
    const double giantTourCost = fastcarp.getGiantTourCost();
    const double initialCost = fastcarp.getInitialSolutionCost();
    double totalCost = fastcarp.getBestCost();
    const size_t feasibleRouteCount = expandedRouteCount(routes, fastcarp.getGraph(), fastcarp.getDepot());

    std::cout << "giant_tour_cost: " << giantTourCost
              << "\ninitial_solution_cost: " << initialCost
              << "\nfinal_cost: " << totalCost
              << "\nroutes: " << feasibleRouteCount << "\n";
    for (size_t k = 0; k < routes.size(); ++k) {
        const auto& r = routes[k];
        std::cout << "route " << (k + 1) << ": demand " << r.demand << " cost " << r.duration << "\n";
        for (size_t i = 0; i < r.arcs.size(); ++i)
            std::cout << (i ? " " : "") << r.arcs[i];
        std::cout << "\n";
    }

    std::string basename = basenameFromPath(instanceFile);
    std::string outPath = "results/" + basename + ".dat";
    std::ofstream out(outPath);
    if (out) {
        out << "giant_tour_cost " << giantTourCost
            << "\ninitial_solution_cost " << initialCost
            << "\nfinal_cost " << totalCost
            << "\ncost " << totalCost
            << "\nroutes " << feasibleRouteCount << "\n\n";
        writeRoutesToStream(out, routes, fastcarp.getGraph(), fastcarp.getDepot());
    }

    return 0;
}
