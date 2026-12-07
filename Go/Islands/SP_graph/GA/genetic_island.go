package ga

import (
	"math/rand/v2"
	"slices"
)

const migrantsPercentage = 0.2

type IslandGA struct {
	populationSize int
	pMutation      float32
	pCrossover     float32
	generator      *rand.Rand
	population     []Unit
	bestHistory    []Unit

	distances *Matrix
	startNode int
	endNode   int
	maxIter   int
}

func NewIslandGA(popSize int, mutation, crossover float32, distances *Matrix, start, end, iterations int) *IslandGA {
	return &IslandGA{
		populationSize: popSize,
		pMutation:      mutation,
		pCrossover:     crossover,
		generator:      rand.New(rand.NewPCG(uint64(rand.Int64()), uint64(rand.Int64()))),
		distances:      distances,
		startNode:      start,
		endNode:        end,
		maxIter:        iterations,
	}
}

func (iga *IslandGA) GenerateRandomPath() []int {
	path := []int{iga.startNode}
	visited := map[int]bool{iga.startNode: true}
	current := iga.startNode
	steps := 0
	maxSteps := iga.distances.Rows() * 10

	for current != iga.endNode && steps < maxSteps {
		var neighbors []int
		for n := 0; n < iga.distances.Rows(); n++ {
			if iga.distances.Distance(current, n) != 0 && !visited[n] {
				neighbors = append(neighbors, n)
			}
		}
		if len(neighbors) > 0 {
			next := neighbors[iga.generator.IntN(len(neighbors))]
			path = append(path, next)
			visited[next] = true
			current = next
		} else {
			if len(path) <= 1 {
				break
			}
			delete(visited, path[len(path)-1])
			path = path[:len(path)-1]
			current = path[len(path)-1]
		}
		steps++
	}
	return path
}

func (iga *IslandGA) InitializePopulation() {
	iga.population = make([]Unit, 0, iga.populationSize)
	for len(iga.population) < iga.populationSize {
		path := iga.GenerateRandomPath()
		if len(path) > 1 && path[len(path)-1] == iga.endNode {
			iga.population = append(iga.population, NewUnit(path, iga.distances))
		}
	}

	iga.bestHistory = append(iga.bestHistory, iga.findBest(iga.population))
}

func (iga *IslandGA) findBest(sample []Unit) Unit {
	if len(sample) == 0 {
		return NewUnit([]int{}, iga.distances)
	}
	best := sample[0]
	for i := 1; i < len(sample); i++ {
		if sample[i].Fitness() < best.Fitness() {
			best = sample[i]
		}
	}
	return best
}

func (iga *IslandGA) randomChoose() []Unit {
	k := min(3, len(iga.population))
	chosen := make([]Unit, 0, k)
	used := make(map[int]bool)

	for len(chosen) < k {
		idx := iga.generator.IntN(len(iga.population))
		if !used[idx] {
			used[idx] = true
			chosen = append(chosen, iga.population[idx])
		}
	}
	return chosen
}

func (iga *IslandGA) tournament() []Unit {
	selected := make([]Unit, 0, len(iga.population))
	for range iga.population {
		contestants := iga.randomChoose()
		selected = append(selected, iga.findBest(contestants))
	}
	return selected
}

func (iga *IslandGA) Iteration() {
	selected := iga.tournament()
	offspring := make([]Unit, 0, iga.populationSize)

	for i := 0; i+1 < len(selected); i += 2 {
		var child1, child2 Unit
		if iga.generator.Float32() < iga.pCrossover {
			child1 = selected[i].MakeChild(selected[i+1], iga.generator, iga.distances)
			child2 = selected[i+1].MakeChild(selected[i], iga.generator, iga.distances)
		} else {
			child1 = NewUnit(selected[i].Route, iga.distances)
			child2 = NewUnit(selected[i+1].Route, iga.distances)
		}

		if iga.generator.Float32() < iga.pMutation {
			child1.Mutate(iga.generator, iga.distances)
		}
		if iga.generator.Float32() < iga.pMutation {
			child2.Mutate(iga.generator, iga.distances)
		}
		offspring = append(offspring, child1, child2)
	}

	if len(selected)%2 != 0 {
		last := NewUnit(selected[len(selected)-1].Route, iga.distances)
		if iga.generator.Float32() < iga.pMutation {
			last.Mutate(iga.generator, iga.distances)
		}
		offspring = append(offspring, last)
	}

	combined := make([]Unit, 0, iga.populationSize*2)
	combined = append(combined, iga.population...)
	combined = append(combined, offspring...)

	slices.SortFunc(combined, func(a, b Unit) int {
		if a.Fitness() < b.Fitness() {
			return -1
		} else if a.Fitness() > b.Fitness() {
			return 1
		}
		return 0
	})

	iga.population = combined[:iga.populationSize]
	iga.bestHistory = append(iga.bestHistory, iga.population[0])
}

func (iga *IslandGA) MigrateBest() []Unit {
	count := int(float64(iga.populationSize) * migrantsPercentage)
	migrants := make([]Unit, count)
	copy(migrants, iga.population[:count])
	return migrants
}

func (iga *IslandGA) AcceptMigrants(migrants []Unit) {
	start := len(iga.population) - len(migrants)
	copy(iga.population[start:], migrants)
}

func (iga *IslandGA) GetTotalBest() Unit {
	return iga.findBest(iga.bestHistory)
}
