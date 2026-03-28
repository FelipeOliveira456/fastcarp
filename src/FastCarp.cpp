// ======================= FastCARP.cpp =======================
#include "FastCarp.hpp"
#include "InstanceLoader.hpp"
#include "Paste.hpp"
#include "RouteSerialization.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <queue>
#include <limits>

static double arcPassageCost(const Arc& a, bool firstService) {
    return firstService ? (a.serviceCost > 0 ? a.serviceCost : a.cost) : a.cost;
}

static double computeGiantTourTraversalCost(const GiantTour& gt, const Digraph& G) {
    std::unordered_set<int> servedRequired;
    double total = 0.0;
    for (int aIdx : gt.arcs) {
        if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) continue;
        const Arc& a = G.arcs[aIdx];
        const bool firstService = a.required && servedRequired.insert(aIdx).second;
        total += arcPassageCost(a, firstService);
    }
    return total;
}

static bool hasDirectedPath(const Digraph& G, int src, int dst) {
    if (src == dst) return true;
    int nNodes = static_cast<int>(G.outAdj.size());
    for (const auto& a : G.arcs) nNodes = std::max(nNodes, std::max(a.from, a.to) + 1);
    if (src < 0 || src >= nNodes || dst < 0 || dst >= nNodes) return false;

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
    std::priority_queue<std::pair<double, int>> pq;
    dist[src] = 0.0;
    pq.push({0.0, src});

    while (!pq.empty()) {
        const double curDist = -pq.top().first;
        const int u = pq.top().second;
        pq.pop();
        if (curDist > dist[u]) continue;
        if (u == dst) return true;
        for (int aIdx : adj[u]) {
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) continue;
            const Arc& a = G.arcs[aIdx];
            if (a.to < 0 || a.to >= nNodes) continue;
            const double nd = curDist + a.cost;
            if (nd < dist[a.to]) {
                dist[a.to] = nd;
                pq.push({-nd, a.to});
            }
        }
    }
    return false;
}

static std::vector<int> shortestPathArcIds(const Digraph& G, int src, int dst) {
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
        for (int aIdx : adj[u]) {
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) continue;
            const Arc& a = G.arcs[aIdx];
            if (a.to < 0 || a.to >= nNodes) continue;
            const double nd = curDist + a.cost;
            if (nd < dist[a.to]) {
                dist[a.to] = nd;
                prevArc[a.to] = aIdx;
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

static bool computeAndValidateRouteDemandAndCost(std::vector<Route>& routes,
                                                 const Digraph& G,
                                                 double capacity,
                                                 std::string* reasonOut = nullptr) {
    std::unordered_set<int> servedRequired;
    for (Route& r : routes) {
        double demand = 0.0;
        double duration = 0.0;
        for (int aIdx : r.arcs) {
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) {
                if (reasonOut) *reasonOut = "route contains invalid arc index";
                return false;
            }
            const Arc& a = G.arcs[aIdx];
            const bool firstService = a.required && servedRequired.insert(aIdx).second;
            if (firstService) demand += a.demand;
            duration += arcPassageCost(a, firstService);
        }
        if (demand > capacity + 1e-9) {
            if (reasonOut) *reasonOut = "capacity exceeded";
            return false;
        }
        r.demand = demand;
        r.duration = duration;
    }
    return true;
}

static bool buildFallbackDepotFeasibleRoutes(const Digraph& G,
                                             int depot,
                                             const std::vector<int>& requiredArcIndices,
                                             double capacity,
                                             int maxVehicles,
                                             std::vector<Route>& outRoutes,
                                             double& outCost) {
    outRoutes.clear();
    outCost = 0.0;
    size_t idx = 0;
    while (idx < requiredArcIndices.size()) {
        Route r;
        int cur = depot;
        double routeDemand = 0.0;

        while (idx < requiredArcIndices.size()) {
            const int reqIdx = requiredArcIndices[idx];
            if (reqIdx < 0 || static_cast<size_t>(reqIdx) >= G.arcs.size()) return false;
            const Arc& req = G.arcs[reqIdx];
            if (!req.required) {
                ++idx;
                continue;
            }
            if (req.demand > capacity + 1e-9) return false;

            std::vector<int> toStart = shortestPathArcIds(G, cur, req.from);
            if (cur != req.from && toStart.empty()) break;
            std::vector<int> backToDepot = shortestPathArcIds(G, req.to, depot);
            if (req.to != depot && backToDepot.empty()) {
                if (r.arcs.empty()) return false;
                break;
            }

            if (routeDemand + req.demand > capacity + 1e-9) {
                if (r.arcs.empty()) return false;
                break;
            }

            r.arcs.insert(r.arcs.end(), toStart.begin(), toStart.end());
            r.arcs.push_back(reqIdx);
            routeDemand += req.demand;
            cur = req.to;
            ++idx;
        }

        std::vector<int> back = shortestPathArcIds(G, cur, depot);
        if (cur != depot && back.empty()) return false;
        r.arcs.insert(r.arcs.end(), back.begin(), back.end());
        const bool createdRoute = !r.arcs.empty();
        if (createdRoute) {
            outRoutes.push_back(std::move(r));
        }

        if (maxVehicles > 0 && static_cast<int>(outRoutes.size()) > maxVehicles) {
            return false;
        }

        if (!createdRoute) {
            return false;
        }
    }

    std::string reason;
    if (!computeAndValidateRouteDemandAndCost(outRoutes, G, capacity, &reason)) {
        return false;
    }
    for (const Route& r : outRoutes) {
        outCost += r.duration;
    }
    return true;
}

static bool buildDepotFeasibleRoutesFromTaskArcs(const std::vector<int>& taskArcs,
                                                 const Digraph& G,
                                                 int depot,
                                                 double capacity,
                                                 int maxVehicles,
                                                 std::vector<Route>& outRoutes,
                                                 double& outCost) {
    outRoutes.clear();
    outCost = 0.0;
    if (taskArcs.empty()) return true;

    std::unordered_set<int> servedRequired;
    size_t idx = 0;
    while (idx < taskArcs.size()) {
        Route r;
        int cur = depot;
        double routeDemand = 0.0;
        double routeDuration = 0.0;

        while (idx < taskArcs.size()) {
            const int aIdx = taskArcs[idx];
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) return false;
            const Arc& task = G.arcs[aIdx];

            const bool firstService = task.required && servedRequired.count(aIdx) == 0u;
            const double demandInc = firstService ? task.demand : 0.0;
            if (!r.arcs.empty() && routeDemand + demandInc > capacity + 1e-9) {
                break;
            }
            if (routeDemand + demandInc > capacity + 1e-9) {
                return false;
            }

            std::vector<int> toStart = shortestPathArcIds(G, cur, task.from);
            if (cur != task.from && toStart.empty()) {
                if (r.arcs.empty()) return false;
                break;
            }

            for (int pIdx : toStart) {
                r.arcs.push_back(pIdx);
                routeDuration += G.arcs[pIdx].cost;
            }
            const bool nowService = task.required && servedRequired.insert(aIdx).second;
            if (nowService) routeDemand += task.demand;
            r.arcs.push_back(aIdx);
            routeDuration += arcPassageCost(task, nowService);
            cur = task.to;
            ++idx;
        }

        std::vector<int> back = shortestPathArcIds(G, cur, depot);
        if (cur != depot && back.empty()) return false;
        for (int pIdx : back) {
            r.arcs.push_back(pIdx);
            routeDuration += G.arcs[pIdx].cost;
        }

        if (r.arcs.empty()) return false;
        r.demand = routeDemand;
        r.duration = routeDuration;
        outCost += routeDuration;
        outRoutes.push_back(std::move(r));

        if (maxVehicles > 0 && static_cast<int>(outRoutes.size()) > maxVehicles) return false;
    }

    return true;
}

static bool buildExactlyVehicleRoutesFromTaskArcs(const std::vector<int>& taskArcs,
                                                  const Digraph& G,
                                                  int depot,
                                                  double capacity,
                                                  int targetVehicles,
                                                  std::vector<Route>& outRoutes,
                                                  double& outCost) {
    auto buildRouteForRange = [&](size_t begin, size_t end, Route* outRoute) -> bool {
        if (begin >= end || end > taskArcs.size()) return false;
        Route tmp;
        int cur = depot;
        double routeDemand = 0.0;
        double routeDuration = 0.0;
        for (size_t i = begin; i < end; ++i) {
            const int aIdx = taskArcs[i];
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) return false;
            const Arc& task = G.arcs[aIdx];
            if (!task.required) return false;
            if (task.demand > capacity + 1e-9) return false;
            if (routeDemand + task.demand > capacity + 1e-9) return false;

            std::vector<int> toStart = shortestPathArcIds(G, cur, task.from);
            if (cur != task.from && toStart.empty()) return false;
            for (int pIdx : toStart) {
                if (outRoute) tmp.arcs.push_back(pIdx);
                routeDuration += G.arcs[pIdx].cost;
            }
            if (outRoute) tmp.arcs.push_back(aIdx);
            routeDuration += arcPassageCost(task, true);
            routeDemand += task.demand;
            cur = task.to;
        }

        std::vector<int> back = shortestPathArcIds(G, cur, depot);
        if (cur != depot && back.empty()) return false;
        for (int pIdx : back) {
            if (outRoute) tmp.arcs.push_back(pIdx);
            routeDuration += G.arcs[pIdx].cost;
        }

        if (outRoute) {
            tmp.demand = routeDemand;
            tmp.duration = routeDuration;
            *outRoute = std::move(tmp);
        }
        return true;
    };

    outRoutes.clear();
    outCost = 0.0;
    if (targetVehicles <= 0) return false;
    if (taskArcs.empty()) return false;
    if (static_cast<size_t>(targetVehicles) > taskArcs.size()) return false;

    auto greedyExactBuild = [&]() -> bool {
        outRoutes.clear();
        outCost = 0.0;
        size_t idx = 0;
        for (int vehicle = 0; vehicle < targetVehicles; ++vehicle) {
            const size_t remainingTasks = taskArcs.size() - idx;
            const int remainingVehicles = targetVehicles - vehicle;
            if (remainingTasks < static_cast<size_t>(remainingVehicles)) return false;

            Route r;
            int curNode = depot;
            double routeDemand = 0.0;
            double routeDuration = 0.0;
            int servicedTasks = 0;

            while (idx < taskArcs.size()) {
                const size_t remTasksNow = taskArcs.size() - idx;
                const int remVehiclesNow = targetVehicles - vehicle;
                if (servicedTasks > 0 && remTasksNow == static_cast<size_t>(remVehiclesNow)) break;

                const int aIdx = taskArcs[idx];
                if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) return false;
                const Arc& task = G.arcs[aIdx];
                if (!task.required) return false;
                if (task.demand > capacity + 1e-9) return false;
                if (routeDemand + task.demand > capacity + 1e-9) {
                    if (servicedTasks == 0) return false;
                    break;
                }

                std::vector<int> toStart = shortestPathArcIds(G, curNode, task.from);
                if (curNode != task.from && toStart.empty()) {
                    if (servicedTasks == 0) return false;
                    break;
                }
                std::vector<int> backToDepot = shortestPathArcIds(G, task.to, depot);
                if (task.to != depot && backToDepot.empty()) {
                    if (servicedTasks == 0) return false;
                    break;
                }

                for (int pIdx : toStart) {
                    r.arcs.push_back(pIdx);
                    routeDuration += G.arcs[pIdx].cost;
                }
                r.arcs.push_back(aIdx);
                routeDuration += arcPassageCost(task, true);
                routeDemand += task.demand;
                ++servicedTasks;
                curNode = task.to;
                ++idx;
            }

            if (servicedTasks == 0) return false;
            std::vector<int> back = shortestPathArcIds(G, curNode, depot);
            if (curNode != depot && back.empty()) return false;
            for (int pIdx : back) {
                r.arcs.push_back(pIdx);
                routeDuration += G.arcs[pIdx].cost;
            }

            r.demand = routeDemand;
            r.duration = routeDuration;
            outCost += routeDuration;
            outRoutes.push_back(std::move(r));
        }
        return idx == taskArcs.size() && static_cast<int>(outRoutes.size()) == targetVehicles;
    };

    const size_t complexityEstimate = taskArcs.size() * static_cast<size_t>(targetVehicles);
    if (complexityEstimate > 5000u) {
        return greedyExactBuild();
    }

    const size_t n = taskArcs.size();
    std::vector<char> feasible((n + 1) * (n + 1), 0);
    std::vector<char> feasibleComputed((n + 1) * (n + 1), 0);
    auto key = [&](size_t a, size_t b) { return a * (n + 1) + b; };
    auto segmentFeasible = [&](size_t a, size_t b) -> bool {
        const size_t k = key(a, b);
        if (!feasibleComputed[k]) {
            feasibleComputed[k] = 1;
            feasible[k] = buildRouteForRange(a, b, nullptr) ? 1 : 0;
        }
        return feasible[k] != 0;
    };

    std::vector<std::vector<char>> dp(targetVehicles + 1, std::vector<char>(n + 1, 0));
    std::vector<std::vector<int>> prev(targetVehicles + 1, std::vector<int>(n + 1, -1));
    dp[0][0] = 1;
    for (int v = 1; v <= targetVehicles; ++v) {
        for (size_t i = static_cast<size_t>(v); i <= n; ++i) {
            if (n - i < static_cast<size_t>(targetVehicles - v)) continue;
            for (size_t j = static_cast<size_t>(v - 1); j < i; ++j) {
                if (!dp[v - 1][j]) continue;
                if (!segmentFeasible(j, i)) continue;
                dp[v][i] = 1;
                prev[v][i] = static_cast<int>(j);
                break;
            }
        }
    }
    if (!dp[targetVehicles][n]) return false;

    std::vector<size_t> cuts;
    cuts.reserve(static_cast<size_t>(targetVehicles) + 1);
    cuts.push_back(n);
    size_t cur = n;
    for (int v = targetVehicles; v >= 1; --v) {
        const int p = prev[v][cur];
        if (p < 0) return false;
        cuts.push_back(static_cast<size_t>(p));
        cur = static_cast<size_t>(p);
    }
    if (cuts.back() != 0) return false;
    std::reverse(cuts.begin(), cuts.end());

    for (int v = 0; v < targetVehicles; ++v) {
        const size_t a = cuts[static_cast<size_t>(v)];
        const size_t b = cuts[static_cast<size_t>(v + 1)];
        Route r;
        if (!buildRouteForRange(a, b, &r)) return false;
        outCost += r.duration;
        outRoutes.push_back(std::move(r));
    }

    return true;
}

static bool rebuildDepotFeasibleRoutesFromTaskOrder(const std::vector<Route>& inputRoutes,
                                                    const Digraph& G,
                                                    int depot,
                                                    double capacity,
                                                    int maxVehicles,
                                                    std::vector<Route>& outRoutes,
                                                    double& outCost) {
    std::vector<int> taskArcs;
    for (const Route& r : inputRoutes) {
        taskArcs.insert(taskArcs.end(), r.arcs.begin(), r.arcs.end());
    }
    return buildDepotFeasibleRoutesFromTaskArcs(taskArcs, G, depot, capacity, maxVehicles, outRoutes, outCost);
}

static bool buildDepotFeasibleRouteFromGiantTour(const GiantTour& giantTour,
                                                 const Digraph& G,
                                                 int depot,
                                                 double capacity,
                                                 int maxVehicles,
                                                 std::vector<Route>& outRoutes,
                                                 double& outCost) {
    outRoutes.clear();
    outCost = 0.0;
    if (giantTour.arcs.empty()) return true;
    if (maxVehicles > 0 && maxVehicles < 1) return false;

    const int firstIdx = giantTour.arcs.front();
    const int lastIdx = giantTour.arcs.back();
    if (firstIdx < 0 || lastIdx < 0 ||
        static_cast<size_t>(firstIdx) >= G.arcs.size() ||
        static_cast<size_t>(lastIdx) >= G.arcs.size()) {
        return false;
    }

    std::vector<int> toStart = shortestPathArcIds(G, depot, G.arcs[firstIdx].from);
    if (depot != G.arcs[firstIdx].from && toStart.empty()) return false;
    std::vector<int> back = shortestPathArcIds(G, G.arcs[lastIdx].to, depot);
    if (G.arcs[lastIdx].to != depot && back.empty()) return false;

    Route r;
    r.arcs.reserve(toStart.size() + giantTour.arcs.size() + back.size());
    r.arcs.insert(r.arcs.end(), toStart.begin(), toStart.end());
    r.arcs.insert(r.arcs.end(), giantTour.arcs.begin(), giantTour.arcs.end());
    r.arcs.insert(r.arcs.end(), back.begin(), back.end());
    outRoutes.push_back(std::move(r));

    std::string reason;
    if (!computeAndValidateRouteDemandAndCost(outRoutes, G, capacity, &reason)) {
        return false;
    }
    outCost = outRoutes.front().duration;
    return true;
}

static void rotateGiantTourForDepot(GiantTour& gt, const Digraph& G, int depot) {
    if (gt.arcs.empty()) return;
    const size_t n = gt.arcs.size();
    for (size_t i = 0; i < n; ++i) {
        const int firstIdx = gt.arcs[i];
        const int prevIdx = gt.arcs[(i + n - 1) % n];
        if (firstIdx < 0 || prevIdx < 0 ||
            static_cast<size_t>(firstIdx) >= G.arcs.size() ||
            static_cast<size_t>(prevIdx) >= G.arcs.size()) {
            continue;
        }
        const Arc& first = G.arcs[firstIdx];
        const Arc& prev = G.arcs[prevIdx];
        if (hasDirectedPath(G, depot, first.from) && hasDirectedPath(G, prev.to, depot)) {
            if (i > 0) {
                std::rotate(gt.arcs.begin(), gt.arcs.begin() + static_cast<std::ptrdiff_t>(i), gt.arcs.end());
            }
            return;
        }
    }
}

FastCARP::FastCARP(double vehicleCapacity, double a, int psiVal, int maxVehicles)
    : W(vehicleCapacity), alpha(a), psi(psiVal),
      bestCost_(1e99),
      maxVehicles_(maxVehicles),
      optimiser_(psiVal, vehicleCapacity, a),
      cutter_(vehicleCapacity, a) {}

bool FastCARP::run(const std::string& instanceFile, double runtimeLimit) {
    depot_ = 0;
    double fileCapacity = 0;
    int fileVehicles = -1;
    if (!loadInstance(instanceFile, G, depot_, fileCapacity, nullptr, nullptr, &fileVehicles)) {
        return false;
    }
    if (maxVehicles_ <= 0 && fileVehicles > 0) maxVehicles_ = fileVehicles;
    return solveFromGraph(runtimeLimit);
}

bool FastCARP::runLoaded(const Digraph& graph, int depot, double runtimeLimit) {
    G = graph;
    depot_ = depot;
    return solveFromGraph(runtimeLimit);
}

bool FastCARP::solveFromGraph(double runtimeLimit) {
    std::vector<int> originalRequiredArcIndices;
    originalRequiredArcIndices.reserve(G.arcs.size());
    std::vector<char> originalRequiredMask(G.arcs.size(), 0);
    for (size_t i = 0; i < G.arcs.size(); ++i)
        if (G.arcs[i].required) {
            originalRequiredArcIndices.push_back(static_cast<int>(i));
            originalRequiredMask[i] = 1;
        }

    CreateGiantTour builder(G);
    giantTour = builder.build();

    // CreateGiantTour may augment G with auxiliary arcs marked as required.
    // Only the original instance-required arcs should count for service/capacity/coverage.
    for (size_t i = 0; i < G.arcs.size(); ++i) {
        const bool originalRequired = (i < originalRequiredMask.size() && originalRequiredMask[i] != 0);
        if (!originalRequired) {
            G.arcs[i].required = false;
            G.arcs[i].demand = 0.0;
            G.arcs[i].serviceCost = 0.0;
        }
    }

    rotateGiantTourForDepot(giantTour, G, depot_);
    giantTourCost_ = computeGiantTourTraversalCost(giantTour, G);
    initialSolutionCost_ = 0.0;
    if (giantTour.arcs.empty()) {
        bestRoutes_.clear();
        bestCost_ = 0.0;
        giantTourCost_ = 0.0;
        initialSolutionCost_ = 0.0;
        return true;
    }

    std::vector<double> arcDemand(G.arcs.size(), 0.0);
    for (size_t i = 0; i < G.arcs.size(); ++i)
        arcDemand[i] = G.arcs[i].demand;

    CreateDistricts districtBuilder(giantTour.arcs, arcDemand, W);
    districts = districtBuilder.build();

    computeCurrentSolution(bestRoutes_, bestCost_);
    initialSolutionCost_ = bestCost_;

    auto ensureDepotFeasibleBestRoutes = [&]() {
        std::vector<int> requiredInTourOrder;
        requiredInTourOrder.reserve(originalRequiredArcIndices.size());
        std::unordered_set<int> seenRequired;
        for (int aIdx : giantTour.arcs) {
            if (aIdx < 0 || static_cast<size_t>(aIdx) >= G.arcs.size()) continue;
            if (!G.arcs[aIdx].required) continue;
            if (seenRequired.insert(aIdx).second) requiredInTourOrder.push_back(aIdx);
        }
        if (requiredInTourOrder.size() != originalRequiredArcIndices.size()) {
            requiredInTourOrder = originalRequiredArcIndices;
        }

        if (maxVehicles_ > 0) {
            std::vector<Route> exact;
            double exactCost = 0.0;
            if (buildExactlyVehicleRoutesFromTaskArcs(requiredInTourOrder, G, depot_, W, maxVehicles_, exact, exactCost)) {
                std::string exactErr;
                if (validateSolution(exact, G, depot_, &exactErr)) {
                    bestRoutes_ = std::move(exact);
                    bestCost_ = exactCost;
                    return;
                }
            }
        }

        std::string capError;
        const bool capOk = computeAndValidateRouteDemandAndCost(bestRoutes_, G, W, &capError);
        std::string validationError;
        const bool routeCountOk = (maxVehicles_ <= 0 || static_cast<int>(bestRoutes_.size()) == maxVehicles_);
        const bool valid = validateSolution(bestRoutes_, G, depot_, &validationError);
        if (!capOk || !routeCountOk || !valid) {
            std::vector<Route> rebuilt;
            double rebuiltCost = 0.0;
            if (rebuildDepotFeasibleRoutesFromTaskOrder(bestRoutes_, G, depot_, W, maxVehicles_, rebuilt, rebuiltCost)) {
                std::string rebuiltErr;
                if (validateSolution(rebuilt, G, depot_, &rebuiltErr)) {
                    bestRoutes_ = std::move(rebuilt);
                    bestCost_ = rebuiltCost;
                    return;
                }
            }

            std::vector<Route> requiredOnly;
            double requiredOnlyCost = 0.0;
            if (buildDepotFeasibleRouteFromGiantTour(giantTour, G, depot_, W, maxVehicles_, requiredOnly, requiredOnlyCost)) {
                std::string giantErr;
                if (validateSolution(requiredOnly, G, depot_, &giantErr)) {
                    bestRoutes_ = std::move(requiredOnly);
                    bestCost_ = requiredOnlyCost;
                    return;
                }
            }

            if (buildDepotFeasibleRoutesFromTaskArcs(requiredInTourOrder, G, depot_, W, maxVehicles_, requiredOnly, requiredOnlyCost)) {
                std::string requiredOnlyErr;
                if (validateSolution(requiredOnly, G, depot_, &requiredOnlyErr)) {
                    bestRoutes_ = std::move(requiredOnly);
                    bestCost_ = requiredOnlyCost;
                    return;
                }
            }

            std::vector<Route> repaired;
            double repairedCost = 0.0;
            if (buildFallbackDepotFeasibleRoutes(G, depot_, originalRequiredArcIndices, W, maxVehicles_, repaired, repairedCost)) {
                bestRoutes_ = std::move(repaired);
                bestCost_ = repairedCost;
            } else if (capOk) {
                bestCost_ = 0.0;
                for (const Route& r : bestRoutes_) bestCost_ += r.duration;
            }
        } else {
            bestCost_ = 0.0;
            for (const Route& r : bestRoutes_) bestCost_ += r.duration;
        }
    };

    if (runtimeLimit <= 0.0 || districts.size() < 2) {
        ensureDepotFeasibleBestRoutes();
        return true;
    }

    auto startTime = std::chrono::steady_clock::now();
    int k1 = 0;
    int k2 = 1;
    const size_t maxIterations = 50000;
    size_t iterations = 0;

    while (iterations < maxIterations) {
        ++iterations;
        auto now = std::chrono::steady_clock::now();
        double elapsed = std::chrono::duration<double>(now - startTime).count();
        if (elapsed >= runtimeLimit) break;

        District merged = MergeDistricts::merge(districts[k1], districts[k2]);
        const int oldStart = merged.start;
        const int oldEnd = merged.end;
        const int oldLen = oldEnd - oldStart + 1;
        if (oldStart < 0 || oldEnd >= static_cast<int>(giantTour.arcs.size()) || oldLen <= 0) break;
        if (static_cast<size_t>(oldLen) > 1000000u) break;

        std::vector<Route> newRoutes = optimiser_.run(giantTour, merged, G, U);

        std::vector<int> newSegment;
        for (const auto& r : newRoutes)
            for (int a : r.arcs)
                newSegment.push_back(a);

        const int newLen = static_cast<int>(newSegment.size());
        if (newLen <= 0 || static_cast<size_t>(newLen) > 1000000u) break;
        if (giantTour.arcs.size() - static_cast<size_t>(oldLen) + static_cast<size_t>(newLen) > 1000000u) break;
        const int delta = newLen - oldLen;

        giantTour.arcs.erase(giantTour.arcs.begin() + oldStart, giantTour.arcs.begin() + oldEnd + 1);
        giantTour.arcs.insert(giantTour.arcs.begin() + oldStart, newSegment.begin(), newSegment.end());

        const int tourSize = static_cast<int>(giantTour.arcs.size());
        auto [d1, d2] = SeparateDistrict::separate(District{ 0, newLen - 1, 0.0 });
        districts[k1] = District{ oldStart + d1.start, oldStart + d1.end, 0.0 };
        districts[k2] = District{ oldStart + d2.start, oldStart + d2.end, 0.0 };
        for (int* p : {&districts[k1].start, &districts[k1].end, &districts[k2].start, &districts[k2].end}) {
            if (*p < 0) *p = 0;
            if (*p >= tourSize) *p = tourSize - 1;
        }

        for (size_t i = 0; i < districts.size(); ++i) {
            if (i != static_cast<size_t>(k1) && i != static_cast<size_t>(k2) && districts[i].start > oldEnd) {
                districts[i].start += delta;
                districts[i].end += delta;
                if (districts[i].start < 0) districts[i].start = 0;
                if (districts[i].end >= tourSize) districts[i].end = tourSize - 1;
                if (districts[i].start > districts[i].end) districts[i].start = districts[i].end;
            }
        }

        std::vector<Route> currentRoutes;
        double currentCost = 0.0;
        computeCurrentSolution(currentRoutes, currentCost);
        if (currentCost < bestCost_) {
            bestCost_ = currentCost;
            bestRoutes_ = std::move(currentRoutes);
        }

        k1 = (k1 + 1) % static_cast<int>(districts.size());
        k2 = (k2 + 1) % static_cast<int>(districts.size());
    }

    ensureDepotFeasibleBestRoutes();
    return true;
}

void FastCARP::computeCurrentSolution(std::vector<Route>& outRoutes, double& outCost) const {
    outRoutes.clear();
    outCost = 0.0;
    const int tourSize = static_cast<int>(giantTour.arcs.size());
    for (const auto& d : districts) {
        if (d.start < 0 || d.end >= tourSize || d.start > d.end) continue;
        auto routes = cutter_.splitDistrict(giantTour, d, G);
        for (auto& r : routes) {
            outRoutes.push_back(std::move(r));
            outCost += r.duration;
        }
    }
}
