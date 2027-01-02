#include "../include/dijkstra.h"
#include <limits>
#include <utility> // swap: doi cho hai phan tu

// Dijkstra dung Indexed Min-Heap (cay nhi phan luu tren mang, co danh chi muc)
// Do phuc tap: O((V + E) log V)
// src (source): dinh xuat phat, adj (adjacency): danh sach ke
DijkstraResult dijkstraIndexedHeap(int n, const std::vector<std::vector<AdjEdge>>& adj, int src) {
    // INF (Infinity): vo cuc
    double INF = std::numeric_limits<double>::infinity();

    // res (result): ket qua tra ve
    // dist (distance): khoang cach ngan nhat, parent: dinh cha tren duong di
    // relaxations: so lan gian canh (cap nhat duong di ngan hon)
    DijkstraResult res;
    res.dist.assign(n, INF);
    res.parent.assign(n, -1);
    res.relaxations = 0;

    if (n <= 0 || src < 0 || src >= n) {
        return res;
    }

    // heap: mang luu ma dinh trong cay Min-Heap
    // pos (position): mang luu vi tri hien tai cua moi dinh trong heap (-1 neu chua co)
    // visited: danh dau dinh da duoc chot khoang cach ngan nhat
    // heapSize: so luong phan tu hien tai trong heap
    std::vector<int> heap(n, -1);
    std::vector<int> pos(n, -1);
    std::vector<bool> visited(n, false);
    int heapSize = 0;

    // Dua dinh xuat phat vao goc heap
    res.dist[src] = 0.0;
    heap[0] = src;
    pos[src] = 0;
    heapSize = 1;

    while (heapSize > 0) {
        // 1. Lay dinh co khoang cach nho nhat o goc heap
        // u: dinh hien tai dang xet
        int u = heap[0];
        pos[u] = -1;
        heapSize--;

        // 2. Sift Down (ha xuong): dua dinh cuoi len goc roi day xuong dung vi tri
        if (heapSize > 0) {
            // last: dinh cuoi cung trong heap
            int last = heap[heapSize];
            heap[0] = last;
            pos[last] = 0;

            // idx (index): chi so vi tri dang xet trong mang heap
            int idx = 0;
            while (true) {
                // left/right: vi tri con trai/phai, smallest: vi tri nho nhat
                int left = 2 * idx + 1;
                int right = 2 * idx + 2;
                int smallest = idx;

                if (left < heapSize && res.dist[heap[left]] < res.dist[heap[smallest]]) {
                    smallest = left;
                }
                if (right < heapSize && res.dist[heap[right]] < res.dist[heap[smallest]]) {
                    smallest = right;
                }
                if (smallest == idx) {
                    break;
                }

                // Doi cho 2 dinh va cap nhat lai mang vi tri pos
                std::swap(heap[idx], heap[smallest]);
                pos[heap[idx]] = idx;
                pos[heap[smallest]] = smallest;

                idx = smallest;
            }
        }

        // 3. Chot dinh hien tai
        visited[u] = true;

        // 4. Duyet cac canh ke va Relaxation (gian canh)
        for (int i = 0; i < (int)adj[u].size(); ++i) {
            // v: dinh ke, weight: trong so canh (u -> v)
            int v = adj[u][i].to;
            double weight = adj[u][i].weight;

            if (v < 0 || v >= n || visited[v] || weight < 0.0) {
                continue;
            }

            // newDist (new distance): khoang cach moi neu di qua u den v
            double newDist = res.dist[u] + weight;
            if (newDist < res.dist[v]) {
                res.dist[v] = newDist;
                res.parent[v] = u;
                res.relaxations++;

                // Them vao heap neu chua co (pos[v] == -1)
                int idx = pos[v];
                if (idx == -1) {
                    idx = heapSize;
                    heap[idx] = v;
                    pos[v] = idx;
                    heapSize++;
                }

                // Sift Up (day len): doi cho voi nut cha neu khoang cach nho hon
                while (idx > 0) {
                    // parentIdx (parent index): chi so nut cha
                    int parentIdx = (idx - 1) / 2;
                    if (res.dist[heap[idx]] >= res.dist[heap[parentIdx]]) {
                        break;
                    }

                    std::swap(heap[idx], heap[parentIdx]);
                    pos[heap[idx]] = idx;
                    pos[heap[parentIdx]] = parentIdx;

                    idx = parentIdx;
                }
            }
        }
    }

    return res;
}
