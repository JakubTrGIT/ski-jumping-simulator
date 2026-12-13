#include <iostream>
#include <random>
#include <algorithm>
#include <iomanip>
#include <string>
#include <unordered_map>
#include "models.hpp"
#include "csv_loader.hpp"
#include "jump_simulator.hpp"
#include "competition_simulator.hpp"
#include "season_simulator.hpp"
#include "monte_carlo.hpp"


int main(int argc, char* argv[]) {
    int num_simulations = 1000;
    unsigned int seed = std::random_device{}();
    bool custom_seed = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--simulations" && i + 1 < argc) {
            num_simulations = std::stoi(argv[++i]);
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = static_cast<unsigned int>(std::stoul(argv[++i]));
            custom_seed = true;
        }
    }

    try {
        auto hills = load_hills("data/hills.csv");
        auto calendar = load_calendar("data/calendar.csv");
        auto athletes = load_athletes("data/athletes.csv");

        std::mt19937 rng(seed);

        std::cout << "Uruchamianie Monte Carlo (" << num_simulations << " sezonow, seed: "
                  << seed << (custom_seed ? " [wlasny]" : " [losowy]") << ")...\n\n";

        auto stats = run_monte_carlo(athletes, hills, calendar, num_simulations, rng);

        std::unordered_map<int, const Athlete*> athlete_map;
        for (const auto& a : athletes) {
            athlete_map[a.id] = &a;
        }

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "Lp. | Zawodnik        | Sr. pkt | Kula %  | Top3 %  | Sr. zwyc. | Sr. podia\n";
        std::cout << "----------------------------------------------------------------------------\n";

        for (size_t i = 0; i < stats.size(); ++i) {
            const auto& st = stats[i];
            const Athlete* a = athlete_map[st.athlete_id];
            std::cout << std::setw(3) << (i + 1) << " | "
                      << std::left << std::setw(15) << a->last_name << std::right << " | "
                      << std::setw(7) << st.avg_points << " | "
                      << std::setw(6) << st.crystal_globe_prob << "% | "
                      << std::setw(6) << st.top3_prob << "% | "
                      << std::setw(9) << st.avg_wins << " | "
                      << std::setw(9) << st.avg_podiums << "\n";
        }

        std::string out_path = "output/monte_carlo_results.csv";
        export_monte_carlo_csv(out_path, stats, athletes);
        std::cout << "\nZapisano wyniki do: " << out_path << "\n";

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
