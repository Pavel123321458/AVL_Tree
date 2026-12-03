
#pragma once
#include <chrono>
#include <random>
#include <fstream>
#include <stdexcept>
#include <limits>
#include "SparseVector.h"
#include "SortedSequence.h"
#include "avl_tree.hpp"

namespace my_labs {

inline void compare(
    const DynamicArray<Entry<int>>& input,
    const char* order,
    std::ostream& out)
{
    Avl_tree<Entry<int>> tree;
    SortedSequence<Entry<int>> array;

    // Построение дерева
    auto t1 = std::chrono::steady_clock::now();

    for (int i = 0; i < input.GetSize(); i++) {
        tree.insert(input.Get(i));
    }

    auto t2 = std::chrono::steady_clock::now();

    // Построение массива
    for (int i = 0; i < input.GetSize(); i++) {
        array.Add(input.Get(i));
    }

    auto t3 = std::chrono::steady_clock::now();

    // Поиск в дереве
    int treeFound = 0;

    for (int i = 0; i < input.GetSize(); i++) {
        if (tree.find(input.Get(i)) != nullptr) {
            treeFound++;
        }
    }

    auto t4 = std::chrono::steady_clock::now();

    // Поиск в массиве
    int arrayFound = 0;

    for (int i = 0; i < input.GetSize(); i++) {
        if (array.IndexOf(input.Get(i)) != -1) {
            arrayFound++;
        }
    }

    auto t5 = std::chrono::steady_clock::now();

    if (treeFound != input.GetSize() ||
        arrayFound != input.GetSize()) {
        throw std::runtime_error("Search error");
    }

    double treeBuild =
        std::chrono::duration<double, std::milli>(t2 - t1).count();

    double arrayBuild =
        std::chrono::duration<double, std::milli>(t3 - t2).count();

    double treeSearch =
        std::chrono::duration<double, std::milli>(t4 - t3).count();

    double arraySearch =
        std::chrono::duration<double, std::milli>(t5 - t4).count();

    out << input.GetSize() << ","
        << order << ","
        << treeBuild << ","
        << arrayBuild << ","
        << treeSearch << ","
        << arraySearch << "\n";
}

inline void swapElements(
    DynamicArray<Entry<int>>& data, int i, int j)
{
    Entry<int> temp = data.Get(i);
    data.Set(i, data.Get(j));
    data.Set(j, temp);
}

inline void runBenchmark(int size, std::ostream& out) {
    if (size <= 0 ||
        size > std::numeric_limits<int>::max() / 10) {
        throw std::invalid_argument("Invalid size");
    }

    DynamicArray<Entry<int>> input(size);

    // Возрастающая последовательность
    for (int i = 0; i < size; i++) {
        input.Set(i, {i * 10, i + 1});
    }

    compare(input, "Ascending", out);

    // Убывающая последовательность
    for (int i = 0; i < size / 2; i++) {
        swapElements(input, i, size - 1 - i);
    }

    compare(input, "Descending", out);

    // Случайная последовательность
    std::mt19937 generator(42);

    for (int i = size - 1; i > 0; i--) {
        std::uniform_int_distribution<int> distribution(0, i);
        int j = distribution(generator);

        swapElements(input, i, j);
    }

    compare(input, "Random", out);
}

inline void saveBenchmark(
    const std::string& path,
    const DynamicArray<int>& sizes)
{
    std::ofstream file(path);

    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file");
    }

    file << "Size,Order,TreeBuild,ArrayBuild,"
         << "TreeSearch,ArraySearch\n";

    for (int i = 0; i < sizes.GetSize(); i++) {
        runBenchmark(sizes.Get(i), file);
    }

    file.close();

    if (!file) {
        throw std::runtime_error("Write error");
    }
}

}
