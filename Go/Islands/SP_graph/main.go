package main

import (
	"fmt"
	"go_graph/ga"
	"os"
	"time"
)

func main() {
	filename := "graph.json"
	start, end := 0, 7
	islands, popSize := 4, 100
	mutation, crossover := float32(0.3), float32(0.7)
	migrationGen, maxIter := 20, 150

	args := os.Args[1:]
	for i := 0; i < len(args); i += 2 {
		if i+1 >= len(args) {
			fmt.Println("Не хватает значения для", args[i])
			return
		}
		switch args[i] {
		case "-f":
			filename = args[i+1]
		case "-s":
			fmt.Sscanf(args[i+1], "%d", &start)
		case "-e":
			fmt.Sscanf(args[i+1], "%d", &end)
		case "-i":
			fmt.Sscanf(args[i+1], "%d", &islands)
		case "-p":
			fmt.Sscanf(args[i+1], "%d", &popSize)
		case "-m":
			fmt.Sscanf(args[i+1], "%f", &mutation)
		case "-c":
			fmt.Sscanf(args[i+1], "%f", &crossover)
		case "-g":
			fmt.Sscanf(args[i+1], "%d", &migrationGen)
		case "-t":
			fmt.Sscanf(args[i+1], "%d", &maxIter)
		default:
			fmt.Println("Неизвестный аргумент:", args[i])
			return
		}
	}

	fmt.Printf("Загрузка графа из %s...\n", filename)
	matrix, err := ga.LoadFromJSON(filename)
	if err != nil {
		panic(err)
	}
	fmt.Printf("Граф успешно загружен. Размерность: %dx%d\n", matrix.Rows(), matrix.Cols())

	genAlg := ga.NewGA(islands, popSize, mutation, crossover,
		migrationGen, maxIter, matrix, start, end)

	startTime := time.Now()
	result := genAlg.Run()
	elapsed := time.Since(startTime)

	fmt.Println("\n======================================")
	fmt.Printf("Время выполнения: %.6f сек.\n", elapsed.Seconds())
	fmt.Printf("Вес найденного пути: %f\n", result.Fitness())
	fmt.Print("Путь: ")
	for _, node := range result.Route {
		fmt.Printf("%d ", node)
	}
	fmt.Println("\n======================================")
}
