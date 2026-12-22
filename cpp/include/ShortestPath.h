#ifndef bf_h
#define bf_h
#include <vector>
#include "inputData.h"

bool BFSearch(std::vector<edge>& edges, std::vector<edge>& timeTrace, std::vector<edge>& distTrace,
            int maxID, int u);
//NOTE: Worth mentioning that this function assume time cost is time_cost - toll_rebate

#endif