#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include <vector>

struct AdjEdge {
    int to;
    double weight;
};

struct DijkstraResult {
    std::vector<double> dist;
    std::vector<int> parent;
    long long relaxations = 0;
};

// Ban 1: Dijkstra dung mang thuan (O(V^2))
DijkstraResult dijkstraArray(int n, const std::vector<std::vector<AdjEdge>>& adj, int src);

// Ban 2: Dijkstra dung Indexed Min-Heap tu viet (O((V + E) log V))
DijkstraResult dijkstraIndexedHeap(int n, const std::vector<std::vector<AdjEdge>>& adj, int src);

#endif
