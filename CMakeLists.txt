cmake_minimum_required(VERSION 3.20)
project(SkiJumpingSimulator)

set(CMAKE_CXX_STANDARD 20)

add_executable(ski_sim 
src/main.cpp
src/csv_loader.cpp
src/jump_simulator.cpp
src/competition_simulator.cpp
src/season_simulator.cpp
src/monte_carlo.cpp
src/print.cpp)
target_include_directories(ski_sim PRIVATE include)