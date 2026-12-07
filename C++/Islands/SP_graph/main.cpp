#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <chrono>
#include <stdexcept>
#include "genetic_common.hpp"
#include "matrix.hpp"

#include <windows.h> // for windows build ONLY

Math::matrix<double> loadGraphFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл: " + filename);
    }

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    
    std::vector<double> values;
    std::string num_str = "";

    for (char c : content) {
        if (std::isdigit(c) || c == '.' || c == '-') {
            num_str += c;
        } else if (!num_str.empty()) {
            values.push_back(std::stod(num_str));
            num_str.clear();
        }
    }
    if (!num_str.empty()) {
        values.push_back(std::stod(num_str));
    }

    int n = static_cast<int>(std::sqrt(values.size()));
    if (n * n != values.size()) {
        throw std::runtime_error("Количество элементов в файле не образует квадратную матрицу!");
    }

    Math::matrix<double> graph(n, n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            graph(i, j) = values[i * n + j];
        }
    }
    return graph;
}

void printHelp(const char* progName) {
    std::cout << "Использование: " << progName << " [опции]\n"
              << "Опции:\n"
              << "  -f <file>    Путь к JSON-файлу с графом (по умолчанию graph.json)\n"
              << "  -s <int>     Стартовый узел (по умолчанию 0)\n"
              << "  -e <int>     Конечный узел (по умолчанию 7)\n"
              << "  -i <int>     Количество островов (по умолчанию 4)\n"
              << "  -p <int>     Размер популяции на острове (по умолчанию 100)\n"
              << "  -m <float>   Вероятность мутации (по умолчанию 0.3)\n"
              << "  -c <float>   Вероятность кроссовера (по умолчанию 0.7)\n"
              << "  -g <int>     Шаг миграции (по умолчанию 20)\n"
              << "  -t <int>     Количество итераций (по умолчанию 150)\n";
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    std::string filename = "graph.json";
    int start = 0, end = 7;
    int islands = 4, pop_size = 100;
    float mutation = 0.3f, crossover = 0.7f;
    int migration_gen = 20, max_iter = 150;

    for (int i = 1; i < argc; i += 2) {
        if (i + 1 >= argc) {
            printHelp(argv[0]);
            return 1;
        }
        std::string arg = argv[i];
        try {
            if (arg == "-f") filename = argv[i + 1];
            else if (arg == "-s") start = std::stoi(argv[i + 1]);
            else if (arg == "-e") end = std::stoi(argv[i + 1]);
            else if (arg == "-i") islands = std::stoi(argv[i + 1]);
            else if (arg == "-p") pop_size = std::stoi(argv[i + 1]);
            else if (arg == "-m") mutation = std::stof(argv[i + 1]);
            else if (arg == "-c") crossover = std::stof(argv[i + 1]);
            else if (arg == "-g") migration_gen = std::stoi(argv[i + 1]);
            else if (arg == "-t") max_iter = std::stoi(argv[i + 1]);
            else {
                std::cerr << "Неизвестный аргумент: " << arg << "\n";
                printHelp(argv[0]);
                return 1;
            }
        } catch (const std::exception& e) {
            std::cerr << "Ошибка парсинга значения для " << arg << ": " << e.what() << "\n";
            return 1;
        }
    }

        std::cout << "Загрузка графа из " << filename << "...\n";
        Math::matrix<double> graph = loadGraphFromFile(filename);
        int n = graph.rows();
        std::cout << "Граф успешно загружен. Размерность: " << n << "x" << n << "\n";

        if (start < 0 || start >= n || end < 0 || end >= n) {
            std::cerr << "Ошибка: стартовый или конечный узел выходит за пределы графа!\n";
            return 1;
        }
        if (start == end) {
            std::cerr << "Ошибка: стартовый и конечный узлы совпадают!\n";
            return 1;
        }

        GA ga(islands, pop_size, mutation, crossover, migration_gen, max_iter, graph, start, end);

        auto start_time = std::chrono::high_resolution_clock::now();
        Unit result = ga.run();
        auto end_time = std::chrono::high_resolution_clock::now();

        std::chrono::duration<double> elapsed = end_time - start_time;

        std::cout << "\n======================================\n";
        std::cout << "Время выполнения: " << elapsed.count() << " сек.\n";
        std::cout << "Вес найденного пути: " << result.Fitness() << "\n";
        std::cout << "Путь: ";
        for (int node : result.Route()) {
            std::cout << node << " ";
        }
        std::cout << "\n======================================\n";

    return 0;
}