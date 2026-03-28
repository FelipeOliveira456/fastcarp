#include "RouteSerialization.hpp"
#include <algorithm>
#include <queue>
#include <unordered_set>
#include <limits>

static std::vector<int> shortestPathArcs(const Digraph& G, int src, int dst) {
    if (src == dst) return {};
    int nNodes = static_cast<int>(G.outAdj.size());
    for (const auto& a : G.arcs) nNodes = std::max(nNodes, std::max(a.from, a.to) + 1);
    if (src < 0 || src >= nNodes || dst < 0 || dst >= nNodes) return {};

    std::vector<std::vector<int>> adj;
    if (static_cast<int>(G.outAdj.size()) >= nNodes) {
        adj = G.outAdj;
    } else {
        adj.assign(nNodes, {});
        for (size_t i = 0; i < G.arcs.size(); ++i) {
            const Arc& a = G.arcs[i];
            if (a.from >= 0 && a.from < nNodes) adj[a.from].push_back(static_cast<int>(i));
        }
    }

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist(nNodes, INF);
    std::vector<int> prevArc(nNodes, -1);
    std::priority_queue<std::pair<double, int>> pq;
    dist[src] = 0.0;
    pq.push({0.0, src});

    while (!pq.empty()) {
        const double curDist = -pq.top().first;
        const int u = pq.top().second;
        pq.pop();
        if (curDist > dist[u]) continue;
        if (u == dst) break;
        for (int arcId : adj[u]) {
            if (arcId < 0 || static_cast<size_t>(arcId) >= G.arcs.size()) continue;
            const Arc& a = G.arcs[arcId];
            if (a.to < 0 || a.to >= nNodes) continue;
            const double nd = curDist + a.cost;
            if (nd < dist[a.to]) {
                dist[a.to] = nd;
                prevArc[a.to] = arcId;
                pq.push({-nd, a.to});
            }
        }
    }

    if (prevArc[dst] < 0) return {};
    std::vector<int> path;
    for (int cur = dst; cur != src; ) {
        int aIdx = prevArc[cur];
        if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) return {};
        path.push_back(aIdx);
        cur = G.arcs[aIdx].from;
    }
    std::reverse(path.begin(), path.end());
    return path;
}

static bool expandRoutesToFeasibleWalks(const std::vector<Route>& routes,
                                        const Digraph& G,
                                        int depot,
                                        std::vector<std::vector<int>>& expandedRoutes,
                                        std::string* reasonOut = nullptr) {
    expandedRoutes.clear();
    for (const auto& r : routes) {
        std::vector<int> walk;
        int cur = depot;
        for (int aIdx : r.arcs) {
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) {
                if (reasonOut) *reasonOut = "route has invalid arc index";
                return false;
            }
            const Arc& task = G.arcs[aIdx];
            auto toTaskStart = shortestPathArcs(G, cur, task.from);
            if (cur != task.from && toTaskStart.empty()) {
                if (reasonOut) *reasonOut = "no path between consecutive route nodes";
                return false;
            }
            walk.insert(walk.end(), toTaskStart.begin(), toTaskStart.end());
            walk.push_back(aIdx);
            cur = task.to;
        }

        auto back = shortestPathArcs(G, cur, depot);
        if (cur != depot && back.empty()) {
            if (reasonOut) *reasonOut = "no path from route end back to depot";
            return false;
        }
        walk.insert(walk.end(), back.begin(), back.end());
        if (!walk.empty()) expandedRoutes.push_back(std::move(walk));
    }
    return true;
}

std::vector<RouteStep> routeToSteps(const Route& r, const Digraph& G) {
    std::vector<RouteStep> steps;
    steps.reserve(r.arcs.size());
    std::unordered_set<int> servedRequired;
    for (int aIdx : r.arcs) {
        if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) continue;
        const auto& a = G.arcs[aIdx];
        const bool isService = a.required && servedRequired.insert(aIdx).second;
        steps.push_back({ a.from, a.to, isService });
    }
    return steps;
}

bool isRouteFeasible(const std::vector<Route>& routes, const Digraph& G, int depot) {
    std::vector<std::vector<int>> expandedRoutes;
    if (!expandRoutesToFeasibleWalks(routes, G, depot, expandedRoutes)) return false;
    for (const auto& expanded : expandedRoutes) {
        if (expanded.empty()) continue;
        if (G.arcs[expanded.front()].from != depot) return false;
        if (G.arcs[expanded.back()].to != depot) return false;
        for (size_t i = 1; i < expanded.size(); ++i) {
            const Arc& prev = G.arcs[expanded[i - 1]];
            const Arc& next = G.arcs[expanded[i]];
            if (prev.to != next.from) return false;
        }
    }
    return true;
}

bool validateSolution(const std::vector<Route>& routes, const Digraph& G, int depot, std::string* errorOut) {
    std::vector<std::vector<int>> expandedRoutes;
    std::string reason;
    if (!expandRoutesToFeasibleWalks(routes, G, depot, expandedRoutes, &reason)) {
        if (errorOut) *errorOut = reason;
        return false;
    }
    for (const auto& expanded : expandedRoutes) {
        if (expanded.empty()) continue;
        if (G.arcs[expanded.front()].from != depot || G.arcs[expanded.back()].to != depot) {
            if (errorOut) *errorOut = "expanded walk does not start/end at depot";
            return false;
        }
        for (size_t i = 1; i < expanded.size(); ++i) {
            const Arc& prev = G.arcs[expanded[i - 1]];
            const Arc& next = G.arcs[expanded[i]];
            if (prev.to != next.from) {
                if (errorOut) *errorOut = "expanded walk is non-contiguous";
                return false;
            }
        }
    }

    std::unordered_set<int> coveredRequired;
    for (const auto& r : routes) {
        for (int aIdx : r.arcs) {
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) {
                if (errorOut) *errorOut = "route contains invalid arc index";
                return false;
            }
            if (G.arcs[aIdx].required) coveredRequired.insert(aIdx);
        }
    }

    for (size_t i = 0; i < G.arcs.size(); ++i) {
        if (G.arcs[i].required && coveredRequired.count(static_cast<int>(i)) == 0u) {
            if (errorOut) *errorOut = "missing required arc coverage";
            return false;
        }
    }
    return true;
}

size_t expandedRouteCount(const std::vector<Route>& routes, const Digraph& G, int depot) {
    std::vector<std::vector<int>> expandedRoutes;
    if (!expandRoutesToFeasibleWalks(routes, G, depot, expandedRoutes)) return 0u;
    return expandedRoutes.size();
}

void writeRoutesToStream(std::ostream& out, const std::vector<Route>& routes, const Digraph& G, int depot) {
    std::unordered_set<int> servedRequired;
    std::vector<std::vector<int>> expandedRoutes;
    if (!expandRoutesToFeasibleWalks(routes, G, depot, expandedRoutes)) {
        out << "# invalid route expansion\n";
        return;
    }
    for (size_t routeIdx = 0; routeIdx < expandedRoutes.size(); ++routeIdx) {
        const auto& expanded = expandedRoutes[routeIdx];
        const double demand = (routeIdx < routes.size() ? routes[routeIdx].demand : 0.0);
        const double duration = (routeIdx < routes.size() ? routes[routeIdx].duration : 0.0);
        out << "vehicle " << (routeIdx + 1) << ": demand " << demand << " cost " << duration << "\n";
        bool first = true;
        for (int aIdx : expanded) {
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) continue;
            const auto& a = G.arcs[aIdx];
            const bool isService = a.required && servedRequired.insert(aIdx).second;
            if (!first) out << ", ";
            out << "(" << a.from << ", " << a.to << ", " << (isService ? "S" : "T") << ")";
            first = false;
        }
        out << "\n\n";
    }
}
