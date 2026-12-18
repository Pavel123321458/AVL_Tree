#pragma once
#include "DynamicArray.h"

namespace my_labs {

template <typename T>
concept SequenceComparable = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
    { a == b } -> std::convertible_to<bool>;
};
template <SequenceComparable T>
class SortedSequence {private:
    DynamicArray<T> data;

    int findPosition(const T& value) const {
        int left = 0;
        int right = data.GetSize();

        while (left < right) {
            int mid = left + (right - left) / 2;

            if (data.Get(mid) < value) {
                left = mid + 1;
            } else {
                right = mid;
            }
        }
        return left;
    }

public:
    SortedSequence() : data(0) {}

    int IndexOf(const T& value) const {
        int index = findPosition(value);

        if (index < data.GetSize() && data.Get(index) == value) {
            return index;
        }
        return -1;
    }

    void Add(const T& value) {
        data.InsertAt(value, findPosition(value));
    }

    bool Remove(const T& value) {
        int index = IndexOf(value);

        if (index == -1) {
            return false;
        }

        for (int i = index; i < data.GetSize() - 1; i++) {
            data.Set(i, data.Get(i + 1));
        }

        data.Resize(data.GetSize() - 1);

        return true;
    }

    int GetLength() const {
        return data.GetSize();
    }

    T Get(int index) const {
        return data.Get(index);
    }

    bool IsEmpty() const {
        return data.GetSize() == 0;
    }

    T GetFirst() const {
        return data.Get(0);
    }

    T GetLast() const {
        return data.Get(data.GetSize() - 1);
    }

    SortedSequence<T> GetSubsequence(int startIndex, int endIndex) const {
        if (startIndex < 0 || endIndex >= data.GetSize() ||
            startIndex > endIndex) {
            throw std::out_of_range("Invalid range");
        }
        SortedSequence<T> result;

        for (int i = startIndex; i <= endIndex; i++) {
            result.data.Append(data.Get(i));
        }
        return result;
    }

};

}