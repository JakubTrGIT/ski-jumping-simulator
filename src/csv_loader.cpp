#include "csv_loader.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

static HillType parse_hill_type(const std::string& type_str) {
    if (type_str == "normal") return HillType::normal;
    if (type_str == "flying") return HillType::flying;
    return HillType::large;
}

std::vector<Hill> load_hills(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Nie mozna otworzyc pliku: " + filepath);
    }

    std::vector<Hill> hills;
    std::string line;
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string token;
        Hill hill;

        std::getline(ss, token, ','); hill.id = std::stoi(token);
        std::getline(ss, hill.name, ',');
        std::getline(ss, hill.nation, ',');
        std::getline(ss, token, ','); hill.hill_type = parse_hill_type(token);
        std::getline(ss, token, ','); hill.k_point = std::stod(token);
        std::getline(ss, token, ','); hill.hill_size = std::stod(token);
        std::getline(ss, token, ','); hill.points_per_meter = std::stod(token);
        std::getline(ss, token, ','); hill.wind_factor_head = std::stod(token);
        std::getline(ss, token, ','); hill.wind_factor_tail = std::stod(token);

        hills.push_back(hill);
    }

    return hills;
}


std::vector<Competition> load_calendar(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Nie mozna otworzyc pliku: " + filepath);
    }

    std::vector<Competition> calendar;
    std::string line;
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string token;
        Competition comp;

        std::getline(ss, token, ','); comp.id = std::stoi(token);
        std::getline(ss, comp.date, ',');
        std::getline(ss, token, ','); comp.hill_id = std::stoi(token);
        std::getline(ss, token, ','); comp.is_four_hills = (std::stoi(token) == 1);

        calendar.push_back(comp);
    }

    return calendar;
}



std::vector<Athlete> load_athletes(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Nie mozna otworzyc pliku: " + filepath);
    }

    std::vector<Athlete> athletes;
    std::string line;
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string token;
        Athlete athlete;

        std::getline(ss, token, ','); athlete.id = std::stoi(token);
        std::getline(ss, athlete.first_name, ',');
        std::getline(ss, athlete.last_name, ',');
        std::getline(ss, athlete.nation, ',');
        std::getline(ss, token, ','); athlete.base_skill = std::stod(token);
        std::getline(ss, token, ','); athlete.consistency  = std::stod(token);
        std::getline(ss, token, ','); athlete.base_style = std::stod(token);
        std::getline(ss, token, ','); athlete.flying_bonus = std::stod(token);


        athletes.push_back(athlete);
    }

    return athletes;
}