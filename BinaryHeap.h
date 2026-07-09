#pragma once

#include "exceptions.h"

template<class T>
class BinaryHeap {
private:
    T* data;
    int size;
    int capacity;
    bool (*higherPriority)(T left, T right);

    void ensureCapacity(int needed);
    void swapItems(int first, int second);
    void siftUp(int index);
    void siftDown(int index);

public:
    explicit BinaryHeap(bool (*comparator)(T, T));
    BinaryHeap(const BinaryHeap<T>& other);
    BinaryHeap<T>& operator=(const BinaryHeap<T>& other);
    ~BinaryHeap();

    void Insert(T item);
    T ExtractTop();
    T PeekTop() const;
    int GetSize() const;
    bool IsEmpty() const;
};

#include "BinaryHeap.tpp"
