#include <iostream>
#include <random>
#include <algorithm>
#include "models.hpp"
#include "csv_loader.hpp"
#include "jump_simulator.hpp"
#include "competition_simulator.hpp"
#include "season_simulator.hpp"


int main() {
    try {
        auto hills = load_hills("data/hills.csv");
        auto calendar = load_calendar("data/calendar.csv");
        auto athletes = load_athletes("data/athletes.csv");

        std::mt19937 rng(std::random_device{}());
        

        auto standings = simulate_season(athletes, hills, calendar, rng);


        std::cout << "Klasyfikacja generalna PS (" << calendar.size() << " konkursow):\n";
        for (const auto& s : standings) {
            std::string name;
            for (const auto& a : athletes) {
                if (a.id == s.athlete_id) {
                    name = a.last_name;
                    break;
                }
            }
            std::cout << s.rank << ". " << name
                      << " | " << s.total_points << " pkt"
                      << " | Zwyciestwa: " << s.wins
                      << " | Podia: " << s.podiums << "\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
