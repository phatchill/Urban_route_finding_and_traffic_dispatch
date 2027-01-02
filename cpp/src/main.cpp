#include "../include/dijkstra.h"
#include "../include/inputData.h"

#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace {
std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> cols;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty() && item.back() == '\r') {
            item.pop_back();
        }
        cols.push_back(item);
    }
    return cols;
}

GraphData loadGraph(const std::string& nodesPath, const std::string& edgesPath) {
    GraphData data;

    std::ifstream nf(nodesPath);
    if (!nf.is_open()) {
        std::cerr << "Khong mo duoc file: " << nodesPath << "\n";
        return data;
    }
    std::string line;
    std::getline(nf, line); // bo dong header
    while (std::getline(nf, line)) {
        if (line.empty()) continue;
        auto cols = splitCsv(line);
        if (cols.empty()) continue;
        Node node;
        node.id = std::stoi(cols[0]);
        if (cols.size() > 1 && !cols[1].empty()) node.lat = std::stod(cols[1]);
        if (cols.size() > 2 && !cols[2].empty()) node.lon = std::stod(cols[2]);
        if (cols.size() > 3) node.name = cols[3];
        data.nodes.push_back(node);
    }

    std::ifstream ef(edgesPath);
    if (!ef.is_open()) {
        std::cerr << "Khong mo duoc file: " << edgesPath << "\n";
        return data;
    }
    std::getline(ef, line); // bo dong header
    while (std::getline(ef, line)) {
        if (line.empty()) continue;
        auto cols = splitCsv(line);
        if (cols.size() < 3) continue;
        Edge edge;
        edge.u = std::stoi(cols[0]);
        edge.v = std::stoi(cols[1]);
        edge.weight = std::stod(cols[2]);
        data.edges.push_back(edge);
    }

    return data;
}

std::vector<int> buildPath(int target, const std::vector<int>& parent) {
    std::vector<int> path;
    for (int cur = target; cur != -1; cur = parent[cur]) {
        path.push_back(cur);
    }
    std::vector<int> rev(path.rbegin(), path.rend());
    return rev;
}
} // namespace

int main() {
    GraphData data = loadGraph("data/nodes.csv", "data/edges.csv");
    if (data.nodes.empty() || data.edges.empty()) {
        std::cerr << "Du lieu rong. Kiem tra lai data/nodes.csv va data/edges.csv\n";
        return 1;
    }

    // Anh xa ID dinh -> chi so [0..n-1]
    std::unordered_map<int, int> idToIdx;
    int n = static_cast<int>(data.nodes.size());
    for (int i = 0; i < n; ++i) {
        idToIdx[data.nodes[i].id] = i;
    }

    std::vector<std::vector<AdjEdge>> adj(n);
    for (const auto& e : data.edges) {
        if (idToIdx.count(e.u) && idToIdx.count(e.v)) {
            int u = idToIdx[e.u];
            int v = idToIdx[e.v];
            adj[u].push_back({v, e.weight});
            adj[v].push_back({u, e.weight}); // bo dong nay neu do thi co huong
        }
    }

    int srcId = data.nodes.front().id;
    int dstId = data.nodes.back().id;
    std::cout << "Nhap node bat dau (mac dinh " << srcId << "): ";
    std::string input;
    std::getline(std::cin, input);
    if (!input.empty()) srcId = std::stoi(input);

    std::cout << "Nhap node ket thuc (mac dinh " << dstId << "): ";
    std::getline(std::cin, input);
    if (!input.empty()) dstId = std::stoi(input);

    if (!idToIdx.count(srcId) || !idToIdx.count(dstId)) {
        std::cerr << "Node khong ton tai trong nodes.csv!\n";
        return 1;
    }

    int src = idToIdx[srcId];
    int dst = idToIdx[dstId];

    // Chay ban mang thuan
    auto t1 = std::chrono::high_resolution_clock::now();
    DijkstraResult resArr = dijkstraArray(n, adj, src);
    auto t2 = std::chrono::high_resolution_clock::now();
    double usArr = std::chrono::duration<double, std::micro>(t2 - t1).count();

    // Chay ban Indexed Min-Heap
    auto t3 = std::chrono::high_resolution_clock::now();
    DijkstraResult resHeap = dijkstraIndexedHeap(n, adj, src);
    auto t4 = std::chrono::high_resolution_clock::now();
    double usHeap = std::chrono::duration<double, std::micro>(t4 - t3).count();

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n=== SO SANH KET QUA (" << srcId << " -> " << dstId << ") ===\n";
    std::cout << "[Mang O(V^2)]      dist = " << resArr.dist[dst]
              << " | relax = " << resArr.relaxations
              << " | time = " << usArr << " us\n";
    std::cout << "[Indexed Min-Heap] dist = " << resHeap.dist[dst]
              << " | relax = " << resHeap.relaxations
              << " | time = " << usHeap << " us\n";

    bool match = true;
    const double EPS = 1e-9;
    for (int i = 0; i < n; ++i) {
        bool bothInf = std::isinf(resArr.dist[i]) && std::isinf(resHeap.dist[i]);
        if (!bothInf && std::fabs(resArr.dist[i] - resHeap.dist[i]) > EPS) {
            match = false;
            break;
        }
    }
    std::cout << "Kiem tra khop nhau: " << (match ? "KHOP 100%" : "KHAC NHAU") << "\n";

    if (!std::isinf(resHeap.dist[dst])) {
        auto path = buildPath(dst, resHeap.parent);
        std::cout << "Duong di: ";
        for (size_t i = 0; i < path.size(); ++i) {
            std::cout << data.nodes[path[i]].id;
            if (i + 1 < path.size()) std::cout << " -> ";
        }
        std::cout << "\n";
    } else {
        std::cout << "Khong co duong di.\n";
    }

    return 0;
}
