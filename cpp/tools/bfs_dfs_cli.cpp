#include "bfs_dfs.h"
#include <stdexcept>
#include <fstream>
#include <iostream>
#include <sstream>

// O(độ dài đường đi)
static void print(std::ostream& os, const std::string& name, const Route& r) {
    os << name << ": ";
    if (!r.found) { os << "khong co duong\n"; return; }
    os << r.turns << " lan re, " << r.path.size() - 1 << " doan, " << r.length << " m\n  ";
    for (size_t i = 0; i < r.path.size(); i++) os << (i ? " -> " : "") << r.path[i];
    os << "\n";
}

// Cách chạy: route nodes.csv edges.csv nguon dich [blocked.csv]. Thời gian O(E * D)
int main(int argc, char** argv) {
    if (argc < 5) {
        std::cerr << "Dung: " << argv[0] << " nodes.csv edges.csv s t [blocked.csv]\n";
        return 1;
    }
    try {
        Graph g;
        g.load(argv[1], argv[2], argc > 5 ? argv[5] : "");
        int s = std::stoi(argv[3]), t = std::stoi(argv[4]);
        if (!g.valid(s) || !g.valid(t)) throw std::runtime_error("s hoac t khong ton tai");

        std::ostringstream os;
        print(os, "It doan nhat (BFS)", fewestSegments(g, s, t));
        print(os, "It re nhat (0-1 BFS)", fewestTurns(g, s, t));
        auto seen = reachableFrom(g, s);
        int cnt = 0;
        for (bool b : seen) cnt += b;
        os << "DFS tu " << s << ": den duoc " << cnt << "/" << g.nodes.size() << " dinh\n";
        auto comps = connectedComponents(g);
        os << "So thanh phan lien thong: " << comps.size() << " (kich thuoc:";
        for (auto& c : comps) os << " " << c.size();
        os << ")\n";

        std::cout << os.str();
        std::ofstream("result.txt") << os.str();
    } catch (const std::exception& ex) {
        std::cerr << "Loi: " << ex.what() << "\n";
        return 1;
    }
}
