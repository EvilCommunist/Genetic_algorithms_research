package ga

import (
	"math"
	"math/rand/v2"
	"slices"
)

type Unit struct {
	Route   []int
	fitness float32
}

func NewUnit(route []int, distances *Matrix) Unit {
	u := Unit{Route: slices.Clone(route)}
	u.CalculateFitness(distances)
	return u
}

func (u *Unit) Fitness() float32 { return u.fitness }

func (u *Unit) CalculateFitness(distances *Matrix) {
	if len(u.Route) < 2 {
		u.fitness = float32(math.Inf(1))
		return
	}
	var total float64
	for i := 1; i < len(u.Route); i++ {
		w := distances.Distance(u.Route[i-1], u.Route[i])
		if w == 0 {
			u.fitness = float32(math.Inf(1))
			return
		}
		total += w
	}
	u.fitness = float32(total)
}

func (u Unit) MakeChild(another Unit, gen *rand.Rand, distances *Matrix) Unit {
	if len(u.Route) < 3 || len(another.Route) < 3 {
		return NewUnit(u.Route, distances)
	}

	var common []int
	for i := 1; i < len(u.Route)-1; i++ {
		node := u.Route[i]
		for j := 1; j < len(another.Route)-1; j++ {
			if another.Route[j] == node {
				common = append(common, node)
				break
			}
		}
	}
	if len(common) == 0 {
		return NewUnit(u.Route, distances)
	}

	chosen := common[gen.IntN(len(common))]
	slice1 := slices.Index(u.Route, chosen)
	slice2 := slices.Index(another.Route, chosen)

	raw := make([]int, 0, len(u.Route))
	raw = append(raw, u.Route[:slice1]...)
	raw = append(raw, another.Route[slice2:]...)

	child := NewUnit(raw, distances)
	child.checkAndRemoveLoop()
	child.CalculateFitness(distances)

	return child
}

func (u *Unit) Mutate(gen *rand.Rand, distances *Matrix) {
	if len(u.Route) < 3 {
		return
	}
	mutateIdx := 1 + gen.IntN(len(u.Route)-2)

	newRoute := make([]int, mutateIdx)
	copy(newRoute, u.Route[:mutateIdx])

	target := u.Route[len(u.Route)-1]
	current := newRoute[len(newRoute)-1]

	visited := make([]bool, distances.Rows())
	for _, n := range newRoute {
		visited[n] = true
	}

	steps := 0
	maxSteps := distances.Rows() * 10

	for current != target && steps < maxSteps {
		var neighbors []int
		for n := 0; n < distances.Rows(); n++ {
			if distances.Distance(current, n) != 0 && !visited[n] {
				neighbors = append(neighbors, n)
			}
		}
		if len(neighbors) > 0 {
			next := neighbors[gen.IntN(len(neighbors))]
			newRoute = append(newRoute, next)
			visited[next] = true
			current = next
		} else {
			if len(newRoute) <= mutateIdx {
				break
			}
			visited[newRoute[len(newRoute)-1]] = false
			newRoute = newRoute[:len(newRoute)-1]
			current = newRoute[len(newRoute)-1]
		}
		steps++
	}

	if current == target {
		u.Route = newRoute
		u.checkAndRemoveLoop()
		u.CalculateFitness(distances)
	}
}

func (u *Unit) checkAndRemoveLoop() {
	i := 0
	for i < len(u.Route) {
		it := slices.Index(u.Route[:i], u.Route[i])
		if it != -1 && it != i {
			copy(u.Route[it+1:], u.Route[i+1:])
			u.Route = u.Route[:len(u.Route)-(i-it)]
			i = it + 1
		} else {
			i++
		}
	}
}
