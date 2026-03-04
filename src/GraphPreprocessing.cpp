// ======================= Preprocessing.cpp =======================
#include "GraphPreprocessing.hpp"
#include <fstream>
#include <sstream>
#include <iostream>

Digraph Preprocessing::loadInstance(const std::string& filename) {
    Digraph G;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Erro ao abrir arquivo: " << filename << std::endl;
        return G;
    }

    std::string line;
    int nNodes = 0;
    int nArcs = 0;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '%' || line[0] == '#') continue;

        std::stringstream ss(line);
        std::string first;
        ss >> first;

        if (first == "#Nodes:") {
            ss >> nNodes;
            G.n = nNodes;
            G.outAdj.resize(nNodes);
        } else if (first == "%" || first == "NODE") {
            // Required nodes ou dados de nós ignorados por enquanto
        } else if (first == "EDGE" || first == "ARC") {
            int idx, from, to;
            double cost, demand, service;
            ss >> idx >> from >> to >> cost >> demand >> service;
            Arc a { from, to, cost, demand, true };
            G.arcs.push_back(a);
            G.outAdj[from].push_back(G.arcs.size() - 1);
        } else if (first == "NrEl" || first == "NrAs") {
            int idx, from, to;
            double cost;
            ss >> idx >> from >> to >> cost;
            Arc a { from, to, cost, 0.0, false };
            G.arcs.push_back(a);
            G.outAdj[from].push_back(G.arcs.size() - 1);
        }
    }

    return G;
}

