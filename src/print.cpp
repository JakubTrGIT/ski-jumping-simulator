#include "print.hpp"
#include "jump_simulator.hpp"
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

static std::string format_signed(double value, int precision) {
    if (std::abs(value) < 1e-9) {
        value = 0.0;
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << std::showpos << value;
    return oss.str();
}

static std::string format_judges(const std::array<double, 5>& scores) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1);
    for (size_t i = 0; i < scores.size(); ++i) {
        oss << std::setw(4) << scores[i];
        if (i + 1 < scores.size()) {
            oss << ' ';
        }
    }
    return oss.str();
}

static void print_jump_row(
    const std::string& rank_col,
    const std::string& name_col,
    const std::string& nation_col,
    int round_num,
    const JumpResult& j,
    const std::string& total_col,
    const std::string& wc_col
) {
    std::ostringstream dist_ss;
    dist_ss << std::fixed << std::setprecision(1) << j.distance << "m";

    std::cout << std::right << std::setw(2) << rank_col << " | "
              << std::left << std::setw(16) << name_col << ' '
              << std::setw(3) << nation_col << " | "
              << round_num << " | "
              << std::right << std::setw(6) << dist_ss.str() << " | "
              << std::setw(5) << format_signed(j.wind_speed, 2) << " | "
              << std::setw(5) << format_signed(j.wind_points, 1) << " | "
              << std::setw(2) << j.gate_delta << " | "
              << std::setw(5) << format_signed(j.gate_points, 1) << " | "
              << format_judges(j.judge_scores) << " | "
              << std::fixed << std::setprecision(1)
              << std::setw(4) << j.style_points << " | "
              << std::setw(5) << j.total_points << " | "
              << std::setw(5) << total_col << " | "
              << std::setw(3) << wc_col << "\n";
}

void print_competition_protocol(
    const Hill& hill,
    const CompetitionSummary& summary,
    const std::vector<CompetitionResult>& results,
    const std::unordered_map<int, const Athlete*>& athlete_map
) {
    const std::string eq_line(123, '=');
    const std::string dash_line(123, '-');
    double base_gate_m = calculate_base_gate_offset(hill, summary.base_wind);

    std::cout << eq_line << "\n";
    std::cout << "PROTOKOL KONKURSU: " << hill.name << " | "
              << "K-" << static_cast<int>(hill.k_point)
              << " / HS-" << static_cast<int>(hill.hill_size)
              << " | Wiatr bazowy: " << format_signed(summary.base_wind, 2) << " m/s"
              << " | Korekta belki bazowej: " << format_signed(base_gate_m, 1) << " m\n";
    std::cout << eq_line << "\n";
    std::cout << "Lp | Zawodnik             | S |   Odl. | Wiatr | Pkt W | Bl | Pkt B | Noty sedziowskie         | Styl | Seria | Razem |  PS\n";
    std::cout << dash_line << "\n";

    bool printed_cutoff = false;
    for (const auto& r : results) {
        if (!r.has_jump2 && !printed_cutoff) {
            std::cout << "----------------------------------------- POZA SERIA FINALOWA (31-"
                      << results.size() << ") -----------------------------------------\n";
            printed_cutoff = true;
        }

        const Athlete* a = athlete_map.at(r.athlete_id);
        std::string short_name = a->first_name.empty()
            ? a->last_name
            : (std::string(1, a->first_name[0]) + ". " + a->last_name);
        if (short_name.size() > 16) {
            short_name = short_name.substr(0, 16);
        }

        std::ostringstream total_ss;
        total_ss << std::fixed << std::setprecision(1) << r.total_points;
        std::string wc_str = (r.world_cup_points > 0) ? std::to_string(r.world_cup_points) : "-";

        print_jump_row(std::to_string(r.rank), short_name, a->nation, 1, r.jump1, total_ss.str(), wc_str);

        if (r.has_jump2) {
            print_jump_row("", "", "", 2, r.jump2, "", "");
            std::cout << dash_line << "\n";
        }
    }
    std::cout << eq_line << "\n";
}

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

void print_available_hills(const std::vector<Hill>& hills) {
    std::cerr << "Dostepne skocznie:\n";
    for (const auto& h : hills) {
        std::cerr << "  - " << h.name << " (HS " << static_cast<int>(h.hill_size) << ")\n";
    }
}