#include "bfs_dfs.h"
#include "containers.h"
#include <algorithm>
#include <climits>
#include <cmath>

static const double PI = std::acos(-1.0);

// O(1): hướng của đoạn u -> v (độ), coi mặt đất là phẳng vì phạm vi một quận
static double heading(const Graph& g, int u, int v) {
    const Node &a = g.nodes[u], &b = g.nodes[v];
    double dx = (b.lon - a.lon) * std::cos(a.lat * PI / 180);
    double dy = b.lat - a.lat;
    return std::atan2(dy, dx) * 180 / PI;
}

// O(1): đi từ arc p sang arc q có tính là một lần rẽ không (1/0)
static int turnCost(const Graph& g, const Arc& p, const Arc& q, double threshold) {
    if (q.to == p.from) return 1;               // quay đầu
    if (g.degree[p.to] < 3) return 0;           // đường cong, không phải ngã rẽ
    double d = std::fabs(heading(g, q.from, q.to) - heading(g, p.from, p.to));
    if (d > 180) d = 360 - d;
    return d > threshold ? 1 : 0;
}

// O(độ dài đường đi): lần ngược theo parent (chỉ số arc) rồi tính số lần rẽ
static Route build(const Graph& g, const std::vector<int>& parent, int last,
                   int s, double threshold) {
    std::vector<int> used;
    for (int e = last; e != -1; e = parent[e]) used.push_back(e);
    std::reverse(used.begin(), used.end());
    Route r;
    r.found = true;
    r.path = {s};
    for (size_t i = 0; i < used.size(); i++) {
        const Arc& a = g.arcs[used[i]];
        r.path.push_back(a.to);
        r.length += a.length;
        if (i) r.turns += turnCost(g, g.arcs[used[i - 1]], a, threshold);
    }
    return r;
}

// BFS thường: ít đoạn đường nhất. Thời gian O(V + E), bộ nhớ O(V + E)
Route fewestSegments(const Graph& g, int s, int t) {
    if (s == t) return {true, 0, 0, {s}};
    std::vector<int> parent(g.arcs.size(), -1), via(g.nodes.size(), -1);
    std::vector<bool> seen(g.nodes.size(), false);
    Deque q;
    q.pushBack(s);
    seen[s] = true;
    while (!q.empty()) {
        int u = q.popFront();
        for (int e : g.out[u]) {
            int v = g.arcs[e].to;
            if (seen[v]) continue;
            seen[v] = true;
            via[v] = e;
            parent[e] = via[u];
            if (v == t) return build(g, parent, e, s, 45.0);
            q.pushBack(v);
        }
    }
    return {};
}

// 0-1 BFS trên trạng thái = arc vừa đi (cần biết hướng đến để xét rẽ).
// Thời gian O(E * D), D = bậc ra lớn nhất; bộ nhớ O(E * D) cho deque
Route fewestTurns(const Graph& g, int s, int t, double threshold) {
    if (s == t) return {true, 0, 0, {s}};
    std::vector<int> dist(g.arcs.size(), INT_MAX), parent(g.arcs.size(), -1);
    std::vector<bool> done(g.arcs.size(), false);
    Deque q;
    for (int e : g.out[s]) {
        dist[e] = 0;
        q.pushBack(e);
    }
    while (!q.empty()) {
        int e = q.popFront();
        if (done[e]) continue;
        done[e] = true;
        const Arc& p = g.arcs[e];
        if (p.to == t) return build(g, parent, e, s, threshold);
        for (int f : g.out[p.to]) {
            int w = turnCost(g, p, g.arcs[f], threshold);
            if (dist[e] + w >= dist[f]) continue;
            dist[f] = dist[e] + w;
            parent[f] = e;
            if (w == 0) q.pushFront(f);
            else q.pushBack(f);
        }
    }
    return {};
}

// DFS theo chiều đường đi: từ s đến được những đỉnh nào. Thời gian O(V + E)
std::vector<bool> reachableFrom(const Graph& g, int s) {
    std::vector<bool> seen(g.nodes.size(), false);
    std::vector<int> st = {s};
    seen[s] = true;
    while (!st.empty()) {
        int u = st.back();
        st.pop_back();
        for (int e : g.out[u]) {
            int v = g.arcs[e].to;
            if (!seen[v]) {
                seen[v] = true;
                st.push_back(v);
            }
        }
    }
    return seen;
}

// Các thành phần liên thông, BỎ QUA chiều đường (đường một chiều coi như hai chiều).
// DFS thường dùng ngăn xếp tự quản; mỗi đỉnh chưa thăm là gốc của một thành phần mới.
// Thời gian O(V + E), bộ nhớ O(V + E)
std::vector<std::vector<int>> connectedComponents(const Graph& g) {
    int n = (int)g.nodes.size();
    std::vector<std::vector<int>> adj(n);          // danh sách kề không hướng
    for (const Arc& a : g.arcs) {
        adj[a.from].push_back(a.to);
        adj[a.to].push_back(a.from);
    }
    std::vector<bool> seen(n, false);
    std::vector<std::vector<int>> comps;
    for (int s = 0; s < n; s++) {
        if (seen[s]) continue;
        comps.push_back({});
        std::vector<int> st = {s};
        seen[s] = true;
        while (!st.empty()) {
            int u = st.back();
            st.pop_back();
            comps.back().push_back(u);
            for (int v : adj[u]) {
                if (!seen[v]) {
                    seen[v] = true;
                    st.push_back(v);
                }
            }
        }
    }
    return comps;
}
