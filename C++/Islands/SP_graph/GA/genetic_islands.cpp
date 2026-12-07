#include "genetic_island.hpp"
#include <algorithm>
#include <iterator>
#include <unordered_set>

constexpr auto migrants_percentage = 0.2f;

IslandGA::IslandGA(int pop_size, float mutation, float crossover,
                   const Math::matrix<double>& graph, int start, int end, int iterations) 
    : generator(std::random_device{}()),
      population_size(pop_size),
      p_mutation(mutation),
      p_crossover(crossover),
      distances(graph),
      start_node(start),
      end_node(end),
      max_iter(iterations)
{
}

std::vector<int> IslandGA::generateRandomPath() {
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
            int next_node = neighbors[n_dist(generator)];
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

    return path;
}

void IslandGA::InitializePopulation()
{
    current_population.reserve(population_size);
    best_history.reserve(max_iter);

    for (int i = 0; i < population_size; i++)
    {
        std::vector<int> path;
        while (path.empty() || path.back() != end_node) {
            path = generateRandomPath();
        }
        current_population.emplace_back(path, distances);
    }

    best_history.push_back(findBest(current_population));
}

Unit IslandGA::findBest(const std::vector<Unit> &sample) const
{
    if (sample.empty()) return Unit({}, distances);
    
    Unit best = sample[0];
    for (const auto& individual : sample)
    {
        if (individual.Fitness() < best.Fitness())
        {
            best = individual;
        }
    }
    return best;
}

std::vector<Unit> IslandGA::randomChoose()
{
    int k = std::min(3, static_cast<int>(current_population.size()));
    std::vector<Unit> chosen;
    chosen.reserve(k);

    std::uniform_int_distribution<size_t> dist(0, current_population.size() - 1);
    std::vector<size_t> used;
    used.reserve(k);
    
    while (chosen.size() < k)
    {
        size_t idx = dist(generator);
        bool is_duplicate = false;
 
        for (size_t u : used)
        {
            if (u == idx)
            {
                is_duplicate = true;
                break;
            }
        }  
        if (!is_duplicate)
        {
            used.push_back(idx);
            chosen.push_back(current_population[idx]);
        }
    }
    return chosen;
}

std::vector<Unit> IslandGA::tournament()
{
    std::vector<Unit> selected{};
    selected.reserve(current_population.size());
    for (size_t i = 0; i < current_population.size(); i++)
    {
        std::vector<Unit> contestants = randomChoose();
        selected.push_back(findBest(contestants));
    }
    return selected;
}

void IslandGA::Iteration()
{
    std::vector<Unit> selected = tournament();

    std::vector<Unit> offspring;
    offspring.reserve(population_size);

    std::uniform_real_distribution<float> chance_dist(0.0f, 1.0f);

    for (size_t i = 0; i + 1 < selected.size(); i += 2)
    {
        if (chance_dist(generator) < p_crossover)
        {
            Unit child1 = selected[i].MakeChild(selected[i + 1], generator, distances);
            Unit child2 = selected[i + 1].MakeChild(selected[i], generator, distances);

            if (chance_dist(generator) < p_mutation)
                child1.Mutate(generator, distances);
            if (chance_dist(generator) < p_mutation)
                child2.Mutate(generator, distances);

            offspring.push_back(std::move(child1));
            offspring.push_back(std::move(child2));
        }
        else
        {
            Unit copy1 = selected[i];
            Unit copy2 = selected[i + 1];

            if (chance_dist(generator) < p_mutation)
                copy1.Mutate(generator, distances);
            if (chance_dist(generator) < p_mutation)
                copy2.Mutate(generator, distances);

            offspring.push_back(std::move(copy1));
            offspring.push_back(std::move(copy2));
        }
    }

    if (selected.size() % 2 != 0)
    {
        Unit last_child = selected.back();
        if (chance_dist(generator) < p_mutation)
            last_child.Mutate(generator, distances);
        offspring.push_back(std::move(last_child));
    }

    std::vector<Unit> combined = std::move(current_population);
    combined.reserve(population_size * 2);
    combined.insert(combined.end(),
                    std::make_move_iterator(offspring.begin()),
                    std::make_move_iterator(offspring.end()));

    std::sort(combined.begin(), combined.end(), [](const Unit &a, const Unit &b)
              {
                  return a.Fitness() < b.Fitness(); 
              });

    if (combined.size() > population_size)
    {
        combined.erase(combined.begin() + population_size, combined.end());
    }

    current_population = std::move(combined);

    best_history.push_back(current_population[0]);
}

std::vector<Unit> IslandGA::MigrateBest()
{
    size_t migrants_count = static_cast<size_t>(current_population.size() * migrants_percentage);
    std::vector<Unit> migrants(current_population.begin(),
                               current_population.begin() + migrants_count);
    return migrants;
}

void IslandGA::AcceptMigrants(std::vector<Unit> &migrants)
{
    auto replace_start_it = current_population.end() - migrants.size();
    std::move(migrants.begin(), migrants.begin() + migrants.size(), replace_start_it);
}