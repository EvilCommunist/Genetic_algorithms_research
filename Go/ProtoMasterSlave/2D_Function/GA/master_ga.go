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

	leftBorder  float32
	rightBorder float32
}

func NewMasterGA(popSize int, mutation, crossover float32, maxIter int,
	leftBorder, rightBorder float32, numWorkers int) *MasterGA {

	return &MasterGA{
		populationSize: popSize,
		pMutation:      mutation,
		pCrossover:     crossover,
		maxIterations:  maxIter,
		population:     make([]Unit, 0, popSize),
		numWorkers:     numWorkers,
		leftBorder:     leftBorder,
		rightBorder:    rightBorder,
	}
}

func (m *MasterGA) InitializePopulation() {
	for len(m.population) < m.populationSize {
		val := m.leftBorder + rand.Float32()*(m.rightBorder-m.leftBorder)
		m.population = append(m.population, *InitUnit(val))
	}
}

func (m *MasterGA) checkAndFixBorders(unit *Unit) {
	if unit.Point() < m.leftBorder {
		*unit = *InitUnit(m.leftBorder)
	} else if unit.Point() > m.rightBorder {
		*unit = *InitUnit(m.rightBorder)
	}
}

func (m *MasterGA) findBest(sample []Unit) Unit {
	best := sample[0]
	for _, ind := range sample {
		if ind.Fitness() < best.Fitness() {
			best = ind
		}
	}
	return best
}

func (m *MasterGA) Iteration() {
	selectionTasks := make([]func() Unit, m.populationSize)
	for i := 0; i < m.populationSize; i++ {
		selectionTasks[i] = func() Unit {
			contestants := m.randomSample(3, m.population)
			return m.findBest(contestants)
		}
	}
	selected := ProcessParallel(selectionTasks, m.numWorkers)

	numPairs := len(selected) / 2
	offspringTasks := make([]func() Unit, 0, m.populationSize)

	for i := 0; i < numPairs; i++ {
		idx1 := i * 2
		idx2 := i*2 + 1

		offspringTasks = append(offspringTasks, func() Unit {
			var child Unit
			if rand.Float32() < m.pCrossover {
				child = selected[idx1].Crossover(selected[idx2])
			} else {
				child = selected[idx1]
			}
			if rand.Float32() < m.pMutation {
				child.Mutate()
			}
			m.checkAndFixBorders(&child)
			return child
		})

		offspringTasks = append(offspringTasks, func() Unit {
			var child Unit
			if rand.Float32() < m.pCrossover {
				child = selected[idx2].Crossover(selected[idx1])
			} else {
				child = selected[idx2]
			}
			if rand.Float32() < m.pMutation {
				child.Mutate()
			}
			m.checkAndFixBorders(&child)
			return child
		})
	}

	if len(selected)%2 != 0 {
		lastIdx := len(selected) - 1
		offspringTasks = append(offspringTasks, func() Unit {
			child := selected[lastIdx]
			if rand.Float32() < m.pMutation {
				child.Mutate()
			}
			m.checkAndFixBorders(&child)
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
		} else if a.Fitness() > b.Fitness() {
			return 1
		}
		return 0
	})

	m.population = combined[:m.populationSize]
}

func (m *MasterGA) randomSample(length int, islanders []Unit) []Unit {
	n := len(islanders)
	k := min(length, n)
	chosen := make([]Unit, k)
	used := make([]int, 0, k)
	for i := 0; i < k; i++ {
		var idx int
		for {
			idx = rand.IntN(n)
			found := false
			for _, u := range used {
				if u == idx {
					found = true
					break
				}
			}
			if !found {
				used = append(used, idx)
				break
			}
		}
		chosen[i] = islanders[idx]
	}
	return chosen
}

func (m *MasterGA) Run() Unit {
	m.InitializePopulation()
	for i := 0; i < m.maxIterations; i++ {
		m.Iteration()
	}
	return m.findBest(m.population)
}
