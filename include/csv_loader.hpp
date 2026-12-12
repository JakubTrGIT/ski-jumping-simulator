#pragma once

#include <string>
#include <vector>
#include "models.hpp"

std::vector<Hill> load_hills(const std::string& filepath);
std::vector<Competition> load_calendar(const std::string& filepath);
std::vector<Athlete> load_athletes(const std::string& filepath);
