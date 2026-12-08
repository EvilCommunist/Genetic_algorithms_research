#pragma once

#include <vector>
#include <algorithm>

namespace Math {
template <typename T> class matrix {
private:
    std::vector<T> data;
    size_t max_i;
    size_t max_j;

    inline size_t recalculateIndex(size_t i, size_t j) const { return j + max_j * i; }

public:
    matrix(size_t height, size_t width) : 
    max_i(height), max_j(width), data(height * width, T{})
    {}

    T& operator()(size_t i, size_t j) { return data[recalculateIndex(i, j)]; }
    const T& operator()(size_t i, size_t j) const { return data[recalculateIndex(i, j)]; }

    size_t rows() const { return max_i; }
    size_t cols() const { return max_j; }

    void fill(const T& value) {
        std::fill(data.begin(), data.end(), value);
    }
};
} // namespace Math