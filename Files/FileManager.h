#pragma once
#include <fstream>
#include <string>
#include <stdexcept>
#include <limits>
#include <type_traits>
#include "SparseVector.h"

namespace my_labs {

template <typename T>
struct FileManager {

    static SparseVector<T> load(const std::string& path) {
        std::ifstream file(path);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot open file");
        }

        int size;

        if (!(file >> size)) {
            throw std::runtime_error("Invalid size");
        }

        SparseVector<T> vector(size);

        for (int i = 0; i < size; i++) {
            T value;

            if (!(file >> value)) {
                throw std::runtime_error("Invalid data");
            }

            if (value != 0) {
                vector.set(i, value);
            }
        }

        return vector;
    }

    static SparseVector<T> loadSparse(const std::string& path) {
        std::ifstream file(path);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot open file");
        }

        int size;

        if (!(file >> size)) {
            throw std::runtime_error("Invalid size");
        }

        SparseVector<T> vector(size);

        int index;
        T value;

        while (file >> std::ws && !file.eof()) {
            if (!(file >> index >> value)) {
                throw std::runtime_error("Invalid data");
            }

            vector.set(index, value);
        }

        return vector;
    }

    static void save(const SparseVector<T>& vector,
                     const std::string& path) {
        std::ofstream file(path);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot open file");
        }

        // Сохраняем полную точность вещественных компонентов.
        if constexpr (std::is_floating_point_v<T>) {
            file.precision(std::numeric_limits<T>::max_digits10);
        }

        file << vector.getSize() << '\n';

        vector.for_each([&file](const Entry<T>& entry) {
            file << entry.index << " "
                 << entry.value << '\n';
        });

        if (!file) {
            throw std::runtime_error("Write error");
        }
    }
};

}