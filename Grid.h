#pragma once
#include <vector>  
#include <stdexcept> 
#include <functional> 

template <typename T>
class Grid {
public:

    Grid(int rows, int cols, T initial_value = T{})
        : rows_(rows), cols_(cols),
          data_(rows * cols, initial_value) 
    {
        if (rows <= 0 || cols <= 0)
            throw std::invalid_argument("Grid dimensions must be positive");
    }

    
    T& operator()(int row, int col) {
        bounds_check(row, col);
        return data_[row * cols_ + col];
    }

    const T& operator()(int row, int col) const {
        bounds_check(row, col);
        return data_[row * cols_ + col];
    }

    int rows() const { return rows_; }
    int cols() const { return cols_; }

    void fill(T value) {
        for (T& cell : data_) cell = value;
    }


    void apply(std::function<T(int, int, T)> func) {
        for (int r = 0; r < rows_; ++r)
            for (int c = 0; c < cols_; ++c)
                data_[r * cols_ + c] = func(r, c, data_[r * cols_ + c]);
    }

    void swap(Grid<T>& other) {
        std::swap(rows_, other.rows_);
        std::swap(cols_, other.cols_);
        std::swap(data_, other.data_);
    }

    const T* data() const { return data_.data(); }

    T min_value() const { T m = data_[0]; for (const T& v : data_) if (v < m) m = v; return m; }
    T max_value() const { T m = data_[0]; for (const T& v : data_) if (v > m) m = v; return m; }

private:
    int rows_, cols_;
    std::vector<T> data_;   // flat storage — cache-friendly

    void bounds_check(int r, int c) const {
        if (r < 0 || r >= rows_ || c < 0 || c >= cols_)
            throw std::out_of_range("Grid index out of range");
    }
};
