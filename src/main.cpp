#include <algorithm>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "csv_loader.hpp"
#include "models.hpp"
#include "monte_carlo.hpp"
#include "season_simulator.hpp"

void print_sample_season(const std::vector<CompetitionSummary>& log) {
    std::cout << "Podglad pojedynczego sezonu (TOP 3):\n";
    std::cout << "----------------------------------------------------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(1);

    for (const auto& comp : log) {
        std::cout << "[" << std::setw(2) << std::setfill('0') << comp.comp_number << std::setfill(' ') << "] "
                  << std::left << std::setw(15) << comp.hill_name << std::right
                  << " (HS " << std::setw(3) << static_cast<int>(comp.hs) << ") | ";

        for (size_t i = 0; i < comp.top3.size(); ++i) {
            const auto& p = comp.top3[i];
            std::cout << (i + 1) << ". " << p.athlete_name
                      << " (" << p.jump1_dist << "m / " << p.jump2_dist << "m - " << p.total_points << ")";
            if (i + 1 < comp.top3.size()) {
                std::cout << " | ";
            }
        }
        std::cout << "\n";
    }
    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    int num_simulations = 1000;
    unsigned int seed = std::random_device{}();
    bool custom_seed = false;
    bool run_sample = false;
    std::string athletes_path = "data/athletes_current.csv";
    std::string out_path = "output/monte_carlo_results.csv";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--simulations" && i + 1 < argc) {
            num_simulations = std::stoi(argv[++i]);
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = static_cast<unsigned int>(std::stoul(argv[++i]));
            custom_seed = true;
        } else if (arg == "--athletes" && i + 1 < argc) {
            athletes_path = argv[++i];
        } else if (arg == "--output" && i + 1 < argc) {
            out_path = argv[++i];
        } else if (arg == "--sample") {
            run_sample = true;
        }
    }

    try {
        auto hills = load_hills("data/hills.csv");
        auto calendar = load_calendar("data/calendar.csv");
        auto athletes = load_athletes(athletes_path);

        std::mt19937 rng(seed);

        std::cout << "Dane: " << athletes_path << " (" << athletes.size() << " zawodnikow)\n";
        std::cout << "Seed: " << seed << (custom_seed ? " [wlasny]" : " [losowy]") << "\n\n";

        if (run_sample) {
            std::vector<CompetitionSummary> sample_log;
            simulate_season(athletes, hills, calendar, rng, &sample_log);
            print_sample_season(sample_log);
        }

        std::cout << "Uruchamianie Monte Carlo (" << num_simulations << " sezonow)...\n\n";
        auto stats = run_monte_carlo(athletes, hills, calendar, num_simulations, rng);

        std::unordered_map<int, const Athlete*> athlete_map;
        for (const auto& a : athletes) {
            athlete_map[a.id] = &a;
        }

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "Lp. | Zawodnik        | Sr. pkt | Kula %  | Top3 %  | Sr. zwyc. | Sr. podia\n";
        std::cout << "----------------------------------------------------------------------------\n";

        size_t limit = std::min<size_t>(20, stats.size());
        for (size_t i = 0; i < limit; ++i) {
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

        export_monte_carlo_csv(out_path, stats, athletes);
        std::cout << "\nZapisano pelne wyniki do: " << out_path << "\n";

    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << "\n";
        return 1;
    }

    return 0;
}