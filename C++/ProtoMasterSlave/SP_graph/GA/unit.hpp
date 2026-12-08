#pragma once
#include <random>
#include <unordered_set>
#include <algorithm>
#include <matrix.hpp>

class Unit
{
private:
    std::vector<int> route;
    float fitness;

    void checkAndRemoveLoop()
    { 
        auto it = route.begin();
        while (it != route.end())
        {
            auto duplicate = std::find(route.begin(), it, *it);

            if (duplicate != it)
            {
                it = route.erase(duplicate + 1, it + 1);
                continue;
            }
            ++it;
        }
    }

    void calculateFitness(const Math::matrix<double>& distances);

public:
    Unit(std::vector<int> route, const Math::matrix<double>& distances);
    /// @brief Функция кроссинговера, принимает ссылку на генератор для избежания
    /// его реинициализации при каждой операции. Генератор создаётся один на поток,
    /// в будущем - один на устройство, где производится фрагмент распределённых
    /// вычислений.
    /// @param another_unit второй родитель
    /// @param gen ссылка на генератор случайных числе данного потока / устройства
    /// @param matrix ссылка на исходный граф для сверки весов
    /// @return Unit - новая особь
    Unit MakeChild(Unit &another_unit, std::mt19937 &gen, const Math::matrix<double>& distances);
    void Mutate(std::mt19937 &gen, const Math::matrix<double>& distances);
    inline float Fitness() const { return fitness; }
    inline const std::vector<int>& Route() const { return route; }
};