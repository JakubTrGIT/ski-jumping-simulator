#include <iostream>
#include "models.hpp"
#include "csv_loader.hpp"



int main() {
    try {
        auto hills = load_hills("data/hills.csv");
        auto calendar = load_calendar("data/calendar.csv");
        auto athletes = load_athletes("data/athletes.csv");

        std::cout << "Wczytano skoczni: " << hills.size() << "\n";
        std::cout << "Wczytano konkursow: " << calendar.size() << "\n";
        std::cout << "Wczytano zawodnikow: " << athletes.size() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Blad: " << e.what() << "\n";
        return 1;
    }
    return 0;

}