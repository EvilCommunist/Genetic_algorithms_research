package ga

import (
	"encoding/json"
	"fmt"
	"os"
)

type Matrix struct {
	data []float64
	rows int
	cols int
}

func NewMatrix(rows, cols int) *Matrix {
	return &Matrix{
		data: make([]float64, rows*cols),
		rows: rows,
		cols: cols,
	}
}

func (m *Matrix) At(i, j int) float64 {
	return m.data[i*m.cols+j]
}

func (m *Matrix) Set(i, j int, val float64) {
	m.data[i*m.cols+j] = val
}

func (m *Matrix) Rows() int { return m.rows }
func (m *Matrix) Cols() int { return m.cols }

func LoadFromJSON(filename string) (*Matrix, error) {
	data, err := os.ReadFile(filename)
	if err != nil {
		return nil, err
	}
	var raw [][]float64
	if err := json.Unmarshal(data, &raw); err != nil {
		return nil, err
	}
	rows := len(raw)
	if rows == 0 {
		return nil, fmt.Errorf("empty matrix")
	}
	cols := len(raw[0])
	m := NewMatrix(rows, cols)
	for i := 0; i < rows; i++ {
		for j := 0; j < cols; j++ {
			m.Set(i, j, raw[i][j])
		}
	}
	return m, nil
}

func (m *Matrix) Distance(u, v int) float64 {
	return m.At(u, v)
}
