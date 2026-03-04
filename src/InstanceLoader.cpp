#include "InstanceLoader.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>

// BEN/CARPLIB: KEYWORD : value; LISTA_ARISTAS_REQ has ( i, j ) coste demanda
static void trim(std::string& s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
    while (!s.empty() && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
}

static bool parseKeyword(const std::string& line, std::string& key, std::string& value) {
    size_t colon = line.find(':');
    if (colon == std::string::npos) return false;
    key = line.substr(0, colon);
    value = line.substr(colon + 1);
    trim(key);
    trim(value);
    return true;
}

bool loadInstance(const std::string& filename, Digraph& outG, int& outDepot, double& outCapacity) {
    outG.arcs.clear();
    outG.outAdj.clear();
    outG.n = 0;

    std::ifstream f(filename);
    if (!f.is_open()) {
        std::cerr << "Error: cannot open instance file: " << filename << std::endl;
        return false;
    }

    int vertices = 0;
    outDepot = 1;
    outCapacity = 0.0;
    bool inReqList = false;
    std::string line;

    while (std::getline(f, line)) {
        std::string key, value;
        if (!parseKeyword(line, key, value)) {
            if (inReqList && line.find('(') != std::string::npos) {
                int i, j;
                double coste, demanda;
                if (sscanf(line.c_str(), " ( %d , %d ) %lf %lf", &i, &j, &coste, &demanda) >= 4) {
                    Arc a;
                    a.from = i;
                    a.to = j;
                    a.cost = coste;
                    a.demand = demanda;
                    a.required = true;
                    a.oneWay = false;
                    // Optional suffix U/u/1 = unidirectional (per contracts/input-format-extension.md)
                    size_t pos = line.find(')');
                    if (pos != std::string::npos) {
                        std::string rest = line.substr(pos + 1);
                        trim(rest);
                        // Skip two numbers (coste demanda); then optional U/u/1
                        double d1 = 0, d2 = 0;
                        char extra[8] = "";
                        if (sscanf(rest.c_str(), "%lf %lf %7s", &d1, &d2, extra) >= 3) {
                            if (extra[0] == 'U' || extra[0] == 'u' || (extra[0] == '1' && extra[1] == '\0'))
                                a.oneWay = true;
                        }
                    }
                    outG.arcs.push_back(a);
                    if (outG.n < std::max(i, j)) outG.n = std::max(i, j);
                }
            }
            continue;
        }

        if (key == "VERTICES") vertices = std::atoi(value.c_str());
        else if (key == "CAPACIDAD") outCapacity = std::atof(value.c_str());
        else if (key == "DEPOSITO") outDepot = std::atoi(value.c_str());
        else if (key == "LISTA_ARISTAS_REQ") inReqList = true;
        else if (!key.empty() && key[0] >= 'A' && key[0] <= 'Z') inReqList = false;
    }

    outG.n = std::max(outG.n, vertices);
    if (outG.n <= 0) outG.n = 1;
    outG.outAdj.resize(outG.n + 1);
    for (size_t i = 0; i < outG.arcs.size(); ++i)
        if (outG.arcs[i].from <= outG.n)
            outG.outAdj[outG.arcs[i].from].push_back(static_cast<int>(i));

    if (outCapacity <= 0) {
        std::cerr << "Error: CAPACIDAD missing or invalid in " << filename << std::endl;
        return false;
    }
    return true;
}
