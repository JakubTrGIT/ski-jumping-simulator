#include <iostream>
#include <random>
#include <algorithm>
#include "models.hpp"
#include "csv_loader.hpp"
#include "jump_simulator.hpp"


int main() {
    try {
        auto hills = load_hills("data/hills.csv");
        auto calendar = load_calendar("data/calendar.csv");
        auto athletes = load_athletes("data/athletes.csv");

        std::mt19937 rng(std::random_device{}());
        const Hill& test_hill = hills[0];

        std::cout << "Test skokow na skoczni: " << test_hill.name << " (K-" << test_hill.k_point << ")\n";
        std::normal_distribution<double> base_wind_dist(0.0, 0.7);
        double base_wind = std::clamp(base_wind_dist(rng), -1.8, 1.8);
        double current_wind = base_wind;

        for (const auto& athlete : athletes) {
            current_wind = update_wind(current_wind, base_wind, rng);
            JumpResult res = simulate_jump(athlete, test_hill, current_wind, rng);
            std::cout << athlete.last_name
            << " | dist: " << res.distance << " m"
            << " | wind: " << res.wind_speed << "m/s (" << res.wind_points << " pkt)"
            << " | style: " << res.style_points 
            << " | total: " << res.total_points << " pkt\n";

        }
    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << "\n";
        return 1;
    }

    return 0;
}