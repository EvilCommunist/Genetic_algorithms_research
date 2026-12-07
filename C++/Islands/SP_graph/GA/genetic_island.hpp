#pragma once

#include "unit.hpp"
#include <random>
#include <vector>
#include <matrix.hpp>

class IslandGA
{
private:
    int population_size;
    float p_mutation;
    float p_crossover;
    std::mt19937 generator;
    std::vector<Unit> current_population;
    std::vector<Unit> best_history;
    
    const Math::matrix<double>& distances;
    int start_node;
    int end_node;
    
    int max_iter;

    Unit findBest(const std::vector<Unit>& sample) const;
    std::vector<Unit> randomChoose();
    std::vector<Unit> tournament();
    
    std::vector<int> generateRandomPath();

public:
    IslandGA(int pop_size, float mutation, float crossover, 
             const Math::matrix<double>& graph, int start, int end, int iterations);
             
    void InitializePopulation();
    void Iteration();
    
    std::vector<Unit> MigrateBest();
    void AcceptMigrants(std::vector<Unit> &migrants);
    inline Unit GetTotalBest() { return findBest(best_history); }
};