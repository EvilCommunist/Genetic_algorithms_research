#include <iostream>
#include <chrono>
#include "master_ga.hpp"

int main(int argc, char *argv[])
{
    // Значения по умолчанию
    int slaves = 4;
    int pop = 100;
    float mutation = 0.3f;
    float crossover = 0.7f;
    int max_iter = 150;
    float border_min = -20.0f;
    float border_max = 20.0f;

    if (argc == 8)
    {
        try
        {
            slaves = std::stoi(argv[1]);
            pop = std::stoi(argv[2]);
            mutation = std::stof(argv[3]);
            crossover = std::stof(argv[4]);
            max_iter = std::stoi(argv[5]);
            border_min = std::stof(argv[6]);
            border_max = std::stof(argv[7]);
        }
        catch (const std::exception &e)
        {
            std::cerr << "Ошибка парсинга аргументов: " << e.what() << std::endl;
            return 1;
        }
    }
    else if (argc != 1)
    {
        std::cerr << "Использование: " << argv[0]
                  << " [slaves] [pop] [mutation] [crossover] [max_iter] [border_min] [border_max]"
                  << std::endl;
        return 1;
    }

    MasterGA ga(pop, mutation, crossover,
                max_iter, {border_min, border_max}, slaves);
    auto start = std::chrono::high_resolution_clock::now();
    auto result = ga.run();
    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double> elapsed = end - start;

    std::cout << "[{\"time\": " << elapsed.count()
              << "}, {\"res\": " << result.Point() << "}]" << std::endl;
}