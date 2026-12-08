#include "master_ga.hpp"
#include <algorithm>
#include <unordered_set>

MasterGA::MasterGA(int pop_size, float mut, float cross, int max_iter,
                   const Math::matrix<double>& graph, int start, int end, int num_threads)
    : population_size(pop_size), p_mutation(mut), p_crossover(cross),
      max_iterations(max_iter), pool(num_threads), distances(graph), 
      start_node(start), end_node(end), masterGen(std::random_device{}()) 
{
}

Unit MasterGA::generateRandomPath() {
    std::vector<int> path;
    path.push_back(start_node);
    std::unordered_set<int> visited;
    visited.insert(start_node);
    int current = start_node;
    size_t steps = 0;
    size_t max_steps = distances.rows() * 10;

    while (current != end_node && steps < max_steps) {
        std::vector<int> neighbors;
        for (size_t n = 0; n < distances.rows(); ++n) {
            if (distances(current, n) != 0.0 && !visited.contains(n)) {
                neighbors.push_back(n);
            }
        }
        if (!neighbors.empty()) {
            std::uniform_int_distribution<size_t> n_dist(0, neighbors.size() - 1);
            int next_node = neighbors[n_dist(masterGen)];
            path.push_back(next_node);
            visited.insert(next_node);
            current = next_node;
        } else {
            if (path.size() <= 1) break;
            visited.erase(path.back());
            path.pop_back();
            current = path.back();
        }
        steps++;
    }
    return Unit(path, distances);
}

void MasterGA::InitializePopulation() {
    population.reserve(population_size);
    for (int i = 0; i < population_size; i++) {
        population.push_back(generateRandomPath());
    }
}

Unit MasterGA::findBest(const std::vector<Unit>& sample) const {
    if (sample.empty()) return Unit({}, distances);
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
            
            std::vector<Unit> contestants;
            std::uniform_int_distribution<size_t> idx_dist(0, population.size() - 1);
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
            Unit child = selected[i].MakeChild(selected[i+1], localGen, distances);
            
            std::uniform_real_distribution<float> mut_dist(0.0f, 1.0f);
            if (mut_dist(localGen) < p_mutation) {
                child.Mutate(localGen, distances);
            }
            return child;
        }));
        
        offspring_futures.push_back(pool.enqueue([this, i, &selected]() {
            thread_local std::mt19937 localGen(std::random_device{}());
            Unit child = selected[i+1].MakeChild(selected[i], localGen, distances);
            
            std::uniform_real_distribution<float> mut_dist(0.0f, 1.0f);
            if (mut_dist(localGen) < p_mutation) {
                child.Mutate(localGen, distances);
            }
            return child;
        }));
    }

    if (selected.size() % 2 != 0) {
        offspring_futures.push_back(pool.enqueue([this, &selected]() {
            thread_local std::mt19937 localGen(std::random_device{}());
            Unit child = selected.back();
            std::uniform_real_distribution<float> mut_dist(0.0f, 1.0f);
            if (mut_dist(localGen) < p_mutation) {
                child.Mutate(localGen, distances);
            }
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