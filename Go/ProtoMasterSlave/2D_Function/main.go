package main

import (
	ga "ext_function_2d/GA"
	"fmt"
	"os"
	"strconv"
	"time"
)

func main() {
	// Значения по умолчанию (как в C++ версии)
	slaves := 4
	pop := 100
	mutation := float32(0.3)
	crossover := float32(0.7)
	maxIter := 150
	borderMin := float32(-20.0)
	borderMax := float32(20.0)

	if len(os.Args) == 8 {
		var err error

		slaves, err = strconv.Atoi(os.Args[1])
		if err != nil {
			panic("Ошибка: slaves должно быть целым числом")
		}

		pop, err = strconv.Atoi(os.Args[2])
		if err != nil {
			panic("Ошибка: pop должно быть целым числом")
		}

		m, err := strconv.ParseFloat(os.Args[3], 32)
		if err != nil {
			panic("Ошибка: mutation должно быть числом")
		}
		mutation = float32(m)

		c, err := strconv.ParseFloat(os.Args[4], 32)
		if err != nil {
			panic("Ошибка: crossover должно быть числом")
		}
		crossover = float32(c)

		maxIter, err = strconv.Atoi(os.Args[5])
		if err != nil {
			panic("Ошибка: max_iter должно быть целым числом")
		}

		bMin, err := strconv.ParseFloat(os.Args[6], 32)
		if err != nil {
			panic("Ошибка: border_min должно быть числом")
		}
		borderMin = float32(bMin)

		bMax, err := strconv.ParseFloat(os.Args[7], 32)
		if err != nil {
			panic("Ошибка: border_max должно быть числом")
		}
		borderMax = float32(bMax)

	} else if len(os.Args) != 1 {
		fmt.Printf("Использование: %s [islands] [island_pop] [mutation] [crossover] [migration_gen] [max_iter] [border_min] [border_max]\n", os.Args[0])
		os.Exit(1)
	}

	geneticAlg := ga.NewMasterGA(
		pop,
		mutation,
		crossover,
		maxIter,
		borderMin,
		borderMax,
		slaves,
	)

	start := time.Now()
	result := geneticAlg.Run()
	elapsed := time.Since(start).Seconds()

	fmt.Printf("[{\"time\": %f}, {\"res\": %f}]\n", elapsed, result.Point())
}
