package ga

import (
	"context"
	"sync"

	"github.com/marusama/cyclicbarrier"
)

type GA struct {
	IslandsAmount        int
	IslandPopulationSize int
	PMutation            float32
	PCrossover           float32
	MigrationGenStep     int
	MaxIterPerIsland     int
	Distances            *Matrix
	StartNode, EndNode   int
}

func NewGA(islands, popSize int, mutation, crossover float32, migrationGen, maxIter int, distances *Matrix, start, end int) *GA {
	return &GA{
		IslandsAmount:        islands,
		IslandPopulationSize: popSize,
		PMutation:            mutation,
		PCrossover:           crossover,
		MigrationGenStep:     migrationGen,
		MaxIterPerIsland:     maxIter,
		Distances:            distances,
		StartNode:            start,
		EndNode:              end,
	}
}

func (g *GA) Run() Unit {
	islands := make([]*IslandGA, g.IslandsAmount)
	for i := 0; i < g.IslandsAmount; i++ {
		islands[i] = NewIslandGA(g.IslandPopulationSize, g.PMutation, g.PCrossover,
			g.Distances, g.StartNode, g.EndNode, g.MaxIterPerIsland)
		islands[i].InitializePopulation()
	}

	outboxes := make([][]Unit, g.IslandsAmount)
	var wg sync.WaitGroup
	wg.Add(g.IslandsAmount)

	barrier := cyclicbarrier.New(g.IslandsAmount)
	ctx := context.Background()

	for id := 0; id < g.IslandsAmount; id++ {
		go func(id int) {
			defer wg.Done()
			island := islands[id]
			prev := (id - 1 + g.IslandsAmount) % g.IslandsAmount

			for gen := 0; gen < g.MaxIterPerIsland; gen++ {
				island.Iteration()

				if gen > 0 && gen%g.MigrationGenStep == 0 {
					outboxes[id] = island.MigrateBest()

					if err := barrier.Await(ctx); err != nil {
						panic(err)
					}

					island.AcceptMigrants(outboxes[prev])

					if err := barrier.Await(ctx); err != nil {
						panic(err)
					}
				}
			}
		}(id)
	}
	wg.Wait()

	globalBest := islands[0].GetTotalBest()
	for i := 1; i < g.IslandsAmount; i++ {
		candidate := islands[i].GetTotalBest()
		if candidate.Fitness() < globalBest.Fitness() {
			globalBest = candidate
		}
	}
	return globalBest
}
