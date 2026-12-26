#include "graph.h"
#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

// O(số ký tự): tách một dòng CSV (dữ liệu hiện tại không có dấu ngoặc kép)
static std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> res;
    std::stringstream ss(line);
    std::string cell;
    while (std::getline(ss, cell, ',')) res.push_back(cell);
    if (!line.empty() && line.back() == ',') res.push_back("");   // ô cuối rỗng
    return res;
}

// O(số dòng): đọc file, bỏ dòng tiêu đề và dòng trống
static std::vector<std::vector<std::string>> readCsv(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Khong mo duoc file: " + path);
    std::vector<std::vector<std::string>> rows;
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) rows.push_back(split(line));
    }
    return rows;
}

// Thời gian O((V + E) log E), bộ nhớ O(V + E).
// edges.csv ghi mỗi đường hai chiều thành hai dòng nên phải bỏ cạnh trùng,
// nếu không bậc của đỉnh bị đếm gấp đôi và đường cong bị nhận nhầm là ngã rẽ.
void Graph::load(const std::string& nodesFile, const std::string& edgesFile,
                 const std::string& blockedFile) {
    auto ns = readCsv(nodesFile);
    nodes.assign(ns.size(), {});
    out.assign(ns.size(), {});
    degree.assign(ns.size(), 0);
    arcs.clear();
    for (auto& r : ns) {
        int id = std::stoi(r.at(0));
        if (!valid(id)) throw std::runtime_error("id phai nam trong 0..n-1");
        nodes[id].lat = std::stod(r.at(1));
        nodes[id].lon = std::stod(r.at(2));
        if (r.size() > 3) nodes[id].poiType = r[3];
        if (r.size() > 4) nodes[id].poiName = r[4];
    }
    std::set<std::pair<int, int>> blocked;      // cấm cả hai chiều
    if (!blockedFile.empty())
        for (auto& r : readCsv(blockedFile))
            blocked.insert(std::minmax(std::stoi(r.at(0)), std::stoi(r.at(1))));

    std::map<std::pair<int, int>, Arc> best;    // mỗi chiều (u,v) giữ một cạnh ngắn nhất
    auto add = [&](int u, int v, const Arc& a) {
        auto it = best.find({u, v});
        if (it == best.end() || a.length < it->second.length) best[{u, v}] = a;
    };
    for (auto& r : readCsv(edgesFile)) {
        int u = std::stoi(r.at(0)), v = std::stoi(r.at(1));
        if (!valid(u) || !valid(v)) throw std::runtime_error("canh co dinh la");
        if (blocked.count(std::minmax(u, v))) continue;
        double len = std::stod(r.at(2)), tt = std::stod(r.at(3));
        double rebate = r.size() > 5 ? std::stod(r[5]) : 0.0;
        bool oneWay = std::stoi(r.at(4)) != 0;
        add(u, v, {u, v, len, tt, rebate});
        if (!oneWay) add(v, u, {v, u, len, tt, rebate});
    }
    std::vector<std::set<int>> nb(nodes.size());   // điểm kề phân biệt, bỏ qua chiều
    for (auto& kv : best) {
        out[kv.first.first].push_back((int)arcs.size());
        arcs.push_back(kv.second);
        nb[kv.first.first].insert(kv.first.second);
        nb[kv.first.second].insert(kv.first.first);
    }
    for (size_t i = 0; i < nodes.size(); i++) degree[i] = (int)nb[i].size();
}
