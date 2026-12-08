#pragma once
#include "thread_pool.hpp"
#include "unit.hpp"
#include "matrix.hpp"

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

public:
    MasterGA(int pop_size, float mut, float cross, int max_iter,
             const Math::matrix<double>& graph, int start, int end, int num_threads)
        : population_size(pop_size), p_mutation(mut), p_crossover(cross),
          max_iterations(max_iter),
          pool(num_threads), distances(graph), start_node(start), end_node(end),
          masterGen(std::random_device{}()) 
    {}

    void InitializePopulation();
    void Iteration();
    Unit run();
    Unit GetBest() const;
    
private:
    Unit generateRandomPath();
    Unit findBest(const std::vector<Unit>& sample) const;
};