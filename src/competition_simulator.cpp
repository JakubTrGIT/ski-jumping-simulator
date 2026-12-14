#include "competition_simulator.hpp"
#include "jump_simulator.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>

static const std::array<int, 30> FIS_POINTS = {
    100, 80, 60, 50, 45, 40, 36, 32, 29, 26, 24, 22, 20, 18, 16,
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1
};

static double round_to_tenth(double value) {
    return std::round(value * 10.0) / 10.0;
}

static void update_jury_gate(
    int& gate_delta,
    double jump_distance,
    double current_wind,
    double base_wind,
    const Hill& hill
) {
    if (jump_distance >= hill.hill_size * 0.985 && gate_delta > -4) {
        --gate_delta;
    } else if (gate_delta < 0 && current_wind < base_wind - 0.5 && jump_distance < hill.k_point) {
        ++gate_delta;
    }
}

std::vector<CompetitionResult> simulate_competition(
    const std::vector<Athlete>& athletes,
    const Hill& hill,
    std::mt19937& rng,
    CompetitionSummary* summary
) {
    std::unordered_map<int, const Athlete*> athlete_map;
    for (const auto& a : athletes) {
        athlete_map[a.id] = &a;
    }

    std::normal_distribution<double> base_wind_dist(0.0, 0.7);
    double base_wind = std::clamp(base_wind_dist(rng), -1.8, 1.8);
    double current_wind = base_wind;
    double base_gate_offset_m = calculate_base_gate_offset(hill, base_wind);

    // KWALIFIKACJE
    size_t qual_limit = (hill.hill_type == HillType::flying) ? 40 : 50;
    std::vector<const Athlete*> qualified;

    if (athletes.size() <= qual_limit) {
        for (const auto& a : athletes) {
            qualified.push_back(&a);
        }
    } else {
        int gate_delta = 0;
        std::vector<JumpResult> qual_jumps;
        qual_jumps.reserve(athletes.size());
        for (const auto& a : athletes) {
            current_wind = update_wind(current_wind, base_wind, rng);
            JumpResult jq = simulate_jump(a, hill, current_wind, rng, base_gate_offset_m, gate_delta);
            update_jury_gate(gate_delta, jq.distance, current_wind, base_wind, hill);
            qual_jumps.push_back(jq);
        }
        std::sort(qual_jumps.begin(), qual_jumps.end(), [](const JumpResult& a, const JumpResult& b) {
            return a.total_points > b.total_points;
        });

        for (size_t i = 0; i < qual_limit; ++i) {
            qualified.push_back(athlete_map[qual_jumps[i].athlete_id]);
        }
    }

    // Pierwsza seria
    std::vector<CompetitionResult> results;
    results.reserve(qualified.size());
    int round1_gate_delta = 0;

    for (const Athlete* a : qualified) {
        current_wind = update_wind(current_wind, base_wind, rng);
        JumpResult j1 = simulate_jump(*a, hill, current_wind, rng, base_gate_offset_m, round1_gate_delta);
        update_jury_gate(round1_gate_delta, j1.distance, current_wind, base_wind, hill);

        CompetitionResult res;
        res.athlete_id = a->id;
        res.jump1 = j1;
        res.jump1_distance = j1.distance;
        res.total_points = j1.total_points;
        results.push_back(res);
    }

    std::sort(results.begin(), results.end(), [](const CompetitionResult& a, const CompetitionResult& b) {
        return a.total_points > b.total_points;
    });

    // Druga seria
    size_t final_count = std::min<size_t>(30, results.size());
    int round2_gate_delta = 0;

    for (int i = static_cast<int>(final_count) - 1; i >= 0; --i) {
        const Athlete* a = athlete_map[results[i].athlete_id];
        current_wind = update_wind(current_wind, base_wind, rng);
        JumpResult j2 = simulate_jump(*a, hill, current_wind, rng, base_gate_offset_m, round2_gate_delta);
        update_jury_gate(round2_gate_delta, j2.distance, current_wind, base_wind, hill);

        results[i].jump2 = j2;
        results[i].has_jump2 = true;
        results[i].jump2_distance = j2.distance;
        results[i].total_points = round_to_tenth(results[i].total_points + j2.total_points);
    }

    std::sort(results.begin(), results.begin() + final_count, [](const CompetitionResult& a, const CompetitionResult& b) {
        return a.total_points > b.total_points;
    });

    for (size_t i = 0; i < results.size(); ++i) {
        results[i].rank = static_cast<int>(i + 1);
        if (i < FIS_POINTS.size()) {
            results[i].world_cup_points = FIS_POINTS[i];
        }
    }

    if (summary != nullptr) {
        summary->hill_name = hill.name;
        summary->hs = hill.hill_size;
        summary->base_wind = base_wind;
        summary->top3.clear();

        size_t podium_count = std::min<size_t>(3, results.size());
        for (size_t i = 0; i < podium_count; ++i) {
            const auto& r = results[i];
            const Athlete* a = athlete_map[r.athlete_id];
            PodiumEntry entry;
            entry.athlete_name = a->last_name;
            entry.jump1_dist = r.jump1_distance;
            entry.jump2_dist = r.jump2_distance;
            entry.total_points = r.total_points;
            summary->top3.push_back(entry);
        }
    }

    return results;
}