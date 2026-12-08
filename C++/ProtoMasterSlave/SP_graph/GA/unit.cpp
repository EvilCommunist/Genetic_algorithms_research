#include "unit.hpp"
#include <stdexcept>

Unit::Unit(std::vector<int> r, const Math::matrix<double>& distances) 
    : route(std::move(r)) 
{
    calculateFitness(distances);
}

void Unit::calculateFitness(const Math::matrix<double>& distances) {
    if (route.size() < 2) {
        fitness = std::numeric_limits<float>::infinity();
        return;
    }

    double total_weight = 0.0;
    for (size_t i = 1; i < route.size(); ++i) {
        double weight = distances(route[i - 1], route[i]);
        
        if (weight == 0.0) {
            fitness = std::numeric_limits<float>::infinity();
            return;
        }
        total_weight += weight;
    }
    fitness = static_cast<float>(total_weight);
}

Unit Unit::MakeChild(Unit &another_unit, std::mt19937 &gen, const Math::matrix<double>& distances) {
    if (route.size() < 3 || another_unit.route.size() < 3) {
        return *this;
    }

    std::vector<int> common_nodes;
    for (size_t i = 1; i < route.size() - 1; ++i) {
        int node = route[i];
        auto it = std::find(another_unit.route.begin() + 1, another_unit.route.end() - 1, node);
        if (it != another_unit.route.end() - 1) {
            common_nodes.push_back(node);
        }
    }

    if (common_nodes.empty()) {
        return *this;
    }

    std::uniform_int_distribution<size_t> idx_dist(0, common_nodes.size() - 1);
    int chosen_node = common_nodes[idx_dist(gen)];

    auto it1 = std::find(route.begin(), route.end(), chosen_node);
    auto it2 = std::find(another_unit.route.begin(), another_unit.route.end(), chosen_node);
    
    size_t slice1 = std::distance(route.begin(), it1);
    size_t slice2 = std::distance(another_unit.route.begin(), it2);

    std::vector<int> raw_path;
    raw_path.reserve(route.size());
    
    raw_path.insert(raw_path.end(), route.begin(), route.begin() + slice1);
    raw_path.insert(raw_path.end(), another_unit.route.begin() + slice2, another_unit.route.end());

    Unit child(raw_path, distances);
    child.checkAndRemoveLoop(); 

    child.calculateFitness(distances);

    return child;
}

void Unit::Mutate(std::mt19937 &gen, const Math::matrix<double>& distances) {
    if (route.size() < 3) return;

    std::uniform_int_distribution<size_t> idx_dist(1, route.size() - 2);
    size_t mutate_idx = idx_dist(gen);

    std::vector<int> new_route(route.begin(), route.begin() + mutate_idx);
    
    int target = route.back();
    int current = new_route.back();

    std::unordered_set<int> visited(new_route.begin(), new_route.end());
    
    size_t steps = 0;
    size_t max_steps = distances.rows() * 10;

    while (current != target && steps < max_steps) {
        std::vector<int> neighbors;
        for (size_t n = 0; n < distances.rows(); ++n) {
            if (distances(current, n) != 0.0 && !visited.contains(n)) {
                neighbors.push_back(n);
            }
        }

        if (!neighbors.empty()) {
            std::uniform_int_distribution<size_t> n_dist(0, neighbors.size() - 1);
            int next_node = neighbors[n_dist(gen)];
            new_route.push_back(next_node);
            visited.insert(next_node);
            current = next_node;
        } else {
            if (new_route.size() <= mutate_idx) {
                break; 
            }
            visited.erase(new_route.back());
            new_route.pop_back();
            current = new_route.back();
        }
        steps++;
    }

    if (current == target) {
        route = new_route;
        checkAndRemoveLoop(); 
        
        calculateFitness(distances);
    }
}