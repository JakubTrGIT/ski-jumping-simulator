#pragma once
#include <string>

enum class HillType {
    normal,
    large,
    flying
};

struct Hill {
    int id = 0;
    std::string name;
    std::string nation;
    HillType hill_type = HillType::large;
    double k_point = 0.0;
    double hill_size = 0.0;
    double points_per_meter = 0.0;
    double wind_factor_head = 0.0;
    double wind_factor_tail = 0.0;

};

struct Competition {
    int id = 0;
    std::string date;
    int hill_id = 0;
    bool is_four_hills = false;
};

//DOROBIĆ!!
// struct Athlete {} 
// struct JumpResult {}

