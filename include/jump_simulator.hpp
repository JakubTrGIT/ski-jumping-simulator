#pragma once
#include <random>
#include "models.hpp"

double update_wind(double current_wind, double base_wind, std::mt19937& rng);
JumpResult simulate_jump(const Athlete& athlete, const Hill& hill, double wind_speed, std::mt19937& rng);
