#include <vector>
#include <limits>

using namespace std;

const double INF = numeric_limits<double>::infinity();

// Struct lưu cạnh kề
struct Canh {
    int to;         // Đỉnh kề (đỉnh đi tới)
    double weight;  // Độ dài / trọng số cạnh
};

// Struct lưu kết quả Dijkstra
struct KetQua {
    vector<double> dist;   // Khoảng cách ngắn nhất từ src đến các đỉnh
    vector<int> parent;    // Đỉnh cha để truy vết đường đi
};

// Hàm thuật toán Dijkstra duyệt mảng
KetQua dijkstra(int n, const vector<vector<Canh>>& adj, int src) {
    // Bước 1: Khởi tạo
    KetQua kq;
    kq.dist.assign(n, INF);
    kq.parent.assign(n, -1);
    vector<bool> daTham(n, false);

    if (src < 0 || src >= n) return kq;
    kq.dist[src] = 0.0;

    // Bước 2: Lặp n lần
    for (int buoc = 0; buoc < n; ++buoc) {
        // 2.1. Tìm đỉnh u chưa chốt có dist[u] nhỏ nhất
        int u = -1;
        double minD = INF;
        for (int i = 0; i < n; ++i) {
            if (!daTham[i] && kq.dist[i] < minD) {
                minD = kq.dist[i];
                u = i;
            }
        }

        if (u == -1) break; // Hết đỉnh đi được thì dừng

        // 2.2. Chốt đỉnh u
        daTham[u] = true;

        // 2.3. Cập nhật các đỉnh kề
        for (const Canh& c : adj[u]) {
            if (c.to < 0 || c.to >= n || daTham[c.to]) continue;

            if (kq.dist[u] + c.weight < kq.dist[c.to]) {
                kq.dist[c.to] = kq.dist[u] + c.weight;
                kq.parent[c.to] = u;
            }
        }
    }

    return kq;
}
