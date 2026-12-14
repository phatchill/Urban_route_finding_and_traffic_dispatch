#ifndef adjacent_h
#define adjacent_h

#include <vector>

struct weight{
    int name;
    int cost; 
};

struct adjList{
    int numVertices = 0; //this using 1-based system
    std::vector<std::vector<weight>> adj; 
};

void addEdge(adjList& list, int thisVer, int standBy, bool directed, int pay);
void print(const adjList& list);

#endif