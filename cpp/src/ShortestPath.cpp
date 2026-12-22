#include "../include/ShortestPath.h"
#include <vector>
#include "../include/inputData.h"

bool BFSearch(std::vector<edge>& edges, int maxID, int u, int timeTrace[], int distTrace[]){
    //using max just in case.
    //Flag mark if time or distance have a negative loop
    bool timeFlag = 0, distFlag = 0;
    int time[maxID+1]{1e8}, dist[maxID+1]{1e8};
    time[u] = 0; dist[u] = 0;

    //Var to check if loop can stop early
    int timeStop = 0, distStop = 0;
    for(int i = 0; i < edges.size(); i++){
        
        int fromNode = edges[i].u;
        int toNode = edges[i].v;
        int cost = dist[fromNode]+edges[i].length;
        if( (dist[i]<1e9) and (distStop == 0) and (cost<dist[toNode]) ){
            ++distStop;
            dist[toNode] = dist[fromNode]+edges[i].length;
            distTrace[toNode] = fromNode;
        }

        cost = time[fromNode] + edges[i].travel_time - edges[i].toll_rebate;
        if(time[i]<1e9 and distStop == 0 and cost < time[toNode]){
            ++timeStop;
            time[toNode] = cost;
            timeTrace[toNode] = fromNode;
        }

        //If already found a way, stop that one. If found both fastest and shortest way, break;
        if(i == edges.size()-1){
            if(distStop) distFlag = 1;
            if(timeStop) timeFlag = 1;
            return distFlag;
        }
        if(!distStop and !timeStop) return distFlag;
        if(!distStop and timeStop) timeStop = 0;
        else if (distStop and !timeStop) distStop = 0;
        else{ timeStop = 0; distStop = 0; }
    }
};
