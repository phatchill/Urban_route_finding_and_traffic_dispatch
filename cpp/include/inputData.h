#ifndef inputData_h
#define inputData_h
#include <string>

struct edges{
    int u, v;
    double length, travel_time;
    bool one_way;
    double toll_rebate;
};

enum class poiType{
    NONE,
    UNIVERSITY,
    HOSPITAL,
    GAS_STATION,
    OTHER
};
//using enum for now, may upgrade later

struct nodes{
    int id;
    double lat, lon;
    poiType poi_type;
    std::string name;
};

#endif