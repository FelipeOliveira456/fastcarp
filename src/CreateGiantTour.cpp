// ======================= CreateGiantTour.cpp =======================
#include "CreateGiantTour.hpp"
#include <queue>
#include <stack>
#include <algorithm>
#include <iostream>

CreateGiantTour::CreateGiantTour(Digraph& g) : G(g) {}

GiantTour CreateGiantTour::build() {
    mergeDeadEndChains();

    int maxNode = 0;
    for (const auto& a : G.arcs) { maxNode = std::max(maxNode, std::max(a.from, a.to)); }
    int nNodes = std::max(G.n, maxNode) + 1;
    std::vector<int> compOf(nNodes, -1);
    int numComps = 0;
    buildRequiredComponents(compOf, numComps, nNodes);

    if (numComps > 1) {
        bool connected = connectComponents(compOf, numComps, nNodes);
        if (!connected) {
            std::cerr << "Error: graph is disconnected (required arcs in multiple components with no connecting path).\n";
            return GiantTour{};
        }
        G.outAdj.assign(nNodes, std::vector<int>());
        for (size_t i = 0; i < G.arcs.size(); ++i)
            if (G.arcs[i].from < nNodes)
                G.outAdj[G.arcs[i].from].push_back(static_cast<int>(i));
    }

    balanceDirectedDegrees(nNodes);
    return runHierholzer(nNodes);
}

void CreateGiantTour::mergeDeadEndChains() {
}

void CreateGiantTour::buildRequiredComponents(std::vector<int>& compOf,
                                              int& numComps, int nNodes) {
    std::vector<std::vector<int>> undirected(nNodes);
    std::vector<char> hasRequired(nNodes, 0);
    for (const auto& a : G.arcs) {
        if (!a.required) continue;
        if (a.from < nNodes && a.to < nNodes) {
            undirected[a.from].push_back(a.to);
            undirected[a.to].push_back(a.from);
            hasRequired[a.from] = 1;
            hasRequired[a.to] = 1;
        }
    }

    for (int i = 0; i < nNodes; ++i) {
        if (!hasRequired[i]) continue;
        if (compOf[i] != -1) continue;
        std::stack<int> st;
        st.push(i);
        compOf[i] = numComps;
        while (!st.empty()) {
            int u = st.top(); st.pop();
            for (int v : undirected[u]) {
                if (compOf[v] == -1) {
                    compOf[v] = numComps;
                    st.push(v);
                }
            }
        }
        numComps++;
    }
}

bool CreateGiantTour::connectComponents(const std::vector<int>& compOf,
                                        int numComps, int nNodes) {
    const double INF = std::numeric_limits<double>::infinity();

    std::vector<double> minCost(numComps, INF);
    std::vector<int> parentU(numComps, -1), parentV(numComps, -1);
    std::vector<bool> used(numComps, false);

    minCost[0] = 0.0;

    auto runMultiSourceDijkstra = [&](int comp,
                                      std::vector<double>& dist,
                                      std::vector<int>& sourceOf) {
        dist.assign(nNodes, INF);
        sourceOf.assign(nNodes, -1);
        std::priority_queue<std::pair<double, int>> pq;

        for (int node = 0; node < nNodes; ++node) {
            if (compOf[node] != comp) continue;
            dist[node] = 0.0;
            sourceOf[node] = node;
            pq.push({0.0, node});
        }

        while (!pq.empty()) {
            const double curDist = -pq.top().first;
            const int u = pq.top().second;
            pq.pop();
            if (curDist > dist[u]) continue;
            if (u < 0 || u >= static_cast<int>(G.outAdj.size())) continue;

            for (int arcId : G.outAdj[u]) {
                if (arcId < 0 || arcId >= static_cast<int>(G.arcs.size())) continue;
                const Arc& a = G.arcs[arcId];
                if (a.to < 0 || a.to >= nNodes) continue;
                const double nd = curDist + a.cost;
                if (nd < dist[a.to]) {
                    dist[a.to] = nd;
                    sourceOf[a.to] = sourceOf[u];
                    pq.push({-nd, a.to});
                }
            }
        }
    };

    for (int it = 0; it < numComps; ++it) {
        int c = -1;
        for (int i = 0; i < numComps; ++i)
            if (!used[i] && (c == -1 || minCost[i] < minCost[c]))
                c = i;
        if (c == -1) return false;
        if (it > 0 && minCost[c] == INF) return false;

        used[c] = true;

        if (parentU[c] >= 0 && parentV[c] >= 0) {
            auto path = shortestPathArcs(parentU[c], parentV[c]);
            if (path.empty()) return false;
            for (int arcId : path)
                G.arcs.push_back(G.arcs[arcId]);
        }

        std::vector<double> dist;
        std::vector<int> sourceOf;
        runMultiSourceDijkstra(c, dist, sourceOf);

        std::vector<double> bestDist(numComps, INF);
        std::vector<int> bestFrom(numComps, -1);
        std::vector<int> bestTo(numComps, -1);
        for (int v = 0; v < nNodes; ++v) {
            int targetComp = compOf[v];
            if (targetComp < 0 || used[targetComp] || targetComp == c) continue;
            if (dist[v] >= INF || sourceOf[v] < 0) continue;
            if (dist[v] < bestDist[targetComp]) {
                bestDist[targetComp] = dist[v];
                bestFrom[targetComp] = sourceOf[v];
                bestTo[targetComp] = v;
            }
        }

        for (int i = 0; i < numComps; ++i) {
            if (used[i]) continue;
            if (bestDist[i] < minCost[i]) {
                minCost[i] = bestDist[i];
                parentU[i] = bestFrom[i];
                parentV[i] = bestTo[i];
            }
        }
    }
    return true;
}

void CreateGiantTour::balanceDirectedDegrees(int nNodes) {
    std::vector<int> in(nNodes, 0), out(nNodes, 0);

    for (const auto& a : G.arcs) {
        if (a.from < nNodes && a.to < nNodes) {
            out[a.from]++;
            in[a.to]++;
        }
    }

    std::vector<int> surplus, deficit;
    for (int i = 0; i < nNodes; ++i) {
        int delta = out[i] - in[i];
        if (delta > 0)
            surplus.insert(surplus.end(), delta, i);
        else if (delta < 0)
            deficit.insert(deficit.end(), -delta, i);
    }

    for (int u : surplus) {
        if (deficit.empty()) break;
        int v = deficit.back(); deficit.pop_back();
        auto path = shortestPathArcs(u, v);
        for (int arcId : path)
            G.arcs.push_back(G.arcs[arcId]);
    }
}

GiantTour CreateGiantTour::runHierholzer(int nNodes) {
    GiantTour tour;
    if (G.arcs.empty()) return tour;

    std::vector<int> idx(nNodes, 0);
    std::vector<std::vector<int>> adj(nNodes);
    for (int i = 0; i < (int)G.arcs.size(); ++i)
        if (G.arcs[i].from < nNodes)
            adj[G.arcs[i].from].push_back(i);

    std::stack<int> st;
    std::stack<int> arcSt;
    st.push(G.arcs[0].from);

    while (!st.empty()) {
        int u = st.top();
        if (idx[u] < (int)adj[u].size()) {
            int arcId = adj[u][idx[u]++];
            st.push(G.arcs[arcId].to);
            arcSt.push(arcId);
        } else {
            st.pop();
            if (!arcSt.empty()) {
                tour.arcs.push_back(arcSt.top());
                arcSt.pop();
            }
        }
    }

    std::reverse(tour.arcs.begin(), tour.arcs.end());
    return tour;
}

double CreateGiantTour::shortestPathCost(int u, int v) const {
    auto path = shortestPathArcs(u, v);
    double sum = 0.0;
    for (int i : path)
        if (i >= 0 && i < (int)G.arcs.size())
            sum += G.arcs[i].cost;
    return path.empty() ? std::numeric_limits<double>::infinity() : sum;
}

std::vector<int> CreateGiantTour::shortestPathArcs(int u, int v) const {
    if (u == v) return {};
    const double INF = std::numeric_limits<double>::infinity();
    int nNodes = 0;
    for (const auto& a : G.arcs) nNodes = std::max(nNodes, std::max(a.from, a.to) + 1);
    nNodes = std::max(nNodes, G.n + 1);

    std::vector<double> dist(nNodes, INF);
    std::vector<int> prevArc(nNodes, -1);
    dist[u] = 0.0;
    std::priority_queue<std::pair<double, int>> pq;
    pq.push({0.0, u});

    while (!pq.empty()) {
        double d = -pq.top().first;
        int x = pq.top().second;
        pq.pop();
        if (d > dist[x]) continue;
        if (x == v) break;
        for (int i : G.outAdj[x]) {
            if (i < 0 || i >= (int)G.arcs.size()) continue;
            const Arc& a = G.arcs[i];
            if (a.to < nNodes && dist[a.to] > dist[x] + a.cost) {
                dist[a.to] = dist[x] + a.cost;
                prevArc[a.to] = i;
                pq.push({-dist[a.to], a.to});
            }
        }
    }

    if (prevArc[v] < 0) return {};
    std::vector<int> path;
    for (int cur = v; cur != u; ) {
        int ai = prevArc[cur];
        if (ai < 0) break;
        path.push_back(ai);
        cur = G.arcs[ai].from;
    }
    std::reverse(path.begin(), path.end());
    return path;
}
