package ga

import "sync"

func ProcessParallel[T any](tasks []func() T, numWorkers int) []T {
	if numWorkers > len(tasks) {
		numWorkers = len(tasks)
	}

	results := make([]T, len(tasks))
	taskChan := make(chan int, len(tasks))
	var wg sync.WaitGroup

	for w := 0; w < numWorkers; w++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			for idx := range taskChan {
				results[idx] = tasks[idx]()
			}
		}()
	}

	for i := range tasks {
		taskChan <- i
	}
	close(taskChan)

	wg.Wait()
	return results
}
