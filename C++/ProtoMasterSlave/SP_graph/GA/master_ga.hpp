#pragma once
#include "thread_pool.hpp"
#include "unit.hpp"
#include "matrix.hpp"
#include <vector>
#include <random>

class MasterGA {
private:
    int population_size;
    float p_mutation;
    float p_crossover;
    int max_iterations;
    std::vector<Unit> population;
    ThreadPool pool;
    
    const Math::matrix<double>& distances;
    int start_node;
    int end_node;
    
    std::mt19937 masterGen;

    Unit findBest(const std::vector<Unit>& sample) const;
    Unit generateRandomPath();

public:
    MasterGA(int pop_size, float mut, float cross, int max_iter,
             const Math::matrix<double>& graph, int start, int end, int num_threads);

    void InitializePopulation();
    void Iteration();
    Unit run();
    Unit GetBest() const;
};