#include "jump_simulator.hpp"
#include <algorithm>
#include <array>
#include <cmath>

static double round_to_half(double value) {
    return std::round(value * 2.0) / 2.0;
}

static double round_to_decimals(double value, int decimals) {
    double factor = std::pow(10.0, decimals);
    double rounded = std::round(value * factor) / factor;
    return (rounded == 0.0) ? 0.0 : rounded;
}

static double gate_meters_per_step(const Hill& hill) {
    if (hill.hill_type == HillType::flying) {
        return 4.5;
    }
    if (hill.hill_type == HillType::normal) {
        return 1.8;
    }
    return 2.3;
}

double update_wind(double current_wind, double base_wind, std::mt19937& rng) {
    std::normal_distribution<double> gust_dist(0.0, 0.25);
    double next_wind = base_wind + 0.7 * (current_wind - base_wind) + gust_dist(rng);
    return round_to_decimals(std::clamp(next_wind, -2.5, 2.5), 2);
}

double calculate_base_gate_offset(const Hill& hill, double base_wind) {
    double wind_factor = (base_wind >= 0.0) ? hill.wind_factor_head : hill.wind_factor_tail;
    double base_wind_dist = (base_wind * wind_factor) / hill.points_per_meter;
    double max_comp = hill.hill_size * 0.12;
    return std::clamp(-0.85 * base_wind_dist, -max_comp, max_comp);
}

JumpResult simulate_jump(
    const Athlete& athlete,
    const Hill& hill,
    double wind_speed,
    std::mt19937& rng,
    double base_gate_offset_m,
    int gate_delta
) {
    JumpResult result;
    result.athlete_id = athlete.id;

    result.wind_speed = wind_speed;
    double wind_factor = (result.wind_speed >= 0.0) ? hill.wind_factor_head : hill.wind_factor_tail;
    result.wind_points = round_to_decimals(-result.wind_speed * wind_factor, 1);

    double gate_shift_m = gate_delta * gate_meters_per_step(hill);
    result.gate_delta = gate_delta;
    result.gate_points = round_to_decimals(-gate_shift_m * hill.points_per_meter, 1);

    double effective_skill = athlete.base_skill + athlete.current_form;
    if (hill.hill_type == HillType::flying) {
        effective_skill += athlete.flying_bonus;
    }

    std::normal_distribution<double> skill_dist(effective_skill, athlete.consistency);
    double wind_distance_effect = (result.wind_speed * wind_factor) / hill.points_per_meter;
    double hs_ratio = (hill.hill_type == HillType::flying) ? 0.55 : 0.35;
    double reference_distance = hill.k_point + hs_ratio * (hill.hill_size - hill.k_point);

    double raw_distance = reference_distance * skill_dist(rng)
                        + wind_distance_effect
                        + base_gate_offset_m
                        + gate_shift_m;
    result.distance = std::clamp(round_to_half(raw_distance), hill.k_point * 0.5, round_to_half(hill.hill_size * 1.04));

    double k_base_points = (hill.hill_type == HillType::flying) ? 120.0 : 60.0;
    double distance_points = k_base_points + (result.distance - hill.k_point) * hill.points_per_meter;

    double effective_style = athlete.base_style;

    if (result.distance < hill.k_point) {
        double short_ratio = (hill.k_point - result.distance) / hill.k_point;
        effective_style -= short_ratio * 14.0;
    } else if (result.distance > hill.hill_size) {
        double over_ratio = (result.distance - hill.hill_size) / (hill.hill_size - hill.k_point);
        effective_style -= over_ratio * 7.0;
    }

    std::normal_distribution<double> style_dist(effective_style, 0.4);
    std::array<double, 5> judges{};

    for (int i = 0; i < 5; ++i) {
        double score = round_to_half(style_dist(rng));
        judges[i] = std::clamp(score, 0.0, 20.0);
    }

    result.judge_scores = judges;
    std::sort(judges.begin(), judges.end());
    result.style_points = judges[1] + judges[2] + judges[3];


    result.total_points = round_to_decimals(
        std::max(0.0, distance_points + result.wind_points + result.gate_points + result.style_points),
        1
    );

    return result;
}