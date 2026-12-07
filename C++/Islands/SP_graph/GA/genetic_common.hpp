#pragma once

#include "unit.hpp"
#include "genetic_island.hpp"
#include <matrix.hpp>

class GA
{
private:
    int islands_amount;
    int island_population_size;
    float p_mutation;
    float p_crossover;
    int migration_gen_step;
    int max_iter_per_island;
    
    const Math::matrix<double>& distances;
    int start_node;
    int end_node;

public:
    GA(int islands, int island_pop, float mutation, float crossover,
       int migration_gen, int max_it_isl, 
       const Math::matrix<double>& graph, int start, int end);

    Unit run();
};