#pragma once
#include <string>
#include <vector>

struct Node {
    double lat = 0, lon = 0;
    std::string poiType = "none";   // none, hospital, gas_station, university
    std::string poiName;
};

//Represent a side with direction
struct Arc {
    int from, to;
    double length;       // mét
    double travelTime;   // giây
    double rebate;       // toll_rebate, có thể âm (dành cho Bellman-Ford)
};

struct Graph {
    std::vector<Node> nodes;                // index = id trong nodes.csv (0..n-1)
    std::vector<Arc> arcs;
    std::vector<std::vector<int>> out;      // out[u] = chỉ số các arc đi ra từ u
    std::vector<int> degree;                // số điểm kề phân biệt (bỏ qua chiều đi)

    // blockedFile: mỗi dòng "u,v", cấm cả hai chiều của đoạn đường đó (tùy chọn)
    void load(const std::string& nodesFile, const std::string& edgesFile,
              const std::string& blockedFile = "");
    bool valid(int u) const { return u >= 0 && u < (int)nodes.size(); }
};
