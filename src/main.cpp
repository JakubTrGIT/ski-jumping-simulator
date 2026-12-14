#include <algorithm>
#include <cctype>
#include <iostream>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
#include "competition_simulator.hpp"
#include "csv_loader.hpp"
#include "models.hpp"
#include "monte_carlo.hpp"
#include "print.hpp"
#include "season_simulator.hpp"

static const Hill* find_hill(const std::vector<Hill>& hills, const std::string& query) {
    auto to_lower = [](std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return s;
    };

    std::string q = to_lower(query);
    for (const auto& h : hills) {
        if (to_lower(h.name).find(q) != std::string::npos) {
            return &h;
        }
    }
    return nullptr;
}

int main(int argc, char* argv[]) {
    int num_simulations = 1000;
    unsigned int seed = std::random_device{}();
    bool custom_seed = false;
    bool run_sample = false;
    std::string comp_hill_query;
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
        } else if (arg == "--comp" && i + 1 < argc) {
            comp_hill_query = argv[++i];
        }
    }

    try {
        auto hills = load_hills("data/hills.csv");
        auto calendar = load_calendar("data/calendar.csv");
        auto athletes = load_athletes(athletes_path);

        std::mt19937 rng(seed);
        std::unordered_map<int, const Athlete*> athlete_map;
        for (const auto& a : athletes) {
            athlete_map[a.id] = &a;
        }

        std::cout << "Dane: " << athletes_path << " (" << athletes.size() << " zawodnikow)\n";
        std::cout << "Seed: " << seed << (custom_seed ? " [wlasny]" : " [losowy]") << "\n\n";

        if (!comp_hill_query.empty()) {
            const Hill* hill = find_hill(hills, comp_hill_query);
            if (!hill) {
                std::cerr << "Nie znaleziono skoczni: " << comp_hill_query << "\n";
                print_available_hills(hills);
                return 1;
            }
            CompetitionSummary summary;
            auto results = simulate_competition(athletes, *hill, rng, &summary);
            print_competition_protocol(*hill, summary, results, athlete_map);
            return 0;
        }

        if (run_sample) {
            std::vector<CompetitionSummary> sample_log;
            simulate_season(athletes, hills, calendar, rng, &sample_log);
            print_sample_season(sample_log);
        }

        std::cout << "Uruchamianie Monte Carlo (" << num_simulations << " sezonow)...\n\n";
        auto stats = run_monte_carlo(athletes, hills, calendar, num_simulations, rng);
        print_monte_carlo_table(stats, athlete_map);

        export_monte_carlo_csv(out_path, stats, athletes);
        std::cout << "\nZapisano pelne wyniki do: " << out_path << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << "\n";
        return 1;
    }

    return 0;
}