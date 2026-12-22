#include "../include/floyd_warshall.h"

static double getWeight(const Arc& a, WeightMode mode) {
    switch (mode) {
        case WeightMode::LENGTH: return a.length;
        case WeightMode::TIME:   return a.travelTime;
        case WeightMode::COST:   return a.travelTime + a.rebate;
    }
    return a.length;
}

// Time complexity:  O(V^3)
// Space complexity: O(V^2)
FWResult floydWarshall(const Graph& g, WeightMode mode) {
    int V = static_cast<int>(g.nodes.size());
    const double INF = 1e18;

    FWResult res;
    res.dist.assign(V, std::vector<double>(V, INF));
    res.next.assign(V, std::vector<int>(V, -1));

    // Create main diagonal, with dist[i][j] = cost it take from i to j
    for (int i = 0; i < V; ++i) {
        res.dist[i][i] = 0.0;
        res.next[i][i] = i;
    }

    // Directly load weight for each nodes.
    for (const auto& a : g.arcs) {
        double w = getWeight(a, mode);
        if (w < res.dist[a.from][a.to]) {
            res.dist[a.from][a.to] = w;
            res.next[a.from][a.to] = a.to;
        }
    }

    //Dynamic programming, trying to search thru every nodes (k)
    for (int k = 0; k < V; ++k) {   //Allow solution using i, j and k
        for (int i = 0; i < V; ++i) {       //Run through 
            if (res.dist[i][k] >= INF) continue; //Optimize if not be able to go from i to k yet
            for (int j = 0; j < V; ++j) {
                if (res.dist[k][j] >= INF) continue;
                if (res.dist[i][k] + res.dist[k][j] < res.dist[i][j]) {
                    res.dist[i][j] = res.dist[i][k] + res.dist[k][j];   //Connect i j by going thru k
                    res.next[i][j] = res.next[i][k];            //Instruction, first move to go from i to j are also first move o made from i to k
                }
            }
        }
    }

    //Check for negative cycle (Having i with dist[i][i] < 0)
    for (int i = 0; i < V; ++i) {
        if (res.dist[i][i] < 0.0) {
            res.hasNegCycle = true;
            break;
        }
    }

    return res;
}

// Time complexity:  O(V)
// Space complexity: O(V)
std::vector<int> reconstructFWPath(const FWResult& res, int start, int target) {
    std::vector<int> path;
    int V = static_cast<int>(res.dist.size());
    if (res.hasNegCycle) return path;
    if (start < 0 || start >= V || target < 0 || target >= V) return path;
    if (res.next[start][target] == -1) return path;

    int cur = start;
    path.push_back(cur);
    while (cur != target) {
        cur = res.next[cur][target];
        if (cur == -1) return {}; // Just in case
        path.push_back(cur);
    }
    return path;
}