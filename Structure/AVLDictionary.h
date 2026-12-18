
#pragma once
#include <cmath>

#include "Idictionary.h"
#include "avl_tree.hpp"

#include <stdexcept>
#include <limits>

namespace my_labs {

template <typename TKey, typename TValue>
struct DictionaryEntry {
    TKey key;
    TValue value;

    bool operator<(const DictionaryEntry& other) const {
        return key < other.key;
    }

    bool operator>(const DictionaryEntry& other) const {
        return key > other.key;
    }

    bool operator==(const DictionaryEntry& other) const {
        return key == other.key;
    }
};


template <Comparable TKey, typename TValue>
class AVLDictionary : public IDictionary<TKey, TValue> {
private:
    Avl_tree<DictionaryEntry<TKey, TValue>> tree;

public:
    int GetCount() const override {
        return tree.size();
    }

    int GetCapacity() const override {
        return std::numeric_limits<int>::max();
    }

    TValue Get(TKey key) const override {
        const DictionaryEntry<TKey, TValue>* entry =
            tree.find({key, TValue{}});

        if (entry == nullptr) {
            throw std::out_of_range("Key not found");
        }

        return entry->value;
    }

    bool ContainsKey(TKey key) const override {
        return tree.find({key, TValue{}}) != nullptr;
    }

    void Add(TKey key, TValue value) override {
        if (ContainsKey(key)) {
            tree.erase({key, TValue{}});
        }

        tree.insert({key, value});
    }

    void Remove(TKey key) override {
        if (!ContainsKey(key)) {
            throw std::out_of_range("Key not found");
        }

        tree.erase({key, TValue{}});
    }

    template <typename Func>
    void for_each(Func action) const {
        tree.for_each(
            [&action](const DictionaryEntry<TKey, TValue>& entry) {
                action(entry.key, entry.value);
            }
        );
    }
};

}
