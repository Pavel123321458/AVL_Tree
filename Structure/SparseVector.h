#pragma once
#include "AVLDictionary.h"
#include <stdexcept>

namespace my_labs {

template <typename T>
struct Entry {
    int index;
    T value;

    bool operator<(const Entry& other) const {
        return index < other.index;
    }

    bool operator>(const Entry& other) const {
        return index > other.index;
    }

    bool operator==(const Entry& other) const {
        return index == other.index;
    }
};


template <typename T>
class SparseVector {
private:
    int size;
    AVLDictionary<int, T> dictionary;

public:
    SparseVector(int size) : size(size) {
        if (size < 0) {
            throw std::invalid_argument("Invalid size");
        }
    }

    T get(int index) const {
        if (index < 0 || index >= size) {
            throw std::out_of_range("Invalid index");
        }

        if (!dictionary.ContainsKey(index)) {
            return 0;
        }

        return dictionary.Get(index);
    }

    void set(int index, T value) {
        if (index < 0 || index >= size) {
            throw std::out_of_range("Invalid index");
        }

        if (value == 0) {
            if (dictionary.ContainsKey(index)) {
                dictionary.Remove(index);
            }
        } else {
            dictionary.Add(index, value);
        }
    }

    int getSize() const {
        return size;
    }

    int getNonZeroCount() const {
        return dictionary.GetCount();
    }

    template <typename Func>
    void for_each(Func action) const {
        dictionary.for_each(
            [&action](int index, const T& value) {
                action(Entry<T>{index, value});
            }
        );
    }
};

}
