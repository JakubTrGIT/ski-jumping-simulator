#include <iostream>
#include <random>
#include <algorithm>
#include "models.hpp"
#include "csv_loader.hpp"
#include "jump_simulator.hpp"
#include "competition_simulator.hpp"


int main() {
    try {
        auto hills = load_hills("data/hills.csv");
        auto calendar = load_calendar("data/calendar.csv");
        auto athletes = load_athletes("data/athletes.csv");

        std::mt19937 rng(std::random_device{}());
        const Hill& test_hill = hills[0];

        auto comp_results = simulate_competition(athletes, test_hill, rng);

        std::cout << "Wyniki konkursu - " << test_hill.name << ":\n";
        for (const auto& r : comp_results) {
            std::string name;
            for (const auto& a : athletes) {
                if (a.id == r.athlete_id) {
                    name = a.last_name;
                    break;
                }
            }
            std::cout << r.rank << ". " << name
                    << " | " << r.jump1_distance << " m / " << r.jump2_distance << " m"
                    << " | " << r.total_points << " pkt"
                    << " | +" << r.world_cup_points << " PS\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << "\n";
        return 1;
    }

    return 0;
}