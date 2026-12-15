
#pragma once

namespace my_labs {

template <typename TKey, typename TValue>
class IDictionary {
public:
    virtual int GetCount() const = 0;
    virtual int GetCapacity() const = 0;

    virtual TValue Get(TKey key) const = 0;
    virtual bool ContainsKey(TKey key) const = 0;

    virtual void Add(TKey key, TValue value) = 0;
    virtual void Remove(TKey key) = 0;

    virtual ~IDictionary() = default;
};

}
