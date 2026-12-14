#pragma once
#include <random>
#include "models.hpp"

double update_wind(double current_wind, double base_wind, std::mt19937& rng);
double calculate_base_gate_offset(const Hill& hill, double base_wind);


JumpResult simulate_jump(
    const Athlete& athlete,
    const Hill& hill,
    double wind_speed,
    std::mt19937& rng,
    double base_gate_offset_m = 0.0,
    int gate_delta = 0
);