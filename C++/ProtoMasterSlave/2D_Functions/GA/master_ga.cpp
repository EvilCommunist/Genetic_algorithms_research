#include "master_ga.hpp"
#include <algorithm>

MasterGA::MasterGA(int pop_size, float mut, float cross, int max_iter,
                       std::pair<float, float> borders, int num_threads)
    : population_size(pop_size), p_mutation(mut), p_crossover(cross),
      max_iterations(max_iter), pool(num_threads),
      search_borders(borders), init_dist(borders.first, borders.second),
      masterGen(std::random_device{}())
{
}

void MasterGA::checkAndFixBorders(Unit& unit) const {
    if (unit.Point() < search_borders.first) {
        unit = Unit(search_borders.first);
    }
    if (unit.Point() > search_borders.second) {
        unit = Unit(search_borders.second);
    }
}

void MasterGA::InitializePopulation() {
    population.reserve(population_size);
    for (int i = 0; i < population_size; i++) {
        float x = init_dist(masterGen);
        population.push_back(Unit(x));
    }
}

Unit MasterGA::findBest(const std::vector<Unit>& sample) const {
    if (sample.empty()) return Unit(0.0f);
    Unit best = sample[0];
    for (const auto& ind : sample) {
        if (ind.Fitness() < best.Fitness()) best = ind;
    }
    return best;
}

void MasterGA::Iteration() {
    std::vector<std::future<Unit>> selection_futures;
    selection_futures.reserve(population_size);

    for (int i = 0; i < population_size; ++i) {
        selection_futures.push_back(pool.enqueue([this]() {
            thread_local std::mt19937 localGen(std::random_device{}());
            std::uniform_int_distribution<size_t> idx_dist(0, population.size() - 1);
            
            std::vector<Unit> contestants;
            contestants.reserve(3);
            for (int k = 0; k < 3; ++k) {
                contestants.push_back(population[idx_dist(localGen)]);
            }
            return findBest(contestants);
        }));
    }

    std::vector<Unit> selected;
    selected.reserve(population_size);
    for (auto& fut : selection_futures) {
        selected.push_back(fut.get());
    }

    std::vector<std::future<Unit>> offspring_futures;
    offspring_futures.reserve(population_size);

    for (size_t i = 0; i + 1 < selected.size(); i += 2) {
        offspring_futures.push_back(pool.enqueue([this, i, &selected]() {
            thread_local std::mt19937 localGen(std::random_device{}());
            Unit child = selected[i].MakeChild(selected[i+1], localGen);
            
            std::uniform_real_distribution<float> mut_dist(0.0f, 1.0f);
            if (mut_dist(localGen) < p_mutation) {
                child.Mutate(localGen);
            }
            checkAndFixBorders(child);
            return child;
        }));
        
        offspring_futures.push_back(pool.enqueue([this, i, &selected]() {
            thread_local std::mt19937 localGen(std::random_device{}());
            Unit child = selected[i+1].MakeChild(selected[i], localGen);
            
            std::uniform_real_distribution<float> mut_dist(0.0f, 1.0f);
            if (mut_dist(localGen) < p_mutation) {
                child.Mutate(localGen);
            }
            checkAndFixBorders(child);
            return child;
        }));
    }

    if (selected.size() % 2 != 0) {
        offspring_futures.push_back(pool.enqueue([this, &selected]() {
            thread_local std::mt19937 localGen(std::random_device{}());
            Unit child = selected.back();
            std::uniform_real_distribution<float> mut_dist(0.0f, 1.0f);
            if (mut_dist(localGen) < p_mutation) {
                child.Mutate(localGen);
            }
            checkAndFixBorders(child);
            return child;
        }));
    }

    std::vector<Unit> offspring;
    offspring.reserve(offspring_futures.size());
    for (auto& fut : offspring_futures) {
        offspring.push_back(fut.get());
    }

    std::vector<Unit> combined = std::move(population);
    combined.insert(combined.end(), offspring.begin(), offspring.end());

    std::sort(combined.begin(), combined.end(), [](const Unit& a, const Unit& b) {
        return a.Fitness() < b.Fitness();
    });

    if (combined.size() > population_size) {
        combined.erase(combined.begin() + population_size, combined.end());
    }
    
    population = std::move(combined);
}

Unit MasterGA::run() {
    InitializePopulation();
    for (int i = 0; i < max_iterations; ++i) {
        Iteration();
    }
    return GetBest();
}

Unit MasterGA::GetBest() const {
    return findBest(population);
}