#ifndef VECTOR_MATRIX
#define VECTOR_MATRIX
#include <iostream>
#include <cmath>
#include <ranges>

template<typename T>
class List {
    T *contents;
    unsigned mem_size;
    unsigned head;

    void autoExtend() {
        if (head == mem_size) {
            const unsigned new_mem_size = mem_size > 0 ? mem_size * 2 : 1;
            reserve(new_mem_size);
        }
    }

public:
    List() : contents(nullptr), mem_size(0), head(0) {
    }

    ~List() {
        delete[] contents;
    }

    T *begin() {
        return contents;
    }

    T *end() {
        return contents + head;
    }

    void reserve(const unsigned new_mem_size) {
        if (new_mem_size == mem_size) return;

        T *new_contents = new T[new_mem_size]{};
        for (int i = 0; i < mem_size; i++) new_contents[i] = contents[i];

        delete[] contents;
        contents = new_contents;
        mem_size = new_mem_size;
    }

    void resize(const unsigned new_size) {
        reserve(new_size);
        head = new_size;
    }

    void append(T &&item) {
        autoExtend();
        contents[head++] = std::move(item);
    }

    void append(const T &item) {
        autoExtend();
        contents[head++] = item;
    }
};

template<typename T, typename... Args>
concept ArgsType = (std::same_as<Args, T> and ...);

template<typename T, int n>
class Array {
    T contents[n];

public:
    Array() : contents{} {
    }

    template<typename... Args>
        requires ArgsType<T, Args...>
    Array(Args... args) : contents{args...} {
    }

    Array(const T contents[n]) {
        for (int i = 0; i < n; i++) this->contents[i] = contents[i];
    }

    template<typename T2, int n2>
    Array(const Array<T2, n2> &other) {
        for (int i = 0; i < std::min(n, n2); i++) contents[i] = other.contents[i];
    }

    template<typename T2, int n2>
    Array(Array<T2, n2> &&other) {
        contents = other.contents;
        other.contents = nullptr;
    }

    [[nodiscard]] T *begin() {
        return contents;
    }

    [[nodiscard]] T *end() {
        return &contents[n];
    }

    [[nodiscard]] const T *begin() const {
        return contents;
    }

    [[nodiscard]] const T *end() const {
        return &contents[n];
    }

    const T &operator[](const int i) const {
        return contents[i];
    }

    T &operator[](const int i) {
        return contents[i];
    }

    // Array &operator=(const Array &other) {
        // if (this != &other)
            // for (int i = 0; i < n; i++) contents[i] = other.contents[i];
        // return *this;
    // }

    // Swap ownership of array pointers
    // Array &operator=(Array &&other) noexcept {
        // contents = other.contents;
        // return *this;
    // }

    Array &operator+=(const Array &other) {
        for (int i = 0; i < n; i++) contents[i] += other.contents[i];
        return *this;
    }

    Array operator+(const Array &other) const {
        Array result = *this;
        result += other;
        return result;
    }

    Array &operator-=(const Array &other) {
        for (int i = 0; i < n; i++) contents[i] -= other.contents[i];
        return *this;
    }

    Array operator-(const Array &other) const {
        Array result = *this;
        result -= other;
        return result;
    }

    T operator*(const Array &other) const {
        T result{};
        for (int i = 0; i < n; i++) result += (*this)[i] * other[i];
        return result;
    }

    Array &operator*=(const T mult) {
        for (T &d: contents) d *= mult;
        return *this;
    }

    Array operator*(const T mult) const {
        Array result = *this;
        result *= mult;
        return result;
    }

    bool operator==(const Array &other) const {
        for (int i = 0; i < n; i++)
            if ((*this)[i] != other[i]) return false;
        return true;
    }

    [[nodiscard]] T mag2() const {
        T result{};
        for (const T d: contents) result += d * d;
        return result;
    }

    [[nodiscard]] T mag() const {
        return std::sqrt(mag2());
    }

    [[nodiscard]] Array normalize() const {
        const T mag = mag();
        if (mag == 0.0) return *this;
        return *this * (1.0 / mag);
    }

    Array lerp(const Array &other, const double progress) const {
        return *this + (other - *this) * progress;
    }
};

template<typename T, int n>
std::ostream &operator<<(std::ostream &os, const Array<T, n> &vec) {
    os << '[';
    for (const T &val: vec | std::ranges::views::take(n - 1)) {
        os << val << ", ";
    }
    os << vec[n - 1] << ']';
    return os;
}

template<int rows, int cols>
class Matrix {
    Array<Array<double, cols>, rows> contents;

public:
    Matrix() : contents{} {
    }

    Matrix(const Array<Array<double, cols>, rows> &contents) : contents{contents} {
    }

    Matrix(const Matrix &other) = default;

    Matrix(Matrix &&other) = default;

    [[nodiscard]] const Array<double, cols> *begin() const {
        return contents;
    }

    [[nodiscard]] const Array<double, cols> *end() const {
        return &contents[rows - 1];
    }

    Array<double, rows> operator*(const Array<double, cols> &other) const {
        Array<double, rows> result;
        for (int r = 0; r < rows; r++) result[r] = contents[r] * other;
        return result;
    }

    Array<double, cols> &operator[](const int row) {
        return contents[row];
    }

    const Array<double, cols> &operator[](const int row) const {
        return contents[row];
    }

    template<int cols2>
    Matrix<rows, cols2> operator*(const Matrix<cols, cols2> &other) {
        Matrix<rows, cols2> new_mat;
        for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols2; c++)
                for (int i = 0; i < cols; i++) new_mat[r][c] += (*this)[r][i] * other[i][c];
        return new_mat;
    }

    void setIdentity() {
        if (rows != cols) return;
        for (int i = 0; i < rows; i++) (*this)[i][i] = 1.0;
    }
};

template<int rows, int cols>
std::ostream &operator<<(std::ostream &os, const Matrix<rows, cols> mat) {
    for (int r = 0; r < rows; r++) {
        os << '[';
        for (int c = 0; c < cols; c++) {
            os << mat[r][c];
            if (c != cols - 1) os << ", ";
        }
        os << "]\n";
    }
    return os;
}


#endif
