#pragma once
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <unordered_map>
#include <vector>

#include "competition_simulator.hpp"
#include "models.hpp"

void print_competition_protocol(
    const Hill& hill,
    const CompetitionSummary& summary,
    const std::vector<CompetitionResult>& results,
    const std::unordered_map<int, const Athlete*>& athlete_map
);

void print_sample_season(const std::vector<CompetitionSummary>& log);
void print_available_hills(const std::vector<Hill>& hills);

template <typename StatsT>
void print_monte_carlo_table(
    const std::vector<StatsT>& stats,
    const std::unordered_map<int, const Athlete*>& athlete_map,
    size_t max_rows = 20
) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Lp. | Zawodnik        | Sr. pkt | Kula %  | Top3 %  | Sr. zwyc. | Sr. podia\n";
    std::cout << "----------------------------------------------------------------------------\n";

    size_t limit = std::min(max_rows, stats.size());
    for (size_t i = 0; i < limit; ++i) {
        const auto& st = stats[i];
        const Athlete* a = athlete_map.at(st.athlete_id);
        std::cout << std::setw(3) << (i + 1) << " | "
                  << std::left << std::setw(15) << a->last_name << std::right << " | "
                  << std::setw(7) << st.avg_points << " | "
                  << std::setw(6) << st.crystal_globe_prob << "% | "
                  << std::setw(6) << st.top3_prob << "% | "
                  << std::setw(9) << st.avg_wins << " | "
                  << std::setw(9) << st.avg_podiums << "\n";
    }
}