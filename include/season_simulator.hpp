#pragma once
#include <random>
#include <vector>
#include "models.hpp"

struct SeasonStanding {
    int athlete_id = 0;
    int total_points = 0;
    int wins = 0;
    int podiums = 0;
    int rank = 0;
};

std::vector<SeasonStanding> simulate_season(
    const std::vector<Athlete>& athletes,
    const std::vector<Hill>& hills,
    const std::vector<Competition>& calendar,
    std::mt19937& rng,
    std::vector<CompetitionSummary>* sample_log = nullptr
);