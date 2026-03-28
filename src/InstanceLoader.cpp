#include "InstanceLoader.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <cctype>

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

// .dat format per format.dat and instances/ (e.g. lavras02.dat)
bool loadInstance(const std::string& filename, Digraph& outG, int& outDepot, double& outCapacity,
                  std::string* outName, double* outOptimal, int* outVehicles) {
    outG.arcs.clear();
    outG.outAdj.clear();
    outG.n = 0;
    if (outName) *outName = "";
    if (outOptimal) *outOptimal = -1.0;
    if (outVehicles) *outVehicles = -1;

    std::ifstream f(filename);
    if (!f.is_open()) {
        std::cerr << "Error: cannot open instance file: " << filename << std::endl;
        return false;
    }

    int nNodes = 0;
    outDepot = 1;
    outCapacity = 0.0;
    std::string line;
    enum Section { None, ReE, NrE, ReA, NrA };
    Section section = None;

    while (std::getline(f, line)) {
        std::string key, value;
        if (parseKeyword(line, key, value)) {
            section = None;
            if (key == "Name") { if (outName) *outName = value; }
            else if (key == "Optimal value") { if (outOptimal) *outOptimal = std::atof(value.c_str()); }
            else if (key == "#Vehicles") {
                if (outVehicles) {
                    const int parsed = std::atoi(value.c_str());
                    *outVehicles = (parsed > 0 ? parsed : -1);
                }
            }
            else if (key == "Capacity") outCapacity = std::atof(value.c_str());
            else if (key == "Depot" || key == "Depot Node") outDepot = std::atoi(value.c_str());
            else if (key == "#Nodes") nNodes = std::atoi(value.c_str());
            else if (key == "#Edges") { /* optional */ }
            else if (key == "#Arcs") { /* optional */ }
            else if (key == "#Required E") { /* optional */ }
            else if (key == "#Required A") { /* optional */ }
            continue;
        }

        trim(line);
        if (line.empty()) continue;

        if (line.find("ReE.") == 0 || (line.size() >= 3 && line.substr(0, 3) == "ReE")) { section = ReE; continue; }
        if (line.find("EDGE") == 0 && (line.size() == 4 || line[4] == '\t' || line[4] == ' ')) { section = NrE; continue; }
        if (line.find("ReA.") == 0 || (line.size() >= 3 && line.substr(0, 3) == "ReA")) { section = ReA; continue; }
        if (line.find("ARC") == 0 && (line.size() == 3 || line[3] == '\t' || line[3] == ' ')) { section = NrA; continue; }

        if (section == ReE) {
            int from, to, tcost, demand, scost;
            if (sscanf(line.c_str(), "%*s %d %d %d %d %d", &from, &to, &tcost, &demand, &scost) >= 5) {
                Arc aReq, aRev;
                aReq.from = from; aReq.to = to; aReq.cost = static_cast<double>(tcost); aReq.demand = static_cast<double>(demand);
                aReq.serviceCost = static_cast<double>(scost); aReq.required = true; aReq.oneWay = false;
                aRev.from = to; aRev.to = from; aRev.cost = static_cast<double>(tcost); aRev.demand = 0; aRev.serviceCost = 0;
                aRev.required = false; aRev.oneWay = false;
                outG.arcs.push_back(aReq);
                outG.arcs.push_back(aRev);
                if (outG.n < std::max(from, to)) outG.n = std::max(from, to);
            }
        } else if (section == NrE) {
            int from, to, tcost;
            if (sscanf(line.c_str(), "%*s %d %d %d", &from, &to, &tcost) >= 3) {
                Arc a1, a2;
                a1.from = from; a1.to = to; a1.cost = static_cast<double>(tcost); a1.demand = 0; a1.serviceCost = 0; a1.required = false; a1.oneWay = false;
                a2.from = to; a2.to = from; a2.cost = static_cast<double>(tcost); a2.demand = 0; a2.serviceCost = 0; a2.required = false; a2.oneWay = false;
                outG.arcs.push_back(a1);
                outG.arcs.push_back(a2);
                if (outG.n < std::max(from, to)) outG.n = std::max(from, to);
            }
        } else if (section == ReA) {
            int from, to, tcost, demand, scost;
            if (sscanf(line.c_str(), "%*s %d %d %d %d %d", &from, &to, &tcost, &demand, &scost) >= 5) {
                Arc a;
                a.from = from; a.to = to; a.cost = static_cast<double>(tcost); a.demand = static_cast<double>(demand);
                a.serviceCost = static_cast<double>(scost); a.required = true; a.oneWay = true;
                outG.arcs.push_back(a);
                if (outG.n < std::max(from, to)) outG.n = std::max(from, to);
            }
        } else if (section == NrA) {
            int from, to, tcost;
            if (sscanf(line.c_str(), "%*s %d %d %d", &from, &to, &tcost) >= 3) {
                Arc a;
                a.from = from; a.to = to; a.cost = static_cast<double>(tcost); a.demand = 0; a.serviceCost = 0; a.required = false; a.oneWay = true;
                outG.arcs.push_back(a);
                if (outG.n < std::max(from, to)) outG.n = std::max(from, to);
            }
        }
    }

    outG.n = std::max(outG.n, nNodes);
    if (outG.n <= 0) outG.n = 1;
    outG.outAdj.resize(outG.n + 1);
    for (size_t i = 0; i < outG.arcs.size(); ++i)
        if (outG.arcs[i].from >= 1 && outG.arcs[i].from <= outG.n)
            outG.outAdj[outG.arcs[i].from].push_back(static_cast<int>(i));

    if (outCapacity <= 0) {
        std::cerr << "Error: Capacity missing or invalid in " << filename << std::endl;
        return false;
    }
    return true;
}
