
#include <gtest/gtest.h>
#include <fstream>
#include <sstream>
#include <cstdio>
#include "AVLDictionary.h"
#include "SparseVector.h"
#include "SortedSequence.h"
#include "FileManager.h"
#include "Benchmark.h"

using namespace my_labs;

// ===== AVL =====

TEST(AVL, FindEntry) {
    Avl_tree<Entry<int>> tree;

    tree.insert({5, 100});
    tree.insert({8, 200});

    const Entry<int>* result = tree.find({5, 0});

    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->value, 100);
    EXPECT_EQ(tree.find({3, 0}), nullptr);
}

// ===== SparseVector =====

TEST(SparseVector, Empty) {
    SparseVector<int> v(100);

    EXPECT_EQ(v.getSize(), 100);
    EXPECT_EQ(v.getNonZeroCount(), 0);
    EXPECT_EQ(v.get(50), 0);
}

TEST(SparseVector, SetAndGet) {
    SparseVector<int> v(100);

    v.set(10, 50);
    v.set(90, -20);

    EXPECT_EQ(v.get(10), 50);
    EXPECT_EQ(v.get(90), -20);
    EXPECT_EQ(v.get(30), 0);
    EXPECT_EQ(v.getNonZeroCount(), 2);
}

TEST(SparseVector, Update) {
    SparseVector<int> v(100);

    v.set(10, 50);
    v.set(10, 70);

    EXPECT_EQ(v.get(10), 70);
    EXPECT_EQ(v.getNonZeroCount(), 1);
}

TEST(SparseVector, RemoveZero) {
    SparseVector<int> v(100);

    v.set(10, 50);
    v.set(10, 0);

    EXPECT_EQ(v.get(10), 0);
    EXPECT_EQ(v.getNonZeroCount(), 0);
}

TEST(SparseVector, InvalidIndex) {
    SparseVector<int> v(10);

    EXPECT_THROW(v.get(-1), std::out_of_range);
    EXPECT_THROW(v.get(10), std::out_of_range);
    EXPECT_THROW(v.set(-1, 5), std::out_of_range);
    EXPECT_THROW(v.set(10, 5), std::out_of_range);
}

TEST(SparseVector, InvalidSize) {
    EXPECT_THROW(SparseVector<int>(-1),
                 std::invalid_argument);
}

// ===== SortedSequence =====

TEST(SortedSequence, Add) {
    SortedSequence<int> seq;

    seq.Add(30);
    seq.Add(10);
    seq.Add(20);

    EXPECT_EQ(seq.GetLength(), 3);
    EXPECT_EQ(seq.Get(0), 10);
    EXPECT_EQ(seq.Get(1), 20);
    EXPECT_EQ(seq.Get(2), 30);
}

TEST(SortedSequence, BinarySearch) {
    SortedSequence<int> seq;

    seq.Add(10);
    seq.Add(20);
    seq.Add(30);

    EXPECT_EQ(seq.IndexOf(10), 0);
    EXPECT_EQ(seq.IndexOf(20), 1);
    EXPECT_EQ(seq.IndexOf(30), 2);
    EXPECT_EQ(seq.IndexOf(40), -1);
}

TEST(SortedSequence, Remove) {
    SortedSequence<int> seq;

    seq.Add(10);
    seq.Add(20);
    seq.Add(30);

    EXPECT_TRUE(seq.Remove(20));
    EXPECT_FALSE(seq.Remove(50));

    EXPECT_EQ(seq.GetLength(), 2);
    EXPECT_EQ(seq.Get(1), 30);
}

TEST(SortedSequence, Empty) {
    SortedSequence<int> seq;

    EXPECT_TRUE(seq.IsEmpty());
    EXPECT_EQ(seq.IndexOf(10), -1);
    EXPECT_FALSE(seq.Remove(10));

    EXPECT_THROW(seq.Get(0), std::out_of_range);
}

TEST(SortedSequence, Subsequence) {
    SortedSequence<int> seq;

    for (int i = 1; i <= 5; i++) {
        seq.Add(i * 10);
    }

    auto sub = seq.GetSubsequence(1, 3);

    EXPECT_EQ(sub.GetLength(), 3);
    EXPECT_EQ(sub.GetFirst(), 20);
    EXPECT_EQ(sub.GetLast(), 40);

    EXPECT_THROW(seq.GetSubsequence(3, 1),
                 std::out_of_range);
}

// ===== FileManager =====

TEST(FileManager, Load) {
    {
        std::ofstream file("lab2_test_input.txt");
        file << "5\n0 10 0 20 0\n";
    }

    auto v = FileManager<int>::load("lab2_test_input.txt");

    EXPECT_EQ(v.getSize(), 5);
    EXPECT_EQ(v.getNonZeroCount(), 2);
    EXPECT_EQ(v.get(1), 10);
    EXPECT_EQ(v.get(3), 20);
    EXPECT_EQ(v.get(2), 0);

    std::remove("lab2_test_input.txt");
}

TEST(FileManager, SaveAndLoadSparse) {
    SparseVector<int> v(100);

    v.set(10, 50);
    v.set(70, 90);

    FileManager<int>::save(v, "lab2_test_sparse.txt");

    auto loaded =
        FileManager<int>::loadSparse("lab2_test_sparse.txt");

    EXPECT_EQ(loaded.getSize(), 100);
    EXPECT_EQ(loaded.getNonZeroCount(), 2);
    EXPECT_EQ(loaded.get(10), 50);
    EXPECT_EQ(loaded.get(70), 90);
    EXPECT_EQ(loaded.get(0), 0);

    std::remove("lab2_test_sparse.txt");
}

TEST(FileManager, InvalidData) {
    {
        std::ofstream file("lab2_test_invalid.txt");
        file << "5\n0 10 hello\n";
    }

    EXPECT_THROW(
        FileManager<int>::load("lab2_test_invalid.txt"),
        std::runtime_error
    );

    std::remove("lab2_test_invalid.txt");
}

// ===== Benchmark =====

TEST(Benchmark, Run) {
    std::ostringstream out;

    EXPECT_NO_THROW(runBenchmark(100, out));

    EXPECT_NE(out.str().find("Ascending"), std::string::npos);
    EXPECT_NE(out.str().find("Descending"), std::string::npos);
    EXPECT_NE(out.str().find("Random"), std::string::npos);
}

TEST(DictionaryTest, Empty) {
    my_labs::AVLDictionary<int, int> dict;

    EXPECT_EQ(dict.GetCount(), 0);
    EXPECT_FALSE(dict.ContainsKey(5));
}

TEST(DictionaryTest, AddAndGet) {
    my_labs::AVLDictionary<int, int> dict;

    dict.Add(5, 100);
    dict.Add(2, 200);
    dict.Add(8, 300);

    EXPECT_EQ(dict.Get(5), 100);
    EXPECT_EQ(dict.Get(2), 200);
    EXPECT_EQ(dict.Get(8), 300);
    EXPECT_EQ(dict.GetCount(), 3);
}

TEST(DictionaryTest, ContainsKey) {
    my_labs::AVLDictionary<int, int> dict;

    dict.Add(5, 100);

    EXPECT_TRUE(dict.ContainsKey(5));
    EXPECT_FALSE(dict.ContainsKey(10));
}

TEST(DictionaryTest, Update) {
    my_labs::AVLDictionary<int, int> dict;

    dict.Add(5, 100);
    dict.Add(5, 200);

    EXPECT_EQ(dict.Get(5), 200);
    EXPECT_EQ(dict.GetCount(), 1);
}

TEST(DictionaryTest, Remove) {
    my_labs::AVLDictionary<int, int> dict;

    dict.Add(5, 100);
    dict.Add(2, 200);
    dict.Add(8, 300);

    dict.Remove(5);

    EXPECT_FALSE(dict.ContainsKey(5));
    EXPECT_EQ(dict.GetCount(), 2);
    EXPECT_EQ(dict.Get(2), 200);
    EXPECT_EQ(dict.Get(8), 300);
}

TEST(DictionaryTest, InvalidKey) {
    my_labs::AVLDictionary<int, int> dict;

    EXPECT_THROW(dict.Get(5), std::out_of_range);
    EXPECT_THROW(dict.Remove(5), std::out_of_range);
}

TEST(DictionaryTest, LargeData) {
    my_labs::AVLDictionary<int, int> dict;

    for (int i = 0; i < 1000; i++) {
        dict.Add(i, i * 10);
    }

    EXPECT_EQ(dict.GetCount(), 1000);
    EXPECT_GE(dict.GetCapacity(), dict.GetCount());

    for (int i = 0; i < 1000; i++) {
        EXPECT_EQ(dict.Get(i), i * 10);
    }

    for (int i = 0; i < 1000; i++) {
        dict.Remove(i);
    }

    EXPECT_EQ(dict.GetCount(), 0);
}

using namespace my_labs;

TEST(SparseVectorMath, Addition) {
    SparseVector<int> a(5);
    SparseVector<int> b(5);

    a.set(0, 3);
    a.set(2, 4);
    b.set(0, 2);
    b.set(2, -4);

    auto result = a.add(b);

    EXPECT_EQ(result.get(0), 5);
    EXPECT_EQ(result.get(2), 0);
    EXPECT_EQ(result.getNonZeroCount(), 1);
}

TEST(SparseVectorMath, Subtraction) {
    SparseVector<int> a(5);
    SparseVector<int> b(5);

    a.set(0, 3);
    b.set(0, 2);
    b.set(2, 4);

    auto result = a.subtract(b);

    EXPECT_EQ(result.get(0), 1);
    EXPECT_EQ(result.get(2), -4);
}

TEST(SparseVectorMath, Multiplication) {
    SparseVector<int> a(5);
    a.set(0, 3);
    a.set(2, 4);

    auto result = a.multiply(2);

    EXPECT_EQ(result.get(0), 6);
    EXPECT_EQ(result.get(2), 8);
}

TEST(SparseVectorMath, MultiplyByZero) {
    SparseVector<int> a(5);
    a.set(0, 3);

    auto result = a.multiply(0);

    EXPECT_EQ(result.getNonZeroCount(), 0);
    EXPECT_EQ(result.getSize(), 5);
}

TEST(SparseVectorMath, DotProduct) {
    SparseVector<int> a(5);
    SparseVector<int> b(5);

    a.set(0, 3);
    a.set(2, 4);
    b.set(0, 2);
    b.set(2, -4);

    EXPECT_DOUBLE_EQ(a.dot(b), -10.0);
}

TEST(SparseVectorMath, Norm) {
    SparseVector<int> a(5);
    a.set(0, 3);
    a.set(2, 4);

    EXPECT_NEAR(a.norm(), 5.0, 1e-9);
}

TEST(SparseVectorMath, Normalization) {
    SparseVector<int> a(5);
    a.set(0, 3);
    a.set(2, 4);

    auto result = a.normalize();

    EXPECT_NEAR(result.get(0), 0.6, 1e-9);
    EXPECT_NEAR(result.get(2), 0.8, 1e-9);
    EXPECT_NEAR(result.norm(), 1.0, 1e-9);
}

TEST(SparseVectorMath, DoubleValues) {
    SparseVector<double> a(5);
    a.set(1, 2.5);

    auto result = a.multiply(0.5);

    EXPECT_NEAR(result.get(1), 1.25, 1e-9);
}

TEST(SparseVectorMath, DifferentDimensions) {
    SparseVector<int> a(5);
    SparseVector<int> b(3);

    EXPECT_THROW(a.add(b), std::invalid_argument);
    EXPECT_THROW(a.subtract(b), std::invalid_argument);
    EXPECT_THROW(a.dot(b), std::invalid_argument);
}

TEST(SparseVectorMath, ZeroVectorNormalization) {
    SparseVector<int> a(5);

    EXPECT_THROW(a.normalize(), std::domain_error);
}

TEST(SparseVectorMath, OriginalVectorUnchanged) {
    SparseVector<int> a(5);
    a.set(0, 3);

    auto result = a.multiply(2);

    EXPECT_EQ(a.get(0), 3);
    EXPECT_EQ(result.get(0), 6);
}