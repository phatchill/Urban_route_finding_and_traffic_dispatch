#ifndef INPUT_DATA_H
#define INPUT_DATA_H

#include <string>
#include <vector>

struct Node {
    int id;
    double lat = 0.0;
    double lon = 0.0;
    std::string name;
};

struct Edge {
    int u;
    int v;
    double weight = 0.0;
};

struct GraphData {
    std::vector<Node> nodes;
    std::vector<Edge> edges;
};

#endif
