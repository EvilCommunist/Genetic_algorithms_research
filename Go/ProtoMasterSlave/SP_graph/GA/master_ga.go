package ga

import (
	"math/rand/v2"
	"slices"
)

type MasterGA struct {
	populationSize int
	pMutation      float32
	pCrossover     float32
	maxIterations  int
	population     []Unit
	numWorkers     int

	distances *Matrix
	startNode int
	endNode   int
}

func NewMasterGA(popSize int, mutation, crossover float32, maxIter int,
	distances *Matrix, start, end int, numWorkers int) *MasterGA {

	return &MasterGA{
		populationSize: popSize,
		pMutation:      mutation,
		pCrossover:     crossover,
		maxIterations:  maxIter,
		population:     make([]Unit, 0, popSize),
		numWorkers:     numWorkers,
		distances:      distances,
		startNode:      start,
		endNode:        end,
	}
}

func (m *MasterGA) InitializePopulation() {
	for len(m.population) < m.populationSize {
		gen := rand.New(rand.NewPCG(rand.Uint64(), rand.Uint64()))
		path := m.generateRandomPath(gen)
		if len(path) > 1 && path[len(path)-1] == m.endNode {
			m.population = append(m.population, NewUnit(path, m.distances))
		}
	}
}

func (m *MasterGA) generateRandomPath(gen *rand.Rand) []int {
	path := []int{m.startNode}
	visited := make([]bool, m.distances.Rows())
	visited[m.startNode] = true
	current := m.startNode
	steps := 0
	maxSteps := m.distances.Rows() * 10

	for current != m.endNode && steps < maxSteps {
		var neighbors []int
		for n := 0; n < m.distances.Rows(); n++ {
			if m.distances.Distance(current, n) != 0 && !visited[n] {
				neighbors = append(neighbors, n)
			}
		}
		if len(neighbors) > 0 {
			next := neighbors[gen.IntN(len(neighbors))]
			path = append(path, next)
			visited[next] = true
			current = next
		} else {
			if len(path) <= 1 {
				break
			}
			visited[path[len(path)-1]] = false
			path = path[:len(path)-1]
			current = path[len(path)-1]
		}
		steps++
	}
	return path
}

func (m *MasterGA) findBest(sample []Unit) Unit {
	best := sample[0]
	for i := 1; i < len(sample); i++ {
		if sample[i].Fitness() < best.Fitness() {
			best = sample[i]
		}
	}
	return best
}

func (m *MasterGA) Iteration() {
	selectionTasks := make([]func() Unit, m.populationSize)
	for i := 0; i < m.populationSize; i++ {
		selectionTasks[i] = func() Unit {
			gen := rand.New(rand.NewPCG(rand.Uint64(), rand.Uint64()))

			contestants := make([]Unit, 3)
			for k := 0; k < 3; k++ {
				idx := gen.IntN(len(m.population))
				contestants[k] = m.population[idx]
			}
			return m.findBest(contestants)
		}
	}

	selected := ProcessParallel(selectionTasks, m.numWorkers)

	numPairs := len(selected) / 2
	offspringTasks := make([]func() Unit, numPairs*2)

	for i := 0; i < numPairs; i++ {
		idx1 := i * 2
		idx2 := i*2 + 1

		offspringTasks[idx1] = func() Unit {
			gen := rand.New(rand.NewPCG(rand.Uint64(), rand.Uint64()))
			child := selected[idx1].MakeChild(selected[idx2], gen, m.distances)
			if gen.Float32() < m.pMutation {
				child.Mutate(gen, m.distances)
			}
			return child
		}

		offspringTasks[idx2] = func() Unit {
			gen := rand.New(rand.NewPCG(rand.Uint64(), rand.Uint64()))
			child := selected[idx2].MakeChild(selected[idx1], gen, m.distances)
			if gen.Float32() < m.pMutation {
				child.Mutate(gen, m.distances)
			}
			return child
		}
	}

	if len(selected)%2 != 0 {
		lastIdx := len(selected) - 1
		offspringTasks = append(offspringTasks, func() Unit {
			gen := rand.New(rand.NewPCG(rand.Uint64(), rand.Uint64()))
			child := NewUnit(selected[lastIdx].Route, m.distances)
			if gen.Float32() < m.pMutation {
				child.Mutate(gen, m.distances)
			}
			return child
		})
	}

	offspring := ProcessParallel(offspringTasks, m.numWorkers)

	combined := make([]Unit, 0, len(m.population)+len(offspring))
	combined = append(combined, m.population...)
	combined = append(combined, offspring...)

	slices.SortFunc(combined, func(a, b Unit) int {
		if a.Fitness() < b.Fitness() {
			return -1
		}
		if a.Fitness() > b.Fitness() {
			return 1
		}
		return 0
	})

	m.population = combined[:m.populationSize]
}

func (m *MasterGA) Run() Unit {
	m.InitializePopulation()
	for i := 0; i < m.maxIterations; i++ {
		m.Iteration()
	}
	return m.findBest(m.population)
}
