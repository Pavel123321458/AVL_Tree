#pragma once

#include <concepts>
#include "AVLDictionary.h"
#include <stdexcept>
#include <cmath>

namespace my_labs {

template <typename T>
struct Entry {
    int index;
    T value;

    bool operator<(const Entry<T>& other) const {
        return index < other.index;
    }

    bool operator>(const Entry<T>& other) const {
        return index > other.index;
    }

    bool operator==(const Entry<T>& other) const {
        return index == other.index;
    }
};

template <typename T>
concept Numeric = 
    (std::integral<T> || std::floating_point<T>)
    && !std::same_as<T, bool>;
template <Numeric T>
class SparseVector {    
private:
    int size;
    AVLDictionary<int, T> dictionary;

public:
    SparseVector(int size) : size(size) {
        if (size < 0)
            throw std::invalid_argument("Invalid size");
    }

    int getSize() const {
        return size;
    }

    int getNonZeroCount() const {
        return dictionary.GetCount();
    }

    T get(int index) const {
        if (index < 0 || index >= size)
            throw std::out_of_range("Invalid index");

        if (!dictionary.ContainsKey(index))
            return T{};

        return dictionary.Get(index);
    }

    void set(int index, T value) {
        if (index < 0 || index >= size)
            throw std::out_of_range("Invalid index");

        if (value == T{}) {
            if (dictionary.ContainsKey(index))
                dictionary.Remove(index);
        }
        else {
            dictionary.Add(index, value);
        }
    }

    template <typename Func>
    void for_each(Func action) const {
        dictionary.for_each([&](int index, const T& value) {
            action(Entry<T>{index, value});
        });
    }

    SparseVector<T> add(const SparseVector<T>& other) const {
        if (size != other.size)
            throw std::invalid_argument("Different dimensions");

        SparseVector<T> result(size);

        dictionary.for_each([&](int i, const T& value) {
            result.set(i, value);
        });

        other.dictionary.for_each([&](int i, const T& value) {
            result.set(i, result.get(i) + value);
        });

        return result;
    }

    SparseVector<T> subtract(const SparseVector<T>& other) const {
        if (size != other.size)
            throw std::invalid_argument("Different dimensions");

        SparseVector<T> result(size);

        dictionary.for_each([&](int i, const T& value) {
            result.set(i, value);
        });

        other.dictionary.for_each([&](int i, const T& value) {
            result.set(i, result.get(i) - value);
        });

        return result;
    }

    SparseVector<T> multiply(T scalar) const {
        SparseVector<T> result(size);

        dictionary.for_each([&](int i, const T& value) {
            result.set(i, value * scalar);
        });

        return result;
    }

    double dot(const SparseVector<T>& other) const {
        if (size != other.size)
            throw std::invalid_argument("Different dimensions");

        double result = 0;

        dictionary.for_each([&](int i, const T& value) {
            result += static_cast<double>(value) * other.get(i);
        });

        return result;
    }

    double norm() const {
        double result = 0;

        dictionary.for_each([&](int i, const T& value) {
            result = std::hypot(result, static_cast<double>(value));
        });

        return result;
    }

    SparseVector<double> normalize() const {
        double length = norm();

        if (length == 0)
            throw std::domain_error("Cannot normalize zero vector");

        SparseVector<double> result(size);

        dictionary.for_each([&](int i, const T& value) {
            result.set(i, static_cast<double>(value) / length);
        });

        return result;
    }
};

}