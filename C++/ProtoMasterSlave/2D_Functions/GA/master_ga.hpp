#pragma once
#include "thread_pool.hpp"
#include "unit.hpp"
#include <vector>
#include <random>
#include <utility>

class MasterGA {
private:
    int population_size;
    float p_mutation;
    float p_crossover;
    int max_iterations;
    std::vector<Unit> population;
    ThreadPool pool;
    
    std::pair<float, float> search_borders;
    std::uniform_real_distribution<float> init_dist;
    
    std::mt19937 masterGen;

    Unit findBest(const std::vector<Unit>& sample) const;
    void checkAndFixBorders(Unit& unit) const;

public:
    MasterGA(int pop_size, float mut, float cross, int max_iter,
               std::pair<float, float> borders, int num_threads);

    void InitializePopulation();
    void Iteration();
    Unit run();
    Unit GetBest() const;
};