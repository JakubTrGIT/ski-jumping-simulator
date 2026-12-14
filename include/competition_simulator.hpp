#pragma once
#include <random>
#include <vector>
#include "models.hpp"

struct CompetitionResult {
    int athlete_id = 0;
    double jump1_distance = 0.0;
    double jump2_distance = 0.0;
    double total_points = 0.0;
    int rank = 0;
    int world_cup_points = 0;
};

std::vector<CompetitionResult> simulate_competition(
    const std::vector<Athlete>& athletes,
    const Hill& hill,
    std::mt19937& rng,
    CompetitionSummary* summary = nullptr
);