#include "monte_carlo.hpp"
#include "season_simulator.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <unordered_map>

std::vector<MonteCarloStats> run_monte_carlo(
    const std::vector<Athlete>& athletes,
    const std::vector<Hill>& hills,
    const std::vector<Competition>& calendar,
    int num_simulations,
    std::mt19937& rng
) {
    struct Accumulator {
        long long total_points = 0;
        long long total_rank = 0;
        int globe_wins = 0;
        int top3_finishes = 0;
        long long total_wins = 0;
        long long total_podiums = 0;
    };
    std::unordered_map<int, Accumulator> acc_map;
    for (const auto& a : athletes) {
        acc_map[a.id] = Accumulator{};
    }

    for (int sim = 0; sim < num_simulations; ++sim) {
        auto standings = simulate_season(athletes, hills, calendar, rng);
        for (const auto& s : standings) {
            auto& acc = acc_map[s.athlete_id];
            acc.total_points += s.total_points;
            acc.total_rank += s.rank;
            acc.total_wins += s.wins;
            acc.total_podiums += s.podiums;
            if (s.rank == 1) {
                acc.globe_wins++;
            }
            if (s.rank <= 3) {
                acc.top3_finishes++;
            }
        }
    }

    std::vector<MonteCarloStats> results;
    results.reserve(athletes.size());
    double n = static_cast<double>(num_simulations);
    for (const auto& a : athletes) {
            const auto& acc = acc_map[a.id];
            MonteCarloStats st;
            st.athlete_id = a.id;
            st.avg_points = acc.total_points / n;
            st.avg_rank = acc.total_rank / n;
            st.crystal_globe_prob = (acc.globe_wins / n) * 100.0;
            st.top3_prob = (acc.top3_finishes / n) * 100.0;
            st.avg_wins = acc.total_wins / n;
            st.avg_podiums = acc.total_podiums / n;
            results.push_back(st);
        }

        std::sort(results.begin(), results.end(), [](const MonteCarloStats& a, const MonteCarloStats& b) {
            return a.avg_points > b.avg_points;
        });

        return results;
    }

    void export_monte_carlo_csv(
        const std::string& filepath,
        const std::vector<MonteCarloStats>& stats,
        const std::vector<Athlete>& athletes
    ) {
        std::filesystem::path path(filepath);
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path());
        }

        std::ofstream file(filepath);
        if (!file.is_open()) {
            throw std::runtime_error("Nie mozna utworzyc pliku: " + filepath);
        }

        std::unordered_map<int, const Athlete*> athlete_map;
        for (const auto& a : athletes) {
            athlete_map[a.id] = &a;
        }

        file << "rank,athlete_id,first_name,last_name,country,avg_points,avg_rank,crystal_globe_pct,top3_pct,avg_wins,avg_podiums\n";
        file << std::fixed << std::setprecision(2);

        for (size_t i = 0; i < stats.size(); ++i) {
            const auto& st = stats[i];
            const Athlete* a = athlete_map[st.athlete_id];
            file << (i + 1) << ","
                << a->id << ","
                << a->first_name << ","
                << a->last_name << ","
                << a->nation << ","
                << st.avg_points << ","
                << st.avg_rank << ","
                << st.crystal_globe_prob << ","
                << st.top3_prob << ","
                << st.avg_wins << ","
                << st.avg_podiums << "\n";
        }
    }
