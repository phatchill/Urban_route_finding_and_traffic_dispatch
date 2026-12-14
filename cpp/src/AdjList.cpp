//Note: Vertices will be called ver
#include "../include/AdjList.hpp"
//I'm not sure about this yet, so yeah
#include <iostream>

void addEdge(adjList& list, int thisVer, int standBy, bool directed, int pay){

    //TODO: Need exception handling for negative index/value

    //Check if there r enough edge already
    int temp = (thisVer>standBy)? thisVer : standBy;

    if(temp+1 > list.numVertices){
        list.adj.resize(temp+1);
        list.numVertices = temp+1;
    }
    //~~~~~~~~~
    weight work{standBy, pay}; 
    //This will save what ver next to it and cost of it
    list.adj[thisVer].push_back(work);
    if (!directed){
        work.name = thisVer;
        list.adj[standBy].push_back(work);
    }
}

void print(const adjList& list){
    if(list.adj.empty()){ 
        std::cout << '-' << std::endl; 
        return;
    }
    for(int i = 0; i < list.numVertices; i++){
        std::cout << i << " -> ";
        if(list.adj[i].empty()){
            std::cout << '-' << std::endl; continue;
        }
        for(int j = 0; j < list.adj[i].size(); j++){
            std::cout << list.adj[i][j].name 
                << '(' << list.adj[i][j].cost << ')';
            if(j!=list.adj[i].size()-1) std::cout << ", ";
        }
        std::cout << std::endl;
    }
}