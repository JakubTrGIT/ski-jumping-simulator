#pragma once
#include <random>
#include <string>
#include <vector>
#include "models.hpp"

struct MonteCarloStats {
    int athlete_id = 0;
    double avg_points = 0.0;
    double avg_rank = 0.0;
    double crystal_globe_prob = 0.0;
    double top3_prob = 0.0;
    double avg_wins = 0.0;
    double avg_podiums = 0.0;
};

std::vector<MonteCarloStats> run_monte_carlo(
    const std::vector<Athlete>& athletes,
    const std::vector<Hill>& hills,
    const std::vector<Competition>& calendar,
    int num_simulations,
    std::mt19937& rng
);

void export_monte_carlo_csv(
    const std::string& filepath,
    const std::vector<MonteCarloStats>& stats,
    const std::vector<Athlete>& athletes
);