#include "season_simulator.hpp"
#include "competition_simulator.hpp"
#include <algorithm>
#include <unordered_map>

static void update_forms(std::vector<Athlete>& athletes, std::mt19937& rng) {
    std::normal_distribution<double> form_noise(0.0, 0.011);

    for (auto& athlete : athletes) {
        double next_form = 0.88 * athlete.current_form + form_noise(rng);
        athlete.current_form = std::clamp(next_form, -0.045, 0.045);
    }
}

std::vector<SeasonStanding> simulate_season(
    const std::vector<Athlete>& athletes,
    const std::vector<Hill>& hills,
    const std::vector<Competition>& calendar,
    std::mt19937& rng,
    std::vector<CompetitionSummary>* sample_log
) {
    std::vector<Athlete> season_athletes = athletes;
    for (auto& a : season_athletes) {
        a.current_form = 0.0;
    }

    std::unordered_map<int, const Hill*> hill_map;
    for (const auto& h : hills) {
        hill_map[h.id] = &h;
    }

    std::unordered_map<int, SeasonStanding> standings_map;
    for (const auto& a : season_athletes) {
        SeasonStanding s;
        s.athlete_id = a.id;
        standings_map[a.id] = s;
    }

    int comp_idx = 0;
    for (const auto& comp : calendar) {
        auto it = hill_map.find(comp.hill_id);
        if (it == hill_map.end()) {
            continue;
        }
        ++comp_idx;
        const Hill& hill = *(it->second);

        CompetitionSummary comp_summary;
        comp_summary.comp_number = comp_idx;

        auto results = simulate_competition(
            season_athletes,
            hill,
            rng,
            sample_log != nullptr ? &comp_summary : nullptr
        );

        if (sample_log != nullptr) {
            sample_log->push_back(comp_summary);
        }

        for (const auto& r : results) {
            auto& standing = standings_map[r.athlete_id];
            standing.total_points += r.world_cup_points;
            if (r.rank == 1) {
                standing.wins++;
            }
            if (r.rank <= 3) {
                standing.podiums++;
            }
        }
        update_forms(season_athletes, rng);
    }

    std::vector<SeasonStanding> standings;
    standings.reserve(standings_map.size());
    for (const auto& [id, s] : standings_map) {
        standings.push_back(s);
    }

    std::sort(standings.begin(), standings.end(), [](const SeasonStanding& a, const SeasonStanding& b) {
        if (a.total_points != b.total_points) {
            return a.total_points > b.total_points;
        }
        return a.wins > b.wins;
    });

    for (size_t i = 0; i < standings.size(); ++i) {
        standings[i].rank = static_cast<int>(i + 1);
    }

    return standings;
}