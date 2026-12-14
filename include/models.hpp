#pragma once
#include <string>
#include <vector>
#include <array>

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


struct Athlete {
    int id = 0;
    std::string first_name;
    std::string last_name;
    std::string nation;
    double base_skill = 1.0;
    double consistency = 0.0;
    double base_style = 17.5;
    double flying_bonus = 0.0;
    double current_form = 0.0;
    int world_cup_points = 0;
} ;


struct JumpResult {
    int athlete_id = 0;
    double distance = 0.0;
    double wind_speed = 0.0;
    double wind_points = 0.0;
    int gate_delta = 0;
    double gate_points = 0.0;
    std::array<double, 5> judge_scores{};
    double style_points = 0.0;
    double total_points = 0.0;
};

struct PodiumEntry {
    std::string athlete_name;
    double jump1_dist = 0.0;
    double jump2_dist = 0.0;
    double total_points = 0.0;
};

struct CompetitionSummary {
    int comp_number = 0;
    std::string hill_name;
    double hs = 0.0;
    double base_wind = 0.0;
    std::vector<PodiumEntry> top3;
};
